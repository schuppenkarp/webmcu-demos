#pragma once

#include "../../Vendor/stm32g431xx.h"

// Port and pin descriptors; only clock activation is shared.
struct Port {
  uint32_t number;
  uintptr_t portAddress;
  /** @brief Schaltet den AHB2-Peripherietakt des Ports für GPIO-Zugriffe ein. */
  void enableClock() const {
    RCC->AHB2ENR |= 1u << number;
    (void)RCC->AHB2ENR; // Ensure the peripheral clock is active before GPIO access.
  }
  /**
   * @brief Liefert den Zugriff auf die GPIO-Register dieses Ports.
   * @return Zeiger auf die GPIO-Register an der typisierten Basisadresse.
   */
  GPIO_TypeDef* regs() const {
    return reinterpret_cast<GPIO_TypeDef*>(portAddress);
  }
};
constexpr Port PB{1, GPIOB_BASE};
constexpr Port PF{5, GPIOF_BASE};
constexpr Port PA{0, GPIOA_BASE};
constexpr Port PC{2, GPIOC_BASE};
constexpr Port PG{6, GPIOG_BASE};

struct DIO_Pin {
  const Port port;
  uint32_t pinNumber;
};

// GPIO Port A: bonded pins on STM32G431CBU (UFQFPN48).
constexpr DIO_Pin PA0{PA, 0};
constexpr DIO_Pin PA1{PA, 1};
constexpr DIO_Pin PA2{PA, 2};
constexpr DIO_Pin PA3{PA, 3};
constexpr DIO_Pin PA4{PA, 4};
constexpr DIO_Pin PA5{PA, 5};
constexpr DIO_Pin PA6{PA, 6};
constexpr DIO_Pin PA7{PA, 7};
constexpr DIO_Pin PA8{PA, 8};
constexpr DIO_Pin PA9{PA, 9};
constexpr DIO_Pin PA10{PA, 10};
constexpr DIO_Pin PA11{PA, 11};
constexpr DIO_Pin PA12{PA, 12};
constexpr DIO_Pin PA13{PA, 13};
constexpr DIO_Pin PA14{PA, 14};
constexpr DIO_Pin PA15{PA, 15};

// GPIO Port B: bonded pins on STM32G431CBU (UFQFPN48).
constexpr DIO_Pin PB0{PB, 0};
constexpr DIO_Pin PB1{PB, 1}; // Green board LED.
constexpr DIO_Pin PB2{PB, 2}; // Red board LED.
constexpr DIO_Pin PB3{PB, 3};
constexpr DIO_Pin PB4{PB, 4};
constexpr DIO_Pin PB5{PB, 5};
constexpr DIO_Pin PB6{PB, 6};
constexpr DIO_Pin PB7{PB, 7};
constexpr DIO_Pin PB8{PB, 8};
constexpr DIO_Pin PB9{PB, 9};
constexpr DIO_Pin PB10{PB, 10}; // USART3 TX.
constexpr DIO_Pin PB11{PB, 11}; // USART3 RX.
constexpr DIO_Pin PB12{PB, 12};
constexpr DIO_Pin PB13{PB, 13};
constexpr DIO_Pin PB14{PB, 14};
constexpr DIO_Pin PB15{PB, 15};

// GPIO Port C: bonded pins on STM32G431CBU (UFQFPN48).
constexpr DIO_Pin PC4{PC, 4};
constexpr DIO_Pin PC6{PC, 6};
constexpr DIO_Pin PC10{PC, 10};
constexpr DIO_Pin PC11{PC, 11};
constexpr DIO_Pin PC13{PC, 13};
constexpr DIO_Pin PC14{PC, 14};
constexpr DIO_Pin PC15{PC, 15};

// GPIO Port F: bonded pins on STM32G431CBU (UFQFPN48).
constexpr DIO_Pin PF0{PF, 0};
constexpr DIO_Pin PF1{PF, 1}; // External board oscillator enable.

// GPIO Port G: bonded pins on STM32G431CBU (UFQFPN48).
constexpr DIO_Pin PG10{PG, 10}; // NRST by default; GPIO use requires NRST_MODE option configuration.
