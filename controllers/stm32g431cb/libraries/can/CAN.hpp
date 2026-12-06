#pragma once
#include "../../Vendor/stm32g431xx.h"
#include "DIO.hpp"

/** STM32G431 FDCAN1: Classic CAN Datenframes (0..8 Bytes), Remote-Frames verworfen, Polling, keine CAN-Interrupts. */
class CAN {
public:
  // Betriebsarten und Nachrichtenvertrag
  enum IdMode : uint32_t {
    StdID,   ///< Nur 11-Bit-IDs (0..0x7FF), gilt fuer RX und TX.
    ExtID,   ///< Nur 29-Bit-IDs (0..0x1FFFFFFF), gilt fuer RX und TX.
    Both     ///< Standard- und Extended-IDs gleichzeitig zulassen.
  };
  enum BusMode : uint32_t {
    Normal,           ///< Echter Bus: fremde Frames empfangen, zweiter aktiver Teilnehmer fuer ACK erforderlich.
    InternalLoopback, ///< Selbsttest ohne Partner/ACK; interne Rueckfuehrung, CAN-TX bleibt rezessiv.
    ExternalLoopback  ///< Selbsttest ohne Partner/ACK; TX sendet am Pin, RX intern rueckgefuehrt, fremde Frames werden nicht empfangen.
  };
  enum OwnReception : uint32_t {
    IgnoreOwn, ///< Normalbetrieb: nur fremde Nachrichten empfangen.
    ReceiveOwn ///< Normalbetrieb: sofortiges lokales Echo, spaeter separates TX-Statusereignis.
  };
  enum MessageEvent : uint32_t { Received, LocalEcho, TxConfirmed };
  struct Message {
    uint32_t id = 0;
    uint8_t length = 0;
    bool extended = false;
    uint8_t data[8] = {};
    bool own = false;
    MessageEvent event = Received;
    uint64_t timestampUs = 0; ///< Hardware-RX: Framebeginn; LocalEcho: Einreihen in Hardware. Seit CAN-set().
    uint64_t transmission = 0; ///< Eindeutige lokale Sendungsnummer, keine CAN-ID; 0 fuer fremden RX.
    bool timestampValid = false;
    bool ack = false; ///< Nur Normalbetrieb: Hardware hat erfolgreich gesendet. Kein ACK-Flag fuer fremden RX.
    /**
     * @brief Übernimmt den Bestätigungsstatus für eine eigene Sendung.
     * @param update TX-Statusereignis TxConfirmed mit derselben Sendungsnummer.
     * @return true bei passendem Ereignis. Zeitstempel und Nutzdaten bleiben erhalten.
     */
    bool apply(const Message& update) {
      if (!own || !transmission || transmission != update.transmission || update.event != TxConfirmed) return false;
      ack = update.ack;
      return true;
    }
  };
  // Konfiguration und lesbare Hardwarediagnose
  struct Settings {
    uint32_t clockHz = 0, baud = 0, samplePermille = 0;
    uint32_t prescaler = 0, segment1 = 0, segment2 = 0, sjw = 0;
    IdMode ids = Both;
    BusMode mode = Normal;
    bool receiveOwn = false;
  } settings;
  enum InitState : uint32_t { Off, Waking, EnteringInit, Configuring, Starting, Ready };
  struct Status {
    InitState state = Off;
    uint32_t rxLost = 0, invalidTx = 0, unsupportedRx = 0;
    uint32_t txQueued = 0, rxFrames = 0, ownFrames = 0;
    uint32_t protocol = 0, errorCounters = 0;
    bool busOff = false;
  } status;

