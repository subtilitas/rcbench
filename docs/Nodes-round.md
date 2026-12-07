# The round node's faces

<sub>**English** · [Deutsch](Nodes-round-de.md)</sub>

The round node is the node image on the Waveshare
ESP32-S3-Touch-LCD-1.85 Rev2.1: an ESP32-S3R8 with a round ST77916
display of 360 × 360 pixels, a CST816 touch controller, a QMI8658 IMU
(inertial measurement unit) and a one-cell LiPo behind a power latch.
INFO's board byte reads 3. Its role is POWER (the default) or ANGLE,
chosen in its own SETUP or with the console's `role pwr` / `role ang`; a
change restarts the node. In the POWER role it reads the INA228 on header
J7 (pin 1 SCL IO10, pin 2 SDA IO11, pin 3 3.3V, pin 4 GND) and serves the
panel as the power node does ([The sensor nodes](Nodes.md)). This page
holds its faces in the POWER role, its touch zones and its own SETUP. In
the ANGLE role the angle role's readout holds the screen; a middle tap
opens SETUP there while no panel is linked, ROLE included, and the readout
comes back when SETUP ends. A message of the power latch (the switch-off's
warning and choice, BATTERY EMPTY, ON USB) comes first in either role.

| Part | Where |
| --- | --- |
| the faces' state and scenes: boot, METER, EXTREMES, SETUP, update, under the host suite | `firmware/node/main/node_rface.c` |
| the display task: the touch zones, the values, the frame | `firmware/node/main/node_rdisp.c` |
| the touch zones, under the host suite | `shared/dial/dial_rtouch.c` |
| the drawing at 360 × 360, under the host suite | `shared/dial/dk518_draw.c` |
| the board's bring-up, the frame, the PWR key | `firmware/node/main/node_ws185.c` |
| the committed faces | `tools/render_rnode.py`, `docs/img/rnode-*.png` |

## Faces

The faces are the round GUI of the Dial (`dk518_render_scene()`), built
from the node's own readings. Every string lies inside radius 150 of the
middle, every reading inside its cell (`test_node_rface`, English and
German). Every face but the update carries the title tag (the node's NAME,
else the role and the last 4 characters of the BLE name, `POWER-3A10`),
the pill `PANEL` while a panel is linked and `LOCAL` otherwise, the link
bars from the link's RSSI (received signal strength indication: 4 bars
from -60dBm, 3 from -70dBm, 2 from -80dBm, else 1), and the battery: the
cell's charge from 3.30V (0%) to 4.20V (100%), or `USB` for a reading
under 1.00V.

