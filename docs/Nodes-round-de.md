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
Leistungsknoten ([Die Sensorknoten](Nodes-de.md)). Diese Seite beschreibt
seine Gesichter in der Rolle POWER, seine Touch-Zonen und sein eigenes
SETUP. In der Rolle ANGLE hält die Anzeige der Winkelrolle den
Bildschirm; ein Tippen in die Mitte öffnet dort SETUP, solange kein Panel
verbunden ist, ROLLE eingeschlossen, und die Anzeige kehrt zurück, wenn
SETUP endet. Eine Meldung der Selbsthaltung (Warnung und Auswahl des
Ausschaltens, BATTERY EMPTY, ON USB) geht in beiden Rollen vor.

| Teil | Wo |
| --- | --- |
| Zustand und Szenen der Gesichter: Start, METER, EXTREMES, SETUP, Update, unter der Host-Suite | `firmware/node/main/node_rface.c` |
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
| ![Das Startgesicht](img/de/rnode-boot.png) | 10s nach dem Start: Board, Rolle, BLE-Name, Firmware, die Restzeit als Ring in Schritten von 100ms; `DRÜCKEN: SETUP` solange kein Panel verbunden ist. Eine Verbindung oder das Ende der 10s führt zu METER |
| ![METER](img/de/rnode-meter.png) | SPANN., STROM, LEIST. (die Mittel der letzten 200ms), VERBR. in mAh und ENERGIE in Wh (die Summen des Laufs aus CHARGE und ENERGY des INA228, gezählt ab dem Start des Laufs bei 5A für 100ms), TEMP (der heißeste TMP1075). Ringe: der Strom gegen den Vollausschlag des INA228 (163,84mV oder 40,96mV über dem Shunt), gegen den Uhrzeigersinn bei negativem Strom; die Spannung gegen die erste Pack-Lesung von 1,00V oder mehr × 1,25; die Leistung gegen ihr Produkt |
| ![METER ohne Sensor](img/de/rnode-no-sensor.png) | kein Fenster vom INA228 in den letzten 200ms: Striche und `KEIN SENSOR` |
| ![EXTREMES](img/de/rnode-extremes.png) | Spannung, Strom und Leistung, höchster (MAX) und tiefster (MIN) Wert. Ein DRÜCKEN setzt die sechs und mAh und Wh des Laufs zurück |
| ![Das Update](img/de/rnode-update-ask.png) | ein Firmware-Update über Bluetooth LE: die BOOT-Taste (IO0) 1s gehalten nimmt es innerhalb von 30s an; ohne Halten ist es abgelehnt |

Ein Gesicht, dessen Inhalt sich geändert hat, wird ganz gezeichnet und ganz
gesendet: 259.200 Byte auf dem QSPI-Bus (Quad Serial Peripheral Interface)
bei 40MHz, etwa 13ms. METER ändert sich höchstens 5-mal pro Sekunde.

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
| SPEICHERN | speichert die Werte, löscht höchste und tiefste Werte und den Lauf, geht zu METER |

SETUP öffnet mit einem DRÜCKEN auf dem Startgesicht, solange kein Panel
verbunden ist. Eine Raste bewegt den Fokus; der Wert der fokussierten
Zeile steht unter der Liste. Ein DRÜCKEN öffnet die Zeile; ein HALTEN
verlässt SETUP ohne Speichern. In einer Auswahlliste nimmt ein DRÜCKEN den
fokussierten Wert und ein HALTEN behält den vorigen. Solange SETUP offen
ist, wirbt der Knoten nicht; 60s ohne Berührung verlassen es. Das SETUP
der Rolle ANGLE hält ROLLE, NAME und SPEICHERN.

| Gesicht | Zeigt |
| --- | --- |
| ![Die Liste von SETUP](img/de/rnode-setup-list.png) | die Liste auf SHUNT mit seinem Wert |
| ![ROLLE](img/de/rnode-setup-role.png) | die Auswahl von ROLLE |
| ![INA228-ADRESSE](img/de/rnode-setup-addr.png) | die Auswahl von INA228-ADRESSE auf 0x45 |
| ![SHUNT](img/de/rnode-setup-shunt.png) | SHUNT bei 125µΩ: Bereich, Schritt, der Wert davor |
| ![NAME](img/de/rnode-setup-name.png) | NAME 4 Zeichen in `F5B-PACK` |
| ![I2C-SCAN](img/de/rnode-setup-scan.png) | I2C-SCAN des Busses des Boards mit einem MATEK-INA228-Board und einem TMP1075 |

## Flashen über USB

Der USB-Serial/JTAG-Port des Knotens ist die Buchse J3. BOOT ist IO0: Bei
einem Board ohne rcbench-Firmware halte die Taste, während das Kabel
eingesteckt wird. Der Build ist der des Servoknotens
([Bauen und Flashen](Nodes-de.md#bauen-und-flashen)) mit `-B build-ws185` und
`sdkconfig.defaults;sdkconfig.ws185`. Der CI-Job "Node image" nennt das
Merged-Image `rcbench-node-ws185-merged-<version>.bin`. Ein Release enthält
es mit seiner `.sig`-Datei, und der [Web-Flasher](../flasher/README.md) führt
es als Rundknoten. Es wird bei 0x0 geschrieben.

## Aktuelle Einschränkungen

- Die Gesichter, die Touch-Zonen, die Farben, die Ausrichtung des CST816
  zum Glas und die Zeit eines ganzen Bildes auf dem QSPI-Bus sind noch
  nicht auf Hardware gelaufen.
- Ein NAME von 16 Zeichen zeigt seine ersten 15 im Titel.
- Die Rolle ANGLE hat keine eigenen runden Gesichter: ihre Anzeige ist
  das Startgesicht der Selbsthaltung.
