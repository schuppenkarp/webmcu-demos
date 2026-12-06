#pragma once
#include <stdint.h>

/**
 * @brief Schreibt Text und formatierte Werte direkt in ein Ausgabeziel.
 * @tparam Output Hat GetFree() und push(char). Freigegebener Platz bleibt dem
 * einzigen Produzenten verfügbar. Ein Konsument darf parallel lesen.
 */
template <class Output> class TextFormatter {
public:
  /**
   * @brief Bindet einen Formatter an ein bestehendes Ausgabeziel.
   * @param output Referenz auf das Ausgabeziel. Das Objekt muss den Formatter überleben.
   */
  explicit TextFormatter(Output& output) : output(output) {}

  /**
   * @brief Schreibt Text ohne Abschluss-Null.
   * @param text Nullterminierter Text.
   * @return false bei Nullzeiger oder zu wenig Platz. Das Ziel bleibt dann unverändert.
   */
  bool print(const char* text) {
    if (!text) return false;
    const uint32_t free = output.GetFree();
    uint32_t length = 0;
    while (text[length]) {
      if (length == free) return false;
      ++length;
    }
    for (uint32_t i = 0; i < length; ++i) output.push(text[i]);
    return true;
  }

  /**
   * @brief Schreibt eine vorzeichenlose Dezimalzahl.
   * @param data Zu schreibender Wert.
   * @param size Mindestbreite in Zeichen. 0 schreibt ohne Auffüllung. Fehlende Stellen werden mit Leerzeichen aufgefüllt.
   * @param rightAligned true füllt links auf, false rechts.
   * @return false, wenn die ganze Zahl mit Auffüllung keinen Platz hat.
   */
  bool printU32(uint32_t data, uint32_t size, bool rightAligned) {
    char digits[10];
    uint32_t count = 0;
    do {
      digits[count++] = char('0' + data % 10u);
      data /= 10u;
    } while (data);

    uint32_t width = size > count ? size : count;
    if (output.GetFree() < width)
      return false;

    uint32_t padding = width - count;
    if (rightAligned)
      for (uint32_t i = 0; i < padding; ++i)
        output.push(' ');
    while (count)
      output.push(digits[--count]);
    if (!rightAligned)
      for (uint32_t i = 0; i < padding; ++i)
        output.push(' ');
    return true;
  }

  /**
   * @brief Schreibt eine endliche Fließkommazahl im Festkommaformat.
   * @param value Zu schreibender Wert.
   * @param total_digits Mindestbreite in Zeichen einschließlich Vorzeichen und Dezimalpunkt. 0 schreibt ohne Auffüllung.
   * @param post_digits Nachkommastellen von 0 bis 9. Genau halbe Werte werden von null weg gerundet.
   * @param rightAligned true füllt links auf, false rechts.
   * @return false bei NaN, Unendlich, unzulässigen Nachkommastellen oder Platzmangel.
   */
  bool printF32(float value, uint32_t total_digits, uint32_t post_digits, bool rightAligned) {
    const uint32_t bits = bitCopy<uint32_t>(value);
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
    uint16_t words[11];
    const uint32_t offset = uint32_t(shift) / 16u;
    // At most 45 significand bits before the 0..15-bit alignment shift.
    scaled <<= uint32_t(shift) % 16u;
    for (uint32_t i = 0; i < 11; ++i) {
      words[i] = i < offset ? 0 : uint16_t(scaled);
      if (i >= offset) scaled >>= 16;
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
    if (output.GetFree() < width)
      return false;
    uint32_t padding = width - length;
    if (rightAligned)
      for (uint32_t i = 0; i < padding; ++i)
        output.push(' ');
    if (negative)
      output.push('-');
    while (count) {
      if (post_digits && count == post_digits)
        output.push('.');
      output.push(digits[--count]);
    }
    if (!rightAligned)
      for (uint32_t i = 0; i < padding; ++i)
        output.push(' ');
    return true;
  }

  /**
   * @brief Formatiert eine Nachricht mit printf-Platzhaltern.
   * @param pattern Nullterminiertes Muster mit %d, %i, %u, %x, %X, %b, %f, %s, %c oder %%.
   * @param args Je ein typisiertes Argument pro Platzhalter. %% hat kein Argument.
   * @note Ohne Angabe verwendet %f sechs Nachkommastellen, zulässig sind 0 bis 9.
   * %08X füllt eine hexadezimale Ausgabe links mit Nullen bis zur Breite 8 auf.
   * - richtet links aus. Muster und Textargumente müssen während des Aufrufs stabil bleiben.
   * @return false bei Formatfehler, unpassendem Typ oder Platzmangel. Dann wird nichts geschrieben.
   * @code{.cpp}
   * TextFormatter(output).printf("ID=%08X, Wert=%.2f", uint32_t(42), 1.25f);
   * @endcode
   */
  template <typename... Args> bool printf(const char* pattern, Args... args) {
    if constexpr (sizeof...(Args) == 0) {
      return formatted(pattern, nullptr, 0, false);
    } else {
      const Argument values[] = {argument(args)...};
      return formatted(pattern, values, sizeof...(Args), false);
    }
  }

  /**
   * @brief Formatiert eine Nachricht mit Feldern in geschweiften Klammern.
   * @param pattern Nullterminiertes Muster mit Feldern wie {0} oder {1,8:F2}. Die optionale
   * Mindestbreite richtet bei positiver Angabe rechts aus, bei negativer links.
   * {{ und }} erzeugen einzelne Klammern. Ohne Typangabe ergibt sich das Format aus dem Argument.
   * D, X und B stehen für Dezimal-, Hex- und Binärzahlen. X8 schreibt mindestens acht
   * Hex-Ziffern in Großbuchstaben. F2 schreibt zwei Nachkommastellen (Standard 6, zulässig 0 bis 9).
   * @param args Typisierte Werte. {0} greift auf das erste Argument zu.
   * Leere Felder {} greifen nacheinander zu. Beide Indexarten sind pro Muster getrennt zu verwenden.
   * @note Muster und Textargumente müssen während des Aufrufs stabil bleiben.
   * @return false bei Formatfehler, unpassendem Typ oder Platzmangel. Dann wird nichts geschrieben.
   * @code{.cpp}
   * TextFormatter(output).format("ID={0:X8}, Wert={1:F2}", uint32_t(42), 1.25f);
   * @endcode
   */
  template <typename... Args> bool format(const char* pattern, Args... args) {
    if constexpr (sizeof...(Args) == 0) {
      return formatted(pattern, nullptr, 0, true);
    } else {
      const Argument values[] = {argument(args)...};
      return formatted(pattern, values, sizeof...(Args), true);
    }
  }

private:
  Output& output;
  uint32_t limit = 0, used = 0;
  bool emit = true;
  void beginOutput() {
    limit = output.GetFree();
    used = 0;
    emit = true;
  }
  uint32_t GetFree() const { return limit - used; }
  bool push(char value) {
    if (!GetFree()) return false;
    if (emit && !output.push(value)) return false;
    ++used;
    return true;
  }
  bool pushBlock(const char* text, uint32_t count) {
    if (count > GetFree()) return false;
    for (uint32_t i = 0; i < count; ++i) if (!push(text[i])) return false;
    return true;
  }
  // Typed arguments and field descriptions.
  enum class Kind : uint8_t { Integer, Real, Text, Character, Boolean };
  struct Argument {
    union {
      uint64_t number; // Magnitude for integers; IEEE bits for real values.
      const char* text;
    };
    Kind kind;
    bool negative;

    Argument(Kind kind, uint64_t number, bool negative = false)
      : number(number), kind(kind), negative(negative) {}
    explicit Argument(const char* text)
      : text(text), kind(Kind::Text), negative(false) {}
  };
  struct Field {
    uint32_t width = 0, precision = 0;
    char type = 0;
    bool left = false, zero = false, hasPrecision = false;
  };
  template <typename T> static Argument integer(T value) {
    // Arithmetic integral inputs only; other types need an explicit conversion.
    static_assert(sizeof(T) <= sizeof(uint64_t), "Unsupported format argument");
    const bool negative = T(-1) < T(0) && value < T(0);
    return {Kind::Integer, negative ? uint64_t(0) - uint64_t(value) : uint64_t(value), negative};
  }
  template <typename T> static Argument argument(T) = delete;
  // Fundamental types also cover long on targets where int32_t is int.
  static Argument argument(signed char value) { return integer(value); }
  static Argument argument(unsigned char value) { return integer(value); }
  static Argument argument(short value) { return integer(value); }
  static Argument argument(unsigned short value) { return integer(value); }
  static Argument argument(int value) { return integer(value); }
  static Argument argument(unsigned int value) { return integer(value); }
  static Argument argument(long value) { return integer(value); }
  static Argument argument(unsigned long value) { return integer(value); }
  static Argument argument(long long value) { return integer(value); }
  static Argument argument(unsigned long long value) { return integer(value); }
  static Argument argument(const char* value) { return Argument(value); }
  static Argument argument(char* value) { return argument(static_cast<const char*>(value)); }
  static Argument argument(bool value) { return {Kind::Boolean, uint64_t(value)}; }
  static Argument argument(char value) { return {Kind::Character, uint8_t(value)}; }
  static Argument argument(float value) { return argument(double(value)); }
  static Argument argument(double value) {
    const uint64_t bits = bitCopy<uint64_t>(value);
    return {Kind::Real, bits, (bits >> 63) != 0};
  }
  template <typename Bits, typename Real> static Bits bitCopy(Real value) {
    static_assert(sizeof(Bits) == sizeof(Real), "Requires IEEE binary32/binary64");
    Bits bits;
    const unsigned char* source = (const unsigned char*)&value;
    unsigned char* destination = (unsigned char*)&bits;
    for (uint32_t i = 0; i < sizeof(bits); ++i) destination[i] = source[i];
    return bits;
  }
  // Parsing, padding and text fields.
  static bool decimal(const char*& p, uint32_t& result) {
    result = 0;
    if (*p < '0' || *p > '9') return false;
    do {
      const uint32_t digit = uint32_t(*p++ - '0');
      if (result > (65535u - digit) / 10u) return false;
      result = result * 10u + digit;
    } while (*p >= '0' && *p <= '9');
    return true;
  }
  bool padding(uint32_t count, char value) {
    if (count > this->GetFree()) return false;
    while (count--) this->push(value);
    return true;
  }
  bool textField(const char* text, const Field& f) {
    if (!text || f.zero) return false;
    uint32_t count = 0;
    while ((!f.hasPrecision || count < f.precision) && text[count]) {
      if (count >= limit) return false;
      ++count;
    }
    const uint32_t width = f.width > count ? f.width : count;
    if (width > this->GetFree()) return false;
    if (!f.left) padding(width - count, ' ');
    this->pushBlock(text, count);
    if (f.left) padding(width - count, ' ');
    return true;
  }
  // Decimal limbs avoid 64-bit division/compiler runtime or floating-point math.
  // digits[] is little-endian decimal. Enough for binary64 max with 9 decimals.
  static bool realDigits(uint64_t bits, uint32_t places, char* digits, uint32_t& count) {
    const uint32_t exponent = uint32_t((bits >> 52) & 2047u);
    if (exponent == 2047u || places > 9) return false;
    uint64_t significand = bits & 0xFFFFFFFFFFFFFull;
    if (exponent) significand |= 0x10000000000000ull;
    int32_t shift = exponent ? int32_t(exponent) - 1075 : -1074;
    // At most 53 + 21 bits after multiplication by 5^places.
    constexpr uint32_t significandWords = 5;
    uint16_t limbs[significandWords];
    for (uint32_t i = 0; i < 4; ++i) limbs[i] = uint16_t(significand >> (16u * i));
    limbs[4] = 0;
    // value * 10^places = significand * 5^places * 2^(shift + places).
    for (uint32_t n = 0; n < places; ++n) {
      uint32_t carry = 0;
      for (uint32_t i = 0; i < significandWords; ++i) {
        const uint32_t product = uint32_t(limbs[i]) * 5u + carry;
        limbs[i] = uint16_t(product);
        carry = product >> 16;
      }
    }
    shift += int32_t(places);
    uint16_t words[68];
    uint32_t used;
    if (shift < 0) {
      const uint32_t discard = uint32_t(-shift);
      const uint32_t roundBit = discard - 1u;
      const bool roundUp = roundBit < 16u * significandWords &&
          ((limbs[roundBit / 16] >> (roundBit % 16)) & 1u);
      const uint32_t offset = discard / 16, rest = discard % 16;
      used = offset < significandWords ? significandWords - offset : 1;
      for (uint32_t i = 0; i < used; ++i) {
        const uint32_t from = i + offset;
        uint32_t part = from < significandWords ? uint32_t(limbs[from]) >> rest : 0;
        if (rest && from + 1 < significandWords)
          part |= uint32_t(limbs[from + 1]) << (16u - rest);
        words[i] = uint16_t(part);
      }
      if (roundUp) {
        uint32_t i = 0;
        while (i < used && ++words[i] == 0) ++i;
        if (i == used) words[used++] = 1;
      }
    } else {
      const uint32_t offset = uint32_t(shift) / 16, rest = uint32_t(shift) % 16;
      used = offset + significandWords + uint32_t(rest != 0);
      for (uint32_t i = 0; i < used; ++i) {
        uint32_t part = 0;
        if (i >= offset) {
          const uint32_t from = i - offset;
          if (from < significandWords) part = uint32_t(limbs[from]) << rest;
          if (rest && from) part |= uint32_t(limbs[from - 1]) >> (16u - rest);
        }
        words[i] = uint16_t(part);
      }
    }
    while (used > 1 && !words[used - 1]) --used;
    count = 0;
    do {
      uint32_t carry = 0;
      for (uint32_t i = used; i; --i) {
        const uint32_t part = (carry << 16) | words[i - 1];
        words[i - 1] = uint16_t(part / 10u);
        carry = part % 10u;
      }
      digits[count++] = char('0' + carry);
      while (used > 1 && !words[used - 1]) --used;
    } while (used > 1 || words[0]);
    while (count <= places) digits[count++] = '0';
    return true;
  }
  bool render(const Argument& a, Field f) {
    char type = f.type;
    if (!type) {
      if (a.kind == Kind::Text || a.kind == Kind::Boolean) type = 's';
      else if (a.kind == Kind::Character) type = 'c';
      else if (a.kind == Kind::Real) type = 'f';
      else type = 'd';
    }
    if (type == 's') {
      if (a.kind == Kind::Boolean) return textField(a.number ? "true" : "false", f);
      return a.kind == Kind::Text && textField(a.text, f);
    }
    if (type == 'c') {
      if ((a.kind != Kind::Character && a.kind != Kind::Integer) || a.negative || a.number > 255 || f.hasPrecision || f.zero) return false;
      const uint32_t width = f.width ? f.width : 1;
      if (width > this->GetFree()) return false;
      if (!f.left) padding(width - 1, ' ');
      this->push(char(a.number));
      if (f.left) padding(width - 1, ' ');
      return true;
    }
    char digits[320];
    uint32_t count = 0, places = 0;
    const bool real = type == 'f' || type == 'F';
    if (real) {
      places = f.hasPrecision ? f.precision : 6;
      if (a.kind != Kind::Real || !realDigits(a.number, places, digits, count)) return false;
    } else {
      if (a.kind != Kind::Integer) return false;
      uint32_t base = 10;
      if (type == 'x' || type == 'X') base = 16;
      else if (type == 'b' || type == 'B') base = 2;
      else if (type != 'd' && type != 'D' && type != 'i' && type != 'u') return false;
      if (a.negative && (base != 10 || type == 'u')) return false;
      uint16_t words[4];
      for (uint32_t i = 0; i < 4; ++i) words[i] = uint16_t(a.number >> (16u * i));
      bool more;
      do {
        uint32_t carry = 0;
        more = false;
        for (uint32_t i = 4; i; --i) {
          const uint32_t part = (carry << 16) | words[i - 1];
          words[i - 1] = uint16_t(part / base);
          carry = part % base;
          more = more || words[i - 1];
        }
        digits[count++] = carry < 10 ? char('0' + carry) : char((type == 'X' ? 'A' : 'a') + carry - 10);
      } while (more);
      // printf %.0d with zero prints no digits.
      if (f.hasPrecision && !f.precision && !a.number) count = 0;
    }
    const uint32_t zeroes = !real && f.hasPrecision && f.precision > count ? f.precision - count : 0;
    const uint32_t length = count + zeroes + uint32_t(a.negative) + uint32_t(real && places);
    const uint32_t width = f.width > length ? f.width : length;
    if (width > this->GetFree()) return false;
    const bool zeroPad = f.zero && !f.left && (real || !f.hasPrecision);
    if (!f.left && !zeroPad) padding(width - length, ' ');
    if (a.negative) this->push('-');
    if (zeroPad) padding(width - length, '0');
    padding(zeroes, '0');
    while (count) {
      if (real && places && count == places) this->push('.');
      this->push(digits[--count]);
    }
    if (f.left) padding(width - length, ' ');
    return true;
  }
  // Two-pass validation and output; scratch storage does not scale with the ring.
  bool formatted(const char* pattern, const Argument* args, uint32_t argc, bool braces) {
    if (!pattern) return false;
    // Inputs must remain stable for both passes. One producer; consumer may run.
    beginOutput();
    emit = false;
    if (!parse(pattern, args, argc, braces)) return false;
    emit = true; used = 0;
    return parse(pattern, args, argc, braces);
  }

  static bool printfField(const char*& p, Field& field) {
    while (*p == '-' || *p == '0') {
      if (*p == '-') field.left = true;
      else field.zero = true;
      ++p;
    }
    if (*p >= '0' && *p <= '9' && !decimal(p, field.width)) return false;
    if (*p == '.') {
      ++p;
      field.hasPrecision = true;
      if (*p >= '0' && *p <= '9' && !decimal(p, field.precision)) return false;
    }
    const bool integerLength = *p == 'l';
    if (integerLength) {
      ++p;
      if (*p == 'l') ++p;
    }
    if (!*p) return false;
    field.type = *p++;
    switch (field.type) {
      case 'd': case 'i': case 'u': case 'x': case 'X': case 'b': return true;
      case 'f': case 's': case 'c': return !integerLength;
      default: return false;
    }
  }

  static bool braceField(const char*& p, Field& field) {
    if (*p == ',') {
      ++p;
      if (*p == '-') { field.left = true; ++p; }
      if (!decimal(p, field.width)) return false;
    }
    if (*p == ':') {
      ++p;
      switch (*p) {
        case 'd': case 'D': case 'x': case 'X': case 'b': case 'B':
        case 'f': case 'F': case 's': case 'c': field.type = *p++; break;
        default: return false;
      }
      if (*p >= '0' && *p <= '9') {
        field.hasPrecision = true;
        if (!decimal(p, field.precision)) return false;
        // D0/X0 retain at least one digit, unlike printf %.0d.
        if (!field.precision && field.type != 'f' && field.type != 'F' && field.type != 's')
          field.precision = 1;
      }
    }
    if (*p != '}') return false;
    ++p;
    return true;
  }

  bool parse(const char* pattern, const Argument* args, uint32_t argc, bool braces) {
    uint32_t next = 0;
    bool autoIndex = false, explicitIndex = false;
    for (const char* p = pattern; *p;) {
      if (braces && (*p == '{' || *p == '}') && p[1] == *p) {
        if (!push(*p)) return false;
        p += 2;
        continue;
      }
      if ((braces && *p == '{') || (!braces && *p == '%')) {
        ++p;
        if (!braces && *p == '%') {
          if (!push(*p++)) return false;
          continue;
        }
        Field f;
        uint32_t index = next;
        if (braces) {
          if (*p >= '0' && *p <= '9') {
            if (autoIndex || !decimal(p, index)) return false;
            explicitIndex = true;
          } else {
            if (explicitIndex) return false;
            autoIndex = true;
            ++next;
          }
          if (!braceField(p, f)) return false;
        } else {
          ++next;
          if (!printfField(p, f)) return false;
        }
        if (index >= argc || !render(args[index], f)) return false;
      } else {
        if (braces && *p == '}') return false;
        if (!push(*p++)) return false;
      }
    }
    if (!braces && next != argc) return false;
    return true;
  }
};
