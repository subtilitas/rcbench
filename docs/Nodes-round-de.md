# Die Gesichter des runden Knotens

<sub>[English](Nodes-round.md) · **Deutsch**</sub>

Der runde Knoten ist das Knoten-Image auf dem Waveshare
ESP32-S3-Touch-LCD-1.85 Rev2.1: ein ESP32-S3R8 mit rundem ST77916-Display
von 360 × 360 Pixeln, einem CST816-Touch-Controller, einer QMI8658-IMU
(inertiale Messeinheit) und einer einzelligen LiPo hinter einer
Selbsthaltung. Das Board-Byte von INFO ist 3. Seine Rolle ist POWER (die
Vorgabe) oder ANGLE, gewählt im eigenen SETUP oder mit `role pwr` /
`role ang` auf der Konsole; ein Wechsel startet den Knoten neu. In der
Rolle POWER liest er den INA228 an Stecker J7 (Pin 1 SCL IO10, Pin 2 SDA
IO11, Pin 3 3,3V, Pin 4 GND) und bedient das Panel wie der
Leistungsknoten ([Die Sensorknoten](Nodes-de.md)). In der Rolle ANGLE
liest er den Ausschlag eines Ruders aus seinem QMI8658 und sendet ihn als
Winkelknoten an das Panel. Diese Seite beschreibt seine Gesichter in
beiden Rollen, seine Touch-Zonen, sein eigenes SETUP und das KALIBRIEREN
in 6 Schritten. Eine Meldung der Selbsthaltung (Warnung und Auswahl des
Ausschaltens, AKKU LEER, AN USB) geht in beiden Rollen vor.

| Teil | Wo |
| --- | --- |
| Zustand und Szenen der Gesichter: Start, METER, EXTREMES, ANGLE, SETUP, KALIBRIEREN, Update, unter der Host-Suite | `firmware/node/main/node_rface.c` |
| die ANGLE-Gesichter, die Gesichter von KALIBRIEREN und die Meldungen der Selbsthaltung, unter der Host-Suite | `firmware/node/main/node_aface.c` |
| die Winkelrolle: Messwerte, NULLPUNKT, LÄNGE, die Einstellungen, die Kalibrierung | `firmware/node/main/node_ang.c` |
| der Anzeige-Task: die Touch-Zonen, die Werte, das Bild | `firmware/node/main/node_rdisp.c` |
| die Touch-Zonen, unter der Host-Suite | `shared/dial/dial_rtouch.c` |
| das Zeichnen bei 360 × 360, unter der Host-Suite | `shared/dial/dk518_draw.c` |
| das Hochfahren des Boards, das Bild, die PWR-Taste | `firmware/node/main/node_ws185.c` |
| die eingecheckten Gesichter | `tools/render_rnode.py`, `docs/img/de/rnode-*.png` |

## Gesichter

Die Gesichter sind die runde Oberfläche des Dials
(`dk518_render_scene()`), gebaut aus den eigenen Messwerten des Knotens.
Jeder Text liegt innerhalb von Radius 150 um die Mitte, jeder Messwert in
seiner Zelle (`test_node_rface`, Englisch und Deutsch). Jedes Gesicht außer
dem Update trägt den Titel (der NAME des Knotens, sonst die Rolle und die
letzten 4 Zeichen des BLE-Namens, `LEISTUNG-3A10`), die Pille `PANEL` mit
verbundenem Panel und sonst `LOKAL`, die Balken aus dem RSSI der
Verbindung (Empfangsfeldstärke: 4 Balken ab -60dBm, 3 ab -70dBm, 2 ab
-80dBm, sonst 1) und die Batterie: die Ladung der Zelle von 3,30V (0%) bis
4,20V (100%), oder `USB` bei einer Lesung unter 1,00V.

