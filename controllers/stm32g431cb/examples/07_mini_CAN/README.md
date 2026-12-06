# 07_mini_CAN â€“ CAN mit Polling

STM32G431CB, etecMinimalBoard V4. Basis: 06_mini_UART.

- CAN: PB9 TX, PB8 RX, **1 Mbit/s**, Abtastpunkt 80 %, STD + EXT.
- `main()` setzt PF1 per GPIO auf High und schaltet danach mit `Clock.set()` auf 160 MHz (CPU und PCLK1). PC13 Low aktiviert MAX3051 und RX-Puffer.
- SW3/PC15: Druecken erzeugt STD-ID 0x123 mit den zwei Bytes 0x12 und 0x34. Keine Entprellung, Kontaktprellen kann mehrere Frames erzeugen. Fuer Extended-Frames message.extended=true setzen und die gewuenschte ID eintragen.

## Betriebsart in main.cpp
Direkt im `uC.CAN.set(...)`: `CAN::Normal`, `CAN::InternalLoopback` oder `CAN::ExternalLoopback`.

| Modus | TX-Pin/Bus | Fremde Frames | Partner/ACK |
|---|---|---|---|
| Normal | realer Bus | ja | erforderlich |
| InternalLoopback | TX rezessiv | nein | nicht erforderlich |
| ExternalLoopback | TX sendet real | nein, RX intern | nicht erforderlich |

`CAN::ReceiveOwn` erzeugt im Normalbetrieb ein sofortiges lokales Echo beim Einreihen in die Hardware, ohne auf eine Busbestaetigung zu warten. `CAN::IgnoreOwn` deaktiviert es. Das Echo ist `LocalEcho`, `own=true`, `ack=false` und hat eine eindeutige `transmission`-Nummer. Nach erfolgreicher Hardware-Sendung folgt `TxConfirmed` mit derselben Nummer und `ack=true`. Identische CAN-IDs sind dadurch eindeutig unterscheidbar. `message.apply(update)` ergaenzt eine zuvor gespeicherte Nachricht; Zeit/Nutzdaten bleiben erhalten. Die Demo zeigt Empfang durch Umschalten von PB2; Statusereignisse werden dabei nicht als neues Frame gezaehlt.

Ein Echo ist kein Nachweis einer erfolgreichen Busuebertragung. Es erscheint beim naechsten Lesen, auch ohne zweiten Teilnehmer. Sind alle drei Hardware-TX-Plaetze belegt, bleiben weitere Nachrichten im TX-Ring und erhalten erst bei Annahme durch die Hardware ihr Echo. In Loopback bleibt der unmittelbare Hardware-Selbstempfang erhalten; er wartet auf kein externes ACK und setzt deshalb niemals `ack=true`.

ID-Auswahl im `uC.CAN.set(...)`: StdID (11 Bit), ExtID (29 Bit), Both. Keine Einzel-ID-Filter. Nur Datenframes, Remote-Frames werden verworfen. Classic CAN bis 8 Byte; kein CAN FD/BRS.
Abtastpunkt direkt im set-Aufruf: 800 Promille = 80 %, 875 = 87.5 %. Keine Hilfsvariable/Umrechnung im Beispiel. Die HAL findet eine exakte Baudrate und den naechsten darstellbaren Abtastpunkt; Istwerte/PLL-unabhaengige CAN-Bitsegmente unter `uC.CAN.settings` sichtbar. `set` liefert false bei ungueltigen Werten/Pins; true bedeutet angenommen. Initialisierung laeuft schrittweise beim Polling, status.state == CAN::Ready zeigt Bereitschaft. Keine Warteschleifen oder Timeout-Schleifen.

## Puffer und Polling
TIM6/Task2 pollt alle 40 us (25 kHz): CAN maximal 3 Frames je Richtung. Keine CAN-IRQs/DMA, kein Warten auf ACK. Alle drei TX-FIFO-Plaetze und alle drei RX-FIFO0-Plaetze des G431 aktiv. FIFO1 bleibt unbenutzt: alle akzeptierten IDs gehen an FIFO0, kein doppeltes Verteilen desselben Frames. Software: je 64 Slots/63 nutzbare Frames TX und RX. Kein Ueberschreiben alter Frames. TX bleibt bei Hardware-Stau/Bus-Off im Ring; ungueltige TX-Frames werden gezaehlt/verworfen. RX-Ring voll: Hardware-FIFO puffert bis zur Kapazitaet, weitere Verluste in rxLost (mindestens ein Verlust je beobachtetem Hardware-Flag).

