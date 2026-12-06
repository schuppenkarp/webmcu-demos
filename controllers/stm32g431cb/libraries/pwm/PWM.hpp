#pragma once

#include "DIO.hpp"
#include "PWM_Routes.hpp"

/** @brief Hardware-PWM mit gemeinsamem Zähler je Timer und eigenen Vergleichswerten je Kanal. */
class PwmDriver {
public:
  /** @brief Interrupt-Callback ohne Parameter und Rückgabewert. */
  using Callback = void (*)();

  /** @brief Getrennte elektrische Polarität der zwei Pin-Ausgänge eines Paars. */
  struct PairPolarity {
    PwmPolarity main;     ///< Elektrische Polarität von CHx.
    PwmPolarity inverse;  ///< Elektrische Polarität von CHxN.
  };

  /** @brief Gibt die aktuell wirksame Zeitbasis eines eingerichteten Timers zurück. */
  struct Status {
    uint32_t timerHz;   ///< Eingangstakt am Timer in Hz, vor PSC.
    float counterHz;    ///< Zählertakt nach PSC in Hz.
    float frequencyHz;  ///< PWM-Frequenz in Hz.
    float deadTime_s;   ///< Gemeinsame Totzeit in Sekunden.
    uint32_t psc;       ///< Wirksamer PSC-Registerwert.
    uint32_t arr;       ///< Wirksamer ARR-Registerwert (Periode = ARR + 1).
    bool running;       ///< Der Timerzähler läuft. Die Pinfreigabe erfolgt pro Kanal.
    bool pending;       ///< Eine neue Frequenz oder Totzeit wartet auf die Periodengrenze.
  };

  /**
   * @brief Richtet eine PWM-Route mit eigener Zeitbasis und 0 Prozent Anfangstastgrad ein.
   * @param route Pin, Timer und Kanal aus dem constexpr-Katalog, etwa PWM.PB1.TIM3_CH4.
   * @param cpuHz Aktueller CPU-Takt in Hz. Der Treiber berücksichtigt den APB-Teiler.
   * @param counterHz Gewünschter Zählertakt nach PSC in Hz, höchstens der Timereingangstakt.
   * @param pwmHz Gewünschte PWM-Frequenz in Hz.
   * @param polarity PWM.ACTIVE_HIGH (Standard) oder PWM.ACTIVE_LOW.
   * @param mode PWM.AUTO_START (Standard) gibt den Ausgang sofort frei. PWM.MANUAL_START wartet auf start().
   * @return true bei Erfolg. false bei ungültiger Zeitbasis, abweichender Timerkonfiguration oder belegtem Pin oder Kanal.
   * @note Ein einzelner CHxN-Ausgang verwendet dieselbe Tastgradlogik wie CHx.
   * @code{.cpp}
   * uC.PWM.set(PWM.PB1.TIM3_CH4, cpuHz, 1 * MHz, 1 * kHz);
   * uC.PWM.write(PB1, 25.0f);
   * @endcode
   */
  bool set(PwmRoute route, uint32_t cpuHz, uint32_t counterHz, float pwmHz,
           PwmPolarity polarity = PWM.ACTIVE_HIGH, PwmStart mode = PWM.AUTO_START);

  /**
   * @brief Richtet eine aktiv-hohe PWM mit 0 Prozent Anfangstastgrad ein.
   * @param route Pin, Timer und Kanal aus dem PWM-Katalog.
   * @param cpuHz Aktueller CPU-Takt in Hz, aus dem sich der Timereingangstakt ableitet.
   * @param counterHz Gewünschter Zählertakt nach PSC in Hz.
   * @param pwmHz Gewünschte PWM-Frequenz in Hz.
   * @param mode PWM.AUTO_START für sofortige oder PWM.MANUAL_START für spätere Freigabe per start().
   * @return true bei Erfolg. false, wenn Route oder Zeitbasis ungültig sind oder mit der bestehenden Einrichtung kollidieren.
   */
  bool set(PwmRoute route, uint32_t cpuHz, uint32_t counterHz, float pwmHz, PwmStart mode) {
    return set(route, cpuHz, counterHz, pwmHz, PWM.ACTIVE_HIGH, mode);
  }

