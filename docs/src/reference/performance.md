---
layout: doc
title: Performance
description: Benchmarks on an ESP32-S3 against C and R2P2-ESP32.
---

[espinel-bench](https://github.com/yuuu/espinel-bench) runs the same three
benchmarks on an ESP32-S3 at 240 MHz in C, with espinel, and on R2P2-ESP32
(PicoRuby). Medians in µs, measured with espinel at 47952ca
([report](https://github.com/yuuu/espinel-bench/blob/main/REPORT.md)):

| Benchmark       | C       | espinel | espinel, no stack check | R2P2-ESP32 (mruby VM / mruby/c VM) |
| --------------- | ------: | ------: | ----------------------: | ---------------------------------: |
| fib(27)         | 31,056  | 164,366 | 60,528                  | 5,805,610 / 6,155,738              |
| mandelbrot(64)  | 197,231 | 203,012 | 200,487                 | 11,802,188 / 1,144,706             |
| binary_trees(6) | 24,248  | 47,704  | 39,293                  | 398,765 / 158,009                  |

The stack check (`CONFIG_ESPINEL_STACK_CHECK`, on by default) adds work to
every method call: fib runs 2.7 times as fast without it. Without it,
though, a recursion that goes too deep overwrites the heap instead of
raising `SystemStackError`. A project can turn it off in its own
`sdkconfig.defaults`:

```
CONFIG_ESPINEL_STACK_CHECK=n
```
