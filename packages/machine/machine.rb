# The board itself. Machine.sleep(seconds) waits as Kernel#sleep does:
# seconds may be fractional, and the seconds slept come back rounded.
# Machine.reset restarts the chip, as the reset button does (MicroPython's
# machine.reset): it does not return.
module ESPMachine
  ffi_func :espinel_machine_sleep, [:double], :void
  ffi_func :espinel_machine_reset, [], :void
end

module Machine
  #: (top) -> Integer
  def self.sleep(seconds)
    raise ArgumentError, "time interval must not be negative" if seconds < 0
    ESPMachine.espinel_machine_sleep(seconds.to_f)
    seconds.round
  end

  #: () -> void
  def self.reset
    ESPMachine.espinel_machine_reset
  end
end
