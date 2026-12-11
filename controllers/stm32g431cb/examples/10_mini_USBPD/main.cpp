#include "HAL_Lib/HAL.hpp"
#include "libraries/buffers/StringBuffer.h"
#include "libraries/units/Units.hpp"

using namespace Units;

RingBuffer<char, 32> UART_RXdata;
StringBuffer<512>    UART_TXdata;

constexpr uint32_t boardLimitMv = 28000;

void Task1(float, bool Reset) {
  static bool abgefragt;
  static uint32_t letzteListe;
  static USBPD::Contract zuletztGemeldet;
  if (Reset || UART_TXdata.GetDataCount()) return;

  char taste = 0;
  UART_RXdata.pop(&taste);
  const auto aktiv = uC.USBPD.getMode();
  if (!aktiv.position) abgefragt = false;
  else if ((!abgefragt || taste == '?') && uC.USBPD.getModes()) abgefragt = true;

  const auto revision = uC.USBPD.getModeRevision();
  const bool liste = revision != letzteListe || taste == '?';
  if (aktiv.position != zuletztGemeldet.position || aktiv.mv != zuletztGemeldet.mv) {
    if (aktiv.position && !liste) UART_TXdata.format("Aktiv: Profil {0}, {1} mV\r\n", aktiv.position, aktiv.mv);
    zuletztGemeldet = aktiv;
  }
  if (!liste && !taste) return;
  letzteListe = revision;

  for (uint32_t nr = 1; nr <= uC.USBPD.getModeCount(); ++nr) {
    const auto p = uC.USBPD.getMode(nr);
    const bool avs = p.kind == USBPD::Kind::AVS;
    const bool variabel = avs || p.kind == USBPD::Kind::PPS;
    if (!variabel && p.kind != USBPD::Kind::Fixed) continue;

    const char wahl = "0123456789ABCD"[nr];
    const bool erlaubt = p.minMv <= boardLimitMv && p.maxMa >= 500;
    if (liste) {
      const char* info = erlaubt ? "" : " (gesperrt)";
      if (variabel) UART_TXdata.format("{0} = {1} {2}..{3} mV{4}\r\n", wahl, avs ? "AVS" : "PPS", p.minMv, p.maxMv, info);
      else UART_TXdata.format("{0} = Fixed {1} mV{2}\r\n", wahl, p.minMv, info);
    }
    if (erlaubt && taste == wahl) uC.USBPD.setMode(nr, p.minMv, 500);
    if (variabel && nr == aktiv.position && (taste == '+' || taste == '-')) {
      const uint32_t schritt = avs ? 100 : 20;
      const uint32_t mv = taste == '+' ? aktiv.mv + schritt : aktiv.mv - schritt;
      if (mv >= p.minMv && mv <= p.maxMv && mv <= boardLimitMv) uC.USBPD.setMode(nr, mv, 500);
    }
  }
  if (liste) UART_TXdata.format("? Liste, +/- Spannung. Aktiv: Profil {0}, {1} mV\r\n", aktiv.position, aktiv.mv);
}

void Task2(float dt, bool Reset) {
  if (Reset) return;
  uC.USBPD.cyclic(dt);
  uC.UART.read (USART3, UART_RXdata);
  uC.UART.write(USART3, UART_TXdata);
}

extern "C" int main() {
  uC.DO.write (PF1, true);
  uC.Clock.set(ExternalOscillator, 160 * MHz, 8 * MHz                                      );
  uC.UART.set (USART3            , 160 * MHz, 1 * MBaud, PB10, PB11                        );
  uC.USBPD.set(boardLimitMv);
  uC.Task.set (TIM17             , 160 * MHz, 1 * MHz,  1 * kHz, Task1, 2, startImmediate  );
  uC.Task.set (TIM6              , 160 * MHz, 1 * MHz, 40 * kHz, Task2, 1, startImmediate  );

  while (true) __NOP();
}
