#pragma once

// Compensated float accumulator. Keep the correction when copying or adding.
// Do not compile with reassociating floating-point options such as -ffast-math.
class FloatIntegrator {
public:
  volatile float value = 0.0f;
  volatile float rest = 0.0f;

  float add(float increment) {
    float previous = value;
    value = value + increment + rest;
    rest = rest + increment - (value - previous);
    return value;
  }

  FloatIntegrator& operator=(float initialValue) {
    value = initialValue;
    rest = 0.0f;
    return *this;
  }

  FloatIntegrator operator+(float increment) const {
    FloatIntegrator result = *this;
    result.add(increment);
    return result;
  }

  FloatIntegrator& operator+=(float increment) {
    add(increment);
    return *this;
  }

  FloatIntegrator operator-(float decrement) const {
    FloatIntegrator result = *this;
    result.add(-decrement);
    return result;
  }

  FloatIntegrator& operator-=(float decrement) {
    add(-decrement);
    return *this;
  }

  bool operator<(float limit) const {
    // Compare the main value only; skip correction arithmetic for speed.
    return value < limit;
  }

  bool operator>(float limit) const {
    return value > limit;
  }

  bool operator<=(float limit) const {
    return value <= limit;
  }

  bool operator>=(float limit) const {
    return value >= limit;
  }
};
