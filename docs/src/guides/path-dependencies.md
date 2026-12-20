---
layout: doc
title: Path dependencies
description: Use spin packages kept outside the project, declared by path in spin.toml.
---

A project can use spin packages kept outside it, packages shared between
projects for example. Declare them in a `spin.toml` beside `main.rb`, by
path, relative to that directory:

```toml
[package]
name = "square"
version = "0.1.0"

[dependencies]
rover = { path = "../packages/rover" }
```

```
firmware/packages/rover/spin.toml
firmware/packages/rover/rover.rb      # require "rover"
firmware/packages/rover/motor.rb      # require "rover/motor"
firmware/packages/rover/drive/pid.rb  # require "rover/drive/pid"
firmware/square/main.rb
firmware/square/spin.toml
```

Whatever the dependency's directory is called, it is found by the name it
is declared under:

- `require "<name>"` finds `<name>.rb` in it.
- `require "<name>/<file>"` finds `<file>.rb` (or `<file>/<file>.rb`) in it.
- The package's own files can `require_relative` each other.

A dependency's `.c` files (`<dir>/*.c` and `<dir>/*/*.c`) are compiled into
the firmware, as a bundled package's are. Editing any of its `.rb` files
recompiles the programs. Programs in `tasks/` and `espinel c` find the
dependencies too.

## Rules

- A dependency's own `spin.toml` is read the same way, so its path
  dependencies come along.
- Only the `name = { path = "..." }` form is read. Git and index
  dependencies (`{ git = ... }`, `"~> 1.0"`) and `[dependencies.<name>]`
  tables are refused.
- A dependency cannot have the name of a bundled package (`gpio`, for
  example), and one name cannot point at two paths.
- Other keys of `spin.toml` are not read.
