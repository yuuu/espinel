---
title: machine
description: Sleeping and resetting the chip.
sidebar:
  order: 7
---

```ruby
require "machine"
```

| Method | |
|---|---|
| `Machine.sleep(seconds)` | waits like `Kernel#sleep` (fractions allowed) and returns the seconds, rounded |
| `Machine.reset` | restarts the chip |

Both `Machine.sleep` and `Kernel#sleep` block the task, so other tasks run,
and wake within a microsecond of the time asked for.
