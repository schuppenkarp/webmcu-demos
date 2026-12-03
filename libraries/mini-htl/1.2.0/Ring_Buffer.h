#pragma once
#include <stdint.h>

// Single producer / single consumer, including foreground/interrupt use.
// One slot remains unused. No dynamic allocation or C++ standard library.
template <typename T, unsigned int TSize> class RingBuffer {
  static_assert(TSize >= 2 && TSize <= 65535, "Invalid buffer size");

public:
  bool push(T value) {
    uint32_t w = load(&writeIndex, __ATOMIC_RELAXED);
    uint32_t next = (w + 1) % TSize;
    if (next == load(&readIndex, __ATOMIC_ACQUIRE))
      return false;
    data[w] = value;
    store(&writeIndex, next, __ATOMIC_RELEASE);
    return true;
  }
  // Consumer only: inspect without releasing the slot (CAN backpressure).
  bool peek(T* value) const {
    if (!value) return false;
    uint32_t r = load(&readIndex, __ATOMIC_RELAXED);
    if (r == load(&writeIndex, __ATOMIC_ACQUIRE)) return false;
    *value = data[r];
    return true;
  }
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
  bool pushBlock(const T* values, uint16_t length) {
    if ((!values && length) || GetFree() < length)
      return false;
    for (uint16_t i = 0; i < length; ++i)
      push(values[i]);
    return true;
  }
  uint16_t popBlock(T* values, uint16_t length) {
    if (!values)
      return 0;
    uint16_t n = 0;
    while (n < length && pop(&values[n]))
      ++n;
    return n;
  }
  uint32_t GetDataCount() const {
    uint32_t r = load(&readIndex, __ATOMIC_ACQUIRE);
    uint32_t w = load(&writeIndex, __ATOMIC_ACQUIRE);
    return (w + TSize - r) % TSize;
  }
  uint32_t GetFree() const {
    return TSize - 1 - GetDataCount();
  }
  // Consumer only; discard everything published by the producer so far.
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
