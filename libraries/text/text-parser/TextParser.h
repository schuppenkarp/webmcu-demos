#pragma once
#include <float.h>
#include <stdint.h>

/**
 * @brief Liest typisierte Werte aus Strings und zeilenbasierten Eingabepuffern.
 * @note Eingabe und Muster bleiben während beider Durchläufe stabil. Ausgabeziele
 * dürfen weder den Eingabetext noch das Muster überlappen.
 */
class TextParser {
public:
  enum class Result : uint8_t {
    Ok,         ///< Eingabe vollständig gelesen.
    Incomplete, ///< Die Zeile endet noch nicht mit LF.
    Invalid,    ///< Eingabe und Muster passen nicht zusammen.
    NoSpace,    ///< Das Ziel für den Zeilentext ist zu klein.
  };

  /**
   * @brief Prüft den gesamten Text und liest die Werte in args ein.
   * @param text Nullterminierter Eingabetext. Abschließender Leerraum ist erlaubt.
   * @param pattern Nullterminiertes Muster mit %d, %i, %u, %x, %X, %b, %f, %s, %c
   * oder %% für ein Prozentzeichen. Leerraum im Muster passt auf beliebig viel Leerraum.
   * @param args Je eine Ausgabereferenz pro Feld. Ganzzahlen verwenden intN_t/uintN_t (8 bis 64 Bit).
   * %f schreibt float oder double und akzeptiert Dezimalpunkt und optionalen Exponenten.
   * %c schreibt ein char einschließlich Leerzeichen. %s schreibt ein nicht leeres Wort in
   * ein char-Array mit Platz für die Abschluss-Null.
   * @return Ok bei Erfolg. Bei Invalid, etwa bei Typfehler oder Überlauf, bleiben alle Ausgabewerte unverändert.
   * @code{.cpp}
   * uint32_t kanal;
   * float wert;
   * TextParser::scan("3 1.25", "%u %f", kanal, wert);
   * @endcode
   */
  template <class... Args>
  static Result scan(const char* text, const char* pattern, Args&... args) {
    if (!text) return Result::Invalid;
    return scanSource(CString{text}, pattern, args...);
  }

  /**
   * @brief Liest Werte aus einer LF- oder CRLF-Zeile und entfernt sie bei Erfolg.
   * @tparam Input Bietet GetDataCount(), peekAt(offset, &zeichen) und discard(anzahl).
   * @param input Eingabepuffer. Es wird jeweils die erste vollständige Zeile gelesen.
   * @param pattern Erwartetes Muster, wie bei scan().
   * @param args Ausgabereferenzen passend zum Muster.
   * @return Ok bei Erfolg. Bei Incomplete oder Invalid bleiben Puffer und Ausgabewerte unverändert.
   * @note Nur der Konsument ruft diese Methode auf. Der Produzent darf parallel Daten anhängen.
   */
  template <class Input, class... Args>
  static Result scanLine(Input& input, const char* pattern, Args&... args) {
    uint32_t length;
    if (!findLine(input, length)) return Result::Incomplete;
    const Result result = scanSource(BufferLine<Input>{input, length}, pattern, args...);
    if (result == Result::Ok) input.discard(length + 1);
    return result;
  }

  /**
   * @brief Liest eine Zeile ohne Zeilenende und ergänzt die Abschluss-Null.
   * @tparam Input Bietet GetDataCount(), peekAt(offset, &zeichen) und discard(anzahl).
   * @param input Eingabepuffer mit LF- oder CRLF-Zeilen.
   * @param output Ziel für die gelesene Zeile.
   * @param capacity Kapazität des Ausgabefelds einschließlich Abschluss-Null.
   * @return Ok nach dem Entnehmen der Zeile. NoSpace bei zu kleinem Ziel oder Nullzeiger.
   * Incomplete bei fehlendem LF. Beide Fehler lassen Eingabe und Ziel unverändert.
   * @note Nur der Konsument ruft diese Methode auf. Der Produzent darf parallel Daten anhängen.
   */
  template <class Input>
  static Result readLine(Input& input, char* output, uint32_t capacity) {
    if (!output || !capacity) return Result::NoSpace;
    uint32_t length;
    if (!findLine(input, length)) return Result::Incomplete;

    char last;
    uint32_t textLength = length;
    if (length && input.peekAt(length - 1, &last) && last == '\r') --textLength;
    if (textLength >= capacity) return Result::NoSpace;
    for (uint32_t i = 0; i < textLength; ++i) input.peekAt(i, &output[i]);
    output[textLength] = '\0';
    input.discard(length + 1);
    return Result::Ok;
  }

