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

## Receiving text

`TextParser.h` reads fixed-width integers (`%d`/`%i`, `%u`, `%x`, `%b`),
decimal floats with an optional exponent (`%f`), single characters (`%c`) and
whitespace-delimited words (`%s`) into typed references. Use a fixed-size
`char[]` for `%s`. `%%` matches a literal percent sign. The entire input
must match, apart from trailing whitespace. Parsing uses neither libc
functions nor heap allocation.

```cpp
uint32_t channel;
float voltage;
char unit[4];
TextParser::scan("CH=3 1.25 V", "CH=%u %f %s", channel, voltage, unit);

StringBuffer<128> rx;
// Append incoming UART bytes to rx before scanning.
auto status = rx.scan("CH=%u %f %s", channel, voltage, unit);
if (status == TextParser::Result::Invalid) rx.discardLine();
```

`StringBuffer::scan()` waits for LF, accepts CRLF and removes the line on
success. Incomplete lines and mismatches leave both stored bytes and output
variables intact. `readLine(char[N])` reads raw text with a terminating null
and reports `NoSpace` if it does not fit. The ring must have room for the line
and its terminator. Keep the input separate from the variables written by the
parser and use only one consumer. Unused parsing and formatting methods can
be eliminated during linking.

Units.hpp provides constant SI scaling factors, including Hz, kHz, MHz,
seconds, and baud-rate factors. Applications import the Units namespace explicitly.

FloatIntegrator.hpp provides compensated float accumulation with =, +, +=, -, -=,
<, <=, and >=. Comparisons use value only. Accumulator expressions retain value and rest; float assignment resets
the correction. The complete class is implemented in FloatIntegrator.hpp.
