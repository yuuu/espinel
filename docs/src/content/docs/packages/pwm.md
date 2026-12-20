---
title: pwm
description: PWM output on the LEDC peripheral.
sidebar:
  order: 5
---

```ruby
require "pwm"
```

## `PWM.new(pin, frequency:, duty: 50)`

Without `frequency:`, the pin is taken but the output does not start.

| Method | |
|---|---|
| `frequency(hz)` | 0 stops the output, low |
| `period_us(us)` | the period, in microseconds |
| `duty(percent)` | the duty cycle |
| `pulse_width_us(us)` | the high time, in microseconds |

Each PWM takes one LEDC channel (8 on the ESP32-S3), and up to four
frequencies can be in use at once.
