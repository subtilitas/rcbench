# Die Bildschirme des runden Moduls

<sub>[English](Nodes-round.md) · **Deutsch**</sub>

![Computerbild: das runde Modul in seinem Gehäuse mit Klammer](../hardware/mechanical/renders/casing/lcd185_case_assembled.png)

Das runde Modul ist ein kleines Zusatzgerät mit Bildschirm und eigenem Akku. Es kann
zwei Dinge, immer eines zur Zeit:

- **WINKEL:** messen, wie weit sich ein Ruder dreht. Anleitung:
  [Das Winkelmodul](Nodes-angle-de.md).
- **LEISTUNG:** Spannung, Strom und Leistung eines Motors messen. Dafür braucht es
  zusätzlich eine Messplatine. Anleitung:
  [Das Leistungsmodul](Nodes-de.md#das-leistungsmodul).

## Wählen, was es misst

![ROLLE: LEISTUNG oder WINKEL](img/de/rnode-setup-role.png)

1. Halte die Taste PWR, bis der Bildschirm leuchtet.
2. Tippe innerhalb von 10s auf SETUP.
3. Tippe auf MODUL, dann auf ROLLE. Ab Werk steht dort LEISTUNG.
4. Wähle WINKEL oder LEISTUNG und tippe auf SPEICHERN. Das Modul startet neu.

## Ausschalten

Halte PWR 5s und lass los. Tippe auf AUS. Hältst du die Taste 10s, vergisst das Panel
das Modul, und du musst es neu verbinden.

## Den Winkel ohne Panel ablesen

![Der Winkel auf dem Modul, unten die Taste NULLPUNKT](img/de/rnode-angle-local.png)

Klemme das Modul auf das Ruder, stelle das Ruder gerade und tippe auf NULLPUNKT. Dann
zeigt AUSSCHLAG den Winkel in Grad. Nach dem Einschalten wärmt sich das Modul
mindestens 2min auf; so lange nimmt es NULLPUNKT nicht an.

## Genauer

Das runde Modul ist das Modul-Image auf dem Waveshare
ESP32-S3-Touch-LCD-1.85 Rev2.1: ein ESP32-S3R8 mit rundem ST77916-Display
von 360 × 360 Pixeln, einem CST816-Touch-Controller, einer QMI8658-IMU
(inertiale Messeinheit) und einer einzelligen LiPo hinter einer
Selbsthaltung. Das Board-Byte von INFO ist 3. Seine Rolle ist POWER (die
Vorgabe) oder ANGLE, gewählt im eigenen SETUP oder mit `role pwr` /
`role ang` auf der Konsole; ein Wechsel startet das Modul neu. In der
Rolle POWER liest es den INA228 an Stecker J7 (Pin 1 SCL IO10, Pin 2 SDA
IO11, Pin 3 3,3V, Pin 4 GND) und bedient das Panel wie das
Leistungsmodul ([Die Sensormodule](Nodes-de.md)). In der Rolle ANGLE
liest es den Ausschlag eines Ruders aus seinem QMI8658 und sendet ihn als
Winkelmodul an das Panel. Diese Seite beschreibt seine Bildschirme in
beiden Rollen, sein SETUP, das KALIBRIEREN in 6 Schritten und die Popups
der Selbsthaltung. Die Bildschirme sind aus den Teilen des Panels gebaut
([Bildschirme](Screens-de.md)): das Band mit seinem Tag, der SETUP-Hub aus
Kacheln, Listen mit dem Wert rechts, Popup-Listen, das Ziffernfeld und die
Tastatur, Schaltflächen und Messwert-Karten.

Die Bildschirme folgen den Regeln des Anzeigemoduls und des Servo Moduls
([Der Bildschirm des Anzeigemoduls](Nodes-setup-de.md), [Das Servo Modul](Nodes-servo-de.md)):
dieselben Farben, dieselben Wörter, ZURÜCK als Taste unten links, jedes
Bedienelement mindestens 48px hoch (hier 56px oder 70px), SETUP nur über
die Taste des Startbildschirms und nur Tippen: kein Wischen, kein Halten
irgendwo, keine verborgene Tippfläche. Das runde Glas behält den
Kachel-Hub des Panels für SETUP.

| Teil | Wo |
| --- | --- |
| Band, Schaltflächen, Zeilen, Kacheln, Popup-Listen, Tasten, Karten und die Geste des Fingers auf dem Rahmen eines Boards, unter der Host-Suite | `shared/dial/nui_frame.c`, `nui_draw.c`, `nui_build.c` |
| Zustand und Tipps der Bildschirme, unter der Host-Suite | `firmware/node/main/screen/node_bui.c` |
| Kacheln, Zeilen, Werte und Auswahlen des SETUP | `firmware/node/main/screen/node_bui_set.c` |
| der Startbildschirm, die POWER-Startseite, MAX/MIN, der Hub, die Listen, die Popups | `firmware/node/main/screen/node_bui_page.c` |
| die ANGLE-Startseite und KALIBRIEREN | `firmware/node/main/screen/node_bui_ang.c` |
| Ziffernfeld und Tastatur | `firmware/node/main/screen/node_bui_keys.c` |
| die Winkelrolle: Messwerte, NULLPUNKT, LÄNGE, die Einstellungen, die Kalibrierung | `firmware/node/main/sensor/node_ang.c` |
| der Anzeige-Task: der Touch, die Werte, das Bild | `firmware/node/main/screen/node_rdisp.c`, `firmware/nodecore/touch/nc_touch.c`, `firmware/node/main/screen/node_vals.c` |
| das Hochfahren des Boards, das Bild, die PWR-Taste | `firmware/node/main/board/node_ws185.c` |
| die eingecheckten Bildschirme | `tools/render_rnode.py`, `docs/img/de/rnode-*.png` |

## Verdrahtung in der Rolle POWER

Das Modul misst den Strom in der Akkuleitung des ESC. Es läuft aus seiner eigenen
LiPo-Zelle an J1 und versorgt die INA228-Platine über J7. Vier Leitungen gehen zu ihr.

| Von | Nach | Hinweis |
| --- | --- | --- |
| J7 Pin 1 (SCL, IO10) | SCL | das Board zieht SDA und SCL mit 10kΩ auf 3,3V |
| J7 Pin 2 (SDA, IO11) | SDA | |
| J7 Pin 3 (3,3V) | VCC oder VIN der INA228-Platine | der Name des Pads ist je Platine verschieden; der INA228 nimmt 2,7 bis 5,5V |
| J7 Pin 4 (GND) | GND der INA228-Platine | |
| GND der INA228-Platine | Minuspol des Akkus | der INA228 misst die Akkuspannung dagegen |

Pin 1 von J7 ist das Ende an der USB-C-Buchse, Pin 4 das Ende zur Taste RST; das
Board hat dafür keine Markierung. Nach den Namen verdrahten, nicht Stecker auf Stecker:
Die MATEK-Platine hat ihre Pins in anderer Reihenfolge als J7. Bei der MATEK I2C-INA-BM gehen die 3,3V an das Pad mit der
Aufschrift 5V. Ihr Hersteller nennt dort 4 bis 9V; ihr Messwert an 3,3V ist nicht gemessen. Der Shunt sitzt nur in der
Plusleitung, zwischen Akku und ESC.

Das Gehäuse `lcd185_case_power` ([STEP](../hardware/mechanical/models/casing/lcd185_case_power.step), [STL](../hardware/mechanical/models/casing/lcd185_case_power.stl)) führt die vier Leitungen
an J7 nach außen: Die Öffnung misst 7,0 x 3,8mm und nimmt 4 Leitungen bis 1,5mm Durchmesser, 26 AWG in
Silikon. Ein Kabelbinder bis 2,5mm Breite durch den Halter darunter hält sie fest, ein Zug kommt so
nicht an J7 an. Sonst ist es das Gehäuse der Winkelrolle
([Teile und Montage](Nodes-angle-de.md#teile-und-montage)), mit der Zelle darin. Es ist noch nicht
gedruckt. Die Größe des Steckers von J7 ist nach der Buchse geschätzt, nicht gemessen.

PWR, gehalten bis der Bildschirm leuchtet, schaltet das Modul ein: Die Firmware übernimmt
die Versorgung als ersten Schritt, dann darf die Taste los.

Die USB-C-Buchse lädt die Zelle mit 0,5A. Den Akku abziehen, bevor ein Kabel hineinkommt:
Der Minuspol des Akkus ist GND des Moduls, und das Kabel verbindet ihn mit der Masse des
Rechners oder Ladegeräts ([Die Masseregel](Nodes-de.md#die-masseregel)). Vor dem ersten
Anschließen die Pull-up-Schiene der INA228-Platine prüfen wie beim Leistungsmodul
([Verdrahtung](Nodes-de.md#verdrahtung)).

## Das Glas

Das Glas misst 47,0mm für 360 Pixel: 7,66px/mm. Das kleinste Ziel des
Panels ist 48px bei 6,67px/mm, 7,2mm (`UI_TAP_MIN`). Am runden Modul ist
jedes Ziel (eine Schaltfläche, eine Zeile, eine Kachel, eine Taste) in
beiden Richtungen 56px (7,3mm) oder größer, über den 48px des Anzeigemoduls
und des Servo Moduls. Jeder Text und jedes Ziel liegt
innerhalb des sicheren Kreises, Radius 174 um die Mitte, 6px (0,8mm)
innerhalb des Glasrands (`test_node_bui`, Englisch und Deutsch, jeder
Bildschirm). Die Zeilen des Bildschirms:

| Zeilen | Teil |
| --- | --- |
| 22 bis 77 | der Tag: der Name des Bildschirms; höchstens 145px breit; kein Berührungsziel |
| 80 bis 95 | die Statuszeile: die Verbindung, ihre Balken, die Batterie |
| 100 bis 273 | der Körper: 3 Zeilen von 56px im Abstand von 59px, 2 × 2 Kacheln oder die Messwert-Karten |
| 278 bis 333 | die Leiste: 1 Schaltfläche von 162px oder 2 von 78px; ZURÜCK ist die erste, unten links, auf jedem Bildschirm, der zurückgeht |

Die Farben und Formen sind die des Panels in seinem dunklen Thema
([Farben und Formen](Nodes-setup-de.md#farben-und-formen)). Der Name eines
Bildschirms steht im Schild in Cyan. SETUP auf dem Startbildschirm,
SPEICHERN, OK und WEITER sind cyan; AUS bei AUSSCHALTEN? ist rot.

Die Statuszeile zeigt einen grünen Punkt und `PANEL`, solange ein Panel
verbunden ist, sonst einen grauen Punkt und `LOKAL`; die Balken aus dem
RSSI der Verbindung (Empfangsfeldstärke: 4 Balken ab -60dBm, 3 ab -70dBm,
2 ab -80dBm, sonst 1); die Batterie von 3,30V (0%) bis 4,20V (100%) in
Grün, unter 3,50V in Bernstein, oder `USB` bei einer Lesung unter 1,00V.

Ein Tipp wirkt, wenn der Finger auf dem Ziel abhebt, auf dem er aufsetzte;
ein Finger, der von seinem Ziel gleitet, tippt nichts. Eine Bewegung von
mehr als 10px (1,3mm; am Panel 8px) tippt nichts und bewegt nichts: Es
gibt kein Wischen und kein Blättern durch Ziehen. Eine Liste mit mehr
Zeilen, als passen, zeigt eine Seite ganzer Zeilen und in der Leiste eine
Taste `SEITE n`; die Taste zeigt die nächste Seite, und nach der letzten
kommt wieder die erste. Ein Balken neben den Zeilen zeigt, wo die Seite
steht, und nimmt keine Berührung. Kein Bedienelement des Moduls schaltet
Strom oder eine Spannung ein, also ist keines ein Halten.

Der Anzeige-Task läuft alle 20ms. Eine neue Seite oder eine, deren
Elemente sich verschoben haben, hinzugekommen oder weggefallen sind (ein
neuer Scharnier-Bereich fügt eine Zeile hinzu oder nimmt eine weg), wird
ganz gezeichnet und ganz gesendet: 259.200 Byte auf dem QSPI-Bus (Quad
Serial Peripheral Interface) bei 40MHz (20MB/s), etwa 13ms. Sonst werden
nur die Kästen, deren Inhalt sich geändert hat, ins Bild gezeichnet und
gesendet, jeder ganz, bevor er geht (`nui_dirty()`). Die Messwerte der
ANGLE-Startseite ändern sich mit jedem Winkel-Frame, 50-mal pro Sekunde:
die Karten AUSSCHLAG und HINTERKANTE und die Scharnier-Zeile, deren q sich
im Bereich STEIL mit jedem Frame ändert, höchstens 97.352 Byte, 4,9ms auf
dem Bus. Ein gedrücktes Aussehen, das sich in denselben 20ms wie die
Messwerte ändert, geht allein, die Messwerte 20ms später
(`nui_dirty_tick()`), so senden keine 20ms beides. Die
Messwerte der POWER-Startseite ändern sich 5-mal pro Sekunde. Der CST816 sitzt an seinem
eigenen I2C-Bus (IO1 SDA, IO3 SCL) an 0x15, wird alle 20ms gelesen, und
sein Auto-Sleep wird beim Start abgeschaltet. Jede Berührung zählt als
Aktivität für das Dimmen und AUTO-AUS der Selbsthaltung.

## Startbildschirm

Der Startbildschirm zeigt 10s nach dem Start, was der Startbildschirm des
Anzeigemoduls zeigt: die Wortmarke `rcbench`, die Rolle
(`LEISTUNGSMODUL` oder `WINKELMODUL`), den Namen des Moduls (der NAME im
SETUP, sonst der BLE-Name), `FIRMWARE` und die Version, `JuWi made`, einen
Balken der Restzeit (cyan, in Schritten von 100ms kürzer) und eine
große Taste SETUP (cyan, dunkler Text). Die Taste ist am 1.85 240 ×
56px groß und der einzige Weg in SETUP. Sie steht die ganzen 10s, ob sich
ein Panel verbindet oder nicht: Eine Verbindung beendet den
Startbildschirm nicht. Nach den 10s führt er zur Startseite der Rolle; in
einer Rolle ohne Startseite bleibt er. Danach öffnet sich SETUP erst nach
einem Neustart (Aus- und Einschalten oder der Neustart des Updates). Ein
offenes SETUP bleibt offen, wenn sich ein Panel oder ein Telefon
verbindet.

| Bildschirm | Zeigt |
| --- | --- |
| ![Der Startbildschirm](img/de/rnode-boot.png) | 3s nach dem Start, POWER: die Wortmarke, Rolle, Name, FIRMWARE, JuWi made, der Balken, SETUP |
| ![Der Startbildschirm, verbunden](img/de/rnode-boot-linked.png) | ein Panel hat sich in den 10s verbunden: SETUP bleibt |

## Die POWER-Startseite

Drei Messwert-Karten wie bei MOTOR & ESC am Panel: SPANN., STROM und
LEIST., die Mittel der letzten 200ms, jede mit ihrem Farbstrich, der
tiefsten Spannung (`min`) oder dem höchsten Strom und der höchsten
Leistung (`max`) unter der Beschriftung und einem Balken: der Strom gegen
den Vollausschlag des INA228 (163,84mV oder 40,96mV über dem Shunt), die
Spannung gegen die erste Pack-Lesung von 1,00V oder mehr × 1,25, die
Leistung gegen ihr Produkt. Unter den Karten stehen mAh und Wh des Laufs
(CHARGE und ENERGY des INA228, gezählt ab dem Start des Laufs bei 5A für
100ms) und der heißeste TMP1075. Die Leiste hält MAX/MIN, eine Schaltfläche von 162px. SETUP steht nicht
auf der Startseite.

| Bildschirm | Zeigt |
| --- | --- |
| ![Die POWER-Startseite](img/de/rnode-meter.png) | ein Lauf an einem 6S-Pack, verbunden |
| ![Kein Sensor](img/de/rnode-no-sensor.png) | kein Fenster vom INA228 in den letzten 200ms: Striche und `KEIN SENSOR` in Bernstein, an USB |
| ![Nicht lesbar](img/de/rnode-not-readable.png) | der gespeicherte Shunt ist nicht lesbar: Striche ([Ein Shunt oder eine Adresse, die nicht lesbar sind](Nodes-setup-de.md#ein-shunt-oder-eine-adresse-die-nicht-lesbar-sind)) |
| ![MAX/MIN](img/de/rnode-extremes.png) | höchste (MAX) und tiefste (MIN) Spannung, Strom und Leistung; ZURÜCK geht zur Startseite; LÖSCHEN setzt die sechs und mAh und Wh des Laufs zurück |

## Die ANGLE-Startseite

Die Karte AUSSCHLAG zeigt den Winkel, den die Anzeige des Moduls liest,
mit einer Nachkommastelle und Vorzeichen, gegen den eigenen Nullpunkt des
Moduls, wenn einer gesetzt ist; darunter die BOGENSKALA und ein Balken
aus der Mitte, der bei BOGENSKALA (Vorgabe 45°) den Rand der Karte
erreicht, nach rechts bei positivem Winkel. Die Karte HINTERKANTE zeigt
den Weg der Hinterkante, LÄNGE x sin(Winkel), in mm, wie die RUDER-Anzeige
des Panels, und darunter die LÄNGE in Kraft. Der Tag trägt den Titel des
Moduls und seine Achse, `X` oder `Y`.

| LÄNGE in Kraft | Woher sie kommt |
| --- | --- |
| die RUDER-LÄNGE des Panels, 10 bis 500mm | solange ein Panel verbunden ist und eine gesendet hat (`RCNODE_OP_LENGTH`); nie im Modul gespeichert |
| die eigene LÄNGE des Moduls, 0 oder 10 bis 500mm | ohne Verbindung, oder solange das verbundene Panel keine hat (seine LÄNGE unter 10mm) |
| keine (0) | Striche und `LÄNGE FÜR mm EINGEBEN` in Bernstein |

Unter den Karten stehen bis zu drei Statuszeilen:

| Die Güte q des Scharniers um die Modulachse | Zeilen |
| --- | --- |
| 0,87g oder mehr | `SCHARNIER OK` in Grün |
| 0,50g bis 0,87g | `SCHARNIER STEIL 0.62g` in Bernstein; nach der Kalibrierung `SCHARNIER WAAGERECHT LEGEN` |
| unter 0,50g | `SCHARNIER ZU STEIL 0.31g` und `SCHARNIER WAAGERECHT LEGEN` in Rot, die Karten gedimmt |
| kein Frame in den letzten 100ms | Striche, kein Balken, `KEIN SENSOR` |

Ein Bereich wechselt erst 0,01g hinter seiner Schwelle: OK endet unter
0,86g und kommt ab 0,88g zurück; ZU STEIL beginnt unter 0,49g und endet
ab 0,51g. Ein q, das um 0,87g oder 0,50g pendelt, behält den gezeigten
Bereich.

`NICHT KALIBRIERT` steht in Bernstein, solange keine Kalibrierung gilt,
`AKKU SCHWACH 3.48V` in Bernstein bei einer Zelle unter 3,50V.

`ACHSE IM SETUP WÄHLEN` steht in Bernstein, solange das NVS die gespeicherte
MODULACHSE nicht zurückgibt. Das Modul dreht dann um X, der Titel des Bandes
endet mit `?`, MODULACHSE in MONTAGE zeigt `NICHT LESBAR`, und die Frames
tragen `RCNODE_ANF_UNCAL` wie ohne Kalibrierung: Ein Panel zeigt
`NICHT KALIBRIERT`, und RUDER AUTO startet nicht. Eine Kalibrierung beendet
das nicht, sondern X oder Y, in MONTAGE gewählt und gespeichert, oder eine
MODULACHSE über die Verbindung. SPEICHERN ohne eine Wahl lässt die Achse, wie
sie ist. Ein zweiter Eintrag hält fest, dass eine Achse gespeichert wurde: So
fällt eine beschädigte auf, die das NVS verwirft. Ist das ganze NVS gelöscht
oder die Flash-Seite mit beiden verloren, ist die Achse X wie bei einem neuen
Modul.

`FERNKALIBRIERUNG` steht als erste Zeile in der Akzentfarbe, solange eine
Zentrale über die Verbindung kalibriert
([Einstellungen und KALIBRIEREN von einer Zentrale](Nodes-angle-de.md#einstellungen-und-kalibrieren-von-einer-zentrale)).
`AUFWÄRMEN +0.4°C/min` steht danach in Bernstein, solange sich
das Modul nach dem Einschalten aufwärmt
([Das Aufwärmen](Nodes-angle-de.md#das-aufwärmen)): die Chiptemperatur des
QMI8658 ändert sich noch um mehr als 0.2°C/min, und der Offset des
Beschleunigungssensors wandert mit. Die Rate fehlt, solange weniger als
10 Temperaturwerte vorliegen. NULLPUNKT wartet auf das Aufwärmen: Tippen auf
NULLPUNKT zeigt 2s lang `NULLEN NACH AUFWÄRMEN` und die Rate und setzt
keinen Nullpunkt.

NULLPUNKT setzt die Anzeige des Moduls auf null, nur im RAM; die Frames
auf der Verbindung behalten die gemessenen Winkel. NULLPUNKT ist die eine
Schaltfläche der Leiste und immer zu sehen. `NULLPUNKT GESETZT`,
`NUR DIESE ANZEIGE` und `NICHT GESPEICHERT` stehen 2s in den Statuszeilen.
Solange ein Panel verbunden ist, hält das Panel den Nullpunkt: NULLPUNKT
ist gedimmt, ein Tipp darauf zeigt 2s `NULLPUNKT AM PANEL`, und ein
NULLPUNKT des Panels setzt den Nullpunkt der Anzeige sofort. Die Startseite
hat keine Taste SETUP und keine verborgene Taste: Kein Tipp auf das Glas
zeigt oder drückt etwas außer NULLPUNKT. Ein Popup der Selbsthaltung oder
der Update-Bildschirm über der Startseite nimmt seine Berührungen selbst.
`ang zero` und `ang cal` an der Konsole bleiben.

| Bildschirm | Zeigt |
| --- | --- |
| ![ANGLE, verbunden](img/de/rnode-angle.png) | +12,4° mit LÄNGE 60mm vom Panel: +12,9mm |
| ![ANGLE ohne Verbindung](img/de/rnode-angle-local.png) | -23,0°, -23,4mm, der Balken links der Mitte, `LOKAL` |
| ![Ein steiles Scharnier](img/de/rnode-angle-steep.png) | um Y, q 0,62g, nicht kalibriert |
| ![Ein zu steiles Scharnier](img/de/rnode-angle-too-steep.png) | q 0,31g: die Karten gedimmt |
| ![Keine LÄNGE](img/de/rnode-angle-no-length.png) | keine LÄNGE an beiden Enden |
| ![Die Achse ist nicht lesbar](img/de/rnode-angle-axis.png) | die gespeicherte MODULACHSE ist nicht lesbar: der Titel endet mit `?` |
| ![NULLPUNKT GESETZT](img/de/rnode-zero-set.png) | die 2s nach einem NULLPUNKT |
| ![NULLPUNKT abgelehnt](img/de/rnode-zero-panel.png) | NULLPUNKT mit Verbindung getippt |
| ![FERNKALIBRIERUNG](img/de/rnode-angle-remote.png) | eine Zentrale kalibriert |
| ![AUFWÄRMEN](img/de/rnode-angle-warming.png) | nach dem Einschalten: die Temperatur steigt um 0.4°C/min |
| ![NULLPUNKT beim Aufwärmen abgelehnt](img/de/rnode-zero-warming.png) | NULLPUNKT getippt, während das Modul sich aufwärmt |
| ![AKKU SCHWACH](img/de/rnode-battery-low.png) | die Zelle bei 3,48V: die Batterie bei 20% in Bernstein |

## SETUP

SETUP öffnet sich nur über die Taste des Startbildschirms
([Startbildschirm](#startbildschirm)), mit oder ohne verbundenes Panel.
Solange SETUP offen ist, wirbt das Modul nicht. SETUP ist ein Hub aus
Kacheln; eine Kachel öffnet eine Liste ihrer Einstellungen mit dem Wert
rechts; ein Tipp auf eine Zeile öffnet ihre Popup-Liste, ihr Ziffernfeld
oder ihre Tastatur. Jeder Bildschirm des SETUP hat ZURÜCK als Taste unten
links in der Leiste: eine Popup-Liste, ein Ziffernfeld oder eine Tastatur
geht zurück zu ihrer Liste (der Wert davor bleibt), eine Liste zum Hub,
der Hub zur Startseite. Der Tag nennt den Bildschirm und nimmt keine
Berührung.

| Rolle | Kachel | Zeilen |
| --- | --- | --- |
| beide | MODUL | ROLLE: LEISTUNG oder WINKEL; NAME |
| POWER | SENSOR | PLATINE: MATEK, XT90 oder EIGENE WERTE, eine Wahl für die drei Werte einer Messplatine ([Der INA228](Nodes-de.md#der-ina228)); INA228-ADRESSE: AUTO oder 0x40 bis 0x4F; SHUNT: 50 bis 10.000uΩ; SPANNUNGSFAKTOR: 1.000 bis 10.000, als 4030 für 4.030 getippt; STROMRICHTUNG: NORMAL oder UMGEKEHRT; INA228-MESSBEREICH: AUTO, FINE oder COARSE |
| POWER | LICHT | LICHT: AUS, LEISTUNG oder TEMPERATUR, der LED-Streifen an IO44 (Stecker J9 Pin 1), wie beim Anzeigemodul ([Der LED-Streifen](Nodes-setup-de.md#der-led-streifen)) |
| POWER | I2C-SCAN | die antwortenden Adressen von 0x08 bis 0x77: TCA9554 (0x20), PCF85063 (0x51) und QMI8658 (0x6B) des Boards mit Namen, INA228 und TMP1075 an ihren ID-Registern; ERNEUT scannt noch einmal |
| ANGLE | MONTAGE | MODULACHSE: X (die Linie von der USB-C-Buchse zum gegenüberliegenden Rand) oder Y (quer dazu), für den eigenen Bildschirm des Moduls; das Panel hat seine eigene ([Die zwei Einstellungen der Achse](Nodes-angle-de.md#die-zwei-einstellungen-der-achse)); LÄNGE: 0 (keine) oder 10 bis 500mm, die eigene des Moduls, ohne Verbindung benutzt; BOGENSKALA: 10, 20, 30, 45, 60 oder 90°, der Winkel, der den Balken füllt |
| ANGLE | ANZEIGE | DIMMEN NACH: AUS, 10, 30 oder 60s ohne Berührung oder Taste, dann 30% Hintergrundlicht; AUTO-AUS: AUS, 5, 10 oder 30min ohne Verbindung, Berührung oder Taste |
| ANGLE | KALIBRIEREN | die Kalibrierung in 6 Schritten (unten); die Kachel zeigt `KALIBRIERT` in Grün oder `NICHT KALIBRIERT` in Bernstein |

Eine Popup-Liste zeigt eine Zeile je Wert, den Wert, den das SETUP hält, mit Wort und Rand in Cyan; ein Tipp übernimmt einen Wert, ZURÜCK behält den
vorigen. Die 17 Werte der INA228-ADRESSE und die 6 der BOGENSKALA stehen
auf Seiten: Die Liste öffnet auf der Seite des geltenden Werts, und
`SEITE n` zeigt die nächste. Das Ziffernfeld hat die Tasten 7 8 9 DEL,
4 5 6 CLR, 1 2 3 0 und in der Leiste ZURÜCK und OK; es tippt bis zu 5
Ziffern; OK lehnt einen Wert außerhalb des unter den Tasten gezeigten
Bereichs ab und zeigt den Bereich in Bernstein. Die Tastatur hat 3 Seiten
zu 14 Zeichen: A bis N; O bis Z, `-` und `_`; 0 bis 9, `.` und LEER. Die
letzte Reihe hält ZURÜCK, die Seitentaste (sie nennt die nächste Seite:
`OPQ`, `123`, `ABC`), DEL und OK und steht auf jeder Seite. NAME nimmt
höchstens 16 Zeichen; OK entfernt die Leerzeichen an beiden Enden; ein
leerer NAME ist kein Name.

SPEICHERN auf dem Hub und auf jeder Liste speichert die Werte, die
abweichen, löscht höchste und tiefste Werte und den Lauf und bleibt: es ist cyan, solange ein Wert abweicht, sonst `GESPEICHERT` und gedimmt. Eine
neue ROLLE startet das Modul in ihr neu. ZURÜCK auf dem Hub mit
abweichenden Werten öffnet UNGESPEICHERTE ÄNDERUNGEN: jede Zeile als
`Name: gespeichert > jetzt`, und BLEIBEN (zurück zum Hub), VERWERFEN (zur
Startseite, die vorigen Werte) und SPEICHERN (speichern, dann zur
Startseite). 60s ohne Berührung verlassen SETUP ohne zu speichern; KALIBRIEREN
wartet. Ein Panel, das sich verbindet, verlässt SETUP nicht. MODULACHSE, LÄNGE und BOGENSKALA liegen
im NVS-Namensraum "ang" (Schlüssel "axis", "len", "arc"), AUTO-AUS und
DIMMEN NACH in "latch" ("autooff", "dim").

| Bildschirm | Zeigt |
| --- | --- |
| ![Der Hub](img/de/rnode-setup-hub.png) | der Hub der Rolle POWER, nichts zu speichern |
| ![Der Hub mit einer Änderung](img/de/rnode-setup-hub-dirty.png) | SPEICHERN in Cyan |
| ![Der ANGLE-Hub](img/de/rnode-setup-angle-hub.png) | der Hub der Rolle ANGLE |
| ![MODUL](img/de/rnode-setup-node.png) | ROLLE und NAME |
| ![SENSOR](img/de/rnode-setup-sensor.png) | PLATINE und INA228-ADRESSE; die übrigen vier Zeilen auf den Seiten, die SEITE n zeigt |
| ![Nicht lesbar](img/de/rnode-setup-not-readable.png) | die gespeicherte Adresse und der Shunt sind nicht lesbar |
| ![LICHT](img/de/rnode-setup-light.png) | LICHT |
| ![MONTAGE](img/de/rnode-setup-mount.png) | MODULACHSE, LÄNGE, BOGENSKALA |
| ![ANZEIGE](img/de/rnode-setup-screen.png) | DIMMEN NACH, AUTO-AUS |
| ![ROLLE](img/de/rnode-setup-role.png) | die Popup-Liste der ROLLE |
| ![PLATINE](img/de/rnode-setup-board.png) | die Popup-Liste von PLATINE auf XT90 |
| ![INA228-ADRESSE](img/de/rnode-setup-addr.png) | die Popup-Liste der INA228-ADRESSE auf 0x45, ihre Seite 3 |
| ![INA228-MESSBEREICH](img/de/rnode-setup-range.png) | die Popup-Liste des INA228-MESSBEREICHS |
| ![Die Werte von LICHT](img/de/rnode-setup-light-pick.png) | die Popup-Liste von LICHT |
| ![MODULACHSE](img/de/rnode-setup-axis.png) | die Popup-Liste der MODULACHSE |
| ![BOGENSKALA](img/de/rnode-setup-arc.png) | die Popup-Liste der BOGENSKALA auf 45° |
| ![DIMMEN NACH](img/de/rnode-setup-dim.png) | die Popup-Liste von DIMMEN NACH |
| ![SHUNT](img/de/rnode-setup-shunt.png) | das Ziffernfeld des SHUNT bei 125uΩ |
| ![SPANNUNGSFAKTOR](img/de/rnode-setup-factor.png) | das Ziffernfeld des SPANNUNGSFAKTORS bei 4.030 |
| ![SHUNT abgelehnt](img/de/rnode-setup-shunt-refused.png) | 20uΩ abgelehnt: der Bereich in Bernstein |
| ![LÄNGE](img/de/rnode-setup-length.png) | das Ziffernfeld der LÄNGE bei 55mm |
| ![NAME](img/de/rnode-setup-name.png) | die Tastatur des NAME, 4 Zeichen getippt |
| ![Die Ziffern des NAME](img/de/rnode-setup-name-digits.png) | die dritte Seite der Tastatur |
| ![I2C-SCAN](img/de/rnode-setup-scan.png) | I2C-SCAN des Board-Busses mit einem MATEK-INA228-Board und einem TMP1075 |
| ![UNGESPEICHERTE ÄNDERUNGEN](img/de/rnode-setup-leave.png) | zwei Änderungen, BLEIBEN, VERWERFEN, SPEICHERN |

## KALIBRIEREN

Offset (bis 100mg) und Skala (bis 6%) des Beschleunigungssensors werden
mit einer Kalibrierung in 6 Lagen herausgerechnet. Jeder Schritt verlangt
eine Seite des Boards nach oben, 2s still gehalten: DISPLAY OBEN, DISPLAY
UNTEN, USB-C OBEN, USB-C UNTEN, LINKE KANTE OBEN, RECHTE KANTE OBEN. Ein
Schritt-Bildschirm zeigt `SCHRITT 3 / 6`, sechs Punkte (grün die
erfassten Seiten, im Akzent der Schritt), die Seite, die nach oben gehört,
einen Balken der 2s Stillhalten und die Streuung der gehaltenen Zeit.

Still heißt: Die Mittel der 40ms-Blöcke des Schritts (2 Frames, etwa 10
Messwerte bei 250Hz) liegen auf jeder Achse höchstens 8mg auseinander. Ein
einzelner Rohwert entscheidet das nicht: bei den 200µg/√Hz des
Datenblatts mit eingeschaltetem 9,1Hz-Tiefpass streuen die Rohwerte von
2s um etwa 5mg, bei einem stärker rauschenden Bauteil mehr. Die
Host-Suite simuliert den Tiefpass mit weißem Rauschen davor von 2,24mg
rms (Datenblatt) und 3mg rms: jede von 200 Seiten beim ersten Versuch
erfasst; 5mg rms: 199; 6mg: 182; 8mg: 25. Das echte Rauschen des Bauteils
ist nicht gemessen. Handzittern von 4 bis 12Hz behält in einem
40ms-Mittel 66% bis 97% seiner Amplitude: 20mg Zittern streut die Mittel
über 26mg. Ein einzelner Messwert bis etwa 60mg daneben verschiebt das
Mittel seines Blocks um unter 6mg und geht in die Seite ein. Beim
Erfassen kommt der letzte Block des Schritts in die Prüfung, sobald er
die Hälfte der Messwerte eines Blocks hält; ein Stoß in den letzten 40ms
beginnt den Schritt also neu, ein kürzerer letzter Block wartet auf den
nächsten Stapel. Ein Schritt beginnt auch
neu, wenn 100ms (5 Frames) kein Messwert kommt. 1s nach einem Neubeginn
zeigt die Zeile unter dem Balken in Bernstein den Grund: `BEWEGT 11mg` (die
Streuung der Mittel, die ihn auslöste) oder `KEINE MESSWERTE`; der Balken
zeigt das neue Fenster ab 0. Während sich das Modul aufwärmt
([Das Aufwärmen](Nodes-angle-de.md#das-aufwärmen)) beginnt der Schritt alle
20ms neu, und die Zeile zeigt `AUFWÄRMEN +0.4°C/min` in Bernstein: keine
Seite wird aus einem wandernden Offset erfasst. Eine still liegende Seite wird 2,0s nach
ihrem ersten Messwert erfasst, dazu bis zu ein 20ms-Takt des Bildschirms.
Eine erfasste
Seite zeigt das |g| ihres Mittels, den Balken in Grün und die nächste
Seite, und WEITER leuchtet. WEITER
nach der sechsten löst Offset und Skala je Achse und lehnt ein Ergebnis
ab, dessen kalibriertes |g| einer Seite mehr als 2% von 1,000g abweicht.
Eine übernommene Kalibrierung gilt sofort und bleibt im NVS (Namensraum
"ang", Schlüssel "cal"); die Frames tragen `RCNODE_ANF_UNCAL`, bis eine
gilt. ZURÜCK, die Taste unten links, beendet KALIBRIEREN bei jedem Schritt
und behält die Kalibrierung davor. Das Ergebnis zeigt |g| jeder Seite, `ÜBERNOMMEN` und
`GESPEICHERT` mit FERTIG, oder `ABGELEHNT` und `NEU KALIBRIEREN` mit
ERNEUT und FERTIG.

Eine gedruckte Platte hält Modul, Gehäuse und Klammer in jeder der 6
Lagen: `lcd185_cal_plate` ([STEP](../hardware/mechanical/models/casing/lcd185_cal_plate.step),
[STL](../hardware/mechanical/models/casing/lcd185_cal_plate.stl),
[Die Kalibrierplatte](Nodes-angle-de.md#die-kalibrierplatte)),
6 Mulden, in der Reihenfolge der Schritte nummeriert und mit den Namen der
Schritte graviert. Das Modul liegt die 2s in seiner Mulde und wird zum
Tippen auf WEITER herausgehoben, außer in Mulde 1, wo das Glas über der
Platte steht.

Ein Stapel Messwerte (ein 20ms-Frame) geht nur in einen Schritt ein, wenn
das |g| jedes Messwerts zwischen 0,5g und 1,5g liegt und jeder Messwert
dieselbe stärkste Achse mit demselben Vorzeichen hat wie der erste des
Stapels und wie die gehaltene Achse. Eine neue stärkste Achse gilt, wenn
3 Stapel in Folge (60ms) sie zeigen, wie beim Drehen auf die nächste
Seite. Ein Messwert, der 1 oder 3 Byte versetzt in seinem 6-Byte-Rahmen
gelesen wird, setzt das hohe Byte einer Achse mit dem niedrigen der
nächsten zusammen: bei einem still liegenden Modul verlässt sein |g| das
Band. Ein Lesen 2 oder 4 Byte versetzt vertauscht die Achsen: seine
ersten 2 Stapel werden zurückgehalten, ein dritter in Folge geht durch
wie eine Drehung. Die Konsolenzeile zählt die zurückgehaltenen
Stapel (`cal drops`) und die FIFO-Resets (`FIFO resets`, eine Byte-Zahl,
die keine ganzen Messwerte ergibt). `ang raw` gibt die nächsten 20 Stapel
so aus, wie sie gelesen wurden
([Die Bench-Konsole](BenchConsole-de.md#die-rohwerte-des-winkelmoduls-ang-raw)).

| Bildschirm | Zeigt |
| --- | --- |
| ![Ein Schritt läuft](img/de/rnode-cal-step.png) | Schritt 3, USB-C OBEN, 1,2s von 2s still gehalten |
| ![Ein Schritt neu begonnen](img/de/rnode-cal-moved.png) | Schritt 3 vor 0,3s neu begonnen: `BEWEGT 11mg` in Bernstein |
| ![Ein Schritt beim Aufwärmen](img/de/rnode-cal-warming.png) | Schritt 3, während sich das Modul aufwärmt: keine Seite wird erfasst |
| ![Ein Schritt erfasst](img/de/rnode-cal-taken.png) | die Seite erfasst: ihr \|g\|, die nächste Seite, WEITER |
| ![Ein Kantenschritt](img/de/rnode-cal-edge.png) | Schritt 5 erfasst: LINKE KANTE OBEN, danach RECHTE KANTE OBEN |
| ![Das Ergebnis](img/de/rnode-cal-result.png) | \|g\| jeder Seite kalibriert, ÜBERNOMMEN, GESPEICHERT |
| ![Abgelehnt](img/de/rnode-cal-refused.png) | ABGELEHNT: ERNEUT oder FERTIG |

## Die Popups der Selbsthaltung

Die Meldungen der Selbsthaltung erscheinen in beiden Rollen als Popups über
jedem Bildschirm, auch über dem Update: ein Ring entlang des Glases in der
Farbe der Meldung und der Titel des Moduls oben. Die PWR-Taste 5s
gehalten warnt; ab 5s losgelassen fragt sie AUSSCHALTEN?; bis 10s
weitergehalten löst sie die Bindung: das Modul sendet STATUS mit
`RCNODE_ST_UNBIND`, das verbundene Panel vergisst das Modul wie bei
seinem eigenen Lösen, und das Modul beendet die Verbindung 300ms später
und wirbt wieder. Ein Panel, das diesen STATUS verpasst, verbindet das
Modul nach dem Ende wieder. In AUSSCHALTEN? schaltet ein Tipp auf AUS das
Modul aus wie das AUS der Taste, ein Tipp auf AN LASSEN lässt es an; die
Taste nimmt die umrahmte Antwort (AN LASSEN, wenn das Popup aufgeht), und
10s ohne Antwort nehmen AN LASSEN. Solange ein Popup steht, zählt kein
anderer Tipp. Der LED-Streifen bekommt sein Aus-Bild, bevor die
Selbsthaltung gelöst wird.

| Bildschirm | Zeigt |
| --- | --- |
| ![Die Warnung des Ausschaltens](img/de/rnode-off-warn.png) | die PWR-Taste 5s gehalten: Ring und Text blinken rot, 500ms an und 500ms dunkel |
| ![AUSSCHALTEN?](img/de/rnode-off-ask.png) | ab 5s losgelassen: AN LASSEN umrahmt, die Sekunden bis zum Ende |
| ![AKKU LEER](img/de/rnode-battery-empty.png) | unter 3,30V bei drei Lesungen in Folge: 2s, dann wird die Selbsthaltung gelöst |
| ![AN USB](img/de/rnode-on-usb.png) | AUS an USB: das Board bleibt versorgt |
| ![SCHALTET AUS](img/de/rnode-switching-off.png) | die Selbsthaltung gelöst |
| ![Das Update](img/de/rnode-update-ask.png) | ein Firmware-Update über Bluetooth LE: die BOOT-Taste (IO0) 1s gehalten nimmt es innerhalb von 30s an; ohne Halten ist es abgelehnt |
| ![Das laufende Update](img/de/rnode-update-send.png) | die Übertragung bei 42% |

## Flashen über USB

Der USB-Serial/JTAG-Port des Moduls ist die Buchse J3. BOOT ist IO0. Bei
einem Board ohne rcbench-Firmware stecke das Kabel ganz ein, halte BOOT,
drücke RST und lass es los, lass BOOT los. Der Build ist der des Servo Moduls
([Bauen und Flashen](Nodes-de.md#bauen-und-flashen)) mit `-B build-ws185` und
`sdkconfig.defaults;sdkconfig.ws185`. Der CI-Job "Node image" nennt das
Merged-Image `rcbench-node-ws185-merged-<version>.bin`. Ein Release enthält
es mit seiner `.sig`-Datei, und der [Web-Flasher](../flasher/README.md) führt
es als Rundmodul. Es wird bei 0x0 geschrieben. Ein Release enthält auch
das Application-Image `rcbench-node-ws185-<version>.bin` mit seiner
`.sig`-Datei, die Datei, die ein Panel für das Update des Moduls über
Bluetooth LE nennt.

## Aktuelle Einschränkungen

- Ein Panel, das den STATUS des Lösens verpasst, verbindet das Modul nach
  dem Ende der Verbindung wieder.
- Das Datum der Kalibrierung ist die Laufzeit des Moduls in Sekunden: die
  RTC (Echtzeituhr) PCF85063 wird nicht gelesen.
- Die Tastatur zeigt 14 ihrer 40 Zeichen auf einmal: der Kreis fasst 18
  Tasten von 7,3mm.
