#pragma once

#include "Clock.hpp"
#include "DO.hpp"
#include "PWM.hpp"

class STM32G431CBU {
public:
  ::Clock Clock;
  ::DO DO;
  PwmDriver PWM;
};

extern STM32G431CBU uC;
