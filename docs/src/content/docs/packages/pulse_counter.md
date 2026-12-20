---
title: pulse_counter
description: A quadrature encoder counted on the PCNT peripheral.
sidebar:
  order: 6
---

```ruby
require "pulse_counter"
```

## `PulseCounter.new(pin_a, pin_b, glitch_ns: 1000, pull_up: true)`

A quadrature encoder counted at x4 on the PCNT peripheral, as in PicoRuby
(picoruby-pulse_counter). Pulses shorter than `glitch_ns` are ignored; 0
turns the filter off.

| Method | |
|---|---|
| `count` | signed, and not limited to the 16-bit hardware counter |
| `clear` | back to 0 |

Each counter takes one PCNT unit: 4 on the ESP32-S3. The ESP32-C2 and -C3
have none, and the setup raises there.
