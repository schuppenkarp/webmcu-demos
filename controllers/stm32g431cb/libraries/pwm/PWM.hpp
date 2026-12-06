#pragma once

#include "DIO.hpp"
#include "PWM_Routes.hpp"

/** @brief Hardware-PWM mit gemeinsamem Zähler je Timer und eigenen Vergleichswerten je Kanal. */
class PwmDriver {
public:
  using Callback = void (*)();

  /** @brief Getrennte elektrische Polarität der zwei Pin-Ausgänge eines Paars. */
  struct PairPolarity {
    PwmPolarity main;
    PwmPolarity inverse;
  };

  /** @brief Gibt die aktuell wirksame Zeitbasis eines eingerichteten Timers zurück. */
  struct Status {
    uint32_t timerHz;   ///< Eingangstakt am Timer in Hz, vor PSC.
    float counterHz;    ///< Zählertakt nach PSC in Hz.
    float frequencyHz;  ///< PWM-Frequenz in Hz.
    float deadTimeNs;   ///< Gemeinsame Totzeit in Nanosekunden.
    uint32_t psc;       ///< Wirksamer PSC-Registerwert.
    uint32_t arr;       ///< Wirksamer ARR-Registerwert (Periode = ARR + 1).
    bool running;       ///< Der Timerzähler läuft. Die Pinfreigabe erfolgt pro Kanal.
    bool pending;       ///< Eine neue Frequenz oder Totzeit wartet auf die Periodengrenze.
  };

  /**
   * @brief Richtet die erste PWM-Route eines Timers ein und startet sie bei 0 Prozent.
   * @param route Pin, Timer und Kanal aus dem constexpr-Katalog, etwa PWM.PB1.TIM3_CH4.
   * @param cpuHz Aktueller CPU-Takt in Hz. Der Treiber berücksichtigt den APB-Teiler.
   * @param counterHz Gewünschter Takt nach PSC in Hz.
   * @param pwmHz Gewünschte PWM-Frequenz in Hz.
   * @param polarity Aktiv-high (Standard) oder PWM.ACTIVE_LOW.
   * @param mode Automatischer Start oder PWM.MANUAL_START für spätere Freigabe mit start().
   * @return true bei gültiger Konfiguration. Konflikte lassen die vorhandene Konfiguration bestehen.
   * @note Ein einzelner CHxN-Ausgang verwendet dieselbe Tastgradlogik wie CHx.
   * @code{.cpp}
   * uC.PWM.set(PWM.PB1.TIM3_CH4, cpuHz, 1 * MHz, 1 * kHz);
   * uC.PWM.write(PB1, 25.0f);
   * @endcode
   */
  bool set(PwmRoute route, uint32_t cpuHz, uint32_t counterHz, float pwmHz,
           PwmPolarity polarity = PWM.ACTIVE_HIGH, PwmStart mode = PWM.AUTO_START);

  /** @brief Richtet eine aktiv-hohe PWM mit ausdrücklich gewählter Startart ein. */
  bool set(PwmRoute route, uint32_t cpuHz, uint32_t counterHz, float pwmHz, PwmStart mode) {
    return set(route, cpuHz, counterHz, pwmHz, PWM.ACTIVE_HIGH, mode);
  }

  /**
   * @brief Fügt eine Pinroute mit bestehender Zeitbasis hinzu.
   * @param route Freier Timerkanal mit Ausgangspin aus dem PWM-Katalog.
   * @param mode Automatischer Start oder PWM.MANUAL_START.
   * @return false, wenn Zeitbasis, Kanal oder Pin nicht verfügbar sind.
   */
  bool set(PwmRoute route, PwmStart mode = PWM.AUTO_START);

  /**
   * @brief Reserviert einen Compare-Kanal ohne GPIO für onCompare().
   * @param timer Bereits eingerichteter TIMx.
   * @param channel Freier Compare-Kanal, etwa PWM.CH1.
   * @return true bei erfolgreicher Reservierung.
   */
  bool set(TIM_TypeDef* timer, PwmChannel channel);