Task1 (1 kHz, niedrigere Prioritaet) ist einziger TX-Produzent/RX-Konsument. Task2 ist der jeweilige Gegenpart. RingBuffer verwendet atomare Acquire/Release-Indizes; peek erlaubt TX-Backpressure ohne Verlust. Volle Buslast/Worst-Case-Latenz am Board noch zu messen.

CAN-Bus: CAN_H J1/1, CAN_L J1/2, GND J1/3. V4 enthaelt bereits R20=120 Ohm; Terminierung passend zum gesamten Bus aufbauen. Normalbetrieb benoetigt einen aktiven zweiten Teilnehmer bei gleicher Bitrate, kein Listen-only-Adapter. Bei Bus-Off `uC.CAN.recover()` explizit aufrufen; keine versteckte automatische Wiederholung durch Software.

## Dateien und Nachweise
Neue controllerbezogene HAL: HAL_Lib/uC/CAN.hpp + CAN.cpp. uC ergaenzt um CAN. Ring_Buffer.h lokal um peek erweitert. Herstellerheader/Startup unveraendert. Projektdatei .stm32-project.json enthalten.
WASM-Build und Registersimulation erfolgreich; physische CAN-Abnahme steht aus.

Quellen: ST RM0440, Kapitel FDCAN (feste Message-RAM-Aufteilung und Loopback), ST DS12589 (AF9 PB8/PB9), etecMinimalBoard_STM32G431CB_V4.pdf.
https://www.st.com/resource/en/reference_manual/rm0440-stm32g4-series-advanced-armbased-32bit-mcus-stmicroelectronics.pdf
https://www.st.com/resource/en/datasheet/stm32g431cb.pdf

## Gemeinsame CAN-Zeit
`timestampUs` ist die Zeit seit der CAN-Initialisierung. FDCAN speichert fuer RX den Framebeginn, nicht den Aufruf von Task2. Der interne Zaehler laeuft mit einer nominalen Bitzeit: bei 1 Mbit/s 1 us, bei 500 kbit/s 2 us. `timestampValid` kennzeichnet einen aufloesbaren Zeitpunkt. `uC.CAN.nowUs()` liest dieselbe erweiterte Zeitbasis; nur im Kommunikationstask aufrufen.

Task2 erweitert den 16-Bit-Zaehler auf 64 Bit. Es muss mindestens einmal innerhalb 65536 Bitzeiten gepollt werden (1 Mbit/s: weniger als 65.536 ms). Der 40-us-Task erfuellt dies im normalen Betrieb. Mehrere Ueberlaeufe waehrend eines langen Debug-Halts oder blockierten Tasks lassen sich ohne weitere Zeitbasis nicht rekonstruieren; danach neu initialisieren. Keine Behauptung einer unbegrenzten Zeitmessung trotz gestopptem Polling.

Die Epoche wartender Hardware-RX-Nachrichten wird auch bei vollem Software-Ring gespeichert. Das lokale Echo hat den Einreihzeitpunkt; das zugehoerige TX-Statusereignis behaelt diese Zeit (kein vorgetaeuschter Sendezeitpunkt). CAN-Zeit und Taskstart sind nicht phasensynchronisiert und muessen es fuer diese Messung nicht sein.


Keine Frame-Formatierung oder Textausgabe in CAN.hpp/CAN.cpp. Die Demo verwendet CAN-TX/RX-Puffer, Tastenflanke und LEDs. UART bleibt mit Initialisierung und RX-/TX-Puffern im main-Grundgeruest, Polling in Task2. Keine CAN-Frame-Ausgabe. UART_RXdata steht fuer eigene Verarbeitung in Task1 bereit, UART_TXdata fuer eigene Texte.

Die CAN-Funktionsdeklarationen enthalten ausfuehrliche Doxygen-Hilfe fuer Hover/Parameterhilfe (Einheiten, Pins, Rueckgaben, Verhalten, Beispiele). Keine IDE-Aenderung erforderlich.

## UART-Puffer im Debugger

Mit Debuginformationen bauen und die aktuelle Firmware flashen. Im Debugger oder in der Live-Watch `UART_TXdata` hinzufügen. Die Wertspalte zeigt den aktuell belegten Inhalt als Text. Über den Pfeil lassen sich `readIndex`, `writeIndex` und `data` öffnen. Das Beispiel nimmt keine UART-Textausgabe vor, deshalb ist der Sendepuffer beim Start leer.
