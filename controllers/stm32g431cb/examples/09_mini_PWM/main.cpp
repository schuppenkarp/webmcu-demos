#include "HAL_Lib/HAL.hpp"
#include "libraries/units/Units.hpp"

using namespace Units;

volatile uint32_t ledCompareCount = 0;

/** @brief Zählt die Compare-Treffer der LED für die Live-Watch. */
void onLedCompare() { ++ledCompareCount; }

extern "C" void TIM3_IRQHandler() { uC.PWM.irq(TIM3, TIM3_IRQn); }

extern "C" int main() {
  uC.DO.write(PF1, true);  // Externen 8-MHz-Oszillator des Boards einschalten.
  const uint32_t cpuHz = uC.Clock.set(ExternalOscillator, 160 * MHz, 8 * MHz);

  uC.PWM.set      (PWM.PB1.TIM3_CH4, cpuHz,  1 * MHz,  1 * kHz);
  uC.PWM.write    (PB1, 25.0f);                    // Grüne LED.
  uC.PWM.onCompare(TIM3, PWM.CH4, onLedCompare, 2);

  constexpr uint32_t deadTimeNs = 500;
  uC.PWM.setPair(PWM.PAIR.TIM1_CH1.PA8_PA7, cpuHz, 20 * MHz, 20 * kHz, deadTimeNs, 40.0f);

  while (true) __WFI();
}
