# Task example scope

- uC.Clock, uC.DO, uC.Task; green LED PB1.
- External 8 MHz oscillator + PLL, CPU/APB/TIM17 at 160 * MHz.
- Task.set(TIM17, 160 * MHz, 1 * MHz, 1 * kHz, Task1, 2, startImmediate).
- TaskCallback is void(float dt, bool Reset).
- One initialization callback with Reset=true before enabling timer interrupts.
- Cyclic callbacks use Reset=false and the actual configured period in seconds.
- FloatIntegrator t uses compensated addition, float assignment, and comparison.
- Calculate state first, then apply outputs in one final block.
- Initialize with dt/2, compare the next state t + dt, and reset to dt/2 at rollover.
- No UART, DI, or communication-buffer dependencies.

Clock.set(ExternalOscillator, 160 * MHz, 8 * MHz, PF1) enables the board
oscillator through PF1 before configuring HSE bypass and PLL. The enable-pin
overload accepts ExternalOscillator only; internal/crystal clock setup uses
the original overload without an enable pin.

Task.set accepts uint32_t priority immediately after the callback argument.
Smaller priority numbers preempt larger ones (Task1: 2, communication Task2: 1).
The HAL uses all implemented NVIC priority bits for preemption and rejects
priorities outside 0..15 before changing the timer. Shared NVIC interrupt lines
also share their priority. No external NVIC setup is required.