| Face | Content |
| --- | --- |
| ![The boot face](img/rnode-boot.png) | 10s after the start: board, role, BLE name, firmware, the time left as a ring in steps of 100ms; `PRESS: SETUP` while no panel is linked. A link or the end of the 10s goes to METER |
| ![METER](img/rnode-meter.png) | VOLT, CURR, PWR (the means of the last 200ms), USED in mAh and ENERGY in Wh (the run's totals from the INA228's CHARGE and ENERGY, counted from the run's start at 5A for 100ms), TEMP (the hottest TMP1075). Rings: the current against the INA228's full scale in force (163.84mV or 40.96mV over the shunt), anticlockwise for a negative current; the voltage against the first pack reading of 1.00V or more × 1.25; the power against their product |
| ![METER without a sensor](img/rnode-no-sensor.png) | no window from the INA228 in the last 200ms: dashes and `NO SENSOR` |
| ![EXTREMES](img/rnode-extremes.png) | voltage, current and power, highest (MAX) and lowest (MIN). A PRESS resets the six and the run's mAh and Wh |
| ![The update](img/rnode-update-ask.png) | a firmware update over Bluetooth LE: the BOOT key (IO0) held 1s accepts within 30s; no hold refuses it |

A face whose content changed is drawn whole and sent whole: 259,200 bytes
on the QSPI (quad serial peripheral interface) bus at 40MHz, about 13ms.
METER changes at most 5 times a second.

## Touch zones

The glass is cut in three columns where a touch goes down: the left third
(x under 120) is a detent anticlockwise, the right third (x over 240) a
detent clockwise, the middle a PRESS on release, held 1,000ms a HOLD. A
side held 500ms repeats a detent every 150ms. A touch that moves more than
30px gives nothing. On METER and EXTREMES a detent switches between the
two. The CST816 sits on its own I2C bus (IO1 SDA, IO3 SCL) at 0x15, is
read every 20ms, and its auto sleep is switched off at the start. The PWR
key's switch-off and the low-cell cutoff are the power latch's
(`shared/ncore/ncore_latch.c`). Every touch counts as activity for its
dimming and AUTO OFF; while its choice OFF / KEEP ON stands, a side tap
moves the focus and the faces take no touch. The LED strip gets its
all-off frame before the latch is released.

## SETUP on the round node

| Row | Values |
| --- | --- |
| ROLE | POWER or ANGLE; SAVE restarts the node in a new role |
| NAME | one character at a time: a detent steps through END, A to Z, 0 to 9, `-`, `_`, `.` and SPACE; a PRESS keeps the character, a PRESS on END ends the name; 16 characters at most; spaces at either end are dropped |
| INA228 ADDRESS | AUTO or 0x40 to 0x4F |
| SHUNT | 50 to 10,000µΩ; a detent's step is 5µΩ under 200µΩ, 10µΩ under 1,000µΩ, 50µΩ under 5,000µΩ, 100µΩ above |
| INA228 RANGE | AUTO, FINE or COARSE |
| LIGHT | OFF, POWER or TEMPERATURE: the LED strip on IO44 (header J9 pin 1), as the display node's ([The LED strip](Nodes-setup.md#the-led-strip)) |
| I2C SCAN | the answering addresses of 0x08 to 0x77; the board's own TCA9554 (0x20), PCF85063 (0x51) and QMI8658 (0x6B) by name, INA228s and TMP1075s by their ID registers |
| SAVE | stores the values, clears the highest and lowest and the run, goes to METER |

SETUP opens with a PRESS on the boot face while no panel is linked. A
detent moves the focus; the focused row's value stands under the list. A
PRESS opens the row; a HOLD leaves SETUP without saving. In a choice list
a PRESS takes the focused value and a HOLD keeps the one before. While
SETUP is open, the node does not advertise; 60s without a touch leave it.
The ANGLE role's SETUP holds ROLE, NAME and SAVE.

| Face | Shows |
| --- | --- |
| ![SETUP's list](img/rnode-setup-list.png) | the list on SHUNT with its value |
| ![ROLE](img/rnode-setup-role.png) | ROLE's choice |
| ![INA228 ADDRESS](img/rnode-setup-addr.png) | INA228 ADDRESS's choice on 0x45 |
| ![SHUNT](img/rnode-setup-shunt.png) | SHUNT at 125µΩ: range, step, the value before |
| ![NAME](img/rnode-setup-name.png) | NAME 4 characters into `F5B-PACK` |
| ![I2C SCAN](img/rnode-setup-scan.png) | I2C SCAN of the board's bus with a MATEK INA228 board and a TMP1075 |

## Flashing over USB

The node's USB Serial/JTAG port is the socket J3. BOOT is IO0: with a board
that runs no rcbench firmware, hold it while the cable goes in. The build
is the servo node's ([Building and flashing](Nodes.md#building-and-flashing))
with `-B build-ws185` and `sdkconfig.defaults;sdkconfig.ws185`. The CI job
"Node image" names the merged image
`rcbench-node-ws185-merged-<version>.bin`. A release carries it with its
`.sig` file, and the [web flasher](../flasher/README.md) lists it as the
round node. It is written at 0x0.

## Current limitations

- The faces, the touch zones, the colours, the CST816's orientation
  against the glass and the time of a full frame on the QSPI bus have not
  run on hardware.
- A NAME of 16 characters shows its first 15 in the title tag.
- The ANGLE role has no round faces of its own: its readout is the
  power latch's boot face.
