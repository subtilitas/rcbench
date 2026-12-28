# Der Node-Kern

<sub>[English](Nodes-core.md) · **Deutsch**</sub>

Der Node-Kern ist der Code, den die Firmware das Sensormodul
(`firmware/node`) und die Firmware des Dial (`firmware/dial`) teilen: die
Board-Tabellen, die Display-Treiber, die Touch-Anbindung, Zelle und Latch,
den Einstellungsspeicher, die Basis der USB-Konsole, die
Bluetooth-LE-Peripherie (Low Energy, BLE) und die Rollenregeln. Ein Board
fügt ihm einen Header und einen Treiber hinzu; ein Modul oder das Dial
fügt sein Protokoll und seine Gesichter hinzu. Diese Seite enthält, was der
Kern umfasst, welches Board was nutzt und wie ein Modul seine Rolle
wählt. Die Seiten der Module selbst sind [Die Sensormodule](Nodes-de.md),
[Die eigenen Einstellungen der Module](Nodes-setup-de.md),
[Die Bildschirme des runden Moduls](Nodes-round-de.md) und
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
`shared/ncore/CMakeLists.txt` tut dasselbe für `power`, `store`, `role` und
`led`.
Ein Projekt nennt beide Ordner in seinen `EXTRA_COMPONENT_DIRS`
(`firmware/node/CMakeLists.txt`, `firmware/dial/CMakeLists.txt`) und führt
`nodecore` und `ncore` in den Anforderungen seiner Komponente `main` auf.
`role.cmake` von `firmware/nodecore` fügt keine Quelle hinzu: Die
gespeicherte Rolle liest `firmware/node/main/common/node_role.c` über den Speicher.

Die Header des Kerns für Display, Touch und Strom binden `nc_board.h` ein,
der aus der Kconfig-Wahl des Projekts (`CONFIG_RCNODE_BOARD_*` in
`firmware/node/main/Kconfig.projbuild`, `CONFIG_RCBENCH_DIAL_BOARD_*` in
`firmware/dial/main/Kconfig.projbuild`) einen Board-Header wählt. Ein
Board-Header legt den Namen des Boards, das Display (`NC_BOARD_LCD`), den
Touch-Controller (`NC_BOARD_TOUCH`), den Latch (`NC_BOARD_LATCH`), Zellen-Pin
und Teiler (`NC_PIN_BAT`, `NC_BAT_DIVIDER`) und seine Pins als `NC_PIN_*`
fest. `firmware/node/main/board/node_board.h` und `firmware/dial/main/dial_board.h`
bilden sie auf die Namen des Projekts ab.

## Die Boards

| Board | Header | INFO-Byte oder Hardware-Wert | Chip | Display | Touch | Zellenmessung | Strom-Latch | Images (Update-Art) |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| Waveshare ESP32-C6-Zero | `nc_board_c6zero.h` | Board 1 | ESP32-C6 | keins | keiner | GPIO3, ADC1 (Analog-Digital-Wandler, Einheit 1) Kanal 3, Teiler 2 (200kΩ über 200kΩ) | keiner: das Modul schläft im Leerlauf | `rcbench-node-pwr` (2), `rcbench-node-bal` (3) |
| LCDWIKI ES3C28P | `nc_board_es3c28p.h` | Board 2 | ESP32-S3 | ILI9341V, 320 × 240, SPI (Serial Peripheral Interface) | FT6336G an 0x38 | IO9, Teiler 2 | keiner: immer an | `rcbench-node-display` (4); das Servo Modul (0, nur USB) |
| Waveshare ESP32-S3-Touch-LCD-1.85 | `nc_board_ws185.h` | Board 3 | ESP32-S3, 16MB Flash | ST77916, 360 × 360, QSPI (Quad SPI) | CST816 an 0x15 | IO8, ADC1 Kanal 7, Teiler 3 | IO7 | `rcbench-node-ws185` (6) |
| Waveshare ESP32-S3-Touch-LCD-1.69 | `nc_board_ws169.h` | Board 5 | ESP32-S3, 16MB Flash | ST7789V2, 280 × 240, SPI | CST816 an 0x15 | IO1, ADC1 Kanal 0, Teiler 3, 6dB | IO41 | `rcbench-node-ws169` (8) |
| M5Stack Dial v1.1 | `nc_board_m5dial.h` | Hardware 1 | ESP32-S3 | GC9A01, 240 × 240, SPI | FT3267 an 0x38 | keine | GPIO46 | `rcbench-dial` (1) |
| Guition JC3636K518C | `nc_board_k518.h` | Hardware 2 | ESP32-S3, 16MB Flash | ST77916, 360 × 360, QSPI | CST816S an 0x15 | GPIO1, Teiler 2 (10kΩ über 10kΩ) | keiner | `rcbench-dial-k518` (5) |

