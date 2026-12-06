#include "PWM.hpp"

namespace {
constexpr uint8_t noPin = UINT8_MAX;
constexpr uint64_t fullDuty = uint64_t(1) << 32;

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

// Order follows PwmTimer. One ARR value is reserved so CCR can represent 100%.
constexpr TimerInfo timers[] = {
  {TIM1_BASE,  RCC_APB2ENR_TIM1EN,  TIM1_UP_TIM16_IRQn, TIM1_CC_IRQn, 4, true,  true,  true },
  {TIM2_BASE,  RCC_APB1ENR1_TIM2EN, TIM2_IRQn,          TIM2_IRQn,    4, false, false, true },
  {TIM3_BASE,  RCC_APB1ENR1_TIM3EN, TIM3_IRQn,          TIM3_IRQn,    4, false, false, true },
  {TIM4_BASE,  RCC_APB1ENR1_TIM4EN, TIM4_IRQn,          TIM4_IRQn,    4, false, false, true },
  {TIM8_BASE,  RCC_APB2ENR_TIM8EN,  TIM8_UP_IRQn,       TIM8_CC_IRQn, 4, true,  true,  true },
  {TIM15_BASE, RCC_APB2ENR_TIM15EN, TIM1_BRK_TIM15_IRQn,TIM1_BRK_TIM15_IRQn, 2, true, true, true },
  {TIM16_BASE, RCC_APB2ENR_TIM16EN, TIM1_UP_TIM16_IRQn, TIM1_UP_TIM16_IRQn,  1, true, true, false},
  {TIM17_BASE, RCC_APB2ENR_TIM17EN, TIM1_TRG_COM_TIM17_IRQn, TIM1_TRG_COM_TIM17_IRQn, 1, true, true, false},
};
constexpr uint32_t timerCount = sizeof(timers) / sizeof(timers[0]);

enum class Use : uint8_t { Free, Compare, Output, Pair };
struct Channel {
  Use use;
  uint8_t firstPin;
  uint8_t firstAf;
  uint8_t secondPin;
  uint8_t secondAf;
  bool inverse;
  bool activeLow;
  bool inverseLow;
  bool enabled;
  uint64_t duty;
  PwmDriver::Callback callback;
};
struct Timer {
  uint32_t hz;
  uint32_t psc;
  uint32_t activeArr;
  uint32_t nextArr;
  uint8_t activeDead;
  uint8_t nextDead;
  bool pending;
  bool updateDue;
  PwmDriver::Callback update;
  Channel channel[4];
};
Timer state[timerCount]{};

class IrqGuard {
  uint32_t saved = __get_PRIMASK();
public:
  IrqGuard() { __disable_irq(); }
  ~IrqGuard() { __set_PRIMASK(saved); }
};

uint32_t indexOf(TIM_TypeDef* timer) {
  const auto base = reinterpret_cast<uintptr_t>(timer);
  for (uint32_t i = 0; i < timerCount; ++i) if (timers[i].base == base) return i;
  return timerCount;
}

uint32_t position(PwmChannel channel) { return static_cast<uint32_t>(channel); }
uint32_t routedTimer(PwmRoute route) { return static_cast<uint32_t>(route.timer); }
TIM_TypeDef* registers(uint32_t i) { return reinterpret_cast<TIM_TypeDef*>(timers[i].base); }
uint8_t gpioNumber(DIO_Pin pin) { return uint8_t(pin.port.number * 16u + pin.pinNumber); }

bool validPin(uint8_t pin) {
  const uint32_t port = pin / 16u;
  return port <= 2u || port == 5u;
}

bool validRoute(PwmRoute route) {
  const auto i = routedTimer(route);
  const auto ch = position(route.channel);
  return i < timerCount && ch < timers[i].channels && route.af <= 15u && validPin(route.pin) &&
         (!route.complementary || (timers[i].deadTime && (timers[i].channels == 4u || ch == 0u)));
}

bool validPair(PwmPair pair) {
  return validRoute(pair.main) && validRoute(pair.inverse) && !pair.main.complementary &&
         pair.inverse.complementary && pair.main.pin != pair.inverse.pin &&
         pair.main.timer == pair.inverse.timer && pair.main.channel == pair.inverse.channel;
}

uint32_t timerClock(uint32_t i, uint32_t cpuHz) {
  const uint32_t bits = timers[i].apb2
    ? (RCC->CFGR & RCC_CFGR_PPRE2) >> RCC_CFGR_PPRE2_Pos
    : (RCC->CFGR & RCC_CFGR_PPRE1) >> RCC_CFGR_PPRE1_Pos;
  return bits < 4u ? cpuHz : cpuHz >> (bits - 4u); // Timer clock is 2x PCLK when APB is divided.
}

uint32_t periodValue(uint32_t i, uint32_t hz, uint32_t psc, float pwmHz) {
  if (!(pwmHz > 0.0f)) return 0;
  const double ticks = double(hz) / (double(psc + 1u) * pwmHz);
  const uint32_t limit = timers[i].base == TIM2_BASE ? UINT32_MAX : UINT16_MAX;
  if (!(ticks >= 2.0 && ticks <= double(limit))) return 0;
  return uint32_t(ticks + 0.5) - 1u;
}

uint32_t deadTicks(uint32_t code) {
  if (code < 128u) return code;
  if (code < 192u) return (64u + (code & 63u)) * 2u;
  return (32u + (code & 31u)) * (code < 224u ? 8u : 16u);
}

float deadSeconds(uint32_t hz, uint32_t code) {
  return float(double(deadTicks(code)) / hz);
}

bool deadCode(uint32_t hz, float deadTime_s, uint8_t& code) {
  if (!(deadTime_s >= 0.0f && deadTime_s <= deadSeconds(hz, UINT8_MAX))) return false;

  // Compare in the API's float representation, including exact tick boundaries
  // such as 500 * ns at 160 MHz. DTG codes increase monotonically.
  uint32_t low = 0, high = UINT8_MAX;
  while (low < high) {
    const uint32_t middle = (low + high) / 2u;
    if (deadSeconds(hz, middle) < deadTime_s) low = middle + 1u;
    else high = middle;
  }
  code = uint8_t(low);
  return true;
}

uint64_t dutyRatio(float percent) {
  return uint64_t(double(fullDuty) * percent / 100.0 + 0.5);
}

uint32_t compareValue(uint32_t arr, uint64_t duty) {
  if (duty == fullDuty) return arr + 1u;
  const uint32_t rounded = uint32_t((duty * (arr + 1u) + fullDuty / 2u) >> 32);
  return rounded > arr ? arr : rounded;
}

volatile uint32_t& compareRegister(TIM_TypeDef* tim, uint32_t channel) {
  switch (channel) {
    case 0: return tim->CCR1;
    case 1: return tim->CCR2;
    case 2: return tim->CCR3;
    default: return tim->CCR4;
  }
}

volatile uint32_t& compareMode(TIM_TypeDef* tim, uint32_t channel) {
  return channel < 2u ? tim->CCMR1 : tim->CCMR2;
}

void selectCompareMode(TIM_TypeDef* tim, uint32_t channel, bool output) {
  const uint32_t shift = (channel & 1u) * 8u;
  auto& reg = compareMode(tim, channel);
  const uint32_t field = (0xffu | (1u << 16)) << shift;
  const uint32_t pwm1 = TIM_CCMR1_OC1M_1 | TIM_CCMR1_OC1M_2;
  reg = (reg & ~field) | (((output ? pwm1 : 0u) | TIM_CCMR1_OC1PE) << shift);
}

Port portFor(uint8_t pin) {
  const uint32_t port = pin / 16u;
  return {port, GPIOA_BASE + port * (GPIOB_BASE - GPIOA_BASE)};
}

void configurePin(uint8_t pin, uint8_t af, bool activeLow) {
  const uint32_t bit = pin % 16u, shift = 2u * bit, afShift = 4u * (bit % 8u);
  const Port descriptor = portFor(pin);
  descriptor.enableClock();
  auto* port = descriptor.regs();
  port->BSRR = 1u << (bit + (activeLow ? 0u : 16u));
  port->OTYPER &= ~(1u << bit);
  port->PUPDR &= ~(3u << shift);
  port->AFR[bit / 8u] = (port->AFR[bit / 8u] & ~(15u << afShift)) | (uint32_t(af) << afShift);
  port->MODER = (port->MODER & ~(3u << shift)) | (1u << shift); // Inactive GPIO until released.
}

void pinMode(uint8_t pin, bool alternate) {
  const uint32_t shift = 2u * (pin % 16u);
  auto* port = portFor(pin).regs();
  port->MODER = (port->MODER & ~(3u << shift)) | ((alternate ? 2u : 1u) << shift);
}

bool pinUsed(uint8_t pin) {
  if (pin == noPin) return false;
  for (const auto& timer : state)
    for (const auto& slot : timer.channel)
      if ((slot.use == Use::Output || slot.use == Use::Pair) &&
          (slot.firstPin == pin || slot.secondPin == pin)) return true;
  return false;
}

struct Location { uint32_t timer, channel; };
Location findPin(DIO_Pin pin) {
  if (pin.pinNumber >= 16u || pin.port.number > 5u) return {timerCount, 0};
  const auto number = gpioNumber(pin);
  for (uint32_t i = 0; i < timerCount; ++i)
    for (uint32_t ch = 0; ch < timers[i].channels; ++ch) {
      const auto& slot = state[i].channel[ch];
      if ((slot.use == Use::Output || slot.use == Use::Pair) && slot.firstPin == number)
        return {i, ch};
    }
  return {timerCount, 0};
}

bool channelGood(uint32_t i, uint32_t ch) {
  return i < timerCount && state[i].hz && ch < timers[i].channels &&
         state[i].channel[ch].use != Use::Free;
}

void synchronize(uint32_t i) {
  auto& st = state[i];
  if (st.pending && (registers(i)->SR & TIM_SR_UIF)) {
    st.activeArr = st.nextArr;
    st.activeDead = st.nextDead;
    st.pending = false;
  }
}

// Suppress the transfer while writing several preload registers. Remember an
// already-pending update callback before clearing UIF for the new transaction.
void beginTransfer(uint32_t i) {
  auto* tim = registers(i);
  auto& st = state[i];
  tim->CR1 |= TIM_CR1_UDIS;
  synchronize(i);
  if ((tim->SR & TIM_SR_UIF) && st.update) {
    st.updateDue = true;
    NVIC_SetPendingIRQ(timers[i].update);
  }
  tim->SR = ~uint32_t(TIM_SR_UIF);
}

bool initialize(uint32_t i, uint32_t hz, uint32_t psc, uint32_t arr, uint8_t dead) {
  const auto& info = timers[i];
  auto& gate = info.apb2 ? RCC->APB2ENR : RCC->APB1ENR1;
  auto* tim = registers(i);
  if ((gate & info.gate) && ((tim->CR1 & TIM_CR1_CEN) || tim->DIER || tim->CCER)) return false;
  if ((gate & info.gate) && info.deadTime && (tim->BDTR & (TIM_BDTR_LOCK | TIM_BDTR_MOE))) return false;
  gate |= info.gate;
  (void)gate;
  tim->CR1 = TIM_CR1_ARPE | TIM_CR1_URS;
  tim->CR2 = 0;
  if (info.slaveMode) tim->SMCR = 0;
  if (info.deadTime) {
    tim->RCR = 0;
    tim->BDTR = dead;
    tim->DTR2 = TIM_DTR2_DTPE;
  }
  tim->PSC = psc;
  tim->ARR = arr;
  tim->EGR = TIM_EGR_UG;
  tim->SR = 0;
  auto& st = state[i];
  st.hz = hz;
  st.psc = psc;
  st.activeArr = st.nextArr = arr;
  st.activeDead = st.nextDead = dead;
  return true;
}

void releaseOutput(uint32_t i, uint32_t ch) {
  auto* tim = registers(i);
  auto& st = state[i];
  auto& slot = st.channel[ch];
  if (slot.enabled) return;
  tim->CR1 |= TIM_CR1_UDIS;
  synchronize(i);
  // Load the compare value before exposing the pins, including for a manual
  // start directly after write(). Keep any future period's value in preload.
  auto& mode = compareMode(tim, ch);
  const uint32_t preload = TIM_CCMR1_OC1PE << ((ch & 1u) * 8u);
  mode &= ~preload;
  compareRegister(tim, ch) = compareValue(st.activeArr, slot.duty);
  mode |= preload;
  compareRegister(tim, ch) = compareValue(st.nextArr, slot.duty);

  const uint32_t shift = ch * 4u;
  const uint32_t enables = slot.use == Use::Pair ? TIM_CCER_CC1E | TIM_CCER_CC1NE
    : slot.inverse ? TIM_CCER_CC1NE : TIM_CCER_CC1E;
  const uint32_t primaryPolarity = slot.activeLow
    ? (slot.inverse ? TIM_CCER_CC1NP : TIM_CCER_CC1P) : 0u;
  const uint32_t polarity = primaryPolarity | (slot.inverseLow ? TIM_CCER_CC1NP : 0u);
  tim->CCER = (tim->CCER & ~(15u << shift)) | ((enables | polarity) << shift);
  if (timers[i].deadTime) tim->BDTR |= TIM_BDTR_MOE;
  pinMode(slot.firstPin, true);
  if (slot.use == Use::Pair) pinMode(slot.secondPin, true);
  slot.enabled = true;
  tim->CR1 &= ~uint32_t(TIM_CR1_UDIS);
}

bool addRoute(PwmRoute route, const PwmRoute* partner, uint32_t cpuHz, uint32_t counterHz,
              float pwmHz, const float* deadTime_s, float percent, PwmDriver::PairPolarity polarity,
              PwmStart mode, bool defineTimebase) {
  IrqGuard guard;
  if (!validRoute(route) || !(percent >= 0.0f && percent <= 100.0f)) return false;
  const auto i = routedTimer(route), ch = position(route.channel);
  auto& st = state[i];
  auto& slot = st.channel[ch];
  if (slot.use != Use::Free || pinUsed(route.pin) || (partner && pinUsed(partner->pin))) return false;
  const uint32_t hz = defineTimebase ? timerClock(i, cpuHz) : st.hz;
  if (!hz) return false;
  uint32_t psc = st.psc, arr = st.nextArr;
  uint8_t dead = st.nextDead;
  if (defineTimebase) {
    if (!counterHz || counterHz > hz) return false;
    const uint64_t divider = (uint64_t(hz) + counterHz / 2u) / counterHz;
    if (divider > 65536u) return false;
    psc = uint32_t(divider - 1u);
    arr = periodValue(i, hz, psc, pwmHz);
    if (!arr || (st.hz && (st.hz != hz || st.psc != psc || st.nextArr != arr))) return false;
  }
  if (deadTime_s && !deadCode(hz, *deadTime_s, dead)) return false;
  if (st.hz && dead != st.nextDead) return false;
  const bool fresh = !st.hz;
  if (fresh && !initialize(i, hz, psc, arr, dead)) return false;
  synchronize(i);
  if (partner && mode == PWM.AUTO_START && st.activeDead != st.nextDead) return false;
  const bool low = polarity.main == PWM.ACTIVE_LOW;
  const bool inverseLow = polarity.inverse == PWM.ACTIVE_LOW;
  slot = {partner ? Use::Pair : Use::Output, route.pin, route.af,
          partner ? partner->pin : noPin, partner ? partner->af : uint8_t(0),
          route.complementary, low, inverseLow, false, dutyRatio(percent), nullptr};
  auto* tim = registers(i);
  configurePin(slot.firstPin, slot.firstAf, low);
  if (partner) configurePin(slot.secondPin, slot.secondAf, inverseLow);
  selectCompareMode(tim, ch, true);
  compareRegister(tim, ch) = compareValue(arr, slot.duty);
  if (mode == PWM.AUTO_START) releaseOutput(i, ch);
  tim->CR1 |= TIM_CR1_CEN;
  return true;
}

bool writeChannel(uint32_t i, uint32_t ch, uint64_t duty) {
  auto& slot = state[i].channel[ch];
  slot.duty = duty;
  compareRegister(registers(i), ch) = compareValue(state[i].nextArr, duty);
  return true;
}

bool writeRaw(uint32_t i, uint32_t ch, uint64_t value) {
  const auto arr = state[i].nextArr;
  const uint64_t period = arr + 1u;
  return value <= arr && writeChannel(i, ch, ((value << 32) + period / 2u) / period);
}

bool callbackFor(uint32_t i, uint32_t flag, IRQn_Type vector, PwmDriver::Callback& destination,
                 PwmDriver::Callback callback, uint32_t priority) {
  auto* tim = registers(i);
  if (callback && (priority >= (1u << __NVIC_PRIO_BITS) ||
      (NVIC_GetEnableIRQ(vector) && NVIC_GetPriority(vector) != priority))) return false;
  synchronize(i);
  if (flag == TIM_DIER_UIE) state[i].updateDue = false;
  tim->SR = ~flag;
  destination = callback;
  if (callback) {
    NVIC_SetPriority(vector, priority);
    tim->DIER |= flag;
    NVIC_EnableIRQ(vector);
  } else tim->DIER &= ~flag;
  return true;
}
} // namespace