  // Initialisierung
  /**
   * @brief Startet die nicht blockierende Konfiguration von FDCAN1 (Classic CAN).
   *
   * @param clockHz Tatsaechlicher PCLK1 in Hz, 1..170000000. Auf diesem Board
   *        entspricht er dem Rueckgabewert von uC.Clock.set(). Kein PLL-Setup hier.
   * @param baud Gewuenschte Bitrate in Bit/s, maximal 1000000. Muss mit dem
   *        angegebenen Takt exakt darstellbar sein, z. B. 1 * MBaud.
   * @param tx TX-Pin: PB9 oder PA12 (AF9). Richtung vom Controller zum Transceiver.
   * @param rx RX-Pin: PB8 oder PA11 (AF9). Richtung vom Transceiver zum Controller.
   * @param samplePermille Abtastpunkt in Promille, 500..950. Standard 800 (80 %), 875 entspricht 87.5 %.
   *        Der naechste darstellbare Wert und die Bitsegmente stehen in settings.
   * @param ids StdID für 11 Bit, ExtID für 29 Bit, Both für beide Formate (Standard). Gilt fuer RX und TX.
   *        Remote-Frames werden verworfen. Keine Einzel-ID-Filter, kein CAN FD.
   * @param mode Normal (Standard) verwendet den echten Bus. InternalLoopback testet ohne Busausgabe.
   *        ExternalLoopback: TX-Pin aktiv, RX intern; keine fremden Busnachrichten.
   * @param receiveOwn ReceiveOwn (Standard) erzeugt ein lokales Echo sofort bei Hardwareannahme im
   *        Normalbetrieb, ohne auf ACK zu warten. TxConfirmed mit gleicher
   *        transmission folgt nach erfolgreicher Sendung. IgnoreOwn: kein Echo.
   *        Loopback empfaengt sich immer per Hardware, ohne externes ACK-Flag.
   * @return true: Parameter angenommen, Initialisierung gestartet. Noch NICHT
   *         zwingend betriebsbereit! false: ungueltige Parameter, bisheriger Zustand bleibt.
   *
   * read(), write() und pollStatus() fuehren die Hardware-Schritte zyklisch weiter.
   * status.state == CAN::Ready zeigt Betriebsbereitschaft. Hardwareverzoegerungen
   * blockieren niemals den Task; der aktuelle Schritt bleibt in status.state sichtbar.
   * Kein Timeout-Timer, kein eigener IRQ. Vor Taskstart aufrufen, nicht parallel
   * zum Kommunikationstask. Erneutes set verwirft ausstehende Hardware-Nachrichten
   * und setzt die CAN-Zeit zurueck; externe Software-Ringpuffer bleiben unveraendert.
   * Transceiver-Enable im Projekt setzen (Board V4: PC13 low), nicht in dieser HAL.
   *
   * Beispiel: uC.CAN.set(clockHz, 1 * MBaud, PB9, PB8, 800,
   *                     CAN::Both, CAN::Normal, CAN::ReceiveOwn);
   */
  bool set(uint32_t clockHz, uint32_t baud, DIO_Pin tx, DIO_Pin rx,
           uint32_t samplePermille = 800, IdMode ids = Both,
           BusMode mode = Normal, OwnReception receiveOwn = ReceiveOwn);
  // Einzelne Nachrichten senden/empfangen
  /** @brief Prueft ID, Datenlaenge und konfigurierten ID-Modus, ohne Hardwarezugriff.
   * @param message Datenframe: length 0..8, Standard-ID 0..0x7FF oder Extended-ID 0..0x1FFFFFFF.
   * @return true wenn das Frame zur Konfiguration passt. Keine Aussage ueber freien TX-Platz.
   */
  bool valid(const Message& message) const;
  /** @brief Momentaufnahme: Kann die Hardware jetzt eine Nachricht annehmen?
   * @return false bei laufender Initialisierung, Bus-Off, vollem TX-FIFO oder noch
   *         nicht abgeholtem Eigen-Echo/Status des naechsten TX-Platzes.
   * Kein Warten, kein Vorantreiben der Initialisierung. write() prueft erneut.
   */
  bool txReady() const;
  /** @brief Uebergibt ein Datenframe an die Hardware, ohne auf Senden/ACK zu warten.
   * @param message Nutzdaten mit id, extended, length und data[0..length-1].
   * @return true wenn angenommen; false bei ungueltigem Frame, Initialisierung,
   *         vollem TX-FIFO oder Bus-Off. Bei false kann der Aufrufer spaeter erneut versuchen.
   * Veraendert die uebergebene Nachricht nicht. Lokales Echo und spaeteres ACK
   * kommen ueber read() mit eindeutiger transmission. true bedeutet nicht ACK.
   * Nur aus dem Kommunikationstask aufrufen; fuehrt auch Initialisierung/Status fort.
   */
  bool write(const Message& message);
  /** @brief Uebergibt ein Datenframe an die Hardware, ohne auf Senden/ACK zu warten.
   * @param message Nutzdaten mit id, extended, length und data[0..length-1].
   * @return true wenn angenommen; false bei ungueltigem Frame, Initialisierung,
   *         vollem TX-FIFO oder Bus-Off. Bei false kann der Aufrufer spaeter erneut versuchen.
   * Veraendert die uebergebene Nachricht nicht. Lokales Echo und spaeteres ACK
   * kommen ueber read() mit eindeutiger transmission. true bedeutet nicht ACK.
   * Nur aus dem Kommunikationstask aufrufen; fuehrt auch Initialisierung/Status fort.
   */
  bool write(Message& message) { return write((const Message&)message); }
  /** @brief Holt hoechstens ein RX-Frame, lokales Echo oder TX-Statusereignis ab.
   * @param message Ziel; bleibt bei false unveraendert. event unterscheidet
   *        Received, LocalEcho und TxConfirmed. own markiert eigene Frames.
   * @return true bei einem Ereignis, false wenn keines verfuegbar ist oder Init noch laeuft.
   * timestampUs: Hardware-Framebeginn seit CAN-Init (timestampValid beachten).
   * Beim LocalEcho ist es die Einreihzeit; TxConfirmed behaelt dieselbe Zeit.
   * ack gilt nur fuer bestaetigte eigene Normalbus-Sendungen, nicht fuer fremden RX.
   * Remote/FD werden verworfen. Kein Warten; zyklisch im Kommunikationstask aufrufen.
   * Beispiel: CAN::Message m; if (uC.CAN.read(m)) { ... }
   */
  bool read(Message& message);
  // Laufzeitstatus und gemeinsame Zeitbasis
  /** @brief Fuehrt einen Initialisierungsschritt oder aktualisiert CAN-Status/Zeitbasis.
   * Nicht blockierend: bei noch fehlender Hardwarebestaetigung sofort zurueck.
   * Im Betrieb: PSR/ECR, Bus-Off, RX-Verlustanzeige und Zeitstempel-Epochen erfassen.
   * read(buffer) ruft dies bereits auf, auch bei vollem Puffer. Fuer reines Status-
   * Polling separat im gleichen Task verwenden. Kein eigener Timer oder IRQ.
   */
  void pollStatus();
  /** @brief Zeit seit CAN-Initialisierung in Mikrosekunden (uint64_t).
   * @return Aktuelle CAN-Zeit; 0 vor abgeschlossener Initialisierung.
   * Aufloesung: eine nominale Bitzeit (1 Mbit/s: 1 us, 500 kbit/s: 2 us).
   * Gleiche Zeitbasis wie RX. Nur aus dem Kommunikationstask aufrufen.
   * Mindestens einmal pro 65536 Bitzeiten bedienen (1 Mbit/s: <65.536 ms).
   * Kein Zusatz-Timer/IRQ. Mehrere unbeobachtete Ueberlaeufe sind nicht rekonstruierbar. */
  uint64_t nowUs();
  /** @brief Fordert nach Bus-Off den Hardware-Wiederanlauf an, ohne zu warten.
   * @return true wenn bei initialisiertem CAN und aktivem Bus-Off angefordert;
   *         false wenn nicht erforderlich/moeglich. true heisst nicht bereits wieder online.
   * Die Hardware fuehrt die CAN-Recovery-Sequenz aus; status.busOff und txReady()
   * zeigen den weiteren Zustand. Nur aus dem Kommunikationstask aufrufen.
   */
  bool recover();

