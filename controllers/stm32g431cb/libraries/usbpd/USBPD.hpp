#pragma once
#include "USBPD_LL.hpp"
#include "../../Vendor/stm32g431xx.h"

// Ein Sink an UCPD1 (PB6/PB4). Eine Steuer-Task stellt Auftraege, die schnelle Task ruft cyclic() auf.
class USBPD {
public:
  enum Mode : uint32_t { Fixed, PPS };
  enum class Status { Detached, Idle, Queued, Querying, Requesting, Ready, Rejected, Timeout, ClockFault };
  using Profile = USBPD_LL::Profile;
  using Contract = USBPD_LL::Contract;
  using Kind = USBPD_LL::Kind;
  using Event = USBPD_LL::Event;
  using Error = USBPD_LL::Error;

  bool set();
  /** @brief PD-Sink mit der Spannungsfreigabe des Boards initialisieren.
   * @param maxMillivolts Hoechste erlaubte Anforderung in mV, 5000 bis 48000.
   * @return true bei gueltiger Freigabe. set() verwendet 21000 mV (SPR).
   * @note getModes() ermittelt bei EPR-Freigabe auch die EPR-Angebote.
   * @code{.cpp}
   * uC.USBPD.set(28000);
   * @endcode
   */
  bool set(uint32_t maxMillivolts);
  /** @brief Spannungsanforderung fuer den Polling-Task vormerken.
   * @param millivolts Ziel in mV. EPR Fixed unterstuetzt 28000, 36000 und 48000 bis zum Boardlimit.
   * @param milliamps Betriebsstrom in mA, maximal 3000 und innerhalb des Angebots.
   * @param mode Fixed (Standard) oder PPS im bisherigen SPR-Bereich.
   * @return true bei vorgemerktem Auftrag. Erst getMode() nach PS_RDY meldet den Vertrag.
   */
  bool setMode(uint32_t millivolts, uint32_t milliamps, Mode mode = Fixed);
  /** @brief Ein angebotenes Profil nach Position (1..13) waehlen.
   * @param position Position aus getMode(position).
   * @param millivolts Festspannung oder Sollwert innerhalb des PPS-/AVS-Bereichs.
   * @param milliamps Betriebsstrom in mA. AVS: 100-mV- und 50-mA-Schritte, maximal 3 A.
   * @return true bei vorgemerktem Auftrag. getMode() meldet den bestaetigten Vertrag.
   */
  bool setMode(uint32_t position, uint32_t millivolts, uint32_t milliamps);
  /** SPR-/EPR-Angebote anfordern. EPR-Eintritt bei bestehendem Vertrag behaelt dessen Arbeitspunkt bei. */
  bool getModes();
  /** Im EPR-Beispiel alle 25 us aufrufen. dt in Sekunden aus der aufrufenden Task. Keine Timer/IRQs/Zeitmessung. */
  Event cyclic(float dt);

  USBPD_LL::Diagnostics diagnostic{};
  Contract actual{};                 ///< Durch PS_RDY bestaetigt; position=0: kein Vertrag.
  Profile modes[USBPD_LL::maxProfiles]{};                 ///< Angebote; gueltige Eintraege [0, modeCount).
  uint32_t modeCount = 0;
  Status status = Status::Detached;
  Event event = Event::None;          ///< Letztes Ereignis.
  Error lastError = Error::None;      ///< Lokaler Auftragsfehler.

  bool isConnected() const { return USBPD_LL::activeCC() != 0; }
  /** Zuletzt mit PS_RDY bestaetigter Vertrag; position=0 vor Abschluss oder nach Trennung. */
  Contract getMode() const { return USBPD_LL::contract(); }
  Profile getMode(uint32_t position) const { return USBPD_LL::profile(position); }
  uint32_t getModeCount() const { return USBPD_LL::count(); }
  /** Aendert sich, sobald neue Angebote vorliegen oder die Liste geloescht wurde. */
  uint32_t getModeRevision() const;
  Error error() const;
  bool needsService() const { return USBPD_LL::transportBusy(); }
private:
  enum class Command { Modes, Mode, Profile };
  bool queue(Command command, uint32_t mv, uint32_t ma, Mode mode, uint32_t position = 0);
  Command requestedCommand = Command::Modes;
  uint32_t linkGeneration = 0, requestedGeneration = 0;
  uint32_t requestedMv = 0, requestedMa = 0, requestedPosition = 0, requestedPdo = 0;
  Mode requestedMode = Fixed;
  uint32_t milliseconds = 0;
  float remainderMs = 0;
  uint32_t modeRevision = 0;
  bool initialized = false;
};
