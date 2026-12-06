#pragma once
#include <stdint.h>

/**
 * @brief Ringpuffer mit fester Kapazität für einen Produzenten und einen Konsumenten.
 * @tparam T Typ eines Pufferelements.
 * @tparam TSize Anzahl der Speicherplätze von 2 bis 65535. TSize minus eins davon sind nutzbar.
 * @note Ein neuer Puffer ist leer. Produzent und Konsument dürfen in unterschiedlichen
 * Ausführungskontexten laufen, etwa im UART-Interrupt und in der Hauptschleife.
 */
template <typename T, unsigned int TSize> class RingBuffer {
  static_assert(TSize >= 2 && TSize <= 65535, "Invalid buffer size");

public:
  /**
   * @brief Hängt als Produzent einen Wert an.
   * @param value Wert, der in den Puffer kopiert wird.
   * @return true bei Erfolg oder false bei vollem Puffer.
   */
  bool push(T value) {
    uint32_t w = load(&writeIndex, __ATOMIC_RELAXED);
    uint32_t next = (w + 1) % TSize;
    if (next == load(&readIndex, __ATOMIC_ACQUIRE))
      return false;
    data[w] = value;
    store(&writeIndex, next, __ATOMIC_RELEASE);
    return true;
  }
  /**
   * @brief Liest als Konsument den ersten Wert, ohne ihn zu entfernen.
   * @param value Ausgabeposition für einen Wert.
   * @return true bei Erfolg. Bei leerem Puffer oder Nullzeiger liefert die Methode false.
   */
  bool peek(T* value) const {
    if (!value) return false;
    uint32_t r = load(&readIndex, __ATOMIC_RELAXED);
    if (r == load(&writeIndex, __ATOMIC_ACQUIRE)) return false;
    *value = data[r];
    return true;
  }
  /**
   * @brief Liest als Konsument einen Wert, ohne ihn zu entfernen.
   * @param offset Abstand zur aktuellen Leseposition in Elementen. Null liest den ersten Wert.
   * @param value Ausgabeposition für einen Wert.
   * @return true bei Erfolg. Bei Nullzeiger oder nicht verfügbarem Offset liefert die Methode false.
   */
  bool peekAt(uint32_t offset, T* value) const {
    if (!value) return false;
    const uint32_t r = load(&readIndex, __ATOMIC_RELAXED);
    const uint32_t w = load(&writeIndex, __ATOMIC_ACQUIRE);
    if (offset >= (w + TSize - r) % TSize) return false;
    *value = data[(r + offset) % TSize];
    return true;
  }
  /**
   * @brief Entfernt als Konsument mehrere Werte in einem Schritt.
   * @param count Anzahl der zu entfernenden Elemente. Null ist zulässig.
   * @return true bei Erfolg. Bei zu wenigen Elementen liefert die Methode false und erhält den Pufferinhalt.
   */
  bool discard(uint32_t count) {
    const uint32_t r = load(&readIndex, __ATOMIC_RELAXED);
    const uint32_t w = load(&writeIndex, __ATOMIC_ACQUIRE);
    if (count > (w + TSize - r) % TSize) return false;
    store(&readIndex, (r + count) % TSize, __ATOMIC_RELEASE);
    return true;
  }
  /**
   * @brief Entnimmt als Konsument den nächsten Wert.
   * @param value Ausgabeposition für einen Wert.
   * @return true bei Erfolg. Bei leerem Puffer oder Nullzeiger liefert die Methode false.
   */
  bool pop(T* value) {
    if (!value)
      return false;
    uint32_t r = load(&readIndex, __ATOMIC_RELAXED);
    if (r == load(&writeIndex, __ATOMIC_ACQUIRE))
      return false;
    *value = data[r];
    store(&readIndex, (r + 1) % TSize, __ATOMIC_RELEASE);
    return true;
  }
  /**
   * @brief Hängt als Produzent einen Block an, wenn der gesamte Block hineinpasst.
   * @param values Quelle mit mindestens length lesbaren Elementen. Null ist bei Länge 0 zulässig.
   * @param length Anzahl der zu kopierenden Elemente.
   * @return true bei Erfolg oder leerem Block. Bei ungültiger Quelle oder Platzmangel bleibt der Puffer unverändert und die Methode liefert false.
   * @note Der Konsument kann die einzeln veröffentlichten Elemente bereits während des Kopierens lesen.
   */
  bool pushBlock(const T* values, uint16_t length) {
    if ((!values && length) || GetFree() < length)
      return false;
    for (uint16_t i = 0; i < length; ++i)
      push(values[i]);
    return true;
  }
  /**
   * @brief Entnimmt als Konsument bis zu length Werte.
   * @param values Ziel mit Platz für mindestens length Elemente.
   * @param length Obergrenze für die Anzahl der Elemente.
   * @return Anzahl entnommener Elemente. Bei leerem Puffer, Länge 0 oder Nullzeiger ist sie 0.
   */
  uint16_t popBlock(T* values, uint16_t length) {
    if (!values)
      return 0;
    uint16_t n = 0;
    while (n < length && pop(&values[n]))
      ++n;
    return n;
  }
  /**
   * @brief Ermittelt die Anzahl der belegten Plätze.
   * @return Elementanzahl von 0 bis TSize minus eins. Parallele Zugriffe können den Stand ändern.
   */
  uint32_t GetDataCount() const {
    uint32_t r = load(&readIndex, __ATOMIC_ACQUIRE);
    uint32_t w = load(&writeIndex, __ATOMIC_ACQUIRE);
    return (w + TSize - r) % TSize;
  }
  /**
   * @brief Ermittelt die Anzahl der freien nutzbaren Plätze.
   * @return Elementanzahl von 0 bis TSize minus eins.
   */
  uint32_t GetFree() const {
    return TSize - 1 - GetDataCount();
  }
  /** @brief Verwirft als Konsument alle zu diesem Zeitpunkt veröffentlichten Werte. */
  void clear() {
    store(&readIndex, load(&writeIndex, __ATOMIC_ACQUIRE), __ATOMIC_RELEASE);
  }

private:
  static uint32_t load(const uint32_t* p, int order) {
    return __atomic_load_n(p, order);
  }
  static void store(uint32_t* p, uint32_t value, int order) {
    __atomic_store_n(p, value, order);
  }
  alignas(4) uint32_t readIndex = 0, writeIndex = 0;
  T data[TSize];
};
