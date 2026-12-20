---
title: i2c
description: An I2C controller with 7-bit addresses.
sidebar:
  order: 2
---

```ruby
require "i2c"
```

## `I2C.new(unit = 0, frequency: 100_000, scl_pin:, sda_pin:)`

A controller with 7-bit addresses. The internal pull-ups are on, but they
are weak.

| Method | |
|---|---|
| `write(addr, *outputs)` | writes Integers, Arrays of them and Strings; returns the number of bytes written |
| `read(addr, bytes, *outputs)` | writes the outputs, then reads after a repeated start |
| `scan` | the addresses that ACK |

A NACK or a timeout raises `IOError`.

```ruby
i2c = I2C.new(scl_pin: 6, sda_pin: 5)  # XIAO ESP32S3's D5, D4
p i2c.scan                           # => [0x44], say
```
