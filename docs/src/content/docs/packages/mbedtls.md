---
title: mbedtls
description: Digests, HMAC, CMAC, ciphers and keys with Mbed TLS.
sidebar:
  order: 14
---

```ruby
require "mbedtls"
```

Mbed TLS, as in PicoRuby. Results are binary Strings, as CRuby's OpenSSL
gives them. `free` does nothing: the GC frees everything.

| Class | |
|---|---|
| `MbedTLS::Digest.new(:sha1 or :sha256)` | digests, on the SHA peripheral |
| `MbedTLS::HMAC.new(key, "sha256")` | HMAC |
| `MbedTLS::CMAC.new(key, "aes")` | CMAC |
| `MbedTLS::Cipher.new("AES-128-CBC")` | AES in CBC and GCM, 128, 192 and 256 bits (`Cipher.ciphers`) |
| `MbedTLS::PKey::RSA`, `MbedTLS::PKey::EC` | `new(pem)`, `generate`, `sign(digest, data)`, `verify(digest, signature, data)`, `public_key`, `to_pem` |

Spinel's `Base64.decode64` returns UTF-8 where CRuby's returns ASCII-8BIT,
so call `.b` on its result before comparing it with what this package
returns.
