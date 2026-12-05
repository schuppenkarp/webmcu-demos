#pragma once
#include "DIO.hpp"

class DI {
public:
  /**
   * @brief Liest den digitalen Pegel eines Pins.
   * @param pin Port und Pinnummer, zum Beispiel PC15 für den Taster.
   * @return true bei High-Pegel. Bei einem aktiv-low Taster entspricht false dem Drücken.
   * @note Aktiviert den Porttakt und schaltet einen analogen Pin auf digitalen Eingang um.
   */
  bool read(DIO_Pin pin);

  /**
   * @brief Liest direkt aus IDR. Porttakt und Pinmodus müssen bereits gesetzt sein.
   */
  inline bool read_IDR(DIO_Pin pin) {
    return (pin.port.regs()->IDR & (1u << pin.pinNumber)) != 0;
  }
};
