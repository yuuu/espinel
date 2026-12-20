---
title: Setup and Rake tasks
description: Build espinel itself from a checkout, with the Rake tasks.
sidebar:
  order: 1
---

This section is about working on espinel itself, in its repository. To write
programs with espinel, see the [Quick start](../../getting-started/quick-start/)
instead.

## Requirements

- Docker
- Ruby (see `.ruby-version`) and Bundler, for the Rake tasks
- A checkout of [Spinel](https://github.com/yuuu/spinel) next to this
  directory (`../spinel`). Set `SPINEL_CHECKOUT` to use another location.

## Building and running

```sh
bundle install
bundle exec rake image   # build the development image (ESP-IDF v6.1 plus Spinel)
bundle exec rake build   # build the firmware
bundle exec rake qemu    # build and run it under QEMU
bundle exec rake flash   # build and write it to a board over USB
bundle exec rake monitor # reset the board and show its console
bundle exec rake clean   # remove build/, build-test/ and build-host-test/
```

Rebuild the image (`rake image`) whenever the Spinel checkout changes.
Everything that needs ESP-IDF or Spinel runs in the container, as your
user, so `build/` and `sdkconfig` stay yours. Builds go through ccache, kept
in `.ccache/`; `CCACHE=0` builds without it.

The program starts at `lib/main.rb`. `PROJECT=<dir>` builds `<dir>/main.rb`
instead, for `rake build`, `qemu`, `flash` and `c`:

```sh
bundle exec rake set-target TARGET=esp32s3   # once
bundle exec rake flash monitor PROJECT=examples/blink
```

`rake qemu` prints the console for 15 seconds; `rake qemu[30]` (or
`QEMU_SECONDS=30`) runs it longer. `rake flash` and `rake monitor` run on
the host, since Docker on macOS cannot pass a USB device into the
container. They use the [esp_flash](https://github.com/yuuu/esp_flash) gem,
so the host needs no esptool or Python. The port is `PORT=/dev/...`, or the
one connected board.

## Other tasks

| Task | |
|---|---|
| `rake set-target TARGET=<soc>` | switch the SoC to build for |
| `rake clobber` | remove `build/` and the generated `sdkconfig` |
| `rake ccache` | show ccache's statistics |
| `rake size` | show the firmware's memory usage |
| `rake menuconfig` | open menuconfig |
| `rake c` | print the C that Spinel generates for `lib/main.rb` |
| `rake test:host` | run the host tests (see [Tests](../tests/)) |
| `rake test:qemu` | run the QEMU tests (see [Tests](../tests/)) |
| `rake addr2line ADDRS='0x... 0x...'` | decode a backtrace |
| `rake shell` | open a shell in the container |
| `rake exec CMD='...'` | run a command in the container |

## Format and lint

`rake format` rewrites the C (`main/`, `components/spinel/port/`,
`packages/`, `test/`) to `.clang-format` with the image's clang-format, and
corrects the Ruby with RuboCop on the host (`.rubocop.yml`: Layout and Lint
cops only). `rake lint` checks the same without changing anything and fails
on any difference; CI runs it on every pull request.
