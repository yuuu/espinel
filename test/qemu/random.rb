# Randomness from the chip: SecureRandom and Random.urandom read getentropy
# (SP_HAVE_GETENTROPY), Kernel#rand is seeded from esp_random.
require "securerandom"

p SecureRandom.hex(16).size
p SecureRandom.random_bytes(300).bytesize
p Random.urandom(8).bytesize
p (0...50).map { Random.urandom(1).bytes[0] }.uniq.size > 1
a = SecureRandom.hex(8)
b = SecureRandom.hex(8)
p a != b
p Random.new_seed.is_a?(Integer)
p (0...50).map { rand(1000) }.uniq.size > 1
