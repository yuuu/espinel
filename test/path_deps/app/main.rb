require "task"
require "greeting"
require "greeting/format"

# A project whose packages live outside espinel: spin.toml declares
# greeting by path, and greeting declares shout (a dependency's own
# dependency). `rake build:all` builds it; it also runs under QEMU.
#
#   bundle exec rake qemu PROJECT=test/path_deps/app
puts Greeting.hello("main")
puts Greeting::Format.box("boxed")
puts "sum from C: #{Greeting.sum(40, 2)}"
worker = Task.new(:worker)
worker.join
puts "worker exited with #{worker.value}"
