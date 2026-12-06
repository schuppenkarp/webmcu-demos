#pragma once

/**
 * @brief Summiert kleine Schritte mit Ausgleich für Rundungsfehler.
 * @note Neue Objekte beginnen mit value und rest gleich 0. Kopieren erhält beide Werte.
 * Optionen, die Gleitkommaausdrücke umgruppieren, etwa -ffast-math, können den Ausgleich wirkungslos machen.
 * @code{.cpp}
 * FloatIntegrator t;
 * t += dt;  // Sekunden aufsummieren, wenn dt in Sekunden vorliegt.
 * @endcode
 */
class FloatIntegrator {
public:
  volatile float value = 0.0f; ///< Gerundete Summe in der Einheit der summierten Werte.
  volatile float rest = 0.0f;  ///< Rundungskorrektur für den nächsten Schritt.

  /**
   * @brief Addiert einen Schritt und aktualisiert die Rundungskorrektur.
   * @param increment Positiver oder negativer Schritt in derselben Einheit wie value.
   * @return Aktualisierte Summe value.
   */
  float add(float increment) {
    float previous = value;
    value = value + increment + rest;
    rest = rest + increment - (value - previous);
    return value;
  }

  /**
   * @brief Setzt die Summe auf einen neuen Startwert und die Korrektur auf null.
   * @param initialValue Startwert in der Einheit der später addierten Schritte.
   * @return Referenz auf den aktualisierten Integrator.
   */
  FloatIntegrator& operator=(float initialValue) {
    value = initialValue;
    rest = 0.0f;
    return *this;
  }

  /**
   * @brief Addiert einen Schritt zu einer Kopie einschließlich ihrer Rundungskorrektur.
   * @param increment Schritt in der Einheit von value.
   * @return Die aktualisierte Kopie. Das Ausgangsobjekt bleibt unverändert.
   */
  FloatIntegrator operator+(float increment) const {
    FloatIntegrator result = *this;
    result.add(increment);
    return result;
  }

  /**
   * @brief Addiert einen Schritt und aktualisiert die Rundungskorrektur dieses Integrators.
   * @param increment Schritt in der Einheit von value.
   * @return Referenz auf den aktualisierten Integrator.
   */
  FloatIntegrator& operator+=(float increment) {
    add(increment);
    return *this;
  }

  /**
   * @brief Zieht einen Schritt von einer Kopie einschließlich ihrer Rundungskorrektur ab.
   * @param decrement Abzuziehender Wert in der Einheit von value.
   * @return Die aktualisierte Kopie. Das Ausgangsobjekt bleibt unverändert.
   */
  FloatIntegrator operator-(float decrement) const {
    FloatIntegrator result = *this;
    result.add(-decrement);
    return result;
  }

  /**
   * @brief Zieht einen Schritt ab und aktualisiert die Rundungskorrektur dieses Integrators.
   * @param decrement Abzuziehender Wert in der Einheit von value.
   * @return Referenz auf den aktualisierten Integrator.
   */
  FloatIntegrator& operator-=(float decrement) {
    add(-decrement);
    return *this;
  }

  /**
   * @brief Vergleicht die gerundete Summe ohne die Rundungskorrektur.
   * @param limit Grenzwert in der Einheit von value.
   * @return true, wenn value kleiner als limit ist.
   */
  bool operator<(float limit) const {
    // Compare the main value only; skip correction arithmetic for speed.
    return value < limit;
  }

  /**
   * @brief Vergleicht die gerundete Summe ohne die Rundungskorrektur.
   * @param limit Grenzwert in der Einheit von value.
   * @return true, wenn value größer als limit ist.
   */
  bool operator>(float limit) const {
    return value > limit;
  }

  /**
   * @brief Vergleicht die gerundete Summe ohne die Rundungskorrektur.
   * @param limit Grenzwert in der Einheit von value.
   * @return true, wenn value kleiner oder gleich limit ist.
   */
  bool operator<=(float limit) const {
    return value <= limit;
  }

  /**
   * @brief Vergleicht die gerundete Summe ohne die Rundungskorrektur.
   * @param limit Grenzwert in der Einheit von value.
   * @return true, wenn value größer oder gleich limit ist.
   */
  bool operator>=(float limit) const {
    return value >= limit;
  }
};
