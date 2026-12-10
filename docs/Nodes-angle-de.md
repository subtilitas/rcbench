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
