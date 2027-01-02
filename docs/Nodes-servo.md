# The servo node's screen

<sub>**English** · [Deutsch](Nodes-servo-de.md)</sub>

![The servo node's screen with 3 places: the curve of the current at the top, one tile per place below](img/node-srv-3.png)

The servo node(9x) has a small touch screen of its own. It shows how much current
every servo draws, and lets you switch everything off. There is little to operate
there: you set things on the panel.

If the node is not connected yet, start here:
[The servo node](RemoteServo.md#connect-it-once).

## What you can do on the screen

- **Read:** Every tile is a place, S1 to S9. It shows voltage, signal and current.
  Tap a tile for more values.
- **Switch off:** RAIL OFF takes the voltage from all servos at once. The rail is the
  common plus of all 9 places.
- **Confirm switching on:** If the node asks, hold the button for 2s.
- **Set:** After switching on, the MENU button is there for 10s. Behind it are BOND
  (pair the panel), LANGUAGE, BRIGHTNESS and RESTART.

If you miss the 10s, switch the node off and on.

## Details

The servo node's ES3C28P ([The servo node](Nodes.md#the-servo-node)) shows
the outputs of the IOmcu it polls on its 320x240 touch screen: board 3,
the Core2350B, or board 4, the servo node(9x)'s RP2354B. The screen reads
the pages of [The link to the Core2350B](Nodes.md#the-link-to-the-core2350b)
and writes one register page only: POWER, to switch the servo rail and
each port's power ([The rail](#the-rail)). A central's channel writes add
POWER RAIL_MV, PASS SOURCE, PASS_STAT RESET and CHANNELS
([The channel stream](#the-channel-stream)). The code is
`firmware/node/main/servo_screen/node_srv_view.c` (model, layout, texts),
`node_srv_draw.c` (drawing), `node_srv_rail.c` (the rail's state, reasons
and refusals), `node_srv_touch.c` (touch), `node_srv_spl.c` (the boot splash),
`node_srv_menu.c` (MENU and its pages), `node_srv_uiset.c` (the screen's
own settings), `node_ui.c` (the splash and the foot row the
display node's screens share) and `node_srv_disp.c` (the `sdisp` task);
all but the last run in the host suite and in
`tools/render_node.py`, which draws the pictures on this page.

The servo node with board 4 is the servo node(9x). In file names, commands
and code it is `rsn9`: `rcbench-iomcu-rsn9-install.uf2`, `rsn9 status`,
`IOMCU_BOARD=rsn9`.

## The boot splash

![The boot splash 3.8s in](img/node-srv-splash.png)

After every power-on and restart the screen shows the splash for 10s
(`NUI_SPLASH_MS`, 10,000ms), as the display node does
([The boot splash](Nodes-setup.md#the-boot-splash)): `rcbench`, the role
`SERVO NODE`, the node's advertised name, `FIRMWARE <version>`, `JuWi
made`, and a bar along the foot, 8px high, that shortens over the 10s. The
button `MENU` is 200x52px at x 60, y 164. A tap on it opens
[MENU](#menu), which is the only way into it. The layout, the colours and
the drawing are the display node's (`node_ui.c`).

| Event during the 10s | Result |
| --- | --- |
| no tap | the overview at 10s |
| a tap on `MENU`, with or without a panel linked | MENU; BACK there goes to the overview |
| a panel or an app connects | nothing: the splash stays, an open MENU stays open |
| POWER is read and the rail or a port reads on, or a RAIL ON is under way, whether or not the other pages are read | the overview at once, so `RAIL OFF` is at hand |
| the ARM card | covers the splash; the splash shows again when the card closes, if time is left |

The display node ends its splash when a panel links. The servo node does
not: a phone pairs while BOND is open, and BOND needs MENU while a central
connects. After the 10s the overview has no MENU button: MENU opens again
after the next power-on or restart. The splash shows English, or German
when the LANGUAGE choice or the linked panel says so ([LANGUAGE](#menu));
`JuWi made` reads the same in both.

**An image that is not complete.** The servo role starts only with its part
of the Bluetooth LE service, the gate that takes STOP and judges every other
write by the link's bond (`node_srv_ble.c`). Without it `node_role_start()`
refuses the role: HEARTBEAT and the gate of RUN's MOSFET are driven low, the
link to the Core2350B, Bluetooth LE and the console do not start, the log
names the reason, and the screen shows it until the node is flashed over USB.
A servo write that no gate takes is answered with ATT error 0x0E, not with
success.

![FIRMWARE NOT COMPLETE: all outputs stay off](img/node-srv-bad-fw.png)

## The overview

![The servo node with 3 outputs on PASS-THROUGH](img/node-srv-3.png)

| Part | Box | Content |
| --- | --- | --- |
| band | y 0 to 22 | `SERVO NODE` from x 8, `SERVO NODE(9x)` once IDENTITY reads board 4; no button; the link dot and `LINKED`, `STANDALONE`, `PANEL LOST`, `STOP` or `IOMCU LOST` from x 180; the state pill at x 256, 60x14: `SAFE`, `ARMED` in red, `FAILSAFE` in amber. A paired panel that sent its name (SRV_WHO) shows by it, such as `rcbench-1A2B`, left of the pill in place of the link word, and from x 8 under STOP or PANEL LOST |
| graph | x 4, 312 wide, from y 26 to 4px above the tiles | each active output's current over 10s, one colour per output (cyan, yellow, leaf green, pink, violet, brown, blue, teal, white for S1 to S9: none is the green, amber or red of a state), below y 34; the scale's top 1A, 2A, 3A, 5A, 10A, 20A or 30A, the first at or above the largest sample |
| rail strip | the graph's top, y 28 to 52 | the RAIL button at x 6, 104x24; from x 116 the rail's state and its voltage, below it the reason or VIN; right the active outputs' current together ([The rail](#the-rail)) |
| tiles, 1 to 3 active | one row 62px high, 312px, 154px and 155px, or 102px wide | `S<k> PT` (PASS-THROUGH) or `S<k> BN` (BENCH) and `>`, the voltage, pulse out, the current, `PK` and the peak |
| tiles, 4 to 9 active | 3 a row, 40px high, 102px wide, 3px gaps | label and `>`, voltage, pulse out, current |

The graph is 144px high with 0 to 3 active outputs, 123px with 4 to 6 and
80px with 7 to 9. The tiles end 4px above the screen's foot.

![One active output: one tile of 312px](img/node-srv-1.png)

An output is active by the IOmcu's own rule for the rail: its SOURCE on
PASS is PASS-THROUGH (board 3, and board 4 from protocol 4.46), a slot of OUTPUTS or OUTPUTS_HI is
bound to its pin, or a programming port of PROG with a function other
than NONE holds its pin (`S3 PG`, a programming session or the port's
pulse; a port refused in FLAGS holds none). SOURCE BENCH, every channel's at board 3's start, is not active
by itself; board 4 starts its free channels in PASS-THROUGH
([The default source on board 4](#the-default-source-on-board-4)): as delivered it shows all 9 tiles. An inactive output has no tile and no trace; the tiles close
up.

The trace is the sense window's mean current, 200 samples. The node reads
WIN_A and WIN_B 50ms after its last read of them, so a 50ms window of the
IOmcu can pass unread: the trace holds the next sample for
it, its maximum is not in the peak, and the channel view counts these
windows beside PEAK (`PEAK (3 SKIPPED)`) until the next reset. The peak is
the highest window maximum read since the last reset. After a new IDENTITY the
trace and the peaks start again empty.

![6 active outputs, ARMED, S6's port without power](img/node-srv-6.png)

A port whose PORT_ON bit is clear shows `PWR OFF` in amber in place of its
voltage, `OFF` where the label leaves no room for it (`S3 BD1200` on a
102px tile). A PASS-THROUGH output whose receiver input is lost shows
`RX LOST` in place of its pulse. A throttle (a DShot or bidirectional
DShot slot, or, once CHAN_CFG has been read, a slot with any channel of
its range whose ROLE is the throttle) has no
trace: its label carries the protocol (`S3 D600`, `BD300`, `D1200`, `PPM`,
`PWM`),
the pulse's place the THROTTLE in force (`42%`) and the current's place
the speed from BENCH (`12340rpm`, `--rpm` without one).

![9 active outputs, ARMED, S3 a DShot600 throttle, S2's receiver lost](img/node-srv-9.png)

With no active output the tile area reads `NO ACTIVE OUTPUT` in amber.
Before the IOmcu is taken, and after each IDENTITY taken until every page
the screen reads has been read again, it reads `WAITING FOR THE IOMCU`;
the pages read before that IDENTITY are cleared. While the IOmcu is lost
it reads `IOMCU LOST: NO READINGS`, whatever the pages last held.

![No active output](img/node-srv-none.png)

## The channel view

![The channel view of S2](img/node-srv-chan.png)

A tap on a tile opens the channel view of that output: its name and GPIO
(`S2 GP18`), its source (`PASS-THROUGH` in cyan, `BENCH`,
`PROGRAMMING PORT` or the throttle's protocol in amber), and in two columns pulse in and pulse out, the input's
frame rate and the frames missed since PASS_STAT's last reset, current
and peak, voltage and port power (`ON` in red with a bolt while the rail is on and plain without it, `OFF` in amber). A throttle shows THROTTLE in place of
pulse out and SPEED in place of current. Board 3, and board 4 from
protocol 4.46, measure both pulses; board 4 before 4.46 shows the pulse
its PWM slot is commanded to while ARMED (CHAN_CFG's MIN_US plus the
command's share of MAX_US - MIN_US) and `--` for pulse in, frame rate and
missed frames. An output that goes inactive
while its view is open returns the screen to the overview.

The foot row of the channel view is 48px high and holds three buttons, 96px
wide, at x 8, 112 and 216, with their bottom edge at y 236: `BACK` (a tap
returns to the overview), the output's RAIL button and its PORT button. A
label too long for 96px breaks at its colon (`HOLD 2s:` over `RAIL ON`).

## Touch

Every action is a button with its word on it, 48px tall or more on the
splash, in MENU and on the channel view's foot. A touch anywhere else does
nothing: the title, the graph and the card's text are no target, and no
hold acts off a button. No screen opens or leaves by a swipe or a drag.

| Touch | Does |
| --- | --- |
| the splash: a tap on `MENU` (200x52px) | opens [MENU](#menu) |
| a tap on `BACK`, the foot row's first button (96x48px) of the channel view and of every page of MENU | the channel view and MENU: the overview; BOND, NODE INFO, LANGUAGE and BRIGHTNESS: MENU |
| a tap on a tile (its label ends in `>`) | opens its channel view |
| a press on `RAIL OFF` or `PORT OFF` | switches the rail or the port off on the press, and ends a CONNECT, a LEAVE and a run of the panel on this node ([Safety](Safety.md)) |
| a hold of 2s on `HOLD 2s: RAIL ON` or `HOLD 2s: PORT ON` | switches it on when the hold fires; the button's bar fills from 300ms |

`BACK` shows its word and its edge in cyan from the press on it to the release, and acts on
the release. On BOND it is grey and takes no tap while the number
comparison runs or waits for the panel. The FT6336G is read
every 20ms on the board's I2C bus (IO16 SDA, IO15 SCL, 400kHz). A press
starts on the first read that sees a finger and ends 60ms after the last
one that did; a press that ends before the hold is a tap. The hold fires
on the first read 2000ms or more into the press, while the finger is
down, once. Tap and hold are stationary: a finger that moves more than
12px from where the press started in x or y makes it a moved press, which
neither taps nor holds. A moved press that reaches 40px down with 40px or
less sideways closes the ARM card and does nothing else. MENU's buttons
act inside their boxes; the other buttons' touch zones reach 4px past
their edges, not into the band. The controller reports one point: a second
finger on the glass is not seen, and the first finger's press goes on.

## MENU

![MENU: SAFE with everything off](img/node-srv-menu.png)

MENU is reached from [the splash](#the-boot-splash). It covers the screen under the band with 6 buttons, 154x48, 2 a row, and `BACK` at the foot (96x48px at x 8, as on the display node's SETUP):

| Button | Does |
| --- | --- |
| `BOND >` | opens [BOND](#bonding), on the tap |
| `NODE INFO >` | opens NODE INFO, on the tap |
| `LANGUAGE >` | opens LANGUAGE, on the tap; the choice in force under the word |
| `BRIGHTNESS >` | opens BRIGHTNESS, on the tap; the level under the word |
| `RESET PEAKS`, `HOLD 2s` | resets every output's peak when the hold fires; the button's bar fills from 300ms |
| `RESTART`, `HOLD 2s` | restarts the node when the hold fires; grey with `SAFE, ALL OFF FIRST` unless the node is SAFE, the IOmcu's pages are read, the rail is off and not asked for, and every port is off |

![RESET PEAKS 1.2s into its hold](img/node-srv-hold.png)

![Board 4 ARMED with the rail on: RESTART grey](img/node-srv-menu-busy.png)

The hold only posts the request. The control task (`srv`) judges the
live state when it takes the request: SAFE, the IOmcu's pages read, the
rail off and not asked for, no ON waiting, every port off and no ARM card
open. If one fails, it logs `srv: RESTART refused` with the reason and the
node keeps running. Otherwise it owes POWER's rail and every port OFF,
refuses every ON, ARM and RUN after that, and restarts the ES3C28P once the
IOmcu answers the OFF: 100ms at the earliest, 500ms at the latest. The
restart switches nothing on: the rail and the ports stay off until a
screen or a central switches them on again.

![NODE INFO](img/node-srv-info.png)

NODE INFO shows, read only: the node's advertised name, its firmware, the
board from IDENTITY, the node's own Bluetooth LE address, the IOmcu's
protocol and firmware from IDENTITY (`FW 0.24.2-rc3`, `-rc?` from an IOmcu before protocol 4.50), the link with the paired panel's name and the language in force
with its source. A value not known yet reads `NOT KNOWN`.

The last row, `IOMCU HEARTBEAT`, tells whether the IOmcu accepts the
heartbeat the node drives. `SEEN`: the IOmcu's STATUS is read and its FAULTS
bit 4 (`LINK_FAULT_HEARTBEAT`) is clear. `NOT SEEN`: the bit is set, so the
IOmcu answers RAIL ON and ARM with `NOT_ARMED`; the wire from the node's
heartbeat output to the IOmcu's heartbeat input is the first place to
check. `---`: STATUS is not read since the last IDENTITY, or the IOmcu is
lost. The IOmcu calls the line alive after 4 intervals of 4ms to 150ms, so
the row reads `NOT SEEN` for the first intervals after a start. The
phone's `NODE HEARTBEAT` shows the node's own output (`RCNODE_SF_BEAT`) and
is independent of this row.

The servo frame carries the row in two flags (`RCNODE_SF_HB_KNOWN` 0x0800
and `RCNODE_SF_HB_SEEN` 0x1000): both clear `---`, `HB_KNOWN` alone
`NOT SEEN`, both `SEEN`. A node without the flags sends both clear.

![LANGUAGE: FROM THE PANEL in force](img/node-srv-lang.png)

LANGUAGE has 3 buttons, 312x48: `FROM THE PANEL`, `ENGLISH` and
`DEUTSCH`. A tap takes that choice at once on every page and saves it.
The choice in force has its word and its edge in cyan. The line right of `BACK` names the
linked panel's language, or `NO PANEL LINKED: ENGLISH`.

![BRIGHTNESS at 75%](img/node-srv-bright.png)

BRIGHTNESS has `-` and `+`, 96x80 each, either side of the level, and `BACK` at the foot. A tap
steps the backlight by 25% between 25% and 100%, at once, and saves it; at
25% `-` and at 100% `+` are grey and do nothing. No step turns the
backlight off. The ES3C28P's backlight pin (IO45, high on) carries a 5kHz
PWM (pulse-width modulation) from the ESP32-S3's LEDC (LED controller)
with a 10-bit duty; 100% is a constant high, and the saved level applies
at the start.

The two settings live in NVS (non-volatile storage), namespace `srvui`:
`lang` (0 FROM THE PANEL, 1 ENGLISH, 2 DEUTSCH) and `bright` (25, 50, 75 or
100). A missing or unknown value loads as FROM THE PANEL and 100%.

## The rail

![Board 4, ARMED, the rail on at 5.02V](img/node-srv-rail-on.png)

The rail strip shows the servo rail as the POWER page reports it:

| State | Board 3 | Board 4 (protocol 4.44 and later) | Colour |
| --- | --- | --- | --- |
| `RAIL OFF` | RAIL 0, TRIPPED 0 | STATE 0 (OFF) | grey |
| `RAIL STARTING` | the screen's RAIL ON under way (the PD mini's step and wait) | STATE 1 to 7 or 9 (the start's steps, HOLD) | amber |
| `RAIL ON <V>` | RAIL 1, the PD mini's output voltage | STATE 8 (RUN), RAIL_V | red, behind a bolt |
| `RAIL FAULT` | a TRIPPED bit set | STATE 10 (FAULT) | red |

Below the state the strip writes why: on board 4 REASON by name
(`PORT NOT FOUND`, `PORT STILL LIVE`, `INA LOST` and the 23 others), with
the port where the page names it: `CRIT S3` from the CF bit in TRIPPED,
`PORT NOT FOUND S9` from PORT_WANT against the port check's found bits.
On board 3 the TRIPPED words: `OVERCURRENT S<k>`, `CRIT ALERT`,
`SWITCH THERMAL`, `SENSE LIMIT`, `RAIL STOPPED`, joined by commas. RAIL 1
with the PD mini's output off writes `PD MINI OFF`. Without a reason the line is VIN (board 3 the
PD mini's input, board 4 VIN_MV). The names come from
`shared/link/link_pw_names.c`, the table the servo node(9x) firmware's console uses
too.

![Board 4, the rail stopped: PORT NOT FOUND S9](img/node-srv-rail-fault.png)

The RAIL button reads `RAIL OFF` while RAIL is 1, while the screen's RAIL
ON is under way, and on board 3 while the PD mini the screen switched on
is on; otherwise `HOLD 2s: RAIL ON`. While the pages wait after an
IDENTITY or the IOmcu is lost, the button offers no ON: it reads
`RAIL OFF` while POWER reads RAIL 1, a RAIL ON is under way, or POWER is
not yet read, and otherwise `RAIL`, which does nothing. The channel view repeats the RAIL button in
its foot row, and beside it the port's button: `HOLD 2s: PORT ON`,
`PORT OFF`, or `NO PORT SWITCH` (no FITTED bit, board 3 or a board 4
without the switch), which does nothing. An ON acts after a completed 2s
hold, never on the press, and its button is an outline in green; an OFF acts on the press: `RAIL OFF` is full red, `PORT OFF`, one port of the rail, an outline in red. A hold does what its
press started on: a press on `RAIL OFF` or `PORT OFF` is no ON when the
button changes under the finger. A change of the link (STANDALONE, PANEL LOST, STOP, the IOmcu lost
or a new IDENTITY) ends the press running: its hold does not fire.

![Board 4's channel view of S2, its port off, 1.2s into its hold](img/node-srv-port.png)

| Button | Board 4 | Board 3 |
| --- | --- | --- |
| RAIL ON | RAIL 1 | 1: SUPPLY read; OUTPUT 1 with the page's SET_MV and SET_MA in one frame, refused on the node when the page is not enabled, the PD mini silent, or a set point is 0; skipped when the PD mini is on already. 2: wait until SUPPLY reads ON within -300mV and +150mV of SET_MV on 2 samples at least 100ms apart, 2500ms at most. 3: RAIL 1 |
| RAIL OFF | RAIL 0 | RAIL 0, then SUPPLY OUTPUT 0 when the screen switched the PD mini on |
| PORT ON | IOmcu 4.45 or later: `PORT_SET` with the port's bit; older: PORT_WANT read, then written with the bit added | the same |
| PORT OFF | 4.45 or later: `PORT_CLR` with the port's bit, repeated until answered; older: PORT_WANT read, then written without the bit, both again at the next pass when either goes unanswered; refused: PORT_WANT 0, every port off | the same |

RAIL is the master switch of the ports. RAIL OFF keeps the choice of ports: the next
RAIL ON powers the ports that were on. The all-off writes of a STOP, an error or a
loss clear both.

On board 3 a RAIL ON that fails after the PD mini step (refused,
unanswered, the wait run out, a STOP, a loss, a RAIL OFF) switches the PD
mini off again when the screen switched it on, and an unanswered RAIL 1
is followed by RAIL 0. A PD mini the panel switched on stays on for the
screen's RAIL OFF; the all-off writes of a STOP or a loss switch it off
whatever switched it on. When RAIL reads 0 while the PD mini the screen
switched on is on and no RAIL ON is under way (a trip, a clear by the
IOmcu), the node writes SUPPLY OUTPUT 0 by itself. An ON while another ON
is under way, the screen's or a central's, is not sent: it ends refused,
`REFUSED: ON UNDER WAY`, and the first goes on.

Every ON write goes out once and is not repeated. An ON is refused on the
node while the panel is not LINKED (STANDALONE, PANEL LOST, no KEEPALIVE
for 300ms), a STOP is latched, the IOmcu is lost or taken as another
board, or the all-off writes are owed; the ON buttons are grey without a
linked panel. An ON waiting to go out, or waiting for the PD mini, is
dropped at the next pump (1ms) once one of these holds, and an OFF
pressed while an ON is on its way gives the ON up. The IOmcu refuses RAIL
1, a new PORT_WANT bit and SUPPLY OUTPUT 1 without the panel's heartbeat
(NOT_ARMED), SUPPLY OUTPUT 1 also while the SUPPLY wiring waits for flash
(NOT_ARMED), RAIL 1 on board 3 before the critical limits are set (BUSY),
RAIL 1 with a throttle or a BEC on an active port, on board 4 with REASON
set (BAD_VALUE), and a port's bit on a throttle or a BEC (BAD_VALUE).
After a refused POWER write the node reads POWER again before the screen
shows the refusal. A refusal replaces the band's title for 3s:

| Refusal | Band |
| --- | --- |
| no linked panel | `REFUSED: NO PANEL` |
| STOP latched | `REFUSED: STOP LATCHED` |
| IOmcu lost or another board | `REFUSED: NO IOMCU, CHECK CABLE` |
| all-off writes or the screen's OFF owed | `REFUSED: OUTPUTS GOING OFF` |
| board 3: SUPPLY not enabled or the PD mini silent | `REFUSED: NO PD MINI, CHECK WIRES` |
| board 3: SET_MV or SET_MA 0 | `REFUSED: SET PD MINI ON PANEL` |
| another ON under way | `REFUSED: ON UNDER WAY` |
| board 3: SUPPLY NOT_ARMED with the heartbeat running | `REFUSED: SAVE PD MINI ON PANEL` |
| board 3: SUPPLY BAD_VALUE (a programming port holds it, the page off) | `REFUSED: CHECK PD MINI INPUT` |
| board 3: the wait ran out | `REFUSED: PD MINI NOT AT <V>` |
| board 3: the PD mini switched off during the wait | `REFUSED: PD MINI WENT OFF` |
| NOT_ARMED | `REFUSED: CHECK HEARTBEAT, STOP` |
| BUSY, board 3 RAIL | `REFUSED: SET LIMITS ON PANEL` |
| BUSY, otherwise | `REFUSED: IOMCU BUSY, TRY AGAIN` |
| BAD_VALUE, board 4 RAIL with REASON set | `REFUSED: ` and REASON's name |
| BAD_VALUE, RAIL without a REASON | `REFUSED: THROTTLE OR BEC ON A PORT` |
| BAD_VALUE, a port | `REFUSED: THROTTLE OR BEC ON S<k>` |
| BAD_PAGE or another NACK | `REFUSED: NOT ON THIS BOARD` |
| no answer | `REFUSED: NO ANSWER, TRY AGAIN` |
| a central's ON that no run's grant covers ([The panel's grant](#the-panels-grant)) | `REFUSED: ARM NODE FIRST` |
| a port's OFF refused, PORT_WANT 0 written in its place | `S<k> OFF REFUSED: PORTS OFF` |
| PORT_WANT 0, RAIL 0 or SUPPLY OUTPUT 0 refused: the all-off writes | `OFF REFUSED: ALL OFF` |

![A RAIL ON refused: no heartbeat](img/node-srv-refused.png)

On an IOmcu of 4.45 or later the IOmcu adds and clears the port's bit
itself (`PORT_SET`, `PORT_CLR`): nothing is read first, and a bit another
writer changed is never written over. On an older IOmcu the node reads
PORT_WANT directly before each write, never using the screen's copy,
which can be 100ms old, and every PORT_WANT write goes out once, without
the link's retry. Current limitation with an IOmcu older than 4.45:
whatever changes PORT_WANT on the IOmcu between that read's answer and
the write's arrival is written over. A bit the IOmcu cleared in that time
is set again, and on board 4 a programming session's port bit, which
PORT_WANT reads set while the session holds the port, is written back and
taken as a new bit if the session ends in that time. The window is one
exchange long; its length on the ES3C28P is not measured. A bit written
back in an OFF's write can make the IOmcu refuse that write as a new bit;
the OFF is then not lost, but switches every port off (PORT_WANT 0).

The node writes POWER only by the IDENTITY in force. After a lost IOmcu
it reads IDENTITY again before any POWER write. An IOmcu that restarts
into an image older than 4.45 within the 1000ms the node calls a loss
answers `PORT_SET` or `PORT_CLR` with BAD_RANGE: the node stops using
both, reads IDENTITY again before its next POWER write, and a port OFF
refused this way goes out as PORT_WANT 0, every port off. The BAD_RANGE
counts as a loss for the screen: a RAIL ON under way is dropped, a PD
mini the screen switched on stays the screen's and is switched off
(SUPPLY OUTPUT 0) after the new IDENTITY, and the PD mini's wait judges
no SUPPLY that is not read since.

An OFF goes before every read, is repeated until the IOmcu acknowledges
it, and gives way between its writes to the all-off writes and CONTROL,
which switch off RAIL, PORT_WANT and SUPPLY themselves. A refused port
OFF is followed at once by PORT_WANT 0, every port off. A refused
PORT_WANT 0, RAIL 0 or SUPPLY OUTPUT 0 has no safer write after it: the
node switches to SAFE and owes the all-off writes, which take a refusal
as an answer. Otherwise an OFF does not stop the bench and does not
change SAFE or ARMED. A STOP, a lost
panel and a lost IOmcu switch the rail off through the node's all-off
writes ([The servo node](Nodes.md#the-servo-node)), whatever the screen
shows.

## The panel's link

The panel reaches the servo node through the node service of
`protocols/rcnode` ([rcnode](../protocols/rcnode/README.md)). 21 control
writes are the servo role's; the GATT (generic attribute profile) callback
hands them to the `srv` task at once, beside the node task's queue, so a
STOP never waits behind another write (`node_srv_frame.c`). The panel
writes the first four; SRV_PWREP and SRV_POWER are for a central that
switches the rail itself, such as the Android app
([A central's rail switches](#a-centrals-rail-switches)); the panel sends
SRV_POWER for its SERVO NODE screens too. SRV_WINREP to SRV_CMD are the
channel stream and its writes ([The channel stream](#the-channel-stream)).
SRV_TUN carries link frames to the IOmcu ([The page tunnel](#the-page-tunnel)),
SRV_THR a throttle ([A central's throttle](#a-centrals-throttle)), SRV_SUB a
page subscription ([Page subscriptions](#page-subscriptions)), SRV_STALL the
stall stop's rule ([The stall stop](#the-stall-stop)), which the panel
sends for SERVO NODE's TEST, SRV_ACCEPT asks for the ACCEPT card
([The ARM card](#the-arm-card)), SRV_RUN is the ARM of a run on a
node port ([The run grant](#the-run-grant)), and SRV_TRIP sets a
port's critical limit ([Critical limits](#critical-limits)).

A STOP and a SAFE go before every write that came before them
(`node_srv_pump.c`). They are counts beside the `srv` task's queue of 16
operations, as the OFFs are bits beside it, so a full queue loses none of
the three. An ARM, RUN, ACCEPT, card hold or ON that came before the STOP or
the SAFE is dropped: the ARM, RUN and hold with the ARM failed event and
arm_why 2 for a STOP, the ACCEPT with the ARM card event (0x40), so its
central waits for no card, the ON as REFUSED with why STOP 2 or, for a SAFE,
OFF OWED 4. An ON taken before the SAFE came runs on, and a port or the rail
that is on stays on: a SAFE switches neither off. A SETMV, SOURCE, TRIP or
CMD that waits as the STOP is taken is judged as on a stopped link, also
when an ARM follows the STOP. An ARM that came after the STOP is judged by
its own rules ([The ARM card](#the-arm-card)).

| Write | Bytes | Node does |
| --- | --- | --- |
| SRV_KA (0x13), flags 0 | 2 | a KEEPALIVE: LINKED from STANDALONE; the heartbeat edges while the IOmcu answers and the link is accepted |
| SRV_KA, `RCNODE_KA_STOP` (0x01) | 2 | a KEEPALIVE that latches STOP: no edge, the all-off writes |
| SRV_STOP (0x14) | 1 | STOP, latched; drops the ARM, RUN, ACCEPT, hold and ON that came before it |
| SRV_ARM (0x15) | 3 | opens the ARM card with the 16-bit value; only the card's 2s hold on the node arms, except from a bonded central while APP MODE is on, which arms at once ([The ARM card](#the-arm-card)) |
| SRV_SAFE (0x16) | 1 | ARM 0 written at once, no latch; closes the ARM card; drops the ARM, RUN, ACCEPT, hold and ON that came before it |
| SRV_PWREP (0x17) | 1 | `RCNODE_T_SRV_PW` on STREAM beside every frame until the link ends |
| SRV_POWER (0x18) | 4 | byte 1: 1 ON, 0 OFF; bytes 2 and 3: 0x8000 the rail or one port's bit (0x0001 S1 to 0x0100 S9). An OFF as the screen's OFF; an ON judged as the screen's ON |
| SRV_WINREP (0x19) | 2 | byte 1: the stream's period in steps of 50ms, 1 or 2; 0 stops it |
| SRV_KAT (0x1A) | 4 | SRV_KA with the central's clock: byte 1 the flags, bytes 2 and 3 the clock in ms, low 16 bits |
| SRV_SETMV (0x1B) | 4 | byte 1: 0x01 the central's 2s hold came first; bytes 2 and 3: the rail's set point, 800 to 8400mV |
| SRV_SOURCE (0x1C) | 4 | byte 1: OFF 0, PASS-THROUGH 1, BENCH 2; bytes 2 and 3: the channels, bit k S<k+1>, 0x0001 to 0x01FF |
| SRV_PEAKS (0x1D) | 2 | byte 1: 0x01 the node's peaks, 0x02 the IOmcu's PASS_STAT counts |
| SRV_CMD (0x1E) | 19 | 9 commands of 16 bits, S1 first: 0 to 1000 of the channel's travel, 0xFFFF none |
| SRV_TUN (0x1F) | 6 + 13n, 240 at most | the page tunnel: up to 18 link frames to the IOmcu, a KEEPALIVE as SRV_KAT with the same flags and clock |
| SRV_THR (0x20) | 6 | byte 1: seq; bytes 2 and 3: THROTTLE 0 to 10000; bytes 4 and 5: the throttle outputs it drives, bit k S<k+1>. CONTROL THROTTLE while younger than 150ms |
| SRV_SUB (0x21) | 6 | byte 1: slot 0 to 3; byte 2: page; byte 3: offset; byte 4: count 1 to 32, offset + count 32 at most; byte 5: period in steps of 50ms, 1 to 20, 0 ends the slot |
| SRV_STALL (0x22) | 6 | bytes 1 and 2: the channels, bit k S<k+1>, 0 ends the rule; bytes 3 and 4: the threshold, 1 to 32767mA; byte 5: windows in a row, 1 to 20 |
| SRV_ACCEPT (0x23) | 1 | accepts the link of a paired panel at once while APP MODE is on, on a node that takes SRV_GRANT; otherwise opens the ACCEPT card, whose 2s hold on the node accepts it. Ends a latch, arms nothing, switches nothing on |
| SRV_RUN (0x24) | 4 | byte 1: 1 begin, 0 end, 2 begin under the panel's grant, 3 end with a port of the same row to follow; bytes 2 and 3: the ARM value to begin, 0 with 0 and 3, the run's number with 2. A begin without the run's grant opens the RUN card; with the grant of this central and these roles it arms at once; with a number it arms under that grant or is refused, never with a card. An end ends the grant |
| SRV_GRANT (0x26) | 18 | bytes 1 and 2: the run's number, not 0; byte 3: the port, 1 (S1) to 9 (S9); bytes 4 and 5: the ARM value; then 6 set points of 16 bits, 800 to 8400mV, 0 for the unused last ones. The 2s hold on a paired panel for one run of one port ([The panel's grant](#the-panels-grant)) |
| SRV_WHO (0x27) | 17 | the paired panel's name, 1 to 16 characters: the screen names the panel until the link ends |
| SRV_TRIP (0x25) | 4 | byte 1: the port, 0 (S1) to 8 (S9), or 0xFF for the report only; bytes 2 and 3: the critical limit, 0 (the default, 4000mA) or 100 to 4000mA, 0 with 0xFF. POWER `CRIT_MA` of that port, and `RCNODE_T_SRV_LIM` on STREAM until the link ends ([Critical limits](#critical-limits)) |
| LANG (0x06) | 2 | the screen's language, through the node task |

The node takes no other write: ATT error 0x13.

Every 100ms the node sends its state on STREAM as `RCNODE_T_SRV`, 26 bytes,
beside STATUS every 1000ms:

| Field | Content |
| --- | --- |
| panel | `STANDALONE` 0, `LINKED` 1, `PANEL LOST` 2, `STOP` 3 |
| arm | `SAFE` 0, `ARM WAIT` 1, `ARM WRITE` 2, `ARMED` 3, `ARM ASK` 4: SAFE with the ARM card open |
| flags | the heartbeat edges; IDENTITY taken; the IOmcu lost; the screen's RAIL ON under way; the last KEEPALIVE carried STOP; RAIL reads 1; the link accepted; 0x0080 the ACCEPT card waits for its hold; 0x0100 a THROTTLE aged out and its zero is latched ([A central's throttle](#a-centrals-throttle)); 0x2000 the node takes the panel's grant on this link ([The panel's grant](#the-panels-grant)) |
| board, minor | IDENTITY's board (3 or 4) and protocol minor; 0 before IDENTITY |
| faults | STATUS FAULTS |
| tripped, fitted, port_on | POWER TRIPPED, FITTED and PORT_ON, bit k port k |
| PD mini off | bit 14 (0x4000) of bytes 18 and 19, beside PORT_ON: board 3's PD mini is off as read. Clear while it is on, may be on, is held by a port, is being rewired or does not answer, and while SUPPLY is not read or the IOmcu is lost. A node built before this bit never sets it, and board 4 has no PD mini |
| unread | bit 15 (0x8000) of bytes 18 and 19, both boards: STATUS or POWER is not read since the last IDENTITY, or the IOmcu is lost. RAIL, faults, tripped, port_on and rail_mv read 0 then without being off. A node built before this bit never sets it |
| rail_mv, vin_mv | board 4: POWER RAIL_V_MV and VIN_MV; board 3: SUPPLY V_MV and VIN_MV, the PD mini that feeds the rail; 0 unread, and always 0 on board 4 before protocol 4.44 |
| events | since the last frame: STOP taken, KEEPALIVE lost, link lost, IOmcu lost, ARM failed, ARMED, the ARM card closed without its hold, 0x80 a stall stop taken |
| arm_why | byte 25: why the last switch to ARMED failed, 0 to 9 (table below); 0 when none failed |

The IOmcu's fields read 0 until IDENTITY is taken. A frame the queue drops
drops its events with it; the state fields of the next frame stand for
them. The ATT MTU (maximum transmission unit) has to be 29 or more; the
node asks for 247.

The node sets `arm_why` where it raises the ARM failed event (0x10) and
keeps it until its next ARM attempt: an ARM or RUN request, or the hold on
a card. A taken ARM clears it. A restart clears it. A node of an earlier
release sends 0, which a central reads as no reason.

| arm_why | Name | The ARM failed because |
| --- | --- | --- |
| 0 | none | no ARM failed since the restart or the last attempt |
| 1 | NO PANEL | no BLE link, no KEEPALIVE within 300ms, or the ARM card was gone before its hold |
| 2 | STOP | the last KEEPALIVE carries the STOP flag, or a STOP came after the ARM and before the node took it |
| 3 | NO IOMCU | the IOmcu is silent, lost, or not board 3 or 4 at link protocol 4.41 or later |
| 4 | ROLES | the ARM value is neither every role nor a non-empty set of THROTTLE and SURFACE |
| 5 | OFF OWED | the all-off writes have not all been answered |
| 6 | BUSY | a switch to ARMED waits, or other roles are armed |
| 7 | ARM WAIT | the switch waited 300ms for a trusted line and gave up |
| 8 | IOMCU NACK | the IOmcu refused the arming frame or did not take it, or refused CONTROL's ARM while ARMED |
| 9 | NO GRANT | the run named a grant that ended, was never taken, or is for another port or voltage ([The panel's grant](#the-panels-grant)) |

The node's console prints the reason with the event, for example
`srv: ARM failed: SAFE, 7 ARM wait timed out`. An ARM that fails on a node
that is ARMED is an error: the panel latches its STOP, and the alert band
names an IOmcu that does not answer or refuses, a STOP, or firmware that does
not know the run, for example
`NODE'S IOMCU REFUSED ARM: READ FAULTS ON WIRELESS. PRESS STOP, HOLD IT 2s, THEN ARM`; for every other code
it shows `THE SERVO NODE'S ARM FAILED: ALL OUTPUTS OFF. PRESS STOP, THEN HOLD IT 2s, THEN ARM`.
An ARM refused while the ARM card waits latches nothing, and the band asks for
the next one, for example
`SERVO NODE ARM FAILED, NO SAFE LINE TO ITS IOMCU IN 300ms: ALL OUTPUTS OFF. HOLD ARM AGAIN`.

### A central's rail switches

SRV_POWER switches the rail and the ports as the screen's buttons do
([The rail](#the-rail)): an OFF on the write, owed at once and repeated
until the IOmcu answers it; an ON once, judged by the screen's rules. A
central sends an ON only after a 2s hold on its own screen; the node
refuses it on a link without an ARM held on the node's card or taken from
a bonded central in APP MODE ([The ARM card](#the-arm-card)), without a
KEEPALIVE in the last 300ms, with a STOP latched, without the IOmcu, or
while the all-off writes are owed. The end of a central's ON shows on the
node's band as the screen's does (`REFUSED: NO PANEL` and the others).
SRV_POWER arms nothing: on board 4 RAIL 1 needs the heartbeat, which runs
only on an accepted link. A central's ON needs an ARM held on the node's
card on that central's own link. The console's `srv ka on` accepts the
link for the heartbeat and the screen, never for a central's ON, while it
stands and after it ends; the card's acceptance ends with the central's
link (`REFUSED: NO PANEL`).

After SRV_PWREP the node sends `RCNODE_T_SRV_PW`, 24 bytes, beside each
frame, every 100ms, until the link ends. The STREAM's seq counts both
packets.

| Field | Content |
| --- | --- |
| seq_end | counts the ONs that ended and the OFFs refused, the screen's and a central's alike; wraps at 256 |
| result, why, nack, what | the last of them: TAKEN 0, REFUSED 1 (why), NACK 2 (the IOmcu's NACK code), NO ANSWER 3, TIMEOUT 4, SUPPLY OFF 5, PORTS OFF 6, ALL OFF 7; why NO PANEL 1, STOP 2, NO IOMCU 3, OFF OWED 4, NO PD MINI 5, PD MINI NOT SET 6, ON UNDER WAY 7; what 0x8000 the rail or a port's bit, 0x4000 added when board 3's PD mini step ended it |
| want, bec | POWER PORT_WANT and BEC, bit k port k |
| set_mv | board 4 from protocol 4.44: POWER RAIL_MV; board 3: SUPPLY SET_MV; 0 unread |
| state, reason, check | board 4 from protocol 4.44: POWER STATE (0 to 10), REASON and CHECK; board 3 and board 4 before 4.44 (no registers 6 to 12): state 0xFF, reason and check 0 |
| ka_gap_ms | the longest time between two KEEPALIVEs in the last full second, 0 without two, 65535 at most |

The IOmcu's fields read 0, and state 0xFF, until IDENTITY is taken. The
packet does not say who asked for the ON that ended: a central tells its
own end by `what` and by seq_end moving on after its write. The ATT MTU
has to be 27 or more.

### An OFF pressed on the node

An output switched off by `RAIL OFF`, `PORT OFF` or `ALL OFF` on the node's
screen is not switched on again by a central until a person held anew. The
node tells a new hold by its time: a hold of 2s that begins after the press
reaches the node 2000ms after it at the earliest, over any link and from a
panel of any release. The node waits 2500ms (`NSG_OFF_MS`): a hold that ran as
the OFF was pressed arrives after the 2000ms by the way over the link. What
arrives before the 2500ms is refused.

The panel ends its own holds: with the node's next frame that counts the press
(every 100ms) every 2s hold that runs on the panel ends without a command, and
so does one begun in the 500ms after it. The band reads `The hold ended: an OFF
was pressed on the servo node. Hold again.`

| What arrives after the press | Result |
| --- | --- |
| SRV_POWER ON for the output within 2500ms | refused, why 4 (OFF OWED) |
| the same while the grant of a run stands, the panel's or the RUN card's | refused until the next grant, however long the run goes on |
| SRV_GRANT for the port within 2500ms: the next port of a row, or a hold that ran at the press | refused |
| a tunnel WRITE of KST ENTER or REBOOT, Hitec POWER, ESC wire ENTER or YGE ENTER, while a programming port's output is kept off | CLOSED 5; CLOSE, LEAVE and ABORT pass |
| SRV_SETMV above the set point in force, while a run's grant stands, after `RAIL OFF` or `ALL OFF` | refused, why 16 |
| the THROTTLE | goes to 0 with the press; each SRV_THR after it is taken as 0. Freed by an ARM, it starts with an SRV_THR of 0 |

`RAIL OFF` and `ALL OFF` count for the rail, all 9 ports and the THROTTLE,
`PORT OFF` for its port and for a THROTTLE that port carries. The THROTTLE is
free again with an ARM or a RUN card held on the node, or with a bonded
central's SRV_ARM 2500ms after the press or later. The panel sends 0 from then on
in a motor run too, and the band reads `THE MOTOR STAYS AT 0: AN OFF WAS
PRESSED ON THE SERVO NODE. GO SAFE, THEN ARM AGAIN`. The grant stands and the
node stays ARMED, so no STOP is latched. An ON held on the node's own screen
is taken at once.

Current limitations:

- Without a run's grant a panel that does not read bits 14 and 15 of the frame can go on with a CONNECT or
  a set-up and ask an ON more than 2500ms after the press: that ON is taken.
- With a panel up to release 0.24.1-rc7 a hold that ran at the press ends as an
  error with STOP, and its motor stays at 0 without a reason shown.
- A panel that does not read the bits does not end its hold either. The node refuses that hold's
  SRV_GRANT within 2500ms, and the panel latches STOP; an SRV_GRANT that got no
  answer for 1000ms is sent again and can arrive later: it is taken.
- Without a run's grant SRV_SETMV is judged as before: a raise switches
  nothing on.
- An ARM or an ON held on another central within the 500ms after the press is
  refused once, or leaves the THROTTLE at 0: hold again.
- The frame does not name the output of the press. The panel takes it for the
  motor's when the rail reads off, a port of the motor goes off within 500ms or
  was off before with the throttle over 0, or the node's outputs are not read:
  a `PORT OFF` of another port then takes the motor to 0 too. With the throttle
  at 0 and the motor's port off before the press the node holds 0 and the panel
  gives no reason.

### The channel stream

After SRV_WINREP the node sends every channel's last window and the
inputs' counts on STREAM until the link ends (`node_srv_win.c`). It fills
them from the pages the poll reads: PASS and SENSE_WIN_A/B every 50ms,
PASS_STAT every 500ms, POWER every 10ms on board 4 from protocol 4.44
([The pages it reads](#the-pages-it-reads)). STREAM's seq counts these
packets as it counts the frames: one number across `RCNODE_T_SRV`,
`RCNODE_T_SRV_PW`, `RCNODE_T_SRV_WIN` and `RCNODE_T_SRV_PASS`, taken only
for a packet that goes out. The panel counts a gap in it as a lost
packet; STATUS has its own seq.

| Packet | Bytes | Every | ATT MTU |
| --- | ---: | --- | ---: |
| `RCNODE_T_SRV_WIN` (0x52) | 124 | 50ms (WINREP 1) or 100ms (WINREP 2) | 127 or more |
| `RCNODE_T_SRV_PASS` (0x53) | 62 | 500ms, while the IOmcu serves PASS_STAT | 65 or more |

`RCNODE_T_SRV_WIN`:

| Bytes | Field | Content |
| --- | --- | --- |
| 0-5 | header | type 0x52, the STREAM's seq, the node's µs clock |
| 6-7 | num | the packet's number on this link, from 0, modulo 65536: a number missing at the central is a packet the radio lost |
| 8-9 | swin | the IOmcu's sense window, SENSE_WIN_A WINDOW |
| 10-11 | active | bit k: S<k+1> active (PASS-THROUGH, a bound OUTPUTS slot, or a programming port with a function) |
| 12 | state | `RCNODE_T_SRV`'s arm field, 0 to 4 |
| 13 | flags | 0x01 a sense window closed; 0x02 swin as in the last packet; 0x04 the IOmcu serves PASS; 0x08 LAPPED, 0x10 SESSION, 0x20 STALL, 0x40 NO CAPTURE (PASS FLAGS); 0x80 IDENTITY taken and the IOmcu not lost |
| 14-15 | ka_ms | the clock of the last SRV_KAT, 0 before one |
| 16-17 | ka_age_ms | ms from that SRV_KAT's arrival to this packet, 65535 at most |
| 18-19, 20-21 | lost, glitch | PASS LOST and GLITCH, bit k input k |
| 22-23, 24-25 | have_i, have_v | bit k: the window holds current samples, voltage samples |
| 26-29 | src, clip | bits 0-17: 2 bits a channel, S1 at bits 0-1: OFF 0, PASS-THROUGH 1, BENCH 2; 0 without PASS. Bits 18-26: bit 18+k, S<k+1>'s window holds a current sample at an end of the meter's range (SENSE_WIN CLIP_HI or CLIP_LO), a sample the mean and highest mA leave out; set also without the have_i bit when every sample clipped |
| 30 | op_seq | the channel writes that ended (SETMV, SOURCE, PEAKS, a refused or failed CMD, a change of SRV_THR's verdict), wrapping at 256 |
| 31-33 | op, op_res, op_why | the last of them: its op; TAKEN 0, REFUSED 1, NACK 2, NO ANSWER 3; with REFUSED the reason below, with NACK the IOmcu's NACK code |
| 34-123 | 9 channels, 10 bytes each, S1 first | mean mA (signed), highest mA (signed), mean mV, OUT µs, IN µs of the window; 0 without samples, a pulse 0 for none or lost |

Board 4 before protocol 4.46 has no PASS: flags bit 0x04 is clear, src,
lost, glitch and IN read 0, and OUT is the pulse the channel's slot is
commanded to while ARMED. Every IOmcu field reads 0 until IDENTITY is
taken and while the IOmcu is lost.

`RCNODE_T_SRV_PASS`: header, PASS_STAT GLITCHES (16 bits), then 9 inputs
of 6 bytes, IN1 first: PERIOD µs, MISSED (65535 at most), FRAMES (modulo
65536).

The channel writes, and who may make them. The gate is SRV_POWER's ON
rule: an ARM held on the node's card on this Bluetooth LE link (the
console's `srv ka on` never counts), a KEEPALIVE within 300ms without
STOP, the IOmcu answering, no all-off write owed. Every OFF goes
without it.

| Write | Taken | Refused (op_why) | IOmcu write |
| --- | --- | --- | --- |
| SRV_SETMV, lower or equal | always | NO IOMCU 3; NO RAIL 7: not board 4 at protocol 4.44 or later, or POWER not read yet | POWER RAIL_MV |
| SRV_SETMV, higher, rail off | the gate | the gate's reason 1 to 4 | POWER RAIL_MV |
| SRV_SETMV, higher, RAIL 1 or the node's RAIL ON under way | the gate and byte 1's hold flag | HOLD 6 | POWER RAIL_MV |
| SRV_SOURCE OFF | always | NO IOMCU 3; NO PASS 8: no PASS page or PASS not read yet | PASS SOURCE 0 to 8, the other channels as read |
| SRV_SOURCE PASS-THROUGH or BENCH | the gate, SAFE | the gate's reason; ARMED 5: the node or the IOmcu ARMED | as SOURCE OFF |
| SRV_PEAKS 0x01 | always | | none: the node's screen resets its peaks |
| SRV_PEAKS 0x02 | the gate, PASS | the gate's reason; NO PASS 8 | PASS_STAT RESET 1 |
| SRV_CMD | the gate; CHAN_CFG and CHAN_CFG_HI read; a CMD younger than 150ms when its turn comes | the gate's reason; NO BENCH 9: no channel of it is SOURCE BENCH with a non-throttle slot bound; STALE 10 | CHANNELS or CHANNELS_HI, the slot's first channel, one link frame for up to 4 neighbouring registers |

A refused SRV_THR stays the named operation for 3 packets, at 1 step 150ms.
Of the operations that end meanwhile the last is named after them, under
the next op_seq; a newer verdict on SRV_THR is named at once, and an
operation named since then ends the one that waited. The first
refusal of each run is named, also when the run before ended with the
same one.

The gate's reasons: NO PANEL 1, STOP 2, NO IOMCU 3, OFF OWED 4. The IOmcu
takes SOURCE while SAFE only: a SOURCE OFF while ARMED reaches it and is
refused there (op_res NACK, BUSY). On an IOmcu without PASS (board 4
before 4.46) every bound non-throttle channel takes CMD. The node queues
up to 8 SETMV, SOURCE and PEAKS writes and ends a ninth at once as NO
ANSWER; a CMD replaces the one before it and goes to the IOmcu at most
every 20ms. A CMD taken whole is not counted in op_seq. The IOmcu takes
SOURCE's 9 registers in more than one link frame: a SOURCE that ends with
a NACK or no answer may stand in part, so the next SOURCE waits until PASS
was read again and builds on what the IOmcu holds. A CMD's age is judged
again before each of its link frames, and a frame is not sent again after
150ms: a CMD that turns 150ms old part way sends no further frame, keeps
the frames already taken and ends REFUSED, STALE 10. A CMD that is not
written leaves the IOmcu's last command in force. The writes give way to
CONTROL, the screen's OFF and the all-off writes as the poll's reads do.

Rates, computed from the packet sizes: 124 bytes x 20/s = 2,480B/s,
`RCNODE_T_SRV_PASS` 124B/s, `RCNODE_T_SRV` 260B/s, STATUS 20B/s; with
SRV_KAT (4 bytes x 20/s) from the panel. Whether the radio carries 20
packets of 124 bytes a second (measurement M1 of the plan) and the round
trip of SRV_KAT's clock (M2) are not measured on hardware. WINREP 2 halves
the stream to 10 packets a second.

### The page tunnel

SRV_TUN lets a central read and write the IOmcu's pages through the node
(`node_srv_tun.c`, `node_srv_tunq.c`). One write carries up to 18 link
frames; the node answers on STREAM with `RCNODE_T_SRV_TANS`, 9 + 13n
bytes, one answer frame per frame run. The layout is in
[rcnode](../protocols/rcnode/README.md#the-page-tunnel). An SRV_TUN is
also a KEEPALIVE: its flags and its clock count as an SRV_KAT's, the STOP
flag included, and the KEEPALIVE is taken before the batch.

The node holds one batch. It runs the frames in order, one exchange of
its own on the UART per turn of the `srv` task, after the channel writes
and before the poll's next read; CONTROL, the screen's OFF and the
all-off writes go between two frames, and CONTROL's write every 50ms
comes before the next frame when it is due, so a batch never delays
ARM and THROTTLE. So does the STATUS read when due: every 500ms, every
50ms while an ARM waits for a fault-free STATUS, which it needs inside its
300ms. Each frame is judged when its turn
comes:

| Frame | Ends the batch as |
| --- | --- |
| not one READ of 1 to 4 registers or one WRITE of 1 to 4 (READ_HELD, an answer op, a broken identifier) | REFUSED 1, at its index |
| a WRITE outside the allowed list below | REFUSED 1 |
| a WRITE while SRV_POWER's ON rule shuts the gate | CLOSED 5 |
| a READ on a link that took no hold on the node's card (ARM or ACCEPT) | CLOSED 5 |
| a NACK from the IOmcu | DONE 0, the NACK the last answer |
| no answer, or an answer 1000ms or more after the frame's start | NO ANSWER 2 |
| the exchange gives way to CONTROL, the screen's OFF or the all-off writes | DROPPED 3 |
| every frame answered | DONE 0 |

| Event | Result |
| --- | --- |
| a STOP (a second STOP on a stopped link included), the all-off writes owed, the link's end | the batch in flight and one waiting end as DROPPED 3, with the frames answered before; the exchange of the frame in flight is given up before it is sent or repeated, so no write of the batch reaches the IOmcu after its DROPPED |
| an SRV_TUN with the STOP flag | its STOP latches; the batch ends DROPPED 3, n 0, and none of its frames runs |
| an SRV_TUN while a batch waits or runs | BUSY 4, n 0; the first batch runs on |

The node runs each frame with its own exchange numbers and answers with
the central's. The allowed list for writes, whole pages: OUTPUTS,
OUTPUTS_HI, CHAN_CFG, CHAN_CFG_HI, BIND_CFG, BIND_OUT, BIND, BIND_CFG_HI,
BIND_OUT_HI, KST, PROG, HITEC, SENSE_LIMIT, ESC_WIRE, ESC_DATA, YGE_PROG,
YGE_DATA; on CONTROL only MOTOR_POLES (register 2). Every other page is
closed to writes: CONTROL's ARM, THROTTLE and CLEAR, PASS, POWER, SUPPLY,
CHANNELS, SERVO, PROG_SUPPLY, FAILSAFE, LIMITS, the update pages, and a
page added later until it joins the list. The node judges those through
its own writes (SRV_ARM, SRV_SAFE, SRV_POWER, SRV_SETMV, SRV_SOURCE,
SRV_CMD). Reads pass the list.

Throughput, computed and not measured: one SRV_TUN of 18 frames takes 1 to
2 connection intervals (30 to 100ms at the panel's 30 to 50ms) and about
3ms on the UART. An answer of 18 frames needs an ATT MTU of 246; at a
smaller MTU a central sends (MTU - 12) / 13 frames.

### A central's throttle

SRV_THR sets CONTROL THROTTLE on the node's IOmcu (`node_srv_thr.c`). A
central sends one every 50ms while a throttle on the node runs. The IOmcu
writes one THROTTLE to every output whose slot is a throttle (DShot, or a
PWM or PPM slot with any channel of its range whose CHAN_CFG ROLE is the
throttle: a PPM slot renders its whole range) and to every DShot
programming port, so the write names the
outputs the central means, and the node takes it only when they are
exactly those. A tunnel WRITE to a binding page marks the five binding
rows stale before its frame goes out and asks for them at once; each row's
next read clears its mark. The node judges each SRV_THR when its `srv`
task takes it:

| SRV_THR | Result (op_why) |
| --- | --- |
| seq equal to the last one judged on this link | a repeat: not taken, not named |
| the node not ARMED, or ARMED without the throttle among its roles | refused, NOT ARMED 11 |
| this central's link took no hold on the node's card (ARM or ACCEPT): an ARM that the console's `srv ka on` kept across a disconnect is not the next central's | refused, NO PANEL 1 |
| the bindings not read (IDENTITY, then OUTPUTS, OUTPUTS_HI, CHAN_CFG, CHAN_CFG_HI and PROG), or not read again after a tunnel WRITE to OUTPUTS, OUTPUTS_HI, CHAN_CFG, CHAN_CFG_HI, PROG or a BIND page, or the outputs named are not exactly the throttle outputs | refused, NOT THROTTLE 12 |
| a value other than 0 while the age-out's zero is latched | not written, THR AGED 13 |
| a value other than 0 before the first 0 since the ARM | not written, THR FIRST 15 |
| otherwise | taken; written with CONTROL's next write, every 50ms |

A verdict that differs from the last SRV_THR's is named once in
`RCNODE_T_SRV_WIN`'s op fields (op 0x20): at 20 writes a second the
stream would name nothing else. A taken SRV_THR after refusals is named
as TAKEN.

The first SRV_THR after an ARM counts only when it is 0; THROTTLE is 0
until then. A central that starts its run at 0, as every panel does with
its slider at 0%, sees no difference. One that does not, among them an
older panel whose slider moved before its first SRV_THR arrived, gets no
motor until it sends a 0; an older panel shows no line for it.

The age: CONTROL carries a THROTTLE younger than 150ms, counted from its arrival; an arrival up to 100ms after the clock it is compared with counts as age 0. At 150ms the node
writes 0 and latches the zero, also when the next SRV_THR arrives in that
same pass (the age is judged at its arrival before it is): later SRV_THRs other than 0 are not
written, `RCNODE_T_SRV`'s flag 0x0100 is set, and the node stays ARMED
until the KEEPALIVE's 300ms. A SRV_THR of 0 ends the latch, and the next
value is written again; the next ARM taken and the link's end end it too,
a SAFE does not. A central that drives a throttle takes the flag as an
error and ends its run. Without the latch a radio gap of 150 to 299ms cuts the motor and the next
SRV_THR restores the old throttle in one step. A STOP, the all-off writes,
a SAFE and the PANEL LOST latch write THROTTLE 0 at once. The panel
sends SRV_THR and SRV_SUB for a MOTOR & ESC run on a node output
([The panel's motor run](#the-panels-motor-run)); the node takes them from
any central that holds the card.

SRV_CMD never writes a throttle output: the IOmcu's CHANNELS write would
reach it (its bank channel carries the throttle role), so the node leaves
out every channel whose slot is a throttle and every output a DShot
programming port drives, whatever its SOURCE
([The channel stream](#the-channel-stream)). A throttle goes through
SRV_THR only.

### Page subscriptions

SRV_SUB asks the node to read a range of an IOmcu page at a period and
push it on STREAM as `RCNODE_T_SRV_PAGE` (`node_srv_sub.c`,
`node_srv_subq.c`): BENCH and SENSE for a motor run without a read over the
radio each time. The node holds 4 slots. The layout is in
[rcnode](../protocols/rcnode/README.md#throttle-and-page-subscriptions).

| Event | Result |
| --- | --- |
| an SRV_SUB with period 1 to 20 on a link that took a hold on the node's card (ARM or ACCEPT) | the slot runs: the first read at once, then one read a period |
| the same on a link without such a hold | REFUSED 2, why NO PANEL 1; the slot does not run |
| an SRV_SUB with period 0 | the slot ends: ENDED 1 |
| a read answered | DATA 0 with the registers, age_ms 0 |
| a read the IOmcu refuses (BAD_PAGE, BAD_RANGE) | NACK 3 with its code; the slot ends |
| a read unanswered or given way | the last registers again, age_ms from their answer; nothing before the first answer |
| the link's end | every slot ends |

An SRV_SUB for a running slot replaces it. The reads go one a turn of the
`srv` task, after the page tunnel's frame, the slot most overdue first,
and give way to CONTROL, the screen's OFF and the all-off writes as the
poll's reads do. After a read, a row of the regular poll that is due
takes the next turn: a slot whose read times out at 1000ms is due again
at once and would otherwise hold POWER, the telemetry and the binding
rows back. A central takes a page as stale at 2 periods and 100ms
(`rcnode_page_stale_ms()`): 200ms at period 1, 2100ms at period 20.

Load, computed and not measured: BENCH (13 registers) and SENSE (14) at
50ms add 40 reads a second on the UART, about 70 link frames a second
beside the poll's ([The pages it reads](#the-pages-it-reads)).

### The stall stop

SRV_STALL sets a rule the node judges where the sense windows arrive,
every 50ms (`node_srv_stall.c`, `node_srv_stallq.c`): no window crosses
the radio before the judgement.

| Event | Result |
| --- | --- |
| an SRV_STALL with channels on a link that took a hold on the node's card (ARM or ACCEPT) | the rule stands, every count at 0; op fields TAKEN, why 0 |
| the same on a link without such a hold | refused, NO PANEL 1; no rule |
| an SRV_STALL with channels 0 | the rule ends, also on a link without the hold |
| a new window on the channel's own page (S1 to S6 SENSE_WIN_A, S7 to S9 SENSE_WIN_B, each page's own window number): a channel of the rule with current samples and a mean at the threshold or above | its count goes up by 1 |
| a new window on its page: under the threshold, or without current samples | its count starts again at 0 |
| a count reaches the windows asked | a stall stop: STOP latched, every output off (the all-off writes, owed again on a link already stopped), event 0x80, op fields op 0x22, TAKEN, why the channel 1 (S1) to 9 (S9); an open ARM or ACCEPT card closes as at any STOP; the rule ends |
| windows the poll did not read between two it read, a page read again with the same number | neither count nor break a count |
| a new IDENTITY | every count at 0 |
| the link's end | the rule ends |

1 window at 50ms is the shortest stall, 20 windows (1000ms) the longest.
The STOP latches as any STOP: the next ARM or ACCEPT needs the node's card,
or an ARM from a bonded central while APP MODE is on.
The panel sends SRV_STALL for SERVO NODE's TEST and for LIMIT RUN and RUDDER
AUTO on a node port.

### The default source on board 4

Board 4, the servo node(9x), starts with every free channel in PASS-THROUGH: the
receiver drives the servos once the bank is armed for their role, with no
panel and no app. The IOmcu sets it at its start
([Link: The PASS and PASS_STAT pages](Link.md#the-pass-and-pass_stat-pages)),
and the node puts it back while no central keeps it linked
(`node_srv_chan.c`):

| Event | Source |
| --- | --- |
| the IOmcu's start (4.49 or later) | PASS-THROUGH on every channel whose output pin no kept OUTPUTS slot and no programming port holds; BENCH on the others; BENCH everywhere without the capture |
| a central's SRV_SOURCE, the panel's PORT-row tap or SERVO NODE's source list, while SAFE | as written, as long as that central keeps the node linked |
| the link's end, PANEL LOST, a STOP, or the node's start with no central | once the node is SAFE, PASS read and the IOmcu answering: every channel that reads BENCH back to PASS-THROUGH, one register a write; a channel whose pin a slot or a port holds is refused alone and stays BENCH; OFF stays OFF; a write that goes unanswered is tried again every 500ms until it is taken, refused or a central links |
| board 3 | BENCH at the start; the node writes nothing back |

Every safety rule stands. The bank is SAFE at every start and nothing
drives before an ARM. A PASS-THROUGH channel's pad is the receiver's only
while the bank is armed for that channel's role; it is low while SAFE.
STOP, an error, the link failsafe and PANEL LOST switch the bank SAFE and
drop every pad. Nothing of it is kept across a power cycle.

A PASS-THROUGH channel holds its output pin. An OUTPUTS write that binds
a slot on it is refused as for a reserved pin, so a servo run on a node
port needs BENCH first: SERVO's LIVE, SWEEP, RUDDER, LIMIT RUN and RUDDER
AUTO refuse ARM with `NODE S<k>: SOURCE IS NOT BENCH` on the READY row
until a tap on the PORT row asks BENCH. SERVO NODE's TEST asks BENCH for
its channels itself. MOTOR & ESC on a node port needs a throttle slot on
the port, and a channel with a kept slot starts BENCH.

### Critical limits

SRV_TRIP sets one port's critical limit: the INA3221 Critical register of
that port, whose alert takes CRIT_N low and cuts the rail converter in
hardware, without firmware ([Link: POWER on board
4](Link.md#power-on-board-4), register `CRIT_MA`). Board 4 from protocol
4.49 only. The range is 100mA to 4000mA, 0 for the default 4000mA. The
part compares in steps of 40µV over the port's 20mΩ shunt, 2mA a step, so
100mA is 50 steps and a step is 2% of the lowest limit. A conversion of
all 9 ports takes 840µs (3 channels, 140µs each for shunt and bus, no
averaging; computed, not measured). The panel sets no limit; SERVO NODE
shows each port's.

| Write | Taken | Refused (op_why) | IOmcu write |
| --- | --- | --- | --- |
| SRV_TRIP, a limit not 0 at or under the one in force | always | NO IOMCU 3; NO CRIT 14: not board 4 at protocol 4.49 or later, or POWER not read yet | POWER `CRIT_MA` k |
| SRV_TRIP, any other change: higher, 0 (back to 4000mA), or the limit in force not confirmed (not read yet, its last read failed, a write whose result is not TAKEN, a new IDENTITY) | the gate | the gate's reason 1 to 4; NO CRIT 14 | POWER `CRIT_MA` k |
| SRV_TRIP with port 0xFF | always, limit 0 only | | none: the report only |

The op fields report it as op 0x25. The IOmcu takes the value in any bank
state. While the rail runs, the controller writes a changed limit to the
part within its next steps, one port a millisecond; otherwise at the next
start with every port's. A limit under the port's current trips at once.

What a trip does stays as it is: CRIT_N low stops the rail (`REASON`
CRIT 5), `TRIPPED` holds the port's bit and bit 9 until the next `RAIL`
1, the bench goes SAFE with the arm latch set until a CLEAR, and the
node's frame and the panel name the port (`CRIT S4`). The limits are not
kept: every start of the IOmcu sets 4000mA on every port. Storing them
would take a new record version of the output store, which every older
IOmcu image reads as no record, so going back to an older image would
drop every kept binding; a central sets its limits again after a link-up
from the report below.

From the first SRV_TRIP on a link, report-only included, the node sends
`RCNODE_T_SRV_LIM` on STREAM every 500ms until the link ends, and once at
once after each write. Before each one it reads POWER `CRIT_MA`. The panel
asks for it once a link, after SRV_PWREP.

| Byte | Field |
| --- | --- |
| 0-5 | header, type 0x56 |
| 6 | flags: 0x01 `limit_ma` read, 0x02 `rail_ma` read, 0x04 `trip` read |
| 7 | 0 |
| 8-9 | `rail_ma`: the converter's current limit, POWER `RAIL_MA`, mA |
| 10-11 | `trip`: POWER `TRIPPED` bits 0 to 9, bit k port k's critical alert, bit 9 CRIT_N low |
| 12-29 | `limit_ma` S1 to S9, 2 bytes each, mA, 100 to 4000 |

30 bytes; the ATT MTU has to be 33 or more. A port's limit the node has
not confirmed reads 0. A field whose flag is clear
reads 0: board 3, an IOmcu before 4.49, or not read yet. An app built
before the packet never asks for it.

SENSE_LIMIT, the adjustable alert of each channel, is a separate
setting: the panel's SETUP > SENSORS LIMIT rows write it through the page
tunnel, and on board 4 it switches nothing on the IOmcu
([Link: SENSE_LIMIT](LinkSensors.md#sense_limit)).

The rail's own current limit, `rail_ma`, is not a setting: the IOmcu sets
the converter's IOUT_LIMIT from the PD contract
([Link: POWER on board 4](Link.md#power-on-board-4)), and the app reads it
here. The app sets the rail's voltage with SRV_SETMV.

### The ARM card

![The ARM card 1.2s into its hold, the rail on](img/node-srv-ask.png)

An ARM over Bluetooth LE from a link without a bond, or with APP MODE
off, arms nothing by itself (`node_srv_ask.c`). It opens the ARM card over the whole screen under the band: `ARM REQUEST`,
the writing central's address, what it arms (`ARMS EVERY OUTPUT` for
`LINK_ARM_ALL`, 0x0001), `HOLD 2s: ARM` with the hold's bar, and the
seconds left. A 2s hold on the `HOLD 2s: ARM` button hands the ARM to
the policy; the policy's checks follow as before. A touch anywhere else on
the card does nothing.

| Event while the card shows | Result |
| --- | --- |
| a hold of 2s on `HOLD 2s: ARM` | the card closes; the ARM goes to the policy, which accepts the link when it takes it |
| a press on `HOLD 2s: ARM` that ends before 2s, or moves | the card closes |
| 10s without the hold | the card closes |
| the link ends, or no KEEPALIVE for 300ms | the card closes |
| STOP, or a KEEPALIVE with the STOP flag | the card closes; the STOP latches as always |
| SAFE from the panel | the card closes |
| another ARM | the same roles from the same central: its 10s start again, a hold in progress stands; other roles or another central: a new card, a hold in progress confirms nothing |
| the press on `RAIL OFF` (while the rail is on) | RAIL 0 at once; the card stays |

A hold confirms only the card it started on: a card that closed and opened
again during the press arms nothing. The frame reads `ARM ASK` while the
card shows, and a close without the hold sends the ARM card event.

SRV_ACCEPT of a bonded central is taken without a card while APP MODE is on
(`nsg_accept()`): the link is accepted and a STOP or PANEL LOST latch ends,
under the checks of the card's hold. It waits up to 2000ms for the IOmcu or the
all-off writes. It writes no ARM and switches nothing on; every grant that stood
is over. A link accepted this way, or by an ARM without the card, is accepted
only while APP MODE is on and the link is a bond: when either ends, the
acceptance ends at once, a run with it, SAFE and every output off. This needs
board 4 at IOmcu link protocol 4.44 or later (flag 0x2000).

In every other case SRV_ACCEPT opens the same card as the ACCEPT card: `ACCEPT THIS PANEL`,
the central's address, `ARMS NOTHING` and `HOLD 2s: ACCEPT`. Its closes
are the ARM card's. Its 2s hold accepts the link and ends a STOP or PANEL
LOST latch; it is refused while the last KEEPALIVE carries STOP, while
the all-off writes are owed, without the IOmcu, or without a KEEPALIVE in
the last 300ms. It writes no ARM: the node stays SAFE and the heartbeat
edges. An ARM request replaces an open ACCEPT card with a new card and the
reverse, so a hold begun on one confirms nothing on the other. While the
ACCEPT card waits the frame's arm field reads SAFE and flag 0x0080 is
set.

A bonded central arms without the card while APP MODE is on
(`nsg_arm()`, `node_srv_grant.c`). The node judges the bond from its own
link state, on the link the write came on, at the write and again when
the ARM is taken: encrypted, authenticated (Numeric Comparison), the keys
stored and a 16-byte key (`nbd_bonded()`). No field the central sends
counts.

| The writing link | APP MODE | Result |
| --- | --- | --- |
| a bond | on | the ARM goes to the policy at once, with all of its checks; an open card closes |
| a bond | off | the ARM card opens |
| encrypted without stored keys, without MITM protection, with a key under 16 bytes, or unencrypted | on or off | the ARM card opens |

The policy's checks are the card hold's: a KEEPALIVE in the last 300ms,
no STOP flag on the last KEEPALIVE, the IOmcu taken and answering, the
all-off writes answered. A refused ARM opens no card: the next frame
carries the ARM failed event (0x10) with the reason in arm_why, and arm
stays `SAFE`. A taken ARM
counts as an ARM held on the card everywhere on this page: it accepts the
link, ends a STOP or PANEL LOST latch and lets the central's ON, reads,
subscriptions and stall rule through. A KEEPALIVE never ends a latch:
after any STOP the bonded central arms again with its own SRV_ARM, which
the app sends only after a 2s hold on its own screen. The frame's flags
0x0200 (bonded) and 0x0400 (APP MODE) tell a central which of the two
ways its ARM takes.

The node cannot tell the panel from a phone: both send SRV_ARM. While
APP MODE is on, the panel's ARM NODE on a bonded link arms without the
card as well.

A link is accepted once an ARM or an ACCEPT held on the card is taken on
it, an ARM or an ACCEPT from a bonded central in APP MODE, or while the console's
`srv ka on` stands. Until then its KEEPALIVEs make the
node LINKED, but the heartbeat stays low and the screen refuses every ON.
A disconnect ends the acceptance. [Release signatures](ReleaseSignatures.md) states what
an unknown central in range can and cannot do.

### The run grant

A LIMIT RUN or RUDDER AUTO on a node port goes SAFE for each servo
programmer session and ARMED again after it. The panel sends each of these
ARMs as SRV_RUN begin (`node_srv_grant.c`). Under
[the panel's grant](#the-panels-grant) no card opens. Without it the first opens
the RUN card: the ARM card titled `ARM FOR ONE RUN`. Its 2s hold arms as
the ARM card's does and grants the run to that central and those roles.
The run's later ARMs take no card.

| Event | Result |
| --- | --- |
| SRV_RUN begin without a grant | the RUN card opens; its hold arms and grants the run |
| SRV_RUN begin with the grant, same central and roles | the ARM goes to the policy at once, with every check of an ARM; a refusal ends the grant |
| SRV_RUN begin from another central or with other roles | the grant ends; the RUN card opens |
| SRV_RUN end (the run's end, the screen left) | the grant ends |
| SRV_SAFE | ARM 0 at once; the grant stands |
| SRV_ARM or SRV_ACCEPT | the grant ends; the card opens as always, or SRV_ARM from a bonded central in APP MODE arms at once |
| STOP, a KEEPALIVE with the STOP flag, a stall stop | the grant ends |
| PANEL LOST, the link's end | the grant ends |
| the IOmcu silent 1000ms | the grant ends |
| SAFE for 30000ms | the grant ends; the next SRV_RUN begin opens the card |

Every latch ends the grant before anything else: an ARM after a STOP or
PANEL LOST needs the card's hold, or SRV_ARM from a bonded central in
APP MODE ([The ARM card](#the-arm-card)). The grant arms nothing by
itself and is never written to flash: a restart of the node ends it. The
panel sends SRV_RUN only from a LIMIT RUN's or RUDDER AUTO's ARM + START
sequence to the run's end; every other ARM is SRV_ARM. A node before
SRV_RUN answers it with ATT error 0x13, and the panel's wait for ARMED
ends at 11000ms.

### The panel's grant

A batch of a plane on a servo node(9x), and a LIMIT RUN or RUDDER AUTO started on the
SERVO screen, start with the 2s hold on the panel alone. The panel sends SRV_GRANT the moment its hold is complete, before the voltage, the
rail, the port and the ARM of that run. The node takes it only as a whole:

- the link is a bond at the write and when the node takes it, and APP MODE is
  on;
- the link is accepted, no STOP or PANEL LOST is latched, the last KEEPALIVE
  carries no STOP, the node is SAFE, the IOmcu answers and no all-off write is
  owed;
- the run's number is higher than the last one's on this link, 1 after 65535, and on a
  new link not the last one;
- the node takes each set point by its own limits, as for a hold on its own
  screen (board 4, IOmcu link protocol 4.44 or later).

Flag 0x2000 (`RCNODE_SF_RUN_FREE`) of the node's frame says that the node takes
it on this link. No card opens for this grant. While it stands:

| Event | Result |
| --- | --- |
| SRV_RUN 2 with the run's number | the ARM goes to the policy, with every check of an ARM. Refused with another port on, or with a set point in force above the grant's highest; a refusal ends the grant |
| SRV_POWER ON for another port, or for the rail over a higher set point | refused, why 8 |
| SRV_SETMV above the set point in force | taken only for a set point the grant names, else refused, why 16. A lower one is always taken, and so is every OFF |
| SRV_GRANT again with the same bytes | the run's word: its 30000ms start again |
| SRV_GRANT that differs under the same number, or any other while ARMED | refused; the grant ends |
| no word of the run for 30000ms, SAFE or ARMED | the grant ends |
| `RAIL OFF`, `PORT OFF` or `ALL OFF` pressed on the node's screen | the output goes off at once; the panel ends the run, the set-up or the row with the node's next frame (every 100ms), and the grant with it. No STOP is latched, and the next port needs a new hold. An ON already on its way from the panel is refused ([An OFF pressed on the node](#an-off-pressed-on-the-node)) |
| APP MODE off, or the bond gone | the grant ends |
| the run's end, SRV_ARM, SRV_ACCEPT, STOP on either side, PANEL LOST, the link's end, the IOmcu silent 1000ms | the grant ends |

SRV_SAFE alone leaves the grant: a run goes SAFE for each programmer session,
for up to several minutes with a question to the person. A SAFE by a person
ends the run on the panel, and the run's end ends the grant. A grant that ends
while the node is ARMED, by its missing word, by a refusal or by APP MODE
switches every output off, and so does one whose word is missing in SAFE.

After a grant that ended before its run's end, or a SRV_GRANT refused, the node
takes no ON, no higher set point and no THROTTLE from the panel on this link:
why 8 for an ON, why 16 for the other two. A STOP, a stall stop or PANEL LOST does
the same on a link that has had a grant. The next grant, a SRV_ARM taken or a hold on one of the node's
cards ends it; SRV_ACCEPT does not. An OFF and a lower set point are always taken.

The refusal keeps an ON from before the STOP, or one that a run repeats, from
switching on again. A person's own hold is told apart by a number: on a link that
had a grant, the completed 2s hold of `RAIL ON`, of a port's ON, of ACTIVE PORTS
ON, of a higher set point with the rail on, or of START on SERVO NODE > TEST for its
first set point sends SRV_GRANT with the next number and the set point in force,
then SRV_RUN 0, then the ON or the set point (`srv_node_held()`). The node judges that SRV_GRANT as a
run's, so it ends the refusal only on a bonded link in APP MODE, accepted, without a
latch and SAFE. It arms nothing, and no grant is left after it. The panel drops it
with the ON on a STOP, SAFE, the OFF or a rail trip. So after a run that ended with STOP the way back is `RAIL ON`,
the port's ON, then START. The refusal is then over for every ON,
set point and THROTTLE. An ON without such a number is refused as before.

With the rail off, `+0.1` is a tap and carries no number. After a STOP the node
refuses that higher set point, why 16, until `RAIL ON` was held: the rail comes on
at the set point from before the STOP, and the higher one follows by its own hold.

A SRV_RUN 0 that times out or fails goes again, after 20ms if it failed, before any
later grant, ARM, ON or set point. It carries no number: that order alone keeps it
from ending a later grant.

A run's ARM without its grant is refused with arm_why
9; the panel ends the run and shows `THE SERVO NODE NO LONGER HOLDS THIS RUN'S
START: SAFE, ALL OUTPUTS OFF. HOLD START AGAIN`.

The panel sends the word every 5000ms, from the step of the run itself: a run
that hangs sends none. A stop, the link's end or the bond's end on the panel
ends the number for good, also on the next link. The grant is in the node's RAM
only, so a restart of either side ends it. In a row of CENTER each port has a
grant of its own, all under the one hold for the row. A port's SRV_RUN end
carries 3 while the row stands, and 0 at its end.

| Node | Panel | Holds |
| --- | --- | --- |
| takes SRV_GRANT | sends it | the panel's alone |
| takes SRV_GRANT, but not in the state in which the hold on SERVO finds it (below) | sends none | the panel's, then `ARM FOR ONE RUN` on the node; the panel says so before the hold |
| takes SRV_GRANT | older | the panel's, then `ARM FOR ONE RUN` on the node |
| older, or board 3 | sends it | the panel's, then `ARM FOR ONE RUN` on the node; the panel says so before the hold |

A batch sets the node up under its grant. SERVO takes the rail and the ports as
a person left them, so it sends a grant only when no other port is on, and the set point is read
and at 4.90 to 5.10V. The grant names 5.00V and that set point. Otherwise the
node would refuse the run's ARM, and the RUN card asks. The READY card's ARM row
then reads `2s HERE, 2s ON NODE` in place of `START ARMS`. With the node ARMED,
START is refused and no card opens. TEST on a node port sends no grant: its ARM is SRV_ARM, which a
bonded panel gets without a card while APP MODE is on. The node cannot tell a paired phone from a paired panel: both hold
a bond. The phone app sends no SRV_GRANT.

While a run stands under its grant the RUN page covers every page of the node's
screen. It comes with the first ON or ARM under the grant, before that output is
on, and at the latest 500ms after the grant (`NSG_SHOW_MS`). The
screen draws it within 100ms. Until then the page
under it stays, and its `RAIL OFF` and `PORT OFF` act. So the short grant of
a hold for an ON shows no RUN page. The page shows the
port, the panel by its name or its address, what has power, and `STOP`, 280x56px.
What has power stands in red behind a bolt, a start under way in amber. It reads `OUTPUT ON` with a port on, `ALL PORTS ON` with every port on, `RAIL ON`
with the rail alone, each with the rail's voltage, `RAIL STARTING` or `OUTPUT OFF`. A
port without a switch (FITTED 0) follows the rail and counts as on with it: on a
carrier without port switches a grant for one port powers every servo plugged in. STOP acts on the press: it latches, ends
the grant and switches the rail and every port off. Nothing else on that page
acts. Between two ports of a row the page stays, with `S3 DONE, ROW NOT OVER
YET`, what has power and `STOP`, for 40000ms at most. The page closes with the run's
or the row's end, a STOP, PANEL LOST, the link's end or APP MODE off. The overview
reads `PANEL: NO HOLD HERE` beside VIN while the node holds a bond, APP MODE is on
and the node takes SRV_GRANT.

![S3 runs from the panel, the output on at 5.02V](img/node-srv-run.png)

![Without port switches: a run on S3, every port on](img/node-srv-run-all.png)

![Between two ports of a row: S3 done, the output off](img/node-srv-run-next.png)

![The overview says that a paired panel needs no hold here](img/node-srv-free.png)

## The panel and the servo node

The panel's client (`shared/node_link/srv_node.c`, `firmware/panel/main/panel_srv.c`)
runs in the `blec` task as owner 7 of the Bluetooth LE hub, every 5ms. SETUP
> WIRELESS > SERVO NODE binds and shows the node
([WIRELESS: the servo node](Screens-setup.md#wireless-the-servo-node)). INFO has
to name protocol 1, the servo role (3) and the ES3C28P (board 2); before
that the panel sends no write and takes no frame.

| What | When | Timing |
| --- | --- | --- |
| SRV_KA, flags 0 | the control task passed within the last 100ms and no STOP is latched | every 50ms |
| SRV_KA with `RCNODE_KA_STOP` | the control task passed within 100ms and the panel's STOP is latched or touch is dead | every 50ms |
| no SRV_KA | the control task has not passed for 100ms, the panel restarts, Servo node OFF, the link down | the node latches PANEL LOST 300ms after the last KEEPALIVE |
| SRV_STOP | each new stop of the panel (`arming_stop_count()`) and each error it acts on | the first write to go; it waits only for a write in flight, and goes again when that write fails |
| SRV_ARM, value `LINK_ARM_ALL` (0x0001) for ARM NODE, a run's roles otherwise; SRV_RUN begin (0x24) in its place from a LIMIT RUN's or RUDDER AUTO's ARM + START on a node port to the run's end (`srv_node_run_scope()`), with the number of its grant where one stands | the bench's one state took the ARM ([Safety, Two IOmcus](Safety.md#two-iomcus-the-bench-and-the-servo-node)): ARM NODE's 2s hold, with a frame of the last 500ms, the control task passing and no STOP latched or owed; it opens the node's ARM card (on a bonded link with APP MODE on it arms at once), or the RUN card ([The run grant](#the-run-grant)) | after STOP, SAFE and the KEEPALIVE due |
| SRV_GRANT (0x26) | the 2s hold of a batch, or of SERVO's LIMIT RUN or RUDDER AUTO, on a node port is complete, on a node that takes it (`srv_node_run_go()`); again every 5000ms while the run steps | after STOP, SAFE, the OFFs, the KEEPALIVE due and SRV_RUN end; before THROTTLE, ARM, ON and SETMV |
| SRV_WHO (0x27), `rcbench-` and the last two bytes of the panel's address in hex | once a link, on a bonded link to a node that takes SRV_GRANT | last, while nothing else is owed |
| SRV_RUN end | such a run's scope ends while the link stands (the run's end, the screen left); with 3 between two ports of CENTER's row | after SAFE, once |
| SRV_ACCEPT (0x23, 1 byte) | the bench's one state asks the node's accept card; dropped by a stop and by SAFE | as SRV_ARM |
| SRV_SAFE | SAFE NODE's press, any contact; SERVO's DISARM during a run on a node port; every switch of the bench to SAFE that takes the node | after a STOP owed, before the KEEPALIVE; drops the ARM, ACCEPT, ON and CMD owed |
| SRV_POWER OFF, SRV_SOURCE OFF | a tap of the SERVO NODE screens: the rail, a port, a channel's source | after SAFE, before the KEEPALIVE, but for one between two OFFs; owed again when the write fails, 20ms (`SRV_OFF_RETRY_MS`) later or at once after a timeout, until the node takes it or the link ends; ARM, ACCEPT and the channel writes wait behind it. One the node refuses (an ATT error other than 0x09, 0x0E and 0x11, which name a passing shortage) goes no more: with the rail or the port still on in the next frame, or the node ARMED after a SOURCE OFF, it is an error of the panel: SAFE and every output off. An OFF the node has not taken 1000ms (`SRV_OFF_LATE_MS`) after it was asked is late, one that waits its turn later: [An OFF the node does not take](#an-off-the-node-does-not-take) |
| SRV_WINREP | once a link after INFO, with 1 step (20 packets a second) while SERVO NODE is on top or a run on a node port goes, else 2 (10), and on each change of the rate; one that times out goes again, one the node refuses does not | after ARM |
| SRV_PWREP | once a link, the first time SERVO NODE is on top, a screen needs the page tunnel ([The panel's ACCEPT](#the-panels-accept)) or SERVO's target is a node port (`srv_pwrep_need()`); the rail packet then comes every 100ms until the link ends | after WINREP |
| SRV_KAT in place of SRV_KA | from the WINREP the node took on | every 50ms, as SRV_KA |
| SRV_TUN in place of SRV_KAT | a page tunnel job waits ([The panel's page tunnel](#the-panels-page-tunnel)) | in the KEEPALIVE's slot, with its flags and clock |
| SRV_POWER ON, SRV_SETMV, SRV_SOURCE, SRV_PEAKS, SRV_STALL, SRV_CMD | the SERVO NODE screens; SERVO's PORT row asks SOURCE BENCH; SERVO NODE's TEST and SERVO's LIMIT RUN and RUDDER AUTO on a node port send SRV_STALL; LIVE, SWEEP and RUDDER and SERVO NODE's TEST send SRV_CMD while their run on a node port is ARMED ([Servo](Servo.md#live-sweep-and-rudder-on-a-node-port)): an ON after its 2s hold, a CMD on a change of its value, at most every 50ms, none 150ms old or older | after WINREP, in this order, each once; a stop of the panel drops those owed |
| SRV_SAFE, SRV_POWER OFF of the rail and of each port wanted or on | a frame whose TRIPPED changes from 0 on this link (a rail trip) | as SAFE and the OFFs above; the ONs owed are dropped |
| LANG | once a link after INFO, and on each change of the panel's language | last |

Each write goes with response, one at a time. At the panel's connection
interval of 30 to 50ms a write takes one to two intervals, so a STOP
reaches the node within about 100ms of the press behind a KEEPALIVE in
flight; this is not measured on hardware. A write that takes 50ms or more
makes a KEEPALIVE due again at each completion; an ARM or LANG owed then
goes first while the last KEEPALIVE is younger than 150ms and carried the
STOP flag the panel wants, so with writes of 60 or 100ms both go
within 300ms and KEEPALIVEs reach the node less than 300ms apart. Whatever stops the writes, the
node's own 300ms limit on the KEEPALIVE's age ends the heartbeat and
writes the all-off writes ([Safety on the servo node](Nodes.md#safety-on-the-servo-node)).
A node that showed an output live (ARMED or a switch to it, RAIL 1 or the
screen's RAIL ON under way, a port on) and whose link ends or whose frames
stop for 500ms is an error of the panel: SAFE and every output off, as
every error. It latches the panel's STOP as well, whatever the local bench
drives (`error_sites_remote()`): a SRV_STOP goes, and every KEEPALIVE
carries the STOP flag until the STOP is reset, so a node whose frames
stopped while its writes still arrive switches its outputs off.

A node built before the stream refuses SRV_WINREP by its op (ATT error
0x13): it gets SRV_KA and takes no channel write. A node that
took it streams from the write; the panel joins each `RCNODE_T_SRV_WIN`
from the 40-byte events its host cuts a notification into (40, 40, 40 and
4 bytes) and keeps the model the SERVO NODE screens read
(`shared/node_link/srv_win.c`):

| Value | Rule |
| --- | --- |
| fresh | the last `RCNODE_T_SRV_WIN` younger than 300ms, T_ka; before the first the age counts from the WINREP |
| gaps | a num step of 2 to 200 counts the packets between; the same num again counts as a repeat; a larger step (the node started the stream again) counts as a restart, no gap |
| per_s | packets in the last full second |
| round trip | the panel's clock less ka_ms of each packet whose echo moved; less ka_age_ms, the radio's share |
| peaks | per channel the highest window maximum since SRV_PEAKS 0x01 or the stream's start |

Each event carries its offset in the notification and the notification's
number (`panel_ble.c`). A slice continues a packet only from the same
notification at the offset joined so far; any other drops that packet, and
a slice past offset 0 never starts one: two notifications are never joined
into one packet. While the node's frame reads ARMED
or a switch to it, a stream whose last packet is 300ms old or more is an
error of the panel, once until a packet comes again: SERVO NODE
LOST WHILE ARMED, SAFE and every output off, as the lost frames above.
While it reads ARMED and SRV_CMDs are asked, 450ms (`SRV_CMD_GAP_MS`) since
the last one the node took was sent are an error as well: SRV_SAFE is owed
and no SRV_CMD goes until the frame left ARMED. With every channel asked at
500, its rest, the limit is 4000ms (`SRV_CMD_REST_MS`): a TEST's stall rule,
rail ON and port ONs go before its first SRV_CMD. A bond lost while
SRV_CMDs are asked is the same error at once. With writes of 150ms or
more every write is a KEEPALIVE and no SRV_CMD goes at all. At
10 packets a second the gap between packets is 100ms and counts as no
loss. ARM NODE is refused while the stream runs and its last packet is not
fresh, when it is asked for and again when the ARM would go: an ARM held
behind another write while the stream goes stale is dropped.

The control task hands the client its state every pass
(`srv_faults_follow()` in `panel_supply.c`): the pass's time, the STOP
latch or a dead touch, and the stops and errors counted.

### An OFF the node does not take

An OFF can fail for as long as the node or the panel's Bluetooth stack
answers it with a passing status: a full buffer (status 6) or ATT error
0x09, 0x0E or 0x11. The output on the node then stays on.

- 1000ms after the OFF was asked, one error of the panel: SAFE, every output
  off, the panel's STOP latched. The band names the output and what to do:
  `SERVO NODE: ITS RAIL MAY STILL BE ON. PULL THE NODE'S SUPPLY. BENCH OUTPUTS
  OFF`, or the ports, `SERVO NODE: S1-S3 MAY STILL BE ON. ...`.
- The panel sends one write at a time. An OFF that was not sent yet has its
  1000ms anew each time the node takes another OFF, a STOP or a SAFE.
  KEEPALIVEs and other writes renew nothing. An OFF that was sent keeps its
  time.
- 12 writes that renew the time can go before an OFF at most while no output is
  switched off again: 10 OFFs (the rail, 9 ports, the sources in one write,
  less its own) and 2 STOPs or SAFEs. By calculation the error of the last OFF
  then comes less than 13000ms after it was asked, and less than 23000ms with
  outputs switched off again meanwhile. In the host simulation, with
  100ms a write and SAFE, the rail and 9 ports asked at once, it comes at
  2801ms, and at 4401ms with a STOP that fails as well.
- Between two OFFs one KEEPALIVE goes once the last is 150ms old, and one
  before the rail's first OFF once it is 200ms old. In the host simulation
  with 30 to 140ms a write the node keeps the panel through all OFFs of ALL
  PORTS OFF, the end of a TEST on 9 channels and a rail trip. From 150ms a
  write two writes take the node's 300ms, and it latches PANEL LOST. From 500ms
  a write an OFF can count as late although the node takes it.
- A SAFE goes before a KEEPALIVE that is due. Once the node takes it, that
  KEEPALIVE goes before the next OFF. A SAFE asked while OFFs go can still end
  in PANEL LOST on a slow link: in the host simulation from 101ms a write, and
  from 76 to 99ms a write when it comes right behind the rail's first OFF at
  the end of a TEST or in a rail trip. The node then switches every output off
  by itself. With the node ARMED or an output on in its last frame the panel
  takes it as an error: every output of the bench off.
- The rail's OFF goes first, and again as every second OFF while it fails.
  Of the others one never sent goes before one that failed, and those that
  failed go in turn: an output whose OFF fails holds no other OFF back, and
  the alert names that output alone.
- A STOP or a SAFE that fails goes again 20ms later, or at once after a
  timeout; the OFFs go in between. A KEEPALIVE then carries the STOP flag. For
  a failed SAFE with no STOP none goes, and the node stops 300ms after the
  last one.
- The OFF goes on every 20ms until the node takes it or the link ends, also
  when the node refuses it from then on.
- Until then every ARM of the bench, the node's or a local one, and every
  ACCEPT is refused: `NO ARM: THE SERVO NODE HAS NOT TAKEN AN OFF. PULL THE
  NODE'S SUPPLY`. RAIL ON, the ports' ONs, the START of a TEST, READ ALL 9 and
  every programming session on a node port are refused as well, and so is
  another source for a channel whose SOURCE OFF is late. SUPPLY on the bench
  stays allowed. A STOP's reset does
  not change this.
- Once the node takes the OFF the refusals end. The STOP stays latched until
  its reset, as after every error. The next OFF has its own 1000ms.
- A second OFF that turns 1000ms old while one is late adds no error.
- The link's end drops the OFF. With an output live in the node's last frame
  it is the error of a lost node, `SERVO NODE LOST: SWITCH IT ON, MOVE IT CLOSER WITH AN OUTPUT ON`, also
  after the supply is pulled. A node that runs switches its outputs off when
  it loses the link.
- An OFF the node refuses for good before that has the error `SERVO NODE
  REFUSED AN OFF`, goes no more and holds no ARM back.

### The panel's page tunnel

The panel reads and writes the node IOmcu's pages through
[the page tunnel](#the-page-tunnel) with the link code it uses for its own
IOmcu, on a task of its own, `rio` (`shared/node_link/rio.c`,
`firmware/panel/main/panel_rio.c`). The control task and its 5ms pass do
not take part: a radio exchange takes 30 to 100ms. The `blec` task sends
the writes (`shared/node_link/srv_tun.c`):

| Rule | Value |
| --- | --- |
| jobs | one at a time, 1 to 144 link frames, sent as SRV_TUN writes of 18 frames (an ATT MTU of 246 or more; at a smaller MTU (MTU - 12) / 13); the next write waits for the answer before it |
| when a write goes | only in the KEEPALIVE's slot: the control task passed within 100ms, the stream runs, a KEEPALIVE is due; the flags and the clock are stamped at that send |
| answer | `RCNODE_T_SRV_TANS` with the write's tag (1 to 255, never 0); one with another tag is late and dropped; joined from 40-byte events, 243 bytes in 7 |
| no answer | 1000ms after the acknowledged write: TIMEOUT; 999ms is in time, an answer at 1000ms is TIMEOUT too |
| a write that no KEEPALIVE takes | 1000ms after it became due: NOT SENT when nothing of the job went, else TIMEOUT |
| BUSY 4 | the same write again at the next KEEPALIVE while its first BUSY is younger than 1000ms; at 1000ms BUSY, and no retry goes after it |
| DONE with fewer answers than frames | the last answer is a NACK: the job ends DONE |
| REFUSED, NO ANSWER, DROPPED, CLOSED | the job ends with the answers before; nothing is sent again, so a write that was DROPPED is never repeated (it may have landed) |
| a STOP of the panel (latched, touch dead, a STOP owed) | a write not yet sent is not sent: NOT SENT, or DROPPED when part of the job went; a job asked for while stopped ends NOT SENT; a write in flight waits for the node's answer |
| the link's end | LINK END when a write of the job went, else NOT SENT |
| the node refuses the SRV_TUN op (an ATT error, 0x101 to 0x1FF) | NONE; no SRV_TUN goes again on that link |
| the panel's own Bluetooth stack does not send a write (no buffer, busy) | the write goes again at the next KEEPALIVE, within the 1000ms it has been due |

`rio` holds a `link_host_t` over a batch port (`link_batch_port()`,
`shared/link/link_port.c`): a write or read of up to 32 registers is one
job of up to 8 frames of 4 registers. A read wider than 4 registers is
then several reads the node runs back to back, not one state of the page.
Each exchange has a mode:

| Mode | Used by | TIMEOUT, NO ANSWER, LINK END, BUSY | DROPPED, CLOSED, REFUSED, NOT SENT |
| --- | --- | --- | --- |
| session | a programmer session, a bind write, a power write | an error of the panel: `SERVO NODE SILENT 1000ms: ALL OFF. MOVE IT CLOSER. PRESS STOP, HOLD IT 2s, THEN CONNECT`, the panel's STOP latched, both IOmcus SAFE and every output off (`error_sites_remote()`); the node's IOmcu ends a running write by its own rule | no error |
| snapshot | the snapshot reads | no error; the snapshot goes stale | no error |

The snapshot: every 1000ms while the tunnel stands and no session holds
it, one page a step so a request waits for one page at most: IDENTITY
(7 registers); CATALOGUE once a link and again when IDENTITY changes;
OUTPUTS and CHAN_CFG, from protocol 4.41 OUTPUTS_HI and CHAN_CFG_HI too;
PROG. A page the IOmcu refuses is left out; any other failure ends the
pass and keeps what it read. A snapshot whose last complete pass is 2500ms
old or more is stale. Reads need a link the node accepted by a hold on
its card: before that every pass ends CLOSED. Requests of up to 4 reads
or writes wait 4 at most, sessions before snapshot reads; their result
goes to a callback on `rio`. A request whose mode or register windows are
out of range is refused when it is asked for, so every request taken
reaches its callback. `rio` waits for a job as long as these limits can
take at the link's MTU, 7000ms a write (`srv_tun_job_ms_max()`), and
1000ms more; a job no write of which fits the MTU is not sent.

Not measured: the time a job takes over the radio, and whether the
negotiated MTU carries 18 frames.

On a bonded link with the node's APP MODE on, ARM NODE arms the node at
once ([The ARM card](#the-arm-card)). Otherwise ARM NODE arms nothing by
itself: the node opens its ARM card, and the page reads `CONFIRM ON NODE`
while the node's frame reads `ARM ASK`. The band reads
`CONFIRM ON THE SERVO NODE: HOLD 2s ON ITS SCREEN WITHIN 10s` when the
card opens and `ARM NOT CONFIRMED ON THE SERVO NODE: IT STAYS SAFE. HOLD ARM, THEN 2s ON THE NODE` when
it closes without its hold. The node takes the panel's link only with an
ARM or an ACCEPT held on its card, or an ARM taken without it: until then
NODE LINK reads `LINKED, ARM FIRST` and the heartbeat stays low. The
node's STOP and PANEL LOST latches end only with such an ARM or hold as
well, so after any stop the node's heartbeat edges again only after a
hold on the node, or after ARM NODE on a bonded link in APP MODE; SAFE
NODE then leaves it
linked, beating and SAFE. The panel asks the ACCEPT card itself where a
screen needs the page tunnel ([The panel's ACCEPT](#the-panels-accept)).
ARM ASK is SAFE: a node lost while its
card waits is no error of the panel.

### Programmers on the node's ports

The KST and HITEC programmers run their sessions on `NODE S1` to `NODE S9`
when SERVO's target is a node port. The node's IOmcu runs the session on
its programming port whose PIN is that port's GPIO (board 4: S1 to S9 =
GPIO 20, 16, 18, 24, 22, 26, 28, 30, 32), as the snapshot's PROG page
reads it. The panel never writes a PIN for a session: a PIN is kept in
the IOmcu's flash, and it is set on the node's OUTPUTS, entry `PROG PORT`
([Screens](Screens-setup.md#two-boards-the-servo-node)). SERVO's LIMIT RUN and
RUDDER AUTO take their pulses from the same port
(`shared/node_link/rio_pulse.c`): PROG's range, CMD and PWM bit, written through the
tunnel, the port's PWM bit on from the set-up before the ARM to the run's
end. While the pulse is driven no programmer exchange and no snapshot pass
runs. A PWM bit the snapshot shows with the node SAFE and no run is
switched off. No SRV_CMD goes for such a run, and neither the node nor its
IOmcu needs a page or a protocol version for it past PROG itself. A second KST
link module and a second HITEC link module run on `rio`
(`shared/node_link/rio_prog.c`, `firmware/panel/main/panel_rio_prog.c`); the
local programmers on the control task are not touched. The screens' own
models hand their commands to the control task, which hands
them on to `rio` while the target is a node port or a session holds one.

| Rule | Value |
| --- | --- |
| CONNECT (KST ENTER or REBOOT, HITEC OPEN) | taken with the tunnel up, a snapshot younger than 2500ms, board 4, a programming port on the port's pin that is no DShot throttle, no STOP latched, the panel's bench SAFE, the node's frame SAFE (not ARMED, arming or ARM ASK), and no other session on a node port; else BUSY and nothing sent, with the reason on the band. The ENTER after the REBOOT of the same CONNECT goes on the snapshot the REBOOT was judged on, for 10000ms: the REBOOT pauses the snapshot |
| a classic Hitec OPEN | as above, and the node's IOmcu at link protocol 4.47 or later, which takes both `+` of the classic entry in one transaction ([The classic entry in one transaction](LinkHitec.md#the-classic-entry-in-one-transaction)); below 4.47 refused, nothing sent |
| the voltage | a session at another voltage than the rail's set point switches the node's other ports off and keeps them off until it ends (board 4's rule). With another port on, the screen asks first: `KST AT 5.00V SWITCHES S1, S2, S4 OFF`, CANCEL or `HOLD 2s: CONNECT`. With the set point not read (no SRV_PW frame yet) it asks whenever another port is on. After the session the set point and the ports stay as it left them |
| exchanges | at most 2 KST exchanges and one HITEC pass every 10ms pass of `rio`, each a tunnel job |
| the tunnel held | while a session holds a node port or an operation is on its way, once a snapshot completed on the link: no snapshot pass, and each exchange is in session mode |
| a tunnel job that times out, goes unanswered, ends with the link or stays BUSY in a session | an error of the panel: STOP latched, both IOmcus SAFE, every output off |
| the tunnel lost while a session holds a node port | an error of the panel, once a loss, unless the panel's STOP is latched already; an operation on its way ends NO ANSWER |
| every new stop of the panel | both link modules abort: a command not sent is dropped, an ABORT follows once the tunnel runs again; the node's all-off writes switch the session's supply off |
| a KST outcome that is a fault | an error of the panel, as on a local port |
| no node target and no session | no traffic to the node's KST and HITEC pages |

A KST WRITE through the tunnel is the panel's 6 staged windows, the
command and 2 VIEW writes, 4 registers a frame, with status reads every
50ms between; the servo's bytes go between the node's IOmcu and the servo.
`test_rio_prog` and `test_rio_prog_hitec` run both programmers through
the tunnel model against the IOmcu's KST and HITEC pages: ENTER, READ ALL,
WRITE, LEAVE, OPEN and CLOSE, each gate, a NACK, the tunnel's failures in
a session and idle, a stop, the link's loss and the 32-bit clock's wrap.

Not measured: the time of a KST write and of a Hitec session through
the tunnel.

### ESC programming on the node's ports

MOTOR & ESC > PROGRAM's ESC wire and YGE pages program an ESC
(electronic speed controller) on `NODE S1` to `NODE S9`. Their PORT row
lists the local targets first, then each node port the node has a target
on. A second ESC wire link module and a second YGE link module run on
`rio` (`shared/node_link/rio_esc.c`, in the same service as the KST and HITEC
ones). The node's IOmcu runs the session as the local one does
([LinkEsc](LinkEsc.md), [LinkYge](LinkYge.md)).

| Page | Target of `NODE S<k>` on the node's IOmcu |
| --- | --- |
| ESC wire | the OUTPUTS slot (low or high page) whose PIN is S<k>'s GPIO and that renders a throttle channel; else the programming port on that pin with a DShot function (`LINK_EW_TARGET_PORT`) |
| YGE | the programming port whose PIN is S<k>'s GPIO |

| Rule | Value |
| --- | --- |
| CONNECT (OPEN) | taken with the tunnel up, no other session on a node port (KST, HITEC, or the other ESC page), a snapshot younger than 2500ms, board 4, a target on the pin, no BEC on the port, no STOP latched, the panel's bench SAFE and the node's frame SAFE, judged in that order; else BUSY and nothing sent, with `NODE S3:` and the reason on the page |
| a node ARMED for a run that drives the port's throttle | refused as the node not SAFE |
| SWITCHED supply | VOLTAGE 0.80V to 8.40V (the rail's set point range) and no current limit of the panel; the SUPPLY screen's limits apply to local ports only. Board 4 feeds the ESC from the rail through the port's switch; a voltage other than the rail's set point switches every other port off. With another port on, CONNECT is refused with `ESC AT 7.40V SWITCHES S1, S9 OFF. SWITCH THEM OFF FIRST, OR USE BY HAND`; with the set point not read it is refused whenever another port is on. BY HAND, or the set point's own voltage, is taken |
| exchanges | at most 2 of each module every 10ms pass of `rio`, each a tunnel job; a status read of ESC_WIRE (21 registers) is 6 jobs |
| the tunnel held | while a session holds a node port or a request is on its way, once a snapshot completed on the link |
| a tunnel job that times out (1000ms), goes unanswered, ends with the link or stays BUSY in a session | an error of the panel: STOP latched, both IOmcus SAFE, every output off; the page's STOP follows through the tunnel and parks the line with the supply off |
| the tunnel lost while a session holds a node port | an error of the panel, once a loss, unless its STOP is latched already; the node's PANEL LOST stop cuts the line and the supply on the node |
| every new stop of the panel | the page's STOP operation (`page_req_stop_follow()`) |
| a rising FAULT, `TORN`, `LOST`, a pin not given back | reported as on a local port, and an error of the panel; a pin not given back raises `ESC wire: NODE S3 did not take its pin back, no ARM. Tap TRY PIN AGAIN on PROGRAM.` |
| a command the full queue to `rio` loses (4 deep) | answered BUSY to the screen's model, which ends its wait |
| no node port named and no session | no traffic to the node's ESC_WIRE and YGE_PROG pages |

`test_rio_esc` and `test_rio_esc_yge` run both pages through the tunnel
model against the IOmcu's ESC_WIRE and YGE_PROG pages on the simulated
ESCs: OPEN, ENTER, READ, WRITE of a block, LEAVE and CLOSE, each gate,
the tunnel's failures in a session and idle, a stop, the link's loss,
`TORN`, a pin not given back and the 32-bit clock's wrap.
`test_esc_wire_node` and `test_yge_panel_node` hold the PORT rows and the
refusals.

Not measured: the time of a read and a write of an ESC through the
tunnel.

### The bench's one state

Every ARM of the node goes through the bench's one state
([Safety, Two IOmcus](Safety.md#two-iomcus-the-bench-and-the-servo-node)).
An ARM asked of the client directly, by ARM NODE or the SERVO NODE
screen, is dropped before it goes and handed to it; it sends SRV_ARM once
(SRV_RUN during a LIMIT RUN or RUDDER AUTO on a node port), or refuses
with a line on the band. ARM NODE is refused while the local
bench is ARMED: `DISARM FIRST: THE SERVO NODE ARMS BEFORE THE BENCH`. A
SAFE asked of the client goes as asked and switches the local bench to
SAFE too. SAFE NODE acts on its press, for a second or third contact as
well. A node ARMED by ARM NODE stays ARMED when SETUP > WIRELESS is left;
a local run started then adds the local bench, and the band reads
`ARMED MOTOR + NODE`. The node's STOP, PANEL LOST, IOmcu loss, a trip or a
fault while it drives, and a node ARMED without the panel's ARM, are
errors of the panel.

### The panel's ACCEPT

The node answers every page tunnel job of a link that is not accepted
CLOSED. The panel sends SRV_ACCEPT (0x23: a paired panel is accepted at once
while APP MODE is on, else the node's accept card asks for a 2s hold there; it
ends the node's latch without arming)
through the bench's one state when a screen comes to need the tunnel
(`srv_accept.h`):

| Screen | Needs the tunnel |
| --- | --- |
| OUTPUTS | with the servo node on and linked: the board switch and the node's bindings |
| SERVO's LIVE, SWEEP, RUDDER, TEST, LIMIT RUN, RUDDER AUTO, KST and HITEC | with SERVO's target on a node port: ARM and START check the node's OUTPUTS and CHAN_CFG, for LIMIT RUN and RUDDER AUTO its PROG |
| SERVO NODE | on its TEST and BUS tabs: START and READ ALL 9 check the node's pages |
| MOTOR's ESC wire and YGE programmers | while open with the node on: the node ports they offer are read through the tunnel, so no port needs to be picked first |

One SRV_ACCEPT goes for each time a screen comes to need it. The band
reads CONFIRM ON NODE while the card waits, as for ARM's card. None goes
while the link already holds a card, while the pair holds or waits for
any card, while the node reads other than SAFE, while the local bench is
ARMED or arming, or while the panel's STOP is latched; a need that finds
one of them asks once they end. While the need stands no second
SRV_ACCEPT goes, whether the card is held, closed without its hold or
given up at 11000ms; leaving the screen and opening it again asks again.
A new link asks again.

A node whose frame carries flag 0x2000 asks nobody. On a new link the panel
sends it SRV_ACCEPT by itself. That ACCEPT is never an answer to a STOP:

- A STOP pressed on the node, its stall stop, or PANEL LOST while the link
  stands latches the panel's own STOP, also with nothing on. The band names the
  node.
- The 2s hold of STOP on the panel resets it. The panel sends SRV_ACCEPT after
  that, once the node's frame shows no STOP flag any more.
- A STOP found on a new link is treated the same way.
- After a STOP of its own the node takes no such ACCEPT before it has seen the
  panel's STOP; it opens the card instead.

A CENTER row, a port's set-up and a batch's step end at the node's STOP, at
PANEL LOST and at an error of the node in the frame that shows it, and need a new
hold. An older node, or one with APP
MODE off, asks for the hold, and the panel says so.

## Bonding

The node bonds with the panel and with the phone app by LE (Low Energy)
Secure Connections with Numeric Comparison: both ends show the same
6-digit number and the operator confirms it on both. The key has 16 bytes; both ends keep it in
NVS (non-volatile storage) across restarts. The node keeps 3 bonds at most.

Pairing, once per panel and node. The steps are the same on the servo node
and the servo node(9x); the band's name, `SERVO NODE(9x)`, is the only
difference. The node bound and linked comes first: SETUP > WIRELESS > SERVO
NODE, Servo node ON, the node chosen under `Scan for node`. Without a link
`Pair node` is grey and reads `NO LINK TO THE NODE`.

1. On the node: restart it. Switch its supply off and on, as the splash
   shows only after a power-on or a restart.
2. Within the splash's 10s, tap `MENU`. After the 10s the overview has no
   `MENU`: restart the node again.
3. Tap `BOND >`. The BOND screen opens.
4. Hold `PAIR` for 2s: the pairing window opens for 30s.
5. On the panel, within the 30s: SETUP > WIRELESS > SERVO NODE, hold `Pair node`
   for 2s.
6. Both screens show the number, for 30s at most. Compare them. On the
   node hold `SAME NUMBER` for 2s, on the panel hold `Same number` for 2s.
   `NO` on the node and `Not the same number` on the panel refuse on the
   press.
7. The node shows `PAIRED`, the panel `BONDED`.

The node shows `MENÜ`, `BOND >` and `KOPPELN` when its LANGUAGE choice or the
linked panel's language is German. When no number comes within the 30s the
panel shows `PAIRING FAILED` for 3s and the band reads `PAIRING FAILED. ON THE
NODE: RESTART, MENU IN 10s, BOND, HOLD PAIR. THEN HOLD Pair node AGAIN`: start
again at step 1.

The panel pairs, forgets the bond and unbinds only on a SAFE bench with every
supply off, and takes no ARM and no ON while a pairing runs
([Safety](Safety.md)). A node fed from the panel's supply or from a port cannot
be paired that way: feed it from another source for the pairing.

Pairing the phone app, once per phone and node:

1. On the node: restart it, tap `MENU` on the splash, then `BOND >`, and hold `PAIR` for 2s. The
   window is open for 30s.
2. In the app: the `SERVO NODE` page, `PAIR WITH NODE`, then `START PAIRING`
   within the 30s.
3. Android's pairing dialog and the node show the number. Compare them.
   Confirm in Android's dialog, and hold `SAME NUMBER` on the node for 2s.
4. The node shows `PAIRED`; the app's row `BOND` reads bonded.

The bond takes one of the node's 3 places, as a panel's does.

While the rail or a port is on, the BOND screen shows `ALL OFF` at the
foot's right (96x48px at x 216) in every pairing state, the comparison and its wait included. A
press on it switches the rail and every port off at once, without a hold.

![The BOND screen: the panel bonded, PAIR 1.2s into its hold](img/node-srv-bond.png)

![The pairing window with 21s left, an app linked without a bond](img/node-srv-bond-open.png)

![The comparison: 123 456, 24s left](img/node-srv-bond-cmp.png)

Outside its window the node refuses every pairing before a key exists. A
pairing without the comparison or with a shorter key leaves
no bond: the node deletes its keys and ends the link.

The node takes each CONTROL write by its op and the link
(`rcnode_srv_bond_class()`); a refused write gets ATT error 0x80
(`RCNODE_ATT_BOND`):

| Write | Any central, APP MODE on | Any central, APP MODE off | Bonded central |
| --- | --- | --- | --- |
| reads, SRV_KA, SRV_KAT, SRV_STOP, SRV_SAFE, SRV_POWER OFF, SRV_SOURCE OFF, SRV_PWREP, SRV_WINREP, SRV_TRIP 0xFF (the report), LANG | yes | yes | yes |
| SRV_ARM, SRV_POWER ON, SRV_SETMV, SRV_TRIP, SRV_PEAKS | yes | no | yes |
| SRV_ACCEPT, SRV_SOURCE PASS or BENCH, SRV_CMD, SRV_TUN, SRV_THR, SRV_SUB, SRV_STALL, SRV_RUN, SRV_GRANT | no | no | yes |

SRV_RUN is the panel's: the phone app does not send it, and its RUN
card's hold grants the run's later ARMs without a card, more than an
unbonded central's ARM with the card. An unbonded central's SRV_RUN gets 0x80 with
APP MODE on or off, and its RUN card never opens.

While APP MODE is on, on board 4 with IOmcu protocol 4.44 or later, the BOND
screen says `A PAIRED PANEL STARTS A RUN WITHOUT A HOLD HERE`
([The panel's grant](#the-panels-grant)).

STOP, SAFE and every OFF pass from every central. APP MODE is on by
default: the phone app links, reads, arms (with the node's card unbonded,
without it bonded: [The ARM card](#the-arm-card)), sets the rail's voltage (SRV_SETMV) and each port's critical
limit (SRV_TRIP), and switches the rail and ports. The row `APP MODE`
of the BOND screen reads `ON` in green or `OFF` in amber. The button below it,
140px wide, names the action: `SWITCH APP MODE OFF` while it is on and
`SWITCH APP MODE ON` while it is off. A 2s hold on it switches the mode; the
node keeps it. A mode the node could not store is in force and
shows in red, with `NOT SAVED YET, THE NODE RETRIES: KEEP IT ON` in the middle
of the screen, until it is stored; a restart before that may bring the mode
before it. The node writes it again after 10s, then after twice the wait each
time, 1h at most, and only while it is SAFE with the rail and the ports off:
a flash write stalls the node. It writes the mode in force and never switches
it. A stored mode that cannot be read at the start gives
`OFF` in red and `APP MODE NOT READABLE: OFF UNTIL SWITCHED ON HERE`. With APP
MODE off an unbonded central reads and switches off only. A second record marks
that a mode was stored, so a damaged one, which NVS (non-volatile storage) drops,
counts as not readable; with all of NVS erased, or the flash page of both lost,
APP MODE is ON as on a new node.

Every servo frame (RCNODE_T_SRV) carries both for the link it goes on:
flag 0x0200 (`RCNODE_SF_BONDED`) while the node counts the link as bonded,
flag 0x0400 (`RCNODE_SF_APP_MODE`) while APP MODE is on.

What the node shows:

| Where | Bonded link | Link without a bond |
| --- | --- | --- |
| the band's link word | the panel's name, else `BONDED` | `APP LINK`, amber |
| the ARM card, under the address | `BONDED PANEL`, green | `UNBONDED CENTRAL`, amber |
| the BOND screen's THIS LINK | `BONDED`, green | `UNBONDED`, amber |

Each link encrypts with the stored key. The panel starts the encryption
itself. Android encrypts a bonded link only when the peripheral asks or an
attribute needs it, and no attribute of the node needs encryption: an
unbonded app still reads. So the node asks. When a central connects whose
identity address has keys in the node's store, the node sends a Security
Request at once (`node_srv_bsec_connected()`, `nbd_should_secure()`). The
controller resolves a phone's private address with the stored IRK
(identity resolving key) before the lookup. A central without stored
keys gets no request, and no pairing dialog opens on an unbonded phone.
The console log names each case (`stored bond, security request rc 0`,
`no stored bond, no security request`).

| After the Security Request | What the node does |
| --- | --- |
| the central encrypts with the stored key | the link is a bond: `BONDED`, flag 0x0200 |
| the encryption fails | it keeps its keys; the link counts as unbonded |
| the central lost its key and asks to pair | outside the window it keeps its old keys and refuses; inside the window it deletes them and the pairing runs |
| the central does not answer | the link stays plain and counts as unbonded |

The panel starts encryption on each link to the node it holds a key for.
Its SETUP row `Bond` reads `CHECKING`, then `BONDED`. Until then it sends
the writes of the first row only, and refuses ARM NODE and every run on
the node's outputs with `NO SERVO NODE ARM WITHOUT A BOND: PAIR THE SERVO
NODE FIRST`.

| Case | What happens | What to do |
| --- | --- | --- |
| the node lost the bond (FORGET ALL, flash erased) | the panel's encryption fails; `Bond` reads `LOST: PAIR AGAIN` | pair again; the panel deletes its old key first |
| the panel lost the bond (`Forget bond`) | `Bond` reads `NOT BONDED` | pair again; the node, its window open, replaces the old key |
| node replaced | the new node has no bond; UNBIND deletes the old node's key | bind the new node, pair |
| panel replaced | the node still holds the old panel's bond | FORGET ALL on the node, pair |
| 3 bonds on the node | the node shows `BONDS FULL: FORGET ALL FIRST` | FORGET ALL, pair |
| the link ends during the comparison | both sides show the pairing failed | pair again |
| node firmware before bonding | the pairing fails | update the node |
| panel firmware before bonding | the node refuses the panel's own writes with 0x80 | update the panel |

`FORGET ALL` on the node (2s hold) deletes every bond and ends the link.
`Forget bond` on the panel (2s hold) deletes the panel's key for the node.
While the last frame of the node, however old, reads other than SAFE, or its
rail or a port on, neither it nor `Pair node` takes a hold and UNBIND is refused;
the line reads `NODE ARMED: SAFE NODE FIRST` or `NODE'S RAIL OR A PORT ON: ALL OFF FIRST`, since without the bond no command
of the panel but STOP, SAFE and the OFFs reaches the node.

### The panel's motor run

A MOTOR & ESC run whose throttle outputs are on the node
([Screens, MOTOR & ESC on the servo node](Screens-bench.md#motor--esc-on-the-servo-node))
writes through the panel's client (`srv_thr.c`):

| Write | When |
| --- | --- |
| SRV_THR, the run's THROTTLE and its outputs | at once when the node is ARMED for the run, then every 50ms: 0 until the bench is ARMED, the node took a 0 and the run asked 0 after it, or ESC STICK its first stick position; 0 again after 150ms in which none reached the node, until the run asks 0; seq counts up by 1 and wraps 255 to 0, and starts at 0 on each link |
| SRV_THR of 0 | at once after the SRV_STOP of a stop, and at the run's end; again when it timed out; no value but 0 while the panel stands stopped |
| SRV_SUB slot 0, BENCH registers 0 to 12, period 1 (50ms) | while the run's motors are on the node; again 250ms after a refusal (no card held on the link yet), at once after a timeout, and on each new link |
| SRV_SUB slot 1, SENSE register FLAGS (12), period 1 (50ms) | with slot 0, after it, by the same rules: the INA228's clip bit beside its readings |
| SRV_SUB slot 0, period 0 | once, when the motors leave the node |
| no SRV_THR, no SRV_SUB | on a link without the bond; each change of the bond starts both anew (seq 0, SUB owed); the bond's end in a run is an error: STOP latched, SRV_STOP at once, the node's THROTTLE 0 at 150ms |

SRV_THR and SRV_SUB go after STOP, SAFE and the OFFs, and before a
KEEPALIVE that is due while the last one is younger than 150ms. While
the run drives, one other write at most goes between two THROTTLEs: a
THROTTLE that is due after another write (a KEEPALIVE, a SUB, the
tunnel) goes before everything but STOP, SAFE and the OFFs, and a SUB
gets a turn only right after a THROTTLE. On a link whose writes take
60ms two THROTTLEs are 120ms apart at most, under the node's 150ms. A
THROTTLE of 0 owed never waits. The page's age is the time since it arrived plus its own `age_ms`.

## One central at a time

The node keeps one Bluetooth LE link. A panel and a phone are never linked at
once, nor are two panels: the one that connects first holds the node. While it
does, the node advertises once every 1000ms with the same data as without a
link, so nothing in it names the panel. A second central that connects is turned
away with the disconnect reason 0x14, and nothing it writes is taken. The
disconnect is asked again every 100ms until the connection is gone
(`firmware/nodecore/ble/nc_link.h`). A panel then shows `TAKEN BY ANOTHER
DEVICE` in SETUP > WIRELESS, and a plane's batch names it before the start. It
tries again after 1000ms and links once the node is free. A panel that restarts
reads the same until its own old link has timed out on the node. The node
latches PANEL LOST when a link ends, so the next central starts on a SAFE
node with every output off. An ARM or an ACCEPT ends the latch: held on the
node's card, or without it from a bond while APP MODE is on. Every central is judged by the same rules: its KEEPALIVE, its
STOP, its ARM through the card, its ONs after the card.

Current limitation: a second central cannot watch or stop the node while
the first is linked. Its STOP reaches the node only on its own link. The
node's screen keeps `RAIL OFF` and `PORT OFF`, or the RUN page's `STOP`, which act on the press
whatever central is linked.

## The pages it reads

The rows from PASS on in the table of
[The link to the Core2350B](Nodes.md#the-link-to-the-core2350b) feed the
screen: PASS and PASS_STAT on board 3 and on board 4 from 4.46, CHANNELS
and CHANNELS_HI on board 4 before 4.46 (it has no PASS page there; with
PASS the screen needs no commanded pulse), POWER's 16 registers on board
4 from 4.49 (13 from 4.44, 6 before; `RAIL_MA` the last), POWER's
`CRIT_MA` every 500ms on a link that sent SRV_TRIP, BENCH while an
output is bound as a throttle, OUTPUTS and CHAN_CFG with their HI halves
and PROG every 1000ms on both. With PASS they add about 220 link frames a
second (PASS 160, BENCH 65 while a throttle is bound, PASS_STAT 16, OUTPUTS
and CHAN_CFG 32, PROG 1): at 17 bytes a frame at most and 10 bits a byte, about 4% of
the 1Mbaud line.

Only a DATA answer goes into the screen. A read answered NACK BAD_PAGE
is a page the IOmcu does not have: the row counts as read, its page
reads 0 and is never shown as a figure, and the row stays missing until
the next IDENTITY. PASS or PASS_STAT missing on a board 4 of 4.46, as
the servo node(9x) console image answers, takes the screen to CHANNELS and
CHANNELS_HI and the commanded pulse, as on a board 4 before 4.46. Any
other answer to a read is not taken and the row is read again at its
period.

## Frames and language

A frame is drawn every 100ms, and at once after a tap or a change of the
hold's bar. The band, the graph and the tile area are each drawn only when
what they show changed, and only what was drawn goes to the display. The
frame of 153,600 bytes lives in the PSRAM; without PSRAM or without the
display the node runs without a screen, and the link, the policy and the
heartbeat do not wait on it.

The texts follow LANGUAGE ([MENU](#menu)): `ENGLISH` and `DEUTSCH` hold
on every page, linked or not; with `FROM THE PANEL`, the default, they
are English unless a linked panel wrote LANG German, and English without
a link. `SAFE`, `ARMED`, `FAILSAFE`,
`STANDALONE`, `STOP`, `PASS-THROUGH` and `BENCH` stay English.
