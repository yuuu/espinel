---
title: spi
description: An SPI controller on SPI2 or SPI3.
sidebar:
  order: 3
---

```ruby
require "spi"
```

## `SPI.new(unit = 2, frequency: 1_000_000, mode: 0, first_bit: SPI::MSB_FIRST, sck_pin:, copi_pin:, cipo_pin:, cs_pin:)`

A controller on SPI2 or SPI3. `cs_pin:` is optional; when given, it is
driven low for each call.

| Method | |
|---|---|
| `write(*outputs)` | writes Integers, Arrays of them and Strings |
| `read(bytes)` | reads, sending zeros |
| `transfer(outputs, additional_read_bytes = 0)` | returns the bytes clocked in |
| `setmode(...)` | changes the settings |

```ruby
spi = SPI.new(sck_pin: 7, copi_pin: 9, cipo_pin: 8, cs_pin: 4)
id = spi.transfer(0x9f, 3).byteslice(1, 3)  # a flash chip's JEDEC ID
```
