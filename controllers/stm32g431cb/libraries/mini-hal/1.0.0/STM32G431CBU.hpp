#pragma once

#include "DO.hpp"
#include "DI.hpp"

class STM32G431CBU {
public:
  ::DO DO;
  ::DI DI;
};

extern STM32G431CBU uC;
