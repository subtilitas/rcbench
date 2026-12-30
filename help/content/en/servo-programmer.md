---
screen: none
title: Servo programmer
order: 22
---

# Servo programmer

The servo programmer reads the 32 registers of a KST or Chaservo servo through its signal wire and displays them as settings. Both brands use the same protocol and register set. Changes are written back only when requested.

Tap KST on the [SERVO](servo.md) hub. The KST screen opens the session over the left card. The home tag returns to the hub; the session has no CLOSE. Opening the programmer ends a running automatic test.

![The SERVO hub](view:servo-hub)

The hub's footer names the SERVO TESTER port and pin, for example `GPIO 13 PROG PORT 1`. The KST and HITEC tiles are grey and cannot open when the IOmcu, the RP2350 board, does not report servo-PWM support, including when no IOmcu responds. The tiles then show `IOMCU HAS NO SERVO PWM`; a tap names it in the alert band.

![The tiles grey](view:servo-hub-nocap)

They are grey with `PORT IN USE` while a Hitec session opened from the bench console holds that port.

![The port in use](view:servo-hub-busy)

KST and Chaservo are names or trademarks of their respective owners. rcbench is not affiliated with, endorsed by or sponsored by them. The names say which servos the programmer works with.

Register layout and timing were derived from 1 KST Tool Card #2 and 1 Chaservo servo. Register effects on motion have not been measured. Names, units and limits follow those displayed and accepted by the vendor tool.

## The READY card and the footer

