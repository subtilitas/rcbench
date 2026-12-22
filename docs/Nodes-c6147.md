# The C6-1.47 node

<sub>**English** · [Deutsch](Nodes-c6147-de.md)</sub>

The C6-1.47 node is the node image on the Waveshare
ESP32-C6-Touch-LCD-1.47: an ESP32-C6FH8 (8MB flash in the package, no
PSRAM) with a 1.47" IPS display of 172 × 320 pixels on a JD9853, an
AXS5106L touch controller, a QMI8658A IMU (inertial measurement unit), a
TF card socket and a one-cell LiPo charger. INFO's board byte reads 4, the
update kind 7, the release image `rcbench-node-c6147-<version>.bin`. Its
role is ANGLE (the default) or POWER, chosen in its own SETUP or with the
console's `role ang` / `role pwr`; a change restarts the node. In the
ANGLE role it reads a control surface's deflection from its QMI8658 and
sends it to the panel as the angle node. In the POWER role it reads an
INA228 on the header's SDA and SCL and serves the panel as the power node
does ([The sensor nodes](Nodes.md)).

The node runs the round node's screens in the bench's menu style, built
for the rectangle ([The round node's screens](Nodes-round.md)): the same
SETUP hub, lists, popup lists, CALIBRATE steps and power popups, the
same settings and power logic. This page holds what differs: the board's
pins, its power, the screens' frame on the rectangle, its touch, and how
to build and flash it.

| Part | Where |
| --- | --- |
| the board's pins and facts | `firmware/nodecore/include/nc_board_c6147.h` |
| the board's bring-up: the I2C bus, the resets, the display, the frame | `firmware/node/main/node_c6147.c` |
| the JD9853 driver and its set-up bytes | `firmware/nodecore/lcd/jd9853.c`, `jd9853_init.h` |
| the AXS5106L's point, under the host suite | `shared/touch/axs5106.c` |
| the screens' parts on the 172 × 320 and 320 × 172 frames, under the host suite | `shared/dial/nui_frame.c`, `nui_draw.c`, `nui_build.c` |
| the screens' state and pages (shared with the 1.85) | `firmware/node/main/node_bui*.c`, `node_rdisp.c` |
| the key, dimming, AUTO OFF, the cutoff, the off (shared with the 1.85) | `firmware/node/main/node_ws185_pwr.c` |
| the committed screens | `tools/render_rnode.py --board c6147`, `--board c6147l`, `docs/img/c6node-*.png`, `docs/img/c6land-*.png` |

## Pins

From Waveshare's schematic (`ESP32-C6-Touch-LCD-1.47-Schematic-20261117.pdf`)
and the factory example's board support code, both in
[github.com/waveshareteam/ESP32-C6-Touch-LCD-1.47](https://github.com/waveshareteam/ESP32-C6-Touch-LCD-1.47).
`test_nc_board_c6147` holds the node's table to these values.

| GPIO | Net | Use in the node |
| --- | --- | --- |
| 0 | BAT_ADC | the cell through R21 200kΩ over R22 100kΩ: pin = cell / 3, ADC1 channel 0 at 12dB |
| 1 | LCD_SCL | the display's SPI clock, shared with the TF card |
| 2 | LCD_SDA | the display's SPI data, shared with the TF card |
| 3 | IO3 | the TF card's data out, header pin 15; not used |
| 4 | IO4 | the TF card's chip select, header pin 17; held high |
| 5 | IMU_INT1 | QMI8658 INT1, header pin 19; not used |
| 6 | IMU_INT2 | QMI8658 INT2, header pin 21; not used |
| 7 | IO7 | header pin 22: the LED strip's data in the POWER role |
| 8 | IO8 | header pin 20; a strapping pin; not used |
| 9 | BOOT | Key2 BOOT, R10 10kΩ pull-up, header pin 18: the download strap at reset; the latch's key and the update's accept key while the node runs |
| 12 | USB_N | USB D-: the console (USB Serial/JTAG), header pin 16 |
| 13 | USB_P | USB D+, header pin 14 |
| 14 | IO14 | JD9853 chip select |
| 15 | IO15 | JD9853 data/command; a strapping pin |
| 16 | ESP_TXD | UART0 TX through R2 499Ω, header pin 5; not used |
| 17 | ESP_RXD | UART0 RX, header pin 7; not used |
| 18 | ESP_SDA | I2C data: AXS5106L 0x63, QMI8658 0x6B, header pin 12; R11 10kΩ to 3V3 |
| 19 | ESP_SCL | I2C clock, header pin 10; R12 10kΩ to 3V3 |
| 20 | IO20 | AXS5106L reset, low active |
| 21 | IO21 | AXS5106L interrupt; not used |
| 22 | IO22 | JD9853 reset, low active |
| 23 | IO23 | the backlight: R14 1kΩ to T1 (SS8050), high lights it, LEDC PWM at 5kHz dims it |
| CHIP_PU | ESP_RST | Key1 RST, header pin 9 |

| Header pin | Net | Header pin | Net |
| --- | --- | --- | --- |
| 1 | VBUS | 2 | VBAT |
| 3 | GND | 4 | GND |
| 5 | ESP_TXD (GPIO16) | 6 | GND |
| 7 | ESP_RXD (GPIO17) | 8 | 3V3 |
| 9 | ESP_RST | 10 | ESP_SCL (GPIO19) |
| 11 | IO1 | 12 | ESP_SDA (GPIO18) |
| 13 | IO2 | 14 | USB_P (GPIO13) |
| 15 | IO3 | 16 | USB_N (GPIO12) |
| 17 | IO4 | 18 | BOOT (GPIO9) |
| 19 | IMU_INT1 (GPIO5) | 20 | IO8 |
| 21 | IMU_INT2 (GPIO6) | 22 | IO7 |

The display runs on SPI2 at 40MHz, mode 0; the controller's column 34 is
the frame's column 0 (the controller addresses 240 columns). A full frame
is 110,080 bytes, 22ms on the wire (arithmetic). The touch controller and
the IMU share the I2C bus at 400kHz; in the POWER role the INA228 and the
TMP1075s join it on header pins 10 and 12. The frame lies in internal RAM:
the board has no PSRAM.

## Power

USB-C VBUS feeds the ETA6098 charger and, through D1 (MBR230LSFT1G), the
system rail VSYS. Without VBUS the P-channel MOSFET Q1 (AO3401) connects
the cell (VBAT, header pin 2) to VSYS. The ME6217C33 LDO makes 3.3V from
VSYS, its enable tied to its input: the board has no power switch and no
latch, and runs whenever a cell or USB is connected. LED2 (PWR, red, 3kΩ
on VSYS) is lit whenever it has power; LED1 (CHG, red) is the charger's
status. The charge current is set by R18 82kΩ; its value in mA is not
derived here.

The node's off is deep sleep with no wake source: AUTO OFF, the panel's
OFF, the console's `off`, the key's choice OFF and the low-cell cutoff
(under 3.30V three readings in a row) all end the link, darken the
backlight and put the chip to sleep. The RST key starts the node again, on
the cell and on USB alike; the board never shows ON USB. The BOOT key is
the latch's key: released before 1s it switches the backlight off or on,
held 5s it warns, released from 5s it asks OFF / KEEP ON, held 10s it
unbinds the linked panel.

Without a latch the board keeps 3.3V in deep sleep, so the node puts each
part into its lowest state first: the angle role's task stops and the
QMI8658 gets CTRL7 0 and CTRL1 sensorDisable in either role; the power
role's sensors go to their own sleep; the JD9853 gets DISPOFF and SLPIN;
GPIO23 (the backlight) and GPIO20 (the AXS5106L's reset) are held low
through the sleep. What still draws from the cell:

| Draw | State in deep sleep | Current |
| --- | --- | --- |
| LED2 PWR, 3kΩ on VSYS | lit whenever the board has power | about 0.8mA at 4.2V (arithmetic, 1.8V forward voltage taken) |
| BAT_ADC divider R21 + R22, 300kΩ | across the cell at all times | about 14µA at 4.2V (arithmetic) |
| ME6217C33 LDO | on, its enable tied to its input | its quiescent current, not measured |
| ESP32-C6FH8 | deep sleep, no wake source | not measured |
| QMI8658 | powered down (sensorDisable) | not measured |
| JD9853 | sleep in | not measured |
| AXS5106L | held in reset | not measured |
| ETA6098 charger | no input | its leakage from the cell, not measured |
| TF card, when fitted | chip select high | not measured |

The total is not measured. A meter in series with the cell on VBAT
(header pin 2), USB unplugged, reads it after `off`.

## IMU axes

The QMI8658 (U3) sits on the back. Its axes, from the silkscreen beside U3
(schematic sheet 2, the back seen with USB-C J4 at the top): X to the
right, Y toward J4, Z out of the back. The node turns every sample into
the 1.85's node frame before the calibration, the angles and CALIBRATE's
screens see it ([The round node's screens](Nodes-round.md)):

| Node axis | Direction on the board | Chip axis |
| --- | --- | --- |
| X | from the board's middle away from USB-C | -Y |
| Y | Z × X: with USB-C at the top, to the right in the back view, to the left seen from the screen | +X |
| Z | out of the back, away from the screen | +Z |

The map is a 90° turn about Z, determinant +1: `NC_IMU_AXIS_X`,
`NC_IMU_AXIS_Y` and `NC_IMU_AXIS_Z` in `nc_board_c6147.h`. The 1.85's map
is the identity. The build stops on a map that is not a proper rotation
(`node_ang.c`).

Sign: the node reads its angles for its clip (`c6lcd147_clip`,
rcbench_hardware `hardware/mechanical/_gen_c6lcd147_case.py`). In the
clip the board lies screen up, node Y along the hinge, the USB-C end
toward the leading edge: the ANGLE home uses NODE AXIS Y. With ZERO taken at
neutral, the trailing edge going down reads positive on NODE AXIS Y, as
on the 1.85. NODE AXIS X reads positive when the node's -Y edge goes
down: the right edge, seen from the screen with USB-C at the top. The
board header's `NC_ANG_SIGN` (-1; the 1.85's is +1) negates both angles
after the maths and before ZERO, STREAM and the screen; the calibration
stays in the node frame. `test_node_ang_policy` holds both boards' signs
from 5° to 40°.

CALIBRATE's steps on this board: SCREEN UP, SCREEN DOWN, USB-C UP, USB-C
DOWN, LEFT EDGE UP (node +Y down), RIGHT EDGE UP (node +Y up), as on
the 1.85. The edges are named seen from the screen with USB-C, the
clip's end, at the bottom, as the node sits in use: node +Y is then the
right edge. CALIBRATE draws in the ORIENTATION in force when it starts
([Orientation](#orientation)). In PORTRAIT, USB-C at the top, the edge
names stay in the USB-C-down frame: as the picture reads, step 5 LEFT
EDGE UP lifts the edge at the right of the screen. In USB-C BOTTOM the
picture reads in the names' own frame: LEFT and RIGHT are the edges at
the left and the right of the screen. Turned to landscape, steps 5 and 6
name the edge as the picture reads:

| ORIENTATION | Step 5 (node +Y down) | Step 6 (node +Y up) |
| --- | --- | --- |
| PORTRAIT | LEFT EDGE UP | RIGHT EDGE UP |
| USB-C LEFT | TOP EDGE UP | BOTTOM EDGE UP |
| USB-C RIGHT | BOTTOM EDGE UP | TOP EDGE UP |
| USB-C BOTTOM | LEFT EDGE UP | RIGHT EDGE UP |

In USB-C LEFT, USB-C RIGHT and USB-C BOTTOM every name is the side that
points up as the picture reads; in PORTRAIT steps 5 and 6 are mirrored
against the picture. Steps 1 to 4 keep their names in every ORIENTATION. The calibration
plate's engravings carry the PORTRAIT names; its step numbers hold in
every ORIENTATION. The console's `ang cal face 3` reads
`left edge up (+Y down)`, `ang cal face 2` `right edge up (+Y up)`.

The calibration plate `c6lcd147_cal_plate`
([STEP](../hardware/mechanical/models/casing/c6lcd147_cal_plate.step),
[STL](../hardware/mechanical/models/casing/c6lcd147_cal_plate.stl),
[The calibration plates](Nodes-angle.md#the-calibration-plates)) holds the node, case and clip, in
the 6 positions in the steps' order, each recess engraved with its
step's number and name.

A step's stillness is the 1.85's
([CALIBRATE](Nodes-round.md#calibrate)): the means of its 40ms blocks lie
within 8mg on every axis, a gap over 100ms begins it again, and for 1s
after a begin-again the step shows `MOVED 11mg` or `NO SAMPLES` in amber.

The calibration's NVS record carries version 2: offsets and scales in the
node frame. A version 1 record holds them in the chip's axes. This board
does not apply one: the ANGLE home shows `NOT CALIBRATED` and the frames
carry UNCAL until CALIBRATE runs again. The 1.85, whose chip axes are the
node frame, applies version 1 records as before.

## Screens

The glass is 17.75mm across for 172 pixels: 9.69px/mm. The panel's
smallest target is 7.2mm (`UI_TAP_MIN`, 48px at 6.67px/mm); on the
C6-1.47 that is 70px, and every button, row, tile and key is 70px or more
in both directions. The glass's corners are rounded with a radius of 56px
(R5.75mm); every text and target lies inside the outline 3px in from the
edge (`test_node_bui`, English and German, upright and turned).

| Rows | Part |
| --- | --- |
| 10 to 29 | the band: the screen's name across the glass; no target |
| 32 to 47 | the state line: the link, its bars, the battery |
| 52 to 221 | the body: 2 rows of 70px at a pitch of 74px, 2 × 2 tiles, or the reading cards |
| 226 to 295 | the strip: BACK first where the screen goes back, 2 buttons of 70px |

BACK is the strip's first button, the bottom left, with the display node's
word (`BACK`, `ZURÜCK`), as on the round node. The colours are the display
node's. Where a screen has more buttons than the strip holds, the rest
stand in the row above it. A list with more rows than fit shows one page
of whole rows and a `PAGE n` button (`SEITE n`) in that row; the button
shows the next page and the last page goes round to the first. With 2
rows of 70px and a PAGE row, a list with more than 2 settings shows 1
setting a page. A
band name wider than the glass at 6x12 drops its first word:
INA228-MESSBEREICH reads MESSBEREICH. The hub's tiles show their names
only; CALIBRATE's tile shows `CALIBRATED` or `NOT CALIBRATED`. On the
MAX/MIN screen RESET PEAKS reads `RESET` (`LÖSCHEN`). CALIBRATE's BACK
ends it, as on the round node.

The panel's keypad and keyboard do not fit 7.2mm keys on 172px. SHUNT
and LENGTH get the panel's `-` and `+` with hold-repeat (the first step
on the press, then every 150ms from 500ms), from the value in force, by
the value's own step (SHUNT 5, 10, 50 or 100µΩ; LENGTH 1mm to 100mm and
5mm above, 0 below 10mm), held to the range. NAME gets `<` and `>` for
the cursor and `-` and `+` for the character under it, in the round
keyboard's order (A to Z, `-`, `_`, 0 to 9, `.`, SPACE), with
hold-repeat. One past the end `+` starts a character at A and `-` at
SPACE. The character under the cursor stands in brackets. BACK and OK
sit on the strip; BACK keeps the value before. A NAME loses a character by a SPACE at its end: OK
drops the spaces at either end.

| Screen | Shows |
| --- | --- |
| ![The boot screen, linked](img/c6node-boot-linked.png) | a panel linked within the 10s: SETUP stays |
| ![The boot screen](img/c6node-boot.png) | 3s after the start: the wordmark, role, name, FIRMWARE, JuWi made, the bar and SETUP (152 × 70px) |
| ![The POWER home](img/c6node-meter.png) | the POWER role's cards, linked |
| ![No sensor](img/c6node-no-sensor.png) | no window from the INA228: dashes, `NO SENSOR`, on USB |
| ![MAX/MIN](img/c6node-extremes.png) | the highest and lowest; BACK and RESET |
| ![ANGLE, linked](img/c6node-angle.png) | +12.4° with LENGTH 60mm from the panel |
| ![ANGLE without a link](img/c6node-angle-local.png) | -23.0°, the bar left of the middle |
| ![A steep hinge](img/c6node-angle-steep.png) | about Y, q 0.62g, not calibrated |
| ![A hinge too steep](img/c6node-angle-too-steep.png) | q 0.31g: the cards dimmed |
| ![No LENGTH](img/c6node-angle-no-length.png) | no LENGTH on either end |
| ![ZERO SET](img/c6node-zero-set.png) | the 2s after a ZERO |
| ![ZERO refused](img/c6node-zero-panel.png) | ZERO tapped while linked |
| ![REMOTE CALIBRATION](img/c6node-angle-remote.png) | a central runs CALIBRATE ([Settings and CALIBRATE from a central](Nodes-angle.md#settings-and-calibrate-from-a-central)) |
| ![A step while warming up](img/c6node-cal-warming.png) | CALIBRATE step 3 while the node warms up |
| ![WARMING UP](img/c6node-angle-warming.png) | after power-up: the temperature rises 0.4°C/min ([The warm-up](Nodes-angle.md#the-warm-up)) |
| ![ZERO refused while warming](img/c6node-zero-warming.png) | ZERO tapped while the node warms up |
| ![BATTERY LOW](img/c6node-battery-low.png) | the cell at 3.48V |
| ![The hub](img/c6node-setup-hub.png) | the POWER role's hub |
| ![The ANGLE hub](img/c6node-setup-angle-hub.png) | the ANGLE role's hub |
| ![SENSOR](img/c6node-setup-sensor.png) | INA228 ADDRESS; SHUNT and INA228 RANGE on the pages PAGE 2 and PAGE 3 show |
| ![MOUNT](img/c6node-setup-mount.png) | NODE AXIS, for the node's own screen; the panel has its own ([The two axis settings](Nodes-angle.md#the-two-axis-settings)); LENGTH and ARC SCALE on the next pages |
| ![SCREEN](img/c6node-setup-screen.png) | DIM AFTER; AUTO OFF and ORIENTATION on the next pages |
| ![ROLE](img/c6node-setup-role.png) | ROLE's popup list |
| ![INA228 ADDRESS](img/c6node-setup-addr.png) | INA228 ADDRESS's popup list on 0x45 |
| ![SHUNT](img/c6node-setup-shunt.png) | SHUNT's `-` and `+` at 125uΩ |
| ![LENGTH](img/c6node-setup-length.png) | LENGTH's `-` and `+` at 55mm |
| ![NAME](img/c6node-setup-name.png) | NAME: `F5B-` with the cursor past its end |
| ![I2C SCAN](img/c6node-setup-scan.png) | I2C SCAN: the board's AXS5106L and QMI8658 by name |
| ![UNSAVED CHANGES](img/c6node-setup-leave.png) | two changes; STAY in the strip, DISCARD and SAVE above it |
| ![CALIBRATE](img/c6node-cal-step.png) | step 3, USB-C UP, held still 1.2s of 2s; BACK and NEXT |
| ![CALIBRATE begun again](img/c6node-cal-moved.png) | step 3 begun again 0.3s ago: `MOVED 11mg` in amber |
| ![CALIBRATE's result](img/c6node-cal-result.png) | \|g\| of each face, ACCEPTED, SAVED |
| ![An edge step](img/c6node-cal-edge.png) | step 5 taken in PORTRAIT: LEFT EDGE UP, the USB-C-down name |
| ![SWITCH OFF?](img/c6node-off-ask.png) | released from 5s: KEEP ON framed |
| ![BATTERY EMPTY](img/c6node-battery-empty.png) | under 3.30V three readings in a row: 2s, then deep sleep |
| ![A step taken](img/c6node-cal-taken.png) | the face taken: its \|g\|, the next face, NEXT |
| ![Refused](img/c6node-cal-refused.png) | REFUSED: AGAIN or DONE |
| ![The hub with a change](img/c6node-setup-hub-dirty.png) | SAVE in green |
| ![NODE](img/c6node-setup-node.png) | ROLE and NAME |
| ![LIGHT](img/c6node-setup-light.png) | LIGHT |
| ![INA228 RANGE](img/c6node-setup-range.png) | INA228 RANGE's popup list |
| ![LIGHT's values](img/c6node-setup-light-pick.png) | LIGHT's popup list |
| ![NODE AXIS](img/c6node-setup-axis.png) | NODE AXIS's popup list |
| ![ARC SCALE](img/c6node-setup-arc.png) | ARC SCALE's popup list on 45° |
| ![DIM AFTER](img/c6node-setup-dim.png) | DIM AFTER's popup list |
| ![ORIENTATION](img/c6node-setup-turn.png) | ORIENTATION's popup list, its page 2 with USB-C BOTTOM |
| ![The switch-off's warning](img/c6node-off-warn.png) | the BOOT key held 5s |
| ![The update](img/c6node-update-ask.png) | a firmware update: the BOOT key held 1s accepts |
| ![The update under way](img/c6node-update-send.png) | the transfer at 42% |

`python3 tools/render_rnode.py --board c6147` writes every screen into
`docs/img/c6node-*.png` and `docs/img/de/`; `--check` compares them with
the render.

## Orientation

ORIENTATION in the ANGLE role's SETUP turns the screen: PORTRAIT (172 x
320, USB-C at the top, the default), USB-C LEFT or USB-C RIGHT (320 x
172, the board turned 90° so its USB-C end points left or right), or
USB-C BOTTOM (172 x 320, the board turned 180°, the node as it sits in
the clip seen with USB-C at the bottom). Either wing side then reads the
home upright. The row is the SCREEN tile's third, after AUTO OFF; only
this board offers it. Its popup list holds the 4 choices in 2 rows at a
time on 2 pages; PAGE n shows the other one. SAVE stores it in NVS namespace "node", key "turn" (1
byte: 0 PORTRAIT, 1 USB-C LEFT, 2 USB-C RIGHT, 3 USB-C BOTTOM); a stored
value out of range reads as PORTRAIT. Firmware that offers 3 choices
only reads a stored 3 as PORTRAIT. The boot screen and the home turn at every
start and when SETUP closes. The POWER role draws in portrait whatever
is stored.

The turn is the display's only: NODE AXIS, the IMU's axis map, the sign
and the calibration stay as they are. The JD9853's memory access control
(MADCTL) turns the picture: 0x00 in portrait, 0x60 (row and column
exchanged, columns reversed) for USB-C LEFT, 0xA0 (exchanged, rows
reversed) for USB-C RIGHT, 0xC0 (rows and columns reversed, no exchange)
for USB-C BOTTOM (`NC_LCD_MADCTL_*` in the board header). These
directions follow the controller's address rules; they are not measured
on the board. The controller's 240 columns hold the 172 visible ones from
column 34; in landscape they are the frame's rows, and the 34 goes to the
row window. USB-C BOTTOM keeps the portrait window: 34 columns lie on
either side, so the reversed columns are the same 172.
The touch's points turn with the picture (`nui_turn_point()`).

Turned, the boot screen, the ANGLE home and the popups draw at 320 x 172:
the band's row holds the name at the left and the state line at the
right (rows 6 to 23), the two cards stand side by side (rows 26 to 85),
one state line under them in 6x12, and the strip holds ZERO (rows 99 to
168). The boot screen turned holds the wordmark, role, name, FIRMWARE
and JuWi made in the left 190px and the bar, with SETUP (220 × 70px) in
the strip's row. The cards drop their second line (ARC SCALE, LENGTH).
SETUP's hub, its lists, popups and steppers draw upright: the screen
turns back while they are open and turns again on the home and on
CALIBRATE.

CALIBRATE turned draws a step in 4 rows between the band (rows 6 to 23)
and the strip: `STEP 3 / 6` in 6x12 left of the 6 dots (rows 26 to 39),
the face's name in 16x28 (rows 41 to 68), `HOLD STILL 2s` or `TAKEN` in
6x12 left of the stillness bar (rows 70 to 81), and the next face or why
the step began again in 6x12 (rows 83 to 94). The strip holds BACK, which
ends CALIBRATE, and NEXT (rows 99 to 168). The result shows `|g| PER
FACE` (rows 26 to 37), the 6 faces' |g| in 2 rows of 3 in 8x16 (rows 40
to 73), and ACCEPTED or REFUSED beside SAVED, NOT SAVED or CALIBRATE
AGAIN (rows 78 to 93); the strip holds DONE, or AGAIN and DONE.

CALIBRATE takes the ORIENTATION in force when it starts and holds it to
its end, the result included; AGAIN takes the one in force again. SETUP
holds its values while it is open, so ORIENTATION changes only by SAVE,
which closes SETUP. A run never turns while the board is held in a face:
a turn would rename the steps, move NEXT under the finger and redraw the
whole frame.

| Screen | Shows |
| --- | --- |
| ![ANGLE, landscape](img/c6land-angle.png) | +12.4°, linked: the bar right of the middle |
| ![ANGLE without a link, landscape](img/c6land-angle-local.png) | -23.0°: the bar left of the middle |
| ![A steep hinge, landscape](img/c6land-angle-steep.png) | about Y, q 0.62g |
| ![A hinge too steep, landscape](img/c6land-angle-too-steep.png) | q 0.31g: the cards dimmed |
| ![No LENGTH, landscape](img/c6land-angle-no-length.png) | no LENGTH on either end |
| ![ZERO SET, landscape](img/c6land-zero-set.png) | the 2s after a ZERO |
| ![ZERO refused, landscape](img/c6land-zero-panel.png) | ZERO tapped while linked |
| ![REMOTE CALIBRATION, landscape](img/c6land-angle-remote.png) | a central runs CALIBRATE |
| ![WARMING UP, landscape](img/c6land-angle-warming.png) | after power-up: WARMING UP +0.4°C/min |
| ![ZERO refused while warming, landscape](img/c6land-zero-warming.png) | ZERO tapped while the node warms up |
| ![BATTERY LOW, landscape](img/c6land-battery-low.png) | the cell at 3.48V |
| ![The boot screen, landscape](img/c6land-boot.png) | the ANGLE role's boot screen turned |
| ![The boot screen, landscape, linked](img/c6land-boot-linked.png) | a panel linked within the 10s: SETUP stays |
| ![The update, landscape](img/c6land-update-ask.png) | a firmware update offered |
| ![The switch-off's warning, landscape](img/c6land-off-warn.png) | the BOOT key held 5s |
| ![SWITCH OFF?, landscape](img/c6land-off-ask.png) | released from 5s, in the ANGLE role |
| ![BATTERY EMPTY, landscape](img/c6land-battery-empty.png) | under 3.30V: 2s, then deep sleep |
| ![The update under way, landscape](img/c6land-update-send.png) | the transfer at 42% |
| ![CALIBRATE, landscape](img/c6land-cal-step.png) | step 3, USB-C UP, held still 1.2s of 2s; BACK and NEXT |
| ![CALIBRATE begun again, landscape](img/c6land-cal-moved.png) | step 3 begun again 0.3s ago: `MOVED 11mg` in amber |
| ![CALIBRATE while warming up, landscape](img/c6land-cal-warming.png) | step 3 while the node warms up |
| ![A step taken, landscape](img/c6land-cal-taken.png) | the face taken: its \|g\|, the next face, NEXT |
| ![An edge step, landscape](img/c6land-cal-edge.png) | step 5 taken with USB-C LEFT: TOP EDGE UP, next BOTTOM EDGE UP |
| ![CALIBRATE's result, landscape](img/c6land-cal-result.png) | \|g\| of each face, ACCEPTED, SAVED |
| ![Refused, landscape](img/c6land-cal-refused.png) | REFUSED, CALIBRATE AGAIN: AGAIN or DONE |

`python3 tools/render_rnode.py --board c6147l` writes the landscape screens,
USB-C at the left, into `docs/img/c6land-*.png` and `docs/img/de/`. USB-C
RIGHT shows the same frame; the display turns it the other way.

USB-C BOTTOM draws the portrait frame, layout and touch targets as
PORTRAIT does, and the display turns the picture by 180°. The touch's
points turn with it. CALIBRATE's names are those of the table above.

| Screen | Shows |
| --- | --- |
| ![The boot screen, USB-C BOTTOM](img/c6bottom-boot.png) | the ANGLE role's boot screen |
| ![ANGLE, USB-C BOTTOM](img/c6bottom-angle.png) | +12.4°, linked |
| ![CALIBRATE, USB-C BOTTOM](img/c6bottom-cal-step.png) | step 3, USB-C UP |
| ![An edge step, USB-C BOTTOM](img/c6bottom-cal-edge.png) | step 5 taken: LEFT EDGE UP, the edge at the left of the picture; next RIGHT EDGE UP |
| ![CALIBRATE's result, USB-C BOTTOM](img/c6bottom-cal-result.png) | \|g\| of each face, ACCEPTED, SAVED |

`python3 tools/render_rnode.py --board c6147b` writes them into
`docs/img/c6bottom-*.png` and `docs/img/de/`.

## Touch

A tap acts when the finger lifts on the target it went down on; a move of
more than 12px (1.2mm) is no tap and moves nothing: no swipe, no scrolling
by drag. The AXS5106L is read every 20ms at 0x63: register 0x01
written, a stop, 6 bytes read; its x runs right to left on the frame and
is mirrored (`axs5106_map()`). Every touch counts as activity for the
latch's dimming and AUTO OFF; while a power popup stands only its OFF and
KEEP ON count.

SETUP opens only from the boot screen's SETUP button, upright or turned,
for the whole 10s and with or without a panel linked
([Boot screen](Nodes-round.md#boot-screen)). The ANGLE home shows ZERO
always, dim while a panel is linked; it has no SETUP button and no hidden
button: no hold and no tap on the glass shows anything. A power popup or
the update screen over the home takes its own touches, and its first tap
reaches OFF or KEEP ON. A panel that links does not leave an open SETUP.

The display task runs every 20ms. A new page, or a page whose items
moved, came or went (a new hinge band adds or drops a line), is drawn and
sent whole: 110,080 bytes on the SPI (serial peripheral interface) bus at
40MHz (5MB/s), about 22ms. Otherwise only the boxes whose content changed
go, each drawn whole first. The ANGLE home's readings change with every
angle frame, 50 times a second: upright the two cards and the hinge line,
its q new with every frame in the STEEP band, 53,584 bytes at most,
10.7ms on the bus; turned 50,832 bytes, 10.2ms. A pressed look that
changes in the same 20ms as the readings goes alone, the readings 20ms
later, so no 20ms sends both. The hinge band holds 0.01g past its
threshold ([The round node's screens](Nodes-round.md)).

## Building and flashing

```bash
cd firmware/node
idf.py -B build-c6147 -D SDKCONFIG=build-c6147/sdkconfig \
  -D SDKCONFIG_DEFAULTS="sdkconfig.defaults;sdkconfig.c6147" build
idf.py -B build-c6147 merge-bin -o rcbench-node-c6147-merged.bin
python -m esptool --chip esp32c6 -b 460800 write-flash 0x0 \
  build-c6147/rcbench-node-c6147-merged.bin
```

The merged image (bootloader, partition table, application) goes to 0x0
over the board's USB-C socket; the application alone
(`rcbench-node.bin`, 1.04MB of the 1.5MB slot) goes to 0x20000 or over
Bluetooth LE. The console is the USB-C socket's USB Serial/JTAG at any
baud rate: `role ang`, `role pwr`, `ang`, `power`, `status`.

A board without rcbench firmware enters the ROM's download mode with BOOT
(GPIO9) held while the cable goes in. The RST key restarts a running board.
A release carries the merged image `rcbench-node-c6147-merged-<version>.bin`
with its `.sig` file, and the [web flasher](../flasher/README.md) lists it
as the C6-1.47 node; it writes the image at 0x0.

## Current limitations

- The touch's orientation against the glass, the
  landscape turns' directions (read off the controller's MADCTL rules), the
  colours, the IMU axis map against the board's silkscreen, the cell's
  reading and the time of a full frame have not run on hardware.
- The schematic marks U3 (QMI8658) "NC"; the vendor's README and
  documentation list it as fitted. A board without it reads `NO SENSOR` in
  the ANGLE role; I2C SCAN in the POWER role shows whether 0x6B answers.
- The TF card is not read.
- The current in deep sleep is not measured; LED2 alone draws about
  0.8mA from the cell (arithmetic).
- The sleep has no wake source but the RST key.
