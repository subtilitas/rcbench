---
screen: none
title: ESC STICK
order: 12
---

# ESC STICK

ESC STICK configures an ESC (electronic speed controller) through its throttle-stick menu. The bench powers the ESC from the PD mini supply, moves the throttle to the positions specified by the profile, and counts menu beeps from the phase tap or from an INA3221 channel in the ESC's supply line. Open `ESCs via throttle stick` under MOTOR & ESC > [PROGRAM](motor.md#program). The session fills the width below the output strip.

One ESC has been recorded, a Flycolor FlyDragon Lite 40A. Every other profile follows its manual. The beep timings are configurable defaults. DONE means the selection movements were made at counted groups; it does not confirm that the ESC stored the changes.

## Before a run

1. Take the propeller off. A run moves the throttle to MAX and back while the ESC is powered. In rare cases a motor may start and run.
2. Leave the motor on the ESC, mounted solid, or fit a resistor load across the motor leads in its place.
3. Give the run a beep source: wire the phase tap to one motor lead and switch it on under SETUP, SENSORS, or put an INA3221 channel's shunt in the line from the supply output to the ESC and set the channel's row, such as `0x40 CH2 watches`, to SUPPLY.
4. Connect the ESC's signal lead to a pin bound as a throttle on [Outputs](outputs.md): MOTOR PWM or a DShot entry.
5. Connect the ESC's power leads to the supply output. Enable the PD mini on [SUPPLY's PD mini settings](supply.md#pd-mini-rows).
6. Switch the supply output off.

RUN remains unavailable until these requirements are met. The line beside it explains why, for example `No throttle pin assigned. Assign one on OUTPUTS.` `Supply is simulated. RUN needs a PD mini.` or `No beep source. Switch the phase tap on, or set an INA3221 channel to SUPPLY, on SENSORS.` RUN requires a supply reading no older than 1000ms, with the output off and current at or below 20mA for 200ms.

A run counts from the phase tap when the tap's capture runs at RUN, and from the INA3221 channel otherwise. The source stays the run's to its end. The PD mini's own current is no source: it reads every 100 to 152ms, slower than a short beep of 128ms. Its readings still decide the power rules.

## Makers and models

![The makers](view:motor-stick)

The list has two levels.

- **Makers**: alphabetical, each with how many of its models run, `40 OF 82 CAN RUN`. A maker none of whose models runs is drawn dark. A tap opens its models.
- **Models**: by current, then voltage, then name. A row shows the model, its current and voltage, its family, and what its profile is or why it does not run. BACK returns to the makers.

![Kontronik's models, tagged MANUAL](view:motor-stick-hand-list)

An amber MANUAL tag marks a model whose ESC needs a person at it during the run.

## Search

![Typing a search on the makers](view:motor-stick-find)
![A search applied, Hobbywing's models](view:motor-stick-found)

SEARCH filters the level showing. Its keyboard docks on the right and every key filters at once.

- A model is found when the text appears in its maker and family read as one text, or in its maker and its own name.
- Case does not matter. `*` stands for any run of characters: `sky*v2` finds the Skywalker V2 models.
- The search holds up to 16 characters and stays on both levels until a restart.
- OK keeps the search, CANCEL goes back to the search the keyboard opened on, and X in the field clears it.

## A profile

![Two values picked: RUN 2](view:motor-stick-items)

A profile page lists its menu items, initially set to KEEP so they remain unchanged. Use `-` and `+` to select values; they stop at either end of the list. ACTION, NOT A SETTING marks an action such as a reset. NO OPTIONS marks an item with only one value. Each page shows 5 items.

The right column contains CHANGE, the visible item range and the `^` and `v` scroll buttons. It also shows MANUAL INTERVENTION REQUIRED when applicable, the menu type, run voltage and current, entry time, and the selected item's values and default. Where the profile states measured beep lengths, it also shows BEEP MIN, LONG and GAP MIN marked "(profile)": the run uses them instead of the settings. The run's top card shows BEEP MIN and LONG for every run, marked "(profile)" or "(setting)". RUN shows how many values you have selected.

The footer reads `[ESC STICK] [RUN n] [OPTIONS]`; during a run the middle reads ABORT, after it OK. A note above the footer says why RUN cannot start, or that the profile follows the manual.

OPTIONS opens the list of the supply settings and the beep timings. It takes a press on a SAFE bench with no run under way; an arm under the open list closes it.

![The OPTIONS list](view:motor-stick-timing)

The defaults are not measured. Where a profile states its beep lengths, the run takes BEEP MIN, LONG and LONG MAX from them instead of these settings, and GAP MIN where half the short beep is lower. Voltage 0.0V takes the voltage from the profile's cell count. A change applies at once; SAVE in the list's strip keeps it, and RESET ESC STICK sets the 14 settings to their defaults.

Use `-` and `+` to adjust a setting, or tap its value to open the keypad. The keypad shows the name, range and unit, with decimal places matching the step size. OK rounds to the nearest step: 1.23A becomes 1.25A, and a notice in the alert band names the value stored and the step. An out-of-range value leaves the keypad open and highlights the range in the warning colour. CANCEL or the home tag discards the edit and leaves the list open. The home tag closes the list; with a change not saved it asks first.

![The keypad of Beep min, 250 typed](view:motor-stick-timing-keypad)

## The warning and the run

![PROPELLER REMOVED? MOTOR SECURED?](view:motor-stick-warning)

RUN opens a warning over the whole screen: PROPELLER REMOVED? MOTOR SECURED?. It names the profile, the supply's set points and the number of changes. HOLD 2s: RUN starts the run after a 2s hold, as ARM does. A finger that leaves the button or a STOP during the hold abandons it; CANCEL or the home tag closes the warning.

![A run counting item groups](view:motor-stick-run)

The run switches the bench to ARMED MOTOR. The page shows its phase, the current group's beep count, the last group and whether it was in sequence, and where the beeps come from: `BEEPS FROM THE PHASE TAP`, or the INA3221 channel with its current relative to its floor. ABORT, the home tag, STOP or leaving the screen ends the run: throttle at MIN, supply off, bench SAFE. After ABORT or the home tag, the result remains on the page.

The stack light's green is lit while a beep is detected, for at least 150ms.

![A run with the phase tap running](view:motor-stick-tone)

With the phase tap enabled on SETUP, SENSORS, the page adds a read-only readout: the tap's state, the pitch of its last 8ms window, the counts of beeps lost and not read, and the last 4 beeps with number, length in ms and pitch in Hz. A run started while the capture runs counts these beeps. It ends with BEEP LOST when a beep number is missing and with TAP STOPPED when the capture stops; one counting from the INA3221 ends with INA3221 LOST when no window comes for 1000ms.

| Tap state | Meaning |
|---|---|
| `RUNNING` | the capture runs |
| `OVERRUN` | it runs, and the capture overran since the tap was enabled |
| `WAITING` | no link, or no fresh answer from the IOmcu's tone page in the last 500ms |
| `NO TONE PAGE` | the IOmcu is older than 0.14.0 |
| `PIN NOT FREE` | the tap's pin is bound elsewhere |
| `NOT RUNNING` | enabled, and the set-up was refused or is not written yet |

## The result

![Done](view:motor-stick-done)

The result lists the selections made and, for an interrupted run, the reason it ended. It remains until OK.

![Stopped by STOP: red dark](view:motor-stick-aborted)
![Ended by the supply: red lit](view:motor-stick-failed)

The red stack light indicates an unexpected end to the run, including a stop raised by the bench itself. It stays off for DONE, a pressed STOP, ABORT, the home tag or leaving the screen.

## Manual steps

![A profile with manual steps](view:motor-stick-hand)
![Its manual steps](view:motor-stick-hand-info)

Some ESCs require a jumper or a button press on the ESC to enter programming mode. This applies to every Kontronik ESC in the set. Such profiles show MANUAL INTERVENTION REQUIRED in amber. Tap it to see the steps and their timing. They also open automatically the first time you open the profile after a restart.

![The warning with a step before power-up](view:motor-stick-hand-warning)
![Four steps before power-up, read under ALL STEPS](view:motor-stick-hand-steps)

The warning lists the steps due before the power-up. When they do not all fit, ALL STEPS opens them, and HOLD 2s: RUN counts only after ALL STEPS was opened and closed with OK.

![The run waiting for the jumper](view:motor-stick-hand-prompt)

When a manual step is due during a run, a prompt covers the page with DONE and ABORT. DONE is disabled for the first 1000ms. Before a power-up DONE switches the supply on after it, so there it is a 2s hold. If it is not pressed within 60s, the run ends with NOT CONFIRMED.

![The steps after programming, at the end of a run](view:motor-stick-hand-after)

Steps due after programming open when the run is over.

![The run waiting for the ESC's confirmation](view:motor-stick-hand-end)

A Kontronik ESC confirms a stored mode with tones. Removing power before the confirmation has ended locks the ESC. After storing, the run keeps the ESC powered and the stick at its storage position until DONE.

![NOT CONFIRMED: the ESC may be locked](view:motor-stick-hand-locked)

When the supply goes off before the ESC confirmed, the result marks the change UNCERTAIN and says the ESC may be locked.

## Related pages

- [The screen guide](band.md#the-screen-guide): "?" in the band opens this screen's guide.
- [Motor and ESC](motor.md#program): PROGRAM and the output strip.
- [Stick programming](https://github.com/subtilitas/rcbench/blob/main/docs/StickProgramming.md): profiles, timings and every rule of a run.
