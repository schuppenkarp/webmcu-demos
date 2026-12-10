# 09_mini_PWM

| Pin | Signal |
| --- | --- |
| PB1 | Grüne LED mit 1 kHz PWM und 25 % Tastgrad |
| PA8 | TIM1_CH1, Hauptausgang des 20-kHz-Paars |
| PA7 | TIM1_CH1N, komplementärer Ausgang mit 500 ns Totzeit |

PWM richtet die LED und das Pinpaar ein. `uC.Task.onCompare()` erhöht beim
Compare-Treffer der LED über den Callback `ledCompareCount`. Die Variable
liegt bereits in der Watch-Liste. Am Oszilloskop PA8 und PA7 gegen GND messen.
