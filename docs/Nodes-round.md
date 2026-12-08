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
panel as the power node does ([The sensor nodes](Nodes.md)). In the ANGLE
role it reads a control surface's deflection from its QMI8658 and sends it
to the panel as the angle node. This page holds its faces in both roles,
its touch zones, its own SETUP and the 6-step CALIBRATE. A message of the
power latch (the switch-off's warning and choice, BATTERY EMPTY, ON USB)
comes first in either role.

| Part | Where |
| --- | --- |
| the faces' state and scenes: boot, METER, EXTREMES, ANGLE, SETUP, CALIBRATE, update, under the host suite | `firmware/node/main/node_rface.c` |
| the ANGLE faces, CALIBRATE's faces and the power messages, under the host suite | `firmware/node/main/node_aface.c` |
| the angle role: readings, ZERO, LENGTH, the settings, the calibration | `firmware/node/main/node_ang.c` |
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
| ![The boot face](img/rnode-boot.png) | 10s after the start: board, role, BLE name, firmware, the time left as a ring in steps of 100ms; `PRESS: SETUP` while no panel is linked. A link or the end of the 10s goes to METER, in the ANGLE role to the ANGLE face |
| ![METER](img/rnode-meter.png) | VOLT, CURR, PWR (the means of the last 200ms), USED in mAh and ENERGY in Wh (the run's totals from the INA228's CHARGE and ENERGY, counted from the run's start at 5A for 100ms), TEMP (the hottest TMP1075). Rings: the current against the INA228's full scale in force (163.84mV or 40.96mV over the shunt), anticlockwise for a negative current; the voltage against the first pack reading of 1.00V or more × 1.25; the power against their product |
| ![METER without a sensor](img/rnode-no-sensor.png) | no window from the INA228 in the last 200ms: dashes and `NO SENSOR` |
| ![EXTREMES](img/rnode-extremes.png) | voltage, current and power, highest (MAX) and lowest (MIN). A PRESS resets the six and the run's mAh and Wh |
| ![The update](img/rnode-update-ask.png) | a firmware update over Bluetooth LE: the BOOT key (IO0) held 1s accepts within 30s; no hold refuses it |

A face whose content changed is drawn whole and sent whole: 259,200 bytes
on the QSPI (quad serial peripheral interface) bus at 40MHz, about 13ms.
METER changes at most 5 times a second.

## The ANGLE face

The ANGLE face shows the deflection the node's screen reads, one decimal
and signed, against the node's own zero when one is set. Under it the
trailing edge's travel, LENGTH x sin(angle), in mm, as the panel's RUDDER
readout. Ring 0 runs from 12 o'clock, clockwise for a positive angle and
anticlockwise for a negative one: half a turn at ARC SCALE (45° by
default) and no further. The title tag carries the node axis, `X` or `Y`.

| LENGTH in force | Where it comes from |
| --- | --- |
| the panel's RUDDER LENGTH, 10 to 500mm | while a panel is linked and has sent one (`RCNODE_OP_LENGTH`); never stored on the node |
| the node's own LENGTH, 0 or 10 to 500mm | without a link, or while the linked panel has none (its LENGTH under 10mm) |
| none (0) | `SET LENGTH FOR mm` in place of the travel; the second hint reads `SETUP > LENGTH` while linked |

| The hinge's quality q of the node axis | Face |
| --- | --- |
| 0.87g or more | `HINGE OK` in green |
| 0.50g to 0.87g | `HINGE STEEP 0.62g` in amber, `LAY THE HINGE LEVEL` in amber once calibrated |
| under 0.50g | `HINGE TOO STEEP 0.31g` in red, the number dimmed, the ring red, `LAY THE HINGE LEVEL` |
| no frame in the last 100ms | `--`, no arc, `NO SENSOR` |

`NOT CALIBRATED` stands in amber while no calibration is applied. The cell
under 3.50V adds `BATTERY LOW 3.48V` in amber below a steep hinge's line.
The second hint reads `LENGTH 60mm` while linked and `HOLD: ZERO` without
a link.

ZERO: the middle held 1,000ms zeroes the node's screen, in RAM only; the
frames on the link keep the measured angles. A hold's progress shows from
200ms as a second ring inside the angle's that fills over the 1,000ms, with
`HOLD TO ZERO` and the time held; every hold on the round node, in SETUP and
CALIBRATE as well, shows the same ring. `ZERO SET`, `THIS SCREEN ONLY` and
`NOT SAVED` stand 2s afterwards. While a panel is linked the panel holds the
zero: the hold reads `ZERO ON THE PANEL` in amber for 2s, and a panel's
ZERO sets the node's screen zero at once. A PRESS on the ANGLE face opens
SETUP while no panel is linked.

| Face | Shows |
| --- | --- |
| ![ANGLE, linked](img/rnode-angle.png) | +12.4° with LENGTH 60mm from the panel: +12.9mm, the ring clockwise |
| ![ANGLE without a link](img/rnode-angle-local.png) | -23.0°, -23.4mm, the ring anticlockwise, `LOCAL`, `HOLD: ZERO` |
| ![A steep hinge](img/rnode-angle-steep.png) | about Y, q 0.62g, not calibrated |
| ![A hinge too steep](img/rnode-angle-too-steep.png) | q 0.31g: the number dimmed, the ring red |
| ![No LENGTH](img/rnode-angle-no-length.png) | no LENGTH on either end |
| ![ZERO held](img/rnode-zero-hold.png) | the middle held 600ms: the second ring at 0.6 of a turn |
| ![ZERO SET](img/rnode-zero-set.png) | the 2s after a ZERO |
| ![ZERO refused](img/rnode-zero-panel.png) | a hold while linked |
| ![BATTERY LOW](img/rnode-battery-low.png) | the cell at 3.48V: the battery at 20% in amber |

## The power messages

The power latch's messages take the screen over every face in both roles,
the update's included. The PWR key held 5s warns; released from 5s it
asks OFF / KEEP ON; held on to 10s it unbinds: the node sends STATUS with
`RCNODE_ST_UNBIND`, the linked panel forgets the node as its own unbind
does, and the node ends the link 300ms later and advertises again. A panel
that misses that STATUS connects the node again after the end.

| Face | Shows |
| --- | --- |
| ![The switch-off's warning](img/rnode-off-warn.png) | the PWR key held 5s: the face blinks red, 500ms lit and 500ms dark |
| ![OFF or KEEP ON](img/rnode-off-ask.png) | released from 5s: the focused choice in brackets, KEEP ON after 10s |
| ![BATTERY EMPTY](img/rnode-battery-empty.png) | under 3.30V three readings in a row: 2s, then the latch is released |
| ![ON USB](img/rnode-on-usb.png) | OFF on USB: the board stays powered |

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
| NODE AXIS | ANGLE: X (the line from the USB-C socket to the opposite rim) or Y (across it): the hinge's direction on the board |
| LENGTH | ANGLE: 0 (none) or 10 to 500mm, a detent 1mm up to 100mm and 5mm above; the node's own, used without a link |
| ARC SCALE | ANGLE: 10, 20, 30, 45, 60 or 90°: the angle that fills half a turn of the ring |
| AUTO OFF | ANGLE: OFF, 5, 10 or 30min without link, touch or key |
| DIM AFTER | ANGLE: OFF, 10, 30 or 60s without touch or key, then 30% backlight |
| ORIENTATION | ANGLE, on the C6-1.47 only: PORTRAIT, USB-C LEFT or USB-C RIGHT ([Orientation](Nodes-c6147.md#orientation)); the 1.85 has no such row |
| CALIBRATE | ANGLE: the 6-step calibration (below); the value reads `CALIBRATED` or `NOT CALIBRATED` |
| SAVE | stores the values, clears the highest and lowest and the run, goes to METER, in the ANGLE role to the ANGLE face |

SETUP opens with a PRESS on the boot face while no panel is linked. A
detent moves the focus; the focused row's value stands under the list. A
PRESS opens the row; a HOLD leaves SETUP without saving. In a choice list
a PRESS takes the focused value and a HOLD keeps the one before. While
SETUP is open, the node does not advertise; 60s without a touch leave it,
CALIBRATE aside. The POWER role's SETUP holds ROLE, NAME, INA228 ADDRESS,
SHUNT, INA228 RANGE, LIGHT, I2C SCAN and SAVE; the ANGLE role's ROLE, NAME,
NODE AXIS, LENGTH, ARC SCALE, AUTO OFF, DIM AFTER, CALIBRATE and SAVE.
NODE AXIS, LENGTH and ARC SCALE live in NVS namespace "ang" (keys "axis",
"len", "arc"), AUTO OFF and DIM AFTER in "latch" ("autooff", "dim").

| Face | Shows |
| --- | --- |
| ![SETUP's list](img/rnode-setup-list.png) | the list on SHUNT with its value |
| ![ROLE](img/rnode-setup-role.png) | ROLE's choice |
| ![INA228 ADDRESS](img/rnode-setup-addr.png) | INA228 ADDRESS's choice on 0x45 |
| ![SHUNT](img/rnode-setup-shunt.png) | SHUNT at 125µΩ: range, step, the value before |
| ![NAME](img/rnode-setup-name.png) | NAME 4 characters into `F5B-PACK` |
| ![I2C SCAN](img/rnode-setup-scan.png) | I2C SCAN of the board's bus with a MATEK INA228 board and a TMP1075 |
| ![The ANGLE SETUP](img/rnode-angle-setup.png) | the ANGLE role's list on LENGTH with its value |
| ![LENGTH](img/rnode-angle-length.png) | LENGTH at 55mm, 60mm before |

## CALIBRATE

The accelerometer's offset (up to 100mg) and scale (up to 6%) are taken
out by a 6-position calibration. Each step asks for one face of the board
up, held still for 2s with a spread under 5mg: SCREEN UP, SCREEN DOWN,
USB-C UP, USB-C DOWN, LEFT EDGE UP, RIGHT EDGE UP. A ring fills over the
2s, the spread so far stands under it, and 6 rim ticks show the step. A
move begins the step again. A face taken shows the |g| of its mean and the
next face; a PRESS goes on. After the sixth the node solves offset and
scale per axis and refuses a result whose calibrated |g| of a face is off
1.000g by more than 2%. An accepted calibration is in force at once and
kept in NVS (namespace "ang", key "cal"); the frames carry
`RCNODE_ANF_UNCAL` until one is. A HOLD ends CALIBRATE at any step and
keeps the calibration before.

| Face | Shows |
| --- | --- |
| ![A step under way](img/rnode-cal-step.png) | step 3, USB-C UP, held still 1.2s of 2s |
| ![A step taken](img/rnode-cal-taken.png) | the face taken: its \|g\| and the next face |
| ![The result](img/rnode-cal-result.png) | \|g\| of each face calibrated, ACCEPTED, SAVED |

## Flashing over USB

The node's USB Serial/JTAG port is the socket J3. BOOT is IO0: with a board
that runs no rcbench firmware, hold it while the cable goes in. The build
is the servo node's ([Building and flashing](Nodes.md#building-and-flashing))
with `-B build-ws185` and `sdkconfig.defaults;sdkconfig.ws185`. The CI job
"Node image" names the merged image
`rcbench-node-ws185-merged-<version>.bin`. A release carries it with its
`.sig` file, and the [web flasher](../flasher/README.md) lists it as the
round node. It is written at 0x0. A release also carries the application
image `rcbench-node-ws185-<version>.bin` with its `.sig` file, the file a
panel names for the node's update over Bluetooth LE.

## Current limitations

- The faces, the touch zones, the colours, the CST816's orientation
  against the glass and the time of a full frame on the QSPI bus have not
  run on hardware.
- A NAME of 16 characters shows its first 15 in the title tag; on the ANGLE
  face its first 13 beside the axis.
- A panel that misses the unbind's STATUS connects the node again after
  the link's end.
- The calibration's date is the node's run time in seconds: the PCF85063
  RTC (real-time clock) is not read.
