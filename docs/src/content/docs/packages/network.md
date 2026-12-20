---
title: network
description: Wi-Fi, an access point of the chip's own, and QEMU's Ethernet.
sidebar:
  order: 11
---

```ruby
require "network"
```

See the [Networking guide](../../guides/networking/) for examples.

## `Network::WiFi`

PicoRuby's interface.

| Method | |
|---|---|
| `init(country = nil)` | starts the driver |
| `connect_timeout(ssid, password, auth, seconds = 60)` | joins a network; true once DHCP gave an address, false when refused |
| `disconnect` | leaves it |
| `link_connected?`, `tcpip_link_status(_name)`, `dhcp_supplied?` | the link's state |
| `ipv4_address`, `ipv4_netmask`, `ipv4_gateway` | the addresses |

`auth` is the weakest security accepted: `Network::WiFi::Auth::OPEN`,
`WPA_TKIP_PSK`, `WPA2_AES_PSK`, `WPA2_MIXED_PSK` or `WPA3_PSK`.

## `Network::WiFi::AccessPoint`

| Method | |
|---|---|
| `start(ssid, password = nil, channel: 1, max_connections: 4)` | WPA2 with a password of 8 to 63 characters, open with nil; at 192.168.4.1, with DHCP |
| `stop`, `started?` | |
| `station_count` | how many have joined |
| `ipv4_address`, `ipv4_netmask` | the addresses |

## `Network::Ethernet`

For QEMU only: `connect_timeout(seconds = 60)` and the same address readers.