  /**
   * @brief Konfiguriert CHx und CHxN mit gemeinsamer Totzeit.
   * @param pair Pinpaar aus PWM.PAIR. Der erste Pin ist CHx, der zweite CHxN.
   * @param cpuHz Aktueller CPU-Takt in Hz, vor der Ableitung des Timertakts.
   * @param counterHz Gewünschter Zählertakt nach PSC in Hz.
   * @param pwmHz Gewünschte PWM-Frequenz in Hz.
   * @param deadTimeNs Mindesttotzeit in Nanosekunden. Weglassen übernimmt die Timer-Totzeit, initial 0.
   * @param initialDuty Anfangstastgrad in Prozent, standardmäßig 0.
   * @param mode Automatischer Start oder PWM.MANUAL_START.
   * @param polarity Elektrische Polarität von CHx und CHxN. Beide standardmäßig aktiv-high.
   * @return false bei ungültigem Paar, belegtem Kanal oder widersprüchlicher Zeitbasis/Totzeit.
   * @note Beim gestarteten Paar mit 0 Prozent ist CHx inaktiv und CHxN aktiv.
   * @code{.cpp}
   * uC.PWM.setPair(PWM.PAIR.TIM1_CH1.PA8_PA7, cpuHz, 20 * MHz, 20 * kHz, 500);
   * uC.PWM.setPair(PWM.PAIR.TIM1_CH2.PA9_PB0, 60.0f);
   * @endcode
   */
  bool setPair(PwmPair pair, uint32_t cpuHz, uint32_t counterHz, float pwmHz,
               uint32_t deadTimeNs = inheritDeadTime, float initialDuty = 0.0f,
               PwmStart mode = PWM.AUTO_START, PairPolarity polarity = {PWM.ACTIVE_HIGH, PWM.ACTIVE_HIGH});

  /** @brief Konfiguriert ein Paar mit Standardtastgrad und wählt die Startart ausdrücklich. */
  bool setPair(PwmPair pair, uint32_t cpuHz, uint32_t counterHz, float pwmHz,
               uint32_t deadTimeNs, PwmStart mode) {
    return setPair(pair, cpuHz, counterHz, pwmHz, deadTimeNs, 0.0f, mode);
  }

  /** @brief Konfiguriert ein Paar mit übernommener Totzeit und ausdrücklich gewählter Startart. */
  bool setPair(PwmPair pair, uint32_t cpuHz, uint32_t counterHz, float pwmHz, PwmStart mode) {
    return setPair(pair, cpuHz, counterHz, pwmHz, inheritDeadTime, 0.0f, mode);
  }

  /**
   * @brief Fügt ein Paar hinzu und übernimmt Zeitbasis und Totzeit des Timers.
   * @param pair Freier Kanal mit Haupt- und N-Pin.
   * @param initialDuty Anfangstastgrad in Prozent, standardmäßig 0.
   * @param mode Automatischer Start oder PWM.MANUAL_START.
   * @param polarity Elektrische Polarität von CHx und CHxN. Beide standardmäßig aktiv-high.
   * @return false, wenn Zeitbasis, Kanal oder Pins nicht verfügbar sind.
   */
  bool setPair(PwmPair pair, float initialDuty = 0.0f, PwmStart mode = PWM.AUTO_START,
               PairPolarity polarity = {PWM.ACTIVE_HIGH, PWM.ACTIVE_HIGH});

  /** @brief Fügt ein manuell zu startendes Paar mit Anfangstastgrad 0 hinzu. */
  bool setPair(PwmPair pair, PwmStart mode) { return setPair(pair, 0.0f, mode); }

  /**
   * @brief Setzt den Tastgrad in Prozent.
   * @param pin Ausgangspin oder Hauptpin des Paars.
   * @param percent Tastgrad von 0 bis 100. Bei laufendem Timer wirksam ab der nächsten Periode.
   * @return false bei ungültigem Wert oder nicht konfiguriertem Pin.
   */
  bool write(DIO_Pin pin, float percent);

  /**
   * @brief Schreibt einen ganzzahligen Vergleichswert von 0 bis ARR.
   * @param pin Ausgangspin oder Hauptpin des Paars.
   * @param compare Vergleichswert in Zählerschritten der eingestellten Periode. 100 Prozent lassen sich mit 100.0f setzen.
   * @return false bei ungültigem Wert oder nicht konfiguriertem Pin.
   */
  template<class Integer, decltype(static_cast<Integer>(0) % 1, 0) = 0>
  bool write(DIO_Pin pin, Integer compare) {
    return writeTicks(pin, static_cast<uint64_t>(compare));
  }

  /** @brief Setzt den Vergleichspunkt eines eingerichteten Kanals in Prozent der Periode. */
  bool write(TIM_TypeDef* timer, PwmChannel channel, float percent);

