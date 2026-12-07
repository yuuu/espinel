# frozen_string_literal: true

require_relative "lib/espinel/version"

Gem::Specification.new do |spec|
  spec.name = "espinel"
  spec.version = Espinel::VERSION
  spec.authors = ["Yuhei Okazaki"]
  spec.summary = "Build Ruby programs for ESP32 SoCs with Spinel, and flash them"
  spec.description = <<~TEXT
    The espinel command creates a project (a main.rb), builds it into
    firmware in the espinel Docker image (ESP-IDF plus the Spinel AOT
    compiler), runs it under QEMU, and writes it to a board over USB from
    the host.
  TEXT
  spec.homepage = "https://github.com/yuuu/espinel"
  spec.license = "MIT"
  spec.required_ruby_version = ">= 3.2"
  spec.metadata = {
    "source_code_uri" => "https://github.com/yuuu/espinel/tree/main/cli",
    "rubygems_mfa_required" => "true"
  }

  spec.files = Dir["lib/**/*.rb", "exe/*", "README.md", "LICENSE"]
  spec.bindir = "exe"
  spec.executables = ["espinel"]
  spec.require_paths = ["lib"]

  spec.add_dependency "esp_flash", "~> 0.1"
end
