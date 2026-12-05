# 05 - Minimal Timer Task

The CPU/APB/timer clock is explicitly set to 160 * MHz using the external 8 MHz oscillator and PLL.
TIM17 uses a 1 * MHz counter and a 1 * kHz task rate (PSC=159, ARR=999).
Related configuration calls are aligned in columns and repeat the input clock.

## Callback lifecycle

Task.set calls Task1(dt, false) once while the timer is stopped, then starts it
with startImmediate. Every timer interrupt calls Task1(dt, true). dt is in
seconds, calculated once from the actual configured period. Here dt = 1 * ms.
This avoids a division on every callback and accounts for timer rounding.
The return value of Task.set remains the actual task frequency in Hz.
Future startTrigger modes can add hardware coupling; only startImmediate exists.

## Calculation and output image

Task1 first calculates one state, then applies all outputs in a final block:

```cpp
FloatIntegrator t;

void Task1(float dt, bool Reset) {
  if      (Reset          ) t = dt / 2;
  else if (t + dt < 1 * sec) t = t + dt;
  else                       t = dt / 2;

  if (t < 100 * ms) uC.DO.write(PB1, true);
  else             uC.DO.write(PB1, false);
}
```

Initialization sets t to dt/2 and switches the green LED on. Timer callbacks
advance the compensated time state; the LED turns off when t reaches 100 * ms.
The next time state t + dt is compared with 1 * sec before it is committed.
At 1 * kHz, pulse starts are 1000 callbacks (1 s) apart, with a 100 ms on-time.

FloatIntegrator stores value and its correction rest. Assignment from float
resets rest. operator+ returns an accumulator so `t = t + dt` copies both parts;
operator+= is also supported. Comparisons use value only and ignore rest for speed.
The complete class is implemented header-only in FloatIntegrator.hpp.
Do not enable floating-point reassociation such as -ffast-math.
The debugger watches t.value and t.rest.

HAL_Lib contains Clock, DO, DIO, Task, the controller, STM32/CMSIS headers, and
microcontroller-specific startup/linker files. libraries contains Units.hpp and the
hardware-independent accumulator. Full startup initializes state and supplies
timer interrupt vectors. There are no busy waits, UART, or communication buffers.
The physical external oscillator tolerance affects the nominal pulse timing.

Task.set accepts fractional task frequencies as float, including 0.5 * Hz.
The counter frequency must allow the period to fit the timer: for TIM17,
10 * kHz and 0.5 * Hz require 20000 counts (ARR=19999).

Clock.set(ExternalOscillator, 160 * MHz, 8 * MHz, PF1) enables the board
oscillator through PF1 before configuring HSE bypass and PLL. The enable-pin
overload accepts ExternalOscillator only; internal/crystal clock setup uses
the original overload without an enable pin.

Task.set accepts uint32_t priority immediately after the callback argument.
Smaller priority numbers preempt larger ones (Task1: 2, communication Task2: 1).
The HAL uses all implemented NVIC priority bits for preemption and rejects
priorities outside 0..15 before changing the timer. Shared NVIC interrupt lines
also share their priority. No external NVIC setup is required.
