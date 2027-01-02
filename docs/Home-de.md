# RCbench

<sub>[English](Home.md) · **Deutsch**</sub>

![Die RCbench von vorn: XT60-Buchse, USB-C-Buchse für das Steckernetzteil, Servo-Port (J2) mit einem angesteckten Servo, Programmierport (J1) und oben das Panel, auf dem du tippst](img/de/start-bench.png)

Die RCbench ist ein Prüfstand für die Elektronik in deinem RC-Modell. Du bewegst
und prüfst damit Servos, änderst ihre Einstellungen, lässt Motoren laufen und
siehst auf dem Panel, wie viel Spannung und Strom sie bekommen.

**Ohne Teile ausprobieren:**
[das Panel in deinem Browser](https://subtilitas.github.io/rcbench/panel-sim/?lang=de).
Dort kann nichts kaputtgehen.

## Schritt für Schritt

Fang oben an. Jede Seite beginnt mit einem Bild.

1. [Die RCbench aufbauen](BuildBench-de.md): in 8 Schritten vom Paket mit den
   Teilen zum fertigen Gerät.
2. [Der erste Start](FirstRun-de.md): einschalten und das Panel auf Deutsch
   stellen.
3. [Servo anschließen und testen](FirstServo-de.md): anstecken, bewegen, auf den Strom schauen.
4. [Servo von allein laufen lassen](FirstSweep-de.md): Ist es in Ordnung? So siehst du
   einen defekten Zahn und ein verschlissenes Poti.
5. [Servo automatisch prüfen](FirstServoTest-de.md): Die RCbench misst das Servo durch
   und sagt, ob es bestanden hat.
6. [Finden, wo das Servo anstößt](FirstLimitRun-de.md): wie weit ein eingebautes Servo
   fahren darf.
7. [Messen, wie weit ein Ruder ausschlägt](FirstRudder-de.md): nur mit dem
   Winkelmodul, einem Zusatzgerät.
8. [Passt mein Gestänge?](FirstLinkage-de.md) Nur mit dem Winkelmodul, einem
   Zusatzgerät.
9. [Spannung einstellen und ein Gerät versorgen](FirstSupply-de.md): das eingebaute
   Netzteil benutzen.
10. [Gespeicherte Messungen ansehen](FirstLogs-de.md): eine Kurve lesen und auf den
    Computer holen.
11. [Empfänger anschließen und prüfen](FirstReceiver-de.md): einen Knüppel bewegen und
    seinen Kanal sehen.
12. [Die RCbench einstellen](FirstSetup-de.md): Sprache, Helligkeit und was wo steht.
13. [Motor anschließen und testen](FirstMotor-de.md): einen Motor mit seinem
    Motorregler laufen lassen.
14. [Propeller auswuchten](FirstBalance-de.md): nur mit dem Auswuchtmodul, einem
    Zusatzgerät.
15. [Mit einem Sensor aus dem Modell messen](FirstBusSensor-de.md): nur mit einem
    Telemetriesensor.

- **Etwas klappt nicht?** [Probleme und Lösungen](Problems-de.md) beginnt mit den
  fünf Problemen vom Anfang.
- **Ein Wort ist neu?** [Die Begriffe der RCbench](Glossary-de.md) erklärt jedes
  in einem Satz.
- **Sofort alles aus?** Drücke [STOP](Stop-de.md).

**Was ist wo auf dem Panel?** Der Plan der Startseite:

![Der Plan der Startseite mit den 7 Kacheln MOTOR & ESC, SERVO, SUPPLY, LOGS, RECEIVER, BALANCE und SETUP. Neben jeder steht, wofür sie ist und welche Seiten darin sind. Vorher einmal: SETUP, OUTPUTS, dort steht für MOTOR & ESC und SERVO, was an J2 steckt](img/de/menu-plan-start.png)

## Extras

Zusatzgeräte. Am Anfang brauchst du keins davon.

| Du willst | Seite |
| --- | --- |
| wissen, welche Module es gibt, sie bauen und verbinden | [Die Sensormodule](Nodes-de.md) |
| messen, wie weit ein Ruder ausschlägt | [Das Winkelmodul am Panel](Nodes-angle-de.md) |
| einen Propeller oder Impeller auswuchten | [Auswuchten](Balance-de.md) |
| ein Auswuchtmodul bauen, das ohne Indexsensor auskommt | [Das ADXL345-Auswuchtmodul](Nodes-adxl345-de.md) |
| 9 weitere Servos anschließen, ohne Kabel zur RCbench | [Das Servo Modul in den Bildschirmen des Prüfstands](RemoteServo-de.md), [Der Bildschirm des Servo Moduls](Nodes-servo-de.md) |
| Werte mit einem kabellosen Drehknopf verstellen | [Das M5Stack Dial](Dial-de.md) |
| einen Winkel mit einem fertigen Bluetooth-Sensor messen, einer IMU (Inertial Measurement Unit) | [Die Bluetooth-IMU](IMU-de.md) |
| Etiketten für deine Servos drucken | [Druckerdateien für Etikettendrucker](Printers-de.md) |
| das runde Modul bedienen | [Die Bildschirme des runden Moduls](Nodes-round-de.md) |
| das 1.69-Modul bauen und bedienen | [Das 1.69-Modul](Nodes-ws169-de.md) |
| ein Modul an seinem eigenen Bildschirm einstellen | [Die eigenen Einstellungen der Module](Nodes-setup-de.md) |
| wissen, was die Leuchte an einem Modul mit dem ESP32-C6-Zero bedeutet | [Die Status-LED des C6-Zero-Moduls](Nodes-led-de.md) |

## Zum Nachschlagen

Ab hier stehen alle Seiten mit den technischen Einzelheiten.

rcbench ist ein Prüfstand für Motoren, ESCs (Electronic Speed Controller,
Motorregler) und Servos mit zwei Prozessoren. Das Panel, ein Waveshare
ESP32-P4 7B, übernimmt die Bedienoberfläche auf einem 1024x600-Display an
MIPI DSI (Mobile Industry Processor Interface, Display Serial Interface),
die Einstellungen, die SD-Karte (Secure Digital) und WLAN über seinen
ESP32-C6. Der RP2350-IOmcu (Input/Output-Mikrocontroller) übernimmt Messungen,
Ausgänge und alle Protokolle mit Zeitanforderungen. CAN (Controller Area
Network) mit 1Mbit/s verbindet die beiden.

### Aufbauen

Es gibt zwei Wege zum Prüfstand. Empfohlen ist der rbmod-Carrier, eine
Trägerplatine, auf die du die Module lötest: Er hat weniger Drähte und damit
weniger Fehlerquellen ([Den Carrier aufbauen](BuildCarrier-de.md)). Die
Platinen von Hand zu verdrahten ist der Weg für Bastler; ihn zeichnet der
Konfigurator.

| Aufgabe | Seite |
| --- | --- |
| Teile, Module und Webseiten auf einen Blick sehen | [Was zum Prüfstand gehört](https://subtilitas.github.io/rcbench/help/de/parts.html) (Webseite) |
| Das Panel ohne Hardware ausprobieren | [RCbench im Browser ausprobieren](https://subtilitas.github.io/rcbench/panel-sim/) (Webseite: die Bildschirme des Panels an einer Beispiel-RCbench) |
| Die Funktionen auswählen und die Platinen von Hand verdrahten | [Bench configurator](https://subtilitas.github.io/rcbench/) (Webseite: Teileliste, Einkaufsliste mit Herstellerseiten und Links zur Websuche, Verdrahtungszeichnung und Pin-zu-Pin-Tabelle für den gewählten Aufbau) |
| Platinen bestellen, die es bei Amazon.de gibt | [Teile bei Amazon.de](AmazonParts-de.md) (Affiliate-Links, Werbung) |
| Die Firmware eines Release im Browser auf die Platinen schreiben | [Web-Flasher](https://subtilitas.github.io/rcbench/flash/) (Webseite, Chrome oder Edge auf einem Desktop-Computer) |
| Ohne Messgerät von den Teilen bis zum Menü | [Schnellstart](FirstRun-de.md#schnellstart) |
| Beide Platinen flashen und den Prüfstand beim ersten Einschalten nachmessen | [Das Inbetriebnahmeprotokoll](FirstRun-de.md#das-inbetriebnahmeprotokoll) |
| Den Prüfstand zum ersten Mal aufbauen, in 8 Schritten mit Bildern | [Die RCbench aufbauen](BuildBench-de.md) |
| Den rbmod-Carrier löten, durchmessen und zum ersten Mal einschalten | [Den Carrier aufbauen](BuildCarrier-de.md) |
| Pins, Stecker, Versorgung und Nacharbeit an Rev 1 der Trägerplatine nachschlagen | [Der rbmod-Carrier](Carrier-de.md) |
| Die beiden Platinen verkabeln und den Bus prüfen | [Den Link in Betrieb nehmen](Bringup-de.md) |
| Ein Gehäuse oder Teil drucken, das ein Nutzer konstruiert hat | [Modelle von Nutzern](https://subtilitas.github.io/rcbench/contributions/de/) (Webseite: Bilder, Änderungen, STEP- und STL-Dateien) |
| Die Einlage einer Transportbox entwerfen | [Der Inlay-Creator](Inlay-de.md) |
| Die Ursache dessen finden, was das Panel zeigt oder was du am Prüfstand siehst | [Probleme und Lösungen](Problems-de.md) |

### Benutzen

| Aufgabe | Seite |
| --- | --- |
| Das erste Servo anstecken und bewegen, Schritt für Schritt mit Bildern | [Servo anschließen und testen](FirstServo-de.md) |
| Ein Servo auf einen defekten Zahn und ein verschlissenes Poti prüfen, Schritt für Schritt mit Bildern | [Servo von allein laufen lassen](FirstSweep-de.md) |
| Ein gebrauchtes Servo durchmessen lassen, Schritt für Schritt mit Bildern | [Servo automatisch prüfen](FirstServoTest-de.md) |
| Den Servoweg für den Sender finden, Schritt für Schritt mit Bildern | [Finden, wo das Servo anstößt](FirstLimitRun-de.md) |
| Den Ausschlag eines Ruders in Grad und Millimetern messen, Schritt für Schritt mit Bildern | [Messen, wie weit ein Ruder ausschlägt](FirstRudder-de.md) |
| Sehen, ob das Servo seinen Weg nutzt und welcher Hebel zu ändern ist, Schritt für Schritt mit Bildern | [Passt mein Gestänge?](FirstLinkage-de.md) |
| Ein Gerät aus dem eingebauten Netzteil versorgen und seinen Strom ablesen | [Spannung einstellen und ein Gerät versorgen](FirstSupply-de.md) |
| Sprache und Helligkeit ändern und die richtige Kachel von SETUP finden | [Die RCbench einstellen](FirstSetup-de.md) |
| Einen Motor laufen lassen, Schritt für Schritt mit Bildern | [Motor anschließen und testen](FirstMotor-de.md) |
| Einen Propeller auswuchten, Schritt für Schritt mit Bildern | [Propeller auswuchten](FirstBalance-de.md) |
| Den Stromsensor eines RC-Modells auslesen, Schritt für Schritt mit Bildern | [Mit einem Sensor aus dem Modell messen](FirstBusSensor-de.md) |
| Einen Empfänger anstecken und seine Kanäle sehen, Schritt für Schritt mit Bildern | [Empfänger anschließen und prüfen](FirstReceiver-de.md) |
| Eine gespeicherte Messung ansehen und auf den Computer holen, Schritt für Schritt mit Bildern | [Gespeicherte Messungen ansehen](FirstLogs-de.md) |
| Nachlesen, was eine Seite des Panels zeigt und tut | [Panel-Hilfe](https://subtilitas.github.io/rcbench/help/de/index.html) (Webseite: jede Seite des Panels mit Bildern) |
| Die Ursache dessen finden, was das Panel zeigt oder was du am Prüfstand siehst | [Probleme und Lösungen](Problems-de.md) |
| Die Stoppmechanismen und die nötige externe Schaltung kennen | [Sicherheit](Safety-de.md) |
| Mit STOP stoppen und STOP lösen | [STOP: anhalten und lösen](Stop-de.md) |
| Jede Einzelheit einer Seite nachschlagen | [Bildschirme](Screens-de.md) (was alle Bildschirme teilen, und wo jeder steht), [Bildschirme: Arbeiten am Prüfstand](Screens-bench-de.md), [Bildschirme: SETUP](Screens-setup-de.md) |
| Ein Servo testen, seine mechanische Endlage im eingebauten Zustand messen oder zwei Servos abgleichen | [Servoverfahren](Servo-de.md) |
| Alle Servos eines Modells nacheinander einstellen und die Seiten vergleichen | [Modelle](Planes-de.md) |
| Die Einstellungen eines KST- oder Chaservo-Servos auslesen, sichern und ändern | [Servoprogrammierung für KST- und Chaservo-Servos](ServoProgrammer-de.md) |
| Die Einstellungen eines Hitec-Servos auslesen, sichern und ändern | [Servoprogrammierung für Hitec-Servos](HitecProgrammer-de.md) |
| Ein Hitec-Servo bewegen, während seine Einstellungen offen sind | [SERVO BEWEGEN in der Hitec-Programmierung](HitecMove-de.md) |
| Einstellungen von AM32, Bluejay, BLHeli_S und ESCape32 auslesen und schreiben | [ESC-Signalleitung](EscWire-de.md) |
| Die Parametertabelle eines YGE-ESC über sein Telemetriekabel auslesen und schreiben | [YGE-ESC-Programmierung](YgeProgramming-de.md) |
| Einen ESC über sein Gasknüppel-Menü programmieren | [Stick-Programmierung](StickProgramming-de.md) |
| Sehen, was bei ESCs mit BLHeli_32-Firmware unterstützt wird und was nicht | [Parameter von ESCs mit BLHeli_32-Firmware](BLHeli32-de.md) |
| Einen Empfänger anschließen und seine Ausgabe prüfen | [Empfängerbusse](Receivers-de.md) |
| Den QR-Scanner (Quick Response) für Servoetiketten verdrahten und einrichten | [Verdrahtung des QR-Scanners](Building-de.md#verdrahtung-des-qr-scanners), [SENSORS: der QR-Scanner](Screens-setup-de.md#sensors-der-qr-scanner) |
| Ein Bild der Anzeige speichern oder die Einstellungen sichern | [Screenshot](Screens-de.md#screenshot), [Die Sicherung der Einstellungen](Screens-setup-de.md#sd-card-die-sicherung-der-einstellungen) |
| Eine Lauf-Datei im Browser ansehen | [Log-Viewer](https://subtilitas.github.io/rcbench/logs/) (Webseite; die Dateien bleiben im Browser) |

### Entwickeln

| Thema | Seite |
| --- | --- |
| Anforderungen und ihre Umsetzung | [Worum es geht](Manifest-de.md) |
| Regeln und Prüfungen für eine Änderung | [CONTRIBUTING.md](https://github.com/subtilitas/rcbench/blob/main/CONTRIBUTING.md) (englisch) |
| Toolchains, Befehle, Quellbaum, CI (Continuous Integration), Releases | [Bauen](Building-de.md) |
| Die Programmierschnittstelle des C-Codes | [C-API-Referenz](https://subtilitas.github.io/rcbench/api/) (Webseite, englisch) |
| Die Sprache der Oberfläche und ihre Texte | [Sprache der Oberfläche](Language-de.md) |
| Zeichenbudget in Cache-Line-Fills | [Performance](Performance-de.md) |
| WLAN und Bluetooth über den ESP32-C6, sein Image, Update und Wiederherstellung | [Der Funk über den ESP32-C6](C6-de.md) |
| Der gemeinsame Code der Module und des Dial, und wie ein Board dazukommt | [Der Node-Kern](Nodes-core-de.md) |
| DShot-Frames, Telemetrie und die Ausgangstreiber | [DShot und die Output-Treiber](DShot-de.md) |
| Die Profile für die ESC-Programmierung | [ESC-Programmierprofile](EscProfiles-de.md) |
| Spezifikation des ESC-Telemetrie- und Parameterprotokolls | [Das OpenYGE-Protokoll](OpenYGE-de.md) |
| CAN-Verkabelung, Verhalten bei Ausfall, das Page-Protokoll | [Der Link](Link-de.md) |
| Das Drahtprotokoll des Programmierports für Servos von KST und Chaservo | [Der Programmierport für Servos von KST und Chaservo](LinkKST-de.md) |
| Das Drahtprotokoll des Programmierports für Servos von Hitec | [Der Programmierport für Servos von Hitec](LinkHitec-de.md) |
| Pages zum Auslesen und Schreiben von ESC-Einstellungen über die Signalleitung | [Die Pages für ESC-Einstellungen](LinkEsc-de.md) |
| Pages zum Auslesen und Schreiben der Einstellungen eines YGE-ESC | [Programmierung für YGE-ESCs](LinkYge-de.md) |
| Pages, die den Bus eines Empfängers übertragen | [Empfängerbus an einem Programmierport](LinkRx-de.md) |
| Pages, die einen Telemetriesensor lesen | [Telemetriesensor an einem Programmierport](LinkTelemetry-de.md) |
| Die Map der INA3221-Strommonitore und ihre Abtastfenster | [Die INA3221-Map und ihre Fenster](LinkSensors-de.md) |
| Die Befehlskonsole des IOmcu an seinem seriellen USB-Anschluss (Universal Serial Bus), ein Werkzeug für den Prüfstand | [Die Prüfstandskonsole](BenchConsole-de.md) |
| Das Logic-Analyser-Image des IOmcu und seine Aufzeichnungen | [Der Logic Analyser des Prüfstands](LogicAnalyser-de.md) |
| Was ein Release signiert, was das Panel verifiziert, und die aktuellen Einschränkungen seiner Verbindungen | [Signaturen der Releases](ReleaseSignatures-de.md) |
| Die Lizenzen des Projekts und der Teile, die es verwendet | [Lizenzen](Licenses-de.md) |

Was funktioniert, was begrenzt ist und was offen ist, steht in
[STATUS.md](https://github.com/subtilitas/rcbench/blob/main/STATUS.md)
(englisch).

Hersteller-, Produkt-, Protokoll- und Firmware-Namen gehören ihren Inhabern
und dienen nur dazu, Kompatibilität zu beschreiben:
[Rechtliche Hinweise und Haftungsausschluss](https://github.com/subtilitas/rcbench/blob/main/README-de.md#rechtliche-hinweise-und-haftungsausschluss).

Jede Seite gibt es auch auf Englisch; der Umschalter steht oben auf jeder
Seite.

<sub>Diese Seiten werden aus `docs/` im Repository erzeugt und bei jedem Push
auf `main` überschrieben. Bearbeite deshalb die Dateien im Repository.</sub>
