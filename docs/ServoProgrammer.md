# Servo programmer for KST and Chaservo servos

<sub>**English** · [Deutsch](ServoProgrammer-de.md)</sub>

On the KST screen you change the settings stored in a KST or Chaservo servo,
for example center, speed and direction. You need only the servo. It is best
to have an SD card in the panel: the RCbench saves the old values on it before the first write.

![A servo sits in the programming port (J1), the right one of the two connectors for servos, on the place at the far left. The orange signal wire is on top](img/first-servo-program.png)

Plug the servo into the programming port (J1), signal (orange, yellow or white) on
top. Only on the older carrier V1 does it go at the bottom. An HV (high-voltage)
servo goes here too, and only one at a time.

Open SERVO from the menu, then KST. First tap the PORT row and choose the place,
for example J1-1 at the far left. Then hold CONNECT for 2s: the panel switches the 5V on
and reads the servo. Until you hold WRITE n VALUES, nothing changes in the servo.
Go on: [the port on the carrier](#the-port-on-the-rbmod-carrier) and
[Editing](#editing).

The programmer reads the 32 registers of a KST or Chaservo servo over its
signal wire, shows them as settings, and writes changed settings back. The
servos of the two brands share one protocol and one register set. The KST
screen covers the left card of [SERVO](Screens-bench.md#servo). The home tag returns to the
hub; the session has no CLOSE. The right card is the READY card with
PORT, the supply **CONNECT** switches and the servo read, and the footer's
middle slot is the session's **WRITE n VALUES**; the KST screen has no
**ARM** ([Screens: Programmer](Screens-bench.md#programmer)). Opening it ends a running automatic test as
`stopped by the operator`. The tile is grey with `IOMCU HAS NO SERVO PWM`
and opens nothing while the IOmcu, the RP2350 board, reports no servo PWM,
which includes no IOmcu answering. Servos by Hitec have a programmer of
their own on the HITEC tile and the same port
([Servo programmer for Hitec servos](HitecProgrammer.md)); while it holds
the port, this tile is grey with `PORT IN USE`, and ARM and the supply
stay locked as under this one.

KST and Chaservo are names or trademarks of their respective owners. rcbench
is independent: it is not affiliated with, endorsed by or sponsored by them.
The names say which servos the programmer works with.
[Legal notice and disclaimer](../README.md#legal-notice-and-disclaimer) holds
the project's notice.

The register layout and the timing come from 1 Tool Card #2, KST's
programming card, and 1 Chaservo servo of unidentified model. The effect of
a register on the servo's motion is not measured: the names, units and
limits are those the vendor tool displays and accepts.
[What is open](#measurements-still-open) lists what a bench has to measure
before a write is relied on.

![The programmer with the tester holding the port](img/servo-kst.png)

## Constraints

- The IOmcu runs protocol 4.13 or later. With an older one the overlay
  says `This IOmcu cannot program a servo yet.` and
  `Update the IOmcu to version 0.17.0 or later.`, and every control is
  off; the home tag returns to the hub.
- **LEAVE** with its wait needs protocol 4.15 on the IOmcu. An older
  one is [named and handled without it](#an-iomcu-older-than-link-version-415).

  ![An IOmcu without the port](img/servo-kst-nopage.png)

- Connect the servo to one of the IOmcu's programming ports, PROG PORT 1
  to 4, with FUNCTION SERVO PWM and an assigned pin. On a board with
  configurable pins, port 1 defaults to GPIO 13, pad 17 of the bring-up
  module; set the pins for ports 2 to 4 on their PROG PORT entries. The
  rbmod carrier has fixed pins, listed below. A programming port is
  separate from the output channels and slots on OUTPUTS.
- **SERVO TESTER** must select that port: PORT 1, PORT 2, PORT 3 or PORT 4
  ([the target](#the-target)). With the standard OUTPUTS selected, no
  programming session can start. On the rbmod carrier with protocol 4.48
  or later, the port line of the programmer's SERVO tab selects the port
  and requests its
  SERVO PWM function; other boards use SETUP > OUTPUTS.
- One servo at a time.
- The port is in PWM (pulse-width modulation) or in programming, never both.
  While the port is in programming, the tester sends no pulse to it, and
  its **COMMANDED** row reads `---`.
- Programming and the ARMED state are exclusive. **CONNECT** on a bench that
  is ARMED for any role, asked to arm or has a finger on **ARM** is refused with
  `Tap DISARM first. The port cannot be taken over while ARMED.` While the port
  is held, from **CONNECT** until it reports PWM, no screen switches the bench to ARMED:
  **ARM** on SERVO's other screens and on MOTOR & ESC is drawn disabled; a press on it arms
  nothing and shows the alert
  `Cannot switch to ARMED: the servo programmer holds a port. Open it on SERVO, tap LEAVE.`. A
  run of the ESC stick programmer does not start and says
  `Servo programmer is using a port. Tap LEAVE on SERVO first.` An arm that
  reaches the bench another way is refused with the same alert. **DISARM**
  and **STOP** work in every state. While the bench is ARMED the read, the verify, the write,
  the restore and the pairing release are refused with the same line as
  **CONNECT**; **LEAVE** is taken.
- On the rbmod carrier, the session switches the programming ports' fixed
  5V supply. On other boards, **CONNECT** sets the servo supply if a PD mini
  answers ([the supply](#the-supply)). Without a PD mini on those boards,
  the bench cannot set the supply and uses it as provided.
- A servo enters programming mode from a power-up only, and acts on a
  written value from its next power-up. A Chaservo on the bench
  (2026-10-16) ignored the entry sequence with its supply on, and followed
  no PWM after a write until its supply was off for 4s and on again. With
  a PD mini answering, the programmer switches the supply off for 1s and
  on at **CONNECT** with the output on and at **LEAVE** after a write;
  without one the operator does ([the power cycle](#the-power-cycle)).
- The operator sets the servo type, V6 or V8, on the **TYPE** row
  ([the servo type](#the-servo-type)). The panel's suggestion from
  20k_sel is a guess and is marked as one.
- Whether a given hardware carries the servo's reply back to the pin is not
  known to the IOmcu. A servo on a port that does not ends **CONNECT**
  with `No servo responds. Check the plug, supply and port.`

## The target

The tester of the SERVO screen drives the standard servo outputs or one
programming port: **SERVO TESTER** holds OUTPUTS, PORT 1, PORT 2, PORT 3
or PORT 4. Two controls set it, on each PROG
PORT entry of **SETUP** > **OUTPUTS**:

| Control | Values | Does |
| --- | --- | --- |
| SERVO TESTER | **OUTPUTS**, **PORT n** (the entry's port); on the rbmod carrier **J2**, **J1-n** | what the sweep, **CENTER**, **RELEASE**, the hold of a position and the automatic test drive |
| PORT PWM | **ON**, **OFF** | whether the programming port renders the tester's pulse while it is the target |

The PORT button on the right card of every SERVO function screen sets
SERVO TESTER as well: a tap opens a list over the
left card with the servo outputs and the 4 programming ports
([Screens: Port names](Screens-bench.md#port-names)). Leaving SERVO switches the bench to SAFE and ends a sweep or a test, as
every way out of the screen does.

![The PROG PORT entry of OUTPUTS](img/outputs-port.png)

Both are kept with the SERVO settings, SERVO TESTER as OUTPUTS, PORT 1,
PORT 2, PORT 3 or PORT 4. The PORT button names the active
target: `GPIO 13 PROG PORT 1`, in the warning
colour only while the port's pulse is off, or `GPIO 4 SERVO PWM` for the pins bound as SERVO PWM. A port whose
FUNCTION is NONE is no target: its entry locks **PORT n** and says
`THE SERVO TESTER REQUIRES FUNCTION SERVO PWM`. A stored value 1, the
PROG PORT of a single-port panel, reads as PORT 1.
**SERVO TESTER** changes only
with the bench SAFE, no sweep and no test running, and the port not in
programming; the panel releases a held position before it asks the
IOmcu for the other target. **PORT PWM** goes on under the same
rule. It goes off with the port not in programming, no sweep and no test
running, with the bench ARMED as with the bench SAFE. With **OUTPUTS** as
target **PORT PWM** is locked. A locked segment is drawn outlined, without
the accent, and the line under the two names the reason:

| Line | Condition |
| --- | --- |
| `SERVO PROGRAMMING HOLDS THE PORT: LEAVE IT FIRST` | the programmer has the port |
| `LOCKED: DISARM, OR WAIT FOR THE TEST OR SWEEP TO END` | the bench is ARMED or asked to arm, or a sweep or a test runs |
| `SERVO TESTER DRIVES PROG PORT 3` | another port's entry: the tester drives port 3 |
| `PORT PWM: CHOOSE A PROG PORT WITH PORT ON SERVO FIRST` | **PORT PWM** on an entry whose port is not the target |

The PORT button on the right card opens no list while the bench is ARMED
or asked to arm, or the programmer has the port; the alert band names the
lock.

While the programmer has the port neither row changes: from **CONNECT** to
the port back in PWM after **LEAVE**, during every operation, and for as
long as the IOmcu reports the port out of PWM. The PORT button and both
segments are drawn locked, a reset of the settings leaves the two values, the panel writes
nothing to the IOmcu's page of the port, and the tester sends the
port no command and no release. A release owed to the port goes out once
the port is back in PWM.

A port without a pin cannot be the target: a slot of OUTPUTS that holds
GPIO 13 leaves the port none. The tester then keeps the standard outputs,
whatever the row says.

On boards without the carrier PORT chooser, selecting the standard outputs
(SERVO TESTER on OUTPUTS) makes the programmer show `Use the programming port to program a servo.` and `Tap PORT and pick a PROG PORT.`, and every control is off; the home tag returns to the hub. It connects on PORT 1, PORT 2, PORT 3 or PORT 4, the port SERVO TESTER names, with that port's pin.

![The standard outputs are the target](img/servo-kst-target.png)

### The port on the rbmod carrier

On the [rbmod carrier](Carrier.md#the-programming-port) with an IOmcu of
protocol 4.48 or later, the programmer chooses the port as well. Before
**CONNECT**, a tap on the SERVO tab's head, left of **CONNECT**, opens
**PROGRAMMING PORT** with
`J1-1 PROG PORT`, `J1-2 PROG PORT`, `J1-3 PROG PORT` and
`J1-4 PROG PORT`, J1 positions 1 to 4 (GPIO 15, 14, 13 and 0 on V2, 14, 13, 0 and 15 on V1,
[Carrier: V1 or V2](Carrier.md#v1-or-v2)), and draws J1 and J2 right of the
entries as the case's bottom wall shows them, the chosen port's position
lit ([Screens: The ports beside a pin](Screens-setup.md#the-ports-beside-a-pin)).
The entry chosen sets SERVO TESTER, the same setting
as the PROG PORT entries of **OUTPUTS**, and persists across restarts.

- The panel asks the IOmcu for FUNC SERVO PWM on the chosen port and NONE
  on the other three. The IOmcu's TARGET, the hub's port line and
  the KST limit search follow once the port reads SERVO PWM. Until then
  the tester sends no command: nothing reaches the servo outputs in the
  port's place.
- The KST head reads the port over its supply, `J1-2 PROG PORT` over
  `5V FIXED`; the Hitec PORT row reads `J1-2 PROG PORT  D SERIES`.
  Without a port both read `NO PROG PORT SET`.
- **CONNECT** without a port says `Use the programming port to program a
  servo.` and `Tap the PORT row and choose a programming port.`; with an
  IOmcu older than 4.48 the second line is
  `Update the IOmcu to protocol 4.48 or later to choose a port.`
- The list does not open while ARMED or asked to arm, during a test, a
  sweep or a limit run, or while a programmer holds a port. The state line
  then says why: `LOCKED: DISARM, OR WAIT FOR THE TEST OR SWEEP TO END`.
- While J2-1 carries a PWM output, the J1-4 entry reads
  `J1-4 SHARES PWM SLICE 0 WITH J2-1 (GPIO 1)` and is not taken;
  on V1 GPIO 0 is J1-3, and the line names it.
- The ports run from M7's fixed 5V on GPIO 21. The tester's pulse goes out
  only while PROG 5V reads ON; a limit run and a servo test say
  `PROG 5V OFF: START SWITCHES IT ON` while it is off. A servo
  test's voltage steps do not reach the port: a test on it says
  `PROG PORTS RUN AT 5V FIXED: NO STEPS`.
- For the limit run PROG 5V stands for the PD mini: SEARCH + PROGRAM
  and SERVO PULSES are offered with PROG 5V ON, and the session's power
  cycles switch GPIO 21. With PROG 5V OFF, LIMIT RUN's READY card reads
  `START SWITCHES IT ON` on its PROG 5V row while SAFE, and ARM + START
  switches it on; the PD mini's line does not show. A PD mini on the servo rails is neither asked nor
  watched: switching it on or off during the run ends nothing. A run that
  aborts switches PROG 5V off, not the PD mini.

## The port

| State | Line on the SERVO tab | The port carries |
| --- | --- | --- |
| PWM, a PD mini answers, its output off | `Tester is using GPIO 13 PROG PORT 1. CONNECT sets 5.0V and 1000mA.` | the tester's pulses |
| PWM, a PD mini answers, its output on | the same, and `CONNECT switches the output off for 1s, then on. The servo enters programming mode.` | the tester's pulses |
| PWM, no PD mini | `Tester is using GPIO 13 PROG PORT 1. No PD mini: supply stays unchanged.` and, in the warning colour, `Switch the servo supply off, then on. Tap CONNECT 1s later. The sync follows 250ms after the tap.` | the tester's pulses |
| Connecting | `Connecting on GPIO 13 PROG PORT 1. PWM is off.` | no pulse for 50ms, then low for 100ms, then the entry sequence |
| The supply off, at **CONNECT** with the output on or at **LEAVE** after a write | `GPIO 13 PROG PORT 1: supply off for 1s. PWM is off.` | no pulse; the line low |
| The supply on again | `GPIO 13 PROG PORT 1: supply on. Waiting 1s for servo startup. PWM is off.` | the line low for 1000ms, then the entry sequence, or PWM after **LEAVE** |
| Programming | `GPIO 13 PROG PORT 1 is in programming mode. PWM is off.` | frames only |
| Programming, the supply read | `GPIO 13 PROG PORT 1 in programming mode. PWM off. 5.00V, 37mA.` | frames only |
| Working | `Operation in progress: 12 frames.` | frames of the running operation |
| Working, a write of values | `Writing 3 registers. Frames sent: 94.`, or `Writing 1 register. Frames sent: 31.` | frames of the write; the count is the registers the write sets |
| Working, a restore of the session's backup or a pairing release | `Writing. Frames sent: 12.` | frames of the write; the IOmcu plans it alone, and the panel has no count |
| Working, the IOmcu plans | `Preparing the write order. No frames sent yet.` | nothing: an IOmcu of link version 4.14 plans a write or a restore before its first frame |
| Leaving | `Leaving programming mode. PWM is still off.` | the line low for **WAIT BEFORE PWM**; no pulse until the port reports PWM |

**CONNECT** takes the port out of PWM, sets the supply where a PD mini
answers, runs the entry sequence and reads all 32 registers. The button
reads **ABORT** while an operation runs or a leave waits, and **LEAVE** in
programming mode.

Where the session switches the servo's supply, the carrier's PROG 5V or a
PD mini that answers, **CONNECT** switches it on and is a 2s hold, with
OUTPUT ON's fade from green to red
([Hold buttons](Screens.md#hold-buttons)). The session starts when the hold
completes, with the finger still down; the release after it acts on
nothing. A release before 2s sends nothing and shows `Hold 2s to connect
and switch the port's supply on.` A finger that leaves the button, a lost
touch or the port leaving PWM ends the hold. The connect goes out on the
frame after the hold completes, and a touch loss found in between takes it
back. On the rbmod carrier an input
supply under 13.5V refuses the press and ends a running hold, with the
input named ([Carrier, The input supply](Carrier.md#the-input-supply)).
For a servo the operator powers, with no PD mini, **CONNECT** switches
nothing on and takes a tap, which sends the entry at once. The button is
grey, and a press names the reason in the alert band and sends nothing,
while the port has no pin or another reason stands before the start
([Button colours](Screens.md#button-colours)). **LEAVE**
takes a tap; **ABORT** acts on the press.

![An operation running](img/servo-kst-working.png)

While a write, a restore or a pairing release runs, the SERVO tab shows
`Writing. Do not disconnect.` in the warning colour, and **RESTORE** takes no
tap. The record of that write is on the card or in memory and is not shown
as [an interrupted write](#an-interrupted-write) before the write ends
without a result.

![A write running](img/servo-kst-writing.png)

While the port is in programming the overlay stays open, and the tester's
controls send nothing to the port.
The home tag opens LEAVE PROGRAMMING; over an open keypad, list, warning
or keyboard it closes that one first. **STOP** in the band works. Leaving the KST screen leaves the port as it is;
every other SERVO screen opens KST again until **LEAVE**.

| **CONNECT** ends with | Meaning |
| --- | --- |
| `This PROG PORT has no pin: give it one on OUTPUTS.` | the IOmcu has no pin for the port at the start of the session |
| `PROG PORT 1 HAS NO PIN: SET ONE ON OUTPUTS`, on the press | the port has no pin, or a slot of OUTPUTS holds it; **CONNECT** is grey and the READY card's PORT row red with `PORT WITHOUT A PIN` |
| `The IOmcu does not have this port: tap PORT and pick another one.` | the IOmcu has fewer ports than the one asked for |
| `Programming voltage or current exceeds the SUPPLY limits.` and `Lower the value under MORE, or raise the limit. Nothing was applied.` | PROGRAMMING VOLTAGE is above the SUPPLY screen's voltage limit, or CURRENT LIMIT above its current limit; nothing is sent |
| `Tap DISARM first. The port cannot be taken over while ARMED.` | the bench is ARMED or asked to arm; the IOmcu refuses the same on its own with `The port is in use: end the other output, programmer or update, or unplug a BEC's plus wire.` |
| `The supply cannot give this voltage or current: lower the value under MORE.` | the voltage is above 8.4V, the current limit outside 50 to 3000mA, or the voltage the session runs at less than 0.7V under the input voltage of the PD mini; the supply is not changed |
| `The supply is below 4.8V, too low to program: set 4.8V or more.` | the programming voltage, or the voltage of an output that is on, is under 4.8V; the supply is not changed. With an output that is on and set under 4.8V the panel sends nothing to the IOmcu |
| `The supply did not switch within 3000ms. Check the supply.` | the PD mini did not read as asked; the port is back in PWM, and an output this **CONNECT** switched on is off again |
| `The IOmcu is still stopped from before: press STOP, then hold it 2s.` | the link was silent for 200ms and the failsafe latched (FAULT 01). A write of CLEAR lifts it, and the panel writes it in four places ([Arm latch](Safety.md#arm-latch)); STOP's reset is the one this screen has. An IOmcu restart can leave FAULT 01 latched |
| `The servo node's IOmcu is still stopped from before: hold ARM on LIVE, then tap DISARM.` | the port is one of the servo node's, and the node's IOmcu has its failsafe latched or does not trust its heartbeat. The node writes CLEAR with an ARM alone; STOP's reset clears the bench's own IOmcu. While the session holds the port the panel refuses ARM, and the line reads `The servo node's IOmcu is still stopped: tap LEAVE first, then hold ARM on LIVE, then tap DISARM.`; on the ESC WIRE and YGE pages `The node's IOmcu is stopped: tap BACK or PIN BACK, hold ARM on LIVE, then DISARM.` The band's FAULT chip shows the bench's IOmcu, not the node's |
| `The IOmcu gets no heartbeat (FAULT 10): check the stop button and the heartbeat wire.` | the IOmcu does not trust the heartbeat (the band shows FAULT 10). It clears when the heartbeat line edges again, not by STOP |
| `The IOmcu is stopped (HWSTOP): release the stop button or check its wire.` | the same with SETUP > PANEL > Hardware stop ON, where the band shows HWSTOP |

![A port without a pin](img/servo-kst-nopin.png)

### The power cycle

A KST or Chaservo servo enters programming mode only when the entry
sequence's sync arrives after a power-up, and it acts on a written value
only from its next power-up. One Chaservo, read as V6, showed both on the
bench (2026-10-16):

| Start | Result |
| --- | --- |
| The servo idling with the PD mini's output on at 5.00V | **CONNECT** took the port; **READ ALL** read nothing: `Servo not in programming mode.` |
| The output off, **CONNECT** switching it on | the servo entered programming mode; all 32 registers read |
| LEFT ANGLE and RIGHT ANGLE written and verified, **LEAVE** | the servo followed no PWM: the horn stayed within 0.6deg for 1000us and 2000us pulses |
| The output off for 4s or more, then on | the servo followed PWM with the written values: about 52deg of travel; the travel before the write was not measured |
| The old values written back, the output off and on | about 149deg of travel |

The panel therefore cycles the supply where it can. The following table
describes the PD mini path. On the rbmod carrier, the same power cycles
switch the ports' fixed 5V supply:

| Step | A PD mini answers, its output on | A PD mini answers, its output off | No PD mini |
| --- | --- | --- | --- |
| **CONNECT** | the output off for 1000ms, on at the lower of the two voltages and the lower of the two current limits, the line low for 1000ms, then the entry sequence | the output on, the line low for 1000ms, then the entry sequence | the entry sequence 250ms after the tap: 50ms without a pulse, 100ms low, 100ms of the entry's low line. The operator powers the servo up just before |
| **LEAVE** after a write, a restore or a pairing release | the output off for 1000ms, on, the line low for 1000ms and then for **WAIT BEFORE PWM**, then PWM | does not occur: **CONNECT** switches the output on | the port returns to PWM; the values act after the operator switches the servo's supply off and on |
| **LEAVE** with nothing written | the port returns to PWM after **WAIT BEFORE PWM**; the supply stays as it is | the same | the same |
| A write | no cycle: the read-back runs in programming mode | the same | the same |

Without a PD mini the line under the state names the step:
`Switch the servo supply off, then on. Tap CONNECT 1s later. The sync follows 250ms after the tap.` The port makes one entry attempt and does
not repeat it. The sync goes 250ms after the tap, so a tap 1s after the
power-up puts it 1250ms after the power-up, next to the 1000ms the port
leaves a servo it switched on itself. How long after a power-up a servo
still takes the sync is not measured: the bench's Chaservo took it 1000ms
after, a KST servo on the vendor's card about 3s after.

After a write the message carries a second line: with a PD mini
`The values take effect after LEAVE switches the supply off for 1s, then on.`,
without one `The written values take effect after the servo supply is switched off and on.` LEAVE PROGRAMMING names the same, and the message after
it says what happened: `The port is back in tester mode.` and
`Supply switched off for 1s, then on. The written values take effect.`, or, without
a PD mini, the note again.

![CONNECT with the output on](img/servo-kst-supply-on.png)
![The 1s off](img/servo-kst-cycling.png)
![A write with a PD mini](img/servo-kst-written-supply.png)
![LEAVE after a write with a PD mini](img/servo-kst-leave-cycle.png)
![Back in PWM after the cycle](img/servo-kst-left-cycled.png)
![LEAVE after a write without a PD mini](img/servo-kst-leave-note.png)
![Back in PWM without a PD mini](img/servo-kst-left-note.png)

**ABORT**, **STOP**, an arm or a change of **SERVO TESTER** in the 1000ms
off ends **CONNECT** there: no entry follows, and the output stays off.
**ABORT** says `The supply cycle was stopped and the PD mini is off: switch it on on SUPPLY.`,
on the carrier's ports `The supply cycle was stopped and PROG 5V is off: hold CONNECT 2s to switch it on.`, on
a servo node's port `The supply cycle was stopped and the servo node's rail is off: hold CONNECT 2s.`;
**STOP** says its own line. **OUTPUT OFF**, **PROG 5V OFF** or a servo node's
**OFF** at any time of **CONNECT** ends it the same way: `The supply was
switched off after CONNECT and stays off. Connect again.` A link lost in the
1000ms off sends nothing after it, and the output stays off. **ABORT** or
**STOP** in the cycle of **LEAVE** ends the session with the output off.

![A cycle stopped by ABORT](img/servo-kst-cycle-cut.png)

The 1000ms off time is the upper end of an estimate of 500ms to 1000ms. Only off times of 4s or more have been measured.

### The signal level

The servo's signal pin is a microcontroller GPIO (general-purpose
input/output). The high level of its reply is at most 5V and typically
3.3V. The level is not measured. GPIO 13 is rated 5.5V while the
IOmcu's IOVDD (input/output supply) is at 3.3V
(`hardware/docs/IOBoard.md`, pin ratings), so the port has no level shifter
and no clamp.

With the IOmcu unpowered GPIO 13 is rated 3.63V. A servo that drives
the wire at 5V while the IOmcu is off exceeds that rating. What the
servo's pin does at idle with the bench off is not measured.

Power the IOmcu before the servo's supply, or do not feed the servo
from an external supply while the bench is off.

## The supply

While the tester controls the port, **MORE** opens the settings used by
**CONNECT**. Voltage and current settings apply to the PD mini on boards
without the carrier's fixed 5V supply. **WAIT BEFORE PWM** also applies on
the carrier.

![What CONNECT sets](img/servo-kst-options.png)

| Entry | Range | Default | Does |
| --- | --- | --- | --- |
| PROGRAMMING VOLTAGE | 4.8 to 6.0V in 0.1V; up to 8.4V with HV SERVO on | 5.0V | the supply voltage of the servo in programming mode |
| CURRENT LIMIT | 50 to 3000mA | 1000mA | the supply's current limit during programming |
| WAIT BEFORE PWM | 0 to 10,000ms | 100ms | the time the port holds its line low between **LEAVE** and the first pulse |

Each entry opens the number keypad with its range. A value outside the range
is not taken. All three are kept with the SERVO settings.

**CONNECT** switches an output that is off on at the two values, and the
session starts 1000ms after the PD mini reads on. For an output that is
on, the session runs at the lower of the two voltages and the lower of the
two current limits: a voltage above the programming voltage is lowered to
it, a current limit above CURRENT LIMIT is lowered to it, and neither is
raised. Leaving programming does not restore a value **CONNECT** lowered
by itself: SERVO asks first (below).

The port programs at 4.8V or more. The supply voltage a servo needs to
store a register is not measured. An
output that is on under 4.8V is not programmed at and stays as it is; the
operator raises it first. A PD mini whose input voltage is under 5.5V cannot give
4.8V, and no session starts on it.

On boards where the port uses the PD mini, its supply set points are
reserved for the port while it is out of PWM. The
IOmcu refuses every change of the voltage and of the current limit
and every ON; it takes an OFF. The SUPPLY screen shows the same: the set
points, the sliders, the steps and **OUTPUT ON** are dimmed and take no
press, **OUTPUT OFF** and **RESET PEAKS** work, a press on the READY card's
PD MINI row while it reads ON switches the output off, and the MODE card of the SUPPLY screen reads
`Servo programmer.`. The limits of the SUPPLY screen's settings stay
editable; a limit lowered under a set point reaches the set point when the
port is back in PWM.

The port's set points stay on the SUPPLY screen after the
port is back in PWM for as long as the output it left on stays on. The set
points from before the session come back at the first read of the supply
that shows no port holding it and the output off: at once where the session
ends with the output off, at the next OFF after a LEAVE that leaves it on.
None comes back on its own while OUTPUT ON is being held or a question or
the HV warning stands on SERVO. A set point changed after the port let go,
by a tap, a lowered limit or a servo test, stands, and the earlier ones are
dropped.

A LEAVE that leaves the output on at the port's set points, with the set
points from before the session different, makes SERVO ask once the port is
in PWM: `Restore your supply set points 5.50V 2.00A on the live output?`,
under OUTPUT IS ON, with the change of each set point that differs.

- **YES** gives the live output both set points from before the session.
  A voltage that rises from 6.0V or below to above it opens HV SERVOS ONLY
  first, as a typed one does; **HOLD 2s TO APPLY** gives both, CANCEL keeps
  the port's.
- **NO** keeps the port's set points; the ones from before the session come
  back at the next OFF, as above.

The question is asked once per LEAVE and not: while a programming port
holds the supply; under SERVO's keypad, list, warning or another question,
or OUTPUT ON's hold, which it waits for; after the output went off, an
error switched it off or a STOP came between the LEAVE and the question;
inside a limit run, whose read session leaves through the same LEAVE; when
a set point changed since; or when the set points from before the session,
held to the SUPPLY limits, equal the port's. Only a LEAVE asks. Every
other end of a port's hold on the supply asks nothing: RELEASE PORT, a STOP, an error, a lost link, a restart of the panel
or the IOmcu, a port the IOmcu gives back without a LEAVE, and ports that
turn to their own supply (the rbmod carrier's PROG_SUPPLY) while a session
holds the PD mini. With the output on, the session's set points then stay
until the next OFF. The SUPPLY page's own word that a port holds it
(`LINK_SP_PORT`) may let go a read after the programmer's; the question
then comes at its release, and only after a LEAVE.
A port that takes the supply,
an OFF asked (OUTPUT OFF included) or an output that goes off while it
stands closes it, before the output reads off. It stands on SERVO
only: a LEAVE seen while another screen is shown is asked about when SERVO
is shown again and the output is still on, and leaving SERVO drops the
question as NO. The
[Hitec programmer](HitecProgrammer.md#leave) asks the same.

![The question after LEAVE](img/servo-hitec-restore-ask.png)

An OFF request is reported as off immediately. From IOmcu protocol 4.31,
**OUTPUT OFF** waits for a write to servo memory to finish, up to 10,000ms,
before reaching the PD mini. An earlier IOmcu does not defer OFF for the
whole write. **STOP**, heartbeat loss and link loss do not wait for the
write: the port cuts it, allowing a frame already on the wire to finish,
within 12ms. The PD mini's own protection is not delayed. How long its
output voltage takes to fall after an off command is not measured.

![The voltage keypad](img/servo-kst-voltage.png)
![The wait keypad](img/servo-kst-wait.png)

A voltage above 6.0V needs **HV SERVO** on TEST's OPTIONS list;
without it the keypad ends at 6.0V. With it, a value above 6.0V opens the
warning page of the SERVO screen's high-voltage setting, and **HOLD 2s TO
APPLY** takes it after 2s. Switching **HV SERVO** off sets a programming
voltage above 6.0V back to 5.0V.

A voltage above 6.0V is not stored. The SERVO settings keep 6.0V for it,
and a stored value above 6.0V, from the settings page or a settings file,
is loaded as 6.0V and stored as that, with **HV SERVO** on or off. The
programmer reads the settings when it opens and at every entry of the SERVO
screen while no port is held, and when the panel starts under a held port:
each of these begins at 6.0V or below, and a voltage above it takes the
warning page and its hold of 2s again. A session that holds its port keeps
the voltage it began with.

![A programming voltage above 6.0V](img/servo-kst-hv.png)

With a PD mini answering, the state line names the values before
**CONNECT** and the measured output voltage and current in programming
mode. The SUPPLY screen and the READY card's supply row follow what the
port set.

![A PD mini answers](img/servo-kst-supply.png)
![The supply in programming mode](img/servo-kst-supplied.png)
![CONNECT at 1s of its hold](img/servo-kst-connect-hold.png)

Without a PD mini the voltage and the current limit are stored and not
applied. **WAIT BEFORE PWM** is applied at [leaving](#leaving) with and
without a PD mini by an IOmcu of link version 4.15 or later, and after the
power cycle of a **LEAVE** by one of 4.30 or later.

## SERVO tab

![A servo read](img/servo-kst-read.png)

| Row | Button | Does |
| --- | --- | --- |
| head: the port and the supply | **CONNECT** (a 2s hold where it switches a supply on), **ABORT**, **LEAVE**, 260px | takes the port, ends the running operation, [gives the port back](#leaving) |
| SERVO | **READ ALL** | reads the 32 registers, each until 3 of at most 5 reads agree |
| TYPE | `--`, `V6?`, `V8?`, **V6**, **V8** | [the servo type](#the-servo-type) the operator sets; `V6?` is the guess from 20k_sel |
| FILES | **CHOOSE** | [saves the servo's values to the card and loads a file](#servo-files) |
| MORE | **CHOOSE** | in PWM [what CONNECT sets](#the-supply); in programming mode [VERIFY, DISCARD EDITS and, with KST EXPERT MODE ON, RELEASE PAIRING](#more) |
| RESTORE | **CHOOSE** | [writes a backup back](#restore) |
| (no label) | **WRITE n VALUES**, **WRITE 1 VALUE** | [writes the changed values after a 2s hold](#writing) |

The head's first line names the port and its GPIO, `GPIO 13 PROG PORT 1`;
without a port it reads `NO PROG PORT SET` in the warning colour. Its
second line is the supply: with a PD mini answering `PD MINI  5.0V
1000mA`, the voltage and the current limit that **CONNECT** sets; `5V
FIXED` on the carrier's PROG 5V; `SUPPLY AS IT IS` where the operator
powers the servo. A row whose button
is drawn off takes no tap: **FILES** outside programming mode and while the
servo is in doubt, **RESTORE** while an operation runs, **WRITE n VALUES**
without a change.

The notes flow from 8px under the rows, one under the other: the port's
state, the servo type or what the state needs, what stands until it is
dealt with and the name of the session's backup file. The last message
stands on the bottom line, its last row 8px above the card's foot. A
message in the warning colour is a refusal or a result that needs a second
look; one in the danger colour says the servo's content is in doubt.

Notes that need more rows than the card has above the message take more
pages, the last row of each kept for the page count. The count, `1/2` or
`2/2`, stands at the right edge above the message; a tap on the notes shows
the next page, and after the last the first. A note that does not fit in
the rows a page has left starts the next page.

![The notes of a servo that holds a mix, page 2](img/servo-kst-journal-p2.png)

A session that goes, by a lost link, an IOmcu that starts again or the port
back in PWM, takes the lines about what it held with it: `All 32 registers
read.`, `KST004 loaded.`, a file compared with the servo, an edit's refusal and
what an edit or a load waits for. What happened stays: a write and its check, a
file saved, a file refused, how an operation ended and every line in the danger
colour.

### A servo of unknown layout

The IOmcu compares the image with the layout of the known servo, its
fingerprint. An image that fails is shown and never written: the edit rows
and **WRITE n VALUES** are off and take no tap, the tab keeps `Read only: the bench does not know this servo type.`, and **RELEASE PAIRING** is refused. **READ ALL**, a save to a file and
**VERIFY** work. A file is not loaded.

![A servo that fails the fingerprint](img/servo-kst-readonly.png)

## Editing

A value is edited in a draft on the panel. Nothing reaches the servo before
[**WRITE n VALUES**](#writing). A value that differs from the servo's has
a cyan `*` before it. Under the rows of
TUNE, PULSE and FAILSAFE, after the tab's own note, stands the hint the
Hitec programmer shares: `Tap a value to edit it. * marks a change. WRITE
n VALUES writes the changes.` WRITE n VALUES stands in the footer under
every tab.

![Edited values on TUNE](img/servo-kst-tune.png)

A numeric value opens the keypad. Its range is the range the hard limits
accept in the draft as it stands, so a value outside cannot be entered.
STRETCH opens a list of the 6 confirmed factors. An ON/OFF value flips on
the tap. DEAD BAND and NEUTRAL have minus and plus keys: one raw count a
tap, and while held 8 counts a second after 0.45s and 30 a second after a
further 1.8s.

![The keypad with the range the limits accept](img/servo-kst-keypad.png)
![The stretch list](img/servo-kst-stretch.png)
![MAX. DUTY under the finger](img/servo-kst-row-down.png)

### TUNE

DEAD BAND, BOOST and STRETCH show with [KST EXPERT MODE](#expert-mode) ON
only.

| Row | Register field | Hard limit |
| --- | --- | --- |
| DEAD BAND | Dead Band, µs | the field's range |
| MAX. DUTY | Max. Duty, % | 10 to 98% |
| BOOST | Boost, µs | at most 3000µs |
| STRETCH | Stretch, factor | x1 to x32; the 2 remaining codes are not offered |
| SOFT START | Soft_Start, ON or OFF | none |
| SPEED LIMIT | spd_sel, ON or OFF | ON needs SPEED at 5% or above |
| SPEED | SPD, % | at most 100%; at least 5% while SPEED LIMIT is ON |

### PULSE

![The PULSE tab](img/servo-kst-pulse.png)

| Row | Register field | Hard limit |
| --- | --- | --- |
| NEUTRAL | Neutral, µs | 1360 to 1640µs; 100µs or more from either end point |
| PULSE LOWER | Pulse Lower, µs | 500µs or more; 100µs or more below NEUTRAL; 400µs or more below PULSE UPPER |
| PULSE UPPER | Pulse Upper, µs | 2500µs or less; 100µs or more above NEUTRAL |
| LEFT ANGLE | Left Angle, the vendor tool's number | not 0 |
| RIGHT ANGLE | Right Angle, the vendor tool's number | not 0 |
| REVERSION | Reversion, ON or OFF | none |

The NEUTRAL conversion between register and µs is a fit to 3 values and
uncertain by about 1µs. The tab says of the two angles `LEFT ANGLE, RIGHT ANGLE: raw servo values. The unit is unknown.` The screens write `us` for µs:
their font has no micro sign.

### FAILSAFE

![The FAILSAFE tab](img/servo-kst-failsafe.png)

| Row | Register field | Hard limit |
| --- | --- | --- |
| MOVE ON SIGNAL LOSS | Allow Uncont, ON or OFF | none |
| POSITION | Uncontrolled Pos, µs | 500 to 2500µs and within PULSE LOWER to PULSE UPPER |
| AFTER | Uncontrolled Time, s | 0.4 to 13.0s |

The limits are the constants of `protocols/kst/include/kst_limits.h`, checked
in `protocols/kst/kst_limits.c`; the panel holds none of its own. The lower limit of MAX. DUTY and the 5% of SPEED are choices,
not readings of a servo.

### A value a hard limit refuses

A tap that would break a hard limit changes nothing and says which limit.

![A refused switch](img/servo-kst-hard.png)

### A value that needs a second look

A value inside the hard limits that breaks a soft limit opens CHECK THIS
CHANGE with the field's line and one line per limit. The field's line
counts from the servo's value, not from an edit before this one: `MAX.
DUTY: 96 -> 97%` is the value the servo holds, the new value and the unit.
**HOLD 2s TO APPLY** takes it after 2s of holding; **CANCEL**, or a finger
that slides off, leaves the draft as it was.

A limit confirmed for a value is confirmed for that value. A later edit of
the field opens the page again when it moves the value further from the
servo's than the value confirmed, or to its other side: 97% confirmed, 98%
asks again and shows `MAX. DUTY: 96 -> 98%`, and 97% after that does not.
A write, a read and **DISCARD EDITS** end every confirmation.

![A soft limit](img/servo-kst-soft.png)

| Condition | Warning |
| --- | --- |
| MAX. DUTY above the servo's | `A higher MAX. DUTY increases stall current and heat.` |
| MAX. DUTY below 50% | `A low MAX. DUTY weakens the servo. It may not hold the control surface.` |
| BOOST above the servo's | `A higher BOOST can cause buzzing and heat.` |
| STRETCH above the servo's | `A higher STRETCH can cause servo oscillation.` |
| SOFT START switched off | `Without SOFT START, the servo moves abruptly at power-on.` |
| SPEED LIMIT switched on | `Speed limit active. The servo moves at the set speed.` |
| SPEED below 30% with SPEED LIMIT on | `A slow servo can cause loss of control of the model.` |
| DEAD BAND below the servo's | `A narrow DEAD BAND can cause back-and-forth movement and heat.` |
| DEAD BAND below 1.0µs | `Very narrow DEAD BAND. Back-and-forth movement and heat are likely.` |
| MOVE ON SIGNAL LOSS switched on | `On signal loss the servo moves to the failsafe position.` |
| POSITION more than 300µs from NEUTRAL, MOVE ON SIGNAL LOSS on | `Failsafe position is far from the center.` |
| AFTER below 1.0s | `Short dropouts will trigger the failsafe move.` |
| an end point less than 300µs from NEUTRAL | `End point close to NEUTRAL. Little travel remains on this side.` |
| an end point more than 100µs from the servo's | `End point changed. The servo travel per stick movement changes too.` |
| NEUTRAL more than 20µs from the servo's | `The center shifts. One side moves closer to the mechanical stop.` |
| REVERSION changed | `Direction reversed. Check all control surfaces before flight.` |
| an angle above the servo's | `More travel can push the servo against its stop and burn it out.` |
| an angle below 50 | `Small angle. Full stick movement gives little servo travel.` |
| DEAD BAND below 1.0µs with STRETCH above x1 | `A narrow DEAD BAND and higher gain can cause oscillation.` |
| MAX. DUTY above 90% with an angle above the servo's | `A high MAX. DUTY and more travel: a stall can destroy the servo.` |

"The servo's" in this table is the value of the session's backup, the
servo as the session first read it. A write of the session does not move
it: a value raised in two writes is compared with the value the servo came
with. Where the panel does not hold that backup, or the backup is another
servo's, it is the value last read. The warnings of
[a restore](#restore) compare with the servo as last read.

### LOCKED

![The LOCKED tab](img/servo-kst-locked.png)

The tab shows with [KST EXPERT MODE](#expert-mode) ON only.

| Row | Field |
| --- | --- |
| 20K SEL | 20k_sel, ON or OFF: a drive setting, not [the servo type](#the-servo-type) |
| LOCK | Lock |
| MODE | Servo or Gyro Servo |
| PROT1 EN, PROT1 CANCLE, PROT1 TIME, PROT1 PWM, POT ERR, POT SAMPLES, PWM ERR | the protection block the vendor tool hides; `PROT1 CANCLE` is the vendor's spelling |

These values are shown and no edit changes them. Their function or their
encoding is not confirmed. The tab also shows the pairing value, register
1D, and the card number the vendor tool needs for this servo. A servo in
Gyro Servo mode is read and not written: the limits of that mode are not
known.

## Expert mode

KST EXPERT MODE decides which settings and actions the programmer shows.
It is the row OPTIONS opens on the KST screen, kept with DUT, OFF by default, and the panel keeps
it across restarts. OFF to ON takes a 2s hold of the row; a shorter press
shows `Hold 2s to switch KST EXPERT MODE on.` on the alert band and changes
nothing. A tap turns it OFF. ON is a red outline with the warning sign.

![KST EXPERT MODE ON, on the KST screen's OPTIONS page](img/servo-dut-expert.png)

With the mode OFF these items are hidden. The reason is the warning the
[soft limits](#a-value-that-needs-a-second-look) give, or what is not
known:

| Item | Where | Why it is behind the mode |
| --- | --- | --- |
| DEAD BAND | TUNE | `A narrow DEAD BAND can cause back-and-forth movement and heat.` and, below 1.0µs, `Very narrow DEAD BAND. Back-and-forth movement and heat are likely.` |
| BOOST | TUNE | `A higher BOOST can cause buzzing and heat.` |
| STRETCH | TUNE | `A higher STRETCH can cause servo oscillation.`; with DEAD BAND below 1.0µs `A narrow DEAD BAND and higher gain can cause oscillation.` |
| RELEASE PAIRING | MORE | what the servo does with register 1D at 00 is not known |
| the LOCKED tab | the tab strip | the function or the encoding of its values is not confirmed; the tab is read-only in both modes |

Every other row and action is the same in both modes: SOFT START, MAX.
DUTY, SPEED LIMIT, SPEED, the PULSE and FAILSAFE tabs, VERIFY, DISCARD
EDITS, WRITE, RESTORE, the servo files, the
[limit run](#the-limit-run) and RUDDER > AUTO.

The pages close up. TUNE holds MAX. DUTY and SOFT START on its first line
and SPEED LIMIT and SPEED on its second. The tab strip holds 4 tabs over
the row that 5 take with the mode ON. MORE lists VERIFY and DISCARD EDITS.
A press on the place a hidden row had with the mode ON reaches no hidden
row.

![TUNE with KST EXPERT MODE OFF](img/servo-kst-tune-expert-off.png)
![MORE with KST EXPERT MODE OFF](img/servo-kst-more-expert-off.png)

A hidden value still reaches the servo where a file or a backup holds it:

- A file load takes the whole file into the draft, hidden values
  included, and **WRITE n VALUES** counts them. Its 2s hold writes them
  with the others; no page lists them before the write.
- CHECK THIS FILE and [LEAVE PROGRAMMING](#leaving) with unwritten edits
  name each hidden value the draft changes, first, in the warning colour:
  `DEAD BAND (KST EXPERT MODE): 2.0 -> 1.6us`. These lines are never
  folded into `and n more`; the count is of the values a tab shows.
- The page of [a restore](#restore) names each hidden value the restore
  changes, the pairing value as `Pairing (KST EXPERT MODE): 00 -> 5A`. A
  restore of the session's backup to a servo whose values the panel does
  not know says `Also restored (KST EXPERT MODE): DEAD BAND, BOOST, STRETCH, LOCKED, Pairing.`

![LEAVE PROGRAMMING naming the hidden values](img/servo-kst-leave-expert-off.png)

A draft that holds an edit of a hidden value when the mode turns OFF keeps
it: **WRITE n VALUES** counts it, LEAVE PROGRAMMING names it, and **DISCARD
EDITS** drops it. A change of the mode closes the keypad, the list or the
page open in the programmer; a page closed that way sends nothing.

The other pictures on this page show the mode ON.

## The write gate

The panel holds a write gate, and the IOmcu checks the gate's key on every
write. The gate is shut by default. A 2s hold that sends a write, a
restore or a pairing release opens it for that one operation; the end of
the operation shuts it again. The operator sees no switch: the hold is
the consent.

The gate shuts:

- at every entry of the SERVO screen,
- when the link to the IOmcu goes or the IOmcu starts again,
- at **STOP** and at every stop the bench latches,
- with every **CONNECT** and every **LEAVE**,
- when a read finds another image than the one held,
- when a read fails the fingerprint,
- when a write, a restore, a read or **VERIFY** ends with the servo in
  doubt: the read that follows does not open it again,
- when a read finds a servo that fits the record of an interrupted write.

With the gate shut the panel sends no write, no restore and no pairing
release, and the IOmcu refuses one that arrives without the gate's key.
Reading, **VERIFY**, saving to a file and loading a file open no gate.

The gate opens with a servo read. Where it does not, a press on **WRITE n
VALUES** starts no hold and the tab names the reason at once: without a
servo read, with a servo that fails the fingerprint, while an operation
runs, after a **STOP**, with the bench ARMED and while the panel asks
whether the servo is the one of an interrupted write. A session the IOmcu
has locked after an interrupted write opens it with no servo read as well,
once the panel holds the session's backup: this is the state of a panel
that starts under such a session. The gate then opens for one write, the
restore of the session's backup. An edit, a write of values, a pairing release and
a load of a file stay refused until a read and the end of the lock.
**READ ALL** in that state reads the servo and shows its values; the lock
stays, and no value is edited.

## Writing

**WRITE n VALUES** counts the fields in which the draft differs from the
servo; with one such field it reads **WRITE 1 VALUE**. It is off without a
change. It stands on the SERVO tab and in the footer under every tab; both
work the same.

![Three changed values](img/servo-kst-changes.png)

A 2s hold on **WRITE n VALUES** starts the write. The button fades from
green to amber while it is held. A finger lifted or moved off the button
before 2s sends nothing. A tap sends nothing and shows `Hold 2s to write.`
A press the session refuses starts no hold, and the tab names the reason
at once, for example `Tap DISARM first. The port cannot be taken over while ARMED.` No page lists the values before the write: each
edited value is marked on its tab, and [LEAVE](#leaving) lists them.

![The write hold at 1s](img/servo-kst-write.png)

1. The first write of a session saves the servo's values to
   [a new file on the card](#the-backup-before-the-first-write). A card
   that is mounted and does not take the file ends the write. With no card
   mounted the SERVO tab says `No card, so no backup file. Insert a card to get one.`
   while edits wait, and the write goes without a file. At the press the
   panel asks a mounted card whether it answers, one SEND_STATUS (CMD13)
   command, and sends nothing with no card mounted; with no card found it
   looks at the slot once on the next frame, where a card put in is
   mounted. A card found at the press is asked again as the hold
   completes: gone at 2s, it stops the write, and the band says
   `Card removed. Hold again to write without a backup.` While the record of an interrupted write is held no file is
   saved: the servo may be half written, and the record holds its values as
   found.
2. The panel records the image the servo holds, the image the write is to
   leave and the port: with a card in `BENCH/KST/CONF/KST.TXT`, without one in
   memory. With a card that takes no file within 3s the write
   is not sent: `The card did not take the file, nothing written to the servo. Check the card.`
3. The panel sends the target image. The IOmcu checks it against the
   same limits, plans the register writes and runs them.
4. Every register written is read back. If a write does not take, the
   IOmcu attempts to restore the previous value.
5. `3 values written and verified.`, or `1 value written and verified.`,
   ends it and clears the record.

The write's gate is checked again when the card has taken the servo's file
and again when it has taken the record, before a frame goes to the servo:
the port in programming mode on the write's port with no operation
running, no STOP, the bench not ARMED and the gate open. An entry of the
SERVO screen while the card writes shuts the gate. A refusal ends the
write with nothing sent, clears its
record, on the card too, and keeps the pending values. The line names the
refusal:

| At the card's answer | Line |
| --- | --- |
| the gate is shut | `Writing closed before the write went out. Hold the button 2s again.` |
| the port reads PWM, or another port is held | `No servo connected. CONNECT first.` |
| the port reports an operation running, or its status is not read yet | `Another step is still running: wait for its end.` |
| the bench is ARMED | `Tap DISARM first. The port cannot be taken over while ARMED.` |

A **STOP** ends the write at once, as in [Stops and losses](#stops-and-losses).
The bench takes no ARM while the port is held; the check holds against an
ARMED state the IOmcu reports all the same. A card that does not answer
ends the write: after 5s for the servo's file, after 3s for the record.

A value written and read back is stored in the servo; it acts from the
servo's next power-up ([the power cycle](#the-power-cycle)). A write does
not cycle the supply: its verify is the read-back of the same session, in
programming mode. **LEAVE** after the write cycles the supply with a PD
mini, and the message after the write says so.

Only registers whose value changes are written. Register 00 is never
written; register 1D is written by **RELEASE PAIRING** only.

![A write done](img/servo-kst-written.png)

| Message | The servo |
| --- | --- |
| `There is no safe order to write these values: write fewer at a time.` | holds what it held; nothing was sent |
| `Too many changes at once, nothing written: change fewer values, then write again.` `Split the changes. Write fewer values at a time.` | holds what it held; nothing was sent. The planner stops after 216,000 units of work without a verdict. The session goes on and the pending values stay |
| `Writing failed, the servo keeps its old values: check the plug, then write again.` | holds what it held |
| `Writing failed and the old value is back: check the plug, then write again.` | holds what it held |
| `Write failed. Earlier writes remain. Tap READ ALL.` | holds the registers written before the one that failed, and the old value in the others. The second line names the register and the count of writes done. **READ ALL** comes before the next write |
| `Write failed and could not be undone.` | is in doubt: [restore](#an-interrupted-write) |
| `A register changed without being written.` | is in doubt |
| `The servo does not hold the values written: read it again, then write again.` | is in doubt |

A message about a failed write names the register and the count of writes
done: `Register 03. 1 write completed.`

## Backups

| Backup | Held by | Lives until |
| --- | --- | --- |
| Of the session | the IOmcu: the first image read after **CONNECT** | **LEAVE**, a power cycle of the servo, a restart of the IOmcu |
| The session's file | the card: the servo's 32 registers as they stand before the session's first write. None while no card is mounted | the file is removed from the card |
| Before a write | the panel, in `BENCH/KST/CONF/KST.TXT` or in memory | the write ends verified, or the record is discarded |

`KST.TXT` is the record of a write under way: text of at most 400 bytes in
the card's folder `BENCH/KST/CONF` with the line `RCBENCH KST 2`, the lines
`journal=`, `target=`, `port=` and `pin=`, and `check=` with the CRC-16
(cyclic redundancy check) of the bytes before it. `pin=` holds the GPIO
(general-purpose input/output) the port drove at the write, in two
hexadecimal digits: `0D` for GPIO 13, `FF` when the panel knew no pin for the
port. A record of version 1 (`RCBENCH KST 1`, no `pin=` line) is read and
names the port only. A pin above GPIO 47 reads the same way: the record
stands and its lines name the port. A write on a servo node's port makes a
record of version 3, `RCBENCH KST 3`, with the line `node=` behind `pin=`: 1
to 9 for S1 to S9, and the line `addr=` with the node's Bluetooth address. `port=` and `pin=` are
the node's then. The record counts for that node alone; one without `addr=` for that port of every
servo node. A record of version 2 or 1 does not say whose
port it is: it counts for the bench's port of that number, and for the servo node's port
that drives the GPIO in `pin=`. A file whose check fails is not
used: `KST.TXT on the card does not read, so the panel leaves it aside. Delete it on a computer.` The name `KST`
is the record's: no servo file takes it, and the list of files leaves it
out.

The panel first writes the text to `KST.NEW`, then renames the complete
file to `KST.TXT`. If a card error or power loss interrupts the write,
`KST.TXT` remains unchanged or a complete `KST.NEW` remains. At power-on,
the panel uses and renames `KST.NEW` if it passes the check. Otherwise it
removes `KST.NEW` and uses `KST.TXT`. A failed card write is retried every
5s until it succeeds, including removal of a record discarded on the
panel.

## Servo files

A servo file is a text file in the folder `BENCH/KST/CONF` of the panel's
SD card with the 32 registers of one servo, named `<name>.TXT`. The panel
creates the folder with the first save, each missing level of it: `BENCH`,
`BENCH/KST`, then `BENCH/KST/CONF`. Firmware 0.21.0 and older keeps its
files and its record in `KST`. The panel does not read that folder; move its
files to `BENCH/KST/CONF` on a computer. **FILES** opens the list. It is
available in programming mode after a successful servo read, provided the
servo state is not uncertain. Otherwise, tapping it shows `Read the servo settings first. Tap READ ALL.` Saving and loading open no write gate: a file
changes the draft on the panel, never the servo.

![The files on the card](img/servo-kst-files.png)

The first entry saves the settings. Below it, the files are listed by
name, 5 per page, each with its servo type. No type is shown for a file
without a type line. The files
with a proposed name, `KST` and 3 digits, stand together at the place of
`KST000`, the highest number first. Every servo file on the card is accessible through the list. With more than 5 files
the title counts them, `FILES 1 TO 5 OF 7`, and `Show more files.` turns
the page, back to the first after the last. The panel asks the card for
each page and waits at most 5s for it.

![The first page of 7 files](img/servo-kst-files-next.png)
![5 files, two to a line](img/servo-kst-files-five.png)
![A card without servo files](img/servo-kst-files-none.png)

### The servo type

A servo and a file are V6 or V8. No register holds the series: the
manufacturer states 20k_sel, register 04 bit 6, as set for V6 (20kHz
drive) and clear for V8 (333Hz drive) at the factory, and the bit is a
drive setting. On the bench V8 wing servos read with 20k_sel set and a V8
servo that is no wing servo with it clear; the models were not recorded.
The operator therefore sets the type:

- Once a servo is read, **TYPE** shows the type 20k_sel suggests with a
  question mark, `V6?` or `V8?`, and the line under the state reads
  `Type not set. 20k_sel suggests V6. Check the servo's label and set TYPE.`
  in the warning colour.
- A tap on **TYPE** opens `SERVO TYPE, AS ON THE SERVO'S LABEL` with **V6**
  and **V8**. The choice shows without the mark, and the line reads
  `Servo type V6, selected under TYPE.`
- The type is the session's: **LEAVE**, a lost session and a restart of the
  IOmcu clear it. A second **READ ALL** keeps it. It is never written to
  the servo; 20k_sel stays as read, on the LOCKED tab as **20K SEL**.
- A save writes the type set into the file's type line; with no type set
  the file has no type line.
- A load compares the file's type line with the type set. A tap on a file
  with no type set opens `SELECT SERVO TYPE BEFORE LOADING` first; the choice
  sets the type and the load follows, **CANCEL** loads nothing.

![The TYPE list](img/servo-kst-type.png)
![A type set](img/servo-kst-type-set.png)
![The type asked before a load](img/servo-kst-type-first.png)
![A V8 servo and a V6 file](img/servo-kst-file-v6.png)

A file of format 1, written by firmware 0.23.0 and older, names the type
20k_sel gave. That line is no statement of the operator's: the list shows
no type for the file, and it loads into a servo of either type set. Its
type line still has to agree with its own 20k_sel, or the file is refused. An edited format-1 file loads as an edited file without a type
line.

### Saving

`Save this servo's settings in a new file.` opens the text keyboard with the
next free preset name, `KST001` to `KST999`. The keyboard takes up to 16
characters: A to Z, 0 to 9, `-`, `_` and the full stop. **OK** saves. The card handler checks the name and never replaces an
existing file. Names are compared without regard to case. A file with a longer name, up to 32 characters, is listed and
loaded; a line that names it shows its start, `..` and its end, 16 characters.

![The name of a new file](img/servo-kst-name.png)

| Result | Shown |
| --- | --- |
| Saved | `Servo settings saved to the card: WING-R.` |
| A full stop at the start or the end, or a reserved name: `KST`, `CON`, `PRN`, `AUX`, `NUL`, `COM1` to `COM9`, `LPT1` to `LPT9`, alone or in front of a full stop | the keyboard stays open under `INVALID NAME`; `This name is reserved, or has a dot at the start or end: type another one.` |
| A file has the name | the keyboard stays open under `NAME IN USE. CHOOSE ANOTHER.`; `A file has this name already, and it stays: type another one.` |
| No card | `No card, nothing written to the servo. Insert a card.` |
| Card full, or `KST001` to `KST999` all taken at the backup before a write | `The card is full, nothing written to the servo. Delete files on it.` |
| The card is write protected, or `BENCH`, `BENCH/KST` or `BENCH/KST/CONF` on the card is a file and no folder | `Not saved: take off the card's write protection. If it stays, check BENCH/KST/CONF on a computer.` |
| The card fails the write of the file, or does not answer within 5s | `The card did not take the file, nothing written to the servo. Insert it again.` |

![A name that exists](img/servo-kst-name-exists.png)
![A name that is not allowed](img/servo-kst-name-bad.png)
![A file saved](img/servo-kst-name-saved.png)
![No card](img/servo-kst-card-none.png)
![A full card](img/servo-kst-card-full.png)

A save that finishes after the 5s timeout still creates a file. If no
other file operation is running, the message changes to
`Servo settings saved to the card:` followed by the name. The file counts
as the session's backup if the servo still holds the saved values and no
write has followed.

A save writes the image as read, the locked fields included, also of a
servo that fails the fingerprint.

### The backup before the first write

The first write, restore or pairing release of a session saves the servo's
image to a new file under the next free preset name, without asking. The
page of a restore or a pairing release says `The current servo settings are saved to a new card file before writing.`
The servo receives nothing before the card holds the file. A mounted card
that is full, that fails the write or that leaves the slot between the
request and the file ends the write with the lines of the table above, and
nothing is written to the servo. Free space on the card, or remove it and write without a
backup file, before trying again. The SERVO tab then names the file: `Backup file of
this session: KST003.` A save by hand before the first write of the
session counts as that file. A save by hand after a write holds the written
values and leaves the line as it is. A read that finds other values makes
the next write save again.

A servo whose state is uncertain is the exception: its image cannot
serve as a reliable backup. The session's backup can therefore be restored
without first saving a file.

#### Without a card

With no card mounted the write, the restore and the pairing release are
not blocked. While edits wait, the SERVO tab shows `No card, so no backup file. Insert a card to get one.` in the warning colour, and the 2s hold on **WRITE n
VALUES** sends the write without a file. The page whose hold sends a
restore or a pairing release carries three more lines:

```
No card, so no backup file. Insert a card to get one.
The backup exists only in the bench's memory. Ending the session or losing power clears it.
```

The page's one hold of 2s confirms them; no second hold is asked for. A
hold released before 2s sends nothing.

![Edited values with no card](img/servo-kst-write-nocard.png)

After such a write the SERVO tab shows `No card, so no backup file: RESTORE works in this session only. Insert a card for a file.` in place of the file's name. The only copy of the servo as
found is the session's backup in the IOmcu: **LEAVE**, a restart of
the IOmcu and a power loss of the bench end it, and the values the
servo held before the write are then not recoverable from the bench.

![The SERVO tab after a write without a card](img/servo-kst-nofile.png)

| Case | Result |
| --- | --- |
| A card is mounted later in the session | the next write, restore or pairing release saves the backup file first. The file holds the session's backup, the image read before the first write. The line on the SERVO tab changes to the file's name |
| The link goes and comes back, or the panel starts, under a session the IOmcu keeps | the writes of the session are not known to the panel. The next write, restore or pairing release saves the backup file first, and the file holds the session's backup, not the servo as last read. A save through **FILES** counts as the backup file only while the servo equals the session's backup |
| The servo may hold written values and the panel does not hold the session's backup | the write goes without a file, and the SERVO tab and the page of a restore or a release carry the lines above: the servo as last read is not saved as the backup file |
| The IOmcu starts again | its session and the session's backup are gone. **CONNECT** begins a session, and its first write saves the servo as that session finds it |
| A save through **FILES** after a write without a card | saves the servo as it stands; it does not count as the backup file |
| The card leaves the slot while a restore or release page that promises the file is open | the hold sends nothing and the page comes back with the three lines; its own hold of 2s sends the operation |
| The card leaves the slot during the 2s hold on **WRITE n VALUES**, on the tab or in the footer | nothing is written and the edits stay; the band says `Card removed. Hold again to write without a backup.` The next 2s hold, its press without a card, writes without a file |
| No card at the press on **WRITE n VALUES** | the SERVO tab says `No card, so no backup file. Insert a card to get one.` and the 2s hold writes without a file |
| The card leaves the slot after the backup file is saved | later writes of the session are sent; the record of the write is kept in memory |
| **FILES**, save and load without a card | refused: `No card, nothing written to the servo. Insert a card.` |
| A card put in, taken out or swapped after the panel started | the panel looks at the slot when the programmer opens, at each **CONNECT** and at each tap on **READ ALL**, **FILES**, **RESTORE**, **MORE** and at each press on **WRITE n VALUES**: a card put in or swapped is mounted, and one taken out is let go. The look at a mounted card is one SEND_STATUS (CMD13) command. A file request (list, load, save) runs on the card it was asked of; with another card mounted in its place by then, it finds no card. The record of a write goes to the card whose record the programmer read last, never to one mounted in its place before the next look reads that card's record. The tap that finds a new card still reads the card state from before; the next one has it, and an open restore or release page changes to the page with the file |

A card that cannot be mounted is treated as absent. Writing, restoring
and releasing pairing follow the no-card procedure above; **FILES** is
unavailable. Its
lines name what the panel found in place of `No card`
([The SD card's format](Screens-bench.md#the-sd-cards-format)):

| Where | Card is neither FAT32 nor exFAT (FAT: file allocation table; exFAT: extended FAT): NTFS (New Technology File System), a GPT (GUID partition table) or not formatted | Card that cannot be read |
| --- | --- | --- |
| The SERVO tab with edits, and the page of a restore or a release | `The card is not FAT32 or exFAT, so no backup file. Use another card.` | `The card does not read, so no backup file. Insert it again.` |
| The page of a restore or a release, backup file saved | `The card is not FAT32 or exFAT: the old settings are kept in the panel only. Use another card.` | `The card does not read: the old settings are kept in the panel only. Insert it again.` |
| The SERVO tab | `The card is not FAT32 or exFAT: RESTORE works in this session only. Use another card.` | `The card does not read: RESTORE works in this session only. Insert it again.` |
| **FILES** | `The card is not FAT32 or exFAT, nothing written to the servo. Use another card.` | `The card does not read, nothing written to the servo. Insert it again.` |

### Loading

A tap on a file loads it. Its editable fields become the draft, exactly as
edits typed on the tabs: changed values are marked, **WRITE n VALUES**
counts them, and nothing reaches the servo before its 2s hold.

![A file loaded](img/servo-kst-file-loaded.png)

| File | Shown |
| --- | --- |
| Saved by the bench, checksum intact | `KST001 loaded. 3 values differ from the servo settings.`, or `KST001 loaded. 1 value differs from the servo settings.` |
| Edited, with a type line and no checksum line | the same, and `Edited file: 27 of 27 values, checked as manual entries.` |
| Edited, without a type line | the same, and `Edited file, no servo type: 27 of 27 values, checked as manual entries.` |
| Holds the servo's editable values | `KST001 matches the servo settings. Nothing to write.` |
| Of another type than the one set on **TYPE** | `The file is for V8, TYPE says V6: choose another file, or correct TYPE.` |
| Tapped with no type set | the list `SELECT SERVO TYPE BEFORE LOADING`; the load follows the choice. The model's own refusal reads `Set the servo TYPE first: V6 or V8, as the servo's label states.` |
| Checksum line present and wrong | `The file is damaged or was changed: choose another one.` `Without the checksum line, it is treated as an edited file.` |
| Not a servo file | `This is no servo settings file: choose another one.` |
| A line that does not read | `Line 12 of the file does not read: choose another file.` |
| Written by a later format version | `A newer bench wrote this file: update the panel to load it.` |
| A value outside its hard limit | `Not loaded, line 9: MAX. DUTY is out of its range. Correct it, or choose another file.` |
| Values that break a hard limit together | `Not loaded. Correct this value in the file, or choose another file:` and the limit's line |
| The card does not read, or does not answer within 5s | `The card does not read: insert it again.` |
| No servo file on the card | `No servo files on the card: save one first.` |

![A file of the other type](img/servo-kst-file-type.png)
![A damaged file](img/servo-kst-file-damaged.png)
![An edited file](img/servo-kst-file-edited.png)
![An edited file without a type line](img/servo-kst-file-untyped.png)
![A file with the servo's values](img/servo-kst-file-same.png)
![A line that does not read](img/servo-kst-file-bad.png)
![A file of a later format](img/servo-kst-file-newer.png)
![A value outside its hard limit](img/servo-kst-file-hard.png)

For an edited file, the message counts how many of the 27 editable
values the file supplies. Omitted values remain as read from the servo.

A file whose values pass a soft limit that the servo's own values keep
opens CHECK THIS FILE before anything becomes the draft. The page has 12
lines: the file's line, the line of an edited file, the values that differ
as [LEAVE PROGRAMMING](#leaving) lists them, 4 or 3 and `and 2 more`, and the
same warning lines an edit past those limits shows; with more warnings than
lines the last line counts the rest. **HOLD 2s TO LOAD** takes the
values into the draft. **CANCEL** leaves the draft as it was.

The soft limits compare with the servo as the session found it, not as last
written, and the write gate plays no part. A servo found at Left Angle
100 and written to 97 takes a file at 98 with no page: 98 is under what the
session found. The next session finds 97, and the same file is a raise and
opens the page. The page says nothing of a file's check value: a file edited
by hand says so on its own line, with or without the page.

![The warnings of a file](img/servo-kst-file-soft.png)

### What a file does not restore

Loading a file and then writing the draft changes only the editable
fields. The following remain as they are in the servo, regardless of the
file's contents:

- 20k_sel,
- Lock,
- the mode, Servo or Gyro Servo,
- the protection block of the LOCKED tab,
- the pairing value, register 1D,
- register 00 and every bit that belongs to no named field.

A file that differs there is loaded, and the difference is counted: `2 locked values differ. They will not be written.`, or `1 locked value differs. It will not be written.` The LOCKED tab marks each such value with `!`. A file whose
20k_sel differs from the servo's is loaded the same way: the type line, held
to the type set on **TYPE**, is the one check of the type.

![Locked values that differ](img/servo-kst-file-locked.png)

Only restoring the session's backup can write locked registers. That
backup is available only until the session ends.

## Restore

**RESTORE** opens the list of what there is to restore. Every restore needs
a 2s hold, which opens [the write gate](#the-write-gate) for it. With [KST EXPERT MODE](#expert-mode) OFF
its page names each value the tabs hide that the restore changes.

![The restore list](img/servo-kst-restore-list.png)
![A restore of the session's backup](img/servo-kst-restore.png)

| Source | Written back | Not restored |
| --- | --- | --- |
| `Backup of the first settings read in this session.` | every register that differs, by the IOmcu from the image it holds itself; without the limit checks, and the page says so. A register that differs and that no write of the session changed ends the restore before its first write | nothing |
| `Settings before the interrupted write.` | the editable fields, as a write with every limit check | the locked fields, register 00 and the pairing value |
| `Settings before the limit run.` | with a [label](Servo.md#labelled-servos-filing) only: LEFT ANGLE, RIGHT ANGLE, PULSE LOWER and PULSE UPPER as this servo had them before its first failed [limit run](#the-limit-run), as a write with every limit check | every other field |
| `Values before a failed run (4).` | the same four fields of the record picked from the list ([Servo: The values before a failed run](Servo.md#the-values-before-a-failed-run)) | every other field |

A restore from the panel's image is an ordinary write: the IOmcu
accepts an unchecked restore only of the backup it holds itself, and that
check is not weakened. The page counts the locked values that differ and
stay: `2 locked values differ. They will not be changed.`, or `1 locked value differs. It will not be changed.` A servo file is not
in this list: [a load](#loading) makes it the draft, and the ordinary
write sends it.

A backup whose values pass a soft limit that the servo's own values keep
opens CHECK THIS BACKUP first. The page lists the warnings of those limits,
the same lines an edit past them shows, at most 5; with more than 5 the
fifth line counts the rest. **HOLD 2s TO CONTINUE** opens the restore
page, which needs a press and a 2s hold of its own. The restore of the
session's backup is checked the same way while the servo's values are known.

![The warnings of a backup](img/servo-kst-restore-check.png)

The session's backup belongs to the servo it was read from. If a read
differs from the backup in a field that no write in the session was meant
to change, the panel treats it as a different servo: `This is a different servo. The session backup does not belong to it.` `LEAVE and CONNECT again to start a new session with its own backup.` The write
gate shuts, the restore list does not hold the session's backup, and
no restore of it is sent. **LEAVE** and **CONNECT** begin a session whose
backup is this servo's. A read of the first servo brings its backup back.
A write that the card, a stop or the IOmcu keeps from starting, or
that the IOmcu ends with no register written, counts as no write: its
fields still tell the servos apart. So does a write that is undone and
read back with no write counted done.

The IOmcu makes the comparison again, register by register, on the
read that precedes the first write of a restore of the session's backup.
It holds the set of registers that the writes of the session changed. If a
servo differs from the backup in any other register, it is treated as a
different servo: the restore ends with `Servo settings differ from the values read earlier. Tap READ ALL.`, no register is written, the write gate shuts and the port
takes **READ ALL** and nothing else until the servo is read. The restore
therefore does not repair a register that something other than a write of
the session changed. After a write that ended without a full read of the
servo, the registers that differ at the next full read count as changed by
that write.

If a read is required after an uncertain write and the session is not
locked, the session's backup is absent from the restore list: `Read the servo settings first. Tap READ ALL.`

A restore, a pairing release or a write that the card or the panel's
control task keeps from starting leaves the pending values and the record
of an interrupted write as they were before the hold, and shuts the write
gate.
Two servos equal in every field the session did not write are not told
apart. After a link loss or a start of the panel under a session the
session's writes are not known, and the comparison is not made.

Switching the servo supply off and on clears the session's backup and
the record of registers written in that session. The servo on the port may be another one after it. This happens when
the session's supply is switched off, whether supplied by a PD mini or
the carrier's fixed 5V, when the port runs a supply cycle, or when the
panel sends POWER_CYCLED instead of LEAVE. The port is then in PWM, and the restore list holds no
session backup. **CONNECT** begins a session whose backup is the servo as
its first **READ ALL** finds it. A backup file on the card stays there.

![Another servo than the backup's](img/servo-kst-swapped.png)

## The limit run

The SERVO screen's limit run drives the programmer itself whenever SERVO
TESTER is a port
([Servo procedures](Servo.md#programming-the-servos-travel-limits)). Its
first session reads the servo, with SEARCH ONLY as well: CONNECT with its
read, LEAVE. With SEARCH ONLY a servo that does not answer is searched
without its values ([The read first](Servo.md#the-read-first)). With SERVO PULSES at 1000-2000 that session also writes PULSE
LOWER 1000.0µs and PULSE UPPER 2000.0µs. With SEARCH + PROGRAM each later
write is a session: CONNECT with its read, the write gate open, LEFT
ANGLE and RIGHT ANGLE written and read back, the gate shut, LEAVE. Whatever the overlay has open closes at each step. A
value under 50 passes its soft limit without the page: the run's 2s start
hold is the consent. A hard limit refuses a value as it refuses an edit,
and the run ends. A write refused before it is sent shuts the gate again,
as the end of a sent write does.

The run's first write saves the backup file, as any first write does. A
later session of the run whose servo differs from the run's first read in
LEFT ANGLE, RIGHT ANGLE, PULSE LOWER and PULSE UPPER at most saves no file: the first file holds the
servo as the run found it. A session after the run has ended is the
operator's: its first write saves its own backup file, as every session's
first write does. After a run that failed, RESTORE brings the values before it back
([Servo: The values before a failed run](Servo.md#the-values-before-a-failed-run)). While the run holds the port, the screen's
PORT button and the run's box name it: `GPIO 13 PROG PORT 1`.

Every session of the run asks 5000mV, with or without a PD mini, whatever
PROGRAMMING VOLTAGE holds or this page loaded when it opened
([Servo: The run's 5.0V](Servo.md#the-runs-50v)). With a PD mini feeding
the servo, START sets it to 5.0V, and it stays set to 5.0V after the run,
its output off. The
run's end gives the programmer back the voltage and current it held
before the run's first CONNECT, which this page's own sessions use.

Each session of the run follows the programmer's
[power-cycle procedure](#the-power-cycle). With the PD mini output on,
each **CONNECT** switches it off for 1s and back on; **LEAVE** after a
write does the same. On the rbmod carrier, the programming ports' fixed
5V supply provides these cycles instead. The check after the write
therefore searches the servo with the new values in effect. Without
either controllable supply, SEARCH + PROGRAM and SERVO PULSES at
1000-2000 are unavailable. LIMIT RUN's left card says
`ONLY THE SEARCH RUNS: PROGRAMMING NEEDS A PD MINI`, and the run
only reads the servo and searches. The report gives the value of 20k_sel
as read; it does not identify the servo type.

A run aborted inside a session leaves the port in programming mode with
the values last written. LEAVE gives it back to PWM; CONNECT and READ ALL
offer the restore. A run that fails inside a session gives the port back
with LEAVE itself, and the run's box stays on the left card. The
programmer's part of the run, with the supply values it keeps, ends once
that LEAVE is over. A LEAVE that fails leaves the port in programming mode,
and the programmer opens on the left card.

An AS5600 in use from the run's start that stops answering in a session
ends the run as it does in a search: after more than 300ms, or at a second
gap less than 10s after the start of the first, as an error
([Servo, Protections](Servo.md#protections)). The port stays in programming
mode as for any abort inside a session, and the bench, SAFE for the
session, is not asked to SAFE again.

## More

![MORE](img/servo-kst-more.png)

- **VERIFY** reads all registers and compares them with the image held:
  `Check passed. The servo matches the values already read.` or the count of registers that
  differ.
- **DISCARD EDITS** sets the draft back to the servo's values.
- **RELEASE PAIRING**, with [KST EXPERT MODE](#expert-mode) ON, sets
  register 1D to 00 after a 2s hold. What the servo does with the value is not known. A restore of
  the session's backup sets it back.

![Releasing the pairing](img/servo-kst-release.png)

## An interrupted write

A write is treated as interrupted if the link is lost, the IOmcu or panel
restarts, **ABORT** or a stop ends it, or no result arrives
[in time](#stops-and-losses). The record created before the write remains.
If saved on the card, it survives a power cycle of the bench.

![An interrupted write](img/servo-kst-doubt.png)

`Writing was interrupted. The settings may be incomplete.` stays until the
servo is read, with the pin of the write below it: `Do not use the servo. Connect it to GPIO 13 and tap READ ALL.` A record that holds no pin names the
port instead: `Do not use the servo. Connect it to port 1 and tap READ ALL.` Every control but **CONNECT**, **READ
ALL**, **RESTORE** and **LEAVE** is off. The read compares the servo with
the record:

| The servo holds | Message | Then |
| --- | --- | --- |
| the image before the write | `Is this the servo whose write was interrupted on GPIO 13?` `It has the old values. If this is the same servo, discard the record under RESTORE.` | the record stays until it is discarded |
| the image the write was to leave | `Is this the servo whose write was interrupted on GPIO 13?` `It has the new values. If this is the same servo, discard the record under RESTORE.` | the record stays until it is discarded |
| anything else | `The servo contains both old and new settings.` `Do not use this servo. Recover the backup with RESTORE.` | **RESTORE** offers the session's backup while the session lives, and `Settings before the interrupted write.` |

![The servo holds a mix](img/servo-kst-journal.png)

`Discard the record of the interrupted write.` in the restore list removes
the record without a write.

A servo that holds, register for register, the image before the write or
the image the write was to leave is either the servo of the write or a
second servo with the same settings. The panel cannot tell the two apart
and asks. The two lines stay on the SERVO tab, the write gate does not
open, and no write, restore or pairing release is sent. If it is the servo of
the write, `Discard the record of the interrupted write.` in the restore
list ends the question. If it is not, **LEAVE** keeps the record for the
servo of the write.

The record belongs to one servo. A servo read on another port, also on the
port of the same number of a servo node or of the bench, is not that servo, and neither is one with a register that holds neither the value of
the image before the write nor the value the write was to leave: `The interrupted write affected a different servo.` `It was connected to GPIO 13. Discard the record under RESTORE.` For a record that holds no pin the line names the
port: `It was connected to port 1. Discard the record under RESTORE.` Nothing is restored, edited or written while that
stands, and **RESTORE** holds the discard entry only. **LEAVE** and a
**CONNECT** of the write's servo bring the comparison above. One register is
exempt: the low register of a changed field that spans two registers.
The write plan may temporarily set it to a third value.

The comparison is made when the servo is read and when the record is
loaded: a record from a card mounted with a servo already read is compared
with that servo at once. A restore of the session's backup with no servo
read does not belong to a record that is held: the record stays as it is,
on the panel and on the card. With no record held such a restore makes its
own, with the backup as the image the servo is to hold. A record made
while no card is mounted is written to a card that is mounted later.

![Another servo than the record's](img/servo-kst-other.png)

Max. Duty lies in registers 01 and 02. A write cut between those two
leaves an image that breaks a hard limit, and the panel's restore, which is
a checked write, does not start from such an image. The restore of the
session's backup does. After a restart of the IOmcu in that state the
programmer reads the servo and writes nothing to it.

## Leaving

**LEAVE**, or the home tag in programming mode, asks to end the session and
to return the port to servo PWM. After a write, restore or pairing
release, a controllable servo supply (PD mini or the carrier's fixed 5V)
allows return through [the power cycle](#the-power-cycle): the output is
off for 1000ms, then on; the line stays low for 1000ms and then for
**WAIT BEFORE PWM** before PWM starts. In every other case the programmer leaves
without a supply cycle: the servo stays powered, a PD mini's output stays
on at its voltage and current limit, and the tester's signal follows on the
same port. Whether a servo that received frames and no write follows PWM
before its supply was off is not measured.

Leaving SERVO while a **CONNECT** is on its way, its supply cycle, its
entry or the read that follows, aborts it: the port goes back to servo PWM
and the PD mini's output or the carrier's PROG 5V goes off at once. On a
servo node's port, whose supply the leave does not switch, an entry or a read
that has begun runs to its end, and the port then goes back to servo PWM:
the IOmcu takes no LEAVE after a read that was cut. A **CONNECT** before its
entry is aborted, and its cycle switches nothing on any more. A servo that
answers no read loses its supply, which stays off. With STOP latched the
port keeps its session; it is let go when STOP is reset within 10s of the
leave. SERVO shown again before the read ends keeps the session.

Leaving SERVO with an open session does not send LEAVE. The session
continues and retains the port. A supply SERVO switched on, the PD mini's
output or the carrier's PROG 5V (by OUTPUT ON, by ARM, by a test or by
**CONNECT**), is the SERVO screen's, and while the port holds it the
output stays on after SERVO is left: an OFF would end the session and cut
a write on the wire. An ON SERVO asked for that is on its way when the port
takes the supply counts as switched on, also when it is reported on only
after the leave. The output goes off when the port lets go, or at once in the off
time of a supply cycle, which then does not switch it on again, unless
SERVO is shown again first. After
**LEAVE** on SERVO the output stays on until SERVO is left.

LEAVE PROGRAMMING opens with `The port returns to servo PWM. The supply stays unchanged.` and `The servo will receive the tester's signal and may move.`
After a write with a controllable servo supply (PD mini or the carrier's fixed 5V) the first line is
`LEAVE switches the supply off for 1s, then on. The port then returns to servo PWM.`, and **HOLD 2s TO LEAVE** sends the port's REBOOT operation
in place of LEAVE. After a write without a controllable servo supply, the page adds
`The written values take effect after the servo supply is switched off and on.` The
page warns before a session ends that could still restore a servo in
doubt. When no supply cycle is required, **HOLD 2s TO LEAVE** sends the port's
LEAVE operation, available from link version 4.15. This operation sends
no frame to the servo and no command to its supply. The port holds its line low for
[**WAIT BEFORE PWM**](#the-supply) and then gives the pin to the PWM
generator.

If no power cycle is due, the page uses the unchanged-supply message
even when a PD mini answers.

![LEAVE with a PD mini](img/servo-kst-leave-supply.png)
![LEAVE with nothing written](img/servo-kst-leave-plain.png)

With unwritten edits the page starts with `Unwritten changes will be lost.`
and lists each edit as the name, the servo's value and the draft's value:
`BOOST: 300.0 -> 262.5us`, in the order of the tabs. A value at fault for
a soft limit is in the warning colour. With [KST EXPERT MODE](#expert-mode)
OFF the values the tabs hide come first. With more values than lines the
last of these lines counts the rest: `and 4 more`. The buttons read
**HOLD 2s TO LEAVE WITHOUT WRITING** and **STAY**. **STAY** closes the page
and keeps the edits. The hold drops the edits, writes nothing and leaves
as above. With a servo in doubt the page keeps `Unwritten changes will be
lost.` without the list, and **STAY**.

![LEAVE with three unwritten edits](img/servo-kst-leave.png)
![The hold of LEAVE at 1s](img/servo-kst-leave-hold.png)

The state line reads `Leaving programming mode. PWM is still off.` and the
tester's controls stay off until the port reports PWM. The button reads
**ABORT** while the wait runs. Then `The port is back in tester mode.` and
the tester drives the port at once, with **SERVO TESTER** on that port
and **PORT PWM** on. The next **CONNECT** starts a new session with its own
read.

### The wait before PWM

**WAIT BEFORE PWM** is 0 to 10,000ms, 100ms by default. A **LEAVE** that
runs through the power cycle applies it after the cycle: the port holds the
line low for 1000ms after the supply reads on and then for **WAIT BEFORE
PWM** (IOmcu of link version 4.30 or later). The keypad takes
no value above 10,000ms, and no leave is sent with one. A wait of 0ms
ends at the IOmcu's next pass. The time left of a running wait is not
shown. The wait a servo needs is not measured.

| During the wait | Effect |
| --- | --- |
| **ABORT** | the port stays in programming mode with the session as it was; `LEAVE was interrupted before its wait ended: check the servo before you use it.`; **LEAVE** is taken again at once |
| **STOP** or a switch of the bench to SAFE, no controllable servo supply | the same line; the port stays in programming mode and asks for **READ ALL** |
| The servo supply reports off or is switched off: **STOP** with a controllable supply, or the supply's own protection | the same line; the supply stays off for 1000ms, then the port is in PWM |
| The link goes | as [a loss of the link](#stops-and-losses) |

During the wait after the power cycle the state line reads the same
`Leaving programming mode. PWM is still off.` The cycle has run: the
written values act from this power-up.

| During the wait after the power cycle | Effect |
| --- | --- |
| **ABORT** | the port stays in programming mode with the line low and the output on; `LEAVE was interrupted before its wait ended: check the servo before you use it.` The servo is out of programming mode and the session holds no servo; **LEAVE** is taken again at once and leaves without a second cycle, after **WAIT BEFORE PWM** |
| **STOP** | the port releases the pin and is in PWM; the output is off; the STOP line |
| The supply's output reads off or is switched off | the port is in PWM at once; `The supply cycle was stopped and the PD mini is off: switch it on on SUPPLY.`, with PROG 5V or the servo node's rail named where the port runs from it |
| The link goes | the port is in PWM, the output off |

### A port that is not left

The port refuses a leave while it asks for a read or holds a servo that a
write left in doubt.

| The port | A controllable servo supply is available | Line | Way out |
| --- | --- | --- | --- |
| asks for a read after a stop or an abort | yes | `Read the servo settings first. Tap READ ALL.` | **READ ALL**, then **LEAVE**; or **STOP**, which switches the supply off |
| holds a servo in doubt | yes | `What the servo holds is not certain, so the port stays held. Use RESTORE first.` and `STOP ends the session and switches the supply off.` | **RESTORE**, then **LEAVE**; or **STOP** |
| either | no | `The port is back in tester mode.` and `The session state was uncertain. PWM starts without a delay.` | none needed: the port is in PWM |

Without a controllable servo supply, **STOP** cannot switch the servo
off and leaves the port in programming mode. If the servo does not
answer, READ ALL cannot complete. The panel then sends POWER_CYCLED
instead of LEAVE. In this case, it changes only the port state: it sends
no frame, waits no time and leaves the external servo supply unchanged.
The record of an interrupted write remains for the next session.

### An IOmcu older than link version 4.15

Link versions 4.13 and 4.14 have no LEAVE. The panel sends none to them.

| A PD mini answers | The panel | Lines |
| --- | --- | --- |
| no | sends POWER_CYCLED, which changes the port's state only; the port is in PWM without a wait | `The port is back in tester mode.` and `PWM starts without a wait: update the IOmcu (0.17.0) to get one.` |
| yes | sends nothing: both operations these versions have for the step cycle the supply. The session stays | `Leaving with a PD mini requires IOmcu firmware 0.17.0 or later.` and `STOP ends the session and switches the supply off.` |

With a PD mini on such an IOmcu, **STOP** or the supply's output
switched off ends the session: the supply stays off for 1000ms and the
port is in PWM again.

### An IOmcu older than link version 4.30

Link versions 4.15 to 4.29 have no wait after the power cycle. The panel
sends such an IOmcu the cycle without it: the port is in PWM 1000ms after
the supply reads on, whatever **WAIT BEFORE PWM** holds. With **WAIT
BEFORE PWM** above 0 the message after it reads
`Supply switched off for 1s, then on. The written values take effect.` and
`WAIT BEFORE PWM did not act: update the IOmcu to use it.` With
0ms it is the message of a 4.30 IOmcu.

## Stops and losses

| Event | Effect |
| --- | --- |
| **STOP**, a latched stop of the bench | the running operation ends after the frame on the wire, at most 12ms; the write gate shuts; `Stopped: press STOP, then hold it 2s. Then CONNECT, or READ ALL if the port is still held.`; the port asks for **READ ALL** before anything else. The controllable servo supply (PD mini or carrier 5V) is switched off; the port returns to PWM 1000ms after the supply reports off |
| **ABORT** | the same, without the latch |
| The link goes | the write gate shuts, open pages close; a write under way is [interrupted](#an-interrupted-write) |
| An error of the bench ([Safety, Errors](Safety.md#errors)), or an operation that ends in a fault of the servo or the wire: no servo, a failed read, a servo that changed, a write that failed, was rolled back or torn, a verify that differs, a driver fault | a write under way ends first, with its read-backs: the IOmcu keeps the supply on until then and 150ms after, 10,000ms at most; the full read after it is cut. Then the controllable servo supply goes off; the port detects this and keeps it off for 1000ms and is in PWM again: `The programming ended, the supply went off or the IOmcu restarted.` An IOmcu older than link 4.31 keeps the supply on ([A programming port's supply](Safety.md#a-programming-ports-supply)) |
| The IOmcu starts again | its session and backup are gone; `IOmcu restarted. CONNECT, then READ ALL.` and `Switch the servo supply off and on first.`: the port is in PWM, and the servo was not led out of programming mode |
| The port reads PWM with a servo read, a write done or a read asked for, and no command of the programmer put it there | the servo's values and the backup are gone on the panel; `The programming ended, the supply went off or the IOmcu restarted.` and `Switch the servo supply off and on, then CONNECT.` An operation that ended in the same reading keeps its own line |
| The panel's control task takes no command for 2s | nothing is sent; `No result from the IOmcu. Tap READ ALL.` The command is withdrawn: the control task drops it when it leaves the queue, however late |
| The IOmcu refuses an exchange of an operation it has taken | the line of the refusal; the values on the panel are not edited, saved or written before a **READ ALL** that ends |
| 3 exchanges with the IOmcu in a row stay unanswered | `No response from the IOmcu. Tap READ ALL.`; after a read or a verify the values on the panel are not edited, saved or written before a **READ ALL** that ends |
| No result of an operation for 30s, counted from the last time the port reported the operation running or planning, or for 120s from its start however long the port reports it running | the operation is aborted; `No result from the IOmcu. Tap READ ALL.`; the values on the panel are not edited, saved or written before a **READ ALL** that ends; a write is [interrupted](#an-interrupted-write) |
| The result of an operation the programmer has stopped waiting for arrives | it ends no other operation: an outcome counts for the request whose number it carries. **ABORT** reaches an operation the port still reports running |
| The IOmcu reports a result, a refusal or an outcome this panel has no line for | `This panel does not know the IOmcu's answer: update the panel (code 255).`, with the code's number; a result is handled as a failed operation |

Every refusal of the port and every result of the session has its own
line. [The link page](LinkKST.md) lists the codes.

## Limitations

- A running write shows the count of registers it sets and the frames
  sent. The register under way is not on the link page and is not shown. A
  restore of the session's backup and a pairing release show the frames
  only.
- The screens write `us` for µs: the font has no micro sign.
- The record of an interrupted write is read from the card when the panel
  starts, and from a card put in later when the programmer mounts it. A
  record the panel already holds stands, before and after the servo is
  read back: the record on such a card is not read then, and the next
  record written replaces it.
- Card insertion and removal are checked when the programmer opens, an
  action is tapped, and at the press and the completed 2s hold of **WRITE
  n VALUES**; the slot is not monitored continuously.
- The time a mount attempt without a card holds the screen is not measured.
- On boards where the PD mini supplies the programming ports, SUPPLY's
  limits and trip settings remain editable while a port is in use. Its
  set points and **OUTPUT ON** are locked.
- With the IOmcu unpowered and the servo fed from another supply, a
  servo that drives the signal wire above 3.63V exceeds the rating of
  GPIO 13 ([the signal level](#the-signal-level)).
- On boards without the carrier's fixed 5V, selecting the simulated
  supply (no PD mini wired) dims the same controls. The programmer cannot
  change the external supply that actually powers the servo.
- The PORT button and the segments **SERVO TESTER** and **PORT PWM** follow the port's state one
  frame of the screen after the control task does. The control task holds
  the page of the port and the tester's commands from its own reading of
  the port.
- The panel integration code in `firmware/panel/main/` is outside the host suite: the command queue between the screen and the control task, the
  point where the control task drops a withdrawn command, the hand-over
  of the port's state to the page and the tester, and the card's file
  calls.
- Whether a servo follows PWM after a session without a write, before its
  supply was off, is not measured. The programmer leaves such a session
  without a supply cycle.
- **VERIFY** after a write reads the registers in programming mode, before
  the power-up the values act from. It does not show what the servo acts
  on; a **CONNECT** after **LEAVE** reads that.
- A **LEAVE** through the power cycle on an IOmcu older than link version
  4.30 holds the line low for 1000ms after the supply reads on and does not
  apply **WAIT BEFORE PWM**.
- The chosen off-time is 1000ms. The shortest time without power that
  ends programming mode or makes a written value act is not measured; 4s
  and more worked on one Chaservo. Whether KST servos need the cycle as
  the Chaservo does is not measured.
- Without a PD mini or carrier supply to switch, power the servo up
  manually 1s before the sync is sent. The longest time after a power-up a servo still takes the sync is
  not measured.
- The type set on **TYPE** is the operator's word. The panel cannot check
  it: no register holds the series.
- With a PD mini answering and an IOmcu older than link version 4.15,
  the port is not left from the programmer: **STOP** or the supply's output
  switched off ends the session, with the supply off.
- With a controllable servo supply, a port holding a servo whose state
  is uncertain is released by
  **RESTORE** and **LEAVE**, or by **STOP** with the supply off.
- **WAIT BEFORE PWM** is not applied by an IOmcu older than link
  version 4.15, not after the power cycle by one older than 4.30, and not
  when leaving a port in doubt without a controllable servo supply.
  The wait a servo needs is not measured. The time left of a running
  wait is not shown.
- Without a PD mini the programming voltage and the current limit are not
  applied.
- The error code the card's file system gives for a write-protected card
  is not known. A code other than read-only file system, access denied
  and operation not permitted shows `The card did not take the file, nothing written to the servo. Insert it again.` in place of
  `Not saved: take off the card's write protection. If it stays, check BENCH/KST/CONF on a computer.`
- The proposed names end at `KST999`. With that name taken the next free
  number is proposed, and the highest number is then not the latest file.
- A page behind the first 64 files reads the directory once more per 64
  files in front of it. The time this takes is not measured; the panel
  waits 5s for a page.
- A write without a card leaves no backup file. The session's backup is
  then the only copy of the servo as found and ends with **LEAVE**, an
  IOmcu restart or a power loss of the bench.
- A session's first write with a mounted card needs free space on it.
- A servo file carries the servo type the operator set, V6 or V8, and no
  other identity. A file of one V8 servo loads into any servo set as V8.
- A servo file restores the editable fields only:
  [what it does not restore](#what-a-file-does-not-restore).
- The list shows 5 files a page, sorted by name, and has no search. Files
  are not removed or renamed on the panel.
- The record of an interrupted write names its port and holds the servo's
  values. A second servo on that port whose 32 registers equal the image
  before the write or the image the write was to leave is not told apart
  from the first: the panel asks, and the answer is the operator's.
- Without a card the record of a write is lost at power off.
- A mounted card that does not take the record stops every write: a card
  taken out after the mount, a write-protected card, or a card on which
  `BENCH/KST/CONF/KST.TXT` or `BENCH/KST/CONF/KST.NEW` is a folder, or a
  level of `BENCH/KST/CONF` is a file. Each attempt ends with `The card did not take the file, nothing written to the servo. Check the card.` The panel keeps such a
  card mounted, except a card taken out, which the next look at the slot
  lets go ([Screens](Screens-bench.md#the-sd-cards-format)). A panel started without a card holds the record in
  memory and writes.
- The record of a write that ended is cleared on the card after the write,
  by a file write of its own that is repeated every 5s until the card
  takes it. A power loss before it leaves the record of a finished write:
  at the next read the panel asks whether the servo is the record's.
- The record of an interrupted write found at power-on is shown in the
  programmer only; no other screen announces it.
- A servo whose image breaks a hard limit as read can be read and saved.
  A write to it is refused.
- LEFT ANGLE and RIGHT ANGLE are the vendor tool's numbers; their unit is
  not known.
- The supply voltage a servo needs in programming mode is not measured.
  The floor is 4.8V.
- A session has no idle timeout. From **CONNECT** to **LEAVE**, it keeps
  the port, the servo stays in programming mode and its controllable
  supply stays on, including the carrier's fixed 5V. Changing screens does
  not end the session. It lasts while the bench remains powered, unless
  **STOP**, link loss or switching off the servo supply ends it.
- A card put in while the panel runs is read by the task that draws the
  screen. The screen does not change and takes no touch for the time of
  that read. The time is not measured.
- The 120s an operation is given from its start are chosen. The time the
  longest write takes on a servo is not measured.

## Measurements still open

Items 2, 4 and 7 include observations from one bench session with a
Chaservo (2026-10-16). Item 14 records observations of V8 servos whose
models were not noted. The remaining measurements are still outstanding.

1. The line's electricals on the port's path: levels of bench and servo,
   which side holds the line low at idle, the pull-down, the servo's output
   impedance, and the time both sides drive.
2. The motor's state in programming mode. A written value does not act
   at once: a Chaservo acted on LEFT ANGLE and RIGHT ANGLE only after its
   supply was off and on again. Other registers are not measured.
3. What the servo does with a PWM pulse in programming mode, and with a
   frame outside it.
4. Persistence: a written value survived one power cycle on a Chaservo.
   More than one cycle and a commit step are not measured.
5. Write reliability: 1000 writes with read-back, the count that do not
   take, the count of registers that change unasked, the spread of the
   reply delay.
6. The read error rate on a 1m lead with other servos moving on
   neighbouring outputs: 100,000 reads.
7. The timing of entry and of exit. A Chaservo entered programming mode
   only from a power-up, with the sync 1000ms after it, and followed no PWM
   after a write until its supply was off for 4s or more. Open: the
   shortest time without power, the longest time after a power-up a servo
   takes the sync, whether a servo follows PWM after a session without a
   write, the wait it needs before the first pulse, and KST servos.
8. The effect of each editable setting, using a servo that may be damaged:
   position, travel time, stall current, idle current and oscillation
   as a function of the setting.
9. The tolerance of the transmit rate around 25.40µs a half-cell, and the
   shortest gap between frames the servo accepts.
10. A second servo of the same type, and other generations: fingerprint,
    reply timing, half-cell.
11. Open encodings: the NEUTRAL constants, the 2 unconfirmed STRETCH
    codes, the angle fields in Gyro Servo mode, and whether the vendor tool
    enforces the ranges it labels.
12. A servo written here is read by the vendor tool with its card.
13. The model of the servo the layout was taken from.
14. 20k_sel does not separate the generations: V8 servos were connected,
    the wing servos read with 20k_sel set, as V6 would, and a servo that is
    no wing servo with it clear. The models were not recorded. The operator
    sets the type.
15. A save, a list and a load on a card: the time each takes against the
    5s limit, and a card removed during a save.

## Tests

`test_prog_link` checks the panel's target selection and the port's pulse
switch for all 16 pairs of reported and requested values. Cases include
a port without a pin, a target change waiting for an idle bench, an IOmcu
restart and a port held by a programmer. `test_settings_screen`
runs a held setting against every call that changes one, and `test_servo_target` the
two controls of the PROG PORT entry of OUTPUTS. `test_kst_card` runs the card's side
of the files on a card held in memory. `test_kst_prog` and `test_kst_prog_card` run the model and
`test_kst_panel` and its siblings the overlay, both against the IOmcu's port, a supply
model and the servo model through the link's dispatcher: the supply's
ranges at their ends and one step outside, the wait at 0ms, 10,000ms and
10,001ms as the leave's wait, an abort, a switch to SAFE and a supply that goes
off in the wait, a leave on link versions 4.13 and 4.14 with and without a
PD mini, **STOP** during a leave, every limit at its edge, the 2s holds on both sides of the
threshold, every refusal and result with its line in both languages, the
write's 2s hold (a tap, a release before 2s and a hold of 2s, on the tab
and in the footer), a refusal at the press, the lines of LEAVE PROGRAMMING
with unwritten edits for 1 value, for more values than lines and for a
value past a soft limit, **CANCEL** that keeps the edits and the hold that
drops them, a soft limit asked again for a value further from
the servo's, the
state line and the tab's line of a running write, a message that goes when
its condition ends, the rows that take no tap, the SERVO tab's head, no
comma in a number of the German table, a
write cut by a link loss, a restart, **ABORT** and **STOP**, a card that
fails, and the timeouts across the 2^32ms wrap of the clock. `test_kst_panel_files` runs the
servo files against a card model: every name result, every kind of file,
both servo types and their mismatch in both directions, every refusal,
the 5s limit, a first write with a card that is full or failing.
`test_kst_prog_cycle` runs the power cycle against the IOmcu's port, a
PD mini model whose output powers the servo model, and a servo that enters
programming mode from a power-up only and acts on a written value from the
next one: **CONNECT** with the output on (off, still off and no sync at
999ms, on at 1000ms, the sync 1000ms after the power-up), with the output
off and without a PD mini; **ABORT**, **STOP**, an arm, a target change and
a link loss in the off time; the cycle across the 2^32ms wrap of the
clock; **LEAVE** after a write with and without a PD mini, without a
write, with **ABORT**, **STOP** and a link loss in its cycle, on an IOmcu
without LEAVE and for a session the panel did not see begin; the wait
after that cycle at 0, 1, 3000 and 10,000ms, with **ABORT**, **STOP**
before and after an **ABORT**, a link loss and the output switched off in
it, across the 2^32ms wrap, and on an IOmcu below link version 4.30 with
and without a wait.
`test_kst_panel_type` runs the TYPE row, the type asked before a load, a
cancelled list, a save of the type set, the lines after a write and on
LEAVE's page with and without a PD mini. `test_kst_panel_limrun` runs the
limit run with the servo behind the PD mini's output, and without a PD
mini, where it writes nothing, and a run whose read session's LEAVE asks
nothing about the set points. `test_servo_restore` runs SERVO's question
after a LEAVE that leaves the output on: after KST and Hitec, YES, NO, YES
above 6.0V through HV SERVOS ONLY, a port that holds the supply, SERVO's
keypad and question and OUTPUT ON's hold before it, an OFF, an error's
OFF, OUTPUT OFF and a STOP, OUTPUT OFF while it or the HV warning stands,
set points that do not differ, one moved, a
lowered cap, and the question as drawn in both languages: OUTPUT IS ON in
its frame, YES and NO each pressed; no question on a board whose ports run
from their own supply, where a session does not hold the SUPPLY screen;
and no question at an end of the hold without a LEAVE, at a LEAVE of one
programmer under the other's hold, or when the ports turn to their own
supply under a session; and the question once at the release of the
SUPPLY page's word after a LEAVE, and not after another end. `test_kst_panel_leave` and `test_hitec_panel` run
the same end to end: a LEAVE offers the set points back; a STOP, a lost
link, a restart of the IOmcu and RELEASE PORT offer nothing; a KST LEAVE
asks at the release of the SUPPLY page's word that the Hitec overlay
passes on.
`test_kst_prog_cycle` and `test_hitec_prog_safe` count the LEAVEs that
end in PWM (`kst_prog_leaves()`, `hitec_prog_leaves()`) and none of the
other ends. `test_kst_file` runs format 1 and format 2
files: the type line, its absence, a format-1 line against 20k_sel.
`test_kst_panel_nocard` runs the writes without a card: the first write, a restore and a pairing release,
a hold released early, a card mounted between two writes and a card
removed under the write's hold, which writes nothing until the next hold;
`test_kst_panel_frame` runs that hold on the tab and in the footer. A command the control task takes after
its 2s have passed reaches no wire, for every kind of operation; a
refusal at each later exchange of each kind of operation asks for
**READ ALL**; every result code of the session has a class, and a code
without one fails the test; a restore that the card keeps from starting
at each file step leaves the pending values; the gate at the answer of the
servo's file and of the record, with the gate shut, the port in
PWM, another port held, the port running an operation, a status not read,
ARMED from the IOmcu and from the screen, STOP, and nothing changed; an
ARMED that ends before the answer lets the write go; a record from a card
mounted before and after the read, of the same and of another servo.
