#pragma once
#include "../../Vendor/stm32g431xx.h"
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

  /**
   * @brief Konfiguriert CPU- und Bustakt vor dem Start der Peripherie.
   * @param source InternalOscillator (HSI16), ExternalOscillator (HSE-Bypass an PF0) oder ExternalCrystal (Quarz an PF0/PF1).
   * @param cpuHz Exakt gewünschter CPU-Takt in Hz, 8 bis 170 MHz. Die PLL muss den Wert darstellen können.
   * @param sourceHz Takt der Quelle in Hz. Für HSI16 16000000. Für externe Quellen die tatsächliche Frequenz angeben.
   * @return CPU-Takt in Hz. Bei ungültigen Werten oder Hardwarefehler hält diese Variante an. Die Ursache steht in `error`.
   * @note APB und AHB verwenden den CPU-Takt ohne Teilung. Externen Oszillator bei Bedarf vorab einschalten.
   */
  uint32_t set(ClockSource source, uint32_t cpuHz, uint32_t sourceHz = 16000000);
  /**
   * @brief Schaltet den externen Oszillator ein und konfiguriert CPU- und Bustakt.
   * @param source ExternalOscillator (HSE-Bypass an PF0). Andere Quellen sind für diese Überladung ungültig.
   * @param cpuHz Exakt gewünschter CPU-Takt in Hz, 8 bis 170 MHz.
   * @param sourceHz Frequenz des externen Oszillators in Hz.
   * @param enablePin Ausgang zum Einschalten des Oszillators, aktiv High, beim Board V4 PF1.
   * @return CPU-Takt in Hz. Bei Fehler hält die Funktion mit Diagnose in `error` an.
   * @code{.cpp}
   * uC.Clock.set(ExternalOscillator, 160 * MHz, 8 * MHz, PF1);
   * @endcode
   */
  uint32_t set(ClockSource source, uint32_t cpuHz, uint32_t sourceHz, DIO_Pin enablePin);
  /**
   * @brief Liest den von der Laufzeit erfassten CPU-Takt in Hz.
   */
  uint32_t read() const;

private:
  [[noreturn]] void halt(Error reason);
};
