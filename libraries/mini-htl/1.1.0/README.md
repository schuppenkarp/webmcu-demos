# Hardware-independent buffer classes

Ring_Buffer.h provides a fixed-capacity single-producer/single-consumer ring
buffer with atomic acquire/release indices. Usable capacity is TSize-1.
StringBuffer.h adds complete-message text insertion and bounded formatting.
Neither header depends on STM32 or CMSIS. Keep exactly one producer and one
consumer for each buffer; formatting belongs outside high-priority communication
tasks. The headers remain local to each project for standalone builds.

Units.hpp provides constant SI scaling factors, including Hz, kHz, MHz,
seconds, and baud-rate factors. Applications import the Units namespace explicitly.

FloatIntegrator.hpp provides compensated float accumulation with =, +, +=, -, -=,
<, <=, and >=. Comparisons use value only. Accumulator expressions retain value and rest; float assignment resets
the correction. The complete class is implemented in FloatIntegrator.hpp.
