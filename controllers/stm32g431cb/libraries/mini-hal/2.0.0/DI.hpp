#pragma once
#include "DIO.hpp"

class DI {
public:
  bool read(DIO_Pin pin);

  // Direct register access, no initialization.
  inline bool read_IDR(DIO_Pin pin) {
    return (pin.port.regs()->IDR & (1u << pin.pinNumber)) != 0;
  }
};
