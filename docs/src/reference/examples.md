---
layout: doc
title: Examples
description: Programs ready to run on a Seeed Studio XIAO ESP32S3.
---

The examples are programs ready to run on a Seeed Studio XIAO ESP32S3.
Start a project from one with `espinel new DIR --example NAME`, or browse
them in [`examples/`](https://github.com/yuuu/espinel/tree/main/examples).

| Example | |
|---|---|
| `blink` | blinks the board's own LED (GPIO21); nothing to wire |
| `hello` | plain Ruby (a class, blocks, Hashes, an exception) and `Memory.report`; also runs under QEMU |
| `wifi_https` | joins Wi-Fi and fetches https://example.com/ with the certificate checked |
| `wifi_ap` | makes the chip a Wi-Fi access point (`espinel-ap`, password `espinel-ap`) and echoes UDP on port 5000 to whoever joins it |
| `aws_iot` | connects to AWS IoT Core over MQTT with TLS and the thing's certificate, publishes telemetry every 10 seconds and prints what arrives on `<thing>/cmd` |
| `tasks` | two programs at once, one on each core: `main.rb` blinks the LED at a steady 5 Hz while `tasks/primes.rb` counts primes on the other core and reports through a `Task::Queue`; also runs under QEMU |
| `oled` | "Spinel on ESP32" animated on a 128x64 SSD1306 OLED at 0x3C (SDA to D4, SCL to D5); the driver and a 5x7 font are plain Ruby |
| `lidar` | a radar of what a YDLIDAR X2 sees, on the `oled` example's SSD1306 (same wiring); the X2's TX to D0, VCC to 5V. The packet parser is plain Ruby |
| `encoder` | counts a quadrature encoder on the PCNT and prints the count, its change and the speed ten times a second; phase A to D4, phase B to D5 |

`wifi_https` and `aws_iot` read their settings (the Wi-Fi network, and for
`aws_iot` the endpoint, the thing's name, certificate and key) from
`config.rb`. Copy `config.example.rb` to `config.rb` and fill it in first.
