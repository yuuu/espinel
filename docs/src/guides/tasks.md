---
layout: doc
title: Tasks
description: Run several Ruby programs at once, each on a FreeRTOS task of its own.
---

Every `tasks/<name>.rb` beside `main.rb` is built into the firmware as a
program of its own. `Task.new(:name)` starts it on a FreeRTOS task of its
own.

Each program is linked with its own copy of Spinel's runtime, so programs
share no objects, no globals and no garbage collector. They run on both
cores at once. An exception, `exit` or `SystemStackError` in one program
ends that program only.

Programs talk through `Task::Queue`, named queues of Strings. A message is a
copy. Send anything else as text, JSON for example.

```ruby
# main.rb
require "task"

results = Task::Queue.new(:results)
worker = Task.new(:worker, core: 0)   # tasks/worker.rb
puts results.pop                      # waits for the worker's first line
worker.join
```

```ruby
# tasks/worker.rb
require "task"

Task::Queue.new(:results).push("hello from core #{Task.core}")
```

`require` and `require_relative` work in a task as they do in `main.rb`. The
[`tasks` example](../../reference/examples/) blinks the LED on one core while
the other counts primes.

## Things to keep in mind

- **A program runs once per boot.** Spinel's state is not reset, so a second
  `Task.new` with the same name raises `ArgumentError`.
- **Each program costs its stack plus about 5 KB.** The stack is 32 KB
  unless `stack_size:` says otherwise, out of about 300 KB of heap. When a
  program ends, its objects are freed, but what its globals and constants
  hold stays.
- **Start programs early.** A stack is one block of the heap. Once other
  programs have created and dropped many objects, the heap can have enough
  room in total but no single block that large, and `Task.new` raises
  `NoMemoryError`.
- **Each collector sees only its own program's objects**, while the heap is
  shared. When an allocation fails, every program is asked to collect at its
  next allocation, and the allocation is tried again for up to a second
  before the program ends out of memory. A program waiting in `pop` or
  `sleep` collects only when it next allocates.
- **Peripherals belong to the whole firmware.** Two programs that set up the
  same pin, bus or network interface get in each other's way, as two tasks
  in C would.

`espinel c worker` prints the C generated for `tasks/worker.rb`.
