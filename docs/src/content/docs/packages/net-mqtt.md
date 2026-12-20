---
title: net/mqtt
description: An MQTT 3.1.1 client.
sidebar:
  order: 13
---

```ruby
require "net/mqtt"
```

An MQTT 3.1.1 client, as in PicoRuby, written in Ruby. QoS 0 and 1. See the
[Networking guide](../../guides/networking/#mqtt) for an example.

## `Net::MQTT::Client.new(host, port = 1883, ...)`

Keyword arguments: `client_id:`, `keep_alive: 60`, `clean_session: true`,
`username:`, `password:`, `ssl: false`, `ssl_context:`, `will_topic:`,
`will_payload:`, `will_qos:`, `will_retain:`. `Client.connect(...)` takes
the same arguments and a block.

| Method | |
|---|---|
| `connect`, `disconnect`, `connected?` | the session |
| `publish(topic, payload, retain: false, qos: 0)` | |
| `subscribe(*topics, qos: 0)`, `unsubscribe(*topics)` | |
| `receive(timeout: nil)` | `[topic, payload]`, or nil when the time ran out; sends keep-alive pings while it waits |
| `ping` | |

A refused CONNECT raises `Net::MQTT::ConnectionError`.
