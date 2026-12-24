# CLAUDE.md

An ESP-IDF (v6.1) project that runs Ruby compiled by Spinel, a Ruby AOT
compiler, on the ESP32-S3. Usage is in README.md. Plans and findings are
kept in a separate work log, not in this repository.

## Rules

- Write everything in this repository in English: code, comments, commit
  messages, docs.
- Do not modify the Spinel checkout (`../spinel`, `/opt/spinel` in the
  container). Supply what ESP-IDF lacks from `components/spinel/port/`. When
  a problem can only be fixed in Spinel itself, work around it here and note
  the cause.
- Build and run only through the Rake tasks (`bundle exec rake -T`), which
  run ESP-IDF and Spinel in the Docker image. QEMU stands in for the board;
  when a board is attached on USB, `rake flash` and `rake monitor` reach
  it from the host (Docker on macOS cannot pass USB devices through).

## Layout

- `Rakefile`: host-side tasks. `container` runs a command in the image as
  the host user with the project mounted at `/project`; a new task that
  needs ESP-IDF or Spinel goes through it. The target SoC is whatever
  `sdkconfig` records (`rake set-target`, or `TARGET=` on `rake build`;
  ESP-IDF's default, `esp32`, when there is no `sdkconfig`).
  `sdkconfig.defaults` must not name `CONFIG_IDF_TARGET`: `idf.py
  set-target` refuses a target that differs from it. Per-target settings go in `sdkconfig.defaults.<target>`.
- `rake flash` and `rake monitor` use the esp_flash gem (yuuu/esp_flash on
  GitHub and RubyGems, a plain-Ruby ROM loader client and serial monitor).
  They read the chip, images and baud rate from `build/flasher_args.json`
  and `build/project_description.json`. Fix the gem there, not here.
- `rake format` / `rake lint`: the image's clang-format-20 (Ubuntu
  24.04's package, installed by the Dockerfile) on our C (`main/`, `components/spinel/port/`, `packages/`, `test/`;
  `.clang-format`) and RuboCop on the host on the Ruby (`.rubocop.yml`, Layout and
  Lint only: Style rewrites can produce Ruby Spinel rejects). CI fails on
  any difference, so run `rake format` before committing. Keep a block
  laid out by hand between `/* clang-format off */` and `on` (the
  one-line stubs in `sp_esp.c`).
- `docker/Dockerfile`: `espressif/idf:v6.1` (QEMU included) plus Spinel
  built from the `spinel` build context (with the prism gem, which Spinel's
  build runs Ruby generators with, and `make deps`), and Spinel's host
  runtime archive for the host tests. Sets `SPINEL_DIR=/opt/spinel` and
  puts `spinel` on `PATH`.
