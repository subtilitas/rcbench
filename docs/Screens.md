# Screens

<sub>**English** · [Deutsch](Screens-de.md)</sub>

A guide to the controls, readings and menu marks on each screen.

## The status band

Every screen shares the top status band. From right to left it shows STOP,
"?" on screens with a [guide](#the-screen-guide), the run clock (while ARMED
or after a run), the arm chip, any reported FAULT code or
[HWSTOP](#hwstop), the mode, and LINK or NO LINK. BENCH means the link is up and the panel controls the IOmcu's
outputs. SIM means no IOmcu answers and the panel uses its own models.
LA means the IOmcu runs the [logic analyser](LogicAnalyser.md) image. INJECT replaces the mode while a touch injector answers at I2C
(Inter-Integrated Circuit) address 0x14. The panel checks for an injector
once, at startup.

The arm chip identifies the outputs enabled by switching to ARMED:

| Chip | Outputs that drive |
| --- | --- |
| SAFE | none |
| SAFE PROG 2 (amber) | the programming port a KST, HITEC, YGE or ESC wire session holds, PROG PORT 1 to 4; `SAFE PROG` while a session holds an output's pin, a port of the servo node or a port whose number is not known. The pin stays held after the session's screen is left, and ARM is refused until LEAVE or PIN BACK on the session's page; a pin another writer holds has RELEASE PORT or RELEASE PIN there |
| SAFE MOVE (red outline, bolt) | the servo MOVE SERVO on the HITEC page moves on the held port, while the bench is SAFE ([MOVE SERVO](HitecMove.md)) |
| ARMED MOTOR | the throttle outputs, from MOTOR & ESC's ARM or a stick run on its PROGRAM; no surface and no programming port |
| ARMED SERVO | the surfaces and a pulsing PROG PORT, from SERVO; no throttle output |
| ARMED | every bound output, on an IOmcu older than protocol 4.18 |
| ARMED MOTOR + NODE | the local outputs as above, and the servo node's: its frame reads ARMED or a switch to it |
| ARMED NODE | the servo node's outputs alone: ARM NODE, the local bench SAFE |
| CONFIRM ON NODE (amber) | none yet: the servo node's card waits for its 2s hold, and neither its rail nor a move is on |
| NODE LOST | in place of STOP, when the latched STOP is an error of the servo node |
| NODE RAIL ON (red outline, bolt) | the bench SAFE and the servo node's rail on |
| NODE PORT ON (amber) | the bench SAFE, a port of the servo node switched on and its rail off: no voltage is on the port until the rail comes |

One word stands on the chip. On a SAFE bench what is on comes first, in this
order: ARMED NODE, NODE RAIL ON, SAFE MOVE, CONFIRM ON NODE, NODE PORT ON,
SAFE PROG, SAFE.

STOP works on every screen. It switches to SAFE and latches: STOP then reads `STOPPED` over `HOLD 2s TO RESET` in a
light frame (dark in the light theme), the arm chip reads STOP, and ARM and every ON are refused.
Navigating away, an alert expiring, the link recovering or ARM does not
clear it. A hold of STOP for 2s resets it once the IOmcu reports everything
off ([STOP: stop and reset](Stop.md)).
The bench stays SAFE after the reset.

ARM is at the bottom of a bench screen; STOP is at the top of the band.

A touch remains assigned to the area where it began until the finger lifts.
The status band occupies the top 60px of the panel.

- A touch that comes down on the band stays the band's. Sliding it down into
  the screen moves nothing there, and lifting it there presses nothing.
- A touch that comes down on the screen and slides up into the band is
  released at the last point it had on the screen. A drag on a slider or on
  the SERVO dial ends with the value it had at that point, and the distance
  travelled on the band is not added. A hold on ARM or OUTPUT ON is abandoned.
  A button, a key, a tile, a tab or a list row under that point is not
  pressed: the release is the panel's and not the finger's. Two controls
  take it, because they stop something: DISARM and OUTPUT OFF. STOP TEST
  in TEST's footer acts on its press already. The touch is not picked up again when the finger
  comes back down onto the screen; lift and press again.
- A contact that is more than 120px (the x and the y distance added) from
  where the previous report had it is taken as a lift there and a new press
  here. The touch controller is read every 10ms; its report interval on the
  panel is not measured. That lift presses nothing either, with the same
  three exceptions and STOP. The new press is a press like any other, except
  on a key of the SETUP list, where it scrolls and steps nothing.
- STOP and the home tag answer to a press that lands on them. A finger that
  slides onto STOP from the screen stops nothing.
- A second finger on STOP, on the home tag or on the alert band is answered
  while the first finger drags. After the home tag, the finger still on the
  glass moves nothing on the screen the tag leads to.

STOP is 168 x 48px at the right end of the band, starting at x 850. Its
touch area runs on to the edges of the glass: 174 x 54px, x 850 to 1023 and
y 0 to 53. Its word stands in the 16 x 28px face, 2.9mm tall. "?" is
40 x 44px, 8px left of STOP, from x 802 to 842. Its space stays empty on
screens without a guide, so the other chips keep their positions between
screens. The chips extend left from "?", with 4px gaps. Each is 44px tall,
with its label in the 10 x 20px font in the chip's middle, the dot of LINK
and the bolt of what is on counted with it. The touch area spans the band's height and extends 2px beyond each side of the
chip. The widest row combines a 10-hour run clock, ARMED MOTOR, a FAULT
code, BENCH and LINK in German. It is 528px wide and starts at x 270.

The home tag is 44px tall at x 8, y 8, with its name in the 20 x 36px font.
It ends at x 268 on MOTOR & ESC and at x 248 or earlier on other screens.
No chip row overlaps it; even the widest row leaves a 2px gap between the
tag and LINK.

### Chip help

Tap a status chip to open its help box: LINK or NO LINK, the mode, FAULT,
HWSTOP, the arm chip or the run clock. The box explains the current state and what
to do. It opens 4px below the band, aligned with the chip's left edge and
shifted left where necessary to remain 8px inside the panel.

The box is 640px wide, fitting 60 characters per line in the 10 x 20px font
with 21px line spacing. The FAULT and HWSTOP boxes span 1008px and fit 97 characters
per line, with one paragraph per set bit. No box overlaps the status band
or the alert band, so STOP remains visible.

- A tap opens it: press and lift on the same chip. A press that slides off
  the chip before it lifts opens nothing.
- The text follows the state while the box is open. A fault that appears
  shows at once, one that clears goes, and a box follows its chip when the
  run clock appears and moves the chips.
- A box whose chip goes closes: FAULT when the faults clear, HWSTOP when
  the heartbeat bit clears, the run clock
  when it goes.
- A tap on another chip closes the box and opens that chip's box, in one
  tap. A press on the other chip that slides off it before it lifts closes
  the box and opens nothing.
- Any other tap closes it and does nothing else: on the box's own chip, on
  the band beside the chips, on the home tag or on the screen. A tile, a
  button or the alert band under the finger is not pressed.
- A 1000ms hold on the band's empty part takes a [screenshot](#screenshot):
  the box stays for the picture and closes after it.
- STOP is the exception: a press on STOP closes the box and stops at once,
  as with no box.
- So is a control that stops what the bench drives: DISARM, OUTPUT OFF,
  PROG 5V OFF, ABORT of a stick run and of the ESC, KST and HITEC
  sessions, STOP TEST and STOP RUN, HOLD 2s: ARM + START on RUDDER AUTO,
  TEST and LIMIT RUN while its start steps or its run are under way, and
  on HITEC MOVE SERVO's ON and the FIND STOP key whose side searches. A press on one closes the box and acts, as with no
  box. ARM and OUTPUT ON are not among them: a press there closes
  the box and starts no hold.
- Leaving the screen closes it.
- A finger dragging on the screen when a second finger opens a box is
  released as at the band's edge.

When the link is up and the IOmcu has rejected link frames, the LINK box
ends with the count: `Rejected link frames: 37`. MOTOR & ESC shows the
same line in its header strip ([Refused frames](Link.md#refused-frames)).
The count updates while the box is open; the line disappears if the link
is lost.

The FAULT box names each bit, its code and what it means:

| Code | Bit | Set by this release |
| --- | --- | --- |
| 01 | LINK_SILENT | the IOmcu heard no request for 200ms; stays until the next arm, ARM's or ARM + START's FAILSAFE CLEAR on SERVO, the 2s hold of a supply's ON on SUPPLY or RECEIVER, STOP's reset or the IOmcu's next start |
| 02 | OVERCURRENT | never |
| 04 | OVERTEMP | never |
| 08 | STALL | never |
| 10 | HEARTBEAT | the safety line from the panel stopped while the panel sends it: a pressed emergency stop or an open heartbeat wire; a latched STOP shows STOP instead |
| 20 | VERSION | never |
| 40 | STORE_OFF | the IOmcu cannot write its flash this boot, or its last save read back wrong 3 times; set-ups run from RAM |
| 80 | WATCHDOG | the IOmcu's watchdog restarted it after its main loop stood still for 500ms; its outputs are off; the alert band shows `THE IOMCU HUNG AND RESTARTED ITSELF. HOLD ARM TO GO ON; REPORT IT IF IT RETURNS`; stays until the next arm, ARM + START's FAILSAFE CLEAR or STOP's reset |

For a bit this release never sets, or one the panel has no name for, the box
says to flash both boards from one release.

![The FAULT box with LINK_SILENT, HEARTBEAT and STORE_OFF set](img/band-fault.png)

![The LINK box](img/band-link.png)

![The LINK box with 37 refused link frames](img/band-link-refused.png)

![The SAFE box](img/band-safe.png)

![SAFE PROG 2 and its box](img/band-safe-prog.png)

![The ARMED MOTOR box](img/band-armed.png)

![The ARMED SERVO box](img/band-armed-servo.png)

![ARMED MOTOR + NODE: the bench and the servo node are ARMED](img/band-node.png)

![CONFIRM ON NODE: the node's card waits for its hold](img/band-node-confirm.png)

![NODE LOST: a STOP latched by the servo node's error](img/band-node-lost.png)

### HWSTOP

![HWSTOP in FAULT's place, and its box](img/band-hwstop.png)

With SETUP > PANEL > Hardware stop ON, the heartbeat bit (10) shows as a red
HWSTOP chip in FAULT's place, for a bench with a stop button in the
heartbeat line ([Hardware stop button](Safety.md#hardware-stop-button)). A
pressed button and a broken cable both show HWSTOP. The setting is OFF by
default, and OFF the band shows FAULT 10.

- HWSTOP takes FAULT's place, so the row of chips is no wider: HWSTOP is 6
  characters, `FEHLER 7F` 9. Other bits set with it are in HWSTOP's box,
  after its two paragraphs, and come back as a FAULT code when it goes.
- The chip is the danger red of the latched STOP's badge, its text dark in
  the dark theme and white in the light one.
- While it stands the panel reads STATUS at every 50ms poll, not every
  500ms. It goes on the first band drawn from a read without the bit, 80
  to about 180ms after the line closes, with no ARM.
- While the panel's own STOP is latched, while its reset runs and for
  1000ms after it, the band leaves out bit 10, as HWSTOP and as FAULT 10.

### RX>PWM chip

![The RX>PWM box](img/band-rxpwm.png)

While the IOmcu drives PWM outputs from the receiver and the state is LIVE
or HOLD, the band shows RX>PWM between the servo chip
and LINK: plain while the bench is SAFE, in red with a bolt inside a red outline once
the servo role is ARMED and the pulses go out. Its box says that the receiver's channels set the mapped outputs and
that RECEIVER, STOP, a lost link and a receiver line that stops switch the
pass-through off. The chip is dropped where it would not fit right of x 272.
WAIT, FAILSAFE, SILENT and OFF show no chip.

### Supply chip

![The supply chip and its box](img/band-supply.png)

![Two outputs on: SUPPLY's and the programming ports' 5V](img/band-supply-two.png)

![An output that does not answer](img/band-supply-lost.png)

While a supply output is on, every screen's band shows it left of the arm
chip: a bolt and `7.4V ON` in red inside a red outline. The full red fills
belong to ARMED and STOP. An output that does not answer reads `--V ?` on an
amber fill; beside another output that is on the chip stays red with its bolt and
ends in an amber `?`. It follows what the IOmcu reports, not what the
panel asked.

| Chip | Meaning |
| --- | --- |
| `7.4V ON` | an output is on; the voltage is measured, in steps of 0.1V |
| `7.4V+5V ON` | two are on. The `5V` of the programming ports is the converter's fixed voltage, not a reading |
| `--V ON` | on, without a voltage reading: the readings stopped, or the servo node's board does not measure its rail |
| `--V ?` | an output does not answer; it may be on |

- The outputs are the PD mini's, the programming ports' 5V of the rbmod
  carrier and the servo node's rail. The output of SUPPLY's model shows in
  SIM alone.
- A read older than its limit reads `?`, never off: 1500ms for the PD mini
  and the ports' 5V, and a servo node without a frame. After a lost link the
  `?` stays until a read shows the output off.
- A servo node whose frames stop, or that has lost its IOmcu, reads `?` if
  its rail was on, and nothing if it never was. The node switches the rail off
  itself 300ms after the panel's last KEEPALIVE and at once when the link
  ends; without its heartbeat its IOmcu does. The box says so in place of a
  button.
- During a programmer's power cycle the chip stays, for 13s at most. Once a
  STOP, an error or an OFF came in the session, the chip goes with the first
  read that shows the output off, in the off time of a CONNECT too: the IOmcu
  does not switch the output on again.
- The voltage changes once the reading is 70mV or more from the one shown.
- Its box has a line for each output: what is on, its voltage and what
  switches it off: OUTPUT OFF or PROG 5V OFF on SUPPLY, RAIL OFF on SERVO
  NODE. While that button takes no press the line names STOP. That is so for
  PROG 5V OFF from CONNECT to the end of LEAVE, for OUTPUT OFF while a
  session's power cycle has the output off, and for an output that does not
  answer.
- Where the row has no room right of x 272, the run clock gives way first.
  The servo chip is shortened next, then RX>PWM, the servo chip and BENCH or
  SIM go. Last the chip drops its word ON and then every voltage but the
  highest: `20.0V+`. STOP, the arm chip, FAULT or HWSTOP, LINK and the
  highest voltage always stand.

### Servo chip

![A scanned servo's chip and its box](img/band-servo.png)

![The chip during a SERVO run, and the notice that refuses another label](img/band-servo-run.png)

While a servo is active, the band shows its id in a chip left of the
others: the labelled servo the next run files under. A scan of its label,
NEW ID, a pick from the recent ids or its id typed on SERVO ID's keyboard
(Servo.md, SERVO LABEL rows) sets it; a restart clears it. With no
servo active there is no chip, and the band is as without it.

- The chip holds the whole id, 23 characters at most. Where the row has no
  room right of x 272 (the end of the widest home tag), it shows the dash
  and the 5 characters after it: `-0000A`. Where even that does not fit,
  the BENCH or SIM chip gives way; LINK still tells the two apart. In the
  widest row of all, a run clock of 10 hours or more, ARMED SERVO, FEHLER
  and LINK in German, the chip is left out.
- While a run is active (a servo test, a limit run, RUDDER AUTO, the
  start sequence of one of them, or the bench ARMED on SERVO) the chip is drawn on the accent's fill: the run's
  servo, fixed to its end.
- Its box says how the servo was set (a scan, NEW ID, a pick or typed), that a
  run holds it, and how it goes.

A scanned line, from the scanner or from the debug console's
`scan <text>`, does one of these, with its notice in the alert band:

| Line | Result | Notice |
| --- | --- | --- |
| an id, no run active | the id is the active servo; no screen changes | `SERVO KST_X10-0000A`; with the card's answer: its name, `NEW ON THIS CARD` or `NO CARD: INSERT ONE TO FILE ITS RUNS` |
| the active servo's id after 3.0s | nothing changes | `SERVO KST_X10-0000A  ALREADY ACTIVE` |
| the last line again within 3.0s, with no change of the servo between | dropped | none |
| another id during a run | refused; the run keeps its servo | `RUN IN PROGRESS: IT STAYS ON KST_X10-0000A. SCAN AFTER THE RUN.`, or `RUN IN PROGRESS: SCAN AFTER THE RUN.` with no servo |
| the run's own id during the run | dropped | none |
| a line that is not exactly an id (lower case, a space, no dash, 4 or 6 characters after it, a web address) | refused | `NO SERVO ID, SCAN A SERVO LABEL: ` and the line's first 24 characters |
| a line past 64 bytes | refused | `NO SERVO ID, THE CODE IS TOO LONG: SCAN A SERVO LABEL` |

The splash and the two update screens take no line. A run counts from the
hold on START or ARM to its last file written: a scan during a start
sequence is refused.

The card's answer comes from the logger task, frames after the scan. The
notice first names the id alone, then the answer replaces it:

| The card | Notice | DUT NAME |
| --- | --- | --- |
| no card mounted, at the scan or at the look-up | `NO CARD: INSERT ONE TO FILE ITS RUNS` | stays |
| no folder `Servos/<id>`, or a folder with no run's CSV | `NEW ON THIS CARD` | stays |
| runs whose names agree | the name | the name |
| runs whose names differ, every stamp a real date | the name of the newest stamp | that name |
| runs whose names differ, a stamp in 1980 or two newest stamps equal | the id alone | stays |
| runs without a `dut` value, or a first data row past 2,048 bytes | the id alone | stays |
| a folder that does not read | the id alone | stays |

A run's name is the `dut` value of the `info` cell on its first data row.
The look-up lists the folder once and reads each kind's highest number
(LIMIT RUN, RUDDER AUTO, AUTOMATIC TEST, SERVO run): up to 4 reads of
2,048 bytes. Numbers count per kind, and a FAT (File Allocation Table)
stamp is no order: a file written before the clock is set carries 1980. A
kind whose run carries no name is left out. A wrong name is worse than
none, so names that differ without real dates give none.

An answer is dropped when another id was set since, or when a run started
since. A DUT NAME typed since the scan stays, and the notice names the id
alone. The logger task mounts a card put in since the start before it
answers.

### An ARM the IOmcu refuses

The alert of a refused or given-up switch is built from the IOmcu's fault
bits at the refusal (`ui_band_arm_refused()`): the heartbeat bit from the
last line read of the attempt, the other bits as the band shows them.

| Bits | Alert |
| --- | --- |
| HEARTBEAT, Hardware stop OFF | `ARM refused: IOmcu gets no heartbeat. Check wire IO28 to GPIO 3 or stop button (FAULT 10).` |
| HEARTBEAT, Hardware stop ON | `ARM refused: HWSTOP. Release the stop button or check its wire, IO28 to GPIO 3.` |
| another bit | `The IOmcu did not switch to ARMED. Tap FAULT in the band for the reason.` |
| none | `The IOmcu did not switch to ARMED. Hold ARM again.` |

## The screen guide

"?" in the status band opens the current screen's guide. Numbered marks
identify its controls, and a dock explains each one. The menu, MOTOR &
ESC with ESC STICK, SUPPLY, SERVO with KST and HITEC, RECEIVER, SERVO NODE,
OUTPUTS, SETUP, LOGS, FILES, IMU, WI-FI and UPDATES have guides; the other screens have no "?". Keypads, keyboards, open lists, boxes, warnings and confirmation
dialogs also have no "?".

![The menu's guide at page 1](img/help-overview.png)

| Part | Figure |
| --- | --- |
| Dock | 480 x 488px, 8px from the panel's left or right edge, y 64 to 552; the page says which side |
| Live half | the other 528px of the body; the screen draws there and keeps running |
| Header | the page's title and "page / pages" |
| Item | its number in a 28px badge, the control's name in the accent colour, then what it does in the 10 x 20px face, 41 characters a row, 3 rows at most, broken at a space; a row ends before SD CARD, PD MINI, MOTOR & ESC, ESC STICK, LIMIT RUN, RUDDER AUTO, RUDER AUTO or PANEL UPDATE rather than inside it (`ui_help_row_len()`) |
| Items a page | 5 at most |
| Web line | `More: subtilitas.github.io/rcbench/help/`, German `Mehr: subtilitas.github.io/rcbench/help/de/` |
| PREV and NEXT | 124 x 48px, 8px apart, in the band from x 8 to 264, y 6 to 54, in the home tag's place, the same on every page |
| CLOSE | 140 x 48px, centered at the dock's bottom, y 496 to 544 |
| Marks | a 28px badge with the item's number: an accent disc of 24px in a 2px dark ring, so it shows on a lit accent button as well; 2px brackets at the control's corners, 3px outside it |

A badge covers no string the screen draws. It takes the first of 11
places, 4px from its control, that lies in the live half, keeps 2px from
the badges numbered before it, covers no other marked control from
outside its own and covers no string: inside the top-left corner, inside
the top-right corner, left and right of the control, inside the bottom
corners, in the middle, on the left edge, above and under the left end,
and on the top-left corner. A control less than 56px tall or wide tries
left of it first; a control whose own text starts at its left edge tries
inside the top-right corner first. The strings are those the screen draws
in the frames since the page opened; a string that shows up later under a
badge moves it, and the screen is drawn again. With every place covering
a string, the badge takes the first place the other rules leave; with
none left, the first place in the live half. A place on the control's
edge or corner counts as outside it. The guide forgets the strings when
it opens, when it closes and when the screen changes.

A control in the band has its badge under the band, below the control's
left end, then its right end, its middle, left and right of it. The dock
ends 4px above the alert band, so an alert covers none
of it. A control that runs past the live half is marked up to the half's
edge, and the screen's text there is cut at that edge.

PREV and NEXT stay in place when the dock changes sides, so repeated taps
at the same position keep turning pages. They occupy the band, which no
guide page marks. On the menu, tiles fill the body and each tile is marked
on one of the guide pages.

The buttons replace the home tag, which is inactive while the guide is
open. The band's chips start at x 270 or later, so the buttons cover no
chip, "?" or STOP. The home tag returns when the guide closes.

- A tap on "?" opens page 1. A press that slides off "?" opens nothing.
- PREV and NEXT turn the pages and act on a release on the same button.
  PREV on the first page and NEXT on the last are dimmed and do nothing.
- CLOSE closes the guide, and so does a press on "?".
- A press on the dock or on a badge does nothing.
- Any other press closes the guide and does nothing else: on the live half,
  on the band beside the chips, on the alert band.
- A 1000ms hold on the band's empty part takes a [screenshot](#screenshot):
  the guide stays for the picture and closes after it.
- A press on STOP closes the guide and stops at once. A press on a chip
  closes the guide and opens the chip's box on its release.
- A press on DISARM, OUTPUT OFF, ABORT, STOP TEST or STOP RUN closes the
  guide and acts, as with no guide.
- Opening the guide releases what the screen holds: a drag ends where it
  is, a hold on ARM is abandoned.
- A knob turn moves nothing while the guide is open, and the guide stays
  open.
- Leaving the screen closes the guide, and so does a change of the
  screen's pages: another task or tab, and on SUPPLY, SERVO and MOTOR &
  ESC the switch between SAFE and ARMED, the supply's output switching on or off and a
  run starting. A link lost or back leaves it open; the names on its page
  follow the state.
- While ARMED the guide offers only the pages whose dock covers no control
  that stops an output and no TARGET row; page 1 then says so in one line.
  The menu's pages all show while ARMED.

The menu guide has four pages:

1. The left two tile columns, with the dock on the right.
2. The right two tile columns, with the dock on the left.
3. STOP, the arm chip, "?" and the SIMULATED mark, with the dock on the left.
4. The empty part of the band used for the screenshot hold, with the dock
   on the right.

The guides of OUTPUTS, SETUP, LOGS, FILES, WI-FI and UPDATES have a set of pages for each state of
their screen. The dock takes the right half on page 1 and the left half on
the last page; a control the dock covers in part is marked where it shows.
None of these screens drives an output, so all their pages show while
ARMED.

| Screen, state | Pages | Marked |
| --- | --- | --- |
| SETUP, tiles | 2 | PANEL, SENSORS, SD CARD, WI-FI, UPDATES; OUTPUTS, WIRELESS, IOMCU, LAYOUT on the carrier, SAVE |
| SETUP, a list | 2 | the first whole row, the list's name, RESET; of the rows whole in view the first whose value opens the keypad, else the first with keys: its `-` or `<`, the value, `+` or `>`; SAVE |
| SETUP, SENSORS and WIRELESS | 2 | as a list, with the selected entry first |
| OUTPUTS, board view | 2 | the protocol list's face, LAST WRITE, PINS, the leftmost key; IN USE, UNBIND ALL PINS when offered, the rightmost key |
| OUTPUTS, PROG PORT entry | 2 | the entry's face, PIN, FUNCTION, SERVO TESTER, PORT PWM; then IN USE and a key, in the board view |
| OUTPUTS, grid view | 1 | the protocol list's face, the first cell, LAST WRITE; on a PROG PORT entry its face and rows |
| LOGS, file list | 2 | the folder tabs, a row, RESCAN, WI-FI; FILES, PREV and NEXT when paged, the scroll bar, DELETE, OPEN |
| LOGS, import view | 2 | DETECTED, SEP, NUM; the columns, BACK, PLOT |
| LOGS, plot | 2 | a series chip, the plot, BACK, `<` and `>`, `-` and `+` (not on an XY graph); MORE, FIT (not on an XY graph), A\|B |
| FILES, panes | 3 | LOGS, the left pane's folder, a row and scroll bar; RESCAN, COPY, MOVE, RENAME; the right pane, DELETE, NEW, INFO, OPEN |
| WI-FI, radio off | 3 | ACCESS POINT, JOIN HOME NETWORK, CHOOSE HOME NETWORK, FORGET HOME NETWORK, ACCESS CODE ON or OFF; HOTSPOT PASSWORD and ACCESS CODE, RANDOM or KEPT; the card |
| WI-FI, radio on | 1, 2 with the writes' button | the rows while the page is served, the lines under them, WI-FI OFF; the browser writes' button |
| UPDATES | 2 | CHECK FOR UPDATES or CANCEL, the steps; the card, the current step's hold or OPEN WI-FI, SKIP THIS STEP or SHOW SKIPPED STEPS, CANCEL UPDATE while an update that can be cancelled runs, OPTIONS |
| UPDATES, OPTIONS | 2 | as a settings list |
| UPDATES, SINGLE UPDATES | 2 | the IOmcu section, its hold, the WIRELESS DEVICES entry; the heading, the C6 radio's hold, BACK |
| UPDATES, the wireless devices' page | 1 | the three device rows, CANCEL UPDATE while an update runs, BACK |
| SEARCH | 2 | the found list; the card, SCAN AGAIN |

![SETUP's guide at page 1](img/help-setup.png)

![OUTPUTS' guide at page 1](img/help-outputs.png)

While OUTPUTS' [question card](#moving-a-pin-between-protocols) is up,
the guide shows no page, as while a list is open.

![LOGS' guide at page 1](img/help-logs.png)

![FILES' guide at page 1](img/help-files.png)

![WI-FI's guide at page 1](img/help-wifi.png)

![UPDATES' guide at page 1](img/help-updates.png)

WI-FI's network list, a keyboard, a kept value's view and the question
about an uploaded image leave no page.

### RECEIVER's and SERVO NODE's guides

![RECEIVER's guide at page 1](img/help-receiver.png)

![SERVO NODE's guide at page 1](img/help-servo-node.png)

| Screen, state | Pages | Marked |
| --- | --- | --- |
| RECEIVER | 2 | MAPPING while another tab shows, the bus, the pane's content, PROG 5V on a board that switches it; the port or ARM, the state, the counters, SERVO SUPPLY, PASS-THROUGH |
| SERVO NODE, every tab | 2 | the tab's controls on the left half, then those on the right half with ARM NODE |
| SERVO NODE, TEST after a run | 3 | RAIL ON, GRAPH and REPORT as well |
| SERVO NODE, one channel | 2 | the source, the readings, the buttons to the channels beside it, RESET PEAKS; the last 10s, BACK TO CHANNELS, the port's switch, ARM NODE |

A page is left out while its dock covers a control that stops: DISARM,
PASS-THROUGH OFF, RAIL OFF or a port's or supply's OFF. ALL PORTS OFF on
SERVO NODE's POWER lies under the dock of both pages, so POWER has a guide
only while the rail and every port are known to be off: the node's IOmcu
answers, the rail's STATE reads OFF, no port is on or wanted, and no switching
on or off is open. What is not known counts as on. A node with board 3 or an
IOmcu before protocol 4.44 gives no STATE of the rail and has no guide on POWER.
A press on the part of ALL PORTS OFF in view closes the guide and switches off;
a press on the guide's text over it does nothing.

### SERVO's and SUPPLY's guides

![SERVO's guide at page 1 on LIVE](img/help-servo.png)

![KST's guide at page 1](img/help-servo-kst.png)

A page for the left card takes the dock on the right. The pages for the
right card, SERVO's READY card and SUPPLY's readings and CONTROL card,
take the dock on the left and are the pages offered while ARMED. The task
on the left card decides the first pages:

| Screen and task | Pages, items |
| --- | --- |
| SERVO hub | LIVE, LIMIT RUN, RUDDER and KST's tiles and the port line (5); PLANE, a tile and OPTIONS (3) |
| PLANE | the list (1 or 2), the types (1), a plane's set-up (3) with CREATE (1), the chosen servo's card (5), the drawing (2), the angles (1), a batch's choice of the run (1), its steps (2) and its end (1) |
| SERVO LIVE and SWEEP | the horn's angle, the dial and the readings (3) |
| SERVO TEST | the AUTOMATIC TEST card, the caps, the plot and GRAPH in the run's box (3 or 4); PORT, READY, the rail line, ARM + START and OPTIONS (5) |
| SERVO LIMIT RUN | LOW END with HIGH END, the state lines and GRAPH after a run (2 or 3); PORT, READY, the rail line, ARM + START and OPTIONS (5) |
| SERVO RUDDER | LENGTH, the drive buttons, ZERO, RESET MAX and, without a knob that answers, -10us and +10us (4 or 5); DEFLECTION, TRAILING EDGE and the state lines (3) |
| SERVO RUDDER AUTO | the targets, MARGIN and TOLERANCE, ZERO and GRAPH after a run (3 or 4); DEFLECTION and TRAILING EDGE (2); PORT, READY, the rail line, ARM + START and OPTIONS (5) |
| SERVO LIVE, SWEEP and RUDDER, SAFE | PORT, READY, the rail line, ARM and OPTIONS (5); SET V, the plot, SPEED, the type and the buttons on LIVE and SWEEP (5), SET V, the plot, the type and the side view on RUDDER (4); SET V not on the rbmod carrier's programming port |
| SERVO KST and HITEC, SERVO tab | the tabs, CONNECT, READ ALL, the slot beside it (TYPE on KST, SERIES on HITEC, AFTER STOP while HITEC holds the port), the notes (5); FILES, MORE, RESTORE, WRITE n VALUES (4); PORT, READY, the rail line, WRITE and OPTIONS (5) |
| SERVO KST and HITEC, another tab | the tabs, the tab's first value, its `-` and `+` on a stepped KST row, MOVE SERVO on HITEC's D series TRAVEL, the notes (2 to 4); PORT, READY, the rail line, WRITE and OPTIONS (5) |
| SERVO's lists (the hub, SWEEP, RUDDER, RUDDER AUTO, HITEC) | as a settings list |
| SUPPLY LIVE | PLOT and TABLE, VOLTAGE and CURRENT LIMIT (3) |
| SUPPLY LIVE, the rail | the range and the four reading cards (5); the set points' values, RESET PEAKS, GRAPH after a run, OUTPUT ON and OPTIONS (4 or 5) |
| a settings list (MOTOR & ESC, ESC STICK, SUPPLY, SERVO) | a row, the strip's name and RESET name (3); a row's `-`, value and `+`, and SAVE (4) |

A page whose dock would cover a control that stops an output is left out
while that control shows:

- SERVO has no OUTPUT OFF. On KST and HITEC the READY card's supply row
  switches a live output off; their READY page takes the dock on the left,
  off the card. The session's pages take the dock on the right, over the
  card: they are left out while the supply row reads ON, the supply
  output is on or PROG 5V is on. On HITEC no page is offered while MOVE
  SERVO drives the horn: its ON, x 468 to 618, lies under the right dock
  from x 536 and under the left dock's last 20px. LIVE, SWEEP and RUDDER offer their pages with the output on,
  but none while ARM's steps run. SUPPLY's OUTPUT OFF, the footer's
  middle slot, lies under either dock, so SUPPLY offers no page then.
- SERVO's function screens offer no page while ARMED: either dock covers
  part of DISARM in the footer's middle slot. A run of the automatic
  test, a limit run or AUTO is ARMED, so the band then shows no "?".
- SERVO offers no page over a keypad, a keyboard, a warning, a question,
  a programmer or a run's settings; over a list it offers the settings
  list's pages.
  A list, keypad, page or keyboard of the KST or HITEC session leaves the
  READY page only. SUPPLY offers none over its keypad or the question about
  a live output.

### MOTOR & ESC's, ESC STICK's and IMU's guides

![MOTOR & ESC's guide at page 1 on LIVE](img/help-motor.png)

MOTOR & ESC's first page marks the left column with the dock on the
right; its second marks the rail with the dock on the left and keeps
TARGET in view. ESC STICK's pages replace them while the session is open
(`shared/ui/prog_esc/esc_stick_guide.c`). IMU drives no output, so both its pages
show while ARMED.

| Screen and state | Pages, items |
| --- | --- |
| MOTOR & ESC LIVE, SAFE | LIVE and PROGRAM, the telemetry card, THROTTLE, RENAME LOG and GRAPH after a run (4 or 5); TARGET, the readings, RESET PEAKS, ARM and OPTIONS (5) |
| MOTOR & ESC PROGRAM's list, SAFE | LIVE and PROGRAM, the two rows, RENAME LOG and GRAPH after a run (4 or 5); the rail's page as on LIVE (5) |
| ESC STICK, makers or models | BACK and the first row (2); SEARCH, `^` and `v`, and the count under the rows (3) |
| ESC STICK, a profile | BACK, the first item and the note under the card (3); the first item's `-` and `+`, the side column's `^` and `v`, MANUAL INTERVENTION REQUIRED where the profile has manual steps, RUN and OPTIONS (4 or 5) |
| ESC STICK's OPTIONS | as a settings list |
| IMU | Scan for sensor, Zero and Clear zero (3); the sensor's lines, X Y Z, the RATE line, HOLD 2s: CALIBRATE and OPTIONS (5) |

![ESC STICK's guide at page 1 on a profile](img/help-motor-stick.png)

The note under a profile's card names why RUN does not start: no
throttle pin, the binding not read, the panel's model of the supply, no
beep source, the supply on or not read off, a rating of the model, a
programmer that holds a port ([ESC STICK](#esc-stick)). The guide's item
for it is there whether or not a reason stands.

Either dock covers part of the footer's middle slot, x 348 to 676:

- MOTOR & ESC offers no page unless the bench is SAFE as the screen sees
  it: not ARMED, no ARM asked and unanswered, no DISARM unanswered. There
  the slot is DISARM.
- ESC STICK offers no profile page while ARMED, while a run is under way
  or its result shows, as the slot is ABORT or OK then. The list's pages
  cover no control that stops an output and show while ARMED.
- No page over RENAME LOG's keyboard, the signal-wire session, ESC
  STICK's search keyboard, its RUN warning or its manual steps.

## Screenshot

Hold the empty part of the band for 1000ms to capture the display,
including the band. The area is unmarked; the menu guide and the help
explain where to hold.

![The screenshot's popup](img/shot-popup.png)

| Part | Figure |
| --- | --- |
| Where | the band's whole height, from 8px right of the home tag to 8px left of the leftmost chip, worked out from the rectangles the band draws. The narrowest gap, over every screen with the band in English and German, is 176px SAFE with no FAULT chip and 106px ARMED MOTOR |
| The hold | 1000ms of frames, a late frame counting 100ms at most, as for a hold button. Nothing at 999ms |
| What ends it | a slide out of the gap, a chip that appears under the contact, any event of another contact, a lost touch event, a change of screen. Its release does nothing |
| Over a chip's box or the guide | they stay up for the picture and close when the hold ends, with a picture or without one. A release before 1000ms closes them and takes nothing. A second contact ends the hold and meets them by their own rules: its press closes them |
| What it is not | a press on a chip, the home tag, "?" or STOP. No screen sees the contact |
| Response at 1000ms | the band, no fill while held: `Screenshot taken.` in green, or the notice `Screenshot taken. The preview opens when the bench is idle.` in amber |
| Memory | 1,305,600B of PSRAM (pseudo-static RAM), the picture's 1,228,800B and the preview's 76,800B, from the capture to CANCEL or a save that worked. A restart loses it |
| No memory | the band says `Screenshot not taken: too little memory free. Close a log, then try again.`, and nothing else changes |
| A hold while one waits | replaces it in the same memory: `New screenshot taken. It replaces the waiting one.` |
| A hold while a stopped save ends | no picture: `Screenshot not taken: the last one is still being written. Wait a moment.`, for at most one row of the PNG |
| A kept value on the glass | no picture: `Screenshot not taken: a password or code is shown. Switch to another screen.` WI-FI refuses it while it shows a [HOTSPOT PASSWORD or ACCESS CODE](#hotspot-password-and-access-code) that is kept, on that value's view, on its keyboard and on the rows of a running radio with either one kept. A picture on the card can be read from the browser. A RANDOM password and code are taken, since they end with the session |
| Screens with no hold | SPLASH, the bus-fault screen, PANEL UPDATE and the IOmcu update's progress: they have no band. The release reminder: it cannot say whether a box covers it, and the popup would open after it has gone. MOTOR & ESC, the longest title, has no gap with ARMED MOTOR and a long FAULT chip |

The render task captures the current frame immediately, whatever the bench
is doing. Capture neither reads nor changes an output; STOP, DISARM and
other controls remain active. The image includes any open box, list or
keypad and appears as the operator sees it, including at Screen rotation
180°. The frame is drawn upright, then rotated on its way to the panel.
The capture notice appears one frame later and is absent from the image.

### The popup

The popup opens when the bench is idle, the current screen has a status
band, no other popup is open and no finger touches the glass. It accepts
only a new press, so the press that disarmed the bench or acknowledged a
dialog cannot activate it.

| Part | Figure |
| --- | --- |
| Preview | 256 x 150px, each pixel the mean of 4 x 4, top left of the body |
| Folder and name | `screenshots/` and the name with `.PNG`, under the preview |
| Keyboard | the file-name keyboard with its cursor ([The name keyboard](#the-name-keyboard)), x 280 to the panel's edge, keys of 67 x 74px. OK reads SAVE, `SPEICH.` in German. The words are in 16 x 28, in German in 12 x 24: `ABBRECHEN` has 2 columns of 140px |
| Band | STOP and the chips stay live. The home tag and the knob do nothing, and "?" does not show |

If any of these conditions stops being true, the popup closes. The image
and typed name wait for the conditions to be met again. Only CANCEL or a
successful save discards the pending image.

| The bench is idle when | Read from |
| --- | --- |
| the link answers, or the bench is simulated | the snapshot's `link_up`, the model's flag |
| SAFE, no arm waits | the snapshot's `armed`, `arm_wanted` |
| no STOP request waits | `s_stop_request` |
| the supply is off, no ON on its way | the snapshot's `supply.output`, the newest sample's output, `supply_live_or_coming()` |
| PROG 5V is off, no ON on its way | `prog5v_box_on()`, `supplies_live_or_coming()` |
| nothing of the servo node is live, asked or run | `panel_pair_chip()`, `srv_node_frame_live()`, `panel_srv_off_late()`, `panel_srv_test_watched()`, `panel_rio_prog_held()`, `servo_node_runs_scope()`, `servo_node_runs_running()` |
| no port is held | `supply_screen_port_held()`, `kst_panel_holds_port()`, `hitec_panel_holds_port()`, the HITEC page's holds in `s_drive` |
| no programming session is open | `kst_panel_is_open()`, `hitec_panel_is_open()`, `esc_stick_panel_stage()` |
| no programmer's card job is out | the KST and Hitec file and card counters |
| no sweep or pause | `servo_screen_sweeping()`, `servo_screen_paused()` |
| no automatic test or limit run | `servo_screen_testing()`, `servo_screen_limit_running()`, `s_servo_testing` |
| no ESC STICK run | `esc_stick_panel_profile()` |
| no update, install or download | the snapshot's `cu.active`, `s_cu_busy`, `s_fw_installing`, the download's flag and fetch |
| no FAULT bit is up | the snapshot's `faults` |
| no fault log write is out | `log_fault_busy()` |
| no log run, test file or capture is open | `panel_run_open()` |

Outputs drive only while ARMED, so SAFE also excludes a pulse on a pin.
Any remaining FAULT bit delays the popup until it clears. An open keypad,
keyboard, list, box or confirmation dialog also delays it.

### Saving

SAVE writes `screenshots/<name>.PNG`, creating the folder if needed. This
is not a FIXED folder: the bench reads nothing from it, and FILES and the
Wi-Fi page can rename or delete it like any other folder. A FILES pane
showing the folder lists the new file when it next refreshes.

| Part | Figure |
| --- | --- |
| Format | PNG (Portable Network Graphics), 1024 x 600, 8-bit RGB, each RGB565 value with its top bits repeated in the low bits |
| Default name | `SHOT` and 4 digits, one above the highest such name in the folder; `SHOT9999` at most |
| Name | up to 55 bytes in front of `.PNG`, the rules of FILES' names (`fm_name.h`) |
| A taken name | refused: `This name is taken. Type another one.` Nothing is overwritten |
| Size | 38,388 to 77,840B on the card, 8 files; the OUTPUTS screen with the board drawing gave the largest |
| Time | 5.3 to 6.3s alone; 0.40 to 1.00s with a Wi-Fi page write waiting for the card's lock. The cause of the difference is not traced. The console logs each save's time and each copy's |
| Memory while saving | 36,928B of PSRAM for the encoder, 16,384B of internal RAM for the card's buffer and 7,168B of internal RAM for the task's stack, freed at its end |
| Task | `shot`, priority 0 on core 0, below the render loop. The control task and the heartbeat take no part |
| Stack of `shot` | lowest 5,116B unused of 7,168B |
| Runs on a panel | 30 shots in a row: no error, no restart. No FLIP TIMEOUT and no watchdog line. `FM_ERR_BUSY` was not produced in 3 runs with a save and a Wi-Fi page write overlapping: both sides wait and complete |
| Second contact on a panel | 6 of 6 checks passed: a second contact during a hold takes no picture and its press acts; a contact already down takes no hold; STOP during a hold acts; a hold over the guide with a second contact takes none; the popup waits for all contacts to lift and presses no key; 5 contacts down at once on a list leave no stuck press |

The save first writes `<name>.PNG.NEW`, then renames it. Canceling the save
or removing the card leaves no file with the requested name. A power cut
leaves the `.NEW` file; saving that name again deletes it.

![A save under way](img/shot-saving.png)

![A card that was full](img/shot-full.png)

| During or after saving | Popup response |
| --- | --- |
| during | `Saving 42%` and a bar. Only CANCEL responds |
| successful save | closes; the band: `Saved: screenshots/SHOT0007.PNG` |
| missing or removed card | `No card. Put one in and SAVE again.` |
| a full card | `The card is full: delete files, then tap SAVE again.` |
| write-protected | `The card is write-protected: move the slider on its side, insert it again.` |
| a write failed | `The write failed. The picture is kept: SAVE again.` |
| no memory for the encoder or the buffer | `Screenshot not written: too little memory free. Close a log, then try again.` |
| another card job holds the card past 2000ms | `The card is busy. SAVE again in a moment.` |
| the bench stopped being idle during the save | on the next opening: `The bench was busy. Nothing saved. Tap SAVE again.` |

On failure, the popup retains the image and shows the error. Saves share
the card lock with FILES and the Wi-Fi page, so only one card job runs at
a time. Wi-Fi page writes wait up to 2000ms for a save, then return
`PANEL_BUSY`.

CANCEL during a save stops writing at the next row and discards the image
once writing has stopped. If the bench stops being idle, writing stops in
the same way but the image is kept. A message about that interruption, or
an error received while the popup is closed, appears when the popup next
opens. A new capture or CANCEL clears the message.

The render task copies all 1,228,800B in one frame. Spreading the copy
across frames would mix their contents because the frame buffers change
every frame. Copying takes 0.1ms on the build machine and 25.8 to 31.6ms on
the panel, with a median of 28.3ms over 54 copies. The console logs each
copy's duration.

At least 1 panel frame was missed during the run. During a sweep the frame
rate is 30 to 37fps; the 5s measurement remains unchanged around a hold.
The duration of the individual frame containing the copy is not measured.
The control task on the other core does not wait for the copy, and the
frame watchdog allows 1000ms.

## The alert band

A fault that the current screen does not show appears in a red alert band
across the bottom of every screen with a status band. It is 44px high and
uses the 10 x 20px font, with up to 2 lines of 97 characters each. It covers
the bottom 44px while visible; ARM and every control that stops the bench
end above it.

- It clears 30s after the frame it arrived in. A new alert, even with the
  same text, starts the 30s again. A notice, the [hint of a hold
  button](#hold-buttons), shows in amber for 4s and gives way to an alert.
- The word that something asked for has worked shows in green
  (`UI_C_OK`) with the ink of a fill for 4s: a [plane saved](Planes.md#saving), a
  SCAN on PLANE that has given every position its servo, a log renamed, a
  screenshot taken or saved, the IMU's accelerometer calibrated, a release's
  printer files written with none failed or refused, the servo node bonded. An
  alert and a notice go before it: while one shows, the green one waits, up to
  30s. A newer alert or notice drops it, waiting or shown, so green never
  follows a newer refusal. What clears a [notice](#hold-buttons) clears it, STOP
  on the press among them.
- The end of an update that worked, of the IOmcu, the C6 radio or a wireless
  device, is green for 30s or until a tap on the band. STOP, a fault bit and a
  change of screen leave it. A notice covers it for its 4s, and it goes on for
  the rest of its time. A newer alert drops it.
- A tap on the band clears it earlier: press and lift on the band, marked
  with an `x` at its right end. The screen beneath receives neither that tap
  nor a second finger's on the band; only the first finger's lift clears.
- An alert that arrives while a finger is on the band is not cleared by
  that lift.
- The controls that stop what the bench drives end above the band, panel
  y 556 to 599: DISARM, OUTPUT OFF, a stick run's ABORT (y 496 to 551),
  its ABORT on a manual step (y 444 to 491), STOP TEST and STOP RUN. A press
  on one with an alert showing is its own, and the alert stays. A stop
  control a screen draws under the band acts on the first press, and the
  press clears the band; ARM and OUTPUT ON under the band are not pressed:
  the tap clears the band and starts no hold.
- An alert that arrives while a finger is already down on a control leaves
  that press to the control: its release acts as with no alert.
- "The touchscreen does not answer, ARMED is blocked. Switch the panel off and on.", shown at start, stays
  until restart and has no `x`: no touch is there to tap with. A later alert
  shows over it; once that one clears, it shows again.
- "The panel restarted after a fault of its firmware. Report it (PANIC)." shows after the start
  screen when the panel's last reset was a fault of its firmware: PANIC,
  INT_WATCHDOG, TASK_WATCHDOG, WATCHDOG or CPU_LOCKUP. "The panel restarted:
  its supply voltage dropped (BROWNOUT). Check cable and supply." shows for
  BROWNOUT and POWER_GLITCH. An alert raised during the start screen shows
  first, and this one once that is closed. After an update that went back, the band shows
  the update's line in their place. The bench starts SAFE as at every start.
  The reason of every start is in the
  [fault log](#a-start-in-the-fault-log).

## Hold buttons

A hold button acts after 2s of contact (`UI_HOLD_S`). Every control that
switches a voltage, a supply or an output on is a hold button; one that
stops what the bench drives, such as OUTPUT OFF, PROG 5V OFF, PORT PWM
OFF, DISARM, STOP or ABORT, acts on the press: the command goes as the
finger comes down, and a finger that slides off or a touch that is lost
has stopped already. From the moment a hold has asked ON or ARM the
button reads OUTPUT OFF, PROG 5V OFF or DISARM, before the supply, the
port or the bench answers: a press in that time takes the ON or the ARM
back. Releasing a hold button earlier
sends no command. Instead, the alert band shows a hint for 4s: amber
(`UI_C_WARN`) with dark text, rather than the danger colour. Tap the band
to dismiss it earlier. The hint fits on one line of at most 97 characters.

A short tap is not a fault, so the hint is a notice. Alerts take priority:
while an alert is visible, one notice waits, the latest, and shows for its
own 4s once the alert has cleared. A notice that has waited 30s
(`UI_NOTICE_WAIT_S`) is dropped, and so is one that waits when the screen
changes. An arriving alert replaces a visible hint.

- The hint appears only when the finger lifts while still on the button. It does
  not show when the finger left the button first (the hold is abandoned),
  when the touch was lost or the release is not a tap (`TOUCH_FLAG_NO_TAP`),
  for a second finger's contact, or on a screen without the status band.
- A release at 2s or later follows a hold that has acted and shows no hint.
- A press on STOP clears the hint in the same frame, and so do a fault bit
  that comes up on the FAULT chip and a switch from ARMED to SAFE,
  including one caused by an error. An alert stays through both.
- The bus-fault screen has no band. Its hold shows the hint in place of
  its 64px bar, amber with dark text, for 4s. A tap on the bar closes it.
- `TAP TO CONTINUE` on the bus-fault screen, shown when no IOmcu
  answered, is a tap: it leads to the menu in simulation and shows no hint.

The label says the gesture where it fits, as `HOLD 2s: ` and what the hold
does: HOLD 2s: ARM, HOLD 2s: OUTPUT ON, HOLD 2s: CONNECT, HOLD 2s: ARM +
START. The confirmations that switch nothing on read `HOLD 2s TO` and a verb.
A button without room for it keeps its short name, and its hint says the
gesture after a tap: PROG 5V ON and `6.00V ON` on SUPPLY and RECEIVER (136px),
and WRITE n VALUES of the programmers. A button whose press acts, such as
DISARM, OUTPUT OFF or a CONNECT that switches no supply, never carries it.

| Button | Hint |
| --- | --- |
| ARM on MOTOR & ESC and SERVO | `Hold 2s to switch to ARMED.` |
| ARM on LIVE, SWEEP and RUDDER while it switches PORT PWM or the supply on | `Hold 2s: the port and its supply go on, then ARM.` |
| OUTPUT ON on SUPPLY, `6.00V ON` in RECEIVER's servo supply box | `Hold 2s to switch the output on.` |
| PROG 5V ON in the PROG 5V box on SUPPLY and RECEIVER, rbmod carrier | `Hold 2s to switch the programming ports' 5V on.` |
| CONNECT on the KST and HITEC programmers, where the session switches the servo's supply | `Hold 2s to connect and switch the port's supply on.` |
| The hold on the HV, frame rate and soft limit warnings of SERVO, KST and Chaservo, and on Hitec pages | `Hold 2s to apply.` |
| HOLD 2s: ARM + START on TEST | `Hold 2s to arm and start the test.` |
| HOLD 2s: ARM + START on LIMIT RUN | `Hold 2s to switch the port and its supply on, ARM and start the limit run.` |
| HOLD 2s TO WRITE, and WRITE n VALUES on the KST and HITEC programmers | `Hold 2s to write.` |
| HOLD 2s TO RESTORE | `Hold 2s to restore.` |
| HOLD 2s TO CONTINUE | `Hold 2s to continue.` |
| HOLD 2s TO LEAVE | `Hold 2s to leave.` |
| HOLD 2s TO LEAVE WITHOUT WRITING on the KST and HITEC programmers | `Hold 2s to leave without writing the edits.` |
| HOLD 2s: MOVE on the Hitec programmer's MOVE SERVO page | `Hold 2s to move the servo.` |
| HOLD 2s TO LOAD | `Hold 2s to load.` |
| HOLD 2s TO RELEASE | `Hold 2s to release the port.` |
| HOLD 2s TO REPAIR | `Hold 2s to repair.` |
| HOLD 2s: RUN on a stick run's warning | `Hold 2s to run.` |
| DONE of a stick run's step before a power-up | `Hold 2s to confirm the step before the supply switches on.` |
| HOLD 2s TO INSTALL on Wi-Fi | `Hold 2s to install.` |
| HOLD 2s TO DOWNLOAD & INSTALL on UPDATES and in the update reminder | `Hold 2s to download and install.` |
| HOLD 2s TO UPDATE THE IOMCU on UPDATES' step 2 and on SINGLE UPDATES | `Hold 2s to update the IOmcu.` |
| HOLD 2s TO UPDATE THE C6 RADIO on SINGLE UPDATES | `Hold 2s to update the C6 radio. Wi-Fi stays off until it ends.` |
| HOLD 2s TO REINSTALL THE C6 RADIO on SINGLE UPDATES | `Hold 2s to reinstall the C6 firmware of this panel's release. Wi-Fi is off while it is sent.` |
| HOLD 2s TO UPDATE THE DIAL on SINGLE UPDATES | `Hold 2s to update the Dial. Its knob stops until it connects again.` |
| HOLD 2s TO REINSTALL THE DIAL FIRMWARE on SINGLE UPDATES | `Hold 2s to reinstall the Dial firmware of this panel's release.` |
| HOLD 2s TO UPDATE THE POWER NODE on SINGLE UPDATES | `Hold 2s to update the node. Its readings stop until it connects again.` |
| HOLD 2s TO REINSTALL THE POWER NODE on SINGLE UPDATES | `Hold 2s to reinstall the node firmware of this panel's release.` |
| HOLD 2s TO UPDATE THE BALANCE NODE on SINGLE UPDATES | `Hold 2s to update the balance node. Its reports stop until it connects again.` |
| HOLD 2s TO REINSTALL THE BALANCE NODE on SINGLE UPDATES | `Hold 2s to reinstall the balance node firmware of this panel's release.` |
| HOLD 2s TO CLEAR ALL PIN ASSIGNMENTS on OUTPUTS | `Hold 2s to clear all pin assignments.` |
| OVERWRITE on FILES' editor's question | `Hold 2s to overwrite.` |
| HOLD 2s TO ACKNOWLEDGE on the bus-fault screen | `Hold 2s to acknowledge.` |
| HOLD 2s TO RECONNECT on the bus-fault screen | `Hold 2s to reconnect.` |

### The flash

Every hold button flashes on the frame its hold completes: the whole
button white, black, then its settled colour, twice, 50ms a phase
(`UI_HOLD_FLASH_PHASE_MS`), 300ms in all (`UI_HOLD_FLASH_MS`). At 60 frames
a second a phase is 3 frames. A slower frame ends the phase it falls in and
no more, so every phase is drawn at any frame rate. The settled colour is
the one the hold fades to: the danger red for ARM, OUTPUT ON, PROG 5V ON,
CONNECT of the servo and ESC programmers, HOLD 2s: RUN of a stick run and its
DONE before a power-up; amber for HOLD 2s: ARM + START, whose sequence waits for ARMED and its read-backs before the run, and for HOLD 2s: ARM NODE, which
waits for the hold on the node.

- The flash starts with the hold, not with the answer. ARMED, the output
  or the run arriving inside the 300ms restarts nothing; a press gets one
  flash.
- A button that goes as its hold fires, such as a warning's HOLD TO APPLY,
  a programmer page's hold, HOLD 2s: RUN of a stick run and OVERWRITE,
  flashes where it was drawn. The
  screen beneath is drawn again when the flash ends.
- A state that arrives with no press, such as ARMED from another screen,
  flashes the button once.
- STOP's reset hold flashes in the same way, inside STOP's frame.
- The flash rate on the panel is not measured.

### Shapes

A cut corner says something; a round corner takes a finger.

| Shape | What has it |
| --- | --- |
| title tag, 20px, cyan, at a card's top left, its last corner cut | the card's name: READY, ROTOR, AUTOMATIC TEST. No cyan title stands in a card |
| card, its top left and bottom right corner cut 10px | readings, a plot, a list of facts, a picture, a keypad, a page that asks |
| box in a card, both corners cut 5px | one figure, a line that takes no press |
| key, all corners round 8px, a hairline edge | a button, a tile, a value box, a field with a list, a row that opens or steps |
| flat row, a hairline below | a row that takes no press: a table's, a setting that is derived or held |
| trough with raised parts | a choice of a few: the tabs, 2 RUNS to 4 RUNS, PROPELLER and EDF, the counts, runs, ports and pulses of PLANE, the bench or the servo node on OUTPUTS |

- STOP is round. The home tag is cut and takes a press: it is the one exception.
- In the light theme every neutral key has the hairline; its fill is close to the card's.
- The chosen part of a trough has its word in cyan. In a list the chosen row is cyan. A key that is cyan over its whole
  face is the page's main act.
- The parts of a trough take a press up to the middle of the gap between them.
- `-` and `+` are neutral keys on every screen.
- A value changed and not yet written or saved has a cyan `*` before it: on KST, HITEC, YGE, ESC wire and ESC STICK, in
  a settings list, before a file's name in the editor and before a plane's. The value keeps its own colour.
- A row whose value can destroy a servo has the red outline and the warning sign, as the tag of that value.
- A key's word is in 10 x 20 where it fits with 6px at either side, else in 8 x 16.
- A plot's line is 2px wide, the rising line of a SERVO run over its pulse 3px. COMPARE and RECEIVER draw 1px.
- The bar that marks a chosen row stands inside the row, 3px from its edge and 4px wide.

`shared/ui/controls/ui_shapes.c` draws these parts. `tools/check_shapes.py --check`
fails on a screen that draws a corner itself and is not on the tool's list of
pictures: icons, boards, connectors, a servo. It fails too on a key's outline
without an entry that names its press.

### Button colours

The fill of a button says what a press does to an output. A full red
button makes something safe on the press: it stops, disarms, switches off or
aborts. No full red button starts, saves, deletes, leaves or acknowledges.

| Class | Buttons | Available | Active | Waiting | Refused |
| --- | --- | --- | --- | --- | --- |
| Output action: switches an output on, arms, starts a run, writes a servo | ARM, OUTPUT ON, PROG 5V ON, HOLD 2s: ARM + START on TEST, RUDDER AUTO and LIMIT RUN, CENTER on LIVE, SWEEP on SWEEP, 1000us, CENTER, 2000us, -10us and +10us on RUDDER, the servo and ESC programmers' CONNECT, WRITE n VALUES and MOVE SERVO, HOLD 2s: RUN of a stick run, PASS-THROUGH ON on RECEIVER; on SERVO NODE ARM NODE, RAIL ON, a port's ON, ACTIVE PORTS ON, a raise of the set point while the rail is on, READ ALL 9 and ARM + START | green (`UI_C_OK`) | red (`UI_C_DANGER`): an output is on, ARMED, a write runs, the servo is driven; the label says what a press stops (DISARM, OUTPUT OFF, PASS-THROUGH OFF, RAIL OFF, STOP RUN, PAUSE, ABORT; MOVE SERVO alone reads ON) | amber (`UI_C_WARN`): PAUSED, WAIT, the step of ARM + START and of ARM on LIVE, SWEEP and RUDDER, and of the programmers' WRITE n VALUES; ARM NODE until the node's own hold | grey (`ui_button_off_fill()`), faint label |
| Emergency | STOP | red | red, flashes on the press | - | never |
| Edit | `-` `+`, value boxes, RESET MAX and ZERO on RUDDER, RESET CATEGORY on SETUP, DISCARD, READ AGAIN | neutral (`UI_C_PANEL_HI`) | - | - | grey |
| SAVE on SETUP | SAVE, SAVED, WHEN IDLE, NOT SAVED | cyan (`UI_C_ACCENT`) while something is unsaved or FAULT 40 shows (SAVE) | - | amber (WHEN IDLE) | neutral with the label in red (NOT SAVED); SAVED is neutral |
| Next step: switches nothing on | CREATE, SAVE, CONTINUE and DONE on PLANE, BIND on WIRELESS | cyan (`UI_C_ACCENT`) | - | - | grey |
| Navigation | tiles, tabs, OPEN, PLOT, CLOSE, openers | neutral; the word of a selected tab cyan (`UI_C_ACCENT`) | - | - | grey |
| Delete | DELETE on FILES, LOGS and a plane's file | neutral, the label in red | - | - | grey |
| Question | the hold of a page that asks: APPLY, WRITE, READ, RESTORE, LEAVE, RELEASE, OVERWRITE, DELETE; HOLD 2s TO ACKNOWLEDGE and HOLD 2s TO RECONNECT on the bus-fault screen | neutral or sunk; under the hold it fades to cyan, to red where the hold switches something off, destroys data or raises a live voltage (APPLY of HV SERVOS ONLY while the output is on, with the bolt before its word; LEAVE, RELEASE, OVERWRITE, DELETE, UNBIND, a read or a leave that drops edits), ACKNOWLEDGE and RECONNECT to green | - | - | grey |
| Opens a question | RUN n on ESC STICK | cyan (`UI_C_ACCENT`): a page with its own 2s hold follows | ABORT, red | - | neutral |
| Opens a question | WRITE n VALUES and RESTORE FROM BACKUP of the ESC signal wire session | neutral (`UI_C_PANEL_HI`) | - | - | grey |
| Manual step | MANUAL INTERVENTION REQUIRED and the MANUAL tag on ESC STICK, ALL STEPS before a run until the steps are read | amber (`UI_C_WARN_FILL`): hands are needed at the ESC | - | - | - |
| Give back | LEAVE of a servo or ESC programmer, of a session on SERVO NODE's BUS and of READ ALL 9 | neutral: it gives the port back and pulses return, it is no way to safety; STOP and ABORT are | - | - | grey |
| Log | START LOG and STOP LOG on SERVO NODE | neutral: a log drives no output | - | - | grey |
| Choice | HV SERVO's hold on SERVO NODE's TEST, KST EXPERT MODE | neutral; no output follows it before a START | - | - | grey |

Both themes use the same roles; the light theme, the one for sunshine, has
its own colours (`shared/theme/ui_theme.c`). `tools/check_palette.py --check`
holds their contrast: 4.5 to 1 for every word, 7 to 1 for the light theme's
text, labels and notes. `tools/ui_contrast.py --check` measures it on every
view. The nodes and the dials draw with the dark theme's roles, the web
pages with both themes' (`tools/gen_web_tokens.py`): one table holds the
colours of all of them.

A reading has the colour of its quantity on every screen, in LOGS, on the
dials and on the nodes:

| Quantity | Dark theme | Light theme |
| --- | --- | --- |
| volts | yellow | dark yellow |
| amperes | pink | dark pink |
| watts | blue | blue |
| rpm | leaf green | dark green |
| temperature | copper | dark copper |
| pulse, target, throttle; an angle outside a plot | cyan | dark cyan |
| a position measured, beside its command in a plot and on the servo dial | white | near-black |

The unit stands beside every value, so no reading needs its colour. A hold's fade runs
from the available green to the colour the button holds next.

One function draws every hold of the output action class,
`ui_action_hold()` (`shared/ui/controls/ui_widgets.c`). `tools/check_holds.py --check`
fails on a hold with a fill of its own that its list does not name, by file,
function and number of draws, with what the hold does instead. It fails too
on a screen that counts, fades or flashes a hold itself instead of using
`ui_hold_t`.

A hold that would do nothing is grey: one function per button gives the
reason to the draw and to the press, which shows it and starts no hold. A
reason that comes under the finger ends the hold.

A word that says an output is on has the same red as its OFF button: `RAIL ON
6.02V` and a port's `ON` on SERVO NODE, `PROG 5V ON 5.02V 0.120A` on SERVO's
hub, `ON` in the PROG 5V box, on RECEIVER's supply line, the band's supply and RX>PWM
chips, SUPPLY's voltage, SETUP's servo node line and the power line after a servo run. The bolt stands
before it where the line has room; the word says it everywhere. Amber means
look here, never on: a port that a programmer holds with no voltage on it
is amber.

A tap on a grey HOLD 2s: ARM + START puts the first red row of the READY
card in the alert band as a notice, amber for 4s, as a hold's hint: `PORT:
AUTO PROGRAMS A SERVO ON THE PROG PORT` on RUDDER AUTO, `STEPS: NO STEP
CHOSEN` on TEST, `METER: NO SERVO CURRENT METER: SET UP THE INA3221 ON SENSORS` on LIMIT RUN; the card's state line says the same.

Two more buttons are grey while their first check fails, so no green hold
ends in a refusal the panel knew before it. A tap puts the reason in the
alert band as the same notice:

| Button | Grey while |
| --- | --- |
| OUTPUT ON on SUPPLY | the header reads `NOT ANSWERING`, or a programming port holds the supply |
| CONNECT on KST and HITEC | OUTPUTS is the target, STOP is latched, the bench is ARMED, the port has no pin or another function than SERVO PWM, or waits for one, PROGRAMMING VOLTAGE or CURRENT LIMIT is above the SUPPLY limits, the carrier's input is low, or a servo node's port takes no session. KST also while the output is on under 4.8V; HITEC also with a CLASSIC servo and no supply the bench switches, and with a D series receive mode not taken by the IOmcu |

OUTPUT OFF, LEAVE and ABORT are never grey for these. A reason that comes
up during the hold ends it, and the band names it. While the panel has not
read the IOmcu's ports, as after one read without an answer, CONNECT is grey
and a tap names nothing. A hold that runs then goes on; at its end the ports
are looked at again, and still unread the band says `PORTS NOT READ YET: WAIT A MOMENT`.

### Leaving a page

Each word has one meaning:

| Button | A press |
| --- | --- |
| BACK | goes one step back; nothing is lost and nothing changes |
| CLOSE | closes what lies over a screen: a guide, a file's INFO, a list, COMPARE's panel. What was chosen in it stands |
| CANCEL | drops an entry or answers a question with no: nothing is applied, written or deleted |
| LEAVE | ends a session with a servo or an ESC and gives its pin back |
| DONE | ends an entry and keeps it: a keyboard, a plane's page |
| STAY | answers a question about leaving with no: LEAVE PROGRAMMING, unsaved changes |
| ABORT | stops what runs, on the press |

BACK stands where the page has room for it:

| Page | BACK |
| --- | --- |
| LOGS' import view, plot and table, ABOUT | bottom left |
| UPDATES' SINGLE UPDATES and the wireless devices' page, BACKUP, SETUP CODE | bottom right: the footer's left slot holds the page's name, the right column its keys |
| ESC STICK, ESC wire, YGE | top left, before the page's name or its tabs |
| SERVO NODE's channel | in the right card, BACK TO CHANNELS |

Every other screen has the home tag alone, which moves up one level.

### Touch targets

A control takes its press on 48px or more each way (`UI_TAP_MIN`, 7.2mm).
Tabs of 40px and less take it on 48px over the free space round them:
SERVO NODE's, LOGS' and FILES', and PLOT and TABLE on SUPPLY. These have less:

| Control | Its smaller side | Why |
| --- | --- | --- |
| the READY rows of SERVO | 30px | up to 10 rows; a miss opens a neighbour's list and drives nothing |
| the rows of SERVO NODE's CHANNELS, PASS, TEST and BUS | 35, 29, 30 and 27px | 9 channels at once; on PASS a row opens the source list from its left end to x 262, the left edge of that list, so a second tap picks nothing in it; on CHANNELS the source tag does and the rest of the row opens the channel |
| GRAPH and TABLE of a run with 4 chips, on the graph and on the table | 28px | the fourth chip stands under them on the graph; with fewer chips they take 48px |
| the band's "?" | 44px wide | it takes the band's whole 60px of height, between STOP and the run clock |
| the chips of a graph | 44px | 4 chips over the plot |
| LIVE and PROGRAM on MOTOR & ESC | 46px | the row over the cards |
| SERVO's speed row, PLOT, TABLE and BALANCE and RENAME LOG on MOTOR & ESC | 40px | the card's height |
| the profile's line on SERVO's output card | 32px | one line of the card |

`test_help_*` hold every control a screen's guide marks to this list, and
`test_srvn_screen` every control of SERVO NODE.

## Menu marks

![The feature menu](img/overview.png)

The menu has 7 tiles in 2 rows, 255px tall and 243px wide, with 10px margins;
RECEIVER takes two columns, 496px.
Each tile has a 40px icon, a name in the 20 x 36px font and a description
in the 10 x 20px font. The first row contains the workbenches MOTOR & ESC,
SERVO and SUPPLY; the second contains the instruments RECEIVER
and BALANCE. The last column has LOGS above SETUP.

The 4-column layout rejects a fourth workbench or instrument at build time
(`shared/ui/frame/overview_screen.c`). Programming has no separate menu tile.
ESCs: MOTOR & ESC > PROGRAM. Servos: the KST and HITEC tiles of SERVO.

Below each tile name, the description uses up to 2 rows of 22 characters,
with 8px clearance at each side:

| Tile | Line |
| --- | --- |
| MOTOR & ESC | drive, V/A, rpm |
| SERVO | travel, current, programming |
| SUPPLY | set and log V/A |
| LOGS | runs, files |
| RECEIVER | S.BUS, PPM, frames |
| BALANCE | vibration, phase |
| SETUP | panel, pins, card, Wi-Fi |

SIMULATED marks a tile when the bench does not report the screen's data
source: either the IOmcu lacks the capability or the sensor is disabled
under SETUP > SENSORS. For MOTOR & ESC the power node counts as the pack's
sensor as well (SETUP > WIRELESS, [Nodes](Nodes.md#the-panel)). For
BALANCE the balance node counts as the vibration sensor. The screen still
opens and uses its model.

The mark describes the screen as a whole, not each displayed value. SERVO can appear
without the mark while using the panel's supply model as its rail meter,
if neither a PD mini nor an INA3221 is enabled. Each screen identifies the
source of its readings.

| Tile | Without the mark when |
| --- | --- |
| MOTOR & ESC | the IOmcu drives ESCs, and either holds an INA228 set-up enabled on SETUP, SENSORS or the power node is the pack's source: Power node ON, INA228 source NODE and a node bound |
| SERVO | the IOmcu drives servo PWM outputs |
| SUPPLY | the PD mini is enabled in SUPPLY's PD mini settings whatever the IOmcu reports; otherwise the panel runs its own model of a supply |
| BALANCE | the IOmcu reports vibration sensing, or Balance node is ON and a node is bound (SETUP > WIRELESS, [Balance](Balance.md)), whether its link is up or dropped: the tile carries the mark exactly when the BALANCE screen shows SIMULATED |
| RECEIVER | the IOmcu serves the receiver pages: boards 1 and 2 from link protocol 4.51 |

The capability bits come from the IOmcu at bring-up. With no IOmcu
answering, MOTOR & ESC, SERVO and RECEIVER carry the mark too.

Both sources of pack sensing count as configured, whether they answer or
not. An enabled INA228 that does not answer, or a bound node that is not
connected, leaves MOTOR & ESC without the mark. SETUP > WIRELESS shows the
node's link, and an ARM of MOTOR & ESC with INA228 source NODE is refused
while no node reading came in the last 100ms.

The menu with the IOmcu's INA228 OFF and the power node as the pack's
source:

![The menu with the power node as the pack's source](img/overview-pnode.png)

The menu in the light theme:

![The menu in the light theme](img/overview-light.png)

## Keypad, keyboard and the shared controls

Keypads, keyboards, choice lists, tabs and TARGET rows share the same
appearance on every screen. The screen assigns their area or row; the
shared control determines the fonts and internal spacing.

- **Keypad.** A title row of 32px, the entry of 60px, then 4 x 4 keys
  8px apart, 8px from the area's edge, the keys ending 4px above the
  alert band at the latest (below). On SERVO a key is 145 x 88px
  (21.8 x 13.2mm); on SUPPLY 145 x 76px. The title and the range are in the
  10 x 20 face, or in 8 x 16 where the two do not fit side by side. The
  entry is in the 32 x 44 numerals with the unit in 12 x 24; an entry that
  does not fit takes the 24 x 30 numerals with the unit in 10 x 20. The
  digits and the point are in the largest of 20 x 36, 16 x 28, 12 x 24
  and 10 x 20 whose character cell fits a digit key with 6px each side, else in
  8 x 16; 20 x 36 needs a key of 32 x 48px and is the font of every
  keypad the panel opens. DEL, CLR, CANCEL, OK and `+/-` share one font:
  the largest of the same fonts, never larger than the digits', in which
  all of them fit their keys with 6px each side. `CANCEL` needs a key of
  132px for 20 x 36. German `ABBRECHEN` needs 192px for 20 x 36, 156px
  for 16 x 28, 120px for 12 x 24 and 102px for 10 x 20, so the German
  keypads of SERVO, SUPPLY and MOTOR & ESC's OPTIONS draw their words in
  12 x 24.
- **Keyboard.** A title row of 32px, the text field of 52px, then 5 rows
  of keys 6px apart. The title and the count are in 10 x 20, or in 8 x 16
  where the two do not fit side by side. The text is in the 20 x 36 font
  when 23 characters and the caret fit the field, else in 16 x 28. The
  letters, digits and marks are in the largest of 20 x 36, 16 x 28,
  12 x 24 and 10 x 20 whose character cell fits a character key with 4px each side,
  else in 8 x 16; 20 x 36 needs a key of 28 x 44px and is the font of
  every keyboard the panel opens. The word keys (the bottom row, DEL,
  `ABC`, `abc`, `#+=`) share one font: the largest of the same fonts,
  never larger than the characters', in which all of them fit their keys
  with 4px each side, HIDE measured in place of SHOW too, so a press does
  not change it. On WI-FI the keyboard takes the body above the alert
  band, 1008 x 484px, with keys of 93 x 71px (14.0 x 10.7mm) and every
  word in 20 x 36; the German password's in 16 x 28, as `LEERZEICHEN`
  has two keys of 192px. SERVO's name keyboards, keys of 55 x 72px, draw
  their words in 12 x 24; the ESC STICK search keyboard, keys of
  59 x 57px, in 16 x 28. FILES' name keyboard, keys of 93 x 72px, draws
  every word in 20 x 36; the screenshot popup's, keys of 67 x 74px, in
  16 x 28, in German in 12 x 24. Both have a cursor and `<-` and `->`
  ([The name keyboard](#the-name-keyboard)). The text editor's keyboard has no title row, no
  field and no digit row: 4 rows of keys of 93 x 56px, every word in
  20 x 36, `123` one more word key
  ([The text editor](#the-text-editor)).
- **Choice list.** A field or a row 56px tall or taller draws its text in
  the 20 x 36 face, 12px in, with an 11px chevron 28px from the font's
  right edge. A shorter one draws in 16 x 28, 10px in, with a 7px chevron
  22px from the edge. Text that does not fit before the chevron in
  20 x 36 uses 16 x 28: `DSHOT600 BIDIR` in a 292px field. Each field
  and row chooses its font independently, so the rows of one list can differ. OUTPUTS uses
  fields less than 56px tall.
- **Tabs.** A row of tabs 32px tall or taller draws its labels in the
  10 x 20 face when every label fits its tab with 6px each side in the
  language shown; another row draws them in 8 x 16. LOGS' ROOT, USER,
  BENCH and PLANES and the PROG PORT entry's segments on OUTPUTS are in 10 x 20. The
  strips of SERVO and MOTOR & ESC are 40px tall and draw in 10 x 20;
  SUPPLY's is 24px tall and keeps 8 x 16. RECEIVER's and BALANCE's tabs
  are 150 x 48px and draw in 10 x 20.
- **TARGET row.** A row 40px tall or taller draws its label and its value
  in 10 x 20, with 88px for the label, and counts the pins it names in
  10px cells. A shorter row draws in 8 x 16 with 64px for the label and
  counts in 8px cells. SERVO and MOTOR & ESC draw theirs 48px tall.
- **Plot.** A plot keeps 1,024 samples per series, one for each pixel column
  of a plot as wide as the panel: 51.2s at 20 samples a second.

Key grids end 4px above the alert band, at body y 492, on every screen.
A keypad or a keyboard whose area reaches further paints its whole area
and stops its keys there, so an alert covers no key. On SERVO the keypads'
keys are then 145 x 88px and the keyboards' 55 x 72px; on SUPPLY the
keypad's are 145 x 76px; on the ESC STICK search keyboard 59 x 57px; on
MOTOR & ESC's OPTIONS the keypad's are 145 x 89px; on BALANCE and on
MOTOR & ESC > BALANCE the blade count's keypad's are 242 x 72px.

## The footer and the settings list

The screens below end in the same footer: three slots of
328 x 48px at x 10, 348 and 686, body y 444 to 492 (panel y 504 to 552),
4px above the alert band at panel y 556. The slots are SETUP's strip
columns. A screen with the footer keeps its own controls above body
y 436.

| Screen | Middle slot | OPTIONS opens |
| --- | --- | --- |
| MOTOR & ESC | ARM / DISARM | the list of the 8 motor, pack and throttle-output settings |
| SUPPLY | OUTPUT ON / OFF | the list of the supply's limits and the PD mini's wiring |
| ESC STICK, on a profile's page, its run and its result | RUN n / ABORT / OK | the list of the supply and the 12 timing settings |
| IMU | HOLD 2s: CALIBRATE | SETUP's WIRELESS list at the IMU entry |
| SERVO, a function screen | ARM / DISARM, HOLD 2s: ARM + START / the run's stop, or WRITE n VALUES | the list of the function; empty on a screen without one ([Settings](#settings)) |
| UPDATES | empty; CANCEL UPDATE while an update that can be cancelled runs | the list of the reminder, the releases and Single updates |
| LOGS, on the file list | empty | SETUP's SD CARD list |
| FILES, on the panes | empty | SETUP's SD CARD list |
| RECEIVER | the state of the pass-through; ARM / DISARM while it is on | nothing: the slot holds PASS-THROUGH ON / OFF |
| BALANCE | empty | nothing: the slot is empty |

A list opened from SETUP's SENSORS or SD CARD is SETUP's own; its home
tag returns to the screen that opened it. WI-FI and OUTPUTS have no
footer.

| Slot | What it holds |
| --- | --- |
| left | the screen's name in 12 x 24 and, under it in 10 x 20, what it drives: `GPIO 0 DSHOT300`, `PD MINI TX GPIO 19 RX GPIO 18`, `SIMULATED`; in the warning colour while it drives nothing, `NO MOTOR PIN` |
| middle | the screen's one 2s hold, on every screen: ARM / DISARM, OUTPUT ON / OFF ([Hold buttons](#hold-buttons)) |
| right | OPTIONS (German `OPTIONEN`), a neutral button with SETUP's sliders icon |

OPTIONS opens the screen's settings list over the whole body. The SETUP
tile on the menu holds the bench-wide settings; OPTIONS holds this screen's
own. It opens only while the screen drives nothing. MOTOR & ESC needs a SAFE bench with
ARM not held; SUPPLY needs the output off and no ON on its way; ESC STICK
needs a SAFE bench and no run; UPDATES needs no check, no download and no
update running. Otherwise the button is grey and a tap puts
`OPTIONS open on a SAFE bench only. Switch to SAFE first.`,
`OPTIONS open with the output off only. Switch it off first.` or
`OPTIONS open with no check, download or update running.` in the alert band. An output that goes live under an open list closes it.

The list is SETUP's category list ([Keys and the list](#keys-and-the-list)):

- Rows of 64px at a 70px pitch; a heading of 34px at a 40px pitch, its
  name in the accent colour, a line beside it where the screen gives one.
- `-` and `+` keys of 56 x 48px at x 704 and 926; `<` and `>` on a switch
  and a choice. A key steps at its release. Held, it repeats after 0.45s
  at 8 steps a second, and at 30 a second 1.8s later.
- A tap on a number's value opens the keypad over the body,
  1004 x 482px. OK takes a value inside the range; the screen can narrow
  the range, round the value or refuse it with a reason.
- A drag of more than 8px scrolls and steps nothing. The scroll bar is
  12px wide at x 1002.
- A row the screen locks draws no keys and names the lock in its help
  line in the warning colour. A press on it names the lock in the alert
  band.

The list's strip takes the footer's place: `[name] [RESET name] [SAVE]`.
The left slot keeps the screen's name and what it drives, so the active
output stays in view. RESET name sets the list's own settings to their
defaults and no other. SAVE asks for a write of the whole store, as on
SETUP; the list itself writes nothing.

| SAVE reads | Colour | State |
| --- | --- | --- |
| `SAVED` | neutral, no press | nothing is unwritten |
| `SAVE` | cyan | a change is unwritten, or FAULT 40 (`STORE_OFF`) shows; a tap asks for the write |
| `WHEN IDLE` | amber | a write is asked and waits for a SAFE bench |
| `NOT SAVED` | red label on neutral | the last write was refused |

The home tag closes the keypad first, then a choice list, then the list.
With a change unwritten and no write asked, it shows the leave warning
first ([Leaving with values unsaved](#leaving-with-values-unsaved)):
STAY, DISCARD and SAVE. DISCARD takes no press while ARMED. A tap on the
home tag with the warning shown closes the warning.

## Splash

![The splash](img/splash.png)

The splash fills the panel without a status band. The `rcbench` name uses
the 20 x 36px font at twice its normal size, centered at the top on an 88px
high accent tag. The tagline below uses the 12 x 24px font. Starting at
y 200, each startup step has a 40px row with its name, status (`OK`, `--`,
`!!`, or `..` while running) and detail, all in 12 x 24px. The detail
starts at x 432 and is clipped after 47 characters, 24px from the right edge.

Each subsystem reports its startup result: board, display, touch, SD card,
settings, link and IOmcu. The board line shows the panel's firmware version.
The IOmcu line shows its reported protocol and firmware versions, allowing
the operator to distinguish builds that use the same protocol.

A missing card or an unusable NVS (non-volatile storage) is a warning. The
SD card line reads `no card`, `not FAT32/exFAT` (FAT: file allocation table) or
`unreadable`
([The SD card's format](#the-sd-cards-format)). A
touch controller that does not answer, or an IOmcu with a different
protocol major version, is a failure and the bench does not switch to ARMED.

After every startup step has reported its result, the splash waits 1.6s
before opening the menu. Tap to skip the wait.

## Motor & ESC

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
([The footer and the settings list](#the-footer-and-the-settings-list)).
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
LIVE ([the knob](#panel-the-rotary-knob)). It has no effect on PROGRAM or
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

Tap TARGET to open [OUTPUTS](#outputs). It opens the protocol assigned to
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
(board 4). Bind them on [OUTPUTS](#outputs), board `SERVO NODE`, as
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
50ms a colour ([The flash](#the-flash)). While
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
  acknowledged. The IOmcu drives it without Ramp limit. A throttle the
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
[WIRELESS: the power node](#wireless-the-power-node)) or from the servo node
(INA228 source SERVO NODE) and for rows that carry a servo node window
([Servo node columns](#servo-node-columns-in-a-run-file)), and `model` for rows
produced by the panel's model (the SIMULATED mark). Supply files use the
same final column, without `node`. Files without it end at `ch3 voltage` or `energy`;
LOGS and the tools read both forms. `source` is text and is never plotted.
After it, `event` says what happened to the run at a row
([Events](#events-in-a-run-file)), and `info` holds the run's description
on the first row: DUT name on a SERVO file, the run note, the date and the
firmware ([Logs](#logs)).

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
  has 55 columns and a header of at most 983 bytes. LOGS reads up to 64
  columns. Firmware 0.24.0 reads 32 at most and refuses a file with the
  node columns of 2 or more ports: 33 columns and more.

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
  ([SENSORS](#sensors-the-ina3221-parts)).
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
  (more than 5% from the run's first report) or, under a trial,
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
| the trial at 0° (step 3) | `3 STOP, TAPE 0.50g ON BLADE 1, SAME THROTTLE, PRESS TRIAL 0°`; EDF: `... ON THE HUB AT BLADE 1 ...`; 3 RUNS: `3 STOP, STRIP ON EITHER BLADE (= A), SAME THROTTLE, PRESS STRIP ON A` | TRIAL 0° |
| the trials at 120° and 240° (steps 4 and 5) | `4 STOP, MASS TO 120° FROM BLADE 1, SAME THROTTLE, PRESS TRIAL 120°`; EDF: `4 STOP, HUB MASS TO 120° ...`; 3 RUNS: `4 STOP, SAME STRIP TO BLADE B, SAME THROTTLE, PRESS STRIP ON B` | that trial |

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

The footer's OPTIONS opens the 8 motor, pack and throttle-output settings
(`SET_CAT_ESC`) as a settings list, in schema order under three headings
([The footer and the settings list](#the-footer-and-the-settings-list)):

| Heading | Settings |
| --- | --- |
| PACK | Cells, Capacity, Internal R |
| MOTOR | Motor poles, Rated kV |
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
([Keeping the values](#keeping-the-values)). Unsaved SETUP changes are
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
| footer | y 444 to 492, 4px above the alert band ([The footer and the settings list](#the-footer-and-the-settings-list)): `[ESC STICK] [RUN n / ABORT / OK] [OPTIONS]` on a profile's page, its run and its result |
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
([The footer and the settings list](#the-footer-and-the-settings-list)):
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
on LIVE, SWEEP, RUDDER and RUDDER AUTO ([the knob](#panel-the-rotary-knob)).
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
([SENSORS](#sensors-the-ina3221-parts)). Before IOmcu protocol 4.25, it is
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
([the current monitors](#sensors-the-current-monitors)). The INA3221 takes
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
until the next run. It shows PASS, FAIL or ABORTED with a reason, the
longest travel time, highest holding current and files saved in `USER/LOGS`:
`ATESTnnn.CSV`, followed by `+ .TXT` once the complete report reaches the
card. With User logs OFF under [Setup](#setup) > SD CARD, it shows
`USER LOGS OFF` and writes no files. GRAPH at the file's line in the box
opens `ATESTnnn.CSV` in LOGS' graph
([GRAPH on the result cards](#graph-on-the-result-cards)).

![A result](img/servo-result.png)

A run that read the INA3221's windows names it there, as the line over the
plot does:

![A result on the INA3221](img/servo-result-ina.png)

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
are J1-1 GPIO 0, J1-2 GPIO 13, J1-3 GPIO 14 and J1-4 GPIO 15,
J1 positions 1 to 4 on V2; on V1 GPIO 15, 0, 13 and 14
([Carrier: V1 or V2](Carrier.md#v1-or-v2)). The list draws J1 and J2 right of its entries
([The ports beside a pin](#the-ports-beside-a-pin)). The
choice sets SERVO TESTER and requests SERVO PWM for that port and NONE
for the other three. The tester waits for readback confirmation.

While the programmer holds a port, the home tag opens LEAVE
PROGRAMMING. During transitions into or out of programming it does nothing.
Leaving SERVO preserves the held port, and the band's arm chip names it on
every screen: `SAFE PROG 2` in amber. A held session that is not shown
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
SETUP's list form ([the footer and the settings list](#the-footer-and-the-settings-list)): 48px rows, `-`
and `+` keys where a value steps, a `>` where a tap opens a choice, the
strip with the screen's name, RESET and SAVE. A change is marked unsaved
until SAVE.

| Screen | OPTIONS opens |
| --- | --- |
| the hub | the servo profile: OUTPUT with TYPE, FRAME RATE, PULSE MIN, PULSE CENTER, PULSE MAX, TRIM, TRAVEL, REVERSE and HV SERVO; DUT with NAME, Run note and REPORT; SERVO LABEL with ID PREFIX, SERVO ID, NEW ID and PRINT ([Servo](Servo.md#servo-label-rows)) |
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

The automatic test's list has 26 rows under seven headings. Each heading's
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
alone ([the output encoder](#sensors-the-output-encoder)). It adds the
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
([The ports beside a pin](#the-ports-beside-a-pin)). Off the carrier, with the binding read and no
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

`J1-1` is position 1 of the connector the board prints as J1. Port n is J1
position n on both versions; the GPIO behind it follows the version chosen on
LAYOUT ([Carrier: V1 or V2](Carrier.md#v1-or-v2)). A line of text takes the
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

PORT n in a "watches" row of SENSORS is J1-n on the carrier; OUT n there and on MAPPING is
the n-th bound output, not J2-n.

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
on the first idle frame ([Keeping the values](#keeping-the-values)).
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
([The footer and the settings list](#the-footer-and-the-settings-list)).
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

### Supply settings

The footer's OPTIONS opens one settings list
([The footer and the settings list](#the-footer-and-the-settings-list)):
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
every 50ms, while Auto logs on [Setup](#setup) > SD CARD is ON:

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
RECEIVER. ARM waits until a read of RX_PASS shows that every MAP entry on the IOmcu is the one the panel wants (ON waits for the same before it enables); while one differs, for instance after the IOmcu refused a map frame whole because of one invalid entry in it, a press on ARM is refused with the first differing output named (`No ARM: the IOmcu has another channel for GPIO 7. Switch PASS-THROUGH OFF and ON.`), and the control task checks the same where the ARM is applied. An OUTPUTS change, and a binding the IOmcu reports (a replacement board, a restore), that leaves an output without a servo's PWM takes its entry out of the map, saves that and says so in the band (`OUT03 is no servo PWM any more, so it left the receiver map. Map it again if needed.`). The arming policy records who asked the arm in force (MOTOR, SERVO, RECEIVER); RECEIVER reads DISARM, ARMED and the end of its own arm only from an arm it owns, and a DISARM from RECEIVER ends no arm another screen asked. Every end of RECEIVER's own (OFF, leaving, a lost touch, the 3s wait, a stop) raises one number over every ARM it has posted so far. The number only grows and is no queue entry. An ARM at or below it is refused wherever it waits, and an arm in force at or below it is disarmed and withholds the heartbeat at once, as every DISARM does, so an exchange that blocks does not keep the outputs driven. An arm cancelled before it landed refuses its stamp, which ends the ownership. A DISARM from RECEIVER lets go of the standard outputs through the disarm alone: it asks no release of the SERVO target, so a programming port selected there gets no center, range or rate write. An ARM command keeps its stamp past the 3s wait until the bench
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
348 x 48px, 2 to a row and in the order of the bank channels, on every board:
`GPIO 0 <- CH1`, on the rbmod carrier `J2-1 <- CH1` ([Port names](#port-names)), with `REV` behind it for a reversed one, `GPIO 13 <- NONE`
for an output the bench drives. The faces come from the binding the panel read
from the IOmcu, whichever view OUTPUTS has. A tap on a face opens the list
`GPIO 1 FROM THE RECEIVER`, the one the [OUTPUTS](#outputs) grid opens on a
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
(below). The cards end at body y 436 on the footer, which names the screen and holds the pass-through's state or ARM / DISARM and the PASS-THROUGH switch, and no OPTIONS ([The footer and the settings list](#the-footer-and-the-settings-list)).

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
([PANEL: Time zone and the clock](#panel-time-zone-and-the-clock)). Size
uses 100px at the row's end; file type and run duration are not listed.

The row of buttons, body y 388 to 436, ends on the screen's footer.
RESCAN (140 x 48px) and WI-FI (100 x 48px) are on the left; DELETE and
OPEN (140 x 48px) are on the right. WI-FI opens [Wi-Fi](#wi-fi) from any
list state and its home tag returns here. WI-FI is absent during the
DELETE dialog and file views. File messages occupy up to two 37-character
lines between WI-FI and DELETE.

The footer under the file list reads `[LOGS] [ ] [OPTIONS]`
([The footer and the settings list](#the-footer-and-the-settings-list)).
LOGS has no hold in the middle slot. OPTIONS opens the SD CARD list of
[Setup](#setup), with the log switches and folders; its home tag returns
here. The import view, the plot, the report and the DELETE dialog keep
the full body and show no footer.

The import view shows DETECTED (400px wide) beside the column list (600px,
7 rows at a pitch of 48px), with four buttons of 246 x 52px under them.
The plot is 992 x 316px under four series chips of 240 x 44px; under it
run the time labels with the cursors' line right-aligned, then BACK
(140 x 52px), `<`, `>`, `-`, `+`, FIT and A|B (96 x 52px, 8px apart) and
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
- A series has the colour of its quantity ([Button colours](#button-colours)),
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
  cursor stays on a row the plot draws. A chip tap focuses, hides and brings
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

![A MOTOR run zoomed by +, cursor B 30 rows before A](img/logs-plot-cursors.png)
![Two cursors on a LIMIT RUN](img/logs-limit-cursors.png)

The plot's keys and its two cursors (`shared/ui/logs/log_graph_events.c`,
`shared/ui/logs/log_cursors.c`, `shared/logfile/log_span.c`) work on every
plot: a run over its time, a file plotted by row number and an XY graph.

| Key | Does | Held |
| --- | --- | --- |
| `<`, `>` | the cursor a row back or on; on an XY graph to the next row drawn | repeats |
| `-` | twice the window around the cursor, up to the whole run | repeats |
| `+` | half the window around the cursor, down to 8 rows | repeats |
| FIT | the whole run | no repeat |
| A\|B | the first tap sets cursor B on the cursor's row and moves B from then on; each further tap moves the other cursor | no repeat |

- A tap acts on its release; a press that slides more than 8px acts on
  nothing. A held key repeats at the bench's key rate: the first repeat
  0.45s after the press, then 8 a second, 30 a second from 2.25s. A key
  that repeated adds nothing on its release.
- `-` and `+` keep the cursor's row, or on a time graph its time, at the
  same place on the plot. A cursor off the plot keeps the window's middle
  in place. A time graph zooms in time and holds at least 8 rows; a file
  plotted by row number zooms in rows. `-` and FIT are grey while the
  whole run shows, `+` at 8 rows, all three on an XY graph.
- A turn of the knob or the Dial moves the cursor A|B gives them: a row a
  Dial detent, a row each 256 of the knob's 16,384 steps a turn (64 rows
  a turn), the rest kept for the next turn. The cursor moves all the
  turn's rows first; the window then follows once. A turn moves nothing while
  MORE's list is open or off the plot. LOGS drives no output.
- With two cursors the line under the plot names both and their
  distance, B less A: `A 15.950s  |  B 14.450s  |  B-A -1.500s` on a run with
  a time column, `A 1040us  |  B 1280us  |  B-A 240us` on an XY graph,
  `A row 100  |  B row 98  |  B-A -2 rows` on a file without one. The x
  labels that would touch the line are left out. The cursor at
  rest is a dashed line, the cursor moved a solid one. Both cursors' lines take the text colour, which no event line
  takes, and lie over the event lines: a cursor on an `END` row stays
  seen; a tag A and a tag B stand at the traces' foot, the cursor moved
  in the accent colour, and a 3px bar under A or B on the A|B key repeats
  it.
- Each chip shows its series' mean beside its name and its minimum and
  maximum under it (`MEAN 8.4A`, `MIN 8.4A  MAX 8.4A`), over the rows
  from A to B, both included, in the decimals of its value. A cell
  without a number is left out; an XY graph takes the rows it draws only.
  The figures come from the loaded rows, so a zoomed window and the whole
  run give the same figures for one pair of cursors. A new file, or
  RUDDER AUTO's other tab, starts with one cursor.
- The cells that do not read as numbers (`3 CELLS UNREADABLE`) stand
  right-aligned on the summary line in the warning colour.
- While TABLE shows, `-`, `+`, FIT and A|B are grey; `<`, `>`, a Dial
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
- A comparison has one cursor and the whole x range: `-`, `+`, FIT and A|B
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
folder and User log folder under [Setup](#setup) > SD CARD:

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
dut=MG90S&note=greased&date=2026-11-24T10:31&fw=0.24.1-rc8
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

Two switches on [Setup](#setup) > SD CARD decide what is written. Auto logs
OFF writes nothing to `BENCH/LOGS`; switched off during a run, it ends that
run's file. User logs OFF writes nothing to `USER/LOGS`; a test keeps the
state it started with. Both are ON by default. The fault log,
`BENCH/RCBENCH.LOG`, is written whatever the switches say.

Changing a folder under [Setup](#setup) > SD CARD affects the next file.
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
but unmountable card gives `The card is not FAT32 or exFAT: test not recorded. Format it on a computer.`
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
mount instead shows `Card is not FAT32 or exFAT. Format it on a computer.`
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
([PANEL: Time zone and the clock](#panel-time-zone-and-the-clock)). Files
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
| `The card is not FAT32 or exFAT: run not recorded. Format it on a computer.` | the card in the slot holds no FAT volume, so nothing is mounted ([The SD card's format](#the-sd-cards-format)) |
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
does not mount. The panel never formats a card.

To format a card for the bench, use the SD Association's SD Memory Card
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

| Slot | [Splash](#splash), SD card line | LOGS | Run on the band |
|---|---|---|---|
| empty | `no card` | `No card. Insert one and tap RESCAN.` | `No card: this run is not recorded. Insert one, then arm again.` |
| a card with no FAT or exFAT volume: NTFS, GPT or not formatted | `not FAT32/exFAT` | `Card is not FAT32 or exFAT. Format it on a computer.` | `The card is not FAT32 or exFAT: run not recorded. Format it on a computer.` |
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
is 2GiB and `4kB` is 4KiB (4,096 bytes). [WI-FI](#wi-fi) lists and downloads files of any size the card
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
minimum, maximum and mean in view. It reads up to 1,000,000 rows of up to
64 columns. A LIMIT RUN and a RUDDER AUTO file are drawn over their pulse
(RUDDER AUTO's STEPS over the step) with the panel's traces and markers,
and a SERVO run can be drawn against its pulse (X AXIS). Up to 4 files of
one kind compare as on the panel: a colour, a line pattern and a number a
file, a legend chip a file that switches it off and on, one scale a lane
over all files and the matched range under the x axis. TABLE holds the
figures of LIMIT RUN, AUTOMATIC TEST and SERVO files, computed by the
panel's definitions and held to the host suite's figures by the viewer's
tests: each file's value and its difference to file 1. SAVE PNG writes the
graph as a PNG file 1280px wide ([viewer/README.md](../viewer/README.md)).
OPEN FOLDER shows a plane's [batch](Planes.md#9-read-the-summary) from the
card, and its runs from there.

## Files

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
([The footer and the settings list](#the-footer-and-the-settings-list)).
OPTIONS opens the SD CARD list of [Setup](#setup); its home tag returns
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
[file API](#the-file-api). Before opening `.NEW`, the same save job
rereads the file on the card and calculates its checksum. Saving 1MiB
therefore first reads 1MiB; that read's duration is not measured. In the
step that removes the old file, the job compares the file's size with the
bytes it summed: a file that grew meanwhile, such as `BALANCE.CSV` with a
row the balance node's solve appended, is a changed file, stays as it is
and `.NEW` is removed.

If the file has changed or been removed, for example by the Wi-Fi editor
or an upload ([Browser writes](#browser-writes)), SAVE refuses to write.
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
([PANEL: Time zone and the clock](#panel-time-zone-and-the-clock)).

![NEW's choice](img/files-new.png)

NEW opens a two-row choice above the button: FOLDER and TEXT FILE, each
56px tall. Press outside the list to close it.

### The name keyboard

![The keyboard for a new text file](img/files-name.png)

RENAME and NEW use the [Wi-Fi](#wi-fi) keyboard across the body,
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

## Wi-Fi

![WI-FI, no home network kept](img/wifi.png)

WI-FI provides browser access to the card and panel updates. It lets you
download any file, change files as [Browser writes](#browser-writes)
allows, and upload a panel firmware image. It opens from its tile on
[SETUP](#setup), from the WI-FI button of [LOGS](#logs) and from the button of
[UPDATES](#updates). The home tag returns to the screen that opened WI-FI. CLOSE on PANEL
UPDATE does the same after a failed installation of an uploaded image. With the network list or a keyboard open, the home tag goes back one
level, as CANCEL does: from the keyboard to the list, discarding the typed
text, and from the list to the buttons. Over the question about an uploaded image the home tag
is CANCEL: the image is dropped, a list or keyboard under the question
closes with it, and the screen stays. A second tap while the image is still
there leaves the screen. The radio runs only while this screen is open, or during the release
check and download in
[Updates](#updates). It is off at every start of the panel, and it goes off
when the screen is left, before an install writes the flash, and after 10min
without a request. Leaving the screen also ends any browser connection or upload in progress.
Opening the screen alone does not start the radio.

Every view of WI-FI ends 4px above the alert band, at body y 492, so an
alert covers no control. Rows, buttons and keys are 48px or taller.

| View | Layout |
| --- | --- |
| Radio off | from body y 16, seven buttons of 460 x 60px (69.0 x 9.0mm), 8px apart, on the left; on the right a card of 524px with lines of 49 characters in 10 x 20, 24px apart |
| Radio on | from body y 16, rows of 56px: the label in 10 x 20 in 240px, the value in 20 x 36 in 740px, where a network name of 32 characters takes 640px; the lines under the rows in 12 x 24, 28px apart; WI-FI OFF 460 x 60px from body y 424, and with Browser writes HOLD the writes' button the same size beside it from body x 548 |
| Network list | two columns of eight rows of 492 x 48px, 52px apart: the name in 12 x 24 (32 characters are 384px), the signal in 10 x 20; SCAN AGAIN, HIDDEN NETWORK and CANCEL 328 x 56px each |
| Question about an image | a card of 1008 x 484px: the title and the versions in 20 x 36, the sentences in 12 x 24, wrapped at 80 characters; CANCEL and HOLD 2s TO INSTALL 460 x 72px |
| Keyboard | 1008 x 484px, keys of 93 x 71px ([Keyboard](#keypad-keyboard-and-the-shared-controls)) |

The radio starts only with the bench SAFE, the supply output and PROG 5V off,
no log run open and no update of the IOmcu or the C6 radio under way.
Otherwise its start buttons are grey, and the card names the unmet
condition:

![The radio may not start](img/wifi-blocked.png)

It goes off by itself on a switch to ARMED, on STOP, on the supply output or
PROG 5V coming on, on a log run opening, at the start of an update of the
IOmcu or the C6 radio, after 10min without a request and after 16
wrong access codes. The card then gives the reason in one line:
`Wi-Fi switched off: bench ARMED.`, `Wi-Fi switched off: STOP.`,
`Wi-Fi switched off: a supply came on.`, `Wi-Fi switched off: a recording session started.`,
`Wi-Fi switched off after 10min without a request.`,
`Wi-Fi is off after 16 wrong access codes. Switch it on again.`,
`Wi-Fi switched off: the IOmcu or C6 radio update.`,
`Wi-Fi could not start. Try again, or restart the panel.` or
`Wi-Fi could not start, too little memory is free. Restart the panel.` A STOP
or a switch to ARMED also drops an uploaded image that waits on the panel.
While the radio is up, the link to the IOmcu and the heartbeat run as
on every other screen.

If Wi-Fi initialization fails at startup because there is no memory for
its lock or buffers, every button is grey and the card says `Wi-Fi did not start with the panel. Restart the panel. If it stays so, report it.` The rest of the panel continues to run without Wi-Fi.

### ACCESS POINT

ACCESS POINT starts the panel's own network. The screen shows what a phone
or a computer needs:

![The access point is up](img/wifi-ap.png)

| | |
| --- | --- |
| Band and channel | 2.4GHz, channel 6 (`WIFI_ACCESS_AP_CHANNEL`) |
| Security | WPA2 (Wi-Fi Protected Access 2) personal |
| Network name | `rcbench-` and 4 hex digits of the panel's MAC (media access control) address, `rcbench-3F7A` |
| Password | RANDOM: 8 characters, made new at every start, from `abcdefghjkmnpqrstuvwxyz23456789` (no 0, 1, i, l or o). Kept: the 8 to 63 characters of [HOTSPOT PASSWORD](#hotspot-password-and-access-code) |
| Clients | 1 at a time |
| IP address | `http://192.168.4.1/` |
| Range | not measured |

1. LOGS → WI-FI → ACCESS POINT.
2. On the phone or the computer, join the network the screen names, with
   the password it shows.
3. Open `http://192.168.4.1/` and enter the access code the screen shows.

### HOTSPOT PASSWORD and ACCESS CODE

![HOTSPOT PASSWORD kept, ACCESS CODE random](img/wifi-kept-buttons.png)
![The view of a value that is random](img/wifi-kept-pass.png)
![The view of a kept value](img/wifi-kept-pass-set.png)
![The access code's view](img/wifi-kept-code.png)

HOTSPOT PASSWORD sets the password for the network started by ACCESS
POINT. ACCESS CODE sets the code requested by the browser page. Each is RANDOM, the
default, or a value the operator typed, kept across restarts. The two buttons
stand on the radio-off view and read `HOTSPOT PASSWORD: RANDOM` or
`HOTSPOT PASSWORD: KEPT`, `ACCESS CODE: RANDOM` or `ACCESS CODE: KEPT`. They accept taps in every bench state because these controls do not
operate the radio.

| Part | Figure |
| --- | --- |
| Value | 8 to 63 characters, 0x20 to 0x7E: letters, digits, space and marks. WPA2 personal's passphrase takes the same range |
| TYPE A VALUE | the Wi-Fi keyboard: its three layers type only that range, and it takes no 64th character |
| 7 characters or fewer | OK is refused, with `Enter at least 8 characters.` in the keyboard's title row |
| BACK TO RANDOM | one tap, no typing, grey while the value is RANDOM |
| When it takes effect | at the next start of the radio. The screen says so: `A change takes effect the next time Wi-Fi starts.` |
| Shown | on its own view, and with the radio up on the rows, in plain form as a random password is. The keyboard masks it until SHOW |
| Rows with a long value | 20 x 36 for up to 37 characters, 10 x 20 for up to 63. The view uses 20 x 36 for up to 48 characters, 12 x 24 for up to 63 |
| Kept in | NVS, namespace `wifi`, keys `ap_pass` and `web_code`. A missing key means RANDOM. Settings written by a build without these keys retain their network and switch state. An invalid stored value also loads as RANDOM |
| FORGET HOME NETWORK | keeps both values |
| Recovery | each view shows its value on the panel, and BACK TO RANDOM needs no browser, in every bench state |

A change takes effect at the next start because the controls exist only with
the radio off. No session is open then, so a session opened with the old code
cannot outlast the change: the next start compares every cookie and every
entry with the new code alone.

A saved value is never written to a log, the console or a file, or returned
in a response from the page or file API. `tools/check_wifi_secrets.py` fails
the CI run on a log call that names one and on a use outside the sources that
hold one. The settings backup leaves these values out ([The settings backup](#sd-card-the-settings-backup)). The screenshot refusal above
covers the one way a picture of a value could reach the card.

### Home network

The panel can instead join an existing network: WPA2 or WPA3
(Wi-Fi Protected Access 3) personal. Enterprise networks and open networks
are not offered.

CHOOSE HOME NETWORK scans for 10s at most, then lists up to 16 networks,
strongest first, with their signal in dBm. Hidden, open and enterprise networks are omitted from the list.

![Scanning](img/wifi-scanning.png)
![The networks found](img/wifi-scan.png)

A tap on a network opens the keyboard for its password. HIDDEN NETWORK
opens it for the name of a network that does not announce itself, and then
for the password. SCAN AGAIN scans again; CANCEL goes back.

`No WPA2 or WPA3 network found. Move closer, then tap SCAN AGAIN.` means that the scan completed without
finding a network eligible for the list. A failed scan is retried, up to 3 scans (`WA_SCAN_TRIES`) within the same 10s. A scan that fails each time,
that the radio refuses or that does not end within the 10s leaves
`Wi-Fi could not start. Try again, or restart the panel.` in the list's place; a STOP, a switch to ARMED, the
supply output coming on or a log run opening leaves its own line there.
SCAN AGAIN tries again. CHOOSE HOME NETWORK is on the buttons only: with the
access point up or the panel joined, the screen offers WI-FI OFF first.

![The network's name](img/wifi-key-ssid.png)
![Lower case](img/wifi-key-lower.png)
![ABC: upper case](img/wifi-key-upper.png)
![#+=: marks](img/wifi-key-marks.png)

The keyboard has three layers of the same grid: lower case, `ABC` for upper
case, `#+=` for the 32 printable marks of ASCII (American Standard Code for
Information Interchange). Each of the 95 printable ASCII characters is on
one layer once; SPACE is the wide key. The keyboard covers the body above
the alert band, 1008 x 484px, with keys of 93 x 71px
([Keypad, keyboard and the shared controls](#keypad-keyboard-and-the-shared-controls)).
A name takes 1 to 32 bytes; OK on an empty name keeps the keyboard open
and says `Enter a network name.` A
password takes 8 to 63 characters, the WPA2 and WPA3 personal range: the
64th is refused, and OK under 8 says so.

![The password, hidden](img/wifi-key-pass.png)
![SHOW](img/wifi-key-shown.png)
![Fewer than 8 characters](img/wifi-key-short.png)

The password appears as `*` until you tap SHOW; HIDE masks it again. OK
saves the network name and password in NVS (non-volatile storage), then
the screen offers JOIN HOME NETWORK.

![A home network is saved](img/wifi-home.png)

![Joining](img/wifi-joining.png)
![Joined](img/wifi-joined.png)

After connection, the screen shows the network, the panel's address and
its name,
`http://rcbench-3F7A.local/`, with the same 4 hex digits as the access
point's name. The name answers through mDNS (multicast domain name system)
on computers that resolve `.local` names; which phones do is not measured.
The address works on every one. A name responder that fails to start (no
task, no socket, no multicast group) is tried again 3 times, 5s apart
(`WA_MDNS_RETRIES`, `WA_MDNS_RETRY_MS`); after that the name stays silent
until the next join, and the address still works.

If the connection fails, the screen shows the reason and offers ACCESS
POINT, which works without the home network:

| Line on the card | Condition |
| --- | --- |
| `Not connected: the password is wrong. Type it again.` | 3 auth-class drops in a row within 20s (`WA_AUTH_TRIES`): the key refused, a MIC (message integrity code) failure, or the key handshake out of time; or no association within 20s (`WA_JOIN_MS`) with an auth-class drop as the last drop |
| `Not connected: the network was not found. Move closer to the router.` | no association within 20s (`WA_JOIN_MS`), and the last drop of another kind, or none |
| `Not connected: the router gave no address in 15s. Restart the router.` | associated, and no address from DHCP (dynamic host configuration protocol) within 15s (`WA_ADDRESS_MS`) |
| `The home network was lost. Move closer to the router, connect again.` | joined, then the network dropped the panel |

A disconnect during connection setup triggers another attempt. One
auth-class disconnect does not end the attempt: ESP-IDF reports a wrong password and a key handshake answered late
with the same reasons, 15 and 204, and a correct password is answered late
when the panel or the router is busy. Any other drop sets the count back
to 0. Each drop goes to the serial log as one line with its reason number
(ESP-IDF's `wifi_err_reason_t`).

FORGET HOME NETWORK erases the name and the password from NVS and sets the
access code back to on. It keeps HOTSPOT PASSWORD and ACCESS CODE: its name says
network, and its button is grey with no network kept, so it could not be the
way back for them. Use BACK TO RANDOM for those values ([HOTSPOT PASSWORD and ACCESS
CODE](#hotspot-password-and-access-code)).

Changes to saved settings (a network, FORGET, or the access code switch)
take effect immediately. They reach NVS on the next frame that permits a
flash write. A
write that fails is tried again 3 times, 10s apart (`WA_PENDING_RETRIES`,
`WA_PENDING_RETRY_MS`), and the card says `Not saved: the panel's memory did not take it. Try again. The next change saves this one too.` until one succeeds. The change remains in effect until the panel restarts. It survives a
restart only if the write succeeds.

Current limitations:

- NVS is not encrypted. The home network's password, a kept HOTSPOT PASSWORD
  and a kept ACCESS CODE are kept in plain form in the panel's flash, where anyone
  who reads the flash over USB (Universal Serial Bus) reads them.
- The page is plain HTTP (hypertext transfer protocol). On a home network
  the access code and every file cross the network unencrypted. The screen
  says so while joined.
- An uploaded image without a valid release signature installs too. The
  question names the missing or wrong signature
  ([The release signature](#the-release-signature)); any image built as
  `rcbench-panel` for the ESP32-P4 installs after the 2s hold, and on a
  home network a device between the browser and the panel can replace the
  image on its way. The IOmcu image a
  panel image carries comes with it and is offered to the IOmcu at the
  next link-up.
- A device that reads the traffic on a home network can send a write of
  its own while writes are allowed: the access code and the headers cross
  in plain form.
- The browser's editor saves a file with mixed line ends with LF ends;
  FILES' editor on the panel keeps them.
- Outside release checks and downloads, the panel joins only while this
  screen is open. It does not stay joined whenever the bench is SAFE.
- The page is slow to arrive. On a home network the page, 18.9kB with its
  card listing, took 4.54s, about 4.2kB/s, against a download's
  688-757kB/s. The cause is not measured. The page with the file manager
  is 67,601 bytes in English on an empty card and has no card listing;
  its time is not measured.

### The access code

The page asks for a code before it lists a file or takes an upload. The screen
shows it. The browser keeps it for the session. 16 wrong codes switch the radio
off, for a kept code as well.

| A wrong code | Counts toward the 16 |
| --- | --- |
| In the entry (`POST /code`) | every time, also the same value again |
| In the cookie, a value new to this session | once |
| In the cookie, one of the last 4 values | no. The request gets the form or the 403 and nothing else changes |

Repeated requests from a tab with an old cookie therefore cannot switch
the radio off: 100 requests with one old cookie count 1.
A repeat tells a guesser nothing new, and 16 different values still switch the
radio off. The memory holds 4 hashes of 8 bytes, SHA-256 keyed with 16 random
bytes (`WA_STALE_KEPT`, `WA_STALE_KEY`), never a value. A guess cannot be chosen
to meet a hash, as the key is made new at every start of the radio. That start
empties the memory and the count. A correct code in the cookie or the entry is
compared over the whole field in constant time, whatever the memory holds.

Current limitation: more than 4 different old cookies at once, for example
from 5 browsers, evict each other from memory. Each counts again when it
returns after eviction.

With ACCESS CODE at RANDOM, the default, the code has 8 characters and is made new
at every start of the radio, so a code from an earlier session opens nothing.

A saved ACCESS CODE has 8 to 63 characters and stays valid until changed: a browser that kept it, and anyone who saw it,
opens the page at any later session. A change ends it at the next start of the
radio. On a home network it crosses the network unencrypted over plain HTTP at
every request, in the cookie, as a random code does, and a value intercepted there stays valid until changed. A random code expires
with the session. 16 wrong
codes end one radio session; the count starts again at the next.

The cookie carries the code percent-encoded (`wa_code_cookie()`): 189 bytes at
most, where a code of 63 characters needs every one encoded.

The ACCESS CODE switch controls whether a code is required through either
network connection. It is on by default, after
FORGET HOME NETWORK and on a panel with nothing kept. The switch is kept in
NVS. Off, the page lists, sends files and takes an upload without a code,
and the screen says `Access code off. Any device on the network can open the page.` An upload still installs only after the 2s hold on the
panel.

Every request is checked before the access code, with the code on and
off (`shared/webaccess/include/wa_guard.h`):

| Check | Refused with |
| --- | --- |
| The `Host` header names the panel: `rcbench-3F7A.local`, `rcbench-3F7A` or the address the browser connected to (`192.168.4.1` as an access point), in any letter case, with no port or port 80. An IPv6 address is refused. | 421 Misdirected Request |
| A page, file, ZIP or file API request carries no body. | 400 Bad Request |
| A code entry has at most 200 bytes of body, a file API PUT at most 1,048,576 and a file API form at most 1,024. | 413 Content Too Large |
| A code entry, an upload and every write of the file API carry an `Origin` header of `http://` and a name above; without an `Origin`, a `Referer` that starts so. Neither header, `Origin: null` and any other site are refused. | 403 Forbidden |
| An upload and every write of the file API carry the header `X-Rcbench-Upload: 1`, which the page's own script sends. | 403 Forbidden |

So another web page open in the same browser cannot reach the card under
a DNS (domain name system) name of its own, cannot send codes that count
toward the 16, and cannot send an image or change the card. A browser sends a custom header in a cross-origin request only after
permission from the receiving site. The panel does not grant that
permission. A refused request is answered
before its body is read, and the connection closes with the answer. What
the client still sends is read and dropped, until the body has ended, the
client closes, 2s pass without a byte or 10s have passed, so the client
reads the answer before the connection goes: a close with unread bytes
would reset the connection and lose it. A body still arriving after 10s
ends in that reset; 1MiB in 10s is 105kB/s. The
file API answers the 421, the 413, the 403 and the 400 in JSON as its
other refusals, with `HOST`, `TOO_LARGE`, `FORM_TOO_LARGE`, `ORIGIN` and
`BODY` ([the file API](#the-file-api)); the page, `/card/` and the ZIP file
answer them with no body.

### Browser writes

![Browser writes HOLD, before the hold](img/wifi-writes-hold.png)
![After the hold, three writes made](img/wifi-writes-allowed.png)

SETUP > SD CARD > Browser writes controls permission to change the card
from the browser page: UPLOAD, NEW FOLDER, NEW TEXT FILE, RENAME, MOVE,
DELETE and the editor's SAVE ([the page](#the-page)). It is kept with the other settings.

| Value | A write needs |
| --- | --- |
| OPEN (default) | nothing beyond reaching the page: the access code while ACCESS CODE is on |
| ACCESS CODE | this session's access code, with ACCESS CODE off as well: reads then need no code, writes do, and the page asks for the code at the first write |
| HOLD | a 2s hold on HOLD 2s: ALLOW BROWSER WRITES, once a radio session |
| OFF | no write is taken |

While the page is served, a line below the rows shows the current rule:
`The browser may write to the card: 3 writes so far.`,
`Browser writes require the access code r4tcw9pe.` (ACCESS CODE with
ACCESS CODE off), `Hold for 2s to allow browser writes to the card.`
or `Browser writes are off: SD CARD.` The count includes writes completed by the panel for the page during this
radio session.

With HOLD, HOLD 2s: ALLOW BROWSER WRITES stands beside WI-FI OFF,
460 x 60px from body x 548. A release before 2s allows nothing and shows
`Hold 2s to allow browser writes.` on the alert band. After the hold the
button is BROWSER WRITES OFF, a tap. Writes stay allowed until the radio
goes off (WI-FI OFF, the screen left, 10min without a request, ARM, STOP,
the supply output, a log run, 16 wrong codes) or BROWSER WRITES OFF is
tapped; the next radio session starts without them.

Every write passes through these checks, in order
(`firmware/panel/components/wifi_access/wifi_write.c`):

1. the guard of the table above: the page's `Origin`, the script's
   header, at most 1,048,576 bytes of a file or 1,024 of a form;
2. the access code while ACCESS CODE is on, then the setting;
3. for a PUT, under the card's job lock, what it can be refused for before
   its body: FILES' rules, `If-Match` against the file on the card and
   `If-None-Match`. Nothing is written. A replace reads the old file here
   and again in step 6;
4. the body, received whole into PSRAM before any card call, in 4,096B
   pieces; the radio going off, a closed connection or 30s without a byte
   end the request with nothing written;
5. the card's job lock, which FILES on the panel holds while it runs a
   job: the write waits for it 2000ms at most, then is answered
   `PANEL_BUSY` with `Retry-After: 2`; the page sends it again after 2s,
   3 times at most;
6. FILES' rules and write gate, as for FILES itself: SAFE, no run logged,
   the bench's folders, the servo programmers' records, the logger's
   files, the names the panel's keyboard types. A PUT's `If-Match` and
   `If-None-Match` are compared again here, directly before the write, so a
   file changed while the body arrived is refused. The gate is asked again
   before every 16KiB, so a switch to ARMED stops a write at its next
   chunk and removes its `.NEW`.

A refusal before step 4 closes the connection with the answer: the body
reaches no buffer of the panel's, the bytes still arriving are dropped as
above. While the bench is ARMED, the supply output is on or a run is
logged, the radio is off and the page cannot be reached at all.

### The page

The browser receives one HTML (hypertext markup language) page. All scripts
and styles are included, so the page works on a phone without another
connection. It uses the panel's language and has two parts.

**Panel firmware.** The version installed, a file picker, Upload with a
progress bar, and the panel's answer as a line of text. The file is the
release asset `rcbench-panel-p4-vX.Y.Z.bin`. A file larger than the panel's
slot, 8,126,464 bytes, is refused before a byte is sent. The panel checks
the whole image before it asks anything: the ESP image header for the
ESP32-P4 (chip ID 0x0012), the application's project name `rcbench-panel`, a version of the
form MAJOR.MINOR.PATCH or MAJOR.MINOR.PATCH-rcN and the appended SHA-256 (secure hash algorithm, 256
bits). A second upload is refused while an image is waiting. CANCEL on the panel
discards that image. STOP, an ARM and leaving WI-FI drop an upload and switch
Wi-Fi off. One still arriving gets no answer: the page says `The upload was
interrupted.` One in its check gets `The upload was dropped on the panel.`
A second file picker takes the image's release signature,
`rcbench-panel-p4-vX.Y.Z.bin.sig`, 8 to 72 bytes; the page refuses another
size before a byte is sent (`This is no signature file (8 to 72 bytes): choose the .sig file of the release.`). The signature is optional. It goes with the image in the same
request, and the panel's answer ends with what the release key says
([The release signature](#the-release-signature)).
The screen shows the bytes received while an upload runs. The upload
writes no flash: the panel keeps the file in PSRAM (pseudo-static
random-access memory) until PANEL UPDATE writes it.
The panel writes the image to flash only after the hold on PANEL UPDATE
([Installing: PANEL UPDATE](#installing-panel-update)). While it writes,
the DSI (Display Serial Interface) host goes on scanning the frame buffers
out of PSRAM by DMA (direct memory access), and its interrupt runs during
each flash erase (`CONFIG_LCD_DSI_ISR_CACHE_SAFE=y` in
`firmware/panel/sdkconfig.defaults`). What the display shows during the
erases is not measured.

**Files on the card.** Two panes show the card as [FILES](#files) does,
using [the file API](#the-file-api). It changes the card only
as [Browser writes](#browser-writes) allows. Each pane shows one folder with up to 48 entries per page, sorted with
folders first and then by name, ignoring case. The
left pane opens on the card's root, the right one on the User log folder
(`USER/LOGS` by default). The browser tab retains both locations while the same card remains in the
slot. Inserting another card returns the panes to these starting folders.

- A pane's top row is its folder's path on a button that goes up one
  folder; the root shows the card's volume label, or `SD CARD`. PREV and
  NEXT stand beside it while the folder holds more than 48 entries.
- The heading counts the entries as FILES does, `6 ENTRIES` or
  `ENTRIES 49 TO 96 OF 120`, and the entries not listed after it.
- A row shows the name, the size (`512B`, `14kB`, `7.0MB`; 1kB is 1,024
  bytes), the kind word and the state word of FILES (`WRITING`, `LOCKED`,
  `FIXED`).
- A click or a tap selects a row and makes its pane the active one, drawn
  with the accent border. A second tap, a double click or Enter is OPEN.
- RESCAN, INFO, DOWNLOAD and OPEN, at the window's foot, act on the
  active pane's selected entry. A button that would be refused is drawn dimmed, and a tap on it
  says why under the buttons.

| Button | What it does |
|---|---|
| RESCAN | asks the panel's state again, then reads each pane again at the page it shows, each selection kept on its entry; FILES' [RESCAN](#rescan) reads its pages the same way and also selects the newest run. A card swapped since starts both panes again in the root and the User log folder |
| INFO | the entry's name, folder, kind, size or entries, time and rule, as FILES' INFO box; the time is the stamp the card holds in the zone of SETUP > PANEL's Time zone, `not known` for a stamp in 1980 |
| DOWNLOAD | the selected file through `/card/<path>`; dimmed on a folder |
| OPEN | enters a folder, or shows a file in the viewer over the page. Dimmed on a file over 1,048,576 bytes, on a file the logger writes and on the servo programmers' records, which DOWNLOAD still sends |

A second row contains the write actions. Each waits for the panel's reply;
a successful write refreshes both panes.

| Button | What it does |
|---|---|
| UPLOAD | sends one file of up to 1,048,576 bytes into the active pane's folder, with a progress bar; a larger file is refused before a byte is sent. A name that is taken asks `UP.TXT exists in this folder. Replace it?` with REPLACE and CANCEL. Before the question the page asks `/api/info` for the ETag of the file there, and REPLACE sends `If-Match` with it: a change on the panel or from another browser while the question is open is refused with `Changed on the card since it was read. Read it again.` A file there over 1,048,576 bytes has no ETag and is replaced without the compare. The file has to be text as the viewer takes it: no NUL byte in its first 4,096 bytes and 65,536 line ends at most |
| NEW FOLDER | a folder of the name typed, in the active pane's folder |
| NEW TEXT FILE | an empty file of the name typed there; a taken name is refused |
| RENAME | the selected entry under the name typed, in its folder; a change of case alone is a rename |
| MOVE | the selected entry into the other pane's folder under its name; a folder only when it is empty |
| DELETE | asks `DELETE FROM CARD` with the name, `This deletes the file from the card.` or `This deletes the empty folder from the card.`, the report a run log takes along, and `This cannot be undone.`; a folder only when it is empty; nothing in a plane's folder that a cut RENAME left under two names, whose RENAME and MOVE are refused too ([The files](Planes.md#the-files)) |

A name typed or uploaded follows the panel's keyboard without the German
letters: 1 to 59 bytes of ASCII (American Standard Code for Information
Interchange); letters, digits, space and marks but `" * / : < > ? \ |`;
no full stop or space at either end. An entry with any non-ASCII character in its path, including German
letters, can be renamed, moved or deleted only through FILES on the panel. A write button is
dimmed while the panel takes no write (the setting, the hold, ARMED, a
run), with nothing selected, RENAME and MOVE on a folder of the bench, on the
servo programmers' records and on a file the logger writes; a tap on it says
why. With Browser writes ACCESS CODE and ACCESS CODE off, the first write
asks for the code in a box. SEND CODE sends it to `/code` without leaving the
page, and the write that asked goes out again. An answer that arrives after
the box's CANCEL sends nothing; a wrong code asks again.

The viewer shows the file read-only over the page: its path, its size,
READ-ONLY, `LINE 23 OF 57` for the line at the top, `MIXED LINE ENDS` for
a file with more than one kind, and CLOSE (or Escape). Its lines are
coloured as the panel's [text viewer](#the-text-viewer) colours them, with
the same rules, the same verdict words in English and German, and the
panel's palettes: the light one, or the dark one when the browser asks for
a dark scheme. A label (`Result:`, `name =`) is TEXT_DIM: #203444 in the
light palette, #84acca in the dark one, as the panel draws it in each
theme. The whole page follows the same scheme: its background, text,
lines, panes, boxes and the viewer's header take the panel's theme
colours, PANEL, TEXT, TEXT_DIM, EDGE and ACCENT, light or dark. Lines do not wrap; the text scrolls horizontally. A tab
reaches the next multiple of 8 cells. A control character and a byte that
starts no UTF-8 sequence show as `?`. If the file API refuses a file, the viewer shows the reason. The page draws the lines on screen and 200 lines above and
below them.

EDIT in the viewer's header opens the file in the browser's editor
(`shared/webaccess/web/edit.js`): a text box over the same coloured
lines, in the same font of 13px with lines 20px apart, so the browser's
own caret, selection, undo, copy and paste and a phone's keyboard work on
it. The lines in view and 200 above and below are split and coloured
again one frame after each change and each scroll. The header then shows
EDITING, or MODIFIED in the warning colour while the text differs from the
file, `LINE 3 OF 59` for the top line, SAVE and CLOSE; Ctrl+S is SAVE.
EDIT is disabled under the same conditions as a write button, and a tap
explains why: while the
panel takes no write, on a file the logger writes, on the servo
programmers' records and on the fault log.

The editor preserves the file's bytes. SAVE retains its line endings (LF,
CR LF or CR) and any initial BOM (byte order mark). New lines use the file's
existing line ending. A file with more than one kind of line end
is saved with LF ends; EDIT says
`Mixed line ends: SAVE writes every line end as LF.` A file that is not
UTF-8, or that the text box would not give back byte for byte, does not
open in the editor:
`The browser cannot keep every byte of this file (not UTF-8). Edit it on the panel: FILES > EDIT.`
SAVE holds the viewer's limits on the bytes as saved, the BOM and CR LF
ends counted: over 1,048,576 bytes it sends nothing and says
`The text has 1MB, no more fits: delete some of it.`, over 65,536 line ends
`More than 65536 lines: download the file.`

SAVE sends `PUT /api/file` with `If-Match` and the ETag of the file as the
viewer read it, or as the last SAVE wrote it; the editor sends no write
without it. The note then says `<name> saved.` A KST file, first line
`KST servo configuration, format` and a number, loses every checksum line
first, by the rule FILES' editor uses ([the text
editor](#the-text-editor)), and the note says
`Saved without the checksum line. The servo programmer treats it as edited.`
An ESC profile the panel reads at its start says
`Saved. The panel reads it at its next start.` A file changed on the card
since it was read, by FILES' editor, an upload or another browser, is
refused 412 `CHANGED`. The header then shows
`Changed on the card since it was read. Read it again.`, and the box
UNSAVED CHANGES asks
`<name> changed on the card since it was read. READ AGAIN discards your unsaved edits.`
with CANCEL, READ AGAIN and OVERWRITE. CANCEL keeps the text; READ AGAIN drops
it, reads the file from the card again and shows it. OVERWRITE takes a
press of 2s, with a fill across the button; Space or Enter held count as
the press. A release before 2s sends nothing and shows
`Hold 2s to overwrite.` in the box, and a press that leaves the button,
Escape and a lost focus end it without a write. The completed press sends
SAVE with `If-Match` and the ETag the 412 carried, the file as that refusal
found it. If the file changes after that refusal, including during the hold, the
panel returns 412 again. The box asks again using the ETag from that reply. A file
removed gives a 412 without an ETag: OVERWRITE is dimmed, and nothing goes
out. A write that fails leaves the file as it was and the text unsaved, and
the next SAVE is refused 412. With Browser writes ACCESS CODE and
no code given yet, SAVE asks for the code in the editor's box: SEND CODE
sends it to `/code` without leaving the page, the panel's answer sets the
cookie, and SAVE goes out again with the text as it stands; a wrong code
says `Wrong access code: type the one the panel's WI-FI screen shows.` and asks again. An answer that arrives after the box's
CANCEL, or after the editor closed, saves nothing. Any other refusal appears in the header and leaves the edits intact.
While SAVE runs, the editor prevents changes and CLOSE waits for it to
finish.

CLOSE, or Escape, while the text differs from the file asks UNSAVED
CHANGES: `Leave <name> without saving? The changes are lost.` with STAY
and DISCARD. Leaving or reloading the page with unsaved changes opens the browser's own
confirmation dialog; its wording depends on the browser. While the viewer
shows, the panes and the buttons behind it take no click, focus or key,
so no file opens over the editor's text.

The page sends one request at a time. A request without an answer after 2s
shows `Waiting for the panel: it answers one request at a time.`; a
download through `/card/` holds the next request until it ends. A browser
without JavaScript shows `The file list requires JavaScript.` and the ZIP
link.

**Download all as one ZIP file** sends the whole card as one ZIP file. Before download, the page shows the file count, total file size and ZIP
file size. The archive stores the files without compression, with their
folder paths from the card's root, names in UTF-8 and the card's times in
the zone of SETUP > PANEL's Time zone, as ZIP takes local times. A
file over 4GiB − 1B, an archive over 4GiB − 1B and more than 65,535
entries use ZIP64. Nothing is written to the card to make it. The panel
keeps 24 bytes per entry in PSRAM, not the archive: it is sent as it is
read. The number of entries has no limit of its own; a card whose entries
do not fit in the free PSRAM gets 503 Service Unavailable.

The download counts the entries, scans the card again to record their
sizes, then visits each entry twice: once for its data, and once at the
end for the ZIP file's directory.

Each file is read in pieces of 16KiB (`WA_ZIP_READ_BYTES`), each at an
offset of the file that is a multiple of 16KiB, into a buffer of 16KiB of
PSRAM aligned to the cache line: a piece is one card transfer straight into
the buffer, whatever the headers before the file shift the archive by. The buffer is allocated for the download and released when it ends. FatFs finds a
file in its folder by reading the folder from its first entry, so a folder
of n files costs about n x n / 2 entries read for their opens; the time for
a folder of 999 files is not measured. The panel logs each download's end,
and for a failure its cause and the entry it was at:

```text
I (…) wifi: zip: sent, <n> of <n> B in <t> ms
W (…) wifi: zip: card read failed at USER/LOGS/LOG00030.BFL, <n> of <n> B in <t> ms
```

The causes are the archive's, `card read failed` and `no card`, or the
send's, `receiver gone`, `nothing taken for 30 s` and `radio going off`. A
read or an open the card refuses logs `card: read of <n>B failed, errno <e>`
or `card: open of <path> failed, errno <e>` before it.

- A file that grows by appending, as a log does, is sent as it was when the
  download started: its first bytes, up to the size it had then.
- A file rewritten in place is sent with its first bytes as they are when
  the download reads them.
- A file or folder added during the download is not in it. More than 16
  added between the count and the second walk get 503 Service Unavailable.
- A file made shorter before the download reads it, and a file or folder
  removed or renamed before the download's last pass over it, end the
  download short; the browser reports it as failed. The rotation of
  `BENCH/RCBENCH.LOG` at 1MiB is a rename.

On a home network a download of a 16MiB file ran at 688-757kB/s, the card
read and the radio together, not separated, and an upload of a 2.56MB image
to `/update` at 556-599kB/s. The ping averaged 14.6ms; no SDIO (Secure
Digital input/output) error was logged and the panel drew 60fps during the
downloads. The range is not measured.
[Performance](Performance.md#wi-fi-downloads) gives what bounds the rate and
the steps to measure it. A download of S bytes at a rate of R bytes per
second takes S / R seconds: at 700kB/s, a 50MB card takes about 71s. The page answers one request at a time, so a request made
during a download waits for its end. Removing the card during download, or a browser accepting no data for 30s,
ends the download before completion. The browser reports a failure, and
the panel continues to run.

### The file API

The server also provides four read operations for scripts: a page of
folder entries, details of one entry, a complete text file, and the panel's
state
(`shared/webaccess/include/wa_api.h`, `firmware/panel/components/wifi_access/wifi_files.c`);
and four writes (`shared/webaccess/wa_api_write.c`,
`firmware/panel/components/wifi_access/wifi_write.c`).
The page's file manager reads the card through them, through the same
pages, rules and file load as FILES. Each request passes the guard checks in the table above and requires the
access code under the same conditions as a download. When a required code
is missing, the response is 403 and `CODE`.

| Request | Answer |
| --- | --- |
| `GET /api/status` | JSON (JavaScript Object Notation): the panel's name, version and language, `"writes"` `open` or `closed` with the first reason a write is refused at the time of the request and its text (`WRITES_OFF`; `ARMED` or `LOGGING` while the write gate is shut; `WRITES_HOLD`; empty while open) and `"mode"`, the setting (`OPEN`, `CODE`, `HOLD`, `OFF`; with `CODE` each write's code decides), the card's mount number, name, size and free bytes, the limits: 48 entries a page, 1,048,576 bytes and 65,536 line ends a file, and the User log folder SETUP > SD CARD names (`USER/LOGS` by default) |
| `GET /api/list?path=P&go=G&key=N&key_dir=D` | JSON: up to 48 entries of folder `P`, folders first, then names with case folded, as FILES lists them. Each entry has its name, whether it is a folder, its bytes, its kind (`FOLDER`, `RUN`, `REPORT`, `KST`, `PROFILE`, `FAULT`, `CSV`, `JSON`, `TEXT`, `OTHER`), its place (`FREE`, `FIXED`, `LOCKED`, `FAULT`, `SERVO` for `Servos` and a servo's id folder) and whether the logger writes it. Then the mount number, the entries ahead of the page, the folder's total, the entries not listed, and whether a page stands before and after. `G` is `first` (the default), `last`, `next`, `prev` or `same`; the last three name the page by the entry `N` at its edge, `D` 1 for a folder. |
| `GET /api/info?path=P&dir=D&mount=M&etag=1` | JSON: the size and the time FAT stamped of `P`, -1 for none, and that time as INFO shows it, `2027-01-01 00:00` in the zone of SETUP > PANEL's Time zone, empty for a stamp in 1980 or none; for a folder (`D` 1) its entries, their bytes and the entries not listed. With `etag=1` a file also has `"etag"`, the CRC-32 `/api/file` gives as its ETag, of any bytes: the panel reads the card for it and the file does not cross the network. `""` for a file over 1,048,576 bytes, which is not read |
| `GET /api/file?path=P&mount=M` | the bytes of text file `P` as the card holds them, BOM (byte order mark) included, with `ETag` (their CRC-32, cyclic redundancy check), `X-Rcbench-Eol` (`lf`, `crlf`, `cr` or `mixed`), `X-Rcbench-Lines` (the lines as FILES' viewer counts them: a line end at the file's end starts no line, so `a\nb\n` and `a\nb` have 2 and an empty file 0) and `X-Rcbench-Bom` (1 or 0) |

A path is relative to the card's root and percent-encoded with `/` as the
separator: `%2F` is refused, `+` is a plus. It holds at most 120 bytes and
16 folders, as on FILES. With `mount=M`, INFO and file reads are refused with `CARD_GONE` if the
card differs from the one listed.

The writes run FILES' jobs, under the steps of
[Browser writes](#browser-writes). A form is a body of at most 1,024
bytes, read as a query string.

| Request | What it does |
| --- | --- |
| `PUT /api/file?path=P&mount=M` | saves the body, at most 1,048,576 bytes, as text file `P` through `P.NEW`, as FILES' editor saves. With `If-Match: "<ETag>"` only while the file's CRC-32 is that ETag, else 412 `CHANGED`; with `If-None-Match: *` only where no entry has the name, else 409 `EXISTS`; with neither it makes or replaces the file. Both are compared before the body is read and again directly before the write. The body follows the viewer's limits: 415 `NOT_TEXT`, 422 `TOO_MANY_LINES`. Answers 201 for a file made and 200 for one replaced, with `ETag` and `{"path":"P","created":true,"etag":"...","note":""}`; `note` is `ESC_NEXT_START` for an ESC (electronic speed controller) profile, which the next start reads |
| `POST /api/mkdir` with `path=P&mount=M` | makes folder `P`; 201 |
| `POST /api/rename` with `from=P&to=Q&dir=D&mount=M` | `Q` in `P`'s folder renames the entry; `Q` of the same name in another folder moves it there, a folder only when it is empty; any other `Q` is 400 `REQUEST`; 200 |
| `POST /api/delete` with `path=P&dir=D&mount=M` | deletes `P`, a run's report along with it, a folder only when it is empty; 200 |

A new name follows the panel's keyboard: 1 to 59 bytes, none of
`" * / : < > ? \ |`, no full stop or space at either end. `If-Match` takes
one ETag as `/api/file` gives it; a weak one (`W/`) or a
list is 400 `REQUEST`. Every path of a write names each entry one way
only: a name with a space at the start, a space or a full stop at the
end, `\`, `:`, a control byte, `~` followed by a digit (an 8.3 short
name such as `LOG000~1.BFL`) or any character outside ASCII is 400
`NAME`, since FatFs would read it as another entry: it folds the case of
all of Unicode, so `ſ` (U+017F) is `S` to it. ASCII case is not refused:
the rules compare names with it folded, as FatFs does.

A refusal is an HTTP status and `{"error":"WORD","text":"..."}`, the text
in the panel's language:

| Word | Status | When |
| --- | --- | --- |
| `NAME` | 400 | a path the card or FILES does not take |
| `REQUEST` | 400 | a parameter outside the ones above, or no path for INFO or a file |
| `ARG` | 400 | a folder asked as a file |
| `BODY` | 400 | a read that carries a body (the guard above) |
| `CODE` | 403 | no access code, or a wrong one, which counts toward the 16 |
| `ORIGIN` | 403 | a write without the page's `Origin` or the script's header (the guard above) |
| `WRITES_OFF`, `WRITES_HOLD`, `WRITES_CODE` | 403 | a write [Browser writes](#browser-writes) does not allow: OFF, HOLD before the hold, ACCESS CODE without this session's code |
| `FIXED` | 403 | a folder of the bench or the fault log, for RENAME and MOVE |
| `DENIED` | 403 | a write-protected card |
| `LOCKED` | 403 | the servo programmers' records, `KST.TXT` and `HITEC.TXT`: download them instead |
| `NOT_FOUND` | 404 | no such entry, or one of another kind |
| `EXISTS`, `NOT_EMPTY`, `SAME` | 409 | a name taken; a folder that holds entries; a move into the same folder or into itself |
| `TWO_NAMES` | 409 | a DELETE, a RENAME or a MOVE of a plane's folder that a cut RENAME left under two names, or of a file there |
| `ARMED`, `LOGGING` | 409 | the bench switched to ARMED, or a run is logged: the card is read-only |
| `CHANGED` | 412 | a PUT with `If-Match` whose file's CRC-32 is not the ETag, or whose file is gone. The JSON adds `"etag":"xxxxxxxx"`, the CRC-32 of the file it found; none for a file that is gone |
| `TOO_BIG` | 413 | a file over 1,048,576 bytes, refused before a byte is read |
| `TOO_LARGE` | 413 | a PUT's body over 1,048,576 bytes (the guard above) |
| `FORM_TOO_LARGE` | 413 | a POST's form over 1,024 bytes (the guard above) |
| `NOT_TEXT` | 415 | a NUL byte in the first 4,096 bytes |
| `HOST` | 421 | a `Host` that is not the panel (the guard above) |
| `TOO_MANY_LINES` | 422 | more than 65,536 line ends |
| `BUSY` | 423 | a file the logger writes, or a call in `BENCH/PRINTER/CONF` while a printer files fetch works in it |
| `IO` | 500 | the card failed a read or a write |
| `NO_CARD`, `CARD_GONE`, `MEMORY`, `CANCELLED` | 503 | no card; the card taken out or swapped; no PSRAM for the request; the radio going off |
| `PANEL_BUSY` | 503 | FILES on the panel held the card for 2000ms; with `Retry-After: 2` |
| `FULL` | 507 | the card or the folder is full |

The API's memory is PSRAM, taken at its first request and given back when
the radio goes off: about 22kB for a request, and 1MiB for a file's bytes
and 256KiB for its line index at the first file. Each list, INFO and file
request logs its answer, its bytes, its time and the stack the server's
task left unused, as `api: <request> <answer>, <n>B in <t>ms; httpd stack
<n>B unused`; each write adds the internal RAM left free, as `api: put OK,
1048576B in <t>ms; httpd stack <n>B unused, internal RAM <n>B free`. A
write's body is in the same 1MiB of PSRAM; its form and headers use the
page's 4,096B buffer.
The server's stack is 8,192 bytes; a card read or write on it is not
measured on a panel.

### Installing: PANEL UPDATE

After upload, the panel asks whether to install the image and shows both
versions:

![A newer image](img/wifi-question.png)

An older version is allowed and the question says it is older. A board
drawing being fetched or kept makes the install wait:

![An older image, and a drawing being kept](img/wifi-older.png)

The same version from another build is offered as a reinstall. The build
that runs already is not offered:

![The same version, another build](img/wifi-rebuild.png)
![The build that runs](img/wifi-installed.png)

#### The release signature

The question says what the release key says about the image, in one line
under the versions: `SIGNED BY THE RCBENCH RELEASE KEY` in green, or `NOT
SIGNED BY THE RCBENCH RELEASE KEY.` in amber with the reason, `Not your own build? Take the release.` or `Bad signature: take the release's file.` The older
image above came without its `.sig`; the rebuild came with a signature of
another key. PANEL UPDATE repeats the line while it writes:

![Writing an image without a signature](img/panel-update-unsigned.png)

The panel verifies an ECDSA (elliptic curve digital signature algorithm)
P-256 signature over the whole image against the release public key
compiled into its firmware ([Security policy](../SECURITY.md#release-signatures)).
Until the stable release that enforces the signature, an image without a
valid one installs with the single 2s hold and this warning. A build with
`RCBENCH_SIGN_ENFORCE=1` stops after the hold instead: PANEL UPDATE shows
the reason and a second 2s hold, `HOLD 2s: INSTALL ANYWAY`. Nothing is
written before that hold completes; CANCEL, STOP, ARMED and leaving the
screen drop the image.

![A build that enforces the signature: the second hold](img/panel-update-anyway.png)

INSTALL is a 2s hold (`HOLD 2s TO INSTALL`). The browser cannot start it.
It needs the bench SAFE, the supply output and PROG 5V off, no log run open, no board
drawing being fetched or kept and no update of the IOmcu running
(`Installation is waiting for the IOmcu update to finish.`). CANCEL drops the image.

![Writing](img/panel-update.png)

The hold switches the radio off first. Then the control task stops its polls
and withholds the heartbeat on purpose, so the IOmcu holds its outputs
in failsafe as it does at any restart of the panel. PANEL UPDATE takes the
whole screen, with no band and no STOP: nothing can be switched to ARMED
behind it. A 64px bar holds the title; the bytes stand in the 20 x 36px
face over a bar 36px tall and 976px wide, and the lines under it are in
the 12 x 24px face. It writes the slot that is not running in pieces of 64KiB and
shows the bytes and the percentage. The display's scan-out goes on during
each flash erase; what the display shows then is not measured.
Then the slot is read back and checked, it becomes the one that starts, and
the panel restarts.

![Written and checked](img/panel-update-done.png)

The splash shows the new version, and the band says in green
`Panel firmware 0.24.2 installed.`. If writing fails, the installed build remains the startup build. The
line under `Writing failed.` names the reason the console line names, in the
warning colour: for example `Wi-Fi did not switch off within 20s: restart the panel.`, `The panel's control did not stop within 1500ms: try again.` or `The panel's flash did not take the firmware: try again.`. CLOSE
returns to the screen that opened WI-FI or, after a GitHub download, to the
screen that started the download.

![The write failed](img/panel-update-failed.png)

The first start of a new build is a trial. If touch initialization fails,
the panel restarts into the previous build at that step: without touch,
STOP is unavailable.
With the display and touch up, the build is kept once the panel works as a
whole:

- the card was tried, and a missing or unreadable card counts;
- the settings are loaded;
- the control task and the logger task have each run one pass;
- a whole frame reached the display, and the screen loop ticked once after
  it.

Confirmation does not wait for the IOmcu; a panel without one follows the
same process.
30s after the start the build is kept once the screen loop ticks, whatever
else is missing. Confirmation writes otadata, so it waits until a flash write is permitted
under the same rules as saving settings: not while the
bench is ARMED or an arm waits, not while the supply output or PROG 5V is on, and not
while a board drawing is fetched or kept. The console says which way it
went:

    I (…) rcbench: 0.24.2 on trial: kept once every task runs and a frame is on the display, or at 30s after the start with the screen loop running
    I (…) rcbench: 0.24.2 kept: every task runs and a frame is on the display, 4210ms after the start
    W (…) rcbench: 0.24.2 kept at the 30s bound with the screen loop running; not seen: logger task

The figure 4210ms is an example; the time is not measured. If a panic, watchdog reset, restart or power cut interrupts startup before
confirmation, the panel returns to the previous build, which says
`Panel firmware 0.24.2 did not start, 0.24.1 runs again. Try the update again.` on the band.
A failed start is never kept: when marking it invalid fails, the panel
restarts with the trial unconfirmed, and the bootloader goes back all the
same. When keeping a good start fails (otadata not written), the band says
`Panel firmware 0.24.2 was not kept: the next restart brings back the version before. Install it again on UPDATES.`; the build
runs until then.

Before the restart, the install keeps the version it wrote in NVS
(non-volatile storage): one 40-byte entry, namespace `fw_ota`, key
`restart_note`, with a magic word and an FNV-1a (Fowler-Noll-Vo) hash. A
restart, a panic and a power cut keep it. The next start reads it; with the
written slot marked invalid by the bootloader, that start is the build
before, and the band says the `did not start` line. The entry is erased after every
start but a trial that goes back, so the line shows once. An entry of
another size, magic or hash reads as no note. The first start after an
install from 0.23.2 or older finds no entry, as a panel that never
installed does: those builds keep the note in LP (low-power) RAM, and a
trial of this build that goes back is reported by that build from there.
The console states each start's check in one line:

    I (…) fw_ota: start check: note 0.24.1, last invalid slot ota_0, result ROLLED_BACK
    I (…) fw_ota: start check: note none, last invalid slot none, result NORMAL

The note is the version, `none` for a missing entry, or `unreadable` for an
invalid entry treated as absent; the slot is the bootloader's last invalid one or `none`; the result
is `NORMAL`, `UPDATED`, `ROLLED_BACK`, `UNCONFIRMED` or `GOING_BACK`, the
last said before a trial that goes back restarts.

Beside it the panel keeps the run note: the fact that an update run goes
on after a restart. One 18-byte entry, namespace `fw_ota`, key
`run_note`: a layout byte (0xB1), the version the next start is expected
to run in 16 bytes padded with zeros, and the openings left, 2 when
written. The install writes it once the image is written whole and
checked, before the restart note. The C6 radio's update writes it on
success, with the running version. A power cut before the write leaves no
run. A version text over 16 bytes is not written, and a note that stands
is erased. What a run does after the restart is in
[Updates: After a restart](#after-a-restart).

Each start reads the note once, after its start check:

| Entry | Effect |
| --- | --- |
| none | no run |
| another size, layout byte or opening count (1 to 2), or a text that is empty or holds a byte outside 0x21 to 0x7E | no run; erased |
| another version than the running one (a build that went back) | no run; erased |
| the running version | the run stands; one opening spent: the count less 1 saved, the entry erased at 0 |
| the running version, the spend refused by NVS | no run |

The console says each write and each entry found:

    I (…) fw_ota: run note: 0.24.1, 2 openings
    I (…) fw_ota: run note: 0.24.1, an update run stands, openings left 1
    W (…) fw_ota: run note: 0.24.1 expected, 0.24.0 runs; the update run ends

Current limitations:

- An install whose NVS write fails says so on the console
  (`restart note not kept`), and a start of its build that goes back shows
  no line on the band.
- A trial start that stops before the screen loop runs, in a card mount
  that does not return for example, is not kept and not reset either: the
  task watchdog reports and does not restart (CONFIG_ESP_TASK_WDT_PANIC is
  off). The panel stays on the splash until a restart or a power cut,
  which goes back to the build before.
- How long the erase and the write take is not measured. The dark display
  at each erase is reported on 0.20.0 and not measured on 0.21.x.

Before the first update over Wi-Fi, the panel needs one flash over USB to
reach the layout with two application slots: [First run, §1](FirstRun.md#1-flash-both-boards).

## Setup

The SETUP tile of the menu opens a page of tiles, 3 by 3, in the menu's
style. Each tile is 328 x 130px with 10px margins: a 36px icon centered
over its name in the 12 x 24px face, and a line in the 10 x 20px face.

![Setup](img/setup.png)

- Four categories: PANEL, SENSORS, WIRELESS and SD CARD, the bench-wide
  settings. A tile's line says what is behind it: `THEME, LANGUAGE, KNOB` on
  PANEL, `CURRENT, ANGLE, PHASE TAP` on SENSORS, `IMU, DIAL, NODES, PRINTER` on
  WIRELESS and `LOGS, BROWSER WRITES, BACKUP` on SD CARD.
  A tap opens the category's list.
  The pack, motor and throttle-output settings are on
  MOTOR & ESC > OPTIONS
  ([MOTOR & ESC settings](#motor--esc-settings)).
- Four screens of their own: OUTPUTS ([Outputs](#outputs)), WI-FI
  ([Wi-Fi](#wi-fi)), UPDATES ([Updates](#updates)) and IOMCU
  ([IOMCU](#iomcu)). The band of each
  names it as its tile does, and the band of this page reads SETUP. The
  tiles read row by row PANEL, SENSORS, OUTPUTS; SD CARD, WI-FI,
  WIRELESS; UPDATES, IOMCU. The Bluetooth IMU has no tile: it is WIRELESS'
  first entry ([The Bluetooth IMU](#the-bluetooth-imu)). [Files](#files) is a
  tab of the [LOGS](#logs) tile.
- LAYOUT ([Layout](#layout)) as the last tile on a board with soldered pins,
  the [rbmod carrier](Carrier.md). 1 slot is free on any other board and
  none on that one. The page holds 9, and the build fails at a tenth entry.
- SAVE, bottom right, is the same button the lists show
  ([Keeping the values](#keeping-the-values)). A change left unsaved in any
  category shows here too:

![The tiles with a value unsaved](img/setup-hub-dirty.png)

The same page in the light theme:

![Setup in the light theme](img/setup-light.png)

A category's list is 984px wide from the panel's left margin and shows
428px of it, 6 rows whole, over a strip of three columns, 48px tall: the
category's name, RESET CATEGORY and SAVE. A row is 64px tall at a 70px
pitch: the setting's name in the 20 x 36px face, its help line under it in
the 10 x 20px face, its value in the 12 x 24px face. A value wider than the gap between the keys would use the 10 x 20px
font; no value of a
SETUP setting needs it, in English or in German. The strip ends at panel y 552, 4px above the alert band
([The alert band](#the-alert-band)), so an alert never covers a key, a row,
RESET CATEGORY or SAVE, on the tiles or on a list.

![PANEL](img/setup-application.png)

![Dim after: 7 typed, 5min stored, the notice in the alert band](img/setup-dim-stored.png)

The home tag climbs one level at a time:

| From | The home tag leads to |
| --- | --- |
| a category's list | the tiles; the list keeps its position |
| the tiles | the menu; with a value unsaved, the warning first ([Leaving with values unsaved](#leaving-with-values-unsaved)) |
| OUTPUTS, WI-FI, UPDATES, IOMCU | the tiles; OUTPUTS opened from MOTOR & ESC, SERVO or RECEIVER goes back there, WI-FI opened from the button of LOGS or UPDATES likewise. A list or a keyboard open on one of them closes first ([Outputs](#outputs), [Wi-Fi](#wi-fi)) |

The menu's SETUP tile always opens the tile page. Leaving SETUP from either
the tiles or a list does not save changes.

PANEL's Language switches the whole interface between English and
German on the next frame, with no restart. What follows it, what stays
English and why: [Interface language](Language.md). One finger pans, in the
same category, sets whether one finger pans the zoomed log plot; it is off by
default and is described under [Logs](#logs). Keyboard transparency sets how
much of the text shows through the text editor's keyboard: OFF, 25% or 50%,
OFF by default; described under [The text editor](#the-text-editor). Demo mode
hides the SIMULATION watermark and leaves the band's SIM chip
([The status band](#the-status-band)). Hardware stop, OFF by default,
shows the heartbeat fault as HWSTOP in place of FAULT 10
([HWSTOP](#hwstop)). About rcbench opens ABOUT
([PANEL: About rcbench](#panel-about-rcbench)).

![PANEL scrolled: Hardware stop stored ON, About rcbench, the heading ADVANCED](img/setup-hw-stop.png)

These lists of more than 12 rows, two screens of 6, end on their rare rows
under a heading 34px tall:

| List | Rows above | Heading | Rows under it |
| --- | --- | --- | --- |
| PANEL | 10 | ADVANCED | Contrast, One finger pans, Keyboard transparency, Demo mode |
| WIRELESS, IMU | 13, and Last error while there is one | ADVANCED | Frames, C6 version, IMU rate, IMU algorithm, IMU filter, IMU settling time, IMU precision |
| WIRELESS, ANGLE NODE | 14 | ADVANCED | Node filter, Node settling time, Node precision |

WIRELESS' SERVO NODE has 15 rows and no heading: Safe node acts on the press
and stands last, so no drag to a row under it begins on it. Every other list
has 12 rows or fewer.

Six settings are stored without affecting firmware operation. Cells,
Capacity and Internal R appear on MOTOR & ESC. A key `units`
in the panel's memory is erased at the next start; a settings file that holds
one loads, and the line is skipped.
Vibration, Optical tacho and Tacho pin have stored keys but no SENSORS
entry. Ramp limit affects only the modeled bench's slew rate.

### Keys and the list

A row's `-` and `+` keys (`<` and `>` on a switch or a choice) change its
value by one step. A change takes effect immediately; SAVE determines whether
it survives a restart ([Keeping the values](#keeping-the-values)). A number
stops at the ends of its range, and so does INA228 address, which has `-`
and `+` keys: 0x40 to 0x4F. A shunt on SENSORS takes 0 (OFF) or 5.0 to
1000.0mΩ: `+` from OFF gives 5.0 and `-` from 5.0 gives OFF. Switches and choices wrap from the last value to the first.

- **Tap.** A key steps once when the finger lifts. The lift counts when the
  finger is the one that pressed the key, is inside the key, and is no more
  than 8px from the press in x and in y. The key is drawn pressed from the
  press on.
- **Hold.** A key held steps for the first time 0.45s after the press, then
  8 times a second, and 30 times a second from 2.25s after the press. Held
  for 1.00s it has stepped 5 times, for 3.00s 38 times. The lift after a
  hold adds no step. The hold ends when the finger is more than 8px from the
  press or outside the key.
- **Scroll.** A vertical drag of more than 8px that starts anywhere on the
  list scrolls it, the key columns included. A scroll changes no value. The
  bar right of the list, 12px wide, shows the position and takes no touch.
  A list that fits its 428px has no bar.
- A key is drawn 56 x 48px and takes its column, 56px wide, over the
  64px of its row. The 6px between two rows belong to no key.
- **Keypad.** A tap on a number's value, the 166px between its `-` and `+`
  keys, opens the keypad over the list and the strip: 1004 x 482px, keys of
  241 x 85px, its foot 4px above the alert band. It names the setting, its
  range and its unit, shows the value faint until a digit is typed, and
  takes as many digits after the point as the step has: one for a shunt's
  0.1mΩ, none for a pin. OK sets the value as a step sets it: in force at
  once, kept by SAVE. A value between two steps is set to the nearer step:
  73% brightness is 75%. A notice in the alert band names the value stored
  and the step for 4s: `Dim after: 5min stored, steps of 5min.` after 7
  typed for Dim after. A value outside the range keeps the keypad open
  and names the range in the warning colour. A value inside the range that
  the keys never reach keeps it open too and names the reason in place of
  the range, in the warning colour: `0 or 5.0 to 1000.0mΩ` for a shunt
  between 0 and 5.0mΩ, `0 or 10 to 32767mA` for a current limit
  between 0 and 10mA, `Allowed bus pins: 0 4 6 14 16 18 20 26` for a
  Sensor SDA pin the bus cannot have, `Allowed tap pins: 0 1 2 4 5 6 7 13
  14 15 16 17 18 19 20 21 22` for a Tap pin the module does not bring out,
  and `The other PD mini pin has this GPIO: choose another` for the GPIO the other PD mini
  pin holds. The pin lists are built from `settings_sense_sda_valid()` and
  `settings_tap_pin_valid()`, the checks the rows' keys step by. The next
  key brings the range back. A pin's keypad has no `+/-`
  key: -1, a pin not set, is set with `-`. A number shows as many digits
  after the point as its step has, so the row reads what the keypad takes:
  1.25A, not 1.2A. CANCEL, OK with nothing typed and the
  home tag close it and change nothing; leaving SETUP closes it too. Nothing
  under it takes a press. A switch, a choice, INA228 address and Sensor SCL
  open no keypad, and a drag that starts on a value scrolls and opens
  nothing. The bench's state does not lock the keypad. It locks the keys
  of one row, Screen rotation, while ARMED
  ([PANEL: Screen rotation](#panel-screen-rotation)).
- One finger at a time. While one presses or scrolls, a second finger does
  nothing on this screen.

Two limits:

- A finger that rests on a key for 0.45s or longer and then scrolls has
  stepped the key: that is a hold.
- A contact omitted from one touch-controller report is interpreted as a
  release followed by a new press. If the new press is on a key and lifts there without
  moving, it is a tap. How often the GT911 drops a moving contact from a
  report is not measured.

### PANEL: Screen rotation

Screen rotation turns both the image and touch coordinates by 180° for a
panel mounted upside down.

| Setting | Values | Default |
| --- | --- | --- |
| Screen rotation | NORMAL, 180° | NORMAL |

![Screen rotation at 180° while the bench is ARMED: the row has no keys](img/setup-rotation.png)

- The flush turns the picture. In 180° every screen draws the upright
  picture into a logical buffer, one beside each of the two frame buffers
  (2 x 1,228,800 bytes of PSRAM, pseudo-static RAM, allocated at start-up
  in both settings). Each flip copies what the frame drew, as at most 8
  rectangles of 16-row bands, into the frame buffer the panel scans,
  turned by 180°, through the ESP32-P4's PPA (pixel-processing
  accelerator). NORMAL draws straight into the frame buffer and copies
  nothing. The EK79007's own scan direction (DCS (Display Command Set)
  command 0x36) cannot turn the picture on this board: the strap on its
  PINCTL pin holds the scan direction, at start-up as while the video
  runs.
- The copy runs on the render loop, inside the flip. The control task,
  which owns STOP, never waits on it. Its time per flip is the console's
  `TURN` figure. On SERVO LIVE sweeping, ARMED, a station run read TURN
  3.8 to 4.8ms and 30.2fps, against 39 to 45fps in NORMAL: with the copy,
  every frame takes two panel frames ([Performance](Performance.md#on-the-board)).
  On the host, SERVO LIVE
  sweeping copies 77,093px a frame on average, MOTOR & ESC LIVE ARMED
  192,911px, a screen at rest 0px (`test_gfx_turn`).
- The touch coordinates turn with the image. A contact the glass reports
  at logical pixel (x, y) in NORMAL reports at (1023 - x, 599 - y) in 180°.
  Both use the same flag, set by the flip once the rotated frame reaches
  the display. Every screen, the band, STOP and the safety rules see logical
  pixels in both settings.
- Touch injector contacts are logical pixels in both settings and do not
  turn. Station scripts and the coordinates of the injector's README hold
  in both.
- A step applies on the next frame, without a restart, with one whole
  repaint and two whole copies. SAVE keeps it, and the next start draws its
  first frame, the splash, turned.
- A flip whose copies take longer than 50ms, or that the PPA refuses, sends
  its frame out unturned. Picture and touch are NORMAL from that frame on,
  the band says `Screen rotation 180° failed, NORMAL is on. Restart the panel to try again.`, and
  the console says `rotation 180 off: PPA timeout after <n> us` (or
  `PPA error after <n> us`). The
  stored setting stays 180°, and the next start turns again. A copy the PPA
  ends after its timeout writes its block once more: that block shows
  turned until its screen repaints it.
- The PPA's SRM (scale, rotate, mirror) engine runs with Espressif's
  workaround for hardware bug DIG-734 on for every copy, as Espressif's
  esp_lvgl_adapter 0.6.4 patches it (`firmware/panel/ppa_dig734.cmake`).
- Locked while ARMED: the row has no keys, its help line and the band at a
  press read `Set on a SAFE bench only`, and RESET CATEGORY and DISCARD
  leave the value unchanged. A turn moves every control away from the finger, STOP
  included. This follows the same rule as Idle pulse and Full pulse on MOTOR & ESC,
  OPTIONS: changes require a SAFE bench.

### PANEL: Time zone and the clock

The panel board carries no RTC (real-time clock) chip. Its clock is the
ESP32-P4's system time ([Building](Building.md#the-panels-clock)).

| Setting | Values | Default |
| --- | --- | --- |
| Time zone | UTC, LONDON, BERLIN, HELSINKI, NEW YORK, CHICAGO, DENVER, LOS ANGELES, TOKYO, SYDNEY | BERLIN |

![PANEL scrolled to Time zone, set to LOS ANGELES](img/setup-time-zone.png)

- Time zone selects the zone for writing and displaying file dates: FAT stamps
  on the card, FILES INFO, the Wi-Fi page's file list and the ZIP file. A
  step applies to the next stamp and the next frame, without a restart.
  SAVE keeps it; the next start sets it before the card mounts.
  Daylight saving follows each zone's rule: Berlin has CET (UTC+1) and CEST
  (UTC+2) from the last Sunday of March 01:00 UTC to the last Sunday of
  October 01:00 UTC. The rules are POSIX TZ strings in
  `shared/clock/wall_clock.c`.
- FAT stores a file's time as local time at the moment of writing, with no
  zone (ESP-IDF's `get_fattime()` reads `localtime_r()`). Changing the zone does not alter timestamps already stored on the card: a file
  written at 12:00 still reads 12:00 after a step to a zone 1h behind.
- The row is not locked while ARMED: it moves no control.
- At each power-on the clock starts unset, at 1970-01-01 00:00:00 UTC. A
  file written then is stamped 1980-01-01 plus the time since the
  power-on, `1980-01-02 06:54` a day and 6h 54min after it: FAT has no
  earlier date. FILES INFO reads such a stamp as `not known`, and the
  Wi-Fi page's file list leaves its time empty.
- A software restart keeps the clock: a firmware update, a restart after
  a fault. ESP-IDF keeps the system time in the ESP32-P4's RTC timer,
  which only a power-on resets. The timer counts the board's 32.768kHz
  crystal Y3, or the internal RC oscillator when the crystal does not
  start ([Building](Building.md#the-rtc-slow-clock)). With the crystal
  the drift is at most about 30ppm, measured over 65min. On the RC it is not
  a fixed figure: 584ppm over 2h04min in one run, under 15ppm over
  1h51min in another. Drift accumulates only across a hardware reset; a
  software restart (`esp_restart`) re-anchors the clock to NTP time on the
  next join.
- Each connection to the home network requests the time once from
  `pool.ntp.org` through SNTP (Simple Network Time Protocol): the release check at start, CHECK FOR UPDATES
  and the download on [Updates](#updates), and WI-FI's home network
  ([Wi-Fi](#wi-fi)). The request goes out when the panel has its address.
  It ends with the answer or after 30000ms without one, whichever comes
  first.
- If the connection's task ends before the time request is answered, the
  radio remains on until the answer arrives or the 30000ms expire: the release check's own end,
  OFF on WI-FI, leaving WI-FI and the 10min idle time-out. The console
  says `wifi: radio held for the NTP answer, 30000ms at most from the
  request`. ARM, an arm waiting, the supply coming on, a log run opening,
  STOP, an install, START of an IOmcu update, a failed radio, a lost
  network, 16 wrong access codes and a new WI-FI or GitHub session take
  the radio down at once; the request then ends unanswered and the clock
  stays as it was until the next join. The general response time on a real network is not measured; one answer
  on the bench's home network arrived 7.2s after the panel received its
  address.
- A GitHub request still waiting on its name lookup does not hold the
  radio: the radio waits 1.5s at most for the request, then goes off, and
  the lookup ends when lwIP gives up on it. No new check or download
  starts before that.
- After each join the console names the DNS (Domain Name System) servers
  the home network gave, in the order lwIP asks them, for example
  `wifi: dns 192.0.2.53, 192.0.2.1`.
- Current limitation: a first DNS server that does not answer delays every
  name lookup after a join by about 7s, the NTP request's and the release
  check's alike. lwIP tries a server at 0s, 1s, 2s and 4s and asks the
  next at 7s; ESP-IDF v6.1 offers neither figure in its configuration.
- An answer sets the clock and writes one console line: the server, the
  time set in UTC and how far it moved the clock, for example
  `ntp: pool.ntp.org set 2026-10-24 14:03:12 UTC, offset +1792739352.345s from the old clock`.
  No answer: `ntp: no answer from pool.ntp.org in 30000ms; clock unchanged`.
  A join that ends first: `ntp: join ended before an answer from pool.ntp.org; clock unchanged`.
- At each start the console names the slow clock the RTC timer counts:
  `clock: rtc slow clock 32k crystal, 32768.012Hz calibrated`, or as a
  warning `clock: rtc slow clock internal RC, 136012.345Hz calibrated:
  the 32k crystal did not start`.
- At each start the console says what the clock holds: `clock: not set
  (...s since 1970); file dates read 1980 until an NTP answer` after a
  power-on, or the time kept across a restart in UTC and in the zone.
- The access point (WI-FI without a home network) has no route out and
  asks no time server. A panel that only ever runs the access point keeps
  1980 dates.
- The band's clock (`04:17`) is the run's time since ARM, not the time of
  day. Run logs count their time column from the run's start, and the
  reports (ATESTnnn.TXT, LIMITnnn.TXT) carry no date: the file's stamp is
  their date.

### PANEL: Dim after

Dim after turns the backlight down when nobody touches the panel and the
bench is idle.

| Setting | Range | Default |
| --- | --- | --- |
| Dim after | 0 to 60min in steps of 5 | 0 |

- After the set minutes without a touch event, the backlight's PWM
  (pulse-width modulation) duty on GPIO32 drops from 100% to 20%. 0 never
  dims. How much light 20% duty gives is not measured.
- It dims only while the bench is idle, by the same facts as the
  screenshot's popup ([The popup](#the-popup)): SAFE with no arm waiting,
  the supply and PROG 5V off, nothing live on the servo node, no port held, no programming session, card
  job, sweep, test, limit run, ESC STICK run, update, FAULT bit or open
  log. A frame that finds any of them sets 100% at once and starts the
  minutes again. An ARMED bench or an output that is on is never behind a
  dim screen.
- FAULT 01, LINK_SILENT, alone does not count. The IOmcu reports it after
  a restart of the panel, and it stands until the next ARM, a supply's ON held
  2s or STOP's reset. Every other
  FAULT bit keeps the screen lit, with bit 01 up or not. The band's FAULT
  chip shows bit 01 as before, and the screenshot's popup still waits for
  it.
- A line on its way to the card's fault log does not count. The popup
  waits for it, so the screenshot and the line do not share the card. The
  link report writes one every 5s while the link to the IOmcu is down.
- Any touch event sets 100% and starts the minutes again.
- The press that comes down on a dim screen only wakes it. Its DOWN, MOVEs
  and UP reach no screen, so it opens, steps or switches nothing. A second
  finger that comes down while the first rests is a normal press.
- A press in a frame that finds the bench not idle is never held, even
  when the screen is still dim from the frame before: OUTPUT OFF, DISARM
  or ABORT acts at the first press.
- A press on STOP always counts: on a dim screen it stops the bench at its
  DOWN, as on a lit one, and wakes the screen. The panel's control task
  applies it before the render loop sees it.
- A contact that rested on the glass while the screen dimmed keeps its
  owner: its next MOVE or UP wakes the screen and reaches the screen it
  pressed.
- A turn of the rotary knob does not wake the screen.
- A turn, PRESS or HOLD of the M5Stack Dial wakes it and starts the minutes
  again. On an idle bench the input that woke it does nothing else; on a
  bench that is not idle, and for a HOLD on MOTOR & ESC or a SERVO screen,
  it acts as well ([Navigation and SET](Dial.md#navigation-and-set)).
- The rule is `shared/ui/frame/screen_dim.c`, held by `test_screen_dim`; the
  render loop sets the duty with `board_backlight_percent()` when it
  changes.
- The console prints the rule's state every 300 frames, 5.0s at 60.4fps
  ([Performance](Performance.md#on-the-board)):

  ```text
  I (…) rcbench: dim: after 5min awake, 37s since touch UP id 0x81 injector, PWM 100%
  ```

  The setting, dim or awake, the whole seconds since the minutes last
  started, what started them, and the duty last set. The cause is
  `start`, `touch <DOWN|MOVE|UP> id 0x<id> <glass|injector>`, `busy
  <fact>` with the popup's first fact that is not idle (`armed`, `supply`,
  `recording` and the others), or `off` for 0 minutes. A track id with bit
  0x80 set is a contact of the touch injector beside the glass.

### PANEL: the rotary knob

An MT6701 magnetic angle sensor at 0x06 controls the active bench screen's
slider: throttle on MOTOR & ESC, horn position on SERVO. It has a dedicated
bus on header P3, IO30 (SDA) and IO31 (SCL) (I2C: Inter-Integrated Circuit). Wiring:
[Building](Building.md#rotary-knob-wiring). Other screens ignore it.

| Setting | Range | Default |
| --- | --- | --- |
| Rotary knob | OFF, ON | OFF |
| Knob range | 90 to 720deg in steps of 10 | 270deg |

Knob range is the knob angle that moves the slider across its whole span.
At 270deg a quarter turn moves the throttle 33.3 points, and the horn
across a third of its travel from -travel to +travel.

- The knob changes a value by the amount turned; its absolute position does
  not set the value. A
  turn adds to the throttle or the horn's angle and stops at 0 and 100% or
  at the travel limit. Turning past an end and back moves the value from the
  end.
- It never switches to ARMED. ARM is the same hold on the same button.
- The first reading after power-up or after the sensor resumes answering
  establishes a reference without moving the slider. Reconnecting a knob
  that has turned therefore causes no jump.
- The sensor is read every 10ms, and every 100ms while it does not answer.
  A poll is three reads, 0x03, 0x04 and 0x03 again, each with a 5ms bus
  timeout; a NACK or a timeout on any counts as no answer. While the knob
  has no reference, a probe of 0x06 (the address byte alone) comes first,
  and the reads follow only when it is acknowledged. A poll whose two 0x03
  bytes differ moves nothing and keeps the reference. A high byte that
  changes and changes back between the two 0x03 reads is accepted, so one
  step of up to 64 counts (0.52% of the span at 270deg) at a slider end
  stop remains possible; how often is not measured. The sensor reports no
  magnet status over I2C, so an answer is a reading. A step of more than
  90deg between two readings counts as a glitch and is dropped.
- A finger on the throttle track or on the SERVO dial owns the value while it
  is down, and for the whole frame in which it touched the control, also when
  it lifts in that frame. On SERVO the knob does not take the horn from a running or paused
  sweep, a test run, or the open settings panel.
- A frame that lost touch events drops the knob's motion with its gestures,
  and so does a frame in which the router navigated at all, also away from
  the screen and back to it. The knob's command goes out with the next frame;
  if that frame finds lost touch events first, the command is withdrawn and
  the slider returns to its value from before the knob.
- The knob changes only the throttle or horn position. While another
  command waits for the frame (a completed switch to ARMED, a switch to SAFE, a
  peak reset, a release), the knob's motion in that frame is dropped, not
  held.
- On SERVO a turn while the bench is SAFE moves nothing and is not kept. The switch to ARMED
  sets the horn to the rest, and the next turn counts from there. A turn
  posted and not yet sent when the bench switches to SAFE or stops is withdrawn. On
  MOTOR & ESC a turn while the bench is SAFE moves nothing and is not
  kept either; the switch to SAFE returns the slider to 0%, and the next turn after
  a switch to ARMED counts from there.
- The knob's bus is the ESP32-P4's second I2C controller, and nothing else
  of the board is on it. The panel never puts the knob, or another device of
  the builder's, at 0x14 or 0x5D, the GT911 touch controller's two addresses
  on the touch bus, or at one the I2C specification reserves, 0x00 to 0x03
  and 0x78 to 0x7F. With no sensor fitted, Rotary knob ON sends one
  unacknowledged probe to 0x06 every 100ms. In the host tests' model of the
  bus that changes nothing else. On the panel it is not measured: 0x00 to
  0x07 have not been scanned on this board.
- Without a knob that answers, RUDDER shows -10us and +10us in its place:
  while Rotary knob is OFF, or ON and the last poll went unanswered
  ([Rudder deflection](Servo.md#rudder-deflection)). A sensor that answers
  with no magnet over it counts as answering, since it reports no magnet
  status: the keys stay hidden until Rotary knob is OFF.
- The knob's direction, noise and behaviour without a magnet have not been
  measured on hardware.

### PANEL: the M5Stack Dial's focus

A linked M5Stack Dial navigates the menu, SETUP, SERVO's tiles and its
OPTIONS list, OUTPUTS' board view, PLANE, WIRELESS' SEARCH, the choice
lists and the leave warning while the bench is SAFE ([Navigation and SET](Dial.md#navigation-and-set)).
A 2px ring in the accent colour marks the focused item; a detent moves it
one item and wraps at either end. PRESS taps the item, HOLD does what the
home tag does. A number the keypad takes is set by turning on its keypad:
PRESS is OK, HOLD is CANCEL. No ring shows while the Dial is OFF or not
linked, while ARMED, with the guide, the screenshot popup or a keyboard
open, and on every other screen.

### PANEL: About rcbench

![ABOUT at its top](img/setup-about.png)

About rcbench, the last row of PANEL above ADVANCED, opens ABOUT across the
body. Its column
holds 17 rows of 24px, from body y 8 to 416, and a scroll bar 56px wide at
x 960. From the top:

| Part | Rows |
| --- | --- |
| rcbench | the panel firmware's version, as UPDATES shows it; the IOmcu firmware's with its `-rcN`, once the IOmcu has named it, else `not known: no IOmcu has answered` |
| The designer | `Design: Julian Wingert`, `Implemented by Claude and Julian`, `Copyright 2026 Julian Wingert`, `RCBench@doesnt.fly` |
| LICENCES | firmware and software under the MIT License, the hardware designs in `hardware/` under CC BY-NC-SA 4.0 (`hardware/LICENSE`), the repository `github.com/subtilitas/rcbench` |
| TRADEMARKS | the referential-use notice of `NOTICE`: KST, CHASERVO and Hitec and every other name are their owners' and describe compatibility only |
| THIRD-PARTY COMPONENTS: PANEL FIRMWARE | 18 components: name and version, SPDX identifier, copyright lines |
| THIRD-PARTY COMPONENTS: IOMCU FIRMWARE | 8 components; the panel image carries the IOmcu image |
| DESIGN AND PROTOCOL REFERENCES | the LZMA specification and heeen/supvan-cups; neither firmware holds code of theirs |
| LICENCE TEXTS AND NOTICES | each component's copyright lines and licence text, the Apache License 2.0 once at the end |

![ABOUT scrolled 8 rows: the licences, the trademark notice, the first component](img/setup-about-licences.png)

[Licences](Licenses.md#where-the-notice-texts-are) counts the rows
the list gives the column. A drag on it moves it a row per
24px from where it stood at the press. A press on the bar puts the thumb's
middle under the finger, a press on the thumb takes it where it is held,
and a drag moves it: the bar's travel spans the whole column. PAGE UP and
PAGE DOWN in the footer move 17 rows and are dimmed at the first and the
last screen. BACK and the home tag return to PANEL's list at the scroll it
was left at. Every control acts on the release of a tap within 8px of its
press.

![ABOUT at its end: the last rows of the Apache License 2.0](img/setup-about-end.png)

The table and the texts are `shared/ui/setup/about_gen.c`, which
`tools/gen_licenses.py` writes from one list; [Licences](Licenses.md)
holds the same table, and `tools/gen_licenses.py --check` fails when the
screen's rows and the page differ from that list.

### SENSORS: the split pane

SENSORS groups the devices read by the IOmcu, and the panel's QR scanner.
The split view has 9 entries on the left and the selected entry's settings
on the right. The panel's
Bluetooth IMU is on WIRELESS ([WIRELESS: the IMU and the
Dial](#wireless-the-imu-and-the-dial)), in a split view of the same kind.

![SENSORS, two parts fitted](img/setup-sensors.png)

The left list has room from body y 8 to 440, 4px above the strip, for 9
entries of 220 x 48px at a 48px pitch. SENSORS fills all 9, top to bottom
SENSOR BUS, INA228, INA3221 0x40 to 0x43, AS5600, PHASE TAP and SCANNER. An entry takes touches over its 48px and
draws its card 1px in from its top and bottom, 2px between two cards. An
entry shows its name in the 12 x 24px face and its state under it in the
8 x 16px face. The selected entry has the lit fill and the accent
edge; the first entry is selected at start-up. The list on its right is 754px
wide from x 240: the keys, the value field, the keypad and the scroll bar stand
where they stand on any list, and a row's name and help have 438px, 43 cells
of the 10 x 20px face.

| Entry | State while on | Rows |
| --- | --- | --- |
| SENSOR BUS | `GPIO 16 / 17`, `NO PINS SET`, `NOT ACCEPTED BY THE IOMCU`, on the carrier `GPIO 16 / 17 SOLDERED` | 3, always |
| INA228 | a state of the table below, or `SAME ADDRESS AS INA3221` | 4 |
| INA3221 0x40 to 0x43 | a state of the table in [SENSORS: the INA3221 parts](#sensors-the-ina3221-parts) | 10 |
| AS5600 | `ON`, `NOT ACCEPTED BY THE IOMCU` | 2 |
| PHASE TAP | `ON`, `NOT ACCEPTED BY THE IOMCU` | 7 |
| SCANNER | a state of the table in [SENSORS: the QR scanner](#sensors-the-qr-scanner) | 12; 2 while off |

- An entry with an enable row shows that row alone and reads `OFF` while it is
  off. ON adds the entry's other rows under it.
- A press arms an entry and its release selects it, within 8px of the press,
  on the entry. A contact that slides further selects nothing and scrolls
  nothing. Nothing presses under the keypad.
- Each entry retains its scroll position across visits to other entries,
  tiles and categories. On reopening, the position is limited to the range
  of its displayed rows.
- A change of entry keeps what is unsaved: SAVE and the leave warning count
  every entry's changes.
- RESET names the entry, `RESET INA228`, and resets all that entry's rows,
  the hidden rows included. It stays where RESET CATEGORY stands. A flick that
  lands on it arms nothing.
- The strip's first column names the category, as on any list.

Vibration and Optical tacho have stored setting keys but no entry in this
list. No firmware function uses them; their saved values have no effect.

The knob does nothing on SETUP: the panel routes a turn to MOTOR & ESC and
SERVO only.

### SENSORS: the current monitors

The IOmcu reads I2C (Inter-Integrated Circuit) current monitors on one bus
on two of its pins: a TI INA228 in the ESC's power path, set up here, and up
to four TI INA3221 ([SENSORS: the INA3221 parts](#sensors-the-ina3221-parts)).
The rows of the SENSOR BUS and INA228 entries:

![SENSORS on the INA228](img/setup-sensors-ina228.png)

The INA228 entry reports the state held and read through SENSE
(`sense_map_link_i228()`), in the words of the [parts' table](#sensors-the-ina3221-parts):
`ONLINE`, `LOOKING FOR THE PART`, `NOT ANSWERING`, `ANOTHER ID ANSWERS`,
`NOT WRITTEN YET`, `NOT READ YET`, `NOT ACCEPTED BY THE IOMCU` for a refused
frame, refused pins or an IOmcu without the SENSE page, and `NO BUS PINS`.
`SAME ADDRESS AS INA3221` says a fitted part has its address: neither is read.

| Setting | Range | Default | |
| --- | --- | --- | --- |
| INA228 | ON, OFF | OFF | the monitor in the ESC's power path |
| INA228 address | 0x40 to 0x4F | 0x45 | the MATEK I2C-INA-BM as shipped; its solder bridges give 0x44 or 0x41 |
| INA228 shunt | 50 to 20000µΩ, 1µΩ steps | 200 | the MATEK's |
| INA228 max current | 1.0 to 300.0A, 0.1A steps | 204.8 | the current the range is set for: it chooses the ADC (analog-to-digital converter) range and nothing else. Up to 40.96mV across the shunt it takes ±40.96mV, 78.125nV a step; up to 163.84mV ±163.84mV, 312.5nV a step; past that the IOmcu refuses the pair. 300A is the bench's design maximum; the IOmcu refuses more. Its refusal of a range past 2000A full scale stays, and 300A on the smallest shunt, 50µΩ, does not reach it |
| Sensor SDA | −1, 0, 4, 6, 14, 16, 18, 20, 26 | 16 | IOmcu GPIO (general-purpose input/output). `-` and `+` step from one of these values to the next and stop at −1 and at 26. −1: the pins are not set, and no part is enabled on the page |
| Sensor SCL | SDA + 1, or −1 | 17 | the GPIO after Sensor SDA, and −1 with it. The row shows the value and has no keys |
| Range warnings | ON, OFF | ON | the band alerts `More current than the INA228 can show. Raise INA228 max current on SENSORS.` and `INA3221 0x40 CH1 shows 1.64A at most, the current is higher. Fit a smaller shunt.` ([the messages](#sensors-the-ina3221-parts)). OFF drops these two alerts and nothing else: the readings, the CLIPPED marks in plots and run logs and the clipped counts stay as they are. It keeps the key `sns_clip` and takes effect at once; a range limit that is hit while it is OFF is not said when it is switched ON again |

Each row's help gives the range compatible with the other row's value:
`Up to 300.0A on 200uΩ (163.84mV)` on INA228 max current, `Up to 800uΩ at 204.8A
(163.84mV)` on INA228 shunt. Shunt in µΩ times maximum in A is at most 163840.
Any shunt takes a maximum of at least 8.1A, at 20000µΩ; up to 546µΩ takes the
whole 300.0A. 201µΩ at 204.8A is 41.16mV and takes the wider range; lowering
the maximum to 203.7A brings it back to the narrower one. A pair past 163.84mV
is marked on both rows and said on the band: `INA228 shunt x maximum is over
163.84mV: on 1000uΩ up to 163.8A. Check SENSORS.`.

SDA and SCL are one I2C block's pair: SDA's GPIO number mod 4 is 0 or 2, and
SCL's is 1 or 3 on the same block ((GPIO / 2) mod 2). On the RP2350-CAN, whose
pins SETUP picks, Sensor SCL is the GPIO after Sensor SDA, one such pair. A
board with soldered pins holds its own pair, and the rows show it without
keys: board 4 holds SDA GPIO 4 and SCL GPIO 1. Sensor SDA takes only the pins of such a pair that
the RP2350-CAN brings out and does not reserve: GPIO 2 is left out because GPIO 3
is the heartbeat, GPIO 8 to GPIO 12 are the CAN controller's, and GPIO 22, GPIO 24 and
GPIO 28 because the module does not bring out GPIO 23, GPIO 25 and GPIO 29. The rule is
the one the IOmcu's SENSE page judges a write by
(`link_sn_pins_pair()`, `settings_sense_sda_valid()`). A pin an output, the
PD mini or the phase tap holds is offered all the same, and the IOmcu
refuses it. With Sensor SDA at −1 the panel writes ENABLE 0, SDA 0 and SCL 0
to the page.

The keypad rejects disallowed pins and replaces the range with the allowed
pins, generated from the same rule: GPIO 5 typed shows
`Allowed bus pins: 0 4 6 14 16 18 20 26`.

![GPIO 5 refused for Sensor SDA](img/setup-sda-why.png)

A pin value puts the label before the number, `GPIO 1`, in the keypad's entry, on the
row and in the question on leaving SETUP unsaved. The keypad's header gives
the range the same way, `GPIO -1 to 47`.

![The keypad of Sensor SDA, GPIO 1 typed](img/setup-sda-keypad.png)

Stored settings: the `sns_scl` key is not read. Sensor SCL is derived from
the stored Sensor SDA, and the key is saved with the derived value. A stored
Sensor SDA outside the values above loads as 16, with no alert and without
marking the settings as changed.

The bus runs at 400kHz, which is not a setting:
the IOmcu takes no other clock. A reading at the top of the INA3221's
range, 163.8mV across the shunt, is shown as clipped and never as a value.

The panel writes changes to the IOmcu's SENSE page (protocol 4.7) 500ms
after the last edit, only while the bench is SAFE. It writes only values
that differ from those held by the page: the IOmcu refuses a change while it
drives, and keeps each change in flash. It reads the page at every link-up
first, so a set-up the IOmcu already keeps is not written again. When
a monitor's own values change while both are enabled, both are switched off
on the page first and on again after, so no step on the way puts the two
parts on one address. An
IOmcu older than 4.7 is sent nothing. After a write is taken the panel
reads the IOmcu's identity again: capability bits 3 and 4 follow the
set-up, and with the INA228 enabled the MOTOR & ESC tile loses its SIMULATED
mark.

While a monitor is enabled, the panel reads SENSE's 14 read-only registers
every 50ms; while the INA3221 is, SERVO_SENSE's channel windows every
50ms, each 50ms window once. With an IOmcu of protocol 4.11 and CH1
among the INA3221's channels it also reads SERVO_WIN every 50ms, which
holds the meter channel's last four windows, and SENSE to register 31
([Link](Link.md#the-window-ring)). With an IOmcu of protocol 4.25 it reads
SENSE_WIN_A and SENSE_WIN_B on every poll, after SERVO_WIN and at most every 40ms, while a part on the page is fitted,
for the run log's columns ([TABLE](#table-and-what-the-esc-says)).

The servo rail has one meter at a time: the INA3221 channel that watches
the servo tester's target ([SENSORS](#sensors-the-ina3221-parts); on an
IOmcu older than 4.25, CH1 of the one part SENSE reads) while a fitted
part has that channel, the IOmcu speaks protocol 4.11, the IOmcu holds the
set-up, the part answers as an INA3221 on a bus that is not stuck, a window
with current samples closed in the last 200ms, its reset count stands, and
all of that has held for 1000ms; the PD mini otherwise. The SERVO screen's
CURRENT row, line and plot show the meter's reading ([Servo](#servo)); the
servo test reads the PD mini whichever it is.

The band reports each condition once, one at a time, with the most urgent
first. The next message follows no sooner than 5s later, so simultaneous
conditions are both reported. In order:

| Message | When |
| --- | --- |
| `This IOmcu cannot read the current sensors yet. Update it on UPDATES.` | a monitor is enabled and the IOmcu speaks a protocol older than 4.7; said at the link-up, and when a monitor is enabled while it answers |
| `Sensor SDA or SCL not set. Check SENSORS.` | a monitor is enabled with a pin at −1; neither is enabled on the page |
| `INA228 and INA3221 both use 0x40. Check SENSORS.` | the INA228 on the address of a fitted INA3221; neither is read |
| `Sensor pins GPIO 16/GPIO 17 rejected. Check SENSORS.` | the IOmcu refused the pins: bound to an output, held by the PD mini or the phase tap, or reserved; both monitors stay off. Shown for 30s or until tapped, once per edit |
| `INA228 shunt or maximum current rejected. Check SENSORS.` | the shunt's voltage at the max current passes 163.84mV, or the range it gives passes 2000A; the INA228 stays off |
| `INA3221 settings rejected. Check SENSORS.` | the IOmcu refused the INA3221 set-up: the SENSE_MAP map, or on an IOmcu older than 4.25 the one-part frame; the IOmcu keeps what it held |
| `INA3221 0x41 has every channel off. Check SENSORS.` | a fitted part has all three shunts at OFF; no map is written until one is on again, and the line leaves the band then |
| `The sensor bus is blocked, the panel tries to free it. If it stays, check the sensor wires.` | the IOmcu found SDA or SCL held low and clocks the bus free. A line that reads low with nothing holding it (pins with no part and no pull-up wired to them) is not this: it rises within 50µs on the IOmcu's own pad pull-up (32 to 86kΩ), and the monitors read as not answering |
| `INA228 does not answer at 0x45. Check its wires and SENSORS.` | enabled, and not answering 2.5s after its set-up was taken, or having stopped answering after it did. `but one does at 0x44. Set that address on SENSORS.` is added when the IOmcu's address scan found something where the part could be |
| `The device at 0x40 (1408h) is no INA3221 and is not used. Check the address on SENSORS.` | something answers at the part's address with another identity |
| `More current than the INA228 can show. Raise INA228 max current on SENSORS.` | the INA228 read the end of its range in the last 50ms window or since the switch to ARMED; not said with Range warnings OFF |
| `INA3221 0x40 CH1 shows 1.64A at most, the current is higher. Fit a smaller shunt.` | a channel of the part SERVO_SENSE reads hit the top of its range; the current is its full scale; not said with Range warnings OFF |
| `The IOmcu cannot save its settings, a restart loses them. Restart it, then tap SAVE.` | STATUS fault bit 6: the IOmcu saves nothing this boot, so the set-up, the bindings and the supply's wiring are lost at its restart; said once per link-up |
| `The servo current comes from the PD mini. Update the IOmcu to 0.16.0 for the INA3221.` | the INA3221 is on with CH1 and the IOmcu speaks protocol 4.7 to 4.10: it has no window ring, and the PD mini is the servo rail's meter. Said at the link-up, and when the INA3221 is switched on while it answers |
| `INA3221 has reset. Check its power supply.` | the IOmcu found the INA3221 on its power-on set-up and set it up again 1000ms later; said once per reset. The windows of those 1000ms hold no samples |

A refused set-up is not written again until it changes on SETUP. Pins that
are one I2C block's pair, refused because an output, the PD mini or the
board holds one, are offered again every 5s without another alert, so
freeing the pin on OUTPUTS or SUPPLY lets the bus open. A monitor that stops answering does not by itself switch the bench to
SAFE. The configured INA3221 current limits are separate and can trip the
bench, as described below.

A setup alert disappears as soon as its cause is resolved,
before its 30s are up: `Sensor SDA or SCL not set.` and `INA228 and
INA3221 both use 0x40.` with the edit that puts the setting right, and a
refusal once the IOmcu holds the frame as asked: at once when the value
is stepped back to the one the page still holds, otherwise when the write
of the new value is taken, 500ms after the last edit and with the bench
SAFE (`sense_link_event_stands()`). An alert that was replaced before a
frame showed it, and whose cause is over by its next turn, is not shown.
What a read said (not responding, another identity, a limit, a blocked
bus) stays for its 30s or until tapped.

#### A row the IOmcu does not hold

![SENSORS, pins the IOmcu has not taken](img/setup-unheld.png)

A warning mark on Sensor SDA, AS5600 or a phase-tap row also changes the
entry's state to `NOT ACCEPTED BY THE IOMCU`.

A row is marked when its value differs from the value held by the IOmcu's
page: its
edge and its value are drawn in the warning colour, and its help line reads
`The IOmcu did not take it: set it again.`. The panel compares the set-up it asks for
with the one the page last acknowledged or read back (`sense_link_unheld()`,
`tone_link_unheld()`). The mark covers the current monitors' rows, Sensor
SDA and Sensor SCL (one mark, the pins are one frame), AS5600, and the phase
tap's rows in two groups: Phase tap, Tap pin and the two tones, and Tap
pitch split, Tap gap and Tap min periods. SENSORS marks its rows by part
([SENSORS: the INA3221 parts](#sensors-the-ina3221-parts)).

| The mark shows | Until |
| --- | --- |
| from an edit | the write is acknowledged: 500ms after the last edit, and for the current monitors only once the bench is SAFE |
| on a value the IOmcu refused | the value is changed to one it takes; for pins held elsewhere, until the 5s retry is taken |
| on INA228 or AS5600 at ON while the page has the part off | the cause is gone: a refused frame, Sensor SDA at −1, the INA228 on a fitted INA3221's address, an IOmcu older than the part |
| after an IOmcu restart or a link-up, on what its page reads differently | the panel has written it |

Rows are not marked while no IOmcu answers or before the first page read
after link-up, because no comparison is available. AS5600 center is the
panel's own and is never marked. The alert on the band is separate and stays
as described above.

### SENSORS: the INA3221 parts

Up to four TI INA3221 three-channel current monitors can share the sensor
bus at 0x40 to 0x43. Each has an entry for its settings and for assigning
what each channel measures.

On the [rbmod carrier](Carrier.md#the-current-monitor) the board solders an
INA3221 at 0x40: 0x40 FITTED reads ON, and its three WATCHES rows read
SERVO RAIL B, SERVO RAIL A and PROG PORTS 5V. These rows have no keys and
the help line `Soldered on this board. Not editable here.`. No step
reaches the three rail options on another row or another bench.

An entry's first row:

| Setting | Range | Default | |
| --- | --- | --- | --- |
| 0x40 fitted to 0x43 fitted | ON, OFF | OFF | an INA3221 at this address. The DAOKAI module takes 0x40 with its A0 solder bridge closed to GND. As shipped all four A0 bridges are open and the address floats between 0x40 and 0x41 |

A fitted part shows nine additional rows, three per channel. An unfitted
part shows only its enable row.

| Setting | Range | Default | |
| --- | --- | --- | --- |
| 0x40 CH1 watches | NONE, OUT 1 to OUT 8, PORT 1 to 4, SUPPLY | OUT 1 for 0x40 CH1, NONE for every other channel | what the channel's shunt is in: an output channel, a programming port, or the supply rail |
| 0x40 CH1 shunt | OFF, 5.0 to 1000.0mΩ, 0.1mΩ steps | 100.0 | OFF: the channel is not read. The DAOKAI's R100 reads to 1.64A |
| 0x40 CH1 limit | OFF, 10 to 32767mA, 10mA steps on the arrows | OFF | a 50ms window whose highest current passes it is said on the band, and the bench switches to SAFE with the supply output off ([Safety, Errors](Safety.md#errors)). OFF: no limit |

The lowest channel of a fitted part with a shunt that watches SUPPLY is
ESC STICK's beep source while the phase tap does not run: its shunt has to
be in the line from the supply output to the ESC
([Stick programming](StickProgramming.md#where-the-beeps-come-from)).

A tap on a shunt's value opens the keypad ([Keys and the list](#keys-and-the-list)).
44.4mΩ from the 100.0 default is five keys, `4`, `4`, `.`, `4` and OK,
where `-` takes 556 steps. 0 is OFF; 0.1 to 4.9 is refused, and the keypad
shows `0 or 5.0 to 1000.0mΩ` in place of the range until the next key.
A LIMIT row takes 0 (OFF) or 10 to 32767mA; 1 to 9 is refused with
`0 or 10 to 32767mA`.

![The keypad of 0x40 CH1 shunt](img/setup-sensors-keypad.png)

![3mΩ refused, the reason in place of the range](img/setup-sensors-why.png)

Each entry shows the part's state below its name:

| State | When |
| --- | --- |
| `ONLINE` | the IOmcu reads the part, which answers as an INA3221 |
| `LOOKING FOR THE PART` | the set-up is taken, and the IOmcu has not found the part yet: the first 2.5s |
| `NOT ANSWERING` | nothing answers at the part's address 2.5s after the set-up was taken, or the part stopped answering |
| `ANOTHER ID ANSWERS` | something answers at the address with another identity |
| `NOT WRITTEN YET` | an edit waits: 500ms after the last edit, and only while the bench is SAFE |
| `NOT READ YET` | no IOmcu answers, or its page has not been read since the link came up |
| `NOT ACCEPTED BY THE IOMCU` | the IOmcu refused the map; it keeps the one it held |
| `EVERY CHANNEL OFF` | all three shunts of the part are OFF: no map is written |
| `INA228 AT THIS ADDRESS` | the INA228 is on at the part's address: the part is left out of the map and the INA228 off |
| `NOT READ, IOMCU < 0.22.0` | an IOmcu older than protocol 4.25 reads one part only, and not this one |
| `NO BUS PINS` | SENSOR BUS has no pin for SDA or SCL: no part is enabled |

The rows of a part refused, with every channel off, on the INA228's
address, without a sensor bus or not read by an older IOmcu are marked as a row the IOmcu does
not hold: edge and value in the warning colour, and a line in place of the
help. On an IOmcu older than 4.25 that line reads `CH1 only: update the IOmcu (0.22.0).`:

![SENSORS on an IOmcu older than 4.25](img/setup-sensors-old.png)

A LIMIT row is marked the same way while the IOmcu does not hold its
limit: from the edit to the write taken, after a refused write or a
refused page with `The IOmcu did not take it: set it again.`, and on an IOmcu older than 4.27, for every
limit that is not OFF, with `No limit checked: update the IOmcu (0.22.0)`:

![A limit on an IOmcu older than 4.27](img/setup-sensors-limit.png)

The panel writes the limits to the IOmcu's SENSE_LIMIT page (protocol
4.27) in one write of 12 registers, LIMIT_MA in mA, 500ms after the last
edit, in any bench state, and only where the page holds something else. It
reads the page whole at every link-up. While the page holds a limit that
is not OFF, it reads OVER and OVER_COUNT every 200ms, armed or not; that
read clears OVER on the IOmcu. The IOmcu judges each channel's 50ms
window once as it closes: over when the window's highest current is above
the limit, or when a sample read the top of the range and that top is
above it ([Link](LinkSensors.md#sense_limit)). Before it writes new
limits over held ones, the panel reads OVER once, so a window judged under
the old limit is said with the old limit. The band reports these events at most once every 5s, and at most once
every 30s for a channel that continues to exceed its limit. Channels over at the same time take turns, starting after the
channel said last: with all 12 over, each is said within 12 alerts, 60s.

| Band | When |
| --- | --- |
| `INA3221 0x41 CH2 (PORT 1) went over its limit of 0.80A. Check the load.` | a window of the channel passed its limit since the last read; the target in brackets is what the channel watches, none for NONE; the limit is the one the window was judged by |
| `An INA3221 channel went over its limit, which one is not known. Check the loads.` | OVER_COUNT moved with no OVER bit: the reply that carried the bits did not arrive. A reply that does not arrive takes the link down, so this is said after the read at the next link-up. A count of 0 there is an IOmcu that started again and is not said |
| `INA3221 limits rejected. Check SENSORS.` | the IOmcu refused the write; it keeps the limits it held, and the panel does not write again until a limit changes. Also an IOmcu that names protocol 4.27 or later and answers the page with BAD_PAGE: the panel sends the page nothing more until the next link-up |

OVER bits the IOmcu holds from before the link came up, also those of an
IOmcu that started again, are said by channel at the first read.

Reading OVER with any bit set triggers a trip: the bench switches to SAFE
and every output goes off ([Safety](Safety.md#errors)).
The panel also writes one INFO line a channel to the console, tag
`rcbench`, in English:

```
I (123456) rcbench: INA3221 0x40 CH1 (PORT 1) over its limit of 0.010A: highest window read 0.153A
```

The reading is the highest current in that channel's windows read through
SENSE_WIN_A or SENSE_WIN_B since the preceding poll of OVER, shown to
0.001A. This is the type of value the IOmcu compares with the limit. The limit is the one the trip was judged
by, also when a new limit is written in the same poll. A window that closed after the panel's
last read of its page is not in it, so the figure can be under the limit.
`no window read` stands in its place where the panel read none. A channel
that stays over writes its line at every read of OVER, every 200ms, while
the band says it once every 30s.

The panel writes the map to the IOmcu's SENSE_MAP page (protocol 4.25) in
one write of 26 registers: the parts fitted, the channel read at 1kHz,
the twelve shunts and what each channel watches. As for SENSE it reads the
page first at every link-up, writes 500ms after the last edit and only
while the bench is SAFE, and writes nothing the page holds. A refused map is
not written again until it changes. While a part is fitted the panel reads
the parts' IDs and states every 500ms. A part that stops answering, or
that answers as something else, is said on the band once, as the INA228;
the part SENSE reports on (below) is said by SENSE's own reads.

The channel read at 1kHz, whose windows the servo test and the SERVO
screen use, is the lowest channel with a shunt on a fitted part that
watches the servo tester's target: an output, OUT 1 to OUT 8, while the
target is OUTPUTS, and PORT n while it is programming port n. Every other
channel with a shunt is read in turn, one a millisecond: 90.9Hz each with
eleven ([Link](Link.md)).

On an IOmcu older than 4.25 the servo test and the SERVO screen take the
INA3221 as the servo rail's meter only while that channel is CH1 of its
part: that IOmcu reads CH1 at 1kHz. With it on CH2 or CH3 the rail's meter
is the PD mini there.

An IOmcu older than 4.25 has no SENSE_MAP and reads one INA3221 from
SENSE: the part of the channel read at 1kHz, else the lowest fitted part,
with its CH1 shunt (or its first one that is not OFF) and the channels on
that shunt. SENSE carries one shunt for every channel it reads, so a channel
on another shunt is not read.

With the map active, the IOmcu mirrors its INA3221 address, shunt and
channels in SENSE. The panel does not write those fields.

Stored settings: a panel updated from 0.21 has no SENSORS keys. Each one
it lacks is taken at start-up from the four INA3221 settings 0.21 kept:
the part at the old address fitted when the INA3221 was ON, its CH1 on the
old shunt, CH2 and CH3 on it with CH1+2+3 and OFF with CH1, and its CH1
watching PORT 1 when the servo tester's target was the programming port,
OUT 1 otherwise; every other channel 100.0mΩ and NONE; every limit OFF.
The old settings
stay stored, unchanged, so a panel taken back to 0.21 finds its set-up. The
next SAVE writes every SENSORS key.

### SENSORS: the output encoder

An ams OSRAM AS5600 magnetic angle sensor on the servo's output shaft, on the
sensor bus beside the monitors, at its fixed address 0x36 (protocol 4.9):

| Setting | Range | Default | |
| --- | --- | --- | --- |
| AS5600 | ON, OFF | OFF | the output encoder; it takes the sensor bus's SDA and SCL above, and needs both pins set |
| AS5600 center | 0 to 4095, 1 count steps | 0 | the sensor's 12-bit count with the servo at its neutral; 4096 counts a turn, 0.0879 degrees a count. The SERVO screen's ENC CENTER and LIVE's ZERO set it from the live reading |

The panel writes the enable bit with the rest of the bus frame, 500ms after
the last edit and only while the bench is SAFE, to an IOmcu that
names protocol 4.9; an older one is sent nothing. While the encoder is
enabled it reads SENSE's registers 12 to 31 every 40ms. The band says, each
once and one at a time like the monitors':

| Message | When |
| --- | --- |
| `This IOmcu cannot read the AS5600 yet. Update it on UPDATES (0.15.0 or later).` | the encoder is enabled and the IOmcu speaks a protocol older than 4.9; said at the link-up, and when the encoder is enabled while it answers |
| `The AS5600 does not answer at 0x36. Check its wires, or switch it off on SENSORS.` | enabled, and not answering 2.5s after its set-up was taken, or having stopped answering after it did; also when something at 0x36 gives a STATUS no AS5600 gives, ML and MH both set. The band takes it back with the first read that finds the part answering |
| `AS5600 detects no magnet. Check the magnet on the servo horn shaft.` | it answers, an angle has been read, and STATUS MD (magnet detected) is clear. The count is no angle: MEASURED shows `---`, ENC CENTER sets nothing, and a run logs and judges no angle |
| `AS5600: magnetic field too weak. Move the magnet closer.` | STATUS MD and ML are set. The angle is used; the sensor's datasheet specifies its noise for 30 to 90 mT only |
| `AS5600: magnetic field too strong. Move the magnet farther away.` | STATUS MD and MH are set. The angle is used, as with ML |

A magnet message is reported once while the sensor's STATUS bits MD, ML
and MH remain unchanged. Rewriting the setup after an edit to another
SENSORS row does not repeat it. It is said again when one of the bits changes (a weak
magnet that goes missing, a missing one that comes back weak, a weak one
that reads strong), when the field read right in between, when the sensor
was said not to answer, after the sensor was switched off, and after a
link-up. The angle stops when MD
clears and returns when it is set again. The sensor's
DIR pin sets the direction its count rises in; the panel takes the count to
rise with the servo's pulse width.

### SENSORS: the phase tap

![SENSORS, the phase tap](img/setup-tap.png)

The phase tap detects an ESC's beeps on one motor phase. One IOmcu
GPIO reads the phase through a series resistor and a zener clamp; the
IOmcu times the pin's edges and reports each beep's length and pitch.
The [bench configurator](https://subtilitas.github.io/rcbench/#v=1&f=tap)
lists the parts and draws the wiring: 4.7kΩ in series from the phase to
the pin, a 3.0V zener diode from the pin to GND, cathode at the pin, and
an 8.2kΩ pull-down from the pin to GND. On
the [rbmod carrier](Carrier.md#pins) the pin is GPIO 22 on connector J9. The tap is an input and drives nothing. The IOmcu accepts changes in
either the ARMED or SAFE state. Its rows:

| Setting | Range | Default | |
| --- | --- | --- | --- |
| Phase tap | ON, OFF | OFF | the capture runs on the IOmcu |
| Tap pin | 0, 1, 2, 4 to 7, 13 to 22 | 22 | IOmcu GPIO; GPIO 22 is pad 29. The keypad and the keys offer the pins the RP2350-CAN brings out and does not reserve, less the ADC (analog-to-digital converter) pins GPIO 26 to GPIO 29: GPIO 3 is the heartbeat, GPIO 8 to GPIO 12 are the CAN controller's, and the module does not bring out GPIO 23 to GPIO 25 and GPIO 29. Refused by the IOmcu: a pin bound to an output; a pin the SENSE or SUPPLY page holds |
| Tap lowest tone | 50 to 2000Hz, 10Hz steps | 400 | a tone below it is not a beep |
| Tap highest tone | 100 to 6900Hz, 50Hz steps | 6500 | above the lowest tone |
| Tap pitch split | 0 to 50%, 1% steps | 8 | a pitch change this large starts a new beep with no silence between; 0 splits on silence only |
| Tap gap | 1 to 100ms | 3 | the silence that ends a beep; at least one period of the lowest tone, so 20ms at 50Hz |
| Tap min periods | 1 to 64 | 3 | the tone periods that make a beep |

The panel writes the set-up to the IOmcu's TONE page (protocol 4.8)
500ms after the last edit, and only what differs from what the page holds:
the IOmcu keeps each change in flash. It reads the page at every
link-up first. The set-up goes in two frames, the pin and the tone range,
then the split, the gap and the periods. When both change, the one that
leaves the page a valid set-up goes first: a lower tone with a gap shorter
than its period is refused, so the gap is written before the tone goes down
and after it goes up. Switching the tap off writes the first frame with
the values the page holds and the tap disabled, whatever range is asked, so
a range the page would refuse cannot keep the tap running; the range
follows in a frame of its own. Until the page holds the tap off the screen
shows `WAITING`, not off. If a setup saved in flash encounters a busy pin at IOmcu startup, the panel
retries it every 5s without another message while the page reports that
the pin was refused. A change of ENABLE or of the pin
empties the IOmcu's ring and the panel takes its place at the newest
beep number, so none is read twice and none counted as missed; a change
of the range or of the other values leaves the ring and the numbering
alone. An IOmcu older than 4.8 is sent nothing.

While the page holds the tap on, the panel reads its 16 read-only registers
every 50ms: the flags, the last 8ms window's pitch, the number of the
newest beep and the counts of beeps lost and lows ignored. Status flags indicating that the tap is running are trusted only while
its window number advances: the
IOmcu closes a window every 8ms, so a number that has stood for
1.5s (`TONE_LINK_WINDOW_STALE_MS`) is a capture that stopped while the
page still answers, and the screen shows `WAITING` as for a read older
than 500ms. It takes the
beeps one by one by number. The IOmcu keeps the last 64 beeps,
numbered 1 to 65535 and then 1 again, and a read does not remove one, so a
reply lost on the link loses no beep. A beep that left the ring before it
was read, or that the ring moved past while the panel was more than 64
behind, is counted as missed. The panel retains the last 8 beeps for display; ESC STICK's run page shows
4 of them ([ESC STICK](#esc-stick)).

The band says what the tap reports, each once and one at a time, as for the
current monitors:

| Message | When |
| --- | --- |
| `This IOmcu cannot read the phase tap yet. Update it on UPDATES.` | the tap is enabled and the IOmcu speaks a protocol older than 4.8; said at the link-up, and when the tap is enabled while it answers |
| `Phase tap on GPIO 22, 400 to 6500Hz rejected. Check SENSORS.` | the IOmcu refused the first frame: the pin is not allowed, the tone range is not one it takes (the highest tone not above the lowest, or the gap shorter than the lowest tone's period), or it runs no capture since its boot (core 1 not started). A pin that an output, the sensor bus, the PD mini or a programming port holds is refused as busy (BUSY, protocol 4.17): offered again every 5s without another message, so freeing the pin lets the tap start. Any other refusal is written again only after the next change on SETUP SENSORS or link-up. From a 4.16 or older IOmcu, which says BAD_VALUE for both, the frame is offered again every 5s when its tone range and gap are valid ([Link](Link.md#a-busy-pin-on-the-phase-tap)) |
| `Phase tap split, gap or periods rejected. Check SENSORS.` | the IOmcu refused the second frame; not written again until a value changes |
| `The phase tap does not run: GPIO 22 is in use. Choose another Tap pin on SENSORS.` | the IOmcu reports the pin refused, for one of two causes. A set-up it kept in flash met a binding at its boot: the first frame is offered again every 5s without another message, so freeing the pin lets the tap start. The IOmcu runs no capture since its boot (core 1 not started, protocol 4.17): no pin is bound and freeing one changes nothing. The next offer of the first frame is refused with BAD_VALUE without another message, and the frame is not offered again until the next change on SETUP SENSORS or link-up; only a restart of the IOmcu lets the tap run. The band says `Phase tap on GPIO 22, 400 to 6500Hz rejected. Check SENSORS.` only for a set-up other than the one the IOmcu kept, written at link-up before the first status read or less than 5s after the pin was first reported not free or last offered; a change made later goes out as a quiet offer |
| `The phase tap got too many edges, beeps are missing. Check its wire and Tap gap.` | the IOmcu's capture ring or FIFO (first in, first out buffer) overran since the tap was enabled; the beep under way was cut |

The three alerts about the set-up (the first frame rejected, the second
frame rejected, the pin in use) leave the band as soon as the cause is
over, before their 30s are up (`tone_link_event_stands()`): a refused frame
once the IOmcu holds it as asked, at once when the value is stepped back to
the one the page still holds, otherwise when the write of the new value is
taken 500ms after the last edit; a pin in use once a status read shows the
pin taken, or once the tap is switched off and the page holds it off. Tap gap
2ms with Tap lowest tone at 400Hz is refused by design: the gap has to be
at least one period of the lowest tone, 2.5ms at 400Hz
(`tone_init()`, `protocols/phase_tap/tone.c`).

### SENSORS: the QR scanner

![SENSORS, the scanner READY with a line taken](img/setup-scanner-ready.png)

SCANNER is the GM861S module on the panel's header P3: UART1 (universal
asynchronous receiver-transmitter), TX IO4, RX IO5, 3V3 and GND
([wiring](Building.md#qr-scanner-wiring)). Every feature works without a
scanner: the servo id is typed on the SERVO ID row. The page's row
`Without a scanner` says so, ON or OFF.

| Row | Kind | Content |
| --- | --- | --- |
| Scanner | setting, ON or OFF, default OFF | OFF: UART1 is not installed, IO4 and IO5 stay inputs, and the page lists this row and `Without a scanner` |
| Read mode | setting, SENSING or CONTINUOUS | SENSING reads when the picture changes; CONTINUOUS keeps the light on and reads every 1.0s. Written to the module at once |
| Without a scanner | text | the servo id is typed on SERVO ID |
| State | text | the state and the rate, `READY 9600`; in NO ANSWER after a refused zone, the zone, `NO ANSWER 0x000D` |
| Last scan | text | the last line, its first 13 characters, and its age in s |
| Taken as | text | `SERVO`, `NOT A SERVO ID`, `CODE TOO LONG`, `REFUSED: RUN`; during TEST `TEST: OK`, `TEST: NOT AN ID`, `TEST: TOO LONG`, `TEST: RUN` |
| Counts | text | lines, noise, partial, long, bad CRC (cyclic redundancy check) |
| Active servo | choice list: NONE | NONE clears the active servo; refused during a run with `RUN IN PROGRESS: THE SERVO STAYS UNTIL THE RUN ENDS.` |
| Test | key | 30s in which a scanned line shows on this page and leaves the active servo as it is; the value counts the seconds down |
| Check again | key | reads the module's zones and writes back what differs; ends the hold on a zone the module refused |
| Show setup code | key | opens SETUP CODE |
| Factory reset | key | opens SETUP CODE, whose 2s hold sends the factory reset |

| State | Ink | Meaning |
| --- | --- | --- |
| `OFF` | dim | the Scanner row is OFF |
| `NOT CONNECTED` | dim | IO5 reads low against its pull-down for 200ms: no module; tried again every 5s |
| `NO ANSWER` | dim | IO5 idles high and no rate of 8 answers; or a zone reads back wrong after 2 passes |
| `USB OUTPUT` | dim | the module answers and sends as a USB keyboard; the bench writes serial output |
| `SETTING` | dim | the bench writes the zones that differ and saves them |
| `READY` | green | the zones read back as wanted; a heartbeat every 10s |
| `LOST` | dim | 3 heartbeats without an answer; the sequence starts again |

No state is a fault: none raises an alert, sets a fault bit or blocks a
screen.

![SENSORS, nothing on header P3](img/setup-scanner-not-connected.png)

![SENSORS, a module that answers at no rate](img/setup-scanner-no-answer.png)

SETUP CODE shows the module's "Serial Output" setup code, from page 15 of
the GM861 manual, at 12px a module: 252px, with 48px of white around it.
It brings a module that sends as a USB keyboard back to its UART. Beside it
stand 3 steps, the state, `HOLD 2s: FACTORY RESET` and BACK. The hold takes
a press while the Scanner row is ON and sends zone 0x00D9 = 0x50, after
which the sequence starts from its probe. A release before 2s sends
nothing and shows `Hold 2s to reset the scanner to its factory settings.`
BACK returns to SENSORS on SCANNER.

![SETUP CODE](img/setup-scanner-setup-code.png)

An id is typed without a scanner with TYPE ID in the SERVO ID row on SERVO;
Active servo's list offers NONE alone.

### The Bluetooth IMU

![WIRELESS on the IMU entry, connected at 50Hz with ZERO taken](img/setup-wireless-imu.png)

The WitMotion BWT901CL angle sensor connects to the panel over Bluetooth
LE through the board's ESP32-C6 ([The Bluetooth IMU](IMU.md)); the first
IMU ON starts Bluetooth LE. SETUP > WIRELESS' IMU entry holds all of it:
the scan and the bind, the live values, ZERO, CLEAR ZERO, the
calibration's 2s hold and the settings. With the IMU off the entry shows
IMU and ANGLE SOURCE; on, 18 rows more, 19 while Last error shows, and
the heading ADVANCED over Frames, C6 version and the settings from IMU rate
on:

| Row | Value | What it does |
| --- | --- | --- |
| Scan for sensor | `SCAN`, `STARTING BLUETOOTH`, `SCANNING`, `FOUND n`, `NONE FOUND`, `STOPPED BY ARM` | a tap opens SEARCH ([WIRELESS: SEARCH](#wireless-search)) and asks a scan of 10s. While Bluetooth LE starts the scan waits for it and goes out once it runs. While ARMED the band reads `NO IMU SCAN WHILE ARMED: SWITCH TO SAFE FIRST`; while a scan runs `A SCAN IS RUNNING: IT ENDS WITHIN 10s`; with no Bluetooth on the C6 or a C6 that failed `NO SENSOR SCAN, BLUETOOTH IS NOT READY: WAIT, OR RESTART THE PANEL`. SEARCH opens in each case |
| Bound sensor | the bound sensor's name, else its address, else `NONE` | a tap opens SEARCH on the last scan's list, without a scan |
| Last error | | only while the last scan, connect or write failed: the error in the help line, in the warning colour ([The Bluetooth IMU](IMU.md)) |
| Angle X, Angle Y, Angle Z | `+12.30°`, `---` without a reading | the angles from the zero through IMU filter, 0.01°. The axis IMU axis names reads `Angle X: read by runs` |
| Sensor battery | `3.95V`, `---` above 6.0V or without one | the sensor's battery from its 0x52 frame |
| Zero | | a tap takes the current angles as the zero; locked without a reading, `NO ANGLE YET: WAIT, OR SWITCH IT ON` |
| Clear zero | | a tap forgets the zero; locked while none is set, `NO ZERO SET: NOTHING TO CLEAR` |
| Calibrate | `HOLD 2s: CALIBRATE`, a button of 278 x 48px at the row's right | a 2s hold starts the accelerometer's calibration of 3s; released before 2000ms the band reads `Hold 2s to calibrate the accelerometer.`. Locked while the sensor sends no frames, `THE SENSOR IS SILENT: SWITCH IT OFF AND ON`, and while it runs, `KEEP IT STILL AND LEVEL FOR 3s` counting down. The band reads `ACCELEROMETER CALIBRATED AND SAVED` at its end, or the alert `CALIBRATION ENDED WITHOUT FRAMES: TRY AGAIN` or `CALIBRATION NOT SAVED IN THE SENSOR: CALIBRATE AGAIN` |
| Frames | `RATE 50.0Hz  AGE 20ms`, `RATE 0.0Hz  NO ANGLE` | the angle frames of the last second and the age of the newest |
| C6 version | `2.13.0`, `---` | the ESP32-C6's firmware |

The settings follow: IMU axis (X, Y, Z), IMU sign (+, -), IMU rate (10,
20, 50, 100 or 200Hz, 50Hz by default), IMU algorithm (6-AXIS or
9-AXIS), IMU filter, IMU settling time and IMU precision. ZERO and CLEAR
ZERO drop RUDDER's zero and MAX taken on the IMU. The reading is stale
300ms after the last angle frame, the dropout allowance of a run
([Servo procedures](Servo.md)).

A new reading repaints the value box of each of Angle X, Angle Y, Angle
Z, Frames and Sensor battery whose text changed, 278 x 24px each; the
age on Frames counts on 10 times a second between readings. A change of
the link, the scan, the bind or the calibration repaints the list, and
so does a reading that comes or goes and a zero taken or cleared, which
lock or free ZERO and CLEAR ZERO. The fill of CALIBRATE's hold repaints
its button alone. Last error moves the rows under it: a press held on
any row of the list when it comes or goes ends without acting, and an
open choice list closes.

![The same at ZERO, CLEAR ZERO and CALIBRATE](img/setup-wireless-imu-cal.png)

![The rows under ADVANCED](img/setup-wireless-imu-adv.png)

![No sensor bound after a scan that found none](img/setup-wireless-imu-error.png)

### WIRELESS: the IMU and the Dial

WIRELESS holds the panel's Bluetooth LE devices in a split view of
SENSORS' kind: 7 entries on the left, IMU, DIAL, BALANCE NODE, PRINTER,
ANGLE NODE, SERVO NODE and POWER NODE, each with its name and its state, and the
selected entry's rows on the right. The first IMU ON, Dial ON, Power node
ON, Balance node ON, Angle node ON or Servo node ON starts Bluetooth LE
until the panel restarts.

| Entry | State while on | Rows |
| --- | --- | --- |
| IMU | `STARTING BLUETOOTH`, `NO BLUETOOTH ON C6`, `C6 FAILED: RESTART`, `BLUETOOTH OFF: C6 FAILED`, `NO SENSOR BOUND`, `SCANNING`, `CONNECTING`, `BOUND`, `CONNECTED 50Hz`, `NO FRAMES` ([The Bluetooth IMU](#the-bluetooth-imu)) | 2 while off: IMU and ANGLE SOURCE; 20 while on, 21 with LAST ERROR |
| DIAL | `STARTING BLUETOOTH`, `NO BLUETOOTH ON C6`, `C6 FAILED: RESTART`, `BLUETOOTH OFF: C6 FAILED`, `NO DIAL BOUND`, `SCANNING`, `CONNECTING`, `BOUND: NOT A DIAL`, `CONNECTED, NO EVENT`, `OTHER PROTOCOL n`, `CONNECTED`, `DEGRADED`, `DIAL LOST` | 1 while off; 7 while on |
| BALANCE NODE | `STARTING BLUETOOTH`, `NO BLUETOOTH ON C6`, `C6 FAILED: RESTART`, `BLUETOOTH OFF: C6 FAILED`, `NO NODE BOUND`, `SCANNING`, `CONNECTING`, `BOUND: NOT A NODE`, `CONNECTED, READING INFO`, `ROLE r, PROTOCOL p`, `CONNECTED, NO REPORT`, `REPORTING` | 1 while off; 7 while on |
| PRINTER | `NOT BOUND`, the bound printer's name while idle, `SCANNING`, `LINK UP`, a request's phase or its result ([WIRELESS: the label printer](#wireless-the-label-printer)) | 8 |
| ANGLE NODE | `STARTING BLUETOOTH`, `NO BLUETOOTH ON C6`, `C6 FAILED: RESTART`, `BLUETOOTH OFF: C6 FAILED`, `NO NODE BOUND`, `SCANNING`, `CONNECTING`, `BOUND: NOT A NODE`, `CONNECTED, READING INFO`, `ROLE r, PROTOCOL p`, `BOARD b: NO ANGLE NODE`, `CONNECTED, NO ANGLE`, `SENDING ANGLES` ([WIRELESS: the angle node](#wireless-the-angle-node)) | 1 while off; 17 while on |
| SERVO NODE | `STARTING BLUETOOTH`, `NO BLUETOOTH ON C6`, `C6 FAILED: RESTART`, `BLUETOOTH OFF: C6 FAILED`, `NO NODE BOUND`, `SCANNING`, `CONNECTING`, `TAKEN BY ANOTHER DEVICE`, `BOUND: NOT A NODE`, `CONNECTED, READING INFO`, `ROLE r, PROTOCOL p`, `BOARD b: NO SERVO NODE`, `CONNECTED, NO STATE`, `ARMED`, `RAIL ON`, `PORTS ON`, `LINKED`, `STANDALONE`, `PANEL LOST`, `STOP` ([WIRELESS: the servo node](#wireless-the-servo-node)) | 1 while off; 15 while on, 16 while a pairing shows its number |
| POWER NODE | `STARTING BLUETOOTH`, `NO BLUETOOTH ON C6`, `C6 FAILED: RESTART`, `BLUETOOTH OFF: C6 FAILED`, `NO NODE BOUND`, `SCANNING`, `CONNECTING`, `NOT A POWER NODE`, `CONNECTED, NO READING`, `OTHER PROTOCOL n`, `INA228 SET-UP REFUSED`, `NO INA228 ON THE NODE`, `NODE SETTING UNREADABLE`, `CONNECTED`, `NO READING FOR 300ms`, `NODE LOST` ([WIRELESS: the power node](#wireless-the-power-node)) | 2 while off: Power node and INA228 SOURCE; 11 while on |

![WIRELESS on the DIAL entry](img/setup-wireless-dial.png)

![WIRELESS on the DIAL entry with a Guition K518 on a low cell](img/setup-wireless-dial-k518.png)

The DIAL entry's rows ([The M5Stack Dial](Dial.md#the-panel)):

| Row | Values | Default | What it does |
| --- | --- | --- | --- |
| Dial | ON, OFF | OFF | the link to the bound Dial; OFF ends it without an error |
| Scan for Dial | `SCAN`, `SCANNING`, `FOUND n`, `NONE FOUND`, `STOPPED BY ARM` | | a tap opens SEARCH ([WIRELESS: SEARCH](#wireless-search)) and scans 10s; a switch to ARMED stops the scan; while ARMED it scans nothing and the band reads `NO DIAL SCAN WHILE ARMED: SWITCH TO SAFE FIRST`; while a scan runs it starts none and the band reads `A SCAN IS RUNNING: IT ENDS WITHIN 10s`; before Bluetooth LE runs, `NO DIAL SCAN, BLUETOOTH IS NOT READY: WAIT, OR RESTART THE PANEL`. SEARCH opens in each case |
| Bound Dial | the bound Dial's name, else its address, else `NONE` | `NONE` | a tap opens SEARCH on the last scan's list, without a scan |
| Dial model | `M5STACK DIAL`, `GUITION K518`, `NOT LINKED` | | the board the linked Dial's INFO names; read only |
| Dial battery | `3.92V`, `LOW 3.45V` (STATUS bit4), `EMPTY 3.33V` (bit5), `USB`, `NOT MEASURED`, `NOT LINKED` | | the cell from the Dial's STATUS, read after INFO and every 5s while linked, every 2s on a low cell; `USB` while USB powers it, `NOT MEASURED` for a Dial that has no reading (the M5Stack Dial); read only |
| Dial step, throttle | 0.5%, 1%, 2%, 5% | 1% | the throttle a detent moves on MOTOR & ESC |
| Dial step, servo | 0.5°, 1°, 2°, 5° | 1° | the horn angle a detent moves on SERVO |

RESET DIAL sets Dial back to OFF and the steps to 1% and 1°; the bound Dial
stays. The band shows `NOTHING FROM THE DIAL FOR 500ms: MOVE IT CLOSER` when a linked Dial
goes quiet, `DIAL LOST` when it is lost while SAFE, and
`DIAL LOST WHILE ARMED: SAFE, ALL OUTPUTS OFF. MOVE IT CLOSER, HOLD ARM AGAIN` for the error
while ARMED.

### WIRELESS: the power node

![WIRELESS on the POWER NODE entry](img/setup-wireless-pnode.png)

The POWER NODE entry connects the INA228 power node
([Sensor nodes](Nodes.md#the-panel)) and says whose INA228 feeds MOTOR &
ESC's voltage, current, power and totals.

| Row | Values | Default | What it does |
| --- | --- | --- | --- |
| Power node | ON, OFF | OFF | the link to the bound node; OFF ends it without an error |
| INA228 source | WIRED, NODE | WIRED | WIRED: the IOmcu's INA228 on SENSORS; NODE: the power node's readings. Shown while the node is off too, so the source can go back to WIRED without switching the node on |
| Scan for node | `SCAN`, `SCANNING`, `FOUND n`, `NONE FOUND`, `STOPPED BY ARM` | | a tap opens SEARCH ([WIRELESS: SEARCH](#wireless-search)) and scans 10s for power nodes; a switch to ARMED stops the scan; while ARMED it scans nothing and the band reads `NO NODE SCAN WHILE ARMED: SWITCH TO SAFE FIRST`; before Bluetooth LE runs, `NO NODE SCAN, BLUETOOTH IS NOT READY: WAIT, OR RESTART THE PANEL`; while a scan runs, `A SCAN IS RUNNING: IT ENDS WITHIN 10s`. SEARCH opens in each case. A balance node is not listed |
| Bound node | the bound node's name, else its address, else `NONE` | `NONE` | a tap opens SEARCH on the last scan's list, without a scan |
| Node name | the node's name, `OLD FIRMWARE`, `NOT LINKED` | | a tap opens the name keyboard; OK writes NAME to the node while SAFE ([The nodes' own settings](Nodes-setup.md#the-settings-over-the-link)) |
| Node role | `POWER NODE`, `BALANCE NODE`, `ANGLE NODE`, `OLD FIRMWARE`, `NOT LINKED` | | the role the node runs; a tap lists the roles its image runs while SAFE, a pick writes ROLE and the node restarts in it and moves to that role's entry ([The role](Nodes-setup.md#the-role)) |
| Node battery | `3.92V`, `LOW 3.41V`, `NO CELL`, `READ FAILED`, `NOT LINKED` | | the cell voltage of the node's last STATUS, sent every 1000ms; `LOW` under 3.5V, `NO CELL` on USB alone |
| Node INA228 | `0x45, 200uΩ 204A`, `NOT FOUND`, `SHUNT NOT READABLE`, `ADDRESS UNREADABLE`, `NOT READABLE` | | the address, the shunt and the full scale of the part the node reads |
| INA228 address | `AUTO`, `0x40` to `0x4F`, `NOT READABLE`, `OLD FIRMWARE`, `NOT LINKED` | `AUTO` | `<` and `>` step it; each step writes I228 to the node while SAFE |
| Node shunt | 50 to 10000uΩ | 200uΩ | the shunt of the node's INA228, kept in step with the node's own value ([The nodes' own settings](Nodes-setup.md#the-settings-over-the-link)) |
| Node range | `AUTO`, `FINE`, `COARSE`, `OLD FIRMWARE`, `NOT LINKED` | `AUTO` | the INA228's range, FINE 40.96mV or COARSE 163.84mV; `<` and `>` step it while SAFE ([The INA228 range](Nodes-setup.md#the-ina228-range)) |

RESET POWER NODE sets Power node back to OFF, INA228 source to WIRED and
Node shunt to 200uΩ; the bound node stays. The signal strength of a linked node is not shown:
its STATUS carries none, and the found list's dBm are the scan's.

With INA228 source on NODE:

- The node's readings replace the INA228 figures while the IOmcu link is
  up: `ina voltage`, `ina current` and the log's `source` column read
  `node`. The ESC's own telemetry stays beside them.
- A reading older than 300ms is none: voltage, current and power show as
  not measured.
- An ARM of MOTOR & ESC or ESC STICK is refused while Power node is OFF
  or no reading came in the last 100ms; the band reads `No ARM: no power node readings. Connect the node, or set INA228 source to WIRED.`
  When the node cannot read its shunt or its INA228's address, it reads `No ARM: the power node cannot read a setting. Set its INA228 address again under WIRELESS.`
  and the entry `NODE SETTING UNREADABLE` ([A shunt or address that cannot be
  read](Nodes-setup.md#a-shunt-or-address-that-cannot-be-read)). SERVO's and OUTPUTS' arms read no INA228 and are not refused.
- A MOTOR & ESC or ESC STICK run counts on the node. A gap without a
  reading of up to 300ms rides, once in 10s. A longer gap, or a second one
  within 10s of the first's start, is an error: SAFE, every output off, and
  the band reads
  `POWER NODE LOST WHILE ARMED: SAFE, ALL OUTPUTS OFF. MOVE IT CLOSER, HOLD ARM AGAIN`.
  A SERVO or OUTPUTS run does not end on the node.
- INA228 source does not change while ARMED: its row has no keys, and a
  press on it reads `Set on a SAFE bench only` on the band.
- The node's readings feed no protection: the IOmcu's current limit and the
  panel's trips read their own sensors.

The band shows `POWER NODE, NO READING FOR 300ms: MOVE IT CLOSER` when a linked node stops
sending readings, and `POWER NODE LOST: SWITCH IT ON, OR MOVE IT CLOSER` when the link drops while SAFE.

A node whose PWR key is held 10s (the 1.85 board in the POWER role) asks
to be forgotten (`RCNODE_ST_UNBIND` in its STATUS): the panel unbinds it
as Bound node's own unbind does and saves the cleared bind. The balance
node's controller takes the same flag.

### WIRELESS: the balance node

![WIRELESS on the BALANCE NODE entry](img/setup-wireless-bal.png)

The BALANCE NODE entry's rows ([Balancing](Balance.md#measuring-with-the-balance-node)):

| Row | Values | Default | What it does |
| --- | --- | --- | --- |
| Balance node | ON, OFF | OFF | the link to the bound node; OFF ends it, and its loss is no error: the node measures and drives nothing |
| Scan for node | `SCAN`, `SCANNING`, `FOUND n`, `NONE FOUND`, `STOPPED BY ARM` | | a tap opens SEARCH ([WIRELESS: SEARCH](#wireless-search)) and scans 10s for nodes that advertise the balance role; a switch to ARMED stops the scan; while ARMED it scans nothing and the band reads `NO NODE SCAN WHILE ARMED: SWITCH TO SAFE FIRST`; before Bluetooth LE runs, `NO NODE SCAN, BLUETOOTH IS NOT READY: WAIT, OR RESTART THE PANEL`; while a scan runs, `A SCAN IS RUNNING: IT ENDS WITHIN 10s`. SEARCH opens in each case |
| Bound node | the bound node's name, else its address, else `NONE` | `NONE` | a tap opens SEARCH on the last scan's list, without a scan |
| Node name | the node's name, `OLD FIRMWARE`, `NOT LINKED` | | a tap opens the name keyboard; OK writes NAME to the node while SAFE ([The nodes' own settings](Nodes-setup.md#the-settings-over-the-link)) |
| Node role | `POWER NODE`, `BALANCE NODE`, `ANGLE NODE`, `OLD FIRMWARE`, `NOT LINKED` | | the role the node runs; a tap lists the roles its image runs while SAFE, a pick writes ROLE and the node restarts in it and moves to that role's entry ([The role](Nodes-setup.md#the-role)) |
| Node battery | `3.91V`, `3.40V LOW` (under 3.50V), `NO READING`, `--` | | the node's cell from the STATUS it sends on STREAM beside its reports; `--` before the first on a link |
| Trial mass | 0.01g to 20.00g in 0.01g steps | 0.50g | the mass taped on for the trial runs of MOTOR & ESC > BALANCE |

RESET BALANCE NODE sets Balance node back to OFF and Trial mass to 0.50g;
the bound node stays. A node whose INFO names another role or protocol
reads `ROLE r, PROTOCOL p` and its reports are not taken.

### WIRELESS: the angle node

![WIRELESS on the ANGLE NODE entry](img/setup-wireless-ang.png)

The ANGLE NODE entry connects the angle node, a Waveshare
ESP32-S3-Touch-LCD-1.85 or ESP32-S3-Touch-LCD-1.69 in its ANGLE role that sends a control surface's angles about its X and Y axes
from its accelerometer every 20ms
([Sensor nodes](Nodes-angle.md)). The entry shows the angles;
the servo runs read them with ANGLE SOURCE NODE
([Servo procedures](Servo.md#the-angle-node-as-the-angle-source)).

| Row | Values | Default | What it does |
| --- | --- | --- | --- |
| Angle node | ON, OFF | OFF | the link to the bound node; OFF ends it, and its loss is no error: the node measures and drives nothing |
| Scan for node | `SCAN`, `SCANNING`, `FOUND n`, `NONE FOUND`, `STOPPED BY ARM` | | a tap opens SEARCH ([WIRELESS: SEARCH](#wireless-search)) and scans 10s for nodes that advertise the angle role (role 4); a switch to ARMED stops the scan; while ARMED it scans nothing and the band reads `NO NODE SCAN WHILE ARMED: SWITCH TO SAFE FIRST`; before Bluetooth LE runs, `NO NODE SCAN, BLUETOOTH IS NOT READY: WAIT, OR RESTART THE PANEL`; while a scan runs, `A SCAN IS RUNNING: IT ENDS WITHIN 10s`. SEARCH opens in each case |
| Bound node | the bound node's name, else its address, else `NONE` | `NONE` | a tap opens SEARCH on the last scan's list, without a scan |
| Node name | the node's name, `OLD FIRMWARE`, `NOT LINKED` | | a tap opens the name keyboard; OK writes NAME to the node while SAFE ([The nodes' own settings](Nodes-setup.md#the-settings-over-the-link)) |
| Node role | `POWER NODE`, `BALANCE NODE`, `ANGLE NODE`, `OLD FIRMWARE`, `NOT LINKED` | | the role the node runs; a tap lists the roles its image runs while SAFE, a pick writes ROLE and the node restarts in it and moves to that role's entry ([The role](Nodes-setup.md#the-role)) |
| Angle X, Angle Y | `+12.34° q 0.98g`, `q 0.42g STEEP`, `--` | | the angle about the axis from the panel's zero in 0.01° steps, and q, the gravity in the plane the angle is read in: 1.00g with the axis level; `STEEP` with q under 0.50g, where the node reads no angle about that axis; `--` without a frame in the last 300ms |
| Node battery | `3.87V`, `3.40V LOW` (under 3.50V), `NO READING`, `--` | | the node's cell from the STATUS it sends on STREAM beside its frames; `--` before the first on a link |
| Calibration | `CALIBRATED`, `NOT CALIBRATED`, `--` | | the node's 6-position calibration, done on its own screen; `NOT CALIBRATED` leaves an offset of up to 100mg and a scale error of up to 6% |
| Warm-up | `WAIT +0.4°C/min`, `WAIT`, `DONE`, `--` | | the node's warm-up after power-up ([The warm-up](Nodes-angle.md#the-warm-up)): `WAIT` and the die temperature's rate while the node flags `RCNODE_ANF_WARMING`, `WAIT` alone before it has a rate, `DONE` after; `--` without a frame in the last 300ms |
| Zero | | | a tap takes the current angles as 0° and writes ZERO to the node, whose screen reads 0.00° from that write on; locked with `NO ANGLE YET: SWITCH THE NODE ON` without a frame in the last 300ms, and with `NODE WARMING UP` while the node warms up. The zero is the panel's, never saved. A write the link's drop cut goes on the next link, one that times out goes again, 3 writes in all. A node built before ZERO refuses it (ATT error 0x13): the panel's zero stays, the band reads `THE ZERO IS THE PANEL'S ONLY, THE NODE IS TOO OLD: UPDATE IT`, the row reads `PANEL ONLY`, and no ZERO is written to that node again until its next link |
| Clear zero | | | a tap forgets the panel's zero and a ZERO write still owed; the node's screen keeps its own. Locked with `NO ZERO SET: NOTHING TO CLEAR` while none is set |
| Node axis | X, Y | X | the axis ANGLE SOURCE NODE reads: the hinge along the node's X or Y axis; the node has no Z. The panel does not send it: the node's own screen shows the node's own NODE AXIS. Set both to the same axis ([The two axis settings](Nodes-angle.md#the-two-axis-settings)) |
| Node sign | +, - | + | `-` reverses the sign the runs read |
| Node filter | 1 to 50 | 1 | the panel's low-pass on the node's angles, frames to 63% of a step; 1 is off |
| Node settling time | 0.5 to 10.0s | 0.5s | RUDDER AUTO's settle rule on the node: the window the angle must hold still over |
| Node precision | 0.05 to 1.00° | 0.10° | the angle's largest span over that window |

Node filter, Node settling time and Node precision stand under the heading
ADVANCED.

![The same, dragged to ZERO and CLEAR ZERO](img/setup-wireless-ang-zero.png)

RESET ANGLE NODE sets Angle node back to OFF and the five settings under
the live rows to their defaults; the bound node stays. A bind, an unbind
and Angle node OFF forget the zero. A node whose INFO names another role
or protocol reads `ROLE r, PROTOCOL p`, one that names the angle role on
another board than the 1.85 (board 3), the 1.69 (board 5) or the discontinued C6-1.47
(board 4) reads
`BOARD b: NO ANGLE NODE`, and the frames of both are not taken.

The panel sends the RUDDER task's LENGTH (10 to 500mm) to the linked node
once a link and again on each change, so the node's own screen shows the
trailing edge's travel with it; a LENGTH cleared on the panel goes as 0
once and gives the node its own LENGTH back. A node built before LENGTH
refuses it (ATT error 0x13) and gets no more on that link. A node whose
PWR key is held 10s asks to be forgotten (`RCNODE_ST_UNBIND` in its
STATUS): the panel unbinds it as Bound node's own unbind does, Bound node
reads `NONE`, and the cleared bind is saved
([The round node's screens](Nodes-round.md#the-power-popups)).

The panel's Bluetooth host and the C6 radio hold 8 links
(`CONFIG_BT_NIMBLE_MAX_CONNECTIONS=8`, `CONFIG_BT_LE_MAX_CONNECTIONS=8`),
one for each client: the IMU, the Dial, the power, balance, angle and
servo nodes, the label printer and a device update. A C6 radio image built
for fewer links (5 or 6, from earlier releases) refuses the connect past
its count (HCI 0x09): a print request then ends at once with
`RADIO FULL: SWITCH A DEVICE OFF`, and a node's connect is tried again on its
backoff. The panel does not update its C6 on its own. The 8-link image
reports the rcbench build 1 beside esp_hosted's version, and the 5-link and
6-link images report none, so UPDATES' step 3 asks for the update on a C6
from an earlier release ([The C6 radio](#the-c6-radio)).

### WIRELESS: the servo node

![WIRELESS on the SERVO NODE entry: board 4, ARMED, the rail on](img/setup-wireless-srv.png)

The SERVO NODE entry connects the servo node, an
ES3C28P beside its own IOmcu ([The servo node](Nodes.md#the-servo-node)). The
panel's keep-alive over this link is what lets the node's heartbeat wire
edge: without a linked panel the node's IOmcu refuses ARM, RAIL 1 and
every port ON ([The panel and the servo node](Nodes-servo.md#the-panel-and-the-servo-node)).

| Row | Values | Default | What it does |
| --- | --- | --- | --- |
| Servo node | ON, OFF | OFF | the link to the bound node; OFF ends it, and the node latches PANEL LOST 300ms after the last KEEPALIVE |
| Scan for node | `SCAN`, `SCANNING`, `FOUND n`, `NONE FOUND`, `STOPPED BY ARM` | | a tap opens SEARCH ([WIRELESS: SEARCH](#wireless-search)) and scans 10s for nodes that advertise the servo role (role 3); refused while the bench is ARMED or the node shows an output live |
| Bound node | the bound node's name, else its address, else `NONE` | `NONE` | a tap opens SEARCH on the last scan's list, without a scan |
| Bond | `NOT BONDED`, `CHECKING`, `BONDED`, `LOST: PAIR AGAIN`; during a pairing `PAIRING`, the number to compare and its seconds, `WAITING FOR NODE`, `PAIRING FAILED` | | the encrypted, authenticated link to the node; read only |
| Pair node | `HOLD 2s: PAIR`; `Same number` with `HOLD 2s: SAME` while the number shows | | a 2s hold pairs within the 30s window the node's PAIR opens ([Bonding](Nodes-servo.md#bonding)). Locked with the reason in the help line without a link, while a pairing runs and while the node is ARMED or has its rail or a port on. While the bench is ARMED, a supply is on or a programmer runs, the hold does nothing and the band reads `NO PAIR, FORGET OR UNBIND NOW: DISARM, SWITCH SUPPLIES OFF, LEAVE PROGRAMMERS` |
| Not the same number | | | only while the number shows: a tap refuses the pairing |
| Forget bond | `HOLD 2s: FORGET` | | a 2s hold deletes the panel's key; locked and refused as Pair node, but not locked without a link |
| Node link | `LINKED, HB ON`, `LINKED, ARM FIRST`, `STANDALONE, HB OFF`, `PANEL LOST, HB OFF`, `STOP, HB OFF`, `--` | | the node's view of the panel and whether its heartbeat wire edges; `LINKED, ARM FIRST`: the node takes the link only with an ARM held on its screen |
| IOmcu board | `4 SERVO NODE(9x) 4.47`, `3 CORE2350B 4.45`, `NONE`, `IOMCU LOST`, `--` | | the IOmcu behind the node: board 4 (the servo node(9x)) or 3 (the Core2350B), and its link protocol; `NONE` before its IDENTITY, `IOMCU LOST` after 1000ms without an answer |
| Node state | `SAFE`, `CONFIRM ON NODE`, `ARM WAIT`, `ARM WRITE`, `ARMED` | | the switch to ARMED as the node runs it; `CONFIRM ON NODE` while the node's ARM card waits for its 2s hold |
| Rail | `OFF`, `RAIL STARTING`, `ON 6.02V`, `TRIPPED 0x1000` | | the servo rail as POWER reads it, with the rail voltage (board 4 RAIL_V_MV, board 3 the PD mini's output); TRIPPED with POWER's TRIPPED register |
| Input | `14.95V`, `--` | | the voltage that feeds the rail: board 4 VIN, board 3 the PD mini's input |
| Ports on | `S1 S3`, `NONE` | | the ports POWER reads on, S1 to S9 |
| Faults | `NONE`, `0x0004` | | the IOmcu's STATUS FAULTS |
| Arm node | `HOLD 2s: ARM`, `CONFIRM ON NODE` | | a 2s hold writes ARM to the node, which opens its ARM card ([The ARM card](Nodes-servo.md#the-arm-card)); a 2s hold on the node's screen within 10s arms its IOmcu under the node's rules and ends a STOP or PANEL LOST latch with it. On a bonded link with the node's APP MODE on the node arms at once, without its card. The band reads `CONFIRM ON THE SERVO NODE: HOLD 2s ON ITS SCREEN WITHIN 10s`, and `ARM NOT CONFIRMED ON THE SERVO NODE: IT STAYS SAFE. HOLD ARM, THEN 2s ON THE NODE` when the card closes without its hold; locked with `NOTHING FROM THE NODE YET: SWITCH IT ON` without a frame in the last 500ms and with `STOPPED: PRESS STOP, THEN HOLD IT 2s` while the panel's STOP stands |
| Safe node | | | a tap writes SAFE: ARM 0 at once, no latch |

Every live row reads `--` without a frame in the last 500ms. The entry's
word on the left list names what is live first: `ARMED` (or `ARM WAIT`,
`ARM WRITE`) in red, then `CONFIRM ON THE SERVO NODE`, `RAIL STARTING` in amber,
`RAIL ON` in red with a bolt, `PORTS ON` in amber with the rail off, then the
node's view of the panel: `LINKED` in green, `STANDALONE`, `PANEL LOST`
and `STOP` in amber. The node's own words stay English, as on its
screen.

![The same node SAFE, dragged to ARM NODE and SAFE NODE](img/setup-wireless-srv-arm.png)

An ARM refused on the panel says why on the band: `NO SERVO NODE ARM, STOPPED: PRESS STOP, THEN HOLD IT 2s, THEN ARM`, `NO SERVO NODE ARM: NOTHING RECEIVED FROM IT. SWITCH IT ON AND WAIT FOR ITS LINK` or
`NO SERVO NODE ARM WITHOUT A BOND: PAIR THE SERVO NODE FIRST`. A node lost while it showed an output live
(ARMED or a switch to it, the rail on or starting, a port on) is an error
of the panel: SAFE, every output off, and the band reads `SERVO NODE LOST, OUTPUT ON: ALL OFF. MOVE IT CLOSER. PRESS STOP, THEN HOLD IT 2s, THEN ARM`; a node
ARMED under a run that takes no commands for 450ms, or whose bond is lost,
reads `SERVO NODE TOOK NO COMMANDS: ALL OFF. MOVE IT CLOSER. PRESS STOP, HOLD IT 2s, THEN ARM`; a node
that refuses an OFF and still shows its output on reads `SERVO NODE REFUSED AN OFF: SAFE, ALL OFF. PULL ITS SUPPLY IF ONE IS STILL ON`; a node that has not taken an OFF
within 1000ms reads `SERVO NODE: ITS RAIL MAY STILL BE ON. PULL THE NODE'S
SUPPLY. BENCH OUTPUTS OFF`, or names its ports, and Arm node shows `OFF NOT
TAKEN: PULL THE NODE'S SUPPLY` until it takes the OFF ([An OFF the node does
not take](Nodes-servo.md#an-off-the-node-does-not-take)); the run's log
names it at the site `NODE`. RESET SERVO NODE sets Servo node back to
OFF; the bound node stays. A node whose INFO names another role or
protocol reads `ROLE r, PROTOCOL p`, one that names the servo role on
another board than the ES3C28P (board 2) reads `BOARD b: NO SERVO NODE`,
and neither gets a KEEPALIVE.

### WIRELESS: the label printer

![WIRELESS on the PRINTER entry, the roll read](img/printer-idle.png)

The PRINTER entry binds the label printer that prints the servo labels
(SERVO LABEL's PRINT, [Servo.md](Servo.md)), a Supvan T50M Pro over
Bluetooth LE. The printer has no switch: the panel links to it for a
request and ends the link 30s after its last answer. The link uses the
spare connection a device update also uses, so a request is refused
while an update runs, and an update is refused while a request or a scan
for printers runs. A scan lists each device a printer file matches
([Printers.md](Printers.md)), with the file's name beside the device's;
the T50M Pro advertises no service, so its built-in file lists the
devices whose public address starts with `A4:93:40`, and a random
address binds nothing. A scan that heard devices and matched none reads
`NO PRINTER FILE FITS (n HEARD): SEE UPDATES`. A linked
printer does not advertise: a scan inside the 30s linger ends the link
first and starts once the disconnect is through, 2s later at most, so
the bound printer is listed too. A request that runs refuses the scan.
A BIND on SEARCH reads the roll at once while SAFE, so Roll and Labels
left fill in: for a new printer, and for the same one after UNBIND. A
request in work ends first; the bound printer with its roll known is
not read again. UNBIND sets State to `NOT BOUND` and Roll and Labels
left to `--`, all three together. A
bind of another address clears Roll and Labels left also while a request
for the old printer runs, and its end leaves them clear. SEARCH marks the
bound printer whatever letter case SETUP holds its address in.

On the station (station step H1, a 40x30mm roll): the first link of a
session took 4.94s, later ones 0.1s to 0.8s; the MTU was 240; the label
built in 37ms to 42ms into a stream of about 2,000 bytes; a label took
4.2s to 6.7s from the request to `PRINTED`. A printer that goes off is
sought only until the 30s linger after its last answer ends.

| Row | Values | What it does |
| --- | --- | --- |
| Scan for printer | `SCAN`, `SCANNING`, `FOUND n`, `NONE FOUND`, `STOPPED BY ARM` | a tap opens SEARCH ([WIRELESS: SEARCH](#wireless-search)) and scans 10s for printers; while ARMED the band reads `NO PRINTER SCAN WHILE ARMED: SWITCH TO SAFE FIRST`; while a request runs, `A PRINT IS RUNNING: SCAN WHEN IT ENDS`; while a device update runs, `NO PRINTER SCAN DURING AN UPDATE: WAIT FOR ITS END`; while a scan runs, `A SCAN IS RUNNING: IT ENDS WITHIN 10s`; Bluetooth LE not ready 10s after the tap, `BLUETOOTH IS STILL STARTING: WAIT, THEN SCAN AGAIN`. A switch to ARMED stops a scan. SEARCH opens in each case |
| Bound printer | the bound printer's name, else its address, else `NONE` | a tap opens SEARCH on the last scan's list, without a scan |
| Driver | `T50M PRO V1 BUILT IN`, `NIIMBOT B1 V2 CARD`, `NO PRINTER FILE: SEE UPDATES`, `FILE ERROR E07 LINE 12` | the printer file that drives the bound printer (`prn_drv`); a tap opens the driver list below |
| Address | `A4:93:40:30:FA:71 P`, or `--` | the bound address and its type |
| State | `NOT BOUND`, `IDLE`, `LINK UP`, `SCANNING`, `CONNECTING`, `READING ROLL`, `BUILDING LABEL`, `SENDING 3/5`, `PRINTING`, `CHECKING COUNT`, `ROLL READ`, `PRINTED, 293 LEFT`, or the last request's error | the link and the last request |
| Roll | `40x30mm GAP 3mm`, `NO LABEL`, `--` | the label size and gap the printer reported; for a printer file of `roll source fixed` the roll picked: a tap lists the file's rolls, and the one tapped is kept in `prn_roll` |
| Labels left | `293`, `--` | the printer's own count of the roll |
| Read printer | the bound printer's name | a tap reads the roll and the labels left; locked with no printer bound (`NO PRINTER BOUND: scan for one above`), while a request runs (`PRINTER BUSY: wait until the last request has ended`) and while an update runs (`UPDATE RUNNING: print after the update`) |
| Test label | the bound printer's name | a tap prints the bench's test label; the locks of Read printer, and `NO PRINT WHILE ARMED OR IN A RUN: tap DISARM first` |

![Nothing bound](img/printer-none.png)

![The driver list](img/printer-driver.png)

The driver list holds at most 8 rows, in this order:

1. the files in force, the one that matches the bound printer's address
   and name best first; a tap keeps its id in `prn_drv` and asks a save,
   and the next request uses it;
2. each refused card file with its id, code and line, such as
   `niimbot-b1 E07 LINE 12`; a tap puts `niimbot-b1.prn: FILE ERROR E07
   LINE 12` on the band;
3. each card file that a built-in file of its id outranks (the same or a
   higher version): `T50M P V1 UNUSED`;
4. `E31: n NOT READ` when the folder holds more than 16 files;
5. `RESCAN FILES`, always last: a tap reads `BENCH/PRINTER/CONF` again
   and takes the driver anew.

A row shows the first 10 characters of a file's name (6 in a row of an
outranked file) and the first 10 of a refused file's id. A list longer than 8 rows shows its first 7 and
`RESCAN FILES`; the
console's `print files` lists every file. A pick and `RESCAN FILES` are
refused while a request or a scan runs (`A PRINT OR A SCAN IS RUNNING:
CHANGE THE DRIVER WHEN IT ENDS`) and while an update runs.

![No printer file matches](img/printer-nomatch.png)

![A label in SENDING 3/5](img/printer-printing.png)

![The label printed, 292 left](img/printer-done.png)

The entry opened with a printer bound and its roll not read yet reads
the roll once, while SAFE. RESET PRINTER changes nothing: the entry
holds no setting, and the bind stays. A request that ends with an error
puts its text on the band:

| Text | Means |
| --- | --- |
| `NO PRINTER BOUND: SEE WIRELESS` | no address is bound |
| `NO PRINTER FILE: SEE UPDATES` | `prn_drv` names an id no printer file loads; no link is made |
| `PRINTER FILE BAD: LOAD IT AGAIN` | the printer file's job broke an engine rule: a value too large for its encoding, a range outside its frame, or the 120s job limit |
| `NOT FOUND: SWITCH THE PRINTER ON` | no link 10s after the request: the printer is off or out of range |
| `RADIO FULL: SWITCH A DEVICE OFF` | the C6 radio refused the connect with HCI 0x09 or 0x07: every link it holds is taken, as with a C6 image built for 6 links while 6 devices are linked; ends at once, without the 10s wait |
| `BLUETOOTH NOT READY: TRY AGAIN SOON` | Bluetooth LE did not come up |
| `NO LABEL PRINTER: BIND ANOTHER` | the bound device lacks the printer's service |
| `THIS PRINTER DOES NOT FIT: USE OTHER` | the link's MTU is under the printer file's `mtu_min`: 131 bytes on the T50M Pro |
| `COVER OPEN`, `NO LABEL`, `LABEL ERROR: PUT THE ROLL IN AGAIN`, `PRINTER BATTERY LOW`, `PRINT HEAD HOT` | the printer's status |
| `PRINTER BUSY: WAIT, TRY AGAIN` | the printer stayed busy for 5s |
| `NO ANSWER: SWITCH IT OFF AND ON` | a step's answer missed |
| `PRINTER REFUSED: SWITCH IT OFF, ON` | the link refused a write |
| `LINK LOST` | the link dropped mid-job and gave no verdict |
| `LINK LOST: MOVE CLOSER, PRINT AGAIN` | the link dropped, came back, and the counter stayed |
| `NOT PRINTED: TRY AGAIN` | the label counter stayed for 3 reads |
| `ROLL CHANGED` | the roll changed during the job |
| `LABEL TOO SMALL: PUT A LARGER ONE IN`, `LABEL TOO LARGE: PUT A SMALLER IN` | the roll is outside the printer file's limits (15 x 20mm to 48 x 100mm on the T50M Pro), or under the layout's 75 dots by 20mm; too large also for a label whose block would pass 131,072B |
| `PRINT STOPPED` | `print stop` on the console |
| `UPDATE RUNNING` | a device update runs |
| `NO MEMORY` | the label's 100kB block was refused |
| `SAFE ONLY` | the bench is ARMED |

### WIRELESS: SEARCH

![SEARCH on the power node, two nodes found](img/setup-wireless-search.png)

SEARCH finds and binds the IMU, the Dial, the power, balance, angle and
servo nodes and the label printer. Scan for sensor, Scan for Dial, Scan for node
and Scan for printer open it and ask for a scan of 10s; Bound sensor,
Bound Dial, Bound node and Bound printer open it on the last scan's list
without one. A
scan the row refuses (ARMED, a scan running, Bluetooth not ready) says
why on the band, and SEARCH opens on the last list. The home
tag returns to SETUP > WIRELESS on the device's entry.

| Part | Where, body coordinates | What it shows or does |
| --- | --- | --- |
| State line | x 16, y 12 | `SCANNING: 7s LEFT` while a scan runs, counted down from 10s; `FOUND n: TAP ONE TO BIND IT`; `NONE FOUND`; `STOPPED BY ARM`; `NO SCAN YET: TAP SCAN AGAIN` |
| Found list | rows of 640 x 48px at a 52px pitch from x 16, y 44 | the devices the last scan found, strongest first, up to 8: the name, else the address, and the RSSI, `rcbench-pwr-3456  -58dBm`; the bound one lit in the accent colour. The controller empties the list when a scan starts and fills it when the scan ends |
| Card | x 680, 328px wide, y 12 to 154 | the device's kind, its link state as on the left list, `BOUND` and the bound device's name, else its address, else `NONE`; under a name its address with its type in the 8 x 16px face at y 138 |
| SCAN AGAIN | 328 x 56px at x 680, y 156 | a new scan of 10s with the rules of Scan for Dial and Scan for node; grey while a scan runs, where a tap reads `A SCAN IS RUNNING: IT ENDS WITHIN 10s` |
| UNBIND | 328 x 56px at x 680, y 228 | `HOLD 2s: UNBIND`, a 2s hold that forgets the bound device (below); released before 2000ms the band reads `Hold 2s to unbind the device.`; grey while nothing is bound, where a tap reads `NOTHING IS BOUND: NOTHING TO UNBIND` |
| Hidden count | x 680, y 300, the 10 x 20px face | the IMU's only: the devices the last scan heard and did not list, `4 OTHER DEVICES HIDDEN`; none while a scan runs or with none |

![SEARCH on the IMU, two sensors found and four hidden](img/setup-wireless-imu-search.png)

![SEARCH's bind question](img/setup-wireless-search-bind.png)

A tap on a found device opens the bind question in place of the list,
700 x 280px at x 162, y 100: `BIND POWER NODE?` (`BIND IMU?`,
`BIND DIAL?`, `BIND BALANCE NODE?`), the device's name, its address and RSSI, the bound
device it takes the place of, `THE BIND IS SAVED BY ITSELF ONCE THE BENCH IS SAFE`,
then CANCEL and BIND, 300 x 56px each. CANCEL and the home tag close it
and bind nothing. BIND asks the controller to bind the device by its
place in the list; the question closes and SEARCH stays. The card and
the lit row follow when the controller has bound it, and the panel keeps
the address and the name in SETUP and saves them by itself while the bench
is SAFE, else as soon as it is.

BIND binds nothing, closes the question and says why on the band:

- while a scan runs: `A SCAN IS RUNNING: PICK THE NODE WHEN IT ENDS`,
  `A SCAN IS RUNNING: PICK THE DIAL WHEN IT ENDS` for the Dial,
  `A SCAN IS RUNNING: PICK THE SENSOR WHEN IT ENDS` for the IMU;
- when the tapped device is not at its place in the list:
  `NODE NOT BOUND, THE LIST CHANGED: PICK IT AGAIN`,
  `DIAL NOT BOUND, THE LIST CHANGED: PICK IT AGAIN` for the Dial,
  `SENSOR NOT BOUND, THE LIST CHANGED: PICK IT AGAIN` for the IMU;
- for the IMU, while its calibration runs or Bluetooth LE starts:
  `NO BIND NOW, THE CALIBRATION RUNS OR BLUETOOTH STARTS: WAIT`;
- for the printer, while a request runs: `A PRINT IS RUNNING: CHANGE THE
  BIND WHEN IT ENDS`; while a device update runs: `AN UPDATE IS RUNNING:
  CHANGE THE BIND AFTER IT`. UNBIND held to 2000ms is refused with the
  same texts.

The printer's bind is no controller's: BIND writes the address and the
name into SETUP (`prn_ble`, `prn_name`) and asks a save at once, and
UNBIND clears both. The IMU's UNBIND clears its address and name in SETUP
(`imu_ble`, `imu_name`) and asks a save; the controller ends the link as
it takes the empty address. The next request links to the new address.

A tap on a device while a scan runs opens no question and reads the
scan's text. A bind the controller refuses after BIND, behind a scan
that started first or a list that changed, reads the same texts.

A change of the device's view, an RSSI, the seconds left or the link
state, repaints SEARCH. It closes no question and drops no press.

UNBIND held 2000ms asks the controller to forget the bound device, once.
The controller ends the link (a disconnect, or the pending connect
cancelled) and connects to nothing after it. The panel keeps an empty
address and name in SETUP and asks for a save, so the device stays
unbound after a restart. The card reads `NONE`, the left list's BOUND
row reads `NONE`, and UNBIND turns grey. A pick on SEARCH binds a device
again. A finger that slides off UNBIND, or a bound device that goes
before 2000ms (another bind, the device switched OFF), ends the hold
without an unbind. The bind question covers UNBIND while it is open.
UNBIND is not among the Dial's focus items: nothing the Dial sends
completes a hold.

ARMED refuses UNBIND of the servo node alone, as does a supply that is on, a
programmer that holds a port, or the node ARMED or with its rail or a port on:
the bench has to stand still while the node's key goes. On the bench's side
the band reads
`NO PAIR, FORGET OR UNBIND NOW: DISARM, SWITCH SUPPLIES OFF, LEAVE PROGRAMMERS`.
For the others, what uses the device meets the unbind as it meets a lost link:

| Device | While a run uses it |
| --- | --- |
| Dial | a Dial UP or DEGRADED is lost at once; while ARMED that is an error: SAFE, every output off |
| Power node | the readings stop; a run that counts on the node (INA228 SOURCE NODE, a run that reads BENCH) rides the dropout up to 300ms, then ends as an error, every output off; an arm on NODE is refused while no reading comes |
| Balance node | the readings go stale; the node drives no output, so nothing else happens |
| Angle node | a run that reads its angle rides the dropout up to 300ms, then ends |
| Printer | refused while a request runs; the printer drives no output |

![SEARCH during a scan for the Dial](img/setup-wireless-search-scan.png)

### SD CARD: which logs are written, and where

![SD CARD](img/setup-card.png)

| Setting | Range | Default | Writes |
| --- | --- | --- | --- |
| Auto logs | OFF, ON | ON | `SERVOnnn.CSV`, `MOTORnnn.CSV` and `SUPPLnnn.CSV` in Auto log folder: a log of each ARMED and supply run; `RSRVnnn.CSV` for each ARMED time of the servo node |
| User logs | OFF, ON | ON | `ATESTnnn.CSV` with its `ATESTnnn.TXT`, `LIMITnnn.CSV` with its `LIMITnnn.TXT`, and `RUDDRnnn.CSV` with its `RUDDRnnn.TXT`, in User log folder: the AUTOMATIC TEST, the LIMIT RUN and RUDDER AUTO, each as the setting stands at the run's start |
| Browser writes | OPEN, ACCESS CODE, HOLD, OFF | OPEN | nothing itself: what a browser needs to change the card through WI-FI's page ([Browser writes](#browser-writes)) |
| Auto log folder | a folder, see below | `BENCH/LOGS` | where Auto logs writes |
| User log folder | a folder, see below | `USER/LOGS` | where User logs writes |

- OFF writes no file and takes no number, and no card alert of that kind of
  run shows.
- Auto logs is read on every pass of the control task: switched OFF during
  a run it ends that run's file, switched ON during an ARMED or supply run
  it starts one, but none while a run of SERVO or PLANE holds the bench.
- User logs is read when TEST's or LIMIT RUN's HOLD 2s: ARM + START starts
  the run: a test keeps the state it started with. With it OFF, TEST's run
  card and run box and LIMIT RUN's state lines read `USER LOGS OFF` where
  the files would be named.
- REPORT under DUT on the SERVO hub's OPTIONS list decides, with User logs ON, whether
  `ATESTnnn.TXT` is written.
- The fault log, `BENCH/RCBENCH.LOG`, is written whatever the two say.
- [Logs](#logs) gives the names and the numbering.

A tap on a folder's row opens the on-screen keyboard over the list, on the
folder in force. The `.` key types `/` there. OK takes the folder, in upper
case, as an edit: SAVE keeps it, as it keeps a value, and the warning on
leaving SETUP names it. CANCEL and the home tag leave the folder as it was.
OK on a folder the card cannot take keeps the keyboard open and the folder
in force unchanged, and the line right of the title says why:

![The folder keyboard with a folder of 9 characters refused](img/setup-folder.png)

| Refused | Example | Line |
| --- | --- | --- |
| an empty folder name: nothing typed, or a `/` at the start, at the end or twice | `/LOGS`, `LOGS/`, `A//B` | `A folder name is empty` |
| a folder name of more than 8 characters | `BENCHLOGS` (`BENCHLOG` is taken) | `At most 8 characters per folder` |
| more than 2 folders | `A/B/C` (`A/B` is taken) | `At most 2 folder levels` |
| a character other than A-Z, 0-9, `_` and `-` | `MY LOGS` | `A-Z, 0-9, _ and - only` |
| a device name of Windows: CON, PRN, AUX, NUL, COM1 to COM9, LPT1 to LPT9 | `AUX/LOGS` | `Reserved name` |
| a folder of the bench's own files: `BENCH/ESC`, `BENCH/KST`, `BENCH/HITEC`, `BENCH/ESCW`, `BENCH/YGE`, `BENCH/PRINTER`, `BENCH/BALANCE`, `BENCH/SETUP`, `BENCH/LA` | `BENCH/KST` (`BENCH/KSTX` is taken) | `Reserved for the bench's files` |

Every folder name accepted by the panel is a FAT (File Allocation Table)
8.3 short name, identical on every computer. The longest folder is 17 characters,
`ABCDEFGH/12345678`. If a stored folder name is invalid, for example one saved by another
firmware version, the panel does not write there: the logs go to the
default folder of their kind, and LOGS lists that folder.

### SD CARD: the settings backup

The panel keeps its settings in NVS (non-volatile storage) on its own flash.
A full flash of the panel erases NVS, and the bindings of the Dial, the
nodes and the IMU with it. The settings backup keeps a copy on the card.

![SD CARD at the end of its list: Save settings written](img/setup-card-backup.png)

| Row | Tap | Value | Takes no tap |
| --- | --- | --- | --- |
| Save settings | writes the stored settings as `BENCH/SETUP/SETTINGS.TXT`; each tap replaces it | `WRITING`, `WRITTEN`, `CARD FULL` or `FAILED, CODE n` (the codes below) | `No card: insert one`; `Changes not saved: tap SAVE first` while SAVE is offered: the file holds what the store holds, not an edit |
| Load settings | opens BACKUP | none | `Not while ARMED: DISARM first` |

**The files.** All of them are in `BENCH/SETUP`, a FIXED folder of
[Files](#files):

| File | Written |
| --- | --- |
| `SETTINGS.TXT` | by Save settings |
| `AUTO1.TXT` | at each write of the settings to NVS while a card is in: the newest copy |
| `AUTO2.TXT`, `AUTO3.TXT` | the copies before it; the next copy removes `AUTO3.TXT` |
| `AUTO.TMP`, `SETTINGS.TMP` | a file while it is written |

A file is written whole under its `.TMP` name first. Only then do the copies
move on: `AUTO3.TXT` goes, `AUTO2.TXT` becomes `AUTO3.TXT`, `AUTO1.TXT`
becomes `AUTO2.TXT`, and the new file becomes `AUTO1.TXT`. A full card or a
failed write leaves the copies as they were. The writes run on the logger
task, beside the logs; the screens and the control task do not wait for
the card. Each request takes the card's job lock that FILES and the Wi-Fi
page's writes share, and does not wait for it: while one of them holds
it, the request waits for the logger's next pass. A copy therefore never
moves the files while an edit of one of them is saved.

**The automatic copy.** A save that reaches NVS with a card mounted owes a
copy; a save without a card writes none, and a card put in later gets none
for it. While BACKUP shows, an owed copy waits and is written when BACKUP is
left, so the files listed keep their names and dates; after each copy, the
list is read again. A copy that does not reach the card shows once in the
alert band:
`The copy of the settings was not written: the card is full. Delete files in FILES.` or `The copy of the settings was not written. Insert the card again (code n).` The next failure shows again only after a copy that
worked. A failed copy is no error of the bench: the outputs, the supply and
ARMED stay as they are. It loses nothing the bench drives, and the
settings themselves are in NVS.

**BACKUP.** Load settings opens it, and it reads the folder anew each time:

![BACKUP: the card's settings files, the newest chosen](img/setup-backup.png)

- Left, one card per file: its name, the date of its `Written:` line and
  the panel version of its `Panel:` line, as the first 256B of the file
  give them: a line past them reads `date not known` or `panel not
  known`, and a line they cut shows its part inside them. `date not
  known` also stands for a
  file written while the panel's clock was not set: the panel has no RTC
  (real-time clock) chip and sets its clock only from an NTP (Network Time
  Protocol) answer. A file that is no settings file reads `No settings file, choose another one (code n)` (the file codes below).
- A tap on a file chooses it. Right, the chosen file's name, date and
  version.
- HOLD 2s TO LOAD loads the chosen file: a 2s hold, as every action that
  replaces much. A release before 2s shows `Hold 2s to load the settings
  file.` in the alert band. It takes no press while ARMED, while no file is
  chosen, or for a file that is no settings file; the line above it says
  which.
- BACK, or the home tag, returns to SD CARD.
- A card pulled or swapped while BACKUP shows clears the list, the choice
  and a hold under way; the list shows `No card: insert one, then come back here.`, and the next card is
  listed anew.
- The list reads each file whole, up to 32,768B, the largest file a load
  takes; a read stops at 32,769B, so a list reads 131,076B at most for the
  four files. It keeps the CRC-32 (cyclic redundancy check) of each
  file's bytes, the sum FILES' editor and the Wi-Fi page's ETag use. A load
  checks that the file read is the file listed: the same size and the same
  CRC-32. A file written again since, by a browser, FILES or a computer,
  loads nothing, also when the edit keeps the size and every first line;
  the alert band shows
  `The settings file changed on the card: choose again.`, and the list is
  read again with nothing chosen. A rewrite to other bytes of the same
  size and the same CRC-32 is not detected.

A load replaces every setting: the file's value where a line gives one, the
default where none does. The values take effect at once, as an edit does,
and the save to NVS is asked for: it is taken the next time the bench is
idle (see [Keeping the values](#keeping-the-values)). The answer takes the
place of the list:

![A hand-edited file loaded, three lines refused](img/setup-backup-loaded.png)

`<file> loaded: n changed, m refused`, then each refused line: its number,
its key, its code and the reason. The first 16 refused lines are kept; a
line under them counts the rest. A file that is refused whole loads
nothing and reads `<file> is damaged: load another (n/m).` A file whose read ends
in a frame that sees the bench ARMED, or an ARM that waits or is queued,
is not loaded either, whatever the bench was at the hold:
`<file> not loaded: ARMED. Tap DISARM first.`

**The restore offer.** A panel that starts with the defaults only (NVS held
no settings, or the defaults after an erase) reads the card's newest file at
the card's first mount. If that file holds other settings, BACKUP opens over
the menu as soon as the bench is SAFE and the menu shows:

![The restore offer at start](img/setup-backup-offer.png)

The newest file is chosen: the latest `Written:` date where two files have
one, else `AUTO1.TXT`, `AUTO2.TXT`, `AUTO3.TXT`, `SETTINGS.TXT` in that
order. HOLD 2s TO LOAD loads it; SKIP or the home tag returns to the menu.
The offer comes once a start. Until it is answered, no automatic copy is
written, so a copy of the defaults does not push a good copy one place on.
A save of other settings before the offer shows ends the offer, and so
does a file loaded by hand through Load settings. A card pulled or swapped
before the offer is answered sends it back to the start: the next card is
listed and its newest file read again; an offer on the screen shows `No
card.` until then, and comes back with that card's newest file chosen.

**What the file holds.** Every setting of the schema (the lists of SETUP,
MOTOR & ESC > OPTIONS, SUPPLY, SERVO, the four INA3221 keys of 0.21 that
no list shows) and every string: the DUT name, the run note, the servo id
prefix, the two log folders, the printer's driver and roll, and the bindings
of the IMU, the Dial, the power, balance, angle and servo nodes and the
printer, each an address and a name. Sensor SCL is not written: it
follows Sensor SDA.

**What it does not hold.** The Wi-Fi home network and its password,
HOTSPOT PASSWORD, ACCESS CODE and the access code switch. They are in
another NVS store, and they stay out: a card is read on every computer it
goes into, and a file that is loaded must not switch the access code off
or name a network the panel joins. BACKUP says so under the files. They
are set again on [Wi-Fi](#wi-fi) after a full flash. The notes the panel
keeps about an update (`fw_ota`) are no settings and stay out too.

**The format, version 1.** Text a person reads and edits, one line a
setting:

```
rcbench settings, format 1
Panel: 0.24.1
Written: 2026-12-28 14:05:33 UTC
# Not in this file: the Wi-Fi home network and its password,
# HOTSPOT PASSWORD and ACCESS CODE.
# One line a setting: <key> = <value>.  A setting without a line loads
# its default.  Keep the last line, end.
pack_cells = 6                  # Cells, 1 to 14S
theme = DARK                    # Theme: DARK, LIGHT
plot_pan1 = OFF                 # One finger pans: ON, OFF
srv_dut = "SERVO"               # Device under test, for the report
dial_ble = "D4:F9:8D:00:3A:10 R" # Bound Dial: BLE address and its type
end
```

- The key is the setting's NVS key; the comment after `#` names the
  setting in English and gives its range or its options.
- A number has as many digits after the point as its step; a switch is
  `ON` or `OFF`; a choice is the English text of its option; a string is in
  double quotes, `\"` and `\\` for a quote and a backslash, at most 23
  bytes, the servo id prefix `srv_pfx` at most 17.
- Keys and the words of a switch or a choice are read without case. Spaces
  and tabs around a key and a value, empty lines, comments, LF and CR LF,
  and a UTF-8 byte order mark are taken.
- The last line that is not blank and not a comment is `end`. A file cut
  short has none and is refused whole.
- A file is 32,768 bytes at most; one the panel writes is about 15,000.

| File code | Refused whole |
| --- | --- |
| 2 | more than 32,768 bytes |
| 3 | line 1 is not `rcbench settings, format n` |
| 4 | the format is not a number from 1 to 999 |
| 5 | a format above 1, written by a newer panel |
| 6 | no `end` as the last line: the file is cut |

| Line code | Reason | The line is skipped because |
| --- | --- | --- |
| 1 | not key = value | no `=`, no key, or another `<word>:` line |
| 2 | unknown key | no setting has that key |
| 3 | key given twice | the key had a line before; the first one counts |
| 4 | value not readable | not a number, no option of the choice, not ON or OFF, a string not in quotes |
| 5 | out of range | outside the range, off the step by half a step or more, or a pin the row does not take |
| 6 | text too long | a string over 23 bytes, `srv_pfx` over 17 |
| 7 | follows another | `sns_scl`, which follows Sensor SDA |
| 8 | in use, kept | a task holds the setting, as the servo programmer holds a pin of its port; the setting keeps its value |

| Card code | Meaning |
| --- | --- |
| 1 | no card |
| 2 | the card is full |
| 3 | the card takes no file: write protected, or a file holds a folder's name |
| 4 | a write, a rename or a remove failed |
| 5 | a read failed |
| 6 | the file is gone |
| 7 | the file is over 32,768 bytes |
| 8 | a request the folder does not take |

### Keeping the values

A changed value takes effect at once and is not written to flash until SAVE is
pressed. SAVE, beside RESET CATEGORY on a list and alone on the tiles,
says which of four states the values are in. The values are one set: the
state is the same on the tiles and on every list.

| Label | Meaning |
| --- | --- |
| `SAVED` | Nothing is unwritten. The button is inert. |
| `SAVE` | Something is unwritten. Pressing it asks for a write. Also while FAULT 40 (`STORE_OFF`) shows: pressing it asks the IOmcu for its failed save again ([A save that fails](Link.md#a-save-that-fails)). |
| `WHEN IDLE` | A write has been asked for and is waiting for a moment to happen in. |
| `NOT SAVED` | The store refused the write. What reached the medium is not known from the screen: a refusal on one key leaves the keys written before it committed, so the next boot can load a mix of the new values and the old. Pressing it tries again. |

![A changed value, with SAVE offered](img/setup-dirty.png)

Pressing SAVE queues a request; it does not write immediately. Writing settings commits a page of NVS
(non-volatile storage), and a flash operation on the ESP32-P4 disables the
cache, so neither core runs code from flash for its duration. The write is taken
on the first frame at which the bench is SAFE with no switch to ARMED waiting, the
supply's output and PROG 5V are off with no ON queued, and no board drawing is being
fetched or kept. On the settings screen that is the next frame, and
the label goes to `SAVED` in that frame. While ARMED, the
request stands as `WHEN IDLE` until the bench is SAFE.

A failed write leaves the label at `NOT SAVED`, in the danger colour on a neutral button,
until the next successful write or the next edit. A refusal does not undo what
was already written: the values are set key by key and a failure part way
through leaves the earlier keys committed, so the medium can hold a mix of the
new values and the old. The screen cannot say which. A panel whose NVS could
not be brought up at all refuses every write of the session, writes nothing,
and says so once more on the splash as `storage (NVS) unavailable`.

Unsaved values remain active until the panel restarts or is switched off.
Leaving the screen does not save them.

A value stepped back to the one stored is no change, and the label returns to
`SAVED`; a write asked for and not yet taken is dropped. A float stepped
away and back can miss its stored word by a rounding, and counts as back
while it is less than half a step from it. The panel keeps a reference copy of the stored values: the ones loaded at
start-up, the defaults where the store had none, or the ones the last
successful save wrote. A refused save leaves the copy as it was and not
known to be the medium's, so the label stays `NOT SAVED` or `SAVE`
until a save succeeds, even with every value stepped back.

### Leaving with values unsaved

The home tag on the tile page is the only route from SETUP to the menu. It
opens a warning while the save label reads `SAVE` or `NOT SAVED`. The warning covers the body: a
card of 1004 x 424px with a 3px edge in the warning colour, over the strip.
Its title is in the 20 x 36px face, the two lines on what unsaved means and
the notes in the 12 x 24px face.

![One value unsaved, at the home tag](img/setup-leave.png)

It lists each value and string that differs from the stored copy, one line
of 24px each in the 10 x 20px face, as `name: stored -> now`. A value is written as the list
writes it, with its unit; a string, the DUT (device under test) name, as it
is. Values set on other screens, such as SERVO's settings, ESC STICK's or
MOTOR & ESC's, are listed too: they are in the same set and the same save
keeps them. A change on MOTOR & ESC, OPTIONS asks for that save itself. The
lines follow the schema's order, the strings after the values. With more
than 10 changes, 9 lines show and the tenth reads `and 3 more` for 12.

![Twelve values unsaved](img/setup-leave-many.png)

The strip's three columns hold the answers:

| Button | What it does |
| --- | --- |
| STAY | Closes the warning. The tiles show again; a list keeps its category and its scroll. |
| DISCARD | Sets every changed value back to its stored one through the path a step by hand takes, then opens the menu. |
| SAVE | Asks for a write as the save button does, then opens the menu. The write follows the same rule: the first idle frame. |

DISCARD sets each value with the same call a key does, in schema order, so
the IOmcu hears each pin and port that moves, and PANEL's
language, theme, brightness and contrast apply on the next frame. A PD mini
wiring set back switches the supply output off and raises the alert a change by hand
raises. PWM target and Port PWM are not set back while the servo programmer
holds the servo port, as a key does not step them then; they stay unsaved.
After a refused save DISCARD also asks for a write of the values put back:
the medium can hold part of the refused write, and a restart would load it.

While the bench is ARMED, DISCARD is drawn inert and a line
`DISCARD waits until the bench is SAFE.` says why. Setting back several values at once,
pins among them, on a running bench is a change the operator did not make
in that moment. STAY and SAVE work while ARMED; a save waits for SAFE as
`WHEN IDLE`. The line `Saving failed. Tap SAVE to try again.` shows in
the danger colour after a refused save.

The warning intercepts only the home tag:

- Nothing unsaved, or a save asked (`WHEN IDLE`): no warning, the menu opens.
- OUTPUTS, WI-FI and UPDATES open from a tile and
  return to SETUP: no warning on the way out or back.
- The home tag over the warning is STAY.
- STOP stops the bench and leaves the warning as it is.
- A screen the panel opens by itself, such as the bus-fault screen after a
  link loss, closes the warning at once. The values stay in force and
  unsaved.

## Screens the panel opens by itself

A change of screen drops the presses under way. A screen the panel opens
without a tap or a hold therefore waits until no finger is on the panel. A
question or an offer over the menu waits for the reset of a latched STOP as
well. The change comes in the first frame that allows it, and not at all when
its reason has gone.

- The wait has an end. A contact that has been on the panel for 10s, such as
  water or a stuck touch point, holds nothing back any more. While STOP is
  pressed or latched, every contact goes on holding the change back.
- UPDATES, the reminder, BACKUP and the question about the rbmod carrier take
  no press for the first 700ms after they opened by themselves: their buttons
  are grey, and a tap meant for the menu presses nothing. STOP and the home
  tag work at once.
- A press on STOP belongs to the band. Between two screens with the band the
  2s hold that resets STOP goes on over the change. On a screen without the
  band it ends, and STOP stays latched.

| Screen | Waits for the finger | Waits for the reset of STOP |
| --- | --- | --- |
| UPDATES, for an [IOmcu offer](#iomcu-update) or an [update run](#after-a-restart) | yes | yes |
| The release [reminder](#the-reminder) | yes | yes |
| BACKUP, for the [restore offer](#sd-card-the-settings-backup) | yes | yes |
| The [question about the rbmod carrier](Carrier.md#the-question) | yes, for 1s without a touch | yes |
| The menu, when the reminder or that question gives way | yes; the finger answers nothing meanwhile | no |
| The IOmcu update's progress, for a switch of the image on [IOMCU](#iomcu) | for the finger of the hold that started it, 1s at most; for no other | no |
| IOMCU, when the logic analyser image comes up under a screen it does not serve | yes | no |
| UPDATES, at the end of the IOmcu's update | no: the progress has no STOP, UPDATES has | no |
| The menu or the bus-fault screen, after the splash | no: the splash has no STOP | no |
| The [bus-fault screen](#the-bus-fault-screen), after 4000ms without a link | no: the bench cannot be driven, and the outputs are asked off with it | no |
| SERVO's hub, when a KST or HITEC session ends | no: the page has lost its session | no; the hold on STOP goes on |

The bus-fault screen has no band: it ends a reset under way, and the finger
that held STOP presses nothing there. Back on a screen with the band, hold
STOP for 2s again.

## The bus-fault screen

The panel runs the CAN (Controller Area Network) echo self-test at every
start-up, for 1200ms inside the splash. A verdict other than every probe
coming back intact puts this on the panel instead of the menu.

![Frames cross and arrive changed](img/busfault.png)

It exists because the fault is invisible from every other screen: a bus that
does not carry frames looks exactly like an IOmcu that is not fitted, and
both look like a bench that shows no numbers. The heading shows the verdict, the list orders checks from least effort
to most, and the right column shows counters from both ends.

The screen fills the panel. A red bar of 64px holds the title,
`CAN BUS FAULT` for a start-up test that failed and `LINK LOST` for a link
that stopped (German: `CAN-BUS-FEHLER`, `VERBINDUNG VERLOREN`), and the
verdict stands under it, both in the 20 x 36px face. The left column,
712px, holds the meaning in at most two lines and the list of checks in
the 12 x 24px face: a row of 32px per check, and 28px more for each line
a check wraps onto. The three notes follow from y 432. The right column,
240px from x 760, holds the counts in the 10 x 20px face.
`HOLD 2s TO ACKNOWLEDGE` runs 976 x 56px across the foot, 16px above the
panel's edge.

Leaving it takes a two-second hold. The button fades to green while it is held.
Acknowledging repairs nothing: the bench runs in simulation, nothing drives an
output, and the test runs again at the next start-up. There is no band and no
STOP, because the bench cannot switch to ARMED behind it. Once the link
answers again, the hold is RECONNECT instead
([A link that answers again](#a-link-that-answers-again)).

### No IOmcu answered

A silent bus on which no IOmcu answered either status request, the one
before the echo run or the one after it, is a
panel on its own: powered before the IOmcu, or with the IOmcu not yet
wired. The screen says so instead of naming a fault, and a tap leaves it.

![No IOmcu answered](img/busfault-silent.png)

- The bar is amber and reads `NO IOMCU`.
- The heading reads `No IOmcu answered.` and the meaning `The panel runs
  its simulation. No output is driven.`
- The checks of the silent bus stand under `IF AN IOMCU IS CONNECTED,
  CHECK IN THIS ORDER`.
- `TAP TO CONTINUE` takes a tap: the release over the button leads to the
  menu in simulation. A release off the button does nothing.
- The splash marks the CAN line as a warning with `No IOmcu answered.`
- RECONNECT, once the link answers for 1000ms, is the 2s hold as on every
  other report.

Frames that came back altered or went missing, and a silent echo run from
an IOmcu that answered a status request before or after it, keep the 2s
hold: they point at the
wiring or the firmware.

### A link that stops

The same screen reports a link that stops responding for 4s after a
working connection. The heading is what this panel's own CAN controller is doing, because
the wire carried frames a moment ago.

![The panel is off the bus](img/busfault-lost.png)
![The controller is on the bus and nothing answers](img/busfault-lost-running.png)

| Heading | Meaning |
| --- | --- |
| `Panel disconnected from the bus.` | transmission errors put the controller into bus-off, so it stopped transmitting |
| `Panel is reconnecting.` | bus-off recovery is in progress; the polling and restart sequence allows a return in about 3s if the bus permits recovery |
| `The panel's CAN controller has stopped.` | idle and not restarted — a fault in the firmware |
| `The link stopped responding.` | the controller is on the bus and nothing answers |
| `Cannot read the controller's state.` | the driver is not running; nothing can be sent |

The four-second delay lets brief interruptions pass without taking over
the screen. The link can drop for a single poll.

**Never while ARMED.** The screen has no STOP, and a bench with something
spinning must not have its stop button covered by a diagnosis. While ARMED, the
alert band says the link is gone and the screen waits for the switch to SAFE.

The same numbers go to `BENCH/RCBENCH.LOG` on the SD card, one line per report
while the link is down, whatever Auto logs on [Setup](#setup) > SD CARD says.
The file holds at most 1MiB (1,048,576 bytes): a line that would take it past
that renames it to `BENCH/RCBENCH.OLD`, replacing the one there, and starts a
new `BENCH/RCBENCH.LOG`. The card holds at most 2MiB of fault log; at 208
bytes a line every 5s, one file is about 7 hours of link loss. During the
rename the old `RCBENCH.OLD` is named `BENCH/RCBENCH.TMP`, and a rename that
fails gives it its name back. A `RCBENCH.TMP` still on the card at a line, left
by a power cut or a removal the card refused, is removed first, or named
`RCBENCH.OLD` when none stands. When a rename or that removal fails, or a size
does not read, the line is not written. Firmware 0.21.0 and older wrote
`RCBENCH.LOG` in the root; that file stays and is not written again:

    t=182s link=down for 47s  bus=OFF tx_err=248 rx_err=0 bus_err=1976 rejoins=44/44  polls=5323 replies=5279 timeouts=44 retried=0

The fields are the same in the same order every time. `rejoins` is this outage
over the total since boot, and an unreadable controller writes `?` in its
columns rather than a differently shaped line: the reading that most needs a
timestamp is the one where the controller would not answer.

Recording on the card preserves evidence of a bench fault even when no
console is attached.

The console is UART0 (universal asynchronous receiver-transmitter 0) with
USB-Serial-JTAG (the ESP32-P4's built-in USB serial and debug bridge) as
secondary, and which of the board's two USB-C sockets reaches which is not
traced. The link's CAN is the ESP32-P4's TWAI (Two-Wire Automotive Interface)
on GPIO21 (receive) and GPIO22 (transmit), to a TJA1051T/3 transceiver; neither
pin carries anything else.

[Bringing up the link](Link.md) has the verdicts and what each one means.

#### A start in the fault log

Every start of the panel writes one line with its reset reason, at the first
mounted card:

    t=3s panel start: reset=PANIC firmware=0.25.0

`t` is the time from the start to the line. `firmware` is the running
version. The reasons are POWER_ON, RESET_PIN, SOFTWARE (a restart the firmware
asked for, as after an update), PANIC, INT_WATCHDOG, TASK_WATCHDOG, WATCHDOG,
CPU_LOCKUP, BROWNOUT, POWER_GLITCH, DEEP_SLEEP, USB, JTAG, EFUSE and UNKNOWN.
UNKNOWN is followed by the boot ROM's own reason, `reset=UNKNOWN rom=0x1F`.
When the ESP32-C6 fails and the panel restarts for it before the line is on a
card, the line keeps the reason of the start before:
`reset=PANIC then=RADIO_RESTART`.
The line holds the reason alone, without a stack or a memory dump. Without a
card the reason is on the console only; a card inserted later in the same
run gets the line then. A card that refuses the line is tried 3 times.

### A link that answers again

The screen follows the link while it shows. Its right column moves with the
link: `down` counts the seconds since the last answer, `requests` and
`no answer` count the requests, and the CONTROLLER lines show the
controller's state and error counters. Only the column is painted again when
a number changes.

Once the IOmcu has answered every poll for 1000ms (`BUSFAULT_BACK_MS`, the
band's LINK), the screen offers RECONNECT:

- The bar turns green and reads `LINK BACK`.
- The heading reads `The link answers again.`
- `back` counts the seconds since the first answer, in place of `down`.
- The hold across the foot reads `HOLD 2s TO RECONNECT`. It opens the menu
  on the live bench, SAFE.

![The link answers again](img/busfault-back.png)

- While the link is silent, RECONNECT is not offered. The hold is
  `HOLD 2s TO ACKNOWLEDGE` and leads to the menu in simulation.
- One poll without an answer withdraws RECONNECT at once and brings the
  acknowledgement back. The next 1000ms of answers offer it again.
- RECONNECT arriving or going abandons a hold in progress. Lift the finger
  and hold again.
- The start-up test's screen offers RECONNECT on the same condition. Its
  right column keeps the test's counts.
- RECONNECT clears nothing. A STOP that stands stays, and so does the FAULT
  chip. FAULT 01 (`LINK_SILENT`: the IOmcu received no data for 200ms and
  switched itself to SAFE) clears at the next ARM, at FAILSAFE CLEAR,
  the first of ARM's steps on SERVO, at a supply's ON held 2s, or at STOP's
  reset. After RECONNECT the band
  shows SAFE, LINK and BENCH, and STOP or FAULT 01 where either stands.
- An acknowledgement while the link is silent ends the screen for that
  outage. The screen opens again only after the link has answered and then
  stopped for 4s once more.

## IOMCU

The SETUP tile IOMCU switches the IOmcu between its normal image and its
logic analyser image, and starts, stops and saves a capture under the
logic analyser image ([The panel](LogicAnalyser.md#the-panel)). The left
column, 560px wide, holds the heading, the image the IOmcu runs, what the
logic analyser does, and under the logic analyser image the capture's
state, count, trigger and end and the save's line. The right column,
408px wide from x 600, holds the controls.

![IOMCU on the normal image](img/iomcu.png)

On the normal image the right column holds one control,
`HOLD 2s: INSTALL LOGIC ANALYSER`. Under it, a refusal names its reason
in 2 rows of the 10 x 20px face: an update that runs, the bench ARMED, an
ARM on its way (`An ARM is on its way. DISARM first, then hold again.`), or
no logic analyser image carried for the board. The hold starts the IOmcu
update with the logic analyser image of the board the IOmcu reports. An
IOmcu that runs the logic analyser image is checked against that image:
no update offer to the normal image appears.

For an IOmcu on the generic image the left column also holds RBMOD CARRIER:
the answer to `IS THE MODULE ON THE RBMOD CARRIER?` and ASK AGAIN, 408 x
56px, which opens the question over IOMCU
([Carrier: The question](Carrier.md#the-question)). ASK AGAIN is grey while
the bench is not SAFE and idle, a STOP is latched or an alert stands, with
the reason under it, and while the panel sees the carrier's parts by itself.

![IOMCU with NO stored](img/iomcu-carrier.png)

![IOMCU on the logic analyser image, a capture saved](img/iomcu-la.png)

On the logic analyser image the right column holds, top to bottom: the
pin with `-` and `+`, the EDGE and RAW 1MHz tabs, ARM and STOP side by
side, SAVE TO CARD, and `HOLD 2s: BACK TO NORMAL IMAGE` at the bottom.

- ARM is a tap. STOP acts on the press, as every stop does.
- SAVE TO CARD is refused while a save runs.
- While the logic analyser image answers, MOTOR & ESC, SERVO and its
    function screens, OUTPUTS, SUPPLY, RECEIVER and BALANCE stay
  shut: a tap on their tile shows
  `IOmcu runs the logic analyser image. IOMCU on SETUP switches it back.`
  in the alert band. One of them that is open when the image comes up goes to
  IOMCU, once no finger is on the panel. The band's mode chip reads `LA`.
- The home tag leads back to the tiles.

## IOmcu update

A panel built with the IOmcu's image carries it and offers it when the
IOmcu runs another build. The check runs at every link-up and compares
SHA-256 (Secure Hash Algorithm) digests, not version numbers. A different
build is an offer: it opens [Updates](#updates) with step 2 (IOMCU)
current, once per offer, on the menu, while the bench is SAFE, the
supply's output and PROG 5V are off, the panel's Wi-Fi radio is wholly off and no
install of a panel image is under way. The band says
`IOmcu runs a different build. Update it on UPDATES.` in the same frame.

![UPDATES opened by an offer](img/updates-offer.png)

Step 2's card names the version the IOmcu runs and the version this
panel carries ([The steps](#the-steps)), release candidate included:
`0.24.1-rc3` and `0.24.1-rc4` are different builds, because the IOmcu
reports its rc in IDENTITY register 9 from protocol 4.50. An IOmcu before
4.50 reports no rc and reads `0.24.1-rc?`; it is offered the panel's image.
`HOLD 2s TO UPDATE THE IOMCU`
starts the update: a 2s hold, the button fading to green. An
older image is offered too: the card then says
`The firmware on this panel is older.` in the warning colour, and the hold
is the same. The word `older` follows the order rc1 < rc2 < the final
release of the same number.

While something holds the opening back, the band names it in place of
`Update it on UPDATES.`. It is said once per offer on the first screen with
a band, and again when the opening waits for something else:

| The opening waits for | Alert |
| --- | --- |
| SAFE, the supply output and PROG 5V off | `IOmcu runs a different build. UPDATES opens once SAFE with every supply off.` |
| the panel's Wi-Fi off | `IOmcu runs a different build. UPDATES opens once the panel's Wi-Fi is off.` |
| the panel's install to end | `IOmcu runs a different build. UPDATES opens after the panel firmware install.` |

The question `IS THE MODULE ON THE RBMOD CARRIER?`
([Carrier: The question](Carrier.md#the-question)) comes before the offer of
the generic image: until it is answered or closed, that offer says nothing
and does not open UPDATES. It is a box of 860 x 388px under the band, with YES
and NO, 398 x 72px each, and X, 56 x 56px.

The generic image on the rbmod carrier is offered the carrier's image,
`rcbench-iomcu-rbmod`, in place of its own
([Carrier: The generic image on the carrier](Carrier.md#the-generic-image-on-the-carrier)).
The offer opens UPDATES under the same conditions, and its band line is
`IOmcu has the generic image on the rbmod carrier. Install rcbench-iomcu-rbmod on UPDATES.`
whatever the opening waits for. Step 2's card adds
`Generic image on the rbmod carrier. The 2s hold installs rcbench-iomcu-rbmod.`
in the warning colour, also with the same version on both sides. The
hold and its gates are the update's. A hold completed on the generic
image's offer shortly before the rbmod offer replaces it starts nothing: the
rbmod image installs only from a hold pressed and completed on its own
offer. A change of offer ends every IOmcu hold under way unfired, on step
2 and on SINGLE UPDATES. A
decline holds until the panel restarts, as for any offer.

![The rbmod image offered](img/updates-rbmod.png)

While an update run waits to open UPDATES after a restart
([After a restart](#after-a-restart)), the band carries the run's line
and the offer says nothing: one line per frame. The run's opening and
the offer's are one opening: UPDATES opens once when both are due, and an
offer that comes while UPDATES shows opens nothing later.

Two acts decline the offer:

- SKIP THIS STEP on step 2;
- the home tag that leaves UPDATES. Over the OPTIONS list, SINGLE
  UPDATES or the devices' page the home tag closes that first and
  declines nothing.

A decline counts for the offer UPDATES showed. The panel does not offer
that IOmcu version again until it restarts. SINGLE UPDATES still starts
the update after a decline ([The IOmcu](#the-iomcu)). A START request made
while the radio is active or a panel installation is running is consumed
without starting an update; the offer is made again, and step 2 takes it
once both have ended.

A screen the panel opens over UPDATES does not decline: the fault screen
after 4000ms without the link, and PANEL UPDATE's download. The offer
remains unanswered, and the check at the next link-up offers it again. A
new offer opens UPDATES under the same conditions as the first, brings
back a skipped step 2, and ends a hold under way on step 2: its versions
may have changed. A hold the forced screen ended starts nothing. STOP
declines nothing.

Once the hold completes, the update occupies the panel: the link to
the IOmcu goes down, the outputs are off, the IOmcu and the panel refuse ARM
until the update ends, and the progress fills the screen. It has no band and
no STOP, as the bus-fault screen has none: the bench cannot switch to ARMED
behind it. Until the update ends, whatever screen shows, the panel refuses
ARM (`Cannot switch to ARMED: the IOmcu update is running. Wait for its end.`), the supply's
OUTPUT ON, PROG 5V ON and a programmer session's start, for example with
`Supply stays off: the IOmcu update is running. Wait for its end.` Wi-Fi does not
start: WI-FI reads `Wi-Fi stays off, the IOmcu or C6 radio update is running: wait for its end.`

![The progress](img/coproc-update-progress.png)

The progress has a 64px title bar, the step in the 20 x 36px face, the
versions under it, a bar 36px tall and 976px wide from y 180, the block
count, and three notes in the 12 x 24px face, 28px apart.

| Step | Shown while |
| --- | --- |
| `Preparing firmware.` | the panel hashes the image, 8KiB a step |
| `Sending firmware.` | the blocks go out, 64 bytes each; the bar and `Block 2709 of 5418, 50%` count them |
| `IOmcu is checking the firmware.` | the IOmcu hashes the slot it wrote |
| `IOmcu is starting the new firmware.` | it restarts into the new slot, on trial |
| `Keeping the new firmware.` | the panel reads the new image's identity and writes BUY |

The screen returns to UPDATES when the update ends. The alert band then
says how it ended, and step 2's card keeps a failure's line until the
next attempt or the next start:

| Alert | Meaning |
| --- | --- |
| `IOmcu updated to 0.24.1.` | green: the new image runs and is kept |
| `IOmcu update stopped: no response. Previous firmware is running.` | nothing answered for 4s |
| `IOmcu update stopped: refused, error 6. Previous firmware is running.` | the IOmcu refused a step; the error numbers are in [Link](Link.md#the-pages) |
| `IOmcu update stopped: arrived damaged, try again. Previous firmware is running.` | the SHA-256 of the slot is not the image's |
| `IOmcu update stopped: flash memory stayed busy. Previous firmware is running.` | the store's gate stayed shut for 10s |
| `IOmcu update stopped: IOmcu restarted 3 times. Previous firmware is running.` | three starts from block 0 |
| `IOmcu update stopped: did not start, try again. Previous firmware is running.` | no identity from the new image within 12s; the boot ROM goes back to the old one |
| `IOmcu cannot update over CAN. Install firmware once via USB.` | an IOmcu without the update pages or without the partition table ([First run](FirstRun.md#the-iomcus-partition-table)) |
| `New IOmcu firmware kept.` | an image found on trial at link-up was bought |

After a power cut during the update, the IOmcu starts its old image and
the next link-up offers the update again. The update writes the slot the
IOmcu does not run from. [Link](Link.md#firmware-update-over-the-link)
has the transfer, the flash layout and the limits. The transfer time is not
measured.

## Updates

UPDATES checks GitHub for the newest panel firmware release and offers to
install it. It opens from the UPDATES tile on SETUP, and its home tag leads back
there. The startup reminder performs the same check once per panel start. 0.22 is the last
release for the ESP32-S3 panel; the ESP32-P4 panel is offered every newer
release ([The release line](#the-release-line)).

![UPDATES: the last card](img/updates.png)

UPDATES leads through six steps in a fixed order: PANEL, IOMCU, C6 RADIO,
DIAL, POWER NODE and BALANCE NODE. The panel image carries the IOmcu
images; the C6 radio's and the wireless devices' images are files of the
release the panel runs, which their step's hold fetches
([Device images](#device-images)). A newer panel release brings newer
images for every later step, so PANEL comes first. The C6 radio comes before the wireless
devices: their transfers run on its Bluetooth LE (Low Energy) controller,
and its update restarts the panel. Only the current step has a control
([The steps](#the-steps)).

CHECK FOR UPDATES is 460 x 56px at body y 16 on the left. Under it the six
step rows, 460 x 48px from body y 88, 56px apart: a 48 x 48px number box,
the step's name, the version its target runs and the step's tag,
right-aligned, in the 10 x 20px face. The rows take no press. A bound servo node
or angle node adds a row under the six
([The servo node and the angle node](#the-servo-node-and-the-angle-node)). The card on
the right, 532px wide from body y 16 to 436, shows the current step; its
text runs in lines of 41 characters of the 12 x 24px face, 28px apart. The
current step's control, 500 x 64px, stands at body y 292, SKIP THIS STEP,
500 x 56px, at y 364, 16px over the card's foot. Text that does not fit
over the controls gives way: first the lines on what an update does and
the notes on the last card; the versions, the reasons and the results
stay. The footer ([The footer and the settings list](#the-footer-and-the-settings-list))
reads `[UPDATES] [CANCEL UPDATE] [OPTIONS]`; the middle slot is empty
unless a device's transfer runs. The IOmcu's, the C6 radio's and the
wireless devices' updates and reinstalls outside the order are on SINGLE
UPDATES, a page that OPTIONS' row Single updates opens
([Single updates](#single-updates)).

| Control | Action |
| --- | --- |
| `CHECK FOR UPDATES` | Asks GitHub once. `CANCEL` on the same key while the check runs. Drawn in the accent colour only while no step is current. Grey while an update of the IOmcu, the C6 radio or a wireless device runs. |
| The current step's control | A 2s hold that starts the step's update ([The steps](#the-steps)). Grey while a gate holds the step; a press of any length then puts the reason in the alert band. |
| `SKIP THIS STEP` | A tap passes the current step until the panel restarts; the next blocking step becomes current. |
| `SHOW SKIPPED STEPS` | On the last card while a step is skipped. A tap brings every skipped step back. |
| `SAVE A NETWORK: OPEN WI-FI` | On the last card, in the control's place, while no home network is kept. Opens WI-FI. |
| `CANCEL UPDATE` | In the footer's middle slot while a device's transfer runs. A tap ends the transfer before its last byte. From END on the device installs: the key is grey, and a tap puts `The device installs the update and cannot stop now: wait for its result.` in the alert band. |
| `OPTIONS` | Opens the list of Reminder at start, Releases and Single updates. Grey while a check, a download or any step's update runs, or a finger holds the step's control; a tap then puts `OPTIONS open with no check, download or update running.` in the alert band. A check that starts under the open list closes it. |

One finger at a time: while a finger is on a control, a second finger
starts nothing. STOP in the band is taken at any time.

![UPDATES' OPTIONS list](img/updates-settings.png)

| Row | Values | Default | Effect |
| --- | --- | --- | --- |
| Reminder at start | OFF, ON | ON | the start-up check and its reminder |
| Releases | STABLE, TESTING | STABLE | which releases a check reads ([The check](#the-check)); a change hides the last check's result, and a release found on the other setting is not offered |
| Single updates | - | - | a tap closes the list and opens SINGLE UPDATES ([Single updates](#single-updates)); with a value unsaved, the leave warning first, and its SAVE or DISCARD opens the page |

A change applies at once; SAVE in the list's strip keeps it, as on SETUP
([Keeping the values](#keeping-the-values)).

PANEL's card and the last card name the running version and the kept
home network. Both the check and the download need:

- a home network kept on WI-FI ([Home network](#home-network)).
  Without one, the card says `No home network saved: tap CHOOSE HOME NETWORK on WI-FI.`, the last card holds
  the button `SAVE A NETWORK: OPEN WI-FI` in the control's place, and
  CHECK FOR UPDATES is grey. The button
  opens WI-FI, whose home tag comes back here; the radio goes off on the way,
  as by any way off WI-FI. A check that ended for want of a network says
  `Save a network on WI-FI.` on PANEL UPDATE;
- the bench SAFE, the supply output and PROG 5V off and no log run open. Otherwise the
  key is grey and the card says `Wi-Fi requires SAFE, the supply output off,` and
  `and no open recording session.`;
- no update of the IOmcu, the C6 radio or a wireless device running and
  no panel install under way. During a device's transfer the key is grey
  and the card says `Waiting for the wireless device update to finish.`;
  the check at start waits the same way, and a check under way ends when
  such an update starts. The line names the update that holds the key:
  `Waiting for the IOmcu update to finish.` while the IOmcu's step reads
  `UPDATING`, `Waiting for the C6 radio update to finish.` from the C6
  update's start to the restart after it, and
  `Another check or installation runs: wait for its end.` when no step
  shows the update that holds it.

From the end of a C6 update to the restart after it (3,000ms on a SAFE
bench with the outputs off, else until it is) C6 RADIO reads `CHECKING`
and is the current step, on the carried version too: the last card does
not show in that time.

Downloading, like installing, also requires that no board drawing is being
fetched or saved.

### The steps

The current step is the step whose update runs; with no update running,
PANEL while its check runs; else the lowest-numbered step that blocks. An
update outranks the check: a device's ask and CANCEL UPDATE stay on the
card whatever the check does. The step list and the card are decided
every frame from what the panel knows: no step position is kept, so a
restart, a lost link or a failed step shows the right step without a
recovery path. A newer panel release found while a later step is current
makes PANEL current again: its image replaces the images the later steps
send.

| Step | Current while | Control |
| --- | --- | --- |
| 1 PANEL | a check found a newer release | `HOLD 2s TO DOWNLOAD & INSTALL` ([The download](#the-download)); the card names the release and says that the panel restarts into it |
| 2 IOMCU | the IOmcu runs another build than the carried one | `HOLD 2s TO UPDATE THE IOMCU` ([The IOmcu](#the-iomcu)); `The firmware on this panel is older.` in the warning colour for an older image |
| 3 C6 RADIO | the C6 reports another version than the release's C6 image, or the same one without the release's rcbench build | `HOLD 2s TO UPDATE THE C6 RADIO` ([The C6 radio](#the-c6-radio)); the card says `The panel restarts after this step.` |
| 4 DIAL | the connected Dial runs another version | `HOLD 2s TO UPDATE THE DIAL` ([The Dial](#the-dial)) |
| 5 POWER NODE | the connected power node runs another version | `HOLD 2s TO UPDATE THE POWER NODE` ([The sensor nodes](#the-sensor-nodes)) |
| 6 BALANCE NODE | the connected balance node runs another version | `HOLD 2s TO UPDATE THE BALANCE NODE` |

A check that found nothing newer, or failed, never blocks; nor does a
download that failed or was stopped, nor a download whose install failed.
PANEL then reads `CURRENT`, `NOT CHECKED` or `FAILED`, the card shows the
result, and CHECK FOR UPDATES is the way back. After a failed install the
card says `The installation failed, the panel keeps its firmware: try again.` and
`CHECK FOR UPDATES offers the release again.`; OPTIONS and the later
steps' controls are live. A step whose update ran and failed since the
panel's start stays current: its row reads `FAILED`, the card shows the
alert's line in the warning colour, and the hold is the retry.

A step's row names the version its target runs. A version too wide for the
room left of its tag is drawn in the 8 x 16 or the 6 x 12 face.

![Step 2: the IOmcu](img/updates-step-iomcu.png)

| Tag | Meaning |
| --- | --- |
| `NEXT` | the current step: its control is live, or grey with the reason on the card |
| `CURRENT` | runs the carried, the release's or the newest version; its number box is filled in the OK colour |
| `LATER` | a step after the current one with another version; while PANEL is current with a newer release, also IOMCU and every connected device: the release carries newer images for them |
| `UPDATING`, `CHECKING` | its update runs, or its image is downloaded, read from the SD card or checked ([Device images](#device-images)); or a short wait: the IOmcu's build check, Bluetooth LE's start, another update's end. The card says which; no control |
| `FAILED` | its last attempt since the panel's start ended without an install |
| `SKIPPED` | SKIP THIS STEP was tapped since the panel's start |
| `NOT CHECKED` | PANEL: no check result at this start |
| `NO LINK`, `NOT CONNECTED` | no IOmcu answers; a bound device is not connected |
| `NOT BOUND` | no device of the kind is bound on WIRELESS |
| `OFF` | a device is bound and its switch on WIRELESS is OFF: the panel runs no link to it |
| `NO BLUETOOTH` | a device is bound and ON, and Bluetooth LE cannot link it: the C6's link failed, or the host has no sync with the C6 |
| `NO FIRMWARE`, `BAD FIRMWARE`, `CHECK FAILED`, `USB ONLY`, `NO ANSWER`, `NO INTERNAL RAM`, `NOT REPORTED` | nothing to act on: the panel carries no IOmcu image, the carried IOmcu image fails its check, the IOmcu's build check gave no answer, the IOmcu takes no update over CAN, the C6 failed its link, the C6's link found too little internal RAM, the C6 named no version |

A step with nothing to act on is passed. While an update run stands after
a restart, the IOmcu without a link and a bound device that is not
connected wait instead: the card says `Waiting for the IOmcu to answer.`
or `Switch the Dial on and keep it within range.`, with SKIP THIS STEP,
and the step goes on by itself once the target links. Outside a run they
are passed and named on the last card. A bound device whose switch on
WIRELESS is OFF never waits, in a run or outside one: its row reads `OFF`
and the last card names it. Nor does a bound device that is ON while
Bluetooth LE cannot link it: its row reads `NO BLUETOOTH` and the last card
names it. While Bluetooth LE starts, a bound device that is ON waits in a
run.

![A step held while ARMED](img/updates-held.png)

A step whose gate the operator can clear is held: ARMED, an arm waiting,
the supply output or PROG 5V on, an open log run, Wi-Fi on, a board drawing being
fetched, a programmer that holds a port, a panel install. The control is grey, the card names the
reason, and a press on the control names it in the alert band. A hold
under way ends without firing when its step changes under the finger:
the gate closes, the link drops, a newer release comes in. It does not
come back with the state.

![The C6 radio's step](img/updates-step-c6.png)
![The Dial's step](img/updates-step-dial.png)
![The power node's step](img/updates-wiz-node.png)

While a device's transfer runs, the control shows its phase as SINGLE
UPDATES' row does: `DIAL UPDATE: CONNECTING`,
`PRESS THE DIAL TO ACCEPT: 27s`, `DIAL UPDATE 43%`. The card says how the
device accepts: `Press the Dial's screen button to accept. A 1s hold on it refuses.`
or `Hold the node's BOOT key 1s to accept.` CANCEL UPDATE stands in the
footer.

![The Dial asks for its press](img/updates-step-dial-ask.png)
![The power node asks for its BOOT key](img/updates-wiz-node-ask.png)
![The Dial takes the image: 42%](img/updates-wiz-dev-send.png)
![The Dial's step waiting in a run after a restart](img/updates-step-waiting.png)

SKIP THIS STEP sets the step's bit in a mask in RAM (random-access
memory), cleared at the panel's start and by SHOW SKIPPED STEPS. On the
IOmcu's step it also declines the IOmcu's offer UPDATES showed: neither
the opening nor its band line comes again for that offer
([IOmcu update](#iomcu-update)). A new offer brings the step back. An
update that runs is never skipped.

With no step current the card shows one of three headings:

| Heading | Shown while |
| --- | --- |
| `All firmware is current.` | PANEL reads `CURRENT` after a check, and every other step reads `CURRENT` or `NOT BOUND` |
| `Not checked for a panel release: tap CHECK FOR UPDATES.` | PANEL reads `NOT CHECKED` or `FAILED`, and every other step reads `CURRENT` or `NOT BOUND` |
| `No step is open.` | a step is skipped, or has nothing to act on for another reason than `NOT BOUND` |

Under the heading: the
running version, the home network, the last check's result, and the steps
that were passed: `Not connected: POWER NODE.`,
`No update here: C6 RADIO. The list names the reason.` (a device that
reads `OFF` or `NO BLUETOOTH` among them) and
`Skipped: DIAL.`, then the notes on the reminder and RELEASES. SHOW
SKIPPED STEPS stands under them while a step is skipped. CHECK FOR
UPDATES is drawn in the accent colour.

![The last card with the Dial skipped](img/updates-done.png)

### The servo node and the angle node

UPDATES does not update the servo node or the angle node. Each node that is
bound has a row under the six steps that says how it is updated: by USB
(Universal Serial Bus), with the web flasher. The update of the servo node
over Bluetooth LE is not offered. A node is bound once SETUP > WIRELESS keeps
its address, with its switch ON or OFF; a node that is not bound has no row.

The row has a 36 or 42px box that reads `USB`, the node's name, the version
the node reported, the tag `BY USB` at the right and under the name, in the 6 x
12px face, the address `Web flasher: subtilitas.github.io/rcbench/flash/`.
The name is `SERVO NODE`, or `SERVO NODE(9x)` once the node's INFO names that
board, and `ANGLE NODE`. The version is the node's firmware as `MAJOR.MINOR.PATCH`
while the node is linked and has sent its status, else `-`. The row is
information: it takes no press and has no control, and it is no step, so it
never becomes current and blocks nothing.

With one bound node the seven rows stand 50px apart and are 42px tall; with
two, the eight rows stand 44px apart and are 36px tall; the last row ends over
the footer. With none, the six rows keep 56px and 48px.

![UPDATES with a servo node(9x) and an angle node bound](img/updates-usb.png)

### After a restart

An update run has two restarts inside it: after the panel's install and
after the C6 radio's update. The run note in NVS (non-volatile storage)
keeps the fact that a run stands ([Installing: PANEL UPDATE](#installing-panel-update));
the steps are decided again from what the panel knows after the restart.

While a run stands and a step is left, UPDATES opens by itself once per
start, on the menu,
past the splash, with the bench SAFE, no arm waiting, the supply output
and PROG 5V off, the panel's radio wholly off and no panel install under way: the
conditions under which an IOmcu offer opens it. UPDATES opens once when
both are due: the run's opening comes first in the frame, the offer counts
as shown there, and UPDATES already shown in this start, by hand or for an
offer, spends the run's opening. A start that runs a run spends one of the note's 2
openings, so a run opens UPDATES at 2 starts at most, a power cut between
them included.

![Step 2 after the panel's restart](img/updates-run-iomcu.png)

While a condition holds the opening back, the alert band names it once,
and again when the reason changes:

| Band | Condition |
| --- | --- |
| `Update run: UPDATES opens once SAFE with every supply off.` | ARMED, an arm waiting, or the supply output or PROG 5V on or switching on |
| `Update run: UPDATES opens once the panel's Wi-Fi is off.` | a check, a download or the WI-FI screen has the radio on |
| `Update run: UPDATES opens after the panel firmware install.` | a panel download or install runs |

On another screen it waits without a line. The start-up check
([The check](#the-check)) does not run during a run, nor before the
start has read the run note: it switches the radio on and holds the
IOmcu's step.

During a run the IOmcu without a link and a bound device that is not
connected wait ([The steps](#the-steps)). The run ends, and the note is
erased, when:

- the home tag leaves UPDATES. The home tag over the OPTIONS
  list, SINGLE UPDATES or the devices' page closes that first and ends
  nothing;
- no step blocks any more, once the wireless devices' rows were published
  by the Bluetooth LE client: before that every device reads as not bound.
  This end comes before the opening: a start that finds no step left ends
  the run without opening UPDATES, as after a C6 reinstall with every step
  current.

The erase is a flash write, and a flash write stalls both cores, the
control task with its heartbeat and STOP among them. A run that ends
while the bench is ARMED, has an arm waiting or has a supply output on or
switching on keeps its note until the bench is SAFE with the outputs off.

Neither ends the run while a C6 update runs or its restart is due: the
note that update wrote for the start after it stands. A screen the panel
opens over UPDATES ends nothing: PANEL UPDATE, the IOmcu's progress, the
bus-fault screen. A build that went back finds the note naming another
version and erases it; its start opens nothing, and the band keeps the
`did not start` line. The console says each opening and each end:

    I (…) rcbench: update run: UPDATES opened
    I (…) rcbench: update run: ends, UPDATES left by the home tag
    I (…) rcbench: update run: ends, no step left
    I (…) fw_ota: run note: erased; the update run ends

Current limitations:

- A panel whose Bluetooth LE client is not set up publishes no device
  row and ends no run by itself: the home tag ends it, or the second
  start's opening is the last.
- On a trial start the note is read once the build is kept, up to 30s
  after the start. An IOmcu offer can open UPDATES before that; the run
  then opens nothing in that start, also when the home tag has left
  UPDATES before the note was read.
- Time from the panel's start to a linked Dial or node: not measured.

### The check

Releases are numbered by kind. An odd minor number is a testing release,
published on GitHub as a pre-release (0.21.x). An even minor number is a
stable release (0.22.x). A release candidate, `vMAJOR.MINOR.PATCH-rcN`
(0.24.0-rc1), is a testing release whatever its minor number: `STABLE`
never offers one, `TESTING` offers it when it is the highest release.

The panel joins the home network, sends one HTTPS (HTTP over transport layer
security) request and reads the newest release's tag from the answer.
RELEASES sets the request:

| RELEASES | Request | What is read |
| --- | --- | --- |
| `STABLE` | `GET https://github.com/subtilitas/rcbench/releases/latest` | The `Location` header of the redirect, which names the tag (`.../releases/tag/v0.20.0`). The body is not read. GitHub's latest release is never a pre-release. When that release is past the release line and newer than the running build, the `TESTING` request follows once ([The release line](#the-release-line)). |
| `TESTING` | `GET https://api.github.com/repos/subtilitas/rcbench/releases?per_page=5` with `Accept: application/vnd.github+json` and `X-GitHub-Api-Version: 2022-11-28` | `tag_name` and `draft` of each of the 5 newest releases by date in the JSON (JavaScript Object Notation) answer, testing or stable. The highest version among those that are no draft is the newest release, whatever their order; the highest of the release line among them is kept beside it. The answer is read in pieces of 4096 bytes up to the 5th release's end, and is not stored. |

Then the radio goes off. The join, the address and the request take 30s at
most, together. The join also asks an NTP server for the time; an answer
still owed when the check ends keeps the radio up for 30s at most from the
request ([PANEL: Time zone and the clock](#panel-time-zone-and-the-clock)). On either setting a release is offered only when it is of
the panel's release line and newer than the running build. The ESP32-P4
panel's line holds every release ([The release line](#the-release-line)).

Current limitation of both settings: if the home network's first DNS
(Domain Name System) server does not answer, it delays each name lookup by
about 7s, out of the check's 30s
([PANEL: Time zone and the clock](#panel-time-zone-and-the-clock)).

Current limitations of `TESTING`: GitHub answers 60 API requests an hour for
each public IP (Internet Protocol) address without an account, and the
devices behind one address share them. Each check is one request, and the
panel sends no retry. A release older by date than the 5 newest is not
seen, however high its version.

Current limitation of panels on 0.21.0 to 0.23.18, 0.23.17 and 0.23.18
among them: their `TESTING` check asks for 10 releases and refuses an
answer over 262,144 bytes. Whenever GitHub's answer for the 10 newest
releases is over 262,144 bytes, their check ends with `GitHub sent an answer the panel cannot use: try again later.` and `The download is too large for the panel.`. On
2026-11-27 that answer was 158,473 bytes. `STABLE` reads a redirect only
and is not affected. Such a panel then takes the next release by hand,
once: the release assets
`rcbench-panel-p4-vX.Y.Z.bin` and `rcbench-panel-p4-vX.Y.Z.bin.sig`
uploaded on the Wi-Fi page ([Wi-Fi: The page](#the-page)), or the
[web flasher](https://subtilitas.github.io/rcbench/flash/) over USB
([FirstRun.md](FirstRun.md)). The panel image has no SD card path: the
card's `BENCH/UPDATES` holds images for the wireless devices only.

Current limitation of panels on 0.23.18 and older: their `TESTING` check
refuses the whole release list when one tag in it is not
`vMAJOR.MINOR.PATCH`. While a release candidate (`v0.24.0-rc1`) is among
the 5 newest releases, such a panel set to `TESTING` shows `GitHub sent an answer the panel cannot use: try again later.` and `The version text has an invalid format.` and
is offered no release. `STABLE` is not affected. Load a release once by
hand, as above: upload on the Wi-Fi page, or the web flasher over USB.
From the release candidates on, the check passes over a tag it does not
read.

![A check under way](img/updates-checking.png)

The card shows the step (`Connecting to Workshop 2.4`, `Checking GitHub.`) and the
seconds left (`26s left`). The result stays on the card until the next
check; a check stopped for WI-FI clears once WI-FI's session has ended and
the radio is off:

![A newer release](img/updates-newer.png)
![Up to date](img/updates-current.png)
![A testing release found with RELEASES on TESTING](img/updates-testing.png)

| Card | Meaning |
| --- | --- |
| `Version 0.24.2 is available.` | The newest release is newer than the running build. PANEL's step becomes current with the download's hold. |
| `Up to date. Panel version: 0.24.1.` and `Latest release on GitHub: 0.24.1.` | The newest release is the running version or older. |
| `No newer release for the ESP32-S3 panel. Panel version: 0.22.0.` and `Latest release on GitHub: 0.23.0.` | A panel held to the 0.22 line only: the newest release is newer than the running build and past the release line. It is not offered, and the reminder at start does not open for it. |
| `Not connected: the password is wrong. Type it again.`, `Not connected: the network was not found. Move closer to the router.`, `Not connected: the router gave no address in 15s. Restart the router.`, `The home network was lost. Move closer to the router, connect again.` | The join failed, as on WI-FI. |
| `No answer within 30s. Check the internet connection, try again.` | The 30s ran out. |
| `No connection to GitHub. Check the internet connection, try again.` | The name lookup, the connection or the certificate check failed. |
| `GitHub refused the request (HTTP 404): try again later.` | An answer other than a redirect (`STABLE`) or other than 200 (`TESTING`). |
| `GitHub's request limit is reached: HTTP 403.` and `GitHub allows 60 API requests an hour per address.` | `TESTING`: GitHub answered 403 or 429, its limit for requests without an account. |
| `This firmware is no release, so no update is offered: load a release by hand.` and `Latest release on GitHub: 0.24.1.` | The running build's version does not parse. No release is offered. |
| `GitHub sent an answer the panel cannot use: try again later.` | The `Location` (`STABLE`) or the API's answer (`TESTING`) is missing or out of form; a second line says which (tables below). |
| `Wi-Fi switched off: bench ARMED.`, `...: a supply came on.`, `...: a recording session started.`, `...: STOP.` | The check ended for that. |
| `Stopped, the WI-FI screen uses Wi-Fi: tap WI-FI OFF there.` | WI-FI opened. The line clears once WI-FI's session has ended and the radio is off. |
| `Stopped, the IOmcu update has started: wait for its end, then try again.` | The IOmcu's update began. |
| `Cancelled.` | CANCEL. |
| `Wi-Fi could not start. Try again, or restart the panel.` | The radio did not come up. |
| `Wi-Fi could not start, too little memory is free. Restart the panel.` | The link to the C6 could not start: the panel had too little DMA-capable internal RAM for the SDIO card's start ([The ESP32-C6 radio: Failures](C6.md#failures)). |

![A check that found no answer](img/updates-failed.png)

The version text is read strictly: `v`, then MAJOR.MINOR.PATCH, digits only,
each number from 0 to 65535 in at most 5 digits and without a leading zero
(`v0.20.0`, not `v0.020.0`), then optionally `-rc` and N from 1 to 255
without a leading zero (`v0.24.0-rc1`, not `v0.24.0-rc01`, `v0.24.0-RC1` or
`v0.24.0rc1`), and nothing after it. A release is newer when its MAJOR is
higher, or MAJOR is equal and MINOR is higher, or both are equal and PATCH
is higher. With MAJOR.MINOR.PATCH equal, the final release is newer than
every release candidate of it, and rcN+1 is newer than rcN:
0.24.0-rc1 < 0.24.0-rc2 < 0.24.0.

| Second line | Meaning |
| --- | --- |
| `GitHub did not name the newest release (no Location).` | The redirect carries no `Location`. |
| `The address is too long.` | A `Location` longer than 75 bytes: the tag address and 24 bytes. |
| `A byte is outside printable ASCII.` | A space, a control character or a byte above 126. |
| `The address is in an unexpected location.` | Not `https://github.com/subtilitas/rcbench/releases/tag/...`. |
| `The version text has an invalid format.` | The tag fails the rule above. |

The API response under `TESTING` is parsed with the same strict checks. It needs status 200
and either a `Content-Length` from 1 to 1,310,720 bytes (5 times 256KiB)
or the chunked coding (`Transfer-Encoding: chunked`) with its releases
ending within 1,310,720 bytes. Nothing of it is stored: it passes through
the fetch's 4096-byte buffer in PSRAM. GitHub sends the chunked form when its cache does not hold
the request (`Cache-Control: max-age=60`) and the `Content-Length` form
from its cache. The 5 newest releases on 2026-11-27, v0.21.1 to v0.23.18,
were 95,618 bytes, the largest one, v0.23.18, 53,413 with 26 assets and
8,113 bytes of notes. An asset takes about 1,648 bytes of the answer: 5 releases of 152
assets and 8,113 bytes of notes each fit, 1,303,986 bytes. Reading
1,310,720 bytes within the check's 30s needs more than 44kB/s, as the
join and the address share the 30s; the panel's transfer rate is not
measured. Of each release, only its own `tag_name` and `draft` count: a
key in a nested object or inside a string is passed over. A release with
`draft` true is passed over. A `tag_name` string that is not a tag of the
form above, or is longer than 24 bytes, is a tag of a form this build does
not read: its release is passed over and counts among the 5 read, so a
new tag form never blocks the check. With no readable release left that is
no draft, the check ends with `The version text has an invalid format.`
when such a tag was passed over. A release out of the JSON form, including
a draft, causes the entire response to be rejected. No update is offered:
the second line says why. A 6th release and anything after the 5th is not
read.

| Second line | Meaning |
| --- | --- |
| `The response does not specify a size.` | Neither a `Content-Length` nor the chunked coding. |
| `The response is empty.` | A `Content-Length` of 0, or a chunked answer without a byte. |
| `The download is too large for the panel.` | A `Content-Length` over 1,310,720 bytes. |
| `Received less data than expected.` | The answer ended before its `Content-Length`. |
| `Received more data than expected.` | A read returned more bytes than asked for. |
| `GitHub did not name the release (no tag_name).` | A release has no `tag_name`, there is no release but drafts, or the answer ended before its array or its 5th release did. |
| `The response is not in the expected JSON format.` | Not an array of objects; a `tag_name` that is not a plain string (an escape, a control character, a number); a `draft` other than `true` or `false`; either key twice in a release; a control character in another string; a bracket closed by the other kind; nesting deeper than 32 levels. |
| `GitHub's list of releases is too long: load the release's file on WI-FI.` | The scan's own bound of 1,310,720 bytes: a chunked answer whose array or 5th release does not end within it. An answer within its `Content-Length` bound does not pass it. |
| `The version text has an invalid format.` | Every release that is no draft has a tag of a form this build does not read. |

### The release line

0.22 is the last release for the ESP32-S3 panel. Later releases are for the
7-inch ESP32-P4 display board from Waveshare.

The ESP32-P4 panel's line holds every release: a check offers any release
newer than the running build, on `STABLE` and on `TESTING` alike
(`FW_REL_LINE_CAPPED` 0 in `shared/fwupdate/include/fw_release.h`). The
card's foot is the reminder's and RELEASES' three lines, the last
`TESTING adds release candidates and odd minor numbers.`.

| GitHub names | ESP32-P4 panel on 0.23.0 |
| --- | --- |
| `v0.24.0`, `v1.0.0` | offered: `Version 0.24.0 is available.` |
| `v0.23.0` | `Up to date. Panel version: 0.23.0.` |
| `v0.22.1` | `Up to date. Panel version: 0.23.0.`: an older release is never offered |

The ESP32-S3 panel's line, 0.22 (release 0.22.0; in this tree
`fw_release_set_line_capped(true)`, which the host suite sets and the
ESP32-P4 build does not), offers a release of MAJOR 0 and MINOR 22 only,
newer than the running build, on `STABLE` and on `TESTING` alike
(`FW_REL_LINE_MAJOR` and `FW_REL_LINE_MINOR`). Its card's foot says so in
its first lines, `0.22 is the last release for the ESP32-S3 panel. Later
releases are for the 7-inch ESP32-P4 display board from Waveshare.`, and
its last line reads `TESTING also offers test releases. Both offer only 0.22.x.`:

| GitHub names | Panel on 0.22.0 | Panel on 0.22.1 |
| --- | --- | --- |
| `v0.22.1` | offered: `Version 0.22.1 is available.` | `Up to date. Panel version: 0.22.1.` |
| `v0.22.0` | `Up to date. Panel version: 0.22.0.` | `Up to date. Panel version: 0.22.1.`: an older release is never offered |
| `v0.23.0`, `v0.24.0`, `v1.0.0` | `No newer release for the ESP32-S3 panel. Panel version: 0.22.0.` | `No newer release for the ESP32-S3 panel. Panel version: 0.22.1.` |
| on `STABLE`, a tag out of form, such as `v0.22.1-beta1` | `GitHub sent an answer the panel cannot use: try again later.` and `The version text has an invalid format.` | the same |

With `TESTING`, when the highest of the 5 newest releases is past the
line, the highest release of the line among them stands in for it once it
is newer than the running build: beside a 0.23.0 pre-release, 0.22.1 is
offered to a panel on 0.22.0. `STABLE` reads GitHub's latest release; a
stable release older than a published one is not marked latest
([Building: Releases](Building.md#releases)). When the latest release is
past the line and newer than the running build, `STABLE` sends one request
more, the one `TESTING` sends, and offers the newest 0.22.x among the 5
newest releases when it is newer than the running build. That request counts
against GitHub's limit of 60 API requests an hour; when it fails, the card
reads as without it: `No newer release for the ESP32-S3 panel.`. With
nothing on the line newer than the running build, both settings end with
that line and name the newest release. The IOmcu takes the image this panel
carries, from the same release ([The IOmcu](#the-iomcu)).

Current limitation of the 0.22 line: the list holds the 5 newest releases
by date (`per_page=5`). A 0.22.x patch release with 5 or more releases
published after it is not found, on either setting.

### Single updates

SINGLE UPDATES starts one update or reinstall at a time: the IOmcu's, the
C6 radio's or a wireless device's. It opens from OPTIONS' row Single
updates and covers UPDATES' body. Every start is a 2s hold.

![SINGLE UPDATES](img/updates-single.png)

The card's place, 532px wide from body y 16 to 336, holds the heading
`Single updates and reinstalls. The steps on UPDATES are the normal way.`
and a line on what a reinstall does. The left column holds the IOmcu
section: its lines in the 10 x 20px face from body y 88, and its hold,
460 x 56px, at body y 380 ([The IOmcu](#the-iomcu)). Between them the
WIRELESS DEVICES entry: its heading at body y 236, its line at y 260 and
its button, 460 x 56px, at y 316
([The wireless devices](#the-wireless-devices)). Under the heading the C6
RADIO row: one line at body y 348 and its hold, 532 x 56px, beside the
IOmcu's ([The C6 radio](#the-c6-radio)). The footer reads
`[UPDATES] [ ] [BACK]`.

| Control | Action |
| --- | --- |
| `HOLD 2s TO UPDATE THE IOMCU` | Starts the IOmcu's update from the image this panel carries ([The IOmcu](#the-iomcu)). |
| `HOLD 2s TO UPDATE THE C6 RADIO` | Fetches the C6 radio's image of the release the panel runs and sends it to the board's ESP32-C6 ([The C6 radio](#the-c6-radio), [Device images](#device-images)). |
| `HOLD 2s TO REINSTALL THE C6 RADIO` | The same, while the C6 reports the release's version and build ([The C6 radio](#the-c6-radio)). |
| `WIRELESS DEVICE FIRMWARE` | Opens the page of the Dial's and the sensor nodes' firmware rows over this page ([The wireless devices](#the-wireless-devices)). While an update runs the button reads that row's label. |
| `BACK` | Closes the page: UPDATES shows again. |

One finger at a time: while a finger is on one of the holds, the entry or
BACK, a second finger starts nothing. The home tag closes the devices'
page first, then this page, then leaves UPDATES. Leaving UPDATES closes
the page, and a hold under way ends without starting anything. A check
or a download that starts while the page shows closes nothing; CHECK and
the download's hold are not on the page.

### The IOmcu

On SINGLE UPDATES, the left column shows the IOmcu's update: the version
the IOmcu runs (`Running: 0.24.0`), the version of the image this panel
carries (`Included: 0.24.1`), one line of state, and
`HOLD 2s TO UPDATE THE IOMCU`. The hold starts the update that UPDATES'
step 2 starts, with the same progress screen
([IOmcu update](#iomcu-update)). It also starts it after the offer was
declined. When the update ends, or the START request is consumed without
starting one, the screen returns to UPDATES, with SINGLE UPDATES closed.

![The IOmcu section with another build](img/updates-coproc.png)

The hold is enabled only under the condition in the table's last row.
Otherwise it is grey, and the line shows the first applicable reason in
this order. A tap or a hold on the grey button shows the same line on the
alert band, as the C6 radio's and the devices' grey holds do:

| Line | Condition |
| --- | --- |
| `This panel has no IOmcu firmware: install a panel release.` | The panel was built without the IOmcu's image. `Included: not known`. |
| `Waiting for the IOmcu update to finish.` | An update runs, an image found on trial is being kept, or a START is not taken yet. |
| `No IOmcu answers: check the CAN cable.` | No link, and no IOmcu of another protocol major answers. `Running: not known`. |
| `Waiting for the IOmcu's build check.` | An IOmcu answers; its build was not compared yet. |
| `Checking the IOmcu's build.` | The SHA-256 comparison runs. |
| `The version was not checked. The panel tries again when the IOmcu is back.` | The comparison ended without an answer. |
| `No update over CAN. Install firmware once via USB.` | The IOmcu has no update pages or no partition table. |
| `This panel has no IOmcu firmware for this board: install a panel release.` | The IOmcu reports a board (IDENTITY register 5) this panel build carries no image for. No update is offered: another board's image would put its pin map on this one. |
| `IOmcu runs the build included on this panel.` | The digests are equal: there is nothing to send. |
| `The update requires SAFE and the supply output off.` | ARMED, an arm waiting, or the supply output or PROG 5V on or switching on. The line names what is on: `the supply output`, `PROG 5V` or `the supply output and PROG 5V`. |
| `Waiting for the panel's Wi-Fi to switch off.` | A check, a download or the WI-FI screen has the radio on, or it is still switching off. |
| `Waiting: panel firmware installation is running.` | A panel install is under way. |
| `Outputs stay off. ARMED is blocked until the update ends.` | The hold starts the update. For an older image the line reads `The firmware on this panel is older.` in the warning colour; for the same version number `Same version number, but a different build.` |

The conditions are those of step 2 and of an offer's opening: another
build, the bench SAFE, the supply output and PROG 5V off, the radio wholly off and no
panel install. An IOmcu that runs the carried build gets no hold, and no
offer opens UPDATES for it. An IOmcu of another protocol major shows NO
LINK in the band and still takes the update; its offer opens UPDATES as
any other.

### Device images

The panel image carries the IOmcu images only. The C6 radio's, the Dial's,
the power node's, the balance node's and the display node's application
images are files of
the release the panel runs, tag `vMAJOR.MINOR.PATCH` or
`vMAJOR.MINOR.PATCH-rcN` of the panel's own version, which the web flasher and the release page offer as well:

| Step | File | Most bytes |
| --- | --- | ---: |
| C6 RADIO | `rcbench-c6-<esp_hosted version>.bin`, `rcbench-c6-2.13.0.bin` | 1,966,080 |
| DIAL | `rcbench-dial-<version>.bin` | 3,145,728 |
| DIAL, while the linked Dial's INFO names the Guition K518 | `rcbench-dial-k518-<version>.bin` | 3,145,728 |
| POWER NODE | `rcbench-node-pwr-<version>.bin` | 1,572,864 |
| BALANCE NODE | `rcbench-node-bal-<version>.bin` | 1,572,864 |
| DISPLAY NODE, the POWER NODE step while the bound power node is the ES3C28P display node | `rcbench-node-display-<version>.bin` | 1,572,864 |
| 1.85 NODE, the POWER NODE step while the bound power node is the Waveshare ESP32-S3-Touch-LCD-1.85 (board 3) | `rcbench-node-ws185-<version>.bin` | 1,572,864 |
| 1.69 NODE, the POWER NODE step while the bound power node is the Waveshare ESP32-S3-Touch-LCD-1.69 (board 5) | `rcbench-node-ws169-<version>.bin` | 1,572,864 |

A step's hold takes the image from one of three places, and the card names
the file and the place:

| Card line | Where the hold takes it |
| --- | --- |
| `The hold downloads rcbench-dial-0.24.1-rc8.bin from GitHub first.` | GitHub: the default with a home network kept. |
| `The hold reads BENCH/UPDATES/rcbench-dial-0.24.1-rc8.bin from the SD card.` | The SD card, folder `BENCH/UPDATES`: after a failed download, and always without a home network. The control reads `HOLD 2s TO UPDATE FROM THE SD CARD`. A failed card read sends the next hold to GitHub again. |
| `rcbench-dial-0.24.1-rc8.bin is downloaded and checked.` | The memory: an earlier hold fetched it. It stays in PSRAM (pseudo-static random-access memory) until the panel restarts. |

The download takes the panel's own download path ([The download](#the-download)):
the home network, `SHA256SUMS` of the release, then the file, each through
at most 3 redirects to GitHub's hosts over HTTPS, 180s at most from the
start. The file's `Content-Length` is over 0 and at most the step's most
bytes; the file goes into one PSRAM buffer of that length, and its SHA-256
must be the one `SHA256SUMS` names for it. The radio goes off after it, as
after a check. A card read takes the file of the same name from
`BENCH/UPDATES`; when that folder also holds a `SHA256SUMS` that names the
file, the file's SHA-256 must be that line's. Either way the image then
passes the checks the senders make: an ESP-IDF application of the
device's chip and project, its own appended SHA-256, for the Dial and the
nodes the role in its head, and the release's version. The checks and the
card read run on the task `devimg` ([Performance: Stacks](Performance.md#stacks)).

The image's release signature is checked as the panel image's
([SECURITY.md](../SECURITY.md)): the download fetches `<file>.sig` beside
the file, and a card read takes `<file>.sig` beside the file in
`BENCH/UPDATES`. A missing `.sig` is no signature; one outside 8 to 72
bytes, or one that does not verify under the release key, does not match.
While the build warns (`RCBENCH_SIGN_ENFORCE` 0, every build up to the
stable release that enforces it) such an image is kept and sent: the band
says `rcbench-dial-0.24.1-rc8.bin is not signed by the rcbench release key.`,
and the step's card reads `rcbench-dial-0.24.1-rc8.bin: not signed by the
rcbench release key. Not your own build? Take the release.`, or `Bad signature: take the release's file.`, in the warning colour. A build that
enforces it refuses the image with `V07`.

The control shows what runs: `DOWNLOADING 43%`, `CHECKING THE FILE`,
`READING THE SD CARD`. CANCEL UPDATE during a device's download, card read or check drops the
update the hold asked for and ends the download; an image that still
passes stays in memory for the next hold. Once the
image passed, the update the hold asked for starts by itself when its
gate is open; it waits up to 20,000ms for the radio to go off after the
download, and the panel ends the radio's time request for it. Any other
closed gate drops the start: the band names the reason, and the next hold
starts the update from the image in memory. Until the start, the row
and the step show the update as under way: no SKIP THIS STEP and no
other hold; on a wireless device's step CANCEL UPDATE drops the start.

A download needs what a check needs: a home network, the bench SAFE with
no arm waiting, the supply output and PROG 5V off, no log run, no other update and no
panel install. While ARMED no download starts: the step's hold is grey,
and a press names the reason in the band. ARMED, the supply, a log run,
STOP or WI-FI opening end a download under way. No output changes state
for a download, a card read or a check. One image is on its way at a
time.

![The Dial's step after a failed download: the hold reads the SD card](img/updates-step-dial-card.png)

A failed attempt shows on the step's card in the warning colour, with a
code of a letter and two digits; the step reads `FAILED` and its hold is
the retry from the next place:

| Line | Codes |
| --- | --- |
| `Download failed (D10): No connection to GitHub.` | `D` and the download's result, worded as the panel's own download ([The download](#the-download)): `D04` no home network kept, `D05` the gate, `D06` ended from outside (ARMED, the supply, a log run, STOP, WI-FI, CANCEL UPDATE), `D07` the join failed, `D08` the radio did not come up, `D09` the 180s ran out, `D10` no connection, `D11` an HTTP status refused, `D12` an answer out of form, `D13` `SHA256SUMS` missing or without the file's line, `D14` the SHA-256 differs from `SHA256SUMS`, `D16` no memory |
| `SD card failed (S02): BENCH/UPDATES/rcbench-dial-0.24.1-rc8.bin is not on the SD card.` | `S01` no card, `S02` no such file, `S03` the read failed, `S04` empty or over the step's most bytes, `S05` no memory, `S06` the card's `SHA256SUMS` out of form or naming the file twice |
| `Check failed (V05): The file is version 0.23.18; this release has 0.24.1-rc8.` | `V01` empty or over the most bytes, `V02` the SHA-256 differs from the card's `SHA256SUMS`, `V03` no application of the device's chip and project, or its own SHA-256 differs, `V04` another device's role, `V05` another version, `V07` no valid release signature in a build that enforces it |

The console names each step:

    I (…) devimg: rcbench-dial-0.24.1-rc8.bin: download of v0.24.1-rc8's file, job 3
    I (…) devimg: rcbench-dial-0.24.1-rc8.bin: 850816 bytes, SHA-256 as SHA256SUMS; checking
    I (…) devimg: rcbench-dial-0.24.1-rc8.bin: 0.24.1-rc8 850816 bytes, SHA-256 1a2b3c4d, from GitHub
    W (…) devimg: image 1: Download failed (D10): No connection to GitHub.

Current limitations:

- The time a download takes on a real network is not measured.
- A panel that runs a build no release has (a version without its tag)
  finds no file on GitHub: `D13`, as GitHub answers 404 for the release's
  `SHA256SUMS`. Its images come from the SD card.
- An image stays in PSRAM until the panel restarts, up to the four most
  bytes above together, 8,257,536 bytes.
- While `RCBENCH_SIGN_ENFORCE` is 0 an image without a valid release
  signature is sent after the warning: an SD-card image is then held to
  its size, its chip, project, role and version, its own appended SHA-256
  and a card `SHA256SUMS` that names it only ([SECURITY.md](../SECURITY.md)).

### The C6 radio

Under the heading, SINGLE UPDATES shows the board's ESP32-C6, which carries Wi-Fi and
Bluetooth: `C6 radio: 2.13.0. Release: 2.13.0b1.`, the version the C6
reported at the first start of its link since the panel started, or
`not reported`, and the esp_hosted version of the release's C6 image. A
version with an rcbench build carries it as `bN`; esp_hosted's own builds
and the C6 images of releases up to 0.24.1-rc2 carry none
([The ESP32-C6 radio: The C6 image](C6.md#the-c6-image)).
Under it `HOLD 2s TO UPDATE THE C6 RADIO`, or `HOLD 2s TO REINSTALL
THE C6 RADIO` while the C6 reports the release's version and build. In the
start after a C6 link failure, with Bluetooth off, the line shows in the
8 x 16 face with `Bluetooth is off, the C6 did not start: restart the panel.` under it
([The ESP32-C6 radio: Failures](C6.md#failures)). The hold
fetches the image first while it is not in memory
([Device images](#device-images)); the button then reads `DOWNLOADING 43%`,
`CHECKING THE FILE` or `READING THE SD CARD`, and the update starts once
the image passed its checks. While the update runs the
button reads `C6 UPDATE 37%`, the share of the image the C6 took. The
steps, their limits and how each ends are in
[The ESP32-C6 radio: The C6's firmware](C6.md#the-c6s-firmware).

![The C6 RADIO row with the C6 as shipped](img/updates-c6.png)

The hold is live only when none of the reasons below holds. Otherwise it is
grey, and a tap on it shows the first reason on the alert band:

| Band | Condition |
| --- | --- |
| `The C6 radio update is running.` | An update runs, or its image is on its way. |
| `The C6 radio did not answer. Restart the panel.` | The link to the C6 failed since the panel started; the C6 is held in reset. |
| `NOT ENOUGH INTERNAL RAM for the C6 radio's link. Restart the panel.` | The link's start failed with under 4,096 bytes of DMA-capable internal RAM in one block; the row reads `C6 radio: NOT ENOUGH INTERNAL RAM.` and UPDATES' step 3 `NO INTERNAL RAM`. |
| `The C6 update requires SAFE.` | ARMED, or an arm waiting. |
| `The C6 update requires the supply output off.` | The supply output or PROG 5V is on or switching on; the line names which. |
| `The C6 update waits: a run is being recorded. End it first.` | A log run is open. |
| `The C6 update waits: a board drawing is being downloaded or saved.` | A board drawing is being fetched or kept. |
| `The C6 update waits for the IOmcu update to finish.` | The IOmcu's update runs. |
| `The C6 update waits: panel firmware installation is running.` | The panel's download or install runs. |
| `The C6 update waits until Wi-Fi is off: wait, or tap WI-FI OFF on WI-FI.` | A check, a download or the WI-FI screen has the radio on. |
| `The C6 update waits: Bluetooth is starting.` | Bluetooth LE's start task `blestart` runs. |
| `The C6 update waits for the wireless device update to finish.` | A Dial's update runs or was asked for ([The Dial](#the-dial)). |
| `The C6 update needs the servo and ESC programmers left: LEAVE, on ESC WIRE PIN BACK.` | A KST, Hitec or ESC programmer holds a port, or a session starts. |
| `The C6 update waits for the C6 radio's last answer.` | A step of an ended update has not returned from its call. |
| `C6 radio updated. The panel restarts once SAFE with all outputs off.` | The update ended with a success and the panel's restart is due: 3s after the end at the earliest, and only on a bench that is SAFE with all outputs off. |

A C6 that reports no version, as the shipped one does, is offered the
update. A C6 that reports the release's version is offered the reinstall:
images of one esp_hosted version with other settings report the same
version, such as one with 3 Bluetooth LE connections and one with 5
([The ESP32-C6 radio: The C6 image](C6.md#the-c6-image)).
The alert band says how an update ended:

| Alert | Meaning |
| --- | --- |
| `C6 radio updated to 2.13.0. The panel restarts.` | Green. The C6 took and checked the image; the panel restarts 3s later, and the update run goes on after it ([After a restart](#after-a-restart)). |
| `C6 radio updated to 2.13.0. The panel restarts once SAFE with all outputs off.` | The restart waits: the bench is ARMED, an output is on or a programmer holds a port ([The ESP32-C6 radio](C6.md)). |
| `The C6 radio takes no update over SDIO. Flash it over header H4.` | The begin call failed or ran out: the C6's firmware has no update over SDIO ([The ESP32-C6 radio: Recovery over header H4](C6.md#recovery-over-header-h4)). |
| `The C6 radio does not answer, so Wi-Fi is off. Restart the panel.` | The link to the C6 failed. |
| `C6 update stopped: <reason>. Previous firmware is running.` | A write, the C6's image check or the activate call failed (`a write failed, try again`, `arrived damaged, try again`, `it did not start, try again`), or a step went unanswered past its limit (`no response`). |

From the update's start to the restart, ARM is refused with `Cannot switch to ARMED: the C6 radio update is running. Wait for its end.`, SUPPLY's OUTPUT ON with `Supply stays off: the C6 radio update is running. Wait for its end.`, PROG 5V ON with
`PROG 5V stays off: the C6 radio update is running. Wait for its end.` and a
programmer session's start with `Programmer not started: the C6 radio update is running. Wait for its end.`. Wi-Fi does not start, and the panel's install, the
GitHub check and the IOmcu's update wait.

### The wireless devices

The WIRELESS DEVICES entry on SINGLE UPDATES counts the devices:
`Connected: 1 of 3. Another version: 0.` names the devices that reported
a version and those whose row offers another version than the
release's. A tap on `WIRELESS DEVICE FIRMWARE` opens the page; while an update
runs the button reads that row's label.

![The WIRELESS DEVICES entry while the Dial asks for its press](img/updates-dial.png)

The page covers SINGLE UPDATES. It holds one row per device, at body
y 24, 104 and 184: DIAL FIRMWARE, POWER NODE FIRMWARE (DISPLAY NODE
FIRMWARE, 1.85 NODE FIRMWARE or 1.69 NODE FIRMWARE while the bound power node is that board) and BALANCE NODE FIRMWARE, and under them at y 264 the PRINTER FILES row
([Printer files](Printers.md#printer-files-of-a-release)). Each row's heading and line take 496px
from x 16, its hold 480 x 56px from x 528. A note under the rows says how
a device accepts an update. `BACK` in the footer's right slot and the home tag close the page
and show SINGLE UPDATES again; leaving UPDATES closes both. One update runs at a time: while one
runs, the other rows' holds are grey.

![The wireless devices' page](img/updates-devices.png)

| Control | Action |
| --- | --- |
| `HOLD 2s TO UPDATE THE DIAL` | Fetches the M5Stack Dial's image of the release the panel runs and sends it to the linked Dial over Bluetooth LE ([The Dial](#the-dial), [Device images](#device-images)). |
| `HOLD 2s TO REINSTALL THE DIAL FIRMWARE` | The same, while the Dial reports the release's version. |
| `HOLD 2s TO UPDATE THE POWER NODE` | Fetches the power node's image of the release and sends it to the bound power node: the C6 node's, or the display node's on the ES3C28P ([The sensor nodes](#the-sensor-nodes)). |
| `HOLD 2s TO REINSTALL THE POWER NODE` | The same, while the node reports the release's version. |
| `HOLD 2s TO UPDATE THE BALANCE NODE` | Fetches the balance node's image of the release and sends it to the bound balance node. |
| `HOLD 2s TO REINSTALL THE BALANCE NODE` | The same, while the node reports the release's version. |
| `HOLD 2s TO UPDATE FROM THE SD CARD` | On any of the rows above, after a failed download or without a home network: reads the image from the SD card ([Device images](#device-images)). |
| `HOLD 2s TO FETCH PRINTER FILES` | Fetches the label printer files of the release the panel runs and writes them to the SD card ([Printer files](Printers.md#printer-files-of-a-release)). |
| `CANCEL UPDATE` | In the footer's middle slot while an update runs; a plain tap. Before END it ends the update: the device drops what it took and keeps its firmware, and the band reads `<device> update stopped: canceled on UPDATES. Previous firmware is running.` From END on the device installs whatever comes: the key is grey, a tap puts `The device installs the update and cannot stop now: wait for its result.` in the band, and the result follows as without the tap. |
| `BACK` | Closes the page: SINGLE UPDATES shows again. |

### The Dial

The DIAL FIRMWARE row shows the M5Stack Dial's firmware:
`Dial: 0.24.0. Release: 0.24.1.`, the version the linked Dial's INFO
named, or `not connected`, and the version of the release the panel
runs. Beside it `HOLD 2s TO UPDATE THE DIAL`, or `HOLD 2s TO
REINSTALL THE DIAL FIRMWARE` while the Dial reports that version. The
Dial's INFO names no release candidate: a Dial on one reads as the final
release, and every rc of its MAJOR.MINOR.PATCH counts as the version it
runs.
The Dial and its update are in [The M5Stack Dial: Update over Bluetooth
LE](Dial.md#update-over-bluetooth-le).

While the update runs the button reads, one after the other:

| Button | Step |
| --- | --- |
| `DOWNLOADING 43%`, `CHECKING THE FILE`, `READING THE SD CARD` | the Dial's image is on its way ([Device images](#device-images)) |
| `DIAL UPDATE: CONNECTING` | the Dial's knob link ends, and the update connects to the bound Dial |
| `PRESS THE DIAL TO ACCEPT: 27s`, on a Guition K518 `TAP THE DIAL TO ACCEPT: 27s` | the Dial took BEGIN and asks for a press of its screen button, the K518 for a tap on its glass; the seconds are the Dial's |
| `DIAL UPDATE 37%` | the share of the image the Dial took |

The band says `Press the Dial's screen button within 30s to accept the
update.` when the Dial asks. The hold is live only when none of the
reasons below holds. Otherwise it is grey, and a tap on it shows the first
reason on the alert band:

| Band | Condition |
| --- | --- |
| `The device update is running.` | An update runs or was asked for. |
| `The device update requires SAFE.` | ARMED, or an arm waiting. |
| `The device update waits for the other update to finish.` | The C6's or the IOmcu's update, or the panel's download or install, runs. |
| `Connect the device on WIRELESS first.` | No Dial is linked, or its INFO has not come. |
| `This K518's firmware reads no tap to accept: flash it over USB once.` | The linked Dial is a Guition K518 on a version below 0.24.1; its row reads `K518: 0.24.0. Flash it over USB once.`, its step `USB ONLY` ([The update of the K518](Dial.md#the-update-of-the-k518)). |

The alert band says how an update ended:

| Alert | Meaning |
| --- | --- |
| `Dial updated to 0.24.1. It connects again by itself.` | Green. The Dial took, checked and installed the image and restarts; its knob link connects again from SETUP's values. |
| `Dial update stopped: <reason>. Previous firmware is running.` | The update ended without an install. |
| `Dial did not report after its update. Check its version on UPDATES.` | The link dropped after END, or DONE did not come in 15s, and no Dial reported its version within 60s. |

When the link drops after END, the Dial may be installing: the panel waits
up to 60s for the Dial's version, read from the Dial alone. A start of
another device's update within those 60s reports the wait first: the
Dial's version if it reported, else `Dial did not report after its
update. Check its version on UPDATES.` The image's version is reported as done;
another version as stopped, `connection lost: move it closer`.

| Reason | Cause |
| --- | --- |
| `no connection: move it closer` | no connection to the Dial within 30s |
| `no update service, flash it by USB` | the Dial connected without the update service: its firmware predates the update over Bluetooth LE and is flashed once over USB ([Dial, Flashing over USB](Dial.md#flashing-over-usb)) |
| `connection lost: move it closer` | the link ended during the transfer |
| `no answer` | the Dial did not answer a step within its limit or 3 polls in a row, or the Dial saw no write for 10s |
| `a write was refused, try again` | the host stack refused a write |
| `stood still for 30s, try again` | the Dial answered, but its next offset did not move for 30s |
| `canceled on UPDATES` | `CANCEL UPDATE` before END |
| `the bench is not SAFE, DISARM` | ARMED, or an arm waiting, when the update was to start |
| `image for another device` | the Dial refused the kind |
| `image too large, update by USB` | the Dial refused the size |
| `it runs this version` | the Dial runs the version, and the hold was no reinstall |
| `not accepted in 30s, try again` | no press on the Dial |
| `refused there: hold again if wanted` | the 1s hold on the Dial |
| `arrived damaged, try again` | the SHA-256 of what the Dial wrote differs |
| `its flash failed, try again` | the Dial's slot did not open, take a write or become the boot slot |
| `image refused, update by USB` | ESP-IDF's image check on the Dial refused it |
| `error 6` | another of the Dial's codes, such as 6 for a write out of order ([protocols/bleota](https://github.com/subtilitas/rcbench/blob/main/protocols/bleota/README.md)) |

While the update runs, ARM is refused with `Cannot switch to ARMED: a wireless device is being updated. Wait for its end.`, and the C6's update waits. The
supply's OUTPUT ON, PROG 5V ON and a programmer session's start are
refused with an alert that names the update, for example `Supply stays off: the Dial update is running. Wait for its end.`. The
panel's own download and install wait as well, with `Waiting for the
wireless device update to finish.`: their restart would cut the transfer,
and the device drops a partial image. The knob
does not drive the panel from the hold until its link connects again; that
gap is no loss error. The transfer time is not measured.

### The sensor nodes

The POWER NODE FIRMWARE and BALANCE NODE FIRMWARE rows show a node's
firmware: `Node: 0.23.18. Release: 0.24.1-rc8.`, the version the node's
STATUS packet named on the current link, or `not connected`, and the
version of the release the panel runs. A line wider than its 496px is
drawn in the 8 x 16 face.

A node names its release candidate from 0.24.1-rc8 on, as `-rcN` after its
version. An earlier node on a release candidate names MAJOR.MINOR.PATCH
alone, as a final release does. Another MAJOR.MINOR.PATCH than the
release's always updates. With the same one the rc decides, for the hold,
for `Another version` and for the step on UPDATES:

| The node names | The release is | The hold |
| --- | --- | --- |
| an rc | the same rc | reinstalls |
| an rc | another rc or the final release | updates |
| no rc | an rc | updates: the node runs the final release or an rc it does not name |
| no rc | the final release | reinstalls: a node on an rc it does not name reads the same as one on the final release |

The two roles'
images differ: the power node's row sends the power image, the balance
node's the balance image, and a node refuses an image of another update
kind. A C6 node switched to the other role keeps its image: when its
CONFIG names its update kind (bits 4-7), either row sends the image of
that kind. A node built before the kind names 0 and gets its row's
image. The kind is known from the node's first CONFIG after it connects
(asked at most twice, 2000ms each) and stays over the update's hold;
another address clears it.

The power node's row sends the image of the board the node's INFO names
(field `board`): `rcbench-node-pwr-<version>.bin` for the ESP32-C6-Zero
(board 1), `rcbench-node-display-<version>.bin` for the ES3C28P display
node (board 2), `rcbench-node-ws185-<version>.bin` for the Waveshare
ESP32-S3-Touch-LCD-1.85 (board 3) and `rcbench-node-ws169-<version>.bin`
for the Waveshare ESP32-S3-Touch-LCD-1.69 (board 5). The row names the
board of the image it sends:

| Image | Heading | Step and hold | Band |
| --- | --- | --- | --- |
| `rcbench-node-pwr-<version>.bin` | `POWER NODE FIRMWARE` | `POWER NODE` | `Power node` |
| `rcbench-node-display-<version>.bin` | `DISPLAY NODE FIRMWARE` | `DISPLAY NODE` | `Display node` |
| `rcbench-node-ws185-<version>.bin` | `1.85 NODE FIRMWARE` | `1.85 NODE` | `1.85 node` |
| `rcbench-node-ws169-<version>.bin` | `1.69 NODE FIRMWARE` | `1.69 NODE` | `1.69 node` |

The panel's console names the same boards. The hold and its progress name
the board as the heading does: `HOLD 2s TO UPDATE THE DISPLAY NODE`,
`HOLD 2s TO REINSTALL THE 1.85 NODE`, `DISPLAY NODE UPDATE 37%`. The BOOT
ask is the power node's (IO0 on the display node). Before the first byte the panel holds the image to
that board's chip and update kind; a mismatch ends the update with
`Display node update stopped: image for another board. Previous firmware
is running.` A board no image is for, the
discontinued C6-1.47 (board 4) among them, reads `NO FIRMWARE`, and a tap on
the hold says `This release has no firmware for this device: check for a newer one.` The
nodes and their update are in [The sensor nodes: Update over Bluetooth
LE](Nodes.md#update-over-bluetooth-le).

![The page while the power node asks for its BOOT key](img/updates-node.png)

While a node's update runs its hold reads, one after the other:

| Button | Step |
| --- | --- |
| `POWER NODE UPDATE: CONNECTING` | the node's own link ends, and the update connects to the bound node |
| `HOLD BOOT 1s ON THE NODE: 27s` | the node took BEGIN and waits for its BOOT key (GPIO9) held 1s; the seconds are the node's |
| `POWER NODE UPDATE 37%` | the share of the image the node took |

The balance node's row reads `BALANCE NODE UPDATE: CONNECTING` and
`BALANCE NODE UPDATE 37%`. The band says `Hold the node's BOOT key 1s
within 30s to accept the update.` when the node asks. The grey hold's
reasons are the Dial's ([The Dial](#the-dial)); `Connect the device on
WIRELESS first.` stands until the node is linked, its INFO taken and its
first STATUS packet on the link has named its version. A node image that
fails its check is no application of the node's chip (ESP32-C6, or
ESP32-S3 for the display node) and the project `rcbench-node` with that
node's role, is larger than the node's slot of 1,572,864 bytes, or its
appended SHA-256 differs.

From the hold to the end the node's own client keeps its link ended, as
the node's OFF does; SETUP > WIRELESS shows the node OFF meanwhile. That
end counts as no loss: the band shows no `POWER NODE LOST: SWITCH IT ON, OR MOVE IT CLOSER`, and the link
that comes back after the update reads no loss either. A power node's
readings and a balance node's reports stop from the hold until the node is
back. Once the update ends the node's client connects again from SETUP's
values, and the row's version comes from the first STATUS packet on the
new link.

The alert band's lines name the node: `Power node updated to 0.24.1-rc8.
It connects again by itself.`, `Balance node update stopped: <reason>.
Previous firmware is running.`, `Power node did not report after its
update. Check its version on UPDATES.` The reasons are the Dial's;
`not accepted in 30s, try again` means no BOOT hold of 1s on the node, and
`refused there: hold again if wanted` does not occur, as a node has no refusal key.

### The reminder

![The reminder](img/upd-remind.png)

The reminder is a box of 860 x 480px with its lines in the 12 x 24px
face. NOT NOW and NEVER REMIND ME are 398 x 56px side by side; the hold is
812 x 64px under them.

With Reminder at start on and a home network kept, the panel runs the check
once after each start. It waits for a moment the bench allows: the splash
gone, the bench SAFE, the supply output and PROG 5V off, no log run open, WI-FI closed
and no IOmcu update offered or running. If these conditions are not met within 10min, the check is skipped for
that startup.

When the check finds a newer release, the reminder opens on the menu
(OVERVIEW). It does not open while the bench is ARMED or an arm waits,
while the supply output or PROG 5V is on, or while the IOmcu's update is offered or
runs: those come first, and the reminder opens once they have gone and the
menu shows.

| Control | Action |
| --- | --- |
| `NOT NOW` | Closes the reminder until the next start of the panel. Leaving it by the HOME tag does the same. |
| `NEVER REMIND ME` | Switches Reminder at start off and asks for the save, which happens at the next moment the settings may be written ([Keeping the values](#keeping-the-values)). UPDATES' OPTIONS list switches it on again. |
| `HOLD 2s TO DOWNLOAD & INSTALL` | The same hold as on UPDATES. |

The start-up check shows nothing when it finds no newer release or fails.
Its result is on UPDATES.

### The download

The 2s hold confirms both download and installation. There is no further
question after the download. The
panel joins the home network within 30s, then fetches three files of the
release's tag over HTTPS, `SHA256SUMS`, `rcbench-panel-p4-v0.23.0.bin` and
its signature `rcbench-panel-p4-v0.23.0.bin.sig`.
GitHub answers each with a redirect to its file host; the panel follows at
most 3 redirects, and only to `github.com`, `release-assets.githubusercontent.com`
and `objects.githubusercontent.com`. Then:

1. `SHA256SUMS` is 4096 bytes at most, and holds exactly one line for the
   image's file name.
2. The image announces its size before a byte is kept. An image without a
   size, of 0 bytes, or larger than the slot (8,126,464 bytes) is refused.
   The image is kept in PSRAM (pseudo-static random-access memory).
3. The image's SHA-256 (Secure Hash Algorithm, 256 bits) must equal its line
   in `SHA256SUMS`.
4. Every check an uploaded image passes ([Installing](#installing-panel-update))
   runs, and the image must name the release's version.
5. The panel fetches the image's signature, `rcbench-panel-p4-v0.23.0.bin.sig`,
   by the same rules and verifies it ([The release signature](#the-release-signature)).
   An HTTP status other than 200 means no signature, and a body outside 8 to
   72 bytes a signature that does not match; the download goes on to the
   install either way. A connection that breaks, STOP or the time budget
   ends the download.

Only after these checks does installation begin, following the same steps
as INSTALL: the radio switches off completely, the image is written, the
panel restarts, and the trial startup begins. From the hold to the write,
nothing touches the flash.

![The download](img/panel-download.png)

| Step | Shown while |
| --- | --- |
| `Connecting to Workshop 2.4` | the join and the address |
| `Reading SHA256SUMS.` | the first file |
| `Downloading firmware.` | the image; the bar and `720896 of 1843200 bytes (39%)` count it |
| `Checking the SHA-256 checksum and firmware.` | the checks |

CANCEL ends the download. The download also ends on STOP, on ARMED, on the
supply output or PROG 5V coming on, on a log run opening, on a board drawing being
fetched, and after 180s from the hold. The running build stays, and CLOSE
goes back to UPDATES, or to the menu when the hold was the reminder's.

![A download that stopped](img/panel-download-failed.png)

| Line | Meaning |
| --- | --- |
| `The release's checksums do not read: try again later.` | `SHA256SUMS` missing (`HTTP status 404.`), over 4096 bytes, `A checksum line has an invalid format.`, `No checksum entry for this firmware.` or `Two checksum entries for this firmware.` |
| `The download is damaged (SHA-256). Load it again.` | The image is not the one the release lists. |
| `The firmware did not pass the panel's checks: load it again.` | One of the image checks refused it. |
| `GitHub refused the request (HTTP 404): try again later.` | An answer to the image other than the file or a redirect. |
| `GitHub sent an answer the panel cannot use: try again later.` | `More than 3 redirects.`, `GitHub sent the panel to an address it does not trust.`, `The address is too long.` (a `Location` over 2048 bytes), `The response does not specify a size.`, `The response is empty.`, `The download is too large for the panel.`, `Received less data than expected.`, `The firmware file specifies a different version.` |
| `Too little memory for the firmware: restart the panel.` | PSRAM had no room for the announced size. |
| `No answer within 30s. Check the internet connection, try again.`, `No answer within 180s. Check the internet connection, try again.` | The join's 30s or the download's 180s ran out. |

Current limitations:

- The check's and the download's durations on a real network are not
  measured.
- No certificate's dates are checked: mbedTLS is built without its expiry
  check (`CONFIG_MBEDTLS_HAVE_TIME_DATE` off, ESP-IDF's default).
- A release whose assets are not named `rcbench-panel-p4-vX.Y.Z.bin` and
  `SHA256SUMS` cannot be downloaded.

## Outputs

Open OUTPUTS from its SETUP tile, the TARGET row on MOTOR & ESC, the first
entry of SERVO's PORT list while no pin is bound as SERVO PWM, or `OPEN OUTPUTS`
on RECEIVER's tab MAPPING. Its
home tag returns to the screen that opened it. Over the
open protocol list the home tag closes the list, choosing nothing, and the
screen stays. The screen shows the protocols assigned to IOmcu pins, the pins each
protocol drives, and the programming ports. From SETUP it opens on the
[overview](#the-overview-off): OFF selected, every bound pin named by its
protocol, and no pin editable until a protocol is picked. From a TARGET row
it opens on what that workbench drives:

| Opened from | Opens on |
| --- | --- |
| SETUP's OUTPUTS tile | the overview, OFF |
| MOTOR & ESC's TARGET row | the protocol the throttle's pins are bound as; the PROG PORT entry of a DShot port with no pin beside it; the overview while they are bound as several (`MIXED`), two ports drive the throttle, or none is known |
| SERVO's PORT list, RECEIVER's MAPPING | SERVO PWM |

![Outputs](img/outputs.png)

The screen provides two views of the same binding. A board with a drawing or a shape
gets [the board view](#the-board-view): the board is the pin control. A board
with neither, and the [rbmod carrier](#on-the-rbmod-carrier), get
[the grid view](#the-grid-view).

Pins are grouped by protocol. This follows the wiring task: for example,
four servo leads followed by one ESC (electronic speed controller). Select
the protocol, then its pins, rather than configuring eight independent
slots. More than one protocol can be bound at once, and a pin belongs to
at most one of them.

Each ticked pin becomes one slot on the [OUTPUTS page](Link.md#page-map), in
pin order across every protocol, taking channels from zero upward — so the
lowest ticked pin is channel 0 whatever order the screen was touched in and
whichever protocol holds it. Eight slots and eight channels are the budget,
shared. PPM renders eight channels on its one pin, so a bench with PPM on it
has room for nothing else. It runs at 40Hz, not the 50Hz the pulse drivers
use: eight channels need 23,300us of frame and 50Hz gives 20,000.

S.BUS and S.BUS FAST put one S.BUS frame on one pin: the bank's channels 1
to 8 as S.BUS channels 1 to 8, in a frame every 14,000us (S.BUS, 71Hz) or
every 7,000us (S.BUS FAST, 143Hz). Like PPM they take 8 channels on one pin,
so one pin is the most and no other pin can be bound beside them, except COPY S.BUS pins (a current limit: S.BUS and PWM outputs are not bound at the same time). Both are
rows of a second column of the protocol list while the IOmcu reports
`LINK_CAP_SBUS_OUT` (link 4.52, [S.BUS output](Link.md#sbus-output)); an
IOmcu without it, and the module of boards 3 and 4, shows the first column's
8 entries. S.BUS carries servos only: the throttle role is refused on it. The
PROG PORT entries move to a third column. The list's first column ends in
the 8th row, 8 x 48px.

COPY S.BUS is the third row of that second column. It is in the list while
the selection holds an S.BUS or S.BUS FAST pin, and not otherwise. A pin bound
as COPY S.BUS is a PWM output at 50Hz that carries the pulse of one channel of
the S.BUS line, the value the frame carries for that channel through the same
endpoints and slew ([PWM copy of an S.BUS channel](Link.md#pwm-copy-of-an-sbus-channel)).
It renders no channel of its own: it takes one of the 8 slots and none of the
8 channels, so the S.BUS pin and up to 7 copies fill the page. Ticking a pin
opens a list of 9 rows, 48px tall: CH 1 to CH 8 in two rows of four and REMOVE,
under the title `COPY S.BUS  GPIO n`. A tap on CH n writes the binding with
that channel; a tap on the channel the pin has closes the list and writes
nothing; REMOVE unbinds the pin. A channel another copy has is dimmed and takes
no press: the IOmcu refuses a second copy of one channel. A press off the list,
and the home tag, close it without a write. PORT PWM OFF is a stop and acts on
its press while this list, the pin card or the protocol list is open: the list
closes and the segment takes the press. The same list opens on a tap on a
ticked COPY S.BUS pin on the grid and on a key of the board view, and its rows
are on the Dial's list there. The pin's cell says `COPY S.BUS CHn` where other
pins say their pad, and in the cells of other protocols; the key's tag reads
`COPY`. Taking the S.BUS pin away, unticking it or moving it to another
protocol, drops the copies. With COPY S.BUS selected and no S.BUS pin, no pin
can be ticked and the reason reads `COPY S.BUS NEEDS AN S.BUS PIN`.

![A copy's channel list on the grid](img/outputs-grid-copy.png)

![A copy's channel list on the board](img/outputs-copy.png)

SERVO PWM and MOTOR PWM are the same pulse at the same 50Hz and differ in
what the channel is for. A servo channel centers when nothing commands it; a
motor channel stops. Nothing in the pulse says which is on the pin, so the
entry says it: bind an ESC as MOTOR PWM and a control surface as SERVO PWM.
The MOTOR & ESC throttle drives every channel bound as a motor — MOTOR PWM
and the DShot entries — and leaves the servo channels alone.

A MOTOR PWM channel sends 0% throttle as the Idle pulse and 100% as the
Full pulse: 1000us and 2000us by default, set under MOTOR & ESC, OPTIONS, in
steps of 10us (Idle pulse 800 to 1600us, Full pulse 1400 to 2400us). The
two settings reach the channels bound as a motor and no others: a SERVO PWM
channel keeps 1000 to 2000us, or the range the SERVO screen sends for the
servo chosen there. An edit reaches the IOmcu 300ms after the last
change while the bench is SAFE; one made while it is ARMED waits for the
switch to SAFE. An IOmcu that links up is brought to the two settings before
the bench drives it: with the bench already ARMED, the IOmcu is held
SAFE until it has them. An Idle pulse that is not 100us or more below the Full pulse is not sent, and the
band says `Not sent: Idle pulse is less than 100us below Full pulse. Lower Idle pulse.`.

An ESC whose throttle range was calibrated on a transmitter takes that
transmitter's shortest pulse as zero. An Idle pulse above it reads to the ESC
as throttle not at the bottom, and the ESC does not arm; an ESC may beep
rapidly in that state. Set the Idle pulse at or below the transmitter's
shortest pulse and the Full pulse at or above its longest: for a transmitter
that sends 985 to 2012us, 980us and 2020us.

When the protocol can take no more pins, the reason is under the count in amber:
`NEEDS 8 CHANNELS, 4 FREE`, `ALL 8 SLOTS IN USE`, or `SERVO PWM USES 8
PINS`. A board drawn entirely in grey with nothing beside it reads as a
fault, and PPM greys the whole board whenever anything else is bound.

![Eight of eight slots in use](img/outputs-full.png)

The protocol list gives direct access to all eight choices:

![The protocol list](img/outputs-protocol.png)

Reserved pins are shown and cannot be ticked. GPIO 3 carries the safety heartbeat
and GPIO 8 to GPIO 12 are the CAN (Controller Area Network) controller. In the
[grid view](#the-grid-view) each says so under its name; in the
[board view](#the-board-view) its pad carries a red cross and has no key. Hiding them would leave an operator hunting for GPIO 10
and finding a gap. [DShot and the output drivers](DShot.md#which-pin) has the
whole map.

The pin of the IOmcu's programming port, GPIO 13 by default, cannot be
ticked either. The grid names it `PROG PORT`; the board's key is grey with
the tag `PORT`, and `PROG PORT` stands in the list IN USE:

![GPIO 13 held by the programming port](img/outputs-prog.png)

A stored binding that holds that pin keeps it: the port then has no pin, and
the programmer's CONNECT ends with the line for a port without a pin
([the port](ServoProgrammer.md#the-port)).

A pin SETUP > SENSORS or SUPPLY's PD mini settings holds is shown the same way and cannot be ticked:
the grid's cell is red and struck through with the holder under its name, and
the board's key is grey with the holder's [tag](#the-board-view), its name in IN USE:

| Holder | Pins | While |
|---|---|---|
| `SENSOR BUS` | Sensor SDA and the Sensor SCL after it, GPIO 16 and GPIO 17 by default | INA228 or AS5600 is ON, or an INA3221 is fitted on SENSORS |
| `PD MINI` | PD mini TX and PD mini RX | PD mini is ON with both pins set, on two pins |
| `PHASE TAP` | Tap pin, GPIO 22 by default | Phase tap is ON |

These are the pins the IOmcu reserves from the outputs for those parts.
While the IOmcu answers, each part's cells show the pins its page holds
by that page's last read or acknowledged write. If a move to new pins is refused, the IOmcu retains the old pins and leaves
the requested pins free. A part
the IOmcu refused holds nothing: a tap on an ADC (analogue-to-digital
converter) pin from GPIO 26 to GPIO 29, a tap whose pin the IOmcu reports
refused, a sensor bus no part of which the page enables, any part on an
IOmcu without its page. With no IOmcu answering, or before the first read
of a page, the cells follow the settings: Sensor SDA at -1 holds nothing,
nor does the PD mini with either pin at -1, nor a tap on an ADC pin, nor
a part whose row SETUP marks as not taken. A row stepped on SETUP frees
the old pin and holds the new one once the page holds it, with no
restart. A binding that already holds the pin keeps it, as against the
programming port; the IOmcu then refuses the part its pin, and SETUP
marks the row.

![The sensor bus, the PD mini and the phase tap on their pins](img/outputs-iface.png)

### The PROG PORT entry

The protocol list of OUTPUTS ends in one PROG PORT entry per programming port the
IOmcu reports: 4 from protocol 4.26, 1 on an older build. While the count
is not known (no link, the page not read since the link came up) the list
holds one entry, for port 1. An IOmcu older than protocol 4.13 has no
programming port, and the list holds no entry. With more than one the
entries are named `PROG PORT 1`, `PROG PORT 2`, `PROG PORT 3` and
`PROG PORT 4`. A programming port is an
output of its own kind, no slot and no protocol
([Link](Link.md#the-programming-ports)). Every entry has the same rows:

| Row | What it shows and does |
| --- | --- |
| PIN | `PIN GPIO 13` and its pad, `SET A PIN` in amber for a port without one, `GPIO 14 IN USE: TAKE ANOTHER` for a pin the IOmcu does not hold, `NO PIN KNOWN` before the first read. The keys of [the board view](#the-board-view) set it; the row takes no tap |
| FUNCTION | a choice face with what the pin carries while no programming session holds it. A tap opens the list over the rows under it: SERVO PWM, NONE, and on an IOmcu of protocol 4.28 or later DSHOT150, DSHOT300 and DSHOT600. A tap on an entry asks the IOmcu for it and shuts the list; a press beside the list shuts it and reaches nothing under it. The face is drawn sunk and dim, and takes no tap, while the row is locked |
| WATCHED BY | the INA3221 channel that watches the port in SETUP > SENSORS, `WATCHED BY INA3221 0x41 CH2`: the lowest channel with a shunt on a fitted part; `WATCHED BY NO CURRENT CHANNEL` while none does |
| SERVO TESTER | OUTPUTS \| PORT n: the tester's target ([the target](ServoProgrammer.md#the-target)) |
| PORT PWM | ON \| OFF: the pulse of the port that is the tester's target. ON takes a tap; OFF acts on the press, whatever other fingers hold |

In the board view the rows stand in the column left of the board and the
keys set the port's pin. In the grid view the rows stand under the list, the
cells are drawn as the overview names them with the port's own pin lit, and
no cell takes a tick: a board with no drawing has no way to pick a port's pin.

| Function | The pin | Pin rule |
| --- | --- | --- |
| SERVO PWM | the servo pulse from the PWM generator, while the bank is ARMED for the servos and PORT PWM is ON on the tester's port; low otherwise | a PWM pin, on no slice of a PWM output and on no compare register of another SERVO PWM port |
| NONE | an input with its pull-down; no pulse | any free header pin |
| DSHOT150, DSHOT300, DSHOT600 | plain DShot at 150, 300 or 600kbit/s, a frame every 1ms while the bank is ARMED for the throttle; no frame otherwise. MOTOR & ESC drives it ([TARGET](#target-names-the-protocol-and-the-pins)) | any free header pin a PIO block reaches; no slice rule |

Port 1 starts as SERVO PWM on GPIO 13, ports 2 to 4 as NONE with no pin. The
IOmcu keeps each port's pin and function in its flash with the outputs'
binding, so they belong to the board, not to the panel. Tapping FUNCTION or a key in the board view submits a request: the panel writes them on a bench at
rest (SAFE, no test, no sweep, no servo programmer session) and says how
the ask stands in the amber line: `THE IOMCU DID NOT TAKE IT: TAP AGAIN OR CHOOSE ANOTHER`, `IOMCU LOST, NOTHING WRITTEN: CHECK THE CAN CABLE, TAP AGAIN`, or what holds it: `WAITING FOR SAFE`, `WAITS: END THE SERVO TEST OR SWEEP`, `WAITS: LEAVE KST ON SERVO FIRST`, `WAITS: LEAVE HITEC ON SERVO FIRST`, `WAITS: LEAVE THE ESC PROGRAMMER FIRST` or `WAITS UNTIL THE PORTS ARE READ`. `WAITS: SWITCH TO SAFE, END TEST, SWEEP AND PROGRAMMING` stands for at
most a control pass, until the panel has judged the ask. If the port is the tester's target, it is released for the write: its
pulse is switched off and the target changes to the outputs. The port is
selected again afterward.

![The PROG PORT entry](img/outputs-port.png)

![PROG PORT 2 as DSHOT300, the FUNCTION list open](img/outputs-port-dshot.png)

The amber line below the rows shows the first applicable reason:

| Line | When |
| --- | --- |
| `SERVO PROGRAMMING HOLDS THE PORT: LEAVE IT FIRST` | a KST or Chaservo session holds a port |
| the ask's line | the last ask for this port waits, was refused or lost |
| `PORTS NOT READ YET: WAIT A MOMENT` | the page not read since the link came up: FUNCTION takes no tap |
| `ESC PROGRAMMING HOLDS A PIN: TAP BACK OR PIN BACK THERE` | an ESC signal-wire session holds a pin |
| `HITEC PROGRAMMING HOLDS A PORT: LEAVE HITEC FIRST` | a Hitec session holds a port |
| `LOCKED: DISARM, OR WAIT FOR THE TEST OR SWEEP TO END` | ARMED, or a test or a sweep runs |
| `SERVO TESTER DRIVES PROG PORT n`, on the carrier `J1-n PROG PORT` | the tester drives another port, port n |
| `THE SERVO TESTER REQUIRES FUNCTION SERVO PWM` | the port is NONE or DShot: the tester takes it as no target |
| `SERVO PWM ONLY: UPDATE THE IOMCU (0.22.0) FOR MORE` | the IOmcu has no FUNCTION: every port is SERVO PWM and the row takes no tap |
| `SERVO TESTER DRIVES PROG PORT n` | the tester drives this port, port n: FUNCTION takes no tap |
| `PORT PWM: CHOOSE A PROG PORT WITH PORT ON SERVO FIRST` | PORT PWM on a port that is not the tester's target |

![PROG PORT 2, NONE, its ask waiting](img/outputs-port2.png)

The tester's two segments do not write a page from this screen: the
settings are kept in NVS, and the panel takes them to the IOmcu on a bench
at rest. Selecting the entry does not write anything, and it has no LAST WRITE
indicator.

SERVO PWM and MOTOR PWM run on the PWM slices, and the IOmcu refuses
two bindings there ([Servo PWM](DShot.md#servo-pwm)). Under those two
entries the screen holds such a pin, as it holds a pin of another protocol:
grey, no tick, and the pin it clashes with named under its name.

| Cell | Line after a tap on it | Rule |
| --- | --- | --- |
| `SLICE OF GPIO 13` | `GPIO 28: SHARES PWM SLICE WITH PROG PORT GPIO 13` | the pin shares a slice with a SERVO PWM programming port's pin while the port holds it, checked against every port the IOmcu reports; GPIO 13 and GPIO 28 are slice 6. A NONE or DShot port's pin is under no slice rule |
| `PWM CH OF GPIO 0` | `GPIO 16: SAME PWM CHANNEL AS GPIO 0` | the pin shares a compare register with a pin bound as SERVO PWM or MOTOR PWM: GPIO 0 and GPIO 16, GPIO 1 and GPIO 17, GPIO 2 and GPIO 18, GPIO 4 and GPIO 20, GPIO 5 and GPIO 21, GPIO 6 and GPIO 22 |

The line stands under the protocol, in amber, until the next pick, the next
tick that lands, the next visit to the screen or a change of board. A line
on the protocol's own budget (`ALL 8 SLOTS IN USE` and the others) comes
first. DShot and PPM run on PIO (programmable I/O), not on a slice, and are
offered both pins.

Limitation: the slice rule needs the programming port's pin, which the panel
reads from the IOmcu. Until that reading arrives, up to 500ms after
the link comes up or the port's pin changes, GPIO 28 is offered, and a tap on
it ends in `LAST WRITE: REFUSED`. Other IOmcu checks, such as the
SERVO page's frame rate on a pin shared with MOTOR PWM, also refuse with no
reason on this screen.

The pad number below each pin matches the number printed on the board, so
you can identify the same pin by its pad number or GPIO (general-purpose
input/output) number.

Ticking or unticking a pin writes the binding immediately, without an APPLY
step. This keeps the displayed selection tied to the binding sent to the
bench. The panel then reads both pages back and displays the binding held by the
IOmcu. LAST WRITE below the protocol shows the result:

| LAST WRITE | Meaning |
| --- | --- |
| `NONE YET` | nothing has been written since the panel started, or a write was not sent because the binding on the screen was not one a read confirmed |
| `WRITTEN` | the IOmcu acknowledged every exchange of the write |
| `NO LINK` | an exchange of the write got no answer within 1000ms, or the link was down |
| `REFUSED` | the IOmcu answered and refused: a pin it cannot bind, a change while the bench is ARMED, or a frame rate it could not put back |

To an IOmcu speaking protocol 4.10 the binding is written whole: the
two pages are prepared beside the ones in force and taken together by one
commit ([Link](Link.md#a-binding-taken-whole)). `NO LINK` and `REFUSED` then
leave the binding in force exactly as it was, except when the one
acknowledgement of the commit is lost: the binding is then in force, the
screen says `NO LINK`, and the read at the next link-up shows it. An older
IOmcu takes the pages one entry at a time, and a write that stops part
way leaves the entries before it in force.

Selecting a protocol does not write anything. It chooses the pins shown
as ticked and the protocol to which the next tick assigns a pin. Nothing is dropped:
the pins ticked for the protocol being left stay bound, and the pins of the
one arrived at come back as they were. A selector that retargeted the current
pins would make binding a second protocol mean unbinding the first. On entry
the list shows OFF, the overview. A protocol picked stays selected across
read-backs of the same board. Both views show one selection.

`DSHOT600 BIDIR` and `DSHOT300 BIDIR` are the longest entries, 14 characters:

![The longest protocol name in the list](img/outputs-bidir.png)

### The grid view

OUTPUTS uses the grid view for the rbmod carrier and for boards that
provide neither a drawing nor a shape. It does not infer pad positions.

![The grid on a board with no shape](img/outputs-grid.png)

The left column is 300px wide: the PROTOCOL label, the protocol list's
face (300 x 64px), the count and the reason under it in 10 x 20, and
LAST WRITE at the column's foot with the result in 20 x 36. The pins take a
grid of 4 columns of 7 cells, 167 x 64px each (25.1 x 9.6mm), 8px apart
across and 6px apart down, from x 324. A cell holds a 24px tick box, the
pin name in 16 x 28 (`GPIO 28`, 112px) and, under them, what holds the pin or its pad in
8 x 16, 18 characters at most. The grid's last row ends at body y 492,
4px above the alert band. The open protocol list holds the 8 protocols in
a column of 48px rows (7.2mm) from the face's top and the PROG PORT
entries in the last column of the same rows beside it, after the S.BUS column
where the IOmcu has one; with 4 entries and no S.BUS column the
list is 600 x 392px and ends at body y 436. No cat is drawn on it.

A pin another protocol holds is drawn with its tick box filled grey and that
protocol's name under it, in full ink in every protocol's view, where a free
pin shows its pad number; the name is dim while the binding is not confirmed.
That is a choice: a tap on the cell asks to move the pin to the protocol
selected, on a card beside the cell
([Moving a pin between protocols](#moving-a-pin-between-protocols)). A
reserved pin is drawn red and struck through because it is the wiring
rather than a choice. A tap on a cell a programming port or an interface
holds puts the reason under the count, `GPIO 13: PROG PORT. FREE IT ON
ITS ENTRY` or `GPIO 16: SENSOR BUS, SET ON SENSORS`.

Each cell shows one of four states: ticked
in this protocol, held by another and named, reserved and struck through, or
free and showing its pad number.

### On the rbmod carrier

On the [rbmod carrier](Carrier.md), every connection is soldered to a fixed
pin. Pins cannot be chosen on the panel. The panel takes the board from IDENTITY register 5
on the IOmcu's link (board 2).

![OUTPUTS on the carrier](img/outputs-rbmod.png)

- The grid has four cells: J2-1 to J2-4 on GPIO 5, 4, 2 and 1, J2
  positions 1 to 4, the name on top and the GPIO under it. A tap gives
  the selected protocol to the output. The bound outputs take slots and
  channels in the order J2-1 to J2-4, and an unbound output takes none:
  with only J2-3 bound, J2-3 is channel 0.
- Right of the grid J2 and J1 stand as the case's bottom wall shows them
  ([The ports beside a pin](#the-ports-beside-a-pin)).
- A protocol takes at most the 4 outputs: `SERVO PWM USES 4 PINS`.
- J2-1 and J2-2 are PWM slice 2 and share one frame rate. A surface
  protocol and a throttle protocol on the two together are refused. The
  cell reads `SLICE OF J2-2`, and a tap on it
  `J2-1 GPIO 5: SAME PWM SLICE AS J2-2 GPIO 4`. DShot runs on a PIO
  (programmable input/output) state machine and is offered beside either.
- The line under the protocol counts against 4: `0 OF 4 PINS`.
- A tap on an output another protocol holds asks to move it, on a card
  over columns 2 and 3; the card names the output, `THE LEAD ON J2-3
  GETS DSHOT300 FROM THE NEXT ARM.`. A move that breaks the slice 2 rule
  is refused with the line above.

![J2-3 of SERVO PWM tapped under DSHOT300](img/outputs-rbmod-take.png)

![The receiver's list on a servo output](img/outputs-rbmod-rx.png)

In the overview (protocol OFF) a tap on a servo PWM output opens the list
`J2-2 FROM THE RECEIVER` under its cell: CH 1 to CH 16 in 4 rows of 4, and
REVERSE and REMOVE in a half-width row, each at least 48px tall. A tap maps the
output's bank channel to that receiver channel and closes the list; REVERSE
flips a mapped entry (the receiver's 1000us to 2000us, mirrored over the
output's endpoints); REMOVE gives the output back to the bench. The mapped
cell shows `RX CH5` or `RX CH5 R` in its sub-line. A press off the list
closes it. While the bench is ARMED the rows are dim and take no press, and the
title reads `ARMED: DISARM TO CHANGE THE MAP`; a bench that arms between the press and the lift of a row writes nothing. A tap within 400ms after the
list closes is spent. The first 8 bank channels, those of the first OUTPUTS
page, are mapped from here. The list and RAW DATA name an output by the pin that carries it (`J2-2` on
the carrier, `GPIO 5` on another board); a bank channel no bound pin carries
reads `OUT06`. A throttle (MOTOR PWM), DShot and PPM pin opens no
list. The board view has no list; there the map is edited on RECEIVER's tab MAPPING, which
opens the same list on every board ([Receiver](#pass-through-to-the-pwm-outputs)). The map is kept in the settings
`rxp_map0` to `rxp_map15`, one per bank channel (0 = bench, bits 0 to 7 the receiver channel, bit 8
reverse) and stays after a restart (every change asks for a settings save, and every path that changes the settings, LOAD SETTINGS and a discard after a failed save included, posts the entry to the IOmcu; the map settings are held while the bench is ARMED, so LOAD SETTINGS lists them as held and leaves them); the switch on RECEIVER does not (always OFF
at start).

![A PROG PORT entry on the carrier](img/outputs-rbmod-port.png)

- A programming port's entry is `J1-1 PROG PORT` to `J1-4 PROG PORT` and names its pin, `J1-1 ON GPIO 0`. PIN takes no
  tap and opens no picker.
- FUNCTION takes no tap. It reads `PROGRAMMING` for FUNC NONE and
  `SERVO PWM` on the port the servo tester drives.
- With an IOmcu of protocol 4.48 or later, SERVO TESTER and PORT PWM are
  drawn as on the module. SERVO TESTER is `J2` or the port, `J1-1`; the port makes it the tester's
  and the programmers' port, the same choice as the programmers' PORT row
  ([Servo programmer: The port on the rbmod carrier](ServoProgrammer.md#the-port-on-the-rbmod-carrier)).
  The panel then asks the IOmcu for FUNC SERVO PWM on that port and FUNC
  NONE on the other three. The IOmcu's TARGET follows once the port reads
  SERVO PWM.
- The choice is locked under the SERVO TARGET rules: ARMED or asked to
  arm, a test, a sweep or a limit run, a programmer holding a port. The
  line under the rows says why: `LOCKED: DISARM, OR WAIT FOR THE TEST OR SWEEP TO END`
  or `SERVO PROGRAMMING HOLDS THE PORT: LEAVE IT FIRST`.
- J1-1 (GPIO 0; on V1 that is J1-2) shares PWM slice 0 with J2-4 (GPIO 1). While J2-4
  carries a PWM output, J1-1 is not offered, and the line reads
  `J1-1 SHARES PWM SLICE 0 WITH J2-4 (GPIO 1)`. The binding of J2-1
  to J2-4 is never changed for a programming port: a PWM protocol given
  to J2-4 sets J1-1 back to FUNC NONE.
- The ports run from M7's fixed 5V on GPIO 21. PORT PWM ON is taken with
  PROG 5V off. The PROG 5V box is on SUPPLY, not here. On SERVO, ARM and
  ARM + START switch the 5V on, and leaving SERVO switches off a PROG 5V
  SERVO switched on. The line then reads
  `PORT PWM ON: ARM ON SERVO SWITCHES PROG 5V AND PULSES ON`, and no pulse goes
  out until PROG 5V is on. The pulse stops when PROG 5V goes off.
- With an IOmcu older than 4.48, SERVO TESTER and PORT PWM are not drawn,
  and the line reads `PIN FIXED. UPDATE THE IOMCU (4.48) TO USE THE TESTER`.
- WATCHED BY names the carrier's INA3221 channel on the ports' 5V,
  `WATCHED BY INA3221 PROG 5V`, while no channel watches the port itself
  ([Carrier: The current monitor](Carrier.md#the-current-monitor)). CH3
  reads all four ports together.

### Two boards: the servo node

While the servo node is ON in SETUP > WIRELESS > SERVO NODE, its link is
up and its IOmcu answers, OUTPUTS draws a board switch: `BENCH IOMCU` for
the panel's own IOmcu and `SERVO NODE` for the node's, each with the pins
bound on it (`4 OF 26 PINS`, `3 OF 9 PINS`), the bench first. The IOmcu
answers while a snapshot of it through the page tunnel
([Nodes-servo: The panel's page tunnel](Nodes-servo.md#the-panels-page-tunnel))
completed within the last 2500ms with IDENTITY naming board 3 or 4.
Without that, the switch is not drawn and OUTPUTS shows the bench's IOmcu
alone. A write to the node holds the tunnel and no snapshot pass runs
meanwhile, so the last snapshot counts until the write's result comes, at
most 69000ms. A node that stops answering during a visit takes the switch
with it, and the screen returns to the bench's view. A visit opens on the
bench's board, except one from MOTOR & ESC's TARGET with the motors on the
node alone, which opens on the node's.

![The switch in the grid view's left column](img/outputs-node-grid.png)

In the grid view the switch stands in the left column, 300 x 60px, 8px
above LAST WRITE, its two segments 146px wide. In the board view it stands
at the foot of the IN USE column, 168px wide, its segments 52px high one
over the other; the IN USE list, LAST WRITE and UNBIND ALL PINS end 8px
above it. The grid view's PROG PORT entry fills its left column, so there
the switch is drawn with a protocol or OFF selected. A tap on a segment
picks its board and writes nothing.

![The switch at the foot of the IN USE column](img/outputs-node-board.png)

SERVO NODE shows the node's binding:

![The node's grid: S4 written as SERVO PWM](img/outputs-node.png)

- The left column is the grid view's: PROTOCOL and its list with one entry
  `PROG PORT` at its end, the count, the reason, the switch and LAST WRITE.
- S1 to S9 stand in 3 rows of 3 cells, 225 x 156px each, 8px apart, from
  x 324. A cell holds the tick box, the output's name in 20 x 36, its
  GPIO, its port's power tag as on SERVO NODE's CHANNELS (`ON`, `PWR OFF`,
  `NO SWITCH`, `BEC`, `CRIT 4.0A` with the port's critical limit, or `--` without a frame from the node
  within 500ms) and what holds it: another protocol's name, or
  `PROG PORT n` in red for an output a programming port of the node holds,
  whatever its function.
- With `PROG PORT` picked a tap on an output gives its pin to the first of the
  node IOmcu's 4 programming ports without one, with FUNCTION SERVO PWM: 2
  exchanges at most. A second tap frees it. The cell of an output a port holds
  is ticked and names it, `PROG PORT 1`; one whose port has FUNCTION NONE is
  not, and a tap sets SERVO PWM. The count reads `1 OF 4 PINS`. Such an output
  takes the KST and HITEC programmers and SERVO's LIMIT RUN and RUDDER AUTO
  ([Servo](Servo.md#test-limit-run-and-rudder-auto-on-a-node-port)); LIVE,
  SWEEP, RUDDER and TEST need SERVO PWM.

![S4 given to programming port 2 with PROG PORT](img/outputs-node-port.png)

- The binding model holds 8 slots: 8 of the 9 outputs take a pin at once
  (`3 OF 8 PINS`).
- A tap on a cell writes the node's binding at once: the staged pages and
  their commit through the page tunnel, 33 exchanges to an IOmcu of
  protocol 4.41 or later, about 1 to 3.3s at 30 to 100ms an exchange
  (computed, not measured). No SERVO write leads them: the tunnel refuses
  SERVO, and the node IOmcu's frame rate register stays at its start
  value 0. LAST WRITE reads `WRITING` until the result comes.
- The bench's IOmcu is never written from the node's grid, and the
  bench's views never write the node.
- The binding shown is read from the snapshot. After a write, only a
  snapshot pass that started after the write ended is taken.

A tap writes nothing, and the line under the protocol says why, while:

| Condition | Line |
| --- | --- |
| the node is ARMED, or its ARM card waits | `SERVO NODE ARMED: SWITCH IT TO SAFE TO BIND` |
| a programmer session holds the node's tunnel | `A PROGRAMMER HOLDS THE SERVO NODE: TAP LEAVE THERE FIRST` |
| a LIMIT RUN or RUDDER AUTO holds a node port's channel, from its start to its end | `A SERVO RUN USES THE NODE PORT: END IT ON SERVO FIRST` |
| a write is on its way | `WAIT: THE LAST WRITE IS ON ITS WAY` |
| another protocol holds the output | `S3 IS DSHOT300'S: PICK DSHOT300 TO UNTICK IT` |
| a programming port holds the output, a protocol picked | `S4 IS PROG PORT 1'S: PICK PROG PORT TO UNTICK IT` |
| the output's SOURCE is not BENCH, so PASS-THROUGH holds its pin | `S5'S SOURCE IS NOT BENCH: SET IT ON SERVO NODE'S CHANNELS` |
| `PROG PORT` picked, every programming port with a pin | `ALL 4 PROG PORTS HAVE A PIN: UNTICK ONE` |
| the panel's `rio` task took no write | `NOT SENT, THE NODE IS BUSY OR AWAY: TAP AGAIN` |
| the pages read describe no binding | `PINS DAMAGED: CLEAR ALL ON OUTPUTS, THEN SET THEM` |
| the pages are not read | `PINS NOT READ YET: CHECK THE LINK TO THE IOMCU` |

A write that ends NO LINK or REFUSED puts back the binding last read or
last written whole: nothing is assumed bound, and an earlier write the
IOmcu took stays. A refusal with a cause names it under
the protocol, as on the bench:

![DSHOT600 on S5 refused: no PIO block free](img/outputs-node-refused.png)

A tunnel exchange of the write that ends unanswered, after 1000ms, with the
link's end or BUSY is an error of the panel: its STOP latches, both IOmcus
go SAFE and every output goes off
([Nodes-servo: The panel's page tunnel](Nodes-servo.md#the-panels-page-tunnel)).
A write without a result after 69000ms reads NO LINK: 34 exchanges (the
33 of the write and the read of the cause) at their longest, 1000ms for a
KEEPALIVE slot and 1000ms for the answer each, and 1000ms for the result
to reach the screen. A write answered at any pace within those bounds is
never cut by it.

Only a node on board 4 (the servo node(9x)) takes a binding here. A board 3
node shows its outputs grey and the line
`ONLY ON A SERVO NODE(9x), THIS IS BOARD 3: BIND ANOTHER`:

![A board 3 node](img/outputs-node-b3.png)

Current limitations:

- A node binding the model cannot describe is shown read-only: UNBIND ALL
  PINS is not offered for the node.
- The screen guide has no pages for the node's grid.
- The write time through the tunnel is not measured.

### The overview: OFF

Every visit from SETUP opens with OFF selected; a TARGET row opens the
screen on what its workbench drives. OFF is the first entry of
the list and binds nothing: it takes 0 pins, so no pin count is shown under
it. With OFF selected, every bound pin shows the name of the
protocol that holds it in full-brightness text, so the whole binding and
every pin the IOmcu drives are on one screen. No pin can be ticked or
unticked, and the line under the list says `CHOOSE A PROTOCOL, THEN TAP
PINS`. A tap on a free pin does nothing. A tap on a bound pin writes
nothing and asks nothing; the line names the pin's protocol instead,
`GPIO 7: DSHOT600. PICK A PROTOCOL FIRST`, until the next pick or tap.
Opening the screen writes
nothing. Picking a protocol in the list leaves the overview, and picking OFF
goes back to it; neither writes or unbinds anything.

OFF stays selected until another entry is picked: across read-backs,
repaints, a link that goes down and comes back, and leaving the screen. A
change of board selects OFF, whatever was selected: an IOmcu that
answers for the first time during the visit, or one swapped for another
board. A protocol selected for the previous board is not carried over. The next
tap therefore writes nothing until a protocol is selected. A press on a key draws no pressed face, and
only a held key takes one.

One write is reachable with OFF selected. With pages that describe no
binding, the line reads `PINS DAMAGED: CLEAR ALL ON OUTPUTS, THEN SET THEM`, and holding
`HOLD 2s TO CLEAR ALL PIN ASSIGNMENTS` writes a binding with no pin. That
hold is the way out of those pages
([A binding that is not confirmed](#a-binding-that-is-not-confirmed)).

With OFF selected IN USE lists every bound pin under its protocol:

![OFF shows the protocol of every bound pin](img/outputs-off.png)

### A binding that is not confirmed

The screen enables binding edits only after reading the binding. A read gives one of four
results:

| Read | The screen |
| --- | --- |
| both pages read and they describe a binding, one with no pin bound included | shows it and takes edits |
| a page did not read: no answer within 1000ms, a refusal, or the link is down | keeps the last binding read, every key grey with `NOT READ`; in the grid view dimmed, with `PINS NOT READ YET: CHECK THE LINK TO THE IOMCU` |
| both pages read and no binding describes them: one pin in two slots, a rate or driver no protocol entry has, a pin off the board or reserved, channels out of slot order | keeps the last binding read, dimmed, with `PINS DAMAGED: CLEAR ALL ON OUTPUTS, THEN SET THEM` and the key `HOLD 2s TO CLEAR ALL PIN ASSIGNMENTS` |
| the IOmcu is a board this build has no pin map for | shows no pins |

In the second and third state a tap on a key or a cell does nothing, and no
write is sent. A tick made immediately before the failed read is
taken back: the pins shown are the ones last read, not the ones last
tapped. The list still opens, and a pick still changes which protocol's pins
show their pad. The panel reads again at every link-up and every 500ms while
the link is up and the binding is not confirmed; the first read that gives a
binding ends the state.

![The last binding read, after a read that failed](img/outputs-unread.png)

Rereading pages that describe no valid binding does not make them valid.
`HOLD 2s TO CLEAR ALL PIN ASSIGNMENTS`, held, writes a binding with no pin: a
168 x 80px key on the foot under IN USE, whose table ends 8px above it; the
read-back then shows nothing bound and edits are taken again. It is the one
write the screen sends in this state. A finger that leaves the key, a lift
before 2s, and leaving the screen abandon the hold.

![Pages no binding describes](img/outputs-odd.png)

An IOmcu older than 4.10 can be left in this state by a write that
lost a frame part way. An IOmcu speaking 4.10 written by this panel is
not; it shows this state only for pages another host or an older panel left
in its flash.

### The board view

OUTPUTS uses this view for a board that provides a drawing or shape. The
list identifies the assigned GPIO; the board view shows where to connect
the lead.

![The board view](img/outputs.png)

The keys are not the pads. At any size that fits a 1024 x 600 panel a pad is
under 40 pixels across, which is smaller than a fingertip, so the pads are
drawn where they are and the touching happens on two staggered rows of keys
above the board and two below, 50 x 56px (7.5 x 8.4mm), each on a
straight trace to its own pad. The board is drawn 600px wide and at most
240px tall, to scale: the RP2350-CAN's 51 x 21mm outline draws at
582 x 240px. Two keys in one row stand two pads apart, 8px clear of each
other, and the lower row ends at body y 490, above the alert band. The
protocol list's face (280 x 56px), the count and the reason are top left;
the PINS table is under them, 171px wide, rows of 36px with the pin name
in 16 x 28; IN USE is on the right, 168px wide. Both tables stand 8px
clear of the outermost key a 600px board can have, a pad on its very edge
included. The protocol list opens over the board: the protocols in a column
of 48px rows, S.BUS, S.BUS FAST and COPY S.BUS in a second one while the IOmcu
reports them, and the PROG PORT entries in the last column.

LAST WRITE stands right of the list's face, 140 x 56px from x 296: the label in
8 x 16, the result in the largest of 12 x 24, 10 x 20 and 8 x 16 that holds it.
On a board with a key there it stands at the foot of the IN USE column. It is
not shown on a PROG PORT entry, which writes no binding.

With a PROG PORT entry picked its rows take the column under the list's face:
FUNCTION's label and its 196 x 48px face, PIN in 12 x 24 with the pad under
it, WATCHED BY on up to 3 lines, SERVO TESTER and PORT PWM as segment rows 171
x 48px, and the amber line, 4 lines of 10 x 20 or 5 of 8 x 16. The FUNCTION
list opens under its face, 280px wide, over the column and the board.

Each visit draws one of 8 cat drawings, picked at random, bottom left or
bottom right where no row, key or list comes within 4px of it; it takes no
taps. The entry's column covers the left spot, and a cat there moves to the
right spot when an entry is picked. A cat yields to a long IN USE table and to
`HOLD 2s TO CLEAR ALL PIN ASSIGNMENTS`. The grid view draws none.

Current limitation: the header stays in the same position for every board. On a
board whose shape page puts a pin in the top-left corner of its outline,
the keys of the upper rows reach as far left as x 187, under the protocol
list's face (x 8 to 288), the count and the reason (to x 358). Such a key
is drawn over them, and a press on its part over the face opens the
protocol list instead of taking the pin. The RP2350-CAN's pads in that
corner are rails and ground, so none of its keys lies there
(`the_built_in_boards_keys_clear_the_head` in `test_picker_layout`). A key
over FUNCTION's face takes the press there.

A key's colour says what a tap on it does:

| Key | Pin | A tap |
| --- | --- | --- |
| ivory (row nearer the board) or ebony (row beyond it) | free | binds it to the selected protocol |
| accent | bound in the selected protocol | gives it back |
| grey, the number in 16 x 28 over a tag in 8 x 16 | another protocol, a programming port or an interface holds it; the tag names the holder | another protocol's pin: asks to move it ([Moving a pin between protocols](#moving-a-pin-between-protocols)); a port's or an interface's: changes nothing and puts the reason under the count |
| grey, the number alone in 20 x 36 | the pin shares a PWM slice or compare register with a bound pin or a port's pin, the selected protocol can take no more pins, or the binding is not confirmed | changes nothing; a tap on a shared slice or register puts the reason under the count |
| none, red cross on the pad | reserved by the IOmcu: GPIO 3 heartbeat, GPIO 8 to GPIO 12 CAN | — |

The tag is a role word of at most 5 cells, 40px of the key's 50px: its
number ends 33px down the key, the tag runs from 35px to 51px, 5px above
the foot, where the round corner takes 1px. The Dial (M5Stack knob) names
the key with its tag, `GPIO 7 ESC`.

| Tag | Holder |
| --- | --- |
| `ESC` | MOTOR PWM, DSHOT300, DSHOT600, DSHOT300 BIDIR, DSHOT600 BIDIR |
| `SERVO` | SERVO PWM |
| `PPM` | PPM |
| `S.BUS` | S.BUS, S.BUS FAST |
| `COPY` | COPY S.BUS |
| `PORT` | the programming port, on a bench with 1 port or while the count is not known |
| `PORT1` to `PORT4` | that programming port, on a bench with 2 to 4 ports |
| `BUS` | SENSOR BUS |
| `PD` | PD MINI |
| `TAP` | PHASE TAP |

A held key carries its tag in every protocol's view, on OFF, on a PROG PORT
entry and while the binding is not confirmed. IN USE names the exact
protocol.

Neighbouring keys differ in height and in colour, like the keys of a
keyboard. Reserved pins have no keys, so they do not appear selectable.

Top left is the protocol list. It names the selected protocol. A tap opens it
over the board; a pick selects the protocol a tap on a key joins, and writes
nothing. A tap outside the open list closes it and picks nothing. A visit from
SETUP opens with OFF selected: no key binds or unbinds a pin until a protocol
is picked, and the line under the list says `CHOOSE A PROTOCOL, THEN TAP PINS`. OFF stays
selected across read-backs until a protocol is picked, and a change of
board selects OFF, whatever was selected.

![The protocol list over the board](img/outputs-protocol.png)

Under the list is `N OF 8 SLOTS IN USE`, counted over every protocol: the
protocols share the 8 slots of the OUTPUTS page. Under that, in amber, is
the reason no key can be added:

| Line | When |
| --- | --- |
| `ALL 8 SLOTS IN USE` | 8 pins are bound over all protocols |
| `NEEDS 8 CHANNELS, 4 FREE` | PPM, which carries 8 channels on one pin, with 4 servo pins bound |
| `SERVO PWM USES 8 PINS` | the selected protocol holds as many pins as it takes |
| `CHOOSE A PROTOCOL, THEN TAP PINS` | OFF is selected |
| `NOT READ` | the binding is not confirmed |
| `PINS DAMAGED: CLEAR ALL ON OUTPUTS, THEN SET THEM` | the pages describe no binding |

The line explains why all pins may be grey. A tap on a held key that asks
nothing puts its own reason there first, until the next pick or tap
([Moving a pin between protocols](#moving-a-pin-between-protocols)).

![Eight of eight slots in use](img/outputs-full.png)

Down the left, under PINS, are the selected protocol's pins in channel
order, each with the pad number printed on the board in the PAD column. Down
the right, under IN USE, are the pins other protocols hold, each group named
and listed where its first pin falls. The two tables together read as one
run of channels, because that is what the OUTPUTS page carries. With OFF
selected the PINS table is not drawn, because OFF holds no pin; the slot
count and IN USE stay, and IN USE then lists every bound pin.

The pin of the IOmcu's programming port, GPIO 13 (pad 17) by default, is
drawn grey with its `PORT` tag while no protocol holds it, a tap on it changes nothing and puts
`GPIO 13: PROG PORT 1. FREE IT ON ITS ENTRY` under the count (`PROG PORT`
on a bench with one port), and IN
USE lists it first under `PROG PORT`, without a channel. Every port the
IOmcu reports, at most 4, holds its pin so, each listed once under the
one `PROG PORT` name, and the slice rule below is checked against each.
A protocol whose stored binding holds that pin keeps it, the IOmcu gives
the port no pin then, and the key is that protocol's like any other.

The list ends in the PROG PORT entries. With a port picked the keys set that
port's pin:

| Key | A tap |
| --- | --- |
| the port's pin, accented | asks for no pin |
| a free key | asks for that pin |
| grey with a tag, under another port's name (`PROG PORT 2`, tag `PORT2`), a protocol's or an interface's | changes nothing |
| grey, `SLICE OF GPIO 4` or `PWM CH OF GPIO 12`, on a SERVO PWM port | changes nothing; the line says `GPIO 5: SHARES PWM SLICE WITH OUTPUT GPIO 4` or `GPIO 28: SAME PWM CHANNEL AS GPIO 12` |

A NONE port accepts any free pin. The request waits until the bench is at
rest, with the reason shown in the amber line. Before the ports are read every key is grey and the line
reads `PORTS NOT READ YET: WAIT A MOMENT`.

![PROG PORT 3 picked](img/outputs-port3.png)

Under SERVO PWM and MOTOR PWM a key the IOmcu refuses on a PWM slice
is grey too: GPIO 28 while the port holds GPIO 13, and
the partner of a pin bound as PWM, GPIO 16 beside GPIO 0. A tap on it changes
nothing and puts the reason under the count:
`GPIO 28: SHARES PWM SLICE WITH PROG PORT GPIO 13`, `GPIO 16: SAME PWM CHANNEL AS GPIO 0`.

![GPIO 13 held by the programming port](img/outputs-prog.png)

A pin SETUP > SENSORS or SUPPLY's PD mini settings holds is grey the same way, tagged `BUS`, `PD` or
`TAP`, while no protocol holds it, a tap on it changes nothing and names the screen that sets it under
the count (`GPIO 16: SENSOR BUS, SET ON SENSORS`, `GPIO 18: PD MINI, SET
ON SUPPLY`, `GPIO 22: PHASE TAP, SET ON SENSORS`), and IN USE lists it after the programming
port, under `SENSOR BUS`, `PD MINI` or `PHASE TAP` in red, without a
channel. Which pins those are, and when, is in the table under
[Outputs](#outputs). A row stepped on SETUP, or the IOmcu taking or
refusing a part, redraws the keys and the table on the next frame.

![The interfaces' pins held and named under IN USE](img/outputs-iface.png)

IN USE lists every pin it holds. A protocol's name takes a 20px line and a
pin a 28px line. When those run past the foot of the table, every pin line
is 20px with the GPIO in the smaller face, then 16px, then the names 16px
too. The tallest table of protocols is OFF selected, the programming port
listed and the 8 slots over the 6 protocols that take one channel a pin: 16
lines, 392px of the 432px under the heading. With 4 programming ports and
every interface on beside that binding, the table lists 27 lines, the ports
and the interfaces first, in the smaller lines. A table that still runs past
the foot holds the lines that fit and ends in `+N`, N the lines left out.

![The tallest IN USE table](img/outputs-off.png)

A tap on a key writes the binding at once and LAST WRITE says what became of
it. While the binding is not confirmed — a
read failed, or the pages describe no binding — every key is grey, a held key keeps its tag, the reason
stands under the count, and a tap on a key changes nothing and writes
nothing. The protocol list still selects.

The board supplies its pad positions: the [shape
page](Link.md#page-map) carries the outline, the pitch and the corner pad 1
sits at. If the board supplies no shape, OUTPUTS uses the grid view. The board view
requires known pad positions so that its drawing can identify physical
connections.

The board's drawing comes from the board as well. The IOmcu carries a
drawing of itself, the one the configurator draws: the outline, the parts as
flat shapes and every pad, to scale in 0.01mm ([The board
drawing](Link.md#the-board-drawing)). The panel draws it on the shape's pad
grid, so the board on screen is laid out like the board in your hands.
Without a drawing, the outline and every pad are drawn from the shape and
the keys are in the same places:

![The board without a drawing](img/outputs-shape.png)

The panel shows a drawing only when it describes the board the panel binds:
the outline and every pad position match the shape, every pin pad carries
the catalogue's GPIO, and every other pad the catalogue's ground or rail. A
drawing that disagrees is not shown, and the shape is drawn instead.

The drawing of the RP2350-CAN is 1,560 bytes, fetched over the link in 26
blocks of 62 bytes in a 15ms slice of each 50ms poll. The time this takes
on a bench is not measured. The panel keeps it in its flash with the
drawing's length, CRC (cyclic redundancy check) and hash, and shows the kept
copy only while the IOmcu still reports the same three; an IOmcu
flashed with another drawing is fetched again. Writing it to flash waits for
a bench that is SAFE with the supply off and pauses between two 4kB sectors
when the bench is ARMED or the supply comes on
([Safety](Safety.md#deliberate-behaviours)).
A board with no drawing, or one whose transfer has not finished, is drawn
from the shape rather than left blank.

A servo lead has three wires and the keys describe one. The other two are
marked on the board itself, on a short trace in from the pad:

| Mark | Pad |
| --- | --- |
| white round marker, 36px, with a large **G**, 40px in from the pad | ground |
| amber round marker, 32px, with the voltage: **5V0**, **3V3** | a rail at a fixed voltage |
| amber round marker with **PWR** | a rail that is an input, VSYS, which has no fixed voltage |
| dim cross on the pad | neither, like RUN and 3V3_EN |

The marks go inside the outline because that is the only room left: the
space beside the board belongs to the keys, and a mark on the pad itself
would be as small as the pad. Rails sit on neighbouring pads, 29px apart,
so a rail's marker is 30px or 78px in from its pad, alternating along the
row; the deeper one clears the marker of a ground on the pad beside it.

These come from the [pads page](Link.md#page-map), which is separate from the
catalogue because they do not fit in it — a page is 32 registers and a
40-pad board has more pads than that between the two. A board that does not
serve it has its grounds and rails unmarked, and a lead is placed by reading
the board rather than the screen.

### Moving a pin between protocols

![The question card over the board](img/outputs-take.png)

A tap on a key another protocol holds asks to move the pin to the protocol
selected. Any protocol takes from any other, PPM included. The card covers
the box of the tallest board, 600 x 240px at body x 212 to 812, y 126 to
366. On a board drawn shorter than 240px a key can stand inside that box;
for such a key the card moves to end 6px above it, or to start 6px below
it, so the card and its buttons never meet the key tapped. That key keeps
an accent edge, and a second tap on it is a press off the card. In the grid view the card takes the two columns away from the
tapped cell, 342 x 480px from body y 8: over columns 2 and 3 for a cell in
column 0 or 1, over columns 0 and 1 otherwise. It never covers the tapped
cell, whose edge turns accent.

| Line | Face | Example |
| --- | --- | --- |
| the pin and its holder | 16 x 28; 12 x 24 where 16 x 28 is wider than the card | `GPIO 7: DSHOT600` |
| the question | 10 x 20, wrapped | `REMOVE GPIO 7 FROM DSHOT600 AND GIVE IT TO SERVO PWM?` |
| what the holder keeps, dim | 10 x 20 | `DSHOT600 KEEPS 1 PIN.`, `SERVO PWM KEEPS 2 PINS.`, `SERVO PWM KEEPS NO PIN.` |
| the channel's new role, only when it changes | 10 x 20 | `CH4 BECOMES A SERVO CHANNEL: IT CENTERS AT REST.`, `CH0 BECOMES A MOTOR CHANNEL: IT STOPS AT REST.` |
| the lead, amber | 10 x 20 | `THE LEAD ON PAD 10 GETS SERVO PWM FROM THE NEXT ARM.`; the carrier names its output, `J2-1`; a board without pad numbers the GPIO |
| MOVE PIN, CANCEL | 12 x 24 | 240 x 56px side by side on the board card; full width and stacked, CANCEL at the foot, on the grid card |

The text ends 6px above the buttons. Where 10 x 20 runs past that, the role
and the lead go to 8 x 16, then every line. The German worst case,
DSHOT600 BIDIR losing GPIO 28 to SERVO PWM, draws its role and lead lines
in 8 x 16 on the board card (`test_pin_take`).

![SERVO PWM's last pin tapped under DSHOT600 BIDIR](img/outputs-take-last.png)

MOVE PIN is a tap, not a hold: the move switches nothing on, and the ARM
that drives the new signal is a hold. MOVE PIN checks the move again on the
binding as it stands. When the pin, its holder, the protocol and the board
are the same and the move still stands, it writes the binding once, through
the write a tick uses: the pin leaves its holder and joins the protocol
selected. Channels follow pins, so every channel number stays; only the
moved slot's driver and rate and its channel's role change. A PPM pin that
moves frees 7 of its 8 channels. Taking the pin back restores the binding
bit for bit: the reverse move is the undo, and there is no UNDO button. A
binding write resets each PWM slot to its own rate, 50Hz for a servo, the
move included; the reverse move does not restore a frame rate set on SERVO.

CANCEL, the home tag or a press anywhere off the card closes it and writes
nothing; the press is spent on that. The card also closes without writing
when a read leaves the binding unconfirmed (a read failed, the link went down),
a read-back changes any pin, another protocol or a PROG PORT entry is
picked, the board changes, the view switches between board and grid, or the
screen is left. Touch events lost between two frames drop a press on MOVE
PIN and leave the card up. A second finger on the card takes the press; one
off the card closes it. For 400ms after MOVE PIN or CANCEL closes the card,
a press inside the card's former box is spent in both views: the second tap
of a double tap ticks no key or cell under the card (`test_pin_take`,
`test_pin_take_grid`). A press on PORT PWM OFF with the pulse on is not
spent: it stops the pulse inside the box as outside, and it closes the card, the receiver list or the protocol list that covers it. STOP stays live on the
band. In the board view the
Dial lists MOVE PIN and CANCEL while the card is up, starting on CANCEL.

The IOmcu refuses a slot change on an ARMED bank and a binding write while
the ESC wire session holds the supply: LAST WRITE reads `REFUSED` and the
read-back shows the pin with its holder. Leaving MOTOR & ESC or SERVO for
OUTPUTS switches the bench to SAFE.

From the next ARM the lead on the moved pin gets the new signal. An ESC left
on it gets SERVO PWM's 1500us center when SERVO arms; a servo left on it
gets DShot frames or MOTOR PWM's Idle pulse when MOTOR & ESC arms. What an
ESC does with 1500us at its arming is not measured, nor what a servo does
with DShot frames.

A tap on a held pin that asks nothing says why under the count, until the
next pick or tap:

| Line | Tap |
| --- | --- |
| `GPIO 7: DSHOT600. PICK A PROTOCOL FIRST` | a bound pin with OFF selected |
| `GPIO 13: PROG PORT 1. FREE IT ON ITS ENTRY` | a programming port's pin; `PROG PORT` on a bench with one port |
| `GPIO 16: SENSOR BUS, SET ON SENSORS` | a pin of the sensor bus |
| `GPIO 18: PD MINI, SET ON SUPPLY` | a pin of the PD mini |
| `GPIO 22: PHASE TAP, SET ON SENSORS` | the phase tap's pin |
| `NEEDS 8 CHANNELS, 4 FREE` | PPM selected while other pins stay bound |
| `SERVO PWM USES 8 PINS`, `ALL 8 SLOTS IN USE` | the protocol selected can take no more pins |
| `GPIO 16: SAME PWM CHANNEL AS GPIO 0` | SERVO PWM or MOTOR PWM on a pin whose compare register a PWM pin uses |
| `GPIO 28: SHARES PWM SLICE WITH PROG PORT GPIO 13` | SERVO PWM or MOTOR PWM on a programming port's PWM slice |
| `J2-1 GPIO 5: SAME PWM SLICE AS J2-2 GPIO 4` | the carrier's slice 2 rule |

A PROG PORT entry asks nothing on a protocol's pin; its key stays grey with
its tag.

![GPIO 16 of the sensor bus tapped under SERVO PWM](img/outputs-take-why.png)

![The card beside the grid](img/outputs-grid-take.png)

### The IOmcu keeps it, not the panel

A binding describes the IOmcu board's wiring.
The IOmcu writes the OUTPUTS and CHAN_CFG pages to its own flash and
restores them at boot; the panel never stores a binding and never sends one
unasked. When the link comes up, the panel reads and displays the IOmcu's
configuration. After a panel restart, what this screen shows and what
is driving pins are the same thing.

Restoring configures the outputs. It does not drive them: every driver is
gated on the pin's role being ARMED, which the IOmcu grants only while
the ARM register names that role, the link is out of failsafe and the heartbeat is trusted, so
a restored binding claims its pins and holds them at idle until somebody switches to ARMED.
Channel commands are not restored — a configuration survives a power cycle and
a throttle position does not.

The save waits for the bench to stop driving, and then for a gap in the
traffic. Writing flash stops the IOmcu with interrupts off, and it
answers nothing while it is stopped: on the bring-up module a save that
erased and programmed inside one window measured 19,178us, against a CAN
frame of about 130us and two frames of buffer in the controller. The figure is one
measurement: 1 sample, taken on the bring-up module. The erase and the page
program have not been timed apart from each other. Waveshare names the
module's flash as a Puya P25Q32SH, whose datasheet maxima are 30ms for a
sector erase and 2.5ms for a page program
([Safety](Safety.md#iomcu-loop-watchdog)). The panel sends one request
frame per exchange and waits for its answer before it sends the next, so at
most one request frame waits in the controller's two buffers. A window delays
that request by up to its length, about 19ms against the panel's 1000ms wait,
and loses none. The window still holds every answer and every output step for
its length, so it is kept short.

So the sector is not erased per save. Two sectors hold sixteen records each; a
save writes the next record, and a sector is erased only once every record in
it has been superseded. That erase is taken before the save that needs it: at
boot before the IOmcu starts answering, or on a pass after the save that
first writes into the other sector, once the bus has been quiet for 5ms. It
is the sector left behind that is erased, not the newly filled one, so the
erase and the save that needs it are separated by the fifteen saves in
between. Fifteen saves in
sixteen therefore cost one page program and no erase. How long a page program
takes on the module's flash is not measured; the console line printed after
each save carries it.

A power cut during a save leaves the binding from before it. Each record
carries the number of 0 bits it holds, beside that number complemented. An
erase sets bits and a program clears them, so a record caught in either holds
fewer 0 bits than it claims, and the claim cannot survive a partial write in
either direction. The interrupted record therefore fails this check. The preceding record
remains the newest valid one, and the sector being erased does not contain
the record still needed.

Pages the screen cannot describe — one pin in two slots, a rate no entry
offers, a pin that is not on the header — are shown as such and not as
nothing configured: see [A binding that is not
confirmed](#a-binding-that-is-not-confirmed).

### Layout

LAYOUT has its own SETUP tile when the IOmcu reports a board with soldered
pins, the [rbmod carrier](Carrier.md). The tile reads
`CONNECTORS AND PINS` there. The home tag leads back to SETUP. The screen
drives nothing; its one control is the choice CARRIER, V1 or V2.

![LAYOUT on the carrier](img/layout-rbmod.png)

The screen follows the bottom wall of the case, seen from the front with
the display towards you: J2, then J1, each position a card of
115 x 120px, positions 4 to 1 left to right.

| Part | Holds | Each card |
| --- | --- | --- |
| J2, `SERVO OUTPUTS` | positions 4 to 1: J2-4, J2-3, J2-2, J2-1 | the position, the role, its GPIO, and the protocol bound on the output, `OFF` for none, `NOT READ` until the binding of this board is read; under positions 4 and 3 a red bracket names VCC_SERVOPORT_A, under 2 and 1 VCC_SERVOPORT_B |
| J1, `PROGRAMMING PORTS` | positions 4 to 1: J1-4, J1-3, J1-2, J1-1 | the same, `PROGRAMMING`; one bracket under all four names VCC_PROGPORT |
| `OTHER CONNECTORS` | J3 HEARTBEAT, J5 SENSOR I2C, J4 I2C 2 (`NOT DRIVEN`), J6 PD MINI, J9 TAP, PROG 5V EN on no connector, in two rows of three | the name, what it carries, its GPIO |
| The bottom wall | the case's bottom wall from 4mm to 23mm behind the glass at 5.6px/mm: XT60, `USB-C IN`, J2 and J1 with their position numbers and the pins' rows S, + and -; at the left of its middle `BOTTOM WALL, SEEN FROM THE FRONT` and `UPPER EDGE = DISPLAY SIDE` | |

Under the other connectors stands CARRIER with the segment V1 | V2, the
version of the board (V1 is rev 1, V2 is rev 2), 48px tall, and two lines
right of it.

| State | First line | Second line |
| --- | --- | --- |
| V2 in force | `J1, J2: S ON TOP (DISPLAY SIDE), + MIDDLE, GND BOTTOM` | empty |
| V1 in force | `J1, J2: GND ON TOP (DISPLAY SIDE), + MIDDLE, S BOTTOM` | `V1 NEEDS THREE MANUAL CHANGES. THE HELP PAGE LISTS THEM.` ([Carrier: Rev 1 rework](Carrier.md#rev-1-rework)) |
| the other one tapped, not read back yet | the version in force | `WRITING TO THE IOMCU` |
| refused with BUSY | the version in force | `NOT CHANGED: DISARM, SUPPLIES OFF, LEAVE PORTS, WAIT FOR UPDATES`, amber |
| refused for another reason, or no answer | the version in force | `NOT CHANGED, THE IOMCU SAID NO: TAP AGAIN` or `NOT CHANGED, THE IOMCU IS SILENT: CHECK THE CAN CABLE, TAP AGAIN`, amber; the last one stands until the next tap or until the version asked for is read |
| no version read: no link, or the logic analyser image | the version the panel kept, dimmed | `SHOWN IS THE PANEL'S OWN NOTE: CHECK THE LINK TO THE IOMCU`, amber |
| an IOmcu before protocol 4.61 | V2, dimmed | `THIS IOMCU KEEPS NO CARRIER VERSION: UPDATE IT (4.61)`, amber |

The segment, the cards and the wall show the version read back from the IOmcu.
On V1 J1's cards read GPIO 14, 13, 0 and 15 at positions 4 to 1. The segment is
grey, and a tap on the other version says why in the band:

| Condition | Text |
| --- | --- |
| ARMED or a supply on, or either on its way | `The carrier's version changes on SAFE only: DISARM and switch every supply off.` |
| an IOmcu before link 4.61 | `The carrier's version needs an IOmcu of protocol 4.61 or later. Update it in UPDATES.` |
| no link, or the logic analyser image | `The carrier's version is in the IOmcu, and it does not answer: check the CAN cable.` |

What a change does to the kept port numbers:
[Carrier: V1 or V2](Carrier.md#v1-or-v2).

![LAYOUT on a V1 carrier](img/layout-rbmod-v1.png)

#### The ports beside a pin

On the carrier the screens that set or pick a soldered pin draw the
case's ports beside it, in the same view: on V2 signal on top (the display
side), + in the middle, GND at the bottom, on V1 GND on top and signal at the
bottom, positions 4 to 1 left to right.

| Screen | Drawn | Lit |
| --- | --- | --- |
| OUTPUTS, grid view | J2 and J1 with each position's number, name and GPIO, the + nets, the bottom wall at 2.75px/mm and three lines: `V2: S ON TOP (DISPLAY SIDE), + MIDDLE, GND BOTTOM` or `V1: GND ON TOP (DISPLAY SIDE), + MIDDLE, S BOTTOM`, `J1, J2: BOTTOM WALL, RIGHT`, `RAILS A AND B: PD MINI ON J8`; right of the grid, 380px tall | the outputs of the selected protocol, or the shown PROG PORT's J1 position |
| SERVO's PORT list | J1, then J2, compact, right of the entries | the target's J1 position, or all of J2 for OUTPUTS |
| KST's and HITEC's PORT list | the same | the port chosen |
| SUPPLY, PD mini TX and RX | J6 with pins 1 to 4, +15V, TX, RX, GND | TX or RX |
| SENSORS, Sensor SDA and SCL | J5 with pins 1 to 4, 3V3, SCL, SDA, GND | SDA or SCL |
| SENSORS, 0x40 CH1 and CH2 watches | J2's positions 4 to 1, the rail's two framed and underlined | the rail the channel watches |

A protocol bound or let go on OUTPUTS, and a change of board or version,
repaint the screen. On a board whose pins are chosen it reads
`THIS BOARD HAS NO SOLDERED PINS.` and
`ITS PINS ARE CHOSEN ON OUTPUTS.`.

## Balancing

Described on its own page: [Balancing](Balance.md).

The BALANCE pane shows a fixed angle (265°) and two fixed readings (0.42g
vibration, 0.35g mass to add) while no balance node is bound and ON; with one
it shows the node's six readings. Without a node, the SIMULATED pill and the words "Not measured." stand under the four readings, 20px high and 88px wide.
The TEST RIG and AIRCRAFT panes show placement guides and carry no mark.

BALANCE, TEST RIG and AIRCRAFT are tabs of 150 x 48px. The rotor's card is
640px wide, its disc 128px in radius; the right card is 360px wide.
PROPELLER and EDF are 162 x 48px, the blade count's `-` and `+` 56 x 48px,
the count's tap area 114 x 48px, the four readings rows of 28px. The notes
and the rules' two lines are in 8 x 16; the rules' heads, the labels and the
drawings' callouts in 10 x 20. The rules stand 55px apart. The cards end at body y 436 on the footer, which names the screen and holds no hold and no OPTIONS ([The footer and the settings list](#the-footer-and-the-settings-list)). The
blade count's keypad covers both cards and the footer.

## Unknown screen ids

An unknown screen ID opens the overview.
