# Servo procedures

<sub>**English** · [Deutsch](Servo-de.md)</sub>

SERVO moves a servo, measures its current and sets servos up.

First time here? [Connect and test a servo](FirstServo.md) shows it with pictures, step by
step.

## Where does the servo go: J1 or J2?

![The closed RCbench from the front. On the left the XT60 output and the USB-C input. On the right the two connectors for servos: first the servo port (J2) to move and test servos with an adjustable voltage, beside it the programming port (J1) to change settings in the servo, always 5V. Both enlarged, the places 1 to 4 from the left](img/first-servo-ports.png)

Seen from the front, J2 is on the left and J1 on the right.

![The servo plug on place 1, beside it the places 2, 3 and 4. Top: signal, orange, yellow or white. Middle: +, red. Bottom: minus, brown or black](img/first-servo-pins.png)

**Servo port (J2):** here you move and test servos. You set the voltage.

**Programming port (J1):** here you change the settings in the servo, for example its
center. It always has 5V.

**Which voltage?** It is in the data sheet or on the servo. Never set more than
it says there.

Go on: [prepare the servo port once](FirstServo.md#set-up), then [plug the
servo in and move it](FirstServo.md#example-move-a-servo).

### Details

- Each port has 4 places for servo plugs, 1 to 4 from left to right. The panel
  calls them J2-1 to J2-4 and J1-1 to J1-4.
- On the older carrier V1 it is the other way round: signal at the bottom, minus on
  top ([V1 or V2](Carrier.md#connectors-j1-and-j2)).
- **Servo port:** 1V to about 14V. All servos on it get the same voltage, and 3A at
  most together. You assign each place once on SETUP > OUTPUTS.
- **Programming port:** only the place you select in PORT works. For programming an
  HV (high-voltage) servo goes here too. The highest current it delivers is not
  measured.
- A servo that takes 5V can also be moved at the programming port, without
  preparation: tap PORT on LIVE and choose the place, for example `J1-1 PROG PORT`.
- With J2-1 assigned, J1-4 cannot be selected (J1-3 on the carrier V1). Take
  another place then.
- Each time the RCbench is switched on, SET V is back at 6.0V. SET A beside it is
  the highest current, 2A from the factory.
- If nothing moves:
  [a servo at the servo port](Problems.md#a-servo-on-j2-of-the-rbmod-carrier-does-not-move),
  [a servo at the programming port](Problems.md#a-servo-on-j1-has-no-power).
- An RCbench wired by hand has no J1 and J2: there you choose the pins on SETUP >
  OUTPUTS, and the programming ports run from the PD mini too.

In PORT you choose the connector on the panel. Beside it you see the pins:

![The PORT list on LIVE: on the left the choice J2 SERVO OUTPUTS and J1-1 to J1-4, beside it the pins of J1 and J2, signal on top](img/servo-port-rbmod.png)

### More than 6.0V

Modern HV servos need 7.4V or 8.4V, for example. The panel asks twice for that:

1. Tap SET V and enter the voltage. The panel shows HV SERVOS ONLY: hold the button
   there for 2s.
2. Plug the servo into the servo port. There is no voltage yet.
3. Tap the red row PD MINI. HV SERVOS ONLY appears once more: hold for 2s, and the
   voltage is on.
4. Hold ARM (switch on) for 2s. Go on as on
   [Connect and test a servo](FirstServo.md#example-move-a-servo).

## What else SERVO does

![The SERVO page with all its tiles](img/servo-hub-rbmod.png)

The plan says what to begin with and where the servo goes each time. The green
frame is for the servo port (J2); the programming port (J1) does not need it:

![The plan of SERVO. Once before, for the servo port (J2): SUPPLY, OPTIONS, PD mini ON, SAVE; then SETUP, OUTPUTS, SERVO PWM, J2-1. After that it goes from the start page to SERVO and there to the pages. To begin with: LIVE, SWEEP. Test and measure: TEST, LIMIT RUN. Set up a servo: PLANE, KST, HITEC. With an extra device: RUDDER, RUDDER AUTO, SERVO NODE. Then the button OPTIONS. Beside each page stands what it is for and where the servo goes](img/menu-plan-servo.png)

| Picture | What you do there |
| --- | --- |
| ![LIVE with the drawn servo, current and voltage](img/servo-first-armed-rbmod.png) | **LIVE**: move a servo by hand from the panel and see its current, voltage and control signal. Connector: servo port. [Connect and test a servo](FirstServo.md) |
| ![SWEEP with its button SWEEP](img/servo-sweep-first-rbmod.png) | **SWEEP**: the servo runs back and forth on its own. It shows whether the servo runs smoothly. Connector: servo port. [Let a servo run on its own](FirstSweep.md) |
| ![TEST with the result PASS](img/servo-test-first-pass-rbmod.png) | **TEST**: measures a servo at several voltages one after the other, for example after a gear change, and says whether it passed. Connector: servo port. [Check a servo automatically](FirstServoTest.md) |
| ![LIMIT RUN with both ends found](img/servo-limrun-first-found-rbmod.png) | **LIMIT RUN**: finds where an installed servo hits a stop. Connector: servo port. [Find where a servo hits a stop](FirstLimitRun.md) |
| ![RUDDER with the deflection in degrees and millimeters](img/servo-rudder-first-armed-rbmod.png) | **RUDDER**: shows how far a control surface deflects, in degrees and in millimeters. Connector: servo port. To measure you need the angle node, see Extras. [Measure how far a control surface moves](FirstRudder.md) |
| ![PLANE with the drawing of a glider and its servos](img/plane-edit.png) | **PLANE**: set all servos of a model one after the other and compare left with right. Connector: programming port, 4 servos at once. You need an SD card in the panel. [Planes](Planes.md) |
| ![KST with a servo at the programming port](img/servo-kst-rbmod.png) | **KST**: read and change the settings stored in a KST or Chaservo servo, for example its center and direction. Connector: programming port. [KST and Chaservo](ServoProgrammer.md) |
| ![HITEC with a servo read out](img/servo-hitec-read.png) | **HITEC**: the same for Hitec servos. Connector: programming port. [Hitec](HitecProgrammer.md) |

### Extras

These need extra devices. Leave them out at the start.

| Picture | What you do there |
| --- | --- |
| ![The screen of the angle node with the deflection](img/rnode-angle.png) | **Angle node**: a small Bluetooth device that you clamp to the control surface. It measures the angle. With the angle node LIVE shows the measured angle too. [The angle node](Nodes-angle.md) |
| ![RUDDER AUTO before its start](img/servo-rudder-auto-rbmod.png) | **RUDDER AUTO**: you enter the deflection you want, and the RCbench sets it in a KST, Chaservo or Hitec servo. Connector: programming port, plus the angle node. [Have the deflection set](#auto-end-points) |
| ![SERVO NODE with the places S1 to S9](img/snode.png) | **SERVO NODE**: an extra device with 9 more places for servos, over Bluetooth. You plug the servos into the node. [The servo node](RemoteServo.md) |
| ![The SERVO LABEL list](img/servo-label-rows.png) | **Labels and scanner**: every servo gets a number. A label printer prints it, a scanner reads it back, and the RCbench files the results under the servo. No tile of its own: OPTIONS on the SERVO page. [Labels](#labelled-servos-filing) |

From here on the page describes each procedure in detail.

## Installed mechanical limit

### Purpose

LIMIT RUN measures a servo as installed. For a KST, Chaservo or supported Hitec
servo on a programming port, it can also reduce the servo's own travel limits.

Endpoints set in a transmitter are estimates. A servo held against a mechanical
stop draws stall current for as long as it is commanded there, and the
installation, not the servo, determines where the stop is. The two ends of a
surface's travel differ; measure both.

### Method

The search steps outward from center in 10µs of pulse width per step (about 0.9° on a servo with 11µs per degree of travel), up to 600µs from center and never past 500 or 2500µs. A last step shorter than 10µs reaches that end, so the end itself is measured. After each step it waits
120ms for the servo to settle and averages the current over 80ms. While the
surface moves freely the current is flat and low. The linkage counts as bound
when the current exceeds 1.8 times the free-running baseline and exceeds it by
at least 0.15A. The search stops at the first such step. It reports the last free pulse
width, backed off by another 25µs toward center, as the endpoint.

The baseline is the mean of the first 3 positions: the center, 10µs and 20µs.
At 10µs and 20µs a current above 1.8 times the lowest one before it, and 0.15A over
it, is a suspicion only. A digital servo can rest at the center with 0.03A and hold
with 0.2 to 0.45A once it moved. The search then measures the mirrored position on
the other side of the center, at most 20µs, and the suspected one again, twice
each, over the center and back; a check takes 1.0 to 2.1s more, and a side can have two:

| Reading | Meaning |
| --- | --- |
| higher on this side every time, by more than 0.35A in the mean | bound |
| as high on the other side, or low once where it was high | the servo's own holding current; the search goes on |
| higher on this side, by 0.35A or less | no stop: a surface loaded to one side reads so; the search goes on |

Not found within 20µs of the center: a rise of 0.35A or less, and a soft stop whose
current rises over several positions, as each raises the baseline; stops on both
sides; a stop the surface is against at the center already. In a simulation a hard
stop with 0.4A or more over the free current is found from 0µs on. A linkage that
gives over 45µs reads as free in 25 to 28% of the searches with a stop at 0 or 5µs and
0.4 to 1.1A at it. A load on one side alone of 0.35A or more within 10µs reads as
bound. No current curves of real servos beside the center are recorded.

An endpoint is never on the other side of the center: with the bind within 30µs it
is the center itself.

On the bench the limit run (`shared/servo/servo_limrun.c`) searches the low
side first, then the high side. Where depends on the target:

| PORT | Read first | Search |
| --- | --- | --- |
| a SERVO PWM pin on OUTPUTS | nothing | PULSE CENTER out to PULSE MIN and PULSE MAX |
| PROG PORT, KST/CHASERVO | a read session of the [programmer](ServoProgrammer.md) | the servo's NEUTRAL out to its own PULSE LOWER and PULSE UPPER, never past them |
| PROG PORT, SEARCH ONLY, a servo that does not answer | the same session, in vain | PULSE CENTER out to PULSE MIN and PULSE MAX |

While the receiver pass-through ([Receivers](Receivers.md#receiver-to-pwm-outputs))
feeds an output, every SERVO mode refuses ARM, for any target, with
`PWMnn is driven by the receiver pass-through. Switch it off first.`: LIVE,
SWEEP, TEST, LIMIT RUN, RUDDER and RUDDER AUTO, in their READY cards and in
the 2s hold ARM + START. Arming is per role and bank-wide, so a PROG port as the
target is refused too: the surface role is armed from RECEIVER while an output is
fed. One gate decides it for all of them
(`servo_arm_refusal()`, which also holds the node-target refusal). An ARM
of SERVO that is asked or held when the receiver starts to feed ends with a
DISARM and the same text in the alert; a bench RECEIVER armed stays armed. The IOmcu also refuses a HOLD on a fed channel.

The distance to that end replaces the 600µs. Current is measured in 50ms windows from the assigned INA3221 channel,
so each position takes 250ms. The servo goes to the center by the ramp below and is held there
for 1000ms, counted from the ramp's last pulse, before each search and before each session: the
movement must finish before the baseline is measured.

#### The ramp of a run's moves

LIMIT RUN and RUDDER AUTO command every move as a ramp: the larger of PULSE
CENTER - PULSE MIN and PULSE MAX - PULSE CENTER in 1.0s, at most 500us in 1.0s
(`shared/servo/servo_ramp.c`), on the bench's outputs and on a servo node's
port, with every angle source. An angle node clipped to the surface weighs
74g; by estimate a full throw in 1.0s or more holds on a 2m model with a
friction of 0.2 at the clip, and a step at the servo's own speed does not.
Neither is measured.

| Rule | Value |
| --- | --- |
| rate | STANDARD PWM, WIDE and HELI CYCLIC 500us in 1.0s, HELI TAIL 760 350us, NARROW 760 100us: a narrow profile turns the servo as far over a shorter pulse range. RUDDER AUTO needs 1000 to 2000us, so its rate is 500us in 1.0s at every MARGIN |
| pulses | one at most every 20ms, 10us further at 500us in 1.0s |
| the first pulse of a move | 10us at once, at every rate, so the servo leaves a stop with it |
| a late frame | the next pulse makes up for 50ms at most, 25us at 500us in 1.0s; the rest is added to the move |
| on a servo node's port | the page tunnel carries one pulse a job (30 to 100ms, computed), so a pulse lies up to 50us from the one before at a job of 40ms |
| the search's positions | one step of 10us each at once, at every rate |
| what counts from the ramp's last pulse | the 1000ms at the center, the 40s of a search, and a RUDDER AUTO measure's still time, settle window and wait |
| the guards | act during a ramp as in every phase; no window of a ramp goes into the free current |
| FOUND, FREE, PASS | the run ends 200ms after the ramp back to PULSE CENTER (phase `TO CENTER`). Nothing is measured on that way: a lost angle source ends nothing. A STOP, STOP RUN, DISARM, a lost link or a supply switched or set anew there switches every output off at once and keeps the result, with no RESTORE offered for it: the card reads `ENDED ON THE WAY BACK`, the report `Note:           ended on the way back to PULSE CENTER - STOP; the result stands`. An error there ends the run as ABORTED |
| STOP, STOP RUN, DISARM, FAIL, every error | the pulse ends where it stands, in the same step, with SAFE asked; nothing of the ramp goes out after |

What no ramp reaches: the servo's own move to PULSE CENTER as an ARM
switches the pulse on. After a session of the programmer the servo stood at
PULSE CENTER before the bench went SAFE and moves only by what it lost
without power. At the ARM of ARM + START, and at the first ARM after a run
that ended by a STOP, a FAIL or an error, it moves from
wherever it stands at its own speed.

Clip an angle node on in this order, for LIMIT RUN and RUDDER AUTO:

1. With the control surface free, hold ARM on LIVE. The servo moves to PULSE
   CENTER at its own speed.
2. Clip the node on once the servo stands there.
3. Open the run's screen. Leaving LIVE switches the bench to SAFE; the servo
   gets no pulse and stays where it is. For RUDDER AUTO take ZERO.
4. Hold ARM + START.

After a STOP, a FAIL or an error take the node off before the next ARM and
start again at step 1.

The automatic test measures the servo's speed and commands steps, also with
ANGLE SOURCE NODE.

Duration: the host test holds a full search against the modelled servo to under
12s. A run on the bench is not measured.

### Running it

![LIMIT RUN on a PROG PORT behind a PD mini, SAFE: PD MINI on, START arms, the hold offered](img/servo-limrun-ready.png)

LIMIT RUN has a screen of its own, on the frame of every SERVO function
screen. The screen is `shared/ui/servo_run/servo_limit_panel.c`, its left card
`shared/ui/servo_run/servo_limit_card.c`, its READY card
`shared/ui/servo_run/servo_limit_ready.c` and `shared/ui/servo_run/servo_ready.c`.

- The left card holds the mode line, the output line, LOW END and HIGH
  END, and the state lines. The mode line reads `SEARCH + PROGRAM, SERVO
  PULSES 1000-2000` or `SEARCH ONLY`. The output line names what the run
  drives and reads: `OUTPUT GPIO 13 PROG PORT 1, CURRENT INA3221 0x41
  CH2`, or `OUTPUT GPIO 2 SERVO PWM, CURRENT INA3221 0x40 CH1` on the
  bench's outputs. The channel is the one watching the tester's target in
  SETUP > SENSORS, the lowest with a shunt on a fitted part; `CURRENT
  INA3221` while none does.
- LOW END and HIGH END, 295 x 96px each: the end the last run found
  first, in us; `FREE` where it found no stop before PULSE MIN or PULSE
  MAX; `-` before the first run.
- The state lines, from y 178 of the card, 24px apart: the run's title and
  its step while it runs, as `LIMIT RUN, 6 OF 8 VALUES` and `CHECK LOW END
  1350us`; else the sequence's step, or the failure of the last sequence,
  or why the hold is refused; why the mode chosen is not offered; the last
  result; the mode's note.
- OPTIONS opens the run's list: MODE (SEARCH ONLY or SEARCH + PROGRAM),
  SERVO (KST/CHASERVO, HITEC D SERIES or HITEC CLASSIC, the programmer the
  run's sessions go to, [Hitec servos](#hitec-servos)), SERVO PULSES (KEEP
  or 1000-2000), CURRENT, the programmer's Wait before PWM, DUT name, Run
  note and User logs. CURRENT is SUPPLY's SET A ([The run's current
  limit](#the-runs-current-limit)). DUT name and Run note are the hub's, User logs SETUP
  > SD CARD's: one setting each, whichever list sets it; the READY card has
  no room for a LOG row. The run programs at 5.0V and has no voltage row
  ([The run's 5.0V](#the-runs-50v)), and no Programming current row: no
  run applies it. With SERVO at HITEC D SERIES, Hitec D
  receive (PULL-UP or PRECHARGE) follows SERVO: the same saved setting as
  on the [HITEC page](HitecProgrammer.md). On the bench's outputs MODE,
  SERVO and SERVO PULSES are locked with `On a PROG PORT only: choose one
  with PORT`. SERVO PULSES is locked while SERVO reads HITEC. MODE starts
  at SEARCH ONLY and SERVO PULSES at KEEP. The list closes when the bench
  leaves SAFE or the start steps begin.
- SERVO is LIMIT RUN's own saved setting (`lim_family`), KST/CHASERVO
  until another is picked. A tap on the READY card's SERVO row or on the
  list's SERVO row opens the three entries; a pick is saved at once.
  RUDDER AUTO keeps its own (`rauto_family`): a pick on one screen leaves
  the other. Opening the KST or HITEC programmer, and the HITEC page's
  SERIES, change neither. A pick is refused while the bench is not SAFE, a
  run or a start sequence runs, or a programmer holds the port.
- The READY card in the output card's place, ten rows of 30px from y 96
  to y 396, 4px over the rail line: PORT, SERVO, METER, ANGLE, RAIL,
  RANGE, PROGRAMMER, the supply, PORT PWM and ARM, each a
  [sign](Screens-bench.md#the-signs-of-a-ready-row), the label and the state. ANGLE names the angle source and refuses nothing: a check
  while the run reads an angle, a dash and `AS5600 OFF` with the source off, a
  triangle and `AS5600 NO READING`, `IMU X+ NO READING` or `NODE X+ NO READING` while a source that is switched on
  gives none: the run then goes [without angles](#a-silent-angle-source). The supply row is PROG 5V on
  the rbmod carrier's programming port, PD MINI where a PD mini feeds the
  servo, SUPPLY otherwise. PROG 5V reads `ON 5.0V` and PD MINI `ON 5.0V 2.00A`,
  the run's 5.0V and SUPPLY's SET A, `ON AT START 2.00A` while the hold switches
  it on; on at another voltage it names that, `ON 7.4V 2.00A`, and the hold
  sets it to 5.0V. SUPPLY reads the
  rail's mean voltage. RAIL and SUPPLY read `NO READING` behind a triangle while
  the INA3221 is silent: what feeds the rail may be live. On the bench's outputs SERVO reads `SEARCH ONLY` in
  grey, PROGRAMMER and PORT PWM `--`.
- A tap on PORT opens the PORT choice; on ANGLE the
  [ANGLE SOURCE list](#angle-source); on RANGE the servo profile, the
  hub's list, with PULSE MIN in view, on a SAFE bench only; on SERVO the
  SERVO choice,
  KST/CHASERVO, HITEC D SERIES and HITEC CLASSIC over the left column,
  on the bench's outputs the band names `SERVO: On a PROG PORT only:
  choose one with PORT`; on a red METER it opens SETUP > SENSORS on the
  INA3221 part whose channel watches the tester's target, else on the
  first part fitted, and the home tag there returns to LIMIT RUN; on a red
  PD MINI with `PD MINI: 5.0V OUTSIDE ITS LIMITS` it opens SUPPLY's
  settings at OUTPUT LIMITS; on a PD MINI without a cross it opens SET A's
  keypad ([The run's current limit](#the-runs-current-limit)). A tap on
  another red or grey row names it in the alert band, `LABEL: reason`.
- HOLD 2s: ARM + START in the footer's middle slot, 328 x 48px, green
  while no row is red. It runs RUDDER AUTO's start sequence: PORT PWM,
  PROG 5V or the PD mini, the read-back in 1000ms, ARM in 500ms, the start
  ([AUTO end points](#auto-end-points)). A failed step names its part, and
  every failure, STOP, link loss and leave ends with every output off and
  the bench SAFE. The hold fades from green to amber and flashes 300ms as
  it fires. While the run runs it reads STOP RUN in red. A row that turns
  red under the finger drops the hold.
- The run starts on the settings as they read when the hold fired.
- After the run's last command the bench switches to SAFE: the footer
  holds no DISARM. What fed the servo goes off
  with the run, however it ended ([What ends a limit run](#what-ends-a-limit-run)),
  and after FOUND, FREE or PASS the card says whether the servo has power
  ([The servo's power after a run](#the-servos-power-after-a-run)).
- While the run runs, the ARM row reads the bench as it is: ARMED with the
  bolt, or SAFE with a check while a session of the programmer holds the
  bench SAFE, as the band does.

![The limit run, programming](img/servo-limrun.png)

The run reads the INA3221 and nothing else. The PD mini's readings and the
panel's model are refused before anything is driven. The text belongs to
one row of the READY card (`test_servo_limrun_ready`), the row is red, the
hold is grey and the first state line names it. On a SAFE bench the texts
the hold resolves itself have an arrow on their row and refuse nothing. A
red row shows the line's tag where the line is longer than the row's 20
cells; the alert band and a tap on the row name the whole line
([AUTO end points](#auto-end-points)).

| Row | Line | Tag | Condition |
| --- | --- | --- | --- |
| PROG 5V | `PROG 5V OFF: START SWITCHES IT ON` | `PROG 5V OFF` | SAFE on the rbmod carrier with PORT on a programming port and PROG 5V off. Named before `ARM FIRST`: the port's pulse needs the PROG 5V and comes on only while SAFE ([Carrier](Carrier.md#the-programming-port)). An arrow: the hold switches it on |
| ARM | `ARM FIRST` | the line | the bench is SAFE. An arrow: `START ARMS`; a dash and `--` while another reason refuses the hold |
| ARM | `REPORT STILL BEING WRITTEN` | `WRITING REPORT` | an automatic test or a limit run is under way, or its report is still going to the card |
| PORT | `NO SERVO PWM PIN`, `PINS NOT READ` | the line | PORT on the bench's outputs with no output bound as SERVO PWM, or the binding not read yet: the PORT button's own words. Named before the meter: on the rbmod carrier a channel watches a rail, and the outputs are on a rail only once one is bound ([Carrier: The current monitor](Carrier.md#the-current-monitor)) |
| PORT | `J1-4 SHARES PWM SLICE 0 WITH J2-1 (GPIO 1)` | `PWM SLICE IN USE` | PORT on J1-4 of the rbmod carrier while J2-1 carries a PWM output: the IOmcu takes no SERVO PWM on that port. ARM on LIVE is refused with the same line |
| PORT | `PROG PORT 1 HAS NO PIN: SET ONE ON OUTPUTS`, `PROG PORT 1 IS NOT SET TO SERVO PWM: SEE OUTPUTS`, `PROG PORT 1 TAKES NO SERVO PWM: CHOOSE ANOTHER PORT` | `PORT WITHOUT A PIN`, `NOT ON SERVO PWM`, `REFUSED BY IOMCU` | the port as the IOmcu's PROG page reads: no pin or another function on a board wired by hand; on the carrier a SERVO PWM the IOmcu did not take. Not while a change of the port waits for its answer |
| METER | `NO SERVO CURRENT METER: SET UP THE INA3221 ON SENSORS` | `NOT SET UP` | no channel of a fitted INA3221 watches the tester's target in SETUP > SENSORS, CH2 or CH3 watches it on an IOmcu older than 4.25, an IOmcu older than protocol 4.11, or a SENSE page that does not hold the set-up |
| METER | `INA3221 OFFLINE` | the line | no link, the part not answering, or its reset count moved |
| METER | `NO READING FROM THE INA3221 YET: WAIT A MOMENT` | `NO WINDOWS YET` | the INA3221 is not the servo rail's meter yet: its set-up held for less than 1000ms, or no window with current in the last 200ms |
| METER | `THE INA3221 IS BEING SET FOR THIS PORT, 3s AT MOST` | `BEING SET` | the target changed to another INA3221 channel less than 3s ago (500ms rest before the set-up is written, 2500ms for the part to answer), and the set-up is not held, the part does not answer or no window is there yet. After the 3s the row reads one of the lines above |
| RAIL | `SERVO SUPPLY BELOW 3.0V OR NOT READ: SWITCH IT ON` | `BELOW 3.0V` | the last INA3221 window holds no rail voltage, or its mean is under 3.0V (`SERVO_LIMRUN_RAIL_MIN_MV`). An output that is off reads 0V, and a search there would find two free ends on a servo that never moved. 3.0V lies under the 4.8V servos are commonly specified from, so a single lithium cell's rail still starts; the voltage a given servo stops moving at is not measured. An arrow while SAFE where the hold's supply feeds the rail: the PROG 5V on the carrier's port, a PD mini whose output is off. An arrow in READ-BACK too, while the supply the steps switched on raises the rail |
| PROGRAMMER | `SERVO PROGRAMMING HOLDS THE PORT: LEAVE IT FIRST` | `SERVO PROGRAMMING` | PORT on PROG PORT and a programmer session holds the port. Named before PORT PWM: the session is why no pulse runs, whatever PORT PWM says |
| PORT PWM | `PORT PWM OFF: DISARM, SWITCH IT ON IN OUTPUTS` | `PORT PWM OFF: DISARM` | PORT on PROG PORT with PORT PWM off, the bench ARMED |
| PORT PWM | `PORT PWM OFF: SWITCH IT ON IN OUTPUTS` | `PORT PWM OFF` | the same while SAFE. An arrow: the hold switches it on and saves it |
| PORT PWM | `PORT PWM ON, WAITING FOR SAFE: DISARM, THEN ARM` | `WAITING FOR SAFE` | PORT on PROG PORT with PORT PWM on, no programmer holding the port, and its pulse still off. A pulse comes on only while SAFE, and the rbmod carrier's panel asks for it only with the PROG 5V on. An arrow while SAFE: the read-back waits for it |
| RANGE | `SET PULSE CENTER BETWEEN PULSE MIN AND PULSE MAX` | `CENTER OUT OF RANGE` | PULSE CENTER is not between PULSE MIN and PULSE MAX |
| PD MINI | `PD MINI: 5.0V OUTSIDE ITS LIMITS` | `5.0V OUTSIDE LIMITS` | a PD mini feeds the servo and SUPPLY's permitted set-point range, narrowed by its OUTPUT LIMITS, leaves out 5.0V. A tap on the row opens SUPPLY's settings at OUTPUT LIMITS |

### Programming the servo's travel limits

SEARCH + PROGRAM is offered for a servo on the programming port: PORT on
PROG PORT, the port in PWM, and a supply for the run's 5.0V. On boards
where a PD mini feeds the port, its output must be on, or switched on by
the hold on a rail under 3.0V, and START sets it to 5.0V. Without a PD
mini, the servo rail's mean voltage in the INA3221's last window must be
4.8V or more. On the rbmod carrier, PROG 5V
must also be on; a PD mini on the other servo outputs does not feed the
programming port. On the bench's outputs the run searches only: MODE is
locked in the run's list, and the READY card's SERVO row reads SEARCH ONLY.
On PROG PORT every run starts with a read session, so the other conditions
stop SEARCH ONLY as well: the hold stays grey, the condition's row is red
and the first state line names it.

| Row | Line | Tag | Condition |
| --- | --- | --- | --- |
| PROGRAMMER | `A PROGRAMMER HOLDS THE PORT: TAP LEAVE THERE FIRST` | `NOT IN PWM MODE` | the programmer holds the port, or the port is not ready for a run |
| PD MINI | `PROGRAMMING: PD MINI OUTPUT OFF` | `PD MINI OUTPUT OFF` | a PD mini answers with its output off on a rail fed from elsewhere: the read session would switch it on beside the supply that feeds the rail. On a rail under 3.0V it shows an arrow while SAFE, and the hold switches the PD mini on |
| RAIL | `TOO LITTLE TO PROGRAM: SET THE SERVO SUPPLY TO 4.8V+` | `BELOW 4.8V` | no PD mini answers, and the servo rail in the INA3221's last window is under 4.8V or not read |

A KST or Chaservo servo applies written values after a power cycle
([the power cycle](ServoProgrammer.md#the-power-cycle)). The run can
provide this through a PD mini or the carrier's programming-port 5V.
Without either, SEARCH + PROGRAM and SERVO PULSES at 1000-2000 are
unavailable. A tap on either shows
`NO PD MINI TO SWITCH THE SERVO: SET ONE UP ON SUPPLY`.
When one was chosen before, the left card says
`ONLY THE SEARCH RUNS: PROGRAMMING NEEDS A PD MINI`,
START stays enabled, and the run only reads the servo and searches. Hitec D-series servos use their own restart
after writing and do not require a switched supply for this step, as
described below.

![No PD mini: the run writes nothing](img/servo-limrun-nopd.png)

With a PD mini supplying the port, each CONNECT switches its output off
for 1s and back on; LEAVE after a write does the same. On the carrier,
the programming ports' fixed 5V supplies these cycles. The search after
the write therefore checks the servo with the new values in effect.

#### The run's 5.0V

LIMIT RUN and RUDDER AUTO program at 5.0V (`SERVO_LIMRUN_SUPPLY_MV`,
`shared/ui/servo_run/servo_run_supply.c`).

- Every programmer session of a run asks 5000mV, KST/Chaservo and Hitec
  alike, with or without a PD mini. The KST and HITEC pages' Programming
  voltage (`SET_SERVO_PROG_V`) never reaches a run, whatever it holds or
  the KST page loaded at its entry. The pages keep using it, and the run's
  end gives their programmer the setting's voltage back.
- The session's current limit is SUPPLY's SET A where a PD mini feeds the
  servo ([The run's current limit](#the-runs-current-limit)).
- With a PD mini feeding the servo, START sets SUPPLY's set point to 5.0V
  before the steps begin, SET A kept. An output already on is lowered or
  raised to 5.0V while on. The PD mini's set point stays at 5.0V after the
  run, after an end, an abort or an error alike; its output is off.
- The read-back step waits for the PD mini's reading to hold 5.0V with its
  output on. A PD mini that does not answer with 5.0V fails it at 1000ms:
  `PD MINI FAILED: NO ANSWER IN 1000ms. CHECK THE CAN CABLE, HOLD AGAIN`, the run does not start, and
  every output goes off.
- The PD mini reads its output ON before the output has risen: on a D485HW
  the INA3221 read the rail at 0.10V, 2.48V and 4.99V in frames 100ms
  apart after it. The read-back gives the rail the same 1000ms to read
  3.0V. A rail still under 3.0V at 1000ms fails the step: `PD MINI FAILED: SERVO SUPPLY BELOW 3.0V OR NOT READ: SWITCH IT ON`, and every output goes off.
- A permitted set-point range that leaves out 5.0V (SUPPLY's, narrowed by
  its OUTPUT LIMITS) refuses the hold: PD MINI is red with `PD MINI: 5.0V
  OUTSIDE ITS LIMITS`, and a tap on the row opens SUPPLY's settings at
  OUTPUT LIMITS. With the PD mini's output on, SUPPLY opens on its live
  view and its alert band says why the list stays closed, as for TEST's
  caps button. Where SUPPLY takes no set point at
  START, the first state line reads `THE PD MINI DID NOT TAKE 5.0V: CHECK ITS WIRES` and no
  step is taken.
- The carrier's PROG 5V is a fixed 5V and has no set point.

#### The run's current limit

A LIMIT RUN or RUDDER AUTO run, and every step of the automatic test, runs
at SUPPLY's SET A where a PD mini feeds the servo
(`shared/ui/servo_run/servo_run_supply.c`).

- The READY card's PD MINI row shows it after the voltage: `ON 5.0V 2.00A` on
  LIMIT RUN and RUDDER AUTO, `ON 2.00A` on TEST, `ON AT START 2.00A`
  while the hold or the steps switch the output on. The state stays within
  its 20 cells in English and German, three digits of mA included
  (`EIN BEI START 2.125A`).
- LIMIT RUN's and RUDDER AUTO's OPTIONS lists hold it as CURRENT,
  `SET A 2.00A`.
- A tap on the row, unless it is red, or on CURRENT opens SUPPLY's keypad
  over the left column: CURRENT LIMIT in A, two decimals, within SUPPLY's
  caps narrowed by its OUTPUT LIMITS. OK sets SET A and keeps SET V. A
  value outside the range keeps the keypad open and names the range.
- With the output on and SUPPLY's Confirm keypad on (the
  default), SUPPLY's question comes first: `OUTPUT IS ON`, the change as
  `2.00 -> 1.50A`, APPLY or CANCEL. An output that goes off under the
  question takes it away unanswered, as on SUPPLY.
- The row takes no tap while a run or its start steps are under way, as
  TEST's other rows take none then; TEST's PD MINI row shows the limit the
  run started with. A programming port that holds the supply refuses the
  keypad with `Servo programming holds the supply: tap LEAVE there first.`, SUPPLY's own refusal.

Without a PD mini feeding the servo, the external supply's own limit or the
rbmod carrier's M7 limits the current. A run's session still asks the
programmers' Programming current (`SET_SERVO_PROG_I`), and the IOmcu
stores it and applies nothing: it switches no supply it does not hold
(`shared/outputs/kst_port.c`), and the carrier's PROG 5V takes no current
limit (`firmware/iomcu/src/iomcu_kst.c`). CURRENT then reads `--`, locked
with `No PD mini feeds the servo: set the limit at its supply`, and the supply
row shows no current. The KST and HITEC pages set Programming current for
their own sessions.

#### The read first

Every run on PROG PORT, SEARCH ONLY as well, starts with a read session.
The servo is held at PULSE CENTER, the run switches the bench to SAFE,
CONNECT reads every register, LEAVE gives the port back, and the run
switches the bench to ARMED. Nothing is driven before that.

- SEARCH ONLY with SERVO PULSES at KEEP needs no answer. Where no servo
  answers the first CONNECT, an analog servo for one, LEAVE gives the port
  back, the bench is ARMED again, and the search goes from PULSE CENTER out
  to PULSE MIN and PULSE MAX, as on a SERVO PWM pin. The card says `SERVO
  VALUES NOT READ: SEARCHED 1000 TO 2000us`, the report `Servo values not
  read: no servo answered.`, and the `info` cell on the first row of the CSV
  `values=not read`. Both ends free with every 50ms mean of the current under 20mA ends
  the run as FAIL, `no servo's current seen`: the port may be empty. On the
  carrier the meter reads every servo on J1, so another one plugged in can
  hide an empty port.
- A read that fails otherwise ends the run before any search: FAIL, `no KST
  or Chaservo servo read`, where SEARCH + PROGRAM or SERVO PULSES at
  1000-2000 finds no servo that answers, or the servo read holds values the
  hard rules do not take; ABORTED, `programming port session failed`, where
  the first CONNECT fails for another reason or its read does not complete.
  Any later CONNECT, a LEAVE or a step that does not complete ends the run
  as ABORTED with the same reason.
- The session switches the servo's supply off and on where the bench can,
  and sends the programmer's frames on the signal wire: on KST and Chaservo
  highs of 25us and 51us, 32 read requests at most 23ms apart. What a servo
  without programming makes of them is not measured; it can twitch. The
  current protections run through the session.
- NEUTRAL not between PULSE LOWER and PULSE UPPER ends it as FAIL,
  `NEUTRAL outside LOWER/UPPER`.
- PULSE LOWER to PULSE UPPER not inside the bench's PULSE MIN to PULSE MAX
  ends it as FAIL, `servo pulses outside MIN/MAX`. The bench stays SAFE,
  nothing is driven, the supply goes off after the LEAVE, and the left card
  and the report name both ranges, for example `900-2100 NOT IN
  1000-2000us`.

The range of a KST or Chaservo servo is judged only after the read:
PULSE LOWER and PULSE UPPER are registers of the servo, and the read
session needs the supply on. The READY card cannot refuse such a servo
before the hold, so ARM + START switches PORT PWM, the supply and ARM for
a run that ends at the read. A Hitec servo's range is its model's and is
judged before the hold, on the RANGE row.

A KST servo as delivered holds PULSE LOWER 900.0µs and PULSE UPPER
2100.0µs. The STANDARD PWM type's PULSE MIN and PULSE MAX are 1000µs and
2000µs, so that servo is refused at KEEP. SERVO PULSES at 1000-2000, or a
PWM type with a range that holds 900 to 2100µs, lets it run.

SERVO PULSES at 1000-2000 writes PULSE LOWER 1000.0µs and PULSE UPPER
2000.0µs in the read session, before anything is driven, and reads them
back. NEUTRAL is not written. A servo that holds those values already gets
no write. NEUTRAL outside the new range ends the run as FAIL before
anything is driven, with RESTORE offered. The setting works with SEARCH
ONLY and with SEARCH + PROGRAM; with SEARCH ONLY the pulses are the only write,
and the note in the run's settings says `SEARCH ONLY: SETS PULSE LOWER/UPPER ONLY`.

#### The registers and the model

LEFT ANGLE and RIGHT ANGLE are the servo's own travel limits, one 8-bit
register each, in a unit that is not known. The smallest value the
programmer's hard rules take is 1 on a KST: 0 is refused. A value under 50
is a soft limit; the run's 2s hold is the consent to it.

The run assumes a linear relationship between pulse width and servo travel. PULSE LOWER and PULSE UPPER are the
input pulses at which the servo reaches the full travel that LEFT ANGLE and
RIGHT ANGLE set. Between NEUTRAL and that pulse the travel is linear in the
pulse; past it the servo holds full travel. The share of a side at pulse p
is

```text
f = (p - NEUTRAL) / (P_lim - NEUTRAL)
```

with P_lim PULSE LOWER on the low side and PULSE UPPER on the high side, as
the servo holds them when the search runs. The unit of LEFT ANGLE and RIGHT
ANGLE is not known, and the linear relation is an assumption, not a
measurement. A bound side whose last free pulse is not past NEUTRAL ends
the run as FAIL, `free end not past NEUTRAL`, before any write.

An end from 40% of its side's travel on is written. The travel is the one the
servo's pulses give, NEUTRAL to P_lim: with 600µs that is 240µs. Below it the panel
asks each time whether to write it, for a jam or a turned horn measures the same as
a stop. The 40% are chosen, not measured (`SERVO_LIMRUN_ASK_PCT`).

![An end at 11% of the travel](img/servo-limrun-ask.png)
![Both ends](img/servo-limrun-ask-two.png)

The question comes once both sides are searched, before an end is written. The pulses of
SERVO PULSES at 1000-2000 are in the servo by then, written by the session that read it. The bench
is SAFE without a pulse. The PD mini's output, or the PROG 5V on the rbmod
carrier's port, goes off.

| On the page | What it does |
| --- | --- |
| `LOW END 1445us: 16 of 150, 11%` | the end, the value it would be, the value read, the share of the travel. LEFT or RIGHT stands there once a run has found which one limits the side |
| HOLD 2s: WRITE IT | this end is written |
| DO NOT WRITE, a tap | this end stays as it is |
| HOLD 2s: GO ON | with every end answered, the last one by the tap, and another end still to be written: the run goes on |

The supply comes on by the session after a 2s hold and by nothing else. With nothing to write
the run ends at once. GO ON waits 60s after the last answer
(`SERVO_ASK_GO_MS`). After 300s without an answer (`SERVO_ASK_END_MS`), at a STOP, a
lost link, a screen left and at every error it ends, and no end is written.

An end that was left keeps its value: its register is not written, not for a trial either. The other
one is written only where a run that failed before has found which value limits which side. Its own
value alone is written then and checked. Not found, nothing is written with one end left, and the run ends at the last answer. The
page says so before: `The panel does not know yet which value limits which side. With one end left,
nothing is written.` The way out is to fix horn or linkage and to run again.
With an end left the
run ends as FAIL, `end left as it was, as chosen`: the first line of the card
says `LOW END NOT WRITTEN, 11%: YOUR CHOICE`.

![The card after both ends were left](img/servo-limrun-ask-left.png)

The search after the first value can find an end below 40% that was above it before. The
same page then says `A trial value is in the servo.` DO NOT WRITE ends the run there. The trial
value and the values written for the other side stay in the servo, and
RESTORE is offered. An end allowed once is not asked about again.

![After the first value](img/servo-limrun-ask-again.png)

Do not change the servo while the page stands. The session after it compares the values read before,
and the serial number where the servo tells one, and ends the run at a difference before it writes.

After a run with SEARCH+PROG that ended early, FAIL or ABORTED, card and report say what LEFT and
RIGHT hold against before, `LEFT 150>81  RIGHT 150>150`: as last read, or as last sent where the
run ended with a write on its way. Unchanged, the card says `LEFT 150  RIGHT 150, AS BEFORE THE RUN`.

The supply stays on through the question on a servo node port, whose rail the panel's
sessions do not switch, on a Hitec D series servo, whose session switches no supply
on, and where the servo is fed from elsewhere. The page says so.

A servo node takes the run's first pulse after its own card is held. That hold counts until the
node has been SAFE for 30s. When the question lasts longer, the node opens its card once more
before the next pulse, after the value is written: `CONFIRM ON THE NODE: HOLD 2s ON ITS SCREEN`.
Not held within 10s, the run ends with every output off, the value written, and RESTORE is offered.

In a PLANE batch on a node that takes the panel's 2s hold the node opens no second card. The
hold counts as long as the question stands, up to 300s and 60s for GO ON. The node ends it at a
STOP, with APP MODE switched off, or 30s after the last message of the run. It then switches its
rail and ports off, and the run ends without the value asked about: `supply output went off`, or `STOP`
after a STOP.

The 40% are relative to the travel stored in the servo, LEFT ANGLE and RIGHT ANGLE
as they are read, not to the travel of the servo type. After a run that failed with
a value written they are relative to the values before that run, until a run passes
or the values are back ([The values before a failed run](#the-values-before-a-failed-run)). A new run without RESTORE is not blocked
and asks again instead of lowering the ends step by step. Until a write has shown which
value limits which side, the smaller of the two counts for both: after a cut run that left 93
of 150 in LEFT, an end at 57% of the pulses reads 35% and is asked about.

#### Two writes a bound side

v0 is the value the side's register holds at the read.

1. The overset: `v1 = ceil(v0 x fb x 1.03)`, fb the share at the first
   search's first bound pulse, at most v0 and at least the smallest value.
   The first bound pulse lies at or past the stop, so at v1 the stop stays
   reachable and moves close to the pulse limit. The side is searched
   again. Free there, the run ends as FAIL, `no stop after the overset
   write`, with no second write and RESTORE offered.
2. The final value: `v2 = floor(v1 x f1)`, f1 the share at the overset
   search's last free pulse, at least the smallest value. No margin is
   added: the last free pulse lies one 10µs step short of the bound one.
   An overset search that binds far inside the pulse limit still gives v2
   this way; no further overset follows.

Worked, on the host's modelled servo: NEUTRAL 1500.2µs, PULSE LOWER
900.0µs, v0 150, the stop at 1000µs. The first search is free at 1000µs
and bound at 990µs: fb = 510.2 / 600.2 = 0.850, v1 = ceil(150 x 0.850 x
1.03) = 132. At 132 the search is free out to 930µs: f1 = 570.2 / 600.2 =
0.950, v2 = floor(132 x 0.950) = 125. At 125 the full travel ends at
1000.2µs.

The overset is left out where v1 would not lie below v0, or where the model
moves the stop less than 20µs: d0 x (v0 - v1) / v1 under 20µs, d0 the
first search's last free pulse's distance from NEUTRAL. A search could not
tell that move from none. The first search then counts as the overset's,
and `v2 = floor(v0 x f0)`, f0 the share at its last free pulse: one write
for that side.

#### Which register limits which side

The protocol notes do not say which pulse side each register limits, nor
how REVERSION changes that. The run finds it on the first bound side's
first write: that value goes to LEFT ANGLE alone (RIGHT ANGLE where LEFT
ANGLE holds the smallest value already), and the side is searched. The end
moved when it is free or its endpoint lies 20µs further out. An end
within 20µs of where it was sends LEFT ANGLE back to its value and the
value, worked out again from RIGHT ANGLE's v0, to RIGHT ANGLE; moved then,
RIGHT ANGLE limits that side. An end that stays with both registers tried
ends the run as FAIL, `LEFT/RIGHT ANGLE side not found`. An end that moved
inward by 20µs or more ends it as FAIL too. An end that binds with its
register at the smallest value ends it as FAIL, `binds at the smallest
angle`. A register whose side never bound keeps its value.

Last, both ends are searched again: PASS when both are free, FAIL `an end
binds after programming` when either binds. No further write follows a
FAIL; RESTORE gives the values before the run back.

#### Sessions

The run writes in sessions of the [programmer](ServoProgrammer.md):

1. The servo goes back to PULSE CENTER by [the ramp](#the-ramp-of-a-runs-moves) and is held there for 1000ms.
2. The run switches the bench to SAFE.
3. CONNECT takes the port and reads every register.
4. The write: the write gate open, the run's fields, the gate shut
   again. The write is the programmer's ordinary write with every limit
   check, and reads the values back.
5. LEAVE gives the port back to PWM.
6. The run switches the bench to ARMED and searches the side the write
   was for.

The read session writes nothing but the pulses of SERVO PULSES. A LEAVE
this link or supply does not complete ends the run before any value
changes. The first write of the run saves the servo's values to a backup
file on the card, as the programmer's first write does; the later sessions
save none. Each later session reads the servo again. Another type,
REVERSION switched, another range of values the hard rules take, other
pulses, or LEFT ANGLE and RIGHT ANGLE other than the run last wrote end the
run as ABORTED, `servo holds other values`, before it writes again.

| Constant | Value | Purpose |
| --- | ---: | --- |
| `SERVO_LIMRUN_WRITES_MAX` | 8 | register values a run writes at most: PULSE LOWER and PULSE UPPER (2), the overset and the final value on each side (4), and LEFT ANGLE's first write with its value back when RIGHT ANGLE limits that side (2). A session whose values would pass it is not sent: FAIL `write cap of 8 values reached` |
| `SERVO_LIMRUN_OVERSET_PCT` | 3% | the overset above the share at the first bound pulse |
| `SERVO_LIMRUN_STD_LOWER_DUS`, `SERVO_LIMRUN_STD_UPPER_DUS` | 1000.0µs, 2000.0µs | what SERVO PULSES at 1000-2000 writes |
| `SERVO_LIMRUN_MOVED_US` | 20µs | an end that moved, or stayed; the smallest stop move an overset is written for |
| `SERVO_LIMRUN_RETURN_MS` | 1000ms | at the center before each search and before each SAFE, from the ramp's last pulse |

Writes: no step of the protocol is known to make a value permanent, and no
write that changes RAM only is known. Every write is the register write the
programmer reads back. Whether a KST servo keeps the value in EEPROM
(electrically erasable programmable read-only memory) at every write, and
how many writes that memory takes, is not known; the cap keeps a run to 8
values. A run with both ends bound and SERVO PULSES at 1000-2000 on the
host's modelled servo wrote 6 values in 4 writes and 4 sessions, 90.5s,
with REVERSION OFF, and 8 values in 5 writes and 5 sessions, 103.1s, with
REVERSION ON.

The ends found are not applied to the bench's own PULSE MIN and PULSE MAX.

### Hitec servos

With SERVO at HITEC D SERIES or HITEC CLASSIC, not KST/CHASERVO, the
run's sessions go to the [Hitec programmer](HitecProgrammer.md#runs) in
that series, whatever
the HITEC page's SERIES row holds. The search, the overset, the mapping
and the check are the ones above.

![The LIMIT RUN settings, SERVO at HITEC D SERIES](img/servo-limrun-hitec.png)

![LIMIT RUN's SERVO choice over the left column](img/servo-limrun-family.png)

What differs:

| | D SERIES | CLASSIC |
| --- | --- | --- |
| LEFT, RIGHT | LEFT END (0xB2), RIGHT END (0xB0) | LEFT END and RIGHT END: cell 0x14 and cell 0x13 on a CW servo, swapped on a CCW one |
| Unit | counts from NEUTRAL 0xC2: 0xC2 - 0xB2 and 0xB0 - 0xC2; 74.5 a degree on a standard servo | the raw cell, 0 to 255, unit not known |
| Range a write takes | 1 count to the smaller of 0xC2 - 1 and 16383 - 0xC2 | 0 to 255 |
| Pulses: NEUTRAL, full travel | 1500.0us; 850.0us and 2150.0us: the target model of `hitec_live.h`, t = (us - 750) x 4, targets 400 and 5600 | 1500.0us; 900.0us and 2100.0us, Hitec's PWM range |
| A write | the registers 20ms apart, the save (0x70), 100ms, the restart (0x46), 1000ms, the read-back | each cell with its balance in 0x1C, the read-back of 0x00 to 0x23 |
| Supply | as it is: the D series acts on a write after its own restart | a PD mini, or PROG 5V on the rbmod carrier, for every session, the read included: the entry and the LEAVE switch the supply off and on |

- A Hitec servo has no pulse registers. The run takes the pulses of the
  table, which are not measured, and searches out to them: PULSE MIN and
  PULSE MAX must hold them, or HOLD 2s: ARM + START stays grey and RANGE
  red with
  `HITEC: SET PULSE MIN/MAX TO COVER 850-2150us` (CLASSIC: `900-2100us`),
  on the row `NEEDS 850-2150us`.
  TYPE WIDE, 800 to 2200us, holds both. SERVO PULSES is not shown.
- CLASSIC without a PD mini or PROG 5V keeps the hold grey and the supply
  row red with
  `Classic servos need a PD mini, as the bench must switch their supply: set one up on SUPPLY.`, on the
  row `NEEDS A PD MINI`.
- The 2s hold of ARM + START is the consent CHECK THIS CHANGE asks for:
  the run's writes show no page, and each opens the write gate for itself
  and shuts it at its end. A value outside the range is refused, not
  clamped.
- A first CONNECT with no servo answering ends SEARCH + PROGRAM as FAIL with
  `no Hitec servo read`; SEARCH ONLY goes on without the servo's values
  ([The read first](#the-read-first)). A servo whose end points do not edit
  ends every run as that.
- The backup file HITEC001 to HITEC999 is saved before the run's first
  write. After a FAIL that wrote, RESTORE on the HITEC page brings both end points
  back. The left card names the record, `BEFORE: HITEC001`, or without a file its two
  values, `BEFORE: 3351/13003`.
- The report names the registers, `LEFT END (0xB2): 4841 before, 2341
  after`, the servo as `Hitec D SERIES, DIRECTION CW`, and the pulses as
  the pulse model.

On the host's modelled D485HW, both ends bound, a run wrote 4 values in 3
writes and 4 sessions, 114.5s. Which horn position a D series end point
gives on a CCW servo, which classic cell limits which side, the classic
cell's unit, and whether either series' travel is linear in the pulse are
not measured; the mapping step finds the register of each side as it does
on a KST servo, and a FAIL with `LEFT/RIGHT ANGLE side not found` (the
KST words, for LEFT END and RIGHT END too) or `an end binds after
programming` ends a run whose servo does not follow the model.

### Protections

| Protection | Value | Effect |
| --- | ---: | --- |
| Current ceiling | 3.0A | abort, checked at every 1ms sample of a window |
| The INA3221 at the end of its range | a clipped sample | abort |
| Stall timeout | window means above 1.0A for 400ms | abort |
| No window | 200ms, 4 windows of 50ms | abort; `SERVO_TEST_WIN_STALE_MS`, the automatic test's figure. A window without a current reading does not count as a window. The windows feed the three protections above, so a gap in them gets no allowance |
| The AS5600, with AS5600 in use from the start | not answering for more than 300ms, or again less than 10s after the start of the time before | abort as an error, `AS5600 not answering` or `AS5600 dropped out twice in 10s`, with ANGLE SOURCE IMU `IMU not answering` or `IMU dropped out twice in 10s`, with ANGLE SOURCE NODE `NODE not answering` or `NODE dropped out twice in 10s`; a shorter, rarer gap is ridden through and no angle is taken in it, as in the automatic test ([The output encoder](#the-output-encoder)). The report has the line `AS5600 gaps: N, longest Mms. ...` when N is more than 0 |
| One search | 40s | abort: 1000µs of travel is 100 positions of 250ms, 25s |
| One programmer step | 150s | abort: CONNECT with its read, a write or LEAVE |
| The bench switching | 3s | abort when SAFE or ARMED is not in place 3s after the run asked |
| The supply | set points and output, on or off, as at its first reading, answering or not, in every phase but the programmer's sessions (CONNECT to LEAVE), which own the supply; an output off at the start and switched on, or a supply that did not answer at the start and answers later, its output on or off, ends the run as `supply or rail voltage changed`, so no second supply is switched on beside a rail fed from elsewhere; a CONNECT is not sent while a PD mini answers that the run did not start with, or one whose output is off: the run ends as a reading outside a session ends it, `supply or rail voltage changed` for a PD mini the run did not start with and `supply output went off` for its own; during a search also the rail within 1.0V of the first window | abort |
| The rail voltage in a search's window | present in every window of a search, its mean at 3.0V or more (`SERVO_LIMRUN_RAIL_MIN_MV`), the first window included | abort before the window moves the search: `no rail voltage in a window` without a reading, `supply or rail voltage changed` under 3.0V; the 1.0V band's reference is the run's first window, which holds the rail |
| Step size | 10µs | limits the change in commanded pulse width per step; how firmly the horn reaches a stop depends on the installation |

These hold in every phase. The search and the protections read the
current's magnitude: a shunt fitted the other way round reads a bound servo
as a more negative current, and the run finds it as it does with the shunt
the right way round. A reading of -32768mA counts as 32768mA, past the
3.0A ceiling. The run follows the arming rules of the SERVO
screen and the programming port: its ARM is refused while the port is
held, a STOP latch or lost touch events keep the bench SAFE, and an ARM
that does not land ends the run.

The synchroniser is `test/host/servo_sync.c`, run in the host suite against
a modelled servo (`test/host/servo_sim.c`); no firmware image has it.

### What ends a limit run

STOP, STOP RUN in LIMIT RUN's footer, a switch to SAFE by the
operator, link loss, leaving the screen, the operator taking the servo, a
change to the servo's settings, lost touch events, the INA3221 ceasing to be the
meter, and a supply that stops answering, trips, switches off or has its set
points changed: the reasons of the automatic test, in
[What ends a run](#what-ends-a-run). The run's own SAFE and ARM end
nothing. Each ends the run as ABORTED with the output off and the bench
SAFE, which ends the pulse where it stands: the servo makes no move to the
center. On the way back after the last measurement an end that is no error keeps the result
([The ramp of a run's moves](#the-ramp-of-a-runs-moves)). The errors among them are a sample at the 3.0A ceiling, a clipped sample, 1.0A for
400ms, a window without the rail voltage and the errors of the automatic
test, the two of the AS5600 included ([Safety, Errors](Safety.md#errors)).
In a session of the programmer the bench is SAFE already, and an AS5600 gap
that ends the run there asks no SAFE. A run that ends while it waits
for ARMED also asks SAFE: an ARM
it asked that the bench has not taken yet does not arm the bench after the
end. A start of the panel clears the run without a report.

A run that ends as FAIL switches the bench to SAFE and the supply that
feeds the servo off: the PD mini's output, and the PROG 5V on the rbmod
carrier's port. A FAIL in a session of the programmer asks LEAVE first,
and the supply goes off once the port is back. An end as FOUND, FREE or
PASS returns the servo to PULSE CENTER by the ramp, then switches the bench
to SAFE and the supply off.

#### The servo's power after a run

LIMIT RUN after FOUND, FREE or PASS and RUDDER AUTO after PASS switch the
servo's supply off as PLANE does after every run: the PROG 5V on the rbmod
carrier's port, the PD mini's output, or a servo node's port and its rail. The PROG 5V
feeds all four programming ports of the carrier, a node's rail the servos on its other
ports, and a PD mini may feed PASS-THROUGH's servos: they lose their power
with it. The result stays on the page, and one line of it says whether the
servo has power, from the readings (`shared/ui/servo_run/servo_run_power.c`):

| Line | When |
| --- | --- |
| `SERVO POWER IS OFF` | what feeds the servo reads off |
| `SWITCHING SERVO POWER OFF` | a supply the bench switches still reads on, in the first 2000ms after the end |
| `SERVO HAS POWER: SWITCH ITS SUPPLY OFF`, in red behind a bolt | it reads on after that, or at once where the bench does not switch it: a supply from elsewhere, or an output switched on again |
| `SERVO POWER NOT READ, IT MAY BE ON: CHECK SENSORS`, in the warning colour | a reading is missing: no INA3221 window of the servo rail in the last 1000ms, a PROG 5V not read, or a node that sends no frame |

A PD mini and the PROG 5V are off where their output reads off and the
INA3221 reads the rail under 3.0V. At 3.0V or more another supply feeds the
servo, and the line says that it has power. A supply from elsewhere goes by
the INA3221 alone. A servo node goes by its frame: the rail is on by its
switch or at 3.0V or more, and reaches the servo unless the port's own switch
is off.

What needs power next switches it on by its own 2s hold: ARM + START of the
next run, ARM on LIVE, SWEEP and RUDDER, CONNECT on KST and HITEC. On a servo
node LIMIT RUN and RUDDER AUTO do not switch the rail or the port on: switch both on
at SERVO NODE > POWER first.

The values last written stay in the servo. A run that wrote and did not
pass says `BEFORE: KST001` and `RESTORE IN KST` on the left card, on a Hitec servo
`RESTORE IN HITEC`. A write that fails once sent,
with no answer or an answer the programmer does not take, counts as
written: part of it may have landed. So does a write handed to the
programmer and not answered when the run ends, a STOP during its session
included; the `Backup:` line then names the file that session saved
before it. A write the programmer refuses before it is sent counts as
none. RESTORE on the programmer, after
CONNECT and READ ALL, gives the values before the run back as an ordinary write of LEFT
ANGLE, RIGHT ANGLE, PULSE LOWER and PULSE UPPER
([The values before a failed run](#the-values-before-a-failed-run)). A session after
the run is the operator's: its first write saves its own backup file.

![A run stopped after a write](img/servo-limrun-stopped.png)
![RESTORE after a limit run](img/servo-limrun-restore.png)

### The values before a failed run

LIMIT RUN with SEARCH+PROG and RUDDER AUTO keep a record of each run that wrote and did
not pass: the two end registers as the run read them, on a KST or Chaservo servo also
PULSE LOWER and PULSE UPPER, the backup file, the date and the servo's label. The card and
the report of the run name the record by its file, `BEFORE: KST001`, or without a card by its
values, `BEFORE: 150/150 900-2100us`.

**With a label.** Give the servo a [label](#labelled-servos-filing) and scan or pick it before the run.
RESTORE on the KST or HITEC page then offers the values this servo had before its first failed
run, while the servo still holds what the last failed run left in it. A PASS with the label, or
RESTORE, closes that record. Values set by hand since, or the label on another servo: RESTORE offers
no record by itself, the next failed run opens a record of its own, and a person picks from the list.
The older of two records then stays after a PASS, until its RESTORE or DISMISS. A RESTORE that was cut
goes on from the same record: finish it before the next run. A record of another servo, picked by hand,
counts as this servo's from the hold on and is closed once its values are in: for the other servo they are
then only in the run's file.

**Without a label, or with values that do not fit.** The panel cannot tell two servos of one model
apart, so it offers a list and a person picks: RESTORE, `Values before a failed run (4).`. Compare the values and the file with
the report of the run. The page of an entry gives the old and the new values and
writes nothing before the 2s hold. It names the run, and the label of the servo that run was on.

![RESTORE's list without a label](img/servo-limrun-records.png)
![One of them, before the hold](img/servo-limrun-record.png)

| In the list | Meaning |
| --- | --- |
| order | the records of the servo's serial number or label, then a record that alone fits, then the others, then those of another label; in each group the newest first |
| `FITS` | the servo holds the values that this run sent or last saw in it |
| `NO FILE` | the run saved no backup file: no card |
| `AFTER KST001` | the run started from what the failed run KST001 had left. The entry of KST001 stands above it and has the values from before both |
| a label's id | the label of the servo that the run was on |
| DISMISS, 2s hold | removes the entry. The file stays on the card |

A classic Hitec servo tells a serial number, which names the servo as a label does. A PASS closes
every record of the same serial number; with a label it closes the records of the label that
fitted the servo when the run began. A record also closes by its RESTORE, by DISMISS, or as the
oldest when a ninth run fails. Values set by hand, a file loaded under FILES, and a PASS
without a label close nothing. The panel keeps up to 8 records.

A new run is not refused while records are open. LIMIT RUN's 40% count from the values before the
first failed run: the widest among the records that fit the servo and those of its serial number.

The record goes into the panel's memory before each write to the servo. That memory
survives a restart, a reset by the watchdog included, not a power loss. The panel's flash gets a changed record after the run, when the
bench is SAFE and the supplies are off, because a flash write stops STOP and the supply's
trips for tens of milliseconds. A panel that loses its power between the first write
and that moment has no record: the backup file on the card is what remains, and without a
card the values are lost. A flash that does not take the record is reported in the
band, `THE SERVO'S OLD VALUES ARE STILL BEING STORED: WAIT A MOMENT`, and tried again after 10s.

### Results

- An endpoint is reported already backed off by 25µs.
- "No limit found" (`FREE`) means the search measured the end of its
  travel without binding: PULSE MIN or PULSE MAX on a SERVO PWM pin, the
  servo's PULSE LOWER or PULSE UPPER on PROG PORT.
- An endpoint equal to PULSE CENTER (on PROG PORT the servo's NEUTRAL) means that
  the current rose at 10, 20 or 30µs on that side. A stop is one cause, a tight
  linkage or a load on that side another. The card names the current and the pulse,
  `HIGH END: 0.92A AT 1520us, FREE 0.12A`, and `CHECK BY HAND THAT THE LINKAGE MOVES
  FREELY`. Such an end is never written: LIMIT RUN with SEARCH+PROG and RUDDER AUTO
  end as FAIL, `current rises beside the center`. After the first search nothing is
  written yet. The search after the first value is held to the same rule: that value
  stays in the servo, and RESTORE is offered.
- An end under 40% of its side's travel is asked about before it is written
  ([The question](#method)). The report has a line for each end:
  `High end: at 1645us, 19% of the travel, 28 of 150; asked: not written`. The
  CSV's row that found the end has the share and the answer in its last cell.
  With a value of this run in the servo, the card and the report name first what the
  servo holds against before, `LEFT 150>86  RIGHT 150>80`, and `RESTORE IN KST BEFORE A
  NEW RUN` on a KST or Chaservo servo, `RESTORE IN HITEC BEFORE A NEW RUN` on a Hitec one.
  RUDDER AUTO asks nothing here: its values follow the angle measured at TARGET, not
  the end, and an end short of TARGET gets no write.
- A surface against a stop at the center already is not told from a heavy one:
  the center has no reading before it. That side can read `FREE` with a free
  current far above the other side's.
- A limit close to center may be a tight spot in the linkage, such as a binding
  bellcrank or a rubbing pushrod, rather than the end of travel.

| Verdict | Meaning |
| --- | --- |
| FOUND | search only: an end binds; the endpoints are reported |
| FREE | neither end binds; nothing is written |
| PASS | programmed, and both ends free in the last search |
| FAIL | the run ended as planned and an end still binds, or the servo cannot be programmed |
| ABORTED | a protection, the operator, the link, the meter, the supply or the programmer ended it |

The left card's state lines show the verdict, the reason or the values
(`LEFT 150>87  RIGHT 150>95`), RESTORE, both ranges or the output the run
started on, and the report's file name until the next run starts. LOW END
and HIGH END show the ends the run found first.

![A programmed servo](img/servo-limrun-pass.png)
![Search only](img/servo-limrun-found.png)
![The servo's pulses outside PULSE MIN and PULSE MAX](img/servo-limrun-range.png)

The run writes `LIMITnnn.CSV`, one row a position its searches judged, and
the report `LIMITnnn.TXT` under the same number in `USER/LOGS`, the next free
number of that folder, whatever DUT's REPORT says. A run that ends before
its first judged position writes the report alone. With User logs OFF on
SETUP > SD CARD neither file is written
([Setup](Screens-setup.md#sd-card-which-logs-are-written-and-where)). During a
run neither the bench log nor the supply log writes a row; the supply
log's time runs on through the run, as its totals do. From the run's start
until the card has closed the report it counts as an open log run: Wi-Fi and
an update wait for it, as for a run's CSV. A run on the host's modelled servo with
REVERSION OFF and SERVO PULSES at 1000-2000; the stops at 1150µs and
1880µs of horn travel lie at 1208µs and 1817µs of input pulse once
PULSE LOWER and PULSE UPPER are 1000.0µs and 2000.0µs:

```text
RCBENCH SERVO LIMIT REPORT
Result:         PASS
Device:         SERVO
Firmware:       rcbench 0.24.2-rc5
Mode:           search, then LEFT ANGLE and RIGHT ANGLE programmed
Output:         GPIO 13 PROG PORT 1, 50Hz
Pulse range:    center 1500us, 1000-2000us
Searched:       from 1500us out to 1000us and 2000us
Current:        INA3221 0x40 CH1, 50ms windows, shunt 100.0mΩ
Search rule:    10us steps, settle 120ms, mean of 80ms; bound above 1.8 x free and +0.15A
Protections:    a sample at 3.0A, above 1.0A for 400ms, no window for 200ms, 40s a search
Duration:       90.5s
AS5600:         not fitted, no angles

ENDS (the search before programming)
Low end:        bound at 1200us, endpoint 1235us; free 0.120A, bound 0.627A
High end:       bound at 1820us, endpoint 1785us; free 0.120A, bound 0.322A

PROGRAMMING (LEFT ANGLE and RIGHT ANGLE, unit not known)
Servo:          20k_sel 1, REVERSION OFF
Servo pulses:   NEUTRAL 1500.2us, PULSE LOWER 900.0us, PULSE UPPER 2100.0us
Pulse write:    PULSE LOWER 900.0 -> 1000.0us, PULSE UPPER 2100.0 -> 2000.0us
LEFT ANGLE:     150 before, 87 after; limits the low end
                share free 0.580, bound 0.600; overset 93, share 0.940; final 87
RIGHT ANGLE:    150 before, 95 after; limits the high end
                share free 0.620, bound 0.640; overset 99, share 0.960; final 95
Method:         linear in the pulse; overset +3% on the share at the first bound pulse, then the share its search found free
Writes:         values written 6, writes sent 4, cap 8 values; sessions 4
Backup:         KST001, the values before the run

ENDS AFTER PROGRAMMING (both searched again)
Low end:        free to 1000us; free 0.120A
High end:       free to 2000us; free 0.120A

Unit: the units of LEFT ANGLE and RIGHT ANGLE are unknown. Travel is assumed linear with pulse width from NEUTRAL to PULSE LOWER and PULSE UPPER; this has not been measured.
Positions:      judged 265, all in the CSV
Bench: the ends found are not applied to PULSE MIN and PULSE MAX.
```

With the AS5600 fitted, each end has a line with the horn's angle at its
last free position, `AS5600 +38.5° at the last free position`. A run
that wrote and did not pass has a `Restore:` line. A run that sent no
write has no `Backup:` line: the values before the run are held from the
first write on. The `Backup:` line names the file this run's first write
saved, also when that write was sent and lost, never an earlier run's file.
The `Searched:` line
names the search's center and ends; a run that ended before its first
search has none. A run on a SERVO PWM pin, or on a servo that
did not answer, has no `Servo pulses:` line.

`LIMITnnn.CSV` holds one row a position a search judged, in the order
judged: each search from its center outward, the low side first. Cells are
separated by `;` with a decimal point, as in every bench CSV. The file holds
at most 600 rows (`SERVO_LIMRUN_ROWS_MAX`), about 27kB: 6 searches over
1000µs of travel at 10µs steps. A position judged past row 600 is counted,
not written, and the report's `Positions:` line names both figures,
`Positions:      judged 637, in the CSV 600, past its cap 37`. A run that
judged no position has no `Positions:` line.

| Column | Content |
| --- | --- |
| `row` | the row's number from 1 |
| `search` | `1` the first search of a side, `2` a search after a write (the overset's, or the one that finds which register limits the side), `3` the last check |
| `side` | `LOW` (shorter pulses) or `HIGH` |
| `pulse (us)` | the pulse commanded |
| `current (A)` | the mean current over the position's 80ms, to 1mA |
| `voltage (V)` | the rail voltage of the INA3221 window that judged the position, to 10mV |
| `angle (deg)` | the angle source's angle from ENC CENTER, to 0.01°; empty without an angle |
| `state` | `BASE` for each search's first 3 positions, which set the free current, unless one is `BOUND`; `FREE` under the threshold; `BOUND` above it, the search's last row |
| `free (A)` | the search's free current after the position: the mean of its `BASE` rows; on a `BOUND` row among the first 3 the current on the other side of the center |
| `threshold (A)` | the larger of 1.8 x free and free + 0.15A, + 0.35A on a `BOUND` row among the first 3; empty on a `BASE` row |
| `end point (us)` | on a `BOUND` row the endpoint the search reports, 25µs inside the last free position; else empty |
| `info` | on row 1 the run's description: DUT name, Run note, date, firmware, servo type, meter and angle source ([Logs](Screens-bench.md#logs)); on the last row of a run cut short the key `end`; else empty |

The programmed run above, its first rows and its first search's bound row:

```text
row;search;side;pulse (us);current (A);voltage (V);angle (deg);state;free (A);threshold (A);end point (us);info
1;1;LOW;1500;0.120;6.00;;BASE;0.120;;;dut=SERVO&note=greased&date=2026-11-24T10:31&fw=0.24.2-rc5&servo=DIGITAL&meter=INA3221 0x41 CH2
2;1;LOW;1490;0.119;6.00;;BASE;0.120;;;
3;1;LOW;1480;0.120;6.00;;BASE;0.120;;;
4;1;LOW;1470;0.121;6.00;;FREE;0.120;0.270;;
31;1;LOW;1200;0.627;6.00;;BOUND;0.120;0.270;1235;
```

LOGS lists `LIMITnnn.CSV` beside its report, CSV first; DELETE on the CSV
removes the report too ([Logs](Screens-bench.md#logs)). A `LIMITnnn.TXT` of
firmware 0.23.17 and older has no CSV beside it.

The full limit run and its figures above have not been measured on a
real servo. The unit of LEFT ANGLE and RIGHT ANGLE, their mapping to pulse
sides on a real KST or Chaservo servo, movement while a limit is written,
session duration on hardware and the delay from LEAVE to a working ARM
remain unknown. The programmer's observations on one Chaservo include
values surviving one power cycle; persistence across KST servos and
repeated cycles has not been measured.

## Synchronising two servos on one surface

### Purpose

Two servos on one surface (dual ailerons, split elevator) work against each
other whenever their travel or their center disagree, and draw extra current
continuously. The surface shows no visible sign.

### Method

The two stop working against each other at the point of minimum total current.
The search holds servo A and sweeps a correction on servo B, at center and at
±300µs deflection:

- a difference at center is an offset error (trim);
- a difference at an end is a travel error for that end.

Each stage runs 3 scans of 7 points. The first scan covers ±40µs around the
stage's start point: 0µs for the center stage, the ±300µs deflection for the
end stages. Each later scan is centered on the best point of the scan before and
covers ±13µs, then ±4µs. Each point waits 120ms plus the travel time at an assumed
0.8µs/ms, then averages the current over 100ms. A minimum is accepted when the
current varies by at least 0.08A across the scan. The current ceiling is 4.0A
for the pair.

Each end gets its own correction; a linkage with a horn and a pushrod is not
symmetric about center. One sensor measuring the combined current of both servos is sufficient.

### Results

- A pair that is already synchronised produces a minimum at zero correction.
- "No minimum" means the current varied by less than 0.08A across the widest
  scan.
- Two servos that agree with each other and are both wrong produce no
  difference in current. That case needs the accelerometer or inspection.

## Automatic test

### Purpose

The automatic test measures current at rest, during movement and while
holding an end position. It estimates travel time at the servo's rated
supply voltages and looks for the voltage at which movement becomes
undetectable (brown-out). Without an enabled angle source (see below), it
does not measure horn position. Movement is inferred from the current of
the supply feeding the servo: the PD mini (WeAct PD Power Mini V1) when SUPPLY's PD mini settings enables it,
the panel's supply model otherwise. A run on the model says so in its report,
and its numbers are simulated. While the INA3221 is the servo rail's meter
when the run starts and the supply is the PD mini, the run reads the INA3221
channel that watches the tester's target instead, in 50ms windows: see
[The meter](#the-meter).

HOLD 2s: ARM + START in the footer of SERVO's TEST screen starts it: from
SAFE the hold switches PORT PWM on where the port needs it, asks ARM, waits
up to 500ms for ARMED and starts the run on the settings it read when it
fired. Every end of a run, PASS included, switches the bench to SAFE.
[Screens](Screens-bench.md#servo) describes the controls and the READY card. The engine is
`shared/servo/servo_test.c`; the constants below are in `servo_test.h`.

### Method

The voltage steps are the run's Step 4.8V and Step 6.0V (TEST's OPTIONS
list), and with HV SERVO on, Step 7.4V and Step 8.4V. HV SERVO is off at every restart. The
run's ends are RANGE of the travel either side of PULSE CENTER: Range on
TEST's list is SWEEP's setting, and OUTPUT under it opens the servo
profile. Dwell time is SWEEP's too, DUT name, Run note and Report the hub's. A run
with a step above 6.0V starts only through the HV SERVOS ONLY warning held for
2s. The current limit through the run is SUPPLY's SET A, which the READY
card's PD MINI row shows and a tap there sets
([The run's current limit](#the-runs-current-limit)).

Each step runs these phases:

| Phase | The servo | Ends |
| --- | --- | --- |
| SET | at PULSE CENTER; the voltage asked; the first step switches the output on | the supply reads the set point back within 0.05V, at most 3000ms |
| SETTLE | at PULSE CENTER | after the run's Settling time |
| IDLE | at PULSE CENTER: the idle current is the mean of the readings, the idle noise their standard deviation | after 1000ms |
| MOVE | a step command to one end, with no slew: SPEED does not apply | at the arrival, or after 3000ms plus the meter's lag (3300ms on the PD mini): late with movement seen, unseen without |
| HOLD | at that end: the holding current is the mean of the readings | after Dwell time, at least 600ms |

The two ends are SWEEP's: RANGE of the travel either side of PULSE CENTER,
trim not applied. With the defaults (RANGE 80%, TRAVEL +/-90deg, PULSE MIN
1000us, MAX 2000us) they are 1100 and 1900us. CURVE and SPEED shape SWEEP
only.

A run that completes also switches the output off and the bench to SAFE. The
drawn horn and COMMANDED keep the position the run commanded last. A step's first two moves, center to the low end and on to the
high end, are not counted: they measure each end's holding level. The counted moves then go
end to end, Movements of them or for Test time, as Length by says, at most
1000 a step.

- **Threshold:** per step, the larger of 0.020A (`SERVO_TEST_MOVE_MIN_A`)
  and 3 (`SERVO_TEST_NOISE_K`) times the idle noise, the standard deviation
  of the IDLE readings. The report gives it in the `Thresh` column. A
  servo whose readings at rest spread by 0.010A has a threshold of
  0.030A.
- **Movement:** a reading more than the threshold away from the level
  before the command: above it, or below it when the servo leaves an end
  it was pushing on.
- **Arrival:** after movement, a reading more than the threshold above the
  destination end's holding level, then the first reading back within
  0.05A (`SERVO_TEST_BAND_A`) of it, on either side. A reading more than the threshold above that level still means motion,
  even within the 0.05A band. The wider band therefore cannot mark an
  arrival early when the threshold is smaller. A reading that falls more
  than 0.05A below the level instead, as after a burst of current while
  the servo accelerates, hands the move to the rule below. The two ends'
  holding levels can differ by more than 0.05A, so a reading still at the
  start end's level, or a rising current passing the destination's level,
  is not an arrival.
- **Arrival at an end held harder than the servo moves**, an end pushing on
  a stop: that level is never passed, so the move has arrived at the first
  of two readings in a row, after movement, within 0.05A of the level and
  of each other. A current that climbs through the destination's level by
  less than 0.05A a reading can be taken for an arrival there.
- **Not told apart:** a servo whose moving current lies within 0.05A of the
  destination's holding current cannot be told from one already there; a
  move to that end is timed at its first two readings after movement.
- **Window:** a move has 3000ms (`SERVO_TEST_TRAVEL_TIMEOUT_MS`) plus
  the meter's lag to arrive: 3300ms on the PD mini, whose readings show an
  arrival about 300ms after it happens. The lag is added rather than the
  window's last 300ms left unjudged: a servo arriving at 2900ms shows it
  at about 3200ms and is timed, and a move that never arrives is still
  late, 300ms later. A reading at or past the window's end, 3300ms on
  the PD mini, is never an arrival: the move is late.
- **Unseen:** a counted move with no reading past the threshold within
  the window. The current cannot tell it from a servo standing still: it is
  neither timed nor late, and the report counts it in the `Unseen` column.
  A step none of whose moves showed movement reads `NOT MEASURABLE`.
- **Travel time:** from the command to the arrival's reading.
- **Moving current:** the mean of the readings between the command and the
  arrival; the peak is the highest of them.

Why the band stays 0.05A while the threshold scales: replays of the two
bench runs below with the band at 0.05A and with the band equal to the
threshold time the same moves to the same millisecond, because a reading
above the level by the threshold is never an arrival. The threshold is what
scales. A fixed movement threshold of 0.10A, the figure of firmware 0.13.0,
misses the MG90S, which moves at 0.04 to 0.077A over a 0.001A hold: no move
is seen, each runs out at 3000ms and counts late, and the run reads FAIL.

**Limitation: the move to the center can reach IDLE.** With Settling time at
500ms the IDLE readings can still carry the end of the step's move to the
center: 0.025A falling to 0.003A on the 1102HB at 5.00V, from the PD
mini's 0.3s lag and the move itself. That raises the idle mean and the
noise, and the threshold with it: 0.026A there instead of 0.020A. A
longer Settling time avoids it.

**Brown-out.** After the steps, with BROWN-OUT on: from 5.00V
(`SERVO_TEST_BROWNOUT_START_V`), or the voltage cap in force if lower, down
in steps of Brown-out step to Brown-out minimum voltage, the floor, or the supply's lowest set
point if that is higher. Brown-out step is 0.1 to 1.0V, 0.20V by default
(`SERVO_TEST_BROWNOUT_STEP_V`); Brown-out minimum voltage is 2.0 to 4.8V, 3.00V by
default (`SERVO_TEST_BROWNOUT_FLOOR_V`). Both are set under BROWN-OUT on
TEST's OPTIONS list, whose heading line names the walk on the supply in
force, and kept in NVS (non-volatile storage). The k-th voltage is the start
less k steps, to 0.01V. The cap in force is the lowest of VOLTAGE MAX, the
supply's own maximum, and for the PD mini its input voltage less 0.7V. A
floor off the step's grid is the last step, shorter than Brown-out step:
Brown-out minimum voltage 3.1V in 0.20V steps goes 5.0, 4.8 ... 3.2, 3.1V, and 4.8V in 1.0V
steps goes 5.0, 4.8V. On the model, whose lowest set point is 3.3V, the
default walk goes 5.0, 4.8 ... 3.4, 3.3V, and a Brown-out minimum voltage under 3.3V
ends there too. A Brown-out minimum voltage at or above the start leaves one voltage,
the start: under a cap of 4.5V, Brown-out minimum voltage 4.8V walks 4.5V alone. The
finest setting, 2.0V in 0.1V steps, asks for 31 voltages
(`SERVO_TEST_BROWNOUT_MAX`). Each voltage runs
SET, SETTLE and IDLE, then two moves (`SERVO_TEST_BROWNOUT_MOVES`), center to
the high end and on to the low end, each held 600ms. A voltage shows **no
movement** when no reading of either move lies more than that voltage's
threshold, from its own IDLE readings, from the level before its command.
The walk stops at the first voltage with no movement; the report gives that
voltage, the lowest one the servo moved at, and the threshold at the last
voltage run. No movement at the first voltage, 5.00V, reads `not
measurable`: a servo that never showed movement may move under the
threshold.

| Constant | Value | What it is |
| --- | ---: | --- |
| `SERVO_TEST_MOVE_MIN_A` | 0.020A | the smallest threshold: movement; above the destination's level, not there yet |
| `SERVO_TEST_NOISE_K` | 3 | the threshold in idle noises, where that is larger |
| `SERVO_TEST_BAND_A` | 0.05A | arrived at the holding level |
| `SERVO_TEST_PDMINI_LAG_MS` | 300ms | the PD mini's lag, as the report states it |
| `SERVO_TEST_IDLE_MS` | 1000ms | the idle measurement |
| `SERVO_TEST_HOLD_MIN_MS` | 600ms | the shortest hold measured |
| `SERVO_TEST_TRAVEL_TIMEOUT_MS` | 3000ms | a move that has not arrived is late, after this plus the meter's lag |
| `SERVO_TEST_SET_TOL_V` | 0.05V | a set point read back |
| `SERVO_TEST_SET_TIMEOUT_MS` | 3000ms | for the set point, and for the output to come on |
| `SERVO_TEST_STALE_MS` | 1500ms | no new reading ends the run |
| `SERVO_TEST_STALL_ABORT_MS` | 1000ms | above Stall threshold this long ends the run |
| `SERVO_TEST_CC_ABORT_MS` | 1000ms | the supply in constant current this long ends the run |
| `SERVO_TEST_WIN_STALE_MS` | 200ms | a run on the INA3221: no window this long ends it; 4 windows of 50ms. The limit run shares it |
| `SERVO_TEST_WIN_MS` | 50ms | one window of the INA3221 |
| `SERVO_TEST_NEG_IDLE_A` | 0.020A | an idle current below minus this is reported as the shunt's direction |
| `SERVO_TEST_BROWNOUT_START_V` | 5.00V | where the brown-out walk starts |
| `SERVO_TEST_BROWNOUT_STEP_V` | 0.20V | Brown-out step's default: each step down |
| `SERVO_TEST_BROWNOUT_STEP_MIN_V`, `_MAX_V` | 0.10V, 1.00V | Brown-out step's range |
| `SERVO_TEST_BROWNOUT_FLOOR_V` | 3.00V | Brown-out minimum voltage's default: the lowest voltage asked |
| `SERVO_TEST_BROWNOUT_FLOOR_MIN_V`, `_MAX_V` | 2.00V, 4.80V | Brown-out minimum voltage's range |
| `SERVO_TEST_BROWNOUT_MAX` | 31 | the most voltages a walk holds: (5.0 - 2.0) / 0.1 + 1 |
| `SERVO_TEST_BROWNOUT_MOVES` | 2 | moves at each brown-out voltage |

### Time resolution

A reading counts once. For the PD mini the count is the SUPPLY page's
SAMPLES register: the IOmcu's count of the module's output readings
that answered. A page read whose SAMPLES has not moved brings no new reading,
whatever voltage and current it carries (a display read on the IOmcu
that was slow (up to 400ms, `PDMINI_REPLY_MS`) or failed leaves the last
ones standing), and a run with no new reading for 1.5s ends. A reading is
stamped with the panel's time of the first page read that showed its count;
the model counts and stamps its own steps. The IOmcu reads the PD
mini's output every 100ms (`PDMINI_DISPLAY_MS`) and the panel reads the page
every 100ms (`SUPPLY_LINK_READ_MS`), so a new reading reaches the test every
100ms at best; the model gives one every 50ms. When SAMPLES steps by more
than one between two page reads, the readings in between never reach the
test: the report counts them on its `Skipped` line, and the rate taken by the
supply includes them. The report states both rates as measured during the
run, and the mean interval between two readings that reached the test.

A travel time ends at the first reading back at the holding level, so it is
late by up to one interval. It also includes the delay while the command travels from the panel
to the pin: render loop, control task, CAN (Controller Area Network) link and
the next PWM (pulse-width modulation) frame. That delay is not measured. How
the PD mini averages a reading is not known.

**The PD mini's readings lag and repeat.** Two runs on the bench with the PD
mini on 0.13.0, an MG90S and a 1102HB, read it every 102 to 106ms. The
median time from a command to the first reading 0.02A above the level
before it is 0.31s, and a current often repeats over several readings.
Every travel time read off the PD mini is therefore an upper bound: on the
MG90S 771 to 989ms for a servo rated about 0.1s per 60deg. The report
says so on its `Lag`, `Repeats` and `Travel times` lines, and Travel time max
cannot fail a run on the PD mini: its line gives the longest travel time and
reads `upper bound, not checked against the limit`. What reads the current
is described to the run (`servo_test_meter_t`: a name, the lag, whether
readings repeat, whether travel times are an upper bound), so a faster
current sensor sets its own and has Travel time max checked. A run on the
panel's model states no lag of its own and checks Travel time max as the PD mini
would: not at all.

On the INA3221 a reading is a window, counted by the window's number: a
number that steps by more than one between two windows the run got is
counted on the `Skipped` line. The panel takes each window once and in
order; the queue to the screen holds 8, so a frame longer than 400ms loses
the oldest. A window's time is the latest it can have closed: the panel's
time of the read that brought it, less 50ms for each window that closed
after it and came in the same read. Windows that arrive together are
therefore 50ms apart in the run and in the CSV, as the ones that arrive
one a read are.

### The meter

A run reads one meter from its start to its end: the servo rail's meter as
the panel names it when the run starts
([Link](Link.md#the-window-ring)).

| | PD mini | the INA3221 channel |
| --- | --- | --- |
| The run reads it when | the INA3221 is not the rail's meter at the run's start, or the supply is the panel's model | the INA3221 is the rail's meter at the run's start and the supply is the PD mini |
| A reading | one reading of the supply, every 102 to 106ms | one 50ms window of the channel watching the tester's target, 20 a second |
| Current | the reading | the window's mean. The peak is the window's highest or lowest 1ms sample, whichever lies further from zero |
| Voltage | the reading at the supply's output | the channel's bus voltage at the load side of the shunt: the window's mean in `Meas V`, its lowest sample in `V min` |
| IDLE and HOLD | the readings taken in the phase | the windows that lie wholly in the phase; one that began before it is in neither. On the host suite's modelled bench IDLE's 1000ms hold 19 to 20 windows and a hold of 600ms 11 to 12 |
| MOVE | the readings from the command on | the windows from the one open at the command on |
| Travel time | to the reading that shows the arrival: late by up to one reading and about 300ms of lag | to the window that shows the arrival: late by up to two windows and the poll that reads them, 145ms |
| Travel time max | reported, not checked | reported, not checked |
| A move is late after | 3300ms | 3050ms |
| The supply's voltage and current | every figure and every row | not used and not logged |
| The supply's state: answering, output, trip, set point read back, mode | read | read |

On the INA3221 the panel times a move from the windows. The IOmcu's
move capture, which times a move at 1ms from the PWM frame, is not used by
the run.

- **Held to the end.** A run on the INA3221 ends ABORTED when the INA3221
  stops being the rail's meter, with the condition that failed as its
  reason (see [What ends a run](#what-ends-a-run)), and when no window
  reaches it for 200ms (`SERVO_TEST_WIN_STALE_MS`). It never goes on with
  the PD mini: the two meters do not agree. In one recorded run of an MS24
  the PD mini's highest reading was 0.390A and the INA3221's highest 1ms
  sample 1.637A. A run on the PD mini goes on with it when the INA3221
  becomes the meter under it.
- **Why not the INA3221.** A run on the PD mini with an INA3221 fitted on
  SETUP > SENSORS has the report line `INA3221: not used: <reason>`: `IOmcu firmware is older than 0.16.0`, `the IOmcu does not hold its
  set-up`, `it does not answer`, `no window with current in the last 200
  ms`, `it reset itself`, `it has worked for less than 1s`, or `the supply
  is the panel's model`.
- **Signed current.** A negative current is a reading. Idle current max,
  Holding current max, Stall threshold and the peak take its magnitude, and the CSV and the
  report keep the sign. A run whose idle current at any step is below
  -0.020A (`SERVO_TEST_NEG_IDLE_A`) has the report line `Current reads
  negative at rest: shunt direction`.
- **Clipping.** The INA3221 reads a shunt voltage up to 163.8mV: 1.638A on
  a 0.1Ω shunt, 3.276A on 0.05Ω. A sample at an end of that range counts
  in its window at the end of the range, and the window is a reading like
  any other: its mean, its peak and its place in the verdict are the values
  the part gave. The CSV's `clipped` column holds the number of such samples
  in the window, and the report's `Clipped` line the number of windows with
  one; their figures are a lower bound. The number of clipped samples in a
  window decides nothing. A servo that draws more than the range reads the
  range. Which shunt is fitted decides what this meter can show.
- **The shunt's drop.** `Meas V` and `V min` are measured behind the shunt.
  The set point is not raised for the drop: at the end of the range the
  shunt takes 0.164V, on any shunt value, and the report's `Shunt` line
  says so.

### Stall and constant current

| Rule | Condition | Effect |
| --- | --- | --- |
| Stall threshold | a reading after Settling time on a voltage step whose magnitude is above Stall threshold | FAIL |
| Stall threshold for 1s | readings above Stall threshold for 1000ms (`SERVO_TEST_STALL_ABORT_MS`) without one at or under it, in any phase and in the brown-out walk | the run ends, `above Stall threshold for 1s` |
| Constant current for 1s | the supply reports constant current (CC) in every reading for 1000ms (`SERVO_TEST_CC_ABORT_MS`) from the first | the run ends, `constant current for 1s`, whatever Stall threshold is |
| Constant current for less than 1s | | nothing ends and nothing fails; the report's `Const. current` line gives the number of such readings and the longest stretch from a first to a last |
| Stall threshold at or above the current limit | at the run's start | the run starts. The AUTOMATIC TEST card and the report say `Stall threshold 3.00A must be below current limit 2.00A` |
| Stall threshold at or above the INA3221's range | at the run's start with the INA3221 as the meter | the run starts. The AUTOMATIC TEST card and the report say `Stall threshold 2.00A must be below INA3221 range 1.638A` |

- Every comparison of a current with Idle current max, Holding current max and Stall threshold
  is made in whole mA, in the verdict and in the report alike: a reading of
  0.050A against a limit of 0.05A passes, and 0.051A fails.
- On the PD mini the 1000ms count from the first reading above Stall threshold:
  a reading 999ms later leaves the run running, one 1000ms later ends it.
- On the INA3221 the reading is the window's mean, whatever its highest
  sample is, and the 1000ms count from the start of the first window above
  Stall threshold: 20 windows in a row end the run.
- A supply in constant current holds its current limit, so no reading lies
  above a Stall threshold at or above that limit. Stall threshold defaults to
  1.50A, below the supply's start current of 2.00A and below the INA3221's
  range of 1.638A on its 0.1Ω shunt: at the defaults the AUTOMATIC TEST card
  and the report carry neither `must be below` line. With Stall threshold at
  or above the limit, the constant-current rule ends the run: a servo on a
  stop that draws the limit ends it 1.0 to 1.1s after the supply reports
  constant current.
- With the INA3221 on its 0.1Ω shunt and Stall threshold at 1.65A or higher,
  Stall threshold cannot be reached. A servo on a stop that draws less than the
  supply's limit and more than 1.638A reads 1.638A for the whole run; the
  report then has the `Clipped` line and the `must be below` line.
  Stall threshold at 1.60A or lower, or a shunt of 0.05Ω, puts Stall threshold inside
  the range.
- A Stall threshold a person has stored stays as stored; the default of 1.50A
  applies to a bench that has none stored.

Not measured: what the PD mini reports with a servo on a stop (constant
current or over-current, and whether it switches off by itself), and how
long it holds constant current after an inrush. In the recorded MS24 run it
held it for 0.43s twice during healthy moves, at 0.004 to 0.342A.

### The output encoder

An AS5600 magnetic angle sensor on the servo's output shaft, set up under
SETUP, SENSORS, AS5600 (default OFF) and read by the IOmcu
([Link](Link.md), SENSE registers 26 to 31), adds the horn's angle to a run.
The current-based results remain unchanged. Angle measurements have no
pass/fail limit and do not affect the verdict. Without AS5600 on, the run, its CSV and
its report are as without the part. The IOmcu takes the SENSE set-up
only while the bank is SAFE. A run uses the angle only when the
IOmcu holds AS5600 on: AS5600 switched on while ARMED gives a run
without angle columns until the set-up has been taken in a SAFE state.

The angle is the sensor's 12-bit count less the center count (AS5600 center,
or ENC CENTER on LIVE's and RUDDER's OPTIONS lists or LIVE's ZERO row, each
of which takes the live count with the servo at its neutral), in degrees
from -180 to just under 180. The sensor counts up in
the direction its DIR pin is strapped for; the test assumes the angle rises
with the pulse width, so a DIR strap that runs the other way shows as an
angle error of twice the travel. Commanded angles are the screen's: -90
degrees at PULSE MIN, +90 at PULSE MAX, with REVERSE and TRIM applied. With
REVERSE on, the measured angle is negated the same way, on the screen, in the
report and in the CSV, so a horn at the commanded end shows no error. A
servo that turns less than 90 degrees over that span shows the difference as
angle error.

The count wraps from 4095 to 0, so every angle is a position on one turn and
no two are subtracted or averaged as plain numbers. A move's distance from
its start is taken the shortest way round, 0 to 180 degrees: two positions 1 count
either side of the half turn from the center are 0.18 degrees apart, not 359.8. A
step's end angles at one end are averaged as offsets from the first of them
and the mean is put back on the circle, so ends read at +179.9 and -179.9
degrees average to 180 (shown as -180.00), not 0. The angle error is wrapped
to -180 to +180 degrees as well.

One turn is all the sensor tells apart, which limits what is reported for a
servo that travels more than 180 degrees:

| Case | Reported |
| --- | --- |
| the ends more than 180 degrees apart, each within 180 degrees of the center (-100 and +100) | both end angles and both errors as they are; the two ends are never subtracted from each other |
| an end more than 180 degrees from the center (+200) | the end angle 360 degrees off (-160); the angle error is right while the commanded angle names the same position (+200), since it is wrapped |
| a move that ends within 2.0 degrees of a whole turn from its start | unmoved |
| the direction of a move, and the turns of a winch servo | not judged, not counted |

For each move, from its command to the next command (constants in
`servo_test.h`):

| Term | Rule |
| --- | --- |
| moved | the angle leaves `SERVO_TEST_ENC_MOVED_DEG`, 2.0 degrees, of the angle read before the command, the shortest way round; that reading must be younger than `SERVO_TEST_ENC_STALE_MS`, 500ms, or the move is not judged |
| settled | after it has moved, a reading whose still time is at least `SERVO_TEST_ENC_HOLD_MS`, 100ms, and whose stillness began after the command. The angle has then stayed within `SERVO_TEST_ENC_TOL_COUNTS`, 12 counts or 1.05 degrees, of an anchor for that long |
| travel time (angle) | the start of that stillness minus the command: the moment the angle came within the tolerance of its final value |
| end angle | the angle at the last reading before the next command, for a settled move |
| angle error | the mean end angle at an end, taken on the circle from the step's first end angle there, minus that end's commanded angle, wrapped to -180 to +180 degrees |
| unmoved | the angle never left the 2.0 degrees |
| late | it moved and was not still for 100ms before the next command |

The tolerance is the IOmcu's `SENSE_ENC_STILL_TOL`; `test_as5600` holds
the two equal. The still time is kept on the IOmcu at its 2ms sample
interval, so the travel time does not depend on how often the panel reads the
page (every 40ms). It starts at the command as the test issues it and so
includes the command's way to the pin: the render loop, the control task,
the link and the next PWM frame, up to one poll interval and one frame, not
measured. It ends when the angle comes within 1.05 degrees of its final
value, which is earlier than the servo arm's last movement by the time that takes:
on a servo of 0.09 degrees a microsecond at 1.2µs a millisecond, about 10ms.
Only counted moves are reported. The moves that place the horn at each end
first are not. A move is left out of the angle's counts, neither unmoved nor
late, when the angle has a gap while the move is open and the move has not
settled (a reading marked invalid, or one that follows readings lost on the
way to the screen after a stall of 320ms or more, either of which drops the
angle history), when the
move has no start angle, and when the run ends for any reason other than
completion (STOP, switch to SAFE, link loss, supply fault, stall) before the move
settled: its window was cut short, and the current's results do not count
such a move either. A move that had settled before the gap or the abort
keeps its result.

The angle is a reading only while the sensor detects its magnet (STATUS MD,
[Link](Link.md)). While it reports none, its count is not a position: the
panel hands it to nothing, the reading reaches the run marked invalid with
the reason, the CSV's angle column is empty, and an open move that had not
settled is left out as above. The report then has the line `No magnet: the
AS5600 reported none N time(s). ...`, N being the times the sensor went from
any other state to "no magnet" during the run, a run started in that state
included. A magnet reported too weak or too strong (ML, MH) with MD set
leaves the angle in use: the datasheet states no effect on the angle and
specifies its noise for 30 to 90mT only. The report counts those readings:
`Field: N reading(s) with the magnet too weak, M too strong. ...`. Neither
line is written when its counts are 0.

The report adds a header line (`Encoder:`), a table per step (the mean end
angle and its error at each end, the mean and longest travel time, the moves
counted, unmoved and late) and the commanded angles with the rules above.
The current's table and its `Travel` column stay, so the two times sit side
by side: on the PD mini the current's is an upper bound that lags the horn by
about 0.3s, and the angle's is not. The CSV gains three columns, `angle (deg)`
on every row whose angle reading is younger than 500ms, `travel angle
(ms)` on the first row taken at or after the reading that found the settle,
and `angle gap (ms)` on the first row taken at or after the reading that
ended a gap of the part not answering.
Each row takes the newest angle reading taken at or before the row, from the
last 16 readings (about 640ms), so the order in which the panel handles
readings and rows does not move an angle onto the wrong row. The report notes that the deadband is
not measured: it needs steps smaller than the end-to-end moves the test
makes, and the test makes none. The SERVO screen's MEASURED row shows the
live angle while AS5600 is on. A link that goes down clears the reading: the
row shows dashes and ENC CENTER sets nothing until a reading arrives with the
link back. The same holds while the sensor reports no magnet.

An AS5600 in use from the start of a run that stops answering is a gap of
the encoder. Motor and ESC runs at high current disturb the shared I2C bus,
and a part plugged into the bus during a run makes another part on it drop
out for a moment; the angle feeds no protection, so the run rides through
such a gap (constants in `servo_gap.h`):

| Gap | Run |
| --- | --- |
| up to 300ms (`SERVO_GAP_MAX_MS`), starting 10,000ms (`SERVO_GAP_EVERY_MS`) or more after the start of the gap before | goes on: the CSV's angle column is empty in it, a move open across it that had not settled is left out as above, the angles count again from the next reading |
| longer than 300ms | ends at the first pass past 300ms, or at the reading that ends a gap of 301ms: `AS5600 not answering` |
| starting less than 10,000ms after the start of the gap before, 9999ms included | ends at its start: `AS5600 dropped out twice in 10s` |

Both endings are errors: the output off, the bench to SAFE. A gap starts at
the poll of the control task that finds the part not answering (the SENSE
read every 40ms) and ends at the first read from a part that answers, with
an angle or reporting no magnet. A run that starts while the part does not
answer goes [without angles](#a-silent-angle-source) and has no gaps. A reading with no magnet is no gap: the part
answers. A queue to the screen that overflows (above) is no gap either: no
reading of the part went missing at the IOmcu. The report has the line
`AS5600 gaps: N, longest Mms. ...` when N is more than 0, and the CSV's
`angle gap (ms)` column the length of each gap that the run rode through.
A run without AS5600 in use has no gaps. The band says `The AS5600 does not answer at 0x36. Check its wires, or switch it off on SENSORS.` when the part stops answering and takes the line back
with the first read that finds it answering, so a part whose contacts drop
it once more while it is plugged in leaves no "not responding" over an
encoder that answers.

The allowance is for the angle only. A reading a protection depends on ends
a run at its first loss: the INA3221's windows feed Stall threshold's stop
([What ends a run](#what-ends-a-run)), the supply's readings its trips. An
INA3221 that stops answering while a gap of the AS5600 is open ends the run
at once with the INA3221's reason.

#### A silent angle source

LIMIT RUN and the servo test start while the angle source, the AS5600, the IMU
or the angle node, is switched on and does not answer. The run then goes
without angles, as with the source off: no angle columns, no gaps. That holds
to the end of the run, also when the source begins to answer. The READY row
ANGLE is amber beforehand, `AS5600 NO READING`. The card says `AS5600 NOT
ANSWERING: STARTED WITHOUT ANGLES` during the run and after it, and the report
`Angle source:   AS5600 not answering, started without angles`. After such a
run the AUTOMATIC TEST card has no line for the note on a Stall threshold no
reading can pass: the report names it. A batch of
PLANE judges the source anew at the start of each servo
([Planes](Planes.md#the-files)).

RUDDER AUTO needs the angle: its row ANGLE is red while the source is silent,
and the hold is refused.

#### Angle source

ANGLE SOURCE sets where the servo test, the LIMIT RUN and the SERVO run
log take the horn's angle from: `AS5600`, the default, `IMU` or `NODE`.
With `IMU` the angle is the IMU's AXIS with its SIGN, from the zero the
IMU screen's ZERO or LIVE's ZERO row takes. With `NODE` it is the angle
node's NODE AXIS, X or Y, with its NODE SIGN, from the zero SETUP >
WIRELESS > ANGLE NODE's ZERO or LIVE's ZERO row takes
([The angle node as the angle source](#the-angle-node-as-the-angle-source)).
The setting is the second row of SETUP > WIRELESS > IMU, shown with the
IMU off too, and in the ANGLE SOURCE list.

The ANGLE SOURCE list opens over the left column from the READY row ANGLE
of RUDDER, RUDDER AUTO, TEST and LIMIT RUN and from the ANGLE SOURCE row
of RUDDER's and RUDDER AUTO's OPTIONS lists, on a SAFE bench only: ARMED, an ARM asked, a run or a press held
refuses it, and a bench that leaves SAFE closes it. The code is
`shared/ui/servo_run/servo_angle_pick.c`. Its entries, top down, 10 at most:

| Entry | What a tap does |
| --- | --- |
| `AS5600` | ANGLE SOURCE AS5600, saved; the list closes |
| `AS5600: OFF IN SETUP` (refused, amber) | opens SETUP > SENSORS on the AS5600 entry; the home tag there comes back |
| the bound sensor, `HC-06 00:0C:BF:08:19:29 P`, when the last scan did not list it | IMU ON when off, ANGLE SOURCE IMU, saved; the list closes |
| each sensor of the last scan, `HC-06 00:0C:BF:08:19:29 P -50dBm`: the name (`NO NAME` without one) cut to 18 cells, the full address, its type (`P` public, `R` random), the RSSI (received signal strength) | binds it when it is not the bound one, IMU ON when off, ANGLE SOURCE IMU, saved; the list closes. While no bind is taken (no sync with the C6, the calibration running, the IMU off) every sensor but the bound one is refused: a tap names why in the alert band and changes nothing |
| `NO IMU FOUND` (refused) after a scan that listed none, or `SCAN FAILED: CODE n` | names `NO SENSOR FOUND: SWITCH IT ON, CLOSE THE PHONE'S APP` or the code in the alert band |
| `NO OTHER IMU FOUND` (refused) after a scan that listed none while the bound sensor holds the link: a connected sensor does not advertise, and its row stays above | names `NO OTHER SENSOR FOUND: SWITCH THE OTHER ONE ON` in the alert band |
| `SEARCH FOR IMU` | IMU ON when off, saved; the scan starts once Bluetooth LE runs. The list stays open: the entry reads `STARTING BLUETOOTH` while the start runs, `SCANNING: 10s` while the scan runs, then the sensors found or `NO IMU FOUND` stand in the list. Without sync with the C6 the entry is refused as `NO BLUETOOTH ON C6`, on a failed C6 as `C6 FAILED: RESTART` |
| the bound angle node, `RUDDER L`, when the last node scan did not list it (ANGLE NODE ON only) | ANGLE SOURCE NODE, saved; the list closes |
| each angle node of the last scan, `rcbench-ang-3A10 -52dBm`: the name (the address without one) cut to 20 cells and the RSSI; 3 at most, the bound one first wherever the scan lists it (ANGLE NODE ON only) | binds it when it is not the bound one, ANGLE SOURCE NODE, saved; the list closes. While a node scan runs every node but the bound one is refused: a tap names `A SCAN IS RUNNING: PICK THE NODE WHEN IT ENDS` |
| `NO NODE FOUND` (refused) after a node scan that listed none (ANGLE NODE ON only) | names itself in the alert band |
| `SEARCH FOR NODE` (ANGLE NODE ON only) | starts a 10s node scan, the scan of SETUP > WIRELESS > ANGLE NODE > SEARCH; the list stays open and the entry reads `SCANNING: 10s`. While Bluetooth LE starts, without sync with the C6 and on a failed C6 it is refused with that state |

The entry in force is in the accent colour: the AS5600, with ANGLE
SOURCE IMU the bound sensor, with ANGLE SOURCE NODE the bound angle node.
With ANGLE NODE ON the node entries follow `SEARCH FOR IMU`
(`shared/ui/servo_run/servo_angle_node.c`), and the IMU's sensors give up places
for them: with 8 sensors and 8 nodes found the 10 entries are `AS5600`,
4 sensors, `SEARCH FOR IMU`, 3 nodes and `SEARCH FOR NODE`. A bound
sensor the cut would drop takes the last sensor place; the bound node
stands first among the nodes. With ANGLE
NODE OFF the list holds no node entry; SETUP > WIRELESS > ANGLE NODE
switches it on. Opening the list with the IMU on, no sensor
bound, no scan since the start and no error starts a scan at once. The
list follows the IMU's state each frame while no finger is on it; a pick
binds the sensor of the address and address type (public or random) its
entry was built from. With 8 sensors found the
list holds `AS5600`, the 8 and `SEARCH FOR IMU` in two columns of 5; a
bound sensor the scan did not list takes the eighth's place. Two sensors
whose addresses end alike read apart: every sensor entry names the whole
address and its type. A column of one, up to 5 entries, holds an entry on
one line of 10 x 20 cells; in two columns, 295px each, a sensor entry
takes two lines, the name and the RSSI in 10 x 20 over the address and
its type in 8 x 16.

A scan while a sensor is connected keeps the link
([The Bluetooth IMU](IMU.md#scan-and-bind)).

The IMU angle is represented in AS5600 counts, allowing the angle
processing above to use either source:

```
count = round(angle x 4096 / 360) mod 4096     center count 0
```

One count is 0.088°. The servo test judges and reports the IMU's angle in
that step. The reading also carries the IMU's degrees as they came:
MEASURED, RUDDER, AUTO, the LIMIT RUN's angle lines and the SERVO run log
take those, and the screens show them to 0.01°. The IMU's angle passes
its IMU filter first ([The Bluetooth IMU](IMU.md#the-filter)).
The sensor's stated resolution is 0.05 to 0.2° on X and Y and 1° on Z,
which needs the magnetometer (not measured on the bench). AS5600 center
does not apply to the IMU, and ENC CENTER takes no count from it. LIVE's
ZERO row follows the source: ENC CENTER from the AS5600's count, the
IMU's own ZERO with ANGLE SOURCE IMU ([Screens](Screens-bench.md#servo)).

| | AS5600 | IMU | NODE |
| --- | --- | --- | --- |
| a run reads angles when | AS5600 is on, the IOmcu holds it on, and its last read at the start had an angle or reported no magnet | a reading under 300ms old is on show at the start | as the IMU |
| still time | the IOmcu's, 12 counts (1.05°) | the IMU's own of the IMU axis setting alone (`IMU_STILL_DEG`, 0.5°, `imu.h`); the other axes may move | the same code, of NODE AXIS alone |
| gap | not answering | no reading for 300ms (`IMU_STALE_MS`) | no frame for 300ms |
| report, `Encoder:` | `AS5600 on the horn shaft, center count N` | `IMU X+, in AS5600 counts (0.088° per count)` | `NODE X+, in AS5600 counts (0.088° per count)` |

IMU and node gaps use the same allowance as AS5600 gaps: at most 300ms,
with at least 10s between the starts of consecutive gaps. Longer or more
frequent gaps end the run. Both reports carry the line
`Angle source:   AS5600`, `Angle source:   IMU X+` or
`Angle source:   NODE X+`. The LIMIT RUN's report names the source on
each end's angle line. The servo test's CSV has the column
`angle source` last, after the meter's columns, with `AS5600`, `IMU X+`
or `NODE X+` on every row; LOGS reads a file without the column by the
same column names, and LOGS' COMPARE names `NODE X+` against `IMU X+` as
another angle source. The SERVO run log's `angle (deg)` is the source's
angle as MEASURED shows it.

A run with the IMU that ends on a gap names the IMU in its abort reason,
on the card and in the report: `IMU not answering` for a gap longer than
300ms, `IMU dropped out twice in 10s` for a second gap within 10s. A run
with the angle node names the node: `NODE not answering` and
`NODE dropped out twice in 10s`. Its report's gap line reads
`NODE gaps: N, longest Mms. ...`.

#### The angle node as the angle source

ANGLE SOURCE `NODE` reads the angle node, the Waveshare
ESP32-S3-Touch-LCD-1.85 or ESP32-S3-Touch-LCD-1.69 in the ANGLE role, bound in SETUP > WIRELESS > ANGLE NODE
([Nodes](Nodes-angle.md)). The node sends the angles about its X
and Y axes every 20ms; it sends no yaw. The panel feeds every frame to an
IMU model of the node's own (`shared/bench/imu.c` through
`imu_feed_angles()`, the angle about X as roll, about Y as pitch, yaw
0.0), so the filter, the still time, the rate and the 300ms stale time
are the code the BWT901CL's angles go through, with the node's settings
(`shared/ui/wireless/ang_node.c`, `firmware/panel/main/panel_ang.c`). A run reads
NODE AXIS with NODE SIGN of that model, in the AS5600 counts above, and
the screens show its angle to 0.01°.

| Setting | Key | Range | Step | Default |
| --- | --- | --- | --- | --- |
| Node axis | `nod_axis` | X, Y | | X |
| Node sign | `nod_sign` | +, - | | + |
| Node filter | `nod_filter` | 1 to 50 frames | 1 | 1 |
| Node settling time | `nod_settle_s` | 0.5 to 10.0s | 0.5s | 0.5s |
| Node precision | `nod_prec` | 0.05 to 1.00° | 0.05° | 0.10° |

They are the last rows of SETUP > WIRELESS > ANGLE NODE. Node axis is the
panel's alone: the node's own screen follows the NODE AXIS set on the node
([The two axis settings](Nodes-angle.md#the-two-axis-settings)). NODE FILTER is the
low-pass of the IMU filter on the node's angles; RUDDER AUTO adds its
longest settle to a measure's wait as it does the IMU filter's. Node
settling time and Node precision are RUDDER AUTO's settle rule on the node
(below): 0.5s by default, against the IMU's 3.0s, because the node's
accelerometer shows no creep of a fusion filter ([Nodes](Nodes-angle.md)).

The node's zero is the panel's: ZERO in SETUP > WIRELESS > ANGLE NODE or
LIVE's ZERO row with ANGLE SOURCE NODE takes the node's angles of that
frame as 0°, and writes `RCNODE_OP_ZERO` so the node's screen reads 0.0°
at the same moment. It is never saved: it lasts until the restart, CLEAR
ZERO, an unbind or ANGLE NODE OFF. A new zero, another NODE AXIS or NODE
SIGN drops RUDDER's zero and MAX as for the IMU, and so do another node
bound, an unbind and ANGLE NODE OFF, with the node's own zero set or not.
While the node flags the hinge of NODE AXIS too steep (gravity under
0.50g on that axis) the runs read no angle from it, as SETUP's ANGLE NODE
shows none. The first frame with the axis level again seeds NODE FILTER,
so no angle of the steep stretch reaches a run. The node's link is not
authenticated, as the IMU's ([Release signatures](ReleaseSignatures.md)).

The READY rows ANGLE show the node's state with ANGLE SOURCE NODE, the
first that applies (`shared/ui/servo_run/servo_angle_node.c`). Red refuses ARM +
START; amber refuses nothing. RUDDER has no ARM + START and drives
without an angle, so its row is amber at most, a triangle.

| State, tag | RUDDER AUTO | TEST, LIMIT RUN | RUDDER |
| --- | --- | --- | --- |
| `NODE NOT LINKED`: ANGLE NODE OFF, no node bound, or its link not up | red | amber | amber |
| `HINGE TOO STEEP`: the node's flag for NODE AXIS, gravity under 0.50g on that axis | red | red | amber |
| `NODE NOT CALIBRATED`: the node's flag, an offset of up to 100mg | red | amber | amber |
| `NODE WARMING UP`: the node's flag, its angle still drifts; the ZERO of LIVE and of SETUP is refused with the same words | amber | amber | amber |
| `NODE BATTERY LOW`: the node's cell low | amber | amber | amber |

The steep flag of the other axis does not count. RUDDER AUTO on the SERVO screen
reads the axis that Node axis names; only a batch of a plane reads the angle
about the hinge line ([Planes](Planes.md#where-the-node-sits)). A run under way keeps
its row as it started; its gaps and dropouts end it as the abort table
names.

### What ends a run

Every abort switches the output off and still writes a report marked
ABORTED with the reason. Every end switches the bench to SAFE. The reason is also
the second line of the result box on LIVE and the last line of the AUTOMATIC
TEST card (`LAST: ABORTED - STOP`), which then names the reason in place of
the files.

`STOP` is a pressed STOP. Where an error of the bench ended the run, the
report, the card and the CSV name it with its site, `ERROR LIMIT` or
`ERROR DIAL`, in the words of the automatic logs' `event` column
([Events](Screens-bench.md#events-in-a-run-file)); `ERROR` alone is an error with
no site named. This holds for LIMIT RUN and RUDDER AUTO as well. The first
STOP or error since the run's start counts. A failed session of the
programmer after an error names that error. A cause the run found itself, a
tripped supply or a silent meter, keeps its own words. The number of the
reason ([Reason codes](#reason-codes)) stays that of what the run saw, 102
for a lost link. Firmware 0.24.0 and older name no site.

These ends are
errors: the supply not answering or tripped,
no new reading, an output that did not come on, a set point not read back, a
step above the cap, Stall threshold, constant current, every INA3221 reason and
both reasons of each angle source, the AS5600's, the IMU's and the node's
([Safety, Errors](Safety.md#errors)). STOP, leaving the screen, a finger on
the controls, a settings change, OUTPUT OFF and lost touch events switch the
bench to SAFE as well.
A step the run has posted and the panel has not sent when the bench switches to SAFE
or stops is not sent. After the run the
drawn horn and COMMANDED keep the last position the run commanded.
Once a run is over, whichever screen is up, SUPPLY's set points go back to
what they were before it. That waits until the run's OFF has been sent, a
reading taken after that in which the supply itself reports the output off, no ON is on its way and
OUTPUT ON is not being held on SERVO or SUPPLY. Set points changed after
the run ended are
left as they are.

| Reason in the report | Cause |
| --- | --- |
| `STOP` | STOP on the band |
| `bench SAFE` | DISARM, or anything else that switched the bench to SAFE |
| `link lost` | the link to the IOmcu went down during the run |
| `SERVO screen left` | another screen opened |
| `stopped by the operator` | STOP TEST, a finger on the dial, CENTER, SWEEP, RELEASE, a tap on a set point, a programmer opened from the hub |
| `servo settings changed` | the type, frame rate, pulses, trim, travel, reverse or SPEED changed |
| `touch events lost` | events went missing between two frames |
| `supply not answering` | a reading marked not answering |
| `supply tripped` | the output went off on a trip |
| `supply output went off` | the output went off otherwise, OUTPUT OFF among them |
| `no new supply reading for 1.5s` | `SERVO_TEST_STALE_MS` |
| `supply output did not come on` | not on 3000ms after the ON |
| `set point not read back in 3s` | the supply did not take a step's voltage |
| `step above the voltage cap` | a step above the cap in force: VOLTAGE MAX, or the input voltage of the PD mini less 0.7V |
| `above Stall threshold for 1s` | `SERVO_TEST_STALL_ABORT_MS` |
| `constant current for 1s` | the supply reported constant current for `SERVO_TEST_CC_ABORT_MS` |
| `no INA3221 window for 0.2s` | a run on the INA3221: `SERVO_TEST_WIN_STALE_MS` without a window that holds current and voltage. A pass 199ms after the last window leaves the run running, one at 200ms ends it |
| `INA3221 reset itself` | a run on the INA3221: the part's reset count moved |
| `INA3221 not answering` | a run on the INA3221: no SENSE read in 200ms shows the part online and identified on a bus that is not stuck |
| `INA3221 window without current` | a run on the INA3221: the newest window holds no current samples, or its number has stood for 200ms |
| `INA3221 set-up not held` | a run on the INA3221: the IOmcu stops holding the set-up, or SETUP has the INA3221 off |
| `INA3221 no longer the meter` | a run on the INA3221: the meter changed and the panel did not name the condition |
| `AS5600 not answering` | a run with AS5600 in use: the part has not answered for more than `SERVO_GAP_MAX_MS`, 300ms ([The output encoder](#the-output-encoder)) |
| `AS5600 dropped out twice in 10s` | a run with AS5600 in use: the part stopped answering less than `SERVO_GAP_EVERY_MS`, 10,000ms, after the start of the time before |
| `IMU not answering` | a run with ANGLE SOURCE IMU: no IMU reading for more than `SERVO_GAP_MAX_MS`, 300ms ([Angle source](#angle-source)) |
| `IMU dropped out twice in 10s` | a run with ANGLE SOURCE IMU: the IMU went silent less than `SERVO_GAP_EVERY_MS`, 10,000ms, after the start of the time before |
| `NODE not answering` | a run with ANGLE SOURCE NODE: no frame of the angle node for more than `SERVO_GAP_MAX_MS`, 300ms ([The angle node as the angle source](#the-angle-node-as-the-angle-source)) |
| `NODE dropped out twice in 10s` | a run with ANGLE SOURCE NODE: the node went silent less than `SERVO_GAP_EVERY_MS`, 10,000ms, after the start of the time before |

The six reasons of a run on the INA3221 are the conditions under which the
INA3221 is the rail's meter. Each ends the run at the first poll that finds
it: the INA3221's windows feed Stall threshold's stop, which a run always has (0.1A
to 5.0A, no OFF), so a run on the INA3221 gets no allowance for a gap of
its windows. The supply's reasons hold on either meter: its
state is read in every run.

A step is never asked above the cap: a run whose steps lie outside the
supply's range is refused at START, and a cap that comes down during a run
ends it before the step above it.

### Verdict

Over the voltage steps (the brown-out walk is reported, not judged), FAIL
when one of these holds:

- the highest idle current is above Idle current max;
- the highest holding current is above Holding current max;
- the longest travel time is above Travel time max, where the current's meter
  times travel (not the PD mini, and not the INA3221's windows);
- a reading after Settling time is above Stall threshold;
- a counted move was late: movement seen, no arrival within the window,
  3000ms plus the meter's lag.

Otherwise NOT MEASURABLE when a counted move was unseen, or when the
brown-out walk saw no movement at its first voltage, and PASS when neither
holds. A run of the brown-out walk alone that sees nothing reads NOT
MEASURABLE, not PASS. Its `Result` line then reads `no movement detected at
5.00V, the first voltage of the brown-out test`, and `Brown-out start` under
the limits gives the same voltage with NOT MEASURABLE. NOT MEASURABLE says the current could not show every move: a servo
moving under the threshold and one standing still read alike. The report's
`Result` line gives how many of the counted moves showed no movement, and
`Moves seen` how many were unseen. A servo that does not move reads NOT
MEASURABLE, not FAIL. With no move arrived there is no longest travel time,
and the `Travel time` line reads `longest --` and `not measured, no move
arrived`, on any meter.

A pass/fail limit of 0 is not checked; Stall threshold always is. A current is
compared by its magnitude and in whole mA: see
[Stall and constant current](#stall-and-constant-current).

### Files

A run uses the next run number in `USER/LOGS`, and the SD card's
own task writes its files there: `ATESTnnn.CSV`, one row per reading of the
run's meter, and with DUT's REPORT on, `ATESTnnn.TXT`. The number belongs to
one series with the limit runs' `LIMITnnn` files in that folder
([Logs](Screens-bench.md#logs)). With User logs OFF, read at the run's start,
the run writes no file and the result names `USER LOGS OFF`. TEST's READY
card shows User logs on its LOG row, `ON`, or `OFF` behind a dash; a tap there
switches and saves it, as SETUP > SD CARD does, and is refused while a
run or its start steps are under way. A run is
one CSV: the run log of a bench in ARMED writes no row while a run is under
way. Its time column steps over the run and its rows start again when the
run ends. A number carried by a
`ATESTnnn.TXT` alone, its CSV deleted on a computer, is taken all the same,
so no report is overwritten. A report whose name came to the card while its test
ran is not written; the band says
`Report not written: the card has a file of its name. Repeat the test for a report.`
The CSV is whole then, and the log viewer's DELETE on a run removes its
report with it. A run the card cannot
take says so on the band and on the result, `NOT RECORDED`. Rows the queue to
the card had no room for are counted in the report. From the run's start
until the card has closed its CSV and its report, the run counts as an open
log run, the time between the file's OPEN and its answer included: Wi-Fi
and an update wait for it, and the log viewer neither lists nor opens the
file still being written.

The CSV, semicolon-separated with a decimal point, as every log the bench
writes:

| Column | Unit | What it is |
| --- | --- | --- |
| `time (s)` | s | when the panel had the reading, from the run's start |
| `test` | | `STEP` or `BROWN-OUT` |
| `step` | | the step, 1 to n in the order run |
| `phase` | | `SET`, `SETTLE`, `IDLE`, `MOVE` or `HOLD` |
| `command (us)` | us | the pulse commanded |
| `position (us)` | us | the measured position; empty, as nothing measures it |
| `set (V)` | V | the step's voltage |
| `voltage (V)` | V | the meter's: at the supply's output, or the channel's mean bus voltage in the window |
| `limit (A)` | A | the current limit |
| `current (A)` | A | the meter's, signed: the supply's reading, or the window's mean |
| `power (W)` | W | voltage times current |
| `mode` | | the supply's: `CV`, `CC` or `OFF`. On the INA3221 the mode of the supply's last reading, empty before the first |
| `travel (ms)` | ms | on an arrival's row: that move's travel time |
| `angle (deg)` | deg | with an angle source in use: the horn's angle from the center count, from the newest reading taken at or before the row; empty when that reading is older than 500ms or there is none |
| `travel angle (ms)` | ms | with an angle source in use: on the row after a move settled, its travel time from the angle |
| `angle gap (ms)` | ms | with an angle source in use: on the first row at or after the reading that ended a gap of the part not answering, the gap's length; empty otherwise |
| `meter` | | `INA3221`, `PDMINI` or `MODEL`, on every row |
| `window` | | on the INA3221: the window's number, modulo 65536; a step of more than 1 is windows that never reached the run |
| `current max (A)` | A | on the INA3221: the window's highest 1ms sample |
| `current min (A)` | A | on the INA3221: its lowest |
| `voltage min (V)` | V | on the INA3221: the lowest bus voltage sample in the window |
| `clipped` | | on the INA3221: samples in the window at an end of the range, held at 255 |
| `angle source` | | with an angle source in use: its name, `AS5600`, `IMU X+` or `NODE X+`, on every row |
| `info` | | on the first row the run's description: DUT name, Run note, date, firmware, servo type, meter and angle source ([Logs](Screens-bench.md#logs)); on an aborted run's last row the key `end`; empty on every other row |

An aborted run's CSV ends with a row of its own: `time (s)` is the time of
the end, `info` the reason, `end=STOP` or `end=ERROR LIMIT`, and every other
cell is empty.

The six meter columns occupy positions 14 to 19 without angle data,
or 17 to 22 with angle data. When an angle source is in use, its name
follows in column 23. `info` is the last column, 20 or 24. On the PD mini and the model, the five columns
after `meter` are empty. Older files with fewer columns, 13 without
AS5600 or 15 or 21 with it, also open in the log viewer: the parser
identifies columns from their header names.

The report from the host suite's replay of an MG90S micro servo's run on
the bench with the PD mini (`test/host/fixtures/servo-mg90s.csv`), with
Travel time max set to 800ms:

```
RCBENCH SERVO TEST REPORT
Result:         PASS
Device:         MG90S
Firmware:       rcbench 0.24.2-rc5
Log:            .CSV with the same file number; one row per supply reading
Supply:         PD mini
Current:        PD mini
Voltage:        PD mini
Readings:       9.1/s taken by the supply; 9.1/s reached the test
Skipped:        0 readings the supply took never reached the test
Resolution:     one reading every 109ms; travel time can be overestimated by up to this interval
Lag:            about 300ms from a change of current to the reading that shows it
Repeats:        several consecutive readings can contain the same value
Travel times:   an upper bound, not checked against the limit
Const. current: 0 supply readings, longest stretch 0ms
Duration:       184.0s
Log rows:       1684 written, 0 lost to a full queue

SETTINGS IN FORCE
Type:           STANDARD PWM, center 1500us, 1000-2000us, trim +0us, reverse OFF
Frame rate:     50Hz
Can destroy:    none in force
HV servo:       OFF, no step above 6.0V
Ends:           1100us and 1900us (RANGE 80% of TRAVEL +/-90°)
Steps:          4.80V 6.00V
Brown-out:      from 5.00V down in 0.20V steps to 3.00V
Current limit:  2.00A
Timing:         settle 500ms, idle 1000ms, dwell 200ms (hold measured 600ms)
Length:         60s per step
Limits:         idle OFF, holding OFF, travel 800ms, stall 1.50A

RESULTS PER STEP (currents in mA, times in ms)
  Set  Meas     V                               Hold   Hold
    V     V   min   Idle Thresh Moving   Peak    low   high Travel Longest Moves Late Unseen
 4.80  4.80  4.80      4     20     37     65      1      1    861     989    41    0      0
 6.00  6.00  5.99      1     20     40     77      1      1    892     978    41    0      0
Thresh: movement threshold is max(0.020A, 3 x idle noise) relative to the level before the command.
Arrival: after a reading Thresh above the end's holding level, the first reading back within 0.05A of that level.
Late: moves with detected movement that did not arrive within 3300ms.
Unseen: moves with no movement seen; not timed, not counted late.

BROWN-OUT
Movement seen at every step down to 3.00V; lower not measured.
Movement seen: a current reading differs from the pre-move level by more than Thresh (0.023A at 3.00V).

AGAINST THE PASS/FAIL LIMITS
Idle current     highest 0.004A, limit OFF: not checked
Holding current  highest 0.001A, limit OFF: not checked
Travel time      longest 989ms, limit 800ms: upper bound, not checked against the limit
Stall threshold  highest 0.077A, limit 1.50A: PASS
Moves arrived    0 late: PASS
Moves seen       0 unseen: PASS
Brown-out start  movement seen at 5.00V: PASS

NOT MEASURED
Position: the horn position is not measured. All results are based on the supply's current.
Current peaks between two readings: the supply reports one value a reading.
Command delay from the panel to the pin; included in every travel time.
```

Every move is seen at the 0.020A threshold and arrives; the brown-out
walk replays the 5.00V response at every voltage, so it says nothing about
this servo below 5.00V. The same replay of a 1102HB digital servo, which
holds 0.015 to 0.029A and peaks at 0.039 to 0.044A, reads:

```
Result:         NOT MEASURABLE - no movement detected in the current for 25 of 46 counted moves
...
  Set  Meas     V                               Hold   Hold
    V     V   min   Idle Thresh Moving   Peak    low   high Travel Longest Moves Late Unseen
 4.80  4.80  4.79     15     20     25     37     28     15    687     772    22    0     13
 6.00  5.99  5.99      3     20     27     42     29     17    636     688    24    0     12
...
No movement seen at 5.00V, the first step: not measurable.
```

Its moves to the high end leave the low end's 0.028A and never pass it by
0.020A: all of them are unseen. Its moves to the low end are seen and
arrive. With the fixed threshold of 0.10A (firmware 0.13.0) the same servo reads FAIL
with all 34 counted moves late.

A run on the INA3221 has these lines in place of the PD mini's, here from
the host suite's modelled bench:

```
Log:            .CSV with the same file number; one row per INA3221 window
Supply:         PD mini
Current:        INA3221 0x40 CH1, shunt 100.0mΩ, range 1.638A
Voltage:        INA3221 0x40 CH1, load side of the shunt
Shunt:          voltage drop up to 0.164V at full current range; the set point is not raised to compensate
Readings:       20.0/s INA3221 windows completed; 20.0/s reached the test
Skipped:        0 windows the INA3221 closed never reached the test
Resolution:     one window every 50ms; travel time can be overestimated by up to two windows plus polling time
Lag:            about 50ms from a change of current to the reading that shows it
Travel times:   an upper bound, not checked against the limit
...
Position: the horn position is not measured. All results are based on current from the INA3221 channel named above.
Current between two 1ms samples of that channel: a window holds their mean, highest and lowest.
```

An aborted run reads `Result:
ABORTED - <reason>`. A step it cut short has a line under its own that
reads `(cut short)`; a step whose every counted move went unseen has one
that reads `NOT MEASURABLE`, both on one line for a step that is both. A
step it never reached reads `not run`. The step table's lines are at most
92 characters, the width of a row in the log viewer: currents in whole mA
take 6 characters each, and the headings take two lines. `Can destroy` names the red tag when a heli
type or a frame rate above 60Hz is in force. Every word of the report is
an entry of `shared/text/include/ui_text.def`, with its English and its
German, and the report is written in the interface language showing when
its run starts ([Interface language](Language.md)). The CSV is English in
every language.

### What is not measured

Three runs of 0.13.0 on the bench with the PD mini, from a tester: an MG90S micro servo, a 1102HB digital and an MS24
digital. The MS24, moving at 0.16 to 0.18A, passed. The MG90S and the
1102HB read FAIL, every move late, because firmware 0.13.0 fixed the
movement threshold at 0.10A; both servos moved. The host suite replays the MG90S's and the
1102HB's CSVs (`test/host/fixtures/`, trimmed) against the engine, and an
MS24-like case, the MG90S's currents times 3. The host suite
holds the engine to `servo_sim` and `supply_sim`, the SERVO screen driving
it, and the CSV read back by the log viewer's parser. Not measured: the PD
mini's averaging, and the command's delay to the pin.

`test_servo_test_win`, `test_servo_test_win_read` and `test_servo_test_win_chain` run the test on the INA3221 as meter on the host: the modelled INA3221 carries `servo_sim`'s current, the
IOmcu's schedule and pages turn it into windows, `sense_link` takes
each once and `servo_source` names the meter, beside a model of the PD mini
read every 104ms. Two recordings from a bench on 0.14.0 are replayed: an
MS24's whole CSV on the PD mini (`servo-ms24-pdmini.csv`), with its two
spells of constant current, and the bench log written beside it
(`servo-ms24-windows.csv`), which holds 1309 of the 3817 windows the
INA3221 closed and ends a run on the INA3221 at its first gap of more than
200ms: window 19804 is followed by 20409, 30.25s later. The run reads 50
windows and counts the 5 window numbers missing before that gap as skipped.
Not measured on a bench: a window's lag behind the horn, whether the 50ms
mean shows the moves of a servo that the PD mini does not, what the channel reads
with a servo on a stop, and the constant-current rule against a PD mini.

## The commanded position follows ARMED

The SERVO screen's commanded position changes only while the bench is ARMED,
which is while a pin follows it.

| Bench | Commanded position |
| --- | --- |
| SAFE | the position last driven; the dial, the rotary knob, CENTER and SWEEP are refused and nothing is sent |
| at the switch to ARMED | the surface's rest: the midpoint of the channel's endpoints, without TRIM |
| ARMED | what the dial, the knob, CENTER, a sweep or a run commands |

| TYPE | Endpoints | Value at the switch to ARMED |
| --- | --- | ---: |
| STANDARD PWM | 1000 to 2000us | 1500us |
| NARROW 760 | 660 to 860us | 760us |
| WIDE | 800 to 2200us | 1500us |
| HELI CYCLIC | 820 to 2220us | 1520us |

The rest is `outputs_role_rest()` in `shared/outputs/outputs.c`, the value
the IOmcu renders on a channel in ARMED that nobody commands, put through the
range the screen's commands carry. That range is centered on PULSE CENTER, so
a PULSE CENTER set off the middle of PULSE MIN and MAX is the value at the
switch to ARMED. TRIM moves commanded positions and not the rest: with TRIM +20 the switch to ARMED
shows 1500us and a position at 0deg is 1520us.

A sweep ends at a switch to SAFE and its last drawn position stays on screen; no
position of it is sent after the switch to SAFE. The controls, one by one:
[Screens](Screens-bench.md#servo).

The panel centers the surfaces before it switches to ARMED and the screen shows
the rest when the bench reports ARMED; the time between the two on a bench
is not measured.

## ARM switches the supply on LIVE, SWEEP and RUDDER

LIVE, SWEEP and RUDDER show READY rows in the output card's place: PORT,
SUPPLY and ARM, on LIVE ZERO and on RUDDER ANGLE and ZERO between PORT and
SUPPLY ([Screens](Screens-bench.md#servo)). The rows are `shared/ui/servo_run/servo_drive_ready.c`.
A tap on RUDDER's ANGLE row opens the [ANGLE SOURCE list](#angle-source)
on a SAFE bench, with a reading or without.
ARM's 2s hold switches on what the servo needs and reads off, then arms,
in steps 1 to 4 of the [start sequence](#auto-end-points):

| Part | ARM switches it on where | ARM leaves it off where |
| --- | --- | --- |
| PORT PWM | the target is a PROG PORT and the setting is OFF | a programming port holds the port |
| PROG 5V | the rbmod carrier's programming port is the target | a programming port holds the 5V, or the 5V is not read: the row is red |
| PD mini's output | a PD mini answers and feeds the servo | its set point is past 6.0V: only OUTPUT ON's HV warning switches it on, and the red SUPPLY row opens that warning on a tap. An INA3221 reads the rail at 3.0V or more with the PD mini off: the rail is fed from elsewhere. A programming port holds the PD mini |

Where every part reads on already, the hold arms at once. A failed step
names itself in the alert band and switches every output off. On these
screens DISARM, STOP, an error and a lost link switch the bench to SAFE,
PROG 5V and the PD mini's output off. A leave switches to SAFE and the PD
mini off; PROG 5V stays on between SERVO screens and goes off when SERVO
is left.

Without an INA3221 window on the rail nothing reads it: ARM switches the
PD mini on beside a rail another supply feeds.

A row whose text is longer than its 20 cells shows the text's tag, and a
tap on the row names the whole text in the alert band:

| Row | Text | Tag |
| --- | --- | --- |
| PROG 5V | `A programmer holds a PROG port and its 5V. Tap LEAVE there first.` | `LOCKED` |
| PD MINI | `Servo programming holds the supply: tap LEAVE there first.`, the same for ESC programming | `SERVO PROGRAMMING`, `ESC PROGRAMMING` |
| ANGLE | `NO ANGLE: CHECK THE SOURCE'S WIRES OR LINK` | `NO READING` |
| ZERO | `SET ZERO WITH THE SURFACE AT NEUTRAL` | `ZERO NOT SET` |
| ARM | `Cannot switch to ARMED: the servo programmer holds a port. Open it on SERVO, tap LEAVE.`, the pin of the ESC programmer | `SERVO PROGRAMMING`, `ESC PROGRAMMING` |
| PORT | `PINS NOT READ`, in German `PINS NICHT AUSGELESEN`, 21 cells | the line; in German `NICHT AUSGELESEN` |

### SET V, SET A and the plot

Under the READY rows of LIVE, SWEEP and RUDDER the SET row holds the PD
mini's set points and the supply's plot
([Screens](Screens-bench.md#servo)):

| Part | Does | Limits |
| --- | --- | --- |
| SET V, SET A | a tap opens SUPPLY's VOLTAGE or CURRENT LIMIT keypad; OK puts the value on SUPPLY | SUPPLY's caps narrowed by its OUTPUT LIMITS. With the output live and OPTIONS, CONFIRM WHILE ON, Confirm keypad ON, SUPPLY's question first, ARMED or SAFE. A voltage raised past 6.0V: the HV warning's 2s hold first. Refused, the reason in the alert band, while a programming port holds the PD mini |
| plot | voltage, current and power of what feeds the servo, the last 9.0s, 180 x 48px, under a legend `5.02V  0.120A  0.60W` | the plot every function screen shows ([Screens](Screens-bench.md#servo)): KST and HITEC under their READY rows, TEST under SUPPLY's caps, LIMIT RUN under its state lines, RUDDER AUTO right of ZERO and RESET MAX |

On the rbmod carrier's programming port the servo runs from the fixed
PROG 5V. The row reads `PROG 5V` over `5V FIXED` in place of SET V and
SET A and takes no press. The plot and the rail line read the INA3221
channel that watches the PROG 5V (the carrier's 0x40 CH3), one point per
50ms window. Without a window of that channel the rail line reads
`PROG 5V NO READING` and `--V  --A`, the plot takes no point, and the PD
mini's values never stand in. OUTPUT ON stays SUPPLY's: on these screens ARM's
2s hold switches the supply on.

## Rudder deflection

### Purpose

RUDDER drives one servo and shows how far the surface it moves is
deflected: in degrees from a zero and, with the surface's length entered,
in mm at the trailing edge. It answers "how many mm does this rudder throw"
without a ruler at the model. The geometry is `shared/servo/servo_rudder.c`;
the screen is `shared/ui/servo_run/servo_rudder_panel.c`.

### Method

- The angle is the one LIVE's MEASURED reading takes, from the source
  ANGLE SOURCE names: the AS5600 output encoder's in degrees from its ENC
  CENTER, or the IMU's or the angle node's in AS5600 counts from count 0;
  negated with REVERSE. The first state line names the source, `AS5600`,
  `IMU X+` with the IMU's AXIS and SIGN, or `NODE X+` with NODE AXIS and
  NODE SIGN.
- ZERO stores its reference relative to the source's raw count 0. Changing
  ENC CENTER afterwards therefore leaves the measured deflection unchanged. Another ANGLE SOURCE, the IMU's other AXIS,
  SIGN or algorithm, a ZERO or CLEAR ZERO in SETUP > WIRELESS > IMU,
  another NODE AXIS or NODE SIGN, or a ZERO, CLEAR ZERO or unbind of the
  angle node, drops the zero and MAX: the screen reads as before ZERO.
- A zero on the AS5600 survives a restart. ZERO saves it (settings
  `rud_zero` and `rud_zero_key`), and at the start it comes back while
  the AS5600 is ANGLE SOURCE; MAX does not. Another ANGLE SOURCE in the
  settings drops the saved zero too, so a change back needs a new ZERO.
- A zero on the IMU or on the angle node lasts until the restart and is
  never saved. The IMU's
  BLE (Bluetooth Low Energy) link is not authenticated
  ([IMU](IMU.md#the-link), [Release signatures](ReleaseSignatures.md)): a device in the sensor's place
  at ZERO must not leave a zero that outlives the session.
- A zero and MAX taken with the angle node are gone after a RUDDER AUTO run of a
  plane's batch: take ZERO again.
- ZERO takes the current angle as the surface's neutral. The deflection is the
  angle from it, wrapped to -180 up to 180°. Before ZERO the deflection is
  the angle itself.
- LENGTH L is the surface from its hinge line to its trailing edge, 0 or
  10 to 500mm (setting `rud_len_mm`, 0 = not set). The travel is
  L x sin(deflection): the trailing edge's distance from the neutral plane,
  what a ruler held upright at the trailing edge reads. At 30° a 100mm
  surface reads 50.0mm; the arc L x deflection would read 52.4mm.
- MAX holds the largest deflection each side, from every reading on show,
  on RUDDER and RUDDER AUTO. ZERO and RESET MAX clear it.
- The side view right of the state lines draws the surface in section,
  leading edge on the left: a grey fixed surface, the hinge, and the flap
  as a cyan wedge at the deflection shown. Positive deflection draws the
  trailing edge up, so the drawing reads as the TRAILING EDGE sign. The
  flap is 62px long in an area of 190 x 152px; ticks mark 0, ±30, ±60 and
  ±90°, dashed lines the MAX of each side and, in AUTO's box, the two
  targets in amber. A deflection beyond ±90° is drawn at ±90°; the
  numbers stay as they are. Without a reading the flap lies dim on the
  neutral line. The drawing is `shared/ui/servo_run/servo_rudder_flap.c`.
- 1000us and 2000us command those pulses as angles of the type in force,
  held to TRAVEL and the type's pulse range; CENTER commands PULSE CENTER
  plus TRIM. All three and the rotary knob act only while the bench is
  ARMED. The PORT button and the READY card's PORT row name the pin they
  drive.
- -10us and +10us move the commanded pulse 10us (`RUD_STEP_US`) from the
  commanded pulse, about 0.9° on a servo with 11us a degree. At SPEED
  under 100% the commanded pulse can lead the horn. They sit right of
  RESET MAX, x 358 to 433 and 443 to 518, y 240 to 288, 75 x 48px each,
  while SETUP > PANEL's Rotary knob is OFF or the MT6701 at 0x06 did not
  answer its last poll; a knob that answers hides them. The MT6701 reports
  no magnet status over I2C, so a sensor that answers with no magnet over it
  counts as a knob that answers: the keys stay hidden, and Rotary knob OFF
  brings them back. A press steps once;
  a hold repeats after 0.45s at 8 steps a second and from 2.25s at 30, the
  repeat of the programmers' `-` and `+` keys. A hold stops at TRAVEL or
  at PULSE MIN or MAX, whichever comes first. On a type whose pulse range
  reaches past 1000 to 2000us, WIDE or HELI CYCLIC, that is past the pulse
  1000us or 2000us drives: -10us held at TRAVEL 90 on WIDE ends at 800us.
  The pulse stays after the release. They act only
  while ARMED and are drawn as the drive buttons: green while ARMED, grey
  while SAFE. The knob's last poll is read every frame; a poll it misses
  shows the keys until the next one answers, 100ms later at the soonest.

| Reading | Resolution | Range |
| --- | --- | --- |
| DEFLECTION | AS5600: 0.1° shown, 4096 counts a turn, 0.088°; IMU: 0.01° shown, the degrees as read | AS5600: -180.0 to +179.9°; IMU: -180.00 to +180.00° |
| TRAILING EDGE | 0.1mm shown | -500.0 to +500.0mm |

### Travel used on RUDDER

TRAVEL USED under the state lines tells how much of the servo's travel
the deflection wanted uses. It is for a servo that is not programmed: the
travel is the one from 1000us to 2000us, as it is. Nothing is written.

![TRAVEL USED on RUDDER: the surface goes 45° both ways and 20° are wanted, 44%](img/servo-rudder-travel.png)

1. Tap ZERO with the surface at neutral.
2. Hold ARM, tap 1000us, then 2000us. MAX takes both ends.
3. Tap TRAVEL USED. TARGET - and TARGET + take LENGTH's row: the deflection
   wanted each way, 0.5 to 90.0°. A tap opens the keypad. They are RUDDER
   AUTO's targets too, `rud_defl_lo` for - and `rud_defl_hi` for +.
4. Change one lever as shown, tap RESET MAX and drive both ends again.

The figures are those of [Travel used](#travel-used), with MAX as the
angle of the full travel and a MARGIN of 0%. 1000us, CENTER, 2000us, ZERO and
RESET MAX stay; BACK, right of RESET MAX, closes the view. Before ZERO the
view reads `NO ZERO SET: TAP ZERO AT CENTER`, before both ends are driven `DRIVE 1000us AND
2000us`.

### Limits

- The AS5600 measures the servo output shaft. A linkage between horn and
  surface makes the surface's deflection differ from the shaft's; the
  difference is not measured. The IMU measures what it is fixed to.
- The deflection is not filtered: a reading's noise shows in its tenths and
  can raise MAX by it. The AS5600's noise on the bench is not measured.
- REVERSE changes the sign shown and keeps the zero; MAX keeps each side as
  the sensor saw it, so the sides swap on the screen with REVERSE.

## AUTO end points

### Purpose

AUTO, on the RUDDER AUTO screen of its own, programs a KST, Chaservo or
Hitec servo's end points so that 1000us and 2000us reach the deflection entered
for each side, measured on the angle source. It closes the loop on the
surface's angle in place of the throw a radio's end points are set to by
eye. On a KST or Chaservo servo MARGIN lies in the pulse length: the
servo's pulse range runs past 1000us and 2000us, so a radio at full stick
plus trim, past 2000us, still moves the surface. The run is `shared/servo/servo_rudder_auto.c`,
its step on the bench `shared/ui/servo_run/servo_rudder_auto_run.c`; the screen is
`shared/ui/servo_run/servo_rudder_auto_panel.c`, its READY card
`shared/ui/servo_run/servo_rudder_auto_ready.c` and `shared/ui/servo_run/servo_ready.c`. AUTO trusts the angle source: with
ANGLE SOURCE IMU or NODE it takes the angles the Bluetooth link delivers,
and that link is not authenticated ([Release signatures](ReleaseSignatures.md), the Bluetooth IMU and
the angle node).

### Running it

![RUDDER AUTO on the rbmod carrier, SAFE: PROG 5V, PORT PWM and ARM with an arrow, the hold offered](img/servo-rudder-auto-rbmod.png)

- The left card holds the readout, TARGET 1000us and TARGET 2000us,
  MARGIN and TOLERANCE, ZERO and RESET MAX, the side view and five state
  lines. The side view adds TARGET 1000us on the negative side and TARGET
  2000us on the positive one, each on the side the last run measured it
  on. While the run runs, ZERO and RESET MAX are refused and drawn dimmed,
  so the run measures from the zero it started with, and the rotary knob
  moves nothing.
- TARGET 1000us and TARGET 2000us: the deflection each side is to reach,
  0.5 to 90.0° in steps of 0.5°, 20.0° (settings `rud_defl_lo`,
  `rud_defl_hi`). With LENGTH set the row shows the trailing edge's mm
  beside the degrees. MARGIN: 0 to 50%, 10% (`rud_margin`), KST/Chaservo
  only (below). TOLERANCE: 0.1 to 5.0°, 0.5° (`rud_tol`). A tap opens the
  keypad. The same four,
  SERVO, SERVO PULSES, ANGLE SOURCE, CURRENT, Wait before PWM, DUT name,
  Run note and User logs are in OPTIONS. CURRENT is SUPPLY's SET A, as on LIMIT
  RUN ([The run's current limit](#the-runs-current-limit)); Wait before
  PWM is the KST programmer's wait the run's LEAVE sends. DUT name and Run
  note are the hub's, User logs SETUP > SD CARD's; the READY card has no room for a LOG
  row.
- The goal of a side, at 1000us and 2000us, is its target: TARGET 20.0°
  is measured and programmed as 20.0° at 2000us, whatever MARGIN reads.
- MARGIN p% widens each side of the servo's pulse range by p% of that
  side's span from the servo's NEUTRAL N, as read in the read session:

  ```text
  PULSE LOWER = 1000us - (N - 1000us) x p/100
  PULSE UPPER = 2000us + (2000us - N) x p/100
  ```

  By the linear map from N each end then reaches TARGET x (1 + MARGIN):
  22.0° for 20.0° at 10%. At N 1500us the range is 950 to 2050us at 10%
  and 750 to 2250us at 50%. At N 1640us, the KST's highest NEUTRAL, it is
  936 to 2036us at 10% and 680 to 2180us at 50%; at N 1360us, the lowest,
  964 to 2064us at 10% and 820 to 2320us at 50%. Over N 1360 to 1640us
  and MARGIN 0 to 50% PULSE LOWER and PULSE UPPER stay within 680 to
  2320us, inside the registers' 500 to 2500us (`kst_limits.h`,
  KST_PULSE_RAW_MIN, KST_PULSE_RAW_MAX). A read NEUTRAL outside 1360 to
  1640us, the KST's own NEUTRAL range (KST_NEUTRAL_RAW_MIN,
  KST_NEUTRAL_RAW_MAX), ends the run at the read as FAIL with `NEUTRAL
  outside 1360-1640us`, before any write. The KST holds its pulses in
  0.8us steps (`kst_reg.c`, CONV_PULSE), so the run writes each end
  rounded toward the center: 950.4us and 2049.6us at N 1500us and 10%,
  750.4us and 2249.6us at 50%, 1000.0us and 2000.0us at 0% at any N
  (`servo_rauto_kst_pulses()`). The limit search drives the servo out to
  the margin's range from the read NEUTRAL, 950us and 2050us at N 1500us
  and 10%, 936us and 2036us at N 1640us, and records the angle on the way;
  every measure after it drives 1000us, 2000us and PULSE CENTER only. The
  extended ends are not judged against a goal.
- SERVO PULSES is LIMIT RUN's setting and has no effect on AUTO. AUTO
  writes the margin's range on a KST or Chaservo servo whatever SERVO
  PULSES reads: at MARGIN 0% that is 1000.0 to 2000.0us, the range of
  SERVO PULSES at 1000-2000; at MARGIN p% it is 1000-2000 with each side
  widened by p% of its span from NEUTRAL.
- The bench's PULSE MIN and PULSE MAX: where they are narrower than the
  margin's range, the run widens them to it once the servo holds the
  margin's pulses, read so in the read session or read back after the
  pulse write. The margin's range is the servo's pulses in whole us,
  PULSE LOWER floored and PULSE UPPER ceiled. It never narrows them: a
  side already wider keeps its value. PULSE MIN and MAX 1000 to 2000us at
  N 1500us and 10% become 950 to 2050us; 900 to 2000us become 900 to
  2050us; at N 1640us and 50% 1000 to 2000us become 680 to 2180us. The change goes into force when the run
  ends, with the bench SAFE, and lasts for the session as every change of
  the servo profile does: the profile is not kept in NVS (non-volatile
  storage), and a restart sets STANDARD PWM, 1000 to 2000us. The report
  names it
  (`Bench pulses:   PULSE MIN/MAX 1000-2000 -> 950-2050us, for the
  session`), and so does the third state line after the run with the
  range in force, `REPORT RUDDR007.TXT, MIN/MAX 950-2050us`, one row of
  40 cells in English and German. A pulse write cut
  off by an end, or read back with other pulses or another NEUTRAL than
  the read's, ends the run and widens nothing. With the
  wider range LIMIT RUN at KEEP takes the servo's pulses (`servo pulses
  outside MIN/MAX` is the refusal otherwise), and LIVE drives up to 2050us.
- What a KST or Chaservo servo does with a pulse outside its PULSE LOWER to
  PULSE UPPER is not documented and not measured. In this run only the
  search's outermost steps, 950us and 2050us at N 1500us and 10%, lie past
  them, by the rounding below. The servo's range, rounded toward the center, lies inside the
  widened PULSE MIN and MAX by at most 0.8us at each end (0.4us at N
  1500us and 10%), so LIVE at PULSE MIN or MAX sends a pulse up to that
  far past PULSE LOWER or PULSE UPPER, at most the KST's 0.8us step.
- On a Hitec servo (HITEC D SERIES, HITEC CLASSIC) MARGIN is 0%: the servo
  has no pulse registers, and the run sets LEFT END and RIGHT END only.
  With SERVO at a Hitec entry the card's MARGIN reads `MARGIN 0%`, drawn
  dimmed; a tap names `MARGIN ONLY WITH KST/CHASERVO: SET IT TO 0` in the alert band and
  opens no keypad. The OPTIONS list's MARGIN row reads 0% and is locked
  with `KST and Chaservo servos only`. The stored `rud_margin` stays as
  set and applies again with SERVO at KST/CHASERVO. The run aims 1000us
  and 2000us at the targets, and the report reads `Margin:         0%:
  KST/Chaservo only, a Hitec servo has no pulse registers`.
- Each target must exceed 2 x TOLERANCE, by 0.001° or more: a measure
  within TOLERANCE of such a goal lies at least TOLERANCE from the zero
  and gives its side a direction. MARGIN does not count. With a smaller
  target the hold is refused before a part is switched, the left card's
  first line and the alert band read `RAISE THE TARGETS ABOVE 2 x TOLERANCE`, and
  READY's first line `1 MISSING: TAP TOLERANCE`. No READY row is red for it. TARGET 1.0° against TOLERANCE 0.5° is
  refused at every MARGIN; TOLERANCE 0.4° starts.
- The READY card in the output card's place, 380 x 374px: one row per
  check of the start, 30px each, a
  [sign](Screens-bench.md#the-signs-of-a-ready-row), the label and the state. A row's state holds 20 cells: a
  gate text longer than that shows a tag of its own, `YAW REFUSED` for
  `IMU YAW DRIFTS: TURN IT, SET IMU AXIS X OR Y`, and the alert band and a tap on the
  row name the whole text. The tags are one table, `k_tags` in
  `shared/ui/servo_run/servo_ready_tag.c`, for every READY card; `test_servo_ready_tags`
  and `test_servo_node_tags` hold every text that can reach a row to 20
  cells after its tag, in English and German. On a servo node port the tag
  leaves the port's name out: `NODE NOT SAFE` for `NODE S1: THE SERVO NODE IS ARMED. DISARM FIRST`. The port line is the PORT button's in 20 cells: `PORT 1
  GPIO 13 PWM OFF` reads `PROG PORT 1 PWM OFF`, and SERVO PWM outputs name
  the pins that fit and the count of the rest. The supply row reads as LIMIT RUN's: PD MINI
  `ON 5.0V 2.00A` with SUPPLY's SET A where a PD mini feeds the servo. The
  rail line under the rows names the meter the run reads with its volts
  and amps.
- A tap on PORT opens the PORT choice; on SERVO the SERVO choice,
  KST/CHASERVO, HITEC D SERIES and HITEC CLASSIC over the left column; on
  RANGE the servo profile, the hub's list, with PULSE MIN in view, on a
  SAFE bench only; on
  ANGLE the [ANGLE SOURCE list](#angle-source), red or not; on a red ZERO
  with a reading it takes the zero; on a red METER it opens SETUP >
  SENSORS on the INA3221 part whose channel watches the tester's target (else the first
  part fitted); on a red PD MINI with `PD MINI: 5.0V OUTSIDE ITS LIMITS` it
  opens SUPPLY's settings at OUTPUT LIMITS; on a PD MINI without a cross it
  opens SET A's keypad. A tap on another red or grey row names it in the
  alert band, `LABEL: reason`.
- HOLD 2s: ARM + START in the footer's middle slot, 328 x 48px, green
  while no row is red. It fires the start sequence
  (`shared/servo/servo_start_seq.c`, shared with the limit run and the
  automatic test). The hold fades from green to amber and flashes 300ms
  as it fires.
- The six lines: the sequence's step, as `START, STEP 3 OF 5:
  READ-BACK`, or the limit search's pulse and its step of both sides', as
  `SEARCH 1230us: STEP 28 OF 100`, or the run's step, as `SETTLE 2000us:
  WRITE 1/8, SESSIONS 2`, or the failure of the last sequence, or the first red row's reason,
  or the pulse range the run leaves the servo with and its ends by the
  linear map, `PULSES 950-2050us: 22.0°, 22.0°`, 950us first (Hitec:
  `PULSES 1000-2000us: 20.0°, 20.0°`); the result, `PASS: 150>92, 150>92` with each end point's
  value before and after, or `FAIL: reason`; the servo the run programs,
  `SERVO KST/CHASERVO` or `SERVO HITEC D SERIES`, while it runs and before
  the first run; then the report's file, or `RESTORE: KST001` after a FAIL or an abort that wrote, or
  that cut off a write on its way, which may have landed, followed by the
  bench's PULSE MIN and MAX where the run widened them; the limit search's
  ends from its start on, `LOW END 995us, HIGH END FREE`: the end in us
  where the side bound, FREE where it reached the margin's end free, `-`
  for a side not searched yet; the verify pass,
  once its first measure is in, `VERIFY +0.03°, -0.02°, CENTER +0.05°`:
  1000us, 2000us and the center, each end from its target, the center
  from the zero, `-` for one not measured yet. It turns red at the first one outside the
  tolerance and green once all three are within; after a PASS, whether the
  servo has power ([The servo's power after a run](#the-servos-power-after-a-run)).
- The servo is the SERVO row: RUDDER AUTO's own saved setting
  (`rauto_family`), KST/CHASERVO, HITEC D SERIES or HITEC CLASSIC, apart
  from LIMIT RUN's. The card's SERVO choice and the OPTIONS list's SERVO
  row set it; nothing else does. With HITEC D SERIES the list shows Hitec
  D receive under SERVO. On a Hitec servo the end points are LEFT END and RIGHT END in the units
  of [Hitec servos](#hitec-servos), the read session writes no pulses, and
  a D series servo needs no PD mini.

The start sequence, each step a state line and the hold's label:

| Step | Does | Ends with |
| --- | --- | --- |
| FAILSAFE CLEAR | CLEAR to the IOmcu, where STATUS shows FAULT 01 and not FAULT 10 at the hold: the write ARM makes before it arms, with the bench SAFE ([Arm latch](Safety.md#arm-latch)). Shown as step 1 only then | FAULT 01 clear within 500ms; still set at 500ms fails the step |
| 1 PORT PWM | PORT PWM ON, saved, where the target is a PROG PORT and the setting is OFF | at once |
| 2 PROG 5V or PD MINI | PROG 5V ON on the rbmod carrier's port; the PD mini's OUTPUT ON where it feeds the servo, at SUPPLY's SET V and SET A, SET V the 5.0V START set | at once |
| 3 READ-BACK | waits until PROG 5V or the PD mini's output reads back ON, the PD mini's reading at 5.0V, then PORT PWM's bit on the IOmcu (the panel sets it only while SAFE; the pulse itself runs only while ARMED), then for an INA3221 window that began after both. The rows are judged on that window. A rail read low (`SERVO SUPPLY BELOW 3.0V OR NOT READ: SWITCH IT ON`, `TOO LITTLE TO PROGRAM: SET THE SERVO SUPPLY TO 4.8V+`) is judged on each later window until the 1000ms are up, as the supply's output rises after it reads ON; every other red row fails the step on the first | 1000ms from step 2 for all three; a part that does not read back fails the step, and so does one that reads back only after the 1000ms, or a rail still low at 1000ms |
| 4 ARM | ARM, where the bench is SAFE | ARMED within 500ms; an ARMED read only after the 500ms fails the step |
| 5 START | the run starts on the gate of the table below | at once |

A part that reads ON already is not asked again: a bench set up by hand
runs the same steps. A failed step names itself in the alert band and on
the first line, `PROG 5V FAILED: NO ANSWER IN 1000ms. CHECK THE CAN CABLE, HOLD AGAIN`, `ARM FAILED: NOT ARMED IN 500ms. HOLD AGAIN`, `FAILSAFE CLEAR FAILED: STILL STOPPED AFTER 500ms. PRESS STOP, THEN HOLD IT 2s`,
`The supply stays off: the IOmcu is still stopped from before. Press STOP, then hold it 2s.` at once where a FAULT 01 read after the supply's ON refuses
PROG 5V or the PD mini, `The supply stays off: no heartbeat (FAULT 10). Check stop button and heartbeat wire.` at once where FAULT 10 does,
`The supply stays off: HWSTOP. Release the stop button or check its wire.` where the band shows it as HWSTOP, `<step> FAILED: <reason>` for a row that turns red on
the way, `<step> FAILED: ERROR LIMIT` for an error of the bench by its site,
`<step> FAILED: STOP` for a tap on the hold, a STOP or a touch
loss. The failure's band goes when the screen is left. A red row names
the step of its own part: a supply row names PROG 5V or PD MINI, `PROG 5V FAILED: TOO LITTLE TO PROGRAM: SET THE SERVO SUPPLY TO 4.8V+` for a
rail that stays low for the read-back's 1000ms after the 5V reads back ON; PORT PWM's row names PORT
PWM; ARM's names ARM. Every failure asks DISARM, PROG 5V OFF and the PD mini's OUTPUT OFF:
the bench ends SAFE with every output off. Leaving RUDDER AUTO during the
sequence ends it as any leave does: SAFE, and the PROG 5V kept for another
SERVO screen until SERVO is left. While the sequence runs the hold reads
the step in amber, and a press on it stops them whatever is open over the
screen; while the run runs it reads STOP RUN in red, and a press ends the
run on the press. During the steps the left card's rows, OPTIONS, PORT and
the READY card take no press. The run starts on the settings as they read
when the hold fired. PORT PWM stays ON after a failure, and the IOmcu's bit
with it: the bench ends SAFE, and the port sends no pulse until the next
ARM. The 1000ms and 500ms are constants in `servo_start_seq.h`,
host-tested at 900ms and 1100ms and at 400ms and 600ms
(`test_servo_start_seq`). On the screen a PROG 5V read back at 800ms
starts the run and one at 1100ms fails (`test_servo_rauto_seq`): a read-back
at 900ms leaves too little of the 1000ms for the port's bit and a 50ms
window after it.

The rows are the checks of the start gate, `rauto_blocked()`
(`shared/ui/servo_run/servo_rudder_auto_ready.c`), in the gate's order; each text
belongs to one row (`test_servo_ready`). A row is red, and the hold grey,
while:

| Row | Condition | Text | Tag |
| --- | --- | --- | --- |
| PORT | PORT is the bench's outputs, or the output is otherwise not the programming port | `AUTO PROGRAMS A SERVO ON THE PROG PORT`. Named before the meter: on the rbmod carrier the outputs have no channel watching them until one is bound as SERVO PWM | `NO PROG PORT` |
| METER | the meter is not set up for the servo's current, offline or without windows | the limit run's line | the limit run's tag |
| PROGRAMMER | a programmer session holds the port, or the programmer is not in PWM | `SERVO PROGRAMMING HOLDS THE PORT: LEAVE IT FIRST`, `A PROGRAMMER HOLDS THE PORT: TAP LEAVE THERE FIRST` | `SERVO PROGRAMMING`, `NOT IN PWM MODE` |
| PROG 5V, PD MINI, SUPPLY | ARMED with the PROG 5V off, a port holding it; a rail under 4.8V without a PD mini; no PD mini or PROG 5V to cycle a KST/Chaservo or classic Hitec servo's supply; SUPPLY's permitted range leaving out the run's 5.0V | the limit run's line; `PD MINI: 5.0V OUTSIDE ITS LIMITS` for the range, where a tap on the row opens SUPPLY's settings at OUTPUT LIMITS. START sets the PD mini to 5.0V ([The run's 5.0V](#the-runs-50v)). PROG 5V is a fixed 5V and has no set point | the limit run's tag; `5.0V OUTSIDE LIMITS` |
| PORT PWM | ARMED with the port's pulse off | `PORT PWM OFF: DISARM, SWITCH IT ON IN OUTPUTS`, `PORT PWM ON, WAITING FOR SAFE: DISARM, THEN ARM` | `PORT PWM OFF: DISARM`, `WAITING FOR SAFE` |
| RANGE | PULSE MIN is above 1000us, PULSE MAX below 2000us, or PULSE CENTER is not strictly between 1000us and 2000us | `SET PULSE MIN TO 1000 AND PULSE MAX TO 2000us` | `NEEDS 1000-2000us` |
| RANGE | the range the search's commands carry, PULSE MIN to MAX widened to the margin's for every NEUTRAL from 1360us to 1640us and symmetric about PULSE CENTER (`servo_rauto_cmd_range()`), reaches past 2500us or below 400us, the bounds a command can name (LINK_CC_CEILING_US, LINK_CC_FLOOR_US). PULSE CENTER 1750us at MARGIN 10% gives 936-2564us | `MARGIN RANGE PAST 2500us`, `MARGIN RANGE BELOW 400us` | `PAST 2500us`, `BELOW 400us` |
| RANGE | the profile's FRAME RATE leaves less than its pause after the highest pulse of that range: 1000us on STANDARD PWM, NARROW 760 and WIDE, 500us on the heli profiles, the rule FRAME RATE is held to (`max_rate_for()`). STANDARD PWM at 333Hz and MARGIN 50%: 2320us for a NEUTRAL of 1360us, 301Hz or less. The rate is not changed; the run leaves it as set | `MARGIN: LOWER FRAME RATE TO 301Hz OR LESS` | `NEEDS 301Hz` |
| ANGLE | the IMU's AXIS Z (yaw), in 6-AXIS and in 9-AXIS: on a BWT901CL yaw drifts 2.4° in 100s in 6-AXIS and settles 38° off in 9-AXIS, against the 0.5° tolerance. A tap opens the IMU YAW list, `USE IMU AXIS X (ROLL)`, `USE IMU AXIS Y (PITCH)`, for a sensor turned 90° so the hinge is its X or Y; a pick writes the setting and saves it ([IMU](IMU.md#the-link)) | `IMU YAW DRIFTS: TURN IT, SET IMU AXIS X OR Y` | `YAW REFUSED` |
| ANGLE | ANGLE SOURCE NODE: ANGLE NODE OFF, or the node not bound, not linked or its link lost | `NODE NOT LINKED: SWITCH IT ON AND BIND IT` | `NODE NOT LINKED` |
| ANGLE | ANGLE SOURCE NODE: the node flags the hinge of NODE AXIS too steep, its gravity component under 0.50g | `LAY THE MODEL SO THE HINGE IS LEVEL` | `HINGE TOO STEEP` |
| ANGLE | ANGLE SOURCE NODE: the node is not calibrated, an offset of up to 100mg | `NODE NOT CALIBRATED: CALIBRATE IT ON ITS SCREEN` | `NODE NOT CALIBRATED` |
| ANGLE | the angle source gives no reading | `NO ANGLE: CHECK THE SOURCE'S WIRES OR LINK` | `NO READING` |
| ZERO | ZERO is not taken | `SET ZERO WITH THE SURFACE AT NEUTRAL` | `ZERO NOT SET` |
| ARM | another run runs, or a report is still being written | the run's line, as on TEST | `TEST RUNNING`, `WRITING REPORT`; `LIMIT RUN IS RUNNING` whole |

A row with a text that refuses reads red even when another of its texts
is one the hold does: a report still being written shows on ARM in red,
not `START ARMS`.

An arrow on a SAFE bench, done by the hold: `PROG 5V OFF: START SWITCHES IT
ON` (PROG 5V), `PROGRAMMING: PD MINI OUTPUT OFF` (PD MINI, only
while the INA3221 reads the rail under 3.0V: a rail that reads more with
the output off is fed from elsewhere, and the row is red),
`PORT PWM OFF: SWITCH IT ON IN OUTPUTS` and `PORT PWM ON, WAITING FOR
SAFE: DISARM, THEN ARM` (PORT PWM), and `ARM FIRST` (ARM, also while
ARMED is asked).

### Method

- Every move, the approach, the measure, the verify pass and the way back to
  PULSE CENTER, goes by [the ramp](#the-ramp-of-a-runs-moves) of LIMIT RUN,
  500us in 1.0s at every MARGIN. A time counted from a command below counts from the ramp's
  last pulse. A PASS ends 200ms after the return to PULSE CENTER; a STOP on
  that way keeps the PASS, and a lost angle source ends nothing there. An
  angle node is clipped on after an ARM with the surface free, by the steps
  named there.
- The read session: the servo held at PULSE CENTER for 1000ms, SAFE asked,
  CONNECT and the read; for KST/Chaservo only, PULSE LOWER and PULSE UPPER
  are set to the margin's range from the read NEUTRAL if they differ,
  950.4us and 2049.6us at N 1500us and 10%; then LEAVE and a request for
  ARMED.
- The limit search (phase SEARCH,
  `shared/servo/servo_rudder_auto_search.c`), in every run, before any
  other pulse: LIMIT RUN's search (`shared/servo/servo_limit.c`) on the
  1000us side, then on the 2000us side. Each side starts at PULSE CENTER,
  held 1000ms, and steps out 10us at a time to the margin's range from
  the read NEUTRAL (`servo_rauto_pulse_range()`): 950us and 2050us at N
  1500us and 10%, 936us and 2036us at N 1640us and 10%, 1000us and 2000us
  at 0% and on Hitec. At each step it
  waits 120ms and averages the INA3221's windows over 80ms. The mean of
  the first 3 steps is the free current. A position that draws more than
  1.8 x the free current and more than 0.15A over it is bound; the second and
  the third step are checked against the other side of the center
  ([Method](#method)), which adds no row to the report; the side's
  end is the last free position, 25us back toward the center. A side free
  to the margin's end has that end. The search programs nothing. Its
  guards are LIMIT RUN's, 3.0A at once and above 1.0A for 400ms, besides
  the run's own below. From the search's start to the run's end the run's
  own commands carry the margin's range as the range a command carries
  (`servo_rauto_drive_range()`), so the pin reaches 950us and 2050us at
  10% with PULSE MIN and MAX at 1000 to 2000us; the outputs layer holds a
  pulse to the range its command carries (`shared/outputs/servo_link.c`).
  PULSE MIN and MAX themselves change only by the widening at the run's
  end; every command after the end, an early one included, carries the
  bench's range. The start is refused where that range cannot be named
  (the RANGE row below), so the outputs layer never drops it for the
  standard 1000-2000us. A stretch above 1.0A that began before a hold at
  1000us or 2000us ends with the hold: the finder takes no reading during
  it, and the run's own guard watches the current meanwhile.
- The first measure is the search's. Once the search has judged 1000us
  (2000us) free, or a position past it, it holds the servo at 1000us
  (2000us) and takes the angle there by the measure's rule below, counted
  from the command of 1000us (2000us); then it steps on. A side that binds
  before 1000us (2000us) has its first measure at its found end instead
  (below). The 10us steps
  leave little creep, and the angle counts as settled by the same rule as
  every measure: still 500ms and, on the IMU with the defaults, within
  0.10° over 3.0s, at most 16,000ms after the command. With PULSE CENTER
  off the 10us grid, 1505us, the steps land on 1005us and 995us; once 995us
  is judged free the servo goes to PULSE CENTER, waits there by the
  measure's rule, and then to 1000us for the first measure. 1000us is so
  reached from the center side, as at every later measure (the approach
  below). A 995us judged bound ends the side as any
  bind, 1000us never held. With both sides searched the two first measures are judged as
  any measure, the 1000us side first, and the run writes the first side
  outside the tolerance, or verifies, or passes.
- LOW END and HIGH END cap every pulse the run drives after the search; a
  pulse past them ends the run as below.
- An end inside the end pulse, LOW END above 1000us or HIGH END below
  2000us, is held for its angle by the measure's rule. The servo stands
  at the bind, past the end, so it goes to PULSE CENTER first and waits
  there as an approach does. Where that does not
  settle by the measure's wait, the angle is the one the search recorded
  at the side's last free step, and the report says so. That angle stands
  for the end by the linear map from the pulse it was taken at: 3.0° at
  1450us, 50us from a PULSE CENTER of 1500us, is 1.5° at an end of 1475us.
  The angle as the end reads it decides, the scaled one after a fallback:
  - Below TARGET - TOLERANCE, the linkage stops the surface short of the
    target, and the run ends as FAIL, `STOP AT 1225us BEFORE TARGET` on the
    box: no value written, a 1000us side that fails leaves the 2000us side
    not searched, every output off.
  - At TARGET - TOLERANCE or above, the boundary included, the stop lies
    past the target. The side's measures, of the main pass and of the
    verify pass, drive the end in place of 1000us (2000us), and this angle
    is its first measure. Each angle measured there stands for the end
    pulse by the linear map from PULSE CENTER: x 500 / (1500 - 1075) =
    x 1.176 at an end of 1075us. The writes and the verify pass judge that
    figure against TARGET as any measure, so the write takes the throw
    shorter. The report's step and verify lines name the end's pulse and
    that figure. Example: TARGET 20.0°, a bind at 1040us, the end 1075us
    at 25.5°: 30.0° at 1000us by the map, 150 counts written to 100, the
    verify pass 17.0° at 1075us, 20.0° by the map (`test_servo_rauto_search`).
  The end lies 25us short of the bind: at 10%, a servo that binds at 970us
  and is free at 980us ends at 1005us, inside 1000us; one that binds at
  960us ends at 995us, outside it, and is measured at 1000us.
- Every position the search judged is a line of the report, `1230us
  0.152A  -16.20°`, and a CSV row, at most 160 (152 at MARGIN 50%).
- The approach: every measure after the search first drives the servo to the pulse it
  comes from and waits there by the measure's own rule, then commands its
  pulse (phase APPROACH, the first line `APPROACH 1500us: ...`). Each end,
  in the main pass and in the verify pass, comes from PULSE CENTER; the
  verify pass's center comes from 2000us, where its measure before took
  its angle, with no approach of its own. The search's holds for a first
  measure come from PULSE CENTER too where the servo stands past their
  pulse (above). A pulse is so always reached from the same side: on the bench of 2026-11-18 one servo value read
  46.86° from the center and 46.58° from 2000us, and the center +0.02°
  from 2000us and +0.35° from 1000us. An approach takes no angle and ends
  the run as a measure does when it does not settle.
- A measure: the end pulse commanded; from 500ms after the command the
  first angle still for 500ms is taken. With the IMU that is the still
  time of the IMU axis setting alone, and the angle must also have held
  within IMU precision over the last IMU settling time, counted from the
  command (the settle rule below). With the angle node it is NODE AXIS'
  still time, Node precision and Node settling time. No angle by the measure's wait ends the
  run as `surface not settled in time`. The wait is 3,000ms after the
  command; with the IMU, plus 10,000ms for the sensor's creep, plus IMU
  settling time, plus the IMU filter's longest settle: 16,000ms with the
  defaults. With the angle node the same terms with the node's settings:
  13,500ms with the defaults.
- The settle rule, on the IMU and the angle node (`shared/servo/servo_settle.c`). The
  readings since the command are kept in 100ms buckets of their lowest and
  highest angle. A measure takes the angle once the buckets that reach
  back IMU settling time from the newest reading span IMU precision or
  less. Both are settings of SETUP > WIRELESS > IMU, and for the angle
  node Node settling time and Node precision of SETUP > WIRELESS > ANGLE
  NODE:

  | Setting | Key | Range | Step | Default |
  | --- | --- | --- | --- | --- |
  | IMU settling time | `imu_settle_s` | 0.5 to 10.0s | 0.5s | 3.0s |
  | IMU precision | `imu_prec` | 0.05 to 1.00° | 0.05° | 0.10° |
  | Node settling time | `nod_settle_s` | 0.5 to 10.0s | 0.5s | 0.5s |
  | Node precision | `nod_prec` | 0.05 to 1.00° | 0.05° | 0.10° |

  A reading that comes to its final value as e x exp(-t / tau) moves
  e x (exp(W / tau) - 1) over a window W, so a window W within P leaves at
  most P / (exp(W / tau) - 1) to go. The BWT901CL in 6-AXIS creeps after a
  servo step with tau about 1.7s, the remaining error x0.55 a second (bench
  of 2026-11-17, 5.00V and 6.00V, IMU filter 1, 100Hz), and with a slower
  tail: under 2.0s within 0.20°, measures taken 4.1s to 6.2s after the
  surface arrived lay 0.14° to 0.26° from the value held 10s later, the
  reading still moving 0.07°/s to 0.1°/s (bench of 2026-11-18, 5.0V). The
  tests fit that tail as a second component with tau 3.5s. With the
  defaults the rule leaves at most 0.08° at tau 3.5s and 0.03° at tau
  1.7s, inside the smallest tolerance of 0.1°. On the curves measured,
  fed to the run at 100Hz (`test_servo_rauto_settle`), the angle is taken
  6.5s after the surface arrives on a step that overshoots and creeps
  back (center to 1000us), 9.4s on one that falls short and creeps on
  (center to 2000us), 9.3s on the return to the center and 10.4s on the
  slow tail, each within 0.07° of the final value. The still test alone,
  500ms within 0.5°, takes those angles 0.5s after the arrival, 0.8° to
  2.7° from the final value. The AS5600 has no window: its measure is the
  still test alone.
- A side's direction is the sign of its first measure. Both sides on one
  sign end the run as `end point of a side not found`.
- A side outside the tolerance gets value x goal / measured, held to the
  register's range. A value that rounds to the one in force moves one
  count toward the goal.
- Which register moves which side. A Hitec D series servo set to CW has
  LEFT END (0xB2) at 1000us and RIGHT END (0xB0) at 2000us, known from the
  read: the D series target line puts 1000us between target 400 (0xB2)
  and 3000 (0xC2) (`hitec_live.h`), as measured on a D485HW. On every
  other servo (KST/Chaservo, Hitec classic, a D series servo set to CCW)
  the side is not known, and the first write finds it. That write goes to
  the register of the side's name (LEFT for 1000us) with REVERSION (Hitec:
  CCW) off, to the other one with it on. The register moved the side when
  the side lands within the tolerance or moves at least half the change
  expected, toward the goal. Half the change the other way ends the run as
  `end point of a side not found`. A side that stays gets the other
  register, and the first one goes back to its value. A side that stays
  again ends the run as `writes do not move the 1000us side` or
  `... 2000us side`. The register found moves that side, the other one the
  other side. A side within the tolerance at its first measure gets no
  write: the other side's first write finds both.
- Each write is held to its effect. E is the sum of the changes the model
  expects for the writes of a side since the last one that moved it, O
  the measured change since the measure before the first of them. They
  moved the side when it lands within the tolerance, or when |E| is at
  least the tolerance and O lies along E by at least |E| / 2 or the
  tolerance, whichever is smaller. With a 0.5° tolerance an expected
  change of 2.4° needs 0.5°, one of 0.6° needs 0.3°. Two such writes that
  did not move the side, including moves the wrong way, end the run as
  `writes do not move the 1000us side` or `... 2000us side`. Writes with
  |E| under the tolerance are not judged: the angle source's noise is of
  that size. One write alone does not end the run, for the same reason.
- Each write is bounded: a register's new value lies within 50% of the
  model's first estimate for it, value0 x goal / measured0, with value0 the
  register's value at the read and measured0 the side's first measure. A
  value past it ends the run as `end point too far from its estimate`
  before the write. Example: 150 counts at 30° and a 49.5° goal give an
  estimate of 247.5 counts and a bound of 124 to 371.
- Each write is a session: the servo held at PULSE CENTER for 1000ms, SAFE,
  CONNECT, the write and its read-back, LEAVE, including the power cycle when required for the written values
  to take effect, ARMED, and another measurement of the side. The file of
  the values before the run is saved before the first write.
- PASS: both sides within the tolerance, each measured after the last
  write, and on a programmed servo the verify pass within. A side outside
  after 8 writes ends the run as `8 writes per side reached`.
- The verify pass (phase VERIFY, `shared/servo/servo_rudder_auto_verify.c`):
  a run that changed the servo's values or pulses measures 1000us, 2000us
  and PULSE CENTER once more, each a measure with the settle rule, and
  ends at PULSE CENTER. Each end is held to its target, the center to the
  zero, within the tolerance. The extended ends of the margin are not
  measured. All three are measured; one outside ends the
  run as FAIL, `1000us outside the tolerance at verify`, `2000us ...` or
  `center outside the tolerance at verify`, the first one outside named.
  The values stay written, and RESTORE is offered as after any FAIL. A run
  that wrote nothing does not verify: its two measures were taken after
  the last change. The pass moves within PULSE MIN and PULSE MAX at the
  run's 5.0V; the guards below hold in it, and STOP ends it as every
  other phase.
- The creep's figures above were measured after steps at the servo's own
  speed. After a ramp the creep is not measured; the rule's window and band
  are the same.
- The time a run takes, on the curves above with the IMU's defaults and a
  servo that needs one write a side (`test_servo_rauto_settle`): 7.6s to
  11.4s from a measure's command to its angle, the ramp included; an approach 3.0s where the
  servo stands at the center already, up to as long as a measure where it
  comes from an end; the verify pass 38s to 57s; the limit search 43s to
  50s at MARGIN 0%, its two first measures included; the whole run 141s
  to 199s.
- A FAIL ends with the servo let go, the bench SAFE and the supplies off,
  as every end (see Protections). After a FAIL or ABORTED run that changed
  a value, the third line of AUTO's box names how the values before the
  run come back: `RESTORE: KST001` with the backup file's name, or without a file
  the values, `RESTORE: 150/150 900-2100us`. The run writes no value back by itself. The line names the
  report again once a later read or write on the KST or HITEC page shows
  the values before the run, or values the run did not leave; a read that
  shows the values the run left keeps it. After an end with a write's
  answer missing only the values before the run clear it.

### Protections

The limit run's, in every phase:

| Condition | End |
| --- | --- |
| a 1ms sample at 3000mA or above, or clipped | ABORTED |
| window means above 1000mA for 400ms short of the goal minus the tolerance | FAIL, `surface binds at x°` |
| the same at or past it | ABORTED, stall |
| no window for 200ms | ABORTED |
| while the run drives the servo, a window without the rail voltage | ABORTED, `no rail voltage in a window` |
| while the run drives the servo, a window's mean rail voltage under 3.0V or more than 1.0V from the run's first, from 1000ms after ARMED on: a supply switched on may still rise | ABORTED, `supply or rail voltage changed`; on the way back after the last measurement the PASS stays |
| the angle lost for more than 300ms, or a second gap within 10s | ABORTED, `angle source dropped out` |
| a session refused, or a read-back that differs from the write | ABORTED |
| an end the search finds at PULSE CENTER | FAIL, `current rises beside the center`, no end point written |
| an end the search finds inside 1000us or 2000us with the surface there short of TARGET - TOLERANCE, or a pulse past LOW END or HIGH END after the search | FAIL, `STOP AT 1225us BEFORE TARGET` |
| another ANGLE SOURCE, or the IMU's other AXIS or SIGN: the zero is dropped | ABORTED |
| STOP, DISARM, leaving SERVO, the meter or the supply changed | ABORTED |

Every end lets the servo go, asks SAFE and switches the supply's output
off; a read in the first session that finds no servo asks LEAVE first, so
the port comes back, and switches the supply off once the LEAVE is over.
While the run runs, the ARM row reads ARMED, or SAFE while a session of
the programmer holds the bench SAFE. The last written values remain in the servo. RESTORE on the KST or
HITEC page brings the values from before the run back
([The values before a failed run](#the-values-before-a-failed-run)).

### Results

The report RUDDRnnn.TXT and the CSV RUDDRnnn.CSV, one row a measure, go to
USER/LOGS. RUDDR, not RUDDER: an 8.3 name holds 5 letters and 3 digits.
The report names the servo, the output, the angle source and the meter,
the targets and tolerance, the margin with the pulses written and the
extended ends by the linear model (`Margin:         10%: servo pulses
950.4-2049.6us; by the linear model 950us reaches 22.0°, 2050us 22.0°;
driven in the search only`; with a NEUTRAL other than 1500.0us the line names it, `Margin:
        10% from NEUTRAL 1640.0us: servo pulses 936.0-2036.0us; ...`), the
measure's rule (`Measure: angle
stable for 500ms, its span at most 0.10° over 3.0s, within 16000ms after
the move` on the IMU), the pulse write and the bench's PULSE MIN and MAX
where the run widened them, the end points before and after with the side
each moves, the writes and sessions, the backup file, the limit search (its
rule, `Steps:          10us out from 1500us, each 120ms settled and 80ms
measured; ...`, LOW END and HIGH END, `Low end:        bound at 960us,
endpoint 995us; free 0.150A, bound 1.500A`, `High end:       free to
2050us; free 0.150A` or `not searched`, for an end inside the end pulse
its angle, `-25.50° at the end 1075us; the side measured there, its angles
scaled to 1000us by the linear map (x 1.176)`, then one line a position
judged),
every measure with its
value, its angle and whether it lies within, and the verify pass: one
line a measure, `1500us  measured 0.05°  goal 0.00°  within`, or `No
write: the measurements above are the last.` The CSV carries the verify
pass's measures after the steps, `V` in the write column and the value
column empty, and the search's positions after them, `S` in the write
column, the current in mA in the value column and the angle in the measured
column. Three columns after `within` name each row without that
convention: `kind` (`STEP`, `VERIFY` or `SEARCH`), `pulse (us)` (the pulse
the row was measured at) and `current (A)` (a `SEARCH` row's mean current,
to 1mA; empty on the other rows). The first 9 columns are those of firmware
0.23.17 and older, unchanged. The last column, `info`, holds the run's
description on the first row, and on the last row of a run cut short the key
`end` ([Logs](Screens-bench.md#logs)). LOGS reads files
with 9 columns and with 13 alike:

```text
step;side (us);write;value;measured (deg);goal (deg);measured (mm);goal (mm);within;kind;pulse (us);current (A);info
1;1000;0;;30.00;27.50;50.00;46.17;0;STEP;1000;;dut=AILERON L&date=2026-11-24T10:31&fw=0.24.2-rc5&servo=DIGITAL&angle=IMU X+
7;1000;V;;27.60;27.50;46.33;46.17;1;VERIFY;1000;;
10;1500;S;150;0.00;;;;;SEARCH;1500;0.150;
```

End points read as the programming page shows them, with the unit named
on the report's register lines (`(counts)`, `(raw value)`) and on the box's
PASS line:

| Servo | Unit | Example |
| --- | --- | --- |
| Hitec D series | position counts, 8192 the center, as the HITEC page's TRAVEL shows them under `LEFT END (COUNTS)` and `RIGHT END (COUNTS)` | `LEFT END (0xB2): 3351 before, 3466 after (counts)` |
| Hitec classic | the raw cell, unit unknown, as on the HITEC page | `LEFT END (CELL 0x14): 162 before, 170 after (raw value)` |
| KST/Chaservo | the raw register value, unit unknown, as on the KST page | `LEFT ANGLE:     150 before, 92 after (raw value)` |

The run itself works in the distance of each end point from NEUTRAL (on a
D series servo 8192 - LEFT END and RIGHT END - 8192); one function,
`servo_rauto_reg_of()`, turns that into the value shown, and a host test
holds it equal to the write path's `hitec_run_to_reg()`. LIMIT RUN's
report still names a D series end point by its distance from NEUTRAL.

### Travel used

After a run the card TRAVEL USED stands in the READY card's place. It tells
how much of the servo's whole travel the surface uses, and which lever to
change when it is too little. A servo that turns only 44% of its way for the
largest deflection gives away torque, and the play of its gears shows as a
larger angle at the surface.

![TRAVEL USED after a run: 44%, too little; a servo arm 0.5x as long or a rudder horn 2.0x as long uses 98%](img/servo-rudder-auto-travel-rbmod.png)

| Part | Shows |
| --- | --- |
| `44% TOO LITTLE` | the share of the side that uses more. 80% to 100% is GOOD, less TOO LITTLE. Above 100% the target is out of reach: TARGET NOT REACHED |
| `1000us 20.0° OF 45.0°` | the target, and the angle the surface reaches with the servo's whole travel; on the right that side's share |
| SERVO ARM, RUDDER HORN | each lever's factor alone, and the share the surface uses after it. Change one of them, not both |
| FULL TRAVEL | the KST or Chaservo end value that stands for the whole travel, 50 to 255, 150 from the start (setting `rud_full`). A tap opens the keypad. A Hitec servo's travel counts AS READ |
| READY | back to the READY card. TRAVEL, over GRAPH, shows TRAVEL USED again |

The card shows nothing that switches, and it goes at the next start and
while the bench is ARMED. The figures come from the run's two first
measurements, before its first write:

```text
share of a side = TARGET x value read / (angle measured x FULL TRAVEL)
k = sin(TARGET x (1 + MARGIN)) / sin(full angle x (1 + MARGIN))
servo arm   = k, rounded up to 0.1
rudder horn = 1 / k, rounded down to 0.1
```

The side with the larger k decides, so neither side loses its target.
MARGIN cancels in the share: it widens the target and the travel alike.
A value read above FULL TRAVEL counts as the whole travel. A lever whose
factor rounds to 1.0, or a servo arm above 9.9x, gives no advice.

| Target | Full angle | Used | Servo arm | Then | Rudder horn | Then |
| --- | --- | --- | --- | --- | --- | --- |
| 20° | 45° | 44% | 0.5x | 98% | 2.0x | 98% |
| 20° | 30° | 67% | 0.7x | 98% | 1.4x | 96% |
| 12° | 45° | 27% | 0.4x | 75% | 3.3x | 99% |
| 20° | 18° | 111% | 1.2x | 92% | 0.9x | 100% |

After the change run RUDDER AUTO again: it measures the new linkage and
writes the end points that fit it.

The report holds the same figures under `LINKAGE`, and the CSV's `info`
cell on the first row the key `linkage`, for example
`linkage=44% arm 0.5x horn 2.0x full 150`, where it fits into the cell's 208
bytes. A run that ended before both sides were measured, at a stop before
the target or with both ends on one side of the zero, has neither card nor
lines. A run that failed later has both.

### Limits

- The model is linear: the deflection at an end pulse is taken as
  proportional to the end point's value from the surface's zero. A nonlinear servo may need more writes or fail to reach the goal.
  The run measures after every write.
- Degrees are entered; a target in mm at the trailing edge is not.
- A side measured at its found end holds 1000us (2000us) to TARGET by the
  linear map from the end, not by a measure at 1000us: the run never
  drives past the found end. A servo that is not linear between the end
  and the end pulse reaches another angle at 1000us.
- TRAVEL USED assumes a pushrod square to both levers at neutral. With
  another rest angle the factor is an estimate; the next run measures. The
  angle a KST servo reaches at the end value 150, and whether it still grows
  above it, is not measured.
- The search's thresholds, 1.8 x the free current and 0.15A, are LIMIT
  RUN's. A stop that the servo meets with less current than that is not
  found.
- A verify measure outside the tolerance ends the run as FAIL; the run
  writes no correction after it. A side the main pass took within the
  tolerance by less than the settle rule's remaining error (0.08° with the
  defaults on the BWT901CL's slow tail) can measure outside in the verify
  pass.
- The settle rule's numbers come from one sensor, a BWT901CL in 6-AXIS
  with IMU filter 1, on one rig, two days. 9-AXIS, IMU filter above 1 on
  the bench and other sensors are not measured. The slow tail's tau of
  3.5s is a fit to 12 comparisons, not a measured curve. A sensor that
  creeps slower than that can leave more than 0.1° to go; a longer IMU
  settling time covers it.
- A D series servo at 1000us stops 76.9% of the way to its end point by
  the target model of `hitec_live.h`, which is not measured; the run
  measures after every write. The D series mapping on a CCW servo is not
  measured; the run finds it on the first write.
- A drift of the angle source along the change a write expects reads as a
  moved side. A BWT901CL in 6-axis mode on yaw drifts 2.4° in 100s (one
  bench run). A register found on such a measure is held to its effect on
  the next writes: 2 that do not move the side end the run. A drift that
  keeps pace with every write is not detected.
- The bound of 50% around the first estimate is chosen, not measured. It
  is wider than a servo whose response matches the model needs: with the
  bench's run 2 numbers (LEFT END 4726, first measure 50.02°, goal 49.5°)
  it runs from 2339 to 7015, and that run's last write, 6627, lies inside
  it.

## S.BUS servos

OUTPUTS binds one pin as S.BUS (frame every 14,000us, 71Hz) or S.BUS FAST
(every 7,000us, 143Hz); the pin carries up to 8 servos, each set to one of
the S.BUS channels 1 to 8 ([Screens](Screens-setup.md#outputs),
[Carrier](Carrier.md#sbus-servos-on-j2)). With TARGET OUTPUTS and the
surface pins bound as S.BUS, the OPTIONS lists of LIVE and SWEEP end in an
S.BUS block:

| Row | Value |
| --- | --- |
| S.BUS | the line's rate and the IOmcu's counts, `71Hz  1234 frames  0 not sent`, read about once a second, modulo 65536; `71Hz  frames not read` while they are not |
| S.BUS servo | S.BUS 1, S.BUS 2, S.BUS 3, S.BUS 4, S.BUS 5, S.BUS 6, S.BUS 7 or S.BUS 8, S.BUS 1 by default: the channel the screen drives |
| S.BUS scale | FUTABA, FRSKY or RADIOLINK, FUTABA by default: how the pulse of each channel becomes the raw count of the frame ([Scale](Receivers.md#scale)); kept with the list's other rows, from link 4.56 on; the row takes a change on a SAFE bench only (`Set on a SAFE bench only` while ARMED). An IOmcu before 4.56 sends FUTABA whatever the row holds, and the S.BUS line then reads `FUTABA SCALE ONLY: UPDATE THE IOMCU (4.56) FOR MORE` |
| S.BUS CH17, S.BUS CH18 | ON or OFF; OFF at every start |

![LIVE's list with an S.BUS FAST output](img/servo-sbus-settings.png)

LIVE, SWEEP and RELEASE command the channel S.BUS servo names: a position
goes to that channel of the bank, and the sweep, its hold and its resume run
on that channel alone, because the panel writes the servo to `SERVO` of the
IOmcu's SBUS_CTL page ([S.BUS output](Link.md#sbus-output)). The other 7
channels of the line keep what they have, 1500us until commanded.
A release settles all 8. While S.BUS is bound, no PWM output is bound at the
same time, except a COPY S.BUS pin, which carries the pulse of the channel S.BUS servo names when it copies that channel. The
list opens on a SAFE bench only, so the servo is chosen in SAFE. The two
flag channels are the bits 0 and 1 of the frame's flag byte and go to the
IOmcu at once and then every 1,000ms ([S.BUS output](Link.md#sbus-output)).

A position, a sweep, a hold and a resume are sent only after the IOmcu has
confirmed `SERVO` with the servo the command names: after every write of
`SERVO` the panel reads the register back, and what the IOmcu returns is the
confirmed value; a write whose answer is lost, refused or never arrived leaves
the value unknown until a read returns it, and a sweep sent earlier would move
the servo the IOmcu still holds. Until then the command waits and is sent again every
100ms. When the acknowledgement does not arrive within 2,000ms the command is
dropped, a sweep shows as refused and the band reads `No command sent: the IOmcu did not confirm the S.BUS servo in 2s. Try again.` After a restart of the
IOmcu, `SERVO` reads 0 there and commands wait until it is written again.
A release is sent at once.

The pulse of the dial is the S.BUS value in the scale the row S.BUS scale
names, FUTABA by default (1024 is 1500us, 0.625us a count): 1000us is raw 224
and 2000us raw 1824; in FRSKY 1500us is raw 992 (1000us 192, 2000us 1792), in
RADIOLINK raw 1023 (1000us 191, 2000us 1854). A change of the row moves every
servo on the line without a command, by 20us from FUTABA to FRSKY and by up to
39us from FRSKY to RADIOLINK (at 2000us), so it is taken in SAFE
only: the row is held while the bench is ARMED, the IOmcu answers a changed
scale while ARMED with BUSY, and a scale that changed some other way while
ARMED is sent with the first pass at SAFE; it acts from the next frame.
Nothing is sent in SAFE; STOP, an error and a lost link end the
frames after the one in flight, which is 3,000us at most, and the servos
hold their position or follow their own failsafe, which is theirs to set.
TEST, LIMIT RUN and RUDDER AUTO measure through the PWM servo rail and take
no S.BUS servo: with S.BUS bound they send to the channel S.BUS servo names
and measure nothing the S.BUS servo does. Which periods and which flag-bit
positions a servo accepts, and the response of a servo to the 20Hz position
updates of the panel, are not measured.

## Sweep and SPEED

SWEEP on SERVO's SWEEP screen drives the servo through its OPTIONS list's
curve at its Speed in Hz over its Range, held for Dwell time at each end. Range and Dwell time are
one setting each with TEST's list.
SPEED on the right card limits how fast the output may move. When SPEED is
slower than the fastest change the curve asks for, SPEED shapes the motion
instead of the curve, and SPEED's row reads SPEED LIMITS THE SWEEP in the
warning colour ([Screens](Screens-bench.md#servo)).

The fastest change, with f SWEEP's rate in Hz and A the amplitude in
degrees (RANGE of the travel either side of PULSE CENTER):

| CURVE | Fastest change | Where |
| --- | --- | --- |
| square | a jump | at each change of end |
| sine | 2 pi f A | through the center |
| triangle | 4 f A | throughout |

SPEED below 100% allows 3.6deg/s per percent: 36deg/s at 10%, 356.4deg/s at 99%. At 100% the command is not slewed and nothing is limited. A
square is limited at every SPEED below 100%. The dwell does not enter: it
adds time at the ends, not to the motion. The line follows the settings,
before SWEEP is pressed and while it runs. `sweep_slew_limited()` in
`shared/servo/servo_sweep.c` decides it, in the command units the
IOmcu slews in.

| SWEEP page | A | Fastest change | Clears at SPEED |
| --- | ---: | ---: | ---: |
| sine, 0.5Hz, RANGE 80%, TRAVEL +/-90deg | 72deg | 226deg/s | 63% |
| triangle, 0.5Hz, RANGE 80%, TRAVEL +/-90deg | 72deg | 144deg/s | 40% |
| square, any | any | a jump | 100% |

To clear the line, raise SPEED, or lower SWEEP's SPEED (the rate) or
RANGE.

This warning compares the requested curve with SPEED. A servo that
moves more slowly than either command can also limit the actual sweep,
but the warning does not use horn-angle measurements.

PAUSE, the sweep button while a sweep runs, holds the output where it has
got to, and the button reads PAUSED, filled in the warning colour. A tap on
PAUSED carries the sweep on from the phase it was paused at, on an
IOmcu speaking protocol 4.6; an older one starts the curve over. A
paused sweep is the moment to raise SPEED: the pause stays, and the resume
runs at the new rate.

## Labelled servos: filing

With a labelled servo active, the runs of that servo go to a folder of
its own, `Servos/<id>`, for example `Servos/KST_X10-0000A`. An id is a
prefix of 1 to 17 characters, a `-` and a serial of 5 characters `00000`
to `ZZZZZ`. The active servo is set by NEW ID, by a pick from the card's
6 newest ids, by a scan of its label, or by its id typed; nothing is
active after a restart.

### SERVO LABEL rows

![The row SERVO LABEL at the end of the hub's list](img/servo-label-dut.png)

![The SERVO LABEL list](img/servo-label-rows.png)

![SERVO ID's choice list: NONE, the card's 6 newest ids and TYPE ID](img/servo-label-pick.png)

Every SERVO list that carries DUT NAME (the hub's, LIVE's, TEST's,
LIMIT RUN's and RUDDER AUTO's) has one row SERVO LABEL. Its value is the
active servo's id, or `NONE`. A tap opens the SERVO LABEL list in its place,
the same from all five; the home tag goes back to the list it came from, at
the same scroll. From any of them PRINT is two taps away. The five rows stand
on one page:

| Row | Value | A tap |
| --- | --- | --- |
| ID PREFIX | the prefix NEW ID uses (`srv_pfx`, default `SERVO`) | the name keyboard, 17 characters at most; spaces at the ends are dropped, spaces inside kept; OK asks a save at once |
| SERVO ID | the active servo's id, or `NONE` | a choice list of up to 8 rows at 52px: `NONE`, the card's 6 newest ids, `TYPE ID` |
| NEW ID | `NEXT` and the id NEW ID makes, `NEXT KST_X10-00008` | the next id, its folder, and that servo active |
| DUT NAME | the device under test's name, one setting with the other lists | the name keyboard |
| PRINT or PRINT AGAIN | the bound printer's name; the job's phase and progress; `PRINTED, 293 LEFT` or the error | the active servo's label on the bound printer |

- `NONE` clears the active servo; an id of the list makes it active as a
  pick. An open list keeps the ids it shows while the card's walk
  refreshes: a tap takes the id drawn under it, and an id the card does
  not hold among its 6 newest at the tap is refused with `NOT ON THE CARD NOW:
  pick again`.
- The rows repaint when the servo or the card's ids change outside the
  list: NEW ID's answer, a scan.
- `TYPE ID` opens the name keyboard on the saved prefix and its `-`, for
  a servo whose label is not at hand or not readable. The keyboard takes
  23 characters. OK folds lower case to upper in the id it takes and
  trims nothing; a refused id stays in the field as typed. An id
  that is not one is refused on the keyboard, which stays open; its line
  names the rule broken:

  | Rule broken | Line |
  | --- | --- |
  | nothing before the last `-` | `Type a prefix before the -` |
  | not 5 characters of `0-9`, `A-Z` after the last `-` | `5 of 0-9, A-Z after the last -` |
  | a character other than `A-Z`, `0-9`, space, `-`, `_`, `.` | `Prefix: A-Z, 0-9, space, - _ .` |
  | a space at an end, a `.` first | `Remove the end space or the first .` |

  A taken id runs exactly as a scanned line (Screens.md, Servo chip):
  the same notices, the same refusal during a run, DUT NAME from a known
  servo's newest run, and `NEW ON THIS CARD` for an id the card does not
  hold; its folder is made by its first run. The chip's box says the id
  was typed. A typed id is never dropped as a repeat.
- SERVO ID and NEW ID are locked while a run holds the active servo:
  `RUN ACTIVE: the run keeps its servo to its end`. NEW ID is also
  locked from its tap to the card's answer with `NEW ID UNDER WAY: the
  card answers`, and locked, its value empty, with `NO CARD, NO ID TO COUNT: insert one` (no card, or
  a walk of `Servos` not read to its end), `NO FREE ID, ZZZZZ is taken: change the ID prefix`, `PREFIX STARTS WITH .: change ID prefix`, and `This ID prefix cannot be used: use A-Z, 0-9, space, - _ .` for a prefix written with another
  character.
- PRINT prints the active servo's label on the printer bound on SETUP >
  WIRELESS > PRINTER (Screens-setup.md, WIRELESS: the label printer): the QR
  code of the id, the id and DUT NAME, laid out for the roll the printer
  reports. The row reads PRINT AGAIN for a servo whose label printed in
  this session, whichever servo was active when the job ended (the
  panel keeps the last 8 ids printed), and for a servo whose id came from
  its label, scanned or typed; the tap is the same. A label counts as printed when
  the printer's label counter falls by 1.
- The printer's file drives the job: its link, roll limits, label
  geometry, image stream, commands, answers and steps
  ([protocols/printers/README.md](../protocols/printers/README.md)). The
  engine in `protocols/prnengine` runs it. The firmware carries the T50M
  Pro's file, `supvan-t50m-pro.prn`, compiled in and read at start by the
  same reader as any other printer file. Further files go on the card in
  `BENCH/PRINTER/CONF`; SETUP > WIRELESS > PRINTER's Driver row names the
  file in use ([Label printer files](Printers.md)). The release's printer
  bundle also holds `orgsta-s001.prn` for the ORGSTA S001, whose 12mm
  labels take the narrow layout, the code at 3 dots a module
  ([Printers with a file](Printers.md#printers-with-a-file)).
- PRINT's value follows the job from the tap: `CONNECTING`, `READING
  ROLL`, `BUILDING LABEL`, `SENDING 3/5`, `PRINTING`, `CHECKING COUNT`,
  then `PRINTED, 293 LEFT` or the error's text, which also goes to the
  band. The result stays on the row until the next request or until
  another servo is active; a job that ends while the list is shut shows
  it on the next visit. Idle, the value names the bound printer.
- PRINT is locked, the reason on its help line, with no servo active
  (`NO SERVO ID: pick, type or make one above`), with no printer bound
  (`NO PRINTER BOUND: bind one on WIRELESS in SETUP`), while a request or
  a scan for printers runs (`PRINTER BUSY: wait until the last request has ended`),
  while the bench is ARMED or a run holds the servo (`NO PRINT WHILE ARMED OR IN A RUN: tap DISARM first`), and while a device update runs (`UPDATE
  RUNNING: print after the update`). A job is not stopped from the row;
  `print stop` on the console stops it.

![PRINT naming the bound printer](img/servo-label-print.png)

![A label in SENDING, PRINT locked](img/servo-label-printing.png)

![The label printed: PRINT AGAIN](img/servo-label-printed.png)

- RESET SERVO LABEL sets ID PREFIX to its default. DUT NAME and the active
  servo stay.
- The debug console's lines below do the same as the rows.

| Run | File in `Servos/<id>` | Report |
| --- | --- | --- |
| LIMIT RUN | `limit run_NNN.csv` | `limit run_NNN.txt` |
| RUDDER AUTO | `rudder auto_NNN.csv` | `rudder auto_NNN.txt` |
| AUTOMATIC TEST | `automatic test_NNN.csv` | `automatic test_NNN.txt` |
| an ARMED run from LIVE, SWEEP or RUDDER | `servo run_NNN.csv` | none |

- NNN counts per kind from 000 to 999: one above the highest number that
  kind holds as a CSV or a report. A gap is not filled. A report shares
  its CSV's number; a LIMIT RUN that judged no position takes the next
  number for its report alone.
- A test takes its servo at START, a SERVO run at the arm, and keeps it
  to its last file. While a run holds it, a new servo is refused.
- The content of each file is the content of the same run in a log
  folder. The `info` cell carries the key `id`, and each report has the
  line `Servo id:` under the device.
- A kind that holds 999 takes no further run: the run goes on unrecorded
  and the band says `Number 999 is taken for LIMIT RUN: run not recorded. Move or delete that file in FILES.` The other 3 kinds of that servo keep counting.
- User logs and Auto logs still decide whether a test or a SERVO run
  writes a file.
- LIMIT RUN, RUDDER AUTO, the AUTOMATIC TEST and a plane's CENTER switch to
  ARMED and the supply on by themselves, and start no automatic log:
  no `servo run_NNN.csv`, `SERVOnnn.CSV` or `SUPPLnnn.CSV` from the first step
  of the hold to SAFE and the supply off after the end, 2000ms at most for the
  supply. One that is open ends there. With User logs OFF these runs
  leave no file; CENTER never writes one. The same holds for
  a run that PLANE starts. On a servo node's port the
  bench is not the run's: its automatic logs, `SUPPLnnn.CSV` for one, go on.
  A LIMIT RUN or RUDDER AUTO there leaves the node's own log, `RSRVnnn.CSV` in the Auto log folder with
  Auto logs ON, too: one row a window of the node ([format](#log)).
- Without an active servo every run goes to its log folder,
  `ATESTnnn.CSV` and the like.
- A scan of a servo with runs on the card sets DUT NAME from its
  runs ([Screens](Screens.md#servo-chip)).
- The result cards print the name the logger wrote, and GRAPH opens that
  file in that folder. A folder holds up to 31 characters, so every id up
  to 23 characters opens whole.
- NEW ID makes the next id from ID PREFIX (`srv_pfx`, default `SERVO`)
  and the highest serial on the card under any prefix, and makes its
  folder at once: two NEW IDs give two ids. A fresh card starts at
  `00000`; at `ZZZZZ` NEW ID is refused. The card is the only counter: a
  second card counts on its own.

Debug console lines (the `RCBENCH_PANEL_CONSOLE` build):

| Line | Does |
| --- | --- |
| `servo` | the active servo, the card's id folders, the next serial, the 6 newest ids, the walk's time in ms, the last run filed |
| `servo new` | NEW ID with ID PREFIX; the console names the id or why none was made |
| `servo id KST_X10-0000A` | that id active, as a pick |
| `servo none` | no servo active |

The console also prints the walk of `Servos` (`servo ids: 12 folders,
walk 40ms`) and each take in a servo's folder with its time in us. Not
measured: the walk of 1,000 id folders and the create time in a folder of
999 runs of one kind.

## SERVO NODE: the servo node's channels

SERVO NODE shows the 9 channels, the rail and the 9 port switches of the
servo node ([Servo node](Nodes-servo.md)) over Bluetooth LE (low energy).
It opens from the last tile of the SERVO hub. The tile's line names the
bound node and its word from SETUP > WIRELESS (`rcbench-srv-5B20 RAIL ON`), or the word alone where the two are wider
than the tile. The tile is grey with
`NO SERVO NODE BOUND` while Servo node is OFF in SETUP > WIRELESS or no node
is bound; a tap then names the reason. The home tag returns to the hub.

![The SERVO hub with the servo node bound](img/servo-hub-node.png)

The screen shows the node's figures as the node sends them:

| Packet | Rate | Holds |
| --- | --- | --- |
| `RCNODE_T_SRV_WIN` | every 50ms while SERVO NODE is on top, every 100ms otherwise | per channel: pulse in and out, window mean and highest current, mean port voltage; the sources; the last channel write's end |
| `RCNODE_T_SRV_PASS` | every 500ms | per input: period, missed frames, frames; glitches of all inputs |
| `RCNODE_T_SRV_PW` | every 100ms from the first time SERVO NODE is on top, until the link ends | the set point, board 4's STATE, REASON and CHECK, PORT_WANT, BEC, the last ON's end |
| `RCNODE_T_SRV` | every 100ms | the node's state, the rail, VIN, PORT_ON, FITTED, TRIPPED |

A channel's figure older than 300ms reads `--`; the pass counts read `--`
after 1500ms. The rail strip names the packets a second and the gaps the
panel counted on this link (`20/s GAPS 3`).

The stream's rate: 20 packets a second while the screen is on top or a
run on a node port goes (SERVO's LIMIT RUN, RUDDER AUTO, TEST, and SERVO
NODE > TEST), 10 otherwise. The stream runs on every link to a node that takes it, because
its loss while the node is ARMED is an error of the panel. At 10 a second
it uses half the radio while no screen reads it, and the 300ms limit still
spans 2 lost packets. The throughput at 20 a second is not measured on
hardware.

### The frame

![SERVO NODE: CHANNELS, the node ARMED](img/snode.png)

| Part | Content |
| --- | --- |
| tabs | CHANNELS, PASS, POWER, GRAPH, LOG, TEST, BUS, 140px each |
| rail strip | the RAIL button; the rail's state, red while it is on; SET, the set point; TOTAL, the channels' window means added; PORTS n/9, amber while a port is on without the rail; VIN; the stream's rate and gaps; at the right end, while a log runs, a red dot with its name and time (`RSRV007 00:42`). Where the fields do not all fit, the rate and gaps go first, then VIN, then PORTS; the rail's state, a fault and an amber field stay |
| footer | the tab's name; the node's live outputs; ARM or DISARM |

The footer's line names what the node drives: `S1-S6 LIVE: 5 PASS, 1
BENCH` in red while the node is ARMED, `RAIL ON 6.02V, PORTS S1-S6` in red
while it is SAFE with the rail on, `Port switched on, rail off` in amber while
a port is on without the rail, as the band's NODE PORT ON, and `NODE: NO
OUTPUT LIVE` otherwise. The port's `ON` and its tile's edge are amber then. A
channel is live when the node is ARMED, its source is not OFF, and its port
has power (a port without a switch follows the rail) or its own supply (a
BEC). The IOmcu drives the pulse by source and ARM alone, so without a
current rail packet, where a BEC is not known, every channel with a source
counts as live.

| Control | Gesture | Does |
| --- | --- | --- |
| a tab | tap | opens it |
| `HOLD 2s: RAIL ON` | 2s hold | the rail on (SRV_POWER) |
| `RAIL OFF` | press | the rail off; every port goes off with it |
| `HOLD 2s: ARM NODE` | 2s hold | SRV_ARM: the node opens its ARM card; ARMED follows a 2s hold on the node within 10s |
| `HOLD 2s ON THE NODE` | press | SAFE: the card waits on the node; the press ends it |
| `DISARM` | press | SRV_SAFE |

Every control that switches power on is a 2s hold; every OFF acts on the
press, also as a second or third finger while another press is held. An
OFF, and the panel's STOP, end a running ON hold: it does not complete
after them. A rail trip ends it too, and drops every request still queued
that switches something on: RAIL ON, a port's ON, ARM, a source change and
a raise of the set point. Nothing switches on after a trip without a new
hold.
Leaving SERVO NODE switches the node to SAFE when it is ARMED, its card
waits, or an ARM went out from the screen that the node has not answered,
also while no frame comes and the last one showed it so, or none came on this
link; the rail and the ports stay as they are, and the hub's tile names them (`RAIL ON`, `PORTS ON`).

The node takes an ON only after an ARM held on its own screen on this link.
Until then RAIL ON, a port's ON, ACTIVE PORTS ON and a raise of the set
point are grey, and a tap says
`ARM THE NODE FIRST: HOLD 2s ON ARM NODE, AND ON THE NODE IF IT ASKS`. With the
panel's STOP latched they read `STOPPED: PRESS STOP, THEN HOLD IT 2s`; without a frame
of the last 500ms `NOTHING FROM THE NODE YET: SWITCH IT ON`.

While the node is linked and no frame came for 500ms, what is on is not known:
the node's display or its app may have switched it on. Every OFF is there then,
whatever the last frame showed: RAIL OFF, DISARM, ALL PORTS OFF, and PORT OFF of
every port with a switch, of all 9 when no frame of this link named them. A
press sends the OFF. Without a link nothing can be sent:
ALL PORTS OFF is grey, and a tap says `NO LINK TO THE NODE`.

### CHANNELS

| Column | Content |
| --- | --- |
| CH | S1 to S9 |
| SOURCE | PASS-THROUGH in cyan, BENCH in amber, OFF in grey |
| PORT | ON, PWR OFF, NO SWITCH, BEC, CRIT and the port's critical limit after a critical trip (CRIT 4.0A by default) |
| IN, OUT | the last pulse in and out, in microseconds; RX LOST when the input is lost |
| bar | 800us to 2200us: in as an outline above, out filled below |
| CURRENT | the window's mean, with a bar to the port's critical limit (4.00A by default) and the peak's mark |
| PEAK | the highest window maximum since RESET PEAKS or the stream's start |
| VOLT | the port's mean voltage in the window |

A tap on a row opens its channel view. A tap on its source tag opens the
source list while the node is SAFE: OFF, PASS-THROUGH, BENCH, and ALL 9:
PASS-THROUGH. A source change is a tap: the node drives no output before
ARM. While the node is ARMED a tap says `SOURCE CHANGES ON SAFE ONLY: TAP SAFE NODE FIRST`.

![CHANNELS, SAFE, S6's source list](img/snode-source.png)

### The channel view

![S2's channel view](img/snode-channel.png)

Pulse in and out, current, peak, voltage, the critical limit, the input's
rate, missed frames and frames; on the right the last 10s of current and of
pulse in and out, drawn as GRAPH draws them. `< S1` and `S3 >` go
to the neighbour channel, RESET PEAKS resets every channel's peak (SRV_PEAKS
0x01), BACK TO CHANNELS and the home tag return. The port's button is
PORT OFF on the press while the port is on, a red outline, HOLD 2s: PORT ON else.

### PASS

![PASS, the node ARMED](img/snode-pass.png)

Receiver in against servo out for all 9: IN, OUT, DIFF (out less in, amber
when not 0), both pulses on one bar, FRAME RATE from the input's period, MISSED
and FRAMES since RESET COUNTS. A BENCH channel shows OUT alone, an OFF
channel IN alone. Under the rows: the glitches of all inputs and the
capture's state (`WINDOW 50ms, CAPTURE RUNS`, or a programmer flooding the
capture, a stall, a lapped ring, no capture).

| Control | Gesture | Does |
| --- | --- | --- |
| a row, from CH to x 262 | tap, SAFE only | the source list, which opens right of the tap |
| ALL PASS-THROUGH, ALL BENCH | tap, SAFE only | one SRV_SOURCE for all 9 |
| RESET COUNTS | tap | SRV_PEAKS 0x02: the IOmcu's MISSED, FRAMES and GLITCHES |

### POWER

![POWER, SAFE, the rail on](img/snode-power.png)

The rail's card: RAIL as measured, VIN, TOTAL, the set point
(0.80V to 8.40V) with -0.1 and +0.1, and STATE, PORT CHECK, the critical
limit (`4.00A PER PORT` by default; the node's value when every port has
the same, else `SET PER PORT`) and the ports with a BEC. 9 tiles
hold each port's source, current, voltage and its button.

| Control | Gesture | Does |
| --- | --- | --- |
| -0.1 | tap, repeats while held | the set point 0.10V lower, written at once |
| +0.1 | tap, repeats while held | with the rail off: written at once; with the rail on: the tag turns into `HOLD 2s: SET 5.30V` |
| `HOLD 2s: SET 5.30V` | 2s hold | SRV_SETMV with the hold flag |
| `HOLD 2s: ON` on a tile | 2s hold | that port on |
| `PORT OFF` on a tile, a red outline | press | that port off |
| ALL PORTS OFF, full red | press | all 9 ports off, every port ON queued or owed dropped; the rail stays |
| `HOLD 2s: ACTIVE PORTS ON` | 2s hold | every active port with a switch, without a BEC, that is off |

A written set point stays on the keys until the node reads it back, so
quick steps add up. A queued set point gives way to a later one, and a
step back to the read-back value is written too, so the node ends at the
value on the keys. The keys show the node's value again after 1500ms
without the read-back, on a refused SRV_SETMV, on a STOP, and when the link
ends; a set point still queued on the panel is then dropped. An OFF or SAFE
leaves the written value on the keys. Steps stay within 0.80V to 8.40V.

![POWER, a raise waiting for its hold](img/snode-raise.png)

A port without a switch reads NO SWITCH, one with its own source BEC; a tap
on either names the reason. Each port goes in a write of its own: ALL PORTS
OFF is 9 writes of 1 to 2 connection intervals each.

### GRAPH

![GRAPH, the node ARMED, current over 10s](img/snode-graph.png)

9 tiles of 332x90px, S1 top left, one trace each. A tile names the
channel's source, its present value and, for current, its peak as RESET PEAKS
last left it (`0.48A  PK 1.92A`). One colour a quantity: 9 colours on one plot
cannot be told apart.

| Control | Gesture | Does |
| --- | --- | --- |
| 10s, 60s | tap | the span: 200 buckets of 50ms, or 200 of 300ms |
| CURRENT, PULSE, VOLTAGE | tap | the quantity: the window's mean current; pulse in (white) and out (cyan) from 800us to 2200us; the port's mean voltage |
| `SCALE: OWN`, `SCALE: SHARED` | tap | each tile its own top, or one for all 9: 1A, 2A, 3A, 5A or 10A for current; for voltage the range rounded out to 0.5V, at least 1V |
| RESET PEAKS | tap | every channel's peak (SRV_PEAKS 0x01) |
| a tile | tap | the channel's view |

The time axis is the stream's own: each packet moves it by its window
number's step times the stream's period (50ms at 20 packets a second, 100ms
at 10), not by its arrival, so the radio's timing moves no sample. A bucket
holds the mean of its packets' values; a channel without current or
voltage samples in a window, and a pulse of 0, add nothing. A window
number missing (a packet the radio lost) breaks the trace there: the line
is not drawn across the missing time. At 10 packets a second every other
50ms bucket of the 10s span stays empty and the line crosses it. A tile
whose port has no power and no value reads `PWR OFF`; RX LOST marks a lost
input on PULSE.

![GRAPH, pulse over 60s](img/snode-graph-pulse.png)

![GRAPH, port voltage on one scale](img/snode-graph-volt.png)

The traces start again whenever no current window stands (the link ends,
another node is bound, the stream stalls for 300ms) or the stream's count
falls.

### LOG

![LOG, an auto log running](img/snode-log.png)

The servo node's log is `RSRVnnn.CSV`, one row a window packet: 20 rows a
second, or 10 while the stream runs at 10. No cat is drawn on LOG.

| Log | Starts | Ends | Folder |
| --- | --- | --- | --- |
| auto | the node ARMED with Auto logs ON (SETUP > SD CARD) | the node SAFE, Auto logs OFF, STOP LOG, the node gone | Auto log folder, `BENCH/LOGS` by default |
| manual | START LOG, SAFE or ARMED, with User logs ON | STOP LOG, the node gone | User log folder, `USER/LOGS` by default |

One log runs at a time: an ARM while a manual log runs starts no auto log.
After STOP LOG or a card fault in an ARMED time, of an auto or a manual log,
that ARMED time stays without a log; the next ARMED time starts one. ARMED
and SAFE are read from each window packet's state, so the ARMED windows that
reach the panel together with the first SAFE one are all rows of the log. With User logs OFF, START LOG says
`USER LOGS is OFF, so no file is written. Switch it ON on SD CARD.`

The left card names the file and its folder, what started it, its time,
its rows and its gaps, the stream's rate, Auto logs and User logs as SETUP
sets them, and the file's state. STOP LOG acts on the press, also as a
second finger. GRAPH opens the last log closed in LOGS. The right card
lists the last 8 windows of one channel (`< S1`, `S3 >` pick it): window
number, pulse in and out, mean and highest current, port voltage.

![LOG, a manual log ended](img/snode-log-ended.png)

The columns, separated by `;`:

| Column | Content |
| --- | --- |
| `time (ms)` | the packet's arrival on the panel, from the log's first row |
| `window` | the node's packet number, modulo 65536 |
| `state` | SAFE, ARMING, ARMED, CONFIRM |
| `s<k> source` | OFF, PASS, BENCH; empty while the IOmcu serves no PASS |
| `s<k> out (us)`, `s<k> in (us)` | the last pulse out and in; empty for none |
| `s<k> current (mA)`, `s<k> max (mA)` | the window's mean and highest current; empty without samples |
| `s<k> voltage (mV)` | the port's mean voltage; empty without samples |

3 columns and 6 for each of S1 to S9 make 57. A packet the radio lost has
no row: its window number is missing, and GAPS counts it. A row is about
0.25kB, 5kB/s at 20 rows a second (estimated from the columns, not
measured on a card). LOGS opens the file over `time (ms)` with S1 to S4's
current; COLUMNS picks others.

The card is handled as for a run's file: no card, a full folder or card,
or a folder the card refuses writes no file, said in the band, and the log
ends (`CARD FULL: FREE SOME ROOM`); a write or a close that fails is a card fault
of the panel, an error that switches every output SAFE and off.

### TEST

![TEST, ready](img/snode-test.png)

TEST is the automatic test of up to 9 servos in one run. The node's rail
is the supply, and each port's INA3221 channel is that servo's meter. The
run's steps, times and limits are SERVO > TEST's settings, read at START:
the steps 4.80V, 6.00V, 7.40V and 8.40V that are ON, SETTLE, DWELL, TEST
RANGE, BROWN-OUT with Brown-out minimum voltage and Brown-out step, Idle current max,
Holding current max and Stall threshold. The tab adds 4 choices:

| Choice | Values | Default |
| --- | --- | --- |
| CHANNELS | any of S1 to S9; DEFAULT | every port with a switch, no BEC, and a SERVO PWM slot that is no throttle |
| MOVE | ONE BY ONE + ALL, ONE BY ONE, ALL TOGETHER | ONE BY ONE + ALL |
| SAG LIMIT | OFF, 0.20V, 0.30V, 0.50V, 0.75V, 1.00V | 0.50V |
| HV SERVO | OFF; ON after a 2s hold on `HOLD 2s: HV SERVOS ONLY` | OFF |

The choices hold until a restart. They change while no run goes; a tap
during a run says `THE TEST RUNS: STOP TEST FIRST`. The 7.40V and 8.40V
steps run with HV SERVO ON only. HV SERVO goes OFF on the press, also beside
an open list; under the list's box a press is the list's.

![TEST, the CHANNELS list](img/snode-test-list.png)

`HOLD 2s: ARM + START` starts a run. It is refused with the first reason
in the band: no node, no channel stream, the panel's STOP, the node not
SAFE, no channel chosen, `S3: NO SERVO PWM SLOT, OR A THROTTLE: BIND ONE IN
OUTPUTS`, `S4: ANOTHER SOURCE (BEC) FEEDS THIS PORT. UNPLUG ITS PLUS WIRE`, no step, the set point not
read, a manual log running on LOG, or the files of the last run still
going to the card. The run does not bind a slot: OUTPUTS does.

A run, in its order:

| State | What happens | Ends |
| --- | --- | --- |
| PREP | every port outside the run that is on switches off first, because the rail is shared, and the report names them; SOURCE BENCH for the run's channels whose source is another; the first step's set point | the node reads them back, the ports outside the run off: ARM; 3000ms: the run ends, nothing switched on |
| ARM | ARM to the node for the SURFACE role on board 4 only, so a PASS-through throttle stays SAFE: its card waits for the 2s hold on its screen | the node ARMED: POWER; the card closed or 11000ms: the run ends, SAFE |
| POWER | the node's stall rule (SRV_STALL), every run channel at its center, RAIL ON, each run port's ON | the rail at the step within 0.05V and every run port on, under 3000ms after the ON; at 3000ms an error |
| SET | a later step's set point; a raise carries the run's hold | the rail within 0.05V of it under 3000ms; at 3000ms an error |
| SETTLE | every channel at its center | SETTLE |
| IDLE | at the center: the idle current and its noise per channel | 1000ms |
| MOVE ONE BY ONE | each channel in turn to the high end, held, back to the center; the others hold the center | each move's arrival, or 3000ms plus 150ms; the hold the longer of DWELL and 600ms |
| MOVE ALL TOGETHER | every channel to the high end at once, held, back | as ONE BY ONE |
| BROWN-OUT | from 5.00V down by Brown-out step to Brown-out minimum voltage: SET, SETTLE, IDLE, all to the high end and back; BACK is judged from OUT's last window at that voltage | every channel's movement gone, or the lowest voltage |

The run's ARM passes the check a local ARM passes: a touch event lost
since the START hold refuses it, no card opens, and the run ends with
`A TOUCH WAS LOST, NO ARM: START AGAIN`, SAFE asked, no error. An ARM the node is
not asked, since a SAFE or an OFF came after START or one is owed, ends the
run the same way with `THE NODE DID NOT TAKE THE ARM: START AGAIN`.

From the hold until the rail and the ports are on, the panel's link to its own
IOmcu lost or a new fault on the band ends the run with every output off:
`LINK TO THE PANEL'S IOMCU LOST: CHECK THE CAN CABLE` or `FAULT OF THE PANEL'S IOMCU: TAP FAULT IN THE BAND`. What stood
before the hold ends nothing: the test starts on a panel without its IOmcu.

The high end is the center plus TEST RANGE of the channel's half travel
(80%: command 900 of 1000, 1900us on a channel of 1000us to 2000us). A
move is judged from the window means as the single test judges a
reading: movement more than the threshold from the level before the
command, arrival back within 0.05A of the destination's holding level. The
windows of IDLE and HOLD are those stamped 150ms or more after the phase
began; a window stamped before it is not the phase's, and one stamped
before a step's set point was asked is not that step's. While the run
drives, its commands go to the node again every 100ms, so a command the
panel's queue or the controller dropped arrives with the next.

![TEST, a run at 4.80V](img/snode-test-run.png)

The right card lists the run's channels with the figures of the step
running, or of the last step run: the verdict (while the run goes the
present current, or MOVING), idle, holding and highest current, the lowest port
voltage, and the moves with movement of those counted. A tap on a row
lists that channel's figures per step and its brown-out voltage; a tap
returns. The table keeps the last run's channels after its end, also when
the node is gone.

Per channel and step: idle current, holding current (the higher of ONE BY
ONE and ALL TOGETHER), the highest window maximum, the lowest window mean of
the port's voltage, moves counted and moves with movement. Per step: the
lowest rail, the highest sum of the run channels' window means, and the
sag, the set point less the lowest port voltage of the step.

Verdict per channel:

| Verdict | When |
| --- | --- |
| FAIL | idle current over Idle current max, holding current over Holding current max (0 turns this limit off), or a window's signed mean at Stall threshold or over, as the node judges it; a negative current is no stall |
| NOT MEASURABLE | a counted move showed no movement |
| PASS | otherwise |

The run fails when a channel fails, or when a step's sag reaches SAG
LIMIT: at 0.50V a sag of 0.49V passes and 0.50V fails. A step a stop cuts
short is judged on the sag it reached. Travel time is not
judged: 50ms windows do not time a move.

![TEST, the run complete](img/snode-test-done.png)

What ends a run. Every end switches the stall rule off, the run's ports
off, the rail off and the node SAFE, all at once; each OFF goes before
every other write to the node.

| End | Error of the panel |
| --- | --- |
| STOP TEST, on the press, also as a second or third finger | no |
| the panel's STOP, DISARM, the node leaving ARMED, SERVO NODE left | no |
| the node lost (no frame for 500ms), its stream lost (no window for 300ms), no command taken by the node for 450ms with a servo off its center (a render loop still that long included) or for 4000ms with every servo at it, the bond lost, a rail trip | the node's own error, counted once where it is found |
| the node's stall stop: a run channel at Stall threshold for 1000ms: 20 of the node's 50ms sense windows, at 20 or 10 packets a second; the node latches STOP and names the channel | the node's STOP is the panel's error |
| a channel at Stall threshold 2 windows past the node's rule while the node stays ARMED | yes: `SERVO NODE TEST: A SERVO STALLED, THE NODE DID NOT STOP: FREE ITS HORN` |
| the rail not at the step 3000ms after its ON or a step's set point | yes: `SERVO NODE TEST: THE RAIL MISSED THE STEP IN 3000ms: CHECK THE SUPPLY` |
| a late window gap, 2 periods plus 50ms (150ms at 20 windows a second, 250ms at 10) to under 300ms, a second time within 10s of the first | yes: `SERVO NODE TEST: THE NODE'S VALUES CAME LATE TWICE: MOVE IT CLOSER` |

The panel's render watchdog watches a run from its ARM until the node
reads SAFE after the end: a render loop still for 1000ms is a STOP of the
bench's own, and the run ends with every OFF. A Dial lost during that
time is an error with the STOP as well. A window without current
samples on a channel starts its stall count again, and a packet the
radio lost starts every channel's, as on the node, which saw the windows
between.

One late gap in 10s rides: the CSV names it in `gap (ms)` and the report
counts it. Every error latches the panel's STOP: SAFE and every output off,
the node's included. After the end, once the node reads SAFE, the run's
channels get back the sources they had before the run. A source change
waits while the panel stands stopped, and is dropped when the link ends.

![TEST, S2's figures per step](img/snode-test-steps.png)

A run with User logs ON writes `NTESTnnn.CSV` and its report `NTESTnnn.TXT`
to the User log folder, in one number series with `ATESTnnn`, `LIMITnnn`
and `RUDDRnnn`. A run writes no `RSRVnnn.CSV` beside them: no auto log
starts while it goes, and START LOG is refused. GRAPH opens the CSV in
LOGS, REPORT the report.

The CSV holds one row a window from POWER's start to the run's end,
separated by `;`:

| Column | Content |
| --- | --- |
| `time (s)` | the window's arrival on the panel, from POWER's start; a window stamped before it is not the run's |
| `step (V)` | the step's set point |
| `phase` | `power`, `set`, `settle`, `idle`, `move one`, `hold one`, `back one`, `move all`, `hold all`, `back all`, `brown-out`, `brown-out back` |
| `moving` | 1 during a move |
| `rail (V)`, `vin (V)` | the rail and the node's input from the node's frame |
| `window` | the node's packet number, modulo 65536 |
| `gap (ms)` | a late gap's length on the first row after it, else 0 |
| `s<k> pulse (us)` | the last pulse out; empty for none |
| `s<k> current (A)`, `s<k> max (A)` | the window's mean and highest current; empty without samples |
| `s<k> voltage (V)` | the port's mean voltage; empty without samples |

The last 4 columns repeat for each run channel: 8 and 4 a channel, 44 for
9. The CSV has no `info` column. Rows wait in a ring of 16 for the card; a
row that finds it full is not written, and the report counts it. The
report names the device under test, the node and its IOmcu's link
protocol, the file, the channels, the steps, MOVE, HV SERVO, the limits,
whether the node took the stall rule, a table a step with a line a
channel, the verdict a channel with its reasons, the run's verdict, the
brown-out voltages (`not reached` for a walk the run ended before, `moved
down to 4.50V, lower voltages not reached` for one it cut short), the late gaps, the windows lost and the rows not
written, and `Ended: COMPLETE` or `ABORTED:` with the end.

### BUS

BUS shows what each of the node's 9 wires carries and opens the
programmers on a port. Its rows read the page tunnel's snapshot of the
node's IOmcu (OUTPUTS, CHAN_CFG, PROG), current for 2500ms.

![BUS, S3 selected](img/snode-bus.png)

| Column | Content |
| --- | --- |
| CH | `S1` to `S9`; a tap selects the row (accent outline) |
| ON THE WIRE | the OUTPUTS slot on the port's GPIO: `SERVO PWM`, `MOTOR PWM` (a throttle role), `PPM`, `DSHOT150` to `DSHOT600` (bidirectional too); else a programming port whose PIN is that GPIO, `PROG PORT` (or `DSHOT600` for one rendering DShot); else `NONE`; `--` without a current snapshot. A session that holds the port names its programmer: `KST`, `HITEC D`, `ESC WIRE`, `YGE` |
| DETAIL | a SERVO PWM slot's rate and channel range (`50Hz 1000-2000us`) or `PASS-THROUGH IN5` while the source is PASS-THROUGH; `THROTTLE 50Hz`, `THROTTLE`, `THROTTLE, BIDIRECTIONAL`; `PROG PORT 3` |
| SESSION / SERVO | READ ALL 9's step on the port it works on; `BEC 5.12V ON THE PORT` (amber); READ ALL 9's finding; `NO PORT POWER: THROTTLE`; `SESSION OPEN`; `NOT CONNECTED` for a programming port |
| PORT | the port's power tag, as on CHANNELS |

The foot row acts on the selected row:

| Control | Gesture | Does |
| --- | --- | --- |
| `KST`, `HITEC` | tap | SERVO's target to `NODE S<k>`, then SERVO > KST or SERVO > HITEC; refused with the reason under SERVO's TARGET lock or without a board 4 node |
| `ESC WIRE`, `YGE` | tap | the page's PORT to `NODE S<k>`, then MOTOR & ESC > PROGRAM with the page open; refused with `NODE S3: ESC WIRE CANNOT USE THIS PORT. BIND IT ON OUTPUTS` where the page does not list the port |
| `HOLD 2s: READ ALL 9` | 2s hold | READ ALL 9; with a node port on it is `READ ALL 9`, a tap that asks first |
| `LEAVE` | press | while READ ALL 9 runs: ends it |

The programmer's own CONNECT keeps its 2s hold there, its voltage question
and its READY card, whose NODE RAIL row names the node's rail and the
port.

READ ALL 9 reads the servo on each port through the KST and HITEC
sessions, S1 to S9 in turn. It writes nothing to a servo. One port is on at
a time:

1. A port is skipped, and its row says why: a BEC on it (`SKIPPED: A BEC FEEDS IT, UNPLUG ITS PLUS WIRE`), no rail packet in 500ms (`SKIPPED: BEC NOT CHECKED YET, READ AGAIN`), a throttle on it (`SKIPPED: A THROTTLE IS BOUND, SEE OUTPUTS`: a slot
   of the throttle role, a DShot driver, a DShot programming port), no
   switch fitted, or no programming port on its pin.
2. SERVO's target goes to `NODE S<k>`. The programmer's feed names the
   port's pin within 2000ms, else `PROGRAMMER NOT READY IN 2s: READ AGAIN`. A session
   holds the page tunnel, so the snapshot of the node's IOmcu is renewed
   only after the session before ends (a pass every 1000ms, stale after
   2500ms): a refusal for a snapshot not read yet is waited out up to
   3500ms from the port's turn (and again from HITEC D's), and only one
   still standing then reads `CONNECT REFUSED: READ THIS PORT ALONE`.
3. KST CONNECT with its read. No servo answering: HITEC D CONNECT with its
   read. A port without an answer is no error, and the next one is read.
   Classic Hitec servos are not tried; SERVO > HITEC programs them
   on a node port of an IOmcu at link protocol 4.47 or later. The row reads `KST V8 READ`, `HITEC D485HW READ` or
   `NO KST OR HITEC D ANSWERED: CHECK THE PLUG`.
4. LEAVE, then the port's OFF. The next port starts once this one reads
   off, within 1000ms.

The voltage question: with a node port on, the tap opens
`NODE PORTS GO OFF` with `READ ALL 9 AT 5.00V SWITCHES S3 OFF`, the rail's
set point, CANCEL and `HOLD 2s: READ ALL 9`. The voltage is the
programmers' Programming voltage (`SET_SERVO_PROG_V`), held to a standard
servo's 6.00V at most. READ ALL 9 reads it and the Programming current
again before each CONNECT, with or without a programmer's page opened
before, and KST and HITEC D take the same values. Its hold switches those ports off; the
first CONNECT waits until all 9 read off.

![BUS, the question before READ ALL 9](img/snode-bus-ask.png)

READ ALL 9 is refused, with the reason in the band, without a node or its
state, with the panel's STOP latched, on a board 3 node, with the bench or
the node not SAFE, while a TEST run goes, without a current snapshot, while
a programmer holds a port or is not idle, under SERVO's TARGET lock, and
without a rail packet.

| End | Band | Switched off |
| --- | --- | --- |
| every port's turn came | `READ ALL 9: 2 SERVOS READ, 3 PORTS SKIPPED` | the last port, by its OFF |
| `LEAVE`, on the press, also as a second or third finger | `READ ALL 9 LEFT AT S3` | the session left, an operation on its way aborted; the port |
| `RAIL OFF`, `ALL PORTS OFF` or a port's OFF, on any tab, on the press | `READ ALL 9 LEFT AT S3` | the same, and what the OFF switches off |
| SERVO NODE left | none | the same |
| the panel's STOP or an error | `READ ALL 9 CUT BY A STOP: ALL NODE PORTS OFF. PRESS STOP, HOLD IT 2s, THEN READ AGAIN` | the operation aborted, all 9 ports |
| the node's link or its frame gone | `READ ALL 9 CUT, NODE LOST: ALL PORTS OFF. MOVE IT CLOSER, PRESS STOP, HOLD IT 2s` | the same |
| a port not off in 1000ms | `READ ALL 9 CUT, S3 DID NOT GO OFF IN 1000ms: ALL NODE PORTS OFF. READ AGAIN` | the same |
| a CONNECT with its read, or a LEAVE, not ended in 30s | `READ ALL 9 CUT, S3 DID NOT FINISH IN 30s: ALL NODE PORTS OFF. READ IT ALONE` | the same |
| a second node port reads on beside the one read (POWER's own ON, say) | `READ ALL 9 CUT, A SECOND PORT WENT ON: ALL NODE PORTS OFF. READ AGAIN` | the same |

READ ALL 9 goes on while another tab is shown; LEAVE is on BUS, and the
rail strip's RAIL OFF ends it from every tab. TEST and READ ALL 9 exclude
each other, since both switch the node's rail and ports: TEST's START is
refused with `START: READ ALL 9 RUNS ON BUS, LEAVE IT FIRST` while the
scan runs, and READ ALL 9 while a TEST run goes.

Every end puts SERVO's target back once no session holds it. The
programmers' own rules stay in force: a tunnel job that times out in a
session is an error of the panel
([Programmers on a node port](#programmers-on-a-node-port)).

### Refusals and the rail's trip

The OFFs the screen hands the panel go before every other request and are
never dropped: SAFE, the rail's OFF, the ports' OFFs and SOURCE OFF are
each kept as one flag or one mask of channels, and each drops the queued
ONs it undoes; a SOURCE OFF takes only its channels out of a queued
source change. The channel view's traces start again whenever no current
window stands: the link ends, another node is bound, or the stream stalls
for 300ms.

The node judges every request again. A refusal comes back in the window
packet (set point, source, reset) or the rail packet (rail and port ON) and
shows as a notice while SERVO NODE is on top, such as
`SERVO NODE REFUSED SET POINT: THE RAIL IS ON. HOLD 2s TO RAISE THE VOLTAGE`.

![The rail tripped on S4](img/snode-fault.png)

A frame whose TRIPPED changes from 0 on this link is a rail trip: the panel
sends SAFE, the rail's OFF and an OFF for every port the IOmcu wants or
drives, and drops every ON owed. The alert reads
`SERVO NODE RAIL TRIPPED: CRIT S4. ALL OFF, SAFE. CHECK SERVOS AND WIRES`
on any screen. The rail strip reads RAIL FAULT with the reason, and the
port's row CRIT with the port's critical limit, CRIT 4.0A by default
([Servo node: Critical limits](Nodes-servo.md#critical-limits)). A trip that stands when the link comes up is shown
and sends nothing.

### Limits of SERVO NODE

- The rows of CHANNELS are 33px tall and those of PASS 27px, under the
  48px (7.2mm) of the other controls: 9 rows fit the body only so.
- The rotary knob does not move on SERVO NODE.
- The critical limit (4.00A a port by default) is the only fast stop of the node's channels
  outside a TEST run, whose stall rule runs on the node; the panel's copy
  of a window is 50ms to 300ms old. A node that refuses the stall rule
  leaves the critical limit as a TEST run's only fast stop: the report says
  so.
- BUS's rows are 27px tall, under the 48px of the other controls. The
  programmers it opens run on their own screens; SERVO NODE's rail strip
  is not over them.
- READ ALL 9 reads KST and Hitec D servos. It does not read an ESC by ESC
  wire or YGE: a port with a throttle is skipped. Its time per port is not
  measured on hardware.
- TEST's rows are 30px tall, under the 48px of the other controls. Its
  choices are not kept over a restart. The run sets SOURCE BENCH but binds
  no SERVO PWM slot: OUTPUTS does. A run's rail ON counts from the panel's
  request, 30ms to 100ms before the node takes it (one or two connection
  intervals, computed): the 3000ms limit is that much shorter than one from
  the node's acknowledgement.
- TEST's lowest port voltage is the lowest window mean: a sag shorter than
  a window, 50ms, shows reduced. The INA3221 samples a port's voltage
  every 24ms.
- The rail packet is asked for once a link; it then comes every 100ms
  until the link ends, also after SERVO NODE is left.
- SENSE_LIMIT, the adjustable alert of each channel, is not set from SERVO
  NODE: the node takes no SENSE_LIMIT write. Each port's critical limit
  is set from the phone app (SRV_TRIP); SERVO NODE shows it and sets none
  ([Servo node: Critical limits](Nodes-servo.md#critical-limits)).
- A log row's time is the packet's arrival on the panel; the radio's
  timing moves it by up to one connection interval (not measured).
- The 20 rows a second the log takes are not measured on hardware (plan
  measurement M1).

## Servo node ports as the target

SERVO's PORT list names the servo node's ports `NODE S1` to `NODE S9`
while SERVO NODE is ON in SETUP > WIRELESS. A pick needs a linked node
whose IOmcu is board 4; a board 3 node's ports are not offered here. The
target stays the node port, never the local outputs. LIVE, SWEEP,
RUDDER, LIMIT RUN and RUDDER AUTO drive a node port; TEST's hold starts
SERVO NODE > TEST on that port
([TEST, LIMIT RUN and RUDDER AUTO on a node port](#test-limit-run-and-rudder-auto-on-a-node-port)).
KST and HITEC run their sessions on the node port and have no ARM.
[Screens](Screens-bench.md#servo) has the list, the refusals and the port
names.

### Programmers on a node port

KST and HITEC run their sessions on a node target. The session's PORT
line and the READY card's PORT row read `NODE S3`; the supply row reads
NODE RAIL, `ON AT CONNECT` with the session's voltage, or `ON` behind a bolt
while the port reads on, and a tap on it then switches the port off as
the SERVO NODE screen's OFF does. CONNECT is refused, with the port's
name and the reason on the band and in red on the PORT row, while:

| Reason | Band |
| --- | --- |
| no page tunnel to the node | `NODE S3: THE SERVO NODE IS NOT READY TO PROGRAM. SWITCH IT ON, UPDATE ITS FIRMWARE` |
| the node's IOmcu not read within 2500ms (the node takes reads only on a link accepted by a hold on its card) | `NODE S3: THE NODE'S IOMCU IS STILL BEING READ. WAIT A MOMENT` |
| the node's IOmcu is not board 4 | `NODE S3: ONLY ON A SERVO NODE(9x), THIS NODE IS BOARD 3. TAKE A PROG PORT` |
| no programming port of the node on the port's pin | `NODE S3: NO PROG PORT ON ITS PIN. TICK PROG PORT ON OUTPUTS` |
| that programming port is a DShot throttle | `NODE S3: ITS PROGRAMMING PORT IS A DSHOT THROTTLE. CHANGE IT ON OUTPUTS` |
| the panel's STOP latched | `NODE S3: STOPPED. PRESS STOP, THEN HOLD IT 2s` |
| the bench ARMED | `NODE S3: THE BENCH IS ARMED, DISARM FIRST` |
| the node not SAFE (ARMED, arming, its ARM card open) | `NODE S3: THE SERVO NODE IS ARMED. DISARM FIRST` |
| the other programmer holds a node port | `NODE S3: ANOTHER PROGRAMMER HOLDS A NODE PORT. TAP LEAVE THERE FIRST` |
| a BEC feeds the port | `NODE S3: ANOTHER SOURCE (BEC) FEEDS THIS PORT. UNPLUG ITS PLUS WIRE` |
| HITEC with the classic series (HS-5xxx, HS-7xxx), the node's IOmcu below link protocol 4.47 | `NODE S3: NO CLASSIC HITEC ON A NODE PORT. TAKE A PROG PORT, OR D SERIES` |

A classic Hitec servo's entry waits for the servo's second `+`, which
comes 250 to 267ms after the first. From link protocol 4.47 the node's
IOmcu takes both `+` in one transaction and checks their spacing itself
([The classic entry in one transaction](LinkHitec.md#the-classic-entry-in-one-transaction)),
so the entry needs no step of the panel between them and runs through
the page tunnel. Current limitation: a node whose IOmcu is older refuses
the classic series with the line above. Its entry would need a LISTEN the
panel starts once it has read the first `+` back, and through the tunnel
that listen can start after the second `+`. The D series has no such
window and runs on node ports of any IOmcu with the HITEC page.

The session's voltage is capped at 8.4V, the node rail's highest set
point, with no current limit of the panel. The SUPPLY screen's limits,
the carrier's fixed PROG 5V and its input check apply to the panel's own
ports only: on the carrier the programmer sets a node port's voltage and
current as on a PD mini, and the panel's SUPPLY screen is not held. A session at another voltage than
the node rail's set point switches the node's other ports off until it
ends. With another port on, CONNECT opens
the page `NODE PORTS GO OFF` first: `KST AT 5.00V SWITCHES S1, S2, S4 OFF`,
the set point the other ports run at (or that it is not read), CANCEL and
`HOLD 2s: CONNECT`. A reason that comes while the page is open refuses at
its hold. The rules of the session through the page tunnel, its errors
and its stops are in
[Programmers on the node's ports](Nodes-servo.md#programmers-on-the-nodes-ports).

### LIVE, SWEEP and RUDDER on a node port

The screen's commands reach the node as its BENCH commands
(`RCNODE_OP_SRV_CMD`, [Servo node](Nodes-servo.md)). ARM needs, in this
order; the first that fails is the ARM row's line and the band's:

| Check | Line |
| --- | --- |
| the node's channel stream runs, its last packet younger than 300ms | `NODE S3: THE SERVO NODE SENDS NO CHANNELS. SWITCH IT OFF AND ON` |
| the node IOmcu's OUTPUTS and CHAN_CFG read through the page tunnel within 2500ms | `NODE S3: THE NODE'S OUTPUTS ARE STILL BEING READ. WAIT A MOMENT` |
| a PWM slot drives the port's GPIO (S1 to S9 = GPIO 20, 16, 18, 24, 22, 26, 28, 30, 32) | `NODE S3: NO SERVO PWM BOUND TO IT, BIND ONE ON OUTPUTS` |
| no programming port holds the pin in the slot's place | `NODE S3: PROG PORT HOLDS ITS PIN, BIND SERVO PWM ON OUTPUTS` |
| the slot's first channel is a surface (CHAN_CFG ROLE 1) | `NODE S3: BOUND AS A THROTTLE, NOT AS A SERVO. CHANGE IT ON OUTPUTS` |
| its SOURCE is BENCH, where the IOmcu serves PASS | `NODE S3: SOURCE IS NOT BENCH, TAP THE PORT ROW TO SET BENCH` |
| the node's rail is on | `NODE S3: NODE RAIL OFF, SERVO NODE'S POWER TAB SWITCHES IT ON` |
| the port is on, where it has a switch | `NODE S3: PORT OFF, SERVO NODE'S POWER TAB SWITCHES IT ON` |

The READY rows of a node target:

| Row | Shows |
| --- | --- |
| PORT | `NODE S3 1500us`: OUT, the pulse the node measures at the pin (board 4 before protocol 4.46: the commanded pulse); `NODE S3 --us` without one; or the first failed check's state (`NO STREAM`, `NOT READ`, `NO SERVO PWM`, `HELD BY PROG PORT`, `THROTTLE`, `TAP: SET BENCH`) |
| NODE RAIL | `ON 6.02V`, `OFF`, `S3 OFF`, `--` without the stream |
| ARM | `HOLD 2s`, `CONFIRM ON NODE` while the node's card waits, `ARMED` |

A tap on PORT while the channel's SOURCE is not BENCH and the bench is
SAFE asks the node for SOURCE BENCH; otherwise it opens the PORT list.

ARM's 2s hold switches nothing on: neither the local supply nor the
node's rail or port. It asks the node's ARM through the bench's one state
([Safety, Two IOmcus](Safety.md#two-iomcus-the-bench-and-the-servo-node)),
which opens the node's card: a 2s hold on the node's screen within 10s.
The screen reads ARMED once the node's frame reads ARMED. The ARM is
refused when no card goes within 1000ms of the hold (the bench's one state
refused it, its line in the band), when the card closes without its hold,
and 11000ms after the hold. A node ARMED before the hold (ARM NODE) counts
for the run 1000ms after the hold, with no SAFE sent to the node since.

While ARMED, the position, CENTER, RELEASE, SWEEP and HOLD act as on a
local port; the knob, the Dial and RUDDER's deflection drive the port
through them. SPEED is applied on the panel. The pulse goes to the node as
0 to 1000 of the node channel's CHAN_CFG MIN_US to MAX_US. A command goes
when its value changes, at most every 50ms, and the same value again
every 100ms, so the node's IOmcu, which lets a channel go 500ms after its
last write, holds a position or a sweep's dwell; the panel sends none 150ms
old or older, and the node writes none either. A sweep curve shorter than
1000ms, SWEEP's rate over 1.00Hz, is refused with
`SWEEP ON A NODE PORT RUNS AT 1.00Hz AT MOST: LOWER SPEED`. A HOLD,
RELEASE or a command that ends a sweep, finding the panel's 8-entry
command ring full, ends the run (SAFE to the node) rather than being
dropped. A render loop still for 1000ms STOPs the run as it STOPs a
local one. A running
sweep raised over 1.00Hz stops where it is. A new SPEED, or a new range
that leaves the curve the same, keeps a running sweep at its phase.

The run ends, and no command goes after it, on DISARM (SAFE to the node
on the press), every STOP and every error, the node's link without a
frame for 500ms, its channel stream 300ms old, the node's frame
leaving ARMED, 450ms without a command the node took, the bond lost while
the link stands, and the loss of the
local IOmcu's link (the screen ends its
sweep and sends DISARM). The 450ms (`SRV_CMD_GAP_MS`) count from when the
last command the node took was sent, 50ms short of the 500ms after which
the servo leaves its position for the channel's rest; a command taken later
does not excuse them. Until a command off the middle is asked, and after
one of the middle was taken, the servo stands at the rest itself and the
limit is 4000ms (`SRV_CMD_REST_MS`). A bond lost under commands counts at
once. Each is an error: STOP latches, the node and the
bench go SAFE with every output off, and the band reads `SERVO NODE TOOK NO COMMANDS: ALL OFF. MOVE IT CLOSER. PRESS STOP, HOLD IT 2s, THEN ARM`. No command goes after it; one
already in flight at the 450ms still reaches the node, so a servo that left
its position can move back to it until SAFE is there. With no command asked
yet, a lost bond ends the run with SAFE alone. CURRENT, the rail line and the plot show the
port's mean current and voltage from the node's channel stream, under the
port's name (`NODE S3`) as their meter; each reads dashes once the
stream's last packet is 300ms old. The plot takes one point a channel
packet (20 or 10 a second), none from a local meter; its time axis is
the stream's period, and a change of the period starts it again. SWEEP is offered when the node port has a surface
bound, whatever the local IOmcu's outputs.

Limits on a node port:

- A Bluetooth link whose writes take 150ms or more each carries no
  command: a KEEPALIVE is due again at each answer and holds the node
  ARMED, so the run ends at the 450ms above. Writes of up to 149ms carry
  the run's own commands; with one more write of the panel between two of
  them, a tap on SERVO NODE for example, up to 85ms. A single disturbance that
  keeps the node's 300ms on the KEEPALIVE and the stream's 300ms ends no
  run (`test_servo_node_gap`, writes of 15ms otherwise). The time of a
  write is not measured on hardware.
- ARM switches neither the node's rail nor the port on; SERVO NODE's
  POWER tab does, with its own 2s holds.
- The node arms for surfaces only (`LINK_ARM_SURFACE`) and only on board
  4: a channel bound as a motor or as PASS-through throttle stays unarmed,
  powered or not. ARM NODE arms every role (`LINK_ARM_ALL`). A node that
  ARM NODE left ARMED for every role stays so for the run. No SERVO
  screen commands a throttle channel: SRV_CMD never writes one.
- A pulse past the node channel's CHAN_CFG range is held to its end; the
  profile's range does not change the node's.
- The SERVO screens bind no slot on the node's IOmcu; the line names
  OUTPUTS, where that binding is made.
- A command reaches the servo up to about 150ms after a local one at a 50ms
  connection interval: computed, not measured.

### TEST, LIMIT RUN and RUDDER AUTO on a node port

The node's IOmcu does not time a move on a node port. SERVO_SENSE and
SERVO_WIN serve one INA3221 channel, the SENSE_MAP's FAST channel; the
page tunnel takes no write to SENSE_MAP or SERVO_SENSE; and a capture
names an output channel 0 to 7, so S9 has none. Every run on a node port
reads the port's channel of the node's 50ms sense windows from
RCNODE_T_SRV_WIN instead: mean and highest current and mean port voltage,
stamped with the packet's arrival on the panel. The packet carries no
lowest current and no lowest voltage; both read as the mean. A current
sample at an end of the INA3221's range is left out of the mean and the
highest current, and the packet's clip bit for the port marks its window:
LIMIT RUN and RUDDER AUTO end on it as on a clipped local sample, an
error with every output off. Travel time is not judged on a node port.

TEST's HOLD 2s: ARM + START on a node target starts SERVO NODE > TEST on
that port alone ([TEST](#test)) with SERVO > TEST's steps, limits and HV
SERVO, and opens SERVO NODE on its TEST tab, where the run shows, STOP
TEST stops it on the press and its NTESTnnn files are written. The
READY card's PORT row names what SERVO NODE > TEST refuses, in its words
(`THE RAIL'S SET POINT IS STILL BEING READ: WAIT A MOMENT`); METER reads `NODE S3`, and NODE
RAIL the rail, which the run switches on and sets itself.

LIMIT RUN and RUDDER AUTO read and program the servo on the wire they
pulse, and the IOmcu gives a pin to one owner: an OUTPUTS slot or a
programming port. On a node port both runs use a programming port of the
node's IOmcu for the pulses and the sessions, as the panel's own PROG PORT
does for a local servo. To set S3 up for a run:

1. SERVO NODE > CHANNELS, a tap on S3's source tag: BENCH. PASS-THROUGH
   holds the output's pin until then.
2. OUTPUTS, segment `SERVO NODE`: with SERVO PWM ticked on S3, pick SERVO
   PWM and untick S3.
3. PROTOCOL's list, last row, `PROG PORT`: tap S3. The cell reads
   `PROG PORT 1`.
4. SERVO NODE > POWER: the rail at 5.00V and on, S3 on.
5. SERVO, PORT `NODE S3`, KST or HITEC as its programmer, LIMIT RUN or
   RUDDER AUTO, `HOLD 2s: ARM + START`. Where the ARM row reads `2s HERE, 2s ON
   NODE`, then the RUN card's 2s hold on the node.

The port stays set up: it is kept in the IOmcu's flash. LIVE, SWEEP, RUDDER
and TEST need SERVO PWM on the pin instead. A servo that no
programmer reads runs LIMIT RUN with SEARCH ONLY and SERVO PULSES at KEEP:
the search then goes from PULSE CENTER to PULSE MIN and PULSE MAX, as on a
local port. SEARCH + PROGRAM and RUDDER AUTO end after the first CONNECT,
with no end searched.

START needs, after the channel stream and the node's pages as for LIVE:

| Check | PORT row | Line |
| --- | --- | --- |
| nothing holds the port's pin | `NO PROG PORT` | `NODE S3: THE RUN NEEDS PROG PORT ON ITS PIN. TICK IT ON OUTPUTS` |
| an OUTPUTS slot holds it | `HELD BY AN OUTPUT` | `NODE S3: AN OUTPUT HOLDS ITS PIN, THE RUN NEEDS PROG PORT: CHANGE IT ON OUTPUTS` |
| the programming port has FUNCTION NONE | `FUNCTION NONE` | `NODE S3: ITS PROG PORT HAS FUNCTION NONE, TAP IT UNDER PROG PORT ON OUTPUTS` |
| a throttle's slot, or a DShot programming port | `THROTTLE` | `NODE S3: BOUND AS A THROTTLE, NOT AS A SERVO. CHANGE IT ON OUTPUTS` |
| SOURCE is not BENCH | `TAP: SET BENCH` | `NODE S3: SOURCE IS NOT BENCH, TAP THE PORT ROW TO SET BENCH` |

LIMIT RUN and RUDDER AUTO run their own steps on a node port:

| Part | On a node port |
| --- | --- |
| meter | the port's windows; the meter's silence is the stream's 300ms, not the INA3221's 200ms |
| pulse rate | the programming port's 50Hz, which the report records and RUDDER AUTO's rate check on RANGE reads; the local profile's rate does not reach the node |
| commands | writes of the port's CMD through the page tunnel, on each change and every 100ms, one tunnel job each (30 to 100ms, computed); a command refused, or none taken for 400ms from when the last one was sent, also when a late one ends the gap, is an error with every output off |
| supply | the node's rail through the port's switch; no PD mini, PROG 5V or PORT PWM |
| rail | 4.90 to 5.10V before START (`NODE S3: SET THE NODE RAIL TO 5.00V ON SERVO NODE'S POWER TAB`): the programmer's sessions run at 5.00V, and the run switches neither the rail nor the port |
| programmer | KST and HITEC D series through the page tunnel ([Programmers on a node port](#programmers-on-a-node-port)); the port's switch cycles the servo for each session |
| ARM | the 2s hold on the panel for the whole run, on a paired node with APP MODE on, with no other port on and its set point at 4.90 to 5.10V ([The panel's grant](Nodes-servo.md#the-panels-grant)). Otherwise the ARM row reads `2s HERE, 2s ON NODE`: the run's first switch to ARMED opens the node's RUN card (`ARM FOR ONE RUN`), and its hold grants the run ([The run grant](Nodes-servo.md#the-run-grant)). With the node ARMED before, START is refused. The switches to ARMED after each programmer session take no card. The sequence and the run wait up to 12000ms for each switch (the card closes at 10000ms, the panel gives up at 11000ms, one more second for the frame that reads it). The grant ends with the run, a STOP, every error, the link, the Dial or the screen left; the next run needs a new hold |
| stall | the node's stall rule on the port, 1.00A for 400ms: 8 of the node's 50ms sense windows, at either stream rate (20 or 10 packets a second). The run asks the stream at 20 packets a second. The panel judges the windows it receives too, each once, and stops 2 windows after the node's rule; a window the stream did not carry (at 10 packets a second every second one) is never counted, and the panel's row starts again after it. A window without the port's current reading starts both counts again |

Each switch to ARMED sets the port up first, while the node is SAFE: its
MIN_US and MAX_US to the run's pulses, its SLEW to 0, its command to the
middle, its pulse on. The range is PULSE MIN to PULSE MAX; for RUDDER AUTO
widened to its margin's for every NEUTRAL from 1360us to 1640us, as its RANGE
row judges it (936 to 2064us at 10% on
STANDARD PWM); for a Hitec D series LIMIT RUN 850 to 2150us. It is symmetric
about PULSE CENTER, so the middle, where the pulse stands as the node arms, is
the pulse the run's ramps start from. The port's CMD has
1000 steps across it, 1.1us a step at 10% and 1.6us at 50%. The three values are kept in the
IOmcu's flash and written only where they differ. A port not set up within
1000ms, or one that refuses a write, refuses the ARM: no card opens and the
pin stays quiet. After the run the port's pulse is switched off again. TEST
drives an OUTPUTS slot, whose CHAN_CFG SLEW the node's IOmcu applies itself:
it refuses START on PORT for a SLEW other than 0
(`NODE S3: THE NODE LIMITS THIS OUTPUT'S SPEED TO 0.1%/s. TICK PROG PORT ON OUTPUTS`, SLEW in tenths of a percent of the span a second). From its start
to its end a run holds the port as START found it: its ARMs after each
programmer session and its range check use it, also when the session
lets the page tunnel's snapshot of the node expire (2500ms), and OUTPUTS
writes no node binding meanwhile.

An ARM + START sequence that fails before the run starts (its ARM not
taken within 12000ms, a row refused under it) sends the node SAFE, the
port OFF and the rail OFF, and switches no local supply.

The READY rows of a node port: PORT names the programming port or
SOURCE (the table above), and a tap on it asks SOURCE BENCH where that is
the reason; METER the stream (`NODE
S3`, or `NO CHANNEL STREAM`); RAIL (LIMIT RUN) and SUPPLY (`NODE RAIL`) the
rail and the port's switch; PWM reads `--`.

What ends a run on a node port, each with SAFE, the port OFF and the rail
OFF asked at once (an error switches every output off),
and the report's `ABORTED` line naming the reason:

| End | Report reason | Error |
| --- | --- | --- |
| STOP RUN, on the press | `stopped by the operator` | no |
| the panel's STOP | `STOP` | no: the STOP stands already |
| an error of the bench, a Dial loss | `ERROR` with its site, `ERROR DIAL` | no: the STOP stands already |
| the node's link without a frame for 500ms | `Servo node lost` | yes |
| no window for 300ms | `Servo node lost` | yes |
| a window late twice within 10s: 2 stream periods plus 50ms or more (150ms at 20 packets a second, 250ms at 10); one late gap rides | `Node windows late 2x in 10s` | yes |
| the node leaving ARMED while the run drives | `Servo node left ARMED` | yes |
| the node's stall stop | `Stall stop on the servo node` | yes |
| the panel's stall judgment | `above Stall threshold for 1s` | yes |
| a programmer session through the page tunnel unanswered 1000ms | `Node session cut: 1000ms` | yes |
| a rail trip | `supply tripped` | yes |
| the run's own protections: a sample at 3.0A, the meter's end, LIMIT RUN's stall rule and a window without the rail; RUDDER AUTO's binds and the angle source | the run's reason (`a sample at 3.0A or more`, ...) | yes |
| the run's own outcomes: the bench not switched within 12000ms, a programmer step, what the servo holds | the run's reason | no; every output off |
| a pulse past the port's range, which the node would hold at its end | `Pulse past node channel range` | yes |

Every end marked an error counts as one: the panel latches its STOP and
the alert band reads `SERVO NODE RUN ENDED: <reason>. SAFE, ALL OUTPUTS
OFF`.

Limits on a node port:

- The grant of the RUN card ends after 30000ms of SAFE without a switch to ARMED;
  the next switch then opens the RUN card again. A programmer session
  longer than that needs a second hold.
- Travel time, the move's timing and the brown-out walk of SERVO > TEST
  run as SERVO NODE > TEST runs them, not as the local TEST does.
- The stall rule's 1.00A for 400ms is LIMIT RUN's; Stall threshold of
  SERVO > TEST does not apply to LIMIT RUN and RUDDER AUTO.
- Not run on hardware: the run grant between sessions, the windows'
  arrival jitter on a busy radio and the brown-out walk on the rail's set
  point.

## Servo runs without a SERVO screen

`shared/ui/include/servo_run/servo_run.h` starts RUDDER AUTO, LIMIT RUN, TEST and
CENTER for another screen of the panel: a configuration, a list of what keeps
the start back, a 2s hold, the state, STOP and a result. The runs, their
guards and their files are the ones of the SERVO screens; the settings of the
SERVO screens stand unchanged after a run. The batches of
[PLANE](Planes.md) run on it.

- CENTER brings the servo of one port to PULSE CENTER and holds it there until the
  current stays within 100mA for 500ms, 1000ms after the last pulse of the move at the
  earliest. Where the servo stands is not known, so the first pulse is PULSE CENTER
  itself and the servo goes there at its own speed, without the ramp. Then every output goes off
  and the bench goes SAFE. A servo not at rest in 5s ends the run with
  every output off. The result holds two currents, each the mean of 50ms windows:
  the highest one, the move included, and the one at rest. A highest
  current under 20mA ends CENTER as FAIL, no servo seen: the least current a
  movement is told by. A servo that stood at PULSE CENTER and holds with
  less ends the same way. A current at rest over 150mA ends it as FAIL, blocked
  or loaded at rest. That is the rise over the free current at which LIMIT RUN sees a
  bind, counted from 0. The limits 100mA and 150mA are chosen, not
  measured. CENTER runs at 5.0V, reads no servo and writes no file.
- RUDDER AUTO and LIMIT RUN can ask after a first move, before anything is
  written: the servo goes from PULSE CENTER 20% of the way to PULSE MAX, 100us
  at most, stays there, and the change of the angle is given, with the
  angle node gravity before and after, which shows the hinge line. The caller answers go on or end. The
  option is off unless the caller sets it.
- A run that writes can compare the servo with an expected one before its
  first write: maker, model, serial number, end points and pulses. Where they
  differ it asks. A KST or Chaservo servo tells its registers and no model or
  serial number; another 20k_sel counts as another model, while the same
  20k_sel says nothing of the model. A Hitec D series servo tells its model, a classic
  Hitec servo its name and serial number.
- STOP ends the run at once, during a question too. Without an answer in 30s
  the run ends with every output off. While the comparison waits, an error ends the
  run at once: the supply lost, tripped or off, the rail under 3.0V, the
  programmer without the port, and on a servo node port a SAFE or an error of
  the node.
- The programmer's family can be read from the servo: the run connects as the
  maker the servo's label names, KST without one, and as the next while no
  servo answers. A maker without an answer is no error while another is left;
  with none left the run ends with every output off and code 201. LIMIT RUN
  and RUDDER AUTO program at 5.0V. LIMIT RUN refuses
  a Hitec servo whose pulses, 850us to 2150us for the D series and 900us to
  2100us for a classic one, are not inside PULSE MIN and MAX. Where a family tried after
  the first one is concerned, the list before the start holds a warning.
- TEST takes 4.8V, 6.0V, 7.4V or 8.4V. With ANGLE SOURCE NODE the list before
  the start holds a warning: TEST moves the servo at full speed, and the angle
  node on the surface can come off. On a servo node port the caller sets MOVE
  and SAG LIMIT, and the files go to the servo's folder as
  `automatic test_nnn.csv` and `.txt`.

### Reason codes

A result names its reason with a number that stays the same over firmware
versions. 1 to 99 is a person's end: the verdict is STOPPED. From 100 on the
verdict is ABORTED, FAIL or NOT STARTED. The names are those of
`servo_run_code_t`.

| Code | Name | Reason |
|------|------|--------|
| 0 | `SERVO_RUN_C_NONE` | no reason: the run passed, or none ended |
| 1 | `SERVO_RUN_C_STOP` | STOP pressed: the panel's, or the run's own |
| 2 | `SERVO_RUN_C_LEFT` | the screen left, or the run released by its caller |
| 3 | `SERVO_RUN_C_SETTINGS` | a setting of the run changed |
| 4 | `SERVO_RUN_C_DECLINED` | a question of the run answered with its end |
| 5 | `SERVO_RUN_C_NO_ANSWER` | no answer in time: 30s, 300s for an end near the center |
| 100 | `SERVO_RUN_C_BENCH_STOP` | a stop no person pressed: the far end, a dead touch, an error. The text of this and any other reason names the site of an error behind it, `ERROR TOUCH` |
| 101 | `SERVO_RUN_C_DISARMED` | the bench went SAFE under the run, by DISARM or by an error |
| 102 | `SERVO_RUN_C_LINK` | the link to the IOmcu lost |
| 103 | `SERVO_RUN_C_TOUCH` | touch events lost |
| 104 | `SERVO_RUN_C_NO_SWITCH` | the bench did not go SAFE or ARMED when asked |
| 105 | `SERVO_RUN_C_FAULT` | a fault of the IOmcu on the band during a start or CENTER's row |
| 110 | `SERVO_RUN_C_SUPPLY_LOST` | the supply does not answer |
| 111 | `SERVO_RUN_C_SUPPLY_TRIP` | the supply tripped |
| 112 | `SERVO_RUN_C_SUPPLY_OFF` | the supply's output went off |
| 113 | `SERVO_RUN_C_SUPPLY_STALE` | no new reading of the supply for 1.5s |
| 114 | `SERVO_RUN_C_SUPPLY_NOT_ON` | the supply's output did not come on |
| 115 | `SERVO_RUN_C_SUPPLY_SET` | a set point not taken |
| 116 | `SERVO_RUN_C_SUPPLY_CAP` | a step past the supply's limits |
| 117 | `SERVO_RUN_C_SUPPLY_CC` | the supply in constant current |
| 118 | `SERVO_RUN_C_SUPPLY_CHANGED` | set points or the rail's voltage changed |
| 119 | `SERVO_RUN_C_RAIL_LOW` | a window without the rail's voltage |
| 120 | `SERVO_RUN_C_METER_STALE` | no window of the INA3221 |
| 121 | `SERVO_RUN_C_METER_RESET` | the INA3221 reset itself |
| 122 | `SERVO_RUN_C_METER_SILENT` | the INA3221 does not answer |
| 123 | `SERVO_RUN_C_METER_EMPTY` | windows without a current |
| 124 | `SERVO_RUN_C_METER_SETUP` | the set-up of the INA3221 is gone |
| 125 | `SERVO_RUN_C_METER_OTHER` | another meter took over |
| 130 | `SERVO_RUN_C_AS5600_SILENT` | no angle of the AS5600 |
| 131 | `SERVO_RUN_C_AS5600_GAPS` | the same twice within 10s |
| 132 | `SERVO_RUN_C_IMU_SILENT` | no angle of the IMU |
| 133 | `SERVO_RUN_C_IMU_GAPS` | the same twice within 10s |
| 134 | `SERVO_RUN_C_ANGLE_SILENT` | no angle of the angle node |
| 135 | `SERVO_RUN_C_ANGLE_GAPS` | the same twice within 10s |
| 136 | `SERVO_RUN_C_ANGLE_LOST` | RUDDER AUTO: the angle source gives none |
| 140 | `SERVO_RUN_C_NODE_LOST` | the link of the servo node lost |
| 141 | `SERVO_RUN_C_NODE_LATE` | windows of the servo node late |
| 142 | `SERVO_RUN_C_NODE_LEFT` | the servo node left ARMED |
| 143 | `SERVO_RUN_C_NODE_STALL` | the servo node's stall stop |
| 144 | `SERVO_RUN_C_NODE_SESSION` | the programmer's session through the servo node cut |
| 145 | `SERVO_RUN_C_NODE_RANGE` | a pulse past the range of the servo node's channel |
| 146 | `SERVO_RUN_C_NODE_TRIP` | the servo node's rail tripped |
| 147 | `SERVO_RUN_C_NODE_RAIL` | the servo node's rail or the port did not come on in 3000ms |
| 148 | `SERVO_RUN_C_NODE_PREP` | the servo node's port not set up: its sources, its set point or its settings not read back |
| 149 | `SERVO_RUN_C_NODE_CARD` | the hold on the servo node's card not done |
| 150 | `SERVO_RUN_C_NODE_CMD` | the servo node took no commands |
| 151 | `SERVO_RUN_C_NODE_SAFE` | SAFE asked of the servo node while the comparison waits |
| 152 | `SERVO_RUN_C_NODE_ERROR` | an error at the servo node while the comparison waits, in a start or between two ports |
| 153 | `SERVO_RUN_C_NODE_ARM` | the servo node's ARM not taken: refused, or a SAFE or an OFF came after it |
| 154 | `SERVO_RUN_C_NODE_STOP` | STOP pressed at the servo node |
| 200 | `SERVO_RUN_C_PROG` | a session of the programmer failed |
| 201 | `SERVO_RUN_C_NO_SERVO` | no servo of the programmer read |
| 202 | `SERVO_RUN_C_WRITE` | a write refused or lost |
| 203 | `SERVO_RUN_C_WRITE_CAP` | the most writes of one run reached |
| 204 | `SERVO_RUN_C_OTHER_VALUES` | the servo holds other values than the run wrote |
| 205 | `SERVO_RUN_C_MAPPING` | the end a register moves not found |
| 206 | `SERVO_RUN_C_RESERVE` | a MARGIN above 0% with a Hitec servo |
| 300 | `SERVO_RUN_C_CURRENT` | a sample at 3.0A or more |
| 301 | `SERVO_RUN_C_CLIPPED` | a sample past the range of the meter |
| 302 | `SERVO_RUN_C_STALL` | the servo stalled |
| 303 | `SERVO_RUN_C_BINDS` | the surface binds short of its throw |
| 304 | `SERVO_RUN_C_NOT_STILL` | the angle did not settle in time |
| 305 | `SERVO_RUN_C_NOT_AT_REST` | CENTER: the servo not at rest in 5s |
| 306 | `SERVO_RUN_C_SEARCH_LONG` | a search past its time |
| 307 | `SERVO_RUN_C_SMALLEST` | the servo binds at the smallest value |
| 308 | `SERVO_RUN_C_STILL_BINDS` | an end binds after the programming |
| 309 | `SERVO_RUN_C_NO_STOP` | no stop found after the write |
| 310 | `SERVO_RUN_C_BEFORE_NEUTRAL` | a free end not past NEUTRAL |
| 311 | `SERVO_RUN_C_NEUTRAL` | NEUTRAL outside the servo's pulses |
| 312 | `SERVO_RUN_C_RANGE` | the servo's pulses past PULSE MIN or PULSE MAX |
| 313 | `SERVO_RUN_C_REGISTER` | the throw needs a value past the register's range |
| 314 | `SERVO_RUN_C_NO_EFFECT` | writes do not move the surface |
| 315 | `SERVO_RUN_C_VALUE_FAR` | a value too far from its estimate, not written |
| 316 | `SERVO_RUN_C_VERIFY` | a last measure off its goal |
| 317 | `SERVO_RUN_C_STOP_SHORT` | a mechanical stop short of the throw |
| 318 | `SERVO_RUN_C_LIMITS` | TEST: a limit of its report exceeded |
| 319 | `SERVO_RUN_C_NOT_SEEN` | CENTER: under 20mA all the way and at rest; LIMIT RUN without an answer: both ends free, under 20mA all the way |
| 320 | `SERVO_RUN_C_LOADED` | CENTER: over 150mA at rest |
| 321 | `SERVO_RUN_C_AT_CENTER` | an end within 30us of the center: the current rises beside it |
| 322 | `SERVO_RUN_C_END_NEAR` | an end under 40% of its side's travel, left as it was by the person |
| 323 | `SERVO_RUN_C_ROOM` | RUDDER AUTO in a plane's batch: the servo as read turns the surface too near upright for the angle node; nothing written |
| 325 | `SERVO_RUN_C_NEW_CENTER` | FINE CENTER: the new NEUTRAL is outside 1360 to 1640us; nothing written. FINE CENTER is closed in every image (`SERVO_FINE_KST_SIGN`, [Planes](Planes.md)), so no run ends with it |
| 326 | `SERVO_RUN_C_NARROW` | LOAD RUN: under 200us between the two ends. No screen starts a LOAD RUN, so no run ends with it |
| 400 | `SERVO_RUN_C_REFUSED` | the start refused: servo_run_blocked() lists why |
| 401 | `SERVO_RUN_C_START_PWM` | the start: no pulse on the port |
| 402 | `SERVO_RUN_C_START_5V` | the start: PROG 5V did not come on |
| 403 | `SERVO_RUN_C_START_PD` | the start: the PD mini did not come on |
| 404 | `SERVO_RUN_C_START_ARM` | the start: no ARMED |
| 405 | `SERVO_RUN_C_START_RUN` | the run refused its start |
| 406 | `SERVO_RUN_C_START_FAILSAFE` | the start: the IOmcu's failsafe stands |

## Prerequisites

Current sensing on the servo rail. The limit search reads the INA3221
channel that watches the tester's target, wired and
fitted in SETUP > SENSORS, and nothing else. The synchroniser
needs a sensor for the combined current of both outputs; it is not fitted, so the synchroniser runs only against a simulated
servo. The defaults are from `servo_limit_defaults()` in `shared/servo/` and
`servo_sync_defaults()` in `test/host/`. The
automatic test reads the INA3221 or the PD mini, or runs on the panel's
supply model. Programming LEFT ANGLE and RIGHT ANGLE needs the programming
port ([Servo programmer](ServoProgrammer.md)).

The IOmcu's PWM (pulse-width modulation) driver generates the pulses;
[DShot and the output drivers](DShot.md) describes it. Planned work is
listed in
[STATUS.md](https://github.com/subtilitas/rcbench/blob/main/STATUS.md).