- What users get (README's Getting started and Releasing): the release
  image, `docker/release.Dockerfile` on the development image (`BASE`),
  with `main/`, `components/`, `packages/`, `examples/` and the top
  `CMakeLists.txt` at `/opt/espinel` (`rake release:image`), and the
  `espinel` gem in `cli/` (`cli/lib/espinel/cli.rb`), which builds with
  the image tagged with its own version. It mounts a project at `/project`
  and its dependencies at `/project-deps/<name>`, and runs `idf.py -C
  /opt/espinel -B /project/build` with `SDKCONFIG` and a
  `sdkconfig.defaults` of the project's own; flash and monitor run on the
  host, as `rake flash` does. The image sets `IDF_COMPONENT_MANAGER=0`
  (it would write `dependencies.lock` into `/opt/espinel`) and its own
  entrypoint, which hides ESP-IDF's activation output. A `v<version>` tag
  (the gem's) publishes both from CI's `publish` job; the `release` job
  builds and runs projects with them on every push. A change to how a
  build is invoked goes in both the Rakefile and the gem.
- `docs/`: the documentation site (Bridgetown, its own `Gemfile` and
  `package.json`; `bundle exec rake` in `docs/` builds it into
  `docs/output/`, with Pagefind's search index), published on Cloudflare
  Pages (https://espinel.pages.dev), which builds it from `docs/` itself;
  `.github/workflows/docs.yml` only checks that it builds. Kept apart from
  the rest so it can move to a repository of its own: it builds nothing
  of the firmware's and the top Rakefile does not touch it. Pages are
  `docs/src/**/*.md`, listed in `docs/src/_data/sidebar.yml` and linked to
  each other with relative links (the site's URL is set in
  `docs/config/initializers.rb` alone). What a user sees there (packages,
  examples, the command) changes with the README.
- `LICENSE`: MIT. `cli/LICENSE` is a copy for the gem (a gem packs only
  files under its own directory); change both. `THIRD_PARTY.md` lists what
  else the image carries and where its terms are; the release image
  copies both files to `/opt/espinel`.
- `lib/main.rb`: the Ruby entry point by default. Other files in `lib/` are
  reached with `require_relative`, which Spinel resolves at compile time.
  `tasks/<name>.rb` beside the entry point are programs of their own,
  started by `Task.new(:name)` (`packages/task`).
- `examples/<name>/main.rb`: published programs for the XIAO ESP32S3. List
  each in README.md.
- `PROJECT=<dir>` (any directory with a `main.rb`, `examples/<name>` or
  the user's own) makes `<dir>/main.rb` the entry point: the Rakefile passes
  it to `idf.py` as `-DESPINEL_MAIN=` on every build (`lib/main.rb` without
  it), so the cached value never outlives the call. A directory outside the
  checkout is mounted at `/ruby-project<its host path>` in the container,
  so two of them never share an entry point (ninja would keep the first's
  C when the second's files are older).
- A project's `spin.toml` (beside its `main.rb`) declares path dependencies,
  `name = { path = "..." }` under `[dependencies]`, relative to the project
  (`Espinel::SpinToml` in `cli/lib/espinel/spin_toml.rb`, shared by the
  Rakefile and the gem, a parser for that form only; git and index sources
  are refused). `main/CMakeLists.txt` refuses a dependency named as a
  bundled package, for the gem, which does not know them. A dependency's own `spin.toml` is
  followed. Each is mounted read-only at `/ruby-deps<project's host
  path>/<name>`, and that directory goes to `idf.py` as `-DESPINEL_DEPS=`
  on every build (empty without dependencies), so the -I root names each
  package by its dependency name whatever its directory is called.
  `main/CMakeLists.txt` adds it to every program's `spinel -I`, compiles
  its `*/*.c` and `*/*/*.c` as `packages/`' C, and adds its `.rb` to the
  programs' DEPENDS. A dependency may not share a bundled package's name.
  `test/path_deps/app` (in `rake build:all`) uses two.
- `packages/<name>/`: spin-package layout (`<name>.rb`, `spin.toml`, carried
  `.c`). `require "<name>"` finds them through `spinel -I packages`; their
  `.c` files are compiled into the `main` component, whose `PRIV_REQUIRES`
  must list the ESP-IDF components they use. Keep ESP-IDF enums and macros
  on the C side behind plain `int`/`double` functions instead of copying
  values into Ruby.
  A package's C is linked once for the whole firmware, and every VM
  calls the same copy, so it never names Spinel's globals (a VM's are
  local to it; a reference shows up as undefined at the final link). A
  static would be shared by every VM at once. What a package keeps
  between calls belongs, where it can, to the Ruby object: an `IO::Buffer`
  it owns, passed as a `:ptr` (the GC frees it with the object), and
  `at_exit` for what C allocates behind it (a VM runs its own handlers).
  Not `ObjectSpace.define_finalizer`: with one, Spinel checks for
  finalizers in every method and loop of the program and links its
  generic callables, about 95 KB of flash (MQTT over TLS no longer fit
  1.5 MB). Bytes go back the same way, written to a buffer Ruby passes
  and read with `get_string` (BINARY), so `mbedtls` and `ssl_socket` need
  nothing of the VMs. Otherwise it reaches the calling program's VM
  through the spinel component's `espinel_vm.h`: `espinel_ffi_bin_len(n)` for a
  `:binstr` return's length, `espinel_vm_current()` for the VM's GC
  figures and stack, and `espinel_vm_local(key, size, fini)` for what it
  keeps for one program between calls, freed when the program ends.
  Peripheral packages follow the mruby / mruby/c peripheral interface guide
  (github.com/mruby/microcontroller-peripheral-interface-guide): its class
  names, methods and keyword parameters. An `esp_err_t` other than `ESP_OK`
  raises `ArgumentError` from a setup, `IOError` from a transfer.
  A feature with a slash resolves to `packages/<dir>/<name>/<name>.rb`
  (`require "net/mqtt"`: `packages/net/mqtt/mqtt.rb`); Spinel's own
  `net/http` is still found, as `-I` is searched file by file.
- `test/host/<name>_test.rb`: host tests, plain programs that check
  themselves with `support/assert.rb` (`test`, `assert`, `assert_equal`,
  `assert_raises`, and `finish`, which exits 1 on a failure).
  `tools/host_test.rb` (`rake test:host`, in the container) compiles each
  with `spinel -I packages ... --link build-host-test/libespinel_stubs.a`
  for the container's gcc and runs it. `spinel -I packages` takes only a
  package's Ruby (its `.c` is compiled by `main/CMakeLists.txt`, never by
  Spinel), so the C a test gets is `test/host/stubs/<pkg>_stub.c`: the
  package's `espinel_*` functions with ESP-IDF's values, plus `stub_*`
  functions a test binds with `ffi_func` to read back what was passed and
  make the next call fail (`esp_err_stub.c` has `esp_err_to_name`). Stub
  state lasts for the whole program. The image builds Spinel's host
  runtime (`lib/libspinel_rt.a`) for these alone. The host's Integers are
  64-bit, the ESP32's 32-bit; MQTT's clock is `Net::MQTT.now`, which a test
  redefines.
- `test/qemu/*.rb`: tests, each built as the entry point (`-DESPINEL_MAIN`,
  as `PROJECT=` does) and run under QEMU by `rake test:qemu`
  (`tools/qemu_test.rb`, run in the container), which diffs the output with
  `test/qemu/<name>.rb.expected` (`REGEN=1` writes it; review every change
  by hand). The test build lives in `build-test/` with its own `sdkconfig`
  (`test/qemu/sdkconfig.defaults` added), whose
  `CONFIG_ESPINEL_TEST_MARKERS` makes `components/spinel/vms.c` print
  `=== espinel test begin ===` before the main program and
  `=== espinel test end, status <n>` after it (a task's output comes
  between them only while the main program runs); the output between them,
  less ESP-IDF's log lines, is what is compared, and QEMU is stopped on the
  second marker, a panic or a reboot. CI: the `qemu` job of
  `.github/workflows/ci.yml`. `rake test` runs `test:host`, then
  `test:qemu`; it refuses `TESTS`, which the two read differently.
- `main/`: the application. It compiles every program, the entry point
  (`ESPINEL_MAIN`) and each `tasks/<name>.rb` beside it, to C at build
  time (`spinel -I packages ... -c --cc=<target gcc>`), and links each
  into a VM (`espinel_add_vm`): one relocatable object (`gcc -r`) of its
  generated C, the spinel component's `vm/vm.c` (`espinel_vm_entry`,
  whole), the members of `espinel_vm_support` and of `espinel_rt` it
  needs, with every symbol made local but
  `espinel_vm_<name>_run` (`objcopy --keep-global-symbol`). So each VM has
  its own copy of Spinel's globals and runs on its own FreeRTOS task at
  once with the others. The generated `main` is renamed with
  `-Dmain=spinel_main`. It also generates the table of VMs
  (`vm_table.c`). `main.c` only sets the console up and starts "main"
  through the spinel component with a 32 KB stack (the main task's 3.5 KB
  is too small); the others start from Ruby (`Task.new`).
- `components/spinel/`: Spinel on ESP-IDF, the runtime and the VMs. Its C
  is linked one of two ways:
  - Once for the whole firmware, the component itself: `port/`, and
    `vms.c`, the table of VMs and the FreeRTOS tasks they run on
    (`include/espinel_vm.h`: the packages' C reaches the calling
    program's VM through it, and `task.rb` starts and waits for VMs with
    it). Such code must keep no state of one Ruby program's in a static:
    two VMs call it at once. The packages keep it in memory the Ruby
    object owns, or with `espinel_vm_local`; `nanosleep` keeps its timer
    and semaphore in `__thread`.
  - Into each VM's object: Spinel's runtime (`RT_MEMBERS` and `RE_SRC`
    of Spinel's Makefile, which the list in `CMakeLists.txt` must
    mirror), compiled from `$SPINEL_DIR/lib` as it is into the archive
    `espinel_rt`; Spinel's own packages' C, which call the runtime
    (`espinel_vm_support`); and `vm/vm.c` (`espinel_vm_entry`, an
    INTERFACE library whose source each VM compiles with its own
    `ESPINEL_VM_RUN`; never in the component's `SRCS`, where it would take
    `malloc` and `exit` over for the whole firmware). `vm/vm.c` takes
    `atexit`, `exit` and `_exit` over for the VM (a VM's exit runs its own
    handlers and returns from its run function), and
    `malloc`/`calloc`/`realloc`, which on failure ask every VM to collect
    at its next allocation (`espinel_task_pressure` lowers their
    `sp_gc_threshold`) and try again for a second. It holds the GC's
    budget, the stack check, and the run function, which fills in the VM's
    `espinel_vm`, seeds `Kernel#rand`, sets the GC's budget and the stack
    check up, runs the program, and after it drops the roots and collects
    until a full cycle has run, freeing the program's objects.
  - `Kconfig`: `CONFIG_ESPINEL_STACK_CHECK` and
    `CONFIG_ESPINEL_TEST_MARKERS`.
  - Headers: `port/*.h`, then Spinel's `lib/newlib/` (its headers for a
    newlib or picolibc board), are searched before the toolchain's and
    lwIP's, each `#include_next`-ing the next. `lib/newlib` declares what
    the C library or lwIP leaves out and defines inline the calls that
    only fail (`mmap`, `*context`, `ioctl`), and on picolibc the line
    readers and `__freadahead`; `port/` keeps what is ESP-IDF's own
    (`time.h`'s CPU clocks, `netdb.h`'s `LWIP_NETDB_HAS_GAI_STRERROR`).
    Spinel's `libspinel_newlib.a` (`sp_newlib.c`) is not linked:
    `sp_esp.c` defines those calls instead, and the link takes ESP-IDF's
    where it has one.
  - `port/sp_esp.c`: the missing POSIX calls, each failing the way an
    unsupported call fails on POSIX (`-1`/`errno`), so the runtime takes
    the fallback it already has. Its `poll`, built on `select`, replaces
    ESP-IDF's (`sys/poll.h`, whose `POLL*` values it uses), and answers a
    character device writable at once: `select` never reports the console
    writable, and Spinel polls before each write to `$stderr`.
  - `port/sp_esp_config.h`: `-include`d into the runtime and the generated
    C. Holds `SP_NO_SIGNALS`, `SP_HAVE_GETENTROPY` (SecureRandom from
    the chip's RNG) and the shrunken static table and pool sizes
    (`SP_GC_STACK_MAX`, `SP_POOL_DEFAULT_MAX` and others). Both halves
    of the program must see the same values, which is why it is a PUBLIC
    compile option.

Before adding a stand-in, look in Spinel's `lib/newlib/` (`docs/newlib.md`)
first: what is not ESP-IDF's own belongs there, as a Spinel pull request.
Spinel's wasm32-wasi port (`../spinel/lib/wasi/`, `docs/wasm.md`) is the
other model.

## Things to know

- The runtime and the generated C are compiled with `-w`: ESP-IDF's
  `-Werror=all` fails on Spinel's code, which Spinel builds with
  `-Wno-all`.
- The runtime (`espinel_rt`) is compiled with `-Os`, the generated C and
  the rest of Spinel's C with `-O2`: with an `-O2` runtime,
  `examples/aws_iot` (Spinel 0f4b9bab) overflowed the 1.5 MB partition by
  about 54 KB; with `-Os` about 60 KB stay free.
- The generated `main` is renamed rather than built with `--ext-init`
  (a library entry): an ext-init's top level drops an
  `if __FILE__ == $0` block and leaves the `at_exit` hooks to the C
  library's exit, which a program here that ends by returning never
  calls.
- The packages' public methods carry inline RBS signatures (`#:`, Spinel's
  `docs/inline-rbs.md`), as documentation and for flash: one changes the
  generated C only where inference alone boxes the value (a keyword
  defaulting to `nil`, a splat, `**options`). An internal method gets one
  only when it changes the generated C for the better; `spinel
  --warn-widen` lists the candidates and `--no-inline-rbs` builds without
  any. The examples have none: users need not write them.
- A value of the wrong class given to a signature raises `TypeError`, with
  two exceptions, where it is silently converted (a Symbol becomes `""`): a
  keyword filled from a caller's `**options`, and an attribute declared
  `String?`. So a text keyword is `top` and goes through `to_s`
  (`Net::MQTT.text`), and an attribute for one has no type. Write `top` as
  well for what may be an Integer or a Float: it leaves the slot to
  inference. Narrowing a published signature breaks callers.
- `mmap` always fails here, so the slab allocator is off (every object is a
  `malloc`), `sp_main_stack_run` runs the program on the calling task's
  stack, and `Fiber` cannot get a stack. Thread is not supported.
- Integers are 32-bit (`sp_int` is the pointer width).
- Spinel catches a C stack overflow with SIGSEGV on a guard page; there is
  neither here. With `CONFIG_ESPINEL_STACK_CHECK` (on by default) the
  generated C is built with `-finstrument-functions`, and
  `components/spinel/vm/vm.c` raises `SystemStackError` 6 KB short of the Ruby
  task's stack end. Without it a deep recursion silently overwrites the
  heap. The check makes method calls slower.
- The C library is picolibc, ESP-IDF's default since v6.0
  (`CONFIG_LIBC_NEWLIB` still builds: `port/` keeps both behind
  `#if`). Its `fflush(NULL)` dereferences the NULL, so the spinel
  component links with `--wrap=fflush` and `sp_esp.c` flushes stdout and
  stderr for it (a File never closed loses its buffer at exit).
  `getline` and `getdelim` are `lib/newlib/stdio.h`'s, not picolibc's,
  which answers 0 at the end of the stream and can write its NUL past the
  buffer. `signal` is picolibc's (it shares an object with `raise`). termios (`IO#raw`, `IO#noecho`) needs
  `CONFIG_VFS_SUPPORT_TERMIOS`, off by default since v6.0.
- The C library here has no `nanosleep`; `port/sp_esp.c` builds it on an
  `esp_timer` one-shot, so `Kernel#sleep` and `Machine.sleep` block the
  task (other tasks run) and wake at the microsecond. ESP-IDF's `usleep`
  busy-waits anything under a tick.
- A program that reaches more of the runtime can need a POSIX call not
  stubbed yet, showing up as a link error (`lstat` first did with
  `machine`, whose argument is an Integer or a Float; `gethostname` with
  `Socket.gethostname`). Add it to `port/sp_esp.c`.
- Networking: sockets are Spinel's `require "socket"` (`sp_net.c`) on
  lwIP; `packages/network/` only brings an interface up (Wi-Fi with
  PicoRuby's `Network::WiFi` interface, an access point of the chip's own
  with `Network::WiFi::AccessPoint`, and QEMU's OpenCores Ethernet,
  `CONFIG_ETH_USE_OPENETH`, which `idf.py qemu` always attaches). Under
  QEMU `esp_wifi_start` never returns (no RF to calibrate), so Wi-Fi is
  tried on a board only. On the ESP32-C3 under QEMU a program that links
  the Wi-Fi driver (any use of `network`) stops before `app_main`; sockets
  alone run there. lwIP's `getaddrinfo` answers `EAI_FAIL` for every
  DNS failure. `Addrinfo.tcp` not resolving a name and `TCPSocket.open`
  refusing a block are Spinel's, on any host.
- `packages/mbedtls/`: ESP-IDF v6 carries Mbed TLS 4, which drops the old
  primitives (`mbedtls_sha256_*`, `mbedtls_aes_*`, `mbedtls_gcm_*`, RNG
  callbacks) for PSA Crypto. No context lives in memory of its own, and a
  PSA multipart operation cannot outlive a call (ESP's PSA drivers
  `malloc` theirs, which nothing would free). Digest/HMAC/CMAC/Cipher keep
  their state, and the buffer their results are written to, in
  `IO::Buffer`s the Ruby object owns: SHA-1/SHA-256 on the
  SHA peripheral through `sha/sha_core.h` (the state saved between calls,
  as ESP's PSA driver does), AES and GCM through `aes/esp_aes.h` and
  `aes/esp_aes_gcm.h` (plain structs); HMAC and CMAC are built on those. A
  key is kept as its PEM and parsed by every call; a generated key is made
  with `psa_generate_key`, copied into a `mbedtls_pk_context` and
  destroyed in the same call. Whether a PEM is a private key's is read
  from the armor Mbed TLS writes. Spinel's `Base64.decode64` answers UTF-8 where CRuby's
  answers ASCII-8BIT, so its result compares unequal to the binary Strings
  the package returns until `.b`.
- `packages/ssl_socket/`: a TLS session lives in an `IO::Buffer` the
  SSLSocket owns (the contexts point into it; it is never resized). What
  Mbed TLS allocates for it (about 20 KB) is freed by `close`, or when the
  program ends (an `at_exit` over `ESPSSL::OPEN`, which only frees: the
  descriptor may be closed by then, or another socket's). Sessions run over the
  TCPSocket's descriptor with `send`/`recv`, waiting with `select`
  (Spinel's sockets are blocking; a deadline is waited on before each
  call). With no CA the config is
  attached to ESP-IDF's certificate bundle; its verify callback refuses a
  chain with `MBEDTLS_ERR_X509_FATAL_ERROR` and no flags, hence the
  message `ssl_socket.c` substitutes. `HAVE_TIME_DATE` is off, so dates
  are not checked. To test verification, badssl.com's hosts (example.com's
  certificate also names `*.example.org`), and give `hostname=` even with
  `VERIFY_NONE`: servers refuse a handshake without SNI.
- With `SP_ONE_STRING` a String is a GC object: the object budget covers
  strings, and the string heap's thresholds (`sp_str_threshold`) are never
  read.
- `packages/net/mqtt/` is Ruby only, after picoruby-net-mqtt. `Client`
  (`mqtt.rb`) keeps the session and the public interface and delegates to
  `Packet` (building, encoding, reading and taking apart packets; no I/O),
  `Connection` (TCP or TLS to the broker) and `KeepAlive` (when to ping).
  It does not require `ssl_socket`: every use of `SSLSocket` is in
  `Connection` (and `Client#tls_context`) under `defined?(SSLSocket)`,
  which Spinel folds at compile time, so a program that does not require
  `ssl_socket` itself has no TLS code (a plain MQTT program is about
  780 KB, with TLS about 1 MB). The TCP and TLS sockets are separate
  ivars, never one of two classes. A PUBLISH that comes while an
  acknowledgement is awaited is queued for `receive`.
- The app partition is 1.5 MB (`CONFIG_PARTITION_TABLE_SINGLE_APP_LARGE`):
  a program with TLS does not fit 1 MB.
- QEMU runs inside the container, so its 10.0.2.2 is the container, not
  the host. A server on the host (a broker started with
  `docker run -p 1883:1883 eclipse-mosquitto`, say) is reached at the
  Docker bridge's gateway, 172.17.0.1 by default.
- `packages/memory/` reads the calling VM's stack size, its
  `SystemStackError` limit (`vm/vm.c`) and Spinel's `sp_gc_bytes`,
  `sp_gc_threshold` and `sp_gc_stat_*` through `espinel_vm_current()`.
  At the top level the program already uses about 5 KB of stack, and
  `p`/`inspect` briefly take 4 KB more (`sp_sprintf`).
  `GC.start` runs an ordinary cycle, which sweeps the old generation only
  every eighth time: what survived a collection and died since can stay.
- XIAO ESP32S3 pins: D0-D5 are GPIO1-6, D6/D7 GPIO43/44 (UART0, the
  console), D8-D10 GPIO7-9. `gpio_reset_pin` turns the pull-up on, so
  `espinel_gpio_setup` always sets the pull mode it is given.
- QEMU does not emulate the ESP32-S3's GPIO: writes are dropped and every
  GPIO register reads 0, so only that the calls succeed can be checked
  there. `esp_rom_delay_us` counts CPU cycles and runs about 4x long under
  QEMU; time with `esp_timer`, as `machine` does.
- QEMU does not emulate the ESP32-S3's I2C either: a probe times out
  (`ESP_ERR_TIMEOUT`) and the transfers after it fail with
  `ESP_ERR_INVALID_STATE`, so QEMU checks only that the errors raise.
- QEMU does not emulate the ESP32-S3's SPI2 or SPI3: the bus and device
  set up, and the first transfer never returns. The `spi` package's Ruby
  side is tested on the host instead (`test/host/spi_test.rb`).
- LEDC (the `pwm` package) sets up without an error under QEMU, so the
  timer and channel bookkeeping can be checked there, but not the output.
- ESP-IDF's `_exit` is `abort()`, a panic and a reboot. Each VM's
  `vm/vm.c` defines `exit()` and `_exit()` to run its `atexit` handlers
  (not for `_exit`), flush, and return from the VM's run function, so
  `exit`, `exit!`, `abort` and an uncaught exception end with `spinel_main
  returned <status>` (`[<name>] spinel_main returned ...` for a task) and
  the other VMs go on. A VM is not run again: Spinel's state is not reset.
- Memory: about 320 KB of free heap with internal RAM only. A VM costs
  its stack plus about 5 KB; about 8 KB stays after it ends. Spinel's
  objects are large here (500 short Strings in an Array take about 70 KB),
  so two VMs that both churn can still run out together (two that each
  keep 300 SHA-256 hex digests do). A VM's stack is one heap block: after
  churn the heap can hold the room in pieces only, so programs start
  their tasks first. Spinel's GC thresholds (256 KB each for objects and
  strings) are sized for a desktop (`vm/vm.c` caps them by the
  free heap, shared out among the VMs running). An object whose `malloc`
  fails runs a full collection of its VM and tries once more; any other
  failed `malloc`/`realloc` (an Array's or a Hash's storage, say) ends the
  program (`sp_oom_die`) without collecting. Objects made by top-level
  code are not reclaimed by `GC.start` (on any host); work done inside
  methods is.
- New `sdkconfig.defaults` entries take effect only after deleting
  `sdkconfig` (and `build/`). Components that need `esp_psram` and the like
  must list it in their `REQUIRES`.
- `container` turns on ESP-IDF's ccache (`IDF_CCACHE_ENABLE`, cache in
  `/project/.ccache`) for every command, not only `idf.py build`: CMake
  caches the setting, and a call that differs makes it reconfigure.
- `UART.new(0)` reuses the console's driver (main.c) and applies its
  settings to the console, the guide's 9600 baud default included.
- Debugging a crash: decode the backtrace with
  `rake addr2line ADDRS='<addrs>'`.
- The console is UART0 (what QEMU shows) with USB Serial/JTAG as a
  secondary, output-only console. `rake monitor` resets the board with the
  port held open; the USB Serial/JTAG reset does not re-enumerate, and
  reopening the port after a reset loses the program's first lines.
- Only the ESP32-S3 has been run (QEMU and a board). The ESP32-C3 builds;
  the other SoCs of issue #1 have not been tried.
- `rake qemu` prints from the ROM banner on, dropping the image's ESP-IDF
  activation output; `rake exec CMD='timeout 15 idf.py qemu </dev/null'`
  shows everything. `idf.py qemu monitor` needs a TTY.
- To inspect what Spinel generates, use `rake c` (`TASK=<name>` for a
  task's program).
- QEMU runs both cores of the ESP32-S3: an unpinned VM moves between them,
  and `Task.new(core: 0)` pins one.
