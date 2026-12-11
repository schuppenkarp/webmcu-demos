#include "UART.hpp"

namespace {
struct UARTClock {
  volatile uint32_t* enableRegister;
  uint32_t enableMask;
  uint32_t sourceMask;
};

UARTClock clockInfo(USART_TypeDef* uart) {
  if (uart == USART1)
    return {&RCC->APB2ENR, RCC_APB2ENR_USART1EN, RCC_CCIPR_USART1SEL};
  if (uart == USART2)
    return {&RCC->APB1ENR1, RCC_APB1ENR1_USART2EN, RCC_CCIPR_USART2SEL};
  if (uart == USART3)
    return {&RCC->APB1ENR1, RCC_APB1ENR1_USART3EN, RCC_CCIPR_USART3SEL};
  if (uart == UART4)
    return {&RCC->APB1ENR1, RCC_APB1ENR1_UART4EN, RCC_CCIPR_UART4SEL};
  if (uart == LPUART1)
    return {&RCC->APB1ENR2, RCC_APB1ENR2_LPUART1EN, RCC_CCIPR_LPUART1SEL};
  return {nullptr, 0, 0};
}

bool clockEnabled(USART_TypeDef* uart) {
  UARTClock clock = clockInfo(uart);
  return clock.enableRegister && (*clock.enableRegister & clock.enableMask);
}

struct PinMapping {
  uintptr_t base;
  bool transmit;
  uint32_t port, pin, af;
};

  // Valid pin/AF combinations from STM32CubeMX STM32G43x_gpio_v1_0.
  // clang-format off
  constexpr PinMapping pinMappings[] = {
    {LPUART1_BASE, false, 0, 3, 12},
    {LPUART1_BASE, false, 1, 10, 8},
    {LPUART1_BASE, true, 0, 2, 12},
    {LPUART1_BASE, true, 1, 11, 8},
    {UART4_BASE, false, 2, 11, 5},
    {UART4_BASE, true, 2, 10, 5},
    {USART1_BASE, false, 0, 10, 7},
    {USART1_BASE, false, 1, 7, 7},
    {USART1_BASE, true, 0, 9, 7},
    {USART1_BASE, true, 1, 6, 7},
    {USART1_BASE, true, 2, 4, 7},
    {USART2_BASE, false, 0, 3, 7},
    {USART2_BASE, false, 0, 15, 7},
    {USART2_BASE, false, 1, 4, 7},
    {USART2_BASE, true, 0, 2, 7},
    {USART2_BASE, true, 0, 14, 7},
    {USART2_BASE, true, 1, 3, 7},
    {USART3_BASE, false, 1, 8, 7},
    {USART3_BASE, false, 1, 11, 7},
    {USART3_BASE, false, 2, 11, 7},
    {USART3_BASE, true, 1, 9, 7},
    {USART3_BASE, true, 1, 10, 7},
    {USART3_BASE, true, 2, 10, 7},
  };
// clang-format on

constexpr int alternateFunction(uintptr_t base, DIO_Pin pin, bool transmit) {
  for (const auto& mapping : pinMappings) {
    if (mapping.base == base && mapping.transmit == transmit &&
        mapping.port == uint32_t(pin.port.number) && mapping.pin == uint32_t(pin.pinNumber))
      return mapping.af;
  }
  return -1;
}

} // namespace

