#include "HAL_Lib/HAL.hpp"
#include "libraries/units/Units.hpp"
#include "libraries/math/FloatIntegrator.hpp"

using namespace Units;

FloatIntegrator t;

/**
 * @brief Erzeugt einen kurzen LED-Impuls pro Sekunde.
 * @param Reset true beim einmaligen Aufruf vor dem Timerstart.
 */
void Task1(float dt, bool Reset) 
{
  // compute time within blink-period
  t += dt;
  if      (Reset    ) t = dt / 2;
  else if (t > 1*sec ) t = dt / 2;

  // set output PB1
  if (t < 100*ms) uC.DO.write(PB1, true );
  else            uC.DO.write(PB1, false);
}

/**
 * @brief Konfiguriert den Takt und startet die LED-Aufgabe über TIM17.
 */
extern "C" int main() 
{  
  uC.DO.write(PF1, true); // Enable the board's 8 MHz oscillator.
  uC.Clock.set(ExternalOscillator, 160 * MHz,  8 * MHz                                   ); // HSE bypass + PLL: CPU/APB/timers at 160 MHz.
  uC.Task.set (TIM17             , 160 * MHz, 10 * kHz, 1 * kHz, Task1, 2, startImmediate); // TIM17: PSC=15999, ARR=9, dt=1 ms.

  for (;;)
    __NOP();
}
