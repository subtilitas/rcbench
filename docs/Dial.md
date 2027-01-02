# The M5Stack Dial

<sub>**English** · [Deutsch](Dial-de.md)</sub>

The M5Stack Dial v1.1 is a round knob with a 240 x 240 pixel display. In
rcbench it is a wireless knob for the panel over Bluetooth LE (Low Energy,
BLE). Its display shows what the knob acts on. This page covers its
firmware (`firmware/dial`) and the protocol between it and the panel
(`protocols/dialknob`).

What exists: the protocol module with its host tests; the Dial's
firmware: the power latch, the encoder, the buttons, the touch glass, the
click per detent, the faces on the display, the BLE peripheral with its
bound panel, and the USB console; and the panel's side: SETUP > WIRELESS >
DIAL, the scan and the bind, the link with its loss rule, the turn on
MOTOR & ESC and SERVO LIVE, the screen button, the navigation of the
panel's menus and lists with SET of a value, and the stream of the panel's
screen to the Dial ([The panel](#the-panel)); and the firmware update over
BLE from SETUP > UPDATES > SINGLE UPDATES ([Update over Bluetooth
LE](#update-over-bluetooth-le)). The Dial moves nothing on the
programmers' screens (KST, Hitec, ESC), and there is no pairing.

The same firmware builds for a second board, the Guition JC3636K518C knob
([The Guition K518](#the-guition-k518)). Where a section names no board, it
holds for both.

M5Stack, Dial and Stamp-S3A are names of their owner and its products,
Guition and JC3636K518C are names of their owner and its product, and
Bluetooth is a trademark of its owner. rcbench is independent: it is not
affiliated with, endorsed by or sponsored by them. The names say which
device the panel talks to.
[Legal notice and disclaimer](../README.md#legal-notice-and-disclaimer) holds
the project's notice.

## The M5Stack Dial's parts

| Part | What it is | Pins |
| --- | --- | --- |
| Module | the Dial's Stamp-S3A: ESP32-S3FN8, 8MB flash in the package, no PSRAM (pseudo-static RAM) | |
| Display | GC9A01, 1.28 inch, 240 x 240, SPI (serial peripheral interface) at 40MHz | DC GPIO4, MOSI GPIO5, SCLK GPIO6, CS GPIO7, reset GPIO8, backlight GPIO9 |
| Touch | FT3267 at I2C address 0x38, 400kHz, polled every 20ms | SDA GPIO11, SCL GPIO12, interrupt GPIO14 (not used) |
| Encoder | 16 detents a turn, 4 quadrature counts a detent, on PCNT (the pulse counter) | A GPIO41, B GPIO40 |
| Screen button | under the glass, polled every 5ms, debounced 20ms | GPIO42 |
| Stamp button | the module's button; held at reset, ROM download mode | GPIO0 |
| Buzzer | a 3ms click at 4,000Hz per detent | GPIO3 |
| Power latch | high keeps the Dial on after WAKE is let go | GPIO46 |
| Test mark | 1ms high per injected detent, test build only | GPIO1 (PORT.B G1) |
| Battery | a single LiPo cell of 1,000mAh or less on the MX1.25 socket, charged on the board | the reading pin is unknown |

The pins and facts of the table are `firmware/nodecore/include/nc_board_m5dial.h`.
The firmware reaches the parts through the node core
([The node core](Nodes-core.md)):

| Part | Node core call | Source |
| --- | --- | --- |
| Display | `nc_lcd` with the GC9A01 driver | `firmware/nodecore/lcd/nc_lcd.c`, `gc9a01.c`, through `firmware/dial/main/dial_lcd.c` |
| Touch | `nc_touch_add()`, `nc_touch_read()` with the FT5x06 decoder | `firmware/nodecore/touch/nc_touch.c`, `shared/touch/ft5x06.c`, through `firmware/dial/main/dial_touch.c` |
| Power latch | `nc_power_hold()`, `nc_power_release()` | `firmware/nodecore/power/nc_power.c`, through `firmware/dial/main/dial_power.c` |
| Bound panel | NVS namespace `dial`, key `panel`, 7 bytes, through `nc_nvs` | `firmware/dial/main/dial_ble.c` |
| BLE peripheral | `nc_ble_start()` with the Dial's GATT table | `firmware/nodecore/ble/nc_ble.c`, `firmware/dial/main/dial_ble.c` |
| USB console | `nc_console_begin()` on stdio, prompt `dial>` | `firmware/nodecore/store/nc_console.c`, `firmware/dial/main/dial_console.c` |

The cell is held to 1,000mAh or less until the charge current is measured:
the charger (TP4057 in the schematic text) and its current are not
confirmed.

## The Guition K518

The Guition JC3636K518C ("K518" in the code, `GUITION K518` on the panel)
is a round knob with an ESP32-S3R8, a 360 x 360 display, a touch glass, an
encoder without a push switch, a vibration motor and a LiPo cell. It runs
the Dial's firmware built with `sdkconfig.k518`: the same protocol, bind,
link, navigation, faces, switch-off and update as the M5Stack Dial. Its
INFO names hardware 2 (`DK_HW_K518`); its image names update kind 5
(`BLEOTA_KIND_DIAL_K518`), so neither board takes the other's image.

| Part | What it is | Pins |
| --- | --- | --- |
| Module | ESP32-S3R8: 8MB octal PSRAM (pseudo-static RAM) in the package, 16MB flash | |
| Display | ST77916, 1.8 inch, 360 x 360, QSPI (quad SPI) at 40MHz, RGB565, through `nc_lcd` with `st77916.c` | SCLK GPIO13, CS GPIO14, D0 to D3 GPIO15 to GPIO18, reset GPIO21, backlight GPIO47 (LEDC PWM, high on) |
| Touch | CST816S at I2C address 0x15, 400kHz, read every 20ms through `nc_touch_poll()` | SDA GPIO11, SCL GPIO12, reset GPIO10, interrupt GPIO9 (not used) |
| Encoder | one low pulse a detent on the line of its direction, both on pull-ups; no push switch | clockwise GPIO8, anticlockwise GPIO7 |
| Vibration | DRV2605 at I2C address 0x5A with an LRA (linear resonant actuator) | the touch's I2C bus; enable GPIO38 on V1.0 boards |
| Buttons | none on the glass or the knob; BOOT behind the pinhole beside USB-C, read at reset | GPIO0 |
| Power | slide switch on the base (left is ON), USB-C, one LiPo cell on an MX1.25 socket, TP4055 charger | |
| Supply reading | the rail behind the power path through a 10k/10k divider | GPIO1, ADC1 (analog-to-digital converter 1) channel 0 |
| Also on the board | an ESP32-U4WDH with its factory audio image, a DAC (digital-to-analog converter) to a 3.5mm jack, microSD, a microphone | not used by rcbench |

The pins are in `firmware/nodecore/include/nc_board_k518.h`. The image is
873,008 bytes, 27.8% of the 3,145,728-byte update slot. The upper 8MB of the
flash stay free. The cell's capacity, the TP4055's charge current and the board revision (V1.0 or V2.0) are unknown.

### Power and the cable

Any USB-C cable powers the K518, USB-C to USB-C or USB-A to USB-C, from a
port with 5V and 1A or more.

- The plug's orientation decides which chip answers. One reaches the USB
  Serial/JTAG port of the Dial's ESP32-S3, the console and the flashing port. The
  other reaches the ESP32-U4WDH through a CH340 USB-UART bridge. When the
  computer shows no port of the Dial's ESP32-S3 (`/dev/ttyACM0` on Linux), turn
  the plug over.
- The 1A covers the run current, about 1.3W by Guition's data, and the
  charge current.
- The slide switch cuts the power. Whether the TP4055 charges the cell
  with the switch OFF is not measured.

The K518 reads its supply on GPIO1 (12dB, calibrated) once a second: 16
samples averaged, times 2 (`nc_bat_read()`). The divider sits on the rail behind the
power path, so on USB it reads VBUS (the USB supply line) less a diode, not
the cell.

| Reading | STATUS | DIAL BATTERY on the panel |
| --- | --- | --- |
| above 4,450mV, or a USB host on the console's port | USB flag, battery unknown | `USB` |
| below 2,500mV | battery unknown | `NOT MEASURED` |
| 2,500mV to 4,450mV | the cell's voltage | the volts, for example `3.92V` |
| 3 readings in a row below 3,500mV, until 3 at 3,600mV or more | LOW, bit4 | `LOW 3.45V` |
| 3 readings in a row below 3,350mV, until 3 at 3,450mV or more | EMPTY, bit5 | `EMPTY 3.30V` |

EMPTY shows `BATTERY EMPTY` for 6s, then the K518 switches itself off
([Switching off the K518](#switching-off-the-k518)). The link drops, and
the panel's loss rule switches an ARMED bench SAFE ([Safety](#safety)).
The battery on the faces shows a share, linear from 3,300mV (0%) to
4,200mV (100%).
No charge status pin is known, so STATUS never sets CHARGING.

### The display and the faces

The K518 draws its own faces at 360 x 360, every face of the M5, from the
same scene: MOTOR & ESC and SERVO with six readings, six rings, title,
pill and hints, and the other faces with their text blocks, a list's rim
ticks and the rim decorations. A text block stands on the M5 face's row
taken about the middle at 3/2, one font size up, every string inside
radius 150. The boot face with the BLE name and the firmware version
stands until the first face. A change of a face draws and sends the whole
frame of 259,200 bytes from PSRAM, about 13ms on the wire at 40MHz.

![The K518's boot face](img/dial-k518-boot.png)
![MOTOR & ESC on the K518, ARMED](img/dial-k518-motor-armed.png)
![MOTOR & ESC on the K518, SAFE](img/dial-k518-motor-safe.png)
![SERVO LIVE on the K518, ARMED](img/dial-k518-servo-live.png)
![a list on the K518](img/dial-k518-navigation.png)
![a value being set on the K518](img/dial-k518-value-set.png)
![LINK LOST on the K518](img/dial-k518-link-lost.png)
![the ended link on the K518](img/dial-k518-link-ended.png)
![waiting for the panel on the K518](img/dial-k518-waiting.png)
![no bound panel on the K518](img/dial-k518-bind.png)
![a screen the knob does nothing on on the K518](img/dial-k518-other.png)

### The encoder

The encoder has two lines on pull-ups, one for each direction, and
is no quadrature encoder. A detent clockwise pulls GPIO8 low and lets it
rise again, a detent anticlockwise GPIO7; the other line stays high. At one
detent a second the line is low for more than 30ms and bounces at its fall,
up to 9 edges within 6ms. The widths of a fast turn are not measured. An
interrupt on every edge reads both levels and the time; the input task
decodes the edges every 5ms (`shared/dial/dk518_enc.c`). Each line is
decoded alone. The first fall after the line was high for 3ms
(`DK518_HIGH_US`) without an edge opens a detent. It counts once the line
was low for 300µs in total (`DK518_LOW_US`), bounce left out, and the tick
comes with the next 5ms step. It is dropped when the line was high for 3ms
again before that, so a spike of up to 299µs counts nothing. After a count
no fall counts until the line was high for 3ms again: bounce counts nothing,
and a detent of 0.5ms counts too. A line
that stays low counts its one detent, and the other line goes on. Both lines
low at once count one detent each way, which cancel. A line that is low at
the start counts from its next fall on. Between two steps 64 edges wait at
most (`DK518_RING_EDGES`, `shared/dial/dk518_ring.c`); one more is dropped,
and the decoding starts anew at the first edge after it: the detents of the
dropped edges and one under way at that edge are not counted, every later
one is. `status` shows the detents of each direction,
and `enc` the last 32 raw edges with the time each level lasted
([The USB console](#the-usb-console)).

### The touch as the button

The K518 has no button: a finger held still on the glass is the screen
button.

| A still finger on the glass | What follows |
| --- | --- |
| lifted before 1,000ms, no move over 20px | PRESS |
| lifted within 500ms | also a TAP at its start, as the M5's glass sends one |
| held 1,000ms | HOLD, once |
| held 5,000ms and 10,000ms | the switch-off's warning and the forget, as on the M5 ([Switching off](#switching-off)) |
| moved over 20px before 1,000ms | the hold starts again at the new point: 1,000ms still there gives HOLD, once; no PRESS, TAP, warning or forget, and no answer to an update |

On MOTOR & ESC PRESS goes at the touch, not at the lift: neither the
move nor a lost touch takes its 0% back
([Safety](#safety)).

HOLD disarms on MOTOR & ESC and SERVO LIVE, so a hand resting still on the
glass for 1s while ARMED disarms the bench. EVENT carries the touch point
scaled from 0-359 to 0-239. The update's question reads `TAP TO ACCEPT`,
the switch-off's choice `TAP: SELECT`.

The update takes the still touch alone: a still lift before 1,000ms
accepts it, a still touch of 1,000ms refuses it, and a swipe does neither.
Only a touch that starts while the question stands answers it; a touch
from before it, from before a lost link, or from a question that another
one replaced, answers nothing until it lifts. A touch counts only when a
read of the glass, every 20ms, found no finger while the question of that
offer was already on the display, sent whole by the face task (every
50ms): a tap within the question's first 20ms on the glass needs a second
tap. Each question has its own number, and the update takes the key only
for the question it was made in. While `BATTERY EMPTY` covers an open
question, no touch answers it.

A finger is lifted, and the glass empty, after 2 reads in a row without a
finger (`DK518_UP_READS`, 40ms); the lift counts from the first of them. One
read that misses the finger neither ends its hold nor makes two presses of
it. No HOLD goes until the next read has found the finger again or lifted
it.

A failed I2C (inter-integrated circuit) read of the glass, or one with a
finger count the part never sends, keeps the last
state: it never ends a touch and never counts as an empty glass. The 5th
failed read in a row (100ms) cancels the touch under way: its lift gives no PRESS,
TAP or answer to the question. A finger read after that, before the
glass reads empty, may have rested there all along: 1,000ms still from there
gives HOLD, once, and a lift gives nothing.

The glass is the K518's only button: with a silent touch controller nothing
on the knob switches an ARMED bench SAFE. So the knob goes off with it. A
gap is 5 failed reads in a row, up to the next read that works:

| Touch controller | The K518 |
| --- | --- |
| a gap of 500ms | resets it (GPIO10, 60ms) and writes its settings again, then every 1,000ms while the gap lasts |
| a gap of 600ms, or a second gap within 3,000ms, also at the start | shows `THE TOUCH DOES NOT ANSWER`, counts no detents and sends no EVENT: the panel's loss rule switches an ARMED bench SAFE 1,000ms after the last EVENT ([Safety](#safety)) |
| no gap for 1,000ms, 1,200ms after the knob went off at the earliest | the knob works again, without a new connection |

The 1,200ms are longer than the panel's 1,000ms, so every such silence
switches the bench SAFE. Fewer than 5 failed reads in a row leave the knob on.

![the touch controller does not answer on the K518](img/dial-k518-touch-silent.png)

### Vibration

The DRV2605 plays its ROM effects for an LRA (library 6) in place of the
M5's buzzer:

| Event | Effect |
| --- | --- |
| a detent | "Sharp Tick 3" (26) |
| a touch, at the first read of the finger, once | "Sharp Click 100%" (4) |
| HOLD, an accepted update | "Strong Click 100%" (1) |
| the 5s warning | "Buzz 1 100%" (47) |
| the forget | "Double Click 100%" (10), twice |

The lift plays nothing. A touch that counts for nothing plays nothing: one
from before the update's question, one while the image comes in, and any
while the touch controller is silent.

SOUND off stops the detent's tick only. A DRV2605 that does not answer at
0x5A gets GPIO38 high (the enable of V1.0 boards) and a second probe; with
no answer then, the K518 does not vibrate.

### Switching off the K518

The slide switch cuts the power. `OFF` in the switch-off's choice and an
empty cell put the K518 into deep sleep: the ST77916 off and asleep
(DISPOFF, then SLPIN and 120ms, sent once the face task's frame on the
wire has ended, up to 2000ms, and no frame after them), its backlight's
pin held low, the touch controller and the DRV2605 in their own sleep. A
turn of the knob (an encoder line that goes low) wakes it into a new start, as
does the slide switch. With the switch ON the cell keeps feeding the deep
sleep: the divider alone draws about 190µA from a 3.8V cell, the whole
board's deep sleep current is not measured. An encoder line that is low as
the K518 goes to sleep, the ring resting halfway or a stuck contact, does not
wake it: a turn the other way does. With both lines low only the slide switch
does, OFF and ON again. A detent under way as it goes to sleep is waited out
for up to 200ms right before the lines are read, so a turn either way wakes
it. For storage, slide the switch
OFF.

![the switch-off warning on the K518](img/dial-k518-off-warn.png)
![the switch-off choice on the K518](img/dial-k518-off-ask.png)
![an empty cell on the K518](img/dial-k518-batt-empty.png)

### Flashing the K518

The release carries `rcbench-dial-k518-merged-<version>.bin` for offset
0x0 and `rcbench-dial-k518-<version>.bin`, the application alone, each
with its `.sig`, and their SHA-256 sums in `SHA256SUMS`. The web flasher
lists the merged image as "Dial on the Guition JC3636K518C (K518)".

1. Check the image: `sha256sum -c SHA256SUMS --ignore-missing`.
2. Connect the K518 with a USB-C cable
   ([Power and the cable](#power-and-the-cable)). A K518 that runs this
   firmware is reset into the ROM download mode by esptool. A K518 that
   does not: hold BOOT behind the pinhole beside USB-C with a pin while
   plugging in the cable.
3. Flash:

   ```bash
   python -m esptool --chip esp32s3 -p /dev/ttyACM0 -b 460800 \
     write-flash 0x0 rcbench-dial-k518-merged-0.24.2-rc4.bin
   ```

4. The K518 restarts and shows `NOT BOUND` and its name, `DIAL-` and the
   last 4 hex digits of its address.

The merged image writes the partition table, so the NVS at 0x9000 is
written anew and the bound panel is forgotten. The ESP32-U4WDH keeps its
factory image; rcbench does not flash it.

### The update of the K518

The panel offers the K518 `rcbench-dial-k518-<version>.bin`, picked by the
hardware its INFO names ([The panel](#the-panel)). The image is downloaded
from the release or read from `BENCH/UPDATES` on the SD card, as the
M5Stack Dial's is ([Update over Bluetooth LE](#update-over-bluetooth-le)).

A K518 on a release before 0.24.1-rc8 needs one flash over USB
([Flashing the K518](#flashing-the-k518)): its firmware reads no tap, so it
never accepts an update.

| The K518 runs | The panel's UPDATES |
| --- | --- |
| a version below 0.24.1 | the row reads `K518: 0.24.0. Flash it over USB once.` and takes no hold |
| 0.24.1-rc3 to 0.24.1-rc7 | offers the update: INFO names 0.24.1 for every rc. The K518 shows the question and takes no answer, and after 30s the panel reads `Dial update stopped: not accepted in 30s, try again. Previous firmware is running.` |

![the update offered on the K518](img/dial-k518-update-ask.png)
![the update coming in on the K518](img/dial-k518-update-send.png)

## Safety

The Dial is not a safety device. These rules are the panel's, and the
panel applies them ([The panel](#the-panel)):

- A Dial event never enables voltage or power. ARM, SUPPLY ON, PROG 5V and
  WRITE stay the panel's 2s holds. STOP is on the panel only.
- The link is relative: each EVENT carries the Dial's detent counter, never
  a value. The first packet after a connect, a packet more than 300ms after
  the one before and a jump of more than 16 detents move nothing.
- A Dial lost while ARMED is an error: 1,000ms without a packet, or the
  disconnect, switches the bench SAFE and every output off. 500ms without a
  packet is DEGRADED, a notice. A connection that has sent no EVENT yet,
  while the panel discovers the service, is no loss.
- The loss is the same in both directions. When the panel's packets stop,
  the Dial shows LINK LOST after 500ms and from then sends no EVENT, so the
  panel sees LOST 1,000ms after the last EVENT and an ARMED bench goes
  SAFE. After 500ms more the Dial ends the link and sends nothing until it
  is connected again and the panel's first packet came.
- The screen button while ARMED: on MOTOR & ESC the throttle goes to 0% at
  the press or the touch, not at the release. A finger that slides off or
  that the K518's glass loses does not take it back. On SERVO a release before
  1s is CENTER: it moves the servo and is no stop. A 1s hold DISARMs on
  both.
- The Dial sends this 0% also while the panel's packets have not told it the
  screen or ARMED. On MOTOR & ESC, SAFE, it sends it at the press, as soon
  as it reads ARMED during the press, and at the release; while SAFE it does
  nothing on the panel.
- A 0% or a HOLD stays in the Dial until an EVENT took it: a radio buffer
  that is full delays it, and the next EVENT, 5ms later, carries it. It waits up to
  1,000ms for a lost link. A waiting 0% is dropped once the Dial reads another
  screen. The panel takes this PRESS as the 0% alone, never as CENTER, SELECT
  or an answer, also when it has changed its screen and the Dial has not
  read it yet. A panel up to v0.24.1-rc7 takes it as a PRESS on its new
  screen. After 1,000ms without an EVENT the panel has
  switched an ARMED bench SAFE.
- A 1s hold of the screen button ends a servo test, a LIMIT RUN and a
  RUDDER AUTO run in every phase, also while the run holds the bench SAFE
  for its programmer session, and takes back an ARM that is on its way.
- No BLE scan while ARMED: a scan's radio time would starve the link that
  carries the knob. The rule holds for the Dial's, the nodes' and the IMU's
  scan. A scan that runs at the switch to ARMED is stopped.
- Navigation only while SAFE: a SELECT is a tap of one frame, so it
  completes no 2s hold, and while ARMED the Dial moves no focus away from
  the output it drives ([Navigation and SET](#navigation-and-set)).

The link rules and their timing are in the protocol module, with a host test
each ([protocols/dialknob](https://github.com/subtilitas/rcbench/blob/main/protocols/dialknob/README.md)).

## Flashing over USB

The release carries `rcbench-dial-merged-<version>.bin` for offset 0x0 and
`rcbench-dial-<version>.bin`, the application alone, with their SHA-256
sums in `SHA256SUMS`.

1. Check the image: `sha256sum -c SHA256SUMS --ignore-missing` in the
   folder with the image and `SHA256SUMS`.
2. Connect the Dial's USB-C socket to the computer. A Dial that runs this
   firmware is reset into the ROM download mode by esptool over the USB
   Serial/JTAG port. A Dial that does not: plug the cable in fully, hold
   the Stamp button (GPIO0), press and release RST, release the Stamp button.
3. Flash:

   ```bash
   python -m esptool --chip esp32s3 -p /dev/ttyACM0 -b 460800 \
     write-flash 0x0 rcbench-dial-merged-0.24.2-rc4.bin
   ```

   esptool 5 spells the command `write-flash`; esptool 4 `write_flash`.
4. The Dial restarts and shows `NOT BOUND` and its name, `DIAL-` and the last
   4 hex digits of its address.

The merged image writes the partition table, so the NVS (non-volatile
storage) at 0x9000 is written anew and the bound panel is forgotten.

From the source, with ESP-IDF (Espressif Internet-of-Things Development
Framework) v6.1:

```bash
cd firmware/dial
idf.py -B build -D SDKCONFIG=build/sdkconfig build
idf.py -B build -p /dev/ttyACM0 flash monitor
# the test build, with the console's hooks
idf.py -B build-hooks -D SDKCONFIG=build-hooks/sdkconfig -D RCBENCH_DIAL_HOOKS=ON build
# the Guition JC3636K518C's image
idf.py -B build-k518 -D SDKCONFIG=build-k518/sdkconfig \
  -D SDKCONFIG_DEFAULTS="sdkconfig.defaults;sdkconfig.k518" build
```

The board is a choice of `firmware/dial/main/Kconfig.projbuild`;
`sdkconfig.k518` picks the K518 and its 16MB flash and 8MB octal PSRAM.
The release carries the K518's images as `rcbench-dial-k518-<version>.bin`
and `rcbench-dial-k518-merged-<version>.bin`
([Flashing the K518](#flashing-the-k518)). The test builds with the
console's hooks, `rcbench-dial-hooks-merged-<version>.bin` and
`rcbench-dial-k518-hooks-merged-<version>.bin`, are CI artifacts.

The partition table (`firmware/dial/partitions.csv`) holds NVS, two
application slots of 3,072kB and their otadata. The image is
861,568 bytes, 27.4% of a slot; the eight fonts of the faces are 250,716
bytes of it and the ring tables 25,044. Its static RAM: 216,614 of 341,760
bytes of internal DRAM and IRAM, the frame of 115,200 bytes among them. The
heap that NimBLE takes at run time is not measured; the log at start and
`status` give the internal heap free and its lowest since the start.

## Bind

The Dial advertises the dialknob service UUID (universally unique
identifier) with its name in the scan response. Unbound, it advertises
every 100ms and any central may connect. The first central that subscribes
to EVENT is its bound panel: the Dial keeps the panel's address in NVS and
from then on takes a connection from that address only, through the BLE
controller's accept list, and advertises every 500ms. A scan still lists a
bound Dial.

A 10s hold of the screen button forgets the bound panel; so does `forget` on
the console. The Dial beeps, ends a link, and advertises to anyone again.
The 1s HOLD gesture goes to the panel on the way, and from 5s the face
shows the switch-off's warning ([Switching off](#switching-off)).

A Dial whose NVS does not give the panel's address back, or gives an
address type other than 0 and 1, may belong to a bench. It does not
advertise: no central connects and none is bound, its own panel included.
The face reads `BOUND PANEL NOT READABLE`, `HOLD BUTTON 10s` (on the K518
`HOLD GLASS 10s`), `TO FORGET THE PANEL` and `THEN BIND AGAIN`. The 10s hold
or `forget` ends it, and any central may bind the Dial then. When NVS
refuses the erase, the Dial tries again after 10s, then after twice the wait each
time, 1h at most, and so it does with a bind; a restart before that brings back
the state NVS holds.

NVS drops a damaged record and answers that none is stored. The Dial therefore
keeps a second record beside the address, a mark that a panel was bound: a mark
without an address reads as not readable. An erase of all of NVS, or the loss
of the flash page that holds both, leaves the Dial open to anyone.

![The bound panel cannot be read](img/dial-bond-unread.png)
![The same on the K518](img/dial-k518-bond-unread.png)

## Switching off

The holds and the choice below hold for both boards; the power differs. On
the K518 `OFF` and an empty cell mean deep sleep
([Switching off the K518](#switching-off-the-k518)).

The screen button is the M5Stack Dial's WAKE button: on the cell alone, a press
switches the Dial on, and the firmware holds the power with GPIO46 high.
While the button is down the Dial has power, so the power drops only once
the button is up.

![The switch-off's warning, its red half](img/dial-off-warn.png)
![The switch-off's choice](img/dial-off-ask.png)

| The screen button | What follows |
| --- | --- |
| pressed on MOTOR & ESC | PRESS to the panel: 0% while ARMED ([Safety](#safety)) |
| released before 1,000ms | PRESS to the panel; not again on MOTOR & ESC while ARMED |
| held 1,000ms | HOLD to the panel, once, as at every hold |
| held 5,000ms | a beep at 600Hz for 150ms; the face blinks red, 500ms red and 500ms dark: `RELEASE NOW TO SWITCH OFF` and `HOLD ON TO UNBIND`, in red with six red rings at the rim, then in white over the rings' dim track |
| released from 5,000ms and before 10,000ms | the choice: `KEEP ON` above `OFF`, the focus on `KEEP ON` |
| held 10,000ms | the bound panel is forgotten ([Bind](#bind)) with a beep at 1,000Hz for 200ms; the warning ends, no choice follows, the Dial stays on |

In the choice a clockwise detent moves the focus to `OFF`, an
anticlockwise one back to `KEEP ON`. A press of the screen button takes
the focused answer. A hold of 1,000ms takes `KEEP ON`, and so do 10s
(10,000ms) without a turn and without a press of the screen button; the
second hint line counts those seconds down. `OFF` drives GPIO46 low, and on
the cell the power drops. On USB the Dial stays on after `OFF` and shows
its faces again. `KEEP ON` returns to the faces.

### Without a panel

A Dial without a connection to a panel switches itself off after 120s
(120,000ms), as `OFF` does. A bound panel makes no difference. On the last
10s the face counts: `OFF IN 10s` to `OFF IN 1s`.

| What | The 120s |
| --- | --- |
| a connection, and its end | start anew |
| a turn, a touch, a press | start anew; they do not run while the finger or the button is down |
| an update, its question, the switch-off's warning or choice | do not run |
| a USB host on the USB-C socket | do not run: a sleeping Dial leaves the bus and can be neither flashed nor read |
| a new image that has had no connection yet ([Update](#update-over-bluetooth-le)) | do not run: its next start would bring the image before it back |
| a charger | run |

A turn wakes the K518. A press of WAKE switches the M5Stack Dial on. The Dial
starts, keeps its bound panel and advertises. The turn moves nothing on the
panel, and the press or the finger of the start is no input until it is up.
The M5Stack Dial has no switch for USB power: on a charger it stays on, and the
120s run anew. A bench that was ARMED at the loss is SAFE 119s before
([Safety](#safety)).

### During the warning and the choice

While the warning or the choice is up, a turn clicks but leaves EVENT's
counter alone, and no PRESS and no HOLD goes to the panel. A press that
starts in the choice stays the choice's until it is up, even past 5s and
10s. RST switches the Dial off on the cell as well. When the Dial goes off
with a link, the panel takes it as a lost link.

There is no pairing and no encryption in protocol version 1: a device in
range that connects first, or that spoofs the bound address, is taken.

## Update over Bluetooth LE

The panel sends the Dial's application image over BLE. The panel image
does not carry it: the DIAL step's hold downloads `rcbench-dial-<version>.bin`
of the release the panel runs, or reads it from the SD card's
`BENCH/UPDATES`, and checks it first
([Screens: Device images](Screens-setup.md#device-images)). The
protocol is `protocols/bleota`
([README](https://github.com/subtilitas/rcbench/blob/main/protocols/bleota/README.md));
the panel's side is the DIAL FIRMWARE row on the page that the WIRELESS
DEVICES entry of SINGLE UPDATES opens; SINGLE UPDATES opens from the row
Single updates in UPDATES' OPTIONS
([Screens, Single updates](Screens-setup.md#single-updates),
[Screens, The Dial](Screens-setup.md#the-dial)). On UPDATES itself the Dial is
step 4: while a connected Dial runs another version and the steps before
it are done, its card holds the same hold
([Screens, The steps](Screens-setup.md#the-steps)).

1. The Dial is bound and linked, and the bench is SAFE. The row shows
   `Dial: 0.24.0. Release: 0.24.1.` and `HOLD 2s TO UPDATE THE DIAL`.
2. The 2s hold ends the Dial's knob link. The panel connects to the Dial's
   update service and sends BEGIN: kind DIAL, size, version and the
   image's SHA-256.
3. The Dial checks the kind, the size against its slot of 3,145,728 bytes
   and the version. It then shows `UPDATE`, `v0.24.0 TO v0.24.1`, `PRESS
   TO ACCEPT`, the seconds left and `HOLD TO REFUSE` for 30s. Nothing is
   erased before the answer. The versions are MAJOR.MINOR.PATCH: BLE OTA
   carries no rc, so a release candidate reads as its final release.
   - A press of the screen button released within 1s accepts.
   - A hold of 1s refuses.
   - No press in 30s refuses.
4. Accepted: the Dial takes the image's first 296 bytes and checks that
   they name the ESP32-S3 and the Dial's role (`DEVOTA_ROLE`, after
   ESP-IDF's application descriptor). Another device's image is refused
   before anything is written. The Dial then erases and writes the slot it
   does not run from and shows its progress as a ring with `KEEP THE DIAL
   ON`.

![The update's question on the Dial](img/dial-update-ask.png)
![The update's progress on the Dial](img/dial-update-send.png)

5. The panel sends END. The Dial compares the SHA-256 of every byte it
   wrote with BEGIN's, lets ESP-IDF check the image, sets the boot slot,
   shows `RESTARTING` and restarts 500ms later.
6. The new image starts on trial. It marks itself valid at its first
   connection, which it takes only with its BLE stack running. The panel's
   knob link connects again from SETUP's values.

A refusal, a lost link, 10s without a write or a SHA-256 that differs ends
the transfer: the Dial closes the slot and keeps running its image. A new
transfer starts from byte 0. The exception is the install after END: the
boot slot may already be set when the link drops or the panel's ABORT
comes. The Dial then finishes the install and restarts into the new image
if it passed ESP-IDF's check, without a link to tell the panel. The panel
reads the Dial's version once it is back, up to 60s, and reports what it
finds ([Screens, The Dial](Screens-setup.md#the-dial)).

Until that connection the waiting face shows `NEW IMAGE: CONNECT PANEL`, and
the 120s without a panel do not switch the Dial off
([Without a panel](#without-a-panel)). A new image that restarts before its
first connection, after a power cut, `OFF` or an empty cell too, starts the image before it again
(`CONFIG_BOOTLOADER_APP_ROLLBACK_ENABLE`). The trial and the rollback are
the bootloader's: a Dial flashed over USB with an image older than this
update firmware has a bootloader without them. It takes updates over the
air, but with no trial and no rollback, until it is flashed once over USB
with a release that carries the update.

The update needs no USB and no tool. The knob does not drive the panel
from the hold until the link connects again; that gap is no loss error,
since the bench is SAFE and ARM is refused while the update runs. The Dial
holds its link while a transfer runs: the drop after 500ms without a panel
packet waits.

Security: no pairing, no encryption and no signature. Integrity rests on
the SHA-256 in BEGIN. Any central in range can send BEGIN; the press on the
Dial is what accepts it ([Release signatures](ReleaseSignatures.md)).

The device side runs on the task `ota`, priority 3, every 10ms, with a
stack of 8,192 bytes from the heap at start, the size of ESP-IDF's OTA
examples; its depth is not measured. Its static RAM is 3,487 bytes:
the window's ring of 2,048 bytes, a write buffer of 1,024 bytes and the
state.

## The panel

SETUP > WIRELESS > DIAL holds the Dial's rows
([Screens](Screens-setup.md#wireless-the-imu-and-the-dial)): Dial ON or OFF (OFF by
default), Scan for Dial, Bound Dial, Dial model, Dial battery, and the
steps of a detent, 0.5%, 1%, 2% or 5% of throttle (1% by default) and 0.5°,
1°, 2° or 5° of horn angle (1° by default). Dial model names the board the
linked Dial's INFO names, `M5STACK DIAL` (hardware 1) or `GUITION K518`
(hardware 2). DIAL BATTERY reads the Dial's STATUS, after INFO and every
5,000ms while linked, every 2,000ms on a LOW or EMPTY cell: the cell's
volts, `LOW` (bit4) or `EMPTY` (bit5)
before them, `USB` while USB powers it, `NOT MEASURED` for a Dial without
a reading (the M5Stack Dial). A STATUS read waits for the link's PARAM
read and holds the panel's packets to the Dial for its round trip; a read
that fails keeps the last STATUS. A Dial of an older release sends flags
bit0 to bit3 only; the panel reads them with the same meaning in both releases. The update offers each Dial
the image of its board: `rcbench-dial-<version>.bin` to the M5Stack Dial
and to a Dial whose INFO is not read yet, `rcbench-dial-k518-<version>.bin` to
the K518, and the panel checks the image's head against the board before
the first byte goes. The K518's accept on UPDATES reads `TAP THE DIAL TO
ACCEPT`. The first Dial ON starts Bluetooth LE on the board's ESP32-C6,
as the first IMU ON does; it runs until the panel restarts. The Dial, the
IMU and the nodes are clients of the panel's Bluetooth LE central, one
connect or scan at a time between them.

### Scan and bind

Scan for Dial opens SEARCH ([Screens](Screens-setup.md#wireless-search)) and
scans 10,000ms for up to 8 devices that advertise the dialknob service,
strongest first, with name and RSSI; SEARCH counts the seconds left. While
the bench is ARMED, or an arm waits, the scan is refused and the band reads
`NO DIAL SCAN WHILE ARMED: SWITCH TO SAFE FIRST`; before Bluetooth LE runs it
reads `NO DIAL SCAN, BLUETOOTH IS NOT READY: WAIT, OR RESTART THE PANEL`. SEARCH opens either way, on
the last list. A scan started while SAFE stops at the switch to ARMED, and
SEARCH and Scan for Dial read `STOPPED BY ARM`. Bound Dial opens SEARCH on
the last scan's list without a scan, or on why it lists none:
`NO SCAN YET: TAP SCAN AGAIN`, `NONE FOUND`. SCAN AGAIN on SEARCH starts a
new scan with the same refusals. A tap on a Dial asks `BIND DIAL?`; BIND
binds it: the panel keeps its address and name in SETUP (`dial_ble`,
`dial_name`) and asks for a save, and SEARCH stays open and lights the Dial
once it is bound. One Dial is bound at a time. The panel connects to it by
its address, without a scan, at Dial ON, at start-up and after each loss.

BIND while a scan runs, and a tap on a Dial then, reads
`A SCAN IS RUNNING: PICK THE DIAL WHEN IT ENDS`; BIND after the list
changed under the question reads
`DIAL NOT BOUND, THE LIST CHANGED: PICK IT AGAIN`. Neither binds. A bind
the controller refuses, because a scan started first or the list
changed under it, reads the same texts, and the console logs
`dial: bind of n refused`. A bound Dial logs `dial: bound <address>
<name>`.
A tap on Scan for Dial or SCAN AGAIN while a scan runs starts none; the
band reads `A SCAN IS RUNNING: IT ENDS WITHIN 10s`.

UNBIND on SEARCH, held 2s, forgets the bound Dial: the link ends, the
panel keeps an empty address and name in SETUP with a save asked, and it
connects to no Dial until the next bind. The console logs
`dial: unbound <address>`. A Dial that is UP or DEGRADED when it is
unbound is lost at once, and while ARMED that loss is an error: SAFE,
every output off.

The connect after a bind starts at once while the central is free. An IMU
or a node that is ON and bound to a device out of range holds the one
connect for 5,000ms an attempt. The bind's connect takes the hub's next
turn ([bleuart: the hub](../protocols/bleuart/README.md#the-hub)): an
attempt of another client under way runs to its end, and the Dial's
connect goes within 20ms of it, ahead of the others' retries. In the host
model the Dial's first connect waits up to 5,061ms after the pick, the
tap of 80ms and a frame included, with one or two such clients, and goes
in the same poll as the BIND when no attempt is under way; on the panel
these waits are not measured. A connect after a loss, at Dial ON or at
start-up waits in the hub's queue, first come first: it goes after at
most one attempt of each other client, at most 10,046ms beside two such
clients and 20,092ms beside four in the host model.

### The link

The connect asks for an interval of 30 to 50ms, latency 0 and a supervision
timeout of 4,000ms, the IMU's figures. After the connect the panel finds
the service, subscribes to EVENT and reads INFO. A bound device without the
service reads `BOUND: NOT A DIAL` and is not taken. A Dial whose INFO names
another protocol version than 1 reads `OTHER PROTOCOL n`; its EVENTs are
counted and dropped. Until INFO is read, EVENTs are dropped too. An INFO
that does not read or decode is a failed GATT step: the link ends and the
panel connects again after 1,000ms. Detents and PRESSes reach the screen
only while the link is `CONNECTED` or `DEGRADED`; a HOLD, which only
switches the bench to SAFE, in any state.

The loss rule runs on the panel's own clock, not on the supervision timeout:

| Time without an EVENT | State | While SAFE | While ARMED or an arm waits |
| --- | --- | --- | --- |
| 0 to 499ms | `CONNECTED` | | |
| 500 to 999ms | `DEGRADED` | band: `NOTHING FROM THE DIAL FOR 500ms: MOVE IT CLOSER` | band: `NOTHING FROM THE DIAL FOR 500ms: MOVE IT CLOSER` |
| 1,000ms, or the disconnect | `DIAL LOST` | band: `DIAL LOST` | an error: SAFE, all outputs off, band: `DIAL LOST WHILE ARMED: SAFE, ALL OUTPUTS OFF. MOVE IT CLOSER, HOLD ARM AGAIN` |

The clock starts at the first EVENT of a connection, so a connection that
has sent none, while the panel discovers the service, is no loss. Each loss
is one error. Dial OFF in SETUP ends the link without an error.

### The knob and the button

A detent turned on the Dial goes the path of the panel's own knob, with the
same rules: relative, through the same turn tracker, nothing moves while
the bench is SAFE, and turns made while SAFE are not kept for the ARM. On
MOTOR & ESC a detent moves the throttle by the throttle step. On SERVO LIVE
it moves the horn by the servo step. The screens of
[Navigation and SET](#navigation-and-set) take the turn as a move of the
focus; every other screen takes none.

| Gesture | MOTOR & ESC, ARMED | SERVO LIVE, ARMED | SAFE, or another screen |
| --- | --- | --- | --- |
| PRESS: the screen button released before 1,000ms; on MOTOR & ESC as it goes down | throttle 0% | CENTER | nothing |
| HOLD: the screen button down for 1,000ms | DISARM | DISARM; an ARM + START sequence under way ends with every output off, also before ARMED | nothing; BACK on a screen the Dial navigates |

On MOTOR & ESC a HOLD also DISARMs while an ARM is on its way, asked and
not yet confirmed, and ends an ESC STICK run as ABORT does, in ARMING too:
the bench never arms after a HOLD. A HOLD and the throttle's 0% act in any
frame, also with a help bubble open; CENTER only in a frame whose turn the
panel takes. A frame without input
leaves an open help bubble open.
The EVENT's held button and touch states are never read as a press or a
touch, so a button held down on the Dial is no hold on the panel: ARM and
every other 2s hold stay the panel's own.

### Navigation and SET

While the Dial is linked and the bench is SAFE, it navigates these screens:

| Screen | Items, in turn order |
| --- | --- |
| the menu | its 7 tiles, row by row |
| SETUP's tiles | the tiles, then SAVE while a save is offered |
| a SETUP list | its rows, then RESET and SAVE; on SENSORS and WIRELESS the entries on the left first; none while a row's keyboard is open |
| SERVO | PLANE, the 8 function tiles, SERVO NODE, then SETTINGS; the open SETTINGS list as a SETUP list |
| SERVO > PLANE | the controls of the page, or of the list over it |
| OUTPUTS, board view | the protocol list's face, CLEAR ALL while offered, then a pin button each |
| SEARCH | the found devices, then SCAN AGAIN; with the bind question open CANCEL and BIND, the focus on CANCEL |
| the leave warning | STAY, DISCARD, SAVE |

| Gesture | Navigation | SET |
| --- | --- | --- |
| turn | the focus moves one item a detent and wraps at either end; a row out of sight scrolls into it | the value moves one step a detent, inside its range |
| PRESS | SELECT: a tap on the focused item | KEEP |
| HOLD | BACK: what the home tag does, the bind question or the keypad closes | CANCEL: the value as it was |

The panel draws a 2px ring in the accent colour round the focused item. The
ring keeps the pixels under it per frame buffer and puts them back when it
moves: a detent repaints the two rings, never the screen. No ring shows and
the Dial takes no part in the screen while the Dial is OFF or not linked,
while the bench is ARMED, while the screen guide or the screenshot popup is
open, or with the text keyboard open.

A SELECT is one tap: a DOWN and an UP at the middle of the item in the same
frame. The focused row is scrolled into view first, also when a finger
scrolled the list since; a tap point off the item or out of sight is never
tapped, and the press then does nothing. A 2s hold on the panel needs the contact down for 2s of frames, so no
hold completes from the Dial: ARM, voltage ON, WRITE n VALUES and the deletes
stay the panel's. A SELECT on a hold button, such as CLEAR ALL on OUTPUTS,
shows the hint the panel shows for any tap. On SERVO's tiles a HOLD first
ends an ARM + START sequence under way, as on every SERVO screen; BACK
follows only where it stopped nothing.

SET:

- a number the keypad takes: SELECT taps its value, and the keypad opens.
  The turn writes the value into the entry, by the setting's step and inside
  its range; a turn at an end stops there. A setting with an OFF gap (such
  as an INA3221 shunt, OFF or 5.0 to 1000.0mΩ) takes one detent from OFF to
  its lowest value and one back, however many detents a frame brings. PRESS is the keypad's OK, with
  its checks; HOLD is CANCEL.
- an on/off or a list of options: SELECT starts SET on the row. Each detent
  taps its `-` or `+` key, at most 16 a frame; an on/off and an option list
  wrap as their keys do; the VALUE face shows an option list's place from 0
  to its last option. PRESS keeps the value; HOLD taps the other key as
  often as a tap changed the value.

Dim after: a turn, PRESS or HOLD of the Dial wakes a dimmed panel and
starts its minutes again, as a touch does. On a dimmed panel with the bench
idle the input that woke it does nothing else: it opens, moves and sets
nothing. On a bench that is not idle it acts at once, so a PRESS for 0% or
CENTER on an ARMED bench is never swallowed, and a HOLD on MOTOR & ESC or a
SERVO screen always acts.

The Dial shows the NAV face while it moves the focus, with the screen's name,
the focused item between the items before and after it, and its place in
the list. In SET it shows the VALUE face with the setting's name as the
title. On the menu the face stays HOME and draws the tiles as a list.

### The stream

The panel writes its screen to the Dial in panel packets, one at a time:

| Packet | When |
| --- | --- |
| SCREEN | the face, the title, the language or the flags changed, or 5,000ms after the last |
| VALUE_META, VALUE | on MOTOR & ESC and SERVO LIVE, and in SET, when the range, the step or the value changed |
| NAV | while the Dial navigates: when the focused item, the item before or after it, or the list changed; one row a packet |
| SCALE | on MOTOR & ESC and SERVO LIVE: on entry and at each connect, then when a full scale changed, at most every 200ms |
| LIVE_MOTOR, LIVE_SERVO | on MOTOR & ESC and SERVO LIVE, every 50ms (20Hz) |
| STATE | ARMED, DEGRADED or a step changed, 200ms without any packet, or 1,000ms after the last STATE |

Each connect sends the whole model again, SCREEN first. The faces are MOTOR,
SERVO, HOME (the menu), NAV and VALUE ([Navigation and SET](#navigation-and-set));
every other screen sends its title and the bench's state. SCREEN carries
the NAVIGATES flag while the Dial navigates. LIVE_MOTOR carries the throttle and the readings the bench
reports: voltage, current, power, RPM, the ESC's and the motor's
temperature. LIVE_SERVO carries the pulse, the commanded angle, the
measured angle when the angle source reports one, and the servo rail's
voltage and current from the servo's channel.

SCALE gives the Dial's rings their full scales; 0 is not known, and that
ring shows its track only:

| Full scale | Source |
| --- | --- |
| speed | the run's peak; before the first peak, the MOTOR plot's RPM full scale |
| voltage | SUPPLY's Voltage max while SUPPLY's output is on; else the MOTOR plot's VOLT full scale |
| current | SUPPLY's Current trip while SUPPLY's output is on and the trip is set; else the MOTOR plot's CURR full scale |
| servo travel, pulse ends | the servo profile's TRAVEL, PULSE MIN and PULSE MAX |
| servo rail voltage, current | SUPPLY's Voltage max and Current trip while SUPPLY's output is on; else 0 |

### The console

The panel's log names the Dial with the tag `dial`:

```text
I (…) dial: Dial ON: starting Bluetooth LE
I (…) dial: scan for 10000ms
W (…) dial: scan refused: the bench is ARMED (1 refused)
I (…) dial: bound A0:B1:C2:7F:3A:10 R DIAL-3A10
I (…) dial: link 6 -> 10, error 0 code 0x0, protocol 1
I (…) dial: 50 events in 1000ms, 12 detents, rtt 41ms, repeats 0 skipped 0 stale 0 glitches 0, refused 0 unread 0, 20 writes, 0 events dropped
E (…) dial: Dial lost while ARMED: an error, the bench to SAFE (1)
```

The link line gives the states by number: 0 OFF, 1 STARTING, 2 NO BLUETOOTH,
3 C6 FAILED, 4 NO DIAL BOUND, 5 SCANNING, 6 CONNECTING, 7 NOT A DIAL, 8
WAITING, 9 OTHER PROTOCOL, 10 CONNECTED, 11 DEGRADED, 12 LOST. The counters
line comes once a second while linked: EVENTs and detents in the second,
the round trip from a STATE to the first EVENT that echoes it (the link's,
plus up to 200ms until the Dial's next EVENT), the turn tracker's repeated, skipped,
stale and glitch packets, EVENTs refused for their form and dropped before
INFO, panel packets written, and events the Bluetooth LE queue dropped.

## The faces

The display shows what the knob acts on. `shared/dial` draws each face from
the panel's packets (SCREEN, NAV, VALUE_META, VALUE, LIVE_MOTOR, LIVE_SERVO,
STATE and SCALE) and from the Dial's own state: bound or not, the link, its
RSSI and its supply. It draws with the panel's rasteriser (`shared/gfx`),
the panel's fonts and the dark palette of `shared/theme/ui_theme.c`, into one
RGB565 frame of 240 x 240 pixels. The images on this page are that code's
render on a computer, from the fixed models in `test/host/dial_models.h`;
`tools/render_dial.py --check` holds them to the current render in CI.

Every face has the same furniture:

| Element | Where | What |
| --- | --- | --- |
| title tag | middle row 42, 20px tall | the panel screen's name in the 8x16 face on the accent, in the 6x12 face when 8x16 would leave radius 101 (12 to 14 cells); dimmed while the link is lost; a title wider than 6x12 holds is cut |
| state pill | middle row 66, 19px tall | `SAFE` in a dark well with a thin edge, or `ARMED` on the red fill of the panel's band, with the run clock (`0:42`, from 1h `1h05`) on MOTOR & ESC; in the 10x20 face, in the 8x16 face when the icons beside it would leave radius 101; none until STATE or LIVE has come on the link |
| link bars | 6px left of the pill | 4 bars, 3px wide: 4 at -60dBm or more, 3 at -70dBm, 2 at -80dBm, 1 below; amber while the panel marks the link DEGRADED; none while not connected |
| battery | 6px right of the pill | 18 x 9px, filled from 3,300 to 4,200mV; a dash while the reading is unknown; `USB` in its place while the reading is unknown and a USB host reads the port, where the row has room |
| press hints | middle rows 183 and 197, from row 176 down, below the bottom cells | what a press and a hold do here, in the 8x16 face |

A line is drawn in the largest font of its chain in which its ink lies
inside radius 100 of the display's center at its height, wrapped onto the
lines its block allows. A line that fits in no font drops its last part,
parts being two spaces apart, until the rest fits; a part with a digit is
dropped whole, so no number is ever shown in part. `test_dial_fit` holds
every string of every face, in English and in German and with every field
at its ends, inside radius 100, inside its cell, inside the rows a repaint
clears for it, out of every cell's clear rectangle but its own, and off
every other string.

### The readings: MOTOR & ESC and SERVO

![MOTOR & ESC, ARMED](img/dial-motor-armed.png)
![MOTOR & ESC, SAFE](img/dial-motor-safe.png)
![SERVO, ARMED](img/dial-servo-live.png)

Six readings in three rows of two equal cells of 78 x 31px, the columns at
x 76 and 164, the rows at y 100, 133 and 166, every cell inside radius 100.
A cell holds the reading's name in the 8x16 face, dimmed, and below it the
value in the 10x20 face with its unit in the 8x16 face, both in the
reading's colour. A reading without its valid bit shows `--`. While the
bench is SAFE the values are drawn at half strength and the first hint line
reads `ARM ON THE PANEL` in amber.

| Face | Readings, in order | Hints while ARMED |
| --- | --- | --- |
| MOTOR & ESC | throttle, speed, voltage, current, power, ESC temperature | `PRESS: 0%`, `HOLD: DISARM` |
| SERVO | commanded angle, measured angle, pulse, the rail's voltage, current and power | `PRESS: CENTER`, `HOLD: DISARM` |

Around the cells runs one ring per reading, in the grid's order, the first
outermost: radius 118 inward at a pitch of 3px to 103, 3px outside the
cells' circle. A ring is 1px wide and antialiased: the pixel whose center
lies at distance d from the display's center takes the ring's colour with
coverage clamp(1 - |d - r|, 0, 1). The arc runs from 12 o'clock clockwise
over the reading's share of its full scale; the rest of the circle is the
track, the reading's colour mixed 22% onto the background. The full scales
come from the panel's SCALE packet:

| Reading | Colour | Full scale |
| --- | --- | --- |
| throttle | ACCENT | 100% |
| speed | RPM | SCALE `rpm`: the run's peak, else the plot's full scale |
| voltage | VOLT | SCALE `mv` |
| current | CURR | SCALE `ca`, by magnitude |
| power | POWER | SCALE `mv` x `ca` |
| ESC temperature | TEMP | 120°C |
| commanded angle | ACCENT | -`travel` to +`travel`: the center is half a ring |
| measured angle | MEASURED | -`travel` to +`travel` |
| pulse | ACCENT | `us_min` to `us_max` |
| rail voltage, current, power | VOLT, CURR, POWER | SCALE `rail_mv`, `rail_ca`, their product |

A full scale of 0, or no SCALE since the connect, leaves its ring at the
track; so does a reading without its valid bit.

### A list and a value

![A list on SETUP](img/dial-navigation.png)
![A value being set](img/dial-value-set.png)

A list (NAV) shows the row before the focused one, the focused row in the
20x36 face between the accent's corner brackets, the row after it, and
`4 / 9`. Up to 24 rows show as ticks on the rim over 270°, the focused one
in the accent; a longer list shows its place as a ring at radius 112.
Hints: `PRESS: OPEN`, `HOLD: BACK`.

A value (VALUE_META, VALUE) shows the number in the 32x44 numeral face with
its unit, the range (`0 TO 60`), the step and the value on entry
(`STEP 1  WAS 5`) and one ring at radius 118 from the minimum to the
maximum. A range too wide for its line is left out; a step line too wide
drops `WAS` first. The number and the range turn
amber when the panel refused the last turn at a limit. Hints in SET mode:
`PRESS: KEEP`, `HOLD: CANCEL`; before it: `PRESS: SET`, `HOLD: BACK`.

### The link and the bind

![LINK LOST, connected](img/dial-link-lost.png)
![LINK LOST, the link ended](img/dial-link-ended.png)
![Waiting for the panel](img/dial-waiting.png)
![Not bound](img/dial-bind.png)
![A screen the knob does nothing on](img/dial-other.png)

500ms without a packet from the panel, after one came on this connection,
the Dial sends no EVENT and no keepalive; the panel's clock counts from the
last EVENT, so the panel sees DEGRADED 500ms and LOST 1,000ms after the
last EVENT, and switches an ARMED bench SAFE at LOST. From that 500ms
the face shows `LINK LOST`, `NO TURN IS SENT`, `THE BENCH GOES SAFE` and
`ARM ON THE PANEL` inside a dashed red rim, the title dimmed. The Dial ends
the link 500ms later; the face then shows `LINK LOST`,
`THE BENCH IS SAFE`, `ALL OUTPUTS OFF` and `ARM ON THE PANEL`. Connected
with no packet from the panel yet, or bound and not connected, it shows
`WAITING FOR THE PANEL` and `THE TURN MOVES NOTHING`, with the Dial's name
on the dimmed title tag; no EVENT goes until the panel's first packet.
Packets without a SCREEN yet show `WAITING FOR THE PANEL` alone, with the
pill from STATE when STATE came. Without a bound panel it
shows `NOT BOUND`, its name and address, where to bind it on the panel
(`ON THE PANEL`, `SETUP > WIRELESS`, `SCAN, TAP THE DIAL`) and
`ADVERTISING`. On a screen the knob does nothing on, and on HOME without
list rows, it shows the title, SAFE or ARMED and
`THE TURN MOVES NOTHING HERE`.

The faces' own words follow the panel's language, English or German, from
the SCREEN packet; before the first SCREEN the last language the panel
gave, English after a start. They are the `UI_DIAL_TEXT` entries of
`shared/text/include/ui_text.def`.

### What a change costs

The face task draws every 50ms what changed since the frame before: a
cell, the pill's row, the list or value body, the hints, and of a ring only
the pixels between its old and its new end. Every repaint clears only
inside radius 102, so it never touches a ring, a tick or the rim; the
rings and the ticks are painted onto the background colour, so a repaint
equals the first paint. `test_dial_face` holds a draw of what changed to a
full draw of the same model, pixel for pixel, over sequences of every face.
A damage record collects the rectangles written, at most 8, and only those
go over SPI. The whole frame goes at a face change and every 10,000ms.

| Change | Pixels sent | At 40MHz (arithmetic, not measured) |
| --- | ---: | ---: |
| speed by 300rpm: its cell and its ring's arc | 3,920 | 1.6ms |
| throttle by 1% | 3,968 | 1.6ms |
| the run clock by 1s: the pill's row | 5,696 | 2.3ms |
| five readings at once | 19,040 | 7.6ms |
| a list's focus by one row | 23,152 | 9.3ms |
| the whole frame | 57,600 | 23.0ms |

The ring tables hold every pixel a ring touches, sorted by angle: 8,344
pixels for the six rings, 3 bytes each, 25,032 bytes of const data in
flash. `tools/gen_dial_rings.py` computes them with the arithmetic of
`gfx_ring_build()` and writes `shared/dial/dial_rings.c`; CI runs it with
`--check`, and `test_dial_face` holds the file to `gfx_ring_build()`'s
output pixel by pixel. A full repaint of one ring blends about 1,490
pixels; a move by 1% of a turn at radius 118 about 15. Neither is measured
on the device.

The images come from the computer's math library. The ring tables and the
fonts are the same bytes on the device, but a ring's end angle and the
dashed rim are computed at run time with the device's math library, whose
rounding can differ: the device's antialiasing may differ from the images
by one coverage step.

## The USB console

The console is the USB Serial/JTAG port of the USB-C socket, with the
prompt `dial>` and the log on the same port.

| Command | What it does |
| --- | --- |
| `status` | name, address, firmware and protocol version, the board, the bound panel or `not readable: forget`, the link and its RSSI (received signal strength indication), the connections since the start, the last disconnect's reason and the parameter requests the host refused, the EVENT counts, the click setting, on the K518 the encoder's detents and bounces of each direction, the battery reading, the internal heap free and its lowest since the start |
| `sound on` / `sound off` | the click per detent; the panel's SCREEN packet sets it as well, default ON |
| `forget` | forget the bound panel, as the 10s hold |
| `enc` | the K518 only: the encoder's last 32 raw edges, each as the ms since the edge before, both lines before and after it (GPIO8 first, 1 for high) and how long the level that ended lasted (`+31.25 01>11  GPIO8 low for 31.25ms`), the edges a full ring dropped, and both lines' levels at the call |
| `help` | the commands |

The test build (`RCBENCH_DIAL_HOOKS=ON`) adds the hooks. Each injects as if
the hardware did it. The released image holds none of their code; CI fails
when it does.

| Command | What it does |
| --- | --- |
| `turn <n>` | n detents, -1,000 to 1,000, one every 20ms, each in its own EVENT; GPIO1 (PORT.B G1) goes high for 1ms when that EVENT is handed to the BLE stack. With no link no EVENT goes and GPIO1 stays low |
| `press` | a PRESS gesture |
| `hold` | a HOLD gesture |
| `tap <x> <y>` | a TAP on the glass at x, y, 0 to 239 |
| `batt <mV>` | the battery reading STATUS carries, 2,000 to 5,000mV; 0 takes it back to unknown |
| `drop` | end the link; the Dial advertises again |
| `ping` | an EVENT at once, with the echo of the last STATE's clock |

PORT.B's two pins are named in a different order by the Dial's
documentation and by M5Unified; GPIO1 is the pin by number either way.

## Limits

- The Dial navigates the screens of [Navigation and SET](#navigation-and-set)
  only. On LOGS, FILES, WI-FI, UPDATES, IMU, OUTPUTS' grid view, the
  programmers (KST, Hitec, ESC) and the bench screens' own lists and tabs it
  moves no focus; a HOLD there does nothing on a SAFE bench.
- A list takes focus for 64 items, RESET and SAVE among them; the last rows
  of a longer list are not reached from the Dial.
- A pixel the screen paints in exactly the ring's colour (the accent with
  its lowest bit flipped) under the ring is taken for the ring and put back
  when the ring moves.
- The watermark over a simulated bench blends over the ring; where it does,
  the ring's pixels are left when the ring moves, until the screen repaints
  there.
- The panel's ARMED flag for the loss rule and the scan's refusal is the
  control task's, read by the Bluetooth task; it can be one control pass,
  about 5ms, old.
- LIVE_SERVO carries no reading of a feedback servo's position or current.
- A servo rail fed by PROG 5V has no full scale in SCALE: 0, its rings show
  their track only.
- The panel has no console command that injects a Dial turn or press; the
  Dial's test build does that from the Dial's side.
- The M5Stack Dial's battery voltage is unknown: no source names the pin it
  reaches.
  STATUS carries 0 and its "battery unknown" flag. The charger's state is
  unknown as well.
- The encoder's count falls clockwise on the Dial v1.1; the firmware
  turns it so that clockwise counts up, the protocol's rule. Where in its
  4 counts the encoder rests is not measured. A
  detent moves 3 counts from its center, so an encoder that rests between
  two counts never clicks.
- The touch controller's start-up time after the shared reset is taken as
  300ms, the FT5x06 family's; not measured on this part.
- Whether GPIO46 matters while USB powers the Dial is not confirmed.
- A panic or a software reset on battery probably releases GPIO46 for the
  reset and switches the Dial off; not confirmed.
- `forget`, or the 10s hold, with the bound panel in range: the panel still
  holds the Dial's address, connects again and subscribes, and the Dial
  binds it again. To bind another panel, unbind the Dial on the old one
  first (UNBIND on SEARCH, [Scan and bind](#scan-and-bind)).
- Characters outside ASCII, the degree sign and the German letters draw as
  `?`.
- The flush of a whole frame takes about 23ms at 40MHz (arithmetic, not
  measured). A ring's repaint is not measured on the device.
- The value face shows no category: no packet carries one.
- The turn-to-output latency over the air is not measured; the station measures it with the test build once the Dial
  is on its USB.
- The rate of the update over BLE over the panel's
  ESP32-C6 link, the time of an 862kB transfer and a rollback on the Dial
  are not measured.
- The Dial checks the image's kind, chip and segments, not its origin: a
  central in range can offer any Dial image, older ones included, and a
  press installs it.
- No sleep and no backlight steps. Linked to a panel, the M5Stack Dial stays on until
  `OFF` in the switch-off's choice, RST or an empty cell; without one it switches
  itself off after 120s ([Without a panel](#without-a-panel)). Runtime on a cell is not measured.

### Limits of the K518

- Not measured: the detents a turn (24 in Guition's demo code), the width of
  the encoder's pulses in a fast turn, the vibration's strength, the ADC
  against a meter, the deep sleep current, the run current, runtime on a
  cell, the cell's capacity, the TP4055's charge current and charging with
  the slide switch OFF.
- No charge state: STATUS never sets CHARGING, and on USB the cell's
  voltage is unknown.
- With the slide switch ON, a K518 put to sleep by `OFF` keeps drawing from
  the cell, the divider alone about 190µA.
- A hand resting still on the glass for 1s sends HOLD, which disarms an
  ARMED bench on MOTOR & ESC and SERVO LIVE.
- The board revision, V1.0 or V2.0, is not read by the firmware; the
  DRV2605's second probe with GPIO38 high covers the V1.0 enable.
