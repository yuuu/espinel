---
title: task
description: Starting other programs, and queues between them.
sidebar:
  order: 10
---

```ruby
require "task"
```

See the [Tasks guide](../../guides/tasks/) for how programs run side by side.

## `Task.new(:name, core: nil, priority: 5, stack_size: 32 * 1024)`

Starts `tasks/<name>.rb` on a FreeRTOS task of its own.

| Method | |
|---|---|
| `join(timeout = nil)` | waits for it to end |
| `value` | its exit status |
| `alive?` | whether it is still running |
| `Task.current`, `Task.core`, `Task.list` | the running task, its core, every task |

## `Task::Queue.new(:name, capacity = 8)`

A named queue of Strings, shared by every program.

| Method | |
|---|---|
| `push(str, timeout: nil)` | adds a copy |
| `pop(timeout: nil)` | takes one; nil when the time ran out |
| `size`, `empty?` | what it holds |
