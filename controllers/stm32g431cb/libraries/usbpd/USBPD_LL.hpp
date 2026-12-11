#pragma once

#include <stdint.h>

/**
 * USB-PD-Sink für UCPD1 des STM32G431. Interner Protokoll-/Registerkern; Aufruf nur durch USBPD::cyclic(dt).
 * setup() startet den Port. compute() bedient ihn fortlaufend mit dem Millisekundentakt.
 */
namespace USBPD_LL {
constexpr uint32_t maxProfiles = 13; // Sieben SPR-Plaetze, danach bis zu sechs EPR-PDOs.
struct Diagnostics {
    uint32_t sr, cr, cfg1, cc, state;
    uint32_t rxValid, rxInvalid, rxOverflow, rxHardReset;
    uint32_t txSent, txFailed, lastTxFlags, lastRxFlags, lastHeader, timeoutState;
    uint32_t lastEprMode; ///< Letztes empfangenes EPRMDO. Aktion in B31..24, Fehlergrund in B23..16.
};
extern Diagnostics diagnostic;


// Betriebsdaten
enum class Kind { Fixed, Battery, Variable, PPS, Other, AVS };

struct Profile {
    Kind kind;
    uint32_t minMv; ///< Untere Spannungsgrenze; bei Festspannung gleich maxMv.
    uint32_t maxMv;
    uint32_t maxMa; ///< Bei AVS maximaler Strom an minMv. Das PDP in Watt steht in raw[7:0].
    uint32_t raw;   ///< Unverändertes 32-Bit-PDO der Quelle.
};

struct Contract {
    uint32_t position; ///< 1..13; 0 vor PS_RDY sowie nach Detach oder Hard Reset.
    uint32_t mv;
    uint32_t ma;
    bool pps;
    bool avs;
};

enum class Event {
    None,
    Attached,
    Detached,
    Capabilities,
    Ready,        ///< PS_RDY bestätigt einen neuen oder erneuerten Vertrag.
    Rejected,     ///< Quelle antwortet mit Reject, Wait oder Not_Supported.
    Timeout,      ///< Frist abgelaufen; contract() liefert den aktuellen Stand.
    CableChanged, ///< Neuer Schritt der optionalen Kabelabfrage.
    ClockFault,   ///< HSI16 ist beim Start ausgefallen.
    Reset         ///< Bei Soft Reset bleibt der bestätigte Vertrag erhalten.
};

enum class Error { None, Detached, Busy, Position, ProfileType, Voltage, Current };

// Zyklische Anwendung
void setup(uint32_t maxMillivolts = 21000);
uint32_t voltageLimit();
bool transportBusy(); ///< Zeitkritischer PHY-Transfer; andere Arbeit aufschieben.
Event compute(uint32_t nowMs); ///< Monotoner Millisekundentakt; Überlauf zulässig.

/// Beide Befehle wählen das erste passende Quellenprofil. Einmal pro Bedienaktion
/// aufrufen. true startet die Aushandlung; erst Event::Ready bestätigt die Spannung.
bool setFixed(uint32_t mv, uint32_t ma); ///< SPR oder EPR Fixed bis zum Boardlimit, Stromraster 10 mA, max. 3 A.
bool setPPS(uint32_t mv, uint32_t ma);   ///< 3,3..21 V, Raster 20 mV / 50 mA, max. 3 A.
Contract contract();
Error lastError(); ///< Direkt nach einem lokal abgewiesenen Befehl auslesen.

// Quellenprofile und manuelle Auswahl
uint32_t activeCC();                ///< 0 getrennt, 1 für CC1, 2 für CC2.
uint32_t count();                   ///< Anzahl empfangener PDOs, 0..13.
Profile profile(uint32_t position); ///< Ungültige Position ergibt Other und Nullwerte.
bool refresh();                     ///< Neue Liste anfordern und gültigen Sollwert übernehmen.
bool requestProfile(uint32_t position, uint32_t mv, uint32_t ma);
bool requestFixed(uint32_t position, uint32_t ma);
bool requestPPS(uint32_t position, uint32_t mv, uint32_t ma);

enum class EprSupport { Unknown, NotAdvertised, Supported };
EprSupport sourceEprSupport(); ///< Fähigkeitsbit des ersten festen 5-V-Quellenprofils.

// Optionaler VCONN-Adapter und Kabelidentität
struct VconnSupply {
    void (*set)(uint32_t cc); ///< 1/2 versorgt den freien CC-Pin, 0 schaltet ab.
    bool (*ready)();          ///< Bestätigt gültige VCONN-Spannung am Anschluss.
};

enum class CableStatus {
    Idle,
    NoSupply,
    NeedFixed5V,
    Busy,
    Swap,
    PowerOn,
    CableReset,
    Discover,
    Identity,
    Returning,
    Done,
    Rejected,
    Failed
};

struct CableIdentity {
    uint32_t vdo[6];
    uint32_t count;
};

bool discoverCable(VconnSupply supply = {});
CableStatus cableStatus();
const CableIdentity &cableIdentity();

// Kompatibilität mit früheren Anwendungen
bool begin(); ///< Sofort bereit bei laufendem HSI16; sonst übernimmt compute() den Anlauf.
Event poll(uint32_t nowMs); ///< Entspricht compute(nowMs).
} // namespace USBPD_LL
