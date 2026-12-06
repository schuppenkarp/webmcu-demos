#pragma once
#include "Ring_Buffer.h"
#include "../text/TextFormatter.h"
#include "../text/TextParser.h"

/**
 * @brief Zeichen-Ringpuffer für einen Produzenten und einen Konsumenten.
 * @note Von TSize Plätzen sind TSize minus eins nutzbar.
 */
template <uint32_t TSize = 256> class StringBuffer : public RingBuffer<char, TSize> {
public:
  /** @brief Hängt nullterminierten Text ohne Abschluss-Null an. */
  bool print(const char* text) { return TextFormatter<StringBuffer>(*this).print(text); }

  /** @brief Hängt eine vorzeichenlose Dezimalzahl mit der angegebenen Mindestbreite an. */
  bool printU32(uint32_t value, uint32_t width, bool rightAligned) {
    return TextFormatter<StringBuffer>(*this).printU32(value, width, rightAligned);
  }
  /** @brief Hängt einen endlichen Float mit 0 bis 9 Nachkommastellen an. */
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
  /**
   * @brief Liest eine LF- oder CRLF-Zeile in typisierte Variablen.
   * @param pattern Erwartetes Muster mit Feldern wie %u, %f oder %s.
   * @param args Ausgabewerte passend zu den Feldern. Für %s ein char-Array übergeben.
   * @return Ok bei Erfolg. Incomplete oder Invalid erhalten Zeile und Ausgabewerte.
   */
  template <typename... Args> TextParser::Result scan(const char* pattern, Args&... args) {
    return TextParser::scanLine(*this, pattern, args...);
  }
  /**
   * @brief Liest eine vollständige Zeile ohne Zeilenende und ergänzt die Abschluss-Null.
   * @return NoSpace bei zu kleinem Ziel, Incomplete bei fehlendem LF.
   * In beiden Fällen bleibt die Eingabe im Puffer.
   */
  template <uint32_t N> TextParser::Result readLine(char (&buffer)[N]) {
    return TextParser::readLine(*this, buffer, N);
  }
  /** @brief Verwirft die nächste vollständige Zeile. Eine angefangene Zeile bleibt erhalten. */
  TextParser::Result discardLine() { return TextParser::discardLine(*this); }

  /** @brief Liest bis zu bufferSize rohe Zeichen ohne abschließende Null. */
  int ReadAllText(char* buffer, int bufferSize) {
    if (!buffer || bufferSize <= 0) return 0;
    return this->popBlock(buffer, bufferSize > 65535 ? 65535 : bufferSize);
  }
};
