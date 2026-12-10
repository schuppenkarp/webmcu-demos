#pragma once

#include <stdint.h>

/** @brief Compare- und Capture-Kanäle eines STM32-Timers. */
enum class TimerChannel : uint8_t { Ch1, Ch2, Ch3, Ch4 };
