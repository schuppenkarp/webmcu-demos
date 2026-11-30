#pragma once
#include "stm32g431xx.h"
#include "DIO.hpp"

class UART {
public:
  enum PinRouting { Auto, Normal, Swap };

  bool set(USART_TypeDef* uart,
           uint32_t clockHz,
           uint32_t baud,
           DIO_Pin tx,
           DIO_Pin rx,
           PinRouting routing = Auto);
  bool start(USART_TypeDef* uart);
  void stop(USART_TypeDef* uart);
  bool read(USART_TypeDef* uart, char& character);
  bool write(USART_TypeDef* uart, char character);
  bool txReady(USART_TypeDef* uart);
  bool busy(USART_TypeDef* uart);

  // Bounded FIFO polling: at most eight bytes per direction and call.
  // Buffer types are hardware-independent and supplied by the caller.
  template <class Buffer> uint32_t read(USART_TypeDef* uart, Buffer& buffer) {
    uint32_t count = 0;
    char character;
    while (count < 8 && buffer.GetFree() && read(uart, character)) {
      buffer.push(character);
      ++count;
    }
    return count;
  }

  template <class Buffer> uint32_t write(USART_TypeDef* uart, Buffer& buffer) {
    uint32_t count = 0;
    char character;
    while (count < 8 && txReady(uart) && buffer.pop(&character)) {
      write(uart, character);
      ++count;
    }
    return count;
  }
};
