#include "USBPD_LL.hpp"
#ifndef USBPD_LL_SIMULATED_PHY
#include "../../Vendor/stm32g431xx.h"
#include "DIO.hpp"
#endif

namespace USBPD_LL { Diagnostics diagnostic{}; }

namespace {
namespace UCPD {
// Hardwarezugriff: CC-Erkennung und Übertragung einzelner PD-Telegramme.

struct Frame {
    bool cable;
    uint8_t bytes[30];
    uint32_t size;

    // Aufrufer prüft Objektzahl und Frame-Länge. Auf dem Draht ist Byte 0 das LSB.
    uint32_t object(uint32_t index) const {
        const uint8_t *data = bytes + 2 + 4 * index;
        return uint32_t(data[0]) | (uint32_t(data[1]) << 8) | (uint32_t(data[2]) << 16) |
               (uint32_t(data[3]) << 24);
    }
};
enum class Rx { Idle, Receiving, Message, HardReset };
void enableClock();
bool clockReady();
void configure();
uint32_t detectCC();
void setVconnPin(uint32_t cc);
void selectCC(uint32_t cc);
void hardReset();
enum class TxResult { Busy, Sent, Failed };
void startTx(uint32_t header, uint32_t words, uint32_t object, bool cable, uint32_t second = 0);
TxResult serviceTx();
Rx read(Frame &frame);

#ifndef USBPD_LL_SIMULATED_PHY

static uint32_t used;
static bool overflow;
constexpr uint32_t txDone = UCPD_SR_TXMSGSENT | UCPD_SR_TXMSGABT | UCPD_SR_TXMSGDISC | UCPD_SR_TXUND;

// serviceTx() schreibt pro Aufruf höchstens ein Byte, sobald TXIS gesetzt ist.
struct Transmitter {
    uint16_t header;
    uint32_t objects[2];
    uint32_t size;
    uint32_t index;
};

Transmitter tx;

void startTx(uint32_t header, uint32_t words, uint32_t object, bool cable, uint32_t second) {
    tx         = {static_cast<uint16_t>(header), {object, second}, 2 + 4 * words, 0};
    UCPD1->ICR = txDone;
    // SOP consists of three Sync-1 K-codes followed by one Sync-2.
    UCPD1->TX_ORDSET =
        0x18 | (0x18 << 5) | (cable ? (0x06 << 10) | (0x06 << 15) : (0x18 << 10) | (0x11 << 15));
    UCPD1->TX_PAYSZ = tx.size;
    UCPD1->CR |= UCPD_CR_TXSEND;
}

TxResult serviceTx() {
    const uint32_t flags = UCPD1->SR;
    if (flags & txDone) {
        USBPD_LL::diagnostic.lastTxFlags = flags;
        if (flags & UCPD_SR_TXMSGSENT) ++USBPD_LL::diagnostic.txSent;
        else ++USBPD_LL::diagnostic.txFailed;
        return (flags & UCPD_SR_TXMSGSENT) ? TxResult::Sent : TxResult::Failed;
    }
    if ((flags & UCPD_SR_TXIS) && tx.index < tx.size) {
        const uint32_t i = tx.index++;
        UCPD1->TXDR      = (i < 2 ? tx.header >> (8 * i) : tx.objects[(i - 2) / 4] >> (8 * ((i - 2) % 4))) & 0xff;
    }
    return TxResult::Busy;
}

void enableClock() {
    RCC->CR |= RCC_CR_HSION;
}

bool clockReady() {
    return (RCC->CR & RCC_CR_HSIRDY) != 0;
}

void configure() {
    PB.enableClock();
    GPIOB->MODER |= (3u << 12) | (3u << 8);
    (void)GPIOB->MODER;
    GPIOB->PUPDR &= ~((3u << 12) | (3u << 8));
    RCC->APB1ENR1 |= RCC_APB1ENR1_PWREN;
    RCC->APB1ENR2 |= RCC_APB1ENR2_UCPD1EN;
    (void)RCC->APB1ENR1;
    (void)RCC->APB1ENR2;
    RCC->APB1RSTR2 |= RCC_APB1RSTR2_UCPD1RST;
    RCC->APB1RSTR2 &= ~RCC_APB1RSTR2_UCPD1RST;
    // ST G4 HSI16 timing: prescaler /2, half-bit /14, transition window 8.
    // Receive SOP, SOP-prime and hard reset. Cable traffic is filtered by role.
    UCPD1->CFG1 = UCPD_CFG1_PSC_UCPDCLK_0 | (7 << UCPD_CFG1_TRANSWIN_Pos) |
                  (16 << UCPD_CFG1_IFRGAP_Pos) | 13 | UCPD_CFG1_RXORDSETEN_0 | UCPD_CFG1_RXORDSETEN_1 |
                  UCPD_CFG1_RXORDSETEN_3;
    UCPD1->CFG1 |= UCPD_CFG1_UCPDEN;
    UCPD1->CR = UCPD_CR_ANAMODE | UCPD_CR_CCENABLE;
    PWR->CR3 |= PWR_CR3_UCPD_DBDIS;
    UCPD1->IMR = 0; // Reines Polling, keine UCPD-Interrupts.
    used     = 0;
    overflow = false;
}

static uint32_t vconnPin;

void setVconnPin(uint32_t cc) {
    vconnPin               = cc;
    const uint32_t enabled = cc == 1   ? UCPD_CR_CCENABLE_1
                             : cc == 2 ? UCPD_CR_CCENABLE_0
                                       : UCPD_CR_CCENABLE;
    UCPD1->CR              = (UCPD1->CR & ~UCPD_CR_CCENABLE) | enabled;
}

uint32_t detectCC() {
    const uint32_t sr = UCPD1->SR;
    const bool cc1 = sr & UCPD_SR_TYPEC_VSTATE_CC1, cc2 = sr & UCPD_SR_TYPEC_VSTATE_CC2;
    if (vconnPin == 1)
        return cc2 ? 2 : 0;
    if (vconnPin == 2)
        return cc1 ? 1 : 0;
    return cc1 == cc2 ? 0 : cc1 ? 1 : 2;
}

void selectCC(uint32_t cc) {
    UCPD1->CR &= ~(UCPD_CR_PHYRXEN | UCPD_CR_PHYCCSEL);
    used     = 0;
    overflow = false;
    while (UCPD1->SR & UCPD_SR_RXNE)
        (void)UCPD1->RXDR;
    UCPD1->ICR = 0xffffffff;
    if (cc)
        UCPD1->CR |= UCPD_CR_PHYRXEN | (cc == 2 ? UCPD_CR_PHYCCSEL : 0);
}

void hardReset() {
    UCPD1->CR |= UCPD_CR_TXHRST;
}

Rx read(Frame &frame) {
    auto sr = UCPD1->SR;
    if (sr & UCPD_SR_RXHRSTDET) {
        ++USBPD_LL::diagnostic.rxHardReset;
        UCPD1->ICR = UCPD_SR_RXHRSTDET | UCPD_SR_RXMSGEND | UCPD_SR_RXOVR;
        used       = 0;
        overflow   = false;
        return Rx::HardReset;
    }
    while (sr & UCPD_SR_RXNE) {
        uint8_t byte = UCPD1->RXDR;
        if (used < sizeof(frame.bytes))
            frame.bytes[used++] = byte;
        else
            overflow = true;
        sr = UCPD1->SR;
    }
    if (sr & UCPD_SR_RXOVR) {
        ++USBPD_LL::diagnostic.rxOverflow;
        overflow   = true;
        UCPD1->ICR = UCPD_SR_RXOVR;
    }
    if (sr & UCPD_SR_RXMSGEND) {
        frame.cable      = (UCPD1->RX_ORDSET & UCPD_RX_ORDSET_RXORDSET) == 1;
        frame.size       = used;
        const bool valid = !overflow && !(sr & UCPD_SR_RXERR) && used >= 2 && used == UCPD1->RX_PAYSZ;
        USBPD_LL::diagnostic.lastRxFlags = sr;
        if (valid) ++USBPD_LL::diagnostic.rxValid;
        else ++USBPD_LL::diagnostic.rxInvalid;
        UCPD1->ICR       = UCPD_SR_RXMSGEND;
        used             = 0;
        overflow         = false;
        return valid ? Rx::Message : Rx::Idle;
    }
    return used ? Rx::Receiving : Rx::Idle;
}

#endif
} // namespace UCPD
} // namespace