  /**
   * @brief Fügt eine aktiv-hohe Pinroute mit bestehender Zeitbasis und 0 Prozent Anfangstastgrad hinzu.
   * @param route Freier Timerkanal mit Ausgangspin aus dem PWM-Katalog.
   * @param mode PWM.AUTO_START (Standard) oder PWM.MANUAL_START für eine spätere Ausgangsfreigabe per start().
   * @return true bei Erfolg. false, wenn Zeitbasis, Kanal oder Pin nicht verfügbar sind.
   */
  bool set(PwmRoute route, PwmStart mode = PWM.AUTO_START);

  /**
   * @brief Reserviert einen Compare-Kanal ohne GPIO für onCompare().
   * @param timer Bereits eingerichteter TIMx.
   * @param channel Freier Compare-Kanal, etwa PWM.CH1.
   * @return true bei erfolgreicher Reservierung. false, wenn der Timer nicht eingerichtet oder der Kanal ungültig oder belegt ist.
   */
  bool set(TIM_TypeDef* timer, PwmChannel channel);

  /**
   * @brief Konfiguriert CHx und CHxN mit gemeinsamer Totzeit.
   * @param pair Pinpaar aus PWM.PAIR. Der erste Pin ist CHx, der zweite CHxN.
   * @param cpuHz Aktueller CPU-Takt in Hz, vor der Ableitung des Timertakts.
   * @param counterHz Gewünschter Zählertakt nach PSC in Hz.
   * @param pwmHz Gewünschte PWM-Frequenz in Hz.
   * @param deadTime_s Mindesttotzeit in Sekunden, z. B. `500 * ns` aus Units.hpp. Der Treiber rundet nach oben.
   * @param initialDuty Anfangstastgrad von 0 bis 100 Prozent, standardmäßig 0.
   * @param mode PWM.AUTO_START (Standard) oder PWM.MANUAL_START für eine spätere Ausgangsfreigabe per start().
   * @param polarity Elektrische Polarität von CHx und CHxN. Beide standardmäßig aktiv-high.
   * @return true bei Erfolg. false bei ungültigem Tastgrad, nicht verfügbarer Route, ungültiger Zeitbasis oder Totzeitkonflikt.
   * @note Beim gestarteten Paar mit 0 Prozent ist CHx inaktiv und CHxN aktiv.
   * @code{.cpp}
   * uC.PWM.setPair(PWM.PAIR.TIM1_CH1.PA8_PA7, cpuHz, 20 * MHz, 20 * kHz, 500 * ns);
   * uC.PWM.setPair(PWM.PAIR.TIM1_CH2.PA9_PB0, 60.0f);
   * @endcode
   */
  bool setPair(PwmPair pair, uint32_t cpuHz, uint32_t counterHz, float pwmHz,
               float deadTime_s, float initialDuty = 0.0f,
               PwmStart mode = PWM.AUTO_START, PairPolarity polarity = {PWM.ACTIVE_HIGH, PWM.ACTIVE_HIGH});

