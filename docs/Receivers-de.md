# Empfängerbusse

<sub>[English](Receivers.md) · **Deutsch**</sub>

Diese Seite beschreibt den Anschluss eines Empfängers und die Anzeige
seiner Daten auf RECEIVER.

## Unterstützung

| Bus | Leitung | Stand |
| --- | --- | --- |
| S.BUS | invertierter 8E2-UART (UART: Universal Asynchronous Receiver-Transmitter), 100000 Baud, ein Pin | an einem Programmierport der Boards 1 und 2 empfangen und im Panel dekodiert |
| SUMD (Graupner HoTT) | UART, 8N1, nicht invertiert, 115200 Baud, ein Pin | an einem Programmierport der Boards 1 und 2 empfangen und im Panel dekodiert |
| iBUS, CRSF, SRXL2, EX Bus mit 125000 und 250000 Baud | UART, 8N1, je ein Pin | der IOmcu empfängt ihre Bytes ([Empfängerbus an einem Programmierport](LinkRx-de.md)); das Panel hat keinen Decoder dafür |

Jeder Bus ist eine Signalleitung plus Masse an einen Pin des IOmcu.
Externe Bauteile sind nicht nötig. Der IOmcu empfängt nur; SRXL2-Senden, das ein
Empfänger für seinen Handshake brauchen kann, ist nicht gebaut. Die Boards 3
und 4 bedienen die Empfänger-Pages nicht.

## Einen Empfänger anschließen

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

Das Bus-Feld listet S.BUS und SUMD, ein Tipp auf eine Zeile wählt den Bus. Ein
Buswechsel schließt die Leitung und öffnet sie neu mit Baudrate, Zeichenformat
und Eingangspegel des neuen Busses. Die Einstellung `rx_bus` hält 0 für AUTO
oder die Nummer eines Busses plus 1 (S.BUS 1, SUMD 3), `rx_port` den Port, 0 bis
3. AUTO öffnet S.BUS, bis das Panel einen Bus finden kann; die Liste hat keinen
AUTO-Eintrag.

Solange die Leitung offen ist, darf die Bench armen und ihre anderen Ausgänge
treiben. Nur die PWM des gehaltenen Ports ist blockiert. Ein STOP, eine
Stopp-Flanke, ein verlorener Heartbeat und ein 200ms stiller Link parken die
Leitung; das Zustandsfeld zeigt dann KEIN SIGNAL mit
`Leitung nach Stopp geparkt. Tippen zum Hören.`, und ein Tipp auf das Zustandsfeld öffnet die
Leitung neu.

## Zustände

RECEIVER zeigt bis zu sechzehn Kanäle mit Verlauf, die zwei Digitalkanäle von
S.BUS, die Anzahl der Frames pro Sekunde und die Zähler für Frames, Resyncs,
fehlerhafte Endbytes (BAD TAIL) oder fehlerhafte CRCs (BAD CRC) und LINE ERR.
Ein Bus mit weniger Kanälen im Frame lässt die Spuren dahinter leer. Das
Zustandsfeld zeigt einen der folgenden Zustände:

| Zustand | Bedeutung | Maßnahme |
| --- | --- | --- |
| LIVE | Frames kommen an, der Sender wird empfangen | die Werte sind gültig |
| FRAME LOST | dieser Frame kam nicht unversehrt an | in großer Entfernung vereinzelt; gehäuft am Prüfstand weist auf Verdrahtung oder Decoder |
| FAILSAFE | der Empfänger hat den Sender verloren und sendet seine Failsafe-Werte | als Stopp behandeln; die Werte sind formal gültig, aber keine gültigen Stellvorgaben des Senders |
| KEIN SIGNAL | kein Frame innerhalb der Stillezeit des Busses (100ms bei S.BUS und SUMD), oder die Leitung hört nicht; die Zeile unter dem Wort nennt den Grund | Empfängerversorgung, Verdrahtung, Port; ein Tipp auf das Wort nach einem Stopp oder einer Ablehnung |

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

## SUMD

Quelle: Graupner, "HoTT SUMD Data Protocol", Revision 01, 06/12/12,
<https://www.deviationtx.com/media/kunena/attachments/98/HoTT-SUMD-Spec-REV01-12062012-pdf.pdf>.
Der Decoder (`protocols/sumd`) ist aus diesem Dokument geschrieben.

