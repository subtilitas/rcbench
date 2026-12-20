# Empfängerbus an einem Programmierport

<sub>[English](LinkRx.md) · **Deutsch**</sub>

Diese Seite beschreibt die Link-Pages, die den Bus eines Empfängers an einem
Programmierport aufnehmen. [Der Link](Link-de.md) behandelt Verkabelung,
Frame-Format, Page-Übersicht und die anderen Pages. GPIO steht für
General-Purpose Input/Output, PIO für Programmable Input/Output, DMA für Direct
Memory Access und PWM für Pulsweitenmodulation.

Ab Protokoll 4.51 halten `RX_CTL` (0x48) und `RX_DATA` (0x49) eine
Empfängerleitung von [`protocols/rxuart`](../protocols/rxuart/README.md) auf dem
Pin eines Programmierports und tragen die empfangenen Bytes zum Panel.
`shared/outputs/rx_port.c` hält die Regeln. Ein IOmcu, der sie bedient, meldet
`LINK_CAP_RECEIVER` (Bit 5). Die Boards 1 und 2 bedienen sie; die Boards 3 und 4
lehnen beide mit `BAD_PAGE` ab und melden das Bit nicht.

Der IOmcu kennt die Leitung (Baudrate, 8N1 oder 8E2, einen invertierten Eingang,
einen Ruhe-Pull) und nichts von den Frames darauf. Er sendet Bytes mit der Zeit,
zu der jedes ankam. Die Frames findet das Panel: S.BUS mit `protocols/sbus`.

Die Leitung empfängt nur. Die Pages treiben keinen Pin, schalten keine
Versorgung und halten weder ARM noch die SUPPLY-Page.

## Welcher Pin

| Ziel | Genommen, wenn |
|---|---|
| Programmierport 0 bis 3 | der IOmcu seinen Pin hält und sein FUNC nicht DShot ist, wie für KST, HITEC und YGE (`prog_port_wire_pin()`) |

Jeder andere Port wird mit `NO_PIN` abgelehnt, eine Portnummer jenseits der
Ports des Builds mit `TARGET`. Das FUNC des Ports ändert sich nicht. Nur dieser
Pin wird umgeschaltet. Solange die Page den Port hält, wird ein Schreiben der
PROG-Page, das PIN oder FUNC dieses Ports ändert, mit `BUSY` abgelehnt, bis
CLOSE; Schreiben auf die anderen Ports wird nicht abgelehnt.

