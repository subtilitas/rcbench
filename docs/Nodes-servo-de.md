# Der Bildschirm des Servoknotens

<sub>[English](Nodes-servo.md) · **Deutsch**</sub>

Der ES3C28P des Servoknotens ([Der Servoknoten](Nodes-de.md#der-servoknoten))
zeigt die Ausgänge des IOmcu, den er abfragt, auf seinem
320x240-Touchscreen: Board 3, der Core2350B, oder Board 4, der RP2354B des
rsn9-Trägers. Der Bildschirm liest die Seiten aus
[Die Verbindung zum Core2350B](Nodes-de.md#die-verbindung-zum-core2350b)
und schreibt nichts zum IOmcu. Der Code ist
`firmware/node/main/node_srv_view.c` (Modell, Aufteilung, Texte),
`node_srv_draw.c` (Zeichnen), `node_srv_touch.c` (Berührung) und
`node_srv_disp.c` (die Task `sdisp`); die ersten drei laufen in der
Host-Testsuite und in `tools/render_node.py`, das die Bilder dieser Seite
zeichnet.

## Die Übersicht

![Der Servoknoten mit 3 aktiven Ausgängen](img/de/node-srv-3.png)

| Teil | Feld | Inhalt |
| --- | --- | --- |
| Band | y 0 bis 22 | `REMOTE SERVO`; der Verbindungspunkt und `VERBUNDEN`, `STANDALONE`, `PANEL WEG`, `STOP` oder `IOMCU WEG` ab x 180; die Zustandspille bei x 256, 60x14: `SAFE`, `ARMED` in Rot, `FAILSAFE` in Bernstein |
| Graph | x 4, 312 breit, von y 26 bis 4px über den Kacheln | der Strom jedes aktiven Ausgangs über 10s, eine Farbe je Ausgang; das Skalenende 1A, 2A, 3A, 5A, 10A, 20A oder 30A, das erste ab dem größten Wert; oben rechts die Spannung der Schiene (Board 3 der Ausgang des PD mini, Board 4 RAIL_V) und der Strom der aktiven Ausgänge zusammen |
| Kacheln, 1 bis 3 aktiv | eine Reihe, 62px hoch, 312px, 154px und 155px oder 102px breit | `S<k> PT` (PASS-THROUGH) oder `S<k> BN` (BENCH), die Spannung, der Ausgangspuls, der Strom, `PK` und die Spitze |
| Kacheln, 4 bis 9 aktiv | 3 je Reihe, 40px hoch, 102px breit, 3px Abstand | Beschriftung, Spannung, Ausgangspuls, Strom |

Der Graph ist mit 0 bis 3 aktiven Ausgängen 144px hoch, mit 4 bis 6 123px
und mit 7 bis 9 80px. Die Kacheln enden 4px über dem unteren Rand.

![Ein aktiver Ausgang: eine Kachel von 312px](img/de/node-srv-1.png)

Ein Ausgang ist nach der eigenen Regel des IOmcu für die Schiene aktiv:
seine SOURCE auf PASS ist PASS-THROUGH (nur Board 3), ein Slot von OUTPUTS
oder OUTPUTS_HI ist an seinen Pin gebunden, oder ein Programmierport von
PROG mit einer Funktion außer NONE hält seinen Pin (`S3 PG`, eine
Programmiersitzung oder der Puls des Ports; ein in FLAGS abgelehnter Port
hält keinen). SOURCE BENCH, beim Start des
IOmcu die jedes Kanals, ist für sich nicht aktiv. Ein inaktiver Ausgang
hat keine Kachel und keine Kurve; die Kacheln rücken zusammen.

Die Kurve ist der mittlere Strom des Messfensters, 200 Werte. Der Knoten
liest WIN_A und WIN_B 50ms nach seinem letzten Lesen, daher bleibt ab und
zu ein 50ms-Fenster des IOmcu ungelesen: die Kurve hält dafür den nächsten
Wert, sein Maximum fehlt in der Spitze, und die Kanalansicht zählt diese
Fenster neben SPITZE (`SPITZE (3 FEHLEN)`) bis zum nächsten Rücksetzen.
Die Spitze ist das höchste gelesene Fenstermaximum seit dem letzten
Rücksetzen. Nach einer neuen IDENTITY beginnen Kurve und Spitzen
leer.

![6 aktive Ausgänge, ARMED, der Port von S6 ohne Versorgung](img/de/node-srv-6.png)

Ein Port, dessen PORT_ON-Bit gelöscht ist, zeigt statt seiner Spannung
`PORT AUS` in Bernstein, `AUS`, wo die Beschriftung keinen Platz dafür
lässt (`S3 BD1200` auf einer Kachel von 102px). Ein PASS-THROUGH-Ausgang, dessen Empfängereingang
verloren ist, zeigt statt seines Pulses `RX WEG`. Ein Gas (ein DShot- oder
bidirektionaler DShot-Slot oder, sobald CHAN_CFG gelesen ist, ein Slot,
dessen erster Kanal die ROLE Gas hat) hat keine Kurve: seine Beschriftung trägt das Protokoll
(`S3 D600`, `BD300`, `D1200`, `PPM`, `PWM`), der Platz des Pulses das geltende
THROTTLE (`42%`) und der Platz des Stroms die Drehzahl aus BENCH
(`12340rpm`, `--rpm` ohne eine).

![9 aktive Ausgänge, ARMED, S3 ein DShot600-Gas, der Empfänger von S2 verloren](img/de/node-srv-9.png)

Ohne aktiven Ausgang zeigt der Kachelbereich `KEIN AKTIVER AUSGANG` in
Bernstein. Bevor der IOmcu angenommen ist, und nach jeder angenommenen
IDENTITY, bis jede Seite des Bildschirms wieder gelesen ist, zeigt er
`WARTE AUF DEN IOMCU`; die vor dieser IDENTITY gelesenen Seiten sind
gelöscht. Solange der IOmcu verloren ist, zeigt er
`IOMCU VERLOREN: KEINE WERTE`, was immer die Seiten zuletzt hielten.

![Kein aktiver Ausgang](img/de/node-srv-none.png)

## Die Kanalansicht

![Die Kanalansicht von S2](img/de/node-srv-chan.png)

Ein Tipp auf eine Kachel öffnet die Kanalansicht dieses Ausgangs: Name und
GPIO (`S2 GP18`), seine Quelle (`PASS-THROUGH` in Cyan, `BENCH`,
`PROGRAMMIERPORT` oder das Protokoll des Gases in Bernstein) und in zwei Spalten Puls ein und Puls
aus, die Pulsrate des Eingangs und die seit dem letzten Rücksetzen von
PASS_STAT verpassten Frames, Strom und Spitze, Spannung und
Port-Versorgung. Ein Gas zeigt GAS statt Puls aus und DREHZAHL statt
Strom. Board 3 misst beide Pulse; Board 4 zeigt im Zustand ARMED den Puls,
auf den sein PWM-Slot gesetzt ist (MIN_US von CHAN_CFG plus der Anteil des
Befehls an MAX_US - MIN_US), und `--` für Puls ein, Pulsrate und verpasste
Frames. Wird ein Ausgang inaktiv, während seine Ansicht offen ist, kehrt
der Bildschirm zur Übersicht zurück.

## Berührung

| Berührung | Wirkung |
| --- | --- |
| ein Tipp auf eine Kachel | öffnet ihre Kanalansicht |
| ein Tipp auf das Band der Kanalansicht | zurück zur Übersicht |
| 2s Halten irgendwo | setzt die Spitze jedes Ausgangs einmal zurück, noch während des Haltens; ab 300ms zeigt das Band `SPITZENWERTE ZURÜCKSETZEN` über einem wachsenden Balken |

![1,2s gehalten: der Balken bei 60%](img/de/node-srv-hold.png)

Der FT6336G wird alle 20ms auf dem I2C-Bus des Boards gelesen (IO16 SDA,
IO15 SCL, 400kHz). Ein Druck beginnt mit dem ersten Lesen, das einen
Finger sieht, und endet 60ms nach dem letzten, das einen sah; ein Druck,
der vor dem Halten endet, ist ein Tipp. Das Halten löst beim ersten Lesen
2000ms oder mehr nach Druckbeginn aus, während der Finger liegt, einmal.

## Die gelesenen Seiten

Die Zeilen ab PASS in der Tabelle von
[Die Verbindung zum Core2350B](Nodes-de.md#die-verbindung-zum-core2350b)
speisen den Bildschirm: PASS und PASS_STAT auf Board 3, CHANNELS und
CHANNELS_HI auf Board 4 (es hat keine PASS-Seite; Board 3 braucht keinen
befohlenen Puls), BENCH, solange ein Ausgang als Gas gebunden ist,
OUTPUTS und CHAN_CFG mit ihren HI-Hälften und PROG alle 1000ms auf
beiden. Auf Board 3 kommen etwa 220 Link-Frames je Sekunde hinzu (PASS
160, BENCH 65, solange ein Gas gebunden ist, PASS_STAT 16, OUTPUTS und
CHAN_CFG 32, PROG 1): bei
höchstens 17 Bytes je Frame und 10 Bit je Byte etwa 4% der Leitung mit
1MBaud.

## Bilder und Sprache

Ein Bild wird alle 100ms gezeichnet und sofort nach einem Tipp oder einer
Änderung des Haltebalkens. Band, Graph und Kachelbereich werden nur
gezeichnet, wenn sich ihr Inhalt geändert hat, und nur Gezeichnetes geht
zur Anzeige. Das Bild von 153.600 Bytes liegt im PSRAM; ohne PSRAM oder
ohne Anzeige läuft der Knoten ohne Bildschirm, und Verbindung, Regeln und
Heartbeat warten nicht auf ihn.

Die Texte sind englisch, außer ein verbundenes Panel hat LANG Deutsch
geschrieben; ohne Verbindung sind sie englisch. `REMOTE SERVO`, `SAFE`,
`ARMED`, `FAILSAFE`, `STANDALONE`, `STOP`, `PASS-THROUGH` und `BENCH`
bleiben englisch.
