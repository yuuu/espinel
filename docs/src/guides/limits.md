---
layout: doc
title: Limits
description: What differs from CRuby on a PC, and the memory and flash a program has.
---

## Ruby

- **Spinel compiles the whole program ahead of time.** Every file is
  resolved at compile time (`require_relative`, `require` of a package), and
  the program has to be one that Spinel can compile. `espinel c` shows the
  C it generates.
- **Integers are 32-bit**, the pointer width of the ESP32.
- **No `Thread`, and no `Fiber`.** Use [tasks](../tasks/) to run code
  at the same time.
- **A program ends, it does not restart.** `exit`, `exit!`, `abort` and an
  uncaught exception end the program with `spinel_main returned <status>`,
  and the other tasks go on. The program is not run again until the next
  boot.

## Memory

- **About 300 KB of heap** with internal RAM only. Spinel's objects are
  large here: 500 short Strings in an Array take about 70 KB.
- **The main program runs on a 32 KB stack.** At the top level it already
  uses about 5 KB, and `p` and `inspect` briefly take 4 KB more.
- **A deep recursion raises `SystemStackError`** 6 KB before the end of the
  stack. This check (`CONFIG_ESPINEL_STACK_CHECK`, on by default) slows
  method calls down. Without it, a recursion that goes too deep overwrites
  the heap instead.
- **`GC.start` does not reclaim objects made by top-level code.** Work done
  inside methods is reclaimed. An ordinary collection also sweeps old
  objects only every eighth time.
- **When a `malloc` fails**, an object allocation runs a full collection
  and tries once more. Any other failed allocation (an Array's or a Hash's
  storage, for example) ends the program.

`require "memory"` and `Memory.report` show the heap, the stack and the
collector while the program runs.

## Flash

The app partition is 1.5 MB. A plain MQTT program is about 780 KB, and one
with TLS about 1 MB.

## QEMU

QEMU emulates the ESP32-S3's CPU, memory, timers and an Ethernet device,
but not its Wi-Fi, GPIO, I2C or SPI, nor the PWM output. A program that
uses them starts, but it cannot be tried in full there.
