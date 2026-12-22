# Das C6-1.47-Modul

<sub>[English](Nodes-c6147.md) · **Deutsch**</sub>

Das C6-1.47-Modul ist das Modul-Image auf dem Waveshare
ESP32-C6-Touch-LCD-1.47: ein ESP32-C6FH8 (8MB Flash im Gehäuse, kein
PSRAM) mit einem 1,47"-IPS-Display von 172 × 320 Pixeln an einem JD9853,
einem AXS5106L-Touch-Controller, einer QMI8658A-IMU (Inertial Measurement
Unit), einem TF-Karten-Sockel und einem Laderegler für eine LiPo-Zelle.
Das Board-Byte in INFO ist 4, die Update-Art 7, das Release-Image
`rcbench-node-c6147-<version>.bin`. Seine Rolle ist ANGLE (die Vorgabe)
oder POWER, gewählt in seinem eigenen SETUP oder mit `role ang` /
`role pwr` auf der Konsole; ein Wechsel startet das Modul neu. In der
Rolle ANGLE liest es den Ausschlag einer Ruderfläche aus seiner QMI8658
und sendet ihn als Winkelmodul an das Panel. In der Rolle POWER liest es
einen INA228 an SDA und SCL der Stiftleiste und bedient das Panel wie das
Leistungsmodul ([Die Sensormodule](Nodes-de.md)).

Das Modul zeigt die Bildschirme des runden Moduls im Menüstil der Bench,
gebaut für das Rechteck ([Die Bildschirme des runden Moduls](Nodes-round-de.md)):
denselben SETUP-Hub, dieselben Listen, Popup-Listen, Schritte von
KALIBRIEREN und Popups der Selbsthaltung, dieselben Einstellungen und
dieselbe Stromlogik. Diese Seite enthält, was abweicht: die Pins des
Boards, seine Stromversorgung, den Rahmen der Bildschirme auf dem
Rechteck, seinen Touch und Bauen und Flashen.

| Teil | Wo |
| --- | --- |
| die Pins und Daten des Boards | `firmware/nodecore/include/nc_board_c6147.h` |
| der Start des Boards: I2C-Bus, Resets, Display, Bildspeicher | `firmware/node/main/node_c6147.c` |
| der JD9853-Treiber und seine Einrichtungsbytes | `firmware/nodecore/lcd/jd9853.c`, `jd9853_init.h` |
| der Punkt des AXS5106L, in der Host-Testsuite | `shared/touch/axs5106.c` |
| die Teile der Bildschirme auf den Rahmen 172 × 320 und 320 × 172, in der Host-Testsuite | `shared/dial/nui_frame.c`, `nui_draw.c`, `nui_build.c` |
| Zustand und Seiten der Bildschirme (mit dem 1.85 geteilt) | `firmware/node/main/node_bui*.c`, `node_rdisp.c` |
| Taste, Dimmen, AUTO OFF, Abschaltung, Aus (mit dem 1.85 geteilt) | `firmware/node/main/node_ws185_pwr.c` |
| die eingecheckten Bildschirme | `tools/render_rnode.py --board c6147`, `--board c6147l`, `docs/img/de/c6node-*.png`, `docs/img/de/c6land-*.png` |

## Pins

