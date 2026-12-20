# ESP-IDF v6.1 (with qemu-xtensa) plus a host build of the Spinel compiler.
# The Spinel tree comes in as the `spinel` build context:
#   docker build --build-context spinel=../spinel -f docker/Dockerfile .
FROM espressif/idf:v6.1

# Spinel's host build needs a C compiler, make and curl (all in the image),
# plus the prism gem for the Ruby generator of
# lib/spinel_rt_responds_generated.h; the image's Ruby 3.2 lacks it.
# clang-format-20 (Ubuntu 24.04's package) is what rake format and rake lint
# run on our C.
RUN apt-get update \
 && apt-get install -y --no-install-recommends ruby-dev clang-format-20 \
 && rm -rf /var/lib/apt/lists/* && gem install --no-document prism -v 1.9.0

# The host checkout's build outputs are left out and rebuilt here; `make deps`
# fetches the vendored parsers if the checkout has not. The firmware compiles
# Spinel's runtime with the ESP toolchain itself; lib/libspinel_rt.a is the
# host build of it, which `rake test:host` links its test programs with.
COPY --from=spinel . /opt/spinel
RUN cd /opt/spinel && rm -rf build bin spinel lib/*.a packages/*/build \
 && make -C /opt/spinel deps \
 && make -C /opt/spinel -j"$(nproc)" bin/spinel lib/spinel_rt_responds_generated.h lib/libspinel_rt.a \
 && /opt/spinel/bin/spinel --version

# The simulator (rake sim) builds programs for the host. On amd64 it builds
# them for i386, whose Integer is 32-bit as the ESP32's is: Spinel finds its
# runtime beside its own binary, so /opt/spinel-i686 is a copy whose runtime
# is built with `cc -m32` (gcc-multilib). Elsewhere it has no such copy and
# builds 64-bit programs.
RUN if [ "$(dpkg --print-architecture)" = amd64 ]; then \
      apt-get update && apt-get install -y --no-install-recommends gcc-multilib \
      && rm -rf /var/lib/apt/lists/* \
      && cp -a /opt/spinel /opt/spinel-i686 && cd /opt/spinel-i686 \
      && rm -f lib/*.a build/*.o build/regexp/*.o \
      && make -j"$(nproc)" CC="cc -m32" lib/libspinel_rt.a; \
    fi

ENV SPINEL_DIR=/opt/spinel \
    PATH=/opt/spinel/bin:$PATH
WORKDIR /project
