# Der Winkelknoten am Panel

<sub>[English](Nodes-angle.md) · **Deutsch**</sub>

Der Winkelknoten ist ein Waveshare ESP32-S3-Touch-LCD-1.85
([Die Bildschirme des runden Knotens](Nodes-round-de.md)) oder ein Waveshare
ESP32-C6-Touch-LCD-1.47 ([Der C6-1.47-Knoten](Nodes-c6147-de.md)) in der
Rolle ANGLE (Rolle 4), flach an ein Ruder geklemmt. Sein
Beschleunigungssensor QMI8658 misst die Schwerkraft im Bezugssystem der
Fläche; der Knoten sendet die Winkel um seine X- und Y-Achse in Schritten
von 0,01° alle 20ms in `RCNODE_T_ANG` (`protocols/rcnode`), mit q, der
Schwerkraft in der Ebene, in der jeder Winkel gelesen wird, und seinen
Flags. Gieren sendet er nicht: Eine Drehung um den Schwerkraftvektor
ändert ihn nicht. Die Winkel kommen mit dem Vorzeichen der Halterung des
Knotens an: Das Vorzeichen jedes Boards (`NC_ANG_SIGN`, +1 beim 1.85, -1
beim C6-1.47 in seinem Clip) wirkt im Knoten. Das Panel liest beide
Boards gleich und wendet nur das Knoten-Vorzeichen an.

