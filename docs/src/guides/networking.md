---
layout: doc
title: Networking
description: Wi-Fi, an access point of the chip's own, sockets, TLS and MQTT.
---

Sockets are Spinel's own `require "socket"`: `TCPSocket`, `TCPServer`,
`UDPSocket`, `Socket` and `Addrinfo`, with CRuby's interface and exceptions
(`Socket::ResolutionError`, `Errno::ECONNREFUSED`, `IO::TimeoutError`, ...),
running over ESP-IDF's lwIP. They need a network interface with an address
first. The `network` package brings one up.

## Wi-Fi

`Network::WiFi` has PicoRuby's interface. `connect_timeout` returns true
once DHCP has given the chip an address. It returns false when the access
point refuses the connection (a wrong password, or no network with the
security asked for), and raises `Network::ConnectTimeout` when the time runs
out.

```ruby
require "network"
require "socket"

Network::WiFi.init("JP")
Network::WiFi.connect_timeout("my-ssid", "my-password", Network::WiFi::Auth::WPA2_AES_PSK, 30) or abort "refused"
puts Network::WiFi.ipv4_address

s = TCPSocket.new("example.com", 80)
s.write("HEAD / HTTP/1.1\r\nHost: example.com\r\nConnection: close\r\n\r\n")
puts s.gets
s.close
```

## An access point of the chip's own

The chip can also be an access point, so a PC or a phone can join it with no
router in between. The chip is 192.168.4.1 and hands out addresses from
192.168.4.2 upwards. Sockets bound to `0.0.0.0` accept what comes through it.
The access point can run alongside the station: `connect_timeout` then joins
a network too, and the access point moves to that network's channel.

```ruby
Network::WiFi.init("JP")
Network::WiFi::AccessPoint.start("my-device", "my-password", channel: 6)
puts Network::WiFi::AccessPoint.ipv4_address # 192.168.4.1
```

## Under QEMU

QEMU has no Wi-Fi: the driver stops in the RF calibration inside
`connect_timeout`. QEMU does have an OpenCores Ethernet on its user-mode
network. Call `Network::Ethernet.connect_timeout` instead of the Wi-Fi calls
and the same socket code runs there. The chip gets 10.0.2.15, the host's
network is behind 10.0.2.2, and DNS is at 10.0.2.3. Real chips have no
Ethernet device.

## TLS

`require "ssl_socket"` adds TLS 1.2 over those sockets. With `VERIFY_PEER`
and no CA of its own, an `SSLContext` checks the server against ESP-IDF's
bundle of public root certificates, and checks its name against the one
given to `SSLSocket.open` (or `hostname=`). Certificate dates are not
checked.

```ruby
require "ssl_socket"

ssl = SSLSocket.open("example.com", 443)
ssl.write("GET / HTTP/1.1\r\nHost: example.com\r\nConnection: close\r\n\r\n")
puts ssl.gets
ssl.close
```

> **Caution**
>
> Close each `SSLSocket`. A session holds about 20 KB that the GC does not
> free, and only four can be open at once. With about 300 KB of RAM, read a
> large response in pieces (`gets`, `readpartial`), not all at once: `read` of
> a 94 KB page runs out of memory.
{: .callout .caution}

## MQTT

`require "net/mqtt"` is an MQTT 3.1.1 client over those sockets, with
PicoRuby's `Net::MQTT::Client` interface.

```ruby
require "net/mqtt"

client = Net::MQTT::Client.new("broker.example.com", 1883, client_id: "xiao-1",
                               will_topic: "xiao-1/status", will_payload: "offline")
client.connect
client.publish("xiao-1/status", "online", retain: true)
client.subscribe("xiao-1/led", qos: 1)
loop do
  topic, payload = client.receive(timeout: 10)
  puts "#{topic}: #{payload}" if topic
  client.publish("xiao-1/uptime", Process.clock_gettime(Process::CLOCK_MONOTONIC).to_i.to_s)
end
```

There is no background task. `receive` sends the keep-alive pings while it
waits, so a program that does other work between calls should call
`receive(timeout: ...)` (or `ping`) more often than every `keep_alive`
seconds.

For TLS, pass `ssl: true` (the broker is checked as `SSLSocket.open` checks
a server) or an `ssl_context:`, and `require "ssl_socket"` as well. A program
without it leaves Mbed TLS out of the firmware, which saves about 200 KB. The
[`aws_iot` example](../../reference/examples/) connects to AWS IoT Core this
way.
