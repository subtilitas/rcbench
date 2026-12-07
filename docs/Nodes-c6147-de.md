# Der C6-1.47-Knoten

<sub>[English](Nodes-c6147.md) · **Deutsch**</sub>

Der C6-1.47-Knoten ist das Knoten-Image auf dem Waveshare
ESP32-C6-Touch-LCD-1.47: ein ESP32-C6FH8 (8MB Flash im Gehäuse, kein
PSRAM) mit einem 1,47"-IPS-Display von 172 × 320 Pixeln an einem JD9853,
einem AXS5106L-Touch-Controller, einer QMI8658A-IMU (Inertial Measurement
Unit), einem TF-Karten-Sockel und einem Laderegler für eine LiPo-Zelle.
Das Board-Byte in INFO ist 4, die Update-Art 7, das Release-Image
`rcbench-node-c6147-<version>.bin`. Seine Rolle ist ANGLE (die Vorgabe)
oder POWER, gewählt in seinem eigenen SETUP oder mit `role ang` /
`role pwr` auf der Konsole; ein Wechsel startet den Knoten neu. In der
Rolle ANGLE liest er den Ausschlag einer Ruderfläche aus seiner QMI8658
und sendet ihn als Winkelknoten an das Panel. In der Rolle POWER liest er
einen INA228 an SDA und SCL der Stiftleiste und bedient das Panel wie der
Leistungsknoten ([Die Sensorknoten](Nodes-de.md)).

Der Knoten zeigt die Gesichter, das SETUP, CALIBRATE und die Stromlogik
des runden Knotens ([Die Gesichter des runden Knotens](Nodes-round-de.md));
diese Seite enthält, was abweicht: die Pins des Boards, seine
Stromversorgung, die Gesichter für das Rechteck und Bauen und Flashen.

| Teil | Wo |
| --- | --- |
| die Pins und Daten des Boards | `firmware/nodecore/include/nc_board_c6147.h` |
| der Start des Boards: I2C-Bus, Resets, Display, Bildspeicher | `firmware/node/main/node_c6147.c` |
| der JD9853-Treiber und seine Einrichtungsbytes | `firmware/nodecore/lcd/jd9853.c`, `jd9853_init.h` |
| der Punkt des AXS5106L, in der Host-Testsuite | `shared/touch/axs5106.c` |
| die Gesichter in 172 × 320, in der Host-Testsuite | `shared/dial/dkr_draw.c` |
| Pfad und Strich des abgerundeten Rechtecks, in der Host-Testsuite | `shared/gfx/gfx_rrect.c` |
| Zustand, Szenen und Touch-Zonen der Gesichter (mit dem 1.85 geteilt) | `firmware/node/main/node_rface.c`, `node_aface.c`, `node_rdisp.c` |
| Taste, Dimmen, AUTO OFF, Abschaltung, Aus (mit dem 1.85 geteilt) | `firmware/node/main/node_ws185_pwr.c` |
| die eingecheckten Gesichter | `tools/render_rnode.py --board c6147`, `docs/img/de/c6node-*.png` |

## Pins