namespace USBPD_LL {
namespace {
// Zustand            Ereignis                    Folgezustand / Aktion
// Idle               Spannungsanforderung        AwaitGoodCRC: Request senden
// AwaitGoodCRC       passende GoodCRC            AwaitResponse (bei Request)
// AwaitResponse      Accept                      AwaitPowerReady
// AwaitPowerReady    PS_RDY                      Idle: Vertrag übernehmen
// AwaitResponse      Reject / Wait               Idle: Anfrage verwerfen
// AwaitCapabilities  Source_Capabilities         Profile übernehmen und neu anfordern
enum class States { Idle, AwaitGoodCRC, AwaitResponse, AwaitPowerReady, AwaitCapabilities };

struct Negotiation {
    States S           = States::Idle;
    uint32_t enteredMs = 0;

    void enter(States next, uint32_t now) {
        S         = next;
        enteredMs = now;
    }

    uint32_t elapsed(uint32_t now) const {
        return now - enteredMs;
    }
};

Negotiation negotiation;
enum class Startup { Stopped, Starting, AwaitClock, Running, Fault };
Startup startup;
uint32_t clockStartedMs;
// Zeitgrenzen des Zustandsautomaten (Millisekunden)
constexpr uint32_t clockTimeoutMs        = 2;    // HSI16 muss bereit sein
constexpr uint32_t goodCrcTimeoutMs      = 3;    // Bestätigung des gesendeten Pakets
constexpr uint32_t senderResponseMs      = 35;   // Antwort auf Request
constexpr uint32_t transitionTimeoutMs   = 550;  // Spannungswechsel bis PS_RDY
constexpr uint32_t capabilitiesTimeoutMs = 550;  // Neue Quellenprofile
constexpr uint32_t ppsRefreshMs          = 7000; // Aktiven PPS-Vertrag erneuern
constexpr uint32_t ppsRetryMs            = 250;  // Neuer PPS-Versuch nach Wait/Reject
constexpr uint32_t queryIntervalMs       = 2000; // Quellenprofile erneut anfragen
constexpr uint32_t attachDebounceMs      = 100;  // Stabile CC-Erkennung beim Anstecken
constexpr uint32_t detachDebounceMs      = 15;   // Stabile CC-Erkennung beim Abziehen

// Steuer- und Datennachrichten haben getrennte Nummernräume.
constexpr uint32_t goodCRC   = 1;
constexpr uint32_t accept    = 3;
constexpr uint32_t reject    = 4;
constexpr uint32_t ready     = 6;
constexpr uint32_t getCaps   = 7;
constexpr uint32_t wait      = 12;
constexpr uint32_t softReset = 13;

constexpr uint32_t sourceCaps = 1;
constexpr uint32_t request    = 2;

// Empfangene Profile und bestätigter bzw. angeforderter Vertrag
uint32_t sourcePdos[maxProfiles];
uint32_t maxMv = 21000;
constexpr uint32_t eprCapable = 1u << 22; // RDO
constexpr uint32_t eprRequest = 9, eprMode = 10;
constexpr uint32_t extControl = 0x8010, extSourceCaps = 0x8011;
constexpr uint32_t keepAliveMs = 375;
enum class EprStep { Spr, EnterAck, EnterResult, SourceCaps, Active, Exit };
struct EprSession {
    EprStep step;
    uint32_t targetMv, targetMa, since, keepAliveSince;
    bool keepModeList;
    uint32_t received, length;
    uint8_t bytes[4 * maxProfiles];
};
EprSession epr;
bool inEpr() { return epr.step == EprStep::SourceCaps || epr.step == EprStep::Active; }
bool eprVoltage(uint32_t mv) { return mv == 28000 || mv == 36000 || mv == 48000; }
uint32_t profileCount;
Contract active;
// mV (16 Bit), 10-mA-Einheiten (10 Bit), PDO-Position (4 Bit), PPS (1 Bit).
// Ein 32-Bit-Zugriff liefert der Steuer-Task einen kompletten Vertrag.
uint32_t confirmedMode;
Contract pending;
Error error;

constexpr uint32_t sinkLimitMa  = 3000;
constexpr uint32_t noUsbSuspend = 1u << 24;

// Orientierung und Zeitbasis
uint32_t attachedCC;
uint32_t candidateCC;
uint32_t nowMs;
uint32_t ccChangedMs;
uint32_t lastQueryMs;
uint32_t ppsRefreshBaseMs;

// Laufender Nachrichtenaustausch mit der Quelle
UCPD::Frame frame;
uint32_t transmitId;
uint32_t lastReceivedId;
uint32_t pdRevision;
uint32_t transmitType;
uint32_t objectCount;
uint32_t retries;
uint32_t payload, secondPayload;

// Optionaler Nachrichtenaustausch mit dem Kabel
constexpr uint32_t vconnSwap     = 11;
constexpr uint32_t vendorDefined = 15;
enum class CableStep { Idle, Swap, Ramp, Ready, Settle, Reset, Identify, ReturnSwap, ReturnPower };

struct CableSession {
    CableStep step;
    CableStatus status;
    VconnSupply supply;
    CableIdentity identity;
    uint32_t since;
    uint32_t txId, rxId, revision;
    bool powered;
};

CableSession cable;
bool toPlug;

void releaseSupply() {
    if (cable.powered) {
        cable.supply.set(0);
        UCPD::setVconnPin(0);
    }
    cable.powered = false;
}

void endCable(CableStatus status) {
    releaseSupply();
    cable.step   = CableStep::Idle;
    cable.status = status;
    toPlug       = false;
}

void cableStep(CableStep step, CableStatus status) {
    cable.step   = step;
    cable.status = status;
    cable.since  = nowMs;
}

// Der Empfangspuffer bleibt bis zum Sendeabschluss der zugehörigen GoodCRC reserviert.
enum class Transmission { Idle, PolicyMessage, GoodCRC };
Transmission transmission;
uint32_t txStartedMs;

bool fail(Error reason) {
    error = reason;
    return false;
}

bool available() {
    if (!attachedCC)
        return fail(Error::Detached);
    if ((epr.step != EprStep::Spr && epr.step != EprStep::Active) || cable.step != CableStep::Idle || negotiation.S != States::Idle ||
        transmission != Transmission::Idle)
        return fail(Error::Busy);
    error = Error::None;
    return true;
}

bool validPosition(uint32_t position) {
    if (!available())
        return false;
    if (!position || position > profileCount)
        return fail(Error::Position);
    return true;
}

void clearLink() {
    epr = {};
    endCable(cable.step == CableStep::Idle ? CableStatus::Idle : CableStatus::Failed);
    cable.identity.count = 0;
    transmission         = Transmission::Idle;
    __atomic_store_n(&profileCount, 0u, __ATOMIC_RELAXED);
    for (auto& pdo : sourcePdos) __atomic_store_n(&pdo, 0u, __ATOMIC_RELAXED);
    transmitId = 0;
    lastReceivedId            = 8;
    pdRevision                = 2; // PD 3.0 bis zum ersten gültigen Header der Quelle
    negotiation.enter(States::Idle, nowMs);

    active      = {};
    __atomic_store_n(&confirmedMode, 0u, __ATOMIC_RELAXED);
    pending     = {};
    lastQueryMs = nowMs;
}

void send(Transmission purpose, uint32_t msg, uint32_t id, uint32_t n, uint32_t obj, uint32_t second = 0) {
    transmission       = purpose;
    txStartedMs        = nowMs;
    const bool plug    = purpose == Transmission::GoodCRC ? frame.cable : toPlug;
    const uint32_t rev = plug ? cable.revision : pdRevision;
    UCPD::startTx(msg | rev << 6 | id << 9 | n << 12, n, obj, plug, second);
}

void transmit() {
    send(Transmission::PolicyMessage, transmitType, toPlug ? cable.txId : transmitId, objectCount,
         payload, secondPayload);
    negotiation.enter(States::AwaitGoodCRC, nowMs);
}

void start(uint32_t msg, uint32_t n, uint32_t data, uint32_t second = 0) {
    transmitType = msg;
    objectCount  = n;
    payload      = data;
    secondPayload = second;
    retries      = 0;
    transmit();
}

void enterEpr(uint32_t mv, uint32_t ma) {
    epr.step = EprStep::EnterAck;
    epr.since = nowMs;
    const uint32_t watts = (mv * ma + 999999) / 1000000;
    start(eprMode, 1, (1u << 24) | (watts << 16));
}

void hardReset() {
    UCPD::hardReset();
    clearLink();
}

Event receive() {
    const auto &rx     = frame.bytes;
    const uint32_t h   = rx[0] | uint32_t(rx[1]) << 8;
    diagnostic.lastHeader = h;
    const uint32_t msg = h & 31;
    const uint32_t n   = (h >> 12) & 7;
    const uint32_t id  = (h >> 9) & 7;
    if (frame.size != 2 + 4 * n)
        return Event::None;
    if (!frame.cable && (h & (1u << 8)) == 0) return Event::None; // SOP von der Source
    if (frame.cable && (!cable.powered || (h & (1u << 8)) == 0))
        return Event::None;
    uint32_t &revision = frame.cable ? cable.revision : pdRevision;
    // Erst eine passende GoodCRC gibt die nächste Nachrichten-ID frei.
    if (!n && msg == goodCRC) {
        uint32_t &idCounter = frame.cable ? cable.txId : transmitId;
        if (negotiation.S == States::AwaitGoodCRC && frame.cable == toPlug && id == idCounter) {
            idCounter = (idCounter + 1) & 7;
            if (cable.step != CableStep::Idle) {
                negotiation.enter(States::Idle, nowMs);
                if (cable.step == CableStep::Ready)
                    cableStep(CableStep::Settle, CableStatus::CableReset);
            } else if (transmitType == eprMode && epr.step == EprStep::Exit) {
                epr = {};
                for (uint32_t i = 7; i < maxProfiles; ++i) __atomic_store_n(&sourcePdos[i], 0u, __ATOMIC_RELAXED);
                if (profileCount > 7) __atomic_store_n(&profileCount, 7u, __ATOMIC_RELAXED);
                negotiation.enter(States::AwaitCapabilities, nowMs);
            } else if (transmitType == eprRequest || transmitType == eprMode || transmitType == extControl || transmitType == extSourceCaps) {
                negotiation.enter(States::AwaitResponse, nowMs);
            } else if ((transmitType == request && objectCount == 1) || (transmitType == softReset && !objectCount)) {
                negotiation.enter(States::AwaitResponse, nowMs);
            } else if (!objectCount && (transmitType == getCaps || transmitType == accept)) {
                negotiation.enter(States::AwaitCapabilities, nowMs);
            } else {
                negotiation.enter(States::Idle, nowMs);
            }
        }
        return Event::None;
    }
    // GoodCRC.SpecRevision ist laut PD-Spezifikation don't-care, NICHT aushandeln.
    // Nur echte Partnernachrichten bestimmen PD 2.0/3.x.
    revision = ((h >> 6) & 3) >= 2 ? 2 : 1;
    send(Transmission::GoodCRC, goodCRC, id, 0, 0);
    return Event::None;
}

Event handleCableFrame(uint32_t h, uint32_t msg, uint32_t n, uint32_t id) {

    if (id == cable.rxId)
        return Event::None;
    cable.rxId = id;
    if (cable.step == CableStep::Reset && !n && msg == accept) {
        cableStep(CableStep::Identify, CableStatus::Discover);
        start(vendorDefined, 1,
              0xff00a001u); // USB-IF SVID, structured VDM 2.0, Discover Identity
        return Event::CableChanged;
    }
    if (cable.step == CableStep::Identify && msg == vendorDefined && n && !(h & 0x8000)) {
        const uint32_t vdm = frame.object(0);
        if ((vdm & 0xffff801fu) != 0xff008001u)
            return Event::None;
        const bool ack = ((vdm >> 6) & 3) == 1 && n >= 5;
        if (ack) {
            cable.identity.count = n - 1;
            for (uint32_t i = 0; i < n - 1; ++i) {
                cable.identity.vdo[i] = frame.object(i + 1);
            }
        }
        cableStep(CableStep::ReturnSwap, ack ? CableStatus::Identity : CableStatus::Failed);
        toPlug = false;
        start(vconnSwap, 0, 0);
        return Event::CableChanged;
    }
    return Event::None;
}

Event handleCapabilities(uint32_t n) {
    pending      = {};
    for (uint32_t i = 0; i < maxProfiles; ++i)
        __atomic_store_n(&sourcePdos[i], i < n ? frame.object(i) : 0u, __ATOMIC_RELAXED);
    __atomic_store_n(&profileCount, n, __ATOMIC_RELAXED);
    negotiation.enter(States::Idle, nowMs);
    // Nach einer aktualisierten Liste zuerst den bestätigten Arbeitspunkt suchen.
    bool kept = false;
    for (uint32_t i = 1; active.position && i <= profileCount && !kept; ++i) {
        const auto p = profile(i);
        if (active.pps)
            kept = requestPPS(i, active.mv, active.ma);
        else if (p.kind == Kind::Fixed && p.minMv == active.mv)
            kept = requestFixed(i, active.ma);
    }
    if (!kept && profile(1).minMv == 5000)
        requestFixed(1, 100);
    return Event::Capabilities;
}

// Extended Source_Capabilities: Chunk-Grenzen (26 Bytes) liegen mitten in einem PDO.
Event receiveEprCaps(uint32_t words) {
    if (!words) { hardReset(); return Event::Reset; }
    const uint32_t eh = frame.object(0) & 0xffffu;
    const uint32_t size = eh & 0x1ffu, chunk = (eh >> 11) & 15u;
    const uint32_t offset = chunk * 26u;
    // Diese Powerbank meldet beim letzten Chunk ein zusaetzliches PDO (32 -> 36 Byte).
    const bool extraPdo = chunk == 1 && epr.length == 32 && size == 36;
    if (!(eh & 0x8000u) || (eh & 0x0600u) || size < 4 || size > sizeof(epr.bytes) ||
        size % 4 || offset >= size || (chunk && (offset != epr.received || (size != epr.length && !extraPdo)))) {
        hardReset(); return Event::Reset;
    }
    const uint32_t bytes = size - offset > 26 ? 26 : size - offset;
    if (words != (bytes + 5) / 4) { hardReset(); return Event::Reset; }
    for (uint32_t i = 0; i < bytes; ++i) epr.bytes[offset + i] = frame.bytes[4 + i];
    epr.received = offset + bytes; epr.length = size;
    if (epr.received < size) {
        start(extSourceCaps, 1, 0x8400u | ((chunk + 1) << 11));
        return Event::None;
    }
    const uint32_t count = size / 4;
    for (uint32_t i = 0; i < maxProfiles; ++i) {
        const uint8_t* b = epr.bytes + 4*i;
        uint32_t pdo = i < count ? uint32_t(b[0]) | (uint32_t(b[1]) << 8) |
                                   (uint32_t(b[2]) << 16) | (uint32_t(b[3]) << 24) : 0;
        __atomic_store_n(&sourcePdos[i], pdo, __ATOMIC_RELAXED);
    }
    __atomic_store_n(&profileCount, count, __ATOMIC_RELAXED);
    if (profile(1).kind != Kind::Fixed || profile(1).minMv != 5000) { hardReset(); return Event::Reset; }
    epr.step = EprStep::Active; epr.received = 0; epr.keepAliveSince = nowMs;
    negotiation.enter(States::Idle, nowMs);
    const bool requested = epr.targetMv != 0;
    bool ok = requested ? setFixed(epr.targetMv, epr.targetMa) :
              active.avs ? requestProfile(active.position, active.mv, active.ma) :
              active.pps ? setPPS(active.mv, active.ma) : setFixed(active.mv, active.ma);
    epr.targetMv = 0;
    if (!ok) {
        // Geaenderte/fehlende EPR-Angebote: nur das vorhandene Grundprofil anfordern.
        if (!requestFixed(1, 100)) hardReset();
        return Event::Rejected;
    }
    return Event::Capabilities;
}

// Antworten der Powerbank während der VCONN-Übergabe (SOP).
Event handleCablePartnerReply(uint32_t msg, uint32_t n) {
    if (!n && msg == accept && cable.step == CableStep::Swap) {
        cable.powered = true;
        UCPD::setVconnPin(3 - attachedCC);
        cable.supply.set(3 - attachedCC);
        cableStep(CableStep::Ramp, CableStatus::PowerOn);
    } else if (!n && msg == accept && cable.step == CableStep::ReturnSwap) {
        cableStep(CableStep::ReturnPower, CableStatus::Returning);
    } else if (!n && msg == ready && cable.step == CableStep::ReturnPower) {
        endCable(cable.identity.count ? CableStatus::Done : CableStatus::Failed);
    } else if (!n && (msg == reject || msg == wait || msg == 16) && cable.step == CableStep::Swap) {
        endCable(CableStatus::Rejected);
    } else {
        hardReset();
        return Event::Reset;
    }
    return Event::CableChanged;
}

// Erst nach gesendeter GoodCRC darf die Antwort das nächste Telegramm auslösen.
Event handleAcknowledgedFrame() {
    const auto &rx     = frame.bytes;
    const uint32_t h   = rx[0] | uint32_t(rx[1]) << 8;
    diagnostic.lastHeader = h;
    const uint32_t msg = h & 31;
    const uint32_t n   = (h >> 12) & 7;
    const uint32_t id  = (h >> 9) & 7;
    if (frame.cable)
        return handleCableFrame(h, msg, n, id);
    if (!n && msg == softReset) {
        if (epr.step != EprStep::Spr) { hardReset(); return Event::Reset; }
        if (cable.step != CableStep::Idle) {
            hardReset();
            return Event::Reset;
        }
        lastReceivedId = 8;
        transmitId     = 0;
        pending        = {};
        start(accept, 0, 0);
        return Event::Reset;
    }
    // Wiederholte Nachrichten erneut quittieren, den Übergang jedoch nur einmal ausführen.
    // Einige Quellen verwenden nach SOP'-Kabelpruefung nochmals die ID des Enter_ACK.
    // Nur das erwartete, inhaltlich neue Eintrittsergebnis ist dann keine Wiederholung.
    const bool entryResult = epr.step == EprStep::EnterResult && n == 1 && msg == eprMode &&
        !(h & 0x8000) && ((frame.object(0) >> 24) == 3 || (frame.object(0) >> 24) == 4);
    if (id == lastReceivedId && !entryResult) return Event::None;
    lastReceivedId = id;
    if (cable.step != CableStep::Idle)
        return handleCablePartnerReply(msg, n);
    // Get_Sink_Cap mit dem Grundprofil des Boards beantworten (5 V, 100 mA).
    if (!n && msg == 8 && negotiation.S == States::Idle) {
        start(4, 1, (100u << 10) | 10u);
        return Event::None;
    }
    if (h & 0x8000) {
        if (inEpr() && msg == (extSourceCaps & 31)) return receiveEprCaps(n);
        if (inEpr() && msg == (extControl & 31) && n == 1 && frame.object(0) == 0x00048002u &&
            transmitType == extControl && (payload >> 16) == 3 && negotiation.S == States::AwaitResponse) {
            negotiation.enter(States::Idle, nowMs);
            epr.keepAliveSince = nowMs;
            return Event::None;
        }
        if (negotiation.S == States::Idle) start(16, 0, 0);
        return Event::None;
    }
    if (msg == eprMode && n == 1) {
        diagnostic.lastEprMode = frame.object(0);
        const uint32_t action = diagnostic.lastEprMode >> 24;
        if (action == 2 && epr.step == EprStep::EnterAck && negotiation.S == States::AwaitResponse) {
            epr.step = EprStep::EnterResult;
            negotiation.enter(States::Idle, nowMs);
        } else if (frame.object(0) == 0x03000000u && epr.step == EprStep::EnterResult) {
            epr.step = EprStep::SourceCaps; epr.since = nowMs;
            negotiation.enter(States::Idle, nowMs);
        } else if (action == 4 && (epr.step == EprStep::EnterAck || epr.step == EprStep::EnterResult)) {
            epr = {}; negotiation.enter(States::Idle, nowMs);
            return Event::Rejected;
        } else if (action == 5 && inEpr() && active.mv <= 20000) {
            epr = {};
            negotiation.enter(States::AwaitCapabilities, nowMs);
        } else { hardReset(); return Event::Reset; }
        return Event::None;
    }
    if (n && msg == sourceCaps) {
        if (epr.step != EprStep::Spr) { hardReset(); return Event::Reset; }
        return handleCapabilities(n);
    }
    // Accept startet den Spannungswechsel. Erst PS_RDY bestätigt den neuen Vertrag.
    if (!n && msg == accept && negotiation.S == States::AwaitResponse &&
        (transmitType == softReset || transmitType == request || transmitType == eprRequest)) {
        if (transmitType == softReset) {
            transmitId = 0; lastReceivedId = 8;
            negotiation.enter(States::AwaitCapabilities, nowMs);
        } else negotiation.enter(States::AwaitPowerReady, nowMs);
    } else if (!n && msg == ready && negotiation.S == States::AwaitPowerReady) {
        active           = pending;
        const uint32_t word = active.mv | ((active.ma / 10) << 16) | (active.position << 26) |
                              (uint32_t(active.avs) << 30) | (uint32_t(active.pps) << 31);
        epr.keepAliveSince = nowMs;
        __atomic_store_n(&confirmedMode, word, __ATOMIC_RELAXED);
        pending          = {};
        ppsRefreshBaseMs = nowMs;
        negotiation.enter(States::Idle, nowMs);
        if (inEpr() && !epr.keepModeList && !active.pps && !active.avs && active.mv <= 20000) {
            epr.step = EprStep::Exit;
            start(eprMode, 1, 5u << 24);
        }
        return Event::Ready;
    } else if (!n && (msg == reject || msg == wait || msg == 16) &&
               negotiation.S == States::AwaitResponse) {
        if (transmitType == eprMode) epr = {};
        if (inEpr() && transmitType != eprRequest) { hardReset(); return Event::Reset; }
        pending = {};
        negotiation.enter(States::Idle, nowMs);
        // Nach Wait/Reject wird die PPS-Anforderung in ppsRetryMs erneut versucht.
        if (active.pps)
            ppsRefreshBaseMs = nowMs - (ppsRefreshMs - ppsRetryMs);
        return Event::Rejected;
    } else if (negotiation.S == States::Idle && !(!n && (msg == 5 || msg == ready))) {
        start(pdRevision >= 2 ? 16 : reject, 0, 0); // Not_Supported (PD3)
    }
    return Event::None;
}

Event serviceCable(uint32_t now) {
    const auto age = now - cable.since;
    if (cable.step == CableStep::Ramp && cable.supply.ready()) {
        cableStep(CableStep::Ready, CableStatus::PowerOn);
        start(ready, 0, 0);
    } else if (cable.step == CableStep::Settle && age >= 50) {
        cableStep(CableStep::Reset, CableStatus::CableReset);
        toPlug = true;
        start(softReset, 0, 0);
    } else if (age >=
               ((cable.step == CableStep::Ramp || cable.step == CableStep::ReturnPower) ? 100u : 55u)) {
        hardReset();
        return Event::Timeout;
    }
    return Event::None;
}

// Zustandszeit aus zwei Zeitstempeln. retries zählt ausschließlich Sendeversuche.
Event serviceNegotiation(uint32_t now) {
    const uint32_t elapsed = negotiation.elapsed(now);
    if ((epr.step == EprStep::EnterAck || epr.step == EprStep::EnterResult || epr.step == EprStep::SourceCaps) &&
        now - epr.since >= 500) { hardReset(); return Event::Timeout; }
    switch (negotiation.S) {
        case States::Idle:
            if (epr.step != EprStep::Active && epr.step != EprStep::Spr) return Event::None;
            if (epr.step == EprStep::Active && now - epr.keepAliveSince >= keepAliveMs) {
                start(extControl, 1, 0x00038002u); // Chunked Extended_Control, EPR_KeepAlive.
                return Event::None;
            }
            if (active.pps && now - ppsRefreshBaseMs >= ppsRefreshMs)
                requestPPS(active.position, active.mv, active.ma);
            else if (!profileCount && now - lastQueryMs >= queryIntervalMs)
                refresh();
            return Event::None;
        case States::AwaitGoodCRC:
            if (elapsed < goodCrcTimeoutMs)
                return Event::None;
            if (retries < 2) {
                ++retries;
                transmit();
                return Event::None;
            }
            break;
        case States::AwaitResponse:
            if (elapsed < senderResponseMs)
                return Event::None;
            break;
        case States::AwaitPowerReady:
            if (elapsed < (inEpr() ? 1000u : transitionTimeoutMs))
                return Event::None;
            break;
        case States::AwaitCapabilities:
            if (elapsed < capabilitiesTimeoutMs) return Event::None;
            // MCU kann bei bereits versorgtem Port starten: Partnerprotokoll synchronisieren.
            // Soft Reset behaelt VBUS bei und fordert die Source zum Neu-Anbieten auf.
            diagnostic.timeoutState = uint32_t(negotiation.S);
            transmitId = 0; lastReceivedId = 8;
            start(softReset, 0, 0);
            return Event::Timeout;
    }
    diagnostic.timeoutState = uint32_t(negotiation.S);
    if (epr.step != EprStep::Spr || pending.position || cable.step != CableStep::Idle)
        hardReset();
    else
        negotiation.enter(States::Idle, now);
    return Event::Timeout;
}
} // namespace

uint32_t voltageLimit() { return maxMv; }

void setup(uint32_t maxMillivolts) {
    maxMv = maxMillivolts >= 5000 && maxMillivolts <= 48000 ? maxMillivolts : 5000;
    diagnostic = {};
    candidateCC = 0;
    __atomic_store_n(&attachedCC, 0u, __ATOMIC_RELAXED);
    clearLink();
    UCPD::enableClock();
    startup = Startup::Starting;
}


CableStatus cableStatus() {
    return cable.status;
}

const CableIdentity &cableIdentity() {
    return cable.identity;
}

bool discoverCable(VconnSupply supply) {
    if (cable.step != CableStep::Idle)
        return false;
    if (!available()) {
        cable.status = CableStatus::Busy;
        return false;
    }
    if (epr.step != EprStep::Spr || !active.position || active.pps || active.mv != 5000 || pdRevision < 2) {
        cable.status = CableStatus::NeedFixed5V;
        return false;
    }
    cable.identity.count = 0;
    if (!supply.set || !supply.ready) {
        cable.status = CableStatus::NoSupply;
        return false;
    }
    cable.supply   = supply;
    cable.txId     = 0;
    cable.rxId     = 8;
    cable.revision = pdRevision;
    cableStep(CableStep::Swap, CableStatus::Swap);
    start(vconnSwap, 0, 0);
    return true;
}

uint32_t activeCC() {
    return __atomic_load_n(&attachedCC, __ATOMIC_RELAXED);
}

Error lastError() {
    return error;
}

uint32_t count() {
    return __atomic_load_n(&profileCount, __ATOMIC_RELAXED);
}

Contract contract() {
    const uint32_t word = __atomic_load_n(&confirmedMode, __ATOMIC_RELAXED);
    return {(word >> 26) & 15u, word & 0xffffu, ((word >> 16) & 0x3ffu) * 10u, (word >> 31) != 0, (word & (1u << 30)) != 0};
}

EprSupport sourceEprSupport() {
    const Profile first = profile(1);
    if (first.kind != Kind::Fixed || first.minMv != 5000)
        return EprSupport::Unknown;
    // USB PD 3.1, Fixed Supply Source PDO: B23 is EPR Mode Capable.
    constexpr uint32_t eprModeCapable = 1u << 23;
    return first.raw & eprModeCapable ? EprSupport::Supported : EprSupport::NotAdvertised;
}

Profile profile(uint32_t position) {
    if (!position || position > maxProfiles)
        return {Kind::Other, 0, 0, 0, 0};
    const uint32_t p = __atomic_load_n(&sourcePdos[position - 1], __ATOMIC_RELAXED);
    if (!p) return {Kind::Other, 0, 0, 0, 0};
    switch (p >> 30) {
        case 0: {
            uint32_t mv = ((p >> 10) & 1023) * 50;
            return {Kind::Fixed, mv, mv, (p & 1023) * 10, p};
        }
        case 1:
            return {Kind::Battery, ((p >> 10) & 1023) * 50, ((p >> 20) & 1023) * 50, 0, p};
        case 2:
            return {Kind::Variable, ((p >> 10) & 1023) * 50, ((p >> 20) & 1023) * 50, (p & 1023) * 10,
                    p};
        default:
            if (((p >> 28) & 3) == 0)
                return {Kind::PPS, ((p >> 8) & 255) * 100, ((p >> 17) & 255) * 100, (p & 127) * 50, p};
            if (position > 7 && (p >> 28) == 13) {
                const uint32_t minMv = ((p >> 8) & 255) * 100;
                const uint32_t maxMv = ((p >> 17) & 511) * 100;
                const uint32_t microwatts = (p & 255) * 1000000;
                if (minMv >= 15000 && minMv <= maxMv && maxMv <= 48000 && microwatts) {
                    const uint32_t ma = (microwatts / minMv / 50) * 50;
                    return {Kind::AVS, minMv, maxMv, ma < 5000 ? ma : 5000, p};
                }
            }
            return {Kind::Other, 0, 0, 0, p};
    }
}

bool requestFixed(uint32_t position, uint32_t ma) {
    if (!validPosition(position))
        return false;
    const Profile p = profile(position);
    if (p.kind != Kind::Fixed)
        return fail(Error::ProfileType);
    if (p.minMv < 5000 || p.maxMv > maxMv ||
        (position <= 7 ? p.maxMv > 20000 : (!inEpr() || !eprVoltage(p.maxMv))))
        return fail(Error::Voltage);
    if (!ma || ma % 10 || ma > p.maxMa || ma > sinkLimitMa)
        return fail(Error::Current);
    // Festspannungs-RDO: Betriebsstrom und Maximalstrom in Einheiten von 10 mA.
    pending = {position, p.maxMv, ma, false, false};
    uint32_t rdo = (position << 28) | noUsbSuspend | ((ma / 10) << 10) | (ma / 10);
    if (maxMv >= 28000 && pdRevision >= 2) rdo |= eprCapable;
    if (inEpr()) start(eprRequest, 2, rdo, p.raw);
    else start(request, 1, rdo);
    return true;
}

bool requestPPS(uint32_t position, uint32_t mv, uint32_t ma) {
    if (!validPosition(position))
        return false;
    const Profile p = profile(position);
    if (p.kind != Kind::PPS || pdRevision < 2)
        return fail(Error::ProfileType);
    if (position > 7 || mv > maxMv || mv < 3300 || mv > 21000 || mv < p.minMv || mv > p.maxMv || mv % 20)
        return fail(Error::Voltage);
    if (!ma || ma % 50 || ma > p.maxMa || ma > sinkLimitMa)
        return fail(Error::Current);
    // PPS-RDO: Spannung in Einheiten von 20 mV, Strom in Einheiten von 50 mA.
    pending = {position, mv, ma, true, false};
    uint32_t rdo = (position << 28) | noUsbSuspend | ((mv / 20) << 9) | (ma / 50);
    if (maxMv >= 28000) rdo |= eprCapable;
    if (inEpr()) start(eprRequest, 2, rdo, p.raw);
    else start(request, 1, rdo);
    return true;
}

bool requestProfile(uint32_t position, uint32_t mv, uint32_t ma) {
    if (!validPosition(position)) return false;
    const Profile p = profile(position);
    if (p.kind == Kind::Fixed)
        return mv == p.minMv ? requestFixed(position, ma) : fail(Error::Voltage);
    if (p.kind == Kind::PPS) return requestPPS(position, mv, ma);
    if (p.kind != Kind::AVS || !inEpr()) return fail(Error::ProfileType);
    if (mv < p.minMv || mv > p.maxMv || mv > maxMv || mv % 100) return fail(Error::Voltage);
    if (!ma || ma % 50 || ma > sinkLimitMa || mv * ma > (p.raw & 255) * 1000000u)
        return fail(Error::Current);
    pending = {position, mv, ma, false, true};
    const uint32_t rdo = (position << 28) | noUsbSuspend | eprCapable | ((mv / 25) << 9) | (ma / 50);
    start(eprRequest, 2, rdo, p.raw);
    return true;
}

namespace {
bool selectVoltage(Kind kind, uint32_t mv, uint32_t ma) {
    if (!available())
        return false;
    if (!ma || ma > sinkLimitMa || ma % (kind == Kind::PPS ? 50 : 10))
        return fail(Error::Current);
    if (kind == Kind::PPS && (mv < 3300 || mv > 21000 || mv % 20))
        return fail(Error::Voltage);
    if (mv > maxMv || (kind == Kind::Fixed && (mv < 5000 || (mv > 20000 && !eprVoltage(mv)))))
        return fail(Error::Voltage);
    if (kind == Kind::Fixed && mv > 20000 && epr.step == EprStep::Spr) {
        if (!active.position || pdRevision < 2 || sourceEprSupport() != EprSupport::Supported)
            return fail(Error::ProfileType);
        epr.targetMv = mv; epr.targetMa = ma;
        enterEpr(mv, ma);
        return true;
    }
    Error reason = Error::ProfileType;
    for (uint32_t i = 1; i <= profileCount; ++i) {
        const Profile p = profile(i);
        if (p.kind != kind)
            continue;
        if (reason == Error::ProfileType)
            reason = Error::Voltage;
        if (mv < p.minMv || mv > p.maxMv)
            continue;
        if (ma > p.maxMa) {
            reason = Error::Current;
            continue;
        }
        if (kind == Kind::Fixed)
            return requestFixed(i, ma);
        return requestPPS(i, mv, ma);
    }
    return fail(reason);
}
} // namespace

bool setFixed(uint32_t mv, uint32_t ma) {
    return selectVoltage(Kind::Fixed, mv, ma);
}

bool setPPS(uint32_t mv, uint32_t ma) {
    return selectVoltage(Kind::PPS, mv, ma);
}

bool refresh() {
    if (!available())
        return false;
    lastQueryMs = nowMs;
    if (inEpr()) start(extControl, 1, 0x00018002u); // EPR_Get_Source_Cap
    else if (active.position && maxMv >= 28000 && pdRevision >= 2 && sourceEprSupport() == EprSupport::Supported) {
        epr.keepModeList = true;
        enterEpr(active.mv, active.ma);
    } else start(getCaps, 0, 0);
    return true;
}

Event compute(uint32_t now) {
    nowMs = now;
    diagnostic.cc = attachedCC; diagnostic.state = uint32_t(negotiation.S);
#ifndef USBPD_LL_SIMULATED_PHY
    diagnostic.sr = UCPD1->SR; diagnostic.cr = UCPD1->CR; diagnostic.cfg1 = UCPD1->CFG1;
#endif
    switch (startup) {
        case Startup::Starting:
            clockStartedMs = now;
            startup        = Startup::AwaitClock;
            [[fallthrough]];
        case Startup::AwaitClock:
            if (UCPD::clockReady()) {
                UCPD::configure();
                startup = Startup::Running;
                break;
            }
            if (now - clockStartedMs >= clockTimeoutMs) {
                startup = Startup::Fault;
                return Event::ClockFault;
            }
            return Event::None;
        case Startup::Running:
            break;
        default:
            return Event::None;
    }

    // Anschluss und Orientierung entprellen, bevor der Empfänger umgeschaltet wird.
    const uint32_t detected = UCPD::detectCC();
    // Unsigned-Differenzen bleiben beim Überlauf des Millisekundentakts gültig.
    if (candidateCC != detected) {
        candidateCC = detected;
        ccChangedMs = now;
    }
    if (cable.powered && detected != attachedCC) {
        hardReset();
        return Event::Reset;
    }
    if (attachedCC != candidateCC &&
        now - ccChangedMs >= (attachedCC ? detachDebounceMs : attachDebounceMs)) {
        UCPD::selectCC(candidateCC);
        clearLink();
        __atomic_store_n(&attachedCC, candidateCC, __ATOMIC_RELAXED);
        if (!attachedCC)
            return Event::Detached;
        return Event::Attached;
    }
    if (!attachedCC)
        return Event::None;
    if (cable.powered && cable.step != CableStep::Ramp && !cable.supply.ready()) {
        hardReset();
        return Event::Reset;
    }
    if (transmission != Transmission::Idle) {
        const auto result = UCPD::serviceTx();
        if (result == UCPD::TxResult::Busy) {
            if (now - txStartedMs < 3)
                return Event::None;
            hardReset();
            return Event::Timeout;
        }
        const auto completed = transmission;
        transmission         = Transmission::Idle;
        if (completed == Transmission::GoodCRC) {
            if (result == UCPD::TxResult::Sent)
                return handleAcknowledgedFrame();
            // Die Quelle wiederholt das unbestätigte Paket mit derselben ID.
            return Event::None;
        }
        negotiation.enter(States::AwaitGoodCRC, now);
    }

    // Ein vollständiges RX-Telegramm hat Vorrang vor zeitgesteuerten Folgeaktionen.
    switch (UCPD::read(frame)) {
        case UCPD::Rx::HardReset:
            clearLink();
            return Event::Reset;
        case UCPD::Rx::Message:
            return receive();
        case UCPD::Rx::Receiving:
            return Event::None;
        default:
            break;
    }
    if (cable.step != CableStep::Idle && negotiation.S != States::AwaitGoodCRC)
        return serviceCable(now);
    return serviceNegotiation(now);
}

bool transportBusy() {
#ifndef USBPD_LL_SIMULATED_PHY
    if (startup == Startup::Running && (UCPD::used || (UCPD1->SR & (UCPD_SR_RXNE | UCPD_SR_RXMSGEND)))) return true;
#endif
    return transmission != Transmission::Idle;
}

} // namespace USBPD_LL
