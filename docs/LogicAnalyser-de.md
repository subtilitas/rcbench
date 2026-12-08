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

Jedes IOmcu-Image, die freigegebenen eingeschlossen, enthält die
Capture-Session: Die Boards 1 und 2 laden die PIO-Programme, Board 3 liest
den Ring des Pass-through-Captures. Der Konsolen-Build (`IOMCU_CONSOLE`)
startet einen Capture mit `la arm` ([Konsolenbefehle](#konsolenbefehle)).
In einem freigegebenen Image startet kein Screen und keine Link-Page
einen.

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

Die Board-Tabellen erlauben 96KiB (98.304B) auf den Boards 1 und 2 und
32KiB auf Board 3. Jedes Image gibt dem Capture einen RAM-Block, den er
mit dem Ring des Phase Tap teilt ([Geteiltes RAM](#geteiltes-ram)), so
bemessen, dass Platz für den Heap und für den nächsten Schritt der
Ausrichtung der Section `.bss` bleibt (16KiB auf den Boards 1 und 2, 32KiB
auf Board 3):

| Image | Puffer | edge | edge mit UART-Trigger | raw, 1 bis 4 Pins | raw, 5 bis 8 Pins | freies RAM nach dem Heap von 2KiB |
|---|---|---|---|---|---|---|
| Boards 1 und 2, freigegeben | 80KiB (81.920B) | 16.384 Ereignisse | 8.192 Ereignisse | 163.840 Samples | 81.920 Samples | 42.276B |
| Boards 1 und 2, Konsolen-Build | 64KiB (65.536B) | 13.107 Ereignisse | 8.192 Ereignisse | 131.072 Samples | 65.536 Samples | 16.204B |
| Board 3, freigegeben | 24KiB (24.576B) | 3.072 Ereignisse | 3.072 Ereignisse | keine | keine | 6.196B |

- edge: 5B je Ereignis, ein 32-Bit-Stempel und ein 8-Bit-Zustand; auf
  Board 3 8B, ein 32-Bit-Zustand.
- Ein UART-Trigger lässt den Capture in einem Ring mit einer Zweierpotenz
  laufen, höchstens 8.192 Ereignisse. Board 3 kopiert seine Ereignisse als
  Ring von 3.072 in seinen Puffer von 24KiB.
- raw: 4 Bit je Sample bei einem Span von 1 bis 4 Pins, 1B bei 5 bis 8
  Pins.
- Die Stempel zählen 1us.
- Der Staging-Ring des Modus edge auf den Boards 1 und 2 belegt 8KiB
  desselben Blocks, nach dem Puffer
  ([Der Capture auf dem IOmcu](#der-capture-auf-dem-iomcu)).
- Vor dem LA hatten die freigegebenen Images der Boards 1 und 2 132.924B
  frei und Board 3 47.684B.
- Der Konsolen-Build von Board 3 linkt nicht: Vor dem LA hatte sein RAM
  5.444B frei, und der Code des LA schiebt `.bss` um einen Schritt von
  32KiB nach oben.

## Geteiltes RAM

Der Capture-Puffer ist ein RAM-Block (`firmware/iomcu/src/ram_arena.c`),
den der LA und der Capture des Phase Tap nacheinander leihen
(`shared/outputs/ram_lease.c`). Der Ring des Phase Tap von 16KiB liegt am
Anfang des Blocks, auf seiner 16KiB-Grenze.

- Der LA nimmt den Block bei `la arm` und behält ihn, die Daten eines
  beendeten Captures eingeschlossen, bis `la clear`.
- Solange der Capture des Phase Tap läuft, wird `la arm` mit
  `err la: RAM in use by TONE` abgewiesen. Eine TONE-Einstellung, die mit
  eingeschaltetem Tap gespeichert ist, startet den Capture beim Booten und
  nimmt den Block zuerst.
- Solange der LA den Block hält, wird ein Schreiben der TONE-Page, das den
  Capture startet, mit BUSY abgewiesen, und die Page behält ihre alte
  Einstellung; der Konsolen-Build sagt außerdem
  `err tone: RAM in use by LA`. `la clear` gibt den Block zurück.
- Kein anderer Puffer teilt den Block. Die Leitungspuffer der
  Programmier-Sessions sind aktiv, während der LA ihre Pins beobachtet. Den
  Zustand des Updates und den Arbeitsspeicher von BUY braucht ein
  Trial-Image, was sonst auch läuft, denn ein aus einer gespeicherten
  Einstellung gestarteter Phase Tap könnte den Block sonst halten, wenn BUY
  fällig ist. Die Ringe des Pass-through auf Board 3 laufen in jedem
  Zustand und sind dort die Quelle des LA.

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

## Der Capture auf dem IOmcu

`firmware/iomcu/src/iomcu_la.c` führt die Session von
`protocols/la/la_run.c` einmal je Durchlauf der Hauptschleife aus, nach der
Entscheidung über ARM.

`la arm` wird abgewiesen:

- solange ein Capture läuft;
- solange die Bank ARMED ist, solange eine ARM-Anfrage wartet, und während
  einer Update-Session oder eines Trial-Images;
- bei jeder Ablehnung der Prüfung oben;
- solange der Capture des Phase Tap das geteilte RAM hält
  (`err la: RAM in use by TONE`, [Geteiltes RAM](#geteiltes-ram));
- wenn kein PIO-Block eine freie State Machine und Platz für das Programm
  hat oder kein DMA-Kanal (direct memory access) frei ist. Eine
  Programmier-Session oder gebundene DShot-Slots können jeden Block füllen.

Pins:

- Einen Pin, den der Prüfstand hält, beobachtet der LA. Er nimmt und
  beschreibt ihn nicht, und die Option `pull` gilt für ihn nicht. Ein Pin
  ist gehalten, wenn eine Page ihn reserviert, ein Slot ihn nennt, seine
  Funktion weder SIO noch keine ist oder seine Richtung Ausgang ist.
- Jeden anderen gewählten Pin nimmt der LA auf den Boards 1 und 2: Sein Pad
  wird ein einfacher SIO-Eingang mit dem gewünschten Pull, und die Pages
  weisen ihn ab, bis der Capture endet.
- Jeder Durchlauf prüft jeden genommenen Pin. Ein Pin mit einer anderen
  Funktion, eingeschaltetem Output Enable oder überschriebenem Output
  Enable beendet den Capture mit `end=pin`. Dieser Pin wird nicht
  zurückgesetzt: Er hat einen anderen Besitzer.
- Am Ende kehrt jeder andere genommene Pin zu seinem IO_BANK0-Steuerwort,
  seinem PADS_BANK0-Wort und seinem Ausgangs-Latch zurück, wie bei
  `la arm` gesichert. Ein isoliertes Pad wird wieder isoliert.
- Board 3 nimmt keinen Pin. Der Pass-through-Capture liest jeden Pin von
  GPIO 16 bis 33 in jedem Zustand.

Das Ende:

| Ende | Ursache |
|---|---|
| `full` | der Puffer ist voll; bei einem Trigger, den die CPU auswertet, ist der Anteil nach dem Trigger aufgezeichnet |
| `stop` | `la stop` |
| `armed` | eine ARM-Anfrage: Der Capture endet im selben Durchlauf, und seine Daten bleiben |
| `timeout` | der Timeout aus `la arm` |
| `pin` | ein genommener Pin, der treibt |

STOP und der Failsafe lassen den Capture weiterlaufen: Der LA treibt
nichts. Der Capture zählt sie (`offs`).

Der Modus edge schreibt auf den Boards 1 und 2 in einen Staging-Ring von
1.024 Ereignissen, 8KiB, und jeder Durchlauf kopiert ihn in den Puffer.
Der Ring deckt einen Durchlauf von 250us bei 4,1 Millionen Flanken je
Sekunde und ein Flash-Fenster von 42ms bei 24.381 Flanken je Sekunde ab.
Eine Kopie, die einen ganzen Ring zurückfällt, zählt einen `overflow` und
macht beim neuesten Ereignis weiter; die Ereignisse dazwischen fehlen. Ein
Zustand, den das Programm bei vollem FIFO verwirft, zählt einen `dropped`
für den Durchlauf, der es sieht. Board 3 kopiert die 8.192 Ereignisse des
Pass-through-Rings ebenso in seinen Puffer; das Stall-Flag seines FIFO
gehört dem Pass-through und wird nicht gezählt.

Ein UART-Trigger feuert am Stoppbit des letzten Bytes. Die Ereignisse vom
Startbit des ersten Bytes bis zu diesem Stoppbit zählen zum Anteil nach
dem Trigger; ist dieser Anteil kleiner als diese Ereignisse, bleiben
weniger Ereignisse vor dem Trigger.

Die Daten bleiben im RAM des IOmcu bis zum nächsten `la arm`, `la clear`
oder einem Neustart. `la_run_read()` gibt sie als einen Bytestrom, das
älteste Ereignis zuerst:

- Modus edge: die Stempel, je 32 Bit Little-Endian, dann die Zustände, je
  8 Bit, auf Board 3 32 Bit Little-Endian;
- Modus raw: die Samples, gepackt wie im Raw-Layout oben.

Nach dem Ende berechnet der IOmcu die CRC-32 (IEEE 802.3) des Stroms, 512B
je Durchlauf, und meldet dann das Ende.

## Konsolenbefehle

Die Befehle gibt es nur im Konsolen-Build (`IOMCU_CONSOLE`), über USB
oder über die CONSOLE-Page des Panels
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
la armed mode=edge pins=13,14 span=13-14 buf=65536B max_events=13107 res=1us trig=edge pre=0% pull=none timeout=10000ms watch=13
la trig t=4020 event=2
la done end=full events=13107 dur_us=2840112 dropped=0 overflow=0 offs=0 crc=0x1C2D3E4F
la running mode=raw pins=13,14 samples=64 dur_us=830 trig=0
la pin 13 held PROG port
la dump 000000 0403020105030201060302010703020108030201090302010A0302010B030201
la dump end bytes=65535
err la: the bank is ARMED
err la: span 7-13 holds gpio 8 on the CAN SPI
err la: no PIO block free
```

- `pre=` in `la armed` ist der Anteil vor dem Trigger, den der Capture
  behält: 0%, außer die CPU wertet den Trigger in einem Ring aus (ein
  UART-Trigger oder jeder Trigger auf Board 3).
- `watch=` nennt die gewählten Pins, die der Prüfstand hält.
- `la trig` gibt den Stempel des Triggers minus den Stempel bei `la arm` in
  Mikrosekunden und sein Ereignis in der Aufzeichnung. Im Modus raw ist es
  der Durchlauf, der das erste Sample sah.
- `la done` folgt dem Ende, sobald die CRC berechnet ist. `lost=` nennt
  einen Pin, der trieb.

