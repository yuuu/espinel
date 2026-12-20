---
layout: doc
title: Peripherals
description: GPIO, I2C, SPI, UART, PWM and the pulse counter, with the interface mruby and mruby/c share.
---

The peripheral packages follow the
[peripheral interface guide](https://github.com/mruby/microcontroller-peripheral-interface-guide)
that mruby and mruby/c share: the same class names, methods and keyword
arguments. Programs and device drivers written for that guide carry over.

When ESP-IDF reports an error, the package raises an exception:
`ArgumentError` for a setting ESP-IDF refuses, `IOError` for a transfer that
fails.

The pin numbers below are GPIO numbers. On the Seeed Studio XIAO ESP32S3,
D0-D5 are GPIO1-6, D6/D7 are GPIO43/44 (UART0, the console), and D8-D10 are
GPIO7-9.

## GPIO

```ruby
require "gpio"
require "machine"

led = GPIO.new(1, GPIO::OUT)                     # D0
button = GPIO.new(5, GPIO::IN, GPIO::PULL_DOWN)  # D4, a button to 3.3V
loop do
  led.write(button.read)
  Machine.sleep(0.01)
end
```

## UART

```ruby
require "uart"

uart = UART.new(1, baudrate: 115200, txd_pin: 1, rxd_pin: 2)  # D0, D1
uart.puts "hello"
line = uart.gets  # waits for a line, "\n" included
```

Unit 0 is the console. `UART.new(0)` applies its settings to the console,
including the guide's default of 9600 baud.

## I2C

```ruby
require "i2c"

i2c = I2C.new(scl_pin: 6, sda_pin: 5)  # D5, D4
p i2c.scan                           # => [0x44], say
i2c.write(0x44, 0x24, 0x00)          # SHT31: measure
raw = i2c.read(0x44, 6)
```

## SPI

```ruby
require "spi"

# D8, D10, D9, and D3 as the chip select
spi = SPI.new(sck_pin: 7, copi_pin: 9, cipo_pin: 8, cs_pin: 4)
id = spi.transfer(0x9f, 3).byteslice(1, 3)  # a flash chip's JEDEC ID
```

## PWM

```ruby
require "pwm"

servo = PWM.new(2, frequency: 50)  # D1
servo.pulse_width_us(1500)         # the middle
led = PWM.new(1, frequency: 1000, duty: 10)
```

## Pulse counter

```ruby
require "pulse_counter"

encoder = PulseCounter.new(5, 6)  # A to D4, B to D5; swap them to flip the sign
sleep 1
puts encoder.count                # x4: 4 counts per encoder line
```

## Under QEMU

QEMU does not emulate the ESP32-S3's GPIO, I2C or SPI, nor the PWM output.
A program that uses them builds and starts, but what it reads is 0, an I2C
transfer raises, and the first SPI transfer never returns. Try these on a
board.

See [Packages](../../packages/) for every method of each class.
