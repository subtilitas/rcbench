# Screens: working on the bench

<sub>**English** · [Deutsch](Screens-bench-de.md)</sub>

For every tile of the start page this page says what you can do with it. Each
section begins with a picture and the first steps. All details follow under "in
detail". New here? Begin with [your first servo](FirstServo.md) or [Connect and
test a motor](FirstMotor.md).

The bar at the top and the buttons to hold are explained in [Screens](Screens.md),
the tiles of SETUP in [Screens: SETUP](Screens-setup.md).

- [Motor & ESC](#motor--esc)
- [Servo](#servo)
- [Supply](#supply)
- [Receiver](#receiver)
- [Logs](#logs)
- [Files](#files)
- [Balancing](#balancing)

## Motor & ESC

![MOTOR & ESC with 7 numbers: LIVE and PROGRAM, plot, throttle, DISARM, readings, TARGET, OPTIONS](img/menu-motor.png)

MOTOR & ESC runs a motor and shows its values. Under PROGRAM you set up the ESC
(electronic speed controller), which sits between battery and motor.

**What you need:** a motor mounted solid without a propeller, its ESC and the
battery of the ESC. The ESC is plugged into the servo port (J2), the left one.
Only signal and minus go to the RCbench, the middle wire stays free.

**The first time here?** [Connect and test a motor](FirstMotor.md) takes you
from the plug to the throttle, with pictures. After that it always goes like this:

1. Tap MOTOR & ESC. TARGET reads the place of your ESC.
2. Connect the battery to the ESC last.
3. Hold ARM (switch on) for 2 seconds. The top reads ARMED (switched on).
4. Drag the THROTTLE bar.
5. Tap DISARM (switch off). The top reads SAFE again (at rest, no signal).
6. Unplug the battery first.

**What you can do here:**

- **LIVE:** run the motor.
- **PLOT:** see how the values changed over the last 30 seconds.
- **TABLE:** all values as numbers, each with its highest or lowest.
- **RESET PEAKS:** clear the highest values kept, for example before you compare two
  propellers.
- **RENAME LOG:** give the last recording a name, for example that of the motor.
- **OPTIONS:** enter battery and motor and set the throttle range.
- **PROGRAM:** change the settings in the ESC.

### Set up the ESC

![PROGRAM with 3 rows: ESCs by throttle stick, ESCs with AM32, Bluejay, BLHeli_S or ESCape32, ESCs from YGE](img/menu-program.png)

Tap PROGRAM at the top and choose the row that suits your ESC:

- **AM32, Bluejay, BLHeli_S, ESCape32:** the RCbench reads the settings over the
  signal cable. You change them on the panel. [How it works](EscWire.md)
- **YGE ESCs:** the same for ESCs from YGE, over the telemetry cable.
  [How it works](YgeProgramming.md)
- **ESCs via throttle stick:** for ESCs that you set up with transmitter and beeps
  otherwise. The RCbench moves the stick and counts along. You need a small extra
  circuit for it. [How it works](StickProgramming.md)

### Extras for motors

- **Voltage, current and power** are measured by the [power node](Nodes.md), a small
  meter between battery and ESC. It sends over Bluetooth. Without it there are
  dashes, unless your ESC reports the values itself.
- **The speed** comes from an ESC that can do DShot. Choose DSHOT300 BIDIR instead of
  MOTOR PWM on [OUTPUTS](Screens-setup.md#outputs) for it.
- **BALANCE** helps with balancing. You need the [balance node](Balance.md) for it.

### MOTOR & ESC in detail

![Motor and ESC](img/motor-plot.png)

MOTOR & ESC has two tasks along the top: LIVE and PROGRAM (German `LIVE`,
`PROGRAMMIEREN`). Each tab is 150 x 40px, starting at body y 8; the page
below starts at y 56. The menu tile always opens LIVE. Tap a tab to switch
tasks. This does not add a navigation level or change LIVE's selected
view, PLOT or TABLE. RENAME LOG (German `LOG UMBENENNEN`) stands in the
same row on LIVE and on PROGRAM's list, 180 x 40px from x 449 to the left
column's edge at x 629 ([RENAME LOG](#rename-log)). GRAPH (German
`GRAFIK`), 110 x 40px from x 331, stands left of it once a MOTOR log has
closed since power-on ([GRAPH on the result cards](#graph-on-the-result-cards)).

| Task | The left column, 620px |
| --- | --- |
| LIVE | the plot or the table over the throttle |
| PROGRAM | the list of ESC programmers; a row opens its session over the whole body ([PROGRAM](#program)) |

The footer reads `[MOTOR & ESC] [ARM / DISARM] [OPTIONS]`
([The footer and the settings list](Screens.md#the-footer-and-the-settings-list)).
Its left slot names TARGET's protocol and pins; OPTIONS opens the 8 ESC
settings ([MOTOR & ESC settings](#motor--esc-settings)).

MOTOR & ESC uses two columns, like SERVO: a 620px task area on the left and
a 380px rail on the right. This keeps readings clear of the throttle
controls. From top to bottom, the rail contains the three temperatures
on one line at body y 12, `ESC 44°C  MOT --  MCU 38°C`, four readouts
(each 56px tall with 32 x 44 numerals), and the CONTROL card. That card
has a title line showing the run's mAh and Wh, a 48px TARGET row and a
48px RESET PEAKS button. Both columns end at body y 436; the throttle's
keys end 48px above ARM.

ARM spans the footer's middle slot, body y 444 to 492, x 348 to 676. It
works on LIVE and on the PROGRAM list. A session opened from PROGRAM covers
the rail and the footer. When enabled, the rotary knob changes throttle on
LIVE ([the knob](Screens-setup.md#panel-the-rotary-knob)). It has no effect on PROGRAM or
over the settings list.

The home tag moves up one navigation level:

| From | The home tag leads to |
| --- | --- |
| the keypad over the settings list | the list; the value is not changed |
| the settings list | LIVE or PROGRAM, through the leave warning while a change is unwritten |
| a session on PROGRAM | one level up in the session; from its top, PROGRAM's list ([PROGRAM](#program)) |
| RENAME LOG's keyboard | LIVE or PROGRAM's list; nothing is renamed |
| LIVE or PROGRAM's list | the menu; the bench switches to SAFE |

### TARGET names the protocol and the pins

The CONTROL card begins with TARGET: an 88px label and a 25-character
value field naming the protocol and pins driven by the throttle, for
example `GPIO 0 GPIO 1 DSHOT300`, on the rbmod carrier `J2-1,2 DSHOT300`. These are pins assigned to MOTOR PWM or a
DShot protocol, read from the same SETUP > OUTPUTS pages used by the
IOmcu's throttle role. Pins appear in pin order. Any that do not fit are
counted: GPIO 0 through GPIO 7 assigned to DSHOT300 appear as
`GPIO 0 GPIO 1 +6 DSHOT300`.

A programming port whose FUNCTION is DSHOT150, DSHOT300 or DSHOT600 and whose
pin the IOmcu holds follows the pins as `PORT n`, and counts with them. A
port alone is named in full where it fits, `GPIO 14 PROG PORT 2 DSHOT300` (28
characters), as `GPIO 14 PORT 2 DSHOT300` (23 characters) in the CONTROL
card's 25, and as `PORT 2 DSHOT300` in a shorter field.

| TARGET reads | Condition |
| --- | --- |
| `GPIO 0 GPIO 1 DSHOT300` | one protocol drives every throttle pin |
| `GPIO 0 GPIO 4 MIXED` | the throttle pins run on two or more protocols, or one of them on a rate no OUTPUTS protocol has |
| `GPIO 0 GPIO 1` | every throttle pin runs on a rate no OUTPUTS protocol has |
| `NO MOTOR PIN` | the binding is read and neither a pin nor a programming port is bound as a motor; warning colour |
| `PINS NOT READ` | no binding was read: the link is down, the pages did not read, or no pin map exists for the board; warning colour |

With DShot programming ports:

| TARGET reads | Condition |
| --- | --- |
| `GPIO 14 PORT 2 DSHOT300` | a DSHOT300 programming port on GPIO 14 drives the throttle and no pin is bound as a motor |
| `GPIO 0 PORT 2 DSHOT300` | GPIO 0 bound as DSHOT300 and a DSHOT300 port |
| `GPIO 0 PORT 2 MIXED` | the pins and the ports run at different rates, or the pins at a rate no catalogue protocol has |

![TARGET names PROG PORT 2 as DSHOT300](img/motor-port.png)

The throttle still moves in the two warning states. ARM switches the whole
bank to ARMED, not only the pins named here.

Tap TARGET to open [OUTPUTS](Screens-setup.md#outputs). It opens the protocol assigned to
the throttle pins, the PROG PORT entry if a DShot programming port alone
drives the throttle, or the overview if several protocols are assigned or
none is known. Leaving MOTOR & ESC switches the bench to SAFE.

The home tag on OUTPUTS returns to the task where TARGET was tapped. If
another screen is opened in between, the next entry to MOTOR & ESC starts
on LIVE, as from the menu tile. TARGET is grey and takes no press under any of these conditions:

| Condition | Why |
| --- | --- |
| ARMED, an unanswered ARM request, or an unanswered DISARM request | a binding changes the pins the bench drives |
| ARM held | the press is ARM's |
| the [servo programmer](ServoProgrammer.md) holds a port | ARM is locked for the same reason |

### MOTOR & ESC on the servo node

Motors can run on the outputs S1 to S9 of a servo node(9x)
(board 4). Bind them on [OUTPUTS](Screens-setup.md#outputs), board `SERVO NODE`, as
DShot, bidirectional DShot, MOTOR PWM or a DShot programming port. TARGET
then names them as `NODE S3` (German `MODUL S3`), and a tap on TARGET opens
OUTPUTS on the node's board. The node's throttle outputs are read from its
IOmcu's OUTPUTS, CHAN_CFG and PROG pages by the rules the node itself
applies, so the outputs the panel names are the ones the node takes.

| TARGET reads | Condition |
| --- | --- |
| `NODE S3` | S3 of the node is a throttle, and no pin or port of the bench's IOmcu is |
| `NODE S3 NODE S5` | two node outputs; as many as fit, then `+N` |
| `GPIO 0 NODE S3` in the warning colour | throttle outputs on both boards: ARM is refused |

ARM arms the node first, then the bench's IOmcu, as every run that uses
the node ([Safety, Two IOmcus](Safety.md#two-iomcus-the-bench-and-the-servo-node)):
the band reads `CONFIRM ON NODE`, or `NODE RAIL ON` while the node's rail is
on, until the node's card is held 2s on its screen, within 10s, then `ARMED MOTOR + NODE`. The node is armed for the
throttle role alone; the bench's IOmcu for its throttle role as in every
MOTOR & ESC run. The rail and the node's ports are not switched. The
node's IOmcu derives the speed from bidirectional DShot with the motor's
pole count, as the bench's does: the panel writes the count to it through
the page tunnel on each link, on each change while the run does not
drive, and again 1000ms after a write that was not acknowledged. It writes Idle
pulse and Full pulse the same way into every throttle-role channel of the
node's CHAN_CFG pages while the snapshot shows one that does not hold
them, again 1000ms after its last write. A restart of the node's IOmcu
with the link standing sets its pole count back to 0: the panel reads the
IOmcu's uptime every 500ms, takes an uptime more than 500ms behind the
last one plus the time between the reads as a restart, and then writes
the count again and judges the endpoints only from a snapshot pass that
started after it. The endpoints write and a binding write of OUTPUTS never
run on one reading: while the endpoints write is on its way a tap on the
node's grid is refused (`WAIT: THE LAST WRITE IS ON ITS WAY`), and the
endpoints are judged and written only from a snapshot pass that started
after the last binding write ended. ARM needs an uptime read younger than 1000ms; a restart
in the last 500ms before the hold can go unseen. ARM is
refused, with nothing written, for these reasons, in this order:

| Band line | Condition |
| --- | --- |
| `NO ARM: THE MOTOR OUTPUTS CHANGED SINCE THE PRESS, SEE TARGET: HOLD ARM AGAIN` | the bench's or the node's throttle outputs in force are not the ones TARGET showed when ARM was pressed; the node's count as gone when its snapshot is 2500ms old. The ARM goes to no board |
| `NO ARM: THE LINK TO THE SERVO NODE IS NOT BONDED: PAIR THE SERVO NODE FIRST` | the link to the node is not bonded ([Nodes-servo, Bonding](Nodes-servo.md#bonding)) |
| `NO ARM: MOTOR PINS ON THE BENCH AND THE SERVO NODE. LEAVE ONE BOARD'S ON OUTPUTS` | throttle outputs on the bench's IOmcu and on the node |
| `NO ARM: THIS RUN NEEDS A SERVO NODE(9x). BIND ONE UNDER WIRELESS IN SETUP` | the node's IOmcu is not board 4 |
| `NO ARM YET: THE SERVO NODE HAS NOT TAKEN THE MOTOR'S POLE COUNT. WAIT, HOLD ARM AGAIN` | the node's IOmcu has not acknowledged MOTOR & ESC's pole count on this link |
| `NO ARM YET: THE SERVO NODE LACKS IDLE AND FULL PULSE. WAIT A MOMENT, HOLD ARM AGAIN` | the snapshot shows a throttle-role channel of the node's CHAN_CFG (and CHAN_CFG_HI from protocol 4.41) whose range is not Idle pulse to Full pulse |
| `NO ARM YET: THE SERVO NODE'S RAIL IS NOT READ. WAIT A MOMENT, HOLD ARM AGAIN` | no rail packet from the node within 500ms |
| `NO ARM: A BEC FEEDS A MOTOR OUTPUT OF THE SERVO NODE. UNPLUG THE BEC'S PLUS WIRE` | the rail packet reads a BEC on one of the run's outputs |
| `NO ARM: NO INA228 READING FROM THE SERVO NODE. CHECK THE INA228'S WIRES AT THE NODE` | INA228 SOURCE is SERVO NODE and the node's BENCH page has no voltage and current reading of its INA228 (`SENSED` set) 99ms old or younger, or no clip bit of its INA228 (SENSE FLAGS) 99ms old or younger; the ESC's telemetry does not count |

From the ARM taken to its end the run keeps the outputs it was taken for:
TARGET shows them, and a snapshot of the node that goes stale does not
change them. From the node's ARMED on the panel sends it a throttle every
50ms, 0 until the bench is ARMED too
([Nodes-servo, The panel's motor run](Nodes-servo.md#the-panels-motor-run)).
A run starts at 0: the throttle counts once the node took a 0, the first
BENCH page of the run came and the slider stood at 0% after both. A slider
raised before that, or while no throttle reached the node for 150ms, starts
no motor; the band reads `THE MOTOR STAYS AT 0: THE SERVO NODE DID NOT
FOLLOW. SET THE THROTTLE TO 0 FIRST`. ESC STICK's stick position at the
run's start counts without the slider and without the page: it follows the
node's 0, and the run's supply is still off. After a gap of 150ms its band
reads `ESC STICK: THE STICK STAYS AT 0, THE SERVO NODE DID NOT FOLLOW: START
THE RUN AGAIN`. An OFF pressed on the node that covers the motor's output takes
the throttle to 0 until the next ARM
([An OFF pressed on the node](Nodes-servo.md#an-off-pressed-on-the-node)).

These end the run as an error, STOP latched and every output off, before
ARMED as well:

| Band line | Condition |
| --- | --- |
| `NODE'S MOTOR PINS CHANGED IN ARM: ALL OFF. CHECK OUTPUTS. PRESS STOP, HOLD IT 2s, THEN ARM` | before the first BENCH page of the run: the node's outputs read as others than the run's; or they are not read (the snapshot 2500ms old, or a page of it missing), at once while the node is ARMED, after 1500ms while its card waits |
| `THE SERVO NODE REFUSED THE THROTTLE: ALL OFF. PRESS STOP, THEN HOLD IT 2s, THEN ARM` | the node names a refused SRV_THR of the run |

STOP sends SRV_STOP and then THROTTLE 0 at once. Without a THROTTLE the
node writes 0 at 150ms and latches it; the panel takes the latch as an
error. Without a KEEPALIVE the node switches to SAFE at 300ms. Every
error ends the run with every output off, the node's included.

The throttle and the BENCH page go on a bonded link only; the node
refuses SRV_THR, SRV_SUB and SRV_STALL from a link without the bond. A
bond that ends in the run, from the ARM taken on, is an error: from that pass on no
THROTTLE goes, the panel's STOP latches, SRV_STOP goes and every output
is switched off, and the band reads `SERVO NODE'S BOND ENDED IN THE RUN: ALL OFF. PRESS STOP, THEN HOLD IT 2s. THEN PAIR IT AGAIN`. The node's own rule writes
THROTTLE 0 at 150ms after the last one, inside the KEEPALIVE's 300ms.

The node's BENCH page comes every 50ms while the motors are on the node.
It gives the speed, its peak and the ESC's temperatures; with INA228
SOURCE `SERVO NODE` (SETUP > WIRELESS, set on a SAFE bench only) the
voltage, current and power as well, and the log's source column reads
`node`; a run on the bench's IOmcu reads the bench's INA228 with SERVO
NODE set. A page 200ms old shows speed, voltage and current as `--`; 2000ms
old, the temperatures too. With SOURCE SERVO NODE, CLIPPED is the node
INA228's, from its SENSE FLAGS every 50ms; without that bit 199ms old or
younger, voltage, current and power read `--`. While the run drives, the first page comes
within 1000ms of the node's ARMED; a gap of 200ms rides once in 10s; a second gap
within 10s, or a gap of 300ms, ends the run as an error with the band's
`NODE'S MOTOR READINGS STOPPED: ALL OFF. MOVE IT CLOSER. PRESS STOP, HOLD IT 2s, THEN ARM`.

[ESC STICK](#esc-stick) on a node output counts the ESC's beeps from the
node's INA228 alone, one current reading per 50ms page; RUN is refused
with `NO BEEP SOURCE` while INA228 SOURCE is not SERVO NODE or no page
with a voltage and current of the node's INA228 (`SENSED` set) came within
200ms. While the node's ARM card waits, the run's ARMING waits on the
pair's 11000ms; its 3000ms count from the card's answer, and a card
given up or refused ends the run `STILL SAFE` at once. Whether a 50ms page catches every beep
of 128ms is not known.

Current limitations: the node's pages read only on a link that took a
hold on the node's card (ARM or its accept card), and the BENCH page is
refused before that: until then TARGET names no node output, and the
INA228 reading the ARM needs with SOURCE SERVO NODE cannot come. Every
throttle output of the node gets the one THROTTLE.

### The plot covers one run

![Motor and ESC, telemetry held](img/motor-held.png)

The plot records one run. It advances only while ARMED: switching to ARMED
clears it, and switching to SAFE freezes it. Its tag reads `LIVE TELEMETRY`
while recording, `LAST TELEMETRY` while holding a completed run, and
`TELEMETRY IDLE` before the first ARM, when the plot shows
`No run recorded yet.` The right-hand axis reads `NOW` while recording and
`END` at the end of a held run. Both time labels, `NOW` or `END` and the
span on the left, sit on the plot's background 2px round their characters:
a trace along the bottom runs under them. The readouts, TABLE pane, totals and
temperature strip update continuously, whether ARMED or SAFE.

The plot is 600 x 184px. The window is 600 columns at 20 samples per second,
30.0s. A longer run holds its last 30.0s; what came before is in the CSV
file and not on the screen.

The trace ends at the switch to SAFE, not when the motor stops. Switching to SAFE commands
zero throttle and the propeller coasts down after it. That coast-down is on
the readouts and not on the plot, and not in the CSV file either, which closes
on the same edge.

Switching to ARMED clears the plot. Resetting a latched STOP leaves the
bench SAFE, so the stopped run's trace remains until the next ARM. Each
switch to ARMED starts one CSV file, which LOGS can plot.

On LIVE the telemetry card carries PLOT, TABLE and BALANCE under its title,
three tabs in 254 x 40px, and beside them the poll rate and the CAN error
level, `20Hz   CAN ERROR LEVEL 0`: the receive and the transmit error counter
of the IOmcu's CAN controller added together, 0 to 510. Bad frames raise it
and good ones lower it, so it is no count of the errors since the start. While the
link is up and the IOmcu has refused link frames since its power-up, the
line under them shows how many, in 8 x 16: `Rejected link frames: 37`. An
IOmcu older than protocol 4.21 sends no count, and the line shows none
([Refused frames](Link.md#refused-frames)). The three temperatures are on
the line over the rail on every task. ESC and MOT come from the bench page.
MCU is the panel's own die, read from the ESP32-P4's sensor: it is the
display board's temperature, not the IOmcu's.

![MOTOR & ESC with 37 refused link frames](img/motor-refused.png)

Throttle follows the distance the finger moves, starting from its current
value. Pressing the track sends no command, even at its far end. Dragging
across the full track requests the full span; the pin follows without a
ramp. `-1` and `+1` at the ends change throttle by one percentage point.

The throttle changes only while the bench is ARMED. What each control does:

| Control | SAFE | ARMED |
| --- | --- | --- |
| The track | refused: no command, the slider and the readout stay; drawn dimmed | moves the throttle by the finger's travel |
| `-1`, `+1` | refused; drawn dimmed | step one percentage point |
| Rotary knob | refused; the turn is not kept | moves the throttle from its value |
| ARM | switches the throttle outputs to ARMED after its 2s hold; drawn disabled and without effect while the [servo programmer](ServoProgrammer.md) holds a port | switches to SAFE on a tap |
| RESET PEAKS | resets the peaks | resets the peaks |
| PLOT, TABLE | switch LIVE's view | switch LIVE's view |

**The limit while balancing.** A finished BASELINE run (BARE with 3 RUNS) sets
the limit of the runs after it: the throttle that was sent as the run ended.
What is sent is the smaller of the bar and the limit. The card shows it while
the limit is in force:

![The bar at 76%, the limit at 64%: the figure is the output](img/motor-balance-limit.png)

- an orange mark on the track at the limit;
- the line below the track: `LIMIT 64.0% (BASELINE, 11706rpm)  SLIDER 76.0%
  OUTPUT 64.0%`;
- with the bar over the mark the large figure is the output and orange. The bar
  stays where it was set.

The option `Limit in BALANCE` switches it, ON by default
([Balancing](Balance.md#the-limit-of-the-trial-runs)).

While SAFE, the line below the track reads `ARM FIRST`. Throttle controls
remain locked until the bench reports ARMED, including the interval after
the ARM hold completes. They also lock as soon as DISARM is requested
(by a tap or by leaving the screen) or STOP is pressed while ARMED, and
stay locked while the bench's SAFE report is pending.

Every switch to SAFE returns throttle to 0%: DISARM, STOP, loss of the
link, an unresponsive touch controller or leaving the screen. The slider,
readout and `-1`/`+1` controls remain at 0.0% until the next ARM. The first
`+1` or 1% knob turn after that requests 1.0%. A stick run on PROGRAM also
starts at 0%, even though it arms without the ARM button's hold.

Any throttle request posted by the screen but not yet sent when the bench
switches to SAFE is discarded. A finger already on the track when the
bench switches to ARMED or SAFE cannot change throttle; lift it and press
again.

Hold ARM for 2s. Its fill fades from green to danger red, and the bench
switches to ARMED when the fade completes. Releasing early cancels the
hold. The release itself never switches to ARMED.

Keep the finger on ARM throughout the hold. Sliding off cancels the
gesture; sliding back does not resume it. Lift and press again to start a
new hold. A switch to SAFE also cancels any hold still on the button,
preventing that contact from arming the bench again 2s later.

As the hold completes, the whole button flashes white, black, red, twice,
50ms a colour ([The flash](Screens.md#the-flash)). While
ARMED, it stays danger red and acts as DISARM. DISARM responds immediately
on contact, with no hold or wait for release. DISARM and STOP stop the
output without a ramp. RESET PEAKS clears the peak markers while leaving
live readings unchanged.

### EFF is an estimate

The telemetry panel's header shows the rated kV, the revolutions per minute
per volt the motor is actually turning, and EFF, the second divided by the
first.

Terminal voltage divides between the resistive drop and the back
electromotive force (back-EMF). Under load, rpm/V equals rated kV multiplied
by the fraction of voltage reaching the back-EMF. That fraction is also
the fraction of input power converted to mechanical power. For an ideal
motor, the ratio therefore equals conversion efficiency.

The number on the screen is not that, for three reasons, and it is labelled
EFF rather than efficiency because of them:

- It accounts for copper loss (I squared R) only. Iron loss, friction and
  windage fall on the mechanical side of the split, so the figure is an upper
  bound on shaft efficiency rather than a value of it.
- The bench measures pack voltage, not the motor's terminals, so the ESC's
  conduction and switching losses are inside the figure. It describes the
  drivetrain, and comparing it against a motor datasheet compares two
  different things.
- It is only as good as the rated kV. An error there maps straight into the
  percentage, and a figure above 100% means the rated value is wrong; the
  screen shows that rather than hiding it, capped at 199%.

Rated kV is the setting `Rated kV`, which defaults to zero: no ESC reports
one to the bench. A guessed kV can produce a plausible but incorrect percentage. With no kV
entered, the field stays empty and no percentage appears. Measured rpm/V
appears regardless because it does not depend on rated kV.

SIMULATION appears across the screen while no IOmcu answers and the panel
uses its model. Once an IOmcu answers, the watermark disappears and the
screen uses the measurements it provides: rpm from bidirectional DShot
and sensor readings where measurement hardware is fitted. An unmeasured
quantity leaves an empty field.

SETUP > PANEL > Demo mode, OFF by default, hides the SIMULATION watermark and
nothing else: the band still shows SIM, the tiles still show SIMULATED and
every other statement that values are simulated stays. The change shows on the
next frame. With an IOmcu answering no watermark is drawn, so the setting
changes nothing on a real bench.

### TABLE, and what the ESC says

![The TABLE pane with an INA228 as the source](img/motor-table.png)

TABLE lists four channels, each with its extreme value. A channel with no
reading shows `--`.

The speed reads up to 65,535rpm, the ceiling of the IOmcu's register. A
speed above it shows `>65535` on the card and in TABLE, and so does a peak
above it. A peak of exactly 65,535rpm shows 65535. An IOmcu of link
protocol 4.39 or older (firmware 0.23.15 or older) does not mark its peak:
a peak above 65,535rpm shows 65535. The plot draws a speed above the
ceiling at 65,535rpm. rpm/V shows no speed while it is above the ceiling.
Current limitations: the Dial's LIVE_MOTOR has no bit for a speed above
the ceiling, so the Dial shows no speed while the speed is above
65,535rpm. In its no-index mode the balance node takes the bench's speed
as RPM, 1 to 60,000rpm: while the speed is above 65,535rpm the panel sends
it 0, which returns the node to the index, and from 60,000 to 65,535rpm it
sends 60,000.

When the INA228 is enabled under SETUP > SENSORS and answers (BENCH flag
bit 5), it supplies voltage, current and power. These are the means of the
IOmcu's last 50ms window, read at 20Hz; run peaks come from its 500Hz samples.
The heading names `INA228` and adds `CLIPPED` if current reached the end of
the part's range in the latest window or at any time since ARM. Current
and power, or their peaks, then represent bounds rather than exact values.

![TABLE while the current runs backwards](img/motor-table-rev.png)

A current of -0.5A or less of the wired INA228 or of the servo node's shows as
`<-0.5A` (BENCH flag bit 9, since link protocol 4.63). Power has no reading then, the
`current` and `power` cells of the run's CSV file are empty, and neither counts
into mAh and Wh the panel adds up itself. Peaks are those of a forward current: a run whose
current only ran backwards has a peak of 0.00A. Between -0.5A and 0A the
current shows 0.00A. When the motor is driven, the throttle does not fall and the
current stays at -0.5A or less for 1s, the band says once per ARM: `The INA228
current runs backwards. Check Current direction on SENSORS or WIRELESS.`. The
motor keeps running. A motor driven by the servo node shows `<-0.5A` and gives no
line in the band. With an IOmcu older than 4.63 such a current shows
0.00A and the band stays silent. The cause is the side of the shunt the battery stands on; [Board and
Current direction](Screens-setup.md#the-ina228s-board) set it right for the wired INA228.

Below the channels, `ESC SAYS` shows the ESC's own telemetry voltage and
current from the SENSE page. `diff` is the ESC value minus the INA228 value.
An ESC reporting current that it does not measure can show a difference
equal to the reading. If the INA228 stops answering during a run, voltage,
current and power stay empty until that run ends; they do not fall back
to ESC telemetry. The run's measured peaks remain visible here and on the
rail. Without the INA228, the channels show ESC telemetry and `ESC SAYS`
is hidden.

While BENCH flag bit 6 is set, the CONTROL card's mAh and Wh totals come
from the INA228. It accumulates charge and energy at each conversion from
ARM onward, reported in steps of 0.01mAh and 0.01Wh. On ARM, the IOmcu
clears the previous run's totals and bit 6 from the BENCH page. The panel
also calculates the first 100ms itself, preventing a page prepared before
ARM from carrying the previous totals into the new run.

Without bit 6, the panel calculates both totals from the displayed current
and power. If the INA228 stops answering mid-run, counting continues from
its last total without decreasing it.

A run's CSV file has one row for every sample the panel takes, and no row
without one:

- With the link up a sample is one answered read of the BENCH page. The
  panel polls every 50ms plus the 5ms pass of its control task that looks
  at the gate and the pass's own exchanges: 52.9ms on average on one bench,
  about 19 rows per second. Other benches are not measured.
- With the link down a sample is one step of the model, every 50ms.
- A sample is one row. With the INA3221 read through the window ring
  (IOmcu protocol 4.11, CH1 enabled) a poll that brings more than one
  50ms window writes one row for each: the rows of one poll carry the same
  `time`, the sample is in the last of them with the newest window, and the
  rows before it hold `window` and the channel columns and are empty
  otherwise. At a 53ms poll one poll in 17 writes two rows.
- Nothing else gates a row. A row the card's queue cannot take is dropped
  and counted, and the band says so at the run's end (see [Logs](#logs)).

`time` is the wall time since the switch to ARMED in seconds, written to 1ms, and is
not a row count: the first row is not at 0, and a stretch without samples or
with dropped rows is a step in `time` of that length. The value keeps 1ms
of resolution for the first 4.5h of a run and 2ms up to 9.1h.

A file written by firmware 0.15.0 or older differs in two ways. Rows are
missing in stretches of up to 30s after a servo command, and
`time` advances only with a written row, so it ends short of the run's
length and shows no gap. In such a file the `window` numbers, 50ms apart,
give the spacing of the rows while the INA3221 is enabled.


```
time (s);voltage (V);current (A);power (W);rpm (rpm);throttle (%);esc (C);motor (C);charge (mAh);energy (Wh);ina voltage (V);ina current (A);esc current (A);window;ch1 current (A);ch1 max (A);ch1 voltage (V);ch2 current (A);ch2 max (A);ch2 voltage (V);ch3 current (A);ch3 max (A);ch3 voltage (V);source;event;info
```

In a MOTOR file `voltage`, `current` and `power` are what MOTOR & ESC
shows.

`throttle` is the throttle the panel commands at the sample, 0 to 100%,
written to 0.1%. It is the same figure for PWM and DShot outputs:

- On a `measured` row it is the THROTTLE in force at the IOmcu when the
  panel read the sample, in 0.01% steps: the last one the IOmcu
  acknowledged. While the limit of a balance holds the bar, it is the limit, not
  the bar. The IOmcu drives it without Ramp limit. A throttle the
  panel writes after that read, in the same poll, is on the next row. A
  write the IOmcu refuses or does not answer changes nothing. A write of
  ARM = 0, such as after STOP, puts 0 in force. The delay from the write
  to the pin is not measured. A failsafe the IOmcu enters on its own,
  without a write, is not seen.
- On a `model` row it is the throttle the model runs at: the command after
  Ramp limit.
- It is 0.0 while the motor is not ARMED.
- A row that holds only a window has it empty.

`rpm` holds `>65535` on a row whose speed is above 65,535rpm, the ceiling
of the IOmcu's register. The file keeps the mark, so a reader outside
the bench can tell a bound from a reading. LOGS reads a cell that begins
with `>` as the number after it: the column stays numeric and the trace
runs at 65,535rpm on those rows. LOGS draws no mark on the trace or in
the column's range for such rows.

A MOTOR file without `throttle` has `esc` after `rpm`, and LOGS reads it.
In both forms LOGS selects the first 4 numeric columns. With `rpm`
measured these are `voltage`, `current`, `power` and `rpm`. Without rpm
telemetry, as from a PWM ESC, `throttle` is the fourth in a file that has
it.

A SERVO file, from a switch to ARMED on SERVO, has no `throttle` column:
the switch arms no motor. It has two more columns before `source`:

```
...;ch3 voltage (V);pulse (us);angle (deg);source;event;info
```

- `voltage`, `current`, `power`, `charge` and `energy` are the servo rail's
  meter's ([the meter](#servo)):
  - while an INA3221 channel is the meter, its newest 50ms window at the
    sample: the mean bus voltage, the mean current and their product;
  - otherwise the PD mini's last reading at the sample.
  - Voltage and power are written to 0.01, current to 0.001.
  - Charge and energy are counted by the panel from those readings since the
    switch to ARMED, to 1mAh and 0.01Wh.
- `pulse` is the pulse COMMANDED shows, in whole us. It is empty while a
  programming session holds the port.
- `angle` is the angle from the selected source, AS5600, IMU or the angle node, shown by
  MEASURED, to 0.1°. It is empty when the source is disabled, has no valid
  reading or the link is down.
- A cell is empty while its meter has not delivered that reading.
- A row takes a figure only from a source that is the row's `source`:
  - all five meter cells are empty on a `measured` row while the supply is
    the panel's model (PD mini disabled in SUPPLY's PD mini settings);
  - they are empty on a `model` row while the PD mini's last reading is
    still shown after the link went down;
  - a `model` row has no INA3221 figure and no `angle`, which require
    a live IOmcu link. `pulse` is the panel's own command and is on rows of both
    sources.
- The meter's figures, `pulse` and `angle` are on the last row of a sample.
  The rows before it in one poll hold the window and the channel columns
  only.
- The other columns of a SERVO file are a MOTOR file's, without
  `throttle`.

`source` is `measured` for rows produced by a meter, `node` for rows whose
INA228 figures come from the power node (INA228 source NODE,
[WIRELESS: the power node](Screens-setup.md#wireless-the-power-node)) or from the servo node
(INA228 source SERVO NODE) and for rows that carry a servo node window
([Servo node columns](#servo-node-columns-in-a-run-file)), and `model` for rows
produced by the panel's model (the SIMULATED mark). Supply files use the
same final column, without `node`. Files without it end at `ch3 voltage` or `energy`;
LOGS and the tools read both forms. `source` is text and is never plotted.
After it, `event` says what happened to the run at a row
([Events](#events-in-a-run-file)), and `info` holds the run's description
on the first row: DUT name on a SERVO file, the run note, the date and the
firmware ([Logs](#logs)).

While Bus sensor is ON ([SENSORS: the bus
sensor](Screens-setup.md#sensors-the-bus-sensor)), TABLE shows that sensor's
voltage and current as a second reading, `BUS SENSOR 23.28V`, right of the
ESC's rows. An unknown value reads `--`. The channels, the totals and the
limits keep their own source.

![TABLE with the reading of a bus sensor](img/motor-table-bus-sensor.png)

#### Servo node columns in a run file

A SERVO or MOTOR file whose run has a servo node target carries the
node's columns before `source`. The target is the SERVO run's port
`NODE S<k>`, or the MOTOR & ESC run's throttle outputs on the node. A file
of a run without a node target has none of these columns and the layout
above.

```
...;angle (deg);node window;node s3 current (A);node s3 max (A);node s3 voltage (V);source;event;info
```

| Column | Unit | Source | Content |
| --- | --- | --- | --- |
| `node window` | count | the node's channel stream, packet RCNODE_T_SRV_WIN, field `swin` | the node IOmcu's sense window number (SENSE_WIN_A WINDOW), one every 50ms, 0 to 65535, wraps |
| `node s<k> current (A)` | A, to 0.001 | the same packet, port S<k> | the window's mean current |
| `node s<k> max (A)` | A, to 0.001 | the same packet, port S<k> | the window's highest current |
| `node s<k> voltage (V)` | V, to 0.001 | the same packet, port S<k> | the window's mean port voltage |

- One `node window` column, then three columns per node port of the run,
  S1 first. A MOTOR run with throttle outputs on S1 and S4 has 7 node
  columns; a SERVO run on `NODE S3` has 4.
- Each node window is on one row only, as the INA3221's `window`: the row
  that first carries it. A row without one has every node cell empty.
- A pass of the panel's poll that brings more node windows than INA3221
  windows writes a row for each. The rows of one pass carry the same
  `time`, and the newest node window is on the row with the sample. A
  node window that arrives between two samples waits for the next sample
  and is on one of its rows.
- While such a run is ARMED the node's stream sends 20 packets a second,
  one a 50ms window. A step of 1 in `node window` between two rows that
  carry one is no gap. A step of 2 is one window the file does not hold: a
  packet the radio lost, a packet the stream carried without a new window,
  or a window the panel's ring of 8 packets (400ms) dropped. A step of n is
  n - 1 windows missing.
- The current cells are empty for a window without current samples,
  among them a window whose samples were all at an end of the meter's
  range (clipped). The voltage cell is empty for a window without voltage
  samples.
- A row with a node window has `source` `node`, unless the row is the
  panel's model: then `model`.
- `voltage`, `current`, `power`, `charge`, `energy`, `pulse` and `angle` of
  a SERVO file keep their meaning above: the panel's own meters and command.
- The fullest file, a SERVO run with 3 INA3221 groups and all 9 node ports,
  has 55 columns and a header of at most 983 bytes, with the bus sensor's
  four 59 and 1074. LOGS reads up to 64
  columns. Firmware 0.24.0 reads 32 at most and refuses a file with the
  node columns of 2 or more ports: 33 columns and more.

#### Bus sensor columns in a run file

A SERVO or MOTOR file has four columns of the telemetry sensor before
`source`, after the servo node's, when Bus sensor was ON at the run's first row
([SENSORS: the bus sensor](Screens-setup.md#sensors-the-bus-sensor)).

| Column | Unit | Content |
| --- | --- | --- |
| `bus sensor voltage (V)` | V, to 0.01 | as the sensor says it |
| `bus sensor current (A)` | A, to 0.01 | as the sensor says it |
| `bus sensor age (ms)` | ms | the age of the older of the two at the sample |
| `bus sensor interval (ms)` | ms | the mean time between two readings over the last 5s |

A cell is empty while its value is unknown: no answer for 300ms, or a stop. It
is never a 0 in place of an unknown value. A sensor slower than the row, one
every 50ms, repeats its reading on the rows between.

#### Events in a run file

MOTOR, SERVO and SUPPL files carry an `event` column between `source` and
`info` (`shared/logfile/log_event.c`). Its cell is empty on every row but
these:

| Cell | Row | Meaning |
| --- | --- | --- |
| `STOP` | the run's last | an operator's STOP ended the run: the panel's STOP, or the bench's stop button with SETUP > PANEL > Hardware stop ON |
| `ERROR <site>` | the run's last | an error switched the outputs off; the site names it |
| `SAFE` | the run's last | a MOTOR or SERVO run ended by a switch to SAFE |
| `OFF` | the run's last | a supply run ended by its output switched off |
| `END` | the run's last | the run ended with its outputs on: Auto logs switched off, a switch to ARMED took the supply run's log, or a run of SERVO or PLANE started |
| `CARD` | the first row after a gap | the logger's queue refused one or more rows before this row |

The sites:

| Site | Error |
| --- | --- |
| `LIMIT` | an INA3221 channel over its limit |
| `PROG5V` | the programming ports' 5V missing after an ON, or lost under it |
| `WATCHDOG` | the IOmcu restarted by its watchdog |
| `TOUCH` | touch lost while a switch to ARMED, a supply ON or a PROG 5V ON was handed over |
| `SUPPLY` | a SUPPLY page event that is an error |
| `TRIP` | the panel's CURRENT TRIP or VOLTAGE TRIP |
| `READING` | the supply silent, or answering without a reading |
| `CARD` | a write to the card failed |
| `PROG` | a programmer's session fault |
| `DIAL` | the Dial lost while ARMED |
| `NODE` | the power node's readings lost |
| `LINK` | the IOmcu refused the switch to ARMED or the ARM of an armed bench, went quiet, or appeared under an armed bench; with SETUP > PANEL > Hardware stop OFF this includes the bench's stop button |
| `RENDER` | the panel's render loop stood still for 1000ms while an output was on |

- The run's last row is a row of its own: its time, the event, every other
  cell empty, as many cells as the header. Its time is the run's time at
  the switch to SAFE or the output off, after the last sample's row.
- The first STOP or error since the run's start is the run's end word when
  the run ends with its outputs off. An error that left the outputs on, a
  programming port that keeps the supply for example, is the end word of
  the switch to SAFE or OFF that follows it.
- The bench's stop button and an open heartbeat wire both open the
  heartbeat line, and the panel cannot tell them apart
  ([Hardware stop button](Safety.md#hardware-stop-button)). With SETUP >
  PANEL > Hardware stop ON, a refused ARM is followed by a STATUS read
  after every output is off: FAULT 10 without FAULT 01 ends the run with
  `STOP`, as the band shows HWSTOP for both. FAULT 10 together with FAULT
  01, an answer without FAULT 10 or no answer ends it with `ERROR LINK`:
  an IOmcu that also heard no request for 200ms has a link error the
  button does not explain. With the setting OFF both end the run with
  `ERROR LINK`, as the band shows FAULT 10. The word is the only
  difference: every output goes off in the same order either way
  (`shared/bench/far_stop.c`, host-tested in `test_far_stop`).
- A run no row of which reached the queue has no file and no end row.
- A run that ends while the queue is full loses its end row with its
  other refused rows. The band says `The card was too slow: the recording has gaps. Use another card.`
- A file of firmware 0.23.18 or older has no `event` column.

`ina voltage` and `ina current` come from the INA228, the IOmcu's or the
power node's, and are empty when it is not the source. `esc current` is the ESC's telemetry current, read from
the SENSE page when the INA228 is the source and the BENCH page otherwise.
It is empty if the ESC reports no current or the panel models the bench.
Any unmeasured quantity leaves an empty cell.

`window` and the nine channel columns describe the INA3221's 50ms window:
mean and highest current, and lowest bus voltage, for each channel. Each
window appears once, on the first row after the panel reads it, under its
window number. A channel with no readings in that window is empty. CH1's
current or voltage cells are also empty if the window contains no sample
of that quantity.

With IOmcu protocol 4.11 and CH1 enabled, every CH1 window reaches the file
provided consecutive reads are at most 200ms apart. A jump greater than 1
in `window` means a window was lost or the IOmcu skipped a number. Windows
taken while SAFE are not written. CH1 includes clipped samples at the end
of the range, 1.638A with the 0.1Ω shunt, and preserves negative currents.
CH2 and CH3 appear on their window's row if the panel reads both pages
within that window. They are empty on rows retrieved when a poll catches up.

With an older IOmcu or CH1 disabled, the columns contain only the latest
window from each read. Polls longer than 50ms skip windows: 1 in 17 at
53ms. Clipped samples are excluded. LOGS groups `ina voltage`, `ina current`
and `esc current` under INA228 and ESC, and the window columns under INA3221.

With an IOmcu of protocol 4.25 whose sensor map the panel has read, the
channel columns follow that map as it stands when the file opens, one group
of three per channel that watches a target, named after the target:

```
window;port 1 current (A);port 1 max (A);port 1 voltage (V);out 3 current (A);out 3 max (A);out 3 voltage (V);supply current (A);supply max (A);supply voltage (V);source;event;info
```

- A channel takes a group while its part is fitted, its shunt is not 0 and
  it watches an output, a programming port or the supply
  ([SENSORS](Screens-setup.md#sensors-the-ina3221-parts)).
- The channel watching the servo tester's target comes first, then the
  others from 0x40 CH1 to 0x43 CH3.
- Two channels on one target add the channel to the name:
  `out 3 0x41 ch2 current (A)`.
- At most 3 groups, 26 columns in a MOTOR file and 27 in a SERVO file,
  `event` and `info` included: the fourth watching channel and later are
  in no file. LOGS reads at most 64 columns, firmware 0.24.0 32,
  0.23.18 26 and 0.23.17 and older 25.
- A file with fewer groups ends `source` earlier: 14 + 3 x groups + 3
  columns, and 1 more in a SERVO file. With no channel watching anything the file has no channel
  column.

The channel watching the servo tester's target comes from the SERVO_WIN
window ring and appears on every row with a `window`. Other channel groups
come from SENSE_WIN_A and SENSE_WIN_B
([Link](LinkSensors.md#sense_win_a-and-sense_win_b)), which hold only each
channel's latest window. The panel reads these pages after SERVO_WIN on
each poll, with a 40ms gate, while a part on the page is fitted.

A group appears on a window's row if the latest or preceding read of its
page contains that window number; otherwise it is empty. A window that
closes and is replaced between reads reaches no row. At a 53ms poll this
loses about 1 row in 17 (`test_sense_win_link`).

The map takes effect once the IOmcu confirms it is in force. With a map
derived from SENSE, the file retains `ch1` through `ch3`. The map cannot
be written while the output bank drives, so columns remain fixed for the
whole run. LOGS groups `out`, `port` and `supply` columns under INA3221.
On the rbmod carrier port n is J1-(5 - n); out n is the n-th bound output counted from J2-4.

### BALANCE, the balance node's runs

![BALANCE with both runs of the two-run method taken](img/motor-balance.png)

BALANCE takes the runs of a balance with the balance node
([Balancing](Balance.md#measuring-with-the-balance-node)) and names the one
action that comes next. The pane under the tabs is 600 x 150px, top down:

- The step line, 20px: the next action in 10 x 20, or in 8 x 16 when the
  line is wider than 600px. Green for the next step, amber for what stops
  the balance, cyan for its end. The key it names is drawn green.
- The live line, 16px in 8 x 16: the node's 1x magnitude, angle, rpm and
  quality word, and the trial mass at the right (Trial mass, SETUP >
  WIRELESS). A report older than 1000ms, or a bound node whose link is
  down, reads `--`. Once every run is taken the line under the correction
  stands there instead.
- A TAKE key a finger tall for each run, with the run's state inside under
  its label: BASELINE and TRIAL 0° with 2 RUNS, BASELINE, TRIAL 0°,
  TRIAL 120° and TRIAL 240° with 4 RUNS, BARE, STRIP ON A and STRIP ON B
  with 3 RUNS. A press takes the next 8 reports, 2s, while the other keys
  wait. The state: `TAKING n/8`, the mean (`0.42g 265°` with two runs, the
  magnitude with four), or why it failed: `NO REPORT` (1000ms without
  one), `SENSOR FAULT`, `CLIPPED`, `RPM RANGE`, `INDEX FAULT`,
  `MODE CHANGED` (a report the node marks unusable,
  [Balancing](Balance.md#measuring-with-the-balance-node)), `RPM NEEDED`
  (no rpm written and two peaks are each other's harmonic),
  `NO REVOLUTION`, `NO INDEX` (two runs need the index), `RPM MOVED`
  (more than 5% from the run's first report, or in the baseline the throttle
  moved by more than 1 point) or, under a trial,
  `NOT BASELINE RPM` (its mean rpm more than 5% from the baseline's).
  While Balance node is OFF or no node is bound, BALANCE NODE takes this
  row, 600 x 48px: on a SAFE bench it opens SETUP > WIRELESS on the
  BALANCE NODE entry, and the home tag there returns to MOTOR & ESC.
  ARMED it is drawn grey, opens nothing and the band reads
  `SWITCH TO SAFE FIRST: BALANCE NODE OPENS SETUP ONLY ON A SAFE BENCH`.
- The lower row, keys 48px tall in 8 x 16: 2 RUNS, 3 RUNS (BLADES 2 only,
  [Balancing](Balance.md#three-runs-without-an-index)), 4 RUNS and CLEAR,
  60px each; `-` (48px), the blade count (`2 BLADES`, 88px) and `+`
  (48px); PROPELLER (84px) and EDF (50px). The blade count and the rotor
  are BALANCE's: a change on either screen shows on the other. `-` and `+`
  step 2 to 12 on the press. A tap on the count opens its keypad, the one
  BALANCE uses (1008 x 428px from body y 64, keys 242 x 72px), on a SAFE
  bench; ARMED the band reads
  `SWITCH TO SAFE TO TYPE THE BLADE COUNT; - AND + WORK WHILE ARMED`. The
  keypad covers DISARM, so a switch to ARMED while it is open closes it;
  CANCEL and the home tag close it with nothing changed.

A method change clears the runs, and so do BLADES, PROPELLER or EDF,
Balance node OFF or ON, another node bound and a node restart
([Balancing](Balance.md#measuring-with-the-balance-node)). A change of
BLADES or the rotor, on this pane or on BALANCE, that empties runs
taken says so on the band:
`BLADES CHANGED: THE RUNS ARE CLEARED` or
`PROPELLER OR EDF CHANGED: THE RUNS ARE CLEARED`.

The step line, first that holds, with the trial mass at 0.50g:

| State | Step line | Green key |
| --- | --- | --- |
| every run taken, a correction | `DONE: REMOVE THE TRIAL, ADD 0.35g BETWEEN 2 AND 1` (on an EDF `... ADD 0.35g ON THE HUB AT 265°`); 3 RUNS: `DONE: REMOVE THE STRIP, ADD 1.23g ON BLADE B (2.5x)` | none |
| every run taken, 3 RUNS at or under 0.03g | `DONE: BELOW TARGET, NOTHING TO ADD` | none |
| every run taken, no correction | `NO EFFECT: TAKE A HEAVIER TRIAL MASS, CLEAR AND START AGAIN`, `RUNS FIT NO ROTOR: CLEAR AND TAKE THEM AGAIN`, `STRIP TOO LIGHT: TAKE A HEAVIER ONE, CLEAR AND START AGAIN`, `RUNS DISAGREE: CLEAR AND TAKE THEM AGAIN`, `NO RESULT: CLEAR AND TAKE THE RUNS AGAIN` | CLEAR |
| Balance node OFF or no node bound | `NO BALANCE NODE: PRESS BALANCE NODE, SWITCH IT ON, SCAN, BIND` | BALANCE NODE |
| a run averaging | `HOLD THE THROTTLE STEADY: TAKING TRIAL 0° 3/8` | none |
| bound, no fresh report | `NO REPORT FROM THE NODE: CHECK ITS CELL, KEEP IT IN REACH` | none |
| the next run failed | its reason and its key again, e.g. `NOT BASELINE RPM: THROTTLE AS FOR BASELINE, PRESS TRIAL 0° AGAIN`; `NO INDEX: AIM THE INDEX SENSOR AT THE MARK OR PICK 4 RUNS` | that run's key; 4 RUNS for `NO INDEX` |
| 2 RUNS on reports without the index | `NO INDEX IN THE REPORTS: 2 RUNS NEED THE MARK, PICK 4 RUNS` | 4 RUNS |
| nothing taken, no revolution counted | `1 SET BLADES AND PROPELLER OR EDF, RUN THE MOTOR AT ONE THROTTLE` | none |
| the baseline (step 2) | `2 HOLD THE THROTTLE STEADY, PRESS BASELINE` (`BARE` with 3 RUNS) | BASELINE |
| the trial at 0° (step 3) | `3 STOP, TAPE 0.50g ON BLADE 1, SAME THROTTLE, PRESS TRIAL 0°`; EDF: `... ON HUB AT BLADE 1 ...`; 3 RUNS: `3 STOP, STRIP ON EITHER BLADE (= A), SAME THROTTLE, PRESS STRIP ON A` | TRIAL 0° |
| the trials at 120° and 240° (steps 4 and 5) | `4 STOP, MASS TO 120° FROM BLADE 1, SAME THROTTLE, PRESS TRIAL 120°`; EDF: `4 STOP, HUB MASS TO 120° ...`; 3 RUNS: `4 STOP, SAME STRIP TO BLADE B, SAME THROTTLE, PRESS STRIP ON B` | that trial |

With the limit in force (`Limit in BALANCE` ON and the first run taken with the
bench's throttle) steps 3 to 5 read `THROTTLE TO LIMIT` in place of `SAME
THROTTLE`, and a trial refused for its rpm says what helps:

| The trial's rpm | Step line |
| --- | --- |
| under the first run's, its throttle more than 1 point under the limit | `NOT THE RPM OF BASELINE: THROTTLE TO LIMIT, PRESS TRIAL 0° AGAIN` |
| under it, the throttle at the limit | `RPM UNDER BASELINE: FULL PACK OR LIMIT OFF IN OPTIONS, PRESS TRIAL 0°` |
| over it | `RPM OVER BASELINE: LESS THROTTLE, PRESS TRIAL 0° AGAIN` |

Runs an unbind kept keep their correction on the step line. The other
abort reasons read `NO REPORT: KEEP THE NODE IN REACH`,
`NO REVOLUTION: RUN THE MOTOR`, `RPM MOVED: HOLD THE THROTTLE STEADY`,
`SENSOR FAULT: CHECK THE SENSOR'S WIRES`,
`CLIPPED: VIBRATION TOO HIGH, LESS THROTTLE`,
`RPM RANGE: CHECK THE ESC'S RPM`,
`INDEX FAULT: CHECK THE MARK AND ITS SENSOR`,
`RPM NEEDED: GIVE THE RPM FROM THE ESC` and `MODE CHANGED: WAIT 2s`,
each followed by `, PRESS <key> AGAIN`.

| No node | Step 1 |
| --- | --- |
| ![BALANCE without a node](img/motor-balance-nonode.png) | ![Step 1, the rotor still](img/motor-balance-step1.png) |
| **Baseline taken** | **A trial refused** |
| ![Step 3 after the baseline](img/motor-balance-ref.png) | ![NOT BASELINE RPM on TRIAL 0°](img/motor-balance-abort.png) |
| **Four runs on an 11-blade EDF** | **The blade count's keypad** |
| ![Step 4 on an EDF](img/motor-balance-edf.png) | ![The keypad over the body](img/motor-balance-keypad.png) |

The keys act on the press and drive no output, so they work while ARMED;
BALANCE NODE and the count's keypad need SAFE. TAKE without a fresh report
takes nothing and the band reads
`NOTHING FROM THE BALANCE NODE, NOTHING TAKEN: SWITCH IT ON`.

### RENAME LOG

![RENAME LOG's keyboard](img/motor-logname.png)

RENAME LOG gives the MOTOR log this bench closed since power-on a label
behind its number: `MOTOR042.CSV` becomes `MOTOR042_kv1200.CSV`. The run
keeps its number, its kind and its place in [Logs](#logs), and the next
run takes one above it.

RENAME LOG is a tap, not a hold: renaming switches no output. It is live
while all of these hold:

- the bench is SAFE and ARM is not held;
- no log file is open: no run, no test's CSV or report;
- a MOTOR log was closed since power-on;
- the card that log was written to is still mounted.

Otherwise it is dimmed, and a tap shows the first reason in the alert band:

| Condition | Alert |
| --- | --- |
| ARMED, or ARM held | `The bench is ARMED, the card is read-only: DISARM first.` |
| a log file open | `A run is being logged, the card is read-only: wait for its end.` |
| a rename under way | `The card is busy. Rename again in a moment.` |
| no MOTOR log since power-on | `No MOTOR log since the start.`; with Auto logs OFF, `AUTO LOGS OFF on SD CARD.` |
| the card pulled or swapped since the run | `MOTOR042.CSV is not on the card. Tap another file in LOGS.` |

The alert clears once the button is live again, for example when the
bench returns to SAFE, and when the keyboard opens. An alert set since
stays.

A power cycle forgets the log: the button stays dimmed until the next
MOTOR run ends. [Files](#files) renames older logs.

A tap opens the [name keyboard](#the-name-keyboard) over the body, titled
with the run's plain name, `NAME FOR MOTOR042.CSV`. The field holds the
label alone, up to 46 bytes: the 59 bytes of a name less `MOTOR042_` and
`.CSV`. It opens with the label the log carries, or empty, the cursor
at its end; `<-`, `->` and a tap in the field move the cursor as for a
file name. OK refuses a
label as the keyboard refuses a name, with the reason beside the title:
any of `" * / : < > ? \ |`, or a space or full stop at an end. OK on an
empty field gives a labelled log its plain name back; on a plain log it
closes the keyboard and changes nothing. CANCEL and the home tag close the
keyboard without a change.

The keyboard covers ARM and the throttle. The bench stays SAFE, the knob
does nothing, and a switch to ARMED from elsewhere closes the keyboard.
The band with STOP stays visible.

The panel's logger task renames the file under the card's job lock that
FILES and the browser's writes share, and waits up to 100ms for it. The
rename is a FILES rename: SAFE with no log file open, the name rules, and
no existing name overwritten. FatFs on this panel runs without its file
lock (`CONFIG_FATFS_FS_LOCK` 0), and a renamed open file would lose its
later rows; the gate keeps the log closed. The answer shows in the alert
band: a rename as a success, green for 4s, every other result as a red
alert for 30s.

| Result | Band |
| --- | --- |
| renamed | `Log renamed: MOTOR042_kv1200.CSV` |
| the name is taken | `MOTOR042_kv1200.CSV is there already: choose another name.` |
| the file renamed or deleted elsewhere, the card pulled or swapped | `MOTOR042.CSV is not on the card. Tap another file in LOGS.` |
| a full or write-protected card | `The card or the folder is full: delete files.` or `The card is write-protected: move the slider on its side, insert it again.` |
| the job lock held for more than 100ms | `The card is busy. Rename again in a moment.` |

Tap RENAME LOG again to change or remove the label.

### MOTOR & ESC settings

![OPTIONS](img/motor-settings.png)

The footer's OPTIONS opens the 9 motor, pack and throttle-output settings
(`SET_CAT_ESC`) as a settings list, in schema order under three headings
([The footer and the settings list](Screens.md#the-footer-and-the-settings-list)):

| Heading | Settings |
| --- | --- |
| PACK | Cells, Capacity, Internal R |
| MOTOR | Motor poles, Rated kV, Limit in BALANCE |
| THROTTLE OUTPUT | Idle pulse, Full pulse, Ramp limit |

The list opens on a SAFE bench with ARM not held, and closes when the bench
leaves SAFE. Its strip reads `[MOTOR & ESC] [RESET MOTOR & ESC] [SAVE]`;
the line under the name is TARGET's protocol and pins.

Tap a value to open the keypad. It covers the body above the strip
(1004 x 482px). The keypad shows the setting's name, range and unit.
OK accepts an in-range value and rounds it to the setting's step, such as
4321mAh to 4300mAh. Out-of-range values keep the keypad open and show the
range in the warning colour. CANCEL or the home tag closes the keypad
without changing the value.

![The keypad over OPTIONS](img/motor-settings-keypad.png)

Idle pulse must stay at least 100us below Full pulse
(`LINK_CC_THROTTLE_GAP_US`). Their keypad ranges overlap: 800 to 1600us
and 1400 to 2400us. A value that violates the gap leaves the keypad open
and the setting unchanged. In place of the range it shows a warning:
`Idle pulse at most 1900us (100us below Full pulse)` or
`Full pulse at least 1100us (100us above Idle pulse)`.

The panel checks the same gap before sending the pair to the IOmcu. The
IOmcu's own write check enforces 400 to 2500us for each pulse but does not
check the gap.

Idle pulse and Full pulse change only while SAFE. The IOmcu accepts
the endpoints while the bench is SAFE, 300ms after the last edit; switching to
ARMED sends no endpoints. The list is closed while ARMED; should the bench
leave SAFE with the list open, it closes, and an open endpoint keypad goes
with it without taking its entry.

The 2s ARM hold gives an edit made before the press time to reach the
IOmcu. If the link is up but an edit is still pending, ARM is refused with
`Pulse range not yet sent to the IOmcu. Hold ARM again.` The bench stays
SAFE. If the IOmcu refuses the pair or stores different values, ARM stays
blocked and a message explains what to change. An edit here, a binding
change on OUTPUTS or a link reconnection must bring the pair into force
([A pulse range on its way](Safety.md#a-pulse-range-on-its-way)). The other
6 settings can change at any time.

All settings share one store. A change applies at once; SAVE asks for the
write. The panel writes the whole store on the first frame with the bench
SAFE, supply output off and no board drawing being fetched or retained,
the same write SETUP's SAVE asks for
([Keeping the values](Screens-setup.md#keeping-the-values)). Unsaved SETUP changes are
written with it. A refused write leaves all changes unsaved and SAVE reads
`NOT SAVED`.

### PROGRAM

![PROGRAM's list](img/motor-program.png)

PROGRAM shows three ESC-programming rows in the task area, using the same
registry as SERVO (`shared/ui/supply/prog_registry.c`,
[Programmer](#programmer)). The right side of
`ESCs via throttle stick` (German `ESCs per Gasknüppel`) reads `THROTTLE OUTPUT >`: it drives the throttle pins, uses no programming
port and requires no IOmcu capability. The second row opens the signal-wire
session described below. The third, `YGE ESCs`, opens
[YGE ESC programming](YgeProgramming.md); it stays dimmed until the IOmcu
reports `LINK_CAP_YGE`.

While a run cannot start on the bench as it stands, the row names the first
reason in place of `THROTTLE OUTPUT`, in the warning colour, and still opens
ESC STICK: its profiles read without the bench. The maker list shows the same
tag right of `ESC STICK` in its header. The order is RUN's
([ESC STICK](#esc-stick)):

| Tag | Stands while |
| --- | --- |
| `RUN NEEDS A PD MINI` | the supply is the panel's model |
| `THROTTLE PIN NOT READ` | the output binding is not read |
| `NO THROTTLE PIN` | no pin is bound as a throttle |
| `NO BEEP SOURCE` | neither the phase tap runs nor an INA3221 channel on SUPPLY reads |

Group headings appear only when a list has more than 8 rows. The output
card stays visible on the right while the list is open.

Tap the throttle-stick row to open ESC STICK one level down. The session
fills the body, covering the task area, rail and tabs; ARM and the tabs
cannot receive touches through it. Opening ESC STICK switches the bench to
SAFE if needed, even while another finger holds DISARM. An output strip
replaces the task tabs, with one line in the 10 x 20 font at x 12, y 4:

![ESC STICK under the output strip](img/motor-stick.png)

```
TARGET GPIO 0 GPIO 1 DSHOT300   SUPPLY 7.60V  1.00A   SAFE
```

| Part | Shows |
| --- | --- |
| `TARGET` (German `ZIEL`) | the protocol and the pins bound as throttle, as the CONTROL card's TARGET row names them, in at most 26 characters; in the warning colour while no pin is bound or the binding is not read |
| `SUPPLY` (German `NETZTEIL`) | the PD mini's output as it reads: `SUPPLY 7.60V  1.00A`; `SUPPLY ON` while it is on without a voltage and a current reading; `SUPPLY OFF`; `SUPPLY --` while the supply does not answer |
| `SAFE` or `ARMED` | the bench; ARMED in the danger colour |

The strip is at most 100 characters, 1000px, in English and in German. It
is repainted when its text changes.

From ESC STICK's manufacturer list, the home tag closes the session and
returns to PROGRAM. From there it returns to the menu. Leaving MOTOR & ESC
at any level ends a stick run, switches off the supply output that the
run switched on, switches the bench to SAFE and closes ESC STICK. Returning
to MOTOR & ESC leaves PROGRAM at its list.

The row `AM32, Bluejay, BLHeli_S, ESCape32`, `SIGNAL WIRE` at its right, opens the signal-wire session: [ESC signal wire](EscWire.md). It is dimmed until the IOmcu reports `LINK_CAP_PROGRAM`.

The bench identifies and drives ESCs with
BLHeli_32 firmware and sends the DShot special commands, but cannot read
their parameters: [Parameters of ESCs with BLHeli_32 firmware](BLHeli32.md).

### ESC STICK

ESC STICK programs an ESC through its throttle-stick menu, from an ESC
profile; [Stick programming](StickProgramming.md) describes the runs.

ESC STICK controls normally act on a tap: lift inside the pressed control,
within 8px of the starting point on each axis. Sliding away or across a
control does not activate it. Each control accepts one finger at a time.
Four controls use the press directly:

- HOLD 2s: RUN: its 2s hold starts at the press.
- DONE on a manual step's prompt before a power-up: its 2s hold starts at
  the press, once DONE is lit.
- ABORT of a stick run, on the run's page and on a manual step's prompt. It
  stops a motor, so it does not wait for the lift, and it answers a second
  finger.
- The keys of the search keyboard, which follow their own press and lift.

ESC STICK lays out on the body under the output strip, from body y 28,
with its labels, rows and buttons in the 10 x 20 face:

| Part | Place and size |
| --- | --- |
| crumb row | y 30 to 78: BACK 120 x 48px, the trail in the 12 x 24 face, and at the right the search field (260px, its X 48px) and `^` and `v` (56px each) on the list |
| list | 7 rows a page, 48px tall at a 56px pitch from y 84, 984px wide; a model's name in 30 characters; the footer line ends 4px above the alert band |
| profile's page | the parameter card on the left, 660px, y 84 to 388: 5 rows a page, 48px tall at a 56px pitch, each with its number, its name (up to 23 characters), its value in a 250px column and `-` and `+` of 48 x 48px, 8px between any two; the note across the body on up to 2 lines from y 396 |
| side column | 340px right of the parameter card: CHANGE, the rows shown and `^` and `v` of 48 x 48px; MANUAL INTERVENTION REQUIRED, 310 x 48px; then how the profile's menu works, the supply and the entry time, BEEP MIN, LONG and GAP MIN where the profile states its beep lengths, and the picked row's help, wrapped to 31 characters a line |
| footer | y 444 to 492, 4px above the alert band ([The footer and the settings list](Screens.md#the-footer-and-the-settings-list)): `[ESC STICK] [RUN n / ABORT / OK] [OPTIONS]` on a profile's page, its run and its result |
| run and result | the device card across the body from y 84 with its two lines (the second: the supply, the entry time, BEEP MIN and LONG with their source), the run's card under it from y 136 to 388 with the stack light at its right, two help lines from y 394, and the footer; a result's MANUAL INTERVENTION REQUIRED, 330 x 48px, left of the stack light at x 614 to 944, y 244 to 292; the change lines beside it end 12px to its left, and the lines from the seventh on run under it |
| warning, manual steps, prompt | a panel over the pages and the footer from y 28, its title in the 20 x 36 face, its lines at a 22px pitch, its buttons 48px tall ending 4px above the footer, so a second tap on RUN's place lands on none of them |

BACK and the home tag move up one level: from a stick profile to its list,
from a manufacturer's models to the manufacturer list, then to PROGRAM.
On the RUN warning, the home tag acts as CANCEL; on manual steps it acts
as OK. During a stick run it acts as ABORT, ending the run and leaving its
result visible.

The list starts with manufacturers in alphabetical order, each showing
the number of models with runnable profiles:

![The makers](img/motor-stick.png)

Select a manufacturer to list its models, one per row, sorted by current,
then voltage, then name. Each row shows the family and profile status,
including any reason it cannot run. Select a model to open its family's
profile:

![Kontronik's models](img/motor-stick-hand-list.png)

SEARCH filters the current list. Its keyboard opens on the right, narrowing
the list alongside it; each keystroke updates the filter. Search matches
the manufacturer plus family name or the manufacturer plus model name,
each treated as a single string. A manufacturer appears if any of its
models matches. Search ignores case; `*` matches any sequence of characters:

![Typing a search](img/motor-stick-find.png)

OK keeps the search on both levels, X clears it:

![A search applied, Hobbywing's models](img/motor-stick-found.png)

Every profile item starts at KEEP. Use the steppers to choose values; RUN
shows how many have been selected:

![Two values picked](img/motor-stick-items.png)

RUN opens the full-screen warning PROPELLER REMOVED? MOTOR SECURED? A motor
connected to the ESC must be secured and have its propeller removed, or be
replaced by a resistor load. Hold HOLD 2s: RUN for 2s to start:

![The warning](img/motor-stick-warning.png)

RUN stays closed and shows a reason beside the button if no throttle pin
is assigned, the output bindings have not been read, the supply is the
panel's model, or the run has no beep source: neither the phase tap runs
nor an INA3221 channel that watches SUPPLY delivers windows
(`No beep source. Switch the phase tap on, or set an INA3221 channel to SUPPLY, on SENSORS.`).
Any of these conditions also closes an open warning
([Before a run](StickProgramming.md#before-a-run)).

Profiles requiring a physical action at the ESC, such as fitting or removing
a jumper or pressing a button, show an amber MANUAL tag in the list and an amber
MANUAL INTERVENTION REQUIRED button on the profile page. The button lists
the steps and their timing; this list also appears when the profile first
opens. The warning lists steps required before power-up. During the run,
each later step pauses execution with DONE and ABORT, waiting at most 60s
([Manual steps](StickProgramming.md#manual-steps)):

![A profile with manual steps](img/motor-stick-hand.png)

![The run waiting for the jumper](img/motor-stick-hand-prompt.png)

Some Kontronik ESCs lock if power is removed before they confirm the stored
mode. For these ESCs, the run keeps power on and the stick at the store
position until DONE:

![The run waiting for the ESC's confirmation](img/motor-stick-hand-end.png)

While it runs, the page shows the phase, the beeps of the group under way,
the last group and the beep source: `BEEPS FROM THE PHASE TAP`, or the
INA3221 channel with its current, its floor and its window interval,
`INA 0x40 CH2   CURRENT 750mA   BASELINE 150mA   EVERY 50ms`
([Where the beeps come from](StickProgramming.md#where-the-beeps-come-from)). ABORT, the home tag, STOP and leaving the screen end it
with the throttle at MIN, the supply off and the bench SAFE. The stack light's
green is on while a beep is detected, for at least 150ms:

![A run](img/motor-stick-run.png)

When the phase tap is enabled in SETUP, the run page adds a read-only line
below current. It shows the tap's state, pitch from its latest 8ms window,
counts of beeps lost by the IOmcu or missed by the panel, and the last four
beeps with number, duration in ms and mean pitch in Hz. A run started
while the capture runs counts these beeps; the source stays the run's to
its end.

![A run with the phase tap running](img/motor-stick-tone.png)

| State | Meaning |
| --- | --- |
| `RUNNING` | the capture runs |
| `OVERRUN` | it runs, and the capture ring or FIFO overran since the tap was enabled |
| `WAITING` | no link, or the TONE page has not answered in the last 500ms, or its flags say the tap runs and its window number has not moved for 1.5s, or the tap was switched off and the page still holds it on |
| `NO TONE PAGE` | the IOmcu speaks a protocol older than 4.8 |
| `PIN NOT FREE` | the IOmcu holds the tap off: its pin is bound elsewhere, or the IOmcu runs no capture since its boot (core 1 not started) and its saved set-up has the tap enabled; the second clears only with a restart of the IOmcu |
| `NOT RUNNING` | enabled, and the page holds the tap off or does not run it: the set-up was refused or is not written yet |

PITCH and LOST come from the latest status read. They show `--` and hide
OVERRUN when no status read newer than 500ms is available: in `WAITING`,
`NO TONE PAGE`, and `NOT RUNNING` when the page reports the tap disabled.
MISSED and the beep history are the panel's own records and remain visible.

The result stays visible until OK. Its red light indicates an unexpected
end, including a stop raised by the bench itself. The light stays dark for
DONE, a pressed STOP, ABORT, the home tag or leaving the screen
([the list](StickProgramming.md#how-a-run-ends)):

![Done](img/motor-stick-done.png)

![Stopped](img/motor-stick-aborted.png)

![Ended by the supply](img/motor-stick-failed.png)

The footer's OPTIONS opens the settings list
([The footer and the settings list](Screens.md#the-footer-and-the-settings-list)):
Voltage and Current limit under SUPPLY, the beep timings under TIMING AND
DETECTION. None of them is measured. OPTIONS takes a press on a SAFE
bench with no run under way; otherwise it is grey and a tap puts
`OPTIONS open on a SAFE bench only. Switch to SAFE first.` in the alert
band. A bench that arms under the open list closes it.

![The OPTIONS list](img/motor-stick-timing.png)

The list covers the whole body, the output strip included; its strip reads
`[ESC STICK] [RESET ESC STICK] [SAVE]`. A tap on a number's value opens the
keypad, 1004 x 482px. It shows the setting's name, range and unit. Decimal
places follow the step size: one for Voltage's 0.1V, two for Current
limit's 0.05A. OK rounds to the nearest step, as the keys do: 1.23A
becomes 1.25A, and a notice in the alert band names the value stored and
the step. A change applies at once; SAVE keeps it. RESET ESC STICK
sets the 14 settings to their defaults and no other. Voltage 0.0V takes
the voltage from the profile's cell count. Profile items use lists of the
ESC's own values and do not open a keypad.

![The keypad of Beep min](img/motor-stick-timing-keypad.png)

## Servo

![The SERVO hub](img/servo-hub.png)
![LIVE](img/servo.png)

Here for the first time? [Where does the servo go: J1 or
J2?](Servo.md#where-does-the-servo-go-j1-or-j2) explains the connectors, the
voltage and the first steps.

SERVO opens on its hub: the PLANE tile across the top, 1004 x 96px at x 10
and y 10 of the body, and under it nine tiles of 328 x 96px, at x 10, 348
and 686 and y 116, 222 and 328, in the order of use.

| Tile | Screen | Shows |
| --- | --- | --- |
| PLANE | PLANE | the planes on the card, each with its servos, ports and angles ([Planes](Planes.md)) |
| LIVE | LIVE | the dial, the knob, the readings COMMANDED, MEASURED and CURRENT; OPTIONS opens the servo profile |
| SWEEP | SWEEP | the dial with the sweep; OPTIONS opens CURVE, SPEED, RANGE and DWELL TIME |
| TEST | TEST | the AUTOMATIC TEST card, SUPPLY's caps, the plot and the run's box, the READY card in place of the output card, HOLD 2s: ARM + START in the footer; OPTIONS opens the automatic test's list |
| LIMIT RUN | LIMIT RUN | the mode and output lines, LOW END and HIGH END and the state lines on the left card, the READY card in place of the output card, HOLD 2s: ARM + START in the footer; OPTIONS opens MODE, SERVO, SERVO PULSES, CURRENT, Wait before PWM, DUT NAME, RUN NOTE and USER LOGS ([Running it](Servo.md#running-it)) |
| RUDDER | RUDDER | deflection in ° and mm, LENGTH, 1000us, CENTER, 2000us, ZERO and RESET MAX, -10us and +10us without a knob that answers ([Rudder deflection](Servo.md#rudder-deflection)) |
| RUDDER AUTO | RUDDER AUTO | AUTO's box in place of LENGTH and the drive buttons, GRAPH right of TOLERANCE after a run ([GRAPH on the result cards](#graph-on-the-result-cards)), the READY card in place of the output card, HOLD 2s: ARM + START in the footer ([AUTO end points](Servo.md#auto-end-points)) |
| KST | KST | the KST and Chaservo programmer over the left card ([Programmer](#programmer)) |
| HITEC | HITEC | the Hitec programmer over the left card ([Hitec programmer](#hitec-programmer)) |

Each tile shows its name and a line of at most 31 cells of 10 x 20.

With the surface pins bound as S.BUS, LIVE's and SWEEP's lists end in the
S.BUS block, and a command carries the S.BUS servo it is for
([S.BUS servos](Servo.md#sbus-servos)).
TEST's line names the steps TEST's next run takes, as TEST's READY card
does: `4.8-6.0V, BROWN-OUT` with HV SERVO off, `4.8-8.4V, BROWN-OUT` with
it on, `NO STEP CHOSEN` with no step and no BROWN-OUT. KST's
and HITEC's tiles are grey while the IOmcu does not report the capability
their port needs or another session holds the port; a tap on a grey tile
names the reason in the alert band and opens nothing. The last tile is
[SERVO NODE](Servo.md#servo-node-the-servo-nodes-channels).

The hub drives nothing. Its footer holds SERVO with the port line under
it, an empty middle slot and OPTIONS, which opens the servo profile's
list ([Settings](#settings)). While the programming ports' 5V reads ON,
the middle slot reads `PROG 5V ON 5.02V 0.120A` in red behind a bolt, the
last window of the INA3221 channel that watches the 5V, or
`PROG 5V ON --V --A` without one: the 5V is switched on the function
screens only, and it stays on from one SERVO screen to the next. The bench is SAFE on the hub: every leave of
a function screen switches it to SAFE.

The home tag climbs one level: from a function screen to the hub, from the
hub to the menu. A list, a run's page or a panel closes first. On KST and
HITEC the home tag is the session's way back: it ends a session that
holds no port and returns to the hub ([Programmer](#programmer)).

Every function screen has the same frame. The 620px left card runs from y
8 to the card floor at y 436 of the body. The right card, x 636 to 1016,
starts with the PORT button (y 8 to 56). On LIVE, SWEEP and RUDDER it
holds READY's rows and the controls under them; on TEST, LIMIT RUN, RUDDER
AUTO, KST and HITEC the READY card. No function screen has OUTPUT ON or a
PROG 5V box: OUTPUT ON is SUPPLY's, and ARM's 2s hold switches the supply
on. TEST, LIMIT RUN and RUDDER AUTO set SUPPLY's SET A through their
PD MINI row. The
footer at y 444 to 492 holds three 328 x 48px slots: the function's name
with the port line under it, ARM or DISARM (WRITE n VALUES on KST and
HITEC), and OPTIONS. OPTIONS is grey while the
bench is not SAFE, while a sweep or a run is under way, and names that in
the alert band on a tap. On LIVE OPTIONS opens the servo profile, the
hub's list ([Settings](#settings)).

LIVE, SWEEP and RUDDER show READY under the PORT button: rows of 30px from
y 96, each a [sign](#the-signs-of-a-ready-row), a label of 10 cells and a state of 20. LIVE has PORT,
ZERO, SUPPLY and ARM; SWEEP has PORT, SUPPLY and ARM; RUDDER has PORT,
ANGLE, ZERO, SUPPLY and ARM. The SET row follows 4px under the last row,
y 220 to 268 on LIVE, y 190 to 238 on SWEEP and y 250 to 298 on RUDDER:
SET V and SET A, 80 x 48px each, 8px apart, and the plot to the column's
end, 180 x 48px.

| Control | LIVE | SWEEP | RUDDER |
| --- | --- | --- | --- |
| SPEED | track x 716 to 1004, y 274 to 314 (288 x 40px); SPEED over its value in the 60px left of it | label row y 244, track y 268 to 308 across the column (356 x 40px) | none |
| type pill, 356 x 32px | y 324 to 356 | y 318 to 350 | y 318 to 350 |
| buttons, 174 x 48px each | CENTER and RELEASE, y 360 to 408 | SWEEP and RELEASE, y 356 to 404 | none |

A tap on the pill opens the servo profile, the hub's list, in the OPTIONS
list's place with TYPE in view; it opens on a SAFE bench only and names
the refusal in the alert band otherwise, as OPTIONS does. The rail line at
y 412 names the meter of what feeds the servo and reads its volts and
amps, `5.02V  0.120A`, or `--V  --A` without a reading; with the panel's
model as the supply, SIMULATED follows the name.

SET V and SET A are SUPPLY's set points, not a copy. A tap opens SUPPLY's
keypad, VOLTAGE or CURRENT LIMIT, inside SUPPLY's caps narrowed by its
OUTPUT LIMITS. A value typed while the output is live waits for SUPPLY's
question where OPTIONS, CONFIRM WHILE ON, KEYPAD asks it, ARMED or SAFE;
a voltage raised past 6.0V waits for the HV warning's 2s hold. While a
programming port holds the PD mini the values are dim and a tap names the
hold in the alert band. On the rbmod carrier's programming port the servo
runs from the fixed PROG 5V: the row reads `PROG 5V` over `5V FIXED` and
takes no press. The plot is the one every function screen shows, below.

Every function screen shows the same plot of what feeds the servo:

| Screen | Place | Size |
| --- | --- | --- |
| LIVE, SWEEP, RUDDER | the SET row, right of SET A | 180 x 48px |
| KST, HITEC | the READY card, 8px under the last row to 8px over the rail line | 356 x 172px on KST, 356 x 142px on HITEC |
| TEST | the left card under SUPPLY's caps, beside the run's box while it shows | 600 x 170px, 246 x 170px beside the box |
| LIMIT RUN | the left card under eight rows of state lines, y 374 to 432 | 600 x 58px |
| RUDDER AUTO | the left card right of ZERO and RESET MAX, y 240 to 288 | 260 x 48px |

A legend over the plot reads volts, amps and watts, `5.02V  0.120A  0.60W`,
each in its trace's colour, VOLT's, CURR's and PWR's on SUPPLY. The
meter's name stands left of them where the width takes both. A view under
80px tall draws the legend in the 8 x 16 face and the plot without its
time base. One point per reading, 20 a second: a view shows the last
width / 20 seconds, 9.0s on LIVE, 17.8s on KST, 30.0s on TEST and LIMIT
RUN, 13.0s on RUDDER AUTO. Every view scales over the last 600 points,
30.0s. A new reading repaints the plot and the rail line alone.

On the rbmod carrier's programming port the plot and the rail line read
the PROG 5V: the INA3221 channel that watches it, named `INA PROG 5V`
where the carrier's rail names the channel and `PROG 5V 0x40 CH3` where
its address does. Without a window of that channel the rail line reads
`PROG 5V NO READING` and `--V  --A`, the legend `--V  --A  --W`; the PD
mini's values never stand in for the PROG 5V.

| Row | Check, or bolt while on | Arrow: ARM does it | Triangle or dash: ARM is not refused | Cross: ARM is refused |
| --- | --- | --- | --- | --- |
| PORT | the port line; on a programming port PORT PWM reads on | on a programming port while SAFE with PORT PWM off, `J1-1 PWM OFF` | PORT PWM off and ARM does not switch it, for one while a programmer holds the port; no target, or its pins not read | a port that gives no pulse, with its reason |
| ANGLE, RUDDER | the angle source's name | - | triangle, `NO ANGLE: CHECK THE SOURCE'S WIRES OR LINK` | - |
| ZERO, LIVE | `SET` | - | dash, `ZERO NOT SET`: LIVE drives without it; a tap sets the zero MEASURED reads from | - |
| ZERO, RUDDER | `SET` | - | triangle, `ZERO NOT SET`; a tap sets the zero | - |
| SUPPLY | bolt: `ON` for PROG 5V, `ON 6.00V` for the PD mini. Check: the rail reads 3.0V or more without a PD mini, `FED FROM ELSEWHERE` | while SAFE and off, `ARM SWITCHES IT ON` | triangle: a rail at 3.0V or more with the PD mini off, `FED FROM ELSEWHERE`, and ARM leaves the PD mini off; no PD mini answers, `EXTERNAL`; a programming port holds the PD mini. Dash: PROG 5V waits on a port with a cross | a set point past 6.0V, `TAP: HV WARNING`; PROG 5V not read or held by a programming port |
| ARM | bolt, `ARMED` | `HOLD 2s`; `ARM ASKED` while the hold's steps run, `CONFIRM ON NODE` on a node port | dash: another row names the reason ARM is refused | a programmer, a limit run or an automatic test that keeps ARM from the bench, named |

The SUPPLY row's label names the feed: PROG 5V on the rbmod carrier's
programming port, PD MINI where a PD mini answers, SUPPLY where none does.
A tap on a row names its state in the alert band, for example
`SUPPLY: No PD mini answers, so you switch the servo's supply yourself. Or set one up on SUPPLY.`, unless the tap fixes it. PORT opens the port list, ANGLE
the ANGLE SOURCE list ([Servo](Servo.md#angle-source)), and the red SUPPLY row
past 6.0V the HV warning. No row takes a
press while another press is held or while ARM's steps run. ZERO takes
its tap ARMED and SAFE: a zero drives nothing, and the surface sits at
neutral while the servo holds CENTER.

LIVE's ZERO is the zero MEASURED reads from; after the tap MEASURED reads
+0.0° at that position. It works for every angle source:

| ANGLE SOURCE | A tap with a reading on show | Reads SET |
| --- | --- | --- |
| AS5600 | takes the live count, 0 to 4095, as ENC CENTER and asks a save: the setting of ENC CENTER on LIVE's and RUDDER's lists and of SETUP > SENSORS > AS5600 center | ENC CENTER is not 0, its default, or a count was taken since the panel started; a center kept from before a restart reads SET |
| IMU | asks the IMU's own ZERO, the one of SETUP > WIRELESS > IMU: every IMU angle, roll, pitch and yaw, from the current position. It drops RUDDER's zero and MAX taken on the IMU, as that ZERO does | the IMU reports its zero taken; the IMU's zero lasts until the restart |
| NODE | asks the angle node's own ZERO; refused with its reason in the alert band while the node warms up | the node's zero is taken |

Without a reading from the current link, after a link loss until a new
reading arrives, while the AS5600 reports no magnet, or without a valid
reading of the IMU or the angle node, a tap takes nothing and names the row's state in the alert
band: `SET ZERO WITH THE SURFACE AT NEUTRAL`, or `NO ANGLE: CHECK THE SOURCE'S WIRES OR LINK` on a row that reads SET. RUDDER's ZERO is RUDDER's own
deflection zero ([Rudder deflection](Servo.md#rudder-deflection)) and
changes no ENC CENTER. Current limitation: a count of 0 taken as ENC
CENTER reads SET until the restart and `ZERO NOT SET` after it.

ARM's steps judge the rail again on every frame until they ask the PD
mini's ON. A rail fed from elsewhere by then ends them refused, every
output off. Current limitation: from the PD mini's ON to its read-back, up
to 1000ms, the INA3221 cannot tell a supply connected to the rail from the
PD mini's own output. A supply connected in that time feeds the rail beside
the PD mini, and the steps arm.

![LIVE on the rbmod carrier: PORT PWM and PROG 5V behind arrows, ARM switches them on](img/servo-rbmod.png)

RUDDER AUTO and LIMIT RUN keep the PORT button and show a READY card in
the output card's place: rows of 30px from y 96, ten on each, the most
the card holds above the rail line at y 404, each a [sign](#the-signs-of-a-ready-row), a label of 10
cells and a state of 20. Each state sits on a raised tag 24px high, its
right end cut at 30° from vertical, and the tags of one card share the
left edge the widest state shown needs: its text, 9px each side and the
14px cut. Their footer's middle slot is HOLD 2s: ARM +
START, which switches PORT PWM and the supply on, waits for their
read-back, arms and starts the run in one hold
([Servo: AUTO end points](Servo.md#auto-end-points),
[Servo: Running it](Servo.md#running-it)). Nothing of the output card
takes a press on either screen. A tap on RANGE, PULSE MIN to PULSE MAX,
opens the servo profile with PULSE MIN in view. User logs has no row on
either card, which is full: their OPTIONS lists hold it, beside DUT
NAME.

TEST shows a READY card in the same place: eight rows from y 96, PORT,
METER, ANGLE, PD MINI, STEPS, RANGE, ARM and LOG, and the rail line at y
404. ANGLE names the angle source, in amber while it is switched on and does
not answer; it refuses nothing, and a tap on it opens
the ANGLE SOURCE list ([Servo](Servo.md#angle-source)). A tap on RANGE
opens TEST's OPTIONS list on its RANGE row. LOG reads User logs: `ON`,
or `OFF` behind a dash, where a run writes no file. A tap switches it and saves
it; under a run or its start steps the tap is refused with `LOG: The run
keeps its setting. Switch it after the run.`, and the row reads the state
the run started with. LOG refuses nothing. Its
footer's middle slot is HOLD 2s: ARM + START, which switches PORT PWM on
where the port needs it, arms and starts the automatic test in one hold;
the run's steps switch the PD mini at each step's voltage. During the run
the slot reads STOP TEST, which ends the run on its press. The plot of
what feeds the servo stands in the left card, under SUPPLY's caps.

KST and HITEC keep the PORT button and show a READY card in the output
card's place: PORT, the supply the session's CONNECT switches, and SERVO,
the servo read; HITEC adds SERIES under PORT, D SERIES or CLASSIC, whose
tap opens the two over the left card while the session holds no port. While the supply reads ON, a tap on its row
switches it off, also under a panel over the left card. Their footer's
middle slot is the session's WRITE n VALUES; neither screen has ARM
([Programmer](#programmer)).

![RUDDER AUTO on the rbmod carrier, the ARM + START sequence waiting for the PROG 5V's read-back](img/servo-rudder-auto-start-rbmod.png)

PROG 5V, switched by ARM on LIVE, SWEEP or RUDDER or by ARM + START on
LIMIT RUN and RUDDER AUTO, stays on from one SERVO screen to another, the
hub's included, and goes off when SERVO is left for any other screen. The
end of a LIMIT RUN or RUDDER AUTO run switches it off.

A keypad, keyboard, list, warning, confirmation dialog or programmer
covers the left card down to the card floor. The right card, the PORT
button and the footer stay in view.

LIVE shows the horn angle at the top left, with `ARM FIRST` below it while
SAFE, and the servo dial with a 150px radius. Three readouts span the foot
of the card in equal columns: COMMANDED in microseconds, MEASURED in
degrees and CURRENT in amps. Labels and units sit above 44px numerals,
ending 8px above the card floor. The +90 and -90 labels sit left of their
dial ticks.

Numerals wider than their 198px column use a smaller font, for example a
current held at `-1000000.00`. These readouts appear only on LIVE; the
other screens show current on the line above the plot.

The horn is drawn at subpixel positions. Its tip is 98px from the shaft,
moves 1.7px per degree and stays within 0.1px of its calculated angle.
Movement redraws only the bounding boxes around its previous and current
positions in each frame buffer, about 160px across, plus the angle,
COMMANDED and MEASURED numerals. It does not redraw both whole cards.

While ARMED on LIVE, drag on the dial's arc to command a position. The
solid arm shows measured position; the faint arm shows commanded position.
Their gap reflects the servo's lag. Rings around the tip pulse while the
servo is driven.

Lifting the finger keeps the position held: the screen repeats the last
command every SERVO_HOLD_MS. **RELEASE** returns the surfaces to the middle
of their travel but leaves the pins assigned and pulsing. Switching to
SAFE stops the pulse edges; leaving SERVO also switches to SAFE.

When enabled, the rotary knob moves the horn from its current position
on LIVE, SWEEP, RUDDER and RUDDER AUTO ([the knob](Screens-setup.md#panel-the-rotary-knob)).
It has no effect on the hub, TEST, LIMIT RUN, KST, HITEC, a list or
beneath an open panel. A turn in the frame when a screen reappears is
ignored; the next turn works.

Only one finger drags the dial. A second press anywhere on the screen
ends that drag, as it does for SPEED. The drag filter stops at the angle
it has reached. Press the dial again to begin a new drag.

The first press commands its dial angle immediately. Subsequent movement
passes through a one-pole filter with a 20ms time constant
(`SV_DRAG_TAU_MS`), calculated from each frame's duration. It behaves the
same at 30, 60 or 120 frames per second. Both the drawn horn and the sent
pulse follow the filtered angle, lagging by 1.8° behind a finger moving
at 90°/s.

The filter smooths the mismatch between touch reads every 10.5ms and frames
every 16.6ms. At 90°/s, the horn advances 1.0° to 1.8° per frame; unfiltered
reads give 0.5° to 2.1°. On a normal release, the target continues to the
finger's final angle, covering 99% of the remaining distance in 100ms.

Any other command ends the filter immediately: SAFE, DISARM, STOP, RELEASE,
CENTER, SWEEP or the knob, even a turn resulting in the last filtered pulse.
A press that cancels the drag before release also stops the filter: a
finger on the status band, STOP or alert band, a press with the dragging
finger's own track id after its release went missing, or the dragging
finger moving into the status band. A second finger elsewhere on the screen
leaves the drag running: on SPEED it changes the rate, and the move under
way takes it. A second finger on the dial takes nothing from the first;
CENTER, SWEEP and RELEASE under a second finger end the drag and take the
horn. The filter stops at its
current angle and sends no further commands. It cannot move anything while
SAFE. The next ARM starts at rest, with no remaining drag input.

SERVO drives channels assigned the surface role. Their pins and protocols
come from the bindings. All eight PPM channels are surfaces, so an assigned
PPM output follows SERVO like an assigned SERVO PWM output. If no
surface channel is assigned, the screen sends no position command and no
pin moves.

SPEED controls the output's rate of travel in degrees per second of horn
movement. At 100%, commands pass through directly and the servo moves at
its own speed. Below 100%, the bench ramps the command; crossing at 30%
takes three times as long as at 90%. A change applies immediately to a
held output. Without feedback, the drawing follows that rate; at 100% it
jumps to the commanded position.

**ARM before moving a servo.** ARM enables the surface outputs and a
pulsing PROG PORT; throttle outputs send no pulse
([An arm for one role](Link.md#an-arm-for-one-role)). While the surfaces
are SAFE, the IOmcu writes zero-length pulses to the PWM pins and the
screen rejects position commands. The commanded position changes only
while the servo can follow it.

ARM requires the same 2s hold and colour fade as MOTOR & ESC. While ARMED,
a press switches to SAFE. Leaving SERVO also switches to SAFE and releases
the pin, so a hidden screen cannot keep a servo held or the bench ARMED.

On LIVE, SWEEP and RUDDER, ARM also switches what reads off and ARM can
switch: PORT PWM on a programming port, then PROG 5V on the rbmod carrier
or the PD mini's output. The hold's hint reads `Hold 2s: the port and its
supply go on, then ARM.` and the button flashes 300ms when the hold
fires. The hold then runs the shared steps of RUDDER AUTO's start: PORT
PWM, the supply, their read-back within 1000ms, ARM, ARMED within 500ms.
The button names each step in amber, `READ-BACK ...`; a tap on it ends them all off. A step that
fails switches every output off and names itself in the alert band, for
example `PROG 5V FAILED: NO ANSWER IN 1000ms. CHECK THE CAN CABLE, HOLD AGAIN`; the band goes when the
screen is left. Where nothing reads off, the hold arms at once.

The IOmcu refuses every supply's ON while its failsafe is latched (FAULT
01, for example after a panel-only restart). Where the band shows FAULT
01 and no FAULT 10 at the hold, the steps begin with FAILSAFE CLEAR: the
panel writes CLEAR, the write ARM makes before it arms, with the bench
SAFE, and reads STATUS again. FAULT 01 has to read clear within 500ms;
otherwise the steps end all off with `FAILSAFE CLEAR FAILED: STILL STOPPED AFTER 500ms. PRESS STOP, THEN HOLD IT 2s`. FAILSAFE CLEAR lifts only what ARM's own CLEAR
lifts. FAULT 10, a pressed STOP and a programmer that holds a port stay.
With a FAULT 01 read after the supply's ON the steps end at once with
`The supply stays off: the IOmcu is still stopped from before. Press STOP, then hold it 2s.` and wait for no read-back. With FAULT 10 they end at once with
`The supply stays off: no heartbeat (FAULT 10). Check stop button and heartbeat wire.`
While the band shows HWSTOP in its place, the line is
`The supply stays off: HWSTOP. Release the stop button or check its wire.`

OUTPUT ON and PROG 5V ON on SUPPLY, and the servo supply and PROG 5V ON on
RECEIVER, begin with the same FAILSAFE CLEAR. At the end of the 2s hold, with
the bench SAFE, FAULT 01 as the only fault, no STOP latched, no port held and
the link up, the panel writes CLEAR. The ON goes once FAULT 01 reads clear;
nothing is on before it. After 500ms the hold ends with `FAILSAFE CLEAR FAILED: STILL STOPPED AFTER 500ms. PRESS STOP, THEN HOLD IT 2s` and no ON. A STOP in the wait drops the ON
([Arm latch](Safety.md#arm-latch), `test_on_clear`).

With the bench ARMED, a port held or another fault beside FAULT 01 the ON is
not sent, and the alert band says so. An ON of SUPPLY's OUTPUT or of
RECEIVER's servo supply that the panel or the IOmcu refuses reads the two
alerts above. For PROG 5V ON they read `PROG 5V stays off: the IOmcu is still stopped from before. Press STOP, then hold it 2s.` and
`PROG 5V stays off: the IOmcu gets no heartbeat. Check stop button and heartbeat wire.` The STOP reset
clears FAULT 01 on every screen; it does not clear FAULT 10
(`test_supply_refused`).

ARM leaves the PD mini off where its set point is past 6.0V: only OUTPUT
ON's HV warning switches that on, and a tap on the red SUPPLY row opens
it. ARM leaves it off too beside a rail an INA3221 reads at 3.0V or more
while the PD mini is off; without an INA3221 window on the rail nothing
reads it, and ARM switches the PD mini on. A red row refuses the hold and
names itself in the alert band.

On these three screens DISARM, STOP, an error and a lost link switch
every output off: the bench to SAFE, PROG 5V and the PD mini's output. A
leave switches to SAFE and the PD mini off; PROG 5V stays on between SERVO
screens.

What each control does while the bench is SAFE:

| Control | SAFE | ARMED |
| --- | --- | --- |
| The dial | refused: no command, the horn and COMMANDED stay | commands the position under the finger |
| Rotary knob | refused; the turn is not kept | moves the horn from the commanded value |
| -10us, +10us on RUDDER, while Rotary knob is OFF or the knob does not answer | refused; drawn dimmed | moves the pulse 10us from the commanded value, a hold repeats; a hold stops at TRAVEL or PULSE MIN or MAX, whichever comes first |
| CENTER | refused; drawn dimmed | commands PULSE CENTER plus TRIM |
| SWEEP, PAUSE, PAUSED | refused; drawn dimmed | starts, pauses and resumes the sweep |
| RELEASE | sends the release; the value shown stays | centers the surfaces; the value shown becomes the rest |
| SPEED | set; sends nothing | set; a held position is sent again at the new rate |
| The hub's list: TYPE, FRAME RATE, PULSE MIN, CENTER and MAX, TRIM, TRAVEL, REVERSE | set on the hub, where the bench is SAFE; the next ARM rests under them | not reachable: the hub's leave of a function screen switches to SAFE |
| PORT | a tap opens the list of OUTPUTS and the 4 programming ports | locked; names the lock in the alert band |
| SET V, SET A on LIVE, SWEEP and RUDDER | a tap opens the keypad | a tap opens the keypad |
| READY's rows on LIVE, SWEEP and RUDDER | a tap fixes the row or names its state | no press |
| HOLD 2s: ARM + START on TEST | arms the bench and starts the run after its hold | starts the run after its hold |

While SAFE, the horn is dimmed and LIVE shows `ARM FIRST`. The horn and
COMMANDED retain the last driven position, or PULSE CENTER after restart.
Changing a pulse-width setting while SAFE changes the microseconds shown
for that angle; TRAVEL does not clamp the angle.

The SAFE-column behaviour also applies as soon as the screen requests
DISARM, by a tap or by leaving, or STOP is pressed while ARMED, before the
bench's SAFE report arrives. A sweep, pause, held position or automatic
test ends when that request is made.

On ARM, the commanded value becomes the pins' rest position: the midpoint
of the channel endpoints, 1500us for STANDARD PWM or 760us for NARROW 760,
without TRIM. Without feedback, the horn is drawn there immediately.
The first drag or knob turn starts from that value regardless of the
previous display; a 1% turn with STANDARD PWM requests 1510us. Changing
type or pulse width while ARMED before the first position command moves
the rest position and displayed value together.

A finger on the dial when the bench switches to ARMED, switches to SAFE or stops moves nothing
until it lifts and presses again. A position, a sweep or a pause the screen
has posted and the panel has not sent when the bench switches to SAFE or stops is not
sent, and a knob turn in that state is withdrawn: the value returns to the
one before the turn.

RELEASE while ARMED restores the same rest position as ARM: 1500us for
STANDARD PWM or 760us for NARROW 760, without TRIM. The commanded value
follows, and the horn is drawn moving there at SPEED. Any drag ends.
Press the dial to command a position again. The next knob turn starts
from rest: a 1% turn with STANDARD PWM requests 1510us.

The same behaviour applies to release at the end of an automatic test or
a release sent after changing type or pulse width while resting. Only
one command waits per frame. If a position and RELEASE occur in the same
frame, the later command is sent and shown. A knob turn is discarded in
a frame with RELEASE pending.

The type pill on LIVE, SWEEP and RUDDER shows the type, frame rate and
pulse range in force, as a red outline with the warning sign while they are ones that can
destroy a servo not made for them. The pill, 32px tall, reads
`STANDARD PWM  50Hz  1000-2000`: the type, the frame rate and PULSE MIN to
PULSE MAX in microseconds, two spaces apart. The longest, a 13-character
type at 560Hz with two 4-digit ends, takes 32 of the pill's 35
characters, so the range carries no unit. A pulse width typed in the
settings reaches the pill at once.

The READY card's rail line at y 404, y 412 on LIVE, SWEEP and RUDDER,
shows the servo rail as its meter reads it: the meter's name, then the
voltage in hundredths of a volt and the current in thousandths of an amp,
`5.02V  0.120A`. LIVE's CURRENT reading shows the current again, in
hundredths. The legend over each function screen's plot shows the power
in hundredths of a watt, `0.60W`.

| The servo rail's meter | Name on the line | LIVE's CURRENT, the line and TEST's plot show |
| --- | --- | --- |
| an INA3221 channel | `INA`, its part's address and channel: `INA 0x41 CH2` | the channel's last 50ms window: the mean current, the mean bus voltage at the load side of the shunt, and their product. One point of the plot per window, 20 a second |
| the PD mini | `PD MINI` | the supply's last sample. One point per sample |
| the model, while no IOmcu answers | `PD MINI` | the supply's last sample: the supply model's under the SIMULATION watermark, and no reading where SUPPLY's PD mini settings enables the PD mini, which does not answer without the link |

![The INA3221 as the meter](img/servo-ina.png)

The name stays `PD MINI` in both languages. With the PD mini disabled on
SUPPLY's PD mini settings the panel uses its supply model. SIMULATED
(SIMULIERT in German) then follows the name on the line in the warning
colour, one character after it. It appears and disappears with the model.

With an INA3221 meter, the line names its channel, `INA 0x40 CH1` through
`INA 0x43 CH3`, and shows no SIMULATED regardless of the supply model. This is
the channel watching the servo tester's target
([SENSORS](Screens-setup.md#sensors-the-ina3221-parts)). Before IOmcu protocol 4.25, it is
CH1 of the single part read through SENSE.

![The panel's model as the supply](img/servo-model.png)

On the [rbmod carrier](Carrier.md#power) no SERVO screen shows the PROG 5V
box. On LIVE, SWEEP and RUDDER the SUPPLY row names PROG 5V and ARM
switches it on; on LIMIT RUN and RUDDER AUTO ARM + START does. On KST and
HITEC the supply row reads ON while the 5V is on, and a tap switches it
off. While a programming port holds the 5V the tap switches nothing and
the alert band reads `A programmer holds a PROG port and its 5V. Tap LEAVE there first.` Leaving SERVO turns off 5V switched on by ARM, by ARM + START or
by the programmer's CONNECT, also after a session that switched it off and
on. While a session holds the port the 5V stays on and turns off when the
port is released, unless SERVO has been reopened; left in the off time of
the session's power cycle, the 5V does not come on again. A CONNECT on its
way is aborted and its 5V turned off.

SUPPLY has the PROG 5V box ([Supply](#supply)); see
[Carrier, The PROG 5V box](Carrier.md#the-prog-5v-box) for its rules.
After every ON, the box's, ARM's or a session's, the 5V must read 4750mV
or more within 200ms; otherwise SAFE, all outputs off, and the band
message `PROG 5V MISSING: 3.1V AFTER 200ms. CHECK THE SUPPLY VOLTAGE`.
Two windows below 3000mV after that cause the same fault with
`PROG 5V dropped (INA3221 0x40 CH3: 0.12V), all off. Check servo and wiring.`
([Carrier, PROG 5V missing or lost](Carrier.md#prog-5v-missing-or-lost)).
While the PD mini reads the carrier's input under 13.5V, the PROG 5V
row of the READY card on KST, HITEC, LIMIT RUN and RUDDER AUTO reads
`INPUT 5.1V < 15V` in red, and CONNECT and ARM + START are refused with
`INPUT 5.1V: NEEDS 15V. CHECK THE SUPPLY VOLTAGE`
([Carrier, The input supply](Carrier.md#the-input-supply)).

![KST with the input at 5.1V: CONNECT refused](img/servo-kst-rbmod-input.png)

![The KST programmer holding the 5V](img/servo-kst-rbmod.png)

The meter is selected once per poll
([the current monitors](Screens-setup.md#sensors-the-current-monitors)). The INA3221 takes
over after its conditions remain true for 1000ms. The PD mini takes over
on the first poll where any condition fails.

- A current is signed. LIVE's CURRENT shows it in hundredths of an amp,
  `0.41A`, `-0.02A`, `-1.64A`; a reading that rounds to zero is `0.00A`.
  The rail line shows it in thousandths, `0.412A`, `-0.004A`.
- A reading that did not arrive is `---` in LIVE's CURRENT, `--V` or `--A`
  on the line and a gap in TEST's plot: no sample yet, a supply that does
  not answer, no window since the link came up, a window without samples
  of that quantity.
- A window in which a sample read an end of the INA3221's range, 1.638A or
  -1.638A on a 0.1Ω shunt, shows its mean as it is, in the warning colour
  in LIVE's CURRENT. The clipped samples count in that mean at the end of
  the range.

  ![A clipped window](img/servo-clipped.png)

- Loss of the link clears the INA3221's last window. The readouts show
  `---` and `--` until another window arrives or the meter changes.
- Switching to or from the INA3221 clears the plot, so its trace always
  belongs to the named meter. Each window or supply sample is tagged with
  the meter selected by the poll that took it. Samples from before the
  change are excluded; none from after the change is omitted. The scale
  starts at 0, so negative current is drawn along the lower edge.
- LIVE redraws the CURRENT numerals alone when their digits or colour change.

The automatic test reads the servo rail's meter as the panel names it when
the run starts: the INA3221 channel while the INA3221 is that meter and the
supply is the PD mini, the PD mini's readings otherwise, and the model's
with the supply modelled ([The meter](Servo.md#the-meter)).

MEASURED shows the horn angle from the selected source, AS5600, IMU or the
angle node, in tenths of a degree from -180.0° to +179.9°. The AS5600 angle is measured
from its center count, ENC CENTER, and read 20 times per second. LIVE's
ZERO row sets that center from the live count, the IMU's zero with ANGLE
SOURCE IMU, the node's with NODE. The AS5600 angle requires AS5600 enabled under SETUP > SENSORS, a responding sensor and a detected magnet.
No response or no magnet (STATUS MD clear) gives `---`; the count is then
not a valid angle. A weak or strong magnet warning leaves the angle visible
and identifies the condition in the alert band.

With IMU or NODE selected, MEASURED uses the configured axis and sign. Without a
valid selected-source reading it shows `---`. If AS5600 is selected but
disabled, available servo feedback supplies the angle instead. COMMANDED
beside it shows pulse width in microseconds.

**The supply can also be set here.** Under the READY rows of LIVE, SWEEP and
RUDDER, SET V and SET A show SUPPLY's voltage and current-limit set points.
Both screens use the same values; changing either screen updates the other.
There is no output switch: ARM switches the supply on, DISARM and STOP switch
it off. On the rbmod carrier's programming port the row reads PROG 5V, whose
5V is fixed, and takes no press.

- A tap on a set point opens the keypad over the left card. A value outside
  the caps is brought inside them, as on SUPPLY.
- While the output is on, a typed set point waits for SUPPLY's question,
  OUTPUT IS ON, with APPLY and CANCEL, unless SUPPLY's OPTIONS, CONFIRM
  WHILE ON, KEYPAD is off. The question goes, unanswered, when the output
  goes off or on STOP. An APPLY tapped in the same frame as STOP applies
  nothing, though the supply reports the output off a sample later.
- A voltage raised from 6.0V or below to above it opens the warning HV
  SERVOS ONLY: standard servos are rated for 4.8 to 6.0V, and above that
  only a servo specified as HV (high voltage) is within its rating; a
  standard servo above it can be destroyed immediately. The
  voltage is applied after HOLD 2s TO APPLY is held, the gesture of the
  profile warning; CANCEL drops it. STOP ends the hold. With the output on it replaces SUPPLY's
  question, and it stays if the output goes off. A voltage already above
  6.0V changes without it. A voltage set on SUPPLY does not open it.

  ![The HV warning](img/servo-hv.png)

- After a KST or Hitec LEAVE that leaves the output on at the session's set
  points, SERVO asks under OUTPUT IS ON whether the set points from before
  the session go back onto it: `Restore your supply set points 5.50V 2.00A
  on the live output?`, with YES and NO. YES takes the path of a typed set
  point, HV SERVOS ONLY included; NO keeps the session's until the next
  OFF ([Servo programmer, The supply](ServoProgrammer.md#the-supply)).
  No other end of a port's hold asks.

- ARM does not switch the PD mini on above a 6.0V set point, wherever it was
  entered. The SUPPLY row then has a cross and reads `TAP: HV WARNING`; a tap
  opens HV SERVOS ONLY with the voltage. Only its completed HOLD 2s: OUTPUT ON
  switches on; STOP cancels the hold.
- Leaving SERVO turns off an output it switched on, whether through ARM,
  the HV warning, a test or the programmer's CONNECT. If a programmer holds the port,
  the output stays on to avoid interrupting the session or a write. It
  turns off when the port is released, unless SERVO has been reopened.
  Left in the off time of the session's power cycle, the output does not
  come on again. A CONNECT on its way is aborted and its output turned off.
  An ON requested by SERVO and still pending when the port takes the supply
  also counts as switched on by SERVO. An output another screen
  switched on is left unchanged; one no screen switched on goes off
  (see SUPPLY). The programmer, keypads and dialogs belong to SERVO;
  opening them is not leaving it.

**SWEEP runs a curve on the IOmcu**, keeping its timing independent of the
link. SWEEP's list sets CURVE (square, sine or triangle) and SPEED
(0.05 to 5 cycles per second). The automatic test's DWELL TIME sets the
hold at each end. The curve is centered on PULSE CENTER. RANGE is a share
of the permitted travel, limited by TRAVEL and the nearer of PULSE MIN
and MAX. The right-hand SPEED control limits motion as it does a drag;
trim is not applied.

The panel computes the same curve and times it from the IOmcu's start.
It waits for acknowledgement before drawing a new or resumed sweep; until
then the horn stays at the output position. Without feedback, it continues
from the output's position at the IOmcu start, following the curve at SPEED.
Two sweep-button taps in one frame cancel each other if the first command
has not yet been sent. Nothing is sent and the sweep keeps its previous state.

**PAUSE holds the current output position.** During a sweep the button
reads PAUSE in red: the sweep drives the output. Tap it to stop where the output has
reached, which may lag behind the curve because of SPEED. The button
changes to PAUSED with the warning-colour fill. The IOmcu holds the
position (link HOLD, SWEEP register 4), because only it knows the exact
output position. Without feedback, the panel draws an estimate. The panel
repeats HOLD every 100ms (`SERVO_HOLD_MS`), keeping the pause active beyond
the IOmcu's 500ms timeout. A pause does not queue behind sweep writes
already on the wire.

Tap PAUSED to resume from the saved curve phase, including progress through
a dwell and the ends already reached. That phase is captured when the
IOmcu acknowledges HOLD, not when PAUSE was tapped. During the exchange,
the IOmcu and drawing continue at the SPEED in force at the tap, for at
most 500ms. Without feedback, the horn is then placed at the estimated
output position at acknowledgement, following the curve with its slew
limit. A SPEED change made during this interval reaches the IOmcu only
when the sweep resumes.

After a tap on PAUSED, the horn stays still until the resume is acknowledged.
The panel then continues from the IOmcu's saved phase, using the timing of
both acknowledgements. This also applies if the resume tap precedes the
HOLD acknowledgement: the later HOLD acknowledgement still moves the horn
to the held position, and resume continues from there.

The IOmcu retains phase through HOLD and resumes with `LINK_SV_RESUME`
(protocol 4.6). The output approaches the curve at SPEED, immediately at
100%; normally it is already there. Changing CURVE on SWEEP's list
while paused starts a new sweep instead.

An IOmcu before protocol 4.6, or one whose hold has ended and therefore
refuses resume, restarts the curve: at center for sine or triangle, at the
first end for square. The alert band reports
`The IOmcu cannot resume a sweep, so it starts from the beginning. Update the IOmcu.` or
`IOmcu could not resume. Sweep starts again.` Tapping PAUSED after an
unanswered HOLD also restarts, since the IOmcu may be holding or still
running: `Pause was not confirmed. Sweep starts again.` A tap before a
HOLD that the panel subsequently abandons (below) starts nothing; the
pause ends with that HOLD.

![A paused sweep](img/servo-paused.png)

If HOLD is not repeated for 500ms, the IOmcu has released it. The panel
then releases the surfaces to center and draws the horn there. It also
ends the pause if HOLD is answered only after a retry or more than 500ms:
the IOmcu may have released and held again at another position, leaving
the held angle unknown. Ending the pause avoids retaining an uncertain
angle that a later profile change could command.

Link loss ends sweeps and pauses and draws the horn at rest. The IOmcu
rests the surfaces 500ms after the last write it received. Pending sweep
or hold commands are not sent when the link returns; the next tap starts
a new sweep.

Touching the dial, CENTER, RELEASE, STOP, switching to SAFE or leaving the
screen ends either a running or paused sweep; the button returns to SWEEP.
Changing type, frame rate, pulse width, trim, travel or reverse also ends
a pause and holds its angle as a position. With feedback, this is the last
reported angle, which the servo may still be approaching after the tap.
Without feedback, it is the drawn estimate at acknowledgement. Changing
SPEED preserves the pause and applies the new speed on resume. Missing
touch events pause a running sweep as PAUSE does.

Changing a setting restarts a running sweep with the new curve. The panel
continues drawing the old curve with its original pulses and TRAVEL until
the IOmcu acknowledges the new one. Each acknowledgement is matched to its
command, so changing SPEED or CURVE while a start is pending cannot make
an older acknowledgement draw the newer command. Profile or frame-rate
changes take effect immediately.

SWEEP is available while ARMED with a surface assigned, a live link and
IOmcu protocol 4.2; otherwise it is dimmed. The IOmcu stops a sweep that
has not been repeated for 500ms and leaves each surface at its reached
output position.

**SPEED LIMITS THE SWEEP** replaces SPEED's label on the right card, in the
warning colour, while SPEED is slower than the fastest change the curve asks
for. SPEED then shapes the motion instead of CURVE: a square, a sine and a
triangle all move as ramps at SPEED's rate and look alike, and the output
can turn back before it reaches an end. The line follows the settings, so it
shows before SWEEP is pressed as well as while a sweep runs. Raise SPEED, or
lower SPEED on SWEEP's list (the rate in Hz) or RANGE, to clear it. A square
jumps between its ends, so it shows at every SPEED below 100%. With the
SWEEP page's defaults (sine, 0.5Hz, RANGE 80%) and TRAVEL +/-90° it
clears at SPEED 63%, and for a triangle at 40%.
[Servo procedures](Servo.md#sweep-and-speed) gives the rule.

![SPEED limiting a sweep](img/servo-sweep.png)

**HOLD 2s: ARM + START begins the automatic test** from TEST's footer.
It runs the servo at the selected supply voltages, measures current at
rest, moving and holding, measures travel time, and finds the voltage at
which movement stops. [Servo procedures](Servo.md#automatic-test) describes
the method and files.

The 600 x 136px AUTOMATIC TEST card contains the run name; a summary such
as `4.8V, 6.0V, BROWN-OUT, 60s EACH` or `..., 20 MOVEMENTS EACH`; the
state line; the last result and files, such as
`LAST: PASS ATEST004.CSV + .TXT`; and the Stall threshold note. An aborted
result shows its reason in the warning colour, for example
`LAST: ABORTED - ERROR LINK`.

The READY card names what the hold needs, one row each:

| Row | Check, or bolt while on | Arrow: the hold does it | Cross: the hold is refused |
| --- | --- | --- | --- |
| PORT | the port that drives the servo | PORT PWM off on a SAFE bench | a port held by a programmer; PORT PWM off while ARMED; a programming port of the rbmod carrier, whose 5V is fixed: `PROG PORTS RUN AT 5V FIXED: NO STEPS` |
| METER | the servo rail's meter | - | - |
| PD MINI | the output and SUPPLY's SET A, the run's current limit: `ON 2.00A` | `ON AT START 2.00A`: the PD mini off, the run's steps switch it on | no supply answering; the PD mini off with the INA3221 reading 3.0V or more on the rail: `RAIL LIVE WITH THE PD MINI OFF: FED FROM ELSEWHERE` |
| STEPS | the steps, `4.8-6.0V, BROWN-OUT` | a step above 6.0V, behind a triangle: a tap opens HV SERVOS ONLY | no step chosen; a step outside SUPPLY's voltage caps |
| RANGE | the two ends in us | - | RANGE and TRAVEL place both ends at PULSE CENTER |
| ARM | ARMED | SAFE: the hold arms; `--` behind a dash while another reason refuses the hold | a limit run or RUDDER AUTO runs; a report still being written |

A row has a cross whenever one of its texts refuses the hold, and the hold is
then grey. A tap on PORT opens the port list; a tap on STEPS opens the
automatic test's list, or HV SERVOS ONLY for a step above 6.0V. A tap on
PD MINI without a cross opens SET A's keypad within SUPPLY's caps
([Servo: The run's current limit](Servo.md#the-runs-current-limit)). A tap
on METER while it reads PD MINI opens SETUP > SENSORS on the INA3221 part
whose channel watches the tester's target, else the first part fitted, and
the home tag returns to TEST; reading the INA3221 or the panel's model it opens
nothing. Neither takes a tap while the run or its steps are under way.
A red text longer than the row's 20 cells shows a tag: `FIXED 5V: NO
STEPS`, `NOT ANSWERING`, `FED FROM ELSEWHERE`, `OUTSIDE LIMITS`, `PORT PWM
OFF: DISARM`, `SERVO PROGRAMMING`, `TEST RUNNING`, `WRITING REPORT`. The
alert band names the whole text
([Servo: AUTO end points](Servo.md#auto-end-points)).

The Stall threshold note identifies thresholds no reading can exceed. It shows
`Stall threshold 2.00A must be below current limit 2.00A` when Stall threshold is at
or above SUPPLY's SET A. Otherwise, with the INA3221 as meter and
Stall threshold at or above its range, it shows
`Stall threshold 2.00A must be below INA3221 range 1.638A`. The factory value,
1.50A, is below 2.00A and below 1.638A, so neither note shows at the factory
values. The note does not refuse the hold; see
[Stall and constant current](Servo.md#stall-and-constant-current).

The hold takes 2s because it arms the bench, switches the supply on and
moves the servo. The settings are read when the hold fires; a change after
that reaches the next run. The bench has 500ms to report ARMED; past that
the sequence fails as `ARM: ...`, every output off and the bench SAFE.
With HV SERVO on and a step above 6.0V chosen, a tap opens HV SERVOS ONLY
with the highest step instead, and its HOLD 2s: ARM + START arms and starts.
HV SERVO is reset to off on every restart.

TEST remains visible at startup, with the current step on its state line.
A 346px run box under the card, from y 204, shows step and phase, with the
meter beside STOP TEST: `PD mini`, an INA3221 channel such as
`INA 0x41 CH2`, or `SIMULATION`. The run uses the meter selected when it
starts until it ends
([The meter](Servo.md#the-meter)). It controls the servo and SUPPLY's set
points and switch throughout.

Every end of the run, PASS and STOP TEST included, switches the bench to
SAFE; the next run arms again with its hold. The run ends early with the
output off and servo released to center on STOP TEST (in the footer or the
run's box), STOP, SAFE, link loss, leaving SERVO, touching
the dial, CENTER, SWEEP, RELEASE, tapping a set point, changing type,
pulses, trim, travel, reverse or SPEED, missing touch events, or the supply
conditions in [the list](Servo.md#what-ends-a-run).

After the run, SUPPLY's previous set points are restored regardless of the
visible screen. Restoration waits until the run's OFF has been sent and
a later sample confirms that the supply itself is off. A panel request
alone is insufficient: the PD mini follows one link exchange and one
module transaction later. No ON may be pending, and OUTPUT ON must not
be held on SUPPLY or on SERVO's HV warning. Set points edited after the run ends are
left unchanged.

![A run](img/servo-run.png)

The result remains in the run's box until CLOSE and on the card's LAST line
until the next run. It shows PASS with the longest travel time and the highest
holding current, or FAIL or ABORTED with a reason, and the files saved in `USER/LOGS`:
`ATESTnnn.CSV`, followed by `+ .TXT` once the complete report reaches the
card. With User logs OFF under [Setup](Screens-setup.md#setup) > SD CARD, it shows
`USER LOGS OFF` and writes no files. GRAPH at the file's line in the box
opens `ATESTnnn.CSV` in LOGS' graph
([GRAPH on the result cards](#graph-on-the-result-cards)).

![A result](img/servo-result.png)

A run that read the INA3221's windows names it there, as the line over the
plot does:

![A result on the INA3221](img/servo-result-ina.png)

FAIL names the first limit passed on one line, the run's reading and the limit
behind it. The order is the Stall threshold, the holding current, the idle
current and the travel time, then moves that started and did not end. The
report lists every limit ([Automatic test](Servo.md#automatic-test)).

| Line | What passed |
| --- | --- |
| `STALL: 1.240A OVER 1.00A` | the Stall threshold |
| `HOLD 0.122A OVER 0.100A` | Holding current max |
| `IDLE 0.122A OVER 0.100A` | Idle current max |
| `TRAVEL 700ms OVER 500ms` | Travel time max |
| `MOVES NOT FINISHED: 2` | moves that started and did not reach their end |

![A result over the holding current's limit](img/servo-result-fail.png)

**HOLD 2s: ARM + START begins the limit search** on LIMIT RUN.
The servo moves outward in 10us steps until current indicates binding.
SEARCH + PROGRAM also reduces the selected servo family's end settings
until both ends are free: LEFT ANGLE and RIGHT ANGLE for KST and Chaservo,
LEFT END and RIGHT END for Hitec.

On a SERVO PWM pin, the search runs from PULSE CENTER to PULSE MIN and MAX.
On a programming port, a read session comes first. For KST and Chaservo,
the search uses the servo's NEUTRAL, PULSE LOWER and PULSE UPPER; Hitec uses
its family's pulse model. SEARCH ONLY with SERVO PULSES at KEEP needs no
answer: without one it searches from PULSE CENTER to PULSE MIN and MAX.
[Servo procedures](Servo.md#installed-mechanical-limit) describes the
method, protections and report.

The left card, x 18 to 618 of the body:

| Part | Place | Shows |
| --- | --- | --- |
| Mode line | y 16, 10 x 20 | `SEARCH ONLY` or `SEARCH + PROGRAM`, and SERVO PULSES while the run reads the port |
| Output line | y 40, 10 x 20 | the output and meter, such as `OUTPUT GPIO 13 PROG PORT 1, CURRENT INA3221 0x41 CH2` or `OUTPUT GPIO 2 SERVO PWM, CURRENT INA3221 0x40 CH1`; `CURRENT INA3221` without a channel watching the target |
| LOW END, HIGH END | two 295 x 96px cells from y 70, 10px apart | the end the last run found first, in 32 x 44 digits with `us`; `FREE` in green; `-` before a run |
| State lines | from y 178, 24px apart, 10 x 20 | the run's title and step; else the start steps, a failure or why the hold is refused; why the mode is not offered; the verdict, its values or reason, RESTORE, the ranges or the output, the report's file; the mode's note |

The READY card's ten rows are PORT, SERVO, METER, ANGLE, RAIL, RANGE,
PROGRAMMER, the supply (PROG 5V, PD MINI or SUPPLY), PORT PWM and ARM.
PROG 5V reads `ON 5.0V` and PD MINI, with SUPPLY's SET A,
`ON 5.0V 2.00A`, and a tap on PD MINI opens SET A's keypad
([Servo: The run's current limit](Servo.md#the-runs-current-limit)).
HOLD 2s: ARM + START sets a
PD mini to 5.0V, switches PORT PWM and the supply on, reads them back,
arms and starts the run ([Servo: The run's 5.0V](Servo.md#the-runs-50v)). While the run runs the hold reads STOP RUN, and
OPTIONS is grey. Each write switches the bench to SAFE and back to
ARMED; the ARM row reads SAFE while a session holds the bench SAFE.
After the run's last command the bench switches to SAFE and the
servo's supply off. STOP,
SAFE, link loss, leaving the screen, an automatic-test abort condition or
a FAIL ends the run with every output off; after a FAIL in a session the
supply goes off once the LEAVE gave the port back. The run writes
`LIMITnnn.CSV`, a row a judged position, and the report `LIMITnnn.TXT`. The
verdict, values or endpoints and `LIMITnnn.TXT`, or `USER LOGS OFF` when
User logs is OFF, stay on the
state lines until the next run. GRAPH beside the report's line opens
`LIMITnnn.CSV` in LOGS' graph
([GRAPH on the result cards](#graph-on-the-result-cards)).

On the rbmod carrier, PROG 5V supplies a programming-port run and replaces
the PD mini for power cycling. The hold switches it on. The PD mini on the
servo rails is neither used nor monitored for that run, so switching it
does not end the run; an abort switches PROG 5V off.

![The limit run, ready](img/servo-limrun-ready.png)
![The limit run, programming](img/servo-limrun.png)
![A programmed servo](img/servo-limrun-pass.png)
![The servo's pulses outside PULSE MIN and PULSE MAX](img/servo-limrun-range.png)

### The signs of a READY row

Every READY card of SERVO and the card of a [PLANE batch](Planes.md) show a
row's state as a sign left of its label. Each sign has a shape of its own,
so a row reads without its color. A card with a red cross takes no START;
a card without one does.

| Sign | Color | State |
| --- | --- | --- |
| check | green | met |
| cross on a disc | red | missing: it refuses START, ARM or CONNECT; an output that is on says so, `ON: BELOW 4.8V` |
| arrow | green | START, ARM or CONNECT does it itself, `START SWITCHES IT ON` |
| lightning bolt | red, the value too | voltage or pulses are on through this row, and a supply reads `ON`: the supply, the pulse, ARMED |
| dash | grey | not needed: it waits on PORT, or its part is off |
| triangle | amber | have a look: it refuses nothing; a rail with `NO READING` may be live; a port a session holds, whose voltage the supply row names |

The card's first line says what comes next:

| Line | Meaning |
| --- | --- |
| `READY` | START, ARM or CONNECT takes a press |
| `1 MISSING: TAP METER` | one reason against it, and the row whose tap can mend it; with more, the first such row and the count, `2 MISSING: TAP PORT` |
| `1 MISSING: ARM` | no tap on the card mends it; a tap on the row names the reason in the alert band |
| `RUNNING` | the start's steps, the run, or a step of the session is under way |
| `ARMED`, red behind a bolt | the bench is ARMED |

RUDDER AUTO's targets have no row. Inside twice the tolerance the line
reads `1 MISSING: TAP TOLERANCE`, the box on the left card. One cause is one cross: with a
servo node that is not linked, PORT has it and the rows that follow have a
dash. PLANE's card has the signs and no first line, and its hold waits without
a cross for the dot of ONLY ONE SERVO and for a node's ACCEPT. The table of states and signs is
`shared/ui/servo_run/ready_sign.c`, the line `shared/ui/servo_run/servo_ready_line.c`.

### Programmer

![KST's and HITEC's tiles live](img/servo-hub.png)
![The tiles on the rbmod carrier](img/servo-hub-rbmod.png)
![The tiles grey: the IOmcu lacks the capability](img/servo-hub-nocap.png)
![The tiles grey: a console Hitec session holds the port](img/servo-hub-busy.png)

The hub's KST and HITEC tiles open the programmers, each on its own
screen: KST and HITEC. The screen opens the session at once over
the left card; this ends any automatic test. The KST and Chaservo
programmer's tile reads `KST AND CHASERVO SERVOS`, the Hitec programmer's
`HITEC D AND CLASSIC`.

A tile is grey, with its reason in place of its line, and a tap on it
names the reason in the alert band and opens nothing:

| Reason | When |
| --- | --- |
| `IOMCU HAS NO SERVO PWM` | the IOmcu, the RP2350 board, does not report the capability the programmer needs; with no IOmcu answering it reports none. The capability's name is the link's, the same in German |
| `PORT IN USE` | another programmer's session holds the same programming port, including a HITEC session opened by the bench console |

The panel polls the HITEC page's STATE every 500ms. A HITEC session does
not grey the HITEC tile itself: after the programmer reads the page, a
port held by another session opens with RELEASE PORT
([A port another session holds](HitecProgrammer.md#a-port-another-session-holds)).

The sessions have no CLOSE: the home tag ends a session that holds no
port and returns to the hub. Inside a programmer's keypad, list, warning
or keyboard, the home tag closes only that overlay.

KST's and HITEC's frame around the session:

| Part | Holds |
| --- | --- |
| PORT button | what the tester drives; a tap opens the PORT list, locked while the session holds the port |
| READY card, PORT | the port line; red with `NO PROG PORT` on OUTPUTS and with `PORT WITHOUT A PIN` for a port without a pin, a tap opens the PORT list; the amber triangle while the session holds the port |
| READY card, supply | PROG 5V on the rbmod carrier, PD MINI where one answers, SUPPLY otherwise. `ON AT CONNECT` behind an arrow while off; `ON` behind a bolt while on, and then a press switches it off as OUTPUT OFF does (PROG 5V not while a port holds it). KST with no supply the bench switches: `OFF, ON BY HAND` behind a triangle. Hitec D series with none: `UNCHANGED`. CLASSIC with none: red `NEEDS A PD MINI`. Red too with SUPPLY's limits against the session, `ABOVE SUPPLY LIMITS`, and under 4.8V |
| READY card, SERVO | grey `NOT CONNECTED` before CONNECT, red with a reason against CONNECT that is neither the port's nor the supply's (`STOP LATCHED`, `BENCH ARMED: DISARM`, `NO IOMCU LINK`), `IN PROGRESS` behind an arrow while a step runs, `NOT READ` behind a triangle with the port held and no servo read, the servo's model (Hitec) or type (KST, `V6?` for 20k_sel's guess) once read |
| rail line | the meter's volts and amps, under the rows |
| footer, middle | the session's WRITE n VALUES, from any tab: the same 2s hold as the session's own button, fading from green to amber; a tap shows `Hold 2s to write.` and sends nothing. While a finger is on it the session takes no press: `A finger is still on another control. Lift it first.` Grey, naming why on a tap, before CONNECT and the read, with no value changed, while a step runs, and while a page of the session or of SERVO is open |
| footer, right | OPTIONS: KST's KST EXPERT MODE page, HITEC's Hitec series and Hitec D receive; grey while the session holds the port |

A tap on a READY row that is not met names it in the alert band, for
example `SUPPLY: Switch the servo supply off and on, then use CONNECT 1s later.` A finger on a READY row or on WRITE keeps OPTIONS and the PORT
list shut, as every held press does.

![KST before CONNECT](img/servo-kst.png)
The firmware registry `shared/ui/supply/prog_registry.c` supplies the
programmers and their capability rules. Modelled protocols without an
IOmcu transport have no tile ([PROGRAM](#program) on MOTOR & ESC).

The KST and Chaservo programmer takes the tester's programming port out
of PWM (pulse-width modulation) and reads or writes settings over the
servo's signal wire. PROG PORT 1 defaults to GPIO 13, pad 17. Connecting
requires the PORT button over the output card to name PROG PORT 1, PROG PORT 2, PROG PORT 3
or PROG PORT 4. With OUTPUTS picked, CONNECT is locked and the page says
`Use the programming port to program a servo.` and
`Tap PORT and pick a PROG PORT.`

On an rbmod carrier with IOmcu protocol 4.48 or later, tap the head of
KST's SERVO tab (HITEC's PORT label) before CONNECT to choose a
programming port. The fixed pins
are J1-1 GPIO 15, J1-2 GPIO 14, J1-3 GPIO 13 and J1-4 GPIO 0
on V2; on V1 GPIO 14, 13, 0 and 15
([Carrier: V1 or V2](Carrier.md#v1-or-v2)). The list draws J1 and J2 right of its entries
([The ports beside a pin](Screens-setup.md#the-ports-beside-a-pin)). The
choice sets SERVO TESTER and requests SERVO PWM for that port and NONE
for the other three. The tester waits for readback confirmation.

While the programmer holds a port, the home tag opens LEAVE
PROGRAMMING. During transitions into or out of programming it does nothing.
Leaving SERVO preserves the held port, and the band's arm chip names it on
every screen: `SAFE PROG 2` in amber, on the rbmod carrier `SAFE J1-3`. A held session that is not shown
opens again on its own screen: from another SERVO function screen the
panel goes there. KST and HITEC have no ARM. ARM is disabled on the
other SERVO screens and on MOTOR & ESC; pressing it shows
`Cannot switch to ARMED: the servo programmer holds a port. Open it on SERVO, tap LEAVE.`
STOP remains active everywhere, CENTER and RELEASE on LIVE. COMMANDED
shows `---`, because the tester sends no pulse to the held port.

KST's SERVO tab opens with a head: the port and its GPIO,
`GPIO 13 PROG PORT 1` (`NO PROG PORT SET` in the warning colour without a
port), over the supply CONNECT sets, `PD MINI  5.0V 1000mA` with a
responding PD mini, `5V FIXED` on the carrier or `SUPPLY AS IT IS`. While the port is
held, the set points and OUTPUT ON are locked on SUPPLY and on SERVO's
other screens; OUTPUT OFF and a press on KST's or HITEC's PD MINI row while
it reads ON still work. On the rbmod carrier, the ports have
separate 5V and those supply controls remain active
([Carrier, Power](Carrier.md#power)). Leaving programming does not cycle
the servo's power. Whether a KST servo follows PWM while in programming
mode is not measured.

The programmer's layout on the 620 x 428px left card, every control 48px
tall or more and ending 8px above the card floor:

| Part | Size |
| --- | --- |
| tabs | one row at the top, 48px tall: five tabs of 120px, four of 151px on KST with KST EXPERT MODE OFF |
| rows | 48px tall at a 56px pitch, up to 5 a tab, in two columns of 295px; a wide row spans both |
| values | 150px (15 cells of the 10 x 20 face); a wide row's 260px, with its `-` and `+` keys of 56px inside it |
| SERVO tab's head | line 0: two lines of the 10 x 20 face at the left, the port and the supply; CONNECT, ABORT or LEAVE 260 x 48px at the right |
| notes and messages | from 8px under the last row down, 10 x 20 face, 60 cells a row, 20px a row; the last message on the bottom line, its last row 8px above the card floor: 6 rows under the SERVO tab |
| lists (FILES, RESTORE, MORE, a factor) | a title, then up to 7 entries 48px tall at a 56px pitch, CANCEL 150 x 48px at the foot |
| warning pages | the title in the 20 x 36 face, up to 16 rows of lines in the 10 x 20 face (fewer in a shorter area: the rows that fit 8px above the buttons), the hold button 300 x 56px, 380 x 56px on LEAVE PROGRAMMING with unwritten edits, and CANCEL, there STAY, 180 x 56px at the foot |

The tabs' labels are in the 10 x 20 face when every label fits its 95px
tab, as in English, and in the 8 x 16 face when one does not, as German
`ABSTIMMEN` does. No note, message or control lies over the footer. A
list of choices takes one column of 48px rows at a 56px pitch above
CANCEL. When more choices come than one column holds, they take two to a
row in columns of 295px, and an entry wider than a column takes a row of
its own. Notes that need more rows than there are above the message take
pages, the last row of each kept for the count; a note that does not fit
in the rows a page has left starts the next. Where the message leaves no
row for a note and the count, no note shows until it goes. Neither a note
nor the message rises over the SERVO tab's last row.

A message takes up to 5 rows and is drawn whole in the 6 rows under the
SERVO tab: in German messages 137 and 143 do, and 44 and 45 with a
5-digit count. Current limitation: a message taller than 6 rows shows its
first lines only. A long file name in a message can add a row; that case
is not measured.

[Servo programmer for KST and Chaservo servos](ServoProgrammer.md)
describes it.

#### Hitec programmer

The Hitec programmer opens from the HITEC tile with the same layout and
the same frame: five tabs (SERVO, MOTION, TRAVEL, PROTECT, INFO) of
120px, the READY card and WRITE n VALUES in the footer; 48px rows at
56px pitch; 150px values and 260px wide values; notes in 10 x 20 ending
4px above the alert band; and hold pages with a 300 x 56px hold button
and 180 x 56px CANCEL, on LEAVE PROGRAMMING with unwritten edits a
380 x 56px hold button and STAY.

It draws through the servo programmer frame with KST's SERVO tab order:
the head, which shows the port, GPIO, series, receive mode and the supply
CONNECT will set beside the 260px CONNECT button; SERVO: READ ALL beside
SERIES (D SERIES or CLASSIC, set before CONNECT), or AFTER STOP while the
port is held; FILES and MORE; RESTORE and WRITE n VALUES, 220px wide, which
writes after a 2s hold. It reads the servo and writes edited values back.
Tap a writable value to open a list of up to 7 entries, over 5 two to a
line, or the keypad. Notes flow from 8px under the rows; notes that need
more room turn over with `1/2` and a tap.

While the port is held, ARM and the supply controls follow the same rules
as the KST programmer, including the carrier's separate 5V. Pressing a
locked supply control shows
`Servo programming holds the supply: tap LEAVE there first.`
FILES takes a press while the port is held and opens `BENCH/HITEC/CONF`,
with 5 files per page, two to a line, below the save entry. A new name uses the keyboard; files for another
model or beyond a soft rule open CHECK THIS FILE.

RESTORE writes the session backup back; where the bench cannot check that
the servo is the backup's, its 2s hold confirms the unit. MORE offers FACTORY DEFAULT for
a classic servo. A port held by another HITEC session opens with RELEASE
PORT, a 2s hold that returns the port to PWM without changing the supply.
[Servo programmer for Hitec servos](HitecProgrammer.md) details the rows,
workflow and messages.

MOVE SERVO, the fifth row of a D series TRAVEL tab, moves the horn to the
position being edited while the bench stays SAFE
([MOVE SERVO on the Hitec programmer](HitecMove.md)). A tap on OFF opens its
page; HOLD 2s: MOVE switches it on. While it is on, NEUTRAL, LEFT END and
RIGHT END show 56 x 48px `-` and `+` keys around a 140px value; a key steps
8 counts on the press and repeats after 0.45s at 8Hz, at 30Hz from 2.25s.
The label of the followed row is in the accent colour. The notes show the
port and its GPIO, `POSITION 3344 (-65.1°)` with the AS5600 angle and the
supply current, the reach and the end point's note. A press on ON, a tab
change and the home tag switch it off; the button reads WAIT until
the servo has restarted.

While the loop runs, FIND STOP takes DIRECTION's row: two keys of
126 x 48px, LEFT END and RIGHT END. A tap starts the search on that side,
the key turns the warning colour, and a second tap ends it. The note says
`FIND STOP toward LEFT END: 37 counts every 2 passes from NEUTRAL, at most 40s. Tap it again to stop.`
A stop found sets that end in the draft:
`Stop at 4840. LEFT END set to 4915 in the edits.`

![The Hitec programmer, the tester holding the port](img/servo-hitec.png)
![A D485HW read](img/servo-hitec-read.png)
![A port another session holds](img/servo-hitec-other.png)
![The write hold at 1s](img/servo-hitec-write.png)
![The Hitec files on the card](img/servo-hitec-files.png)
![RESTORE of the session's backup](img/servo-hitec-restore-page.png)
![MOVE SERVO's page](img/servo-hitec-move.png)
![MOVE SERVO on, LEFT END followed](img/servo-hitec-move-on.png)
![FIND STOP searching on the left](img/servo-hitec-move-find.png)
![A stop found on the left](img/servo-hitec-move-found.png)

#### Servo programmer frame

KST and HITEC draw through one frame, `sprog` (`shared/ui/include/prog_servo/sprog.h`,
`sprog.c`, `sprog_draw.c`, `sprog_page.c`). The frame owns the layout, the
drawing, the presses, the 2s holds, the keypad, the keyboard, the lists and
the hold pages. A brand owns its model, a const table of tabs and rows, a
view fill and a `switch` on the result the frame returns. The frame calls
no brand and holds no function pointer. It uses no heap: its state,
`sprog_t`, is a member of the brand's static state. One overlay shows at a
time.

Each event, tick and draw takes three steps. The brand fills the view:
every shown row's value, fill, press kind and refusal, the head's two
lines, the notes and the bottom line. It hands the event or tick to the
frame. It acts on the result: a tap, a step, a stop, a completed hold, a
value from the keypad, a list or the keyboard, an applied or cancelled
page, a tab change.

Regions, in pixels inside the 620 x 428px left card:

| Region | Where | Holds |
| --- | --- | --- |
| Tab strip | x 8, y 8, 604 x 48px | up to 5 tabs; a tab whose show bits are off is left out and the rest close up: 4 tabs on KST with KST EXPERT MODE OFF |
| Row grid | lines at y 64 + 56 x n, n 0 to 4, rows 48px tall | the tab's rows in table order: a wide row takes a line, two narrow rows share one. Column 0 at x 10, column 1 at x 315, each 295px wide |
| Head | the SERVO tab's line 0 | the port and its GPIO over the supply CONNECT sets, at x 10; line 1 in the warning colour while no port is bound; CONNECT, ABORT or LEAVE, 260 x 48px, at the right. A tap on the text opens the PORT list where the brand offers it |
| Notes | from 8px under the last line of rows to the bottom line | the brand's notes, top-down, each in text, dim, faint, accent, warning or danger colour, 60 cells a row, 20px a row; the page count `1/2` at the right end of a page's last row; a tap turns the page |
| Bottom line | its last row ending 8px above the card floor or above the alert band, whichever is higher | the last message, else the brand's identity line of the servo read |
| Overlays | the whole card | keypad, keyboard, list, hold page |

The SERVO tab follows the order of the work, CONNECT, READ ALL, edit, WRITE:

| Line | Column 0 | Column 1 |
| --- | --- | --- |
| 0 | head: port and supply | CONNECT, ABORT or LEAVE |
| 1 | SERVO: READ ALL | the brand's slot: KST TYPE; Hitec SERIES before CONNECT, AFTER STOP while the port is held |
| 2 | FILES: CHOOSE | MORE: CHOOSE |
| 3 | RESTORE: CHOOSE | WRITE n VALUES, 220px, a 2s hold |

A brand with no row of its own leaves the slot empty. Lines 4 and down hold
the notes.

Row kinds the frame draws; the view can change a row's kind by state, as
Hitec's NEUTRAL and ends turn into steps while MOVE SERVO runs:

| Kind | Control | Press |
| --- | --- | --- |
| value | the value, 150px, 260px in a wide row; a cyan `*` before it when it differs from the servo | a tap opens the brand's editor |
| step | `-`, the value, `+` | `-` and `+` act on the press and repeat after 0.45s at 8Hz, at 30Hz from 2.25s; the value opens the editor |
| pair | two keys in the value's place: Hitec FIND STOP's LEFT END and RIGHT END | per key: tap or stop |
| button | the brand's label | tap, 2s hold, stop on the press, or off |
| show | a value that takes no press: the rows of KST's LOCKED tab | none |
| gap | a place kept empty | none |

How a control takes a press:

| Press | Acts |
| --- | --- |
| tap | on the release inside the control |
| 2s hold | on the tick after the hold completes; a touch loss before that cancels it. CONNECT that switches a supply on, WRITE n VALUES |
| stop | on the DOWN, from any contact, also while another press is held: ABORT, MOVE SERVO's stop, FIND STOP |
| off | drawn off; takes no press |

A control the brand refuses carries the reason: a press shows it in the alert
band, starts no hold and acts on nothing.

A value tab's notes are the brand's tab note, then the common hint, dim:
`Tap a value to edit it. * marks a change. WRITE n VALUES writes the changes.`

The list rule: a list holds up to 7 entries. Up to 5 take one column of
48px rows at a 56px pitch above CANCEL. More take two to a line in columns
of 295px; an entry wider than a column takes a line of its own. The entry
equal to the current value has the accent fill. A file list fills the 7
entries with `Save this servo's settings in a new file.` on a line of its
own, 5 files a page, each name with its type or model, and
`Show more files.` as the last entry.

A new brand, for example AGFRC, supplies these parts; the layout, presses,
holds, editors and pages come from the frame. The estimate is for a brand
of few rows; KST's measured figures are code lines counted by
`tools/check_sizes.py`:

| Part | Where | Estimate, lines | KST, lines |
| --- | --- | ---: | ---: |
| the protocol and the session model: connect, read, edit with limits, write with verify, backup, files | `protocols/<brand>/`, `shared/bench/` | outside `shared/ui` | outside `shared/ui` |
| the tab and row tables, the 18 page-set hooks, the state, the session for the footer and the READY card, a row in the registry | `<brand>_panel.c`, `<brand>_panel_int.h`, `include/<brand>_panel.h`, `shared/ui/supply/prog_registry.c` | 140 to 180 | 1,004 |
| the view fill: values, fills, presses, refusals, head, notes, bottom line | `<brand>_panel_draw.c` | 150 to 250 | 528 |
| the result switch | `<brand>_panel_touch.c` | 150 to 200 | 214 |
| the editors' values into the draft, files and backup glue | `<brand>_panel_edit.c` | 150 to 250 | 643 |
| texts: rows, messages, page lines | `<brand>_panel_text.c`; the strings in `shared/text/include/ui_text.def` | 300 to 500 | 552 |
| soft limits and their page lines | `<brand>_panel_warn.c` | 150 to 250 | 435 |
| LIMIT RUN and RUDDER AUTO seams, where wanted | `<brand>_panel_run.c` | about 200 | 259 |
| goldens EN and DE, a docs page, a help page, the hub tile | `tools/render_ui.py`, `docs/`, `help/` | | |

In sum 1,300 to 1,600 lines for a brand of few rows; KST takes 3,635 lines
on the frame and Hitec 4,123, with MOVE SERVO and FIND STOP.
`tools/stack_check.py` needs the brand's function in each of the 18 entries
of `PROG_CALLS`.

### Settings

The footer's OPTIONS opens the list of the screen it sits on, in
SETUP's list form ([the footer and the settings list](Screens.md#the-footer-and-the-settings-list)): 48px rows, `-`
and `+` keys where a value steps, a `>` where a tap opens a choice, the
strip with the screen's name, RESET and SAVE. A change is marked unsaved
until SAVE.

| Screen | OPTIONS opens |
| --- | --- |
| the hub | the servo profile: OUTPUT with TYPE, FRAME RATE, PULSE MIN, PULSE CENTER, PULSE MAX, TRIM, TRAVEL, REVERSE and HV SERVO; DUT with NAME, Run note and REPORT; SERVO LABEL, which opens the list with ID PREFIX, SERVO ID, NEW ID, DUT NAME and PRINT ([Servo](Servo.md#servo-label-rows)) |
| LIVE | the servo profile, the hub's list; ANGLE with ENC CENTER under it |
| SWEEP | CURVE, SPEED, Range and Dwell time |
| TEST | VOLTAGE STEPS: Step 4.8V, Step 6.0V, HV SERVO, Step 7.4V, Step 8.4V; BROWN-OUT: Brown-out, Brown-out minimum voltage, Brown-out step; PASS/FAIL LIMITS: Stall threshold, Idle current max, Holding current max, Travel time max; LENGTH AND TIMING: Length by, Test time, Movements, Dwell time, Settling time; RANGE: Range, OUTPUT; DUT: DUT name, Run note, Report; SERVO LABEL as the hub's |
| LIMIT RUN | MODE, SERVO, Hitec D receive (with SERVO at HITEC D SERIES), SERVO PULSES, CURRENT, Wait before PWM, DUT name, Run note, User logs and SERVO LABEL; a run programs at 5.0V ([Servo](Servo.md#the-runs-50v)). CURRENT is SUPPLY's SET A, `SET A 2.00A`, a tap its keypad; `--` and locked without a PD mini ([Servo](Servo.md#the-runs-current-limit)) |
| RUDDER | LENGTH, ENC CENTER and ANGLE SOURCE |
| RUDDER AUTO | the targets, MARGIN, TOLERANCE, SERVO, Hitec D receive (with SERVO at HITEC D SERIES), SERVO PULSES, ANGLE SOURCE, CURRENT, Wait before PWM, DUT name, Run note, User logs and SERVO LABEL; CURRENT as LIMIT RUN's |
| KST | KST EXPERT MODE, one level down |
| HITEC | SERIES and RECEIVE |

With PORT at OUTPUTS and an S.BUS output bound, LIVE's and SWEEP's lists end
with S.BUS servo, S.BUS scale, S.BUS CH17 and S.BUS CH18.

Range and Dwell time are one setting each on SWEEP and TEST, DUT name, Run
note and Report the hub's, User logs SETUP > SD CARD's: a change on one list is
what every other list, card and run reads.

The profile opens from a function screen too, in its OPTIONS list's
place: a tap on the type pill of LIVE, SWEEP and RUDDER opens it with TYPE
in view, a tap on the RANGE row of LIMIT RUN's and RUDDER AUTO's READY
cards and on TEST's OUTPUT row with PULSE MIN in view. Its strip names
SERVO. It follows a function's list: it opens on a SAFE bench only and
closes as the bench goes live, with the keypad, choice list or warning a
row opened over it; nothing typed, picked or held there is taken, and an
OK, a pick or a completed hold in the frame the bench goes live is
refused with `OPTIONS open on a SAFE bench only. Switch to SAFE first.`
The home tag closes it and the function screen shows again.

A function's list opens on a SAFE bench only, with no sweep and no run;
a bench that goes live under it closes it, and KST's page of rows too. The run card's own OPTIONS follows the same rule and is
grey while it refuses. The hub's list opens at any time: the hub drives
nothing. No list opens while a programmer session holds its port
(`SERVO PROGRAMMING HOLDS THE PORT: LEAVE IT FIRST`), or while a finger is still
on another control of the screen: a hold, a tap's button, the dial,
SPEED or the session (`A finger is still on another control. Lift it
first.`). The PORT list follows the second rule as well, for its open and
for its pick. The profile is for the session: STANDARD
PWM at 50Hz at every restart. A tap on TYPE or FRAME RATE opens the
choice over the left part of the list; a type or a rate that can destroy
a servo not made for it goes into force only after its warning is held
for 2s. A tap on a pulse, TRIM or TRAVEL opens the keypad there.

OUTPUT's heading line says whether the frame rate reached the pins, in
the warning colour when it did not (below).
A tap on ANGLE SOURCE closes the list and opens the ANGLE SOURCE list
([Servo](Servo.md#angle-source)).

KST's EXPERT MODE page has a layout of its own: its label over a
48px value at y 64, 193px wide, a note under it, and the save status under the
page's name. CLOSE at the upper right or the home tag returns
to the card.

The automatic test's list has 23 rows under six headings. Each heading's
line names what its rows give: VOLTAGE STEPS the steps a run takes, or
`NO STEP CHOSEN` in the warning colour; BROWN-OUT the walk on the supply
in force, `From 5.00V down in 0.20V steps to 3.30V, 10 voltages`;
PASS/FAIL LIMITS a Stall threshold no reading can pass, in the warning colour;
RANGE the run's ends, `1100-1900us`, in the warning colour while they are
not either side of PULSE CENTER. OUTPUT under RANGE reads the profile as
the type pill does, `STANDARD PWM  50Hz  1000-2000`; a tap opens the
profile.
Step 7.4V and Step 8.4V take no press with HV SERVO off, Test time none
while Length by is MOVES, Movements none while it is TIME; each names why
in place of its help line, `With HV SERVO on only`. RESET TEST puts every row to its default
and HV SERVO off. The list opens on a SAFE bench only and closes as the
bench arms or a run starts.

![The automatic test's list at BROWN-OUT and PASS/FAIL LIMITS](img/servo-brownout.png)

Choice lists have two columns of five 48px entries at 56px pitch. Warnings
use 12 x 24px letters, 49 characters per line, with 56px high HOLD 2s TO
APPLY and CANCEL buttons ending 8px above the card floor.

![The hub's list, the servo profile](img/servo-settings.png)
![SWEEP's list](img/servo-sweep-page.png)

| Where | Setting | What it does |
| --- | --- | --- |
| the hub's list | TYPE | the servo profile: STANDARD PWM, NARROW 760, WIDE, HELI CYCLIC or HELI TAIL 760 |
| the hub's list | FRAME RATE | how often a pulse is sent; the type's list, or CUSTOM on the keypad |
| the hub's list | PULSE MIN, PULSE CENTER, PULSE MAX | the pulse widths the travel maps onto, 400 to 2500us: -90° is MIN, 0 is CENTER, +90° is MAX, and RELEASE rests at CENTER. An end lies no further from CENTER than CENTER lies from 400us or 2500us |
| the hub's list | TRIM | added to the center, 5us a step, up to 200us either way; `-` and `+` step it, a tap on the value opens the signed keypad |
| the hub's list | TRAVEL | how far the horn may go each way, 10 to 90° |
| the hub's list | REVERSE | the direction the horn's angle maps onto the pulse |
| SWEEP's list | CURVE, SPEED, Range | the movement of SWEEP: square, sine or triangle, 0.05 to 5Hz, 10 to 100% of the travel. The automatic test moves in steps between the ends Range gives |
| TEST's list, VOLTAGE STEPS | Step 4.8V, Step 6.0V, Step 7.4V, Step 8.4V | the supply steps; 7.4V and 8.4V take a press only with HV SERVO on |
| TEST's list, VOLTAGE STEPS | HV SERVO | adds the 7.4V and 8.4V steps, off by default and at every restart; a run with them starts only through HV SERVOS ONLY |
| TEST's list, BROWN-OUT | Brown-out, Brown-out minimum voltage, Brown-out step | the walk from 5.0V down, on or off; its floor, 2.0 to 4.8V, 3.0V by default; its step, 0.1 to 1.0V, 0.2V by default. The heading's line names the walk on the supply in force and how many voltages it asks for |
| TEST's list, PASS/FAIL LIMITS | Stall threshold | above this current the servo counts as stalled |
| TEST's list, PASS/FAIL LIMITS | Idle current max, Holding current max, Travel time max | pass/fail limits; 0 is not checked |
| TEST's list, LENGTH AND TIMING | Length by, Test time, Movements | how long each supply step runs: a time, or a number of movements; Test time takes a press only at TIME, Movements only at MOVES |
| TEST's list, LENGTH AND TIMING | Dwell time, Settling time | held at each end, by the test and by SWEEP; waited after a supply step before measuring |
| LIMIT RUN > OPTIONS | MODE | SEARCH ONLY or SEARCH + PROGRAM; locked on the bench's outputs with `On a PROG PORT only: choose one with PORT`. For the session |
| LIMIT RUN > OPTIONS | SERVO | KST/CHASERVO, HITEC D SERIES or HITEC CLASSIC; the programmer the run's sessions go to. The limit run's own stored setting, the same as the READY card's SERVO row |
| LIMIT RUN > OPTIONS | SERVO PULSES | KEEP or 1000-2000; locked while PORT is not on a PROG PORT or SERVO is on a HITEC entry. 1000-2000 writes the servo's PULSE LOWER and PULSE UPPER to 1000.0 and 2000.0us in the run's read session, before the search. KEEP by default; for the session |
| the hub's list | NAME | the device under test, up to 23 characters, for the report |
| the hub's list | Run note | the run's condition, up to 23 characters, `greased` or `200g on the horn`: written into the `info` column of every run's file until it is changed ([Logs](#logs)); empty by default |
| the hub's list | REPORT | a text report beside each test's log |
| LIVE's and RUDDER's lists | ENC CENTER | a tap takes the live count as the center, with the servo at its neutral, and sets nothing without a reading from the current link (none after a link loss until a new one arrives) or while the sensor reports no magnet; the row shows the stored count, 0 to 4095, and is dimmed while AS5600 is off. The same setting as SETUP, SENSORS, AS5600 center |
| KST > OPTIONS | KST EXPERT MODE | whether the [KST and Chaservo programmer](ServoProgrammer.md#expert-mode) shows DEAD BAND, BOOST, STRETCH, RELEASE PAIRING and the LOCKED tab; OFF by default, ON after a 2s hold (a shorter press shows the hint on the band), OFF with a tap. Kept across restarts |

TRIM is the only keypad accepting a sign. Its `+/-` key, between the
point and OK, adds or removes a leading minus before or after digits are
entered. OK accepts -200 to +200us and rounds to the nearest 5us step:
13 becomes 15, -12 becomes -10 and -0 becomes 0. Entering -201 keeps the
keypad open and shows the range in the warning colour. A sign without
digits counts as empty input. Other keypads have no `+/-` key and retain
their usual key positions.

![TRIM's keypad, -25us typed](img/servo-trim-keypad.png)

AS5600, the output encoder, is switched on and off on SETUP > SENSORS
alone ([the output encoder](Screens-setup.md#sensors-the-output-encoder)). It adds the
horn's angle to the MEASURED row and to a run's CSV and report
([Servo](Servo.md#the-output-encoder)). ENC CENTER on LIVE's and RUDDER's
lists, and LIVE's ZERO row, take the live count as the center, with the
servo at its neutral; without a reading the list row's line says `No
AS5600 reading: set it up on SENSORS`.

![RUDDER's list with the output encoder on](img/servo-encoder.png)

SUPPLY's voltage and current caps limit both set points and test steps.
They appear on a 600 x 48px button under TEST's card:
`CAPS 21.00V 5.00A: OPEN SUPPLY` (German
`GRENZEN 21.00V 5.00A: SUPPLY ÖFFNEN`). Tap it to open SUPPLY's settings
list at its top, where the caps are set; with the supply's output on the
list stays closed and the band says why. The first home tag closes the
list, the next returns to TEST. Leaving SERVO switches to SAFE, ends a
sweep or test and turns off a supply switched on by SERVO, so the button
shares the PORT button's lock: ARMED, a sweep, a run or a programmer
holding the port.

![PORT's list](img/servo-port.png)
![PORT's list on the carrier, J1 and J2 beside it](img/servo-port-rbmod.png)

The PORT button, x 636 to 1016 and y 8 to 56 over the output card, names
the pins driven and their protocol. A tap opens the list of the SERVO PWM
pins (`OUTPUTS` until they are read) and PROG
PORT 1 to PROG PORT 4 over the left card; a pick sets SERVO TESTER, the
TARGET setting saved in NVS (non-volatile storage), as OUTPUTS' SERVO
TESTER rows set it, and asks for a save. A programming port with a pin is named with
it, `GPIO 13 PROG PORT 1`. On the rbmod carrier the entries are
`J2 SERVO OUTPUTS` and `J1-1 PROG PORT` to `J1-4 PROG PORT`
([Port names](#port-names)), and a port the carrier refuses shows its refusal
line and takes no pick. The entries take the left column there, and J1
and J2 stand in the right
([The ports beside a pin](Screens-setup.md#the-ports-beside-a-pin)). Off the carrier, with the binding read and no
output bound as SERVO PWM, the first entry reads `OUTPUTS: NO PIN, OPEN
OUTPUTS` (German `OUTPUTS: KEIN PIN, OUTPUTS ÖFFNEN`): a pick sets OUTPUTS
as the target and opens OUTPUTS on the SERVO PWM protocol, where its pins
are bound. Leaving switches the bench to SAFE as any way out does. The
home tag there returns to the SERVO screen the list was opened on: LIVE,
SWEEP, TEST, LIMIT RUN, RUDDER or RUDDER AUTO. The button follows the actual target even while a
TARGET write is pending or a requested programming port has no pin.

The PORT button is dimmed and locked while ARMED or ARM is asked, during
a running or paused sweep, automatic test or limit run, and while a
programmer holds the port; a tap names the lock in the alert band and
opens nothing. Its target remains visible. The output card stays in view
beside pages, keypads and the programmer, so the button keeps naming the
pin while they cover the left card. The footer's port line repeats it on
every SERVO screen.

![PORT's list with the servo node's ports](img/servo-port-node.png)

While SERVO NODE is ON in SETUP > WIRELESS, the list adds the servo
node's ports `NODE S1` to `NODE S9` (German `MODUL S1` to `MODUL S9`) as
3 x 3 keys of 93 x 48px right of the local entries, which then take the
left half of the list. A pick takes a node port only from a node whose
last frame is younger than 500ms and whose IOmcu is board 4 (the servo
node(9x)). It sets SERVO TESTER to NODE S1 to NODE S9, values 5 to 13 of
the setting. Any other node port key is grey, its name in the warning
colour, and a tap names the reason in the alert band:
`NODE S3: NO SERVO NODE LINKED. SWITCH IT ON, OR BIND ONE UNDER WIRELESS` or
`NODE S3: ONLY ON A SERVO NODE(9x), THIS NODE IS BOARD 3. TAKE A PROG PORT`. A
board 3 node keeps the SERVO NODE screen and SETUP > WIRELESS.

A node target stays the target whatever the node does. While ARM is
refused on it, the PORT button and the footer read `NODE S3` in the
warning colour, and the reason shows in the alert band and on the READY
card. With the node linked on board 4, LIVE, SWEEP and RUDDER drive the
port once it takes commands
([Servo](Servo.md#live-sweep-and-rudder-on-a-node-port)), and so do
LIMIT RUN and RUDDER AUTO; TEST's hold starts SERVO NODE > TEST on the
port ([Servo](Servo.md#test-limit-run-and-rudder-auto-on-a-node-port)).
KST and HITEC run their sessions on the node port and have no ARM. A node
target never falls back to the local outputs. A panel without node ports reads a
stored NODE S1 to NODE S9 as OUTPUTS.

#### Port names

Every screen, list, footer, READY card and alert names a port by the place its
plug goes into, then by what the port does:

| Board | Servo outputs | Programming port | Its pulse off |
| --- | --- | --- | --- |
| rbmod carrier V1 and V2 | `J2-1,2,4 SERVO PWM` | `J1-1 PROG PORT` | `J1-1 PROG PORT PWM OFF` |
| rbmod carrier, version not known | `J2-1,2,4 SERVO PWM` | `GPIO 15 PROG PORT 4` | `GPIO 15 PORT 4 PWM OFF` |
| a module, its pins chosen | `GPIO 2 GPIO 4 SERVO PWM` | `GPIO 13 PROG PORT 1` | `GPIO 13 PORT 1 PWM OFF` |
| a module, the pin not known | `OUTPUTS` | `PROG PORT 1` | `PROG PORT 1 PWM OFF` |

`J1-1` is position 1 of the connector the board prints as J1. Seen from the
front of the closed case the positions count 1 to 4 from left to right, and every
list offers them in that order. The GPIO behind a position follows the version
chosen on LAYOUT ([Carrier: V1 or V2](Carrier.md#v1-or-v2)). A line of text takes the
place alone, `J1-1`, on a module `PORT 1`. A READY card's 20 characters take
`J1-1 PWM OFF` and `PROG PORT 1 PWM OFF`. The GPIO stands in the drawings of J1
and J2, on LAYOUT and on OUTPUTS.

The version is known once the panel has read it from an IOmcu of link protocol
4.61 or later. Without it, before the first read and with an older IOmcu, the
position of a port of J1 is not certain: the panel names the port by the GPIO
its wire is on, `GPIO 15 PROG PORT 4`, in a line of text `GPIO 15`. The names of
J2 stay, because both versions have the same J2. The drawings on SERVO, KST,
HITEC and OUTPUTS then light no position of J1, name none of its GPIOs and no
order of S, + and -, and say `VERSION NOT READ: SEE LAYOUT`. When the version is
read, the names on the open screen change, and an open PORT list closes.

The version stays known while the link is lost, so no name changes under a
person with the plug in hand. It is unknown again when a link comes up on another
board, on an IOmcu older than link protocol 4.61, or without the version read.

A KST, HITEC, ESC or YGE session on a servo node names the node's port,
`NODE S3`, in every line. The record of an interrupted HITEC write holds the
GPIO alone, without saying whether it is the bench's or a node's, so its lines
name `GPIO 13`; a KST record without its node line does the same. On the carrier a
GPIO other than 0, 13, 14 and 15 is no programming port of the bench: the line
reads `GPIO 18 of the servo node`.

A "watches" row of SENSORS names the same places on the carrier, `J1-4` or `J2-1`,
and its keys step through them in order: J2-1 to J2-4, then J1-1 to J1-4. OUT n stands
there for an output channel no bound pin of J2 carries.

The settings, the plane files, the IOmcu's flash and the link hold a number instead:
port n is J1-(5 - n), output n J2-(5 - n)
([Carrier: Connectors J1 and J2](Carrier.md#connectors-j1-and-j2)). The report of a LIMIT RUN and of
RUDDER AUTO writes the GPIO beside the port, `J1-4 PROG PORT, GPIO 0`.

A panel whose settings come from an image that counted from the right says once in the
band `J1 and J2 now count 1 to 4 from the left. No setting changed.` It asks for no
answer, and a new panel does not show it.

A node port
reads `NODE S3` (German `MODUL S3`, 8 characters at most) on the PORT
button, in the footer, in the list and in the alert band, and
`SERVO NODE S3 GPIO 18` (German `SERVO MODUL S3 GPIO 18`, 22 characters
at most) where its full name shows, with the GPIO from the node board's
catalogue. `NODE` never starts a local pin's name. A line of both lists
the local pins first, then the node ports, then `+N` for those that do
not fit its 25 characters: `GPIO 2 NODE S3`.

SERVO TESTER selects OUTPUTS or PORT 1, PORT 2, PORT 3 or PORT 4. With OUTPUTS,
the PORT button names the GPIOs assigned to SERVO PWM in the active binding:
`GPIO 4 SERVO PWM` or `GPIO 2 GPIO 4 SERVO PWM`. It fills the 25-character
value field and counts remaining pins as `+N`: 8 pins from GPIO 40 give
`GPIO 40 +7 SERVO PWM`. The value uses the warning colour when
no pin is assigned (`NO SERVO PWM PIN`) or no binding has been read
(`PINS NOT READ`).

With a programming-port target, it shows the port number and GPIO reported
by the IOmcu, such as `GPIO 13 PROG PORT 1`, in plain text. Tester
commands then leave standard SERVO PWM outputs untouched; while ARMED,
those outputs hold their rest pulses at the midpoint of their endpoints.

A port without a usable pin shows only `PROG PORT 1`; the READY card has the
reason in red. This includes no pin, a pin refused at startup, FUNCTION NONE or
a port absent from the IOmcu. The IOmcu then keeps standard outputs as its
target, but the tester sends them only release. SWEEP stays dimmed until
the port has a SERVO PWM pin or SERVO TESTER selects standard outputs. With PORT
PWM off, the port sends no pulse, and the PORT button reads `GPIO 13 PORT 1 PWM OFF`
(22 characters with a two-digit pin) or `PROG PORT 1 PWM OFF`.

Two warning states name no target and send no tester commands: `NO LINK`
when no IOmcu answers, and `UNKNOWN` when the programming-port page has
not been read since link-up, a write was not acknowledged or a read went
unanswered. While a programmer holds the port, the PORT button continues naming
the IOmcu's target, whether port or outputs. The programmer controls the
port and the tester sends nothing.

The page is read every 500ms. An IOmcu before protocol 4.13 lacks it and
uses standard outputs. The PORT button follows the IOmcu's confirmed state, not
the requested setting. A SERVO TESTER change waits for an idle bench and
appears after the IOmcu accepts it. The IOmcu starts with standard outputs
and reverts to them if a programming session leaves its port without a
pin. While SAFE, the panel restores the configured port within one page
read, 500ms, without waiting for ARM.

![The PORT button with PROG PORT](img/servo-target.png)

| Type | Center | Travel | Frame rates |
| --- | --- | --- | --- |
| STANDARD PWM | 1500us | 1000-2000us | 50, 60, 100, 150, 200, 250, 300, 333Hz |
| NARROW 760 | 760us | 660-860us | as STANDARD PWM |
| WIDE | 1500us | 800-2200us | as STANDARD PWM, up to 312Hz |
| HELI CYCLIC | 1520us | 820-2220us | 50, 120, 200, 333Hz |
| HELI TAIL 760 | 760us | 410-1110us | 200, 333, 560Hz |

Every pulse needs a pause before the next frame. STANDARD PWM, NARROW 760
and WIDE require at least 1ms, making their maximum rate
`1 / (longest pulse + 1ms)`: 333Hz with a 2000us pulse. Heli profiles use
Rotorflight's rates for digital cyclic and narrow-band tail servos, with
at least 0.5ms between pulses.

Rates that leave no required pause are refused, as is a PULSE MAX too
long for the active rate. The pause follows the longest pulse the IOmcu
can produce: the top of the command's range. This is PULSE MAX, or beyond
it when CENTER lies closer to MAX than MIN, by the difference between
CENTER-to-MIN and CENTER-to-MAX. A CENTER setting that pushes this top beyond the
required pause is also refused.

**A heli type, or any frame rate above 60Hz, can destroy a servo that is not
made for it.** Choosing one opens a warning in the danger colour that names
what is chosen and what it does to a servo not made for it; it is applied only
after HOLD 2s TO APPLY has been held. CANCEL, a finger that slides off,
a touch loss and leaving the screen apply nothing. The type and frame rate in
force keep a red outline and the warning sign on the right card, and every restart goes back to STANDARD PWM
at 50Hz: a servo plugged in after a restart never meets a rate meant for
another one.

![The warning](img/servo-warning.png)

**The frame rate reaches the pins** through the IOmcu's SERVO page
(protocol 4.1), applying to TARGET. For OUTPUTS it applies to every PWM
output whose first channel is a surface; PPM and S.BUS keep their own frames. For
PROG PORT it applies to that port's pin, with each slot retaining its own
rate (protocol 4.19). Other programming ports run at 50Hz.

A port sharing its PWM slice with another programming port can run only
at 50Hz. The RP2350 gives both pins in a slice one divider and wrap, so
faster rates are refused. Changing TARGET resets the rate to 0, meaning
each output uses its own rate. The screen resends its rate with the next
position and every held position. Changing profile while ARMED at rest
resends the rest position with that rate; a profile changed during a
pending ARM is the one used for that ARM.

A faster rate is sent only after all pulse widths have arrived. Any other
rate is sent first, and wider pulses wait until it arrives. This prevents
a fast rate from being combined with a slower profile's wider pulses.
OUTPUT reports the result:

| Note | Meaning |
| --- | --- |
| In force | the rate runs on the target the IOmcu holds, named from its PROG page: `Active: OUTPUTS run at 330Hz.` (`J2 SERVO OUTPUTS` on the carrier) or `Active: GPIO 13 PROG PORT 1 runs at 330Hz.`, the port numbered as TARGET names it: PORT 1, PORT 2, PORT 3 or PORT 4. The note is in the warning colour while that target differs from the TARGET chosen (second line `The PORT chosen is not active.`; PROG PORT with no pin bound to the port leaves OUTPUTS the target), while the port target has no pin, while PORT PWM is OFF (`No pulses: switch PORT PWM ON.`; on the rbmod carrier with PORT PWM ON and PROG 5V off `PROG 5V OFF: ARM SWITCHES IT ON`, as OUTPUT's heading) and while the target is not known. Against an IOmcu before protocol 4.19 the note reads "every PWM surface runs at": such an IOmcu runs every PWM surface at the rate, whatever the TARGET. With no link both read `Rate unknown, no IOmcu answers: check the CAN cable.` in the warning colour: an IOmcu restarted while the link is down runs every pin at its own rate again. With a servo node port chosen it reads `Active: NODE S1 runs at 50Hz.` and `The node sets the rate, not FRAME RATE.`, or `NODE S1: its rate is not known.` while the node's pages hold no output on the port's pin |
| The rate goes with the next position | not written yet |
| REFUSED | a pulse of the target (a surface, or the programming port while its pulse is on) is longer than the frame at that rate, or a target pin shares a PWM slice with an output at another rate; the pins keep the rate they had |
| This IOmcu takes no frame rate | protocol 4.0: every PWM output runs at its binding's 50Hz |

An IOmcu restart or a binding written on OUTPUTS resets each slot to its
own rate, 50Hz for a servo. The screen resends its rate with the next
position using the active binding. A binding write waits if the rate
reset is unanswered (`NO LINK` on OUTPUTS) or refused (`REFUSED`).

ARM is blocked on every screen while TARGET's rate is unknown:
`Servo frame rate unknown. Hold ARM again.` An ARM requested while the
link was down reaches the IOmcu only after the reset succeeds.

OUTPUT settings, HV SERVO, and LIMIT RUN's MODE and SERVO PULSES last for
the session.
SWEEP, automatic-test and DUT settings, plus TARGET, are saved in NVS. A
change on an OPTIONS list is marked unsaved until the strip's SAVE. A PORT
pick requests a write at once; it runs
on the first idle frame ([Keeping the values](Screens-setup.md#keeping-the-values)).
KST's EXPERT MODE page shows `SAVED`, `SAVE PENDING`, `NOT SAVED` or
`SETUP CHANGES NOT SAVED` under its name.

![TEST's card](img/servo-test.png)
![The automatic test's list](img/servo-test-settings.png)
![The limit run's settings](img/servo-limits.png)
![The name](img/servo-name.png)

Current limitations:

- Until the screen sends a position, the pins run at the rate the SERVO page
  holds, which after a restart or a new binding is 50Hz.
- On the panel's supply model the automatic test's currents are the model's load, not the servo's: a run there
  measures the model. [What is not measured](Servo.md#what-is-not-measured).
- The supply on the right card is SUPPLY's: the PD mini when SUPPLY's PD mini settings enables
  it, the panel's model otherwise, whose voltage, current and power are
  simulated, not measured.

## Supply

![SUPPLY with 5 numbers: voltage, current limit, output, readings, OPTIONS](img/menu-supply.png)

SUPPLY is the adjustable supply unit of the RCbench. You set the voltage and the
highest current and see the real values.

**The first time here?** [Set a voltage and feed a device](FirstSupply.md)
shows every step with pictures.

**What you need:** a device whose supply voltage you know. It goes to the XT60
socket. There you get 1V to about 14V and 3A at most. The socket is an output only:
never plug a battery in there.

**Prepare once:** open SUPPLY, then OPTIONS. Under PD MINI set the row PD mini to ON
and tap SAVE. Tap SUPPLY at the top left.

**How to switch a device on:**

1. Unplug servos and ESCs from the servo port (J2). It gets the same voltage.
2. Tap the number at VOLTAGE, enter the voltage and tap OK.
3. At CURRENT LIMIT set how much current may flow at most.
4. Plug the device in. There is no voltage yet.
5. Hold OUTPUT ON for 2 seconds.
6. To switch it off, tap OUTPUT OFF.

**What you can do here:**

- **PLOT:** voltage, current and power of the last 30 seconds.
- **TABLE:** set and measured values side by side.
- **MODE:** reads CV while your voltage is there. At CC the device wants more current
  than you allow, and the voltage drops.
- **RESET PEAKS:** clear the highest values kept.
- **OPTIONS:** set limits that nobody exceeds by mistake.

When you leave the page, the output goes off. For a servo use
[SERVO](FirstServo.md#example-move-a-servo): there ARM (switch on)
switches the voltage on too. Above 6.0V SERVO asks first.

**Extra:** PROG 5V ON switches the fixed 5V of the programming port (J1) on by hand.
When you set up a servo, the RCbench does that itself.

### SUPPLY in detail

![Supply](img/supply.png)

SUPPLY sets, switches and records the PD mini programmable supply, a
USB-PD (USB Power Delivery) trigger controlled over UART (universal
asynchronous receiver-transmitter). The IOmcu uses a PIO (programmable
input/output) UART on two pins, controlled through the SUPPLY link page
(protocol 4.3). The panel writes the page and reads it every 100ms.

When the PD mini is enabled in the settings list, the header names the module
and its IOmcu UART pins, for example `PD MINI TX GPIO 19 RX GPIO 18`, from
the PD mini TX and PD mini RX settings. An unset pin or both signals on
one GPIO gives `PD MINI NO PINS`. With the module disabled, the panel uses
its supply model. The header reads `SIMULATED: SWITCH ON IN PD MINI` and
the menu tile is marked SIMULATED.

![SUPPLY with the PD mini disabled: the panel's model](img/supply-model.png)

The footer reads `[SUPPLY] [OUTPUT ON / OFF] [OPTIONS]`
([The footer and the settings list](Screens.md#the-footer-and-the-settings-list)).
The line under SUPPLY names the source: `PD MINI TX GPIO 19 RX GPIO 18`,
`PD MINI NO PINS` or `SIMULATED`, in the warning colour with no pins or
while the PD mini does not answer. OPTIONS opens the 9 supply settings and
the PD mini's wiring as one list ([Supply settings](#supply-settings)).
The menu tile opens the screen with the list closed.

The header row, body y 8 to 48 from x 18, shows the module, pins and
ONLINE or NOT ANSWERING in 10 x 20. At its right end, 8 x 16 text gives
the permitted set-point range, such as `3.3-8.4V  0.50-5.00A`; the list
repeats it beside its OUTPUT LIMITS heading. The header stays visible
beneath the keypad or confirmation dialog.

The 380px right-hand rail holds four 64px reading cards (VOLT, CURR, PWR,
MODE), then CONTROL with the run totals in mAh and Wh on its title line
and RESET PEAKS (264 x 48px), with GRAPH (84 x 48px) right of it once a
SUPPL log has closed since power-on
([GRAPH on the result cards](#graph-on-the-result-cards)). OUTPUT ON / OFF is the footer's middle slot, body
y 444 to 492, x 348 to 676, where MOTOR & ESC places ARM. Both columns end
at body y 436.

The layout is the one MOTOR & ESC uses. The left column holds the
output card, PLOT | TABLE under its title and a 78px plot, and SET POINTS
under it. Each
set point is a row: its label, then the `-0.1` key (72 x 48px), the track
(312 x 48px), the `+0.1` key and the value in a 120 x 48px box. The plot
shows voltage, current and power over the last 30s. The rail shows the readings, the run's lowest
voltage and its highest current and power. MODE says which set point the
supply holds: CV (constant voltage) at the set voltage, or CC (constant
current) at the current limit. CC is drawn in the warning colour: a supply in
CC is not giving the load the voltage it was set to.

A set point is shown beside its reading. VOLT and CURR carry it in brackets
after the label, and the plot draws it as a dashed line in the reading's
colour, on the reading's scale. TABLE lists both. The bracketed value is the
set point the supply reports holding; while it does not answer, the one the
screen holds.

| Set point | Model | PD mini | Buttons |
| --- | --- | --- | --- |
| VOLTAGE | 3.3 to 21V, 20mV steps | 1 to 20V, 10mV steps | 0.1V |
| CURRENT LIMIT | 0.5 to 5A, 50mA steps | 0.05 to 3A, 10mA steps | 0.1A |

The model uses the widest USB-PD PPS (Programmable Power Supply) profile,
3.3 to 21V at up to 5A. The PD mini's ranges come from the vendor's page
and have not been measured. As a buck converter it cannot exceed its
input, so its voltage cap also stays 0.7V below the reported input voltage.
A 5V input therefore allows at most 4.3V.

Below 1.7V input, the cap stays at the 1V minimum shown on the screen.
Below 1.5V input, the output stays off. Until an input reading arrives,
the cap is 20V. A set point above input voltage puts the module in ERR
until power is cycled; its required margin has not been measured.

The cap is 0.2V above the output cut-off line (below), allowing input
voltage to fall 0.2V under load before a set point at the cap causes a
cut-off. OPTIONS caps further narrow both ranges. Sliders follow the
active supply; tap a track to set the value under the finger.

**Tap VOLT, CURR or a set-point value box to open the keypad.** It covers
the left column under the header, 620 x 380px, with 145 x 76px keys. The title row
shows the permitted range; the current value appears faint until the
first digit is entered. OK accepts an in-range value rounded to the
supply's step. An out-of-range value is refused and highlights the range
in the warning colour. Empty OK or CANCEL keeps the previous set point.

![The keypad](img/supply-keypad.png)

**Changing a live output asks for confirmation.** With the output on, a
new set point from a slider, step button or keypad opens a dialog naming
the change. APPLY sends it to the supply. CANCEL discards it and restores
the slider. A drag asks once, on release; the supply keeps its previous
set point until then. If the drag ends without the finger lifting, such
as a second finger tapping the home tag or a lost touch, no dialog opens
and the slider returns. With the output off, no confirmation is requested.

STOP closes the dialog unanswered. APPLY in the same frame as STOP
(about 50ms) applies nothing. OPTIONS can disable confirmation separately
for the slider and keypad.

![The question](img/supply-confirm.png)

**OUTPUT ON requires a 2s hold**, using ARM's gesture and colour fade. It
is grey and takes no hold while the header reads `NOT ANSWERING`: a tap
says `The PD mini does not answer. Check its pins in OPTIONS and its
wires.`
OUTPUT OFF acts on the press: a finger that slides off the button or a
touch that is lost has switched off. STOP switches the output off from every screen.
Other bench stops also switch it off: an unresponsive touch controller,
lost touch events during ON before a full frame has seen the output on,
an IOmcu that refuses to remain ARMED, an unresponsive supply or a trip.
The output stays off until explicitly switched on again.

Leaving SUPPLY turns off an output it switched on, including a pending ON.
SERVO, ESC STICK and RECEIVER apply the same rule to their outputs. The exception
is SERVO with a programmer holding its port: the output remains on until
the port is released (see SERVO). Power a servo from SERVO and an ESC from
ESC STICK. MOTOR & ESC does not switch a supply; its ESC runs use a
separate power source.

Leaving SUPPLY does not change an output switched on by another screen. An
output that is on without a screen that switched it on, as after a restart
of the panel alone, goes off as SUPPLY, SERVO, MOTOR & ESC (ESC STICK) or RECEIVER is
left, and the band says so; it stays while a programming port holds it, a
run is under way or PASS-THROUGH is on. PROG 5V on a board that switches it
does the same as SUPPLY, SERVO or RECEIVER is left.
Keypads, confirmation dialogs and the settings list do not count as
leaving. LINK LOST, which has no STOP, cannot open while
the output is on.

**The home tag moves up one level.** Closing an overlay preserves the
output; returning to the menu applies the switch-off rule:

| From | The home tag leads to |
| --- | --- |
| the question | what is under it; the change is dropped, as CANCEL drops it |
| a keypad | what is under it, LIVE or the settings list; the value is not changed |
| the settings list | LIVE, through the leave warning while a change is unwritten |
| LIVE | the menu; an output SUPPLY switched on goes off |

**With the PD mini**, OFF has priority over other pending writes to the
SUPPLY page. The IOmcu also switches the output off if the panel heartbeat
stops. With the PD mini enabled, NOT ANSWERING means no IOmcu with protocol
4.3 answers or the page readings are older than 1500ms. An active output
is then switched off.

If the page answers but the module's SAMPLES counter stops advancing, the
header remains ONLINE. This can happen when display reads fail while
other reads succeed. After 1500ms without a new reading, voltage, current
and power show dashes; trips, peaks and totals use no reading. After
3000ms (`SUPPLY_LINK_BLIND_MS`), an active output is switched off with
`No values from the supply, its output is off. Check its wires, then switch it on.`

The driver prioritises overdue readings during frequent set-point changes,
for example a slider drag with Confirm slider OFF producing a value
about every 50ms. A reading 400ms overdue (`PDMINI_POLL_LATE_MS`) precedes
the next set-point write. Such reads are scheduled one at a time with
another transaction between them. State reads and input-voltage reads
before a write may also follow another read immediately. With immediate
module replies, display reads occur about 500ms apart and state reads
about 900ms apart, each allowing up to two additional transactions.
Module-initiated output changes are detected during a drag. Input voltage
is read before a set-point write or ON only when one is pending, never
between the reads for ON.

Host-model checks used 40 start phases and replies up to 390ms late,
within the driver's 400ms timeout:

| Operation | Time with replies up to 390ms late |
| --- | --- |
| One set point reaches the module | within 2.5s |
| ON with set points already written | within 3.6s |
| ON immediately after a set-point change or drag | up to 7.5s |
| Module changes its own output during a drag | detected within 2.1s |
| Module turns on while OFF is requested | switched off within 1.8s at rest or 2.1s during a drag; about 500ms with immediate replies |

The real module's reply time has not been measured. Delayed replies stretch
the nominal 500ms state and input-voltage read interval because every
transaction takes the reply time. At rest, input-voltage reads are 850ms
apart for 100ms reply delay, 1.3s apart for 200ms and 2.5s apart for 390ms;
state reads can be 1.5s apart.

During a slider drag with replies at least 279ms late, display-read gaps
reach 3.7 to 5.0s (5.0s at 390ms), exceeding `SUPPLY_LINK_BLIND_MS`. The
output switches off with `No values from the supply, its output is off. Check its wires, then switch it on.`
The panel's 100ms page polling adds up to 100ms to the observed gap.
A driver gap above 2.9s begins at 263ms reply delay, so cut-off can occur
from 263ms. At rest, the display gap reaches 2.5s at 390ms. It exceeds
1.4s from 259ms and 1.5s from 279ms, so readouts can show dashes from
about 260ms.

The output also switches off, with an alert, when the IOmcu refuses ON
(no heartbeat) or drops it (heartbeat stopped or IOmcu restarted). If
the module switches itself off through overcurrent protection or its
button, it stays off until a new hold. Alerts also report rejected pins,
failed output switching or refused set points. Changing pins or baud,
or enabling or disabling the PD mini, switches the output off.

**Low input voltage switches the PD mini output off.** While on, the IOmcu
reads input voltage every 500ms with immediate replies, or less often with
delayed replies (above). Two consecutive readings below the set point
plus 0.5V switch the output off immediately. The band names both values,
for example `PD mini off: input 6.18V, it needs 6.00V + 0.5V. Lower the voltage.`

From sag to cut-off takes about 1.0s with immediate replies. In the host
model, it takes 1.7s at 100ms reply delay, 1.9s at 200ms and up to 4.7s
with delays up to 390ms. The output stays off until a new hold. Input below
1.5V cannot support the minimum 1.0V set point, so ON is not written and
the same alert appears.

One low reading does not switch off. A failed read neither increments
nor clears the count. While the output is on, its set point is not reduced
to follow falling input voltage. No bench measurement covers this rule: whether an active module enters
ERR on an input sag is unknown, so the rule may stop a run that would otherwise continue.

OUTPUT ON and OFF, RESET PEAKS and the readings stay live under the
keypad and the question. The settings list opens with the output off only,
so OUTPUT OFF is never under it. One finger at a time: while one holds a control, a
second finger does nothing anywhere on the screen, except on OUTPUT OFF and
PROG 5V OFF: a stop switches off on every finger's press.

On the [rbmod carrier](Carrier.md#power), a line below OUTPUT names the
programming ports' separate 5V: `PROG PORTS 5V, GPIO 21: ON`, `OFF` or
`UNKNOWN` after an unanswered read, at the foot of the CONTROL card. ON
is red. KST and Hitec programmers switch this supply. The
PROG 5V box to the right of PLOT and TABLE allows manual switching and
shows its INA3221 reading, as on [SERVO](#servo).
Leaving SUPPLY turns off 5V switched on by its box; while a port holds it,
when the port is released.
Boards without the switch show neither control.

![SUPPLY on the carrier](img/supply-rbmod.png)

The PD mini on the carrier runs from the same input as M7. While it reads
that input under 13.5V, the head line names it in red after the PD mini's
pins, `INPUT 5.1V < 15V` in place of `ONLINE`, the box's second line reads
`INPUT 5.1V: NEEDS 15V` in red, and PROG 5V ON is grey and takes no
hold: the alert band reads `INPUT 5.1V: NEEDS 15V. CHECK THE SUPPLY VOLTAGE`. The band
shows that text once as the reading goes low and takes it back once it is
13.5V or more ([Carrier, The input supply](Carrier.md#the-input-supply)).

![SUPPLY with the input at 5.1V](img/supply-rbmod-input.png)

With SETUP > PANEL > 4S LiPo watch ON the head line shows the pack in the
place of the pins, `PD MINI   PACK 15.2V 3.80V/CELL`: in red at 12.0V or less,
and `PACK NOT WATCHED` in amber without a reading. The low input then counts
from 6.0V, not 13.5V
([Carrier, A 4S LiPo as the input](Carrier.md#a-4s-lipo-as-the-input)).

![SUPPLY with the pack at 11.9V](img/supply-rbmod-pack-low.png)

### Supply settings

The footer's OPTIONS opens one settings list
([The footer and the settings list](Screens.md#the-footer-and-the-settings-list)):
the 9 supply settings under OUTPUT LIMITS, AFTER RESTART, TRIPS and
CONFIRM WHILE ON, then the PD mini's wiring under PD MINI
([The PD mini's rows](#the-pd-minis-rows)) and, on the PD mini, RESET PD
MINI as the last row. The OUTPUT LIMITS heading carries the set-point
range in force, `3.3-8.4V  0.50-5.00A`. The strip reads
`[SUPPLY] [RESET SUPPLY] [SAVE]`, the source under the name. All settings
are kept in panel NVS (non-volatile storage) across restarts.

The list opens with the output off and no ON on its way, and closes when
the output goes on under it, from this screen or another. It covers the
whole body; OUTPUT ON is under it, so nothing switches the output on while
it shows.

Tap a number's value to open the keypad. The caps' keypads take the
supply's own range, and the start values' the set points' range; a value
outside is refused. A change applies at once, and SAVE asks for the write.
The write waits for a frame with SAFE, no pending ARM, supply off, no
queued ON and no board drawing being fetched or retained. Any unsaved
SETUP changes are written too. Flash writes stall both cores, including
OUTPUT OFF and trip handling, so they wait for these conditions.

RESET SUPPLY sets the list's settings to their defaults: the 9 supply
settings, and the PD mini's 4 while their rows take a press.

![The supply's settings](img/supply-settings.png)

| Setting | Range | Default | What it does |
| --- | --- | --- | --- |
| VOLTAGE MAX | 3.3 to 21V | 21.00V | the highest voltage a set point takes |
| CURRENT MAX | 0.5 to 5A | 5.00A | the highest current limit a set point takes |
| START VOLTAGE | up to VOLTAGE MAX | 6.00V | the voltage set point after a restart |
| START CURRENT | up to CURRENT MAX | 2.00A | the current limit after a restart |
| CURRENT TRIP | 0 to 5A | OFF | output off once the current has been over it for TRIP TIME |
| VOLTAGE TRIP | 0 to 21V | OFF | output off once the voltage has been over it for TRIP TIME |
| TRIP TIME | 0 to 5000ms | 100ms | how long a reading is over a trip before it fires |
| Confirm slider | ON, OFF | ON | ask before the slider changes a live output |
| Confirm keypad | ON, OFF | ON | ask before the keypad changes a live output |

Lowering a cap below a set point immediately lowers that set point and
its startup value. Entered values are rounded in the safer direction:
caps round down, so 12.01V permits 12.00V; a positive trip is at least
one step and never rounds to OFF. A value stored other than as typed
shows the alert band's notice: `Current max: 1.00A stored, steps of
0.05A.` after 1.03 typed. A trip of 0 is disabled.

DISCARD in the leave warning, or in any other list's, puts a lowered cap
back to its stored value and gives the set point it lowered back its
value from before the edit, never above the cap. A set point is raised
back only while the output is off. With the output on the set point stays
where the cap brought it until the next OFF, and the alert band says so
in one line: `Current limit stays at 1.00A until the output is off.`, the
same for the voltage, or both in one line. While a programming port
holds the supply or an ON is on its way, the set point waits without a
line, as the output is not on. A cap saved at another value, or a set
point changed since the clamp, by the operator, a port or another screen,
gives nothing back.

Time above a trip begins at the first reading over the threshold. A
reading below it resets the count; a missing reading leaves it unchanged.
A trip switches the output off, sets MODE to TRIPPED until the next ON
and names the trip in the alert band. In CC, the supply holds its current
limit, so a current trip at or above CURRENT LIMIT cannot fire. Set it
below the limit to switch off a load that draws too much for too long.

![A current trip: 2.62A over a trip of 2.50A](img/supply-trip-i.png)

![A voltage trip: 6.72V over a trip of 6.50V](img/supply-trip-v.png)

The output stays off at a restart, whatever the start values.

With the PD mini active, OPTIONS offers RESET PD MINI. It sends
SYSTEM_RESET, allowing a module showing ERR after an excessive set point
to restart without unplugging it. It takes no press while the output is on,
a programming port holds the supply or the bench is ARMED
([The PD mini's rows](#the-pd-minis-rows)). About 1s later,
the driver requests the module's identity again. Whether reset clears
every ERR has not been measured. Before IOmcu protocol 4.4, reset is
unavailable and the band reports this.

### The log

A supply run lasts from output ON to OFF. The plot clears at ON and holds
the trace after OFF. The CONTROL title's mAh and Wh totals integrate the
displayed readings over the run, with each time step capped at 1s.
RESET PEAKS starts the extrema again from the current reading.

A run is recorded to a `SUPPLnnn.CSV` of its own in `BENCH/LOGS`, one row
every 50ms, while Auto logs on [Setup](Screens-setup.md#setup) > SD CARD is ON:

```
time (s);set (V);voltage (V);limit (A);current (A);power (W);mode;charge (mAh);energy (Wh);source;event;info
```

Missing readings leave empty cells. `mode` is CV, CC or OFF, or empty when
the supply does not answer. `source` is `measured` for PD mini readings
and `model` for the panel's model. `event` names a gap (`CARD`) and, on the
run's last row, what ended it: `OFF`, `STOP` or an `ERROR` with its site
([Events](#events-in-a-run-file)). `info` holds the run note, the date and
the firmware on the first row ([Logs](#logs)).

Bench runs take logging priority: ARM during a supply run closes its file.
If the output is still on at the next SAFE, a new supply file begins.
Its charge and energy continue from the totals since output ON, as on the
screen, so the first row need not start at 0. Supply stepping and logging
keep their own 50ms cadence while the control task waits on the link.
An unanswered IOmcu therefore does not reduce supply plot or log samples.

The model is a 6Ω load with a 1.4A burst for 0.6s every 3s, behind a
0.05Ω source resistance. At the starting set points, 6.00V and 2.00A, the
burst takes it into CC. Its readings are not measured and nothing on the bench
is powered.

PD mini, PD mini TX, PD mini RX and PD mini baud are the settings list's
last section ([The PD mini's rows](#the-pd-minis-rows)). TX and RX are IOmcu GPIO numbers:
TX connects to module DM, RX to DP. The `-` and `+` buttons skip the GPIO
used by the other signal and stop at the range boundary. With RX on
GPIO 47, TX stops at GPIO 46. The keypad rejects the other signal's GPIO
with `The other PD mini pin has this GPIO: choose another` in place of the range.

A stored configuration assigning both signals to one GPIO loads unchanged.
The panel writes the page disabled, leaves the PD mini off and shows
`TX and RX on one pin: choose another one.` on both rows until one is
changed. The PD mini switch disables the module.

The IOmcu rejects reserved pins, output pins, sensor-bus or phase-tap pins,
and the other PD mini pin. The alert is
`PD mini pins rejected. Check them in SUPPLY's OPTIONS.` For example, RX on
GPIO 17 is refused when Sensor SDA is GPIO 16, because SCL is then GPIO 17.
The alert clears once a read confirms the requested wiring, immediately
if a pin is changed back to the value the page still holds.

Once the module has answered, wiring changes wait for a module-state read
sent after the change, at most about 1.2s. The read must confirm output OFF.
The module can switch itself on between state reads through its button
or AUTO OUT; changing pins then could remove its OFF path. An ON state
or failed read rejects the change with
`The IOmcu did not take the PD mini's new pins, it may still be on. Pull its input.` A rejected change
is not retried until the wiring changes again. This alert also clears
when a read confirms the requested wiring.

PD mini baud matches the module's UART Baudrate setting: 9600, 19200
(factory setting), 38400, 57600, 115200, 230400 or 460800 baud, or AUTO.
AUTO is the default and tries all 7 rates, one per second. The SUPPLY
header shows the active rate after ONLINE, such as `ONLINE 38400`, for
both AUTO and fixed-rate selection.

![RX's GPIO 18 refused for PD mini TX](img/supply-pdmini-why.png)

#### The PD mini's rows

The PD MINI heading holds the wiring, four rows of the settings list.

| Row | Values | Default | A press |
| --- | --- | --- | --- |
| PD mini | ON, OFF | OFF | `<` and `>` flip it |
| PD mini TX | GPIO -1 to 47 | -1 | `-` and `+` step, the value opens the keypad |
| PD mini RX | GPIO -1 to 47 | -1 | `-` and `+` step, the value opens the keypad |
| PD mini baud | 9600, 19200, 38400, 57600, 115200, 230400, 460800, AUTO | AUTO | `<` and `>` step round the 8 values |

A change applies at once; SAVE asks for the write, as for the other rows.
The stored keys are `pdm_en`, `pdm_tx`, `pdm_rx` and `pdm_baud`. RESET PD
MINI restarts the module and writes none of the four; the locks below hold
for it too, with the reason in its help line.

Any change of the wiring switches a live output off, so a row changes nothing
in these states:

| State | A press on a row | The row's help line and the band |
| --- | --- | --- |
| the output on, or an ON on its way, from any screen, on the PD mini or the model | changes nothing; the list closes at the next frame | `Output on: switch it off first` |
| a programming port holds the supply | changes nothing | `A programming port reserves the supply` |
| the bench ARMED | changes nothing; `settings_set()` and a reset leave the rows too | `Set on a SAFE bench only` |

An open pin keypad closes as soon as one of these states begins, without
applying its entry. An active press is canceled too; release changes
nothing. With SAFE and the output off, enable, pin and baud changes reach
the IOmcu as described under [Supply](#supply), after checking the module's
own OFF state. If a change still reaches an active output, such as DISCARD
after a refused save on SETUP's leave warning, it switches the output off
and reports `The PD mini's wiring changed, its output is off. Switch it on again on SUPPLY.`

![The PD mini's rows](img/supply-pdmini.png)

On the [rbmod carrier](Carrier.md), PD mini TX is fixed at 7 and RX at 6.
Each row draws J6 beside its name, its own pin framed.
They have no step buttons or keypad and show
`Soldered on this board. Not editable here.` Stored pin values are retained
for a module wired by hand. PD mini and PD mini baud remain editable
subject to the same three state restrictions above.

![The PD mini's rows on the carrier](img/supply-pdmini-rbmod.png)

With the supply model active, the header's source text is a button:
`SIMULATED: SWITCH ON IN PD MINI`. Tap it to open the settings list at the
PD MINI heading, closing any open keypad. An open live-output confirmation
must be answered first; with the output on the list does not open.

## Receiver

![RECEIVER with 5 numbers: kind of signal, place, PROG 5V ON, LIVE, channels](img/menu-receiver.png)

RECEIVER shows what your receiver puts out. When you move a stick on the
transmitter, the line of its channel moves along here. What you need and how to
plug it in, step by step: [Connect and check a receiver](FirstReceiver.md). Every
detail of the signals: [Receivers](Receivers.md).

- **CHANNELS:** all channels at a glance.
- **RAW DATA:** what exactly arrives on the wire, for finding faults.
- **MAPPING:** set which channel moves which servo on the servo port (J2).
- **PASS-THROUGH ON:** the receiver moves the mapped servos, as in the model.

### RECEIVER in detail

![Receiver](img/analyser.png)

### Pass-through to the PWM outputs

![RAW DATA with the pass-through LIVE](img/analyser-pass-rbmod.png)

![The pass-through refused on an ARMED bench](img/analyser-pass-armed-rbmod.png)

The footer's right slot is the PASS-THROUGH switch, 328 x 48px, in 12 x 24. As
OUTPUT ON and OFF it says what a press does: `PASS-THROUGH ON` in green, grey
while an ON would be refused, and `PASS-THROUGH OFF` in red while the
pass-through is on. It is a tap, not a
hold: it switches no voltage and no supply (the servo supply box does), and an output pulses only after
the ARM of the surface role, which this screen carries (below). ON acts when the finger lifts on the switch, with
the bench in SAFE, an IOmcu of link 4.55 or later, an output mapped on MAPPING and the bus S.BUS, SUMD, CRSF or
PPM (PPM with an IOmcu of link 4.58 or later, CRSF with one of 4.60 or later; with AUTO the bus it has found); else the line under the state
says why (`BENCH ARMED: SAFE FIRST`, `MAP AN OUTPUT ON MAPPING FIRST`, `OUTPUTS NOT READ: CHECK THE CAN`, `PINS DAMAGED: SEE OUTPUTS`, `IOMCU TOO OLD: UPDATE IT (4.55)`, `NO PPM YET: UPDATE IOMCU (4.58)`, `NO CRSF YET: UPDATE IOMCU(4.60)`, `AUTO FOUND NO BUS: PICK ONE`, `NO IOMCU: CHECK THE CAN CABLE`; `NOT TAKEN: TAP AGAIN` after an ON that still waited as the IOmcu's failsafe was cleared) and the tap answers with
`Pass-through takes S.BUS, SUMD, CRSF or PPM: pick one.`,
`This IOmcu cannot pass PPM on: update it (4.58).`,
`This IOmcu cannot pass CRSF on: update it (4.60).` or
`AUTO found no bus: switch the receiver on, or pick the bus.`
OFF acts on the press and is never refused. While the pass-through is off
the middle slot names the state (OFF, WAIT, LIVE, HOLD, FAILSAFE, SILENT) in
12 x 24 with the reason in 10 x 20 under it.

![RAW DATA with the bench ARMED from RECEIVER](img/analyser-pass-disarm-rbmod.png)

While the pass-through is enabled, the state and its reason move under the
name RECEIVER in the left slot (the state word and the reason, 31 characters
at most), and the middle slot, 328 x 48px, holds HOLD 2s: ARM as on every screen: a 2s hold in the colours
of every ARM (green fading to red), `ARMING` in amber while the bench has not
answered (3s at most; then a DISARM is sent and the band says `No answer to ARM in 3s, the bench stays SAFE. Hold ARM again.`; an ARM that lands later is taken back with another), and `DISARM` in red once the bench is ARMED, which
acts on the press and switches PROG 5V and the PD mini's output off with it. ARM arms the surface role through the panel's arming
service, with the SERVO profile's pulse range as the endpoints the receiver
is scaled over, so ARMED, the band, STOP and every stop path behave as for any
ARM. It takes a press only while the bench is SAFE and no SERVO run holds the
role (`A SERVO run holds the outputs. End it first.`). A hold ends when the
finger leaves the slot, the bench arms or the pass-through goes off. A hold
belongs to the contact that began it: its moves and its lift reach it
whatever else is open or held, and a second finger elsewhere leaves it running,
as for the ARM hold of SERVO. OFF and DISARM act on the press whatever is open over them: the RECEIVER list, and the help bubble or the guide of the RX>PWM chip, which close with the press. An end of an ARM also stops a hold that has not asked yet, so no ARM follows an OFF. The control task applies an ARM of the pass-through only while the pass-through is on, and refuses it with `No ARM: pass-through is off. Switch PASS-THROUGH ON first.` otherwise. Every end of an ARM (OFF, leaving, a lost touch,
the 3s wait, a lost link, the pass-through going off for any reason) withdraws
an ARM the panel has not yet collected and sends a DISARM, and the part keeps
following the ARM, whichever screen is shown, until the bench is seen SAFE, so
an ARM that lands late is taken back. With the standard outputs as the SERVO
target, ARM writes the profile's frame rate and endpoints in the order the
IOmcu accepts (the lower rate first when the pulses grow, the endpoints first
when the rate rises). ARM is for the
standard outputs whatever the SERVO target is: its pulse range and speed go to
the bank's surfaces, and a programming port as the SERVO target gets nothing.
Before the bench arms, every surface of the bank is commanded to its center
under that range, so a surface the map leaves alone does not resume a command
held from before a panel restart; a channel the receiver feeds takes nothing
from that write. A step of the preparation that is refused or unanswered (no link, the frame rate, the pulse range, the centering) or a stop that comes meanwhile arms nothing and refuses the ARM under its stamp, with the reason in the band (`No ARM: the IOmcu does not answer. Check its power and the CAN cable.`, `No ARM: a pin shares its clock with another rate. Lower FRAME RATE, or set both alike.`, `No ARM: the IOmcu did not take PULSE MIN and MAX. Change them in OPTIONS.`, `No ARM: the IOmcu did not center the outputs. Hold ARM again.`); the screen reads the refusal and ends the ownership. The SERVO screen's own ARM-side effects (the profile backstop, the
rest said again after a profile change) do not act on an ARM sent from
RECEIVER. ARM waits until a read of RX_PASS shows that every MAP entry on the IOmcu is the one the panel wants (ON waits for the same before it enables); while one differs, for instance after the IOmcu refused a map frame whole because of one invalid entry in it, a press on ARM is refused with the first differing output named (`No ARM: the IOmcu has another channel for GPIO 7. Switch PASS-THROUGH OFF and ON.`), and the control task checks the same where the ARM is applied. An entry of the map belongs to the pin of its output. An OUTPUTS change, and a binding the IOmcu reports (a replacement board, a restore), counts the bank channels anew: every output that stays a servo's PWM keeps its receiver channel and its REVERSE, and the panel saves the map. An output bound anew starts with `NONE`. The entry of an output that is no servo PWM any more leaves the map, and the band says so (`An output is no servo PWM any more, so its entry left the receiver map. Check MAPPING.`); it comes back when the IOmcu refuses the change. The IOmcu takes a new binding only while SAFE, when no output carries a pulse. PASS-THROUGH stays on over it. From the change until the panel has read the outputs back and the IOmcu has the new map, ARM is refused; while the outputs are not read it says `The outputs are not read yet: check the link to the IOmcu.`, and MAPPING takes no channel for the same reason. An ARM of RECEIVER that is not answered yet ends when a binding is written. The arming policy records who asked the arm in force (MOTOR, SERVO, RECEIVER); RECEIVER reads DISARM, ARMED and the end of its own arm only from an arm it owns, and a DISARM from RECEIVER ends no arm another screen asked. Every end of RECEIVER's own (OFF, leaving, a lost touch, the 3s wait, a stop) raises one number over every ARM it has posted so far. The number only grows and is no queue entry. An ARM at or below it is refused wherever it waits, and an arm in force at or below it is disarmed and withholds the heartbeat at once, as every DISARM does, so an exchange that blocks does not keep the outputs driven. An arm cancelled before it landed refuses its stamp, which ends the ownership. A DISARM from RECEIVER lets go of the standard outputs through the disarm alone: it asks no release of the SERVO target, so a programming port selected there gets no center, range or rate write. An ARM command keeps its stamp past the 3s wait until the bench
lands it or refuses it, so a refusal that comes late ends the ownership.
OFF and DISARM act on the press even while a list is open or another control
is held; ON and ARM do not.
Leaving RECEIVER while it holds an ARM sent from there, answered or not,
sends a DISARM; the ownership of an ARM ends only on the bench's refusal, a
DISARM pressed here, or the bench seen ARMED and then SAFE. An ARM from
another screen stays. The pass-through stays enabled when the screen is
left. While ARMED, ENABLE and the map are locked, by the panel's own arming state (a link lost while ARMED leaves them open again once the panel is SAFE); OFF acts and puts the
mapped outputs back to the bench at rest.

RAW DATA lists each mapped output right of the raw bytes, 8 rows to a column
and 24px apart: `J2-2 <- CH1 1512us`, followed by `REV` for a reversed
one. The width is the pulse the IOmcu drives on the output. A row without one
stands in the faint colour and shows the state (`OFF`, `WAIT`, `HOLD`,
`FAILSAFE`, `SILENT`), `SAFE` in LIVE with the bench SAFE, or `--`
([Receiver to PWM outputs](Receivers.md#receiver-to-pwm-outputs)). The list takes no
tap; the map is edited on the tab MAPPING.

![The MAPPING tab on the RP2350-CAN board](img/analyser-map.png)

MAPPING shows each servo PWM output of the first 8 bank channels as a face of
348 x 48px, 2 to a row and in the order of the bank channels, on the rbmod carrier J2-1 to J2-4:
`GPIO 0 <- CH1`, on the rbmod carrier `J2-1 <- CH1` ([Port names](#port-names)), with `REV` behind it for a reversed one, `GPIO 13 <- NONE`
for an output the bench drives. The faces come from the binding the panel read
from the IOmcu, whichever view OUTPUTS has. A tap on a face opens the list
`GPIO 1 FROM THE RECEIVER`, the one the [OUTPUTS](Screens-setup.md#outputs) grid opens on a
cell: CH 1 to CH 16, REVERSE and REMOVE. A row writes the map and closes the
list; a press off it closes it. The list stands inside the card above the
supplies, so it covers neither their OFF nor the pass-through's OFF and
DISARM, which act on the press while it is open. The faces it reaches are not
drawn. It closes when RECEIVER is
left and when its output is bound as something else.

| State | MAPPING shows |
| --- | --- |
| the bench ARMED | `ARMED: DISARM TO CHANGE THE MAP` in amber under the faces; the list opens with its rows dim |
| from the press on ARM until that ARM is refused, dropped or the bench is SAFE again, 6.5s after the hold at most without an answer | `ARMING: DISARM TO CHANGE THE MAP` in amber; an open list closes, a tap on a face changes nothing and names the same reason |
| no output bound as SERVO PWM | `No output is set to SERVO PWM: tap OPEN OUTPUTS.` and the button `OPEN OUTPUTS`, 240 x 48px: a tap opens OUTPUTS on SERVO PWM, and the home tag there returns to RECEIVER |
| pages read that describe no binding | `PINS DAMAGED: CLEAR ALL ON OUTPUTS, THEN SET THEM` and `OPEN OUTPUTS` |
| no binding read | `The outputs are not read yet: check the link to the IOmcu.` |

![Eight outputs mapped, the bench ARMED](img/analyser-map-full.png)

![No output on SERVO PWM](img/analyser-map-none.png)

![No binding read from the IOmcu](img/analyser-map-unread.png)

![The list of GPIO 1 open](img/analyser-map-list.png)

RECEIVER has sixteen channels in two columns of eight 38px lanes. Each
lane shows its channel name in 10 x 20, history, a 56px bar for the current
value and microseconds in 8 x 16; on S.BUS the receiver's raw count stands under the microseconds in 8 x 16, dimmed ([Scale](Receivers.md#scale)). History contains 200 samples, one pixel
each: about 2.8s at 71 frames per second (one S.BUS frame every 14ms).
CH17 and CH18 are the digital channels of S.BUS. A bus whose frames hold fewer than 16 channels leaves the lanes past them empty (`---`, no trace, no bar). A glitch appears as a spike in one
lane. A dropout puts one gap sample into every lane: a 1px line over the
lane's 24px trough in all sixteen at the same sample, with the trace
broken on both sides.

RATE is the frames of a window of at least 1000ms divided by the window's
length, rounded to 1Hz; the window's ends are the times the panel read the frame
count from the IOmcu, so RATE does not depend on the screen's own pass. The window starts at the first frame and at the
first frame after a silence; RATE reads `---` until one window has closed.
In NO SIGNAL the traces, bars and values of the last frame stay in the
faint colour (`UI_C_TEXT_FAINT`).

The 260px state card on the right shows the state in 20 x 36, followed
by up to three lines of 12 x 24 explanation. BUS, RATE, FRAMES, RESYNC,
BAD TAIL (BAD CRC on a bus whose frames end in a CRC, BAD SLOT on PPM) and LINE ERR use 26px rows. CH17 and CH18 are 36px lamps side by
side that light when the channel is set; they are not interactive and are drawn for S.BUS only. CHANNELS, RAW DATA and MAPPING are
98 x 48px tabs, 4px apart. RAW DATA shows the last frame's bytes, eight per row, up to 72 bytes (on PPM the sync slot, the mark with its polarity and one entry `CHnn 1500us` a slot, 8 to a column, 4 to 16 channels),
the decoder counts and the line counts (PARITY, FRAMING, LOST, DROPPED, BYTES, BURSTS; [RAW DATA](Receivers.md#raw-data)) in 8 x 16, and the list of the outputs the receiver drives
(below). The cards end at body y 436 on the footer, which names the screen and holds the pass-through's state or ARM / DISARM and the PASS-THROUGH switch, and no OPTIONS ([The footer and the settings list](Screens.md#the-footer-and-the-settings-list)).

Right of the tabs are two choice faces, 48px tall: the bus (a list of AUTO, S.BUS, SUMD, CRSF, EX125, EX250 and PPM) and the programming port, named as the SERVO
page names it, `J1-2 PROG PORT` (`GPIO 14 PROG PORT 2` on a module, `PROG PORT 2` while its pin is not
known). The port face opens a list of the four
ports; a row chooses the port, a tap outside closes the list. Under the lanes,
on every tab, stand the supplies, 48px tall: on the rbmod carrier the PROG 5V
box for the receiver on J1 and right of it the servo supply box for the servos
on J2, 356px each; on a board without PROG 5V the servo supply box alone, 724px
wide. Each has two lines of 8 x 16 and a 136 x 48px button: ON is a 2s hold,
OFF acts on the press of any finger, also beside an open list. The servo
supply's OFF stands whole over the S.BUS list; its ON is not drawn while that list reaches it. The servo
supply box shows `SET 6.00V  LIMIT 2.00A` and `6.00V ON` with the PD mini's
output off, the measured `6.01V  0.420A  2.52W` and `6.00V OFF` with it on,
and no button with no PD mini. DISARM switches both supplies off, whichever
screen switched them on; leaving RECEIVER switches off what it switched on
([The servo supply](Receivers.md#the-servo-supply)). The screen asks the IOmcu for the line
when it comes on top and gives it back when it goes ([Receiver buses](Receivers.md)).

![Receiver on the rbmod carrier](img/analyser-rbmod.png)

![The servo supply alone, on a board without PROG 5V](img/analyser-sup-off-safe-ch.png)

![No PD mini set up](img/analyser-sup-none-safe-ch-rbmod.png)

![The port list](img/analyser-rbmod-ports.png)

While the bus shown is S.BUS, the bus list has a second column of 170px right of the buses with the rows FUTABA, FRSKY and RADIOLINK; a tap on one sets the S.BUS scale (`sbus_in_scale`) and closes the list ([Scale](Receivers.md#scale)). The lanes the list covers are not drawn. The BUS row of the state card reads `S.BUS RADIOLINK`; its value cell is 202px wide.

![The bus list of S.BUS with the scale](img/analyser-sbus-scale.png)

![Receiver on SUMD](img/analyser-sumd.png)

On CRSF the place of CH17 and CH18 holds the receiver's link report: RSSI in
dBm, LQ (link quality) in % and SNR in dB, `---` while none is fresh.

![Receiver on CRSF](img/analyser-crsf.png)

With an IOmcu before link 4.59 SUMD and CRSF can lose frames. The line under
LIVE then reads `Frames are skipped. Update the IOmcu.` until 3000ms after
the last dropped record ([Rates](Receivers.md#rates)).

![Receiver on CRSF with an IOmcu that drops frames](img/analyser-crsf-old.png)

![Receiver on EX Bus at 250000 baud](img/analyser-exbus.png)

On PPM (pulse-position modulation) the place of CH17 and CH18 holds FRAMES
DROPPED, the frames a lost or dropped record of edges cut, `---` while the line
is not listening. The state line under LIVE reads `No failsafe flag on PPM.`
PPM is offered to an IOmcu of link 4.57 or later. On an older one the PPM row of
the bus list is set apart in a dim colour and a tap on it chooses nothing; the
notice reads `PPM needs an IOmcu of link 4.57 or later. Update the IOmcu.`
([PPM](Receivers.md#ppm)). RAW DATA on PPM lists the widths of the newest frame
in us, not its bytes ([RAW DATA](Receivers.md#raw-data)).

![Receiver on PPM](img/analyser-ppm.png)

![RAW DATA on PPM, 16 channels](img/analyser-raw-ppm16.png)

![The bus list on an IOmcu before link 4.57](img/analyser-ppm-list.png)

![Receiver with AUTO trying EX250](img/analyser-auto.png)

![Receiver with AUTO on the bus it found](img/analyser-auto-found.png)

While the line is not listening the state block reads NO SIGNAL and its line
says why: the IOmcu does not answer, it has no receiver page, the line is
opening, another page holds the ports or the heartbeat is missing (tap to try
again), the port has no pin, or the line is parked after a stop (tap to listen
again). A tap on the state block asks the line again after a stop, a refusal
or a pin that did not come back. LINE ERR reads `---` until the line listens.

![The line parked after a stop](img/analyser-rbmod-stopped.png)

![The line refused for a port another page holds](img/analyser-rbmod-held.png)

The state block shows one of NO SIGNAL, FAILSAFE, FRAME LOST and LIVE, with one
line of explanation:

![A receiver in failsafe](img/analyser-failsafe.png)

In FAILSAFE the receiver is sending well-formed values it has generated itself;
every trace is drawn red. Treat FAILSAFE as a stop, not as sixteen valid
channels. [Receiver buses](Receivers.md) describes the states.

## Logs

![LOGS with 5 numbers: folders, recording, OPEN, FILES, OPTIONS](img/menu-logs.png)

LOGS shows what the RCbench has recorded. You see every run as a plot and can
compare up to 4 runs, for example a servo before and after greasing. First time
here? [Look at saved measurements](FirstLogs.md) shows every step with pictures.

**What you need:** an SD card (FAT32 or exFAT) in the panel. Every run is then saved
by itself as a CSV file.

**How to look at a run:**

1. Choose the folder at the top: BENCH for runs with ARM (switch on) and with the
   supply unit, USER for TEST, LIMIT RUN and RUDDER AUTO.
2. Tap a file. MOTOR, SERVO or SUPPL at the start of its name says what ran. The
   highest number is the latest run.
3. Tap OPEN. The plot appears.
4. Tap into the plot: the top shows the values at that point.
5. BACK leads to the list again.

**What you can do here:**

- **MORE > COMPARE:** lay up to 4 runs over each other.
- **CURSOR and ANALYSIS:** mark two points and see what happened between them.
- **DELETE:** delete the chosen file. The panel asks first.
- **WI-FI:** set up the Wi-Fi to get the files on a computer.
- **OPTIONS:** set what is recorded and into which folder.
- **FILES:** copy and rename files ([FILES](#files)).

**Extra:** on a computer the [browser log viewer](#browser-log-viewer) shows the same
files.

### LOGS in detail

![The file browser](img/logs.png)

Browse the card and open a file. A run file the bench wrote opens in the
plot with its kind's columns; any other CSV opens in the import view
first:

![A MOTOR run as it opens: throttle, rpm, current and voltage](img/logs-plot.png)
![A SERVO run as it opens: pulse, angle, current and voltage](img/logs-servo-plot.png)
![MORE on a SERVO run: X AXIS: TIME, X AXIS: PULSE and COLUMNS](img/logs-servo-more.png)
![A SERVO run over its pulse: rising 3px, falling 2px and dim](img/logs-servo-pulse.png)
![A LIMIT RUN in the graph: current and angle over the pulse](img/logs-limit-graph.png)
![A RUDDER AUTO's search in the graph](img/logs-ruddr-search.png)
![A RUDDER AUTO's steps in the graph](img/logs-ruddr-steps.png)
![An AUTOMATIC TEST over its time: its steps and its phases, holds included](img/logs-atest-graph.png)
![A SUPPLY run over its time: the CC and MODEL strips, a gap of 2s with CARD after it, the STOP that ended it](img/logs-supply-graph.png)
![A SERVO run of INA3221 windows over its time](img/logs-windows-graph.png)
![Four LIMIT RUNs of one servo compared: dry, greased, loaded and on another meter](img/logs-compare-limit.png)
![MORE > COMPARE: the panel of 4 rows, row 3's list of files open](img/logs-compare-pick.png)
![TABLE of a LIMIT RUN: the conditions and the figures](img/logs-compare-table-limit.png)
![TABLE of an AUTOMATIC TEST: a heading and the figures a step](img/logs-compare-table-atest.png)
![TABLE of a SERVO run: the sweep's figures over the matched range](img/logs-compare-table-servo.png)
![TABLE of a SERVO run of 4,200 rows: its figures from rows 1-4096](img/logs-table-cut.png)
![A LIMIT RUN of 2,100 rows plotted by row number: no XY graph past 2,048 rows](img/logs-limit-cut.png)
![MORE on the plot: COLUMNS](img/logs-plot-more.png)
![The import view, reached by MORE > COLUMNS](img/logs-import.png)

The home tag moves up one level, like BACK: the plot to where it came
from (the file list after OPEN, the import view after PLOT, the result
card after its GRAPH), import view
to file list, file list to menu. Over MORE's list it closes the list,
over the comparison's list of files that list, over the COMPARE panel the
panel. In the DELETE dialog it acts as CANCEL.

The LOGS tile opens a shared strip with LOGS and FILES: two 499 x 40px
tabs across the top of the body, y 5 to 45. These screen titles stay the
same in every language. Tap a tab to open its screen. At the top level,
either home tag returns to the menu regardless of the entry tab.

The strip appears only on the LOGS file list and FILES panes. Import and
plot views, dialogs, boxes, keyboards, the text viewer and editor hide
it and accept no tab presses. Their home tag first moves up a level.

The file list has four layout areas. At the top, the shared strip opens
[Files](#files). The header, body y 52 to 100, contains ROOT, USER,
BENCH and PLANES (81 x 40px each), folder and card names, and PREV/NEXT
(140 x 48px) when the folder spans pages. In a plane's folder UP (72 x 48px)
stands before the folder's name.

The 1008px list shows five 44px rows at 48px pitch. Each row responds across
its full 48px height. It shows name, modification date and right-aligned
size in 10 x 20. Names use up to 60 characters; a longer one shows its
start, `..` and its end. A run's prefix and number stay, whatever follows:
`MOTOR042_kv1200.CSV` in 14 characters is `MOTOR042..CSV`. In any other name
the end is half the characters or more, from the name's last number on where
that leaves 3 for the start; a number nearer to the start stays with it. The files of a series stay apart.
FILES, the comparison's chips, its panel and lists, TABLE's head row and the
KST programmer's lines shorten a file's name the same way:
`limit run_000.csv` in 12 characters is `lim..000.csv`.
The 160px date column uses the card's modification time, as INFO in
[Files](#files) does, in SETUP > PANEL's Time zone: `2026-12-21 09:41`.
Missing timestamps and dates in 1980, from an unset clock, leave it empty
([PANEL: Time zone and the clock](Screens-setup.md#panel-time-zone-and-the-clock)). Size
uses 100px at the row's end; file type and run duration are not listed.

The row of buttons, body y 388 to 436, ends on the screen's footer.
RESCAN (140 x 48px) and WI-FI (100 x 48px) are on the left; DELETE and
OPEN (140 x 48px) are on the right. WI-FI opens [Wi-Fi](Screens-setup.md#wi-fi) from any
list state and its home tag returns here. WI-FI is absent during the
DELETE dialog and file views. File messages occupy up to two 37-character
lines between WI-FI and DELETE.

The footer under the file list reads `[LOGS] [ ] [OPTIONS]`
([The footer and the settings list](Screens.md#the-footer-and-the-settings-list)).
LOGS has no hold in the middle slot. OPTIONS opens the SD CARD list of
[Setup](Screens-setup.md#setup), with the log switches and folders; its home tag returns
here. The import view, the plot, the report and the DELETE dialog keep
the full body and show no footer.

The import view shows DETECTED (400px wide) beside the column list (600px,
7 rows at a pitch of 48px), with four buttons of 246 x 52px under them.
The plot is 992 x 316px under four series chips of 240 x 44px; under it
run the time labels with the cursors' line right-aligned, then BACK
(140 x 52px), `<`, `>`, `-`, `+`, FIT and CURSOR (96 x 52px, 8px apart),
ANALYSIS (88 x 52px) and
MORE (140 x 52px) at the right end. MORE opens a choice
list 300px wide over it, 8px above the footer, with rows of 56px that
grow upwards. COLUMNS stays nearest MORE and opens the import view's
column list. On a SERVO run X AXIS: TIME and X AXIS: PULSE stand above
COLUMNS, the axis in force accented. On a graph COMPARE (the panel of
[Comparing up to 4 files](#comparing-up-to-4-files)) stands on top. The
list is 64px tall with COLUMNS alone, 120px on a graph and 232px on a
SERVO run's graph with X AXIS; while a comparison shows, the X AXIS rows
are left out. A press beside the list closes it and presses nothing. The DELETE question is a box of 700 x 280px with CANCEL
and DELETE of 300 x 56px. Labels, rows, buttons and the import's warnings
draw in the 10 x 20 face; the sentences of the empty list, the question,
the boxes that say why nothing shows and the file messages in 12 x 24; the
plot's time labels and the ranges of the columns and the chips in 8 x 16.

OPEN matches a file to the kind of run it holds by its header's column
names first and its name second (`shared/logfile/log_preset.c`). A
labelled name (`MOTOR042_kv1200.CSV`), a name in lower case and the files
of firmware 0.21.0 and later match as well. A matched file opens in the
plot with the kind's columns, each where the file holds it as numbers. A
time kind (AUTOMATIC TEST, SUPPLY, MOTOR, SERVO) that lacks one takes the
first numeric column whose name ends in a space and that name: a run whose
`current` and `voltage` cells are empty plots INA3221 channel 1's
`ch1 current` and `ch1 voltage`. Any other column the file lacks is left
out, and nothing takes its place:

| Kind | Header holds | Name | Columns plotted |
| --- | --- | --- | --- |
| LIMIT RUN | `search`, `side`, `pulse`, `state` | `LIMITnnn` | `pulse`, `current`, `angle` |
| RUDDER AUTO | `step`, `side`, `write`, `within` | `RUDDRnnn` | `pulse`, `current`, `measured` |
| AUTOMATIC TEST | `test`, `phase`, `command` | `ATESTnnn` | `command`, `current`, `voltage`, `angle` |
| SUPPLY run | `set`, `limit`, `mode` | `SUPPLnnn` | `set`, `voltage`, `limit`, `current` |
| MOTOR run | `rpm` and `throttle` | `MOTORnnn`, `ESCnnn` | `throttle`, `rpm`, `current`, `voltage` |
| SERVO run | `pulse`, `angle`, `source` | `SERVOnnn`, `BENCHnnn` | `pulse`, `angle`, `current`, `voltage` |
| SERVO NODE log | `window`, `s1 source`, `s1 out` | `RSRVnnn` | `s1 current`, `s2 current`, `s3 current`, `s4 current` |

A LIMIT RUN and a RUDDER AUTO file open in the graph: their rows placed
over the pulse (RUDDER AUTO's STEPS: over the step), not over the row
number. The graph shows the whole file of up to 2,048 rows; a longer file,
and one without its pulse column (RUDDER AUTO of firmware 0.23.17), is
plotted by row number as a file no kind matches. The longer file's
summary row says so on its right: `NO XY GRAPH: 2100 ROWS, AT MOST 2048`. A bench file of firmware 0.21.0 names
neither `throttle` nor `pulse`: `ESCnnn.CSV` opens as a MOTOR run,
`BENCHnnn.CSV` and `SERVOnnn.CSV` as a SERVO run, and the same header
under any other name as a MOTOR run. A file that matches no kind, a file
named as a run that holds none of its kind's columns, and a file the
reader refuses open in the import view.

The graph (`shared/ui/logs/log_graph*.c`, `shared/logfile/log_marks.c`) keeps
the plot's geometry: the summary line names the file, its rows and its
kind (`LIMIT006.CSV   116 ROWS   LIMIT RUN`); a chip of 240 x 44px a
series; the plot 992 x 316px; the x labels in the x column's unit under
it; the cursors' line right-aligned beside them
(`pulse 1040us   row 112 of 116`).

| Picture | x | Series | A line a | Markers |
| --- | --- | --- | --- | --- |
| LIMIT RUN | `pulse` | `current`, `angle` | search and side; search 1 solid, 2 (after the overset) and 3 (the last check) dashed | C center (the first row's pulse); per side B bound (its last BOUND row) and E end point (that row's `end point`), L last position at the side's outermost pulse where that is not its bound; F free current and T threshold as levels of `current` from the center to the side's outermost pulse |
| RUDDER AUTO, SEARCH | `pulse` | `current`, `measured` | side: a new line where the pulse turns back | C center, E end point (the steps' `side`), L the outermost position of each side |
| RUDDER AUTO, STEPS | `step` | `measured`, `goal` | side; the 3 verifies as points | a measure outside the tolerance (`within` 0) in the warning colour; a 10px tick at the plot's foot under each measure after a write |

- The x scale runs from the lowest x value of the rows drawn and the
  markers to the highest, unpadded: those two stand on the plot's first and
  last pixel column. Each series has its own scale, padded 6% each way and
  never across zero.
- A marker's tag holds its letter, 14 x 18px, in two rows at the plot's
  top; the chips the series leave hold the legend of the letters (German:
  M, A, E, L, F, S). RUDDER AUTO shows SEARCH and STEPS as two tabs of
  115 x 38px in the fourth chip's place; a tab loads its picture's columns.
- A tap on a chip focuses its series: drawn 3px thick, its scale's top and
  foot at the plot's left edge in its colour. A second tap hides it, a
  third brings it back focused.
- One finger on the plot puts the cursor on the nearest row drawn: nearest
  in x, and of rows at one column the one nearest the finger on the first
  series shown. `<` and `>` step to the next row the picture draws. The
  chips show each series' value at the cursor in the decimals of its
  scale.
- A series has the colour of its quantity ([Button colours](Screens.md#button-colours)),
  a second one of the same quantity a lighter shade in the dark theme and a
  darker one in the light theme. A pulse, a goal or a throttle is dashed
  where it shares the plot with readings or with the position measured: 8px
  in 12, a second one 4px in 12; the mark at the chip's left has the same
  dash. The measured position (`angle`, `measured`) is solid, white in the
  dark theme and near-black in the light one (`UI_C_MEASURED`), and lies on
  top of its command. LIMIT RUN's dashes are its
  searches 2 and 3.
- Two fingers do not zoom the graph, and `-`, `+` and FIT are grey: it
  shows the whole file. MORE > COLUMNS reaches the import view, whose
  PLOT draws the picked columns by row number.

An AUTOMATIC TEST, a SUPPLY, a MOTOR and a SERVO run open in the graph
over their time (`shared/ui/logs/log_graph_time.c`). The summary line adds the
kind to the duration and the rate
(`ATEST012.CSV   1734 ROWS   186.20s   9Hz   AUTOMATIC TEST`); the chips
are the four series' own, with their value at the cursor.

- A row stands at its time in the window: the window's first row on the
  plot's first pixel column, its last row on the last. A file whose time
  column steps back is read by row number (the reader drops its time
  axis), so its rows stand evenly and the summary shows no duration.
- A step in time longer than the larger of 3 median row intervals and
  0.5s is a gap: the traces break there and the columns between the two
  rows are hatched, 1 pixel in 8 along each diagonal. `ROWS MISSING`
  stands in the widest gap where it fits. A step of exactly the threshold
  is no gap; steps and threshold compare in whole milliseconds, so 0.7s
  to 1.2s at 0.1s rows is no gap. The AUTOMATIC TEST writes a row for every meter reading in
  every phase, holds included, so a hold shows as rows, not as a gap.
- Up to two strips of 6px stand under the traces, each in a row of 18px
  with its label in 8 x 16 at its left end; the traces take the plot's
  height less 18px a strip. PHASE (AUTOMATIC TEST) colours each `phase`
  name, in the order met, and its label names the phase at the cursor
  (`PHASE MOVE`); CC (AUTOMATIC TEST, SUPPLY) marks the rows whose `mode`
  is CC in the warning colour; MODEL (SERVO, MOTOR, SUPPLY) the rows whose
  `source` is `model`. A strip shows only where a row sets it. In a pixel
  column the strip takes the first row's code, holds it over a column
  without a row and stops at a gap.
- An AUTOMATIC TEST's step starts a line down the traces with the step's
  number in a tag. A run of rows with a cell that starts with `>` (a speed
  above its register's ceiling, `>65535`) is a 4px bar at the plot's top
  in the warning colour with a `>` tag; a run of rows whose `clipped` is
  above 0 one in the danger colour with `CLIPPED`. Tags stand in two rows
  under the bars; a tag that finds room in neither is left out. A file
  sets at most 256 lines and bars; more are counted and not drawn.
- A SERVO, MOTOR or SUPPLY row with an `event` word
  ([Events](#events-in-a-run-file)) starts a line down the traces with the
  word in a tag: `STOP` and `ERROR` in the danger colour, `CARD` in the
  warning colour, `SAFE`, `OFF` and `END` dim. The graph tells 16 words of
  a file apart; a line of a 17th tags `EVENT`.
- The cursor goes to the row whose time stands nearest the finger.
  Two fingers zoom and pan in time: the time between the fingers stays
  under them, and the plot shows the rows that bracket the range they
  set, its lines running to the plot's edges. The range stops at the
  run's first and last time and holds at least 8 rows. A file without a
  time column zooms in rows, as the plot of rows does. `<` and `>` step a
  row; past an edge the range moves so that row stands on the edge. The
  cursor alone stays on a row the plot draws. A chip tap focuses, hides and brings
  back its series as on the graph above.

A SERVO run is drawn over its time or over its pulse: MORE > X AXIS:
PULSE and X AXIS: TIME switch it (`shared/logfile/log_sweep.c`). OPEN
always opens a run over its time. Over its pulse it is an XY graph of
`current`, `angle` and `voltage` over `pulse`; an empty `current` or
`voltage` takes INA3221 channel 1's, as over the time.

- A row's direction is the sign of the step in `pulse` from the row
  before it. A step of 0 keeps the direction, so a dwell, a pause and a
  square's flat stay with the move that led to them. The rows rising are
  drawn 3px (4px focused) in the series' colour, the rows falling 2px in
  its dim shade, halfway to the plot's background. The legend in the
  free chip slot names RISING and FALLING.
- A reversal starts a new line of its direction, joined from the row
  before it: the two directions meet at the turn, and no line runs back
  across the plot from one stroke to the next.
- The summary line adds the period to the kind, over the time and over
  the pulse: `SERVO020.CSV   1133 ROWS   60.00s   19Hz   SERVO RUN   PERIOD 10.0s`.
  The period is the time from a reversal to the next of its kind, top to
  top and bottom to bottom, shown when at least 2 such periods are
  measured (4 reversals), at least 2 of them and 2 in 3 of all lie within
  10% of their median, and every top and every bottom lies within 2% of
  the pulse's span of the median top or bottom. It is the mean of the
  periods that agree, so a dwell counts in it and a pause does not while
  2 in 3 periods miss the pause. A run with fewer reversals, LIVE drags
  and a sweep whose reversals come at uneven times or ends show no period.
  At 19 rows a second a reversal is found to within 53ms: a sweep above
  about 1Hz shows none. The first 256 reversals enter the period.
- X AXIS needs a `pulse` column and at most 2,048 rows (108s at 19 rows a
  second); a longer SERVO run and one of firmware 0.21.0 show COLUMNS
  alone.

![A MOTOR run with cursors A and B: the values at both and B-A](img/logs-plot-cursors.png)
![The same pair with ANALYSIS on](img/logs-plot-analysis.png)
![Two cursors on a LIMIT RUN](img/logs-limit-cursors.png)
![Their figures: no time axis](img/logs-limit-analysis.png)

The plot's keys and its two cursors (`shared/ui/logs/log_graph_events.c`,
`log_cursors.c`, `log_grab.c`, `log_cards.c`, `shared/logfile/log_span.c`,
`log_meas.c`) work on every plot: a run over its time, a file plotted by row number and an XY graph.

| Key | Does | Held |
| --- | --- | --- |
| `<`, `>` | the cursor a row back or on; on an XY graph to the next row drawn | repeats |
| `-` | twice the window around the cursor, up to the whole run | repeats |
| `+` | half the window around the cursor, down to 8 rows | repeats |
| FIT | the whole run | no repeat |
| CURSOR | SET B: sets cursor B a quarter of the plot right of the cursor, which is A from then on, or left of it where there is no room; REMOVE B: takes B away | no repeat |
| ANALYSIS | SHOW: the chips turn from the values at A and B to the figures between them; HIDE: back | no repeat |

- A tap acts on its release; a press that slides more than 8px acts on
  nothing. A held key repeats at the bench's key rate: the first repeat
  0.45s after the press, then 8 a second, 30 a second from 2.25s. A key
  that repeated adds nothing on its release.
- `-` and `+` keep the cursor's row, or on a time graph its time, at the
  same place on the plot. A cursor off the plot keeps the window's middle
  in place. A time graph zooms in time and holds at least 8 rows; a file
  plotted by row number zooms in rows. `-` and FIT are grey while the
  whole run shows, `+` at 8 rows, all three on an XY graph.
- CURSOR and ANALYSIS name in their second line what a tap does. A grey
  one names why it takes none: `GRAPH ONLY` over the table, `1 FILE ONLY`
  in a comparison, `ONE ROW` on a file of one row, `NEEDS B` on ANALYSIS
  with one cursor.
- With two cursors a press within 24px of a cursor's line, 48px in all,
  takes that cursor: of two in reach the nearer, as near to both the one
  moved last. It is the cursor that the finger, `<`, `>`, the knob and the
  Dial move from then on. It stays on its row until the finger has gone
  6px, then follows at the distance it was taken at. A press elsewhere on
  the plot puts the cursor moved there. The two may pass each other and
  keep their names. A press off the plot takes none.
- A second finger starts a zoom, and the first was no cursor's: both
  cursors and the one moved are as before it, but a cursor already dragged
  more than 10px stays where the drag left it. A zoom moves neither of two
  cursors, so their figures stay.
- A cursor dragged to within 12px of the plot's edge moves a zoomed window
  on at the keys' repeat rate, a 64th of the window's rows a time, up to
  the run's end.
- A cursor off a zoomed plot has its tag at the edge it lies beyond, `<A`
  or `B>`. A press on the 48 x 48px at that edge's foot takes it and
  brings the window to it. With both beyond one edge the one at rest
  stands over the one moved.
- With One finger pans on, a finger that takes a cursor drags it; from
  elsewhere the drag pans.
- A turn of the knob or the Dial moves the cursor moved last: a row a
  Dial detent, a row each 256 of the knob's 16,384 steps a turn (64 rows
  a turn), the rest kept for the next turn. The cursor moves all the
  turn's rows first; the window then follows once. A turn moves nothing while
  MORE's list is open or off the plot. LOGS drives no output.
- With two cursors the line under the plot names both, their distance, B
  less A, and its reciprocal as a frequency:
  `A 5.300s  |  B 9.300s  |  B-A 4.000s  |  0.25Hz` on a run with a time
  column, `A 1040us  |  B 1280us  |  B-A 240us` on an XY graph,
  `A row 100  |  B row 98  |  B-A -2 rows` on a file without one. Two
  cursors at one time have no frequency. The x labels that would touch the
  line are left out.
- The cursor moved is a solid line with the filled tag `<A>`, the other a
  dashed line with an outlined `A`. Both lines take the text colour, which
  no event line takes, and lie over the event lines: a cursor on an `END`
  row stays seen.
- With two cursors the chips are cards 240 x 92px and the plot is 268px
  tall in place of 316px. A card shows its series' value at A, at B and
  `B-A` in the 10 x 20 face, in the decimals of its value. `B-A` is rounded
  from the difference, not from the two values shown. A tap anywhere on a
  card focuses and hides its series.
- A cell without a number, empty or unreadable, shows `---` at a cursor
  and has no `B-A`; the trace holds the value before it. A run opens with
  its cursor on the last row that holds a number, not on its `END` row.
- A new file, or RUDDER AUTO's other tab, starts with one cursor and the
  values.

ANALYSIS turns the cards to the figures from A to B, both rows included, in
the 8 x 16 face (`shared/logfile/log_meas.c`):

| Figure | Of | Definition |
| --- | --- | --- |
| MIN, MAX | every series | the smallest and the largest number |
| MEAN | every series | the sum of the numbers over their count: a row weighs 1, whatever its step in time |
| P-P | every series | peak to peak, MAX less MIN |
| SLOPE | every series, over time | `B-A` over the time from A to B, in the series' unit a second |
| charge, mAh | a current | the trapezoids of the current over time |
| energy, Wh | a current with its voltage | the trapezoids of voltage times current |
| MEAN, W | a current with its voltage | the energy over the time its trapezoids cover |

- A current counts with its sign: a run that brakes takes from its charge
  and its energy.
- A gap adds nothing to charge and energy, and the card then says `GAPS`
  in the warning colour. A gap is a time at which no row holds a number,
  and a step in time past the threshold above. Rows of one time are one
  instant: a poll that read two INA3221 windows writes two rows of one
  time, the meter's cells in the second alone, and that is no gap.
- A current is a column in A, mA or uA whose name is not `limit`, `free`,
  `threshold` or a `max`.
- The energy takes the voltage of the current's own source, by the names
  the firmware writes: `current` with `voltage`, `ina current` with
  `ina voltage`, `ch1 current` with `ch1 voltage`, and `out 3`, `port 1`,
  `supply`, `rail a`, `prog 5v`, `node s3` and `s3` alike. Both must be
  among the up to 4 columns plotted. `esc current` and any other name read
  `Wh: NO VOLTAGE`. An INA3221 channel's voltage is its window's lowest,
  so its energy is a lower bound.
- An XY graph and a file without a time column show `NO TIME AXIS` in
  place of slope, charge and energy. On an XY graph the rows between are
  those between the two lines: every row drawn whose x lies from A's to
  B's, in each search and direction.
- The figures come from the loaded rows, so a zoomed window and the whole
  run give the same figures for one pair of cursors. Past 8,192 rows
  between the cursors they are taken when the finger lifts; the card shows
  `...` until then.

Footer and header:

- The cells that do not read as numbers (`3 CELLS UNREADABLE`) stand
  right-aligned on the summary line in the warning colour.
- While TABLE shows, `-`, `+`, FIT, CURSOR and ANALYSIS are grey; `<`, `>`, a Dial
  detent and 256 knob steps each scroll the table 14 lines.

#### GRAPH | TABLE: the figures of a run

A LIMIT RUN, an AUTOMATIC TEST and a SERVO run show two tabs at the
summary row's right end: GRAPH and TABLE (German `GRAFIK`, `TABELLE`),
115 x 20px each in 8 x 16, the row from body x 779 to 1013. A press
anywhere in the 28px of the summary row above a tab selects it. TABLE
replaces the chips and the plot with the run's figures
(`shared/logfile/log_fig.c`, `log_fig_kinds.c`, `shared/ui/logs/log_table.c`):

- A head row of 28px names each file: its number, a 12 x 12px swatch of
  its colour, and a name of 14 characters. That is the first of these no other file
  shown has too: the servo's name (DUT NAME) with the run's note (RUN NOTE), the note, the
  servo's id, the file's name without `.csv`. A name of `SERVO` without a note is not shown.
- 14 lines of 24px at a time in 10 x 20: a label column of 256px and a
  column of 184px a file. The conditions any file's `info` cell names come
  first (NAME, NOTE, DATE, FIRMWARE, SERVO, METER, ANGLE SOURCE), then the
  figures. A drag on the table scrolls it a line per 24px; `<` and `>`
  scroll it 14 lines; the line right-aligned under the table names the lines on screen
  (`LINES 1-14 OF 21`). A press on the table moves no cursor of the graph.
- Column 1 holds the reference's values. Columns 2 to 4 hold the value and
  the difference to the reference: a current or a gain in % of the
  reference's value (`0.182A  -31%`), every other figure in its unit
  (`212ms  -48ms`), 16px clear of the next column. A figure a file cannot give is `--`; a line no file
  gives is left out. The table judges nothing: no colour says better or
  worse. A METER or an ANGLE SOURCE that differs from the reference's is
  in the warning colour.
- The figures read each column in the unit its header names: current in
  A, mA or uA, voltage in V, mV or kV, a pulse in us or ms, a travel time
  in s, us or ms, an angle in deg or °; a column without a unit is read
  in A, V, us, ms or °. A column in any other unit, or one whose cells
  carry more than one unit, gives no figure: its lines are `--`.
- LIMIT and SERVO figures use the matched range, the pulses every file
  covers; the line under the table names it (`MATCHED RANGE 960-2060us`),
  or `NO PULSE RANGE ALL FILES COVER` in the warning colour.
- The table reads the files again when it is first shown after a file
  changed: at most 4,096 rows a file. A longer file gives the figures of
  its first 4,096 rows, and the line under the table says so on its right:
  `FIGURES FROM ROWS 1-4096 OF 4200`; in a comparison it names the first
  such file (`FILE 2: FIGURES FROM ROWS 1-4096 OF 4200`).

| Figure | Kind | Definition |
| --- | --- | --- |
| FREE CURRENT LOW, HIGH | LIMIT | the side's last `free (A)` in its first search |
| MEAN CURRENT | LIMIT | the mean of the bins' mean currents over the matched range; a bin is 10us, so the center measured on both sides counts once |
| PEAK CURRENT | LIMIT | the largest current over the matched range |
| MEAN, PEAK CURRENT RISING, FALLING | SERVO | as LIMIT's, of the rows whose pulse rises or falls |
| CURRENT NOISE | LIMIT, SERVO | the root mean square of a row's current less the mean of the 5 rows centered on it, the 5 in one trace: a side (LIMIT), one direction between two reversals (SERVO) |
| REVERSAL PEAK | SERVO | the mean over the reversals of the largest current in the 200ms after each; a reversal with no current in those 200ms is left out |
| SWEEP PERIOD | SERVO | the period the summary line shows over the pulse (`log_sweep.c`, above): top to top and bottom to bottom, from 4 reversals at regular times and ends; with REVERSAL PEAK only for a time column that never steps back, the rule the graph reads time by |
| BOUND PULSE, END POINT LOW, HIGH | LIMIT | the pulse and `end point (us)` of the side's first BOUND row in the first search |
| GAIN, GAIN LOW, HIGH | LIMIT, SERVO | the slope of the least-squares line of the angle over the pulse, degrees a 100us, through the free rows of the matched range (LIMIT: both sides or one) |
| CENTER OFFSET | LIMIT, SERVO | the line's angle at the center: LIMIT's first pulse, SERVO's middle of the matched range |
| LARGEST, RMS DEVIATION | LIMIT, SERVO | a row's angle less the line's, the largest and the root mean square, in degrees and in % of the line's span |
| MEAN, LARGEST HYSTERESIS | SERVO | the rising less the falling mean angle of each 10us bin that holds both |
| MEAN VOLTAGE | LIMIT, SERVO | the mean voltage over the matched range |
| IDLE, MOVE, HOLD CURRENT; MOVE PEAK; IDLE NOISE | ATEST | a step's rows of that `phase`; the noise as above, over the IDLE rows |
| MEAN, LONGEST TRAVEL TIME; TRAVEL TIME, ANGLE | ATEST | a step's moves: a run of MOVE rows and the HOLD rows after it, its first `travel (ms)` or `travel angle (ms)` |
| SPEED | ATEST | a move's `travel angle (ms)` scaled to 60° of the angle it turned, s/60°, for a turn of 1° or more |
| MOVES WITHOUT TIME | ATEST | the step's moves with no `travel (ms)` |

An AUTOMATIC TEST lists a heading a step (`STEP TEST 4.80V`, each file's
step number under it) and its figures. Files are matched by step test and
set voltage within 50mV, compared in whole millivolts, not by step
number: the first file's steps
first, then the steps only another file holds, at most 16.

The spread of each figure across 3 runs of one untouched servo is not
known. A station run measures it: 3 LIMIT RUNs (search only), 3 AUTOMATIC
TESTs and 3 slow triangle SWEEPs on one servo with an angle source, then
one of each with a weight on the horn. Until that spread is stated here,
a difference in the table is a difference of two runs, not of two servos.

### Comparing up to 4 files

MORE > COMPARE on a file's graph lays up to 3 more files of the same kind
from the same folder over it (`shared/ui/logs/log_compare*.c`): a servo
before and after greasing, loaded and free, or two servos side by side.
The open file is file 1, the reference.

The COMPARE panel covers the chips and the plot, from y 28 to 432. Its 4
rows of 992 x 56px stand at a pitch of 64px: the file's number, a sample of
its line, its name and date on the first line, the servo's name (DUT NAME)
and the run's note (RUN NOTE) from its `info` cell on the second. Row 1 is
the reference and takes no tap. A tap on row 2, 3 or 4 opens a choice list
of 720px with rows of 56px, 7 at a time, scrolled by a drag:

- NONE, which empties the row;
- NEWER FILES, when the folder holds a page of 48 entries before this one;
- the files of the page whose name names the reference's kind (LIMITnnn,
  RUDDRnnn, ATESTnnn, SERVOnnn or BENCHnnn, MOTORnnn or ESCnnn, SUPPLnnn
  or BENCHnnn; in a servo's folder `limit run_nnn`, `rudder auto_nnn`,
  `automatic test_nnn` or `servo run_nnn`; a BENCHnnn of firmware 0.21.0 and older is a SERVO or a
  SUPPLY run, which its header tells apart when it loads) and the CSV
  files whose name no kind knows (a run log renamed on a computer or in
  FILES, such as `MYTEST.CSV`; its header decides at load, and a file of
  another kind is refused),
  newest first, each with its date; the numbered files stand before the
  renamed ones, which follow in name order; a file named as another kind,
  the reference and a file in another row are not listed;
- OLDER FILES, when a page follows.

The page is the file list's: 48 entries of the folder, reports and other
files among them, so a page lists 48 files at most and fewer where reports
stand beside the runs. A file is loaded when it is tapped, with the
reference's columns by name. It is refused, and the panel says why under
the rows in the warning colour, when its header holds another kind of run
or an XY file lacks the x column (`LIMIT007.CSV holds another kind of
run.`), when a column of the reference's name holds other units
(`LIMIT014.CSV gives current in other units than file 1.`: mA and A do
not share a scale), when an XY file has more than 2,048 rows, and when its
rows do not
fit the memory (`Too little memory for LIMIT004.CSV: take another file out first.`). A refused file leaves every row as it was. CLOSE (140 x 52px)
closes the panel.

A row whose conditions differ from the reference's names them in the
warning colour (`UNLIKE 1: METER`): another meter or another angle source
(`meter`, `angle` of the `info` cell, where both files name one), a first
`set` voltage more than 100mV apart, compared in whole millivolts (SUPPLY
and AUTOMATIC TEST runs). A file
without an `info` cell, from firmware 0.23.17 and older, names none.

With a file in row 2, 3 or 4 the graph is a comparison:

| File | Colour | Line |
| --- | --- | --- |
| 1, the reference | white (dark theme), black (light) | solid, 2px |
| 2 | blue-green | dashed, 8 pixel columns on, 4 off, 1px |
| 3 | violet | dotted, 2 on, 3 off, 1px |
| 4 | brown | dash-dot, 8 on, 3 off, 2 on, 3 off, 1px |

- The 4 colours stay at least 28 apart (CIE76 colour difference) under
  protanopia, deuteranopia and tritanopia in both themes;
  `tools/check_palette.py --check` holds the figure in CI. The closest pair
  is files 1 and 2, 31.4 for a protanope on the dark theme.
- The summary line counts the files: `LIMIT009.CSV   4 FILES   LIMIT RUN`.
- The 4 chips are the files' legend: the number, a sample of the line, the
  file's name as in TABLE's head row, and where that is not the file's,
  the file's name in 8 x 16 under them, shortened to 12 characters
  (`lim..000.csv`), and the value at the cursor. A `!`
  tag in the warning colour marks a file whose conditions differ. A tap on a
  chip switches its file's line off, the chip dim; a second tap switches it
  on. The scales stay.
- One quantity shows at a time, on one y scale over every file, padded 6%
  each way and never across zero. Its name and the scale's top stand at
  the plot's top left, its foot at the bottom left. QUANTITY (200 x 52px,
  in the place of `-` and `+`) steps through the reference's columns: on a LIMIT RUN
  `current` and `angle`; `current` shows first where the file has it.
- The x scale spans every file: an XY file's x column, a time file's time
  from its own first row, so the runs are aligned at their first rows, and
  a time file without a time column over its row numbers (the cursor's
  line then reads `row 13`). A step in a time file's time longer than the
  larger of 3 median row intervals and 0.5s breaks its line; steps and
  threshold compare in whole milliseconds, as on the single file's graph.
- The matched range, the x that every file covers, is a 4px bar in the
  accent colour under the plot. Files with no common range show
  `NO RANGE ALL FILES COVER` at the plot's foot.
- Each line carries its file's number on a box of its colour at its right
  end. The reference is drawn last, on top.
- One finger on the plot puts the cursor on the reference's row nearest in
  x; `<` and `>` step the reference's rows. Each other file's chip shows
  its value at its row nearest the cursor's x, the first in its order of
  equals. The knob and the Dial step the same cursor. The cursor's line,
  right-aligned in the label row under the plot, names the x
  (`pulse 1040us`, `time 12.40s`). The cursor is a 1px line in the dim
  text colour, apart from file 1's white line. A second finger moves
  nothing; two fingers do not zoom a comparison.
- A comparison has one cursor and the whole x range: `-`, `+`, FIT, CURSOR and ANALYSIS
  are dimmed and take no press. A cursor B set before stays hidden and
  returns when the comparison ends.
- The comparison draws each file's lines only: the single file's marks,
  strips and EVENT lines show on its own graph, not over a comparison.
- A file with cells that do not read is named in the warning colour at the
  summary row's right end, the first such file: `FILE 2: 3 CELLS
  UNREADABLE`.
- RUDDER AUTO's file compares up to 3 files: its SEARCH and STEPS tabs keep
  the fourth chip's place, and row 4 of the panel takes no tap. A tab loads
  every file again with its picture's columns.
- GRAPH | TABLE stay beside a comparison: TABLE shows the figures of its
  files, each in its row's column, a column left empty for an empty row;
  an empty row takes no part in the matched range. A SERVO run over its
  pulse compares with the folder's SERVO runs; each file's rows split into
  rising and falling strokes, linked as on the single file's graph, so no
  line runs back across the plot from one stroke to the next. A tab change
  ends a press held on a chip or on QUANTITY.
- Opening another file ends the comparison. A compared file deleted from
  the card while it shows stays drawn from memory, and the list does not offer it;
  DELETE on LOGS' list empties the row that holds it.

The CSV (comma-separated values) reader accepts decimal commas or points,
a units row and rows of different lengths. The import view shows its
interpretation before plotting. Reached by MORE > COLUMNS, it keeps the
plot's columns selected. Opened for a file no kind matches, it selects up
to 4 numeric columns: in a file with a numeric `pulse` column `pulse`,
`angle`, `current` and `voltage` first, then other numeric columns; in
any other file its first 4 numeric columns.

Each numeric column shows its minimum and maximum. It uses one decimal
place below 1000 at both ends, otherwise none: `11.9..12.6V` or
`2392..14639rpm`. If the range exceeds its 17-glyph box, decimals are
removed (`-999.9..-999.9mOhm` becomes `-1000..-1000mOhm`). Longer ranges
are clipped at the box edge.

A row ends at line feed (LF, 0x0A). Text after the final LF is treated as
an incomplete row, even if all fields are present: a number could have
been cut from `9554` to `95`. It is excluded from row counts, statistics
and plots. ROWS uses the warning colour and import shows
`INCOMPLETE LAST ROW. SKIPPED.` This also drops the final row of another
program's file if it omits the ending LF. Spaces, tabs and carriage
returns (CR) after the last LF do not count as a row.

The bench records runs in two card folders, using a run-type prefix and
a number from 001 to 999. It creates missing folders one level at a time
on the first write. The table shows defaults; choose others with Auto log
folder and User log folder under [Setup](Screens-setup.md#setup) > SD CARD:

| Folder | Name | Run |
| --- | --- | --- |
| `BENCH/LOGS` | `SERVOnnn.CSV` | one switch to ARMED from SERVO's LIVE, SWEEP or RUDDER; a run of SERVO or PLANE starts none ([Servo](Servo.md#labelled-servos-filing)) |
| `BENCH/LOGS` | `MOTORnnn.CSV` | one switch to ARMED from MOTOR & ESC's ARM or a stick run on its PROGRAM |
| `BENCH/LOGS` | `SUPPLnnn.CSV` | one switch-on of the SUPPLY output while the bench is SAFE |
| `BENCH/LOGS` | `RSRVnnn.CSV` | one ARMED time of the servo node, a row a window packet, 57 columns ([format](Servo.md#log)) |
| `USER/LOGS` | `ATESTnnn.CSV` | one AUTOMATIC TEST; its report is `ATESTnnn.TXT` |
| `USER/LOGS` | `LIMITnnn.CSV` | one LIMIT RUN, a row a judged position ([format](Servo.md#installed-mechanical-limit)); its report is `LIMITnnn.TXT`, alone for a run that judged no position or one of firmware 0.23.17 and older |
| `USER/LOGS` | `RUDDRnnn.CSV` | one AUTO end points run on RUDDER, a row a measure, 13 columns, `info` the last (9 from firmware 0.23.17 and older); its report is `RUDDRnnn.TXT` |
| `USER/LOGS` | `RSRVnnn.CSV` | one manual log of SERVO NODE's LOG, START LOG to STOP LOG |
| `USER/LOGS` | `NTESTnnn.CSV` | one run of SERVO NODE's TEST, a row a window, 8 columns and 4 a channel ([format](Servo.md#test)); its report is `NTESTnnn.TXT` |

`RSRVnnn.CSV` and `NTESTnnn.CSV` have no `info` column; firmware 0.24.0
and older do not read an `RSRVnnn.CSV` (57 columns, they take 32 or fewer).
LOGS has no preset for `NTESTnnn.CSV`: it opens with the import view's
choice. Each of the six other kinds ends in
a text column `info`: the run's own
description on the first data row, empty on every other row. It holds
`key=value` pairs joined by `&`, in the order of the table:

```text
dut=MG90S&note=greased&date=2026-11-24T10:31&fw=0.24.2-rc4
```

| Key | Value | Files |
| --- | --- | --- |
| `dut` | DUT name from the SERVO lists, up to 23 characters | `SERVO`, `ATEST`, `LIMIT`, `RUDDR` |
| `note` | Run note from the SERVO lists, up to 23 characters | all six |
| `date` | the panel's local date and time at the run's start, `YYYY-MM-DDTHH:MM`; left out while the clock is unset | all six |
| `fw` | the panel's firmware version | all six |
| `servo` | the profile's TYPE | `ATEST`, `LIMIT`, `RUDDR` |
| `meter` | the meter of the current: an INA3221 channel, `PDMINI` or `MODEL` | `ATEST`, `LIMIT`, `RUDDR` |
| `angle` | the angle source, `AS5600`, or the IMU or the angle node with its axis (`IMU X+`, `NODE Y-`) | `ATEST`, `LIMIT`, `RUDDR`, with an angle source |
| `id` | the labelled servo's id, up to 23 characters ([Servo](Servo.md#labelled-servos-filing)) | the files of a labelled servo's folder |
| `line` | the angle is about the hinge line this many degrees from the axis `angle` names, `-12.3` ([Planes](Planes.md#where-the-node-sits)) | `RUDDR` of a plane's batch |

On the last row of a run cut short, `info` holds the key `end`: the
report's reason in English, `end=STOP` for a pressed STOP and
`end=ERROR LIMIT` for an error with its site ([Events](#events-in-a-run-file)).
`ATEST`, `LIMIT` and `RUDDR` have it. Where the row is the first one too, it
follows the description, and is left out where the cell would pass 207
characters. LOGS, the comparison and the log viewer show the cell in the
table and read no figure from it, those of firmware 0.24.0 and older
included. A file without the key is of a run that reached its end or ended
as FAIL, or whose cell had no room, or of such a firmware; the report names
the end of each.

A key with an empty value is left out. Inside a value each `&`, `=`, `;`,
`"` and control character is written `_`: `MG90S "2"` reads back as
`MG90S _2_`. LOGS takes `info` as a text column and plots none of it. A file
of firmware 0.23.17 and older has no `info` column. Firmware 0.23.18's LOGS
reads every new file but a SERVO file with three INA3221 groups: 27
columns, one past the 26 it takes. Firmware 0.23.17's LOGS takes 25
columns and refuses the MOTOR file with three groups as well.

The name follows the screen that armed the bench: an arm that asks for the
throttle outputs writes `MOTORnnn`, an arm that asks for the surfaces writes
`SERVOnnn`. An IOmcu older than protocol 4.18 arms the throttle outputs with
every arm; a switch to ARMED from SERVO still writes `SERVOnnn.CSV`.

A run's name may carry a label behind its number: `MOTOR042_kv1200.CSV`.
[RENAME LOG](#rename-log) on Motor & ESC writes one; FILES and a computer
may too. The label follows one `_` and holds 1 or more bytes, full stops
and further `_` included. Behind a five-letter prefix it holds at most 46
bytes, so the whole name stays within the 59 bytes FILES takes. A labelled
name is the same run as its plain name: it keeps its number, its kind and
its place in the list, and the next run takes one above it.
`MOTOR042kv.CSV`, `MOTOR042_.CSV` and `MOTOR0420_x.CSV` are not runs.

Two switches on [Setup](Screens-setup.md#setup) > SD CARD decide what is written. Auto logs
OFF writes nothing to `BENCH/LOGS`; switched off during a run, it ends that
run's file. User logs OFF writes nothing to `USER/LOGS`; a test keeps the
state it started with. Both are ON by default. The fault log,
`BENCH/RCBENCH.LOG`, is written whatever the switches say.

Changing a folder under [Setup](Screens-setup.md#setup) > SD CARD affects the next file.
An open run or test finishes in its original folder; the next uses numbers
from the new folder. Both log types may share one folder and one number
sequence across all eight names.

USER and BENCH list the configured folders. Files in other
folders stay on the card but are not listed there. Selecting that folder
again restores them to the list.

Firmware 0.21.0 and older wrote every run to the card's root as
`BENCHnnn.CSV`, `ESCnnn.CSV`, `SERVOnnn.CSV` with its `SERVOnnn.TXT` (a
servo test) and `SERVOnnn.TXT` alone (a limit run). Those files stay where
they are and stay readable: nothing moves them, and the ROOT tab lists them.

Each folder has one number sequence across all run prefixes. The next
run takes the highest existing number plus one, so `SUPPL041.CSV` and
`SERVO042.CSV` in `BENCH/LOGS` are followed by `MOTOR043.CSV` or
`SUPPL043.CSV`. A number used by a CSV, TXT or folder name is occupied.
The panel scans the folder on its first write after startup, then caches
the next number. Before using it, it checks all 16 possible names
(8 prefixes with CSV and TXT), skipping files created in the meantime.
It never overwrites one or fills a lower gap left by deletion. A number
with a name the card does not look up, asked twice 100ms apart, is stepped
over; the third such number ends the attempt with `The card does not read: this run is not recorded. Insert it again.`

A folder containing number 999 accepts no further run, even with lower
gaps. The band reports `The card takes no file: run not recorded. Check its lock slider, or delete files in FILES.`
or, for a test, `No card: the servo test is not recorded. Insert one, then start again.` A present
but unmountable card gives `The card is not FAT32 or exFAT: test not recorded. Format it on SETUP > SD CARD.`
or `The card does not read: the servo test is not recorded. Insert it again.` If a folder cannot
be created because a file occupies its name or the card is full or
write-protected, the message is
`No folder BENCH/LOGS on the card: run not recorded. Check the card.` After a failed run,
the panel rescans next time, allowing a deleted highest number to be reused.

LOGS lists CSV runs and recognised reports. DELETE on a run also removes
its matching report. A report is a `.TXT` with a run name, identified by
`log_report_number()`, the same rule FILES uses. Examples are `ATESTnnn.TXT`
with or without `ATESTnnn.CSV`, `LIMITnnn.TXT` with or without
`LIMITnnn.CSV`, and root-level
`SERVOnnn.TXT` from firmware 0.21.0 or earlier. Other `.TXT` files are
not listed. A CSV and its report are separate rows, CSV first: OPEN
imports the CSV or opens the report in the [text viewer](#the-text-viewer).
Entries are ordered by descending run number across prefixes, reports
by their own number: `LIMIT044.TXT`, `MOTOR043.CSV`, `SERVO042.CSV`,
`SERVO042.TXT`, then `SUPPL041.CSV`.

![A LIMIT RUN's report opened from LOGS in the text viewer](img/logs-report.png)

OPEN on a report opens it in the [text viewer](#the-text-viewer) on
FILES, read-only. The band's title reads FILES; the home tag returns to
LOGS, with the report chosen on the list again. A report over 1MiB stays
on the list, and the footer says
`Over 1MB: too large to open. Download it over Wi-Fi.`

![The ROOT tab with the runs of an older firmware](img/logs-root.png)

Four header tabs choose the folder: ROOT for the card root, USER for
User log folder (default `USER/LOGS`), BENCH for Auto log folder
(default `BENCH/LOGS`), and PLANES for the [planes](Planes.md). Tapping a tab loads its first page. Tabs work
without a card: the selection changes, the box shows
`No card. Insert one and tap RESCAN.` with the tab's explanation, and the
panel checks for a card again as RESCAN does. A present card that cannot
mount instead shows `Card is not FAT32 or exFAT: SETUP > SD CARD > Format card.`
or `Cannot read the card. Check it on a computer, then tap RESCAN.`
([The SD card's format](#the-sd-cards-format)).

The header names the folder, such as `BENCH/LOGS`, except on ROOT. The
card name, for example `UNITEST`, is right-aligned at the list edge or
left of PREV when pagination buttons are present. An empty folder shows
its reason and accepted names: `No .csv files in BENCH/LOGS.`, or
`AUTO LOGS OFF on SD CARD.` when disabled. The DELETE dialog hides these
tabs. An opened file remains associated with its original tab and folder
in import and plot views, regardless of later tab selection.

![A plane's batches](img/logs-batches.png)

PLANES lists one folder a plane, `Planes/<plane>`. OPEN enters it, with its
batches on top, the latest first. OPEN on `batch_NNN.csv` shows that batch's
[summary](Planes.md#the-end) on the PLANE screen, OPEN on `plane.csv` the plane;
both need the bench SAFE. They open with the supply on or a servo node ARMED as well: the
summary drives nothing. When PLANE holds another plane with unsaved changes, it
asks first. UP, the home tag or another tab leave the folder. DELETE removes a
batch's file and is not offered for `plane.csv` or a folder.

LOGS loads 48 entries per page from a folder of up to 999 runs. Numbered
runs and reports come first, highest number first, then the runs of a
servo's folder, kind by kind (`limit run`, `rudder auto`, `automatic test`,
`servo run`), each kind's highest number first, followed by other files
sorted by name. Within each page, the newest numbered run is on top.

"Newest" refers to the filename number. Dates depend on the panel clock,
which starts unset after power-on and is set by NTP (Network Time Protocol)
on the home network
([PANEL: Time zone and the clock](Screens-setup.md#panel-time-zone-and-the-clock)). Files
written before the clock is set carry a 1980 date.

![A full card of 999 runs and one other file on its fourth page](img/logs-pages.png)

Folders with more than 48 files show PREV and NEXT in the header. The
file heading gives the current range, such as `FILES 145 TO 192 OF 1000`,
and on a single page the whole list, such as `FILES 1 TO 7 OF 7`; an
empty folder reads `FILES`. PREV is disabled on the first page and NEXT on the
last. Pages contain groups of 48 counted from the top. If fewer than
48 entries precede the displayed page, PREV loads the first page.

New runs recorded while a later page is open appear on page 1. Going back
with PREV from page 3 or later then skips as many entries as were added.
NEXT from page 1 shows them; page-range numbers reveal the shift.

Each page load scans the folder once, retains its 48 entries and counts
the rest. Only one page is kept in memory. The scan runs on the drawing
and touch task. For 999 runs, selection takes about 2ms on an x86-64
desktop (measured). Panel selection is estimated at 20 to 40ms. The
directory read is estimated at 63 sectors of 512 bytes, about 25ms at the
card's 20MHz SPI (Serial Peripheral Interface) clock, or 125 sectors and
50ms with one report per run. Neither panel estimate is measured. With
reports, the folder can list 1,998 entries; selection time for that count
is unmeasured. Entry sizes come from the same directory scan.

The list scrollbar is 56px wide, about 8.4mm at the assumed, unmeasured
pixel pitch of 0.150mm. Its thumb represents visible rows relative to the
current page and scrolls only within that page. Tap the track to center
the thumb under the finger, or drag the thumb.

LOGS rereads the card whenever opened from the menu or its tab. It loads
the selected folder's first page and selects its newest run, including
runs recorded while LOGS was closed, without RESCAN. If the panel wrote
a file since the last visit, LOGS selects that file's tab. Otherwise it
retains the previous tab, or BENCH after restart. An import or plot view
left open stays open with the refreshed list behind it.

RESCAN rereads the current page. On page 1 it starts from the top,
including newly recorded runs. On later pages it starts at that page's
first entry, even if the file has since been deleted. If the folder has
become shorter than that position, it shows the last page. Reads select
the page's newest numbered run at the top, or nothing when there is none.

DELETE rereads the page in the same way but preserves scrolling and
clears selection. DELETE and OPEN stay dimmed until a row is selected.
Deleting the only file on the last page displays the preceding page.

The header names the card by its volume label, read once when the card is
mounted. A card without a label shows the product name the card reports
(for example `SC16G`), and a card that reports neither shows `SD CARD`.

Inserting, removing or swapping a card is detected on the next RESCAN,
LOGS opening, page load or OPEN, without restarting
([The SD card's format](#the-sd-cards-format)). Header, list and empty-list
messages then reflect the inserted card. A new card starts on page 1;
an empty slot shows `No card. Insert one and tap RESCAN.`

OPEN and DELETE act only on the card from which the page was read.
An import or plot also rereads only its original card. A swap refuses
these actions: `Cannot open <name>. Tap RESCAN.`, no deletion, and no change to the
replacement card. Every mount restarts the viewer at page 1. Cards remain
distinguishable even if their labels match, or they are unlabelled cards
of the same model with identical header names.

Use two fingers on the plot to zoom or pan: spread to zoom in, pinch to
zoom out, move both together to pan. The view stays where released;
a bar below the plot marks its position within the run. The narrowest
view has 8 samples and the widest covers the run. One finger or `<` and
`>` moves the cursor. Moving it beyond a zoomed edge carries the view
along. BACK returns to the file list, or to the import view when its PLOT
opened the plot.

The plot spaces rows evenly by row number. Labels and cursor readout use
the file's time column relative to its first row; header duration is last
time minus first time. Missing rows therefore appear as jumps in the
reported times, without wider gaps on the plot. Current ARMED-run files
use elapsed wall time. Files from firmware 0.15.0 or earlier understate
run duration (see Motor & ESC, the CSV file).

The time column is a column named as time, then one with `time`, `zeit` or
`elapsed` in its header, then a first column that only rises. Its unit is
the header's unit, in brackets or after an underscore (`time_ms`, `t_us`,
`elapsed_s`), else a guess from the span of its values. A rising first
column named as a counter (`step`, `row`, `index`, `sample`, `count`, `n`,
`#`) is not a time column: `RUDDRnnn.CSV`, which starts with `step`, plots
against the row index, and the cursor reads the row. The plot's header
line gives the name, the rows, the duration and the sample rate
(`MOTOR001.CSV   400 ROWS   4.00s   100Hz`); for a file without a time
column it gives the name and the rows (`RUDDR012.CSV   6 ROWS`).

SETUP > PANEL > One finger pans, off by default, allows single-finger
panning when zoomed in. Moving more than 10px from the starting point
drags the view sideways while keeping the sample under the finger.
Movement within 10px selects a value normally. Panning leaves the cursor
unchanged. With the whole run visible, one finger moves the cursor instead.
A second finger starts zooming.

A button or a row on LOGS takes a tap. It acts when the finger that pressed
it lifts inside it, having been no more than 8px from the press in x and in
y. A vertical drag of more than 8px on the file list or on the column list
scrolls it and selects nothing. On those two views one finger at a time
presses; a second finger does nothing.

DELETE asks before removing the selected file. Its dialog names the file
and size; only pressing and releasing DELETE within that dialog confirms.
CANCEL or leaving closes it without deletion. An open logger file cannot
be deleted. While the bench is ARMED or a run is being logged, DELETE is
grey and deletes nothing, as every write in FILES: a tap on it shows
`The bench is ARMED, the card is read-only: DISARM first.` or
`A run is being logged, the card is read-only: wait for its end.` in the footer. A switch to
ARMED or a run that starts while the dialog is open refuses its DELETE with
the same line. Deleting a file also drops it from open import or plot views.

The logger scans numbering at the first run after startup and after a
run file cannot be opened, otherwise continuing its remembered sequence.
A deleted number can be reused only if it exceeds all remaining run
numbers at that scan.

![The DELETE question](img/logs-delete.png)

Runs are committed to the card every 20 rows or 1000ms, whichever comes
first. A power cut loses uncommitted rows and those queued between the
control and card tasks: under 1.0s while the card keeps up, or 84 rows
(4.20s at 20Hz) with a stalled card and full queue. The rest remains
readable. A partial final row has no LF and is skipped on import
(see [Logs](#logs)).

The card has its own write task. An SD (Secure Digital) card may take
250ms for a write, longer than the safety-heartbeat task's 150ms ceiling.

<a id="the-cards-messages-in-a-run"></a>

Nine messages say what a card did to a run. Each appears on the band:

| Message | What happened |
|---|---|
| `No card: this run is not recorded. Insert one, then arm again.` | nothing is mounted, so the run was never opened |
| `The card is not FAT32 or exFAT: run not recorded. Format it on SETUP > SD CARD.` | the card in the slot holds no FAT volume, so nothing is mounted ([The SD card's format](#the-sd-cards-format)) |
| `The card does not read: this run is not recorded. Insert it again.` | the card would not list or look up a name, so a run number could not be chosen, or the card in the slot does not mount |
| `The card takes no file: run not recorded. Check its lock slider, or delete files in FILES.` | no run number could be created |
| `The card is too slow: run not recorded. Use another card.` | every row was dropped, so there is no file for this run at all |
| `The card was too slow: the recording has gaps. Use another card.` | some rows were dropped; the file's time column shows where |
| `The card takes no more data: the recording stopped here. Check the card.` | a write failed mid-run; every later row is rejected. A card taken out during the run is found at this failure: the file is closed at once, the run goes on unrecorded, and the run's close says nothing more |
| `The card stopped taking data: the end of this run is missing. Check the card.` | the same failure, said again when the run closes |
| `The card failed at the last write: the end of the log is missing. Check the card.` | the close failed, so the rows since the last commit are not in the file |

The first five messages mean no run file was created. The last four mean
a file exists with missing or incomplete data. A failed write or close
is an error: the bench switches to SAFE and the supply off
([Safety, Errors](Safety.md#errors)).

LOGS omits runs still being written. Their directory size can reflect
only the last committed length until close, making an open run look
finished if it were listed.

### GRAPH on the result cards

![GRAPH beside a LIMIT RUN's report](img/servo-limrun-pass.png)
![GRAPH right of TOLERANCE on RUDDER AUTO](img/servo-rudder-auto-graph-rbmod.png)
![GRAPH left of RENAME LOG on MOTOR & ESC](img/motor-graph.png)
![GRAPH right of RESET PEAKS on SUPPLY](img/supply-graph.png)

GRAPH (German `GRAFIK`) opens LOGS with the last run's CSV in the graph.
Five cards carry it, for the last run since power-on:

| Card | Where | The file |
| --- | --- | --- |
| LIMIT RUN | flush right beside the report's line, 96 x 40px; that line takes two rows | `LIMITnnn.CSV` in `USER/LOGS` |
| RUDDER AUTO | right of TOLERANCE on its row, 90 x 48px | `RUDDRnnn.CSV` in `USER/LOGS` |
| TEST | at the file's line in the run's box, 96 x 36px, until CLOSE | `ATESTnnn.CSV` in `USER/LOGS` |
| MOTOR & ESC | left of RENAME LOG, 110 x 40px from x 331 | the MOTOR log closed last |
| SUPPLY | right of RESET PEAKS in CONTROL, 84 x 48px | the SUPPL log closed last |

The key is hidden before the first run, for a run started with User logs
OFF, for a run the card took no file for, and for a LIMIT RUN that judged
no position (its report alone). It is grey while the bench is ARMED and
while the run's file is still open: the run goes on, its last lines or its
END wait for the logger, or a log is open on MOTOR & ESC and SUPPLY. A tap
on the grey key opens nothing and says why: in the card's first line on
LIMIT RUN, RUDDER AUTO and TEST, in the alert band on MOTOR & ESC and
SUPPLY.

The key reads the file from the folder it was written to. A User log
folder or Auto log folder changed under SETUP > SD CARD after the run
applies to the next run; this run's key still opens the file in the old
folder. The list behind that graph shows the tab's new folder.

| Text | When |
| --- | --- |
| `Bench ARMED. Switch to SAFE to open the graph.` | the bench is ARMED |
| `The run is still being written: wait a moment.` | the run's file is still open |
| `LIMIT013.CSV is not on the card. Tap another file in LOGS.` | the card in the slot is not the one the run wrote to, or the file is renamed or deleted |

A tap on the live key leaves the card for LOGS on the file's tab with the
file open, in the graph for a file a preset matches. Leaving the card
switches the bench to SAFE, as every way out of a bench screen does. The
home tag on that graph returns to the card, whose result still shows. LOGS
entered later from its tile shows its list. The graph drives no output
and shows no target. The key acts on the release of the finger that
pressed it, over the key; a second finger elsewhere and a release slid
off onto the band open nothing.

### The SD card's format

The panel mounts FAT12, FAT16, FAT32 and exFAT (extended File Allocation
Table) cards. The volume can occupy the whole card or the first of the
4 primary MBR (master boot record) partitions with a supported format.
The panel reads and writes long file names of up to 255 characters.

| Card | Size | Format out of the box | On the panel |
| --- | --- | --- | --- |
| SDSC (SD Standard Capacity) | up to 2GB | FAT12 or FAT16 | mounts |
| SDHC (SD High Capacity) | 4GB to 32GB | FAT32 | mounts |
| SDXC (SD eXtended Capacity) | 64GB to 2TB | exFAT | mounts |
| SDUC (SD Ultra Capacity) | over 2TB | exFAT | does not mount |

Not supported:

- a card partitioned GPT (GUID Partition Table; GUID: globally unique
  identifier) instead of MBR;
- a volume over 2TiB;
- NTFS (New Technology File System), ext4, HFS+ and APFS.

A card with an unsupported partition scheme, volume size or file system
does not mount. [SETUP > SD CARD > Format
card](Screens-setup.md#sd-card-format-card) gives it a format the panel reads.

To format a card on a computer, use the SD Association's SD Memory Card
Formatter. It uses an MBR partition table, with FAT32 up to 32GB and exFAT
from 64GB. Alternatively:

- On Windows, select FAT32 or exFAT in the format dialog.
- On macOS, use Disk Utility's Erase command with Scheme
  `Master Boot Record` and Format `MS-DOS (FAT)` or `ExFAT`.
- On Linux, use `sudo mkfs.vfat -F 32 /dev/sdX1` or
  `sudo mkfs.exfat /dev/sdX1` for the card's first partition at
  `/dev/sdX1` on a `dos` partition table.

Formatting erases the card. The panel checks for a card at startup,
on RESCAN, when LOGS opens, when its page or tab changes, on OPEN,
at the start of a run or servo test, and on the servo programmer actions
listed in [Servo programmer](ServoProgrammer.md). It does not check on
every frame.

To check a mounted card, the panel sends one SEND_STATUS (CMD13) command.
If the card does not answer, the panel treats it as removed or swapped,
releases its volume and mounts the card in the slot. It first closes any
open files on the old card, such as a run being recorded or a Wi-Fi
download. Until the last file closes, the slot is reported as empty.

A failed read triggers the same command. If the card answers but its reads
fail, it is reported as unreadable. The panel attempts to mount it once
per check, without retrying in a loop. Each screen that needs a card
shows the slot's state:

| Slot | [Splash](Screens.md#splash), SD card line | LOGS | Run on the band |
|---|---|---|---|
| empty | `no card` | `No card. Insert one and tap RESCAN.` | `No card: this run is not recorded. Insert one, then arm again.` |
| a card with no FAT or exFAT volume: NTFS, GPT or not formatted | `not FAT32/exFAT` | `Card is not FAT32 or exFAT: SETUP > SD CARD > Format card.` | `The card is not FAT32 or exFAT: run not recorded. Format it on SETUP > SD CARD.` |
| a card that does not mount for another reason, or answers and fails a read: a read error, a card that does not finish its start-up | `unreadable` | `Cannot read the card. Check it on a computer, then tap RESCAN.` | `The card does not read: this run is not recorded. Insert it again.` |

The panel's console identifies the result and its underlying error code:

- `I storage: SK64G mounted, exFAT, 61002 MB` includes the mounted card's
  format.
- `I storage: no card (ESP_ERR_TIMEOUT)` reports an empty slot.
- `W storage: card holds no FAT volume (FatFs 13): format it FAT32 or exFAT`
  reports an unsupported file system.
- `W storage: mount failed: FatFs <n>` or
  `W storage: mount failed: <ESP-IDF error name>` reports another mount
  failure.

For a removed or swapped card, the console shows
`I storage: card gone (check: FatFs 3)` without an ESP-IDF E line. The
next line describes the card in the slot. If the card answers but a read
fails, it shows `W storage: card answers and does not read (walk: FatFs 1)`.
If a card is removed during a run, the next failed write detects it;
ESP-IDF logs that write's E lines (`sdmmc_cmd`, `diskio_sdmmc`) before
`I storage: card gone`.

A card that starts but does not mount is started a second time to obtain
the FatFs error. This adds one card startup to each failed mount attempt;
its duration is not measured. It adds no startup to a successful mount.

File sizes use 64 bits. An exFAT file of 4GiB or more therefore appears
with its size, such as `8.00GB`. OPEN reads files up to 2GiB minus 1 byte.
A larger file stays in the list, including a FAT32 file of 2GiB to 4GiB
minus 1 byte; OPEN reports
`BENCH001.CSV is 2GB or more: open it on a computer.`

Sizes on the panel and on the Wi-Fi page use binary units: 1kB is 1,024
bytes, 1MB is 1,024kB and 1GB is 1,024MB. This holds for the list sizes and
for the limits in the messages: `1MB` there is 1MiB (1,048,576 bytes), `2GB`
is 2GiB and `4kB` is 4KiB (4,096 bytes). [WI-FI](Screens-setup.md#wi-fi) lists and downloads files of any size the card
supports.

### Browser log viewer

The [log viewer](https://subtilitas.github.io/rcbench/logs/) is a web
page that plots a run file on a computer: a `.CSV` file picked or dropped
on it, read in the browser and uploaded nowhere. It reads by the panel's
rules (`viewer/src/reader`): the delimiter, the decimal form, the time
column, the kind of run and the columns it shows first are LOGS' own, and
its unit tests hold every figure of the reader to the C reader's for the
same files. A MOTOR, SERVO, SUPPLY or AUTOMATIC TEST file shows one lane a
column over the run's time, each lane on its own scale, with a cursor,
zoom down to 8 rows and the gaps where rows are missing; any column can be
switched on, and a table lists each column's value at the cursor and its
minimum, maximum and mean in view. CURSOR sets a second cursor: the page
then gives every column's value at A, at B and the difference, the time
between them with its reciprocal as a frequency, the figures over the rows
between them, and a current's charge, energy and mean power, by the panel's
rules. It reads up to 1,000,000 rows of up to
64 columns. A LIMIT RUN and a RUDDER AUTO file are drawn over their pulse
(RUDDER AUTO's STEPS over the step) with the panel's traces and markers,
and a SERVO run can be drawn against its pulse (X AXIS). Up to 4 files of
one kind compare as on the panel: a colour, a line pattern and a number a
file, a legend chip a file that switches it off and on, one scale a lane
over all files and the matched range under the x axis. TABLE holds the
figures of LIMIT RUN, AUTOMATIC TEST and SERVO files, computed by the
panel's definitions and held to the host suite's figures by the viewer's
tests: each file's value and its difference to file 1. SAVE PNG writes the
graph, with both cursors and their figures, as a PNG file 1280px wide ([viewer/README.md](../viewer/README.md)).
OPEN FOLDER shows a plane's [batch](Planes.md#9-read-the-summary) from the
card, and its runs from there.

## Files

![FILES with 4 numbers: left pane, right pane, COPY, OPEN](img/menu-files.png)

With FILES you tidy the SD card without a computer. You see one folder on the left
and one on the right. **What you need:** an SD card in the panel.

**How to copy a file:**

1. Tap LOGS, then FILES at the top.
2. On the right, open the folder the file should go to: tap it twice. The button above
   it goes back one folder.
3. Find the file on the left and tap it.
4. Tap COPY. After that the file is in both folders.

**What you can do here:**

- **OPEN:** read and change a report or a text file.
- **COPY, MOVE:** put the chosen file into the other pane.
- **RENAME:** give it a name that you find again.
- **DELETE:** delete the chosen file. The panel asks first.
- **NEW:** create a folder or an empty text file.
- **INFO:** see size and date.

If a folder reads FIXED, the RCbench needs it. It keeps its name and its place.

### FILES in detail

FILES displays the SD (Secure Digital) card in two panes. It copies,
moves, renames and deletes files, creates folders and empty text files,
and opens files in its [text viewer](#the-text-viewer). It shares a tab
strip with [LOGS](#logs). The home tag closes an open dialog or keyboard
before returning to the menu. FILES drives no output.

From the panes, a tab opens the other screen immediately. During a copy,
the progress dialog hides the tabs; use CANCEL or the home tag first.

![FILES](img/files.png)

Each 500px pane shows one folder, at x 8 or x 516. The left pane starts
at the card's root; the right starts in the User log folder (`USER/LOGS`
by default). The accent-coloured heading marks the active pane. OPEN,
RENAME, DELETE, NEW and INFO act in that pane; COPY and MOVE send its
selected entry to the other pane's folder. Tap a row to select it and
activate its pane. Tap the selected row again to open it.

Below the tab strip, each pane's header spans body y 52 to 100. Its
312px path button goes up one folder. At the root it shows the volume
label, or `SD CARD`, and has no action. PREV and NEXT (88 x 48px) appear
at the header's right when the folder contains more than 48 entries:

![The second page of a folder of 120 entries](img/files-paged.png)

The heading counts entries: `6 ENTRIES`, or `ENTRIES 49 TO 96 OF 120`
for a folder spanning several pages. It also counts excluded entries,
such as `+ 1 NOT LISTED`: names beginning with a full stop (`.DS_Store`,
`._RCBENCH.LOG`) and names longer than 63 bytes. A folder containing only
excluded entries is not empty, so DELETE refuses it.

The list shows 4 rows, each 44px tall at 48px pitch. Drag the list or its
56px scroll bar to scroll. Folders precede files, with each group sorted
by name. Each row shows an icon, name and right-aligned size (`512B`,
`14kB`, `7.0MB`, `8.00GB`; binary units, with 1kB equal to 1,024 bytes).
Below the name are the entry's kind and state:

| Kind | Entry |
|---|---|
| FOLDER | a folder |
| LOG | a CSV file in the Auto or the User log folder, and a run in a servo's folder: `limit run_000.csv` in `Servos/KST_X10-0000A` |
| REPORT | a `.TXT` report in either log folder, and a run's report in a servo's folder: `limit run_000.txt` |
| SERVO FILE | a file in `BENCH/KST/CONF` |
| ESC PROFILE | a `.JSON` file in `BENCH/ESC/CONF` |
| FAULT LOG | `BENCH/RCBENCH.LOG` and its older and temporary copies |
| CSV, JSON, TEXT | a `.CSV`, `.JSON` or `.TXT` file elsewhere |
| FILE | any other file |

| State | Meaning |
|---|---|
| FIXED | a folder used by the bench: the two log folders, `BENCH/ESC/CONF`, `BENCH/KST/CONF`, `BENCH/HITEC/CONF`, `BENCH/ESCW/CONF`, `BENCH/YGE/CONF`, `BENCH/PRINTER/CONF`, `BENCH/BALANCE`, `BENCH/SETUP`, `BENCH/LA` and their parent folders, including `BENCH` and `USER`. RENAME and MOVE are unavailable because they would move its contents away from the expected path. NEW can create these folders; DELETE can remove an empty one. Each writer recreates its folder before writing, and readers treat a missing folder as they would on a new card |
| FIXED | `Servos` and each servo's folder in it, named by the servo's id (`Servos/KST_X10-0000A`, any case). RENAME, MOVE and DELETE are unavailable, DELETE also on an empty folder: the folder's name is the id on the servo's label, and the highest id folder is the count of ids handed out. A folder in `Servos` that is no id (`Servos/notes`) and every file in a servo's folder are not FIXED |
| LOCKED | the programmers' records, `BENCH/KST/CONF/KST.TXT`, `BENCH/HITEC/CONF/HITEC.TXT` and `BENCH/ESCW/CONF/ESCW.TXT`, plus their `KST.NEW`, `HITEC.NEW` and `ESCW.NEW` files while being written. Only INFO is available |
| WRITING | a file open in the logger. Only INFO is available |

The fault log accepts COPY and DELETE only with the IOmcu link up and
no fault-log write pending. With the link down, the panel writes to it
every 5s.

ESC signal-wire backups in `BENCH/ESCW/CONF` use names such as
`ESCW001-AM32.TXT`, following `ESCWnnn-<firmware>.TXT`
([Backup names](EscWire.md#backup-names)). FILES can delete any of them.
The programming session's own FILES list protects backups saved during
that session.

The row of buttons spans body y 388 to 436 and ends on the screen's
footer. RESCAN (140 x 48px) is at the left, as on [Logs](#logs), followed
by COPY, MOVE, RENAME, DELETE, NEW, INFO and OPEN (118 x 48px each). OPEN
is at the right margin; buttons are 6px apart.

The footer under the panes reads `[FILES] [ ] [OPTIONS]`
([The footer and the settings list](Screens.md#the-footer-and-the-settings-list)).
OPTIONS opens the SD CARD list of [Setup](Screens-setup.md#setup); its home tag returns
here. The text viewer, the editor, the keyboard, INFO and the questions
keep the full body and show no footer.

Labels use the 10 x 20 font with at least 4px on either side. German
AKTUALISIEREN occupies 130px and VERSCHIEBEN 110px. Unavailable buttons
are dimmed. Tapping one explains the refusal in the two-line message area
above the row of buttons, using the 12 x 24 font.

| Button | What it does |
|---|---|
| RESCAN | checks the slot, rereads each pane's current page and selects its newest run; see [RESCAN](#rescan) |
| COPY | copies the selected file into the other pane's folder; folders cannot be copied |
| MOVE | moves the selected file or folder into the other pane's folder |
| RENAME | opens the keyboard with the entry's name |
| DELETE | asks for confirmation; deleting a run's CSV also deletes its report, in a servo's folder too; a folder must be empty; nothing in a plane's folder that a cut RENAME left under two names, whose RENAME and MOVE are refused too ([The files](Planes.md#the-files)) |
| NEW | offers FOLDER or TEXT FILE, then the name keyboard; a new text file is empty |
| INFO | shows the entry's name, folder, kind, size or entry count, time and rule |
| OPEN | enters a folder, opens a recognised log CSV in LOGS, or opens another file in the text viewer, subject to the limits below |

A CSV listed by LOGS in one of the folders of ROOT, USER and BENCH
opens on that folder's [Logs](#logs) tab: a run file the bench wrote in
the plot, any other CSV in the import view. A CSV in any other folder,
a servo's folder or one made with NEW, opens in LOGS, read from that
folder: an ARMED run's `servo run_nnn.csv` on the BENCH tab, every other
CSV on the USER tab. A run file the bench wrote opens in the plot there
too, any other CSV in the import view. The folder's path takes up to 31
characters, `USER/LOGS/` and a name of 21; a CSV in a longer path opens in
the text viewer. If it exceeds
2GiB minus 1 byte, LOGS shows its file list and the reason instead. If the
card was swapped after FILES listed it, nothing opens and the message is
`The card was taken out or swapped. Tap RESCAN.`

Other files, including reports, open in the [text viewer](#the-text-viewer).
Above 1MiB, OPEN is grey and reports
`Over 1MB: too large to open. Download it over Wi-Fi.` A file still being
written by the logger also has OPEN grey, with a message such as
`ATEST012.TXT is being written.` The servo programmers' records offer
only INFO.

COPY, MOVE, RENAME and NEW never overwrite an existing name. They refuse
with a message such as `NOTES.TXT is there already: choose another name.` A copy is first
written with `.NEW` appended to its name, then renamed when complete.
An interrupted copy therefore leaves no partial file under the final
name.

After each operation, the logger rescans its folders before creating
its next file. The next run therefore uses a number above any log copied
or renamed into a log folder. COPY and MOVE refuse a destination equal
to the entry's current folder, or inside the folder being moved:
`Both panes show this folder, or the target is inside it.`

### The text viewer

![A servo test's report in the text viewer](img/files-view.png)

The text viewer opens card files read-only through OPEN in FILES, or
reports through OPEN in [Logs](#logs). The home tag returns to the panes
if FILES opened the viewer, or to LOGS if LOGS opened it. Leaving FILES
also closes the viewer, unless the [editor](#the-text-editor) contains
unsaved text.

Files may contain up to 1MiB (1,048,576 bytes) and 65,536 line endings.
The card task loads the whole file in 16KiB chunks while the screen shows
`Reading the card.`

The header spans body y 4 to 52. It shows the folder and file name
(shortened at the front to `..` beyond 44 cells), size and READ-ONLY.
On the right, `LINE 23 OF 57` shows the top visible line and total line
count. A final line ending does not create an extra empty line.

Text occupies 1008 x 372px from body y 60: 18 rows of 92 cells in the
10 x 20 font, 20px apart. EDIT, the second footer button, opens the
[editor](#the-text-editor). SMALL at the left switches to the 8 x 16 font:
22 rows of 115 cells, 16px apart, useful for a report's step table. The
button then reads NORMAL. This choice applies to every file until the
panel restarts.

![The same report in SMALL, on its second screen](img/files-view-small.png)

Long lines wrap onto the next display row, marked `..` at its left.
A tab advances to the next multiple of 8 cells, stopping at the row's
end. Invalid UTF-8 bytes, control characters and NUL bytes beyond the
first 4KiB each appear as one `?` cell. Characters without a font glyph
also appear as `?`. An initial UTF-8 byte order mark is hidden.

LF, CR LF and a lone CR each end a line. Files using more than one form
show `MIXED LINE ENDS` in the footer.

Drag the text to scroll one row per 20px (16px with SMALL), measured from
the initial press. Movement of 8px or less does not count as a drag.
Dragging the 56px scroll bar places its thumb under the finger. Its
travel covers the file's lines and all their wrapped rows, from the first
to the last display page, even if the last page starts within a wrapped
line. Tapping the bar beside the thumb moves it to that point.

PAGE UP and PAGE DOWN (140 x 52px at the footer's right) move by one
display page of 18 or 22 rows. Each is grey at its corresponding end;
both are grey when all the text fits on screen.

Highlighting depends on the file extension: `.TXT` uses the bench's
report vocabulary, `.JSON` uses JSON syntax, `.CSV` uses CSV syntax, and
other files appear as plain text.

| Class | In a `.TXT` file | Colour |
|---|---|---|
| heading | line 1, and a line in capitals such as `SETTINGS IN FORCE` | accent |
| label | `Result:` or `Neutral =` from the line's start, within 24 cells | dim |
| OK | the report's PASS, in every language | OK green |
| FAIL | the report's FAIL, in every language | danger red |
| WARN | ABORTED, NOT MEASURABLE, not measured, not checked, not run, cut short, `--`, `[not loaded]` | warning |
| number with a unit | `6.00V`, `0.210A`, `400ms`, `333Hz` | the unit's colour: V and mV voltage, A and mA current, W power, rpm and Hz speed, others teal |
| comment | `#` to the line's end | faint |
| registers | `00: 1A 2B ...`, `checksum 9F3A77C1`, `journal=...` | dim |

Highlighting recognises the report writers' English and German terms.
A German report therefore keeps its colours on a panel set to English.

![A servo file of the KST programmer](img/files-view-kst.png)
![An ESC profile](img/files-view-json.png)

If a file cannot be displayed, the viewer explains why. Reasons include
`This is no text file: open it on a computer.`,
`More than 65536 lines: download the file.`, growth beyond 1MiB since listing, or a
card error such as
`The card was taken out or swapped. Tap RESCAN.` An empty file shows
`The file is empty.`

The viewer uses a 1MiB file buffer and a 256KiB line index, both in PSRAM
(pseudo-static random-access memory). The time to read 1MiB from a panel
card is not measured.

### The text editor

![A line typed into a report, the keyboard open](img/files-edit.png)

EDIT switches the viewer to the editor and opens the keyboard. Edits
change the text in panel memory; SAVE writes it to the card. The text
area holds 8 rows (10 with SMALL) in 1008 x 170px from body y 60. The
keyboard extends from body y 236 to the alert band, with 4 rows of
10 keys, each 93 x 56px and 6px apart. There is no separate digit row;
letters start on the top row.

The 3 character rows have four layers: lower case, capitals (`ABC`) and
two symbol pages. `123`, left of DEL, opens the first symbol page, with
0 to 9 on the top row and the 17 symbols `- / : ; ( ) = # " _ . , ? ! ' [ ]`.
There, `#+=`, left of Z, opens the second page with the other 15 symbols:
`$ % & * + < > @ \ ^` and `` ` { | } ~ ``. `abc` returns to the letters
from either page. Entering a digit takes 2 taps: `123`, then the digit.
DEL removes the character before the cursor.

The bottom row contains ENTER (2 keys wide), SPACE (4), `<-` and `->`
(1 each), and DONE (2). A key acts when the contact that pressed it is
released over that same key. A second contact is ignored while the
first remains down. The keyboard enters ASCII (0x20 to 0x7E); it can
display Ä Ö Ü ä ö ü ß but cannot enter them.

The cursor is a 2px bar in the accent colour before the insertion cell.
Tap the text to place it at the nearest cell on that row. A tap beyond
a line's end places it at that end; a tap below the last line places it
at the end of the text. `<-` and `->` move one character, treating CR LF
as one line ending. After each key, the text scrolls only as far as needed
to keep the cursor's row visible.

The header shows EDITING when the text matches the file on the card,
MODIFIED and a cyan `*` before the name when it differs, and `LINE 3 OF 59` for
the cursor's line.

ENTER uses CR LF if the file's first line ends with CR LF; otherwise it
uses LF, including in an empty file. The viewer's limits also apply to
the editor. A key that would exceed 1MiB enters nothing and the header
shows `The text has 1MB, no more fits: delete some of it.` At 65,536 line endings, ENTER does
nothing and shows `More than 65536 lines: download the file.`

DONE or the home tag closes the keyboard. The footer then shows SAVE,
REVERT and KEYBOARD on the left, PAGE UP and PAGE DOWN on the right,
and a three-line note in 8 x 16 between them. KEYBOARD reopens the
keyboard.

SETUP → PANEL → Keyboard transparency offers OFF (default), 25% and
50%. At 25% or 50%, the text area extends beneath the keyboard to body
y 432, as in the viewer. Rows 9 to 18 (11 to 22 with SMALL) show through.
Each pixel in a key or gap combines 25% or 50% of the text behind it
with the remaining proportion of the key or panel colour. Labels, each
key's top hairline and the keyboard outline remain opaque.

The cursor, text taps and PAGE UP/PAGE DOWN still use the 8 rows above
the keyboard. This setting affects only the editor keyboard. The name,
folder, search and Wi-Fi keyboards have their own text fields and stay
opaque. Values above 50% are not offered because the key edges would
fade into the text.

![A KST file saved with a comment: its checksum line is gone](img/files-edit-kst.png)

SAVE writes `<name>.NEW` in the file's folder, using 16KiB chunks on the
card task. It then deletes `<name>` and renames the new file to that name.
The note shows `<name> saved.` and the header shows the written size.

While saving, the text cannot change: keys enter nothing, REVERT and
the home tag wait, and DISCARD is grey in any pending question about
opening another file. A successful save closes that question and opens
the requested file. A failed save leaves the question open with DISCARD
available. When there are no edits, SAVE is grey; tapping it reports
`No changes to save.`

SAVE is unavailable while the bench is ARMED, a run is being logged or
the logger is writing the file. The note gives the reason, such as
`The bench is ARMED, the card is read-only: DISARM first.`, and preserves the edits. If the
bench switches to ARMED or a run starts during saving, the save stops
before its next chunk, removes `.NEW` and leaves the original file
unchanged. The note reports `Stopped, the bench switched to ARMED: DISARM, then start again.` or
`Stopped, a run is being logged: wait for its end, then start again.`

Removing the card during a save leaves the edits unsaved, with
`Not saved, the card was out or swapped: open the file again, these changes are lost.` If removal occurs between
deleting the old file and renaming the new one, the complete text remains
as `<name>.NEW` without a `<name>` file. Use RENAME in FILES to restore
its name.

SAVE replaces only the file originally opened. The editor retains its
CRC-32 (cyclic redundancy check) after loading and after each successful
save. This is also the ETag used by the Wi-Fi page's
[file API](Screens-setup.md#the-file-api). Before opening `.NEW`, the same save job
rereads the file on the card and calculates its checksum. Saving 1MiB
therefore first reads 1MiB; that read's duration is not measured. In the
step that removes the old file, the job compares the file's size with the
bytes it summed: a file that grew meanwhile, such as `BALANCE.CSV` with a
row the balance node's solve appended, is a changed file, stays as it is
and `.NEW` is removed.

If the file has changed or been removed, for example by the Wi-Fi editor
or an upload ([Browser writes](Screens-setup.md#browser-writes)), SAVE refuses to write.
The note says `<name> changed on the card since it was read.` The
UNSAVED CHANGES dialog shows
`<name> changed on the card since it was read. READ AGAIN discards your unsaved edits.`
above CANCEL, READ AGAIN and OVERWRITE (208 x 56px each).

CANCEL keeps the edits; another SAVE receives the same refusal. READ AGAIN
discards the edits and loads the card's file into the viewer. OVERWRITE
requires a 2s hold. Releasing early writes nothing and shows
`Hold 2s to overwrite.` on the alert band. Sliding off the button, using
the home tag or switching to ARMED cancels the hold without writing.

A completed hold authorises one save against the file version found by
the refused SAVE. Its checksum temporarily replaces the editor's expected
checksum, and the save job compares it before opening `.NEW`. Any further
change, including during the hold, causes another refusal and reopens
the dialog using the latest checksum. A removed file has no checksum:
OVERWRITE is dimmed, accepts no hold and does not recreate the file.

If writing the replacement fails, the original file and unsaved edits
remain. Another SAVE is refused until a hold completes. Any question
already open about opening another file remains open when this failed
save ends.

The viewer opens only files without a NUL byte in the first 4kB. SAVE
applies the same test. If editing moves a later NUL byte into that range,
the text remains unsaved and the note says
`Not saved: the text holds a character that is no text (NUL). Delete it first.`
REVERT restores the loaded file without repeating this test.

Text beyond 1MiB or 65,536 line endings is also left unchanged, with the
same limit message as a refused key. A file opened by FILES already fits
both limits.

A KST file begins with `KST servo configuration, format` and a number.
When written by the servo programmer, it contains a checksum line.
Saving an edited KST file removes every line recognised as a checksum
line by the programmer's reader: after any spaces or tabs, its first
word is `checksum` in any letter case, followed by a space, tab, `:`,
`=` or line ending.

The note says
`Saved without the checksum line. The servo programmer treats it as edited.`
The programmer then reads the file's value lines as a manual edit,
without checking a checksum ([Programmer](#programmer)). Saving an
unchanged KST file preserves its checksum. Files in `BENCH/ESC/CONF`
ending in `.json` and files in `BENCH/PRINTER/CONF` ending in `.prn` are read
at panel startup; saving one shows
`Saved. The panel reads it at its next start.`

![The question over unsaved changes](img/files-edit-unsaved.png)

With unsaved edits, REVERT or the home tag with the keyboard closed
opens UNSAVED CHANGES, with STAY and DISCARD (300 x 56px each). STAY, or
the home tag while that dialog is open, keeps the edits.

After REVERT, DISCARD restores the file as loaded or last saved and
keeps the editor open. After the home tag, DISCARD restores the same
text and returns to the viewer. The next home tag then returns to the
panes or LOGS, as it does in the viewer. Without edits, the home tag
returns to the viewer without asking.

OPEN from LOGS or FILES also asks before replacing unsaved text. DISCARD
opens the requested file; STAY keeps the edits and cancels that OPEN.

STOP stops the bench without closing the editor or discarding its text.
SAVE remains subject to the ARMED and logging restrictions above.
Leaving FILES by another route preserves an editor with unsaved text;
returning to FILES shows it again.

There is no per-key undo: DISCARD restores the whole file. For this, the
editor keeps the loaded file in a second 1MiB PSRAM buffer. The servo
programmer's journal `BENCH/KST/CONF/KST.TXT` cannot be opened. The fault
log `BENCH/RCBENCH.LOG` opens with EDIT grey; tapping it explains why.
The panel's supported typing rate is not measured.

### RESCAN

RESCAN checks the slot, then rereads each pane's current folder page,
one pane at a time. The first page is read from the folder's first entry,
so a new entry that sorts before the others, such as `ATEST001.CSV`
beside `SERVO` logs, appears on it. Later pages start at their own first
entry, as with PREV and NEXT. New entries before that point belong to
an earlier page.

RESCAN then selects each pane's newest file, the run written last:

- The newest file is the run log or report with the highest run number
  (`MOTOR043.CSV` before `SERVO042.CSV`, `LIMIT044.TXT` before both), as
  LOGS ranks runs. The entries carry no date: the panel stamps 1980 until
  NTP sets its clock, so the number in the name
  is the age. A labelled name such as `MOTOR042_kv1200.CSV` counts as run
  42.
- A run and its report share one number. The first by name is selected:
  `ATEST042.CSV` before `ATEST042.TXT`.
- Folders and files without a run number are never selected. A pane
  whose folder holds no run log or report keeps its selection.
- The rows stay in name order. The list scrolls the least that brings the
  selected row on screen.
- A newest file on another page brings that page: the one PREV or NEXT
  reaches from the page shown, pages 48 entries apart. A page that would
  start before the folder's first entry is the first page. Reading that
  page takes two more passes over the folder.

Returning to FILES rereads both panes as RESCAN does, without selecting
the newest file. Each pane preserves its position:

- If the folder's first entry was at the top, its first entry is at the
  top again, including a newly added one.
- Otherwise, the previous top entry stays at the top. If it has been
  removed, the entry at its sorted position takes its place.
- On the way back into FILES, and on RESCAN in a folder without runs,
  the selected entry stays selected if it is still on the page. If it
  was removed or moved to another page, nothing is selected, as after
  DELETE. MOVE and RENAME act without asking, so the selection never
  transfers automatically to another entry. Tap to select again.
- A removed page-start entry still defines that page's starting position;
  the page begins at the next entry. If nothing remains from that point,
  the pane shows the folder's last page.
- A page with fewer rows than before shows its last 4 rows, with no empty
  row below them.
- A folder removed on a computer shows `This folder is not on the card: tap RESCAN.`
  with no rows. The path button leads out of it.
- Without a card, both panes show `No card. Insert one and tap RESCAN.`
  A card inserted afterwards is treated as new; the panes restart at the
  root and the User log folder.

New entries appear in sorted order. RESCAN waits for any listing, INFO
or other job already underway: the card task handles one request at a
time.

### The write gate

FILES writes only while the bench is SAFE and no log file is open.
While ARMED or logging a run, COPY, MOVE, RENAME, DELETE and NEW are
dimmed. The message line reads `The bench is ARMED, the card is read-only: DISARM first.` or
`A run is being logged, the card is read-only: wait for its end.` Browsing, reading files,
INFO and RESCAN remain available, subject to the normal restrictions on
locked files and files being written.

![FILES while the bench is ARMED](img/files-armed.png)
![FILES while a test is logged](img/files-logging.png)

If the bench switches to ARMED or starts logging a run during a copy,
the copy stops before its next 16KiB chunk. It removes the partial copy
and reports `Stopped, the bench switched to ARMED: DISARM, then start again.` or
`Stopped, a run is being logged: wait for its end, then start again.`

### The boxes

![The DELETE question](img/files-delete.png)

The DELETE dialog is 700 x 280px, with CANCEL and DELETE buttons of
300 x 56px. It identifies the selected entry and its size. For a run's
CSV, it also names the matching numbered report if the current page
lists it. In folders with more than 48 entries, it names a possible
report on another page too, because the current page cannot confirm
whether it exists. DELETE removes the matching report whenever it is
present on the card.

![A copy under way](img/files-copy.png)

Copying, moving, renaming, deleting or creating an entry shows a progress
dialog if it takes longer than 0.25s. A copy shows a progress bar and the
bytes copied out of the total. CANCEL stops it before the next chunk
and reports `Cancelled.`

![INFO on a file](img/files-info.png)
![INFO on a folder](img/files-info-folder.png)

INFO opens an 800 x 420px dialog with CLOSE (300 x 56px). For a file, it
shows name, folder, kind, size, modification time and rule. For a folder,
it shows its entries, the total bytes of files directly inside it,
excluded entries, modification time and rule.

The time comes from the card, displayed in SETUP > PANEL's Time zone,
such as `2026-12-17 20:03`. A timestamp in 1980 appears as `not known`:
FAT (File Allocation Table) uses that year when the clock was not set,
and the panel does not present it as a known date
([PANEL: Time zone and the clock](Screens-setup.md#panel-time-zone-and-the-clock)).

![NEW's choice](img/files-new.png)

NEW opens a two-row choice above the button: FOLDER and TEXT FILE, each
56px tall. Press outside the list to close it.

### The name keyboard

![The keyboard for a new text file](img/files-name.png)

RENAME and NEW use the [Wi-Fi](Screens-setup.md#wi-fi) keyboard across the body,
1008 x 488px with keys of 93 x 72px. Names may contain up to 59 bytes;
Ä Ö Ü ä ö ü ß use 2 bytes each. OK refuses invalid names and gives the
reason beside the title: an empty name (`Enter a name.`), any of
`" * / : < > ? \ |`, a leading or trailing space or full stop, or a
device name such as `CON`, `NUL` or `COM1`, alone or before a full stop.
A refused name keeps its text and its cursor. CANCEL closes the keyboard
without changes. RENAME LOG on Motor & ESC opens the same keyboard for a
run log's label ([RENAME LOG](#rename-log)).

![RENAME of NOTES.TXT, " 2" typed before the extension](img/files-rename-cursor.png)

The keyboard edits at a cursor, a 2px bar in the accent colour before the
character it stands at.

| Part | Behaviour |
| --- | --- |
| Start | RENAME of a file: before the last full stop, in `NOTES.TXT` before `.TXT`. RENAME of a folder, of a name without a full stop or with its only full stop first, and NEW: at the end |
| A key | types at the cursor. A key that would take the name past 59 bytes types nothing, and the cursor stays |
| DEL | removes the whole character before the cursor; nothing at the start |
| CLR | empties the name, the cursor at the start |
| `<-` `->` | move the cursor one character; Ä or ß is one character. Nothing at either end |
| A tap in the text field | puts the cursor in the gap between two characters nearest the tap, half a cell either side; right of the text, at the end |
| A long name | the field shows 48 characters in 20 x 36. A longer name shows the part around the cursor; the part moves only as far as the cursor needs, and back towards the start while the field has room after the name |
| Bottom row | SPACE 3 columns, CLR, `<-` and `->` 1 each, CANCEL and OK 2 each |

Every word key is in 20 x 36 in English and in German: `ABBRECHEN`
needs 188px of the 192px of 2 columns.

### No card

![FILES with no card](img/files-nocard.png)

Without a card, both panes show `No card. Insert one and tap RESCAN.`
and every button except RESCAN is dimmed. The next request or RESCAN
detects a removed or swapped card. Both panes then return to the root
and User log folder of the card in the slot.

### The card task

FILES sends all card work to the `cardjob` task: directory listings,
INFO and file operations. The task starts with the first FILES request
at priority 1 on core 0, with a 6656B stack and a 16KiB copy buffer in
internal RAM. The screen keeps drawing while the card works.

After each copy, the panel logs its rate on the console:
`files: copy of <bytes>B in <time>ms: <rate>kB/s, done; cardjob stack <bytes>B unused`.
An interrupted copy says `not done`. The rate on a card is not measured.

## Balancing

BALANCE shows where a balancing weight goes on a propeller or a ducted fan. You need
the balance node for it, an add-on. Step by step with
pictures: [Balance a propeller](FirstBalance.md). All details: [Balancing](Balance.md).

### BALANCE in detail

The BALANCE pane shows a fixed angle (265°) and two fixed readings (0.42g
vibration, 0.35g mass to add) while no balance node is bound and ON; with one
it shows the node's six readings. Without a node, the SIMULATED pill and the words "Not measured." stand under the four readings, 20px high and 88px wide.
The TEST RIG and AIRCRAFT panes show placement guides and carry no mark.

BALANCE, TEST RIG and AIRCRAFT are tabs of 150 x 48px. The rotor's card is
640px wide, its disc 128px in radius; the right card is 360px wide.
PROPELLER and EDF are 162 x 48px, the blade count's `-` and `+` 56 x 48px,
the count's tap area 114 x 48px, the four readings rows of 28px. The notes
and the rules' two lines are in 8 x 16; the rules' heads, the labels and the
drawings' callouts in 10 x 20. The rules stand 55px apart. The cards end at body y 436 on the footer, which names the screen and holds no hold and no OPTIONS ([The footer and the settings list](Screens.md#the-footer-and-the-settings-list)). The
blade count's keypad covers both cards and the footer.
