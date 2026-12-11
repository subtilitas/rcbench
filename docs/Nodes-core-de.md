# Der Node-Kern

<sub>[English](Nodes-core.md) · **Deutsch**</sub>

Der Node-Kern ist der Code, den die Firmware der Sensorknoten
(`firmware/node`) und die Firmware des Dial (`firmware/dial`) teilen: die
Board-Tabellen, die Display-Treiber, die Touch-Anbindung, Zelle und Latch,
den Einstellungsspeicher, die Basis der USB-Konsole, die
Bluetooth-LE-Peripherie (Low Energy, BLE) und die Rollenregeln. Ein Board
fügt ihm einen Header und einen Treiber hinzu; ein Knoten oder das Dial
fügt sein Protokoll und seine Gesichter hinzu. Diese Seite enthält, was der
Kern umfasst, welches Board was nutzt und wie ein Knoten seine Rolle
wählt. Die Seiten der Knoten selbst sind [Die Sensorknoten](Nodes-de.md),
[Die eigenen Einstellungen der Knoten](Nodes-setup-de.md),
[Die Bildschirme des runden Knotens](Nodes-round-de.md),
[Der C6-1.47-Knoten](Nodes-c6147-de.md) und
[Das M5Stack Dial](Dial-de.md).

Waveshare, LCDWIKI, M5Stack und Guition sind Namen ihrer Inhaber. rcbench
ist unabhängig: Es ist weder mit ihnen verbunden noch von ihnen
befürwortet oder gesponsert. Die Namen sagen, auf welchen Boards der Kern
läuft.
[Rechtliche Hinweise und Haftungsausschluss](../README-de.md#rechtliche-hinweise-und-haftungsausschluss)
enthält den Hinweis des Projekts.

## Die zwei Hälften

| Hälfte | Ordner | ESP-IDF-Komponente | Enthält | In der Host-Testsuite |
| --- | --- | --- | --- | --- |
| Hardware | `firmware/nodecore` | `nodecore` | die Board-Header, die Display-Treiber, die Aufrufe für ADC, GPIO, I2C, NVS und NimBLE | nein |
| reines C | `shared/ncore` | `ncore` | die Entscheidungen ohne Hardware: Stromregeln, Latch-Gesten, Einstellungssätze, Rollenregeln | ja |

`firmware/nodecore/CMakeLists.txt` bindet je eine Listendatei pro Untersystem
ein (`lcd`, `touch`, `power`, `store`, `ble`, `role`); jede fügt ihre
Quellen, Include-Ordner und Anforderungen hinzu.
`shared/ncore/CMakeLists.txt` tut dasselbe für `power`, `store` und `role`.
Ein Projekt nennt beide Ordner in seinen `EXTRA_COMPONENT_DIRS`
(`firmware/node/CMakeLists.txt`, `firmware/dial/CMakeLists.txt`) und führt
`nodecore` und `ncore` in den Anforderungen seiner Komponente `main` auf.
`role.cmake` von `firmware/nodecore` fügt keine Quelle hinzu: Die
gespeicherte Rolle liest `firmware/node/main/node_role.c` über den Speicher.

Die Header des Kerns für Display, Touch und Strom binden `nc_board.h` ein,
der aus der Kconfig-Wahl des Projekts (`CONFIG_RCNODE_BOARD_*` in
`firmware/node/main/Kconfig.projbuild`, `CONFIG_RCBENCH_DIAL_BOARD_*` in
`firmware/dial/main/Kconfig.projbuild`) einen Board-Header wählt. Ein
Board-Header legt den Namen des Boards, das Display (`NC_BOARD_LCD`), den
Touch-Controller (`NC_BOARD_TOUCH`), den Latch (`NC_BOARD_LATCH`), Zellen-Pin
und Teiler (`NC_PIN_BAT`, `NC_BAT_DIVIDER`) und seine Pins als `NC_PIN_*`
fest. `firmware/node/main/node_board.h` und `firmware/dial/main/dial_board.h`
bilden sie auf die Namen des Projekts ab.

## Die Boards

| Board | Header | INFO-Byte oder Hardware-Wert | Chip | Display | Touch | Zellenmessung | Strom-Latch | Images (Update-Art) |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| Waveshare ESP32-C6-Zero | `nc_board_c6zero.h` | Board 1 | ESP32-C6 | keins | keiner | GPIO3, ADC1 (Analog-Digital-Wandler, Einheit 1) Kanal 3, Teiler 2 (200kΩ über 200kΩ) | keiner: der Knoten schläft im Leerlauf | `rcbench-node-pwr` (2), `rcbench-node-bal` (3) |
| LCDWIKI ES3C28P | `nc_board_es3c28p.h` | Board 2 | ESP32-S3 | ILI9341V, 320 × 240, SPI (Serial Peripheral Interface) | FT6336G an 0x38 | IO9, Teiler 2 | keiner: immer an | `rcbench-node-display` (4); der Servoknoten (0, nur USB) |
| Waveshare ESP32-S3-Touch-LCD-1.85 | `nc_board_ws185.h` | Board 3 | ESP32-S3, 16MB Flash | ST77916, 360 × 360, QSPI (Quad SPI) | CST816 an 0x15 | IO8, ADC1 Kanal 7, Teiler 3 | IO7 | `rcbench-node-ws185` (6) |
| Waveshare ESP32-C6-Touch-LCD-1.47 | `nc_board_c6147.h` | Board 4 | ESP32-C6, 8MB Flash | JD9853, 172 × 320, SPI | AXS5106L an 0x63 | IO0, ADC1 Kanal 0, Teiler 3 | keiner: die Taste an GPIO9 | `rcbench-node-c6147` (7) |
| M5Stack Dial v1.1 | `nc_board_m5dial.h` | Hardware 1 | ESP32-S3 | GC9A01, 240 × 240, SPI | FT3267 an 0x38 | keine | GPIO46 | `rcbench-dial` (1) |
| Guition JC3636K518C | `nc_board_k518.h` | Hardware 2 | ESP32-S3, 16MB Flash | ST77916, 360 × 360, QSPI | CST816S an 0x15 | GPIO1, Teiler 2 (10kΩ über 10kΩ); die Dial-Firmware liest sie nicht | keiner | `rcbench-dial-k518` (5) |

Der Teiler ist die Zahl, mit der die Millivolt am Pin zu denen der Zelle
multipliziert werden. Die Pins, die übrigen Bausteine an den Bussen jedes
Boards und die Quellen jedes Werts stehen im Board-Header und auf der Seite
des Knotens. Jedes INFO-Board-Byte und jede Update-Art ist eine Konstante
aus `protocols/rcnode/include/rcnode.h` (`RCNODE_BOARD_*`),
`protocols/bleota/include/bleota.h` (`BLEOTA_KIND_*`) und
`protocols/dialknob/include/dialknob.h` (`DK_HW_*`). `test_nc_board_c6147`
hält den Header des C6-1.47 an dessen Schaltplan fest.

## Die Untersysteme

| Untersystem | Hardware-Hälfte (`firmware/nodecore`) | Hälfte in reinem C | Host-Test |
| --- | --- | --- | --- |
| Display | `lcd/nc_lcd.c`, `ili9341.c`, `gc9a01.c`, `st77916.c`, `jd9853.c` | keine; die Gesichter zeichnen `shared/gfx` und `shared/dial` | die Suiten der Gesichter |
| Touch | `touch/nc_touch.c` | `shared/touch/ft5x06.c`, `cst816.c`, `axs5106.c` | `test_ft5x06`, `test_cst816`, `test_axs5106` |
| Strom | `power/nc_power.c` | `shared/ncore/ncore_policy.c`, `ncore_latch.c` | `test_ncore_policy`, `test_ncore_latch`, `test_node_policy` |
| Speicher und Konsole | `store/nc_nvs.c`, `store/nc_console.c` | `shared/ncore/ncore_store.c` | `test_ncore_store`, `test_node_store` |
| Bluetooth LE | `ble/nc_ble.c` | keine | `test_rcnode_golden`, `test_dialknob_golden` halten die Bytes fest, die er als Advertising sendet |
| Rolle | keine | `shared/ncore/ncore_role.c` | `test_ncore_role` |
| Status-LED | keine; die WS2812 des C6-Zero steuert `firmware/node/main/node_led.c` | `shared/ncore/ncore_led.c` | `test_ncore_led` |

### Display

`nc_lcd.h` ist eine Schnittstelle für die vier Controller; das
`NC_BOARD_LCD` des Boards übersetzt einen Treiber. Der Aufrufer zeichnet ein
ganzes Bild aus `NC_LCD_W` × `NC_LCD_H` RGB565-Pixeln und sendet Rechtecke
daraus. Der Kern kopiert jeden Streifen von bis zu 20 Zeilen
(`NC_LCD_STRIP`), Bytes getauscht, in einen DMA-Zwischenpuffer (Direct Memory
Access) im internen RAM und sendet ihn, auf jedem Board an `SPI2_HOST`. Beim
GC9A01 und beim ST77916 wartet jeder Streifen auf das Ende seiner
Übertragung, höchstens 50ms (`NC_LCD_STRIP_TIMEOUT_MS`); auf einen Streifen,
der die Zeit überschritt, wird höchstens 200ms (`NC_LCD_LATE_MS`) gewartet,
bevor der Puffer wieder beschrieben wird. Beim ILI9341V und beim JD9853
warten die Fensterbefehle vor einem Streifen, bis der Streifen davor
abgegangen ist. Die Einrichtungstabelle des ST77916 ist ein Parameter
(`nc_lcd_cfg_t`); der 1.85-Knoten und der K518 übergeben ihre eigene. Die
Treiber für GC9A01 (`esp_lcd_gc9a01` 2.0.4) und ST77916 (`esp_lcd_st77916`
2.0.2) kommen aus der Espressif-Komponenten-Registry
(`firmware/nodecore/idf_component.yml`); ein Image bindet nur den seines
Boards.

### Touch

`nc_touch_add()` fügt den Controller des Boards einem I2C-Bus (Inter-Integrated
Circuit) hinzu, den der Aufrufer besitzt, und prüft ihn; `nc_touch_read()`
liest den ersten Punkt. Der Aufrufer setzt den Baustein zurück und bildet
seine Koordinaten auf den Bildschirm ab. Die Registerdecoder sind reines C:
`ft5x06.c` liest den FT6336G und den FT3267 (dieselben Register),
`cst816.c` den CST816S und den CST816T, `axs5106.c` den AXS5106L.

### Strom

`nc_bat_read()` mittelt 16 Messungen (`NC_BAT_SAMPLES`) des ADC-Kanals des
Boards bei 12dB mit der Kalibrierung per Kurvenanpassung und multipliziert
mit dem Teiler des Boards; eine fehlgeschlagene Messung gibt
`NCORE_BAT_ERR`. `nc_power_hold()` und `nc_power_release()` steuern den
Latch-Pin der Boards, die einen haben.

Die Entscheidungen gehören `shared/ncore`, mit den Werten in einer
Konfiguration (`ncore_policy_cfg_t`), damit jedes Board seine eigenen
nimmt:

| Regel | Wert |
| --- | --- |
| eine Zellenmessung darunter ist keine Zelle: nichts schaltet ab | 1,00V (`NCORE_BAT_NONE_MV`) |
| eine Zelle darunter ist schwach | 3,50V (`NCORE_BAT_LOW_MV`) |
| eine Zelle darunter bei 3 Messungen in Folge schaltet den Knoten ab | 3,30V (`NCORE_BAT_OFF_MV`, `NCORE_OFF_READS`) |
| dieselbe Schwelle, solange ein Firmware-Update läuft | 3,00V (`NCORE_UPD_OFF_MV`) |
| die C6-Knoten schlafen ohne Verbindung, Pack, Konsolen-Halt oder Update nach | 120.000ms (`NCORE_IDLE_MS_C6`) |

Mit Latch und anliegendem USB kann das Board sich nicht selbst abschalten:
Das Lösen des Latch lässt es aus USB weiterlaufen (`ncore_off_effect()`).
`ncore_latch.c` ist der Strom eines Boards mit Taste oder Latch: Der 1.85
und der C6-1.47 rufen es alle 20ms auf. Es hält die Gesten der Taste
(unter 1.000ms losgelassen: die Hintergrundbeleuchtung wechselt; 5.000ms
gehalten: die Warnung; ab 5.000ms losgelassen: die Wahl OFF oder KEEP ON;
10.000ms gehalten: Lösen der Bindung), das Dimmen auf 30%
(`NCORE_LATCH_DIM_PCT`) nach 30s (`NCORE_DIM_S_DEFAULT`), die
automatische Abschaltung nach 10min (`NCORE_AUTO_OFF_MIN_DEFAULT`) ohne
Verbindung, Touch, Taste oder Konsolen-Halt und die Meldung BATTERY EMPTY
der Abschaltung für 2.000ms vor dem Lösen. Seine Gesichter sind
[Die Bildschirme des runden Knotens](Nodes-round-de.md#die-popups-der-selbsthaltung).

### Speicher und Konsole

Ein Einstellungswert ist ein Satz: ein NVS-Namensraum (Non-Volatile
Storage), ein Schlüssel von 1 bis 15 Zeichen, eine Art (ein Byte, zwei
Bytes, ein Text, ein Blob) und eine Größe (`ncore_rec_t`). `ncore_load()` und
`ncore_save()` lehnen einen Puffer falscher Größe und einen Text ohne sein
NUL ab, bevor das Backend ihn sieht. Das Backend ist `nc_nvs`, das jeden
Schreibzugriff festschreibt. Die Sätze, die der Kern selbst anfasst:
Namensraum `node`, Schlüssel `role` (ein Byte, die gespeicherte Rolle), und
Namensraum `dial`, Schlüssel `panel` (7 Bytes, das gebundene Panel). Die
eigenen Einstellungen der Rolle (Name, Shunt, Bildschirm) stehen in der
Tabelle von `firmware/node/main/node_set.c`.

`nc_console_begin()` erzeugt die REPL (Read-Eval-Print Loop) der Konsole am
USB-Serial/JTAG-Treiber des Chips oder an stdio; `nc_console_add()`
registriert eine Befehlstabelle und `nc_console_run()` registriert `help` und
startet die Task. Die Befehle gehören dem Projekt:
`firmware/node/main/node_console.c` ([Die Konsole](Nodes-de.md#die-konsole))
und `firmware/dial/main/dial_console.c`.

### Bluetooth LE

`nc_ble.c` startet NimBLE, setzt die Adresse und den GAP-Namen (Generic
Access Profile), sendet das Advertising und behandelt die GAP-Ereignisse. Ein Protokoll gibt
ihm einen `nc_ble_proto_t`: seine GATT-Tabelle (Generic Attribute Profile)
und die Rückrufe `sync`, `adv`, `connected`, `disconnected` und `subscribe`.
`adv()` füllt die Advertising-Daten und die Scan-Antwort (höchstens je 31 Bytes,
`NC_BLE_AD_MAX`), das Intervall in ms und eine optionale Accept-Liste. Es
gibt höchstens eine Zentrale zugleich, kein Pairing und kein Bonding. Das
Advertising läuft, solange keine Verbindung steht und `adv()` Daten gibt: nach
dem Sync des Hosts, nach einem fehlgeschlagenen Verbinden, nach einem
Trennen und wenn sie endet. Die Geräteseite des Updates (`firmware/devota`)
hängt sich an dieselben GAP-Ereignisse. GATT-Tabelle, Nutzdaten und Rückrufe
von rcnode sind `firmware/node/main/node_ble.c`; die des Dial sind
`firmware/dial/main/dial_ble.c`.

## Rollen

Ein Knoten-Image fährt eine oder mehrere Rollen und startet in einer. Die
Regeln sind `shared/ncore/ncore_role.c`; die Tabelle der Images ist
`firmware/node/main/node_roles.c`; die gespeicherte Rolle und der Wechsel
sind `firmware/node/main/node_role.c`.

| Image | Board (INFO) | Update-Art | Vorgabe-Rolle | Gefahrene Rollen |
| --- | --- | --- | --- | --- |
| `rcbench-node-pwr` | C6-Zero (1) | 2 | POWER | POWER, BALANCE |
| `rcbench-node-bal` | C6-Zero (1) | 3 | BALANCE | POWER, BALANCE |
| `rcbench-node-display` | ES3C28P (2) | 4 | POWER | POWER |
| Servoknoten | ES3C28P (2) | 0 | SERVO | SERVO |
| `rcbench-node-ws185` | 1.85 (3) | 6 | POWER | POWER, ANGLE |
| `rcbench-node-c6147` | C6-1.47 (4) | 7 | ANGLE | ANGLE, POWER |

Die Rollennummern sind die von rcnode: POWER 1, BALANCE 2, SERVO 3, ANGLE 4
(`RCNODE_ROLE_*`); der Kern nimmt 1 bis 7. Der Servoknoten ist ein eigenes
Image: Seine Firmware treibt die Pins RUN und Heartbeat des Core2350B, für
die nur die Servo-Verdrahtung des ES3C28P ausgelegt ist.

- Start: `ncore_role_pick()` nimmt die gespeicherte Rolle, wenn das Image
  sie fährt, sonst die Vorgabe des Images, auch für einen Wert, der nie
  gespeichert wurde. `node_role_start()` liest sie beim Einschalten. Ein
  Timer-Aufwachen behält die Rolle, die vor dem Schlafen lief, im
  RTC-Speicher.
- Wechsel: der ROLE-Schreibzugriff des Panels (`RCNODE_OP_ROLE`, 0x0C), das
  eigene SETUP der runden Knoten und das `role <Wort>` der Konsole rufen alle
  `node_role_set()`. `ncore_role_change()` entscheidet aus dem Image, der
  laufenden Rolle, der gewünschten und den Halten:

| Ergebnis | Wann | Was geschieht; was `role <Wort>` ausgibt |
| --- | --- | --- |
| refused | das Image fährt die Rolle nicht | nichts; `refused: not in this image` |
| same | der Knoten fährt sie schon | nichts; `role <Wort> already` |
| updating | eine Firmware-Übertragung oder -Installation läuft | nichts; `refused: a firmware update runs` |
| busy | die laufende Rolle hält den Knoten: ein Pack am XT60 des Leistungsknotens | nichts; `refused: busy` |
| take | keines der obigen | die Rolle wird in den NVS geschrieben (`node`, `role`), und der Knoten startet 200ms später in ihr neu (`ROLE_RESTART_MS`) |

- Eine Ablehnung erreicht nur die Konsole. Das Panel sieht die Rolle in INFO
  unverändert.
- Das `role` der Konsole gibt die laufende Rolle und die Rollen des Images
  aus; `role pwr`, `role bal`, `role srv` und `role ang` ändern sie
  ([Die Konsole](Nodes-de.md#die-konsole)).
- Die Seite des Panels ist die Zeile KNOTENROLLE in SETUP > WIRELESS
  ([Die Rolle](Nodes-setup-de.md#die-rolle)); sie listet die Rollen eines
  Boards aus `devimg_node_roles()` in `shared/devupd/devimg_roles.c`, und
  `test_devimg_board` hält diese Tabelle auf `node_roles.c`.
- Das Update-Image folgt der Art des Images, nicht der Rolle
  ([Bauen und Flashen](Nodes-de.md#bauen-und-flashen)).

## Tests und Baselines

| Was | Wo |
| --- | --- |
| die Hälfte in reinem C | `test_ncore_policy`, `test_ncore_latch`, `test_ncore_led`, `test_ncore_store`, `test_ncore_role` (es baut auch `node_roles.c`) |
| die Wire-Bytes jedes rcnode-Pakets, INFO und Advertising je Rolle und Board | `test_rcnode_golden` |
| die Wire-Bytes jedes Dial-Pakets, seiner INFO und Advertising | `test_dialknob_golden` |
| die Fakten jedes Images: Projekt, Chip, Update-Art, Partitionen, Konsolenbefehle, NVS-Schlüssel, UUIDs, Namensmuster | `tools/image_facts.py` gegen `tools/image_facts.json`; die Baseline hält `node-pwr`, `node-bal`, `node-display`, `node-srv`, `dial`, `dial-hooks` und `dial-k518` und hat keinen Eintrag für die Images des 1.85- und des C6-1.47-Knotens |
| die sdkconfig jedes Knoten-Builds | `tools/check_sdkconfig.py`, in `node.yml` |

Die Golden-Tests schlagen bei der Änderung jedes Bytes fehl, das ein Knoten
oder Panel eines früheren Releases liest. Eine gewollte Änderung des
Protokolls hebt `RCNODE_PROTO` an oder ist additiv
([protocols/rcnode](https://github.com/subtilitas/rcbench/blob/main/protocols/rcnode/README.md)).
`tools/image_facts.py --update` schreibt einen Baseline-Eintrag nach einer
gewollten Änderung der Fakten eines Images neu ([Bauen](Building-de.md#werkzeuge)).

## Ein Board hinzufügen

1. `firmware/nodecore/include/nc_board_<name>.h` mit den Konstanten des
   Boards anlegen und sein `#elif` in `nc_board.h` ergänzen.
2. Die Kconfig-Wahl des Boards (`firmware/node/main/Kconfig.projbuild` oder
   die des Dial) und eine Datei `sdkconfig.<name>` ergänzen.
3. Für einen Knoten: das `RCNODE_BOARD_*` des Boards und seine Update-Art in
   `rcnode.h` und `bleota.h` ergänzen, eine Zeile in `k_images` in
   `node_roles.c` und dieselben Rollen in `devimg_node_roles()`;
   `test_devimg_board` schlägt fehl, bis beide übereinstimmen.
4. Einen Display-Treiber oder einen Touch-Decoder nur ergänzen, wenn der
   Controller des Boards keiner der obigen ist.
