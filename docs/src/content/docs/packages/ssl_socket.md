---
title: ssl_socket
description: TLS clients over Spinel's sockets.
sidebar:
  order: 12
---

```ruby
require "ssl_socket"
```

TLS 1.2 clients, as in PicoRuby. See the
[Networking guide](../../guides/networking/#tls) for how certificates are
checked.

## `SSLSocket`

`SSLSocket.open(host, port, ctx = SSLContext.new)`, or
`SSLSocket.new(tcp_socket, ctx)` followed by `hostname=` and `connect`.

| Method | |
|---|---|
| `write`, `puts`, `print` | send |
| `gets`, `read`, `readpartial`, `eof?` | receive |
| `close` | ends the session; `sync_close` (on by default) also closes the TCP socket |
| `timeout=` | |
| `cipher`, `ssl_version`, `verify_result` | about the session |

## `SSLContext`

| Method | |
|---|---|
| `verify_mode=` | `VERIFY_PEER` (the default) or `VERIFY_NONE` |
| `set_ca_pem` | a CA of your own in place of ESP-IDF's bundle |
| `set_cert_pem`, `set_key_pem` | a client certificate and its key |
