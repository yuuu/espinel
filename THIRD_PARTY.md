# Third-party software

espinel itself is under the MIT License (`LICENSE`). The release image
(`ghcr.io/yuuu/espinel`) also carries the software below, each under its
own license, and a firmware built with it contains parts of the first two.
Whoever distributes such a firmware takes on their notice requirements.

| Software | License | Where its terms are in the image |
|---|---|---|
| [ESP-IDF](https://github.com/espressif/esp-idf), with its components (FreeRTOS, lwIP, Mbed TLS, picolibc and others) | Apache-2.0; its components under their own | `/opt/esp/idf/LICENSE`, and each component's directory under `/opt/esp/idf/components/` |
| [Spinel](https://github.com/matz/spinel), the compiler and its runtime | MIT | `/opt/spinel/LICENSE`; the parsers it vendors in `/opt/spinel/vendor/` |
| The ESP-IDF image (`espressif/idf`): toolchains, QEMU, Python packages | their own | under `/opt/esp/` |
| Ubuntu packages (Ruby, clang-format) | their own | `/usr/share/doc/<package>/copyright` |

Several packages (`network`, `mbedtls`, `ssl_socket`, `net/mqtt`,
`pulse_counter`) follow the interfaces of
[PicoRuby](https://github.com/picoruby/picoruby)'s gems (MIT), and the
peripheral packages the
[mruby / mruby/c peripheral interface guide](https://github.com/mruby/microcontroller-peripheral-interface-guide);
their code is espinel's own.
