#pragma once

#include <stdint.h>

enum class PwmTimer : uint8_t { Tim1, Tim2, Tim3, Tim4, Tim8, Tim15, Tim16, Tim17 };
enum class PwmChannel : uint8_t { Ch1, Ch2, Ch3, Ch4 };
enum class PwmPolarity : uint8_t { ActiveHigh, ActiveLow };
enum class PwmStart : uint8_t { Automatic, Manual };

/** @brief Konstant beschriebene STM32G431CBU-Pinroute. */
struct PwmRoute {
  PwmTimer timer;
  PwmChannel channel;
  uint8_t pin;       ///< GPIO-Portnummer mal 16 plus Pin-Nummer.
  uint8_t af;        ///< GPIO Alternate Function laut ST-Pintabelle.
  bool complementary; ///< Kennzeichnet CHxN. Einzeln als reguläre PWM nutzbar.
};

/** @brief Haupt- und N-Ausgang desselben Timerkanals. */
struct PwmPair { PwmRoute main, inverse; };

// STM32G431CBU (UFQFPN48), ST DS12589 Tabelle 13 / STM32_open_pin_data.
// Die Member geben C++-Vervollständigung nach Pin und Timerkanal.
struct PwmRoutes {
  static constexpr auto ACTIVE_HIGH = PwmPolarity::ActiveHigh;
  static constexpr auto ACTIVE_LOW  = PwmPolarity::ActiveLow;
  static constexpr auto AUTO_START  = PwmStart::Automatic;
  static constexpr auto MANUAL_START = PwmStart::Manual;
  static constexpr auto CH1 = PwmChannel::Ch1;
  static constexpr auto CH2 = PwmChannel::Ch2;
  static constexpr auto CH3 = PwmChannel::Ch3;
  static constexpr auto CH4 = PwmChannel::Ch4;