Der Teiler ist die Zahl, mit der die Millivolt am Pin zu denen der Zelle
multipliziert werden. Die Pins, die übrigen Bausteine an den Bussen jedes
Boards und die Quellen jedes Werts stehen im Board-Header und auf der Seite
des Moduls. Jedes INFO-Board-Byte und jede Update-Art ist eine Konstante
aus `protocols/rcnode/include/rcnode.h` (`RCNODE_BOARD_*`),
`protocols/bleota/include/bleota.h` (`BLEOTA_KIND_*`) und
`protocols/dialknob/include/dialknob.h` (`DK_HW_*`). Board 4 und Update-Art 7
sind für das
[eingestellte C6-1.47-Modul](Nodes-de.md#das-eingestellte-c6-147-modul)
reserviert.

## Die Untersysteme

| Untersystem | Hardware-Hälfte (`firmware/nodecore`) | Hälfte in reinem C | Host-Test |
| --- | --- | --- | --- |
| Display | `lcd/nc_lcd.c`, `ili9341.c`, `gc9a01.c`, `st77916.c`, `st7789.c` | keine; die Gesichter zeichnen `shared/gfx` und `shared/dial` | die Suiten der Gesichter |
| Touch | `touch/nc_touch.c` | `shared/touch/ft5x06.c`, `cst816.c`, `touch_hold.c`, `touch_map.c` | `test_ft5x06`, `test_cst816`, `test_touch_hold`, `test_touch_merge`; `test_nc_touch_es3c28p`, `test_nc_touch_ws185` und `test_nc_touch_ws169` bauen `nc_touch.c` gegen Ersatz für ESP-IDF |
| Strom | `power/nc_power.c` | `shared/ncore/ncore_policy.c`, `ncore_latch.c` | `test_ncore_policy`, `test_ncore_latch`, `test_node_policy` |
| Speicher und Konsole | `store/nc_nvs.c`, `store/nc_console.c` | `shared/ncore/ncore_store.c` | `test_ncore_store`, `test_node_store` |
| Bluetooth LE | `ble/nc_ble.c` | keine | `test_rcnode_golden`, `test_dialknob_golden` halten die Bytes fest, die er als Advertising sendet; `test_nc_ble` hält fest, wann er sendet |
| Rolle | keine | `shared/ncore/ncore_role.c` | `test_ncore_role` |
| Status-LED | keine; die WS2812 des C6-Zero steuert `firmware/node/main/board/node_led.c` | `shared/ncore/ncore_led.c` | `test_ncore_led` |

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
bevor der Puffer wieder beschrieben wird. Beim ILI9341V und
beim ST7789V2 warten die Fensterbefehle vor einem Streifen, bis der Streifen davor
abgegangen ist. Die Einrichtungstabelle des ST77916 ist ein Parameter
(`nc_lcd_cfg_t`); das 1.85-Modul und der K518 übergeben ihre eigene.
`nc_lcd_sleep()` schaltet den ST77916 vor dem Deep Sleep des K518 aus und in
seinen Schlaf; die anderen Treiber haben das nicht. Die
Treiber für GC9A01 (`esp_lcd_gc9a01` 2.0.4) und ST77916 (`esp_lcd_st77916`
2.0.2) kommen aus der Espressif-Komponenten-Registry
(`firmware/nodecore/idf_component.yml`); ein Image bindet nur den seines
Boards.

### Touch

Die Anzeigemodule starten den Controller in bis zu drei Aufrufen. Was
zwischen den Boards verschieden ist, steht in `nc_board_*.h` als die
Konstanten `NC_TP_*`:

- `nc_touch_reset()` hält `NC_PIN_TP_RST` für `NC_TP_RST_LOW_MS` auf Low und
  wartet dann `NC_TP_RST_WAIT_MS`: 10ms und 300ms beim ES3C28P, 10ms und
  50ms beim 1.69. Der 1.85 hat beide nicht: Sein Reset liegt am
  I/O-Expander, und `node_ws185.c` steuert ihn.
- `nc_touch_bus()` öffnet den I2C-Bus (Inter-Integrated Circuit) beim 1.85
  und beim ES3C28P in der Servorolle, mit den Pull-ups des Chips, wo
  `NC_TP_PULLUP` 1 ist. Beim ES3C28P in der Anzeigerolle liegt der Touch am
  Bus des INA228, den `pwr` öffnet, beim 1.69 an dem Bus, den
  `node_ws169.c` öffnet.
- `nc_touch_start()` fügt den Controller dem Bus mit 400kHz (`NC_TOUCH_HZ`)
  hinzu und prüft ihn. Mit `NC_TP_NO_SLEEP`, beim 1.85, beim 1.69
  und beim K518, schaltet es vorher den automatischen Schlaf des Controllers
  ab. Mit `NC_TP_LONG_TOUCH`, beim K518, schreibt es dazu 0 in die Register
  0xFB und 0xFC: Der CST816S setzt sich nach so vielen Sekunden einer
  Berührung ohne Geste und eines langen Drucks (10 nach dem Reset) selbst
  zurück, und 0 schaltet das ab.

`nc_touch_point()` liest den ersten Punkt und bildet ihn auf das Bild ab:
von `NC_TP_W` × `NC_TP_H` des Glases, gedreht um `NC_TP_ROTATION`, auf
`NC_LCD_W` × `NC_LCD_H`, über `touch_map.c`. Es unterscheidet eine
fehlgeschlagene Lesung von keinem Finger. Der 1.85 und der 1.69 nutzen es
mit `touch_hold.c`: Eine fehlgeschlagene Lesung behält den letzten Zustand
des Fingers für bis zu 3 Lesungen (60ms), die nächste beendet den Finger
ohne Antippen. Beim ES3C28P ist eine fehlgeschlagene Lesung kein Finger.

Das M5Stack Dial nutzt `nc_touch_add()` und `nc_touch_read()`: Der Aufrufer
besitzt den Bus, setzt den Baustein zurück und bildet seine Koordinaten auf
den Bildschirm ab, und eine fehlgeschlagene Lesung ist kein Finger. Der K518
nutzt `nc_touch_reset()`, `nc_touch_start()` und `nc_touch_poll()`, das eine
fehlgeschlagene Lesung von keinem Finger unterscheidet, und
`nc_touch_sleep()` vor seinem Deep Sleep. Die
Registerdecoder sind reines C: `ft5x06.c` liest den FT6336G und den FT3267
(dieselben Register), `cst816.c` den CST816S und den CST816T.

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
| eine Zelle darunter bei 3 Messungen in Folge schaltet das Modul ab | 3,30V (`NCORE_BAT_OFF_MV`, `NCORE_OFF_READS`) |
| dieselbe Schwelle, solange ein Firmware-Update läuft | 3,00V (`NCORE_UPD_OFF_MV`) |
| die C6-Module schlafen ohne Verbindung, Pack, Konsolen-Halt oder Update nach | 120.000ms (`NCORE_IDLE_MS_C6`) |

Mit Latch und anliegendem USB kann das Board sich nicht selbst abschalten:
Das Lösen des Latch lässt es aus USB weiterlaufen (`ncore_off_effect()`).
`ncore_latch.c` ist der Strom eines Boards mit Taste oder Latch: Der 1.85
und der 1.69 rufen es alle 20ms auf. Es hält die Gesten der Taste
(unter 1.000ms losgelassen: die Hintergrundbeleuchtung wechselt; 5.000ms
gehalten: die Warnung; ab 5.000ms losgelassen: die Wahl OFF oder KEEP ON;
10.000ms gehalten: Lösen der Bindung), das Dimmen auf 30%
(`NCORE_LATCH_DIM_PCT`) nach 30s (`NCORE_DIM_S_DEFAULT`), die
automatische Abschaltung nach 10min (`NCORE_AUTO_OFF_MIN_DEFAULT`) ohne
Verbindung, Touch, Taste oder Konsolen-Halt und die Meldung BATTERY EMPTY
der Abschaltung für 2.000ms vor dem Lösen. Seine Gesichter sind
[Die Bildschirme des runden Moduls](Nodes-round-de.md#die-popups-der-selbsthaltung).

### Speicher und Konsole

Ein Einstellungswert ist ein Satz: ein NVS-Namensraum (Non-Volatile
Storage), ein Schlüssel von 1 bis 15 Zeichen, eine Art (ein Byte, zwei
Bytes, ein Text, ein Blob) und eine Größe (`ncore_rec_t`). `ncore_load()` und
`ncore_save()` lehnen einen Puffer falscher Größe und einen Text ohne sein
NUL ab, bevor das Backend ihn sieht. `ncore_lookup()` unterscheidet einen nie
gespeicherten Satz von einem, der nicht lesbar ist, für eine Einstellung, deren
Standard nicht der sichere Wert ist. Das Backend ist `nc_nvs`, das jeden
Schreibzugriff festschreibt. Die Sätze, die der Kern selbst anfasst:
Namensraum `node`, Schlüssel `role` (ein Byte, die gespeicherte Rolle), und
Namensraum `dial`, Schlüssel `panel` (7 Bytes, das gebundene Panel). Die
eigenen Einstellungen der Rolle (Name, Shunt, Bildschirm) stehen in der
Tabelle von `firmware/node/main/common/node_set.c`.

`nc_console_begin()` erzeugt die REPL (Read-Eval-Print Loop) der Konsole am
USB-Serial/JTAG-Treiber des Chips oder an stdio; `nc_console_add()`
registriert eine Befehlstabelle und `nc_console_run()` registriert `help` und
startet die Task. Die Befehle gehören dem Projekt:
`firmware/node/main/common/node_console.c` ([Die Konsole](Nodes-de.md#die-konsole))
und `firmware/dial/main/dial_console.c`.

### Bluetooth LE

`nc_ble.c` startet NimBLE, setzt die Adresse und den GAP-Namen (Generic
Access Profile), sendet das Advertising und behandelt die GAP-Ereignisse. Ein Protokoll gibt
ihm einen `nc_ble_proto_t`: seine GATT-Tabelle (Generic Attribute Profile)
und die Rückrufe `sync`, `adv`, `connected`, `disconnected` und `subscribe`.
`adv()` füllt die Advertising-Daten und die Scan-Antwort (höchstens je 31 Bytes,
`NC_BLE_AD_MAX`), das Intervall in ms und eine optionale Accept-Liste. Es
gibt höchstens eine Zentrale zugleich. Pairing und Bonding sind Sache des
Protokolls: Der optionale Rückruf `security` nimmt die Ereignisse des Security
Manager, ohne ihn gibt es beides nicht. Das
Advertising läuft, solange keine Verbindung steht und `adv()` Daten gibt: nach
dem Sync des Hosts, nach einem fehlgeschlagenen Verbinden, nach einem
Trennen und wenn es endet. Einen Start, den NimBLE ablehnt, wiederholt es alle
1000ms. Sobald es läuft, wird `adv()` noch einmal gefragt; eine inzwischen andere
Antwort beendet es. Die Geräteseite des Updates (`firmware/devota`)
hängt sich an dieselben GAP-Ereignisse. GATT-Tabelle, Nutzdaten und Rückrufe
von rcnode sind `firmware/node/main/common/node_ble.c`; die des Dial sind
`firmware/dial/main/dial_ble.c`.

Eine Rolle eines Moduls fügt ihren eigenen Teil über das Feld `ble` ihres
`node_role_t` (`firmware/node/main/common/node.h`) hinzu: CONTROL-Writes in eigenem
Aufbau, die Prüfung der dekodierten und einen Security Manager. Die
Servorolle hat einen (`firmware/node/main/servo_ble/node_srv_ble.c`) und damit das
Bonding mit dem Panel; bei den anderen Rollen ist das Feld NULL.
`NODE_PKT_MAX` und `NODE_CTL_MAX` (`node_board.h`) bemessen die Puffer nach
den längsten Paketen der Rollen des Images.

## Rollen

Ein Modul-Image fährt eine oder mehrere Rollen und startet in einer. Die
Regeln sind `shared/ncore/ncore_role.c`; die Tabelle der Images ist
`firmware/node/main/common/node_roles.c`; die gespeicherte Rolle und der Wechsel
sind `firmware/node/main/common/node_role.c`.

| Image | Board (INFO) | Update-Art | Vorgabe-Rolle | Gefahrene Rollen |
| --- | --- | --- | --- | --- |
| `rcbench-node-pwr` | C6-Zero (1) | 2 | POWER | POWER, BALANCE |
| `rcbench-node-bal` | C6-Zero (1) | 3 | BALANCE | POWER, BALANCE |
| `rcbench-node-display` | ES3C28P (2) | 4 | POWER | POWER |
| Servo Modul | ES3C28P (2) | 0 | SERVO | SERVO |
| `rcbench-node-ws185` | 1.85 (3) | 6 | POWER | POWER, ANGLE |
| `rcbench-node-ws169` | 1.69 (5) | 8 | ANGLE | ANGLE, POWER |

Die Rollennummern sind die von rcnode: POWER 1, BALANCE 2, SERVO 3, ANGLE 4
(`RCNODE_ROLE_*`); der Kern nimmt 1 bis 7. Das Servo Modul ist ein eigenes
Image: Seine Firmware treibt die Pins RUN und Heartbeat des Core2350B, für
die nur die Servo-Verdrahtung des ES3C28P ausgelegt ist.

- Start: `ncore_role_pick()` nimmt die gespeicherte Rolle, wenn das Image
  sie fährt, sonst die Vorgabe des Images, auch für einen Wert, der nie
  gespeichert wurde. `node_role_start()` liest sie beim Einschalten. Ein
  Timer-Aufwachen behält die Rolle, die vor dem Schlafen lief, im
  RTC-Speicher.
- Wechsel: der ROLE-Schreibzugriff des Panels (`RCNODE_OP_ROLE`, 0x0C), das
  eigene SETUP der runden Module und das `role <Wort>` der Konsole rufen alle
  `node_role_set()`. `ncore_role_change()` entscheidet aus dem Image, der
  laufenden Rolle, der gewünschten und den Halten:

| Ergebnis | Wann | Was geschieht; was `role <Wort>` ausgibt |
| --- | --- | --- |
| refused | das Image fährt die Rolle nicht | nichts; `refused: not in this image` |
| same | das Modul fährt sie schon | nichts; `role <Wort> already` |
| updating | eine Firmware-Übertragung oder -Installation läuft | nichts; `refused: a firmware update runs` |
| busy | die laufende Rolle hält das Modul: ein Pack am XT60 des Leistungsmoduls | nichts; `refused: busy` |
| take | keines der obigen | die Rolle wird in den NVS geschrieben (`node`, `role`), und das Modul startet 200ms später in ihr neu (`ROLE_RESTART_MS`) |

- Eine Ablehnung erreicht nur die Konsole. Das Panel sieht die Rolle in INFO
  unverändert.
- Das `role` der Konsole gibt die laufende Rolle und die Rollen des Images
  aus; `role pwr`, `role bal`, `role srv` und `role ang` ändern sie
  ([Die Konsole](Nodes-de.md#die-konsole)).
- Die Seite des Panels ist die Zeile MODULROLLE in SETUP > WIRELESS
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
| die Fakten jedes Images: Projekt, Chip, Update-Art, Partitionen, Konsolenbefehle, NVS-Schlüssel, UUIDs, Namensmuster | `tools/image_facts.py` gegen `tools/image_facts.json`; die Baseline hält `node-pwr`, `node-bal`, `node-display`, `node-srv`, `node-ws185`, `node-ws169`, `dial`, `dial-hooks` und `dial-k518` |
| die sdkconfig jedes Modul-Builds | `tools/check_sdkconfig.py`, in `node.yml` |

Die Golden-Tests schlagen bei der Änderung jedes Bytes fehl, das ein Modul
oder Panel eines früheren Releases liest. Eine gewollte Änderung des
Protokolls hebt `RCNODE_PROTO` an oder ist additiv
([protocols/rcnode](https://github.com/subtilitas/rcbench/blob/main/protocols/rcnode/README.md)).
`tools/image_facts.py --update` schreibt einen Baseline-Eintrag nach einer
gewollten Änderung der Fakten eines Images neu ([Bauen](Building-de.md#werkzeuge)).

## Ein Board hinzufügen

1. `firmware/nodecore/include/nc_board_<name>.h` mit den Konstanten des
   Boards anlegen und sein `#elif` in `nc_board.h` ergänzen. Ein
   Anzeigemodul mit Touch nennt `NC_TP_ADDR`, `NC_TP_W`, `NC_TP_H` und
   `NC_TP_ROTATION`; `NC_TP_RST_LOW_MS` und `NC_TP_RST_WAIT_MS`, wo ein Pin
   den Controller zurücksetzt; `NC_TP_PULLUP`, wo `nc_touch_bus()` den Bus
   öffnet; `NC_TP_NO_SLEEP`, wo der Controller von selbst einschläft;
   `NC_TP_LONG_TOUCH`, wo eine Berührung 5s oder länger dauert.
2. Die Kconfig-Wahl des Boards (`firmware/node/main/Kconfig.projbuild` oder
   die des Dial) und eine Datei `sdkconfig.<name>` ergänzen.
3. Für ein Modul: das `RCNODE_BOARD_*` des Boards und seine Update-Art in
   `rcnode.h` und `bleota.h` ergänzen, eine Zeile in `k_images` in
   `node_roles.c` und dieselben Rollen in `devimg_node_roles()`;
   `test_devimg_board` schlägt fehl, bis beide übereinstimmen.
4. Einen Display-Treiber oder einen Touch-Decoder nur ergänzen, wenn der
   Controller des Boards keiner der obigen ist.
