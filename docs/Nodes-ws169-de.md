# Das 1.69-Modul

<sub>[English](Nodes-ws169.md) · **Deutsch**</sub>

Das 1.69-Modul ist das Modul-Image auf dem Waveshare
ESP32-S3-Touch-LCD-1.69: ein ESP32-S3R8 (8MB PSRAM im Gehäuse, 16MB Flash)
mit einem 1,69"-IPS-Display von 240 × 280 Pixeln mit runden Ecken an einem
ST7789V2, einem CST816-Touch-Controller, einer QMI8658-IMU (Inertial
Measurement Unit), einem Summer und einem Laderegler für eine LiPo-Zelle
hinter einer Selbsthaltung. Das Board-Byte in INFO ist 5, die Update-Art 8,
das Release-Image `rcbench-node-ws169-<version>.bin`. Seine Rolle ist ANGLE
(die Vorgabe) oder POWER, gewählt in seinem eigenen SETUP oder mit
`role ang` / `role pwr` auf der Konsole; ein Wechsel startet das Modul neu.
In der Rolle ANGLE liest es den Ausschlag eines Ruders aus seiner QMI8658
und sendet ihn als [Winkelmodul](Nodes-angle-de.md) an das Panel. In der
Rolle POWER liest es einen INA228 an den Pads SDA und SCL und bedient das
Panel wie das Leistungsmodul ([Die Sensormodule](Nodes-de.md)).

