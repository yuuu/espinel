require "network"
require "socket"

# Makes the chip a Wi-Fi access point and echoes UDP on port 5000 to
# whoever joins it. A board only: QEMU has no Wi-Fi.
#
#   bundle exec rake flash monitor PROJECT=examples/wifi_ap
#   # join "espinel-ap" (password "espinel-ap") from a PC, then:
#   echo hello | nc -u -w1 192.168.4.1 5000
SSID = "espinel-ap"
PASSWORD = "espinel-ap" # 8 to 63 characters, or nil for an open network
PORT = 5000

Network::WiFi.init("JP")
Network::WiFi::AccessPoint.start(SSID, PASSWORD, channel: 6)
puts "access point #{SSID} up at #{Network::WiFi::AccessPoint.ipv4_address}, echoing UDP on port #{PORT}"

sock = UDPSocket.new
sock.bind("0.0.0.0", PORT)
stations = 0
loop do
  if IO.select([sock], nil, nil, 1)
    data, addr = sock.recvfrom(256)
    puts "#{addr[3]}:#{addr[1]} #{data.inspect}"
    sock.send(data, 0, addr[3], addr[1])
  end
  n = Network::WiFi::AccessPoint.station_count
  if n != stations
    puts "#{n} station(s) joined"
    stations = n
  end
end
