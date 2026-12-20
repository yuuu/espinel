---
layout: doc
title: Targets
description: The ESP32 SoCs espinel builds for, and how to choose one.
---

| SoC | Status |
|---|---|
| ESP32-S3 | runs, on boards (XIAO ESP32S3) and under QEMU |
| ESP32-C3 | builds; under QEMU, a program that uses `network` stops before it starts |
| Other ESP32 SoCs | not tried yet |

A new project is built for the ESP32-S3. `espinel set-target SOC` (or
`espinel build --target SOC`) switches the SoC. It regenerates `sdkconfig`
and empties `build/`, and the target stays until you change it again.

The pulse counter needs a PCNT unit, which the ESP32-C2 and -C3 do not have.
