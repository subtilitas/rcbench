# The display node's screen and the nodes' own settings

<sub>**English** · [Deutsch](Nodes-setup-de.md)</sub>

![The power node's own SETUP: NAME, SCREEN and LIGHT](img/node-setup-list.png)

This page is about the power node with a screen: what its screen shows and what you
set on the node itself. Most of it can stay as it is. If the node is not connected
yet, start here: [The power node](Nodes.md#the-power-node).

## How to open the settings

1. Switch the node off and on.
2. Tap SETUP within 10s.
3. Tap a row and choose the value. PAGE 2, 3 and 4 show more rows.
4. Tap SAVE.

| Row | What you set there | Do you have to? |
| --- | --- | --- |
| NAME | a name of your own, for example for two equal nodes | no |
| BOARD | which measuring board sits in the node: MATEK or XT90; it sets the next three rows | only with a board other than MATEK's |
| SHUNT | the number of the measuring board; the current is right only with it | no, BOARD sets it |
| VOLTAGE FACTOR | by how much the board divides the voltage | no, BOARD sets it |
| CURRENT DIRECTION | whether a load counts as plus | only if a load shows a minus sign |
| INA228 ADDRESS | the address at which the measuring board answers | no, AUTO finds it |
| INA228 RANGE | how finely the node measures the current | no, AUTO fits |
| SCREEN | figures or a curve | as you like |
| LIGHT | a light strip, if you fitted one | no |
| I2C SCAN | nothing; the node looks for the parts that answer | only when you look for a fault |

## Details

This page holds the display node's screens: the meter (the values screen or
the graph screen), the boot splash and the node's own SETUP. It also holds the settings every node keeps itself
(NAME, INA228 ADDRESS, SHUNT, VOLTAGE FACTOR, CURRENT DIRECTION), how the panel writes them over the link, and
how the panel and the node keep the shunt in step. The node's parts,
wiring and packets are on [The sensor nodes](Nodes.md).

| Part | Where |
| --- | --- |
| the meter: values, highest and lowest, touch, formats, drawing, under the host suite | `firmware/node/main/screen/node_view.c` |
| the graph screen's model: windows, columns, axes, PEAK, run clock, Wh and Ah, under the host suite | `firmware/node/main/screen/node_graph.c` |
| the graph screen's layout, texts and drawing, under the host suite | `firmware/node/main/screen/node_gview.c` |
| the 8 TMP1075s: tile order, reads, lost sensors, under the host suite | `firmware/node/main/sensor/node_temp.c` |
| the TMP1075 codec, under the host suite | `shared/sense/tmp1075.c` |
| the splash and SETUP: screens, taps, timers, edits, under the host suite | `firmware/node/main/screen/node_setup.c` |
| their drawing, under the host suite | `firmware/node/main/screen/node_setup_view.c` |
| the words, in English and German, under the host suite | `shared/text/include/node_text.def`, `firmware/node/main/screen/node_text.c` |
| the splash's drawing and the foot row of buttons, shared with the [servo node](Nodes-servo.md#the-boot-splash), under the host suite | `firmware/node/main/screen/node_ui.c` |
| the I2C (Inter-Integrated Circuit) SCAN, under the host suite | `firmware/node/main/common/node_scan.c` |
| the node's own settings and their rules, under the host suite | `firmware/node/main/common/node_store.c` |
| the settings in NVS (non-volatile storage), the writes, CONFIG on STREAM | `firmware/node/main/common/node_set.c` |
| the display task: the screens, the touch, the scan's bus calls | `firmware/node/main/screen/node_disp.c`, `firmware/node/main/sensor/node_pwr.c` |
| the panel's side: CONFIG, NAME and INA228 ADDRESS writes, under the host suite | `shared/node_link/node_cfg_link.c` |
| the shunt's sync rule, under the host suite | `protocols/rcnode/rcnode_cfg.c` (`rcnode_shunt_sync()`) |

## The colours and shapes

The nodes draw with the panel's dark theme: `nui_color()` in
`shared/dial/nui_frame.c` reads the roles of `shared/theme/ui_theme.c`, and
`tools/check_palette.py --check` fails on a colour written in a node's
screen.

| Part | Look |
| --- | --- |
| a card, a graph, a field | two corners cut: it says something |
| a key, a tile, a row that opens | round corners of 8px: it takes a finger |
| the title of a page, `rcbench` | dark on the cyan tag, cut at the top right and the bottom left |
| the choice in force | its word and its edge in cyan |
| SAVE, OK, SETUP, MENU | cyan, dark text: they switch no output on |
| volts, amperes, watts, temperatures | yellow, pink, blue, copper, as on the panel |
| what is on | red with a bolt |
| STOP and an OFF that switches all off | full red, on the press |

## The boot splash



![The boot splash](img/node-splash.png)

After power-on the display node shows the splash for 10s (`NS_SPLASH_MS`,
10,000ms): the product name `rcbench`, the role `POWER NODE`, the node's
own name when it has one, the firmware (`FIRMWARE 0.24.2-rc5`) and
`JuWi made`. A bar along the foot shortens over the 10s. When the 10s end,
the meter shows.

The splash carries a SETUP button of 200 × 52px. A tap on it opens the
node's SETUP. The button is the only way into SETUP and stands for the
whole 10s, whether a panel links or not:

| Event during the 10s | Result |
| --- | --- |
| no tap | the meter at 10s |
| a tap on SETUP, with or without a panel linked | SETUP opens |
| a panel or a phone links | nothing changes: the splash runs on, SETUP stays on offer |

An open SETUP stays open when a panel or a phone connects. The meter, the
graph screen and every other screen have no way into SETUP: a restart
(power off and on) shows the splash again.

The splash and SETUP show English, or German when the last panel linked
wrote LANG German (kept in NVS). `JuWi made` reads the same in both.

## SETUP on the node

![SETUP's rows](img/node-setup-list.png)

SETUP takes taps only: no hold and no swipe. It has four pages of up to
three rows of 48px, over a foot row of three buttons of 96 × 48px; the band
shows the page, `1/4` to `4/4`. Each row edits a copy of the value;
nothing reaches the part or the store before SAVE. All pages edit the
same copy. Every screen of SETUP has BACK as the bottom left button of its
foot row, and every control is 48px high or more.

| Page | Row or button | Value | A tap |
| --- | --- | --- | --- |
| 1 | NAME | the name, or `NONE` | opens the keyboard |
| 1 | SCREEN | `VALUES` or `GRAPH` | opens the choice list |
| 1 | LIGHT | `OFF`, `POWER` or `TEMPERATURE` | opens the choice list |
| 2 | BOARD | `MATEK`, `XT90` or `OWN VALUES` | opens the choice list |
| 2 | SHUNT | the shunt, `200uΩ` | opens the keypad |
| 2 | VOLTAGE FACTOR | the factor, `1.000` | opens the keypad |
| 3 | CURRENT DIRECTION | `NORMAL` or `REVERSED` | opens the choice list |
| 3 | INA228 ADDRESS | `AUTO`, or the fixed address (`0x45`) | opens the choice: AUTO and the INA228s the scan found |
| 3 | INA228 RANGE | `AUTO`, `FINE` or `COARSE` | opens the choice list |
| 4 | I2C SCAN | `TAP TO SCAN`, or `n FOUND` after a scan | runs the scan and lists the answers |
| all | BACK (left) | | leaves; nothing is stored |
| all | PAGE 2, PAGE 3, PAGE 4, PAGE 1 (middle) | | shows the next page |
| all | SAVE (right) | | stores the values and restarts the meter |

**SAVE.** Each value that changed is stored in NVS. A new shunt, voltage
factor or current direction sets the part up again with it; a new address setting ends the binding and starts
the search on it; a new range choice sets the part up again at its
ADCRANGE; a new name goes into the advertising. The highest and
lowest restart. A changed shunt starts the clock of the node's own change,
which the panel reads when it links (below).

**The idle end.** 60s without a tap in SETUP (`NS_IDLE_MS`, 60,000ms) is
BACK: the edits are dropped and the meter shows.

**Advertising.** While SETUP is open, the node does not advertise. No
panel links, and a bench does not see the node. BACK, SAVE and the idle
end start the advertising again.

### NAME

![NAME's keyboard](img/node-setup-name.png)

The keyboard has two pages of keys 32px wide and 48px high. ABC holds
A to Z and DEL. The page key (`123`, then `ABC`) in the foot row shows the
digits page: 0 to 9, `-`, `_`, `.`, SPACE (6 cells), CLR (3 cells) and DEL.
The name has 16 characters at most; DEL takes the last one, CLR all. The
count right of the field reads `11/16`. OK drops the spaces at either end.
An empty name is no name: the node is named `rcbench-pwr-XXXX` then, from
its address. BACK keeps the name before.

![NAME's keyboard, digits page](img/node-setup-digits.png)

### I2C SCAN

![SETUP's page 4](img/node-setup-page4.png)

![I2C SCAN's answers](img/node-setup-scan.png)

The scan asks every 7-bit address of 0x08 to 0x77 once (112 addresses) with
an address byte and a STOP, and no data byte. Only at an answering address
of 0x40 to 0x4F does it send data: a write of 1 byte, the register pointer
3Eh (MANUFACTURER_ID), then a repeated START and a read of 2 bytes; from a
part that answers 5449h, the same with 3Fh (DEVICE_ID). An INA228 answers
die 228h (`ina228_identity_ok()`, the power node's own search, which does
the same). At an answering address of 0x40 to 0x5F without an INA228 it
reads DIEID (0Fh) the same way: a TMP1075 answers 7500h. The pointer
selects the register to read; no register is ever written. Each answer
shows as a chip; an INA228's text is green, a TMP1075's copper. 0x00 to 0x07 and 0x78 to 0x7F are
I2C's reserved addresses and are not asked. With more than 30 answers, 29
show and the 30th cell reads `+N`. AGAIN (bottom right) scans once more; BACK returns to the rows. The
chips are results, not controls.

On the display board the touch controller answers at 0x38 and the audio
codec at 0x18. The scan shares the bus with the sampler of the INA228 and
with the touch; the bus driver keeps the transactions apart. Its effect on
the window's sample count during the scan is not measured.

### INA228 ADDRESS

![INA228 ADDRESS's choice](img/node-setup-addr.png)

AUTO searches 0x40 to 0x4F and takes the first INA228, as the power node
does by default ([The INA228](Nodes.md#the-ina228)). A fixed address asks
that one address only, with the same check, and finds no part at another.
The choice offers AUTO, every INA228 the last scan found, and the fixed
address in force when the scan did not find it. Without a scan the choice
runs one first. The choice shows AUTO and up to 12 chips of 50 × 48px a page. With more
than 12 choices (up to 16 INA228s and the fixed address) a PAGE n button
stands in the foot row's middle slot and shows the next page; the last page
goes round to the first, and every address stays selectable. A
tap picks; AGAIN (bottom right) scans again; BACK keeps the setting.

### BOARD, VOLTAGE FACTOR and CURRENT DIRECTION

![SETUP's page 2](img/node-setup-page2.png)

![BOARD's choice list](img/node-setup-board.png)

MATEK and XT90 write SHUNT, VOLTAGE FACTOR and CURRENT DIRECTION in one pick
([the values](Nodes.md#the-ina228)). The row shows the board whose three values
stand, and OWN VALUES for any others. OWN VALUES changes nothing: set the three
rows for a board that is not in the list. SAVE stores the values.

![VOLTAGE FACTOR's keypad](img/node-setup-factor.png)

The factor's keypad sets the point by itself: the digits 4030 read `4.030`. OK
takes 1.000 to 10.000; another value is refused, and the range turns amber.

![SETUP's page 3](img/node-setup-page3.png)

CURRENT DIRECTION is `NORMAL` or `REVERSED`, with every board: choose the other one
where a load shows a minus sign.

### SHUNT

![SHUNT's keypad](img/node-setup-shunt.png)

The keypad types up to 5 digits. OK takes 50 to 10,000µΩ, the range of
NODE SHUNT on the panel; another value is refused, and `50-10000uΩ` turns
amber. The keys are 76 × 48px in 4 columns and 3 rows; BACK keeps the
shunt before.

### SCREEN, LIGHT and INA228 RANGE

![SETUP's page 1](img/node-setup-list.png)

SCREEN and LIGHT are the display node's own
settings (decisions D7, D14): no panel reads or writes them, and they are
stored in NVS under `screen` and `light` in namespace `node`. INA228 RANGE
is the panel's NODE RANGE ([The INA228 range](#the-ina228-range)): the
same value under the key `range`, which a panel's RANGE write changes too.
A stored value out of range reads as the default, but for SHUNT, VOLTAGE
FACTOR, CURRENT DIRECTION and INA228 ADDRESS ([A shunt or address that cannot be
read](#a-shunt-or-address-that-cannot-be-read)).

| Row | Values | Default |
| --- | --- | --- |
| SCREEN | `VALUES`: the values screen (below); `GRAPH`: the graph screen | `VALUES` |
| LIGHT | `OFF`, `POWER`, `TEMPERATURE`: what the LED strip on IO44 follows | `OFF` |
| INA228 RANGE | `AUTO`, `FINE` (ADCRANGE 1), `COARSE` (ADCRANGE 0 from 82µΩ) | `AUTO` |

A tap on a row opens its choice list of options 48px high; the value in force has its word and its edge in cyan. A tap on a value takes it and shows the page
again; BACK keeps the value in force.

![SCREEN's choice list](img/node-setup-screen.png)

![LIGHT's choice list](img/node-setup-light.png)

LIGHT picks what the LED strip on IO44 follows: [The LED strip](#the-led-strip).

![INA228 RANGE's choice list](img/node-setup-range.png)

## The meter

![The display node without a link](img/node-values.png)

The screen is 320 × 240, landscape. The band at the top (30px) names the
link: `STANDALONE` without one, `CONNECTED` once a central is connected and
subscribed. Under it are three rows of 52px: voltage, current and power.
Each row shows its live value in 32x44 digits and, right of the line, its
highest (a triangle up) and lowest (a triangle down). The foot row holds the
RESET button.

| Value | Shown | Range |
| --- | --- | --- |
| voltage | 2 decimals | 0.00V to 99.99V |
| current | 1 decimal | -999.9A to 999.9A |
| power | 1 decimal under 100W, else whole watts | -99999W to 99999W |

Each value is rounded half away from zero and clamped to its range; units
follow without a space (`12.60V`, `35.2A`, `443W`). The live values are the
mean of the INA228's 20ms windows since the last frame, 5 frames a second
(`NV_FRAME_MS`, 200ms): about 10 windows a frame. A window's power is its
mean voltage times its mean current. The highest and lowest are those of
single windows since the start, the last reset or the last SAVE of SETUP;
they live in RAM and a restart clears them. A window without a sample, or
whose current samples all clipped, counts for nothing. Without a window
since the last frame the values read `--` and the band reads `NO SENSOR`.

![No window from the INA228](img/node-no-sensor.png)

![The stored shunt cannot be read](img/node-not-readable.png)

Only what changed is drawn and sent to the display: a frame with one new
value sends that value's part of its row, not the frame of 153,600 bytes.

### Touch on the meter

| Touch | Does |
| --- | --- |
| a tap on RESET (216, 188, 96 × 48px, foot row right) | resets all six |

Nothing else is a touch function: no hold, no swipe and no tap on a row.
RESET reads `LÖSCHEN` in German. It acts on the release of a tap; the press
ends 60ms after the last touch read, and the touch is read every 20ms. RESET
is no safety action: it clears the highest and lowest on the screen and
nothing the bench acts on.

The FT6336G reports the panel's portrait frame; the firmware turns it for
the landscape screen. That the turn matches the board is unconfirmed: each
tap prints its point on the console (`disp: tap at 260,60: highest and
lowest reset`). `NC_LCD_TURN` 1 in `nc_board_es3c28p.h` turns screen and touch
by 180°.

### Language

The meter's texts are English. While a panel is linked, they follow the
panel's language: the panel writes LANG to CONTROL after INFO on each link
and at each change of its language
([protocols/rcnode](../protocols/rcnode/README.md)). German shows
`VERBUNDEN`, `KEIN SENSOR` and `LÖSCHEN`. Without a link the
meter's texts are English again. The node keeps the last LANG for the
splash and SETUP.

## The graph screen

![The graph screen 1.5s into an F5B run](img/node-graph-peak.png)

SCREEN `GRAPH` shows the last 5.00s of the INA228's 20ms windows as a graph
beside the three values. The images replay an F5B motor run on a 10S pack
(`test/host/f5b_replay.c`): 195.7A 0.402s after the throttle, -24.9A at the
cut.

| Part | Box (x, y, w, h) | Shows |
| --- | --- | --- |
| top bar | 0, 0, 320, 20 | the node's NAME, else `RPN`; the LIGHT chip ([The LED strip](#the-led-strip)); the run clock `mm:ss.s`; the link mark, a filled green dot while a panel is linked, a ring without; the pack's cells, `10S`, after the first run |
| value cards | 4, 24, 116, 34 each, pitch 38 | voltage, current and power: the means of the windows of the last 100ms |
| graph | 126, 24, 190, 112 | current filled and as a line (pink), power (blue), voltage (yellow), gridlines, the PEAK |
| temperature tiles | 4, 144, 36 × 28 each, pitch 39 | IN+, IN-, OUT+, OUT-, SHUNT, FET, BAND, BUCK: each TMP1075's reading in whole degrees (`24C`) on its colour; `--` without one |
| totals | 8, 188, 212, 48 | the run's Wh and Ah; MAX, the hottest reading (`MAX 71C`), `MAX --` without one |
| RESET | 216, 188, 96, 48 | a tap resets the run |

| Value | Shown | Range |
| --- | --- | --- |
| voltage | 2 decimals | 0.00V to 99.99V |
| current | 1 decimal under 100A, else whole amperes | -9999A to 9999A |
| power | whole watts | -9999W to 99999W |
| energy | 2 decimals | 0.00Wh to 9999.99Wh |
| charge | 3 decimals | -999.999Ah to 999.999Ah |

**The graph.** 250 windows on 186 columns, the newest on the right. A
column's current is the highest of its windows, so a single 20ms window
keeps its height; its voltage is the lowest. The axes follow decision D2:

| Axis | Top | Bottom |
| --- | --- | --- |
| current | the first of 50, 100, 200, 300, 500A at or above the highest sample since the reset; it does not shrink in a run | -15% of the top, -30A at 200A |
| voltage | the rest voltage before the run, rounded up to 1V: 41V at 40.26V | the top less 20%: 32.8V at 41V |
| power | the current top times the voltage top: 8,200W at 200A and 41V | 0W on the current's 0A |

Gridlines sit at 0A and every 10A (top 50A), 25A (100A), 50A (200A) or
100A (300A, 500A). PEAK marks the highest current sample of the windows on
the graph since the reset, from 5A up (decision D5). A value off its axis is
drawn at the axis' end.

**The run.** A run starts at the 5th window in a row above 5A, 100ms
(decision D6). Its clock counts from the first of those windows and keeps
counting until the reset; a later motor run does not restart it. Wh and Ah
are the INA228's ENERGY and CHARGE since the run's start, read every 500ms;
before the first run both read 0. The cells are the rest voltage at the
run's start over 4.2V, rounded up (decision D13).

**Temperatures.** rpn carries 8 TMP1075 sensors at 0x48 to 0x4F on the
INA228's bus. The sampler reads one every 55th tick of 1130µs (62.15ms),
so each every 497.2ms: DIEID (7500h) once, then TEMP, 2 bytes, 113µs at
400kHz. Nothing is written; each part keeps its power-on configuration,
continuous conversion every 27.5ms (TI SBOS854F). A reading holds through
2 failed reads; the 3rd in a row (1.5s) shows `--` and asks DIEID again.
A turn while the bus is stuck sends nothing and counts as a failed read.
A part that answers another DIEID is not read. The tiles take these
addresses:

![The graph screen with 7 readings and one lost](img/node-graph-temps.png)

| Tile | Address | Place on rpn2 |
| --- | --- | --- |
| IN+ | 0x48 | unknown |
| IN- | 0x49 | unknown |
| OUT+ | 0x4A | unknown |
| OUT- | 0x4B | unknown |
| SHUNT | 0x4C | unknown |
| FET | 0x4D | unknown |
| BAND | 0x4E | unknown |
| BUCK | 0x4F | unknown |

| Colour | Temperature |
| --- | --- |
| blue (`UI_C_POWER`) | 24C and below |
| green (`UI_C_OK`) | 35C |
| amber (`UI_C_WARN`) | 50C |
| red (`UI_C_DANGER`) | 70C and above |

Between two stops the colour is linear. The power node's INA228 search
also asks 0x48 to 0x4F; it takes only MANUFACTURER_ID 5449h with die 228h,
so it never binds a TMP1075 and writes none.

**Touch.** A tap on RESET (216, 188, 96 × 48px, foot row right) resets the
run: PEAK, clock, Wh, Ah, the current axis, and the cards' highest and
lowest. Nothing else is a touch function: no hold, no swipe, no tap on the
graph or the cards. The totals stand left of RESET in the foot row.

**Frames.** The graph screen draws a frame every 100ms (decision D3), the
values screen every 200ms. Each frame draws the graph box; the cards, the
clock and the totals only when their text changes.

![The graph screen at rest](img/node-graph-idle.png)

![The graph screen, the stored address cannot be read](img/node-graph-not-readable.png)

![The graph screen 0.6s into an F5B run](img/node-graph-run.png)

## The LED strip

![The graph screen with LIGHT POWER 1.0s into the F5B run](img/node-graph-light.png)

rpn's J403 carries 28 WS2812B LEDs at 160 LED/m. The display node drives
their DIN from IO44 (RXD0 on the P2 socket, through R38 100Ω): G, R, B
order, 800kHz. SETUP's LIGHT picks what the strip follows; the top bar's
chip shows it.

**Data line level.** rpn buffers the data line: U403, a TI SN74LV1T125DBVR
on +5V_DISP, takes IO44 through J401 pin 4 (10kΩ pull-down R411) and drives
STRIP_DIN (J403 pin 2) through R410 330Ω. The input's high threshold is
2.0V at VCC 4.5V to 5.5V, so IO44's 3.3V drives it. The output's high level
is VCC - 0.1V: 4.1V to 4.7V at +5V_DISP of 4.2V to 4.8V. The strip runs
from the same rail, so its threshold of 0.7 x VDD is 2.9V to 3.4V and the
margin is 1.2V to 1.3V. The values are from the schematic and the TI data
sheet; none is measured.

| LIGHT | Strip | Chip |
| --- | --- | --- |
| `OFF` | one all-off frame, then IO44 is let go: the RMT (Remote Control Transceiver) channel deleted, IO44 an input with its pull-down | `LIGHT:OFF` (German `LICHT:AUS`), grey (92, 102, 114), white text |
| `POWER` | the newest 20ms window's power over the run's peak window power; share 0 below a peak of 100W, before the first run and for power at or below 0W | `LIGHT:PWR` (German `LICHT:PWR`) |
| `TEMPERATURE` | the hottest TMP1075 with a reading, 24C to 70C (decision D8); all off without a reading | `LIGHT:TEMP` (German `LICHT:TEMP`) |

**Colour.** The share runs 0 to 255. The colour goes from teal
(26, 217, 242) at 0 to orange (255, 89, 20) at 255 along
u = (share / 255)^0.8; the brightness from 38 (15%) at 0 to 255 at 255,
linear (decision D4). Each byte is colour x brightness / 255. The chip
takes the colour before brightness, so it stays readable while the strip
is dim. Its text is near black (3, 6, 10) or near white
(242, 246, 250), whichever has the higher WCAG 2.x (Web Content
Accessibility Guidelines) contrast ratio on the face: 5.95:1 at the
lowest over the 256 ramp colours, 11.84:1 on teal, 6.47:1 on orange,
5.37:1 (white) on the OFF grey. The chip's text follows the screen's
language; the longest, `LIGHT:TEMP` and `LICHT:TEMP`, is 10 characters,
60px at 6 x 12, the chip's full width.

![The graph screen with LIGHT TEMPERATURE at 71C](img/node-graph-light-temp.png)

**The 0.80A cap** (decision D11). The estimate per LED is
2,100µA + (g + r + b) / 255 x 20,000µA (decision D12). With S the sum of
the frame's 84 bytes, the frame may hold S at most 9,450:
(800,000µA - 28 x 2,100µA) x 255 / 20,000µA, floored. A frame above it has
every byte b replaced by floor(b x 9,450 / S). `node_strip_show()` runs
this on its own copy of every frame, right before the transmit, in every
mode: `ls_limit()` (the scaling and its check), then `ls_check()` once more
on the bytes that go. The check recomputes the estimate from the bytes and
sends a frame above 800,000µA all off. Nothing else in the firmware calls
the transmit (`test/tools/test_strip_seam.py`); `test_node_strip` records
every frame a fake of the hardware would send, a crafted full-white frame
and 200,000 random frames among them, and finds none above 800,000µA.

| Frame | S | After the cap | Estimate |
| --- | --- | --- | --- |
| full white | 21,420 | each byte 112, S 9,408 | 796,683µA |
| orange at 255 | 10,192 | bytes 236, 82, 18 (R, G, B) | 796,683µA |
| teal at 38 | 1,988 | unchanged | 214,722µA |
| all off | 0 | unchanged | 58,800µA |

Uncapped full white is 1,738,800µA.

**Timing.** The task `strip` updates the strip every 40ms, 25 times a
second (decision D3), at priority 3: over `disp` (2), so a display frame
of up to 50.5ms of SPI does not hold an update back, and under the BLE
tasks (6) and `pwr`. Its stack is 3,072B. Each update reads LIGHT, takes
the inputs under the values' lock (`node_vals_light()`), builds and sends a
frame;
`rmt_transmit()` queues the frame and returns. The RMT channel runs at
20MHz with DMA (direct memory access) into a buffer of 1,024 symbols
(4,096B); without a DMA channel it takes one RMT block of 48 symbols.

| Symbol | High | Low |
| --- | --- | --- |
| bit 0 | 0.40µs | 0.85µs |
| bit 1 | 0.80µs | 0.45µs |
| reset | none | 300µs |

A frame is 672 bits, 840µs, plus 300µs of reset: 1.14ms, 2.9% of the
40ms.

**Start.** At power-on and after every reset `strip` sends one all-off
frame, in every LIGHT value: the WS2812B keep their last colours as long
as their 5V stays, so a reset of the display node's ESP32-S3 alone leaves them
lit.
LIGHT `OFF` then lets IO44 go after that frame. The channel goes only
after an all-off frame went out: a failed one, the start's included, is
sent again every 40ms while LIGHT stays `OFF`, without a limit. Meanwhile
`strip` shows `IO44 driven`, `fails` counting up by 25 a second, and
`frame` and `cap` of the last frame that did go out. A change in SETUP takes
effect at the next update after SAVE.

**Going down.** Before the node sleeps, switches off or restarts, the
strip goes dark: CONTROL OFF and SLEEP from a linked panel or any other
central, the console's `off` and `sleep`, and every restart (the firmware
update's restart and any other `esp_restart()`, through ESP-IDF's
shutdown handler) first send an all-off frame and wait until it went out,
up to 3 tries of at most 10ms each. Then the RMT channel stops and IO44
is an input with its pull-down, so DIN does not float. When all 3 tries
fail, the node logs it and still sleeps, switches off or restarts; the
strip may then keep its last frame, at most 0.80A, until its 5V goes. A
panic, a watchdog reset and a brownout run no handler: the strip stays as
it was until the next start's all-off frame.

**The bench.** The strip is no output of the bench. It stays as set while
a panel is linked and ARMED and takes no part in STOP (decision D15).

**Console.** `strip` prints the strip's state; `strip white` sends full
white for 10s through the same cap, for the board check below. The line
shows the format with the figures of share 128 worked out from the ramp;
`n` stands for the free stack, which is not measured.

```text
node> strip
mode POWER, share 128, frame 579271µA, cap PASS, shows 1520, fails 0, white off, IO44 driven, stack free nB
```

| Field | Meaning |
| --- | --- |
| mode | `OFF`, `POWER`, `TEMPERATURE`: LIGHT at the last update |
| share | 0 to 255; -1 while the strip is dark |
| frame | the estimate of the last frame sent, µA |
| cap | the last frame: `PASS` (unchanged), `SCALED`, `OFF` (the idle current alone reaches the cap), `REFUSED` (the check sent it all off) |
| shows, fails | frames sent since the start; frames the RMT did not take |
| white | `strip white` runs |
| IO44 | `driven` while the RMT channel holds it, `let go` with LIGHT OFF; `, down` after the strip went dark for a sleep, an off or a restart |
| stack free | the least free stack of `strip` so far |

**Board check of the draw (B1).** The cap rests on 20,000µA a channel and
2,100µA a LED idle. The strip's real draw is not measured. On rpn with
the strip on J403:

1. Put an ammeter into the 5V line of J403.
2. On the console: `strip white`. For 10s the strip shows the capped
   full white, bytes of 112.
3. Read the current. The estimate is 796.7mA; above 800mA the constants
   `LS_I_CH_UA` and `LS_I_Q_UA` in `shared/ledstrip/include/ledstrip.h`
   are low.
4. Set LIGHT OFF and read the idle current of the 28 LEDs (estimate
   58.8mA).

## The settings over the link

Every node keeps its own NAME; the power node also its INA228 ADDRESS, SHUNT,
VOLTAGE FACTOR and CURRENT DIRECTION. A node without a screen (the C6-Zero power node and the balance
node) takes them from the panel: SETUP > WIRELESS, POWER NODE or BALANCE
NODE ([Screens](Screens-setup.md#wireless-the-power-node)).

![WIRELESS on the POWER NODE entry](img/setup-wireless-pnode.png)

| Panel row | Entry | Values | A press |
| --- | --- | --- | --- |
| Node name | POWER NODE, BALANCE NODE | the node's name; `rcbench-pwr-XXXX` without one; `NOT LINKED`; `OLD FIRMWARE` | opens the name keyboard on the name; OK writes NAME, an empty name clears it |
| Node role | POWER NODE, BALANCE NODE, ANGLE NODE | the role INFO names, as its entry's name; `NOT LINKED`; `OLD FIRMWARE` | lists the roles the node's image runs; a pick writes ROLE ([The role](#the-role)) |
| INA228 address | POWER NODE | `AUTO`, `0x40` to `0x4F`, `NOT LINKED`, `OLD FIRMWARE` | `<` and `>` step AUTO, 0x40 ... 0x4F, AUTO; each step writes I228, from the value last asked for until the node's CONFIG answers, so two quick steps go two addresses on |
| Board | POWER NODE | `MATEK`, `XT90`, `OWN VALUES`, `ASKING NODE`, `NOT LINKED`, `NODE NEEDS UPDATE` | opens the choice list; MATEK and XT90 set Node shunt, save it and write FRONT ([below](#the-board-values-over-the-link)) |
| Node shunt | POWER NODE | 50 to 10,000uΩ | the panel's setting; the sync below |
| Voltage factor | POWER NODE | 1.000 to 10.000, or as Board without one | opens the keypad; OK writes FRONT |
| Current direction | POWER NODE | `NORMAL`, `REVERSED`, or as Board without one | opens the choice list; a pick writes FRONT |

![The name keyboard on the panel](img/setup-wireless-pnode-name.png)

No node setting changes while the bench is ARMED or a switch to ARMED
waits: the rows read `Set on a SAFE bench only`, a press reads `NO NODE
SETTING CHANGE WHILE ARMED: SWITCH TO SAFE FIRST`, and a write asked while
SAFE waits for SAFE. A node not linked reads `NODE NOT LINKED, ITS SETTINGS DO NOT CHANGE: SWITCH IT ON`; a node built before these settings
reads `THE NODE TAKES NO NAME OR ADDRESS: UPDATE ITS FIRMWARE` (`THE NODE
TAKES NO NAME: UPDATE ITS FIRMWARE` for a balance node). The same texts
show when the request passes the row but the controller refuses it, the
link having dropped in between, say. A write the node refuses reads `THE NODE DID NOT TAKE THE SETTING: SET IT AGAIN`. A NAME or INA228 ADDRESS that waits, or is in
flight, when the link drops is not sent again on the next link: the band
reads `LINK LOST, THE NODE SETTING WAS NOT WRITTEN: SET IT AGAIN`.

Bound node shows the node's name. The panel keeps it in SETUP
(`SET_TEXT_PNODE_NAME`, `SET_TEXT_BNODE_NAME`) while SAFE, so it shows
while the node is away. A node with a name advertises it as its complete
name, so WIRELESS SEARCH lists it by its name (`XT90 MAIN`), also on a
panel built before the name.

### The board values over the link

Board, Voltage factor and Current direction hold the node's own values: the
panel stores none of them. It reads them with FRONT after the node's CONFIG,
while SAFE, and shows `ASKING NODE` until the answer. A change goes to the node at once
and needs no SAVE. The shunt of a picked board is the panel's Node shunt, so the
panel saves it with the pick and the sync writes it to the node. Every value the
node sends is corrected; the panel corrects none.

| Node | Panel | What holds |
| --- | --- | --- |
| with FRONT | with FRONT | the values above |
| with FRONT | built before it | the node's SETUP sets the board; the panel shows the corrected values and has no rows for them |
| built before FRONT | with FRONT | the rows read `NODE NEEDS UPDATE`, a tap reads `THE NODE KNOWS NO BOARD, ITS VALUES ARE AS MEASURED: UPDATE ITS FIRMWARE`, and the values come as the INA228 measures them: on an XT90 board a quarter of the voltage and a minus sign |

### The role

A node whose image runs two roles switches between them from NODE ROLE on
its entry. The list holds the roles of the node's image, by INFO's board
and CONFIG's image kind (`devimg_node_roles()` in
`shared/devupd/devimg_roles.c`; the node's own table is
`firmware/node/main/common/node_roles.c`, and `test_devimg_board` holds the two
to the same roles for every board an image is built for):

| Board (INFO) | Image kind (CONFIG) | Roles listed |
| --- | --- | --- |
| C6-Zero (1) | 2 `rcbench-node-pwr`, 3 `rcbench-node-bal` | POWER NODE, BALANCE NODE |
| ES3C28P (2) | 4 `rcbench-node-display` | POWER NODE alone: no list |
| 1.85 (3) | 6 `rcbench-node-ws185` | POWER NODE, ANGLE NODE |
| 1.69 (5) | 8 `rcbench-node-ws169` | POWER NODE, ANGLE NODE |
| C6-1.47 (4), [discontinued](Nodes.md#the-discontinued-c6-147-node) | 7, older releases | POWER NODE, ANGLE NODE |

- A tap without a list says why on the band: `NODE NOT LINKED, ITS SETTINGS DO NOT CHANGE: SWITCH IT ON`, `OLD FIRMWARE` for a node whose
  CONFIG names no image kind, `THIS NODE'S FIRMWARE HAS ONE ROLE ONLY: NOTHING TO CHOOSE`.
  While ARMED the row is locked, as the other node settings are.
- A pick of another role writes ROLE (0x0C) while SAFE. The band reads
  `THE NODE RESTARTS AS BALANCE NODE AND MOVES THERE`. The node keeps the
  role in NVS and restarts in it about 200ms after the write.
- A pick is refused while the new role's entry has another node bound:
  `BALANCE NODE HAS ANOTHER NODE BOUND: UNBIND IT THERE FIRST`.
- Once the node's INFO names the new role on the same address, the panel
  moves the node: the new role's entry takes its address and its own name
  and switches ON, the old entry unbinds it, both are saved, and the band
  reads `THE NODE IS NOW UNDER BALANCE NODE`. The move waits while ARMED
  and while a switch to ARMED waits.
- A node keeps its role while a pack is on the power node's XT60 or a
  firmware update runs. It says so on its console only: the panel's
  entries stay as they are, and the band shows no refusal.
- The update image follows the image kind, not the role
  ([Building and flashing](Nodes.md#building-and-flashing)). UPDATES
  sends no image to a node in the ANGLE role; its row there names the version
  and `BY USB`. Switched to POWER, the 1.85
  and the 1.69 take their image on POWER NODE's row, which reads 1.85 NODE
  FIRMWARE and 1.69 NODE FIRMWARE for them.

### The packets

| Write or packet | Bytes | Does |
| --- | --- | --- |
| CONFIG (0x08) | 1 | the node sends RCNODE_T_CONFIG on STREAM at once and after each change on this link |
| NAME (0x09) | 17: op, 16 bytes NUL padded | the name; "" clears it |
| I228 (0x0A) | 2: op, 0 AUTO or 0x40 to 0x4F | the INA228 ADDRESS; power role only |
| RANGE (0x0B) | 2: op, 0 AUTO, 1 FINE, 2 COARSE | NODE RANGE; power role only |
| ROLE (0x0C) | 2: op, 1 POWER, 2 BALANCE, 4 ANGLE | NODE ROLE; the node restarts in the role |
| SHUNT (0x07) | 3 | the shunt, and the value both ends agree on |
| FRONT (0x28) | 4: op, bit 0 reversed, the factor in 0.001 (0 reads) | VOLTAGE FACTOR and CURRENT DIRECTION; power role only; the node then sends RCNODE_T_PWR_FRONT at once and after each change on this link |
| RCNODE_T_PWR_FRONT (0x04) | 10 | bit 0 reversed, the factor in 0.001; 0 when it cannot be read |
| RCNODE_T_CONFIG (0x32) | 30 | flags (bit 1: the node keeps NODE RANGE, bits 2-3 its choice), address setting, shunt, agreed shunt, the age of the node's own change in s, the name |

The layouts are in [protocols/rcnode](../protocols/rcnode/README.md). A
stored name out of range reads as no name.

## A shunt or address that cannot be read

Under a wrong shunt every current is wrong by the shunts' ratio, under a wrong
factor every voltage is, and AUTO in place of a fixed address can find another
part. A stored SHUNT, INA228 ADDRESS or VOLTAGE FACTOR with its CURRENT
DIRECTION that NVS does not give back, or that is out of range, has no default
for that reason; the default stands only where none was ever stored. NVS drops a
damaged record and answers that there is none: a missing shunt beside a stored
agreed shunt counts as not readable. For INA228
ADDRESS and VOLTAGE FACTOR a second record marks that one was stored. An erase of all of NVS, or the
loss of the flash page that holds the records, reads as never stored: 200µΩ,
AUTO, 1.000 and NORMAL, as on a new node. Until a value that is not readable is written again, the
power node sends none:

- the windows carry no sample, no current and no voltage, and no
  `RCNODE_WF_ONLINE`, `RCNODE_WF_NO_ADDR` while the address is the one not
  read and `RCNODE_WF_NO_FRONT` while the factor is; the accumulators' packet carries no flag;
- STATUS carries the sensor state `RCNODE_SENSOR_UNPROBED` (1) without
  `RCNODE_ST_SENSOR`; a pack at 5V or more still sets `RCNODE_ST_PACK` and
  holds the node awake and in its role;
- CONFIG carries 0 for the shunt and the agreed shunt, and AUTO for the
  address, and RCNODE_T_PWR_FRONT 0 for the factor. INFO names the 200µΩ the node measures with.

The node's screen shows dashes with `SHUNT NOT READABLE`, `ADDRESS UNREADABLE` or
`FACTOR UNREADABLE`, and the row in SETUP reads `NOT READABLE`. A SAVE without
a new value for the row leaves it as it is.

![Shunt and factor cannot be read](img/node-setup-not-readable.png)

A panel writes its own NODE SHUNT to the node by itself once the bench is
SAFE, as for every shunt that differs. The address waits for a hand: INA228
address of the node on the panel, where the first step gives `AUTO`, or the
node's SETUP. The factor waits for a pick at Board or a value at Voltage factor.
The panel reads `NODE SETTING UNREADABLE` meanwhile and refuses
an ARM that reads BENCH; Node INA228 names which of them is lost, and with
the shunt alone the address shows and steps as before ([The switch to ARMED](Nodes.md#the-panel)). A panel
built before that text reads `NO INA228 ON THE NODE`, shows no value and
refuses the ARM as well. A node that starts again in a run without such a
setting ends the run as a dropout longer than 300ms does.

## The shunt in step

The panel's NODE SHUNT and the node's own SETUP both set the shunt. The
last change wins. The node keeps two values: the shunt in force, and the
shunt both ends last agreed on (`shunt_agreed`), the value of the last
SHUNT write. A change on the node's SETUP moves the shunt and keeps the
agreed value; a SHUNT write sets both. CONFIG carries both, and the time
since the node's own change in s (`shunt_age_s`), or none when the node
made none since its start.

After INFO on each link the panel writes CONFIG and holds every SHUNT
write until CONFIG comes. Then `rcnode_shunt_sync()` decides, with the
panel's setting, the node's shunt and agreed value, the node's age and the
time since the panel's setting changed:

| Panel's setting against agreed | Node's shunt against agreed | Result |
| --- | --- | --- |
| the same | the same | nothing |
| changed | the same | the panel writes SHUNT with its setting |
| the same | changed | the panel takes the node's shunt into NODE SHUNT, then writes SHUNT with it, so the node marks it agreed |
| changed to the node's value | changed | the panel writes SHUNT with it, so the node marks it agreed |
| changed | changed to another value | the younger change wins; a change of unknown age is older than any known one; equal ages, or two unknown, go to the node |

The panel's age is known from the first change of NODE SHUNT after the
panel's start; a change from before the start counts as unknown. The
node's age stops at 65,534s (18.2h), and the panel's counts no further:
two changes older than that are equal, and the node's value stays. The
node's age is known from its own change to its next restart. So a change
made on the node's SETUP right before a link wins over a panel value set
in an earlier session, and a NODE SHUNT changed after the node's change
wins over it.

None of this runs while the bench is ARMED or a switch to ARMED waits; it
runs at the next SAFE. The take into NODE SHUNT asks a save. The meter of
a run reads INFO's shunt: the INFO read again after each SHUNT
write waits while the bench is ARMED or the meter's run is live.

**A CONFIG that does not come.** The panel asks CONFIG a second time when
none comes within 2000ms (`NCL_WAIT_MS`) of the first ask's answer. With
none 2000ms after the second, the node is treated as one built before
CONFIG (below), and the panel writes SHUNT by INFO's rule. A CONFIG that
comes after that is decided again by the table above, also when the
panel's value is the one already written: a node-side change it carries
is taken back into NODE SHUNT and written to the node. A node on a link
with an MTU (maximum transmission unit) under 33 cannot send the 30 bytes
of CONFIG at all; on it, INFO's rule overwrites a node-side change.

**Older ends.** A node built before CONFIG refuses it with ATT error 0x13;
the panel then writes SHUNT whenever INFO names another shunt. A
panel built before CONFIG never writes it, so the node never sends
RCNODE_T_CONFIG to it; INFO keeps its 20 bytes. Such a panel writes SHUNT
whenever INFO names another shunt: it overwrites a node-side change.

## The INA228 range

NODE RANGE on the panel's POWER NODE entry picks the INA228's ADCRANGE.
The node keeps it (NVS namespace `node`, key `range`) through restarts; a
stored value other than 0, 1 or 2 reads as AUTO. The panel shows the
node's choice from CONFIG and writes RANGE at each step while SAFE. The
node's own SETUP shows it as INA228 RANGE on page 3; a SAVE there stores
it under the same key, and the next CONFIG carries it to the panel.

| Choice | ADCRANGE | Use |
| --- | --- | --- |
| AUTO (default) | 1 while 40.96mV over the shunt reaches 500A (50 to 81µΩ), else 0 | 500A on any shunt that reaches it |
| FINE | 1 (±40.96mV, 78.125nV a step) | the finest step: the MATEK's 200µΩ to 204.8A at 0.39mA |
| COARSE | 0 (±163.84mV, 312.5nV a step) from 82µΩ; 1 below, where 0 passes the driver's 2000A | the widest range |

The figures are the INA228 datasheet's (SBOSA20, Table 7-9), 2^19 steps
each way; a CURRENT step is the ADC step over the shunt.

| Shunt | AUTO | FINE | COARSE |
| --- | --- | --- | --- |
| 50µΩ | 819.2A, 1.5625mA | 819.2A | 819.2A (ADCRANGE 1) |
| 81µΩ | 505.6A, 0.9645mA | 505.6A | 505.6A (ADCRANGE 1) |
| 82µΩ | 1,998.0A, 3.8110mA | 499.5A | 1,998.0A |
| 125µΩ (rpn2: 4 x 500µΩ) | 1,310.7A, 2.5mA | 327.68A, 0.625mA | 1,310.7A |
| 200µΩ (MATEK) | 819.2A, 1.5625mA | 204.8A, 0.39mA | 819.2A |
| 500µΩ | 327.68A, 0.625mA | 81.92A, 0.156mA | 327.68A |
| 10,000µΩ | 16.384A, 0.03125mA | 4.096A, 0.0078mA | 16.384A |

On 125µΩ at AUTO, 499A, 500A and 501A read unclipped within one 2.5mA
step (`test_node_pwr_sens`); at FINE they clip at 327.68A. A change of
the ADCRANGE sets the part up again, which clears CHARGE and ENERGY. INFO
names the ADCRANGE in force (20 bytes, protocol 1); the windows carry µA
the node scaled; the panel reads INFO again after CONFIG names another
choice and converts CHARGE and ENERGY and sets the clip bound with it.
NODE INA228 shows the full scale in force: `0x40, 125uΩ 1310A`.

| Node | Panel | What the panel shows |
| --- | --- | --- |
| with NODE RANGE | built before | right current, charge and energy at the range INFO names; no NODE RANGE row; the node keeps its choice |
| built before NODE RANGE, with CONFIG | with NODE RANGE | NODE RANGE reads `OLD FIRMWARE`; a step shows `THE NODE KEEPS NO RANGE CHOICE: UPDATE ITS FIRMWARE` and sends nothing; NODE INA228 shows the node's range |
| built before this range rule (ADCRANGE 1 always) | with NODE RANGE | as above; 327.68A on 125µΩ, past it the full scale marked clipped |

## Safety

- The node has no part in the bench's STOP: the panel's STOP and the
  IOmcu's act on their own outputs, and nothing on the node's splash or
  SETUP reaches them.
- SETUP opens only from the splash's button, within 10s of power-on, and
  the node does not advertise while SETUP is open, so no bench reads a node
  whose settings are being edited. A panel that links later does not end an
  open SETUP.
- The panel writes no node setting while ARMED, and takes none.
- The I2C SCAN writes no register: its only data bytes are the 1-byte
  register pointers 3Eh and 3Fh at answering addresses of 0x40 to 0x4F.
- A stored name out of range reads as none; a shunt or an address that cannot
  be read stops the values.

## Current limitations

- The strip's draw is not measured (board check B1): the cap's 20mA a
  channel is the figure it is set to; WS2812B datasheets give 12mA to 20mA.
- IO44's level from power-on to the first all-off frame is not measured.
- A panic, a watchdog reset or a brownout leaves the strip lit with its
  last frame, at most 0.80A, until the next start's all-off frame: those
  resets run no shutdown handler. The same holds when all 3 all-off tries
  before a sleep, an off or a restart fail.
- The stack of `strip` (3,072B) is not measured on a board: the node's own
  calls take 368B at the deepest (`-fstack-usage`), ESP-IDF's RMT set-up
  and log calls are not counted. `strip` prints the free stack.
- The tile order follows the mock-up, not the rpn2 schematic (decision
  D9), which is not read: which place each address measures is unknown.
- A TMP1075 that resets reads 0C until its first conversion ends, 27.5ms
  later; a read in that time shows 0C for up to 497.2ms.
- The graph screen on the ES3C28P is not measured on a board: the time to
  draw and send a frame at 10 frames a second, and the `disp` task's stack
  with the graph's drawing.

- A panel built before CONFIG overwrites a shunt changed on the node's
  SETUP at its next link.
- The panel's INA228 ADDRESS writes at each step: stepping from AUTO to
  0x4F writes 16 times, and the node searches anew at each.
- Two panels that link to the same node in turn swap the shunt: the
  agreed value is the node's, one for all panels. When panel A wrote 500
  and panel B holds 300 from its own earlier change, B's link reads its
  own setting as changed and the node's as not, and writes 300; A's next
  link does the same with 500.
- A link with an MTU under 33 carries no CONFIG: the panel falls back to
  INFO's rule after the two asks, 4000ms, and overwrites a node-side
  change.
- The splash, SETUP and the scan on the ES3C28P are not measured on a
  delivered board: the touch's turn, the scan's time on the bus and its
  effect on the sampler.
