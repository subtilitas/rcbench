# Balancing

<sub>**English** · [Deutsch](Balance-de.md)</sub>

First time here? [Balance a propeller](FirstBalance.md) shows every step with
pictures, for a propeller with two blades.

![BALANCE, the TEST RIG pane: the sensor sits on the motor mount, the second sensor looks at a line on the motor bell](img/balance-rig.png)

BALANCE helps you balance a propeller or a ducted fan. The panel tells you where a
balance weight goes and how heavy it has to be. After that the motor runs more
smoothly.

## What you need

- **The balance node.** It is a small add-on device: a sensor on a cable and a box
  with a battery of its own ([The nodes](Nodes.md)). Without the node the screen
  shows example values only and the word SIMULATED.
- **A motor fixed in place** that already runs on MOTOR & ESC
  ([Motor & ESC](Screens-bench.md#motor--esc)).
- **A trial weight of 0.50g,** for example a piece of tape, weighed on a fine
  scale.
- **A paint pen** for a line on the motor bell.

## Connect it to the panel once

1. Press RESET on the node. Its light blinks blue: it waits for the panel. On the
   panel open SETUP > WIRELESS in the menu. Tap BALANCE NODE on the left.
2. Set Balance node to ON with `>`. Wait until the left list stops showing
   BLUETOOTH STARTING.
3. Tap Scan for node and wait 10s.
4. Tap your node, then BIND.
5. Tap SEARCH at the top left, then SAVE. The left list shows REPORTING.

## Fit the sensors

1. Screw the vibration sensor firmly to the motor mount, as close to the motor as
   possible. Foam or soft tape damps the measurement and makes it wrong.
2. Draw a line on the motor bell, in line with blade 1. Light on a dark bell, dark
   on a light bell.
3. Point the second sensor at this line. It tells the panel where blade 1 is.

On a finished model the sensor sits on the firewall:
[Sensor placement on a complete aircraft](#sensor-placement-on-a-complete-aircraft).

## The first balancing

![BALANCE on MOTOR & ESC: the next step in green at the top, BASELINE and TRIAL 0° below it](img/motor-balance-step1.png)

Never stand beside the running propeller, always behind it. Before you touch the
propeller: DISARM (switch off), wait until it stands still, unplug the battery of
the ESC.

1. Open MOTOR & ESC in the menu, stay on LIVE and tap BALANCE.
2. Choose PROPELLER or EDF (ducted fan), the number of blades and 2 RUNS.
3. Hold ARM (switch on) for 2s. Open the throttle until the motor runs evenly, and
   note the value.
4. Tap BASELINE and wait 2s. Then tap DISARM (switch off).
5. Tape the trial weight to blade 1.
6. Hold ARM for 2s, open the throttle up to the orange mark on the THROTTLE bar
   and tap TRIAL 0°. The mark is the throttle of BASELINE, and the motor gets no
   more than that, even with the bar beyond it. Wait 2s and tap DISARM.
7. The line at the top gives the result, for example `DONE: REMOVE THE TRIAL, ADD
   0.35g BETWEEN 1 AND 2`. Take the trial weight off and stick the balance weight to
   that place.
8. To check: tap CLEAR and measure again from step 3.

The green button is always the one to press next.

## Extras

- **Without the second sensor:** Choose 4 RUNS. You then tape the trial weight to
  three places, one after the other. With two blades
  [3 RUNS](#three-runs-without-an-index) works too.
- **Another trial weight:** Set its weight under SETUP > WIRELESS > BALANCE NODE >
  Trial mass.
- **The BALANCE tile in the menu** shows the same place large on the propeller, and
  two pictures for fitting the sensors.

## Details

A balance result consists of a magnitude and an angle. The procedure uses
a vibration sensor and, optionally, an index sensor that provides one pulse
per revolution. Two placement errors produce a wrong result with no visible sign on
screen: a vibration sensor on a compliant mount measures a filtered version of
the bearing's motion, and an index mark on a blade produces one pulse per blade
instead of one per revolution.

## Screen setup

![The rotor and where the mass goes](img/balance.png)

Set the blade count (2 to 12) and the rotor type. The screen converts the
measured angle into a blade reference ("between blades two and three") in
addition to the angle.

Press `-` or `+` to change the blade count immediately. A tap on the count opens the
keypad over both cards, 1008 x 428px with keys of 242 x 72px, its foot
4px above the alert band. OK takes 2 to 12; any other count keeps the
keypad open and names the range in the warning colour. CANCEL, OK with
nothing typed, the home tag and a tab close it and change nothing.

![The blade count's keypad](img/balance-keypad.png)

With Balance node OFF or no node bound the readings (vibration 0.42g, angle 265°,
mass to add 0.35g) are fixed values and not a measurement. A SIMULATED mark
and the words "Not measured." stand under them, in the same pill the menu
uses. Only the BALANCE pane carries the mark. With a node linked the pane
shows its readings instead ([Measuring with the balance
node](#measuring-with-the-balance-node)).

For a ducted fan the correction is given as an angle on the hub, because a
blade tip inside a duct is not accessible:

![A five-blade fan](img/balance-edf.png)

From 7 blades on the blades are drawn narrower (16px at the root, 10px
at the tip instead of 24px and 16px), so 12 stay apart at mid-span:

![An 11-blade fan](img/balance-edf11.png)

The blade count and the rotor type are not saved: the panel starts with
2 blades and a propeller after each power-up.

## Sensor placement on a test rig

![Where the sensors go on a rig](img/balance-rig.png)

- The index mark goes on the motor bell, not on a spinner. The bell rotates
  with the shaft, is rigid, is present with any propeller, and can be observed
  from below where nothing crosses the sensor's line of sight. A sensor aimed
  at a spinner from the front looks across the disc and counts blades.
- The mark is a pen line, not reflective tape. Anything attached to the bell is
  mass on the part being balanced. A dark line on a bright bell and a bright
  line (a paint pen) on a dark bell both work with the balance node.
- Draw the mark in line with blade 1. The screen counts blades and angles
  from the mark.
- Angles count from the mark in the order points pass the index sensor, which
  is against the direction of rotation.
- The vibration sensor goes on a rigid part as close to the bearing as
  possible. A compliant mount is a low-pass filter.

## Sensor placement on a complete aircraft

![Where the sensors go on an aircraft](img/balance-aircraft.png)

- The accelerometer goes flat on the firewall, not on the cowl. The cowl is a
  fairing, often rubber-mounted, and moves relative to the motor mount.
- A three-axis sensor mounted flat has two axes in the firewall's plane, across
  the shaft. Use one of those and ignore the third.
- The index mark goes on the bell. A spinner is removed for transport and
  refitted at a different angle, which invalidates the phase reference of the
  previous balance.
- Tie the aircraft down. A free-standing airframe is a spring in series with
  the measurement.

## Sensor selection

Without an index pulse there is no phase reference and balancing uses the
four-run method: a baseline run, then a trial mass at 0°, 120° and 240°. With two
blades three runs do ([Three runs without an
index](#three-runs-without-an-index)). The
method does not measure phase, so a constant sensor delay does not affect it.
It needs bandwidth: at 10,000rpm (revolutions per minute) the fundamental is
167Hz, which an IMU (inertial measurement unit) streaming fused orientation at
100Hz cannot resolve. Use an analogue sensor (piezo or analogue accelerometer)
sampled by an ADC (analogue-to-digital converter). The balance node carries an
ADXL335 or ADXL337 accelerometer and samples it with its own ADC.

With an index pulse the number of runs halves, and only the variation of the
sensor delay matters; a constant delay cancels because the trial run measures
the whole chain. An analogue sensor has a delay of about 15µs, under 1° at
10,000rpm. The balance node's ADXL with its 4.7nF filter capacitors has about
150µs, 9° at 10,000rpm, constant at one rpm. A fused IMU has about 5ms of delay, neither constant nor
specified, which is 300° at 10,000rpm.

## What the measurement needs

An accelerometer and, optionally, an index sensor. The balance node carries
both ([The sensor nodes](Nodes.md), "The balance node"): an ADXL335 or
ADXL337 axis and a TCRT5000 module on an ESP32-C6, on its own cell, sending a
report over Bluetooth LE every 250ms. A report holds the rpm, the 1x
magnitude in mg and its phase from the index, the 2x and blade-pass
magnitudes, the rms, a quality figure and flags. Without an index the node
takes the rpm over its CONTROL characteristic and reports the magnitude only.

## Measuring with the balance node

The balance node is a measurement. It drives no output, its loss while
ARMED is no error, and its keys work while ARMED.

1. SETUP > WIRELESS > BALANCE NODE: Balance node ON, then Scan for node
   (10s, SAFE only: a scan while ARMED is refused, and a switch to ARMED
   stops a running one). Scan for node opens SEARCH
   ([Screens](Screens-setup.md#wireless-search)), which lists the nodes found,
   `rcbench-bal-XXXX`, when the scan ends; Bound node opens it on the last
   list. A tap on a node and BIND bind it and keep it over a restart.
   Node battery shows the cell
   from the STATUS packets the node sends beside its reports.
2. Set the blade count and the rotor type on BALANCE or on MOTOR & ESC >
   BALANCE; both screens show one count and one rotor. The panel writes
   the blade count to the node (BLADES, 1 to 12 on the node).
3. Set Trial mass (0.01g to 20.00g, 0.50g by default) to the mass you tape
   on for the trial runs. A trial mass changed after the runs solves them
   again with the new mass and writes a new CSV row.
4. On MOTOR & ESC > BALANCE the step line names the next action and the
   key to press is green
   ([Screens](Screens-bench.md#balance-the-balance-nodes-runs)). Choose 2 RUNS
   (needs the index mark) or 4 RUNS. Run the motor at one throttle. Press BASELINE: the panel averages the
   next 8 reports, 2s. Stop, tape the trial mass in line with blade 1, run
   at the same throttle and press TRIAL 0°. With 4 RUNS, move the mass to
   120° and 240° from blade 1, against the direction of rotation, for the
   last two runs.
5. The step line shows `DONE: REMOVE THE TRIAL, ADD 0.35g BETWEEN 1 AND 2`
   and the panel writes a row to
   `BENCH/BALANCE/BALANCE.CSV`. The line under it says what became of the
   row: `Row waiting for the card`, `Row written: BENCH/BALANCE/BALANCE.CSV`
   or `Row NOT written: check the card`; `WEAK 12% effect: row
   written` carries the same with a weak result. BALANCE shows the same ADD
   and WHERE and marks the place on the rotor.

![BALANCE with a balance node linked](img/balance-node.png)

The BALANCE pane with a node linked:

| Row | Shows |
| --- | --- |
| VIBRATION | the 1x magnitude, g (the report's mg / 1000); ADC counts with a piezo; `--` without a counted revolution |
| ANGLE | the 1x phase from the index mark, against the rotation; `--` without the index |
| SPEED | the rpm of the report; `--` without a counted revolution |
| SIGNAL | the quality word, below |
| ADD, WHERE | the correction of the runs, `--` before every run is taken |

A report older than 1000ms (4 report periods) shows `--` in every reading,
never an old value. A dropped link, with Balance node ON and a node bound,
shows the same `--` and keeps ADD and WHERE of the runs taken, on BALANCE
and on MOTOR & ESC > BALANCE. The model and SIMULATED show only while
Balance node is OFF or no node is bound.

A new report repaints the four readings' values on the BALANCE pane and
nothing else; a new correction or the node coming or going repaints the
screen. The TEST RIG and AIRCRAFT panes take nothing from the node.

The quality word is the first that holds, top down:

| Word | When |
| --- | --- |
| `SENSOR LEVEL` | the accelerometer's DC level is out of its window (`RCNODE_BF_DC_OK` clear): no sensor, or a wiring fault |
| `CLIPPED` | an ADC sample at an end of its range |
| `RPM RANGE` | no-index mode: the rpm written gives a revolution out of range |
| `INDEX LOST` | the longest revolution passed without an index edge |
| `RPM NEEDED` | no rpm written and two peaks are each other's harmonic (`RCNODE_BF_AMBIG`, [the ADXL345 node](Nodes-adxl345.md#current-limitations)): type the rpm or take it from the ESC |
| `NO INDEX` | no-index mode without a counted revolution |
| `NO REVOLUTION` | no revolution counted |
| `SETTLING` | fewer than 2 revolutions behind the quality |
| `NO ANGLE` | no-index mode: the magnitude holds, the angle does not |
| `GOOD n%` | quality 90% or more |
| `FAIR n%` | 70% to 89% |
| `POOR n%` | under 70% |

**Without an index.** After 2 reports in a row without an index edge, the
panel writes the bench's rpm to the node every 250ms at most (RPM), from the
ESC's bidirectional DShot telemetry, and 0 again with the first report that has
an edge. A simulated bench gives no rpm. The four-run method needs only the
magnitudes and works in this mode; the two-run method refuses a report
without the index.

**A run fails** at once on 1000ms without a report, on a report the node
marks unusable, on a report without the index (two runs) or on an rpm
more than 5% away from the run's first report. The unusable reports, in
the order the word is chosen:

| Word | The report |
| --- | --- |
| `SENSOR FAULT` | the accelerometer's DC level out of its window: no sensor, or a wiring fault |
| `CLIPPED` | an ADC sample at an end of its range |
| `RPM RANGE` | no-index mode: the rpm written gives a revolution out of range |
| `INDEX FAULT` | the longest revolution passed without an index edge, or an edge was refused |
| `MODE CHANGED` | the index mode or the blade count changed in the report |
| `NO REVOLUTION` | no revolution counted |

A report whose quality has not settled, or whose blade-pass does not
hold, still counts: the 1x magnitude and phase stand. A trial run also fails when its mean rpm
lies more than 5% from the baseline run's (`NOT BASELINE RPM`): the
solver takes runs of one rpm only. A trial taken before the baseline is
held to it once the baseline is done, and a baseline taken again fails
each trial more than 5% from its rpm. Its key shows why; press it again.

**The runs belong to one node and one rotor.** CLEAR empties every run,
and so does each of these changes, with ADD and WHERE: another method
(2 RUNS, 3 RUNS or 4 RUNS), BLADES, PROPELLER or EDF, Balance node OFF or ON, a
node bound with another address, and a restart of the node. The panel
finds a node restart at each link-up: the node's clock in INFO lies more
than 2s from where the last report's clock and the panel's time since then
put it. An update of the node on UPDATES that installs restarts it on its
new image, and the link that comes back finds that restart, so its runs
clear; an update that ends without an install restarts nothing and keeps
them, as the update's hold leaves Balance node ON. A panel restart starts
with no runs. A dropped link and a
reconnect of the same node keep the runs, and an unbind keeps them until
another node is bound. The BALANCE tab follows no motor or ESC profile,
and a profile change keeps the runs.

**The CSV row.** `BENCH/BALANCE/BALANCE.CSV` gets a header in a new file and
one row each time the runs are solved: the method, the trial mass, the unit
(`g` or `counts`), each run's magnitude, angle (two runs) and rpm, the
solver's status (`OK`, `WEAK`, `NO_EFFECT`, `INCONSISTENT`, `BAD_INPUT`), the
mass to add, its angle, the blade count and the two blades it falls between, and
in `run0_throttle` to `run3_throttle` the throttle sent as each run ended, in %:
under a limit the limit, not the bar; 0.0 for a motor the bench does not drive.
A file whose header ends with `blade_hi` keeps that header, and its new rows
carry the four values without a name.
A row without a card is dropped with a console line, and the line under
ADD says `Row NOT written`. A file whose last byte is no line end, a row
cut by a power loss or a pulled card, gets a line end before the next
row, so the next row starts a line of its own.

**The link.** The panel reads INFO after the link comes up and takes reports
only from a node whose INFO names the balance role and protocol 1. A scan
lists a node by the role in its manufacturer data, never by its name
alone; the name comes from the advertising or the scan response. The cell
comes from the STATUS packets the node sends on STREAM; the STATUS
characteristic stays for a phone, and the panel does not read it. CONTROL
writes (BLADES, RPM) go 250ms apart at the least, so the link leaves room
for a Dial on the same radio. The setup, the blade arithmetic and both
placement guides work without the node.

## The limit of the trial runs

A trial turns the rotor with no more throttle than the first run did. The panel
takes the throttle it sends as the BASELINE run (BARE with 3 RUNS) ends, and
sends the smaller of the bar and that limit from then on. The limit only lowers
what is sent: it arms nothing and delays no STOP, and the bar keeps its value.

- **On:** with the first run done. The motor keeps its throttle at that moment.
  A throttle moved by more than 1 point during that run ends it with `RPM
  MOVED`. A run taken with no throttle from the bench, a motor driven by a
  receiver for example, sets no limit.
- **Shown:** an orange mark on the THROTTLE bar, and the line under it with the
  limit, the bar and the output
  ([MOTOR & ESC](Screens-bench.md#motor--esc)). The Dial shows the output.
- **Off:** CLEAR, another method, BLADES, the rotor or a BASELINE run that
  fails takes the run away. While ARMED the limit then stays as it was, so the
  motor does not jump up to the bar. It is gone with the next SAFE.
- **Another BASELINE run** while ARMED can only lower the limit. For one with
  more throttle: CLEAR, DISARM, ARM.
- **The option:** MOTOR & ESC > OPTIONS > `Limit in BALANCE`, ON by default. ESC
  STICK's stick positions are never held.

The limit holds the throttle, not the rpm. A pack with less charge than in the
first run turns the rotor slower at the same throttle. Once the rpm lies more
than 5% under the first run's (2% with 3 RUNS), the trial fails and the step line
reads `RPM UNDER BASELINE: FULL PACK OR LIMIT OFF IN OPTIONS`. A fuller pack turns
it faster: take less throttle.

## Three runs without an index

The ADXL345 node ([The ADXL345 balance node](Nodes-adxl345.md)) has no
index: it measures the 1x magnitude, not its angle. On a two-blade
propeller (BLADES 2) 3 RUNS finds the blade and the mass from magnitudes
alone, with a strip of tape as the trial mass:

1. Set Trial mass to the strip's mass (weigh it; 0.50g by default).
2. On MOTOR & ESC > BALANCE choose 3 RUNS. Run the bare propeller at one
   throttle and press BARE.
3. Stop, put the strip on either blade, called blade A from here on, at the
   radius the correction will go. Run at the same throttle, press
   STRIP ON A.
4. Move the same strip to the other blade, blade B, at the same radius.
   Run, press STRIP ON B.

The pane shows `ADD 1.23g ON BLADE B (2.5x)`: the mass and how many strips
it is, and the blade whose run was quieter. The line under it shows the
ratio's standard error and the part of the unbalance across the blades,
`+/-0.12x; 45mg across blades stays`: a mass on a blade does not reach it;
a mass at the hub, or on a blade's leading or trailing edge, does. From a
node without its scale (magnitudes in ADC counts) the part across reads in
counts (`+/-0.12x; 45 counts across stay`) and there is no target; the
mass is in g either way.

How it works: the strip adds the same vibration t along the blade axis, +t
on blade A and −t on blade B, 180° apart.

```
t^2    = (V1^2 + V2^2) / 2 - V0^2
a_par  = (V1^2 - V2^2) / (4 t)
mass   = strip x |a_par| / t   on the quieter run's blade
across = sqrt(V0^2 - a_par^2)
```

Two runs with magnitudes alone cannot tell "the strip was on the wrong
blade" from "the right blade, but far too heavy"; the third run on the
other blade does. A ratio under 1x means the strip is too heavy: cut it to
that share.

| Line | Means |
| --- | --- |
| `BELOW TARGET: no correction needed.` | the bare run's 1x is 0.03g or less |
| `STRIP TOO LIGHT: take a heavier one.` | the strip's effect lies within 3 standard errors of the runs' noise |
| `RUNS DISAGREE: take them again.` | no rotor gives these three magnitudes beyond 3 standard errors |

A run's mean rpm more than 2% from the bare run's fails with
`NOT BASELINE RPM` (5% for 2 RUNS and 4 RUNS). 3 RUNS needs BLADES 2; at
any other count the pane falls back to 4 RUNS. The CSV row carries
`three`, the strip's mass, the three magnitudes and rpm, the status
(`OK`, `BELOW_TARGET`, `WEAK`, `INCONSISTENT`, `BAD_INPUT`), the mass,
`where_deg` 0 for blade A or 180 for blade B, and the blade (1 for A,
2 for B).

Accuracy on random synthetic rotors (`test_vibe_three`, shared/vibe's
README): with 1% noise on each run and a strip of the unbalance's size,
the part along the blades is left at 1.1% of the unbalance at the median
rotor and 3.5% at the 95th percentile; the two-run method with an index
and 1° of phase noise leaves 2.6% and 8.0%. A strip of a third of the
unbalance leaves 7.4% and 27.5% at 1% noise; at 3% noise the guard refuses
most such strips.

## Current limitations

- After 3 RUNS the BALANCE tile shows `--` at ADD and WHERE. The result stands on
  MOTOR & ESC > BALANCE alone.
- With a two-blade propeller, 2 RUNS and 4 RUNS can place the mass between the
  blades, where there is only the hub. 3 RUNS names one blade.
- The limit of the trial runs does not hold the rpm up: it never sends more than
  the first run's throttle. Trials on a pack that sags fail with `NOT BASELINE
  RPM` until the pack is charged or `Limit in BALANCE` is OFF.
- FILES does not see `BALANCE.CSV` as busy while a row is appended. The
  file rules (`shared/files/fm_rules.c`) mark only the log being written
  and the fault log busy. A delete or a move of the file in the few ms of
  an append can lose that row; the line under ADD then says
  `Row NOT written` only when the write itself fails.
