#include "CAN.hpp"

namespace {
// RM0440: feste G431-Aufteilung, 3 Elemente je RX-FIFO und TX-FIFO.
constexpr uint32_t RxWord = 44, TxWord = 158, ElementWords = 18, RamWords = 212;
constexpr uint32_t Extended = 1u << 30, Remote = 1u << 29, FD = 1u << 21;
volatile uint32_t* const ram = (volatile uint32_t*)SRAMCAN_BASE;

// Hardware-Helfer: Registerzugriff, Pins und Bit-Timing.
bool validPin(DIO_Pin pin, bool tx) {
  return (pin.port.portAddress == GPIOA_BASE && pin.port.number == 0 && pin.pinNumber == (tx ? 12u : 11u)) ||
         (pin.port.portAddress == GPIOB_BASE && pin.port.number == 1 && pin.pinNumber == (tx ? 9u : 8u));
}
void configurePin(DIO_Pin pin) {
  pin.port.enableClock();
  GPIO_TypeDef* gpio = pin.port.regs();
  uint32_t shift = pin.pinNumber * 2, afShift = (pin.pinNumber % 8) * 4;
  gpio->AFR[pin.pinNumber / 8] = (gpio->AFR[pin.pinNumber / 8] & ~(15u << afShift)) | (9u << afShift);
  gpio->OTYPER  &= ~(1u << pin.pinNumber);
  gpio->PUPDR   &= ~(3u << shift);
  gpio->OSPEEDR  = (gpio->OSPEEDR & ~(3u << shift)) | (3u << shift);
  gpio->MODER    = (gpio->MODER & ~(3u << shift)) | (2u << shift);
  (void)gpio->MODER;
}
bool timing(uint32_t hz, uint32_t baud, uint32_t sample, CAN::Settings& result) {
  if (!hz || hz > 170000000 || !baud || baud > 1000000 || hz % baud || sample < 500 || sample > 950) return false;
  uint32_t clocks = hz / baud, bestError = 0xffffffffu, bestTq = 1;
  for (uint32_t prescaler = 1; prescaler <= 512; ++prescaler) {
    if (clocks % prescaler) continue;
    uint32_t tq = clocks / prescaler;
    if (tq < 4 || tq > 385) continue;
    for (uint32_t seg2 = 1; seg2 <= 128 && seg2 + 1 < tq; ++seg2) {
      uint32_t seg1 = tq - seg2 - 1;
      if (seg1 > 256) continue;
      int32_t difference = int32_t((tq - seg2) * 1000) - int32_t(sample * tq);
      uint32_t error = uint32_t(difference < 0 ? -difference : difference);
      if (uint64_t(error) * bestTq >= uint64_t(bestError) * tq) continue;
      bestError = error; bestTq = tq;
      result.prescaler = prescaler; result.segment1 = seg1; result.segment2 = seg2;
      result.sjw = seg2 < 4 ? seg2 : 4;
      result.samplePermille = ((1 + seg1) * 1000 + tq / 2) / tq;
    }
  }
  result.clockHz = hz; result.baud = baud;
  return result.prescaler != 0;
}
}

// -----------------------------------------------------------------------------
// Konfiguration
// -----------------------------------------------------------------------------
bool CAN::set(uint32_t clockHz, uint32_t baud, DIO_Pin tx, DIO_Pin rx,
              uint32_t samplePermille, IdMode ids, BusMode mode, OwnReception receiveOwn) {
  Settings next{};
  if (!validPin(tx, true) || !validPin(rx, false) || ids > Both || mode > ExternalLoopback || receiveOwn > ReceiveOwn ||
      !timing(clockHz, baud, samplePermille, next)) return false;
  next.ids = ids; next.mode = mode; next.receiveOwn = receiveOwn == ReceiveOwn || mode != Normal;
  configured = false;
  settings = next; status = {}; pendingEcho = pendingTx = 0; echoRead = 0;
  ticks = 0; lastCounter = 0; cachedRx = 0;
  configurePin(tx); configurePin(rx);
  RCC->APB1ENR1 |= RCC_APB1ENR1_FDCANEN;
  (void)RCC->APB1ENR1;
  RCC->CCIPR = (RCC->CCIPR & ~RCC_CCIPR_FDCANSEL) | RCC_CCIPR_FDCANSEL_1; // PCLK1.
  RCC->APB1RSTR1 |= RCC_APB1RSTR1_FDCANRST;
  RCC->APB1RSTR1 &= ~RCC_APB1RSTR1_FDCANRST;
  FDCAN1->CCCR &= ~FDCAN_CCCR_CSR;
  status.state = Waking;
  return true; // Konfiguration angenommen, Hardware wird beim Polling bereit.
}

