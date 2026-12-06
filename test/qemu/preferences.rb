# Preferences: a value written is read back, a missing one is nil, a deleted one is
# gone, and names past 15 characters are refused. The flash image is the
# build's, so the key is deleted first in case a run left it.
require "preferences"

store = Preferences.new("espinel_test")
store.delete("greeting")
p store["greeting"]
store["greeting"] = "hello, flash"
p store["greeting"]
store["greeting"] = "overwritten"
p store["greeting"]
p Preferences.new("espinel_test")["greeting"]
store.delete("greeting")
p store["greeting"]
store.delete("greeting")
puts "deleting twice is fine"
begin
  store["a_key_much_too_long"] = "x"
rescue ArgumentError => e
  puts "ArgumentError: #{e.message}"
end
begin
  Preferences.new("a_namespace_too_long")
rescue ArgumentError => e
  puts "ArgumentError: #{e.message}"
end
