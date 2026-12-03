# Lokale CAN-Erweiterung der Mini-HAL

CAN.hpp + CAN.cpp implementieren ausschliesslich STM32G431 FDCAN1 auf Registerebene. uC.CAN erweitert das Controllerobjekt. Die bestehende UART-/Clock-/Task-HAL bleibt Grundlage.

set(clockHz, baud, tx, rx, samplePermille, ids, mode, receiveOwn): siehe Doxygen im Header und README.md. Einstellungen vor Taskstart setzen. read/write akzeptieren eine einzelne Message oder einen vom Projekt bereitgestellten RingBuffer. Ring_Buffer.h ist lokal um nicht konsumierendes peek erweitert; Softwarepuffer liegen in main.cpp, nicht versteckt im Treiber. Drei Echo-/Status-Slots entsprechen den drei laufenden Hardware-TX-Plaetzen. Slots werden erst nach Auslieferung der Bestaetigung freigegeben; keine nachtraeglichen Schreibzugriffe in fremde Ringpuffer.

Task1 produziert CAN-TX und konsumiert CAN-RX; Task2 bewegt CAN zwischen Hardware und Puffern. Mehrere Produzenten/Konsumenten sind nicht vorgesehen. Reconfiguration und recover nicht parallel mit Task2 ausfuehren. Statuszaehler sind Diagnosewerte; unter laufendem Debugger kein atomarer Gesamtsnapshot zugesagt.

Keine CAN-Interrupts, DMA, Heap-Allokationen oder Cube-HAL. Keine Einzel-ID-Filter. Classic CAN, Standard/Extended, ausschliesslich Datenframes; Remote-Frames werden verworfen. Bus-Off und Ueberlauf sichtbar, keine blockierende Wartefunktion in zyklischen Transfers.

Als 07_mini_CAN veroeffentlicht; bestehende Bibliotheksrevisionen unveraendert.

Einstellungen stehen gesammelt in main() unter Initialisierung: ID-Auswahl und Busmodus direkt als CAN::Both/CAN::Normal im set-Aufruf, Selbstempfang als CAN::ReceiveOwn/CAN::IgnoreOwn. samplePointPercent gibt den Abtastzeitpunkt in Prozent an (80.0 = 80 %, 87.5 = 87.5 %); Umrechnung in die unveraenderte Promille-HAL nur am Aufruf. Task1/Task2 bleiben direkt in main.cpp, klar getrennt von Puffern und Monitor.

Zeit-/Ereignisvertrag: siehe README. Message.timestampUs ist uint64_t seit CAN-set, Received = Hardware-Framebeginn, LocalEcho = Einreihzeit. TxConfirmed verwendet die gleiche Sendungsnummer und Zeit wie das Echo, ack nur bei bestaetigter normaler Bussendung. Message.apply gleicht transmission ab; kein Matching nur anhand CAN-ID. Loopback-RX erhaelt keinen behaupteten externen ACK. nowUs/read/write/pollStatus nur aus einem Kommunikationstask; Keine Frame-Formatierung; die Demo speichert keine Historie. Maximales Serviceintervall unter 65536 nominalen Bitzeiten, kein eigener Timer/IRQ.

Initialisierung nicht blockierend: set validiert/berechnet und startet; true bedeutet angenommen. pollStatus/read/write fuehren Waking/EnteringInit/Configuring/Starting bis Ready fort. Kein waitBit, kein Hardware-Busy-Wait, keine neuen Timer/IRQs. Bei ausbleibender Hardwarebestaetigung bleibt die jeweilige Phase abfragbar. UART-Grundgeruest in main bleibt erhalten, CAN-Frame-Ausgabe bleibt entfernt. Ausfuehrliche API-Hilfe direkt an den Deklarationen.
