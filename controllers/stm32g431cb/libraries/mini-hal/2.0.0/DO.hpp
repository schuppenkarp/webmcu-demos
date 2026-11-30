#pragma once
#include "DIO.hpp"

class DO {
public:
  // Enable output and write the latch; preserve push-pull/open-drain selection.
  void write(DIO_Pin pin, bool value);
  // Explicitly select open-drain and write the latch.
  void write_OpenDrain(DIO_Pin pin, bool value);

  // Returns the new output state. Concurrent toggles of the same pin need
  // coordination.
  bool toggle(DIO_Pin pin);

  // Atomic set/reset, no initialization.
  inline void write_BSRR(DIO_Pin pin, bool value) {
    pin.port.regs()->BSRR = 1u << (pin.pinNumber + (value ? 0 : 16));
  }
};