  /**
   * @brief Verwirft die erste vollständige Zeile einschließlich ihres LF-Zeilenendes.
   * @tparam Input Bietet GetDataCount(), peekAt(offset, &zeichen) und discard(anzahl).
   * @param input Eingabepuffer. Nachfolgende Zeilen bleiben im Puffer.
   * @return Ok, wenn eine Zeile entfernt wurde. Ohne LF bleibt die Eingabe erhalten und die Funktion liefert Incomplete.
   * @note Nach Invalid von scanLine() kann der Konsument damit die fehlerhafte Zeile überspringen.
   */
  template <class Input> static Result discardLine(Input& input) {
    uint32_t length;
    if (!findLine(input, length)) return Result::Incomplete;
    input.discard(length + 1);
    return Result::Ok;
  }

private:
  // Eingabezugriff für Text und Ringpuffer.
  struct CString {
    const char* text;
    char at(uint32_t pos) const { return text[pos]; }
    bool end(uint32_t pos) const { return text[pos] == '\0'; }
  };

  template <class Input> struct BufferLine {
    const Input& input;
    uint32_t length;
    char at(uint32_t pos) const {
      char value = '\0';
      if (pos < length) input.peekAt(pos, &value);
      return value;
    }
    bool end(uint32_t pos) const { return pos == length; }
  };

  template <class Input> static bool findLine(const Input& input, uint32_t& length) {
    const uint32_t count = input.GetDataCount();
    for (length = 0; length < count; ++length) {
      char value;
      if (input.peekAt(length, &value) && value == '\n') return true;
    }
    return false;
  }

  static bool whitespace(char c) { return c == ' ' || (c >= '\t' && c <= '\r'); }

  template <class Source> struct Cursor {
    const Source& source;
    uint32_t pos = 0;
    char peek() const { return source.at(pos); }
    void skipSpace() { while (whitespace(peek())) ++pos; }
  };

  // Musterabgleich und Übernahme der Werte.
  template <class Source, class... Args>
  static Result scanSource(const Source& source, const char* pattern, Args&... args) {
    if (!pattern || !parse(source, pattern, false, args...)) return Result::Invalid;
    parse(source, pattern, true, args...);
    return Result::Ok;
  }

  template <class Source, class... Args>
  static bool parse(const Source& source, const char* pattern, bool store, Args&... args) {
    Cursor<Source> cursor{source};
    if (!(nextField(cursor, pattern, store, args) && ...) ||
        !literals(cursor, pattern) || *pattern) return false;
    cursor.skipSpace();
    return source.end(cursor.pos);
  }

  template <class Source>
  static bool literals(Cursor<Source>& cursor, const char*& pattern) {
    while (*pattern) {
      if (*pattern == '%') {
        if (pattern[1] != '%') break;
        ++pattern;
      }
      if (whitespace(*pattern)) cursor.skipSpace();
      else if (*pattern != cursor.peek()) return false;
      else ++cursor.pos;
      ++pattern;
    }
    return true;
  }

  template <class Source, typename T>
  static bool nextField(Cursor<Source>& cursor, const char*& pattern, bool store, T& out) {
    if (!literals(cursor, pattern) || *pattern != '%' || !pattern[1]) return false;
    ++pattern;
    const char type = *pattern++;
    if (type != 'c') cursor.skipSpace();
    return field(cursor, type, store, out);
  }

  // Typisierte Felder.
  static uint32_t digit(char c) {
    if (c >= '0' && c <= '9') return uint32_t(c - '0');
    if (c >= 'A' && c <= 'F') return uint32_t(c - 'A') + 10;
    if (c >= 'a' && c <= 'f') return uint32_t(c - 'a') + 10;
    return 16;
  }

  template <class Source, typename Integer>
  static bool integerField(Cursor<Source>& cursor, char type, bool store, Integer& out) {
    uint32_t base;
    switch (type) {
      case 'd': case 'i': case 'u': base = 10; break;
      case 'x': case 'X': base = 16; break;
      case 'b': base = 2; break;
      default: return false;
    }

    constexpr bool signedType = Integer(-1) < Integer(0);
    constexpr uint32_t bits = sizeof(Integer) * 8;
    const bool negative = cursor.peek() == '-';
    if (negative && (!signedType || (type != 'd' && type != 'i'))) return false;
    if (negative || cursor.peek() == '+') ++cursor.pos;

    if (base != 10 && cursor.peek() == '0') {
      ++cursor.pos;
      const char prefix = cursor.peek();
      if ((base == 16 && (prefix == 'x' || prefix == 'X')) ||
          (base == 2 && (prefix == 'b' || prefix == 'B'))) ++cursor.pos;
      else --cursor.pos;
    }

    const uint64_t limit = signedType
      ? (uint64_t(1) << (bits - 1)) - uint64_t(!negative)
      : UINT64_MAX >> (64 - bits);
    const uint64_t maxBefore = limit / base;
    const uint32_t maxDigit = uint32_t(limit % base);
    uint64_t value = 0;
    const uint32_t start = cursor.pos;
    for (uint32_t d = digit(cursor.peek()); d < base; d = digit(cursor.peek())) {
      if (value > maxBefore || (value == maxBefore && d > maxDigit)) return false;
      value = value * base + d;
      ++cursor.pos;
    }
    if (cursor.pos == start) return false;
    if (store) out = negative && value ? Integer(-1 - int64_t(value - 1)) : Integer(value);
    return true;
  }

