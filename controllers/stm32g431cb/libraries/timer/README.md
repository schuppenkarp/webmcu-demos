# Timer-Bibliothek für STM32G431CB

| Include im Projekt | Zuständigkeit |
| --- | --- |
| `HAL_Lib/uC/timer/Task.hpp` | Periodische Tasks sowie Update- und Compare-Callbacks. |
| `HAL_Lib/uC/timer/PWM.hpp` | Pinrouten, PWM-Tastgrad, Frequenz und Totzeit. |
| `HAL_Lib/uC/timer/TimerChannel.hpp` | Gemeinsamer Kanaltyp `TimerChannel`. |

Die beiden Teile verwenden den gemeinsamen Timer-Kern. Task braucht keine
PWM-Dateien. Wer ausschließlich PWM erzeugt, benötigt PWM, GPIO und den
Timer-Kern. Für Timer-Ereignisse kommen Task und das Timer-Startup dazu.
Capture und Encoder haben Platz als weitere Teile derselben Bibliothek.

```cpp
uC.PWM.set      (PWM.PB1.TIM3_CH4, cpuHz, 1 * MHz, 1 * kHz);
uC.Task.onCompare(TIM3, TimerChannel::Ch4, onLedCompare, 2);
```

`Task.set()` richtet eine eigene Zeitbasis für einen periodischen Aufruf mit
`dt` und `Reset` ein. `Task.onUpdate()` und `Task.onCompare()` hängen
`void()`-Callbacks an einen bereits eingerichteten Timer beziehungsweise
Kanal. Ein PWM-Paar meldet den internen Compare-Wert. Mit `nullptr` lässt
sich ein solcher Callback abmelden.

Pro Timer gibt es eine Zeitbasis. Auf einem gemeinsam genutzten IRQ-Vektor
gilt dieselbe NVIC-Priorität für alle zugehörigen Ereignisse. Task bedient
die Flagquellen in den Timer-Vektoren und ruft danach einen gegebenenfalls
definierten Projekt-Handler auf. Die offiziellen Task-Beispiele bringen das
passende Startup mit.