bool PwmDriver::set(PwmRoute route, uint32_t cpuHz, uint32_t counterHz, float pwmHz,
                    PwmPolarity polarity, PwmStart mode) {
  return addRoute(route, nullptr, cpuHz, counterHz, pwmHz, nullptr, 0.0f,
                  {polarity, PWM.ACTIVE_HIGH}, mode, true);
}

bool PwmDriver::set(PwmRoute route, PwmStart mode) {
  return addRoute(route, nullptr, 0, 0, 0, nullptr, 0.0f,
                  {PWM.ACTIVE_HIGH, PWM.ACTIVE_HIGH}, mode, false);
}

bool PwmDriver::set(TIM_TypeDef* timer, PwmChannel channel) {
  IrqGuard guard;
  const auto i = indexOf(timer), ch = position(channel);
  if (i == timerCount || !state[i].hz || ch >= timers[i].channels) return false;
  auto& slot = state[i].channel[ch];
  if (slot.use != Use::Free) return false;
  slot.use = Use::Compare;
  selectCompareMode(timer, ch, false);
  compareRegister(timer, ch) = 0;
  return true;
}

bool PwmDriver::setPair(PwmPair pair, uint32_t cpuHz, uint32_t counterHz, float pwmHz,
                        float deadTime_s, float initialDuty, PwmStart mode, PairPolarity polarity) {
  return validPair(pair) && addRoute(pair.main, &pair.inverse, cpuHz, counterHz, pwmHz, &deadTime_s,
                                      initialDuty, polarity, mode, true);
}

