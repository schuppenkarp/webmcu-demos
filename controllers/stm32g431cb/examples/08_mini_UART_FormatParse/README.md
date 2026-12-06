# 08 · UART-Text formatieren und einlesen

USART3 läuft mit 1 MBaud und 8N1. PB10 ist TX, PB11 ist RX. Die UART-Schnittstelle
braucht eine gemeinsame Masse.
`main()` schaltet den externen 8-MHz-Oszillator über PF1 ein und stellt danach
den CPU-Takt mit `Clock.set()` auf 160 MHz.

Im Terminal `3 1.25` mit LF oder CRLF senden. Die Antwort lautet `CH3: 1.25`.
Die Eingabe enthält eine vorzeichenlose Kanalnummer und einen Dezimalwert.
Für die gesamte Eingabezeile stehen einschließlich Zeilenende 127 Bytes zur
Verfügung.

| Task | Timer | Rate | Aufgabe |
|---|---|---:|---|
| Task1 | TIM17 | 1 kHz | Ganze Zeile mit `scan()` lesen und Antwort mit `format()` schreiben |
| Task2 | TIM6 | 25 kHz | Bytes zwischen USART3 und den Puffern übertragen |

Eine unvollständige Zeile wartet auf das Zeilenende. Eine vollständige ungültige
Zeile wird verworfen und mit `ERR` beantwortet.