| Gesicht | Inhalt |
| --- | --- |
| ![Das Startgesicht](img/de/rnode-boot.png) | 10s nach dem Start: Board, Rolle, BLE-Name, Firmware, die Restzeit als Ring in Schritten von 100ms; `DRÜCKEN: SETUP` solange kein Panel verbunden ist. Eine Verbindung oder das Ende der 10s führt zu METER, in der Rolle ANGLE zum ANGLE-Gesicht |
| ![METER](img/de/rnode-meter.png) | SPANN., STROM, LEIST. (die Mittel der letzten 200ms), VERBR. in mAh und ENERGIE in Wh (die Summen des Laufs aus CHARGE und ENERGY des INA228, gezählt ab dem Start des Laufs bei 5A für 100ms), TEMP (der heißeste TMP1075). Ringe: der Strom gegen den Vollausschlag des INA228 (163,84mV oder 40,96mV über dem Shunt), gegen den Uhrzeigersinn bei negativem Strom; die Spannung gegen die erste Pack-Lesung von 1,00V oder mehr × 1,25; die Leistung gegen ihr Produkt |
| ![METER ohne Sensor](img/de/rnode-no-sensor.png) | kein Fenster vom INA228 in den letzten 200ms: Striche und `KEIN SENSOR` |
| ![EXTREMES](img/de/rnode-extremes.png) | Spannung, Strom und Leistung, höchster (MAX) und tiefster (MIN) Wert. Ein DRÜCKEN setzt die sechs und mAh und Wh des Laufs zurück |
| ![Das Update](img/de/rnode-update-ask.png) | ein Firmware-Update über Bluetooth LE: die BOOT-Taste (IO0) 1s gehalten nimmt es innerhalb von 30s an; ohne Halten ist es abgelehnt |

Ein Gesicht, dessen Inhalt sich geändert hat, wird ganz gezeichnet und ganz
gesendet: 259.200 Byte auf dem QSPI-Bus (Quad Serial Peripheral Interface)
bei 40MHz, etwa 13ms. METER ändert sich höchstens 5-mal pro Sekunde.

## Das ANGLE-Gesicht

Das ANGLE-Gesicht zeigt den Ausschlag, den die Anzeige des Knotens liest,
mit einer Nachkommastelle und Vorzeichen, gegen den eigenen Nullpunkt des
Knotens, wenn einer gesetzt ist. Darunter der Weg der Hinterkante,
LÄNGE x sin(Winkel), in mm, wie in der RUDER-Anzeige des Panels. Ring 0
läuft von 12 Uhr, im Uhrzeigersinn bei positivem und gegen den
Uhrzeigersinn bei negativem Winkel: eine halbe Umdrehung bei BOGENSKALA
(Vorgabe 45°) und nicht weiter. Der Titel trägt die Knotenachse, `X` oder
`Y`.

| LÄNGE in Kraft | Woher sie kommt |
| --- | --- |
| die RUDER-LÄNGE des Panels, 10 bis 500mm | solange ein Panel verbunden ist und eine gesendet hat (`RCNODE_OP_LENGTH`); nie im Knoten gespeichert |
| die eigene LÄNGE des Knotens, 0 oder 10 bis 500mm | ohne Verbindung, oder solange das verbundene Panel keine hat (seine LÄNGE unter 10mm) |
| keine (0) | `LÄNGE FÜR mm EINGEBEN` statt des Wegs; der zweite Hinweis zeigt mit Verbindung `SETUP > LÄNGE` |

| Die Güte q des Scharniers um die Knotenachse | Gesicht |
| --- | --- |
| 0,87g oder mehr | `SCHARNIER OK` in Grün |
| 0,50g bis 0,87g | `SCHARNIER STEIL 0.62g` in Bernstein, nach der Kalibrierung `SCHARNIER WAAGERECHT` in Bernstein |
| unter 0,50g | `SCHARNIER ZU STEIL 0.31g` in Rot, die Zahl gedimmt, der Ring rot, `SCHARNIER WAAGERECHT` |
| kein Frame in den letzten 100ms | `--`, kein Bogen, `KEIN SENSOR` |

`NICHT KALIBRIERT` steht in Bernstein, solange keine Kalibrierung gilt. Die
Zelle unter 3,50V fügt `AKKU SCHWACH 3.48V` in Bernstein unter der Zeile
eines steilen Scharniers an. Der zweite Hinweis zeigt mit Verbindung
`LÄNGE 60mm` und ohne Verbindung `HALTEN: NULLPUNKT`.

NULLPUNKT: die Mitte 1.000ms gehalten setzt die Anzeige des Knotens auf
null, nur im RAM; die Frames auf der Verbindung behalten die gemessenen
Winkel. Der Fortschritt eines Haltens zeigt sich ab 200ms als zweiter Ring
innerhalb des Winkelrings, der sich über die 1.000ms füllt, mit
`ZUM NULLEN HALTEN` und der gehaltenen Zeit; jedes Halten am runden
Knoten, auch in SETUP und KALIBRIEREN, zeigt denselben Ring.
`NULLPUNKT GESETZT`, `NUR DIESE ANZEIGE` und `NICHT GESPEICHERT` stehen
danach 2s. Solange ein Panel verbunden ist, hält das Panel den Nullpunkt:
das Halten zeigt 2s `NULLPUNKT AM PANEL` in Bernstein, und ein NULLPUNKT
des Panels setzt den Nullpunkt der Anzeige sofort. Ein DRÜCKEN auf dem
ANGLE-Gesicht öffnet SETUP, solange kein Panel verbunden ist.

