#pragma once
#include "../../Vendor/stm32g431xx.h"

using TaskCallback = void (*)(float dt, bool Reset);

// Explicit start selection; timer coupling can add hardware trigger modes later.
enum TaskStartTrigger { startImmediate };

class Task {
public:
  /**
   * @brief Richtet einen periodischen Timer-Task ein und startet ihn.
   * @param timer Unterstützte TIMx-Instanz, zum Beispiel TIM17 oder TIM6.
   * @param timerHz Eingangstakt am Timer in Hz. Bei geteiltem APB den effektiven Timertakt verwenden.
   * @param counterHz Gewünschter Takt des Timerzählers in Hz, maximal timerHz.
   * @param taskHz Gewünschte Aufruffrequenz in Hz. Auch 0,5 Hz ist möglich, wenn die Periode in den Timer passt.
   * @param callback Funktion mit `void(float dt, bool Reset)`. dt ist die tatsächliche Periode in Sekunden.
   * @param priority NVIC-Priorität 0 bis 15. Kleinere Zahlen unterbrechen größere.
   * @param startTrigger `startImmediate` startet nach dem Initialisierungsaufruf.
   * @return Tatsächliche Aufruffrequenz in Hz. 0 bei ungültigen Eingaben oder nicht darstellbarer Periode.
   * @note Initialisierung einmal mit `Reset=true` bei gestopptem Timer. Danach `Reset=false` im Interrupt. Den zyklischen Aufruf kurz halten.
   * @code{.cpp}
   * uC.Task.set(TIM6, 160 * MHz, 1 * MHz, 25 * kHz, Task2, 1, startImmediate);
   * @endcode
   */
  float set(TIM_TypeDef* timer,
            uint32_t timerHz,
            uint32_t counterHz,
            float taskHz,
            TaskCallback callback,
            uint32_t priority,
            TaskStartTrigger startTrigger);
  /**
   * @brief Stoppt den Timer und seine Update-Aufrufe. Die Konfiguration bleibt erhalten.
   * @param timer Der mit set() eingerichtete Timer. Bei einem anderen Timer bleibt der Zustand unverändert.
   */
  void stop(TIM_TypeDef* timer);
  /**
   * @brief Setzt den Timerzähler auf null. Der Callback wird dabei nicht erneut initialisiert.
   * @param timer Der mit set() eingerichtete Timer.
   */
  void reset(TIM_TypeDef* timer);
};
