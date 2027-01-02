# Der Funk über den ESP32-C6

<sub>[English](C6.md) · **Deutsch**</sub>

Der ESP32-C6 auf der Panel-Platine liefert dem ESP32-P4 Wi-Fi und Bluetooth LE
(Low Energy, BLE). Diese Seite beschreibt die Verdrahtung des C6, seine
Firmware, das Update über SDIO, die Wiederherstellung über Header H4 und den
Bluetooth-LE-Dienst.

## Wi-Fi über den ESP32-C6

Der ESP32-P4 hat kein Funkteil. Das 7-Zoll-Display-Board von Waveshare trägt
ein ESP32-C6-MINI-1-Modul, das als SDIO-Gerät (Secure Digital input/output)
am SDMMC-Host (SD/MMC host) des P4 auf Slot 1 hängt; die SD-Karte liegt auf
Slot 0. Der Wi-Fi-Code des Panels (`firmware/panel/components/wifi_access/`)
ruft die `esp_wifi`-API auf; zwei Komponenten aus der Espressif Component
Registry übertragen jeden Aufruf und jeden Netzwerk-Frame zum C6. lwIP
(lightweight IP stack), der Server der Seite und der TLS-Client (transport
layer security) laufen auf dem P4; der C6 betreibt das Funkteil.

| Signal | P4 | C6 |
| --- | --- | --- |
| CLK | GPIO18 | IO19 |
| CMD | GPIO19 | IO18 |
| D0 bis D3 | GPIO14 bis GPIO17 | IO20 bis IO23 |
| EN (chip enable), Low setzt zurück | GPIO54 | EN |

