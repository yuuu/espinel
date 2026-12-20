# The LED on GPIO21 blinks on Machine.sleep's virtual time until the limit.
# sim-time: 2.2
require "gpio"
require "machine"

led = GPIO.new(21, GPIO::OUT)
count = 0
loop do
  led.low
  Machine.sleep(0.5)
  led.high
  Machine.sleep(0.5)
  count += 1
  puts "blink #{count}"
end