bool PwmDriver::setPair(PwmPair pair, uint32_t cpuHz, uint32_t counterHz, float pwmHz, PwmStart mode) {
  return validPair(pair) && addRoute(pair.main, &pair.inverse, cpuHz, counterHz, pwmHz, nullptr,
                                      0.0f, {PWM.ACTIVE_HIGH, PWM.ACTIVE_HIGH}, mode, true);
}

bool PwmDriver::setPair(PwmPair pair, float initialDuty, PwmStart mode, PairPolarity polarity) {
  return validPair(pair) && addRoute(pair.main, &pair.inverse, 0, 0, 0, nullptr,
                                      initialDuty, polarity, mode, false);
}

bool PwmDriver::write(DIO_Pin pin, float percent) {
  IrqGuard guard;
  const auto location = findPin(pin);
  return location.timer != timerCount && write(registers(location.timer), PwmChannel(location.channel), percent);
}

bool PwmDriver::writeTicks(DIO_Pin pin, uint64_t compare) {
  IrqGuard guard;
  const auto location = findPin(pin);
  return location.timer != timerCount && writeRaw(location.timer, location.channel, compare);
}

bool PwmDriver::write(TIM_TypeDef* timer, PwmChannel channel, float percent) {
  IrqGuard guard;
  const auto i = indexOf(timer), ch = position(channel);
  return channelGood(i, ch) && percent >= 0.0f && percent <= 100.0f &&
         writeChannel(i, ch, dutyRatio(percent));
}

