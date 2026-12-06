#include "HAL_Lib/HAL.hpp"
#include "libraries/units/Units.hpp"
#include "libraries/buffers/Ring_Buffer.h"
#include "libraries/buffers/StringBuffer.h"
using namespace Units;

// Puffer zwischen Anwendung (Task1) und Hardware-Polling (Task2).
RingBuffer<char, 1024>       UART_RXdata;
StringBuffer<2048>           UART_TXdata;
RingBuffer<CAN::Message, 64> CAN_TXdata;
RingBuffer<CAN::Message, 64> CAN_RXdata;

// Task1: Tastendruck sendet eine Nachricht; Empfang schaltet die zweite LED um.
/**
 * @brief Sendet auf einer Tastenflanke und zeigt empfangene CAN-Frames an der LED an.
 * @param Reset true beim einmaligen Aufruf vor dem Timerstart.
 */
void Task1(float /*dt*/, bool Reset) {
  static bool wasPressed = false;
  if (Reset) { wasPressed = !uC.DI.read(PC15); return; }

  bool pressed = !uC.DI.read(PC15);
  if (pressed && !wasPressed) {
    CAN::Message message{};
    message.id = 0x123;
    message.length = 2;
    message.data[0] = 0x12;
    message.data[1] = 0x34;
    if (CAN_TXdata.push(message)) uC.DO.toggle(PB1);
  }
  wasPressed = pressed; // Flankenerkennung, keine Entprellung.

  CAN::Message message;
  for (uint32_t n = 0; n < 4 && CAN_RXdata.pop(&message); ++n)
    if (message.event != CAN::TxConfirmed) uC.DO.toggle(PB2);
}

// -----------------------------------------------------------------------------
// Task2: Kommunikation (25 kHz) - UART und CAN per Polling
// -----------------------------------------------------------------------------
/**
 * @brief Bedient UART und CAN zyklisch über getrennte RX- und TX-Puffer.
 * @param Reset true vor dem Timerstart. Transfer läuft erst im zyklischen Aufruf.
 */
void Task2(float /*dt*/, bool Reset) {
  if (Reset) return;
  // Ein gemeinsamer Kommunikationstask: kein Warten, keine Textformatierung.
  uC.UART.read (USART3, UART_RXdata);
  uC.UART.write(USART3, UART_TXdata);
  uC.CAN.read  (CAN_RXdata);         // Maximal 3 Frames je Richtung/Aufruf.
  uC.CAN.write (CAN_TXdata);
}

// -----------------------------------------------------------------------------
// Initialisierung und Einstellungen
// -----------------------------------------------------------------------------
/**
 * @brief Richtet Takt, UART und CAN ein und startet Tastenverarbeitung und Kommunikation.
 */
extern "C" int main() {
  uC.DO.write(PF1, true); // Externen 8-MHz-Oszillator des Boards einschalten.
  uint32_t clockHz = uC.Clock.set(ExternalOscillator, 160 * MHz, 8 * MHz);
  // 1. Board und UART
  // Board V4: PC13=0 aktiviert MAX3051 UND den RX-Puffer (BOOT0-Multiplex).
  uC.DO.write(PC13, false);
  uC.UART.set(USART3, clockHz, 1 * MBaud, PB11, PB10); // V4 Auto-Swap.

  // 2. CAN
  uC.CAN.set(
      clockHz, 1 * MBaud, PB9, PB8,
      800,                                      // 80 % Abtastpunkt (Promille).
      CAN::Both,                                // StdID, ExtID oder Both.
      CAN::Normal,                              // Normal, InternalLoopback, ExternalLoopback.
      CAN::ReceiveOwn); // Sofortiges Echo, ACK spaeter mit gleicher Sendungsnummer.

  // 3. Tasks starten; Hauptschleife bleibt leer.
  uC.Task.set(TIM17, clockHz, 1 * MHz,  1 * kHz, Task1, 2, startImmediate);
  uC.Task.set(TIM6,  clockHz, 1 * MHz, 25 * kHz, Task2, 1, startImmediate);
  while (true) __NOP();
}
