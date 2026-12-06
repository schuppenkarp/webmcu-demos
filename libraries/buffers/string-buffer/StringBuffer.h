#pragma once
#include "Ring_Buffer.h"
#include "../text/TextFormatter.h"
#include "../text/TextParser.h"

/**
 * @brief Zeichen-Ringpuffer für einen Produzenten und einen Konsumenten.
 * @tparam TSize Speicherplätze für Zeichen. Standard ist 256, davon sind 255 nutzbar.
 * @note Ein neuer Puffer ist leer. Generell sind TSize minus eins Plätze nutzbar.
 */
template <uint32_t TSize = 256> class StringBuffer : public RingBuffer<char, TSize> {
public:
  /**
   * @brief Hängt nullterminierten Text ohne Abschluss-Null an.
   * @param text Nullterminierter Text.
   * @return true bei Erfolg. Bei Nullzeiger oder Platzmangel bleibt der Puffer unverändert.
   */
  bool print(const char* text) { return TextFormatter<StringBuffer>(*this).print(text); }

  /**
   * @brief Hängt eine vorzeichenlose Dezimalzahl an.
   * @param value Zu schreibender Wert.
   * @param width Mindestbreite einschließlich Auffüllung mit Leerzeichen.
   * @param rightAligned true füllt links auf, false rechts.
   * @return false, wenn die ganze Zahl mit Auffüllung keinen Platz hat.
   */
  bool printU32(uint32_t value, uint32_t width, bool rightAligned) {
    return TextFormatter<StringBuffer>(*this).printU32(value, width, rightAligned);
  }
  /**
   * @brief Hängt eine Fließkommazahl im Festkommaformat an.
   * @param value Endlicher Wert.
   * @param width Mindestbreite einschließlich Vorzeichen und Dezimalpunkt.
   * @param decimals Anzahl der Nachkommastellen von 0 bis 9.
   * @param rightAligned true füllt links auf, false rechts.
   * @return false bei NaN, Unendlich, unzulässigen Nachkommastellen oder Platzmangel.
   */
  bool printF32(float value, uint32_t width, uint32_t decimals, bool rightAligned) {
    return TextFormatter<StringBuffer>(*this).printF32(value, width, decimals, rightAligned);
  }
  /**
   * @brief Schreibt eine Nachricht mit printf-Platzhaltern.
   * @param pattern Muster mit %d, %i, %u, %x, %X, %b, %f, %s, %c oder %%.
   * %.2f schreibt zwei Nachkommastellen, %08X füllt Hex-Ziffern mit Nullen auf.
   * @param args Je ein typisiertes Argument pro Platzhalter. %% hat kein Argument.
   * @note Ohne Angabe verwendet %f sechs Nachkommastellen. Die zulässige Präzision ist 0 bis 9.
   * @return false bei ungültigem Format, unpassendem Typ oder zu wenig Platz. Der Puffer bleibt dann unverändert.
   * @code{.cpp}
   * tx.printf("ID=%08X, Wert=%.2f\r\n", uint32_t(42), 1.25f);
   * @endcode
   */
  template <typename... Args> bool printf(const char* pattern, Args... args) {
    return TextFormatter<StringBuffer>(*this).printf(pattern, args...);
  }
  /**
   * @brief Schreibt eine Nachricht mit Feldern in geschweiften Klammern.
   * @param pattern Felder wie {0} oder {1,8:F2}. F2 schreibt zwei Nachkommastellen,
   * X8 schreibt mindestens acht Hex-Ziffern in Großbuchstaben. Die optionale Breite
   * richtet bei positivem Wert rechts aus, bei negativem links.
   * @param args Werte für die Felder. {0} ist das erste Argument, {} zählt automatisch weiter.
   * @note Automatische und explizite Indizes werden in getrennten Mustern verwendet.
   * {{ und }} erzeugen einzelne Klammern. F ohne Präzisionsangabe verwendet sechs Nachkommastellen.
   * @return false bei ungültigem Format, unpassendem Typ oder zu wenig Platz. Der Puffer bleibt dann unverändert.
   * @code{.cpp}
   * tx.format("CH{0}: {1:F2}\r\n", uint32_t(3), 1.25f);
   * @endcode
   */
  template <typename... Args> bool format(const char* pattern, Args... args) {
    return TextFormatter<StringBuffer>(*this).format(pattern, args...);
  }
  /**
   * @brief Liest eine LF- oder CRLF-Zeile in typisierte Variablen.
   * @param pattern Erwartetes Muster mit Feldern wie %u, %f oder %s.
   * @param args Ausgabewerte passend zu den Feldern. Für %s ein char-Array übergeben.
   * @return Ok, wenn die Zeile eingelesen und entfernt wurde. Incomplete bei
   * fehlendem LF und Invalid bei einem Fehler erhalten Zeile und Ausgabewerte.
   * @note Bei Invalid kann discardLine() die fehlerhafte Zeile überspringen.
   * @code{.cpp}
   * uint32_t kanal;
   * float wert;
   * auto status = rx.scan("%u %f", kanal, wert);
   * @endcode
   */
  template <typename... Args> TextParser::Result scan(const char* pattern, Args&... args) {
    return TextParser::scanLine(*this, pattern, args...);
  }
  /**
   * @brief Liest eine vollständige Zeile ohne Zeilenende und ergänzt die Abschluss-Null.
   * @param buffer Zeichenfeld mit Platz für den Text und die Abschluss-Null.
   * @return Ok, wenn die Zeile gelesen und aus dem Puffer entfernt wurde.
   * NoSpace bei zu kleinem Ziel und Incomplete bei fehlendem LF erhalten Eingabe und Ziel.
   */
  template <uint32_t N> TextParser::Result readLine(char (&buffer)[N]) {
    return TextParser::readLine(*this, buffer, N);
  }
  /**
   * @brief Verwirft die erste vollständige Zeile einschließlich ihres LF-Zeilenendes.
   * @return Ok, wenn eine Zeile entfernt wurde. Ohne LF bleibt die Eingabe erhalten und die Funktion liefert Incomplete.
   * @note Nach Invalid von scan() kann damit die fehlerhafte Zeile übersprungen werden.
   * @code{.cpp}
   * uint32_t wert;
   * if (rx.scan("%u", wert) == TextParser::Result::Invalid) rx.discardLine();
   * @endcode
   */
  TextParser::Result discardLine() { return TextParser::discardLine(*this); }

  /**
   * @brief Entnimmt rohe Zeichen, auch aus einer unvollständigen Zeile, ohne Abschluss-Null.
   * @param buffer Ausgabefeld für die gelesenen Zeichen.
   * @param bufferSize Maximale Anzahl zu lesender Zeichen. Pro Aufruf werden höchstens 65535 entnommen.
   * @return Anzahl entnommener Zeichen oder null bei leerem Puffer oder ungültigem Ziel.
   */
  int ReadAllText(char* buffer, int bufferSize) {
    if (!buffer || bufferSize <= 0) return 0;
    return this->popBlock(buffer, bufferSize > 65535 ? 65535 : bufferSize);
  }
};