| Gesicht | Zeigt |
| --- | --- |
| ![ANGLE, verbunden](img/de/rnode-angle.png) | +12,4° mit LÄNGE 60mm vom Panel: +12,9mm, der Ring im Uhrzeigersinn |
| ![ANGLE ohne Verbindung](img/de/rnode-angle-local.png) | -23,0°, -23,4mm, der Ring gegen den Uhrzeigersinn, `LOKAL`, `HALTEN: NULLPUNKT` |
| ![Ein steiles Scharnier](img/de/rnode-angle-steep.png) | um Y, q 0,62g, nicht kalibriert |
| ![Ein zu steiles Scharnier](img/de/rnode-angle-too-steep.png) | q 0,31g: die Zahl gedimmt, der Ring rot |
| ![Keine LÄNGE](img/de/rnode-angle-no-length.png) | keine LÄNGE an beiden Enden |
| ![NULLPUNKT gehalten](img/de/rnode-zero-hold.png) | die Mitte 600ms gehalten: der zweite Ring bei 0,6 Umdrehungen |
| ![NULLPUNKT GESETZT](img/de/rnode-zero-set.png) | die 2s nach einem NULLPUNKT |
| ![NULLPUNKT abgelehnt](img/de/rnode-zero-panel.png) | ein Halten mit Verbindung |
| ![AKKU SCHWACH](img/de/rnode-battery-low.png) | die Zelle bei 3,48V: die Batterie bei 20% in Bernstein |

## Die Meldungen der Selbsthaltung

Die Meldungen der Selbsthaltung nehmen in beiden Rollen den Bildschirm
über jedem Gesicht ein, auch über dem Update. Die PWR-Taste 5s gehalten
warnt; ab 5s losgelassen fragt sie AUS / AN LASSEN; weiter bis 10s
gehalten löst sie die Bindung: der Knoten sendet STATUS mit
`RCNODE_ST_UNBIND`, das verbundene Panel vergisst den Knoten wie bei
seinem eigenen Lösen, und der Knoten beendet die Verbindung 300ms später
und wirbt wieder. Ein Panel, das diesen STATUS verpasst, verbindet den
Knoten nach dem Ende wieder.

| Gesicht | Zeigt |
| --- | --- |
| ![Die Warnung des Ausschaltens](img/de/rnode-off-warn.png) | die PWR-Taste 5s gehalten: das Gesicht blinkt rot, 500ms an und 500ms dunkel |
| ![AUS oder AN LASSEN](img/de/rnode-off-ask.png) | ab 5s losgelassen: die fokussierte Wahl in Klammern, AN LASSEN nach 10s |
| ![AKKU LEER](img/de/rnode-battery-empty.png) | unter 3,30V drei Lesungen hintereinander: 2s, dann wird die Selbsthaltung losgelassen |
| ![AN USB](img/de/rnode-on-usb.png) | AUS an USB: das Board bleibt versorgt |

## Touch-Zonen

Das Glas ist in drei Spalten geteilt, dort wo eine Berührung beginnt: das
linke Drittel (x unter 120) ist eine Raste gegen den Uhrzeigersinn, das
rechte Drittel (x über 240) eine Raste im Uhrzeigersinn, die Mitte ein
DRÜCKEN beim Loslassen, 1.000ms gehalten ein HALTEN. Eine Seite 500ms
gehalten wiederholt alle 150ms eine Raste. Eine Berührung, die mehr als
30px wandert, gibt nichts. Auf METER und EXTREMES wechselt eine Raste
zwischen beiden. Der CST816 sitzt an einem eigenen I2C-Bus (IO1 SDA, IO3
SCL) auf 0x15, wird alle 20ms gelesen, und sein automatischer Schlaf wird
beim Start abgeschaltet. Das Ausschalten mit der PWR-Taste und die
Abschaltung bei leerer Zelle gehören der Selbsthaltung
(`shared/ncore/ncore_latch.c`). Jede Berührung zählt für ihr Dimmen und
AUTO OFF als Aktivität; solange ihre Auswahl AUS / AN LASSEN steht,
bewegt ein Tippen auf eine Seite den Fokus und die Gesichter nehmen keine
Berührung an. Der LED-Streifen bekommt sein Bild mit allem aus, bevor die
Selbsthaltung losgelassen wird.

