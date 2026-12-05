# Strings kept in the flash, which outlive a reset and a power cut: ESP-IDF's
# NVS (non-volatile storage) in the "nvs" partition. Keys live in a
# namespace; names of both are at most 15 characters.
#
#   store = NVS.new("rover")
#   store["route"] = "1200,-300,1571"
#   store["route"]          # => "1200,-300,1571", after any number of resets
#   store.delete("route")
#   store["route"]          # => nil
#
# A value is a String of up to 1023 bytes, without NUL. A write is
# committed before it returns. An ESP-IDF error raises IOError; a name too
# long, ArgumentError. The C half is nvs.c in this package.
module ESPNVS
  ffi_func :espinel_nvs_init, [], :int
  ffi_func :espinel_nvs_status, [], :int
  ffi_func :espinel_nvs_not_found, [], :int
  ffi_func :espinel_nvs_get_str, [:str, :str], :str
  ffi_func :espinel_nvs_set_str, [:str, :str, :str], :int
  ffi_func :espinel_nvs_erase, [:str, :str], :int
end

class NVS
  NAME_MAX = 15

  attr_reader :namespace

  def initialize(namespace)
    @namespace = NVS.check_name(namespace.to_s, "namespace")
    err = ESPNVS.espinel_nvs_init
    raise IOError, "NVS: init failed (#{err})" if err != 0
  end

  # The value of key, or nil when there is none
  def [](key)
    k = NVS.check_name(key.to_s, "key")
    value = ESPNVS.espinel_nvs_get_str(@namespace, k)
    err = ESPNVS.espinel_nvs_status
    return nil if err == ESPNVS.espinel_nvs_not_found
    raise IOError, "NVS: reading #{k} failed (#{err})" if err != 0
    value
  end

  def []=(key, value)
    k = NVS.check_name(key.to_s, "key")
    err = ESPNVS.espinel_nvs_set_str(@namespace, k, value.to_s)
    raise IOError, "NVS: writing #{k} failed (#{err})" if err != 0
  end

  # Removes key; nothing happens when there is none
  def delete(key)
    k = NVS.check_name(key.to_s, "key")
    err = ESPNVS.espinel_nvs_erase(@namespace, k)
    raise IOError, "NVS: deleting #{k} failed (#{err})" if err != 0
    nil
  end

  def self.check_name(name, what)
    raise ArgumentError, "NVS #{what} too long (#{NAME_MAX} at most): #{name}" if name.empty? || name.size > NAME_MAX
    name
  end
end
