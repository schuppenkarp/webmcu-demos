# 10_mini_USBPD

Das STM32G431CB-Board zeigt die Angebote der angeschlossenen USB-PD-Quelle
auf USART3 an (PB10/PB11, 1 MBaud, 8N1). Der Startvertrag ist 5 V.

Im Serialmonitor eine Zeile mit LF oder CRLF senden.

| Eingabe | Funktion |
| --- | --- |
| `?` | Angebote erneut anzeigen |
| `9000` | 9 V Fixed wählen, wenn angeboten |
| `P 8400` | 8,4 V aus einem angebotenen PPS-Bereich wählen (20-mV-Schritte) |
| `28000` | 28 V Fixed mit EPR-Quelle und geeignetem Kabel anfordern |
| `5000` | Zu 5 V Fixed wechseln |

Die Auswahl fordert 500 mA an. Die Quelle muss diesen Strom am gewählten
Arbeitspunkt anbieten. Die Meldung „Aktiv“ zeigt den bestätigten Vertrag.
EPR-Angebote werden nach erfolgreichem EPR-Eintritt übertragen. Die
Boardfreigabe in `main.cpp` begrenzt alle Anforderungen auf 28 V.

Task1 bedient die Auswahl mit 1 kHz. Task2 pollt USBPD und UART mit 40 kHz.
