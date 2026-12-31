# Teile bei Amazon.de

<sub>[English](AmazonParts.md) · **Deutsch**</sub>

> **Werbung.** Die Verweise auf Amazon.de auf dieser Seite sind Affiliate-Verweise
> und mit *Anzeige* gekennzeichnet. Als Amazon-Partner verdiene ich an
> qualifizierten Verkäufen: Der Autor des Projekts, Julian Wingert, erhält von
> Amazon eine Provision, wenn du über einen davon kaufst. Der Preis
> bleibt für dich gleich.

Hier findest du die Teile für die RCbench und wo du sie bekommst. Zu jedem Teil
steht, was es macht und worauf du beim Kauf achtest. Du kannst alles auch woanders kaufen.

**Was brauchst du?**

1. [Die Teile für die RCbench](#das-brauchst-du-für-die-rcbench)
2. [Schrauben: der Einkaufszettel](#schrauben-der-einkaufszettel)
3. [Extras, nur wenn du magst](#extras-nur-wenn-du-magst): Drehknopf, Winkelmodul,
   Leistungsmodul, Auswuchtmodul, Servo Modul

Vergleiche vor dem Bestellen den Namen im Angebot mit dem Namen in der Tabelle: Ein
Verkäufer kann sein Angebot ändern. Die Bilder sind am Computer erzeugt, das
gelieferte Teil kann etwas anders aussehen. Stand der Angebote: 30. Dezember 2026.

## Das brauchst du für die RCbench

Diese Liste gilt für die RCbench mit Carrier, der Grundplatine, auf der alles
sitzt. So baust du sie auf, Schritt für Schritt mit Bildern:
[Die RCbench aufbauen](BuildBench-de.md). Alle Einzelheiten:
[Den Carrier aufbauen](BuildCarrier-de.md).

| Teil | Was macht es? | Darauf achten | Bestellen |
| --- | --- | --- | --- |
| <img src="https://raw.githubusercontent.com/subtilitas/rcbench/main/hardware/mechanical/renders/pcb/panel_7b.png" alt="Computerbild: 1 × Panel" width="160"><br>**1 × Panel** | Der Touch-Bildschirm mit 7 Zoll. Hier bedienst du alles und siehst die Messwerte. | Waveshare ESP32-P4-WIFI6-Touch-LCD-7B. Die Chip-Revision muss 3.2 sein. Bei der Alternative liefert sie der Verkäufer Bolin (das ist Waveshare). Jeden anderen Verkäufer frage vorher danach. Eine Kamera brauchst du nicht. | [Amazon.de (Anzeige)](https://www.amazon.de/dp/B0FSXGK4TG?tag=rcbench-21)<br>Alternative, wenn ausverkauft: [Amazon.de (Anzeige)](https://www.amazon.de/dp/B0FVGBQR81?tag=rcbench-21) |
| <img src="https://raw.githubusercontent.com/subtilitas/rcbench/main/hardware/mechanical/renders/pcb/rp2350_can.png" alt="Computerbild: 1 × RP2350-CAN" width="160"><br>**1 × RP2350-CAN** | Die kleine Platine, die Servos und Motorregler steuert und misst. | Waveshare RP2350-CAN, mit einer Schraubklemme für 3 Kabel. Ein Raspberry Pi Pico passt nicht, auch nicht mit CAN-Zusatzplatine. | [Amazon.de (Anzeige)](https://www.amazon.de/dp/B0F4JH65HY?tag=rcbench-21) |
| <img src="https://raw.githubusercontent.com/subtilitas/rcbench/main/hardware/mechanical/renders/pcb/ina3221_module.png" alt="Computerbild: 1 × INA3221" width="160"><br>**1 × INA3221** | Misst Spannung und Strom der Servos. | DAOKAI INA3221 mit 3 Kanälen. Auf den Messwiderständen steht R100. Die Platine hat eine Reihe mit 8 Löchern, von VS bis TC. | [Amazon.de (Anzeige)](https://www.amazon.de/dp/B0B5D3PVFR?tag=rcbench-21) |
| <img src="https://raw.githubusercontent.com/subtilitas/rcbench/main/hardware/mechanical/renders/pcb/usbc_pd_trigger.png" alt="Computerbild: 1 × USB-C-Platine" width="160"><br>**1 × USB-C-Platine** | Holt 15V aus dem Steckernetzteil. | ARCELI, 3 Stück in der Packung. Platine 31mm x 20mm, mit einem kleinen Schalterblock (3 Schalter) und zwei großen Löchern, GND und VCC. Im Angebot müssen 15V stehen. | [Amazon.de (Anzeige)](https://www.amazon.de/dp/B0CH37FZ9N?tag=rcbench-21) |
| <img src="https://raw.githubusercontent.com/subtilitas/rcbench/main/hardware/mechanical/renders/pcb/dcdc_buck_mini.png" alt="Computerbild: 2 × Spannungswandler" width="160"><br>**2 × Spannungswandler** | Machen aus 15V die 5V für das Panel und für J1. | Yneagin Mini560, 6 Stück in der Packung. Wähle die Version mit **5V**, es gibt sie auch mit 3,3V, 9V und 12V. Platine 30mm x 18mm, mit einem Anschluss EN. | [Amazon.de (Anzeige)](https://www.amazon.de/dp/B0HQ5S4YC2?tag=rcbench-21) |
| **1 × Steckernetzteil, 65W** | Versorgt die ganze RCbench. | Anker, mit USB-C. Im Aufdruck müssen 15V und 3A stehen. Hat es mehrere Anschlüsse, steckt nur die RCbench daran. Dazu brauchst du ein Kabel mit USB-C an beiden Enden. | [Amazon.de (Anzeige)](https://www.amazon.de/dp/B094QKV6S8?tag=rcbench-21) |
| **1 × USB-C-Verlängerung** | Die USB-C-Buchse in der Wand des Gehäuses. Hier steckst du das Steckernetzteil an. | HuaLiSiJi, zum Einbau, mit Winkelstecker. USB 3.1 oder 3.2: Mit einem einfacheren Kabel liefern manche Steckernetzteile keine 15V. | [Amazon.de (Anzeige)](https://www.amazon.de/dp/B0FSQ8WNML?tag=rcbench-21) |
| <img src="https://raw.githubusercontent.com/subtilitas/rcbench/main/hardware/mechanical/renders/pcb/usbc_plug_breakout.png" alt="Computerbild: 1 × USB-C-Stecker mit Lötpunkten" width="160"><br>**1 × USB-C-Stecker mit Lötpunkten** | Verbindet das einstellbare Netzteil (PD mini) mit dem Carrier. | Ein Stecker, keine Buchse, mit den Lötpunkten V, G, D+ und D-. Prüfe vor dem Anstecken mit dem Multimeter, welcher Punkt V ist und dass V und G nicht verbunden sind. | [Amazon.de (Anzeige)](https://www.amazon.de/dp/B0GRGNBBYY?tag=rcbench-21) |
| **1 × STOP-Taster** | Der Not-Aus: Gedrückt schaltet er alle Ausgänge ab. | Leloco, für ein Loch von 16mm, rastend. Er muss ein **Öffner (NC)** sein. Ein Taster nur mit Schließer (NO) wirkt nicht als Not-Aus. | [Amazon.de (Anzeige)](https://www.amazon.de/dp/B0F4CTNY2Q?tag=rcbench-21) |
| **1 × XT60-Buchse** | Der Ausgang des einstellbaren Netzteils. Stecke hier keinen Akku an. | RUNCCI-YUN XT60E-F, zum Einbau, mit Gummikappe und 2 Löchern für M3-Schrauben. | [Amazon.de (Anzeige)](https://www.amazon.de/dp/B0D46GSRCM?tag=rcbench-21) |
| **1 × Steckersatz JST-PH** | Die kleinen Buchsen auf dem Carrier und die Stecker dazu. | QWORK. Abstand der Kontakte 2,0mm (PH), nicht 2,5mm (XH). Du brauchst 2 Buchsen mit 2 Kontakten und 3 mit 4 Kontakten, stehend. Für die Stecker brauchst du eine Crimpzange. | [Amazon.de (Anzeige)](https://www.amazon.de/dp/B0DRYBHTQ8?tag=rcbench-21) |
| **Litze in 2 Stärken** | Die Kabel im Gehäuse. | QWORK, mit Silikon isoliert. **1 bis 1,5mm²** für das einstellbare Netzteil und die XT60-Buchse, **0,3 bis 0,4mm²** für die kleinen Stecker. | [Amazon.de (Anzeige)](https://www.amazon.de/dp/B0BTBBV5FK?tag=rcbench-21) |
| **1 × microSD-Karte (nach Wunsch)** | Speichert Messungen, Einstellungen der Servos und Bildschirmfotos. Die RCbench läuft auch ohne sie. | Intenso, Class 10. Eine neue Karte passt so, wie sie aus der Packung kommt. | [Amazon.de (Anzeige)](https://www.amazon.de/dp/B007UK0E2W?tag=rcbench-21) |

**Diese Teile gibt es nicht bei Amazon.de:**

- **Der Carrier**, die Grundplatine: [So bestellst du ihn](../hardware/carrier/README.md#order-the-board).
- **Das einstellbare Netzteil (PD mini)**: WeAct Studio PD Power Mini V1 Buck, bei
  AliExpress. Seine 4 Schrauben sind dabei.
- **Das Gehäuse** kommt aus dem 3D-Drucker: [Die Druckdateien](../hardware/mechanical/README.md).

Ohne Carrier, mit eigener Verdrahtung, brauchst du aus der Tabelle nur das Panel und
die RP2350-CAN ([Erster Lauf auf der Hardware](FirstRun-de.md)). Für jeden anderen
Aufbau stellt der [Konfigurator](https://subtilitas.github.io/rcbench/) die Teile
zusammen.

## Schrauben: der Einkaufszettel

Für den Baumarkt, zum Beispiel Hornbach oder Bauhaus. Bei jeder Zahl sind
mindestens 2 Stück Reserve dabei.

| Kaufen | Teil | So viele brauchst du |
| --- | --- | --- |
| **12** | Senkkopfschraube M3 × 6mm (DIN 965 oder DIN 7991) | 10: Carrier 6, XT60-Buchse 2, USB-C-Buchse 2 |
| **6** | Senkkopfschraube M2,5 × 16mm (DIN 965 oder DIN 7991) | 4: Panel |
| **8** | Kunststoffscheibe M3, außen 7mm, 0,5mm dick | 6: unter dem Carrier |
| **10** | Gewindeeinsatz M3 zum Einschmelzen, 4mm lang | 8: Carrier 6, XT60-Buchse 2 |

Nimm die Schrauben genau in diesen Längen. Eine längere kann an das Panel oder auf
den Gehäuseboden stoßen. Das von dschmibee angepasste Gehäuse braucht keine Einsätze
und keine Scheiben ([Schrauben für das Gehäuse](BuildCarrier-de.md#schrauben-für-das-gehäuse)).

**Was der Baumarkt nicht hat:**

| Teil | Was macht es? | Darauf achten | Bestellen |
| --- | --- | --- | --- |
| **Senkkopfschrauben M2, M2,5 und M3** | 900 Teile von FandWay. Daraus passen die 4 Schrauben M2,5 × 16mm für das Panel. | Die M3-Schrauben beginnen bei 8mm, das Gehäuse ist für 6mm gemacht. An der XT60-Buchse passen 8mm. An der USB-C-Buchse steht die Schraube innen 1mm vor. Am Carrier passen sie nur mit Kunststoffscheibe, von Hand eingedreht. | [Amazon.de (Anzeige)](https://www.amazon.de/dp/B08CXDXYJY?tag=rcbench-21) |
| **Kunststoffscheiben M3** | Liegen unter dem Carrier und halten Metall von einer 5V-Leiterbahn fern. | Jeboler, 7,0mm × 0,5mm. Kunststoff, kein Metall, und nicht dicker. | [Amazon.de (Anzeige)](https://www.amazon.de/dp/B0D4952M2T?tag=rcbench-21) |
| **Gewindeeinsätze M3** | Gewinde aus Messing. Du schmilzt sie mit dem Lötkolben in das Gehäuse ein. | ruthex, die kurze Ausführung RX-M3Sx4.0 mit 4,0mm Länge. Die übliche RX-M3x5.7 ist zu lang. | [Amazon.de (Anzeige)](https://www.amazon.de/dp/B09ZHSGHXD?tag=rcbench-21) |

## Extras, nur wenn du magst

Die RCbench läuft ohne diese Teile. Die Module und der Drehknopf verbinden sich per
Bluetooth mit dem Panel.

### Drehknopf

| Teil | Was macht es? | Darauf achten | Bestellen |
| --- | --- | --- | --- |
| <img src="https://raw.githubusercontent.com/subtilitas/rcbench/main/hardware/mechanical/renders/parts/m5dial.png" alt="Computerbild: Drehknopf" width="160"><br>**Drehknopf** | Ein Drehknopf ohne Kabel für das Panel. Sein rundes Display zeigt, was du gerade verstellst ([Das M5Stack Dial](Dial-de.md)). | M5Stack Dial, Version 1.1 | [Amazon.de (Anzeige)](https://www.amazon.de/dp/B0FDK21R1P?tag=rcbench-21) |

### Winkel messen: das Winkelmodul

Es zeigt, wie weit ein Ruder ausschlägt. Du brauchst **eines** der beiden Module und
den Akku dazu, oder für Messungen am Kabel den Winkelsensor AS5600.

| Teil | Was macht es? | Darauf achten | Bestellen |
| --- | --- | --- | --- |
| <img src="https://raw.githubusercontent.com/subtilitas/rcbench/main/hardware/mechanical/renders/pcb/esp32_s3_lcd_185.png" alt="Computerbild: Rundes Modul 1.85" width="160"><br>**Rundes Modul 1.85** | Misst den Ausschlag eines Ruders. Mit einer INA228-Platine misst es stattdessen Spannung und Strom eines Motors ([Das runde Modul](Nodes-round-de.md)). | Waveshare ESP32-S3-**Touch**-LCD-1.85 | [Amazon.de (Anzeige)](https://www.amazon.de/dp/B0DK9FZ72X?tag=rcbench-21) |
| **Akku für das runde Modul** | Sitzt im gedruckten Gehäuse des Moduls. | RmtcBal, Typ 102540, 3,7V, 1100mAh, mit 1,25mm-Stecker. [Polung prüfen](#polung-des-akkus-prüfen), bevor du ihn ansteckst. | [Amazon.de (Anzeige)](https://www.amazon.de/dp/B0G48HHJ5K?tag=rcbench-21) |
| <img src="https://raw.githubusercontent.com/subtilitas/rcbench/main/hardware/mechanical/renders/pcb/esp32_s3_lcd_169.png" alt="Computerbild: Modul 1.69" width="160"><br>**Modul 1.69** | Kann dasselbe wie das runde Modul, mit eckigem Bildschirm ([Das 1.69-Modul](Nodes-ws169-de.md)). | Waveshare ESP32-S3-**Touch**-LCD-1.69 | [Amazon.de (Anzeige)](https://www.amazon.de/dp/B0D3GDH7VD?tag=rcbench-21) |
| **Akku für das Modul 1.69** | Sitzt im gedruckten Gehäuse des Moduls. | Sunkoo, Typ 702030, 3,7V, 380mAh, mit 1,25mm-Stecker. **Das Modul hat keinen Schutz gegen falsche Polung.** [Polung prüfen](#polung-des-akkus-prüfen), bevor du ihn ansteckst. | [Amazon.de (Anzeige)](https://www.amazon.de/dp/B0GJSCC92V?tag=rcbench-21) |
| **Winkelsensor AS5600** | Misst den Winkel eines Servohorns oder Ruders direkt an der RCbench, über Kabel. | AYWHP. Dazu gehört ein kleiner runder Magnet. Er muss diametral magnetisiert sein: Nord und Süd liegen nebeneinander, nicht übereinander. | [Amazon.de (Anzeige)](https://www.amazon.de/dp/B0FH1Y3GLG?tag=rcbench-21) |

### Strom und Vibration messen: Leistungsmodul und Auswuchtmodul

- **Leistungsmodul:** sitzt zwischen Akku und Motorregler. Du brauchst die
  INA228-Platine und dazu das runde Modul, das Modul 1.69 oder die ESP32-C6-Zero.
- **Auswuchtmodul:** misst, wie stark ein Motor vibriert. Du brauchst die GY-291 und
  die ESP32-C6-Zero.

| Teil | Was macht es? | Darauf achten | Bestellen |
| --- | --- | --- | --- |
| <img src="https://raw.githubusercontent.com/subtilitas/rcbench/main/hardware/mechanical/renders/pcb/ina228_xt90.png" alt="Computerbild: INA228-Platine mit XT90" width="160"><br>**INA228-Platine mit XT90** | Misst Spannung und Strom zwischen Akku und Motorregler ([Die Sensormodule](Nodes-de.md)). | Verkauft von Momfin, Aufdruck BIFRC V1.1. Auf dem Messwiderstand steht 0m50: Stelle MODUL-SHUNT auf 500µΩ, sonst zeigt der Strom das 2,5-Fache. **Die Spannung zeigt die RCbench mit dieser Platine zu niedrig an, etwa ein Drittel der echten.** Leistung und Energie sind um denselben Faktor zu klein, der Strom stimmt. Miss die Spannung mit dem Multimeter und verlass dich nicht auf die Anzeige, um einen leeren Akku zu erkennen. Die Platine bekommt 3,3V, nicht 5V. | [Amazon.de (Anzeige)](https://www.amazon.de/dp/B0GXKDHCHP?tag=rcbench-21) |
| <img src="https://raw.githubusercontent.com/subtilitas/rcbench/main/hardware/mechanical/renders/pcb/esp32_c6_zero.png" alt="Computerbild: ESP32-C6-Zero" width="160"><br>**ESP32-C6-Zero** | Die Funkplatine für ein selbst gebautes Leistungsmodul oder Auswuchtmodul ohne Bildschirm. | Waveshare, 2 Stück in der Packung, mit mindestens 4MB Speicher (Flash). | [Amazon.de (Anzeige)](https://www.amazon.de/dp/B0F12PRH9G?tag=rcbench-21) |
| **XT60-Stecker zum Einbau** | Der Akku-Eingang eines selbst gebauten Leistungsmoduls. | RUNCCI-YUN XT60E-M. Für den Ausgang zum Motorregler nimmst du die XT60-Buchse XT60E-F von oben. | [Amazon.de (Anzeige)](https://www.amazon.de/dp/B0D46DTBJG?tag=rcbench-21) |
| <img src="https://raw.githubusercontent.com/subtilitas/rcbench/main/hardware/mechanical/renders/pcb/gy291_adxl345.png" alt="Computerbild: GY-291 mit ADXL345" width="160"><br>**GY-291 mit ADXL345** | Der Vibrationssensor des Auswuchtmoduls ([Das Auswuchtmodul](Nodes-adxl345-de.md)). | 2 Stück in der Packung. An der Stiftleiste müssen die Anschlüsse CS und SDO sein. | [Amazon.de (Anzeige)](https://www.amazon.de/dp/B07XL8JS9V?tag=rcbench-21) |

Statt der INA228-Platine mit XT90 passt auch die MATEK I2C-INA-BM. Bei Amazon.de
wurde dafür kein Angebot gefunden.

### Viele Servos auf einmal: das Servo Modul

| Teil | Was macht es? | Darauf achten | Bestellen |
| --- | --- | --- | --- |
| <img src="https://raw.githubusercontent.com/subtilitas/rcbench/main/hardware/mechanical/renders/pcb/core2350b.png" alt="Computerbild: Core2350B" width="160"><br>**Core2350B** | Die Steuerplatine des Servo Moduls. Es hat 9 Anschlüsse für Servos ([Das Servo Modul](RemoteServo-de.md)). | Waveshare. Du brauchst dazu die Bildschirmplatine aus der nächsten Zeile. | [Amazon.de (Anzeige)](https://www.amazon.de/dp/B0FHHD3VRX?tag=rcbench-21) |
| <img src="https://raw.githubusercontent.com/subtilitas/rcbench/main/hardware/mechanical/renders/pcb/es3c28p.png" alt="Computerbild: ES3C28P" width="160"><br>**ES3C28P** | Der Bildschirm des Servo Moduls. Allein ist die Platine das Anzeigemodul ([Die Sensormodule](Nodes-de.md)). | 2,8 Zoll, mit ESP32-S3, 16MB Speicher (Flash) und **kapazitivem** Touch. Mit ESP32-WROOM-32 oder resistivem Touch läuft die Software nicht. | [Hosyond bei Amazon.de (Anzeige)](https://www.amazon.de/dp/B0GL1HHQF4?tag=rcbench-21), [Ulegqin bei Amazon.de (Anzeige)](https://www.amazon.de/dp/B0HJZ3S26Q?tag=rcbench-21) |
| <img src="https://raw.githubusercontent.com/subtilitas/rcbench/main/hardware/mechanical/renders/pcb/matek_mbec12s.png" alt="Computerbild: Matek mBEC12S" width="160"><br>**Matek mBEC12S** | Macht aus der Akkuspannung 5V für das Anzeigemodul. | Eingang 6V bis 60V, ohne Schutz gegen falsche Polung. Matek warnt vor Fälschungen: Miss die 5V, bevor du eine Platine anschließt. | [Amazon.de (Anzeige)](https://www.amazon.de/dp/B0D459FGTY?tag=rcbench-21) |

## Polung des Akkus prüfen

Plus und Minus liegen nicht bei jedem Verkäufer gleich. Prüfe jeden Akku, bevor du
ihn zum ersten Mal ansteckst:

1. Halte den Stecker vor die Buchse BAT des Moduls. Die Nase am Stecker zeigt nach
   oben, zum Schlitz der Buchse.
2. Das rote Kabel muss auf der Seite liegen, an der auf der Platine ein **+** steht.
3. Liegt es auf der anderen Seite, stecke den Akku nicht an. Tausche zuerst die
   zwei Kabel.

Beim Akku von Sunkoo zeigt das Bild des Verkäufers die Kabel andersherum. Die
benutzten Akkus waren trotzdem richtig gepolt. Das runde Modul hat erst ab dem
Aufdruck 2.0 auf der Rückseite einen Schutz gegen falsche Polung.

### Die Kabel eines Akkus tauschen

Die Kontakte im 1,25mm-Stecker lassen sich herausziehen und am anderen Platz
wieder einstecken. Der Akku steht immer unter Spannung: Seine zwei Kontakte dürfen
sich nie berühren, auch nicht über ein gemeinsames Stück Metall.

1. Hebe die kleine Plastikzunge über dem ersten Kontakt mit einer Nadel an und
   ziehe das Kabel nach hinten heraus.
2. Umwickle diesen Kontakt sofort mit Isolierband.
3. Ziehe den zweiten Kontakt genauso heraus und stecke ihn auf den leeren Platz
   des ersten, bis er einrastet.
4. Entferne das Isolierband und stecke den ersten Kontakt auf den anderen Platz.
5. Halte den Stecker wieder vor die Buchse: Rot liegt auf der Seite mit dem +.
   Prüfe mit dem Multimeter: etwa 3,7V zwischen den Kontakten, Plus an Rot.

Waveshare, M5Stack, WeAct Studio, DAOKAI, LCDWIKI, Hosyond, MATEK, ARCELI,
AYWHP, Momfin, Yneagin, Anker, HuaLiSiJi, QWORK, RUNCCI-YUN, RmtcBal, Sunkoo, ruthex, FandWay, Leloco, Jeboler, Intenso, AliExpress und Amazon sind Namen ihrer Inhaber. rcbench ist unabhängig: nicht von ihnen unterstützt oder
gesponsert. Die oben genannte Provision ist die einzige Verbindung zu Amazon.
