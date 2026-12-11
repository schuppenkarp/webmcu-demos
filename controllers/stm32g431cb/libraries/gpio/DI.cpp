#include "DI.hpp"

bool DI::read(DIO_Pin pin) {
  pin.port.enableClock();
  GPIO_TypeDef* gpio = pin.port.regs();
  uint32_t modeMask = 3u << (2u * pin.pinNumber);

  // Analog mode disables the digital input. Preserve existing digital modes.
  if ((gpio->MODER & modeMask) == modeMask) {
    gpio->MODER &= ~modeMask;
    (void)gpio->MODER;
  }

  return (gpio->IDR & (1u << pin.pinNumber)) != 0;
}
