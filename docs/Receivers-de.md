# Empfängerbusse

<sub>[English](Receivers.md) · **Deutsch**</sub>

Zum ersten Mal hier? [Empfänger anschließen und prüfen](FirstReceiver-de.md) zeigt es mit
Bildern, Schritt für Schritt.

![RECEIVER mit 5 Nummern: Signalart, Platz, PROG 5V EIN, LIVE, Kanäle](img/de/menu-receiver.png)

Kommt das Signal vom Sender an? RECEIVER zeigt alle Kanäle deines Empfängers. Du
bewegst einen Knüppel und siehst, welcher Kanal sich bewegt.

## Was du brauchst

- einen Empfänger, der mit deinem Sender gebunden ist. Er gibt alle Kanäle über ein
  einziges Kabel aus: S.BUS, SUMD, CRSF, EX Bus oder PPM. Eines davon steht am
  Empfänger oder in seiner Anleitung.
- ein Verbindungskabel mit Servosteckern an beiden Enden
- einen Empfänger, der 5V verträgt. Sieh vorher im Datenblatt nach.

Der Empfänger kommt an den **Programmierport (J1)**, von vorn gesehen der rechte. Dort
liegen immer 5V an, sobald du sie einschaltest.

![Der Stecker auf Platz 1: oben Impuls (Signal), in der Mitte +, unten Minus](img/de/first-servo-pins.png)

## Den Empfänger prüfen

1. **Anstecken:** Verbinde den Bus-Ausgang des Empfängers mit J1, Platz 1 ganz links.
   Das Signal kommt nach oben. Prüfe am Empfänger, wo Signal, + und Minus sind.
2. Schalte den Sender ein.
3. Tippe auf der Startseite auf RECEIVER.
4. Tippe oben auf das Feld für die Signalart und wähle AUTO. Die RCbench sucht dann
   selbst.
5. Tippe auf das Feld daneben und wähle J1-1 PROG-PORT.
6. Halte PROG 5V EIN 2 Sekunden. Der Empfänger bekommt Spannung.
7. Rechts steht nach ein paar Sekunden grün LIVE. Bewege die Knüppel: Die Linien bewegen
   sich mit.
8. Tippe auf PROG 5V AUS und ziehe den Empfänger ab.

**Steht dort etwas anderes?**