bool PwmDriver::writeTicks(TIM_TypeDef* timer, PwmChannel channel, uint64_t compare) {
  IrqGuard guard;
  const auto i = indexOf(timer), ch = position(channel);
  return channelGood(i, ch) && writeRaw(i, ch, compare);
}

bool PwmDriver::start(DIO_Pin pin) {
  IrqGuard guard;
  const auto loc = findPin(pin);
  if (loc.timer == timerCount) return false;
  synchronize(loc.timer);
  const auto& st = state[loc.timer];
  if (st.channel[loc.channel].use == Use::Pair && st.activeDead != st.nextDead) return false;
  releaseOutput(loc.timer, loc.channel);
  return true;
}

bool PwmDriver::stop(DIO_Pin pin) {
  IrqGuard guard;
  const auto loc = findPin(pin);
  if (loc.timer == timerCount) return false;
  auto& slot = state[loc.timer].channel[loc.channel];
  pinMode(slot.firstPin, false);
  if (slot.use == Use::Pair) pinMode(slot.secondPin, false);
  registers(loc.timer)->CCER &= ~(5u << (loc.channel * 4u));
  slot.enabled = false;
  return true;
}

bool PwmDriver::setFrequency(TIM_TypeDef* timer, float hz) {
  IrqGuard guard;
  const auto i = indexOf(timer);
  if (i == timerCount || !state[i].hz) return false;
  auto& st = state[i];
  const auto arr = periodValue(i, st.hz, st.psc, hz);
  if (!arr) return false;
  if (arr == st.nextArr) return true;
  beginTransfer(i);
  for (uint32_t ch = 0; ch < timers[i].channels; ++ch) {
    auto& slot = st.channel[ch];
    if (slot.use == Use::Free) continue;
    compareRegister(timer, ch) = compareValue(arr, slot.duty);
  }
  timer->ARR = st.nextArr = arr;
  st.pending = true;
  timer->CR1 &= ~uint32_t(TIM_CR1_UDIS);
  return true;
}

