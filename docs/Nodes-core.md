# The node core

<sub>**English** · [Deutsch](Nodes-core-de.md)</sub>

The node core is the code the sensor nodes' firmware (`firmware/node`) and
the Dial's firmware (`firmware/dial`) share: the board tables, the display
drivers, the touch glue, the cell and latch power, the settings store, the
USB console's base, the Bluetooth LE (Low Energy, BLE) peripheral and the
role rules. A board adds a header and a driver to it; a node or the Dial
adds its protocol and its faces. This page holds what the core contains,
which board uses what, and how a node picks its role. The nodes' own pages
are [The sensor nodes](Nodes.md), [The nodes' own settings](Nodes-setup.md),
[The round node's screens](Nodes-round.md) and [The M5Stack Dial](Dial.md).

Waveshare, LCDWIKI, M5Stack and Guition are names of their owners.
rcbench is independent: it is not affiliated with, endorsed by or sponsored
by them. The names say which boards the core runs on.
[Legal notice and disclaimer](../README.md#legal-notice-and-disclaimer) holds
the project's notice.

## The two halves

| Half | Folder | ESP-IDF component | Holds | Under the host suite |
| --- | --- | --- | --- | --- |
| hardware | `firmware/nodecore` | `nodecore` | the board headers, the display drivers, the ADC, GPIO, I2C, NVS and NimBLE calls | no |
| pure C | `shared/ncore` | `ncore` | the decisions that need no hardware: power policy, latch gestures, settings records, role rules | yes |

`firmware/nodecore/CMakeLists.txt` includes one list file per subsystem
(`lcd`, `touch`, `power`, `store`, `ble`, `role`); each adds its sources,
include folders and requirements. `shared/ncore/CMakeLists.txt` does the
same for `power`, `store`, `role` and `led`. A project names both folders in its
`EXTRA_COMPONENT_DIRS` (`firmware/node/CMakeLists.txt`,
`firmware/dial/CMakeLists.txt`) and lists `nodecore` and `ncore` in its
`main` component's requirements. `role.cmake` of `firmware/nodecore` adds
no source: the stored role is read by `firmware/node/main/common/node_role.c`
through the store.

The display, touch and power headers of the core include `nc_board.h`,
which picks one board header from the project's Kconfig choice (`CONFIG_RCNODE_BOARD_*`
in `firmware/node/main/Kconfig.projbuild`, `CONFIG_RCBENCH_DIAL_BOARD_*` in
`firmware/dial/main/Kconfig.projbuild`). A board header defines the board's
name, display (`NC_BOARD_LCD`), touch controller (`NC_BOARD_TOUCH`), latch
(`NC_BOARD_LATCH`), cell pin and divider (`NC_PIN_BAT`, `NC_BAT_DIVIDER`) and
its pins as `NC_PIN_*`. `firmware/node/main/board/node_board.h` and
`firmware/dial/main/dial_board.h` map them to the project's names.

## The boards

| Board | Header | INFO byte or hardware value | Chip | Display | Touch | Cell read | Power latch | Images (update kind) |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| Waveshare ESP32-C6-Zero | `nc_board_c6zero.h` | board 1 | ESP32-C6 | none | none | GPIO3, ADC1 (analog-to-digital converter, unit 1) channel 3, divider 2 (200kΩ over 200kΩ) | none: the node sleeps when idle | `rcbench-node-pwr` (2), `rcbench-node-bal` (3) |
| LCDWIKI ES3C28P | `nc_board_es3c28p.h` | board 2 | ESP32-S3 | ILI9341V, 320 × 240, SPI (serial peripheral interface) | FT6336G at 0x38 | IO9, divider 2 | none: always on | `rcbench-node-display` (4); the servo node (0, USB only) |
| Waveshare ESP32-S3-Touch-LCD-1.85 | `nc_board_ws185.h` | board 3 | ESP32-S3, 16MB flash | ST77916, 360 × 360, QSPI (quad SPI) | CST816 at 0x15 | IO8, ADC1 channel 7, divider 3 | IO7 | `rcbench-node-ws185` (6) |
| Waveshare ESP32-S3-Touch-LCD-1.69 | `nc_board_ws169.h` | board 5 | ESP32-S3, 16MB flash | ST7789V2, 280 × 240, SPI | CST816 at 0x15 | IO1, ADC1 channel 0, divider 3, 6dB | IO41 | `rcbench-node-ws169` (8) |
| M5Stack Dial v1.1 | `nc_board_m5dial.h` | hardware 1 | ESP32-S3 | GC9A01, 240 × 240, SPI | FT3267 at 0x38 | none | GPIO46 | `rcbench-dial` (1) |
| Guition JC3636K518C | `nc_board_k518.h` | hardware 2 | ESP32-S3, 16MB flash | ST77916, 360 × 360, QSPI | CST816S at 0x15 | GPIO1, divider 2 (10kΩ over 10kΩ) | none | `rcbench-dial-k518` (5) |

The divider is the number the pin's millivolts are multiplied by to give the
cell's. The pins, the other devices on each board's buses and the sources of
each value are in the board header and in the node's own page. Every INFO
board byte and update kind is a constant of `protocols/rcnode/include/rcnode.h`
(`RCNODE_BOARD_*`), `protocols/bleota/include/bleota.h` (`BLEOTA_KIND_*`) and
`protocols/dialknob/include/dialknob.h` (`DK_HW_*`). Board 4 and update
kind 7 are reserved for the
[discontinued C6-1.47 node](Nodes.md#the-discontinued-c6-147-node).

## The subsystems

| Subsystem | Hardware half (`firmware/nodecore`) | Pure C half | Host test |
| --- | --- | --- | --- |
| display | `lcd/nc_lcd.c`, `ili9341.c`, `gc9a01.c`, `st77916.c`, `st7789.c` | none; the faces are drawn by `shared/gfx` and `shared/dial` | the faces' own suites |
| touch | `touch/nc_touch.c` | `shared/touch/ft5x06.c`, `cst816.c`, `touch_hold.c`, `touch_map.c` | `test_ft5x06`, `test_cst816`, `test_touch_hold`, `test_touch_merge`; `test_nc_touch_es3c28p`, `test_nc_touch_ws185` and `test_nc_touch_ws169` build `nc_touch.c` against stand-ins of ESP-IDF |
| power | `power/nc_power.c` | `shared/ncore/ncore_policy.c`, `ncore_latch.c` | `test_ncore_policy`, `test_ncore_latch`, `test_node_policy` |
| store and console | `store/nc_nvs.c`, `store/nc_console.c` | `shared/ncore/ncore_store.c` | `test_ncore_store`, `test_node_store` |
| Bluetooth LE | `ble/nc_ble.c` | none | `test_rcnode_golden`, `test_dialknob_golden` hold the bytes it advertises; `test_nc_ble` holds when it advertises |
| role | none | `shared/ncore/ncore_role.c` | `test_ncore_role` |
| status LED | none; the C6-Zero's WS2812 is driven by `firmware/node/main/board/node_led.c` | `shared/ncore/ncore_led.c` | `test_ncore_led` |

### Display

`nc_lcd.h` is one interface for the four controllers; the board's
`NC_BOARD_LCD` compiles one driver. The caller draws a whole frame of
`NC_LCD_W` × `NC_LCD_H` RGB565 pixels and sends rectangles of it. The core
copies each strip of up to 20 rows (`NC_LCD_STRIP`), bytes swapped, into a
DMA (direct memory access) bounce buffer in internal RAM and sends it, on
`SPI2_HOST` on every board. On the GC9A01 and the ST77916 each strip waits
for the end of its transfer, at most 50ms (`NC_LCD_STRIP_TIMEOUT_MS`); a
strip that timed out is waited for, at most 200ms (`NC_LCD_LATE_MS`), before
the buffer is written again. On the ILI9341V and the ST7789V2 the window
commands before a strip wait for the strip before it to leave. The ST77916's
set-up table is a parameter (`nc_lcd_cfg_t`); the 1.85 node and the K518
pass their own. `nc_lcd_sleep()` switches the ST77916 off and into its sleep
before the K518's deep sleep; the other drivers have none. The GC9A01 (`esp_lcd_gc9a01` 2.0.4) and the ST77916
(`esp_lcd_st77916` 2.0.2) drivers come from the Espressif component registry
(`firmware/nodecore/idf_component.yml`); an image links its own board's.

### Touch

The display nodes start the controller in up to three calls. What differs
between the boards stands in `nc_board_*.h` as the `NC_TP_*` constants:

- `nc_touch_reset()` holds `NC_PIN_TP_RST` low for `NC_TP_RST_LOW_MS` and
  then waits `NC_TP_RST_WAIT_MS`: 10ms and 300ms on the ES3C28P, 10ms and
  50ms on the 1.69. The 1.85 has neither: its reset is on the I/O expander,
  and `node_ws185.c` drives it.
- `nc_touch_bus()` opens the I2C (inter-integrated circuit) bus on the 1.85
  and on the ES3C28P in the servo role, with the chip's pull-ups where
  `NC_TP_PULLUP` is 1. On the ES3C28P in the display role the touch is on
  the INA228's bus, which `pwr` opens; on the 1.69 it is on the bus
  `node_ws169.c` opens.
- `nc_touch_start()` adds the controller to the bus at 400kHz
  (`NC_TOUCH_HZ`) and probes it. With `NC_TP_NO_SLEEP`, on the 1.85, the 1.69
  and the K518, it switches the controller's auto sleep off first. With
  `NC_TP_LONG_TOUCH`, on the K518, it also writes 0 to registers 0xFB and
  0xFC: the CST816S resets itself after that many seconds of a touch
  without a gesture and of a long press (10 at reset), and 0 turns that off.

`nc_touch_point()` reads the first point and maps it to the frame: from the
glass's `NC_TP_W` × `NC_TP_H`, turned by `NC_TP_ROTATION`, to `NC_LCD_W` ×
`NC_LCD_H`, through `touch_map.c`. It tells a failed read from no finger.
The 1.85 and the 1.69 use it with `touch_hold.c`: a failed read keeps the
finger's last state for up to 3 reads (60ms), and the next one ends the
finger without a tap. The ES3C28P takes a failed read as no finger.

The M5Stack Dial uses `nc_touch_add()` and `nc_touch_read()`: the caller
owns the bus, resets the part and maps its coordinates to the screen, and a
failed read is no finger. The K518 uses `nc_touch_reset()`,
`nc_touch_start()` and `nc_touch_poll()`, which tells a failed read from no
finger, and `nc_touch_sleep()` before its deep sleep. The register decoders are pure C: `ft5x06.c` reads the
FT6336G and the FT3267 (the same registers), `cst816.c` the CST816S and
CST816T.

### Power

`nc_bat_read()` averages 16 samples (`NC_BAT_SAMPLES`) of the board's ADC
channel at 12dB with the curve-fitting calibration and multiplies by the
board's divider; a failed read gives `NCORE_BAT_ERR`. `nc_power_hold()` and
`nc_power_release()` drive the latch pin of the boards that have one.

The decisions are `shared/ncore`'s, with the values in a configuration
(`ncore_policy_cfg_t`) so each board takes its own:

| Rule | Value |
| --- | --- |
| cell reading under it is no cell: nothing switches off | 1.00V (`NCORE_BAT_NONE_MV`) |
| cell under it is low | 3.50V (`NCORE_BAT_LOW_MV`) |
| cell under it for 3 readings in a row switches the node off | 3.30V (`NCORE_BAT_OFF_MV`, `NCORE_OFF_READS`) |
| the same threshold while a firmware update runs | 3.00V (`NCORE_UPD_OFF_MV`) |
| the C6 nodes sleep without a link, a pack, a console hold or an update after | 120,000ms (`NCORE_IDLE_MS_C6`) |

With a latch and USB present the board cannot switch itself off: the
latch's release leaves it running from USB (`ncore_off_effect()`).
`ncore_latch.c` is the power of a board that has a key or a latch: the 1.85
and the 1.69 step it every 20ms. It holds the key's gestures (released
before 1,000ms: the backlight toggles; held 5,000ms: the warning; released
from 5,000ms: the choice OFF or KEEP ON; held 10,000ms: unbind), the
dimming to 30% (`NCORE_LATCH_DIM_PCT`) after 30s (`NCORE_DIM_S_DEFAULT`),
the auto off after 10min (`NCORE_AUTO_OFF_MIN_DEFAULT`) without link, touch,
key or console hold, and the cutoff's BATTERY EMPTY message for 2,000ms
before the release. Its popups are [The round node's screens](Nodes-round.md#the-power-popups).

### Store and console

A settings value is a record: an NVS (non-volatile storage) namespace, a
key of 1 to 15 characters, a kind (one byte, two bytes, a text, a blob) and a
size (`ncore_rec_t`). `ncore_load()` and `ncore_save()` refuse a buffer of the
wrong size and a text without its NUL before the backend sees it. `ncore_lookup()` tells a record never
stored from one that cannot be read, for a setting whose default is not the safe
value. The
backend is `nc_nvs`, which commits every write. The records the core
touches itself: namespace `node`, key `role` (one byte, the stored role), and
namespace `dial`, key `panel` (7 bytes, the bound panel). The role's own
settings (name, shunt, screen) are `firmware/node/main/common/node_set.c`'s table.

`nc_console_begin()` makes the console's REPL (read-eval-print loop) on the
chip's USB Serial/JTAG driver or on stdio; `nc_console_add()` registers a
table of commands and `nc_console_run()` registers `help` and starts the
task. The commands are the project's: `firmware/node/main/common/node_console.c`
([The console](Nodes.md#the-console)) and `firmware/dial/main/dial_console.c`.

### Bluetooth LE

`nc_ble.c` starts NimBLE, sets the address and the GAP (generic access
profile) name, advertises and handles the GAP events. A protocol gives it
an `nc_ble_proto_t`: its GATT (generic attribute profile) table and the
callbacks `sync`, `adv`, `connected`, `disconnected` and `subscribe`.
`adv()` fills the advertising data and the scan response (31 bytes each at
most, `NC_BLE_AD_MAX`), the interval in ms and an optional accept list.
There is one central at a time. Pairing and bonding are the protocol's: the
optional callback `security` takes the security manager's events, and
without it there is neither. Advertising runs
whenever no link stands and `adv()` gives data: after the host's sync, after
a failed connect, after a disconnect and when it ends. A start that NimBLE
refuses is made again every 1000ms. `adv()` is asked again once it runs, and an
answer that changed meanwhile stops it. The update's device
side (`firmware/devota`) hooks into the same GAP events. The rcnode GATT
table, payloads and callbacks are `firmware/node/main/common/node_ble.c`; the Dial's
are `firmware/dial/main/dial_ble.c`.

A node role adds its own part through the `ble` field of its `node_role_t`
(`firmware/node/main/common/node.h`): CONTROL writes in a layout of its own, the
gate of the decoded ones, and a security manager. The servo role has one
(`firmware/node/main/servo_ble/node_srv_ble.c`), and with it bonds with the panel;
in the other roles the field is NULL. `NODE_PKT_MAX` and `NODE_CTL_MAX`
(`node_board.h`) size the buffers for the longest packets of the image's
roles.

## Roles

A node image offers one or more roles and starts in one. The rules are
`shared/ncore/ncore_role.c`; the table of images is
`firmware/node/main/common/node_roles.c`; the stored role and the change are
`firmware/node/main/common/node_role.c`.

| Image | Board (INFO) | Update kind | Default role | Roles offered |
| --- | --- | --- | --- | --- |
| `rcbench-node-pwr` | C6-Zero (1) | 2 | POWER | POWER, BALANCE |
| `rcbench-node-bal` | C6-Zero (1) | 3 | BALANCE | POWER, BALANCE |
| `rcbench-node-display` | ES3C28P (2) | 4 | POWER | POWER |
| servo node | ES3C28P (2) | 0 | SERVO | SERVO |
| `rcbench-node-ws185` | 1.85 (3) | 6 | POWER | POWER, ANGLE |
| `rcbench-node-ws169` | 1.69 (5) | 8 | ANGLE | ANGLE, POWER |

The role numbers are rcnode's: POWER 1, BALANCE 2, SERVO 3, ANGLE 4
(`RCNODE_ROLE_*`); the core accepts 1 to 7. The servo node is its own image:
its firmware drives the Core2350B's RUN and heartbeat pins, which only the
ES3C28P's servo wiring has.

- Start: `ncore_role_pick()` takes the stored role when the image offers it
  and the image's default otherwise, also for a value never stored.
  `node_role_start()` reads it at power-on. A timer wake keeps the role
  that ran before the sleep, in RTC memory.
- Change: the panel's ROLE write (`RCNODE_OP_ROLE`, 0x0C), the node's own
  SETUP on the round nodes and the console's `role <word>` all call
  `node_role_set()`. `ncore_role_change()` decides from the image, the
  running role, the wanted one and the holds:

| Result | When | What happens; what `role <word>` prints |
| --- | --- | --- |
| refused | the image does not offer the role | nothing; `refused: not in this image` |
| same | the node runs it already | nothing; `role <word> already` |
| updating | a firmware update transfers or installs | nothing; `refused: a firmware update runs` |
| busy | the running role holds the node: a pack on the power node's XT60 | nothing; `refused: busy` |
| take | none of the above | the role is written to NVS (`node`, `role`), and the node restarts in it 200ms later (`ROLE_RESTART_MS`) |

- A refusal reaches the console only. The panel sees INFO's role unchanged.
- The console's `role` prints the running role and the roles the image
  offers; `role pwr`, `role bal`, `role srv` and `role ang` change it
  ([The console](Nodes.md#the-console)).
- The panel's side is the NODE ROLE row of SETUP > WIRELESS
  ([The role](Nodes-setup.md#the-role)); it lists a board's roles from
  `devimg_node_roles()` in `shared/devupd/devimg_roles.c`, and
  `test_devimg_board` holds that table to `node_roles.c`.
- The update image follows the image's kind, not the role
  ([Building and flashing](Nodes.md#building-and-flashing)).

## Tests and baselines

| What | Where |
| --- | --- |
| the pure C half | `test_ncore_policy`, `test_ncore_latch`, `test_ncore_led`, `test_ncore_store`, `test_ncore_role` (it also builds `node_roles.c`) |
| the wire bytes of every rcnode packet, INFO and advertising per role and board | `test_rcnode_golden` |
| the wire bytes of every Dial packet, its INFO and advertising | `test_dialknob_golden` |
| the facts of each image: project, chip, update kind, partitions, console commands, NVS keys, UUIDs, name pattern | `tools/image_facts.py` against `tools/image_facts.json`; the baseline holds `node-pwr`, `node-bal`, `node-display`, `node-srv`, `node-ws185`, `node-ws169`, `dial`, `dial-hooks` and `dial-k518` |
| the sdkconfig of each node build | `tools/check_sdkconfig.py`, in `node.yml` |

The golden tests fail on a change of any byte a node or panel of an earlier
release reads. A deliberate change of the protocol raises `RCNODE_PROTO` or
is additive ([protocols/rcnode](https://github.com/subtilitas/rcbench/blob/main/protocols/rcnode/README.md)).
`tools/image_facts.py --update` rewrites a baseline entry after a deliberate
change of an image's facts ([Building](Building.md#tools)).

## Adding a board

1. Add `firmware/nodecore/include/nc_board_<name>.h` with the board's
   constants and add its `#elif` to `nc_board.h`. A display node with touch
   states `NC_TP_ADDR`, `NC_TP_W`, `NC_TP_H` and `NC_TP_ROTATION`;
   `NC_TP_RST_LOW_MS` and `NC_TP_RST_WAIT_MS` where a pin resets the
   controller; `NC_TP_PULLUP` where `nc_touch_bus()` opens the bus;
   `NC_TP_NO_SLEEP` where the controller falls asleep by itself;
   `NC_TP_LONG_TOUCH` where a touch lasts 5s or longer.
2. Add the board's Kconfig choice (`firmware/node/main/Kconfig.projbuild` or
   the Dial's) and an `sdkconfig.<name>` file.
3. For a node: add the board's `RCNODE_BOARD_*` and update kind to
   `rcnode.h` and `bleota.h`, a row to `k_images` in `node_roles.c`, and the
   same roles to `devimg_node_roles()`; `test_devimg_board` fails until
   both agree.
4. Add a display driver or a touch decoder only where the board's
   controller is not one of those above.
