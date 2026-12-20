---
layout: doc
title: espinel command
description: Every subcommand of the espinel gem.
---

The `espinel` gem builds a project in the release image,
`ghcr.io/yuuu/espinel:<the gem's version>`, which carries ESP-IDF, Spinel
and espinel. Writing the firmware to a board and its console run on your
host, over USB.

| Command | |
|---|---|
| `espinel new DIR [--example NAME]` | create a project |
| `espinel examples` | list the examples |
| `espinel build [--target SOC]` | build the firmware into `build/` |
| `espinel set-target SOC` | choose the SoC (regenerates `sdkconfig`, empties `build/`) |
| `espinel qemu [SECONDS]` | build and run it under QEMU (15 seconds by default) |
| `espinel flash [monitor] [--port P] [--baud B]` | build and write it to the board |
| `espinel monitor [--port P] [--no-reset]` | reset the board and show its console (Ctrl-] quits, Ctrl-T Ctrl-R resets) |
| `espinel size`, `menuconfig`, `clean` | ESP-IDF's, on the project |
| `espinel c [TASK]` | the C Spinel generates for `main.rb` (or `tasks/TASK.rb`) |
| `espinel addr2line ADDR...` | decode a panic's backtrace |
| `espinel shell` | a shell in the image, with the project at `/project` |
| `espinel version` | the gem's, the image's, Spinel's and ESP-IDF's versions |

`-C DIR` runs a command in another directory. `ESPINEL_IMAGE` names another
image.

The console is UART0, with USB Serial/JTAG as a second, output-only console:
the board's output reaches USB, but input from USB does not reach the
program.