- **KEIN SIGNAL:** Es kommt nichts an. Prüfe Stecker, Platz und ob der Empfänger
  leuchtet ([Hilfe](Problems-de.md#receiver-zeigt-kein-signal)).
- **FAILSAFE:** Der Empfänger läuft, hört aber den Sender nicht.

**Tipp:** Schalte den Sender aus. Dann siehst du, was dein Empfänger bei einer
Störung ausgibt.

## Extras

- **Servos vom Sender aus bewegen:** Unter ZUORDNEN gibst du jedem Servo am Servo-Port
  (J2) einen Kanal, dann schaltest du DURCHLEITUNG EIN
  ([Schritt für Schritt](#empfänger-auf-pwm-ausgängen)).
- **ROHDATEN** zeigt, was genau auf dem Kabel ankommt.

## Genauer

## Unterstützung

| Bus | Leitung | Stand |
| --- | --- | --- |
| S.BUS | invertierter 8E2-UART (UART: Universal Asynchronous Receiver-Transmitter), 100000 Baud, ein Pin | an einem Programmierport der Boards 1 und 2 empfangen und im Panel dekodiert |
| SUMD (Graupner HoTT) | UART, 8N1, nicht invertiert, 115200 Baud, ein Pin | an einem Programmierport der Boards 1 und 2 empfangen; auf einem IOmcu ab Link 4.59 dekodiert, bei einem älteren im Panel ([Raten](#raten)) |
| CRSF (TBS Crossfire, ExpressLRS) | UART, 8N1, nicht invertiert, 416666 Baud, ein Pin, nur vom Empfänger zur Bench | an einem Programmierport der Boards 1 und 2 empfangen; auf einem IOmcu ab Link 4.59 dekodiert, bei einem älteren im Panel ([Raten](#raten)) |
| EX Bus (JETI) mit 125000 Baud (EX125) und 250000 Baud (EX250) | UART, 8N1, nicht invertiert, ein Pin, nur vom Empfänger zur Bench | an einem Programmierport der Boards 1 und 2 empfangen und im Panel dekodiert |
| PPM (Pulse-Position Modulation) Summensignal | alle Kanäle auf einer Leitung, 4 bis 16 Kanäle von 700us bis 2300us, ein Pin | an einem Programmierport der Boards 1 und 2 mit einem IOmcu ab Link 4.57 empfangen und im Panel dekodiert ([PPM](#ppm)) |
| iBUS, SRXL2 | UART, 8N1, je ein Pin | der IOmcu empfängt ihre Bytes ([Empfängerbus an einem Programmierport](LinkRx-de.md)); das Panel hat keinen Decoder dafür |

Jeder Bus ist eine Signalleitung plus Masse an einen Pin des IOmcu.
Externe Bauteile sind nicht nötig. Der IOmcu empfängt nur; SRXL2-Senden, das ein
Empfänger für seinen Handshake brauchen kann, ist nicht gebaut. Die Boards 3
und 4 bedienen die Empfänger-Pages nicht.

## Einen Empfänger anschließen

Der Empfänger hängt an einer Position von J1 auf dem rbmod-Carrier. Die
Positionen 1 bis 4 sind die Programmierports J1-1 bis J1-4 (bei V2 GPIO 15,
14, 13 und 0, bei V1 GPIO 14, 13, 0 und 15, [Carrier: V1 oder V2](Carrier-de.md#v1-oder-v2)).

| Empfänger | J1, Position n |
| --- | --- |
| Signal | der Signalpin |
| Masse | Masse |
| Versorgung | der Versorgungspin der Position, den das Feld PROG 5V speist |

Ein Board, dessen Programmierports keine eigene Versorgung haben (das
allgemeine Board 1), speist sie wie die Servoausgänge aus dem PD (Power Delivery) mini: das Feld
der Servoversorgung auf RECEIVER speist dann auch den Empfänger, und die
eingestellte Spannung muss für beide passen
([Die Servoversorgung](#die-servoversorgung)).

1. Öffne RECEIVER im Menü. Der IOmcu öffnet die Leitung auf dem Port, der im
   Port-Feld rechts der Reiter gewählt ist, und hält sie, solange die Seite oben ist.
2. Wähle den Port im Port-Feld. Es nennt ihn wie die Seite SERVO,
   `J1-2 PROG-PORT`. Solange keiner gewählt ist, gilt der erste der Liste: J1-1 auf
   dem rbmod-Carrier, Port 1 auf einem anderen Board. Ein Portwechsel schließt die Leitung und öffnet sie neu.
3. Schalte die Versorgung des Empfängers mit PROG 5V EIN ein, ein 2s-Halten im
   linken Feld unter den Spuren. PROG 5V AUS wirkt beim Drücken. Das Feld schaltet die
   Versorgung aller vier Ports gemeinsam; beim Verlassen von RECEIVER wird sie
   ausgeschaltet, wenn diese Seite sie eingeschaltet hat. Die Strombegrenzung der
   Versorgung für einen Empfänger ist nicht gemessen.
4. Das Zustandsfeld zeigt LIVE, sobald Frames ankommen.

Das Bus-Feld listet AUTO, S.BUS, SUMD, CRSF, EX125, EX250 und PPM, ein Tipp auf eine Zeile wählt den Bus. PPM wird nur einem IOmcu ab Link 4.57 angeboten: Bei einem älteren steht die Zeile abgesetzt in einer gedämpften Farbe, ein Tipp darauf wählt nichts, und der Hinweis lautet `PPM braucht einen IOmcu ab Protokoll 4.57. Den IOmcu updaten.` Solange der Bus S.BUS ist, endet die Liste mit der S.BUS-Skala ([Skala](#skala)). Ein
Buswechsel schließt die Leitung und öffnet sie neu mit Baudrate, Zeichenformat
und Eingangspegel des neuen Busses. Die Einstellung `rx_bus` hält 0 für AUTO
oder die Nummer eines Busses plus 1 (S.BUS 1, SUMD 3, CRSF 4, EX125 6, EX250 7, PPM 8), `rx_port` den Port, 0 bis
3, oder 4, solange keiner gewählt ist. Jede Wahl im Bus-Feld und im Port-Feld bittet um ein Speichern.

### AUTO

AUTO sucht den Bus des Empfängers. Die Steuerungsaufgabe öffnet auf dem
gewählten Port einen Bus nach dem anderen und verlässt einen Bus, wenn seine
Zeit um ist:

| Schritt | Regel |
| --- | --- |
| Reihenfolge | S.BUS, SUMD, CRSF, EX250, EX125, PPM, danach wieder S.BUS. Busse, die das Panel nicht dekodiert, werden nicht versucht, und PPM nur bei einem IOmcu ab Link 4.57. Der Durchlauf dauert mit PPM 3,6s, ohne 3,0s |
| Zeit | 600ms, gezählt ab dem Moment, in dem der IOmcu die Leitung auf dem geprüften Bus als offen meldet; solange die Leitung schließt oder öffnet, läuft keine Zeit |
| Gefunden | der Decoder des Busses nimmt 3 Frames nach Beginn der Zeit an (Frames davor, etwa bei der Rückkehr zum vorher gefundenen Bus, zählen nicht), und die Frames mit richtigem Anfang und falschem Ende oder falscher CRC (BAD TAIL, BAD CRC) machen höchstens ein Achtel der angenommenen Frames aus |
| Gehalten | ein gefundener Bus bleibt offen, solange er sendet |
| Verloren | der Decoder meldet Stille (100ms bei S.BUS, SUMD und PPM, 250ms bei CRSF, 200ms bei EX Bus), und 2000ms später beginnt die Suche wieder bei S.BUS |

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
Zustandszeile lautet `IOmcu antwortet nicht. Tippe für neuen Versuch.`, die
Leitung bleibt, wie sie ist, nichts wird erneut gesendet, und die Suche steht
still bis zu einem Tipp oder einer Wahl. Ein Portwechsel beginnt die Suche wieder bei S.BUS.

Ein Decoder nimmt nur Frames mit eigenem Anfang und eigenem Ende oder eigener
CRC an, deshalb gibt der Datenstrom eines Busses am Decoder eines anderen
keinen Frame. Der PPM-Decoder liest die Bytes der Leitung als Flanken: Der erste Slot eines UART-Datenstroms ist kürzer als 700us, er verwirft den Frame und zählt ihn in BAD SLOT. PPM wird nach 2 Frames gefunden, die die Kanalzahl verriegeln, und 3 weiteren, die zählen, also 5 Frames: 100ms bis 200ms bei Frames von 18ms bis 40ms, innerhalb der 600ms Zeit. S.BUS hat keine Prüfsumme: Seine Frames gelten allein durch das
Endbyte (unteres Halbbyte 0 oder 4), was die Regel 1 zu 8 oben bei einer mit
falscher Baudrate gelesenen Leitung hält. SUMD und iBUS teilen das
Leitungsformat (115200 Baud, 8N1); sie werden an Anfang und Prüfsumme
unterschieden, und das Panel dekodiert nur SUMD, ein Empfänger mit iBUS wird
also nicht gefunden. Die beiden EX-Bus-Raten tragen dieselben Pakete; die
Leitung unterscheidet sie an der Baudrate, EX250 kommt zuerst. Ein Empfänger,
der erst nach einem Handshake sendet oder seltener als alle 600ms, kann
verlassen werden, bevor er gefunden ist; ein von Hand gewählter Bus hat keine
Zeit.

Solange die Leitung offen ist, darf die RCbench SERVO und MOTOR einschalten und
ihre anderen Ausgänge treiben. Nur die PWM des gehaltenen Ports ist blockiert.
Ein STOP, eine Stopp-Flanke, ein verlorener Heartbeat und ein 200ms stiller Link
parken die Leitung; das Zustandsfeld zeigt dann KEIN SIGNAL mit
`Gestoppt: Tippe zum Weiterhören.`, und ein Tipp auf das Zustandsfeld öffnet die
Leitung neu.

## Zustände

RECEIVER zeigt bis zu sechzehn Kanäle mit Verlauf, die zwei Digitalkanäle von
S.BUS, die Anzahl der Frames pro Sekunde und die Zähler für Frames, Resyncs,
fehlerhafte Endbytes (BAD TAIL) oder fehlerhafte CRCs (BAD CRC) und LEITUNG.
Bei CRSF steht der Linkbericht des Empfängers an der Stelle der
Digitalkanäle. Bei PPM steht dort der Zähler FRAMES VERLOREN, und der Zähler
für fehlerhafte Frames heißt BAD SLOT.
Ein Bus mit weniger Kanälen im Frame lässt die Spuren dahinter leer. Das
Zustandsfeld zeigt einen der folgenden Zustände:

| Zustand | Bedeutung | Maßnahme |
| --- | --- | --- |
| LIVE | Frames kommen an, der Sender wird empfangen | die Werte sind gültig |
| FRAME LOST | dieser Frame kam nicht unversehrt an | in großer Entfernung vereinzelt; gehäuft am Prüfstand weist auf Verdrahtung oder Decoder |
| FAILSAFE | der Empfänger hat den Sender verloren und sendet seine Failsafe-Werte | als Stopp behandeln; die Werte sind formal gültig, aber keine gültigen Stellvorgaben des Senders |
| KEIN SIGNAL | kein Frame innerhalb der Stillezeit des Busses (100ms bei S.BUS, SUMD und PPM, 250ms bei CRSF, 200ms bei EX Bus), oder die Leitung hört nicht; die Zeile unter dem Wort nennt den Grund | Empfängerversorgung, Verdrahtung, Port; ein Tipp auf das Wort nach einem Stopp oder einer Ablehnung |

LEITUNG summiert seit dem Öffnen der Leitung die Bytes mit Paritäts- oder
Framing-Fehler, die auf der Leitung verlorenen Bytes und die Records, die der IOmcu
nicht halten konnte. Keiner davon schaltet einen Ausgang ab. Die
Stillezeiten betragen 100ms bei S.BUS, iBUS, SUMD, SRXL2 und PPM, 250ms bei CRSF und
200ms bei EX Bus.

### Raten

RATE sind die Frames, die zwischen zwei Lesevorgängen mit mindestens 1000ms
Abstand gezählt wurden, geteilt durch die Zeit dazwischen. Die Host-Suite hält
sie bei 100Hz bis 1000Hz auf 2Hz genau, mit einem Durchlauf des Bildschirms von
20ms, 100ms und 250ms.

Ein IOmcu ab Link 4.59 dekodiert SUMD und CRSF selbst
([Decodierte Frames](LinkRx-de.md#decodierte-frames-rx_frame-und-rx_fraw-ab-459)).
FRAMES und RATE zählen jeden Frame, bei jeder Rate, die die Leitung trägt. Das
Panel holt den neuesten Frame höchstens alle 15ms: Die Spuren und ROHDATEN zeigen
diesen, und die Frames dazwischen werden gezählt, nicht gezeigt und sind kein
Fehler.

Ein IOmcu vor Link 4.59 und das Debug-Image `SENSE_TRACE` geben dem Panel die
Bytes dieser beiden Busse, wie jeder IOmcu bei S.BUS, EX Bus und PPM. SUMD mit
bis zu 16 Kanälen bei 10ms und CRSF mit 150Hz werden ganz getragen. SUMD mit 32
Kanälen und CRSF ab 250Hz können Records verlieren: Es hängt vom Durchlauf der
Steuer-Task des Panels ab, für diese beiden höchstens 20ms und 16ms
([Raten](LinkRx-de.md#raten)). Gehen Records verloren, wachsen DROPPED und
LEITUNG, und RATE zeigt weniger als die Rate der Quelle. Die Zeile
unter LIVE lautet `Frames fehlen. IOmcu aktualisieren.` vom ersten verworfenen
Record bis 3000ms nach dem letzten.

Ein Empfänger im Failsafe sendet sechzehn plausible, gleichmäßig laufende
Kanalwerte. Schalte zum Prüfen des Failsafe-Verhaltens den Sender aus und beobachte
das Zustandsfeld. Bei den meisten Empfängern ist
das Failsafe-Verhalten einstellbar.

## ROHDATEN

Der Tab ROHDATEN von RECEIVER zeigt die Bytes des neuesten Frames, den das Panel
hält, acht je Zeile, und darunter diese Zeilen. Bei SUMD und CRSF, auf dem IOmcu
dekodiert, wechseln die Bytes höchstens alle 100ms.

- Die Bytezahl des Frames und die Framelücke des Busses: die Stille, bei der der
  Decoder einen Frame beendet. Die Lücke ist eine Konstante des Protokolls
  (2000us bei S.BUS, 1000us bei SUMD), keine Messung am Empfänger. Ein Bus, der
  einen Frame durch Länge und CRC (Cyclic Redundancy Check) beendet, zeigt keine Lücke.
- RESYNC und BAD TAIL (BAD CRC, wo die Frames mit einer CRC enden): die Zähler
  des Decoders. RESYNC zählt die Bytes, die auf der Suche nach einem Frame-Anfang
  verworfen wurden. Bei S.BUS zählt ein Frame, den eine Lücke zerschnitten hat, 1,
  egal wie lang er war; PPM zählt Flanken ([PPM](#ppm)).
- PARITY, FRAMING, LOST und DROPPED: die Teile von LEITUNG.
- BYTES und BURSTS: was die Leitung empfangen hat.

Alle Zähler zählen ab dem Öffnen der Leitung. Der IOmcu führt sie; jeder hält
bei 65535 an, außer BYTES. Ein Zähler zeigt `---`, solange die Leitung nicht
hört.

| Zähler | Zählt | Einheit |
| --- | --- | --- |
| PARITY | Bytes mit falschem Paritätsbit | je Byte |
| FRAMING | Bytes mit niedrigem Stoppbit | je Byte |
| LOST | Verluste auf der Leitung: der Empfangsring rundum beschrieben, bevor ein Lesen kam (Stillstand von 178ms oder mehr bei 115200 Baud, von 49ms oder mehr bei den 416666 Baud von CRSF), ein stehengebliebener FIFO (First-in-first-out-Puffer), ein DMA-Fehler (Direct Memory Access) | je Ereignis |
| DROPPED | Records, die die Warteschlange des IOmcu zum Panel nicht halten konnte; bleibt 0 bei SUMD und CRSF, auf dem IOmcu dekodiert | je Record |
| BYTES | empfangene Bytes | je Byte |
| BURSTS | begonnene Bursts: Bytes mit weniger als 4 Zeichenzeiten Abstand sind ein Burst | je Burst |

LEITUNG auf der Zustandskarte ist PARITY + FRAMING + LOST + DROPPED. Wächst
LEITUNG, während RESYNC und BAD TAIL bei 0 bleiben, zeigen diese Zeilen, ob die
Bytes des Empfängers falsch sind (PARITY, FRAMING) oder die Leitung oder das
Panel sie verloren haben (LOST, DROPPED).

![ROHDATEN mit den Leitungszählern](img/de/analyser-raw-lineerr.png)

Bei PPM listet die Ansicht Breiten, keine Leitungsbytes. Der Sync-Slot und die
Mark sind die ersten zwei Zeilen des Gitters, danach folgt ein Eintrag je Slot,
in der linken Spalte für die Kanäle 1 bis 8, in der rechten für die Kanäle 9
bis 16:

```
SYNC 5047us
MARK 300us, negativ
CH01 1500us    CH09 1500us
CH02 1513us    CH10 1500us
```

- SYNC ist die Breite des Sync-Slots. Der Sync-Slot schließt seine Mark ein.
- MARK ist die mittlere Breite des kurzen Pegels im Frame, und die Polarität
  nennt diesen Pegel: positiv, wenn die Mark hoch ist, negativ, wenn sie niedrig
  ist. Die Polarität ist ein Befund des Decoders, keine Einstellung.
- CHnn ist der Slot des Kanals in us, von einer steigenden Flanke zur nächsten
  gemessen. Die erste Spalte enthält die Slots 1 bis 8, die zweite die
  Slots 9 bis 16.
- Die Zeile unter dem Gitter nennt die Kanalzahl und die Länge des Frames, zum
  Beispiel `8 Kanäle, Frame 22500us`. Die Länge ist die Summe der Slots und des
  Sync-Slots. Die Zeile ersetzt die Bytezahl und die Framelücke, die PPM nicht
  hat.
- Die Decoderzeile zeigt RESYNC und BAD SLOT, wie das Zustandsfeld.

Die Rohbytes hinter der Ansicht sind 2 Bytes je Slot, niederwertiges Byte
zuerst, für jeden Kanal, danach der Sync-Slot, die Breite der Mark und ein
Polaritätsbyte (1, wenn die Mark der niedrige Pegel ist): 5 + 2 n Bytes, 37 bei
16 Kanälen und 21 bei 8. Sie werden nicht angezeigt. BYTES zählt die Bytes der
Leitung, 2 je Flanke. Ein Frame von weniger als 5 Bytes wird wie kein Frame
gezeichnet.

![ROHDATEN bei PPM, 8 Kanäle, positive Mark](img/de/analyser-raw-ppm.png)

![ROHDATEN bei PPM, 16 Kanäle, negative Mark](img/de/analyser-raw-ppm16.png)

Die Blöcke von ROHDATEN haben feste Plätze: das Bytegitter, bei PPM die Breiten,
in den linken 278px ab Körper-y 112, die Liste der Ausgänge, die der Empfänger steuert
([Empfänger auf PWM-Ausgängen](#empfänger-auf-pwm-ausgängen)), ab x 308 und die
vier Zeilen (Bytezahl, Decoderzähler, zwei Zeilen Leitungszähler) unter
beiden, ab y 300 im Abstand von 20px. Die Zeilen enden bei y 376, über dem
Feld PROG 5V bei y 380. Die Byte-Zeilen stehen bis zu 8 Zeilen (64 Bytes)
24px auseinander, darüber 18px, sodass ein Frame von bis zu 72 Bytes (SUMD 69,
CRSF 64, EX Bus 32, S.BUS 25) über y 300 endet. Die PPM-Ansicht belegt 2
Kopfzeilen und bis zu 8 Slots je Spalte, ab 7 Slots 18px und darunter 24px
auseinander, und endet bei jeder Kanalzahl von 4 bis 16 über y 300. Die Liste hat 8 Zeilen je
Spalte, zwei Spalten für 9 bis 16 Ausgänge. Ohne dekodierten Frame steht der
Text "Noch keine Daten dekodiert." an der Stelle des Gitters; die Zeilen der
Bytezahl und des Decoders entfallen.

![ROHDATEN mit einem 72-Byte-Frame und dem Feld PROG 5V](img/de/analyser-raw-long-rbmod.png)

![ROHDATEN ohne Frame, mit 4 zugeordneten Ausgängen und dem Feld PROG 5V](img/de/analyser-raw-nodata-rbmod.png)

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
8 x 16 unter ihrem Puls, damit sich die eingestellte Skala am Empfänger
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
RECEIVER `NUR FUTABA: AKTUALISIERE IOMCU`.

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
  startet es mit 0 (der Startwert von CRC-16/XMODEM). Ein Graupner GR-16, auf
  SUMD mit 10 Kanälen eingestellt, sendet Frames, die mit diesem Wert bestehen:
  BAD CRC bleibt 0 ([Empfänger am Prüfstand](#empfänger-am-prüfstand)). Bei
  einem falschen Wert wird kein Frame angenommen: BAD CRC zählt jeden Frame,
  und der Zustand bleibt KEIN SIGNAL. Ein Empfänger eines anderen Herstellers
  ist nicht gelesen.
- Eine Stille von 1000us innerhalb eines Frames verwirft ihn (ein gewählter
  Wert; das Dokument nennt 50us Byteabstand und 10ms Framezeit). Ein Frame mit
  falschem CRC wird in BAD CRC gezählt und nicht gezeigt; der Decoder sucht dann
  das nächste 0xA8 in den Bytes, die er hielt.
- Die Kanalzahl ist eine Einstellung des Empfängers. Ein Empfänger mit 2 Kanälen
  sendet Frames mit 2 Wörtern, und die Spuren hinter CH02 bleiben leer.
- Rate: 100 Frames je Sekunde. Bei einem IOmcu vor Link 4.59 werden Frames mit 32
  Kanälen nicht ganz getragen ([Raten](#raten)).

## PPM

PPM (Pulse-Position Modulation) Summensignal legt alle Kanäle auf eine Leitung.
Ein Frame ist eine Folge von Slots. Jeder Slot beginnt mit einer Mark, einem
kurzen Puls fester Breite, und endet dort, wo die Mark des nächsten Slots
beginnt; die Länge des Slots ist die Pulsbreite des Kanals. Ein längerer
Sync-Slot schließt den Frame. Die Bench misst einen Slot von einer steigenden
Flanke zur nächsten, deshalb spielt der Pegel der Mark keine Rolle: Ein
positives Signal (Mark hoch) und ein negatives (Mark niedrig) ergeben dieselben
Slots, und ROHDATEN nennt die gefundene Polarität.

Es gibt keine Spezifikation des Signals. Der Decoder (`protocols/ppmin`) ist aus
zwei öffentlichen Seiten geschrieben, dem Wikipedia-Artikel "Pulse-position
modulation" und dem EdgeTX-Handbuch, und aus der Vorgabe des Projekts; keine
andere Implementierung wurde gelesen. Die Seiten nennen einen Frame von etwa
22,5ms, der "variieren kann", eine Mark von 0,3ms und die Namen der
Einstellungen eines Senders (Framelänge, Pulslänge, Polarität), für den Rest
keine Zahlen. Jede Grenze unten ist gewählt:

| Regel | Wert | Folge |
| --- | --- | --- |
| Kanäle in einem Frame | 4 bis 16 | ein Frame außerhalb wird verworfen, BAD SLOT |
| Kanalslot | 700us bis 2300us | ein Slot außerhalb, oder von 2301us bis 2699us, verwirft den Frame, BAD SLOT |
| Sync-Slot | 2700us oder mehr | schließt den Frame |
| Kürzester Abstand zweier Flanken | 20us | ein kürzerer verwirft den Frame, RESYNC |
| Zwei Flanken desselben Pegels hintereinander | | eine verpasste Flanke: der Frame wird verworfen, RESYNC |
| Kanalzahl | in 2 Frames hintereinander gleich, bevor der erste gezeigt wird; eine neue Zahl braucht 3 Frames hintereinander | ein Frame mit anderer Zahl bei verriegelter Zahl wird verworfen, BAD SLOT |

Das Signal trägt keinen Prüfwert, deshalb ist die Verriegelung der Kanalzahl
die Prüfung: Eine verpasste Flanke verschmilzt zwei Slots, ein Störpuls teilt
einen, und beides ändert die Zahl. Zwei Verschmelzungen und zwei Teilungen in
einem Frame, die die Zahl unverändert lassen, werden nicht gefunden (nicht
gemessen). Der erste Frame wird ab dem dritten Frame eines Datenstroms gezeigt.
Kanal 1 eines gezeigten Frames ist einen Frame alt (18ms bis 40ms) plus bis zu
2ms.

Der IOmcu stempelt die Flanken mit einer Auflösung von 1us und sendet jede
Flanke als 2 Bytes ([Der PPM-Bus](LinkRx-de.md#der-ppm-bus-bus-7-ab-457)); ein
Slot ist die Differenz zweier Stempel. Die Genauigkeit auf der Leitung ist nicht
gemessen, ebenso wenig der Flankenjitter eines Senders.

- Leitung: ein Pin, nur Eingang, 3,3V-Logik, hochgezogen, solange der Bus offen
  ist. Ohne Anschluss liegt die Leitung hoch, keine Flanke kommt an, und der
  Bildschirm zeigt KEIN SIGNAL. Der Pin verträgt höchstens 5,0V; eine höhere
  Quelle braucht einen eigenen Teiler, der Träger hat keinen. Jeder Pin von J1
  hat einen Serienwiderstand von 120Ω. Der Pegel der Trainerbuchse eines
  Senders ist nicht bekannt: Miss ihn, bevor du sie anschließt.
- IOmcu: PPM braucht Link 4.57 oder neuer. Bei einem älteren IOmcu sendet das
  Panel für Bus 7 kein OPEN und kein REFORMAT, die Busliste bietet PPM nicht an,
  AUTO versucht es nicht, und eine gespeicherte Wahl PPM zeigt KEIN SIGNAL mit
  `IOmcu ohne PPM. Bitte updaten.`
- Failsafe: PPM hat kein Failsafe-Flag, und die Zustandszeile unter LIVE lautet
  `PPM kennt kein Failsafe-Flag.` Ein Empfänger im Failsafe tut eines von
  zwei Dingen, im Empfänger eingestellt: Er hört auf, Pulse zu senden, und der
  Bildschirm zeigt 100ms nach dem letzten Frame KEIN SIGNAL; oder er sendet
  weiter die letzte oder eine eingestellte Position, und der Bildschirm zeigt
  LIVE. Schalte zum Prüfen den Sender aus und sieh nach, was geschieht.
- Zähler: FRAMES zählt gezeigte Frames. RESYNC zählt die abgelehnten Flanken: ein
  Abstand unter 20us oder zwei Flanken desselben Pegels hintereinander. Jede
  verwirft den laufenden Frame. BAD SLOT
  zählt Frames, die wegen eines Slots außerhalb seines Bereichs oder einer
  Kanalzahl verworfen wurden, die die Verriegelung nicht hält. FRAMES VERLOREN
  zählt laufende Frames, die ein verlorener oder verworfener Record von Flanken
  zerschnitten hat; LEITUNG zählt die Records selbst (LOST, DROPPED).
- Blockrate: Das Panel nimmt bis zu 4 Blöcke je Durchlauf seiner Steuer-Task
  ([Raten](LinkRx-de.md#raten)). Eine Flanke sind 2 Bytes, ein Frame von n
  Kanälen hat 2 (n + 1) Flanken, 4 (n + 1) Bytes, und ein Record fasst
  höchstens 56 Bytes. Ein Frame bis 13 Kanäle ist ein Record und ein Block je
  Frame; ein Frame von 14 bis 16 Kanälen sind zwei Blöcke. 8 Kanäle sind 44
  Blöcke pro Sekunde bei Frames von 22,5ms und 56 bei 18ms. 16 Kanäle sind 111
  Blöcke pro Sekunde bei Frames von 18ms, 89 bei 22,5ms und 50 bei 40ms. Ein
  Signal von 16 Kanälen bei 18ms wird ganz getragen, solange der Durchlauf des
  Panels unter 36ms bleibt. Darüber füllt sich die Warteschlange, ganze Records
  werden verworfen, die Frames, zu denen sie gehören, werden nicht gezeigt, RATE
  liegt unter der Rate des Senders, und FRAMES VERLOREN zählt sie. Die Werte sind
  aus der Recordgröße berechnet, und die Host-Suite hält 16 Kanäle bei 18ms mit
  dem Durchlauf des Panels bei 18ms und bei 25ms; an Hardware sind sie nicht
  gemessen.
- RX>PWM decodiert PPM ab Link 4.58 ([Empfänger auf PWM-Ausgängen](#empfänger-auf-pwm-ausgängen)).

## Empfänger auf PWM-Ausgängen

Ab Link-Protokoll 4.55 kann der IOmcu die Leitung eines S.BUS- oder
SUMD-Empfängers decodieren und PWM-Ausgänge aus seinen Kanälen steuern (die
Page `RX_PASS`; ab 4.58 auch ein PPM-Summensignal, ab 4.60 auch ein CRSF-Empfänger,
[LinkRx](LinkRx-de.md#bus-empfänger-auf-den-pwm-ausgängen-rx_pass)). Das Panel
hält die Zuordnung und den Schalter; der Puls läuft nicht durch das Panel.

1. RECEIVER öffnen und den Bus und den Port wählen, an dem der Empfänger hängt.
   Ein anderer Bus als S.BUS, SUMD, CRSF oder PPM wird abgelehnt. PPM wird bei
   einem IOmcu vor Link 4.58 abgelehnt (`Dieser IOmcu leitet PPM nicht: Aktualisiere ihn (4.58).`) und CRSF bei einem vor 4.60 (`Dieser IOmcu leitet CRSF nicht: Aktualisiere ihn (4.60).`); das Panel fragt diesen IOmcu nichts. Bei AUTO nimmt die
   Durchleitung den Bus, den AUTO gefunden hat; vorher wird sie abgelehnt
   (`AUTO fand keinen Bus: Empfänger einschalten oder Bus wählen.`). Solange sie an ist, behält
   AUTO diesen Bus und sucht nicht: ein Empfänger an einem anderen Bus wird gefunden,
   sobald DURCHLEITUNG aus ist. Bei S.BUS auch die
   Skala wählen ([Skala](#skala)); die Durchleitung decodiert in ihr.
2. Auf RECEIVER den Reiter ZUORDNEN öffnen und einen Servo-PWM-Ausgang
   antippen. Seine Liste nennt den Ausgang und bietet K 1 bis K 16, UMKEHREN
   und ENTFERNEN. Der Ausgang folgt dem angetippten Empfängerkanal: die 1000us
   bis 2000us des Empfängers werden auf die Pulsgrenzen des Ausgangs
   skaliert. Ein Gas-Ausgang, ein DShot-Ausgang und ein PPM-Ausgang nehmen
   keinen Kanal und stehen nicht auf dem Reiter. Auf einem Board, dessen Bildschirm OUTPUTS
   das Raster zeigt, öffnet ein Tipp auf den Ausgang in der Übersicht (Protokoll
   OFF) dieselbe Liste. Die Zuordnung steht in den Einstellungen des Panels und
   bleibt nach einem Neustart. Wird unter OUTPUTS ein anderer Ausgang belegt oder
   freigegeben, behält dieser seinen Kanal; ein neu belegter Ausgang hat keinen.
3. Auf RECEIVER DURCHLEITUNG EIN antippen. Die Taste ist grau, solange kein
   Ausgang zugeordnet ist oder die Ausgänge nicht ausgelesen sind; die Fußzeile
   sagt es. Sie wird zu DURCHLEITUNG AUS in Rot; die Fußleiste zeigt den Zustand
   und, wenn es einen gibt, warum sie nicht läuft. Bei SERVO oder MOTOR EIN
   nehmen Zuordnung und Schalter keine Änderung an: erst ausschalten.
4. Solange die Durchleitung freigegeben ist und SERVO und MOTOR AUS sind, trägt
   der mittlere Platz der Fußleiste 2s HALTEN: SERVO EIN. Es schaltet die
   Oberflächen-Rolle über denselben Dienst ein wie SERVO EIN auf SERVO, so dass
   das Band, STOP und jeder Stopp-Weg wie bei jedem Einschalten wirken; die
   zugeordneten Ausgänge pulsen, sobald sie LIVE oder HALTEN sind. Der Platz
   zeigt dann SERVO AUS, das beim Drücken wirkt. Verlässt man RECEIVER, während
   ein von dort gesendetes Einschalten steht, geht ein Ausschalten, wie bei
   SERVO und SERVO MODUL; die Durchleitung bleibt freigegeben, ungesetzt pulst
   nichts.

### Die Servoversorgung

Der Schalter DURCHLEITUNG und SERVO EIN schalten keine Versorgung. Die Servos an den
zugeordneten Ausgängen laufen am PD mini, geschaltet im Feld der
Servoversorgung unter den Spuren, oder an einem eigenen BEC (battery eliminator circuit).

| Board | Die Programmierports, der Empfänger | Die Servoausgänge |
| --- | --- | --- |
| 2, der rbmod-Carrier | J1: PROG 5V, das linke Feld | J2: der PD mini, das rechte Feld `SERVOVERSORGUNG J2` |
| 1 | der PD mini | der PD mini, ein Feld `VERSORGUNG SERVO UND EMPFÄNGER` |
| 3 und 4 | keine Empfänger-Page: kein Feld, solange der Ausgang aus ist | |

- Der Knopf nennt die Spannung, die er einschaltet, `6.00V EIN`, und die Zeile
  daneben beide Sollwerte, `SOLL 6.00V  GRENZE 2.00A`. Es sind die von SUPPLY,
  und nur dort werden sie geändert.
- EIN ist ein Halten von 2s, bei SERVO EIN oder AUS. Ein STOP, eine verlorene
  Berührung, ein Programmierport, der die Versorgung übernimmt, ein PD mini,
  dessen Antwort ausbleibt, und ein geänderter Sollwert beenden das Halten.
- Bei eingeschaltetem Ausgang zeigt die Zeile Volt, Ampere und Watt, die der PD mini
  liest, und der Knopf `6.00V AUS`: er wirkt beim Drücken, für jeden Finger,
  wer immer den Ausgang eingeschaltet hat.
- SERVO AUS auf RECEIVER schaltet beim Drücken den Ausgang des PD mini und PROG
  5V aus, egal welche Seite sie eingeschaltet hat, wie auf LIVE. An PROG 5V, und
  auf Board 1, verliert auch der Empfänger seine Versorgung. Ein BEC speist
  seine Servos weiter. Schalte vor dem nächsten SERVO EIN die Versorgungen
  wieder ein, jede mit ihrem Halten von 2s.
- Beim Verlassen von RECEIVER geht ein Ausgang aus, den RECEIVER eingeschaltet
  hat, auch wenn das EIN noch unterwegs ist. Einer, den eine andere Seite
  eingeschaltet hat, bleibt an; einer, den keine Seite eingeschaltet hat, geht
  auch aus, außer bei eingeschalteter DURCHLEITUNG.
- Jeder Fehler, ein STOP, ein verlorener Heartbeat und ein stummer Link
  schalten ihn aus ([Safety](Safety-de.md#fehler)).
- Ohne PD mini gibt es keinen Knopf: die Zeile lautet `KEIN PD MINI
  EINGERICHTET` oder `PD MINI ANTWORTET NICHT`.
- Bei eingeschalteter DURCHLEITUNG, einem zugeordneten Ausgang und
  ausgeschalteter Versorgung zeigt das Feld `J2: EINSCHALTEN ODER BEC` in
  Bernstein (Board 1: `SERVOS: EINSCHALTEN ODER BEC`; ohne PD mini: `SERVOS NUR
  MIT EIGENEM BEC`). Abgelehnt wird deswegen nichts.

![Die Servoversorgung an, SERVO EIN, eingeschaltet auf RECEIVER](img/de/analyser-sup-on-armed-raw-rbmod.png)

### Zustände und Pulse

Das Band zeigt auf jedem Bildschirm den Chip RX>PWM, solange der Zustand LIVE
oder HOLD ist. Ein Tipp auf den Chip öffnet seinen Kasten.

ROHDATEN listet jeden zugeordneten Ausgang als `J2-2 <- CH1 1512us`, einen
umgekehrten mit REV. Die Breite ist der Puls, den der IOmcu am Ausgang treibt:
der Wert des Empfängers, begrenzt auf 1000us bis 2000us, umgekehrt, wo der
Eintrag es sagt, und über die Pulsgrenzen des Ausgangs skaliert. Ein Ausgang mit
einer Grenze der Geschwindigkeit fährt mit seiner eigenen Rate auf diese
Breite. Wo der IOmcu keinen Puls treibt oder das Panel ihn nicht kennt, steht
ein Wort an der Stelle der Breite:

| Der IOmcu meldet | Die Liste zeigt |
| --- | --- |
| aus, oder durch einen STOP oder Fehler ausgeschaltet | AUS |
| WARTEN, HALTEN, FAILSAFE oder SILENT | das Wort des Zustands |
| LIVE, SERVO AUS | AUS |
| LIVE, SERVO EIN, eingeschaltet auf RECEIVER | die Breite |
| LIVE, SERVO EIN, eingeschaltet auf einem anderen Bildschirm | `--` |
| LIVE, der Kanal des Ausgangs fehlt im Frame | `--` |
| LIVE, ein AUS unterwegs | `--` |
| kein Link, keine Page oder noch kein Zustand gelesen | `--` |

In LIVE liest ein Ausgang auch dann `--`, solange das Panel keinen guten Frame
der Leitung hat, solange die Zuordnung des IOmcu für ihn von der des Panels
abweicht und bis seine Pulsgrenzen gelesen sind. HALTEN zeigt keine Breite: der
IOmcu hält den Wert des letzten guten Frames. Der Zustand wird alle 100ms
gelesen, ein Wort folgt dem Ausgang also um bis zu 100ms. Fällt der Link aus,
wartet das Panel bis zu 1000ms auf die Antwort auf seine letzte Anfrage: eine
Breite verschwindet nach der Stillezeit des Busses (100ms bei S.BUS, SUMD und
PPM, 250ms bei CRSF), ein Wort wechselt zu `--`, wenn das Warten endet. REV fehlt, wo eine
Zeile keinen Platz dafür hat, bei mehr als 27 Zeichen:
`GPIO 13 <- CH16 FAILSAFE`.

| Zustand | Ausgang |
| --- | --- |
| WARTEN | kein Puls: weniger als 3 gute Frames seit EIN (PPM: auch die 2 Frames, die die Kanalzahl sperren) |
| LIVE | folgt dem Empfänger |
| HALTEN | hält den letzten Wert: ein Frame ging verloren oder wurde verworfen (PPM: ein Glitch, eine verpasste Flanke, ein Slot außerhalb seines Bereichs oder eine andere Kanalzahl als die des Locks) |
| FAILSAFE | sofort kein Puls; das Failsafe-Flag des Empfängers ist gesetzt (nie bei PPM und CRSF: sie haben kein Flag) |
| SILENT | kein Puls: kein guter Frame in 100ms, bei CRSF in 250ms; solange empfangene Bytes auf das Lesen warten, etwa bei Rauschen auf der Leitung, spätestens nach dem Doppelten plus einem Durchlauf des IOmcu |

PPM: vor 5 vollständigen Frames kommt kein Puls, 90ms bei Frames von 18ms und
200ms bei 40ms. Ein Frame, den der Decoder verwirft, gibt keinen Puls, und keiner
seiner Slots erreicht einen Ausgang. PPM hat kein Failsafe-Flag, daher wird ein
Empfänger, der in seinem Failsafe weiter Positionen sendet, verfolgt: die
Ausgänge nehmen, was er sendet, und vom Empfänger kommt kein Stopp. Stelle den
Empfänger so ein, dass er im Failsafe keine Pulse sendet; der Zustand ist dann
100ms nach dem letzten guten Frame SILENT, spätestens nach 200ms plus einem
Durchlauf des IOmcu, und der Puls endet, wie an jedem Bus,
dessen Leitung still wird. Um zu prüfen, was ein Empfänger tut, den Handsender
ausschalten und den Zustand lesen. Der Puls von Kanal 1 folgt seinem Slot um
einen Frame (18ms bis 40ms) plus bis zu 4ms, 22ms bis 44ms, berechnet und nicht
gemessen.

CRSF: der erste Puls kommt mit dem dritten Kanalframe, 60ms nach EIN bei 50Hz und
6ms bei 500Hz. Auch CRSF hat kein Failsafe-Flag, und der Linkbericht ist kein
Kanalframe: ein Empfänger, der keine Kanäle mehr sendet und seine Berichte
weiter, ist 250ms nach dem letzten Kanalframe SILENT, und der Puls endet. Einem
Empfänger, der im Failsafe Positionen sendet, folgen die Ausgänge. Stelle ihn so
ein, dass er keine sendet, schalte dann den Handsender aus und lies den Zustand:
er muss SILENT sein. Die Linkqualität schaltet nichts ab. Ein Empfänger mit 4Hz,
der langsamsten Rate der Spezifikation, gibt keinen Puls, denn seine Frames
liegen 250ms auseinander.

Nach FAILSAFE, SILENT oder WARTEN kommt der Ausgang nach 3 guten Frames in Folge
zurück, ohne neues SERVO EIN. STOP, ein Fehler, ein verlorener Link, ein
verlorener Heartbeat und eine Empfängerleitung, die ausfällt, schalten die
Durchleitung aus; die Taste zeigt DURCHLEITUNG EIN, und ein Tipp schaltet sie
wieder ein. Nach einem Neustart des Panels oder des IOmcu ist sie immer AUS. Das
Einschalten gilt je Rolle und für die ganze Bank: solange irgendein Ausgang
gespeist wird (Durchleitung freigegeben mit einem zugeordneten Ausgang), nimmt
SERVO kein Einschalten für irgendein Ziel an. Dasselbe gilt, solange das Panel
nicht weiß, dass die Durchleitung aus ist: vor dem ersten Statuslesen nach dem
Link-Aufbau, nach 3 unbeantworteten Statuslesungen in Folge, solange ein AUS
aussteht und solange EIN nicht zurückgelesen ist. Ein gesendetes ENABLE 1,
beantwortet oder nicht, und ein gesendeter Map-Frame, während der IOmcu
eingeschaltet sein kann, zählen die zugeordneten Ausgänge ab dann als gespeist;
nur ein Statuslesen danach, das ENABLE 0 oder die Ausgänge als nicht gespeist
liest, löscht sie: eine Bestätigung allein nie, ein Lesen von davor ebenso
wenig, und ein verlorener Link behält sie, bis nach seiner Rückkehr gelesen
wurde. Der Bildschirm sagt
`Der Zustand der Durchleitung wird bestätigt. Gleich noch einmal.`, und die
Steuerung prüft es dort noch einmal, wo das Einschalten angewendet wird. Ein
Lesen mit ENABLE 0 oder ein IOmcu ohne die Page beendet das Warten; die
Oberflächen-Rolle wird auf RECEIVER gesetzt. Das Einschalten von RECEIVER wird
abgelehnt, solange ein SERVO-Lauf die Rolle hält. AUS wird bei SERVO EIN immer
angenommen: die zugeordneten Ausgänge gehen in Ruhe an den Prüfstand zurück. Die
Boards 3 und 4 und ein IOmcu vor 4.55 bieten die Page nicht an.

Grenzen: EX Bus wird auf dem IOmcu nicht decodiert; die Liste auf RECEIVER und auf OUTPUTS reicht an die Bankkanäle 1 bis 8 der ersten
OUTPUTS-Page; das Pulstiming am Pin und die Latenzwerte sind nicht gemessen.

### Empfänger am Prüfstand

An einem Beta-Prüfstand am 2026-12-22 abgelesen: rbmod-Carrier, Image von Panel
und IOmcu aus main 0e3e9444b.

| Empfänger | Bus | Abgelesen |
| --- | --- | --- |
| Graupner GR-16, SUMO an Ausgang 8 | PPM | 8 Kanäle, 50Hz, Frame 20.002us, Marke 500us, Polarität negativ; FRAMES VERLOREN 0 bei 6.176 Frames |
| Graupner GR-16 | S.BUS | 100Hz; DROPPED, PARITY und LOST 0 |
| RadioLink R8XM | S.BUS | 124Hz; DROPPED, PARITY und LOST 0, FRAMING 1 |

Der GR-16 an PPM steuerte aus Kanal 3 ein Servo 1102HB an J2-3 (GPIO 4): das Servo
lief ruhig, die Breiten in ROHDATEN stimmten mit dem Knüppel überein, und die
Laufrichtung war richtig. Bei ausgeschaltetem Sender sendet der GR-16 an PPM
seine Failsafe-Werte weiter: das Servo folgt ihnen, und der Zustand bleibt LIVE,
denn PPM hat kein Failsafe-Flag.

Am selben Tag mit einem Image aus main ee4484c49 erneut abgelesen:

| Empfänger | Bus | Abgelesen |
| --- | --- | --- |
| Graupner GR-16, auf SUMD mit 10 Kanälen eingestellt | SUMD | 10 Kanäle empfangen, die Werte stimmen mit dem Sender überein; RATE 100Hz; BAD CRC 0 |
| Graupner GR-16 | S.BUS | DROPPED 0 |
| RadioLink R8XM | S.BUS | DROPPED 0 |

Die SUMD-Frames bestehen den CRC mit dem Startwert 0 ([SUMD](#sumd)). Mit RX>PWM
an SUMD, das ein Servo steuert, zeigte RECEIVER beim Ausschalten des Senders
FAILSAFE, und der Puls endete; mit dem Sender wieder an folgte das Servo wieder
ohne neues SERVO EIN, nach 3 guten Frames ([Zustände und
Pulse](#zustände-und-pulse)).

Der Schalter der Servoversorgung auf RECEIVER, mit PROG 5V und dem PD mini auf
5V: die beiden Ausgänge schalten unabhängig voneinander, und das Verlassen von
RECEIVER schaltet beide aus. Ein Servo an J2 mit eigenem Kabel lief am Ausgang
des PD mini. Das Pulstiming am Pin, die Latenz und ein SUMD-Frame mit 32
Kanälen sind nicht gemessen.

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
- Ein Empfänger mit einer anderen Rate wird nicht dekodiert, und die Seite zeigt KEIN
  SIGNAL: die Leitung liest Raten im Umkreis von 3% um 416666, und am Panel lässt sich
  keine andere einstellen. Stelle die serielle Rate des Empfängers auf 420000.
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
- RX>PWM decodiert CRSF ab Link 4.60 ([Empfänger auf PWM-Ausgängen](#empfänger-auf-pwm-ausgängen)).
- Rate: 150Hz, 250Hz, 500Hz und 1000Hz zählt ein IOmcu ab Link 4.59 ganz. Ein
  älterer trägt 150Hz ganz, solange der Durchlauf des Panels unter 26ms bleibt,
  und kann ab 250Hz Records verwerfen ([Raten](#raten)). Die Host-Suite hält die vier
  Raten; ein Empfänger mit einer davon ist nicht angeschlossen worden (nicht
  gemessen).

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
