# Teile bei Amazon.de

<sub>[English](AmazonParts.md) · **Deutsch**</sub>

> **Werbung.** Die Verweise auf Amazon.de auf dieser Seite sind Affiliate-Verweise
> und mit *Anzeige* gekennzeichnet. Als Amazon-Partner verdiene ich an
> qualifizierten Verkäufen: Der Autor des Projekts, Julian Wingert, erhält von
> Amazon eine Provision, wenn du über einen davon kaufst. Der Preis
> bleibt für dich gleich.

Diese Seite nennt die Platinen von rcbench, die es bei Amazon.de gibt, ihre
Aufgabe und was du vor der Bestellung prüfen musst. Sie ist nicht die
vollständige Teileliste: Der
[Konfigurator](https://subtilitas.github.io/rcbench/) nennt alle Teile
des gewählten Aufbaus mit Herstellerseiten. Kein Teil muss von Amazon kommen.

Die Angebote wurden am 26. und 30. Dezember 2026 gefunden. Ein Verkäufer kann sein
Angebot ändern. Vergleiche vor der Bestellung die Modellbezeichnung im Angebot
mit dem Namen in der Tabelle. Preise und Verfügbarkeit stehen bei Amazon.de.
Die Bilder sind Renderings der [mechanischen Modelle](../hardware/mechanical/README.md)
von rcbench, keine Produktfotos: Das gelieferte Teil kann anders aussehen.

## Der Prüfstand

Jeder Prüfstand braucht das Panel und den IOmcu. Die INA3221-Platine gehört zum
rbmod-Carrier und ist an einem Prüfstand ohne ihn optional. Der AS5600 und die Karte sind optional.

| Platine | Aufgabe | Vor der Bestellung prüfen | Bestellen |
| --- | --- | --- | --- |
| <img src="https://raw.githubusercontent.com/subtilitas/rcbench/main/hardware/mechanical/renders/pcb/panel_7b.png" alt="Render: Waveshare ESP32-P4-WIFI6-Touch-LCD-7B" width="160"><br>Waveshare ESP32-P4-WIFI6-Touch-LCD-7B | Das Panel: 7-Zoll-Touch-Display mit 1024 × 600 Pixeln, Bedienoberfläche, Einstellungen, SD-Karte und WLAN | Die Platine braucht einen ESP32-P4 mit Chip-Revision 3.2. Frage den Verkäufer nach der Revision: Ältere Ware kann eine frühere haben. Die Kamera wird nicht gebraucht. | [Amazon.de (Anzeige)](https://www.amazon.de/dp/B0FSXGK4TG?tag=rcbench-21) |
| <img src="https://raw.githubusercontent.com/subtilitas/rcbench/main/hardware/mechanical/renders/pcb/rp2350_can.png" alt="Render: Waveshare RP2350-CAN" width="160"><br>Waveshare RP2350-CAN | Der IOmcu (Input/Output-Mikrocontroller): Ausgänge für Servo und ESC (Electronic Speed Controller, Motorregler), Messungen, Protokolle und die CAN-Verbindung (Controller Area Network) zum Panel | Die Platine hat den CAN-Controller XL2515 und eine 3-polige Schraubklemme. Ein Pico mit CAN-Zusatzplatine ersetzt sie nicht. | [Amazon.de (Anzeige)](https://www.amazon.de/dp/B0F4JH65HY?tag=rcbench-21) |
| <img src="https://raw.githubusercontent.com/subtilitas/rcbench/main/hardware/mechanical/renders/pcb/ina3221_module.png" alt="Render: DAOKAI INA3221" width="160"><br>DAOKAI INA3221, 3 Kanäle | Misst Spannung und Strom der Versorgung von Servos und Programmierports | Shunts mit 0,1Ω, Aufdruck R100, und eine Reihe mit 8 Löchern von VS bis TC. Der Prüfstand lehnt einen Chip mit der Die-ID 0x1408 statt 0x3220 ab. | [Amazon.de (Anzeige)](https://www.amazon.de/dp/B0B5D3PVFR?tag=rcbench-21) |
| AYWHP AS5600, magnetischer Winkelsensor | Misst am Prüfstand den Winkel eines Servohorns oder eines Ruders, 12 Bit, 0,09° je Schritt | An einem Prüfstand in Gebrauch. Der Magnet muss diametral magnetisiert sein, Nord und Süd nebeneinander: Ein axial magnetisierter liefert keinen Winkel. Prüfe, ob der Magnet dabei ist. Die Platine hat die Pads VCC, GND, SDA, SCL, DIR, GPO und OUT. | [Amazon.de (Anzeige)](https://www.amazon.de/dp/B0FH1Y3GLG?tag=rcbench-21) |
| Intenso microSD-Karte, Class 10, mit SD-Adapter | Speichert die Logs, die Sicherungen der Servos und die Bildschirmfotos des Panels. Das Panel läuft auch ohne sie. | FAT32 oder exFAT, so wie Karten aus dem Laden kommen. Karten bis 32GB kommen mit FAT32. | [Amazon.de (Anzeige)](https://www.amazon.de/dp/B007UK0E2W?tag=rcbench-21) |

Verdrahtung und erster Start: [Erster Lauf auf der Hardware](FirstRun-de.md).
Trägerplatine für die RP2350-CAN: [Den Carrier aufbauen](BuildCarrier-de.md).

## Teile des rbmod-Carriers

Diese neun Teile gehören nur zum rbmod-Carrier. Ein von Hand verdrahteter
Prüfstand braucht sie nicht. Der Carrier holt 15V von einem USB-C-Ladegerät und
macht daraus 5V ([Den Carrier aufbauen](BuildCarrier-de.md)).

| Modul | Aufgabe | Vor der Bestellung prüfen | Bestellen |
| --- | --- | --- | --- |
| <img src="https://raw.githubusercontent.com/subtilitas/rcbench/main/hardware/mechanical/renders/pcb/usbc_pd_trigger.png" alt="Render: USB-C-PD-Trigger" width="160"><br>ARCELI PD/QC/AFC-Schnelllade-Decoy-Trigger-Modul, 3 Stück | M6: der USB-C-PD-Trigger (Power Delivery). Er holt 15V vom USB-C-Ladegerät. Die Anleitung stellt ihn auf 15V: S1 aus, S2 aus, S3 ein. | Ein DIP-Schalter mit 3 Stellen (S1 bis S3), eine Platine von 31mm x 20mm und große Löcher GND und VCC. Das Angebot nennt die Spannungen 5V, 9V, 12V, 15V und 20V. | [Amazon.de (Anzeige)](https://www.amazon.de/dp/B0CH37FZ9N?tag=rcbench-21) |
| <img src="https://raw.githubusercontent.com/subtilitas/rcbench/main/hardware/mechanical/renders/pcb/dcdc_buck_mini.png" alt="Render: Buck-Wandler Mini560" width="160"><br>Yneagin Mini560, Buck-Wandler, 6 Stück | M7 und M8, 2 nötig: macht aus den 15V 5V. Einer versorgt das Panel, einer die Programmierports. | Die Version mit 5V: Andere Versionen haben 3,3V, 9V oder 12V. Eingang 7V bis 20V, Platine von 30mm x 18mm und das Pad EN. | [Amazon.de (Anzeige)](https://www.amazon.de/dp/B0HQ5S4YC2?tag=rcbench-21) |
| <img src="https://raw.githubusercontent.com/subtilitas/rcbench/main/hardware/mechanical/renders/pcb/usbc_plug_breakout.png" alt="Render: USB-C-Stecker auf einer kleinen Platine" width="160"><br>USB-C-Stecker auf einer kleinen Platine mit Lötpunkten | Verbindet den PD mini mit dem Carrier: Er steckt im USB-C-Eingang des PD mini, 4 Kabel gehen an J6 ([Den Carrier aufbauen](BuildCarrier-de.md)). | An einem Prüfstand in Gebrauch. Ein Stecker, keine Buchse, mit Lötpunkten für V, G, D+ und D-. Der Carrier legt 15V an V: Prüfe vor dem Anstecken mit dem Multimeter, welcher Punkt V ist und dass V und G nicht verbunden sind. | [Amazon.de (Anzeige)](https://www.amazon.de/dp/B0GRGNBBYY?tag=rcbench-21) |
| Anker USB-C-Ladegerät, 65W | Das Steckernetzteil für den ganzen Prüfstand: Es versorgt M6 mit 15V. | An einem Prüfstand in Gebrauch. Im Aufdruck der Ausgänge muss 15V bei 3A stehen, mindestens 45W. An einem Ladegerät mit mehreren Anschlüssen steckt nur der Prüfstand: Mit einem zweiten Gerät teilt sich die Leistung auf. Dazu gehört ein USB-C-Kabel mit USB-C an beiden Enden. | [Amazon.de (Anzeige)](https://www.amazon.de/dp/B094QKV6S8?tag=rcbench-21) |
| HuaLiSiJi USB-C-Verlängerung zum Einbau, Winkelstecker 90° | Bringt den USB-C-Eingang von M6 an die Wand des Gehäuses. | USB 3.1 oder 3.2: Ein Kabel, das nicht alle Signale weiterleitet, lässt manche Netzteile nicht auf 15V schalten. Die Buchse wird mit zwei Schrauben M3x6 befestigt. | [Amazon.de (Anzeige)](https://www.amazon.de/dp/B0FSQ8WNML?tag=rcbench-21) |
| QWORK JST-PH-Steckersatz mit Crimpkontakten | Die Buchsen J3, J4, J5, J7 und J9 des Carriers und die Stecker ihrer Kabel. | Rastermaß 2,0mm (PH), nicht 2,5mm (XH). Der Carrier braucht 2 Buchsen mit 2 Pins und 3 mit 4 Pins, alle stehend. Prüfe, ob Litze im Satz ist: Die Stecker brauchen Litze und eine Crimpzange. | [Amazon.de (Anzeige)](https://www.amazon.de/dp/B0DRYBHTQ8?tag=rcbench-21) |
| QWORK Silikonlitze | Die Leitungen im Gehäuse des Prüfstands. An einem Prüfstand in Gebrauch. | Zwei Stärken: 1 bis 1,5mm² für die Leitungen von PD mini und XT60-Buchse, 0,3 bis 0,4mm² für die Kabel mit JST-PH-Steckern. Wähle die Stärke im Angebot aus. | [Amazon.de (Anzeige)](https://www.amazon.de/dp/B0BTBBV5FK?tag=rcbench-21) |
| Leloco Not-Aus-Taster, 16mm, rastend | Der STOP-Taster in der Wand des Gehäuses. Gedrückt öffnet er die Sicherheitsleitung an J3: Der Prüfstand geht auf SAFE und schaltet seine Ausgänge aus. | Für ein Loch von 16mm, rastend, mit einem Öffner (NC). Ein Taster nur mit Schließer (NO) wirkt nicht als Stopp. Suche vor dem Einbau mit dem Multimeter die zwei Fahnen: nahe 0Ω losgelassen, offen gedrückt. Prüfe ihn nach dem Einbau, mit Hardware-STOP auf EIN unter SETUP > PANEL: Gedrückt zeigt der Prüfstand HWSTOP. | [Amazon.de (Anzeige)](https://www.amazon.de/dp/B0F4CTNY2Q?tag=rcbench-21) |
| RUNCCI-YUN XT60-Buchse zum Einbau, mit Gummikappe | Die Ausgangsbuchse in der Wand des Gehäuses. Sie führt den Ausgang des PD mini. Stecke keinen Akku an. | XT60E-F: die Buchse mit den weiblichen Kontakten und ein Flansch mit 2 Löchern für M3-Schrauben. Zwei Senkkopfschrauben M3x8 halten sie. | [Amazon.de (Anzeige)](https://www.amazon.de/dp/B0D46GSRCM?tag=rcbench-21) |

## Schrauben des Gehäuses

Die Einkaufsliste für den Baumarkt, zum Beispiel Hornbach oder Bauhaus. Bei jeder
Zahl sind mindestens 2 Stück Reserve dabei.

| Kaufen | Teil | Wofür |
| --- | --- | --- |
| 12 | Senkkopfschraube M3 × 6mm (DIN 965 oder DIN 7991) | Carrier 6, XT60-Buchse 2, USB-C-Buchse 2 |
| 6 | Senkkopfschraube M2,5 × 16mm (DIN 965 oder DIN 7991) | Panel 4 |
| 8 | Kunststoffscheibe M3, außen 7mm, 0,5mm dick | unter dem Carrier 6 |
| 10 | Gewindeeinsatz M3 zum Einschmelzen, 4mm lang | Carrier 6, XT60-Buchse 2 |

Den PD mini halten die 4 Schrauben, die bei ihm dabei sind. Nimm die Schrauben
genau in diesen Längen: Eine längere stößt an das Panel oder auf den Gehäuseboden.
Das von dschmibee angepasste Gehäuse braucht keine Einsätze und keine Scheiben
([Schrauben für das Gehäuse](BuildCarrier-de.md#schrauben-für-das-gehäuse)).

Was der Baumarkt nicht hat, gibt es in diesen Packungen:

| Packung | Wofür | Vor der Bestellung prüfen | Bestellen |
| --- | --- | --- | --- |
| FandWay Senkkopfschrauben M2, M2,5 und M3, 900 Teile mit Muttern und Scheiben | Die Schrauben des Gehäuses: 4 × M2,5 × 16mm für das Panel, M3 × 8mm für XT60-Buchse, USB-C-Buchse und Carrier ([Den Carrier aufbauen](BuildCarrier-de.md)) | Die kürzeste M3-Schraube im Kasten ist 8mm lang. Das Gehäuse ist für M3 × 6mm gemacht: An der USB-C-Buchse steht die 8mm-Schraube innen 1mm vor, am Carrier passt sie nur mit Senkkopf und den isolierenden Scheiben. Die Metallscheiben aus dem Kasten ersetzen diese nicht. | [Amazon.de (Anzeige)](https://www.amazon.de/dp/B08CXDXYJY?tag=rcbench-21) |
| Jeboler Kunststoffscheiben | Isolierende M3-Scheiben unter dem Carrier, eine auf jedem seiner 6 Pfosten | M3, 7,0mm × 0,5mm. Kunststoff, kein Metall: Sie halten das Metall der Gewindeeinsätze von einer 5V-Leiterbahn fern. Eine dickere Scheibe lässt der Schraube weniger Gewinde. | [Amazon.de (Anzeige)](https://www.amazon.de/dp/B0D4952M2T?tag=rcbench-21) |
| ruthex Gewindeeinsätze M3 | Die Gewinde im gedruckten Gehäuse: 6 für den Carrier, 2 für die XT60-Buchse. Du schmilzt sie mit dem Lötkolben ein. Die Klammer eines Winkelmoduls braucht denselben Einsatz. | Die kurze Ausführung RX-M3Sx4.0, 4,0mm lang. Die Löcher sind 5,0mm tief, die übliche Ausführung RX-M3x5.7 ist also zu lang. | [Amazon.de (Anzeige)](https://www.amazon.de/dp/B09ZHSGHXD?tag=rcbench-21) |

## Drehknopf und Funkmodule

Diese Platinen sind optional. Jede verbindet sich über Bluetooth LE (Low
Energy) mit dem Panel. Ausnahmen sind die Core2350B, der ADXL345, der Buck-Wandler, das INA228-Modul und der XT60-Stecker: Sie
werden an ein Modul verdrahtet.

| Platine | Aufgabe | Vor der Bestellung prüfen | Bestellen |
| --- | --- | --- | --- |
| <img src="https://raw.githubusercontent.com/subtilitas/rcbench/main/hardware/mechanical/renders/parts/m5dial.png" alt="Render: M5Stack Dial v1.1" width="160"><br>M5Stack Dial v1.1 | Ein Funk-Drehknopf für das Panel; sein rundes Display zeigt, worauf der Knopf wirkt ([Das M5Stack Dial](Dial-de.md)) | Version 1.1 | [Amazon.de (Anzeige)](https://www.amazon.de/dp/B0FDK21R1P?tag=rcbench-21) |
| <img src="https://raw.githubusercontent.com/subtilitas/rcbench/main/hardware/mechanical/renders/pcb/esp32_s3_lcd_185.png" alt="Render: Waveshare ESP32-S3-Touch-LCD-1.85" width="160"><br>Waveshare ESP32-S3-Touch-LCD-1.85 | Das runde Modul: misst die Leistung oder den Winkel eines Ruders ([Die Bildschirme des runden Moduls](Nodes-round-de.md)) | Die Version mit Touch. Für die Leistungsmessung kommt eine INA228-Platine dazu. | [Amazon.de (Anzeige)](https://www.amazon.de/dp/B0DK9FZ72X?tag=rcbench-21) |
| RmtcBal LiPo-Zelle, Typ 102540, 3,7V, 1100mAh, 1,25mm-Stecker | Die Zelle des runden Moduls im gedruckten Gehäuse | 25mm x 41,2mm x 9,8mm mit 2-poligem 1,25mm-Stecker. **Prüfe die Polung vor dem Anstecken:** Halte den Stecker mit der Nase nach oben vor die Buchse BAT, die Nase zeigt zum Schlitz der Buchse. Das rote Kabel muss auf der Seite mit dem Aufdruck + liegen, neben der Taste PWR. So zeigt es die Zeichnung des Verkäufers. Liegt es auf der anderen Seite, [tausche die zwei Kabel](#die-kabel-einer-zelle-tauschen). Eine Platine ohne 2.0 oder 2.1 auf der Rückseite hat keinen Verpolungsschutz. | [Amazon.de (Anzeige)](https://www.amazon.de/dp/B0G48HHJ5K?tag=rcbench-21) |
| <img src="https://raw.githubusercontent.com/subtilitas/rcbench/main/hardware/mechanical/renders/pcb/esp32_s3_lcd_169.png" alt="Render: Waveshare ESP32-S3-Touch-LCD-1.69" width="160"><br>Waveshare ESP32-S3-Touch-LCD-1.69 | Das 1.69-Modul: misst den Winkel eines Ruders oder die Leistung ([Das 1.69-Modul](Nodes-ws169-de.md)) | Die Version mit Touch. Sie lädt die Zelle des gedruckten Gehäuses, Typ 702030 (380mAh), über USB-C. Für die Leistungsmessung kommt eine INA228-Platine dazu. | [Amazon.de (Anzeige)](https://www.amazon.de/dp/B0D3GDH7VD?tag=rcbench-21) |
| Sunkoo LiPo-Zelle, Typ 702030, 3,7V, 380mAh, 1,25mm-Stecker | Die Zelle des 1.69-Moduls im gedruckten Gehäuse | **Prüfe die Polung vor dem Anstecken: Diese Platine hat keinen Verpolungsschutz.** Die Zellen in Gebrauch waren richtig gepolt, das Bild des Verkäufers zeigt die Kabel andersherum. Halte den Stecker mit der Nase nach oben vor die Buchse BAT, die Nase zeigt zum Schlitz der Buchse: Das rote Kabel muss auf der Seite mit dem Aufdruck + liegen. Liegt es auf der Seite mit dem -, [tausche die zwei Kabel](#die-kabel-einer-zelle-tauschen). | [Amazon.de (Anzeige)](https://www.amazon.de/dp/B0GJSCC92V?tag=rcbench-21) |
| <img src="https://raw.githubusercontent.com/subtilitas/rcbench/main/hardware/mechanical/renders/pcb/es3c28p.png" alt="Render: LCDWIKI ES3C28P" width="160"><br>LCDWIKI ES3C28P | Das Anzeigemodul und der Bildschirm des Servo Moduls ([Die Sensormodule](Nodes-de.md)) | 2,8 Zoll, ESP32-S3 mit 16MB Flash und kapazitivem Touch. Auf einer Platine mit ESP32-WROOM-32 oder resistivem Touchscreen läuft das Image nicht. | [Hosyond bei Amazon.de (Anzeige)](https://www.amazon.de/dp/B0GL1HHQF4?tag=rcbench-21), [Ulegqin bei Amazon.de (Anzeige)](https://www.amazon.de/dp/B0HJZ3S26Q?tag=rcbench-21) |
| <img src="https://raw.githubusercontent.com/subtilitas/rcbench/main/hardware/mechanical/renders/pcb/matek_mbec12s.png" alt="Render: Matek mBEC12S" width="160"><br>Matek mBEC12S, Buck-Wandler | Macht aus der Akkuspannung 5V für das Anzeigemodul ([Die Sensormodule](Nodes-de.md)) | Eingang 6V bis 60V. Der Ausgang liefert ab Werk 5V; Lötpads stellen ihn auf 9V oder 12V. Der Eingang hat keinen Verpolschutz. Matek warnt vor Fälschungen: Miss die 5V, bevor du eine Platine anschließt. | [Amazon.de (Anzeige)](https://www.amazon.de/dp/B0D459FGTY?tag=rcbench-21) |
| <img src="https://raw.githubusercontent.com/subtilitas/rcbench/main/hardware/mechanical/renders/pcb/esp32_c6_zero.png" alt="Render: Waveshare ESP32-C6-Zero" width="160"><br>Waveshare ESP32-C6-Zero, 2 Stück | Der Controller des Leistungsmoduls und des Auswuchtmoduls ([Die Sensormodule](Nodes-de.md)) | Mindestens 4MB Flash | [Amazon.de (Anzeige)](https://www.amazon.de/dp/B0F12PRH9G?tag=rcbench-21) |
| <img src="https://raw.githubusercontent.com/subtilitas/rcbench/main/hardware/mechanical/renders/pcb/gy291_adxl345.png" alt="Render: GY-291" width="160"><br>GY-291-Breakout mit ADXL345, 2 Stück | Der Vibrationssensor des ADXL345-Auswuchtmoduls ([Das ADXL345-Auswuchtmodul](Nodes-adxl345-de.md)) | CS und SDO müssen auf der Stiftleiste liegen: Das Modul liest den Sensor über SPI (Serial Peripheral Interface). | [Amazon.de (Anzeige)](https://www.amazon.de/dp/B07XL8JS9V?tag=rcbench-21) |
| <img src="https://raw.githubusercontent.com/subtilitas/rcbench/main/hardware/mechanical/renders/pcb/core2350b.png" alt="Render: Waveshare Core2350B" width="160"><br>Waveshare Core2350B | Der IOmcu des Servo Moduls mit 9 Servoports ([Das Servo Modul in den Bildschirmen des Prüfstands](RemoteServo-de.md)) | Das Servo Modul braucht zusätzlich die Display-Platine ES3C28P aus dieser Tabelle. | [Amazon.de (Anzeige)](https://www.amazon.de/dp/B0FHHD3VRX?tag=rcbench-21) |
| <img src="https://raw.githubusercontent.com/subtilitas/rcbench/main/hardware/mechanical/renders/pcb/ina228_xt90.png" alt="Render: INA228-Modul mit XT90-Steckern" width="160"><br>INA228-Modul mit 2 XT90-Steckern, verkauft von Momfin | Der Sensor für Strom und Spannung eines Leistungsmoduls: Er sitzt zwischen Akku und ESC ([Die Sensormodule](Nodes-de.md)) | Der Aufdruck BIFRC V1.1 auf der Platine und 0m50 auf dem Shunt: Das sind 0,5mΩ, stelle also MODUL-SHUNT auf 500µΩ. Mit den voreingestellten 200µΩ zeigt der Strom das 2,5-Fache. Die Versorgung ist 3,3V an V, nicht 5V. | [Amazon.de (Anzeige)](https://www.amazon.de/dp/B0GXKDHCHP?tag=rcbench-21) |
| RUNCCI-YUN XT60-Stecker zum Einbau | Der Eingang eines Leistungsmoduls, das aus einer INA228-Platine selbst gebaut ist: Hier steckst du den Akku an. | XT60E-M: der Stecker mit den männlichen Kontakten, für die Akkuseite. Der Ausgang zum ESC braucht die Buchse XT60E-F, sie steht beim Carrier. | [Amazon.de (Anzeige)](https://www.amazon.de/dp/B0D46DTBJG?tag=rcbench-21) |

### Die Kabel einer Zelle tauschen

Die Kontakte im 1,25mm-Stecker lassen sich herausziehen und am anderen Platz
wieder einstecken. Die Zelle steht immer unter Spannung: Ihre zwei Kontakte dürfen
sich nie berühren, auch nicht über ein gemeinsames Stück Metall.

1. Hebe die kleine Plastikzunge über dem ersten Kontakt mit einer Nadel an und
   ziehe das Kabel nach hinten heraus.
2. Umwickle diesen Kontakt sofort mit Isolierband.
3. Ziehe den zweiten Kontakt genauso heraus und stecke ihn auf den leeren Platz
   des ersten, bis er einrastet.
4. Entferne das Isolierband und stecke den ersten Kontakt auf den anderen Platz.
5. Halte den Stecker wieder vor die Buchse: Rot liegt auf der Seite mit dem +.
   Prüfe mit dem Multimeter: etwa 3,7V zwischen den Kontakten, Plus an Rot.

## Teile ohne Angebot

Für diese Teile wurde bei Amazon.de kein Angebot gefunden. Der
[Konfigurator](https://subtilitas.github.io/rcbench/) hat dafür
Herstellerseiten oder eine Websuche.

- WeAct Studio PD Power Mini V1 Buck, die programmierbare Versorgung. Die
  Platine gibt es bei AliExpress.
- MATEK I2C-INA-BM

Waveshare, M5Stack, WeAct Studio, DAOKAI, LCDWIKI, Hosyond, MATEK, ARCELI,
AYWHP, Momfin, Yneagin, Anker, HuaLiSiJi, QWORK, RUNCCI-YUN, RmtcBal, Sunkoo, ruthex, FandWay, Leloco, Jeboler, Intenso, AliExpress und Amazon sind Namen ihrer Inhaber. rcbench ist unabhängig: nicht von ihnen unterstützt oder
gesponsert. Die oben genannte Provision ist die einzige Verbindung zu Amazon.