  struct PA0Routes {
    /** @brief PA0: TIM2_CH1, AF1. */
    static constexpr PwmRoute TIM2_CH1{PwmTimer::Tim2, PwmChannel::Ch1, 0, 1, false};
  } PA0;
  struct PA1Routes {
    /** @brief PA1: TIM2_CH2, AF1. */
    static constexpr PwmRoute TIM2_CH2{PwmTimer::Tim2, PwmChannel::Ch2, 1, 1, false};
    /** @brief PA1: TIM15_CH1N, AF9 (N-Ausgang). */
    static constexpr PwmRoute TIM15_CH1N{PwmTimer::Tim15, PwmChannel::Ch1, 1, 9, true};
  } PA1;
  struct PA2Routes {
    /** @brief PA2: TIM2_CH3, AF1. */
    static constexpr PwmRoute TIM2_CH3{PwmTimer::Tim2, PwmChannel::Ch3, 2, 1, false};
    /** @brief PA2: TIM15_CH1, AF9. */
    static constexpr PwmRoute TIM15_CH1{PwmTimer::Tim15, PwmChannel::Ch1, 2, 9, false};
  } PA2;
  struct PA3Routes {
    /** @brief PA3: TIM2_CH4, AF1. */
    static constexpr PwmRoute TIM2_CH4{PwmTimer::Tim2, PwmChannel::Ch4, 3, 1, false};
    /** @brief PA3: TIM15_CH2, AF9. */
    static constexpr PwmRoute TIM15_CH2{PwmTimer::Tim15, PwmChannel::Ch2, 3, 9, false};
  } PA3;
  struct PA4Routes {
    /** @brief PA4: TIM3_CH2, AF2. */
    static constexpr PwmRoute TIM3_CH2{PwmTimer::Tim3, PwmChannel::Ch2, 4, 2, false};
  } PA4;
  struct PA5Routes {
    /** @brief PA5: TIM2_CH1, AF1. */
    static constexpr PwmRoute TIM2_CH1{PwmTimer::Tim2, PwmChannel::Ch1, 5, 1, false};
  } PA5;
  struct PA6Routes {
    /** @brief PA6: TIM3_CH1, AF2. */
    static constexpr PwmRoute TIM3_CH1{PwmTimer::Tim3, PwmChannel::Ch1, 6, 2, false};
    /** @brief PA6: TIM16_CH1, AF1. */
    static constexpr PwmRoute TIM16_CH1{PwmTimer::Tim16, PwmChannel::Ch1, 6, 1, false};
  } PA6;
  struct PA7Routes {
    /** @brief PA7: TIM1_CH1N, AF6 (N-Ausgang). */
    static constexpr PwmRoute TIM1_CH1N{PwmTimer::Tim1, PwmChannel::Ch1, 7, 6, true};
    /** @brief PA7: TIM3_CH2, AF2. */
    static constexpr PwmRoute TIM3_CH2{PwmTimer::Tim3, PwmChannel::Ch2, 7, 2, false};
    /** @brief PA7: TIM8_CH1N, AF4 (N-Ausgang). */
    static constexpr PwmRoute TIM8_CH1N{PwmTimer::Tim8, PwmChannel::Ch1, 7, 4, true};
    /** @brief PA7: TIM17_CH1, AF1. */
    static constexpr PwmRoute TIM17_CH1{PwmTimer::Tim17, PwmChannel::Ch1, 7, 1, false};
  } PA7;
  struct PA8Routes {
    /** @brief PA8: TIM1_CH1, AF6. */
    static constexpr PwmRoute TIM1_CH1{PwmTimer::Tim1, PwmChannel::Ch1, 8, 6, false};
  } PA8;
  struct PA9Routes {
    /** @brief PA9: TIM1_CH2, AF6. */
    static constexpr PwmRoute TIM1_CH2{PwmTimer::Tim1, PwmChannel::Ch2, 9, 6, false};
    /** @brief PA9: TIM2_CH3, AF10. */
    static constexpr PwmRoute TIM2_CH3{PwmTimer::Tim2, PwmChannel::Ch3, 9, 10, false};
  } PA9;
  struct PA10Routes {
    /** @brief PA10: TIM1_CH3, AF6. */
    static constexpr PwmRoute TIM1_CH3{PwmTimer::Tim1, PwmChannel::Ch3, 10, 6, false};
    /** @brief PA10: TIM2_CH4, AF10. */
    static constexpr PwmRoute TIM2_CH4{PwmTimer::Tim2, PwmChannel::Ch4, 10, 10, false};
  } PA10;
  struct PA11Routes {
    /** @brief PA11: TIM1_CH1N, AF6 (N-Ausgang). */
    static constexpr PwmRoute TIM1_CH1N{PwmTimer::Tim1, PwmChannel::Ch1, 11, 6, true};
    /** @brief PA11: TIM1_CH4, AF11. */
    static constexpr PwmRoute TIM1_CH4{PwmTimer::Tim1, PwmChannel::Ch4, 11, 11, false};
    /** @brief PA11: TIM4_CH1, AF10. */
    static constexpr PwmRoute TIM4_CH1{PwmTimer::Tim4, PwmChannel::Ch1, 11, 10, false};
  } PA11;
  struct PA12Routes {
    /** @brief PA12: TIM1_CH2N, AF6 (N-Ausgang). */
    static constexpr PwmRoute TIM1_CH2N{PwmTimer::Tim1, PwmChannel::Ch2, 12, 6, true};
    /** @brief PA12: TIM4_CH2, AF10. */
    static constexpr PwmRoute TIM4_CH2{PwmTimer::Tim4, PwmChannel::Ch2, 12, 10, false};
    /** @brief PA12: TIM16_CH1, AF1. */
    static constexpr PwmRoute TIM16_CH1{PwmTimer::Tim16, PwmChannel::Ch1, 12, 1, false};
  } PA12;
  struct PA13Routes {
    /** @brief PA13: TIM4_CH3, AF10. */
    static constexpr PwmRoute TIM4_CH3{PwmTimer::Tim4, PwmChannel::Ch3, 13, 10, false};
    /** @brief PA13: TIM16_CH1N, AF1 (N-Ausgang). */
    static constexpr PwmRoute TIM16_CH1N{PwmTimer::Tim16, PwmChannel::Ch1, 13, 1, true};
  } PA13;
  struct PA14Routes {
    /** @brief PA14: TIM8_CH2, AF5. */
    static constexpr PwmRoute TIM8_CH2{PwmTimer::Tim8, PwmChannel::Ch2, 14, 5, false};
  } PA14;
  struct PA15Routes {
    /** @brief PA15: TIM2_CH1, AF1. */
    static constexpr PwmRoute TIM2_CH1{PwmTimer::Tim2, PwmChannel::Ch1, 15, 1, false};
    /** @brief PA15: TIM8_CH1, AF2. */
    static constexpr PwmRoute TIM8_CH1{PwmTimer::Tim8, PwmChannel::Ch1, 15, 2, false};
  } PA15;
  struct PB0Routes {
    /** @brief PB0: TIM1_CH2N, AF6 (N-Ausgang). */
    static constexpr PwmRoute TIM1_CH2N{PwmTimer::Tim1, PwmChannel::Ch2, 16, 6, true};
    /** @brief PB0: TIM3_CH3, AF2. */
    static constexpr PwmRoute TIM3_CH3{PwmTimer::Tim3, PwmChannel::Ch3, 16, 2, false};
    /** @brief PB0: TIM8_CH2N, AF4 (N-Ausgang). */
    static constexpr PwmRoute TIM8_CH2N{PwmTimer::Tim8, PwmChannel::Ch2, 16, 4, true};
  } PB0;
  struct PB1Routes {
    /** @brief PB1: TIM1_CH3N, AF6 (N-Ausgang). */
    static constexpr PwmRoute TIM1_CH3N{PwmTimer::Tim1, PwmChannel::Ch3, 17, 6, true};
    /** @brief PB1: TIM3_CH4, AF2. */
    static constexpr PwmRoute TIM3_CH4{PwmTimer::Tim3, PwmChannel::Ch4, 17, 2, false};
    /** @brief PB1: TIM8_CH3N, AF4 (N-Ausgang). */
    static constexpr PwmRoute TIM8_CH3N{PwmTimer::Tim8, PwmChannel::Ch3, 17, 4, true};
  } PB1;
  struct PB3Routes {
    /** @brief PB3: TIM2_CH2, AF1. */
    static constexpr PwmRoute TIM2_CH2{PwmTimer::Tim2, PwmChannel::Ch2, 19, 1, false};
    /** @brief PB3: TIM8_CH1N, AF4 (N-Ausgang). */
    static constexpr PwmRoute TIM8_CH1N{PwmTimer::Tim8, PwmChannel::Ch1, 19, 4, true};
  } PB3;
  struct PB4Routes {
    /** @brief PB4: TIM3_CH1, AF2. */
    static constexpr PwmRoute TIM3_CH1{PwmTimer::Tim3, PwmChannel::Ch1, 20, 2, false};
    /** @brief PB4: TIM8_CH2N, AF4 (N-Ausgang). */
    static constexpr PwmRoute TIM8_CH2N{PwmTimer::Tim8, PwmChannel::Ch2, 20, 4, true};
    /** @brief PB4: TIM16_CH1, AF1. */
    static constexpr PwmRoute TIM16_CH1{PwmTimer::Tim16, PwmChannel::Ch1, 20, 1, false};
  } PB4;
  struct PB5Routes {
    /** @brief PB5: TIM3_CH2, AF2. */
    static constexpr PwmRoute TIM3_CH2{PwmTimer::Tim3, PwmChannel::Ch2, 21, 2, false};
    /** @brief PB5: TIM8_CH3N, AF3 (N-Ausgang). */
    static constexpr PwmRoute TIM8_CH3N{PwmTimer::Tim8, PwmChannel::Ch3, 21, 3, true};
    /** @brief PB5: TIM17_CH1, AF10. */
    static constexpr PwmRoute TIM17_CH1{PwmTimer::Tim17, PwmChannel::Ch1, 21, 10, false};
  } PB5;
  struct PB6Routes {
    /** @brief PB6: TIM4_CH1, AF2. */
    static constexpr PwmRoute TIM4_CH1{PwmTimer::Tim4, PwmChannel::Ch1, 22, 2, false};
    /** @brief PB6: TIM8_CH1, AF5. */
    static constexpr PwmRoute TIM8_CH1{PwmTimer::Tim8, PwmChannel::Ch1, 22, 5, false};
    /** @brief PB6: TIM16_CH1N, AF1 (N-Ausgang). */
    static constexpr PwmRoute TIM16_CH1N{PwmTimer::Tim16, PwmChannel::Ch1, 22, 1, true};
  } PB6;
  struct PB7Routes {
    /** @brief PB7: TIM3_CH4, AF10. */
    static constexpr PwmRoute TIM3_CH4{PwmTimer::Tim3, PwmChannel::Ch4, 23, 10, false};
    /** @brief PB7: TIM4_CH2, AF2. */
    static constexpr PwmRoute TIM4_CH2{PwmTimer::Tim4, PwmChannel::Ch2, 23, 2, false};
    /** @brief PB7: TIM17_CH1N, AF1 (N-Ausgang). */
    static constexpr PwmRoute TIM17_CH1N{PwmTimer::Tim17, PwmChannel::Ch1, 23, 1, true};
  } PB7;
  struct PB8Routes {
    /** @brief PB8: TIM4_CH3, AF2. */
    static constexpr PwmRoute TIM4_CH3{PwmTimer::Tim4, PwmChannel::Ch3, 24, 2, false};
    /** @brief PB8: TIM8_CH2, AF10. */
    static constexpr PwmRoute TIM8_CH2{PwmTimer::Tim8, PwmChannel::Ch2, 24, 10, false};
    /** @brief PB8: TIM16_CH1, AF1. */
    static constexpr PwmRoute TIM16_CH1{PwmTimer::Tim16, PwmChannel::Ch1, 24, 1, false};
  } PB8;
  struct PB9Routes {
    /** @brief PB9: TIM1_CH3N, AF12 (N-Ausgang). */
    static constexpr PwmRoute TIM1_CH3N{PwmTimer::Tim1, PwmChannel::Ch3, 25, 12, true};
    /** @brief PB9: TIM4_CH4, AF2. */
    static constexpr PwmRoute TIM4_CH4{PwmTimer::Tim4, PwmChannel::Ch4, 25, 2, false};
    /** @brief PB9: TIM8_CH3, AF10. */
    static constexpr PwmRoute TIM8_CH3{PwmTimer::Tim8, PwmChannel::Ch3, 25, 10, false};
    /** @brief PB9: TIM17_CH1, AF1. */
    static constexpr PwmRoute TIM17_CH1{PwmTimer::Tim17, PwmChannel::Ch1, 25, 1, false};
  } PB9;
  struct PB10Routes {
    /** @brief PB10: TIM2_CH3, AF1. */
    static constexpr PwmRoute TIM2_CH3{PwmTimer::Tim2, PwmChannel::Ch3, 26, 1, false};
  } PB10;
  struct PB11Routes {
    /** @brief PB11: TIM2_CH4, AF1. */
    static constexpr PwmRoute TIM2_CH4{PwmTimer::Tim2, PwmChannel::Ch4, 27, 1, false};
  } PB11;
  struct PB13Routes {
    /** @brief PB13: TIM1_CH1N, AF6 (N-Ausgang). */
    static constexpr PwmRoute TIM1_CH1N{PwmTimer::Tim1, PwmChannel::Ch1, 29, 6, true};
  } PB13;
  struct PB14Routes {
    /** @brief PB14: TIM1_CH2N, AF6 (N-Ausgang). */
    static constexpr PwmRoute TIM1_CH2N{PwmTimer::Tim1, PwmChannel::Ch2, 30, 6, true};
    /** @brief PB14: TIM15_CH1, AF1. */
    static constexpr PwmRoute TIM15_CH1{PwmTimer::Tim15, PwmChannel::Ch1, 30, 1, false};
  } PB14;
  struct PB15Routes {
    /** @brief PB15: TIM1_CH3N, AF4 (N-Ausgang). */
    static constexpr PwmRoute TIM1_CH3N{PwmTimer::Tim1, PwmChannel::Ch3, 31, 4, true};
    /** @brief PB15: TIM15_CH1N, AF2 (N-Ausgang). */
    static constexpr PwmRoute TIM15_CH1N{PwmTimer::Tim15, PwmChannel::Ch1, 31, 2, true};
    /** @brief PB15: TIM15_CH2, AF1. */
    static constexpr PwmRoute TIM15_CH2{PwmTimer::Tim15, PwmChannel::Ch2, 31, 1, false};
  } PB15;
  struct PC6Routes {
    /** @brief PC6: TIM3_CH1, AF2. */
    static constexpr PwmRoute TIM3_CH1{PwmTimer::Tim3, PwmChannel::Ch1, 38, 2, false};
    /** @brief PC6: TIM8_CH1, AF4. */
    static constexpr PwmRoute TIM8_CH1{PwmTimer::Tim8, PwmChannel::Ch1, 38, 4, false};
  } PC6;
  struct PC10Routes {
    /** @brief PC10: TIM8_CH1N, AF4 (N-Ausgang). */
    static constexpr PwmRoute TIM8_CH1N{PwmTimer::Tim8, PwmChannel::Ch1, 42, 4, true};
  } PC10;
  struct PC11Routes {
    /** @brief PC11: TIM8_CH2N, AF4 (N-Ausgang). */
    static constexpr PwmRoute TIM8_CH2N{PwmTimer::Tim8, PwmChannel::Ch2, 43, 4, true};
  } PC11;
  struct PC13Routes {
    /** @brief PC13: TIM1_CH1N, AF4 (N-Ausgang). */
    static constexpr PwmRoute TIM1_CH1N{PwmTimer::Tim1, PwmChannel::Ch1, 45, 4, true};
    /** @brief PC13: TIM8_CH4N, AF6 (N-Ausgang). */
    static constexpr PwmRoute TIM8_CH4N{PwmTimer::Tim8, PwmChannel::Ch4, 45, 6, true};
  } PC13;
  struct PF0Routes {
    /** @brief PF0: TIM1_CH3N, AF6 (N-Ausgang). */
    static constexpr PwmRoute TIM1_CH3N{PwmTimer::Tim1, PwmChannel::Ch3, 80, 6, true};
  } PF0;

