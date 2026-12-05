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
};
