---
screen: MOTOR
title: Motor and ESC
order: 10
---

# Motor and ESC

MOTOR & ESC drives an ESC (electronic speed controller) and records a run: voltage, current, power and rpm over time. It opens from the MOTOR & ESC tile on the [menu](overview.md), always on LIVE. First time here? [Connect and test a motor](https://github.com/subtilitas/rcbench/wiki/FirstMotor) shows every step with pictures.

## The layout

The top strip has two tasks: LIVE and PROGRAM. Tap a task to switch to it. LIVE retains its selected view, PLOT, TABLE or BALANCE, when you return. RENAME LOG on the right of the strip gives the last MOTOR log a label ([The log of a run](#the-log-of-a-run)).

| Task | The left column |
|---|---|
| LIVE | the plot or the table, and the throttle |
| PROGRAM | the list of ESC programmers ([PROGRAM](#program)) |

The right column is the same on both tasks: the temperatures on one line, four readouts and the CONTROL card with totals on its title line, TARGET and RESET PEAKS. A session opened from PROGRAM covers both columns and the footer.

The footer at the bottom has three slots:

| Slot | What it does |
|---|---|
| MOTOR & ESC | the screen's name; under it the protocol and pins the throttle drives, `NO MOTOR PIN` in the warning colour with none |
| ARM / DISARM | the 2s hold to ARMED, a press to SAFE ([A run](#a-run)) |
| OPTIONS | opens [Motor settings](motor-settings.md): the pack, the motor and the throttle output; grey unless the bench is SAFE |

The home tag at the top left moves up one level at a time:

| From | The home tag leads to |
|---|---|
| the keypad over the settings list | the list; the value is not changed |
| the settings list | LIVE or PROGRAM, first asking about a change you have not saved |
| a session on PROGRAM | one level up in the session, then PROGRAM's list |
| RENAME LOG's keyboard | LIVE or PROGRAM's list; nothing is renamed |
| LIVE or PROGRAM's list | the menu; the bench switches to SAFE |

## PROGRAM

![PROGRAM's list](view:motor-program)

PROGRAM lists three ways to program an ESC. `ESCs via throttle stick` opens [ESC STICK](motor-stick.md) and drives the pins bound as throttle. `AM32, Bluejay, BLHeli_S, ESCape32`, with `SIGNAL WIRE` on its right, opens the [signal-wire session](motor-wire.md). `YGE ESCs`, with `OPENYGE` on its right, opens [the YGE session](motor-yge.md). The signal-wire and YGE rows stay dimmed until the IOmcu reports the required capability. While the bench cannot carry a stick run, the throttle-stick row names the first reason in the warning colour, such as `RUN NEEDS A PD MINI` or `NO BEEP SOURCE`, and still opens ESC STICK; its maker list shows the same tag in its header.

ESC STICK covers both columns and the footer. The tabs are replaced by a single output strip:

`TARGET GPIO 0 GPIO 1 DSHOT300   SUPPLY 7.60V  1.00A   SAFE`

- TARGET: the protocol and pins driven by the run. It uses the warning colour when no pin is bound or the binding has not been read.
- SUPPLY: the PD mini's output readings, `SUPPLY ON` when readings are unavailable, `SUPPLY OFF`, or `SUPPLY --` when the supply does not answer.
- SAFE or ARMED: the bench state.

ARM and the tabs cannot be pressed while ESC STICK is open. Opening it switches the bench to SAFE if necessary. Leaving MOTOR & ESC ends the run, switches the bench to SAFE and closes ESC STICK.

## Before the first run

![Link up, never armed, no pin bound as a motor](view:motor-idle)

- The panel tag reads `TELEMETRY IDLE` and the plot reads `No run recorded yet.` until the first switch to ARMED.
- While the bench is SAFE, the line under the track reads `ARM FIRST`. The track and the `-1` and `+1` keys are dimmed and accept no input.
- The readouts show `---` until a value has been reported.
- TARGET reads `NO MOTOR PIN` in the warning colour when the binding has been read and no pin is bound as a motor. Bind one on [Outputs](outputs.md).

## TARGET

TARGET, at the top of the CONTROL card, identifies the throttle outputs by pin and protocol: `GPIO 0 GPIO 1 DSHOT300`, on the rbmod carrier `J2-1,2 DSHOT300`. These are the pins bound as MOTOR PWM or a DShot protocol on [Outputs](outputs.md). The value box holds 25 characters. If the pin list does not fit, a count replaces the remaining pins: `GPIO 0 GPIO 1 +6 DSHOT300`.

| TARGET reads | Condition |
|---|---|
| `GPIO 0 GPIO 1 DSHOT300` | the protocol and the pins the throttle drives, in pin order |
| `GPIO 0 GPIO 4 MIXED` | the throttle pins run on two or more protocols, or one of them on a rate no protocol of OUTPUTS has |
| `GPIO 0 GPIO 1` | every throttle pin runs on a pulse rate no protocol of OUTPUTS has |
| `NO MOTOR PIN` | the binding is read and no pin is bound as a motor; warning colour |
| `PINS NOT READ` | the link is down, the pages did not read, or the board has no pin map; warning colour |

Tap TARGET to open [Outputs](outputs.md) on the protocol assigned to the throttle pins. If several protocols are assigned, or none is known, it opens the overview. Leaving MOTOR & ESC this way switches the bench to SAFE. The home tag on OUTPUTS returns to the task from which you opened it.

TARGET is shown as locked and accepts no tap:

- while the bench is not SAFE: it is ARMED, or an ARM or DISARM request is awaiting a response;
- while ARM is held;
- while the [servo programmer](servo-programmer.md) holds a port.

ARM switches the whole bank of throttle outputs to ARMED, not only the pins named here.

## A run

![A run while ARMED, with no IOmcu: SIM and the SIMULATION watermark](view:motor)

1. Hold ARM for 2s. The fill fades from green to red; the bench switches to ARMED when the fade completes. Letting go earlier switches nothing and shows `Hold 2s to switch to ARMED.` in the alert band.
2. Drag the throttle. It moves by how far the finger travels, not to where it lands. `-1` and `+1` step one percentage point.
3. Tap DISARM, or press STOP, to end the run. Both stop the output at once, with no ramp, and return the throttle to 0%.

While ARMED the panel tag reads `LIVE TELEMETRY` and the plot's right edge reads `NOW`. ARM is drawn disabled while the [servo programmer](servo-programmer.md) holds a port.

| Control | SAFE | ARMED |
|---|---|---|
| The track | refused; drawn dimmed | moves the throttle by the finger's travel |
| `-1`, `+1` | refused; drawn dimmed | step one percentage point |
| Rotary knob | refused; the turn is not kept | moves the throttle from its value |
| ARM | switches to ARMED after a 2s hold | DISARM: switches to SAFE on the press |
| RESET PEAKS | clears the peak markers | clears the peak markers |
| PLOT, TABLE, BALANCE | switch the view of LIVE | switch the view of LIVE |

Leaving the screen, including through TARGET, switches the bench to SAFE and returns the throttle to 0%. A lost link or an unresponsive touch controller has the same effect.

While no IOmcu answers, the band shows SIM and SIMULATION is drawn across the screen: every value is the panel's model. SETUP, PANEL, Demo mode ON hides the SIMULATION watermark; SIM stays.

## A held run

![The plot holds the run after the switch to SAFE](view:motor-held)

Switching to SAFE freezes the plot: the tag reads `LAST TELEMETRY` and the right edge reads `END`. The next switch to ARMED clears it. At 20 samples per second, the plot's 600 columns cover 30.0s. For a longer run, it shows the last 30.0s; the CSV (comma-separated values) file on the card contains the whole run.

The readouts, the TABLE pane, the totals and the temperature strip stay live at all times, ARMED or not.

## The rate line and the temperatures

On LIVE, the telemetry card shows PLOT, TABLE and BALANCE below its title, alongside the poll rate and link error count. If the IOmcu has rejected link frames since power-up, their count appears on the line below. Every task shows three temperatures above the right column: ESC and MOT from the IOmcu's bench page, and MCU from the panel's ESP32-P4 die.

![37 refused link frames on the line](view:motor-refused)

## TABLE

![The TABLE pane with an INA228 as the source](view:motor-table)

TABLE lists voltage, current, power and rpm, each with its peak. A channel without a reported value shows `--`.

- When the INA228 is enabled on SETUP, SENSORS and responds, it supplies voltage, current and power. These are the means from the IOmcu's last 50ms window, read at 20Hz. The heading reads `INA228`.
- `CLIPPED` follows the heading when a current reading has reached the sensor's range limit. Current and power then represent bounds, not measured values.
- `<-0.5A` for the current means that it runs backwards through the INA228, by 0.5A or more; power then shows `--`. Set [Board or Current direction](setup-sensors.md#the-board-of-the-ina228) once.
- `ESC SAYS` lists voltage and current from the ESC's own telemetry. `diff` is the ESC value minus the INA228 value.
- Without the INA228, the channels use ESC telemetry and `ESC SAYS` is hidden.
- rpm comes from bidirectional DShot telemetry. Unmeasured quantities remain empty; they are not modelled.

## BALANCE

![BALANCE with both runs of the two-run method taken](view:motor-balance)

BALANCE takes the runs of a balance with the balance node ([Balance](balance.md#the-balance-node)). The keys act on the press and drive no output, so they also work while ARMED.

- The top line names the one next action, and the key to press is green: `1 SET BLADES AND PROPELLER OR EDF, RUN THE MOTOR AT ONE THROTTLE`, `2 HOLD THE THROTTLE STEADY, PRESS BASELINE`, `3 STOP, TAPE 0.50g ON BLADE 1, SAME THROTTLE, PRESS TRIAL 0°`, and at the end `DONE: REMOVE THE TRIAL, ADD 0.35g BETWEEN 2 AND 1`. A failed run gives its reason and the key to press again.
- The line under it shows the node's vibration, angle, rpm and signal, and the trial mass on the right. A report older than 1000ms, or a dropped link, shows `--`. With the balance node OFF or none bound, BALANCE NODE takes the row of the run keys; on a SAFE bench it opens the node's entry in [SETUP](setup.md) > WIRELESS.
- `-`, the blade count and `+` (2 to 12) and PROPELLER and EDF are the BALANCE tile's own: a change on either screen shows on the other. A tap on the count opens its keypad on a SAFE bench.
- 2 RUNS: BASELINE without the trial mass, then TRIAL 0° with the trial mass in line with blade 1. Needs the index mark. 4 RUNS: BASELINE, then the trial mass at 0°, 120° and 240° from blade 1, against the direction of rotation. 3 RUNS (2 blades, no index needed): BARE, then a strip of tape on blade A (STRIP ON A), then the same strip on blade B (STRIP ON B); the result names the blade and the mass in g and in strips ([Balance](balance.md)).
- Each key takes the next 8 reports, 2s, at one throttle. Below the key: `TAKING n/8`, the result, or `NO REPORT`, `SENSOR FAULT`, `CLIPPED`, `RPM RANGE`, `INDEX FAULT`, `MODE CHANGED` (one report the node marks unusable ends the run at once), `RPM NEEDED` (no rpm written and two peaks are each other's harmonic: type the rpm), `NO REVOLUTION`, `NO INDEX`, `RPM MOVED` (more than 5%), or under a trial `NOT BASELINE RPM`: its mean rpm is more than 5% from the baseline's, and only runs at one rpm give a result. Press it again to retake.
- The first run (BASELINE, or BARE with 3 RUNS) sets the limit of the runs after it: its throttle. An orange mark on the THROTTLE bar shows it, the motor gets no more, and the line under the bar names `LIMIT`, `SLIDER` and `OUTPUT`. Open the throttle up to the mark. After CLEAR the limit stays until the bench is SAFE. `Limit in BALANCE` in OPTIONS switches it, ON by default.
- CLEAR empties every run. So do the other method, BLADES, PROPELLER or EDF, Balance node OFF or ON, another node bound and a restart of the node. A dropped link and a reconnect of the same node keep the runs.
- When every run is taken: `DONE: REMOVE THE TRIAL, ADD 0.35g BETWEEN 1 AND 2`, and a row in `BENCH/BALANCE/BALANCE.CSV`. The line under it says `Row written` or `Row NOT written`. A new trial mass solves the runs again and writes a new row. `WEAK`, `NO EFFECT`, `RUNS DISAGREE` or `NO RESULT` say why the result is doubtful or missing.

## kV, rpm/V and EFF

The plot header shows rated kV, measured rpm per volt and EFF. EFF is measured rpm/V divided by rated kV, capped at 199%. Set rated kV in MOTOR & ESC's OPTIONS list, `Rated kV`: 0 to 10000rpm/V, default 0. At 0, the kV field stays empty and EFF is hidden. EFF counts only copper loss and includes ESC losses, so it is an upper bound rather than shaft efficiency.

## The log of a run

When Auto logs is ON under [SETUP](setup.md#sd-card) > SD CARD, each switch to ARMED starts a `MOTORnnn.CSV` file in `BENCH/LOGS` on the panel's SD (Secure Digital) card. With the link up, each answered poll adds a row. One bench produced about 19 rows per second; other benches have not been measured. Switching to SAFE closes the file. Open it in [Logs](logs.md) to plot the run.

Each sample's row holds the throttle the panel commands beside `rpm` and `power`: column `throttle (%)`, 0 to 100% to 0.1%, for PWM and DShot outputs alike. It is 0.0 while the motor is not ARMED. A row that holds only an INA3221 window has it empty.

![RENAME LOG's keyboard](view:motor-logname)

RENAME LOG gives the MOTOR log closed since the panel started a label behind its number: `MOTOR042.CSV` becomes `MOTOR042_kv1200.CSV`. The run keeps its number and its place in [Logs](logs.md).

- RENAME LOG is a tap. It works while the bench is SAFE, ARM is not held, no log file is open and the log's card is still in the slot. Otherwise it is dimmed, and a tap names the reason in the alert band, such as `No MOTOR log since the start.`
- The keyboard edits the label alone, up to 46 bytes. It opens with the label the file has, the cursor at its end; `<-`, `->` and a tap in the text move the cursor. OK on an empty field removes the label.
- The keyboard covers ARM. CANCEL or the home tag closes it without a change.
- The alert band says `Log renamed: MOTOR042_kv1200.CSV` in green for 4s, or why not in red, such as `MOTOR042_kv1200.CSV is there already: choose another name.`
- After a restart the button stays dimmed until the next MOTOR run ends. Rename older logs in [Files](files.md).
- GRAPH left of RENAME LOG opens that log in the graph on [Logs](logs.md); the home tag there returns here. It shows once a MOTOR log has closed since the start, grey while ARMED or while a log is open; a tap then says why in the alert band.

## Related pages

- [The screen guide](band.md#the-screen-guide): "?" in the band opens this screen's guide.
- [Motor settings](motor-settings.md): the pack, Rated kV, Motor poles, the Idle and Full pulse.
- [ESC STICK](motor-stick.md): programming an ESC through its throttle-stick menu.
- [Outputs](outputs.md): which pins the throttle drives.
- [Setup](setup.md): the rotary knob.
- [Sensors](setup-sensors.md): the INA228.
