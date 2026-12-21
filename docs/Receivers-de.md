# Empfängerbusse

<sub>[English](Receivers.md) · **Deutsch**</sub>

Diese Seite beschreibt den Anschluss eines Empfängers und die Anzeige
seiner Daten auf RECEIVER.

## Unterstützung

| Bus | Leitung | Stand |
| --- | --- | --- |
| S.BUS | invertierter 8E2-UART (UART: Universal Asynchronous Receiver-Transmitter), 100000 Baud, ein Pin | an einem Programmierport der Boards 1 und 2 empfangen und im Panel dekodiert |
| SUMD (Graupner HoTT) | UART, 8N1, nicht invertiert, 115200 Baud, ein Pin | an einem Programmierport der Boards 1 und 2 empfangen und im Panel dekodiert |
| CRSF (TBS Crossfire, ExpressLRS) | UART, 8N1, nicht invertiert, 416666 Baud, ein Pin, nur vom Empfänger zur Bench | an einem Programmierport der Boards 1 und 2 empfangen und im Panel dekodiert |
| EX Bus (JETI) mit 125000 Baud (EX125) und 250000 Baud (EX250) | UART, 8N1, nicht invertiert, ein Pin, nur vom Empfänger zur Bench | an einem Programmierport der Boards 1 und 2 empfangen und im Panel dekodiert |
| iBUS, SRXL2 | UART, 8N1, je ein Pin | der IOmcu empfängt ihre Bytes ([Empfängerbus an einem Programmierport](LinkRx-de.md)); das Panel hat keinen Decoder dafür |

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