| Punkt | Wert |
| --- | --- |
| Frames | alle 20ms, 50Hz; veraltet 300ms nach dem letzten |
| die eigene Anzeige des Knotens | Winkel und Weg mit jedem Frame neu gezeichnet, 50Hz; KEIN SENSOR 100ms nach dem letzten Frame; der Scharnier-Bereich (OK, STEIL, ZU STEIL bei 0,87g und 0,50g) wechselt erst 0,01g hinter seiner Schwelle, so behält ein q, das um eine pendelt, seinen Bereich und seine Zeilen |
| Winkel | um X und um Y, -180,00 bis 179,99°, Schritte von 0,01° |
| q | 1,00g bei waagerechter Achse; unter 0,50g markiert der Knoten die Achse als STEIL und liest um sie keinen Winkel |
| Kalibrierung | 6 Lagen auf dem eigenen Bildschirm des Knotens, jede 2s still gehalten: die Mittel ihrer 40ms-Blöcke je Achse höchstens 8mg auseinander ([KALIBRIEREN](Nodes-round-de.md#kalibrieren)); ohne sie liegt der Offset bei bis zu 100mg und die Skala bis zu 6% daneben |
| Messwerte | der FIFO des QMI8658, nur ganze 6-Byte-Messwerte: das Zählregister zählt Wörter zu 2 Byte; eine Zahl, die keine ganzen Messwerte ergibt, setzt den FIFO zurück; `ang raw` auf der Konsole des Knotens gibt die nächsten 20 Stapel aus ([Die Bench-Konsole](BenchConsole-de.md#die-rohwerte-des-winkelknotens-ang-raw)) |
| Rauschen | 0,034° rms bei q 1,00g, 0,069° bei 0,50g (gerechnet aus dem Datenblatt, nicht gemessen) |
| eine bewegte Fläche | der Winkel ist falsch, solange sie sich bewegt (r x α und r x ω² addieren sich zu g), und richtig, sobald sie steht; die Größe ist nicht gemessen |
| Aufwärmen | der Winkel driftet, während sich die Platine nach dem Einschalten erwärmt: 0.5° in den ersten 3min am Knoten des Eigentümers (etwa 9mg Offset); ZERO wartet, bis sich die Chiptemperatur um 0.2°C/min oder weniger ändert, höchstens 10min ([Das Aufwärmen](#das-aufwärmen)) |

SETUP > WIRELESS > WINKELKNOTEN bindet ihn, zeigt seine Winkel, seine
Zelle und seine Kalibrierung und nimmt seinen NULLPUNKT
([Bildschirme](Screens-de.md#wireless-der-winkelknoten)). Der Controller
des Panels ist `shared/ui/ang_node.c` auf der rcnode-Zentrale, die
Anbindung an die `blec`-Task `firmware/panel/main/panel_ang.c`.

Mit WINKELQUELLE NODE lesen Servotest, LIMIT RUN, RUDER, RUDER AUTO und
LIVE den Knoten als ihren Winkel
([Servoverfahren](Servo-de.md#der-winkelknoten-als-winkelquelle)): Jeder
Frame geht in ein eigenes IMU-Modell des Knotens (`shared/bench/imu.c`),
der Winkel um X als Rollen, um Y als Nicken, Gieren 0.0. Filter, Ruhezeit,
Rate und Veraltungszeit sind so der Code der BWT901CL mit den
Einstellungen des Knotens. Knoten-Achse wählt X oder Y; der Knoten hat
kein Z. Ein Chipfilter von 9,1Hz schwingt einen Sprung in etwa 52ms ein,
und ein Beschleunigungssensor zeigt kein Kriechen eines Fusionsfilters,
darum ist die Vorgabe der Knoten-Einschwingzeit 0,5s gegen 3,0s der IMU.
Ein Lauf, der den Knoten liest, endet nach 300ms ohne Frame mit
`NODE antwortet nicht` und bei einer zweiten Lücke innerhalb von 10s mit
`NODE 2x in 10s ausgefallen`; beides sind Fehler, die jeden Ausgang
abschalten. Die Verbindung des Knotens ist nicht authentifiziert
(`SECURITY.md`).

## Einstellungen und KALIBRIEREN von einer Zentrale

Eine Zentrale, zuerst die Android-App, setzt NODE AXIS, ARC SCALE und die
eigene LÄNGE des Knotens und führt das KALIBRIEREN mit 6 Lagen über die
Verbindung aus. Sie nutzt dazu die Operationen AXIS (0x0F), ARC (0x10),
OWNLEN (0x11) und CAL (0x12) und den Bericht `RCNODE_T_ANG_SET` (0x41,
32 Byte) auf STREAM. Die Byte-Belegung und die Schritte der Sitzung stehen
in [protocols/rcnode](https://github.com/subtilitas/rcbench/blob/main/protocols/rcnode/README.md).

| Punkt | Wert |
| --- | --- |
| Einstellungen | im NVS gespeichert wie im SETUP des Knotens; der Bildschirm des Knotens zeigt sie sofort |
| eine Lage | die Regel des Bildschirms: 2s still gehalten, die Mittel der 40ms-Blöcke innerhalb 8mg je Achse; neu begonnen bei einer Bewegung, bei 100ms ohne Messwerte und während der Knoten sich aufwärmt |
| eins zur Zeit | Bildschirm, Konsole und Zentrale sammeln allein; START wird abgelehnt, solange ein anderer sammelt, und KALIBRIEREN am Bildschirm sowie `ang cal` werden während einer Sitzung abgelehnt |
| der Bildschirm des Knotens | `FERNKALIBRIERUNG` in seinen Statuszeilen während einer Sitzung |
| der Bericht | sofort nach jedem dieser Schreibvorgänge, bei jeder Änderung, alle 200ms, solange eine Lage gesammelt wird |
| das Ende der Verbindung | bricht die Sitzung ab; die geltende Kalibrierung bleibt |

Das Panel nutzt diese Operationen noch nicht.

## Das Aufwärmen

Der Knoten nimmt seinen Winkel allein aus dem Beschleunigungssensor, und
dessen Offset wandert, während sich die Platine nach dem Einschalten
erwärmt. Der Knoten liest die Chiptemperatur des QMI8658 einmal pro
Sekunde (256 LSB/°C, QMI8658A Tabelle 21) und beurteilt daraus das
Aufwärmen (`nang_warm_add()` in `firmware/node/main/node_ang_policy.c`):

| Punkt | Wert |
| --- | --- |
| Rate | die Steigung nach kleinsten Quadraten über die Werte der letzten 120s, 1 Wert pro Sekunde |
| KALIBRIEREN | eine Lage wird nicht genommen, während sich der Knoten aufwärmt: sie beginnt neu, am Bildschirm (`AUFWÄRMEN` unter dem Balken) und von einer Zentrale (why 3) |
| WARMING | vom Einschalten, bis ein volles Fenster von 120s seit dem ersten Wert, mit 60 Werten oder mehr darin, 0.2°C/min oder weniger zeigt, steigend oder fallend |
| STABLE | 0.2°C/min oder weniger; erst über 0.3°C/min wieder WARMING |
| keine Temperatur | UNKNOWN: zählt wie WARMING |
| Obergrenze | WARMING oder UNKNOWN sperrt ZERO höchstens 10min (600s) am Stück; danach nimmt der Knoten ZERO wieder an, und STABLE folgt, sobald die Rate auf 0.2°C/min fällt |
| auf der Verbindung | `RCNODE_ANF_WARMING` (0x0040) in den Flags des Frames bei WARMING oder UNKNOWN, die Rate in Byte 18 in Schritten von 0.1°C/min |

Bei 120s zeigt ein einzelner Sprung von 0.25°C im Fenster höchstens
0.19°C/min, unter der Schwelle: eine grobe Temperaturauflösung allein hält
WARMING nicht (ein Fenster von 60s zeigte 0.375°C/min). Ein
Quantisierungsrauschen von 0.07°C rms ergibt 0.011°C/min rms. Die
Steigung ist die Rate in der Fenstermitte, 60s zurück; während das
Aufwärmen abflacht, liegt sie zu hoch, und STABLE kommt eher spät als
früh. Ein Knoten, der schon warm startet, wartet trotzdem die ersten
120s. Die Größe der Drift gegen die Rate auf anderen Platinen ist nicht
gemessen.

Während sich der Knoten aufwärmt:

- zeigt sein Bildschirm `AUFWÄRMEN +0.4°C/min` in Bernstein
  ([Die ANGLE-Startseite](Nodes-round-de.md#die-angle-startseite));
- lehnt er seinen eigenen ZERO (Bildschirm, `ang zero` an der Konsole) mit
  `NULLEN NACH AUFWÄRMEN` ab; das `RCNODE_OP_ZERO` des Panels lehnt er
  ebenso ab und protokolliert es;
- ist ZERO am Panel mit `KNOTEN WÄRMT AUF` gesperrt, unter SETUP >
  WIRELESS > WINKELKNOTEN und in der ZERO-Zeile von LIVE mit ANGLE SOURCE
  NODE; ein vorher geschuldetes ZERO-Schreiben wartet auf einen Frame der
  aktuellen Verbindung ohne das Flag und geht erneut, wenn die Frames des
  Knotens neu `RCNODE_ANF_ZERO_REFUSED` (0x0080) tragen: der Knoten nahm
  dieses Schreiben an und lehnte es nach der Bestätigung ab;
- werden Läufe mit ANGLE SOURCE NODE nicht abgelehnt: die READY-Zeile
  ANGLE zeigt `KNOTEN WÄRMT AUF` in Bernstein, das Band den ganzen Text.
  Aufwärmen ist kein Fehler, also schaltet kein Ausgang ab.

Die `ang`-Zeile der Konsole nennt den Zustand (`unknown`, `WARMING`,
`stable`, `capped`) und die Rate: `warm-up WARMING 0.4C/min`. Ein Panel,
gebaut vor dem Aufwärmen, übergeht das Flag und Byte 18; ein Knoten, gebaut
davor, sendet beides nicht, und das Panel liest ihn als warm.
