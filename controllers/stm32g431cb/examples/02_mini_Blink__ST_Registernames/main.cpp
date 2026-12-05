// STM32G431CB - Minimal blink example for the LED on PB1.
#include "Vendor/stm32g431xx.h"

/**
 * @brief Blinkt PB1 über die STM32-Registernamen mit einer einfachen Warteschleife.
 */
extern "C" int main()
{
  RCC->AHB2ENR |= 1u << 1;    // Enable the GPIOB clock.
  GPIOB->MODER &= ~(1u << 3); // Configure PB1 as an output (switches Pin to low state because the ODR-Bit standard Value is false)

  while (true)
  {
    GPIOB->ODR |= 1u << 1; // Turn the PB1 LED on.
    for (volatile unsigned pause = 0; pause < 100000; ++pause);

    GPIOB->ODR &= ~(1u << 1); // Turn the PB1 LED off.
    for (volatile unsigned pause = 0; pause < 100000; ++pause);
  }
}
