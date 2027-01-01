# Servo programmer for Hitec servos

<sub>**English** · [Deutsch](HitecProgrammer-de.md)</sub>

On the HITEC screen you change the settings stored in a Hitec servo, for
example center, end points and direction. You need only the servo. It is best to
have an SD card in the panel: the RCbench saves the old values on it before the first write.

![A servo sits in the programming port (J1), the right one of the two connectors for servos, on the place at the far left. The orange signal wire is on top](img/first-servo-program.png)

Plug the servo into the programming port (J1), signal (orange, yellow or white) on
top. Only on the older carrier V1 does it go at the bottom. An HV (high-voltage)
servo goes here too.

Open SERVO from the menu, then HITEC. First tap PORT and choose the place, for
example J1-1 at the far left. Then choose under SERIES what you have: D SERIES for servos like the
D485HW, CLASSIC for HS-5xxx and HS-7xxx. After that, hold CONNECT for 2s. Go
on: [CONNECT](#connect) and [Editing](#editing).

The programmer reads a Hitec servo's settings over its signal wire,
shows both decoded and stored values, and writes edited values back.
Before every write, it records the
servo's current values. You can also save settings to a file, load a file
into the draft and restore the session's backup.

The HITEC screen covers the left card of [SERVO](Screens-bench.md#servo). The home tag returns to the
hub while the programmer holds no port; the session has no CLOSE. The
right card is the READY card with PORT, SERIES, the supply **CONNECT**
switches and the servo read, and the footer's middle slot is the session's
**WRITE n VALUES**; the screen has no **ARM**
([Screens: Programmer](Screens-bench.md#programmer)). The tile is grey with `IOMCU HAS NO SERVO PWM`
and cannot be opened while the IOmcu, the RP2350 board, reports no servo PWM
(pulse-width modulation), including when the IOmcu does not answer.

The READY card's SERIES row, the second of its four rows, reads D SERIES or
CLASSIC, the series the next CONNECT enters (SET_HITEC_SERIES). A tap opens
the two over the left card; a pick is saved at once and reloads the
programmer's options. While the session holds the port, or a CONNECT is
under way, the row shows the session's series and a tap names
`Tap LEAVE first: the session keeps its series.` in the alert band.

![HITEC's SERIES choice over the left card](img/servo-hitec-card-series.png)

Hitec is a name or trademark of its owner. rcbench is independent and is
not affiliated with, endorsed by or sponsored by that owner. The name
identifies the servos the programmer supports.
[Legal notice and disclaimer](../README.md#legal-notice-and-disclaimer) holds
the project's notice.

Two series are read and written:

| Series | Servos | Wire | Read | Written |
| --- | --- | --- | --- | --- |
| D SERIES | D485HW and the other D series servos | 115,200bit/s, inverted | 21 registers | the registers of each changed setting 20ms apart, the save (0x70 = 0xFFFF), 100ms, the restart (0x46 = 1), 1000ms, then the 21 registers read back |
| CLASSIC | HS-5xxx and HS-7xxx | 19,200bit/s | 100 cells: 0x00 to 0x23, 0x30 to 0x53, the name 0x60 to 0x6F, the date 0x70 to 0x73, the serial 0x80 to 0x87, and the version | each changed cell, then the balance in cell 0x1C, each answered `+ +`, 2ms apart; then cells 0x00 to 0x23 read back |

The register model and its encodings come from 1 D485HW (2026-10-20) and
from 1 HS-5645MG, 1 HS-7955TG and 1 HS-5955TG (2026-10-18 to 2026-10-20)
([`protocols/hitec`](../protocols/hitec/README.md)). The protocol page is described in
[The programming port for Hitec servos](LinkHitec.md).

![The programmer with the tester holding the port](img/servo-hitec.png)

## Constraints

- The IOmcu runs protocol 4.23 or later. With an older one the SERVO tab
  says `This IOmcu cannot program a Hitec servo yet: update it.` and
  `Update the IOmcu to version 0.21.1 or later.`
- SERVO TESTER on SETUP > OUTPUTS is set to a port, PORT 1, PORT 2,
  PORT 3 or PORT 4, and
  the port names a pin. With OUTPUTS the head reads `NO PROG PORT SET`
  and CONNECT says `Use the programming port to program a servo.`
  On the rbmod carrier with an IOmcu of protocol 4.48 or later the PORT
  row chooses the port: a tap on its label opens J1-1 to J1-4, and
  CONNECT without a port says `Tap the PORT row and choose a programming
  port.` ([Servo programmer: The port on the rbmod carrier](ServoProgrammer.md#the-port-on-the-rbmod-carrier)).
- The bench is SAFE. CONNECT is refused on an ARMED bench, on one asked to
  arm and with a finger on ARM: `Tap DISARM first. The port cannot be taken
  over while ARMED.` A latched STOP refuses it too:
  `Stopped: press STOP, then hold it 2s.`
- A classic servo enters programming mode only at power-up, so the bench
  must be able to switch its supply off and on. CONNECT for CLASSIC needs
  either a responding PD mini or the rbmod carrier's switchable fixed 5V
  supply. Without either, it says `Classic servos need a PD mini, as the bench must switch their supply: set one up on SUPPLY.`
- Hitec D receive under MORE selects the line mode for a D series servo:
  PULL-UP or PRECHARGE
  ([Receive mode](LinkHitec.md#receive-mode)). CONNECT waits until the
  IOmcu holds that mode: `The IOmcu is still setting the receive mode: wait a moment, then CONNECT.`
- When the PD mini supplies the servo, the programming voltage uses the
  KST programmer's setting (SET_SERVO_PROG_V, MORE > PROGRAMMING VOLTAGE).
  A Hitec session uses 4.8V to 6.0V: a higher setting is limited to 6.0V,
  and the SERVO tab says
  `Hitec programming runs at 6.0V or less.` The current limit is 50mA to
  3000mA. Both have to lie inside the SUPPLY limits, or CONNECT says
  `Programming voltage or current exceeds the SUPPLY limits.` The rbmod
  carrier uses its fixed 5V supply instead; the PD mini's set points and
  SUPPLY limits do not control that supply.

## The SERVO tab

The rows stand in the order of the work, as on KST: the head, READ ALL
and the brand's slot, FILES and MORE, RESTORE and WRITE n VALUES.

| Line | Column 0 | Column 1 |
| --- | --- | --- |
| 0 | head: port and supply | CONNECT, ABORT, WAIT, LEAVE, RELEASE PORT, 260px |
| 1 | SERVO: READ ALL | SERIES before CONNECT, AFTER STOP while the port is held |
| 2 | FILES | MORE |
| 3 | RESTORE | WRITE n VALUES, 220px |

| Row | What it does |
| --- | --- |
| Head | Two lines: the port and its GPIO with the series, `GPIO 13 PROG PORT 1  D SERIES`, on the rbmod carrier `J1-1 PROG PORT  D SERIES`; there a tap on them before CONNECT opens the list of the programming ports, then the receive mode and the supply CONNECT sets, `RX PRECHARGE  5.0V 1000mA` (`SUPPLY AS IT IS` for a D series servo with neither a PD mini nor the carrier's fixed 5V supply). The first line is in the warning colour while no port is set. The 260px button reads CONNECT, ABORT while the port moves into programming or a read runs, WAIT, LEAVE while the port is held, and RELEASE PORT while another session holds it |
| SERVO | READ ALL reads the series' set again. The model read, `D485HW` or `HS-5645MG`, stands on the READY card's SERVO row and on the bottom line |
| SERIES | Before CONNECT: D SERIES or CLASSIC; kept with the SERVO settings (SET_HITEC_SERIES), the same value as the READY card's SERIES row. While the port is held the head names the series and AFTER STOP takes this place |
| AFTER STOP | While the port is held: CLEAR after a switch to SAFE at the bench: the IOmcu clears the port's STOPPED flag and the read goes on, or the entry again where the supply went off |
| FILES | The servo files on the card, a save and a load ([Servo files](#servo-files)); off until the port is held |
| MORE | The programming voltage and current limit, each on the keypad, and [Hitec D receive](#hitec-d-receive), while the tester holds the port. While the port is held: DISCARD EDITS with an edit standing, REPAIR CHECKSUM with a classic checksum that is wrong, and FACTORY DEFAULT for a classic servo read ([FACTORY DEFAULT](#factory-default)) |
| RESTORE | The session's backup back to the servo, while it differs from the servo; the unit confirmed where the bench cannot check it ([Restore of the session's backup](#restore-of-the-sessions-backup)); while a record of an interrupted write stands: the values before it back to the servo, or the record discarded ([The record of a write](#the-record-of-a-write)) |
| WRITE n VALUES | The draft to the servo after a 2s hold ([Writing](#writing)); `WRITE 1 VALUE` for one, off with none |

The notes start 8px under the last line of rows: the state line with the
port's current operation first. The last message stands on the bottom line
above the footer. Notes that need more rows than stand between the two
turn over: `1/2` stands at the right of the last note row, and a tap on
the notes shows the next page. Every control is at least 48px tall and ends
4px above the alert band, as in the KST programmer
([Screens](Screens-bench.md#programmer)).

![A D485HW read](img/servo-hitec-read.png)
![The SERIES list](img/servo-hitec-series.png)
![A read under way](img/servo-hitec-reading.png)
![CONNECT at 1s of its hold](img/servo-hitec-connect-hold.png)

## CONNECT

Where the session switches the servo's supply, the carrier's PROG 5V, a
PD mini that answers, or any CLASSIC session, CONNECT is a 2s hold, as on
KST ([Servo programmer, The port](ServoProgrammer.md#the-port)): the steps
below start when the hold completes. A D series servo the operator powers,
with neither, takes a tap. A release before 2s sends nothing and
shows `Hold 2s to connect and switch the port's supply on.` RELEASE and
LEAVE on the same button take a tap; ABORT acts on the press.

With no PD mini and no PROG 5V, CONNECT of a CLASSIC servo is grey and
takes no hold. A tap says `Classic servos need a PD mini, as the bench must switch their supply: set one up on SUPPLY.`, and the READY card's PD MINI row reads `NEEDS A PD MINI` in
red. The other reasons that grey it are in
[Button colours](Screens.md#button-colours).

1. OPEN: the IOmcu takes the port out of PWM mode. After 50ms without
   pulses, the wire driver takes over with the line released.
2. The entry:
   - D series: with a controllable supply, POWER uses an off time of 0ms,
     followed by a 1000ms start-up wait. It uses the programming voltage
     when a PD mini answers, or the carrier's fixed 5V supply. With
     neither, the external supply stays as it is.
   - Classic: POWER with the supply off, 500ms from the read that shows it
     off ([LEAVE](#leave) has the whole off time), then on, and a LISTEN
     for the servo's `+`; the servo's second `+` follows 250ms to 267ms
     later; 0x67 then reads the version. An IOmcu of link protocol 4.47 or
     later takes both `+` in the POWER's LISTEN and checks their spacing
     itself, so the second `+` waits for no step of the panel
     ([The classic entry in one transaction](LinkHitec.md#the-classic-entry-in-one-transaction)).
     This runs on the panel's own ports and on a servo node's ports. An
     older IOmcu gets a LISTEN of its own for the second `+`, and a servo
     node with one refuses the classic series
     ([Servo, Programmers on a node port](Servo.md#programmers-on-a-node-port)).
3. READ ALL: the series' set, each address with 3 tries.
4. The model is identified: D series by register 0x00 (34485 is the
   D485HW), classic by the name cells. The message names it:
   `D series servo, model 34485, ID 0.` or
   `Classic servo HS-5645MG, version 0x16.` A model the register model does
   not name is read in the layout of the closest one, and the SERVO tab
   says which: `Unknown model. Fields are interpreted as for the D485HW.`

In the host model (`test_hitec_prog`) a D series CONNECT takes 2.4s, 1.2s of
it the entry, and a classic one 4.2s at a frame of 16ms and 7.6s at one of
33ms: a classic read takes 2 frames a cell. On the bench these times are
not measured.

While the port is held:

- ARM is drawn disabled. A press on it arms nothing and shows
  `Cannot switch to ARMED: the servo programmer holds a port. Open it on SERVO, tap LEAVE.` in
  the alert band, on SERVO's other screens and on MOTOR & ESC alike; HITEC
  itself has no ARM. STOP works. DISARM has
  nothing to end: the bench cannot be ARMED while the port is held.
- When the PD mini supplies the programming ports, its set points and
  OUTPUT ON on the SUPPLY screen are locked. A press says `Servo programming holds the supply: tap LEAVE there first.` OUTPUT OFF works, and so does a tap on the
  READY card's PD MINI row while it reads ON. From protocol 4.29 the IOmcu
  holds its SUPPLY page from OPEN to CLOSE as well
  ([The supply while a port is held](LinkHitec.md#the-supply-while-a-port-is-held)).
  The set points from before CONNECT come back after LEAVE once the output
  is off, or onto the live output through SERVO's question after a LEAVE
  that leaves it on ([LEAVE](#leave);
  [Servo programmer, The supply](ServoProgrammer.md#the-supply)). The
  carrier's fixed 5V supply does not lock the PD mini.
- The KST tile and MOTOR & ESC's TARGET row take no press, and
  ESC STICK does not start a run.

## The value tabs

MOTION, TRAVEL, PROTECT and INFO show the draft: what the last full read
found, with the edits not written yet. A value that fits its encoding shows
decoded with the stored value in brackets beside it, `CW (0)`; one that
fits no known encoding shows as `RAW 1234` in the warning colour. A
writable value takes a tap while the port is held and not stopped
([Editing](#editing)). While the values take an edit, the tab's notes end
with the hint every servo programmer shows:
`Tap a value to edit it. * marks a change. WRITE n VALUES writes the changes.`

| Tab | D series | Classic |
| --- | --- | --- |
| MOTION | SPEED, DEAD BAND, SOFT START | SPEED, DEAD BAND, RESOLUTION |
| TRAVEL | NEUTRAL, LEFT END, RIGHT END in servo counts with degrees, the unit named in the labels `NEUTRAL (COUNTS)`, `LEFT END (COUNTS)`, `RIGHT END (COUNTS)` (220° over 16383 counts, 8192 the center; RUDDER AUTO shows end points in the same counts), DIRECTION, [MOVE SERVO](#move-servo) | CENTER in microseconds, LEFT END, RIGHT END as raw values (unit unknown), DIRECTION |
| PROTECT | FAILSAFE (OFF, LIMP, or a position in microseconds), OVERLOAD PROTECTION, SMART SENSOR, SENSITIVITY (raw) | FAILSAFE, FAILSAFE POSITION, OVERLOAD PROTECTION |
| INFO | MODEL, ID, POSITION, and registers 0x04, 0x22, 0x8A, 0x8C, 0xD4 and 0xD6 raw | MODEL, VERSION, DATE, SERIAL, CHECKSUM |

A classic image whose cells 0x00 to 0x1C do not sum to 0 modulo 256 shows
CHECKSUM `WRONG` and the note `The checksum of 0x00-0x1C is wrong: the servo may ignore PWM or draw much current. Use REPAIR CHECKSUM.`
An HS-7955TG with a wrong checksum drew 0.88 to 0.89A under ARM and SWEEP,
at the PD mini's 1.00A limit, the supply falling to 4.0 to 4.2V; with a
correct checksum it draws 0.12 to 0.28A (one servo, measured once).
MORE > REPAIR CHECKSUM writes the balance in 0x1C.

![TRAVEL of a D485HW](img/servo-hitec-travel.png)
![MOTION of a D485HW](img/servo-hitec-motion.png)
![PROTECT of a D485HW](img/servo-hitec-protect.png)
![INFO of a D485HW](img/servo-hitec-info.png)
![An HS-5645MG read](img/servo-hitec-classic.png)
![TRAVEL of an HS-5645MG](img/servo-hitec-classic-travel.png)
![PROTECT of an HS-5645MG](img/servo-hitec-classic-protect.png)
![INFO of an HS-5645MG](img/servo-hitec-classic-info.png)

## Editing

A value is edited in the draft on the panel. Nothing reaches the servo
before [WRITE n VALUES](#writing). A value that differs from the servo's has
a cyan `*` before it.

| Parameter | Editor | Values |
| --- | --- | --- |
| D series SPEED | keypad | 10% to 100% in steps of 10% |
| D series DEAD BAND, classic DEAD BAND | list | steps 1 to 5 |
| D series SOFT START | list | 20%, 40%, 60%, 80%, 100% |
| D series NEUTRAL, LEFT END, RIGHT END | keypad | 1 to 16383 counts; LEFT END below NEUTRAL below RIGHT END |
| D series DIRECTION, classic DIRECTION | list | CW, CCW |
| D series FAILSAFE | list, then the keypad for POSITION | OFF, LIMP, or a position of 900us to 2100us |
| D series OVERLOAD PROTECTION, classic OVERLOAD PROTECTION | list | OFF, 10% to 50% in steps of 10% |
| D series SMART SENSOR, classic FAILSAFE | list | ON, OFF |
| D series ID | keypad | 0 to 255 |
| classic SPEED | keypad | 10% to 100% in steps of 10% |
| classic CENTER | keypad | 900.00us to 2100.00us in steps of 0.25us |
| classic LEFT END, RIGHT END | keypad | 0 to 255, raw |
| classic FAILSAFE POSITION (HS-5xxx) | keypad | 900.00us to 2100.00us in steps of 0.25us |

The ranges and steps come from `protocols/hitec/hitec_reg.c`. The keypad
shows the range. It rejects values outside the allowed steps and D series
positions in the wrong order, with the reason:
`This setting does not take that value: choose another one.` or `The three positions are out of order: set LEFT END below NEUTRAL below RIGHT END.`

An edit also changes dependent values in the draft, as the vendor programmer
does. D series DIRECTION mirrors NEUTRAL and both ends. Classic CENTER sets
both end points to 0x10; classic DIRECTION swaps them and takes the failsafe
position from factory cells 0x49 and 0x4A. Every classic edit recalculates
the balance in cell 0x1C. A D series DIRECTION stored as neither 0 nor 1 is
changed alone, without mirroring. Editing a raw value replaces it with the
selected value from the table. DISCARD EDITS under MORE restores the raw
value in the draft.

### A value that needs a second look

A value that breaks a soft rule opens CHECK THIS CHANGE with the field's
line, `SPEED: 100% -> 20%`, the servo's value first, and one line per rule.
**HOLD 2s TO APPLY** takes it; **CANCEL** or the home tag leaves the draft as
it was.

| Rule | Warning |
| --- | --- |
| SPEED below 30% | `A slow servo can cause loss of control of the model.` |
| DEAD BAND below the servo's | `A narrow DEAD BAND can cause back-and-forth movement and heat.` |
| OVERLOAD PROTECTION switched off | `Without overload protection a stalled servo heats up.` |
| an end point other than the servo's | `End point changed. The servo travel per stick movement changes too.` |
| NEUTRAL or CENTER other than the servo's | `The center shifts. One side moves closer to the mechanical stop.` |
| DIRECTION reversed | `Direction reversed. Check all control surfaces before flight.` |
| a failsafe position more than 300us from 1500us | `Failsafe position is far from the center.` |

A confirmation covers that value and values closer to the servo's value
on the same side. Moving farther away or to the other side requires another
confirmation. For example, if LEFT END is 3300 and you confirm 3351, 3301
is accepted without another question; 3299 and 3352 require confirmation.
The comparison uses the last full read. A write, a read or DISCARD EDITS
clears all confirmations. A stored value with unknown encoding cannot be
compared, so every change to it requires confirmation.

![SOFT START's list](img/servo-hitec-list.png)
![An edited value](img/servo-hitec-edit.png)
![SPEED on the keypad](img/servo-hitec-keypad.png)
![CHECK THIS CHANGE](img/servo-hitec-soft.png)
![OVERLOAD PROTECTION's list of 6 entries](img/servo-hitec-overload.png)
![SPEED under the finger](img/servo-hitec-row-down.png)

## MOVE SERVO

MOVE SERVO, the row under DIRECTION on a D series servo's TRAVEL tab,
moves the horn to the NEUTRAL, LEFT END or RIGHT END being edited, inside
the held session, while the bench stays SAFE. It needs a PD mini with its
output on and DIRECTION CW, and a 2s hold switches it on. It never saves.
While it runs, FIND STOP in DIRECTION's place searches for the stop of
one side and sets LEFT END or RIGHT END in the draft, writing nothing.
[MOVE SERVO on the Hitec programmer](HitecMove.md) describes the page, the
`-`/`+` keys, the judges, the end, FIND STOP and every refusal and
message.

![MOVE SERVO on, LEFT END followed](img/servo-hitec-move-on.png)

## The write gate

Every write of the model checks a write gate; it is shut by default. A 2s
hold that sends a write (**WRITE n VALUES**, the hold page of RESTORE,
REPAIR CHECKSUM or FACTORY DEFAULT) opens it until that operation ends,
read-back included. The operator sees no switch: the hold is the consent.

The gate shuts:

- at every entry of the SERVO screen,
- at every CONNECT and every LEAVE,
- when the link to the IOmcu goes,
- at a STOP and at a switch to SAFE at the bench,
- when a write does not end verified,
- when a read finds other values than the ones held.

It opens only with the port held, the servo in programming mode and read,
the port not stopped, the bench SAFE and no STOP latched. Where it does
not, a press on **WRITE n VALUES** starts no hold, and the tab names the
reason at once.

## Writing

**WRITE n VALUES** counts the differences between the draft and the servo.
It stands on the SERVO tab and in the footer under every tab; both work the
same. A 2s hold on it starts writing; the button fades from green to amber
meanwhile. A release before 2s sends nothing, and a tap shows `Hold 2s to
write.` A press the
session refuses starts no hold, and the tab names the reason at once. No
page lists the values before the write: each edited value is marked `*`
on its tab, and [LEAVE](#leave) lists them.

While edits wait, the notes under the SERVO tab's rows say what the write
does besides the values, in the text colour of a note:

| Series | Note |
| --- | --- |
| D | `The servo saves and restarts. It ignores signals for 1s.` |
| CLASSIC | `Each stored value is followed by a write of the checksum in 0x1C.` |
| Both, with stored values outside the settings in the draft (a loaded file or backup) | `Stored values outside the settings written too: n.` |

The notes go with the edits. They come after the other notes of the tab,
which holds at most 6; a note that does not fit above the message is not
drawn.

At the press, on the tab and in the footer, the panel asks a mounted card
whether it answers, one SEND_STATUS (CMD13) command, and sends nothing
with no card mounted. A card found at the press is asked again as the 2s
hold completes. Gone then, it stops the write: nothing is sent, the edits stay, and the
band says `Card removed. Hold again to write without a backup.` The next
2s hold, its press without a card, writes without the backup file and
keeps the record in RAM ([Without a card](#without-a-card)).

1. The second read of what the plan depends on
   ([The second read](#the-second-read)). Two reads that differ end the
   write here, with nothing sent.
2. The backup file, before the first write of the session with a card
   mounted. The write waits up to 5000ms for the card.
3. The record: the servo's values, the values the write is to leave, the
   series, the port and its GPIO. With a card mounted it goes to
   `BENCH/HITEC/CONF/HITEC.TXT` first, and the write waits for it: a card
   that does not take it within 3000ms ends the write with
   `The card did not take the file, nothing written to the servo. Check the card.`
   Without a card the record stays in RAM. Completion of an older card
   request does not release this write, whether that request stores an
   aborted write's record or clears a record. This write waits until its
   own record has been saved. The 3000ms starts when the write starts.
4. The plan of `hitec_plan()`: only the settings that change. D series: the
   setting's registers as the HFP-30 writes them, 20ms apart, then the save,
   100ms, the restart and 1000ms. Classic: each cell of a changed setting,
   then the balance in cell 0x1C, each answered `+ +` within 3 tries.
5. The read-back: the D series set of 21 registers, or classic cells 0x00
   to 0x23, held against the draft.
6. `2 values written and verified.`, or `1 value written and verified.`,
   ends it, clears the record and shuts the gate.

In the host model (`test_hitec_prog_reread`) a D series write of one value
takes 3.2s at a frame of 16ms and 3.5s at one of 33ms, and a classic one
2.4s and 4.9s, the second read included. On the bench these times are not
measured.

The write is refused on an ARMED bench or one asked to arm, with a STOP
latched, on a stopped port, with no servo read, with no change, while a
record of an earlier write stands, and while a request of the card (FILES,
a save or a load) waits for its answer. The port, the bench, the STOP, the
entry and the gate are checked again when the card has taken the record:
a gate shut by an entry of the SERVO screen, a STOP or a finger on ARM in
the meantime ends the write before a step goes out, with the refusal's
message, and clears its record, on the card too. A gate shut that way
says `Writing closed before the write went out. Hold the button 2s again.`

![The write hold at 1s](img/servo-hitec-write.png)
![A write under way](img/servo-hitec-writing.png)
![A write done](img/servo-hitec-written.png)
![The write hold at 1s, classic](img/servo-hitec-classic-write.png)

### The second read

A classic reply has no checksum, so an incorrect value can reach the plan
undetected. One read on the station returned 0x04 for cell 0x17 when the
servo held 0x05. Every write therefore reads the addresses its plan depends
on a second time, after the confirmation hold and before executing the plan.
It compares them with the values on which the plan is based:

| Write | Read again |
| --- | --- |
| Classic: WRITE n VALUES, a loaded file's values, REPAIR CHECKSUM, RESTORE of a record | cells 0x00 to 0x23, the balance 0x1C included: 36 |
| Classic: RESTORE of the session's backup | cells 0x00 to 0x23 and the serial 0x80 to 0x86: 43 |
| Classic: FACTORY DEFAULT | cells 0x00 to 0x23 and the factory block 0x30 to 0x53 its values come from: 72 |
| D series: every write | the 12 registers a plan writes (`hitec_writable()`): 0x32, 0x44, 0x4C, 0x4E, 0x54, 0x5E, 0x60, 0x6C, 0x9C, 0xB0, 0xB2, 0xC2 |

A D series reply carries a sum, and the D series is read twice all the same.
The state line reads `Second read before the write: 5 of 36.`, and
**ABORT** is the head's button.

- The reads agree in every address: the write goes on with the backup file,
  the record and the plan.
- They differ in one address: `Two reads differ at 0x17: read again with
  READ ALL.` The first address that differs is named. Nothing is planned,
  recorded, saved or sent; the servo read stays the first read, and the
  edits stay, and the gate shuts. **WRITE n VALUES** held again compares a new
  second read with the same first read. **READ ALL** takes a new first read.
- **ABORT**, a STOP or a read that fails during the second read ends the
  write the same way, with `ABORT ended this step: tap READ ALL to go on.`, the STOP's line or
  `The servo did not answer at 0x17: check the plug, then tap READ ALL.`

The time the second read adds, measured in the host model
(`test_hitec_prog_reread`) from the end of the hold to the end of the read:

| Read again | Frame of 16ms | Frame of 33ms |
| --- | --- | --- |
| Classic, 36 cells | 1152ms | 2376ms |
| Classic FACTORY DEFAULT, 72 cells | 2304ms | 4752ms |
| D series, 12 registers | 704ms | 792ms |

A classic read takes 2 frames a cell. On the bench these times are not
measured.

![Two reads that differ](img/servo-hitec-classic-reread.png)

| Message | The servo |
| --- | --- |
| `Servo settings do not match after the write. Tap READ ALL.` | holds values the read-back found other than the draft's; the record stands |
| `Writing was interrupted at register 0x54. Tap READ ALL.` | took the D series registers before it; nothing is saved |
| `Writing was interrupted before the servo saved. Tap READ ALL.` | took the registers, unsaved |
| `Writing was interrupted after the save, before the restart. Tap READ ALL.` | saved them; the restart is owed |
| `All values were sent, but verification was interrupted. Tap READ ALL.` | took all of them; the read-back did not end |
| `Writing was interrupted at stored value 0x06. Tap READ ALL.` and `The servo may ignore PWM or draw much current. READ ALL shows it, REPAIR CHECKSUM corrects it.` | may hold the new cell without its balance |
| `Stored value 0x06 is written, its checksum in 0x1C is not. Tap READ ALL.` and the same second line | holds the new cell and the old balance: the checksum is wrong |
| `A write was not verified. Tap READ ALL before writing again.` | a write once a step went out leaves what the servo holds unknown; READ ALL comes before the next write |

A write that ends any way but verified shuts the gate as well.

## The record of a write

The record stands from the start of a write until the write ends verified,
the write ends before a step reached the servo, a RESTORE ends verified, or
it is discarded. With a card it is read again
at the panel's next start: a panel that restarts during a write keeps it.
Then the message band says `Writing was interrupted. The settings may be
incomplete.` and `Do not use the servo. Connect it to GPIO 13 and tap READ
ALL.`, and the SERVO tab keeps the first line until a servo is read. While the write runs, the tab shows the write's step instead. The next full read compares the servo with the
record, address by address over the addresses a write changes:

| The servo holds | Message | RESTORE offers |
| --- | --- | --- |
| the values before the write | `Is this the servo whose write was interrupted on GPIO 13?` `It has the old values. If this is the same servo, discard the record under RESTORE.` | the restore, which then sends nothing and clears the record, and the discard |
| the values the write was to leave | the same first line and `It has the new values. If this is the same servo, discard the record under RESTORE.` | the restore and the discard |
| some of each | `The servo contains both old and new settings.` `Do not use this servo. RESTORE recovers the values from before the write.` | the restore and the discard |
| another series, port or D series model, or a value that is neither | `The interrupted write affected a different servo.` `It was connected to GPIO 13. Discard the record under RESTORE.` | the discard only |

The classic balance 0x1C is not compared: a write cut between a cell and its
balance leaves a third value there. RESTORE writes the values before the
write back as a write of its own, with the hold page `RESTORE`
and its read-back; the record stays until that ends verified. `Discard the
record of the interrupted write.` removes it without a write. While a
record stands WRITE n VALUES and REPAIR CHECKSUM are refused: `Writing and REPAIR CHECKSUM are blocked. Restore the saved values under RESTORE, or discard the record.` The file
manager shows `HITEC.TXT` and `HITEC.NEW` with INFO only: a hand edit could
send wrong values to a servo.

![After a write that did not verify](img/servo-hitec-verify.png)
![RESTORE](img/servo-hitec-restore.png)

## Servo files

A servo file is a text file in the folder `BENCH/HITEC/CONF` of the
panel's SD card, `<name>.TXT`, beside the record `HITEC.TXT`. The panel
creates each missing level of the folder with the first save: `BENCH`,
`BENCH/HITEC`, then `BENCH/HITEC/CONF`. A file holds the set READ ALL
reads: 21 registers of a D series servo, 100 cells of a classic servo and
its version.

```
RCBENCH HITEC 1
series=D
model=D485HW
image=86B500271FC1000000000000000100010FFF000000010FFF000009C410FE006432CB0D17200000000000
backup=0
check=1E29
```

| Line | Content |
| --- | --- |
| 1 | `RCBENCH HITEC 1`, the format; the record has the same first line and `port=` as its third |
| `series=` | `D` or `C` |
| `model=` | the model's name, `D485HW` or `HS-5645MG`; `D series 34999` for a D series model number the register model does not name; the classic name cells as read for another classic name; `?` for none. 1 to 20 printable characters |
| `image=` | D series: the registers in the order READ ALL reads them, 4 hexadecimal digits each, 84 digits. Classic: cells 0x00 to 0x23, 0x30 to 0x53, 0x60 to 0x6F, 0x70 to 0x73 and 0x80 to 0x87, 2 digits each, 200 digits |
| `version=` | classic only, 2 digits, where the read found one |
| `backup=` | `1` for a backup file ([The backup before the first write](#the-backup-before-the-first-write)), `0` for every other save |
| `check=` | the CRC-16 (cyclic redundancy check) of every byte before this line, 4 digits |

Lines end with LF (line feed) alone. Hexadecimal letters are uppercase. A D485HW file
is 149 bytes, an HS-5645MG file 279 bytes; the panel reads 320 bytes at
most. A file whose check does not match, or whose lines are not these in
this order, is refused whole: a file edited by hand does not load. A file
without the `backup=` line loads; it counts as a backup file when its name
is a proposed name, `HITEC001` to `HITEC999`.

**FILES** opens the list. It takes a tap with the port held, the servo in
programming mode and read, no read owed after a write, the port not
stopped, the bench SAFE and no STOP latched; otherwise the tap says why.
Saving and loading open no write gate: a file changes the
draft on the panel, never the servo.

The first entry saves, on a line of its own. Below it stand the files
sorted by name, 5 a page, two to a line, each with the model its file
names; `Show more files.` takes the cell after the last file, clear of
CANCEL. Any list of more than 5 entries stands two to a line, an entry
wider than a column on a line of its own. The files with a proposed name,
`HITEC` and 3 digits, stand together at the place of `HITEC000`, the
highest number first. With more than 5 files the title counts them,
`FILES 1 TO 5 OF 7`, and `Show more files.` turns the page, back to the
first after the last. The panel asks the card for each page and waits at
most 5000ms for it: `The card does not read: insert it again.` otherwise.

![The files on the card](img/servo-hitec-files.png)
![The second page of 7 files](img/servo-hitec-files-next.png)
![A card without servo files](img/servo-hitec-files-none.png)

### Saving

`Save this servo's settings in a new file.` opens the keyboard with the next
free proposed name, `HITEC001` to `HITEC999`. The keyboard takes up to 16
characters: A to Z, 0 to 9, `-`, `_` and the full stop. **OK** saves the
servo as last read; an edit in the draft is not in the file. The card's
side checks the name and never replaces a file. Names compare without
case. A file with a longer name, up to 32 characters, is listed and loaded.

![The name of a new file](img/servo-hitec-name.png)
![A name in use](img/servo-hitec-name-exists.png)

| Result | Shown |
| --- | --- |
| Saved | `Servo settings saved to the card: WING-L.` |
| A full stop at the start or the end, or a reserved name: `HITEC`, `CON`, `PRN`, `AUX`, `NUL`, `COM1` to `COM9`, `LPT1` to `LPT9`, alone or in front of a full stop | the keyboard opens again under `INVALID NAME`; `This name is reserved, or has a dot at the start or end: type another one.` |
| A file has the name | the keyboard opens again under `NAME IN USE. CHOOSE ANOTHER.`; `A file has this name already, and it stays: type another one.` |
| No card | `No card, nothing written to the servo. Insert a card.` |
| Card full, or `HITEC001` to `HITEC999` all taken at the backup before a write | `The card is full, nothing written to the servo. Delete files on it.` |
| The card is write protected, or `BENCH`, `BENCH/HITEC` or `BENCH/HITEC/CONF` on the card is a file and no folder | `Not saved: take off the card's write protection. If it stays, check BENCH/HITEC/CONF on a computer.` |
| The card fails the write of the file, or does not answer within 5000ms | `The card did not take the file, nothing written to the servo. Insert it again.` |

If the card finishes saving after the 5000ms timeout, the file still
exists. The displayed message stays unchanged.

### The backup before the first write

The session's backup contains the first full read after CONNECT and is
kept in the panel's RAM. A later read classified as the same servo leaves
it unchanged. A read classified as another servo replaces the backup.

A classic servo is treated as different if its name, date, serial or
version differs. A D series servo is treated as different if its model
number differs or its values break the session's chain of reads and writes.
The port is held, so only this session writes the servo. A D series read
is treated as coming from the servo of the last read when:

- no write of the session is left unverified, and every register a write
  sends holds the value the read before found; or
- a write is left unverified (its check failed, or it was interrupted),
  and the record of that write explains the values: the read finds the
  values before the write, its new values, or some of each
  ([The record of a write](#the-record-of-a-write)). With the record
  discarded the values decide, against the values the failed check read
  back.

The chain compares with the read before, not with the backup: the
session's own verified writes, the ID 0x32 included, keep it. A second
unit of one model on the port without LEAVE or CONNECT therefore ends the
backup at its first full read when its serial (classic) or its ID 0x32
(D series) differs from the unit the backup was taken from. A read of
another servo says

```
Values differ from the last read. Treated as a different servo.
Its backup contains the values from this read.
```

The backup file line goes, RESTORE does not offer the first servo's
backup, and the first write to the new servo saves a backup file of its
own. Where a record stands, its line takes the place of these two. LEAVE,
the next CONNECT, a lost link and a panel restart end the backup; the
first read of the next session is its backup without these lines.
An automatic or manual save counts only for the backup that existed when
it was requested. A late response after LEAVE and CONNECT, or after a
different servo is read, does not count as saving the new backup.

![Another servo read in the session](img/servo-hitec-other-servo.png)

With a card mounted, the session's first write that sends a step saves
the backup to a new file under the next proposed name, without asking.
This applies to WRITE n VALUES, REPAIR CHECKSUM, RESTORE and FACTORY DEFAULT. The hold page of RESTORE, REPAIR CHECKSUM and FACTORY DEFAULT says
`The current servo settings are saved to a new card file before writing.`
and the state line `Saving the backup file on the card.` while the card
works. The servo receives nothing before the card holds the file. A card
that is full, that is write protected, that fails the write, that leaves
the slot between the request and the file, or that does not answer within
5000ms ends the write with the lines of the table above, and nothing is
written to the servo. ABORT and STOP while the card works end the write
the same way. A file the card makes after the 5000ms holds the backup all
the same; the write does not go on its own. The SERVO tab then names the
file: `Backup file of this session: HITEC003.` A save by hand before the
first write counts as that file while the servo still holds the backup's
values. A save by hand after a write holds the written values and leaves
the line as it is. The backup file and every save by hand of the servo as
the session found it, before the first write, carry `backup=1`; every other
save carries `backup=0`. A matching classic backup file can also restore stored cells that have no
editable setting ([Loading a backup file](#loading-a-backup-file)).

![The backup file on its way](img/servo-hitec-backup-saving.png)
![The backup file named](img/servo-hitec-backup-file.png)

#### Without a card

With no card mounted the write is not blocked. While edits wait, the
SERVO tab shows `No card, so no backup file. Insert a card to get one.` in the warning
colour, and the 2s hold on **WRITE n VALUES** sends the write without a
file. A card taken out during that hold stops the write once
([Writing](#writing)). The hold pages of the other writes carry three more lines:

```
No card, so no backup file. Insert a card to get one.
This session's backup is kept only in the bench's memory.
It is lost when the session ends or the bench loses power.
```

After the write the SERVO tab shows `No card, so no backup file: RESTORE works in this session only. Insert a card for a file.` A card put in later in the session
gets the backup with the next write: the file holds the servo as the
session found it, not as it stands. A card that leaves the slot after the
backup file is saved lets later writes go; those hold pages then say `No card: the old settings are kept in the panel only. Insert a card to save them.` A card in the slot that
does not mount counts as no card, and the lines name what the panel found
in place of `No card`, as on the KST programmer
([Without a card](ServoProgrammer.md#without-a-card)).

![The backup in RAM only](img/servo-hitec-nofile.png)

### Loading

A tap on a file loads it. The cells or registers of every editable value
become the draft, as stored: a value that fits no encoding comes back raw.
A classic draft gets its balance in cell 0x1C computed. The changed values
are marked `*`, **WRITE n VALUES** counts them, and nothing reaches the
servo before the 2s hold on **WRITE n VALUES**.

![A file loaded](img/servo-hitec-file-loaded.png)

| File | Shown |
| --- | --- |
| Loaded | `WING-L loaded. 2 values differ from the servo settings.`, or `WING-L loaded. 1 value differs from the servo settings.` |
| Holds the servo's editable values | `WING-L matches the servo settings. Nothing to write.`; the draft becomes the servo's values, and an edit made before the load is dropped with its confirmations |
| Values outside the editable ones differ | a second line: `2 stored values outside the settings differ. They are not loaded.`, or `1 stored value outside the settings differs. It is not loaded.` |
| A backup file of the servo read whose values outside the editable ones differ | CHECK THIS FILE with `Stored values outside the settings loaded too: 1.`; after the hold the same line under the loaded line ([Loading a backup file](#loading-a-backup-file)) |
| Of the other series | `The file is for CLASSIC, this servo is D SERIES: choose another file.` |
| Of the other classic layout | `The file is for HS-7xxx servos, this servo is HS-5xxx: choose another file.` |
| Of another model of the same layout, or past a soft rule | CHECK THIS FILE, below; `Confirm the warnings before loading this file.` |
| A wrong check | `The file is damaged or was changed: choose another one.` `A file changed by hand cannot be loaded: choose one the bench saved.` |
| Ends before its check line | `The file is damaged, its end is missing: choose another one.` and the same second line |
| A line that is not the one due | `Line 5 of the file does not read: choose another file.` and the same second line |
| Not a servo file, or larger than 320 bytes | `This is no servo settings file: choose another one.` |
| The card does not read, or does not answer within 5000ms | `The card does not read: insert it again.` |

![A file of the other series](img/servo-hitec-file-series.png)
![A damaged file](img/servo-hitec-file-damaged.png)

CHECK THIS FILE opens before anything becomes the draft when the file
names another model, `File model D series 34999, servo model D485HW.` and
`Values of another model may not suit this servo.`, or when a value it
loads passes a soft rule that the servo's own value keeps. The page names
the file and the values that differ, and the warning lines an edit past
those rules shows ([A value that needs a second
look](#a-value-that-needs-a-second-look)). The values give way to the
warnings: the last line that fits counts the rest, `and 3 more`, and no
value line is left where the warnings need the room. Warnings that still do
not fit above the hold button go to a next part of the page under the
file's line, behind **HOLD 2s TO CONTINUE**; a file of another model past
all 7 rules takes 2 parts in English and in German. **HOLD 2s TO LOAD** on
the last part takes the values into the draft, each rule confirmed for its
value. **CANCEL** on any part leaves the draft as it was.

![A value past a soft rule](img/servo-hitec-file-check.png)
![A file of another model](img/servo-hitec-file-model.png)
![Another model past every rule, the first part](img/servo-hitec-file-warnings.png)
![The second and last part](img/servo-hitec-file-warnings-next.png)

#### What a file does not load

A normal file load copies only editable values into the draft; writing
them to the servo is a separate step. It leaves these values unchanged:
D series registers 0x00 (the model), 0x04, 0x22, 0x64 (SENSITIVITY), 0xD4
and 0xD6; classic cells without an editable setting in 0x00 to 0x23, the
factory cells 0x30 to 0x53, the name, date, serial and version. The D series
position, register 0x0C, and the classic balance, cell 0x1C, are excluded
from the difference count. RESTORE of the session's backup and a matching
backup file can also include otherwise uneditable classic cells supported
by the write plan, as described below. They do not write the read-only
identity or factory data.

#### Loading a backup file

A backup file is a file with `backup=1`, or a file without a `backup=`
line under a proposed name, `HITEC001` to `HITEC999`. A backup file of the
servo read loads every address a write sends, as RESTORE of the session's
backup does: classic cells 0x00 to 0x23 without the balance 0x1C, and the
12 D series registers 0x32, 0x44, 0x4C, 0x4E, 0x54, 0x5E, 0x60, 0x6C, 0x9C,
0xB0, 0xB2 and 0xC2. The file is treated as belonging to the servo read when the series and
layout match and the following identity fields agree:

| Series | Compared with the servo read |
| --- | --- |
| D series | the model number, register 0x00 |
| Classic | the name cells 0x60 to 0x6F, the date cells 0x70 to 0x73, the serial cells 0x80 to 0x87 and the version |

A backup file of another servo, and every file with `backup=0`, loads as
any other file. Each of the 12 D series registers is an editable value, so
a D series backup file loads what any file loads.

FACTORY DEFAULT of an HS-7955TG changes cell 0x22, RESOLUTION, which no
edit reaches. After LEAVE the session's backup is gone; the backup file
saved before FACTORY DEFAULT, `HITEC001`, brings 0x22 back with the 4
values of cells 0x08, 0x13, 0x14 and 0x1B.

When a classic cell outside the editable values differs, CHECK THIS FILE
opens first with `Stored values outside the settings loaded too: 1.`.
**HOLD 2s TO LOAD** takes the cells into the draft, and the message shows
the same line under `HITEC001 loaded. 5 values differ from the servo
settings.` A cell that no value line names counts as a value of **WRITE n
VALUES**, and the write sends the cell. RESTORE, REPAIR CHECKSUM and
FACTORY DEFAULT wait for it as for an edit; DISCARD EDITS drops it.

![A backup file with a cell no setting names](img/servo-hitec-classic-file-backup.png)

## Restore of the session's backup

**RESTORE** offers `Backup of the first settings read in this session.`
while the backup differs from the servo in an address a write sends:
every D series register and classic cell 0x00 to 0x23 that a plan writes,
raw values included.

A classic servo whose serial, 7 ASCII digits in cells 0x80 to 0x86, the
read and the backup hold alike is the unit the backup was taken from. For
it a tap opens RESTORE as below. A D series servo has no serial register
the bench knows of: its ID 0x32 is a setting, and two units of one model
can hold the same ID and the same values. A classic servo with a serial
cell that is not an ASCII digit holds no serial either. For both the page
of RESTORE carries three more lines, and its 2s hold confirms the unit:

```
Hold only if this is the servo the backup came from: the bench cannot check it.
Servo: D485HW, ID 0 (0x32).
Backup read 5s ago.
```

A classic servo without a serial reads `Servo: HS-5645MG, no serial.`
The age is in seconds up to 119s and in whole minutes from 120s. The three
lines take the room of three values: the page has 2 lines for the values
that change. CANCEL leaves without writing. A tap elsewhere on the page
does nothing. A press shorter than 2s shows `Hold 2s to restore.` on the
band and writes nothing. A finger that leaves the button and a cancelled
touch end the hold with nothing sent; a STOP during the hold refuses the
write before a step. The confirmation is for that one write.

The write's second read reads the serial of a classic servo again, and
the registers a plan writes of a D series servo, ID 0x32 included. A servo
put on the port after the last READ ALL with another serial or ID ends the
write before a step goes out, the hold given or not, with the first cell
or register that differs: `Two reads differ at 0x32: read again with READ
ALL.`

![RESTORE of a D series session backup, the unit asked for](img/servo-hitec-restore-unit.png)

A tap opens RESTORE: the values that change, `This
backup will be restored without checking the limits.`, the count of
classic cells of no editable value it writes back, `Stored values outside
the settings restored too: 1.`, and the backup file's lines. **HOLD 2s TO
RESTORE** writes it as a write: the backup file first if none holds it,
the record, the steps and the read-back. It ends with `Backup restored and
verified.` It needs no edit standing. With a record of an
interrupted write standing it keeps that record and needs the record's
comparison by READ ALL first, as RESTORE of the record does.

![RESTORE's list](img/servo-hitec-restore-backup.png)
![RESTORE of an HS-5645MG's session backup](img/servo-hitec-restore-page.png)

## FACTORY DEFAULT

Classic servos only. A classic servo keeps its factory values in cells
0x30 to 0x53, the same layout as its settings in cells 0x00 to 0x23. The
HPP-21 Plus's reset copies them over, captured on the station on
2026-10-18 for the HS-5645MG and the HS-7955TG. FACTORY DEFAULT under MORE
plans the same copy from the servo's own factory cells as read, with the
balance computed, and opens a page with `All settings go back to the
factory values.`, `The source is the servo's own stored factory values 0x30-0x53.`,
the values that change, the count of cells no setting names that it
writes, `Stored values outside the settings written too: 1.`, the horn line and the
backup file's lines. **HOLD
2s TO WRITE** writes it as a write and ends with `Factory values written
and verified.` It needs no edit standing and no record. It is
offered while any cell of 0x00 to 0x23 that a write sends differs from its
factory cell, one no setting names included; a servo whose cells already
hold the factory values gets `Nothing to write: change a value first.`

The programmer does not offer FACTORY DEFAULT for a D series servo. The
servo's reset command (register 0x6E = 0x0F0F, as sent by the HFP-30) leaves
values that are not known in advance. A hold page therefore cannot list
them, and verification has no expected values to compare with.

![MORE of a classic servo](img/servo-hitec-classic-more-factory.png)
![FACTORY DEFAULT](img/servo-hitec-classic-factory.png)
![FACTORY DEFAULT written](img/servo-hitec-classic-factory-done.png)
![FACTORY DEFAULT of a cell no setting names](img/servo-hitec-classic-factory-cell.png)

## REPAIR CHECKSUM

A classic servo whose cells 0x00 to 0x1C do not sum to 0 modulo 256 shows
CHECKSUM `WRONG`, and the SERVO tab says `MORE > REPAIR CHECKSUM writes stored
value 0x1C.` REPAIR CHECKSUM under MORE opens a page that names the cell's value
and the balance, `Writes stored value 0x1C: 0x5F -> 0x5E. Stored values 0x00-0x1C then sum to 0.`; its hold writes the
balance alone, with its record and the read-back of cells 0x00 to 0x23.
It needs no edit standing (WRITE n VALUES writes the balance
with the edits) and no record.

![A classic checksum that is wrong](img/servo-hitec-classic-sum.png)
![REPAIR CHECKSUM](img/servo-hitec-classic-repair.png)

## LEAVE

The home tag or LEAVE in the head opens LEAVE PROGRAMMING; a
hold of 2s on `HOLD 2s TO LEAVE` leaves:

- D series: a reboot of the servo (register 0x46 = 1), which then ignores
  signals for 1s; the supply stays as it is.
- Classic: the PD mini supply or the carrier's fixed 5V supply is switched
  off and on again. The 500ms off time starts when the output is confirmed
  off. For the PD mini, the driver sends that confirming read 250ms after
  OFF (`PDMINI_CONFIRM_MS`). It sends ON after reading the set points and
  active slot. The PD mini output is off for about 760ms: 762ms measured
  on one module at a logic analyser's 1.4V threshold. The module's own
  contribution to that switching time has not been measured separately.

Then CLOSE: the port is back in PWM and the message says
`The port is back in tester mode.` LEAVE is taken on a stopped port, an
ARMED bench and with STOP latched: the reboot is refused by a stopped port,
and the CLOSE is always taken.

Leaving SERVO while a CONNECT is on its way, its first read included, aborts
it and closes the port; the PD mini's output or the carrier's PROG 5V goes
off at once. On a servo node's port, and without a switched supply, the
abort is followed by the LEAVE above, and the supply stays on. An open
session keeps the port and the supply until LEAVE.

![LEAVE PROGRAMMING, D series](img/servo-hitec-leave.png)
![LEAVE PROGRAMMING, classic](img/servo-hitec-classic-leave.png)

With unwritten edits the page starts with `Unwritten changes will be lost.`
and lists each edit as the name, the servo's value and the draft's value,
`SOFT START: 20% -> 60%`, in tab order; with more edits than lines the
last of these lines counts the rest. Loaded cells of no setting are counted:
`Stored values outside the settings not written: 1.` **HOLD 2s TO LEAVE
WITHOUT WRITING** drops the edits, writes nothing and leaves as above;
**STAY** closes the page and keeps them.

![LEAVE PROGRAMMING with two unwritten edits](img/servo-hitec-leave-edits.png)
![The hold of LEAVE PROGRAMMING at 1s](img/servo-hitec-leave-hold.png)

When the PD mini supplies the servo, both series normally end LEAVE with
its output on at the session's programming voltage and current limit. If
the set points from before CONNECT differ, SERVO asks once the port is
back in PWM:
`Restore your supply set points 5.50V 2.00A on the live output?`, under
OUTPUT IS ON, with the change of each set point that differs.

- **YES** gives the live output both set points from before CONNECT. A
  voltage that rises from 6.0V or below to above it opens HV SERVOS ONLY
  first, and **HOLD 2s TO APPLY** gives both set points; its CANCEL keeps
  the session's.
- **NO** keeps the session's set points. The ones from before CONNECT come
  back at the output's next OFF.

The question is asked once per LEAVE, and not:

- while a programming port holds the supply, KST's or Hitec's; a port that
  takes the supply while it stands closes it;
- while a keypad, a list, a warning or another question of SERVO is open,
  or OUTPUT ON is held: it follows once they are closed;
- after the output went off, an error switched it off, or a STOP, between
  the LEAVE and the question; an OFF asked while it stands, OUTPUT OFF
  included, closes it before the output reads off;
- inside a limit run, whose read session leaves through the same LEAVE;
- when a set point changed after the LEAVE, or the set points from before
  CONNECT, held to the SUPPLY limits, equal the session's;
- at any other end of the port's hold on the supply: RELEASE PORT, a STOP,
  an error, a lost link, a restart of the panel or the IOmcu, a port the
  IOmcu gives back without a LEAVE, or ports that turn to their own supply
  while a session holds the PD mini. With the output on, the session's set
  points then stay until the next OFF.

The question stands on SERVO only. A LEAVE that ends while another
screen is shown is asked about when SERVO is shown again, while the output
stays on. Left unanswered when SERVO is left, the question is gone, as NO.

![The question after LEAVE](img/servo-hitec-restore-ask.png)
![YES above 6.0V](img/servo-hitec-restore-hv.png)

## STOP, SAFE and a lost link

| Event | The port | What the operator does |
| --- | --- | --- |
| STOP, pressed or the bench's own | The IOmcu cuts the transaction after the frame on the wire, keeps the port with the pin released and sets STOPPED. The panel latches the stop and withholds the heartbeat | `Stopped. The pin is released. Press STOP, then hold it 2s.`, and no line offers CLEAR. CLEAR and READ ALL are refused with the STOP latched: the IOmcu would refuse the CLEAR as UNSAFE. Hold STOP 2s and complete the reset; then CLEAR continues or LEAVE ends the session |
| A switch to SAFE at the bench alone | STOPPED, no latch | `Stopped. The pin is released. Tap CLEAR to go on, or LEAVE.` CLEAR goes on with the read |
| ABORT | The operation ends; the port stays held | READ ALL again, or LEAVE |
| The link goes silent | The IOmcu's failsafe latches and the port stays held; the panel's module does not count it as its own | Once the link is back the overlay says `Another Hitec connection holds this port.` and offers RELEASE PORT |
| The panel starts again | As a lost link | As a lost link |
| An error of the bench ([Safety, Errors](Safety.md#errors)), or an operation that ends in a fault of the servo or the wire: no servo, a wrong entry answer, a failed read, a classic write without its answer, a read-back that differs, a step the decoder refused | A write under way ends first: the IOmcu keeps the supply on until its last step and 150ms after it, 10000ms at most. Then the controllable servo supply (PD mini or carrier fixed 5V) goes off, and the port stays held without power: a POWER's ON is refused. An IOmcu older than link 4.31 keeps the supply on ([A programming port's supply](Safety.md#a-programming-ports-supply)) | LEAVE, then CONNECT |

When a session ends, messages about its current state are cleared: the
read, a compared or loaded file, a rejected edit and a pending write.
Messages about completed events remain: a write and its verification, a
saved or rejected file, an operation's result and every danger-coloured
message.

![STOP latched](img/servo-hitec-stopped.png)

## A port another session holds

A port the HITEC page holds and this panel did not open, one the bench
console opened or one held over a lost link or a panel restart, keeps the
Hitec row live: the overlay opens with the head
`GPIO 13 PROG PORT 1  IN USE` and `Another Hitec session holds it.`
RELEASE PORT opens a page; a hold of 2s on `HOLD 2s TO RELEASE` sends CLOSE,
which the IOmcu takes whether or not it trusts the heartbeat. The supply
stays as it is. The port must be released before ARM can succeed. If the
panel has a STOP latched, hold STOP 2s and complete its reset first. Once
the normal arming conditions are met, switching to ARMED clears the
IOmcu's latched failsafe.

![A port another session holds](img/servo-hitec-other.png)
![RELEASE PORT](img/servo-hitec-release.png)
![The port released](img/servo-hitec-released.png)

## Messages

| Line | When |
| --- | --- |
| `No D series servo answers. Check plug, receive mode and series.` | no byte came on the last of 3 tries of a D series read |
| `No classic servo answered after power-up. Check plug and series.` | no `+` came within 2s after the power-up |
| `Unexpected reply when entering programming mode. Check the series.` | bytes came that do not fit the entry |
| `The servo's answer was damaged: the bench reads it again (code 14).` | a try failed; the code is the decoder's (`hitec_rx_t`) |
| `The servo did not answer at 0x32: check the plug, then tap READ ALL.` | every try of one address failed |
| `Two reads differ at 0x17: read again with READ ALL.` | the second read before a write differs from the read the plan is made from ([The second read](#the-second-read)) |
| `The IOmcu is still stopped from before and refused.` | OPEN or CLEAR refused UNSAFE; with FAULT 10 or HWSTOP in the band the line names the stop button and the heartbeat wire. On a servo node port the second line names ARM on LIVE: the node writes CLEAR with an ARM alone |
| `The IOmcu ended the programming, the port is back in tester mode: use CONNECT.` | the port went back to PWM with no command of this panel |
| `The IOmcu did not answer in time: check the CAN cable, then tap READ ALL.` | a command not taken within 2000ms, or a request without an outcome within 30,000ms |
| `The supply did not execute the POWER request. Check the PD mini.` | POWER ended with SUPPLY |
| `The IOmcu has no room for this port's line: switch a protocol off on OUTPUTS.` | OPEN found no free line |
| `The IOmcu cannot do this step now: LEAVE and CONNECT again (code 7).` | a refusal with no message of its own |

![A classic CONNECT with no PD mini](img/servo-hitec-nopd.png)
![MORE](img/servo-hitec-more.png)

## Hitec D receive

Hitec D receive is available under MORE while the tester holds the port,
the same condition that allows a SERIES change. The list offers two modes,
stored in NVS under `hitec_rx`:

| Mode | The line | Note |
| --- | --- | --- |
| PULL-UP (default) | a 2.2kΩ resistor from the signal wire to the servo supply lifts the line, and the IOmcu reads it with its output released | `PULL-UP needs 2.2kΩ on the signal wire` |
| PRECHARGE | no resistor; the IOmcu drives the pad high for 100.0ns every 1086.7ns and samples it 113.3ns after it lets go | `PRECHARGE: no pull-up on the signal wire` |

A missing or unreadable stored value is PULL-UP. The panel writes the mode to the
HITEC page at every link-up and after every change, armed or not. The IOmcu takes
it at its next OPEN of a D series line and changes nothing that runs. A session
offers no change: MORE in a session does not list the row, the port line shows
the mode (`RX PULL-UP`), and a list left open closes as a session starts.
LEAVE, set the mode, CONNECT. CONNECT waits until the IOmcu holds the mode:
`The IOmcu is still setting the receive mode: wait a moment, then CONNECT.` Classic servos (HS-5xxx,
HS-7xxx) need neither and ignore it. The setting reaches the lines this programmer
opens and those the [bench console](BenchConsole.md) opens.

Under the two modes the list says what the IOmcu does not hold:

| The line reads | While |
| --- | --- |
| `The IOmcu did not take it: set it again.` | the value is not acknowledged yet, or the IOmcu refused it |
| `PULL-UP only: update the IOmcu (0.22.0).` | PRECHARGE is set and the IOmcu speaks protocol 4.23: it has no register for the mode |
| `IOmcu too old for the Hitec line: update it (0.21.1).` | PRECHARGE is set and the IOmcu speaks protocol 4.22 or older: it has no HITEC page |

No line shows while no IOmcu answers, and none for PULL-UP on an older IOmcu.

![Hitec D receive's list](img/servo-hitec-rx.png)

## Runs

A run is a sequence of writes made by a SERVO tool without a separate
operator confirmation page for each write, as in the KST limit run
([Programming the servo's travel limits](Servo.md#programming-the-servos-travel-limits)).
The programmer provides an interface for Hitec runs
(`shared/bench/include/hitec_prog_run.h`,
`shared/ui/include/prog_servo/hitec_panel_run.h`). The SERVO screen's LIMIT RUN and
RUDDER AUTO, each with its own SERVO at HITEC D SERIES or HITEC CLASSIC
(KST/CHASERVO runs go to the KST programmer), start runs through it ([Servo: Hitec servos](Servo.md#hitec-servos)). A
run's CONNECT takes the series of that SERVO, not SERIES on this page; the
run's end puts SERIES back into the programmer. D receive (PULL-UP or
PRECHARGE) is the one setting this page's MORE list and the runs' lists
share.

A run's sessions program at 5.0V, with or without a PD mini, never at
PROGRAMMING VOLTAGE (SET_SERVO_PROG_V). With a PD mini feeding the servo,
START sets it to 5.0V, and it stays set to 5.0V after the run, its output off
([Servo: The run's 5.0V](Servo.md#the-runs-50v)). The current limit is
SUPPLY's SET A with a PD mini, the servo's own supply without one
([Servo: The run's current limit](Servo.md#the-runs-current-limit)). The
run's end gives the programmer the voltage and current the settings hold,
which this page's own sessions use.

A run writes LEFT END and RIGHT END and nothing else, in travel units:

| Series | Left | Right | Unit | A run takes |
| --- | --- | --- | --- | --- |
| D SERIES | 0xC2 - 0xB2 | 0xB0 - 0xC2 | counts from NEUTRAL 0xC2; 74.5 a degree on a standard servo (the D series manual) | 1 to the smaller of 0xC2 - 1 and 16383 - 0xC2: 8191 at NEUTRAL 8192 |
| CLASSIC | cell 0x14 on a CW servo, 0x13 on a CCW one | cell 0x13 on a CW servo, 0x14 on a CCW one | the raw cell | 0 to 255 |

CW and CCW are DIRECTION as read: D series register 0x5E, classic cell
0x1B bit 0. A D series servo counts the same way in both directions.

- The run's start is a button held 2s. That hold is the consent CHECK
  THIS CHANGE asks for: the run's own edits of LEFT END and RIGHT END take
  their rule as confirmed, and each write of the run opens the write gate
  for itself and shuts it at its end. An edit on the programmer's
  tabs during a run still opens CHECK THIS CHANGE. Outside a run the interface
  writes nothing and says `Writing closed before the write went out. Hold
  the button 2s again.`
- A value outside the range is refused, not clamped: nothing is edited,
  nothing is sent, and the gate stays shut.
- Every write of a run is a write as WRITE n VALUES makes it: the second
  read, the record on the card, then the D series registers 20ms apart,
  the save (0x70 = 0xFFFF), 100ms, the restart (0x46 = 1), 1000ms and the
  read-back of the 21 registers; or each classic cell with its balance in
  0x1C, then the read-back of cells 0x00 to 0x23. A run counts a write as
  done when its read-back holds both values. A write whose read-back
  differs fails the run's step; the run reads the values the servo holds
  from that read-back.
- The backup file: the run's first write that sends a step saves the
  session's backup to the next proposed name, HITEC001 to HITEC999, before
  anything goes to the servo. The file holds the servo as the run found
  it. A later session of the same run, after a LEAVE and a CONNECT, saves
  no file: its own backup holds the run's earlier writes. With no card the
  backup is in RAM only, and LEAVE ends it.
- RESTORE after a run that failed brings both end points back: with a label the
  entry `Settings before the limit run.`, without one the values picked from a list
  ([Servo: The values before a failed run](Servo.md#the-values-before-a-failed-run)). The run's
  backup file, loaded on FILES ([Loading a backup file](#loading-a-backup-file)) and
  written with WRITE n VALUES, brings back every address a write sends. RESTORE of the session's backup returns to the values at
  the start of that session; in a later session of the same run, those
  values already include earlier writes from the run. On a D series servo
  its page asks for the unit
  ([Restore of the session's backup](#restore-of-the-sessions-backup)).

![RESTORE's list of the records](img/servo-hitec-records.png)
![A record picked, before the hold](img/servo-hitec-record.png)

- The run's end shuts the write gate, drops the draft and
  gives the programming voltage and current back to the settings' values.
- Which horn position a D series end point gives on a CCW servo, and
  which classic cell limits which side on a CCW servo, are not measured;
  the travel units follow the register model (`protocols/hitec`).

## Current limitations

- Classic writes through the IOmcu are run on one servo, an HS-7955TG
  (station, 2026-10-25): cell 0x02 and the balance 0x1C, kept over a power
  cycle. Every other cell, the cells 0x1D to 0x23, which a write sends
  without a balance, and the data memory command 0x64 are not measured;
  the programmer sends no 0x64.
- D series write behaviour is measured on 1 D485HW through captured
  HFP-30 writes. The IOmcu has also written and read back the ID register
  0x32 and smart-sensor registers 0x6C and 0x44 on a D485HW. These selected
  writes do not validate the complete write plans or programmer sessions
  on hardware; those are tested in the host model. Whether power loss
  during a save leaves the servo's flash intact is not measured. Written
  but unsaved values are lost at the next power-off. CONNECT cycles the
  D series supply when a PD mini or the carrier's fixed 5V supply is
  available; an external supply is left unchanged.
- The soft rules compare with the last full read, not with the session's
  backup.
- The session's backup lives in the panel's RAM: LEAVE, CONNECT, a lost
  link and a panel restart end it. After a lost link the new session's
  backup is the servo as found then, with the values of the cut write; the
  record of the write and the old session's backup file hold the values
  before it.
- The bench cannot tell two D series servos of one model with the same ID
  0x32 apart, nor two classic servos without a serial; RESTORE of the
  session's backup asks for confirmation that the servo on the port is the
  one the backup came from. Whether a D series register other than 0x32
  differs between two units of one model is not measured.
- A servo file written or edited outside the panel does not load.
- The record is read from the card at the panel's start only. A card put
  in later is not read for one, and a record made with no card mounted is
  kept in RAM and is gone after a panel restart. A card that refuses the
  text that clears a record keeps the record: the next panel start reports
  that write as interrupted.
- MOVE SERVO moves D series servos only, CW only, and only with a PD mini.
  The classic CENTER and end points are edited as numbers; the servo does
  not move to them.
- FACTORY DEFAULT is not offered for the D series; for a classic servo it
  is the HPP-21 Plus's copy of cells 0x30 to 0x53, tested in the host
  model only.
- D series POWER with an off time of 0ms still switches a controllable
  supply off and on. With a PD mini or the carrier's fixed 5V supply, the
  servo therefore restarts at every CONNECT.
- A classic read takes 2 render frames a cell; at 33ms a frame 100 cells
  take 6.6s in the host model.