  /** @brief Gültige Pinpaare je Timerkanal. Erster Pin CHx, zweiter Pin CHxN. */
  struct Pairs {
    struct TIM1_CH1Pairs {
      /** @brief TIM1_CH1: PA8 (AF6) und PA7 (CHxN, AF6). */
      static constexpr PwmPair PA8_PA7{PA8Routes::TIM1_CH1, PA7Routes::TIM1_CH1N};
      /** @brief TIM1_CH1: PA8 (AF6) und PA11 (CHxN, AF6). */
      static constexpr PwmPair PA8_PA11{PA8Routes::TIM1_CH1, PA11Routes::TIM1_CH1N};
      /** @brief TIM1_CH1: PA8 (AF6) und PB13 (CHxN, AF6). */
      static constexpr PwmPair PA8_PB13{PA8Routes::TIM1_CH1, PB13Routes::TIM1_CH1N};
      /** @brief TIM1_CH1: PA8 (AF6) und PC13 (CHxN, AF4). */
      static constexpr PwmPair PA8_PC13{PA8Routes::TIM1_CH1, PC13Routes::TIM1_CH1N};
    } TIM1_CH1;
    struct TIM1_CH2Pairs {
      /** @brief TIM1_CH2: PA9 (AF6) und PA12 (CHxN, AF6). */
      static constexpr PwmPair PA9_PA12{PA9Routes::TIM1_CH2, PA12Routes::TIM1_CH2N};
      /** @brief TIM1_CH2: PA9 (AF6) und PB0 (CHxN, AF6). */
      static constexpr PwmPair PA9_PB0{PA9Routes::TIM1_CH2, PB0Routes::TIM1_CH2N};
      /** @brief TIM1_CH2: PA9 (AF6) und PB14 (CHxN, AF6). */
      static constexpr PwmPair PA9_PB14{PA9Routes::TIM1_CH2, PB14Routes::TIM1_CH2N};
    } TIM1_CH2;
    struct TIM1_CH3Pairs {
      /** @brief TIM1_CH3: PA10 (AF6) und PB1 (CHxN, AF6). */
      static constexpr PwmPair PA10_PB1{PA10Routes::TIM1_CH3, PB1Routes::TIM1_CH3N};
      /** @brief TIM1_CH3: PA10 (AF6) und PB9 (CHxN, AF12). */
      static constexpr PwmPair PA10_PB9{PA10Routes::TIM1_CH3, PB9Routes::TIM1_CH3N};
      /** @brief TIM1_CH3: PA10 (AF6) und PB15 (CHxN, AF4). */
      static constexpr PwmPair PA10_PB15{PA10Routes::TIM1_CH3, PB15Routes::TIM1_CH3N};
      /** @brief TIM1_CH3: PA10 (AF6) und PF0 (CHxN, AF6). */
      static constexpr PwmPair PA10_PF0{PA10Routes::TIM1_CH3, PF0Routes::TIM1_CH3N};
    } TIM1_CH3;
    struct TIM8_CH1Pairs {
      /** @brief TIM8_CH1: PA15 (AF2) und PA7 (CHxN, AF4). */
      static constexpr PwmPair PA15_PA7{PA15Routes::TIM8_CH1, PA7Routes::TIM8_CH1N};
      /** @brief TIM8_CH1: PA15 (AF2) und PB3 (CHxN, AF4). */
      static constexpr PwmPair PA15_PB3{PA15Routes::TIM8_CH1, PB3Routes::TIM8_CH1N};
      /** @brief TIM8_CH1: PA15 (AF2) und PC10 (CHxN, AF4). */
      static constexpr PwmPair PA15_PC10{PA15Routes::TIM8_CH1, PC10Routes::TIM8_CH1N};
      /** @brief TIM8_CH1: PB6 (AF5) und PA7 (CHxN, AF4). */
      static constexpr PwmPair PB6_PA7{PB6Routes::TIM8_CH1, PA7Routes::TIM8_CH1N};
      /** @brief TIM8_CH1: PB6 (AF5) und PB3 (CHxN, AF4). */
      static constexpr PwmPair PB6_PB3{PB6Routes::TIM8_CH1, PB3Routes::TIM8_CH1N};
      /** @brief TIM8_CH1: PB6 (AF5) und PC10 (CHxN, AF4). */
      static constexpr PwmPair PB6_PC10{PB6Routes::TIM8_CH1, PC10Routes::TIM8_CH1N};
      /** @brief TIM8_CH1: PC6 (AF4) und PA7 (CHxN, AF4). */
      static constexpr PwmPair PC6_PA7{PC6Routes::TIM8_CH1, PA7Routes::TIM8_CH1N};
      /** @brief TIM8_CH1: PC6 (AF4) und PB3 (CHxN, AF4). */
      static constexpr PwmPair PC6_PB3{PC6Routes::TIM8_CH1, PB3Routes::TIM8_CH1N};
      /** @brief TIM8_CH1: PC6 (AF4) und PC10 (CHxN, AF4). */
      static constexpr PwmPair PC6_PC10{PC6Routes::TIM8_CH1, PC10Routes::TIM8_CH1N};
    } TIM8_CH1;
    struct TIM8_CH2Pairs {
      /** @brief TIM8_CH2: PA14 (AF5) und PB0 (CHxN, AF4). */
      static constexpr PwmPair PA14_PB0{PA14Routes::TIM8_CH2, PB0Routes::TIM8_CH2N};
      /** @brief TIM8_CH2: PA14 (AF5) und PB4 (CHxN, AF4). */
      static constexpr PwmPair PA14_PB4{PA14Routes::TIM8_CH2, PB4Routes::TIM8_CH2N};
      /** @brief TIM8_CH2: PA14 (AF5) und PC11 (CHxN, AF4). */
      static constexpr PwmPair PA14_PC11{PA14Routes::TIM8_CH2, PC11Routes::TIM8_CH2N};
      /** @brief TIM8_CH2: PB8 (AF10) und PB0 (CHxN, AF4). */
      static constexpr PwmPair PB8_PB0{PB8Routes::TIM8_CH2, PB0Routes::TIM8_CH2N};
      /** @brief TIM8_CH2: PB8 (AF10) und PB4 (CHxN, AF4). */
      static constexpr PwmPair PB8_PB4{PB8Routes::TIM8_CH2, PB4Routes::TIM8_CH2N};
      /** @brief TIM8_CH2: PB8 (AF10) und PC11 (CHxN, AF4). */
      static constexpr PwmPair PB8_PC11{PB8Routes::TIM8_CH2, PC11Routes::TIM8_CH2N};
    } TIM8_CH2;
    struct TIM8_CH3Pairs {
      /** @brief TIM8_CH3: PB9 (AF10) und PB1 (CHxN, AF4). */
      static constexpr PwmPair PB9_PB1{PB9Routes::TIM8_CH3, PB1Routes::TIM8_CH3N};
      /** @brief TIM8_CH3: PB9 (AF10) und PB5 (CHxN, AF3). */
      static constexpr PwmPair PB9_PB5{PB9Routes::TIM8_CH3, PB5Routes::TIM8_CH3N};
    } TIM8_CH3;
    struct TIM15_CH1Pairs {
      /** @brief TIM15_CH1: PA2 (AF9) und PA1 (CHxN, AF9). */
      static constexpr PwmPair PA2_PA1{PA2Routes::TIM15_CH1, PA1Routes::TIM15_CH1N};
      /** @brief TIM15_CH1: PA2 (AF9) und PB15 (CHxN, AF2). */
      static constexpr PwmPair PA2_PB15{PA2Routes::TIM15_CH1, PB15Routes::TIM15_CH1N};
      /** @brief TIM15_CH1: PB14 (AF1) und PA1 (CHxN, AF9). */
      static constexpr PwmPair PB14_PA1{PB14Routes::TIM15_CH1, PA1Routes::TIM15_CH1N};
      /** @brief TIM15_CH1: PB14 (AF1) und PB15 (CHxN, AF2). */
      static constexpr PwmPair PB14_PB15{PB14Routes::TIM15_CH1, PB15Routes::TIM15_CH1N};
    } TIM15_CH1;
    struct TIM16_CH1Pairs {
      /** @brief TIM16_CH1: PA6 (AF1) und PA13 (CHxN, AF1). */
      static constexpr PwmPair PA6_PA13{PA6Routes::TIM16_CH1, PA13Routes::TIM16_CH1N};
      /** @brief TIM16_CH1: PA6 (AF1) und PB6 (CHxN, AF1). */
      static constexpr PwmPair PA6_PB6{PA6Routes::TIM16_CH1, PB6Routes::TIM16_CH1N};
      /** @brief TIM16_CH1: PA12 (AF1) und PA13 (CHxN, AF1). */
      static constexpr PwmPair PA12_PA13{PA12Routes::TIM16_CH1, PA13Routes::TIM16_CH1N};
      /** @brief TIM16_CH1: PA12 (AF1) und PB6 (CHxN, AF1). */
      static constexpr PwmPair PA12_PB6{PA12Routes::TIM16_CH1, PB6Routes::TIM16_CH1N};
      /** @brief TIM16_CH1: PB4 (AF1) und PA13 (CHxN, AF1). */
      static constexpr PwmPair PB4_PA13{PB4Routes::TIM16_CH1, PA13Routes::TIM16_CH1N};
      /** @brief TIM16_CH1: PB4 (AF1) und PB6 (CHxN, AF1). */
      static constexpr PwmPair PB4_PB6{PB4Routes::TIM16_CH1, PB6Routes::TIM16_CH1N};
      /** @brief TIM16_CH1: PB8 (AF1) und PA13 (CHxN, AF1). */
      static constexpr PwmPair PB8_PA13{PB8Routes::TIM16_CH1, PA13Routes::TIM16_CH1N};
      /** @brief TIM16_CH1: PB8 (AF1) und PB6 (CHxN, AF1). */
      static constexpr PwmPair PB8_PB6{PB8Routes::TIM16_CH1, PB6Routes::TIM16_CH1N};
    } TIM16_CH1;
    struct TIM17_CH1Pairs {
      /** @brief TIM17_CH1: PA7 (AF1) und PB7 (CHxN, AF1). */
      static constexpr PwmPair PA7_PB7{PA7Routes::TIM17_CH1, PB7Routes::TIM17_CH1N};
      /** @brief TIM17_CH1: PB5 (AF10) und PB7 (CHxN, AF1). */
      static constexpr PwmPair PB5_PB7{PB5Routes::TIM17_CH1, PB7Routes::TIM17_CH1N};
      /** @brief TIM17_CH1: PB9 (AF1) und PB7 (CHxN, AF1). */
      static constexpr PwmPair PB9_PB7{PB9Routes::TIM17_CH1, PB7Routes::TIM17_CH1N};
    } TIM17_CH1;
  } PAIR;
};

/** @brief Pin- und Paar-Katalog, etwa PWM.PB1.TIM3_CH4 oder PWM.PAIR.TIM1_CH1.PA8_PA7. */
inline constexpr PwmRoutes PWM{};
