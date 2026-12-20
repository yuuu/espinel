---
title: Releasing
description: How a tag publishes the release image and the gem.
sidebar:
  order: 3
---

A tag `v<version>` (the gem's, `cli/lib/espinel/version.rb`) publishes the
release image (`docker/release.Dockerfile`: the development image with
`main/`, `components/`, `packages/` and `examples/` at `/opt/espinel`) as
`ghcr.io/yuuu/espinel:<version>` and `latest`, and the gem to RubyGems,
once every CI job has passed. The gem builds with the image of its own
version, so the two are one release.

`rake release:image` builds the release image locally on the development
image; `ESPINEL_IMAGE=<it> ruby cli/exe/espinel ...` tries the command on it.
