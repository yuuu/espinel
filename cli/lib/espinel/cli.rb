# frozen_string_literal: true

require "fileutils"
require "json"
require "optparse"
require "shellwords"
require "esp_flash"
require_relative "version"
require_relative "spin_toml"

module Espinel
  # The espinel command. A project is a directory with a main.rb (and,
  # beside it, the files it require_relative's, tasks/<name>.rb and a
  # spin.toml); it is built in the release image (docker/release.Dockerfile),
  # where espinel itself is at /opt/espinel, with the project mounted at
  # /project and its build/, sdkconfig and .ccache/ kept in it. Flashing and
  # the monitor run on the host (esp_flash), as Docker on macOS cannot pass
  # USB devices through.
  class CLI
    IMAGE = ENV.fetch("ESPINEL_IMAGE", "ghcr.io/yuuu/espinel:#{VERSION}")
    ESPINEL_DIR = "/opt/espinel"
    PROJECT_MOUNT = "/project"
    DEPS_MOUNT = "/project-deps"
    # The SoC a project with no sdkconfig is built for: the one espinel
    # has been run on (ESP-IDF's own default is the ESP32)
    DEFAULT_TARGET = "esp32s3"

    # What espinel new writes
    MAIN_RB = <<~'RUBY'
      # The program's entry point. Other files beside it are pulled in with
      # require_relative, espinel's packages with require (gpio, i2c, network,
      # ...), and tasks/<name>.rb run as programs of their own (Task.new(:name)).
      puts "Hello from espinel"
      3.times do |i|
        puts "tick #{i}"
        sleep 1
      end
    RUBY

    GITIGNORE = <<~TEXT
      /build/
      /sdkconfig
      /sdkconfig.old
      /.ccache/
      /config.rb
    TEXT

    USAGE = <<~TEXT
      usage: espinel [-C DIR] <command> [options]

      Project
        new DIR [--example NAME]  create a project (from one of the image's examples/)
        examples                  list the examples
      Build (in the image #{IMAGE})
        build [--target SOC]      build the firmware into build/
        set-target SOC            choose the SoC (regenerates sdkconfig, empties build/)
        qemu [SECONDS]            build and run it under QEMU (default 15 seconds)
        size                      show the firmware's memory usage
        menuconfig                change sdkconfig
        c [TASK]                  print the C Spinel generates for main.rb (or tasks/TASK.rb)
        sim [options] [-- ARGS]   run main.rb on the simulator, built for this host
                                  (espinel sim --help for its options)
        addr2line ADDR...         decode a backtrace
        clean                     remove build/
        shell                     open a shell in the image, the project at #{PROJECT_MOUNT}
      Board (on this host, over USB)
        flash [--port P] [--baud B]   build and write the firmware
        monitor [--port P] [--no-reset]  reset the board and show its console
      version                     the gem's, the image's, Spinel's and ESP-IDF's versions

      -C DIR runs in DIR (default: the current directory). ESPINEL_IMAGE
      names another image.
    TEXT

    def self.start(argv)
      new.run(argv)
    rescue Error => e
      warn "error: #{e.message}"
      exit 1
    end

    def run(argv)
      argv = argv.dup
      @dir = Dir.pwd
      if argv.first == "-C"
        argv.shift
        @dir = File.expand_path(argv.shift || raise(Error, "-C needs a directory"))
      end
      command = argv.shift
      case command
      when "new" then cmd_new(argv)
      when "examples" then container_run(%W[ls #{ESPINEL_DIR}/examples], mount: nil)
      when "build" then cmd_build(argv)
      when "set-target" then set_target(argv.first || raise(Error, "set-target needs a SoC, e.g. esp32s3"))
      when "qemu" then cmd_qemu(argv)
      when "size" then build_args { container_run([*idf, "size"]) }
      when "menuconfig" then build_args { container_run([*idf, "menuconfig"], tty: true) }
      when "c" then cmd_c(argv)
      when "sim" then cmd_sim(argv)
      when "addr2line" then cmd_addr2line(argv)
      when "clean" then FileUtils.rm_rf(File.join(project, "build"))
      when "shell" then container_run(["bash"], tty: true)
      when "flash" then cmd_flash(argv)
      when "monitor" then cmd_monitor(argv)
      when "version", "--version", "-v" then cmd_version
      when nil, "help", "--help", "-h" then puts USAGE
      else raise Error, "unknown command #{command}\n#{USAGE}"
      end
    end

    private

    # The project's directory, which must have a main.rb
    def project
      main = File.join(@dir, "main.rb")
      raise Error, "#{@dir} has no main.rb: run espinel in a project's directory (or give -C DIR), or create one with espinel new" unless File.file?(main)

      @dir
    end

    def dependencies
      @dependencies ||= SpinToml.dependencies(project)
    end

    # Runs cmd in the image as this user. mount: :project mounts the
    # project at /project and each dependency at /project-deps/<name>, :dir
    # the directory alone (a project being created), nil nothing.
    def container_run(cmd, tty: false, mount: :project)
      args = ["docker", "run", "--rm"]
      args << "-it" if tty || $stdin.tty?
      args.push("--user", "#{Process.uid}:#{Process.gid}") unless Gem.win_platform?
      args.push("-e", "HOME=/tmp")
      case mount
      when :project
        args.push("-e", "IDF_CCACHE_ENABLE=1", "-e", "CCACHE_DIR=#{PROJECT_MOUNT}/.ccache")
        args.push("-v", "#{project}:#{PROJECT_MOUNT}")
        dependencies.each { |name, dir| args.push("-v", "#{dir}:#{DEPS_MOUNT}/#{name}:ro") }
        args.push("-w", PROJECT_MOUNT)
      when :dir
        args.push("-v", "#{@dir}:#{PROJECT_MOUNT}", "-w", PROJECT_MOUNT)
      end
      args.push(IMAGE, *cmd)
      return if system(*args)
      raise Error, "docker could not be run: is Docker installed and on PATH?" if $?.nil?

      raise Error, "#{cmd.first} failed in the image (status #{$?.exitstatus})"
    end

    # idf.py on espinel's tree, with the project's build/ and sdkconfig, its
    # sdkconfig.defaults over espinel's, and its main.rb as the entry point
    def idf
      defaults = ["#{ESPINEL_DIR}/sdkconfig.defaults"]
      defaults << "#{PROJECT_MOUNT}/sdkconfig.defaults" if File.file?(File.join(project, "sdkconfig.defaults"))
      ["idf.py", "-C", ESPINEL_DIR, "-B", "#{PROJECT_MOUNT}/build",
       "-DSDKCONFIG=#{PROJECT_MOUNT}/sdkconfig",
       "-DSDKCONFIG_DEFAULTS=#{defaults.join(';')}",
       "-DESPINEL_MAIN=#{PROJECT_MOUNT}/main.rb",
       "-DESPINEL_DEPS=#{dependencies.empty? ? '' : DEPS_MOUNT}"]
    end

    def configured_target
      sdkconfig = File.join(project, "sdkconfig")
      File.read(sdkconfig)[/^CONFIG_IDF_TARGET="(.*)"$/, 1] if File.file?(sdkconfig)
    end

    def set_target(target)
      container_run([*idf, "set-target", target])
    end

    # Before a build: the SoC from --target, or the default for a project
    # that has none yet
    def build_args(target = nil)
      target ||= DEFAULT_TARGET unless configured_target
      set_target(target) if target && target != configured_target
      yield if block_given?
    end

    def build(target = nil)
      build_args(target) { container_run([*idf, "build"]) }
    end

    def cmd_build(argv)
      target = nil
      OptionParser.new do |o|
        o.banner = "usage: espinel build [--target SOC]"
        o.on("--target SOC") { |v| target = v }
      end.parse!(argv)
      build(target)
    end

    def cmd_new(argv)
      example = nil
      OptionParser.new do |o|
        o.banner = "usage: espinel new DIR [--example NAME]"
        o.on("--example NAME", "start from the image's examples/NAME (espinel examples lists them)") { |v| example = v }
      end.parse!(argv)
      dir = File.expand_path(argv.first || raise(Error, "new needs a directory"), @dir)
      raise Error, "#{dir} exists and is not empty" if File.directory?(dir) && !Dir.empty?(dir)

      raise Error, "no such example: #{example}" if example && !example.match?(/\A[a-z0-9_]+\z/)

      created = !File.directory?(dir)
      FileUtils.mkdir_p(dir)
      @dir = dir
      begin
        if example
          copy = "test -d #{ESPINEL_DIR}/examples/#{example} || { echo 'no such example: #{example} (espinel examples lists them)' >&2; exit 1; }; " \
                 "cp -R #{ESPINEL_DIR}/examples/#{example}/. #{PROJECT_MOUNT}/"
          container_run(["sh", "-c", copy], mount: :dir)
        else
          File.write(File.join(dir, "main.rb"), MAIN_RB)
        end
      rescue Error
        FileUtils.rm_rf(dir) if created
        raise
      end
      File.write(File.join(dir, ".gitignore"), GITIGNORE) unless File.exist?(File.join(dir, ".gitignore"))
      puts "created #{dir}"
      puts "  copy config.example.rb to config.rb and fill it in first" if File.file?(File.join(dir, "config.example.rb"))
      puts "  cd #{Shellwords.escape(dir)} && espinel qemu      # or espinel flash monitor, with a board attached"
    end

    def cmd_qemu(argv)
      seconds = Integer(argv.first || ENV.fetch("QEMU_SECONDS", "15"))
      build
      # The image's activation output is dropped (from the ROM banner on);
      # the timeout is how a run ends, so it is not a failure.
      script = <<~SH
        timeout #{seconds} #{Shellwords.join([*idf, 'qemu'])} </dev/null > >(sed -u -n '/ESP-ROM/,$p') 2>&1 &
        t=$!
        trap 'kill -TERM $t 2>/dev/null' INT TERM
        wait $t; rc=$?
        [ $rc -gt 128 ] && { wait $t; rc=$?; }
        wait
        case $rc in 124|143) exit 0 ;; *) exit $rc ;; esac
      SH
      container_run(["bash", "-c", script])
    end

    def cmd_c(argv)
      entry = "#{PROJECT_MOUNT}/main.rb"
      entry = "#{PROJECT_MOUNT}/tasks/#{argv.first}.rb" if argv.first
      includes = ["-I", "#{ESPINEL_DIR}/packages"]
      includes.push("-I", DEPS_MOUNT) unless dependencies.empty?
      container_run(["spinel", *includes, entry, "-S"])
    end

    # A file of the project's as the image sees it
    def project_path(path, option)
      path = File.expand_path(path, @dir)
      return path.sub(project, PROJECT_MOUNT) if path.start_with?("#{project}/")

      raise Error, "#{option} #{path} is outside the project, which the image cannot see"
    end

    # The simulator (tools/sim.rb in the image) builds main.rb for the
    # host, with sim/ in place of the packages' ESP-IDF C, into build/sim/
    def cmd_sim(argv)
      program_args = (i = argv.index("--")) ? argv.slice!(i..)[1..] : []
      args = []
      OptionParser.new do |o|
        o.banner = "usage: espinel sim [options] [-- program arguments]"
        o.on("--virtual-time", "time passes only when the program sleeps, at once") { args << "--virtual-time" }
        o.on("--time SECONDS", Float, "stop after SECONDS of the simulation's time") { |v| args.push("--time", v.to_s) }
        o.on("--inputs FILE", "the levels driven onto input pins: \"<seconds> <pin> <low|high>\" lines") do |v|
          args.push("--inputs", project_path(v, "--inputs"))
        end
        o.on("--trace DEST", "where the pins' trace goes: stderr (default), - (stdout), off or a file") do |v|
          args.push("--trace", %w[stderr - stdout off].include?(v) ? v : project_path(v, "--trace"))
        end
      end.parse!(argv)
      args.push("-I", DEPS_MOUNT) unless dependencies.empty?
      container_run(["env", "ESPINEL_SIM_BUILD=#{PROJECT_MOUNT}/build/sim",
                     "ruby", "#{ESPINEL_DIR}/tools/sim.rb", *args, "#{PROJECT_MOUNT}/main.rb", "--", *program_args])
    end

    def cmd_addr2line(argv)
      raise Error, "addr2line needs the backtrace's addresses" if argv.empty?

      target = configured_target or raise Error, "no sdkconfig; run espinel build first"
      prefix = %w[esp32 esp32s2 esp32s3].include?(target) ? "xtensa-#{target}-elf" : "riscv32-esp-elf"
      container_run(["#{prefix}-addr2line", "-pfiaC", "-e", "#{PROJECT_MOUNT}/build/espinel.elf", *argv])
    end

    def board_options(argv, banner)
      options = { port: ENV.fetch("PORT", nil), baud: Integer(ENV.fetch("BAUD", "460800")), reset: true, monitor: false }
      OptionParser.new do |o|
        o.banner = banner
        o.on("--port PORT", "the serial port (default: the one board attached)") { |v| options[:port] = v }
        o.on("--baud BAUD", Integer, "the flashing rate (#{options[:baud]})") { |v| options[:baud] = v }
        o.on("--no-reset", "attach the monitor without resetting the board") { options[:reset] = false }
      end.parse!(argv)
      options
    end

    def build_json(name)
      JSON.parse(File.read(File.join(project, "build", name)))
    rescue Errno::ENOENT
      raise Error, "build/#{name} is missing; run espinel build first"
    end

    # flash, and then the monitor with `espinel flash monitor`
    def cmd_flash(argv)
      monitor = argv.delete("monitor")
      options = board_options(argv, "usage: espinel flash [monitor] [--port PORT] [--baud BAUD]")
      build
      args = build_json("flasher_args.json")
      flash_size = EspFlash.parse_size(args.dig("flash_settings", "flash_size"))
      loader = EspFlash::Loader.open(EspFlash::SerialPort.resolve(options[:port]),
                                     chip: args.dig("extra_esptool_args", "chip"),
                                     baud: options[:baud], flash_size: flash_size)
      begin
        args["flash_files"].sort_by { |addr, _file| Integer(addr, 16) }.each do |addr, file|
          loader.write_flash(Integer(addr, 16), File.binread(File.join(project, "build", file)), name: file)
        end
        loader.hard_reset
      ensure
        loader.close
      end
      monitor_board(options) if monitor
    rescue EspFlash::Error => e
      raise Error, e.message
    end

    def cmd_monitor(argv)
      monitor_board(board_options(argv, "usage: espinel monitor [--port PORT] [--no-reset]"))
    end

    def monitor_board(options)
      desc = build_json("project_description.json")
      EspFlash::Monitor.new(EspFlash::SerialPort.resolve(options[:port]),
                            baud: Integer(desc["monitor_baud"]), target: desc["target"],
                            elf: File.join(project, "build", desc["app_elf"]),
                            reset: options[:reset]).run
    rescue EspFlash::Error => e
      raise Error, e.message
    end

    def cmd_version
      puts "espinel #{VERSION} (image #{IMAGE})"
      container_run(["sh", "-c", "echo \"image: espinel $(cat #{ESPINEL_DIR}/VERSION)\"; spinel --version; " \
                                 "idf.py --version"], mount: nil)
    end
  end
end
