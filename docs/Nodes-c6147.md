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

The node runs the round GUI's faces (`firmware/node/main/node_rface.c`),
read as touch zones, with the round node's settings, CALIBRATE's six
faces and power logic ([The round node's screens](Nodes-round.md)); this
page holds what differs: the board's pins, its power, the faces drawn for
the rectangle, its touch zones, and how to build and flash it.

| Part | Where |
| --- | --- |
| the board's pins and facts | `firmware/nodecore/include/nc_board_c6147.h` |
| the board's bring-up: the I2C bus, the resets, the display, the frame | `firmware/node/main/node_c6147.c` |
| the JD9853 driver and its set-up bytes | `firmware/nodecore/lcd/jd9853.c`, `jd9853_init.h` |
| the AXS5106L's point, under the host suite | `shared/touch/axs5106.c` |
| the faces at 172 × 320, under the host suite | `shared/dial/dkr_draw.c` |
| the rounded rectangle's path and stroke, under the host suite | `shared/gfx/gfx_rrect.c` |
| the faces' state, scenes and touch zones (shared with the 1.85) | `firmware/node/main/node_rface.c`, `node_aface.c`, `node_rdisp.c` |
| the key, dimming, AUTO OFF, the cutoff, the off (shared with the 1.85) | `firmware/node/main/node_ws185_pwr.c` |
| the committed faces | `tools/render_rnode.py --board c6147`, `docs/img/c6node-*.png` |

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
faces see it ([The round node's screens](Nodes-round.md)):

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
toward the leading edge: the face uses NODE AXIS Y. With ZERO taken at
neutral, the trailing edge going down reads positive on NODE AXIS Y, as
on the 1.85. NODE AXIS X reads positive when the node's -Y edge goes
down: the right edge, seen from the screen with USB-C at the top. The
board header's `NC_ANG_SIGN` (-1; the 1.85's is +1) negates both angles
after the maths and before ZERO, STREAM and the face; the calibration
stays in the node frame. `test_node_ang_policy` holds both boards' signs
from 5° to 40°.

CALIBRATE's steps on this board: SCREEN UP, SCREEN DOWN, USB-C UP, USB-C
DOWN, RIGHT EDGE UP (node +Y down), LEFT EDGE UP (node +Y up). The edges
are named as the screen reads, USB-C at the top; the 1.85, read with
USB-C at the bottom, names the same two steps LEFT EDGE UP and RIGHT EDGE
UP (`NC_CAL_EDGE_SWAP` in the board header). Turned to landscape, the
two steps name the top and the bottom edge ([Orientation](#orientation)).
The console's
`ang cal face 3` reads `right edge up (+Y down)`, `ang cal face 2`
`left edge up (+Y up)`.

The calibration's NVS record carries version 2: offsets and scales in the
node frame. A version 1 record holds them in the chip's axes. This board
does not apply one: the ANGLE face shows `NOT CALIBRATED` and the frames
carry UNCAL until CALIBRATE runs again. The 1.85, whose chip axes are the
node frame, applies version 1 records as before.

## Faces

The faces are the round node's scenes drawn for the rectangle by
`dkr_render_scene()`: the title tag, the pill with the link bars and the
battery, the body, the hints, and up to six rings. Every ring follows the
display's outline, a rounded rectangle with the panel's corner radius
(R5.75mm on the 17.75mm of the 172 columns, 56px), where the round face's
follows a circle. A ring's share runs from the top center clockwise along
the path; the angle ring maps the deflection the same way, half the path
per side: ARC SCALE reaches the bottom center. A hold's ring fills along
the next path inside. The text area lies 2px inside the innermost ring a
face uses: 160px wide on the ANGLE face, 132px with six rings. A text
block with free rows about it wraps onto up to 3 lines; a line that fits
in no other font stands in 6x12. Every string lies inside the text area
and inside its cell, none over another (`test_node_rface`,
`test_node_aface`, English and German).

| Face | Shows |
| --- | --- |
| ![ANGLE, linked](img/c6node-angle.png) | +12.4° with LENGTH 60mm from the panel: the ring clockwise down the right side |
| ![ANGLE without a link](img/c6node-angle-local.png) | -23.0°, the ring anticlockwise down the left side |
| ![A steep hinge](img/c6node-angle-steep.png) | about Y, q 0.62g, not calibrated |
| ![A hinge too steep](img/c6node-angle-too-steep.png) | q 0.31g: the number dimmed, the ring red |
| ![No LENGTH](img/c6node-angle-no-length.png) | no LENGTH on either end |
| ![ZERO held](img/c6node-zero-hold.png) | the middle held 600ms: the second ring at 0.6 of its path |
| ![ZERO SET](img/c6node-zero-set.png) | the 2s after a ZERO |
| ![ZERO refused](img/c6node-zero-panel.png) | a hold while linked |
| ![CALIBRATE](img/c6node-cal-step.png) | step 3, USB-C UP, held still 1.2s of 2s, 6 rim ticks |
| ![CALIBRATE's result](img/c6node-cal-result.png) | \|g\| of each face, ACCEPTED, SAVED |
| ![The ANGLE SETUP](img/c6node-angle-setup.png) | the list on LENGTH |
| ![ORIENTATION](img/c6node-angle-turn.png) | ORIENTATION's choice on USB-C LEFT |
| ![Step 5](img/c6node-cal-edge.png) | step 5: RIGHT EDGE UP |
| ![The boot face](img/c6node-boot.png) | 10s after the start, the time left as a ring |
| ![METER](img/c6node-meter.png) | the POWER role's six readings and six rings |
| ![The switch-off's warning](img/c6node-off-warn.png) | the BOOT key held 5s |
| ![The update](img/c6node-update-ask.png) | a firmware update: the BOOT key held 1s accepts |
| ![A step taken](img/c6node-cal-taken.png) | the face taken: its \|g\| and the next face |
| ![LENGTH](img/c6node-angle-length.png) | LENGTH at 55mm, 60mm before |
| ![BATTERY LOW](img/c6node-battery-low.png) | the cell at 3.48V |
| ![METER without a sensor](img/c6node-no-sensor.png) | no window from the INA228: dashes, `NO SENSOR`, on USB |
| ![EXTREMES](img/c6node-extremes.png) | the highest and lowest; the labels in 6x12 |
| ![SETUP's list](img/c6node-setup-list.png) | the POWER role's list on SHUNT |
| ![ROLE](img/c6node-setup-role.png) | ROLE's choice |
| ![INA228 ADDRESS](img/c6node-setup-addr.png) | INA228 ADDRESS's choice on 0x45 |
| ![SHUNT](img/c6node-setup-shunt.png) | SHUNT at 125µΩ |
| ![NAME](img/c6node-setup-name.png) | NAME 4 characters into `F5B-PACK` |
| ![I2C SCAN](img/c6node-setup-scan.png) | I2C SCAN with an INA228 and a TMP1075 on the header: the board's AXS5106L and QMI8658 by name |
| ![OFF or KEEP ON](img/c6node-off-ask.png) | released from 5s: the focused choice in brackets |
| ![BATTERY EMPTY](img/c6node-battery-empty.png) | under 3.30V three readings in a row: 2s, then deep sleep |

`python3 tools/render_rnode.py --board c6147` writes every face into
`docs/img/c6node-*.png` and `docs/img/de/`; `--check` compares them with
the render.

## Orientation

ORIENTATION in the ANGLE role's SETUP turns the screen: PORTRAIT (172 x
320, USB-C at the top, the default), USB-C LEFT or USB-C RIGHT (320 x
172, the board turned 90° so its USB-C end points left or right). Either
wing side then reads the face upright. The row stands between DIM AFTER
and CALIBRATE; only this board offers it. SAVE stores it in NVS
namespace "node", key "turn" (1 byte: 0, 1 or 2); a stored value out of
range reads as PORTRAIT. The screen turns on SAVE and at every start. The
POWER role draws in portrait whatever is stored.

The turn is the display's only: NODE AXIS, the IMU's axis map, the sign
and the calibration stay as they are. The JD9853's memory access control
(MADCTL) turns the picture: 0x00 in portrait, 0x60 (row and column
exchanged, columns reversed) for USB-C LEFT, 0xA0 (exchanged, rows
reversed) for USB-C RIGHT (`NC_LCD_MADCTL_*` in the board header). The
controller's 240 columns hold the 172 visible ones from column 34; in
landscape they are the frame's rows, and the 34 goes to the row window.
The touch's points turn with the picture (`dkr_turn_point()`), and the
touch zones are thirds of the 320px width: x under 106 a detent
anticlockwise, x over 214 a detent clockwise.

CALIBRATE names the steps by the screen as it reads. Turned, the long
edges are the top and the bottom one: step 5 (node +Y down) reads TOP
EDGE UP with USB-C at the left and BOTTOM EDGE UP with USB-C at the
right, step 6 the other. Each step asks for the same pose of the board
in every orientation.

The landscape faces: one top row with the title tag at the left and the
link bars, the pill and the battery at the right; the body centered on
the left 212 columns; the two hints in a column at the right behind a
1px line. The ANGLE face puts DEFLECTION and the angle at the left, the
hinge's lines in the right column, TRAILING EDGE with the travel at the
bottom left and the second hint at the bottom right. Its ring is a bar
along the top edge from a mark at the middle, to the right for a
positive angle and to the left for a negative one; ARC SCALE fills the
straight edge's half, 104px. Every string lies inside the outline and
none over another (`test_node_aface`, English and German, both turns).

| Face | Shows |
| --- | --- |
| ![ANGLE, landscape](img/c6land-angle.png) | +12.4°, linked: the bar right of the middle |
| ![ANGLE without a link, landscape](img/c6land-angle-local.png) | -23.0°: the bar left of the middle |
| ![A steep hinge, landscape](img/c6land-angle-steep.png) | about Y, q 0.62g, not calibrated |
| ![A hinge too steep, landscape](img/c6land-angle-too-steep.png) | q 0.31g: the number dimmed, the bar red |
| ![No LENGTH, landscape](img/c6land-angle-no-length.png) | no LENGTH on either end |
| ![ZERO held, landscape](img/c6land-zero-hold.png) | the middle held 600ms: the ring along the outline |
| ![ZERO SET, landscape](img/c6land-zero-set.png) | the 2s after a ZERO |
| ![ZERO refused, landscape](img/c6land-zero-panel.png) | a hold while linked |
| ![BATTERY LOW, landscape](img/c6land-battery-low.png) | the cell at 3.48V |
| ![The boot face, landscape](img/c6land-angle-boot.png) | the ANGLE role 3s after the start |
| ![The ANGLE SETUP, landscape](img/c6land-angle-setup.png) | the list on LENGTH |
| ![ORIENTATION, landscape](img/c6land-angle-turn.png) | ORIENTATION's choice on USB-C LEFT |
| ![LENGTH, landscape](img/c6land-angle-length.png) | LENGTH at 55mm, 60mm before |
| ![CALIBRATE, landscape](img/c6land-cal-step.png) | step 3, USB-C UP, held still 1.2s of 2s |
| ![A step taken, landscape](img/c6land-cal-taken.png) | the face taken: its \|g\| and the next face |
| ![Step 5, landscape](img/c6land-cal-edge.png) | step 5 with USB-C at the left: TOP EDGE UP |
| ![CALIBRATE's result, landscape](img/c6land-cal-result.png) | \|g\| of each face, ACCEPTED, SAVED |
| ![The update, landscape](img/c6land-update-ask.png) | a firmware update offered |
| ![The switch-off's warning, landscape](img/c6land-off-warn.png) | the BOOT key held 5s |
| ![OFF or KEEP ON, landscape](img/c6land-off-ask.png) | released from 5s |
| ![BATTERY EMPTY, landscape](img/c6land-battery-empty.png) | under 3.30V: 2s, then deep sleep |

`python3 tools/render_rnode.py --board c6147l` writes the landscape faces,
USB-C at the left, into `docs/img/c6land-*.png` and `docs/img/de/`. USB-C
RIGHT shows the same frame; the display turns it the other way.

## Touch zones

The glass is cut in three columns of the 172px width: the left third (x
under 57) is a detent anticlockwise, the right third (x over 115) a detent
clockwise, the middle a PRESS on release, held 1,000ms a HOLD. A side held
500ms repeats a detent every 150ms; a touch that moves more than 30px
gives nothing. A detent moves a list's focus or a value, a PRESS opens or
takes, a HOLD goes back; on the ANGLE face a HOLD is ZERO. The AXS5106L is read every
20ms at 0x63: register 0x01 written, a stop, 6 bytes read; its x runs
right to left on the frame and is mirrored (`axs5106_map()`).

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

- The faces, the touch zones and their orientation against the glass, the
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
