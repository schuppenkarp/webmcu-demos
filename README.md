# webMCU Controller, Bibliotheken und Mini-Projekte

Sieben STM32G431CB-Lernprojekte: direkte Registeradressen, ST-Registernamen, DIO per Register, DIO mit eigener HAL_Lib, Task, UART und CAN. **05_mini_Task** ist zusätzlich das integrierte Startprojekt von webMCU.

`controllers/stm32g431cb/examples/<Projekt>/example.json` referenziert die benötigten Dateien. Herstellerheader liegen unter `includes/`, controllerspezifische Bibliotheken unter `libraries/mini-hal/`, gemeinsame HTL-Helfer unter `libraries/mini-htl/`. Gemeinsame Dateien werden nicht in jedem Beispiel erneut gepflegt. Bei Installation entstehen die ursprünglichen Projektpfade HAL_Lib/ und HTL_Lib/.

`Reset == true` initialisiert den Task; zyklische Timeraufrufe erhalten `Reset == false`. 05/06 verwenden die gelieferten 160-MHz-Einstellungen. Physische Abnahme am Board steht noch aus.

Der Katalog und der öffentliche Dateihashindex werden im Anwendungsrepository mit `node scripts/prepare-register-libraries.mjs` erzeugt. Nur für eine bewusste Änderung des integrierten Beispiels anschließend `node scripts/sync-builtin-project.mjs` ausführen und die Anwendung neu bauen. Die übrigen Beispiele aktualisieren sich aus Git ohne IDE-Neubuild. Bestehende Projekte werden nie automatisch ersetzt.

Hersteller-Lizenzhinweise bleiben bei den Includes erhalten. Bestehende veröffentlichte Bibliotheksrevisionen bleiben aus Kompatibilitätsgründen verfügbar; frühere Beispiele sind nur noch in der Git-Historie.

## Controllerprofile

STM32F030C8, STM32F105RC, STM32F303K8, STM32F334K4, STM32G431CB, STM32L431RC, STM32L476RE und STM32H723ZG liegen jeweils unter controllers/<id>/controller.json. ST-Datenblattlinks sind direkt im Profil hinterlegt. Die sieben neuen Profile enthalten CPU/FPU, Flash, getrennte RAM-Bänke und Taktgrenze; sie sind ausdrücklich profile-only, noch keine fertigen Header-/Startup-/Peripheriepakete. Die G431-Beispiele sind nicht automatisch für andere Controller geeignet.

Beim H723 ist der 192-KiB-Block zwischen ITCM und AXI umschaltbar und daher als bedingter Speicher angegeben; Backup-RAM benötigt zusätzliche Freigaben. Adressen entsprechen dem [ST-Registerheader](https://github.com/STMicroelectronics/cmsis-device-h7/blob/master/Include/stm32h723xx.h).

## 07_mini_CAN
CAN-Polling mit UART-Grundgeruest, Tastendruck und LED-Empfang. Neue CAN-/Controllerdateien in mini-hal/3.0.0 und Ringpuffer mit peek in mini-htl/1.2.0; unveraenderte Abhaengigkeiten aus bisherigen Revisionen. Keine Aenderung bestehender Projekte oder des integrierten Beispiels.

## Doxygen im Editor

Die Mini-HAL dokumentiert Clock-, Task-, UART- und CAN-Konfiguration direkt an den Deklarationen. Die Hilfe zeigt Einheiten, Wertebereiche, Rückgaben und typische Aufrufe. Auch GPIO, Pufferfunktionen und die Aufgaben der Beispiele haben passende Kommentare. Neue Dokumentation liegt in eigenen Bibliotheksrevisionen. Vorhandene lokale Projekte behalten ihre installierten Revisionen.
