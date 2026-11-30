#pragma once
#include "stm32g431xx.h"
#include "DIO.hpp"

enum ClockSource { InternalOscillator, ExternalOscillator, ExternalCrystal };

class Clock {
public:
  enum class Error : uint32_t {
    None,
    InvalidSource,
    InvalidFrequency,
    PLLConfiguration,
    HSI,
    PLLStop,
    PowerOrFlash,
    ExternalSource,
    PLLReady,
    ClockSwitch
  };

  volatile Error error = Error::None;

  // ExternalOscillator: HSE bypass, ExternalCrystal: crystal on PF0/PF1.
  // Returns the CPU clock in Hz; failures stop in halt(), with error visible in the debugger.
  // All bus clocks use SYSCLK without prescaling. Configure before peripherals.
  uint32_t set(ClockSource source, uint32_t cpuHz, uint32_t sourceHz = 16000000);
  // ExternalOscillator only: drive its active-high enable pin before clock setup.
  uint32_t set(ClockSource source, uint32_t cpuHz, uint32_t sourceHz, DIO_Pin enablePin);
  uint32_t read() const;

private:
  [[noreturn]] void halt(Error reason);
};
