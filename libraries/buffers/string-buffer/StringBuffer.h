#pragma once
#include "Ring_Buffer.h"
#include <stdio.h>
#include <string.h>
#include <stdarg.h>

/**
 * @brief Zeichen-Ringpuffer für einen Produzenten und einen Konsumenten.
 * @note Von TSize Plätzen sind TSize minus eins nutzbar. Typisch schreibt der Anwendungstask und UART entnimmt im Kommunikationstask.
 */
template <uint32_t TSize = 256> class StringBuffer : public RingBuffer<char, TSize> {
public:
  /**
   * @brief Reiht einen nullterminierten Text ohne Abschluss-Null ein.
   * @return false bei fehlendem Text oder zu wenig Platz für den ganzen Text.
   */
  bool print(const char* text) {
    if (!text)
      return false;
    size_t length = strlen(text);
    return length <= 65535 && this->pushBlock(text, uint16_t(length));
  }

  /**
   * @brief Schreibt eine vorzeichenlose Dezimalzahl.
   * @param size Mindestbreite einschließlich Leerzeichen. Ziffern werden nicht abgeschnitten.
   * @param rightAligned true füllt links, false rechts auf.
   * @return false, wenn der Puffer zu wenig Platz hat.
   */
  bool printU32(uint32_t data, uint32_t size, bool rightAligned) {
    char digits[10];
    uint32_t count = 0;
    do {
      digits[count++] = char('0' + data % 10u);
      data /= 10u;
    } while (data);

    uint32_t width = size > count ? size : count;
    if (this->GetFree() < width)
      return false;

    uint32_t padding = width - count;
    if (rightAligned)
      for (uint32_t i = 0; i < padding; ++i)
        this->push(' ');
    while (count)
      this->push(digits[--count]);
    if (!rightAligned)
      for (uint32_t i = 0; i < padding; ++i)
        this->push(' ');
    return true;
  }

  /**
   * @brief Schreibt eine Fließkommazahl mit fester Nachkommastellenzahl.
   * @param total_digits Mindestbreite mit Vorzeichen und Dezimalpunkt.
   * @param post_digits Nachkommastellen von 0 bis 9. Mittlere Werte werden von null weg gerundet.
   * @param rightAligned true füllt links auf.
   * @return false bei NaN, Unendlich, unzulässiger Nachkommastellenzahl oder zu wenig Platz.
   */
  bool printF32(float value, uint32_t total_digits, uint32_t post_digits, bool rightAligned) {
    static_assert(sizeof(float) == sizeof(uint32_t), "Requires binary32 float");
    uint32_t bits;
    __builtin_memcpy(&bits, &value, sizeof(bits));
    uint32_t exponent = (bits >> 23) & 255u;
    if (exponent == 255u || post_digits > 9u)
      return false;

    bool negative = (bits >> 31) != 0;
    uint64_t scaled = bits & 0x7FFFFFu;
    int32_t shift = -149;
    if (exponent) {
      scaled |= 0x800000u;
      shift = int32_t(exponent) - 150;
    }
    // value * 10^places = significand * 5^places * 2^(shift + places).
    for (uint32_t i = 0; i < post_digits; ++i)
      scaled *= 5u;
    shift += int32_t(post_digits);
    if (shift < 0) {
      uint32_t discard = uint32_t(-shift);
      scaled = discard >= 64u ? 0u :
          (scaled >> discard) + ((scaled >> (discard - 1u)) & 1u);
      shift = 0;
    }

    // Base-65536 limbs keep decimal division entirely within 32 bits.
    uint16_t words[11] = {};
    uint32_t offset = uint32_t(shift) / 16u;
    uint32_t remainder = uint32_t(shift) % 16u;
    for (uint32_t i = 0; i < 3; ++i) {
      uint32_t part = uint32_t((scaled >> (16u * i)) & 65535u) << remainder;
      words[offset + i] |= uint16_t(part);
      words[offset + i + 1] |= uint16_t(part >> 16);
    }
    uint32_t used = 11;
    while (used > 1 && words[used - 1] == 0)
      --used;
    char digits[48];
    uint32_t count = 0;
    do {
      uint32_t carry = 0;
      for (uint32_t i = used; i; --i) {
        uint32_t part = (carry << 16) | words[i - 1];
        words[i - 1] = uint16_t(part / 10u);
        carry = part % 10u;
      }
      digits[count++] = char('0' + carry);
      if (used > 1 && words[used - 1] == 0)
        --used;
    } while (used > 1 || words[0]);
    while (count <= post_digits)
      digits[count++] = '0';

    uint32_t length = count + uint32_t(negative) + uint32_t(post_digits != 0);
    uint32_t width = total_digits > length ? total_digits : length;
    if (this->GetFree() < width)
      return false;
    uint32_t padding = width - length;
    if (rightAligned)
      for (uint32_t i = 0; i < padding; ++i)
        this->push(' ');
    if (negative)
      this->push('-');
    while (count) {
      if (post_digits && count == post_digits)
        this->push('.');
      this->push(digits[--count]);
    }
    if (!rightAligned)
      for (uint32_t i = 0; i < padding; ++i)
        this->push(' ');
    return true;
  }

  // Complete messages only: failed formatting or a full FIFO adds no partial text.
  bool printf(const char* format, ...) {
    if (!format)
      return false;
    char text[256];
    va_list arguments;
    va_start(arguments, format);
    int length = vsnprintf(text, sizeof(text), format, arguments);
    va_end(arguments);

    if (length < 0 || size_t(length) >= sizeof(text))
      return false;
    return this->pushBlock(text, uint16_t(length));
  }

  // Returns raw characters without adding a terminating NUL.
  int ReadAllText(char* buffer, int bufferSize) {
    if (!buffer || bufferSize <= 0)
      return 0;
    return this->popBlock(buffer, bufferSize > 65535 ? 65535 : bufferSize);
  }
};