- Leitung: 115200 Baud, 8 Datenbits, keine Parität, 1 Stoppbit, nicht
  invertiert. Der IOmcu zieht den Pin hoch, solange er hört. Der Empfänger
  sendet alle 10ms einen Frame, die Bytes eines Frames weniger als 50us
  auseinander.
- Frame: Herstellerbyte 0xA8, Status, Kanalzahl n (2 bis 32), n Kanalwörter zu
  16 Bit (High-Byte zuerst) und ein CRC-16 (High-Byte zuerst). Der längste Frame
  hat 69 Bytes. ROHDATEN zeigt bis zu 72 Bytes.
- Status 0x01 ist ein Live-Frame. Status 0x81 ist ein Frame mit den
  Failsafe-Werten des Senders: die Seite zeigt FAILSAFE. Jeder andere Status ist
  ein ungültiger Frame; der Decoder verwirft ihn und zählt die Bytes in RESYNC.
- Ein Kanalwort ist das 8-fache der Pulsbreite in Mikrosekunden: 12000 sind
  1500us, 8800 sind 1100us, 15200 sind 1900us. Die Spuren zeigen die ersten 16
  Kanäle; ein Frame mit mehr Kanälen wird ganz dekodiert und sein CRC über alles
  geprüft.
- CRC: Polynom 0x1021, Bit 15 zuerst, über Kopf und Daten. Die Spezifikation
  gibt die Update-Funktion und keinen Startwert für das Register an. Der Decoder
  startet es mit 0 (der Startwert von CRC-16/XMODEM). Ein Frame eines
  Empfängers ist gegen diesen Wert nicht geprüft (nicht gemessen). Ist der Wert
  falsch, wird kein Frame angenommen: BAD CRC zählt jeden Frame, und der
  Zustand bleibt KEIN SIGNAL.
- Eine Stille von 1000us innerhalb eines Frames verwirft ihn (ein gewählter
  Wert; das Dokument nennt 50us Byteabstand und 10ms Framezeit). Ein Frame mit
  falschem CRC wird in BAD CRC gezählt und nicht gezeigt; der Decoder sucht dann
  das nächste 0xA8 in den Bytes, die er hielt.
- Die Kanalzahl ist eine Einstellung des Empfängers. Ein Empfänger mit 2 Kanälen
  sendet Frames mit 2 Wörtern, und die Spuren hinter CH02 bleiben leer.

## Empfänger auf PWM-Ausgängen

