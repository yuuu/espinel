# Machine.reset starts the program again; the simulation's clock goes on,
# and the limit stops it.
# sim-time: 2.5
require "gpio"
require "machine"

puts "boot"
led = GPIO.new(21, GPIO::OUT)
led.low
Machine.sleep(1)
Machine.reset
puts "not reached"
