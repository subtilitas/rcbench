# The round node's screens

<sub>**English** · [Deutsch](Nodes-round-de.md)</sub>

![Computer picture: the round node in its case with the clip](../hardware/mechanical/renders/casing/lcd185_case_assembled.png)

The round node is a small add-on device with a screen and a battery of its own. It can
do two things, one at a time:

- **ANGLE:** measure how far a control surface turns. Guide:
  [The angle node](Nodes-angle.md).
- **POWER:** measure voltage, current and power of a motor. It needs a measuring board
  for that. Guide: [The power node](Nodes.md#the-power-node).

## Choose what it measures

![ROLE: POWER or ANGLE](img/rnode-setup-role.png)

1. Hold the PWR key until the screen lights up.
2. Tap SETUP within 10s.
3. Tap NODE, then ROLE. The factory setting is POWER.
4. Choose ANGLE or POWER and tap SAVE. The node restarts.

## Switch it off

Hold PWR for 5s and let go. Tap OFF. If you hold the key for 10s, the panel forgets the
node, and you have to connect it again.

## Read the angle without the panel

![The angle on the node, the ZERO button at the bottom](img/rnode-angle-local.png)

Clip the node onto the surface, set the surface straight and tap ZERO. DEFLECTION then
shows the angle in degrees. After it is switched on the node warms up for 2min at
least; until then it does not take ZERO.

## Details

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
to the panel as the angle node. This page holds its screens in both
roles, its SETUP, the 6-step CALIBRATE and the power latch's popups. The
screens are built from the panel's parts ([Screens](Screens.md)): the
band with its tag, the SETUP hub of tiles, lists with the value at the
right, popup lists, the keypad and the keyboard, buttons and reading
cards.

The screens follow the display node's and the servo node's rules
([The display node's screen](Nodes-setup.md), [The servo node](Nodes-servo.md)):
the same colours, the same words, BACK as the bottom left button, every
control at least 48px high (here 56px or 70px), SETUP only from the boot
screen's button, and taps only: no swipe, no hold anywhere, no hidden tap
zone. The round glass keeps the panel's tile hub for SETUP.

| Part | Where |
| --- | --- |
| the band, buttons, rows, tiles, popup lists, keys, cards and the finger's gesture on a board's frame, under the host suite | `shared/dial/nui_frame.c`, `nui_draw.c`, `nui_build.c` |
| the screens' state and taps, under the host suite | `firmware/node/main/screen/node_bui.c` |
| SETUP's tiles, rows, values and choices | `firmware/node/main/screen/node_bui_set.c` |
| the boot screen, the POWER home, MAX/MIN, the hub, the lists, the popups | `firmware/node/main/screen/node_bui_page.c` |
| the ANGLE home and CALIBRATE | `firmware/node/main/screen/node_bui_ang.c` |
| the keypad and the keyboard | `firmware/node/main/screen/node_bui_keys.c` |
| the angle role: readings, ZERO, LENGTH, the settings, the calibration | `firmware/node/main/sensor/node_ang.c` |
| the display task: the touch, the values, the frame | `firmware/node/main/screen/node_rdisp.c`, `firmware/nodecore/touch/nc_touch.c`, `firmware/node/main/screen/node_vals.c` |
| the board's bring-up, the frame, the PWR key | `firmware/node/main/board/node_ws185.c` |
| the committed screens | `tools/render_rnode.py`, `docs/img/rnode-*.png` |

## Wiring in the POWER role

The node reads the current in the battery lead of the ESC. It runs from its own
one-cell LiPo on J1 and feeds the INA228 board from J7. Four wires go to that board.

| From | To | Note |
| --- | --- | --- |
| J7 pin 1 (SCL, IO10) | SCL | the board pulls SDA and SCL to 3.3V with 10kΩ |
| J7 pin 2 (SDA, IO11) | SDA | |
| J7 pin 3 (3.3V) | VCC or VIN of the INA228 board | the pad's name differs by board; the INA228 takes 2.7 to 5.5V |
| J7 pin 4 (GND) | GND of the INA228 board | |
| GND of the INA228 board | the pack's negative | the INA228 measures the pack's voltage against it |

Pin 1 of J7 is the end nearest the USB-C socket, pin 4 the end toward the RST key; the
board has no mark for it. Wire by the names, not plug to plug: the MATEK board has its
pins in another order than J7. On the MATEK I2C-INA-BM the 3.3V goes to the pad marked 5V.
Its maker states 4 to 9V there; its reading on 3.3V is not measured. The shunt goes into the plus lead only,
between the pack and the ESC.

The case `lcd185_case_power` ([STEP](../hardware/mechanical/models/casing/lcd185_case_power.step), [STL](../hardware/mechanical/models/casing/lcd185_case_power.stl)) lets the four wires out at
J7: the opening is 7.0 x 3.8mm and takes 4 wires up to 1.5mm across, 26 AWG in silicone. A cable tie
up to 2.5mm wide through the bracket under it holds them, so a pull does not reach J7. The rest
is the case of the angle role ([Parts and mounting](Nodes-angle.md#parts-and-mounting)), with the
cell in it. It is not printed yet. The size of J7's plug is estimated from the socket, not measured.

PWR, held until the screen lights, switches the node on: the firmware takes the power
over as its first step, and the key may be let go.

The USB-C socket charges the cell at 0.5A. Take the pack off before a cable goes in:
the pack's negative is the node's GND, and the cable joins it to the ground of the
computer or charger ([The ground rule](Nodes.md#the-ground-rule)). Before the first
connect, check the INA228 board's pull-up rail as for the power node
([Wiring](Nodes.md#wiring)).

## The glass

The glass is 47.0mm across for 360 pixels: 7.66px/mm. The panel's
smallest target is 48px at 6.67px/mm, 7.2mm (`UI_TAP_MIN`). On the round
node every target (a button, a row, a tile, a key) is 56px (7.3mm) or more
in both directions, over the 48px of the display node and the servo node. Every text and every target lies inside the safe
circle, radius 174 about the middle, 6px (0.8mm) inside the glass's edge
(`test_node_bui`, English and German, every screen). The screen's rows:

| Rows | Part |
| --- | --- |
| 22 to 77 | the tag: the screen's name; 145px wide at most; no touch target |
| 80 to 95 | the state line: the link, its bars, the battery |
| 100 to 273 | the body: 3 rows of 56px at a pitch of 59px, 2 × 2 tiles, or the reading cards |
| 278 to 333 | the strip: 1 button of 162px or 2 of 78px; BACK is the first, the bottom left, on every screen that goes back |

The colours and shapes are the panel's in its dark theme
([The colours and shapes](Nodes-setup.md#the-colours-and-shapes)). The name
of a screen stands in the cyan tag. SETUP on the boot screen, SAVE, OK and
NEXT are cyan; OFF of SWITCH OFF? is red.

The state line shows a green dot and `PANEL` while a panel is linked, a
grey dot and `LOCAL` otherwise; the link bars from the link's RSSI
(received signal strength indication: 4 bars from -60dBm, 3 from -70dBm, 2
from -80dBm, else 1); the battery from 3.30V (0%) to 4.20V (100%) in
green, in amber under 3.50V, or `USB` for a reading under 1.00V.

A tap acts when the finger lifts on the target it went down on; a finger
that slides off its target taps nothing. A move of more than 10px (1.3mm;
the panel's is 8px) is no tap and moves nothing: there is no swipe and no
scrolling by drag. A list that has more rows than fit shows a page of whole
rows and a `PAGE n` button in the strip (`SEITE n` in German); the button
shows the next page, and the last page goes round to the first. A bar
beside the rows shows where the page sits and takes no touch. No control of
the node switches power or a voltage on, so no control is a hold.

The display task runs every 20ms. A new page, or a page whose items
moved, came or went (a new hinge band adds or drops a line), is drawn
whole and sent whole: 259,200 bytes on the QSPI (quad serial peripheral
interface) bus at 40MHz (20MB/s), about 13ms. Otherwise only the boxes
whose content changed are drawn into the frame and sent, each box whole
before it goes (`nui_dirty()`). The ANGLE home's readings change with
every angle frame, 50 times a second: the DEFLECTION and TRAILING EDGE
cards and the hinge line, its q new with every frame in the STEEP band,
97,352 bytes at most, 4.9ms on the bus. A pressed look that changes in
the same 20ms as the readings goes alone, the readings 20ms later
(`nui_dirty_tick()`), so no 20ms sends both. The POWER home's readings change 5 times a second. The CST816 sits on its own I2C bus (IO1 SDA, IO3
SCL) at 0x15, is read every 20ms, and its auto sleep is switched off at
the start. Every touch counts as activity for the latch's dimming and
AUTO OFF.

## Boot screen

The boot screen shows for 10s after the start, as the display node's
splash does: the wordmark `rcbench`, the role (`POWER NODE` or `ANGLE
NODE`), the node's name (the NAME in SETUP, else the BLE name), `FIRMWARE`
and the version, `JuWi made`, a bar of the time left (cyan, shortening in
steps of 100ms) and a big SETUP button (cyan, dark text). The button
is 240 × 56px on the 1.85 and the only way into SETUP. It stands for the
whole 10s, whether a panel links or not: a link does not end the boot
screen. The end of the 10s goes to the role's home; in a role without a
home the boot screen stays. After the 10s SETUP opens only after a restart
(power off and on, or the update's restart). An open SETUP stays open when
a panel or a phone connects.

| Screen | Shows |
| --- | --- |
| ![The boot screen](img/rnode-boot.png) | 3s after the start, POWER: the wordmark, role, name, FIRMWARE, JuWi made, the bar, SETUP |
| ![The boot screen, linked](img/rnode-boot-linked.png) | a panel linked within the 10s: SETUP stays |

## The POWER home

Three reading cards as on the panel's MOTOR & ESC: VOLT, CURR and PWR, the
means of the last 200ms, each with its colour tick, the lowest voltage
(`min`) or the highest current and power (`pk`) under the label, and a
bar: the current against the INA228's full scale in force (163.84mV or
40.96mV over the shunt), the voltage against the first pack reading of
1.00V or more × 1.25, the power against their product. Under the cards
stand the run's mAh and Wh (the INA228's CHARGE and ENERGY, counted from
the run's start at 5A for 100ms) and the hottest TMP1075. The strip holds
MAX/MIN, a button of 162px. SETUP is not on the home.

| Screen | Shows |
| --- | --- |
| ![The POWER home](img/rnode-meter.png) | a run on a 6S pack, linked |
| ![No sensor](img/rnode-no-sensor.png) | no window from the INA228 in the last 200ms: dashes and `NO SENSOR` in amber, on USB |
| ![Not readable](img/rnode-not-readable.png) | the stored shunt cannot be read: dashes ([A shunt or address that cannot be read](Nodes-setup.md#a-shunt-or-address-that-cannot-be-read)) |
| ![MAX/MIN](img/rnode-extremes.png) | the highest (MAX) and lowest (MIN) voltage, current and power; BACK goes home; RESET resets the six and the run's mAh and Wh |

## The ANGLE home

The DEFLECTION card shows the angle the node's screen reads, one decimal
and signed, against the node's own zero when one is set; under it ARC
SCALE, and a bar from the middle that reaches the card's edge at ARC SCALE
(45° by default), to the right for a positive angle. The TRAILING EDGE
card shows the trailing edge's travel, LENGTH x sin(angle), in mm, as the
panel's RUDDER readout, and the LENGTH in force under it. The tag holds
the node's title and its axis, `X` or `Y`.

| LENGTH in force | Where it comes from |
| --- | --- |
| the panel's RUDDER LENGTH, 10 to 500mm | while a panel is linked and has sent one (`RCNODE_OP_LENGTH`); never stored on the node |
| the node's own LENGTH, 0 or 10 to 500mm | without a link, or while the linked panel has none (its LENGTH under 10mm) |
| none (0) | dashes, and `SET LENGTH FOR mm` in amber |

Under the cards stand up to three state lines:

| The hinge's quality q of the node axis | Lines |
| --- | --- |
| 0.87g or more | `HINGE OK` in green |
| 0.50g to 0.87g | `HINGE STEEP 0.62g` in amber; `LAY THE HINGE LEVEL` once calibrated |
| under 0.50g | `HINGE TOO STEEP 0.31g` and `LAY THE HINGE LEVEL` in red, the cards dimmed |
| no frame in the last 100ms | dashes, no bar, `NO SENSOR` |

A band changes only 0.01g past its threshold: OK goes under 0.86g and
comes back at 0.88g; TOO STEEP comes under 0.49g and goes at 0.51g. A q
that wanders across 0.87g or 0.50g keeps the band on show.

`NOT CALIBRATED` stands in amber while no calibration is applied,
`BATTERY LOW 3.48V` in amber with the cell under 3.50V.

`SET THE AXIS IN SETUP` stands in amber while NVS does not give the stored
NODE AXIS back. The node turns about X then, the band's title ends
in `?`, NODE AXIS in MOUNT reads `NOT READABLE`, and the frames carry
`RCNODE_ANF_UNCAL` as they do without a calibration: a panel shows
`NOT CALIBRATED`, and RUDDER AUTO does not start. A calibration does not end it;
X or Y chosen in MOUNT and saved, or NODE AXIS set over the link, does. SAVE
without a choice leaves the axis as it is. A second record marks that an axis was
stored, so a damaged one, which NVS drops, is found; with all of NVS erased, or
the flash page of both lost, the axis is X as on a new node.

`REMOTE CALIBRATION` stands first, in the accent colour, while a central
runs CALIBRATE over the link
([Settings and CALIBRATE from a central](Nodes-angle.md#settings-and-calibrate-from-a-central)).
`WARMING UP +0.4°C/min` stands next, in amber, while the node warms up
after power-up ([The warm-up](Nodes-angle.md#the-warm-up)): the
QMI8658's die temperature still moves more than 0.2°C/min, and the
accelerometer's offset moves with it. The rate is left out while fewer
than 10 temperature readings are in hand. ZERO waits for the warm-up: a
tap on ZERO shows `ZERO AFTER WARM-UP` and the rate for 2s and sets no
zero.

ZERO zeroes the node's screen, in RAM only; the frames on the link keep
the measured angles. ZERO is the one button of the strip, always shown. `ZERO SET`, `THIS SCREEN ONLY` and `NOT SAVED` stand
2s in the state lines. While a panel is linked the panel holds the zero:
ZERO is dim, a tap on ZERO shows `ZERO ON THE PANEL` for 2s, and a panel's
ZERO sets the node's screen zero at once. The home has no SETUP button and
no hidden button: no tap on the glass shows or presses anything but ZERO.
A power popup or the update screen over the home takes its own touches.
The console's `ang zero` and `ang cal` remain.

| Screen | Shows |
| --- | --- |
| ![ANGLE, linked](img/rnode-angle.png) | +12.4° with LENGTH 60mm from the panel: +12.9mm |
| ![ANGLE without a link](img/rnode-angle-local.png) | -23.0°, -23.4mm, the bar left of the middle, `LOCAL` |
| ![A steep hinge](img/rnode-angle-steep.png) | about Y, q 0.62g, not calibrated |
| ![A hinge too steep](img/rnode-angle-too-steep.png) | q 0.31g: the cards dimmed |
| ![No LENGTH](img/rnode-angle-no-length.png) | no LENGTH on either end |
| ![The axis cannot be read](img/rnode-angle-axis.png) | the stored NODE AXIS cannot be read: the title ends in `?` |
| ![ZERO SET](img/rnode-zero-set.png) | the 2s after a ZERO |
| ![ZERO refused](img/rnode-zero-panel.png) | ZERO tapped while linked |
| ![REMOTE CALIBRATION](img/rnode-angle-remote.png) | a central runs CALIBRATE |
| ![WARMING UP](img/rnode-angle-warming.png) | after power-up: the temperature rises 0.4°C/min |
| ![ZERO refused while warming](img/rnode-zero-warming.png) | ZERO tapped while the node warms up |
| ![BATTERY LOW](img/rnode-battery-low.png) | the cell at 3.48V: the battery at 20% in amber |

## SETUP

SETUP opens from the boot screen's button only ([Boot screen](#boot-screen)),
with or without a panel linked. While SETUP is open, the node does not
advertise. SETUP is a hub of tiles; a tile opens a list of its settings
with the value at the right; a tap on a row opens its popup list, its
keypad or its keyboard. Every screen of SETUP has BACK as the bottom left
button of the strip: a popup list, a keypad or a keyboard goes back to its
list (the value before stays), a list to the hub, the hub home. The tag
names the screen and takes no touch.

| Role | Tile | Rows |
| --- | --- | --- |
| both | NODE | ROLE: POWER or ANGLE; NAME |
| POWER | SENSOR | BOARD: MATEK, XT90 or OWN VALUES, one pick for the three values of a measuring board ([The INA228](Nodes.md#the-ina228)); INA228 ADDRESS: AUTO or 0x40 to 0x4F; SHUNT: 50 to 10,000uΩ; VOLTAGE FACTOR: 1.000 to 10.000, typed as 4030 for 4.030; CURRENT DIRECTION: NORMAL or REVERSED; INA228 RANGE: AUTO, FINE or COARSE |
| POWER | LIGHT | LIGHT: OFF, POWER or TEMPERATURE, the LED strip on IO44 (header J9 pin 1), as the display node's ([The LED strip](Nodes-setup.md#the-led-strip)) |
| POWER | I2C SCAN | the answering addresses of 0x08 to 0x77: the board's own TCA9554 (0x20), PCF85063 (0x51) and QMI8658 (0x6B) by name, INA228s and TMP1075s by their ID registers; AGAIN scans again |
| ANGLE | MOUNT | NODE AXIS: X (the line from the USB-C socket to the opposite rim) or Y (across it), for the node's own screen; the panel has its own ([The two axis settings](Nodes-angle.md#the-two-axis-settings)); LENGTH: 0 (none) or 10 to 500mm, the node's own, used without a link; ARC SCALE: 10, 20, 30, 45, 60 or 90°, the angle that fills the bar |
| ANGLE | SCREEN | DIM AFTER: OFF, 10, 30 or 60s without touch or key, then 30% backlight; AUTO OFF: OFF, 5, 10 or 30min without link, touch or key |
| ANGLE | CALIBRATE | the 6-step calibration (below); the tile reads `CALIBRATED` in green or `NOT CALIBRATED` in amber |

A popup list shows one row per value, the value SETUP holds with its word and its edge in cyan; a tap takes a value, BACK keeps the one before. INA228 ADDRESS's 17
values and ARC SCALE's 6 stand on pages: the list opens on the page of the
value in force, and `PAGE n` shows the next one. The keypad has the keys
7 8 9 DEL, 4 5 6 CLR, 1 2 3 0 and, in the strip, BACK and OK; it types up
to 5 digits; OK refuses a value outside the range shown under the keys and
shows the range in amber. The keyboard has 3 pages of 14 characters: A to
N; O to Z, `-` and `_`; 0 to 9, `.` and SPACE. The strip's last row holds
BACK, the page key (it names the next page: `OPQ`, `123`, `ABC`), DEL and
OK, and stays on every page. NAME takes 16 characters at most; OK drops the
spaces at either end; an empty NAME is no name.

SAVE on the hub and on every list stores the values that differ, clears
the highest and lowest and the run, and stays: it is cyan while a value differs, `SAVED` and dim otherwise. A new ROLE restarts the node in it.
BACK on the hub with values that differ opens UNSAVED CHANGES: each
row as `name: saved > now`, and STAY (back to the hub), DISCARD (home, the
values before) and SAVE (store, then home). 60s without a touch leave
SETUP without storing; CALIBRATE waits. A panel that links does not leave
SETUP. NODE AXIS, LENGTH and
ARC SCALE live in NVS namespace "ang" (keys "axis", "len", "arc"), AUTO
OFF and DIM AFTER in "latch" ("autooff", "dim").

| Screen | Shows |
| --- | --- |
| ![The hub](img/rnode-setup-hub.png) | the POWER role's hub, nothing to save |
| ![The hub with a change](img/rnode-setup-hub-dirty.png) | SAVE in cyan |
| ![The ANGLE hub](img/rnode-setup-angle-hub.png) | the ANGLE role's hub |
| ![NODE](img/rnode-setup-node.png) | ROLE and NAME |
| ![SENSOR](img/rnode-setup-sensor.png) | BOARD and INA228 ADDRESS; the other four rows on the pages PAGE n shows |
| ![Not readable](img/rnode-setup-not-readable.png) | the stored address and shunt cannot be read |
| ![LIGHT](img/rnode-setup-light.png) | LIGHT |
| ![MOUNT](img/rnode-setup-mount.png) | NODE AXIS, LENGTH, ARC SCALE |
| ![SCREEN](img/rnode-setup-screen.png) | DIM AFTER, AUTO OFF |
| ![ROLE](img/rnode-setup-role.png) | ROLE's popup list |
| ![BOARD](img/rnode-setup-board.png) | BOARD's popup list on XT90 |
| ![INA228 ADDRESS](img/rnode-setup-addr.png) | INA228 ADDRESS's popup list on 0x45, its page 3 |
| ![INA228 RANGE](img/rnode-setup-range.png) | INA228 RANGE's popup list |
| ![LIGHT's values](img/rnode-setup-light-pick.png) | LIGHT's popup list |
| ![NODE AXIS](img/rnode-setup-axis.png) | NODE AXIS's popup list |
| ![ARC SCALE](img/rnode-setup-arc.png) | ARC SCALE's popup list on 45° |
| ![DIM AFTER](img/rnode-setup-dim.png) | DIM AFTER's popup list |
| ![SHUNT](img/rnode-setup-shunt.png) | SHUNT's keypad at 125uΩ |
| ![VOLTAGE FACTOR](img/rnode-setup-factor.png) | VOLTAGE FACTOR's keypad at 4.030 |
| ![SHUNT refused](img/rnode-setup-shunt-refused.png) | 20uΩ refused: the range in amber |
| ![LENGTH](img/rnode-setup-length.png) | LENGTH's keypad at 55mm |
| ![NAME](img/rnode-setup-name.png) | NAME's keyboard, 4 characters in |
| ![NAME's digits](img/rnode-setup-name-digits.png) | the keyboard's third page |
| ![I2C SCAN](img/rnode-setup-scan.png) | I2C SCAN of the board's bus with a MATEK INA228 board and a TMP1075 |
| ![UNSAVED CHANGES](img/rnode-setup-leave.png) | two changes, STAY, DISCARD, SAVE |

## CALIBRATE

The accelerometer's offset (up to 100mg) and scale (up to 6%) are taken
out by a 6-position calibration. Each step asks for one face of the board
up, held still for 2s: SCREEN UP, SCREEN DOWN, USB-C UP, USB-C DOWN,
LEFT EDGE UP, RIGHT EDGE UP. A step screen shows `STEP 3 / 6`, six dots
(green for the faces taken, the accent for the step), the face to put up,
a bar of the 2s held still and the spread so far.

Still means: the means of the step's 40ms blocks (2 frames, about 10
samples at 250Hz) lie within 8mg of each other on every axis. A single
raw sample does not decide it: at the datasheet's 200µg/√Hz with the
9.1Hz low-pass filter on, the raw samples of 2s spread about 5mg, more
on a noisier part. The host suite simulates the filter on with white
noise before it of 2.24mg rms (the datasheet) and 3mg rms: every face of
200 taken at the first try; 5mg rms: 199; 6mg: 182; 8mg: 25. The part's
real noise is not measured. Hand tremor of 4 to 12Hz keeps 66% to 97% of
its amplitude in a 40ms mean: a 20mg tremor spreads the means past 26mg.
A single sample up to about 60mg off moves its block's mean under 6mg
and is taken into the face. At the take the step's last block joins the
check once it holds half a block's samples, so a knock in the last 40ms
begins the step again; a shorter last block waits for the next batch. A
step
also begins again when no sample comes for 100ms (5 frames). For 1s after
a begin-again the line under the bar shows why in amber: `MOVED 11mg`
(the means' spread that began it again) or `NO SAMPLES`; the bar shows
the new window from 0. While the node warms up
([The warm-up](Nodes-angle.md#the-warm-up)) the step begins again every
20ms and the line reads `WARMING UP +0.4°C/min` in amber: no face is taken
from a drifting offset. A face lying still is taken 2.0s after its first
sample, plus up to one 20ms screen tick. A face taken shows the |g| of its
mean, the bar in green and the next face, and NEXT lights. NEXT after the sixth solves offset and scale per
axis and refuses a result whose calibrated |g| of a face is off 1.000g by
more than 2%. An accepted calibration is in force at once and kept in NVS
(namespace "ang", key "cal"); the frames carry `RCNODE_ANF_UNCAL` until
one is. BACK, the bottom left button, ends CALIBRATE at any step and keeps the
calibration before. The result shows |g| of each face, `ACCEPTED` and `SAVED` with
DONE, or `REFUSED` and `CALIBRATE AGAIN` with AGAIN and DONE.

A printed plate holds the node, case and clip, in each of the 6
positions: `lcd185_cal_plate` ([STEP](../hardware/mechanical/models/casing/lcd185_cal_plate.step),
[STL](../hardware/mechanical/models/casing/lcd185_cal_plate.stl),
[The calibration plate](Nodes-angle.md#the-calibration-plate)),
6 recesses numbered in the steps' order and engraved with the steps'
names. The node lies in its recess for the 2s and is lifted out to tap
NEXT, except in recess 1, where the glass stands over the plate.

A batch of samples (one 20ms frame) feeds a step only when the |g| of
every sample lies within 0.5g to 1.5g and every sample has the same
dominant axis and sign as the batch's first and as the axis held. A new
dominant axis is held once 3 batches in a row agree on it (60ms), as on
a turn to the next face. A sample read 1 or 3 bytes into its 6-byte
frame pairs one axis's high byte with the next one's low byte: on a still
node its |g| leaves the band. A read 2 or 4 bytes in turns the axes: its
first 2 batches are held back, a third in a row passes as a turn does. The console line counts the batches held back
(`cal drops`) and the FIFO resets (`FIFO resets`, a byte count that is not
whole samples). `ang raw` prints the next 20 batches as read
([The bench console](BenchConsole.md#the-angle-nodes-raw-samples-ang-raw)).

| Screen | Shows |
| --- | --- |
| ![A step under way](img/rnode-cal-step.png) | step 3, USB-C UP, held still 1.2s of 2s |
| ![A step begun again](img/rnode-cal-moved.png) | step 3 begun again 0.3s ago: `MOVED 11mg` in amber |
| ![A step while warming up](img/rnode-cal-warming.png) | step 3 while the node warms up: no face is taken |
| ![A step taken](img/rnode-cal-taken.png) | the face taken: its \|g\|, the next face, NEXT |
| ![An edge step](img/rnode-cal-edge.png) | step 5 taken: LEFT EDGE UP, next RIGHT EDGE UP |
| ![The result](img/rnode-cal-result.png) | \|g\| of each face calibrated, ACCEPTED, SAVED |
| ![Refused](img/rnode-cal-refused.png) | REFUSED: AGAIN or DONE |

## The power popups

The power latch's messages show as popups over every screen in both
roles, the update's included: a ring along the glass in the message's
colour and the node's title at the top. The PWR key held 5s warns;
released from 5s it asks SWITCH OFF?; held on to 10s it unbinds: the node
sends STATUS with `RCNODE_ST_UNBIND`, the linked panel forgets the node as
its own unbind does, and the node ends the link 300ms later and advertises
again. A panel that misses that STATUS connects the node again after the
end. In SWITCH OFF? a tap on OFF switches the node off as the key's OFF,
a tap on KEEP ON keeps it on; the key takes the framed answer (KEEP ON
when the popup opens), and 10s without an answer take KEEP ON. While a
popup stands no other tap counts. The LED strip gets its all-off frame
before the latch is released.

| Screen | Shows |
| --- | --- |
| ![The switch-off's warning](img/rnode-off-warn.png) | the PWR key held 5s: the ring and the text blink red, 500ms lit and 500ms dark |
| ![SWITCH OFF?](img/rnode-off-ask.png) | released from 5s: KEEP ON framed, the seconds left |
| ![BATTERY EMPTY](img/rnode-battery-empty.png) | under 3.30V three readings in a row: 2s, then the latch is released |
| ![ON USB](img/rnode-on-usb.png) | OFF on USB: the board stays powered |
| ![SWITCHING OFF](img/rnode-switching-off.png) | the latch released |
| ![The update](img/rnode-update-ask.png) | a firmware update over Bluetooth LE: the BOOT key (IO0) held 1s accepts within 30s; no hold refuses it |
| ![The update under way](img/rnode-update-send.png) | the transfer at 42% |

## Flashing over USB

The node's USB Serial/JTAG port is the socket J3. BOOT is IO0. With a board
that runs no rcbench firmware, plug the cable in fully, hold BOOT, press and
release RST, release BOOT. The build
is the servo node's ([Building and flashing](Nodes.md#building-and-flashing))
with `-B build-ws185` and `sdkconfig.defaults;sdkconfig.ws185`. The CI job
"Node image" names the merged image
`rcbench-node-ws185-merged-<version>.bin`. A release carries it with its
`.sig` file, and the [web flasher](../flasher/README.md) lists it as the
round node. It is written at 0x0. A release also carries the application
image `rcbench-node-ws185-<version>.bin` with its `.sig` file, the file a
panel names for the node's update over Bluetooth LE.

## Current limitations

- A panel that misses the unbind's STATUS connects the node again after
  the link's end.
- The calibration's date is the node's run time in seconds: the PCF85063
  RTC (real-time clock) is not read.
- The keyboard shows 14 of its 40 characters at a time: the circle holds
  18 keys of 7.3mm.
