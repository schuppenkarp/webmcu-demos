#pragma once
#include "DIO.hpp"

class DO {
public:
  /**
   * @brief Schaltet den Pin als Ausgang und setzt den Ausgangswert.
   * @param pin Port und Pinnummer, zum Beispiel PB1 für die LED.
   * @param value true setzt das Ausgangslatch, false löscht es. Der vorhandene Ausgangstyp bleibt erhalten.
   */
  void write(DIO_Pin pin, bool value);
  /**
   * @brief Konfiguriert einen GPIO-Ausgang mit Open Drain.
   * @param pin Port und Pinnummer des gewünschten Ausgangs.
   * @param value false zieht die Leitung auf Low, true gibt sie frei.
   * @note Für einen definierten High-Pegel ist ein Pull-up nötig.
   */
  void write_OpenDrain(DIO_Pin pin, bool value);

  /**
   * @brief Kehrt den gespeicherten Ausgangswert um und konfiguriert den Pin als Ausgang.
   * @param pin Port und Pinnummer des gewünschten Ausgangs.
   * @return Neuer Wert des Ausgangslatchs.
   * @note Zugriffe auf denselben Pin zwischen Tasks koordinieren.
   */
  bool toggle(DIO_Pin pin);

  /**
   * @brief Setzt oder löscht das Ausgangslatch atomar über BSRR.
   * @param pin Bereits eingerichteter GPIO-Ausgang mit aktiviertem Porttakt.
   * @param value true setzt das Latch, false löscht es.
   */
  inline void write_BSRR(DIO_Pin pin, bool value) {
    pin.port.regs()->BSRR = 1u << (pin.pinNumber + (value ? 0 : 16));
  }
};
