# webMCU Mini-Projekte für STM32G431CB

Die offizielle Sammlung enthält neun Beispiele.

| Projekt | Thema |
| --- | --- |
| 01_mini_Blink__Direct_Addresses | Minimaler Blinker über Registeradressen |
| 02_mini_Blink__ST_Registernames | Minimaler Blinker mit ST-Registernamen |
| 03_mini_DIO__ST_Registernames | Digitale Ein- und Ausgänge über Register |
| 04_mini_DIO_HAL | Digitale Ein- und Ausgänge mit Mini-HAL |
| 05_mini_Task | Zeitgesteuerter LED-Impuls |
| 06_mini_UART | UART mit RX-/TX-Puffern |
| 07_mini_CAN | CAN mit Polling, Hardwarezeitstempeln und Eigen-Echo |
| 08_mini_UART_FormatParse | UART-Zeilen parsen und formatiert beantworten |
| 09_mini_PWM | LED-PWM mit Compare-Callback und komplementäres PWM-Paar |

In webMCU **Neues Projekt aus Vorlage** öffnen und das gewünschte Beispiel wählen.
Die IDE übernimmt die zum Beispiel gehörenden Bibliotheksdateien, Header und
Projekteinstellungen. Doxygen an den Funktionen erscheint beim Hover im Editor.

Die Beispiele liegen unter `controllers/stm32g431cb/examples`. In
`example.json` stehen die einzelnen Projektdateien unter `files`.
Gemeinsame Bibliotheken werden unter `libraries` als Funktionspakete
referenziert, etwa `{ "id": "general/float-integrator", "revision": "latest" }`.
Ein Paket enthält alle Dateien der Funktion, bei CAN also `CAN.hpp` und
`CAN.cpp`.

`libraries/packages.json` beschreibt je Paket Name, Zweck, Quell- und
Zielordner sowie erforderliche andere Pakete. STM32-Pakete geben den
unterstützten Controller an und nutzen dessen vorhandene Herstellerheader.
`stm32g431cb/*` ist für den STM32G431CB bestimmt. `general/*` enthält
hardwareunabhängige Bibliotheken. Beim Erzeugen des Katalogs wird
`latest` auf die Dateien des Git-Stands aufgelöst, aus dem der Katalog
veröffentlicht wird. Der Katalog enthält die Prüfsumme des Pakets und die
Prüfsummen aller enthaltenen Dateien.

Im angelegten Projekt liegen `main.cpp` und `.stm32-project.json` im
Projektstamm. `HAL_Lib/HAL.hpp` stellt das Controllerobjekt bereit.
`HAL_Lib/uC` enthält die Controller-HAL, Startup und Linkerskript.
`HAL_Lib/board` wird leer für künftige boardspezifische Dateien angelegt.
`Vendor` enthält die unveränderten STM32- und CMSIS-Header samt Lizenzen.
Unter `libraries` liegen die hardwareunabhängigen Dateien nach Funktion.
Jedes Beispiel enthält nur die für dieses Projekt benötigten Dateien.
Bei 01–03 liegen Startup und Linkerskript direkt im Projektstamm.

Im Repository sind gemeinsame Quellen nach ihrer Aufgabe organisiert.

- `libraries/buffers`, `libraries/math` und `libraries/units` enthalten die
  Hardware-unabhängigen Puffer, Rechenhilfen und Einheiten.
- `controllers/stm32g431cb/libraries` enthält `gpio`, `clock`, `task`,
  `uart`, `can`, `pwm` und die Controllerobjekte unter `controller`.
- `controllers/stm32g431cb/libraries/gpio` enthält die vollständige GPIO-HAL.
  `04_mini_DIO_HAL` bringt seine Mini-GPIO unter `HAL_Lib/uC` selbst mit.
- `controller/task-uart` und `controller/task-uart-can` bündeln die
  jeweiligen Funktionen als `uC`.
- Herstellerheader liegen in `includes`, Startup-Dateien in `src` und
  Linkerskripte in `linker` des Controllers.

Git dokumentiert die Versionen. Die Pfade in `example.json` bleiben fachlich
benannt. Die Katalog-Prüfsummen kontrollieren die heruntergeladenen Dateien.
In den offiziellen Beispielen ist `includePaths` leer. Lokale Includes geben
den Pfad relativ zur einbindenden Datei an.
Alle neun Vorlagen kommen ohne benutzerdefinierte Defines oder zusätzliche
Compiler- und Linkeroptionen aus. Die Toolchain-Flags ergeben sich aus den
Projekteinstellungen für Ziel, FPU, Sprachstandard, Optimierung und LTO.
In 05–09 aktiviert `main()` den externen 8-MHz-Oszillator mit
`uC.DO.write(PF1, true)` vor dem Aufruf von `Clock.set()`.
STM32G431CB ist das einzige Controllerprofil dieser Sammlung.

`webmcu-collection.json` und `webmcu-source.json` erzeugt das
Anwendungsrepository mit `node scripts/prepare-register-libraries.mjs`.
Nach Änderungen an gemeinsamen Bibliotheken oder Beispielmanifesten
beide Katalogdateien neu erzeugen und zusammen veröffentlichen.
Nach einer Veröffentlichung übernimmt webMCU den neuen Katalog beim
Online-Aktualisieren. Bereits installierte Projekte behalten ihre Dateien.

Die PWM-Routen für das UFQFPN48-Gehäuse stehen in `PWM_Routes.hpp`.
Der Timer gehört jeweils einer Zeitbasis. Falls ein Projekt PWM-IRQs
verwendet, leitet der zuständige Projekt-Handler den IRQ an `uC.PWM.irq()`
weiter. Bei einem geteilten Vektor bedient derselbe Handler auch die
anderen Ereignisquellen. Die vorhandene Task-Library und die Startup-Dateien
werden dafür nicht geändert.

Die Lizenz für eigene Bibliotheksdateien steht in [LICENSE](LICENSE).
Für ST/CMSIS-Dateien gelten die mitgelieferten Hersteller-Lizenzhinweise.
