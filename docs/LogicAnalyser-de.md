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
Modi edge und raw liegen in `protocols/la/rp2350/`. Alles davon läuft in
der Host-Suite (`test_la_cfg`, `test_la_trig`, `test_la_pio`). Die Images
der Boards 1 und 2 assemblieren die Programme, und kein Treiber lädt sie:
Kein Firmware-Image führt einen Capture aus, und kein Konsolenbefehl und
kein Screen startet einen.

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

Ein Pin, den der Prüfstand hält, etwa ein Programmier-Port während einer
KST-Session oder der UART des PD mini, ist erlaubt. Der LA beobachtet ihn,
und der Prüfstand treibt ihn weiter. Die Prüfung nennt diese Pins als
beobachtet.

Die Prüfung lehnt ab:

- einen Pin, den das Board nicht herausführt, einen ADC-Pin
  (analog-to-digital converter) und auf dem rbmod-Carrier einen Pin ohne
  Stecker;
- SPI (Serial Peripheral Interface) und INT des CAN-Controllers (Controller
  Area Network) an GPIO 8 bis 12, den Sensorbus und einen Bus, den die
  Firmware beim Scharfschalten als belegt nennt: ihre Flanken würden den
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
| 2, rbmod-Carrier | J1 GPIO 13, 14, 15, 0; J2 GPIO 2, 4, 5, 1; J3 GPIO 3; J4 GPIO 18, 19; J6 GPIO 7, 6; J9 GPIO 22 | 20, 21 ohne Stecker; 8 bis 12 CAN-SPI; 16, 17 Sensorbus; 26 bis 29 ADC |
| 3, Remote Servo Node | GPIO 16 bis 33, die Pins des Pass-Through-Captures | 4, 5 Sensorbus; 40 bis 47 ADC; jeder andere Pin |

Der Remote Servo Node hat kein eigenes LA-Programm. Er liest den Ring des
Pass-Through-Captures und kennt nur den Modus edge.

## Kapazität

Die Boards 1 und 2 halten 96KiB (98.304B) für einen Capture.

| Modus | Einheit | Kapazität |
|---|---|---|
| edge | 5B je Ereignis: ein 32-Bit-Stempel, ein 8-Bit-Zustand | 19.660 Ereignisse |
| edge mit UART-Trigger | 5B je Ereignis, in einem Ring mit einer Zweierpotenz | 8.192 Ereignisse |
| raw, Span von 1 bis 4 Pins | 4 Bit je Sample | 196.608 Samples |
| raw, Span von 5 bis 8 Pins | 1B je Sample | 98.304 Samples |

Der Remote Servo Node hält 4.096 Ereignisse zu 8B (32KiB). Die Stempel
zählen 1us.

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
CPU den Trigger sieht: beim UART-Trigger und bei jedem Trigger auf dem
Remote Servo Node. Sonst beginnt die Aufzeichnung mit dem Trigger.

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

`tools/pio_budget.py` setzt den LA neben die Boot-Treiber jedes Boards.
In SAFE ohne Ausgangsslot halten die Boards 1 und 2 den UART des PD mini
(12 Worte, 2 State Machines) und den Phase Tap (22 Worte, 1 State
Machine). Das LA-Programm kommt zum UART in PIO2: 21 oder 20 Worte und 3
State Machines. PIO0 bleibt frei. Neben jeder Programmier-Session passt
der LA ebenso, mit höchstens 6 der 16 DMA-Kanäle in Gebrauch. Mit 6
bidirektionalen DShot-Slots ist jeder Block voll, und der LA wird
abgelehnt.

## Die Capture-Datei

`shared/la_sr` schreibt einen Capture als sigrok-Session-Datei (`.sr`,
srzip Version 2). PulseView öffnet sie, und sigrok-cli liest sie mit `-i`.
Kein Code des Panels ruft den Schreiber auf.

| Eintrag | Inhalt |
|---|---|
| `version` | `2` |
| `metadata` | Sample-Rate, die Probes und ihre Namen, `unitsize=1` |
| `logic-1-1`, `logic-1-2`, ... | die Samples, je 1 Byte, 4MiB je Chunk; Bit 0 ist Probe 1, Bit 7 ist Probe 8 |

- Probes: 1 bis 8. Ein Probe-Name hat 1 bis 31 druckbare ASCII-Zeichen:
  kein Backslash, kein Leerzeichen am Anfang oder Ende. Beispiel:
  `GP13 J1.2`.
- Die Chunks werden über einen Kompressor-Callback komprimiert oder
  unkomprimiert gespeichert. `version` und `metadata` sind unkomprimiert.
- Der Modus raw schreibt jedes Sample, wie es aufgenommen wurde. Bei 1 bis
  4 Pins wird jedes 4-Bit-Sample zu 1 Byte.
- Der Modus edge dehnt seine Stempel zu Samples mit der Stempelrate: 1MHz
  bei Stempeln von 1us, 12MHz bei Stempeln von 83.3ns. Sample i hält die
  Pegel nach jeder Flanke bis einschließlich des Ticks dieses Samples.
- Eine Datei hält höchstens 64MiB Samples: 67.1s bei 1MHz, 5.59s bei
  12MHz. Ein längerer Edge-Capture wird mit der Stempelrate geteilt durch
  den kleinsten Teiler der Rate geschrieben, der in 64MiB passt und jede
  Flanke auf einem eigenen Sample hält (`la_sr_edge_divisor()`): 6MHz für
  einen 12MHz-Capture von bis zu 11.2s. Ein Capture, dessen Flanken für
  jeden solchen Teiler zu dicht liegen, wird abgelehnt.
- Ein Capture ohne Samples schreibt eine Datei mit einem leeren Chunk.
  sigrok-cli liest sie als 0 Samples.

```bash
sigrok-cli -i LA001.SR -P uart:rx=GP13:baudrate=19200 -A uart=rx-data
```

Code: `shared/la_sr/include/la_sr.h`. Tests: `test/host/test_la_sr.c`,
`test/host/check_la_sr.py`.