  /**
   * @brief Richtet ein aktiv-hohes Paar mit 0 Prozent Tastgrad und vorgegebener Totzeit ein.
   * @param pair Haupt- und N-Pin desselben Kanals aus PWM.PAIR.
   * @param cpuHz Aktueller CPU-Takt in Hz.
   * @param counterHz Gewünschter Zählertakt nach PSC in Hz.
   * @param pwmHz Gewünschte PWM-Frequenz in Hz.
   * @param deadTime_s Mindesttotzeit in Sekunden. Sie wird auf einen darstellbaren Wert aufgerundet und muss zu vorhandenen Paaren passen.
   * @param mode PWM.AUTO_START für sofortige oder PWM.MANUAL_START für spätere Freigabe per start().
   * @return true bei Erfolg. false bei Konflikten mit dem Timer oder bei ungültigem Paar, Takt, Totzeit oder belegten Ressourcen.
   */
  bool setPair(PwmPair pair, uint32_t cpuHz, uint32_t counterHz, float pwmHz,
               float deadTime_s, PwmStart mode) {
    return setPair(pair, cpuHz, counterHz, pwmHz, deadTime_s, 0.0f, mode);
  }

  /**
   * @brief Startet ein aktiv-hohes Paar mit 0 Prozent Tastgrad und übernommener Totzeit.
   * @param pair Gewünschte Kombination aus CHx und CHxN aus PWM.PAIR.
   * @param cpuHz CPU-Takt in Hz zur Berechnung des Timereingangstakts.
   * @param counterHz Gewünschter Zählertakt nach PSC in Hz.
   * @param pwmHz Gewünschte PWM-Frequenz in Hz.
   * @return true bei Erfolg. false bei ungültiger oder bereits belegter Route oder nicht darstellbarer Zeitbasis.
   * @note Ein neuer Timer verwendet 0 Sekunden Totzeit.
   */
  bool setPair(PwmPair pair, uint32_t cpuHz, uint32_t counterHz, float pwmHz) {
    return setPair(pair, cpuHz, counterHz, pwmHz, PWM.AUTO_START);
  }

  /**
   * @brief Richtet ein aktiv-hohes Paar mit 0 Prozent Tastgrad und übernommener Totzeit ein.
   * @param pair Gewünschte Kombination aus CHx und CHxN aus PWM.PAIR.
   * @param cpuHz CPU-Takt in Hz zur Berechnung des Timereingangstakts.
   * @param counterHz Gewünschter Zählertakt nach PSC in Hz.
   * @param pwmHz Gewünschte PWM-Frequenz in Hz.
   * @param mode PWM.AUTO_START für direkte oder PWM.MANUAL_START für spätere Ausgangsfreigabe. Ein neuer Timer verwendet 0 Sekunden Totzeit.
   * @return true bei Erfolg. false bei nicht verfügbarer Route, unerreichbarer Zeitbasis oder Konflikt mit der Timereinrichtung.
   */
  bool setPair(PwmPair pair, uint32_t cpuHz, uint32_t counterHz, float pwmHz, PwmStart mode);

  /**
   * @brief Fügt ein Paar hinzu und übernimmt Zeitbasis und Totzeit des Timers.
   * @param pair Freier Kanal mit Haupt- und N-Pin.
   * @param initialDuty Anfangstastgrad von 0 bis 100 Prozent, standardmäßig 0.
   * @param mode PWM.AUTO_START (Standard) oder PWM.MANUAL_START für eine spätere Ausgangsfreigabe per start().
   * @param polarity Elektrische Polarität von CHx und CHxN. Beide standardmäßig aktiv-high.
   * @return true bei Erfolg. false bei ungültigem Tastgrad, fehlender Zeitbasis, belegter Route oder noch anstehender Totzeitänderung beim Autostart.
   */
  bool setPair(PwmPair pair, float initialDuty = 0.0f, PwmStart mode = PWM.AUTO_START,
               PairPolarity polarity = {PWM.ACTIVE_HIGH, PWM.ACTIVE_HIGH});

