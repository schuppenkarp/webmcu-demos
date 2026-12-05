/*
 * MIT License
 *
 * Copyright (c) 2026 WebMCU Studio contributors
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy
 * of this software and associated documentation files (the "Software"), to deal
 * in the Software without restriction, including without limitation the rights
 * to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
 * copies of the Software, and to permit persons to whom the Software is
 * furnished to do so, subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be included in all
 * copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 * OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
 * SOFTWARE.
 */
// WebMCU UART 3.0.1 | STM32G431 | C++11 or later
#pragma once
#include <stddef.h>
#include <stdint.h>

// Do not share a peripheral between drivers or concurrent interrupt handlers.
class UART {
public:
  enum class Instance : uint8_t { Port1, Port2, Port3, Port4, LowPower1 };
  enum Result : uint8_t { Ok, WouldBlock, Timeout, Error, Invalid };
  // Instance mapping is supplied by the controller adapter.
  constexpr explicit UART(Instance instance = Instance::Port1) : instance(instance) {}
  /**
   * @brief Startet die konfigurierte UART-Instanz mit 8N1.
   * @param peripheralClockHz Tatsächlicher Peripherietakt in Hz.
   * @param baud Gewünschte Baudrate in Bit/s.
   * @return true bei erfolgreicher Initialisierung. false bei ungültiger Instanz, Frequenz oder Teilereinstellung.
   * @note GPIO und Alternate Functions vorab passend zur Instanz konfigurieren.
   */
  bool begin(uint32_t peripheralClockHz, uint32_t baud);
  /**
   * @brief Versucht ein Byte ohne Warten einzureihen.
   * @return Ok bei Annahme. WouldBlock, wenn kein Platz frei ist.
   */
  Result tryWrite(uint8_t byte);
  /**
   * @brief Liest ein verfügbares Byte ohne Warten.
   * @return Ok bei einem Byte, WouldBlock bei leerem Empfangspuffer und Error bei einem UART-Fehler.
   */
  Result tryRead(uint8_t &byte);
  /**
   * @brief Sendet mehrere Bytes durch begrenztes Polling.
   * @param data Zeiger auf die zu sendenden Bytes.
   * @param size Anzahl Bytes.
   * @param budget Gemeinsames Budget für Abfragen ohne Fortschritt, keine Millisekunden.
   * @return Ok bei vollständiger Übergabe. Bei Timeout kann bereits ein Präfix übertragen sein.
   */
  Result write(const void *data, size_t size, uint32_t budget);
  Result print(const char *text, uint32_t budget);
  /**
   * @brief Wartet bis zum Ende des letzten Stoppbits innerhalb des Pollbudgets.
   * @return Ok bei vollständig beendeter Übertragung, sonst Timeout oder Invalid.
   */
  Result flush(uint32_t budget);

private:
  const Instance instance;
};
