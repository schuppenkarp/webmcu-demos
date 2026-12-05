# UART example scope

- uC.Clock, uC.DO, uC.Task, uC.UART; no DI or Pin class.
- CPU/APB clock: HSI16 + PLL, 160 MHz.
- Green LED: PB1. USART3: PB10 TX, PB11 RX, 1 Mbit/s, 8N1, FIFO enabled.
- Task1: TIM17, 1 kHz, accumulates dt, formats elapsed seconds,
  enqueues the message, and toggles PB1.
- Task2: TIM6, 25 kHz, higher priority; RX/TX ring-buffer transfers only.
- UART polling is bounded to eight bytes per direction and call.
- No UART interrupts, DMA, CAN implementation, parsing, or formatting in Task2.
- Main consumes RX data; Task1 produces TX data. Each ring buffer has one
  producer and one consumer, including nested timer interrupt use.
- Hardware-independent buffers reside in the project-local libraries directory.
- Full interrupt-capable startup initializes data, BSS, and constructors.

- Task.set takes TaskStartTrigger startTrigger as its final parameter.
- startImmediate starts the timer after configuration; there is no Task.start.
- Task.set assigns the requested interrupt priority before starting its timer.

Frequency and baud-rate arguments use the hardware-independent factors from
libraries/units/Units.hpp, for example 160 * MHz, 1 * MHz, 25 * kHz, and 1 * MBaud.

- Callbacks take (float dt, bool Reset); initialization runs once before start.
- Configure Task1 before Task2 so buffers are initialized before polling begins.
- Calculate application states first, then publish outputs in the final block.

Task.set accepts uint32_t priority immediately after the callback argument.
Smaller priority numbers preempt larger ones (Task1: 2, communication Task2: 1).
The HAL uses all implemented NVIC priority bits for preemption and rejects
priorities outside 0..15 before changing the timer. Shared NVIC interrupt lines
also share their priority. No external NVIC setup is required.
