---
layout: doc
title: Projects
description: The files of an espinel project and what each is for.
---

A project is a directory with a `main.rb`. Everything else is optional:

```
hello/
├── main.rb              # the program
├── sensor.rb            # require_relative "sensor"
├── tasks/
│   └── worker.rb        # another program, started with Task.new(:worker)
├── spin.toml            # packages of your own, by path
└── sdkconfig.defaults   # ESP-IDF settings over espinel's
```

- **Other `.rb` files** are pulled in with `require_relative`. Spinel
  resolves it at compile time, so every file a program uses is compiled into
  the firmware.
- **`tasks/<name>.rb`** files are programs of their own, built into the same
  firmware and started from Ruby with `Task.new(:name)`. See
  [Tasks](../../guides/tasks/).
- **`spin.toml`** declares packages that live elsewhere, under
  `[dependencies]`, as `name = { path = "../my_package" }`. See
  [Path dependencies](../../guides/path-dependencies/).
- **`sdkconfig.defaults`** holds ESP-IDF settings that take precedence over
  espinel's. They take effect only after you remove `sdkconfig` and `build/`.

espinel's own packages are found with `require`, with no setup:

```ruby
require "gpio"
require "machine"

led = GPIO.new(21, GPIO::OUT)  # the XIAO ESP32S3's own LED, lit when low
loop do
  led.low
  Machine.sleep(0.5)
  led.high
  Machine.sleep(0.5)
end
```

## What a build leaves behind

A build keeps `build/`, `sdkconfig` and a compiler cache (`.ccache/`) in the
project. `espinel new` lists them in `.gitignore`. `espinel clean` removes
`build/`.

## Seeing the generated C

```sh
espinel c          # the C Spinel generates for main.rb
espinel c worker   # ... for tasks/worker.rb
```
