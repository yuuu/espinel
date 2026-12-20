---
title: memory
description: The heap, the stack and the collector, as numbers.
sidebar:
  order: 8
---

```ruby
require "memory"
```

| Method | |
|---|---|
| `Memory.heap(region = :all)` | the heap (`:internal`, `:spiram`) |
| `Memory.stack` | the program's stack: used now, peak, and where `SystemStackError` comes |
| `Memory.gc` | Spinel's counted bytes, the next collection, and the collections so far |
| `Memory.report` | the three above as lines with bars |
| `Memory.summary` | the same in one line |

The first three return Hashes of bytes.
