#include "DO.hpp"

void DO::write(DIO_Pin pin, bool value) {
  pin.port.enableClock();
  GPIO_TypeDef* gpio = pin.port.regs();
  uint32_t shift = 2u * pin.pinNumber;

  // Load the output latch before enabling the driver to avoid glitches.
  gpio->BSRR = 1u << (pin.pinNumber + (value ? 0u : 16u));
  // Select output mode; preserve the push-pull/open-drain setting.
  gpio->MODER = (gpio->MODER & ~(3u << shift)) | (1u << shift);
  (void)gpio->MODER;
}
