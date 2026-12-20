---
title: gpio
description: Digital input and output pins.
sidebar:
  order: 1
---

```ruby
require "gpio"
```

## `GPIO.new(pin, mode, pull = nil)`

- `mode`: `GPIO::OUT`, `GPIO::IN` or `GPIO::IN_OUT`
- `pull`: `GPIO::PULL_UP` or `GPIO::PULL_DOWN` (none by default)

| Method | |
|---|---|
| `high`, `low` | drive the pin |
| `write(value)` | drive it to 0 or 1 |
| `read` | 0 or 1 |
| `high?` | whether it reads 1 |

```ruby
led = GPIO.new(21, GPIO::OUT)  # the XIAO ESP32S3's own LED, lit when low
led.low
```
