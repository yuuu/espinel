---
layout: home
title: espinel
hero:
  title: Ruby, compiled for the ESP32
  tagline: >-
    espinel compiles your Ruby program to C with Spinel, an ahead-of-time
    compiler, and builds it into ESP-IDF firmware. No interpreter on the chip:
    the program is native code.
features:
  - title: Native speed
    url: /reference/performance/
    text: >-
      Spinel turns Ruby into C, which ESP-IDF's GCC compiles for the chip.
      `mandelbrot(64)` runs within 3% of hand-written C.
  - title: Programs on both cores
    url: /guides/tasks/
    text: >-
      `Task.new(:worker)` starts another Ruby program on a FreeRTOS task of
      its own, with its own heap and collector, on either core.
  - title: Familiar peripherals
    url: /guides/peripherals/
    text: >-
      GPIO, I2C, SPI, UART, PWM and the pulse counter follow the peripheral
      interface guide that mruby and mruby/c share.
  - title: Networking and TLS
    url: /guides/networking/
    text: >-
      Wi-Fi, CRuby's sockets, TLS with the certificate checked, and an MQTT
      client that talks to AWS IoT Core.
---

## Three commands to a board

```sh
gem install espinel
espinel new hello --example hello
cd hello && espinel flash monitor
```

All you need is Docker and Ruby. ESP-IDF and Spinel come in a Docker image
that the command pulls the first time you use it. Start with the
[Quick start](getting-started/quick-start/), or see what `require` finds in
[Packages](packages/).
