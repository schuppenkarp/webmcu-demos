// STM32G431CB - Board button and red LED using ST register names.
#include "Vendor/stm32g431xx.h"

/**
 * @brief Liest digitale Eingänge und schaltet Ausgänge über STM32-Register.
 */
extern "C" int main() {
  while (true) 
  { 
    // Digital Input PC15 - button state 
    RCC->AHB2ENR |= 1u << 2;                                 // Turn port C Clock on
    (void)RCC->AHB2ENR;                                      // Read port C Clock Register according to STM-Datasheet requirement
    GPIOC->MODER &= ~(3u << 30);                             // Configure PC15 Pin for input mode
    bool buttonPressed = (GPIOC->IDR & (1u << 15)) == 0;     // test if PC15 ist low (button ist pressed)

    // Digital Output PB1 - red LED
    RCC->AHB2ENR |= 1u << 1;                                 // Turn port B Clock on
    (void)RCC->AHB2ENR;                                      // Read port B Clock Register according to STM-Datasheet requirement
    if (buttonPressed) GPIOB->BSRR = 1u << 17;               // Set PB1 Output Data Register bit false 
    else               GPIOB->BSRR = 1u << 1;                // Set PB1 Output Data Register bit true 
    GPIOB->MODER &= ~(1u << 3);                              // Switch PB1 Pin to output Mode (pin state is set according to Output Data Register bit)
  }
}