![KST before CONNECT](view:servo-kst)
![HITEC's SERIES on the READY card](view:servo-hitec-card-series)

The right card is the READY card, with three rows on KST, four on HITEC, and the rail line ([The READY signs](servo.md#the-ready-signs)):

- PORT: the port the session works on. Red with `NO PROG PORT` while the tester drives OUTPUTS. A tap opens the PORT list; while the session holds the port, the list stays shut and the alert band names the lock.
- SERIES, on HITEC only: D SERIES or CLASSIC, the series the next CONNECT enters. A tap opens the two over the left column; a pick is saved and is the SERVO tab's SERIES too. While the session holds the port the row shows the session's series, and a tap names `Tap LEAVE first: the session keeps its series.` in the alert band.
- The supply CONNECT switches: PROG 5V on the rbmod carrier, PD MINI where one answers, SUPPLY otherwise. `ON AT CONNECT` while off, `ON` behind a bolt while on; a press then switches it off, as OUTPUT OFF does. Without a supply the bench switches: `OFF, ON BY HAND`.
- SERVO: `NOT CONNECTED` before CONNECT, `NOT READ` with the port held, then the servo's type, `V6?` while it is 20k_sel's guess.

A tap on a row that is not met names it in the alert band. The footer's middle slot is the session's WRITE n VALUES from any tab, the same as the session's own button. It is grey before CONNECT and the read, with no value changed and while a page is open; a tap names why. KST has no ARM. OPTIONS opens KST EXPERT MODE's page; it is grey while the session holds the port.

## What it needs

![The programmer with the tester holding the port](view:servo-kst)

- IOmcu 0.17.0 or later (protocol 4.15, including LEAVE).
- A servo connected to an IOmcu programming port, PROG PORT 1 to 4, with a pin and FUNCTION SERVO PWM. On a manually wired board, port 1 defaults to GPIO 13, pad 17; set other pins in each PROG PORT entry on Outputs. Carrier pins are fixed; see [The port and the supply](#the-port-and-the-supply).
- SERVO TESTER set to that port: PORT 1, PORT 2, PORT 3 or PORT 4. The [PORT button](servo-settings.md#the-port-button) on the other function screens picks it. On a carrier with protocol 4.48 or later, you can also choose it from the port line of the programmer's SERVO tab.
- A SAFE bench. While ARMED, CONNECT is refused with `Tap DISARM first. The port cannot be taken over while ARMED.` While the port is held, no screen can switch the bench to ARMED, and the band's arm chip reads `SAFE PROG 1` to `SAFE PROG 4` in amber on every screen, SERVO left or not.

![An IOmcu without the programming port](view:servo-kst-nopage)
![The standard outputs are the target](view:servo-kst-target)

If a requirement is unmet, all controls are disabled and the tab explains why. The home tag still returns to the hub.

## The port and the supply

The port runs either PWM (pulse-width modulation) or programming. CONNECT stops PWM, sets the supply if a PD mini responds, performs the entry sequence and reads all 32 registers. The button then becomes LEAVE, or ABORT while an operation is running.

Where the session switches the servo's supply, PROG 5V on the carrier or a PD mini that answers, CONNECT switches it on and is a 2s hold. The session starts when the hold completes. A release before 2s sends nothing and shows `Hold 2s to connect and switch the port's supply on.` For a servo you power by hand, CONNECT takes a tap. CONNECT is grey while a reason stands against it, for example a port without a pin, a bench that is ARMED, or a classic Hitec servo without a PD mini; a tap names the reason. LEAVE takes a tap; ABORT acts on the press.

![What CONNECT sets](view:servo-kst-options)

While the tester owns the port, MORE configures the values applied by CONNECT:

| Entry | Range | Default |
|---|---|---|
| PROGRAMMING VOLTAGE | 4.8 to 6.0V in 0.1V steps; up to 8.4V with HV SERVO on | 5.0V |
| CURRENT LIMIT | 50 to 3000mA | 1000mA |
| WAIT BEFORE PWM | 0 to 10000ms | 100ms |

![A PD mini answers](view:servo-kst-supply)
![The supply in programming mode](view:servo-kst-supplied)

While the port is in programming mode, it controls the supply set points. KST's and HITEC's READY card and the SUPPLY screen reject changes and ON; OUTPUT OFF, the supply row's OFF and STOP remain available. Without a PD mini, voltage and current limit are stored but not applied. After returning to PWM, the pre-session set points are restored once the output is off. If LEAVE keeps it on, restoration waits for the next OFF. Any set point changed in the meantime is retained.

![The question after LEAVE](view:servo-hitec-restore-ask)

If LEAVE keeps the output on at session set points that differ from the pre-session values, SERVO asks after PWM resumes: `Restore your supply set points 5.50V 2.00A on the live output?` YES applies both values. Raising voltage from 6.0V or below to above 6.0V first opens HV SERVOS ONLY. NO keeps the session values until the next OFF.

The question appears once per LEAVE. It waits for SERVO keypads, lists, warnings, questions and the OUTPUT ON hold. It is suppressed while a port owns the supply, after OFF, error or STOP, during a limit run, or after a set point has changed.

Only LEAVE triggers this question. RELEASE PORT, STOP, an error, link loss, panel or IOmcu restart, an unsolicited port release, or a switch to the port's own supply ends ownership without asking. Session set points then remain until the next OFF. Hitec programming uses the same behavior.

On the [rbmod carrier](https://github.com/subtilitas/rcbench/wiki/Carrier), programming ports use a separate fixed 5V supply switched by GPIO 21. MORE shows `PROGRAMMING VOLTAGE: 5V FIXED, GPIO 21`. The session switches this rail wherever the table below describes switching the PD mini output. During ownership, the PROG 5V box on SUPPLY reads `HELD BY PROG PORT n` and accepts no press. Outside a session, hold PROG 5V ON there for 2s or tap PROG 5V OFF to control it.

With carrier protocol 4.48 or later, tap the SERVO tab's head, left of CONNECT, before CONNECT to choose J1-1 (GPIO 15), J1-2 (GPIO 14), J1-3 (GPIO 13) or J1-4 (GPIO 0), J1 positions 1 to 4 from the left; on a V1 carrier they are GPIO 14, 13, 0 and 15 ([Layout](layout.md)). J1 and J2 stand right of the entries as the bottom wall of the case shows them, the chosen port's position lit. This sets SERVO TESTER and requests SERVO PWM on that port, NONE on the other three. The tester waits for confirmation before sending commands. Port selection is locked while ARMED or arming, during a test, sweep or limit run, or while a programmer holds a port. A conflicting PWM output on the same slice also blocks the port choice.

![The KST programmer holding the 5V](view:servo-kst-rbmod)

The fixed 5V comes from the carrier's input, which needs 15V. While the PD mini reads that input under 13.5V, the PROG 5V row reads `INPUT 5.1V < 15V` in red and CONNECT takes no hold: the band shows `INPUT 5.1V: NEEDS 15V. CHECK THE SUPPLY VOLTAGE`. An input that goes low during the hold ends it the same way. After CONNECT switches the 5V on, it must read 4750mV or more within 200ms; otherwise every output goes off with `PROG 5V MISSING: 3.1V AFTER 200ms. CHECK THE SUPPLY VOLTAGE`.

![KST with the input at 5.1V: CONNECT refused](view:servo-kst-rbmod-input)

## The power cycle

KST and Chaservo servos enter programming mode after power-up. Written settings take effect at the next power-up. On the tested Chaservo, CONNECT was ignored while power stayed on, and PWM commands were ignored after writing until power was cycled.

| Step | A PD mini with its output on | No PD mini |
|---|---|---|
| CONNECT | the output off for 1s, on, the line low for 1s, then the entry | the entry 250ms after the tap: switch the servo's supply off and on, tap CONNECT 1s later |
| LEAVE after a write | the output off for 1s, on, the line low for 1s, then PWM | PWM; the values act after the servo's supply is switched off and on |
| LEAVE with nothing written | PWM after WAIT BEFORE PWM, the supply as it is | the same |

If the output is off, CONNECT switches it on and enters programming. ABORT or STOP during the 1s off period leaves it off: `The supply cycle was stopped and the PD mini is off: switch it on on SUPPLY.` The line names PROG 5V or the servo node's rail where the port runs from it.

![CONNECT with the output on](view:servo-kst-supply-on)
![The 1s off](view:servo-kst-cycling)

![An operation running](view:servo-kst-working)

## The SERVO tab

![A servo read](view:servo-kst-read)

| Row | Button | Does |
|---|---|---|
| head: the port and the supply | CONNECT (a 2s hold where it switches a supply on), ABORT, LEAVE | takes the port, ends the running operation, gives the port back |
| SERVO | READ ALL | reads the 32 registers, each until 3 of at most 5 reads agree |
| TYPE | V6?, V8?, V6, V8 | the servo type, V6 or V8, as the operator sets it |
| FILES | CHOOSE | saves the servo's values to the card, loads a file |
| MORE | CHOOSE | in programming: VERIFY, DISCARD EDITS and, with KST EXPERT MODE ON, RELEASE PAIRING |
| RESTORE | CHOOSE | writes a backup back |
| (no label) | WRITE n VALUES | writes the changed values after a 2s hold |

The head names the port, `J1-1 PROG PORT` on the rbmod carrier or `GPIO 13 PROG PORT 1` on a module, or `NO PROG PORT SET` in the warning colour. Under it stands the supply CONNECT sets: `PD MINI  5.0V 1000mA`, `5V FIXED` on the carrier or `SUPPLY AS IT IS` where you power the servo.

The notes flow from under the rows: the port's state, the type or what the state needs, what stands until it is dealt with and the session's backup file. The last message stays on the bottom line. Notes that need more rows take more pages; the count, such as `1/2`, stands above the message, and a tap on the notes turns the page.

No register identifies the series. V8 wing servos can have 20k_sel set as on V6. After reading, TYPE shows the type suggested by that bit with a question mark, such as `V6?`, and asks you to check the servo label. Tap TYPE to confirm V6 or V8.

The type belongs to the session and is included in saved files. Loading requires a matching type; if none is set, selecting a file asks for it first. The type is never written to the servo.

![The TYPE list](view:servo-kst-type)
![A type set](view:servo-kst-type-set)

HITEC's SERVO tab has the same order. The head names the port, its GPIO and the series over the receive mode and the supply, `GPIO 13 PROG PORT 1  D SERIES` and `RX PULL-UP  5.0V 1000mA`, beside the 260px CONNECT button. READ ALL stands under it with the label SERVO; the model read is on the READY card's SERVO row and on the bottom line. Beside READ ALL stands SERIES before CONNECT, and AFTER STOP with CLEAR while the session holds the port. FILES and MORE follow, then RESTORE and WRITE n VALUES. FILES takes a press while the port is held.

![HITEC's SERVO tab before CONNECT](view:servo-hitec)
![A D485HW read](view:servo-hitec-read)

HITEC's notes flow and page as KST's. Each value tab ends its notes with `Tap a value to edit it. * marks a change. WRITE n VALUES writes the changes.` while the values take an edit. A list of more than 5 entries, FILES with its files included, stands two to a line.

![A servo of unknown layout: read only](view:servo-kst-readonly)

A servo whose registers do not fit the known layout is shown and never written: `Read only: the bench does not know this servo type.`

## Editing

![Edited values on TUNE](view:servo-kst-tune)

Edits remain in a draft on the panel until WRITE. Changed values have a cyan `*`. Tap a number for a keypad constrained by the hard limits, STRETCH for a choice list, or a switch to toggle it. TUNE, PULSE and FAILSAFE end with the hint the HITEC programmer shares: `Tap a value to edit it. * marks a change. WRITE n VALUES writes the changes.`

![The keypad with the range the limits accept](view:servo-kst-keypad)
![The STRETCH list](view:servo-kst-stretch)

| Tab | Rows |
|---|---|
| TUNE | DEAD BAND, MAX. DUTY (10 to 98%), BOOST (up to 3000us), STRETCH (x1 to x32), SOFT START, SPEED LIMIT, SPEED; DEAD BAND, BOOST and STRETCH with KST EXPERT MODE ON only |
| PULSE | NEUTRAL (1360 to 1640us), PULSE LOWER (from 500us), PULSE UPPER (up to 2500us), LEFT ANGLE, RIGHT ANGLE, REVERSION |
| FAILSAFE | MOVE ON SIGNAL LOSS, POSITION (500 to 2500us), AFTER (0.4 to 13.0s) |
| LOCKED | 20K SEL, LOCK, MODE and the protection block; shown, never edited; the tab shows with KST EXPERT MODE ON only |

![The PULSE tab](view:servo-kst-pulse)
![The FAILSAFE tab](view:servo-kst-failsafe)

LEFT ANGLE and RIGHT ANGLE are the servo's own numbers; their unit is unknown.

![A value a hard limit refuses](view:servo-kst-hard)

A tap that would break a hard limit changes nothing and names the limit.

![CHECK THIS CHANGE](view:servo-kst-soft)

A value within hard limits but outside a soft limit opens CHECK THIS CHANGE. It shows the servo's value, proposed value and one line per affected limit. Hold HOLD 2s TO APPLY for 2s to accept it; CANCEL preserves the draft. A [limit run](servo.md#the-limit-run) uses its 2s start hold as consent for LEFT ANGLE or RIGHT ANGLE below 50 and does not ask again here.

![The LOCKED tab](view:servo-kst-locked)

## KST EXPERT MODE

KST EXPERT MODE on KST's page of [SERVO settings](servo-settings.md#rudder-s-list-and-kst-s-page) decides what the programmer shows. It is OFF by default and kept across restarts. Hold the row 2s to turn it ON; a shorter press shows `Hold 2s to switch KST EXPERT MODE on.` on the band. Tap it to turn it OFF.

With the mode OFF, DEAD BAND, BOOST and STRETCH leave TUNE, RELEASE PAIRING leaves MORE, and the LOCKED tab leaves the strip. TUNE closes up and the strip holds 4 tabs. DEAD BAND and BOOST can cause back-and-forth movement, buzzing and heat, STRETCH oscillation; what RELEASE PAIRING does inside the servo and what the LOCKED values mean is not known.

![TUNE with KST EXPERT MODE OFF](view:servo-kst-tune-expert-off)
![MORE with KST EXPERT MODE OFF](view:servo-kst-more-expert-off)

A file load or a RESTORE still writes the whole image. CHECK THIS FILE, the restore's page and LEAVE PROGRAMMING with unwritten edits name each hidden value that changes, first and in the warning colour: `DEAD BAND (KST EXPERT MODE): 2.0 -> 1.6us`. A draft keeps an edit of a hidden value when the mode turns OFF; WRITE n VALUES counts it and writes it with the others.

![LEAVE PROGRAMMING naming the hidden values](view:servo-kst-leave-expert-off)

## Writing

![Three changed values](view:servo-kst-changes)
![The write hold at 1s](view:servo-kst-write)

WRITE n VALUES, on the SERVO tab and in the footer, writes the changes after a 2s hold. The button fades from green to amber while held. A tap or a release before 2s sends nothing; a tap shows `Hold 2s to write.` A press the session refuses starts no hold and names the reason. No page lists the values first: each edited value is marked on its tab. With no card the SERVO tab says `No card, so no backup file. Insert a card to get one.` while edits wait. A card taken out during the hold stops the write: nothing is sent, and the alert band says `Card removed. Hold again to write without a backup.` The next hold writes without a backup file. On HITEC the SERVO tab also says, while edits wait, what the write does besides the values: `The servo saves and restarts. It ignores signals for 1s.` for a D series servo, `Each stored value is followed by a write of the checksum in 0x1C.` for a classic one, and `Stored values outside the settings written too: n.` where a loaded file brings such values.

1. The first write of a session saves the servo's values to a new file on the SD (Secure Digital) card.
2. The panel records the write in `BENCH/KST/CONF/KST.TXT`, or in memory without a card.
3. The IOmcu checks the values against the same limits, plans the register writes and runs them.
4. Every register written is read back. A write that does not take is undone.

![A write running: do not unplug](view:servo-kst-writing)
![A write done](view:servo-kst-written)

A value written and read back is in the servo and acts from its next power-up. With a PD mini the message says `The values take effect after LEAVE switches the supply off for 1s, then on.`; without one `The written values take effect after the servo supply is switched off and on.`

![A write with a PD mini](view:servo-kst-written-supply)

## Files

![The files on the card](view:servo-kst-files)

FILES lists servo files from `BENCH/KST/CONF`, 5 per page, with their servo type. The first entry saves the servo's values to a new name, starting at `KST001`. Names can contain up to 16 characters.

![The name of a new file](view:servo-kst-name)
![A file loaded](view:servo-kst-file-loaded)

Tap a file to load it into the draft. It reaches the servo only after writing. A type mismatch, damaged file or value outside a hard limit prevents loading; the status line explains why. Without a confirmed type, `SELECT SERVO TYPE BEFORE LOADING` opens first.

![The type asked before a load](view:servo-kst-type-first)

## Restore and MORE

![The restore list](view:servo-kst-restore-list)
![A restore of the session's backup](view:servo-kst-restore)

RESTORE offers the session backup (the first values read after CONNECT), the values before an interrupted write, or `Settings before the limit run.` Every restore requires a 2s hold.

![MORE in programming mode](view:servo-kst-more)

- VERIFY reads all registers and compares them with the image held.
- DISCARD EDITS restores the values read from the servo to the draft.
- RELEASE PAIRING, with KST EXPERT MODE ON, sets register 1D to 00 after a 2s hold. What the servo does with the value is not known.

## An interrupted write

![An interrupted write](view:servo-kst-doubt)

A write is considered interrupted after link loss, a board restart, ABORT or stop, or a missing result at the deadline. The tab shows `Writing was interrupted. The settings may be incomplete.` until the servo is read again. READ ALL compares the current settings with the write record and offers RESTORE.

![The servo holds a mix of old and new values](view:servo-kst-journal)

## Leaving

![LEAVE after a write with a PD mini](view:servo-kst-leave-cycle)

LEAVE or the home tag in programming mode opens LEAVE PROGRAMMING. Returning to servo PWM may move the servo. After a write with a PD mini, the page explains that power will cycle off for 1s first. Without a PD mini, it explains that written values require a manual power cycle. If nothing was written, the supply stays unchanged.

Hold HOLD 2s TO LEAVE for 2s. The port holds its line low for WAIT BEFORE PWM, then returns the pin to the tester. Leaving SERVO while CONNECT is on its way, its read included, aborts it, lets the port go and switches the supply it switched on off. Leaving the KST screen does not perform LEAVE: the session retains the port, and every other SERVO screen opens KST again until LEAVE. Within the programmer, home closes an open keypad, list, warning or keyboard first.

![LEAVE with unwritten edits](view:servo-kst-leave)

With unwritten edits the page lists them, `BOOST: 300.0 -> 262.5us`, and `and n more` where they do not fit. STAY closes the page and keeps the edits. HOLD 2s TO LEAVE WITHOUT WRITING drops them and leaves.

## Hitec D receive

MORE offers Hitec D receive while the tester owns the port. The default PULL-UP requires a 2.2kΩ resistor between signal and servo supply. PRECHARGE needs no resistor: the IOmcu drives the pad high for 100ns every 1.09us and samples it 113ns later.

The setting applies at the next OPEN of a D-series line, so it cannot change during a session. Use LEAVE, change the setting, then CONNECT. Classic HS-5xxx and HS-7xxx servos require neither method and ignore the setting.

IOmcu 0.21.1 and 0.21.2 (protocol 4.23) always receive with PULL-UP. If PRECHARGE is selected, the list shows `PULL-UP only: update the IOmcu (0.22.0).` Before 0.21.1, there is no Hitec line; selecting PRECHARGE shows `IOmcu too old for the Hitec line: update it (0.21.1).`

![Hitec D receive's list](view:servo-hitec-rx)

## Hitec: MOVE SERVO

MOVE SERVO on the Hitec programmer's TRAVEL tab moves a D series servo's horn to the position being edited, inside the held session, while the bench stays SAFE. Nothing is saved in the servo until WRITE n VALUES.

![MOVE SERVO's page](view:servo-hitec-move)
![MOVE SERVO on, LEFT END followed](view:servo-hitec-move-on)

- Tap OFF, read the page and hold HOLD 2s: MOVE for 2s. A shorter press shows `Hold 2s to move the servo.` and starts nothing.
- It needs a PD mini answering with its output on: STOP switches the servo's supply off. Without one, the rbmod carrier's fixed 5V included, it says `MOVE SERVO needs a PD mini that feeds the servo and is on: LEAVE, check SUPPLY, CONNECT again.`
- DIRECTION is CW in the servo and in the draft; the CCW mapping is not measured.
- NEUTRAL, LEFT END and RIGHT END get `-` and `+` keys of 8 counts, 0.11°, repeating while held. The horn follows the row last stepped, its label in the accent colour; it starts on NEUTRAL. A tap on the value opens the keypad.
- The horn moves at most 2.0° per pass and stays within the stored endpoints. The factory range for the D485HW is 2606 to 13743.
- A horn that lags more than 2.0° on 2 passes, a current at 80% of the current limit for 0.4s, or an AS5600 angle that does not follow moves the horn back 1.0° and ends the loop: `Servo blocked at 6000, moved back to 6167. Press STOP before you touch the horn.`
- While it is on, the band's arm chip reads `SAFE MOVE` in red with a bolt.
- A press on ON, a tab change or the home tag ends it: target 3000, a restart of the servo, and a read held against the start, about 2.6s in the host model. `MOVE SERVO is OFF. The stored values read back unchanged.`
- STOP, a switch to SAFE at the bench, a lost link, the supply going off and a failed read end it at once with every output off.

### FIND STOP

While MOVE SERVO is on, FIND STOP appears in the DIRECTION row. It searches for the mechanical stop of one side and sets that end in the draft; it writes nothing.

![FIND STOP searching on the left](view:servo-hitec-move-find)
![A stop found on the left](view:servo-hitec-move-found)

- Tap LEFT END or RIGHT END. The horn goes to NEUTRAL, then 0.5° outward every 2 passes, up to the edge of the reach.
- A bind sets that end 1.0° inside the stop, marked `*`: `Stop at 4840. LEFT END set to 4915 in the edits.` The horn then follows that end.
- The draft keeps its existing values if the search reaches the end of travel without detecting a bind, times out after 40s or is cancelled with a second tap.
- Switch MOVE SERVO off, then use WRITE n VALUES to save the endpoint.

The thresholds are chosen, not measured with a horn against a block. [MOVE SERVO on the Hitec programmer](https://github.com/subtilitas/rcbench/wiki/HitecMove) holds every message and limit.

## Related pages

- [Servo](servo.md) and [Servo settings](servo-settings.md)
- [Servo programmer reference](https://github.com/subtilitas/rcbench/blob/main/docs/ServoProgrammer.md): every message, limit and limitation.