Ab Link-Protokoll 4.53 kann der IOmcu die Leitung eines S.BUS- oder
SUMD-Empfängers decodieren und PWM-Ausgänge aus seinen Kanälen steuern (die
Page `RX_PASS`,
[LinkRx](LinkRx-de.md#bus-empfänger-auf-den-pwm-ausgängen-rx_pass)). Das Panel
hält die Zuordnung und den Schalter; der Puls läuft nicht durch das Panel.

1. RECEIVER öffnen und den Bus und den Port wählen, an dem der Empfänger hängt.
   Ein anderer Bus als S.BUS oder SUMD wird abgelehnt.
2. Auf OUTPUTS in der Übersicht (Protokoll OFF) einen Servo-PWM-Ausgang
   antippen. Seine Liste nennt den Ausgang und bietet K 1 bis K 16, UMKEHREN
   und ENTFERNEN. Der Ausgang folgt dem angetippten Empfängerkanal: die 1000us
   bis 2000us des Empfängers werden auf die Pulsgrenzen des Ausgangs
   skaliert. Ein Gas-Ausgang, ein DShot-Ausgang und ein PPM-Ausgang nehmen
   keinen Kanal. Die Zuordnung steht in den Einstellungen des Panels und
   bleibt nach einem Neustart.
3. Auf RECEIVER DURCHLEITUNG antippen. Sie zeigt EIN in Grün, sobald der IOmcu
   sie freigibt; der rechte Platz zeigt den Zustand und, wenn es einen gibt,
   warum sie nicht läuft. Bei ARMED nehmen Zuordnung und Schalter keine
   Änderung an: erst auf SAFE schalten.
4. Solange die Durchleitung freigegeben ist und der Prüfstand SAFE ist, trägt
   der rechte Platz der Fußleiste ARM, ein Halten von 2s. Es setzt die
   Oberflächen-Rolle über denselben Arming-Dienst wie das ARM von SERVO, so
   dass ARMED, das Band, STOP und jeder Stopp-Weg wie bei jedem ARM wirken;
   die zugeordneten Ausgänge pulsen, sobald sie LIVE oder HALTEN sind. Der
   Platz zeigt dann DISARM, das beim Drücken wirkt. Verlässt man RECEIVER,
   während ein von dort gesendetes ARM steht, geht ein DISARM, wie bei SERVO
   und SERVO NODE; die Durchleitung bleibt freigegeben, ungesetzt pulst nichts.

Das Band zeigt auf jedem Bildschirm den Chip RX>PWM, solange der Zustand LIVE
oder HOLD ist. Ein Tipp auf den Chip öffnet seinen Kasten. ROHDATEN listet
jeden zugeordneten Ausgang als `PWM02 <- CH1 1,512us`, ein umgekehrter mit REV.

| Zustand | Ausgang |
| --- | --- |
| WARTEN | kein Puls: weniger als 3 gute Frames seit EIN |
| LIVE | folgt dem Empfänger |
| HALTEN | hält den letzten Wert: ein Frame ging verloren oder wurde verworfen |
| FAILSAFE | sofort kein Puls; das Failsafe-Flag des Empfängers ist gesetzt |
| SILENT | kein Puls: kein guter Frame in 100ms |

Nach FAILSAFE, SILENT oder WARTEN kommt der Ausgang nach 3 guten Frames in
Folge zurück, ohne neues ARM. STOP, ein Fehler, ein verlorener Link, ein
verlorener Heartbeat und eine Empfängerleitung, die ausfällt, schalten die
Durchleitung aus; DURCHLEITUNG zeigt AUS, und ein Tipp schaltet sie wieder
ein. Nach einem Neustart des Panels oder des IOmcu ist sie immer AUS. Das
Arming gilt je Rolle und für die ganze Bank: solange irgendein Ausgang
gespeist wird (Durchleitung freigegeben mit einem zugeordneten Ausgang), nimmt
SERVO kein ARM für irgendein Ziel an. Dasselbe gilt, solange das Panel nicht weiß, dass die Durchleitung aus ist: vor dem ersten Statuslesen nach dem Link-Aufbau, nach 3 unbeantworteten Statuslesungen in Folge, solange ein AUS aussteht und solange EIN nicht zurückgelesen ist. Der Bildschirm sagt `Der Zustand der Durchleitung wird bestätigt. Gleich noch einmal.`, und die Steuerung prüft es dort noch einmal, wo das ARM angewendet wird. Ein Lesen mit ENABLE 0 oder ein IOmcu ohne die Page beendet das Warten; die Oberflächen-Rolle wird auf RECEIVER
gesetzt. Das ARM von RECEIVER wird abgelehnt, solange ein SERVO-Lauf die Rolle
hält. AUS wird bei ARMED immer angenommen: die zugeordneten Ausgänge gehen in
Ruhe an den Prüfstand zurück. Die Boards 3 und 4 und ein IOmcu vor 4.53 bieten die Page nicht an.

Grenzen: CRSF, EX Bus und die automatische Buswahl werden auf dem IOmcu nicht
decodiert; die Liste auf OUTPUTS reicht an die Bankkanäle 1 bis 8 der ersten
OUTPUTS-Page; das Pulstiming am Pin, die Latenzwerte und das Verhalten an
einem Empfänger und einem Servo sind nicht gemessen.

## Decoder-Regeln

Nutze für die Framegrenzen ein zuverlässigeres Merkmal als das Header-Byte,
wenn das Protokoll eines bietet. Decodiere bei jedem Decoder das
Failsafe-Flag vor den Kanälen. Jeder Decoder wird aus seiner Spezifikation geschrieben; die
Lizenzregel steht in
[STATUS.md](https://github.com/subtilitas/rcbench/blob/main/STATUS.md).
