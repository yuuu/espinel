# The release image: the development image (ESP-IDF plus Spinel, built
# from docker/Dockerfile) with espinel itself at /opt/espinel. A project
# of its own (a main.rb, and a spin.toml, tasks/ and lib files beside it)
# is mounted at /project and built against it by the espinel gem (cli/):
#   docker build --build-arg BASE=<development image> -f docker/release.Dockerfile .
ARG BASE=espinel-idf:v6.1
FROM ${BASE}

ARG VERSION=unreleased
LABEL org.opencontainers.image.title="espinel" \
      org.opencontainers.image.description="Ruby on ESP32 SoCs, compiled ahead of time by Spinel" \
      org.opencontainers.image.source="https://github.com/yuuu/espinel" \
      org.opencontainers.image.licenses="MIT" \
      org.opencontainers.image.version="${VERSION}"

COPY CMakeLists.txt sdkconfig.defaults LICENSE THIRD_PARTY.md /opt/espinel/
COPY main /opt/espinel/main
COPY components /opt/espinel/components
COPY packages /opt/espinel/packages
COPY examples /opt/espinel/examples
RUN rm -f /opt/espinel/examples/*/config.rb \
 && echo "${VERSION}" > /opt/espinel/VERSION

# The component manager would write dependencies.lock beside
# CMakeLists.txt, which the user running the build cannot; nothing here
# comes from the registry.
ENV ESPINEL_DIR=/opt/espinel \
    IDF_COMPONENT_MANAGER=0
WORKDIR /project

# ESP-IDF reads this submodule's version with git on every configure, which
# git refuses ("dubious ownership") to the user running the build
RUN git config --system --add safe.directory /opt/esp/idf/components/openthread/openthread

# ESP-IDF's entrypoint, without the activation's report on every command
# (shown only when the activation fails)
RUN printf '%s\n' '#!/usr/bin/env bash' \
      '. "$IDF_PATH/export.sh" >/tmp/idf-export.log 2>&1 || { cat /tmp/idf-export.log >&2; exit 1; }' \
      'exec "$@"' \
      > /opt/espinel/entrypoint.sh \
 && chmod +x /opt/espinel/entrypoint.sh
ENTRYPOINT ["/opt/espinel/entrypoint.sh"]
