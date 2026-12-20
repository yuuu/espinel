# espinel (the command)

Builds Ruby programs for ESP32 SoCs with
[espinel](https://github.com/yuuu/espinel): Ruby compiled ahead of time by
Spinel, on ESP-IDF. The compiler and ESP-IDF come in a Docker image
(`ghcr.io/yuuu/espinel:<the gem's version>`, pulled on first use); writing
the firmware to a board and its console run on this host, over USB.

Requires Docker and Ruby 3.2 or later. The ESP32-S3 is the SoC espinel has
been run on, and the one a new project is built for.

```sh
gem install espinel
espinel new hello            # a main.rb, or --example NAME (espinel examples)
cd hello
espinel qemu                 # build and run it on an emulated ESP32-S3
espinel sim --virtual-time   # or on the simulator, built for this host
espinel flash monitor        # build, write it to the attached board, show its console
```

A project is a directory with a `main.rb`. Beside it:

- other `.rb` files, pulled in with `require_relative`
- `tasks/<name>.rb`, programs of their own started with `Task.new(:name)`
- `spin.toml`, whose `[dependencies]` add packages of your own,
  `name = { path = "../my_package" }`
- `sdkconfig.defaults`, ESP-IDF settings over espinel's (they take effect
  once `sdkconfig` and `build/` are removed)

espinel's own packages (`gpio`, `i2c`, `spi`, `uart`, `pwm`, `network`,
`ssl_socket`, `net/mqtt`, ...) are found with `require`; see espinel's
README for what each provides.

| Command | |
|---|---|
| `espinel new DIR [--example NAME]` | create a project |
| `espinel examples` | list the examples |
| `espinel build [--target SOC]` | build the firmware into `build/` |
| `espinel set-target SOC` | choose the SoC (regenerates `sdkconfig`, empties `build/`) |
| `espinel qemu [SECONDS]` | build and run it under QEMU (15 seconds by default) |
| `espinel sim [--virtual-time] [--time S] [--inputs FILE] [--trace DEST] [-- ARGS]` | run it on the simulator, built for this host (`gpio` and `machine` only; see espinel's README) |
| `espinel flash [monitor] [--port P] [--baud B]` | build and write it to the board |
| `espinel monitor [--port P] [--no-reset]` | reset the board and show its console (Ctrl-] quits, Ctrl-T Ctrl-R resets) |
| `espinel size`, `menuconfig`, `clean` | ESP-IDF's, on the project |
| `espinel c [TASK]` | the C Spinel generates for `main.rb` (or `tasks/TASK.rb`) |
| `espinel addr2line ADDR...` | decode a panic's backtrace |
| `espinel shell` | a shell in the image, the project at `/project` |
| `espinel version` | the gem's, the image's, Spinel's and ESP-IDF's versions |

`-C DIR` runs a command in another directory. A build keeps `build/`,
`sdkconfig` and a compiler cache (`.ccache/`) in the project; `espinel new`
lists them in `.gitignore`. `ESPINEL_IMAGE` names another image.

## License

MIT. The image also carries ESP-IDF (Apache-2.0), Spinel (MIT) and other
software under their own licenses; see espinel's `THIRD_PARTY.md`.