## SETUP am runden Knoten

| Zeile | Werte |
| --- | --- |
| ROLLE | LEISTUNG (POWER) oder WINKEL (ANGLE); SPEICHERN startet den Knoten in einer neuen Rolle neu |
| NAME | ein Zeichen nach dem anderen: eine Raste geht durch ENDE, A bis Z, 0 bis 9, `-`, `_`, `.` und LEER; ein DRÜCKEN behält das Zeichen, ein DRÜCKEN auf ENDE beendet den Namen; höchstens 16 Zeichen; Leerzeichen an beiden Enden fallen weg |
| INA228-ADRESSE | AUTO oder 0x40 bis 0x4F |
| SHUNT | 50 bis 10.000µΩ; der Schritt einer Raste ist 5µΩ unter 200µΩ, 10µΩ unter 1.000µΩ, 50µΩ unter 5.000µΩ, 100µΩ darüber |
| INA228-MESSBEREICH | AUTO, FINE oder COARSE |
| LICHT | AUS, LEISTUNG oder TEMPERATUR: der LED-Streifen an IO44 (Stecker J9 Pin 1), wie beim Anzeigeknoten ([Der LED-Streifen](Nodes-setup-de.md#der-led-streifen)) |
| I2C-SCAN | die antwortenden Adressen von 0x08 bis 0x77; die eigenen Teile des Boards TCA9554 (0x20), PCF85063 (0x51) und QMI8658 (0x6B) mit Namen, INA228 und TMP1075 an ihren ID-Registern |
| KNOTENACHSE | ANGLE: X (die Linie von der USB-C-Buchse zum gegenüberliegenden Rand) oder Y (quer dazu): die Richtung des Scharniers auf dem Board |
| LÄNGE | ANGLE: 0 (keine) oder 10 bis 500mm, eine Raste 1mm bis 100mm und 5mm darüber; die eigene des Knotens, ohne Verbindung genutzt |
| BOGENSKALA | ANGLE: 10, 20, 30, 45, 60 oder 90°: der Winkel, der eine halbe Umdrehung des Rings füllt |
| AUTO-AUS | ANGLE: AUS, 5, 10 oder 30min ohne Verbindung, Berührung oder Taste |
| DIMMEN NACH | ANGLE: AUS, 10, 30 oder 60s ohne Berührung oder Taste, dann 30% Hintergrundlicht |
| AUSRICHTUNG | ANGLE, nur beim C6-1.47: HOCHFORMAT, USB-C LINKS oder USB-C RECHTS ([Ausrichtung](Nodes-c6147-de.md#ausrichtung)); der 1.85 hat diese Zeile nicht |
| KALIBRIEREN | ANGLE: die Kalibrierung in 6 Schritten (unten); der Wert zeigt `KALIBRIERT` oder `NICHT KALIBRIERT` |
| SPEICHERN | speichert die Werte, löscht höchste und tiefste Werte und den Lauf, geht zu METER, in der Rolle ANGLE zum ANGLE-Gesicht |

SETUP öffnet mit einem DRÜCKEN auf dem Startgesicht, solange kein Panel
verbunden ist. Eine Raste bewegt den Fokus; der Wert der fokussierten
Zeile steht unter der Liste. Ein DRÜCKEN öffnet die Zeile; ein HALTEN
verlässt SETUP ohne Speichern. In einer Auswahlliste nimmt ein DRÜCKEN den
fokussierten Wert und ein HALTEN behält den vorigen. Solange SETUP offen
ist, wirbt der Knoten nicht; 60s ohne Berührung verlassen es, außer in
KALIBRIEREN. Das SETUP der Rolle POWER hält ROLLE, NAME, INA228-ADRESSE,
SHUNT, INA228-MESSBEREICH, LICHT, I2C-SCAN und SPEICHERN; das der Rolle
ANGLE ROLLE, NAME, KNOTENACHSE, LÄNGE, BOGENSKALA, AUTO-AUS, DIMMEN NACH,
KALIBRIEREN und SPEICHERN. KNOTENACHSE, LÄNGE und BOGENSKALA liegen im
NVS-Namensraum "ang" (Schlüssel "axis", "len", "arc"), AUTO-AUS und
DIMMEN NACH in "latch" ("autooff", "dim").

| Gesicht | Zeigt |
| --- | --- |
| ![Die Liste von SETUP](img/de/rnode-setup-list.png) | die Liste auf SHUNT mit seinem Wert |
| ![ROLLE](img/de/rnode-setup-role.png) | die Auswahl von ROLLE |
| ![INA228-ADRESSE](img/de/rnode-setup-addr.png) | die Auswahl von INA228-ADRESSE auf 0x45 |
| ![SHUNT](img/de/rnode-setup-shunt.png) | SHUNT bei 125µΩ: Bereich, Schritt, der Wert davor |
| ![NAME](img/de/rnode-setup-name.png) | NAME 4 Zeichen in `F5B-PACK` |
| ![I2C-SCAN](img/de/rnode-setup-scan.png) | I2C-SCAN des Busses des Boards mit einem MATEK-INA228-Board und einem TMP1075 |
| ![Das ANGLE-SETUP](img/de/rnode-angle-setup.png) | die Liste der Rolle ANGLE auf LÄNGE mit ihrem Wert |
| ![LÄNGE](img/de/rnode-angle-length.png) | LÄNGE bei 55mm, 60mm davor |

## KALIBRIEREN

Versatz (bis 100mg) und Skala (bis 6%) des Accelerometers nimmt eine
Kalibrierung in 6 Lagen heraus. Jeder Schritt verlangt eine Seite des
Boards nach oben, 2s still gehalten mit einer Streuung unter 5mg:
DISPLAY OBEN, DISPLAY UNTEN, USB-C OBEN, USB-C UNTEN, LINKE KANTE OBEN,
RECHTE KANTE OBEN. Ein Ring füllt sich über die 2s, die gemessene Streuung
steht darunter, und 6 Randstriche zeigen den Schritt. Eine Bewegung
beginnt den Schritt neu. Eine erfasste Seite zeigt das |g| ihres Mittels
und die nächste Seite; ein DRÜCKEN geht weiter. Nach der sechsten löst der
Knoten Versatz und Skala je Achse und lehnt ein Ergebnis ab, dessen
kalibriertes |g| einer Seite um mehr als 2% von 1,000g abweicht. Eine
übernommene Kalibrierung gilt sofort und liegt im NVS (Namensraum "ang",
Schlüssel "cal"); bis dahin tragen die Frames `RCNODE_ANF_UNCAL`. Ein
HALTEN beendet KALIBRIEREN in jedem Schritt und behält die Kalibrierung
davor.

| Gesicht | Zeigt |
| --- | --- |
| ![Ein Schritt läuft](img/de/rnode-cal-step.png) | Schritt 3, USB-C OBEN, 1,2s von 2s still gehalten |
| ![Ein Schritt erfasst](img/de/rnode-cal-taken.png) | die Seite erfasst: ihr \|g\| und die nächste Seite |
| ![Das Ergebnis](img/de/rnode-cal-result.png) | \|g\| jeder Seite kalibriert, ÜBERNOMMEN, GESPEICHERT |

## Flashen über USB

Der USB-Serial/JTAG-Port des Knotens ist die Buchse J3. BOOT ist IO0: Bei
einem Board ohne rcbench-Firmware halte die Taste, während das Kabel
eingesteckt wird. Der Build ist der des Servoknotens
([Bauen und Flashen](Nodes-de.md#bauen-und-flashen)) mit `-B build-ws185` und
`sdkconfig.defaults;sdkconfig.ws185`. Der CI-Job "Node image" nennt das
Merged-Image `rcbench-node-ws185-merged-<version>.bin`. Ein Release enthält
es mit seiner `.sig`-Datei, und der [Web-Flasher](../flasher/README.md) führt
es als Rundknoten. Es wird bei 0x0 geschrieben. Ein Release enthält auch
das Application-Image `rcbench-node-ws185-<version>.bin` mit seiner
`.sig`-Datei, die Datei, die ein Panel für das Update des Knotens über
Bluetooth LE nennt.

## Aktuelle Einschränkungen

- Die Gesichter, die Touch-Zonen, die Farben, die Ausrichtung des CST816
  zum Glas und die Zeit eines ganzen Bildes auf dem QSPI-Bus sind noch
  nicht auf Hardware gelaufen.
- Ein NAME von 16 Zeichen zeigt seine ersten 15 im Titel; auf dem
  ANGLE-Gesicht seine ersten 13 neben der Achse.
- Ein Panel, das den STATUS des Lösens verpasst, verbindet den Knoten nach
  dem Ende der Verbindung wieder.
- Das Datum der Kalibrierung ist die Laufzeit des Knotens in Sekunden: die
  RTC (Echtzeituhr) PCF85063 wird nicht gelesen.
