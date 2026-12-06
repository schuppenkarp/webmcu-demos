#pragma once
#include "../../Vendor/stm32g431xx.h"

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

  /**
   * @brief Konfiguriert CPU- und Bustakt vor dem Start der Peripherie.
   * @param source InternalOscillator (HSI16), ExternalOscillator (HSE-Bypass) oder ExternalCrystal (HSE-Quarz).
   * @param cpuHz Exakt gewünschter CPU-Takt in Hz, 8 bis 170 MHz. Die PLL muss den Wert darstellen können.
   * @param sourceHz Takt der Quelle in Hz, standardmäßig 16000000. HSI verwendet feste 16 MHz.
   *        Für externe Quellen die tatsächliche Frequenz angeben. Ein Quarz muss bei 4 bis 48 MHz liegen.
   * @return CPU-Takt in Hz. Bei Fehler hält die Funktion mit Diagnose in `error` an.
   * @note APB und AHB verwenden den CPU-Takt ohne Teilung.
   * @code{.cpp}
   * uC.Clock.set(ExternalOscillator, 160 * MHz, 8 * MHz);
   * @endcode
   */
  uint32_t set(ClockSource source, uint32_t cpuHz, uint32_t sourceHz = 16000000);
  /**
   * @brief Liest den von der Laufzeit erfassten CPU-Takt.
   * @return Aktueller konfigurierter CPU-Takt in Hz.
   */
  uint32_t read() const;

private:
  [[noreturn]] void halt(Error reason);
};
