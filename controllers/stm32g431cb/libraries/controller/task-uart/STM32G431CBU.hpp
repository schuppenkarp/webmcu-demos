#pragma once

#include "Clock.hpp"
#include "DO.hpp"
#include "DI.hpp"
#include "timer/Task.hpp"
#include "UART.hpp"

class STM32G431CBU {
public:
  ::Clock Clock;
  ::DO DO;
  ::DI DI;
  ::Task Task;
  ::UART UART;
};

extern STM32G431CBU uC;
