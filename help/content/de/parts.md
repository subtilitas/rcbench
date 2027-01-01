---
screen: none
title: Was zum Prüfstand gehört
order: 1
---

# Was zum Prüfstand gehört

rcbench ist ein Prüfstand für Motoren, ESCs (electronic speed controller, Motorregler) und Servos. Er braucht zwei Platinen; jedes weitere Teil bringt eine Funktion dazu. Der [Konfigurator](https://subtilitas.github.io/rcbench/) macht aus den Funktionen, die du wählst, eine Teileliste und eine Verdrahtungszeichnung.

## Was jeder Prüfstand hat

| Teil | Was es tut |
|---|---|
| Panel | das 7-Zoll-Touchdisplay Waveshare ESP32-P4-WIFI6-Touch-LCD-7B: die Bildschirme, die Einstellungen, die SD-Karte (Secure Digital) und WLAN |
| IOmcu (Input/Output Microcontroller) | das Waveshare RP2350-CAN: steuert Servos und ESCs, misst und schaltet die Ausgänge aus, wenn der Heartbeat des Panels ausbleibt |
| Vier Leitungen dazwischen | CAN H, CAN L und GND des CAN-Busses (Controller Area Network) und die Heartbeat-Leitung |

## Was du ergänzen kannst

| Teil | Was es dazubringt |
|---|---|
| STOP-Taster | ein Taster neben dem STOP des Panels, in der Heartbeat-Leitung: Ein Druck oder ein gebrochenes Kabel stoppt die Ausgänge ([Das Band](band.md)) |
| PD mini | die programmierbare Versorgung für Servos, ESCs und Empfänger ([Netzteil](supply.md)) |
| rbmod-Carrier | eine Platine für den IOmcu mit festen Steckern statt freier Verdrahtung ([Layout](layout.md)) |
| INA228, INA3221 | Spannung und Strom des ESC und der Servoversorgungen ([Sensoren](setup-sensors.md)) |
| Drehknopf | Gas und Servoposition von Hand |
| M5Stack Dial | dasselbe ohne Leitung ([Wireless](setup-wireless.md#das-dial)) |
| IMU (Inertial Measurement Unit, Lagesensor) | den Winkel eines Ruders ([Wireless](setup-wireless.md)) |
| Etikettendrucker | Servo-Etiketten ([Servo-Optionen](servo-settings.md)) |

## Die Funkmodule

Ein Modul ist eine eigene Platine mit eigener Versorgung. Es spricht über Bluetooth LE (Low Energy) mit dem Panel und wird auf [Wireless](setup-wireless.md) gebunden.

| Modul | Was es tut |
|---|---|
| Leistungsmodul | misst Spannung, Strom und Leistung in der Versorgungsleitung des ESC |
| Anzeigemodul | ein Leistungsmodul mit Touchscreen |
| Auswuchtmodul | misst die Vibration eines Rotors ([Wuchten](balance.md)) |
| Winkelmodul | misst den Winkel eines Ruders; das runde Modul und das 1.69-Modul übernehmen diese Rolle oder die des Leistungsmoduls |
| Servo Modul | bringt 9 Servoports mit eigener Schiene dazu ([Servo Modul](servo_node.md)) |

## Die Webseiten

Sie laufen im Browser. Dateien, die du im Log-Viewer öffnest, bleiben auf deinem Computer.

| Seite | Was du dort tust |
|---|---|
| [Konfigurator](https://subtilitas.github.io/rcbench/) | Funktionen wählen; du bekommst Teileliste, Verdrahtungszeichnung und Pin-Tabelle |
| [RCbench im Browser ausprobieren](https://subtilitas.github.io/rcbench/panel-sim/) | das Panel ohne Hardware bedienen, an einer Beispiel-RCbench |
| [Web-Flasher](https://subtilitas.github.io/rcbench/flash/) | die Firmware auf das Panel, den IOmcu, das Dial und die Module schreiben; braucht Chrome oder Edge auf einem Desktop-Computer |
| [Log-Viewer](https://subtilitas.github.io/rcbench/logs/) | die Dateien des Prüfstands zeichnen, ausmessen und vergleichen ([Logs](logs.md)) |
| [Inlay-Creator](https://subtilitas.github.io/rcbench/inlay/) | die Einlage einer Transportbox entwerfen |
| [Modelle von Nutzern](https://subtilitas.github.io/rcbench/contributions/de/) | Gehäuse und Teile zum Drucken herunterladen |

## Wo du anfängst

- Einen Prüfstand bauen: Schreibe die Firmware mit dem [Web-Flasher](https://subtilitas.github.io/rcbench/flash/). Der [Schnellstart](https://github.com/subtilitas/rcbench/wiki/FirstRun-de#schnellstart) führt ohne Messgerät von den Teilen bis zum Menü, auch mit Release-Dateien und `sha256sum` statt des Browsers.
- Einen Prüfstand benutzen: Das [Menü](overview.md) führt zu jedem Bildschirm, und [das Band](band.md) erklärt SICHER, SERVO EIN, MOTOR EIN und STOP.
- Platinen bestellen: Der [Konfigurator](https://subtilitas.github.io/rcbench/) nennt zu jedem Teil deines Aufbaus eine Herstellerseite oder eine Websuche.
