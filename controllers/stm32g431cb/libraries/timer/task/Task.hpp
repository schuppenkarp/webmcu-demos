#pragma once
#include "../../../Vendor/stm32g431xx.h"
#include "TimerChannel.hpp"

using TaskCallback = void (*)(float dt, bool Reset);
/** @brief Interrupt-Callback für ein Update- oder Compare-Ereignis. */
using TimerEventCallback = void (*)();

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
   * @return Tatsächliche Aufruffrequenz in Hz. 0 bei ungültigen Eingaben,
   *         nicht darstellbarer Periode, belegtem Timer oder IRQ-Prioritätskonflikt.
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

  /**
   * @brief Registriert einen IRQ-Callback an der natürlichen Periodengrenze.
   * @param timer Durch Task oder PWM eingerichteter TIMx.
   * @param callback Funktion mit Signatur void(). nullptr entfernt diese Registrierung.
   * @param irqPriority NVIC-Priorität 0 bis 15 mit 0 als höchster. Beim Entfernen ohne Wirkung.
   * @return true bei Erfolg. false bei ungültigem Timer, ungültiger oder abweichender Priorität am selben Vektor.
   * @note Ein periodischer Callback aus set() bleibt zusätzlich registriert.
   */
  bool onUpdate(TIM_TypeDef* timer, TimerEventCallback callback, uint32_t irqPriority);

  /**
   * @brief Registriert einen IRQ-Callback beim Erreichen des Vergleichswerts.
   * @param timer Bereits eingerichteter TIMx.
   * @param channel Konfigurierter Kanal mit oder ohne Pin, etwa TimerChannel::Ch4 oder PWM.CH4.
   * @param callback Funktion mit Signatur void(). nullptr entfernt die Registrierung.
   * @param irqPriority NVIC-Priorität 0 bis 15. Ereignisse desselben Vektors teilen die Priorität. Beim Entfernen ohne Wirkung.
   * @return true bei Erfolg. false bei ungültigem Timer, Kanal oder Prioritätswert sowie bei IRQ-Prioritätskonflikten.
   * @note Beim komplementären Paar bezieht sich der Treffer auf den internen Compare-Wert.
   * @code{.cpp}
   * uC.Task.onCompare(TIM3, TimerChannel::Ch4, onLedCompare, 2);
   * @endcode
   */
  bool onCompare(TIM_TypeDef* timer, TimerChannel channel, TimerEventCallback callback, uint32_t irqPriority);
};
