# Bauen

<sub>[English](Building.md) · **Deutsch**</sub>

Ein Quellbaum enthält alle Builds: die Host-Testsuite, die Firmware von Panel, Dial und Modulen (ESP-IDF,
Espressif Internet-of-Things Development Framework) und die von IOmcu und rpbb-Wandler (pico-sdk).

## Der Baum

```
rcbench/
  docs/                   Wiki-Quelle, Englisch und Deutsch
  tools/                  die Prüfungen, Generatoren und Messungen unten
  test/tools/             pytest-Fälle für die Werkzeuge
  test/web/               Playwright-Test des Dateimanagers der Wi-Fi-Seite
  shared/                 reines C: kein ESP-IDF, kein pico-sdk, keine FreeRTOS-Typen
    gfx/                  Rasterizer, acht Fonts und kantengeglättete Ring-Tabellen
    touch/                Koordinaten- und Event-Mapping; die Register-Decoder der Touch-Controller der Module (FT5x06, CST816)
    theme/                das Aussehen, das alle Anzeigen teilen: dunkle und helle Palette, Helligkeit und Kontrast · Geometrie und gemeinsame Maße des Panels
    ui/                   die Bildschirme und Bedienelemente des Panels, je ein Ordner: frame · controls · servo · servo_run · prog_servo · prog_esc · motor · supply · receiver · outputs · logs · files · setup · update · wireless · servo_node · plane
    label/                der Etikettendrucker ohne seine Bildschirme: Bitmap, Layout mit QR-Code, Index der Druckerdateien, der Bluetooth-LE-Client und sein Auftrag
    node_link/            die Verbindung des Panels zu den Funkmodulen: der gemeinsame Client, der Controller des Servo Moduls, sein Seitentunnel und der IOmcu dahinter
    settings/             typisiertes Schema und Werte
    logfile/              Zahlen- und CSV-Parsing
    files/                Kern von Dateimanager und Editor: Textpuffer · Hervorhebung · Namen und Pfade · Kartentabelle · Fenster · Regeln · Aufträge
    link/                 Page-Protokoll · CAN-Framing · Watchdogs · Diagnose
    artwork/              Cache des Panels für Platinenzeichnungen
    bench/                bench_state · Telemetriesimulator · Log-Writer · Drehknopf-Decoder
    rxbus/                Empfängerbusse hinter einer Schnittstelle: die Decoder für S.BUS, SUMD, CRSF, EX Bus und PPM mit Zeichenzeit und Stille-Timeout · die Decoder-Menge; Panel und IOmcu nutzen sie beide
    outputs/              Kanäle · Treibertabelle · Arming, Slew und Staleness
    rsn9/                 die Servoschiene des Servo Modul(9x): die Schnittstelle des Boards (rsn9_rail.h), Treiber für TPS55285, HUSB238 und INA3221 und die Zustandsmaschine für Start, Test und Stopp
    safety/               Heartbeat-Generator (Panel) und -Monitor (IOmcu) · Reset-Ursache des IOmcu · Schleifen-Watchdog des IOmcu
    servo/                Endlagensuche · Sweep · automatischer Test · RUDDER AUTO
    can/                  Bit Timing für beide Controller · MCP2515-Register · Echo-Selbsttest · Sendewarteschlange
    esc/                  ESC-Programmierprofile, ihr JSON-Leser und die Registry
    sense/                Sensoren am I2C-Bus und ihr Zeitplan: Strommonitore INA228 und INA3221 · Winkel AS5600 · Beschleunigung QMI8658 und ADXL345 · Temperatur TMP1075 · Port-Expander TCA9554
    fwupdate/             Prüfung des Panel-Firmware-Images · Upload-Puffer · Installer · Update-Slots und BUY des IOmcu
    devupd/               das Update der Bluetooth-Geräte auf dem Panel: die Übertragung und ihr Bluetooth-LE-Client
    prnfiles/             das Paket der Druckerdateien eines Release: sein strenger Leser und die Kartendateien, die es schreibt
    plane/                die Einrichtung eines Modells: Typen und Anzahlen, die Servopositionen mit ID, Port, Zielen und Ergebnis · die Datei plane.csv, ihr Lesen und Schreiben auf der Karte
    webaccess/            WLAN-Sitzung · Kartenliste und ZIP-Strom · die Seite · mDNS
    la_sr/                Capture des Logic Analyser (LA) als sigrok-Datei .sr (srzip Version 2), über die ZIP-Bausteine von webaccess
    clock/                Regeln der Uhr: echtes Datum oder nicht · Zeitstempel · Zeitzonen · die NTP-Anfrage
    text/                 die Wörter der Oberfläche, alle Sprachen in einer Tabelle (nur Header)
    mstime/               überlaufsichere Vergleiche eines 32-Bit-Millisekundenzählers (nur Header)
    base/                 SHA-256, CRC-32 von ZIP, Bytefolge little und big endian; für mehrere Module
    vibe/                 Messung der Unwucht: Index-Komparator · Demodulator für 1x, 2x und Blattfrequenz · Löser für zwei und vier Läufe
    ledstrip/             LED-Streifen: Farbverlauf · Helligkeit · Modi POWER und TEMPERATURE · Strombegrenzung 0,80A
    dial/                 die Faces des M5Stack Dial: Listen, Werte, Messwerte und Ringe, Link und Binden; Start-Face, Faces, Encoder-Dekodierung und ruhige Berührung des Guition JC3636K518C; auf dem Host gerendert
    ncore/                die reine C-Hälfte des Node-Kerns, gemeinsam für die Sensormodule und das Dial (firmware/nodecore ist die ESP-IDF-Hälfte); eine Listendatei je Subsystem; power.cmake: die Regeln für Akku, Schlaf und Abschalten und für Taste, Dimmen und Abschaltung des Latch-Boards (ncore_policy.c, ncore_latch.c); store.cmake: die Einstellungs-Records (ncore_store.c); role.cmake: die Rollenregeln (ncore_role.c)
    scanner/              QR-Scanner: Framer für Zeilen und Antworten · GM861-Befehlsframes, CRC, gewünschte Zonen und Startablauf · der Port zwischen ihnen und dem UART-Task des Panels
  protocols/              ein Modul je externem Interface: ein Kern in reinem C, sein RP2350-Pin-Treiber in rp2350/, eine README.md
    dshot/                DShot-Frames · GCR-Dekodierung · eRPM · PIO-Treiber, einfach und bidirektional
    ppm/                  PPM-Frame-Layout · PIO- und DMA-Treiber
    ppmin/                PPM-Summensignal-Decoder: 4 bis 16 Kanäle aus zeitgestempelten Flanken; kein Pin-Treiber
    sbus/                 S.BUS-Decoder und -Encoder · rp2350: sbus_tx.pio · out_sbus
    sumd/                 SUMD-Decoder (Graupner HoTT) und -Encoder; kein Pin-Treiber
    crsf/                 CRSF-Decoder (Crossfire) und -Encoder: RC-Kanäle und Linkstatistik; kein Pin-Treiber
    exbus/                JETI-EX-Bus-Paketdecoder und -encoder, nur lesend; kein Pin-Treiber
    sport/                S.Port (FrSky): die Abfrage eines Sensors, seine Antwort, Strom und Spannung; kein Pin-Treiber
    btline/               Telemetrieleitung: eine Leitung, halbduplex, fünf Leitungsformate · rp2350: btline.pio · btl_line
    rxuart/               Empfängerleitung: Leitungsformate, Leser des DMA-Rings, PPM-Flankenleser, Bursts, Blockwarteschlange · rp2350: rxu_line.pio · rxu_line
    openyge/              OpenYGE-Framing, CRC, Status und Parameter-Cache; kein Pin-Treiber
    pdmini/               PD-mini-Treiber · PIO-UART
    phase_tap/            ESC-Ton-Detektor · Leser des Flankenrings · PIO-Capture
    pulse_in/             Eingang für einen Drehzahlsensor: Leser des Flankenrings · Drehzahl über ganze Umdrehungen · rp2350: pulse_cap.pio · pulse_cap
    passthru/             Durchleitung des Servo Moduls: Puls-Decoder · Leser des Rings · rp2350: pass.pio (MIRROR, CAPTURE) · pass_cap
    la/                   Logic Analyser des Prüfstands: Prüfung der Konfiguration gegen die Pin-Tabelle jedes Boards · Capture-Formate · Trigger · UART-Decoder · Capture-Session · Konsolenbefehle · rp2350: la_edge.pio, la_raw.pio · la_cap
    kst/                  Programmierung von KST- und Chaservo-Servos: Frames, Register, Grenzen, Schreibpläne, Session · rp2350: kst_line.pio · kst_line
    hitec/                Leitung der Hitec-Servos, beide Familien: Frames, Transaktionen, Decoder der Antworten · rp2350: hitec_line.pio · hitec_line
    escwire/              ESC-Einstellungen über die Signalleitung: Protokoll A, Textschnittstelle, Prüfung jedes Frames, Erkennung, Feldtabellen, Sitzung · rp2350: ew_line.pio · ew_line
    hc05/                 AT-Einrichtung eines HC-05-Bluetooth-Moduls: Probe, Scan, Bind, Connect to any; kein Pin-Treiber; nur die Host-Suite
    bleuart/              BLE-Central für den ISSC-Transparent-UART-Dienst: Advertising-Parser, Scan-Liste, Connect, Discovery, Subscribe, Schreiben, Reconnect; kein Pin-Treiber
    i2c_txq/              I2C-Transaktionswarteschlange: früheste Deadline, Timeouts, Leitungsprüfung, Bus-Clear · rp2350: i2c_txq_block auf einem I2C-Block, kein PIO-Programm
    witmotion/            WitMotion-IMU-Frames: Parser, Decoder, Befehlsencoder; kein Pin-Treiber
    dialknob/             Knopfprotokoll des M5Stack Dial: Pakete in beide Richtungen, Drehungs-Tracker, Link-Zustand, Face-Modell; kein Pin-Treiber
    rcnode/               BLE-Pakete, Steuer-Writes, Advertising und 20ms-Fenster der Sensormodule; kein Pin-Treiber
    bleota/               Firmware-Update über BLE: Dienst, Steuer-Writes, Notifications, Chunks, die Geräteseite; kein Pin-Treiber
    prnengine/            Etikettendrucker aus Beschreibungsdateien: Leser der Druckerdatei, Templates, Bildstrom, Job-Maschine, die eingebauten Dateien; kein Pin-Treiber; Panel und Host-Suite
    tps55285/             Register des Buck-Boost-Wandlers TPS55285: Felder, Reset-Werte, Schreibmasken, Skalierung jedes Codes · Target-Registermodell: Bus-Ereignisse hinein, Registerabbild und Änderungsflags heraus · I2C-Adapter für die Ereignisse eines I2C-Target-Blocks; Pin-Treiber auf den beiden I2C-Blöcken des RP2350 (rpbb-Firmware); Host-Suite
    mcp4728/              MCP4728-DAC mit 4 Kanälen, 12 Bit, über I2C: Multi-Write-Bytes, Auslesen der Register, Code-Umrechnung · PIO-I2C-Controller (RP2350) für seinen Bus (rpbb-Firmware); Host-Suite
    supvan/               Druckprotokoll der Supvan-Etikettendrucker der T50-Serie: Frames, Status, Materialdatensatz, Druckpuffer, Datenframes, Job-Maschine, LZMA-Encoder nur mit Literalen; kein Pin-Treiber; Panel und Host-Suite
    printers/             Beschreibungsdateien von Etikettendruckern (.prn), Daten und kein Code: der T50M Pro und die Formatreferenz
  firmware/
    panel/                ESP-IDF-Projekt (ESP32-P4)
    iomcu/                pico-sdk-Projekt (RP2350)
    dial/                 ESP-IDF-Projekt (ESP32-S3): das M5Stack Dial und mit sdkconfig.k518 der Guition JC3636K518C ([Das M5Stack Dial](Dial-de.md))
    c6/                   Konfiguration und Lock-Datei des C6-Funk-Images, gebaut aus esp_hosted ([Der Funk über den ESP32-C6](C6-de.md))
    node/                 ESP-IDF-Projekt (ESP32-C6 und ESP32-S3): die Sensormodule und das Servo Modul, 6 Images ([Die Sensormodule](Nodes-de.md)); main/ hat je einen Ordner: common · board · sensor · screen · servo · servo_ble · servo_screen
    devota/               ESP-IDF-Komponente: die Geräteseite des Updates auf dem Dial und den Modulen
    nodecore/             ESP-IDF-Komponente: der Node-Kern, den die Sensormodule und das Dial teilen ([Der Node-Kern](Nodes-core-de.md)); include/nc_board_*.h hält Pins und Fakten jedes Boards; eine Listendatei je Subsystem: lcd, touch, power, store, ble, role (ohne Quelle)
    rpbb/                 pico-sdk-Projekt (RP2354B): die Firmware des rpbb-Wandlers, zwei Wandler, die als zwei TPS55285 antworten; core/ ist ihr Regelkern mit der Integration (Registerabbildung, Aufsicht auf Core 0, Tick auf Core 1), host-getestet; src/ die Hardwareschicht (PWM, ADC, ADS131M08, Limit-DAC, Core-1-Tick, Watchdog); include/rpbb_pins.h ihre GPIO-Belegung
  test/host/              die Host-Suite, eine Binary je Modul oder Bildschirm
  testbench/              die Messstation: Verdrahtung, Host-Skripte, Decoder, Touch-Injector
  configurator/           Webseite: Teileliste und Verdrahtung eines Prüfstands
  flasher/                Webseite: schreibt Firmware über Web Serial und WebUSB
  viewer/                 Webseite: zeigt Log-Dateien als Grafik
  inlay/                  Webseite: entwirft die Einlage einer Transportbox
    web/shared/             was die Webseiten teilen: Farben, Seitenrahmen, Navigation, Sprache
    web/panel-sim/          Webseite: die Bildschirme des Panels im Browser, in WebAssembly übersetzt
  help/                   die Webhilfe: content/ auf Englisch und Deutsch, site/ ihr Seitenrahmen
  privacy/                eine Seite mit Datenschutzerklärung
  contributions/          Webseite: Modelle von Nutzern; models.json listet sie auf
  hardware/               Designprotokoll der IO-Platine, KiCad-Bibliothek, mechanische Modelle
  third_party/            Lizenztexte und der QR-Code-Generator
```

