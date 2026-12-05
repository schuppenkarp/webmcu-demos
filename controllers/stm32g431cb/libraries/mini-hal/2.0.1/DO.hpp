#pragma once
#include "DIO.hpp"

class DO {
public:
  /**
   * @brief Schaltet den Pin als Ausgang und setzt den Ausgangswert.
   * @param pin Port und Pinnummer, zum Beispiel PB1 für die LED.
   * @param value true setzt den Ausgang, false löscht ihn. Der vorhandene Ausgangstyp bleibt erhalten.
   */
  void write(DIO_Pin pin, bool value);
  /**
   * @brief Konfiguriert Open Drain. false zieht die Leitung auf Low, true gibt sie frei.
   * @note Für einen definierten High-Pegel ist ein Pull-up nötig.
   */
  void write_OpenDrain(DIO_Pin pin, bool value);

  /**
   * @brief Kehrt den Ausgangswert um.
   * @return Neuer Ausgangswert. Zugriffe auf denselben Pin zwischen Tasks koordinieren.
   */
  bool toggle(DIO_Pin pin);

  /**
   * @brief Setzt oder löscht den Pin atomar über BSRR. Port und Ausgang vorher konfigurieren.
   */
  inline void write_BSRR(DIO_Pin pin, bool value) {
    pin.port.regs()->BSRR = 1u << (pin.pinNumber + (value ? 0 : 16));
  }
};