bool PwmDriver::setDeadTime(TIM_TypeDef* timer, float deadTime_s) {
  IrqGuard guard;
  const auto i = indexOf(timer);
  if (i == timerCount || !state[i].hz || !timers[i].deadTime) return false;
  auto& st = state[i];
  uint8_t code;
  if (!deadCode(st.hz, deadTime_s, code)) return false;
  if (code == st.nextDead) return true;
  beginTransfer(i);
  timer->BDTR = (timer->BDTR & ~uint32_t(TIM_BDTR_DTG)) | code;
  st.nextDead = code;
  st.pending = true;
  timer->CR1 &= ~uint32_t(TIM_CR1_UDIS);
  return true;
}

PwmDriver::Status PwmDriver::actual(TIM_TypeDef* timer) const {
  IrqGuard guard;
  const auto i = indexOf(timer);
  if (i == timerCount || !state[i].hz) return {};
  synchronize(i);
  const auto& st = state[i];
  const auto counter = double(st.hz) / (st.psc + 1u);
  return {st.hz, float(counter), float(counter / (st.activeArr + 1u)),
          deadSeconds(st.hz, st.activeDead), st.psc, st.activeArr,
          bool(timer->CR1 & TIM_CR1_CEN), st.pending};
}

bool PwmDriver::onUpdate(TIM_TypeDef* timer, Callback callback, uint32_t irqPriority) {
  IrqGuard guard;
  const auto i = indexOf(timer);
  return i != timerCount && state[i].hz &&
         callbackFor(i, TIM_DIER_UIE, timers[i].update, state[i].update, callback, irqPriority);
}

