#pragma once

#include "../../../Vendor/stm32g431xx.h"

namespace TimerCore {

struct TimerInfo {
  uintptr_t base;
  uint32_t gate;
  IRQn_Type update;
  IRQn_Type compare;
  uint8_t channels;
  bool apb2;
  bool deadTime;
  bool slaveMode;
};

// The first eight entries follow PwmTimer. The remaining timers have no channels.
inline constexpr TimerInfo timers[] = {
  {TIM1_BASE,  RCC_APB2ENR_TIM1EN,   TIM1_UP_TIM16_IRQn,     TIM1_CC_IRQn,          4, true,  true,  true },
  {TIM2_BASE,  RCC_APB1ENR1_TIM2EN,  TIM2_IRQn,              TIM2_IRQn,             4, false, false, true },
  {TIM3_BASE,  RCC_APB1ENR1_TIM3EN,  TIM3_IRQn,              TIM3_IRQn,             4, false, false, true },
  {TIM4_BASE,  RCC_APB1ENR1_TIM4EN,  TIM4_IRQn,              TIM4_IRQn,             4, false, false, true },
  {TIM8_BASE,  RCC_APB2ENR_TIM8EN,   TIM8_UP_IRQn,           TIM8_CC_IRQn,          4, true,  true,  true },
  {TIM15_BASE, RCC_APB2ENR_TIM15EN,  TIM1_BRK_TIM15_IRQn,    TIM1_BRK_TIM15_IRQn,   2, true,  true,  true },
  {TIM16_BASE, RCC_APB2ENR_TIM16EN,  TIM1_UP_TIM16_IRQn,     TIM1_UP_TIM16_IRQn,    1, true,  true,  false},
  {TIM17_BASE, RCC_APB2ENR_TIM17EN,  TIM1_TRG_COM_TIM17_IRQn,TIM1_TRG_COM_TIM17_IRQn,1, true,  true,  false},
  {TIM6_BASE,  RCC_APB1ENR1_TIM6EN,  TIM6_DAC_IRQn,          TIM6_DAC_IRQn,         0, false, false, false},
  {TIM7_BASE,  RCC_APB1ENR1_TIM7EN,  TIM7_IRQn,              TIM7_IRQn,             0, false, false, false},
};
inline constexpr uint32_t count = sizeof(timers) / sizeof(timers[0]);

enum class Owner : uint8_t { None, Task, Pwm };

struct TimerUse {
  void (*syncUpdate)(uint32_t index);
  Owner owner;
  uint8_t compareMask;
  bool updateDue;
};
extern TimerUse use[count];

class IrqGuard {
  uint32_t saved = __get_PRIMASK();
public:
  IrqGuard() { __disable_irq(); }
  ~IrqGuard() { __set_PRIMASK(saved); }
};

inline uint32_t indexOf(const TIM_TypeDef* timer) {
  const auto base = uintptr_t(timer);
  for (uint32_t i = 0; i < count; ++i) if (timers[i].base == base) return i;
  return count;
}

inline TIM_TypeDef* registers(uint32_t index) { return (TIM_TypeDef*)timers[index].base; }

inline volatile uint32_t& clockGate(const TimerInfo& timer) {
  return timer.apb2 ? RCC->APB2ENR : RCC->APB1ENR1;
}

} // namespace TimerCore
