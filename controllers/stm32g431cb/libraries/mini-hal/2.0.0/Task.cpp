#include "Task.hpp"

namespace {
struct Timer {
  TIM_TypeDef* regs;
  volatile uint32_t* clock;
  uint32_t mask;
  IRQn_Type irq;
  uint32_t max;
  TaskCallback callback;
  float dt = 0.0f;
};

Timer timers[] = {
    {TIM1, &RCC->APB2ENR, RCC_APB2ENR_TIM1EN, TIM1_UP_TIM16_IRQn, 0xFFFFu, nullptr},
    {TIM2, &RCC->APB1ENR1, RCC_APB1ENR1_TIM2EN, TIM2_IRQn, 0xFFFFFFFFu, nullptr},
    {TIM3, &RCC->APB1ENR1, RCC_APB1ENR1_TIM3EN, TIM3_IRQn, 0xFFFFu, nullptr},
    {TIM4, &RCC->APB1ENR1, RCC_APB1ENR1_TIM4EN, TIM4_IRQn, 0xFFFFu, nullptr},
    {TIM6, &RCC->APB1ENR1, RCC_APB1ENR1_TIM6EN, TIM6_DAC_IRQn, 0xFFFFu, nullptr},
    {TIM7, &RCC->APB1ENR1, RCC_APB1ENR1_TIM7EN, TIM7_IRQn, 0xFFFFu, nullptr},
    {TIM8, &RCC->APB2ENR, RCC_APB2ENR_TIM8EN, TIM8_UP_IRQn, 0xFFFFu, nullptr},
    {TIM15, &RCC->APB2ENR, RCC_APB2ENR_TIM15EN, TIM1_BRK_TIM15_IRQn, 0xFFFFu, nullptr},
    {TIM16, &RCC->APB2ENR, RCC_APB2ENR_TIM16EN, TIM1_UP_TIM16_IRQn, 0xFFFFu, nullptr},
    {TIM17, &RCC->APB2ENR, RCC_APB2ENR_TIM17EN, TIM1_TRG_COM_TIM17_IRQn, 0xFFFFu, nullptr},
};

Timer* timerInfo(TIM_TypeDef* timer) {
  for (auto& info : timers)
    if (info.regs == timer)
      return &info;
  return nullptr;
}
} // namespace

float Task::set(TIM_TypeDef* timer,
                uint32_t timerHz,
                uint32_t counterHz,
                float taskHz,
                TaskCallback callback,
                uint32_t priority,
                TaskStartTrigger startTrigger) {
  if (priority >= (1u << __NVIC_PRIO_BITS))
    return 0.0f;

  if (startTrigger != startImmediate)
    return 0.0f;

  Timer* info = timerInfo(timer);
  if (!info || !callback)
    return 0.0f;
  if (!timerHz || !counterHz || !(taskHz > 0.0f))
    return 0.0f;
  if (counterHz > timerHz || !(taskHz <= counterHz))
    return 0.0f;

  uint64_t prescaler = (uint64_t(timerHz) + counterHz / 2u) / counterHz;
  if (prescaler > 65536u)
    return 0.0f;
  // Preserve fractional task rates. Round and range-check before conversion.
  // This division is setup work only; interrupt callbacks use precomputed dt.
  float roundedTicks = float(timerHz) / (float(prescaler) * taskHz) + 0.5f;
  if (!(roundedTicks >= 1.0f && roundedTicks <= 4294967296.0f))
    return 0.0f;
  uint64_t ticks = uint64_t(roundedTicks);
  if (ticks - 1u > info->max)
    return 0.0f;

  *info->clock |= info->mask;
  (void)*info->clock;
  timer->DIER = 0;
  timer->CR1 = 0;
  timer->CR2 = 0;
  if (timer != TIM6 && timer != TIM7)
    timer->SMCR = 0;
  if (timer == TIM1 || timer == TIM8 || timer == TIM15 || timer == TIM16 || timer == TIM17)
    timer->RCR = 0;
  timer->PSC = (uint32_t)(prescaler - 1);
  timer->ARR = (uint32_t)(ticks - 1);
  // Load PSC/ARR immediately, then discard the generated update flag.
  timer->EGR = TIM_EGR_UG;
  timer->SR = 0;
  info->callback = callback;
  info->dt = float(prescaler) * float(ticks) / float(timerHz);
  const float actualTaskHz = float(timerHz) / (float(prescaler) * float(ticks));

  // Initialize application state exactly once, with the timer still stopped.
  callback(info->dt, true);
  timer->CNT = 0;
  timer->SR = 0;

  // Configuration is complete before the timer can invoke its callback.
  NVIC_SetPriorityGrouping(0);
  NVIC_SetPriority(info->irq, priority);
  timer->DIER = TIM_DIER_UIE;
  NVIC_EnableIRQ(info->irq);
  timer->CR1 |= TIM_CR1_CEN;
  return actualTaskHz;
}


void Task::stop(TIM_TypeDef* timer) {
  Timer* info = timerInfo(timer);
  if (!info || !info->callback)
    return;

  // Do not disable the NVIC line: another timer may share this interrupt.
  timer->DIER &= ~TIM_DIER_UIE;
  timer->CR1 &= ~TIM_CR1_CEN;
  timer->SR = ~TIM_SR_UIF;
}

void Task::reset(TIM_TypeDef* timer) {
  Timer* info = timerInfo(timer);
  if (info && info->callback)
    timer->CNT = 0;
}

namespace {
void dispatch(TIM_TypeDef* timer) {
  Timer* info = timerInfo(timer);
  if (!info || !info->callback)
    return;

  if ((timer->SR & TIM_SR_UIF) && (timer->DIER & TIM_DIER_UIE)) {
    // Timer status flags clear on writing zero; preserve other pending events.
    timer->SR = ~TIM_SR_UIF;
    info->callback(info->dt, false);
  }
}
} // namespace

extern "C" {
void TIM1_BRK_TIM15_IRQHandler() {
  dispatch(TIM15);
}
void TIM1_UP_TIM16_IRQHandler() {
  dispatch(TIM1);
  dispatch(TIM16);
}
void TIM1_TRG_COM_TIM17_IRQHandler() {
  dispatch(TIM17);
}
void TIM2_IRQHandler() {
  dispatch(TIM2);
}
void TIM3_IRQHandler() {
  dispatch(TIM3);
}
void TIM4_IRQHandler() {
  dispatch(TIM4);
}
void TIM6_DAC_IRQHandler() {
  dispatch(TIM6);
}
void TIM7_IRQHandler() {
  dispatch(TIM7);
}
void TIM8_UP_IRQHandler() {
  dispatch(TIM8);
}
}
