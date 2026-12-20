---
title: Tests
description: Host tests of the packages' Ruby, and tests run under QEMU.
sidebar:
  order: 2
---

`rake test` runs both kinds below, the host tests first. `TESTS=` goes to
`rake test:host` or `rake test:qemu`, which name tests differently.

## On the host

```sh
bundle exec rake test:host                  # every test/host/*_test.rb
bundle exec rake test:host TESTS='spi i2c'  # some of them
```

`rake test:host` compiles each `test/host/<name>_test.rb` with Spinel for
the container itself (its gcc, not the ESP toolchain) and runs it there: no
QEMU, no board. The packages' C is replaced by stubs (`test/host/stubs/`),
so what is tested is the Ruby side: the MQTT packets and keep-alive, and
what the peripheral packages hand ESP-IDF and make of its errors.

## Under QEMU

`rake test:qemu` runs every `test/qemu/*.rb` on the emulated ESP32-S3, each
as the program of a firmware of its own, and compares what it prints with
`test/qemu/<name>.rb.expected`. A test fails when its output differs, its
exit status is not 0, it does not build, the chip panics or reboots, or it
does not end within 60 seconds.

```sh
bundle exec rake test:qemu                                  # every test
bundle exec rake test:qemu TESTS='test/qemu/gpio.rb'        # some
bundle exec rake test:qemu TESTS='test/qemu/new.rb' REGEN=1 # write the snapshot
```

```
test/qemu/exceptions.rb ... ok
test/qemu/gpio.rb ... FAIL (output differs; build-test/logs/gpio.log)
    --- expected
    +++ actual
    @@ -1 +1 @@
    -read: 0
    +read: 1
```

The output is stdout and stderr together, less ESP-IDF's log lines. Read a
snapshot written with `REGEN=1` before committing it: nothing else checks
it. The console of each run and its build log are kept in
`build-test/logs/`. `TEST_TIMEOUT` changes the limit and `TEST_TARGET` the
SoC.
