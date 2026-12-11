# 10_mini_USBPD

Serialmonitor auf 1 MBaud stellen. Das Board zeigt die wählbaren Arbeitspunkte
mit ihrer Taste an. Die angezeigte Taste senden, um bei 500 mA umzuschalten.
Bei PPS wählt das Demo die untere Spannung des angebotenen Bereichs.

`E` fordert 28 V mit EPR an. `?` zeigt die Liste und die bestätigte Spannung.
Task1 bedient die Auswahl mit 1 kHz. Task2 pollt USBPD und UART mit 40 kHz.
