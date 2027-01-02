# The 1.69 node

<sub>**English** · [Deutsch](Nodes-ws169-de.md)</sub>

![Computer picture: the rectangular node in its case with the clip](../hardware/mechanical/renders/casing/lcd169_case_assembled.png)

This is the rectangular version of the angle node: you clip it onto a control surface
and read the angle. How to connect and use it: [The angle node](Nodes-angle.md). This
page says what holds for the rectangular version alone.

- **Switch on:** Hold PWR until the screen lights up.
- **Screen dark or lit:** Press PWR briefly.
- **Switch off:** Hold PWR for 5s, let go and tap OFF.
- **Charge:** Plug in a USB-C cable. The battery stays in the node.
- **Plug the battery in for the first time:** The red wire must be on the side with
  the print +. The board has no protection against the wrong way round
  ([Check the polarity](AmazonParts.md#check-the-polarity-of-the-battery)).

As an extra the same node measures voltage and current of a motor too, with a measuring
board: [The power node](Nodes.md#the-power-node).

## Details

The 1.69 node is the node image on the Waveshare
ESP32-S3-Touch-LCD-1.69: an ESP32-S3R8 (8MB PSRAM in the package, 16MB
flash) with a 1.69" IPS display of 240 × 280 pixels with rounded corners
on an ST7789V2, a CST816 touch controller, a QMI8658 IMU (inertial
measurement unit), a buzzer and a one-cell LiPo charger behind a power
latch. INFO's board byte reads 5, the update kind 8, the release image
`rcbench-node-ws169-<version>.bin`. Its role is ANGLE (the default) or
POWER, chosen in its own SETUP or with the console's `role ang` /
`role pwr`; a change restarts the node. In the ANGLE role it reads a
control surface's deflection from its QMI8658 and sends it to the panel as
the [angle node](Nodes-angle.md). In the POWER role it reads an INA228 on
the pads SDA and SCL and serves the panel as the power node does
([The sensor nodes](Nodes.md)).

The cell of the printed case, type 702030 (380mAh), stays in the node and
charges over the USB-C socket ([The charger](#the-charger)). The board has no
protection against reversed polarity. Before you plug the cell in for the first
time, hold its plug in front of the socket BAT: the red wire must be on the side
with the print + ([Check the
polarity](AmazonParts.md#check-the-polarity-of-the-battery)).

The node runs the round node's screens ([The round node's
screens](Nodes-round.md)) on a rectangle, with the same settings, CALIBRATE
steps, power popups and power logic. This page holds what differs.

| Part | Where |
| --- | --- |
| the board's pins and facts | `firmware/nodecore/include/nc_board_ws169.h` |
| the board's bring-up: the latch, the buzzer, the I2C bus, the display, the frame | `firmware/node/main/board/node_ws169.c` |
| the ST7789V2 driver | `firmware/nodecore/lcd/st7789.c` |
| the screens' parts on the 280 × 240 frame, under the host suite | `shared/dial/nui_frame.c`, `nui_draw.c`, `nui_build.c` |
| the screens' state and pages (shared with the 1.85) | `firmware/node/main/screen/node_bui*.c`, `node_rdisp.c` |
| the key, dimming, AUTO OFF, the cutoff, the off (shared with the 1.85) | `firmware/node/main/board/node_latch.c` |
| the committed screens | `tools/render_rnode.py --board ws169`, `docs/img/ws169-*.png` |

## The charger

The board's charger is an ETA6098. It charges the cell over the USB-C
socket. The cell of the printed case, type 702030 (380mAh), stays in the
node. No pin sets the current, so no firmware changes it.

| Source | Current |
| --- | --- |
| measured on one board, at its USB input | 84mA without a cell, 320mA with a cell of 250mAh |
| measured on one board, cell at 4.062V, at its USB input | 324mA at 4.924V |
| calculated from the 324mA, into the cell | 0.26A, 0.29A at most: the board itself is assumed to take the 84mA measured without a cell; 0.26A assumes a charger efficiency of 90%, 0.29A no losses |
| estimated on three boards, into the cell | 350mA at most, 0.92C for a cell of 380mAh. The cell's voltage for this estimate is not known; near 4.2V the charger lowers the current by itself |

The schematic V2.1 states 2A, set by the resistor R25, 82kΩ. The board does
not carry that: its inductor, 2.5 x 2.2 x 1.0mm, is too small for 2A
sustained. The board has no pin that tells of USB or of the charger's
status.

The ETA6098 fixes two currents, which R25 does not change:

| Phase | Current | For a cell of 380mAh |
| --- | --- | --- |
| precharge, cell under 2.9V | 200mA | 0.53C |
| end of the charge at 4.2V | 130mA | 0.34C |

SETUP > BATTERY shows the cell's voltage in mV, a new mean
every 200ms, with and without USB alike. A mean holds about 10 readings of
16 samples each. Under the card the page reads `CHARGE OVER USB-C`. The page stays open; SETUP's other
pages close after 60s without a touch. DIM AFTER and AUTO OFF count on.

| Part of the error | At 4.2V |
| --- | --- |
| the ADC (analog-to-digital converter) after its calibration, 6dB: ±10mV at the pin (Espressif, hardware design guidelines of the chip), times 3 for the divider | ±30mV |
| the divider R3 200kΩ over R7 100kΩ with 1% parts (the schematic states no tolerance) | ±56mV |
| both, at the worst | ±86mV |

Most of it is a fixed offset: one comparison with a meter at the cell takes
it out. The voltage alone gives no charge current. It tells the charger's
phase: the set current up to about 4200mV, then a falling current.

The page does not show a flat cell charge. Under 3.30V in three readings in
a row, one a second, the low-cell cutoff takes the node off, with USB
connected too: `BATTERY EMPTY` for 2s, then on USB `ON USB`, and the screen
goes dark after 5s. A press of PWR restarts the node; a cell still under
3.30V ends it the same way after about 3s. The charger's precharge, under
2900mV, is therefore never on the page.

## Pins

From Waveshare's schematic (ESP32-S3-Touch-LCD-1.69 V2.1) and Waveshare's
[documentation](https://docs.waveshare.com/ESP32-S3-Touch-LCD-1.69).
`test_nc_board_ws169` holds the node's table to these values.

| GPIO | Net | Use in the node |
| --- | --- | --- |
| 0 | BOOT | the download strap at reset; the update's accept key while the node runs |
| 1 | BAT_ADC | the cell through R3 200kΩ over R7 100kΩ: pin = cell / 3, ADC1 channel 0 at 6dB |
| 2, 3, 17, 18 | pads | not used |
| 4 | LCD_DC | ST7789V2 data/command |
| 5 | LCD_CS | ST7789V2 chip select |
| 6 | LCD_SCL | the display's SPI clock, 40MHz |
| 7 | LCD_SDA | the display's SPI data |
| 8 | LCD_RST | ST7789V2 reset, low active |
| 10 | ESP32_SCL | I2C clock, pad SCL; R1 2.2kΩ to 3V3 |
| 11 | ESP32_SDA | I2C data, pad SDA; R2 2.2kΩ to 3V3 |
| 13 | TP_RST | CST816 reset, low active |
| 14 | TP_INT | CST816 interrupt; not used |
| 15 | LCD_BL | the backlight, high lights it, PWM dims it |
| 19, 20 | USB_N, USB_P | the USB-C socket: the console (USB Serial/JTAG) |
| 38 | IMU_INT1 | QMI8658 INT1; not used |
| 39 | RTC_INT | PCF85063 INT; not used |
| 40 | SYS_OUT | the PWR key, low while pressed |
| 41 | SYS_EN | high keeps the board on after the PWR key is let go |
| 42 | BUZZER | held low: the node makes no sound |
| 43 | TX pad | not used |
| 44 | RX pad | the LED strip's data in the POWER role |

The pads read, in their order on the board, 18, 17, 3, 2, SCL, SDA, TX, RX,
3V3, G, 5V. Boards before V2 wire SYS_EN to IO35, SYS_OUT to IO36 and the
buzzer to IO33: there the image does not hold the power, and the board goes
dark when the PWR key is let go.

### The INA228 in the POWER role

| INA228 module | Pad |
| --- | --- |
| SDA | SDA (IO11) |
| SCL | SCL (IO10) |
| GND | G |
| 3V3 | 3V3 (a module with a 3.3V supply) |

The INA228 and the TMP1075s share the bus with the CST816 (0x15), the
QMI8658 (0x6B) and the PCF85063 (0x51) at 400kHz. The board pulls SDA and
SCL to 3V3 with 2.2kΩ. A module that needs 4 to 9V, as the MATEK
I2C-INA-BM, needs a supply of its own. What the pad 5V carries
on USB and on the cell is not measured.

The board in use is set once at SETUP > SENSOR > BOARD, MATEK or XT90, or at
Board on the panel ([The INA228](Nodes.md#the-ina228)).

## Power

| Key | Does |
| --- | --- |
| PWR, held until the screen lights | switches the node on; the node raises IO41 first in its start, and the board stays on |
| PWR, released before 1s | backlight off or on |
| PWR, held 5s, released | asks OFF / KEEP ON |
| PWR, held 10s | unbinds the linked panel |
| RST | restarts the chip |

The off lowers IO41: on the cell the board goes dark. With USB connected
the board runs from USB whatever IO41 is, and the node shows `ON USB`,
`UNPLUG IT TO SWITCH OFF`. AUTO OFF, the panel's OFF and the low-cell cutoff
(under 3.30V three readings in a row) take the same way
([The power popups](Nodes-round.md#the-power-popups)).

## IMU axes

The QMI8658 (U7) sits on the back. Its silkscreen, the back seen with USB-C
at the bottom: X to the right, Y away from USB-C, Z out of the back. The
node turns every sample into the 1.85's node frame before the calibration
and the angles:

| Node axis | Direction on the board | Chip axis |
| --- | --- | --- |
| X | from the board's middle away from USB-C | +Y |
| Y | the right edge, seen from the screen with USB-C at the bottom | -X |
| Z | out of the back, away from the screen | +Z |

The map is a 90° turn about Z, determinant +1 (`NC_IMU_AXIS_*` in the board
header). The clip holds the node as the 1.85's does: its loop at the right
edge, the hinge along node X. The sign of both angles is +1
(`NC_ANG_SIGN`): with the screen up, NODE AXIS X reads positive when the
right edge goes down, NODE AXIS Y when the USB-C edge goes down.
CALIBRATE's 6 steps keep the 1.85's names and order.

## Screens

The picture lies in landscape, 280 × 240 pixels, upright with USB-C at the
bottom, as the case and the clip hold the board. The glass has 8.58px/mm;
every button, row, tile and key is 62px (7.2mm) or more in both directions.
The corners are rounded with a radius of about 46px, read off Waveshare's
drawing; every text and target lies inside the outline 3px in from the edge
(`test_node_bui`, English and German).

The strip holds up to 3 buttons, BACK first. The hub shows 3 tiles a row.
SHUNT, VOLTAGE FACTOR (0.010 a press) and LENGTH have `-` and `+`; NAME has `<` and `>` for the cursor and
`-` and `+` for the character under it. A held key acts on the press,
again after 500ms and then every 150ms. BACK keeps the value before.
SETUP opens from the boot screen's button only, for 10s after the start
([Boot screen](Nodes-round.md#boot-screen)).

| Screen | Shows |
| --- | --- |
| ![The boot screen](img/ws169-boot.png) | 3s after the start: the wordmark, role, name, FIRMWARE, JuWi made, the bar and SETUP |
| ![The boot screen, linked](img/ws169-boot-linked.png) | a panel linked within the 10s: SETUP stays |
| ![ANGLE, linked](img/ws169-angle.png) | +12.4° with LENGTH 60mm from the panel |
| ![ANGLE without a link](img/ws169-angle-local.png) | -23.0°, the bar left of the middle |
| ![A steep hinge](img/ws169-angle-steep.png) | about Y, q 0.62g, not calibrated |
| ![A hinge too steep](img/ws169-angle-too-steep.png) | q 0.31g: the card dimmed |
| ![No LENGTH](img/ws169-angle-no-length.png) | no LENGTH on either end |
| ![The axis cannot be read](img/ws169-angle-axis.png) | the stored NODE AXIS cannot be read: the title ends in `?` |
| ![ZERO SET](img/ws169-zero-set.png) | the 2s after a ZERO |
| ![ZERO refused](img/ws169-zero-panel.png) | ZERO tapped while linked |
| ![REMOTE CALIBRATION](img/ws169-angle-remote.png) | a central runs CALIBRATE |
| ![WARMING UP](img/ws169-angle-warming.png) | after power-up: the temperature rises 0.4°C/min |
| ![ZERO refused while warming](img/ws169-zero-warming.png) | ZERO tapped while the node warms up |
| ![BATTERY LOW](img/ws169-battery-low.png) | the cell at 3.48V |
| ![The POWER home](img/ws169-meter.png) | the POWER role's cards, linked |
| ![No sensor](img/ws169-no-sensor.png) | no window from the INA228: dashes, `NO SENSOR` |
| ![Not readable](img/ws169-not-readable.png) | the stored shunt cannot be read: dashes |
| ![Not readable, SETUP](img/ws169-setup-not-readable.png) | SENSOR while the stored address and shunt cannot be read |
| ![MAX/MIN](img/ws169-extremes.png) | the highest and lowest; BACK and RESET |
| ![The ANGLE hub](img/ws169-setup-angle-hub.png) | the ANGLE role's hub |
| ![The hub](img/ws169-setup-hub.png) | the POWER role's hub |
| ![The hub with a change](img/ws169-setup-hub-dirty.png) | SAVE in force |
| ![BATTERY](img/ws169-setup-battery.png) | the cell in mV, and the line CHARGE OVER USB-C |
| ![NODE](img/ws169-setup-node.png) | ROLE and NAME |
| ![ROLE](img/ws169-setup-role.png) | ROLE's popup list |
| ![NAME](img/ws169-setup-name.png) | NAME: `F5B-` with the cursor past its end |
| ![MOUNT](img/ws169-setup-mount.png) | NODE AXIS and LENGTH; ARC SCALE on the page PAGE 2 shows |
| ![NODE AXIS](img/ws169-setup-axis.png) | NODE AXIS's popup list |
| ![LENGTH](img/ws169-setup-length.png) | LENGTH's `-` and `+` at 55mm |
| ![ARC SCALE](img/ws169-setup-arc.png) | ARC SCALE's popup list on 45° |
| ![SCREEN](img/ws169-setup-screen.png) | DIM AFTER and AUTO OFF |
| ![DIM AFTER](img/ws169-setup-dim.png) | DIM AFTER's popup list |
| ![SENSOR](img/ws169-setup-sensor.png) | BOARD and INA228 ADDRESS; SHUNT, VOLTAGE FACTOR, CURRENT DIRECTION and INA228 RANGE on the pages PAGE n shows |
| ![BOARD](img/ws169-setup-board.png) | BOARD's popup list on XT90; OWN VALUES on the page PAGE 2 shows |
| ![INA228 ADDRESS](img/ws169-setup-addr.png) | INA228 ADDRESS's popup list on 0x45 |
| ![SHUNT](img/ws169-setup-shunt.png) | SHUNT's `-` and `+` at 125µΩ |
| ![VOLTAGE FACTOR](img/ws169-setup-factor.png) | VOLTAGE FACTOR's `-` and `+` at 4.030 |
| ![INA228 RANGE](img/ws169-setup-range.png) | INA228 RANGE's popup list |
| ![LIGHT](img/ws169-setup-light.png) | LIGHT |
| ![LIGHT's values](img/ws169-setup-light-pick.png) | LIGHT's popup list |
| ![I2C SCAN](img/ws169-setup-scan.png) | I2C SCAN: the board's parts and the INA228 by name |
| ![UNSAVED CHANGES](img/ws169-setup-leave.png) | two changes: STAY, DISCARD, SAVE |
| ![CALIBRATE](img/ws169-cal-step.png) | step 3, USB-C UP, held still 1.2s of 2s |
| ![CALIBRATE begun again](img/ws169-cal-moved.png) | step 3 begun again: `MOVED 11mg` |
| ![A step while warming up](img/ws169-cal-warming.png) | step 3 while the node warms up |
| ![A step taken](img/ws169-cal-taken.png) | the face taken, the next face, NEXT |
| ![An edge step](img/ws169-cal-edge.png) | step 5 taken: LEFT EDGE UP |
| ![CALIBRATE's result](img/ws169-cal-result.png) | \|g\| of each face, ACCEPTED, SAVED |
| ![Refused](img/ws169-cal-refused.png) | REFUSED: AGAIN or DONE |
| ![The switch-off's warning](img/ws169-off-warn.png) | the PWR key held 5s |
| ![SWITCH OFF?](img/ws169-off-ask.png) | released from 5s: KEEP ON framed |
| ![ON USB](img/ws169-on-usb.png) | OFF with USB connected |
| ![SWITCHING OFF](img/ws169-switching-off.png) | the off on the cell |
| ![BATTERY EMPTY](img/ws169-battery-empty.png) | under 3.30V three readings in a row, on USB too; the last line reads CHARGE OVER USB-C |
| ![The update](img/ws169-update-ask.png) | a firmware update: BOOT held 1s accepts |
| ![The update under way](img/ws169-update-send.png) | the transfer at 42% |

`python3 tools/render_rnode.py --board ws169` writes every screen into
`docs/img/ws169-*.png` and `docs/img/de/`; `--check` compares them with the
render.

The ST7789V2 addresses 320 rows; the glass shows 280 of them from row 20.
In landscape the rows are the frame's columns (`NC_LCD_COL0`), and the
memory access control 0x60 exchanges rows and columns and reverses the
columns. The touch's points turn with the picture. The frame, 134,400
bytes, lies in PSRAM and takes 27ms on the wire at 5MB/s (arithmetic). A new
angle frame redraws 61,796 bytes at most, 12.4ms, inside the 20ms between
two frames (`test_node_bui_redraw`).

## Building and flashing

```bash
cd firmware/node
idf.py -B build-ws169 -D SDKCONFIG=build-ws169/sdkconfig \
  -D IDF_TARGET=esp32s3 \
  -D SDKCONFIG_DEFAULTS="sdkconfig.defaults;sdkconfig.ws169" build
idf.py -B build-ws169 merge-bin -o rcbench-node-ws169-merged.bin
python -m esptool --chip esp32s3 -b 460800 write-flash 0x0 \
  build-ws169/rcbench-node-ws169-merged.bin
```

The cell stays on the board ([The charger](#the-charger)). The merged image
goes to 0x0 over the USB-C socket. To put a board without rcbench
firmware into the ROM's download mode, plug the cable in fully, hold BOOT,
press and release RST, release BOOT. A release carries
`rcbench-node-ws169-merged-<version>.bin` for USB, which the
[web flasher](../flasher/README.md) lists as the 1.69 node, and
`rcbench-node-ws169-<version>.bin` for the update over Bluetooth LE, each
with its `.sig` file.

## Current limitations

- SETUP > BATTERY does not show a cell under 3.30V: the cutoff switches the
  node off, with USB connected too.
- The picture's and the touch's direction, the corner radius and the IMU's
  axes are read off Waveshare's schematic and pictures; the directions, the
  colours, the cell's reading and the time of a frame are not measured on a
  board.
- Boards before V2 do not hold their power with this image.
- The PCF85063 RTC (real-time clock) is not read.
- The buzzer has no use.
