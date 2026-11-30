#pragma once
#include "stm32g431xx.h"

using TaskCallback = void (*)(float dt, bool Reset);

// Explicit start selection; timer coupling can add hardware trigger modes later.
enum TaskStartTrigger { startImmediate };

class Task {
public:
  // Fractional taskHz values are supported, for example 0.5 * Hz.
  // Returns the actual task frequency in Hz, or 0.0f for invalid settings.
  // Configures and starts the timer according to startTrigger.
  // Calls callback(dt, true) once before starting the timer.
  // Then calls callback(dt, false) in interrupt context; it must not block.
  // dt is the actual configured timer period in seconds.
  // priority: lower numbers preempt higher numbers; all priority bits are preemption bits.
  float set(TIM_TypeDef* timer,
            uint32_t timerHz,
            uint32_t counterHz,
            float taskHz,
            TaskCallback callback,
            uint32_t priority,
            TaskStartTrigger startTrigger);
  void stop(TIM_TypeDef* timer);
  void reset(TIM_TypeDef* timer);
};
