# require "greeting/format": a file beside greeting.rb
module Greeting
  module Format
    def self.box(text)
      "[ #{text} ]"
    end
  end
end