  template <class S> static bool field(Cursor<S>& c, char t, bool s, int8_t& v) { return integerField(c, t, s, v); }
  template <class S> static bool field(Cursor<S>& c, char t, bool s, uint8_t& v) { return integerField(c, t, s, v); }
  template <class S> static bool field(Cursor<S>& c, char t, bool s, int16_t& v) { return integerField(c, t, s, v); }
  template <class S> static bool field(Cursor<S>& c, char t, bool s, uint16_t& v) { return integerField(c, t, s, v); }
  template <class S> static bool field(Cursor<S>& c, char t, bool s, int32_t& v) { return integerField(c, t, s, v); }
  template <class S> static bool field(Cursor<S>& c, char t, bool s, uint32_t& v) { return integerField(c, t, s, v); }
  template <class S> static bool field(Cursor<S>& c, char t, bool s, int64_t& v) { return integerField(c, t, s, v); }
  template <class S> static bool field(Cursor<S>& c, char t, bool s, uint64_t& v) { return integerField(c, t, s, v); }

  template <class Source> static bool field(Cursor<Source>& c, char type, bool store, char& out) {
    if (type != 'c' || !c.peek()) return false;
    if (store) out = c.peek();
    ++c.pos;
    return true;
  }

  template <class Source, uint32_t N>
  static bool field(Cursor<Source>& c, char type, bool store, char (&out)[N]) {
    if (type != 's') return false;
    const uint32_t start = c.pos;
    while (c.peek() && !whitespace(c.peek())) {
      if (c.pos - start == N - 1) return false;
      ++c.pos;
    }
    if (c.pos == start) return false;
    if (store) {
      const uint32_t length = c.pos - start;
      for (uint32_t i = 0; i < length; ++i) out[i] = c.source.at(start + i);
      out[length] = '\0';
    }
    return true;
  }

  // Dezimalzahlen mit optionalem Exponenten, ohne libc-Konvertierung.
  template <class Source>
  static bool decimalExponent(Cursor<Source>& c, int32_t& exponent) {
    if (c.peek() != 'E' && c.peek() != 'e') return true;
    ++c.pos;
    const bool negative = c.peek() == '-';
    if (negative || c.peek() == '+') ++c.pos;
    if (digit(c.peek()) >= 10) return false;
    int32_t power = 0;
    while (digit(c.peek()) < 10) {
      if (power > 10000) return false;
      power = power * 10 + int32_t(digit(c.peek()));
      ++c.pos;
    }
    exponent += negative ? -power : power;
    return true;
  }

  template <class Source, typename Real>
  static bool realField(Cursor<Source>& c, char type, bool store, Real& out, double limit) {
    if (type != 'f') return false;
    const bool negative = c.peek() == '-';
    if (negative || c.peek() == '+') ++c.pos;

    bool point = false, anyDigit = false;
    uint64_t significand = 0;
    uint32_t kept = 0;
    int32_t power = 0;
    while (true) {
      if (c.peek() == '.' && !point) {
        point = true;
        ++c.pos;
        continue;
      }
      const uint32_t d = digit(c.peek());
      if (d >= 10) break;
      anyDigit = true;
      if (kept < 19) {
        significand = significand * 10 + d;
        if (significand) ++kept;
        if (point) --power;
      } else if (!point) ++power;
      ++c.pos;
    }
    if (!anyDigit || !decimalExponent(c, power)) return false;
    if (!significand) {
      if (store) out = negative ? Real(-0.0) : Real(0.0);
      return true;
    }
    if (power < -350 || power > 308) return false;
    double value = double(significand);
    while (power >= 16) { value *= 1e16; power -= 16; }
    while (power <= -16) { value *= 1e-16; power += 16; }
    while (power > 0) { value *= 10; --power; }
    while (power < 0) { value *= 0.1; ++power; }
    if (value > limit) return false;
    const Real result = Real(value);
    if (!result) return false;
    if (store) out = negative ? -result : result;
    return true;
  }

  template <class S> static bool field(Cursor<S>& c, char t, bool s, float& v) { return realField(c, t, s, v, FLT_MAX); }
  template <class S> static bool field(Cursor<S>& c, char t, bool s, double& v) { return realField(c, t, s, v, DBL_MAX); }
};
