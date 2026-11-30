#include "Clock.hpp"
#include "DO.hpp"

extern "C" {
uint32_t SystemCoreClock = 16000000;
}

namespace {
constexpr uint32_t hsiHz = 16000000;
constexpr uint32_t waitLimit = 2000000;

struct PLLSettings {
  uint32_t divider = 0;
  uint32_t multiplier = 0;
  uint32_t outputDivider = 0;
};

bool waitFor(volatile uint32_t& reg, uint32_t mask, uint32_t expected) {
  for (uint32_t attempt = 0; attempt < waitLimit; ++attempt)
    if ((reg & mask) == expected)
      return true;
  return false;
}

PLLSettings findPLL(uint32_t inputHz, uint32_t outputHz) {
  for (uint32_t m = 1; m <= 16; ++m) {
    if (uint64_t(inputHz) < 2660000ULL * m || uint64_t(inputHz) > 16000000ULL * m)
      continue;

    for (uint32_t r = 2; r <= 8; r += 2) {
      uint64_t vcoHz = uint64_t(outputHz) * r;
      if (vcoHz < 96000000 || vcoHz > 344000000)
        continue;

      uint64_t numerator = vcoHz * m;
      if (numerator % inputHz)
        continue;
      uint32_t n = numerator / inputHz;
      if (n >= 8 && n <= 127)
        return {m, n, r};
    }
  }
  return {};
}

bool selectHSI() {
  RCC->CR |= RCC_CR_HSION;
  if (!waitFor(RCC->CR, RCC_CR_HSIRDY, RCC_CR_HSIRDY))
    return false;

  // RM0440: AHB /2 is also needed when leaving a PLL clock above 80 MHz.
  if ((RCC->CFGR & RCC_CFGR_SWS) == RCC_CFGR_SWS_PLL)
    RCC->CFGR = (RCC->CFGR & ~RCC_CFGR_HPRE) | RCC_CFGR_HPRE_DIV2;

  RCC->CFGR = (RCC->CFGR & ~RCC_CFGR_SW) | RCC_CFGR_SW_HSI;
  if (!waitFor(RCC->CFGR, RCC_CFGR_SWS, RCC_CFGR_SWS_HSI))
    return false;

  RCC->CFGR &= ~(RCC_CFGR_HPRE | RCC_CFGR_PPRE1 | RCC_CFGR_PPRE2);
  SystemCoreClock = hsiHz;
  return true;
}

bool preparePowerAndFlash() {
  RCC->APB1ENR1 |= RCC_APB1ENR1_PWREN;
  (void)RCC->APB1ENR1;
  PWR->CR1 = (PWR->CR1 & ~PWR_CR1_VOS) | PWR_CR1_VOS_0;
  if (!waitFor(PWR->SR2, PWR_SR2_VOSF, 0))
    return false;

  // Range 1 boost and 4 wait states cover the complete supported range to 170 MHz.
  PWR->CR5 &= ~PWR_CR5_R1MODE;
  FLASH->ACR = (FLASH->ACR & ~FLASH_ACR_LATENCY) | FLASH_ACR_LATENCY_4WS;
  return waitFor(FLASH->ACR, FLASH_ACR_LATENCY, FLASH_ACR_LATENCY_4WS);
}

bool enableSource(ClockSource source) {
  if (source == InternalOscillator)
    return true;

  RCC->CR &= ~RCC_CR_HSEON;
  if (!waitFor(RCC->CR, RCC_CR_HSERDY, 0))
    return false;

  if (source == ExternalOscillator)
    RCC->CR |= RCC_CR_HSEBYP;
  else
    RCC->CR &= ~RCC_CR_HSEBYP;

  RCC->CR |= RCC_CR_HSEON;
  return waitFor(RCC->CR, RCC_CR_HSERDY, RCC_CR_HSERDY);
}

bool selectPLL() {
  // The intermediate AHB /2 step avoids clock overshoot on the G4.
  RCC->CFGR = (RCC->CFGR & ~(RCC_CFGR_HPRE | RCC_CFGR_SW)) | RCC_CFGR_HPRE_DIV2 | RCC_CFGR_SW_PLL;
  if (!waitFor(RCC->CFGR, RCC_CFGR_SWS, RCC_CFGR_SWS_PLL))
    return false;

  // Allow at least 1 us at the intermediate frequency (maximum 85 MHz).
  for (volatile uint32_t cycle = 0; cycle < 256; ++cycle)
    __NOP();
  RCC->CFGR &= ~RCC_CFGR_HPRE;
  return true;
}
} // namespace

uint32_t Clock::set(ClockSource source, uint32_t cpuHz, uint32_t sourceHz) {
  if (source != InternalOscillator && source != ExternalOscillator && source != ExternalCrystal)
    halt(Error::InvalidSource);
  if (source == InternalOscillator)
    sourceHz = hsiHz;
  if (!sourceHz || sourceHz > 50000000 || cpuHz < 8000000 || cpuHz > 170000000)
    halt(Error::InvalidFrequency);
  if (source == ExternalCrystal && (sourceHz < 4000000 || sourceHz > 48000000))
    halt(Error::InvalidFrequency);

  PLLSettings pll = findPLL(sourceHz, cpuHz);
  if (!pll.divider)
    halt(Error::PLLConfiguration);
  if (!selectHSI())
    halt(Error::HSI);

  RCC->CR &= ~RCC_CR_PLLON;
  if (!waitFor(RCC->CR, RCC_CR_PLLRDY, 0))
    halt(Error::PLLStop);
  if (!preparePowerAndFlash())
    halt(Error::PowerOrFlash);
  if (!enableSource(source))
    halt(Error::ExternalSource);

  uint32_t pllSource = source == InternalOscillator ? RCC_PLLCFGR_PLLSRC_HSI : RCC_PLLCFGR_PLLSRC_HSE;
  RCC->PLLCFGR = pllSource | ((pll.divider - 1) << RCC_PLLCFGR_PLLM_Pos) |
                 (pll.multiplier << RCC_PLLCFGR_PLLN_Pos) |
                 ((pll.outputDivider / 2 - 1) << RCC_PLLCFGR_PLLR_Pos) | RCC_PLLCFGR_PLLREN;
  RCC->CR |= RCC_CR_PLLON;
  if (!waitFor(RCC->CR, RCC_CR_PLLRDY, RCC_CR_PLLRDY))
    halt(Error::PLLReady);

  if (!selectPLL()) {
    selectHSI();
    halt(Error::ClockSwitch);
  }
  SystemCoreClock = cpuHz;
  return SystemCoreClock;
}

uint32_t Clock::set(ClockSource source, uint32_t cpuHz, uint32_t sourceHz, DIO_Pin enablePin) {
  if (source != ExternalOscillator)
    halt(Error::InvalidSource);

  DO{}.write(enablePin, true);
  return set(source, cpuHz, sourceHz);
}

uint32_t Clock::read() const {
  return SystemCoreClock;
}

[[noreturn]] __attribute__((noinline)) void Clock::halt(Error reason) {
  error = reason;
  // Keep a named stop location and the error code available to the debugger.
  for (;;) {
    __NOP();
  }
}
