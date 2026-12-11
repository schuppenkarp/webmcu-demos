#include "HAL_Lib/HAL.hpp"
#include "libraries/buffers/StringBuffer.h"
#include "libraries/units/Units.hpp"

using namespace Units;

StringBuffer<128>  UART_RXdata;
StringBuffer<1024> UART_TXdata;

void printModes() {
  const uint32_t count = uC.USBPD.getModeCount();
  if (!count) {
    UART_TXdata.print("Keine PD-Angebote.\r\n");
    return;
  }
  UART_TXdata.print("Angebote (mV / mA):\r\n");
  for (uint32_t n = 1; n <= count; ++n) {
    const auto p = uC.USBPD.getMode(n);
    if (!p.raw) continue;
    if (p.kind == USBPD::Kind::Fixed) UART_TXdata.format("  Fixed {0} / {1}\r\n", p.minMv, p.maxMa);
    else if (p.kind == USBPD::Kind::PPS) UART_TXdata.format("  PPS {0}..{1} / {2}\r\n", p.minMv, p.maxMv, p.maxMa);
    else UART_TXdata.format("  Profil {0}: nicht waehlbar\r\n", n);
  }
  if (count <= 7 && (uC.USBPD.getMode(1).raw & (1u << 23)))
    UART_TXdata.print("  EPR: 28000 eingeben, um 28 V anzufragen.\r\n");
  UART_TXdata.print("Wahl bei 500 mA: mV fuer Fixed, P mV fuer PPS, ? fuer Liste.\r\n");
}

void Task1(float, bool Reset) {
  static uint32_t      shownCount;
  static USBPD::Status lastStatus;
  if (Reset || UART_TXdata.GetDataCount()) return;

  const auto count = uC.USBPD.getModeCount();
  if (count != shownCount) {
    shownCount = count;
    printModes();
  }
  const auto status = uC.USBPD.status;
  if (status != lastStatus) {
    lastStatus = status;
    if (status == USBPD::Status::Ready) {
      const auto mode = uC.USBPD.getMode();
      UART_TXdata.format("Aktiv: Profil {0}, {1} mV / {2} mA\r\n", mode.position, mode.mv, mode.ma);
    } else if (status == USBPD::Status::Rejected || status == USBPD::Status::Timeout)
      UART_TXdata.print("Anforderung fehlgeschlagen.\r\n");
  }

  char line[32];
  const auto result = UART_RXdata.readLine(line);
  if (result == TextParser::Result::Incomplete) return;
  if (result == TextParser::Result::NoSpace) {
    UART_RXdata.discardLine();
    UART_TXdata.print("Eingabe zu lang.\r\n");
    return;
  }
  if (line[0] == '?' && !line[1]) { printModes(); return; }

  uint32_t mv;
  const bool pps = line[0] == 'P' || line[0] == 'p';
  if (TextParser::scan(line + (pps ? 1 : 0), " %u", mv) != TextParser::Result::Ok)
    UART_TXdata.print("Beispiel: 5000 oder P 8400.\r\n");
  else if (!uC.USBPD.setMode(mv, 500, pps ? USBPD::PPS : USBPD::Fixed))
    UART_TXdata.print("Auftrag abgelehnt. Boardgrenze 28000 mV.\r\n");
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
