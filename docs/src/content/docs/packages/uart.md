---
title: uart
description: Serial ports.
sidebar:
  order: 4
---

```ruby
require "uart"
```

## `UART.new(unit, baudrate: 9600, txd_pin:, rxd_pin:)`

Also takes `data_bits:`, `stop_bits:`, `parity:` (`UART::EVEN` or
`UART::ODD`) and `flow_control: UART::RTSCTS` with `rts_pin:` and `cts_pin:`.

| Method | |
|---|---|
| `write(string)`, `puts` | send |
| `read(bytes)`, `gets` | receive; both wait |
| `bytes_available`, `can_read_line` | what has arrived |
| `flush`, `clear_rx_buffer` | wait for the output, drop the input |
| `send_break(seconds)` | a break condition |
| `setmode(...)` | changes the settings |

Unit 0 is the console: `UART.new(0)` applies its settings to the console.