Aus dem Schaltplan von Waveshare
(`ESP32-C6-Touch-LCD-1.47-Schematic-20261117.pdf`) und dem Board-Code des
Werksbeispiels, beide in
[github.com/waveshareteam/ESP32-C6-Touch-LCD-1.47](https://github.com/waveshareteam/ESP32-C6-Touch-LCD-1.47).
`test_nc_board_c6147` hält die Tabelle des Moduls an diesen Werten fest.

| GPIO | Netz | Nutzung im Modul |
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

Das Aus des Moduls ist Deep Sleep ohne Weckquelle: AUTO OFF, OFF vom
Panel, `off` auf der Konsole, AUS in der Auswahl der Taste und die
Abschaltung bei leerer Zelle (unter 3,30V bei drei Messungen in Folge)
beenden die Verbindung, schalten die Beleuchtung dunkel und legen den Chip
schlafen. Die RST-Taste startet das Modul wieder, an der Zelle wie an
USB; das Board zeigt nie AN USB. Die BOOT-Taste ist die Taste der
Stromlogik: vor 1s losgelassen schaltet sie die Beleuchtung aus oder ein,
5s gehalten warnt sie, ab 5s losgelassen fragt sie AUS / AN LASSEN, 10s
gehalten vergisst das verbundene Panel das Modul.

Ohne Latch behält das Board im Deep Sleep seine 3,3V; deshalb bringt das
Modul vorher jedes Teil in seinen sparsamsten Zustand: der Task der Rolle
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
J4, Z aus der Rückseite heraus. Das Modul dreht jeden Messwert in das
Modulsystem des 1.85, bevor Kalibrierung, Winkel und die Seiten von
KALIBRIEREN ihn sehen ([Die Bildschirme des runden Moduls](Nodes-round-de.md)):

| Modulachse | Richtung auf dem Board | Chip-Achse |
| --- | --- | --- |
| X | von der Boardmitte weg von USB-C | -Y |
| Y | Z × X: mit USB-C oben in der Rückansicht nach rechts, vom Display aus gesehen nach links | +X |
| Z | aus der Rückseite heraus, weg vom Display | +Z |

Die Abbildung ist eine Drehung um 90° um Z, Determinante +1:
`NC_IMU_AXIS_X`, `NC_IMU_AXIS_Y` und `NC_IMU_AXIS_Z` in
`nc_board_c6147.h`. Beim 1.85 ist sie die Identität. Der Build bricht bei
einer Abbildung ab, die keine echte Drehung ist (`node_ang.c`).

Vorzeichen: Das Modul liest seine Winkel für seinen Clip
(`c6lcd147_clip`, rcbench_hardware
`hardware/mechanical/_gen_c6lcd147_case.py`). Im Clip liegt das Board
mit dem Display oben, Modul-Y entlang des Scharniers, das USB-C-Ende zur
Vorderkante: die ANGLE-Startseite nutzt MODULACHSE Y. Mit ZERO in Neutral zeigt
die Hinterkante nach unten auf MODULACHSE Y positiv, wie beim 1.85.
MODULACHSE X zeigt positiv, wenn die -Y-Kante des Moduls nach unten
geht: die rechte Kante, vom Display aus mit USB-C oben gesehen.
`NC_ANG_SIGN` im Board-Header (-1; beim 1.85 +1) kehrt beide Winkel nach
der Rechnung und vor ZERO, STREAM und dem Bildschirm um; die Kalibrierung
bleibt im Modulsystem. `test_node_ang_policy` prüft die Vorzeichen
beider Boards von 5° bis 40°.

Die Schritte von KALIBRIEREN auf diesem Board: DISPLAY OBEN, DISPLAY
UNTEN, USB-C OBEN, USB-C UNTEN, LINKE KANTE OBEN (Modul +Y unten), RECHTE
KANTE OBEN (Modul +Y oben), wie beim 1.85. Die Kanten heißen vom Display
aus gesehen mit USB-C, dem Ende der Klammer, unten, so wie das Modul im
Einsatz sitzt: Modul +Y ist dann die rechte Kante. KALIBRIEREN zeichnet
in der AUSRICHTUNG, die bei seinem Start gilt
([Ausrichtung](#ausrichtung)). Im HOCHFORMAT, USB-C oben, bleiben die
Kantennamen im Bezug USB-C unten: so wie das Bild sich liest, hebt
Schritt 5 LINKE KANTE OBEN die Kante rechts am Display. In USB-C UNTEN
liest sich das Bild im eigenen Bezug der Namen: LINKS und RECHTS sind die
Kanten links und rechts am Display. Ins Querformat gedreht nennen die
Schritte 5 und 6 die Kante so, wie das Bild sich liest:

| AUSRICHTUNG | Schritt 5 (Modul +Y unten) | Schritt 6 (Modul +Y oben) |
| --- | --- | --- |
| HOCHFORMAT | LINKE KANTE OBEN | RECHTE KANTE OBEN |
| USB-C LINKS | OBERE KANTE OBEN | UNTERE KANTE OBEN |
| USB-C RECHTS | UNTERE KANTE OBEN | OBERE KANTE OBEN |
| USB-C UNTEN | LINKE KANTE OBEN | RECHTE KANTE OBEN |

In USB-C LINKS, USB-C RECHTS und USB-C UNTEN ist jeder Name die Seite,
die nach oben zeigt, so wie das Bild sich liest; im HOCHFORMAT sind die
Schritte 5 und 6 gegen das Bild gespiegelt. Die Schritte 1 bis 4 behalten ihre Namen in jeder AUSRICHTUNG. Die
Gravuren der Kalibrierplatte tragen die Namen des HOCHFORMATS; ihre
Schrittnummern gelten in jeder AUSRICHTUNG. Die Konsole zeigt bei
`ang cal face 3` `left edge up (+Y down)`, bei `ang cal face 2`
`right edge up (+Y up)`.

Die Kalibrierplatte `c6lcd147_cal_plate`
([STEP](../hardware/mechanical/models/casing/c6lcd147_cal_plate.step),
[STL](../hardware/mechanical/models/casing/c6lcd147_cal_plate.stl),
[Die Kalibrierplatten](Nodes-angle-de.md#die-kalibrierplatten)) hält
Modul, Gehäuse und Klammer in den 6 Lagen in der Reihenfolge der
Schritte, jede Mulde mit Nummer und Name ihres Schritts graviert.

Das Stillhalten eines Schritts ist das des 1.85
([KALIBRIEREN](Nodes-round-de.md#kalibrieren)): Die Mittel seiner
40ms-Blöcke liegen auf jeder Achse höchstens 8mg auseinander, eine Lücke
über 100ms beginnt ihn neu, und 1s nach einem Neubeginn zeigt der Schritt
`BEWEGT 11mg` oder `KEINE MESSWERTE` in Bernstein.

Der NVS-Eintrag der Kalibrierung trägt Version 2: Offsets und Skalen im
Modulsystem. Ein Eintrag der Version 1 hält sie in den Achsen des Chips.
Dieses Board wendet ihn nicht an: die ANGLE-Startseite zeigt
`NICHT KALIBRIERT` und die Frames tragen UNCAL, bis KALIBRIEREN erneut
läuft. Der 1.85, dessen Chip-Achsen das Modulsystem sind, wendet Einträge
der Version 1 weiter an.

## Bildschirme

Das Glas misst 17,75mm für 172 Pixel: 9,69px/mm. Das kleinste Ziel des
Panels ist 7,2mm (`UI_TAP_MIN`, 48px bei 6,67px/mm); am C6-1.47 sind das
70px, und jede Schaltfläche, Zeile, Kachel und Taste ist in beiden
Richtungen 70px oder größer. Die Ecken des Glases sind mit 56px Radius
(R5,75mm) gerundet; jeder Text und jedes Ziel liegt im Umriss 3px innerhalb
des Rands (`test_node_bui`, Englisch und Deutsch, aufrecht und gedreht).

| Zeilen | Teil |
| --- | --- |
| 10 bis 29 | das Band: der Name des Bildschirms über das Glas; kein Ziel |
| 32 bis 47 | die Statuszeile: die Verbindung, ihre Balken, die Batterie |
| 52 bis 221 | der Körper: 2 Zeilen von 70px im Abstand von 74px, 2 × 2 Kacheln oder die Messwert-Karten |
| 226 bis 295 | die Leiste: ZURÜCK zuerst, wo der Bildschirm zurückgeht, 2 Schaltflächen von 70px |

ZURÜCK ist die erste Schaltfläche der Leiste, unten links, mit dem Wort
des Anzeigemoduls (`ZURÜCK`), wie beim runden Modul. Die Farben sind die
des Anzeigemoduls. Hat ein Bildschirm mehr Schaltflächen, als die Leiste
fasst, stehen die übrigen in der Zeile darüber. Eine Liste mit mehr Zeilen,
als passen, zeigt eine Seite ganzer Zeilen und in dieser Zeile eine Taste
`SEITE n`; die Taste zeigt die nächste Seite, und nach der letzten kommt
wieder die erste. Bei 2 Zeilen von 70px und einer Zeile für SEITE zeigt
eine Liste mit mehr als 2 Einstellungen je Seite 1 Einstellung. Ein Bandname, der bei 6x12 breiter
als das Glas ist, lässt sein erstes Wort weg: INA228-MESSBEREICH liest
sich MESSBEREICH. Die Kacheln des Hubs zeigen nur ihre Namen; die Kachel
KALIBRIEREN zeigt `KALIBRIERT` oder `NICHT KALIBRIERT`. Auf MAX/MIN heißt
die Taste `LÖSCHEN`. ZURÜCK beendet
KALIBRIEREN, wie beim runden Modul.

Ziffernfeld und Tastatur des Panels fassen auf 172px keine Tasten von
7,2mm. SHUNT und LÄNGE bekommen `-` und `+` des Panels mit
Wiederholung beim Halten (der erste Schritt beim Drücken, dann alle 150ms
ab 500ms), ab dem Wert in Kraft, in der Schrittweite des Werts (SHUNT 5,
10, 50 oder 100uΩ; LÄNGE 1mm bis 100mm und 5mm darüber, 0 unter 10mm),
im Bereich gehalten. NAME bekommt `<` und `>` für den Cursor und `-` und
`+` für das Zeichen darunter, in der Reihenfolge der runden Tastatur (A bis
Z, `-`, `_`, 0 bis 9, `.`, LEER), mit Wiederholung beim Halten. Hinter dem
Ende beginnt `+` ein Zeichen bei A und `-` bei LEER. Das Zeichen unter dem
Cursor steht in Klammern. ZURÜCK und OK stehen in der Leiste; ZURÜCK
behält den Wert davor. Ein NAME
verliert ein Zeichen durch ein LEER an seinem Ende: OK entfernt die
Leerzeichen an beiden Enden.

| Bildschirm | Zeigt |
| --- | --- |
| ![Der Startbildschirm, verbunden](img/de/c6node-boot-linked.png) | ein Panel hat sich in den 10s verbunden: SETUP bleibt |
| ![Der Startbildschirm](img/de/c6node-boot.png) | 3s nach dem Start: die Wortmarke, Rolle, Name, FIRMWARE, JuWi made, der Balken und SETUP (152 × 70px) |
| ![Die POWER-Startseite](img/de/c6node-meter.png) | die Karten der Rolle POWER, verbunden |
| ![Kein Sensor](img/de/c6node-no-sensor.png) | kein Fenster vom INA228: Striche, `KEIN SENSOR`, an USB |
| ![MAX/MIN](img/de/c6node-extremes.png) | höchste und tiefste Werte; ZURÜCK und LÖSCHEN |
| ![ANGLE, verbunden](img/de/c6node-angle.png) | +12,4° mit LÄNGE 60mm vom Panel |
| ![ANGLE ohne Verbindung](img/de/c6node-angle-local.png) | -23,0°, der Balken links der Mitte |
| ![Ein steiles Scharnier](img/de/c6node-angle-steep.png) | um Y, q 0,62g, nicht kalibriert |
| ![Ein zu steiles Scharnier](img/de/c6node-angle-too-steep.png) | q 0,31g: die Karten gedimmt |
| ![Keine LÄNGE](img/de/c6node-angle-no-length.png) | keine LÄNGE an beiden Enden |
| ![NULLPUNKT GESETZT](img/de/c6node-zero-set.png) | die 2s nach einem NULLPUNKT |
| ![NULLPUNKT abgelehnt](img/de/c6node-zero-panel.png) | NULLPUNKT mit Verbindung getippt |
| ![FERNKALIBRIERUNG](img/de/c6node-angle-remote.png) | eine Zentrale kalibriert ([Einstellungen und KALIBRIEREN von einer Zentrale](Nodes-angle-de.md#einstellungen-und-kalibrieren-von-einer-zentrale)) |
| ![Ein Schritt beim Aufwärmen](img/de/c6node-cal-warming.png) | KALIBRIEREN Schritt 3, während sich das Modul aufwärmt |
| ![AUFWÄRMEN](img/de/c6node-angle-warming.png) | nach dem Einschalten: die Temperatur steigt um 0.4°C/min ([Das Aufwärmen](Nodes-angle-de.md#das-aufwärmen)) |
| ![NULLPUNKT beim Aufwärmen abgelehnt](img/de/c6node-zero-warming.png) | NULLPUNKT getippt, während das Modul sich aufwärmt |
| ![AKKU SCHWACH](img/de/c6node-battery-low.png) | die Zelle bei 3,48V |
| ![Der Hub](img/de/c6node-setup-hub.png) | der Hub der Rolle POWER |
| ![Der ANGLE-Hub](img/de/c6node-setup-angle-hub.png) | der Hub der Rolle ANGLE |
| ![SENSOR](img/de/c6node-setup-sensor.png) | INA228-ADRESSE; SHUNT und INA228-MESSBEREICH auf den Seiten, die SEITE 2 und SEITE 3 zeigen |
| ![MONTAGE](img/de/c6node-setup-mount.png) | MODULACHSE, für den eigenen Bildschirm des Moduls; das Panel hat seine eigene ([Die zwei Einstellungen der Achse](Nodes-angle-de.md#die-zwei-einstellungen-der-achse)); LÄNGE und BOGENSKALA auf den nächsten Seiten |
| ![ANZEIGE](img/de/c6node-setup-screen.png) | DIMMEN NACH; AUTO-AUS und AUSRICHTUNG auf den nächsten Seiten |
| ![ROLLE](img/de/c6node-setup-role.png) | die Popup-Liste der ROLLE |
| ![INA228-ADRESSE](img/de/c6node-setup-addr.png) | die Popup-Liste der INA228-ADRESSE auf 0x45 |
| ![SHUNT](img/de/c6node-setup-shunt.png) | `-` und `+` des SHUNT bei 125uΩ |
| ![LÄNGE](img/de/c6node-setup-length.png) | `-` und `+` der LÄNGE bei 55mm |
| ![NAME](img/de/c6node-setup-name.png) | NAME: `F5B-` mit dem Cursor hinter dem Ende |
| ![I2C-SCAN](img/de/c6node-setup-scan.png) | I2C-SCAN: AXS5106L und QMI8658 des Boards mit Namen |
| ![UNGESPEICHERTE ÄNDERUNGEN](img/de/c6node-setup-leave.png) | zwei Änderungen; BLEIBEN in der Leiste, VERWERFEN und SPEICHERN darüber |
| ![KALIBRIEREN](img/de/c6node-cal-step.png) | Schritt 3, USB-C OBEN, 1,2s von 2s still gehalten; ZURÜCK und WEITER |
| ![KALIBRIEREN neu begonnen](img/de/c6node-cal-moved.png) | Schritt 3 vor 0,3s neu begonnen: `BEWEGT 11mg` in Bernstein |
| ![Das Ergebnis](img/de/c6node-cal-result.png) | \|g\| jeder Seite, ÜBERNOMMEN, GESPEICHERT |
| ![Ein Kantenschritt](img/de/c6node-cal-edge.png) | Schritt 5 im HOCHFORMAT erfasst: LINKE KANTE OBEN, der Name im Bezug USB-C unten |
| ![AUSSCHALTEN?](img/de/c6node-off-ask.png) | ab 5s losgelassen: AN LASSEN umrahmt |
| ![AKKU LEER](img/de/c6node-battery-empty.png) | unter 3,30V bei drei Lesungen in Folge: 2s, dann Deep Sleep |
| ![Ein Schritt erfasst](img/de/c6node-cal-taken.png) | die Seite erfasst: ihr \|g\|, die nächste Seite, WEITER |
| ![Abgelehnt](img/de/c6node-cal-refused.png) | ABGELEHNT: ERNEUT oder FERTIG |
| ![Der Hub mit einer Änderung](img/de/c6node-setup-hub-dirty.png) | SPEICHERN in Grün |
| ![NODE](img/de/c6node-setup-node.png) | ROLLE und NAME |
| ![LICHT](img/de/c6node-setup-light.png) | LICHT |
| ![INA228-MESSBEREICH](img/de/c6node-setup-range.png) | die Popup-Liste des INA228-MESSBEREICHS; das Band zeigt MESSBEREICH |
| ![Die Werte von LICHT](img/de/c6node-setup-light-pick.png) | die Popup-Liste von LICHT |
| ![MODULACHSE](img/de/c6node-setup-axis.png) | die Popup-Liste der MODULACHSE |
| ![BOGENSKALA](img/de/c6node-setup-arc.png) | die Popup-Liste der BOGENSKALA auf 45° |
| ![DIMMEN NACH](img/de/c6node-setup-dim.png) | die Popup-Liste von DIMMEN NACH |
| ![AUSRICHTUNG](img/de/c6node-setup-turn.png) | die Popup-Liste von AUSRICHTUNG, ihre Seite 2 mit USB-C UNTEN |
| ![Die Warnung des Ausschaltens](img/de/c6node-off-warn.png) | die BOOT-Taste 5s gehalten |
| ![Das Update](img/de/c6node-update-ask.png) | ein Firmware-Update: die BOOT-Taste 1s gehalten nimmt es an |
| ![Das laufende Update](img/de/c6node-update-send.png) | die Übertragung bei 42% |

`python3 tools/render_rnode.py --board c6147` schreibt jeden Bildschirm nach
`docs/img/c6node-*.png` und `docs/img/de/`; `--check` vergleicht sie mit
dem Rendern.

## Ausrichtung

AUSRICHTUNG im SETUP der Rolle ANGLE dreht das Display: HOCHFORMAT (172 x
320, USB-C oben, die Voreinstellung), USB-C LINKS oder USB-C RECHTS (320
x 172, das Board um 90° gedreht, sein USB-C-Ende zeigt nach links oder
rechts) oder USB-C UNTEN (172 x 320, das Board um 180° gedreht, das
Modul so, wie es in der Klammer sitzt, mit USB-C unten gesehen). Dann
liest jede Flügelseite die Startseite aufrecht. Die Zeile ist die dritte
der Kachel ANZEIGE, nach AUTO-AUS; nur dieses Board bietet sie. Ihre
Popup-Liste zeigt die 4 Möglichkeiten zu je 2 Zeilen auf 2 Seiten; SEITE n zeigt die andere. SAVE
speichert sie im NVS-Namensraum "node", Schlüssel "turn" (1 Byte: 0
HOCHFORMAT, 1 USB-C LINKS, 2 USB-C RECHTS, 3 USB-C UNTEN); ein
gespeicherter Wert außerhalb davon liest sich als HOCHFORMAT. Firmware,
die nur 3 Möglichkeiten bietet, liest eine gespeicherte 3 als
HOCHFORMAT. Startbildschirm und Startseite drehen sich bei jedem Start
und wenn SETUP sich schließt. Die Rolle POWER zeichnet im Hochformat, gleich was gespeichert ist.

Die Drehung betrifft nur das Display: MODULACHSE, die Achsenabbildung
der IMU, das Vorzeichen und die Kalibrierung bleiben. Die Speicherzugriffs-
steuerung (MADCTL) des JD9853 dreht das Bild: 0x00 im Hochformat, 0x60
(Zeilen und Spalten getauscht, Spalten umgekehrt) für USB-C LINKS, 0xA0
(getauscht, Zeilen umgekehrt) für USB-C RECHTS, 0xC0 (Zeilen und Spalten
umgekehrt, nicht getauscht) für USB-C UNTEN (`NC_LCD_MADCTL_*` im
Board-Header). Diese Richtungen folgen den Adressregeln des Controllers;
sie sind am Board nicht gemessen. Die 240 Spalten des Controllers halten
die 172 sichtbaren ab Spalte 34; im Querformat sind sie die Zeilen des
Bildes, und die 34 geht ins Zeilenfenster. USB-C UNTEN behält das
Fenster des Hochformats: auf beiden Seiten liegen 34 Spalten, also sind
die umgekehrten Spalten dieselben 172. Die Touch-Punkte drehen sich mit dem Bild
(`nui_turn_point()`).

Gedreht zeichnen Startbildschirm, ANGLE-Startseite und Popups in 320 x
172: die Zeile des Bands hält links den Namen und rechts die Statuszeile
(Zeilen 6 bis 23), die zwei Karten stehen nebeneinander (Zeilen 26 bis
85), darunter eine Statuszeile in 6x12, und die Leiste hält NULLPUNKT (Zeilen 99 bis 168).
Der gedrehte Startbildschirm hält die Wortmarke, Rolle, Name, FIRMWARE und
JuWi made in den linken 190px und den Balken, mit SETUP (220 × 70px) in
der Zeile der Leiste. Die Karten lassen ihre zweite Zeile weg
(BOGENSKALA, LÄNGE). Der Hub von SETUP, seine Listen, Popups und
Schrittschalter zeichnen aufrecht: das Display dreht zurück, solange sie
offen sind, und dreht wieder auf der Startseite und bei KALIBRIEREN.

KALIBRIEREN zeichnet gedreht einen Schritt in 4 Zeilen zwischen dem Band
(Zeilen 6 bis 23) und der Leiste: `SCHRITT 3 / 6` in 6x12 links der 6
Punkte (Zeilen 26 bis 39), der Name der Seite in 16x28 (Zeilen 41 bis
68), `2s STILL HALTEN` oder `ERFASST` in 6x12 links des Balkens der
Ruhe (Zeilen 70 bis 81), und die nächste Seite oder der Grund des
Neubeginns in 6x12 (Zeilen 83 bis 94). Die Leiste hält ZURÜCK, das
KALIBRIEREN beendet, und WEITER (Zeilen 99 bis 168). Das Ergebnis zeigt
`|g| JE SEITE` (Zeilen 26 bis 37), das |g| der 6 Seiten in 2 Zeilen zu 3
in 8x16 (Zeilen 40 bis 73) und ÜBERNOMMEN oder ABGELEHNT neben
GESPEICHERT, NICHT GESPEICHERT oder NEU KALIBRIEREN (Zeilen 78 bis 93);
die Leiste hält FERTIG oder ERNEUT und FERTIG.

KALIBRIEREN nimmt die AUSRICHTUNG, die bei seinem Start gilt, und hält
sie bis zu seinem Ende, das Ergebnis eingeschlossen; ERNEUT nimmt wieder
die geltende. SETUP hält seine Werte, solange es offen ist; AUSRICHTUNG
ändert sich also nur durch SAVE, das SETUP schließt. Ein Lauf dreht nie,
während das Board in einer Lage gehalten wird: eine Drehung würde die
Schritte umbenennen, WEITER unter dem Finger verschieben und das ganze
Bild neu zeichnen.

| Bildschirm | Zeigt |
| --- | --- |
| ![ANGLE, quer](img/de/c6land-angle.png) | +12,4°, verbunden: der Balken rechts der Mitte |
| ![ANGLE ohne Verbindung, quer](img/de/c6land-angle-local.png) | -23,0°: der Balken links der Mitte |
| ![Ein steiles Scharnier, quer](img/de/c6land-angle-steep.png) | um Y, q 0,62g |
| ![Ein zu steiles Scharnier, quer](img/de/c6land-angle-too-steep.png) | q 0,31g: die Karten gedimmt |
| ![Keine LÄNGE, quer](img/de/c6land-angle-no-length.png) | keine LÄNGE an beiden Enden |
| ![NULLPUNKT GESETZT, quer](img/de/c6land-zero-set.png) | die 2s nach einem NULLPUNKT |
| ![NULLPUNKT abgelehnt, quer](img/de/c6land-zero-panel.png) | NULLPUNKT mit Verbindung getippt |
| ![FERNKALIBRIERUNG, quer](img/de/c6land-angle-remote.png) | eine Zentrale kalibriert |
| ![AUFWÄRMEN, quer](img/de/c6land-angle-warming.png) | nach dem Einschalten: AUFWÄRMEN +0.4°C/min |
| ![NULLPUNKT beim Aufwärmen abgelehnt, quer](img/de/c6land-zero-warming.png) | NULLPUNKT getippt, während das Modul sich aufwärmt |
| ![AKKU SCHWACH, quer](img/de/c6land-battery-low.png) | die Zelle bei 3,48V |
| ![Der Startbildschirm, quer](img/de/c6land-boot.png) | der Startbildschirm der Rolle ANGLE gedreht |
| ![Der Startbildschirm, quer, verbunden](img/de/c6land-boot-linked.png) | ein Panel hat sich in den 10s verbunden: SETUP bleibt |
| ![Das Update, quer](img/de/c6land-update-ask.png) | ein angebotenes Firmware-Update |
| ![Die Warnung des Ausschaltens, quer](img/de/c6land-off-warn.png) | die BOOT-Taste 5s gehalten |
| ![AUSSCHALTEN?, quer](img/de/c6land-off-ask.png) | ab 5s losgelassen, in der Rolle ANGLE |
| ![AKKU LEER, quer](img/de/c6land-battery-empty.png) | unter 3,30V: 2s, dann Deep Sleep |
| ![Das laufende Update, quer](img/de/c6land-update-send.png) | die Übertragung bei 42% |
| ![KALIBRIEREN, quer](img/de/c6land-cal-step.png) | Schritt 3, USB-C OBEN, 1,2s von 2s still gehalten; ZURÜCK und WEITER |
| ![KALIBRIEREN neu begonnen, quer](img/de/c6land-cal-moved.png) | Schritt 3 vor 0,3s neu begonnen: `BEWEGT 11mg` in Bernstein |
| ![KALIBRIEREN beim Aufwärmen, quer](img/de/c6land-cal-warming.png) | Schritt 3, während sich das Modul aufwärmt |
| ![Ein Schritt erfasst, quer](img/de/c6land-cal-taken.png) | die Seite erfasst: ihr \|g\|, die nächste Seite, WEITER |
| ![Ein Kantenschritt, quer](img/de/c6land-cal-edge.png) | Schritt 5 mit USB-C LINKS erfasst: OBERE KANTE OBEN, danach UNTERE KANTE OBEN |
| ![Das Ergebnis, quer](img/de/c6land-cal-result.png) | \|g\| jeder Seite, ÜBERNOMMEN, GESPEICHERT |
| ![Abgelehnt, quer](img/de/c6land-cal-refused.png) | ABGELEHNT, NEU KALIBRIEREN: ERNEUT oder FERTIG |

`python3 tools/render_rnode.py --board c6147l` schreibt die Bildschirme im
Querformat, USB-C links, nach `docs/img/c6land-*.png` und `docs/img/de/`.
USB-C RECHTS zeigt dasselbe Bild; das Display dreht es andersherum.

USB-C UNTEN zeichnet das Bild, das Layout und die Touch-Ziele des
Hochformats, und das Display dreht das Bild um 180°. Die Touch-Punkte
drehen sich mit. Die Namen von KALIBRIEREN sind die der Tabelle oben.

| Bildschirm | Zeigt |
| --- | --- |
| ![Der Startbildschirm, USB-C UNTEN](img/de/c6bottom-boot.png) | der Startbildschirm der Rolle ANGLE |
| ![ANGLE, USB-C UNTEN](img/de/c6bottom-angle.png) | +12,4°, verbunden |
| ![KALIBRIEREN, USB-C UNTEN](img/de/c6bottom-cal-step.png) | Schritt 3, USB-C OBEN |
| ![Ein Kantenschritt, USB-C UNTEN](img/de/c6bottom-cal-edge.png) | Schritt 5 erfasst: LINKE KANTE OBEN, die Kante links im Bild; danach RECHTE KANTE OBEN |
| ![Das Ergebnis, USB-C UNTEN](img/de/c6bottom-cal-result.png) | \|g\| jeder Seite, ÜBERNOMMEN, GESPEICHERT |

`python3 tools/render_rnode.py --board c6147b` schreibt sie nach
`docs/img/c6bottom-*.png` und `docs/img/de/`.

## Touch

Ein Tipp wirkt, wenn der Finger auf dem Ziel abhebt, auf dem er aufsetzte;
eine Bewegung von mehr als 12px (1,2mm) tippt nichts und bewegt nichts:
kein Wischen, kein Blättern durch Ziehen. Der AXS5106L wird alle 20ms an
0x63 gelesen: Register 0x01 geschrieben, ein Stop, 6 Bytes gelesen; sein x
läuft im Bild von rechts nach links und wird gespiegelt (`axs5106_map()`).
Jede Berührung zählt als Aktivität für Dimmen und AUTO-AUS der
Selbsthaltung; solange ein Popup der Selbsthaltung steht, zählen nur sein
AUS und AN LASSEN.

SETUP öffnet sich nur über die Taste SETUP des Startbildschirms, aufrecht
oder gedreht, die ganzen 10s und mit oder ohne verbundenes Panel
([Startbildschirm](Nodes-round-de.md#startbildschirm)). Die ANGLE-Startseite
zeigt NULLPUNKT immer, gedimmt, solange ein Panel verbunden ist; sie hat
keine Taste SETUP und keine verborgene Taste: Kein Halten und kein Tipp
auf das Glas zeigt etwas. Ein Popup der Selbsthaltung oder der
Update-Bildschirm über der Startseite nimmt seine Berührungen selbst, und
sein erster Tipp erreicht AUS oder AN LASSEN. Ein Panel, das sich
verbindet, verlässt ein offenes SETUP nicht.

Der Anzeige-Task läuft alle 20ms. Eine neue Seite oder eine, deren
Elemente sich verschoben haben, hinzugekommen oder weggefallen sind (ein
neuer Scharnier-Bereich fügt eine Zeile hinzu oder nimmt eine weg), wird
ganz gezeichnet und gesendet: 110.080 Byte auf dem SPI-Bus (Serial
Peripheral Interface) bei 40MHz (5MB/s), etwa 22ms. Sonst gehen nur die
Kästen, deren Inhalt sich geändert hat, jeder zuerst ganz gezeichnet. Die
Messwerte der ANGLE-Startseite ändern sich mit jedem Winkel-Frame, 50-mal
pro Sekunde: aufrecht die zwei Karten und die Scharnier-Zeile, deren q
sich im Bereich STEIL mit jedem Frame ändert, höchstens 53.584 Byte,
10,7ms auf dem Bus; gedreht 50.832 Byte, 10,2ms. Ein gedrücktes Aussehen,
das sich in denselben 20ms wie die Messwerte ändert, geht allein, die
Messwerte 20ms später, so senden keine 20ms beides. Der Scharnier-Bereich
hält 0,01g über seine Schwelle hinaus ([Die Bildschirme des runden Moduls](Nodes-round-de.md)).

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
[Web-Flasher](../flasher/README.md) führt es als C6-1.47-Modul; er schreibt
das Image an 0x0.

## Bekannte Einschränkungen

- Die Lage des Touch zum Glas, die Richtungen
  der Drehungen ins Querformat (aus den MADCTL-Regeln des Controllers
  abgelesen), die Farben, die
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
