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
einen Ruhe-Pull) und nichts von den Frames darauf, außer wo er sie selbst decodiert
([RX_PASS](#bus-empfänger-auf-den-pwm-ausgängen-rx_pass) und
[decodierte Frames](#decodierte-frames-rx_frame-und-rx_fraw-ab-459)). Er sendet Bytes mit der Zeit,
zu der jedes ankam. Die Frames findet das Panel: S.BUS, SUMD, CRSF, EX Bus und PPM, je mit seinem Decoder unter `protocols/` (`shared/rxbus/`). Ein Bus ist kein UART:
Bus 7, ab 4.57, ist das PPM-Summensignal (Pulse-Position-Modulation), das die
Leitung als Flanken des Pins trägt ([Der PPM-Bus](#der-ppm-bus-bus-7-ab-457)).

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

Auf dem rbmod-Carrier sind die Ports 1 bis 4 die Positionen 4 bis 1 von J1, bei V2
GPIO 0, 13, 14 und 15, bei V1 GPIO 15, 0, 13 und 14 ([BOARD](Link-de.md#board)). Verkabelung: das Signal des Empfängers an den Signalpin einer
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
abgelehnt: 6 bei einem IOmcu vor 4.57, 7 ab 4.57.

Das Panel wechselt den Bus eines gehaltenen Ports mit REFORMAT: jeder Schritt von AUTO, die Wahl eines Busses im Bus-Feld und der Neustart einer gestoppten Leitung. Die Page schließt es nur, um den Port oder den Screen zu verlassen. Das Panel nutzt die Empfänger-Pages eines IOmcu ab 4.54 und hält jeden IOmcu darunter, auch 4.51 bis 4.53, für einen ohne die Pages: RECEIVER zeigt KEIN SIGNAL mit `IOmcu zu alt dafür: Aktualisiere ihn.` und öffnet nichts. Das Panel sendet ein OPEN oder REFORMAT nur für eine Anfrage des Nutzers oder für einen Schritt der Bus-Suche auf einer Leitung, die läuft und nicht geparkt ist; eine Page, die STOPPED meldet, bleibt STOPPED bis zur nächsten Anfrage des Nutzers, was auch immer sie gestoppt hat. Ein noch geschuldeter STOP wird bei einer Anfrage nicht zugestellt.

Das Panel sendet Bus 7 nur an einen IOmcu ab 4.57 (`rx_link_has_ppm()`: die Empfänger-Pages und eine Minor ab 57). An einen älteren IOmcu sendet es für Bus 7 weder OPEN noch REFORMAT. Die Anfrage bleibt ungeöffnet, das Link-Modul meldet sie als abgelehnt mit dem Grund `BUS`, und die Bytes, die eine Page eines älteren Busses noch trägt, werden nicht decodiert. Der IOmcu liest die Minor des Panels nicht: Er nimmt Bus 7 von jedem Panel, das ihn schreibt.

| Bus (Nummer) | Baudrate | Format | Eingang | Ruhe-Pull |
|---|---|---|---|---|
| S.BUS (0) | 100000 | 8 Bits, gerade Parität, 2 Stoppbits | invertiert | Pull-down |
| iBUS (1) | 115200 | 8 Bits, keine Parität, 1 Stoppbit | | Pull-up |
| SUMD (2) | 115200 | 8 Bits, keine Parität, 1 Stoppbit | | Pull-up |
| CRSF (3) | 416666 | 8 Bits, keine Parität, 1 Stoppbit | | Pull-up |
| SRXL2 (4) | 115200 | 8 Bits, keine Parität, 1 Stoppbit | | Pull-up |
| EX Bus (5) | 125000 | 8 Bits, keine Parität, 1 Stoppbit | | Pull-up |
| EX Bus, 250000 (6) | 250000 | 8 Bits, keine Parität, 1 Stoppbit | | Pull-up |
| PPM (7, ab 4.57) | keine | die Flanken des Pins, je 2 Bytes | | Pull-up |

Das Panel dekodiert S.BUS, SUMD, CRSF, EX Bus mit beiden Raten und PPM. Von iBUS und SRXL2 zeigt es nur die Bytes. SRXL2 wird ohne seinen Handshake empfangen, ein
Empfänger, der auf den Handshake wartet, sendet also nichts. Der Pull-up an einer
nicht invertierten Leitung in einen unversorgten Empfänger lässt einen Strom
fließen, der nicht gemessen ist.

## Der PPM-Bus (Bus 7, ab 4.57)

Bus 7 trägt ein PPM-Summensignal: alle Kanäle auf einer Leitung, jeder Kanal eine
Pulsperiode von 700µs bis 2300µs, abgeschlossen von einem Sync-Slot von 2700µs
oder mehr. Die Leitung empfängt keine Zeichen. Die State Machine schiebt für
jede Änderung des Pins ein Wort, und der IOmcu sendet jede Änderung als 2 Bytes
in den Records von `RX_DATA` ([`protocols/rxuart`](../protocols/rxuart/README.md#ppm-edges)
hält das Programm und den Leser). Der Decoder ist
[`protocols/ppmin`](../protocols/ppmin/README.md). Der IOmcu trägt Bus 7 zum Panel,
und `RX_PASS` decodiert ihn ab 4.58 ebenfalls ([PPM auf den PWM-Ausgängen](#ppm-auf-den-pwm-ausgängen-ab-458));
ein IOmcu vor 4.58 lehnt ihn in `RX_PASS` mit `BAD_VALUE` ab.

| Byte einer Flanke | Bits |
|---|---|
| 0 | Bit 0 bis 7 des Abstands zur Flanke davor, in µs |
| 1 | Bit 0 bis 6: Bit 8 bis 14 des Abstands; Bit 7: der Pegel nach der Flanke, 1 für High |

Der Abstand ist auf 32767µs begrenzt. Die erste Flanke nach OPEN, REFORMAT, einem
rundum beschriebenen Ring oder einem Verlust hat keine Flanke davor und trägt
32767µs. Beide Bytes einer Flanke tragen den 1µs-Zeitstempel der Flanke; ein
Decoder liest den Abstand und braucht keinen Stempel.

| Regel | Wert |
|---|---|
| Record | ganze Flanken: eine gerade Länge von 2 bis 56 Bytes, beginnend am ersten Byte einer Flanke. Ein Record nach einem Verlust (Flag 2) oder einem Verwurf (Flag 4) beginnt ebenfalls am ersten Byte einer Flanke |
| Anfrage an die Leitung | 32 Bytes auf einmal, 256 Bytes je Durchlauf, 64, solange `RX_PASS` sie dekodiert; die Leitung liefert nur ganze Flanken, keine Flanke wird also zwischen zwei Aufrufen oder zwei Records geteilt |
| Burst | endet nach 2400µs ohne Flanke oder bei 56 Bytes; der nächste Record trägt Flag 3 |
| Stopp | wie bei jedem Bus: die Leitung stoppt, der Ring wird geleert, der laufende Burst wird versiegelt; das Warten auf den Empfangs-FIFO dauert höchstens 20µs |
| `BYTES` | Bytes, 2 je Flanke |
| `PARITY`, `FRAMING`, `ERR_PPM` | 0 |
| Ruhe-Pull | Pull-up; ohne Anschluss liegt die Leitung auf High und es kommt keine Flanke |
| Pin | 3,3V-Logik; höchstens 5,0V am Pin (der Träger hat keinen Teiler) |

Ein Frame mit 16 Kanälen sind 34 Flanken, 68 Bytes: ein Record von 56 Bytes, der
mit seinem Kopf einen Block füllt, und ein Record von 12 Bytes im nächsten Block.
Das sind 2 Blöcke je Frame, 111 Blöcke je Sekunde bei 18ms-Frames, 89 bei 22,5ms
und 50 bei 40ms. Ein Frame mit 8 Kanälen bei 22,5ms sind 18 Flanken, 36 Bytes,
1 Block und 44 Blöcke je Sekunde. Das Panel nimmt bis zu 4 Blöcke je Durchlauf
seiner Steuer-Task ([Raten](#raten)); ein Strom mit 16 Kanälen bei 18ms wird
also ganz getragen, solange dieser Durchlauf unter 36ms bleibt. Darüber
verwirft eine volle Warteschlange ganze Records und zählt sie in `DROPPED`, und
der Decoder verwirft den Frame, zu dem der Record gehörte. Das Panel zählt die
laufenden Frames, die ein verlorener oder verworfener Record zerschnitten hat
(FRAMES VERLOREN auf RECEIVER, [PPM](Receivers-de.md#ppm)). Die Host-Suite
trägt einen Strom mit 16 Kanälen bei 18ms 10s lang ganz, mit dem Durchlauf des
Panels bei 18ms und bei 25ms (`test_rx_link_rate`); an der Bench ist das nicht
gemessen. Der Ring mit 2048
Einträgen hält 1,08s dieses Stroms. Die Durchlaufzeit des IOmcu mit der Leitung
offen auf Bus 7 und der Jitter der Flanken auf dem Draht sind nicht gemessen.

## ARM, Versorgung und Stopps

Die Page hält kein ARM. Solange sie einen Port hält, ist nur die PWM dieses Ports
blockiert; die Bench darf auf ARMED schalten und ihre anderen Ausgänge treiben. Sie schaltet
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

Solange der IOmcu die Leitung dekodiert (der Frame-Modus und `RX_PASS` auf jedem
Bus), nimmt ein Durchlauf höchstens 64 Bytes, bei PPM 32 Flanken. Die Zeit, die
ein Durchlauf mit dem Dekodieren verbringt, hat also eine Grenze, gleich welche
Bytes kommen. Was wartet, bleibt im Ring, und die nächsten Durchläufe lesen es.
Ein Durchlauf von bis zu 1,5ms hält mit einer vollen Leitung bei 420000 Baud mit.
Die Host-Suite hält das mit Durchläufen von 0,1ms bis 1,4ms
(`test_rx_pass_bound`). Ein Stillstand von 6ms, 20ms und 45ms auf dieser Leitung
ist nach 9, 36 und 84 Durchläufen von 1ms aufgeholt, ohne ein verlorenes Byte.
Der Ring hält 48,7ms davon; ein längerer Stillstand ist ein `LOST`.

Stille und Alter gehen nach der Zeit auf der Leitung: Ein Frame zählt ab der
Ankunft seines letzten Bytes, und solange Bytes warten, gilt die Zeit des
zuletzt gelesenen Bytes. Eine Leitung mit Frames im Ring ist also nicht still,
und auf einer toten Leitung beendet `RX_PASS` den Puls den Timeout des Busses (100ms, bei CRSF 250ms) nach dem letzten
guten Frame plus die Zeit, das Wartende zu lesen. Rauschen auf der toten Leitung
wird wie jedes Byte gelesen und kann diese Zeit verlängern, vor allem solange die
Hauptschleife stockt. Die Grenze gilt, was auch wartet: der doppelte Timeout (200ms, bei CRSF 500ms) nach dem Ende des
letzten guten Frames plus ein Durchlauf, nach der Uhr.
Sie gilt auch auf einer lebenden Leitung: `RX_PASS` geht auf SILENT, wenn die
Leitung um den doppelten Timeout oder mehr zu spät gelesen wird, und kommt nach 3 guten
Frames zurück, die um weniger als den Timeout zu spät gelesen werden.

| Record | Bytes |
|---|---|
| 0 | die Datenbytes im Record, 1 bis 56 |
| 1 | Flags: Bit 0 Paritätsfehler, 1 niedriges Stoppbit, 2 Bytes vor dem Record verloren, 3 setzt den Record davor fort, 4 Records vor diesem wurden verworfen |
| 2 bis 5 | der 1-µs-Timer, als das erste Byte des Records ankam, niederwertiges Byte zuerst |
| ab 6 | die Daten |

Ein Block sind 62 Bytes ganzer Records, danach Bytes mit 0. Ein Record wird nie
über zwei Blöcke geschnitten. Am Ende eines Durchlaufs wird der Block, der sich
füllt, versiegelt, wenn kein versiegelter Block wartet. Solange versiegelte
Blöcke warten, bleibt er offen und nimmt die Records der nächsten Durchläufe,
bis ein Record nicht passt oder das Panel einen Block bestätigt: Dann wird
er hinter den wartenden Blöcken versiegelt. Die Warteschlange hält 16
versiegelte Blöcke und den offenen. Ein Record, der in eine volle Warteschlange
nicht passt, wird verworfen und in `DROPPED` gezählt; der nächste abgelegte
Record trägt Flag 4.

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
gezählt und gibt nichts frei. Eine Bestätigung versiegelt auch den offenen Block
hinter den wartenden Blöcken, ebenso bei geparkter Page.
Die Sequenznummern laufen von 1 bis 65535 und
dann wieder 1; 0 heißt, es wartet kein Block.

Buszeit eines Blocks: Ein Lesen von 32 Registern sind 2 Austausche zu 16 (ein
READ und ein READ_HELD), je 1 Anfrage und 4 Datenframes, und die Bestätigung
ist 1 Schreiben und 1 Antwort: 12 Frames, etwa 1,86ms (0,155ms je Frame,
[Budget](Link-de.md#budget)). Ein Lesen, das keinen Block findet, sind 10
Frames, 1,55ms. Ein S.BUS-Frame alle 7ms ist ein Record zu 31 Bytes, 143
Records je Sekunde. Zwei teilen sich einen Block, wann immer ein Block wartet,
der Strom ist also 72 bis 143 Blöcke je Sekunde, 13% bis 27% des Busses.

### Raten

Jeder Durchlauf der Steuer-Task des Panels liest die wartenden Blöcke, den
ältesten zuerst, und bestätigt jeden: bis zu 4 Blöcke (`RX_LINK_DRAIN_MAX`),
höchstens alle 5ms. Das Leeren endet bei einem Lesen, das keinen neuen Block
findet, bei einem Austausch ohne Antwort oder mit Ablehnung und bei einem
Stopp oder Disarm, der währenddessen ankommt. Ein Record im offenen Block wartet
nicht länger als die Blöcke vor ihm: Die Bestätigung des ersten davon versiegelt
ihn, und dasselbe Leeren liest ihn, außer es hat 4 Blöcke erreicht. Ein Strom
wird ganz getragen, solange er nicht mehr als 4 Blöcke je Durchlauf braucht:
222 Blöcke je Sekunde bei einem Durchlauf von 18ms und 160 bei 25ms, mit der
Warteschlange von 16 Blöcken für Spitzen. Die Durchlaufzeit des Panels an der
Bench ist nicht gemessen.

| Strom | Record | Blöcke je Frame | Blöcke je Durchlauf von 25ms, höchstens | Ganz getragen |
|---|---|---|---|---|
| S.BUS, 7ms | 31 Bytes | 1; 1/2, solange ein Block wartet | 3 | ja |
| S.BUS, 10ms | 31 Bytes | 1; 1/2, solange ein Block wartet | 2 | ja |
| SUMD 8 Kanäle, 10ms | 27 Bytes | 1; 1/2, solange ein Block wartet | 2 | ja |
| SUMD 16 Kanäle, 10ms | 43 Bytes | 1 | 3 | ja |
| SUMD 32 Kanäle, 10ms | 62 und 19 Bytes | 2 | 6 | nein |
| CRSF, 150Hz | 32 Bytes | 1 | 4 | ja |
| CRSF, 250Hz und 500Hz | 32 Bytes | 1 | 7 und 13 | nein |
| PPM 8 Kanäle, 22,5ms | 42 Bytes | 1 | 2 | ja |
| PPM 16 Kanäle, 18ms | 62 und 18 Bytes | 2 | 4 | ja |

Die Host-Suite hält die Zeilen S.BUS bei 7ms, 8ms und 10ms, SUMD 16 Kanäle und
PPM 16 Kanäle, mit dem Durchlauf des Panels bei 18ms und bei 25ms, je 10s lang
(`test_rx_link_rate`).

Die Zeilen SUMD und CRSF gelten für einen IOmcu vor 4.59 und für das Image
`SENSE_TRACE`. Ein neuerer IOmcu decodiert diese beiden Busse selbst
([Decodierte Frames](#decodierte-frames-rx_frame-und-rx_fraw-ab-459)): Jeder
Frame zählt bei jeder Rate, die die Leitung trägt, und das Lesen des Panels
nimmt unter 10,5% des CAN-Busses bei einem Durchlauf von 18ms oder 25ms, oder
unter 12% bei SUMD mit 32 Kanälen, zu 0,155ms je Frame. Berechnet für CRSF mit
1000Hz, SUMD mit 16 und SUMD mit 32 Kanälen: 9,5%, 9,7% und 11,0% bei einem
Durchlauf von 18ms und 11,1%, 11,4% und 12,9% bei 5ms. Die Host-Suite hält die
Grenzen je 10s lang bei CRSF mit 150Hz, 250Hz, 500Hz und 1000Hz und bei SUMD mit 16 und
32 Kanälen bei 10ms (`test_rx_link_frames`). Die Last auf dem Bus der Bench ist
nicht gemessen.

Über `RX_DATA` nicht ganz getragen, eine aktuelle Einschränkung: SUMD mit 32
Kanälen bei 10ms braucht 200 Blöcke je Sekunde, CRSF bei 250Hz 250 und bei 500Hz 500. Das ist
mehr als die 4 Blöcke je Durchlauf, die das Panel bei einem Durchlauf von 20ms,
16ms und 8ms oder länger nimmt, und 37%, 47% und 93% der Zeit des CAN-Busses bei
1,86ms je Block. Die Warteschlange füllt sich, ganze Records werden verworfen
und in `DROPPED` gezählt, und RATE zeigt weniger als die Rate der Quelle.
RECEIVER zeigt dann `Frames fehlen. IOmcu aktualisieren.`
([Raten](Receivers-de.md#raten)): Das Panel nimmt Flag 4 eines Records als
Zeichen, bei SUMD und CRSF, für 3000ms.

## Register

`RX_CTL` liest:

| Reg | Name | Wert |
|---|---|---|
| 0 | `STATE` | 0 `FREE`, 1 `RUN`, 2 `STOPPED`, 3 `NOT_BACK` |
| 1 | `SEQ` | die zuletzt genommene SEQ |
| 2 | `OP` | die letzte Operation |
| 3 | `RESULT` | Low-Byte das Ergebnis, High-Byte die Ablehnung des letzten Kommandos |
| 4 | `FLAGS` | Bit 0 `STOPPED`, Bit 1 ein Block wartet, Bit 2 (ab 4.59) der IOmcu decodiert die Frames |
| 5 | `LINE` | Low-Byte 0 geparkt, 1 hört; High-Byte der GPIO, 0xFF für keinen |
| 6 | `PORT` | der gehaltene Port, 0xFF wenn frei |
| 7 | `BUS` | der geöffnete Bus, 0xFF wenn frei |
| 8, 9 | `BYTES_LO`, `BYTES_HI` | seit OPEN empfangene Bytes |
| 10 | `BURSTS` | seit OPEN begonnene Bursts |
| 11 | `BLOCKS` | seit OPEN versiegelte Blöcke |
| 12 | `PARITY` | Bytes mit Paritätsfehler seit OPEN; 0 auf Bus 7 |
| 13 | `FRAMING` | Bytes mit niedrigem Stoppbit seit OPEN; 0 auf Bus 7 |
| 14 | `LOST` | Verluste auf der Leitung seit OPEN: der Ring, den die Leitung ohne Lesen ganz umrundet hat (2048 Bytes: ein Stillstand ab 178ms bei 115200 Baud, ab 49ms bei den 416666 Baud von CRSF), ein übergelaufenes FIFO, ein DMA-Fehler; die wartenden Einträge werden aufgegeben, und der nächste Record trägt das Flag LOST |
| 15 | `DROPPED` | wegen voller Warteschlange nicht abgelegte Records |
| 16 | `STALE_ACKS` | Bestätigungen ohne wartenden Block |
| 17 | `T_MS` | ms in diesem Zustand |
| 18 | `ERR_PPM` | der Fehler der Bitzeit der Leitung, ppm; 0 auf Bus 7 |

Die Zähler bleiben bei 65535 stehen, außer `BYTES`. Sie sind 0, solange die Page
frei ist.

`RX_CTL` schreibt:

| Reg | Name | Wert |
|---|---|---|
| 0 | `CMD` | 1 OPEN, 2 CLOSE, 3 ABORT, 4 STOP, 5 REFORMAT (ab 4.54) |
| 1 | `SEQ` | `SEQ` + 1 modulo 65536 |
| 2 | `PORT` | OPEN, REFORMAT: der Programmierport, 0 bis 3; REFORMAT: der gehaltene Port |
| 3 | `BUS` | OPEN, REFORMAT: der Bus, 0 bis 6; ab 4.57 0 bis 7; Bit 8 ab 4.59, mit Bus 2 oder 3, fragt nach [decodierten Frames](#decodierte-frames-rx_frame-und-rx_fraw-ab-459) |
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

## Decodierte Frames (RX_FRAME und RX_FRAW, ab 4.59)

`RX_DATA` trägt Bytes, und ein schneller Bus sendet mehr davon, als das Panel
holt ([Raten](#raten)). Ab Protokoll 4.59 decodiert der IOmcu SUMD und CRSF
selbst, wenn OPEN oder REFORMAT danach fragt: Bit 8 von Register 3, `BUS`, mit
Bus 2 oder 3 im Low-Byte (`LINK_RX_BUS_FRAMES`, 0x0100). `RX_FRAME` (0x4E) hält
dann den neuesten Frame und die Zähler des Decoders, `RX_FRAW` (0x4F) die Bytes
des Frames (`shared/outputs/rx_frame_page.c`). Ein IOmcu, der sie bedient, meldet
`LINK_CAP_RX_FRAMES` (Bit 13). Die Boards 3 und 4 und das Debug-Image
`SENSE_TRACE` tun das nicht: sie lehnen die Pages mit `BAD_PAGE` ab und das Bit
mit `BUS`, wie eine Leitung auf jedem anderen Bus.

- `RX_CTL` liest `BUS` ohne das Bit, und `FLAGS` Bit 2 sagt, dass die Frames
  decodiert werden. `BYTES`, `BURSTS`, `PARITY`, `FRAMING` und `LOST` zählen wie
  auf jeder Leitung.
- Es wird kein Record abgelegt: `RX_DATA` liest 0, `BLOCKS` und `DROPPED` bleiben
  0. Die Bytes, die ein Stopp aus der Leitung holt, zählen in `BYTES` und sind
  nicht lesbar.
- Ohne das Bit verhalten sich `RX_CTL` und `RX_DATA` wie vor 4.59.
- `RX_PASS` läuft auf SUMD und ab 4.60 auf CRSF daneben, mit demselben Decoder:
  `ENABLE` 1 lässt die Zähler weiterlaufen, und die Durchleitung wartet weiter auf
  3 Frames, die danach begannen.

`RX_FRAME` liest, 32 Register:

| Reg | Name | Wert |
|---|---|---|
| 0, 1 | `FRAMES_LO`, `FRAMES_HI` | seit dem Öffnen der Leitung decodierte Kanal-Frames, 32 Bit; läuft über |
| 2 | `FLAGS` | Bit 0 `ON` die Leitung hört und wird decodiert, Bit 1 `HAVE` ein Frame kam, Bit 2 `FAILSAFE` und Bit 3 `FRAME_LOST` die Flags dieses Frames, Bit 4 `LINK` ein Funkbericht kam |
| 3 | `BUS_NCH` | Low-Byte der Bus, 0xFF für keinen; High-Byte die Kanäle, die der Frame trägt, 0 bis 32 |
| 4 | `RAW_LEN` | Bytes des Frames, 0 bis 72 |
| 5 | `AGE_MS` | ms vom letzten Byte des Frames bis zu der Zeit, bis zu der die Leitung gelesen ist; 65535 für keinen oder länger |
| 6 | `RESYNC` | auf der Suche nach einem Frame-Anfang verworfene Bytes |
| 7 | `BAD` | ganze Frames mit falscher CRC (Cyclic Redundancy Check) |
| 8 | `CUT` | Bytes mit Paritäts- oder Framing-Fehler und Verluste auf der Leitung; jeder beendet den laufenden Frame |
| 9 | `RSSI` | die Signalstärke aus dem Funkbericht, dBm, vorzeichenbehaftet |
| 10 | `LQ_SNR` | Low-Byte seine Verbindungsqualität, %; High-Byte sein Signal-Rausch-Abstand, dB, vorzeichenbehaftet |
| 11 | `LINK_AGE_MS` | dasselbe für den Funkbericht; 65535 für keinen oder länger |
| 12 bis 27 | `US` | die Kanäle 1 bis 16, us; 0 für einen Kanal, den der Frame nicht hat |
| 28 bis 31 | `RAW_TAIL` | die Bytes 64 bis 71 des Frames, Low-Byte zuerst |

`RX_FRAW` liest die Bytes 0 bis 63 des Frames, 32 Register, Low-Byte zuerst. Die
Zähler in den Registern 6 bis 8 bleiben bei 65535 stehen. Beide Pages sind nur
lesbar. Solange die Page frei ist oder die Leitung Records trägt, liest `BUS_NCH`
0x00FF, die beiden Alter 65535 und jedes andere Register 0.

Ein Lesen von `RX_FRAME`, das bei Register 0 beginnt, hält den neuesten Frame,
seine Bytes, seine Flags, seine Alter und die Zähler fest. Jedes andere Register
beider Pages liest daraus bis zum nächsten solchen Lesen; ein Frame, der zwischen
zwei Lesungen fertig wird, mischt sich also nicht hinein. Eine Anfrage, die das
Panel nach einer verlorenen Antwort wiederholt, wird aus der Kopie des Links
beantwortet und hält nichts Neues fest.

OPEN und REFORMAT löschen den Frame, die Zähler und das Festgehaltene. Nach einem
STOP bleiben der Frame und die Zähler lesbar, mit `ON` 0, bis OPEN, REFORMAT oder
CLOSE.

Ein Byte mit einem Fehler beendet den laufenden Frame, und der Decoder macht mit
dem nächsten Byte weiter. Der Rest dieses Frames wird dann nach einem Frame-Anfang
durchsucht: ein schlechtes Byte in einem CRSF-Frame von 26 Bytes erhöht `RESYNC`
um bis zu 25.

Die SUMD-Kanäle 17 bis 32 haben kein eigenes Register: `BUS_NCH` zählt sie, und
die Bytes des Frames tragen sie.

Das Panel setzt das Bit bei SUMD und CRSF, wenn der IOmcu Minor 59 oder neuer
meldet und `LINK_CAP_RX_FRAMES`, und bei keinem anderen Bus. Solange `FLAGS`
Bit 2 gesetzt ist, liest es die beiden Pages statt `RX_DATA`
(`rx_frame_link.c`):

- `RX_FRAME` höchstens alle 15ms (`RX_FRAME_POLL_MS`), Register 0 bis 27, oder
  alle 32, solange die Frames länger als 64 Bytes sind: 9 oder 10 CAN-Frames.
- `RX_FRAW` höchstens alle 100ms (`RX_FRAME_RAW_MS`), direkt nach einem Lesen von
  `RX_FRAME`, so viele Register, wie die Bytes des Frames füllen: 5 bis 10
  CAN-Frames. Ein Stopp, der während des Lesens von `RX_FRAME` ankam, lässt es
  aus.

Der Bildschirm zeigt den neuesten Frame. Die Frames zwischen zwei Lesevorgängen
zählt `FRAMES`, sie sind kein Verlust. Ein Lesen ohne Antwort kostet einen
Durchgang. Eine Leitung, die schon im anderen Modus läuft, etwa nach einer
Verbindung, die wiederkam, wird neu formatiert.

## Bus-Empfänger auf den PWM-Ausgängen (RX_PASS)

Ab Protokoll 4.55 decodiert `RX_PASS` (0x4B) die Bytes der Leitung, die `RX_CTL`
hält, und treibt PWM-Ausgänge aus den Kanälen des Empfängers. Die Boards 1 und 2
bedienen die Page (`shared/outputs/rx_pass.c`, Anbindung in
`firmware/iomcu/src/iomcu_rx.c`); die Boards 3 und 4, ein IOmcu vor 4.55 und
das Debug-Image `SENSE_TRACE`, dessen RAM den Trace-Ring hält, lehnen sie mit
`BAD_PAGE` ab. Der IOmcu decodiert S.BUS, SUMD, ab 4.58 PPM und ab 4.60 CRSF; ein
`ENABLE` 1 auf einem anderen Bus wird abgewiesen. Ein Decoder nimmt die Bytes der Leitung
(`shared/outputs/rx_frames.c`), jedes Byte einmal, und gibt `RX_PASS` die
vollständigen und die verworfenen Frames; er läuft, solange `ENABLE` 1 ist. Die
Leitung muss offen sein (`RX_CTL` in `RUN`), bevor `ENABLE` geschrieben wird.
Nichts bleibt über einen Neustart erhalten.

Jedes Byte, das die Leitung empfängt, geht im Durchlauf der Hauptschleife, der
es abholt, an den Decoder, vor dem Schritt der Bank. Ein vollständiger Frame
setzt die zugeordneten Kanäle in diesem Durchlauf. Das Panel liegt nicht im
Weg: `RX_DATA` trägt dieselben Bytes unverändert zum RECEIVER-Screen.

| Schritt | Zeit |
|---|---|
| letztes Byte des Frames bis zum Befehl an die Bank | 0 bis 1ms, im Mittel 0,5ms (die Schleife läuft mit 1000Hz) |
| erstes Byte bis zum Beginn des Pulses, S.BUS, PWM mit 333Hz | im Mittel 5,0ms, höchstens 7,0ms |
| erstes Byte bis zum Beginn des Pulses, SUMD mit 16 Kanälen, PWM mit 333Hz | im Mittel 5,2ms, höchstens 7,2ms |
| erstes Byte bis zum Beginn des Pulses, CRSF, PWM mit 333Hz | im Mittel 2,6ms, höchstens 4,6ms |
| PWM mit 50Hz | 8,5ms zum Mittel und 17ms zum Höchstwert addieren |

Die Zeiten sind aus der Schleifenperiode, der Frame-Zeit auf der Leitung (3,0ms
bei S.BUS, 3,2ms bei SUMD, 0,6ms bei CRSF) und dem Überlauf des PWM-Slice berechnet; sie sind
nicht gemessen. Die Durchlaufzeit der Schleife bei offener Leitung ist nicht
gemessen.

### Die Zuordnung

`MAP` hat ein Register für jeden der Bank-Kanäle 1 bis 16, die Kanäle von
`CHANNELS` und `CHANNELS_HI`. Bit 0 bis 7 tragen den Empfängerkanal, 1 bis 16,
oder 0, um den Bank-Kanal der Bench zu überlassen. Bit 8 kehrt ihn um. Zwei
Bank-Kanäle dürfen einen Empfängerkanal nennen.

Der Wert ist der Puls des Empfängers über 1000us bis 2000us als Kommando 0 bis
1000, begrenzt. Endpunkte, Slew und Rolle der Bank wirken dann wie bei jedem
Kommando: mit den Standard-Endpunkten 1000us bis 2000us ist der Puls gleich dem
Puls des Empfängers auf 1us, und mit Endpunkten von 760us bis 860us wird
derselbe Bereich darauf abgebildet. Der IOmcu liest S.BUS in der Skala, die `ENABLE` nennt ([Die S.BUS-Skala](#die-sbus-skala)): FUTABA als Vorgabe (1024 ist 1500us, 0,625us je Zähler: 224 bis 1824 sind
1000us bis 2000us); bei SUMD ist es das Kanalwort durch 8; bei CRSF sind 992 gleich 1500us, 0,625us je Zähler: 192 bis 1792 sind 1000us bis 2000us, und die 172 bis 1811, die ein Sender an seinen Enden sendet, 988us bis 2012us, werden darauf begrenzt. Umkehren heißt Kommando 1000 minus Wert.

Ein Bank-Kanal kann nur zugeordnet werden, wenn seine Rolle surface ist und
kein Slot ihn als DShot, bidirektionales DShot oder PPM ausgibt; ein Kanal, den
kein Slot ausgibt, wird angenommen. Ein zugeordneter Kanal, der zum Throttle
oder zum ESC- oder PPM-Ausgang wird, geht im nächsten Durchlauf zurück an die
Bench, in seine Ruhelage, und `FLAGS` Bit 1 wird gesetzt. Ein zugeordneter Kanal
nimmt, solange der Durchlauf läuft, kein Kommando von `CHANNELS`, vom
SERVO-Sweep, vom SERVO-`HOLD` oder von der Throttle-Steuerung an; ein Schreiben
auf diese Pages wird angenommen und ändert für ihn nichts. Ein Kanal, der in die
Zuordnung kommt, beginnt in der Ruhelage. Ein Kanal, dessen `MAP`-Eintrag sich
ändert, trägt keinen Puls und kein Kommando, bis der nächste gute Frame seinen
Wert liefert; `PULSING` zeigt das.

### Zustände

| Zustand | Nummer | Auslöser | Zugeordnete Ausgänge |
|---|---|---|---|
| `OFF` | 0 | `ENABLE` 0 | die der Bench |
| `WAIT` | 1 | eingeschaltet, weniger als 3 gute Frames hintereinander | kein Puls |
| `LIVE` | 2 | gute Frames | folgen dem Frame |
| `HOLD` | 3 | das Frame-lost-Flag oder ein Frame, der wegen falschem Footer oder CRC, Paritäts- oder Framing-Fehler oder Verlust auf der Leitung verworfen wurde (bei PPM: ein Glitch, eine verpasste Flanke, ein Slot außerhalb des Bereichs, eine Kanalzahl, die der Lock nicht hält, oder ein Verlust) | der letzte Wert |
| `FAILSAFE` | 4 | der Frame trägt das Failsafe-Flag (S.BUS Bit 3, SUMD Status 0x81); nie bei PPM und CRSF, die kein Flag haben | sofort kein Puls |
| `SILENT` | 5 | kein guter Frame innerhalb des Timeouts des Busses, 100ms bei S.BUS, SUMD und PPM, 250ms bei CRSF, zu der Zeit, bis zu der die Leitung gelesen ist, oder innerhalb des doppelten Timeouts nach der Uhr ([Bytes in Blöcken](#bytes-in-blöcken)) | kein Puls |

Ein Kanal ohne Puls wird nicht getrieben: sein Slot gibt keine Flanke aus. Der
Zustand läuft, während die Bank SAFE ist, und der Puls kommt mit dem ARM, bei
einem Kanal ohne Slew innerhalb eines Durchlaufs. Kein Zustand rührt den ARM an.

- `WAIT`, `FAILSAFE` und `SILENT` kehren nach 3 guten Frames hintereinander ohne
  Failsafe-Flag zu `LIVE` zurück, bei S.BUS nach 21ms bis 42ms (ein gewählter
  Wert, nicht aus einer Spezifikation), ohne neuen ARM. Ein Frame mit Failsafe-
  oder Frame-lost-Flag oder ein verworfener Frame setzt die Zählung zurück.
  Frames zählen nur dann als hintereinander, wenn jeder innerhalb des
  Stille-Timeouts (100ms bei S.BUS, SUMD und PPM, 250ms bei CRSF) nach dem davor kommt: eine Lücke
  dieser Länge setzt die Zählung in jedem Zustand zurück. Ein Frame, der den
  Timeout oder länger nach seinem Ende gelesen wird, zählt nicht: Die Leitung kann
  seitdem tot sein.
  `HOLD` kehrt mit einem guten Frame zu `LIVE` zurück.
- `HOLD` hält die Kanäle am Leben, sodass der Kommando-Timeout der Bank sie
  nicht in die Ruhelage nimmt, bis der Stille-Timeout es beendet.
- Stille unter dem Timeout lässt Zustand und Wert, wie sie sind. `FAILSAFE`
  zählt seinen Timeout ab dem letzten Frame jeder Art: ein Empfänger, der
  Failsafe-Frames sendet, bleibt in `FAILSAFE`, und einer, der aufhört, ist nach
  dem Timeout plus der Zeit, das Wartende zu lesen, `SILENT`, spätestens nach dem
  doppelten Timeout plus einem Durchlauf.
- Ein Frame, den der Bus mit weniger Kanälen liefert, als die Zuordnung nennt
  (SUMD mit 6 Kanälen, Zuordnung bis 8): dieser Ausgang trägt keinen Puls, und
  `FLAGS` Bit 0 wird gesetzt; die anderen Ausgänge folgen.
- Ein Frame, den der Decoder fertigstellt, während ein Stopp die Leitung
  leert, wird ihm nicht gegeben.

### Was ihn stoppt

Ein STOP, ein ABORT, ein CLOSE, eine Stopp-Flanke, ein verlorener Heartbeat und
ein 200ms stiller Link parken oder schließen die Leitung (oben). In dem
Durchlauf, der es sieht, wird `ENABLE` zu 0, `FLAGS` Bit 2 gesetzt, und jeder
zugeordnete Kanal geht in die Ruhelage seiner Rolle. Die Durchleitung bleibt
aus, wenn die Leitung zurückkehrt: der Weg zurück ist ein Schreiben von
`ENABLE` 1 bei wieder offener Leitung. Ein Schreiben von `RX_CTL`, das die
Leitung parkt, wirkt in seinem eigenen Frame.

Ein `RX_CTL` OPEN, CLOSE oder REFORMAT, das die Page ausführt, ändert die Quelle der
Leitung, so dass der laufende Decoder nicht der richtige ist: in
dem Frame, der es trägt, wird `ENABLE` zu 0, `FLAGS` Bit 3 gesetzt, die
zugeordneten Kanäle gehen in die Ruhelage ihrer Rolle, und der Decoder wird
verworfen. Eine abgelehnte Operation (die Page antwortet mit einem Grund), ein noch einmal gesendeter Frame und jede andere Operation ändern nichts.
Das Panel zeigt den Grund, und der Nutzer tippt noch einmal auf EIN, was den
Decoder des Busses startet, den die Leitung trägt.

`ENABLE` 0 wirkt jederzeit, im Frame, der es trägt. `ENABLE` 1 und jede Änderung
von `MAP` werden nur angenommen, solange die Bank SAFE ist, mit keiner Rolle
armed: bei ARMED werden sie mit `BUSY` abgewiesen. Ein Schreiben der Register,
wie sie stehen, wird angenommen.

Die Empfängerleitung bleibt ein Eingang. Ein Failsafe des Empfängers, ein
verlorener Frame und eine stille Leitung sind Zustände dieser Page; keiner ist
ein Fehler der Bench, und keiner schaltet für die Bench einen Ausgang ab. Die
Link Quality von CRSF wird nicht beurteilt. Ein Bus-Eingang auf S.BUS-Ausgang über
die Zuordnung gehört nicht dazu.

### Die S.BUS-Skala

Ab Protokoll 4.56 trägt `ENABLE` die Skala, die den Zählwert des Empfängers in
einen Puls verwandelt: Bit 0 ist EIN, Bit 1 bis 2 sind ein `sbus_scale_t` (0
FUTABA, 1 FRSKY, 2 RADIOLINK; [Empfänger: Skala](Receivers-de.md#skala)).
`ENABLE` liest sich zurück, wie es geschrieben wurde, solange die
Durchleitung läuft (1, 3 oder 5), und 0, solange sie aus ist; das Panel
vergleicht so, was läuft, mit dem, was es verlangt hat.

- `BAD_VALUE`, ohne etwas zu ändern: eine Skala von 3, eine Skala bei
  gelöschtem EIN, eine andere Skala als 0 auf einem anderen Bus als S.BUS, ein Bit über Bit 2.
- Die Skala wird bei `ENABLE` 1 gelesen. Ein Schreiben von `ENABLE` 1 mit einer
  anderen Skala als der laufenden ist ein erneutes EIN: der Decoder beginnt
  frisch in `WAIT`, `FRAMES` und `BAD` lesen 0, kein zugeordneter Ausgang trägt
  einen Puls vor 3 guten Frames in der neuen Skala, und die Bank muss SAFE sein
  (sonst `BUSY`, die alte Skala und ihre Pulse bleiben). Dieselbe Skala noch
  einmal geschrieben ändert nichts.
- Ein Frame, der in der alten Skala gezählt wurde, wird nie in der neuen
  gelesen: der Decoder, der ihn las, ist mit dem Schreiben weg.
- Ein IOmcu vor 4.56 weist `ENABLE` über 1 mit `BAD_VALUE` ab und decodiert
  FUTABA.

### PPM auf den PWM-Ausgängen (ab 4.58)

Ab Protokoll 4.58 decodiert `RX_PASS` den Bus 7. Der IOmcu lässt
[`protocols/ppmin`](../protocols/ppmin/README.md) auf den Flanken des Pins laufen,
je 2 Bytes ([Der PPM-Bus](#der-ppm-bus-bus-7-ab-457)), in dem Durchlauf, der sie
nimmt; ein Frame befiehlt in diesem Durchlauf die zugeordneten Kanäle. Die
Breite eines Slots in us ist der Puls des Empfängers und wird wie bei SUMD
abgebildet: 1000us bis 2000us als Kommando 0 bis 1000, begrenzt. Es gibt keine
Skala: `ENABLE` über 1 wird mit `BAD_VALUE` abgewiesen. `BUS` liest 7, solange es
läuft.

| Zustandsregel | PPM |
|---|---|
| `WAIT` | 2 Frames mit derselben Kanalzahl sperren die Zahl, danach folgen 3 gute Frames: 5 vollständige Frames, 90ms bei Frames von 18ms und 200ms bei 40ms, gezählt ab dem Sync-Slot, der den ersten beginnt. Vorher kein Puls. |
| `HOLD` | ein Frame, den der Decoder verwirft: ein Abstand unter 20us, eine verpasste Flanke, ein Slot unter 700us oder über 2300us (auch ein Slot von 2301us bis 2699us), eine Kanalzahl, die der Lock nicht hält, ein Record, den die Leitung verloren hat. Der letzte Wert bleibt; ein guter Frame beendet es. |
| `FAILSAFE` | wird nie erreicht: PPM hat kein Failsafe-Flag. |
| `SILENT` | kein guter Frame seit 100ms, solange Bytes warten bis zu 200ms plus ein Durchlauf: kein Puls; 3 gute Frames hintereinander beenden es. |
| Kanal hinter der Zahl | kein Puls, `FLAGS` Bit 0, wie bei SUMD. |

Ein Frame, den der Decoder verwirft, gibt keinen Puls: die Werte eines Frames
erreichen die Bank erst, wenn der Frame vollständig ist und jede Regel des
Decoders besteht. Der Lock hält die Kanalzahl des letzten angenommenen Frames;
eine andere Zahl wird verworfen, und 3 Frames hintereinander mit derselben neuen
Zahl verschieben den Lock, wobei die ersten 2 verworfen werden. `BAD` zählt
jedes Ereignis, das den laufenden Frame verwirft; ein Frame, den 2 Fehler
zerschneiden (ein Slot außerhalb des Bereichs und danach ein Glitch), zählt
also zweimal. Der Slot von Kanal 1 ist bekannt, wenn der Frame endet, an der
Flanke, die die Marke des Sync-Slots schließt: sein Puls folgt dem Slot um einen
Frame (18ms bis 40ms), dazu 0 bis 1ms für den Durchlauf und bis zu 3ms für die
PWM-Periode bei 333Hz, zusammen 22ms bis 44ms (berechnet, nicht gemessen).

Ein Empfänger, der in seinem Failsafe weiter Positionen sendet, wird verfolgt:
die Ausgänge nehmen, was er sendet, und vom Empfänger kommt kein Stopp. Stelle
den Empfänger so ein, dass er im Failsafe keine Pulse sendet; der Zustand ist
dann 100ms nach dem letzten guten Frame `SILENT`, plus die Zeit, das Wartende zu
lesen, und nie später als 200ms plus ein Durchlauf, und der Puls endet.

Die Decodierung nimmt die Flanken aus dem Ring der Leitung in demselben
Durchlauf, der sie für das Panel liest, und hängt nicht von den Blöcken des
Panels ab. Ein Strom, der mehr als die 4 Blöcke je Durchlauf braucht, die das
Panel liest ([Raten](#raten)), verwirft Records von `RX_DATA` und lässt, was
`RX_PASS` decodiert, unverändert.
Ein Verlust, den die Leitung meldet (der Ring wurde rundum beschrieben),
verwirft den laufenden Frame und zählt in `BAD`.

### CRSF auf den PWM-Ausgängen (ab 4.60)

Ab Protokoll 4.60 decodiert `RX_PASS` den Bus 3 mit dem Decoder von `RX_FRAME`
([`protocols/crsf`](../protocols/crsf/README.md)). Die Kanäle 1 bis 16 eines Frames
vom Typ 0x16 befehlen die zugeordneten Kanäle. Es gibt keine Skala: `ENABLE` über
1 wird mit `BAD_VALUE` abgewiesen. `BUS` liest 3, solange es läuft.

| Zustandsregel | CRSF |
|---|---|
| `WAIT` | 3 gute Kanalframes: 60ms bei 50Hz, 6ms bei 500Hz. |
| `HOLD` | ein Frame jedes Typs mit falscher CRC, ein Framing-Fehler oder ein Verlust auf der Leitung. Der letzte Wert bleibt; ein guter Kanalframe beendet es. |
| `FAILSAFE` | wird nie erreicht: CRSF hat kein Failsafe-Flag. |
| `SILENT` | kein guter Kanalframe seit 250ms, solange Bytes warten bis zu 500ms plus ein Durchlauf: kein Puls; 3 gute Frames hintereinander beenden es. Ein Empfänger, der Linkberichte und keine Kanäle sendet, ist still. |

- Nur Typ 0x16 zählt als Frame. Der Linkbericht (Typ 0x14) und jeder andere Typ
  mit richtiger CRC ändern nichts.
- Bei 4Hz, der langsamsten Rate der Spezifikation, liegen die Frames 250ms
  auseinander: die Zählung der guten Frames erreicht nie 3, und es kommt kein Puls.
  Ab 5Hz kommt er.
- Ein CRSF-Frame endet allein durch seine Länge. Nach einem falschen Längenbyte kann
  der Decoder bis zu 63 Bytes halten, darunter 2 ganze Frames. Kam 5ms lang kein Byte
  (`RX_FRAMES_IDLE_MS`), geht ein ganzer Frame darunter hinaus, und der Rest wird
  verworfen. Ein Frame zählt ab der Ankunft seines eigenen letzten Bytes, was immer
  ihn freigab; er verlängert also keinen Puls und zählt nicht nach einer Stille. Die
  5ms gehen nach den Zeiten der Bytes: ein Stillstand der Hauptschleife ist keine
  ruhende Leitung.
- Einem Empfänger, der im Failsafe Kanäle sendet, folgen die Ausgänge, wie bei PPM.
  Stelle ihn so ein, dass er sie einstellt ([CRSF](Receivers-de.md#crsf)).
- Das Panel öffnet die Leitung mit Bit 8 von `BUS`, `RX_FRAME` bedient also den
  Bildschirm neben der Durchleitung. Die Grenze von 64 Bytes je Durchlauf gilt für
  beide zusammen.

### Das Ende im Panel

Das Panel hält die Leitung und die Zuordnung für die Durchleitung; der
RECEIVER-Bildschirm und der OUTPUTS-Bildschirm melden nur, was der Nutzer antippt.
(`shared/bench/rx_pass_link.c`, Anbindung in `firmware/panel/main/panel_rx.c`.)

- EIN fragt die Durchleitung auf einem Port und einem Bus an. Das Panel öffnet
  die Leitung (`RX_CTL`) auf diesem Port und Bus, auch bei geschlossenem
  RECEIVER-Bildschirm, schreibt die Zuordnung und schreibt `ENABLE` 1, sobald
  `RX_CTL` auf diesem Port und Bus `RUN` liest und der Prüfstand SAFE ist. Die
  Anfrage endet, wenn die Leitung 3000ms nach EIN nicht `RUN` ist. Bei einem
  IOmcu ab 4.56 trägt `ENABLE` für eine S.BUS-Anfrage die auf RECEIVER gezeigte
  Skala (`sbus_in_scale`), für jeden anderen Bus 0.
- Die Zuordnung geht in Frames zu 4 Registern (ein Link-Frame) zum IOmcu, nur
  die Frames, die sich vom `MAP` des IOmcu unterscheiden, nur solange der
  Prüfstand SAFE ist, auch bei ausgeschalteter Durchleitung. Einen Frame, den
  der IOmcu mit `BUSY` beantwortet, sendet das Panel nach 1000ms erneut. Ein
  Frame mit der Antwort `BAD_VALUE` wird nicht erneut gesendet, bis sich die
  Zuordnung ändert oder die Ausgänge neu belegt werden, und ein EIN auf dieser Zuordnung
  endet sofort.
- `MAP` zählt Bankkanäle, und die Belegung der Ausgänge zählt sie. Ab einem Schreiben
  der Belegung sendet das Panel keinen Frame der Zuordnung und kein `ENABLE` 1 und nimmt
  kein ARM der Durchleitung an, bis es die Ausgänge zurückgelesen und jeden Eintrag mit
  seinem Ausgang verschoben hat. Ein EIN, das darauf wartet, endet nach 3000ms mit `AUSGÄNGE UNGELESEN: PRÜFE CAN`. `ENABLE`
  bleibt 1 über eine neue Belegung, die der IOmcu nur bei SAFE annimmt.
- Die `RX_PASS`-Register 0 bis 25 werden alle 100ms gelesen, solange die Anfrage
  steht oder `ENABLE` 1 liest, sonst alle 500ms. Nach 3 Austauschen ohne
  Antwort in Folge gilt die Seite als unbekannt und wird alle 100ms versucht.
- Die Pulse in der Liste der gesteuerten Ausgänge auf ROHDATEN kommen vom
  Decoder des Panels, der dieselbe Leitung über `RX_DATA` liest. Das Panel
  berechnet jeden wie der IOmcu und mit demselben Code: der Empfängerkanal, den
  die `MAP` des IOmcu nennt, `rx_pass_command()` für Begrenzung und Umkehrung
  und `out_pulse_of()` für die Grenzen des Ausgangs. Solange die Liste gezeigt
  wird und `ENABLE` 1 liest, liest das Panel die Grenzen aus `CHAN_CFG`
  (Ausgänge 1 bis 8) und `CHAN_CFG_HI` (9 bis 16), jede Page nur, solange einer
  ihrer Ausgänge gespeist wird: sofort, sofort nach einem Wechsel zwischen SAFE
  und ARMED (ein ARM schreibt die Grenzen des Servoprofils, bevor es wirkt),
  und alle 500ms. Steht in einem Paar die höhere Grenze zuerst, nimmt das Panel
  es wie der IOmcu, von der niedrigeren zur höheren. Eine Page ist eine Lesung
  von 32 Registern, 10 CAN-Frames (Controller Area Network), 1,55ms. Ein Puls steht nur im Zustand `LIVE` bei
  SERVO EIN von RECEIVER aus; was die Liste sonst zeigt, steht in
  [Empfänger auf PWM-Ausgängen](Receivers-de.md#empfänger-auf-pwm-ausgängen).
- AUS schreibt `ENABLE` 0 als erste Übertragung des nächsten 5ms-Durchlaufs des
  Control-Tasks, gleich nach dem Arming-Dienst und vor den Statuslesungen der
  Leitung und jeder Übertragung einer anderen Page, in jedem
  Prüfstandszustand. Der eigene Stopp des Panels schuldet dasselbe Schreiben, ebenso das Ende
  einer Anfrage, die `ENABLE` 1 gesendet hat. Der zwischengespeicherte Status
  entscheidet nicht: nach 3 unbeantworteten Übertragungen in Folge gilt die
  Page als unbekannt, und unbekannt heißt, sie kann an sein. Ein
  unbeantwortetes `ENABLE` 0 wird in jedem Durchlauf erneut gesendet, bis ein
  Schreiben bestätigt wird oder eine Lesung 0 sagt.
- Ein EIN, das keinen Link oder einen IOmcu ohne die Page findet (vor 4.55
  oder ohne `LINK_CAP_RECEIVER`), wird sofort abgelehnt: keine Anfrage bleibt
  stehen, die Leitung wird dafür nicht gehalten, der Grund ist `RXP_R_LINK`
  oder `RXP_R_NO_PAGE`.
- Ein EIN ist eine einzige Anfrage des Benutzers an das Leitungsmodul: es gibt
  ein Token, das die Leitung öffnet, oder eine von einem Stopp auf demselben
  Port und Bus geparkte Leitung mit REFORMAT wieder öffnet, sodass der
  PROG-Pin gehalten bleibt und die PWM des Ports kein Fenster bekommt. Das
  Panel schließt und öffnet für ein EIN nichts auf eigene Rechnung.
- Ein EIN merkt sich den Zählerstand der Stopps des Panels, unter dem es
  angenommen wurde. Ein danach gezählter Stopp, wo immer der Steuertask ihn
  zwischen zwei Durchläufen nimmt, beendet das EIN mit `RXP_R_STOP`, bevor das
  nächste `ENABLE` 1 entschieden wird und noch einmal, bevor es gesendet wird,
  und nimmt die Anfrage des EIN an die Leitung zurück; das `ENABLE` 0 wird wie
  bei jedem Ende einer Anfrage geschuldet. Ein nach dem Stopp angenommenes EIN
  läuft. Ohne Zähler der Stopps wird ein EIN mit `RXP_R_REFUSED` abgelehnt und
  kein `ENABLE` 1 geschrieben.
- Die Anfrage endet, und `ENABLE` wird nicht erneut geschrieben, wenn: der
  IOmcu sie abgeschnitten hat (`ENABLE` liest 0, nachdem es 1 las), `ENABLE` 1
  mit `BUSY` oder `BAD_VALUE` beantwortet wird, der eigene Stopp des Panels
  kommt, der Link ausfällt oder der IOmcu `BAD_PAGE` antwortet. Der Weg zurück
  ist ein neues EIN.
- Ein Panel an einem IOmcu vor 4.55 oder ohne `LINK_CAP_RECEIVER` sendet nichts
  an die Seite.
- Ein EIN auf Bus 7 bei einem IOmcu mit der Page und einer Minor unter 58 wird
  sofort abgelehnt, wie ein EIN ohne Page: keine Anfrage steht, die Leitung wird
  dafür nicht gehalten, nichts geht an den IOmcu, und der Grund ist
  `RXP_R_PPM_OLD` (`PPM AB 4.58: AKTUALISIERE IOMCU`; der Tipp auf DURCHLEITUNG
  antwortet `Dieser IOmcu leitet PPM nicht: Aktualisiere ihn (4.58).`). S.BUS und SUMD
  am selben IOmcu werden wie zuvor angefragt.
- Ein EIN auf CRSF bei einem IOmcu mit der Page und einer Minor unter 60 wird
  ebenso abgelehnt, mit dem Grund `RXP_R_CRSF_OLD` (`CRSF AB 4.60: AKTUALISIERE IHN`; der Tipp antwortet `Dieser IOmcu leitet CRSF nicht: Aktualisiere ihn (4.60).`).
- Ein EIN nennt den Bus, den der Bildschirm gewählt hat, bei AUTO den Bus, den die Suche
  gefunden hat. Bei AUTO ohne Fund wird es mit dem Grund `RXP_R_NO_BUS` abgelehnt
  (`AUTO FAND NICHTS: WÄHLE BUS`). Solange die Anfrage steht, steht die Suche auf ihrem
  Fund still (`rx_auto_pass_on()`); das Ende der Anfrage lässt die Leitung also, wie sie
  ist.
- Ein Tipp auf DURCHLEITUNG, den der Bildschirm ablehnt (SERVO oder MOTOR EIN,
  ein Bus, den der IOmcu nicht decodiert, PPM bei einem IOmcu vor 4.58, CRSF bei einem vor 4.60, AUTO
  ohne gefundenen Bus), wird
  zusätzlich als EIN gesendet, und das Link-Modul beendet es im selben Durchlauf
  mit dem Grund `RXP_R_ARMED`, `RXP_R_REFUSED`, `RXP_R_PPM_OLD`, `RXP_R_CRSF_OLD` oder `RXP_R_NO_BUS`: keine
  Anfrage steht, keine Leitung wird gehalten, nichts geht an den IOmcu, und die
  Fußleiste nennt den Grund. Ein solches EIN ändert nichts an einer
  Durchleitung, die schon läuft: ihre Anfrage, ihre Leitung und die Annahme des
  Panels, der IOmcu könne Ausgänge speisen, bleiben, und AUS, STOP und ein
  Abbruch beenden sie wie üblich mit `ENABLE` 0. Eine Änderung der Konfiguration der Leitung unter
  einer laufenden Durchleitung beendet sie mit `RXP_R_BUS` (`LEITUNG GEÄNDERT:
  NEU TIPPEN`).
- Ein EIN, für das `ENABLE` nicht 1 liest, endet mit `RXP_R_CLEAR` (`NICHT
  ÜBERNOMMEN: NEU TIPPEN`), bevor das Panel CLEAR schreibt, bei jeder Stelle,
  die es schreibt. Der IOmcu weist die Leitung in seinem Failsafe ab; das EIN
  wartet bis zu 3000ms auf die Leitung und ginge nach dem CLEAR hinaus, ohne
  dass jemand es verlangt (`test_start_clear`).
- Das Panel sendet an einen IOmcu vor 4.56 kein Skalabit: `ENABLE` ist 1, und
  der IOmcu decodiert FUTABA. Solange `sbus_in_scale` nicht FUTABA ist, sagt die
  Fußzeile von RECEIVER `NUR FUTABA: AKTUALISIERE IOMCU` statt der Leerlaufzeile
  und solange die Durchleitung läuft.
- Die Skala gehört zur Anfrage. Eine Änderung von `sbus_in_scale` nach EIN
  beendet die Anfrage bei einem IOmcu ab 4.56 im selben Durchlauf mit dem Grund
  `RXP_R_SCALE` (`SKALA GEÄNDERT: NEU TIPPEN`), bevor ein `ENABLE` 1 dieser
  Anfrage gesendet wird, und `ENABLE` 0 geht im nächsten Durchlauf zuerst, wie
  bei jedem Ende einer Anfrage; ARM der Ausgänge der Durchleitung wird ab diesem
  Aufruf abgelehnt. Eine Statuslesung, die `ENABLE` an mit einer anderen Skala
  als der Anfrage zeigt, beendet sie ebenso. Zwischen der Änderung der Einstellung
  und dem Eintreffen von `ENABLE` 0 beim IOmcu decodiert er noch die Skala, die
  EIN genommen hat: ein Durchlauf des Control-Tasks (5ms) plus ein
  Link-Austausch; kein Ausgang wird je in einer Skala befohlen, die das Panel
  nicht verlangt hat. Der Weg zurück ist ein neues EIN mit der dann gehaltenen
  Skala.

### Register

`RX_PASS` hat 26 Register, gelesen in einem Fenster. Die Pulse des Empfängers
stehen nicht darauf: das Panel decodiert dieselbe Leitung.

| Reg | Name | Wert |
|---|---|---|
| 0 | `STATE` | der Zustand oben |
| 1 | `FLAGS` | Bit 0 ein zugeordneter Kanal fehlt im Frame, Bit 1 ein zugeordneter Kanal ging zurück an die Bench, Bit 2 die Leitung stoppte und `ENABLE` ging auf 0, Bit 3 die Konfiguration der Leitung änderte sich (OPEN, CLOSE, REFORMAT) und `ENABLE` ging auf 0; Bit 1 bis 3 bleiben, bis sich `ENABLE` ändert |
| 2 | `BUS` | der decodierte Bus: S.BUS ist 0, SUMD ist 2, CRSF ist 3 (ab 4.60) und PPM ist 7 (ab 4.58); 255 bei aus |
| 3 | `FRAMES` | gute Frames seit `ENABLE`, modulo 65536 |
| 4 | `BAD` | verworfene Frames seit `ENABLE`; bei PPM auch die Ereignisse, die den laufenden Frame verwerfen; hält bei 65535 an |
| 5 | `AGE_MS` | ms seit dem letzten guten Frame; 65535 für keinen oder für 65535ms und mehr |
| 6 | `NCH` | Kanäle im neuesten guten Frame |
| 7 | `FED` | Bit k: Bank-Kanal k+1 ist zugeordnet |
| 8 | `PULSING` | Bit k: Bank-Kanal k+1 ist zugeordnet und trägt den Wert des Empfängers |
| 9 | `ENABLE` | Bit 0 EIN, solange es läuft, Bit 1 bis 2 die S.BUS-Skala (ab 4.56); liest sich, wie geschrieben; beschreibbar |
| 10 bis 25 | `MAP` | Bank-Kanäle 1 bis 16; beschreibbar |

Ein Schreiben muss in den Registern 9 bis 25 liegen. Ein Link-Frame trägt 4
Register ([Frames](Link-de.md#frames)), das Panel schreibt `MAP` also in 4
Frames und `ENABLE` in einem; jeder Frame wird ganz oder gar nicht angenommen,
und die Einträge eines angenommenen Frames gelten zusammen. Ein Schreiben, das
Register 0 bis 8 berührt, wird mit `READ_ONLY` abgewiesen, eines hinter
Register 25 mit `BAD_RANGE`.
`BAD_VALUE`: `ENABLE` über Bit 2 (0x0007), eine Skala von 3, eine Skala bei
gelöschtem EIN, eine andere Skala als 0 auf einem anderen Bus als S.BUS, ein `MAP`-Register mit einem Bit außerhalb von
0x01FF, ein Empfängerkanal über 16, Umkehren ohne Kanal, ein Bank-Kanal, der
nicht zugeordnet werden kann, oder `ENABLE` 1 bei einer Leitung, die nicht in
`RUN` ist, oder auf einem Bus, den der IOmcu nicht decodiert. `BUSY`: siehe oben,
und eine andere Skala als die laufende.

### Nicht abgedeckt

Was an einem Empfänger und einem Servo lief, steht in
[Empfänger am Prüfstand](Receivers-de.md#empfänger-am-prüfstand); CRSF hält die
Host-Suite gegen Frames, die aus der Spezifikation gebaut sind, und gegen das
PIO-Modell der Leitung, an einem Empfänger ist es nicht gemessen. Die Bytes von EX Bus und iBUS
werden empfangen und auf dem IOmcu nicht decodiert; ihre Stille-Timeouts
(200ms, 100ms) stehen in der Bus-Tabelle und gelten, sobald ihre Decoder
dort laufen. Ein Empfänger, der Failsafe-Werte senden soll, wird auf
einem Bus ohne Failsafe-Flag so durchgereicht, wie er sie sendet.

## Älter und neuer

| Panel | IOmcu | Was geschieht |
|---|---|---|
| beliebig | 4.50 oder älter | beide Pages `BAD_PAGE`; `LINK_CAP_RECEIVER` wird nicht gemeldet |
| beliebig | Boards 3 und 4 | beide Pages `BAD_PAGE`; die Fähigkeit wird nicht gemeldet |
| 4.50 oder älter | 4.51 | es fasst die Pages nie an; nichts wird gehalten |
| beliebig | 4.54 oder älter | `RX_PASS` wird mit `BAD_PAGE` abgewiesen; `RX_CTL` und `RX_DATA` arbeiten |
| 4.54 oder älter | 4.55 | es fasst `RX_PASS` nie an; nichts wird zugeordnet |
| beliebig | 4.55 | `RX_PASS` arbeitet; `ENABLE` über 1 wird mit `BAD_VALUE` abgewiesen, die Skala ist also FUTABA |
| 4.55 oder älter | 4.56 | es schreibt `ENABLE` 1: die Skala ist FUTABA, wie zuvor |
| 4.56 oder neuer | 4.55 | es schreibt `ENABLE` 1 und kein Skalabit; RECEIVER sagt, der IOmcu decodiert nur FUTABA; bei einer anderen `sbus_in_scale` zeigt die Liste in ROHDATEN `--` für einen S.BUS-Ausgang, weil die Werte des Panels nicht die des IOmcu sind |
| beliebig | 4.56 oder älter | OPEN und REFORMAT mit Bus 7 werden mit dem Grund `BUS` abgelehnt |
| 4.56 oder älter | 4.57 | es schreibt Bus 7 nie; die Leitung läuft auf den Bussen 0 bis 6 |
| 4.57 oder neuer | 4.56 oder älter | es sendet kein OPEN und kein REFORMAT mit Bus 7; die Anfrage zeigt abgelehnt mit `BUS` |
| beliebig | 4.57 oder älter | `ENABLE` 1 mit der Leitung auf Bus 7 wird mit `BAD_VALUE` abgewiesen |
| 4.57 oder älter | 4.58 | es fragt in `RX_PASS` nie nach Bus 7; die Durchleitung läuft nur mit S.BUS und SUMD |
| 4.58 oder neuer | 4.57 oder älter | es fragt nichts für PPM; das EIN wird mit dem Grund `RXP_R_PPM_OLD` abgelehnt |
| 4.55 bis 4.58, ein Build, der nach den Registern 26 bis 41 von `RX_PASS` fragt | beliebig | sein Link-Modul sendet kein Fenster über 32 Register hinaus, die Anfrage verlässt das Panel also nie und die Liste auf ROHDATEN zeigt keinen Puls; Zustand, Zuordnung und `ENABLE` arbeiten |
| beliebig | 4.55 bis 4.58, ein Build, dessen `RX_PASS` 42 Register hat | die Register 0 bis 25 sind dieselben, und das Panel liest keine anderen |
| 4.58 oder älter | 4.59 | es setzt Bit 8 von `BUS` nie und liest weder `RX_FRAME` noch `RX_FRAW`; `RX_DATA` trägt jeden Bus, mit demselben Verlust bei den schnellen Raten |
| 4.59 oder neuer | 4.58 oder älter, oder das Image `SENSE_TRACE` | es setzt Bit 8 nicht und liest SUMD und CRSF über `RX_DATA`, mit demselben Verlust bei den schnellen Raten |
| beliebig | 4.58 oder älter, oder das Image `SENSE_TRACE` | Bit 8 von `BUS` wird mit `BUS` abgelehnt, `RX_FRAME` und `RX_FRAW` mit `BAD_PAGE`; `LINK_CAP_RX_FRAMES` wird nicht gemeldet |
| 4.59 oder älter | 4.60 | es fragt in `RX_PASS` nie nach CRSF; die Durchleitung läuft mit S.BUS, SUMD und PPM |
| 4.60 oder neuer | 4.59 oder älter | es fragt nichts für CRSF; das EIN wird mit dem Grund `RXP_R_CRSF_OLD` abgelehnt; RECEIVER zeigt CRSF wie zuvor |
| beliebig | 4.59 oder älter | `ENABLE` 1 mit der Leitung auf CRSF wird mit `BAD_VALUE` abgewiesen |
| 4.54 oder neuer | 4.51 bis 4.53 | es hält den IOmcu für einen ohne Empfänger-Pages (KEIN SIGNAL, keine Page); nichts wird geöffnet |

## Was nicht gemessen ist

Die Host-Suite lässt die PIO-Programme in einem Modell der State Machine laufen
(`test_rxu_pio`) und die Page gegen eine Fake-Leitung (`test_rx_port`). Nicht
gemessen: das Pull-Verhalten des Pads, die Durchlaufzeit der Hauptschleife bei
offener Leitung, die Strombegrenzung der PROG-5V-Versorgung für einen
Empfänger, der Leckstrom des Pull-ups in einen unversorgten Empfänger und der
DMA-Ring auf einem Chip.
