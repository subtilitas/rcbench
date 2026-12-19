# Empfängerbusse

<sub>[English](Receivers.md) · **Deutsch**</sub>

Diese Seite beschreibt den Anschluss eines Empfängers und die Anzeige
seiner Daten auf RECEIVER.

## Unterstützung

| Bus | Leitung | Stand |
| --- | --- | --- |
| S.BUS | invertierter 8E2-UART (UART: Universal Asynchronous Receiver-Transmitter), 100000 Baud, ein Pin | an einem Programmierport der Boards 1 und 2 empfangen und im Panel dekodiert |
| iBUS, SUMD, CRSF, SRXL2, EX Bus mit 125000 und 250000 Baud | UART, 8N1, je ein Pin | der IOmcu empfängt ihre Bytes ([Empfängerbus an einem Programmierport](LinkRx-de.md)); das Panel hat noch keinen Decoder dafür |

Jeder Bus ist eine Signalleitung plus Masse an einen Pin des IOmcu.
Externe Bauteile sind nicht nötig. Der IOmcu empfängt nur; SRXL2-Senden, das ein
Empfänger für seinen Handshake brauchen kann, ist nicht gebaut. Die Boards 3
und 4 bedienen die Empfänger-Pages nicht.

## Einen S.BUS-Empfänger anschließen

Der Empfänger hängt an einer Position von J1 auf dem rbmod-Träger. Die
Positionen 1 bis 4 sind die Programmierports PROGP01 bis PROGP04 (GPIO 0, 13, 14
und 15).

| Empfänger | J1, Position n |
| --- | --- |
| Signal | der Signalpin |
| Masse | Masse |
| Versorgung | der Versorgungspin der Position, den das Feld PROG 5V speist |

1. Öffne RECEIVER im Menü. Der IOmcu öffnet die Leitung auf dem Port, der im
   Port-Feld rechts der Reiter gewählt ist, und hält sie, solange die Seite oben ist.
2. Wähle den Port im Port-Feld. Es nennt ihn wie die Seite SERVO,
   `PROGP02  GPIO 13`. Ein Portwechsel schließt die Leitung und öffnet sie neu.
3. Schalte die Versorgung des Empfängers mit PROG 5V EIN ein, ein 2s-Halten im
   Feld unter den Spuren. PROG 5V AUS wirkt beim Drücken. Das Feld schaltet die
   Versorgung aller vier Ports gemeinsam; beim Verlassen von RECEIVER wird sie
   ausgeschaltet, wenn diese Seite sie eingeschaltet hat. Die Strombegrenzung der
   Versorgung für einen Empfänger ist nicht gemessen.
4. Das Zustandsfeld zeigt LIVE, sobald Frames ankommen.

Das Bus-Feld zeigt S.BUS. Die Einstellung `rx_bus` hält 0 für AUTO oder die
Nummer eines Busses plus 1, `rx_port` den Port, 0 bis 3. AUTO öffnet S.BUS, bis
das Panel einen Bus finden kann; die Liste bietet nur S.BUS an.

Solange die Leitung offen ist, darf die Bench armen und ihre anderen Ausgänge
treiben. Nur die PWM des gehaltenen Ports ist blockiert. Ein STOP, eine
Stopp-Flanke, ein verlorener Heartbeat und ein 200ms stiller Link parken die
Leitung; das Zustandsfeld zeigt dann KEIN SIGNAL mit
`Leitung nach Stopp geparkt. Tippen zum Hören.`, und ein Tipp auf das Zustandsfeld öffnet die
Leitung neu.

## Zustände

RECEIVER zeigt sechzehn Kanäle mit Verlauf, die zwei Digitalkanäle, die
Anzahl der Frames pro Sekunde und die Zähler für Frames, Resyncs,
fehlerhafte Endbytes (Bad tail) und LINE ERR. Das Zustandsfeld zeigt einen der
folgenden Zustände:

| Zustand | Bedeutung | Maßnahme |
| --- | --- | --- |
| LIVE | Frames kommen an, der Sender wird empfangen | die Werte sind gültig |
| FRAME LOST | dieser Frame kam nicht unversehrt an | in großer Entfernung vereinzelt; gehäuft am Prüfstand weist auf Verdrahtung oder Decoder |
| FAILSAFE | der Empfänger hat den Sender verloren und sendet seine Failsafe-Werte | als Stopp behandeln; die Werte sind formal gültig, aber keine gültigen Stellvorgaben des Senders |
| KEIN SIGNAL | bei S.BUS kein Frame innerhalb 100ms, oder die Leitung hört nicht; die Zeile unter dem Wort nennt den Grund | Empfängerversorgung, Verdrahtung, Port; ein Tipp auf das Wort nach einem Stopp oder einer Ablehnung |

LEITUNG (LINE ERR im Englischen) summiert seit dem Öffnen der Leitung die Bytes mit Paritäts- oder
Framing-Fehler, die auf der Leitung verlorenen Bytes und die Records, die der IOmcu
nicht halten konnte. Keiner davon schaltet einen Ausgang ab. Die
Stillezeiten betragen 100ms bei S.BUS, iBUS, SUMD und SRXL2, 250ms bei CRSF und
200ms bei EX Bus.

Ein Empfänger im Failsafe sendet sechzehn plausible, gleichmäßig laufende
Kanalwerte. Schalte zum Prüfen des Failsafe-Verhaltens den Sender aus und beobachte
das Zustandsfeld. Bei den meisten Empfängern ist
das Failsafe-Verhalten einstellbar.

## S.BUS

- Keine Prüfsumme. Der Decoder erkennt Framegrenzen an der Lücke zwischen den
  Frames, nicht am Header-Byte, das auch ein gültiger Kanalwert ist.
- Frame: 25 Bytes. Header 0x0F, sechzehn 11-Bit-Kanäle lückenlos gepackt, ein
  Flags-Byte mit den zwei Digitalkanälen, Frame-lost und Failsafe, und ein
  Footer.
- Footer: laut Spezifikation 0x00; Empfänger senden auch 0x04, 0x14, 0x24 und
  0x34. Der Decoder akzeptiert ein unteres Nibble von 0x0 oder 0x4.

## Decoder-Regeln

Nutze für die Framegrenzen ein zuverlässigeres Merkmal als das Header-Byte,
wenn das Protokoll eines bietet. Decodiere bei jedem Decoder das
Failsafe-Flag vor den Kanälen. Jeder Decoder wird aus seiner Spezifikation geschrieben; die
Lizenzregel steht in
[STATUS.md](https://github.com/subtilitas/rcbench/blob/main/STATUS.md).
