# Teile bei Amazon.de

<sub>[English](AmazonParts.md) · **Deutsch**</sub>

> **Werbung.** Die Links zu Amazon.de auf dieser Seite sind Affiliate-Links
> und mit *Anzeige* gekennzeichnet. Als Amazon-Partner verdiene ich an
> qualifizierten Verkäufen: Der Autor des Projekts, Julian Wingert, erhält von
> Amazon eine Provision, wenn du über einen dieser Links kaufst. Der Preis
> bleibt für dich gleich.

Diese Seite nennt die Platinen von rcbench, die es bei Amazon.de gibt, ihre
Aufgabe und was du vor der Bestellung prüfen musst. Sie ist nicht die
vollständige Teileliste: Der
[Bench configurator](https://subtilitas.github.io/rcbench/) nennt alle Teile
des gewählten Aufbaus mit Herstellerseiten. Kein Teil muss von Amazon kommen.

Die Angebote wurden am 26. Dezember 2026 gefunden. Ein Verkäufer kann sein
Angebot ändern. Vergleiche vor der Bestellung die Modellbezeichnung im Angebot
mit dem Namen in der Tabelle. Preise und Verfügbarkeit stehen bei Amazon.de.

## Der Prüfstand

Jeder Prüfstand braucht diese beiden Platinen.

| Platine | Aufgabe | Vor der Bestellung prüfen | Link |
| --- | --- | --- | --- |
| Waveshare ESP32-P4-WIFI6-Touch-LCD-7B | Das Panel: 7-Zoll-Touch-Display mit 1024 × 600 Pixeln, Bedienoberfläche, Einstellungen, SD-Karte und WLAN | Die Platine braucht einen ESP32-P4 mit Chip-Revision 3.2. Frage den Verkäufer nach der Revision: Ältere Ware kann eine frühere haben. Die Kamera wird nicht gebraucht. | [Amazon.de (Anzeige)](https://www.amazon.de/dp/B0FSXGK4TG?tag=rcbench-21) |
| Waveshare RP2350-CAN | Der IOmcu (Input/Output-Mikrocontroller): Ausgänge für Servo und ESC (Electronic Speed Controller, Motorregler), Messungen, Protokolle und die CAN-Verbindung (Controller Area Network) zum Panel | Die Platine hat den CAN-Controller XL2515 und eine 3-polige Schraubklemme. Ein Pico mit CAN-Zusatzplatine ersetzt sie nicht. | [Amazon.de (Anzeige)](https://www.amazon.de/dp/B0F4JH65HY?tag=rcbench-21) |

Verdrahtung und erster Start: [Erster Lauf auf der Hardware](FirstRun-de.md).
Trägerplatine für die RP2350-CAN: [Den Carrier aufbauen](BuildCarrier-de.md).

## Drehknopf und Funkmodule

Diese Platinen sind optional. Jede verbindet sich über Bluetooth LE (Low
Energy) mit dem Panel. Ausnahmen sind die Core2350B und der ADXL345: Sie
werden an ein Modul verdrahtet.

| Platine | Aufgabe | Vor der Bestellung prüfen | Link |
| --- | --- | --- | --- |
| M5Stack Dial v1.1 | Ein Funk-Drehknopf für das Panel; sein rundes Display zeigt, worauf der Knopf wirkt ([Das M5Stack Dial](Dial-de.md)) | Version 1.1 | [Amazon.de (Anzeige)](https://www.amazon.de/dp/B0FDK21R1P?tag=rcbench-21) |
| Waveshare ESP32-S3-Touch-LCD-1.85 | Das runde Modul: misst die Leistung oder den Winkel eines Ruders ([Die Bildschirme des runden Moduls](Nodes-round-de.md)) | Die Version mit Touch. Für die Leistungsmessung kommt eine INA228-Platine dazu. | [Amazon.de (Anzeige)](https://www.amazon.de/dp/B0DK9FZ72X?tag=rcbench-21) |
| Waveshare ESP32-C6-Zero, 2 Stück | Der Controller des Leistungsmoduls und des Auswuchtmoduls ([Die Sensormodule](Nodes-de.md)) | Das Angebot nennt den ESP32-C6FH8. Dokumentiert ist das Modul mit dem ESP32-C6FH4 (4MB Flash); auf dem FH8 ist das Image nicht getestet. | [Amazon.de (Anzeige)](https://www.amazon.de/dp/B0F12PRH9G?tag=rcbench-21) |
| GY-291-Breakout mit ADXL345, 2 Stück | Der Vibrationssensor des ADXL345-Auswuchtmoduls ([Das ADXL345-Auswuchtmodul](Nodes-adxl345-de.md)) | CS und SDO müssen auf der Stiftleiste liegen: Das Modul liest den Sensor über SPI (Serial Peripheral Interface). | [Amazon.de (Anzeige)](https://www.amazon.de/dp/B07XL8JS9V?tag=rcbench-21) |
| Waveshare Core2350B | Der IOmcu des Servo Moduls mit 9 Servoports ([Das Servo Modul in den Bildschirmen des Prüfstands](RemoteServo-de.md)) | Das Servo Modul braucht zusätzlich die Display-Platine LCDWIKI ES3C28P. | [Amazon.de (Anzeige)](https://www.amazon.de/dp/B0FHHD3VRX?tag=rcbench-21) |

## Teile ohne Link

Für diese Teile wurde bei Amazon.de kein Angebot gefunden. Der
[Bench configurator](https://subtilitas.github.io/rcbench/) hat dafür
Herstellerseiten oder Links zur Websuche.

- WeAct Studio PD Power Mini V1 Buck, die programmierbare Versorgung
- DAOKAI-INA3221-Platine mit 3 Kanälen
- Waveshare ESP32-S3-Touch-LCD-1.69
- LCDWIKI ES3C28P
- MATEK I2C-INA-BM

Waveshare, M5Stack, WeAct Studio, DAOKAI, LCDWIKI, MATEK und Amazon sind Namen
ihrer Inhaber. rcbench ist unabhängig: nicht von ihnen unterstützt oder
gesponsert. Die oben genannte Provision ist die einzige Verbindung zu Amazon.