Aus dem Schaltplan von Waveshare
(`ESP32-C6-Touch-LCD-1.47-Schematic-20261117.pdf`) und dem Board-Code des
Werksbeispiels, beide in
[github.com/waveshareteam/ESP32-C6-Touch-LCD-1.47](https://github.com/waveshareteam/ESP32-C6-Touch-LCD-1.47).
`test_nc_board_c6147` hält die Tabelle des Knotens an diesen Werten fest.

| GPIO | Netz | Nutzung im Knoten |
| --- | --- | --- |
| 0 | BAT_ADC | die Zelle über R21 200kΩ und R22 100kΩ: Pin = Zelle / 3, ADC1 Kanal 0 bei 12dB |
| 1 | LCD_SCL | SPI-Takt des Displays, mit der TF-Karte geteilt |
| 2 | LCD_SDA | SPI-Daten des Displays, mit der TF-Karte geteilt |
| 3 | IO3 | Datenausgang der TF-Karte, Stiftleiste Pin 15; nicht genutzt |
| 4 | IO4 | Chip-Select der TF-Karte, Stiftleiste Pin 17; auf High gehalten |
| 5 | IMU_INT1 | QMI8658 INT1, Stiftleiste Pin 19; nicht genutzt |
| 6 | IMU_INT2 | QMI8658 INT2, Stiftleiste Pin 21; nicht genutzt |
| 7 | IO7 | Stiftleiste Pin 22: Daten des LED-Streifens in der Rolle POWER |
| 8 | IO8 | Stiftleiste Pin 20; ein Strapping-Pin; nicht genutzt |
| 9 | BOOT | Key2 BOOT, R10 10kΩ Pull-up, Stiftleiste Pin 18: der Download-Strap beim Reset; im Betrieb die Taste der Stromlogik und die Annahmetaste eines Updates |
| 12 | USB_N | USB D-: die Konsole (USB Serial/JTAG), Stiftleiste Pin 16 |
| 13 | USB_P | USB D+, Stiftleiste Pin 14 |
| 14 | IO14 | Chip-Select des JD9853 |
| 15 | IO15 | Daten/Befehl des JD9853; ein Strapping-Pin |
| 16 | ESP_TXD | UART0 TX über R2 499Ω, Stiftleiste Pin 5; nicht genutzt |
| 17 | ESP_RXD | UART0 RX, Stiftleiste Pin 7; nicht genutzt |
| 18 | ESP_SDA | I2C-Daten: AXS5106L 0x63, QMI8658 0x6B, Stiftleiste Pin 12; R11 10kΩ nach 3V3 |
| 19 | ESP_SCL | I2C-Takt, Stiftleiste Pin 10; R12 10kΩ nach 3V3 |
| 20 | IO20 | Reset des AXS5106L, low aktiv |
| 21 | IO21 | Interrupt des AXS5106L; nicht genutzt |
| 22 | IO22 | Reset des JD9853, low aktiv |
| 23 | IO23 | die Hintergrundbeleuchtung: R14 1kΩ an T1 (SS8050), High schaltet sie ein, LEDC-PWM mit 5kHz dimmt sie |
| CHIP_PU | ESP_RST | Key1 RST, Stiftleiste Pin 9 |

| Pin | Netz | Pin | Netz |
| --- | --- | --- | --- |
| 1 | VBUS | 2 | VBAT |
| 3 | GND | 4 | GND |
| 5 | ESP_TXD (GPIO16) | 6 | GND |
| 7 | ESP_RXD (GPIO17) | 8 | 3V3 |
| 9 | ESP_RST | 10 | ESP_SCL (GPIO19) |
| 11 | IO1 | 12 | ESP_SDA (GPIO18) |
| 13 | IO2 | 14 | USB_P (GPIO13) |
| 15 | IO3 | 16 | USB_N (GPIO12) |
| 17 | IO4 | 18 | BOOT (GPIO9) |
| 19 | IMU_INT1 (GPIO5) | 20 | IO8 |
| 21 | IMU_INT2 (GPIO6) | 22 | IO7 |

Das Display läuft an SPI2 mit 40MHz, Modus 0; Spalte 34 des Controllers
ist Spalte 0 des Bildes (der Controller adressiert 240 Spalten). Ein
ganzes Bild sind 110.080 Bytes, 22ms auf der Leitung (gerechnet).
Touch-Controller und IMU teilen den I2C-Bus mit 400kHz; in der Rolle POWER
kommen INA228 und TMP1075 an den Pins 10 und 12 der Stiftleiste dazu. Der
Bildspeicher liegt im internen RAM: das Board hat kein PSRAM.

## Stromversorgung

VBUS der USB-C-Buchse speist den Laderegler ETA6098 und über D1
(MBR230LSFT1G) die Systemschiene VSYS. Ohne VBUS verbindet der
P-Kanal-MOSFET Q1 (AO3401) die Zelle (VBAT, Stiftleiste Pin 2) mit VSYS.
Der LDO ME6217C33 macht aus VSYS 3,3V, sein Enable hängt an seinem
Eingang: das Board hat keinen Schalter und keinen Latch und läuft, sobald
eine Zelle oder USB angeschlossen ist. LED2 (PWR, rot, 3kΩ an VSYS)
leuchtet, solange Strom anliegt; LED1 (CHG, rot) zeigt den Ladezustand.
Der Ladestrom wird von R18 82kΩ eingestellt; sein Wert in mA ist hier
nicht hergeleitet.

Das Aus des Knotens ist Deep Sleep ohne Weckquelle: AUTO OFF, OFF vom
Panel, `off` auf der Konsole, AUS in der Auswahl der Taste und die
Abschaltung bei leerer Zelle (unter 3,30V bei drei Messungen in Folge)
beenden die Verbindung, schalten die Beleuchtung dunkel und legen den Chip
schlafen. Die RST-Taste startet den Knoten wieder, an der Zelle wie an
USB; das Board zeigt nie AN USB. Die BOOT-Taste ist die Taste der
Stromlogik: vor 1s losgelassen schaltet sie die Beleuchtung aus oder ein,
5s gehalten warnt sie, ab 5s losgelassen fragt sie AUS / AN LASSEN, 10s
gehalten vergisst das verbundene Panel den Knoten.

Ohne Latch behält das Board im Deep Sleep seine 3,3V; deshalb bringt der
Knoten vorher jedes Teil in seinen sparsamsten Zustand: der Task der Rolle
ANGLE hält an, die QMI8658 bekommt in beiden Rollen CTRL7 0 und CTRL1
sensorDisable; die Sensoren der Rolle POWER gehen in ihren eigenen Schlaf;
der JD9853 bekommt DISPOFF und SLPIN; GPIO23 (die Beleuchtung) und GPIO20
(der Reset des AXS5106L) werden über den Schlaf auf Low gehalten. Was dann
noch aus der Zelle zieht:

| Verbraucher | Zustand im Deep Sleep | Strom |
| --- | --- | --- |
| LED2 PWR, 3kΩ an VSYS | leuchtet, solange das Board Strom hat | etwa 0,8mA bei 4,2V (gerechnet, 1,8V Flussspannung angenommen) |
| BAT_ADC-Teiler R21 + R22, 300kΩ | immer über der Zelle | etwa 14µA bei 4,2V (gerechnet) |
| LDO ME6217C33 | an, sein Enable am Eingang | sein Ruhestrom, nicht gemessen |
| ESP32-C6FH8 | Deep Sleep, ohne Weckquelle | nicht gemessen |
| QMI8658 | abgeschaltet (sensorDisable) | nicht gemessen |
| JD9853 | Sleep In | nicht gemessen |
| AXS5106L | im Reset gehalten | nicht gemessen |
| Laderegler ETA6098 | ohne Eingang | sein Leckstrom aus der Zelle, nicht gemessen |
| TF-Karte, falls gesteckt | Chip-Select High | nicht gemessen |

Die Summe ist nicht gemessen. Ein Messgerät in Reihe mit der Zelle an
VBAT (Stiftleiste Pin 2), USB abgezogen, zeigt sie nach `off`.

## IMU-Achsen

Die QMI8658 (U3) sitzt auf der Rückseite. Ihre Achsen laut Aufdruck neben
U3 (Schaltplan Blatt 2, Rückseite mit USB-C J4 oben): X nach rechts, Y zu
J4, Z aus der Rückseite heraus. Der Knoten dreht jeden Messwert in das
Knotensystem des 1.85, bevor Kalibrierung, Winkel und die Seiten von
KALIBRIEREN ihn sehen ([Die Gesichter des runden Knotens](Nodes-round-de.md)):

| Knotenachse | Richtung auf dem Board | Chip-Achse |
| --- | --- | --- |
| X | von der Boardmitte weg von USB-C | -Y |
| Y | Z × X: mit USB-C oben in der Rückansicht nach rechts, vom Display aus gesehen nach links | +X |
| Z | aus der Rückseite heraus, weg vom Display | +Z |

Die Abbildung ist eine Drehung um 90° um Z, Determinante +1:
`NC_IMU_AXIS_X`, `NC_IMU_AXIS_Y` und `NC_IMU_AXIS_Z` in
`nc_board_c6147.h`. Beim 1.85 ist sie die Identität. Der Build bricht bei
einer Abbildung ab, die keine echte Drehung ist (`node_ang.c`).

Vorzeichen: Der Knoten liest seine Winkel für seinen Clip
(`c6lcd147_clip`, rcbench_hardware
`hardware/mechanical/_gen_c6lcd147_case.py`). Im Clip liegt das Board
mit dem Display oben, Knoten-Y entlang des Scharniers, das USB-C-Ende zur
Vorderkante: das Gesicht nutzt KNOTENACHSE Y. Mit ZERO in Neutral zeigt
die Hinterkante nach unten auf KNOTENACHSE Y positiv, wie beim 1.85.
KNOTENACHSE X zeigt positiv, wenn die -Y-Kante des Knotens nach unten
geht: die rechte Kante, vom Display aus mit USB-C oben gesehen.
`NC_ANG_SIGN` im Board-Header (-1; beim 1.85 +1) kehrt beide Winkel nach
der Rechnung und vor ZERO, STREAM und dem Gesicht um; die Kalibrierung
bleibt im Knotensystem. `test_node_ang_policy` prüft die Vorzeichen
beider Boards von 5° bis 40°.

Die Schritte von KALIBRIEREN auf diesem Board: DISPLAY OBEN, DISPLAY
UNTEN, USB-C OBEN, USB-C UNTEN, RECHTE KANTE OBEN (Knoten +Y unten), LINKE
KANTE OBEN (Knoten +Y oben). Die Kanten heißen, wie das Display steht,
USB-C oben; der 1.85, mit USB-C unten gelesen, nennt dieselben zwei
Schritte LINKE KANTE OBEN und RECHTE KANTE OBEN (`NC_CAL_EDGE_SWAP` im
Board-Header). Die Konsole zeigt bei `ang cal face 3`
`right edge up (+Y down)`, bei `ang cal face 2` `left edge up (+Y up)`.

Der NVS-Eintrag der Kalibrierung trägt Version 2: Offsets und Skalen im
Knotensystem. Ein Eintrag der Version 1 hält sie in den Achsen des Chips.
Dieses Board wendet ihn nicht an: das ANGLE-Gesicht zeigt
`NICHT KALIBRIERT` und die Frames tragen UNCAL, bis KALIBRIEREN erneut
läuft. Der 1.85, dessen Chip-Achsen das Knotensystem sind, wendet Einträge
der Version 1 weiter an.

## Gesichter

Die Gesichter sind die Szenen des runden Knotens, für das Rechteck
gezeichnet von `dkr_render_scene()`: Titelschild, Pill mit Funkbalken und
Batterie, Inhalt, Hinweise und bis zu sechs Ringe. Jeder Ring folgt dem
Umriss des Displays, einem abgerundeten Rechteck mit dem Eckradius des
Panels (R5,75mm auf den 17,75mm der 172 Spalten, 56px), wo der Ring des
runden Gesichts einem Kreis folgt. Der Anteil eines Rings läuft von oben
Mitte im Uhrzeigersinn den Pfad entlang; der Winkelring bildet den
Ausschlag genauso ab, den halben Pfad je Seite: ARC SCALE erreicht unten
Mitte. Der Ring eines Haltens füllt den nächsten Pfad nach innen. Der
Textbereich liegt 2px innerhalb des innersten Rings, den ein Gesicht
nutzt: 160px breit auf dem ANGLE-Gesicht, 132px mit sechs Ringen. Ein
Textblock mit freien Zeilen um sich bricht auf bis zu 3 Zeilen um; eine
Zeile, die in keine andere Schrift passt, steht in 6x12. Jeder Text liegt
im Textbereich und in seiner Zelle, keiner über einem anderen
(`test_node_rface`, `test_node_aface`, Englisch und Deutsch).

| Gesicht | Zeigt |
| --- | --- |
| ![ANGLE, verbunden](img/de/c6node-angle.png) | +12,4° mit LÄNGE 60mm vom Panel: der Ring im Uhrzeigersinn rechts hinab |
| ![ANGLE ohne Verbindung](img/de/c6node-angle-local.png) | -23,0°, der Ring gegen den Uhrzeigersinn links hinab |
| ![Ein steiles Scharnier](img/de/c6node-angle-steep.png) | um Y, q 0,62g, nicht kalibriert |
| ![Ein zu steiles Scharnier](img/de/c6node-angle-too-steep.png) | q 0,31g: die Zahl gedimmt, der Ring rot |
| ![Keine LÄNGE](img/de/c6node-angle-no-length.png) | an keinem Ende eine LÄNGE |
| ![NULLPUNKT gehalten](img/de/c6node-zero-hold.png) | die Mitte 600ms gehalten: der zweite Ring bei 0,6 seines Pfades |
| ![NULLPUNKT GESETZT](img/de/c6node-zero-set.png) | die 2s nach einem Nullen |
| ![Nullen abgelehnt](img/de/c6node-zero-panel.png) | ein Halten bei Verbindung |
| ![KALIBRIEREN](img/de/c6node-cal-step.png) | Schritt 3, USB-C OBEN, 1,2s von 2s still, 6 Randstriche |
| ![Ergebnis](img/de/c6node-cal-result.png) | \|g\| jeder Seite, ÜBERNOMMEN, GESPEICHERT |
| ![ANGLE-SETUP](img/de/c6node-angle-setup.png) | die Liste auf LÄNGE |
| ![Startgesicht](img/de/c6node-boot.png) | 10s nach dem Start, die Restzeit als Ring |
| ![METER](img/de/c6node-meter.png) | die sechs Werte und sechs Ringe der Rolle POWER |
| ![Warnung vor dem Ausschalten](img/de/c6node-off-warn.png) | die BOOT-Taste 5s gehalten |
| ![Das Update](img/de/c6node-update-ask.png) | ein Firmware-Update: die BOOT-Taste 1s gehalten nimmt an |
| ![Schritt genommen](img/de/c6node-cal-taken.png) | die genommene Seite: ihr \|g\| und die nächste Seite |
| ![LÄNGE](img/de/c6node-angle-length.png) | LÄNGE bei 55mm, vorher 60mm |
| ![AKKU SCHWACH](img/de/c6node-battery-low.png) | die Zelle bei 3,48V |
| ![METER ohne Sensor](img/de/c6node-no-sensor.png) | kein Fenster vom INA228: Striche, `KEIN SENSOR`, an USB |
| ![EXTREMWERTE](img/de/c6node-extremes.png) | höchste und tiefste Werte; die Beschriftungen in 6x12 |
| ![SETUP-Liste](img/de/c6node-setup-list.png) | die Liste der Rolle POWER auf SHUNT |
| ![ROLLE](img/de/c6node-setup-role.png) | die Auswahl der ROLLE |
| ![INA228-ADRESSE](img/de/c6node-setup-addr.png) | die Auswahl der INA228-ADRESSE auf 0x45 |
| ![SHUNT](img/de/c6node-setup-shunt.png) | SHUNT bei 125µΩ |
| ![NAME](img/de/c6node-setup-name.png) | NAME 4 Zeichen in `F5B-PACK` |
| ![I2C-SCAN](img/de/c6node-setup-scan.png) | I2C-SCAN mit INA228 und TMP1075 an der Stiftleiste: AXS5106L und QMI8658 des Boards beim Namen |
| ![AUS oder AN LASSEN](img/de/c6node-off-ask.png) | ab 5s losgelassen: die gewählte Auswahl in Klammern |
| ![AKKU LEER](img/de/c6node-battery-empty.png) | unter 3,30V bei drei Messungen in Folge: 2s, dann Deep Sleep |

`python3 tools/render_rnode.py --board c6147` schreibt jedes Gesicht nach
`docs/img/c6node-*.png` und `docs/img/de/`; `--check` vergleicht sie mit
dem Rendering.

## Touch-Zonen

Das Glas ist in drei Spalten der 172px Breite geteilt: das linke Drittel
(x unter 57) ist eine Rastung gegen den Uhrzeigersinn, das rechte Drittel
(x über 115) eine im Uhrzeigersinn, die Mitte ein PRESS beim Loslassen,
1.000ms gehalten ein HOLD ([Touch-Zonen](Nodes-round-de.md#touch-zonen)).
Der AXS5106L wird alle 20ms an 0x63 gelesen: Register 0x01 geschrieben,
ein Stop, 6 Bytes gelesen; sein x läuft im Bild von rechts nach links und
wird gespiegelt (`axs5106_map()`).

## Bauen und Flashen

```bash
cd firmware/node
idf.py -B build-c6147 -D SDKCONFIG=build-c6147/sdkconfig \
  -D SDKCONFIG_DEFAULTS="sdkconfig.defaults;sdkconfig.c6147" build
idf.py -B build-c6147 merge-bin -o rcbench-node-c6147-merged.bin
python -m esptool --chip esp32c6 -b 460800 write-flash 0x0 \
  build-c6147/rcbench-node-c6147-merged.bin
```

Das zusammengefügte Image (Bootloader, Partitionstabelle, Anwendung) geht
über die USB-C-Buchse des Boards an 0x0; die Anwendung allein
(`rcbench-node.bin`, 1,04MB des 1,5MB-Slots) an 0x20000 oder über
Bluetooth LE. Die Konsole ist USB Serial/JTAG an der USB-C-Buchse, bei
jeder Baudrate: `role ang`, `role pwr`, `ang`, `power`, `status`.

Ein Board ohne rcbench-Firmware startet den Download-Modus des ROM, wenn
BOOT (GPIO9) beim Einstecken des Kabels gehalten wird. Die Taste RST startet
ein laufendes Board neu. Ein Release enthält das Merged-Image
`rcbench-node-c6147-merged-<version>.bin` mit seiner `.sig`-Datei, und der
[Web-Flasher](../flasher/README.md) führt es als C6-1.47-Knoten; er schreibt
das Image an 0x0.

## Bekannte Einschränkungen

- Die Gesichter, die Touch-Zonen und ihre Lage zum Glas, die Farben, die
  Achsenabbildung der IMU zum Aufdruck des Boards, die Messung der Zelle
  und die Zeit eines ganzen Bildes sind noch nicht auf Hardware gelaufen.
- Der Schaltplan kennzeichnet U3 (QMI8658) mit "NC"; README und
  Dokumentation des Herstellers führen sie als bestückt. Ein Board ohne
  sie zeigt in der Rolle ANGLE `KEIN SENSOR`; I2C SCAN in der Rolle POWER
  zeigt, ob 0x6B antwortet.
- Die TF-Karte wird nicht gelesen.
- Der Strom im Deep Sleep ist nicht gemessen; LED2 allein zieht etwa
  0,8mA aus der Zelle (gerechnet).
- Der Schlaf hat außer der RST-Taste keine Weckquelle.