> **Laderegler: messen, bevor eine kleine Zelle an USB bleibt.** Keine Zelle
> unter 2000mAh am Board, solange USB angeschlossen ist, bis der Ladestrom
> dieses Boards gemessen ist und der Hersteller der Zelle ihn erlaubt. Drei
> Boards laden mit geschätzt höchstens 350mA; der Schaltplan stellt 2A ein,
> und ein Board aus einer anderen Serie kann so laden
> ([Der Laderegler](#der-laderegler)).

Das Modul zeigt die Bildschirme des runden Moduls ([Die Bildschirme des
runden Moduls](Nodes-round-de.md)) auf einem Rechteck, mit denselben
Einstellungen, Schritten von KALIBRIEREN, Popups der Selbsthaltung und
derselben Stromlogik. Diese Seite enthält, was abweicht.

| Teil | Wo |
| --- | --- |
| die Pins und Daten des Boards | `firmware/nodecore/include/nc_board_ws169.h` |
| der Start des Boards: Selbsthaltung, Summer, I2C-Bus, Display, Bildspeicher | `firmware/node/main/board/node_ws169.c` |
| der ST7789V2-Treiber | `firmware/nodecore/lcd/st7789.c` |
| die Teile der Bildschirme auf dem Rahmen 280 × 240, in der Host-Testsuite | `shared/dial/nui_frame.c`, `nui_draw.c`, `nui_build.c` |
| Zustand und Seiten der Bildschirme (mit dem 1.85 geteilt) | `firmware/node/main/screen/node_bui*.c`, `node_rdisp.c` |
| Taste, Dimmen, AUTO-AUS, Abschaltung, Aus (mit dem 1.85 geteilt) | `firmware/node/main/board/node_ws185_pwr.c` |
| die eingecheckten Bildschirme | `tools/render_rnode.py --board ws169`, `docs/img/de/ws169-*.png` |

## Der Laderegler

Der Laderegler des Boards ist ein ETA6098. Kein Pin stellt seinen Strom ein,
also ändert ihn auch keine Firmware.

| Quelle | Strom |
| --- | --- |
| an einem Board gemessen, am USB-Eingang | 84mA ohne Zelle, 320mA mit einer Zelle von 250mAh |
| an drei Boards geschätzt, in die Zelle | höchstens 350mA, nicht die 2A des Schaltplans. Die Spannung der Zelle bei der Messung ist nicht bekannt; nahe 4,2V senkt der Laderegler den Strom von selbst |
| Schaltplan V2.1 | 2A, eingestellt durch den Widerstand R25 mit 82kΩ |

Der Strom in der Leitung zur Zelle ist an keinem Board gemessen. Ein Board
aus einer anderen Serie kann das Teil aus dem Schaltplan tragen und mit 2A
laden.

| Zelle | Am Board, solange USB angeschlossen ist |
| --- | --- |
| 2000mAh oder mehr, für einen Ladestrom von 2A zugelassen | ja |
| unter 2000mAh, darunter der Typ 702030 (380mAh) des gedruckten Gehäuses | nein, bis der Ladestrom dieses Boards gemessen ist und der Hersteller der Zelle ihn erlaubt |

Eine Zelle unter 2000mAh versorgt das Modul ohne USB; lade sie an einem
eigenen Ladegerät. Das Board hat keinen Pin, der USB oder den Zustand des
Ladereglers meldet.

So misst du den Ladestrom:

1. Nimm eine Zelle, die für 2A zugelassen ist, mit einer Spannung zwischen
   3,3V und 3,9V. Dort gibt der Laderegler seinen vollen eingestellten Strom.
2. Schalte ein Strommessgerät für 2A oder mehr in eine Leitung vom Board zur
   Zelle.
3. Schließe USB-C an ein Netzteil für 2A oder mehr bei 5V an: Ein schwächeres
   senkt den Strom. Lies den Strom ab.

Eine Zelle bleibt nur dann mit USB am Board, wenn ihr Hersteller diesen Strom
erlaubt, und auch die beiden Ströme, die der ETA6098 fest vorgibt und die R25
nicht ändert:

| Phase | Strom | Für eine Zelle von 380mAh |
| --- | --- | --- |
| Vorladen, Zelle unter 2,9V | 200mA | 0,53C |
| Ende der Ladung bei 4,2V | 130mA | 0,34C |

SETUP > AKKU zeigt die Spannung der Zelle in mV, alle 200ms einen neuen
Mittelwert, mit USB und ohne USB gleich. Ein Mittelwert fasst etwa 10
Messungen aus je 16 Abtastungen zusammen. Die Seite bleibt
offen; die anderen Seiten von SETUP schließen nach 60s ohne Berührung.
DIMMEN NACH und AUTO-AUS zählen weiter.

| Anteil am Fehler | Bei 4,2V |
| --- | --- |
| der ADC (Analog-Digital-Wandler) nach seiner Kalibrierung, 6dB: ±10mV am Pin (Espressif, Hardware Design Guidelines des Chips), mal 3 für den Teiler | ±30mV |
| der Teiler R3 200kΩ und R7 100kΩ mit Teilen von 1% (der Schaltplan nennt keine Toleranz) | ±56mV |
| beide, im schlechtesten Fall | ±86mV |

Das meiste davon ist ein fester Versatz: Ein Vergleich mit einem Messgerät
an der Zelle hebt ihn auf. Die Spannung allein ergibt keinen Ladestrom. Sie
zeigt die Phase des Ladereglers: den eingestellten Strom bis etwa 4200mV,
dann einen fallenden Strom.

Das Laden einer leeren Zelle zeigt die Seite nicht. Unter 3,30V bei drei
Messungen in Folge, eine pro Sekunde, schaltet die Abschaltung bei leerer
Zelle das Modul ab, auch mit angeschlossenem USB: 2s `AKKU LEER`, dann an
USB `AN USB`, und der Bildschirm wird nach 5s dunkel. Ein Druck auf PWR
startet das Modul neu; eine Zelle, die weiter unter 3,30V liegt, beendet es
nach etwa 3s ebenso. Das Vorladen des Ladereglers, unter 2900mV, erscheint
deshalb nie auf der Seite.

## Pins

Aus dem Schaltplan von Waveshare (ESP32-S3-Touch-LCD-1.69 V2.1) und der
[Dokumentation](https://docs.waveshare.com/ESP32-S3-Touch-LCD-1.69) von
Waveshare. `test_nc_board_ws169` hält die Tabelle des Moduls an diesen
Werten fest.

| GPIO | Netz | Nutzung im Modul |
| --- | --- | --- |
| 0 | BOOT | der Download-Strap beim Reset; im Betrieb die Annahmetaste eines Updates |
| 1 | BAT_ADC | die Zelle über R3 200kΩ und R7 100kΩ: Pin = Zelle / 3, ADC1 Kanal 0 bei 6dB |
| 2, 3, 17, 18 | Pads | nicht genutzt |
| 4 | LCD_DC | Daten/Befehl des ST7789V2 |
| 5 | LCD_CS | Chip-Select des ST7789V2 |
| 6 | LCD_SCL | SPI-Takt des Displays, 40MHz |
| 7 | LCD_SDA | SPI-Daten des Displays |
| 8 | LCD_RST | Reset des ST7789V2, low-aktiv |
| 10 | ESP32_SCL | I2C-Takt, Pad SCL; R1 2,2kΩ an 3V3 |
| 11 | ESP32_SDA | I2C-Daten, Pad SDA; R2 2,2kΩ an 3V3 |
| 13 | TP_RST | Reset des CST816, low-aktiv |
| 14 | TP_INT | Interrupt des CST816; nicht genutzt |
| 15 | LCD_BL | die Hintergrundbeleuchtung, High leuchtet, PWM dimmt |
| 19, 20 | USB_N, USB_P | die USB-C-Buchse: die Konsole (USB Serial/JTAG) |
| 38 | IMU_INT1 | QMI8658 INT1; nicht genutzt |
| 39 | RTC_INT | PCF85063 INT; nicht genutzt |
| 40 | SYS_OUT | die Taste PWR, gedrückt Low |
| 41 | SYS_EN | High hält das Board an, wenn die Taste PWR losgelassen ist |
| 42 | BUZZER | auf Low gehalten: Das Modul macht kein Geräusch |
| 43 | Pad TX | nicht genutzt |
| 44 | Pad RX | Daten des LED-Streifens in der Rolle POWER |

Die Pads tragen, in ihrer Reihenfolge am Board, 18, 17, 3, 2, SCL, SDA, TX,
RX, 3V3, G, 5V. Boards vor V2 führen SYS_EN an IO35, SYS_OUT an IO36 und
den Summer an IO33: Dort hält das Image die Versorgung nicht, und das Board
wird dunkel, sobald die Taste PWR losgelassen ist.

### Der INA228 in der Rolle POWER

| INA228-Modul | Pad |
| --- | --- |
| SDA | SDA (IO11) |
| SCL | SCL (IO10) |
| GND | G |
| 3V3 | 3V3 (ein Modul mit 3,3V-Versorgung) |

Der INA228 und die TMP1075 teilen sich den Bus mit dem CST816 (0x15), der
QMI8658 (0x6B) und dem PCF85063 (0x51) bei 400kHz. Das Board zieht SDA und
SCL mit 2,2kΩ auf 3V3. Ein Modul, das 4 bis 9V braucht, wie das MATEK
I2C-INA-BM, braucht eine eigene Versorgung. Was das Pad 5V an USB und an
der Zelle führt, ist nicht gemessen.

## Stromversorgung

| Taste | Wirkung |
| --- | --- |
| PWR, gehalten, bis der Bildschirm leuchtet | schaltet das Modul ein; das Modul setzt IO41 als Erstes in seinem Start, und das Board bleibt an |
| PWR, vor 1s losgelassen | Hintergrundbeleuchtung aus oder an |
| PWR, 5s gehalten, losgelassen | fragt AUS / AN LASSEN |
| PWR, 10s gehalten | löst die Bindung des verbundenen Panels |
| RST | startet den Chip neu |

Das Ausschalten setzt IO41 auf Low: An der Zelle wird das Board dunkel. Mit
USB läuft das Board aus USB, was auch immer IO41 führt, und das Modul zeigt
`AN USB`, `ZUM AUSSCHALTEN ABSTECKEN`. AUTO-AUS, AUS vom Panel und die
Abschaltung bei leerer Zelle (dreimal in Folge unter 3,30V) gehen denselben
Weg ([Die Popups der
Selbsthaltung](Nodes-round-de.md#die-popups-der-selbsthaltung)).

## Achsen der IMU

Die QMI8658 (U7) sitzt auf der Rückseite. Ihr Aufdruck, die Rückseite mit
USB-C unten gesehen: X nach rechts, Y weg von USB-C, Z aus der Rückseite.
Das Modul dreht jede Messung in das Bezugssystem des 1.85, vor der
Kalibrierung und den Winkeln:

| Achse des Moduls | Richtung auf der Platine | Achse des Chips |
| --- | --- | --- |
| X | von der Mitte der Platine weg von USB-C | +Y |
| Y | die rechte Kante, vom Bildschirm aus gesehen mit USB-C unten | -X |
| Z | aus der Rückseite, weg vom Bildschirm | +Z |

Die Zuordnung ist eine Drehung um 90° um Z, Determinante +1
(`NC_IMU_AXIS_*` im Header des Boards). Die Klammer hält das Modul wie die
des 1.85: ihr Bügel an der rechten Kante, das Scharnier entlang der
Modulachse X. Das Vorzeichen beider Winkel ist +1 (`NC_ANG_SIGN`): Mit dem
Bildschirm nach oben liest MODULACHSE X positiv, wenn die rechte Kante nach
unten geht, MODULACHSE Y, wenn die Kante mit USB-C nach unten geht. Die 6
Schritte von KALIBRIEREN behalten Namen und Reihenfolge des 1.85.

## Bildschirme

Das Bild liegt quer, 280 × 240 Pixel, aufrecht mit USB-C unten, wie Gehäuse
und Klammer das Board halten. Das Glas hat 8,58px/mm; jede Schaltfläche,
Zeile, Kachel und Taste ist in beiden Richtungen 62px (7,2mm) oder größer.
Die Ecken sind mit einem Radius von etwa 46px gerundet, abgelesen aus der
Zeichnung von Waveshare; jeder Text und jedes Ziel liegt innerhalb des
Umrisses 3px vom Rand (`test_node_bui`, Englisch und Deutsch).

Die Leiste hält bis zu 3 Schaltflächen, ZURÜCK zuerst. Der Hub zeigt 3
Kacheln je Reihe. SHUNT und LÄNGE haben `-` und `+`; NAME hat `<` und `>`
für den Cursor und `-` und `+` für das Zeichen darunter. Eine gehaltene
Taste wirkt beim Drücken, nach 500ms noch einmal und dann alle 150ms.
ZURÜCK behält den alten Wert. SETUP öffnet sich nur über die Taste des
Startbildschirms, 10s lang nach dem Start
([Startbildschirm](Nodes-round-de.md#startbildschirm)).

| Bildschirm | Zeigt |
| --- | --- |
| ![Der Startbildschirm](img/de/ws169-boot.png) | 3s nach dem Start: Wortmarke, Rolle, Name, FIRMWARE, JuWi made, der Balken und SETUP |
| ![Der Startbildschirm, verbunden](img/de/ws169-boot-linked.png) | ein Panel verbindet sich innerhalb der 10s: SETUP bleibt |
| ![ANGLE, verbunden](img/de/ws169-angle.png) | +12,4° mit LÄNGE 60mm vom Panel |
| ![ANGLE ohne Verbindung](img/de/ws169-angle-local.png) | -23,0°, der Balken links der Mitte |
| ![Ein steiles Scharnier](img/de/ws169-angle-steep.png) | um Y, q 0,62g, nicht kalibriert |
| ![Ein zu steiles Scharnier](img/de/ws169-angle-too-steep.png) | q 0,31g: die Karte gedimmt |
| ![Keine LÄNGE](img/de/ws169-angle-no-length.png) | an keinem Ende eine LÄNGE |
| ![NULLPUNKT GESETZT](img/de/ws169-zero-set.png) | die 2s nach einem NULLPUNKT |
| ![NULLPUNKT abgelehnt](img/de/ws169-zero-panel.png) | NULLPUNKT getippt, während ein Panel verbunden ist |
| ![FERNKALIBRIERUNG](img/de/ws169-angle-remote.png) | eine Zentrale führt KALIBRIEREN aus |
| ![AUFWÄRMEN](img/de/ws169-angle-warming.png) | nach dem Einschalten: Die Temperatur steigt mit 0,4°C/min |
| ![NULLPUNKT beim Aufwärmen abgelehnt](img/de/ws169-zero-warming.png) | NULLPUNKT getippt, während sich das Modul aufwärmt |
| ![AKKU SCHWACH](img/de/ws169-battery-low.png) | die Zelle bei 3,48V |
| ![Die POWER-Startseite](img/de/ws169-meter.png) | die Karten der Rolle POWER, verbunden |
| ![Kein Sensor](img/de/ws169-no-sensor.png) | kein Fenster vom INA228: Striche, `KEIN SENSOR` |
| ![MAX/MIN](img/de/ws169-extremes.png) | die höchsten und niedrigsten Werte; ZURÜCK und LÖSCHEN |
| ![Der ANGLE-Hub](img/de/ws169-setup-angle-hub.png) | der Hub der Rolle ANGLE |
| ![Der Hub](img/de/ws169-setup-hub.png) | der Hub der Rolle POWER |
| ![Der Hub mit einer Änderung](img/de/ws169-setup-hub-dirty.png) | SPEICHERN wählbar |
| ![AKKU](img/de/ws169-setup-battery.png) | die Zelle in mV und die Grenze des Ladereglers |
| ![MODUL](img/de/ws169-setup-node.png) | ROLLE und NAME |
| ![ROLLE](img/de/ws169-setup-role.png) | die Popup-Liste von ROLLE |
| ![NAME](img/de/ws169-setup-name.png) | NAME: `F5B-` mit dem Cursor hinter dem Ende |
| ![MONTAGE](img/de/ws169-setup-mount.png) | MODULACHSE und LÄNGE; BOGENSKALA auf der Seite, die SEITE 2 zeigt |
| ![MODULACHSE](img/de/ws169-setup-axis.png) | die Popup-Liste von MODULACHSE |
| ![LÄNGE](img/de/ws169-setup-length.png) | `-` und `+` von LÄNGE bei 55mm |
| ![BOGENSKALA](img/de/ws169-setup-arc.png) | die Popup-Liste von BOGENSKALA auf 45° |
| ![ANZEIGE](img/de/ws169-setup-screen.png) | DIMMEN NACH und AUTO-AUS |
| ![DIMMEN NACH](img/de/ws169-setup-dim.png) | die Popup-Liste von DIMMEN NACH |
| ![SENSOR](img/de/ws169-setup-sensor.png) | INA228-ADRESSE und SHUNT; INA228-MESSBEREICH auf der Seite, die SEITE 2 zeigt |
| ![INA228-ADRESSE](img/de/ws169-setup-addr.png) | die Popup-Liste von INA228-ADRESSE auf 0x45 |
| ![SHUNT](img/de/ws169-setup-shunt.png) | `-` und `+` von SHUNT bei 125µΩ |
| ![INA228-MESSBEREICH](img/de/ws169-setup-range.png) | die Popup-Liste von INA228-MESSBEREICH |
| ![LICHT](img/de/ws169-setup-light.png) | LICHT |
| ![Die Werte von LICHT](img/de/ws169-setup-light-pick.png) | die Popup-Liste von LICHT |
| ![I2C-SCAN](img/de/ws169-setup-scan.png) | I2C-SCAN: die Teile des Boards und der INA228 mit Namen |
| ![UNGESPEICHERTE ÄNDERUNGEN](img/de/ws169-setup-leave.png) | zwei Änderungen: BLEIBEN, VERWERFEN, SPEICHERN |
| ![KALIBRIEREN](img/de/ws169-cal-step.png) | Schritt 3, USB-C OBEN, 1,2s von 2s still gehalten |
| ![KALIBRIEREN neu begonnen](img/de/ws169-cal-moved.png) | Schritt 3 neu begonnen: `BEWEGT 11mg` |
| ![Ein Schritt beim Aufwärmen](img/de/ws169-cal-warming.png) | Schritt 3, während sich das Modul aufwärmt |
| ![Ein Schritt erfasst](img/de/ws169-cal-taken.png) | die Seite erfasst, die nächste Seite, WEITER |
| ![Ein Kantenschritt](img/de/ws169-cal-edge.png) | Schritt 5 erfasst: LINKE KANTE OBEN |
| ![Das Ergebnis von KALIBRIEREN](img/de/ws169-cal-result.png) | \|g\| jeder Seite, ÜBERNOMMEN, GESPEICHERT |
| ![Abgelehnt](img/de/ws169-cal-refused.png) | ABGELEHNT: ERNEUT oder FERTIG |
| ![Die Warnung vor dem Ausschalten](img/de/ws169-off-warn.png) | die Taste PWR 5s gehalten |
| ![AUSSCHALTEN?](img/de/ws169-off-ask.png) | ab 5s losgelassen: AN LASSEN umrahmt |
| ![AN USB](img/de/ws169-on-usb.png) | AUS, während USB angeschlossen ist |
| ![SCHALTET AUS](img/de/ws169-switching-off.png) | das Ausschalten an der Zelle |
| ![AKKU LEER](img/de/ws169-battery-empty.png) | dreimal in Folge unter 3,30V, auch an USB; die letzte Zeile nennt die Grenze des Ladereglers |
| ![Das Update](img/de/ws169-update-ask.png) | ein Firmware-Update: BOOT 1s gehalten nimmt es an |
| ![Das laufende Update](img/de/ws169-update-send.png) | die Übertragung bei 42% |

`python3 tools/render_rnode.py --board ws169` schreibt jeden Bildschirm nach
`docs/img/ws169-*.png` und `docs/img/de/`; `--check` vergleicht sie mit dem
Render.

Der ST7789V2 adressiert 320 Zeilen; das Glas zeigt 280 davon ab Zeile 20.
Quer sind die Zeilen die Spalten des Rahmens (`NC_LCD_COL0`), und die
Memory Access Control 0x60 tauscht Zeilen und Spalten und kehrt die Spalten
um. Die Punkte des Touch drehen sich mit dem Bild. Der Bildspeicher,
134.400 Bytes, liegt im PSRAM und braucht 27ms auf der Leitung bei 5MB/s
(gerechnet). Ein neuer Winkel-Frame zeichnet höchstens 61.796 Bytes neu,
12,4ms, innerhalb der 20ms zwischen zwei Frames (`test_node_bui_redraw`).

## Bauen und Flashen

```bash
cd firmware/node
idf.py -B build-ws169 -D SDKCONFIG=build-ws169/sdkconfig \
  -D IDF_TARGET=esp32s3 \
  -D SDKCONFIG_DEFAULTS="sdkconfig.defaults;sdkconfig.ws169" build
idf.py -B build-ws169 merge-bin -o rcbench-node-ws169-merged.bin
python -m esptool --chip esp32s3 -b 460800 write-flash 0x0 \
  build-ws169/rcbench-node-ws169-merged.bin
```

Nimm eine Zelle unter 2000mAh vorher vom Board ([Der
Laderegler](#der-laderegler)). Das Merged-Image geht über die USB-C-Buchse
nach 0x0. Ein Board ohne rcbench-Firmware geht in den Download-Modus des
ROM, wenn BOOT gehalten wird, während das Kabel eingesteckt wird. Ein
Release enthält `rcbench-node-ws169-merged-<version>.bin` für USB, das der
[Web-Flasher](../flasher/README.md) als 1.69-Modul führt, und
`rcbench-node-ws169-<version>.bin` für das Update über Bluetooth LE, jedes
mit seiner `.sig`-Datei.

## Aktuelle Einschränkungen

- Drei Boards laden mit geschätzt höchstens 350mA; ein Board aus einer anderen
  Serie kann mit den 2A des Schaltplans laden. Keine Zelle unter 2000mAh am
  Board, solange USB angeschlossen ist, bis sein Ladestrom gemessen ist.
- SETUP > AKKU zeigt keine Zelle unter 3,30V: Die Abschaltung schaltet das
  Modul ab, auch mit angeschlossenem USB.
- Die Richtung von Bild und Touch, der Radius der Ecken und die Achsen der
  IMU sind aus Schaltplan und Bildern von Waveshare abgelesen; die
  Richtungen, die Farben, die Messung der Zelle und die Zeit eines Bildes
  sind an keinem Board gemessen.
- Boards vor V2 halten ihre Versorgung mit diesem Image nicht.
- Die PCF85063-RTC (Echtzeituhr) wird nicht gelesen.
- Der Summer hat keine Aufgabe.