  // Ringpuffer-Anbindung
  /** @brief Verschiebt maximal drei RX-/Echo-/Statusereignisse in den Software-Ring.
   * @param buffer RingBuffer von CAN::Message mit GetFree() und push().
   * @return Anzahl eingefuegter Ereignisse (0..3).
   * Bei vollem Ring keine Entnahme aus der Hardware; Status/Init werden trotzdem
   * bedient. Hardware-FIFO begrenzt, Verluste unter status.rxLost sichtbar.
   * Beispiel in Task2: uC.CAN.read(CAN_RXdata);
   */
  template<class Buffer> uint32_t read(Buffer& buffer) {
    pollStatus();
    uint32_t count = 0;
    Message message;
    while (count < 3 && buffer.GetFree() && read(message)) {
      buffer.push(message);
      ++count;
    }
    return count;
  }
  /** @brief Uebergibt maximal drei Eintraege aus einem Software-TX-Ring an CAN.
   * @param buffer RingBuffer von CAN::Message mit peek() und pop().
   * @return Anzahl von der Hardware angenommener Frames (0..3), keine ACK-Anzahl.
   * Bei Initialisierung, vollem FIFO oder Bus-Off bleibt der Eintrag im Ring.
   * Ungueltige Frames werden entfernt und in status.invalidTx gezaehlt.
   * Nur ein Produzent und ein Konsument je Ring. Beispiel: uC.CAN.write(CAN_TXdata);
   */
  template<class Buffer> uint32_t write(Buffer& buffer) {
    pollStatus();
    uint32_t count = 0;
    Message message;
    for (uint32_t budget = 0; budget < 3 && buffer.peek(&message); ++budget) {
      if (!valid(message)) { buffer.pop(&message); ++status.invalidTx; continue; }
      if (!write(message)) break;
      buffer.pop(&message);
      ++count;
    }
    return count;
  }
private:
  void advanceStartup();
  void configureHardware();
  bool configured = false;

  // Drei Hardware-TX-Plaetze: Echo und spaetere Bestaetigung bleiben gekoppelt.
  uint32_t pendingEcho = 0, pendingTx = 0, echoRead = 0;
  uint64_t nextTransmission = 0;
  Message echoes[3] = {};

  // Zeitbasis und Zeitstempel der drei Hardware-RX-Plaetze.
  uint64_t ticks = 0;
  uint16_t lastCounter = 0;
  uint32_t cachedRx = 0;
  uint64_t rxTime[3] = {};
  bool rxTimeValid[3] = {};
  void sampleTime();
  void cacheReceiveTimes();
  uint64_t microseconds(uint64_t value) const;
};
