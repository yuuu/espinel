---
layout: doc
title: Quick start
description: Install the espinel command and run a Ruby program under QEMU or on a board.
---

## Requirements

- Docker
- Ruby 3.2 or later
- For a board: an ESP32-S3 on USB (the examples are written for the Seeed
  Studio XIAO ESP32S3)

You don't need ESP-IDF, Spinel, esptool or Python on your machine. They come
in the release image, `ghcr.io/yuuu/espinel:<version>`, which the command
pulls the first time you use it.

## Install

```sh
gem install espinel
espinel version
```

## Create a project

```sh
espinel new hello --example hello
cd hello
```

`espinel new DIR` creates a project whose `main.rb` prints a few lines. `--example NAME`
starts from one of the [examples](../../reference/examples/) instead, and
`espinel examples` lists them.

## Run it under QEMU

```sh
espinel qemu
```

This builds the firmware and runs it on an emulated ESP32-S3 for 15 seconds
(`espinel qemu 30` runs it longer). QEMU does not emulate Wi-Fi, GPIO, I2C or
SPI, but plain Ruby, tasks and sockets over Ethernet do run.

## Run it on a board

```sh
espinel flash monitor
```

This builds the firmware, writes it to the board attached over USB, and
shows its console from the reset onwards. Use `--port /dev/...` when more
than one board is connected. In the monitor, Ctrl-] quits and Ctrl-T Ctrl-R
resets the board.

## Next steps

- [Projects](../projects/): what goes in a project besides `main.rb`.
- [Peripherals](../../guides/peripherals/): blink an LED, read a sensor.
- [Networking](../../guides/networking/): join Wi-Fi and talk TLS and MQTT.
