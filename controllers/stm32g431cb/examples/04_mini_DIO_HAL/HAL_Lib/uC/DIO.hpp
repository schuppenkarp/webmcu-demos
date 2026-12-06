#pragma once
#include "../../Vendor/stm32g431xx.h"

struct Port {
  uint32_t number;
  uintptr_t portAddress;

  void enableClock() const {
    RCC->AHB2ENR |= 1u << number;
    (void)RCC->AHB2ENR; // Wait for the peripheral clock to become active.
  }

  GPIO_TypeDef* regs() const {
    return reinterpret_cast<GPIO_TypeDef*>(portAddress);
  }
};

constexpr Port PB{1, GPIOB_BASE};
constexpr Port PC{2, GPIOC_BASE};

struct DIO_Pin {
  const Port port;
  uint32_t pinNumber;
};

// Board LED outputs.
constexpr DIO_Pin PB1{PB, 1};   // green LED
constexpr DIO_Pin PB2{PB, 2};   // red LED
constexpr DIO_Pin PC6{PC, 6};   // blue LED
constexpr DIO_Pin PC14{PC, 14}; // yellow LED

// Board button input (active low, external pull-up).
constexpr DIO_Pin PC15{PC, 15};