bool PwmDriver::onCompare(TIM_TypeDef* timer, PwmChannel channel, Callback callback, uint32_t irqPriority) {
  IrqGuard guard;
  const auto i = indexOf(timer), ch = position(channel);
  return channelGood(i, ch) &&
         callbackFor(i, TIM_DIER_CC1IE << ch, timers[i].compare, state[i].channel[ch].callback, callback, irqPriority);
}

void PwmDriver::irq(TIM_TypeDef* timer, IRQn_Type vector) {
  const auto i = indexOf(timer);
  if (i == timerCount || !state[i].hz) return;
  auto& st = state[i];
  uint32_t fired;
  bool update;
  {
    IrqGuard guard;
    const uint32_t mask = (vector == timers[i].update ? TIM_SR_UIF : 0u) |
                          (vector == timers[i].compare ? ((1u << timers[i].channels) - 1u) << 1u : 0u);
    fired = timer->SR & timer->DIER & mask;
    synchronize(i);
    update = (mask & TIM_SR_UIF) && (st.updateDue || (fired & TIM_SR_UIF));
    if (update) st.updateDue = false;
    if (fired) timer->SR = ~fired;
  }
  if (update && st.update) st.update();
  for (uint32_t ch = 0; ch < timers[i].channels; ++ch)
    if ((fired & (TIM_SR_CC1IF << ch)) && st.channel[ch].callback) st.channel[ch].callback();
}

