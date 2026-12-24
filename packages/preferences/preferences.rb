# Small values kept in the flash, which outlive a reset and a power cut, as
# Arduino's Preferences keeps them: Strings under keys, in a namespace. On
# the ESP32s they are in ESP-IDF's NVS (non-volatile storage), the "nvs"
# partition; names of both are at most 15 characters.
#
#   store = Preferences.new("rover")
#   store["route"] = "1200,-300,1571"
#   store["route"]          # => "1200,-300,1571", after any number of resets
#   store.delete("route")
#   store["route"]          # => nil
#
# A value is a String of up to 1023 bytes, without NUL. A write is
# committed before it returns. An ESP-IDF error raises IOError; a name too
# long, ArgumentError. The C half is preferences.c in this package.
module ESPPreferences
  ffi_func :espinel_prefs_init, [], :int
  ffi_func :espinel_prefs_status, [], :int
  ffi_func :espinel_prefs_not_found, [], :int
  ffi_func :espinel_prefs_get_str, [:str, :str], :str
  ffi_func :espinel_prefs_set_str, [:str, :str, :str], :int
  ffi_func :espinel_prefs_erase, [:str, :str], :int
end

class Preferences
  NAME_MAX = 15

  attr_reader :namespace #: String

  #: (top) -> void
  def initialize(namespace)
    @namespace = Preferences.check_name(namespace.to_s, "namespace")
    err = ESPPreferences.espinel_prefs_init
    raise IOError, "Preferences: init failed (#{err})" if err != 0
  end

  # The value of key, or nil when there is none
  #: (top) -> String?
  def [](key)
    k = Preferences.check_name(key.to_s, "key")
    value = ESPPreferences.espinel_prefs_get_str(@namespace, k)
    err = ESPPreferences.espinel_prefs_status
    return nil if err == ESPPreferences.espinel_prefs_not_found
    raise IOError, "Preferences: reading #{k} failed (#{err})" if err != 0
    value
  end

  #: (top, top) -> void
  def []=(key, value)
    k = Preferences.check_name(key.to_s, "key")
    err = ESPPreferences.espinel_prefs_set_str(@namespace, k, value.to_s)
    raise IOError, "Preferences: writing #{k} failed (#{err})" if err != 0
  end

  # Removes key; nothing happens when there is none
  #: (top) -> nil
  def delete(key)
    k = Preferences.check_name(key.to_s, "key")
    err = ESPPreferences.espinel_prefs_erase(@namespace, k)
    raise IOError, "Preferences: deleting #{k} failed (#{err})" if err != 0
    nil
  end

  def self.check_name(name, what)
    raise ArgumentError, "Preferences #{what} too long (#{NAME_MAX} at most): #{name}" if name.empty? || name.size > NAME_MAX
    name
  end
end
