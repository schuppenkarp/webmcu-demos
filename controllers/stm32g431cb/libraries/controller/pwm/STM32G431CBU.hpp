#pragma once

#include "Clock.hpp"
#include "DO.hpp"
#include "timer/PWM.hpp"
#include "timer/Task.hpp"

class STM32G431CBU {
public:
  ::Clock Clock;
  ::DO DO;
  PwmDriver PWM;
  ::Task Task;
};

extern STM32G431CBU uC;
