---
screen: none
title: Rudder deflection
order: 23
---

# Rudder deflection

First time here? [Measure how far a control surface moves](https://github.com/subtilitas/rcbench/wiki/FirstRudder) shows every step with pictures.

RUDDER on the [SERVO](servo.md) hub drives one servo and displays control-surface deflection. It shows degrees from a zero point and, when the surface length is entered, millimetres at the trailing edge. ANGLE SOURCE selects the AS5600 output encoder or IMU: a tap on the ANGLE row opens [its list](#the-angle-source). Like MEASURED on LIVE, the reading is signed in the direction of the commanded angle. The right card shows the PORT button and READY's rows: PORT, ANGLE, ZERO, SUPPLY and ARM. ARM in the footer switches PORT PWM and the supply on where they read off, then arms ([SERVO, ARMED](servo.md#armed)).

![RUDDER while SAFE](view:servo-rudder)

## The readout

| Part | Shows |
|---|---|
| DEFLECTION | the angle from ZERO, -180.0 to +179.9° from the AS5600, -180.00 to +180.00° from the IMU, from 100.00° on in smaller digits; before ZERO the angle from the AS5600's ENC CENTER, or from the IMU's count 0; `---` without a reading |
| TRAILING EDGE | L x sin(deflection) for a LENGTH of L mm: what a ruler held upright at the trailing edge reads, signed |
| MAX | the largest deflection each side since ZERO or RESET MAX, in ° and in mm |

The mm are the trailing edge's distance from the neutral plane, not the arc it travels. At 30° a surface of 100mm reads 50.0mm.

## The side view

The side view sits to the right of the status lines, with the leading edge on the left. It shows the fixed surface in grey, the hinge, and the flap as a cyan wedge at the angle shown by DEFLECTION. Positive deflection raises the trailing edge. Ticks mark 0, ±30, ±60 and ±90°; dashed lines mark each side's MAX. The drawing stops at ±90°, while the numeric reading continues beyond it. The drawn flap length stays fixed. Without a reading, the flap is dimmed on the neutral line.

![The surface at -85.0°](view:servo-rudder-85)

## LENGTH

LENGTH is the distance from the hinge line to the trailing edge: 0 or 10 to 500mm in 1mm steps. It survives a restart. Tap it to open the keypad. Values from 1 to 9mm are refused with `0 or 10 to 500mm`. At 0, the display shows only degrees and asks for LENGTH in the mm column.

![LENGTH not set: degrees alone](view:servo-rudder-nolength)

## Driving the servo

![RUDDER while ARMED, at 2000us](view:servo-rudder-armed)

| Control | SAFE | ARMED |
|---|---|---|
| 1000us, 2000us | refused; drawn dimmed | commands that pulse, held to TRAVEL and the pulse range of the type in force |
| CENTER | refused; drawn dimmed | commands PULSE CENTER plus TRIM |
| Rotary knob | refused; the turn is not kept | moves the horn from the commanded value, as on LIVE; refused while AUTO runs |
| -10us, +10us | refused; drawn dimmed | moves the commanded pulse 10us; held, it repeats after 0.45s at 8 steps a second and from 2.25s at 30; a hold stops at TRAVEL or at PULSE MIN or MAX, whichever comes first |
| ZERO | takes the current angle as the neutral and clears MAX; grey without a reading; a zero on the AS5600 is saved and comes back after a restart; a zero on the IMU lasts until the restart, since its link is not authenticated; another ANGLE SOURCE, the IMU's other AXIS, SIGN or algorithm, or a ZERO or CLEAR ZERO in [Wireless](setup-wireless.md#the-imu), drops the zero and MAX | the same; refused while AUTO runs |
| RESET MAX | clears MAX; the zero stays | the same; refused while AUTO runs |

-10us and +10us stand right of RESET MAX while SETUP > PANEL's Rotary knob is OFF, or ON with a knob that does not answer; a knob that answers hides them. A knob sensor that answers with no magnet over it counts as answering, since it reports no magnet status: set Rotary knob OFF to get the keys. 1000us, CENTER, 2000us, -10us and +10us act on press, and the pulse stays when you let go. LENGTH, ZERO and RESET MAX act when you release a tap on them. PULSE below the buttons shows the commanded pulse. DISARM, STOP or leaving the screen switches the bench to SAFE. [RUDDER AUTO](#rudder-auto) programs the end points on a screen of its own.

## TRAVEL USED

TRAVEL USED under the status lines tells how much of the servo's travel the deflection you want uses, for a servo that is not programmed. Tap ZERO, hold ARM and tap 1000us, then 2000us: MAX takes both ends. Then tap TRAVEL USED.

![TRAVEL USED on RUDDER: 44% of the travel](view:servo-rudder-travel)

TARGET - and TARGET + are the deflection wanted each way; RUDDER AUTO takes them for 1000us and 2000us. From 80% to 100% the line reads GOOD. Otherwise it gives a factor for the servo arm and one for the rudder horn: change one of them, tap RESET MAX and drive both ends again. BACK closes the view. The same card for a servo that RUDDER AUTO programs: [TRAVEL USED after a run](#travel-used-after-a-run).

## The angle source

A tap on READY's ANGLE row, with a reading or without, opens the ANGLE SOURCE list over the left card on a SAFE bench. ARMED or during a run the tap is refused with the reason in the band. The list holds up to 10 entries:

| Entry | A tap |
|---|---|
| `AS5600` | sets ANGLE SOURCE AS5600 and closes the list |
| `AS5600: OFF IN SETUP` | opens the AS5600 entry of [Sensors](setup-sensors.md); the home tag returns here |
| a sensor, `HC-06 00:0C:BF:08:19:29 P -50dBm`: name, its full address, its type (`P` public, `R` random), the signal; in two columns on two lines | binds it, switches the IMU on and sets ANGLE SOURCE IMU |
| `NO IMU FOUND` | the last scan found none; the tap names the usual causes in the band |
| `NO OTHER IMU FOUND` | the last scan found none while the bound sensor is connected: a connected sensor does not advertise, so its row above stays the only one |
| `SEARCH FOR IMU` | switches the IMU on if it is off and scans for 10s once Bluetooth LE runs; the list stays open and shows `SCANNING: 10s`, then the sensors found |
| an angle node, `rcbench-ang-3A10 -52dBm`, with ANGLE NODE ON in [Wireless](setup-wireless.md) | binds it and sets ANGLE SOURCE NODE; while a node scan runs only the bound node takes a pick |
| `NO NODE FOUND` | the last node scan found none |
| `SEARCH FOR NODE` | scans 10s for angle nodes; the list stays open |

The source in force is in the accent colour. With the IMU on and no sensor bound, opening the list starts a scan by itself.

![The ANGLE SOURCE list: the AS5600 in force, two sensors found](view:servo-rudder-angle)

![Six sensors found in two columns, two of them with the same address end](view:servo-rudder-angle-many)

![A scan under way](view:servo-rudder-angle-scan)

![The AS5600 off in SETUP, a scan that found none](view:servo-rudder-angle-none)

## The state lines

| Line | Reads |
|---|---|
| `ANGLE: AS5600`, `ANGLE: IMU X+` | the source reads; the IMU is named with its AXIS and SIGN |
| `ANGLE: AS5600 OFF IN SETUP` | the AS5600 is off on SETUP > SENSORS |
| `ANGLE: AS5600 NO READING`, `ANGLE: IMU X+ NO READING` | on, and no reading arrives; the IMU also while it is off or not connected |
| `AS5600 SEES NO MAGNET: CHECK IT` | the sensor reports no magnet |
| `ANGLE: NO LINK` | no link to the IOmcu, the RP2350 board |
| `NO ZERO SET: TAP ZERO AT CENTER` | ZERO not taken yet |
| `ARM FIRST` | the bench is SAFE |

## RUDDER AUTO

RUDDER AUTO, a tile of its own on the hub, programs a KST, Chaservo or Hitec servo on the programming port so that 1000us and 2000us produce the deflection specified for each side. Its SERVO, KST/CHASERVO, HITEC D SERIES or HITEC CLASSIC, is RUDDER AUTO's own saved choice, apart from LIMIT RUN's; a tap on the READY card's SERVO row picks it. The third line identifies it, for example `SERVO HITEC D SERIES`.

The left card holds the readout, the targets, MARGIN and TOLERANCE, ZERO and RESET MAX, the side view and the state lines. The side view shows the two targets as amber dashed lines: 1000us on the negative side and 2000us on the positive side, or the sides measured by the last run.

![RUDDER AUTO on the bench's outputs: PORT red, the hold grey](view:servo-rudder-auto)

| Row | Sets |
|---|---|
| 1000us, 2000us | the target deflection of that side, 0.5 to 90.0°, 20.0°; with LENGTH set the mm at the trailing edge beside it |
| MARGIN | KST and Chaservo only, 0 to 50%, 10%: each side of the servo's pulse range extends by MARGIN's % of its span from the servo's NEUTRAL, PULSE LOWER 1000us - (NEUTRAL - 1000us) x MARGIN and PULSE UPPER 2000us + (2000us - NEUTRAL) x MARGIN: 950 to 2050us at NEUTRAL 1500us and 10%, 680 to 2180us at NEUTRAL 1640us and 50%. 1000us and 2000us still reach the target; by the linear map 2050us reaches 22.0° for 20.0°, so a radio's trim past 2000us still moves the surface. On a Hitec servo it reads 0% and a tap shows `MARGIN ONLY WITH KST/CHASERVO: SET IT TO 0`; the stored value stays for KST |
| TOLERANCE | how near the target a measure has to be, 0.1 to 5.0°, 0.5°. Each target must exceed 2 x TOLERANCE; otherwise the hold is refused and the first state line reads `RAISE THE TARGETS ABOVE 2 x TOLERANCE` |

The first state line shows the pulse range a run leaves the servo with and its ends by the linear map, for example `PULSES 950-2050us: 22.0°, 22.0°`, the 950us end first. Only the limit search drives the extended ends; every measure after it drives 1000us, 2000us and the center. What a KST does with a pulse past its PULSE UPPER is not documented and not measured.

### READY

The READY card on the right lists what the start needs, one row each: PORT, SERVO, METER, ANGLE, ZERO, RANGE, PROGRAMMER, the supply (PROG 5V on the [rbmod carrier](https://github.com/subtilitas/rcbench/wiki/Carrier), PD MINI where the PD mini feeds the servo), PORT PWM and ARM. PROG 5V reads `ON 5.0V` and PD MINI, with SUPPLY's SET A, `ON 5.0V 2.00A`; a tap on a PD MINI that is not red opens SET A's keypad ([The current limit](servo.md#the-current-limit)). [The READY signs](servo.md#the-ready-signs) show each row's state. Targets inside twice the tolerance have no row: the first line then reads `1 MISSING: TAP TOLERANCE`. A tap on PORT opens the port choice, on SERVO the three families over the left column, on RANGE the [servo profile](servo-settings.md) on PULSE MIN, on ANGLE the [ANGLE SOURCE list](#the-angle-source), on a red ZERO it takes the zero, on a red METER it opens [Sensors](setup-sensors.md), on a red PD MINI with `PD MINI: 5.0V OUTSIDE ITS LIMITS` [SUPPLY](supply.md) > OPTIONS > LIMITS. A tap on another red row names it in the alert band. The line under the rows is the meter the run reads.

![On the rbmod carrier, SAFE: PROG 5V, PORT PWM and ARM with an arrow, the hold green](view:servo-rudder-auto-rbmod)

### ARM + START

With an angle node, hold ARM on LIVE first, the control surface still free. The servo moves to PULSE CENTER at its own speed. Clip the node on once the servo stands there, then open RUDDER AUTO; the servo stays where it is. After a STOP, a FAIL or an error take the node off before the next ARM and do this again.

First take ZERO with the surface at neutral. Then hold HOLD 2s: ARM + START in the footer. The hold sets a PD mini to 5.0V, switches PORT PWM on, then PROG 5V or the PD mini's output. It waits up to 1000ms for both to read back ON, the PD mini at 5.0V, and for a meter window taken after that, arms, waits up to 500ms for ARMED, and starts the run. The pulse runs only from the ARM. The button shows the step in amber, the first line `START, STEP 3 OF 5: READ-BACK`. A tap on it stops the sequence. During the steps the left card, OPTIONS and the READY card take no press, and the run starts on the settings the hold fired on. While the run runs it reads STOP RUN; a press ends the run at once.

![The sequence waiting for the PROG 5V's read-back](view:servo-rudder-auto-start-rbmod)

A step that fails names itself in the alert band and on the first line, for example `PROG 5V FAILED: NO ANSWER IN 1000ms. CHECK THE CAN CABLE, HOLD AGAIN`, and switches every output off: the bench is SAFE, PROG 5V and the PD mini's output off.

![PROG 5V not read back in 1000ms](view:servo-rudder-auto-failed-rbmod)

The run reads the servo and, for KST, sets its pulse range to MARGIN's from the NEUTRAL it read: 950.4 to 2049.6us at NEUTRAL 1500us and 10%, the KST's 0.8us steps rounded toward the center, 1000.0 to 2000.0us at 0%. A NEUTRAL outside 1360 to 1640us ends the run at the read with `NEUTRAL outside 1360-1640us`, before any write. SERVO PULSES, LIMIT RUN's setting, does not change it. Where the bench's PULSE MIN and PULSE MAX are narrower than MARGIN's range, the run widens them to it at its end, for the session, and never narrows them; the report names it, `PULSE MIN/MAX 1000-2000 -> 950-2050us`, and the third line the range in force, `MIN/MAX 950-2050us`. Every move is a ramp of 500us in 1.0s at every MARGIN, not a step, for the sake of an angle node clipped to the surface; the times below count from its end. For each side it drives the servo to the center, waits there until the angle is settled, then commands the end pulse, so every end is reached from the center side; it waits for the angle to remain still for 500ms, then writes a new end point. With the IMU only the IMU axis must stay still; the other axes may move. With the IMU it also waits until the angle has stayed within IMU precision, 0.10° by default, for IMU settling time, 3.0s by default ([SETUP > WIRELESS > IMU](setup-wireless.md#the-imu)): the sensor keeps creeping for several seconds after the servo stops. With the defaults a measure takes 6.5s to 10.4s after the surface arrives on the BWT901CL in 6-AXIS, within 0.07° of where the reading settles, and a run with one write a side takes about 140s to 200s, the search 43s to 50s of it. With an IMU filter above 1 it waits until the filtered angle has settled too. A measure waits at most 3000ms, plus on the IMU 10000ms and IMU settling time, plus the filter's longest settle; the report names the wait, and a surface not settled by then ends the run with `surface not settled in time`. It makes at most 8 writes per side, each in a separate programmer session at 5.0V with the servo switched off and on ([The supply: 5.0V](servo.md#the-supply-5-0v)); a PD mini stays set to 5.0V after the run, its output off. The limit run's current guard remains active throughout. A stall before the goal ends the run with `surface binds at x°`.

Every run starts with LIMIT RUN's search, before anything else is driven: from the center out in 10us steps to MARGIN's range from the NEUTRAL, 950us and 2050us at NEUTRAL 1500us and 10%, 936us and 2036us at NEUTRAL 1640us, first the 1000us side, then the 2000us side. A position drawing more than 1.8 x the free current and 0.15A over it is bound; the side's end lies 25us back toward the center. The search programs nothing. It holds the servo at 1000us and at 2000us on its way and takes the first measure there, with the same settle rule. Where the servo stands past that pulse, it goes to the center first, so every measure reaches its pulse from the center side. The first line reads `SEARCH 1230us: STEP 28 OF 100`, the fourth the ends, `LOW END 995us, HIGH END FREE`. The ends cap every later pulse. An end inside 1000us or 2000us is held for its angle, reached from the center too. Short of TARGET by more than TOLERANCE, the run ends with `STOP AT 1225us BEFORE TARGET`, no write, every output off. Otherwise the stop lies past the target: that side is measured at its end from then on, each angle scaled to 1000us (2000us) by the linear map, and the writes take the throw shorter. The report and the CSV list every step: pulse, current, angle.

Which end point moves which side: on a Hitec D series servo set to CW, LEFT END is the 1000us side and RIGHT END the 2000us side. On every other servo the first write finds it: the end point of the side's name first, the other one when the side does not move. A side that already meets its target gets no write; the other side's first write finds both. Two writes in a row that do not move their side, or move it the wrong way, end the run with `writes do not move the 2000us side` (or the 1000us side). No write moves an end point more than 50% away from the first estimate the run makes for it (its value at the read x goal / first measure); one that would ends the run with `end point too far from its estimate`. A write counts once its expected change is at least TOLERANCE; it moved the side when the angle changed by half the expected change or by TOLERANCE, whichever is smaller. Every end switches the bench to SAFE and the supply output off. During the run, ZERO and RESET MAX are locked.

After a run that wrote, the run measures 1000us, 2000us and the center once more (VERIFY), each with the same rule, and ends at the center. A STOP on that last way switches every output off at once and keeps the PASS, with `ENDED ON THE WAY BACK` on the third line; a lost angle source ends nothing there. Each end comes from the center as in the main pass, the center from 2000us. Each end must lie within TOLERANCE of its target, the center within TOLERANCE of ZERO. All three are measured; one outside ends the run as FAIL, for example `center outside the tolerance at verify`. The fifth line shows the three, `VERIFY +0.03°, -0.02°, CENTER +0.05°`, in the order 1000us, 2000us, center: each end from its target, the center from ZERO; red at the first one outside, green once all three are within. The report lists them under VERIFY. After a PASS the last line says whether the servo has power, `SERVO POWER IS OFF` or `SERVO HAS POWER: SWITCH ITS SUPPLY OFF`: read it before you reach for the linkage. A run that wrote nothing does not verify: its two measures were taken after the last change.

The second line shows the result; after a PASS it gives each end point before and after as the programming page shows it, with the unit: `counts` for a Hitec D series servo (8192 the center, as on the HITEC page's TRAVEL), `raw value` for KST and a classic Hitec servo. The third names the report, RUDDRnnn.TXT; GRAPH right of TOLERANCE then opens RUDDRnnn.CSV in the graph on [Logs](logs.md), and the home tag there returns here. If an unsuccessful run wrote settings or interrupted a write, it instead shows `RESTORE: KST001` with the backup file's name, `RESTORE: HITEC001` for a Hitec servo, until a read or write on the KST or HITEC page shows the values before the run or values the run did not leave.

With the IMU as ANGLE SOURCE on AXIS Z (yaw), the ANGLE row reads `IMU YAW DRIFTS: TURN IT, SET IMU AXIS X OR Y` in red and the hold is refused, in 6-AXIS and in 9-AXIS: yaw drifts about 2.4° in 100s in 6-AXIS and settled 38° off in 9-AXIS on the bench, more than TOLERANCE. Roll and pitch hold to gravity. Turn the sensor 90° so the hinge is its X or Y axis. A tap on the row offers `USE IMU AXIS X (ROLL)` and `USE IMU AXIS Y (PITCH)`; a pick sets and saves it. Another axis or algorithm needs a new ZERO.

With ANGLE SOURCE NODE the ANGLE row shows the [angle node](setup-wireless.md)'s state. `NODE NOT LINKED`, `HINGE TOO STEEP` (`LAY THE MODEL SO THE HINGE IS LEVEL`: under 0.50g of gravity on NODE AXIS) and `NODE NOT CALIBRATED` are red here and refuse the hold. `NODE WARMING UP` (its angle still drifts, and the ZERO of LIVE and of SETUP is refused) and `NODE BATTERY LOW` are amber. On TEST and LIMIT RUN only `HINGE TOO STEEP` is red; on RUDDER every state is amber.

![RUDDER AUTO's OPTIONS list](view:servo-rudder-auto-settings)

RUDDER AUTO's OPTIONS list holds the targets, MARGIN, TOLERANCE, SERVO, SERVO PULSES and ANGLE SOURCE, then CURRENT and Wait before PWM as on [LIMIT RUN's list](servo-settings.md#the-limit-run-s-settings): CURRENT is SUPPLY's SET A, and Wait before PWM the KST programmer's wait the run's LEAVE sends. Then DUT name, Run note and User logs: the hub's name, which heads the report, the hub's note, which the CSV's `info` column carries, and SETUP > SD CARD's switch. With User logs OFF the run writes neither RUDDRnnn.TXT nor RUDDRnnn.CSV. The READY card holds ten rows, the most it has room for, so User logs is a list row here.

### TRAVEL USED after a run

After a run TRAVEL USED stands in the READY card's place. It tells how much of the servo's whole travel the control surface uses. From 80% to 100% the card reads GOOD. Below that the servo turns too little for the deflection: it gives away torque, and the play of its gears shows more at the surface. Above 100% the linkage cannot reach the target.

![TRAVEL USED: 44% is too little, two ways to 98%](view:servo-rudder-auto-travel-rbmod)

Change one lever, not both: the servo arm by the factor on the card, 0.5x for half its length, or the rudder horn, 2.0x for twice its length. The number on the right is the share used after it. Then run RUDDER AUTO again; it measures the new linkage and writes the end points for it.

FULL TRAVEL is the KST or Chaservo end value that stands for the servo's whole travel, 150 from the start; a tap types it, 50 to 255. A Hitec servo's travel counts as read. READY brings the READY card back, TRAVEL over GRAPH shows TRAVEL USED again. It is hidden while the bench is ARMED. The report holds the same figures under LINKAGE.

## What the angle is

The AS5600 measures the servo output shaft. A linkage can make the control surface's deflection differ from the shaft reading; that difference is not measured. The IMU measures the object it is attached to. Mounted on the surface, it measures the surface's own angle.