Auf dem rbmod-Träger sind die Ports die Positionen 1 bis 4 von J1, GPIO 0, 13,
14 und 15. Verkabelung: das Signal des Empfängers an den Signalpin einer
Position, seine Masse an die Masse der Position, seine Versorgung an den
Versorgungspin der Position, den PROG_SUPPLY speist ([Das Feld PROG 5V](Carrier-de.md#das-feld-prog-5v)).
Die Strombegrenzung der Versorgung für einen Empfänger ist nicht gemessen.

## Der Weg hin und zurück

| Schritt | Was geschieht |
|---|---|
| OPEN | Abgelehnt, solange eine andere Page einen Port hält: KST, HITEC, ESC_WIRE, YGE_PROG oder ein Firmware-Update (`HELD`, jeder Port; die 5V der Ports sind ihnen gemeinsam), oder die Schiene den Port ablehnt (`HELD`, dieser Port); ohne vertrauten Heartbeat oder bei stillem Link (`UNSAFE`). Nicht abgelehnt, solange die Bench ARMED ist. Die PWM des Ports endet in diesem Frame, die keines anderen Ports. |
| `RUN` | Die Leitung ist auf dem Pin offen, mit Baudrate, Format, Eingangsinversion und Ruhe-Pull des Busses, und hört. Keine State Machine, kein Programmspeicher, kein DMA-Kanal oder kein Teiler: `NO_LINE`, der Pin geht zurück, die Page ist frei. |
| CLOSE | Die Leitung schließt, der Pin geht an seinen Port zurück, der ihn bindet, wie die PROG-Page ihn hat. Ein Port, der den Pin nicht zurücknimmt, endet mit `NOT_BACK`: die Page bleibt gehalten, ein CLOSE versucht es erneut. |
| REFORMAT (ab 4.54) | Die gehaltene Leitung übernimmt Baudrate, Zeichenformat, Eingangsinvertierung und Ruhe-Pull eines anderen Busses und hört zu; eine Page in `STOPPED` hört wieder zu. Der Pin bleibt der Page, der Port bindet nichts, die PWM des Ports bleibt also zwischen den beiden Bussen aus. Abgelehnt: `NOT_OPEN` bei freier Page, `BUSY` bei einer Page in `NOT_BACK`, `TARGET` für einen anderen als den gehaltenen Port, `BUS` jenseits der Tabelle, `UNSAFE` bei nicht vertrautem Heartbeat. Die Zähler und die Warteschlange beginnen neu. Eine Leitung, die keine Ressourcen bekommt, endet in `STOPPED` mit dem Ergebnis `NO_LINE` und dem Pin weiter bei der Page; CLOSE gibt ihn zurück. Ein IOmcu vor 4.54 lehnt das Kommando mit `BAD_VALUE` ab. |

OPEN und REFORMAT nennen den Port und den Bus. `BUS` wird für eine Nummer jenseits der Tabelle
abgelehnt.

Das Panel wechselt den Bus eines gehaltenen Ports mit REFORMAT: jeder Schritt von AUTO, die Wahl eines Busses im Bus-Feld und der Neustart einer gestoppten Leitung. Die Page schließt es nur, um den Port oder den Screen zu verlassen. Mit einem IOmcu vor 4.54 schließt das Panel die Page nur, wenn die Anfrage des Screens für den Port endet (Screen verlassen oder Portwechsel), was auch immer die Statusabfragen liefern; es bietet kein AUTO an und wechselt auf einem gehaltenen Port den Bus nicht, weil Schließen und Öffnen der Leitung dem Port den Pin dazwischen gäbe und seine PWM auf der Signalleitung des Empfängers pulsen könnte; die Zustandszeile sagt es, und RECEIVER verlassen und neu öffnen wählt den Bus. Ein Neustart einer gestoppten Leitung wird ebenfalls abgelehnt (die Zustandszeile lautet `Zum Neustart RECEIVER verlassen und neu öffnen.`); das Verlassen des Screens schließt die Leitung, das Betreten öffnet sie. Ein Portwechsel schließt und öffnet die Leitung weiterhin, weil er den Port verlässt.

| Bus (Nummer) | Baudrate | Format | Eingang | Ruhe-Pull |
|---|---|---|---|---|
| S.BUS (0) | 100000 | 8 Bits, gerade Parität, 2 Stoppbits | invertiert | Pull-down |
| iBUS (1) | 115200 | 8 Bits, keine Parität, 1 Stoppbit | | Pull-up |
| SUMD (2) | 115200 | 8 Bits, keine Parität, 1 Stoppbit | | Pull-up |
| CRSF (3) | 416666 | 8 Bits, keine Parität, 1 Stoppbit | | Pull-up |
| SRXL2 (4) | 115200 | 8 Bits, keine Parität, 1 Stoppbit | | Pull-up |
| EX Bus (5) | 125000 | 8 Bits, keine Parität, 1 Stoppbit | | Pull-up |
| EX Bus, 250000 (6) | 250000 | 8 Bits, keine Parität, 1 Stoppbit | | Pull-up |

Das Panel dekodiert nur S.BUS. SRXL2 wird ohne seinen Handshake empfangen, ein
Empfänger, der auf den Handshake wartet, sendet also nichts. Der Pull-up an einer
nicht invertierten Leitung in einen unversorgten Empfänger lässt einen Strom
fließen, der nicht gemessen ist.

## ARM, Versorgung und Stopps

Die Page hält kein ARM. Solange sie einen Port hält, ist nur die PWM dieses Ports
blockiert; die Bench darf armen und ihre anderen Ausgänge treiben. Sie schaltet
keine Versorgung: PROG_SUPPLY bleibt das PROG-5V-Feld des Panels.

| Ereignis | Leitung | Danach |
|---|---|---|
| ARM angefragt, Page frei oder gehalten | keine Änderung | die Page lehnt ein ARM ungleich 0 nicht ab und hält die Bank nicht unten |
| STOP, ABORT | sofort geparkt | gehalten, `STOPPED` |
| Heartbeat verloren oder Link 200ms still | sofort geparkt | gehalten, `STOPPED` |
| Eine Stopp-Flanke der Bank, ein Firmware-Update | sofort geparkt | gehalten, `STOPPED` |
| Ein Disarm | keine Änderung | `RUN` |
| Paritätsfehler, niedriges Stoppbit, ein verlorenes Byte, eine volle Warteschlange | keine Änderung | gezählt; kein Ausgang wird abgeschaltet |
| Neustart des IOmcu | Reset-Zustand des Chips | frei; der Port bindet, wie die PROG-Page ihn hat |

Geparkt ist ein Eingang mit seinem Pull-down und abgeschaltetem Eingangspuffer.
Eine Page in `STOPPED` startet nicht wieder, wenn der Heartbeat zurückkehrt:
CLOSE, dann OPEN. Die Bytes vor dem Stopp, der laufende Burst eingeschlossen, werden vor dem
Parken zu einem Block versiegelt und bleiben bis CLOSE lesbar.

## Bytes in Blöcken

Die Leitung schreibt jedes empfangene Zeichen und den 1-µs-Timer in zwei Ringe
zu 2048 Einträgen (16KiB). Die Page liest je Durchlauf der Hauptschleife höchstens
256 Einträge. Ein Durchlauf, der alle 256 liest, schließt keinen Burst: der
Stempel des nächsten Bytes entscheidet, wo der Burst endet. Bytes mit weniger als 4 Zeichenzeiten
Abstand sind ein Burst; ein Burst wird als Records von bis zu 56 Bytes abgelegt.

| Record | Bytes |
|---|---|
| 0 | die Datenbytes im Record, 1 bis 56 |
| 1 | Flags: Bit 0 Paritätsfehler, 1 niedriges Stoppbit, 2 Bytes vor dem Record verloren, 3 setzt den Record davor fort, 4 Records vor diesem wurden verworfen |
| 2 bis 5 | der 1-µs-Timer, als das erste Byte des Records ankam, niederwertiges Byte zuerst |
| ab 6 | die Daten |

Ein Block sind 62 Bytes ganzer Records, danach Bytes mit 0. Ein Record wird nie
über zwei Blöcke geschnitten. Die Records eines Durchlaufs werden an dessen Ende
versiegelt, ein Block hält also, was ein paar Durchläufe empfangen haben. Die
Warteschlange hält 4 Blöcke. Ein Record, der in eine volle Warteschlange nicht
passt, wird verworfen und in `DROPPED` gezählt; der nächste abgelegte Record
trägt Flag 4.

Das Panel stempelt die Bytes eines Records im Abstand von einer Zeichenzeit
ab dem Stempel des Records. Ein Record, der den davor fortsetzt (Flag 3, kein
Flag 2 oder 4), nimmt seinen ersten Stempel vom letzten Byte davor plus einer
Zeichenzeit und nicht von seinem eigenen: Die echte Pause zwischen den Bytes
eines Bursts, je unter 4 Zeichenzeiten, würde sonst an der Recordgrenze eine
Lücke öffnen. Eine Lücke von 4 Zeichenzeiten oder mehr beginnt immer einen
neuen Burst, die Frame-Lücke eines Decoders (2000µs bei S.BUS, 1000µs bei SUMD)
sieht also jede echte Lücke zwischen Bursts.

Jedes Byte, das die Leitung vor einem Stopp empfangen hat, ist über `RX_DATA`
bis CLOSE lesbar oder gezählt: ein auf der Leitung verlorenes Byte in `LOST`,
ein Record, den die Warteschlange nicht halten konnte, in `DROPPED`. Ein Stopp
sperrt zuerst die State Machine der Leitung, damit kein neues Zeichen beginnt,
und wartet, bis ihr Empfangs-FIFO leer ist und beide DMA-Kanäle auf demselben
Ringeintrag stehen: höchstens 2 Zeichenzeiten, 240µs bei S.BUS und 174µs bei
115200 Baud 8N1. Danach stoppt er die Kanäle, nimmt jeden Eintrag, den der
Ring der Leitung hält, höchstens 2048, und parkt die Leitung. Ein Zeichen,
dessen Stoppbit vor dem Stopp abgetastet wurde, ist empfangen; ein Zeichen,
das noch hereingeschoben wird, ist es nicht und wird nicht gezählt. Ein Eintrag,
der nach Ablauf der Zeit noch im FIFO steht oder seinen Zeitstempel nicht hat,
wird in `LOST` gezählt. Die Zeit für das Leeren des Rings auf dem Chip ist
nicht gemessen.

`RX_DATA` zeigt den ältesten Block, der nicht bestätigt ist. Ein Lesen verbraucht
nichts, eine verlorene Antwort verliert also nichts. Das Panel gibt den Block
frei, indem es seine Sequenznummer in `RX_CTL` Register 4 schreibt. Eine
Sequenznummer, die nicht die des ältesten Blocks ist, wird in `STALE_ACKS`
gezählt und gibt nichts frei. Eine Bestätigung, die in einer vollen Warteschlange Platz schafft, versiegelt
auch den Record, der darauf wartete, ebenso bei geparkter Page.
Die Sequenznummern laufen von 1 bis 65535 und
dann wieder 1; 0 heißt, es wartet kein Block.

Buszeit eines Blocks: 1 Anfrage, 8 Datenframes und 1 Bestätigung, etwa 1,6ms
(0,155ms je Frame, [Budget](Link-de.md#budget)). Ein S.BUS-Frame alle 7ms ist
ein Block zu 31 Bytes, 11% des Busses bei 71 Blöcken je Sekunde.

## Register

`RX_CTL` liest:

| Reg | Name | Wert |
|---|---|---|
| 0 | `STATE` | 0 `FREE`, 1 `RUN`, 2 `STOPPED`, 3 `NOT_BACK` |
| 1 | `SEQ` | die zuletzt genommene SEQ |
| 2 | `OP` | die letzte Operation |
| 3 | `RESULT` | Low-Byte das Ergebnis, High-Byte die Ablehnung des letzten Kommandos |
| 4 | `FLAGS` | Bit 0 `STOPPED`, Bit 1 ein Block wartet |
| 5 | `LINE` | Low-Byte 0 geparkt, 1 hört; High-Byte der GPIO, 0xFF für keinen |
| 6 | `PORT` | der gehaltene Port, 0xFF wenn frei |
| 7 | `BUS` | der geöffnete Bus, 0xFF wenn frei |
| 8, 9 | `BYTES_LO`, `BYTES_HI` | seit OPEN empfangene Bytes |
| 10 | `BURSTS` | seit OPEN begonnene Bursts |
| 11 | `BLOCKS` | seit OPEN versiegelte Blöcke |
| 12 | `PARITY` | Bytes mit Paritätsfehler seit OPEN |
| 13 | `FRAMING` | Bytes mit niedrigem Stoppbit seit OPEN |
| 14 | `LOST` | Verluste auf der Leitung seit OPEN: der Ring, den die Leitung ohne Lesen ganz umrundet hat (ein Stillstand ab 178ms), ein übergelaufenes FIFO, ein DMA-Fehler; die wartenden Einträge werden aufgegeben, und der nächste Record trägt das Flag LOST |
| 15 | `DROPPED` | wegen voller Warteschlange nicht abgelegte Records |
| 16 | `STALE_ACKS` | Bestätigungen ohne wartenden Block |
| 17 | `T_MS` | ms in diesem Zustand |
| 18 | `ERR_PPM` | der Fehler der Bitzeit der Leitung, ppm |

Die Zähler bleiben bei 65535 stehen, außer `BYTES`. Sie sind 0, solange die Page
frei ist.

`RX_CTL` schreibt:

| Reg | Name | Wert |
|---|---|---|
| 0 | `CMD` | 1 OPEN, 2 CLOSE, 3 ABORT, 4 STOP, 5 REFORMAT (ab 4.54) |
| 1 | `SEQ` | `SEQ` + 1 modulo 65536 |
| 2 | `PORT` | OPEN, REFORMAT: der Programmierport, 0 bis 3; REFORMAT: der gehaltene Port |
| 3 | `BUS` | OPEN, REFORMAT: der Bus, 0 bis 6 |
| 4 | `ACK` | die Sequenznummer des gelesenen Blocks; ein Schreiben dieses Registers allein |

Die Register 0 bis 3 sind ein Frame. Eine SEQ ungleich `SEQ` + 1 ist
`BAD_VALUE`; der zuletzt genommene Frame, erneut gesendet, wird bestätigt und
tut nichts. Ein Kommando, das genommen wird, wird bestätigt, und was daraus
wurde, steht auf der Page: das High-Byte von `RESULT` sagt, warum es nichts
startete, oder 0. Ablehnungen: 1 `BUSY`, 2 `TARGET`, 3 `HELD`, 4 `UNSAFE`, 5
`NOT_OPEN`, 6 `NO_PIN`, 7 `BUS`. Ergebnisse: 1 fertig, 2 `NO_LINE`, 3 `CUT`, 4
`NOT_BACK`.

`RX_DATA` ist nur lesbar, 32 Register: Register 0 die Sequenznummer, die
Register 1 bis 31 die 62 Bytes des Blocks, das niederwertige Byte eines Registers
zuerst. Wartet kein Block, lesen alle 32 als 0.

## Älter und neuer

| Panel | IOmcu | Was geschieht |
|---|---|---|
| beliebig | 4.50 oder älter | beide Pages `BAD_PAGE`; `LINK_CAP_RECEIVER` wird nicht gemeldet |
| beliebig | Boards 3 und 4 | beide Pages `BAD_PAGE`; die Fähigkeit wird nicht gemeldet |
| 4.50 oder älter | 4.51 | es fasst die Pages nie an; nichts wird gehalten |

## Was nicht gemessen ist

Die Host-Suite lässt die PIO-Programme in einem Modell der State Machine laufen
(`test_rxu_pio`) und die Page gegen eine Fake-Leitung (`test_rx_port`). Nicht
gemessen: das Pull-Verhalten des Pads, die Durchlaufzeit der Hauptschleife bei
offener Leitung, die Strombegrenzung der PROG-5V-Versorgung für einen
Empfänger, der Leckstrom des Pull-ups in einen unversorgten Empfänger und der
DMA-Ring auf einem Chip.
