---
layout: doc
title: What is espinel?
description: Ruby programs compiled ahead of time and run as native code on ESP32 SoCs.
---

espinel is an ESP-IDF project that runs Ruby programs on ESP32 SoCs. Instead
of putting an interpreter on the chip, it compiles your program ahead of time
with [Spinel](https://github.com/yuuu/spinel), a Ruby-to-C compiler. ESP-IDF
then builds that C into firmware, together with Spinel's runtime and
espinel's packages.

```
main.rb ──spinel──▶ main.c ──ESP-IDF (gcc)──▶ firmware ──USB──▶ ESP32-S3
```

## What you get

- **Native code.** Method calls, loops and arithmetic run as compiled C. See
  [Performance](../../reference/performance/) for figures measured on a board.
- **Ruby as you write it on a PC.** Classes, blocks, Hashes, exceptions,
  string interpolation, `require_relative`. Spinel compiles the whole program
  at once, so files are resolved at compile time.
- **Packages for the hardware.** `require "gpio"`, `"i2c"`, `"spi"`,
  `"uart"`, `"pwm"`, `"network"`, `"ssl_socket"`, `"net/mqtt"` and
  [more](../../packages/).
- **More than one program at a time.** Each program in `tasks/` is linked
  with its own copy of the runtime and runs on a FreeRTOS task of its own
  ([Tasks](../../guides/tasks/)).
- **A toolchain in a container.** The `espinel` command runs ESP-IDF and
  Spinel in a Docker image. Flashing and the serial monitor run on your host
  in plain Ruby, so you don't need esptool or Python.

## What it is not

- **Not an interactive shell.** There is no REPL on the chip. You edit,
  build and flash, or run the program under QEMU.
- **Not all of CRuby.** A program has to be one that Spinel can compile
  ahead of time, and a microcontroller has its own limits: 32-bit Integers,
  about 300 KB of RAM, no `Thread`. See [Limits](../../guides/limits/).

## Status

The ESP32-S3 is the SoC espinel has run on, both on boards (the Seeed Studio
XIAO ESP32S3) and under QEMU. The ESP32-C3 builds. The other ESP32 SoCs
have not been tried yet ([Targets](../../reference/targets/)).
