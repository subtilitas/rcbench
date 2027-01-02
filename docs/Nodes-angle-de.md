# Das Winkelmodul am Panel

<sub>[English](Nodes-angle.md) · **Deutsch**</sub>

![Computerbild: das Winkelmodul in seinem Gehäuse, unten die blaue Klammer](../hardware/mechanical/renders/casing/lcd169_case_assembled.png)

Das Winkelmodul misst, wie weit sich ein Ruder dreht. Du klemmst es auf das
Ruder, bewegst das Ruder und liest den Winkel in Grad ab. So stellst du zum
Beispiel beide Querruder auf denselben Ausschlag ein. Es ist ein Extra: Servos
bewegen und einstellen kannst du auch ohne das Modul.

## Was du brauchst

- **Das Modul** mit geladenem Akku. Es lädt über seine USB-C-Buchse. Es gibt eine
  eckige und eine runde Bauform; beide messen gleich.
- **Die Klammer,** die zu deinem Ruder passt: 2 bis 5mm oder 5 bis 9mm Dicke. Die
  Zahl steht auf der Klammer.
- **Ein Modell mit waagerechtem Scharnier.** Das Modul misst gegen die
  Schwerkraft. Für das Seitenruder legst du das Modell auf die Seite.

## Einmal vorbereiten, am Modul

1. Halte die Taste PWR, bis der Bildschirm leuchtet.
2. Tippe innerhalb von 10s auf SETUP.
3. Nur bei der runden Bauform: Tippe auf MODUL, dann auf ROLLE und wähle WINKEL.
   Tippe auf SPEICHERN. Das Modul startet neu; tippe wieder innerhalb von 10s auf
   SETUP.
4. Tippe auf KALIBRIEREN. Lege das Modul nacheinander auf seine 6 Seiten, wie der
   Bildschirm es sagt, und halte es jeweils 2s still. Danach misst es genauer.

## Einmal mit dem Panel verbinden

![SETUP > WIRELESS, links ist WINKELMODUL gewählt, rechts stehen seine Zeilen](img/de/setup-wireless-ang.png)

1. Öffne am Panel im Menü SETUP > WIRELESS. Tippe links auf WINKELMODUL.
2. Stelle Winkelmodul mit `>` auf EIN. Warte, bis links nicht länger BLUETOOTH
   STARTET steht.
3. Tippe auf Modul suchen und warte 10s.
4. Tippe auf dein Modul, dann auf BINDEN.
5. Tippe oben links auf SEARCH, dann auf SPEICHERN. In der linken Liste steht SENDET WINKEL.

## Den ersten Winkel messen

![RUDER: oben links der Ausschlag, darunter NULLPUNKT, rechts die Zeile WINKEL](img/de/servo-rudder.png)

Dafür brauchst du kein Servo an der RCbench. Du bewegst das Ruder von Hand.

1. Klemme das Modul flach auf das Ruder, eine Kante parallel zum Scharnier.
2. Öffne im Menü SERVO, dann RUDER.
3. Tippe rechts auf die Zeile WINKEL und wähle dein Modul.
4. Stelle das Ruder gerade und tippe auf NULLPUNKT. Nach dem Einschalten wärmt
   sich das Modul auf, und sein Winkel verschiebt sich um bis zu 0,5°. Warte
   deshalb 2min, bevor du NULLPUNKT antippst.
5. Bewege das Ruder. AUSSCHLAG zeigt den Winkel in Grad.

Bleibt der Winkel fast gleich, obwohl sich das Ruder dreht, liegt das Scharnier
längs der anderen Kante des Moduls. Stelle dann SETUP > WIRELESS > WINKELMODUL >
Modul-Achse von X auf Y.

## Was du damit noch machen kannst

- **RUDER** bewegt das Servo und zeigt dazu Winkel und Weg des Ruders:
  [Servoverfahren](Servo-de.md).
