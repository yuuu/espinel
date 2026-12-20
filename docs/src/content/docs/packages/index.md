---
title: Overview
description: The packages bundled with espinel, found with require.
sidebar:
  order: 0
---

`require "<name>"` finds the packages bundled with espinel. Each is laid out
as a spin package, and the C a package carries is built into the firmware.

| Package | What it does |
|---|---|
| [`gpio`](gpio/) | Digital input and output pins |
| [`i2c`](i2c/) | An I2C controller with 7-bit addresses |
| [`spi`](spi/) | An SPI controller on SPI2 or SPI3 |
| [`uart`](uart/) | Serial ports |
| [`pwm`](pwm/) | PWM output on the LEDC peripheral |
| [`pulse_counter`](pulse_counter/) | A quadrature encoder on the PCNT peripheral |
| [`machine`](machine/) | Sleeping and resetting the chip |
| [`memory`](memory/) | The heap, the stack and the collector, as numbers |
| [`preferences`](preferences/) | Small Strings kept in flash across resets |
| [`task`](task/) | Starting other programs, and queues between them |
| [`network`](network/) | Wi-Fi, an access point, and QEMU's Ethernet |
| [`ssl_socket`](ssl_socket/) | TLS clients |
| [`net/mqtt`](net-mqtt/) | An MQTT 3.1.1 client |
| [`mbedtls`](mbedtls/) | Digests, HMAC, CMAC, ciphers and keys |

Spinel's own library, `socket` among it, is found the same way.
