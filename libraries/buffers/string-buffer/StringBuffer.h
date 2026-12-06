#pragma once
#include "Ring_Buffer.h"
#include "../text/TextFormatter.h"

/**
 * @brief Zeichen-Ringpuffer für einen Produzenten und einen Konsumenten.
 * @note Von TSize Plätzen sind TSize minus eins nutzbar.
 */
template <uint32_t TSize = 256> class StringBuffer : public RingBuffer<char, TSize> {
public:
  bool print(const char* text) { return TextFormatter<StringBuffer>(*this).print(text); }
  bool printU32(uint32_t value, uint32_t width, bool rightAligned) {
    return TextFormatter<StringBuffer>(*this).printU32(value, width, rightAligned);
  }
  bool printF32(float value, uint32_t width, uint32_t decimals, bool rightAligned) {
    return TextFormatter<StringBuffer>(*this).printF32(value, width, decimals, rightAligned);
  }
  /**
   * @brief Schreibt eine formatierte Nachricht vollständig in den Ringpuffer.
   * @note Format und Textargumente müssen während des Aufrufs stabil bleiben.
   * @return false bei ungültigem Format oder zu wenig freiem Platz.
   */
  template <typename... Args> bool printf(const char* pattern, Args... args) {
    return TextFormatter<StringBuffer>(*this).printf(pattern, args...);
  }
  /** @brief Formatiert Platzhalter wie {0}, {1,8:F2} oder {}. */
  template <typename... Args> bool format(const char* pattern, Args... args) {
    return TextFormatter<StringBuffer>(*this).format(pattern, args...);
  }
  /** @brief Liest bis zu bufferSize rohe Zeichen ohne abschließende Null. */
  int ReadAllText(char* buffer, int bufferSize) {
    if (!buffer || bufferSize <= 0) return 0;
    return this->popBlock(buffer, bufferSize > 65535 ? 65535 : bufferSize);
  }
};