  /**
   * @brief Fügt ein aktiv-hohes Paar mit 0 Prozent Tastgrad zur vorhandenen Zeitbasis hinzu.
   * @param pair Freie Haupt- und N-Pin-Kombination aus PWM.PAIR. Die Totzeit wird übernommen.
   * @param mode PWM.AUTO_START für sofortige oder PWM.MANUAL_START für spätere Freigabe per start().
   * @return true bei Erfolg. false, wenn Zeitbasis, Pins oder der Kanal fehlen, belegt sind oder Autostart auf eine Totzeitänderung wartet.
   */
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
   * @tparam Integer Ganzzahltyp des Vergleichswerts, etwa uint32_t.
   * @param pin Ausgangspin oder Hauptpin des Paars.
   * @param compare Vergleichswert in Zählerschritten der eingestellten Periode, bei anstehender Frequenzänderung mit dem neuen ARR.
   * @return true bei Erfolg. false bei ungültigem Wert oder nicht konfiguriertem Pin.
   * @see write(DIO_Pin, float) für einen Tastgrad in Prozent einschließlich 100.0f.
   */
  template<class Integer, decltype(static_cast<Integer>(0) % 1, 0) = 0>
  bool write(DIO_Pin pin, Integer compare) {
    return writeTicks(pin, static_cast<uint64_t>(compare));
  }

  /**
   * @brief Setzt den Vergleichspunkt eines eingerichteten Kanals in Prozent der Periode.
   * @param timer Bereits eingerichteter TIMx.
   * @param channel Konfigurierter Kanal mit oder ohne Ausgangspin, etwa PWM.CH4.
   * @param percent Tastgrad von 0 bis 100. Der neue Vergleichswert gilt ab der nächsten Periode.
   * @return true bei Erfolg. false bei nicht konfiguriertem Timer oder Kanal oder bei ungültigem Prozentwert.
   */
  bool write(TIM_TypeDef* timer, PwmChannel channel, float percent);

  /**
   * @brief Setzt den Vergleichspunkt eines eingerichteten Kanals in Zählerschritten.
   * @tparam Integer Ganzzahltyp des Vergleichswerts, etwa uint32_t.
   * @param timer Bereits eingerichteter TIMx.
   * @param channel Konfigurierter Kanal mit oder ohne Ausgangspin.
   * @param compare Ganzzahliger Wert von 0 bis ARR. Bei anstehender Frequenzänderung gilt das neue ARR.
   * @return true bei Erfolg. false bei nicht konfiguriertem Timer oder Kanal oder wenn der Wert außerhalb des Bereichs liegt.
   */
  template<class Integer, decltype(static_cast<Integer>(0) % 1, 0) = 0>
  bool write(TIM_TypeDef* timer, PwmChannel channel, Integer compare) {
    return writeTicks(timer, channel, static_cast<uint64_t>(compare));
  }

  /**
   * @brief Gibt den Ausgang am Pin oder beide Ausgänge des Paars gemeinsam frei.
   * @param pin Konfigurierter Ausgangspin. Bei einem Paar den Hauptpin (CHx) angeben.
   * @return true bei Erfolg. false bei unbekanntem Pin oder bis eine anstehende Totzeitänderung des Paars wirksam ist.
   */
  bool start(DIO_Pin pin);
  /**
   * @brief Sperrt den Ausgang oder beide Ausgänge des Paars. Die Timer- und Kanalkonfiguration bleibt erhalten.
   * @param pin Konfigurierter Ausgangspin. Bei einem Paar den Hauptpin (CHx) angeben.
   * @return true bei Erfolg. false, wenn für diesen Pin kein Ausgang eingerichtet wurde.
   */
  bool stop(DIO_Pin pin);

  /**
   * @brief Ändert die PWM-Frequenz aller Kanäle des Timers an der nächsten Periodengrenze.
   * @param timer Bereits eingerichteter TIMx.
   * @param hz Gewünschte Frequenz in Hz. PSC und Tastgrade bleiben erhalten.
   * @return true, wenn die Einstellung gültig ist. false bei nicht eingerichtetem Timer oder nicht darstellbarer Frequenz.
   */
  bool setFrequency(TIM_TypeDef* timer, float hz);