SDIO läuft mit 4 Bit Breite und 40MHz.
`components/board/include/board_pins.h` nennt die Pins (`BOARD_C6_*`),
`firmware/panel/sdkconfig.defaults` gibt sie an esp_hosted, und
`components/c6_link/c6_link.c` bricht den Build ab, wenn beide abweichen.
`c6_link` bringt die Verbindung hinter einem Mutex hoch, sodass sich jeder
Nutzer des C6 einen Reset und einen Start teilt: der Wi-Fi-Task ruft
`c6_link_up()` vor `esp_wifi_init()` auf, der Start von Bluetooth LE vor
NimBLE ([Bluetooth LE über den
ESP32-C6](#bluetooth-le-über-den-esp32-c6)).

### Die managed components

| Komponente | Version | Lizenz | Aufgabe |
| --- | --- | --- | --- |
| `espressif/esp_wifi_remote` | 1.6.5 | Apache-2.0 | die `esp_wifi`-API auf einem Chip ohne Funkteil |
| `espressif/esp_hosted` | 2.13.0 | Apache-2.0 | der SDIO-Transport und die Aufrufe zum C6 |
| `espressif/wifi_remote_over_eppp` | 0.3.3 | Apache-2.0 | von `esp_wifi_remote` verlangt; kompiliert, nicht gelinkt |
| `espressif/eppp_link` | 1.1.6 | Apache-2.0 | von der Zeile darüber verlangt; kompiliert, nicht gelinkt |
| `espressif/esp_serial_slave_link` | 1.1.2 | Apache-2.0 | von der Zeile darüber verlangt; kompiliert, nicht gelinkt |

esp_hosted 2.x: jede Datei, die das Panel aus der Registry kompiliert, steht
unter Apache-2.0, außer der protobuf-c-Laufzeit in esp_hosted, BSD-2-Clause.
Der aus der `.proto`-Datei erzeugte Nachrichtencode von esp_hosted gehört
Espressif, Apache-2.0; `dummy_src.c` von `esp_wifi_remote` ist eine leere
Datei ohne Lizenzzeile.
[NOTICE](https://github.com/subtilitas/rcbench/blob/main/NOTICE) enthält
Copyright und Lizenz von protobuf-c, die bei der Weitergabe eines
Panel-Images mitgegeben werden müssen.

`components/wifi_access/idf_component.yml` nennt die ersten beiden mit
exakter Version. `firmware/panel/dependencies.lock` hält alle fünf mit ihren
Hashes und ist eingecheckt. Der erste Build lädt sie von
`components.espressif.com` nach `firmware/panel/managed_components/`, das git
ignoriert, und prüft jede gegen ihren Hash. Ein späterer Build stellt keine
Anfrage: mit gefülltem Ordner läuft ein Build ohne Netzwerk durch. Ändere für eine
andere Version `idf_component.yml`, führe `idf.py update-dependencies`
aus und checke die neue Lock-Datei ein.

### Die Firmware des C6

Der C6 betreibt Espressifs esp_hosted-Co-Prozessor-Firmware. Mit welcher
Version das Board ausgeliefert wird, ist nicht veröffentlicht und hier nicht
bekannt. Beim ersten Wi-Fi-Start nach dem Einschalten setzt esp_hosted den C6
zurück: GPIO54 (EN) geht für 10ms auf Low, dann wartet esp_hosted fest
1.500ms (`CONFIG_ESP_HOSTED_SDIO_RESET_DELAY_MS`), startet den C6 als
SDIO-Karte und fragt alle 200ms nach seinem Start-Event. Danach schreibt
das Panel die Version des C6 auf die Konsole:

```
c6: C6: esp_hosted firmware 2.13.0 build 1 (rcbench build 1), host 2.13.0
```

`build` ist das Feld "build" der Versionsantwort von esp_hosted: Das
C6-Image des Release meldet die rcbench-Build-Nummer (siehe
[Das C6-Image](#das-c6-image)); die eigenen Builds von esp_hosted, die
ausgelieferte Firmware des Boards und die rcbench-Images der Releases bis
0.24.1-rc2 melden `-1`.

Eine C6-Firmware ohne die Versionsabfrage antwortet nach der Zeitgrenze von
esp_hosted für die Anfrage, 1s, mit
`c6: C6: firmware version not reported, host 2.13.0`. esp_hosted meldet
außerdem `Version mismatch: Host [2.13.0] > Co-proc [x.y.z]`, wenn Haupt-
oder Nebenversion abweichen. Laut Espressif kann ein Host mit einem älteren
Co-Prozessor laufen; dabei sind Zeitüberschreitungen bei Anfragen möglich. Das
Verhalten des Panels mit einer älteren C6-Firmware ist nicht gemessen. Ein
antwortender C6 wird einmal je Panel-Start zurückgesetzt. Spätere
Wi-Fi-Starts nutzen die bestehende Verbindung ohne erneuten Reset.

Am Panel der Station (2026-11-06) meldet der ausgelieferte C6
`transport: capabilities: 0xd` (Wi-Fi, HCI (Host Controller Interface) über
SDIO, BLE (Bluetooth Low Energy)) und `Version mismatch: Host [2.13.0] >
Co-proc [0.0.0]` und beantwortet die Versionsabfrage nicht. Ein
ausgelieferter C6 auf einem Waveshare ESP32-P4 7B hat das Update über SDIO
am 2026-12-18 mit dem 2s-Halten des Panels auf esp_hosted 2.13.0 angenommen,
mit der Panel-Firmware v0.24.1-rc6.

#### Das C6-Image

CI und das Release bauen die Firmware des C6 aus dem Ordner `slave/` der
esp_hosted-Komponente, die das Panel festlegt, 2.13.0, mit ESP-IDF v6.1 für den
ESP32-C6, mit der eigenen Konfiguration der Komponente: Wi-Fi und nur der
BT-Controller, dessen HCI über die SDIO-Verbindung im RAM läuft (VHCI); das
braucht der NimBLE-Host des Panels über VHCI. Der Workflow ist
`.github/workflows/c6.yml`; `tools/c6_image.py` kopiert das Projekt mit
`firmware/c6/dependencies.lock` (die 5 Registry-Komponenten des Slave mit
festen Versionen und Hashes), hängt `firmware/c6/sdkconfig.rcbench` an seine
Target-Defaults an, setzt den Build, den der C6 meldet (unten), und schlägt
fehl, wenn das Image keine ESP32-C6-Anwendung
`network_adapter` der festgelegten Version mit angehängtem SHA-256 ist, wenn es
nicht in den Anwendungs-Slot des C6 passt (`ota_0` und `ota_1` aus
`slave/partitions.esp32c6.csv`, je 1.966.080 Bytes), wenn der sdkconfig eine
dieser Einstellungen fehlt, wenn die kopierte `slave_control.c` den
rcbench-Build nicht meldet oder wenn der Build eine Festlegung der Lock-Datei
verschoben hat.

Das C6-Image behält die Version von esp_hosted, 2.13.0, und bekommt eine
rcbench-Build-Nummer dazu:

| Punkt | Wert |
| --- | --- |
| Version, die der C6 meldet | die von esp_hosted, 2.13.0 (Major, Minor, Patch der Versionsantwort) |
| Build, den der C6 meldet | `FW_C6_BUILD` aus `shared/fwupdate/include/fw_c6.h`, 1; das Feld "build" derselben Antwort (`esp_hosted_coprocessor_fwver_t.build`) |
| Wo er gesetzt wird | `tools/c6_image.py prepare` ändert die eine Zeile `resp_payload->build = -1;` der kopierten `slave/main/slave_control.c` auf den Build; es scheitert, wenn diese Zeile nicht genau einmal da ist |
| Andere Builds | die eigenen Builds von esp_hosted antworten `-1`; eine 0 liest der Host als `-1` |
| Wann er steigt | bei jeder Änderung von `firmware/c6/sdkconfig.rcbench` oder des Patches, die die esp_hosted-Version lässt |
| Dateinamen | unverändert: `rcbench-c6-<esp_hosted-Version>.bin` |

Das Panel zählt einen C6 nur dann als Build dieses Release, wenn er die
Version des Release und `FW_C6_BUILD` meldet. Jeder andere C6, auch die
ausgelieferte Firmware des Boards und die 2.13.0-Images der Releases bis
0.24.1-rc2, meldet `-1` und bekommt das Update angeboten.

| Punkt | Wert |
| --- | --- |
| `rcbench-c6-2.13.0.bin` (über SDIO gesendet) | 1.283.616 Bytes, 65,3% des C6-Slots, mit 8 Verbindungen gebaut; jede Verbindung belegt beim Start des Controllers etwa 1kB DRAM des C6 (Kconfig-Hilfe), der freie Heap ist nicht gemessen |
| `rcbench-c6-merged-2.13.0.bin` (über H4 ab 0x0 geflasht) | 1.349.152 Bytes: Bootloader, Partitionstabelle, otadata und die Anwendung |
| PSRAM des Panels, solange das Image gehalten wird | seine Länge, vom Download oder Lesen der Karte bis zum Neustart des Panels; 1.408 Bytes interner RAM für das Update (ein Puffer für einen Block von 1.400 Bytes) |

Das Panel-Image bringt es nicht mit. Das Release veröffentlicht es als
`rcbench-c6-2.13.0.bin`, benannt nach der esp_hosted-Version, die die
Host-Seite des Panels ausführt, und das Halten des Schritts C6-FUNK lädt es
aus dem Release, das das Panel ausführt, oder liest es aus `BENCH/UPDATES`
der SD-Karte, und prüft es, bevor es gesendet wird
([Bildschirme: Geräte-Images](Screens-setup-de.md#geräte-images)).

```bash
# das Image des C6 aus der Managed Component des Panels (ein Panel-Build
# lädt sie vorher nach firmware/panel/managed_components)
. ~/esp/esp-idf-v6.1/export.sh
cd firmware/c6
python3 ../../tools/c6_image.py prepare \
  ../panel/managed_components/espressif__esp_hosted slave
cd slave && IDF_TARGET=esp32c6 idf.py build \
  && idf.py merge-bin -o rcbench-c6-merged.bin
cd ../../.. && python3 tools/c6_image.py check firmware/c6/slave \
  firmware/c6/slave/build c6-dist
# für ein Panel ohne Netz: das Image auf der SD-Karte
mkdir -p /media/sdcard/BENCH/UPDATES
cp c6-dist/rcbench-c6-2.13.0.bin /media/sdcard/BENCH/UPDATES/
```

#### Das Update über SDIO

Auf UPDATES ist der C6 Schritt 3: Meldet er eine andere Version oder einen
anderen Build als das C6-Image des Release und sind die Schritte davor erledigt, trägt seine
Karte `2s HALTEN ZUM C6-FUNK-UPDATE`
([Bildschirme, Die Schritte](Screens-setup-de.md#die-schritte)).
Die Zeile C6-FUNK auf SETUP > UPDATES > EINZELNE UPDATES (OPTIONEN, Zeile
Einzelne Updates; [Bildschirme, Einzelne Updates](Screens-setup-de.md#einzelne-updates))
zeigt die Version, die der C6 beim
ersten Start seiner Verbindung gemeldet hat, oder `nicht gemeldet`, die
Version des Release, jede mit `bN`, wenn sie einen rcbench-Build trägt
(`C6-Funk: 2.13.0. Release: 2.13.0b1.`), und `2s HALTEN ZUM C6-FUNK-UPDATE`,
bei Version und Build des Release `2s HALTEN: C6-FUNK NEU INSTALLIEREN`.
Images einer esp_hosted-Version mit anderen Einstellungen melden dieselbe
Version; die Build-Nummer unterscheidet sie ([Das C6-Image](#das-c6-image)). Das Halten holt zuerst das
Image, solange es nicht im Speicher ist
([Bildschirme: Geräte-Images](Screens-setup-de.md#geräte-images)). Das Halten ist aktiv, wenn
die Verbindung
zum C6 nicht ausgefallen ist, die Bench SAFE ist und kein ARM wartet, der
Netzteilausgang aus ist, kein Aufzeichnungslauf offen ist, keine
Platinenzeichnung geladen wird, weder das IOmcu-Update noch Download oder
Installation des Panels laufen, das WLAN aus ist, die Start-Task `blestart`
von Bluetooth LE nicht läuft, kein Update eines Bluetooth-Geräts läuft und keine
Servo- oder ESC-Programmierung einen Port belegt
([Bildschirme: Die Funkgeräte](Screens-setup-de.md#die-funkgeräte)). Ein Tippen auf das graue Halten zeigt den Grund
im Alarmband. Das Update läuft auf der Task `c6upd` (Kern 0, Priorität 2, Stack
4.096 Bytes, beim ersten Update angelegt), ein Schritt nach dem anderen:

| Schritt | Aufruf | Grenze | Endet als |
| --- | --- | ---: | --- |
| Verbindung | `c6_link_up()`, dann die Version des C6 | 30.000ms | `Der C6-Funk antwortet nicht, WLAN ist aus. Starte das Panel neu.`; ein C6, der die Version des Release meldet, bekommt das Image trotzdem |
| Beginn | `esp_hosted_slave_ota_begin()`: der C6 löscht den Slot, aus dem er nicht läuft | 20.000ms | ein Fehler: `Der C6-Funk nimmt kein Update über SDIO an. Flashe ihn über Header H4.` |
| Schreiben | `esp_hosted_slave_ota_write()`, 1.400 Bytes je Aufruf, 4 Aufrufe je Schritt | 10.000ms je Schritt | ein Fehler: noch einmal der Ende-Aufruf, der das OTA-Handle des C6 freigibt, dann `C6-Update abgebrochen: Schreiben fehlgeschlagen. Vorherige Firmware läuft.` |
| Ende | `esp_hosted_slave_ota_end()`: der C6 prüft den SHA-256 des Images | 10.000ms | `... kam beschädigt an, neu versuchen ...` |
| Aktivieren | `esp_hosted_slave_ota_activate()`, nur bei einem C6, der 2.6.0 oder neuer gemeldet hat | 10.000ms | `... startete nicht, neu versuchen ...` |

Ein Schritt über seiner Grenze beendet das Update mit `C6-Update
abgebrochen: keine Antwort. Vorherige Firmware läuft.`; danach wird nichts
mehr gesendet, und die späte Antwort des Schritts wird verworfen. Jede Grenze
liegt über der eigenen Antwortzeitgrenze von esp_hosted für den Aufruf (15s
für Beginn, 5s für die anderen). Der C6 behält den Slot, aus dem er startet,
bis zum Aktivieren (C6-Firmware ab 2.6.0) oder bis zum Ende-Aufruf (ältere
Firmware und ein C6, der keine Version meldet: er bekommt keinen
Aktivieren-Aufruf). Nach einem Erfolg meldet das Band in Grün `C6-Funk auf 2.13.0
aktualisiert. Das Panel startet neu.`, und das Panel startet 3s später neu,
damit Host und C6 ihre Verbindung neu aufbauen. Der Neustart beendet den
Heartbeat, und die Notiz des Update-Laufs ist ein Schreibvorgang im Flash
des Panels. Beide warten auf einen Prüfstand in SAFE ohne wartendes ARM, mit
Netzteilausgang und 5V der PROG-Ports aus, ohne Holen oder Ablegen einer
Platinenzeichnung und ohne Programmierung, die einen Port belegt. Solange sie
warten, lautet der Alarm `C6-Funk auf 2.13.0 aktualisiert. Neustart, sobald
alle Ausgänge aus sind.`, alle 30s erneut, und das Halten der Zeile
bleibt grau. Ein Tippen darauf zeigt `C6-Funk aktualisiert. Neustart, sobald
alle Ausgänge aus sind.`

Vom Start des Updates bis zu diesem Neustart, und bis ein Schritt über seiner
Grenze zurückkehrt, startet kein WLAN, Installation des Panels,
GitHub-Prüfung und IOmcu-Update warten, und vier Anforderungen werden mit
einem Alarm abgelehnt:

| Anforderung | Alarm |
| --- | --- |
| SERVO EIN, MOTOR EIN | `Einschalten gesperrt: Das C6-Funk-Update läuft. Warte, bis es fertig ist.` |
| NETZTEIL EIN von SUPPLY | `Netzteil bleibt aus: Das C6-Funk-Update läuft. Warte, bis es fertig ist.` |
| PROG 5V EIN | `PROG 5V bleibt aus: Das C6-Funk-Update läuft. Warte, bis es fertig ist.` |
| Start einer Programmierung: KST CONNECT, Hitec öffnen, ESC über die Signalleitung öffnen und betreten | `Programmierung nicht gestartet: Das C6-Funk-Update läuft. Warte, bis es fertig ist.` |

Jedes AUS, auch SERVO AUS und MOTOR AUS, STOP und das VERLASSEN einer Programmierung werden nie abgelehnt.
Kein Update startet, solange eine Programmierung einen Port belegt: Das
Halten ist grau mit `C6-Update erst ohne Programmierung: Tippe dort auf VERLASSEN, bei ESC WIRE auf PIN ZURÜCK.`. Start einer Programmierung und
Halten des Updates im selben 5-ms-Durchlauf der Control-Task starten nie
beide: Jede Task veröffentlicht ihr Flag, bevor sie das der anderen liest,
also wird mindestens einer der beiden abgelehnt. Eine gestartete
Programmierung zählt 2.000ms lang als belegter Port, oder bis der IOmcu den
Port als belegt meldet. Die Dauer eines Updates ist nicht gemessen.

Die anderen Updates lehnen dieselben drei Einschaltungen und Starts ab,
solange sie laufen: das Update des IOmcu und das Update des Dial oder
eines Moduls vom Halten bis zu seinem Ende. Der
Alarm nennt das laufende Update, zum Beispiel `Netzteil bleibt aus: Das Dial-Update läuft. Warte, bis es fertig ist.`, `PROG 5V bleibt aus: Das IOmcu-Update läuft. Warte, bis es fertig ist.` oder `Programmierung nicht gestartet: Das Modul-Update läuft. Warte, bis es fertig ist.`. SERVO EIN und MOTOR EIN melden
`Einschalten gesperrt: Das IOmcu-Update läuft. Warte, bis es fertig ist.` oder, für das Dial und jedes Modul,
`Einschalten gesperrt: Ein Funkgerät wird aktualisiert. Warte, bis es fertig ist.`. Auch während des Updates
des IOmcu startet das WLAN nicht.

Konsolenzeilen, Tag `rcbench`:

```
I (…) devimg: rcbench-c6-2.13.0.bin: 2.13.0 1283616 bytes, SHA-256 <4 bytes>, from GitHub
I (…) rcbench: C6 update: esp_hosted 2.13.0, 1283616 bytes
I (…) rcbench: C6: updated to esp_hosted 2.13.0, 1283616 bytes; restarting in 3000ms
W (…) rcbench: C6: the restart waits for SAFE with all outputs off
E (…) rcbench: C6 update: begin refused, error 0x<e>; the C6 takes no update over SDIO
E (…) rcbench: C6 update ended <result> in phase <phase>, error 0x<e>, <n> of 1283616 bytes; the C6 keeps its firmware
W (…) rcbench: C6 update refused: row <row>, reason <why>
```

#### Wiederherstellung über Header H4

Ein C6 ohne startende Firmware, oder einer, der das Update über SDIO
ablehnt, nimmt das zusammengeführte Image über seine eigene serielle
Schnittstelle an. Header H4 führt UART0 des C6 (TXD0, RXD0), GND und seinen
Strapping-Pin IO9; die Reihenfolge der Pins von H4 ist hier nicht erfasst und
wird vom Bestückungsdruck des Boards abgelesen. IO9 auf Low, wenn der C6 aus
dem Reset kommt, startet seinen ROM-Download-Modus. EN liegt nicht auf H4:
GPIO54 des Panels treibt ihn.

1. Schalte das Panel aus. Prüfe das Image:
   `sha256sum -c SHA256SUMS --ignore-missing` im Ordner mit
   `rcbench-c6-merged-2.13.0.bin` und `SHA256SUMS` des Release.
2. Verdrahte einen 3,3V-USB-UART-Adapter (Universal Asynchronous
   Receiver-Transmitter): sein RX an H4 TXD0, sein TX an H4 RXD0, sein GND an
   H4 GND. Lege H4 IO9 auf GND.
3. Schalte das Panel ein. Öffne weder WI-FI noch das Halten von C6-FUNK: ein
   Wi-Fi-Start setzt den C6 über GPIO54 zurück und beendet das Flashen.
4. Flashe ohne Reset durch den Adapter (seine Leitungen DTR und RTS
   erreichen keinen Pin des C6):

   ```bash
   python -m esptool --chip esp32c6 -p /dev/ttyUSB0 -b 460800 \
     --before no-reset --after no-reset \
     write-flash 0x0 rcbench-c6-merged-2.13.0.bin
   ```

   esptool 5 schreibt den Befehl `write-flash`, esptool 4 `write_flash`.
5. Schalte das Panel aus, nimm IO9 von GND, schalte es ein und starte Wi-Fi
   einmal. Die Konsole zeigt `c6: C6: esp_hosted firmware 2.13.0 build 1
   (rcbench build 1), host 2.13.0`, die Zeile C6-FUNK
   `C6-Funk: 2.13.0b1. Release: 2.13.0b1.`

Das zusammengeführte Image schreibt die ganze Partitionstabelle, also werden
NVS (Non-Volatile Storage, 16KiB ab 0x9000) und otadata des C6 neu
geschrieben; der C6 hält keine Einstellung, die das Panel braucht.

### Fehler

`esp_hosted_connect_to_slave()` gibt `ESP_OK` zurück, ob der C6
hochgekommen ist oder nicht (`esp_hosted_api.c` 177-192). Das Panel nimmt
das Event `ESP_HOSTED_EVENT_TRANSPORT_UP` von esp_hosted als Antwort und
wartet darauf höchstens 1.000ms, nachdem dieser Aufruf zurückgekehrt ist
(`c6_link.c`). Ein zweiter Aufrufer wartet am Mutex, bis der erste Aufruf
endet, und bekommt dann dessen Ergebnis.

- Ein C6, der nicht als SDIO-Karte startet: esp_hosted gibt nach dem Start
  der Karte auf, mindestens 1.500ms nach dem Reset von 1.520ms; 1 Reset.
- Ein C6, der als Karte startet und kein Start-Event schickt: esp_hosted
  fragt 100-mal im Abstand von 200ms und setzt den C6 nach 50 und nach 100
  Abfragen erneut zurück (`transport_drv.c` 227-252); 3 Resets, etwa 25s.
- In beiden Fällen scheitert der Start, WI-FI zeigt den gescheiterten
  Start, und das Panel hält den C6 im Reset (GPIO54 auf Low). Spätere
  Starts scheitern sofort, ohne Reset. Prüfstand und Anzeige laufen derweil
  weiter; der Start des Funkteils läuft in einem eigenen Task.
- Eine Verbindung, die während einer Sitzung ausfällt: esp_hosted sendet
  `ESP_HOSTED_EVENT_TRANSPORT_FAILURE`. Das Panel hält den C6 im Reset, und
  die Sitzung endet als gescheiterter Start. Mit dem C6 im Reset halten die
  51-kΩ-Pull-ups seine SDIO-Leitungen auf High, sodass der Lese-Task von
  esp_hosted, Priorität 23 auf Kern 0, wartet, statt in einer Schleife zu
  scheitern; auf einem Board ist das nicht gemessen. esp_hosted startet das
  Panel dafür nicht neu (`CONFIG_ESP_HOSTED_TRANSPORT_RESTART_ON_FAILURE=n`).

Ein Start der Verbindung, der mit weniger als 4.096 Bytes DMA-fähigem
internem RAM in einem Block scheitert (`FW_C6_LINK_RAM_MIN`,
`fw_c6_link_judge()`), zählt als ZU WENIG INTERNER RAM, nicht als C6, der
nicht antwortet. Der SDIO-Host belegt beim Start des C6 als Karte einen
512-Byte-DMA-Puffer (`sdmmc_allocate_aligned_buf()` von ESP-IDF), esp_hosted
danach einen DMA-Puffer je Paket. Auf einem Panel mit 0.24.1-rc2
(Konsolenlog des Testers, 2026-12-15) waren bei laufenden Tasks 20.107 Bytes
internes RAM frei, der Start der Karte fand 608 Bytes in einem Block, und 15
Versuche endeten mit `sdmmc_allocate_aligned_buf: not enough mem`. Dann
zeigt die Zeile C6-FUNK `C6-Funk: ZU WENIG INTERNER RAM.`, ihr graues
Halten `ZU WENIG INTERNER RAM für die Verbindung zum C6-Funk. Starte das
Panel neu.`, Schritt 3 von UPDATES `ZU WENIG RAM` und WI-FI `WLAN konnte nicht starten, zu wenig Speicher ist frei. Starte das Panel neu.` Der erste Start der Verbindung
schreibt den RAM davor und nach dem Aufbau:

```
I (…) c6: C6: link start; internal RAM <n> B free, largest DMA block <n> B
W (…) c6: C6: under 4096B of DMA-capable internal RAM in one block: the card's start may fail
E (…) c6: C6 start failed: not enough internal RAM before Wi-Fi came up: C6 held in reset; the panel restarts once with Bluetooth off
I (…) c6: C6: link up; internal RAM <n> B free, largest DMA block <n> B
```

Der interne RAM des Images hat eine Obergrenze: `tools/psram_bss.py`
lässt einen Build scheitern, dessen `.dram0.bss` und `.dram0.data` zusammen
über 240.000 Bytes liegen (`DRAM_MAX`), und
`firmware/panel/main/psram_bss.lf` legt den Zustand der Bildschirme ins
PSRAM ([Leistung: Interner RAM](Performance-de.md#interner-ram)).

Was auf eine ausgefallene Verbindung folgt, hängt davon ab, wann sie
ausfällt (`fw_c6_on_link_fail()` in `shared/fwupdate/fw_c6.c`, `c6_link.c`):

| Ausfall | Was folgt |
| --- | --- |
| Bevor Wi-Fi zum ersten Mal lief, in einem Start mit Bluetooth LE: der C6 antwortet beim Start von Bluetooth LE nicht (dem ersten Nutzer der Verbindung nach dem Einschalten), oder die Verbindung fällt aus, während der Host startet | der C6 bleibt im Reset; der Alarm `C6-Funk beim Start ausgefallen. Das Panel startet ohne Bluetooth neu.`; das Panel startet einmal neu, frühestens 3s später, und nur, wenn keine Sperre von `fw_c6_bench_busy()` gilt: ARMED oder ein wartendes ARM, Netzteilausgang oder PROG 5V an, das Update des C6 oder des IOmcu, Download oder Installation des Panels, das Update oder der Image-Abruf eines Bluetooth-Geräts, ein Servo- oder ESC-Programmer an einem Port des IOmcu oder eines Moduls, ein offener Aufzeichnungslauf, ein Kartenauftrag (DATEIEN, ein Schreiben der WLAN-Seite, ein Screenshot oder eine Logikanalysator-Sicherung), der Abruf der Platinenzeichnung, eine Einstellungssicherung oder ein Etikettendruck. Solange der Neustart aussteht, werden ARM, EIN des Netzteils, PROG 5V EIN, der Start eines Programmers, das IOmcu-Update und die Installation des Panels wie bei einem C6-Update abgelehnt (sonst `C6-Funk beim Start ausgefallen. Schalte alle Ausgänge aus: Neustart ohne Bluetooth.`, alle 30s erneut) |
| Im Start nach diesem Neustart | Bluetooth LE startet nicht; der Wi-Fi-Start setzt den C6 zurück (GPIO54) und baut die Verbindung auf wie bei jedem Start; die Zeile C6-FUNK zeigt unter den Versionen `Bluetooth ist aus, der C6 startete nicht: Starte das Panel neu.`, jedes Bluetooth-Gerät `BLUETOOTH AUS: C6-FEHLER`; das Update C6-FUNK läuft wie in jedem Start |
| Ein zweiter Ausfall in diesem Start | der C6 bleibt bis zum nächsten Neustart im Reset; kein weiterer Neustart |
| Nachdem Wi-Fi im Start einmal lief | der C6 bleibt bis zum nächsten Neustart im Reset; kein Neustart |

Der Neustart hinterlässt eine Marke im internen RAM, den `esp_restart()`
behält (`__NOINIT_ATTR`, ein Magic Word und sein Komplement). Der nächste
Start liest sie einmal, nur nach einem Software-Neustart, und löscht sie:
Der Start danach startet Bluetooth LE wieder und hat seinen eigenen
Wiederholversuch. Einschalten, Watchdog-Reset oder Panic lesen keine Marke.
Der Neustart hält den Heartbeat an; der IOmcu schaltet alle Ausgänge ab,
die bei der SAFE-Bench, auf die er wartet, schon aus sind.

Konsolenzeilen, Tag `c6` und die des Panels:

```
E (…) c6: C6 link failed before Wi-Fi came up: C6 held in reset; the panel restarts once with Bluetooth off
W (…) rcbench: C6: the restart with Bluetooth off waits for SAFE with all outputs off
W (…) rcbench: C6: restarting once with Bluetooth off
W (…) ble: Bluetooth off for this start: the C6 link failed at the start before; Wi-Fi only
E (…) c6: C6 link failed in the restart with Bluetooth off: C6 held in reset, Wi-Fi and Bluetooth are off until the panel restarts
```

`did not answer` steht statt `link failed` bei einem C6, der kein
Start-Event geschickt hat.
- Vom Ausfall bis Wi-Fi aus: die Event-Schleife stellt das Event zu (nicht
  gemessen), der Task des Funkteils sieht es binnen 100ms und nimmt das
  Funkteil ohne die zwei Anfragen an den C6 herunter, `esp_wifi_stop()` und
  `esp_wifi_deinit()`, die jeweils erst mit der Antwort-Zeitüberschreitung
  von esp_hosted nach 5s enden würden. Das Herunterfahren wartet bis zu
  1.500ms auf eine laufende GitHub-Abfrage. Auf einen Task, der danach
  noch in einer Namensauflösung steht, wartet es nicht: Er endet, wenn lwIP
  die Auflösung aufgibt, und bis dahin startet kein Abruf.
  Die Zeit auf einem Board ist nicht gemessen.

Die folgenden Einschränkungen liegen in esp_hosted. Jede führt zu einem
Abbruch und anschließendem Neustart des Panels:

- Meldet der Co-Prozessor in seinem Start-Event einen anderen Chip als den
  ESP32-C6 (`transport_drv.c` 697-702), ein Init-Event länger als 64 Byte
  (`transport_drv.c` 875-881) oder einen Streaming-SDIO-Modus, den der Host
  nicht unterstützt (`transport_drv.c` 944-947). Das Start-Event kommt beim ersten
  Wi-Fi-Start nach dem Einschalten.
- Scheitert ein CMD52-Zugriff (ein einzelnes Register) auf den C6, während
  esp_hosted die Karte startet: `ESP_ERROR_CHECK` auf die Register für
  Interrupt-Freigabe, Busbreite und Blockgröße
  (`port_esp_hosted_host_sdio.c` 131-134, 195-217). Ein C6, der während
  eines Wi-Fi-Starts nur teilweise antwortet, kann das auslösen.
- Lassen sich der SDMMC-Controller oder sein Slot 1 nicht einrichten, oder
  fehlt der Speicher für die Queues, die Pufferpools oder die Tasks von
  esp_hosted, hält esp_hosted das Panel beim Start mit einer Assertion an,
  vor `app_main()` und bevor die Anzeige etwas zeigt. Es richtet diese bei
  jedem Start ein, auch mit Wi-Fi aus.

Die Release-Prüfung beim Start startet das Funkteil von selbst: mit der
Erinnerung in SETUP > UPDATES an (`SET_UPD_REMIND`, ab Werk an) und einem
gespeicherten Heimnetz fragt das Panel nach jedem Einschalten GitHub nach
einem Release. Ein anhaltender Fehler einer der oben genannten Arten startet das Panel dann
bei jedem Einschalten neu, bis du die Erinnerung ausschaltest oder das gespeicherte Heimnetz
löschst.

Die SD-Karte auf Slot 0 und der C6 auf Slot 1 teilen sich einen
SDMMC-Controller:

- Der SDMMC-Treiber von ESP-IDF v6.1 nimmt für jeden Befehl den Mutex des
  Controllers und setzt den Taktteiler des Slots, zu dem der Befehl
  gehört, darin (`sd_host_slot_sdmmc_do_transaction()`,
  `components/esp_driver_sdmmc/src/sd_trans_sdmmc.c`); das Anmelden eines
  Slots setzt keinen Takt. Ein Einbinden auf Slot 0 und der Verkehr des C6
  auf Slot 1 kommen Befehl für Befehl abwechselnd dran. Welche Auswirkungen ein
  Taktwechsel zwischen zwei Befehlen auf eine Übertragung über den anderen Slot
  hat, ist nicht gemessen.
- ESP-IDFs Einbinden meldet Slot 0 selbst an dem Controller an, den
  esp_hosted angelegt hat (`sdmmc_host_init()` gibt den vorhandenen
  Controller zurück). Bei einem Fehler danach nimmt es Slot 0 wieder
  heraus, und der Controller verschwindet nur, wenn kein Slot mehr
  angemeldet ist (`components/fatfs/vfs/vfs_fat_sdmmc.c`,
  `components/esp_driver_sdmmc/legacy/src/sdmmc_host.c`). Ein Slot 0, der
  nicht gestartet ist, hat kein Handle, und sein Herausnehmen ändert
  nichts. `storage.c` überlässt den Start von Slot 0 dem Einbinden: Ein
  vorher gestarteter Slot 0 lässt den eigenen Start des Einbindens mit
  `ESP_ERR_INVALID_STATE` scheitern.

### Kerne und Speicher

Auf dem ESP32-P4 läuft ein Task, der über `xTaskCreate()` oder
`xTaskCreatePinnedToCore()` ohne Kern angelegt wird, auf Kern 0, und Kern 1
gehört der Control-Task und den dort festgelegten Tasks. Dafür linkt das
Panel mit `--wrap=xTaskCreatePinnedToCore`
(`components/c6_link/c6_link.c`): esp_hosted legt 6 Tasks mit
Priorität 23 an, ohne einen Kern zu nennen. `xTaskCreateStatic()` und die
Aufrufe `xTaskCreate*WithCaps()` sind nicht umgeleitet; esp_hosted nutzt
`xTaskCreateStatic()` nur mit `CONFIG_ESP_HOSTED_DFLT_TASK_FROM_SPIRAM`,
das den Build abbricht. Die Konsole listet beim Start jeden Task,
`task <Name> core <0|1|any> priority <n>`.

Beim Start wartet Kern 1 in `esp_startup_start_app_other_cores()`
(ESP-IDF `components/freertos/app_startup.c`), bis der Scheduler von
Kern 0 läuft. ESP-IDF v6.1 liest dort `port_xSchedulerRunning[0]` in einer
Schleife aus zwei Befehlen ohne Pause, während Kern 0 den Main-Task anlegt
und seinen Stack löscht. Das Panel baut eine Kopie der Komponente freertos,
in der diese Schleife etwa alle 10us einmal liest; zwischen zwei Lesezugriffen
zählt sie in Registern 2000 herunter (`firmware/panel/core1_wait.cmake`).
Das Konfigurieren bricht ab, wenn die Schleife nicht genau einmal gefunden
wird.

| Image | Starts | Hänger vor `app_main()` |
| --- | ---: | ---: |
| Release 0.23.9, Schleife unverändert | 60 | 11 |
| Quelle von Release 0.23.9, Schleife etwa alle 10us | 60 | 0 |
| Quelle von Release 0.23.9, Schleife ohne Pause, nicht komprimiert | 60 | 0 |

Gemessen an einem Waveshare-ESP32-P4-Board (Chip-Revision 3.2) am
2026-11-08, abwechselnd in Blöcken zu 20 Starts im Abstand von 20s. Ein
Hänger endet nach `sleep_gpio: Enable automatic switching of GPIO sleep
configuration`: Kern 0 bleibt an einem Schreib- oder Lesezugriff im
internen Speicher hängen und der Watchdog setzt den Chip nach 10s zurück,
oder der Start endet in einem Store Access Fault. Bei jedem Hänger mit
gesicherten Programmzählern stand Kern 1 in der Schleife. Images mit der
unveränderten Schleife, einem komprimierten Paar `lw`/`beqz` in einem
16-Byte-Block, hingen in 18 von 24 erprobten Layouts; eine Schleife über
eine 16-Byte-Grenze hinweg hing in keinem von 9 (380 Starts). Die Layouts
wurden zu verschiedenen Stunden gemessen. Die Ursache in der Hardware ist
nicht bekannt.

Die SD-Karte und der C6 teilen sich den Anfrage-Mutex des SDMMC-Treibers
von ESP-IDF, der Priorität vererbt. Hält der Run-Log-Task auf Kern 1 ihn für
einen Schreibvorgang auf die Karte und wartet ein Task von esp_hosted
darauf, läuft der Run-Log-Task mit Priorität 23 auf Kern 1, über der
Control-Task. Die längste Periode der Control-Task unter dieser Last ist
nicht gemessen.

Speicher von esp_hosted, alles interner RAM:

| Teil | Byte | Quelle |
| --- | ---: | --- |
| statische Daten | 1.637 | esp_hosted 1.576, esp_wifi_remote 61 (Map-Datei) |
| Task-Stacks | 20.480 | 4 x 3.072 und 2 x 4.096 |
| SDIO-Pufferpool | 47.680 | 31 Blöcke zu 1.536 Byte, auf 64 Byte ausgerichtet (`sdio_drv.c` 246-262) |
| gemeinsamer Pufferpool | 38.464 | 25 Blöcke zu 1.536 Byte, auf 64 Byte ausgerichtet (`transport_drv.c` 298-316) |

Die beiden Pools belegen DMA-fähigen (Direct Memory Access) internen RAM
(`port_esp_hosted_host_os.c` 130-147) und werden vor `app_main()` angelegt,
auch mit Wi-Fi aus. `CONFIG_ESP_HOSTED_MEMPOOL_PREFER_SPIRAM` würde sie ins
PSRAM legen; es ist aus, und der freie interne RAM damit ist nicht gemessen.
Weitere Speicherbelegungen von esp_hosted sind hier nicht erfasst. Die
Konsolenzeile `wifi: radio up` nennt den freien internen RAM mit laufendem
Funkteil.

## Bluetooth LE über den ESP32-C6

Der C6 betreibt den BLE-Controller (Bluetooth Low Energy), der P4 den
BLE-Host, NimBLE. esp_hosted überträgt die HCI-Pakete (Host Controller
Interface) zwischen beiden als VHCI (virtuelles HCI) über die SDIO-Verbindung
des Wi-Fi, Schnittstelle `ESP_HCI_IF`: keine zusätzlichen Pins.
`firmware/panel/sdkconfig.defaults` enthält die Konfiguration unter
"Bluetooth LE through the ESP32-C6": Central und Observer, 8 Verbindungen,
der Security Manager für den Bond mit dem Servo Modul (LE Secure
Connections, Schlüssel im NVS), keine Funktionen von Bluetooth 5.0, der Speicher von
NimBLE im PSRAM, sein Host-Task auf Kern 0.

`firmware/panel/main/panel_ble.c` startet den Host einmal, mit
`panel_ble_start()`, in einem eigenen Task, `blestart`, und der Host bleibt
bis zum Neustart des Panels. Der Task `blec` ruft es beim ersten IMU EIN auf
([Die Bluetooth-IMU](IMU-de.md)), `ble scan` des Konsolen-Builds ([Die
Prüfstandskonsole](BenchConsole-de.md)) ebenso. Die Schritte und ihre
Zeilen auf der Konsole:

1. `c6_link_up()`, geteilt mit dem Wi-Fi: wer von beiden zuerst kommt, setzt
   den C6 zurück und startet ihn. Eine gescheiterte Verbindung beendet den
   Start: `ble: no link to the C6: no Bluetooth until the panel restarts`.
2. Die Controller-Anfragen an den C6, `esp_hosted_bt_controller_init()` und
   `_enable()`. esp_hosted ab 2.5.2 auf dem C6 lässt den Controller aus, bis
   der Host fragt. Ältere Firmware kennt diese Anfragen nicht
   (FeatureControl, 2.5.2 laut `docs/implemented_rpcs.md` von esp_hosted)
   und startet ihren Controller selbst. Die Versionsanfrage gibt es seit
   1.0.0, deshalb entscheidet der Start nach der Version des C6
   (`c6_link_version()`):
   - keine Version gemeldet, wie beim C6 des Boards mit 0.0.0, oder eine vor
     2.5.2: keine Anfragen, und `ble: C6 firmware version not reported:
     older than 2.5.2, no controller requests; its controller runs from its
     own start` (oder `ble: C6 firmware <x.y.z>: older than 2.5.2, ...`).
     Hat der Host dann binnen 3.000ms keinen Sync, schreibt der Start `ble:
     no sync within 3000ms without the controller requests: sending them`,
     schickt sie und wartet weitere 3.000ms;
   - 2.5.2 oder neuer: die Anfragen gehen hinaus. esp_hosted beendet eine
     unbeantwortete Anfrage nach 5s, und der Start schreibt eine von
     `ble: C6 controller init and enable answered in <n>ms and <n>ms`,
     `ble: C6 controller init not answered in <n>ms: a C6 firmware before
     2.5.2, its controller runs from its own start` (das Enable geht dann
     nicht hinaus) oder `ble: C6 controller init <error> in <n>ms, enable
     <error> in <n>ms: the host start goes on`.

   Die Versionsanfrage selbst kostet auf einem C6, der sie nicht
   beantwortet, einmal 1s (`c6_link_up()`). Auf dem C6 des Boards bleiben
   die Controller-Anfragen unbeantwortet: gesendet kosten sie 5.003ms
   (Station, 2026-11-05).
3. `nimble_port_init()` und der Host-Task `nimble_host`, dann das Warten auf
   den Sync des Hosts, seinen HCI-Reset und die Abfragen danach, die der C6
   beantwortet, höchstens 3.000ms (`PANEL_BLE_SYNC_MS`):
   - `ble: synced in <n>ms, own address type <n>`, die Zeit ab dem Start
     des Host-Tasks; oder
   - `ble: no sync within 3000ms: the C6 answers no HCI; the host keeps
     trying`. Ein späterer Sync schreibt seine eigene Zeile `synced in` mit
     der längeren Zeit, und Bluetooth LE ist ab dann bereit.
4. `ble: host started; internal RAM <n>B free before, <n>B after; PSRAM
   <n>B before, <n>B after`, und `blestart` endet.

Ein späterer Reset des Hosts, bei einem HCI-Fehler oder einem C6, der
verstummt, schreibt `ble: host reset, reason <n>`; NimBLE synchronisiert
von selbst neu und schreibt `ble: synced again`. Die Events aus den
Callbacks des Hosts gehen in eine FreeRTOS-Queue mit 64 Elementen zu 64
Bytes (`panel_ble.h`); eine volle Queue verwirft das Event und zählt es.

Der Host erzeugt bei seinem Start einen zufälligen IRK (Identity Resolving
Key) und gibt ihn dem Bond-Speicher (`ble_hs_pvcy.c`), dem NVS-Speicher von
NimBLE (`panel_ble_sec.c`). Das Panel scannt und verbindet mit seiner
öffentlichen Adresse und löst keine privaten Adressen auf; der Schlüssel
wird nie benutzt. Der Bond mit dem Servo Modul ist
[Bonding](Nodes-servo-de.md#bonding).

Auf dem C6 des Boards (Firmware 0.0.0, `capabilities: 0xd`) hat die Station
am 2026-11-05 gemessen: ein Sync 13ms nach dem Start des Host-Tasks,
interner RAM 264.307 Bytes frei vor dem Start und 259.155 danach (5.152
Bytes), PSRAM 25.994.264 und 25.969.088 (25.176 Bytes), zwei Scans mit 2
und 3 Berichten und keinem verworfenen Event, und der WLAN-Hotspot lief vor
und nach den Scans, mit 251.103 Bytes freiem internem RAM bei laufendem
Hotspot nach dem Start des Hosts. Dieser Start schickte noch die
Controller-Anfragen und wartete 5.003ms auf das unbeantwortete Init. Mit
eingeschaltetem BWT901CL erschien sein Advertising einmal je Scan von
10.000ms, mit -82dBm: `ble: adv 00:0C:BF:08:19:29 type 0 rssi -82dBm
evtype 0 data 02010A0303F018170948432D3036...`, Flags 0x0A, der
16-Bit-Dienst 0x18F0 und der Name `HC-06`. Der Sensor sendet etwa alle
256ms (am Handy abgelesen), der Duplikatfilter des Controllers hält die
Wiederholungen also zurück; für einen Scan, der Geräte auflistet, ist das
gewollt.

Aktuelle Einschränkungen:

- Der Transport-Start von NimBLE (`ble_transport_ll_init()` in
  `vhci_drv.c` von esp_hosted) hält das Panel mit einem Abort an, wenn die
  SDIO-Verbindung nicht steht. `panel_ble.c` startet NimBLE erst, nachdem
  `c6_link_up()` die Verbindung gemeldet hat; eine Verbindung, die zwischen
  dieser Antwort und dem Transport-Start ausfällt, löst den Abort aus.
- Die Firmware des ausgelieferten C6 meldet Version 0.0.0 und beantwortet
  weder die Versionsanfrage noch die Controller-Anfragen; ihr Controller
  antwortet auf HCI.
- Wi-Fi und Bluetooth LE teilen sich das eine 2,4-GHz-Funkteil des C6
  (Software-Koexistenz des C6) und den SDMMC-Controller mit der SD-Karte.
  Ihre Wirkung aufeinander ist nicht gemessen.
