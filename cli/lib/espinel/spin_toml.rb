# frozen_string_literal: true

module Espinel
  # What the CLI reports as "error: <message>" and exits 1 on
  class Error < StandardError; end

  # The path dependencies of a project's spin.toml: the
  # `name = { path = "..." }` form of its [dependencies], relative to the
  # file, and those of each dependency's own spin.toml. Other sources (git,
  # the index) are refused. The Rakefile shares it with the CLI.
  module SpinToml
    module_function

    # The path dependencies a spin.toml in dir declares, as
    # { name => directory }
    def path_dependencies(dir)
      toml = File.join(dir, "spin.toml")
      return {} unless File.file?(toml)

      deps = {}
      section = nil
      File.readlines(toml, chomp: true).each_with_index do |line, i|
        where = "#{toml}:#{i + 1}"
        line = line.sub(/\s+#.*\z/, "").strip
        next if line.empty? || line.start_with?("#")

        if line.start_with?("[")
          section = line
          raise Error, "#{where}: #{line}: write each dependency as name = { path = \"...\" } under [dependencies]" if section.start_with?("[dependencies.")
          next
        end
        next unless section == "[dependencies]"

        if (m = line.match(/\A([A-Za-z_][A-Za-z0-9_-]*)\s*=\s*\{\s*path\s*=\s*"([^"]+)"\s*\}\z/))
          deps[m[1]] = File.expand_path(m[2], dir)
        else
          raise Error, "#{where}: #{line}: only path dependencies (name = { path = \"...\" }) are supported; git and index dependencies are not"
        end
      end
      deps
    end

    # The project's path dependencies, and theirs, as { name => real
    # directory }. reserved names the bundled packages, which no dependency
    # may be called (main/CMakeLists.txt checks it too, for the CLI, which
    # does not know them).
    def dependencies(project, reserved: [])
      found = {}
      queue = [[project, path_dependencies(project)]]
      until queue.empty?
        from, deps = queue.shift
        deps.each do |name, dir|
          raise Error, "#{from}/spin.toml: the dependency #{name}'s path #{dir} is not a directory" unless File.directory?(dir)
          raise Error, "#{from}/spin.toml: #{name} is a package of espinel's own (packages/#{name}); name the dependency otherwise" if reserved.include?(name)

          dir = File.realpath(dir)
          if found.key?(name)
            raise Error, "#{from}/spin.toml: #{name} is #{dir}, but #{found[name][1]}/spin.toml has it at #{found[name][0]}" unless found[name][0] == dir

            next
          end
          found[name] = [dir, from]
          queue << [dir, path_dependencies(dir)]
        end
      end
      found.transform_values(&:first)
    end
  end
end
