# Minimal DIO HAL example

This example separates digital input and output into two classes:
`uC.DI.read(pin)` reads a digital level and `uC.DO.write(pin, value)` drives an
output. The main program reads the active-low board button on PC15 and turns
the green LED on PB1 off while the button is pressed and on while it is released. The button uses the board's
external pull-up; the HAL does not configure internal pull resistors.

DIO.hpp declares only the four LED outputs PB1, PB2, PC6, and PC14, plus PC15.

## Source structure

| File | Purpose |
|---|---|
| main.cpp | Application using the public HAL interface |
| HAL_Lib/HAL.hpp | Public include entry point |
| HAL_Lib/STM32G431CBU/STM32G431CBU.hpp | Controller containing DI and DO; declares uC |
| HAL_Lib/STM32G431CBU/STM32G431CBU.cpp | Defines the global controller instance uC |
| HAL_Lib/STM32G431CBU/DIO.hpp | Port descriptors, GPIO clock activation, four LED pins, and the button pin |
| HAL_Lib/STM32G431CBU/DI.hpp | Declares the only input method: read |
| HAL_Lib/STM32G431CBU/DI.cpp | Enables digital input when needed and reads IDR |
| HAL_Lib/STM32G431CBU/DO.hpp | Declares the only output method: write |
| HAL_Lib/STM32G431CBU/DO.cpp | Writes BSRR and selects output mode directly |
| HAL_Lib/include/ | Required STM32 device and CMSIS headers |
| HAL_Lib/STM32G431CBU/startup.s | Microcontroller-specific firmware startup |
| HAL_Lib/STM32G431CBU/stm32g431cb.ld | Microcontroller-specific memory layout |

## Write operation

1. Enable the GPIO port clock and read the clock register back.
2. Atomically set or reset the output latch through BSRR.
3. Select output mode in MODER, preserving other pins and OTYPER.

Push-pull/open-drain selection is left unchanged. After reset, the LED outputs
use the hardware's default push-pull setting. No Pin class or additional
peripheral interfaces are included.

## Read operation

1. Enable the GPIO port clock and read the clock register back.
2. If the pin is in analog mode, select input mode (MODER=00).
3. Read the pin level from IDR and return it as bool.

Existing digital modes remain unchanged, allowing DI.read to read an output
without reconfiguring it. DI.read returns the electrical level; main.cpp applies
the active-low button interpretation.

## Minimal startup

startup.s is identical to the minimal startup in 03_mini_DIO__ST_Registernames:
only the initial stack pointer, reset vector, and branch to main are provided.
There is no IRQ table, RAM initialization, C++ constructor initialization, or FPU
activation. The project is configured without an FPU. The current DI and DO
classes have no runtime state and require no constructor initialization.
This keeps startup overhead equal when comparing direct register access with HAL
access. Compiler optimization and LTO settings are unchanged.
