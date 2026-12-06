# Hardware-independent libraries

Ring_Buffer.h provides a fixed-capacity single-producer/single-consumer ring
buffer with atomic acquire/release indices. Usable capacity is TSize-1.
StringBuffer.h connects the character ring buffer to TextFormatter.h. It keeps
the public `print`, `printU32`, `printF32`, `printf`, `format` and
`ReadAllText` methods. Use one producer and one consumer per buffer.
Keep formatting outside the high-priority communication task.

TextFormatter.h can also write to any output with `GetFree()` and `push(char)`.
It formats directly without libc, heap allocation or an output-sized scratch
buffer. Format strings and text arguments must remain stable during both passes.
Invalid formats and insufficient space return `false` before data is written.

```cpp
StringBuffer<256> message;
message.printf("CAN ID=%08X, voltage=%.2f V\r\n", uint32_t(42), 3.125f);
message.format("ID={0:X8}, voltage={1:F2} V\r\n", uint32_t(42), 3.125f);
```

`printf` supports `%d`, `%i`, `%u`, `%x`, `%X`, `%b`, `%f`, `%s`,
`%c` and `%%`, with applicable width, precision and `-`/`0` flags.
Use `l` or `ll` for integer fields as needed. The C++ argument type determines
the value. Fixed-point formatting supports 0–9 fractional digits and rounds
ties away from zero. Brace fields use `{index,width:format}` or automatic
indexing, with doubled braces for literal braces.

Units.hpp provides constant SI scaling factors, including Hz, kHz, MHz,
seconds, and baud-rate factors. Applications import the Units namespace explicitly.

FloatIntegrator.hpp provides compensated float accumulation with =, +, +=, -, -=,
<, <=, and >=. Comparisons use value only. Accumulator expressions retain value and rest; float assignment resets
the correction. The complete class is implemented in FloatIntegrator.hpp.
