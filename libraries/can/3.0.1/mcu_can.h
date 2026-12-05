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
// WebMCU CAN 3.0.1 | STM32G431 | C++11 or later
#pragma once
#include <stddef.h>
#include <stdint.h>

// Do not share a peripheral between drivers or concurrent interrupt handlers.
class CAN {
public:
  enum class Instance : uint8_t { Port1 };
  enum Mode : uint8_t { Normal, InternalLoopback };
  enum Result : uint8_t { Ok, WouldBlock, BusOff, Invalid, Unsupported };
  struct Message {
    uint32_t id = 0;
    uint8_t length = 0;    // 0..8
    bool extended = false; // false: 11-bit ID, true: 29-bit ID
    bool remote = false;
    uint8_t data[8] = {};
  };
  constexpr explicit CAN(Instance instance = Instance::Port1) : instance(instance) {}
  /**
   * @brief Initialisiert Classic CAN und die Hardware-FIFOs.
   * @param pclk1Hz Tatsächlicher APB1-Takt in Hz.
   * @param bitrate Gewünschte Bitrate in Bit/s.
   * @param mode Normal für den CAN-Bus oder InternalLoopback für den lokalen Test.
   * @return true bei erfolgreicher Initialisierung.
   * @note GPIOs und Transceiver für den normalen Bus vorab konfigurieren. Alle IDs sind zugelassen.
   */
  bool begin(uint32_t pclk1Hz, uint32_t bitrate, Mode mode = Normal);
  /**
   * @brief Versucht einen Classic-CAN-Frame in den TX-FIFO einzureihen.
   * @param message 11- oder 29-Bit-ID und bis zu acht Datenbytes.
   * @return Ok bedeutet eingereiht. Der ACK des Gegenübers wird hier nicht abgewartet.
   */
  Result send(const Message &message);
  /**
   * @brief Entnimmt einen verfügbaren Frame ohne Warten.
   * @param message Ziel für ID, DLC, Frame-Typ und Nutzdaten.
   * @return Ok bei Empfang oder WouldBlock bei leerem FIFO.
   */
  Result receive(Message &message);
  bool isBusOff() const;
  /**
   * @brief Liest und löscht das Verlustflag von RX-FIFO0.
   * @return true, wenn mindestens ein Frame verloren ging.
   */
  bool takeOverflow();

private:
  const Instance instance;
};