void CAN::advanceStartup() {
  // Jeder Aufruf prueft nur den aktuellen Zustand, niemals auf Hardware warten.
  switch (status.state) {
    case Waking:
      if (FDCAN1->CCCR & FDCAN_CCCR_CSA) return;
      FDCAN1->CCCR |= FDCAN_CCCR_INIT;
      status.state = EnteringInit;
      return;
    case EnteringInit:
      if (!(FDCAN1->CCCR & FDCAN_CCCR_INIT)) return;
      FDCAN1->CCCR |= FDCAN_CCCR_CCE;
      status.state = Configuring;
      return;
    case Configuring:
      if (!(FDCAN1->CCCR & FDCAN_CCCR_CCE)) return;
      configureHardware();
      status.state = Starting;
      return;
    case Starting:
      if (FDCAN1->CCCR & FDCAN_CCCR_INIT) return;
      configured = true;
      status.state = Ready;
      return;
    default: return;
  }
}

void CAN::configureHardware() {
  const Settings& next = settings;
  BusMode mode = settings.mode;
  IdMode ids = settings.ids;
  FDCAN_CONFIG->CKDIV = 0; // No kernel-clock divider.
  FDCAN1->CCCR = FDCAN_CCCR_INIT | FDCAN_CCCR_CCE |
      (mode != Normal ? FDCAN_CCCR_TEST : 0) | (mode == InternalLoopback ? FDCAN_CCCR_MON : 0);
  if (mode != Normal) FDCAN1->TEST = FDCAN_TEST_LBCK;
  FDCAN1->NBTP = ((next.prescaler - 1) << FDCAN_NBTP_NBRP_Pos) |
                ((next.segment1 - 1) << FDCAN_NBTP_NTSEG1_Pos) |
                ((next.segment2 - 1) << FDCAN_NBTP_NTSEG2_Pos) |
                ((next.sjw - 1) << FDCAN_NBTP_NSJW_Pos);
  // Zero individual filters: admit selected ID formats to FIFO0, reject the other format.
  // Remote-Frames fuer beide ID-Formate bereits in der Hardware verwerfen.
  FDCAN1->RXGFC = FDCAN_RXGFC_RRFE | FDCAN_RXGFC_RRFS |
                 (ids == StdID ? (2u << FDCAN_RXGFC_ANFE_Pos) : 0) |
                 (ids == ExtID ? (2u << FDCAN_RXGFC_ANFS_Pos) : 0);
  FDCAN1->TSCC = 1u; // Internal timestamp, TCP=0: one nominal bit time.
  FDCAN1->TSCV = 0;
  FDCAN1->XIDAM = 0x1fffffffu;
  FDCAN1->TXBC = 0; // All three TX buffers as ordered FIFO, no TX event FIFO needed.
  FDCAN1->IE = 0; FDCAN1->ILE = 0; FDCAN1->TXBTIE = 0; FDCAN1->TXBCIE = 0;
  FDCAN1->IR = 0x3fffffffu;
  for (uint32_t i = 0; i < RamWords; ++i) ram[i] = 0;
  __DSB();
  FDCAN1->CCCR &= ~FDCAN_CCCR_INIT;

}