- **RUDER AUTO** stellt ein programmierbares Servo so ein, dass das Ruder deinen
  Winkel erreicht: [AUTO-Endpoints](Servo-de.md#auto-endpoints).
- **MODELL** macht das für alle Ruder eines Modells nacheinander:
  [Modelle](Planes-de.md).

## Extras

- **Ohne Panel messen:** Das Modul zeigt den Winkel auch auf dem eigenen
  Bildschirm, mit eigener Taste NULLPUNKT:
  [Die Bildschirme des runden Moduls](Nodes-round-de.md).
- **Selbst bauen:** Teile, Gehäuse und Klammern stehen unter
  [Teile und Montage](#teile-und-montage).

## Genauer

Das Winkelmodul ist ein Waveshare ESP32-S3-Touch-LCD-1.85
([Die Bildschirme des runden Moduls](Nodes-round-de.md)) oder
ESP32-S3-Touch-LCD-1.69 ([Das 1.69-Modul](Nodes-ws169-de.md)) in der Rolle
ANGLE (Rolle 4), flach an ein Ruder geklemmt. Sein
Beschleunigungssensor QMI8658 misst die Schwerkraft im Bezugssystem der
Fläche; das Modul sendet die Winkel um seine X- und Y-Achse in Schritten
von 0,01° alle 20ms in `RCNODE_T_ANG` (`protocols/rcnode`), mit q, der
Schwerkraft in der Ebene, in der jeder Winkel gelesen wird, und seinen
Flags. Gieren sendet es nicht: Eine Drehung um den Schwerkraftvektor
ändert ihn nicht. Die Winkel kommen mit dem Vorzeichen der Halterung des
Moduls an: Das Vorzeichen des Boards (`NC_ANG_SIGN`, bei beiden +1) wirkt im Modul.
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
| Aufwärmen | der Winkel driftet, während sich die Platine nach dem Einschalten erwärmt: 0.5° in den ersten 3min an einem Modul (etwa 9mg Offset); NULLPUNKT am Modul, auf LIVE und in SETUP wartet, bis sich die Chiptemperatur um 0.2°C/min oder weniger ändert, höchstens 10min; RUDER nimmt NULLPUNKT sofort ([Das Aufwärmen](#das-aufwärmen)) |

SETUP > WIRELESS > WINKELMODUL bindet es, zeigt seine Winkel, seine
Zelle und seine Kalibrierung und nimmt seinen NULLPUNKT
([Bildschirme](Screens-setup-de.md#wireless-das-winkelmodul)). Der Controller
des Panels ist `shared/ui/wireless/ang_node.c` auf der rcnode-Zentrale, die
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
([Signaturen der Releases](ReleaseSignatures-de.md)).

## Teile und Montage

Die Teile des Moduls auf dem 1.85:

| Teil | Wert |
| --- | --- |
| Platine | Waveshare ESP32-S3-Touch-LCD-1.85 mit dem QMI8658, Glas 47,0mm im Durchmesser |
| Zelle | eine Lithium-Polymer-Zelle, Typ 102642 (1000mAh, 26,0 x 42,5 x 10,0mm). Prüfe ihre Polung, bevor du sie zum ersten Mal ansteckst: das rote Kabel auf der Seite mit dem Aufdruck + ([Polung prüfen](AmazonParts-de.md#polung-des-akkus-prüfen)). Einen Schutz gegen falsche Polung hat die Platine erst ab dem Aufdruck 2.0 auf der Rückseite |
| Gehäuse | `lcd185_case`, 59,6 x 59,5 x 21,3mm: 3 Säulen für M2-Schrauben in die Einsätze der Platine, ein Dom für einen M3-Einsatz, 3 Biegetasten für PWR, BOOT und RST, ein Fenster für die USB-C-Buchse ([STEP](../hardware/mechanical/models/casing/lcd185_case.step), [STL](../hardware/mechanical/models/casing/lcd185_case.stl)) |
| Klammer, 5 bis 9mm | `lcd185_clip`, 55,4 x 24,0 x 17,2mm, eine M3-x-6-Senkkopfschraube in das Gehäuse: klemmt auf ein Ruder von 5 bis 9mm Dicke, "5-9" eingraviert ([STEP](../hardware/mechanical/models/casing/lcd185_clip.step), [STL](../hardware/mechanical/models/casing/lcd185_clip.stl)) |
| Klammer, 2 bis 5mm | `lcd185_clip_2_5`, gleiche Größe und gleiche Befestigung: klemmt auf ein Ruder von 2 bis 5mm Dicke, "2-5" eingraviert ([STEP](../hardware/mechanical/models/casing/lcd185_clip_2_5.step), [STL](../hardware/mechanical/models/casing/lcd185_clip_2_5.stl)) |
| Filzpad | eines je Klammer, 14,0 x 8,0 x 1,0mm, auf der Nase ([Die Klammer montieren](#die-klammer-montieren)) |
| Schraube und Einsatz | eine M3-x-6-Senkkopfschraube (DIN 7991) und ein Gewindeeinsatz ruthex RX-M3Sx4.0 je Klammer |
| Lichtleiter | `lcd185_light_pipe`, 2 Stück in klarem PETG (Polyethylenterephthalat-Glykol) für die LEDs CHG und PWR ([STEP](../hardware/mechanical/models/casing/lcd185_light_pipe.step), [STL](../hardware/mechanical/models/casing/lcd185_light_pipe.stl)) |
| Kalibrierplatte | `lcd185_cal_plate` ([Die Kalibrierplatte](#die-kalibrierplatte)) |
| Firmware | `rcbench-node-ws185-merged-<version>.bin` nach 0x0 über USB, aus dem [Web-Flasher](../flasher/README.md) ([Flashen über USB](Nodes-round-de.md#flashen-über-usb)) |

Die Länge der M2-Schrauben ist nicht angegeben. Das Image startet in der Rolle
POWER: Stelle ROLLE im SETUP des Moduls unter MODUL auf WINKEL, oder gib
`role ang` an seiner Konsole ein. Das Modul startet in der neuen Rolle neu.
Binde es dann am Panel unter SETUP > WIRELESS > WINKELMODUL und führe
KALIBRIEREN aus ([KALIBRIEREN](Nodes-round-de.md#kalibrieren)).

Die Teile des Moduls auf dem 1.69:

| Teil | Wert |
| --- | --- |
| Platine | Waveshare ESP32-S3-Touch-LCD-1.69 V2.x mit dem QMI8658 |
| Zelle | eine Lithium-Polymer-Zelle, Typ 702030 (380mAh). Sie bleibt im Modul und lädt über die USB-C-Buchse, mit höchstens 350mA, geschätzt an drei Boards ([Der Laderegler](Nodes-ws169-de.md#der-laderegler)). Prüfe ihre Polung, bevor du sie zum ersten Mal ansteckst: das rote Kabel auf der Seite mit dem Aufdruck + ([Polung prüfen](AmazonParts-de.md#polung-des-akkus-prüfen)). Die Platine hat keinen Schutz gegen falsche Polung |
| Gehäuse | `lcd169_case_back` und `lcd169_case_front`, 47,1 x 39,1mm, 4 gewindeformende Schrauben 2,0 x 10 ([STEP, hinten](../hardware/mechanical/models/casing/lcd169_case_back.step), [STL, hinten](../hardware/mechanical/models/casing/lcd169_case_back.stl), [STEP, vorn](../hardware/mechanical/models/casing/lcd169_case_front.step), [STL, vorn](../hardware/mechanical/models/casing/lcd169_case_front.stl)). `lcd169_case_back_closed` ist die Rückseite ohne den Schlitz für ein Sensorkabel: Sie braucht keinen Stopfen ([STEP](../hardware/mechanical/models/casing/lcd169_case_back_closed.step), [STL](../hardware/mechanical/models/casing/lcd169_case_back_closed.stl)) |
| Klammer, 5 bis 9mm | `lcd169_clip`, "5-9" eingraviert ([STEP](../hardware/mechanical/models/casing/lcd169_clip.step), [STL](../hardware/mechanical/models/casing/lcd169_clip.stl)) |
| Klammer, 2 bis 5mm | `lcd169_clip_2_5`, "2-5" eingraviert ([STEP](../hardware/mechanical/models/casing/lcd169_clip_2_5.step), [STL](../hardware/mechanical/models/casing/lcd169_clip_2_5.stl)) |
| Kalibrierplatte | `lcd169_cal_plate` ([Die Kalibrierplatte](#die-kalibrierplatte)) |
| Firmware | `rcbench-node-ws169-merged-<version>.bin` nach 0x0 über USB ([Bauen und Flashen](Nodes-ws169-de.md#bauen-und-flashen)); es startet in der Rolle ANGLE |

Die Vorderseite, die Rückseite mit dem Schlitz und die Rückseite ohne den
Schlitz des 1.69 sind gedruckt. Die Vorderseite passt zur Rückseite mit dem
Schlitz. Die Platte ist nicht gedruckt. Gemessen ist nichts. Drucke die Vorderseite mit dem flachen Rand
auf dem Druckbett: Drehe die Datei im Slicer um. Gib ihr einen Brim von 5mm
nur außen und keine Stützen. Drücke das Gehäuse von Hand zu, bevor du die
Schrauben eindrehst: Der Rand liegt mit 0,10mm Abstand über der Glaskante.

Die Achsen des Moduls sind in den Boden des Gehäuses graviert, bei beiden
Platinen gleich:

| Achse des Moduls | Richtung auf der Platine | Liest positiv, wenn |
| --- | --- | --- |
| X | von der Mitte der Platine weg von USB-C | die Kante +Y nach unten geht (der Winkel um X) |
| Y | die rechte Kante, vom Bildschirm aus gesehen mit USB-C unten | das Ende mit USB-C nach unten geht (der Winkel um Y) |
| Z | aus der Rückseite, weg vom Bildschirm | kein Winkel: Eine Drehung um sie lässt die Schwerkraft, wie sie ist |

Die letzte Spalte gilt mit dem Bildschirm nach oben.

Lege das Modul flach auf das Ruder, eine Achse parallel zum Scharnier, und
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

### Die Klammer montieren

Die Klammer hat eine flache Backe und eine runde Nase. Die flache Backe liegt
am Boden des Gehäuses und legt allein den Winkel fest. Die Nase auf der
gefederten Zunge ist der einzige Kontakt auf der anderen Seite des Ruders.
Der Bereich ist die Dicke unter der Nase: `lcd185_clip_2_5` nimmt 2 bis 5mm,
`lcd185_clip` 5 bis 9mm.

Teile: eine Klammer, ein Filzpad von 14,0 x 8,0 x 1,0mm, eine
M3-x-6-Senkkopfschraube (DIN 7991, Sechskantschlüssel 2,0mm; eine Schraube
nach ISO 14581 mit T10-Antrieb passt ebenfalls) und ein Gewindeeinsatz
ruthex RX-M3Sx4.0.

1. Schmilz den Einsatz in das Loch im Boden des Gehäuses bei x 16,5, y 0,0
   der STEP-Datei des Gehäuses ein, bündig mit dem Boden.
2. Klebe das Filzpad auf die Nase und lass den Kleber trocknen. Das Pad
   liegt in der Mitte der Klammerbreite, seine 14,0mm quer zur Klammer und
   seine 8,0mm um die Nase, von 30 Grad auf der Seite des Einlaufs ab dem
   Scheitel der Nase bis 36 Grad auf der Seite der Schlaufe. Die flache
   Backe bleibt blank. Nimm einen dünnen Film flexiblen Kontaktklebers auf
   beiden Flächen: ein dünnflüssiger Cyanacrylat-Kleber saugt sich in den
   Filz und härtet ihn. Der Halt jedes Klebers auf Filz und PETG ist nicht
   gemessen.
3. Setze die zwei Pyramiden der Klammer in die zwei Löcher im Boden des
   Gehäuses. Die Schlaufe liegt am Ende des Einsatzes.
4. Führe die Schraube seitlich zwischen der flachen Backe und der Zunge
   ein und setze sie in die Bohrung der Backe.
5. Drehe sie von unten durch das 4,0mm-Loch in der Zunge mit dem
   Sechskantschlüssel ein, bis der Kopf 1,2mm über der Fläche der flachen
   Backe endet. Die Schraube greift 3,6mm tief in den Einsatz.

Das Gehäuse steht auf der Seite des Ruders, an der die flache Backe liegt.
Vom Bildschirm aus gesehen, die USB-C-Buchse unten, liegt die Schlaufe am
rechten Rand und die Öffnung zeigt nach links. Die Achse der Schlaufe liegt
längs der X-Achse des Moduls, die ab Werk in beiden Einstellungen
Modul-Achse gewählt ist. Das Vorzeichen des Boards (`NC_ANG_SIGN`, +1), NULLPUNKT und
KALIBRIEREN gelten für diese Montage mit jeder der beiden Klammern.

Der Bereich, "2-5" oder "5-9", ist 5,0mm hoch und 0,4mm tief außen am
Einlauf eingraviert, hinter der Nase, und von unten sichtbar, wenn die
Klammer am Modul sitzt. Der Einlauf trägt keine Klemmkraft.

Der 3D-Druck ist PETG, Düse 0,4mm, ohne Stützen, 100% Füllung, die Klammer
auf der Seite liegend, sodass jede Schicht das Profil der Klammer ist: die
Fläche bei y +12 unten, die Spitzen der runden Löcher oben. Eine Klammer
wiegt 9,3g (`lcd185_clip`) oder 9,4g (`lcd185_clip_2_5`), aus dem Volumen
berechnet (PETG 1,27g/cm3) und nicht gewogen; das Modul mit einer Klammer
wiegt etwa 73g, geschätzt. Keine Klammer ist gedruckt.

### Was die Klammer hält

Die Kräfte sind berechnet, keine ist gemessen. Kraft ist die Klemmkraft auf
einem Ruder dieser Dicke und Spannung die Spannung in der Klammer dort. Halt
ist die Reibung beider Flächen, abzüglich des Schubs der Verjüngung, geteilt
durch Masse des Moduls mal Beschleunigung; unter 1,0 rutscht das Modul ab.
Der erste Wert nimmt eine Reibung von 0,2, der zweite 0,3.

| Klammer | Ruder, mm | Kraft, N | Spannung, MPa | Halt auf ebenem Ruder | Halt auf einer Verjüngung von 5 Grad |
| --- | --- | --- | --- | --- | --- |
| `lcd185_clip_2_5` | 2 | 5,2 | 8 | 1,7 / 2,6 | 1,3 / 2,2 |
| `lcd185_clip_2_5` | 4 | 9,5 | 15 | 3,2 / 4,7 | 2,5 / 4,0 |
| `lcd185_clip_2_5` | 5 | 11,7 | 18 | 3,9 / 5,8 | 3,0 / 5,0 |
| `lcd185_clip` | 5 | 5,4 | 8 | 1,8 / 2,7 | 1,4 / 2,3 |
| `lcd185_clip` | 7,5 | 10,9 | 17 | 3,6 / 5,4 | 2,8 / 4,6 |
| `lcd185_clip` | 9 | 14,1 | 22 | 4,7 / 7,0 | 3,7 / 6,0 |

Annahmen, keine gemessen: Elastizitätsmodul von PETG längs der Schichten
2000MPa, des Filzes 0,5MPa (die Kraft enthält die 1,0mm des Pads); Reibung
0,2 und 0,3; Beschleunigung 16,5m/s2, ein Schritt eines Servos bei voller
Geschwindigkeit an einem Modellflugzeug von 2m Spannweite, Schwerkraft
eingeschlossen; Masse 73g. Der Kontakt der Nase ist 3,8 bis 5,5mm breit,
mit einem Druck von höchstens 0,27MPa.

Grenzen:

- Der Bereich ist die Dicke unter der Nase, nicht an der Hinterkante. Liegt
  die Kante am Schlaufenende der flachen Backe, liegt die Nase 27 bis 29mm
  vor ihr. Ein Ruder unter 2mm an der Nase liegt außerhalb des Bereichs.
- Gewölbte Ruder: die flache Backe rollt bei Seitenlast darauf. 1N am Rand
  des Gehäuses kippt das Modul um 0,5 bis 1,7 Grad, wenn beide Flächen einen
  Radius von 300mm haben, und um 1,0 bis 3,2 Grad bei 150mm. Auf einem
  ebenen Ruder und auf einer Verjüngung von 5 Grad sind es höchstens 0,03
  Grad. Die Klemmkraft holt das Modul zurück; Reibung kann einen Teil der
  Neigung halten.
- Steile Verjüngung: bei 12 Grad ist der Halt 0,8 bei einer Reibung von
  0,2, auf 2mm mit `lcd185_clip_2_5` und auf 5mm mit `lcd185_clip`.
- 1,4 bis 1,6N senkrecht nach oben an der Seite des Gehäuses heben die
  flache Backe am dünnen Ende jedes Bereichs ab, 3,0N bei 7,5mm.
- PETG kriecht unter Last. Der Kraftverlust auf einem Ruder, das geklemmt
  bleibt, ist nicht bekannt.
- Ob die Nase Folie über Balsa oder Schaum markiert, ist nicht gemessen.

## Einstellungen und KALIBRIEREN von einer Zentrale

Eine Zentrale, zuerst die Android-App, setzt MODULACHSE, BOGENSKALA und die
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
Bildschirm des Moduls sie zeigt, mit jeder der beiden Klammern
(`lcd185_clip` oder `lcd185_clip_2_5`) am Modul. Eine Griffmulde am äußeren
Ende jeder Mulde und eine Griffrinne zwischen den 2 Mulden einer Reihe heben
das Modul heraus. Sie wird mit der Unterseite nach unten in PETG gedruckt,
Düse 0,4mm, ohne Stützen, 2 Wände, 15% Füllung, und passt auf ein Bett von
170 x 170mm. Sie wiegt etwa 146g, aus dem Volumen von 366,2cm3 und der
Oberfläche berechnet und nicht gewogen. Eine ältere Kalibrierplatte von
172,8 x 180,2 x 20,0mm nimmt die Klammern `lcd185_clip` und
`lcd185_clip_2_5` nicht auf. Keine Platte ist gedruckt.

| Platte | Modul | Größe (mm) | Dateien |
|---|---|---|---|
| `lcd185_cal_plate` | das 1.85 in `lcd185_case` mit jeder der beiden Klammern | 158,4 x 168,9 x 20,0 | [STEP](../hardware/mechanical/models/casing/lcd185_cal_plate.step), [STL](../hardware/mechanical/models/casing/lcd185_cal_plate.stl) |
| `lcd169_cal_plate` | das 1.69 in `lcd169_case_back` und `lcd169_case_front` mit jeder der beiden Klammern | 142,7 x 152,0 x 20,0 | [STEP](../hardware/mechanical/models/casing/lcd169_cal_plate.step), [STL](../hardware/mechanical/models/casing/lcd169_cal_plate.stl) |

| | |
|---|---|
| ![lcd185_cal_plate](../hardware/mechanical/renders/casing/lcd185_cal_plate_top.png) | ![lcd185_cal_plate mit dem Modul](../hardware/mechanical/renders/casing/lcd185_cal_plate_node.png) |

## Das Aufwärmen

Das Modul nimmt seinen Winkel allein aus dem Beschleunigungssensor, und
dessen Offset wandert, während sich die Platine nach dem Einschalten
erwärmt. Das Modul liest die Chiptemperatur des QMI8658 einmal pro
Sekunde (256 LSB/°C, QMI8658A Tabelle 21) und beurteilt daraus das
Aufwärmen (`nang_warm_add()` in `firmware/node/main/sensor/node_ang_policy.c`):

| Punkt | Wert |
| --- | --- |
| Rate | die Steigung nach kleinsten Quadraten über die Werte der letzten 120s, 1 Wert pro Sekunde |
| KALIBRIEREN | eine Lage wird nicht genommen, während sich das Modul aufwärmt: sie beginnt neu, am Bildschirm (`AUFWÄRMEN` unter dem Balken) und von einer Zentrale (why 3) |
| WARMING | vom Einschalten, bis ein volles Fenster von 120s seit dem ersten Wert, mit 60 Werten oder mehr darin, 0.2°C/min oder weniger zeigt, steigend oder fallend |
| STABLE | 0.2°C/min oder weniger; erst über 0.3°C/min wieder WARMING |
| keine Temperatur | UNKNOWN: zählt wie WARMING |
| Obergrenze | WARMING oder UNKNOWN sperrt NULLPUNKT höchstens 10min (600s) am Stück; danach nimmt das Modul NULLPUNKT wieder an, und STABLE folgt, sobald die Rate auf 0.2°C/min fällt |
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
- lehnt es seinen eigenen NULLPUNKT (Bildschirm, `ang zero` an der Konsole) mit
  `NULLEN NACH AUFWÄRMEN` ab; das `RCNODE_OP_ZERO` des Panels lehnt es
  ebenso ab und protokolliert es;
- ist NULLPUNKT am Panel mit `MODUL WÄRMT AUF` gesperrt, unter SETUP >
  WIRELESS > WINKELMODUL und in der Zeile NULLPUNKT von LIVE mit WINKELQUELLE
  NODE; ein vorher geschuldetes ZERO-Schreiben wartet auf einen Frame der
  aktuellen Verbindung ohne das Flag und geht erneut, wenn die Frames des
  Moduls neu `RCNODE_ANF_ZERO_REFUSED` (0x0080) tragen: das Modul nahm
  dieses Schreiben an und lehnte es nach der Bestätigung ab;
- werden Läufe mit WINKELQUELLE NODE nicht abgelehnt: die Zeile WINKEL
  der Karte BEREIT zeigt `MODUL WÄRMT AUF` in Bernstein, das Band den ganzen Text.
  Aufwärmen ist kein Fehler, also schaltet kein Ausgang ab.

Die `ang`-Zeile der Konsole nennt den Zustand (`unknown`, `WARMING`,
`stable`, `capped`) und die Rate: `warm-up WARMING 0.4C/min`. Ein Panel,
gebaut vor dem Aufwärmen, übergeht das Flag und Byte 18; ein Modul, gebaut
davor, sendet beides nicht, und das Panel liest es als warm.
