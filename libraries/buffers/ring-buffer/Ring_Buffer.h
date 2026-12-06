#pragma once
#include <stdint.h>

/**
 * @brief Ringpuffer mit fester Kapazität für einen Produzenten und einen Konsumenten.
 * @tparam T Typ eines Pufferelements.
 * @tparam TSize Anzahl der Speicherplätze. TSize minus eins davon sind nutzbar.
 * @note Produzent und Konsument dürfen in unterschiedlichen Ausführungskontexten
 * laufen, etwa im UART-Interrupt und in der Hauptschleife.
 */
template <typename T, unsigned int TSize> class RingBuffer {
  static_assert(TSize >= 2 && TSize <= 65535, "Invalid buffer size");

public:
  /** @brief Hängt als Produzent einen Wert an. Gibt bei vollem Puffer false zurück. */
  bool push(T value) {
    uint32_t w = load(&writeIndex, __ATOMIC_RELAXED);
    uint32_t next = (w + 1) % TSize;
    if (next == load(&readIndex, __ATOMIC_ACQUIRE))
      return false;
    data[w] = value;
    store(&writeIndex, next, __ATOMIC_RELEASE);
    return true;
  }
  /** @brief Liest als Konsument den ersten Wert, ohne ihn zu entfernen. */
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
   * @return false, wenn das Ziel fehlt oder der Wert noch nicht verfügbar ist.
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
   * @brief Entfernt als Konsument count Werte in einem Schritt.
   * @return false, wenn weniger Werte verfügbar sind. Der Puffer bleibt dann erhalten.
   */
  bool discard(uint32_t count) {
    const uint32_t r = load(&readIndex, __ATOMIC_RELAXED);
    const uint32_t w = load(&writeIndex, __ATOMIC_ACQUIRE);
    if (count > (w + TSize - r) % TSize) return false;
    store(&readIndex, (r + count) % TSize, __ATOMIC_RELEASE);
    return true;
  }
  /** @brief Entnimmt als Konsument den nächsten Wert. Bei false bleibt das Ziel unverändert. */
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
  /** @brief Hängt als Produzent einen Block an, wenn der gesamte Block hineinpasst. */
  bool pushBlock(const T* values, uint16_t length) {
    if ((!values && length) || GetFree() < length)
      return false;
    for (uint16_t i = 0; i < length; ++i)
      push(values[i]);
    return true;
  }
  /** @brief Entnimmt bis zu length Werte und liefert die tatsächlich gelesene Anzahl. */
  uint16_t popBlock(T* values, uint16_t length) {
    if (!values)
      return 0;
    uint16_t n = 0;
    while (n < length && pop(&values[n]))
      ++n;
    return n;
  }
  /** @brief Liefert die Anzahl der derzeit belegten Plätze. */
  uint32_t GetDataCount() const {
    uint32_t r = load(&readIndex, __ATOMIC_ACQUIRE);
    uint32_t w = load(&writeIndex, __ATOMIC_ACQUIRE);
    return (w + TSize - r) % TSize;
  }
  /** @brief Liefert die Anzahl der derzeit freien Plätze. */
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