// -----------------------------------------------------------------------------
// Senden: Validierung, Hardware-FIFO und lokales Echo
// -----------------------------------------------------------------------------
bool CAN::valid(const Message& m) const {
  return m.length <= 8 && m.id <= (m.extended ? 0x1fffffffu : 0x7ffu) &&
         (settings.ids == Both || (m.extended ? settings.ids == ExtID : settings.ids == StdID));
}
bool CAN::txReady() const {
  if (!configured || (FDCAN1->CCCR & FDCAN_CCCR_INIT) || (FDCAN1->PSR & FDCAN_PSR_BO)) return false;
  uint32_t state = FDCAN1->TXFQS;
  uint32_t index = (state & FDCAN_TXFQS_TFQPI) >> FDCAN_TXFQS_TFQPI_Pos;
  return !(state & FDCAN_TXFQS_TFQF) && index < 3 && !(pendingTx & (1u << index));
}
bool CAN::write(const Message& m) {
  pollStatus();
  if (!valid(m) || !txReady()) return false;
  sampleTime();
  uint32_t index = (FDCAN1->TXFQS & FDCAN_TXFQS_TFQPI) >> FDCAN_TXFQS_TFQPI_Pos;
  volatile uint32_t* slot = ram + TxWord + index * ElementWords;
  slot[0] = (m.extended ? m.id | Extended : m.id << 18);
  slot[1] = uint32_t(m.length) << 16; // Classic CAN, BRS/FDF/EFC disabled.
  for (uint32_t word = 0; word < 2; ++word) {
    uint32_t value = 0;
    for (uint32_t b = 0; b < 4; ++b) {
      uint32_t i = word * 4 + b;
      if (i < m.length) value |= uint32_t(m.data[i]) << (8 * b);
    }
    slot[2 + word] = value;
  }
  if (settings.mode == Normal && settings.receiveOwn) {
    if (!pendingEcho) echoRead = index;
    echoes[index] = m; echoes[index].own = true;
    echoes[index].event = LocalEcho; echoes[index].ack = false;
    echoes[index].transmission = ++nextTransmission;
    echoes[index].timestampUs = microseconds(ticks); echoes[index].timestampValid = true;
    pendingEcho |= 1u << index; pendingTx |= 1u << index;
  }
  __DMB();
  FDCAN1->TXBAR = 1u << index;
  ++status.txQueued;
  return true;
}
// -----------------------------------------------------------------------------
// Empfangen: Echo, TX-Bestaetigung und Hardware-RX
// -----------------------------------------------------------------------------
bool CAN::read(Message& m) {
  if (!configured) { advanceStartup(); return false; }
  if (!configured) return false;
  sampleTime(); cacheReceiveTimes();
  // Publish echo before confirmation, even if both become visible in the same poll.
  for (uint32_t offset = 0; offset < 3; ++offset) {
    uint32_t i = (echoRead + offset) % 3, bit = 1u << i;
    if (!(pendingEcho & bit)) continue;
    m = echoes[i]; pendingEcho &= ~bit; echoRead = (i + 1) % 3;
    ++status.ownFrames; return true;
  }
  // TXBAR clears the previous TXBTO for that slot in hardware. A pending request
  // must never inherit a stale confirmation from an earlier use of the slot.
  uint32_t complete = pendingTx & FDCAN1->TXBTO & ~FDCAN1->TXBRP;
  for (uint32_t i = 0; i < 3; ++i) {
    if (!(complete & (1u << i))) continue;
    m = echoes[i]; m.event = TxConfirmed; m.ack = true;
    pendingTx &= ~(1u << i);
    return true;
  }
  if (FDCAN1->CCCR & FDCAN_CCCR_INIT) return false;
  uint32_t state = FDCAN1->RXF0S;
  if (!(state & FDCAN_RXF0S_F0FL)) return false;
  uint32_t index = (state & FDCAN_RXF0S_F0GI) >> FDCAN_RXF0S_F0GI_Pos;
  if (index >= 3) return false;
  volatile uint32_t* slot = ram + RxWord + index * ElementWords;
  uint32_t r0 = slot[0], r1 = slot[1];
  if ((r0 & Remote) || (r1 & FD)) { cachedRx &= ~(1u << index); FDCAN1->RXF0A = index; ++status.unsupportedRx; return false; }
  m = {};
  m.extended = (r0 & Extended) != 0;
  m.id = m.extended ? r0 & 0x1fffffffu : (r0 >> 18) & 0x7ffu;
  uint32_t dlc = (r1 >> 16) & 15u;
  m.length = uint8_t(dlc > 8 ? 8 : dlc);
  m.own = settings.mode != Normal;
  m.timestampUs = rxTime[index]; m.timestampValid = rxTimeValid[index];
  cachedRx &= ~(1u << index);
  for (uint32_t i = 0; i < 8; ++i)
    if (i < m.length) m.data[i] = uint8_t(slot[2 + i / 4] >> (8 * (i % 4)));
  __DMB();
  FDCAN1->RXF0A = index;
  ++status.rxFrames;
  if (m.own) ++status.ownFrames;
  return true;
}
// Status und Bus-Off-Wiederanlauf.
void CAN::pollStatus() {
  if (!configured) { advanceStartup(); return; }
  sampleTime(); cacheReceiveTimes();
  status.protocol = FDCAN1->PSR; status.errorCounters = FDCAN1->ECR;
  status.busOff = (status.protocol & FDCAN_PSR_BO) != 0;
  if (FDCAN1->IR & FDCAN_IR_RF0L) { ++status.rxLost; FDCAN1->IR = FDCAN_IR_RF0L; }
}
bool CAN::recover() {
  if (!configured || !(FDCAN1->PSR & FDCAN_PSR_BO)) return false;
  FDCAN1->CCCR &= ~FDCAN_CCCR_INIT;
  return true;
}

// Gemeinsame CAN-Zeitbasis und Epochen wartender RX-Frames.
uint64_t CAN::microseconds(uint64_t value) const {
  return (value / settings.baud) * 1000000u + (value % settings.baud) * 1000000u / settings.baud;
}
void CAN::sampleTime() {
  uint16_t counter = uint16_t(FDCAN1->TSCV);
  ticks += uint16_t(counter - lastCounter);
  lastCounter = counter;
}
uint64_t CAN::nowUs() {
  if (!configured) return 0;
  sampleTime();
  return microseconds(ticks);
}
void CAN::cacheReceiveTimes() {
  // Capture the epoch even when the user's RX ring is full. A FIFO frame may
  // remain here through several counter wraps without losing its original time.
  uint32_t state = FDCAN1->RXF0S;
  uint32_t first = (state & FDCAN_RXF0S_F0GI) >> FDCAN_RXF0S_F0GI_Pos;
  uint32_t count = state & FDCAN_RXF0S_F0FL;
  if (first >= 3 || count > 3) return;
  for (uint32_t n = 0; n < count; ++n) {
    uint32_t i = (first + n) % 3, bit = 1u << i;
    if (cachedRx & bit) continue;
    uint16_t stamp = uint16_t(ram[RxWord + i * ElementWords + 1]);
    // Sample AFTER observing the occupied FIFO, so a newly arrived frame can
    // never look almost one full wrap old because it arrived after sampleTime().
    sampleTime();
    uint16_t age = uint16_t(lastCounter - stamp);
    rxTimeValid[i] = ticks >= age;
    rxTime[i] = rxTimeValid[i] ? microseconds(ticks - age) : 0;
    cachedRx |= bit;
  }
}