  /** @brief Setzt den Vergleichspunkt eines eingerichteten Kanals in Zählerschritten von 0 bis ARR. */
  template<class Integer, decltype(static_cast<Integer>(0) % 1, 0) = 0>
  bool write(TIM_TypeDef* timer, PwmChannel channel, Integer compare) {
    return writeTicks(timer, channel, static_cast<uint64_t>(compare));
  }

  /** @brief Gibt den Ausgang am Pin oder beide Ausgänge des Paars gemeinsam frei. */
  bool start(DIO_Pin pin);
  /** @brief Schaltet den Ausgang am Pin oder beide Ausgänge des Paars inaktiv. */
  bool stop(DIO_Pin pin);

  /**
   * @brief Ändert die PWM-Frequenz für alle Kanäle des Timers.
   * @param timer Bereits eingerichteter TIMx.
   * @param hz Gewünschte Frequenz in Hz. PSC und Tastgrade bleiben erhalten.
   * @return false, wenn die Periode mit der bestehenden Zeitbasis nicht darstellbar ist.
   */
  bool setFrequency(TIM_TypeDef* timer, float hz);

  /**
   * @brief Ändert die gemeinsame Totzeit aller Paare an der nächsten Periodengrenze.
   * @param timer Bereits eingerichteter Timer mit Totzeitgenerator.
   * @param ns Mindesttotzeit in ns. Rundet auf den nächsthöheren darstellbaren Wert.
   * @return false bei ungültigem Timer oder nicht darstellbarer Totzeit.
   */
  bool setDeadTime(TIM_TypeDef* timer, uint32_t ns);

  /** @brief Liefert die aktuell wirksame PWM-Frequenz in Hz, sonst 0. */
  float getFrequency(TIM_TypeDef* timer) const { return actual(timer).frequencyHz; }
  /** @brief Liefert die aktuell wirksame Totzeit in ns, sonst 0. */
  float getDeadTime_ns(TIM_TypeDef* timer) const { return actual(timer).deadTimeNs; }
  /** @brief Liefert den aktuell wirksamen Auto-Reload-Wert, sonst 0. */
  uint32_t getARR(TIM_TypeDef* timer) const { return actual(timer).arr; }
  /** @brief Liefert wirksame Werte und zeigt anstehende Zeitbasisänderungen mit pending an. */
  Status actual(TIM_TypeDef* timer) const;

  /**
   * @brief Registriert einen Callback an jeder natürlichen Periodengrenze.
   * @param timer Bereits eingerichteter TIMx.
   * @param callback Funktion mit Signatur void(). nullptr entfernt die Registrierung.
   * @param irqPriority NVIC-Priorität 0 bis 15. Kleinere Zahlen sind höher priorisiert.
   * @return false bei ungültigem Timer oder abweichender Priorität am selben IRQ-Vektor.
   * @note Der PWM-Startup verbindet die Timer-Vektoren mit der Bibliothek.
   */
  bool onUpdate(TIM_TypeDef* timer, Callback callback, uint32_t irqPriority);

  /**
   * @brief Registriert einen IRQ-Callback beim Erreichen des Vergleichswerts.
   * @param timer Bereits eingerichteter TIMx.
   * @param channel Konfigurierter Kanal mit oder ohne Pin, beispielsweise PWM.CH4.
   * @param callback Funktion mit Signatur void(). nullptr entfernt die Registrierung.
   * @param irqPriority NVIC-Priorität 0 bis 15. Ereignisse desselben Vektors teilen die Priorität.
   * @return false bei ungültigem Kanal oder IRQ-Prioritätskonflikt.
   * @note Beim komplementären Paar bezieht sich der Treffer auf den internen Compare-Wert.
   * @code{.cpp}
   * uC.PWM.onCompare(TIM3, PWM.CH4, onLedCompare, 2);
   * @endcode
   */
  bool onCompare(TIM_TypeDef* timer, PwmChannel channel, Callback callback, uint32_t irqPriority);

  /**
   * @brief Bedient PWM-Quellen eines Vektors. Die PWM-Startup-Anbindung ruft diese Methode auf.
   * @param timer Dem Handler zugeordneter TIMx.
   * @param vector Tatsächlich ausgelöster IRQ-Vektor, etwa TIM3_IRQn.
   * @note Bei geteilten Vektoren alle beteiligten Timer aus demselben Handler bedienen.
   */
  void irq(TIM_TypeDef* timer, IRQn_Type vector);

private:
  static constexpr uint32_t inheritDeadTime = UINT32_MAX;
  bool writeTicks(DIO_Pin pin, uint64_t compare);
  bool writeTicks(TIM_TypeDef* timer, PwmChannel channel, uint64_t compare);
};
