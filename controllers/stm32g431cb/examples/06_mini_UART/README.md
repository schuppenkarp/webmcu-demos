# 06 - Minimal UART with a Communication Task

USART3 runs at 1 Mbit/s, 8N1, with RX/TX FIFOs enabled. Connect PB10 (TX), PB11
(RX), and GND to a suitable UART interface. The CPU and both APB buses run at
160 MHz from the external 8 MHz oscillator and PLL. In `main()`,
`uC.DO.write(PF1, true)` enables the oscillator before `uC.Clock.set()`.
UART BRR=160 gives a nominal baud rate of 1000000.

## Tasks

| Task | Timer | Rate | Work |
|---|---|---|---|
| Task1 | TIM17 | 1 kHz | Accumulate dt; every second enqueue the next seconds count and toggle green LED PB1 |
| Task2 | TIM6 | 25 kHz | Transfer UART RX FIFO to RX ring buffer and TX ring buffer to UART TX FIFO |

Task2 contains only the two buffer transfer calls. It does not format, parse,
control LEDs, or wait for hardware. UART interrupts and DMA are not enabled.
TIM6 has NVIC priority 1 and TIM17 priority 2, allowing Task2 to preempt Task1,
including during string formatting. All implemented priority bits are used for
preemption. main continuously consumes and discards received bytes; application
parsing can replace that consumer without changing Task2.

Task1 enqueues `1 s\r\n`, `2 s\r\n`, and so on. It is the only TX producer;
Task2 is the only TX consumer. Task2 is the only RX producer; main is the only
RX consumer. The SPSC buffers use acquire/release atomic indices. No dynamic
allocation is used by the buffer classes. Formatting is restricted to Task1.

## Timing and bounds

TIM17 uses PSC=159 and ARR=999. TIM6 uses PSC=159 and ARR=39.
Both counters run at 1 MHz; Task2 is invoked every 40 microseconds.
Each UART buffer call transfers at most eight bytes, even if hardware continues
to receive/transmit during the call. STM32G431 USART RX and TX FIFOs each hold
eight bytes. At 1 Mbit/s with 8N1 framing, four bytes arrive per nominal 40-us
period, leaving FIFO capacity for scheduling latency. The transfer budget is
therefore sufficient for the requested nominal full-duplex UART rate.

The 25 kHz schedule is also a place to add future CAN polling; CAN is not
implemented here. A future CAN implementation must account for actual FIFO
capacity, minimum frame time, polling work, and combined interrupt latency.
The UART task has a bounded byte budget, but its worst-case execution time and
FIFO servicing margin still require measurement on the board under load.
Timer and baud accuracy follow the physical HSI oscillator tolerance.

UART_RXdata has 1023 usable bytes; UART_TXdata has 255. A full RX ring buffer
cannot accept additional input, so the application consumer must keep up.
StringBuffer.printf inserts complete messages only and returns false if full.
The short once-per-second messages fit comfortably at the configured baud rate.

## Libraries and startup

HAL_Lib contains only Clock, DO, DIO, Task, UART, the controller, and required
STM32/CMSIS headers. Task.cpp lists TIM6 and TIM17 only.
libraries/buffers contains hardware-independent Ring_Buffer.h and StringBuffer.h.
libraries/text contains TextFormatter.h, which implements the print methods
without libc formatting. Task1 still calls printU32 and print for its UART message.
Each project keeps its own dependencies to remain self-contained.
UART.hpp accepts buffer types as templates and does not depend on StringBuffer.

startup.s and stm32g431cb.ld remain in HAL_Lib/uC. Full startup is
required to initialize RAM, counters, buffers, and timer state and provide timer
interrupt vectors. The UART has no dedicated interrupt handler.

FIFO reference: ST STM32G431 datasheet, USART features table:
https://www.st.com/resource/en/datasheet/stm32g431r8.pdf

## Task start selection

Task.set configures and starts the timer in one call. Its final argument is the
explicit TaskStartTrigger value startImmediate, for example:

```cpp
uC.Task.set(TIM17, 160 * MHz, 1 * MHz, 1 * kHz, Task1, 2, startImmediate);
```

There is no separate Task.start method. Only startImmediate is implemented.
The typed startTrigger parameter leaves room for future hardware trigger/coupling
modes; sequential calls do not synchronize timers. Task.set accepts the priority after the callback and sets the NVIC priority
before starting the timer; no external NVIC calls are required.

Frequency and baud-rate arguments use the hardware-independent factors from
libraries/units/Units.hpp, for example 160 * MHz, 1 * MHz, 25 * kHz, and 1 * MBaud.

## Callback initialization and output-oriented calculation

Task callbacks have the signature void(float dt, bool Reset). Task.set invokes
its callback once with Reset=true while its timer is stopped. Cyclic calls
receive Reset=false; dt is the actual timer period in seconds (Task1: 1 * ms,
Task2: 40 microseconds), calculated once during configuration.

Task1 is configured first so it initializes counters and both ring buffers before
Task2 can access them. Task1 accumulates dt using FloatIntegrator and subtracts
1 * sec after each elapsed second, keeping the fractional remainder. State is
calculated first; message creation and LED output form the final output block.
Task2 skips its initialization call and performs only RX/TX transfers cyclically.
The complete header-only class is in libraries/math/FloatIntegrator.hpp. Addition and assignment of accumulator expressions preserve the residual;
assignment from float resets it. Do not enable floating-point reassociation.

Task.set accepts fractional task frequencies as float, including 0.5 * Hz.
The counter frequency must allow the period to fit the timer: for TIM17,
10 * kHz and 0.5 * Hz require 20000 counts (ARR=19999).

Task.set accepts uint32_t priority immediately after the callback argument.
Smaller priority numbers preempt larger ones (Task1: 2, communication Task2: 1).
The HAL uses all implemented NVIC priority bits for preemption and rejects
priorities outside 0..15 before changing the timer. Shared NVIC interrupt lines
also share their priority. No external NVIC setup is required.

## Output-oriented Task1 structure

Each calculated variable has its own complete decision block, in dependency
order: secondElapsed, t, seconds, led. A branch calculates only the variable
named by that block. Explicit self-assignments document the retained-state case.
No shared event branch updates several states at once. The final output blocks
apply the RX buffer initialization, TX message, and PB1 state independently.
