// STM32G431CB - Minimal Blinky für LED an Portpin PB1.

/**
 * @brief Blinkt PB1 über direkte Registeradressen mit einer einfachen Warteschleife.
 */
extern "C" int main() 
{
  *(volatile unsigned *)0x4002104C |= 1u << 1;    // RCC_AHB2ENR: Enable the GPIOB clock.
  *(volatile unsigned *)0x48000400 &= ~(1u << 3); // GPIOB_MODER: Configure PB1 as an output (switches Pin to low state because the ODR-Bit standard Value is false)

  while (true) 
  {
    *(volatile unsigned *)0x48000414 |= 1u << 1; // GPIOB_ODR: Turn the PB1 LED on.
    for (volatile unsigned pause = 0; pause < 400000; ++pause);
    
    *(volatile unsigned *)0x48000414 &= ~(1u << 1); // GPIOB_ODR: Turn the PB1 LED off.
    for (volatile unsigned pause = 0; pause < 400000; ++pause);
  }
}