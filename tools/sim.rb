# Runs a program on the simulator: Spinel's host build of it, linked with
# sim/*.c in place of the packages' ESP-IDF C (sim/sim.c says what they
# do). `rake sim` runs it in the container; see README.md.
#
#   ruby tools/sim.rb [options] main.rb [-- program arguments]
#
# The options become the program's ESPINEL_SIM_* settings (sim/sim.c).
# tools/sim_test.rb builds with the same functions.
require "fileutils"
require "open3"
require "optparse"

module Sim
  ROOT = File.expand_path("..", __dir__)
  # The build's directory: the espinel gem names one in the project, as
  # the release image's /opt/espinel is not writable
  OUT = ENV.fetch("ESPINEL_SIM_BUILD", File.join(ROOT, "build-sim"))
  SPINEL_DIR = ENV.fetch("SPINEL_DIR", "/opt/spinel")
  # A copy of Spinel whose runtime is built for i386 (docker/Dockerfile,
  # on amd64 only): a program built with it has the ESP32's 32-bit Integer.
  SPINEL_I686_DIR = ENV.fetch("SPINEL_I686_DIR", "/opt/spinel-i686")
  CC32 = "cc -m32"
  # Spinel compiles a 32-bit program with a 64-bit time_t, and sim.c's
  # nanosleep and clock_gettime have to take the same names as its calls
  TIME64 = %w[-D_TIME_BITS=64 -D_FILE_OFFSET_BITS=64].freeze

  module_function

  def int32? = File.executable?(File.join(SPINEL_I686_DIR, "bin", "spinel"))

  def spinel = File.join(int32? ? SPINEL_I686_DIR : SPINEL_DIR, "bin", "spinel")

  # The simulated C in one relocatable object, linked whole into every
  # program: sim.c's nanosleep and clock_gettime have to take the C
  # library's place even when no package calls into it.
  def object
    FileUtils.mkdir_p(OUT)
    obj = File.join(OUT, int32? ? "espinel_sim32.o" : "espinel_sim64.o")
    srcs = Dir[File.join(ROOT, "sim", "*.c")].sort
    inputs = srcs + Dir[File.join(ROOT, "sim", "*.h")]
    return obj if File.exist?(obj) && inputs.all? { |f| File.mtime(f) <= File.mtime(obj) }

    cc = int32? ? [*CC32.split, *TIME64] : ["cc"]
    out, status = Open3.capture2e(*cc, "-r", "-O1", "-Wall", "-Werror", "-o", obj, *srcs)
    abort "#{out}failed to compile the simulator (sim/)" unless status.success?
    obj
  end

  # Compiles `main` into `exe`: nil, or the compiler's report
  def compile(main, exe, includes: [])
    FileUtils.mkdir_p(File.dirname(exe))
    cmd = [spinel, *(int32? ? ["--cc=#{CC32}"] : []),
           "-I", File.join(ROOT, "packages"), *includes.flat_map { |d| ["-I", d] },
           main, "-o", exe, "--link", object]
    out, status = Open3.capture2e(*cmd)
    return nil if status.success?

    missing = out.scan(/undefined reference to `(espinel_\w+)'/).flatten.uniq
    return out if missing.empty?

    names = Dir[File.join(ROOT, "packages", "*")].map { |d| File.basename(d) }.sort_by { |n| -n.size }
    packages = missing.map { |s| names.find { |n| s.start_with?("espinel_#{n}_") } || s }.uniq
    "#{out}\nNot simulated yet: #{missing.join(", ")}\n" \
      "The simulator has gpio and machine; a program that requires #{packages.join(", ")} runs on the board or QEMU only.\n"
  end

  def env(virtual_time: false, time: nil, inputs: nil, trace: nil)
    {
      "ESPINEL_SIM_VIRTUAL_TIME" => virtual_time ? "1" : nil,
      "ESPINEL_SIM_TIME" => time&.to_s,
      "ESPINEL_SIM_INPUTS" => inputs,
      "ESPINEL_SIM_TRACE" => trace,
      "ESPINEL_SIM_EPOCH" => nil,
    }
  end
end

if $PROGRAM_NAME == __FILE__
  options = { includes: [] }
  parser = OptionParser.new do |o|
    o.banner = "usage: ruby tools/sim.rb [options] main.rb [-- program arguments]"
    o.on("--virtual-time", "time passes only when the program sleeps, at once") { options[:virtual_time] = true }
    o.on("--time SECONDS", Float, "stop the program after SECONDS of the simulation's time") { |v| options[:time] = v }
    o.on("--inputs FILE", "the levels driven onto input pins: \"<seconds> <pin> <low|high>\" lines") do |v|
      options[:inputs] = File.expand_path(v)
    end
    o.on("--trace DEST", "where the pins' trace goes: stderr (default), - (stdout), off or a file") do |v|
      options[:trace] = %w[stderr - stdout off].include?(v) ? v : File.expand_path(v)
    end
    o.on("-I DIR", "another -I root for Spinel (the project's dependencies)") { |v| options[:includes] << v }
  end
  args = parser.parse!(ARGV)
  main = args.shift or abort parser.banner
  main = File.expand_path(main)
  File.file?(main) or abort "#{main}: not found"

  warn "espinel sim: Integer is 64-bit here, 32-bit on the ESP32 (no #{Sim::SPINEL_I686_DIR})" unless Sim.int32?
  exe = File.join(Sim::OUT, "bin", "program")
  report = Sim.compile(main, exe, includes: options[:includes])
  abort report if report

  env = Sim.env(virtual_time: options[:virtual_time], time: options[:time],
                inputs: options[:inputs], trace: options[:trace])
  # A child, not exec: in the container this is PID 1, which a signal's
  # default action does not end, so Ctrl-C has to reach another process.
  pid = Process.spawn(env, exe, *args)
  begin
    _, status = Process.wait2(pid)
  rescue Interrupt
    Process.kill("INT", pid)
    _, status = Process.wait2(pid)
  end
  exit(status.exitstatus || (128 + status.termsig))
end
