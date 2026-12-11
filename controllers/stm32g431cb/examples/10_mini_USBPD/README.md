# 10_mini_USBPD

Serialmonitor auf 1 MBaud stellen. Das Board startet bei 5 V und fragt nach
dem ersten Vertrag auch die EPR-Angebote einer geeigneten Quelle ab.
Die Liste zeigt Festspannungen sowie die vollständigen PPS- und AVS-Bereiche.

Die angezeigte Taste wählt das Profil bei 500 mA. Programmierbare Profile
starten an ihrer unteren Spannung. Mit `+` und `-` ändert sich der Sollwert
bei AVS um 100 mV und bei PPS um 20 mV. `?` fragt die Angebote erneut ab
und zeigt den bestätigten Vertrag. Bei jedem bestätigten Profil- oder Spannungswechsel
meldet der Serialmonitor das aktive Profil und die Spannung automatisch. Die Boardgrenze liegt bei 28 V.
Profile oberhalb der Freigabe bleiben als gesperrt sichtbar.

Task1 bedient die Auswahl mit 1 kHz. Task2 pollt USBPD und UART mit 40 kHz.
