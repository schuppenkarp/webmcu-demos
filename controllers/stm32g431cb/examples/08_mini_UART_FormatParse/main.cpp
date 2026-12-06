#include "HAL_Lib/HAL.hpp"
#include "libraries/buffers/StringBuffer.h"
#include "libraries/units/Units.hpp"

using namespace Units;

StringBuffer<128> UART_RXdata;
StringBuffer<64>  UART_TXdata;

/** @brief Liest Kanal und Messwert und sendet den Wert mit zwei Nachkommastellen zurück. */
void Task1(float, bool Reset) {
  if (Reset || UART_TXdata.GetDataCount()) return;

  uint32_t kanal;
  float    wert;
  const auto status = UART_RXdata.scan("%u %f", kanal, wert);

  if (status == TextParser::Result::Ok) UART_TXdata.format("CH{0}: {1:F2}\r\n", kanal, wert);
  else if (status == TextParser::Result::Invalid) {
    UART_RXdata.discardLine();
    UART_TXdata.print("ERR\r\n");
  }
}

/** @brief Überträgt Bytes zwischen USART3 und den beiden Ringpuffern. */
void Task2(float, bool Reset) {
  if (Reset) return;
  uC.UART.read (USART3, UART_RXdata);
  uC.UART.write(USART3, UART_TXdata);
}

extern "C" int main() {
  uC.DO.write(PF1, true); // Externen 8-MHz-Oszillator des Boards einschalten.
  uC.Clock.set(ExternalOscillator, 160 * MHz, 8 * MHz                                      ); // HSE-Bypass + PLL
  uC.UART.set (USART3            , 160 * MHz, 1 * MBaud, PB10, PB11                        ); // TX, RX, 8N1
  uC.Task.set (TIM17             , 160 * MHz, 1 * MHz  ,  1 * kHz, Task1, 2, startImmediate); // Zeile parsen und antworten
  uC.Task.set (TIM6              , 160 * MHz, 1 * MHz  , 25 * kHz, Task2, 1, startImmediate); // UART-FIFOs bedienen

  while (true) __NOP();
}
