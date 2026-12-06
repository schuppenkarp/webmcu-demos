#include "HAL_Lib/HAL.hpp"
#include "libraries/units/Units.hpp"
#include "libraries/buffers/Ring_Buffer.h"
#include "libraries/buffers/StringBuffer.h"
#include "libraries/math/FloatIntegrator.hpp"

using namespace Units;

RingBuffer<char, 1024> UART_RXdata;
StringBuffer<256>      UART_TXdata;
uint32_t               seconds;

/**
 * @brief Stellt den Sekundenzähler als Text für den UART-Sendetask bereit.
 * @param Reset true beim einmaligen Aufruf vor dem Timerstart.
 */
void Task1(float dt, bool Reset) 
{
  (void)dt; // dt is not used in this task

  // Calculate the seconds count.
  seconds = seconds + 1;

  // Output image: TX buffer content.
  if (UART_TXdata.GetFree() >= 14) {
    UART_TXdata.printU32(seconds, 0, false);
    UART_TXdata.print(" s\r\n");
  }

  // Output image: PB1 (green LED toggles on each  UART send event).
  uC.DO.toggle(PB1);

  // Output image: PB2, controlled by received ASCII commands.
  char received;
  if (Reset) UART_RXdata.clear();
  else if (UART_RXdata.pop(&received)) {
    if      (received == '0') uC.DO.write(PB2, false);
    else if (received == '1') uC.DO.write(PB2, true);
  }
}

/**
 * @brief Bedient UART-RX und UART-TX über die beiden Softwarepuffer.
 * @param Reset true vor dem Timerstart. Transfer läuft erst im zyklischen Aufruf.
 */
void Task2(float dt, bool Reset) {
  (void)dt; // Communication needs no application time calculation.
  (void)Reset;

  // Communication only: move bytes between UART FIFOs and ring buffers.
  // Each call transfers at most eight bytes per direction.
  uC.UART.read(USART3, UART_RXdata);
  uC.UART.write(USART3, UART_TXdata);
}

/**
 * @brief Richtet den Takt, USART3 und die beiden zyklischen Aufgaben für den UART-Puffer ein.
 */
extern "C" int main() {
  uC.DO.write(PF1, true); // Enable the board's 8 MHz oscillator.
  uC.Clock.set(ExternalOscillator, 160 * MHz,  8 * MHz                                      ); // HSE bypass + PLL: CPU/APB/timers at 160 MHz.
  uC.UART.set (USART3            , 160 * MHz, 1 * MBaud, PB10, PB11                         ); // USART3: 1 Mbit/s, 8N1, FIFO enabled.
  uC.Task.set (TIM17             , 160 * MHz, 10 * kHz,  1 * Hz , Task1, 2, startImmediate  ); // TIM17: 10 kHz counter, 1 Hz task -> PSC=15999, ARR=9999, dt=1 s.
  uC.Task.set (TIM6              , 160 * MHz,  1 * MHz, 25 * kHz, Task2, 1, startImmediate  ); // TIM6: 1 MHz counter, 25 kHz task -> PSC=159, ARR=39, dt=40 us.

  while(true) __NOP();
}
