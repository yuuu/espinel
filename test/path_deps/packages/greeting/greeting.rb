require "shout"

# A path dependency of test/path_deps/app: Ruby, a sub-feature
# (greeting/format, format.rb beside this file) and carried C.
module GreetingC
  ffi_func :espinel_greeting_sum, %i[int int], :int
end

module Greeting
  def self.hello(name)
    Shout.loud("hello, #{name}")
  end

  def self.sum(a, b)
    GreetingC.espinel_greeting_sum(a, b)
  end
end