Das Bus-Feld listet AUTO, S.BUS, SUMD, CRSF, EX125 und EX250, ein Tipp auf eine Zeile wählt den Bus. Solange der Bus S.BUS ist, endet die Liste mit der S.BUS-Skala ([Skala](#skala)). Ein
Buswechsel schließt die Leitung und öffnet sie neu mit Baudrate, Zeichenformat
und Eingangspegel des neuen Busses. Die Einstellung `rx_bus` hält 0 für AUTO
oder die Nummer eines Busses plus 1 (S.BUS 1, SUMD 3, CRSF 4, EX125 6, EX250 7), `rx_port` den Port, 0 bis
3.

### AUTO

AUTO sucht den Bus des Empfängers. Die Steuerungsaufgabe öffnet auf dem
gewählten Port einen Bus nach dem anderen und verlässt einen Bus, wenn seine
Zeit um ist:

| Schritt | Regel |
| --- | --- |
| Reihenfolge | S.BUS, SUMD, CRSF, EX250, EX125, danach wieder S.BUS. Busse, die das Panel nicht dekodiert, werden nicht versucht |
| Zeit | 600ms, gezählt ab dem Moment, in dem der IOmcu die Leitung auf dem geprüften Bus als offen meldet; solange die Leitung schließt oder öffnet, läuft keine Zeit |
| Gefunden | der Decoder des Busses nimmt 3 Frames nach Beginn der Zeit an (Frames davor, etwa bei der Rückkehr zum vorher gefundenen Bus, zählen nicht), und die Frames mit richtigem Anfang und falschem Ende oder falscher CRC (BAD TAIL, BAD CRC) machen höchstens ein Achtel der angenommenen Frames aus |
| Gehalten | ein gefundener Bus bleibt offen, solange er sendet |
| Verloren | der Decoder meldet Stille (100ms bei S.BUS und SUMD, 250ms bei CRSF, 200ms bei EX Bus), und 2000ms später beginnt die Suche wieder bei S.BUS |

Während ein Bus geprüft wird, steht in der Zeile BUS `TESTE SUMD`, und der
Zustandsblock nennt ihn: `Suche den Bus: teste SUMD.` Ist ein Bus gefunden,
steht dort `AUTO SUMD`. Ein von Hand gewählter Bus wird so geöffnet, wie er ist,
und nie gesucht. Ein STOP, eine Stop-Flanke, ein Sicherheits-Stopp und ein
stiller Link parken die Leitung, und die Suche steht mit ihr still: Solange die
Leitung geparkt ist, wird kein Bus geöffnet und keiner aufgegeben, und die Zeile
BUS behält den zuletzt gefragten Bus. Ein Tipp auf das Zustandsfeld öffnet die
Leitung auf diesem Bus wieder und beginnt seine Zeit neu. Jede Wahl im Bus-Feld
(ein Bus oder AUTO) oder im Port-Feld ist die Anfrage des Nutzers, auch wenn sie
den Bus oder Port nennt, der schon gilt: Sie öffnet die Leitung und beginnt bei
AUTO die Suche bei S.BUS. Nichts sonst setzt eine geparkte Leitung oder die
Suche fort. Ein STOP im selben 5ms-Durchlauf wie eine Wahl oder ein Tipp lässt
die Leitung geparkt. Das Panel sendet ein OPEN oder REFORMAT nur für eine
Anfrage des Nutzers (eine Wahl, ein Tipp, das Öffnen des Bildschirms, ein
Link, der wieder da ist) oder für einen Schritt der Suche auf einer Leitung,
die läuft und nicht geparkt ist; jede Anfrage gibt ein Kommando (höchstens
3-mal wiederholt, wenn keine Antwort kommt), und jeder spätere STOP hebt es
auf. Eine Page, die STOPPED meldet, bleibt STOPPED bis zur nächsten Anfrage
des Nutzers, was auch immer sie gestoppt hat: der STOP des Panels, der
Sicherheits-Stopp, eine Stop-Flanke oder die Page, die die Leitung abgibt.
Ein STOP, dessen Antwort verloren geht, und eine Anfrage gleich danach lassen
die Page auf STOPPED; die nächste Wahl oder der nächste Tipp öffnet sie. Ein Kommando, das in 4 Sendungen keine Antwort bekommt, endet ebenso: Die
Zustandszeile lautet `IOmcu antwortet nicht. Tippen für neuen Versuch.`, die
Leitung bleibt, wie sie ist, nichts wird erneut gesendet, und die Suche steht
still bis zu einem Tipp oder einer Wahl. Ein Portwechsel beginnt die Suche wieder bei S.BUS.

Ein Decoder nimmt nur Frames mit eigenem Anfang und eigenem Ende oder eigener
CRC an, deshalb gibt der Datenstrom eines Busses am Decoder eines anderen
keinen Frame. S.BUS hat keine Prüfsumme: Seine Frames gelten allein durch das
Endbyte (unteres Halbbyte 0 oder 4), was die Regel 1 zu 8 oben bei einer mit
falscher Baudrate gelesenen Leitung hält. SUMD und iBUS teilen das
Leitungsformat (115200 Baud, 8N1); sie werden an Anfang und Prüfsumme
unterschieden, und das Panel dekodiert nur SUMD, ein Empfänger mit iBUS wird
also nicht gefunden. Die beiden EX-Bus-Raten tragen dieselben Pakete; die
Leitung unterscheidet sie an der Baudrate, EX250 kommt zuerst. Ein Empfänger,
der erst nach einem Handshake sendet oder seltener als alle 600ms, kann
verlassen werden, bevor er gefunden ist; ein von Hand gewählter Bus hat keine
Zeit.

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
Bei CRSF steht der Linkbericht des Empfängers an der Stelle der
Digitalkanäle.
Ein Bus mit weniger Kanälen im Frame lässt die Spuren dahinter leer. Das
Zustandsfeld zeigt einen der folgenden Zustände:

| Zustand | Bedeutung | Maßnahme |
| --- | --- | --- |
| LIVE | Frames kommen an, der Sender wird empfangen | die Werte sind gültig |
| FRAME LOST | dieser Frame kam nicht unversehrt an | in großer Entfernung vereinzelt; gehäuft am Prüfstand weist auf Verdrahtung oder Decoder |
| FAILSAFE | der Empfänger hat den Sender verloren und sendet seine Failsafe-Werte | als Stopp behandeln; die Werte sind formal gültig, aber keine gültigen Stellvorgaben des Senders |
| KEIN SIGNAL | kein Frame innerhalb der Stillezeit des Busses (100ms bei S.BUS und SUMD, 250ms bei CRSF, 200ms bei EX Bus), oder die Leitung hört nicht; die Zeile unter dem Wort nennt den Grund | Empfängerversorgung, Verdrahtung, Port; ein Tipp auf das Wort nach einem Stopp oder einer Ablehnung |

LEITUNG (LINE ERR im Englischen) summiert seit dem Öffnen der Leitung die Bytes mit Paritäts- oder
Framing-Fehler, die auf der Leitung verlorenen Bytes und die Records, die der IOmcu
nicht halten konnte. Keiner davon schaltet einen Ausgang ab. Die
Stillezeiten betragen 100ms bei S.BUS, iBUS, SUMD und SRXL2, 250ms bei CRSF und
200ms bei EX Bus.

Ein Empfänger im Failsafe sendet sechzehn plausible, gleichmäßig laufende
Kanalwerte. Schalte zum Prüfen des Failsafe-Verhaltens den Sender aus und beobachte
das Zustandsfeld. Bei den meisten Empfängern ist
das Failsafe-Verhalten einstellbar.

## ROHDATEN

Der Tab ROHDATEN von RECEIVER zeigt die Bytes des letzten Frames, acht je Zeile,
und darunter diese Zeilen:

- Die Bytezahl des Frames und die Framelücke des Busses: die Stille, bei der der
  Decoder einen Frame beendet. Die Lücke ist eine Konstante des Protokolls
  (2000us bei S.BUS, 1000us bei SUMD), keine Messung am Empfänger. Ein Bus, der
  einen Frame durch Länge und CRC (Cyclic Redundancy Check) beendet, zeigt keine Lücke.
- RESYNC und BAD TAIL (BAD CRC, wo die Frames mit einer CRC enden): die Zähler
  des Decoders.
- PARITY, FRAMING, LOST und DROPPED: die Teile von LEITUNG (LINE ERR).
- BYTES und BURSTS: was die Leitung empfangen hat.

Alle Zähler zählen ab dem Öffnen der Leitung. Der IOmcu führt sie; jeder hält
bei 65535 an, außer BYTES. Ein Zähler zeigt `---`, solange die Leitung nicht
hört.

| Zähler | Zählt | Einheit |
| --- | --- | --- |
| PARITY | Bytes mit falschem Paritätsbit | je Byte |
| FRAMING | Bytes mit niedrigem Stoppbit | je Byte |
| LOST | Verluste auf der Leitung: der Empfangsring rundum beschrieben, bevor ein Lesen kam (Stillstand von 178ms oder mehr), ein stehengebliebener FIFO (First-in-first-out-Puffer), ein DMA-Fehler (Direct Memory Access) | je Ereignis |
| DROPPED | Records, die die Warteschlange des IOmcu zum Panel nicht halten konnte | je Record |
| BYTES | empfangene Bytes | je Byte |
| BURSTS | begonnene Bursts: Bytes mit weniger als 4 Zeichenzeiten Abstand sind ein Burst | je Burst |

LEITUNG auf der Zustandskarte ist PARITY + FRAMING + LOST + DROPPED. Wächst
LEITUNG, während RESYNC und BAD TAIL bei 0 bleiben, zeigen diese Zeilen, ob die
Bytes des Empfängers falsch sind (PARITY, FRAMING) oder die Leitung oder das
Panel sie verloren haben (LOST, DROPPED).

![ROHDATEN mit den Leitungszählern](img/de/analyser-raw-lineerr.png)

Die Blöcke von ROHDATEN haben feste Plätze: das Bytegitter in den linken
278px ab Körper-y 112, die Liste der Ausgänge, die der Empfänger steuert
([Empfänger auf PWM-Ausgängen](#empfänger-auf-pwm-ausgängen)), ab x 308 und die
vier Zeilen (Bytezahl, Decoderzähler, zwei Zeilen Leitungszähler) unter
beiden, ab y 300 im Abstand von 20px. Die Zeilen enden bei y 376, über dem
Feld PROG 5V bei y 380. Die Byte-Zeilen stehen bis zu 8 Zeilen (64 Bytes)
24px auseinander, darüber 18px, sodass ein Frame von bis zu 72 Bytes (SUMD 69,
CRSF 64, EX Bus 32, S.BUS 25) über y 300 endet. Die Liste hat 8 Zeilen je
Spalte, zwei Spalten für 9 bis 16 Ausgänge. Ohne dekodierten Frame steht der
Text "Noch keine Daten dekodiert." an der Stelle des Gitters; die Zeilen der
Bytezahl und des Decoders entfallen.

![ROHDATEN mit einem 72-Byte-Frame und dem Feld PROG 5V](img/de/analyser-raw-long-rbmod.png)

![ROHDATEN ohne Frame, mit 16 zugeordneten Ausgängen und dem Feld PROG 5V](img/de/analyser-raw-nodata-rbmod.png)

## S.BUS

- Keine Prüfsumme. Der Decoder erkennt Framegrenzen an der Lücke zwischen den
  Frames, nicht am Header-Byte, das auch ein gültiger Kanalwert ist.
- Frame: 25 Bytes. Header 0x0F, sechzehn 11-Bit-Kanäle lückenlos gepackt, ein
  Flags-Byte mit den zwei Digitalkanälen, Frame-lost und Failsafe, und ein
  Footer.
- Footer: laut Spezifikation 0x00; Empfänger senden auch 0x04, 0x14, 0x24 und
  0x34. Der Decoder akzeptiert ein unteres Nibble von 0x0 oder 0x4.

### Skala

Ein Kanal ist ein Zählwert von 0 bis 2047. Welcher Zählwert welcher Puls ist,
unterscheidet sich zwischen Empfängern; der Bildschirm RECEIVER macht den Wert
mit einer von drei Zuordnungen zu Mikrosekunden. Jede ist eine Gerade, Puls =
Bezugspuls + (Zählwert - Bezugszählwert) * Steigung, auf 1us gerundet (eine
Hälfte nach oben) und auf 800us bis 2200us begrenzt:

| Skala | Bezug | Steigung |
| --- | --- | --- |
| FUTABA (Vorgabe) | 1024 ist 1500us | 0,625us je Zähler |
| FRSKY (EdgeTX) | 992 ist 1500us | 0,625us je Zähler |
| RADIOLINK | 171 ist 988us | 1024/1703us je Zähler (0,601) |

FUTABA ist die Vorgabe, weil Futaba das Protokoll festgelegt hat. Die
Zählwerte dreier Empfänger bei einem Sender, der 988us bei -100%, 1500us bei
0% und 2012us bei +100% zeigt:

| Empfänger | -100% | 0% | +100% |
| --- | --- | --- | --- |
| Graupner GR-16 (Futaba-Art) | 205 | 1024 | 1841 |
| Radiolink R8XM über MULTI RadLink | 171 | 1023 | 1874 |
| FrSky-Konvention | 172 | 992 | 1811 |

Die Skala wird auf RECEIVER eingestellt, solange der Bus S.BUS ist oder AUTO
S.BUS gefunden hat: die Busliste endet mit den Zeilen FUTABA, FRSKY und
RADIOLINK, durch einen Strich abgesetzt. Ein Tipp auf eine Zeile setzt die
Skala und schließt die Liste. Die Zeile BUS der Zustandskarte nennt die Skala
hinter dem Bus (`S.BUS FUTABA`). Die Einstellung heißt `sbus_in_scale` (0
FUTABA, 1 FRSKY, 2 RADIOLINK) und bleibt nach einem Neustart. Jede Spur von
KANÄLE zeigt den Zählwert, den der Empfänger gesendet hat, in der Schrift
6 x 12 unter ihrem Puls, damit sich die eingestellte Skala am Empfänger
prüfen lässt.

Eine Änderung der Skala gilt ab dem nächsten Frame. Ab Link 4.56 erreicht die
Skala auch den IOmcu. Die Durchleitung decodiert in `sbus_in_scale`, genommen,
beim Einschalten mit DURCHLEITUNG; eine Änderung der Skala, während DURCHLEITUNG an ist,
beendet sie, und die Fußzeile lautet `SKALA GEÄNDERT: NEU TIPPEN` (siehe
[Empfänger auf PWM-Ausgängen](#empfänger-auf-pwm-ausgängen)). Die S.BUS-Ausgabe
zählt in der Einstellung `sbus_out_scale`, der Zeile S.BUS-Skala der
SERVO-Liste ([Servo](Servo-de.md#sbus-servos)). Ein IOmcu vor 4.56 decodiert und
sendet FUTABA, was die Einstellungen auch halten, und das Panel sendet ihm kein
Skalabit: solange `sbus_in_scale` nicht FUTABA ist, lautet die Fußzeile von
RECEIVER `ALTER IOMCU LIEST NUR FUTABA`.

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

Ab Link-Protokoll 4.55 kann der IOmcu die Leitung eines S.BUS- oder
SUMD-Empfängers decodieren und PWM-Ausgänge aus seinen Kanälen steuern (die
Page `RX_PASS`,
[LinkRx](LinkRx-de.md#bus-empfänger-auf-den-pwm-ausgängen-rx_pass)). Das Panel
hält die Zuordnung und den Schalter; der Puls läuft nicht durch das Panel.

1. RECEIVER öffnen und den Bus und den Port wählen, an dem der Empfänger hängt.
   Ein anderer Bus als S.BUS oder SUMD wird abgelehnt. Bei S.BUS auch die
   Skala wählen ([Skala](#skala)); die Durchleitung decodiert in ihr.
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
SERVO kein ARM für irgendein Ziel an. Dasselbe gilt, solange das Panel nicht weiß, dass die Durchleitung aus ist: vor dem ersten Statuslesen nach dem Link-Aufbau, nach 3 unbeantworteten Statuslesungen in Folge, solange ein AUS aussteht und solange EIN nicht zurückgelesen ist. Ein gesendetes ENABLE 1, beantwortet oder nicht, und ein gesendeter Map-Frame, während der IOmcu eingeschaltet sein kann, zählen die zugeordneten Ausgänge ab dann als gespeist; nur ein Statuslesen danach, das ENABLE 0 oder die Ausgänge als nicht gespeist liest, löscht sie: eine Bestätigung allein nie, ein Lesen von davor ebenso wenig, und ein verlorener Link behält sie, bis nach seiner Rückkehr gelesen wurde. Der Bildschirm sagt `Der Zustand der Durchleitung wird bestätigt. Gleich noch einmal.`, und die Steuerung prüft es dort noch einmal, wo das ARM angewendet wird. Ein Lesen mit ENABLE 0 oder ein IOmcu ohne die Page beendet das Warten; die Oberflächen-Rolle wird auf RECEIVER
gesetzt. Das ARM von RECEIVER wird abgelehnt, solange ein SERVO-Lauf die Rolle
hält. AUS wird bei ARMED immer angenommen: die zugeordneten Ausgänge gehen in
Ruhe an den Prüfstand zurück. Die Boards 3 und 4 und ein IOmcu vor 4.55 bieten die Page nicht an.

Grenzen: CRSF, EX Bus und die automatische Buswahl werden auf dem IOmcu nicht
decodiert; die Liste auf OUTPUTS reicht an die Bankkanäle 1 bis 8 der ersten
OUTPUTS-Page; das Pulstiming am Pin, die Latenzwerte und das Verhalten an
einem Empfänger und einem Servo sind nicht gemessen.

## CRSF

Quelle: TBS, Crossfire-Protokollspezifikation,
<https://github.com/tbs-fpv/tbs-crsf-spec/blob/main/crsf.md>. Der Decoder
(`protocols/crsf`) ist aus diesem Dokument geschrieben.

- Leitung: 8N1, nicht invertiert, 3,3V-Pegel. Der IOmcu hört nur: er nimmt den
  Strom, den ein Empfänger an einen Flugregler sendet (sein TX-Pad), und sendet
  nichts. Die Einzeldraht-Halbduplex-Verbindung zwischen Handsender und Modul
  (400000 Baud) wird nicht unterstützt.
- Baudrate: Die Leitung ist auf 416666 eingestellt, die Rate, die die
  Spezifikation für die Flugreglerseite nennt. ExpressLRS-Empfänger senden
  420000, was die Spezifikation nicht nennt. Die Bitzeit bei 420000 ist 0,79%
  kürzer als bei 416666, und der Leser der Leitung hält im Host-Modell seines
  PIO-Programms 3% (ein Strom von 64 und 40 Zeichen mit 420000 wird ganz
  gelesen). Eine Einstellung liest daher beide. Der Teiler bei 150MHz ist
  22,5 und stellt die Bitzeit auf 0,00016% genau ein. Das Lesen eines
  Empfängers mit 420000 ist an Hardware nicht erfolgt (nicht gemessen).
- Frame: Sync 0xC8, Länge (2 bis 62), Typ, Nutzdaten, CRC-8 (Polynom 0xD5,
  Start 0, über Typ und Nutzdaten). Ein Frame hat höchstens 64 Bytes. Die Seite
  nutzt Typ 0x16 (RC-Kanäle: 16 Kanäle zu 11 Bit, 992 sind 1500us, 5/8us je
  Zählwert) und Typ 0x14 (Linkstatistik); jeder andere Typ wird am CRC geprüft
  und ignoriert. FRAMES zählt Frames vom Typ 0x16.
- Die Spuren zeigen die 16 Kanäle in Mikrosekunden: 172 sind 988us, 992 sind
  1500us, 1811 sind 2012us.
- LINK zeigt den Uplink-RSSI der stärkeren Antenne in dBm, die Uplink-Linkqualität
  in % und den Uplink-SNR in dB aus dem neuesten Frame vom Typ 0x14, und `---`,
  wenn seit dem neuesten 3000ms vergangen sind, auch solange Kanalframes weiterlaufen
  und auch wenn gar kein Byte mehr kommt. Das Alter wird auf der Uhr des Panels
  gezählt. ExpressLRS sendet ihn
  standardmäßig etwa 10-mal in der Sekunde.
- CRSF hat kein Failsafe-Flag. Ein Empfänger im Failsafe tut eines von zwei
  Dingen, einstellbar im Empfänger: Er sendet keinen Typ 0x16 mehr, und die Seite
  zeigt 250ms nach dem letzten Frame KEIN SIGNAL; oder er sendet Failsafe-Werte,
  und die Seite zeigt LIVE, weil diese Frames wie jeder andere aussehen. Schalte
  zum Prüfen des Failsafe eines Empfängers den Sender aus und beobachte, welches
  von beiden geschieht.
- Rate: Der IOmcu gibt dem Panel höchstens 100 Blöcke je Sekunde. Ein Strom von
  150 Frames je Sekunde (77 Blöcke je Sekunde) wird ganz übertragen. Über etwa
  190 Frames je Sekunde werden ganze Bursts verworfen und in LINE ERR gezählt,
  und RATE zeigt weniger als die Rate der Quelle. Das folgt aus dem Blockbudget
  ([Empfängerbus an einem Programmierport](LinkRx-de.md)); ein Empfänger mit 250
  oder 500 Frames je Sekunde ist nicht angeschlossen worden (nicht gemessen).

## EX Bus

Quelle: JETI model, "EX Bus communication protocol", Version 1.21,
<https://www.jetimodel.cz/uloz/c6d00c58-78ab-4c4d-9f15-34e84523479e.pdf/?1626095164>.
Der Decoder (`protocols/exbus`) ist aus diesem Dokument geschrieben.

- Leitung: 8N1, nicht invertiert. Der Master (der Empfänger) sendet mit 125000
  Baud (Low Speed) oder 250000 Baud (High Speed) und wechselt nicht. Wähle EX
  125 oder EX250. Der Teiler bei 150MHz ist 75 und 37,5; der Bitzeitfehler ist
  0%.
- Die Leitung ist Halbduplex: Senden und Empfangen des Empfängers sind über
  einen Widerstand verbunden (das Dokument empfiehlt 2,4 Kiloohm). Die Bench
  schließt einen Pin an diese Leitung an, hört und treibt sie nie. Ein Slave,
  der nicht da ist, lässt die Leitung ruhen.
- Paket: Header 0x3E oder 0x3D, dann 0x01 oder 0x03, die Länge, die Paket-ID,
  Datenblöcke und ein CRC-16 (niederwertiges Byte zuerst). Die Seite nutzt den
  Kanalblock (Daten-ID 0x31: je Kanal ein 16-Bit-Wert, niederwertiges Byte
  zuerst, 1/8us je Zählwert); die Pakete mit Header 0x3D (Telemetrie- und
  JETIBOX-Anfragen) werden am CRC geprüft und ignoriert. FRAMES zählt
  Kanalpakete. 0x1F82 sind 1008us. Die Spuren zeigen die ersten 16 Kanäle.
- Es gibt kein Failsafe-Flag. Das Dokument sagt, der Master sendet kein Paket
  mit Kanalwerten, solange er keine hat; ein Empfänger ohne Sender zeigt also
  200ms nach seinem letzten Kanalpaket KEIN SIGNAL.
- Nur lesen. Der Master sendet Kanalpakete, ohne auf einen Slave zu warten, wie
  das Dokument es beschreibt. Ob jeder Empfänger das ohne Slave an der Leitung
  tut, ist nicht geprüft (nicht gemessen); ein Empfänger, der auf einen Slave
  wartet, sendet der Bench nichts und zeigt KEIN SIGNAL.
- Das Dokument nennt keine Paketrate. Die Pakete sind so lang wie die Kanalzahl
  des Empfängers: 40 Bytes bei 16 Kanälen.

## Decoder-Regeln

Nutze für die Framegrenzen ein zuverlässigeres Merkmal als das Header-Byte,
wenn das Protokoll eines bietet. Decodiere bei jedem Decoder das
Failsafe-Flag vor den Kanälen. Jeder Decoder wird aus seiner Spezifikation geschrieben; die
Lizenzregel steht in
[STATUS.md](https://github.com/subtilitas/rcbench/blob/main/STATUS.md).
