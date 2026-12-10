#include "Task.hpp"
#include "TimerCore.hpp"

namespace {
using namespace TimerCore;

struct Callbacks {
  TaskCallback periodic;
  TimerEventCallback update;
  TimerEventCallback compare[4];
  float dt;
};
Callbacks callbacks[count]{};

bool priorityAllowed(IRQn_Type vector, uint32_t priority) {
  return priority < (1u << __NVIC_PRIO_BITS) &&
         (!NVIC_GetEnableIRQ(vector) || NVIC_GetPriority(vector) == priority);
}

uint32_t vectorMask(const TimerInfo& timer, IRQn_Type vector) {
  return (vector == timer.update ? TIM_DIER_UIE : 0u) |
         (vector == timer.compare ? ((1u << timer.channels) - 1u) << 1u : 0u);
}

bool periodicPriorityAllowed(uint32_t i, uint32_t priority) {
  const auto vector = timers[i].update;
  if (priorityAllowed(vector, priority)) return true;
  if (use[i].owner != Owner::Task || callbacks[i].update) return false;
  // Reconfiguring the sole periodic task may change its priority.
  for (uint32_t other = 0; other < count; ++other) {
    const auto mask = vectorMask(timers[other], vector);
    if (other != i && use[other].owner != Owner::None && mask &&
        (registers(other)->DIER & mask)) return false;
  }
  return true;
}

bool registerEvent(uint32_t i, uint32_t flag, IRQn_Type vector, TimerEventCallback& slot,
                   TimerEventCallback callback, uint32_t priority, bool keepEnabled = false) {
  if (callback && !priorityAllowed(vector, priority)) return false;
  auto* timer = registers(i);
  if (use[i].syncUpdate) use[i].syncUpdate(i);
  if (!keepEnabled) {
    if (flag == TIM_DIER_UIE) use[i].updateDue = false;
    timer->SR = ~flag;
  }
  slot = callback;
  if (callback) {
    NVIC_SetPriority(vector, priority);
    timer->DIER |= flag;
    NVIC_EnableIRQ(vector);
  } else if (!keepEnabled) timer->DIER &= ~flag;
  return true;
}

void dispatchTimer(uint32_t i, uint32_t mask) {
  auto* timer = registers(i);
  auto& active = use[i];
  const auto& state = callbacks[i];
  uint32_t fired;
  bool update;
  {
    IrqGuard guard;
    fired = timer->SR & timer->DIER & mask;
    if (active.syncUpdate) active.syncUpdate(i);
    update = (mask & TIM_SR_UIF) && (active.updateDue || (fired & TIM_SR_UIF));
    if (update) active.updateDue = false;
    if (fired) timer->SR = ~fired;
  }
  if (update) {
    if (state.periodic) state.periodic(state.dt, false);
    if (state.update) state.update();
  }
  for (uint32_t ch = 0; ch < timers[i].channels; ++ch)
    if ((fired & (TIM_SR_CC1IF << ch)) && state.compare[ch]) state.compare[ch]();
}

void dispatchVector(IRQn_Type vector, TimerEventCallback projectHandler) {
  for (uint32_t i = 0; i < count; ++i) {
    if (use[i].owner == Owner::None) continue;
    if (const auto mask = vectorMask(timers[i], vector)) dispatchTimer(i, mask);
  }
  if (projectHandler) projectHandler();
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

  const auto i = indexOf(timer);
  if (i == count || !callback || use[i].owner == Owner::Pwm) return 0.0f;
  const auto& info = timers[i];
  auto& state = callbacks[i];
  if (!periodicPriorityAllowed(i, priority)) return 0.0f;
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
  if (ticks - 1u > (timer == TIM2 ? UINT32_MAX : UINT16_MAX)) return 0.0f;

  auto& gate = clockGate(info);
  gate |= info.gate;
  (void)gate;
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
  use[i].owner = Owner::Task;
  state.periodic = callback;
  state.dt = float(prescaler) * float(ticks) / float(timerHz);
  const float actualTaskHz = float(timerHz) / (float(prescaler) * float(ticks));

  // Initialize application state exactly once, with the timer still stopped.
  callback(state.dt, true);
  timer->CNT = 0;
  timer->SR = 0;

  // Configuration is complete before the timer can invoke its callback.
  NVIC_SetPriorityGrouping(0);
  NVIC_SetPriority(info.update, priority);
  timer->DIER = TIM_DIER_UIE;
  NVIC_EnableIRQ(info.update);
  timer->CR1 |= TIM_CR1_CEN;
  return actualTaskHz;
}


void Task::stop(TIM_TypeDef* timer) {
  const auto i = indexOf(timer);
  if (i == count || use[i].owner != Owner::Task) return;

  // Do not disable the NVIC line: another timer may share this interrupt.
  timer->DIER &= ~TIM_DIER_UIE;
  timer->CR1 &= ~TIM_CR1_CEN;
  timer->SR = ~TIM_SR_UIF;
}

void Task::reset(TIM_TypeDef* timer) {
  const auto i = indexOf(timer);
  if (i != count && use[i].owner == Owner::Task) timer->CNT = 0;
}

bool Task::onUpdate(TIM_TypeDef* timer, TimerEventCallback callback, uint32_t irqPriority) {
  IrqGuard guard;
  const auto i = indexOf(timer);
  return i != count && use[i].owner != Owner::None &&
         registerEvent(i, TIM_DIER_UIE, timers[i].update, callbacks[i].update,
                       callback, irqPriority, callbacks[i].periodic != nullptr);
}

bool Task::onCompare(TIM_TypeDef* timer, TimerChannel channel, TimerEventCallback callback, uint32_t irqPriority) {
  IrqGuard guard;
  const auto i = indexOf(timer), ch = uint32_t(channel);
  return i != count && ch < timers[i].channels && (use[i].compareMask & (1u << ch)) &&
         registerEvent(i, TIM_DIER_CC1IE << ch, timers[i].compare, callbacks[i].compare[ch], callback, irqPriority);
}

extern "C" {
#define TASK_TIMER_VECTOR(handler, vector) \
  void handler() __attribute__((weak)); \
  void Task_##handler() { dispatchVector(vector, handler); }

TASK_TIMER_VECTOR(TIM1_BRK_TIM15_IRQHandler, TIM1_BRK_TIM15_IRQn)
TASK_TIMER_VECTOR(TIM1_UP_TIM16_IRQHandler, TIM1_UP_TIM16_IRQn)
TASK_TIMER_VECTOR(TIM1_TRG_COM_TIM17_IRQHandler, TIM1_TRG_COM_TIM17_IRQn)
TASK_TIMER_VECTOR(TIM1_CC_IRQHandler, TIM1_CC_IRQn)
TASK_TIMER_VECTOR(TIM2_IRQHandler, TIM2_IRQn)
TASK_TIMER_VECTOR(TIM3_IRQHandler, TIM3_IRQn)
TASK_TIMER_VECTOR(TIM4_IRQHandler, TIM4_IRQn)
TASK_TIMER_VECTOR(TIM6_DAC_IRQHandler, TIM6_DAC_IRQn)
TASK_TIMER_VECTOR(TIM7_IRQHandler, TIM7_IRQn)
TASK_TIMER_VECTOR(TIM8_UP_IRQHandler, TIM8_UP_IRQn)
TASK_TIMER_VECTOR(TIM8_CC_IRQHandler, TIM8_CC_IRQn)
#undef TASK_TIMER_VECTOR
}
