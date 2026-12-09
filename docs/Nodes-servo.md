# The servo node's screen

<sub>**English** · [Deutsch](Nodes-servo-de.md)</sub>

The servo node's ES3C28P ([The servo node](Nodes.md#the-servo-node)) shows
the outputs of the IOmcu it polls on its 320x240 touch screen: board 3,
the Core2350B, or board 4, the rsn9 carrier's RP2354B. The screen reads
the pages of [The link to the Core2350B](Nodes.md#the-link-to-the-core2350b)
and writes nothing to the IOmcu. The code is
`firmware/node/main/node_srv_view.c` (model, layout, texts),
`node_srv_draw.c` (drawing), `node_srv_touch.c` (touch) and
`node_srv_disp.c` (the `sdisp` task); the first three run in the host
suite and in `tools/render_node.py`, which draws the pictures on this
page.

## The overview

![The servo node with 3 active outputs](img/node-srv-3.png)

| Part | Box | Content |
| --- | --- | --- |
| band | y 0 to 22 | `REMOTE SERVO`; the link dot and `LINKED`, `STANDALONE`, `PANEL LOST`, `STOP` or `IOMCU LOST` from x 180; the state pill at x 256, 60x14: `SAFE`, `ARMED` in red, `FAILSAFE` in amber |
| graph | x 4, 312 wide, from y 26 to 4px above the tiles | each active output's current over 10s, one colour per output; the scale's top 1A, 2A, 3A, 5A, 10A, 20A or 30A, the first at or above the largest sample; top right the rail's voltage (board 3 the PD mini's output, board 4 RAIL_V) and the active outputs' current together |
| tiles, 1 to 3 active | one row 62px high, 312px, 154px and 155px, or 102px wide | `S<k> PT` (PASS-THROUGH) or `S<k> BN` (BENCH), the voltage, pulse out, the current, `PK` and the peak |
| tiles, 4 to 9 active | 3 a row, 40px high, 102px wide, 3px gaps | label, voltage, pulse out, current |

The graph is 144px high with 0 to 3 active outputs, 123px with 4 to 6 and
80px with 7 to 9. The tiles end 4px above the screen's foot.

![One active output: one tile of 312px](img/node-srv-1.png)

An output is active by the IOmcu's own rule for the rail: its SOURCE on
PASS is PASS-THROUGH (board 3 only), a slot of OUTPUTS or OUTPUTS_HI is
bound to its pin, or a programming port of PROG with a function other
than NONE holds its pin (`S3 PG`, a programming session or the port's
pulse; a port refused in FLAGS holds none). SOURCE BENCH, every channel's at the IOmcu's start, is not active
by itself. An inactive output has no tile and no trace; the tiles close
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
DShot slot, or, once CHAN_CFG has been read, a slot whose first channel's
ROLE is the throttle) has no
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
and peak, voltage and port power. A throttle shows THROTTLE in place of
pulse out and SPEED in place of current. Board 3 measures both pulses;
board 4 shows the pulse its PWM slot is commanded to while ARMED
(CHAN_CFG's MIN_US plus the command's share of MAX_US - MIN_US) and `--`
for pulse in, frame rate and missed frames. An output that goes inactive
while its view is open returns the screen to the overview.

## Touch

| Touch | Does |
| --- | --- |
| a tap on a tile | opens its channel view |
| a tap on the channel view's band | back to the overview |
| a hold of 2s anywhere | resets every output's peak, once, while still held; from 300ms the band reads `RESET PEAKS` over a filling bar |

![A hold of 1.2s: the bar at 60%](img/node-srv-hold.png)

The FT6336G is read every 20ms on the board's I2C bus (IO16 SDA, IO15
SCL, 400kHz). A press starts on the first read that sees a finger and
ends 60ms after the last one that did; a press that ends before the hold
is a tap. The hold fires on the first read 2000ms or more into the press,
while the finger is down, once.

## The pages it reads

The rows from PASS on in the table of
[The link to the Core2350B](Nodes.md#the-link-to-the-core2350b) feed the
screen: PASS and PASS_STAT on board 3, CHANNELS and CHANNELS_HI on board
4 (it has no PASS page; board 3 needs no commanded pulse), BENCH while an
output is bound as a throttle, OUTPUTS and CHAN_CFG with their HI halves
and PROG every 1000ms on both. On board 3 they add about 220 link frames a
second (PASS 160, BENCH 65 while a throttle is bound, PASS_STAT 16, OUTPUTS
and CHAN_CFG 32, PROG 1): at 17 bytes a frame at most and 10 bits a byte, about 4% of
the 1Mbaud line.

## Frames and language

A frame is drawn every 100ms, and at once after a tap or a change of the
hold's bar. The band, the graph and the tile area are each drawn only when
what they show changed, and only what was drawn goes to the display. The
frame of 153,600 bytes lives in the PSRAM; without PSRAM or without the
display the node runs without a screen, and the link, the policy and the
heartbeat do not wait on it.

The texts are English unless a linked panel wrote LANG German; without a
link they are English. `REMOTE SERVO`, `SAFE`, `ARMED`, `FAILSAFE`,
`STANDALONE`, `STOP`, `PASS-THROUGH` and `BENCH` stay English.
