**English** | [Deutsch](Carrier-de.md)

# The rbmod carrier

The rbmod carrier holds the Waveshare RP2350-CAN module and connects
each lead to a fixed GPIO (general-purpose input/output). The panel
cannot change these pin assignments. The carrier's IOmcu runs its own
image, `rcbench-iomcu-rbmod`, and reports board 2 in IDENTITY register 5
([Link: Boards with soldered pins](Link.md#boards-with-soldered-pins)).
How to solder, measure and power it: [Build the carrier](BuildCarrier.md).
Schematic, board and production files:
[hardware/carrier](../hardware/carrier/README.md).

The board exists as rev 1 (V1) and rev 2 (V2). They differ in the order of
J1's pins and in the rows of J1 and J2
([Connectors J1 and J2](#connectors-j1-and-j2)). One image serves both: the
version is chosen on the panel ([V1 or V2](#v1-or-v2)).

## Pins

| Signal | GPIO | Connector |
| --- | --- | --- |
| PROGP01, PROGP02, PROGP03, PROGP04, V2 | 0, 13, 14, 15 | J1 |
| PROGP01, PROGP02, PROGP03, PROGP04, V1 | 15, 0, 13, 14 | J1 |
| PWM01, PWM02, PWM03, PWM04 | 5, 4, 2, 1 | J2 |
| SDA01 / SCL01, the sensor bus (I2C0) | 16 / 17 | J5 |
| SDA02 / SCL02 (I2C1) | 18 / 19 | J4 |
| PDMINI TX / RX | 7 / 6 | J6 |
| TAP | 22 | J9 |
| PROGP_5V_EN, the enable of the programming ports' 5V | 21 | none |
| HEARTBEAT | 3 | J3 |
| CAN (Controller Area Network) | 8 to 12 | on the module |
| unused, reserved | 20, 26, 27, 28 | none |

These numbers hold from link protocol 4.48 (first pre-release `v0.24.1-rc1`).
Release 0.24.0 and every tag before `v0.24.1-rc1` name the ports otherwise:
PROGP01 to PROGP04 are GPIO 13, 14, 15, 0 and PWM01 to PWM04 are GPIO 2, 4,
5, 1. The table under [Connectors J1 and J2](#connectors-j1-and-j2) gives the
names by position. The link, the settings and the plane files number the ports
and outputs in this order: PROGP0n is port n and PWM0n is output n.

GPIO 26 to GPIO 28 are ADC (analog-to-digital converter) pins and not 5V
tolerant. No servo line is on them.

The second I2C (Inter-Integrated Circuit) bus on J4 is not driven in this
release.

## Connectors J1 and J2

Each position is signal, + and GND. Every signal has a 120Ω series
resistor. The rows, seen from the front with the display towards you:

| Row | V1 | V2 |
| --- | --- | --- |
| top | GND | signal |
| middle | + | + |
| bottom | signal | GND |

On V2 plug a servo with its signal wire up, on V1 with its signal wire down.

The positions count 1, 2, 3, 4 from left to right in the same view.

| J1 position | Signal | GPIO on V2 | GPIO on V1 | + rail |
| --- | --- | --- | --- | --- |
| 1 | PROGP04 | 15 | 14 | VCC_PROGPORT |
| 2 | PROGP03 | 14 | 13 | VCC_PROGPORT |
| 3 | PROGP02 | 13 | 0 | VCC_PROGPORT |
| 4 | PROGP01 | 0 | 15, after the [Rev 1 rework](#rev-1-rework) | VCC_PROGPORT |

J2 is the same on both.

| J2 position | Signal | GPIO | + rail |
| --- | --- | --- | --- |
| 1 | PWM04 | 1 | VCC_SERVOPORT_A |
| 2 | PWM03 | 2 | VCC_SERVOPORT_A |
| 3 | PWM02 | 4 | VCC_SERVOPORT_B |
| 4 | PWM01 | 5 | VCC_SERVOPORT_B |

The panel names the positions themselves, `J1-1` to `J1-4` and `J2-1` to `J2-4`
([Screens: Port names](Screens-bench.md#port-names)). SERVO RAIL A feeds
J2-1 and J2-2, SERVO RAIL B J2-3 and J2-4. A port or output of the link counts
the other way: port n is J1 position 5 - n, output n is J2 position 5 - n.

Older images give the same plugs other names. Read the name your panel shows
in the column of its version; the GPIO is the same wire in every version. The
table is V2's:

| Position from the left | GPIO of J1 | J1, `v0.24.1-rc1` to `v0.24.2-rc2` | J1, 0.24.0 and older | GPIO of J2 | J2, `v0.24.1-rc1` to `v0.24.2-rc2` | J2, 0.24.0 and older |
| --- | --- | --- | --- | --- | --- | --- |
| 1 | 15 | position 4 | PROG PORT 3 | 1 | position 4 | output 4 |
| 2 | 14 | position 3 | PROG PORT 2 | 2 | position 3 | output 1 |
| 3 | 13 | position 2 | PROG PORT 1 | 4 | position 2 | output 2 |
| 4 | 0 | position 1 | PROG PORT 4 | 5 | position 1 | output 3 |

A panel that kept its settings from an older image says it once, in the band:
`J1 and J2 now count 1 to 4 from the left. No setting changed.` Every kept
choice stays on its GPIO and shows the name of its position. The notice counts as
shown after its 4s or a tap on it. One that an alert, a STOP or ARM ends comes
again once the band is free and the bench is at SAFE with its outputs off, at
the latest after the next start. The key `rbmod_left` holds that the notice was
shown; no settings file has it, and a reset of the settings leaves it.

The schematic's net labels name the pins otherwise (GPIO 0 PROGP04, GPIO 13
to 15 PROGP01 to PROGP03, GPIO 2 PWM01, GPIO 5 PWM03). The square pad of
either header is its pin 1, which is position 4.

Seen from the front, with the display towards you, J1 and J2 are on the
bottom wall of the bench case, on the right. Left to right: XT60, USB-C
in, J2 positions 1, 2, 3, 4, then J1 positions 1, 2, 3, 4.

### V1 or V2

SETUP > LAYOUT holds the choice CARRIER, V1 or V2. The IOmcu keeps it in its
flash, so it stays with the board; V2 stands until V1 is chosen. `J1-n` on the
panel is J1 position n on either, the link's port 5 - n: the pulse, the KST,
Hitec and ESC (electronic speed controller) programmers, the receiver line and
the watches of that port all take the position's GPIO.

| Rule | Value |
| --- | --- |
| Taken | at SAFE with the PD mini's output and PROG 5V off, no programmer and no receiver line on a port, no IOmcu update running |
| Otherwise | the choice is grey and a tap names the reason; the IOmcu refuses a write with BUSY |
| Shown | the version the IOmcu reads back, not the one tapped |
| IOmcu | link protocol 4.61 or later ([Link: BOARD](Link.md#board)). An older one numbers its ports as V2 does, and the choice is grey |
| The LA (logic analyser) image | does not serve the version; the panel names the pins by the last one read |
| After a change | every port's FUNC is NONE until the panel asks for the chosen port again |

The wires do not move with the choice, so every kept value stays on its GPIO.
PORT n is the number the link, the settings and the flash keep:

| What is kept | V2 to V1 | V1 to V2 |
| --- | --- | --- |
| The ports' slew and endpoints and the watches at PORT n, in the IOmcu; SERVO TESTER PORT n (`srv_target`), the SENSORS WATCHES rows at PORT n and RECEIVER's port (`rx_port`), in the panel | PORT 1, 2, 3, 4 become PORT 2, 3, 4, 1 | PORT 1, 2, 3, 4 become PORT 4, 1, 2, 3 |
| The binding, channel settings and rails of J2 | unchanged | unchanged |
| The records of an interrupted write of a KST or Hitec servo | unchanged: each names the GPIO of its write and counts for the port on that GPIO, whatever its number. A record without the GPIO, of version 1, counts for the port of its number | unchanged |
| The ports P1 to P4 of a plane on the card (SERVO > PLANE) | unchanged: P n is J1 position 5 - n | unchanged |

A servo in position 1 of a V1 with J1-1 chosen under V2 gets the 5V and
no pulse. After the change to V1 the panel shows J1-4, the same GPIO as
before; choose J1-1 for that servo.

The panel's key `rbmod_rev` says which version its numbers are of, 2 without
the key. Its numbers move once, when the IOmcu reads back another version: at
the choice, at a link-up, or after Load settings of a file from the other
version. While a KST session or a run holds SERVO TESTER they wait for its end,
and a file of the other version then loads without its port and output numbers;
the list of lines not taken names them. Where the numbers move without a tap on
CARRIER, a notice says `The port numbers now follow carrier V1, each on its
GPIO.` This is so when the IOmcu's record is lost, its image is older than
4.61, the panel is on another bench, or a settings file of the other version or
without the key was loaded. A power cut during the save moves no number twice:
the next start saves again. If an older panel image starts before that save,
the port numbers chosen on it are replaced by those of the cut save at the next
start of an image of 4.61 or later. A reset of the settings leaves the version. On a panel with no
settings kept, RECEIVER starts on the port its default names on that version,
PORT 1. An IOmcu taken back to an image before 4.61 is V2 again, and its
watches at PORT n are one port off until they are set again.

### PWM slices

J2-3 (GPIO 4) and J2-4 (GPIO 5) are one PWM (pulse-width modulation)
slice and run at one frame rate. J2-1 (GPIO 1) shares slice 0 with
GPIO 0, which is J1-4 on V2 and J1-3 on V1. GPIO 14 and GPIO 15 share
slice 7: J1-2 and J1-1 on V2, J1-1 and J1-4 on V1. From protocol 4.48 the servo tester drives the chosen
programming port's pulse ([The programming port](#the-programming-port)).
The binding of J2 comes first: a PWM output bound on J2-1
sets the port on GPIO 0 back to FUNC NONE, and while J2-1 carries a PWM
output, that port takes no pulse. Only the chosen port runs as SERVO PWM, so
the two ports of slice 7 never pulse together.

### Stored port numbers

This is the move from an image before link protocol 4.48; the one between V1
and V2 is under [V1 or V2](#v1-or-v2). The numbers follow the connector from
4.48, V2's until V1 is chosen. A carrier that
ran an older image keeps its binding, its channel settings, its watches
and its port settings on the same GPIO after the update:

| What is kept | Kept as | On the carrier after the update |
| --- | --- | --- |
| The output binding (OUTPUTS) | slots in the IOmcu's flash, in the order GPIO 2, 4, 5, 1 before 4.48 | At its start the IOmcu sorts the slots into the order PWM01 to PWM04 (GPIO 5, 4, 2, 1) and numbers the channels from 0 in that order. Each protocol stays on its pin, and the panel reads the binding with no error. The record is saved again. |
| Each channel's role, slew and endpoints (CHAN_CFG) | by channel in the IOmcu's flash | moved with its slot's channel, so they stay with the pin |
| An IOmcu WATCHES value at OUT n or PORT n | by channel and port number in the IOmcu's flash | OUT n moves with its channel. PORT n moves to the number that keeps its GPIO, once: a record of 4.48 or later carries `order` 1, on V1 `order` 2, and is not moved again. |
| The ports' kept slew and endpoints | by port number in the IOmcu's flash | moved once with the port numbers |
| SERVO TESTER PORT n (`srv_target`) | a port number in the panel's settings | A store or a loaded file without the key `rbmod_ports` holds the numbers where PORT 1 is GPIO 13. On the carrier the panel moves PORT 1, 2, 3, 4 to PORT 2, 3, 4, 1, the same GPIO, sets `rbmod_ports` to 1 and saves: at the first link to an IOmcu of 4.48 or later, and in the frame after Load settings or a restore of such a file. Beside an IOmcu of 4.36 to 4.47, which numbers its ports in the old order, the numbers stay as they are, so the TARGET and the watches the panel sends name the same GPIO. On another board the numbers stay and the key goes to 2. |
| A SENSORS WATCHES row at PORT 1 to PORT 4 | a port number in the panel's settings | moved with SERVO TESTER, to the same GPIO |
| A SENSORS WATCHES row at OUT 1 to OUT 8 | an output channel in the panel's settings | With `rbmod_ports` at 1 and the carrier's binding read from an IOmcu of 4.48, the row moves to the channel its lead has in the new order, and the key goes to 2 |

A panel taken back to a build before 4.48 reads the stored PORT n in the
order where PORT 1 is GPIO 13. A panel of 4.48 beside an IOmcu older than
4.48 reads a binding of two or more of GPIO 5, 4 and 2 as `PINS DAMAGED: CLEAR ALL ON OUTPUTS, THEN SET THEM` until the IOmcu runs the image the panel carries.

## The programming port

The KST and Hitec programmers share a programming port with the servo
tester. The panel stores the choice across restarts in SERVO TESTER
(SET_SERVO_TARGET): 1 to 4 select PROGP01 to PROGP04, J1-4 to J1-1; 0 selects the servo
outputs. Choose the port in either of these places:

- the programmers' PORT row, before CONNECT: a tap on the row's label
  opens `J1-1 PROG PORT` to `J1-4 PROG PORT`
  ([Servo programmer: The port on the rbmod carrier](ServoProgrammer.md#the-port-on-the-rbmod-carrier));
- the PORT button on every SERVO function screen: a tap opens
  `J2 SERVO OUTPUTS` and `J1-1 PROG PORT` to `J1-4 PROG PORT` over the left card
  ([Screens: SERVO](Screens-bench.md#servo));
- a `J1-n PROG PORT` entry on SETUP > OUTPUTS, SERVO TESTER `J1-n`
  ([Screens: On the rbmod carrier](Screens-setup.md#on-the-rbmod-carrier)).

| Rule | Value |
| --- | --- |
| IOmcu protocol | 4.48 or later. A carrier of 4.36 to 4.47 numbers its ports GPIO 13, 14, 15, 0, and one older than 4.36 holds every FUNC at NONE; the panel offers no choice to either |
| FUNC of the chosen port | SERVO PWM, asked by the panel; the other three NONE |
| FUNC taken by the IOmcu | NONE or SERVO PWM; DShot is refused with BAD_VALUE |
| FUNC at an IOmcu start | NONE on every port; the panel asks for SERVO PWM again |
| Locked | ARMED or asked to arm, a test, a sweep or a limit run, a programmer holding a port |
| J1-4 on V2, J1-3 on V1 | not offered while J2-1 carries a PWM output: `J1-4 SHARES PWM SLICE 0 WITH J2-1 (GPIO 1)`, on V1 with J1-3. A run on it that was chosen before is refused with the same line, and so is ARM |
| Pulse | only while PROG 5V reads ON. PORT PWM ON is taken with PROG 5V off, and OUTPUTS reads `PORT PWM ON: ARM ON SERVO SWITCHES PROG 5V AND PULSES ON`; OUTPUT in SERVO's settings reads `PROG 5V OFF: ARM SWITCHES IT ON`, and the READY card of a servo test, RUDDER AUTO and a limit run reads `PROG 5V OFF: START SWITCHES IT ON` |
| Supply | M7's fixed 5V on GPIO 21; a servo test's voltage steps reach the servo rails, not the port, so a test there is refused with `PROG PORTS RUN AT 5V FIXED: NO STEPS` |
| Current | INA3221 0x40 CH3 reads all four ports together |

A pulse on a programming port runs only while the bank is ARMED. Every
error, a STOP and a silent link disarm the bank, and the port's next frame
is 0 (`test_outputs_hw_ports`). Every error, a lost heartbeat and a silent
link also switch GPIO 21 off. A PROG 5V OFF by hand stops the pulse as
well: the panel asks for the pulse only while the box reads ON.

The panel switches the port's pulse on only while the bench is SAFE, as
on every board; it switches it off at once. A PROG 5V switched on while
ARMED leaves the pulse off until the next SAFE: the limit run then reads
`PORT PWM ON, WAITING FOR SAFE: DISARM, THEN ARM`.

PORT PWM is on OUTPUTS. The PROG 5V box is on SUPPLY; SERVO switches
the 5V through ARM and ARM + START ([The PROG 5V box](#the-prog-5v-box)).
A PROG 5V switched on from SERVO stays on
from one SERVO screen to another, the hub included. Leaving SERVO switches
it off, also after a programmer's session that switched it off and on.

On LIVE, SWEEP and RUDDER the READY card's rows PORT and PROG 5V carry a
green arrow while SAFE with PORT PWM or PROG 5V off: PORT reads
`J1-4 PWM OFF`, PROG 5V `ARM SWITCHES IT ON`.
ARM's 2s hold then switches PORT PWM ON and PROG 5V ON, waits up to 1000ms
for both to read back, arms and waits up to 500ms for ARMED. A step that
fails names itself in the alert band and switches every output off. DISARM
switches the bench to SAFE and PROG 5V off
([Servo: ARM switches the supply](Servo.md#arm-switches-the-supply-on-live-sweep-and-rudder)).

RUDDER AUTO and LIMIT RUN need no step by hand: their HOLD 2s: ARM +
START, from SAFE, switches PORT PWM ON, then PROG 5V ON, waits up to 1000ms
for the PROG 5V, the port's PWM bit (set while SAFE) and an INA3221 window
begun after both, arms, waits up to 500ms for ARMED and starts the run. The
pulse runs from the ARM ([Servo: AUTO end points](Servo.md#auto-end-points),
[Servo: Running it](Servo.md#running-it)). Their READY card reads `START
SWITCHES IT ON` on the PROG 5V and PORT PWM rows while SAFE. A step that
fails names itself in the alert band and ends with the bench SAFE, PROG 5V
off.

## S.BUS servos on J2

One J2 position carries an S.BUS line: OUTPUTS binds J2-1 to J2-4 as
S.BUS or S.BUS FAST, and the signal pin is the line, 100,000 baud, 8 bits,
even parity, 2 stop bits, inverted, idle low, through the position's 120Ω
resistor ([S.BUS output](Link.md#sbus-output)). S.BUS servos hang
on that one pin, each set to its own channel (the servo's own setting or
programmer), 8 channels at most; the signal wires of the servos are joined
at one point or at a hub, and + and GND go to the rail of the position (J2 positions 1 and
2 VCC_SERVOPORT_A, 3 and 4 VCC_SERVOPORT_B), which the PD mini feeds. The
other three J2 positions carry no PWM output of their own while the S.BUS slot
is bound: the slot takes all 8 channels of the bank, as PPM does. A position
can be bound as COPY S.BUS instead: its PWM pin then carries the pulse of one
channel of the line, CH 1 to CH 8 as the OUTPUTS list says, for a servo on a
PWM lead beside the S.BUS servos ([Screens](Screens-setup.md#outputs)). The line and
up to 3 copies fill the 4 positions. A servo on S.BUS does
not need the PWM frame rate; the SERVO screen's FRAME RATE applies to PWM
outputs only.

The number of servos a rail carries is set by the PD mini's current limit
and the current each servo draws; it is not computed here. A rail reads its
current on SERVO RAIL A or B ([The current monitor](#the-current-monitor)).
The wiring of a servo's S.BUS signal wire to a 3.3V logic pin through the
120Ω resistor is not measured with any servo; the S.BUS servos' input level
and the length of a daisy chain they accept are not measured.

## Power

| Part | Input | Output | Switched by |
| --- | --- | --- | --- |
| M6, USB-C PD (Power Delivery) trigger | USB-C | the +15V net | its DIP switch sets 5V, 9V, 12V, 15V or 20V |
| M7, buck | the +15V net | 5V, VCC_PROGPORT_DCDC: the programming ports on J1 | EN on GPIO 21, with a pull-down on EN |
| M8, buck | the +15V net | +5V: the module's VBUS and J7 | always on |
| PD mini, on J8 | its own input | VCC_PDMINI: the servo rails A and B on J2 | the SUPPLY page: OUTPUT ON on SUPPLY, ARM on SERVO, the servo supply box on RECEIVER ([Receivers](Receivers.md#the-servo-supply)) |

M7's fixed 5V supplies the programming ports independently of the PD
mini. During a KST or Hitec session, the operator retains control of the
PD mini: SUPPLY accepts OUTPUT ON and set
points that it would refuse during a session on other boards. KST and
Chaservo servos are programmed at 5V. On the carrier, the programmers
cannot change the programming-port voltage. Their MORE list reads
`PROGRAMMING VOLTAGE: 5V FIXED, GPIO 21` and offers no voltage or current
setting.

The KST and Hitec programmers switch GPIO 21 on and off for a session,
through the PROG_SUPPLY page (link 4.32). The PROG 5V box on SUPPLY's
LIVE task and on RECEIVER switches it by hand: PROG 5V ON is a
2s hold, PROG 5V OFF acts on the press, taken with the bench SAFE or
ARMED, as the PD mini's OUTPUT ON and OUTPUT OFF are. The box names the pin, `PROG PORTS 5V, GPIO 21: OFF`
(on RECEIVER, whose box is narrower, `PROG PORTS 5V: ON` and `UNKNOWN` stand without it),
and shows the last 50ms window of 0x40 CH3 with its power,
`5.02V  0.120A  0.60W`, and right of it a 72 x 20px plot of the windows
([The current monitor](#the-current-monitor)). While a programmer's
session holds the 5V the box takes no press and reads
`HELD BY J1-n PROG PORT`. SUPPLY also shows the state under OUTPUT:
`PROG PORTS 5V, GPIO 21: ON` or `OFF`.
Every error, a lost heartbeat and a silent link switch it off; a write to
the servo's memory keeps it on until the write ends, 10000ms at most
([Safety, The carrier's programming-port 5V](Safety.md#the-carriers-programming-port-5v)).

The IOmcu drives GPIO 21 low from the first statement of `main()`. While
the IOmcu does not drive GPIO 21 (in reset, in BOOTSEL, unpowered), the
pull-down on EN holds M7 off.

### The input supply

M6's DIP switch is set to 15V on the carrier. M7 makes the programming
ports' 5V from the +15V net, so an input source that delivers 5V instead
leaves M7 short of 5V: a KST or Hitec CONNECT then finds no servo.

The PD mini on J8 runs from the same input and reports its input
voltage. The IOmcu reads it every 500ms while the PD mini is enabled and
answers, with its output on or off; the panel reads the SUPPLY page every
100ms. While that reading is under 13.5V (`PROG5V_INPUT_MIN_MV`: 15V less
10%, room for the reading and the cable's drop), the panel warns and
refuses:

| Where | What it shows or does |
| --- | --- |
| The alert band, once as the reading goes under 13.5V, taken back when it is 13.5V or more | `INPUT 5.1V: NEEDS 15V. CHECK THE SUPPLY VOLTAGE` |
| SUPPLY's head line, in red | `PD MINI TX GPIO 7 RX GPIO 6   INPUT 5.1V < 15V` |
| The PROG 5V box's second line, in red | `INPUT 5.1V: NEEDS 15V` |
| PROG 5V ON | Takes no hold; the alert band names the input. An input that goes low during the 2s hold ends it the same way, and the control task refuses an ON that reaches it while the input is low, writing nothing. |
| The PROG 5V row of the READY card on KST, HITEC, LIMIT RUN and RUDDER AUTO, in red | `INPUT 5.1V < 15V`; a tap names the input in the alert band. |
| CONNECT on KST and HITEC | Takes no hold; the alert band names the input. An input that goes low during the 2s hold ends it the same way. The session stays in PWM, the 5V off. |
| ARM + START on LIMIT RUN and RUDDER AUTO | Refused with `PROG 5V: INPUT 5.1V: NEEDS 15V. CHECK THE SUPPLY VOLTAGE`; no output is switched. |
| The steps of ARM and ARM + START that switch PROG 5V, on every SERVO screen | An input that goes low after the hold, up to and during the read-back, ends them at once: every output off, the failure line naming the input. |
| A limit run's or RUDDER AUTO's CONNECT, after START | Refused while the input is low; the run ends. |

The volts are in tenths, rounded down: 13.49V reads `13.4V`. Without a
PD mini reading there is no warning from the input: the PD mini disabled,
not fitted, not answering, or the panel's last read of its page older than
1500ms. The check
after PROG 5V ON ([PROG 5V missing or lost](#prog-5v-missing-or-lost))
covers that case. V1 has no other reading of the input
([Rev 1 rework](#rev-1-rework)).

![SUPPLY with the input at 5.1V](img/supply-rbmod-input.png)

![KST with the input at 5.1V: CONNECT refused](img/servo-kst-rbmod-input.png)

| An ON that does not take | Alert |
| --- | --- |
| no live heartbeat, FAULT 10 (NOT_ARMED) | `PROG 5V stays off: the IOmcu gets no heartbeat. Check stop button and heartbeat wire.` |
| the IOmcu's failsafe, FAULT 01 (NOT_ARMED) | `PROG 5V stays off: the IOmcu is still stopped from before. Press STOP, then hold it 2s.` |
| a port holds the 5V (BAD_VALUE) | `PROG 5V stays off: a programmer holds a port. Tap LEAVE there first.` |
| no answer; the OFF follows | `PROG 5V ON was not confirmed. Check the CAN cable, then try again.` |
| taken across lost touch events; the bench goes SAFE | `A touch was lost while switching on, PROG 5V stays off. Hold the button again.` |
| a press while a port holds the 5V or the page reads UNKNOWN | `A programmer holds a PROG port and its 5V. Tap LEAVE there first.` |

### A 4S LiPo as the input

A 4S LiPo (lithium polymer) pack can feed the bench at its USB-C input in
place of the 15V charger. A full one has 16.8V. The panel cannot tell a pack
from a charger by the voltage, so SETUP > PANEL > 4S LiPo watch says which
one it is. The watch is OFF by default. OFF, the panel expects the 15V
charger. Never connect a charger and a pack at the same time.

To connect it:

1. Take a pack of 4 cells (4S), never of more: a full 5S has 21V. The USB-C
   board passes the pack's voltage on as it is, whatever its DIP switch says,
   and the converters behind it take up to 20V.
2. You need a cable from a USB-C plug to XT30 or XT60, to match the plug of your
   pack. Measure the polarity at the plug before the first use: plus belongs on
   VBUS, minus on GND. Put a 5A fuse into the plus wire, close to the pack.
3. While the bench runs from the charger, set SETUP > PANEL > 4S LiPo watch to
   ON and tap SAVE. It warns at 3.0V a cell and switches nothing off. It needs
   the PD mini, switched on under SUPPLY > OPTIONS > PD MINI.
4. Unplug the charger and plug the cable with the pack into the bench's USB-C
   input. The bench's XT60 socket is an output: a battery never goes in there.
5. Unplug the pack after use. The bench goes on drawing from it, also at SAFE.

With the watch ON the panel reads the pack's voltage from the PD mini, every
500ms, and warns. It switches nothing off and refuses no ARM.

| Input | What the panel shows |
| --- | --- |
| over 12.0V, up to 17.0V | `PACK 15.2V 3.80V/CELL` in SUPPLY's head line and on the menu's SUPPLY tile |
| 12.0V or less for 3s, 3.00V a cell | the same line in red, the red chip PACK LOW on the band and the alert `Pack at 11.9V, 2.97V a cell: too low. Unplug the pack.` |
| under 10.0V for 3s | as above, the alert reads `Input 9.9V: no 4S pack, or one discharged too far. Unplug the pack.` |
| over 17.0V for 3s | the red chip NOT 4S and the alert `Input 20.0V: too high for a 4S pack. Unplug it, a full one has 16.8V.` |
| no reading | `PACK NOT WATCHED` in amber, and after 10s once the alert `4S pack not watched: no reading from the PD mini. Check the PD mini on SUPPLY.` |

- 3s are six readings of the PD mini. A shorter dip, such as a servo's start,
  does not warn.
- PACK LOW goes when the pack has had 12.4V or more for 3s, 3.10V a cell. NOT
  4S goes at 16.9V or less.
- An alert stands on the band for 30s or until a tap. While the pack is still
  low it comes back 30s after it left. An alert or a notice of another cause
  stands its time first: the pack's follows as that one leaves, and the red
  chip shows meanwhile.
- PACK LOW and NOT 4S keep the screen lit
  ([Dim after](Screens-setup.md#panel-dim-after)). They stay when the reading
  stops: the last one was past the limit.
- The rules of [The input supply](#the-input-supply) go by the last reading
  while the PD mini answers, also by one older than 1500ms. They stand at
  6.0V in place of 13.5V, and their texts name 6V:
  `INPUT 5.1V: NEEDS 6V. CHECK THE SUPPLY VOLTAGE`. M7 makes its 5V from 6V to 20V. The band's warning for a low
  input is the watch's then.
- The PD mini gives at most its input less 0.7V: 11.3V from a pack at 12.0V.

Current limitations:

- The watch does not disconnect the pack. The panel, the IOmcu and the
  converters go on drawing from it until you unplug it.
- It reads the voltage of the whole pack, not of single cells. One cell can
  be under 3.00V while the pack has more than 12.0V.
- It needs a PD mini that is switched on and answers. Without one the pack
  is not watched. A reading older than 1500ms counts as none. An IOmcu image
  that does not tell the reading's age ([Link](Link.md), SUPPLY, flag bit 12)
  leaves the last voltage standing while the PD mini answers all but its
  input read; update the IOmcu with the panel. The firmware does not read
  V2's divider on GPIO 26: the IOmcu takes a V1 whose version was never
  chosen for a V2.
- The error of the PD mini's input reading is not measured. An error of 0.1V
  at the input is 0.025V a cell.
- A 15V charger with the watch ON reads as a pack of 3.75V a cell. A pack
  with the watch OFF gets no warning at 12.0V, and under 13.5V the panel
  asks for 15V.
- A 4S pack of LiHV cells, charged to 4.35V a cell, has 17.4V and shows NOT
  4S until it is at 16.9V.

![SUPPLY with a 4S pack at 15.2V](img/supply-rbmod-pack.png)

![SUPPLY with the pack at 11.9V: PACK LOW and its alert](img/supply-rbmod-pack-low.png)

![SUPPLY without a reading of the pack](img/supply-rbmod-pack-blind.png)

### The PROG 5V box

The PROG 5V box on SUPPLY and on RECEIVER switches the 5V by hand: PROG 5V ON is a 2s
hold, PROG 5V OFF acts on the press. SERVO has no box: ARM on LIVE, SWEEP and RUDDER
and ARM + START on LIMIT RUN and RUDDER AUTO switch the 5V on, and on KST
and HITEC a press on the READY card's supply row switches it off. The panel judges the ON as it judges the PD
mini's OUTPUT ON:

- It is taken with the bench SAFE or ARMED; no switch to ARMED is asked.
- It is dropped when a STOP, an OFF or a touch loss came after the hold
  completed, and while a port holds the 5V. An error, an OFF or a restart
  of the link after the hold began refuses it as well, also once that OFF
  is written (`prog_supply_link_cuts()`).
- It is written once as OUTPUT 1 and not repeated. The IOmcu refuses it
  without a live heartbeat (NOT_ARMED) and while a port holds the 5V
  (BAD_VALUE); each, and no answer, gets an alert
  (the table above). In the IOmcu's failsafe (FAULT 01) the panel clears that
  first ([Arm latch](Safety.md#arm-latch)). An ON without an answer owes an
  OFF: the IOmcu may have taken it and lost its reply.
- An ON taken across lost touch events is an error: SAFE, the 5V off.
- An error, PROG 5V OFF and leaving the screen whose box switched it on
  write OFF, the last also while the ON is still on its way. An error
  drops an ON not yet written. The OFF is a flag beside its queue entry,
  as the PD mini's OUTPUT OFF is, so a full queue does not drop it.
- The 5V stays SERVO's or SUPPLY's over a programmer's power cycle, and a
  CONNECT that switches it on makes it SERVO's. The owner goes with an OFF
  asked, or read while no port holds the 5V.
- While a port holds the 5V, leaving the screen owes the OFF: it is written
  when the port is released. In the off time of a power cycle, and for a
  CONNECT on its way, which is aborted, it is written at once, and the IOmcu
  then refuses the port's ON until the release. The panel reads the page
  every 200ms and the off time is 1000ms for KST and 500ms for Hitec's
  classic series. The screen opened again takes an OFF not yet written back.
- While a port holds the 5V the box takes no press.
- A firmware install, an IOmcu update, a flash write and the Wi-Fi count
  the ON from the moment it is queued (`supplies_live_or_coming()`).

### PROG 5V missing or lost

INA3221 0x40 CH3 measures VCC_PROGPORT_DCDC, M7's output. The panel
watches it on every ON the PROG_SUPPLY page reads: the PROG 5V box's, the
ON of ARM and of ARM + START, and a KST or Hitec session's. The page must
report GPIO 21 on or have acknowledged the panel's ON, and the heartbeat
must be running. The watch judges each 50ms window by its mean bus
voltage:

- **Missing:** no window of 4750mV or more by 200ms after the ON
  (`PROG5V_MIN_MV`, 5V less 5%, the lower bound of USB's 5V range;
  `PROG5V_REACH_MS`, the page's read period). The first new window read
  at or after 200ms decides. On an input of 5V M7 cannot make 5V; what
  it makes there is not measured.
- **Lost:** once a window has read 4750mV or more, two consecutive new
  windows under 3000mV (`PROG5V_LOST_MV`), both read at least 500ms after
  the ON.

Only the start is held to 4750mV. Under a servo's load the shunt and M7's
load regulation pull the reading towards 4750mV, and a run is not stopped
for that. 3000mV is under M7's under-voltage latch of 3.25V: a latched
output falls close to 0V.

M7's controller, most likely a JoulWatt JW5068A (not confirmed on the
module), latches its output off on an over-voltage (over 6.0V for 20us) or
an under-voltage (under 3.25V for 200us). It starts again only when EN is
toggled. The known cause on the carrier is the over-voltage latch: a servo
on a programming port that brakes feeds energy back into the 5V, which M7
cannot sink. A zener on the rail absorbs it on a reworked board
([Rev 1 rework](#rev-1-rework), item 3). The PROG_SUPPLY page then still
reads GPIO 21 on.

Either finding is a bench error:

- SAFE, every output off, and the page's OFF
  ([Safety, Errors](Safety.md#errors)). The next PROG 5V ON toggles EN and
  clears M7's latch.
- The band, missing: `PROG 5V MISSING: 3.1V AFTER 200ms. CHECK THE SUPPLY
  VOLTAGE`; lost: `PROG 5V dropped (INA3221 0x40 CH3: 0.12V), all off. Check servo and wiring.`
- The console: `PROG 5V missing: INA3221 0x40 CH3 read 3.10V 200ms after
  ON. All outputs off.` or `PROG 5V lost: INA3221 0x40 CH3 read 0.12V,
  0.08V in 2 windows, 640ms after ON. All outputs off.`
- One error an ON: none again until the 5V has been off and on.

The 200ms count from the moment the panel sees the ON: the acknowledged
write of the box's ON, or the first page read that shows a session's ON.
A window is 50ms and the panel reads one every 40ms, so at least two whole
windows closed after the ON are read in 200ms. Two windows for a loss
keep one window of a heavy load's sag from tripping. Each window is
counted once by its number. An OFF request, whether from the operator or
an error, restarts the 500ms interval and holds a missing finding back
until it has passed: the page can still report the 5V as on until its
next read, at most 200ms later.

A KST or Hitec session switches the 5V off and on itself: a KST rail cycle
keeps it off for 1000ms, a classic Hitec entry for 500ms. The panel sees
GPIO 21 only at its page reads, every 200ms. While a session holds the 5V
a finding waits for a page read made after it that still reads GPIO 21 on;
a read that shows it off, or a window that is not low (4750mV or more
before the 5V came, 3000mV or more after), drops it. The window is judged
first: the panel reads PROG_SUPPLY before the windows in a pass, so a
window that has recovered drops the finding even when it comes in the
same pass as the page read that would confirm it.
A session's error therefore comes up to 200ms later than the box's.

The rule is `shared/safety/prog5v_lost.c` under `test_prog5v_lost`;
`test_prog5v_wire` drives it with the pages as the panel does.

Current limitations:

- Without an INA3221 channel watching PROG 5V there is no watch: no map in
  force with a channel set to watch PROG 5V, or no window of that channel
  read (the part offline, the link down). A board without the PROG_SUPPLY
  switch has no watch either.
- A session that switches the 5V off and on again between two page reads
  (under 200ms) and leaves it off across the read after a finding trips
  the watch. No session of the firmware switches it off for less than
  500ms, except a Hitec D series entry, whose off time is 0ms.
- A load that holds the 5V under 3000mV for two windows, for example a
  stalled servo past M7's current limit, is a loss. M7's current limit
  is not measured.
- The detection time on hardware is not measured. By the rule it is
  200ms to about 240ms after the ON for a missing 5V, and 2 new windows
  after the collapse, about 100ms, plus the 500ms after the ON for a loss;
  under a session up to 200ms more.

![SUPPLY on the carrier](img/supply-rbmod.png)

![LIVE on the carrier: PORT and PROG 5V with a green arrow, ARM switches them on](img/servo-rbmod.png)

![The KST programmer holding the 5V](img/servo-kst-rbmod.png)

## The current monitor

An INA3221 (M5) on the sensor bus at address 0x40 watches the three
supplies. Its VS is +3.3V. Its VPU has no net on the carrier. The module's I2C
pull-ups are bus 1's pull-ups: the firmware runs bus 1
(GPIO 16 SDA, GPIO 17 SCL) with the RP2350's pad pulls off.

| Channel | From | To |
| --- | --- | --- |
| CH1 | VCC_PDMINI | VCC_SERVOPORT_B, J2 positions 3 and 4 |
| CH2 | VCC_PDMINI | VCC_SERVOPORT_A, J2 positions 1 and 2 |
| CH3 | VCC_PROGPORT_DCDC (M7) | VCC_PROGPORT, J1 |

The part and channel assignments are fixed. On SENSE_MAP, the IOmcu
keeps the part marked as fitted and each channel assigned to its rail.
It refuses maps that change either assignment
([Link, Boards with soldered pins](Link.md#boards-with-soldered-pins)).
SETUP > SENSORS shows these rows without editing keys:

| Row | Reads |
| --- | --- |
| 0x40 fitted | ON |
| 0x40 CH1 watches | SERVO RAIL B (J2-3, J2-4) |
| 0x40 CH2 watches | SERVO RAIL A (J2-1, J2-2) |
| 0x40 CH3 watches | PROG PORTS 5V (J1-1 to J1-4) |

![SENSORS on the carrier](img/setup-sensors-rbmod.png)

- The shunts and the limits are settings, as on any bench: shunt OFF or
  5.0 to 1000.0mΩ, 100.0mΩ by default; limit OFF or 10 to 32767mA
  ([Screens: SENSORS](Screens-setup.md#sensors-the-ina3221-parts)). M5 is the
  DAOKAI module with 0.1Ω shunts, 100.0mΩ, the default.
- 0x41 to 0x43 are free for parts on J5.
- The channel read at 1kHz, which the servo test and the SERVO screen
  read, is the rail of the lowest GPIO the servo tester drives as SERVO
  PWM: CH2 for GPIO 1 or GPIO 2, CH1 for GPIO 4 or GPIO 5. With SERVO PWM
  on both rails it reads only the rail of the lowest GPIO. With a
  programming port as the tester's target it is CH3.
- With PORT on the bench's outputs and no output bound as SERVO PWM no
  channel watches the target, and none is read at 1kHz. The limit run
  then reads `NO SERVO PWM PIN` and RUDDER AUTO
  `AUTO PROGRAMS A SERVO ON THE PROG PORT`, each before any line about the
  INA3221 ([Servo](Servo.md#auto-end-points)).
- SERVO names the meter by its rail: `INA RAIL A` on the rail line under
  each READY card and over the rail's plot, `INA3221 RAIL A` on the METER
  row of the TEST, LIMIT RUN and RUDDER AUTO cards. The band names the rail of
  a channel over its limit:
  `INA3221 0x40 CH2 (SERVO RAIL A) went over its limit of 0.80A. Check the load.`. Each
  programming port's WATCHED BY line names CH3, `INA3221 PROG 5V`. The run
  log's columns are `rail b`, `rail a` and `prog 5v`.
- An IOmcu image older than protocol 4.33 refuses the carrier's map: 0x40
  reads `NOT ACCEPTED BY THE IOMCU` until the IOmcu runs the panel's
  image.

### Full scale of the rail channels

The INA3221 reads ±163.84mV across a shunt in 40µV steps. With the module's
0.1Ω shunts the full scale is 1.64A and a step is 0.4mA. A reading above
1.64A shows 1.64A. The IOmcu reads the servo rail's channel, CH1 or CH2, at
1kHz. High-voltage servos draw peaks of a few ms above 1.64A while they move.
Measured with a KST X10 at 8.2V in a 388s sweep: the mean of rail A's 50ms
windows ran from 0.13A to 0.47A, the window peak sat at the 1.638A full scale
in 2805 of 7777 windows, and the rail dipped to 7.93V. Each
new clip raises `INA3221 0x40 CH2 shows 1.64A at most, the current is higher. Fit a smaller shunt.` on the band. The alert switches nothing off.

The change that moves the limit is 0.05Ω in place of 0.1Ω on CH1 and
CH2. Two ways reach it:

- Replace the fitted R100 with 0.05Ω (R050), the same size.
- Without desoldering: solder a second R100 (0.1Ω, same size) on top of the
  fitted one. The two in parallel are 0.05Ω.

Then set `0x40 CH1 shunt` and `0x40 CH2 shunt` on SETUP > SENSORS to
50.0mΩ. The full scale is then 3.28A and a step 0.8mA. The shunt rows must
name the fitted part: with 0.05Ω fitted and 100.0mΩ set, readings are half
the current. CH3, the programming ports, keeps 100.0mΩ. Whether 3.28A covers
every peak of a larger servo is not measured.

The switch `Range warnings` on SETUP > SENSORS > SENSOR BUS (ON by default)
hides this alert and the INA228's range alert on the band. OFF changes
nothing else: readings, the CLIPPED marks in plots and run logs and the
clipped counts stay as they are. The switch does not raise the limit.

## The image

| Build | Files | Release asset |
| --- | --- | --- |
| `cmake -S firmware/iomcu -B firmware/iomcu/build-rbmod -DIOMCU_BOARD=rbmod` | `rcbench-iomcu-rbmod-install.uf2`, `rcbench-iomcu-rbmod.uf2`, `rcbench-iomcu-rbmod-pt.uf2`, `rcbench-iomcu-rbmod.bin`, `rcbench-iomcu-rbmod.elf`, and the logic analyser image `rcbench-iomcu-rbmod-la.uf2`, `.bin` and `.elf` | `rcbench-iomcu-rbmod-vX.Y.Z.zip` |

For the first load, use the install UF2 (USB Flashing Format) over USB,
as described in [First run](FirstRun.md#from-the-release-assets). The
panel subsequently offers each IOmcu the image for its reported board.

## The generic image on the carrier

The generic image, `rcbench-iomcu`, reports board 1 (the module wired by
hand) on the carrier too. That image does not know the carrier's pins: J1
and J2 have no names on the panel, PD mini TX and RX read -1 until they are
set, and 0x40 is not fitted in the settings. The panel offers the carrier's
image, `rcbench-iomcu-rbmod`, in two cases: you answer YES to its question,
or two of the carrier's fixed parts answer the generic image.

### The question

At the first link to an IOmcu on the generic image the panel asks
`IS THE MODULE ON THE RBMOD CARRIER?`. It needs no setting.

![The question about the rbmod carrier](img/board-ask.png)

| Answer | What follows |
| --- | --- |
| YES | UPDATES opens, and step 2 IOMCU offers `rcbench-iomcu-rbmod`. Nothing is installed before the 2s hold there. YES is stored (key `rbmod_said`) until an IOmcu reports board 2, so the offer stands after a restart of the panel too. |
| NO | The answer is stored (the same key), and the question does not come again. SETUP > IOMCU shows it under RBMOD CARRIER; ASK AGAIN there opens the question. |
| X, or the HOME tag | The question closes and comes again at the next start of the panel. |

- The image is part of the panel's firmware: the step needs no Wi-Fi, no
  release from GitHub and no SD card. It is grey while the bench is not
  SAFE, the supply output is on, the panel's Wi-Fi is on or the panel
  installs, and names the reason.
- If a newer panel release is known, step 1 PANEL comes first. Its card
  says `Next, step 2 IOMCU installs the carrier's image. SKIP THIS STEP goes
  there now.` The panel restarts after its install, and step 2 then offers
  the carrier's image: YES is stored.
- The panel asks only about an IOmcu that reports board 1 on its normal
  image, after a build check that found the same or another build, and only
  when the panel build carries `rcbench-iomcu-rbmod`. An IOmcu that reports
  another board or runs the logic analyser image is never asked about, nor
  one that takes no update over CAN: load
  `rcbench-iomcu-rbmod-install.uf2` over USB there.
- The question opens on the menu (OVERVIEW), 3s after that check. It waits
  while the bench or the servo node is ARMED, an output, a run or a session
  is on, an update runs, a STOP is latched, or a FAULT or an alert stands,
  and until nothing has touched the panel for 1s. For the first 700ms its
  buttons are grey and take no press. If one of these comes while the
  question is open, it takes no answer, closes once no finger is on the
  panel, and returns afterwards on the menu. With NO stored, a question
  opened by ASK AGAIN does not return: tap ASK AGAIN once more. FAULT 01
  (LINK SILENT) alone does not hold it back: the IOmcu reports it after a
  restart of the panel until the next ARM.
- The band and STOP work while the question is open. The question sends
  nothing to the IOmcu, drives no pin and switches no output.
- The offer of the generic image waits until the question is answered or
  closed, also while the question that was open is away and returns.
- An answer counts for every IOmcu that reports board 1 on this panel, also
  for a module fitted later: IDENTITY carries no serial number. After NO and
  a move to the carrier, tap ASK AGAIN. The two signals below give the offer
  with NO stored too. An IOmcu of another board is never offered the
  carrier's image.
- To take YES back, tap ASK AGAIN and answer NO: the offer of the carrier's
  image goes, and the build is checked against the generic image again.
- A settings file carries the answer to the panel that loads it. RESET on a
  SETUP list does not change it.

### The two signals

Without an answer, the panel offers the image when both parts answer:

| Signal | What the panel reads over the link |
| --- | --- |
| The current monitor | SENSE holds SDA GPIO 16 and SCL GPIO 17 and the INA3221 at 0x40; FLAGS has ONLINE and ID_OK and not ID_WRONG; the die ID is 0x3220 |
| The PD mini | SUPPLY holds TX GPIO 7 and RX GPIO 6, and the module answers (FLAGS bit 0) |

- Both signals are required. One alone gives no warning and no offer: an
  INA3221 module at 0x40 on GPIO 16/17 is the default wiring of a bench
  built by hand, and a PD mini on GPIO 7/6 is a pin choice open to any
  bench.
- Each signal needs the panel's settings to name the part: on SENSORS
  the sensor bus on GPIO 16 / 17 (the default) and 0x40 fitted, on
  SUPPLY's PD mini settings the PD mini enabled on TX GPIO 7 and RX GPIO 6.
  With either unset the panel does not see the carrier by itself. It does
  not probe the pins.
- The rails are no signal: with the PD mini's output off and GPIO 21 not
  driven, CH1 to CH3 read near 0V on any board.
- No offer while the IOmcu runs the logic analyser image, nor to any board
  other than 1.
- The panel looks after each link-up's build check that found the same or
  another build. The offer is the normal IOmcu offer with the carrier's image: the
  band names the image, UPDATES' IOMCU step gives the reason, and the 2s
  hold installs it with the same gates (SAFE, supply output off, Wi-Fi
  off, no panel install)
  ([Screens: IOmcu update](Screens-setup.md#iomcu-update)). The panel build
  carries the image only when it embeds `rcbench-iomcu-rbmod`
  (RCBENCH_IOMCU_RBMOD_BIN); every release panel build does.
- After the install the IOmcu reports board 2 and takes the normal path:
  its build is checked against `rcbench-iomcu-rbmod`.

## On the panel

The panel reads board 2 from the IOmcu and shows the carrier's pins as
fixed:

- SETUP > OUTPUTS shows J2-1 to J2-4 as the four cells of the grid. A
  surface and a throttle protocol on J2-3 and J2-4 together are refused
  by name. The entries `J1-1 PROG PORT` to `J1-4 PROG PORT` name their GPIO,
  offer no pin and no function, and from protocol 4.48 offer SERVO TESTER
  and PORT PWM ([The programming port](#the-programming-port);
  [Screens: On the rbmod carrier](Screens-setup.md#on-the-rbmod-carrier)).
- SETUP > SENSORS shows Sensor SDA and SCL and Tap pin at the carrier's pins,
  with no keys and no keypad, the SENSOR BUS entry reads
  `GPIO 16 / 17 SOLDERED`, and 0x40 reads fitted with its three channels on
  the rails, with no keys ([The current monitor](#the-current-monitor)).
- SUPPLY's PD mini settings shows PD mini TX and RX at the carrier's pins, with no
  keys and no keypad.
- A LAYOUT tile opens LAYOUT: J2, then J1, positions 1 to 4 left to
  right as the bottom wall shows them, with each position's name, GPIO,
  net on its + and the protocol bound on it, the other connectors, the
  choice CARRIER, V1 or V2, and
  the bottom wall drawn to scale at 5.6px/mm
  ([Screens: Layout](Screens-setup.md#layout)).
- The screens that set or pick a soldered pin draw the case's ports
  beside it: OUTPUTS the pair J2 and J1 with the bottom wall right of
  the grid, the positions of the selected protocol or of the shown PROG
  PORT lit; SERVO's PORT list and the PORT lists of KST and HITEC J1 and
  J2 right of the entries; SUPPLY's PD mini TX and RX rows J6, SENSORS'
  Sensor SDA and SCL rows J5, and the 0x40 rows at a servo rail J2 with
  the rail's two positions framed.

![SETUP on the carrier, LAYOUT the last tile](img/setup-rbmod.png)

![LAYOUT on V2](img/layout-rbmod.png)

![LAYOUT on V1](img/layout-rbmod-v1.png)

## Rev 1 rework

Every V1 board requires three manual changes. The carrier image
assumes that items 1 and 2 are complete; it does not rely on item 3.
V2 implements items 1 and 2 in the board layout and item 3 as D2, a
5.6V zener in SMB package from VCC_PROGPORT_DCDC (M7's output) to GND. D2 is
an onsemi 1SMB5919BT3G
([Surface-mounted parts](BuildCarrier.md#surface-mounted-parts)).

V2 also adds a divider from the +15V net to GPIO 26
(ADC0, unused on the carrier since item 1): 100kΩ top, 10kΩ bottom and
100nF at the pin. It reads 1.36V at 15V, 1.82V at 20V (M6's highest DIP
setting) and 0.45V at 5V, all under the pin's 3.3V. With it the panel can
warn about a low input supply from power-on, also without a PD mini
fitted. V1 has no such divider, and the firmware does not read GPIO 26:
on V1 the warning comes from the PD mini's input reading
([The input supply](#the-input-supply)).

| # | Change | Reason | The firmware relies on it |
| --- | --- | --- | --- |
| 1 | J1 position 4, through R1, moves from GPIO 26 to GPIO 15: the trace is cut under the series resistor R1, and a bodge wire runs from R1 to GPIO 15. Until then nothing that puts 5V on its signal goes into position 4. | GPIO 26 is an ADC pin and not 5V tolerant. A Hitec or KST pull-up puts the servo supply on the programming line. | J1-4 is GPIO 15 on V1. GPIO 26 stays unused. |
| 2 | A pull-down of 2kΩ to 5kΩ from M7's EN (the GPIO 21 net) to GND. | The buck module's EN reads open as on. Without the pull-down the programming ports' 5V is on while the IOmcu is in reset, in BOOTSEL or unpowered. | The programming ports' supply is off whenever GPIO 21 is not driven high. |
| 3 | A 5.6V zener of 2W or 5W from M7's output (VCC_PROGPORT_DCDC) to GND, cathode at the rail, for example SMBJ5339B-TP (5.6V 5W, SMB package). | A braking servo feeds energy back into PROG 5V. M7 cannot sink current and latches off when its output passes about 6.0V for 20us. The zener absorbs the feedback. V2 carries it as D2. | No. The PROG 5V lost error ([PROG 5V missing or lost](#prog-5v-missing-or-lost)) reports a latched M7 with or without the zener. |

Item 3's limits:

- M7's over-voltage threshold is 115% to 125% of the output, 5.75V to
  6.25V on 5.00V. A 5.6V zener of ±5% conducts at 5.32V to 5.88V.
- The clamp voltage rises with the back-fed current by the zener's
  dynamic impedance. Typical datasheet values at the test current are
  about 1Ω for a 5W zener and about 5Ω for a 1W zener. Each 100mA above
  the test current adds about 0.1V on the 5W zener and about 0.5V on the
  1W zener, so the 5W zener's clamp stays lower at higher back-feed. A
  2W zener's value depends on the part; no 2W part is named here.
- Back-feed of several hundred mA is not measured. Whether a larger servo
  still latches M7 with either zener is not measured.

## Licence

This page describes a board. Like everything in `hardware/`, it is licensed
CC BY-NC-SA 4.0 (Creative Commons Attribution-NonCommercial-ShareAlike 4.0
International): non-commercial use, with credit and under the same licence.
Commercial use needs a separate licence from the copyright holder. Terms:
[hardware/LICENSE](../hardware/LICENSE). The `rcbench-iomcu-rbmod` image is
software and MIT licensed, as the rest of rcbench.
