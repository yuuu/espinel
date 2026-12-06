# Mbed TLS with ESP-IDF's hardware SHA and AES, against values from CRuby's
# OpenSSL.
require "mbedtls"

def hex(s) = s.unpack1("H*")

d = MbedTLS::Digest.new(:sha256)
d.update("ab")
d.update("c")
puts hex(d.finish)
d = MbedTLS::Digest.new(:sha1)
d.update("abc")
puts hex(d.finish)

h = MbedTLS::HMAC.new("key", "sha256")
h.update("The quick brown fox jumps over the lazy dog")
puts hex(h.digest)

key = "0123456789abcdef"
iv = "fedcba9876543210"
c = MbedTLS::Cipher.new("AES-128-CBC")
c.encrypt
c.key = key
c.iv = iv
enc = c.update("espinel on the ESP32-S3") + c.finish
puts hex(enc)
c = MbedTLS::Cipher.new("AES-128-CBC")
c.decrypt
c.key = key
c.iv = iv
puts c.update(enc) + c.finish

# RFC 4493's first example: the empty message
m = MbedTLS::CMAC.new(["2b7e151628aed2a6abf7158809cf4f3c"].pack("H*"), "aes")
puts hex(m.digest)

key = "0123456789abcdef0123456789abcdef"
iv = "0123456789ab"
c = MbedTLS::Cipher.new("AES-256-GCM")
c.encrypt
c.key = key
c.iv = iv
c.update_ad("header")
enc = c.update("x" * 100) + c.finish
tag = c.write_tag
puts "#{enc.bytesize} #{tag.bytesize}"
c = MbedTLS::Cipher.new("AES-256-GCM")
c.decrypt
c.key = key
c.iv = iv
c.update_ad("header")
dec = c.update(enc) + c.finish
puts dec == "x" * 100
puts c.check_tag(tag)
puts c.check_tag(tag.reverse)

c = MbedTLS::Cipher.new("AES-128-CBC")
c.decrypt
c.key = "0123456789abcdef"
c.iv = "fedcba9876543210"
c.update("0123456789abcdef")
begin
  c.finish
rescue RuntimeError => e
  puts e.message
end

k = MbedTLS::PKey::EC.generate
puts k.private?
puts k.to_pem.lines.first
pub = k.public_key
puts pub.private?
puts pub.to_pem.lines.first
sig = k.sign(MbedTLS::Digest.new(:sha256), "hello")
puts pub.verify(MbedTLS::Digest.new(:sha256), sig, "hello")
puts pub.verify(MbedTLS::Digest.new(:sha256), sig, "hellO")
begin
  MbedTLS::PKey::RSA.new(k.to_pem)
rescue MbedTLS::PKey::PKeyError => e
  puts e.message
end
begin
  MbedTLS::PKey::EC.new("not a key")
rescue MbedTLS::PKey::PKeyError => e
  puts e.message
end
