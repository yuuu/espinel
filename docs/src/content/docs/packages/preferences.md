---
title: preferences
description: Small Strings kept in flash across resets and power cuts.
sidebar:
  order: 9
---

```ruby
require "preferences"
```

## `Preferences.new(namespace)`

Small Strings kept in flash across resets and power cuts, as Arduino's
Preferences keeps them (in ESP-IDF's NVS partition).

| Method | |
|---|---|
| `store[key]` | the value, or nil when there is none |
| `store[key] = value` | stores it, committed at once |
| `store.delete(key)` | removes it |

Names are at most 15 characters, and values up to 1023 bytes.

```ruby
store = Preferences.new("app")
boots = (store["boots"] || "0").to_i + 1
store["boots"] = boots.to_s
puts "boot #{boots}"
```
