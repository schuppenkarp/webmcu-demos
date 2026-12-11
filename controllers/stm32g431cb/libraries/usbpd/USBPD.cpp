#include "USBPD.hpp"

// status veroeffentlicht den Auftrag. Task2 kann Task1 jederzeit unterbrechen.
namespace {
template <typename T> T loadControl(const T& field) {
  static_assert(__atomic_always_lock_free(sizeof(T), nullptr), "Lock-free access required");
  T value;
  __atomic_load(&field, &value, __ATOMIC_ACQUIRE);
  return value;
}
template <typename T> void storeControl(T& field, T value) {
  static_assert(__atomic_always_lock_free(sizeof(T), nullptr), "Lock-free access required");
  __atomic_store(&field, &value, __ATOMIC_RELEASE);
}
}

bool USBPD::set() { return set(21000); }

bool USBPD::set(uint32_t maxMillivolts) {
  if (maxMillivolts < 5000 || maxMillivolts > 48000) return false;
  milliseconds = 0; remainderMs = 0;
  event = Event::None; actual = {}; modeCount = 0; status = Status::Detached;
  for (auto& entry : modes) entry = {Kind::Other, 0, 0, 0, 0};
  linkGeneration = 0; lastError = Error::None; USBPD_LL::setup(maxMillivolts); initialized = true;
  return true;
}

USBPD::Error USBPD::error() const { return loadControl(lastError); }

uint32_t USBPD::getModeRevision() const { return loadControl(modeRevision); }

bool USBPD::getModes() { return queue(Command::Modes, 0, 0, Fixed); }

bool USBPD::setMode(uint32_t mv, uint32_t ma, Mode mode) {
  if (mv > USBPD_LL::voltageLimit()) { storeControl(lastError, Error::Voltage); return false; }
  if (mode != Fixed && mode != PPS) { storeControl(lastError, Error::ProfileType); return false; }
  return queue(Command::Mode, mv, ma, mode);
}

bool USBPD::setMode(uint32_t position, uint32_t mv, uint32_t ma) {
  if (mv > USBPD_LL::voltageLimit()) { storeControl(lastError, Error::Voltage); return false; }
  return queue(Command::Profile, mv, ma, Fixed, position);
}

bool USBPD::queue(Command command, uint32_t mv, uint32_t ma, Mode mode, uint32_t position) {
  uint32_t generation = loadControl(linkGeneration);
  Status previous = loadControl(status);
  if (!initialized || !isConnected()) { storeControl(lastError, Error::Detached); return false; }
  if (previous == Status::Queued || previous == Status::Querying || previous == Status::Requesting) {
    storeControl(lastError, Error::Busy); return false;
  }

  requestedCommand = command; requestedMv = mv; requestedMa = ma; requestedMode = mode;
  requestedPosition = position;
  if (command == Command::Profile) {
    requestedPdo = getMode(position).raw;
    if (!requestedPdo) { storeControl(lastError, Error::Position); return false; }
  }
  requestedGeneration = generation;
  storeControl(lastError, Error::None);
  // Erst der fertige Auftrag wird sichtbar. Ein inzwischen geaenderter Portstatus hat Vorrang.
  Status queued = Status::Queued;
  if (__atomic_compare_exchange(&status, &previous, &queued, false, __ATOMIC_RELEASE, __ATOMIC_RELAXED)) return true;
  storeControl(lastError, isConnected() ? Error::Busy : Error::Detached);
  return false;
}

USBPD::Event USBPD::cyclic(float dt) {
  if (!initialized || !(dt >= 0) || dt > 1.0f) return Event::None;
  // Task liefert Sekunden. Rest behalten, damit 20-us-Aufrufe nicht verloren gehen.
  remainderMs += dt * 1000.0f;
  uint32_t wholeMs = uint32_t(remainderMs);
  milliseconds += wholeMs; remainderMs -= float(wholeMs);
  Event next = USBPD_LL::compute(milliseconds);
  diagnostic = USBPD_LL::diagnostic;
  actual = getMode();
  uint32_t count = getModeCount();
  if (next == Event::Capabilities || count != modeCount) {
    modeCount = count;
    for (uint32_t i = 0; i < USBPD_LL::maxProfiles; ++i) modes[i] = getMode(i + 1);
    storeControl(modeRevision, modeRevision + 1);
  }
  if (next != Event::None) event = next;

  Status previous = loadControl(status);
  Status state = previous;
  switch (next) {
    case Event::Attached:     state = Status::Idle;      break;
    case Event::Capabilities: state = Status::Requesting; break;
    case Event::Ready:        state = Status::Ready;     break;
    case Event::Rejected:     state = Status::Rejected;  break;
    case Event::Timeout:      state = Status::Timeout;   break;
    case Event::ClockFault:   state = Status::ClockFault; break;
    case Event::Detached:     state = Status::Detached;  break;
    case Event::Reset:        state = Status::Idle;      break;
    default: break;
  }
  if (next == Event::Attached || next == Event::Detached || next == Event::Reset || next == Event::ClockFault)
    storeControl(linkGeneration, loadControl(linkGeneration) + 1u);

  if (previous == Status::Queued) {
    if (requestedGeneration != loadControl(linkGeneration)) {
      // Ein Auftrag des alten Anschlusses darf die neue Quelle nicht umschalten.
      storeControl(lastError, isConnected() ? Error::Busy : Error::Detached);
      if (state == Status::Queued) state = isConnected() ? Status::Idle : Status::Detached;
    } else {
      bool query = requestedCommand == Command::Modes;
      const bool stale = requestedCommand == Command::Profile && getMode(requestedPosition).raw != requestedPdo;
      bool ok = false;
      if (query) ok = USBPD_LL::refresh();
      else if (requestedCommand == Command::Profile) {
        if (!stale) ok = USBPD_LL::requestProfile(requestedPosition, requestedMv, requestedMa);
      } else if (requestedMode == Fixed) ok = USBPD_LL::setFixed(requestedMv, requestedMa);
      else ok = USBPD_LL::setPPS(requestedMv, requestedMa);
      Error result = stale ? Error::Position : ok ? Error::None : USBPD_LL::lastError();
      if (result == Error::Busy) state = Status::Queued;
      else {
        storeControl(lastError, result);
        state = ok ? (query ? Status::Querying : Status::Requesting) : Status::Rejected;
      }
    }
  }
  if (state != previous) storeControl(status, state);
  return next;
}
