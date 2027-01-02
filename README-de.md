# rcbench

<sub>[English](README.md) · **Deutsch**</sub>

[![CI](https://github.com/subtilitas/rcbench/actions/workflows/ci.yml/badge.svg)](https://github.com/subtilitas/rcbench/actions/workflows/ci.yml)
[![codecov](https://codecov.io/gh/subtilitas/rcbench/branch/main/graph/badge.svg)](https://codecov.io/gh/subtilitas/rcbench)

## Was rcbench ist

rcbench ist ein Motor-, ESC- (Electronic Speed Controller, Motorregler) und
Servoprüfstand mit zwei Prozessoren. Das Panel ist ein Waveshare ESP32-P4 7B.
Es übernimmt die Bedienoberfläche auf einem 1024x600-Display an MIPI DSI
(Mobile Industry Processor Interface, Display Serial Interface), die Einstellungen, die SD-Karte (Secure Digital) und WLAN über seinen
ESP32-C6. Der RP2350-IOmcu (Input/Output-Mikrocontroller) übernimmt Messungen,
Ausgänge und alle Protokolle mit Zeitanforderungen. CAN (Controller Area
Network) mit 1Mbit/s verbindet die beiden.

Releases bis 0.22.1 laufen auf dem ESP32-S3-Panel. Was die Update-Suche
jedes Panels anbietet, steht in
[Bildschirme: Die Release-Linie](docs/Screens-setup-de.md#die-release-linie).

**Stand.** Das Panel und der IOmcu arbeiten über CAN mit 1Mbit/s auf einem
Prüfstand mit einem PD mini als Netzteil, Servos und einem ESC zusammen.
Ein Betatester setzt Release-Builds ein. Das Timing der Ausgänge (Bitbreiten,
Frame-Perioden, Antwortverzögerungen) wurde nicht mit einem Messgerät geprüft.
[STATUS.md](STATUS.md) (englisch) sagt, was funktioniert, was begrenzt ist
und unter welcher Bedingung.

## Hier anfangen

| Du willst | Weiter mit |
| --- | --- |
| Teile, Module und Webseiten auf einen Blick sehen | [Was zum Prüfstand gehört](https://subtilitas.github.io/rcbench/help/de/parts.html) |
| einen Prüfstand bauen | [Aufbauen](#aufbauen) |
| den Prüfstand benutzen | [Benutzen](#benutzen) |
| am Code arbeiten | [Entwickeln](#entwickeln) |

Neu in der Elektronik? [Die Begriffe der RCbench](docs/Glossary-de.md)
erklärt die Wörter, denen du zuerst begegnest.

Wenn etwas nicht funktioniert: [Probleme und Lösungen](docs/Problems-de.md)
nennt, was das Panel zeigt, die Ursache und die Schritte.

Das [Wiki](https://github.com/subtilitas/rcbench/wiki/Home-de) enthält die
Seiten aus [`docs/`](docs) auf Englisch und Deutsch und führt alle in seiner
Seitenleiste auf. Bearbeite die Dateien im Repository, nicht das Wiki.

### Aufbauen

Empfohlen ist der rbmod-Carrier, eine Trägerplatine, auf die du die Module
lötest: Er hat weniger Drähte und damit weniger Fehlerquellen
([Den Carrier aufbauen](docs/BuildCarrier-de.md)). Die Platinen von Hand zu
verdrahten ist der Weg für Bastler; ihn zeichnet der Konfigurator.

| Schritt | Seite |
| --- | --- |
| Die Funktionen auswählen und die Teile zum Verdrahten von Hand bekommen | [Bench configurator](https://subtilitas.github.io/rcbench/): Webseite mit Teileliste, Einkaufsliste mit Herstellerseiten und Links zur Websuche, Verdrahtungszeichnung und Pin-zu-Pin-Tabelle für die gewählten Funktionen oder Teile |
| Das Panel ohne Hardware ausprobieren | [RCbench im Browser ausprobieren](https://subtilitas.github.io/rcbench/panel-sim/): Webseite mit den Bildschirmen des Panels an einer Beispiel-RCbench |
| Platinen bestellen, die es bei Amazon.de gibt | [Teile bei Amazon.de](docs/AmazonParts-de.md) (Affiliate-Links, Werbung) |
| Die Firmware auf die Platinen schreiben | [Web-Flasher](https://subtilitas.github.io/rcbench/flash/): Webseite für Chrome oder Edge auf einem Desktop-Computer; schreibt ein Release oder eine lokale Datei über Web Serial auf das Panel und die Bluetooth-Geräte und über WebUSB auf den IOmcu, mit Prüfung durch Zurücklesen |
| Ohne Messgerät von den Teilen bis zum Menü kommen | [Schnellstart](docs/FirstRun-de.md#schnellstart): flasht beide Platinen mit dem Web-Flasher; Release-Dateien mit `sha256sum`, wo kein Chrome oder Edge zur Hand ist |
| Den Prüfstand zum ersten Mal aufbauen, in 8 Schritten mit Bildern | [Die RCbench aufbauen](docs/BuildBench-de.md) |
| Den Prüfstand mit dem Carrier aufbauen (empfohlen) | [Den Carrier aufbauen](docs/BuildCarrier-de.md); Pins und Grenzwerte: [Der rbmod-Carrier](docs/Carrier-de.md) |
| Die beiden Platinen verbinden und den Bus prüfen | [Den Link in Betrieb nehmen](docs/Bringup-de.md) |
| Den Prüfstand beim ersten Einschalten nachmessen | [Erster Lauf auf der Hardware](docs/FirstRun-de.md) |
| Das Gehäuse drucken | [Mechanische Modelle](hardware/mechanical/README.md) (englisch) oder eine Variante aus den [Modellen von Nutzern](https://subtilitas.github.io/rcbench/contributions/de/) |
| Ein Funkmodul bauen | [Module](#module), [Die Sensormodule](docs/Nodes-de.md) |
| Die Einlage einer Transportbox entwerfen | [Inlay-Creator](https://subtilitas.github.io/rcbench/inlay/): Webseite mit einem Plan zum Anordnen der Elemente, Prüfungen auf außerhalb, Überlappung und dünne Stege und STEP- und STL-Export; der Entwurf steht im Link |

### Benutzen

| Aufgabe | Seite |
| --- | --- |
| Das erste Servo anstecken und bewegen, Schritt für Schritt mit Bildern | [Servo anschließen und testen](docs/FirstServo-de.md) |
| Ein Servo auf einen defekten Zahn und ein verschlissenes Poti prüfen, Schritt für Schritt mit Bildern | [Servo von allein laufen lassen](docs/FirstSweep-de.md) |
| Ein gebrauchtes Servo durchmessen lassen, Schritt für Schritt mit Bildern | [Servo automatisch prüfen](docs/FirstServoTest-de.md) |
| Den Servoweg für den Sender finden, Schritt für Schritt mit Bildern | [Finden, wo das Servo anstößt](docs/FirstLimitRun-de.md) |
| Den Ausschlag eines Ruders in Grad und Millimetern messen, Schritt für Schritt mit Bildern | [Messen, wie weit ein Ruder ausschlägt](docs/FirstRudder-de.md) |
| Sehen, ob das Servo seinen Weg nutzt und welcher Hebel zu ändern ist, Schritt für Schritt mit Bildern | [Passt mein Gestänge?](docs/FirstLinkage-de.md) |
| Ein Gerät aus dem eingebauten Netzteil versorgen und seinen Strom ablesen | [Spannung einstellen und ein Gerät versorgen](docs/FirstSupply-de.md) |
| Sprache und Helligkeit ändern und die richtige Kachel von SETUP finden | [Die RCbench einstellen](docs/FirstSetup-de.md) |
| Einen Motor laufen lassen, Schritt für Schritt mit Bildern | [Motor anschließen und testen](docs/FirstMotor-de.md) |
| Einen Propeller auswuchten, Schritt für Schritt mit Bildern | [Propeller auswuchten](docs/FirstBalance-de.md) |
| Den Stromsensor eines RC-Modells auslesen, Schritt für Schritt mit Bildern | [Mit einem Sensor aus dem Modell messen](docs/FirstBusSensor-de.md) |
| Einen Empfänger anstecken und seine Kanäle sehen, Schritt für Schritt mit Bildern | [Empfänger anschließen und prüfen](docs/FirstReceiver-de.md) |
| Eine gespeicherte Messung ansehen und auf den Computer holen, Schritt für Schritt mit Bildern | [Gespeicherte Messungen ansehen](docs/FirstLogs-de.md) |
| Nachlesen, was eine Seite des Panels zeigt und tut | [Panel-Hilfe](https://subtilitas.github.io/rcbench/help/de/index.html): Webseite mit jeder Seite des Panels |
| Wissen, was die Ausgänge stoppt | [Sicherheit](docs/Safety-de.md), [STOP: anhalten und lösen](docs/Stop-de.md) |
| Servos testen | [Servoverfahren](docs/Servo-de.md) |
| Servos programmieren | [KST und Chaservo](docs/ServoProgrammer-de.md), [Hitec](docs/HitecProgrammer-de.md) |
| ESCs programmieren | [Signalleitung](docs/EscWire-de.md), [YGE](docs/YgeProgramming-de.md), [Gasknüppel](docs/StickProgramming-de.md), [BLHeli_32](docs/BLHeli32-de.md) |
| Einen Propeller oder Impeller auswuchten | [Auswuchten](docs/Balance-de.md) |
| Einen Empfänger anschließen | [Empfängerbusse](docs/Receivers-de.md) |
| Eine Lauf-Datei im Browser ansehen | [Log-Viewer](https://subtilitas.github.io/rcbench/logs/): Webseite, die eine Lauf-Datei des Prüfstands oder jede andere CSV-Datei als Grafik zeigt, bis zu 4 Dateien einer Art vergleicht und die Grafik als PNG-Datei speichert; die Dateien bleiben im Browser |
| Jede Einzelheit einer Seite nachschlagen | [Bildschirme](docs/Screens-de.md) |

### Entwickeln

| Thema | Seite |
| --- | --- |
| Anforderungen und ihre Umsetzung | [Worum es geht](docs/Manifest-de.md) |
| Regeln und Prüfungen für eine Änderung | [CONTRIBUTING.md](CONTRIBUTING.md) (englisch) |
| Toolchains, Befehle, Quellbaum, CI | [Bauen](docs/Building-de.md) |
| Was funktioniert, was begrenzt ist, was offen ist | [STATUS.md](STATUS.md) (englisch) |
| Das CAN-Protokoll zwischen den Platinen | [Der Link](docs/Link-de.md) |
| Funktionen des C-Codes | [C-API-Referenz](https://subtilitas.github.io/rcbench/api/): Webseite, englisch, von Doxygen aus den Kommentaren im Quelltext erzeugt |
| Texte und Sprachen des Panels | [Sprache der Oberfläche](docs/Language-de.md) |
| Ausgangstreiber und Protokolle | [DShot und die Output-Treiber](docs/DShot-de.md), [OpenYGE](docs/OpenYGE-de.md) |
| Zeichenbudget | [Performance](docs/Performance-de.md) |
| Platinen, Teile und Modelle | [hardware/](hardware/README.md) (englisch) |

## Ordner

| Ordner | Inhalt |
| --- | --- |
| `configurator/` | die Webseite des Prüfstand-Konfigurators: Teileliste und Verdrahtung |
| `contributions/` | die Webseite der Modelle von Nutzern; `models.json` listet sie |
| `docs/` | die Seiten des Wikis, englisch und deutsch |
| `firmware/` | die Firmware-Projekte: das Panel (`panel/`, ESP32-P4), der IOmcu (`iomcu/`, RP2350), das Dial (`dial/`), die Module (`node/`, `nodecore/`, `devota/`), der C6-Funk (`c6/`) und die Wandler-Firmware (`rpbb/`) |
| `flasher/` | der Web-Flasher |
| `hardware/` | die Entwurfsakte der IO-Platine, die KiCad-Bibliothek und die mechanischen Modelle |
| `help/` | die Webseiten der Panel-Hilfe, englisch und deutsch |
| `inlay/` | die Webseite des Inlay-Creators |
| `privacy/` | die Seite der Datenschutzerklärung |
| `protocols/` | ein Modul je externer Schnittstelle: ein reiner C-Kern und sein RP2350-Pin-Treiber |
| `shared/` | die reinen C-Module von Panel, IOmcu, Modulen und Host-Suite: kein ESP-IDF, kein pico-sdk |
| `test/` | die Host-Suite (`host/`), die pytest-Fälle der Werkzeuge (`tools/`) und der Browser-Test der WLAN-Seite (`web/`) |
| `testbench/` | der Messaufbau: Verdrahtung, Host-Skripte, Dekoder |
| `third_party/` | Lizenztexte und der QR-Code-Generator |
| `tools/` | die Prüfungen, Generatoren und Messungen; `./rc help` listet die Befehle zum Bauen, Testen und Prüfen |
| `viewer/` | die Webseite des Log-Viewers |
| `web/` | `shared/` enthält, was Konfigurator, Web-Flasher, Log-Viewer und Inlay-Creator teilen: Farb-Tokens, Kopfzeile, Sprachwahl, Größenprüfung |

[Building](docs/Building-de.md#der-baum) listet die Module unter `shared/` und
`protocols/`.

## Sicherheit

Dieser Prüfstand steuert Motoren und Servos an. Bleibe außerhalb der
Propellerebene, solange SERVO oder MOTOR EIN ist.

Halte SERVO EIN oder MOTOR EIN zwei Sekunden lang, um einzuschalten. Der Befehl
wird nach Ablauf der Haltezeit gesendet. SERVO AUS, MOTOR AUS und STOP wirken
bei einem einzelnen Druck sofort beim Aufsetzen des Fingers, nicht erst beim
Abheben.

Drei Stoppmechanismen sind vorgesehen: ein Heartbeat, dessen Ausbleiben die
Ausgänge abschaltet, der Verbindungs-Watchdog des IOmcu und ein STOP-Befehl
über die Verbindung. Die Heartbeat-Leitung führt von IO28 des Panels
(`PANEL_HEARTBEAT_PIN`, an der 12-poligen Stiftleiste P3 der
7-Zoll-ESP32-P4-Platine) zu GPIO 3 des IOmcu. Auf keiner Platine ist das
retriggerbare Monoflop für den Heartbeat bestückt. Die Firmware an beiden
Enden gibt die Ausgänge frei oder sperrt sie. Eine Hardware-Rückfallebene
für diese Funktion fehlt.
[Sicherheit](https://github.com/subtilitas/rcbench/wiki/Safety-de)
spezifiziert alle drei.

Der Prüfstand ist nicht sicherheitszertifiziert. Der Ausschluss „without
warranty of any kind“ der MIT-Lizenz gilt.

## Funktionen

| Bildschirm | Funktion | Stand |
| --- | --- | --- |
| MOTOR & ESC | Spannung, Strom, Verbrauch, Drehzahl und Temperaturen als Live-Grafik | Bildschirm gebaut; Drehzahl, Spannung, Strom und ESC-Temperatur aus der bidirektionalen DShot-Telemetrie eines ESC; simulierte Werte, solange kein IOmcu antwortet |
| SERVO | Sollstellung und gemessene Stellung; Suche nach der mechanischen Endlage im eingebauten Zustand; Abgleich zweier Servos; Servotypen mit ihren Pulsraten und Warnung vor Raten, die ein Servo zerstören können; vom IOmcu ausgeführter Sweep mit Rechteck-, Sinus- oder Dreieckskurve; Live-Leistung des Netzteils; automatischer Test mit Spannungsstufen, CSV-Datei (Comma-Separated Values) und Textbericht; Servoprogrammierung für [KST- und Chaservo-Servos](docs/ServoProgrammer-de.md) und [Hitec-Servos](docs/HitecProgrammer-de.md) mit Backup, Grenzprüfungen und 2s Halten vor jedem Schreiben | Bildschirm gebaut, Ansteuerung über die Verbindung; steuert die als Ruder zugeordneten Pins an, Timing nicht gemessen; Endlagensuche, Abgleich und Servoprogrammierung sind auf dem Host mit einem simulierten Servo getestet |
| SERVO > MODELL | hält fest, welches von bis zu 16 Servos wo in einem Modell sitzt, fährt die Servos nacheinander als Serie aus RUDER AUTO, LIMIT RUN oder AUTOMATISCHER TEST und zeigt links gegen rechts ([Modelle](docs/Planes-de.md)) | gebaut und auf dem Host getestet |
| SERVO > SERVO MODUL | die 9 Kanäle, die Schiene und die 9 Portschalter des kabellosen Servo Moduls, mit Durchreichen, Grafik, Log und einem Test von bis zu 9 Servos in einem Lauf ([SERVO MODUL](docs/Servo-de.md#servo-modul-die-kanäle-des-servo-moduls)); `MODUL S1` bis `MODUL S9` sind auch Ziele der anderen SERVO-Bildschirme und von MOTOR & ESC ([Das Servo Modul in den Bildschirmen des Prüfstands](docs/RemoteServo-de.md)) | gebaut und auf dem Host getestet |
| SUPPLY | der PD mini, ein USB-PD-Netzteil (USB Power Delivery): Spannung und Strombegrenzung einstellen, Ausgang schalten, V, A und W als Grafik anzeigen und aufzeichnen | Bildschirm gebaut; der IOmcu steuert den PD mini über einen PIO-UART (Programmable Input/Output, Universal Asynchronous Receiver-Transmitter), wenn PD mini in den OPTIONEN von SUPPLY auf EIN steht; andernfalls simuliert das Panel ihn |
| RECEIVER | bis zu sechzehn Empfängerkanäle mit Verlauf, die Digitalkanäle, LIVE / FRAME LOST / FAILSAFE / KEIN SIGNAL; Servo-PWM-Ausgänge, die dem Empfänger folgen (PASS-THROUGH) | S.BUS, SUMD, CRSF, EX Bus und PPM an einem Programmierport empfangen und dekodiert; S.BUS, SUMD und PPM von Empfängern an einem Prüfstand gelesen ([Empfängerbusse](docs/Receivers-de.md)) |
| MOTOR & ESC > PROGRAMMIEREN | [ESC-Programmierprofile](docs/EscProfiles-de.md) für Gasknüppel-Menüs: 74 Familien, 462 Modelle; [die ESC-Signalleitung](docs/EscWire-de.md): AM32, Bluejay, BLHeli_S und ESCape32, aus einer Verhaltensspezifikation geschrieben, ohne Zugriff auf die Firmware-Quellen; [YGE-ESCs](docs/YgeProgramming-de.md) über das Telemetriekabel. SimonK wird nicht unterstützt | Funktion umgesetzt. Profile sind eingebaut und werden aus `/BENCH/ESC/CONF/` auf der Karte gelesen. Die [Stick-Programmierung](docs/StickProgramming-de.md) führt 26 davon unter ESC STICK an einem ESC aus, den der PD mini versorgt. Sie fordert bei Bedarf zum Betätigen des Jumpers oder Tasters eines Kontronik-ESC auf. Ein ESC, ein Flycolor FlyDragon Lite 40A, hat sein Menü an einem Prüfstand durchlaufen. Die Parametertabellen enthalten Daten; sie implementieren kein Leitungsprotokoll und erscheinen nicht als Zeilen in einer Liste unter PROGRAMMIEREN |
| BALANCE | Blattzahl, Korrekturmasse und -winkel, Anleitungen zur Sensorplatzierung | Bildschirm gebaut; die Messwerte kommen vom kabellosen [Auswuchtmodul](docs/Nodes-de.md#das-auswuchtmodul), und ohne verbundenes Modul zeigt die Seite feste Werte mit der Marke SIMULIERT |
| LOGS | CSV-Dateien auf der Karte durchsehen, importieren und als Grafik anzeigen; Läufe werden bei SERVO oder MOTOR EIN oder bei eingeschaltetem Netzteilausgang unter `BENCH/LOGS` aufgezeichnet, Tests unter `USER/LOGS` (vorgegebene Ordner); beide Arten lassen sich unter SETUP > SD CARD ein- und ausschalten sowie konfigurieren | gebaut |
| FILES | SD-Karte (Secure Digital) in zwei Bereichen: Dateien kopieren, verschieben, umbenennen und löschen, Ordner und leere Textdateien anlegen, Dateiinformationen anzeigen; Schreibzugriffe nur bei SERVO und MOTOR AUS und ohne geöffnete Aufzeichnungsdatei; die eigenen Ordner des Prüfstands und die vom Logger geschriebenen Dateien sind geschützt | Bildschirm gebaut und auf dem Host getestet; öffnet aus Logs und aus Setup |
| WI-FI | Funkmodul des Panels, nur bei geöffneter Seite und für Update-Prüfungen eingeschaltet: eigener WLAN-Hotspot (WPA2 (Wi-Fi Protected Access 2), 2,4GHz Kanal 6, 1 Client) oder gespeichertes Heimnetz (WPA2 oder WPA3 personal); die Browserseite lädt einzelne Dateien oder die gesamte Karte als ZIP-Datei herunter und lädt eine Panel-Firmware hoch; zur Installation die Taste am Panel 2s halten | gebaut und auf dem Host getestet; ein Download von 16MiB lief in einem Heimnetz mit 688-757kB/s; Reichweite nicht gemessen |
| UPDATES | führt in sechs Schritten durch Panel, IOmcu, C6-Funk, Dial, Leistungsmodul und Auswuchtmodul, mit einem 2s-Halten auf der Karte des laufenden Schritts; sucht auf GitHub das neueste Panel-Release (STABLE oder TESTING), erinnert einmal je Start, lädt es über HTTPS herunter und installiert es; sendet das IOmcu-Image, das das Panel enthält, und die Images des C6 und der Geräte aus dem Release, das es ausführt, bei Bedarf in den PSRAM geladen und gegen die SHA256SUMS des Release geprüft oder aus `BENCH/UPDATES` der SD-Karte gelesen | gebaut und auf dem Host getestet; die Dauer einer Prüfung und eines Downloads in einem echten Netz ist nicht gemessen |
| OUTPUTS | zeigt die den IOmcu-Pins zugeordneten Protokolle und die jeweils angesteuerten Pins; die maßstäbliche Platinenzeichnung unter OUTPUTS zeigt, wo die Leitungen anzuschließen sind | gebaut und auf dem Host getestet |
| SETUP | Einstellungen im dunklen oder hellen Design, gespeichert im NVS (Non-Volatile Storage) | gebaut |
| SETUP > PANEL | `Zeitzone` (10 Zonen, standardmäßig BERLIN) bestimmt die Zeitzone für gespeicherte und angezeigte Zeitstempel von Dateien. Die Uhr ist nach jedem Einschalten ungestellt. Bei jeder Verbindung mit dem Heimnetz wird sie einmal innerhalb von 30000ms per SNTP (Simple Network Time Protocol) von `pool.ntp.org` gestellt. `Bilddrehung` dreht Bild und Touch um 180° | gebaut und auf dem Host getestet; die Platine hat keinen RTC-Chip (Real-Time Clock); ein gedrehtes Bild auf SERVO LIVE im Sweep brauchte 3,8 bis 4,8ms (TURN) bei 30,2fps, ungedreht 39 bis 45fps; 180° im Stillstand ist nicht gemessen |
| SETUP > LAYOUT | auf dem rbmod-Carrier die Stecker in der unteren Wand mit GPIO und Protokoll jeder Position; das einzige Bedienelement ist die Wahl der Version des Carriers, V1 oder V2 ([Layout](docs/Screens-setup-de.md#layout), [V1 oder V2](docs/Carrier-de.md#v1-oder-v2)) | gebaut und auf dem Host getestet |
| SETUP > WIRELESS, IMU | die Bluetooth-IMU (Inertial Measurement Unit) WitMotion BWT901CL als Winkelquelle der Servoläufe ([Die Bluetooth-IMU](docs/IMU-de.md)) | gebaut und auf dem Host getestet |
| Servoetiketten | ein Bluetooth-Etikettendrucker, gebunden unter SETUP > WIRELESS und beschrieben durch eine [Druckerdatei](docs/Printers-de.md), druckt das Etikett eines Servos; ein [QR-Scanner](docs/Screens-setup-de.md#sensors-der-qr-scanner) GM861S an der Stiftleiste P3 liest es | gebaut und auf dem Host getestet |
| Logic Analyser | ein eigenes Image des IOmcu, installiert über SETUP > IOMCU, zeichnet bis zu 4 Signalleitungen auf und speichert die Aufnahme auf der Karte ([Der Logic Analyser des Prüfstands](docs/LogicAnalyser-de.md)) | gebaut und auf dem Host getestet |
| Screenshot, Sicherung der Einstellungen | ein Halten von 1000ms auf dem leeren Teil des Bands nimmt die Anzeige auf, und SPEICH. schreibt sie als PNG-Datei auf die Karte ([Screenshot](docs/Screens-de.md#screenshot)); SETUP > SD CARD speichert und lädt die Einstellungen ([Die Sicherung der Einstellungen](docs/Screens-setup-de.md#sd-card-die-sicherung-der-einstellungen)) | gebaut und auf dem Host getestet |

## Displaywechsel: ESP32-P4-Panel ab 0.23.0

Ab 0.23.0 verwendet das Panel die 7-Zoll-Displayplatine mit ESP32-P4 von
Waveshare (ESP32-P4-WIFI6-Touch-LCD-7B, 1024 x 600 Pixel, MIPI DSI, ESP32-C6
für WLAN).
Bis 0.22 verwendet es die 7-Zoll-Displayplatine mit ESP32-S3 von Waveshare
(ESP32-S3-Touch-LCD-7, 800 x 480 Pixel).

- 0.22 ist die letzte Release-Linie für das ESP32-S3-Panel; ihr neuestes
  Release ist 0.22.1. Einem ESP32-S3-Panel werden nur 0.22.x-Patch-Releases
  angeboten.
- 0.23.0 ist das erste Release für das ESP32-P4-Panel, ein Testing-Release.
  Seine Bedienoberfläche ist für 1024 x 600 neu aufgeteilt; sie ist nicht
  das hochskalierte 800-x-480-Layout.
- Die ESP32-P4-Platine braucht die Chip-Revision 3.2 (ESP-IDF v6.1).
- Beide Panels nutzen denselben IOmcu, dieselbe IO-Platine und dieselbe CAN-Verbindung.
- Auf der ESP32-P4-Platine liegt der Heartbeat an IO28. Der Drehknopf nutzt
  IO30 (SDA) und IO31 (SCL). Alle drei liegen auf der 12-poligen Stiftleiste P3.

## Bauen

Die Host-Suite braucht einen C-Compiler, CMake und Python 3:

```bash
cmake -S test/host -B test/host/build -DCMAKE_BUILD_TYPE=Debug
cmake --build test/host/build
ctest --test-dir test/host/build --output-on-failure
```

Die Panel-Firmware braucht ESP-IDF (Espressif Internet-of-Things Development
Framework) v6.1, die IOmcu-Firmware pico-sdk 2.0 oder neuer
(SDK, Software Development Kit).
[Bauen](https://github.com/subtilitas/rcbench/wiki/Building-de) beschreibt
Toolchains, Befehle und die CI-Gates (Continuous Integration).

## Module

Ein Modul ist ein eigenes Board, das über Bluetooth LE (Low Energy, BLE) mit
dem Panel spricht und aus eigener Versorgung läuft. Die Tabelle nennt jedes
Modul, das die Dokumentation beschreibt. [Der Node-Kern](docs/Nodes-core-de.md)
beschreibt den gemeinsamen Code der Module, [Der Bildschirm des Anzeigemoduls und die eigenen Einstellungen der Module](docs/Nodes-setup-de.md)
die Einstellungen, die jedes Modul selbst führt.

| Modul | Board | Rolle | Seite |
| --- | --- | --- | --- |
| <img src="hardware/mechanical/renders/pcb/esp32_c6_zero.png" alt="ESP32-C6-Zero board" width="96"><br>Leistungsmodul | [Waveshare ESP32-C6-Zero](https://www.waveshare.com/wiki/ESP32-C6-Zero) mit einem [MATEK I2C-INA-BM](https://www.mateksys.com/?portfolio=i2c-ina-bm) (INA228-Board) | Misst Spannung, Strom und Leistung im Leistungspfad eines ESC und sendet die Werte an das Panel. | [Die Sensormodule](docs/Nodes-de.md) |
| <img src="hardware/mechanical/renders/pcb/esp32_c6_zero.png" alt="ESP32-C6-Zero board" width="96"><br>Auswuchtmodul | [Waveshare ESP32-C6-Zero](https://www.waveshare.com/wiki/ESP32-C6-Zero) mit einem Beschleunigungssensor ADXL335 oder ADXL337 und einem Indexsensor TCRT5000 | Misst die Vibration eines Rotors und einen Indeximpuls je Umdrehung und sendet alle 250ms einen Auswuchtbericht. | [Das Auswuchtmodul](docs/Nodes-de.md#das-auswuchtmodul), [Auswuchten](docs/Balance-de.md) |
| <img src="hardware/mechanical/renders/pcb/gy291_adxl345.png" alt="GY-291 ADXL345 breakout" width="96"><br>ADXL345-Auswuchtmodul | [Waveshare ESP32-C6-Zero](https://www.waveshare.com/wiki/ESP32-C6-Zero) mit einem GY-291-Breakout (ADXL345) | Misst die Vibration ohne Indexsensor: die Amplitude bei 1x, keine Phase. | [Das ADXL345-Auswuchtmodul](docs/Nodes-adxl345-de.md) |
| <img src="hardware/mechanical/renders/pcb/es3c28p.png" alt="ES3C28P board" width="96"><br>Anzeigemodul | [LCDWIKI ES3C28P](https://www.lcdwiki.com/2.8inch_ESP32-S3_Display) mit einem MATEK I2C-INA-BM | Ist das Leistungsmodul mit einem 2,8"-Touchscreen, der Spannung, Strom und Leistung mit ihren Höchst- und Tiefstwerten zeigt. | [Das Anzeigemodul](docs/Nodes-de.md#das-anzeigemodul), [Der Bildschirm des Anzeigemoduls und die eigenen Einstellungen der Module](docs/Nodes-setup-de.md) |
| <img src="hardware/mechanical/renders/pcb/esp32_s3_lcd_185.png" alt="ESP32-S3-Touch-LCD-1.85 board" width="96"><br>rundes Modul | [Waveshare ESP32-S3-Touch-LCD-1.85](https://www.waveshare.com/wiki/ESP32-S3-Touch-LCD-1.85), rundes Display mit 360 × 360 Pixeln | Läuft in der Rolle POWER (Vorgabe) oder ANGLE, gewählt im eigenen SETUP. | [Die Bildschirme des runden Moduls](docs/Nodes-round-de.md) |
| <img src="hardware/mechanical/renders/pcb/esp32_s3_lcd_169.png" alt="ESP32-S3-Touch-LCD-1.69 board" width="96"><br>1.69-Modul | [Waveshare ESP32-S3-Touch-LCD-1.69](https://docs.waveshare.com/ESP32-S3-Touch-LCD-1.69), Display mit 280 × 240 Pixeln und runden Ecken | Läuft in der Rolle ANGLE (Vorgabe) oder POWER, gewählt im eigenen SETUP. Die Zelle des gedruckten Gehäuses, Typ 702030 (380mAh), bleibt im Modul und lädt über die USB-C-Buchse, mit höchstens 350mA, geschätzt an drei Boards. | [Das 1.69-Modul](docs/Nodes-ws169-de.md) |
| Winkelmodul | das runde Modul oder das 1.69-Modul in der Rolle ANGLE | Flach an ein Ruder geklemmt, sendet es die Winkel des Ruders um 2 Achsen in Schritten von 0,01° alle 20ms. | [Das Winkelmodul am Panel](docs/Nodes-angle-de.md) |
| <img src="hardware/mechanical/renders/pcb/es3c28p.png" alt="ES3C28P board" width="96"><br>Servo Modul(9x) | [LCDWIKI ES3C28P](https://www.lcdwiki.com/2.8inch_ESP32-S3_Display) neben einer Projektplatine mit einem RP2354B als IOmcu | Ergänzt den Prüfstand um 9 Servoports, S1 bis S9, mit einer Servoschiene, die das Panel schaltet. | [Das Servo Modul in den Bildschirmen des Prüfstands](docs/RemoteServo-de.md), [Der Bildschirm des Servo Moduls](docs/Nodes-servo-de.md) |
| <img src="hardware/mechanical/renders/pcb/core2350b.png" alt="Core2350B board" width="96"><br>Servo Modul (Core2350B) | [LCDWIKI ES3C28P](https://www.lcdwiki.com/2.8inch_ESP32-S3_Display) neben einem [Waveshare Core2350B](https://www.waveshare.com/wiki/Core2350B0) als IOmcu | Ergänzt den Prüfstand um dieselben 9 Servoports, S1 bis S9. | [Das Servo Modul in den Bildschirmen des Prüfstands](docs/RemoteServo-de.md), [Der Bildschirm des Servo Moduls](docs/Nodes-servo-de.md) |
| <img src="hardware/mechanical/renders/parts/m5dial.png" alt="M5Stack Dial" width="96"><br>M5Stack Dial | [M5Stack Dial v1.1](https://docs.m5stack.com/en/core/M5Dial), rundes Display mit 240 × 240 Pixeln; die Dial-Firmware baut auch für das Guition JC3636K518C | Ist ein kabelloser Drehknopf für das Panel; sein Display zeigt, worauf der Knopf wirkt. | [Das M5Stack Dial](docs/Dial-de.md) |

## Mitarbeit

[CONTRIBUTING.md](CONTRIBUTING.md) (englisch) enthält die Regeln und
CI-Prüfungen. Protokolle müssen aus Spezifikationen implementiert werden,
nicht aus anderen Implementierungen; das ist eine Lizenzvorgabe. Die
Testabdeckung muss sowohl die Gesamtuntergrenze als auch die Untergrenze
für jede Datei erreichen.

<!-- coverage:start -->
Zeilenabdeckung von `shared/`, `protocols/` und den Dateien der Modul- und der rpbb-Firmware mit Host-Test durch die Host-Suite: **98%**. CI schlägt unter 94% gesamt oder unter 85% in einer Datei fehl, und wenn diese Zahl um mehr als 1 Prozentpunkt von der Messung abweicht. Die Tabelle je Datei steht in der Zusammenfassung jedes CI-Laufs und in seinem Artefakt `coverage`.
<!-- coverage:end -->

Sicherheitsmeldungen: [SECURITY.md](SECURITY.md).

## Lizenzen und Quellen

rcbench steht unter der MIT-Lizenz (Massachusetts Institute of Technology):
[LICENSE](LICENSE).

Die Hardware steht unter einer anderen Lizenz. Alles in `hardware/` und die
Seiten der Trägerplatine ([Carrier](docs/Carrier-de.md),
[Den Carrier aufbauen](docs/BuildCarrier-de.md)) stehen unter CC
BY-NC-SA 4.0 (Creative Commons Namensnennung - Nicht kommerziell - Weitergabe
unter gleichen Bedingungen 4.0 International): die Platinen- und
Pin-Dokumente, die Teilelisten und Bezugsquellen, die Bauteilrecherche, die
STEP- und STL-Modelle, die KiCad-Symbole, -Footprints und -3D-Formen, die
Renderbilder. Sie dürfen für nicht
kommerzielle Zwecke genutzt, geändert und weitergegeben werden, mit
Namensnennung und unter derselben Lizenz. Eine kommerzielle Nutzung braucht
eine eigene Lizenz des Rechteinhabers. Die Bedingungen stehen in
[hardware/LICENSE](hardware/LICENSE). Das Dial-Mesh von M5Stack, die beiden
daran angepassten Dial-STEP-Dateien und die Buchstabenumrisse auf den
Platinenmodellen bleiben unter der MIT-Lizenz.

- **DejaVu Sans Mono.** Die acht Fonttabellen unter `shared/gfx/` sind
  Glyphen-Bitmaps, die `tools/gen_font.py` aus DejaVu Sans Mono erzeugt, unter
  dem Bitstream Vera Fonts Copyright ([NOTICE](NOTICE)). Es wird keine
  Fontdatei weitergegeben.
- **Protokolle** werden aus veröffentlichten Spezifikationen implementiert;
  das Programmierprotokoll von KST- und Chaservo-Servos, für das es keine
  gibt, aus Mitschnitten der Signalleitung an eigener Hardware des Projekts.
  Permissiver Referenzcode (PX4-Empfängerdecoder unter BSD-Lizenz, Berkeley
  Software Distribution; MIT-Referenzcode für SRXL2, JETI EX Bus, DShot und
  DroneCAN) wurde nur zur Bestätigung gelesen.
- **Designreferenzen:** ArduPilots IOMCU (die Aufteilung auf zwei Prozessoren
  und das Verhältnis der Watchdogs); YGEs OpenYGE-Material, aus dem die
  [Spezifikation](https://github.com/subtilitas/rcbench/wiki/OpenYGE-de)
  geschrieben ist; die veröffentlichten Protokolle und Konfiguratoren von
  BLHeli, AM32, ESCape32, VESC und Hitec.
- **Fremdcode im Baum: keiner.** `test/host/greatest.h` ist ein für dieses
  Projekt geschriebenes Test-Harness; es ist nicht die Bibliothek `greatest`.

## Rechtliche Hinweise und Haftungsausschluss

### Markenhinweis

KST, CHASERVO und Hitec sowie deren Logos sind Marken oder eingetragene Marken
der jeweiligen Hersteller. Die Namen werden in diesem Projekt ausschließlich
beschreibend verwendet, um die Kompatibilität mit den jeweiligen Servos zu
dokumentieren. Dieses Projekt steht in keiner Verbindung zu den genannten
Herstellern und wird von ihnen weder unterstützt noch gesponsert.

Jeder andere Name eines Herstellers, eines Produkts, eines Protokolls oder
einer Firmware in diesem Repository ist ein Name oder eine Marke seines
Inhabers. Jeder steht nur dort, um Kompatibilität zu beschreiben, ein Teil
zu bezeichnen, die Quelle einer Schrift anzugeben oder eine Design- oder
Protokoll-Referenz zu nennen. Das gilt für:

- die Servo-Hersteller und -Marken Futaba, Feetech und Dynamixel;
- die ESC-Hersteller (Electronic Speed Controller) YGE, Kontronik, Hobbywing,
  Hacker, Jeti, Castle Creations, Graupner, Multiplex und Spektrum;
- die Protokoll- und Firmware-Namen OpenYGE, S.BUS, S.BUS2, JETI EX Bus,
  SRXL2, DShot, KISS, BLHeli_S, BLHeli_32, AM32, ESCape32 und VESC;
- die Hersteller von Boards, Modulen und Bauteilen Waveshare, Raspberry Pi,
  Espressif, WeAct, Osoyoo, Matek, DAOKAI, GERUI, LCDWIKI, Hosyond, WitMotion
  und Texas Instruments;
- die Distributoren Digi-Key, LCSC und JLCPCB;
- jeden anderen Hersteller-, Produkt-, Protokoll- und Firmware-Namen in
  diesem Repository. Der Abschnitt „Trademarks“ in [NOTICE](NOTICE) enthält
  die Liste.

Dieses Projekt steht mit keinem der Inhaber in Verbindung und wird von keinem
von ihnen unterstützt oder gesponsert.

### Haftungsausschluss

rcbench ist Open-Source-Software und -Hardware zum Selbstbau. Nutzung, Nachbau
und das Programmieren von Servos erfolgen auf eigene Gefahr. Soweit gesetzlich
zulässig, übernimmt der Autor keine Haftung für:

- Schäden an Servos, zum Beispiel durch falsche Spannung, Timing-Fehler oder
  beschädigte Einstellungsdaten im Servo,
- Schäden an Computern, Mikrocontrollern oder anderer angeschlossener
  Hardware,
- Verletzungen oder Schäden, die durch den Betrieb der Hardware entstehen.

Die Lizenzbedingungen stehen in [LICENSE](LICENSE); für die Hardware in
[hardware/LICENSE](hardware/LICENSE).
