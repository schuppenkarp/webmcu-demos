#include "DO.hpp"

void DO::write(DIO_Pin pin, bool value) {
  pin.port.enableClock();
  GPIO_TypeDef* gpio = pin.port.regs();
  uint32_t shift = 2u * pin.pinNumber;

  // Set the latch before enabling the output driver. Keep OTYPER unchanged.
  gpio->BSRR = 1u << (pin.pinNumber + (value ? 0u : 16u));
  gpio->MODER = (gpio->MODER & ~(3u << shift)) | (1u << shift);
  (void)gpio->MODER;
}

void DO::write_OpenDrain(DIO_Pin pin, bool value) {
  pin.port.enableClock();
  GPIO_TypeDef* gpio = pin.port.regs();
  uint32_t shift = 2u * pin.pinNumber;

  gpio->BSRR = 1u << (pin.pinNumber + (value ? 0u : 16u));
  gpio->OTYPER |= 1u << pin.pinNumber;
  gpio->MODER = (gpio->MODER & ~(3u << shift)) | (1u << shift);
  (void)gpio->MODER;
}

bool DO::toggle(DIO_Pin pin) {
  pin.port.enableClock();
  GPIO_TypeDef* gpio = pin.port.regs();
  uint32_t shift = 2u * pin.pinNumber;

  // Read the existing latch before changing it, including on the first call.
  bool value = (gpio->ODR & (1u << pin.pinNumber)) == 0;
  gpio->BSRR = 1u << (pin.pinNumber + (value ? 0u : 16u));
  gpio->MODER = (gpio->MODER & ~(3u << shift)) | (1u << shift);
  (void)gpio->MODER;
  return value;
}
