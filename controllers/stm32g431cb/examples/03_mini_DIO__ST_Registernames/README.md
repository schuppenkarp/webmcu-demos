# 03 - DIO - ST Register Names

This example uses the structure of 02_mini_Blink__ST_Registernames and the
button/LED behavior of 04_mini_DIO_HAL. All GPIO operations are written directly
in main.cpp using ST register names. There are no DI/DO classes, controller
objects, or pin descriptors.

## Behavior

| PC15 button | Input level | PB1 green LED |
|---|---|---|
| Pressed | Low | Off |
| Released | High | On |

The active-low button uses the board's external pull-up. No internal pull
resistors are configured, matching the HAL example.

## Register operations

Each loop iteration performs the same GPIO actions as the HAL example:

1. Enable the GPIOC clock and read AHB2ENR back for synchronization.
2. Convert PC15 from analog to input mode if needed; retain existing digital modes.
3. Read PC15 from GPIOC->IDR and interpret the button as active low.
4. Enable the GPIOB clock and read AHB2ENR back for synchronization.
5. Set or reset PB1 atomically through GPIOB->BSRR according to the button state.
6. Select PB1 output mode through GPIOB->MODER, preserving other pins and OTYPER.

## Files and build

HAL_Lib/include contains the required STM32 and CMSIS headers.
HAL_Lib/STM32G431CBU contains startup.s and stm32g431cb.ld.
The structure, startup, linker script, and build settings are copied from example
02: no FPU, no optimization, and no LTO. Startup provides only the stack pointer,
reset vector, and branch to main; there is no RAM or C++ constructor initialization.
The program does not require global or static runtime data.
