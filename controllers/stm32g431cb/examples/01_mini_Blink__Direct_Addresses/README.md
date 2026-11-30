# 01 - Mini Blink - Direct Addresses

PB1 -> series resistor -> LED -> GND. STM32G431CB after reset, using HSI16.

The program controls PB1 directly through memory addresses. No peripheral
headers or initialization functions are used. All register accesses are in
main.cpp; the busy-wait delay is deliberately approximate.

The operations are performed in this order:

1. Set bit 1 in RCC_AHB2ENR to enable the GPIOB clock.
2. Clear bit 3 in GPIOB_MODER to change PB1 from reset analog mode to output mode.
3. Set bit 1 in GPIOB_ODR to turn the LED on.
4. Wait for 400000 loop iterations.
5. Clear bit 1 in GPIOB_ODR to turn the LED off.
6. Wait for 400000 loop iterations and repeat from step 3.

Example 02_mini_Blink__ST_Registernames uses the same operations and ordering
with ST register names instead of numeric addresses.

Startup provides only the stack pointer, reset vector, and a branch to main.
It does not initialize an IRQ table, RAM, global/static data, or C++ constructors.
Use the complete startup from the HAL examples for larger applications.
