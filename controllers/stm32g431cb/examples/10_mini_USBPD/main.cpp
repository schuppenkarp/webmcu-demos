#include "HAL_Lib/HAL.hpp"
#include "libraries/buffers/StringBuffer.h"
#include "libraries/units/Units.hpp"

using namespace Units;

RingBuffer<char, 32> UART_RXdata;
StringBuffer<512>    UART_TXdata;

void Task1(float, bool Reset) {
  static uint32_t letzteAnzahl;
  const uint32_t anzahl = uC.USBPD.getModeCount();
  char taste = 0;
  if (Reset || UART_TXdata.GetDataCount()) return;
  if (!UART_RXdata.pop(&taste) && anzahl == letzteAnzahl) return;
  const bool liste = anzahl != letzteAnzahl || taste == '?';
  letzteAnzahl = anzahl;

  for (uint32_t nr = 1; nr <= anzahl; ++nr) {
    const auto p = uC.USBPD.getMode(nr);
    const bool pps = p.kind == USBPD::Kind::PPS;
    if ((!pps && p.kind != USBPD::Kind::Fixed) || p.minMv > 28000 || p.maxMa < 500) continue;

    const char wahl = "0123456789ABCD"[nr];
    if (liste) UART_TXdata.format("{0} = {1} {2} mV\r\n", wahl, pps ? "PPS" : "Fixed", p.minMv);
    if (taste == wahl) uC.USBPD.setMode(p.minMv, 500, pps ? USBPD::PPS : USBPD::Fixed);
  }
  if (taste == 'E') uC.USBPD.setMode(28000, 500);
  if (liste) {
    UART_TXdata.print("E = 28 V EPR anfragen, ? = Liste\r\n");
    UART_TXdata.format("Aktiv: {0} mV\r\n", uC.USBPD.getMode().mv);
  }
}

void Task2(float dt, bool Reset) {
  if (Reset) return;
  uC.USBPD.cyclic(dt);
  if (uC.USBPD.needsService()) return;
  uC.UART.read (USART3, UART_RXdata);
  uC.UART.write(USART3, UART_TXdata);
}

extern "C" int main() {
  uC.DO.write (PF1, true);
  uC.Clock.set(ExternalOscillator, 160 * MHz, 8 * MHz                                      );
  uC.UART.set (USART3            , 160 * MHz, 1 * MBaud, PB10, PB11                        );
  uC.USBPD.set(28000);
  uC.Task.set (TIM17             , 160 * MHz, 1 * MHz,  1 * kHz, Task1, 2, startImmediate  );
  uC.Task.set (TIM6              , 160 * MHz, 1 * MHz, 40 * kHz, Task2, 1, startImmediate  );

  while (true) __NOP();
}
