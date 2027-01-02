# Der Logic Analyser des Prüfstands

<sub>[English](LogicAnalyser.md) · **Deutsch**</sub>

Der Logic Analyser (LA) des Prüfstands zeichnet bis zu 4 Signalleitungen
auf dem IOmcu auf, dem RP2350-Board. Er hängt passiv an einer Leitung,
zum Beispiel zwischen dem Servo-Programmer eines Herstellers und dem Servo,
und treibt keinen seiner Pins.

Der Kern des LA ist das Modul `protocols/la/`
([README](https://github.com/subtilitas/rcbench/blob/main/protocols/la/README.md)).
Er prüft eine Capture-Anfrage, legt die Capture-Formate fest und wertet
den Trigger aus. Seine PIO-Programme (programmable input/output) für die
Modi edge und raw und ihr Treiber liegen in `protocols/la/rp2350/`. Der
Kern, die Programme, die Capture-Session und die Konsolenbefehle laufen in
der Host-Suite (`test_la_cfg`, `test_la_trig`, `test_la_pio`,
`test_la_console`).

Der Capture läuft in einem eigenen IOmcu-Image, dem LA-Image
`rcbench-iomcu-la`, auf den Boards 1 und 2
([Das LA-Image](#das-la-image)). Die normalen IOmcu-Images enthalten
keinen LA-Code. Der Konsolen-Build des LA-Images (`IOMCU_CONSOLE`)
startet einen Capture mit `la arm` ([Konsolenbefehle](#konsolenbefehle)).
Das Panel installiert das LA-Image, startet einen Capture und speichert
ihn auf der Karte unter SETUP > IOMCU ([Das Panel](#das-panel)).

## Das LA-Image

Das LA-Image enthält den Link, das Firmware-Update des IOmcu und den LA.
Es hat keinen Ausgang, keinen Programmier-Port, keine Versorgung, keinen
Sensorbus und keinen Phase Tap. Jeder Pin bleibt im Reset-Zustand, bis
ein Capture ihn als Eingang nimmt. Sein RAM geht an den Capture-Puffer:
408KiB.

| Board | Image | `.bin` | Puffer | RAM frei (ohne Heap) |
|---|---|---|---|---|
| 1, RP2350-CAN-Modul | `rcbench-iomcu-la` | 66.188B | 408KiB (417.792B) | 7.772B |
| 2, rbmod-Carrier | `rcbench-iomcu-rbmod-la` | 66.188B | 408KiB (417.792B) | 7.772B |
| 1, Konsolen-Build | `rcbench-iomcu-la` (`IOMCU_CONSOLE=ON`) | 86.476B | 384KiB (393.216B) | 8.072B |
| 3, Servo Modul | keines | | | |

Die Größen gelten für ARM GNU Toolchain 14.2 mit pico-sdk 2.3.0. Der
Build der Boards 1 und 2 (`firmware/iomcu/cmake/la_image.cmake`) erzeugt
das LA-Image neben dem normalen, mit demselben Board, Link,
Flash-Layout und derselben Version. Board 3 hat kein LA-Image: Der
Pass-through-Capture seines normalen Images hält die Pins, die ein LA dort
beobachten würde.

Auf dem Link beantwortet das LA-Image IDENTITY, STATUS, CONTROL, die
beiden Update-Pages, LA_CTL und LA_DATA ([Die Link-Pages](#die-link-pages)),
im Konsolen-Build auch CONSOLE:

- IDENTITY: Die Capabilities-Bitmap ist `LINK_CAP_LA_IMAGE` (Bit 10)
  allein. Das Board-Register nennt das Board wie im normalen Image, so
  weiß das Panel, welches normale Image zurückkommt.
- STATUS: Zustand IDLE, oder FAILSAFE, nachdem der Link still wurde; die
  Fehler LINK_SILENT und WATCHDOG.
- CONTROL: CLEAR verlässt den Failsafe. Jedes ARM ungleich 0 wird mit
  NOT_ARMED abgewiesen und beendet einen laufenden Capture mit
  `end=armed`.
- Jede andere Page wird mit BAD_PAGE abgewiesen.

Das Panel installiert das LA-Image über die Update-Pages des IOmcu wie
jedes IOmcu-Image
([Firmware-Update über den Link](Link-de.md#firmware-update-über-den-link)),
und kehrt auf demselben Weg zum normalen Image zurück. Es bettet beide
LA-Images, je 66.188B, so ein wie die normalen, und das Release baut sie
in das Panel-Image ein. SETUP > IOMCU enthält die 2s-Holds, die wechseln,
und solange das LA-Image läuft, bietet das Panel keinen Ausgangs-Screen
an ([Das Panel](#das-panel)).

## Die Anfrage und ihre Prüfung

Eine Anfrage nennt 1 bis 4 GPIO-Pins, einen Modus, einen Trigger, den
Anteil des Captures vor dem Trigger, einen Pull und einen Timeout.

| Feld | Werte | Vorgabe |
|---|---|---|
| Modus | edge: ein Stempel bei jeder Änderung; raw: jedes Sample mit fester Rate | edge |
| Rate (raw) | 150MHz / n, n von 6 bis 65.535: 25MHz bis 2.289Hz | keine |
| Trigger | keiner, die erste Flanke eines gewählten Pins, ein Pegel an einem Pin, ein UART-Bytemuster | erste Flanke |
| Anteil vor dem Trigger | 0 bis 90% | 10% |
| Pull | none, up, down | none |
| Timeout | 1 bis 600.000ms | 10.000ms |

Ein Pin mit einer anderen Funktion oder eingeschaltetem Ausgang ist
erlaubt. Der LA beobachtet ihn und fasst ihn nicht an. Die Prüfung nennt
diese Pins als beobachtet. Im LA-Image hält sonst nichts einen Pin, bis
auf TX und RX des Links in einem Build mit UART-Transport, die die
Prüfung als belegt abweist.

Die Prüfung lehnt ab:

- einen Pin, den das Board nicht herausführt, einen ADC-Pin
  (analog-to-digital converter) und auf dem rbmod-Carrier einen Pin ohne
  Stecker;
- SPI (Serial Peripheral Interface) und INT des CAN-Controllers (Controller
  Area Network) an GPIO 8 bis 12, den Sensorbus und einen Bus, den die
  Firmware beim ARM als belegt nennt: ihre Flanken würden den
  Puffer fluten;
- einen Pin, dessen Eingang aus ist, etwa ein einfacher DShot- oder
  PPM-Pad, der 0 liest;
- einen Span breiter als 8 Pins und einen Span, der einen Pin der
  vorigen Zeile enthält.

Der Span ist die Folge von Pins vom niedrigsten gewählten Pin bis zum
höchsten. Der Capture liest jeden Pin darin. Nicht gewählte Pins im Span,
etwa der Heartbeat an GPIO 3, werden mit aufgezeichnet.

## Pins je Board

| Board | Wählbar | Abgelehnt |
|---|---|---|
| 1, RP2350-CAN-Modul | GPIO 0 bis 7, 13 bis 22 | 8 bis 12 CAN-SPI; 23 bis 25 nicht auf der Stiftleiste; 26 bis 29 ADC |
| 2, rbmod-Carrier | J1 GPIO 0, 13, 14, 15 (V1: 15, 0, 13, 14); J2 GPIO 5, 4, 2, 1; J3 GPIO 3; J4 GPIO 18, 19; J6 GPIO 7, 6; J9 GPIO 22 | 20, 21 ohne Stecker; 8 bis 12 CAN-SPI; 16, 17 Sensorbus; 26 bis 29 ADC |
| 3, Servo Modul | kein LA-Image | |

Der Sensorbus des rbmod-Carriers (J5, GPIO 16 und 17) bleibt im LA-Image
abgelehnt, das den Bus nicht betreibt. Die Pin-Tabelle hat auch eine
Zeile für das Servo Modul, das den Ring des Pass-through-Captures
liest (GPIO 16 bis 33, nur Modus edge); kein Image nutzt sie.

## Kapazität

Die Board-Tabellen der Boards 1 und 2 geben 408KiB (417.792B,
`LA_BUF_MODULE` in `la_cfg.h`), den Puffer des LA-Images. Der
Konsolen-Build gibt 384KiB; die Session plant mit dem Puffer, den sie
bekommt.

| Image | Puffer | edge | edge mit UART-Trigger | raw, 1 bis 4 Pins | raw, 5 bis 8 Pins |
|---|---|---|---|---|---|
| LA-Image | 408KiB (417.792B) | 83.558 Ereignisse | 8.192 Ereignisse | 835.584 Samples | 417.792 Samples |
| LA-Image, Konsolen-Build | 384KiB (393.216B) | 78.643 Ereignisse | 8.192 Ereignisse | 786.432 Samples | 393.216 Samples |

- edge: 5B je Ereignis, ein 32-Bit-Stempel und ein 8-Bit-Zustand.
- Ein UART-Trigger lässt den Capture in einem Ring mit einer Zweierpotenz
  laufen, höchstens 8.192 Ereignisse.
- raw: 4 Bit je Sample bei einem Span von 1 bis 4 Pins, 1B bei 5 bis 8
  Pins. Bei 25MHz hält der Puffer des LA-Images 33,4ms von 1 bis 4 Pins
  und 16,7ms von 5 bis 8 Pins.
- Die Stempel zählen 1us.
- Der Staging-Ring des Modus edge belegt 8KiB neben dem Puffer
  ([Der Capture auf dem IOmcu](#der-capture-auf-dem-iomcu)).

## Formate

- Edge-Layout: n Stempel (je 32 Bit) ab Offset 0, dann n Zustände (je 8
  Bit) ab Offset 4n. Bit k eines Zustands ist Pin span_base + k.
- Ereignis 0 hält den Zustand des Spans zu Beginn. Jedes weitere Ereignis
  hält den Zustand nach einer Änderung.
- Raw-Layout, Span von 1 bis 4 Pins: Sample k liegt in Byte k / 2, im
  unteren Nibble für gerades k und im oberen für ungerades k. Span von 5
  bis 8 Pins: 1 Byte je Sample.

Der Header `protocols/la/include/la_fmt.h` legt diese Layouts für jeden
Leser fest.

## Trigger

| Trigger | Löst aus bei |
|---|---|
| keiner | Ereignis 0 |
| erste Flanke | dem ersten Ereignis, in dem ein gewählter Pin von Ereignis 0 abweicht |
| Pegel | dem ersten Ereignis mit dem Pin auf dem Pegel, Ereignis 0 eingeschlossen |
| UART-Muster | dem letzten Byte von 1 bis 8 Bytes, 8N1, mit 300 Baud bis zu einem Bit von 4 Stempel-Ticks (250.000 Baud bei 1us) |

Der UART-Trigger nennt die fallende Flanke des Startbits des ersten
Musterbytes als sein Ereignis. Ein Byte mit niedrigem Stoppbit ist ein
Framing-Fehler: das Byte fällt weg, und kein Muster läuft hindurch. Der
Decoder tastet jedes Bit in seiner Mitte ab. Ein Sender, der 3% abweicht,
wird dekodiert; bei 6% fällt die Abtastung des Stoppbits oder des
Datenbits 7 in das Nachbarbit.

Der Anteil vor dem Trigger gilt, wenn der Capture als Ring läuft, bis die
CPU den Trigger sieht: beim UART-Trigger. Sonst beginnt die Aufzeichnung mit dem Trigger.

## PIO-Programme

Die Boards 1 und 2 führen einen Capture auf einer PIO-State-Machine aus.
Der Span ist die IN-Pingruppe der State Machine: IN_BASE ist der
niedrigste Pin, und IN_COUNT des RP2350 ist die Breite des Spans, sodass
Pins über dem Span als 0 gelesen werden. Kein Programm treibt einen Pin
oder setzt eine Pinrichtung.

| Programm | Modus | Worte | DMA-Kanäle (direct memory access) |
|---|---|---|---|
| `la_edge` (`la_edge.pio`) | edge | 9 | 2: der Zustand, dann der daran verkettete Stempel |
| `la_raw4` (`la_raw.pio`) | raw, Span von 1 bis 4 Pins | 8 | 1 |
| `la_raw8` (`la_raw.pio`) | raw, Span von 5 bis 8 Pins | 8 | 1 |

Der Einsprungpunkt nennt den Trigger:

| Einsprung | Modus edge | Modus raw |
|---|---|---|
| `start` | kein Trigger und erste Flanke: Ereignis 0 sofort, dann jede Änderung | kein Trigger: Sample 0 sofort |
| `high`, `low` | Pegel: `wait jmppin` hält jedes Push zurück, bis der JMP-Pin, der Pin des Triggers, auf dem Pegel ist | Pegel: Sample 0 einen geteilten Takt nach dem Ende des Wartens (`high` 2 Takte, ein Sprung dazwischen) |
| `edge` | keiner | erste Flanke: der Span wird alle 3 geteilten Takte gelesen, bis er vom Start abweicht |

Modus edge:

- Die Schleife liest den Span alle 2 Takte (13,3ns bei 150MHz). Ein Puls
  von 2 Takten oder mehr wird gesehen. Ein Puls von 1 Takt (6,7ns) wird
  bei jeder zweiten Phase gesehen.
- Eine Änderung wird 2 bis 3 Takte nach der Bewegung des Pins gepusht,
  die 2 Takte des Eingangssynchronisierers eingeschlossen. Das Push dauert
  3 weitere Takte; ein Pin, der sich in diesen 5 Takten erneut bewegt,
  wird beim nächsten Lesen gesehen, im Zustand, den er dann hat.
- Der Trigger erste Flanke braucht kein Warten im Programm: Die CPU findet
  die erste Änderung eines gewählten Pins im Strom. Eine Änderung eines
  nicht gewählten Pins im Span wird davor aufgezeichnet.
- Der RX-FIFO (first in, first out) hält 4 Zustände, verbunden 8. Ist er
  voll, fällt ein Zustand weg, und FDEBUG.RXSTALL wird gesetzt.

Modus raw:

- `in pins` läuft einmal alle n Takte, n der ganzzahlige Taktteiler von 6
  bis 65.535 (25MHz bis 2.289Hz). Das Eingangsschieberegister schiebt
  nach rechts und pusht bei 32 Bit, sodass ein Wort im Speicher die
  Samples in der Reihenfolge des Raw-Layouts oben hält.
- Der Trigger erste Flanke liest den ganzen Span mit der geteilten Rate:
  Ein Pegel, der kürzer als 3 Sample-Perioden anliegt, kann verpasst
  werden, und eine Änderung eines nicht gewählten Pins im Span startet die
  Aufzeichnung.

## Stempel

Die Edge-Stempel zählen die 1us von TIMER0. Der verkettete DMA-Kanal
liest den Timer nach dem Zustand, also liegt ein Stempel um den Push-Weg
und die DMA hinter seiner Flanke:

| Weg | Takte bei 150MHz |
|---|---|
| Synchronisierer und Lesen | 2 bis 3 |
| Push | 4 |
| DMA-Kette, je Ereignis | nicht gemessen (Messung S3 am Prüfplatz) |
| im RX-FIFO davor wartende Ereignisse | bis zu 3 x die DMA-Kette |

Im Host-Modell hält eine DMA-Kette von bis zu 32 Takten je Ereignis jeden
Stempel innerhalb von 1 Tick (1us) seiner Flanke, Bursts, die den FIFO
füllen, eingeschlossen. TIMER1 mit clk_ref (12MHz) gäbe Ticks von
83,3ns; eine DMA-Kette von 16 Takten legt den Stempel einer einzelnen
Flanke schon 2 Ticks zu spät, also hält der feinere Tick erst, wenn S3
die Kette misst. Bei 1us laufen die Stempel nach 4.295s über, oberhalb
des längsten Timeouts von 600s.

## PIO- und DMA-Budget

Im LA-Image nutzt nur der LA die 3 PIO-Blöcke und die 16 DMA-Kanäle:
eine State Machine, ihr Programm mit 8 oder 9 Worten und 1 oder 2
Kanäle. `tools/pio_budget.py` prüft jeden Modus darauf: In seinem Modell
landet das Programm in PIO2 (9 oder 8 von 32 Worten, 1 State Machine)
mit 1 oder 2 der 16 DMA-Kanäle.

## Die Link-Pages

Ab Link-Protokoll 4.43 liefert das LA-Image zwei Pages für den LA
([Die Pages des Logic Analysers](Link-de.md#die-pages-des-logic-analysers)).
Die normalen Images haben sie nicht und lehnen beide mit BAD_PAGE ab.

| Page | Tut |
|---|---|
| LA_CTL (0x46) | Zustand, Format, Span, Rate, Anzahl, Trigger, Länge, CRC-32 und Nummer des Captures; ARM, STOP und CLEAR als nummerierter Befehl, ARM mit der daneben bereitgelegten Anfrage |
| LA_DATA (0x47) | der gehaltene Capture, 62B je Block: ein Capture von 408KiB sind 6.739 Blöcke |

- ARM wird abgelehnt, solange ARM von CONTROL ungleich null ist, und
  während einer Update-Session oder eines Trial-Images.
- Ein ARM ungleich null auf CONTROL beendet einen Capture sofort. Die
  Daten bis dahin bleiben, und der Endgrund liest ARMED.
- STOP beendet einen Capture und behält seine Daten. CLEAR verwirft sie.
  Die Daten bleiben im RAM des IOmcu bis zum nächsten ARM, einem CLEAR oder
  einem Neustart.
- Das Panel holt einen Capture Block für Block und prüft ihn gegen seine
  CRC-32 (`shared/outputs/la_xfer.c`). Eine verlorene Transaktion wird
  erneut angefragt; ein verlorener Link macht beim letzten guten Block
  weiter.

Die Pages sprechen mit dem Capture über `la_src_t`
(`shared/outputs/include/la_page.h`): sein Zustand, ein Lesen seiner
Bytes ab einem Offset, und arm, stop und clear. Im LA-Image verbindet
`firmware/iomcu/src/iomcu_la.c` sie mit der Session, die `la_hw.c`
ausführt. Die Rate des Uploads ist nicht gemessen; die Schätzung ist 15,5
bis 45kB/s, 9,3 bis 27s für 408KiB.

## Der Capture auf dem IOmcu

`firmware/iomcu/src/la_hw.c` führt die Session von
`protocols/la/la_run.c` einmal je Durchlauf der Hauptschleife des
LA-Images aus (`firmware/iomcu/src/la_main.c`).

`la arm` wird abgewiesen:

- solange ein Capture läuft;
- während einer Update-Session oder eines Trial-Images;
- bei jeder Ablehnung der Prüfung oben;
- wenn kein PIO-Block eine freie State Machine und Platz für das Programm
  hat oder kein DMA-Kanal (direct memory access) frei ist. Im LA-Image
  belegt sie sonst nichts.

Pins:

- Einen gehaltenen Pin beobachtet der LA. Er nimmt und beschreibt ihn
  nicht, und die Option `pull` gilt für ihn nicht. Ein Pin ist gehalten,
  wenn seine Funktion weder SIO noch keine ist oder seine Richtung Ausgang
  ist.
- Jeden anderen gewählten Pin nimmt der LA: Sein Pad wird ein einfacher
  SIO-Eingang mit dem gewünschten Pull.
- Jeder Durchlauf prüft jeden genommenen Pin. Ein Pin mit einer anderen
  Funktion, eingeschaltetem Output Enable oder überschriebenem Output
  Enable beendet den Capture mit `end=pin`. Dieser Pin wird nicht
  zurückgesetzt: Er hat einen anderen Besitzer.
- Am Ende kehrt jeder andere genommene Pin zu seinem IO_BANK0-Steuerwort,
  seinem PADS_BANK0-Wort und seinem Ausgangs-Latch zurück, wie bei
  `la arm` gesichert. Ein isoliertes Pad wird wieder isoliert.

Das Ende:

| Ende | Ursache |
|---|---|
| `full` | der Puffer ist voll; bei einem Trigger, den die CPU auswertet, ist der Anteil nach dem Trigger aufgezeichnet |
| `stop` | `la stop` |
| `armed` | ein ARM ungleich 0, auf CONTROL geschrieben: Der Capture endet im selben Durchlauf, und seine Daten bleiben |
| `timeout` | der Timeout aus `la arm` |
| `pin` | ein genommener Pin, der treibt |

Der Failsafe des Links lässt den Capture weiterlaufen: Der LA treibt
nichts. Der Capture zählt ihn (`offs`).

Der Modus edge schreibt in einen Staging-Ring von
1.024 Ereignissen, 8KiB, und jeder Durchlauf kopiert ihn in den Puffer.
Der Ring deckt einen Durchlauf von 250us bei 4,1 Millionen Flanken je
Sekunde und ein Flash-Fenster von 42ms bei 24.381 Flanken je Sekunde ab.
Eine Kopie, die einen ganzen Ring zurückfällt, zählt einen `overflow` und
macht beim neuesten Ereignis weiter; die Ereignisse dazwischen fehlen. Ein
Durchlauf, der einen verlorenen Zustand findet, vom Programm bei vollem
FIFO verworfen oder hinter einem Busfehler eines DMA-Kanals, zählt einen
`dropped`.

Jeder Verlust, ein Überholen oder ein Verwerfen, endet für einen
UART-Trigger gleich: Er verwirft das Byte, das er gerade dekodiert, und
die schon gesehenen Musterbytes und dekodiert ab dem Pegel des neuesten
Zustands weiter. Ein Trigger, der auf den Ereignissen einer überholten
Kopie feuerte, wird zurückgenommen. Nach einem Verwerfen kann die Lücke
irgendwo in den Ereignissen dieses und des nächsten Durchlaufs liegen,
also zählt der Trigger diese Ereignisse nur und dekodiert sie nicht. Die
anderen Trigger brauchen das nicht: Ein verlorener Zustand verbirgt eine
Änderung und kann keine erste Flanke und keinen Pegel vortäuschen.

Ein UART-Trigger feuert am Stoppbit des letzten Bytes. Die Ereignisse vom
Startbit des ersten Bytes bis zu diesem Stoppbit zählen zum Anteil nach
dem Trigger; ist dieser Anteil kleiner als diese Ereignisse, bleiben
weniger Ereignisse vor dem Trigger.

Die Daten bleiben im RAM des IOmcu bis zum nächsten `la arm`, `la clear`
oder einem Neustart. `la_run_read()` gibt sie als einen Bytestrom, das
älteste Ereignis zuerst:

- Modus edge: die Stempel, je 32 Bit Little-Endian, dann die Zustände, je
  8 Bit;
- Modus raw: die Samples, gepackt wie im Raw-Layout oben.

Nach dem Ende berechnet der IOmcu die CRC-32 (IEEE 802.3) des Stroms, 512B
je Durchlauf, und meldet dann das Ende.

## Konsolenbefehle

Die Befehle gibt es nur im Konsolen-Build des LA-Images
(`IOMCU_CONSOLE`), über USB oder über die CONSOLE-Page des Panels
([Die Prüfstandskonsole](BenchConsole-de.md#der-logic-analyser)).

| Befehl | Tut |
|---|---|
| `la` | der Zustand: idle, running oder done, mit seinen Zählern |
| `la pins` | jeder Pin der Tabelle des Boards: `free`, `held <owner>`, `blind <owner>` (Eingang aus), `busy <owner>` (ein Bus in Gebrauch), `reserved <why>`, `adc` |
| `la arm <gpio>[,<gpio>...] [edge\|raw] [rate=<Hz>] [trig=none\|edge\|level:<gpio>:0\|1\|uart:<gpio>:<baud>:<hex>] [pre=<0..90>%] [pull=none\|up\|down] [timeout=<ms>]` | prüft, nimmt die Pins, startet |
| `la stop` | beendet den Capture und behält seine Daten |
| `la clear` | verwirft die Daten |
| `la dump [<first> <count>]` | der Bytestrom hexadezimal, 32B je Zeile mit seinem Offset; `<first>` und `<count>` in Byte |

`la arm` nimmt Dezimalzahlen oder Hexadezimalzahlen nach `0x`. Seine
Vorgaben sind der Modus edge, der Trigger erste Flanke, 10% vor dem
Trigger, kein Pull und 10.000ms. `la pins` und `la dump` schreiben ihre
Zeilen, solange die Konsolenausgabe 100B frei hat, höchstens 8 je
Durchlauf.

```
la armed mode=edge pins=13,14 span=13-14 buf=393216B max_events=78643 res=1us trig=edge pre=0% pull=none timeout=10000ms
la trig t=4020 event=2
la done end=full events=78643 dur_us=2840112 dropped=0 overflow=0 offs=0 crc=0x1C2D3E4F
la running mode=raw pins=13,14 samples=64 dur_us=830 trig=0
la pin 9 reserved CAN SPI
la dump 000000 0403020105030201060302010703020108030201090302010A0302010B030201
la dump end bytes=393215
err la: an update or a trial image holds the bank
err la: span 7-13 holds gpio 8 on the CAN SPI
err la: no PIO block free
```

- `pre=` in `la armed` ist der Anteil vor dem Trigger, den der Capture
  behält: 0%, außer die CPU wertet den Trigger in einem Ring aus (ein
  UART-Trigger).
- `watch=` nennt die gewählten Pins, die gehalten sind.
- `la trig` gibt den Stempel des Triggers minus den Stempel bei `la arm` in
  Mikrosekunden und sein Ereignis in der Aufzeichnung. Im Modus raw ist es
  der Durchlauf, der das erste Sample sah.
- `la done` folgt dem Ende, sobald die CRC berechnet ist. `lost=` nennt
  einen Pin, der trieb.

## Die Capture-Datei

`shared/la_sr` schreibt einen Capture als sigrok-Session-Datei (`.sr`,
srzip Version 2). PulseView öffnet sie, und sigrok-cli liest sie mit `-i`.
Das Panel schreibt sie über `shared/la_sr/la_sr_cap.c`, das das Layout
edge oder raw eines Captures in die Samples der Datei umsetzt
([Das Panel](#das-panel)).

| Eintrag | Inhalt |
|---|---|
| `version` | `2` |
| `metadata` | Sample-Rate, die Probes und ihre Namen, `unitsize=1` |
| `logic-1-1`, `logic-1-2`, ... | die Samples, je 1 Byte, 4MiB je Chunk; Bit 0 ist Probe 1, Bit 7 ist Probe 8 |

- Probes: 1 bis 8. Ein Probe-Name hat 1 bis 31 druckbare ASCII-Zeichen:
  kein Backslash, kein Leerzeichen am Anfang oder Ende. Beispiel:
  `GP13 J1.3`.
- Die Chunks werden über einen Kompressor-Callback komprimiert oder
  unkomprimiert gespeichert. `version` und `metadata` sind unkomprimiert.
- Der Modus raw schreibt jedes Sample, wie es aufgenommen wurde. Bei 1 bis
  4 Pins wird jedes 4-Bit-Sample zu 1 Byte.
- Der Modus edge dehnt seine Stempel zu Samples mit der Stempelrate: 1MHz
  bei Stempeln von 1us, 12MHz bei Stempeln von 83,3ns. Sample i hält die
  Pegel nach jeder Flanke bis einschließlich des Ticks dieses Samples.
- Eine Datei hält höchstens 64MiB Samples: 67,1s bei 1MHz, 5,59s bei
  12MHz. Ein längerer Edge-Capture wird mit der Stempelrate geteilt durch
  den kleinsten Teiler der Rate geschrieben, der in 64MiB passt und jede
  Flanke auf einem eigenen Sample hält (`la_sr_edge_divisor()`): 6MHz für
  einen 12MHz-Capture von bis zu 11,2s. Ein Capture, dessen Flanken für
  jeden solchen Teiler zu dicht liegen, wird abgelehnt.
- Ein Capture ohne Samples schreibt eine Datei mit einem leeren Chunk.
  sigrok-cli liest sie als 0 Samples.

```bash
sigrok-cli -i LA001.SR -P uart:rx=GP13:baudrate=19200 -A uart=rx-data
```

Code: `shared/la_sr/include/la_sr.h`. Tests: `test/host/test_la_sr.c`,
`test/host/check_la_sr.py`.

## Das Panel

Das Panel enthält die LA-Images beider Boards, `rcbench-iomcu-la` und
`rcbench-iomcu-rbmod-la`, je 66.188B, neben den normalen. SETUP > IOMCU
wechselt über das IOmcu-Update zwischen ihnen und startet, stoppt und
speichert einen Capture
([IOMCU](https://github.com/subtilitas/rcbench/blob/main/help/content/de/setup.md#iomcu)).

![IOMCU mit dem LA-Image, ein Capture gespeichert](img/de/iomcu-la.png)

Solange das LA-Image antwortet (`LINK_CAP_LA_IMAGE` in IDENTITY):

- liest die Abfrage alle 50ms LA_CTL statt der Bench-Page;
- fragt die Flanke des Verbindungsaufbaus keine Ausgangs-, Sensor-,
  Versorgungs- und Programmer-Pages ab;
- bleiben MOTOR & ESC, SERVO, OUTPUTS, SUPPLY und die Instrumente zu, und
  der Modus-Chip im Band zeigt `LA`.

AUFNEHMEN auf IOMCU startet einen Pin im Modus edge oder raw mit 1MHz, mit den
übrigen Vorgaben von `la arm`. Jede andere Einstellung braucht die Konsole
des LA-Images.

### Einen Capture speichern

AUF KARTE SPEICHERN, oder `la get` auf der Konsole eines Panels mit
`RCBENCH_PANEL_CONSOLE`, speichert den gehaltenen Capture:

1. Der Control-Task holt ihn ins PSRAM (pseudo-static RAM), 15ms je
   Durchlauf (`shared/la_sr/la_get.c`). Fällt die Verbindung, wartet der
   Abruf; er setzt am letzten guten Block fort. Ein Warten über 15.000ms
   oder ein 9. Verlust beendet ihn. Ein Einschalten (ARM ungleich 0) beendet ihn.
2. Der Task `lasave` schreibt `BENCH/LA/LAnnn.SR` und `BENCH/LA/LAnnn.TXT`
   (`shared/la_sr/la_save.c`), komprimiert mit `tdefl` aus dem miniz des
   ROM. nnn ist die höchste Nummer im Ordner plus 1, 001 bis 999. Jede
   Datei wird als `.NEW` geschrieben und umbenannt; scheitert die
   Begleitdatei, wird ihre `.SR` gelöscht.
3. Die Probes heißen `GP<gpio>`. Der Modus edge schreibt mit der
   Stempelrate oder einem Teiler davon ([Die Capture-Datei](#die-capture-datei)).
   Eine Änderung nur nicht gewählter Pins entfällt; Änderungen auf einem
   Stempel werden zusammengefasst, der spätere Pegel gilt.

| Ablehnung auf dem Screen | Ursache |
|---|---|
| `KEINE KARTE` | keine Karte eingebunden |
| `KEIN CAPTURE DA: STARTE ZUERST EINES` | LA_CTL meldet keinen gehaltenen Capture |
| `KARTE ODER BENCH/LA VOLL: LÖSCHE DATEIEN IN FILES` | die Karte ist voll, oder LA999 existiert |
| `IOMCU VERLOREN: PRÜFE DAS CAN-KABEL, SPEICHERE NEU` | das Warten oder der 9. Verlust oben |
| `CAPTURE ÄNDERTE SICH UNTERWEGS: SPEICHERE NEU` | der Capture änderte sich während des Abrufs, oder seine CRC-32 weicht ab |
| `KEIN SPEICHER IM PANEL: STARTE ES NEU` | PSRAM für den Capture, seine Flanken oder die 160KiB des Komprimierers |
| `DURCH EINSCHALTEN BEENDET` | ein Einschalten (ARM ungleich 0) während des Abrufs |

Die Begleitdatei bleibt englisch; Beispiel und Zeilen:
[The panel](LogicAnalyser.md#the-panel). Der Modus raw schreibt
`sample rate` und `samples` und keine Zeile `changes`.

Der Konsolen-Build meldet Fortschritt und Ende des Abrufs:

```
la get: 1586 blocks
la get: 200/1586
la saved BENCH/LA/LA007.SR bytes=412233 samples=2840113 rate=1000000Hz crc=ok
la get: refused, the card is missing
```

Die Zeiten von Abruf und Speichern auf einem Panel und das
Kompressionsverhältnis sind nicht gemessen.

Code: `firmware/panel/main/panel_la.c`, `shared/la_sr/include/la_get.h`,
`shared/la_sr/include/la_save.h`, `shared/la_sr/include/la_sr_cap.h`.
Tests: `test/host/test_la_fetch.c`, `test/host/test_la_fmt_sr.c`,
`test/host/test_iomcu_screen.c`.