namespace {
void dispatchVector(IRQn_Type vector, PwmDriver::Callback previous) {
  PwmDriver driver;
  for (uint32_t i = 0; i < timerCount; ++i)
    if (timers[i].update == vector || timers[i].compare == vector)
      driver.irq(registers(i), vector);

  // The regular startup entry can still be overridden by Task or the project.
  if (previous) previous();
}
} // namespace

extern "C" {
#define PWM_VECTOR(handler, vector) \
  void handler() __attribute__((weak)); \
  void PWM_##handler() { dispatchVector(vector, handler); }

PWM_VECTOR(TIM1_BRK_TIM15_IRQHandler, TIM1_BRK_TIM15_IRQn)
PWM_VECTOR(TIM1_UP_TIM16_IRQHandler, TIM1_UP_TIM16_IRQn)
PWM_VECTOR(TIM1_TRG_COM_TIM17_IRQHandler, TIM1_TRG_COM_TIM17_IRQn)
PWM_VECTOR(TIM1_CC_IRQHandler, TIM1_CC_IRQn)
PWM_VECTOR(TIM2_IRQHandler, TIM2_IRQn)
PWM_VECTOR(TIM3_IRQHandler, TIM3_IRQn)
PWM_VECTOR(TIM4_IRQHandler, TIM4_IRQn)
PWM_VECTOR(TIM8_UP_IRQHandler, TIM8_UP_IRQn)
PWM_VECTOR(TIM8_CC_IRQHandler, TIM8_CC_IRQn)
#undef PWM_VECTOR
}