Module unter `shared/` enthalten die Logik und haben keine
Hardwareabhängigkeit. Ein Modul unter `protocols/` ist ein Interface zu
externer Hardware und so aufgebaut, dass es sich in ein anderes pico-sdk-Projekt
kopieren lässt: sein Kern bindet nur C-Standard-Header ein, sein Ordner
`rp2350/` nur den Kern und das pico-sdk. Der übrige Code mit Hardwarezugriffen
liegt unter `firmware/`. `tools/check_protocols.py` prüft diese Trennung für jedes Modul
([CONTRIBUTING](https://github.com/subtilitas/rcbench/blob/main/CONTRIBUTING.md#where-code-goes)).

### Ebenen

Jedes Modul von `shared/`, `protocols/`, `firmware/` und den Web-Seiten steht auf
einer Ebene. Es bindet nur Header tieferer Ebenen ein, nie der eigenen oder einer
höheren, und nur von den Modulen, die seine Zeile in `tools/layers.txt` nennt.
Die Ebenen `web` sind das TypeScript der Seiten, das kein C-Modul einbindet.
`tools/check_layers.py --check` liest jedes Include und schlägt fehl mit Datei,
Zeile, Regel und dem, was zu tun ist; ebenso bei einem Zyklus, bei einem privaten
Header (`*_int.h`) außerhalb seines Moduls und bei einem Namen in der Liste, den
kein Include braucht. Ein Testzugang (`*_test.h` außerhalb eines `include/`)
deklariert, was die Host-Tests aufrufen und keine Produktdatei. Er ist ebenso privat
für sein Modul, also bindet ihn keine Firmware-Datei ein. Was zwei Module einer Ebene beide brauchen, wandert auf eine
Ebene darunter, oder der Aufrufer übergibt es.

Die `CMakeLists.txt` eines Moduls nennt die Module, die es einbindet, und keine
anderen: `REQUIRES` für ESP-IDF, `target_link_libraries()` für IOmcu und
Host-Suite, oder den Ordner einer Quelle, die sie übersetzt. Ein Modul, das hinter
einem dritten mitkommt, ist ebenfalls genannt, denn das dritte kann es weglassen.
Einen Header unter `include/` lesen die Benutzer des Moduls; was er einbindet,
steht deshalb in `REQUIRES` oder `PUBLIC`. `tools/check_cmake_edges.py --check`
hält die CMake-Dateien an den Includes.

Diese Tabelle schreibt `tools/check_layers.py --update` aus der Liste:

<!-- layers:start -->
| Ebene | Inhalt | Module |
| --- | --- | --- |
| code 11 | Die Images: je eine Firmware | `firmware/panel` · `firmware/iomcu` · `firmware/node` · `firmware/dial` · `firmware/rpbb` · `testbench/touch-injector/rp2350` |
| code 10 | Teile der Firmware, die auf anderen Teilen aufbauen | `firmware/nodecore` · `firmware/panel/components/wifi_access` |
| code 9 | Treiber und Verbindungscode auf einem SDK (Software Development Kit) | `firmware/devota` · `firmware/panel/components/art_flash` · `firmware/panel/components/c6_link` · `firmware/panel/components/can_twai` · `firmware/panel/components/display` · `firmware/panel/components/fw_ota` · `firmware/panel/components/gt911` · `firmware/panel/components/settings_nvs` · `firmware/panel/components/storage` · `firmware/rpbb/core` |
| code 8 | Pins des Panel-Boards; die Regeln des Touch-Injectors | `firmware/panel/components/board` · `testbench/touch-injector/core` |
| code 7 | Die Bildschirme des Panels; die Dateien des LA | `shared/ui` · `shared/la_sr` |
| code 6 | Die Funkverbindungen des Panels: die Funkmodule, der Etikettendrucker | `shared/label` · `shared/node_link` |
| code 5 | Dienste auf dem Modell des Prüfstands | `shared/devupd` · `shared/prnfiles` · `shared/rsn9` · `shared/settings` · `shared/webaccess` |
| code 4 | Ausgänge, Updates, die Einrichtung eines Flugzeugs; die Regeln, die alle Funkmodule teilen | `shared/fwupdate` · `shared/ncore` · `shared/outputs` · `shared/plane` |
| code 3 | Das Modell des Prüfstands, Sensoren, Sicherheit und Kartendateien; die kleinen Bildschirme | `shared/artwork` · `shared/bench` · `shared/can` · `shared/dial` · `shared/files` · `shared/safety` · `shared/sense` |
| code 2 | Verbindung zum IOmcu, Logs, Empfängerbusse und Servoabläufe; das Aussehen | `shared/esc` · `shared/link` · `shared/logfile` · `shared/rxbus` · `shared/servo` · `shared/theme` |
| code 1 | Module, die kein anderes benutzen | `shared/base` · `shared/clock` · `shared/gfx` · `shared/ledstrip` · `shared/mstime` · `shared/scanner` · `shared/text` · `shared/touch` · `shared/vibe` |
| code 0 | Je ein Leitungsformat oder eine Bibliothek | `protocols/*` · `third_party/*` |
| web 4 | Werkzeuge für Build und Größe | `configurator/tools` · `flasher/tools` · `inlay/tools` · `viewer/tools` |
| web 3 | Die Seiten | `configurator/src` · `flasher/src` · `inlay/src` · `viewer/src` |
| web 2 | Zeichnungen der Teile | `configurator/drawings` |
| web 1 | Regeln ohne Seite | `configurator/core` · `viewer/src/reader` |
| web 0 | Gemeinsame Typen und erzeugte Tabellen | `configurator` · `viewer/src/gen` · `web/shared` |
<!-- layers:end -->

### Eine neue C-Datei

Eine neue C-Datei eines Moduls ist ein Eintrag in der `CMakeLists.txt` des Moduls,
in einem Unterordner mit dessen Namen (`plane/plane_art.c`). Panel, IOmcu, Funkmodule
und Host-Suite bauen aus dieser Liste. `tools/module_sources.py` liest sie für die
Coverage, die Renderer und die Quellprüfungen.
`tools/module_sources.py --check` schlägt fehl bei einer C-Datei, die keine Liste
nennt, bei einem Namen ohne Datei und bei einer C-Datei von `shared/`, die keine
Quelle unter `firmware/` erreicht: Was nur die Tests linken, ein Modell oder ein
Simulator, liegt in `test/host`. Eine Datei, die die Renderer nicht
übersetzen sollen, ist ein Eintrag mit Grund in `EXCLUDED` von
`tools/ui_sources.py`; eine Tabelle ohne Funktion ist einer in `DATA_ONLY` von
`tools/coverage.py`. Ein Test ist ein eigener Eintrag in `test/host/CMakeLists.txt`.

Eine C-Datei unter `firmware/node/main`, `firmware/nodecore`, `firmware/devota`
oder `firmware/rpbb/core` gehört zur Coverage-Messung, sobald sie im Baum steht.
Ohne Host-Test ist sie ein Eintrag in `NO_HOST_TEST` von `tools/coverage.py`;
eine Datei dieser Liste, die eine Suite übersetzt, lässt die Prüfung
fehlschlagen.

### Eine Datei in einem Unterordner

`shared/ui` hat seine Dateien in Unterordnern, einen für jeden Bildschirm oder Teil
([Die Ordner von shared/ui](https://github.com/subtilitas/rcbench/blob/main/CONTRIBUTING.md#the-folders-of-sharedui), auf Englisch),
und `firmware/node/main` einen für jeden Teil der Funkmodule
([Die Ordner von `firmware/node/main`](https://github.com/subtilitas/rcbench/blob/main/CONTRIBUTING.md#the-folders-of-firmwarenodemain), auf Englisch).
`shared/bench`, `shared/outputs`, `firmware/iomcu/src` und
`firmware/panel/main` können ebenfalls Unterordner haben. Eine
C-Datei und ihr privater Header (`*_int.h`) liegen nebeneinander im Unterordner,
der Testzugang `plane_screen_test.h` des öffentlichen `plane_screen.h` daneben. Ein öffentlicher
Header von `shared/` liegt im `include/` des Moduls oder in einem gleichnamigen
Unterordner davon. Der Unterordner gehört zum Modul: Komponente, Bibliothek, Ebene
und CMake-Kanten sind die des Moduls. Ein Unterordner eines Moduls von `shared/` mit
Quellen hat einen `@dir`-Block in `tools/doxygen/modules_shared.dox`.

`rcbench_header_dirs()` aus `shared/header_dirs.cmake` liest die Ordner mit einem
Header aus dem Baum, für Panel, IOmcu, Funkmodule und Host-Suite;
`header_dirs()` aus `tools/module_sources.py` liest sie für die Renderer und die
Prüfungen. Ein neuer Header oder Unterordner ist kein Eintrag in einer
CMake-Datei, und ein Include nennt den Header ohne seinen Ordner:
`#include "plane_int.h"`.

Liegen die Dateien eines Ordners in Unterordnern, steht der Ordner in `MOVED` von
`tools/module_sources.py`, mit den Dateien, die in ihm bleiben.
`tools/module_sources.py --check` schlägt dann bei jeder anderen C-Datei und jedem
anderen Header im Ordner selbst fehl. `MOVED` nennt `shared/ui`,
`shared/ui/include` und `firmware/node/main`.
`tools/move_files.py` verschiebt Dateien und die Pfade, die sie nennen
([Moving files](https://github.com/subtilitas/rcbench/blob/main/CONTRIBUTING.md#moving-files), auf Englisch).

### Zwei Verzeichnisse, drei Builds

Jedes Modul unter `shared/` und `protocols/` bringt eine `CMakeLists.txt`
mit, die unter `ESP_PLATFORM` eine IDF-Komponente registriert und sonst eine
statische Bibliothek:

```cmake
if(ESP_PLATFORM)
    idf_component_register(SRCS ${SRCS} INCLUDE_DIRS include)
else()
    add_library(rcbench_gfx STATIC ${SRCS})
    target_include_directories(rcbench_gfx PUBLIC include)
endif()
```

Das Panel setzt `EXTRA_COMPONENT_DIRS` auf `shared/` und auf jedes Modul
unter `protocols/`, das es nennt; IOmcu und Host-Suite holen die
Module, die sie brauchen, per `add_subdirectory()`. Ein Modul mit einem
Ordner `rp2350/` fügt seinen Pin-Treiber nur in einem pico-sdk-Build hinzu,
als INTERFACE-Bibliothek `rcbench_<modul>_rp2350`. Includes sind flach:
`#include "gfx.h"`.

| Modul | panel | iomcu | host |
| --- | :-: | :-: | :-: |
| `gfx` · `theme` · `touch` · `ui` · `settings` · `logfile` · `files` | ja | | ja |
| `link` · `bench` · `outputs` · `servo` · `safety` · `can` · `text` · `mstime` · `base` · `fwupdate` · `rxbus` · `sumd` · `crsf` · `exbus` | ja | ja | ja |
| `artwork` · `esc` · `webaccess` · `clock` | ja | | ja |
| `ppm` · `i2c_txq` | | ja | ja |
| `sense` · `pdmini` · `phase_tap` · `kst` · `hitec` · `dshot` · `passthru` | ja | ja | ja |
| `escwire` · `openyge` · `la` · `rxuart` · `sbus` · `ppmin` · `sport` · `btline` | ja | ja | ja |
| `witmotion` · `la_sr` | ja | | ja |
| `hc05` · `dial` · `ledstrip` · `mcp4728` · `pulse_in` | | | ja |
| `tps55285` · `rsn9` | | ja | ja |
| `ncore` | | | ja |
| `bleuart` · `dialknob` · `vibe` · `rcnode` · `bleota` · `devupd` · `scanner` · `supvan` · `prnengine` · `prnfiles` · `plane` · `label` · `node_link` | ja | | ja |

## Toolchains

| | Version | Hinweise |
| --- | --- | --- |
| ESP-IDF | v6.1 | der ESP32-P4 des Panels ist Chiprevision 3.2, die Espressifs Hinweis AR2026-004 mit v5.5.5, v6.0.1 oder neuer paart; der Build setzt `CONFIG_ESP32P4_SELECTS_REV_LESS_V3=n` und Mindestrevision 3.1. Der TWAI-Code (Two-Wire Automotive Interface) des Panels nutzt den Legacy-Treiber, den v6.1 mit einem `#warning` als veraltet kennzeichnet; `components/can_twai` kompiliert mit `-Wno-cpp`. Der Legacy-Treiber von v6.1 sendet einen CAN-Frame mit DLC (Data Length Code) 0 als DLC 0; v5.5.0 und v5.5.1 senden ihn als DLC 8, und der IOmcu lehnt jeden so gesendeten Link-Read ab. Der SD-Karten-Code (`storage.c`) folgt der Slot-Behandlung des SDMMC-Treibers von v6.1, und v5.5.5 wird nicht gebaut. CI (Continuous Integration) baut v6.1 |
| pico-sdk | 2.0 oder neuer | RP2350-Unterstützung; CI baut 2.3.0 |
| ARM GNU Toolchain | 14.2 | jede `arm-none-eabi`-Version für Cortex-M33 |

`firmware/panel/sdkconfig.defaults` setzt den ESP32-P4 auf Chiprevision 3.1
oder neuer und 400MHz, 32MB Flash, das PSRAM im Gehäuse (PSRAM:
Pseudo-Static Random-Access Memory) auf 200MHz, Code und Konstanten im
Flash statt im PSRAM, die nullinitialisierten Daten, die
`main/psram_bss.lf` nennt, im PSRAM ([Interner RAM](Performance-de.md#interner-ram)),
den Interrupt des DSI-Hosts (DSI: Display Serial Interface), der auch
während einer Flash-Operation läuft (`CONFIG_LCD_DSI_ISR_CACHE_SAFE`), die
Partitionstabelle bei 0xC000, die dem Bootloader ab 0x2000 40.960 Bytes
lässt (er belegt mit Rollback und Log auf INFO 0x6140 Bytes), `-O2` und
die Konsole auf UART0 (UART:
Universal Asynchronous Receiver-Transmitter) mit USB-Serial-JTAG (die
eingebaute serielle und Debug-Bridge des Chips über USB, Universal Serial
Bus) als Zweitkonsole. Verwende diese Datei als Ausgangspunkt, nicht `menuconfig`.

ESP-IDF liest `sdkconfig.defaults` nur, wenn es `sdkconfig` erzeugt. Ein zuvor gebauter
Quellbaum enthält bereits `firmware/panel/sdkconfig`; diese Datei hat Vorrang.
Lösche sie nach einer Änderung der Defaults, sonst hat die
Änderung keine Wirkung auf das Image.

## Verdrahtung des Drehknopfs

Der Drehknopf ist ein magnetischer Winkelsensor MT6701 an einem eigenen
I2C-Bus (I2C: Inter-Integrated Circuit), dem zweiten I2C-Controller des
ESP32-P4, auf zwei freien Header-Pins der 7-Zoll-ESP32-P4-Displayplatine:
`BOARD_KNOB_PIN_SDA` und `BOARD_KNOB_PIN_SCL` in
`firmware/panel/components/board/include/board_pins.h`: GPIO30 (SDA) und
GPIO31 (SCL), die Pins IO30 und IO31 des 12-poligen Headers P3 (3V3, GND, IO2
bis IO5, IO28 bis IO31, IO34, IO36). Der Sensor nimmt 3,3V und GND vom
selben Header. Das Panel schaltet die internen Pull-ups des ESP32-P4 ein; ob
sie allein für 400kHz auf den Leitungen des Knopfs ausreichen, ist nicht gemessen.
Verwende bei einem Sensor ohne eigene Pull-ups daher Widerstände von 4,7kΩ nach 3,3V,
wie in der I2C-Schaltung des Datenblatts.

Der Sensor muss in seinem I2C/SSI-Modus sein (SSI: Synchronous Serial
Interface), MODE high. MODE low wählt die ABZ-Encoderausgänge, und der Sensor
antwortet dann nicht über I2C. Eine EEPROM-Einstellung (EEPROM: Electrically
Erasable Programmable Read-Only Memory) ist nicht nötig. Pins des MT6701CT im
SOP-8-Gehäuse, aus dem
[Datenblatt MagnTek MT6701, Version 1.9](https://atta.szlcsc.com/upload/public/pdf/source/20260616/FEB700C1922508565884FF0A90656B50.pdf)
(2024-05), Abschnitt 1 und Abbildung 17:

| MT6701-Pin | Anschluss an |
| --- | --- |
| 1 VDD | 3,3V vom Header. Die Versorgung des Datenblatts ist 3,3 bis 5,0V |
| 2 MODE | VDD. Ein interner Pull-up von 200kΩ hält einen offenen Pin high; Abbildung 17 legt ihn an VDD. Nie GND |
| 3 OUT | nicht angeschlossen; das Panel liest den Winkel über I2C |
| 4 GND | GND |
| 5 PUSH | nicht angeschlossen |
| 6A/SDA | SDA |
| 7B/SCL | SCL |
| 8 Z/CSN | VDD, wie Abbildung 17 |

Ein Breakout führt weniger Pins heraus. Prüfe, ob MODE an VDD liegt
(über einen Pin, eine Brücke oder einen Pull-up) und ob sein Versorgungspin 3,3V
verträgt. Die I2C-Schaltung des Datenblatts hat Pull-ups von 4,7kΩ an SDA und
SCL nach VDD; die eigenen Pull-ups eines Breakouts gehen an dessen VDD, hier
3,3V.

- Adresse: 0x06, die Voreinstellung des Datenblatts. Das Panel liest nur
  0x06. Eine EEPROM-Programmierung kann die Adresse auf 0x46 legen (Version
  1.9; Version 0.1 des Datenblatts nennt 0x26); ein so umgestellter Sensor
  wird nicht gelesen.
- Kein anderer Teil der Platine nutzt diesen Bus. Das Panel lehnt eine Adresse
  aus der Tabelle in `shared/bench/include/panel_i2c.h` ab: 0x00 bis 0x03
  und 0x78 bis 0x7F, die die I2C-Spezifikation reserviert, sowie 0x14 und
  0x5D, die beiden Adressen des Touch-Controllers GT911 am Touch-Bus. 0x06 liegt außerhalb. Es ist
  einer der Hs-Mode-Mastercodes (Hs: High-Speed) der Spezifikation, 0x04
  bis 0x07, die kein Gerät an diesem Bus benutzt.
- Bustakt: 400kHz. Das Datenblatt erlaubt eine SCL-Periode (SCL: Serial
  Clock) ab 1us und Anstiegs- und Abfallzeiten von höchstens 150ns. Die
  Anstiegszeit am Anschluss ist nicht gemessen.
- Der Magnet ist eine diametral magnetisierte Scheibe, mittig über dem Chip.
- Die I2C-Register tragen keinen Feldstatus: Die Bits für zu schwaches und
  zu starkes Feld stehen nur im SSI-Rahmen. Ein Sensor ohne Magnet darüber
  antwortet trotzdem mit einem Winkel, und das Panel nimmt ihn als Messwert.
- Jede Abfrage liest 0x03, 0x04 und noch einmal 0x03 und verwirft eine
  Abfrage, deren zwei 0x03-Bytes sich unterscheiden. Ein High-Byte, das sich
  dazwischen ändert und wieder zurückändert, wird angenommen; ein Schritt von
  bis zu 64 Zählern (0,52% des Wegs bei 270deg) an einem Reglerende bleibt
  also möglich; wie oft, ist nicht gemessen.
- Drehrichtung: Beim MT6701CT-STD mit DIR (Register 0x29 Bit 1, im EEPROM)
  auf seinem Standard 0 steigt der Winkel gegen den Uhrzeigersinn, von der
  Chipoberseite gesehen. Das Panel zählt umgekehrt, also erhöht mit dem
  Magneten über der Chipoberseite eine Drehung im Uhrzeigersinn den
  Throttle. Ein MT6701CT-STV, dessen Winkel im Uhrzeigersinn steigt, ein
  Teil mit DIR = 1 oder ein von unten gesehen montierter Sensor dreht den
  Knopf andersherum.

Der Knopf ist deaktiviert, bis du unter SETUP, PANEL die Einstellung `Drehknopf` einschaltest.
[Bildschirme](Screens-setup-de.md#panel-der-drehknopf) beschreibt seine Funktion.

## Verdrahtung des QR-Scanners

Der QR-Scanner ist ein GM861S-Modul an UART1 (UART: universal asynchronous
receiver-transmitter) des ESP32-P4, auf zwei freien Pins des 12-poligen
Headers P3: `BOARD_SCAN_PIN_TX` GPIO4 und `BOARD_SCAN_PIN_RX` GPIO5 in
`firmware/panel/components/board/include/board_pins.h`, mit 9600 Baud 8N1
(8 Datenbits, keine Parität, 1 Stoppbit). Der 6-polige Stecker des Moduls
geht so an P3 und an den Header H8:

| GM861S-Pin | Signal | Panel |
|---|---|---|
| 1 | D+ | offen |
| 2 | D- | offen |
| 3 | GND | H8 Pin 2, GND (eigener 4-poliger Stecker) |
| 4 | RXD | P3 IO4 (das Panel sendet) |
| 5 | TXD | P3 IO5 (das Panel empfängt) |
| 6 | VCC 3,3V | P3 3V3, höchstens 70mA |

- Kabel: höchstens 30cm. Beide Seiten arbeiten mit 3,3V; kein Pegelwandler.
- P3 hat einen GND-Pin; ihn belegt die Leitung des Not-Aus. Der GND-Draht
  des Scanners geht mit einem eigenen 4-poligen Stecker (Raster 2,0mm) an
  Pin 2 von H8. Im Schaltplan der Platine von Waveshare (2025-09-25)
  liegen Pin 2 von H8 und seine Befestigungspads am GND-Netz, Pin 1 ist
  VCC und Pin 3 ist GPIO37.
- Das Modul sitzt innen in der Wand des Not-Aus, sein Fenster zeigt nach
  außen: ein rundes Loch von 19,2mm bei x -14,0mm, z 16,6mm im
  Rahmen des Bench (`hardware/mechanical/models/casing/rcbench_case_body.step`).
  Der Flansch liegt an der Innenseite der Wand, das Fenster 1,2mm hinter
  der Außenseite, und 2 Klammern am Boden rasten über den hinteren Rand des
  Gehäuses. Die Leitung bleibt im Gehäuse: 70mm zu P3, 130mm zu H8
  (`parts/gm861s_lead.step`).
- Zum Lesen das Etikett des Servos vor das Fenster halten. Das Handbuch
  des Herstellers nennt 5cm bis 30cm; der kleinste Abstand, der liest, ist
  auf 5cm vor dem Fenster geschätzt, nicht gemessen.
- IO34 und IO36 von P3 sind Strapping-Pins und bleiben frei. IO2 und IO3
  sind das andere freie Paar. Header H8 ist UART0, die Konsole: seine
  UART-Pins (1, 3 und 4) bleiben frei; sein GND-Pin führt die Masse des
  Scanners.
- Mit SETUP, SENSORS, Scanner AUS ist UART1 nicht installiert und IO4 und
  IO5 sind Eingänge ohne Pull. EIN installiert UART1 mit dem Pull-down an
  IO5: Ein Pin ohne Modul liest low (NICHT VERBUNDEN), ein Modul, das high
  ruht, wird erkannt. Der Task `scan` (Kern 0, Priorität 2, alle 20ms)
  findet die Baudrate des Moduls, setzt die Zonen, die der Bench braucht,
  und speichert sie im Modul (`shared/scanner/include/gm861.h`).
- Die Last auf der 3V3-Schiene bei eingeschaltetem Licht des Moduls ist
  nicht gemessen.

## Der Header des Touch-Busses

Der Touch-Bus ist `I2C_NUM_0` mit `BOARD_I2C_PIN_SDA` GPIO7 und
`BOARD_I2C_PIN_SCL` GPIO8 bei `BOARD_I2C_FREQ_HZ` 400.000Hz
(`firmware/panel/components/board/include/board_pins.h`). Auf dem
7-Zoll-Display-Board mit ESP32-P4 (Schaltplan vom 2025-09-25) erreicht er den
Touch-Controller GT911 (0x5D), den Audio-Codec ES8311, den Audio-ADC ES7210,
den Kameraanschluss und einen 4-poligen I2C-Header. Der Header führt SDA
(GPIO7) und SCL (GPIO8) dieses Busses. Der Siebdruck
ordnet seine vier Pins VCC, GND, SDA, SCL (Foto der Platine vom Projektinhaber,
2026-10-22). Ein Jumper neben dem Pin VCC wählt 5V oder 3V3 dafür; seine
Werksstellung ist nicht bekannt. Prüfe den Jumper vor dem ersten Anschluss mit einem
Multimeter. Ob der Bus
auf der Platine Pull-ups hat, ist nicht gemessen. Der Touch-Injector
(`testbench/touch-injector/README.md`) und die Analyser-Leitungen aus
`testbench/WIRING.md` schließen hier an. Der Knopf liegt nicht an diesem Header: Er hat einen eigenen Bus
([Verdrahtung des Drehknopfs](#verdrahtung-des-drehknopfs)).

## Die Uhr des Panels

Die 7-Zoll-Anzeigeplatine mit ESP32-P4 (Waveshare
ESP32-P4-WIFI6-Touch-LCD-7B, Schaltplan vom 2025-09-25) trägt keinen
RTC-Chip (Real-Time Clock). Ihr I2C-Bus (GPIO7, GPIO8) erreicht den
Touch-Controller GT911 (0x5D), den Audio-Codec ES8311, den Audio-ADC ES7210
(Analog-Digital-Wandler), den Kameraanschluss und den 4-poligen I2C-Stecker;
keiner davon führt eine Uhr. Waveshares Board
Support Package 3.0.1 und seine Demo-Firmware (Commit 9fcd49a8 vom
2026-08-21) haben keinen RTC-Treiber; die Demo stellt ihre Uhr über SNTP
(Simple Network Time Protocol). Die Platine enthält folgende Bauteile für die Uhr des ESP32-P4:

| Teil | Was es ist | Nutzung im Panel |
| --- | --- | --- |
| Y3 | Quarz 32,768kHz, 2,0 x 1,2mm, 22pF nach GND auf jeder Seite, 10MΩ parallel, an GPIO0 (XTAL_32K_N) und GPIO1 (XTAL_32K_P) | genutzt: Der RTC-Timer zählt ihn (`CONFIG_RTC_CLK_SRC_EXT_CRYS` in `firmware/panel/sdkconfig.defaults`); ein Quarz, der nicht anschwingt, lässt ihn auf dem internen RC-Oszillator |
| BAT1 | Knopfzellenhalter CR1220, "RTC BAT", an VDD_BAT des ESP32-P4 (Pin 102); 3V3 lädt ihn über D1 (B5819WS) ohne Vorwiderstand; C41 1uF | nicht genutzt. Waveshare: nur wiederaufladbare Zellen mit 3 bis 3,3V. Ob eine Platine mit Zelle kommt, ist nicht bekannt |

Der ESP32-P4 kann seinen RTC-Timer an VDD_BAT weiterlaufen lassen, aber nur
aus dem Deep Sleep: Espressifs Anleitung zur Batteriepufferung des ESP32-P4
(esp-iot-solution, "ESP32-P4 Battery Backup Solution") schaltet die
Low-Power-Domäne in der Schlafkonfiguration auf VBAT, nennt das ein
Testschema und ändert dafür ESP-IDF. Das Panel verliert seinen Strom ohne
Vorwarnung, über das Link-Kabel oder den Schalter, und geht nie in den Deep
Sleep. Eine Zelle in BAT1 erhält deshalb die Uhrzeit des Panels nicht.

Was das Panel stattdessen tut
([Bildschirme](Screens-setup-de.md#panel-zeitzone-und-uhr)):

- Ein Einschalten startet die Systemzeit bei 1970-01-01 00:00:00 UTC. Ein
  Software-Neustart behält sie: ESP-IDF hält die Zeit im RTC-Timer und in
  zwei seiner Speicherregister, die nur ein Einschalten zurücksetzt
  (`CONFIG_LIBC_TIME_SYSCALL_USE_RTC_HRT`, die Vorgabe).
- Die Uhr ist so gut wie der langsame Takt des RTC-Timers. Mit dem Quarz Y3
  (32,768kHz) beträgt die Abweichung höchstens etwa 30ppm, gemessen über
  65min. Auf dem internen RC-Oszillator, der Rückfallebene, ist sie kein
  fester Wert: 584ppm über 2h04min in einem Lauf, unter 15ppm über 1h51min
  in einem anderen. Die Abweichung summiert sich nur über einen
  Hardware-Reset; ein Software-Neustart (`esp_restart`) setzt die Uhr bei
  der nächsten Verbindung wieder auf die NTP-Zeit.
- Jede Verbindung mit dem Heimnetz fragt `pool.ntp.org` einmal
  (`components/wifi_access/wifi_ntp.c`, `shared/clock/wall_clock.c`). Die
  zufällige Startverzögerung von lwIP ist aus
  (`CONFIG_LWIP_SNTP_STARTUP_DELAY=n`), also geht die Anfrage mit der
  Verbindung hinaus.
- FatFs stempelt Dateien aus `time()` über `localtime_r()` (ESP-IDF
  `components/fatfs/diskio/diskio.c`, `get_fattime()`), also gilt SETUP >
  PANEL, `Zeitzone` für die Zeitstempel. Ein Jahr vor 1980 wird als 1980
  gestempelt. FAT kennt keine Zone: Ein Zeitstempel ist die Ortszeit beim
  Schreiben, und ein späterer Wechsel der Zone verschiebt ihn nicht.
- Endet die Netzwerksitzung während einer laufenden Anfrage, bleibt das Funkteil
  für diese Anfrage eingeschaltet, höchstens 30000ms ab der Anfrage (`wall_ntp_holds()`,
  `wa_lingers()` in `shared/webaccess/wa_session.c`).
- Der SNTP-Client läuft in der lwIP-Task auf Kern 0. Die Wi-Fi-Worker-Task
  bearbeitet die Anfrage weiter. Die Steuer-Task auf Kern 1, die für STOP
  und den Heartbeat zuständig ist, liest keine Uhrzeit und wartet auf keinen
  dieser Vorgänge.

### Der langsame RTC-Takt

Der RTC-Timer zählt den Quarz Y3 mit 32,768kHz an GPIO0 und GPIO1. Keine
andere Funktion der Panel-Firmware nutzt diese beiden Pins. ESP-IDF v6.1
startet den Quarz und fällt auf den internen RC-Oszillator (136kHz
nominal) zurück, wenn er nicht anschwingt:

1. Der Bootloader schaltet den Quarz früh ein, damit er anschwingt,
   während die Anwendung lädt
   (`components/bootloader_support/src/bootloader_clock_init.c`, Zeilen 75
   bis 84). Auf dem ESP32-P4 tun die Bootstrap-Zyklen
   (`CONFIG_ESP_SYSTEM_RTC_EXT_XTAL_BOOTSTRAP_CYCLES`) nichts:
   `rtc_clk_32k_bootstrap()` schaltet nur den Quarz ein
   (`components/esp_hw_support/port/esp32p4/rtc_clk.c`, Zeilen 44 bis 50).
2. Der Start der Anwendung zählt 3000 Takte des Quarzes gegen den
   Hauptquarz mit 40MHz (`CONFIG_RTC_CLK_CAL_CYCLES=3000`), etwa 92ms.
   Eine Zählung, die in die Zeitgrenze läuft oder mehr als 0,05% von
   32,768kHz abweicht, gibt 0 zurück
   (`components/esp_hw_support/port/esp32p4/rtc_time.c`, Zeilen 177 bis
   195).
3. Eine Zählung mit 0 wird wiederholt, 4 Versuche insgesamt. Nach dem
   vierten schreibt ESP-IDF `clk: 32 kHz clock not found, switching to
   internal 150 kHz oscillator`, schaltet den Quarz ab und läuft auf dem
   RC (`components/esp_system/port/soc/esp32p4/clk.c`,
   `select_rtc_slow_clk()`, Zeilen 127 und 143 bis 152). Das Panel startet
   auf dem RC. Die Meldung von ESP-IDF sagt 150kHz; der RC des ESP32-P4
   hat nominal 136kHz.
4. `CONFIG_RTC_CLK_CAL_CYCLES` bleibt über 0: Bei 0 entfällt die Zählung,
   und der Quarz wird ungeprüft gewählt (`clk.c`, Zeile 143).

Bei jedem Start nennt die Konsole den langsamen Takt und seine kalibrierte
Frequenz (`log_clock_at_start()`, `firmware/panel/main/panel_settings.c`):

```text
I (...) clock: rtc slow clock 32k crystal, 32768.012Hz calibrated
W (...) clock: rtc slow clock internal RC, 136012.345Hz calibrated: the 32k crystal did not start
```

Geschätzte Startzeiten, aus den Taktzahlen im Quelltext berechnet, nicht gemessen:

| Langsamer Takt | Zählungen beim Start | Zeit |
| --- | --- | --- |
| Interner RC, `CONFIG_RTC_CLK_SRC_INT_RC` | 1024 Takte bei 136kHz | etwa 8ms |
| Quarz, der den ersten Versuch besteht | 3000 Takte bei 32,768kHz, zweimal | etwa 183ms |
| Quarz ohne Takt | 4 Versuche bis zur Zeitgrenze, dann 3000 Takte des RC | etwa 1,25s, wenn die Zeitgrenze von 3000 x 4096 Zählschritten in Takten zu 40MHz zählt; die Quellen von ESP-IDF nennen die Einheit nicht |

Ein Update vom Panel aus schreibt einen Anwendungsplatz und lässt den
Bootloader, wie er geflasht wurde. Ein Bootloader, der vor dieser
Einstellung gebaut ist, schaltet den Quarz nicht früh ein; der Start der
Anwendung schaltet ihn ein und zählt sofort. Ob ein Quarz dann innerhalb
der 4 Versuche besteht, ist nicht gemessen. Ein Flashen des ganzen Images
über USB schreibt auch den Bootloader.

Aktuelle Einschränkung: Ein Quarz, der nach dem Start stehen bleibt, wird
nicht erkannt. ESP-IDF v6.1 bietet auf dem ESP32-P4 keinen
XTAL32K-Watchdog. Die Systemzeit läuft über den Hauptquarz weiter (esp_timer),
während der RTC-Timer stehen bleibt. Der nächste Software-Neustart stellt die Uhr um
die dabei verlorene Zeit zurück.

## Befehle

`./rc` ist der eine Befehl für die tägliche Arbeit; `python rc` und `tools/rc` sind dasselbe:

```bash
./rc setup                          # die Werkzeuge, die hier fehlen, mit dem Weg zu ihnen; --install holt einige
./rc build iomcu iomcu-rbmod panel  # Images, wie CI sie baut; das Panel enthält die IOmcu-Images aus dem Baum
./rc test arming                    # die Tests der Host-Suite und der Werkzeuge, deren Name passt; ohne Muster alle
./rc check --fast                   # die Prüfungen von CI für jede Änderung
./rc check                          # dazu die Host-Suite; bei C-Code auch Sanitizer, Analyse und 3 Images
./rc check --changed                # jeder CI-Job, den die Änderung betrifft, auch Webseiten und alle Images
./rc render overview --de           # einen Bildschirm nach docs/img/de/ zeichnen; ohne --de Englisch nach docs/img/
./rc size                           # die gebauten Images und Seiten gegen ihre Größengrenzen halten
./rc release --check                # tools/release.py mit den Wörtern dahinter
./rc list                           # Images, Prüfungen und Werkzeuge
./rc help                           # diese Liste; ./rc help check die Optionen eines Befehls
```

Er braucht Python 3.11 oder neuer und läuft unter Linux und in Git Bash unter
Windows. Unter Windows startet er `idf.py` in `cmd.exe`, weil ESP-IDF die Shell
von Git Bash nicht unterstützt. Die Builds der Images und der Host-Suite sind
unter Linux gemessen; unter Windows sind sie nicht gemessen. `rc` liest die
Images, ihre Optionen und die Prüfungen aus den Dateien in `.github/workflows/`.
`tools/checks.toml` ergänzt, was dort nicht steht: die Pfade, die ein Job
betrifft, was er braucht, seine Dauer und den Grund, wenn `rc` ihn CI überlässt.
ESP-IDF nimmt er aus `IDF_PATH` oder aus
`~/esp/`, das pico-sdk aus `PICO_SDK_PATH`. Das Image `panel` liegt in
`firmware/panel/build/`, jedes andere in einem eigenen Ordner (`rc list images`),
jedes mit eigener `sdkconfig`, die `rc` neu erzeugt, wenn `sdkconfig.defaults`
neuer ist.

`rc check --changed` vergleicht den Baum mit `--base` (`origin/main`). Zuerst
laufen die Doxygen-Prüfung gegen diese Basis und cppcheck über die geänderten
C-Dateien, die der Tests eingeschlossen. Es folgen die Prüfungen für jede
Änderung, bis zu 8 zugleich. Ein Fehler bis hierher beendet den Lauf. Danach
kommen die Jobs, die die Änderung betrifft, vom kürzesten zum längsten. Ein Job,
der auf dem Runner von CI 5min oder länger dauert, sagt das vor seinem Start. Die
Images entstehen in einem Ordner des Laufs, und das Panel enthält die vorher
gebauten IOmcu-Images. Der Lauf einer Webseite nutzt ihren Ordner im Baum:
`npm ci` läuft dort, wenn `package-lock.json` neuer ist als `node_modules/`. Das
Ende der Ausgabe nennt, was nicht lief und warum.

`rc setup --install` zeigt jeden Befehl, bevor er läuft, und ruft weder `sudo`
noch `winget` auf. Es holt die Python-Pakete, Doxygen und cppcheck (Linux), das
pico-sdk und Chromium für Playwright. Was kein Python-Paket ist, kommt nach
`~/.local/share/rcbench-tools` oder in den Ordner, den `RC_TOOLS` nennt; Chromium
kommt in den Ordner, den Playwright nutzt.

Die Befehle darunter sind die einzelnen Schritte:

```bash
# Host-Suite
cmake -S test/host -B test/host/build -DCMAKE_BUILD_TYPE=Debug
cmake --build test/host/build
ctest --test-dir test/host/build --output-on-failure
# Mit ESP-IDF v6.1 in IDF_PATH kommen zwei Suites auf dem FatFs-Quelltext von ESP-IDF
# dazu, der Strom nach jedem Schreibzugriff weg: plane_store_fat, UMBENENNEN und LÖSCHEN
# von MODELL, und storage_mkfs_fat, das Formatieren der Karte. CMake sagt, wenn sie
# fehlen. Der CI-Job der Host-Suite hat kein ESP-IDF; panel.yml führt die beiden neben
# dem Standard-Image des Panels aus.

# Browser-Test des Dateimanagers der Wi-Fi-Seite (Der Browser-Test des
# Dateimanagers)
cmake --build test/host/build --target wa_page_dump
(cd test/web && npm ci && npx playwright install chromium \
  && WA_PAGE_DUMP=../host/build/wa_page_dump npm run e2e)

# Panel
. $IDF_PATH/export.sh
idf.py -C firmware/panel set-target esp32p4
idf.py -C firmware/panel build
idf.py -C firmware/panel -p /dev/ttyACM0 flash monitor    # COMx unter Windows

# Panel mit den Farbbalken des DSI-Hosts für 3s beim Start, für einen
# ersten Blick auf eine Platine
idf.py -C firmware/panel -B firmware/panel/build-bars -D RCBENCH_DISPLAY_BARS=ON build

# Panel mit den IOmcu-Images, die es über CAN anbietet, dem des Moduls und
# dem des rbmod-Carriers; baue zuerst beide IOmcu-Images
idf.py -C firmware/panel -D RCBENCH_IOMCU_BIN=$PWD/firmware/iomcu/build/rcbench-iomcu.bin \
    -D RCBENCH_IOMCU_RBMOD_BIN=$PWD/firmware/iomcu/build-rbmod/rcbench-iomcu-rbmod.bin build

# die Images der Bluetooth-Geräte, die ein Panel über Bluetooth LE sendet, das
# des Dial und die von fünf Modul-Builds (Leistung, Auswuchten, Anzeige,
# rundes Modul 1.85, 1.69-Modul), geprüft und so benannt wie im Release, für
# BENCH/UPDATES der SD-Karte (Bildschirme: Geräte-Images)
python3 tools/c6_image.py device dial firmware/dial/build/rcbench-dial.bin
python3 tools/c6_image.py device node-pwr firmware/node/build-pwr/rcbench-node.bin
python3 tools/c6_image.py device node-bal firmware/node/build-bal/rcbench-node.bin
python3 tools/c6_image.py device node-display firmware/node/build-display/rcbench-node.bin
python3 tools/c6_image.py device node-ws185 firmware/node/build-ws185/rcbench-node.bin
python3 tools/c6_image.py device node-ws169 firmware/node/build-ws169/rcbench-node.bin
v=$(python3 tools/release.py version)   # die Version des Baums, shared/link/include/rcbench_version.h
cp firmware/dial/build/rcbench-dial.bin /media/sdcard/BENCH/UPDATES/rcbench-dial-$v.bin
cp firmware/node/build-pwr/rcbench-node.bin /media/sdcard/BENCH/UPDATES/rcbench-node-pwr-$v.bin
cp firmware/node/build-bal/rcbench-node.bin /media/sdcard/BENCH/UPDATES/rcbench-node-bal-$v.bin
cp firmware/node/build-display/rcbench-node.bin /media/sdcard/BENCH/UPDATES/rcbench-node-display-$v.bin
cp firmware/node/build-ws185/rcbench-node.bin /media/sdcard/BENCH/UPDATES/rcbench-node-ws185-$v.bin
cp firmware/node/build-ws169/rcbench-node.bin /media/sdcard/BENCH/UPDATES/rcbench-node-ws169-$v.bin

# die Modul-Images, je ein Build-Ordner (Die Sensormodule, Bauen und
# Flashen); Board und Image kommen aus den sdkconfig-Dateien in
# SDKCONFIG_DEFAULTS, der Chip aus IDF_TARGET (ESP32-C6, wo keiner gesetzt ist)
cd firmware/node
idf.py -B build-pwr -D SDKCONFIG=build-pwr/sdkconfig build
idf.py -B build-bal -D SDKCONFIG=build-bal/sdkconfig \
  -D SDKCONFIG_DEFAULTS="sdkconfig.defaults;sdkconfig.balance" build
idf.py -B build-display -D SDKCONFIG=build-display/sdkconfig \
  -D IDF_TARGET=esp32s3 \
  -D SDKCONFIG_DEFAULTS="sdkconfig.defaults;sdkconfig.s3_es3c28p" build
idf.py -B build-srv -D SDKCONFIG=build-srv/sdkconfig \
  -D IDF_TARGET=esp32s3 \
  -D SDKCONFIG_DEFAULTS="sdkconfig.defaults;sdkconfig.s3_es3c28p;sdkconfig.servo" build
idf.py -B build-ws185 -D SDKCONFIG=build-ws185/sdkconfig \
  -D IDF_TARGET=esp32s3 \
  -D SDKCONFIG_DEFAULTS="sdkconfig.defaults;sdkconfig.ws185" build
idf.py -B build-ws169 -D SDKCONFIG=build-ws169/sdkconfig \
  -D IDF_TARGET=esp32s3 \
  -D SDKCONFIG_DEFAULTS="sdkconfig.defaults;sdkconfig.ws169" build
cd ../..

# Panel ohne Touch-Injector: jeder Panel-Build, auch der eines Releases,
# sucht beim Start einmal einen Touch-Injector an 0x14 neben dem Glas
# (testbench/touch-injector); RCBENCH_TOUCH_INJECTOR=OFF lässt diesen Code
# weg. Die Option steht standardmäßig auf ON
idf.py -C firmware/panel -B firmware/panel/build-noinject -D RCBENCH_TOUCH_INJECTOR=OFF build

# Panel ohne die Frame-, Stack- und Heap-Zeilen der Konsole (Performance-de.md,
# Auf dem Board); die Option RCBENCH_PERF_LOG steht standardmäßig auf ON,
# und der Release-Workflow baut mit OFF; für das Image eines Releases mit
# den Zeilen ohne das Flag bauen
idf.py -C firmware/panel -B firmware/panel/build-noperf -D RCBENCH_PERF_LOG=OFF build

# Panel als ein Image bei Offset 0 (der Bootloader des ESP32-P4 liegt darin
# bei 0x2000); es löscht die Einstellungen im NVS: das Image füllt
# 0xD000 bis 0x12FFF (NVS, 24.576 Bytes) mit 0xFF. `idf.py flash` schreibt
# nur 0x2000, 0xC000, 0x14000 und 0x20000 und behält NVS.
idf.py -C firmware/panel merge-bin -o rcbench-panel-merged.bin
esptool.py -p /dev/ttyACM0 write_flash 0x0 \
    firmware/panel/build/rcbench-panel-merged.bin

# IOmcu
export PICO_SDK_PATH=/path/to/pico-sdk
cmake -S firmware/iomcu -B firmware/iomcu/build
cmake --build firmware/iomcu/build

# IOmcu für den rbmod-Carrier: Dateien rcbench-iomcu-rbmod.*
cmake -S firmware/iomcu -B firmware/iomcu/build-rbmod -DIOMCU_BOARD=rbmod
cmake --build firmware/iomcu/build-rbmod

# IOmcu für das Servo Modul(9x) (RP2354B, 2MB Flash): Dateien rcbench-iomcu-rsn9.*
cmake -S firmware/iomcu -B firmware/iomcu/build-rsn9 -DIOMCU_BOARD=rsn9
cmake --build firmware/iomcu/build-rsn9

# IOmcu, Debug-Build, der die 1-ms-Samples von INA3221 CH1 ausgibt
cmake -S firmware/iomcu -B firmware/iomcu/build-trace -DSENSE_TRACE=ON
cmake --build firmware/iomcu/build-trace

# IOmcu, Prüfstands-Build, der Link-Pages von der USB-Konsole liest und
# schreibt (Die Prüfstandskonsole, BenchConsole-de.md); nicht mit SENSE_TRACE
cmake -S firmware/iomcu -B firmware/iomcu/build-console -DIOMCU_CONSOLE=ON
cmake --build firmware/iomcu/build-console

# rpbb-Wandler-Firmware: rcbench-rpbb.uf2; Konsole auf UART0, 115200 Baud
cmake -S firmware/rpbb -B firmware/rpbb/build
cmake --build firmware/rpbb/build
```

Der IOmcu-Build erzeugt drei UF2-Dateien (USB Flashing Format):

| Datei | Enthält | Für |
| --- | --- | --- |
| `rcbench-iomcu-install.uf2` | die Partitionstabelle bei 0x0 und das Image in Slot A | ein Modul ohne die Tabelle: das eine USB-Laden aus [Erster Lauf](FirstRun-de.md#die-partitionstabelle-des-iomcu) |
| `rcbench-iomcu.uf2` | nur das Image | ein Modul mit der Tabelle; das Boot-ROM schreibt es in den Slot, der nicht läuft |
| `rcbench-iomcu-pt.uf2` | nur die Partitionstabelle | `picotool` |

Kopiere eine davon auf das Massenspeicherlaufwerk des Moduls, während du das
Modul in BOOTSEL hältst. `rcbench-iomcu.bin` ist das Image, das das
Panel mitbringt: die Build-Option `RCBENCH_IOMCU_BIN` des Panels nimmt seinen
Pfad, und das Panel bietet es dann über CAN an
([Link](Link-de.md#firmware-update-über-den-link)). Ein Panel ohne die Option
bietet kein IOmcu-Update an.

`IOMCU_BOARD` wählt das Board, für das das Image gebaut wird: `rp2350_can`
(Standard), das von Hand verdrahtete Modul, oder `rbmod`, der Carrier mit
verlöteten Pins ([Link: Boards mit verlöteten
Pins](Link-de.md#boards-mit-verlöteten-pins)). Die Dateien des Carriers
heißen `rcbench-iomcu-rbmod-install.uf2`, `rcbench-iomcu-rbmod.uf2`,
`rcbench-iomcu-rbmod-pt.uf2`, `rcbench-iomcu-rbmod.bin` und
`rcbench-iomcu-rbmod.elf`. Die Panel-Option `RCBENCH_IOMCU_RBMOD_BIN` nimmt
die `.bin` des Carriers. Das Panel bietet jedem IOmcu das Image für das von ihm gemeldete Board
an. Enthält das Panel kein Image für dieses Board, bietet es kein Update an.

`IOMCU_BOARD=rsn9` baut Board 4, den RP2354B des Servo Modul(9x)
([Link: Das Servo Modul(9x)](Link-de.md#das-servo-modul9x)). Er nimmt einen
eigenen Board-Header, `firmware/iomcu/boards/rcbench_rsn9.h` (2MB Flash im
Gehäuse, kein PSRAM), und `firmware/iomcu/partitions-rsn9.json`: die Slots
A und B mit je 1012KiB und den 8KiB-Speicher, innerhalb der 2MB. Seine
Dateien heißen `rcbench-iomcu-rsn9-install.uf2`, `rcbench-iomcu-rsn9.uf2`,
`rcbench-iomcu-rsn9-pt.uf2`, `rcbench-iomcu-rsn9.bin` und
`rcbench-iomcu-rsn9.elf`. Für ihn wird kein Logikanalysator-Image gebaut.
Ein Release trägt die fünf Dateien als `rcbench-iomcu-rsn9-vX.Y.Z.zip`,
signiert wie die anderen, und der Web-Flasher schreibt sein
Installations-Image ([flasher/README.md](../flasher/README.md)). Mit
`-DIOMCU_CONSOLE=ON` heißen die Dateien `rcbench-iomcu-rsn9-console.*`, und
ein Release trägt sie als `rcbench-iomcu-rsn9-console-vX.Y.Z.zip`
([Die Prüfstandskonsole](BenchConsole-de.md#die-inbetriebnahme-des-servo-modul9x)).

`PICO_BOARD` steht standardmäßig auf `pimoroni_pico_plus2_rp2350`. Das für die
Inbetriebnahme verwendete Modul ist ein Waveshare RP2350-CAN (RP2350A, 4MB
Flash), für das das SDK (Software Development Kit) keine Board-Datei hat; der
Standardwert erzeugt ein darauf lauffähiges Image. Überschreibe ihn bei Bedarf mit `-DPICO_BOARD=`. Das
IO-Board braucht den RP2350B: der Entwurf seiner Pinbelegung nutzt 44 und 32 von 48 GPIO
(General-Purpose Input/Output) auf seinen zwei IOmcu ([Pins](../hardware/docs/Pins.md)).

`tools/c6_image.py device ROLLE IMAGE` prüft das Image eines Bluetooth-Geräts,
bevor ein Release es veröffentlicht: eine ESP-IDF-Anwendung für den Chip der Rolle
(der ESP32-S3 des Dial für `dial`, ESP32-C6 für `node-pwr` und
`node-bal`, ESP32-S3 für `node-display`, `node-srv`, `node-ws185` und
`node-ws169`) und das
Projekt (`rcbench-dial`, `rcbench-node`), nicht größer als ihr Slot
(3.145.728 oder 1.572.864 Bytes), mit stimmendem angehängtem SHA-256 und der
Version des Baums und die Update-Art der Rolle, gelesen aus dem Rolleneintrag bei Byte 288 (`node-srv`: Art 0; fehlt der Eintrag, schlägt die Prüfung fehl). Die Modulrollen unterscheidet es am Konsolentext des
Auswuchtmoduls und schlägt bei einem vertauschten Paar fehl. Das
Panel-Image bringt keines davon mit: Das Halten eines Geräteschritts lädt
die Datei aus dem Release, das das Panel ausführt, oder liest sie aus
`BENCH/UPDATES` der SD-Karte, und prüft sie vor dem Senden erneut
([Bildschirme: Geräte-Images](Screens-setup-de.md#geräte-images)).

## Werkzeuge

| Werkzeug | Zweck |
| --- | --- |
| `rc`, `tools/rc`, `tools/rc.py`, `tools/rc_ci.py`, `tools/rc_table.py`, `tools/rc_changed.py`, `tools/rc_setup.py`, `tools/checks.toml` | ein Befehl zum Bauen, Testen, Prüfen und Zeichnen ([Befehle](#befehle)); `rc` im Wurzelordner ist Shell-Skript und Python-Programm in einem, `tools/rc` findet ein Python, `rc.py` enthält die Befehle, `rc_ci.py` liest die Prüfungen, die Images und die Releases der Werkzeuge aus den Workflows, `rc_table.py` liest `checks.toml` und hält es gegen sie (`rc list --check`, das CI ausführt), `rc_changed.py` ist `check --changed`, `rc_setup.py` ist `setup` und `size`; `rc check` endet mit 0, wenn alles lief und bestand, mit 1, wenn eine Prüfung fehlschlug, mit 2, wenn ein Werkzeug fehlt |
| `tools/coverage.py` | misst die Line Coverage der Host-Suite über `shared/`, `protocols/` und die Dateien der Modul- und der rpbb-Firmware mit Host-Test, erzwingt die Untergrenzen (94% gesamt, 85% je Datei), für `shared/safety`, `shared/outputs` und die Dateien, die Eingaben von außen lesen (`security_parsers.py`), auch die der Zweige (`BRANCH_FLOORS`, je Gruppe und je Datei), und schreibt den Wert in ganzen Prozent in `README.md` und `README-de.md`; `--check` schlägt unter einer Untergrenze fehl, wenn dieser Wert um mehr als 1 Prozentpunkt von der Messung abweicht, und bei einer C-Datei unter `shared/` oder einer Kern-Datei unter `protocols/`, die nicht in der Messung steht oder keine Zähler hat, und bei einer Datei der Modul-Firmware oder des rpbb-Kerns, die keine Suite übersetzt und die `NO_HOST_TEST` nicht nennt; `--table` schreibt die Tabelle je Datei, `--json` die Rohzahlen, und `--from-json` liest sie |
| `tools/mutate.py` | ändert in einer Kopie des Baums jeweils eine Zeile von `shared/` oder eines Kerns unter `protocols/` (ein Vergleich umgedreht, eine Grenze plus oder minus 1, eine gespeicherte Zuweisung entfernt), baut die Host-Suite, führt sie aus und meldet die Änderungen, mit denen die Suite besteht; standardmäßig die seit `origin/main` geänderten Zeilen, höchstens 60 Mutanten und 2700s; CI führt es bei einem Pull Request und bei einem von Hand gestarteten Lauf auf einem Branch außer `main` aus und schlägt bei einem Überlebenden nicht fehl |
| `tools/check_cmake_edges.py` | hält die Module, die die CMake-Dateien nennen (`REQUIRES`, `PRIV_REQUIRES`, `target_link_libraries()`, Include-Ordner und Quellen eines anderen Moduls), an den `#include`-Zeilen, für den Zweig von ESP-IDF und den einfachen getrennt; `--check` schlägt fehl bei einem eingebundenen Modul, das nicht genannt ist, bei einem genannten, das nichts einbindet, und bei einem, das ein öffentlicher Header einbindet und nur `PRIV_REQUIRES` oder `PRIVATE` nennt; `EXCEPTIONS` im Werkzeug hält, was bleibt, mit dem Grund ([Ebenen](#ebenen)) |
| `tools/check_mutants.py` | zählt die Mutanten, die `tools/mutate.py` aus jeder `.c`- und `.h`-Datei unter `shared/safety` und `shared/outputs` macht, so wie der wöchentliche Lauf in `mutation.yml` sie nennt, liest die Shards und das Budget aus dem Aufruf dieses Laufs und leitet den Anteil ab, den eine Woche erreicht (das Budget geteilt durch 84s je Mutante und Shard; die Mutanten von `shared/safety` stehen in jedem Shard vorn); ohne Option gibt es die Zahlen aus; `--check` schlägt fehl, wenn `mutation.yml`, `STATUS.md`, `CONTRIBUTING.md`, `docs/Building.md` oder `docs/Building-de.md` andere Shards, ein anderes Budget oder eine andere Reichweite nennt, mehr Mutanten angibt, als es gibt, oder einer der Sätze fehlt, wenn eine Woche nicht jede Mutante von `shared/safety` erreicht, und wenn die Läufe der Reihe die von `shared/outputs` nicht erreichen; `--update` schreibt die Shards, das Budget und die Reichweite |
| `tools/mutation_accepted.py` | vergleicht die Überlebenden des wöchentlichen Mutationslaufs mit `test/mutation_accepted.toml`: `--judge DIR --shards N` endet mit 1 bei einer neuen in `shared/safety` oder einem fehlenden Shard, `--entries DIR` gibt die neuen als Einträge aus, `--check` schlägt fehl bei einem Eintrag ohne Grund oder dessen Zeile nicht im Baum steht |
| `tools/check_sanitizers.py` | konfiguriert den Sanitizer-Build und schlägt fehl, wenn nicht jeder Compile-Befehl unter `shared/`, `protocols/` und `test/host/` `-fsanitize=address,undefined`, `-fno-sanitize-recover=all` und `-fno-omit-frame-pointer` trägt und kein anderes Flag dieser Familie |
| `tools/check_loop_waits.py` | liest die C-Dateien von `firmware/iomcu/src` und jedes Verzeichnisses unter `shared/` und `protocols/`, das `firmware/iomcu/CMakeLists.txt` hinzufügt, die Ordner `rp2350/` eingeschlossen, und schlägt fehl bei `tight_loop_contents()` in einer `while`-, `do`- oder `for`-Schleife, bei einer `while`- oder `for`-Schleife mit leerem Rumpf, bei einer Schleife, die die Mikrosekundenuhr liest (`time_us_32()`, `time_us_64()`, `get_absolute_time()`, `to_ms_since_boot()`, `to_us_since_boot()`), bei einem Aufruf von `busy_wait_*()` oder `sleep_*()`, bei einem Aufruf einer Funktion mit `_blocking` im Namen (`pio_sm_put_blocking()`, `spi_write_blocking()`, `spin_lock_blocking()`) und bei einem Aufruf von `printf()`, `vprintf()`, `puts()`, `fputs()` oder `putchar()` oder eines als eines davon definierten Makros, an einer Stelle, die seine Ausnahmeliste nicht nach Datei, Funktion, Art und, bei einer Ausgabe, dem Anfang des ersten Literals, bei einer Schleife, ihrem Schlüsselwort und ihrer Bedingung, bei einem blockierenden Aufruf, dem Anfang des Namens der aufgerufenen Funktion nennt; die Liste nennt die Hauptschleife, den Code von Kern 1, die SPI-Übertragungen des CAN-Controllers (höchstens 15 Byte bei 10MHz, 12us), den Spin-Lock der Übergaben zwischen den beiden Kernen, die Wartezeiten des Boots (den Start von Kern 1, 100ms; das Abschalten des PD mini, 3500ms; den Reset des CAN-Controllers, 11ms), `can_drain()` beim Neustart des Updates (höchstens 35.000us, Arming gesperrt), ein Umverdrahten von TONE (5000us), das zeitgestempelte PWM-Schreiben der Erfassung (5us), das Leeren des Empfangs der Hitec- und ESC-Leitungstreiber (64 FIFO-Lesevorgänge), den Treibertest des Bench-Konsolen-Builds, die Zeitstempel des Trace-Builds, die Boot-Zeilen und die Zeilen des Speichers; ein Eintrag, der nichts trifft, schlägt fehl; das Lesen ist textuell, eine Wartezeit hinter einem anderen Makro und Code in einem Header werden nicht gelesen; `--check` endet mit 1 bei einem Fund |
| `tools/check_ram.py` | liest die ELF-Datei jedes IOmcu-Images (die `rcbench-iomcu*.elf` eines Build-Verzeichnisses, die Logic-Analyser-Images eingeschlossen) und gibt seine SRAM-Zahlen aus: Code und Daten, `.bss`, die DMA-Ringe am oberen Ende des SRAM, den Spielraum vom Ende von `.bss` bis zur Heap-Grenze und die Stufe, um die ein Byte Code `.bss` verschieben kann; schlägt fehl, wenn ein Spielraum unter 4.096 Byte liegt und wenn der Spielraum eines Images `rsn` oder `rsn9` abzüglich seiner Stufe darunter liegt ([Performance: IOmcu-SRAM](Performance-de.md#iomcu-sram)); `--check` beendet mit 1 bei einem Fehler, `--min-margin` setzt die Grenze |
| `tools/check_protocols.py` | hält jedes Modul unter `protocols/` an der Regel, nach der es in einem anderen pico-sdk-Projekt gebaut wird: eine Kern-Datei bindet nur C-Standard-Header und die eigenen Header des Kerns ein, eine Datei unter `rp2350/` außerdem die Treiber-Header des Moduls, sein erzeugtes `.pio.h` und pico-sdk-Header, der Header eines Treibers bindet keinen pico-sdk-Header ein, jeder öffentliche Header trägt `extern "C"` und kompiliert für sich als C11 und als C++17 mit `-Wall -Wextra -Werror`, jede C-Datei eines Kerns kompiliert für sich als striktes C11 mit `-std=c11 -pedantic -Wall -Wextra -Werror` und ruft nur Funktionen des Moduls und die im Werkzeug genannten von C11 auf, keine Kern-Datei definiert ein Feature-Test-Makro wie `_GNU_SOURCE`, enthält ein anderes Pragma als `#pragma once` oder eine Bedingung auf ein anderes Makro als `__cplusplus`, `__GNUC__` und die des Moduls, kein Modul enthält Code in einer `.C`- oder `.inc`-Datei oder einen zweiten Ordner `rp2350/`, kein Include eines Moduls nennt einen Pfad mit `..`, einen absoluten Pfad oder ein Makro oder hat ein Token nach seinem Operanden, kein `#include_next` nennt einen anderen Header als einen C-Standard-Header oder, in einer C-Datei unter `rp2350/`, einen pico-sdk-Header, der Name `__has_include` steht außerhalb eines Literals nur als Operand von `#ifdef`, `#ifndef`, `#elifdef` oder `#elifndef` oder eines `defined`-Terms in einer `#if`- oder `#elif`-Zeile, die nur solche Terme, Leerraum, `(`, `)`, `!`, `&` und `|` enthält, keine Zeile besteht nur aus `#`, gelesen nach den Literal-Regeln von ISO C, GNU C, C23 und C++ und in einer `.pio`-Datei in dem C, das pioasm in den erzeugten Header schreibt, keine C-Datei, kein Header und kein C einer `.pio`-Datei enthält einen Trigraph (`??` gefolgt von einem aus `= / ' ( ) ! < > -`), keine Datei enthält ein NUL-Byte, das Modul hat eine `README.md` mit einer Überschrift „Interface“, einer Überschrift mit „Trademark“ darin, wo sie eine Marke nennt (die Marke gilt an jeder Stelle der Datei, in jeder Schreibweise, auch innerhalb eines Bezeichners, Dateinamens, einer Adresse oder Zahl, nicht neben einem Buchstaben, also nicht in `KSTART` oder `KstSession`), und den Worten „no pin driver“, wo es keinen Ordner `rp2350/` hat, und „no PIO program“, wo sein Ordner `rp2350/` keine `.pio`-Datei hat, seine CMake-Dateien nennen kein anderes Modul, ein Kern, der einen Bytestrom decodiert, hat die Funktionen und Zählernamen der anderen, jedes `_Static_assert` außerhalb von `protocols/` auf Konstanten eines Moduls steht nach Datei und Bedingung im Werkzeug und ist noch vorhanden, und der Datenordner `protocols/printers/` ist kein Modul und enthält keine C-Datei, keinen Header, keine `.pio`-Datei und keine `CMakeLists.txt` (CMake-Include-Verzeichnisse und Link-Ziele werden nicht geprüft, und ein mit `##` zusammengesetztes `__has_include` besteht die Prüfung, und `""R"(` und `''R"(` werden wie in C gelesen, als Literal und Raw-String, sodass ein Include nicht gefunden wird, das eine solche Folge in C verbirgt und C++11 oder später liest, wo `R` ein Literal-Suffix ist); `--check` gibt nur die gebrochenen Regeln aus |
| `tools/check_same_text.py` | hält den Einrichtungstext, den die Pin-Treiber von `kst`, `hitec`, `escwire` und `openyge` teilen, auf einem Wortlaut, weil kein Modul Code eines anderen nimmt: `--check` vergleicht die Blöcke zwischen den Marken `/* same text: NAME */` und `/* end of same text: NAME */` Wort für Wort, ohne Kommentare und mit dem Präfix des Moduls als einem Namen, und schlägt fehl bei einem Unterschied, einem fehlenden Block und einem Block, den `BLOCKS` im Werkzeug nicht nennt |
| `tools/pio_budget.py` | liest die Länge jedes PIO-Programms (programmable input/output) aus den `.pio`-Dateien unter `protocols/`, wie pioasm 2.3.0 sie zählt, lädt die Programme jedes Boards in ein Modell der 3 PIO-Blöcke des RP2350 mit je 4 State Machines und 32 Instruktionswörtern und seiner 16 DMA-Kanäle (direct memory access), platziert wie pico-sdk 2.3.0 sie platziert, und gibt je Block die belegten und freien Wörter und die belegten State Machines aus, dazu die belegten DMA-Kanäle, für jede Kombination in der Tabelle eines Boards: Boards 1 und 2 in der Boot-Reihenfolge der Firmware und jeder Modus des Logic Analysers (LA) allein in ihrem LA-Image, Board 3, das Servo Modul, mit MIRROR und CAPTURE aus `protocols/passthru` fest in PIO0; für Board 3 läuft außerdem jede Reihenfolge von bis zu 9 Slots mit einfachem DShot, bidirektionalem DShot und PPM (pulse-position modulation) mit jeder Programmier-Session, und die Ereignisrate des Capture-Rings wird am Flash-Fenster von 42ms gemessen; es endet mit 1, wenn eine Kombination, die eine Tabelle erlaubt, nicht passt oder eine, die sie ablehnt, passt; `--check` gibt nur die Fehler aus |
| `tools/security_parsers.py` | listet die Module unter `shared/` und `protocols/`, deren öffentliche Header eine Funktion `parse`, `decode`, `unpack`, `_rx`, `_feed`, `_write`, `_read`, `_done` oder `_utf8_next` deklarieren, dazu die im Werkzeug erzwungenen Module, die Eingaben von außen unter anderen Namen annehmen, je mit Begründung (`shared/settings`, `shared/touch`); `--check` schlägt fehl, wenn die Parser-Tabelle in `SECURITY.md` und diese Liste abweichen oder ein erzwungener Eintrag ein Modul nennt, das es nicht gibt oder das die Namensregel schon findet; ein Modul ausgenommen wird nur durch einen Eintrag mit Begründung im Werkzeug |
| `tools/check_docs.py` | hält die Seiten am Quellbaum: Links und Anker führen irgendwohin, jedes Bild wird benutzt, die Sidebar ist vollständig, jede Seite hat ein deutsches Gegenstück, jede Suite, die `STATUS.md` nennt, baut CMake, `STATUS.md` hat höchstens 4.000 Wörter, die Liste der Suiten in `test/host/CMakeLists.txt` hat einen Namen je Zeile und ist sortiert, eine Zahl als „mehr als N“ (Suiten, Screenshots, Ansichten, Texte) liegt unter der des Baums (`--figures` gibt sie aus), jede Ansicht hat einen Screenshot in beiden Sprachen, die Tabelle der roten Leuchte auf den Seiten zur Stick-Programmierung stimmt mit `esc_stick_reason_is_fault()` überein, der Baum oben nennt jedes Modul unter `shared/` und `protocols/`, `README.md` und `README-de.md` haben eine Tabellenzeile für jeden Ordner der obersten Ebene, den git verfolgt, eine Tabellenzelle von `docs/Link.md` und `docs/Link-de.md` hat höchstens 600 Zeichen, die C-Quellen von `shared/`, `protocols/`, `firmware/` und `test/` und die Skripte von `tools/` und `test/tools/` tragen eine SPDX-Zeile (SPDX: Software Package Data Exchange), die Protokollversion, die Zeiten von Heartbeat und Link, die Pins von Heartbeat und CAN, die Coverage-Untergrenzen und die Stack-Marge, die eine Seite nennt, sind die Konstanten in den Headern und Werkzeugen (`FACTS` im Werkzeug führt jeden Satz), eine Tabellenzeile, die eine C-Konstante nennt, gibt deren Wert an, [Performance](Performance-de.md) hat die Obergrenzen aus `CEILINGS` in `tools/frame_cost.py`, das ein Schritt von `ci.yml` mit `--check` ausführt, die Pinzahlen in `hardware/docs/Pins.md` stimmen mit `hardware/docs/ioboard-pinmap-draft.json` überein, eine deutsche Seite von `docs/`, `README-de.md` oder der Webhilfe zitiert in Backticks das Deutsch, das der Bildschirm zeigt: Texte und Formate der Oberfläche, Namen, Hilfetexte, Optionen und Kategorien der Einstellungen und die Wörter des Servotests |
| `tools/wiki_links.py` | schreibt die Links einer Kopie von `docs/` für das Wiki um, das Seiten über ihren Titel adressiert: `Page.md` wird zu `Page`, ein Ziel oberhalb von `docs/` zu einer Repository-URL (`blob`, `tree`, `raw` für ein Bild); vergleicht jede Seite über markdown-it-py 3.0.0 mit ihrer Umschreibung und endet bei jeder anderen Abweichung mit 1, mit Seite und Zeile; `--stamp` schreibt danach unter jeden Titel die Zeile mit der Version des Baums, gelesen aus `rcbench_version.h`, das `tools/release.py bump` setzt; `--check` ändert nichts; `--verify` schlägt bei einer umgeschriebenen Seite fehl, deren Links ein Wiki nicht öffnen kann |
| `tools/printer_files.py` (mit `printer_spec.py`, `printer_steps.py`) | liest Etikettendrucker-Dateien wie `prn_parse()` (`protocols/printers/README.md`); `--check DATEI...` schlägt fehl bei einer Datei, die der Leser abweist, mit ihrem Code E01 bis E30 und ihrer Zeile, und bei einer Datei ohne `licence MIT`, die Zeile `# SPDX-License-Identifier: MIT` oder eine `source`; CI führt es auf `protocols/printers/*.prn` aus; `--dump DATEI...` gibt je Datei eine Zeile mit dem aus, was der Leser übernommen hat, die `test/host/prn_parity.py` an 3.000 veränderten Dateien mit `prn_parse_dump` vergleicht |
| `tools/check_formats.py` | kompiliert `shared/` mit jedem Aufruf von `TR()` und jedem Wort des Berichts durch sein englisches Literal ersetzt, unter `-Wformat=2 -Wformat-nonliteral -Wformat-signedness`, und schlägt bei jeder Warnung fehl: jedes englische Format gegen die Argumente seines Aufrufs ([Sprache](Language-de.md)) |
| `tools/check_literals.py` | liest die C-Literale der Seiten von SERVO MODUL, der Werte der YGE-Programmierung und der eigenen Bildschirme der Module; `--check` schlägt fehl bei einem Wort in Großbuchstaben, das nicht aus einer Texttabelle kommt, außer bei den Begriffen, die es als in beiden Sprachen englisch aufführt, bei einem aufgeführten Begriff, den keine Datei zeichnet, bei ARM, DISARM, ARMED, ARMING oder SAFE in einem Literal einer zeichnenden Datei, und bei einem Paar aus Englisch und Deutsch in einer C-Quelle außerhalb der Tabellen |
| `tools/check_web_texts.py` | liest die Quellen und die `index.html` des Konfigurators, des Flashers, des Log-Viewers und des Inlay-Creators; `--check` schlägt fehl bei einem Text, der nur in einer Sprache steht, und bei einer Wahl nach der Sprache außerhalb der Tabelle der Seite |
| `tools/gen_panel_words.py`, `tools/panel_words_literal.tsv` | erzeugt `configurator/core/panel_words.ts` und `flasher/src/panel_words.ts`, die Wörter des Panels, die diese Seiten nennen, aus der Texttabelle am Tag des Releases, das jede beschreibt; `--check` schlägt fehl, wenn eine Datei abweicht, wenn eine genannte ID am Tag fehlt und wenn ein Wort des Panels in Großbuchstaben als Literal ohne Zeile in der Liste steht; es listet die Wörter, die das nächste Release ändert. Ohne den Tag prüft es nur die IDs, mit `--strict` schlägt es fehl |
| `tools/check_changelog.py`, `tools/changelog_changed.txt` | hält `CHANGELOG.md` gegen das, was `merge=union` in `.gitattributes` falsch machen kann: `--check` schlägt fehl, wenn ein veröffentlichter Abschnitt von dem an seinem Tag und von der Prüfsumme abweicht, die `changelog_changed.txt` mit einem Grund festhält, und wenn zwei unveröffentlichte Einträge dieselben ersten 60 Zeichen haben oder 65% ihrer Wörter teilen; ein Abschnitt ohne seinen Tag im Klon wird genannt und nicht verglichen; `--fetch` holt die fehlenden Tags, `--pin VERSION GRUND` nimmt einen berichtigten Abschnitt an |
| `tools/check_units.py` | hält Zahl und Einheit ohne Leerzeichen dazwischen (`40s`, `6.00V`, `%ums`, eine Zellenzahl `6S`) in den Dokumenten, den Texten und Berichten der Oberfläche (`ui_text.def` und die String-Literale von `shared/ui/` und der Berichtsschreiber) und den Kommentaren des Codes; `--check` schlägt fehl bei Zahl, Leerzeichen und Einheitenzeichen, bei einer Einheit in Großbuchstaben nach einer Zahl in den Texten, die das Panel zeigt (`500MS`, `50 HZ`; S allein ist die Zellenzahl), und bei einem Eintrag in `tools/check_units_allow.txt`, der nichts trifft, `--fix` entfernt das Leerzeichen; Log- und Konsolenzeilen, CSV-Kopfzeilen, Datendateien außer den Panel-Texten der ESC-Profile und veröffentlichte Abschnitte des CHANGELOG gelten nicht |
| `tools/check_twins.py` | vergleicht jede englische Seite mit ihrem deutschen Gegenstück nach der Struktur: `docs/X.md` mit `docs/X-de.md`, `README.md` mit `README-de.md`, `help/content/en/X.md` mit `help/content/de/X.md`; `--check` schlägt fehl bei einer Überschriftenebene, die in der Folge der Überschriften abweicht, und bei einer Tabelle unter einer Überschrift mit anderer Zeilenzahl; Text in einem Codeblock wird übersprungen; Wörter, Zahlen, Bilder und Links werden nicht verglichen |
| `tools/texts.py`, `tools/text_preview.py` | finden, zeigen, rendern und prüfen einen Text der Oberfläche ([Sprache der Oberfläche](Language-de.md#einen-text-hinzufügen)); `text_preview.py` findet die Ansichten, die ihn zeichnen: beim Panel über die Aufzeichnung von `render_ui.py`, beim Dial und bei den Modulen über die Bilder, die mit seinen Buchstaben wechseln |
| `tools/textdb.py` | der eine Leser der Texte auf Englisch und Deutsch für die Python-Werkzeuge: die Tabellen `ui_text.def` und `node_text.def`, die ESC-Profile, die Quellen der Webseiten und `shared/text/glossary.tsv`; ein Eintrag der Tabelle in unbekannter Form ist ein Fehler mit seiner Zeile, eine Tabelle ohne Text ebenso |
| `tools/gen_status_suites.py` | gibt die Host-Suites aus, eine Zeile je Suite aus `test/host/CMakeLists.txt`, mit dem `@brief` jeder Testdatei; `--check` schlägt fehl, wenn eine Suite keine Datei oder keinen `@brief` hat |
| `tools/gen_glossary.py` | schreibt die Tabelle des Glossars in `docs/Language.md` und `docs/Language-de.md` aus `shared/text/glossary.tsv`; `--check` schlägt fehl, wenn eine Seite abweicht |
| `tools/check_texts.py` | findet die Wörter, die `shared/text/glossary.tsv` verbietet, in den Texten, die `textdb.py` liest, und im Fließtext der Markdown-Seiten; `--check` schlägt fehl, wenn eine Datei mehr Verwendungen eines Begriffs enthält, als `tools/check_texts_baseline.txt` zählt, oder wenn ein Text der beiden Tabellen etwas ablehnt, keine Handlung nennt und nicht in `tools/check_texts_refusals.txt` steht (`tools/refusal_texts.py`), oder wenn ein Puffer im C-Code kürzer ist als ein Text, der in ihn geschrieben wird, in einer der beiden Sprachen (`tools/text_buffers.py`), oder wenn ein Gerätename anders geschrieben ist als im Glossar (`tools/device_names.py`), oder wenn ein Fehlertext mehr Wörter hat als seine Grenze (`tools/text_length.py`), oder wenn ein deutscher Text die RCbench männlich oder sächlich nennt (`tools/rcbench_gender.py`), oder wenn SICHER in einem dafür nicht benannten Eintrag steht oder ein Text "Halte EIN" sagt (`tools/state_words.py`); `--list TERM` nennt jede Verwendung, `--update` senkt die Zahlen, `--update PATH` oder `--update TERM` schreibt die vorhandenen; Konsole, Logzeilen und CSV-Kopfzeilen sind nicht abgedeckt |
| `tools/merge_texts.py`, `tools/old_texts.py`, `tools/c_tables.py` | bringen die Wörter der Oberfläche aus der Form in mehreren Dateien (Englisch in `ui_text.def` und im Schema, Deutsch in `ui_text_de.c`) in die eine Tabelle, `shared/text/include/ui_text.def`; `merge BASE THEIRS` übernimmt beim Merge die Textänderungen eines Branches, der noch die alte Form hat, in die Tabelle ([Sprache der Oberfläche](Language-de.md#einen-text-hinzufügen)) |
| `tools/gen_font.py` | erzeugt die acht eingebetteten Fonts aus DejaVu Sans Mono neu, die sechs Text-Fonts mit den deutschen Buchstaben; `--check` schlägt fehl, wenn die eingecheckten Tabellen abweichen |
| `tools/render_ui.py` | rendert jeden Bildschirm mit dem Code, den das Panel ausführt, als PNG (Portable Network Graphics), auf Englisch nach `docs/img/` und auf Deutsch nach `docs/img/de/`; `--check` vergleicht mit den eingecheckten Bildern; `--fit` schlägt fehl, wenn ein Text in einer der beiden Sprachen dort überläuft, wo er gezeichnet wird, außer den englischen Überläufen, die das Werkzeug als bekannt führt ([Sprache](Language-de.md)) |
| `tools/check_palette.py`, `tools/ui_contrast.py`, `tools/check_shapes.py` | die Farben beider Themen (`shared/theme/ui_theme.c`): `check_palette.py` misst den Kontrast jeder Schriftfarbe auf ihren Gründen und den Abstand der Größen und der Dateien, die LOGS vergleicht, für normales und farbenblindes Sehen, prüft, dass das Wort auf einer Fläche bei 20, 50 und 100% BRIGHTNESS die besser lesbare der zwei Schriftfarben hat, und findet eine Farbe, die in einem Bildschirm des Panels, eines Moduls oder eines Dials steht; `ui_contrast.py` zeichnet jede Ansicht in beiden Themen und misst jedes Wort auf dem, was darunter liegt. `--check` schlägt unter einer Grenze fehl (4,5 zu 1, 7 zu 1 für Text, Beschriftungen und Hinweise des hellen Themas). `check_shapes.py` hält die Bildschirme an den Formen von `ui_shapes.c` fest, der Karte mit geschnittenen Ecken und der runden Taste: `--check` schlägt bei einer Datei von `shared/ui` fehl, die selbst eine runde oder geschnittene Ecke zeichnet und nicht in der Liste des Tools steht oder eine andere Anzahl davon zeichnet |
| `tools/frame_cost.py` | misst L2-Cache-Line-Fills je Frame unter cachegrind mit dem L1- und dem L2-Cache des ESP32-P4 bei 1024 x 600px; `--check`, das CI ausführt, misst jeden Modus einmal, schlägt fehl, wenn ein Modus seine Obergrenze überschreitet (`CEILINGS` im Werkzeug), und tut, was `--check-doc` tut; `--max-lines N` schlägt fehl, wenn ein auf der Kommandozeile genannter Modus N überschreitet; `--check-doc` hält den Block in [Performance](Performance-de.md) an der Messung, mit einer Toleranz von 3%, mindestens jedoch 500 Fills, und die Zeile der Startmessung in der Tabelle des Boards an `PROBE_CLEAR_US`; `--update-doc` schreibt den Block |
| `tools/stack_check.py` | liest die tiefste Aufrufkette jeder Panel-Task aus der gebauten ELF-Datei (Executable and Linkable Format) und schlägt fehl, wenn eine ihren Stack abzüglich 1024 Bytes überschreitet; dekodiert den RISC-V-Code des ESP32-P4 mit `tools/stack_riscv.py` und hält bei einer ELF-Datei einer anderen Maschine an; CI führt es nach beiden Panel-Builds aus; nimmt das Build-Verzeichnis, Standard `firmware/panel/build`; `-v` gibt jede tiefste Kette und jeden Aufruf aus, dem es nicht folgen kann; `--check-doc` hält die Task-Tabelle in [Performance](Performance-de.md#stacks) am Build; `--iomcu` liest stattdessen das IOmcu-Image und schlägt fehl, wenn die tiefste Kette eines Kerns, ein Interrupt und 256 Bytes seinen Stack überschreiten; mit `--check-doc` hält es die Zeile von Kern 0 der IOmcu-Tabelle, die Zahl der von `main` aus erreichbaren Aufrufe über ein Register in beiden Performance-Seiten und den Satz zu Kern 0 in `testbench/OPEN.md`; der ELF-Leser und der Aufrufgraph stehen in `tools/stack_elf.py`, die IOmcu-Hälfte in `tools/stack_iomcu.py` |
| `tools/check_panel_console.py` | liest eine ELF-Datei des Panels auf die Symbole des Konsolen-Relays und seine Link-Zeile: `off ELF` schlägt fehl, wenn das Image eines davon enthält, `on ELF`, wenn ihm eines fehlt. CI und der Release-Workflow halten jeden veröffentlichten Build an `off` |
| `tools/check_perf_log.py` | liest eine ELF-Datei des Panels auf den Text der Start-up-Messung, den Text des Stack-Scans und das Symbol `scan_stacks`: `off ELF` schlägt fehl, wenn das Image eines davon enthält, `on ELF`, wenn ihm eines fehlt; `ci.yml` führt beides auf seinen zwei Panel-Builds aus und `release.yml` führt `off` auf dem Release-Image aus, so dass ein Release-Build, der `-D RCBENCH_PERF_LOG=OFF` weglässt, fehlschlägt |
| `tools/image_facts.py` | liest aus jedem Node- und Dial-Build die Fakten, von denen ein Gerät im Feld abhängt: Projekt, Chip, Update-Kind, Partitionstabelle, Befehle der USB-Konsole und welche NVS-Namensräume und -Schlüssel (Non-Volatile Storage), UUIDs (Universally Unique Identifiers) und Namensmuster das Image enthält; `--check NAME=BUILD ...` schlägt bei einem Fakt fehl, der von `tools/image_facts.json` abweicht, `--update NAME=BUILD ...` schreibt die Baseline nach einer gewollten Änderung; node.yml und dial.yml prüfen jeden Build; die Baseline hält `node-pwr`, `node-bal`, `node-display`, `node-srv`, `node-ws185`, `node-ws169`, `dial`, `dial-hooks` und `dial-k518` ([Der Node-Kern](Nodes-core-de.md#tests-und-baselines)) |
| `tools/image_slot.py` | liest die Partitionstabelle eines Panel-Builds und schlägt fehl, wenn das Image größer ist als der kleinere der zwei OTA-Anwendungsslots (Over-the-Air), wenn die Tabelle weniger als zwei solche Slots hat oder wenn sie sich in der Größe unterscheiden; gibt den verbleibenden Platz aus; nimmt das Build-Verzeichnis, Standard `firmware/panel/build` |
| `tools/psram_bss.py` | liest die Linker-Map eines Panel-Builds und schlägt fehl, wenn eine Zeile in den Einträgen eines Mappings in `firmware/panel/main/psram_bss.lf` nicht `<object> (rcbench_extram_bss)` lautet, wenn ein Objekt, das das Fragment in den PSRAM (Pseudo-Static Random-Access Memory) legt, kein .bss in `.ext_ram.bss` hat oder .bss im internen RAM behält; gibt die verschobenen Bytes aus; `--list N` listet außerdem jedes Objekt mit mehr als N Bytes .bss im internen RAM; nimmt das Build-Verzeichnis, Standard `firmware/panel/build` |
| `tools/check_sizes.py` | zählt die Code-Zeilen jeder Datei, die git verfolgt (eine Code-Zeile ist weder leer noch nur Kommentar: Kommentare und Doxygen-Blöcke in C, C++, Headern, TypeScript und JavaScript sowie `#`-Kommentare und Docstrings in Python zählen nicht; andere Dateiarten zählen ihre nicht leeren Zeilen), und hält die Dateien über 1.000 Code-Zeilen an `tools/check_sizes.txt`, das für jede den Grund nennt, warum sie ganz bleibt, und für einige eine Code-Zeilenzahl mit Toleranz; `--check` schlägt fehl bei einer Datei über 1.000 Code-Zeilen, die die Liste nicht nennt, einer gelisteten Datei mit 1.000 Code-Zeilen oder weniger, einer Zahl außerhalb ihrer Toleranz und einem Ausschluss, der nichts trifft; eine Datei, deren Kopf das `tools/gen_*.py` nennt, das sie erzeugt, steht nicht in der Liste, wenn CI diesen Generator mit `--check` ausführt |
| `tools/sense_trace.py` | liest die mitgeschnittene Konsole eines IOmcu, der mit `-DSENSE_TRACE=ON` gebaut ist: liest jede Zeile gegen das Zeilenformat und jeden Trace der 1-ms-Samples von INA3221 CH1 gegen seine Endzeile, schreibt je Trace eine CSV-Datei (Comma-Separated Values) und spielt jede Bewegung durch `shared/servo/servo_move.c`, mit dem Filter bei 1, 4 und 8 Samples und dem Band bei 0,02, 0,05 und 0,10A; `--servo-csv` ergänzt die Ankunft abzüglich der Stellzeit des AS5600, `--loaded-channel` nennt die Ausgangskanäle mit angeschlossenem Servo und lässt die Kommandos der anderen aus ([Erster Lauf](FirstRun-de.md#89-die-1-ms-samples-von-ch1-auf-der-konsole)) |
| `tools/bus_capture.py` | macht aus dem CSV-Export (Comma-Separated Values) eines Logic Analyser von einer Telemetrieleitung eine Testdatei unter `test/host/fixtures/`: eine Zeile je Zeichen mit seinem Beginn in us, seinem Wert und einer Marke für ein falsches Paritäts- oder Stoppbit; `--bus` nennt das Leitungsformat (`sport`, `hott`, `jeti`, `exbus`, `sbus2`), `--sensor` das Ende des Dateinamens, `--column` den Kanal; es gibt die längste Lücke in einem Burst und die kürzeste zwischen zweien aus |
| `tools/pinmap_check.py` | prüft die vorläufige Pinbelegung des IO-Boards, `hardware/docs/ioboard-pinmap-draft.json`, gegen die Pinfunktionen in `io_bank0.h` des pico-sdk; braucht einen Checkout des pico-sdk |
| `tools/gen_board_drawing.py`, `tools/gen_esc_profiles.py` | erzeugen die eingecheckten Tabellen der Platinenzeichnungen und der ESC-Profile aus ihren JSON-Quellen (die Platinenzeichnung aus `configurator/drawings/panel.json` des Konfigurators); `--check` schlägt fehl, wenn die eingecheckten Tabellen abweichen |
| `tools/check_prose.py` | hält die Markdown-Seiten an die Schreibregeln, jede ein Regelname in der Ausgabe (`dash`, `marketing`, `narrator-en`, `history-en`, `exclamation`, `emoji`, `stale-esp32s3`, `stale-simulation`, `stale-coprocessor`, `stale-usable` und die deutschen `narrator-de`, `history-de` und `thousands-de`); liest die READMEs, `STATUS.md`, `SECURITY.md`, `CONTRIBUTING.md` und die Seiten unter `docs/`, `help/content/`, `testbench/` und `hardware/`; jede Ausnahme ist ein Eintrag in `tools/check_prose_allow.txt` mit Begründung; `--check` schlägt bei einem Treffer und bei einem Eintrag fehl, der nichts trifft; `--long` listet zusätzlich Sätze mit mehr als 40 Wörtern |
| `tools/check_sdkconfig.py` | vergleicht eine ESP-IDF-`sdkconfig` mit der `sdkconfig.defaults`, aus der sie entsteht, standardmäßig `firmware/panel/sdkconfig`, oder mit der Liste, die ein Build in `SDKCONFIG_DEFAULTS` nennt (`--defaults`, einmal je Datei; `node.yml` prüft so die sechs Node-Builds), und schlägt fehl bei einer Einstellung der Defaults, die sie mit anderem Wert oder gar nicht enthält; eine lokale `sdkconfig` hat im Build Vorrang vor den Defaults, ein lokaler Build mit einer alten ist also nicht der Build von CI |
| `tools/check_wifi_secrets.py` | schlägt fehl, wenn die Namen von HOTSPOT-PASSWORT oder WEB-CODE in einer Quelle von `firmware/panel/` oder `shared/` vorkommen, die nicht auf der Liste des Werkzeugs steht, und bei einem Log- oder Konsolenaufruf, dessen Argumente einen davon nennen |
| `tools/gen_cats.py` | erzeugt die Katzenzeichnungen der Panel-Seiten als lauflängenkodierte Tabellen; `--check` schlägt fehl, wenn die eingecheckten Dateien abweichen, `--preview DIR` schreibt jede Pose als PNG; braucht Pillow 12.3.0, die Version, die CI festlegt |
| `tools/gen_scanner_codes.py` | schreibt `shared/scanner/scanner_codes.c`, den Einstellcode "Serial Output" des QR-Scanners als Matrix von 21 x 21 Modulen, und prüft ihn als QR-Code: Finder- und Timing-Muster, das dunkle Modul, die Formatbits, die Reed-Solomon-Prüfung; `--check` schlägt fehl, wenn die eingecheckte Datei abweicht oder eine Prüfung fehlschlägt, `--from-png IMAGE` gibt die Matrix eines Bildes aus (braucht Pillow) |
| `tools/gen_log_presets.py` | erzeugt `viewer/src/gen/tables.ts`, die Presets, Wortlisten, Grenzen, Art-Texte, Markerwörter und Vergleichsfarben des Log-Viewers im Browser, aus den C-Tabellen von `shared/logfile`, `ui_text.def` und `shared/theme/ui_theme.c`; `--check` schlägt fehl, wenn die eingecheckte Datei abweicht. Der Host-Test `log_figures` hält `viewer/test/reader-figures.json`, die Zahlen des C-Lesers zu `test/host/fixtures` und `viewer/test/cases`, an den C-Leser; die Unit-Tests des Viewers halten dessen Leser an diese Datei ([viewer/README.md](../viewer/README.md)). Der Host-Test `cursor_figures` hält `viewer/test/cursor-figures.json`, die Zahlen zwischen den zwei Cursorn von LOGS zu 16 Dateien, an `shared/logfile/log_meas.c`; `cursor_figures --write` mit diesem Pfad schreibt sie neu |
| `tools/gen_plane_tables.py` | erzeugt `viewer/src/gen/plane_tables.ts` und `plane_words.ts`, was der Log-Viewer im Browser von einem [Modell](Planes-de.md) weiß: die Positionen, die Anzahlen eines Typs, Köpfe und Wörter der Dateien, die Gründe nach Nummer und die Wörter der ÜBERSICHT, aus `shared/plane`, `shared/ui/plane/plane_batch_why.c` und `ui_text.def`; `--check` schlägt fehl, wenn eine der Dateien abweicht. Der Host-Test `plane_web` hält `viewer/test/plane-sums.json`, 51 Serien mit der Übersicht des Panels und 59 Dateien mit je einer Änderung, an den C-Code; die Unit-Tests des Viewers halten `viewer/src/plane` an diese Datei |
| `tools/inlay_catalogue.py` | erzeugt `inlay/src/catalogue.json`, die Elemente des Inlay-Creators (Namen, Quelldateien, Höhe und den Umriss von oben mit 0,5mm Spiel), aus den STL- und STEP-Modellen von `hardware/mechanical/models`; `--check` schlägt fehl, wenn die eingecheckte Datei abweicht ([inlay/README.md](../inlay/README.md)) |
| `tools/inlay_assembly_stl.py` | schreibt `hardware/mechanical/models/casing/rcbench_case_assembly.stl` mit Open CASCADE: die Baugruppe `rcbench_case.step` mit dem M16-Not-Aus von `estop_m16_assembly.step` in ihrer Bohrung, vernetzt mit 0,1mm linearer Abweichung; `--check` vergleicht die eingecheckte Datei mit den STEP-Dateien (Box innerhalb 0,1mm, Silhouettenfläche innerhalb 0,5%) |
| `tools/inlay_step_check.py` | liest eine STEP-Datei des Inlay-Creators mit Open CASCADE (das Paket `cadquery-ocp`) und prüft einen gültigen geschlossenen Körper, seine Flächenzahl und sein Volumen; `--designs inlay/test/ocp-designs.txt` exportiert und prüft jeden Entwurf der Datei |
| `tools/gen_web_blob.py` | erzeugt `shared/webaccess/wa_web_blob.c` aus den Dateien unter `shared/webaccess/web/`; `--check` schlägt fehl, wenn die eingecheckte Datei abweicht, `--sizes` gibt die Bytes jeder Datei so aus, wie sie ausgeliefert wird |
| `tools/check_comment_only.py` | belegt, dass eine Änderung zwischen zwei Commits nur Kommentare und Docstrings berührt, indem es die C-Tokenströme und die Python-Syntaxbäume vergleicht: `tools/check_comment_only.py BASE [HEAD]` |
| `tools/ui_sources.py` | die C-Quellen, die `render_ui.py` und `frame_cost.py` übersetzen: `shared/ui` und die Module, die die Bildschirme ganz benutzen, aus deren `CMakeLists.txt`, ohne `EXCLUDED`, und einzelne Dateien der übrigen Module; nur Daten |
| `tools/lib/` | was mehrere Tools teilen, kein Befehl: `git.py` ruft git auf, gibt dessen Ausgabe zurück und listet die versionierten Dateien (`tracked()`) für jede Prüfung, die den Baum liest; `test_lib_git.py` schlägt bei einem Tool fehl, das sie mit einem eigenen Aufruf listet oder ein eigenes `git()` definiert; die übrigen Funktionen geben die Ausgabe von git mit dem eigenen Fehler eines Tools, führen git aus, wo der Exit-Code eine Antwort ist, und geben die Ausgabe eines Befehls, das Ende seiner Ausgabe oder einen Lauf mit Zeitlimit (`proc.py`) |
| `tools/module_sources.py` | liest die C-Dateien jedes Moduls unter `shared/` und `protocols/` aus dessen CMake-Dateien, für `coverage.py`, `ui_sources.py`, `check_holds.py` und `stack_check.py`; `--check` schlägt fehl bei einer C-Datei in beliebiger Tiefe, die keine CMake-Datei ihres Moduls nennt, bei einem Namen ohne Datei, bei einer Datei, die in einer Liste zweimal steht, bei zwei C-Dateien mit einem Namen und bei einer C-Datei von `shared/`, die keine Firmware erreicht ([Eine neue C-Datei](#eine-neue-c-datei)) |
| `tools/move_files.py` | verschiebt Dateien nach einer Tabelle (alter Pfad, TAB, neuer Pfad) in andere Ordner und schreibt jede Stelle um, die sie nennt ([Moving files](https://github.com/subtilitas/rcbench/blob/main/CONTRIBUTING.md#moving-files)); `--check BASE` beweist, dass der Arbeitsbaum das verschobene `BASE` ist und kein Code-Token sich geändert hat, `--left` nennt, was von Hand bleibt, `--objects` vergleicht die Objektdateien zweier Builds |
| `tools/check_layers.py`, `tools/layers.txt` | hält die Includes zwischen den Modulen von `shared/`, `protocols/`, `firmware/`, dem Touch-Injector und den Web-Seiten an der Liste der Ebenen in `layers.txt`; `--check` schlägt fehl bei einem Include nach oben oder zur Seite, bei einem Zyklus, bei einer Benutzung, die die Liste nicht nennt oder die kein Include braucht, bei einem privaten Header außerhalb seines Moduls und bei einer veralteten Tabelle; `--update` schreibt die Tabellen von `docs/Building*.md` ([Ebenen](#ebenen)) |
| `tools/check_prefixes.py`, `tools/prefixes.txt` | hält das erste Wort der Datei- und Funktionsnamen an einer Tabelle: je Ordner von `shared/`, `protocols/` und `firmware/` die Wörter, mit denen seine C-Dateien und Header beginnen, und je Kürzel mit höchstens 5 Zeichen, das eine Funktion beginnt und kein Wort eines Dateinamens ist (`nsp_`), den Header, der sie deklariert; `--check` schlägt fehl bei einem Namen, der in der Tabelle fehlt, und bei einem Eintrag, den kein Name benutzt. Eine Funktion, deren erstes Wort ein Wort eines Dateinamens ist, wird nicht an dieser Datei gehalten |
| `tools/check_link_pages.py` | hält die Header der Pages getrennt: `--check` schlägt fehl bei einer C-Datei, die einen Namen aus `link_pages_*.h`, `link_page_ids.h` oder `link_version.h` benutzt, ohne diesen Header einzubinden, bei einem solchen Include ohne Benutzung, bei `link_pages.h`, bei einem Namen, den zwei von ihnen definieren, und bei einem Header über 200 Codezeilen; `--write` korrigiert die Include-Zeilen ([Die Header der Pages](Link-de.md#die-header-der-pages)) |
| `tools/check_screens.py` | hält die Bildschirme von `shared/ui` an ihren eigenen Dateien; `--check` schlägt fehl bei der Tabelle eines Bildschirms (`ui_screen_t`) ohne `.invalidate`, bei einem Druck aus `ui_press.h`, den kein `.leave` fallen lässt, bei einem Include eines Bildschirm-Headers aus einem anderen Ordner oder aus der Datei eines anderen Bildschirms, den die Liste im Werkzeug nicht mit Grund nennt, bei einem Eintrag dieser Liste, den kein Include braucht, und bei zwei Headern gleichen Namens unter `shared/` |
| `tools/install_arm_toolchain.sh` | installiert die Ubuntu-Pakete des IOmcu-Builds und legt die `.deb`-Dateien in einem Verzeichnis ab, das ein CI-Cache sichert: `cache-keys` oder `install ARCHIVE_DIR` |
| `tools/jlc_stock.py` | liest den Bestand jedes Teils aus `hardware/docs/Parts.md` über die Schnittstellen von JLCPCB und Digi-Key; `--check N` endet mit 1 bei einem durchfallenden Teil für N Platinen |
| `tools/ci_gate.py` | nimmt das Ergebnis der CI-Läufe eines Commits: geht sofort weiter, wenn einer bestanden hat, wartet bis zu 5400s, solange einer läuft, und schlägt beim zweiten Blick, 30s nach dem ersten, fehl, wenn jeder fehlgeschlagen ist oder keiner existiert; `release.yml` und ein manueller Lauf von `docs.yml` führen es aus, bevor sie etwas veröffentlichen |
| `tools/wiki_order.py` | sagt, ob ein Commit älter ist als der, den das Wiki hält, aus dem Commit-Verlauf in einem Clone ohne Trees (`git merge-base --is-ancestor`); gibt `state=ahead`, `identical`, `diverged` oder `behind` aus und endet mit 2, wenn ein Commit nicht im Verlauf liegt; läuft in `docs.yml`, das in jedem Zustand außer `behind` veröffentlicht |
| `tools/ci_changes.py` | entscheidet, welche Firmware-Images der CI-Lauf eines Pull Requests baut; `--join` ist der Schritt der vorgeschriebenen Checks, der einen übersprungenen Image-Job nur auf diese Entscheidung hin hinnimmt; `--covers AREA BUILD_DIR` hält die Compile-Befehle eines Builds an die Ordner, die die Entscheidung benutzt; `--check`, das CI ausführt, schlägt bei einer Quelle eines Images mit einem `#include` mit `../` fehl |
| `tools/ci_shards.py` | die C-Dateien, die clang-tidy und cppcheck in der CI lesen, und ihre Shards: `files ANALYSER --shard I/N`, `options` (die Optionen von cppcheck), `pack` (die Einträge eines cppcheck-Shards); `--check`, das CI ausführt, schlägt fehl, wenn eine C-Datei nicht in genau einem Shard von jedem steht |
| `tools/suite_shards.py` | `run BUILD --shard I/N` baut die Programme, die ein Teil der Host-Suite braucht, und führt ihn aus, `list` gibt ihn aus; liest die Tests und ihre Programme aus dem Build-Ordner, den CMake mit Ninja konfiguriert hat, hält Tests, die einander Dateien übergeben, in einem Teil und bricht ab, wenn CTest eine andere Menge ausführen würde |
| `tools/release.py`, `tools/release_texts.tsv` | `bump X.Y.Z[-rcN]` setzt die Version des Baums, `pages X.Y.Z[-rcN]` setzt die Webseiten auf ein veröffentlichtes Release, `size` schreibt die Größe des gebauten Release-Images des Panels in Performance, `version` gibt die Version des Baums aus; `--check` schlägt fehl, wenn ein Text der Dokumentation eine andere Version nennt als `rcbench_version.h` ([Ein Release vorbereiten](#ein-release-vorbereiten)) |
| `tools/release_kind.py` | liest einen Release-Tag und gibt seine Art aus, `testing` für einen Release Candidate (`-rcN`) oder eine ungerade Minor-Nummer und `stable` für eine gerade, mit den Flags `prerelease` und `latest`, nach denen `release.yml` veröffentlicht; mit den Tags der vollen Releases auf GitHub dahinter ist `latest` `false` für einen stabilen Tag, der älter als einer davon ist; Exit-Code 1 bei einem Tag außerhalb der Form ([Releases](#releases)) |
| `tools/doc_check.py`, `Doxyfile` | lässt Doxygen 1.18.0 mit dem `Doxyfile` über den C-Code von `shared/`, `protocols/`, `firmware/panel/`, `firmware/iomcu/`, `firmware/dial/`, `firmware/node/`, `firmware/devota/`, `firmware/nodecore/` und `testbench/touch-injector/core/` laufen, ohne die erzeugten Tabellen, und vergleicht seine Warnungen, als Datei, Meldung und Text der genannten Zeile ohne Zeilennummer, mit `tools/doc_check_baseline.txt`; ergänzt eine Warnung für eine C-Datei ohne `@file`-Block oder ohne dessen `@brief` und die von `tools/doc_forms.py`: Text hinter `@file` in jeder C-Datei, ein `@return`, das keinen Wert nennt (`true then`, `it`), und ein `@param`, dessen Text die Einheit nicht nennt (`now_ms The clock.`); `tools/doc_forms.py --write` nimmt den Text hinter `@file` heraus; `--check` schlägt fehl bei einer Warnung, die nicht in der Baseline steht, und bei einer Zeile der Baseline, die der Baum nicht erzeugt, mit `--base REF` außerdem bei jeder Warnung in einer C-Datei, die seit der Merge-Base mit `REF` hinzugekommen ist, auf einer geänderten Zeile oder deren Kommentarblock bei einem fehlenden `@file`-Block in einer geänderten Datei und bei einem Kommentarblock ohne `@brief`, den die Änderung hinzufügt oder bearbeitet; eine umbenannte Datei gilt als neu; `--update` schreibt die Baseline neu. Es zählt außerdem mit `tools/doc_gaps.py` statische Hilfsfunktionen ohne `@param` oder `@return`, Kommentarblöcke ohne `@brief` und Enumeratoren ohne Text sowie die Grenzen von `tools/doc_forms.py`: ein `@brief` von mehr als 40 Wörtern (`long_brief`), ein `@param`, dessen Text nur einen Typ nennt oder "the value" sagt (`type_param`), und einen nachgestellten `/**< */`-Kommentar, dessen Text mehr als 3-mal in einer Datei steht (`same_field`); es schlägt fehl bei einer Datei mit mehr davon, als `tools/doc_gaps_baseline.txt` hält; `--update` senkt diese Zahlen nur, `--update DATEI` schreibt die einer Datei, `--update --take ART` nimmt jede Lücke einer Art, die neu in den Grenzen ist. `tools/doc_gaps_names.txt` nennt die Enumeratoren, deren Name alles sagt, mit dem Grund. Das HTML in `build/doxygen/html/` ist die [C-API-Referenz](https://subtilitas.github.io/rcbench/api/) (API: Application Programming Interface) |
| `tools/check_file_comments.py` | `--check` schlägt fehl bei einer TypeScript- oder JavaScript-Datei der Web-Apps (`configurator/`, `flasher/`, `viewer/`, `inlay/`, `web/`), die nicht mit einem Kommentar von mindestens 3 Wörtern beginnt, bei einem Export außerhalb von `test/` und `e2e/` ohne `/** */`-Block, der mehr sagt als den Namen, bei einer C- oder C++-Datei in `test/host/`, die nicht mit einem `/** */`-Block mit `@file` und `@brief` beginnt, und bei einem Shell-Skript, einer CMake-Datei oder einem Workflow ohne ersten Kommentar (nach Shebang, Lizenzzeile und `name:`); außerdem schlägt es fehl bei einem Kommentar oder Docstring von C, C++ und Python (`firmware/`, `shared/`, `protocols/`, `test/`, `testbench/`, `tools/`), der die Nummer eines Pull Requests oder Issues (`PR 12`, `(#345)`), `previously`, `formerly`, `we`, `our` oder ein `used to` enthält, das sagt, was etwas früher tat; ein Wort in Anführungszeichen oder Backticks ist eine Erwähnung und besteht |
| `tools/check_comment_refs.py` | `--check` schlägt fehl bei einem Kommentar der versionierten Quellen (C, Header, PIO, Python, Shell, YAML, CMake, TypeScript, JavaScript), der einen Test (`test_<name>`), einen Aufruf (`name()`), einen Typ (`name_t`), ein Makro, eine Variable oder Funktion ohne Klammern (`PDMINI_READ_STATE`, `press_pane`) oder eine Datei nennt, die der Baum nicht hat: ein Test ist ein Dateiname ohne Endung oder ein Bezeichner im Code; ein Aufruf, Typ oder Name wird in C unter `shared/`, `protocols/`, `firmware/`, `testbench/` und `test/host/` beurteilt, wenn sein Präfix mindestens 3 Definitionen des Baums beginnt; eine Datei mit Pfad, wenn ihr erster Ordner ein Ordner des Baums ist (der `include/`-Ordner eines Moduls darf fehlen), eine Datei ohne Pfad, wenn sie mit einem solchen Präfix beginnt; ein Absatz eines Kommentars, der ein SDK nennt, darf dessen Symbole und Dateien nennen; Platzhalter (`x.h`, `BRAND_panel.c`) und Dateinamen in `test/tools/` bleiben unbeachtet; ein Name darf um ganze Segmente eines Bezeichners kürzer sein; `tools/check_comment_refs_allow.txt` hält die Namen von Chips, Schaltplänen und SDKs mit ihrem Grund, und eine Zeile, die kein Kommentar braucht, schlägt fehl |
| `tools/check_stamps.py` | `--check` schlägt fehl bei einer Uhr minus `atomic_load()` in einem Ausdruck in den C-Quellen unter `shared/`, `protocols/`, `firmware/` und `testbench/`: ein Zeitstempel, den ein anderer Task zwischen den beiden Zugriffen schreibt, liegt 1ms voraus, und das vorzeichenlose Alter ergibt 49,7 Tage. Zuerst wird der Zeitstempel geladen, dann die Uhr gelesen. Ein Zeitstempel, der unter einer Sperre, in einer Struktur oder an eine Funktion übergeben wird, wird nicht erkannt |
| `tools/check_api_modules.py`, `tools/doxygen/` | `modules_shared.dox`, `modules_protocols.dox` und `modules_firmware.dox` halten je Modulordner der Doxygen-Eingabe eine `@dir`-Seite, `mainpage.dox` die Ebenen und die Modultabellen; `--check` schlägt fehl bei einem Modul ohne Seite, einer Seite ohne Modul, einer Seite ohne `@brief` und einer erzeugten Zeile in einer Datei; `--filter DATEI`, das die `Doxyfile` nennt, ergänzt beim Lesen durch Doxygen die Zeilen `Level`, `Entry points`, `Uses`, `Used by` und `Documentation`, die Tabellen und die Gruppen aus den `#include`-Zeilen, `tools/layers.txt`, den READMEs und den Kurzbeschreibungen; `--update` nimmt erzeugte Zeilen aus den Dateien; `layout.xml` stellt den Text eines Moduls über seine Dateien, `reference.css` passt die Seiten an ein Telefon an |
| `tools/flash_manifest.py` | wählt die Releases, die der Web-Flasher anbietet (die 6 neuesten und das neueste Stable-Release), und schreibt seinen Ordner `fw/` aus ihren heruntergeladenen Assets: je Release ein `manifest.json` mit Board, Chip, Datei, Größe, SHA-256 und Offset jedes Images, die Images und einen Index; prüft jedes Asset gegen `SHA256SUMS` und jedes ESP-IDF-Image gegen seinen Chip ([flasher/README.md](../flasher/README.md)) |
| `tools/gen_web_tokens.py` | schreibt die Farben der Webseiten aus `shared/theme/ui_theme.c`: `web/shared/tokens.css`, die Werte in `help/site/help.css` und `privacy/index.html`, dazu das Zeichen `rc` als Icon jeder Seite und der Wi-Fi-Seite des Panels. `--check` schlägt fehl, wenn eine Datei abweicht oder ein Farbpaar unter seinem Kontrast liegt (7 zu 1 für den Text des hellen Themas, 4,5 zu 1 für jedes andere Wort, 3 zu 1 für einen Rand) |
| `tools/web_nav.py` | enthält die Liste der Webseiten des Projekts (Configurator, das Panel im Browser, Web-Flasher, Log-Viewer, Inlay-Creator, Panel-Hilfe, Modelle von Nutzern, „Was zum Prüfstand gehört“) und schreibt sie mit ihren Regeln zwischen zwei Marken in `index.html` und `src/style.css` der vier Werkzeuge, in `web/panel-sim/index.html` und in `help/site/help.css`; `tools/help_site.py` und `tools/contributions_site.py` nehmen die Liste von dort; `--check` schlägt fehl, wenn ein Block abweicht |
| `tools/contributions_site.py` | baut die Seite mit den Modellen von Nutzern aus `contributions/models.json` (Titel, von wem, Original, Lizenz, Dateien, Bilder, Texte in beiden Sprachen) nach `build/contributions/`; eine fehlende Datei, Sprache, Urheberangabe oder Liste der Änderungen hält es an; `--check` schreibt nichts |
| `tools/problems.py` | schreibt `docs/Problems.md`, `docs/Problems-de.md`, die Hilfeseiten `help/content/en/problems.md` und `help/content/de/problems.md` und `help/problems.json` und die Tabelle der Problemnummern des Panels, `shared/text/include/ui_problems.def`, aus dem Ordner `help/problems/`, der jedes Problem einmal auf Englisch und Deutsch enthält; `--check` schlägt fehl, wenn eine Datei abweicht, wenn eine Text-ID eines Problems nicht in den Texttabellen steht oder sein Text den Wortlaut nicht zitiert, wenn Englisch und Deutsch in der Zahl der Schritte oder der Form einer Tabelle abweichen, wenn ein Problem keine Nummer hat oder eine teilt und wenn ein Verweis ins Leere führt; `--coverage` listet die Warnungen, Bus-Fehler-Texte und Ablehnungen der Texttabelle, die kein Problem nennt |
| `tools/pages_changes.py` | entscheidet, ob der Lauf eines Pull Requests in `pages.yml` überhaupt Web-Arbeit hat und ob ein Lauf ein vollständiger ist, mit den Tests und Browser-Tests des Configurators, oder nur die Seite des Configurators, die Hilfe und die API-Referenz baut: vollständig, wenn ein geänderter Pfad unter `configurator/`, `flasher/`, `viewer/`, `help/` oder `docs/img/` liegt oder `pages.yml`, `rcbench_version.h`, `ui_screen.h`, `tools/help_site.py`, `tools/render_ui.py`, `tools/flash_manifest.py` oder dessen Test oder eine Datei ist, die die Tests des Configurators lesen (`FULL_PATHS` im Werkzeug), und solange das Release in `configurator/package.json` keinen Tag hat; alle Jobs außer den Tests des Configurators, wenn er eine Datei ändert, die ein anderer Web-Teil liest, etwa eine Partitionstabelle oder `test/host/fixtures/` (`PART_PATHS`), das `Doxyfile` oder `tools/install_doxygen.sh`; sonst ohne Web-Arbeit. `test/tools/test_pages_reads.py` sammelt, was die Web-Tests und -Prüfungen außerhalb ihres Ordners lesen, und schlägt bei einer Datei fehl, die in keiner Liste steht; ein Push zählt seine Änderungen ab dem neuesten erfolgreichen Push-Lauf von `pages.yml` auf `main` und ist vollständig, wenn es keinen gibt |
| `tools/check_doc_names.py` | hält die Namen, die die Markdown-Seiten zitieren, am Quellbaum: Ein zitierter Pfad oder Dateiname existiert, und eine Zeilennummer dahinter liegt in der Datei, bei „`Name` in `Datei`“ enthält die Datei den Namen, ein mit seiner Datei zitierter Titel oder Kommentar steht dort, und auf einer deutschen Seite sind zwei oder mehr Wörter in Großbuchstaben und zitierte Meldungen das Deutsch der Oberfläche; jede Ausnahme ist eine Zeile in `tools/check_doc_names_allow.txt` mit Begründung; `--check` schlägt bei einem Treffer und bei einer Ausnahme fehl, die nichts trifft |
| `tools/check_holds.py` | hält jedes 2s-Halten des Panels in den C-Quellen von `shared/ui/` an sein Aufblitzen und seine Farbe: Ein begonnenes Halten wird je Frame weitergeschaltet und mit einem der Zeichenaufrufe des Haltens gezeichnet |
| `tools/check_privacy_page.py` | hält `privacy/index.html` an das, was eine statische Datenschutzseite enthalten darf: kein Skript, Verweis, Bild, Frame oder Formular außer den genannten, kein Platzhalter, beide Sprachabschnitte und der Sprachwechsel |
| `tools/gen_dial_rings.py` | schreibt `shared/dial/dial_rings.c`, die Deckungstabellen der 6 Ringe des Dial; `--check` schlägt bei einer Abweichung fehl |
| `tools/gen_ledstrip_ramp.py` | schreibt `shared/ledstrip/ledstrip_ramp.c`, die 256 Farben des Lichtstreifens am Anzeigemodul, 768B; `--check` schlägt bei einer Abweichung fehl |
| `tools/gen_licenses.py` | hält die Liste der fremden Komponenten in den Images von Panel und IOmcu und schreibt daraus `shared/ui/setup/about_gen.c` und die Tabellen von [Lizenzen](Licenses-de.md); `--check` schlägt bei einer Abweichung fehl |
| `tools/gen_printer_builtin.py` | schreibt `protocols/prnengine/prn_builtin_gen.c`, die Druckerdateien in der Firmware, aus `protocols/printers/`; `--check` schlägt fehl, wenn die Tabelle abweicht oder eine Datei abgelehnt wird |
| `tools/gen_sign_vectors.py` | schreibt `test/host/sign_vectors.h`: 48 Signaturen von Wegwerfschlüsseln aus `openssl` für den Host-Test der Signaturprüfung; `--check` prüft den eingecheckten Header mit `openssl` |
| `tools/gen_supvan_fixtures.py`, `tools/lzlit.py` | schreiben die erzeugten Fixtures der Host-Tests des Supvan-Etikettendruckers; `lzlit.py` ist der Referenz-Encoder, von dem `protocols/supvan/lzlit.c` ein Port ist; `gen_supvan_fixtures.py --check` schlägt bei einer Abweichung fehl |
| `tools/printer_bundle.py` | das Format des Bündels der Druckerdateien eines Release, `rcbench-printers-vX.Y.Z.txt`; `tools/printer_files.py --bundle` schreibt eines damit und `--check-bundle` prüft eines |
| `tools/protocols_asserted.py` | die Tabelle der Grenzen, die ein Modul unter `protocols/` mit dem Projekt teilt; `tools/check_protocols.py` hält die `_Static_assert` der Aufrufer daran |
| `tools/render_dial.py`, `tools/render_node.py`, `tools/render_rnode.py` | rendern die Bildschirme des Dial, des Anzeigemoduls und des Servo Moduls sowie der beiden Touch-Module auf dem Host als PNG, auf Englisch und Deutsch; `--check` schlägt fehl, wenn ein eingechecktes Bild abweicht |
| `tools/render_diff.py` | listet die Ansichten, deren Bild sich zwischen einem Basis-Commit (`origin/main`) und dem Arbeitsstand unterscheidet, in beiden Sprachen; `--check` endet bei einem Unterschied mit 1, `--keep DIR` behält die Bilder |
| `tools/sign_images.sh` | signiert die Firmware-Images und das Bündel der Druckerdateien eines Release mit dem Schlüssel in `SIGNING_KEY` (`sign DIR`) und prüft sie gegen einen öffentlichen Schlüssel (`verify PUBKEY DIR`) |
| `test/tools/` | pytest-Fälle für die Werkzeuge oben und für den Mock-Server des Dateimanagers: `python3 -m pytest test/tools` |
| `test/host/wa_page_dump.c`, `test/host/wa_mock_server.py`, `test/web/` | der Browser-Test des Dateimanagers der Wi-Fi-Seite, unten |
| `.clang-tidy`, `.cppcheck-suppress`, `ruff.toml` | Konfiguration für statische Analyse und Lint; jeder Befund ist ein Fehler. `ruff.toml` wählt die Docstring-Regeln (D) und für `tools/` die pydoclint-Regeln DOC201, DOC402 und DOC501 aus; keiner Datei sind die D-Regeln erlassen |

`doc_check.py` braucht Doxygen 1.18.0 und bricht bei einem anderen Release
mit Exit-Code 2 ab: `tools/install_doxygen.sh 1.18.0 <SHA-256 aus ci.yml>
PREFIX` installiert es als `PREFIX/bin/doxygen`.

`gen_font.py` sucht den Font in `RCBENCH_FONT_DIR`, dann in
`~/.local/share/fonts`, dann in den Systemfontverzeichnissen. `frame_cost.py`
braucht `valgrind`; die übrigen Werkzeuge benötigen einen C-Compiler und
Pillow. `mutate.py` braucht außerdem git und CMake, `ci_gate.py` das
Kommando `gh`. `sense_trace.py` braucht CMake und einen C-Compiler: es baut
`test/host/sense_trace_replay.c` nach `build-trace/`, wenn `--replay` kein
gebautes Programm nennt.

## Der Browser-Test des Dateimanagers

Der Dateimanager der Wi-Fi-Seite (`shared/webaccess/web/`) läuft in Chromium
gegen einen Mock des Panels. Der Test braucht kein Panel, keine Karte und
kein Netz.

| Teil | Aufgabe |
| --- | --- |
| `test/host/wa_page_dump.c` | ein Host-Programm, das CMake-Target `wa_page_dump`: schreibt die Seite, die `wa_page_main()` baut, auf Englisch und Deutsch, mit den Hervorhebungswörtern und -farben des Panels, dazu die Berichte des Servotests, wie das Panel sie schreibt, mit den Spans, die `text_hl_line()` jeder ihrer Zeilen gibt |
| `test/host/wa_mock_server.py` | liefert die geschriebene Seite Byte für Byte und beantwortet `/api/status`, `/api/list`, `/api/info`, `/api/file`, `PUT /api/file`, `/api/mkdir`, `/api/rename`, `/api/delete` und `/card/PATH` aus einer Karte im Speicher, mit dem JSON, den Headern, Statuscodes und Ablehnungen von `wa_api.c`, `If-Match` und `If-None-Match` mit 412 und 409 und dem Request-Guard von `wa_guard.c` (Host 421, Origin und `X-Rcbench-Upload` 403, Body-Grenzen von 1MiB für ein PUT und 1.024B für ein Formular 413). Eine Anfrage nach der anderen. Die Reason-Wörter und ihre Status liest er aus `wa_api.c`, die Sätze aus `ui_text.def`. Nur die Python-Standardbibliothek |
| `test/web/` | Playwright 1.64.0, die Version des Configurators, ein Worker, Chromium: `files.spec.ts` führt 28 Tests auf Englisch und auf Deutsch aus; `pictures.spec.ts` schreibt das Bild der Seite, das [FirstLogs](FirstLogs-de.md) zeigt, in den Ordner, den `WEB_PICTURES` nennt, und wird ohne ihn übersprungen |
| `test/tools/test_wa_mock_server.py` | pytest-Fälle des Vertrags des Mocks: der Guard, die Statuscodes, die PUT-Prüfungen, das Blättern, die Regeln für Rename, Move und Delete |

Die 28 Tests: Die Seite öffnet auf beiden Log-Ordnern, in jedem die neueste
Aufzeichnung gewählt, mit 3, 48, 49 und 97 Aufzeichnungen; ein leerer und ein
fehlender Ordner Auto-Aufzeichnungen; ein Ordner für beide Einstellungen; die
Orte, die ein Tab behält, und eine getauschte Karte; ein Ordner mit 49 Einträgen blättert als 48 und 1; ein Bericht
wird angezeigt und jede Zeile trägt die Klassen von `text_hl_line()`; eine
Änderung wird mit `If-Match` gespeichert; ein Speichern über eine geänderte
Datei bekommt 412 und die Frage nach den ungespeicherten Änderungen, BLEIBEN
behält die Änderung und NEU LESEN verwirft sie; das 2s-Halten von ÜBERSCHREIBEN
speichert mit dem ETag der Ablehnung; Upload, Upload über einen vorhandenen
Namen mit der Frage, neuer Ordner, Rename, Move und Delete (auch abgebrochen,
ein Lauf mit Label samt seinem Bericht ohne Label,
und ein Ordner, der eine Datei enthält); HERUNTERLADEN und INFO; die
Schreib-Buttons bei ARMED, bei Schreiben per Browser AUS und bei HALTEN. Jeder Test
schlägt außerdem bei einem nicht abgefangenen Skriptfehler der Seite fehl.

```bash
cmake -S test/host -B test/host/build -DCMAKE_BUILD_TYPE=Debug
cmake --build test/host/build --target wa_page_dump
cd test/web
npm ci
npx playwright install chromium
WA_PAGE_DUMP=../host/build/wa_page_dump npm run e2e
```

Der Test braucht Node.js 24. `E2E_PORT` nennt einen anderen Port als 4180. Der
Test macht 44 Läufe; 36 davon dauern 29s auf dem Entwicklungsrechner; die Zeit des Jobs auf dem
CI-Runner ist nicht gemessen.

Was der Mock nicht tut: den Zugangscode (Schreiben per Browser ZUGANGSCODE), das ZIP der
Karte, das Firmware-Update, `PANEL_BUSY`, eine volle Karte und das Halten auf
WI-FI am Panel. Seine Prüfungen von Host und Origin nehmen den eigenen Port
des Mocks, wo das Panel nur Port 80 nimmt. Das Verhalten der Seite mit den
4 Sockets des Panels und ihr Zeitverhalten auf dem ESP32-P4 sind nicht
abgedeckt.

## Das Panel im Browser

`web/panel-sim/build.sh --fetch-emsdk DIR` installiert Emscripten 7.0.5 nach DIR (1,6GB) und übersetzt die Bildschirme des
Panels in WebAssembly für die Seite [RCbench im Browser ausprobieren](https://subtilitas.github.io/rcbench/panel-sim/). Der
Browser-Test, die Host-Suite `test_panel_sim` und was die Seite ausführt:
[web/panel-sim/README.md](../web/panel-sim/README.md).

## Der Funk über den ESP32-C6

Wi-Fi und Bluetooth LE über den ESP32-C6 stehen auf [Der Funk über den
ESP32-C6](C6-de.md): die SDIO-Verdrahtung, die Managed Components, die Firmware
des C6, ihr Update und die Wiederherstellung, Fehler und der Bluetooth-LE-
Dienst.

## CI

| Workflow | Auslöser | Jobs |
| --- | --- | --- |
| `ci.yml` | Push auf `main`, Tag `v*`, das Label `ci` an einem Pull Request, sobald seine Reviews sauber sind (ein Push auf einen Pull Request startet keinen Lauf; jedes andere Label startet einen Lauf, der nichts baut und die Pflicht-Checks binnen 2min fehlschlagen lässt, danach braucht der Head `ci` abgenommen und neu gesetzt), manuell (`gh workflow run ci.yml --ref <branch>`, dessen Checks ein Pull Request nicht übernimmt) | Host-Suite in parallelen Jobs, zusammengeführt von dem Job, den der Branch-Ruleset verlangt; dieselbe Suite unter AddressSanitizer und UBSan (UndefinedBehaviorSanitizer), in drei Jobs über je ein Drittel der Tests; Coverage-Untergrenzen; der Codecov-Upload in einem eigenen Job, den keine vorgeschriebene Prüfung braucht und der fehlschlägt, wenn der Upload fehlschlägt; die Prüfungen, die erzeugte Dateien an ihre Quellen binden (Fonts, Platinenzeichnungen, Katzentabellen, ESC-Profiltabellen, Dateimanager-Texte); die Prüfungen von Dateigröße, Docs, Zahlen des Mutationslaufs, Wi-Fi-Geheimnissen, Einheiten, Schreibregeln, Webhilfe, `SECURITY.md`-Parsern, Wiki-Links, Screenshots und Textbreite; die Prüfung der übersetzten Formate; die Prüfung des Codes, den der IOmcu baut, auf Warteschleifen, Sleeps, blockierende Aufrufe und blockierende Ausgaben (`tools/check_loop_waits.py`); der Frame-Kosten-Job; die Prüfung der Protokollmodule; `tools/pio_budget.py --check`, das PIO- und DMA-Budget jedes Boards; clang-tidy 22.1.8 in 3 Shards und cppcheck 2.17.1 in 4 (`tools/ci_shards.py`) über `shared/`, die Kerne unter `protocols/` und `test/host/`, die Klassen warning, performance und portability von cppcheck über `firmware/` und die Pin-Treiber unter `protocols/`, und ruff; die pytest-Fälle der Werkzeuge; die Prüfung der Doxygen-Kommentare mit `tools/doc_check.py` gegen `tools/doc_check_baseline.txt`, die bei einem Pull Request auch bei jeder Warnung in einer C-Datei fehlschlägt, die er hinzufügt, oder auf einer Zeile, die er ändert, bei einer geänderten C-Datei ohne `@file`-Block mit `@brief` und bei einem Kommentarblock ohne `@brief`, den er hinzufügt oder bearbeitet; bei einem Pull Request die Mutationsprüfung der geänderten Zeilen von `shared/` und der Kerne unter `protocols/`, die meldet und bei einem Überlebenden nicht fehlschlägt; die Firmware-Images, die ein Pull Request erreichen kann, und alle auf `main`, bei einem Tag und bei einem manuellen Lauf (`tools/ci_changes.py`); das Image des C6-Funks aus dem Ordner `slave/` von esp_hosted mit ESP-IDF v6.1 für den ESP32-C6 (`c6.yml`, [Das C6-Image](C6-de.md#das-c6-image)); Panel-Builds mit ESP-IDF v6.1 für den ESP32-P4 in vier Varianten (`panel.yml`), darunter die, die ein Release veröffentlicht, jede mit der Prüfung der erzeugten sdkconfig gegen `sdkconfig.defaults` (`tools/check_sdkconfig.py`), der Prüfung des Images gegen seinen Update-Slot, der Stack-Prüfung und der Prüfung, dass es enthält, was seine Variante nennt, und sonst nichts: die IOmcu-Images, den Touch-Injector, die Frame-Zeilen der Konsole (`tools/check_perf_log.py`), das Konsolen-Relay und exFAT; die Images der Module und des Dial mit ihren Prüfungen (`node.yml`, `dial.yml`); IOmcu-Build mit pico-sdk 2.3.0 mit der Prüfung der Pinbelegung und der Stacks seiner zwei Kerne, ein zweiter mit `-DSENSE_TRACE=ON` und derselben Stack-Prüfung, der fehlschlägt, wenn das Standard-Image ein Trace-Symbol enthält, und ein dritter mit `-DIOMCU_CONSOLE=ON` und derselben Stack-Prüfung, der fehlschlägt, wenn das Standard-Image ein Symbol der Konsole enthält, und die Prüfung des SRAM-Spielraums jedes IOmcu-Images (`tools/check_ram.py`); der Build des Touch-Injectors mit pico-sdk 2.3.0 für `waveshare_rp2350_zero`, nicht hochgeladen; der Browser-Test des Dateimanagers (`Web file manager browser test`: das Target `wa_page_dump`, dann `test/web` mit Node.js 24 und Chromium, Traces und Screenshots 14 Tage lang nur bei einem Fehlschlag aufbewahrt); Firmware-Artefakte einschließlich eines zusammengeführten Panel-Images für Offset 0 |
| `docs.yml` | das Ende eines bestandenen CI-Laufs eines Push auf `main`; manuell, dann geht er weiter, wenn ein CI-Lauf des Commits bestanden hat, und wartet auf einen, der noch läuft (`tools/ci_gate.py`, höchstens 5400s) | spiegelt `docs/` dieses Commits ins GitHub-Wiki, außer das Wiki enthält einen späteren Commit |
| `mutation.yml` | sonntags 03:17 UTC, manuell | die Mutanten der Zeilen von `shared/safety` und `shared/outputs` (mehr als 10.000 Mutanten) in 12 parallelen Shards, 6 zugleich, ohne Obergrenze der Mutantenzahl; `shared/safety` steht vorn in der Liste, `arming.c`, `heartbeat.c`, `stop_latch.c`, `touch_loss.c` und `prog5v_lost.c` an ihrem Anfang, und Shard i nimmt jede 12. Mutante ab Platz i; nach 18000s startet in einem Shard keine mehr, das sind etwa 214 Mutanten zu je 84s, also läuft jede Mutante von `shared/safety` jede Woche und ein Teil derer von `shared/outputs`, der in 10 Läufen nacheinander an einem anderen Zehntel seiner Liste beginnt; ein Shard, der Mutanten übrig lässt, meldet das in einer Warnung am Lauf und in seiner Zusammenfassung, mit der Zahl je Datei; der letzte Job schlägt bei einer überlebenden Mutante in `shared/safety` fehl, die `test/mutation_accepted.toml` nicht nennt, und bei einem Shard ohne Ergebnis, und nennt neue Überlebende in `shared/outputs` ([Accepted survivors](../CONTRIBUTING.md#accepted-survivors)); das Ergebnis sind die Artifacts `mutation-full-0` bis `mutation-full-11` und die Job-Zusammenfassungen |
| `iomcu.yml` | von `ci.yml` und `release.yml` aufgerufen | die Images des IOmcu mit pico-sdk 2.3.0 in drei parallelen Jobs (`module`, `carriers`, `rsn9`) mit ihren Stack- und SRAM-Prüfungen; ein Release lässt die Builds mit Trace und Konsole und den Build `rsn` weg |
| `panel.yml` | von `ci.yml` und `release.yml` aufgerufen | das Image des Panels, ein Job je Variante: `release` (`-D RCBENCH_PERF_LOG=OFF`), `default`, `noinject` und `console`; ein Release baut nur `release`, mit den Schritten und Prüfungen der CI; Artefakte `panel-release` und `panel` (der Build `default`) |
| `node.yml`, `dial.yml` | von `ci.yml` und `release.yml` aufgerufen | die sechs Images der Module, je ein Job; das Image des Dial für den ESP32-S3 mit ESP-IDF v6.1, sein Testbuild mit `RCBENCH_DIAL_HOOKS=ON` und das Image des Guition-Knopfs, mit der erzeugten sdkconfig gegen `sdkconfig.defaults`, den Images gegen ihren Update-Slot und ohne Hook im veröffentlichten Image; Artefakte `node`, `dial` und `dial-k518` |
| `rpbb.yml` | von `ci.yml` aufgerufen | die Firmware des rpbb-Wandlers mit pico-sdk 2.3.0 für den RP2354B, mit jeder Funktion seiner GPIO-Map zur Compile-Zeit gegen `io_bank0.h` des SDK geprüft; kein Release enthält sie; Artefakt `rpbb` |
| `c6.yml` | von `ci.yml` und `release.yml` aufgerufen | das Image des C6-Funks und seine Prüfungen (`tools/c6_image.py`); Artefakt `c6` |
| `release.yml` | Tag `v*`, manuell für einen Tag | nimmt das Ergebnis der CI-Läufe des getaggten Commits, wartet auf einen, der noch läuft (`tools/ci_gate.py`), und baut, wenn einer bestanden hat, die Images mit `iomcu.yml`, `panel.yml`, `c6.yml`, `node.yml` und `dial.yml`, das des Panels mit den IOmcu-Images, packt sie mit Prüfsummen und erstellt ein Release, ein Pre-Release bei einem Release Candidate oder ungerader Minor-Nummer ([Releases](#releases)), und startet dann `pages.yml` auf `main`, damit der Web-Flasher das Release anbietet; daneben, ohne das Release aufzuhalten, läuft die Prüfung der Konfigurator-Daten (`configurator/core/tools/check-annotate.sh --warn-only`) und zeigt jede Warnung, etwa einen Release-Tag neuer als die Daten des Konfigurators, als Annotation und in der Zusammenfassung des Laufs |
| `pages.yml` | das Label `ci` an einem Pull Request, gleich was er ändert; ein Push auf `main`, der `configurator/`, `flasher/`, `viewer/`, `inlay/`, `web/shared/`, `web/panel-sim/`, `privacy/`, `contributions/`, `help/`, `docs/img/`, den Hilfe-Generator, `tools/flash_manifest.py`, das `Doxyfile` oder `tools/install_doxygen.sh` berührt (ein Push auf einen Pull Request startet keinen Lauf); ein Push auf `main` auch, wenn er die C-Quellen berührt; ein manueller Lauf auf `main`, den `release.yml` nach einem Release startet | Typprüfung, Tests, Datenprüfung, Größenbudget und Browser-Tests des Configurators; Typprüfung, Tests, Prüfung der Lizenzdatei, Größenbudget und Browser-Tests des Web-Flashers; Tabellenprüfung, Typprüfung, Tests, Größenbudget und Browser-Tests des Log-Viewers; Katalogprüfung, Typprüfung, Tests, Größenbudget, Bau der Einzeldatei und Browser-Tests des Inlay-Creators, und in einem eigenen Job die STEP-Dateien, die er schreibt, gelesen von Open CASCADE (`tools/inlay_step_check.py`); Typprüfung, Emscripten-Build, Größenbudget und Browser-Tests des Panels im Browser; die Firmware-Images der 6 neuesten Releases und des neuesten Stable-Release für den Flasher (`tools/flash_manifest.py`); der Bau der Webhilfe mit `tools/help_site.py`; die Seite mit den Modellen von Nutzern (`tools/contributions_site.py`); die C-API-Referenz, gebaut von Doxygen 1.18.0; bei einem Push auf `main` oder einem manuellen Lauf auf `main` veröffentlicht es die gebaute Seite auf GitHub Pages, mit der Webhilfe unter `help/`, der API-Referenz unter `api/`, dem Flasher unter `flash/`, dem Log-Viewer unter `logs/`, dem Inlay-Creator unter `inlay/`, dem Panel im Browser unter `panel-sim/` und den Modellen von Nutzern unter `contributions/`. Ein Lauf, der nur die C-Quellen, das `Doxyfile` oder `tools/install_doxygen.sh` ändert, baut die Seite des Configurators ohne ihre Prüfungen und startet keinen Browser-Test. Ein Pull Request, der keinen dieser Pfade berührt, startet keinen Job außer `Web apps`. Dieser Check meldet sich bei jedem Lauf: Er besteht, wenn jeder benötigte Job erfolgreich war oder keiner benötigt wird, und schlägt fehl, wenn ein benötigter Job fehlschlug, abgebrochen oder übersprungen wurde |

Jeder Job läuft auf Ubuntu 26.04 (`runs-on: ubuntu-26.04`), nicht auf
`ubuntu-latest`. Die Host-Suite läuft in parallelen Jobs: `Host suite,
build and ctest`, `Host suite under sanitizers (1/3)` bis `(3/3)`, `Host suite
coverage`, `Checks that hold prose and generated files to the tree` und `Frame
cost of every screen`. Jeder der drei unter Sanitizern baut und führt ein Drittel
der Tests aus (`tools/suite_shards.py`). Jeder Job installiert seine Pakete über die Composite Action
`.github/actions/host-deps`. Jede apt-Installation in der CI führt zuerst
`.github/actions/apt-prepare` aus: Sie entfernt die Google- und
Microsoft-Paketlisten des Runners, lässt einen Download, der 30s lang keine
Daten erhält, bis zu 3-mal neu starten, und führt `apt-get update` aus. `host-deps` hält die
heruntergeladenen `.deb`-Dateien in einem `actions/cache`-Eintrag, dessen
Schlüssel an der eigenen Datei hängt; ein langsamer Mirror kostet so nur die
Pakete, die sich seit dem Speichern geändert haben. valgrind kommt nur mit dem Input
`valgrind`: Es braucht die Debug-Dateien genau dieser C-Bibliothek. Der Job `Host suite, coverage and the checks that
hold prose to the tree` braucht sie, `Tool tests` und `Web file manager
browser test`, läuft auch, wenn einer von ihnen fehlschlägt, und schlägt fehl,
solange nicht alle erfolgreich sind; es ist der Name, den das Branch-Ruleset
verlangt. Die Compiler dieses Images
sind gcc 15.2 für den Host-Build und arm-none-eabi-gcc 14.2.1 für die IOmcu.

Ein Checkout lässt die STEP-Modelle in `hardware/` (mehr als 100 Dateien, mehr
als 500MB) weg, wenn der Job sie nicht liest. Er nimmt die Muster `/*` und
`!/hardware/**/*.step` mit `sparse-checkout-cone-mode: false`, und
`actions/checkout` holt dann die Dateiinhalte nicht, die es nicht auscheckt.
Die Jobs mit dem ganzen Baum führen `tools/inlay_catalogue.py`,
`tools/inlay_assembly_stl.py`, `tools/check_docs.py`, `tools/check_sizes.py`,
`tools/contributions_site.py` oder `pytest test/tools` aus oder lesen Dateien
von Release-Tags mit `git show`. `test/tools/test_ci_checkout.py` listet sie
mit dem Grund auf und schlägt fehl, wenn ein Job eines dieser Werkzeuge mit
den Sparse-Mustern ausführt.

Jeder Workflow mit einem Checkout setzt `GIT_HTTP_LOW_SPEED_LIMIT: 1000` und
`GIT_HTTP_LOW_SPEED_TIME: 60` in seinem `env`. Eine Git-Anfrage, die 60s lang
weniger als 1000 Bytes/s erhält, schlägt fehl, und `actions/checkout` führt
seinen Fetch bis zu 3-mal aus, im Abstand von 10s bis 20s. Ohne die Grenze
steht ein hängender Fetch bis zum Timeout des Jobs (10min bei einem
Webseiten-Job).

Die Image-Jobs laufen, wenn eine Änderung sie erreichen kann. Bei einem Pull
Request führt der Job `Which images the change reaches` `tools/ci_changes.py`
aus: Es liest aus den CMake-Dateien jedes Firmware-Projekts, aus welchen
Ordnern das Projekt gebaut wird, und vergleicht die geänderten Dateien damit.
Ein geändertes Werkzeug oder ein geänderter Workflow der Image-Jobs und eine
Datei, die das Werkzeug nicht kennt, starten jedes Image. Ein Push auf `main`,
ein Tag und ein manueller Lauf bauen jedes Image. Die Host-Suite, die Analyse
und die Prüfungen laufen, gleich was sich ändert. Die vorgeschriebenen Checks
`IOmcu (pico-sdk 2.3.0)` und `Panel (ESP-IDF v6.1, ESP32-P4)` fassen die
Image-Jobs zusammen. Sie nehmen einen übersprungenen Job nur hin, wenn die
Entscheidung erfolgreich war und diesen Job als nicht erreicht nennt; ein Job,
der fehlschlug, abgebrochen oder aus einem anderen Grund übersprungen wurde,
lässt sie fehlschlagen. Ein Pull Request, dessen Basis nicht `main` ist, meldet die
beiden und `Doxygen comments` mit dem Zusatz ` (base is not main)`: Die
Entscheidung und die geänderten Zeilen gelten für eine Basis, also fehlen die vorgeschriebenen Namen nach einem Wechsel der Basis auf
`main` bis zu einem neuen Lauf. Jeder Image-Job außer dem des C6 vergleicht außerdem
die Compile-Befehle seines Builds mit den Ordnern, die das Werkzeug fand, und
schlägt bei einem außerhalb fehl.

Vier Ergebnisse hängen vom verwendeten Runner-Image ab.
`tools/render_ui.py` und `tools/frame_cost.py` kompilieren mit
`-ffp-contract=off`, weil dieses gcc x86-64-v3 anpeilt, eine Multiplikation
und eine Addition zu einer Rundung verschmilzt und einzelne Pixel der Bögen
und Plot-Linien verschiebt. Die Coverage-Zahlen sind die
Zeilenzahlen von gcov für gcc 15.2; ein anderes gcc zählt einzelne Zeilen
anders. Die READMEs nennen die Gesamtzahl in ganzen Prozent, und
`tools/coverage.py --check` schlägt fehl, wenn sie um mehr als 1 Prozentpunkt
von der Messung abweicht. Die Untergrenzen, 94% gesamt und 85% je Datei,
haben keine Toleranz. Der Job `Host suite coverage` führt dieselbe Prüfung
bei einem Pull Request, bei einem Push auf `main` oder einen Tag und bei
einem manuellen Lauf aus. Die Tabelle je Datei steht in der Zusammenfassung
dieses Laufs und als `coverage.md` neben den Rohzahlen in `coverage.json` in
seinem Artefakt `coverage`. Verlangt die Prüfung eine neue Zahl, schreibt sie
`python3 tools/coverage.py --from-json coverage.json`.
Die Stack-Zahlen der
IOmcu in `docs/Performance-de.md` sind die von arm-none-eabi-gcc 14.2.1, das
auch ARM GNU 14.2.Rel1 liefert. Die Füllungen der Frame-Kosten-Tabelle in
derselben Datei sind cachegrind-Zählungen eines Builds auf diesem Image, mit
fester Umgebung ausgeführt (die Länge der Umgebung verschiebt den Stack und
damit eine Zählung um bis zu 9%); ein Rechner mit anderer libc kann abweichen, und
`tools/frame_cost.py --check-doc` lässt 3% eines Modus zu, mindestens 500
Fills.

clang-tidy läuft nicht über `firmware/`: es kompiliert jede Datei und braucht
die Header von ESP-IDF und pico-sdk, die der Analyse-Job nicht hat. Die
Klasse style von cppcheck läuft ebenfalls nicht über `firmware/`. Die
Host-Tests werden mit den Flags der Bibliotheken gebaut: `-Wall -Wextra
-Werror -Wshadow -Wconversion -Wno-sign-conversion`; `test/host/.clang-tidy`
listet die für sie abgeschalteten Checks, jeweils mit Grund.

clang-tidy und cppcheck laufen in Shards, Jobs über je einen Teil der Dateien:
3 für clang-tidy, 4 für cppcheck über `shared/`, `protocols/` und `test/host/`.
`tools/ci_shards.py` teilt die Dateien auf, und sein `--check` verlangt, dass
jede C-Datei in genau einem Shard steht. clang-tidy liest bei jedem Lauf jede
Datei; `Lint and static analysis` fasst seine Shards und den Lint-Job zusammen.
cppcheck behält sein Build-Verzeichnis (`--cppcheck-build-dir`) zwischen
CI-Läufen: Es liest eine Datei neu, wenn sie oder eine eingebundene Datei von
ihrem Eintrag abweicht, und gibt die Befunde der übersprungenen Dateien erneut
aus. Der Job `cppcheck` legt die Einträge der Shards zusammen und lässt cppcheck
über jede Datei laufen; dieser Lauf liest keine Datei neu und macht die
Prüfungen über Dateigrenzen hinweg. Der Cache des Verzeichnisses hat als
Schlüssel die cppcheck-Version. Nur ein Lauf auf `main` speichert ihn, und
jeder Branch stellt den neuesten von `main` her.

CI installiert pillow 12.3.0, gcovr 8.6, ruff 0.16.5 und pytest 9.1.1 in
genau diesen Versionen, Doxygen 1.18.0 aus dem offiziellen Linux-Release-Archiv
(`tools/install_doxygen.sh` prüft dessen SHA-256 gegen den Wert in `ci.yml`)
und cppcheck 2.17.1, gebaut aus dem offiziellen
Quellarchiv des Tags (`tools/install_cppcheck.sh` prüft dessen SHA-256 gegen
den Wert in `ci.yml` und bricht bei Abweichung ab; der Build wird nach Version
und Hash gecacht). Das cppcheck der Distribution ist älter (2.13 unter Ubuntu
24.04) und meldet anders; lokal 2.17.1 mit `tools/install_cppcheck.sh 2.17.1
<SHA-256 aus ci.yml> ~/cppcheck-2.17.1` oder aus einem Distributionspaket von
2.17.1 installieren. Jeder Job hat ein `timeout-minutes`-Limit: 100min für die Jobs, die mit `tools/ci_gate.py` auf CI warten (bis zu 5400s, 90min), 360min für den wöchentlichen Mutationslauf von `mutation.yml`, 5 bis 75min für die übrigen. ctest
bricht einen Test nach 300s ab. Ist die Umgebungsvariable `CI` gesetzt,
lässt ein fehlender C++-Compiler den CMake-Configure-Schritt der Host-Suite
fehlschlagen, und ein fehlendes `git`, `cmake` oder `cc` lässt die
End-to-End-Fälle von `tools/mutate.py` fehlschlagen. `tools/check_docs.py`
hält die Tags von pico-sdk und ESP-IDF dieser Seite an die in `ci.yml`,
`iomcu.yml` und `panel.yml`.

Jede Prüfung läuft lokal;
[CONTRIBUTING.md](https://github.com/subtilitas/rcbench/blob/main/CONTRIBUTING.md)
listet die Befehle.

Das Wiki muss vor dem ersten Lauf von `docs.yml` mindestens eine Seite
enthalten; sonst existiert das Wiki-Repository nicht und der Clone schlägt
fehl.

## Releases

Ein Release ist ein Tag `vMAJOR.MINOR.PATCH` auf `main` oder ein Release
Candidate `vMAJOR.MINOR.PATCH-rcN`. Das rc und die Minor-Nummer nennen
seine Art:

| Tag | Art | Auf GitHub | Beispiele |
| --- | --- | --- | --- |
| `-rcN`, jede Minor-Nummer | Testing-Release | Pre-Release, nie als Latest markiert | 0.24.0-rc1, 0.23.19-rc2 |
| ungerade Minor-Nummer | Testing-Release | Pre-Release, nie als Latest markiert | 0.21.0, 0.21.3, 0.23.0, 1.3.0 |
| gerade Minor-Nummer | Stable-Release | volles Release, als Latest markiert, außer ein neueres volles Release existiert | 0.22.0, 0.22.3, 1.4.0 |

Die Patch-Nummer trägt Korrekturen in beiden Arten: 0.21.1 korrigiert das
Testing-Release 0.21.0, 0.22.1 das Stable-Release 0.22.0.

Das N eines Release Candidate ist 1 bis 255, nur Ziffern, ohne führende
Null, nach einem kleingeschriebenen `-rc`. Es sortiert unter seinem finalen
Release und über dem Patch-Release davor: 0.23.18 < 0.24.0-rc1 <
0.24.0-rc2 < 0.24.0. `RCBENCH_VERSION_RC` in
`shared/link/include/rcbench_version.h` hält N, 0 für ein finales Release;
die Images tragen `MAJOR.MINOR.PATCH-rcN` als Versionstext und im
Dateinamen (`rcbench-panel-p4-v0.24.0-rc1.bin`,
`rcbench-dial-0.24.0-rc1.bin`). Die IDENTITY-Page des IOmcu trägt N ab
Protokoll 4.50 in Register 9: ein IOmcu auf einem Release Candidate meldet
sein `-rcN`, und sein Image unterscheidet sich vom Image jedes anderen rc. Das
STATUS-Paket der Module trägt N ab 0.24.1-rc8. Der Bluetooth-LE-Status des
Dial und BLE OTA (Over-the-Air-Update) tragen nur MAJOR.MINOR.PATCH: ein
Dial auf 0.24.0-rc1 meldet 0.24.0.

`release.yml` liest die Art mit `tools/release_kind.py`, bevor es auf CI
(Continuous Integration) wartet. Ein Tag im falschen Format lässt den Job
fehlschlagen; es wird nichts gebaut. Beim Veröffentlichen läuft das
Werkzeug noch einmal, mit den Tags der zu diesem Zeitpunkt auf GitHub verfügbaren
vollen Releases. Über alle Tags hinweg wird jeweils nur ein Release veröffentlicht. Ein Stable-
Release, das älter als ein veröffentlichtes ist, wird nicht als Latest
markiert:

```bash
python3 tools/release_kind.py v0.21.0   # kind=testing prerelease=true latest=false
python3 tools/release_kind.py v0.22.0   # kind=stable prerelease=false latest=true
python3 tools/release_kind.py v0.22.0 v0.20.0 v0.24.0   # kind=stable prerelease=false latest=false
```

### Ein Release vorbereiten

`shared/link/include/rcbench_version.h` ist die einzige Quelle der Version.
Zwei Befehle setzen die Nummern, einer vor dem Tag und einer nach dem
Release:

```bash
python3 tools/release.py bump X.Y.Z-rcN    # im Pull Request des Release
python3 tools/release.py pages X.Y.Z-rcN   # sobald das Release veröffentlicht ist
```

| | `bump` | `pages` |
| --- | --- | --- |
| Folgt | dem Baum | dem veröffentlichten Release: Wer die Webseiten liest, hat dessen Panel, nicht das des Baums |
| Schreibt | den Header, die Stellen in `docs/` und `help/`, die `tools/release_texts.tsv` nennt, jedes Bild des Panels, der Dials und der Module in beiden Sprachen | `configurator/package.json` und ihre Lock-Datei, `configurator/drawings/anchors.json`, die Anker von `configurator/core/catalogue.ts` und mit `tools/gen_panel_words.py` die Wörter des Panels im Konfigurator und im Flasher |
| Lehnt ab | eine Version, die nicht neuer ist (`--back` nimmt eine ältere und macht einen Schritt rückgängig), einen Baum, dessen Versionstexte sich widersprechen | ein Release, dessen Tag im Klon fehlt |

Beide enden mit der Liste dessen, was ein Mensch tut. Nach `bump` sind das
der Abschnitt in `CHANGELOG.md`, die Größe des Panel-Images und die Aussagen,
die die alte Version nennen. Auf dem Commit des Release schreiben
`./rc build iomcu iomcu-rbmod panel-release` und danach
`python3 tools/release.py size` die Größe in
[Performance](Performance-de.md) und in die englische Seite. Der Befehl macht keinen Commit und keinen Tag: Der Tag kommt auf den
gemergten Commit auf `main`.

`python3 tools/release.py --check` läuft in CI. Eine Seite, die kein genaues
Release braucht, sagt "das aktuelle Release". Ein Text, der die Version des
Baums nennt, hat eine Zeile in `tools/release_texts.tsv`: `place` für einen,
den `bump` schreibt, `measured` für eine Zahl, die an einer Version gemessen
ist, `limit` für die letzte oder erste Version eines Verhaltens und `fact` für
ein Datum oder ein Beispiel. Steht der Baum auf einem Release Candidate,
schlägt die Prüfung bei seiner Version außerhalb der Tabelle fehl; bei einem
finalen Release listet sie einen solchen Text und besteht, weil auch Beispiele
finale Releases nennen.

`https://github.com/subtilitas/rcbench/releases/latest` nennt das neueste
Stable-Release. 0.22 ist die letzte Release-Linie für das ESP32-S3-Panel,
und spätere Releases sind für das 7-Zoll-Display-Board mit ESP32-P4 von
Waveshare. Die Suche des Panels liest mit RELEASES auf STABLE unter SETUP >
UPDATES, dem Standard, das Latest-Release von GitHub und mit TESTING die 5
neuesten Releases. Die Linie des ESP32-P4-Panels hat keine Obergrenze: In beiden Einstellungen
bietet das Panel jedes Release an, das neuer ist als seine laufende Version. Die
Grenze 0.22.x mit dem zweiten Lesen, das STABLE dafür macht, gehört nur zur
Linie des ESP32-S3-Panels
([Bildschirme: Die Release-Linie](Screens-setup-de.md#die-release-linie)). Ein
Release lässt sich auch von Hand laden: seine
`rcbench-panel-p4-vX.Y.Z.bin` über die Browser-Seite des Panels, oder seine
Archive über USB (Universal Serial Bus), wie in
[Erster Lauf, §1](FirstRun-de.md#1-beide-platinen-flashen). Das
`rcbench-iomcu-vX.Y.Z.zip` des Releases und das Image, das das Panel
trägt, stammen aus demselben Commit. Ebenso `rcbench-c6-2.13.0.bin`, das
C6-Image, das ein Panel des Release für sein C6-Update lädt, und
`rcbench-c6-merged-2.13.0.bin`, das für
Header H4; ihre Namen tragen die Version von esp_hosted, und SHA256SUMS führt
beide. `rcbench-dial-<Version>.bin` und `rcbench-node-<Rolle>-<Version>.bin` des Releases
sind die Images, die ein Panel des Release für die Updates des Dial und der
Module lädt; SHA256SUMS hält den SHA-256, gegen den jeder Download geprüft
wird ([Bildschirme: Geräte-Images](Screens-setup-de.md#geräte-images)).
