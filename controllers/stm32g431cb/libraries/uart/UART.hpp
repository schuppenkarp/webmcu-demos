#pragma once
#include "../../Vendor/stm32g431xx.h"
#include "DIO.hpp"

class UART {
public:
  enum PinRouting { Auto, Normal, Swap };

  /**
   * @brief Konfiguriert und startet UART mit 8 Datenbits, keiner Parität, einem Stoppbit und Hardware-FIFOs.
   * @param uart USART1/2/3, UART4 oder LPUART1.
   * @param clockHz Tatsächlicher APB-Takt dieser Instanz in Hz. Nur bei ungeteiltem APB entspricht er dem CPU-Takt.
   * @param baud Gewünschte Baudrate in Bit/s. Der Baudratenteiler wird gerundet.
   * @param tx Physischer Sende-Pin, am Gegenüber mit RX verbinden.
   * @param rx Physischer Empfangs-Pin, am Gegenüber mit TX verbinden. GND gemeinsam verbinden.
   * @param routing Standard Auto wählt passende AF-Rollen. Normal verlangt normale Rollen,
   *        Swap vertauscht die Hardware-Rollen.
   * @return true nach Start von TX und RX. false bei ungültiger Instanz, Pinbelegung, Routing oder Teiler.
   * @note Vor dem Kommunikationstask aufrufen. Zeichen und Puffer werden zyklisch abgefragt.
   * @code{.cpp}
   * uC.UART.set(USART3, 160 * MHz, 1 * MBaud, PB11, PB10);
   * @endcode
   */
  bool set(USART_TypeDef* uart,
           uint32_t clockHz,
           uint32_t baud,
           DIO_Pin tx,
           DIO_Pin rx,
           PinRouting routing = Auto);
  /**
   * @brief Aktiviert TX und RX auf einer bereits konfigurierten Instanz.
   * @param uart Mit set() eingerichtete USART-, UART- oder LPUART-Instanz.
   * @return true bei aktivierter Instanz, false bei fehlendem Peripherietakt oder unbekannter Instanz.
   */
  bool start(USART_TypeDef* uart);
  /**
   * @brief Schaltet die UART ab. Vorher mit busy() prüfen, ob alle Bytes gesendet sind.
   * @param uart Abzuschaltende USART-, UART- oder LPUART-Instanz.
   */
  void stop(USART_TypeDef* uart);
  /**
   * @brief Liest ein Byte aus dem RX-FIFO, falls eines bereitsteht.
   * @param uart Eingerichtete Instanz mit aktivem Empfang.
   * @param character Ziel für das gelesene Byte. Bleibt bei false unverändert.
   * @return true, wenn ein Byte entnommen wurde.
   */
  bool read(USART_TypeDef* uart, char& character);
  /**
   * @brief Reiht ein Byte ohne Warten in den TX-FIFO ein.
   * @param uart Eingerichtete Instanz mit aktivierter Senderichtung.
   * @param character Zu sendendes Byte.
   * @return true bei Annahme. false bei vollem TX-FIFO oder nicht verfügbarer Senderichtung.
   */
  bool write(USART_TypeDef* uart, char character);
  /**
   * @brief Prüft, ob der aktive TX-FIFO Platz für ein weiteres Byte hat.
   * @param uart Zu prüfende USART-, UART- oder LPUART-Instanz.
   * @return true, wenn der Sender aktiv ist und ein Byte annehmen kann.
   */
  bool txReady(USART_TypeDef* uart);
  /**
   * @brief Meldet, ob die aktivierte UART noch sendet. Auch das letzte Stoppbit zählt dazu.
   * @param uart Zu prüfende USART-, UART- oder LPUART-Instanz.
   * @return true, solange die Übertragung noch läuft.
   */
  bool busy(USART_TypeDef* uart);

  /**
   * @brief Verschiebt höchstens acht RX-Bytes in einen Softwarepuffer.
   * @param uart Quellinstanz mit aktivem Empfang.
   * @param buffer Zielpuffer mit GetFree() und push(). Bei vollem Puffer bleiben weitere Bytes im Hardware-FIFO.
   * @return Anzahl der übernommenen Bytes.
   */
  template <class Buffer> uint32_t read(USART_TypeDef* uart, Buffer& buffer) {
    uint32_t count = 0;
    char character;
    while (count < 8 && buffer.GetFree() && read(uart, character)) {
      buffer.push(character);
      ++count;
    }
    return count;
  }

  /**
   * @brief Überträgt höchstens acht Bytes aus einem Softwarepuffer an den TX-FIFO.
   * @param uart Zielinstanz mit aktivierter Senderichtung.
   * @param buffer Quellpuffer mit pop(). Entnimmt nur Bytes, für die Hardwareplatz vorhanden ist.
   * @return Anzahl der eingereihten Bytes.
   */
  template <class Buffer> uint32_t write(USART_TypeDef* uart, Buffer& buffer) {
    uint32_t count = 0;
    char character;
    while (count < 8 && txReady(uart) && buffer.pop(&character)) {
      write(uart, character);
      ++count;
    }
    return count;
  }
};