bool UART::set(USART_TypeDef* uart,
               uint32_t clockHz,
               uint32_t baud,
               DIO_Pin tx,
               DIO_Pin rx,
               PinRouting routing) {
  if (routing != Auto && routing != Normal && routing != Swap)
    return false;

  uintptr_t base = reinterpret_cast<uintptr_t>(uart);
  int txAF = alternateFunction(base, tx, true);
  int rxAF = alternateFunction(base, rx, false);

  // Tx/Rx describe the physical pins. Infer hardware swap from their AF roles.
  if (routing == Auto)
    routing = txAF >= 0 && rxAF >= 0 ? Normal : Swap;
  if (routing == Swap) {
    txAF = alternateFunction(base, tx, false);
    rxAF = alternateFunction(base, rx, true);
  }
  if (txAF < 0 || rxAF < 0 || !clockHz || !baud)
    return false;

  uint64_t divisor = (uint64_t(clockHz) * (uart == LPUART1 ? 256u : 1u) + baud / 2u) / baud;
  if (uart == LPUART1) {
    if (divisor < 0x300 || divisor > 0xfffff)
      return false;
  } else {
    if (divisor < 16 || divisor > 0xffff)
      return false;
  }

  UARTClock clock = clockInfo(uart);
  *clock.enableRegister |= clock.enableMask;
  (void)*clock.enableRegister;

  uart->CR1 = 0;
  uart->CR2 = routing == Swap ? USART_CR2_SWAP : 0;
  uart->CR3 = 0;
  RCC->CCIPR &= ~clock.sourceMask; // Use the supplied APB clock, not an old alternate source.
  uart->PRESC = 0;
  uart->BRR = uint32_t(divisor);
  // Configure both GPIOs directly; only clock activation is shared.
  const DIO_Pin pins[] = {tx, rx};
  const uint32_t functions[] = {uint32_t(txAF), uint32_t(rxAF)};
  for (unsigned i = 0; i < 2; ++i) {
    DIO_Pin pin = pins[i];
    pin.port.enableClock();
    GPIO_TypeDef* gpio = pin.port.regs();
    uint32_t shift = 2u * pin.pinNumber;
    uint32_t afShift = 4u * (pin.pinNumber % 8u);
    gpio->AFR[pin.pinNumber / 8u] =
        (gpio->AFR[pin.pinNumber / 8u] & ~(15u << afShift)) | (functions[i] << afShift);
    gpio->OTYPER &= ~(1u << pin.pinNumber); // UART uses push-pull.
    gpio->OSPEEDR = (gpio->OSPEEDR & ~(3u << shift)) | (3u << shift);
    gpio->MODER = (gpio->MODER & ~(3u << shift)) | (2u << shift);
    (void)gpio->MODER;
  }
  uart->ICR = USART_ICR_PECF | USART_ICR_FECF | USART_ICR_NECF | USART_ICR_ORECF | USART_ICR_IDLECF;
  uart->CR1 = USART_CR1_FIFOEN | USART_CR1_UE | USART_CR1_TE | USART_CR1_RE;
  return true;
}

bool UART::start(USART_TypeDef* uart) {
  if (!clockEnabled(uart))
    return false;
  uart->CR1 |= USART_CR1_UE | USART_CR1_TE | USART_CR1_RE;
  return true;
}

void UART::stop(USART_TypeDef* uart) {
  if (clockEnabled(uart))
    uart->CR1 &= ~USART_CR1_UE;
}

bool UART::read(USART_TypeDef* uart, char& character) {
  if (!clockEnabled(uart) || !(uart->CR1 & USART_CR1_UE) || !(uart->CR1 & USART_CR1_RE))
    return false;

  uint32_t status = uart->ISR;
  uint32_t errors = USART_ISR_PE | USART_ISR_FE | USART_ISR_NE | USART_ISR_ORE;
  if (status & errors)
    uart->ICR = status & errors;
  if (!(status & USART_ISR_RXNE_RXFNE))
    return false;

  character = char(uart->RDR);
  return true;
}

bool UART::txReady(USART_TypeDef* uart) {
  return clockEnabled(uart) && (uart->CR1 & USART_CR1_UE) && (uart->CR1 & USART_CR1_TE) &&
         (uart->ISR & USART_ISR_TXE_TXFNF);
}

bool UART::write(USART_TypeDef* uart, char character) {
  if (!txReady(uart))
    return false;
  uart->TDR = uint8_t(character);
  return true;
}

bool UART::busy(USART_TypeDef* uart) {
  return clockEnabled(uart) && (uart->CR1 & USART_CR1_UE) && !(uart->ISR & USART_ISR_TC);
}
