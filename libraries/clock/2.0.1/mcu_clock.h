// webMCU Clock 2.0.1 | MIT | generic C++ interface
#pragma once
#include <stdint.h>

class Clock {
public:
  enum class Source : uint8_t { Internal, ExternalCrystal, ExternalOscillator };
  struct Settings {
    Source source;
    uint32_t sourceHz;
    uint32_t requestedHz;
    uint32_t actualHz;
    uint32_t pllM, pllN, pllR;
    bool pllEnabled;
    bool valid;
  };
  // Retained in RAM for debugger watches. Read-only to application code by convention.
  static volatile Settings settings;
  /**
   * @brief Konfiguriert CPU-Takt und PLL vor dem Start der Peripherie.
   * @param source Internal, ExternalCrystal oder ExternalOscillator (HSE-Bypass).
   * @param sourceHz Eingangsfrequenz in Hz, bei HSI16 16000000.
   * @param cpuHz Exakt gewünschter CPU-Takt in Hz.
   * @param budget Anzahl Registerabfragen je Hardware-Wartephase.
   * @return Tatsächlicher CPU-Takt in Hz oder 0 bei ungültiger Konfiguration oder Timeout.
   * @note Externe Quellen und deren Enable-Pins vorab auf dem Board vorbereiten.
   */
  static uint32_t configure(Source source, uint32_t sourceHz,
                            uint32_t cpuHz, uint32_t budget = 1000000);
  /**
   * @brief Ermittelt den aktiven CPU-Takt aus Registern und bekannter Quellfrequenz.
   * @return CPU-Takt in Hz oder 0 bei unbekannter Quelle. Externe Frequenzen werden nicht gemessen.
   */
  static uint32_t frequencyHz();
};
