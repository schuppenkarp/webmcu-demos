# 02 - Mini Blink - ST Register Names

This example reduces 04_mini_DIO_HAL to direct register access using ST's device
header. It includes no DI/DO classes, controller object, pin descriptors, or HAL
wrapper. The original DIO example remains available separately.

The function and register-operation order match 01_Mini_Blink__Direct_Addresses:

| Direct address | ST register name | Operation |
|---|---|---|
| 0x4002104C | RCC->AHB2ENR | Set bit 1: enable the GPIOB clock |
| 0x48000400 | GPIOB->MODER | Clear bit 3: configure PB1 as an output |
| 0x48000414 | GPIOB->ODR | Set bit 1: LED on |
| - | - | Wait for 400000 loop iterations |
| 0x48000414 | GPIOB->ODR | Clear bit 1: LED off |
| - | - | Wait for 400000 loop iterations and repeat |

The masks, volatile register accesses, and delay loops are the same as in example
01. ODR accesses are retained to match that example's exact operation sequence.
The code assumes the GPIO reset configuration. The delay is approximate.

HAL_Lib/include contains the required STM32 and CMSIS headers. The
microcontroller-specific startup.s and stm32g431cb.ld are stored in
HAL_Lib/STM32G431CBU. Startup and linker contents and compiler settings match
example 01: no FPU, no optimization, and no LTO. Startup only supplies the stack
pointer, reset vector, and branch to main; it does not initialize RAM or C++
constructors.
