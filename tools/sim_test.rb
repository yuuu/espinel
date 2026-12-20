# Runs test/sim/*.rb on the simulator and compares each program's output,
# with the pins' trace in it, with its snapshot, test/sim/<name>.rb.expected.
# `rake test:sim` runs it in the container; see README.md.
#
#   ruby tools/sim_test.rb [--regen] [test/sim/x.rb ...]
#
# Every test runs with virtual time, so its trace is the same on every run,
# and stops after 10 seconds of it, or what a "# sim-time: <seconds>" line
# in the test says. test/sim/<name>.inputs, when there is one, drives its
# input pins (ESPINEL_SIM_INPUTS). A test passes when the program exits
# with status 0 and its output equals the snapshot; --regen writes the
# output as the snapshot instead.
require "open3"
require "optparse"
require_relative "sim"

TEST_DIR = File.join(Sim::ROOT, "test", "sim")
DEFAULT_TIME = 10
RUN_SECONDS = 60

regen = false
OptionParser.new do |o|
  o.banner = "usage: ruby tools/sim_test.rb [--regen] [test/sim/x.rb ...]"
  o.on("--regen", "write the outputs as the snapshots") { regen = true }
end.parse!

files = ARGV.empty? ? Dir[File.join(TEST_DIR, "*.rb")].sort : ARGV.map { |f| File.expand_path(f, Sim::ROOT) }
abort "no tests under test/sim/" if files.empty?
files.each { |f| abort "#{f}: not found" unless File.file?(f) }
warn "note: Integer is 64-bit here, 32-bit on the ESP32 (no #{Sim::SPINEL_I686_DIR})" unless Sim.int32?

failed = files.count do |path|
  name = File.basename(path, ".rb")
  exe = File.join(Sim::OUT, "test", name)
  report = Sim.compile(path, exe)
  if report
    puts "FAIL #{name} (compile)\n#{report}"
    next true
  end

  time = File.read(path)[/^# sim-time: ([\d.]+)$/, 1] || DEFAULT_TIME
  inputs = path.sub(/\.rb\z/, ".inputs")
  env = Sim.env(virtual_time: true, time: time, trace: "-", inputs: File.file?(inputs) ? inputs : nil)
  out, status = Open3.capture2e(env, "timeout", RUN_SECONDS.to_s, exe)
  expected_file = "#{path}.expected"
  if !status.success?
    puts "FAIL #{name} (exit #{status.exitstatus})\n#{out}"
    true
  elsif regen
    File.write(expected_file, out)
    puts "WROTE #{name}"
    false
  elsif !File.file?(expected_file)
    puts "FAIL #{name} (no #{File.basename(expected_file)}; REGEN=1 writes it)\n#{out}"
    true
  elsif out != File.read(expected_file)
    Open3.popen2e("diff", "-u", expected_file, "-") do |stdin, diff, _|
      stdin.write(out)
      stdin.close
      puts "FAIL #{name} (output differs)\n#{diff.read}"
    end
    true
  else
    puts "PASS #{name}"
    false
  end
end
puts "#{files.size} tests, #{failed} failed"
exit(failed.zero? ? 0 : 1)
