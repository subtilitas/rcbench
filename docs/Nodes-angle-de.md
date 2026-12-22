# Das Winkelmodul am Panel

<sub>[English](Nodes-angle.md) · **Deutsch**</sub>

Das Winkelmodul ist ein Waveshare ESP32-S3-Touch-LCD-1.85
([Die Bildschirme des runden Moduls](Nodes-round-de.md)) in der Rolle ANGLE
(Rolle 4), flach an ein Ruder geklemmt. Sein
Beschleunigungssensor QMI8658 misst die Schwerkraft im Bezugssystem der
Fläche; das Modul sendet die Winkel um seine X- und Y-Achse in Schritten
von 0,01° alle 20ms in `RCNODE_T_ANG` (`protocols/rcnode`), mit q, der
Schwerkraft in der Ebene, in der jeder Winkel gelesen wird, und seinen
Flags. Gieren sendet es nicht: Eine Drehung um den Schwerkraftvektor
ändert ihn nicht. Die Winkel kommen mit dem Vorzeichen der Halterung des
Moduls an: Das Vorzeichen des Boards (`NC_ANG_SIGN`, +1) wirkt im Modul.
Das Panel wendet nur das Modul-Vorzeichen an.

| Punkt | Wert |
| --- | --- |
| Frames | alle 20ms, 50Hz; veraltet 300ms nach dem letzten |
| die eigene Anzeige des Moduls | Winkel und Weg mit jedem Frame neu gezeichnet, 50Hz; NULLPUNKT ist immer die eine Schaltfläche der Leiste, 56px hoch, keine verborgenen Tasten; SETUP öffnet sich nur über die Taste SETUP des 10s langen Startbildschirms, mit oder ohne Verbindung ([Startbildschirm](Nodes-round-de.md#startbildschirm)); KEIN SENSOR 100ms nach dem letzten Frame; der Scharnier-Bereich (OK, STEIL, ZU STEIL bei 0,87g und 0,50g) wechselt erst 0,01g hinter seiner Schwelle, so behält ein q, das um eine pendelt, seinen Bereich und seine Zeilen |
| Winkel | um X und um Y, -180,00 bis 179,99°, Schritte von 0,01° |
| q | 1,00g bei waagerechter Achse; unter 0,50g markiert das Modul die Achse als STEIL und liest um sie keinen Winkel |
| Kalibrierung | 6 Lagen auf dem eigenen Bildschirm des Moduls, jede 2s still gehalten: die Mittel ihrer 40ms-Blöcke je Achse höchstens 8mg auseinander ([KALIBRIEREN](Nodes-round-de.md#kalibrieren)); ohne sie liegt der Offset bei bis zu 100mg und die Skala bis zu 6% daneben |
| Messwerte | der FIFO des QMI8658, nur ganze 6-Byte-Messwerte: das Zählregister zählt Wörter zu 2 Byte; eine Zahl, die keine ganzen Messwerte ergibt, setzt den FIFO zurück; `ang raw` auf der Konsole des Moduls gibt die nächsten 20 Stapel aus ([Die Bench-Konsole](BenchConsole-de.md#die-rohwerte-des-winkelmoduls-ang-raw)) |
| Rauschen | 0,034° rms bei q 1,00g, 0,069° bei 0,50g (gerechnet aus dem Datenblatt, nicht gemessen) |
| eine bewegte Fläche | der Winkel ist falsch, solange sie sich bewegt (r x α und r x ω² addieren sich zu g), und richtig, sobald sie steht; die Größe ist nicht gemessen |
| Aufwärmen | der Winkel driftet, während sich die Platine nach dem Einschalten erwärmt: 0.5° in den ersten 3min am Modul des Eigentümers (etwa 9mg Offset); ZERO wartet, bis sich die Chiptemperatur um 0.2°C/min oder weniger ändert, höchstens 10min ([Das Aufwärmen](#das-aufwärmen)) |

SETUP > WIRELESS > WINKELMODUL bindet es, zeigt seine Winkel, seine
Zelle und seine Kalibrierung und nimmt seinen NULLPUNKT
([Bildschirme](Screens-de.md#wireless-das-winkelmodul)). Der Controller
des Panels ist `shared/ui/ang_node.c` auf der rcnode-Zentrale, die
Anbindung an die `blec`-Task `firmware/panel/main/panel_ang.c`.

Mit WINKELQUELLE NODE lesen Servotest, LIMIT RUN, RUDER, RUDER AUTO und
LIVE das Modul als ihren Winkel
([Servoverfahren](Servo-de.md#das-winkelmodul-als-winkelquelle)): Jeder
Frame geht in ein eigenes IMU-Modell des Moduls (`shared/bench/imu.c`),
der Winkel um X als Rollen, um Y als Nicken, Gieren 0.0. Filter, Ruhezeit,
Rate und Veraltungszeit sind so der Code der BWT901CL mit den
Einstellungen des Moduls. Modul-Achse wählt X oder Y; das Modul hat
kein Z. Ein Chipfilter von 9,1Hz schwingt einen Sprung in etwa 52ms ein,
und ein Beschleunigungssensor zeigt kein Kriechen eines Fusionsfilters,
darum ist die Vorgabe der Modul-Einschwingzeit 0,5s gegen 3,0s der IMU.
Ein Lauf, der das Modul liest, endet nach 300ms ohne Frame mit
`NODE antwortet nicht` und bei einer zweiten Lücke innerhalb von 10s mit
`NODE 2x in 10s ausgefallen`; beides sind Fehler, die jeden Ausgang
abschalten. Die Verbindung des Moduls ist nicht authentifiziert
(`SECURITY.md`).

## Teile und Montage

| Teil | Wert |
| --- | --- |
| Platine | Waveshare ESP32-S3-Touch-LCD-1.85 mit dem QMI8658, Glas 47,0mm im Durchmesser |
| Zelle | eine Lithium-Polymer-Zelle, Typ 102540 |
| Gehäuse | `lcd185_case`, 59,6 x 59,5 x 21,3mm: 3 Säulen für M2-Schrauben in die Einsätze der Platine, ein Dom für einen M3-Einsatz, 3 Biegetasten für PWR, BOOT und RST, ein Fenster für die USB-C-Buchse ([STEP](../hardware/mechanical/models/casing/lcd185_case.step), [STL](../hardware/mechanical/models/casing/lcd185_case.stl)) |
| Klammer | `lcd185_clip`, 59,6 x 30,0 x 14,8mm, eine M3-Senkkopfschraube in das Gehäuse: klemmt auf ein Ruder von 2 bis 6mm Dicke ([STEP](../hardware/mechanical/models/casing/lcd185_clip.step), [STL](../hardware/mechanical/models/casing/lcd185_clip.stl)) |
| Lichtleiter | `lcd185_light_pipe`, 2 Stück in klarem PETG (Polyethylenterephthalat-Glykol) für die LEDs CHG und PWR ([STEP](../hardware/mechanical/models/casing/lcd185_light_pipe.step), [STL](../hardware/mechanical/models/casing/lcd185_light_pipe.stl)) |
| Kalibrierplatte | `lcd185_cal_plate` ([Die Kalibrierplatte](#die-kalibrierplatte)) |
| Firmware | `rcbench-node-ws185-merged-<version>.bin` nach 0x0 über USB, aus dem [Web-Flasher](../flasher/README.md) ([Flashen über USB](Nodes-round-de.md#flashen-über-usb)) |

Die Länge der Schrauben ist nicht angegeben. Das Image startet in der Rolle
POWER: Stelle ROLLE im SETUP des Moduls unter NODE auf WINKEL, oder gib
`role ang` an seiner Konsole ein. Das Modul startet in der neuen Rolle neu.
Binde es dann am Panel unter SETUP > WIRELESS > WINKELMODUL und führe
KALIBRIEREN aus ([KALIBRIEREN](Nodes-round-de.md#kalibrieren)).

Die Achsen des Moduls sind in den Boden des Gehäuses graviert:

| Achse des Moduls | Richtung auf der Platine | Liest positiv, wenn |
| --- | --- | --- |
| X | von der Mitte der Platine weg von USB-C | die Kante +Y nach unten geht (der Winkel um X) |
| Y | die rechte Kante, vom Bildschirm aus gesehen mit USB-C unten | das Ende mit USB-C nach unten geht (der Winkel um Y) |
| Z | aus der Rückseite, weg vom Bildschirm | kein Winkel: Eine Drehung um sie lässt die Schwerkraft, wie sie ist |

Die letzte Spalte gilt mit dem Bildschirm nach oben.

Lege das Modul flach auf das Ruder, eine Achse entlang des Scharniers, und
wähle diese Achse in den beiden Einstellungen unten.

### Die zwei Einstellungen der Achse

Die Achse des Moduls gibt es zweimal, ab Werk jeweils X. Keine
Einstellung setzt die andere:

| Einstellung | Wo | Was sie liest |
| --- | --- | --- |
| die des Panels | SETUP > WIRELESS > WINKELMODUL > Modul-Achse | die Servoläufe, RUDER, RUDER AUTO, LIVE und die Berichte |
| die des Moduls | SETUP > MONTAGE > MODULACHSE am Modul oder die Android-App | der große Winkel, der Balken und der Weg auf dem eigenen Bildschirm des Moduls |

Das Modul sendet in jedem Frame beide Winkel. Ein Lauf liest also die
Achse des Panels, egal was das Modul zeigt. Mit Y am Panel und X am Modul
ist der Lauf richtig, und der Bildschirm des Moduls zeigt einen anderen
Winkel. Das Panel warnt nicht davor: Es liest die Achse des Moduls nicht.

Damit beide denselben Winkel zeigen, stelle die Achse längs des Scharniers
an beiden Stellen ein:

1. Am Panel: SETUP > WIRELESS > WINKELMODUL > Modul-Achse.
2. Am Modul: SETUP > MONTAGE > MODULACHSE, derselbe Buchstabe.
3. Tippe am Panel auf Nullpunkt; das setzt beide auf 0°. Bewege dann das
   Ruder und vergleiche den großen Winkel des Moduls mit Winkel X oder
   Winkel Y des Panels, je nach diesem Buchstaben.

`-` im Modul-Vorzeichen des Panels kehrt nur den Winkel der Läufe um; der
Bildschirm des Moduls behält sein Vorzeichen.

## Einstellungen und KALIBRIEREN von einer Zentrale

Eine Zentrale, zuerst die Android-App, setzt NODE AXIS, ARC SCALE und die
eigene LÄNGE des Moduls und führt das KALIBRIEREN mit 6 Lagen über die
Verbindung aus. Sie nutzt dazu die Operationen AXIS (0x0F), ARC (0x10),
OWNLEN (0x11) und CAL (0x12) und den Bericht `RCNODE_T_ANG_SET` (0x41,
32 Byte) auf STREAM. Die Byte-Belegung und die Schritte der Sitzung stehen
in [protocols/rcnode](https://github.com/subtilitas/rcbench/blob/main/protocols/rcnode/README.md).

| Punkt | Wert |
| --- | --- |
| Einstellungen | im NVS gespeichert wie im SETUP des Moduls; der Bildschirm des Moduls zeigt sie sofort |
| eine Lage | die Regel des Bildschirms: 2s still gehalten, die Mittel der 40ms-Blöcke innerhalb 8mg je Achse; neu begonnen bei einer Bewegung, bei 100ms ohne Messwerte und während das Modul sich aufwärmt |
| eins zur Zeit | Bildschirm, Konsole und Zentrale sammeln allein; START wird abgelehnt, solange ein anderer sammelt, und KALIBRIEREN am Bildschirm sowie `ang cal` werden während einer Sitzung abgelehnt |
| der Bildschirm des Moduls | `FERNKALIBRIERUNG` in seinen Statuszeilen während einer Sitzung |
| der Bericht | sofort nach jedem dieser Schreibvorgänge, bei jeder Änderung, alle 200ms, solange eine Lage gesammelt wird |
| das Ende der Verbindung | bricht die Sitzung ab; die geltende Kalibrierung bleibt |

Das Panel nutzt diese Operationen noch nicht.

## Die Kalibrierplatte

Eine gedruckte Platte hält Modul, Gehäuse und Klammer in jeder der 6
Lagen von KALIBRIEREN ([KALIBRIEREN](Nodes-round-de.md#kalibrieren)). Sie
liegt mit der Unterseite auf dem Tisch. Jede Mulde nimmt das ganze Modul
in der einen Lage auf, die ihr Schritt verlangt, den Boden parallel zur
Unterseite, mit Nummer und Name des Schritts graviert, wie der
Bildschirm des Moduls sie zeigt. Eine Griffmulde an jedem Ende hebt das
Modul heraus. Sie wird mit der Unterseite nach unten in PETG gedruckt, ohne
Stützen.

| Platte | Modul | Größe (mm) | Dateien |
|---|---|---|---|
| `lcd185_cal_plate` | das 1.85 in `lcd185_case` mit seiner Klammer | 158,4 x 168,9 x 20,0 | [STEP](../hardware/mechanical/models/casing/lcd185_cal_plate.step), [STL](../hardware/mechanical/models/casing/lcd185_cal_plate.stl) |

| | |
|---|---|
| ![lcd185_cal_plate](../hardware/mechanical/renders/casing/lcd185_cal_plate_top.png) | ![lcd185_cal_plate mit dem Modul](../hardware/mechanical/renders/casing/lcd185_cal_plate_node.png) |

## Das Aufwärmen

Das Modul nimmt seinen Winkel allein aus dem Beschleunigungssensor, und
dessen Offset wandert, während sich die Platine nach dem Einschalten
erwärmt. Das Modul liest die Chiptemperatur des QMI8658 einmal pro
Sekunde (256 LSB/°C, QMI8658A Tabelle 21) und beurteilt daraus das
Aufwärmen (`nang_warm_add()` in `firmware/node/main/node_ang_policy.c`):

| Punkt | Wert |
| --- | --- |
| Rate | die Steigung nach kleinsten Quadraten über die Werte der letzten 120s, 1 Wert pro Sekunde |
| KALIBRIEREN | eine Lage wird nicht genommen, während sich das Modul aufwärmt: sie beginnt neu, am Bildschirm (`AUFWÄRMEN` unter dem Balken) und von einer Zentrale (why 3) |
| WARMING | vom Einschalten, bis ein volles Fenster von 120s seit dem ersten Wert, mit 60 Werten oder mehr darin, 0.2°C/min oder weniger zeigt, steigend oder fallend |
| STABLE | 0.2°C/min oder weniger; erst über 0.3°C/min wieder WARMING |
| keine Temperatur | UNKNOWN: zählt wie WARMING |
| Obergrenze | WARMING oder UNKNOWN sperrt ZERO höchstens 10min (600s) am Stück; danach nimmt das Modul ZERO wieder an, und STABLE folgt, sobald die Rate auf 0.2°C/min fällt |
| auf der Verbindung | `RCNODE_ANF_WARMING` (0x0040) in den Flags des Frames bei WARMING oder UNKNOWN, die Rate in Byte 18 in Schritten von 0.1°C/min |

Bei 120s zeigt ein einzelner Sprung von 0.25°C im Fenster höchstens
0.19°C/min, unter der Schwelle: eine grobe Temperaturauflösung allein hält
WARMING nicht (ein Fenster von 60s zeigte 0.375°C/min). Ein
Quantisierungsrauschen von 0.07°C rms ergibt 0.011°C/min rms. Die
Steigung ist die Rate in der Fenstermitte, 60s zurück; während das
Aufwärmen abflacht, liegt sie zu hoch, und STABLE kommt eher spät als
früh. Ein Modul, das schon warm startet, wartet trotzdem die ersten
120s. Die Größe der Drift gegen die Rate auf anderen Platinen ist nicht
gemessen.

Während sich das Modul aufwärmt:

- zeigt sein Bildschirm `AUFWÄRMEN +0.4°C/min` in Bernstein
  ([Die ANGLE-Startseite](Nodes-round-de.md#die-angle-startseite));
- lehnt es seinen eigenen ZERO (Bildschirm, `ang zero` an der Konsole) mit
  `NULLEN NACH AUFWÄRMEN` ab; das `RCNODE_OP_ZERO` des Panels lehnt es
  ebenso ab und protokolliert es;
- ist ZERO am Panel mit `MODUL WÄRMT AUF` gesperrt, unter SETUP >
  WIRELESS > WINKELMODUL und in der ZERO-Zeile von LIVE mit ANGLE SOURCE
  NODE; ein vorher geschuldetes ZERO-Schreiben wartet auf einen Frame der
  aktuellen Verbindung ohne das Flag und geht erneut, wenn die Frames des
  Moduls neu `RCNODE_ANF_ZERO_REFUSED` (0x0080) tragen: das Modul nahm
  dieses Schreiben an und lehnte es nach der Bestätigung ab;
- werden Läufe mit ANGLE SOURCE NODE nicht abgelehnt: die READY-Zeile
  ANGLE zeigt `MODUL WÄRMT AUF` in Bernstein, das Band den ganzen Text.
  Aufwärmen ist kein Fehler, also schaltet kein Ausgang ab.

Die `ang`-Zeile der Konsole nennt den Zustand (`unknown`, `WARMING`,
`stable`, `capped`) und die Rate: `warm-up WARMING 0.4C/min`. Ein Panel,
gebaut vor dem Aufwärmen, übergeht das Flag und Byte 18; ein Modul, gebaut
davor, sendet beides nicht, und das Panel liest es als warm.
