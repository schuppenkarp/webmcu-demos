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
// LG webMCU GPIO 3.0.1 | portable interface | C++11 or later
#pragma once
#include <stddef.h>
#include <stdint.h>

// Do not share a peripheral between drivers or concurrent interrupt handlers.
class GPIO {
public:
  enum class Port : uint8_t { A, B, C, D, E, F, G };
  enum Mode : uint8_t { Input, PushPull, OpenDrain, Analog };
  enum Pull : uint8_t { NoPull, PullUp, PullDown };
  enum Speed : uint8_t { LowSpeed, MediumSpeed, HighSpeed, VeryHighSpeed };
  // Only stores port and pin. Call enableClock() before accessing registers.
  // Pin is 0..15, not a bit mask. No heap or hardware access in constructor.
  constexpr GPIO(Port target, uint32_t pin) : target(target), pin(pin) {}
  bool enableClock() const { return enableClock(target); }
  /**
   * @brief Aktiviert den Bustakt des ausgewählten GPIO-Ports.
   * @param target GPIO-Port. Der Controlleradapter entscheidet, welche Ports vorhanden sind.
   * @return true, wenn der Port unterstützt wird.
   */
  static bool enableClock(Port target);
  /**
   * @brief Wählt den GPIO-Modus.
   * @param value Input, PushPull, OpenDrain oder Analog.
   * @return true bei gültigem Port und Pin.
   */
  bool mode(Mode value);
  /**
   * @brief Wählt den internen Pull-Widerstand.
   * @param value NoPull, PullUp oder PullDown.
   */
  bool pull(Pull value);
  bool speed(Speed value);
  /**
   * @brief Schaltet den Pin auf Alternate Function mit Push-Pull.
   * @param function Nummer von 0 bis 15. Pin und Funktion müssen zur Peripherie passen.
   */
  bool alternate(uint32_t function);
  /**
   * @brief Setzt oder löscht das Ausgangslatch. Kann vor der Ausgabe-Konfiguration aufgerufen werden.
   */
  bool write(bool high);
  /**
   * @brief Liest den tatsächlichen digitalen Eingangspegel am Pin.
   */
  bool read() const;
  /**
   * @brief Kehrt den Wert des Ausgangslatch um. Gleichzeitige Zugriffe auf denselben Pin koordinieren.
   */
  bool toggle();

private:
  const Port target;
  const uint32_t pin;
};
