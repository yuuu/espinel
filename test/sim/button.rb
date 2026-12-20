# Inputs from button.inputs: a pulled-up button on D1 pressed at 0.12 s and
# released at 0.2 s, read by a busy-wait and after Kernel#sleep, which
# keeps to the virtual clock as Process.clock_gettime does.
require "gpio"
require "machine"

button = GPIO.new(2, GPIO::IN, GPIO::PULL_UP)
floating = GPIO.new(4, GPIO::IN)
down = GPIO.new(5, GPIO::IN, GPIO::PULL_DOWN)
puts "pulled up #{button.read}, floating #{floating.read}, pulled down #{down.read}"

both = GPIO.new(3, GPIO::IN_OUT)
both.high
out = GPIO.new(7, GPIO::OUT)
out.high
puts "IN_OUT reads back #{both.read}; OUT reads #{out.read}"

started = Process.clock_gettime(Process::CLOCK_MONOTONIC)
while button.high?
end
pressed = Process.clock_gettime(Process::CLOCK_MONOTONIC)
puts "pressed after #{((pressed - started) * 1000).round} ms"

sleep 0.1
puts "after sleep 0.1: #{button.read}, at #{(Process.clock_gettime(Process::CLOCK_MONOTONIC) * 1000).round} ms"
puts "Machine.sleep(1.4) answers #{Machine.sleep(1.4)}"

begin
  GPIO.new(22, GPIO::OUT)
rescue ArgumentError => e
  puts e.message
end
