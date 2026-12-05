# webMCU Mini-Projekte für STM32G431CB

Die offizielle Sammlung enthält sieben Beispiele:

| Projekt | Thema |
| --- | --- |
| 01_mini_Blink__Direct_Addresses | Minimaler Blinker über Registeradressen |
| 02_mini_Blink__ST_Registernames | Minimaler Blinker mit ST-Registernamen |
| 03_mini_DIO__ST_Registernames | Digitale Ein- und Ausgänge über Register |
| 04_mini_DIO_HAL | Digitale Ein- und Ausgänge mit Mini-HAL |
| 05_mini_Task | Zeitgesteuerter LED-Impuls |
| 06_mini_UART | UART mit RX-/TX-Puffern |
| 07_mini_CAN | CAN mit Polling, Hardwarezeitstempeln und Eigen-Echo |

In webMCU **Neues Projekt aus Vorlage** öffnen und das gewünschte Beispiel wählen.
Die IDE übernimmt die zum Beispiel gehörenden Bibliotheksdateien, Header und
Projekteinstellungen. Doxygen an den Funktionen erscheint beim Hover im Editor.

Die Beispiele liegen unter `controllers/stm32g431cb/examples`. Jede
`example.json` nennt die installierten Zielpfade und die gemeinsamen
Quelldateien. Mini-HAL, HTL-Helfer und Herstellerheader werden zentral gepflegt.
STM32G431CB ist das einzige Controllerprofil dieser Sammlung.

`webmcu-collection.json` und `webmcu-source.json` erzeugt das
Anwendungsrepository mit `node scripts/prepare-register-libraries.mjs`.
Nach einer Veröffentlichung übernimmt webMCU den neuen Katalog beim
Online-Aktualisieren. Bereits installierte Projekte behalten ihre Dateien.

Die Lizenz für eigene Bibliotheksdateien steht in [LICENSE](LICENSE).
Für ST/CMSIS-Dateien gelten die mitgelieferten Hersteller-Lizenzhinweise.
