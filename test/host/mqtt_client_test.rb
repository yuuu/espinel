# Net::MQTT::Client's options, with no broker: what a caller gives as
# something other than a String must not get lost on its way to a signature.
require "net/mqtt"
require_relative "support/assert"

def client(**options) = Net::MQTT::Client.new("localhost", 1883, **options)

test("texts given as Symbols or Integers through **options become Strings") do
  c = client(client_id: :sensor, username: 42, password: :secret, will_topic: :gone, will_payload: 7)
  assert_equal "sensor", c.client_id
  assert_equal "42", c.username
  assert_equal "secret", c.password
  assert_equal "gone", c.will_topic
  assert_equal "7", c.will_payload
end

test("texts left out stay nil, and the client id is made up") do
  c = client(keep_alive: 10)
  assert_equal nil, c.username
  assert_equal nil, c.password
  assert_equal nil, c.will_topic
  assert_equal 10, c.keep_alive
  assert c.client_id.start_with?("espinel-"), "client id #{c.client_id}"
end

test("a text assigned later keeps its value whatever its class") do
  c = client(client_id: "a")
  options = { "id" => :b, "user" => 42, "count" => 1.5 }
  c.client_id = options["id"]
  c.username = options["user"]
  assert_equal "b", c.client_id.to_s
  assert_equal "42", c.username.to_s
end

finish
