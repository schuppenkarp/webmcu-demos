# Hardware-independent helpers

Units.hpp provides constant SI scaling factors, including Hz, kHz, MHz,
seconds, and baud-rate factors. Applications import the Units namespace explicitly.

FloatIntegrator.hpp provides compensated float accumulation with =, +, +=, -, -=,
<, <=, and >=. Comparisons use value only. Accumulator expressions retain value and rest; float assignment resets
the correction. The complete class is implemented in FloatIntegrator.hpp.