  /**
   * @brief Ändert die gemeinsame Totzeit aller Paare an der nächsten Periodengrenze.
   * @param timer Bereits eingerichteter Timer mit Totzeitgenerator.
   * @param deadTime_s Mindesttotzeit in Sekunden, z. B. `750 * ns` aus Units.hpp. Der Treiber rundet nach oben.
   * @return true bei gültiger Einstellung. false bei ungültigem Timer oder einer ungültigen oder nicht darstellbaren Totzeit.
   * @code{.cpp}
   * uC.PWM.setDeadTime(TIM1, 750 * ns);
   * @endcode
   */
  bool setDeadTime(TIM_TypeDef* timer, float deadTime_s);

  /**
   * @brief Liest die aktuell wirksame PWM-Frequenz.
   * @param timer TIMx, dessen Frequenz abgefragt wird.
   * @return Wirksame Frequenz in Hz. Bei unbekanntem oder nicht eingerichtetem Timer 0.
   */
  float getFrequency(TIM_TypeDef* timer) const { return actual(timer).frequencyHz; }
  /**
   * @brief Liest die aktuell wirksame Totzeit des Timers.
   * @param timer TIMx, dessen gemeinsame Totzeit abgefragt wird.
   * @return Wirksame Totzeit in Sekunden. Ohne Totzeit oder eingerichteten Timer 0.
   * @note Für die Anzeige in Nanosekunden den Wert durch `ns` aus Units.hpp teilen.
   */
  float getDeadTime_s(TIM_TypeDef* timer) const { return actual(timer).deadTime_s; }
  /**
   * @brief Liest die obere Zählgrenze der aktuell wirksamen Periode.
   * @param timer TIMx, dessen Auto-Reload-Wert abgefragt wird.
   * @return Wirksames ARR. Eine Periode dauert ARR + 1 Zählerschritte. Bei nicht eingerichtetem Timer 0.
   */
  uint32_t getARR(TIM_TypeDef* timer) const { return actual(timer).arr; }
  /**
   * @brief Liest wirksame Werte und kennzeichnet anstehende Änderungen mit Status::pending.
   * @param timer TIMx, dessen Zustand abgefragt wird.
   * @return Status mit Zeitbasis, Totzeit und Laufzustand. Ein unbekannter oder nicht eingerichteter Timer liefert Nullwerte und false.
   */
  Status actual(TIM_TypeDef* timer) const;

  /**
   * @brief Registriert einen Callback an jeder natürlichen Periodengrenze.
   * @param timer Bereits eingerichteter TIMx.
   * @param callback Funktion mit Signatur void(). nullptr entfernt die Registrierung.
   * @param irqPriority NVIC-Priorität 0 bis 15, mit 0 als höchster Priorität. Beim Entfernen ohne Wirkung.
   * @return true bei Erfolg. false bei ungültigem Timer, ungültiger Priorität oder abweichender Priorität am selben IRQ-Vektor.
   * @note Der PWM-Startup verbindet die Timer-Vektoren mit der Bibliothek.
   */
  bool onUpdate(TIM_TypeDef* timer, Callback callback, uint32_t irqPriority);

  /**
   * @brief Registriert einen IRQ-Callback beim Erreichen des Vergleichswerts.
   * @param timer Bereits eingerichteter TIMx.
   * @param channel Konfigurierter Kanal mit oder ohne Pin, beispielsweise PWM.CH4.
   * @param callback Funktion mit Signatur void(). nullptr entfernt die Registrierung.
   * @param irqPriority NVIC-Priorität 0 bis 15. Ereignisse desselben Vektors teilen die Priorität. Beim Entfernen ohne Wirkung.
   * @return true bei Erfolg. false bei ungültigem Timer, Kanal oder Prioritätswert sowie bei IRQ-Prioritätskonflikten.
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
  bool writeTicks(DIO_Pin pin, uint64_t compare);
  bool writeTicks(TIM_TypeDef* timer, PwmChannel channel, uint64_t compare);
};
