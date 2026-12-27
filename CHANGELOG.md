# Changelog

Notable changes to rcbench. The format follows
[Keep a Changelog](https://keepachangelog.com/en/1.1.0/). Commit-level
history is in git.

## Unreleased

- The light theme reads in sunshine: its own dark cyan, green, amber and red for words, signs and lines, white ink on
  coloured buttons, 7:1 for text, labels and notes. Cyan words on white had 2:1.
- Words on red are dark in the dark theme (5.4:1 in place of 3.5:1) and white in the light one. Under 65% BRIGHTNESS the
  dark theme's are white again, which read better there: 2.52:1 in place of 1.93:1 at 50%.
- A reading has one color on the panel, the dials and the nodes: volts yellow, amperes pink, watts blue, rpm leaf green,
  temperatures copper, angle, pulse and throttle cyan. LOGS colors a line by its quantity and not by its place, dashes a
  command among readings, draws a measured position solid in white (near-black in the light theme) over its command, and
  gives the files of a comparison four colors of their own.
- Everything that is on is red with a bolt: the band's supply chip and NODE RAIL ON as a red outline, the READY card's
  sign and its word, PROG 5V on SERVO's hub and in its box, RECEIVER's supply line, the voltage on SUPPLY, the servo
  node's rail and ports and its line in SETUP, the power line after a servo run, RX>PWM while the receiver's pulses go
  out, and MOVE SERVO, in the band as SAFE MOVE and in the PORT row. A port that a programmer holds without voltage has
  the amber triangle in the READY card, not the bolt. A servo node's rail is amber while it starts, and the ON of a port
  is plain while the rail is off.
- The band's supply chip keeps its red bolt when another output does not answer; that one adds an amber `?`.
- The name of a programming port is plain text. Amber stays for a port whose pulse is off.
- SAVE, CREATE, CONTINUE and BIND are cyan: they switch nothing on. Green belongs to outputs.
- Peaks and notes are brighter (at least 4.5:1); the old grey-blue stays for keys that take no press.
- The servo node's screen shows the rail and a port that are on in red with a bolt, as the panel does, and its keys that
  switch something on in green. They were green and amber.
- PORT OFF of one port is a red outline on SERVO NODE and on the node's own screen. ALL PORTS OFF and RAIL OFF stay full
  red, so STOP stands out among them.
- A full red key always makes something safe. ACKNOWLEDGE of a bus fault, the delete of a plane, STOP LOG, and WRITE and
  RESTORE of the ESC signal wire session are neutral, MANUAL INTERVENTION REQUIRED is amber, RUN n of ESC STICK cyan.
  Each hold is as long as before.
- LEAVE is neutral, not red: it gives a port back and makes nothing safe. ZERO on RUDDER is neutral, not green: it takes
  the present angle as zero and moves nothing.
- A result of a plane has a sign beside its color, on the drawing, in the END's list and in SUMMARY: a check for passed, a
  triangle for binds or open, a cross for failed, a dash for skipped.
- The chosen part of a plane is cyan, not amber.
- A servo type, a rate or KST EXPERT MODE that can destroy a servo is a red outline with the warning sign, on SERVO's list
  and in its type line. Full red stays for what makes something safe.
- The hold of a question fades to red only where it switches something off or destroys data, and to cyan elsewhere: APPLY
  of a type or a set point, WRITE and RESTORE of an ESC, HV SERVO, an unsigned image, CENTER's BACK on PLANE.
- A card has cut corners and a key round ones, on every screen: a cut corner says something, a round one takes a finger.
  The areas that take a press are as large as before.
- The nodes have the panel's look: its dark theme, cut cards, round keys, titles on the cyan tag. SAVE, OK and SETUP are
  cyan, the choice in force has its word and its edge in cyan. The traces of a servo node have nine colors of which none
  is the green, amber or red of a state.
- The Dials show ARMED on the red of the panel's band and SAFE in its dark well.
- The web pages have the panel's colors in both themes: the configurator, the web flasher, the log viewer, the inlay
  creator, the help, the models from users, the privacy page and the panel's Wi-Fi page. Their name stands on the cyan
  tag, and the browser tab shows the sign `rc`. A page sends what it sent before.
- STOP is no longer called an emergency stop in the documents and the help: it is a key on the glass and needs the panel
  and its program. The page is titled [STOP: stop and reset](docs/Stop.md). The red button on the case works without them.
- The keys of SERVO NODE > TEST keep their words 12px or more off their ends. The German word of the start filled its key.
- ESC STICK on a servo node's port waits the 10s of the node's card with the node's rail on too. It ended after 3s with
  the bench not armed, because it read the wait from the band's word, which says NODE RAIL ON then.
- The help of NODE PORT ON says that the node's rail is starting while it is. It said the rail is off.
- The step table of SERVO NODE > TEST closes with the way back. A press on one of its rows, which are no keys, closed it.
- A changed value on ESC STICK stands whole beside its star. The star took two cells, so 38 values of 24 and 25 cells
  were cut.
- In the light theme every neutral key has a thin edge. Its fill is close to the card's.
- `-` and `+` look the same everywhere: neutral keys.
- A choice of a few is a trough with the chosen part raised and its word in cyan, as the tabs: methods and rotor on
  BALANCE, counts, runs, ports, pulses and the two views of SUMMARY on PLANE, the bench or the servo node on OUTPUTS. A key that is
  cyan over its whole face is the page's main act.
- A row that takes no press is flat with a hairline below: the table of SERVO NODE's TEST before a run, a derived or held
  setting. It had a key's outline.
- A card's title is the small cyan tag at its top left on every screen: READY and AUTOMATIC TEST on SERVO, ROTOR on
  BALANCE, the cards of PLANE, SERVO NODE and ESC STICK. Cyan title words in a card are gone.
- A value changed and not yet written has one sign, a cyan `*` before it: on KST, HITEC, YGE, ESC wire and ESC STICK, in
  the settings lists, in FILES' editor and on PLANE. A cyan or amber fill, an amber bar and amber words are gone.
- Words on small keys are 10 x 20px where they fit, 1.8mm in place of 1.4mm.
- Lines in plots are 2px wide, a SERVO run's rising line over its pulse 3px. COMPARE and RECEIVER keep 1px.
- RECEIVER's raw counts are in 8 x 16px in place of 6 x 12px.
- The band names what is on before what is not: NODE PORT ON and CONFIRM ON NODE hid SAFE MOVE, and CONFIRM ON NODE hid
  NODE RAIL ON.
- NODE PORT ON's help says `port switched on, rail off`, and SERVO NODE shows that state in the band's amber.
- HV SERVOS ONLY: APPLY's hold fades to red and has the bolt while the output is on; it raises the voltage at once.
- Between two parts of a choice or two tabs no strip ignores a press. 4 to 8px did.
- STOP's letters are 16 x 28px, 2.9mm tall in place of 1.8mm.
- After a STOP the key stands in a light frame (dark in the light theme) in place of the yellow one: red on yellow marks a
  hardware emergency stop.
- M5Stack Dial and Guition JC3636K518C: after an update over the air the waiting face shows `NEW IMAGE: CONNECT PANEL`
  until the panel has connected. A start before that brings the earlier image back.
- Guition JC3636K518C: a ring that rests halfway between two detents, or a stuck encoder contact, no longer wakes the knob
  from its deep sleep at once, again and again. A turn the other way wakes it, and with both lines low the slide switch.
- Values set from elsewhere, by a receiver, the browser or the supply's own answer, show at once on the open screen: TEST's
  steps and CAPS, the limits in SUPPLY's OPTIONS, RECEIVER's bus and port, the state of each sensor in SETUP, the steps
  on SERVO NODE's TEST and the rated kV on MOTOR & ESC. They stood as drawn until the next change on the screen.
- SERVO, MOTOR & ESC and SUPPLY: with the OPTIONS list open, the line under the screen's name follows the port, the pulse
  and the source when they change from elsewhere. `PORT 1` could stand there while port 3 pulsed, until the list closed.
  A setting's value in an open list, the port in the PORT list and on KST's and HITEC's page, and the grey of the OPTIONS
  key on SUPPLY and ESC STICK follow too. 0.24.0 and 0.24.1-rc1 to rc7 have the fault.
- M5Stack Dial and Guition JC3636K518C: on MOTOR & ESC while ARMED the screen button sets the throttle to 0% as it goes
  down, and a finger that slides off the glass does not take it back. It acted at the release. The K518 vibrates at the
  touch, in place of the lift. The panel takes this 0% with a help bubble open too. A 0% or HOLD that a full radio buffer
  refuses goes with the next packet; it was lost.
- M5Stack Dial and Guition JC3636K518C: without a panel for 120s the Dial switches itself off, and its face counts the last
  10s. A turn wakes the K518, WAKE switches the M5Stack Dial on. A USB host keeps it on, a charger does not. The press
  of WAKE that switches the M5Stack Dial on is no PRESS for the panel.
- A first pairing of the servo node and the servo node(9x) works without the documents. The guide of the SERVO NODE entry
  on WIRELESS and the help line of `Pair node` name the steps in order: restart the node, tap `MENU` within the
  splash's 10s, tap `BOND >`, hold `PAIR`, then hold `Pair node` within the node's 30s window. The note `PAIRING
  FAILED` names the 10s. The same steps stand in the wiki pages of both nodes, in WIRELESS' help and, as a problem
  with its cause and steps, in the list of problems.
- Licences: the DShot output's PIO program is named as the pico-examples' ws2812 (BSD-3-Clause, Raspberry Pi), in SETUP >
  ABOUT, NOTICE, [Licenses](docs/Licenses.md) and the file itself. It stood under the project's MIT line alone.
- YGE ESCs: when the card saved the backup after its write was given up, by ABORT, a stop or the card's 10s, the note
  reads `Backup saved as YGE001-5712.` It said `Writing.` as well, with nothing written.
- STOP on the IOMCU screen stops a capture under a finger that holds another control too. It was ignored until that
  finger lifted.
- A second finger on the menu or on OUTPUTS leaves the first one's press alone. On OUTPUTS it ended the hold of UNBIND ALL
  PINS or bound the pin it lifted from; on the menu it opened its own tile.
- PANEL UPDATE: CLOSE, CANCEL and INSTALL ANYWAY take a press after the screen changed under a finger. They ignored a
  finger that the touch controller gave another number, until the next loss of touch events.
- The AUTOMATIC TEST's Stall threshold is 1.50A as shipped, in place of 2.00A. At 2.00A it equalled the supply's start
  current of 2.00A, so no reading could pass it and the AUTOMATIC TEST card carried the note `Stall threshold 2.00A must be
  below current limit 2.00A`; it also lay above the INA3221's range of 1.638A on the 0.1Ω shunt. At 1.50A neither note
  shows at the shipped values. A Stall threshold a person has stored stays as stored. LIMIT RUN and RUDDER AUTO keep
  their own 1.0A.
- MOTOR & ESC's guide after a run, in German: the badge of LOG UMBENENNEN stands left of its label. It covered the first
  letter while GRAFIK stood beside the button.
- The chips of the status band without a state dot (SAFE, ARMED, BENCH, the run clock, FAULT) and the menu's SIMULATED
  marks show no black dot. It read as a state of its own on the amber and red chips.
- German texts: `MODUL VERLOREN` on the arm chip in place of `MODUL WEG`, and `NICHT AUSGELESEN` in place of `NICHT
  GELESEN` in the READY rows of SERVO, the words the other screens use.
- The power node's temperature tiles show their digits whole. The digits stood on the last row of the tile and ran into
  the dark ground under it; 2px of the tile's color stand under them now.
- STOP takes a press at the edges of the glass. Its touch area runs from x 850 to the right edge and from the top edge
  to y 53; it ended 6px before both edges, and a finger in the corner stopped nothing. The button looks as before
  ([The status band](docs/Screens.md#the-status-band)).
- A Bluetooth IMU stays bound when an IMU setting is changed at the moment of the bind. The setting came with the address
  from before the bind and could unbind the sensor.
- The configurator, the web flasher, the log viewer and the inlay creator keep the chosen language in one key,
  `rcbench.lang`, so a pick on one page holds on the others. The language kept before under `rcbench.configurator`,
  `rcbench.flasher` or `rcbench-inlay-lang` is taken over when `rcbench.lang` holds none. The log viewer keeps the language
  too; it stored nothing before.
- Developers: `tools/gen_web_tokens.py` writes the colors of the web pages from `shared/theme/ui_theme.c` and holds their
  contrast.
- Developers: `tools/check_palette.py` holds the contrast of every ink of both themes and finds a color written in a
  screen, `tools/ui_contrast.py` measures every word of every view.
- Developers: `web/shared/` holds the color tokens, the header with its language switch, the card, the notes, the rules
  of the links to the other pages (`tools/web_nav.py` writes `nav.css`), the language code and the size check of the four
  web apps ([web/shared/README.md](web/shared/README.md)). Each app imports it and its build stays self-contained.
  `pages.yml` runs for a change in it. The configurator's store holds the selection only; its PDF export reads the tokens
  from `web/shared/tokens.css`.
- The 1.69 node charges its cell over USB-C: SETUP > BATTERY and the face at the cell's end read CHARGE OVER USB-C, and
  the texts against a small cell on USB are gone. Three boards charge with an estimated 350mA at most
  ([The charger](docs/Nodes-ws169.md#the-charger)).
- The web flasher names the Waveshare 1.85 board "Rundes Modul" in German, as the configurator does. The inlay creator
  names its elements Leistungsmodul, Winkelmodul, Anzeigemodul and Auswuchtmodul in German in place of Power-Node,
  Angle-Node, Display-Node-Box and Balance-Node-Box ([Interface language](docs/Language.md)).
- Developers: ruff checks that a multi-line docstring in `tools/` has a `Returns:`, `Yields:` or `Raises:` section where
  the function returns, yields or raises (rules DOC201, DOC402 and DOC501, preview rules of ruff 0.16.5). 194 docstrings
  gained a section; DOC502 stays off.
- Developers: the list of the host suites in `STATUS.md` is written by `tools/gen_status_suites.py --write` from the
  `@brief` of each file of `test/host/`, and CI holds it with `--check`. A new suite needs no line in `STATUS.md`. What
  the hand-written paragraphs of Tests and CI said of single suites is in the briefs and the blocks below them.
- Developers: `tools/check_file_comments.py --check` fails on a file without an opening comment and on a web export
  without a description: TypeScript and JavaScript of the web apps, C and C++ of `test/host/`, shell scripts, CMake
  files and workflows. The 972 files of `test/host/` open with `@file` and `@brief`. The generators of `viewer/src/gen/`
  write a description above each export; the words of the figures table come from `ui_text.def`.
- Developers: the weekly mutation run fails on a survivor in `shared/safety` that `test/mutation_accepted.toml` does not
  list, and names the new ones in `shared/outputs`. It has 12 shards in place of 6, so every mutant of `shared/safety`
  runs each week: at the measured 84s a mutant 6 shards left 105 of them. The part of `shared/outputs` starts a tenth
  further with each run ([Accepted survivors](CONTRIBUTING.md#accepted-survivors)). New host cases kill 41 survivors of
  `shared/safety`.
- Developers: CI holds a floor of the branches in `shared/safety`, `shared/outputs` and the files that read input from
  outside, for each group and each file (`BRANCH_FLOORS` in `tools/coverage.py`).
- Developers: the tools list the files of the tree through `tools/lib/git.py`. `gen_sign_vectors.py` and `jlc_stock.py`
  have tests.
- Developers: every workflow downloads artifacts with `actions/download-artifact@v8`. The first job of a release, the
  wiki publish and the privacy page check out the files they read and not the whole tree.
- Developers: a release starts at once when a CI run of its commit passed, and fails within 1min when each one failed or
  none exists. It waited 10min for another run to appear. It still waits, at most 90min, for a run under way.
- Settings loaded together, from a settings backup, with a reset or with DISCARD, reach the outputs together. The S.BUS
  scales, the servo ID, the servo target, the hardware stop, the range warnings and the ramp arrived one by one, and the
  panel could go by a mix of old and new ones in between.
- `STOP is latched` goes from the band with the reset of the STOP, and no other alert goes in its place. An alert of the card
  or of the C6 that came at the same moment was taken back instead, and one of two refusals close together stayed.
- The link-lost screen opens for every new outage. When the IOmcu answered at the moment the screen opened and the link
  went again within 50ms, the new outage opened none.
- The pages [Problems and solutions](docs/Problems.md) and [Probleme und Lösungen](docs/Problems-de.md) are written
  from the files of `help/problems/`, which hold each problem in English and German with the ID of the
  panel's text it shows. The web help has them as a page, "Problems and solutions", and `help/problems.json` lists them
  for a program; the help site publishes it as `help/problems.json` beside its pages. `tools/problems.py --check` fails when a quoted text is not the panel's word for word. Two quotes had
  changed on the panel and are corrected: the line for a missing power node reading (ARM on MOTOR & ESC or ESC STICK)
  and the line of a lost servo node. The German page had two more.
- Problems and solutions: 19 more problems with cause and steps. The bus-fault screen's four start-up verdicts and
  its three states of a lost link, the firmware that does not fit, the restart of the IOmcu by its watchdog, a latched
  STOP and a reset that fails, a stalled screen, a touchscreen that does not answer, the restart of the panel, an update
  that blocks ARM, a programmer that holds a port, the card's messages in a run, and the AS5600's four lines.
- UPDATES shows a row for each bound servo node and angle node under the six steps: the node's name (`SERVO NODE`,
  `SERVO NODE(9x)` once its INFO names that board, `ANGLE NODE`), the version it reported while linked or `-`, the tag
  `BY USB` and the address `subtilitas.github.io/rcbench/flash/`. The row is information, no step and no control. With
  one bound node the rows stand 50px apart, with two 44px; with none they keep 56px. The servo node's update over
  Bluetooth LE is not offered. The angle node's view carries its firmware version
  ([Updates](docs/Screens.md#the-servo-node-and-the-angle-node)).
- Problems and solutions: 35 more problems, 103 in all, in three new sections. "Servo programmers" holds the KST and
  Chaservo programmer, the Hitec programmer and the batch of a plane: refusals of CONNECT, failed and interrupted writes,
  the card, files, hard limits, LEAVE and the IOmcu's answers. "ESC programming" holds the ESC signal wire, the YGE
  page and ESC STICK programming. "Supply and current sensors" holds the PD mini's alerts, an ON that does not take,
  PROG 5V missing or lost, the refused set-up of the current sensors, a sensor that does not answer, and an IOmcu that is
  too old for a device. Texts of the panel named by a problem: alerts 44 to 94 of 177, refusals 5 to 233 of 709.
- Developers: `tools/check_docs.py` does not report a German quote that is a whole text of the screen and begins with
  the English name of a label, such as `PULSE LOWER liegt zu tief.` The Problems pages are generated and are not
  counted by `tools/check_sizes.py`.
- The second Dial, the Guition JC3636K518C, takes input. A detent of its encoder counts once, when the line of its
  direction was low for 300us; the next one counts once the line was high for 3ms, and a shorter spike counts nothing. A
  finger held still on the glass is the screen button: PRESS before 1,000ms, HOLD at 1,000ms, also after a slide that
  then rests for 1,000ms, the warning before the switch-off at 5s and the forget at 10s; a tap within 500ms is also a
  TAP. Its motor ticks at each detent and confirms PRESS and HOLD. The update's question reads TAP TO ACCEPT, and only a
  touch that starts while the question shows answers it. It reads its cell once a second and reports LOW below 3.50V and
  EMPTY below 3.35V; an empty cell shows BATTERY EMPTY for 6s and switches the knob off. OFF in the switch-off's choice
  puts it into deep sleep, and a turn wakes it. The console has `enc`, the encoder's last 32 edges ([The Guition
  K518](docs/Dial.md#the-guition-k518)).
- A read of a Dial's STATUS never mixes the bytes of two of them.
- The JC3636K518C whose touch controller does not answer resets it after 500ms. After 600ms, or when it fails 5 reads
  in a row twice within 3,000ms, the knob counts no detents and sends nothing for 1,200ms at least, so the panel
  switches an ARMED bench SAFE: the glass is the knob's only way to do that. Its face reads THE TOUCH DOES NOT ANSWER,
  and it comes back by itself. A finger that rested through failed reads gives HOLD after 1,000ms.
- SETUP > WIRELESS > DIAL shows the linked Dial's model and its cell, read every 5s, and every 2s once
  it is low. The Dial's row on UPDATES offers the
  image of its board, `rcbench-dial-k518-<version>.bin` for the JC3636K518C, whose accept reads TAP THE DIAL TO ACCEPT.
  A JC3636K518C on a release before 0.24.1-rc8 needs one flash over USB: its firmware reads no tap to accept. Below
  0.24.1 its row says so; 0.24.1-rc3 to rc7 read as 0.24.1, and their update ends as `not accepted in 30s, try again`
  ([The panel](docs/Dial.md#the-panel)).
- The web flasher's hint for the JC3636K518C names any USB-C cable, USB-C to USB-C too; it asked for USB-A to USB-C.
  It offers no release before 0.24.1-rc8 for this board, whose image reads no turn.
- ESC wire and YGE: ABORT ends every other press with it. With `BY HAND`, a finger held on `POWER IS ON` while another
  pressed ABORT sent `POWER IS ON` as it lifted, in the ABORT's place when both came in one frame. A new tap
  in the ABORT's own frame does not take its place either. The page with ABORT covers whatever the session has open
  ([Safety](docs/Safety.md)).
- ESC wire: an IOmcu page that stops answering during a session keeps its own message. The message of a STOP by the
  operator took its place, from the STOP the link itself sends.
- ESC wire and YGE: a supply that fails after a request with no answer has its own message, and so has every other
  error that follows. The message of the unanswered request stood in its place.
- KST: ABORT during a CONNECT ends its READ too. When the ENTER ended before the ABORT was sent, the READ went out all
  the same. ABORT also cancels a LEAVE the IOmcu refuses or does not know. LEAVE went on in another form after it.
- The bus-fault screen's hold is the one of every other screen: an OFF pressed on the servo node ends it, and a report
  that arrives under the finger asks for a new press. The finger that held on for 2s acknowledged the new report too.
- SERVO NODE > TEST: HV SERVO goes OFF on the press beside an open list as well. The press closed the list and left
  HV SERVO ON.
- The panel restarts with an error when the memory for a board's drawing is missing at the start, as for every other
  buffer. The drawing stayed away without a word.
- The configurator, the web flasher, the log viewer, the inlay creator, the panel help and the models from users link to
  each other under their headers. A new page, [What belongs to the
  bench](https://subtilitas.github.io/rcbench/help/parts.html), lists the parts, the nodes and the web pages.
- RECEIVER and SERVO NODE have a screen guide: "?" in the band marks their controls and says what each does. A page is
  left out while it would cover a control that stops ([The screen guide](docs/Screens.md#the-screen-guide)).
- The web help has a page for SERVO NODE, with its 7 tabs, the way through them and its messages. The page for RECEIVER
  has the way from the wire to servos that follow the receiver, and what each message asks for.
- Every wiki page names the version it describes under its title and links to the pages of other versions.
- The quick start flashes the panel and the IOmcu in the browser, with the [web
  flasher](https://subtilitas.github.io/rcbench/flash/), and has a table of which image goes on which board. The release
  files with `sha256sum` are the way for a computer without Chrome or Edge ([Quick start](docs/FirstRun.md#quick-start)).
- Texts: the footers of the configurator and the flasher say that rcbench is under development and that functions
  change between releases. The first check of the bus-fault list for a silent IOmcu is its USB console. The pairing
  texts of the servo node name the steps in the order of the node's screens: restart, MENU, BOND, hold PAIR. The help
  of the NO LINK chip starts with the checks. The servo test's brown-out line reads "lower not measured".
- The Units setting is gone from the settings; it had no row and no effect. A key stored earlier is erased at the next
  start, and a settings file that holds it loads.
- The German pages group thousands with a dot (10.000ms), and `tools/check_prose.py` holds them to it. Both READMEs
  have a table of the top-level folders.
- Developers: the files of `shared/ui` lie in 19 folders, one for each screen or part, and its public headers in the
  folders of the same names below `shared/ui/include`; the files of `firmware/node/main` lie in 7 folders. An `#include`
  stays as it is. [A branch from before the folders](CONTRIBUTING.md#a-branch-from-before-the-folders) says what such a
  branch does after it merges.
- An ARM, a position, CENTER, a sweep and CONNECT of KST, HITEC, ESC WIRE and YGE go to the port they were pressed
  for. When SERVO's target or the page's port is another one by the time the command is carried out, nothing is
  driven or powered and the panel names the port as the reason; a settings backup read late sent them to the new port
  ([Safety](docs/Safety.md#an-order-goes-to-the-target-it-was-pressed-for)).
- An ARM that a STOP, its reset, a DISARM, a change of screen or a lost touch overtook, or that RECEIVER ended, names
  the reason in the band and what to do. So does an ON of the PD mini or of PROG 5V that a STOP, an OFF, a change of
  the wiring or a lost touch overtook, or that a programmer's port refuses. The screen went back to SAFE or off
  without a word. What an error or a stop of the bench's own overtakes says nothing of its own: that alert stands.
- SERVO and the Dial show ARMED and offer DISARM while any port of a servo node is ARMED, also when SERVO's target
  has changed since the ARM; DISARM, HOLD and RELEASE reach that port. SERVO read SAFE, they went to the bench
  alone, and the node stayed ARMED. A settings backup is not loaded during such a run, nor over the target of a
  HITEC session.
- ABORT and LEAVE of KST and HITEC go to the board that holds the session, whatever the target is by then.
- Servo node: a refused throttle stays named in 3 packets, so an operation that ends right after it does not hide
  it, and the first refusal of each run is named. The panel showed no reason for a motor that stood at 0.
- The docs have a page of the boards with a listing on Amazon.de, [Parts on Amazon.de](docs/AmazonParts.md), in English
  and German. Its 12 links are affiliate links and marked as advertising.
- The website has a page for models from users, [subtilitas.github.io/rcbench/contributions/](https://subtilitas.github.io/rcbench/contributions/), in English
  and German. Its first model is the bench case adapted by dschmibee: the stop button in the left wall, the PD mini
  turned by 90 degrees and M3 threads cut into the plastic. STEP and STL are in `hardware/mechanical/models/users/`.
  The configurator, the docs and the README link to the page.
- LIMIT RUN without a PD mini says on its card `ONLY THE SEARCH RUNS: PROGRAMMING NEEDS A PD MINI`. It read
  `NO PD MINI TO SWITCH THE SERVO: SET ONE UP ON SUPPLY` beside a START that was enabled.
- KST and HITEC: the reason an UNSAFE refusal gives on the page follows the heartbeat fault at once. It stayed as
  drawn until something else on the page changed.
- KST and HITEC on a module name the port in the state line as in the line above it, `GPIO 13 PROG PORT 1`. They
  read `PORT 1` there.
- The same action looks the same on every screen. Every 2s hold that switches an output on, arms or starts a run
  is green and fades to the red or amber it turns to: on SERVO NODE ARM NODE, RAIL ON, a port's ON, ACTIVE PORTS
  ON, a raise of the set point, READ ALL 9 and ARM + START, and Arm node on WIRELESS, which were neutral; CONNECT and ENTER AGAIN of the
  ESC wire and YGE, WRITE n VALUES of YGE, HOLD 2s: RUN of ESC STICK and HOLD 2s: MOVE of HITEC, which were dark
  with a red edge. The hold times are as they were. CONNECT and ENTER AGAIN of the ESC wire and YGE, ARM of RECEIVER and
  the HV warning's OUTPUT ON are grey while a reason stands in the way, and a press names it; the hold ran 2s first ([Button
  colours](docs/Screens.md#button-colours)).
- The label of such a hold says the gesture where it fits: `HOLD 2s: ARM`, `HOLD 2s: OUTPUT ON`, `HOLD 2s:
  CONNECT`, `HOLD 2s: DONE` before a stick run's power-up. They read `ARM`, `OUTPUT ON`, `CONNECT` and `DONE`, and `HOLD 2s TO CONNECT`, `TO RUN` and `TO MOVE`
  now have the same form. The HV warning's hold reads what it does, `HOLD 2s: OUTPUT ON` or `HOLD 2s: ARM + START`.
- RECEIVER has ARM and DISARM in the footer's middle slot, as every screen, and the PASS-THROUGH switch in the
  right one. They stood the other way round. The switch reads what a press does, `PASS-THROUGH ON` in green
  and `PASS-THROUGH OFF` in red, and is grey while an ON would be refused; it read `PASS-THROUGH: ON` in green while it was on.
- SERVO NODE writes `RAIL ON` and a port's `ON` in the red of their OFF buttons. They were green.
- FILES has DELETE and OPEN neutral, DELETE with a red label, as LOGS. They were red and cyan.
- KST's home tag reads `KST`, as `HITEC` and the other pages of SERVO. It read `SERVO > KST`.
- BACK, CLOSE, CANCEL and LEAVE have one meaning each. A question's no is CANCEL, where KST, HITEC, YGE and PLANE
  read BACK, and STAY where it asks about leaving: LEAVE PROGRAMMING, and a PLANE result not saved. CHANGED ON THE CARD of PLANE and of the text editor has CANCEL in place of STAY; COMPARE's panel closes with CLOSE in place of DONE.
  BACK of the ESC wire and YGE pages stands at the top left, as on ESC STICK; it stood at the top right
  ([Leaving a page](docs/Screens.md#leaving-a-page)).
- Larger touch targets: on SERVO NODE's PASS a row opens the source list from its left end to the list's edge; the
  tabs of SERVO NODE, LOGS, FILES and SUPPLY and GRAPH and TABLE of a run take a press on 48px. They took it on 28 to
  40px ([Touch targets](docs/Screens.md#touch-targets)).
- LOGS TABLE: a value's difference to file 1 ends 16px before the next file's value. It ended 4px before
  it.
- LOGS lists the runs of a servo's folder with the highest number of each kind first, and COMPARE offers the
  runs of the open file's kind alone. It listed the oldest first, and files it then refused.
- The bind question and the help of SETUP > WIRELESS say that a bind is saved by itself once the bench is
  SAFE. They asked for a save nobody has to make.
- A servo test whose report found its name taken on the card says so and what to do, in place of
  `Card error. Servo test files are incomplete.`
- READY of RUDDER AUTO in a PLANE batch says what ANGLE counts from: `-1.0° FROM START`, from where the node
  stood as the page opened ([Servo by servo](docs/Planes.md#servo-by-servo)).
- PLANE: after CENTER, LIMIT RUN, RUDDER AUTO and AUTOMATIC TEST the card reads SWITCHING OFF, then
  EVERYTHING IS OFF, until the port is back, as in FINE CENTER. It read IT RUNS: HANDS OFF. STOP RUN is there
  while another servo of CENTER's row follows by itself.
- PLANE's set-up no longer names the servo on screen as the next one: with no other open the button is grey
  and reads `ONLY THIS ONE IS OPEN`.
- PLANE: with ONLY ONE SERVO, or one left in the row, the page before the first servo is about that one:
  `HOLD 2s: CENTER`, its name, its port on a node, and its place in the batch in place of `1 OF 1`. The line beside
  the hold reads `HANDS OFF: the servo moves at its own full speed.`, and with one left ONLY ONE SERVO and `Tap a
  servo to leave it out.` are gone.
- IOMCU: the holds for INSTALL LOGIC ANALYSER and BACK TO NORMAL IMAGE are grey while an ARM is on its way,
  with the reason under INSTALL. The update refused them after the hold.
- MOTOR & ESC names the figure beside the poll rate as what it is, `CAN ERROR LEVEL 12`: the IOmcu's CAN
  receive and transmit error counters added together, which fall again with good frames. It read `ERR 12`,
  like a count ([The plot covers one run](docs/Screens.md#the-plot-covers-one-run)).
- A refusal says what happened and what to do now, on the panel, on its web pages, in the alert band and on
  the nodes' screens: `Wi-Fi could not start: NOT ENOUGH INTERNAL RAM.` reads `Wi-Fi could not start, too little
  memory is free. Restart the panel.` 1069 texts changed in English and German. Codes and register names stand
  at the end in brackets. Three causes have a text of their own: PROG 5V that is not read, a pass-through with
  an IOmcu before 4.55, and a full card at a servo test, each with its way out
  ([Refusals](docs/Language.md#refusals)). An error of the servo node, which latches the panel's STOP, asks for
  STOP and its 2s hold before ARM. An `UNSAFE` refusal on the receiver, ESC WIRE and YGE pages tells a missing
  heartbeat from a stop that still stands, and a failed upload on the web page names its cause.
  `tools/check_texts.py --check` fails on a refusal without an action in either language that has no reason in
  `tools/check_texts_refusals.txt`, and on a buffer shorter than a text written into it.
- ABOUT shows its line for an IOmcu that has not answered whole (it ended after 23 bytes), and so does the
  UPDATES guide for the label of the C6 radio's key (31 bytes).
- The TEST tab of the servo node shows the reason a run ended with whole: the line ended after 47 bytes.
- After the panel's own IOmcu refuses ARM in a run with a servo node, the band asks for STOP and its 2s hold
  first, without which the node's ARM is refused. A PLANE batch step held back by a setting in use names it.
- The TEST tab of the servo node reads `ARMING THE SERVO NODE` while a paired node takes the panel's hold,
  and asks for a hold on the node only while the node shows its card. After a stop, `RAIL ON` or a port's `ON`
  is named as enough.
- A port carries the name of the connector its plug goes into, the same on SERVO, KST, HITEC, ESC, RECEIVER,
  OUTPUTS, LAYOUT, the READY cards, the footer and the alerts. On the rbmod carrier that is the connector and
  the position the board prints: PORT's list reads `J2 SERVO OUTPUTS` and `J1-1 PROG PORT` to
  `J1-4 PROG PORT`, the PORT button `J2-1,2 SERVO PWM`, MAPPING and the cells of OUTPUTS `J2-1` to `J2-4`. They
  read `OUTPUTS`, `PROG PORT 1 GPIO 13`, `PROGP01  GPIO 0`, `SERVO PWM GPIO 4 GPIO 5` and `PWM01`. V1 and V2 each
  name their own pins. Until the IOmcu has told the carrier's version, as with one older than link 4.61, a port of
  J1 is named by its GPIO, `GPIO 15 PROG PORT 4`, and the drawings light no position of J1:
  `VERSION NOT READ: SEE LAYOUT`. A loss of the link changes no name. A plane's ports read `J1-1` to `J1-4` there; its file keeps
  `P1`. A programmer's session on a servo node names `NODE S3` in every line. A module names the GPIO first, `GPIO 13 PROG PORT 1` and `GPIO 2 SERVO PWM`, and its list
  has the pins in it. No pin, no choice and no order changed
  ([Port names](docs/Screens.md#port-names)).
- The alert after an ESC wire or YGE session whose pin did not come back names the port, or the slot with its
  place, `J2-3 SLOT 1`, counted from 1. It counted from 0.
- The rows of every READY card of SERVO and of a PLANE batch have six signs in place of the dots: a green
  check, a red cross for what is missing, a green arrow for what START, ARM or CONNECT does itself, an amber
  bolt for an output that is on, a grey dash and an amber triangle for a look. A red dot stood both for a
  missing part and for a supply that is on. The card's first line reads READY only where START takes a press,
  else `1 MISSING: TAP METER` with the row a tap mends, RUNNING or ARMED
  ([The signs of a READY row](docs/Screens.md#the-signs-of-a-ready-row)).
- Every reason that refuses START, ARM or CONNECT has its red row. These had none, or an amber one: a meter
  whose channel is being set; on KST and HITEC a latched STOP, an ARMED bench, no IOmcu link, a port held by
  another programmer, SUPPLY's limits and a supply under 4.8V; ANGLE without a reading for the first
  move of LIMIT RUN in a PLANE batch.
- A supply that is on reads `ON` on every READY card and on a PLANE batch's, also where it is refused,
  `ON: BELOW 4.8V`, and while PORT is red. LIMIT RUN and RUDDER AUTO read `5.0V 2.00A`, or `--` with PORT
  red; a PLANE batch read `5.0V` with the supply on. On KST and HITEC a press on the row that reads `ON`
  switches the output off with OUTPUTS chosen too.
- RAIL and SUPPLY on the READY cards read `NO READING` in amber while the INA3221 is silent: a rail fed from
  elsewhere may be live. They stayed green with the last window's volts. START is refused by METER, as before.
- A servo node(9x) that is not linked is one red row, PORT. LIVE, SWEEP and RUDDER had three for it.
- LIVE, SWEEP and RUDDER: a press on a grey ARM names the reason in the alert band where the receiver feeds
  the output or the port gives no pulse. The press did nothing.
- A button that cannot work is grey, and a tap on it names the reason: SUPPLY's OUTPUT ON while the PD
  mini does not answer, and CONNECT on KST and HITEC while the port has no pin, a classic servo has no PD
  mini, the bench is ARMED, STOP is latched or the supply's limits stand against it. They were green, and
  the 2s hold ended in a refusal, or in nothing on SUPPLY. The READY card's row is red with the same
  reason: PORT `PORT WITHOUT A PIN`, PD MINI `NEEDS A PD MINI`. OUTPUT OFF, LEAVE and ABORT stay as they were
  ([Button colours](docs/Screens.md#button-colours)).
- LIMIT RUN and RUDDER AUTO started on SERVO on a port of a paired servo node with APP MODE on take one 2s hold,
  on the panel: the node's card `ARM FOR ONE RUN` no longer opens for them. With another port on, or
  the set point outside 4.90 to 5.10V the card asks as before, and the ARM row of READY says so before
  the hold: `2s HERE, 2s ON NODE` ([The panel's grant](docs/Nodes-servo.md#the-panels-grant)).
- SERVO NODE: after a run on a paired node that ended with STOP or an error, the 2s hold of RAIL ON or a port's
  ON is enough. The node refused it until ARM NODE was held. With the rail off a higher set point stays refused
  until RAIL ON was held.
- Servo node: a run's end whose write to the node was lost goes again. The node kept the run's grant for up to
  30s and then switched every output off.
- READY of RUDDER AUTO in a PLANE batch takes the zero of its ANGLE row from the angle node alone. With the
  AS5600 or the IMU as ANGLE SOURCE, or NODE on its other AXIS, the row took it from that angle and read, for
  example, -178.6° on a surface at rest. The run was not affected: it takes its own zero.
- The menu has no BATTERY tile any more. No board measures cells, so its page only ever read NO PACK. The page
  and its web help are gone until a cell monitor feeds them; the RECEIVER tile takes
  its place too and is two columns wide ([Menu](docs/Screens.md#menu-marks)).
- Safety: DISARM on RECEIVER switches every output off, as DISARM on LIVE, SWEEP and RUDDER does: the
  PD mini's output and PROG 5V too, whichever screen switched them on. They stayed on, and a servo lead on
  J2 stayed live behind a SAFE bench. The receiver on PROG 5V goes dark with it; before the next ARM hold
  each ON for 2s again ([The servo supply](docs/Receivers.md#the-servo-supply)).
- LIMIT RUN with SEARCH ONLY on a PROG PORT, on SERVO, in a PLANE batch and on a servo node, searches a
  servo that no programmer reads, an analog one for one: from PULSE CENTER out to PULSE MIN and PULSE
  MAX, as on a SERVO PWM pin. It ended with `no KST or Chaservo servo read`. The card, the report, the
  CSV and a batch's SUMMARY say that the servo's values were not read. A port that answers nothing and
  draws under 20mA ends as FAIL. SEARCH + PROGRAM, SERVO PULSES at 1000-2000 and RUDDER AUTO still need
  the answer ([The read first](docs/Servo.md#the-read-first)).
- Safety: a programming port that cannot give the pulse never reads back as pulsing. SERVO, its runs and
  a PLANE batch do not arm on it. The start switched PROG 5V on and armed with no pulse on any pin.
- J1-1 of the rbmod carrier while J2-4 carries a PWM output: PORT is red on the READY cards of SERVO
  and of a PLANE batch before the hold, ARM is refused, and the port list of a plane has the reason under
  the port. The cards name `J1-1 SHARES PWM SLICE 0 WITH J2-4 (GPIO 1)`. The same holds for a port of a
  board wired by hand that has no pin or is not on SERVO PWM: it was refused after the hold.
  On the rbmod carrier a port's switch to SERVO PWM that gets no answer, or that the IOmcu refuses as busy,
  is asked again after 2s; it was given up until the port or the choice changed
  ([Servos and ports](docs/Planes.md#servos-and-ports)).
- A target on another INA3221 channel: the meter's row reads for 3s at most
  `THE INA3221 IS BEING SET FOR THIS PORT, 3s AT MOST`, and the hold stays grey. It read
  `SERVO CURRENT METER (INA3221) NOT SET UP`, then `NO INA3221 MEASUREMENT WINDOWS YET`, on a bench with
  nothing wrong. After the 3s it reads these as before.
- PLANE on the carrier: a servo that is not seen, does not answer or barely moves the angle node is asked
  for by its slot first, `Is the servo in the right slot, J1-1`: every slot has the 5V, one the
  pulse.
- LIMIT RUN, RUDDER AUTO, the AUTOMATIC TEST and every run of a PLANE batch on the bench start no automatic
  log. With Auto logs ON each ARM inside one wrote a `servo run_NNN.csv` or `SERVOnnn.CSV` with no row of the
  run, beside the file of the run itself. ARM on LIVE, SWEEP and RUDDER writes one as before
  ([Labelled servos: filing](docs/Servo.md#labelled-servos-filing)).
- The report, the card and the CSV of LIMIT RUN, RUDDER AUTO and the AUTOMATIC TEST name the error that ended
  a run with its site, `ERROR LIMIT` or `ERROR DIAL`; `STOP` is a pressed one. Each error read `STOP`. The line
  of a start that failed and PLANE's result name it too. The last
  row of the CSV holds it as `end=` in `info`, which an older image and the log viewer show in the table and
  skip ([Logs](docs/Screens.md#logs)).
- SETUP > LAYOUT: CARRIER, V1 or V2, says which rbmod carrier the module is on. PROG PORT n is J1 position n
  on either, for the servo's pulse, the KST, Hitec and ESC programmers, RECEIVER and the watches. On a V1 the
  ports are GPIO 15, 0, 13 and 14; a servo in position 1 with PROG PORT 1 chosen got the 5V and no pulse.
  The drawings of J1 and J2 have GND on top on a V1. A change keeps every kept port number on its GPIO, so
  choose the port of the servo's position again. The record of an interrupted KST or Hitec write follows the
  GPIO too. A notice says when the numbers follow a version nobody tapped. The IOmcu keeps the version; link protocol 4.61, page BOARD
  ([V1 or V2](docs/Carrier.md#v1-or-v2)).
- `docs/Carrier.md`: the rework of a V1 for GPIO 26 is at J1 position 1, through R1, not at position 4.
- Safety: a write of a KST or Chaservo servo's NEUTRAL that was cut keeps CENTER of a PLANE batch from
  starting on that port, of the bench or of a servo node, until its record is gone: on SERVO, tab KST,
  READ ALL, then RESTORE, or discard the record. The servo went to a center made of an old and a new half
  ([An interrupted write](docs/ServoProgrammer.md#an-interrupted-write)).
- The record of an interrupted KST write on a servo node's port names that port. A servo on PROG PORT 1 of
  the bench counted as the one of the record, and so did a servo on the same port of another servo node.
  `KST.TXT` then has the lines `node=` and `addr=`, the node's Bluetooth address, and is version 3, which an
  older image does not read; a record of a bench port stays version 2.
- The panel's record of a servo's values before a run holds its NEUTRAL too, once a run writes it. A record
  of an older image is read; an older image does not read a record of this one.
- `batch_NNN.csv`, format 3, has the columns `center` and `neutral_was_dus`. They are empty: FINE CENTER, the
  step that fills them, is closed until the direction of a KST servo's center is measured
  ([The center set by hand](docs/Planes.md#the-center-set-by-hand)).
- UPDATES names the release candidate a sensor node runs, as `-rcN` after its version, and
  offers and counts the update to another one. A node on an earlier release candidate of the panel's
  number read as up to date. A node names its rc from this release on; an older one reads without it and
  is offered the update until it has it. On a final release a node on an earlier rc of its number still
  reads as the same version ([The sensor nodes](docs/Screens.md#the-sensor-nodes)).
- UPDATES > WIRELESS DEVICES: the hold on a display, 1.85 or 1.69 node names that node, as the heading
  does, `HOLD 2s TO UPDATE THE DISPLAY NODE`. It said POWER NODE. The versions' line reads `Node:` for
  every board and is no longer cut at the hold while the node is not connected.
- UPDATES' step list shows a version's `-rcN` whole. It was cut after 8 characters.
- Safety: LIMIT RUN switches the servo's supply off after FOUND, FREE and PASS too, as RUDDER AUTO and
  PLANE do: PROG 5V, the PD mini's output, or a servo node's port and rail. The supply stayed on, while a
  person reaches for the linkage next. The result page of LIMIT RUN and RUDDER AUTO says whether the
  servo has power, and warns where a supply feeds it that the bench does not switch
  ([The servo's power after a run](docs/Servo.md#the-servos-power-after-a-run)).
- LIMIT RUN with SEARCH+PROG asks about an end below 40% of its side's travel before it writes it, once
  both sides are searched, with the pulse and the supply off. It ended as FAIL below 25%, and wrote from
  there on. The page names the end, the value and the share; HOLD 2s: WRITE IT writes it, DO NOT WRITE
  leaves it, and the other end too unless a failed run before has found which value limits which side.
  The report, the CSV and the row of a PLANE batch say what was measured and answered; `batch_NNN.csv` is
  format 3 for it, formats 1 and 2 are read as before, and an older panel does not read format 3
  ([Method](docs/Servo.md#method)).
- Safety: `PORT OFF`, `RAIL OFF` and `ALL OFF` pressed on the servo node itself end a CONNECT, a LEAVE
  and a run of the panel on it, as an OFF at the panel does. The panel and the servo node both need
  this release: with one of them older an OFF on the node still does not last through a CONNECT from
  the panel, and a STOP on the node does.
- Safety: an OFF pressed in the 1 to 2s before a run's CONNECT ends the run. The run's CONNECT switched
  the output on again, PROG 5V of the carrier among them. That is every run on SERVO, SERVO NODE >
  TEST, READ ALL 9 and a batch's ports.
- Safety: a supply output that is on though no screen switched it on, as after a restart of the panel
  alone, goes off as SUPPLY, SERVO, MOTOR & ESC (ESC STICK) or RECEIVER is left, and the band says so. It stays
  while a programming port holds it, a run is under way or PASS-THROUGH is on. PROG 5V of a carrier that
  switches it does the same as SUPPLY, SERVO or RECEIVER is left.
- `The supply was switched off after CONNECT and stays off` shows for the CONNECT and its first read. A
  later read, or a supply that fails in the session, says its own reason.
- SERVO > PLANE > BATCH on a servo node(9x): the 2s hold on the panel starts a servo's run alone, with the
  panel paired and APP MODE on. The node arms for that run, port and voltage only; without port switches on it
  every servo plugged in gets the voltage. An older node or
  panel keeps the second hold on the node.
- A servo node(9x) accepts a paired panel without ACCEPT THIS PANEL while APP MODE is on, on a new link and
  after the panel's STOP is reset. Accepting switches nothing on. APP MODE off ends it at once, a run
  with it.
- Safety: a STOP pressed on a servo node(9x) that asks nobody for a hold latches the panel's STOP too, also
  between two ports of a batch. The row, the set-up or the step ends and needs a new hold.
- A servo node(9x) names the paired panel that holds its link on its screen. While a panel's hold runs a port,
  the screen shows which port, which panel, whether the output is on, and a STOP that acts on the
  press; it stays between the ports of a row. A second panel is turned away and reads `TAKEN BY ANOTHER DEVICE`; the first keeps the link.
- Developers: CI runs the host suite under the sanitizers in three jobs, each over a third of the
  tests. `tools/suite_shards.py` reads the tests and their programs from CTest and builds only
  those of its part.
- SERVO NODE: a throttle the node refuses is named with its reason, `MOVE THE THROTTLE TO 0 FIRST` for one
  that did not start at 0. The notice read `SERVO NODE REFUSED ?: ?`.
- The status band shows on every screen that a supply output is on, with its voltage: `7.4V ON`. It
  covers SUPPLY's output, the programming ports' 5V and the servo node's rail, as their IOmcus report
  them. An output that does not answer reads `--V ?`. A tap names what switches it off.
  Where the band is full, the run clock gives way first.
- The guide and the web help say how CENTER and CENTER ALL move a servo: at its own full speed, as
  the bench cannot know where it stands. They said "slowly". Keep hands and tools clear of the
  surfaces.
- Developers: `shared/base` holds the helpers several modules need: SHA-256, the CRC-32 of ZIP with
  and without a table, and little- and big-endian bytes, under the host suites `test_base_sha256` and
  `test_base_helpers`. `mstime_since()` is the time since a start that another task may have stamped.
  `link_regs_crc()` is the check of the registers staged on a programming page.
- Safety: after `RAIL OFF`, `PORT OFF` or `ALL OFF` pressed on the servo node, a command of the panel that
  was already on its way, or a 2s hold that was running on the panel, no longer switches that output on. The node
  refuses such a command for 2.5s, and the panel ends the hold and says so. A motor on that output goes to 0 and stays
  there until a new ARM.
- SERVO > PLANE > EDIT PLANE: RENAME gives a plane on the card another name, its batches stay with it.
  DELETE PLANE takes the plane and its batches off the card after a card that asks and a 2s hold; the
  servos' runs stay. Both are refused while an output is on. A power loss in the middle leaves the
  plane as it was or the new state.
- SERVO > PLANE > BATCH: the card of CENTER says `HANDS OFF: each servo moves at its own full speed`
  beside the hold, and the page says it while a servo goes to the center, on the bench and on a servo node(9x).
- `BENCH/RCBENCH.LOG` gets the link report's line only while the link to the IOmcu is down. On a healthy
  link it got `link=down for 0s` every 60s.
- A run or a servo test never empties a log file that is on the card already. A number with a name the
  card does not look up, asked twice 100ms apart, is stepped over; the third such number ends the attempt with
  `Cannot read the card.`, and the next run tries again. A failed look-up read as a free number.
  A test's report whose name is taken is not written, and the band says the test's files are incomplete.
- UPDATES: a download that a stop ends at its last step reads as ended. It could read as staged with no
  image behind it.
- A file from GitHub keeps to its time limit and ends within 1s of a stop while it arrives a few bytes
  at a time. The head of an answer is not held to it: it is read with up to 10s a read.
- WI-FI: an upload dropped by STOP or an ARM once it has arrived is answered with
  `The upload was dropped on the panel.` It read that another upload was active.
- UPDATES > PRINTER FILES says so when the firmware's version gives no file name to fetch.
- The board RSN9 has one name on every screen, page and document: servo node(9x), German Servo Modul(9x).
  It is board 4, with 9 servo ports and a rail of its own. SETUP > WIRELESS reads `4 SERVO NODE(9x) 4.47`,
  a refusal reads `ONLY ON A SERVO NODE(9x)`, and the web flasher lists `IOmcu on the servo node(9x)`. A
  servo node with either board stays servo node; its German name is Servo Modul, on the node's own screen,
  the SERVO tile and the page's title too, which read REMOTE SERVO and SERVO NODE. `rsn9` stays in file
  names, commands and build targets ([The servo node's screen](docs/Nodes-servo.md)).
- SERVO > PLANE > BATCH: the names of the READY card's rows keep their width beside a wide value, which takes
  a smaller face instead. SERVO NODE was cut beside `1000/1500/2000us`.
- SERVO NODE's tile shows its whole line: in a smaller face, and the state alone where the node's name and the
  state are wider than the tile. `VERBUNDEN, KEIN ZUSTAND` was cut beside the name.
- German: CONNECTING reads WIRD VERBUNDEN, and the servo node's buttons of a port or a channel read
  `2s HALTEN: PORT EIN` and `2s HALTEN: SCHIENE EIN`.
- `hardware/mechanical/models/casing/`: the front half of the 1.69 node's case is a solid ring,
  round outside, in place of the rim with the dust lip. Its rim is level with the glass and
  follows the glass's curved edge 0.10mm off it; the gap is open to dust. It prints rim down on
  one closed ring, without support. It is printed and fits on the printed back half with the
  slot, whose shape is unchanged; the closed back is not printed. The calibration plate
  `lcd169_cal_plate` carries the node on that rim in recess 2, so a plate and a front half of
  0.24.1-rc7 do not go with the new ones; the plate is not printed.
- `hardware/mechanical/models/casing/lcd185_case_power.step`, `.stl`: the 1.85 node's case for the
  POWER role. An opening of 7.0 x 3.8mm at J7 lets the 4 leads to the INA228 board out, a cable tie
  through the bracket under it takes the pull. `lcd185_case` is unchanged. Not printed yet; the size
  of J7's plug is estimated from the socket ([Wiring](docs/Nodes-round.md#wiring-in-the-power-role)).
- SERVO > PLANE: SELECT has the row NEW ID: the next id for the chosen position, with its folder on the card. On a
  card without a servo's folder the list was empty and stayed so. A typed or scanned id gets its folder at once, so
  SELECT lists it and NEW ID does not repeat it; it was in no list before the servo's first run. BATCH waits until
  the card has answered NEW ID ([Servos and ports](docs/Planes.md#servos-and-ports)).
- Log viewer: the rest of a deleted plane is no plane any more, and a plane whose RENAME a power loss cut short
  shows once, by its new name, as on the panel.
- FILES and the panel's Wi-Fi page refuse DELETE, RENAME and MOVE of a plane's folder, and of the files in it, that a
  power loss in a RENAME left under two names: what goes under one is gone under the other. The refusal says what to
  do ([The files](docs/Planes.md#the-files)).
- The panel's Wi-Fi page: where a file changed on the card since the text editor read it, the button that keeps the
  text reads CANCEL, as on the panel. It read STAY.
- PLANE writes the ports of one connector of the carrier in one word, `J1-1/2/3/4`. Four names pushed every value
  of CENTER ALL's card into the smallest face, in German.
- PLANE: the dots of the small drawing beside the results are as small as it takes to stand apart. The three at the
  tail overlapped.
- SERVO NODE: PORT OFF, and the hold that switches the port on, stand in the footer of a channel's view. They stood
  where the rows S8 and S9 of CHANNELS are, so the second tap of a double tap on such a row could switch the port off.
  PORT OFF acts on its press with the source list open too; that press only closed the list.
- PLANE: the lists of PORT and SELECT stand over the half of the drawing the chosen position is not in, so its dot
  stays in sight. They covered the middle of the drawing, or all of it. SELECT turns pages of 6 rows.
- LOGS: the chips of a comparison and the heads of TABLE show what tells the files apart: DUT NAME with RUN NOTE, the
  note, the servo's id, or the file's name. Runs of one servo all read `SERVO`.
- Docs, web help, flasher and configurator: the cell of the 1.69 node, type 702030 (380mAh), stays in the node and
  charges over the USB-C socket. The configurator lists this cell for the node in both roles. The charger section states
  the currents by source: 324mA measured at the USB input with the cell at 4.062V, about 0.26A into the cell calculated
  from that, 350mA at most estimated from three boards. The schematic states 2A; the board's inductor is too small for
  that ([The charger](docs/Nodes-ws169.md#the-charger)). The node's SETUP > BATTERY page and its BATTERY EMPTY popup
  name no charger limit: the page shows the cell in mV with the line CHARGE OVER USB-C under it, and the popup ends on
  the same line.
- Angle node, German: the hinge hint reads `SCHARNIER WAAGERECHT LEGEN`, an instruction as in English; the old text
  read as a statement.
- Log viewer: a folder opened after another one stays on the page when the older one's `plane.ren` is read late.
- Developers: `link_pages.h` is one header per page of the link, `link_pages_*.h`, with `link_page_ids.h` for the page
  numbers and `link_version.h` for the protocol's version. A new register rebuilds the users of its page. No value and no
  name changed. `tools/check_link_pages.py --check` holds the includes; on a branch that includes `link_pages.h`,
  `--write` replaces them ([The headers of the pages](docs/Link.md#the-headers-of-the-pages)).
- Developers: `@file` stands without the file's name in every C file, each `@return` names a value or its range, and each
  `@param` with a unit names it. `tools/doc_check.py` fails on another form (`tools/doc_forms.py`). The codes of the
  printer file reader are an enum, `pp_ret_t`, in place of numbers.

## 0.24.1-rc7 - 2026-12-25

0.24.1-rc7 is a release candidate of 0.24.1, a testing release: GitHub
publishes it as a pre-release and does not mark it as latest, and
RELEASES: STABLE never offers it. It runs on the ESP32-P4 panel; an
ESP32-S3 panel stays on the 0.22 line. Every image reports 0.24.1, as
0.24.1-rc6 does.

Update together, in this order:

- The panel, then every IOmcu with the image the panel offers. The link
  protocol goes from 4.50 to 4.60.
- The Dial, then the power, balance, display and 1.85 nodes, from UPDATES.
- The servo node and its board 3 or 4 IOmcu, over USB or with the
  [web flasher](flasher/README.md): the servo node takes no update from a
  panel. The fix for a motor on a servo node is in the panel and in the
  servo node; run no motor with a propeller there until both are updated.
- The C6 radio's image is that of 0.24.1-rc4, `rcbench-c6-2.13.0.bin`:
  `firmware/c6` is unchanged since that release.

The panel image with its IOmcu images is 5,696,960 bytes, 2,429,504
bytes (29.9%) under its slot of 8,126,464 (release build, measured on
this tree). The assets are those of
0.24.1-rc6 under the new version, with two changes: the 1.69 node's
`rcbench-node-ws169-0.24.1-rc7.bin` and its merged image are new, and the
C6-1.47 node, which is discontinued, has none.

A bench on 0.24.0-rc1 to 0.24.1-rc6 set to RELEASES: TESTING is offered
0.24.1-rc7. A bench on 0.23.18 or older is not: load it once by hand,
`rcbench-panel-p4-v0.24.1-rc7.bin` and its `.sig` on the Wi-Fi page, or
the web flasher over USB.

- Safety: with the PD mini feeding the programming port, the output could stay on after a LEAVE of a
  classic Hitec servo and after SERVO was left. LEAVE switches the output off and on again, and SERVO
  forgot in that gap that the output was its own; no screen switched it off then. The output stays
  SERVO's now and goes off as SERVO is left, also when SERVO is left while the LEAVE still runs. In
  v0.24.1-rc6 and older: after LEAVE of a classic Hitec servo look at SUPPLY and press `OUTPUT OFF`.
- Safety: SUPPLY > SETTINGS: `RESET PD MINI` takes no press while a programming port holds the supply,
  the output is on or the bench is ARMED, and its line says which. In the power cycle of a CONNECT or
  LEAVE it could restart the module under the session. The IOmcu refuses the restart then too, from
  the console as well.
- Safety: an OFF a screen asks while a programmer has the output off for a moment, in the power cycle
  of its CONNECT or LEAVE, reaches the IOmcu, which then refuses to switch the output on again. It
  was dropped, as the panel read the output as off, and the output came on again, for up to 1.3s in
  the LEAVE of a KST servo.
- Safety: `OUTPUT OFF`, `PROG 5V OFF` and a servo node's `OFF` during a CONNECT of the KST, HITEC,
  ESC WIRE or YGE programmer last. A KST CONNECT switches the output off for 1s first, and after an
  OFF in that second it went on and switched the output on again; an OFF in the first moment after
  the tap could be passed by the start of a KST or HITEC servo. The CONNECT ends, the page says
  why, and the supply comes on only after a new CONNECT. An OFF pressed on the servo node itself
  (`PORT OFF`, `RAIL OFF`) during a CONNECT from the panel does not last yet; a STOP on the node does.
- PLANE: a batch ends on SUMMARY, left against right with the differences: throws, ends, or travel time
  and currents. A row opens both servos in full, with REPEAT and the run's file
  ([The end](docs/Planes.md#the-end)). A throw off by more than the group's TOLERANCE is red.
- PLANE: SUPPLY names the voltages before each 2s hold, 5.0V or those of an AUTOMATIC TEST in their order,
  on the bench and on a servo node. It is amber above 6.0V, with the ports of every servo plugged in, and
  while the supply is on at another voltage. A servo plugged in whose own `supply_v` is lower than a voltage of
  the test over 5.0V keeps GO back, and the hold ends when the voltages change. RAIL ON on a servo node named
  0.00V for a test without a `supply_v` ([Servo by servo](docs/Planes.md#servo-by-servo)).
- Log viewer: OPEN FOLDER, or `plane.csv` and `batch_NNN.csv` picked together, shows a plane's batch as
  SUMMARY does: left against right with the difference, a throw out of its TOLERANCE in red, what each
  angle is about, the reason of a run without a pass, the values to restore, and each servo's run by a
  click. The browser reads the files and uploads nothing ([viewer/README.md](viewer/README.md#a-planes-batch)).
- [Planes](docs/Planes.md) opens with ten steps from the plane to servos that are set, in English and
  German; the panel help has the same steps, and `?` on PLANE's list names them.
- LOGS: the tab PLANES lists the planes and their batches. OPEN shows a batch's summary.
- `batch_NNN.csv` is format 2, with the plane it ran on, the travel time, the currents and the values to
  restore after a failed run. The panel reads format 1 as well.
- LIMIT RUN and RUDDER AUTO: after failed runs in a row RESTORE gives the values from before the first.
  It wrote back what the first one had left. The panel keeps the records of the last 8 failed runs over
  a restart. A servo with a label or a serial number gets its own while it holds what that run left;
  in any other case RESTORE on the KST and the HITEC page lists the records and a person picks one
  ([The values before a failed run](docs/Servo.md#the-values-before-a-failed-run)).
- HITEC page: RESTORE brings the values from before a failed run back. The card named a file to load.
- Safety: a start on a servo node port and CENTER's row also end at a lost link or a fault that is over
  before the panel's next frame. The panel compared the state of two frames and went on.
- Safety: START on SERVO NODE > TEST ends when the panel's link to its IOmcu is lost or a fault shows on
  the band before the node's rail and ports are on. They came on after it. The reason names
  the link or the fault.
- PLANE: a batch of LIMIT RUN, SEARCH ONLY, marks a servo that binds within 30us of PULSE CENTER with
  reason 321 and what to check. The row showed the center as its end, with no word that the current
  rises beside it.
- Safety: a start on a servo node port ends when the panel's link to its IOmcu is lost, a fault shows
  on the band, or the node, its stream or its IOmcu goes, from the 2s hold to the first pulse, in
  the frame that shows it. The node's rail and port could come on after it, and CENTER's row could go on to the
  next servo. It holds for CENTER, GO, and LIMIT RUN, RUDDER AUTO and TEST on NODE S1 to S9. The
  reason names the link or the fault ([Planes](docs/Planes.md)).
- Docs, web help, flasher and configurator: the 1.69 node's charge current is stated by its source:
  one board measured at USB, three boards estimated at 350mA at most into the cell, 2A by the
  schematic. A cell under 2000mAh stays off USB until the current of its board is measured.
- `./rc check --changed` runs the CI jobs a change concerns, the web pages' browser tests and the
  firmware images included, and names what it did not run and why. `./rc setup`, `size`,
  `release` and `help` are new; `rc` needs Python 3.11 or newer. The IOmcu images' logic analyser
  builds get their stack check from `rc build` too.
- Safety: a CONNECT of the KST, HITEC, ESC WIRE or YGE programmer, on the bench or on a servo node's
  port, could switch the servo's or the ESC's supply on right after an error had switched it off,
  when the error came shortly after the tap or the hold. Such a CONNECT is refused now, and the page
  asks to try again.
- SERVO NODE: READ ALL 9 ends at an error with `READ ALL 9 CUT BY A STOP: ALL NODE PORTS OFF`. It went
  on over the remaining ports, each read as failed.
- ESC STICK: a run whose ARM or supply ON is refused ends at once and no longer after 3000ms.
- RECEIVER: a PASS-THROUGH ON that waits for the receiver's line ends at an error.
- Safety: an ARM held shortly before an error could switch the bench to ARMED right after the error
  had switched the outputs off. An ARM, a throttle or a servo command asked before an error or a stop
  is refused now, also when the error or the stop comes in the moment the ARM is taken; hold ARM
  again.
- Safety: an ESC STICK run could switch the supply on for a moment right after an error had
  switched it off. Every ON and ARM a run asks after its start is refused now once an error came
  since the hold that started it.
- SERVO: LIMIT RUN and RUDDER AUTO that read the maker from the servo find a HITEC D servo whose
  label names no maker. The KST programmer without an answer counted as an error, which switched the
  supply off or refused the run's ARM. With no servo at any maker the run ends with every output off
  and `SERVO_RUN_C_NO_SERVO`.
- Configurator and web flasher in German: a step that names a control of the panel uses the word
  the panel shows, `LEISTUNGSMODUL`, `Modul suchen` or `BINDEN`, and no longer its English one. The words
  come from the text table of the release the page describes ([The web pages](docs/Language.md#the-web-pages)).
- Safety: a MOTOR & ESC run on a servo node could stand ARMED on the screen while no throttle went to
  the node and nothing was watched, when the node's outputs were not read for a moment between the
  ARM and ARMED; a slider raised meanwhile reached the motor in one step as soon as they were read
  again. The run keeps its outputs from the ARM on now, is watched from there, and ends with every
  output off when the node does not follow. Its throttle starts at 0: a slider counts only after the
  node's first reading came and it stood at 0% since, and the node takes the first throttle after an ARM only when it is 0. Panel and servo
  node each hold this alone; update both.
- Safety: an ARM of MOTOR & ESC or ESC STICK goes to the board whose motor outputs TARGET showed as it
  was pressed, or nowhere. With motor outputs on the bench and on a servo node, and the node's
  readings gone stale during the hold, the ARM went to the bench's motor. It is refused now and the band says to hold ARM
  again.
- Safety: a hold on the wireless Dial that disarms MOTOR & ESC or SERVO could be lost, and the motor
  or the servo ran on. It happened when a packet of the panel reached the Dial in the same moment: the
  Dial took the link for lost for one message and dropped the hold. On older versions, hold the Dial
  again or use STOP on the panel.
- Dial: the link stays at its fast setting while the knob turns. A turn during a redraw could ask for
  the slow one, which delays the panel's figures on the Dial by up to 195ms.
- Wi-Fi: the session no longer closes as idle, or as joined without an address, when a request ends or
  the network answers in the moment the panel checks its times.
- MOTOR & ESC on a servo node, STOP's 2s hold and a servo node's channel command no longer take a
  reading, a touch or a command for 49.7 days old when it comes in the moment its age is read.
- Developers: `tools/check_stamps.py --check` fails on an age taken from another task's stamp in one
  expression, and `mstime_since()` gives the time since a stamp, 0 for one that lies ahead.
- Developers: `tools/gen_panel_words.py` writes these words and lists those the next release changes;
  `tools/check_web_texts.py` fails on a web text in one language only.
- Developers: `shared/bench/supply_own.c` holds who switched the supply on, the OFF still owed after
  a screen is left, and which programming port holds the supply, under the host suite
  `test_supply_own`. The SUPPLY screen draws it and hands the other screens' words on.
- Developers: `tools/gen_plane_tables.py` writes what the log viewer knows of a plane from the C sources,
  and the host program `plane_web` holds its reading of 51 batches to the panel's.
- IOmcu: a CONNECT of the KST or the HITEC programmer is refused while the IOmcu's firmware is
  updated, as one of ESC WIRE and YGE is. The panel refuses it before; the console's page commands
  reached the IOmcu, and the update then could not finish.
- Screenshot: one asked while the ESC WIRE or the YGE programmer reads or writes its file waits for
  the file, as it does for the KST and the HITEC programmer.
- Developers: the programmer families stand in one list a side, `WIRE_FAMILIES()` for the IOmcu
  (`shared/outputs/wire_set.h`) and `PROG_FAMILIES()` for the panel (`shared/ui/prog_hold.h`). Every
  question what a programmer holds runs over it, and a family without one of its hooks does not build;
  `test_wire_set` holds the rules to the families named by hand over 294,912 states of the four ports.
- Developers: `cmd_judge()` in `shared/safety/cmd_judge.c` decides whether a queued ARM, throttle,
  servo command or CLEAR still counts, and in which order an ARM is refused, under `test_cmd_judge`.
- Developers: `shared/fwupdate/fw_cu.c` holds the sequence of the IOmcu's update from the panel: the
  check, the offer, the START, the switch to the logic analyser image and every end, under
  `test_fw_cu`.
- Developers: `cmdq_offer_acts()` and `cmdq_drop_acts()` in `shared/safety/cmd_queue.c` decide which
  flags a command raises before it is queued and what one a full queue dropped still owes, under
  `test_cmd_queue`.
- Developers: `cmd_on_judge()` in `shared/safety/cmd_judge.c` decides whether a queued ON of the
  PD mini or of PROG 5V still counts, one rule for both, under the host suite `test_cmd_judge`.
- German: the servo node's boot splash names its role `SERVOMODUL`.
- Developers: the words on the nodes' own screens are the entries of one table,
  `shared/text/include/node_text.def`. `tools/texts.py` finds, shows and checks them, and marks a
  text without German `EN only`; `tools/check_literals.py` fails on a pair of English and German
  outside the text tables ([The tables](docs/Language.md#the-tables)).
- Developers: `tools/release.py bump X.Y.Z[-rcN]` moves the version of the tree with its docs and
  screenshots, and `tools/release.py pages X.Y.Z[-rcN]` moves the web pages to a published release;
  each lists what is left for a person. `--check` holds the version texts in CI
  ([Cutting a release](docs/Building.md#cutting-a-release)). The configurator's data check warns
  about a release tag newer than its data and no longer fails on it.
- Developers: a module's `CMakeLists.txt` names the modules it includes and no other;
  `tools/check_cmake_edges.py --check` holds it in CI.
- Developers: `tools/check_layers.py --check` holds the includes between the modules to the levels of
  `tools/layers.txt` in CI, and `docs/Building.md` shows them. A new C file is one entry in its module's
  `CMakeLists.txt`: the coverage, the renderers and the source checks read the list from there
  (`tools/module_sources.py`). `tools/stack_check.py` and `tools/check_literals.py` read the
  subfolders of `shared/ui`; the stack check left out PLANE's screen table.
- A screen the panel opens by itself waits until no finger is on the panel. The IOmcu's offer,
  the release reminder, an update run, the restore offer and IOMCU under the logic analyser
  image changed the screen under a finger: the 2s hold on STOP that resets it was lost, and so
  was a tap. Questions and offers wait for the reset of a latched STOP as well, and take no
  press for their first 700ms. A contact older than 10s holds nothing back. The bus-fault
  screen, the end of a KST or HITEC session and the way back from the IOmcu's update do not
  wait ([Screens the panel opens by itself](docs/Screens.md#screens-the-panel-opens-by-itself)).
- The 2s hold on STOP that resets it goes on over a change between two screens with the band. It
  ended with the change.
- Safety: ARM is refused while the IOmcu's update runs (`Cannot switch to ARMED: the IOmcu update
  is running.`), as under the C6 radio's and a wireless device's. Wi-Fi does not start under the
  IOmcu's update, and WI-FI names the reason.
- The offer of the generic image does not take the place of the open question about the rbmod
  carrier when the bench gets busy for a moment.
- `IOmcu runs the logic analyser image.` and `IOmcu runs its normal image again.` show in green.
- German: the servo node's ARM card, its ACCEPT card, SETUP > WIRELESS and the docs write the
  states SAFE and ARMED and no longer scharf: `ALLE AUSGÄNGE ARMED`, `SCHALTET NICHTS AUF ARMED`,
  ARM Modul, SAFE Modul. A latched STOP is `STOP GESETZT` and is reset with `STOP LÖSEN` everywhere;
  it had five German names. Every refusal while a STOP is latched reads `STOP is latched: hold STOP
  2s to reset it.` SERVO NODE is German in German: VERSORGUNG, GRAFIK, QUELLE, VERPASST, ZUSTAND,
  SPANN., AUS; so are the switches of the YGE programmer and the round node's boot face.
  `tools/check_texts.py --check` and `tools/check_literals.py --check` hold it in CI.
- SERVO > PLANE > BATCH runs RUDDER AUTO, LIMIT RUN or AUTOMATIC TEST over every servo of a
  saved plane on PROG PORT 1 to 4, one after the other: one 2s hold brings all servos to
  PULSE CENTER, one 2s hold starts each run. The first run of a surface asks which way it
  moved. Every run finds the hinge line by its first move and reads the true angle about it, with
  the angle node up to 27° off the line and a hinge up to 60° from level; NODE AXIS of SETUP
  stays as it is. A run ends before a write when the node sits on another surface or turned
  round, when no edge of it is parallel to the hinge (908), when the surface is too steep (907),
  and when it turned too little to know the line (901)
  ([Where the node sits](docs/Planes.md#where-the-node-sits)). Positions
  without a port are plugged in on the way, rudders come last with the plane on its side.
  Results and reasons are on the card after every servo, and after a failed write the changed
  values and how they come back
  (`Planes/<plane>/batch_NNN.csv`), and CONTINUE BATCH goes on after a power loss
  ([Planes](docs/Planes.md#a-batch)). The batch has its own pulses, STANDARD, NARROW 760 or
  WIDE, whatever SERVO is set to. A plane on an RSN9 runs its batch there on S1 to S9:
  the hold at the panel sets the port, the voltage, the rail and ARM, and every end gives
  back what the port had before, after a panel restart too.
- LIMIT RUN with SEARCH+PROG and RUDDER AUTO on NODE S1 to S9 finish over a slow Bluetooth
  link. They ended with `programming port session failed`, reason 200, every output off and no
  end point written, when an exchange with the node took about 100ms or longer. The programmer's
  session began before the node read SAFE, or was refused because the node's settings were read
  more than 2500ms before. 0.24.1-rc1 to 0.24.1-rc6 are affected.
- SUPPLY's OUTPUT ON and PROG 5V ON and RECEIVER's servo supply and PROG 5V ON switch on after a
  restart of the panel with their own 2s hold. In the IOmcu's failsafe (FAULT 01) the hold ends
  with a CLEAR, and the ON follows once STATUS reads clear within 500ms. This needs the bench
  SAFE, FAULT 01 as the only fault, no STOP latched, no programming port held and the link up;
  otherwise the ON is not sent and the reason shows ([Arm latch](docs/Safety.md#arm-latch)).
- Safety: a PASS-THROUGH ON tapped in the IOmcu's failsafe ends when the failsafe is cleared, and
  RECEIVER says `NOT TAKEN: TAP AGAIN`. It waited up to 3s for the receiver's line, and SERVO's
  FAILSAFE CLEAR let it take the outputs with nobody asking.
- Safety: a KST port's REBOOT that lost the heartbeat or the link while the supply was off does
  not switch the supply on again, also when both are back before the 1000ms off time ends.
- KST and HITEC: `its failsafe is latched` names STOP held 2s as the way out, and with FAULT 10
  the line names the stop button and the heartbeat wire. On a servo node port it names ARM on
  LIVE, the one CLEAR the node writes. The box of FAULT 01 names STOP too.
- The panel asks `IS THE MODULE ON THE RBMOD CARRIER?` at the first link to an IOmcu on the
  generic image. YES opens UPDATES with the carrier's image, which only the 2s hold there
  installs; YES stays until the carrier's image runs, NO is stored, and SETUP > IOMCU asks again. The panel offered the carrier's image
  only with 0x40 fitted and the PD mini on GPIO 7 / 6 in the settings, and the default settings
  name neither ([The question](docs/Carrier.md#the-question)).
- The screenshot's popup and Dim after wait while anything on the servo node is live: ARMED, a
  card waiting, its rail or a port on, a run or a programmer. They read this bench's outputs only.
- An ON of a supply that the IOmcu refuses in its failsafe (FAULT 01, after every restart of the
  panel) names a way out that SUPPLY and RECEIVER have: press STOP, then hold it 2s. It named
  ARM. With FAULT 10, which STOP does not clear, it names the stop button and the heartbeat
  wire. PROG 5V ON tells the two apart as well; it said `the IOmcu has no heartbeat` for both
  ([Problems and solutions](docs/Problems.md)).
- Safety: an OFF of the servo node's rail, a port or a channel's source that the node has not
  taken 1000ms after it was asked is an error of the panel: every output off, and the band
  names the output and asks to pull the node's supply (`SERVO NODE: ITS RAIL MAY STILL BE ON`).
  The panel repeated such an OFF without a word while the node answered with a passing status.
  It goes on until the node takes it or the link ends. Until then every ARM of the bench,
  ACCEPT, RAIL ON, the ports' ONs, TEST and the programming sessions on the node's ports are
  refused with the reason. The time of an OFF that waits its turn behind others begins anew
  with each OFF the node takes.
- Servo node: a KEEPALIVE goes between OFFs in a row. With 30ms a write or more the OFFs of
  ALL PORTS OFF held it back past 300ms, and the node latched PANEL LOST. A STOP or a SAFE
  the node takes among the OFFs lets the next KEEPALIVE go before the next OFF.
- TEST, LIMIT RUN and RUDDER AUTO on a servo node: a run whose ARM does not go to the node, or is
  refused, ends with `THE NODE'S ARM WAS NOT TAKEN`, code 153 of `servo_run.h`. It named a lost
  touch.
- Safety: an OFF of the servo node that fails holds the OFFs of the other outputs back no more:
  those not sent yet go first. A STOP or a SAFE that fails goes again after 20ms, and the OFFs
  go in between.
- The alert band shows in green, for 4s, that something asked for has worked: a plane saved,
  every position of a plane given its servo by SCAN, a MOTOR log renamed, a screenshot taken
  or saved, the IMU's accelerometer calibrated, a release's printer files written with none
  failed or refused. It was amber, the colour of a hint and of a refusal. The servo node bonded
  is green as well, and for 30s the end of an update of the IOmcu, the C6 radio or a wireless
  device that worked; these were red. A red alert and an amber notice go before green, and a
  newer one drops it ([The alert band](docs/Screens.md#the-alert-band)).
- The IMU's calibration reads CALIBRATED AND SAVED once its SAVE was written to the sensor. It
  read so as the SAVE was queued. A link lost or a write that failed before that reads
  `CALIBRATION NOT SAVED IN THE SENSOR: CALIBRATE AGAIN`.
- LIMIT RUN and RUDDER AUTO with a Hitec servo: a run stopped with its own STOP during a write
  gives the port back once the write is done. The session stayed on the port, and ARM was
  refused until LEAVE on the HITEC page.
- RX>PWM drives servo outputs from CRSF receivers (ExpressLRS, TBS Crossfire), link
  4.60: `RX_PASS` takes `ENABLE` 1 with the line on CRSF, bus 3, where it answered
  `BAD_VALUE`. The rules are those of the other buses: 3 good channels frames before a
  pulse, HOLD on a wrong CRC, no pulse from 250ms without a channels frame, off after
  STOP. A link report is no channels frame. With an IOmcu before 4.60 the panel asks
  nothing and names the reason (`IOMCU TOO OLD: CRSF NEEDS 4.60`).
- RECEIVER: with AUTO chosen, PASS-THROUGH asks for the bus AUTO has found, where it
  asked for S.BUS whatever was found. While none is found it is refused (`AUTO: NO BUS
  FOUND YET`). While it is on, AUTO keeps the bus.
- IOmcu, RX>PWM on every bus: a frame that arrives after the silence, in the pass of the
  main loop that would have ended the pulse for it, is the first of the 3 good frames. It
  carried the pulse on.
- IOmcu, CRSF: a frame counts from the time its own last byte arrived, and on a line
  without a byte for 5ms the bytes the decoder holds are looked through for whole frames
  and dropped. After a wrong length byte it could hold 2 whole frames over a silence and
  give them out with the first new bytes, on RECEIVER as new frames.
- The 1.69 node: the node image on the Waveshare ESP32-S3-Touch-LCD-1.69 V2.x (board byte 5,
  update kind 8), `rcbench-node-ws169-<version>.bin` for the update over Bluetooth LE and
  `rcbench-node-ws169-merged-<version>.bin` for USB. It starts in the angle role and runs the
  power role by its own SETUP. Its screens are those of the round node on 280 x 240 pixels with
  USB-C at the bottom. SETUP > BATTERY shows the cell in mV every 200ms. The board's charger is
  set to 2A: no cell under 2000mAh on the board while USB is connected. The panel's UPDATES, the
  web flasher and the configurator list the board ([The 1.69 node](docs/Nodes-ws169.md)).
- The German SETUP tile and page of the touch nodes read MODUL in place of NODE.
- UPDATES shows the result of a download for the 1.85 node on the POWER NODE step and for the
  K518 on the DIAL step. It stood on the C6 RADIO step.
- The nodes read their cell from the sum of the 16 samples, without rounding each step to the
  divider's 2mV or 3mV.
- The 1.85 node keeps a finger over up to 3 failed reads of its touch controller. One failed
  read gave a second tap, on the page the first one opened.
- The IOmcu's trace build (`SENSE_TRACE`, in no release) holds 2048 samples in its ring in place
  of 4096, 1.95s: the larger ring no longer fits beside the program in the RAM.
- LIMIT RUN and RUDDER AUTO: a run stopped while the servo programmer enters or reads ends
  that session. The programmer's power cycle switched the servo's 5V on again after a stop 1.1s
  to 1.5s into the run, and the port stayed in programming with ARM refused.
  A STOP inside a later KST/Chaservo session gives the port back once the STOP is reset;
  RESTORE is offered after CONNECT and READ ALL.
- The IOmcu brings its CAN controller up again when it did not answer at boot, with a try
  every 1000ms, and when it lost its set-up while running: the link comes back without a
  power cycle of the IOmcu. One wrong read of the controller restarts nothing. The outputs
  stay off until the next ARM ([The IOmcu's CAN controller](docs/Link.md#the-iomcus-can-controller)).
- The panel writes the reset reason of every start and its firmware version as one line to
  `BENCH/RCBENCH.LOG` at the first mounted card. After a panic, a watchdog reset or a drop of
  its supply voltage the alert band says so. An UNKNOWN reason carries the boot ROM's own,
  and the reason of a start whose radio failed survives the restart that follows
  ([A start in the fault log](docs/Screens.md#a-start-in-the-fault-log)).
- The IOmcu reads back every save of its outputs and set-ups and compares it. A wrong record
  is written again, 3 attempts in all; then the save has failed, FAULT 40 (`STORE_OFF`) shows
  with its alert, and the binding in use stays in force. It counted as saved, and a restart
  brought back the binding before it. SAVE on SETUP is offered while the failure stands and
  asks for the save again, and every failed save shows its alert
  ([A save that fails](docs/Link.md#a-save-that-fails)).
- The PD mini is not switched on while its wiring is missing from the IOmcu's flash, also
  when the store is off for this boot: a restarted IOmcu could not switch it off. Wiring that
  is in flash stays usable ([A save that fails](docs/Link.md#a-save-that-fails)).
- Safety: a servo node's Bluetooth keys are written to the panel's flash only on a bench that
  stands still. `Pair node`, `Forget bond` and UNBIND are refused with an alert while ARMED or
  a supply is on, and ARM, OUTPUT ON and PROG 5V ON are refused while a pairing runs. The
  write stalled STOP, OUTPUT OFF and the supply trips for its length.
- Safety: an ARM for a servo node's port and TEST's ARM are judged after the control task has
  drained the touch driver's queue, 5ms to 10ms later. A touch loss not found yet refuses them,
  as it refuses a local ARM.
- Safety: the settings save, the board drawing's keep and the updates wait while a programming
  port keeps the PD mini's output on after its OFF was asked. They read the output as off.
- `SAFE NODE` in SETUP goes past the Bluetooth task's command queue, so a full queue does not
  drop it, and an ARM posted before it is dropped.
- An ARM or an OUTPUTS binding that the panel's full command queue (16 entries) drops is
  answered: the screen returns to SAFE, and LAST WRITE reads NOT WRITTEN with the outputs read
  back from the IOmcu. The screen showed ARMING, or a binding the IOmcu did not hold. A dropped
  throttle, HOLD, or CENTER that ends a sweep switches the bench to SAFE when nothing newer
  replaces it.
- `tools/rc` builds, tests, checks and renders with one command (`rc build`, `rc test`,
  `rc check`, `rc render`, `rc list`), on Linux and in Git Bash on Windows. It reads the
  checks and the images from the workflows and names a missing tool with the way to get it.
- CI: on a pull request whose base is not `main`, the check `Doxygen comments` carries the
  suffix ` (base is not main)`, as `IOmcu` and `Panel` do.
- SERVO > PLANE (German MODELL): the set-up of a plane on the SD card, 6 types with their
  counts, the servo and the port of each position on a drawing, the angles per group, for the
  bench's PROG PORTs or a servo node's S1 to S9 ([Planes](docs/Planes.md)). An id is scanned,
  selected or typed; an id or a port in use elsewhere in the plane is refused by the position's
  name. No run starts from it. The SERVO hub's other tiles are 96px high instead of 130px.
- CI: clang-tidy runs in 3 parallel jobs and cppcheck in 4, each over a part of the files
  (`tools/ci_shards.py`); the node images, the IOmcu's boards and the panel's variants build
  in jobs of their own. A pull request builds the firmware images its changes can reach
  (`tools/ci_changes.py`); `main`, a tag and a manual run build all of them. A required check
  accepts a skipped image job only when that decision names it as not reached. `Tool tests`,
  `Web file manager browser test`, the rpbb and the touch injector build are behind the
  required checks. The artifact `iomcu-la` is part of `iomcu` and `iomcu-rbmod`.
- CI builds the panel in the configuration a release publishes, with the slot, stack and
  sdkconfig checks (artifact `panel-release`), and `release.yml` builds the panel and IOmcu
  images with the same workflows, `panel.yml` and `iomcu.yml`.
- The wiki is published at the end of a passed CI run on `main`; no job waits for CI there.
- [Problems and solutions](docs/Problems.md): 44 entries in English and German, in the order in
  which a builder meets them. Each names what the panel shows or what is seen on the bench, the
  cause and the steps to take.
- Home, the sidebar and the READMEs lead to Build, Use and Develop and link the web help.
  `check_docs.py` fails when Home does not link every page of its language.
- README, Manifest, Building, `STATUS.md`, `SECURITY.md`, the hardware pages and the help name
  the receiver buses, the balance node, the five node images, the C6 image and the board
  numbers as they are. The help's menu page says when RECEIVER and BALANCE lose SIMULATED.
- `hardware/mechanical/models/`: the Waveshare ESP32-S3-Touch-LCD-1.69 (`pcb/`), its case in
  two halves for a cell 702030, 47.1 x 39.1 x 19.8mm, with 2 clips for control surfaces 2 to
  5mm and 5 to 9mm thick, a plug for the lead's slot and a second back without the slot,
  `lcd169_case_back_closed`, its calibration plate `lcd169_cal_plate`,
  142.7 x 152.0 x 20.0mm (`casing/`), and the cell Eastcell 502030 (`parts/`). The rim runs on
  from the glass's curved edge and ends in a dust lip that touches the glass; the bottom's edge
  is rounded 5.0mm. The back with the slot is printed and fits. The front is
  printed and does not print reliably: it lifts from the bed, its lip breaks and gaps remain in
  the wall. The back without the slot and the plate are not printed in this shape. The clips are
  not printed. No force is measured.
  The inlay creator does not list the board. The README of the models states the charger of its
  schematic V2.1, 2A, and that a cell of 380mAh is not charged on the board.
- Angle node 1.85, clips: `lcd185_clip` has one flat jaw and one round nose with a felt pad,
  55.4 x 24.0 x 17.2mm, for control surfaces 5 to 9mm thick instead of 2 to 6mm;
  `lcd185_clip_2_5` takes 2 to 5mm. The range is engraved on the lead-in. The case is
  unchanged, and so are the side of the surface, the loop's axis and the opening's direction:
  the node's zero, sign and CALIBRATE steps stay valid. `lcd185_cal_plate` is 158.4 x 168.9 x
  20.0mm instead of 172.8 x 180.2 x 20.0mm, for a bed of 170 x 170mm and for either clip; a
  plate of the older size does not take the clips. Renders of the case and the plate are
  redrawn. The pages [The angle node on the panel](docs/Nodes-angle.md) and its German twin
  state the mounting steps with the felt pad and the M3 x 6 screw, the clamping forces
  (calculated) and the limits of the clips; the configurator lists both clips and the new plate
  size; the inlay element "Angle node, 1.85in" is 36.9mm high instead of 34.5mm.
- The C API reference has a main page (where to start, the three layers, rules,
  a table of the 77 modules), a page for each module folder (its purpose, its
  entry points, the modules it uses and the modules that use it, then its
  files) and a topic for each module, which the search finds first. The tables
  of struct fields show each field's text, and the pages fit a phone's width.
  `tools/check_api_modules.py --check` keeps the pages and the layers true to
  the `#include` lines.
- `tools/doc_check.py --check` counts the static helpers without `@param` or
  `@return`, the comment blocks without `@brief` and the enumerators without a
  text, and fails on a file with more than `tools/doc_gaps_baseline.txt` holds.
  `protocols/` and `firmware/iomcu/` have none left.
- `tools/check_comment_refs.py --check` fails CI on a comment that names a
  test, a call, a type, a macro, a variable or a file the tree does not have.
  The comments that named a gone name are corrected.
  `tools/check_comment_refs_allow.txt` lists the names of chips, schematics
  and SDKs, each with its reason.
- `firmware/iomcu/src/iomcu.h` and `shared/outputs/include/outputs.h` state
  which core and task touch each shared variable and who owns it.
- LIMIT RUN and RUDDER AUTO move the servo by a ramp, the larger half of PULSE
  MIN to MAX in 1.0s and at most 500us in 1.0s (350us on HELI TAIL 760, 100us on
  NARROW 760), on the
  bench's outputs and on a servo node's port, with every angle source: an angle
  node (74g) clipped to the surface is not thrown off by a step. The still
  time, the settle window and the waits count from the end of the ramp. A STOP
  and every error end the pulse where it stands, in the middle of a ramp too.
  A run with one write a side takes about 11s longer on the host model with
  the IMU's defaults (141s to 199s). The reports read `within 16000ms after the
  move` ([The ramp of a run's moves](docs/Servo.md#the-ramp-of-a-runs-moves)).
- LIMIT RUN: STOP RUN, every other abort and a FAIL switch to SAFE in the same
  step. The release that came first sent the servo from the end it stood at to
  PULSE CENTER at its own speed. FOUND, FREE and PASS return to PULSE CENTER by
  the ramp (`TO CENTER`), as RUDDER AUTO's PASS does. A STOP on that way
  switches every output off and keeps the result; a lost angle source ends
  nothing there.
- LIMIT RUN on a servo node's port sets the port's range symmetric about PULSE
  CENTER, so the pulse rests at PULSE CENTER as the node arms.
- RECEIVER has a third tab, MAPPING: every servo PWM output with the receiver channel it
  follows. A tap on one opens the list of CH 1 to CH 16, REVERSE and REMOVE, on every board.
  The list opened only from the OUTPUTS grid, so a bench with the RP2350-CAN board, whose
  OUTPUTS shows the board view, could not map an output.
- Safety: the band reads `SAFE PROG` in amber while an ESC wire session holds its pin, with
  the number of a PROG PORT, and while a session holds a port of the servo node. It read
  `SAFE` with ARM refused.
- The node board Waveshare ESP32-C6-Touch-LCD-1.47 (C6-1.47 node) is discontinued because of
  its battery circuit, in the angle role and the power role. The round node on the Waveshare
  ESP32-S3-Touch-LCD-1.85 replaces it in both. A release carries no `rcbench-node-c6147`
  image, and the web flasher, the configurator and the inlay creator do not list the board.
  A saved inlay design that holds the board shows a line naming the left-out element and
  keeps its stored text until the next change. A stored configurator selection with a token
  the page cannot read shows the same notice as a link does.
  A node in use keeps both roles on the panel with the firmware it has; as the power node its
  row of UPDATES reads NO FIRMWARE. The web flasher loads an older release that still holds the
  image and names the node as another device. Board byte 4 and update kind 7 stay reserved
  ([The discontinued C6-1.47 node](docs/Nodes.md#the-discontinued-c6-147-node)).
- Mechanical models: the STEP, STL and render files of the C6-1.47 node, its case, clip, light
  pipe, calibration plate and cell are in `hardware/mechanical/discontinued/`, out of the parts
  tables, the renders of the set and the inlay creator.
- Configurator safety notes state the rules of [Safety](docs/Safety.md): STOP latches until a
  2s hold on STOP resets it, and ARM then takes its own 2s hold; the IOmcu watchdog resets the
  chip 500ms after it hangs, with the PWM and PD mini output behavior until then; ARM drives
  the outputs of its screen. No hardware monostable backs the heartbeat on the bench boards.
- Node pages: the servo node takes THROTTLE over Bluetooth LE as SRV_THR from a central whose
  link took a hold on the node's ARM or ACCEPT card, while the node is ARMED with the throttle
  among its roles; it takes no firmware update over Bluetooth LE and does not update the
  Core2350B.
- Carrier: the names of the J1 and J2 positions in release 0.24.0 and before `v0.24.1-rc1`
  (link protocol 4.48) are listed beside the current names.
- MOTOR & ESC > BALANCE step 1 in German says that the person runs the motor.
- CI: the coverage table per file is in the job summary and the `coverage` artifact of each
  run and no longer in `STATUS.md`. The READMEs state the total in whole percent, and
  `tools/coverage.py --check` fails when that is more than 1 percentage point from the
  measurement, on a pull request as on `main`. The floors are unchanged. ctest runs in
  parallel, and `tools/frame_cost.py --check` holds every ceiling in one measurement.
- CI: the check `Web apps` reports on every pull request with the label `ci`. It passes when
  no web part is touched, and fails when a web job that is needed failed, was cancelled or
  was skipped.
- Servo node, safety: a STOP beats every ARM, run, ACCEPT, card hold and ON
  that reached the node before it. On a node that stood in STOPPED already,
  an ARM taken from the queue in the same pass as the STOP (1 to 2ms) was
  taken after it: a bonded central's ARM with APP MODE on started the switch
  to ARMED, any other one opened the card. A SETMV, SOURCE, TRIP or CMD
  written before the STOP does not go through the gate an ARM after it opens.
- Servo node, safety: a SAFE no longer waits in the queue of 16 operations,
  which dropped it when full while the node stayed ARMED. It is counted beside
  the queue as a STOP is and drops the ARMs and ONs that came before it
  ([The panel's link](docs/Nodes-servo.md#the-panels-link)).
- `hardware/carrier/` holds the design and production files of the rbmod carrier,
  rev 2 of 2026-11-20, under CC BY-NC-SA 4.0: schematic (KiCad 10 and PDF), board,
  design rules, Gerber and drill files, parts list, placement and pictures of both
  sides and of the 4 copper layers.
- [Build the carrier](docs/BuildCarrier.md): parts, soldering order, module
  orientation from both sides, wires, meter readings, first image, first power
  and an error table. Carrier corrects the INA3221's VPU: the pad has no net on
  the carrier.
- Receivers read on a beta bench on 2026-12-22 with an image of main ee4484c49: a Graupner
  GR-16 set to SUMD with 10 channels, 10 channels with the transmitter's values, RATE 100Hz,
  BAD CRC 0, which confirms the CRC start value 0 of `protocols/sumd`; RX>PWM on SUMD,
  FAILSAFE and the pulse ending with the transmitter off, the servo following again without a
  new ARM; the servo supply switch on RECEIVER with PROG 5V and the PD mini at 5V; S.BUS
  from the GR-16 and a RadioLink R8XM with DROPPED 0
  ([Receivers on the bench](docs/Receivers.md#receivers-on-the-bench)).
- RECEIVER switches the servo supply: a box under the lanes, on both tabs, switches the PD
  mini's output on with a 2s hold at SUPPLY's set points, which it names (`6.00V ON`, `SET
  6.00V  LIMIT 2.00A`), shows the measured volts, amps and watts while it is on, and
  switches it off on the press. On the rbmod carrier it stands beside PROG 5V and
  feeds J2; on board 1 it feeds the servos and the receiver. Leaving RECEIVER switches off
  what RECEIVER switched on. An output SUPPLY or SERVO switched on went off as that
  screen was left, so the pass-through could not drive a servo on the bench's own rails.
- RECEIVER says with PASS-THROUGH on, an output mapped and the servo supply off that
  the servos need it or a BEC (`J2: SWITCH ON OR USE A BEC`).
- RECEIVER: PROG 5V OFF acts on the press of any finger, also with a list open or another
  control held.
- Link 4.59: the IOmcu decodes SUMD and CRSF itself when OPEN or REFORMAT sets
  bit 8 of `BUS`, and serves the newest frame, its bytes and the decoder's
  counters on two pages, `RX_FRAME` (0x4E) and `RX_FRAW` (0x4F). A read of
  `RX_FRAME` from register 0 latches one frame for both. No record is stored for
  `RX_DATA` in this mode, so the rate of the bus does not load the link; a line
  opened without the bit behaves as with 4.58. The IOmcu of boards 1 and 2
  reports capability bit 13; the `SENSE_TRACE` image does not carry the pages.
  Outputs are not driven from CRSF.
- RECEIVER reads SUMD and CRSF from these pages: the newest frame at most every
  15ms and its bytes every 100ms, in place of every byte of the line. CRSF at
  250Hz, 500Hz and 1000Hz and SUMD with 32 channels are counted without a loss,
  where RATE read low and DROPPED grew; the reads take under 12% of the CAN bus
  at a pass of 18ms or longer. With an IOmcu before 4.59 or its `SENSE_TRACE`
  image the bytes come through `RX_DATA` as with 4.58.
- IOmcu, bus receivers: a pass of the main loop decodes at most 64 bytes of the
  line, in place of 256, for `RX_PASS` and the frames mode; the CRC of SUMD and of
  CRSF comes from a table. A stream made of false frame starts took up to 2.9ms a
  pass on CRSF. The silence of a line is judged by the arrival of its bytes: a
  stall of the main loop does not make a live line `SILENT`. On a dead line
  `RX_PASS` ends the pulse 100ms after the last good frame plus the time to read
  what waits, 200ms plus one pass at the latest. A frame read 100ms or more after
  it ended does not count toward the 3 that start the outputs.
- RECEIVER, RATE: it is computed from the frame count and the time the panel
  read it, and is within 2Hz at 1000Hz for a screen pass of up to 250ms. A pass
  of over 64ms at 1000Hz made it read low.
- RECEIVER: with an IOmcu before link 4.59 that drops records of SUMD or CRSF the
  line under LIVE reads `Frames are skipped. Update the IOmcu.` until 3000ms
  after the last one.
- A file's name that does not fit keeps its number (`ui_name_cut()`). A name
  that opens with a prefix of the logger and a number of three digits keeps
  both, `MOTOR042..CSV`; any other name shows its start, `..` and its end, from the
  name's last number on where that fits: the chips of LOGS'
  COMPARE read `lim..000.csv`, `lim..001.csv` and `lim..002.csv` for a servo's
  limit runs. The COMPARE panel and its list, TABLE's head row, the file
  lists of LOGS and FILES and the KST programmer's lines shorten names the
  same way. The browser log viewer's chips cut such a name in the same
  places.
- LIMIT RUN's result card names the servo node port the run used
  (`NODE S1 GPIO 20`), also with another PORT chosen since; it named the
  bench's own port. With a node port chosen, SERVO's line on the frame rate
  names that port and its rate.
- SERVO's READY rows show a tag of at most 20 cells for every reason on a
  servo node port, of its programmer, its drive, its rail and SERVO NODE's
  TEST, and of the receiver's pass-through: `NODE NOT SAFE`, `NEEDS 5.00V`.
  They were cut after a word: `MODUL S1: DAS`. The PORT row with the pulse
  off reads `PROG PORT 1 PWM OFF` in place of `PORT 1 GPIO 13 PWM`.
  On a node port the PORT row names the port also with the panel's own pins
  not read, and the node rail's row has the live dot only with the rail on;
  in German it is named `MODULSCH.`, apart from the row SCHIENE.
- LIMIT RUN, RUDDER AUTO and TEST read `WRITING REPORT` while the run's file
  goes to the card, in place of `WRITING`, which stood under a search that
  writes nothing to the servo.
- Docs and web help: NODE AXIS is set on the panel for the runs and on the
  angle node for its own screen; neither sets the other
  ([The two axis settings](docs/Nodes-angle.md#the-two-axis-settings)).
- Leaving SERVO switches off the rbmod carrier's PROG 5V and the PD mini's
  output after a programmer's power cycle too: LIMIT RUN and RUDDER AUTO with
  a KST/Chaservo or Hitec session, a session's CONNECT and LEAVE. An OFF read
  while a port holds the supply no longer ends SERVO's ownership of it, and
  a CONNECT that switches PROG 5V on makes it SERVO's. Left while an open
  session holds the port, the OFF goes with the port's release; left in the
  off time of a cycle, it goes at once and the cycle's ON is refused; a
  CONNECT on its way, its read included, is aborted, its port let go and its
  supply switched off. On a servo node's port a KST read runs to its end
  before the port is let go. PROG 5V switched on from SUPPLY and left under a
  port's hold goes off with the release as well. A STOP pressed and reset within a KST CONNECT's off time ends the
  CONNECT: the 5V does not come on again (`test_prog5v_leave`,
  `test_prog5v_leave_hitec`).
- KST's line for a supply cycle that was stopped names PROG 5V on the
  carrier and the rail on a servo node's port; it named the PD mini on each.
- LIVE, SWEEP, RUDDER and SERVO NODE's TEST on a node port end as an error
  when the node took no command for 450ms while ARMED (`SRV_CMD_GAP_MS`), or
  for 4000ms with every servo at its center (`SRV_CMD_REST_MS`), and when the
  bond is lost under commands: STOP latches, node and bench SAFE, every output
  off, with a line of its own on the band and in TEST's report. `Forget bond`
  and `Pair node` take no hold while the node is not SAFE. Two node errors at
  once no longer leave the second one's name for a later error. On a Bluetooth link of 150ms or more a
  write every write is a KEEPALIVE: the node stays ARMED, its IOmcu lets the
  channel go to its rest 500ms after the last command, and the servo jumped
  back with the next one, with nothing on the panel. The node needs no new
  image.
- IOmcu, bus receivers: one decoder takes the bytes of the receiver line
  (`shared/outputs/rx_frames.c`), each byte once, and hands its frames and its
  drops to up to two takers. The pass-through (`RX_PASS`) is the one taker. The
  decoder starts fresh when `RX_CTL` opens, reformats or closes the line. No
  register changes, the link protocol stays 4.58, and the pulses of the
  pass-through start, follow and end in the same pass. `test_rx_frames` runs
  the pass-through alone and beside a second taker over 16,000 SUMD frames.
- RECEIVER, RAW DATA: the list of the outputs the receiver feeds shows the
  pulse the IOmcu drives on each: the receiver's value clamped to 1000us to
  2000us, reversed and scaled over the output's pulse endpoints, computed from
  the panel's own decoded frame of the line with the IOmcu's code
  (`rx_pass_command()`, `out_pulse_of()`). It asked for registers 26 to 41 of
  `RX_PASS`, a window past the 32 registers the link carries, and showed `--`
  on every row. Where no pulse is driven the row shows the state (OFF, WAIT,
  HOLD, FAILSAFE, SILENT), SAFE while the bench is SAFE, or `--`. `RX_PASS`
  ends at register 25 (`LINK_RP_COUNT` 26); the link protocol stays 4.58. While
  the list is shown and the pass-through is on, the panel reads the endpoints
  from `CHAN_CFG` and `CHAN_CFG_HI` every 500ms. `test_rx_pass_shown` compares
  the list with the output bank for S.BUS in each scale, SUMD and PPM.
- LIMIT RUN and RUDDER AUTO start on servo node ports S1 to S9. The run's
  pulses come from the programming port of the node's IOmcu that also runs
  its KST or Hitec D sessions, so the pin has one owner throughout; before,
  the run asked a SERVO PWM slot and a programming port on one pin, which the
  IOmcu refuses. The node OUTPUTS view has an entry `PROG PORT` that gives an
  output's pin to one of the 4 programming ports or frees it, names what holds
  a pin, and refuses an output whose SOURCE is not BENCH with the reason. The
  run sets the port's range itself; the CHAN_CFG range check on PORT is gone.
  A tap on LIMIT RUN's or RUDDER AUTO's PORT row sets SOURCE BENCH where that
  is the reason. A run's pulses go at 50Hz. The node and its IOmcu need no new
  image.
- Receiver line: a pass of the panel's control task reads every `RX_DATA`
  block that waits, up to 4 (`RX_LINK_DRAIN_MAX`), each with its
  acknowledgement, and ends at a read that finds no new block, at an exchange
  without an answer or with a refusal, and at a stop or disarm applied during
  it. Status reads and commands stay at 4 exchanges a pass
  (`RX_LINK_CTL_MAX`); a pass makes at most 10 (`RX_LINK_PASS_MAX`). The IOmcu
  keeps the block being filled open while sealed blocks wait and seals it at
  an acknowledgement or when the next record does not fit, so two S.BUS frames
  share a block; its queue holds 16 blocks (`RXU_BLOCK_RING`), 768 bytes more
  RAM. On the beta bench one block a pass dropped 0.45% to 0.52% of a GR-16's
  S.BUS frames at 100Hz and 11.4% of an R8XM's at 125Hz. The host suite now
  carries S.BUS at 7ms, 8ms and 10ms, SUMD 16 channels at 10ms and PPM 16
  channels at 18ms whole for 10s with the panel's pass at 18ms and at 25ms
  (`test_rx_link_rate`). SUMD 32 channels at 10ms and CRSF above 150Hz are
  not carried whole ([Rates](docs/LinkRx.md#rates)). The link protocol is
  unchanged.
- `protocols/ppmin`: decoder core for a PPM (pulse-position modulation) sum
  signal, 4 to 16 channels, fed one edge at a time (1us), both polarities,
  with a glitch filter of 20us, slot ranges of 700us to 2300us and a sync slot
  of 2700us or more, a channel-count lock over 2 frames and a counter per
  rule. Written from Wikipedia's article "Pulse-position modulation" and the
  EdgeTX manual; no pin driver, link or screen uses it yet.
- `protocols/rxuart`: an edge bus for a PPM sum signal, `RXU_BUS_PPM` (7). The
  5-word PIO program `rxu_ppm` pushes the level of the pin at each change
  (divider 1, 40ns to 53ns from the edge to the ring in the host model);
  `rxu_edge_take()` turns each edge into 2 bytes, the interval in us (15 bits)
  and the level, the form `ppmin_edge()` takes. Idle pull up, burst gap
  2400us, 5.0V at most at the pin. No screen offers it yet.
- Link 4.57: `RX_CTL` takes bus 7, the PPM (pulse-position modulation) sum
  signal, in OPEN and REFORMAT (`LINK_MINOR_RX_PPM`, `LINK_RX_BUS_PPM`). The
  line carries the pin's edges as 2 bytes each; every record holds whole
  edges, an even length from 2 to 56 bytes, and the pump asks the line for 32
  bytes at a time. `PARITY`, `FRAMING` and `ERR_PPM` read 0 on it. An IOmcu
  before 4.57 refuses bus 7 with `BUS`; the panel's link module sends bus 7
  only to an IOmcu from 4.57 on and reports the ask refused with `BUS` for an
  older one (`rx_link_has_ppm()`). Every stop and safety rule of the receiver
  line is unchanged.
- RECEIVER: PPM (pulse-position modulation) sum signal as a bus, 4 to 16
  channels, for an IOmcu of link 4.57 or later. The bus list ends with PPM and
  `rx_bus` takes 8; AUTO tries PPM last, so a lap is 3.6s; an older IOmcu gets
  no PPM in the order, and a tap on the dimmed row gives a notice and chooses
  nothing. PPM has no failsafe flag (`No failsafe flag on PPM.`), its silence
  timeout is 100ms, BAD SLOT replaces BAD TAIL, and FRAMES DROPPED counts the
  frames a lost or dropped record of edges cut. A frame of 14 to 16 channels
  takes 2 blocks; the edge format is the same for every channel count. RAW DATA
  holds the slot widths.
- RECEIVER, RAW DATA on PPM: lists the sync slot, the mark with its polarity
  and one entry a slot (`CH01 1500us`, 8 to a column, 4 to 16 channels), and
  under them the channel count and the frame length; the decoder line names
  its second counter BAD SLOT. `rxbus_raw_widths()` tells the screen which
  buses hold widths. The blocks keep the one layout of
  `analyser_screen_raw_layout()`.
- Link 4.58: `RX_PASS` decodes bus 7, the PPM (pulse-position modulation) sum
  signal, on the IOmcu (`LINK_MINOR_RX_PASS_PPM`) and drives the mapped PWM
  outputs from the slots, 700us to 2300us, 1000us to 2000us onto the output's
  range. No pulse comes before 5 complete frames (2 lock the channel count, 3
  are good); a frame the decoder drops (a glitch under 20us, a missed edge, a
  slot out of range, another channel count than the lock holds, a lost record)
  gives no pulse and holds the last value; 100ms without a good frame is
  `SILENT`. PPM has no failsafe flag, so `FAILSAFE` is never entered and a
  receiver that keeps sending positions in its failsafe is followed; set the
  receiver to send no pulses in failsafe. An IOmcu before 4.58 refuses
  `ENABLE` 1 on bus 7 with `BAD_VALUE`; the panel offers PASS-THROUGH on PPM to
  4.58 or later only and says `IOMCU TOO OLD: PPM NEEDS 4.58` otherwise. The
  latency of 22ms to 44ms is computed, not measured.
- Inlay creator: the STL holds no triangle without area and no normal of length 0 (a design of 6 elements with finger holes wrote 3 flat triangles with a zero normal); a plan label shows the whole name of every element, wrapped or turned for a narrow pocket, at 8px or more.
- Configurator: plans the power node and the angle node. The variant "INA228
  read by" (A, the IOmcu; B, a power node over Bluetooth LE) moves the bus end
  of the INA228 to the node: the INA228 stays in the ESC line, wires 41 to 44
  and 55 and the 2 bus pull-ups leave the setup, and 20 wires (67 to 86) join
  the node board to the INA228 board, MATEK or XT90 module. The power node has
  4 boards: ESP32-C6-Zero with a CD42 charger module, the ES3C28P display node,
  the round node (Waveshare ESP32-S3-Touch-LCD-1.85) and the C6-1.47 node
  (Waveshare ESP32-C6-Touch-LCD-1.47). The function "Angle of a control
  surface from an angle node" needs the angle node, a round node or a C6-1.47
  node in the role ANGLE, with its case, clip and calibration plate in the
  parts list. The link tokens `inanode`, `pndisplay`, `pnround`, `pnc6147` and
  `anc6147` hold the choices; a link without them loads as before. The page
  states what the docs do not give: the shunt of the XT90 module, the 5V
  supply of the MATEK board on the round node and the C6-1.47 node, and the
  board outlines (generic drawings). The initial-load budget of the page is
  310kB (was 260kB).
- RECEIVER: a pick in the bus list, the AUTO row, the port list and the S.BUS
  scale rows asks for a save of `rx_bus`, `rx_port` and `sbus_in_scale`, so a
  restart keeps them; before, the three were kept only when another action
  asked for a save.
- S.BUS scale: the count-to-pulse mapping is data, three conventions in
  `protocols/sbus` (`sbus_scale_t`): FUTABA (default, 1024 is 1500us,
  0.625us a count), FRSKY (EdgeTX, 992 is 1500us, 0.625us a count) and
  RADIOLINK (171 is 988us, 1024/1703us a count). `sbus_to_us()` and
  `sbus_from_us()` take the scale, round to the nearest microsecond or count
  with a half going up and clamp to 800us to 2200us and 0 to 2047. The
  setting `sbus_in_scale` (0 FUTABA, 1 FRSKY, 2 RADIOLINK) is set on RECEIVER
  in a second column of the bus list while the bus is S.BUS; the BUS row names
  the scale, and each lane shows the receiver's count under its pulse. The
  IOmcu follows with link 4.56 (next entry); before it, and by default, it
  decodes S.BUS for RX>PWM and renders the S.BUS output in the FUTABA scale:
  the S.BUS output's center is raw 1024 (1500us), 1000us is raw 224 and 2000us
  raw 1824; before, the line ran through 172 = 1000us and 1811 = 2000us, and
  1500us was raw 992
  ([Receivers](docs/Receivers.md#scale)).
- S.BUS scale on the IOmcu (link 4.56): `RX_PASS` `ENABLE` carries the scale
  in bits 1 to 2 (1, 3 or 5 while it runs, read back as written) and
  `SBUS_CTL` `FLAGS` carries the output's in bits 2 to 3. The pass-through
  decodes in `sbus_in_scale`, taken when PASS-THROUGH is switched on; a change
  of the scale after that ends the ask (`S.BUS SCALE CHANGED: TAP AGAIN`) and
  `ENABLE` 0 goes first in the next pass, and an IOmcu that runs another scale
  than the ask ends it too. A write of `ENABLE` 1 with another scale while it
  runs restarts the decoder in WAIT: no pulse before 3 good frames in the new
  scale, the bench SAFE. The S.BUS output counts in the new setting
  `sbus_out_scale` (row S.BUS SCALE on the SERVO list, FUTABA by default, kept
  with the list); it acts from the next frame and is taken on a SAFE bench
  only: the row is held while ARMED (`Set on a SAFE bench only`), the IOmcu
  answers a `FLAGS` write that changes the scale while ARMED with `BUSY`, and
  the panel sends a changed scale with the first pass at SAFE. An IOmcu before 4.56 refuses a
  scale bit with `BAD_VALUE` and works in FUTABA: the panel sends it none and
  says so (`OLD IOMCU DECODES FUTABA ONLY` on RECEIVER, `IOMCU BEFORE 4.56
  SENDS FUTABA ONLY` on SERVO) while a scale other than FUTABA is held
  ([LinkRx](docs/LinkRx.md#the-sbus-scale), [Link](docs/Link.md#sbus-output)).
- RECEIVER, RAW DATA: two lines under RESYNC and BAD TAIL show the line
  counters apart. PARITY, FRAMING, LOST and DROPPED are the parts of LINE ERR;
  BYTES and BURSTS are what the line received. The line under the bytes reads
  `25 bytes; the decoder ends a frame at a 2000us silence`: the gap is the
  decoder's constant for the bus, not a measurement. The counts are the
  `RX_CTL` registers the panel already reads; the link protocol is unchanged
  ([Receivers](docs/Receivers.md#raw-data)).
- Receiver to PWM on the panel (link 4.55): RECEIVER has the switch
  PASS-THROUGH in the footer's middle slot (ON on the release of a tap in SAFE,
  OFF on the press), the state and its reason in the right slot, and on RAW
  DATA the list `PWM02 <- CH1 1,512us`. OUTPUTS opens a list under a servo PWM
  output of the overview (CH 1 to CH 16, REVERSE, REMOVE) that maps the
  output's bank channel, 8 channels from the first page; the map is kept in the
  settings `rxp_map0` to `rxp_map15` and the switch starts OFF. The band shows
  RX>PWM in LIVE and HOLD on every screen. RECEIVER carries ARM
  (2s hold) and DISARM (on the press) of the surface role while the
  pass-through is enabled; no SERVO ARM of any target is accepted while an
  output is fed (one gate for LIVE, SWEEP, TEST, LIMIT RUN, RUDDER, RUDDER
  AUTO), and RECEIVER's ARM is refused while a SERVO run holds the role. The
  board view and the Dial have no list
  ([Receivers](docs/Receivers.md#receiver-to-pwm-outputs)).
- IOmcu SRAM: the DMA rings of the `rsn` and `rsn9` images (the phase tap's
  16KiB ring and the pass-through's two of 32KiB) sit at the top of the 512KiB,
  outside `.bss`, from 0x2006C000, and the heap ends below them. The `rsn9`
  image keeps 15,840 bytes between `.bss` and the rings, and 1 byte of code
  moves `.bss` by 1,023 bytes at most; before, the rings led `.bss` on a
  32KiB boundary and the `rsn9` image had 640 bytes before an overflow of
  18,988 bytes. `tools/check_ram.py --check` fails in CI when an IOmcu image's
  margin is under 4,096 bytes
  ([Performance: IOmcu SRAM](docs/Performance.md#iomcu-sram)).
- Link 4.55: RX_PASS (0x4B) decodes S.BUS or SUMD on the IOmcu and drives
  the PWM outputs of boards 1 and 2 from the receiver's channels, through a
  MAP of 16 entries (receiver channel 1 to 16 and a reverse bit). A failsafe
  frame gives no pulse at once, three good frames bring the outputs back, and
  STOP, ABORT, an error, heartbeat loss and a silent link switch the outputs
  off and clear ENABLE. A throttle channel is refused. An IOmcu before 4.55 and
  boards 3 and 4 refuse the page with `BAD_PAGE`. The panel switches it with
  PASS-THROUGH on RECEIVER.
- PWM copy of an S.BUS channel, IOmcu half: an OUTPUTS slot with the driver PWM,
  one channel and a first channel inside the S.BUS slot's range renders that
  channel's pulse on its pin, the value the frame carries through the same
  endpoints and slew, and stops with the bus (SAFE, disarm, error, lost
  heartbeat). It is the one case of two slots on a channel. The panel's
  OUTPUTS entry for a copy is not built
  ([PWM copy](docs/Link.md#pwm-copy-of-an-sbus-channel)).
- The RECEIVER screen needs an IOmcu of 4.54 or later: 4.51 to 4.53 never
  shipped in a release, cannot keep the pin through a change of bus, and are
  taken for an IOmcu without the receiver pages (NO SIGNAL, `This IOmcu has no
  receiver page. Update it.`, nothing opened).
- The panel sends an OPEN or REFORMAT only for a token. An ask of the user
  (a choice of bus or port, also of the value in force, a tap on the state
  block, opening the screen, a link that comes up) gives one token; a step of
  the bus search gives one only while the page runs and the line is not
  parked. A token is spent when its command is answered (sent again at most 3
  times when no answer comes) and a STOP, from the panel or the page's own
  park, cancels it. A page that reads STOPPED with no token stays STOPPED,
  whatever stopped it. A STOP whose answer is lost followed by an ask leaves
  the page STOPPED; the next ask opens it.
- A token whose command gets no answer in 4 sends is an outcome like a
  refusal: the state line reads `The IOmcu did not answer. Tap to retry.`, the
  line stays as it is, nothing is sent again, and the bus search stands still
  until a tap or a choice gives a new token.
- Link 4.54: RX_CTL takes the operation REFORMAT. The held port's line changes
  bus (baud, character format, input inversion, idle pull) and listens with
  the pin still the page's, so the port's PWM does not come back between two
  buses. The panel uses it for every step of AUTO, for a choice of bus and for
  the restart of a stopped line, and closes the page only to leave the port or
  the screen. REFORMAT is refused with `NOT_OPEN`, `BUSY`, `TARGET`, `BUS` or
  `UNSAFE`, and a line that gets no resources leaves the page `STOPPED` with
  the pin held.
- RECEIVER has an AUTO entry in the bus face, the bus the setting `rx_bus`
  holds as 0. The control task opens S.BUS, SUMD, CRSF, EX250 and EX125 in
  that order, 600ms each from the moment the IOmcu reports the line open on the
  bus tried, and keeps the first bus whose decoder takes 3 frames with no more
  than one frame in 8 failing its tail or CRC; a STOP, a stop edge, a safety
  stop or a silent link parks the line and the search, and only a tap on the
  state block or a choice in the bus or port face (also of the bus or port in
  force) opens a line again, and a STOP in the same pass as either wins; frames counted before a
  bus's turn began, as on a return to the bus found before, are not evidence. A found bus is dropped after its
  silence timeout plus 2000ms, and the search starts again at S.BUS; a
  chosen bus is never searched. The BUS row reads `TRY` and `AUTO` before the
  bus's name, and the state block names the bus on trial. The link feed
  reports the bus the page holds open (`open_bus`), so a stale state of the
  bus before is not counted. A receiver that sends less often than every
  600ms, or only after a handshake, may be left before it is found; iBUS is
  not decoded and is not found.
- RECEIVER decodes JETI EX Bus at 125000 baud (EX125) and at 250000 baud
  (EX250), read only: `protocols/exbus` takes master packets by header (0x3E
  or 0x3D, then 0x01 or 0x03), length (8 to 128), CRC-16 (low byte first) and
  data blocks that fill the packet, unpacks the channel block (data id 0x31,
  1/8us a count) and ignores the telemetry and JETIBOX requests. The bench
  builds no answer for the slave side and drives nothing. The encoder refuses a
  block length that would wrap the packet size before it adds the 8 bytes of
  overhead (checked at SIZE_MAX and its neighbours). EX Bus has no
  failsafe flag: a receiver with no channel values sends no channel packet,
  which reads NO SIGNAL after 200ms. The CRC matches the five packets of the
  JETI document, version 1.21. A receiver that sends channels only after a
  slave answers has not been tried (not measured). Source: JETI model, "EX Bus
  communication protocol" ([Receiver buses](docs/Receivers.md)).
- RECEIVER decodes CRSF (TBS Crossfire, ExpressLRS; 8N1, not inverted):
  `protocols/crsf` takes frames by sync byte 0xC8, length (2 to 62) and
  CRC-8 (polynomial 0xD5), unpacks the RC channels frame (type 0x16, 16
  channels of 11 bits, 992 = 1500us) and the link statistics frame (type
  0x14), and finds the next frame inside the bytes held after a wrong CRC.
  The state card shows the receiver's RSSI, link quality and SNR in the place
  of the digital channels until 3000ms after the newest link frame, counted on
  the panel's clock, so the values go also when the bytes stop. The line is
  set to 416666 baud; a sender at 420000 baud is read by the same setting
  (0.79% shorter bits, 3% held). CRSF has no failsafe flag: a receiver that
  stops its channel frames reads NO SIGNAL after 250ms, one that sends
  failsafe values reads LIVE. Above about 190 frames a second whole bursts are
  dropped and counted in LINE ERR (not measured on a receiver). Source: TBS,
  Crossfire protocol specification ([Receiver buses](docs/Receivers.md)).
- S.BUS output, panel half: OUTPUTS offers S.BUS (71Hz) and S.BUS FAST
  (143Hz) in a second column of the protocol list while the IOmcu reports
  `LINK_CAP_SBUS_OUT`; each takes one pin and the bank's 8 channels. SERVO's
  LIVE and SWEEP lists end in an S.BUS block while the output is bound as
  S.BUS: the line's rate and frame counts, the S.BUS servo (S.BUS 1 to S.BUS 8)
  a command is for, and the flag channels CH17 and CH18, which are OFF at
  every start. A command names its servo in `servo_cmd_t.sbus_id`; the other
  channels of the line stay at rest and a release settles all of them.
  `sbus_link` writes `SBUS_CTL` `FLAGS` when they change and every 1,000ms and
  reads `FRAMES` and `NOT_SENT` ([S.BUS servos](docs/Servo.md#sbus-servos),
  [S.BUS servos on J2](docs/Carrier.md#sbus-servos-on-j2)).
- OUTPUTS: PORT PWM OFF acts on its press while the pin card, the COPY S.BUS
  channel list or the protocol list is open, on the grid and on the board view;
  the open list or card closes and the press reaches the segment.
- OUTPUTS offers COPY S.BUS beside an S.BUS pin: a PWM pin at 50Hz that
  carries the pulse of one channel of the S.BUS line. The channel 1 to 8 is
  chosen per pin in a list of CH 1 to CH 8 and REMOVE that opens on a tick and
  on a tap on the pin, on the grid and on the board view; the cell reads
  `COPY S.BUS CHn`, the key's tag `COPY`. A copy takes a slot and no channel;
  the line and up to 7 copies fill the page. A copy is a PWM slot of one channel
  inside the S.BUS slot's run on the page and reads back as one
  ([PWM copy of an S.BUS channel](docs/Link.md#pwm-copy-of-an-sbus-channel)).
- SERVO on an S.BUS output: a position, a sweep, a hold and a resume go to the
  IOmcu only after it confirmed `SBUS_CTL` `SERVO` with the servo the
  command names (`servo_link_sbus_ack()`; the register is read back after each
  write, and a write without a clean answer leaves the value unknown); until then the command waits and is
  repeated every 100ms, and after 2,000ms it is dropped, a sweep shows as
  refused and the band names the cause. A release is not held back.
- S.BUS output, IOmcu half (link 4.52): an `OUTPUTS` slot with the driver 5
  sends one S.BUS frame (25 bytes, 16 channels of 11 bits, CH17 and CH18 from
  `SBUS_CTL`) every 14000us (rate 71) or 7000us (rate 143) on one pin of boards
  1 and 2; the slot's channels are S.BUS channels 1 to 16 through their
  `CHAN_CFG` endpoints, the channels it does not have are sent at 992.
  `SBUS_CTL` (0x4A) holds `FLAGS` (CH17, CH18), `FRAMES` and `NOT_SENT`, and
  `IDENTITY` reports `LINK_CAP_SBUS_OUT` (bit 11). `protocols/sbus` gains a
  pin driver: 1 PIO state machine with 1 instruction, 1 DMA channel and a
  character of 12 bits per FIFO word with the pad's inversion in the word. SAFE
  and a disarm send no frame; a stop, an error, a lost heartbeat and a silent
  link send none after the frame in flight, which ends in 3000us at most, and
  the pad stays low; no failsafe frame is sent. One S.BUS slot at a time, any
  other rate, a throttle channel in the slot and a run past channel 16 are
  refused with BAD_VALUE. Boards 3 and 4 do not carry the code
  ([S.BUS output](docs/Link.md#sbus-output)).
- RECEIVER carries the byte stamps across the records of a burst: a record
  that continues the one before takes its first stamp from the last byte
  before it plus one character time, so the real idle between bytes (0 to 3
  character times) no longer opens a gap at a record boundary and a SUMD frame
  of 57 to 69 bytes is no longer dropped by the 1000us gap rule. A change of
  bus clears the frame, the raw bytes, the history, the rate and the counters
  the screen holds for the bus before it. A SUMD frame that completes inside
  the bytes held after a wrong CRC no longer discards the bytes behind it.
- RECEIVER decodes SUMD (Graupner HoTT, 115200 baud 8N1): `protocols/sumd`
  takes frames of 2 to 32 channels by vendor byte 0xA8, status 0x01 or 0x81
  (failsafe), channel count and CRC-16 (polynomial 0x1021, high byte first),
  drops a half frame after 1000us of silence and looks for the next frame
  inside the bytes of a frame whose CRC is wrong. The bus face lists S.BUS and
  SUMD, and the control task feeds the decoder of the chosen bus
  (`rxbus_set`). Lanes past a frame's channel count stay empty, DIGITAL shows
  for S.BUS only, RAW DATA holds up to 72 bytes, and BAD TAIL reads BAD CRC on
  a bus with a CRC. The CRC register's start value is not in the
  specification; the decoder starts it at 0, and a Graupner GR-16 set to SUMD
  with 10 channels sends frames that pass with it (read on a beta bench on
  2026-12-22, BAD CRC 0). Source: Graupner, "HoTT SUMD Data Protocol", revision 01
  ([Receiver buses](docs/Receivers.md)).
- RECEIVER shows the bytes of a receiver's S.BUS (panel half of link 4.51):
  the screen asks the IOmcu for the line while it is on top and gives it
  back on leaving. A bus face (S.BUS) and a port face with a list of the four
  programming ports (`PROGP01  GPIO 0` on the rbmod carrier) sit right of the
  tabs; the PROG 5V box under the lanes switches the receiver's supply (ON a
  2s hold, OFF on the press). The state block reads LIVE, FRAME LOST, FAILSAFE
  and NO SIGNAL from the byte stream, with a line for each reason the line is
  not listening; a tap on it asks the line again after a stop. LINE ERR sums
  the line's parity, framing, lost and dropped counts; the lanes are 38px.
  `rx_link` polls RX_DATA every 5ms, feeds each record's bytes to the S.BUS
  decoder behind `rxbus.h` and drops a burst with a parity or framing error;
  it polls only an IOmcu that reports `LINK_CAP_RECEIVER`; the decoder's bad-tail
  and resync counts refresh without a new frame;
  settings `rx_bus` (0 AUTO, n the bus n - 1) and `rx_port`
  ([Receiver buses](docs/Receivers.md)).
- Receiver bus on a programming port, IOmcu half (link 4.51): `RX_CTL`
  (0x48) and `RX_DATA` (0x49) hold one receiver line on the pin of a
  programming port of boards 1 and 2 and carry the bytes it receives to the
  panel in blocks of 62 bytes with an acknowledgement; `IDENTITY` reports
  `LINK_CAP_RECEIVER`. `protocols/rxuart` receives 8N1 and 8E2 on one PIO state
  machine at 16 cycles a bit, inverts the S.BUS input with the pad's input
  override, and writes each character and the 1us timer into two DMA rings of
  2048 entries; a reader checks the parity and a burst packer groups bytes less
  than 4 character times apart into records. The page blocks the PWM of its
  port only: it holds no ARM and no supply, and STOP, ABORT, a stop edge and a
  lost heartbeat park the line after an ordered stop: the state machine is
  disabled, the stop waits at most 2 character times (240us on S.BUS) for its
  FIFO and both DMA channels to settle, aborts the channels and takes the
  rings, and an entry that did not arrive is counted in `LOST`. The line
  formats cover S.BUS, iBUS, SUMD, CRSF,
  SRXL2 (without its handshake) and EX Bus at 125000 and 250000 baud
  ([Receiver bus on a programming port](docs/LinkRx.md)).
- Inlay creator, a web page at `/rcbench/inlay/` (`inlay/`): designs the
  inlay of a transport box for the bench and its nodes. The user enters the
  box's inner size and chooses elements (the bench with its panel and
  emergency stop, the nodes, the rsn9 servo node, the M5Stack Dial base,
  the rotary knob, free rectangles and circles), arranges them on a plan by
  drag, X, Y, rotation and depth, and exports a STEP and an STL file
  written in the browser. A pocket follows the outline from above of the
  complete device as packed, plus 0.5mm, and is as deep as the device is
  tall, above a floor of 3.0mm. The checks name an element outside the box,
  two overlapping pockets and a wall under 3.0mm. `tools/inlay_catalogue.py`
  writes the outlines from the CAD models and `--check` runs in `ci.yml` and
  `pages.yml`. `tools/inlay_assembly_stl.py` writes
  `hardware/mechanical/models/casing/rcbench_case_assembly.stl`, the case
  assembly with its M16 emergency stop, whose head stands 23.4mm out of the end
  wall; `tools/inlay_step_check.py` reads the written STEP files with Open
  CASCADE. `npm run single` writes the page as one HTML file
  ([The inlay creator](docs/Inlay.md)).
- Inlay creator on a phone: at 900px width or less, and on a phone turned
  sideways, the plan fills the screen with a bar of BACK, the status of the
  checks, STEP and STL; the waiting elements are chips of 52px that put an
  element at a free place; the plan zooms by pinch, two-finger pan and
  buttons (0.8 to 12 times the fitting scale); a touch on an element that is
  not chosen only chooses it and a one-finger drag moves the chosen one; the
  element's pane is a sheet at the bottom with X and Y steppers, and the
  plan pans so that the chosen element stays above it. Playwright runs the flow with touch input on 6 phone profiles.
- Inlay creator, finger holes: every pocket gets 2 round holes of 20mm
  (count 0 to 2, diameter 10 to 40mm) with their centers on the device's
  outline, as deep as the pocket, by default in the middle of the two long
  sides; each hole's angle is typed in the element's pane and the holes turn
  with the element. The pocket's opening is the union of the outline and the
  discs (`inlay/src/fingers.ts`), so the checks, the STEP file and the STL
  file take it unchanged. A link made earlier shows its pockets with the
  default holes. The size budget is 90kB.
- Inlay creator, outlines: the rsn9 servo node's pocket is the outline of
  its case (105.4 x 61.2mm with the clearance, 30.0mm high; the model is not
  in the repository, `RCBENCH_PRIVATE_MODELS` names its folder for the
  generator, which `--check` compares with the recorded SHA-256 where the
  file is at hand); the INA228 XT90 module case follows its rounded walls
  (`casing/ina228_xt90_case_assembly.stl`, written by
  `tools/inlay_assembly_stl.py`); the bench's emergency stop is the owner's
  assembly's, in its released position (`casing/rcbench_estop_in_place.stl`):
  the head stands 23.4mm out of the end wall, 5.0mm above the pressed
  position that `parts/estop_m16_button.step` shows, and the outline is
  172.2 x 134.0mm. A test checks that
  every vertex of every included part lies inside its element's outline.
- `hardware/mechanical/models/parts/jeti_central_box_220.step`: the JETI
  model Central Box 220, from the maker's manual (2020-01) and product
  photos: case 66 x 42 x 18mm, 2 MPX battery sockets, 19 rows of 3-pin
  headers, 4 mounting lugs, port labels (255 solids, 66.0 x 60.0 x
  19.0mm), and its render `renders/parts/jeti_central_box_220.png`.
- The Android app's privacy page states the Android 8 to 11 permissions
  (`ACCESS_FINE_LOCATION`, `BLUETOOTH`, `BLUETOOTH_ADMIN`) and where an
  accepted Remote debug file is saved on Android 8 and 9.
- SETUP > SENSORS > SENSOR BUS has a switch, Range warnings (ON by default).
  OFF hides the band alerts for an INA3221 channel or the INA228 at the end
  of its range; readings, plot marks and clipped counts stay. The rbmod
  carrier page names the 1.64A full scale of the rail channels and the 3.28A
  full scale with 0.05Ω shunts.
- The docs state that the shipped C6 radio took the SDIO update to 2.13.0 on
  2026-12-18 and that rev 2 of the carrier holds the PROG 5V zener as D2.
- Update over Bluetooth LE: a BEGIN, HASH or END that a central sends again while a Dial or a
  node compares, installs or waits for the restart is ignored. The device reported a FAIL, and
  after a HASH or END it did not restart, although the new image was set for the next start.
- Safety: a local arm refused after the servo node reads ARMED sends the OFF of the node's rail
  and ports that an ARM before it switched on, with the SRV_SAFE. SRV_SAFE alone leaves them
  on. No screen asks the ARM to switch the node's rail or ports.
- Safety: an OFF that fails in the panel's Bluetooth stack (status 6 with its buffers full) or
  with a passing ATT error, of the servo node's rail, a port or a channel's source, goes
  again every 20ms until the node takes it or the link ends. It went again after a timeout
  only, so the node could stay SAFE with its rail on. An OFF the node refuses with the output
  still on switches every output off: `SERVO NODE REFUSED AN OFF`.
- Safety: LIMIT RUN and RUDDER AUTO find a hard stop less than 20us from the center. The stop
  raised the free current it was judged by, so a servo that draws under 1.0A against it pushed on
  and the side read `FREE`. A rise at 10us or 20us is checked against the other side of the
  center first, so a servo that holds with more current once it moved reads as no stop. A rise of
  0.35A or less there, and a soft stop that gives over several positions, stay unseen
  ([Method](docs/Servo.md#method)).
- Safety: LIMIT RUN with SEARCH+PROG no longer writes small end points that come from a load near
  the center. Such a load reads as a stop; the run set the servo to 1 to 35 of 150 and reported
  PASS. An end under 25% of its side's travel now ends the run as FAIL before a write, for both
  sides. The card names the share, asks to check by hand that the surface moves freely, and to set
  the value by hand when the end is right. After a run that failed with a value written, the card
  names what the servo holds against before and asks for RESTORE; a new run without it counts the
  25% on the values before.
- Safety: an end at the center ends LIMIT RUN with SEARCH+PROG and RUDDER AUTO as FAIL, `current
  rises beside the center`. Without programming the card names the current and asks to check the
  linkage by hand.
- Safety: RUDDER AUTO ends when the servo's rail goes off or moves by more than 1.0V while it
  drives the servo, with LIMIT RUN's words `supply or rail voltage changed` and `no rail voltage in
  a window`. A servo without voltage read as free.
- A stored setting that is no number loads as its default, and none is set.

## 0.24.1-rc6 - 2026-12-17

0.24.1-rc6 is a release candidate of 0.24.1, a testing release: GitHub
publishes it as a pre-release and does not mark it as latest, and
RELEASES: STABLE never offers it. It runs on the ESP32-P4 panel; an
ESP32-S3 panel stays on the 0.22 line. Every image reports 0.24.1, as
0.24.1-rc5 does.

Update together. Load the panel, every IOmcu and every servo node from
this release, then the C6 radio:

- The link protocol is 4.50, as in 0.24.1-rc5. An IOmcu of 0.24.1-rc4 or
  earlier refuses IDENTITY register 9; a panel of this release shows it
  as `0.24.1-rc?` and offers its IOmcu image.
- The rsn9 carrier's IOmcu image of this release reads the per-port
  current and voltage. Load it on board 4; the images of 0.24.1-rc5 and
  earlier leave SENSE stopped there.
- The C6 radio's image is that of 0.24.1-rc4: rcbench build 1
  (`FW_C6_BUILD`) beside esp_hosted 2.13.0; `firmware/c6` is unchanged
  since that release. The file keeps its name, `rcbench-c6-2.13.0.bin`.
- The servo node takes no update from a panel: load it and its board 3 or
  4 IOmcu over USB, or with the [web flasher](flasher/README.md).

The panel image with both IOmcu images and both logic analyser images is
5,272,800 bytes, 2,853,664 bytes (35.1%) under its slot of 8,126,464
(release build, measured on this tree). The assets are those of
0.24.1-rc5 under the new version:
`rcbench-panel-p4-v0.24.1-rc6.zip`,
`rcbench-panel-p4-v0.24.1-rc6.bin`, `rcbench-iomcu-v0.24.1-rc6.zip`,
`rcbench-iomcu-rbmod-v0.24.1-rc6.zip`, `rcbench-iomcu-rsn9-v0.24.1-rc6.zip`,
`rcbench-iomcu-rsn9-console-v0.24.1-rc6.zip`, the C6 images of 2.13.0
(rcbench build 1), the node images
`rcbench-node-{pwr,bal,display,c6147,ws185}-0.24.1-rc6.bin` with their
merged images, `rcbench-node-srv-merged-0.24.1-rc6.bin`, the Dial's and
the K518 Dial's images, a `.sig` beside each `.bin`, the printers' bundle
`rcbench-printers-v0.24.1-rc6.txt` with its `.sig`, and `SHA256SUMS`.

A bench on 0.24.0-rc1 to 0.24.1-rc5 set to RELEASES: TESTING is offered
0.24.1-rc6. A bench on 0.23.18 or older is not: load it once by hand,
`rcbench-panel-p4-v0.24.1-rc6.bin` and its `.sig` on the Wi-Fi page, or
the web flasher over USB.

The entry below covers the pull request merged since v0.24.1-rc5: #1215
(the rsn9 carrier's per-port current and voltage readings).

### Fixed

- rsn9 carrier (board 4): the per-port current and voltage readings. The
  IOmcu image reserved GPIO 4 (I2C0 SDA) and GPIO 1 (I2C0 SCL) with every
  other pin but S1 to S9, so the boot restore of the SENSE map was refused
  with NACK 4 (`BAD_VALUE`), SENSE never started and the SENSE_WIN pages
  stayed empty. The sensor bus is free for SENSE; the three INA3221s at
  0x40 to 0x42 are read from boot on. Load the IOmcu image of this
  release.

## 0.24.1-rc5 - 2026-12-16

0.24.1-rc5 is a release candidate of 0.24.1, a testing release: GitHub
publishes it as a pre-release and does not mark it as latest, and
RELEASES: STABLE never offers it. It runs on the ESP32-P4 panel; an
ESP32-S3 panel stays on the 0.22 line. Every image reports 0.24.1, as
0.24.1-rc4 does.

Update together. Load the panel, every IOmcu and every servo node from
this release, then the C6 radio:

- The link protocol is 4.50 (4.49 in 0.24.1-rc4). The IOmcu reports the
  release-candidate number in IDENTITY register 9. An IOmcu of
  0.24.1-rc4 or earlier refuses register 9; a panel of this release shows
  it as `0.24.1-rc?` and offers its IOmcu image.
- The servo node of this release has a boot splash with a `MENU` button,
  and reports in `RCNODE_T_SRV` whether the IOmcu sees its heartbeat; a
  node of an earlier release sends both flags clear and the panel shows
  `---` in NODE INFO.
- The C6 radio's image is that of 0.24.1-rc4: rcbench build 1
  (`FW_C6_BUILD`) beside esp_hosted 2.13.0; `firmware/c6` is unchanged
  since that release. The file keeps its name, `rcbench-c6-2.13.0.bin`.
- The servo node takes no update from a panel: load it and its board 3 or
  4 IOmcu over USB, or with the [web flasher](flasher/README.md).

The panel image with both IOmcu images and both logic analyser images is
5,272,800 bytes, 2,853,664 bytes (35.1%) under its slot of 8,126,464
(release build, measured on this tree). The assets are those of
0.24.1-rc4 under the new version:
`rcbench-panel-p4-v0.24.1-rc5.zip`,
`rcbench-panel-p4-v0.24.1-rc5.bin`, `rcbench-iomcu-v0.24.1-rc5.zip`,
`rcbench-iomcu-rbmod-v0.24.1-rc5.zip`, `rcbench-iomcu-rsn9-v0.24.1-rc5.zip`,
`rcbench-iomcu-rsn9-console-v0.24.1-rc5.zip`, the C6 images of 2.13.0
(rcbench build 1), the node images
`rcbench-node-{pwr,bal,display,c6147,ws185}-0.24.1-rc5.bin` with their
merged images, `rcbench-node-srv-merged-0.24.1-rc5.bin`, the Dial's and
the K518 Dial's images, a `.sig` beside each `.bin`, the printers' bundle
`rcbench-printers-v0.24.1-rc5.txt` with its `.sig`, and `SHA256SUMS`.

A bench on 0.24.0-rc1 to 0.24.1-rc4 set to RELEASES: TESTING is offered
0.24.1-rc5. A bench on 0.23.18 or older is not: load it once by hand,
`rcbench-panel-p4-v0.24.1-rc5.bin` and its `.sig` on the Wi-Fi page, or
the web flasher over USB.

The entries below cover the pull requests merged since v0.24.1-rc4: #1210
(the servo node's boot splash and MENU layout: MENU opens from the splash
button alone, BACK stands bottom left, controls are 48px high, no
gesture), #1211 (the display node and the round and angle nodes follow
the same splash and SETUP rules), #1212 (the IOmcu reports its rc number
in IDENTITY register 9, link protocol 4.50, so the panel offers the IOmcu
update across rc numbers and shows `0.24.1-rcN`) and #1213 (the servo node
reports whether the IOmcu sees its heartbeat).

### Changed

- Servo node: `RCNODE_T_SRV` flags `RCNODE_SF_HB_KNOWN` (0x0800) and
  `RCNODE_SF_HB_SEEN` (0x1000) report whether the IOmcu sees the heartbeat
  the node drives: both clear when STATUS is not read since the last
  IDENTITY or the IOmcu is lost, `HB_KNOWN` alone when STATUS FAULTS bit 4
  (`LINK_FAULT_HEARTBEAT`) is set, both when it is clear. An older node
  sends both clear and an older decoder ignores them. NODE INFO has a row
  `IOMCU HEARTBEAT` with `SEEN`, `NOT SEEN` or `---`; the panel's
  `pair_node_t` carries `hb_known` and `hb_seen`.

- Link protocol 4.50: IDENTITY register 9 (`FIRMWARE_RC`) carries N of the
  firmware's `MAJOR.MINOR.PATCH-rcN` (1 to 255; 0 for a final release), and
  the IOmcu images (generic, rbmod, rsn9 and the logic analyser) report it.
  Two release candidates of one number are two builds, so a panel of rc4
  offers its IOmcu image to an IOmcu of rc3. The panel reads register 9
  from an IOmcu of its own major at 4.50 or later; an IOmcu before 4.50
  refuses it with BAD_RANGE, its rc counts as unknown (`0.24.1-rc?`), and
  the panel offers its image. UPDATES' IOMCU step, SINGLE UPDATES, the
  splash and the logic analyser screen show `0.24.1-rc3`; `older` follows
  rc1 < rc2 < the final release. The servo node's NODE INFO shows the
  IOmcu's firmware with its rc (`FW 0.24.1-rc4`). The IOmcu console's
  first line is `rcbench-iomcu: firmware 0.24.1-rc4, protocol 4.50`.

- Servo node: the boot splash of the display node (10s, `rcbench`, `SERVO
  NODE`, the node's name, the firmware, `JuWi made`, a shrinking bar, a
  button `MENU` of 200x52px) shows after every power-on and restart. MENU
  opens from that button alone; the 60x18px `MENU` button in the band and
  the drag down from the band are gone, and no screen takes a swipe. The
  splash stays while a panel or an app connects, so BOND stays reachable.
  POWER reading the rail or a port on ends the splash at once, whatever the other pages hold.
- Servo node: MENU, BOND, NODE INFO, LANGUAGE, BRIGHTNESS and the channel
  view carry `BACK` (96x48px, x 8, bottom at y 236) in the foot row, where
  the display node's SETUP has it. MENU's buttons are 154x48px, LANGUAGE's
  312x48px; BOND's buttons and `ALL OFF` are 48px high, with `ALL OFF` in
  the foot row. The channel view's RAIL and PORT buttons are 96x48px in the
  foot row beside `BACK`. The pages use the display node's colours.
- The display node's splash and SETUP draw through `node_ui.c`, shared with
  the servo node; the pictures are unchanged.
- Display node: SETUP opens from the splash's SETUP button alone, offered
  for the whole 10s whether a panel links or not; a link neither ends the
  splash nor closes an open SETUP. SETUP has 3 pages of up to 3 rows of
  48px over a foot row of BACK (bottom left), PAGE n and SAVE, 96x48px
  each. BACK is the bottom left button on every screen, AGAIN stands
  bottom right on the scan and the address choice. The keyboard has 2
  pages of keys 32x48px, the keypad keys are 76x48px, choice options 48px.
  The address choice shows 12 chips of 50x48px a page and a `PAGE n` button
  for more; every found INA228 stays selectable.
- Display node: the meter has 3 rows of 52px and a RESET button of 96x48px
  at the foot right; the graph screen takes the same RESET button. The 2s
  hold anywhere and the tap on a row's highest and lowest are gone; no
  screen takes a hold or a swipe.
- Round node (1.85) and C6-1.47: the boot screen shows `rcbench`, the role,
  the name, `FIRMWARE <version>`, `JuWi made`, a shrinking bar and a SETUP
  button of 240x56px (1.85), 152x70px (C6-1.47 upright) or 220x70px (turned).
  SETUP opens from that button alone, for the whole 10s with or without a
  panel linked; the SETUP buttons on the homes, the hidden buttons (tap or
  5s hold) and `SETUP ON THE PANEL` are gone. ZERO is always shown on the
  ANGLE home, dim while a panel is linked.
- Round node and C6-1.47: BACK is the strip's first button, bottom left, on
  every screen that goes back, in the display node's word. CANCEL is BACK;
  CALIBRATE's step-before BACK ends CALIBRATE. Lists, popup lists and the
  I2C SCAN show pages with a `PAGE n` button (`SEITE n`) in place of the
  drag scroll. The screens use the display node's colours; the choice in
  force has the blue face (40, 90, 140).

## 0.24.1-rc4 - 2026-12-15

0.24.1-rc4 is a release candidate of 0.24.1, a testing release: GitHub
publishes it as a pre-release and does not mark it as latest, and
RELEASES: STABLE never offers it. It runs on the ESP32-P4 panel; an
ESP32-S3 panel stays on the 0.22 line. Every image reports 0.24.1, as
0.24.1-rc3 does.

Update together. Load the panel, every IOmcu and every servo node from
this release, then the C6 radio:

- The link protocol stays 4.49, as in 0.24.1-rc3.
- The servo node of this release has a visible MENU and reports why an
  ARM failed in byte 25 of its state frame. A panel of this release shows
  the reason in its alert band; a node of an earlier release sends 0 and
  the panel shows the generic text.
- The C6 radio's image is that of 0.24.1-rc3: rcbench build 1
  (`FW_C6_BUILD`) beside esp_hosted 2.13.0. The file keeps its name,
  `rcbench-c6-2.13.0.bin`.
- The servo node takes no update from a panel: load it and its board 3 or
  4 IOmcu over USB, or with the [web flasher](flasher/README.md).

The panel image with both IOmcu images and both logic analyser images is
5,272,192 bytes, 2,854,272 bytes (35.1%) under its slot of 8,126,464
(release build, measured on this tree). The assets are those of
0.24.1-rc3 under the new version:
`rcbench-panel-p4-v0.24.1-rc4.zip`,
`rcbench-panel-p4-v0.24.1-rc4.bin`, `rcbench-iomcu-v0.24.1-rc4.zip`,
`rcbench-iomcu-rbmod-v0.24.1-rc4.zip`, `rcbench-iomcu-rsn9-v0.24.1-rc4.zip`,
`rcbench-iomcu-rsn9-console-v0.24.1-rc4.zip`, the C6 images of 2.13.0
(rcbench build 1), the node images
`rcbench-node-{pwr,bal,display,c6147,ws185}-0.24.1-rc4.bin` with their
merged images, `rcbench-node-srv-merged-0.24.1-rc4.bin`, the Dial's and
the K518 Dial's images, a `.sig` beside each `.bin`, the printers' bundle
`rcbench-printers-v0.24.1-rc4.txt` with its `.sig`, and `SHA256SUMS`.

A bench on 0.24.0-rc1 to 0.24.1-rc3 set to RELEASES: TESTING is offered
0.24.1-rc4. A bench on 0.23.18 or older is not: load it once by hand,
`rcbench-panel-p4-v0.24.1-rc4.bin` and its `.sig` on the Wi-Fi page, or
the web flasher over USB.

The entries below cover the pull requests merged since v0.24.1-rc3: #1207
(the servo node's MENU with BOND, NODE INFO, LANGUAGE, BRIGHTNESS, RESET
PEAKS and RESTART, a visible MENU button, a drag down from the band, the
SWITCH APP MODE wording) and #1208 (the servo node reports why an ARM
failed).

### Added

- Servo node: `MENU`, a button at the band's left on the overview, and a
  drag down from the band (40px or more down, 40px or less sideways),
  open MENU: `BOND >`, `NODE INFO >`, `LANGUAGE >`, `BRIGHTNESS >`,
  `RESET PEAKS` (2s hold) and `RESTART` (2s hold). Every other page has
  `BACK` in the same place. RESTART acts only while SAFE with the IOmcu's
  pages read, the rail off and every port off; otherwise it is grey with
  `SAFE, ALL OFF FIRST`.
- Servo node: LANGUAGE (`FROM THE PANEL`, `ENGLISH`, `DEUTSCH`) and
  BRIGHTNESS (25% to 100% in steps of 25%), kept in NVS namespace
  `srvui`. FROM THE PANEL and 100% are the defaults and keep the screen
  as before.
- Servo node: NODE INFO shows the node's name, firmware, board, address,
  the IOmcu's protocol and firmware, the link and the language.
- Servo node: the node says why an ARM failed. Byte 25 of its state frame
  (`RCNODE_T_SRV`, still 26 bytes) carries `arm_why`: 1 no panel, 2 STOP,
  3 no IOmcu, 4 roles, 5 all-off owed, 6 busy, 7 the switch waited 300ms
  without a trusted line, 8 the IOmcu refused the arming frame. The node
  keeps it until its next ARM attempt. The node's console line and the
  panel's alert band for a failed ARM of the node name the reason. A node
  of an earlier release sends 0 and the panel shows the generic text.

### Changed

- Servo node: the BOND screen's button names its action, `SWITCH APP MODE
  ON` or `SWITCH APP MODE OFF` (German `APP MODE EINSCHALTEN` or
  `AUSSCHALTEN`), 140px wide; the `APP MODE` row shows `ON` in green and
  `OFF` in amber. PAIR and FORGET ALL are 80px wide.
- Servo node: RESTART is judged by the control task on the live state when
  it takes the request, not on the screen's last frame. It refuses with a
  log line unless SAFE with the pages read, the rail and every port off, no
  ON waiting and no ARM card open, and refuses every ON, ARM and RUN from
  the moment it is taken until the node restarts.
- ES3C28P boards (servo node and display node): the backlight is a 5kHz
  PWM on IO45, so BRIGHTNESS 25%, 50% and 75% dim it; 100% is a constant
  high. The saved level applies at the start.
- Servo node: every action is a labelled button. The tap on the
  `REMOTE SERVO` title that opened BOND, the tap on the channel view's
  band, the 2s hold anywhere off a button that reset the peaks, and the
  hold and release anywhere on the ARM card are gone. BOND opens from
  MENU; RESET PEAKS is MENU's button; the ARM card's hold and its cancel
  are the `HOLD 2s: ARM` button. A tile's label ends in `>`.
- Servo node: tap and hold are stationary. A finger that moves more than
  12px from where the press started neither taps nor holds, so a press
  that slides off RAIL ON or the ARM card's button never fires.

### Fixed

- Servo node (board 3 and board 4): BOND opened only from a tap at the
  glass's top edge. The target was the band's 22px left of the link dot,
  and the RAIL button's zone began 2px under it, over the whole title.

## 0.24.1-rc3 - 2026-12-15

0.24.1-rc3 is a release candidate of 0.24.1, a testing release: GitHub
publishes it as a pre-release and does not mark it as latest, and
RELEASES: STABLE never offers it. It runs on the ESP32-P4 panel; an
ESP32-S3 panel stays on the 0.22 line. Every image reports 0.24.1, as
0.24.1-rc2 does.

Update together. Load the panel, every IOmcu and every servo node from
this release, then the C6 radio:

- The link protocol stays 4.49, as in 0.24.1-rc2.
- The servo node arms at once on an ARM from a bonded central while APP
  MODE is on, and asks a bonded central to encrypt at each reconnect. A
  phone app needs the node of this release for both.
- The C6 radio's image reports rcbench build 1 (`FW_C6_BUILD`) beside
  esp_hosted 2.13.0. The panel offers the C6 RADIO update, UPDATES' step
  3, to every C6 that reports no build, the 2.13.0 images of 0.24.0 and
  0.24.1-rc1 to -rc2 included. The image file keeps its name,
  `rcbench-c6-2.13.0.bin`.
- The servo node takes no update from a panel: load it and its board 3 or
  4 IOmcu over USB, or with the [web flasher](flasher/README.md).

The panel image with both IOmcu images and both logic analyser images is
5,270,352 bytes, 2,856,112 bytes (35.1%) under its slot of 8,126,464
(release build, measured on this tree). The assets are those of
0.24.1-rc2 under the new version:
`rcbench-panel-p4-v0.24.1-rc3.zip`,
`rcbench-panel-p4-v0.24.1-rc3.bin`, `rcbench-iomcu-v0.24.1-rc3.zip`,
`rcbench-iomcu-rbmod-v0.24.1-rc3.zip`, `rcbench-iomcu-rsn9-v0.24.1-rc3.zip`,
`rcbench-iomcu-rsn9-console-v0.24.1-rc3.zip`, the C6 images of 2.13.0
(rcbench build 1), the node images
`rcbench-node-{pwr,bal,display,c6147,ws185}-0.24.1-rc3.bin` with their
merged images, `rcbench-node-srv-merged-0.24.1-rc3.bin`, the Dial's and
the K518 Dial's images, a `.sig` beside each `.bin`, the printers' bundle
`rcbench-printers-v0.24.1-rc3.txt` with its `.sig`, and `SHA256SUMS`.

A bench on 0.24.0-rc1 to 0.24.1-rc2 set to RELEASES: TESTING is offered
0.24.1-rc3. A bench on 0.23.18 or older is not: load it once by hand,
`rcbench-panel-p4-v0.24.1-rc3.bin` and its `.sig` on the Wi-Fi page, or
the web flasher over USB. A panel on 0.24.1-rc1 or -rc2 whose C6 link
fails at start has no Wi-Fi: load it with the web flasher over USB.

The entries below cover the pull requests merged since v0.24.1-rc2: #1204
(a bonded central arms the servo node in APP MODE; a Security Request at
each reconnect) and #1205 (internal RAM for the C6 link).

### Added

- The C6 image reports an rcbench build number in the "build" field of
  esp_hosted's version answer. `tools/c6_image.py prepare` sets it in the
  copied `slave_control.c`; `check` fails an image whose project does not
  report `FW_C6_BUILD`. The console reads
  `C6: esp_hosted firmware 2.13.0 build 1 (rcbench build 1)`.
- A C6 link that fails before Wi-Fi first came up, at Bluetooth LE's start
  included, holds the C6 in reset, posts `C6 radio failed at start. The
  panel restarts with Bluetooth off.` and restarts the panel once, 3s later
  at the earliest and only SAFE with the supply output and PROG 5V off and
  no update, programmer session, log run, card job, drawing fetch, settings
  backup or print running; until then ARM, the IOmcu's update, the install
  and a programmer's start are refused. In
  that start Bluetooth LE stays off, Wi-Fi gets the link, the C6 RADIO row
  reads `Bluetooth off: C6 link failed at start.` and the Bluetooth devices
  `BLUETOOTH OFF: C6 FAILED`. A second failure in that start, and any
  failure after Wi-Fi came up, hold the C6 in reset until the panel
  restarts. The next start tries Bluetooth LE again.

### Fixed

- Wi-Fi and Bluetooth on 0.24.1-rc1 and -rc2: the image held 350,292
  bytes of internal RAM in .bss and .data (0.24.0-rc5: 259,356), mostly the
  servo node's screens and services. A tester's panel had 20,107 bytes of
  internal RAM free once every task ran; the C6 link's start found 608
  bytes in one block, the SDIO card's 512-byte DMA buffer failed, and the
  C6 was held in reset. The .bss of 8 screen objects, 127,466 bytes, moves
  to PSRAM (`psram_bss.lf`); the image holds 222,868 bytes, and
  `tools/psram_bss.py` fails a build over 240,000 (`DRAM_MAX`).
- A link start that fails with under 4,096 bytes of DMA-capable internal
  RAM in one block reads `NOT ENOUGH INTERNAL RAM` on the C6 RADIO row,
  `NO INTERNAL RAM` on UPDATES' step 3 and `Wi-Fi could not start: NOT
  ENOUGH INTERNAL RAM.` on WI-FI, in place of NO ANSWER. The link's first
  start logs the internal RAM free and the largest DMA-capable block before
  it and after the link came up.

### Changed

- C6 RADIO offers the reinstall only to a C6 that reports the release's
  version and build; a C6 on 2.13.0 without the build reads
  `C6 radio: 2.13.0. Release: 2.13.0b1.` and gets HOLD 2s TO UPDATE THE C6
  RADIO, and UPDATES' step 3 is open for it.
- Servo node (board 4, `firmware/node`): SRV_ARM from a bonded central
  while APP MODE is on arms at once, without the node's ARM card, and
  ends a STOP or PANEL LOST latch as the card's hold does. The node
  judges the bond from its own link state on the writing link, at the
  write and when the ARM is taken: encrypted, authenticated, keys stored,
  16-byte key. Every check of the card's hold applies; a refused ARM
  opens no card and sends the ARM failed event (0x10). An unbonded
  central, or any central with APP MODE off, still gets the card. The
  node cannot tell the panel from a phone: the panel's ARM NODE on a
  bonded link takes no card either while APP MODE is on.
  [SECURITY.md](SECURITY.md) states the residual risk.
- Servo node: at the connection of a central whose identity address has
  stored keys, the node sends a Security Request, so a bonded phone's link
  encrypts with the stored key after a reconnect. A central without
  stored keys gets none; no characteristic requires encryption.

## 0.24.1-rc2 - 2026-12-15

0.24.1-rc2 is a release candidate of 0.24.1, a testing release: GitHub
publishes it as a pre-release and does not mark it as latest, and
RELEASES: STABLE never offers it. It runs on the ESP32-P4 panel; an
ESP32-S3 panel stays on the 0.22 line. Every image reports 0.24.1, as
0.24.1-rc1 does.

Update together. Load the panel, every IOmcu and every servo node from
this release:

- The link protocol is 4.49 (0.24.1-rc1: 4.48): board 4's POWER
  `RAIL_MA` (15) and `CRIT_MA` (16 to 24). The servo node reads them from
  a 4.49 IOmcu only; the panel offers an IOmcu that runs another build
  this release's image over CAN at link-up.
- The rsn9 servo node (board 4) starts in PASS-THROUGH: its IOmcu starts
  every free channel on PASS-THROUGH, and the node puts BENCH channels
  back while no central is linked. A servo run on a node port asks BENCH
  first, as before.
- The phone app sets the rail's voltage (SRV_SETMV) and each port's
  critical limit (SRV_TRIP) with APP MODE on, and reads the limits and the
  converter's current limit (`RCNODE_T_SRV_LIM`). An app needs the node
  and the IOmcu of this release for both.
- The servo node takes no update from a panel: load it and its board 3 or
  4 IOmcu over USB, or with the [web flasher](flasher/README.md).

The panel image with both IOmcu images and both logic analyser images is
5,266,096 bytes, 2,860,368 bytes (35.2%) under its slot of 8,126,464
(release build, measured on this tree). The C6 radio's esp_hosted stays
2.13.0. The assets are those of 0.24.1-rc1 under the new version:
`rcbench-panel-p4-v0.24.1-rc2.zip`,
`rcbench-panel-p4-v0.24.1-rc2.bin`, `rcbench-iomcu-v0.24.1-rc2.zip`,
`rcbench-iomcu-rbmod-v0.24.1-rc2.zip`, `rcbench-iomcu-rsn9-v0.24.1-rc2.zip`,
`rcbench-iomcu-rsn9-console-v0.24.1-rc2.zip`, the C6 images of 2.13.0,
the node images `rcbench-node-{pwr,bal,display,c6147,ws185}-0.24.1-rc2.bin`
with their merged images, `rcbench-node-srv-merged-0.24.1-rc2.bin`, the
Dial's and the K518 Dial's images, a `.sig` beside each `.bin`, the
printers' bundle `rcbench-printers-v0.24.1-rc2.txt` with its `.sig`, and
`SHA256SUMS`.

A bench on 0.24.0-rc1 to 0.24.1-rc1 set to RELEASES: TESTING is offered
0.24.1-rc2. A bench on 0.23.18 or older is not: load it once by hand,
`rcbench-panel-p4-v0.24.1-rc2.bin` and its `.sig` on the Wi-Fi page, or
the web flasher over USB.

The entries below cover the pull request merged since v0.24.1-rc1: #1202.

### Added

- Critical limits from the app: the servo node takes SRV_TRIP (0x25, 4
  bytes: the port 0 to 8, the limit 0 or 100 to 4000mA) and writes it into
  board 4's POWER `CRIT_MA` for that port, the INA3221 Critical limit
  whose alert (CRIT_N) cuts the rail converter in hardware. 0 sets the
  default 4000mA back. A bonded central, or any central while APP MODE is
  on, may send it; with APP MODE off an unbonded central gets ATT error
  0x80. A lower limit is taken always; a higher one, 0 or the first write
  needs the node's gate. A trip stays as before: the rail off, `TRIPPED`
  names the port, the bench SAFE with the arm latch set until a CLEAR.
  The limits are not kept: every IOmcu start sets 4000mA.
- `RCNODE_T_SRV_LIM` (0x56, 30 bytes): from the first SRV_TRIP on a link
  (port 0xFF asks for the report alone) the node sends the 9 critical
  limits, the critical trips (POWER `TRIPPED` bits 0 to 9) and the rail
  converter's current limit every 500ms.
- Board 4's POWER `RAIL_MA` (15, read only) and `CRIT_MA` (16 to 24),
  link protocol 4.49. `RAIL_MA` is the converter's current limit, which
  the IOmcu sets from the PD contract.
- SERVO NODE shows each port's critical limit as the node reports it: the
  rail card's CRITICAL LIMIT row, the channel's figure, the current bar's
  end and the port's `CRIT` tag after a trip.

### Changed

- The rsn9 servo node (board 4) starts in PASS-THROUGH: the IOmcu starts
  every channel whose pin no kept slot or port holds on PASS-THROUGH, and
  the node puts BENCH channels back to PASS-THROUGH while no central
  keeps it linked (the link's end, PANEL LOST, a STOP), SAFE only. The
  panel still switches channels to BENCH. Board 3 keeps BENCH at its
  start.
- SRV_SETMV, the rail's voltage, is APP class: an unbonded central sets it
  while APP MODE is on.
- The link protocol is 4.49.

### Fixed

- `protocols/rcnode/README.md` lists SRV_RUN (0x24) and has no merge
  conflict markers in its control table.

## 0.24.1-rc1 - 2026-12-14

0.24.1-rc1 is a release candidate of 0.24.1. A release candidate is a
testing release whatever its minor number: GitHub publishes it as a
pre-release and does not mark it as latest, and RELEASES: STABLE never
offers it. It runs on the ESP32-P4 panel, as 0.24.0 does; an
ESP32-S3 panel stays on the 0.22 line and is not offered it. The patch
number is 1, so every image reports 0.24.1: the IOmcu, the nodes and the
Dial report MAJOR.MINOR.PATCH without the rc. The Android app takes node
firmware of 0.24.1 or later as one that reports the bond flags.

Update together. Load the panel, every IOmcu and every servo node from
this release:

- The panel and the servo node bond (LE Secure Connections). A servo node
  of this release refuses an older panel's servo commands, sources and
  tunnel writes; a panel of this release refuses ARM NODE and every run on
  the node's outputs until the link is bonded.
- The link protocol is 4.48 (0.24.0: 4.45): PASS on board 4 (4.46),
  the classic Hitec entry on the IOmcu (4.47), the rbmod carrier's ports
  by position (4.48). The panel offers an IOmcu that runs another build
  this release's image over CAN (Controller Area Network) at link-up.
- The servo node takes no update from a panel: load it and its board 3 or
  4 IOmcu over USB, or with the [web flasher](flasher/README.md).

Since 0.24.0 the servo node runs the bench's work on its outputs:
OUTPUTS binds its S1 to S9, SERVO NODE has channels, pass-through, the
rail, GRAPH, LOG, TEST and BUS tabs, TEST, LIMIT RUN and RUDDER AUTO run
on node ports, the KST, HITEC, ESC wire and YGE programmers run on them,
and MOTOR & ESC drives a motor on a node output. SERVO and MOTOR files
log the node's windows. The C6-1.47 node's CALIBRATE follows ORIENTATION,
which offers USB-C BOTTOM. A generic IOmcu on the rbmod carrier is offered
the carrier's image.

The panel image with both IOmcu images and both logic analyser images is
5,265,008 bytes, 2,861,456 bytes (35.2%) under its slot of 8,126,464
(release build, measured on this tree). The C6 radio's esp_hosted stays
2.13.0. The assets are those of 0.24.0 under the new version:
`rcbench-panel-p4-v0.24.1-rc1.zip`,
`rcbench-panel-p4-v0.24.1-rc1.bin`, `rcbench-iomcu-v0.24.1-rc1.zip`,
`rcbench-iomcu-rbmod-v0.24.1-rc1.zip`, `rcbench-iomcu-rsn9-v0.24.1-rc1.zip`,
`rcbench-iomcu-rsn9-console-v0.24.1-rc1.zip`, the C6 images of 2.13.0,
the node images `rcbench-node-{pwr,bal,display,c6147,ws185}-0.24.1-rc1.bin`
with their merged images, `rcbench-node-srv-merged-0.24.1-rc1.bin`, the
Dial's and the K518 Dial's images, a `.sig` beside each `.bin`, the
printers' bundle `rcbench-printers-v0.24.1-rc1.txt` with its `.sig`, and
`SHA256SUMS`.

A bench on 0.24.0-rc1 to 0.24.0-rc5 or on 0.24.0 set to RELEASES:
TESTING is offered 0.24.1-rc1. A bench on 0.23.18 or older set to
TESTING is not, as for 0.24.0-rc5: load it once by hand,
`rcbench-panel-p4-v0.24.1-rc1.bin` and its `.sig` on the Wi-Fi page, or
the web flasher over USB.

The entries below cover the pull requests merged since v0.24.0-rc5, whose
code 0.24.0 releases:
#1118, #1142, #1145 to #1162, #1164 to #1175, #1177 to #1194 and #1196 to
#1200.

### Added

- The rbmod carrier's ports as the bench case shows them, beside every
  control that sets or picks a soldered pin: OUTPUTS draws J2 and J1 with
  the bottom wall right of the grid, the selected protocol's positions or
  the shown PROG PORT lit; SERVO's PORT list and the PORT lists of KST
  and HITEC draw J1 and J2 right of the entries; SUPPLY's PD mini TX and RX
  rows draw J6, SENSORS' Sensor SDA and SCL rows J5, and the 0x40 rows at
  a servo rail J2 with the rail's two positions framed.
- The C6-1.47 angle node's ORIENTATION offers a 4th choice, USB-C BOTTOM
  (`USB-C UNTEN`): the portrait frame turned by 180° (JD9853 MADCTL 0xC0,
  the portrait window), touch turned with it. The boot screen, the home
  and CALIBRATE draw in it; CALIBRATE holds it from its start as the
  other turns. Its edge names LEFT EDGE UP and RIGHT EDGE UP then match
  the picture. SAVE stores it as 3 under "node"/"turn"; firmware that
  offers 3 choices only reads a stored 3 as PORTRAIT. The 0xC0 direction
  is not measured on the board. New renders `docs/img/c6bottom-*.png`
  and `docs/img/c6node-setup-turn.png`
  ([Orientation](https://github.com/subtilitas/rcbench/blob/v0.24.1-rc6/docs/Nodes-c6147.md#orientation)).
- SERVOnnn.CSV and MOTORnnn.CSV of a run with a servo node target carry the
  node's columns before `source`: `node window` (the node IOmcu's 50ms
  sense window number) and per node port `node s<k> current (A)`,
  `node s<k> max (A)` and `node s<k> voltage (V)`. A step of 2 in
  `node window` marks a window the file does not hold, such as a packet
  the radio lost; the node's stream runs at 20 packets a second during
  such a run. A row with a node window has `source` `node`. Files of runs
  without a node target keep their columns.
- MOTOR & ESC on the servo node's outputs: motors bound on S1 to S9 of a
  board 4 node show on TARGET as `NODE S3`, and TARGET opens OUTPUTS on the
  node's board. ARM arms the node for the throttle first, then the bench's
  IOmcu; it is refused on a link without the bond (`NO ARM: THE LINK TO
  THE SERVO NODE IS NOT BONDED: PAIR THE SERVO NODE FIRST`), with motors
  on both boards (`NO ARM: MOTOR OUTPUTS MUST BE ON ONE BOARD`), before
  the node took the motor's pole count
  (written through the page tunnel), without the node's rail state, with a BEC on a
  run's output, and with INA228 SOURCE SERVO NODE and no reading within
  100ms. While both are ARMED the panel sends the throttle every 50ms
  (SRV_THR); STOP sends SRV_STOP and then THROTTLE 0 at once. The node's
  BENCH page comes every 50ms (SRV_SUB): speed and ESC temperatures, and
  with the new INA228 SOURCE `SERVO NODE` voltage, current and power; a gap
  of 300ms, or a second gap of 200ms within 10s, ends the run as an error.
  SRV_THR and SRV_SUB go on a bonded link only; the bond's end while the
  run is ARMED is an error: STOP latched, every output off, the band's
  `THE SERVO NODE'S BOND ENDED IN THE MOTOR RUN: SWITCHED TO SAFE, ALL
  OUTPUTS OFF`. While the run drives, one other write at most goes
  between two THROTTLEs: on a link of 60ms writes they are 120ms apart at
  most, under the node's 150ms. With SOURCE SERVO NODE, CLIPPED is the
  node INA228's (its SENSE FLAGS, SRV_SUB slot 1, every 50ms); without
  that bit 199ms old or younger, voltage, current and power read `--`, and
  ARM needs it 99ms old or younger. ESC STICK on a node output counts
  beeps from the node's INA228; its ARMING waits on the node's ARM card
  for the pair's 11000ms and ends `STILL SAFE` at once when the card is
  given up or refused.
- The panel and the servo node bond: LE Secure Connections with Numeric
  Comparison, a 16-byte key kept in NVS on both ends. The node takes a
  pairing only in the 30s window a 2s hold on PAIR on its BOND screen
  (tap `REMOTE SERVO` in the band) opens; SETUP > WIRELESS > SERVO NODE
  has BOND, PAIR NODE, FORGET BOND and, while the number shows, NOT THE
  SAME NUMBER. The node takes the panel's own writes (SRV_ACCEPT,
  SRV_SETMV, SRV_SOURCE PASS or BENCH, SRV_CMD, SRV_TUN, SRV_THR, SRV_SUB,
  SRV_STALL, SRV_RUN) only on a bonded link and refuses the others with ATT error
  0x80; STOP, SAFE and every OFF pass from every central. APP MODE, on by
  default, lets the phone app arm with the node's card and switch the rail
  and ports without a bond. The node's band reads `BONDED` or `APP LINK`,
  its ARM card `BONDED PANEL` or `UNBONDED CENTRAL`. The panel refuses ARM
  NODE and every run on the node's outputs until the link is bonded, and
  asks the automatic ACCEPT of a screen that needs the tunnel once the
  bond stands. While the rail or a port is on, the BOND screen shows ALL
  OFF in every pairing state; it acts on the press. Every servo frame
  names the link's bond and APP MODE: flags 0x0200 (`RCNODE_SF_BONDED`)
  and 0x0400 (`RCNODE_SF_APP_MODE`). Panel
  and node need this release both: a node of it refuses an older panel's
  servo commands, sources and tunnel writes.
- An IOmcu on the generic image (board 1) that sits on the rbmod carrier is
  offered the carrier's image, `rcbench-iomcu-rbmod`. The panel takes it
  for the carrier when two of the carrier's fixed parts answer: the
  INA3221 at 0x40 on GPIO 16/17 (online, die ID 0x3220) and the PD mini on
  TX GPIO 7 / RX GPIO 6. One alone offers nothing. The band says
  `IOmcu has the generic image on the rbmod carrier. Install
  rcbench-iomcu-rbmod on UPDATES.`, UPDATES' IOMCU step gives the reason,
  and the 2s hold installs it under the update's gates (SAFE, supply
  output off, Wi-Fi off, no panel install).
- `docs/RemoteServo.md`, `docs/Safety.md`, `docs/Nodes-servo.md` and their
  German twins describe LIMIT RUN and RUDDER AUTO on node ports: the RUN
  card and its run grant (one 2s hold a run, ended by the run's end, a
  STOP, every error, the link, the IOmcu silent 1000ms, an ARM or ACCEPT
  outside the run, 30000ms of SAFE), the roles, the stall rule of 1.00A for
  400ms, the run's errors, SRV_RUN and SRV_STALL in the panel's writes and
  the 20 packets a second while a node run goes. SERVO TEST on a node
  target starts SERVO NODE > TEST. The tasks table names the ACCEPT card
  the screens now ask.
- SERVO's LIMIT RUN and RUDDER AUTO run on a servo node port (NODE S1 to
  S9, board 4). The port's 50ms windows from the node are the run's
  meter, and the meter's silence is the stream's 300ms. The node's stall
  rule guards the port (1.00A for 400ms), and the panel stops 2 windows
  after it, both counted in the node's 50ms sense windows; the panel
  counts each window it received once and never one the stream did not
  carry, and a node run asks the stream at 20 packets a second. One 2s
  hold on the node's RUN card (`ARM FOR ONE RUN`) arms the whole run: the first switch to ARMED waits up to 12000ms for
  it, and the ARMs after each programmer session take no card (SRV_RUN,
  0x24, node firmware). The grant ends with the run, a STOP, every error,
  the link and 30000ms of SAFE. The programmer's sessions go through the
  page tunnel at 5.00V:
  START needs the node's rail at 4.90 to 5.10V and the port on. A second
  late window within 10s, the node leaving ARMED, its stall stop, a
  session unanswered 1000ms, a rail trip, the link or the stream lost,
  STOP and every error end the run with SAFE, the port and the rail off,
  and the report names the reason (`Node windows late 2x in 10s`,
  `Servo node left ARMED`, `Stall stop on the servo node`,
  `Node session cut: 1000ms`, `Servo node lost`). Travel time is not
  judged on a node port: SERVO_SENSE serves one INA3221 channel, which the
  page tunnel cannot pick. The report names the port, its INA3221 channel
  and its 20mΩ shunt (`NODE S3 GPIO 18`, `NODE S3 0x40 CH3`). START
  needs the node channel's CHAN_CFG range to hold the run's pulses and
  names both ranges when it does not; a pulse past it ends the run. A
  sequence that fails before the run switches the node's SAFE, port and
  rail off, not the local supplies. A clipped current sample on the
  port's meter ends the run as an error, as a clipped local sample does:
  `RCNODE_T_SRV_WIN` carries a clip bit a channel in bits 18 to 26 of its
  source word (node firmware; a panel built before it refuses a packet
  that sets one). RUDDER AUTO's rate check on RANGE reads the node slot's
  OUTPUTS rate, not the local profile's. A node channel with a CHAN_CFG
  SLEW other than 0 refuses LIMIT RUN, RUDDER AUTO and TEST on PORT
  (`NODE S3: CHANNEL SLEW 0.1%/s, THE RUN NEEDS 0: SET CHAN_CFG ON
  OUTPUTS`): the node's IOmcu slews the output itself. A packet stamped
  after the frame's clock is no silence of the stream.
- SERVO's TEST on a servo node port: its HOLD 2s: ARM + START starts
  SERVO NODE > TEST on that port alone with SERVO > TEST's steps and
  limits and opens it on its TEST tab.
- Classic Hitec servos (HS-5xxx, HS-7xxx) program on servo node ports.
  Link protocol 4.47 adds decoder 4 to the HITEC page: one POWER whose
  LISTEN takes both `+` of the classic entry, answers the first and checks
  that the second comes 125 to 1000ms after it, on the IOmcu. The panel
  runs the classic entry that way on every IOmcu of 4.47 or later, the
  panel's own ports included, so the second `+` waits for no panel step.
  A node whose IOmcu is older keeps the refusal
  `NODE S3: CLASSIC HITEC ON THE PANEL'S OWN PORTS ONLY, D SERIES HERE`.
  The bench console takes the decoder as `dec=e:0x2B`.
- The servo node's ACCEPT is also asked by SERVO's LIVE, SWEEP, RUDDER,
  TEST, LIMIT RUN and RUDDER AUTO with a node target and by SERVO NODE's
  TEST and BUS tabs, whose checks read the node's pages: on a fresh link
  their ARM, START and READ ALL 9 no longer wait for OUTPUTS to be opened
  first.
- The render-loop watchdog and the M5Stack Dial's loss watch a servo node
  armed, or with its ARM card waiting, whatever started it: a node ARMED
  by ARM NODE alone, with the local bench SAFE, gets the STOP of a 1000ms
  render stall or of a lost Dial as a run does.
- `docs/RemoteServo.md` and `docs/RemoteServo-de.md`: the servo node in
  the bench's screens on one page: the link, the port names, the node's
  ARM and ACCEPT cards, every screen with node ports and what each task
  takes on the panel and on the node, with links to Nodes-servo, Screens,
  Servo and Safety. `docs/Safety.md` and `docs/Safety-de.md`: section
  "Both IOmcus side by side", one table of the bench's and the node's
  IOmcu (links, heartbeat, who arms, roles, order, holds, the ACCEPT
  card, STOP, errors, the render-loop watchdog, the M5Stack Dial, command
  age, the way out of a STOP).
- The panel asks the servo node's ACCEPT card itself when a screen needs
  the node's page tunnel: OUTPUTS with the node on, KST and HITEC on a
  node port, the ESC wire and YGE programmers while open. One
  SRV_ACCEPT goes for each time a screen comes to need it, never while
  anything is ARMED or arming, a card waits or the STOP is latched; it
  arms nothing. The node's rail packets (SRV_PWREP) are asked as well
  while a screen needs the tunnel or SERVO's target is a node port, not
  only with SERVO NODE open.
- SERVO NODE's BUS tab shows what each of the node's 9 wires carries
  (SERVO PWM with its rate and range or the input it passes, a throttle,
  a programming port, the programmer whose session holds it), the
  session's state and the port's power. Its foot row opens KST, HITEC,
  ESC WIRE or YGE on the selected port. `HOLD 2s: READ ALL 9` reads the
  servo on each port through the KST and HITEC D sessions, one port on at
  a time: it skips a port with a BEC, an unknown BEC state, a throttle, no
  switch or no programming port and says so; with a node port on it asks
  first (`READ ALL 9 AT 5.00V SWITCHES S3 OFF`). Each CONNECT reads the
  Programming voltage (6.00V at most) and current again; KST and HITEC D
  take the same values. LEAVE acts on the press and ends it, as do RAIL
  OFF, ALL PORTS OFF and a port's OFF on any tab; TEST's START is refused
  while it runs. A STOP, an error, the link's end, a port not off in
  1000ms, a step over 30s and a second node port on beside the one read
  end it with all 9 node ports off. The tab row holds 7 tabs of 140px.
- `docs/Nodes-angle.md` and `docs/Nodes-angle-de.md`: section "The calibration plates" with the sizes, STEP and STL links and renders of `lcd185_cal_plate` and `c6lcd147_cal_plate`; `docs/Nodes-round.md` and `docs/Nodes-c6147.md` link the plates' files, and `docs/Nodes-round-de.md` and `docs/Nodes-c6147-de.md` describe them as the English pages do.
- `hardware/mechanical/models/casing/rpn_case_back.step`, `.stl`,
  `rpn_case_frame.step`, `.stl` and `rpn_case_bezel.step`, `.stl` with
  their renders: a printed case of 3 parts for the rpn power meter, its
  shield board and the ES3C28P display, 60.4 x 122.4 x 35.6mm in white
  translucent PLA. 8 wire openings of 8.6mm for AWG 6 (American wire
  gauge) wires in the long walls, split on their axis between back and
  frame; USB-C opening and a slot for RESET and BOOT at +y; 4 screws
  M3 x 8 from the front into the standoffs, the standoffs' studs into
  threaded inserts in the back. The shield board is a placeholder of
  50.0 x 86.0 x 1.6mm (estimate); no part is printed
  ([Mechanical parts](hardware/mechanical/README.md)).
- `hardware/mechanical/models/parts/rpn_led_strip.step` and its render:
  2 pieces of WS2812B strip, 14 LEDs each at 160 LEDs per metre, in the
  2 tunnels of `rpn_case_back`, LEDs facing outwards.
- SERVO NODE's TEST tab runs the automatic test on up to 9 servos of the
  servo node at once: SOURCE BENCH, ARM of the SURFACE role only (board
  4) through the node's card, the
  stall rule (SRV_STALL), the rail and the run's ports, then per step
  SETTLE, idle current, moves one by one and all together, and an
  optional brown-out walk. The steps and limits are SERVO TEST's; the tab
  adds CHANNELS, MOVE, SAG LIMIT (0.50V default, 0 off) and HV SERVO.
  Verdict per channel PASS, FAIL or NOT MEASURABLE; the run fails on a
  channel or on a sag at the limit. A stall, the rail not at its step in
  3000ms, or a second late window (150ms gap at 20 windows a second)
  within 10s ends the run as an error. Every end switches the stall rule,
  the ports and the rail off and the node SAFE, then restores the
  channels' sources. With User logs ON the run writes `NTESTnnn.CSV` and
  `NTESTnnn.TXT`; no RSRV log runs beside it.
- SERVO's LIVE, SWEEP and RUDDER drive a servo node port (NODE S1 to S9,
  board 4). ARM goes through the bench's one state and the node's card;
  the run sends the node's BENCH commands (SRV_CMD) on a change of value
  and the same value again every 100ms,
  at most every 50ms, never 150ms old, and none before the node's ARMED
  or after a DISARM, STOP, error, link end, 300ms old channel stream or
  the node leaving ARMED. ARM is refused, with the port named, without
  the channel stream, the node IOmcu's OUTPUTS read, a SERVO PWM slot on
  the port, SOURCE BENCH, the node's rail or the port's switch on. The
  READY card shows NODE RAIL and the port's OUT pulse; a tap on PORT asks
  SOURCE BENCH. CURRENT and the plot read the port's current and voltage
  from the node, dashes at 300ms. A sweep faster than 1.00Hz on a node
  port is refused. ARM switches neither the node's rail nor its ports on.
  The run arms the node for surfaces only (`LINK_ARM_SURFACE`, board 4):
  a channel bound as a motor or as PASS-through throttle is not armed by
  a servo run. ARM NODE still arms every role.
- MOTOR & ESC > PROGRAM's ESC wire and YGE pages program an ESC on the
  servo node's ports `NODE S1` to `NODE S9`: the PORT row lists them after
  the local targets, and the session runs on the node's IOmcu through the
  page tunnel on the `rio` task (`shared/ui/rio_esc.c`). ESC wire takes
  the node's OUTPUTS slot that renders a throttle on the port's GPIO, else
  its DShot programming port on that pin; YGE takes the node's
  programming port on that pin. CONNECT sends nothing and names the
  reason (`NODE S3: THE SERVO NODE IS NOT SAFE`) without a tunnel, an
  IOmcu read within 2500ms, board 4 or a target on the pin, with a BEC on
  the port, a STOP, the bench ARMED, the node not SAFE, or another
  programmer on a node port. A SWITCHED supply at a voltage other than the
  rail's set point is refused while another node port is on. A tunnel job
  that times out or goes unanswered in a session, and the tunnel lost
  while a session holds a node port, are errors; every stop is the page's
  STOP operation. One session on the node at a time across KST, HITEC, ESC
  wire and YGE. Each pass publishes the hold before its first tunnel
  exchange, so an ARM judged during that exchange is refused. On a node
  port untyped VOLTAGE and CURRENT LIMIT keep their values inside the node
  rail's range and do not follow the SUPPLY screen's set point.
- The KST and HITEC programmers run on the servo node's ports `NODE S1` to
  `NODE S9`: with SERVO's target on a node port the session runs on the
  node's programming port whose PIN is that port's GPIO, through the page
  tunnel, on the `rio` task (`shared/ui/rio_prog.c`,
  `firmware/panel/main/panel_rio_prog.c`). CONNECT is refused, with
  `NODE S3:` and the reason on the band, without a tunnel, an IOmcu read
  within 2500ms, board 4, a programming port on the pin, or with a DShot
  port, a STOP, the bench ARMED, the node not SAFE, the other programmer
  on a node port or a BEC on the port. A session at another voltage than
  the rail's set point asks first while another node port is on:
  `KST AT 5.00V SWITCHES S1, S2, S4 OFF`, CANCEL or `HOLD 2s: CONNECT`. A
  tunnel job that times out or goes unanswered in a session, and the
  tunnel lost while a session holds a node port, are errors: STOP, both
  IOmcus SAFE, every output off. Every stop aborts both node sessions.
  The READY card's PORT row reads `NODE S3`, its supply row NODE RAIL,
  whose tap switches the port off. HITEC on a node port takes the D
  series only: the classic entry's second `+` comes 250 to 267ms after
  the first, inside the time a listen through the tunnel takes to start.
- OUTPUTS with two boards: while the servo node is ON, linked and its
  IOmcu answers through the page tunnel, every view of OUTPUTS shows a
  board switch, `BENCH IOMCU` and `SERVO NODE`, each with its bound pins
  (`3 OF 9 PINS`). SERVO NODE shows the node's outputs S1 to S9 as a 3 x 3
  grid with each output's GPIO, its port's power tag and what holds it,
  and binds every protocol on a board 4 node through the tunnel's staged
  pages and commit. A tap is refused with its reason while the node is
  ARMED or its card waits, while a programmer session holds the tunnel and
  while a write is on its way; a write that ends NO LINK or REFUSED shows
  the binding last read or last written whole, and a refusal's cause
  (`REFUSED: NO PIO OR PWM SLICE FREE`). A board 3 node's outputs are grey
  with `BOARD 4 NODES ONLY: THIS NODE IS BOARD 3`. A tunnel failure during
  the write is an error: STOP latched, every output off.
- `hardware/mechanical/README.md`: the bench enclosure's display section:
  the window is centered on the display board's screw holes and the glass
  sits about 0.5mm off center; cut off the board's switch, put the
  ribbon-cable side into the rim's recess first, then press in the rest;
  the owner's print settings for the case front (Bambu Lab A1 mini, PETG,
  0.08mm layers, 3 walls, 15% gyroid, supports from 15°, 5mm brim).
- The servo node stops on a stall: SRV_STALL (0x22, 6 bytes: channels,
  threshold 1 to 32767mA, 1 to 20 windows in a row; channels 0 end the
  rule) on a link that took a hold on the node's card. A channel whose
  50ms sense window holds current samples with a mean at the threshold or
  above for that many windows in a row latches STOP and switches every
  output off; the servo frame carries event 0x80 and the channel stream's
  op fields name the channel. A window without current samples starts the
  count again; the rule ends with its stop and with the link.
- The servo node takes a central's throttle: SRV_THR (0x20, 6 bytes: seq,
  THROTTLE 0 to 10000, the throttle outputs it drives). The node takes it
  only while ARMED with the throttle among its roles, only from a central
  whose own link took a hold on the node's card (an ARM kept across a
  disconnect by `srv ka on` is refused, NO PANEL 1), and only when the
  outputs named are exactly the ones its IOmcu drives as throttles
  (throttle slots, a slot counting when any channel of its range has the
  throttle role, and DShot programming ports), read again after every
  tunnel WRITE to a binding page; a
  repeated seq is not taken. A THROTTLE 150ms old is written as 0 and the
  zero is latched: later values other than 0 are not written until a
  THROTTLE of 0, the next ARM or the link's end, and the servo frame sets
  flag 0x0100 meanwhile. A verdict that changes is named once in the
  channel stream's op fields (NO PANEL 1, NOT ARMED 11, NOT THROTTLE 12,
  THR AGED 13).
- The servo node reads IOmcu pages for a central at a period: SRV_SUB
  (0x21, 6 bytes: slot 0 to 3, page, offset, count 1 to 32 with offset +
  count 32 at most, period 1 to 20
  steps of 50ms, 0 ends the slot) on a link that took a hold on the node's
  card. Each read goes out on STREAM as `RCNODE_T_SRV_PAGE` (0x55, 14 + 2n
  bytes, 78 at most) with its status (DATA, ENDED, REFUSED, NACK) and the
  age of its answer; an unanswered read repeats the last registers with a
  larger age, a NACK ends the slot, the link's end ends every slot.
- The panel reads and writes the servo node's IOmcu through the page
  tunnel, on a task of its own (`rio`), never on the control task. The
  `blec` task sends one job of up to 144 link frames at a time as SRV_TUN
  writes of 18 frames, each in a KEEPALIVE's slot with that KEEPALIVE's
  flags and clock, and only while the control task passes and the stream
  runs. No answer 1000ms after the acknowledged write is a TIMEOUT; BUSY
  goes again for up to 1000ms; DROPPED, REFUSED, CLOSED and NO ANSWER
  are never sent again; a STOP keeps a write not yet sent back. In a
  session (a programmer, a bind or a power write) a TIMEOUT, NO ANSWER,
  link end or lasting BUSY is an error: `SERVO NODE SESSION CUT: NO ANSWER
  IN 1000ms. SWITCHED TO SAFE, ALL OUTPUTS OFF`, both IOmcus SAFE. The
  snapshot of the node's IOmcu (IDENTITY, CATALOGUE, OUTPUTS, CHAN_CFG and
  their _HI pages, PROG) is read every 1000ms; its timeouts are no error,
  it goes stale at 2500ms. The link code runs over it unchanged through a
  batch port (`link_batch_port()`): one job per call.
- One bench state across the panel's IOmcu and the servo node's
  (`shared/safety/bench_pair.c`, `firmware/panel/main/panel_pair.c`).
  Every ARM of the node goes through it, whoever asks: one SRV_ARM a 2s
  hold, the node first, the local arm after the node's ARMED, a node
  ARMED while the local bench is ARMED refused (`DISARM FIRST`), a local
  run added to a node ARMED alone. The node's card is given up at 11000ms.
  Every switch to SAFE takes both in one control-task pass. A STOP, PANEL
  LOST, IOmcu loss, ARM FAILED, trip or fault on the node while it drives,
  and a node ARMED without the panel's ARM, are errors of the panel: STOP
  latched, every output off. The arm chip reads `ARMED MOTOR + NODE`,
  `ARMED NODE`, `CONFIRM ON NODE` and `NODE LOST` from the node's frame.
  A run's rail and ports go on after both IOmcus are ARMED, never over
  6000mV, and must read RUN under 3000ms after the acknowledged ON; a
  measuring run's channel packets may come late (150ms, 250ms at 10 a
  second) once in 10000ms. The panel sends SRV_ACCEPT (0x23) for the
  node's accept card. SAFE NODE acts on its press for every contact and
  ends an ARM hold of another contact. A SAFE bench with the node's rail
  or a port on reads `NODE RAIL ON` or `NODE PORT ON`.
- `hardware/mechanical/models/parts/kst_a20_4515.step`: the KST A20-4515
  servo measured in KST's STEP file, with its print, 8 screws, 3 wires and
  plug (98 solids, 122.3 x 20.0 x 46.0mm), and its render
  `renders/parts/kst_a20_4515.png`.
- The servo node runs a central's link frames on its IOmcu: the page
  tunnel. SRV_TUN (0x1F, 6 + 13n bytes, up to 18 frames, 240 bytes) is
  answered on STREAM by `RCNODE_T_SRV_TANS` (0x54, 9 + 13n bytes, 243 at
  most, ATT MTU 246) with one answer frame per frame run and a status:
  DONE, REFUSED, NO ANSWER (1000ms), DROPPED, BUSY or CLOSED. The node
  runs one frame per turn of its task, stops at the first NACK, refusal or
  missing answer, drops the batch at a STOP, the all-off writes or the
  link's end, and holds one batch. Writes pass only to an allowed list of
  pages (OUTPUTS, CHAN_CFG, the BIND pages, KST, PROG, HITEC, SENSE_LIMIT,
  ESC_WIRE, ESC_DATA, YGE_PROG, YGE_DATA, CONTROL MOTOR_POLES) and under
  SRV_POWER's ON rule; reads need a link that took a hold on the node's
  card. An SRV_TUN counts as a KEEPALIVE with its STOP flag; a batch
  that carries the flag never runs, and every STOP ends the batch in
  flight. CONTROL's 50ms write and a due STATUS read (50ms while an ARM waits)
  go before the next frame.
  `RCNODE_PKT_LONG` is 243 bytes.
- The servo node's ACCEPT card: SRV_ACCEPT (0x23) opens it as `ACCEPT
  THIS PANEL`, `ARMS NOTHING`, `HOLD 2s: ACCEPT` (German `PANEL
  ANNEHMEN`). Its 2s hold accepts the link and ends a STOP or PANEL LOST
  latch without arming; the frame sets flag 0x0080 while it waits.
- SERVO's PORT list names the servo node's ports `NODE S1` to `NODE S9`
  (German `MODUL S1` to `MODUL S9`) while SERVO NODE is ON, as 3 x 3 keys
  right of the local entries. A pick needs a linked node on board 4 and
  sets SERVO TESTER to values 5 to 13; otherwise the key is grey and a tap
  names the reason. A node target reads `NODE S3` in the warning colour
  and refuses ARM with the reason; it never falls back to the local
  outputs. Node ports have a compact name (`NODE S3`, 8 characters at
  most) and a full one with the node board's GPIO (`SERVO NODE S3 GPIO
  18`, 21 characters at most).
- The servo node streams every channel to a central and takes the panel's
  channel writes. After SRV_WINREP (0x19) it sends `RCNODE_T_SRV_WIN`
  (0x52, 124 bytes) every 50ms, or 100ms with 2 steps: per channel S1 to
  S9 the window's mean and highest mA, mean mV, OUT µs and IN µs, with the
  packet's number on the link, the IOmcu's sense window, the active mask,
  the arm state, flags, PASS LOST and GLITCH, the sources and the last
  channel write's end; and `RCNODE_T_SRV_PASS` (0x53, 62 bytes) every
  500ms: per input PERIOD µs, MISSED and FRAMES. SRV_KAT (0x1A) is the
  KEEPALIVE with the central's clock, which the window packet echoes with
  its age for the round trip. SRV_SETMV (0x1B, 800 to 8400mV), SRV_SOURCE
  (0x1C), SRV_PEAKS (0x1D) and SRV_CMD (0x1E, 9 commands 0 to 1000) are
  judged on the node: a lower set point, SOURCE OFF and the node's own
  peaks are taken on any link; a raise needs SRV_POWER's ON rule and, with
  the rail on, the central's hold flag; a SOURCE other than OFF needs a
  SAFE bench; a CMD reaches BENCH channels only, once CHAN_CFG and
  CHAN_CFG_HI are read, and no frame of it, first or later, nor a
  retry, goes after 150ms. After a SOURCE
  that is not taken whole the next SOURCE waits for a new PASS read. `RCNODE_CTL_MAX` is 19 bytes.
- The panel's servo node client asks for the stream once a link, sends
  SRV_KAT to a node that took it and SRV_KA to one built before, joins the
  window packet from the host's 40-byte events (each carries its
  offset and the notification's number), and keeps the model the
  SERVO NODE screens read (`shared/ui/srv_win.c`): freshness, gaps by the
  packet number, packets a second, the round trip and per-channel peaks.
  Its lost count follows STREAM's seq across frames, SRV_PW, windows and
  PASS counts.
  A stream 300ms old while the node is ARMED is one error, REMOTE SERVO
  NODE LOST WHILE ARMED: SAFE and every output off. An ARM owed is
  dropped when the stream goes stale before it is sent. A change of the
  stream's rate that times out goes again. Rail, port, set point,
  source, peak and command writes are owed for the screens; every OFF goes
  before the KEEPALIVE and again after a timed-out write, and a stop of
  the panel drops every ON still owed. The 20 packets a
  second over the radio (plan measurement M1) and the round trip (M2) are
  not measured on hardware.
- SERVO NODE, the ninth tile of the SERVO hub: the servo node's 9
  channels, its rail and its 9 port switches over Bluetooth LE, in the
  tabs CHANNELS, PASS and POWER, with a rail strip and the node's live
  outputs in the footer. A row opens its channel view with the last 10s
  of current and pulse. RAIL ON, a port's ON, ACTIVE PORTS ON, a raise of
  the set point while the rail is on (0.80V to 8.40V) and ARM are 2s
  holds; RAIL OFF, PORT OFF, ALL PORTS OFF and DISARM act on the press,
  also as a second finger; a source changes with a tap while the node is
  SAFE. A figure older than 300ms reads `--`. The node's refusals show as
  notices. The stream runs at 20 packets a second while the screen is on
  top and at 10 otherwise; the panel asks for the rail packet
  (SRV_PWREP) the first time the screen is open on a link. A rail trip on
  the node's frames sends SAFE, the rail's OFF and an OFF for every port
  wanted or on, and shows an alert on any screen. Leaving the screen
  switches the node to SAFE.
- SERVO NODE's GRAPH tab: 9 tiles, one trace a channel of current, pulse
  in and out, or port voltage over 10s (200 buckets of 50ms) or 60s (200
  of 300ms), each tile on its own scale (1A, 2A, 3A, 5A or 10A) or one for
  all 9, with the present value and the peak; RESET PEAKS; a tile opens its
  channel view. Time follows the window numbers, so a window the radio
  lost breaks the trace and is not drawn across. The panel keeps the last
  8 window packets, so a slow frame loses none.
- SERVO NODE's LOG tab and `RSRVnnn.CSV`: one row a window packet, 57
  columns (`time (ms)`, `window`, `state`, and per channel source, OUT µs,
  IN µs, mean mA, max mA, mean mV). An auto log runs while the node is
  ARMED and Auto logs is ON, in Auto log folder; START LOG writes a manual
  log to User log folder until STOP LOG, which acts on the press. GAPS
  counts the window numbers missing. No card, a full card and a failed
  write are handled as for a run's file. GRAPH opens the last log in LOGS,
  which matches the file to its own preset (S1 to S4's current over time).
  LOGS reads files of up to 64 columns (32 before).

- The servo node takes two control writes for a central that switches the
  rail itself, such as the Android app: SRV_PWREP (0x17, 1 byte) starts
  `RCNODE_T_SRV_PW` (0x51, 24 bytes) on STREAM beside each 100ms frame
  until the link ends, and SRV_POWER (0x18, 4 bytes: 1 ON or 0 OFF, then
  0x8000 the rail or one port's bit) switches the rail or a port as the
  node's screen does. An OFF acts on the write; an ON is judged by the
  screen's rules and is refused on a link without an ARM held on the
  node's ARM card. The rail packet carries the last ON's end (result, the
  node's reason, the IOmcu's NACK code, the target), POWER's PORT_WANT and
  BEC, the set point, board 4's STATE, REASON and CHECK, and the longest
  KEEPALIVE gap of the last full second in ms. An ON that arrives while
  another ON is under way, the screen's or a central's, ends refused with
  why 7, ON UNDER WAY (the screen's band `REFUSED: ON UNDER WAY`), so the
  asker reads its end. A central's ON needs an ARM held on the node's card on
  its own link; the console's `srv ka on` never stands in for it, while it
  stands or after, and the card's acceptance ends with the central's link.
- Models for the aerobatic model's films, in `hardware/mechanical/models/`:
  `parts/gm861s.step`, the GM861S QR scanner module, and
  `parts/gm861s_lead.step`, its lead inside the bench case to the panel's
  P3 and H8;
  `parts/servo_extension_jr_1000.step`, a 1000 JR extension lead from J1
  (PROG PORT) or J2 to a servo in the model. Renders in
  `hardware/mechanical/renders/`.
- `hardware/mechanical/models/`: the ADXL345 balance node
  ([Nodes-adxl345](docs/Nodes-adxl345.md)) in the Extra 2m model for
  propeller balancing. Printed parts, STEP and STL:
  `casing/balance_sensor_case` and `balance_sensor_lid` (the GY-291
  breakout, screwed to the firewall's back face between the 4 motor
  standoffs with 2 screws ST2.2 x 6.5, X across the shaft),
  `casing/balance_node_case` and `balance_node_lid` (black: ESP32-C6-Zero,
  CD42 module and a 300mAh cell, loose on the battery tray). A Cat 5e
  lead of 4 twisted pairs joins them, soldered at both ends; a wire from
  the C6's USB VBUS to the CD42's VIN charges the cell over USB.
  `parts/balance_node_extra_2m.step` places all of it in the frame of
  `extra_2m.step`. Boards and cells: `pcb/gy291_adxl345` (generic),
  `parts/lipo_602030_300mah`.
- `hardware/mechanical/models/parts/propeller_21x10e.step`: the Extra 2m
  model's 21 x 10in propeller in detail, the blade from APC's published
  geometry (mean of its 20x10E and 22x10E scaled to 21in), in the frame
  of `extra_2m.step`.
- The rsn9 carrier (board 4) passes the receiver inputs IN1 to IN9 through
  to the servo outputs S1 to S9, as board 3 does: link protocol 4.46
  serves PASS (0x41) and PASS_STAT (0x42) on board 4 with board 3's
  rules, SOURCE OFF, PASS-THROUGH or BENCH per channel, a PASS-THROUGH
  output MIRROR's only while ARMED for its channel's role and driven low
  on SAFE, a STOP, the failsafe, a lost heartbeat and every error. Board
  4's S1 is GPIO 20 and IN1 GPIO 21: each channel sits on the capture pair
  of its own output (`pass_page_outs()`), and a board table that is no
  permutation of the 9 pairs leaves PASS-THROUGH refused. PIO0 holds
  MIRROR and CAPTURE (6 words, 2 state machines), the fixed DMA channels
  are 3 as on board 3, and `tools/pio_budget.py` holds board 4 to board
  3's output and session table. The rsn9 console image has no
  pass-through: with the 64KiB capture ring it overflows SRAM by 28,048
  bytes.
- The servo node reads PASS and PASS_STAT from a board 4 at 4.46 or later:
  its `S<k> PT` tiles, RX LOST, and the measured pulse in, pulse out,
  frame rate and missed frames, as on board 3. A board 4 before 4.46 keeps
  the commanded pulse from CHANNELS, and so does a board 4 whose PASS or
  PASS_STAT answers BAD_PAGE (the rsn9 console image), remembered until
  the next IDENTITY. The servo node takes only a DATA answer into its
  screen: a BAD_PAGE marks the page missing and never reads as zero
  figures, and any other refusal of a read is asked again at the row's
  period.
- The power node and the balance node on the Waveshare ESP32-C6-Zero show
  the link on the board's WS2812 (GPIO8), each channel at 8 of 255: blue
  100ms every 2,000ms while the node advertises with no central, green for
  1,000ms once a central connects, then off; white 100ms every 500ms while
  a firmware update waits for the BOOT key. Before a sleep, an off or a
  restart the LED goes dark and GPIO8 is held low through deep sleep. The
  other node boards have no status LED a GPIO drives.

- `protocols/rcnode`: the servo node's control writes SRV_KA (0x13, 2
  bytes, flag `RCNODE_KA_STOP`), SRV_STOP (0x14), SRV_ARM (0x15, 3 bytes,
  the ARM value) and SRV_SAFE (0x16), and its state frame `RCNODE_T_SRV`
  (0x50, 26 bytes, every 100ms on STREAM): the node's view of the panel,
  the switch to ARMED, the heartbeat, the IOmcu's board, protocol minor
  and faults, POWER's RAIL, TRIPPED, FITTED and PORT_ON, the rail and
  input voltages and the events since the last frame. The servo role
  takes these four and LANG. `rcnode_adv_match()`,
  `rcnode_adv_maker_role()` and `rcnode_name_role()` give role 3 for a
  servo node. RCNODE_PROTO stays 1: a node built before refuses the
  writes by their operation (ATT error 0x13).
- Servo node: the four writes go from the GATT callback to the `srv`
  task at once, so a STOP latches without waiting behind the node task's
  queue. The node sends `RCNODE_T_SRV` every 100ms (`node_srv_frame.c`,
  host suite `test_node_srv_frame`).
- Servo node: an SRV_ARM arms nothing by itself. It opens the ARM card on
  the node's screen with the central's address and what it arms; a 2s
  hold on the card arms, a press that ends before, 10s, the link's end,
  STOP and SAFE close it (`node_srv_ask.c`, host suite
  `test_node_srv_ask`). The frame's arm field reads 4 (`ARM ASK`) while
  the card waits, flag 0x0040 marks an accepted link, event 0x40 a card
  closed without its hold. A link is accepted once an ARM held on the
  card is taken on it, or by the console's `srv ka on`; on a link not
  accepted the KEEPALIVE raises no heartbeat and the screen refuses every
  ON. Image `node-srv-ask` in English and German; SECURITY.md states what
  a central in range can and cannot do.
- Panel: SETUP > WIRELESS > SERVO NODE binds and links the servo node
  (`shared/ui/srv_node.c`, `wireless_srv.c`, `panel_srv.c`; settings
  `snd_en`, `snd_ble`, `snd_name`). The panel sends a KEEPALIVE every
  50ms while its control task passed within 100ms, with the STOP flag
  while its STOP is latched or touch is dead; a SRV_STOP for each new stop
  and each error goes before every other write. Without a KEEPALIVE the
  node latches PANEL LOST after 300ms. The entry shows the node's link
  and heartbeat, its IOmcu (board 3 or 4, protocol), SAFE or ARMED, the
  rail and its voltage, the input, the ports on and the faults; ARM NODE
  is a 2s hold that writes `LINK_ARM_ALL` and opens the node's ARM card,
  SAFE NODE a tap. While the card waits the page reads `CONFIRM ON NODE`
  and the band asks for the 2s hold on the node's screen; a card closed
  without it shows on the band. The left list's word shows ARMED,
  CONFIRM ON THE SERVO NODE, RAIL ON and PORTS ON first. A servo node lost with an output on is an error
  of the panel: SAFE and every output off. The Bluetooth LE hub holds 8
  clients (`BLEU_HUB_CLIENTS`, 1,240 bytes); the servo node is owner 7.
  The panel's NimBLE host and the C6 radio image hold 8 links
  (`CONFIG_BT_NIMBLE_MAX_CONNECTIONS=8`, `CONFIG_BT_LE_MAX_CONNECTIONS=8`,
  `CONFIG_BT_NIMBLE_GATT_MAX_PROCS=16`), one for each client of the hub;
  the static internal RAM of both builds is the same as at 6 (panel
  315,752 bytes left, C6 250,173 bytes left); the C6's controller takes
  about 1kB more of its heap per link at its start. A C6 image from an
  earlier release keeps 5 or 6 until HOLD 2s TO REINSTALL THE C6 RADIO.
  Images `setup-wireless-srv` and `setup-wireless-srv-arm` in English and
  German.
- The angle node judges its warm-up after power-up from the QMI8658's die
  temperature, read once a second: WARMING while the least-squares rate
  over the last 120s is above 0.2°C/min, rising or falling, for 10min at
  most at a stretch. Its screen shows `WARMING UP +0.4°C/min` in amber;
  its own ZERO and the panel's `RCNODE_OP_ZERO` are refused with
  `ZERO AFTER WARM-UP`. The frame carries `RCNODE_ANF_WARMING` (0x0040)
  and the rate in byte 18 (0.1°C/min), an additive change of protocol 1.
  The panel's SETUP > WIRELESS > ANGLE NODE shows a WARM-UP row, locks
  ZERO with `NODE WARMING UP`, and a ZERO write owed from before waits for
  a frame of the current link without the flag; a ZERO the node refused
  after acknowledging the write shows as `RCNODE_ANF_ZERO_REFUSED`
  (0x0080) and is owed again;
  runs on ANGLE SOURCE NODE show `NODE WARMING UP` in amber on the READY
  row ANGLE and are not refused. The console's `ang` line names the state
  and the rate.

- A central sets the angle node's NODE AXIS, ARC SCALE and own LENGTH and
  runs its 6-face CALIBRATE over the link: operations AXIS (0x0F), ARC
  (0x10), OWNLEN (0x11) and CAL (0x12: STATUS, START, FACE, SOLVE,
  CANCEL), with the 32-byte report `RCNODE_T_ANG_SET` (0x41) on STREAM.
  The node's screen shows `REMOTE CALIBRATION` during a session. An
  additive change of protocol 1.
- Calibration plates for the angle nodes,
  `hardware/mechanical/models/casing/lcd185_cal_plate` and
  `c6lcd147_cal_plate` (STEP and STL, renders in `renders/casing/`): 6
  recesses hold the node with its case and clip in the 6 positions of
  CALIBRATE, in the steps' order, each engraved with the step's number
  and the name the screen shows. Printed in PETG without support.

### Changed

- The rbmod carrier's port names follow the connector positions:
  PWM0n is J2 position n (PWM01 to PWM04 on GPIO 5, 4, 2, 1) and PROGP0n
  J1 position n (PROGP01 to PROGP04 on GPIO 0, 13, 14, 15). Link protocol
  4.48; the panel offers the carrier's port choice from 4.48. At the first
  link to a carrier whose IOmcu speaks 4.48, and after loading a settings
  file without the key,
  the panel moves a stored SERVO TESTER PORT n and a SENSORS row at PORT n
  to the number that keeps its GPIO and saves; a SENSORS row at OUT n
  follows its lead once the binding is read. At its start the carrier's
  IOmcu sorts a kept binding into the new order with each channel's
  settings and watch, and moves its kept port settings once, so a bench
  keeps every protocol on its pin.
- LAYOUT follows the bottom wall: J2, then J1, positions 4 to 1 left to
  right as cards, the + nets as brackets under them, the other connectors
  in two rows and the wall drawn to scale at 5.6px/mm.
- The C6-1.47 angle node's CALIBRATE follows ORIENTATION: it draws in the
  turn in force when it starts and holds it to its end, the result
  included. Turned to USB-C LEFT or USB-C RIGHT it draws at 320 x 172:
  `STEP 3 / 6` beside the dots, the face's name, the hold's line beside
  its bar, the next face, and BACK and NEXT on the strip; the result
  shows the 6 faces' |g| in 2 rows of 3. Steps 5 and 6 read TOP EDGE UP
  and BOTTOM EDGE UP with USB-C LEFT, BOTTOM EDGE UP and TOP EDGE UP with
  USB-C RIGHT; in PORTRAIT they keep LEFT EDGE UP and RIGHT EDGE UP, the
  names with USB-C at the bottom. New renders: `docs/img/c6land-cal-*.png`
  and the `cal-edge` scene on every board
  ([Orientation](https://github.com/subtilitas/rcbench/blob/v0.24.1-rc6/docs/Nodes-c6147.md#orientation)).
- The QR scanner sits in the bench case's e-stop wall, its window facing
  out, and the servo's label is held to it by hand:
  `hardware/mechanical/models/casing/rcbench_case_body.step` and `.stl`
  carry a hole 19.2mm across at x -14.0mm, z 16.6mm of the bench's frame,
  round from outside, and 2 snap clips that hold the module from inside;
  121.33cm3 instead of 122.08cm3. The body prints underside down without
  support; the hole's round roof in the wall's outer 0.8mm prints as a
  bridge 13.6mm wide.
- The scanner's GND wire goes on its own plug to pin 2 of the panel's
  header H8 (UART0, the console's), whose other pins stay open; P3's one
  GND pin keeps the e-stop's lead. 3V3, IO4 and IO5 stay on P3. The lead
  stays inside the case: 70mm to P3, 130mm to H8
  (`parts/gm861s_lead.step`). docs/Building.md and the comment in
  `board_pins.h` say so.
- `docs/Carrier.md` and `docs/Carrier-de.md` name the orientation of J1 and J2 on the rbmod V2: signal on top, + in the middle, GND at the bottom.
- CI: the job `Frame cost of every screen` may run 40min. It took 15min to 20min on 2026-12-13 and was cancelled at a 20min limit.
- The bench's one state across the local IOmcu and the servo node reads
  the node's rail packet: the set point and board 4's STATE while the
  packet is younger than 500ms. A run that switches the node's rail or a
  port by its ARM is taken with a reported set point of 6000mV or less
  that equals the run's; board 4's STATE turning FAULT while the node is
  involved is an error.
- A stall stop on the servo node (event 0x80) is its own error on the
  panel with the alert `A SERVO ON THE NODE STALLED: SWITCHED TO SAFE, ALL
  OUTPUTS OFF`, never excused as the panel's own STOP; a throttle that
  aged out on the node (servo frame flag 0x0100) while the node is
  involved is an error with the alert `THE NODE'S THROTTLE CAME OVER
  150ms LATE: SWITCHED TO SAFE, ALL OUTPUTS OFF`. Both latch the panel's
  STOP and switch every output off, once an episode.
- `hardware/mechanical/models/parts/extra_2m.step`: the ESC's 3 motor
  leads run straight forward from its front end through a printed TPU
  (thermoplastic polyurethane) grommet in a hole of 30 in the firewall
  below the thrust line (y 0, z -57), bend on R20 to 3 pairs of 6.5mm
  bullets and to the motor's leads, which leave the stator's rear face
  through a hole of 39 in the cross mount; 10 AWG (American wire gauge)
  wire, 5.0 across. 652 solids instead of 633, 56.5MB; 6127g, CG 153.6
  behind the wing root's leading edge instead of 155.9. New render
  `renders/parts/extra_2m_wires.png`; the others redrawn where the wires
  show.
- The servo node's controller sends no SRV_CMD that is 150ms old or
  older, as the node takes one younger than 150ms only; SRV_SAFE drops a
  CMD owed.
- The balance nodes (analogue and ADXL345) take a USB-C charge wire: the
  ESP32-C6-Zero's USB VBUS, on the USB side of its B5819WS diode, to the
  CD42's VIN, so a USB-C cable on the board charges the cell. CD42 OUT stays
  on the 5V pin. `docs/Nodes.md` and `docs/Nodes-adxl345.md`, with the German
  twins.
- `hardware/mechanical/models/parts/extra_2m.step`: the 5 servos are the
  KST A20-4515 (`parts/kst_a20_4515.step` without its lead) in mounts,
  tray and blocks cut to its case; 633 solids instead of 343, 56.3MB;
  6098g, CG 155.9 behind the wing root's leading edge. Renders
  `renders/parts/extra_2m_*.png` redrawn.
- `hardware/mechanical/models/parts/extra_2m.step`: the propeller is the
  detailed `propeller_21x10e`, its hub seated on the spinner backplate
  (hub middle at x -466.35 instead of -484), on the prop adapter's shaft
  with an M10 nut and washer; the spinner's blade openings move with
  it; 343 solids instead of 341. `parts/propeller_21x10e.step` moves
  with the hub. Renders `renders/parts/extra_2m_*.png` redrawn.
- CI gives the host suite coverage job 30min, not 20min, and the cppcheck
  job 45min, not 30min. On 2026-12-12 coverage ran 15min to over 20min and
  cppcheck 7min to over 30min on GitHub's runners.
- The ADXL345 balance node runs its SPI bus at 2MHz, not 5MHz, the lowest
  clock the data sheet gives for the 3,200Hz rate. The sensor lead may be up
  to 50cm of twisted-pair Ethernet cable (Cat 5e), with SCLK and SDO each
  twisted with a ground; before, 10cm or shorter.
- German UI, docs, web help, web flasher and privacy notice say Modul for
  node: Leistungsmodul, Auswuchtmodul, Winkelmodul, Servomodul,
  Anzeigemodul, MODUL SUCHEN, Modulakku, the WIRELESS tile
  `IMU, DIAL, MODULE, DRUCKER`. The German wiki anchors follow the
  headings (`#das-winkelmodul-als-winkelquelle`,
  `#wireless-das-leistungsmodul`). English text keeps node.
- The German pronunciation page `sprechtext/` moved to the private Videos
  repository, which publishes it at
  <https://subtilitas.github.io/Videos/sprechtext/>. The Pages site of
  rcbench no longer has a `sprechtext/` folder.

- Video tools moved to the private videos repository: `tools/make_video.py`,
  `tools/video/`, `tools/video_audio.py`, `video_board.py`, `video_cad.py`,
  `video_check.py`, `video_scope.py`, `video_tap.py`, `video_voice.py`,
  `make_thumb.py`, `intro_check.py`, `gen_intros.py`, their tests and
  `test/host/video_rauto.c`. The host renderers keep their
  `RCBENCH_VIDEO_*` inputs, which those tools use. The tool tests install
  no numpy.
- `hardware/mechanical/models/parts/extra_2m.step`: the canopy is a
  removable hatch (frame cut from the top skin, plywood doubler, 2 steel
  dowels at the front, a spring latch at the rear, rails, a dowel socket
  and a latch keeper) and the cowl is held by 3 M3 button head screws
  with washers in T-nuts on a plywood ring on the firewall; 341 solids
  instead of 315. Renders `renders/parts/extra_2m_*.png` redrawn.
- The angle node's home hides ZERO and SETUP. On the round 1.85 a tap
  anywhere shows them; on the C6-1.47 a 5s hold does, with a bar of its
  progress, and a release before 5s cancels it. The touch that shows them
  presses nothing. They hide 5s after the last touch.
- CALIBRATE takes no face while the angle node warms up: the face begins
  again and the step screen shows `WARMING UP` and the rate.

### Fixed

- The C6-1.47 angle node names CALIBRATE's steps 5 and 6 seen from the
  screen with USB-C, the clip's end, at the bottom, as it sits in use
  and as the 1.85 names them: step 5 (node +Y down) reads LEFT EDGE UP,
  step 6 (node +Y up) RIGHT EDGE UP, and the console's `ang cal face 3`
  and `ang cal face 2` read `left edge up (+Y down)` and
  `right edge up (+Y up)`. They read RIGHT EDGE UP and LEFT EDGE UP, the
  names with USB-C at the top, so a node placed as the words say lay on
  the wrong edge. Each step's pose is unchanged; the board headers no
  longer carry `NC_CAL_EDGE_SWAP`. The calibration plate
  `c6lcd147_cal_plate` (STEP, STL, renders) is engraved with the new
  names; its recesses are unchanged.
- The panel joins a subscribed page (SRV_PAGE, 0x55, 14 + 2n bytes) by
  the register count in its byte 10. A page of 14 to 32 registers spans
  2 notification events of 40 bytes and was passed on as its first 40
  bytes; a count over 32, or one that names another length than the
  notification carries, joins nothing.
- The servo node's application image carries its role record (kind 0) at
  byte 288, as the display node's carries kind 4. The linker script places
  `.rodata_custom_desc` without KEEP, and the servo image takes no update
  over Bluetooth LE, so no live code read `devota_role` and
  `--gc-sections` dropped the record. `firmware/devota` now links with
  `-u devota_role`: every image of the component keeps its record, and an
  image without `DEVOTA_ROLE()` fails to link. `tools/image_facts.py`
  reads a missing record as no kind and fails `--check` on it, `--update`
  refuses it, and `node-ws185` and `node-c6147` join its baseline;
  `tools/c6_image.py device` knows `node-srv`, and `node.yml` runs it on
  all six node images. A servo node image of v0.24.0-rc5 or earlier has
  no record and reads as the display node in the web flasher and the
  Android app.
- The overview's BALANCE tile carries SIMULATED exactly when the BALANCE
  screen does: Balance node OFF or no node bound. With the node ON and
  bound the mark is off, also while its link is down, and the tile is drawn
  again when the node comes or goes. Before, the tile asked only for the
  IOmcu's vibration capability and showed SIMULATED beside live readings.

## 0.24.0 - 2026-12-14

0.24.0 is the stable release of 0.24.0-rc5's code. Its firmware differs
from 0.24.0-rc5 only in its version number. The changes since 0.23.18
are in the 0.24.0-rc1 to 0.24.0-rc5 sections below.

## 0.24.0-rc5 - 2026-12-11

0.24.0-rc5 is the fifth release candidate of 0.24.0. A release
candidate is a testing release whatever its minor number: GitHub
publishes it as a pre-release and does not mark it as latest, and
RELEASES: STABLE never offers it. It runs on the ESP32-P4 panel, as
0.24.0-rc4 does; an ESP32-S3 panel stays on the 0.22 line and is not
offered it.

Since 0.24.0-rc4, CALIBRATE on the round node and the C6-1.47 node takes
a face from a node lying still: the QMI8658's FIFO is read in whole
samples and stillness is judged on the means of 40ms blocks. MOTOR & ESC
> BALANCE (WUCHTEN) guides a balance step by step, and the blade count
takes 2 to 12. The rsn9 carrier's IOmcu image prints a status line on
its USB port every 500ms. Releases carry the rsn9 carrier's IOmcu image
and its console image as assets, and the web flasher lists both, with a
check of each RP2350 board's flash size before it erases.

The panel image with both IOmcu images and both logic analyser images is
4,990,688 bytes, 3,135,776 bytes (38.6%) under its slot of 8,126,464.
The link protocol stays 4.45, the C6 radio's esp_hosted stays 2.13.0.
The assets are `rcbench-panel-p4-v0.24.0-rc5.zip`,
`rcbench-panel-p4-v0.24.0-rc5.bin`, `rcbench-iomcu-v0.24.0-rc5.zip`,
`rcbench-iomcu-rbmod-v0.24.0-rc5.zip` (each IOmcu archive also holds the
board's logic analyser image), `rcbench-iomcu-rsn9-v0.24.0-rc5.zip`,
`rcbench-iomcu-rsn9-console-v0.24.0-rc5.zip`, `rcbench-c6-2.13.0.bin`,
`rcbench-c6-merged-2.13.0.bin`, `rcbench-node-pwr-0.24.0-rc5.bin`,
`rcbench-node-pwr-merged-0.24.0-rc5.bin`,
`rcbench-node-bal-0.24.0-rc5.bin`, `rcbench-node-bal-merged-0.24.0-rc5.bin`,
`rcbench-node-display-0.24.0-rc5.bin`,
`rcbench-node-display-merged-0.24.0-rc5.bin`,
`rcbench-node-c6147-0.24.0-rc5.bin`,
`rcbench-node-c6147-merged-0.24.0-rc5.bin`,
`rcbench-node-ws185-0.24.0-rc5.bin`,
`rcbench-node-ws185-merged-0.24.0-rc5.bin`,
`rcbench-node-srv-merged-0.24.0-rc5.bin`, `rcbench-dial-0.24.0-rc5.bin`,
`rcbench-dial-merged-0.24.0-rc5.bin`, `rcbench-dial-k518-0.24.0-rc5.bin`,
`rcbench-dial-k518-merged-0.24.0-rc5.bin`, a `.sig` beside each of these
18 `.bin` files, the printer files' bundle
`rcbench-printers-v0.24.0-rc5.txt` with its `.sig`, and `SHA256SUMS`,
which lists the ZIP archives, the `.bin` files and the bundle and no
signature. Each ZIP archive holds the `.sig` of every image in it. After
the publish, `release.yml` starts `pages.yml` on `main`, which copies the
merged images and their signatures to the web flasher.

The two rsn9 archives are new assets, as 0.24.0-rc4 shipped neither.
`rcbench-iomcu-rsn9-v0.24.0-rc5.zip` holds the carrier's IOmcu image,
which the web flasher lists in Install the IOmcu as "IOmcu on the rsn9
carrier (RP2354B, 2MB)". `rcbench-iomcu-rsn9-console-v0.24.0-rc5.zip`
holds the console image: any host on the carrier's USB port writes every
link page through it, and the web flasher offers it in Advanced only.
A panel's update installs neither.

A bench on 0.23.18 or older set to RELEASES: TESTING is not offered
0.24.0-rc5. Its check refuses the whole release list while a tag of the
form `-rcN` is among the 5 newest releases and shows `Unexpected response
from GitHub.` and `The version text has an invalid format.`. Load
0.24.0-rc5 on such a bench once by hand: `rcbench-panel-p4-v0.24.0-rc5.bin`
and its `.sig` uploaded on the Wi-Fi page, or the
[web flasher](flasher/README.md) over USB. A bench on 0.24.0-rc1 to
0.24.0-rc4 set to TESTING is offered 0.24.0-rc5. With RELEASES: STABLE
the check reads `releases/latest`, which names 0.22.1, and offers nothing.
At link-up the panel offers to update the IOmcu over CAN (Controller
Area Network) when the IOmcu runs a different build.

The IOmcu, the nodes and the Dial report MAJOR.MINOR.PATCH without the
rc: a Dial or node on 0.24.0-rc1 to 0.24.0-rc4 reports 0.24.0, the
version of this release's images, and UPDATES marks its step current.
HOLD 2s TO REINSTALL on SINGLE UPDATES sends this release's image.
UPDATES has no row for a node in the ANGLE role: a 1.85 or C6-1.47 node
takes this release's image, with the calibration fix, after NODE ROLE
switches it to POWER, from the POWER NODE row's HOLD 2s TO REINSTALL, or
from the [web flasher](flasher/README.md). A C6-1.47 node on 0.24.0-rc2
or older then refuses its saved calibration (record version 1, in the
chip's axes) and shows `NOT CALIBRATED` until CALIBRATE runs again; a
C6-1.47 on 0.24.0-rc3 or later and the 1.85 keep theirs. A node that
keeps its role, a pack on the power node's XT60 or a firmware update
running, refuses ROLE on its console only: the panel's entries stay as
they are and the band shows no refusal. The C6 image of this release
holds 6 links under the same esp_hosted 2.13.0 as 0.24.0-rc2's; a C6 on
the 5-link image of 0.24.0-rc1 gets it with HOLD 2s TO REINSTALL THE C6
RADIO. To set up a new bench, load both boards over USB as [First run,
§1](docs/FirstRun.md#1-flash-both-boards) describes, or with the
[web flasher](flasher/README.md).

The servo node takes no update from a panel; the release carries its
merged image only, for the web flasher. The IOmcu image of board 3
(`rcbench-iomcu-rsn`) is no release asset: it is built from the tree as
[Building](docs/Building.md) describes. Load the servo node and its
board 3 or 4 IOmcu from the same tree or release together: the node
switches a port with `PORT_SET` and `PORT_CLR` on an IOmcu of 4.45 or
later. Against an older IOmcu it reads `PORT_WANT` and writes it back,
and whatever changes `PORT_WANT` between the read's answer and the
write's arrival is written over: a bit the IOmcu cleared is set again,
and on board 4 a programming session's bit is taken as a new bit if the
session ends in that window. The window is one exchange long; its length
on the ES3C28P is not measured ([The rail](docs/Nodes-servo.md#the-rail)).

Board 4, the rsn9 carrier, needs its bring-up before use: the console
image's steps in [The rsn9 carrier's
bring-up](docs/BenchConsole.md#the-rsn9-carriers-bring-up), from the
measured ADC_AVDD to the start-up tests F7, F8, F9a, F9b and the port
check. Not measured on hardware: the ADC_AVDD, taken as 3.31V, so the
8.0V cutoff falls between 7.64V and 8.27V of VIN until `rsn9 adc avdd`
sets the measured value (until the next restart); whether the INA3221
compares a negative Critical limit as a signed value (SBOS576C does not
state it; F9b reads `skipped` with no port over 2mA); the TPS55285's
time from enable to its first acknowledge and every threshold and time of
the rail controller; and a session's time from its ON to its output on
(616ms for a first start and 128ms for a later one, on the model). A
programming session on board 4 applies no current limit of its own:
IOUT_LIMIT and the port's 4.0A critical limit stand.

The web flasher's flash size check tells nothing on a part with no
FLASH_DEVINFO in OTP (one-time programmable memory) and a blank or
uniform first 512 bytes: on a blank RP2354B the plan of a 4MB board runs,
and its erase of slot B wraps over the 2MB flash. Whether an RP2354B
comes with FLASH_DEVINFO in OTP is not known. The Android app's USB FLASH
makes no flash size check and has no row for the rsn9 images yet.

The entries below cover the pull requests merged since v0.24.0-rc4:
#1134, #1135, #1136 and #1138. #1138 carries the commits of #1137, which
was closed.

### Added

- Releases carry the rsn9 carrier's console image as
  `rcbench-iomcu-rsn9-console-vX.Y.Z.zip`, signed like the others; its
  build's files are named `rcbench-iomcu-rsn9-console.*`. The web flasher
  offers it in Advanced only. Any host on the carrier's USB port writes
  every link page through it, under the page's rules and with the loop
  watchdog running; its CONSOLE page (0xE0) also takes lines over its link
  to the display. docs/Safety.md describes both. CI checks that the console
  image holds its words and the rsn9 release image no console word; a
  `_Static_assert` in main.c fails an rsn9 build that would leave the loop
  watchdog off.
- Releases carry the rsn9 carrier's IOmcu image as
  `rcbench-iomcu-rsn9-vX.Y.Z.zip`, signed like the others. The web flasher
  lists it in Install the IOmcu as "IOmcu on the rsn9 carrier (RP2354B,
  2MB)"; its install erases slot B of the 2MB table, 1020KiB to 2032KiB.
- `tools/flash_manifest.py` takes each RP2350 board's partition table and
  flash size (4MB, 2MB on the rsn9 carrier) and fails on an install image
  that writes past the flash, a table with a partition past it, or an rsn9
  image without its table. The web flasher refuses a write, an erase or a
  partition table past the chosen board's flash before it sends a command.
  Before the first erase it reads the flash on the cable: FLASH_DEVINFO
  from OTP, else whether the flash's first 512 bytes repeat at 2MB. It
  stops a 4MB board's plan on a 2MB part and the rsn9 image on a part with
  more than 2MB when it sees them; a blank flash with no FLASH_DEVINFO in
  OTP tells nothing (docs/Safety.md). On a 2MB part an address past the end
  wraps to the flash start.
- The rsn9 IOmcu image prints a status line on its USB port every 500ms
  while a USB host has the port open: `rsn9 kv v=1 state=... reason=...`
  with 21 key=value pairs (controller state and failures, VIN, RAIL,
  RAIL_EN, the ports' POWER bits, heartbeat, CRIT_N, TPS_INT_N), at most
  196 characters (198 bytes with CR LF). The line is written only when the USB transmit buffer has
  room for it and is dropped otherwise; the image still reads nothing from
  USB. The console image prints the same line on `rsn9 status kv`.
- `hardware/mechanical/models/casing/rcbench_case_body.step` and `.stl`:
  the bench enclosure's body without the XT60 connector and its 2
  contacts, one solid of 122.08cm3, 171.3 x 109.2 x 36.8mm, from Onshape's
  export `rcbench_case.step`, which stays as delivered. The STEP is plain
  AP214 and opens in Fusion 360 and other CAD; the STL is binary,
  403830 triangles, 20.2MB, meshed with a chordal deviation of 0.005mm and
  an angular deflection of 0.1rad. Its render is
  `renders/casing/rcbench_case_body.png`
  ([Mechanical parts](hardware/mechanical/README.md)).
- MOTOR & ESC > BALANCE (WUCHTEN) guides a balance step by step. A step
  line over the pane names the one next action from the node's reading
  and the runs: bind a node, step 1 (blades, rotor, the motor at one
  throttle), the baseline, each trial with where the mass goes (on the
  hub for an EDF), and at the end
  `DONE: REMOVE THE TRIAL, ADD 0.35g BETWEEN 2 AND 1`. A failed run turns it into its reason and the key to
  press again (`NOT BASELINE RPM: THROTTLE AS FOR BASELINE, PRESS TRIAL
  0° AGAIN`); 2 RUNS on reports without the index points at 4 RUNS. The
  key it names is drawn green.
- The blade count (`-`, the count, `+`) and PROPELLER and EDF on MOTOR &
  ESC > BALANCE, the same state as the BALANCE tile. A tap on the count
  opens BALANCE's keypad on a SAFE bench. A change with a run taken clears
  the runs, as on BALANCE, and the band says so.
- BALANCE NODE on MOTOR & ESC > BALANCE while no node is on and bound: it
  opens SETUP > WIRELESS on the balance node's entry on a SAFE bench, and
  the home tag returns to MOTOR & ESC.
- The blade count takes 2 to 12 on BALANCE and MOTOR & ESC > BALANCE
  (2 to 6 before), the balance node's BLADES range 1 to 12. From 7 blades
  on the rotor drawing draws narrower blades. 3 RUNS still needs 2 blades.

### Fixed


- The web flasher keeps a local file it was given while the board check
  after CONNECT on an RP2350 board redraws Check: the file input stays the
  same element across the redraw. Before, a file picked in the dialog
  during that redraw went to an input no longer on the page and was
  ignored.

- CALIBRATE on the round node and the C6-1.47 node takes a face from a
  node lying still. A step judged stillness on every raw sample against
  5mg; the QMI8658's raw samples at 250Hz spread about 5mg in 2s at the
  datasheet's noise with the 9.1Hz filter on and more on a noisier part,
  so the step began again before it reached 2s. A step now compares the
  means of its 40ms blocks against 8mg per axis (`NANG_STILL_G`), the
  last block included at the take; the BWT901CL's 5mg stays. A still face
  is taken 2.0s after its first sample; hand tremor of 20mg at 4 to 12Hz
  and a knock in the last 40ms still begin it again. For 1s after a begin-again the step shows
  `MOVED 11mg` (`BEWEGT`) or `NO SAMPLES` (`KEINE MESSWERTE`) in amber.
  The console's `ang cal face N` prints the 40ms means' spread.
- The angle role reads the QMI8658's FIFO in whole 6-byte samples. The
  node took FIFO_SMPL_CNT as bytes; the QMI8658A datasheet (Rev A,
  Section 8.4) counts words of 2 bytes. Each read took half the FIFO and
  left 3 bytes of a sample behind, so the next read paired one axis's high
  byte with the next one's low byte. A still node then showed `MOVED`
  spreads of 500mg to 1000mg in CALIBRATE, and the angles took the same
  samples. The read now takes the count first, reads 2 x count bytes in
  whole samples, and resets the FIFO (CTRL9 04h) on a count that is not
  whole samples. A batch feeds CALIBRATE only with every sample's |g| at
  0.5g to 1.5g and one dominant axis, the axis held or a new one 3 batches
  in a row agree on; the console line counts the others
  (`cal drops`) and the FIFO resets. `ang raw` prints the next 20 batches:
  the count registers, the bytes read and each sample in mg. The read
  no longer falls back to CTRL9 0Dh, which configures the pedometer on
  the QMI8658A: after 5 reads without CmdDone it takes the registers. A
  CmdDone still set from a late command is acknowledged before the next
  command.

## 0.24.0-rc4 - 2026-12-09

0.24.0-rc4 is the fourth release candidate of 0.24.0. A release
candidate is a testing release whatever its minor number: GitHub
publishes it as a pre-release and does not mark it as latest, and
RELEASES: STABLE never offers it. It runs on the ESP32-P4 panel, as
0.24.0-rc3 does; an ESP32-S3 panel stays on the 0.22 line and is not
offered it.

SETUP > IOMCU installs the bench logic analyser image on boards 1 and 2,
arms a capture and saves it to the card as a sigrok session file. Board
4, the rsn9 carrier, joins as an IOmcu with its servo rail controller,
SENSE on I2C0 and programming sessions on its rail. The servo node's
screen shows the active outputs and switches the servo rail and each
port's power, with `PORT_SET` and `PORT_CLR` of link protocol 4.45. The
round node and the C6-1.47 node show the panel's menu style, and their
ANGLE home redraws the angle readings with every angle frame, 50 times a
second. The C6-1.47 node turns to landscape by ORIENTATION. LOGS compares
renamed run logs and opens a CSV file of a folder made in FILES. A YGE
write holds the session's supply as the other programming sessions do.

The panel image with both IOmcu images and both logic analyser images is
4,982,640 bytes, 3,143,824 bytes (38.7%) under its slot of 8,126,464.
The link protocol is 4.45 (0.24.0-rc3: 4.42), the C6 radio's esp_hosted
stays 2.13.0. The assets are `rcbench-panel-p4-v0.24.0-rc4.zip`,
`rcbench-panel-p4-v0.24.0-rc4.bin`, `rcbench-iomcu-v0.24.0-rc4.zip`,
`rcbench-iomcu-rbmod-v0.24.0-rc4.zip` (each IOmcu archive also holds the
board's logic analyser image), `rcbench-c6-2.13.0.bin`,
`rcbench-c6-merged-2.13.0.bin`, `rcbench-node-pwr-0.24.0-rc4.bin`,
`rcbench-node-pwr-merged-0.24.0-rc4.bin`,
`rcbench-node-bal-0.24.0-rc4.bin`, `rcbench-node-bal-merged-0.24.0-rc4.bin`,
`rcbench-node-display-0.24.0-rc4.bin`,
`rcbench-node-display-merged-0.24.0-rc4.bin`,
`rcbench-node-c6147-0.24.0-rc4.bin`,
`rcbench-node-c6147-merged-0.24.0-rc4.bin`,
`rcbench-node-ws185-0.24.0-rc4.bin`,
`rcbench-node-ws185-merged-0.24.0-rc4.bin`,
`rcbench-node-srv-merged-0.24.0-rc4.bin`, `rcbench-dial-0.24.0-rc4.bin`,
`rcbench-dial-merged-0.24.0-rc4.bin`, `rcbench-dial-k518-0.24.0-rc4.bin`,
`rcbench-dial-k518-merged-0.24.0-rc4.bin`, a `.sig` beside each of these
18 `.bin` files, the printer files' bundle
`rcbench-printers-v0.24.0-rc4.txt` with its `.sig`, and `SHA256SUMS`,
which lists the ZIP archives, the `.bin` files and the bundle and no
signature. After the publish, `release.yml` starts `pages.yml` on `main`,
which copies the merged images and their signatures to the web flasher.

A bench on 0.23.18 or older set to RELEASES: TESTING is not offered
0.24.0-rc4. Its check refuses the whole release list while a tag of the
form `-rcN` is among the 5 newest releases and shows `Unexpected response
from GitHub.` and `The version text has an invalid format.`. Load
0.24.0-rc4 on such a bench once by hand: `rcbench-panel-p4-v0.24.0-rc4.bin`
and its `.sig` uploaded on the Wi-Fi page, or the
[web flasher](flasher/README.md) over USB. A bench on 0.24.0-rc1 to
0.24.0-rc3 set to TESTING is offered 0.24.0-rc4. With RELEASES: STABLE
the check reads `releases/latest`, which names 0.22.1, and offers nothing.
At link-up the panel offers to update the IOmcu over CAN (Controller
Area Network) when the IOmcu runs a different build.

The IOmcu, the nodes and the Dial report MAJOR.MINOR.PATCH without the
rc: a Dial or node on 0.24.0-rc1 to 0.24.0-rc3 reports 0.24.0, the
version of this release's images, and UPDATES marks its step current.
HOLD 2s TO REINSTALL on SINGLE UPDATES sends this release's image.
UPDATES has no row for a node in the ANGLE role: a 1.85 or C6-1.47 node
takes this release's image, with the menu style and the 50Hz angle
readings, after NODE ROLE switches it to POWER, from the POWER NODE row's
HOLD 2s TO REINSTALL, or from the [web flasher](flasher/README.md). A
C6-1.47 node on 0.24.0-rc2 or older then refuses its saved calibration
(record version 1, in the chip's axes) and shows `NOT CALIBRATED` until
CALIBRATE runs again; a C6-1.47 on 0.24.0-rc3 and the 1.85 keep theirs.
A node that keeps its role, a pack on the power node's XT60 or a
firmware update running, refuses ROLE on its console only: the panel's
entries stay as they are and the band shows no refusal. The C6 image of
this release holds 6 links under the same esp_hosted 2.13.0 as
0.24.0-rc2's; a C6 on the 5-link image of 0.24.0-rc1 gets it with HOLD
2s TO REINSTALL THE C6 RADIO. To set up a new bench, load both boards
over USB as [First run, §1](docs/FirstRun.md#1-flash-both-boards)
describes, or with the [web flasher](flasher/README.md).

The 1.85 node's screens change for its users: taps on targets of 56px or
more replace the touch zones, detents and holds, and ZERO is a tap. The
C6-1.47 node's screens change the same way, with targets of 70px or more
in place of the side thirds' detents and PRESS and HOLD; SETUP and
CALIBRATE draw upright in landscape, NAME has no DEL (a character at its
end becomes a SPACE, which OK drops), and CALIBRATE's BACK ends CALIBRATE rather
than stepping back.

The servo node takes no update from a panel; the release carries its
merged image only, for the web flasher. The IOmcu images of board 3
(`rcbench-iomcu-rsn`) and board 4 (`rcbench-iomcu-rsn9`) are no release
assets: they are built from the tree as
[Building](docs/Building.md) describes. Load the servo node and its
board 3 or 4 IOmcu from the same tree together: the node switches a port
with `PORT_SET` and `PORT_CLR` on an IOmcu of 4.45 or later. Against an
older IOmcu it reads `PORT_WANT` and writes it back, and whatever changes
`PORT_WANT` between the read's answer and the write's arrival is written
over: a bit the IOmcu cleared is set again, and on board 4 a programming
session's bit is taken as a new bit if the session ends in that window.
The window is one exchange long; its length on the ES3C28P is not
measured ([The rail](docs/Nodes-servo.md#the-rail)).

Board 4, the rsn9 carrier, needs its bring-up before use: the console
image's steps in [The rsn9 carrier's
bring-up](docs/BenchConsole.md#the-rsn9-carriers-bring-up), from the
measured ADC_AVDD to the start-up tests F7, F8, F9a, F9b and the port
check. Not measured on hardware: the ADC_AVDD, taken as 3.31V, so the
8.0V cutoff falls between 7.64V and 8.27V of VIN until `rsn9 adc avdd`
sets the measured value (until the next restart); whether the INA3221
compares a negative Critical limit as a signed value (SBOS576C does not
state it; F9b reads `skipped` with no port over 2mA); the TPS55285's
time from enable to its first acknowledge and every threshold and time of
the rail controller; and a session's time from its ON to its output on
(616ms for a first start and 128ms for a later one, on the model). A
programming session on board 4 applies no current limit of its own:
IOUT_LIMIT and the port's 4.0A critical limit stand.

The entries below cover the 23 pull requests merged since v0.24.0-rc3:
#1109 to #1117 and #1119 to #1132.

### Added

- Link protocol 4.45: POWER (0x43) on boards 3 and 4 takes the
  write-only `PORT_SET` (13) and `PORT_CLR` (14). `PORT_SET` adds port
  bits, judged as new `PORT_WANT` bits and taken or refused as a whole;
  `PORT_CLR` clears them and is always taken, a session's claimed bit
  cleared as the panel's OFF. The servo node's screen switches a port with
  them on an IOmcu of 4.45 or later and reads and writes `PORT_WANT` on an
  older one ([The POWER page](docs/Link.md#the-power-page)). It writes
  POWER only by the IDENTITY in force: after a lost IOmcu, and after a
  BAD_RANGE to `PORT_SET` or `PORT_CLR`, it reads IDENTITY again first;
  a port OFF refused with BAD_RANGE goes out as `PORT_WANT` 0.
- The servo node's screen on the ES3C28P (boards 3 and 4): the band with
  `REMOTE SERVO`, the link and SAFE, `ARMED` in red or `FAILSAFE`; each
  active output's current over 10s; a tile per active output with pulse
  out, voltage or `PWR OFF`, current and peak, 1 to 3 tiles in one row of
  62px and 4 to 9 in rows of 3 at 40px; a throttle's tile with its
  protocol, THROTTLE and speed (`S3 D600`, `42%`, `12340rpm`);
  `NO ACTIVE OUTPUT` in amber. A tap on a tile opens the channel view
  (`S2 GP18`, pulse in and out, frame rate, missed frames, current, peak,
  voltage, port power), a tap on its band returns, a 2s hold resets the
  peaks. English, German after a linked panel's LANG. The node reads PASS
  and PASS_STAT from board 3, CHANNELS from board 4, OUTPUTS, CHAN_CFG and
  PROG every 1000ms and BENCH while a throttle is bound; an output is
  active as the IOmcu rules it for the rail, and nothing is drawn after an
  IDENTITY until every page is read again
  ([The servo node's screen](docs/Nodes-servo.md)).
- The servo node's screen switches the servo rail and each port's power
  through POWER: `HOLD 2s: RAIL ON` and `HOLD 2s: PORT ON` write RAIL 1 or
  a new PORT_WANT bit after a completed 2s hold, sent once, only with a
  linked panel, no STOP, the IOmcu taken and the all-off writes answered.
  On board 3 RAIL ON first switches the PD mini on at the SUPPLY page's
  stored set points and waits up to 2500ms for its voltage; a failed RAIL
  ON switches it off again. `RAIL OFF` and `PORT OFF` act on the press,
  before every read; the screen's RAIL OFF switches off the PD mini only
  when the screen switched it on. The rail strip shows
  `RAIL OFF`, `RAIL STARTING`, `RAIL ON 5.02V` or `RAIL FAULT` with board
  4's REASON by name and port (`PORT NOT FOUND S9`) or board 3's TRIPPED
  words, and VIN. A refusal shows its reason in the band for 3s
  (`REFUSED: NO HEARTBEAT`). Only an acknowledged OFF is done: a refused
  port OFF writes PORT_WANT 0, every port off (`S3 OFF REFUSED: PORTS
  OFF`), and a refused PORT_WANT 0, RAIL 0 or SUPPLY OUTPUT 0 switches the
  node to SAFE and owes the all-off writes (`OFF REFUSED: ALL OFF`). While
  the pages wait after an IDENTITY or the IOmcu is lost, the RAIL button
  offers no ON: `RAIL OFF` while POWER reads RAIL 1 or is unread, else
  `RAIL`, which does nothing. The REASON names and TRIPPED words live in
  `shared/link/link_pw_names.c`, shared with the rsn9 console
  ([The rail](docs/Nodes-servo.md#the-rail)).
- Board 4, the rsn9 carrier (RP2354B, 2MB flash), as `IOMCU_BOARD=rsn9`:
  the image `rcbench-iomcu-rsn9` with slots of 1,012KiB, the link on UART0
  (TX GPIO 2, RX GPIO 3) at 1Mbaud, the heartbeat on GPIO 37, and S1 to S9
  and IN1 to IN9 in the catalogue, the pad being the printed channel. The
  VIN and RAIL sampler converts one pair every 100µs and takes RAIL_EN low
  on VIN under 8.0V or RAIL over 9.0V; RAIL_EN goes low before every flash
  window and goes high only on an A4 chip with the watchdog running. The
  servo node takes an IOmcu of board 3 or 4. No logic analyser image is
  built for it ([The rsn9 carrier](docs/Link.md#the-rsn9-carrier)).
- `shared/rsn9`, the rsn9 carrier's servo rail controller: the TPS55285
  at 0x75 (every write read back, REF at most 063Fh, 8.40V, in one I2C
  write), the HUSB238 at 0x08 and three INA3221s at 0x40 to 0x42 (4.0A
  critical limit a port). IOUT_LIMIT is 6.35A from a pack and
  (contract − 3.9W) × 0.90 / 8.40V from a USB-C source. A start runs the
  gate tests F7, F8, F9a and F9b at 5.0V with every port off; RUN reads
  the converter's registers 00h to 06h back every 100ms and stops on VIN
  under 8.0V, RAIL over 9.0V, a mismatch, CRIT_N low, a lost heartbeat or
  SCP, OVP or TSD. After a dropped RAIL_EN the controller holds every port
  off and tries a new enable every 100ms. `test_rsn9_parts` and
  `test_rsn9_rail` run it against a model of the board with the
  single-part faults of the safety chain.
- Link protocol 4.44: board 4, the rsn9 carrier, serves POWER (0x43) with
  13 registers and drives its servo rail through the rail controller of
  `shared/rsn9`: `RAIL_MV` (800 to 8400mV), the controller's `STATE` and
  `REASON`, VIN, RAIL, the F8 heartbeat pause request `HB_PAUSE` and the
  start-up tests' `CHECK`. The first rail start runs F7, F8, F9a, F9b and a
  port-switch check at 5.0V; a controller failure trips POWER (`TRIPPED`
  bit 12) and makes the bench SAFE. The servo node reads the 13 registers
  from a board 4 every 10ms, pauses IO21 on the request (500ms at most)
  and drives IO21 and IO14 at PAD_DRIVER 3. The rsn9 console image enables the
  watchdog and carries `rsn9 status`, `scan`, `adc`, `rail`, `port` and
  `test` ([The rsn9 carrier's bring-up](docs/BenchConsole.md#the-rsn9-carriers-bring-up)).
- Board 4, the rsn9 carrier, runs SENSE on I2C0 (SDA GPIO 4, SCL GPIO 1):
  the SENSE pages show the 9 port currents from the three INA3221s and the
  J826 module's INA228, as on board 3. The rail controller's transactions
  on I2C0 go through core 1's I2C queue ahead of SENSE's, waited for at
  most 2,500us. SENSE reads the INA3221s' shunt and bus registers only and
  writes nothing to them; their set-up is the rail controller's
  ([Parts another master sets up](docs/LinkSensors.md#parts-another-master-sets-up)).
- KST, Hitec, ESC wire and YGE sessions on board 4: the output's supply is
  the rail controller's converter through the output's port switch, at
  `RAIL_MV` (800 to 8400mV). An ON from `RAIL` 0 starts the rail with its
  start-up tests before any port, and is refused while the controller
  cannot start, with its reason in `REASON`. The controller reads each
  idle port's switched side every 50ms: a port at 500mV or more (a BEC)
  and a port the port check found no switch on (`PORT NOT FOUND`, 24) are
  refused for CONNECT, OPEN and an ON. The session's current limit is not
  applied; IOUT_LIMIT and the port's 4.0A critical limit stand
  ([POWER on board 4](docs/Link.md#power-on-board-4)).
- The I2C pin pair rule takes any SDA and SCL of one I2C block, (GPIO / 2)
  mod 2, an even SDA and an odd SCL, GPIO 0 to 47: the SENSE page, the
  I2C queue driver and the TPS55285 target driver. GPIO 16 and 17 stays
  the default.
- `hardware/mechanical/models/parts/extra_2m.step`: an aerobatic model
  aircraft of the Extra 300 type, 2000mm span and 1981mm long, with its
  control surfaces on their hinge lines, 5 servos, arms, horns, pushrods
  and pull-pull cables, a 12S electric drive and the landing gear; 315
  solids. Renders `renders/parts/extra_2m.png` and 9 views
  `extra_2m_{top,side,front,iso,inside,aileron,elevator,rudder,deflected}.png`.
- The C6-1.47 node's ANGLE SETUP offers ORIENTATION: PORTRAIT (the
  default), USB-C LEFT or USB-C RIGHT. Landscape turns the screen to
  320 x 172 through the JD9853's MADCTL (0x60, 0xA0), the window's
  34-column offset moved to the rows, and turns the touch's points with
  it. The boot screen, the ANGLE home and the popups turn; SETUP and
  CALIBRATE draw upright. The value is kept in NVS ("node",
  "turn"); a stored value out of range reads as PORTRAIT. The POWER role
  and the 1.85 stay in portrait. The landscape faces are in
  `docs/img/c6land-*.png` ([Orientation](https://github.com/subtilitas/rcbench/blob/v0.24.1-rc6/docs/Nodes-c6147.md#orientation)).
- SETUP > IOMCU, an eighth tile: a 2s hold installs the logic analyser
  image for the board the IOmcu reports, through the IOmcu update, and a
  2s hold puts the normal image back. The panel carries
  `rcbench-iomcu-la` and `rcbench-iomcu-rbmod-la`, 65,404B each; the
  panel image is 4,982,640B, 3,143,824B under its 8,126,464B slot. Under
  the logic analyser image the poll reads LA_CTL in place of the bench
  page, MOTOR & ESC, SERVO, OUTPUTS, SUPPLY and the instruments stay shut
  with a notice, and the band's mode chip reads `LA`. IOMCU arms one pin
  in edge mode or raw mode at 1MHz (a tap), stops on the press, and SAVE
  TO CARD fetches the capture into PSRAM, 15ms a control pass, resuming
  after a lost link, and writes `BENCH/LA/LAnnn.SR` and a `LAnnn.TXT`
  sidecar from the task `lasave` with the ROM's deflate. The console
  build's `la get` does the same
  ([The panel](docs/LogicAnalyser.md#the-panel)).
- `shared/la_sr` writes a logic analyser (LA) capture as a sigrok session
  file (`.sr`, srzip version 2): `version`, `metadata` with the sample
  rate and 1 to 8 named probes, and the samples at 1 byte each in
  `logic-1-N` chunks of 4MiB, deflated through a compressor callback or
  stored. Input is 1 byte a sample, 4 bits a sample, or edges with their
  tick stamps expanded at a tick divisor. A capture holds at most 64MiB
  of samples; `la_sr_edge_divisor()` picks the smallest divisor of the
  tick rate that fits it and keeps every edge on a sample of its own.
- The bench logic analyser's core, `protocols/la/`, in the host suite: the
  check of a capture request against the pin tables of the three IOmcu
  boards (1 to 4 pins, a span of at most 8 pins, raw dividers 6 to
  65,535, buffer capacity), the edge and raw capture formats in
  `la_fmt.h`, the trigger over an edge stream and an 8N1 UART pattern
  decoder. A pin the bench holds is watched, not refused. No firmware
  image runs a capture
  ([The bench logic analyser](docs/LogicAnalyser.md)).
- The bench logic analyser's PIO programs in `protocols/la/rp2350/`:
  `la_edge` (9 words) pushes the span at the start and after every change,
  read every 2 cycles (13.3ns at 150MHz); `la_raw4` and `la_raw8` (8 words
  each) sample a span at 150MHz / n, n from 6 to 65,535, packed 4 or 8
  bits a sample. Entry points `high`, `low` and (raw) `edge` wait for the
  trigger in the program. `test_la_pio` runs them in a model of the state
  machine; the LA images of boards 1 and 2 hold pioasm's words to its
  fixtures. Edge stamps stay at 1us: in the model a DMA chain of up to 32
  cycles keeps a stamp within 1 tick, while at 83.3ns a 16-cycle chain
  already puts it 2 ticks late. `tools/pio_budget.py` places each LA mode
  alone in the LA image of boards 1 and 2
  ([PIO programs](docs/LogicAnalyser.md#pio-programs)).
- The logic analyser image `rcbench-iomcu-la` (`rcbench-iomcu-rbmod-la`
  on the carrier), built beside the normal image of boards 1 and 2. It
  carries the link, the IOmcu update pages and the bench logic analyser,
  and no output, programming port, supply, sensor bus or phase tap. Its
  capture buffer is 408KiB: 83,558 edge events, or 835,584 raw samples of
  1 to 4 pins (384KiB in the console build). IDENTITY reports
  `LINK_CAP_LA_IMAGE` (bit 10) alone. The image's `.bin` is 65,404B. The
  normal images hold no LA code
  ([The LA image](docs/LogicAnalyser.md#the-la-image)).
- The LA's driver (`protocols/la/rp2350/la_cap.c`) loads its PIO
  programs into a block with room: edge mode through a staging ring of
  1,024 events and 2 chained DMA channels, raw mode through 1 channel. A
  capture arms with no update or trial image. It takes each selected pin
  as a plain input, checks it every pass and returns it as found; a pin
  with another function is watched and not touched. A non-zero ARM on
  CONTROL ends a capture at once and keeps its data; the link's failsafe
  leaves it running. The console build adds `la`, `la pins`, `la arm`,
  `la stop`, `la clear` and `la dump`
  ([Console commands](docs/LogicAnalyser.md#console-commands)).
  `test_la_console` runs the session and the words against a model of the
  pins, the bank and the engine.
- Link protocol 4.43: the pages LA_CTL (0x46) and LA_DATA (0x47) of the
  bench logic analyser, served by the LA image only; the normal images
  refuse both with BAD_PAGE. LA_CTL reports the
  capture in 22 registers (state, format, span, mask, rate, count,
  trigger, length, CRC-32, 62-byte blocks, number) and takes ARM, STOP and
  CLEAR as a numbered command; ARM carries the request in 16 staged
  registers with a CRC and is refused while an ARM is asked on CONTROL or
  an update holds the IOmcu. An ARM ends a capture and keeps its data. LA_DATA serves the capture 62
  bytes a block. The panel's fetch (`la_xfer.c`) asks a lost block again
  up to 4 times, carries on from the last good block, and checks the
  whole against the CRC-32. In the LA image the pages run on the
  session of `la_hw.c` (`la_page_run.c`), and a capture reads DONE once
  its CRC-32 is known
  ([The logic analyser pages](docs/Link.md#the-logic-analyser-pages)).
- The Android app's privacy policy, `privacy/index.html`, in English and
  German, published by `pages.yml` at `/rcbench/privacy/`.
  `tools/check_privacy_page.py` refuses a script, a stylesheet, an image,
  a form, an event handler and any link other than the page's anchors,
  the contact address and the GitHub privacy statement.

### Changed

- The round node (Waveshare ESP32-S3-Touch-LCD-1.85) shows the panel's
  menu style: a band with the tag and the link and battery, reading cards
  on the POWER and ANGLE homes, MAX/MIN with RESET PEAKS, a SETUP hub of
  4 tiles per role, lists with the value at the right, popup lists, the
  panel's keypad and a 3-page keyboard, CALIBRATE's step screens with BACK
  and NEXT, UNSAVED CHANGES, and the power latch's messages as popups with
  OFF and KEEP ON. Every target is 56px (7.3mm) or more, every text and
  target inside radius 174. Taps act on the target under the finger; the
  touch zones, detents and holds are gone from the 1.85. ZERO is a tap.
  The power latch takes a tapped OFF or KEEP ON (`ncore_latch_in_t`'s
  `pick`). The screens are in `firmware/node/main/node_bui*.c` and the
  parts in `shared/dial/nui*.c`; the images in `docs/img/rnode-*.png`.
- The C6-1.47 node (Waveshare ESP32-C6-Touch-LCD-1.47) shows the same
  screens on its 172 x 320 frame: every target 70px (7.2mm) or more, the
  band's name across the glass and BACK as the strip's first button,
  `-` and `+` with hold-repeat for SHUNT and LENGTH, `<` `>` `-` `+` for
  NAME. ORIENTATION turns the boot screen, the ANGLE home and the popups
  to 320 x 172; SETUP and CALIBRATE draw upright. The touch zones, the
  rectangle's faces (`dkr_draw.c`, `dkr_land.c`, `dial_rtouch.c`) and the
  round faces' scenes and state (`node_rmeter.c`, most of `node_rface.c`
  and `node_aface.c`) are gone. The images in `docs/img/c6node-*.png`
  and `docs/img/c6land-*.png`.
- The touch nodes' screens send only the boxes that changed
  (`nui_dirty()`, `nui_draw_rect()`), and the ANGLE home redraws its
  readings with every angle frame, 50 times a second: at most 97,352 bytes
  (4.9ms on the 1.85's QSPI bus at 40MHz), 53,584 bytes upright and
  50,832 bytes turned (10.7ms and 10.2ms on the C6-1.47's SPI bus at
  40MHz) per 20ms tick. A pressed look and new readings in the same tick
  go in two ticks, the press first (`nui_dirty_tick()`). A new screen, or
  one whose items came or went, is drawn and sent whole.
- The ANGLE home's hinge band changes only 0.01g past its threshold: OK
  goes under 0.86g and comes back at 0.88g, TOO STEEP comes under 0.49g
  and goes at 0.51g. A q that wanders across 0.87g or 0.50g keeps the
  band, its lines and the partial redraw.

### Fixed

- A YGE write holds the panel's OFF of the session's supply as a KST,
  Hitec or ESC wire write does: on boards 1 and 2 (MAIN BENCH) and on
  board 3 the SUPPLY page's OUTPUT 0 waits for the write's end, 10000ms
  at most, and on board 3 so do POWER's `RAIL` 0 and the cleared
  `PORT_WANT` bit of the session's output. The ESC keeps its supply
  through the write.
- On board 3 (remote servo node) an ESC wire or YGE ENTER with switched
  power on a throttle output reaches `READY`: the output the session holds
  as its target is no throttle to the rail's rules, the POWER page's
  writes and the per-pass throttle hold while it is held. Every other
  throttle output keeps the interlock. The target is the session's own
  pin, also in STOPPING and `NOT_BACK`: on boards 3 and 4 a pin another
  page asks for meanwhile, such as a refused KST ENTER's, does not become
  the session's output.
- On board 3 the panel's POWER write that would switch on a port whose
  `BEC` bit is set (a new `PORT_WANT` bit with `RAIL` 1, or `RAIL` 1 with
  the bit kept; without the switches `RAIL` 1 with any `BEC` bit) is
  refused with BAD_VALUE.
- MORE > COMPARE in LOGS lists a run log renamed on a computer or in FILES
  (`MYTEST.CSV`) in the choice list of every kind. Two renamed files, or a
  renamed one and an original, compare; a renamed file of another kind is
  listed and refused by its header with `holds another kind of run`. A file
  named as another kind stays unlisted.
- OPEN in FILES on a CSV file in a folder made with NEW, such as
  `Meine Logs` or `USER/LOGS/Sommer`, opens it in LOGS, read from that
  folder on the USER tab: a run file the bench wrote in the plot, any other
  CSV in the import view. A folder whose path takes 32 characters or more
  keeps the CSV in the text viewer.

## 0.24.0-rc3 - 2026-12-08

0.24.0-rc3 is the third release candidate of 0.24.0. A release
candidate is a testing release whatever its minor number: GitHub
publishes it as a pre-release and does not mark it as latest, and
RELEASES: STABLE never offers it. It runs on the ESP32-P4 panel, as
0.24.0-rc2 does; an ESP32-S3 panel stays on the 0.22 line and is not
offered it.

The servo test, the LIMIT RUN, RUDDER, RUDDER AUTO and LIVE read an
angle node, the Waveshare 1.85 or the C6-1.47 in the ANGLE role, as
ANGLE SOURCE NODE, and their READY rows name the node's state. SETUP >
WIRELESS sets a node's role from NODE ROLE. UPDATES names the 1.85 and
the C6-1.47 node on the power node's row. The C6-1.47 node turns its
IMU's axes into the node frame, so it reads a deflection with the 1.85's
sign and axis. A case for the C6-1.47 is added.

The panel image with both IOmcu images is 4,814,944 bytes,
3,311,520 bytes (40.7%) under its slot of 8,126,464. The link
protocol stays 4.42, the C6 radio's esp_hosted 2.13.0. The assets are
`rcbench-panel-p4-v0.24.0-rc3.zip`, `rcbench-panel-p4-v0.24.0-rc3.bin`,
`rcbench-iomcu-v0.24.0-rc3.zip`, `rcbench-iomcu-rbmod-v0.24.0-rc3.zip`,
`rcbench-c6-2.13.0.bin`, `rcbench-c6-merged-2.13.0.bin`,
`rcbench-node-pwr-0.24.0-rc3.bin`, `rcbench-node-pwr-merged-0.24.0-rc3.bin`,
`rcbench-node-bal-0.24.0-rc3.bin`, `rcbench-node-bal-merged-0.24.0-rc3.bin`,
`rcbench-node-display-0.24.0-rc3.bin`,
`rcbench-node-display-merged-0.24.0-rc3.bin`,
`rcbench-node-c6147-0.24.0-rc3.bin`,
`rcbench-node-c6147-merged-0.24.0-rc3.bin`,
`rcbench-node-ws185-0.24.0-rc3.bin`,
`rcbench-node-ws185-merged-0.24.0-rc3.bin`,
`rcbench-node-srv-merged-0.24.0-rc3.bin`, `rcbench-dial-0.24.0-rc3.bin`,
`rcbench-dial-merged-0.24.0-rc3.bin`, `rcbench-dial-k518-0.24.0-rc3.bin`,
`rcbench-dial-k518-merged-0.24.0-rc3.bin`, a `.sig` beside each of these
18 `.bin` files, the printer files' bundle
`rcbench-printers-v0.24.0-rc3.txt` with its `.sig`, and `SHA256SUMS`,
which lists the ZIP archives, the `.bin` files and the bundle and no
signature. After the publish, `release.yml` starts `pages.yml` on `main`,
which copies the merged images and their signatures to the web flasher.

A bench on 0.23.18 or older set to RELEASES: TESTING is not offered
0.24.0-rc3. Its check refuses the whole release list while a tag of the
form `-rcN` is among the 5 newest releases and shows `Unexpected response
from GitHub.` and `The version text has an invalid format.`. Load
0.24.0-rc3 on such a bench once by hand: `rcbench-panel-p4-v0.24.0-rc3.bin`
and its `.sig` uploaded on the Wi-Fi page, or the
[web flasher](flasher/README.md) over USB. A bench on 0.24.0-rc1 or
0.24.0-rc2 set to TESTING is offered 0.24.0-rc3. With RELEASES: STABLE the
check reads `releases/latest`, which names 0.22.1, and offers nothing.
At link-up the panel offers to update the IOmcu over CAN (Controller
Area Network) when the IOmcu runs a different build.

The IOmcu, the nodes and the Dial report MAJOR.MINOR.PATCH without the
rc: a Dial or node on 0.24.0-rc1 or 0.24.0-rc2 reports 0.24.0, the
version of this release's images, and UPDATES marks its step current.
HOLD 2s TO REINSTALL on SINGLE UPDATES sends this release's image.
UPDATES has no row for a node in the ANGLE role: a 1.85 or C6-1.47 node
on 0.24.0-rc2 takes this release's image, with the axis map and the
`LAY THE HINGE LEVEL` hint, after NODE ROLE switches it to POWER, from
the POWER NODE row's HOLD 2s TO REINSTALL, or from the
[web flasher](flasher/README.md). A C6-1.47 node then refuses the
calibration it saved on 0.24.0-rc2 (record version 1, in the chip's
axes) and shows `NOT CALIBRATED` until CALIBRATE runs again; the 1.85
keeps its calibration. A node that keeps its role, a pack on the power
node's XT60 or a firmware update running, refuses ROLE on its console
only: the panel's entries stay as they are and the band shows no
refusal. The C6 image of this release holds 6 links under the same
esp_hosted 2.13.0 as 0.24.0-rc2's; a C6 on the 5-link image of
0.24.0-rc1 gets it with HOLD 2s TO REINSTALL THE C6 RADIO. The servo
node takes no update from a panel; the release carries its merged image
only, for the web flasher. To set up a new bench, load both boards over
USB as [First run, §1](docs/FirstRun.md#1-flash-both-boards) describes,
or with the [web flasher](flasher/README.md).

The entries below cover the 9 pull requests merged since v0.24.0-rc2:
#1099 to #1107.

### Added

- `hardware/mechanical/models/casing/c6lcd147_case.step`, `.stl`,
  `c6lcd147_clip.step`, `.stl` and `c6lcd147_light_pipe.step`, `.stl` with
  their renders: a one-piece PETG case for the Waveshare
  ESP32-C6-Touch-LCD-1.47 with the 200mAh cell 601040, 30.1 x 50.0 x
  18.3mm, board screwed from the bottom with 4 M2 x 6 countersunk screws
  into its standoffs, flexures for BOOT and RST, USB-C window, 2 L-shaped
  light pipes for the LEDs CHG and PWR, and a clip for control surfaces 2
  to 6mm thick on one M3 screw and 2 pyramids
  ([Mechanical parts](hardware/mechanical/README.md)).
- `hardware/mechanical/models/parts/lipo_601040_200mah.step` and its
  render: the cell 601040 (RmtcBal, 200mAh), 10.0 x 40.0 x 6.0mm from its
  type number, not measured.
- ANGLE SOURCE NODE: the servo test, the LIMIT RUN, RUDDER, RUDDER AUTO and
  LIVE read the angle node (the Waveshare 1.85 or the C6-1.47 in the ANGLE
  role) as their angle source: ANGLE SOURCE in SETUP > WIRELESS > IMU
  offers NODE beside AS5600 and IMU. Each frame goes
  through an IMU model of the node's own: filter, still time, rate and the
  300ms stale time are the BWT901CL's code. SETUP > WIRELESS > ANGLE NODE
  adds NODE AXIS (X or Y), NODE SIGN, NODE FILTER (1 to 50), NODE SETTLING
  TIME (0.5 to 10.0s, default 0.5s) and NODE PRECISION (0.05 to 1.00°,
  default 0.10°), keys `nod_axis`, `nod_sign`, `nod_filter`,
  `nod_settle_s` and `nod_prec`. Reports and CSV files name the source
  `NODE X+`; a run ends with `NODE not answering` after 300ms without a
  reading and with `NODE dropped out twice in 10s`, both errors. LIVE's
  ZERO with ANGLE SOURCE NODE takes the node's zero and writes
  `RCNODE_OP_ZERO`, so the node's screen reads 0.0°. A zero on the node is
  never saved.
- The ANGLE SOURCE list holds the angle nodes of the last node scan, the
  bound node and SEARCH FOR NODE while ANGLE NODE is ON; a pick binds the
  node and sets ANGLE SOURCE NODE. With ANGLE SOURCE NODE the READY rows
  ANGLE show `NODE NOT LINKED`, `HINGE TOO STEEP`, `NODE NOT CALIBRATED`
  and `NODE BATTERY LOW`. RUDDER AUTO refuses ARM + START on the first
  three, TEST and LIMIT RUN on `HINGE TOO STEEP`; RUDDER shows each in
  amber.
- SETUP > WIRELESS: NODE ROLE on the POWER NODE, BALANCE NODE and ANGLE
  NODE entries. A tap lists the roles the node's image runs (C6-Zero: power,
  balance; 1.85 and C6-1.47: power, angle) while SAFE; a pick writes ROLE,
  the node restarts in the role, and the panel moves its bind to that
  role's entry.
- `tools/c6_image.py device node-ws185` checks the 1.85 node's
  application image: ESP32-S3, project `rcbench-node`, update kind 6, no
  balance role text, inside the slot of 1,572,864 bytes. `node.yml`,
  `ci.yml` and `release.yml` run it; `test/tools/test_release_assets.py`
  requires `release.yml` to run `c6_image.py device <role>` for every
  image of `devimg.c` except the C6 radio's. `docs/Nodes.md` adds the
  section The round node (boards 3 and 4, update kinds 6 and 7, release
  files); the web flasher's Done text after a 1.85 node write names ANGLE
  NODE and POWER NODE.
- `docs/Nodes-core.md` and its German twin: the node core's two halves
  (`firmware/nodecore`, `shared/ncore`), the six boards with display,
  touch, cell read and latch, the role table and the rules of a role
  change, the tests and baselines, and the steps to add a board. Nodes,
  Dial and Building link to it.

### Fixed

- UPDATES names the Waveshare nodes on the power node's row: `1.85 NODE
  FIRMWARE` and `C6-1.47 NODE FIRMWARE` in the heading, `1.85 node:` and
  `C6-1.47 node:` in the version line, `1.85 NODE` and `C6-1.47 NODE` as
  the step, and `1.85 node` and `C6-1.47 node` in the band's lines, by the
  board byte of the node's INFO.
- The ANGLE face of a calibrated node with a steep hinge (q 0.50g to 0.87g)
  shows `LAY THE HINGE LEVEL` in amber as its first hint in place of a green
  `HINGE OK` under the amber `HINGE STEEP` line.
- C6-1.47 node: the QMI8658's axes are turned into the node frame before
  the calibration (`NC_IMU_AXIS_X/Y/Z` in the board header: node X = chip
  -Y, node Y = chip X, node Z = chip Z; the 1.85's map is the identity),
  and `NC_ANG_SIGN` -1 negates both hinge angles, so the C6-1.47 in its
  clip reads a deflection with the 1.85's sign and on the same axis. A
  `_Static_assert` stops the build on a map that is not a proper
  rotation. The calibration record moves to version 2 (node frame); the
  C6-1.47 refuses a version 1 record. CALIBRATE's steps 5 and 6 read
  RIGHT EDGE UP and LEFT EDGE UP on the C6-1.47, whose USB-C is at the
  top (`NC_CAL_EDGE_SWAP`). `docs/Nodes-c6147.md` section IMU axes.

## 0.24.0-rc2 - 2026-12-07

0.24.0-rc2 is the second release candidate of 0.24.0. A release
candidate is a testing release whatever its minor number: GitHub
publishes it as a pre-release and does not mark it as latest, and
RELEASES: STABLE never offers it. It runs on the ESP32-P4 panel, as
0.24.0-rc1 does; an ESP32-S3 panel stays on the 0.22 line and is not
offered it.

The nodes and the Dial run on one node core: display, touch, cell and
latch, settings records, console and the Bluetooth LE peripheral. A C6
node picks its role, power or balance, at the start from either C6
image; the panel sends ROLE. The panel runs the power, balance and angle
nodes through one rcnode central. Two node boards are added: the
Waveshare ESP32-S3-Touch-LCD-1.85, a round node in the POWER or ANGLE
role, and the Waveshare ESP32-C6-Touch-LCD-1.47, in the ANGLE or POWER
role. SETUP > WIRELESS > ANGLE NODE binds an angle node and shows its
angles about X and Y in 0.01° steps. The balance node runs on an ADXL345
when one answers on SPI, and MOTOR & ESC > BALANCE adds 3 RUNS for a
two-blade propeller without an index. The panel and the C6 radio hold 6
Bluetooth LE connections. The web flasher lists 13 boards, the K518, the
servo node, the 1.85 node and the C6-1.47 node among them. The rpbb
converter firmware is added: control core, loops, fault policy, I2C
targets and limit DAC (digital-to-analogue converter).

The panel image with both IOmcu images is 4,803,104 bytes,
3,323,360 bytes (40.9%) under its slot of 8,126,464. The link
protocol stays 4.42, the C6 radio's esp_hosted 2.13.0. The assets are
`rcbench-panel-p4-v0.24.0-rc2.zip`, `rcbench-panel-p4-v0.24.0-rc2.bin`,
`rcbench-iomcu-v0.24.0-rc2.zip`, `rcbench-iomcu-rbmod-v0.24.0-rc2.zip`,
`rcbench-c6-2.13.0.bin`, `rcbench-c6-merged-2.13.0.bin`,
`rcbench-node-pwr-0.24.0-rc2.bin`, `rcbench-node-pwr-merged-0.24.0-rc2.bin`,
`rcbench-node-bal-0.24.0-rc2.bin`, `rcbench-node-bal-merged-0.24.0-rc2.bin`,
`rcbench-node-display-0.24.0-rc2.bin`,
`rcbench-node-display-merged-0.24.0-rc2.bin`,
`rcbench-node-c6147-0.24.0-rc2.bin`,
`rcbench-node-c6147-merged-0.24.0-rc2.bin`,
`rcbench-node-ws185-0.24.0-rc2.bin`,
`rcbench-node-ws185-merged-0.24.0-rc2.bin`,
`rcbench-node-srv-merged-0.24.0-rc2.bin`, `rcbench-dial-0.24.0-rc2.bin`,
`rcbench-dial-merged-0.24.0-rc2.bin`, `rcbench-dial-k518-0.24.0-rc2.bin`,
`rcbench-dial-k518-merged-0.24.0-rc2.bin`, a `.sig` beside each of these
18 `.bin` files, the printer files' bundle
`rcbench-printers-v0.24.0-rc2.txt` with its `.sig`, and `SHA256SUMS`,
which lists the ZIP archives, the `.bin` files and the bundle and no
signature. After the publish, `release.yml` starts `pages.yml` on `main`,
which copies the merged images and their signatures to the web flasher.

A bench on 0.23.18 or older set to RELEASES: TESTING is not offered
0.24.0-rc2. Its check refuses the whole release list while a tag of the
form `-rcN` is among the 5 newest releases and shows `Unexpected response
from GitHub.` and `The version text has an invalid format.`. Load
0.24.0-rc2 on such a bench once by hand: `rcbench-panel-p4-v0.24.0-rc2.bin`
and its `.sig` uploaded on the Wi-Fi page, or the
[web flasher](flasher/README.md) over USB. A bench on 0.24.0-rc1 set to
TESTING is offered 0.24.0-rc2. With RELEASES: STABLE the check reads
`releases/latest`, which names 0.22.1, and offers nothing. At link-up the
panel offers to update the IOmcu over CAN (Controller Area Network) when
the IOmcu runs a different build.

The IOmcu, the nodes and the Dial report MAJOR.MINOR.PATCH without the
rc: a Dial or node on 0.24.0-rc1 reports 0.24.0, the version
of this release's images, and UPDATES marks its step current. HOLD 2s TO
REINSTALL on SINGLE UPDATES sends this release's image. The C6 image of
this release holds 6 links under the same esp_hosted 2.13.0; a C6 on the
5-link image of 0.24.0-rc1 gets it with HOLD 2s TO REINSTALL THE C6 RADIO.
The servo node takes no update from a panel; the release carries its
merged image only, for the web flasher. To set up a new bench, load both boards over USB as
[First run, §1](docs/FirstRun.md#1-flash-both-boards) describes, or with
the [web flasher](flasher/README.md).

The entries below cover the 44 pull requests merged since v0.24.0-rc1:
#1054 to #1097.

### Added

- `release.yml` publishes the application images of the 1.85 node
  (`rcbench-node-ws185-<version>.bin`) and of the K518
  (`rcbench-dial-k518-<version>.bin`) with their `.sig` files, so
  `SHA256SUMS` lists the files `shared/devupd/devimg.c` names for their
  update; the POWER NODE FIRMWARE row sends the 1.85 node's, no row of
  UPDATES sends the K518's yet.
  `test/tools/test_release_assets.py` holds every image of `devimg.c`
  to a copy in the Package step.
- Node core (`firmware/nodecore`, `shared/ncore`), shared by the node and
  the Dial firmware: one header per board (`nc_board_*.h`: C6-Zero,
  ES3C28P, M5 Dial, K518, 1.85, C6-1.47) with pins, display, touch, latch,
  cell divider and update kind; one display interface (`nc_lcd`) over the
  ILI9341, GC9A01 and ST77916 drivers; the FT5x06 and CST816 touch
  decoders (`shared/touch`); the sleep and switch-off policy and the cell
  read (`ncore_policy`, `nc_power`: 120,000ms idle, off at 3.30V three
  readings in a row, 3.00V during an update); settings records over NVS
  (non-volatile storage) and the console base (`ncore_store`, `nc_nvs`,
  `nc_console`); the NimBLE peripheral base (`nc_ble`). The wire bytes of
  every rcnode and dialknob packet are frozen in `test_rcnode_golden` and
  `test_dialknob_golden`; `tools/image_facts.py --check` holds each
  image's project, chip, update kind, partitions, console commands and
  NVS keys, run by `node.yml` and `dial.yml`.
- Node roles from one table (`ncore_role`, `node_roles.c`): the stored
  role when the image offers it, else the image's default. Both C6-Zero
  images carry the power and the balance role. `RCNODE_OP_ROLE` (0x0C)
  from the panel and the console's `role pwr` / `role bal` write the role
  and restart the node 200ms later; a change is refused while the role is
  busy or an update runs. `RCNODE_T_CONFIG` carries the image's update
  kind in flag bits 4-7.
- The panel's rcnode central (`shared/ui/rnode_ctl.c`): scan by role,
  bind by address, INFO check, the node's own settings and the CONTROL
  write for every node role; the power and balance controllers are
  handlers on it, with their functions unchanged. `wireless_node.c` holds
  the pane frame both WIRELESS panes share. `nb_core.c` holds the balance
  session without a panel header.
- The 1.85 node: `RCNODE_ROLE_ANGLE` 4, `RCNODE_BOARD_WS185` 3,
  `RCNODE_T_ANG` (0x40, 20 bytes every 20ms: angles in 0.01° steps,
  qualities in 0.0001g steps, flags, sample count, die temperature),
  `RCNODE_OP_ZERO` (0x0D), `RCNODE_OP_LENGTH` (0x0E, 0 or 10-500mm),
  `RCNODE_ST_UNBIND`, update kind 6 (`rcbench-node-ws185-<version>.bin`).
  The board bring-up (`sdkconfig.ws185`, `nc_board_ws185.h`, TCA9554
  codec `shared/sense/tca9554.c`). The angle role reads the QMI8658 at
  0x6B (±2g, 250Hz, 9.1Hz low-pass, 16-sample FIFO), calibrates over 6
  faces held 2s each and keeps the calibration in NVS namespace `ang`.
  The latch (`ncore_latch`): PWR key short press for the backlight, 5s
  for the OFF choice, 10s to unbind; off under 3.30V three readings in a
  row; AUTO OFF 0/5/10/30min, DIM AFTER 0/10/30/60s. The round GUI draws
  the ANGLE, ZERO, CALIBRATE and ANGLE SETUP faces (`node_aface.c`); the
  panel sends LENGTH once per link and on each change, and unbinds on
  `RCNODE_ST_UNBIND`. `docs/Nodes-round.md`, `tools/render_rnode.py`.
- The round GUI takes scenes a node builds: `dk518_render_scene()`,
  scene-only builders in `dial_scene.c`, a signed arc ring, and touch
  zones for round touch boards (`dial_rtouch.c`: left and right third a
  detent, held a detent at 500ms then every 150ms; middle PRESS, HOLD at
  1,000ms).
- ADXL345 balance node: `vibe_three_solve()` for 3 runs on a two-blade
  propeller without an index (bare, a strip on blade A, the same strip on
  blade B); the ADXL345 codec (`shared/sense/adxl345.c`, ±16g, 3,200Hz,
  stream FIFO with watermark 16); the digital path (`vibe_clock`,
  `vibe_peak`, `vibe_dig`: the 1x from a 2,048-point Hann-windowed FFT,
  1.5625Hz a bin). The balance role runs on an ADXL345 when DEVID 0xE5
  answers on SPI2 (GPIO22 CS, GPIO18 SCLK, GPIO19 MOSI, GPIO21 MISO, INT1
  on GPIO14), else on the analogue path. MOTOR & ESC > BALANCE: 3 RUNS at
  BLADES 2, each run the mean of 8 reports, result `ADD 1.23g ON BLADE B
  (2.5x)`; refusals `BELOW TARGET`, `STRIP TOO LIGHT`, `RUNS DISAGREE`,
  `NOT BASELINE RPM` (over 2% off the bare run). `docs/Nodes-adxl345.md`,
  `docs/Balance.md`.

- `hardware/mechanical/models/pcb/esp32_c6_lcd_147.step` and its 2
  renders: the Waveshare ESP32-C6-Touch-LCD-1.47, a 1.47" display board
  in a frame 44.50 x 24.55mm, 10.60mm over all, measured from Waveshare's
  STEP file, with the print of the back
  ([Mechanical parts](hardware/mechanical/README.md)).
- The web flasher lists the C6-1.47 node (`node-c6147`, ESP32-C6,
  `rcbench-node-c6147-merged-<version>.bin` at 0x0, update kind 7) with its
  connect hint (USB-C socket, BOOT on GPIO9, RST), its next-step line and
  its installed-firmware name; the Check step tells it from the power node
  (2) and the balance node (3) by the role record, which it carries from
  its first build. `tools/flash_manifest.py` writes its row from a release's
  merged image and holds it to the ESP32-C6. The page lists 13 boards in
  Advanced.
- The node image for the Waveshare ESP32-C6-Touch-LCD-1.47
  (`sdkconfig.c6147`, `rcbench-node-c6147-<version>.bin`, update kind 7,
  INFO board 4): the angle role (the default) or the power role on an
  ESP32-C6FH8 with a 172 x 320 JD9853 display, an AXS5106L touch
  controller at 0x63 and a QMI8658 at 0x6B on one I2C bus (GPIO18,
  GPIO19), the cell on GPIO0 through a divider of 3, the BOOT key (GPIO9)
  as the latch's key. The off is deep sleep; the RST key starts the node.
  Before it the QMI8658 is powered down (`qmi8658_power_down()`: CTRL7 0,
  CTRL1 sensorDisable), the JD9853 gets DISPOFF and SLPIN, and the
  backlight pin and the touch reset are held low.
  The round node's faces are drawn for the rectangle
  (`shared/dial/dkr_draw.c`): every ring follows the display's rounded
  outline (R56px, `shared/gfx/gfx_rrect.c`) from the top center
  clockwise; the angle ring takes half the path per side. The panel's
  angle node takes INFO of board 4. `docs/Nodes-c6147.md`.

- SETUP > WIRELESS > ANGLE NODE: the panel binds the angle node (role 4,
  board 3, the ESP32-S3-Touch-LCD-1.85) over Bluetooth LE and shows its
  angles about X and Y from the zero in 0.01° steps with the hinge
  quality q, `STEEP` under 0.50g, its cell, CALIBRATED or NOT CALIBRATED,
  ZERO (also written to the node as `RCNODE_OP_ZERO`) and CLEAR ZERO.
  `shared/ui/ang_node.c` is the angle role's handler on `rnode_ctl`:
  INFO of another role, protocol or board takes no frame, a frame older
  than 300ms is stale, CONTROL writes go 250ms apart. A ZERO the node
  refuses (a node built before ZERO answers ATT error 0x13) is final on
  that link: the panel's zero stays and the band reads
  `ZERO NEEDS NEWER NODE FIRMWARE: THE ZERO IS THE PANEL'S ONLY`; one
  that times out goes again, 3 writes in all. Settings `nod_en`,
  `nod_ble`, `nod_name`; the hub holds 7 clients, the angle node's owner
  is 6. No run reads the angles yet.
- The panel's NimBLE host and the C6 radio image hold 6 Bluetooth LE
  connections (`CONFIG_BT_NIMBLE_MAX_CONNECTIONS=6`,
  `CONFIG_BT_LE_MAX_CONNECTIONS=6`, about 1kB more of the C6's DRAM): the
  IMU, the Dial, the power, balance and angle nodes, and 1 spare for the
  label printer or a device update. `CONFIG_BT_NIMBLE_GATT_MAX_PROCS` is
  12, 720 bytes of PSRAM. A C6 image built for 5 links refuses the sixth
  (HCI 0x09); HOLD 2s TO REINSTALL THE C6 RADIO installs the 6-link image.
- A print request whose connect the C6 radio refuses for want of a link
  (HCI 0x09 or 0x07, `BLEU_STATUS_CONN_LIMIT`, `BLEU_STATUS_MEM_CAP`)
  ends at once with `NO FREE RADIO CONNECTION` instead of
  `PRINTER NOT FOUND` after 10s.
- The round node's faces in the POWER role on the Waveshare
  ESP32-S3-Touch-LCD-1.85 (`firmware/node/main/node_rface.c`,
  `node_rdisp.c`): a boot face of 10s with SETUP offered, METER (volt,
  current, power, mAh, Wh, the hottest TMP1075, three rings), EXTREMES
  (highest and lowest, reset by a press), the node's own SETUP (ROLE,
  NAME one character at a time, INA228 ADDRESS, SHUNT, INA228 RANGE,
  LIGHT, I2C SCAN with the board's TCA9554, PCF85063 and QMI8658 named,
  SAVE) and the update face, drawn by `dk518_render_scene()`; the CST816
  read as touch zones; the TMP1075s and the LED strip on IO44 as on the
  display node. `DIAL_PILL_WORD` for a pill with the caller's word.
  `tools/render_rnode.py` with `docs/img/rnode-*.png`, page
  `docs/Nodes-round.md`, host suite `test_node_rface`.
- `hardware/mechanical/models/casing/lcd185_case.step`, `.stl` and
  `lcd185_clip.step`, `.stl` with their renders: a one-piece PETG case
  for the ESP32-S3-Touch-LCD-1.85 with a 1000mAh cell behind the board
  (59.6mm across, 21.3mm high), button flexures, and a separate clip for
  control surfaces 2 to 6mm thick, held by one M3 countersunk screw and
  located by 2 pyramids 4 x 4 x 1.6mm; and `lcd185_light_pipe.step`,
  `.stl`, the light pipe for the LEDs CHG and PWR. The flexures carry the
  letters P, B, R, 3.0mm high and 2.0mm wide. The board sits on columns
  7.0mm across with M2 counterbores 4.2mm across and 4.0mm deep for M2 x
  12 countersunk screws; a tunnel runs round the USB-C window. The cell
  is the 102642 (`models/parts/lipo_102642_1000mah.step`, 26.0 x 42.5 x
  10.0mm, the owner's figures, not measured), 0.5mm towards -x; the
  underside has a radius of 34.0mm and a flat bottom 52.3mm across.
- Angle maths of the ANGLE node, host suites only (accelerometer only):
  `shared/sense/qmi8658.c`, the QMI8658 IMU's register codec, its ±2g
  250Hz 9.1Hz-low-pass stream-FIFO set-up and the 6-byte FIFO sample
  parse (QMI8658C Rev 0.9, Tables 22, 26, 35, Section 8.1);
  `shared/bench/hinge.c`, the deflection about X (atan2(ay, az)) and Y
  (atan2(-ax, az)) with the quality q and the steep rule (q under 0.50g),
  the window mean, the wrap at ±180° and the 0.01°/0.0001g steps;
  `shared/bench/acc_cal.c`, the 6-position offset and scale solve, refused
  when a face's calibrated |g| is off 1.000g by more than 2%. Host suites
  `test_qmi8658`, `test_hinge`, `test_acc_cal`.
- `hardware/mechanical/models/pcb/pd_buck_weact_pdmini.step` and
  `models/parts/pd_buck_weact_pdmini_case.step` with their renders: the
  WeAct PD Power Mini V1 Buck part by part with its fitted output plug,
  the markings on its parts and its board print, and its case. `PD_Buck_WeAct_PDPowerMiniV1_61x40mm.step` in the KiCad
  library is now this board in its case, plug fitted (capacitors 7.2mm,
  inductor 4.7mm over the board; board underside 3.21mm over the
  carrier).
- rpbb converter firmware, control core (`firmware/rpbb/core`): the
  modulator of one 4-switch buck-boost converter at 401.07kHz. It selects
  buck, buck-boost or boost from the ratio of the measured stage-side
  output voltage (VOUT_PRE) to the input voltage, with hysteresis
  (0.90/0.86 and 1.14/1.10), maps the current loop's inductor voltage
  demand to both legs' duties without a step at a mode change, puts a
  200ns bootstrap refresh pulse on the passive leg every 8th period and
  dithers the 187-count compare values to 1/1024 count. Host suite
  `test_rpbb_mod`.
- `protocols/tps55285`: the register map of the TI TPS55285 buck-boost
  converter (SLVSI72A section 7): every field of registers 00h to 07h,
  reset values, write masks, and the scaling of VREF (45mV + code x
  0.5645mV), VOUT for the four internal feedback ratios and an external
  divider, the current limit (500mA to 6.35A), OCP delay, slew rate,
  switching frequency and cable compensation. Host-tested; no pin driver.
- `protocols/tps55285`: a register model of a TPS55285 as an I2C target.
  It takes START, byte, read and STOP events and the EN input, and gives
  the register image, the VREF in force and change flags. Multi-byte
  writes and reads move the address on; an undefined register address is
  NACKed; reading STATUS clears its flags and sets again those whose cause
  remains; EN low resets every register. Host-tested; no pin driver.
- rpbb control core, loops and setpoint generator: an average-current
  inner loop at 100kHz and a voltage outer loop at 50kHz on VOUT_PRE,
  with a 20Hz trim from the precision VOUT after the output filter; the
  output current demand is divided by 1 - DB, clamped at 0A with FPWM 0
  and at -1.0A with FPWM 1, and the inductor demand at 8.0A. The
  setpoint generator runs the 3.9ms soft start from the measured output,
  the four VOUT_SR slew rates, CDC, the OCP delay, the 15.0V and 6.35A
  ratings and the boost derating (5.625A x VIN / VOUT, 3A at 15V from
  8V). Host suites `test_rpbb_loop`, `test_rpbb_setpoint` and
  `test_rpbb_plant`, a plant simulator with the rpbb output LC filter.
- rpbb control core, fault policy: every fault latches both converters
  off and clears both MODE.OE bits until the host writes OE = 1 with no
  cause left; a braking overvoltage (VOUT_PRE above 115% with the current
  demand at its lower clamp) stops only that converter and resumes it
  below 112.7%. Trip lines count only once their levels are written; a
  core 1 heartbeat unchanged for 1ms stops the watchdog feed; every reset
  starts with both outputs off. Host suite `test_rpbb_fault`.
- rpbb firmware build (`firmware/rpbb`): a pico-sdk 2.3.0 image for the
  RP2354B with its board header and GPIO map. Before the clocks start it
  drives all four OE lines high (legs off), both output disconnects
  open, both discharges off, VBUS_EN off and the heartbeat low; the
  console on UART0 (J6, 115200 baud) lists every GPIO's level with
  `pins`. The build checks every pin function against the SDK's
  io_bank0.h; host suite `test_rpbb_pins` checks the map against the
  RP2350 function table, the modulator's PWM slices and the safe levels.
  CI job `rpbb`.
- `protocols/tps55285`: an I2C adapter that feeds the target model from
  the events of an RP2350 I2C block in target mode (received byte with
  its first-byte flag, read request, repeated START, STOP), and the
  RP2350 pin driver on both I2C blocks, each at its own address on one
  bus. The rpbb firmware answers as two TPS55285, converter 1 at 75h on
  I2C0 (GPIO16/17) and converter 2 at 74h on I2C1 (GPIO18/19); console
  command `regs` prints both register images. The RP2350 block ACKs an
  undefined register address and its bytes, which a TPS55285 NACKs; the
  model drops them and the driver counts them. Host suite
  `test_tps55285_i2c`.
- rpbb hardware layer (`firmware/rpbb/src`): PWM slice 0 (converter 1),
  slice 1 channel A and slice 5 channel B (converter 2, after the layout
  pin swap) at 401.07kHz in phase, each slice fed by a DMA channel from
  its converter's ring of compare words from the modulator; console RX
  on GPIO3 (UART aux), TRIP_V2 on GPIO42, DCON2 on GPIO33, ADC5 VOUT2,
  ADC6 NTC1, ADC7 NTC2; the RP2354B ADC converts at every PWM wrap from
  a 16-entry slot table (IL1, IL2 at 100.3kHz, VOUT1_PRE, VOUT2_PRE, VIN at
  50.1kHz, NTC1, NTC2 at 25.1kHz); a control tick on core 1 every
  9.973us takes the conversions, runs the fault policy and drives OE and
  DCON per output: DCON goes high 18ms before OE may go low, and any
  fault sets OE high and opens DCON in the same tick. Clamp current on an
  output (CLAMPk above 0.08A) disconnects that output and holds its legs
  off until CLAMPk is low and VOUT_PRE is below its trip level. A rising
  trip line
  sets all four OE lines high from an interrupt above the tick. The
  ADS131M08 on SPI1 runs from an 8.000MHz CLKIN on GPOUT2, starts with
  the SPI RESET command and is read by DMA on every DRDY with its frame
  CRC checked. Core 0 toggles the heartbeat line every 2ms and feeds a
  5ms watchdog only while the tick advances. The image runs from RAM.
  Console commands `meas`, `fault`, `dcon` and `pwm` (legs stay off).
  Host suites `test_rpbb_ads`, `test_rpbb_hwseq`, `test_rpbb_scale` and
  `test_rpbb_outsw`.

- `protocols/mcp4728`: the Microchip MCP4728 4-channel 12-bit DAC on
  I2C: Multi-Write bytes per channel (reference, gain, power-down, code),
  the 24-byte read-back parsed and checked for its channel order, code
  conversion; RP2350 bus driver: an I2C controller in standard mode on
  one PIO state machine (22 instructions). Host suite `test_mcp4728`.
- rpbb limit DAC: the MCP4728 at 60h on the PIO bus DSDA GPIO34 / DSCL
  GPIO35 (100kHz) holds ILIM1, VLIM1, ILIM2, VLIM2 with VDD (3.000V) as
  reference. ILIM = CC6905 zero + 44mV/A x the current trip, at most
  16.0A. VLIM = the firmware overvoltage threshold (115% of the target,
  at least 1.0V) + max(5%, 0.50V), at most 18.00V, so the always-latching
  hardware trip sits above the braking threshold; it rises at once with a
  rising target and falls only once VOUT_PRE is at or below the threshold
  of the lower target. A NAK on a write or read-back, or a read-back that
  differs, makes the next poll write all four channels again. Each change is
  written to all four channels and read back; only a matching read-back
  arms the trip lines and sets the clamp resume levels on core 1. Console
  commands `dac` and `ilim`. Host suite `test_rpbb_limits`.
- rpbb integration: the firmware runs both converters from their
  TPS55285 register images. Core 0 maps each image to its targets (VREF,
  INTFB, FB to the output voltage, capped at 15.0V; slew, CDC, current
  limit, OCP delay, FPWM, DISCHG), takes an I2C block off the bus and
  resets its registers while its EN input is low, turns each MODE.OE 0
  to 1 into a start request, sets the STATUS flags and NINT1 / NINT2, and
  holds a rising target and cable compensation back until the VLIM level
  read back covers the set value plus CDC at 6.35A; a start written with
  a new target waits for it, and each host OE 0 write is a stop even when
  a later OE 1 hides it.
  Core 1 runs every 9.973us: requests, fault policy, the output
  disconnect sequence, both converters' control steps (setpoint
  generator, loops, modulator) and the discharge lines. Host OE = 0 stops
  switching and keeps the output connected; a fault latches both
  converters and clears both OE bits, the DAC levels stay; a clamp event
  stops only its own output; with MODE.DISCHG a stopped output
  discharges by VLIM steps of 10mV to 0.1V from VOUT_PRE, each waiting
  for its CLAMPk high time x VOUT x 8.8A / 1.8W and never while CLAMPk is
  high, then DISCHk below 1.0V; a clamp run past 52.8mJ, 45J in one
  discharge or 10s of CLAMPk high opens DCON; CLAMPk high for 10s in a
  discharge opens DCON; an NTC below -30.0C counts as open and
  refuses the start or latches a running converter; a start with the
  output above the new target is taken at once and pulls it down (FPWM 1
  through the converter, otherwise by a braking stop and the clamp); three failed DAC
  read-backs in a row while running latch, one is retried. Each PIO bus
  wait of the MCP4728 driver ends after 300us. ADS131M08 frames older than
  1.99ms end the voltage trim. The console runs at most one command per
  main loop pass; `pwm` is refused while a converter runs. Console commands `status`,
  and `regs`, `meas`, `fault`, `dac` per converter. Host suites
  `test_rpbb_map`, `test_rpbb_ctl`, `test_rpbb_sup`, `test_rpbb_dis` and
  `test_rpbb_e2e`
  (both register models over I2C into two plant simulators).

### Changed

- `rcnode_adv_match()`, `rcnode_adv_maker_role()` and
  `rcnode_name_role()` give role 4 for the angle node's advertising and
  name `rcbench-ang-XXXX`; the scans for power and balance nodes count an
  angle node as hidden.
- rpbb fault policy: the +5V rail check is gone; the board has no +5V
  monitor (GPIO47 carries DCON2).
- Display node: the top-bar LED-strip chip reads `LICHT:PWR`, `LICHT:TEMP`
  or `LICHT:AUS` when the screen's language is German, matching the SETUP
  row LICHT. `nl_chip()` takes the language; `LICHT:TEMP` is 10
  characters, 60px at 6 x 12, the chip's width.
- Display node docs: rpn buffers the strip's data line (U403, TI
  SN74LV1T125DBVR on +5V_DISP, R410 330Ω). The levels, from the schematic
  and the TI data sheet, leave 1.2V to 1.3V of margin at the strip's
  input; they are not measured. The "level shift unknown" limitation is
  removed.
- `research/node-remote/feasibility.html` is removed; no page links to
  it.

## 0.24.0-rc1 - 2026-12-04

0.24.0-rc1 is the first release candidate of 0.24.0. A release candidate
is a testing release whatever its minor number: GitHub publishes it as a
pre-release and does not mark it as latest, and RELEASES: STABLE never
offers it. It runs on the ESP32-P4 panel, as 0.23.18 does; an ESP32-S3
panel stays on the 0.22 line and is not offered it.

The display node draws a graph of the last 5.00s of current, voltage and
power, reads 8 TMP1075 temperature sensors, drives a 28-LED WS2812B strip
held to 0.80A, and picks the INA228's range from its shunt. LOGS zooms,
sets two cursors, compares up to 4 files of one kind, draws a SERVO run
over its pulse, shows the figures of LIMIT RUN, AUTOMATIC TEST and SERVO
runs and a TABLE; MOTOR, SERVO and SUPPL files carry an `event` column,
and a pressed hardware stop button logs `STOP`. A browser log viewer at
`/rcbench/logs/` draws the same files. The label printer runs from its
printer file through the printer engine; the panel reads printer files
from the SD card and fetches the release's printer files as one signed
bundle; a file for the ORGSTA S001 is added. The KST and Hitec
programmers draw through one servo programmer frame. The Dial firmware
builds for a second board, the Guition JC3636K518C. The TESTING release
check reads the 5 newest releases within 1,310,720 bytes and passes over
a release whose tag it does not read. Release tags take the form
`vMAJOR.MINOR.PATCH-rcN`.

The panel image with both IOmcu images is 4,788,432 bytes, 3,338,032
bytes (41.1%) under its slot of 8,126,464. The link protocol stays 4.42,
the C6 radio's esp_hosted 2.13.0. The assets are
`rcbench-panel-p4-v0.24.0-rc1.zip`, `rcbench-panel-p4-v0.24.0-rc1.bin`,
`rcbench-iomcu-v0.24.0-rc1.zip`, `rcbench-iomcu-rbmod-v0.24.0-rc1.zip`,
`rcbench-c6-2.13.0.bin`, `rcbench-c6-merged-2.13.0.bin`,
`rcbench-node-pwr-0.24.0-rc1.bin`, `rcbench-node-pwr-merged-0.24.0-rc1.bin`,
`rcbench-node-bal-0.24.0-rc1.bin`, `rcbench-node-bal-merged-0.24.0-rc1.bin`,
`rcbench-node-display-0.24.0-rc1.bin`,
`rcbench-node-display-merged-0.24.0-rc1.bin`, `rcbench-dial-0.24.0-rc1.bin`,
`rcbench-dial-merged-0.24.0-rc1.bin`, a `.sig` beside each of these 11
`.bin` files, the printer files' bundle `rcbench-printers-v0.24.0-rc1.txt`
with its `.sig`, and `SHA256SUMS`, which lists the ZIP archives, the
`.bin` files and the bundle and no signature. After the publish,
`release.yml` starts `pages.yml` on `main`, which copies the images and
their signatures to the web flasher.

A bench on 0.23.18 or older set to RELEASES: TESTING is not offered
0.24.0-rc1. Its check refuses the whole release list while a tag of the
form `-rcN` is among the 5 newest releases and shows `Unexpected response
from GitHub.` and `The version text has an invalid format.`. Load
0.24.0-rc1 on such a bench once by hand: `rcbench-panel-p4-v0.24.0-rc1.bin`
and its `.sig` uploaded on the Wi-Fi page, or the
[web flasher](flasher/README.md) over USB. From 0.24.0-rc1 on, the check
passes over a tag it does not read. With RELEASES: STABLE the check reads
`releases/latest`, which names 0.22.1, and offers nothing. At link-up the
panel offers to update the IOmcu over CAN (Controller Area Network) when
the IOmcu runs a different build. The IOmcu, the nodes and the Dial report
MAJOR.MINOR.PATCH without the rc: an IOmcu on 0.24.0-rc1 reads 0.24.0 on
ABOUT. The Dial and the power, balance and display nodes get their images
over Bluetooth LE from SETUP > UPDATES. To set up a new bench, load both
boards over USB as [First run, §1](docs/FirstRun.md#1-flash-both-boards)
describes, or with the [web flasher](flasher/README.md).

The entries below cover the 47 pull requests merged since v0.23.18: #999
to #1052, without #1002, #1009 to #1011, #1015, #1017 and #1034.

### Added

- Release candidates: a tag `vMAJOR.MINOR.PATCH-rcN`, N 1 to 255 without
  a leading zero, `RCBENCH_VERSION_RC` in
  `shared/link/include/rcbench_version.h` (0 for a final release). An rc
  tag is always a GitHub pre-release and never marked latest
  (`tools/release_kind.py`). The order is X.Y.Z-rc1 < X.Y.Z-rc2 < X.Y.Z,
  and X.Y.(Z-1) < X.Y.Z-rcN (`shared/fwupdate/fw_version.c`). Every image
  carries `MAJOR.MINOR.PATCH-rcN` as its version text and in its file
  names; the panel's update check, the device images, the printer bundle,
  the web flasher and the configurator's release check take the form.
  RELEASES on STABLE never offers an rc; TESTING offers one when it is the
  highest release. The IOmcu's IDENTITY page, the nodes' and the Dial's
  Bluetooth LE status and BLE OTA carry MAJOR.MINOR.PATCH alone: a device
  on an rc reports its number without the rc, and UPDATES compares
  devices by MAJOR.MINOR.PATCH. A panel on 0.23.18 or older with RELEASES
  on TESTING refuses the whole release list while an rc tag is among its
  5 newest releases ("Unexpected response from GitHub.", "The version
  text has an invalid format.") and is offered no release in that time;
  such a bench loads one release by hand (Wi-Fi page upload or web
  flasher).

- German pronunciation page `sprechtext/` on the Pages site: the speaker
  of the German build film narration picks a spoken form for each of 38
  special terms and downloads the choices as `german.dat`.
- A printer file for the ORGSTA S001 label printer,
  `protocols/printers/orgsta-s001.prn`, in the release's printer bundle:
  match by the name `S001` and the OUI (organizationally unique
  identifier) 06:09:13, service 0xFF00 (FF02 commands, FF01 answers),
  status 0x10 with busy and paper out, speed 3, density 9, a lead of
  8 dots, 12B raster lines in chunks of at most 288B written in pieces of
  at most 180B, the gap search over 408 dots, and PRINTED when busy goes
  high then low, else SENT; paper out in any status poll ends with
  `NO LABEL` ([Printers with a file](docs/Printers.md#printers-with-a-file)).
- A servo label under 15mm wide and at least 75 dots takes a narrow
  layout: the QR code at 3 dots a module (version 1 75 dots, version 2
  87 dots), centered, with DUT NAME, else the id, under it. The width
  floor of every printer file is 75 dots; the T50M Pro's file keeps 15mm,
  and its labels are unchanged byte for byte.
- Printer files take `write refused <CODE>`, the end of a write the link
  refuses (default `WRITE REFUSED`), and `else SENT` in a PRINT step after
  its data: the job ends without proof either way. `else SENT` in the
  QUERY or before the data step is E15
  ([protocols/printers/README.md](protocols/printers/README.md)).

- The display node keeps a graph model of the last 5.00s of 20ms windows
  (`firmware/node/main/node_graph.c`): 250 windows on the graph's
  columns, a column's highest current so a single window keeps its height,
  the PEAK as the highest sample since the hold, the run from 5 windows
  above 5A, its clock in 0.1s, its Wh and Ah from the INA228's CHARGE and
  ENERGY, and the axes: current 50, 100, 200, 300 or 500A at the top and
  -15% below 0, voltage the rest voltage rounded up to 1V with a span of
  20%, power their product.
- The display node's SETUP has a page 2 with SCREEN (VALUES or GRAPH) and
  LIGHT (OFF, POWER or TEMPERATURE), each a choice list; defaults VALUES
  and OFF. SCREEN GRAPH shows the graph screen: NAME or `RPN`, the run
  clock, a link mark and the pack's cells in the top bar; voltage, current
  and power cards; 5.00s of current, power and voltage with the PEAK;
  8 temperature tiles (`--`); the run's Wh and Ah. 10 frames a second;
  the 2s hold resets the run
  ([The display node's screen](docs/Nodes-setup.md#the-graph-screen)).
- The display node drives the LED strip on IO44: 28 WS2812B on rpn's J403
  through the RMT with DMA, 800kHz, 25 updates a second in the task
  `strip` (priority 3, 3,072B stack). LIGHT POWER follows the window's
  power over the run's peak, LIGHT TEMPERATURE the hottest TMP1075 (dark
  without one), LIGHT OFF sends one all-off frame and lets IO44 go. Every
  start sends one all-off frame. Every frame passes the 0.80A cap on its
  final bytes, and a check that sends it all off above 800,000µA, right
  before the transmit. The graph screen's top bar shows `LIGHT:PWR`,
  `LIGHT:TEMP` or `LIGHT:OFF` on the strip's colour, its text black or
  white by contrast. The console's `strip` prints mode, share, the last
  frame's estimate, the cap's result and the frames sent; `strip white`
  sends capped full white for 10s
  ([The LED strip](docs/Nodes-setup.md#the-led-strip)).
- The display node's SETUP page 2 has INA228 RANGE (AUTO, FINE or
  COARSE): the panel's NODE RANGE, stored under the same key `range`;
  SAVE sets the INA228 up at the new ADCRANGE and the next CONFIG reports
  it to the panel.
- The display node reads 8 TMP1075 temperature sensors at 0x48 to 0x4F
  (`shared/sense/tmp1075.c`), one every 62.15ms, and shows them on the
  graph screen's tiles in whole degrees on a colour from blue at 24C to
  red at 70C, with MAX the hottest; a sensor lost for 3 reads shows `--`.
  The tile order follows the mock-up until the rpn2 schematic is read.
  I2C SCAN marks TMP1075s by their DIEID 7500h.
- The sensor nodes' page lists rpn's board figures (shunt, ranges, steps,
  image size, RAM, wire and read times) and the board checks B1 to B6
  that measure them ([The sensor nodes](docs/Nodes.md#rpn-board-figures)).

- LOGS' plot has the keys `-`, `+`, FIT and A|B between `<`, `>` and
  MORE. `+` halves and `-` doubles the window around the cursor, down to
  8 rows, in time on a run over its time; FIT shows the whole run. Held,
  `<`, `>`, `-` and `+` repeat at the bench's key rate (0.45s, then 8Hz,
  30Hz from 2.25s). A|B sets a second cursor B and hands the finger, the
  keys, the knob and the Dial to the other cursor on each tap; the line
  under the plot then names A, B and B-A, and each chip shows its
  series' MIN, MAX and MEAN from A to B. A turn of the Dial moves the
  cursor a row a detent, the knob a row each 256 steps (64 rows a turn);
  the window follows once a turn. The cursors' lines take the text
  colour, over the event lines.
  An XY graph keeps the whole file: `-`, `+` and FIT are grey there
  ([Logs](docs/Screens.md#logs)).
- MOTOR, SERVO and SUPPL files carry an `event` column between `source`
  and `info`. The run's last row is a row of its own with the time and
  what ended the run: `STOP`, `ERROR` and the error's site (`ERROR TRIP`,
  13 sites), `SAFE`, `OFF` for a supply run's output switched off, or
  `END` for a run that ended with its outputs on. The bench's stop
  button ends a run with `STOP` while SETUP > PANEL > Hardware stop is ON,
  with `ERROR LINK` while it is OFF; an IOmcu that also lost the link
  gives `ERROR LINK` either way. `CARD` stands on the
  first row after rows the logger's queue refused. LOGS' graph draws each
  event as a line with its word (`shared/logfile/log_event.c`;
  [Screens](docs/Screens.md#events-in-a-run-file)). LOGS reads up to 32
  columns (`LOG_MAX_COLUMNS`, 26 before). A SERVO file with three INA3221
  groups has 27 columns, which LOGS of firmware 0.23.18 refuses; a MOTOR
  file with three groups has 26, which LOGS of firmware 0.23.17 refuses.

- The log viewer is a web page at `/rcbench/logs/` on GitHub Pages
  (`viewer/`, Vite and TypeScript): a run file picked or dropped is read in
  the browser by the panel's CSV reader rules and drawn as one lane a column
  over the run's time, with a cursor, zoom down to 8 rows, the gaps where
  rows are missing and a table of each column's value at the cursor and its
  minimum, maximum and mean in view. It reads up to 1,000,000 rows of up to
  32 columns ([viewer/README.md](viewer/README.md)).
- The log viewer draws a LIMIT RUN and a RUDDER AUTO file over the pulse
  (RUDDER AUTO's STEPS over the step) with the panel's traces and markers,
  and a SERVO run against its pulse (X AXIS, the panel's SERVO_PULSE view:
  rising and falling rows apart, no line across a reversal, the sweep's
  period in the summary). It compares up to 4 files of
  one kind: a colour, a line pattern and a number a file, a legend chip a
  file that switches it off and on, one scale a lane over all files, the
  matched range. TABLE lists the figures of LIMIT RUN, AUTOMATIC TEST and
  SERVO files, each file's value and its difference to file 1, by the
  panel's definitions; `viewer/test/figures.test.ts` holds them to the host
  suite's `log_fig.json` to 5 significant digits. SAVE PNG writes the graph
  as a PNG file 1280px wide. The size budget is 80kB at the first load and
  100kB in all.
- `tools/gen_log_presets.py` writes the log viewer's presets, word lists,
  ceilings and kind texts from the C sources; `--check` fails on a
  difference. The host test `log_figures` holds
  `viewer/test/reader-figures.json`, the C reader's figures of 32 files, to
  the C reader, and the viewer's unit tests hold its reader to that file.
- LOGS draws a SERVO run over its pulse: MORE > X AXIS: PULSE plots
  `current`, `angle` and `voltage` over `pulse`, the rising rows 2px in the
  series' colour and the falling rows 1px in its dim shade, a new line at
  each reversal; X AXIS: TIME switches back. A sweep that repeats adds its
  period to the summary line (`PERIOD 10.0s`), over the time and over the
  pulse; LIVE drags show none. `shared/logfile/log_sweep.c` splits the
  rows and reads the period. A SERVO run past 2,048 rows has no X AXIS.
- LOGS compares up to 4 files of one kind: MORE > COMPARE on a file's
  graph opens a panel of 4 rows, row 1 the open file; a tap on row 2, 3
  or 4 lists the folder's files of the same kind, newest first, 48
  entries a page with NEWER FILES and OLDER FILES, and NONE. With a file
  in a row the graph shows one quantity at a time on one scale, a colour,
  a line pattern and a number a file (white solid 2px, amber dashed, cyan
  dotted, red dash-dot), the chips as the files' legend with the servo's
  name, the note and the value at the cursor, a chip tap switching a file
  off and on, QUANTITY in the footer, a bar under the plot for the range
  every file covers, and a `!` tag and `UNLIKE 1:` words for another
  meter, another angle source or a set voltage more than 100mV apart in
  whole millivolts. Time files are aligned at their first rows. A file
  with unreadable cells is named on a second footer line. A file of another kind, a file
  whose column holds other units than the reference's, an XY
  file of more than 2,048 rows and a file that does not fit the memory are
  refused with the reason; the other files stay. RUDDER AUTO compares up
  to 3 files beside its tabs. MORE holds COMPARE on top; TABLE beside a
  comparison shows its files' figures ([Comparing up to 4 files](docs/Screens.md#comparing-up-to-4-files)).
- `tools/check_palette.py --check` holds the comparison's 4 colours at
  least 28 apart (CIE76) under protanopia, deuteranopia and tritanopia in
  both themes; CI runs it.
- `tools/video/intros/` holds shot lists for three title films with music
  and text cards: the bench (34 shots, 25 cards), the Dial (21 shots, 14
  cards) and the remote INA228 sensor node (21 shots, 14 cards). A shot
  names a slot, long, medium or short, and takes its time from the markers
  of a track. No track is chosen and no film is rendered.
  `tools/intro_check.py` checks the lists.
- `tools/gen_intros.py` writes the three intro shot lists from its data;
  `--check` exits with 1 when a file differs.
- `tools/video/markers/cut-markers.html` is a browser page for placing cut
  markers on a soundtrack by ear: a waveform, the marker types short,
  medium and long, and the list as JSON.
- `tools/make_thumb.py` writes a thumbnail of 1280 x 720 pixels per video
  from the storyboard's `thumb` block: a bare frame of the player under 1
  to 3 lines of text. 14 storyboards carry a block. The storyboard
  `thumbnail` is removed.
- The Dial firmware builds for a second board, the Guition JC3636K518C
  knob: the board is a choice of `firmware/dial/main/Kconfig.projbuild`,
  `sdkconfig.k518` picks it, and `dial_board_m5.h` and
  `dial_board_k518.h` hold each board's pins. The K518 build runs the BLE
  peripheral, the bind, the face task and the console; its display,
  touch, encoder, vibration and battery reading do nothing yet
  (`dial_k518.c`). Its INFO names hardware 2 (`DK_HW_K518`), which the
  panel takes; its image names update kind 5 (`BLEOTA_KIND_DIAL_K518`), so
  neither Dial takes the other's image. CI builds it as
  `rcbench-dial-k518-<version>.bin` and its merged image, artifact
  `dial-k518`; a release does not carry them. `status` on the Dial's
  console names the board ([The M5Stack Dial](docs/Dial.md)).
- The K518 build drives its display: an ST77916 over QSPI (quad SPI) at
  40MHz with the vendor's set-up from Guition's demo, the
  `espressif/esp_lcd_st77916` 2.0.2 component, a 360 x 360 frame in PSRAM
  and the backlight on GPIO47. It shows a boot face drawn at 360 x 360
  (`shared/dial/dk518_boot.c`): GUITION K518, rcbench, DIAL, the BLE name
  and the firmware version, inside a ring at the rim
  ([The M5Stack Dial](docs/Dial.md)).
- The K518 draws MOTOR & ESC and SERVO natively at 360 x 360
  (`shared/dial/dk518_draw.c`): the M5 faces' scene, its six readings in
  three rows of two, six rings of 2px from radius 176 inward, the title
  tag, the pill with the link bars and the battery, and the two hints,
  every string inside radius 150. A change of the scene draws and sends
  the whole frame; every other face shows the boot face
  (`dial_k518_screen.c`). The M5Stack Dial keeps its own frame; the K518
  build holds none of its 115,200 bytes.
- The K518 draws every other face natively as well: lists with their rim
  ticks and focus brackets, a value being set with its numeral, LINK LOST
  with its 24 dashes, waiting, bind, a screen the knob does nothing on,
  the update's question and progress, and the switch-off's warning and
  choice. A text block stands on the M5 face's row taken about the middle
  at 3/2, one font size up, wrapped and cut by the M5 faces' rules; every
  string lies inside radius 150. The boot face stands until the first
  face.
- LOGS' graph of a LIMIT RUN, an AUTOMATIC TEST and a SERVO run has two
  tabs, GRAPH and TABLE. TABLE lists the run's figures, a column a file:
  free, mean and peak current, current noise, bound pulse and end point,
  the angle line's gain, center offset and deviation, the sweep's period,
  reversal peak and hysteresis, and an AUTOMATIC TEST's currents, travel
  times, speed in s/60° and untimed moves a step. Columns 2 to 4 hold the
  difference to file 1, in % for a current or a gain. 14 lines of 24px
  show at a time; a drag scrolls a line, `<` and `>` 14.
  `test/host/fixtures/log_fig.json` holds the fixtures' figures for the
  browser viewer.
- The Bluetooth LE central (`protocols/bleuart`) writes up to 244B
  without response from the caller's buffer (`bleu_send_ext_nr()`,
  `BLEU_ACT_WRITE_NR_EXT`); full host buffers (NimBLE `BLE_HS_ENOMEM`)
  send it again after 10ms, counted, and fail it after 1,000ms. A service
  in the Bluetooth base is searched as its 16-bit UUID. A report keeps up
  to four 16-bit and two 128-bit advertised UUIDs, and a scan can list
  devices by a caller's match function with its choice and score
  (`bleu_list_report_match()`, `bleu_set_match()`). `shared/ui/prn_ble.c`
  builds a profile from a printer file (`prn_profile_of()`) and matches a
  scan over several files (`prn_ble_match()`; `test_bleuart_ext`,
  `test_bleuart_adv`, `test_bleuart_profile`, `test_prn_ble`).
- Label printer files on the card: the panel reads up to 16 `.prn` files
  of `BENCH/PRINTER/CONF` at start and on RESCAN FILES, beside the
  built-in `supvan-t50m-pro.prn` ([Label printer files](docs/Printers.md)).
  A card file of the built-in's id and a higher version replaces it; a
  refused one leaves it. A scan lists each device a file matches, named by
  the file of the highest score, and reads `NO PRINTER FILE MATCHES (n
  HEARD)` when none matched. BIND keeps the matched file's id in the new
  setting `prn_drv` (default `supvan-t50m-pro`). SETUP > WIRELESS > PRINTER
  gets a Driver row, `T50M PRO V1 BUILT IN`, and its list of the files in
  force, the refused ones with code and line (`niimbot-b1 E07 LINE 12`),
  the 17th file on as E31, an unreadable one as E32, and RESCAN
  FILES. A file of `roll source fixed` offers its rolls on the Roll row,
  kept in `prn_roll`. A print with no file of `prn_drv`'s id ends with
  `NO PRINTER FILE` and makes no link; a job that breaks an engine rule
  ends with `FILE ERROR`. The console gets `print files` and `print
  rescan`. FILES keeps the folder and leaves its files to the operator
  (`test_prn_index`, `test_wireless_printer_drv`, `test_print_ctl_spec`).
- Each release carries its label printer files as one signed text asset,
  `rcbench-printers-vX.Y.Z.txt` (`tools/printer_files.py --bundle`,
  `release.yml`; 2 assets, the file and its `.sig`). SETUP > UPDATES >
  SINGLE UPDATES > WIRELESS DEVICE FIRMWARE gets a PRINTER FILES row under
  the device rows: HOLD 2s TO FETCH PRINTER FILES downloads the bundle of
  the release the panel runs (at most 65,536B), takes it only with a
  signature that verifies under the release key, reads it strictly
  (`shared/prnfiles`, codes B01 to B14) and writes each file to
  `BENCH/PRINTER/CONF/<id>.prn` through `<id>.NEW`, the old file kept as
  `<id>.OLD` until the new one has its name, when the card holds no
  file of that id or a lower version (`panel_prnfetch.c`, task
  `prnfetch`; `test_prn_bundle`, `prn_bundle_parity`, `test_upd_prn`). CI
  writes the bundle and reads it back on every run. An `<id>.OLD`
  that cannot get its name back is never written over: the fetch counts
  it as failed and the band names it.

### Changed

- `hardware/kicad/` and `hardware/mechanical/` hold the generated files
  only: the KiCad library, the STEP and STL models and their renders. The
  module specs, the generators, the checks, their 18 test files and the
  design notes (`CASES.md`, `ESC_MOTOR.md`, the model sections of the
  mechanical README) are kept in a separate hardware tools repository.
  `hardware/mechanical/README.md` lists each model with its bounding box.
  CI no longer runs the generator checks; it drops cadquery-ocp and
  shapely. `tools/video_board.py` reads module specs only from a
  directory given with `--modules`.

- The INA228 node case's I2C pocket sits in front of the display board's
  I2C socket, in the long wall at +y: 10.15 x 2.5 x 8.0mm with 2.0mm
  rounds. The speaker slots are gone. The long walls bow out 1.5mm at the
  middle, in arcs of 520.8mm; the case measures 91.4 x 58.4mm, with at
  least 1.30mm of wall behind the pocket. The bezel's top edge and the
  plate's bottom edge are rounded 1.5mm.
- The storyboard `hitec-rbmod` names the carrier's 15V input in the
  CONNECT step's caption and narration: on the rbmod carrier the panel
  refuses the Hitec CONNECT hold while the input reads under 13.5V
  (`PROG5V_INPUT_MIN_MV`). The step takes 9.4s, up from 5.2s.
- Sentences that read two ways are reworded in 19 files: README, docs,
  help pages, and the configurator's and the web flasher's texts in EN
  and DE. The panel's UI strings are unchanged.
- `docs/Screens.md` describes the servo programmer frame: its regions on
  the 620 x 428px card, the row and press kinds with their repeat timings
  (0.45s, 8Hz, 30Hz from 2.25s), the refusals, the list rule and what a
  new servo brand supplies.
- `tools/frame_cost.py servo` is held to 2,900 cache-line fills a frame,
  up from 2,800: CI measured 2,769 to 2,833 on builds that do not change
  the servo card.
- The coverage build compiles the libraries under test with
  `-fprofile-update=atomic`: concurrent increments in `test_log_event`
  no longer give gcov a negative count.
- `sense_trace_tool` runs `tools/sense_trace.py`'s `main()` in its own
  process and reads its fixture once: 14s, down from 40s.
  `settings_gesture` runs faster as well, and five `-Wconversion`
  warnings of the sanitizer build are gone (`prog_rail.c`, `rail_bind.c`,
  `rsn_pio.c`, `settings.c`).
- The release-list scan of RELEASES on TESTING passes over a release whose
  `tag_name` is not a tag this build reads, or is over 24 bytes, instead
  of refusing the whole list; the release counts among the 5 read. With no
  readable release left that is no draft the check ends with "The version
  text has an invalid format." (`FW_REL_VERSION`), with only drafts "The
  response has no tag_name." (`FW_REL_TAG_NONE`). A tag form added later
  no longer blocks the update check.

- The power node picks the INA228's range from its shunt: ADCRANGE 1
  (±40.96mV) for 50 to 81µΩ, where that reaches 500A, and ADCRANGE 0
  (±163.84mV) from 82µΩ up (`rcnode_adcrange()`). rpn2's 125µΩ reads to
  1310.7A (327.68A before), the MATEK's 200µΩ to 819.2A in steps of
  1.5625mA (204.8A in steps of 0.39mA before). INFO names the range; a
  panel of either build reads both, and this panel reads a node built
  before at ADCRANGE 1. Node INA228 on the panel shows the full scale,
  `0x40, 125uΩ 1310A`. NODE RANGE on the POWER NODE entry overrides the
  rule per node: AUTO (default), FINE (ADCRANGE 1: the MATEK at 204.8A in
  0.39mA steps) or COARSE (ADCRANGE 0 from 82µΩ). The node keeps it
  (RCNODE_OP_RANGE 0x0B, CONFIG flag bits 1-3); a node built before shows
  `OLD FIRMWARE` and gets no write
  ([Nodes-setup](docs/Nodes-setup.md#the-ina228-range)).
- LOGS' plot shows the cursor's line in the label row under the plot,
  right-aligned, in place of the footer; x labels that would touch it are
  left out. The count of unreadable cells stands right-aligned on the
  summary line.
- `hardware/mechanical/models/casing/ina228_node_frame`: the I2C plug's
  pocket in the long wall is an upright slot, 10.15mm x 2.5mm x 8.0mm,
  open to the cavity and the split, its 2 back corners rounded 2.0mm and
  its edges in the wall's inner face square. Every edge of the pocket was
  rounded 2.0mm and so was its edge in the wall's inner face; where the
  two rounds met they left a lip thinner than a print's wall. The wall
  behind the pocket stays 1.35mm at the least.

- On a pull request the CI job `Host suite coverage` runs
  `tools/coverage.py --report-drift`: coverage figures out of date are a
  warning annotation and a job summary with the files and the old and new
  totals, and the job passes. The floors (94% total, 85% per file) still
  fail it. A push to `main`, a tag and a manual run keep `--check`, which
  fails on drift.
- The rows of UPDATES' wireless devices' page stand 80px apart, at body
  y 24, 104 and 184, so the PRINTER FILES row fits at y 264 over the note
  (`upd_dev.h`).

- Storyboard `kst-rbmod` follows the panel's KST programmer as it is:
  CONNECT and WRITE n VALUES as 2s holds, no ENABLE WRITE page, the
  ports' 5V switched off for 1s at CONNECT and at LEAVE. It carries a
  narration and a bed; 29 screen steps, 169.4s as written.
- The KST programmer draws through the common servo programmer frame
  (`sprog`). The SERVO tab's first line is a head: the port and its GPIO
  (`PROG PORT 1 GPIO 13`) over the supply CONNECT sets (`PD MINI  5.0V
  1000mA`, `5V FIXED`, `SUPPLY AS IT IS`), in the warning colour as
  `NO PROG PORT SET` without a port, beside the 260px CONNECT, ABORT or
  LEAVE. The notes flow from 8px under the rows; the last message stands
  on the bottom line; the page count `1/2` stands at the right of the
  last note row. TUNE, PULSE and
  FAILSAFE end with `Tap a value to edit it. * marks a change. WRITE n
  VALUES writes the changes.`, which replaces the two lines that named the
  SERVO tab (`kst_panel.c`, `kst_panel_draw.c`;
  [Servo programmer](docs/ServoProgrammer.md#servo-tab)).
- HITEC's programmer draws through the common servo programmer frame
  (`sprog`). Its SERVO tab takes KST's order: the head (port, GPIO and
  series over the receive mode and supply) with a 260px CONNECT button,
  then SERVO: READ ALL beside SERIES, or AFTER STOP while the port is held,
  then FILES and MORE, then RESTORE and WRITE n VALUES. READ ALL's label
  is SERVO; the model stays on the READY card and the bottom line. Notes
  flow from under the rows; the page count `1/2` stands at the right of
  the last note row, and a tap turns the page. The value tabs end with the
  common hint `Tap a value to edit it. * marks a change. WRITE n VALUES
  writes the changes.` Lists of more than 5 entries and FILES stand two to
  a line, clear of CANCEL. The head's texts fit 33 cells: `IN USE` (DE
  `BELEGT`) for a port held elsewhere, `Andere Hitec-Sitzung belegt ihn.`,
  `VERSORGUNG BLEIBT` (`hitec_panel.c`, `hitec_panel_draw.c`,
  `servo_guide.c`).
- The label printer runs on the printer engine: `print_ctl` drives
  `prn_job` (`protocols/prnengine`) with the T50M Pro's file
  `supvan-t50m-pro.prn`, compiled into the firmware by
  `tools/gen_printer_builtin.py` (`prn_builtin_gen.c`, held by `--check`
  in CI) and read at start by `prn_parse()`. The file gives the Bluetooth
  LE profile (`prn_profile_of()`), the scan's match (`prn_ble_match()`: a
  public address from `A4:93:40`), the least MTU (131 bytes), the roll
  limits (15 x 20mm to
  48 x 100mm), the page and compression steps and the label geometry
  (`label_geom_t`: head dots, line packing, feed edge, dot 0 edge,
  placement, margins). A label whose heap block would pass 131,072B
  ends as `LABEL TOO LARGE` before the block is asked for; a T50M Pro
  label of 48 x 100mm takes under 101,000B. The T50M Pro's writes,
  timings and verdicts stay the ones of `supvan_job`.

### Fixed

- The configurator's smoke tests build the removal question's variant
  sentence from the strings table (`rmVar`), and `buy.spec` waits on the
  page before it reads it: the Configurator workflow passes again at 360
  and 1280px.
- LOGS sorts a SERVO run's rows over its pulse into rising and falling by
  the `pulse` cells as read, in the graph and in a comparison: a row with
  an empty `pulse` cell is in no direction, as TABLE's figures and the log
  viewer take it. It took the direction of the row before it.
- LOGS names the rows a long file loses. TABLE of a file of more than
  4,096 rows says `FIGURES FROM ROWS 1-4096 OF 4200` under the table; a
  LIMIT RUN or RUDDER AUTO file of more than 2,048 rows, plotted by row
  number, says `NO XY GRAPH: 2100 ROWS, AT MOST 2048` on its summary row
  ([Logs](docs/Screens.md#logs)).
- CHECK FOR UPDATES with RELEASES on TESTING no longer ends with
  `Unexpected response from GitHub.` and `The download is too large for
  the panel.` (UPD_REL_TOO_BIG) whenever GitHub's answer for the 10 newest
  releases is over the bound of 262,144 bytes (332,374 bytes measured on
  2026-11-27, before older releases were removed from GitHub). The
  request asks for 5 releases (`per_page=5`, `FW_REL_API_RELEASES`), and the
  answer's bound, by `Content-Length` and by the scan, is 1,310,720 bytes
  (`FW_REL_API_MAX`, 5 times 256KiB). The answer passes through the
  fetch's 4096-byte PSRAM buffer and is not stored. The 5 newest releases
  are 95,618 bytes on 2026-11-27; 5 releases of 152 assets and 8,113 bytes of notes
  each fit. `test_wa_fetch_size` holds answers of GitHub's shape: 10
  releases of 367,570 bytes are read to the 5th release, 5 of 152 assets
  are taken, 5 of 160 are refused. Current limitation: panels on 0.21.0 to
  0.23.18 keep the old request and bound. Whenever GitHub's answer for the
  10 newest releases is over 262,144 bytes, their TESTING check fails; they
  then take the next release once by hand, on the Wi-Fi page or with the web flasher
  ([Updates: The check](docs/Screens.md#the-check)).

## 0.23.18 - 2026-11-27

0.23.18 is a testing release. A servo gets an id, `<prefix>-<serial>` of
23 characters at most, and its LIMIT RUN, RUDDER AUTO, automatic test and
servo run files go to `Servos/<id>/` on the SD card. SERVO LABEL on the
SERVO lists makes an id with NEW ID, picks one of the card's 6 newest, or
takes one typed with TYPE ID; its PRINT row prints the id as a QR (Quick
Response) code with DUT NAME on a Supvan T50M Pro label printer over
Bluetooth LE. A GM861S scanner on UART1 (universal asynchronous
receiver-transmitter), TX IO4 and RX IO5 of header P3, reads a label at
9600 baud: the scan sets the active servo and takes DUT NAME from the
servo's runs on the card. Printers are also described by files in
`protocols/printers/`, read by the printer engine `protocols/prnengine`,
which no firmware links yet. MOTOR & ESC > PROGRAM programs YGE ESCs
(electronic speed controllers) over OpenYGE. LOGS draws a run file of the
bench as a graph with the columns of its kind, LIMIT RUN and RUDDER AUTO
over the pulse, and GRAPH on the result cards opens the last run. Every
CSV the bench writes ends in an `info` column. SETUP > PANEL > About
rcbench opens ABOUT with the versions and the licences. The Bluetooth
IMU has no screen and no SETUP tile of its own: SETUP > WIRELESS > IMU
holds its search, binding, live angles, ZERO and CALIBRATE, and the SETUP
hub holds 7 tiles. The splash's
credit reads `JuWi made`. The power node finds its INA228 at any address
from 0x40 to 0x4F and takes NODE SHUNT, 50 to 10000µΩ, from SETUP; the
display node shows a boot splash for 10s and has a setup page of its own;
a node takes a name, which SEARCH and Bound node show. The panel updates
the display node over Bluetooth LE. The IOmcu's board 3, the remote servo
node, gains pass-through, KST, Hitec and ESC wire sessions and throttle
outputs on S1 to S9. `tools/video` gains the storyboards `wurstblinker`,
`origin`, `hitec-rbmod` and `stop`. The panel image with both IOmcu images is
4,670,592 bytes, 3,455,872 bytes (42.5%) under
its slot of 8,126,464. Its minor number, 23, is odd. GitHub publishes it as a
pre-release and does not mark it as latest. It runs on the ESP32-P4
panel, as 0.23.17 does; an ESP32-S3 panel stays on the 0.22 line and is
not offered it. The link protocol is 4.42, up from 4.41 in 0.23.17: the
YGE_PROG and YGE_DATA pages (0x44, 0x45) and capability bit 9,
`LINK_CAP_YGE`; board 3 adds the PASS and PASS_STAT pages (0x41, 0x42). The assets are `rcbench-panel-p4-v0.23.18.zip`,
`rcbench-panel-p4-v0.23.18.bin`, `rcbench-iomcu-v0.23.18.zip`,
`rcbench-iomcu-rbmod-v0.23.18.zip`, `rcbench-c6-2.13.0.bin`,
`rcbench-c6-merged-2.13.0.bin`, `rcbench-node-pwr-0.23.18.bin`,
`rcbench-node-pwr-merged-0.23.18.bin`, `rcbench-node-bal-0.23.18.bin`,
`rcbench-node-bal-merged-0.23.18.bin`, `rcbench-node-display-0.23.18.bin`,
`rcbench-node-display-merged-0.23.18.bin`, `rcbench-dial-0.23.18.bin`,
`rcbench-dial-merged-0.23.18.bin`, a `.sig` beside each of these 11
`.bin` files, and `SHA256SUMS`, which lists the ZIP archives and the `.bin`
files and no signature. Each ZIP archive holds a `.sig` beside each image
in it. After the publish, `release.yml` starts `pages.yml` on `main`,
which copies the images and their signatures to the web flasher.

A bench on 0.23.17 gets 0.23.18 over Wi-Fi: SETUP > UPDATES, RELEASES: TESTING,
CHECK FOR UPDATES, then hold the install button for 2s. With RELEASES: STABLE the
check reads `releases/latest`, which names 0.22.1, and offers nothing. At
link-up the panel offers to update the IOmcu over CAN (Controller Area Network)
when the IOmcu runs a different build. The Dial and the power, balance and
display nodes get their images over Bluetooth LE from SETUP > UPDATES; the
panel downloads each one when its step's hold asks for it, and needs a home
network or the file on the SD card for that. To set up a new bench, load both
boards over USB (Universal Serial Bus) as
[First run, §1](docs/FirstRun.md#1-flash-both-boards) describes, or with
the [web flasher](flasher/README.md).

The entries below cover the 62 pull requests merged since v0.23.17: #936
to #996 and #998.

### Added

- The display node shows a boot splash for 10s: `rcbench`, the role, its
  name, the firmware and `JuWi made`, with a SETUP button until a panel
  links; a link goes to the meter at once. The node's SETUP sets NAME (16
  characters), INA228 ADDRESS (AUTO or a fixed 0x40 to 0x4F) and SHUNT
  (50 to 10,000µΩ), runs an I2C SCAN of 0x08 to 0x77 that writes no
  register (address-only probes; a 1-byte register pointer and a 2-byte
  read only at answering 0x40 to 0x4F) and marks the INA228s, and leaves without saving on BACK or after
  60s idle. The node does not advertise while SETUP is open
  (`node_setup.c`, `node_setup_view.c`, `node_scan.c`, `node_store.c`,
  `node_set.c`; `test_node_setup`, `test_node_scan`, `test_node_store`;
  `docs/Nodes-setup.md`).
- rcnode: CONTROL ops CONFIG (0x08), NAME (0x09) and I228 (0x0A), and the
  30-byte `RCNODE_T_CONFIG` on STREAM, sent only after CONFIG on the link.
  A named node advertises its name. `rcnode_shunt_sync()` keeps the
  panel's NODE SHUNT and the node's own shunt in step: the last change
  wins (`rcnode_cfg.c`; `test_rcnode_cfg`).
- SETUP > WIRELESS: POWER NODE gets Node name and INA228 address, BALANCE
  NODE gets Node name; the writes go over the link while SAFE. Bound node
  and SEARCH show the node's name (`node_cfg_link.c`, `pnode_ctl.c`,
  `bal_ctl.c`, `wireless_pnode.c`, `wireless_bal.c`; `test_pnode_cfg`,
  `test_wireless_pnode_cfg`, `test_bal_cfg`).
- SETUP > PANEL's last row, About rcbench, opens ABOUT: the panel and the
  IOmcu firmware's versions, `Design: Julian Wingert`,
  `Implemented by Claude and Julian`, `Copyright 2026 Julian Wingert`,
  `RCBench@doesnt.fly`, the MIT and CC BY-NC-SA 4.0 licence lines, the repository, the trademark notice, the 25 third-party
  components linked into the two images with SPDX identifier and copyright
  lines, and the licence texts they ask for, 321,709 bytes in the panel
  image. A drag, a 56px scroll bar, PAGE UP, PAGE DOWN and BACK
  (`about_screen.c`, `about_draw.c`; `test_about_screen`).
  `tools/gen_licenses.py` writes the screen's table and the one in the new
  page `docs/Licenses.md` from one list; CI runs its `--check`
  (`test_gen_licenses.py`).
- The splash's credit line at the foot reads `JuWi made`, the same in
  English and German (`SPLASH_CREDIT`; `splash.png`, `de/splash.png`).
- SERVO LABEL's PRINT row prints the active servo's label, its id and
  DUT NAME, on the bound printer and the roll it reports. It reads PRINT
  AGAIN for one of the session's last 8 ids printed, whichever servo was
  active at the end of the job, and for a scanned or typed id. Its value follows the job (`SENDING 3/5`) and keeps
  `PRINTED, 293 LEFT` or the error, also after the list is left; the
  error also goes to the band. Locked with its reason: no servo active,
  no printer bound, a request running, ARMED or a run, a device update
  (`servo_label_rows.c`; `test_servo_print_row`).
- SETUP > WIRELESS > PRINTER: Scan for printer, Bound printer, Address,
  State, Roll, Labels left, Read printer and Test label. SEARCH lists the
  printers by the public address prefix `A4:93:40` alone, a tap binds one
  into `prn_ble` and `prn_name`, a random address binds nothing, UNBIND is
  the 2s hold. A scan is refused while
  ARMED, while a request or a device update runs; a bind and an unbind
  while a request or an update runs; a device update while a request or a
  scan runs. The console's `print scan` scans
  (`wireless_printer.c`, `print_ctl.c`, `print_req.c`, `bleuart_adv.c`;
  `test_wireless_printer`, `test_print_ctl_scan`, `test_print_ctl_ends`,
  `test_bleuart_ext`).
- The power node finds its INA228 at any address from 0x40 to 0x4F: at
  the start and at each new probe it reads MANUFACTURER_ID and DEVICE_ID
  from 0x40 upwards, one address each 1130µs tick, and takes the first
  that answers 5449h with die 228h; other makers and other TI dies are
  skipped and never written. INFO, the console line and SETUP > WIRELESS >
  POWER NODE's new Node INA228 row name the address
  (`node_pwr_sens.c`; `test_node_pwr_sens`).
- NODE SHUNT on SETUP > WIRELESS > POWER NODE, 50 to 10000µΩ, 200µΩ by
  default: the panel writes it to the node as the control write SHUNT
  (0x07), the node keeps it in NVS, names it in INFO and sets its INA228 up
  for it without a restart, ADCRANGE 1, 40.96mV over the shunt. Held while
  ARMED; a node that refuses it raises `POWER NODE TAKES NO SHUNT: UPDATE
  ITS FIRMWARE` (`pnode_ctl.c`, `bleu_reread()`; `test_pnode_shunt`,
  `test_wireless_pnode`, `test_rcnode`).
- Label printers from description files: `protocols/prnengine` reads a
  printer file (`rcbench printer, format 1`, at most 8,192B, codes E01 to
  E30 with a line) into a fixed 6,080B spec and runs QUERY and PRINT jobs
  in 2,048B; `protocols/printers/supvan-t50m-pro.prn` (MIT) describes the
  T50M Pro and drives it with the bytes, kinds and times of `sv_job`.
  `tools/printer_files.py --check` reads every file of record in CI. No
  firmware links the engine (`test_prn_job_vs_sv`, `test_prn_image`,
  `test_prn_parse`, `test_prn_tmpl`, `test_prn_job`, `test_prn_fuzz`,
  `prn_parity`, `prnengine_symbols`).
- The SERVO lists that carry DUT NAME end with SERVO LABEL: ID PREFIX,
  SERVO ID and NEW ID. SERVO ID picks NONE, one of the card's 6 newest ids,
  or TYPE ID, which types an id on the name keyboard, 23 characters, lower
  case folded to upper; a malformed id is refused on the keyboard with the
  rule it breaks, and a taken one runs as a scan does, its chip box saying
  typed. NEW ID shows the id it makes and is locked with its reason: no
  card, `ZZZZZ`, a prefix starting with `.`, a run active
  (`servo_label_rows.c`; `test_servo_label_rows`, `test_servo_scan`,
  `test_scan_flow`).
- SETUP > SENSORS > SCANNER, the ninth SENSORS entry: Scanner and Read
  mode, a line that every feature works by typing the servo id, the state
  and rate, the last scan with its age and what it did, the counts, Active
  servo with NONE (refused during a run), TEST (30s in which a scan shows
  on the page and changes nothing), Check again, and SETUP CODE: the
  GM861's "Serial Output" setup code at 12px a module (252px) with a 2s
  hold for the factory reset. `tools/gen_scanner_codes.py` writes and
  checks the code's matrix. No scanner state raises an alert.
- A scanned servo id sets the active servo, and the band shows it in a chip
  left of the other chips, on the accent while a run holds it, shortened
  to `-0000A` where the row has no room. Each scan raises a notice: the id,
  `ALREADY ACTIVE`, the refusal during a run, or `NOT A SERVO ID`. The same
  line within 3.0s is dropped. The debug console's `scan <text>` injects a
  line (`scan_flow.c`, `servo_scan_decide()`; `test_scan_flow`,
  `test_servo_scan`).
- A scan of a servo with runs on the card sets DUT NAME to the `dut` value
  its runs' `info` cells carry, and the notice names it; a servo new on
  the card, or one whose folder holds no run, gives `NEW ON THIS CARD` and
  leaves DUT NAME. The panel's logger task lists `Servos/<id>` once and
  reads 2,048 bytes at most of each kind's highest-numbered CSV, up to 4.
  Names that agree name the servo; names that differ take the newest FAT
  stamp only when every stamp is a date after 1980, otherwise no name. A
  first data row past 2,048 bytes gives no name. The answer reaches the
  band frames after the scan and is dropped once another id is set or a
  run starts; a DUT NAME typed since the scan stays (`servo_look.c`,
  `scan_flow_answer()`; `test_scan_look`).
- A scan during a start sequence (the hold on START or ARM until the run)
  is refused like a scan during the run: the scan's run check is
  `servo_screen_run_active()`.
- FILES and the Wi-Fi page keep a labelled servo's folders: `Servos` and
  each id folder in it (`Servos/KST_X10-0000A`, any case) take no RENAME,
  MOVE or DELETE, DELETE also when empty, and list with the place `SERVO`
  and INFO's rule `Servo id folder: no RENAME, MOVE or DELETE.`. A folder
  in `Servos` that is no id, and every file in an id folder, stay free. In
  an id folder, `limit run_000.csv` to `servo run_999.csv` are runs and
  their `.txt` reports are reports; OPEN on a CSV there opens it in LOGS,
  read from that folder, on BENCH's tab for an ARMED run and on USER's for
  the rest, and a report opens in the text viewer. DELETE of a run's CSV
  there takes its report along, on the panel and on the Wi-Fi page. LOGS
  holds a file's folder in 32 bytes, so the 30 characters of
  `Servos/<id>` of a 23-character id open whole; a longer folder opens
  nothing, with `Name or path is not valid on this card.`
- The Bluetooth LE central gains what a label printer's link needs
  (`protocols/bleuart`): a write with response of up to 244 bytes whose
  bytes the client supplies (`bleu_send_ext()`, `BLEU_ACT_WRITE_EXT`),
  refused past the link's MTU less 3; characteristics named by a 16-bit
  UUID as well, matched in 16 bits and in the Bluetooth base's 128 bits
  (`uuid16`); a scan that lists a device by its public address prefix
  (`adv_oui`); and a sixth client of the hub (`BLEU_HUB_CLIENTS` 6). The
  panel writes such a write with `panel_ble_write_long()` and holds owner
  5 (`PANEL_BLEC_PRINT`) for the label printer. Connections stay at 5.
- The panel prints a servo label on a Supvan T50M Pro over Bluetooth LE
  (`print_ctl.c`, `panel_print.c`). The printer is bound by its address
  (`prn_ble`); the link is made for a request, hurried, and ends 30s after
  the printer's last answer, so a second label inside that time uses it.
  A label reads the roll and its counter, lays out the id and DUT NAME
  for that roll, fills and encodes one print buffer each 5ms poll in one
  heap block (41,763 bytes or less for 40 x 30mm, PSRAM first), sends the
  job and takes the counter's verdict. A link not up within 10s ends with
  `PRINTER NOT FOUND`, `BLUETOOTH NOT READY` or `NOT A LABEL PRINTER`; an
  MTU under 131 with `PRINTER MTU TOO SMALL`; a link dropped during the
  job and back within 5s with `PRINTED` or `LINK LOST, NOT PRINTED`, and
  not back, or dropped again before the counter was read, with `LINK
  LOST`. A request connects at once, whatever retry gap a printer that
  was off left; an abort while connecting ends the connect. A label is refused while ARMED (`SAFE ONLY`)
  and every request while a device update runs (`UPDATE RUNNING`); a
  device update is refused while a label print runs. 23 error texts in EN
  and DE. The debug console's `print`, `print test`, `print id <id>`,
  `print query`, `print stop`, `print bind <address>` and `print unbind`
  drive it (`test_print_ctl`, `test_print_ctl_ends`).
- A Bluetooth LE profile with `cccd_next` subscribes at the handle after
  the stream characteristic's value with no descriptor discovery and never
  reads the CCCD back, as the Supvan printer refuses Find Information
  (`protocols/bleuart`).
- The QR scanner's core for a GM861 module on a panel UART (universal
  asynchronous receiver-transmitter), pure C in `shared/scanner/`: a framer
  for code lines (0x20 to 0x7E, at most 64 bytes, CR, CR LF or LF) and
  command answers (CRC-CCITT), and the module's command frames with the
  sequence that finds it at one of 8 rates from 1200 to 115200 baud, writes
  only the zones that differ (serial output, sensing read mode, QR only,
  tail CR LF), saves once after a write and sends a heartbeat every 10s
  (`test_scan_line`, `test_gm861`).
- The panel runs the QR scanner on UART1, TX IO4 and RX IO5 of header P3,
  at 9600 baud 8N1, in the task `scan` (core 0, priority 2, every 20ms), while
  SETUP's Scanner row (`scan_en`, default OFF) is ON; `scan_mode` picks
  SENSING or CONTINUOUS. The port between UART and sequencer queues 4 code
  lines and drops the oldest when full (`test_scan_port`); the frame task
  moves them one a frame into the scan flow, a cut line as too long
  (`scan_flow_pull()`, `test_scan_wire`), so a scanned label sets the active
  servo as the console's `scan <text>` does. The console build dumps the
  zones on `scan`; released images do not. Wiring in
  [Building](docs/Building.md#qr-scanner-wiring).
- Print protocol for Supvan T50-series thermal label printers
  (`protocols/supvan`), the first part of labelled servos: the 16-byte
  commands, the answer joiner, the status and material record, the
  4,096-byte print buffers, the 512-byte data frames, the speed byte and the
  job machine for a QUERY and a PRINT. A PRINT counts as printed only when
  the label counter falls by 1. A literal-only LZMA encoder writes the
  stream (12,336 bytes of state, no dictionary), byte-identical to
  `tools/lzlit.py`. The protocol follows heeen/supvan-cups (MIT) and the
  station's captures. The host suites compare it with the station's
  captures of one 40 x 30mm label (2026-11-26): the 3 print buffers, the
  full LZMA stream, every write and every answer
  ([README](protocols/supvan/README.md),
  [fixtures](test/host/fixtures/supvan/README.md)).
- `hardware/mechanical/`: models of 4 parts measured from owner photos on
  millimetre paper: `supvan_t50m_pro.step`, the Supvan KATASYMBOL T50M
  Pro label printer (120.0 x 86.3 x 56.0mm); `usbc_plug_breakout.step`,
  a USB-C plug on a breakout board; `charger_boost_2s4s.step`, a 2S to
  4S USB-C boost charger board; `pd_trigger_pd31.step`, a purple USB-C
  PD3.1 trigger board
  ([Mechanical parts](hardware/mechanical/README.md)).
- The servo label's bitmap and layout for a label printer for Supvan
  T50M Pro labels (`shared/ui/label_bitmap.c`, `label_layout.c`): the QR
  code of the servo id at level M, versions 1 to 3, quiet zone 2 modules,
  and beside it the prefix, the serial in the 20x36 face and DUT NAME in
  up to 2 lines. The layout follows the roll: 15 to 48mm wide, 20 to 100mm
  long, side by side or stacked; 40x30mm gives a 7-dot module (0.875mm)
  and a 129-dot text column. The bitmap is the printer's column-major,
  least-significant-bit-first layout, 48 bytes a column. The test label
  carries `RCBENCH TEST`, the firmware version and the roll size. The host
  tool `render_label` writes a label as a PNG in reading orientation. No
  screen prints yet.
- Nayuki's QR Code generator library 1.8.0 (MIT) in `third_party/qrcodegen`,
  unchanged.

- LOGS draws an AUTOMATIC TEST, a SUPPLY, a MOTOR and a SERVO run over
  its time: each row at its time in the window two fingers set, not at its
  row number. A step in time longer than the larger of 3 median row
  intervals and 0.5s breaks the lines and is hatched, with `ROWS MISSING`
  (`ZEILEN FEHLEN`) where it fits; a step of exactly that is no gap. Up to
  two strips of 6px under the lines: PHASE (each `phase` a colour, the
  phase at the cursor in its label), CC (`mode` CC) and MODEL (MODELL,
  `source` model). An AUTOMATIC TEST's steps are lines with their number;
  rows with a `>` cell (`>65535` rpm) and with `clipped` above 0 are bars
  at the plot's top, at most 256 lines and bars a file. Two fingers zoom
  and pan such a run in time: the time between the fingers stays under
  them, also across a gap. The summary names
  the kind (`SERVO RUN`, `MOTOR RUN`, `SUPPLY RUN`, `AUTOMATIC TEST`;
  German `SERVO-LAUF`, `MOTOR-LAUF`, `NETZTEIL-LAUF`,
  `AUTOMATISCHER TEST`). A time run without a numeric `current` or
  `voltage` plots the first column whose name ends in it, such as an
  INA3221 channel's `ch1 current` (`shared/ui/log_graph_time.c`,
  `shared/logfile/log_marks.c`; [Screens](docs/Screens.md#logs)).
- GRAPH (German `GRAFIK`) on the result cards opens the last run since
  power-on in LOGS' graph: LIMIT RUN beside the report's line
  (`LIMITnnn.CSV`), RUDDER AUTO right of TOLERANCE (`RUDDRnnn.CSV`), TEST
  at the file's line in the run's box (`ATESTnnn.CSV`), MOTOR & ESC left of
  RENAME LOG (the MOTOR log closed last) and SUPPLY right of RESET PEAKS
  (the SUPPL log closed last). The home tag on that graph returns to the
  card with its result. The key is hidden before a run and for a run with
  User logs OFF, grey while ARMED or while the run's file is open; a tap on
  the grey key says why in the card's first line (SERVO's cards) or the
  alert band (MOTOR & ESC, SUPPLY), as does a tap after the card was
  swapped. The key opens the file in the folder the run was written to,
  also after User log folder or Auto log folder changed. Leaving the card
  switches the bench to SAFE (`shared/ui/graph_key.c`, `shared/ui/servo_graph_key.c`;
  [Screens](docs/Screens.md#graph-on-the-result-cards)).
- LOGS opens a run file the bench wrote in the plot at once, with the
  columns of its kind: LIMIT RUN `pulse`, `current`, `angle`; RUDDER AUTO
  `pulse`, `current`, `measured`; AUTOMATIC TEST `command`, `current`,
  `voltage`, `angle`; SUPPLY `set`, `voltage`, `limit`, `current`; MOTOR
  `throttle`, `rpm`, `current`, `voltage`; SERVO `pulse`, `angle`,
  `current`, `voltage`. The kind comes from the header's column names
  first and the file's name second, so labelled names, lower-case names
  and the files of firmware 0.21.0 and later match
  (`shared/logfile/log_preset.c`, 7 presets). MORE (140 x 52px) at the
  plot's right end opens a list whose COLUMNS reaches the import view;
  BACK and the home tag return to the file list, or to the import view
  when its PLOT opened the plot. Any other CSV opens in the import view
  ([Screens](docs/Screens.md#logs)).
- LOGS draws a LIMIT RUN's and a RUDDER AUTO's file as a graph over the
  pulse instead of the row number: a line for each search and side, the
  first search solid and the later ones dashed; markers C center, B bound,
  E end point, L last position (a side's outermost pulse that is not its
  bound), and the levels F free current and T threshold; a chip a series
  with its value at the cursor. A tap on a chip focuses its series (2px, its scale at the plot's
  left edge), a second hides it, a third brings it back. RUDDER AUTO's
  file has the tabs SEARCH and STEPS; STEPS draws each measure against its
  goal, a measure outside the tolerance in the warning colour and a tick
  under each measure after a write. One finger and `<`, `>` move the
  cursor over the points drawn. Files up to 2,048 rows
  (`shared/ui/log_graph*.c`, `shared/logfile/log_marks.c`;
  [Screens](docs/Screens.md#logs)).
- Every CSV the bench writes ends in a text column `info`: the run's own
  description on the first data row, empty on the others, as `key=value`
  pairs joined by `&`, such as
  `dut=MG90S&note=greased&date=2026-11-24T10:31&fw=0.23.18`. `SERVOnnn`,
  `ATESTnnn`, `LIMITnnn` and `RUDDRnnn` carry DUT name (`dut`); all six
  kinds the Run note (`note`), the local date and time at the start
  (`date`, left out while the clock is unset) and the firmware (`fw`);
  `ATESTnnn`, `LIMITnnn` and `RUDDRnnn` also the servo type, the meter and
  the angle source. A `&`, `=`, `;` or `"` inside a value is written `_`.
  Firmware 0.23.17's LOGS reads every new file but a SERVO file with three
  INA3221 groups, 26 columns; LOGS takes 26 columns
  ([Screens](docs/Screens.md#logs)).
- Run note on the SERVO lists, under DUT name on the hub's, TEST's, LIMIT
  RUN's and RUDDER AUTO's: up to 23 characters on the name keyboard,
  empty by default, kept as DUT name is (key `srv_note`), and written into
  the `info` column of every run's file until it is changed.
- Programming for YGE ESCs, the IOmcu's link pages: `YGE_PROG` (0x44) and
  `YGE_DATA` (0x45), protocol 4.42, run one OpenYGE session on a
  programming port and report `LINK_CAP_YGE` (bit 9). Operations OPEN,
  CLOSE, ENTER, HAND_DONE, READ, WRITE, LEAVE, STOP, ABORT and CLEAR; no raw
  transaction. ENTER and WRITE need the key a panel sends at the end of its
  2s hold. Power `SWITCHED` on the PD mini (the default) or `BY HAND`
  (HAND_DONE up to 60000ms); the line stays parked until the ESC has power.
  STOP, a stop edge, an error, the heartbeat lost or the link silent 200ms
  park the line and switch the PD mini and PROG_SUPPLY off at once, also in
  a write. From OPEN to the give the bank does not arm, and KST, HITEC,
  ESC_WIRE and YGE_PROG exclude each other on every port. The bench
  console's `yge` drives the page in the IOMCU_CONSOLE build
  ([Programming for YGE ESCs](docs/LinkYge.md)).
- Programming for YGE ESCs, the screens: MOTOR & ESC > PROGRAM lists
  `YGE ESCs` with `OPENYGE` in the group `TELEMETRY WIRE`, dimmed until the
  IOmcu reports `LINK_CAP_YGE`. CONNECT takes PORT, POWER (`SWITCHED` by
  default or `BY HAND`), VOLTAGE, CURRENT LIMIT and BOOT WAIT (1.0s to
  20.0s, 5.0s by default) and is a red 2s hold. Tabs IDENTITY, MODE & BEC,
  PROTECTION, START, GOVERNOR & RPM, STICK and RAW; CHECK fields in the
  warning colour, named with their new value above the footer; RAW and
  POLE PAIRS read-only. A choice lists only its writable values; the keypad
  refuses a value outside them. `WRITE n VALUES` is a red 2s hold, greyed
  with nothing changed; the first write saves the backup to
  `BENCH/YGE/CONF` first. FILES loads a file into the draft. LEAVE over
  edits not written is a page held 2s. The strip names port, GPIO, supply
  or `BY HAND`, and SAFE. `BENCH/YGE` is the bench's own folder in the
  file manager ([YGE ESC programming](docs/YgeProgramming.md)).
- Programming for YGE ESCs, the panel's half of the pages: a pin the page
  holds at the first read after a panel restart is closed, again every
  1000ms while the page answers `WRITING` or `NOT_BACK`. While a pin is
  held, by the panel or the bench console, ARM is refused with the ESC
  programmer's alert and the band's SAFE chip names the port. A `FAULT` or
  `NOT_BACK` on the page, or 10 failed reads of it over a hold, is an
  error: every output off. Every stop the panel latches is the page's
  `STOP`. The session model behind the coming screens: CONNECT as OPEN,
  ENTER and READ; WRITE refused before any frame for a draft the guard
  refuses; the first write of a session saves the backup
  `YGE001-<type>.TXT` first, and without a card keeps the old values in
  RAM only and says so ([Programming for YGE ESCs](docs/LinkYge.md#the-panels-half)).
- Programming for YGE ESCs, the ESC simulator for the station Pi:
  `testbench/ygesim/ygesim.py` answers `TELE_REQ` and `WRITE_PARAM_REQ` on
  the Pi's UART (115200 baud 8N1, TX and RX joined on one wire, its own
  echo dropped) with a table of 32 parameters, one index a reply, and
  stores writes. Modes: `normal`, `silent`, `late` (250ms), `crc` (10% of
  the replies), `seq` (sequence number plus 1), `legacy` (version 2 auto
  frames only) and `count33`; `--auto` sends `TELE_AUTO` every 50ms until
  the first request. Python 3 and pyserial 3.5
  ([ygesim](testbench/ygesim/README.md)).
- Programming for YGE ESCs, the pin driver: `rp2350/oy_line.c` drives
  the telemetry wire on one RP2350 pin behind `oy_driver_t` with one PIO
  (programmable input/output) state machine of 25 words and 2 DMA (direct
  memory access) channels. 115200 baud 8N1 at 16 cycles a bit, divider
  81 + 97/256 at 150MHz (8680ns, 16ppm off). A frame goes out push-pull
  while the line is high between bytes; the pad is released 16 cycles
  after the last stop bit's edge and the receiver runs again, with no echo
  of the frame's own bytes. A low stop bit is counted; the receive buffer
  holds 256 bytes and the bytes after a full buffer are dropped and
  counted. Line states: input with pull-down before the supply reads on
  and at once on a fault, STOP or link loss; input with pull-up while
  listening. The arithmetic (`openyge_pio.c`) and the program run in the
  suite `openyge_pio`. The IOMCU_CONSOLE build adds `oyline <gpio>
  tx|rx|cut` for a logic analyser; the released images do not change
  ([OpenYGE](docs/OpenYGE.md#92-pin-driver),
  [Bench console](docs/BenchConsole.md#the-telemetry-wires-pin-driver)).
- LIMIT RUN writes `LIMITnnn.CSV` in `USER/LOGS` before its report
  `LIMITnnn.TXT`, under the same number: one row a position a search
  judged, columns `row`, `search` (1 the first search of a side, 2 a
  search after a write, 3 the last check), `side` (`LOW`, `HIGH`),
  `pulse (us)`, `current (A)` (the 80ms mean, to 1mA), `voltage (V)`
  (the INA3221 window's rail voltage, to 10mV), `angle (deg)` (empty
  without an angle source), `state` (`BASE`, `FREE`, `BOUND`), `free (A)`,
  `threshold (A)` and `end point (us)` on the bound row. At most 600
  rows, about 27kB; positions judged past row 600 are counted, and the
  report's `Positions:` line names both figures. A run that judged no
  position writes the report alone. LOGS lists the CSV beside its report;
  DELETE on the CSV removes the report too. USER's empty-list line reads
  `Tests are saved as ATESTnnn, LIMITnnn and RUDDRnnn.CSV.`
  ([Servo](docs/Servo.md#installed-mechanical-limit)).
- Programming for YGE ESCs, the core in `protocols/openyge/`: the field
  map of docs/OpenYGE.md section 5.3 (`openyge_map.c`), the guard every
  outgoing frame passes (`openyge_guard.c`) and the session
  (`openyge_session.c`). The session waits 5000ms after power-on (1000
  to 20000ms), listens up to 3000ms, takes the ESC over, reads the table
  and writes every field marked CHECK or edit with a whole-table read
  before and after. Read timeout 200ms, write timeout 400ms, 3 tries,
  table read cap 10000ms. Results: OK, SILENT, NO_TABLE, NOT_KNOWN,
  CHANGED, NOT_TAKEN, PARTIAL, GUARD. The suites `openyge_map`,
  `openyge_guard`, `openyge_session` and `openyge_session_write` run it
  against a simulated ESC (`test/host/oy_sim.h`). No pin driver, link
  page or screen uses it
  ([OpenYGE](docs/OpenYGE.md#9-status-in-rcbench)).
- Programming for YGE ESCs, the settings file (`openyge_file.c`): a table
  as read written as text (type code, firmware, serial, count, every index
  with its key and value, CRC-32 checksum line), read back, and held
  against the table read last. The backup name is
  `BENCH/YGE/CONF/YGE001-<type>.TXT`. A file over 4620B, of another type
  code or count, damaged, edited, or with a value the guard refuses does
  not load; a load passes `oy_guard_approve()` on a copy of the guard.
  Suite `openyge_file`
  ([OpenYGE](docs/OpenYGE.md#91-settings-file)).
- SETUP > WIRELESS > SEARCH: UNBIND (`HOLD 2s: UNBIND`, DE
  `2s HALTEN: BINDUNG LÖSEN`), a 2s hold on the card under SCAN AGAIN, for
  the Dial, the power node and the balance node. It forgets the bound
  device: the link ends, SETUP keeps an empty address and name with a save
  asked, BOUND reads `NONE`, and no connect follows until the next bind.
  Grey with nothing bound, where a tap reads
  `NOTHING IS BOUND: NOTHING TO UNBIND`. ARMED does not refuse it; a run
  that uses the device meets it as a lost link: a Dial lost while ARMED
  is an error (SAFE, every output off), a run on the power node ends as an
  error once the dropout passes 300ms, and the balance node's readings go
  stale ([Screens](docs/Screens.md#wireless-search)).
- `hardware/mechanical/_gen_knob.py`: a rotary knob 64mm across round a
  fixed Waveshare ESP32-S3-Touch-LCD-1.85, on the dial base's bottom
  part, 56.2mm high. Printed parts `knob_case`, `knob_spacer`,
  `knob_clamp`, `knob_rotor`, `knob_bezel` and `knob_carrier` as STEP
  and STL; the rotor turns on 2 bearings 6704-2RS, and its bezel holds
  the acrylic window. An AS5600 beside 22 magnets Ø4 x 1.5mm reads
  11 x 4096 counts a turn. The display's carrier locks into the shaft
  with a bayonet. A tab on the bezel carries a grounded copper patch
  over the display's glass, to try the touch panel as the encoder.
  `--check` runs in CI and also moves the carrier through the
  bayonet's path
  ([Mechanical parts](hardware/mechanical/README.md)).
- `hardware/mechanical/`: `esp32_s3_lcd_185.step`, the Waveshare
  ESP32-S3-Touch-LCD-1.85, a round 1.85" display board 55.00mm across and
  9.70mm over all, measured from Waveshare's STEP file with
  `_measure_esp32_s3_lcd_185.py`; `bearing_6704_2rs.step`, a ball bearing
  20 x 27 x 4mm; `acrylic_disc_49_5.step`, a clear acrylic disc 49.5mm
  across and 2mm thick
  ([Mechanical parts](hardware/mechanical/README.md)).
- Screen steps of `tools/video` take the actions `press`, `down` and
  `release`, one touch over three steps, and `point`, the end of the
  bubble's line. The storyboard `stop` shows each touch on STOP that way,
  from the renderer's views `stop-down`, `stop-short-down` and
  `stop-held`. Case scenes take `estop`, keys that press the emergency
  stop's head in, and the mockup's display takes `panel` shots; `stop`
  shows the red stop button pressed, latched and released, with HWSTOP
  on the display from the view `stop-hw`. The head's latch sounds as a
  click.
- Storyboard `wurstblinker`, a joke: a remote node that swings a sausage
  out as a direction indicator, and a kinetic version that fires it out of
  a barrel at a traffic light, with a dog that jumps at the first one,
  drawn by the cartoon models `wurst`, `wurst-dog` and `wurst-kinetic` of
  `tools/video`. The two models lie as STEP files under
  `hardware/mechanical/models/parts/`, `wurstblinker_node.step` and
  `wurstblinker_kinetic.step`. Titles of every video carry a dark rim under the white
  text.
- Storyboard `origin`, the project's origin in 7 chapters: the reason,
  ideas, the plan, development, testing, the test bench and the group
  order of the rbmod carrier, with 7 posts of two RC-Network threads as
  stills.
- Storyboards `hitec-rbmod`, programming a Hitec D series servo on the
  rbmod carrier in 8 steps, and `stop`, STOP as an emergency stop in 4
  steps. The renderer draws the Hitec views on the carrier
  (`servo-hitec-read-rbmod`: PROG 5V and INA PROG 5V in the PD mini's
  place), 8 states of one write with a card in, MOVE SERVO on the
  carrier from a rig whose fixed 5V carries a reading, and 5 states of a
  latched STOP and its reset on MOTOR & ESC, for `tools/video` only. The
  firmware refuses MOVE SERVO on the carrier; `STATUS.md` lists the
  change under its open items.
- Remote servo node IOmcu (board 3): pass-through. PIO0 runs MIRROR, which
  copies each of the 9 receiver inputs to its servo output every cycle
  (13.3 to 20ns at the pad), and CAPTURE, which pushes the 18 pins' state
  on every change into a 64KiB DMA (direct memory access) ring. The new
  pages PASS (0x41) and PASS_STAT (0x42) of protocol 4.41 set each
  channel's source (OFF, PASS-THROUGH or BENCH, written while SAFE, BENCH
  at every start) and report each input's and output's last pulse, the
  frame period, missed frames, glitches (a high under 400µs or over
  2600µs) and a signal lost after 3 periods or 100ms, in windows of 50ms.
  A PASS-THROUGH output is driven only while the bank is armed for its
  channel's role (a throttle channel stays low during a surfaces-only run)
  and is low from the pass that sees SAFE. A channel on PASS-THROUGH counts as active for a
  programming session on the common rail; a session at another voltage
  sets the PASS-THROUGH ports it switches off to OFF. PIO0 holds MIRROR,
  CAPTURE and the PD mini UART. The decoder is the new module `protocols/passthru`
  ([Link, the PASS and PASS_STAT pages](docs/Link.md#the-pass-and-pass_stat-pages)).
- IOmcu, remote servo node (board 3): KST, Hitec and ESC wire sessions run
  on the common servo rail. A session's power cycle switches the master
  rail switch without the port switches and only its own port's switch
  with them. Without the port switches CONNECT is refused while another
  channel is active; with them a session at another voltage than the
  rail's switches every other port off until it ends. CONNECT is refused
  while the BEC check finds 500mV or more on any port, and on every port
  while another session holds one. The session's port is switched on only
  once the PD mini reads the session's voltage (300mV under to 150mV over,
  100ms settled, 2500ms at most), and a Hitec POWER on the node starts its
  listen when the port reads on. After a trip no session switches the
  rail on until the panel's RAIL 1. Every OFF that stands (RAIL 0,
  PORT_WANT without the session's port, SUPPLY OFF, a trip, a lost
  heartbeat) ends a session's waiting ON, and each CONNECT is judged
  against the channels as they stand at its own frame. The panel's OFF of
  the session's port waits for a write to the servo's memory, 10000ms at
  most ([Link, Programming on the common rail](docs/Link.md#programming-on-the-common-rail)).
- Node firmware: the servo role (`CONFIG_RCNODE_ROLE_SERVO`,
  `sdkconfig.servo`) for the remote servo node's ES3C28P. It polls the
  Core2350B (board 3) over UART0 at 1,000,000 baud, edges the heartbeat on
  IO21 every 20ms while a panel's KEEPALIVE is fresh, and writes ARM 0,
  RAIL 0, PORT_WANT 0 and the supply's OUTPUT 0 at the start, on STOP, on
  a Bluetooth LE disconnect, 300ms after the last KEEPALIVE and when the
  Core2350B returns after 1000ms without an answer. A THROTTLE older than
  150ms is written as 0. 3000ms without an answer pulse the Core2350B's RUN
  low for 10ms once. The console's `srv ka on` stands in for the panel's
  KEEPALIVE ([The servo node](docs/Nodes.md#the-servo-node)). The CI job
  "Node image" builds `rcbench-node-srv-merged-<version>.bin`.
- `protocols/rcnode`: role 3, `RCNODE_ROLE_SERVO`, named
  `rcbench-srv-XXXX`.
- IOmcu board 3, throttle outputs on S1 to S9: MOTOR PWM, PPM, DShot and
  bidirectional DShot. The PIO blocks are placed by fixed rules: PIO0
  holds the PD mini UART, every block runs at GPIO base 16, the outputs
  fill PIO2 and then PIO1, a programming session's line takes a block that
  holds no output and is refused while both hold one, no output goes into
  the line's block, and a 7th PPM output is refused with `WHY` SILICON.
  The INA228 on J26 is refused on an INA3221's address, 0x40 to 0x42; the
  sensor schedule reads the 9 channels and the INA228 within 690µs of bus
  time a 1ms tick
  ([Link: Throttle outputs on board 3](docs/Link.md#throttle-outputs-on-board-3)).
- The panel updates the display node (the power node on the ES3C28P,
  ESP32-S3) over Bluetooth LE from SETUP > UPDATES. The power node's row
  sends the image of the board the node's INFO names:
  `rcbench-node-pwr-<version>.bin` for the ESP32-C6-Zero (board 1),
  `rcbench-node-display-<version>.bin` (update kind 4) for the ES3C28P
  (board 2). For the display node the row reads DISPLAY NODE FIRMWARE,
  UPDATES' step DISPLAY NODE. The image is downloaded and checked as every
  device image: `SHA256SUMS`, its `.sig`, chip ESP32-S3, project
  `rcbench-node`, kind 4 and the release's version. Before the first byte
  the panel holds it to the board's chip and kind; a mismatch ends with
  `Display node update stopped: image for another board.` The node asks
  for BOOT (IO0) held 1s, as the C6 node does.
- A release publishes `rcbench-node-display-<version>.bin`, the display
  node's application, with its `.sig` and a line in `SHA256SUMS`, beside
  `rcbench-node-display-merged-<version>.bin` for USB.
- Labelled servos, groundwork: servo ids `<prefix>-<serial>` (prefix 1 to
  17 characters, serial 5 characters `00000` to `ZZZZZ`, 23 characters at
  most), the run names of a servo's folder `Servos/<id>/<kind>_NNN.csv`
  (`limit run`, `rudder auto`, `automatic test`, `servo run`; NNN 000 to
  999), the active servo and the `id` key of a run's `info` cell
  (`shared/logfile/servo_id.c`, `servo_name.c`, `servo_active.c`). No
  screen uses them yet. The settings keep 3 more strings, written to the
  settings file: `srv_pfx` (ID PREFIX, default `SERVO`, 17 characters at
  most), `prn_ble` and `prn_name` (the label printer's bind). `SERVOS` and
  the folders in it are refused as a log folder.
- Labelled servos, filing: with a servo active, LIMIT RUN, RUDDER AUTO,
  AUTOMATIC TEST and an ARMED run from SERVO write to `Servos/<id>/` as
  `limit run_NNN.csv`, `rudder auto_NNN.csv`, `automatic test_NNN.csv`
  and `servo run_NNN.csv`, each kind numbered 000 to 999 on its own, the
  report beside its CSV (`shared/logfile/servo_take.c`). A test takes its
  servo at START, a SERVO run at the arm. The `info` cell carries `id`,
  the reports a `Servo id:` line. A kind at 999 records no further run
  and the band says `Servo folder full: LIMIT RUN 999. Run not
  recorded.` The result cards print the name written and GRAPH opens it
  in its folder. The panel walks `Servos` after each mount and FILES
  change; NEW ID makes the next id and its folder
  (`firmware/panel/main/panel_servo.c`). Debug console lines `servo`,
  `servo new`, `servo id <id>`, `servo none`
  ([Servo](docs/Servo.md#labelled-servos-filing)).
- The settings list takes hold rows: a custom row with `held()` draws a
  278 x 48px button at its right that fires once after a 2s hold, flashes
  as it fires, shows its hint on a release before 2s and ends unfired when
  the finger slides off or the row locks. A custom row marked `live`
  repaints its 278 x 24px value box alone when its text changes; SETUP
  repaints the hold's button alone while its fill moves
  (`ui_setlist_hold.c`, `ui_setlist_draw.c`, `settings_draw.c`;
  `test_wireless_imu`, `test_repaint_parts`).
- A settings list ends a press held on a row, and closes an open choice
  list, when its rows change under it: the row index the press holds
  names another row then, so the release acts on none (`ui_setlist.c`;
  `test_setlist`).
- SEARCH shows the bound device's address under its name, and for the IMU
  the count of the devices the last scan heard and did not list
  (`wl_search_draw.c`).

### Changed

- The Bluetooth IMU has no screen and no SETUP tile of its own: SETUP >
  WIRELESS > IMU holds all of it. With the IMU on the entry shows Scan for
  sensor and Bound sensor, which open SEARCH as the Dial's and the nodes'
  rows do (bind, and UNBIND as a 2s hold); Last error while the last scan,
  connect or write failed; the live Angle X, Y and Z (the axis the runs
  read named so), Frames (rate and age), Sensor battery and C6 version;
  ZERO and CLEAR ZERO as taps; and CALIBRATE as a 2s hold, then the
  settings. A calibration's end shows in the band. The SETUP hub holds 7
  tiles: PANEL, SENSORS, OUTPUTS; SD CARD, WI-FI, WIRELESS; UPDATES, and
  the carrier's LAYOUT. WIRELESS' line reads `IMU, DIAL, NODES, PRINTER`
  (`imu_view.c`, `wireless_imu.c`, `wireless_pane.c`,
  `settings_screen_int.h`; `test_wireless_imu`, `test_imu_pane`).
- A servo label whose height drops a DUT NAME line shows the id joined in
  one line over DUT NAME in smaller faces: the pair of 16x28, 12x24, 10x20,
  8x16 and 6x12 with the larger DUT NAME face that fits. Where no pair
  fits, DUT NAME stands alone and the id is in the QR code only. On a
  25 x 25mm roll (200 x 184 dots, 22 dots under the code) `WING LEFT` is
  one line of 10x20 and a 23-character DUT NAME one 184-dot line of 8x16;
  on 15 x 20mm, 25 x 30mm and 30 x 30mm the id stays in 6x12 over DUT
  NAME. An empty DUT NAME, or one whose characters would all print as `?`,
  keeps the id lines; rolls that hold everything (40 x 30mm, 48 x 30mm,
  30 x 20mm, 15 x 30mm, 25 x 100mm) are unchanged (`label_layout.c`;
  `test_label_layout`, 3 new fixtures in `test/host/fixtures/label/`).

- A settings file is 32,768 bytes at most, up from 24,576; one the panel
  writes is about 12,400. BACKUP's read buffer is 32,769 bytes.

- `RUDDRnnn.CSV` has 3 more columns after its 9: `kind` (`STEP`, `VERIFY`,
  `SEARCH`), `pulse (us)` and `current (A)` (a SEARCH row's mean current,
  to 1mA), then `info`. The first 9 columns are unchanged; LOGS reads files
  of 9 and of 13 columns.
- OpenYGE specification ([OpenYGE](docs/OpenYGE.md)): section 5.3 lists
  indices 0 to 31 with values, scale, unit, writable values, access
  (identity, telemetry, raw, CHECK, edit) and sources, checked against the
  Rotorflight Lua scripts and firmware and the YGE manuals; it names 6
  conflicts between sources (index 20 pole pairs or poles, gains 1–10 or
  0–9, timing codes 16–19, freewheel values, the name of index 4, the BEC
  upper end 12.3V or 12.0V) and lists 20 ESC type codes. Section 8 lists
  16 session unknowns and 5 frame checks with the hardware step that
  settles each; the new section 10 gives the session timing (boot delay
  5000ms, request period 38ms, write period 4ms, read timeout 200ms,
  write timeout 400ms). `openyge_motor_rpm()` reads index 20 as poles,
  which gives twice the true RPM on an ESC that stores pole pairs.
- IOmcu, remote servo node (board 3) without the port switches (POWER
  `FITTED` 0): while a KST, Hitec or ESC wire session is open, a write
  that activates another channel is refused with BUSY: an OUTPUTS slot or
  BIND commit binding a driver on another output (`WHY` 6), a PROG port
  given a function on another output, a PASS `SOURCE` set to
  PASS-THROUGH. Judged at the write against the sessions open then. With
  the switches nothing changes
  ([Link, Programming on the common rail](docs/Link.md#programming-on-the-common-rail)).
- IOmcu, board 3: a port that is on when an OUTPUTS, BIND, CHAN_CFG,
  PROG or PASS write makes its output a throttle goes off in that write, before
  the next main-loop pass renders a frame on it, not one pass later.
- A plain DShot or PPM pad has its input enable cleared while its PIO
  block drives it, on every board; a bidirectional DShot pad keeps it
  ([DShot: Which pin](docs/DShot.md#which-pin)).
  `tools/pio_budget.py` reads this from the drivers: board 3's capture
  worst case is 227,680 events/s, 36.0ms of the 64KiB ring, and only 4
  bidirectional DShot outputs lap it in a 42ms flash window.

- `hardware/mechanical/`: `motor_simulator.step` runs the phase tap's lead
  out of the boot of the clip on corner C, beside the resistor's wire,
  in place of a wire on the clip's upper jaw. The 3.5mm mono plug has a
  strain relief of 3 steps, a barrel, a shoulder, a sleeve, one insulating
  ring and a tip with a groove, and is drawn at 0.6 of its size: a shaft
  of 2.1mm x 8.4mm. 39 solids, 51.05mm x 20.0mm x 62.71mm; the plug
  stands at x -11.8mm in place of -45.3mm
  (design notes now kept with the hardware tools).
- Web flasher, Done: the next-step line follows what the write kept. After
  a Dial write that kept the NVS (non-volatile storage) partition, the line
  reads that the Dial keeps its settings and its binding; after a write
  over the NVS it asks to bind the Dial on the panel. The display node,
  power node and balance node lines name both cases, since the panel binds
  a node by its address. The display node's line no longer asks for a bind
  after every write.
- Web flasher, German: device names follow the panel, Auswuchtknoten and
  C6-Funk; bind texts read binden and gebunden, as the panel's BINDEN.
- German docs and help name the bench states ARMED and SAFE in place of
  scharf and entschärft.

### Fixed

- SETUP > WIRELESS > PRINTER: SEARCH inside the 30s linger after a request
  ends the link first and scans once the disconnect is through, 2s later
  at most. A linked printer does not advertise, so the bound printer was
  missing from the list (`NONE FOUND`) until the linger ended. A request
  that runs still refuses the scan (`print_ctl.c`;
  `test_print_ctl_scan`).
- SETUP > WIRELESS > PRINTER: UNBIND, then SEARCH's BIND of the same
  printer left Roll and Labels left at `--` until the next request, with
  State still `ROLL READ` (station step H3b). A BIND now reads the roll at
  once while SAFE, after a request in work ends; the bound printer with
  its roll known is not read again. A bind of another address sets State
  back to `IDLE`, and clears Roll and Labels left also while a request
  for the old printer runs, whose end leaves them clear
  (`wireless_printer.c`, `print_ctl.c`; `test_wireless_printer`,
  `test_print_ctl_scan`).
- SETUP > WIRELESS > PRINTER: printer addresses compare as
  bleu_addr_format() writes them, capital hex digits. The console's
  `print bind` stores that form, and SEARCH marks the bound printer when
  SETUP holds its address in small letters (`print_ctl.c`,
  `panel_print.c`, `wireless_printer.c`; `test_print_ctl_scan`,
  `test_wireless_printer`).
- The 16x28 face draws `_`: it sat below the 28-row cell and drew nothing,
  so `KST_X10-00007` read as `KST X10-00007`. `tools/gen_font.py` moves a
  glyph whose whole ink falls below its cell up to the cell's last row
  (`test_gfx_faces`). Labels set `KST_X10-` in 16x28 now.
- SERVO function screens: the PORT row and the footer name the function the
  surface pins are bound as, `PPM GPIO 20` with PPM bound on GPIO 20,
  `SERVO PWM GPIO 20` with SERVO PWM, and `MIXED GPIO 20` (DE `GEMISCHT`)
  with both. They read `SERVO PWM` for every bound function before. The
  name is the catalogue's and stays English in German.

## 0.23.17 - 2026-11-23

0.23.17 is a testing release. Every firmware image the release publishes
has a detached signature `<image>.sig`, ECDSA (elliptic curve digital
signature algorithm) P-256 over its SHA-256. The panel checks the
signature of its own image and of each device image before an update and
shows the result; an image without a valid signature still installs after
a warning. The panel image carries the IOmcu images only and is 4,088,176
bytes: an update of the C6 radio, the Dial or a node downloads that
device's image of this release from GitHub, or reads it from the SD card's
`BENCH/UPDATES`. SETUP > SD CARD saves and loads the settings as a text
file in `BENCH/SETUP`. The web flasher at `/rcbench/flash/` is a wizard
with a Simple and an Advanced mode, checks the release signature of each
image in the browser, reads which firmware a connected ESP32 board runs,
and keeps a board's settings on a write. The IOmcu gains a link over UART
(universal asynchronous receiver-transmitter) and board 3, the remote
servo node's Core2350B; its image is built in CI and is not a release
asset. `hardware/` gains cases for the display node and the remote INA228
sensor node, the rbmod carrier version 2 with its 4 module boards, the
ES3C28P, a Hitec D485HW, an ESC (electronic speed controller) and motor
set and a motor simulator. Its minor number, 23, is odd. GitHub publishes
it as a pre-release and does not mark it as latest. It runs on the
ESP32-P4 panel, as 0.23.16 does; an ESP32-S3 panel stays on the 0.22 line
and is not offered it. The link protocol is 4.41, up from 4.40 in
0.23.16: 16 slots and 16 channels on the IOmcu, IDENTITY registers 7 and
8, STATUS fault bit 8 and the POWER page (0x43). The assets are
`rcbench-panel-p4-v0.23.17.zip`, `rcbench-panel-p4-v0.23.17.bin`,
`rcbench-iomcu-v0.23.17.zip`, `rcbench-iomcu-rbmod-v0.23.17.zip`,
`rcbench-c6-2.13.0.bin`, `rcbench-c6-merged-2.13.0.bin`,
`rcbench-node-pwr-0.23.17.bin`, `rcbench-node-pwr-merged-0.23.17.bin`,
`rcbench-node-bal-0.23.17.bin`, `rcbench-node-bal-merged-0.23.17.bin`,
`rcbench-node-display-merged-0.23.17.bin`, `rcbench-dial-0.23.17.bin`,
`rcbench-dial-merged-0.23.17.bin`, a `.sig` beside each of these 10
`.bin` files, and `SHA256SUMS`, which lists the ZIP archives and the `.bin`
files and no signature. Each ZIP archive holds a `.sig` beside each image
in it. After the publish, `release.yml` starts `pages.yml` on `main`,
which copies the images and their signatures to the web flasher.

A bench on 0.23.16 gets 0.23.17 over Wi-Fi: SETUP > UPDATES, RELEASES: TESTING,
CHECK FOR UPDATES, then hold the install button for 2s. With RELEASES: STABLE the
check reads `releases/latest`, which names 0.22.1, and offers nothing. At
link-up the panel offers to update the IOmcu over CAN (Controller Area Network)
when the IOmcu runs a different build. The Dial and the power and balance
nodes get their images over Bluetooth LE from SETUP > UPDATES; the panel
downloads each one when its step's hold asks for it, and needs a home
network or the file on the SD card for that. The display node's image is
loaded over USB (Universal Serial Bus). To set up a new bench, load both
boards over USB as
[First run, §1](docs/FirstRun.md#1-flash-both-boards) describes, or with
the [web flasher](flasher/README.md).

The entries below cover the 27 pull requests merged since v0.23.16: #904
to #908, #910 to #927, #930, #931, #933 and #934.

### Added

- Web flasher: the board check on Check. After a connect the page reads
  the partition table, the otadata entries and the head of the application
  the boot loader starts on an ESP32 board (4 flash reads, 3,432 bytes,
  through the flasher stub, no write or erase) and shows "Installed":
  matches, another device (named, with a warning), or cannot tell (blank,
  unknown or ambiguous firmware, a read that fails). The project names come
  from `esp_app_desc_t`, power and balance node apart by the role record of
  v0.23.13 and later. RP2350 boards are not read: their IOmcu images share
  the name `rcbench-iomcu`. A warning only: it never disables WRITE, in
  either mode; WRITE waits for the reads to end. The code, 6.7kB, loads on the first
  connect ([flasher/README.md](flasher/README.md#board-check)).
- Web flasher: the step model of a wizard (`flasher/src/tasks.ts`,
  `release.ts`, `wizard.ts`) with unit tests: 4 tasks on the first screen,
  the C6 radio repair last with a Prepare step, one release per visit from
  the panel image's default, the signature gate of WRITE per mode, the
  Core2350B in Advanced with a local file only.
- Web flasher: Advanced mode of the wizard. A switch on the first screen,
  held in the URL as `adv=1`, adds "Write a file of my own" over all 9
  boards, the Core2350B with a local file only, the release select (a
  picked release wins on every board it carries), the local file with an
  optional `.sig` file ("signature not checked" without one, WRITE
  enabled), the "Keep settings" checkbox (off writes the whole image and
  erases the settings), and WRITE on a signature that does not match under
  a red note. Simple mode keeps WRITE disabled on a mismatch and points to
  Advanced when the release list fails or "Keep settings" refuses the
  image. The Advanced code, 5.3kB, loads on the first switch
  ([flasher/README.md](flasher/README.md#advanced-mode)).
- Web flasher: the release signature of each release image. The page
  downloads `<image>.sig` beside the image and verifies it in the browser
  with Web Crypto (ECDSA P-256, SHA-256) against the embedded release
  public key, by the panel's rules: a DER signature of 8 to 72 bytes. The
  firmware step shows "signed by the rcbench release key" in green, or "no
  signature" or "signature does not match" in amber; WRITE stays possible
  in every state. A local file shows "local file, signature not checked"
  until a `.sig` is picked in the new field beside it
  ([flasher/README.md](flasher/README.md#release-signature)).

- SETUP > UPDATES: an update of the C6 radio, the M5Stack Dial, the power
  node or the balance node fetches that device's image of the release the
  panel runs when its step's hold asks for it: `SHA256SUMS` and the file
  over HTTPS on the panel's own download path, into PSRAM, the file's
  `Content-Length` held to the device's slot and its SHA-256 to its
  `SHA256SUMS` line, then the senders' checks. The update starts once the
  image passed, after the radio is off. Without a home network, or after a
  failed download, the hold reads the same file name from the SD card's
  `BENCH/UPDATES` (`HOLD 2s TO UPDATE FROM THE SD CARD`). A failed attempt
  shows on the step's card with a code: `D` for the download, `S` for the
  card, `V` for the checks
  ([Screens: Device images](docs/Screens.md#device-images)). Each image's
  release signature, `<file>.sig` beside it in the release or on the card,
  is checked with the panel image's verifier and key: while
  `RCBENCH_SIGN_ENFORCE` is 0 an image without a valid one is sent after a
  warning on the band and the step's card, and at 1 it is refused (`V07`).
- `hardware/mechanical/`: `motor_simulator.step`, a stand-in for a motor
  on an ESC's 3 motor leads: 3 resistors of 600Ω in a triangle, 400Ω
  between any 2 of its 3 crocodile clips, with the phase tap's lead on one
  clip, ending in a 3.5mm mono plug. 32 solids, 51.05mm x 20.0mm x
  78.06mm; every size is estimated from one owner photo
  (design notes now kept with the hardware tools).
- `hardware/mechanical/`: `flycolor_flydragon_lite_40a.step`, the ESC with
  its capacitor, print, power leads with an XT60 plug, 3 motor leads and
  signal lead with plug (44 solids); `tmotor_at2814.step`, the outrunner
  with its 3 leads (15 solids); and `esc_motor_set.step`, the two joined
  lead to lead, 398.2mm long. The ESC's size follows the maker's manual,
  the motor the maker's drawing; lead lengths and diameters of the ESC are
  estimated from a picture. The overlap check covers the 3 models
  (design notes now kept with the hardware tools).
- IOmcu: the link on a UART (universal asynchronous receiver-transmitter)
  beside CAN (Controller Area Network), the transport of board 3, the
  remote servo node's Core2350B. UART0 at 1Mbaud 8N1 on GPIO 0 (TX) and
  GPIO 1 (RX); one DMA (direct memory access) channel fills a 1KiB receive
  ring through a 42ms flash window; replies leave whole through a
  512-byte queue. Frames refused by the decoder count in STATUS registers 8
  and 9; registers 6 and 7 carry the CRC (cyclic redundancy check) errors
  and resyncs. The 50ms repeat and the 1000ms timeout are unchanged.
  Boards 1 and 2 keep CAN; CMake's `IOMCU_LINK` overrides the board's
  choice. The 3s report prints a `UART up` line in place of the CAN lines
  ([The UART transport](docs/Link.md#the-uart-transport)).
- IOmcu board 3, the remote servo node's Waveshare Core2350B (RP2350B):
  image `rcbench-iomcu-rsn.*` (CMake `IOMCU_BOARD=rsn`), built and checked
  in CI. Its catalogue lists 27 role pins; S1 to S9 on GPIO 16 to 32, each
  on its own PWM slice. SENSE_MAP is fixed to 3 INA3221 at 0x40 to 0x42 on
  20.0mΩ shunts, each channel with a critical alert limit of 4000mA or its
  lower SENSE_LIMIT; SUPPLY set points above 8400mV are refused, on the
  page and in a programming port's ON (ESC_WIRE, KST, Hitec); a
  programming port takes any servo output and DShot. The image has no
  link transport
  ([Link: The remote servo node](docs/Link.md#the-remote-servo-node)).
- Link protocol 4.41: IDENTITY registers 7 and 8 carry the chip's revision
  and boot ROM version; STATUS fault bit 8 says a board 3 IOmcu runs on a
  chip before the RP2350 A4 stepping, where it drives nothing and refuses
  ARM, SUPPLY ON, POWER ON and every programming session with NOT_ARMED.
  The POWER page (0x43) switches the node's servo rail and its 9 ports:
  ON wants a live heartbeat and the critical limits written, a throttle
  port takes no power (a DShot or throttle OUTPUTS slot or a DShot
  programming port on its pin) and one on that becomes a throttle goes
  off, RAIL 0 is always taken, also in a write refused for another
  register, CRIT_N low, a critical alert flag, a SENSE_LIMIT trip or a switch in thermal shutdown cuts the rail and makes the bench
  SAFE, and the BEC check flags a port at 500mV or more with the rail off
  ([Link: The POWER page](docs/Link.md#the-power-page)).
- Release signatures: every firmware image a release publishes has a
  detached `<image>.sig`, ECDSA (elliptic curve digital signature
  algorithm) P-256 over its SHA-256, beside the asset or inside its ZIP
  archive. The release workflow signs every `.bin` and `.uf2` file in one
  loop with the secret `RCBENCH_IMAGE_SIGNING`, fails a tag build without
  it, and verifies every signature against the committed public key before
  publishing (`tools/sign_images.sh`). The web flasher's folder carries the
  `.sig` beside each image ([Security policy](SECURITY.md#release-signatures)).
- The panel verifies the signature of its own image with Mbed TLS 4.1.0:
  the Wi-Fi page takes an optional `rcbench-panel-p4-vX.Y.Z.bin.sig` beside
  the image, and a download from GitHub fetches it after the image. The
  question on WI-FI and PANEL UPDATE show SIGNED BY THE RCBENCH RELEASE KEY,
  or NOT SIGNED BY THE RCBENCH RELEASE KEY with the reason. Until the stable
  release that enforces it, an image without a valid signature installs
  with the single 2s hold and that warning; a build with
  `RCBENCH_SIGN_ENFORCE=1` asks for a second 2s hold, INSTALL ANYWAY.
  The panel image grows by 7152 bytes.

- `hardware/mechanical/`: `hitec_d485hw.step`, the Hitec D485HW servo with
  the four-arm horn HD-X25, its type plate and 60mm of its lead: 3 wires,
  minus black, plus red, signal yellow, and the 3 pin plug. 126.4mm x
  36.0mm x 46.35mm over all, 37 solids. Case, ears and mounting holes
  follow the maker's dimension drawing, the rest its STEP model and data
  sheets. The overlap check covers it
  ([Mechanical parts](hardware/mechanical/README.md)).
- `hardware/mechanical/`: a variant of the display node's case for
  panel-mount XT60 with 2 screws, 59.8mm x 105.6mm x 24.4mm:
  `display_node_xt60_box` and `display_node_xt60_lid`, each as STEP and
  STL. Each short wall has the seat of the bench's front case: a wall of
  3.0mm, a recess 2.0mm deep in the flange's outline, an opening of 19.6mm
  x 12.4mm for the body and 2 insert holes 25.6mm apart in bosses behind
  the wall. The check holds the connectors' flange, body and contacts
  clear of box and board. No part is printed
  (design notes now kept with the hardware tools).
- `hardware/mechanical/`: a printed case of 2 parts for the display node
  with XT30 connectors, 59.8mm x 101.2mm x 17.8mm: `display_node_box` and
  `display_node_lid`, each as STEP and STL. It follows a tester's case,
  measured from its STL file, which closes in nominal sizes with 0.18mm
  over the board. 3 changes give real parts more room, so that the lid
  still closes on the rim: blind insert holes of 4.0mm x 6.0mm with a
  relief in place of straight holes of 3.5mm, a window with 0.5mm in place
  of 0.17mm beside the touch panel, and head recesses of 6.0mm for M3. A
  hole of 3.5mm in the floor holds the current sensor board. `_gen_display_case.py --check`, which CI runs, fails when a part
  meets the display board or the stack does not close. A tester's print
  of 2026-11-22 fits the node and goes together without binding
  (design notes now kept with the hardware tools).
- Settings backup on the card, `BENCH/SETUP`. SETUP > SD CARD ends on Save
  settings, which writes the stored settings as `SETTINGS.TXT`, and Load
  settings, which opens BACKUP: the card's settings files with their date
  and panel version, and HOLD 2s TO LOAD. A load replaces every setting
  (the file's value, or the default where the file has none), lists each
  refused line with its number, key and code, and asks for the save to NVS
  (non-volatile storage). Each save to NVS with a card in also writes
  `AUTO1.TXT` and moves the older copies on to `AUTO2.TXT` and `AUTO3.TXT`;
  a copy that does not reach the card shows once in the alert band and
  switches no output off. A panel that starts on the defaults offers the
  card's newest file over the menu once SAFE. The file is text, format 1:
  one `<key> = <value>` line a setting, the bindings of the IMU, the Dial
  and the nodes among them; the Wi-Fi home network, its password, HOTSPOT
  PASSWORD and ACCESS CODE are not in it
  ([Screens](docs/Screens.md#sd-card-the-settings-backup)).
- The SD CARD tile reads `LOGS, BROWSER WRITES, BACKUP`.
- `hardware/mechanical/`: a printed case of 3 parts for the remote INA228
  sensor node, 91.4mm x 55.4mm x 28.0mm: `ina228_node_plate`,
  `ina228_node_frame` and `ina228_node_bezel`, each as STEP and STL. 4
  screws M3 x 8 go from below through the plate and the INA228 board into
  the frame's columns, 4 screws M3 x 10 from above through the bezel and
  the display board; the 8 threads are ruthex RX-M3Sx4.0 inserts.
  Openings: 2 XT90, USB Type-C, a tool slot for RESET and BOOT, microSD,
  4 speaker slots, microphone, display window. `_gen_node_case.py` builds
  the parts with OpenCASCADE and CI checks them against the 1139 solids of
  the layout. No part is printed
  (design notes now kept with the hardware tools).
- `hardware/mechanical/`: `ina228_node_layout.step`, the boards of the
  remote INA228 sensor node in place: the INA228 module with its 2 XT90PW
  connectors at the bottom, the ES3C28P display board 0.5mm over the
  connector housings, a Matek mBEC12S buck converter (6V to 60V in, 5V
  out) beside the plus bar, not over the current path. 86.4mm x 50.0mm x
  23.7mm over all, 1139 solids, no two sharing volume. `matek_mbec12s.step`
  is the converter alone, 18.0mm x 15.0mm x 4.5mm, drawn from seller
  pictures within about 0.5mm
  ([Mechanical parts](hardware/mechanical/README.md)).
- `hardware/mechanical/`: the rbmod carrier's models carry the copper of
  the 2 outer layers, read from the board file by `_read_kicad_pcb.py`:
  280 pads, gold for their ENEPIG finish, and the tracks and vias in a
  lighter green. `rbmod_v2.step` holds 1920 solids (27.3MB),
  `rbmod_v2_smd.step` 382 (10.1MB). The reader's copper needs shapely
  2.2.0, which CI installs for the tool tests.
- `hardware/mechanical/`: `rp2350_can.step`, `ina3221_module.step`,
  `dcdc_buck_mini.step` and `usbc_pd_trigger.step`, the 4 kinds of module
  on the rbmod carrier drawn part by part with the print of both sides:
  Waveshare RP2350-CAN, INA3221 board, Mini560 buck converter, USB-C PD
  trigger board. Part places are read from straight views of the maker and
  of sellers, laid onto each board's frame, within 0.2mm to 0.5mm. The
  same models are the 3D models of the 4 footprints in the KiCad library
  and stand on `rbmod_v2.step`. The overlap check covers them
  ([Mechanical parts](hardware/mechanical/README.md)).
- `hardware/mechanical/`: `rbmod_v2_smd.step` and `rbmod_v2.step`, the
  rbmod carrier board, version 2 (80.0mm x 89.0mm): the board with its 17
  surface-mounted parts, and the same with 7 connectors and 5 modules,
  11.1mm over the board; J6 and J8 are not populated and not drawn.
  `_read_kicad_pcb.py` reads outline, holes and footprints from the KiCad
  board file into `_rbmod_v2_data.py`; the
  overlap check covers both models
  ([Mechanical parts](hardware/mechanical/README.md)).
- Link protocol 4.41: the IOmcu's bank has 16 slots and 16 channels.
  CHANNELS_HI, CHAN_CFG_HI and OUTPUTS_HI (0x3C to 0x3E) carry channels 9
  to 16 and slots 9 to 16, BIND_CFG_HI and BIND_OUT_HI (0x3F, 0x40)
  prepare them, and BIND register 2 `COMMIT_ALL` takes all four prepared
  pages as one. A slot's channel run ends at channel 16; SENSE_MAP's
  `WATCH` names outputs 9 to 16 as 0x40 to 0x47. A 4.40 panel commits slots
  1 to 8 and leaves the rest as they are; this panel sends the new pages
  to a 4.41 IOmcu only, refuses an older IOmcu a slot whose channel run
  reaches past channel 8, and its binding model still fills slots 1 to 8
  ([Link, Slots and channels 9 to 16](docs/Link.md#slots-and-channels-9-to-16)).
- Output store record version 9 (436 bytes) keeps slots 9 to 16 and
  channels 9 to 16. A version 8 record reads with slots 9 to 16 unbound
  and with every slot whose channel run reaches past channel 8 unbound; a
  kept or written slot whose run reaches past channel 16 is never bound;
  an IOmcu image older than 4.41 reads no version 9 record and starts with
  the bindings of a one-page record if the flash holds one, empty
  otherwise.
- `tools/pio_budget.py`: counts every PIO (programmable input/output)
  program in the `.pio` files under `protocols/` as pioasm 2.3.0 does and
  loads each board's programs into a model of the RP2350's 3 blocks of 4
  state machines and 32 words and 16 DMA (direct memory access) channels,
  in boot order and placed as pico-sdk 2.3.0 places them. It prints per
  block the words used and free and the state machines used, and the DMA
  channels used, for the RP2350-CAN module, the rbmod carrier and the
  planned remote servo node, and fails when a mix a board allows does not
  fit. For the remote servo node it runs 23,552 slot orders with every
  programming session. The capture ring's worst case is 8 plain DShot
  outputs at 267,200 events/s, 30.7ms of ring against a 42ms flash window:
  a plain DShot pad keeps its input enable, so its 32,000 edges a second
  reach the ring. During a programming session the capture guarantee does
  not hold: the session's pin carries its own edges, up to 1,843,200 a
  second from the Hitec precharge sampler, and the measured figures are
  marked invalid for the session; pass-through goes on, as MIRROR uses no
  ring. The tool reports each session's ring use apart. A mix the remote
  servo node's table refuses that fits the chip must break a named rule
  (SESSION_BLOCK, PPM_MAX, SLOT_PINS), or the check fails. CI runs
  `--check`.

- `hardware/mechanical/`: `es3c28p.step`, the LCDWIKI ES3C28P of the
  display node (50.0mm x 86.0mm, 10.6mm over all): board with 4 holes of
  3.2mm, touch panel, display, both flat cables' folds, and on the back
  the ESP32-S3, USB-C, microSD, the 5 wire sockets of 1.25mm pitch, BOOT,
  RESET and 103 chip parts, from LCDWIKI's STEP file and outline drawing,
  checked against tester photos within 0.3mm. The overlap check covers
  it; it has no KiCad entry, as no carrier mounts the board
  ([Mechanical parts](hardware/mechanical/README.md)).
- `hardware/kicad/tools/step_render.py`: `--from` picks the corner the
  view looks from, `--suffix` names the PNGs of a second view.
- Storyboard `rbmod-first-program`: the first programming of a bench with
  the rbmod carrier in 6 chapters, narrated, 321.22s. The panel, the
  carrier and the RP2350-CAN come from their STEP models, the releases
  page and the ESP Web Tool from captures of the pages, and the copy onto
  the drive RP2350 runs on a drawn Windows desktop
  ([Videos from storyboards](https://github.com/subtilitas/rcbench/blob/f35dd779dd0ce22230875d79963d8945affc2520/tools/video/README.md)).
- Storyboard `auto-rudder`: RUDDER AUTO setting a rudder's end points in 4
  steps, narrated, 300.77s. One 3D scene holds a wing slice with its flap,
  the IMU on double-sided gel tape, the M5Stack Dial in its base and the
  cased bench; `test/host/video_rauto.c` runs RUDDER AUTO on the host
  suites' rig, and the display and the flap follow that run.
- `tools/make_video.py`: the case models `part`, one STEP model, and
  `rudder`; `windows` over a board or case scene, a browser with captures
  of a web page, a folder, a Windows desktop with File Explorer windows
  and a pointer that clicks and drags; `tilt` and `enter` of a board
  scene; `versions` of a tour step, the versions its update screens
  show; `rauto` of a rudder scene.
- Music bed `beethoven-moonlight`: bars 1 to 4 of Ludwig van
  Beethoven's Sonata Op. 27 No. 2, first movement, as a loop of 17.76s:
  the triplets plucked over the bass octaves, then the chord of bar 5.
  The notes are read from the first edition (Vienna: Cappi, 1802). No
  storyboard uses it
  ([Videos from storyboards](https://github.com/subtilitas/rcbench/blob/f35dd779dd0ce22230875d79963d8945affc2520/tools/video/README.md)).
- Music bed `bach-cello`: the Prelude of J. S. Bach's Suite No. 1 for
  cello solo, BWV 1007, 41 bars at 4s a bar, plucked over each bar's
  lowest note. The notes are those of the Mutopia Project's edition
  Mutopia-2018/01/19-517, which its typesetter placed in the public
  domain. `phase-tap` uses it
  ([Videos from storyboards](https://github.com/subtilitas/rcbench/blob/f35dd779dd0ce22230875d79963d8945affc2520/tools/video/README.md)).
- Storyboard `phase-tap`: ESC STICK programming counted from the phase
  tap in 7 steps, narrated. `tools/video_tap.py` models the motor lead of
  a beeping ESC from the FlyDragon Lite 40A's measured beeps, simulates
  the tap (4.7kΩ, 3.0V zener, 8.2kΩ) with ngspice and runs the capture's
  hold-off and the detector of `protocols/phase_tap/tone.c` on the
  simulated edges. A plot's time axis reads in s from 2s of width, and a
  circuit draws a zener diode
  ([Videos from storyboards](https://github.com/subtilitas/rcbench/blob/f35dd779dd0ce22230875d79963d8945affc2520/tools/video/README.md#the-simulated-phase-tap)).
- Storyboard `hitec-precharge`: reading an open-drain answer on an
  RP2350 pin without a pull-up resistor, the Hitec D series PRECHARGE
  receive, in 6 steps, narrated, 348.67s, with no product named: a device that only pulls low, the 2.2kΩ
  pull-up and what it changes for the pin's other uses, one precharge and
  sample, the sampling window, one answer byte in 80 samples, and 3 logic
  analyser captures of a read of register 0x32. A `scope` scene draws
  plots and a circuit from a figure under `tools/video/plots/`.
  `tools/video_scope.py` simulates the signal wire with ngspice and
  writes the figure; its pad driver (50Ω), line capacitance (72pF), input
  threshold (1.1V) and servo output (37Ω) are fitted to the measured
  window of 40 to 213ns and to the captured pulse width of 280ns at 1.4V
  ([Videos from storyboards](https://github.com/subtilitas/rcbench/blob/f35dd779dd0ce22230875d79963d8945affc2520/tools/video/README.md#the-simulated-signal-wire)).

### Changed
- Web flasher: the size budget of the first load is 120kB (was 80kB).
  The build measures 79.9kB at the first load and 419.0kB in all; the
  total budget stays 600kB (`flasher/tools/size.ts`).
- Web flasher: the page is a wizard. The first screen offers four tasks
  (the panel, the IOmcu, a wireless device, the repair of the panel's C6
  radio); each step then has its own screen: board, prepare (C6 only),
  connect, check, write with verify, done. One release serves the whole
  visit. Simple mode writes release images only, keeps the settings, and
  keeps WRITE disabled on a signature that does not match. BACK, CANCEL
  and the browser's back move between the steps; a reload lands on
  Connect at most ([flasher/README.md](flasher/README.md)).

- Storyboard `phase-tap`: 354.27s as rendered. Its tour shows RUN and
  DONE on the Flycolor FlyDragon Lite+ 40A (views
  `motor-stick-flydragon-run` and `motor-stick-flydragon-done`); its
  cards sit under their points, and the cards of the circuit carry no
  line (`leader: false` of a label).
- Video tool: a storyboard given by its path takes its stills from
  `stills/` beside it before `tools/video/stills/`, and `--check` with a
  path checks that one storyboard. The storyboard `minircbench-build`
  and the 12 stills `mini-*.png` are in the MiniRcBench repository under
  `docs/video/`
  ([Videos from storyboards](https://github.com/subtilitas/rcbench/blob/f35dd779dd0ce22230875d79963d8945affc2520/tools/video/README.md#commands)).
- The panel image carries the IOmcu images only: 4,088,176 bytes in the
  release configuration; carrying the 0.23.16 C6, Dial and node images
  made it 3,413,248 bytes larger. The C6 radio's,
  the Dial's and the nodes' images stay release assets (`rcbench-c6-<esp_hosted version>.bin`,
  `rcbench-dial-<version>.bin`, `rcbench-node-pwr-<version>.bin`,
  `rcbench-node-bal-<version>.bin`); `release.yml` and `ci.yml` no longer
  pass them to the panel build, and the panel's options `RCBENCH_C6_BIN`,
  `RCBENCH_DIAL_BIN`, `RCBENCH_NODE_PWR_BIN` and `RCBENCH_NODE_BAL_BIN` are
  gone. The release checks the Dial's and the nodes' assets with
  `tools/c6_image.py device` in its publish job.
- The C6 RADIO, DIAL and NODE rows read `Release:` for the version they
  install, in place of `Included:`.

- Sensor node case (`hardware/mechanical/_gen_node_case.py`): 2 joints
  hold the frame's wall from moving inwards between its 4 columns. The
  plate has a lip of 1.2mm x 1.5mm all round inside the wall's lower edge.
  The wall's upper inner edge is cut off at 45 degrees, and 4 wedges of
  1.2mm under the bezel's rim lie in the cut. On a printed case without
  the joints the walls shift sideways (owner, 2026-11-22). The parts with
  the joints are not printed
  (design notes now kept with the hardware tools).
- `hardware/mechanical/models/` is sorted into 3 folders: `pcb/` (17
  models: 16 boards and the sensor node's layout), `casing/` (7 printed
  parts) and `parts/` (13 bought parts and assemblies). `_models.py` names
  each model's folder; every generator and check asks it for a path.
  `renders/` has the same 3 folders, the contact sheet `all.png` beside
  them; `step_render.py --folders` writes into them. `gen_models.py
  --check` fails on a file under `models/` or `renders/` that lies
  elsewhere. File names are unchanged.
- Dial base: the 4 screws turn into brass threaded inserts for melting
  in (ruthex RX-M3Sx4.0; owner, 2026-11-21) in place of threads cut in the
  plastic. Each boss of the top part has a hole of 4.0mm, 5.0mm deep, and
  is 7.2mm across up to 1.0mm under the ring nut; the bottom part's rim
  has a notch at each boss. The two parts weigh 37g in PLA.
- KiCad library: 4 module models have the real board's colour in place of
  green: the RP2350-CAN and the mini buck converter blue, the INA3221
  board black (owner, 2026-11-21), the USB-C PD trigger board purple, as
  three owner photos show it
  ([hardware/kicad/README.md](hardware/kicad/README.md)).
- Flap drive model (`hardware/mechanical/_gen_flap_drive.py`): the wing's
  upper skin ends 4.45mm before the flap, so the flap turns 20.3 degrees
  up; a fairing, half an ellipsoid 35.5mm long, 10.2mm wide and 8.1mm
  high, covers the rod's slot (`flap_drive_wing.step`, 7 solids). The rod
  end's neck is 2.4mm high and the arm's barrel 5.4mm across, which keeps
  them apart at -45 degrees of the arm. `posed()` gives the parts at an
  angle of the arm, and `--check` fails when two solids share volume at
  neutral or at one of 8 angles from -45 to 75 degrees.
- [hardware/kicad/README.md](hardware/kicad/README.md) limits the rule that
  boards are drawn green to the box models: the five `detail` models keep the
  real board's colour (owner, 2026-11-21, for the INA219 board, the charger
  board, the boost board and the ESP32-C6-Zero).

### Fixed

- Dial base (`hardware/mechanical/_gen_dial_base.py`): every flute is
  open. The bosses' webs, the ledge under the rim and the screw columns
  were cut to the unfluted shape and filled the flutes, 183mm3 in the
  bottom part and 10mm3 in the top part; a printed base showed it (owner,
  2026-11-21). They are cut to the fluted shape, and `--check` fails on
  material in a flute.
- Web flasher: a write to an ESP board keeps the board's settings. The
  page reads the partition table from the merged image (0xC000 on the
  panel, 0x8000 on the Dial, the nodes and the C6 radio) and writes every
  byte except the data partitions of subtype nvs, nvs_keys, fat, spiffs
  and littlefs: on the panel nvs 0xD000, 24,576 bytes, with its settings
  and bindings; on the Dial nvs 0x9000 with its bound panel. otadata is
  written, so the board starts ota_0 with the written application. A
  "Keep settings" checkbox, on by default, in English and German, lists
  the skipped ranges before WRITE; unticked, the page writes the whole
  image from 0x0. The MD5 check covers each written range. A missing or
  broken table, two tables, or a kept range that overlaps the bootloader,
  the table, an application or another partition, or is not aligned to
  4096 bytes, refuses "Keep settings" with the reason
  ([flasher/README.md](flasher/README.md#keep-settings)).
- Web flasher: no baud change on the ESP32's built-in USB Serial/JTAG
  (USB ID 303A:1001). There the change reset the chip; the page stays at
  115200 baud, which has no effect on that link. A USB-to-UART bridge
  still gets 460800 baud.
  The page's first load grows to 58.6kB, 385.3kB in all.
- Menu: the MOTOR & ESC tile carries no SIMULATED mark while the power
  node is the pack's source (SETUP > WIRELESS: Power node ON, INA228
  source NODE, a node bound), also with the IOmcu's INA228 OFF on SETUP >
  SENSORS. A bound node counts whether it is connected or not, as an
  enabled INA228 counts whether it answers or not. The tile still needs
  the IOmcu's ESC outputs
  ([Screens](docs/Screens.md#menu-marks)).
- SETUP > UPDATES > SINGLE UPDATES: the texts name the release's image in
  place of one the panel carries. The C6 RADIO row's reinstall reads
  `HOLD 2s TO REINSTALL THE C6 RADIO` (`2s HALTEN: C6-FUNK NEU
  INSTALLIEREN`); the page's note says a reinstall writes this release's
  image, downloaded or from the SD card; a tap on a grey device hold whose
  device runs a board without a release image reads `This release has no
  firmware for this device.`; the German reinstall hints of the Dial and
  the nodes name the release; the console's warning on a refused fourth
  Bluetooth LE link names the release's C6 image.
- Screen guide, menu page 2: SETUP lists the hub's tiles in hub order:
  PANEL, SENSORS, OUTPUTS, SD CARD, WI-FI, UPDATES, IMU and WIRELESS. IMU
  and WIRELESS were missing.
- Screen guide: a row of the dock's text never ends inside SD CARD, PD
  MINI, MOTOR & ESC, ESC STICK, LIMIT RUN, RUDDER AUTO, RUDER AUTO or PANEL
  UPDATE; it ends at the space before the name. The German menu page 2
  broke `SD` / `CARD`. The help suites' page check holds every
  page they open to the rule in both languages.
- RUDDER: an angle source that is on and sends no reading reads
  `ANGLE: IMU X+ NO READING` (`WINKEL: IMU X+ KEIN MESSWERT`), the words
  LIVE, TEST and LIMIT RUN use for the same state, in place of
  `NOT ANSWERING`.
- German: the WIRELESS tile reads `IMU, DIAL, SENSORKNOTEN`, devices
  in place of activities (`IMU, DIAL, LEISTUNG, AUSWUCHTEN`); the power
  and balance node names, 37 cells, do not fit the tile's 31.
- German: SERVO's LIMIT RUN keeps its English name, as LIVE, SWEEP and TEST
  do: its tile, footer tab and screen guide title, the run's card heading
  `LIMIT RUN, %u VON %u WERTEN`, `LIMIT RUN LÄUFT` and the User logs help
  read LIMIT RUN, matching the band. ENDLAGENLAUF was the German tab and
  tile under a band reading LIMIT RUN. German prose names the run itself
  Endlagenlauf ([Language](docs/Language.md#terms-that-stay-english)).

## 0.23.16 - 2026-11-21

0.23.16 is a testing release. SETUP > WIRELESS opens a SEARCH screen from
its scan and bound rows: the seconds left of a 10s scan, up to 8 found
devices with their signal strength, and a question before it binds one.
It takes the place of the found lists of the Dial and the nodes, which
opened without being drawn. A web flasher at `/rcbench/flash/` writes the
panel, the IOmcu and the wireless devices from Chrome or Edge on a desktop
computer; on 2026-11-21 it wrote v0.23.15 to a panel of chip revision 3.2
over the ESP32-P4's built-in USB (Universal Serial Bus) serial port, USB ID
303A:1001: 7,572,864 bytes in 40s.
RUDDER AUTO puts MARGIN into the pulse length and starts every run with
LIMIT RUN's search, and SERVO LIVE gains a ZERO row. `hardware/` gains the
Waveshare Core2350B and its USB adapter board as STEP models and a KiCad
part, KiCad parts for the 4 JST PH sockets of the ES3C28P, and models of a
standard size servo, the KST X10 with a flap drive and a WitMotion
inertial sensor. Its minor number, 23, is odd. GitHub publishes it as a
pre-release and does not mark it as latest. It runs on the ESP32-P4 panel,
as 0.23.15 does; an ESP32-S3 panel stays on the 0.22 line and is not
offered it. The link protocol is 4.40, up from 4.39 in 0.23.15: BENCH flag
bit 8 marks a peak speed above 65,535rpm. The assets are
`rcbench-panel-p4-v0.23.16.zip`, `rcbench-panel-p4-v0.23.16.bin`,
`rcbench-iomcu-v0.23.16.zip`, `rcbench-iomcu-rbmod-v0.23.16.zip`,
`rcbench-c6-2.13.0.bin`, `rcbench-c6-merged-2.13.0.bin`,
`rcbench-node-pwr-0.23.16.bin`, `rcbench-node-pwr-merged-0.23.16.bin`,
`rcbench-node-bal-0.23.16.bin`, `rcbench-node-bal-merged-0.23.16.bin`,
`rcbench-node-display-merged-0.23.16.bin`, `rcbench-dial-0.23.16.bin`,
`rcbench-dial-merged-0.23.16.bin` and `SHA256SUMS`. After the publish,
`release.yml` starts `pages.yml` on `main`, which copies the images to the
web flasher.

A bench on 0.23.15 gets 0.23.16 over Wi-Fi: SETUP > UPDATES, RELEASES: TESTING,
CHECK FOR UPDATES, then hold the install button for 2s. With RELEASES: STABLE the
check reads `releases/latest`, which names 0.22.1, and offers nothing. At
link-up the panel offers to update the IOmcu over CAN (Controller Area Network)
when the IOmcu runs a different build. The panel carries the images of the
Dial and of the power and balance nodes and sends them over Bluetooth LE from
SETUP > UPDATES; the display node's image is loaded over USB. To set up a
new bench, load both boards over USB as
[First run, §1](docs/FirstRun.md#1-flash-both-boards) describes, or with
the [web flasher](flasher/README.md).

The entries below cover the 11 pull requests merged since v0.23.15: #893 to
#903.

### Added

- Web flasher at `/rcbench/flash/` on GitHub Pages (`flasher/`), English
  and German, Chrome or Edge on a desktop computer. It writes the panel
  (ESP32-P4), the display node and the M5Stack Dial (ESP32-S3), the power
  node, the balance node and the C6 radio (ESP32-C6) over Web Serial with
  esptool-js 0.7.1: the merged image of a release at 0x0, then the MD5 of
  the flash against the image, then a reset. It writes the IOmcu (RP2350)
  over WebUSB through the boot ROM's PICOBOOT interface: the install image,
  slot B erased, every byte read back, then a reboot; an IOmcu with rcbench
  firmware enters BOOTSEL when its serial port opens at 1200 baud. The page
  refuses an image whose chip differs from the board or from the detected
  chip, shows tag, size and SHA-256 before WRITE, and reports the failed
  step with what to try. Size: 50.3kB at the first load, 376.9kB in all
  ([flasher/README.md](flasher/README.md)).
- `tools/flash_manifest.py`: picks the 6 newest releases and the newest
  stable one and writes the flasher's `fw/` folder from their assets, a
  manifest per release with board, chip, file, size, SHA-256 and offset;
  `pages.yml` runs it with `gh release download` (about 64MB on Pages for 7
  releases), and `release.yml` starts `pages.yml` on `main` after a release.
- The configurator's footer links to the web flasher.
- `tools/check_mutants.py`: `--check` holds the weekly mutation run's
  figures in `mutation.yml`, `STATUS.md`, `CONTRIBUTING.md` and
  `docs/Building*.md` to the mutants of the tree, run in CI; `--update`
  writes them. The run reaches about 1,869 mutants of `shared/outputs`,
  2,568 in all (428 a shard).
- `test_mutate.py` runs `mutate.py` with `mutation.yml`'s own arguments
  and fails when the run no longer lists `shared/safety` first.
- `hardware/mechanical/`: `core2350b.step`, the Waveshare Core2350B
  (RP2350B, 25.40mm x 25.40mm, 64 plated holes at 2.54mm, flash and PSRAM
  on the underside), and `core2350b_usb_adapter.step`, its USB adapter
  board (18.0mm x 18.0mm, USB-C, BOOT, RESET, 4 holes of 2.0mm), from
  Waveshare's drawings, schematic, photos and the RP2350-Tiny adapter's
  STEP file. The overlap check covers both
  ([Mechanical parts](hardware/mechanical/README.md)).
- `hardware/kicad/`: `Core2350B_Waveshare_25.4x25.4mm`, footprint, symbol
  and 3D model on four 2 x 8 headers; pads numbered as Waveshare's headers
  P1 to P4 ([KiCad library](hardware/kicad/README.md#core2350b)).
- `hardware/kicad/`: `ES3C28P_PWR`, `ES3C28P_UART`, `ES3C28P_I2C` and
  `ES3C28P_GPIO`, one symbol and one JST PH 2.0mm top-entry header
  footprint each, for 1:1 cables from the display node's ES3C28P sockets;
  `ES3C28P_PWR` feeds the ES3C28P's USB-C VBUS
  ([KiCad library](hardware/kicad/README.md#es3c28p-sockets)).
- `hardware/mechanical/`: `servo_standard.step`, a standard size servo with
  a round horn, black with the white print "Standard Servo", from an owner
  sketch with dimensions: case 40.5mm x 20.0mm x 36.3mm, 2 ears with 2 open
  mounting holes each, 49.5mm x 10.0mm apart, horn 21.0mm across. The
  overlap check covers it
  ([Mechanical parts](hardware/mechanical/README.md)).
- `hardware/mechanical/`: `wit_imu.step`, a WitMotion inertial sensor in
  its case with two slotted ears, 36.1mm x 51.5mm x 15.0mm, with the
  label's print, from a product picture with dimensions
  ([Mechanical parts](hardware/mechanical/README.md)).
- `hardware/mechanical/`: `kst_x10.step`, the KST X10 wing servo from a
  dimension drawing, and a reference layout round it built by
  `_gen_flap_drive.py`: `flap_drive.step` (carbon frame with counter
  bearing, double arm, pushrod, horn above the flap),
  `flap_drive_wing.step` (an 88mm slice of wing, RG-15 on a 230mm chord,
  with a flap hinged in the lower skin) and `flap_drive_assembly.step`. The script's `--check`, run in CI,
  fails when a file differs from the script or two solids share volume;
  `travel()` gives the flap's angle for an angle of the arm
  ([Mechanical parts](hardware/mechanical/README.md)).
- SERVO LIVE: a ZERO row (NULLPUNKT) on the READY card between PORT and
  SUPPLY, RUDDER's label and texts. It sets the zero MEASURED reads from:
  with ANGLE SOURCE AS5600 a tap takes the live count as ENC CENTER and
  asks a save, with ANGLE SOURCE IMU it asks the IMU's own ZERO. It takes
  a tap ARMED or SAFE, only with a reading from the current link on show;
  no magnet, a link loss or an IMU without a valid reading take nothing.
  Amber `ZERO NOT SET` while no zero is set, green `SET` with an ENC
  CENTER other than 0 or one taken since boot, or the IMU's zero taken.
  LIVE's OPTIONS list gains ANGLE with ENC CENTER under the profile's rows.
  LIVE's SET row moves to y 220 to 268, SPEED's track to x 716 to 1004, y
  274 to 314, with SPEED over its value left of it, the type pill to y 324
  and CENTER and RELEASE to y 360 to 408; every control keeps its height
  ([Screens](docs/Screens.md#servo)).

### Changed

- The IOmcu's update and the update of the Dial, the power node and the
  balance node refuse the supply's OUTPUT ON, PROG 5V ON and a programmer
  session's start while they run, as the C6 radio's update does; the alert
  names the running update.
- UPDATES: a bound device that is ON while Bluetooth LE cannot link it (no
  C6 link, no sync) never waits in an update run; its row reads
  `NO BLUETOOTH` / `KEIN BLUETOOTH` and the last card names it.
- PANEL UPDATE: a failed write names its reason under `Writing failed.`,
  one line per reason the console names; a radio still on and a closed
  flash gate have their own reasons.
- C6 radio: a tap on the grey hold during the restart wait reads
  `C6 radio updated. The panel restarts once SAFE with all outputs off.`
- STATUS.md: `mutate.py` on `shared/safety/heartbeat.c` makes 45 mutants,
  the suite fails on 42; the 3 others are named with the reason no input
  tells them from the original.
- RUDDER AUTO: MARGIN lies in the pulse length. 1000us and 2000us aim at
  TARGET itself, 20.0° at TARGET 20.0°; MARGIN p% writes a KST or
  Chaservo servo's PULSE LOWER 1000us - (N - 1000us) x p/100 and PULSE
  UPPER 2000us + (2000us - N) x p/100 from the NEUTRAL N it reads, each on
  the KST's 0.8us step rounded toward the center: 950.4us and 2049.6us at
  N 1500us and 10%, 750.4us and 2249.6us at 50%, 680.0us and 2180.0us at
  N 1640us and 50%. By the linear map from N each end then reaches TARGET
  x (1 + MARGIN), 22.0° at 10%, so a radio's trim past 2000us still moves
  the surface. A NEUTRAL outside 1360 to 1640us ends the run at the read
  (`NEUTRAL outside 1360-1640us`); a pulse write read back with another
  NEUTRAL ends it as a failed write. The report's margin line names a
  NEUTRAL other than 1500.0us. Every measure drives 1000us, 2000us
  and PULSE CENTER only, and the verify pass holds each end to TARGET.
  SERVO PULSES, LIMIT RUN's setting, does not change what AUTO writes.
  Where the bench's PULSE MIN and PULSE MAX are narrower than MARGIN's
  range, the run widens them to it at its end, for the session, and never
  narrows them; the report (`Bench pulses:`) and the third state line
  (`MIN/MAX 950-2050us`) name it. The first state line
  reads the pulse range and its ends, `PULSES 950-2050us: 22.0°, 22.0°`. On HITEC D SERIES and HITEC CLASSIC MARGIN is 0%: the
  card and the OPTIONS row read 0% and refuse a change (`MARGIN:
  KST/CHASERVO ONLY`), and the stored `rud_margin` stays for KST. The
  start gate reads `TARGETS MUST EXCEED 2 x TOLERANCE` and holds each
  TARGET to more than 2 x TOLERANCE, whatever MARGIN reads
  ([AUTO end points](docs/Servo.md#auto-end-points)).
- RUDDER AUTO: every run starts with LIMIT RUN's search, after the read
  session and before any other pulse: 10us steps out from PULSE CENTER to
  MARGIN's range from the read NEUTRAL (950us and 2050us at NEUTRAL
  1500us and 10%, 936us and 2036us at NEUTRAL 1640us, 1000us and 2000us on
  Hitec),
  the 1000us side first, bound at 1.8 x the free current and 0.15A over
  it, each end 25us back from the bind. It programs nothing. The run's own
  commands carry that range from the search's start to the run's end, so
  the pin reaches it whatever PULSE MIN and PULSE MAX read; PULSE MIN and
  MAX change only by the widening at the end. The READY card's RANGE row
  refuses the start where that range, symmetric about PULSE CENTER for
  every NEUTRAL from 1360us to 1640us, reaches past 2500us or below 400us
  (`MARGIN RANGE PAST 2500us`, `MARGIN RANGE BELOW 400us`), and where the
  profile's FRAME RATE leaves less than its pause after that range's
  highest pulse (`MARGIN NEEDS 301Hz OR LESS` for STANDARD PWM at 333Hz and
  MARGIN 50%); the rate itself is not changed. It holds the servo at 1000us
  and 2000us on the way, each once it or a step past it is judged free,
  and takes the first measure of each side there by the measure's settle
  rule; the run drives no separate first measure. Where the servo stands
  past the pulse it holds, a step past 1000us with PULSE CENTER at 1505us
  or the bind outside a found end, it goes to PULSE CENTER first and waits
  there, so every measure of a side reaches its pulse from the center side
  (the servo and the IMU read up to 0.33° apart by the side). LOW END and HIGH END cap every later pulse. An end inside
  1000us or 2000us is held for its angle: short of TARGET by more than
  TOLERANCE the run ends as FAIL, `STOP AT 1225us BEFORE TARGET`, with no
  value written and every output off; at TARGET - TOLERANCE or past it the
  side is measured at the end from then on, each angle scaled to the end
  pulse by the linear map, and the writes take the throw shorter, nothing
  driven past the end. An end that does not settle takes the angle of the
  last free step, scaled from the pulse it was taken at, for the STOP
  test as for the measures. A stall stretch from before a hold at 1000us
  or 2000us ends with the hold. The first state
  line reads
  `SEARCH 1230us: STEP 28 OF 100` during the search, a new fourth line the
  ends, `LOW END 995us, HIGH END FREE`, and the verify pass moves to the
  fifth. The report gains a LIMIT SEARCH section with the rule, both ends
  and one line a position (pulse, current, angle); the CSV gains one `S`
  row a position. A run with one write a side takes 130s to 187s on the
  settle tests' curves, the search 42s to 49s of it
  ([AUTO end points](docs/Servo.md#auto-end-points)).
- Host tests: `test_esc_link_run` holds the ESC_WIRE read copy's two
  bounds without the restart in `absorb()`. A fetch counts its blocks by
  the LEN it started with, and a block number from `LINK_ED_BACKUP` on
  copies nothing into the copy or past it.

### Fixed

- `hardware/mechanical/core2350b.step` and the KiCad 3D model of
  `Core2350B_Waveshare_25.4x25.4mm`: the PSRAM is a SOP-8 150mil (body
  3.9mm x 4.9mm, 6.0mm over the leads), not a copy of the 5.3mm flash;
  flash and PSRAM stand on their 16 tinned pads, 0.6mm x 2.25mm, which
  reach 4.5mm from each chip's center; the left column of chip parts and
  the parts right of the flash sit where Waveshare's underside photo
  with the PSRAM fitted shows them, within about 0.2mm. The footprint's
  fabrication layer draws the PSRAM's 3.9mm x 4.9mm body.
- `hardware/kicad/`: the pin names under the ES3C28P JST PH headers stagger
  between 2 rows, 0.8mm apart; at 2.0mm pitch "IO14" and "IO21" printed
  over each other on `ES3C28P_GPIO`.
- SETUP > WIRELESS: the found list of SCAN FOR DIAL, SCAN FOR NODE, BOUND
  DIAL and BOUND NODE opened without being drawn. SETUP's render drew a
  list's rows, strip and SAVE but no open choice list, so a tap on
  `FOUND n` showed nothing and the next tap picked or closed the hidden
  list. SETUP draws an open choice list. The rows open SEARCH in its
  place: SCAN FOR ... opens it and scans 10s, BOUND ... opens it on the
  last list; it shows the seconds left, up to 8 found devices with their
  RSSI, the bound one lit, and SCAN AGAIN; a tap on a device asks
  `BIND ...?` with CANCEL and BIND
  ([Screens](docs/Screens.md#wireless-search)). The Dial, the power node
  and the balance node share it; the views carry the scan's seconds left
  (`scan_left_s`, `bleu_scan_left_ms()`). `NO DIAL LISTED: ...` and
  `NO NODE LISTED: ...` are gone: SEARCH shows why it lists nothing.
- IMU: a scan tapped after the ARM hold and before the IOmcu reports ARMED
  reads `NO IMU SCAN WHILE ARMED: SWITCH TO SAFE FIRST` on the band. The
  controller refused it with no text; it counts the refusal in the view
  (`imu_view_t.scan_armed`).
- Link protocol 4.40: BENCH flag bit 8, `LINK_BN_RPM_MAX_OVER`, marks a
  peak speed above 65,535rpm. A peak of exactly 65,535rpm reads 65535 on
  MOTOR & ESC, a peak above it `>65535`. From an IOmcu of 4.39 or older,
  which never sets the bit, a peak of 65535 reads 65535.
- The run's driving time (`bench_totals_t.run_ms`) sums whole ms: a float
  sum of 50ms steps read 3,602.3s after 1h.

## 0.23.15 - 2026-11-18

0.23.15 is a testing release. It adds a watchdog on the IOmcu's main loop
(500ms), the cause of a refused OUTPUTS write, an UPDATES screen that leads
through the updates as steps and goes on after a restart, and an approach and
a verify pass to RUDDER AUTO. The stop controls of SUPPLY, PROG 5V and the
KST and HITEC sessions act on the press. Its minor number, 23, is odd. GitHub
publishes it as a pre-release and does not mark it as latest. It runs on the
ESP32-P4 panel, as 0.23.14 does; an ESP32-S3 panel stays on the 0.22 line and
is not offered it. The link protocol is 4.39, up from 4.37 in 0.23.14. The
assets are
`rcbench-panel-p4-v0.23.15.zip`, `rcbench-panel-p4-v0.23.15.bin`,
`rcbench-iomcu-v0.23.15.zip`, `rcbench-iomcu-rbmod-v0.23.15.zip`,
`rcbench-c6-2.13.0.bin`, `rcbench-c6-merged-2.13.0.bin`,
`rcbench-node-pwr-0.23.15.bin`, `rcbench-node-pwr-merged-0.23.15.bin`,
`rcbench-node-bal-0.23.15.bin`, `rcbench-node-bal-merged-0.23.15.bin`,
`rcbench-node-display-merged-0.23.15.bin`, `rcbench-dial-0.23.15.bin`,
`rcbench-dial-merged-0.23.15.bin` and `SHA256SUMS`.

A bench on 0.23.14 gets 0.23.15 over Wi-Fi: SETUP > UPDATES, RELEASES: TESTING,
CHECK FOR UPDATES, then hold the install button for 2s. With RELEASES: STABLE the
check reads `releases/latest`, which names 0.22.1, and offers nothing. At
link-up the panel offers to update the IOmcu over CAN (Controller Area Network)
when the IOmcu runs a different build. The panel carries the images of the
Dial and of the power and balance nodes and sends them over Bluetooth LE from
SETUP > UPDATES; the display node's image is loaded over USB (Universal Serial
Bus). To set up a new bench, load both boards over USB as
[First run, §1](docs/FirstRun.md#1-flash-both-boards) describes.

The entries below cover the 26 pull requests merged since v0.23.14: #865 to
#890.

### Added

- IOmcu: the RP2350's watchdog on core 0's main loop, 500ms
  (`shared/safety/loop_watch.c`). A core 0 that stops passing the loop (a
  fault, a `panic()`, a loop that does not end) is reset: every pad is
  released, so PWM and PPM stop, and the start after it drives the
  programming ports' 5V low and switches a PD mini left on off within
  3,500ms. The watchdog is fed once at the top of a pass and right before
  every flash window, so a reset does not fall into an erase or a program.
  It is enabled at the first pass, on a trial boot after the BUY, and never
  in the bench console build (`IOMCU_CONSOLE=ON`). With the datasheet
  maxima of the module's flash (Puya P25Q32SH: 30ms a sector erase, 2.5ms
  a page program) the longest time between two feeds sums to 108,250us.
  The console's reset line reads `LOOP_WATCHDOG` after such a
  restart.
- Link protocol 4.39: STATUS fault bit 7, `LINK_FAULT_WATCHDOG`, set from
  the start after a restart by the IOmcu's watchdog until a CLEAR. The
  panel takes the bit as an error (bench SAFE, supply output off), shows
  `FAULT 80`, the alert `IOMCU RESTARTED (WATCHDOG)` (German `IOMCU NEU
  GESTARTET (WATCHDOG)`) and a line of its own in the FAULT box.
- `tools/check_loop_waits.py` reads calls of functions with `_blocking` in
  their name as a sixth kind of finding, `block`; the allow list names the CAN
  controller's SPI transfers and the spin lock between the two cores.

- UPDATES: a step model (`shared/ui/upd_wizard.c`) puts the updates in the
  order PANEL, IOMCU, C6 RADIO, DIAL, POWER NODE, BALANCE NODE. From the
  live state of each it names every step's state, the current step and its
  one control. The device rows' feed tells a device that is not bound from
  one that is bound and not connected.
- Panel: the run note in NVS (non-volatile storage), key `run_note` beside
  the restart note: an update run that goes on after a restart. The panel
  install writes it once the image is written whole and checked, the C6
  radio's update on success. Each start reads it once: a note of another
  layout, a corrupt one or one that names another version than the
  running build (a rollback) is erased and is no run; otherwise the start
  spends one of 2 openings.
- UPDATES after a restart: while an update run stands, UPDATES opens by
  itself once per start on the menu, with the bench SAFE, the supply output
  off, Wi-Fi off and no install under way; the alert band names what holds
  it back (`Update run: UPDATES opens once SAFE with the supply off.`). A
  step whose IOmcu or bound device is not connected yet waits and goes on
  once it links. The run ends on the home tag or when no step is left, and
  a run opens UPDATES at 2 starts at most. The start-up check does not run
  during a run.
- SETUP > WIRELESS > IMU: IMU settling time (`imu_settle_s`, 0.5 to
  10.0s, default 3.0s) and IMU precision (`imu_prec`, 0.05 to 1.00°,
  default 0.10°), the settle rule of a RUDDER AUTO measure on the IMU.
- RUDDER AUTO: the approach. Every measure first drives the servo to the
  pulse it comes from and waits there by the same rule (phase APPROACH):
  each end, in the main pass and in the verify pass, from PULSE CENTER,
  the verify pass's center from 2000us. The same servo value read up to
  0.33° apart by the side it was reached from.
- RUDDER AUTO: the verify pass. A run that wrote measures 1000us, 2000us
  and PULSE CENTER once more with the same rule and ends at the center;
  each end within TOLERANCE of its goal and the center within TOLERANCE
  of ZERO pass, one outside ends the run as FAIL (`1000us outside the
  tolerance at verify`, `2000us ...`, `center outside the tolerance at
  verify`). The box's fourth line shows the three, the report a VERIFY
  section, the CSV three rows with `V` in the write column. A run that
  wrote nothing does not verify.

- OUTPUTS: a write the IOmcu refuses says why. The link protocol is 4.38:
  BIND (0x30) has register 1, `WHY`, the cause of the last refused write
  to CHAN_CFG, OUTPUTS, BIND_CFG, BIND_OUT or BIND, 13 causes. The panel
  reads it after a refused write from a 4.38 or later IOmcu, and the
  reason line of both views shows it while LAST WRITE reads `REFUSED` and
  no other line stands, for example `REFUSED: NO PIO OR PWM SLICE FREE`.
  An older IOmcu gives `REFUSED` without a cause.

### Changed

- Servo test: the stall limit has one name, the OPTIONS row's `Stall
  threshold`, German `Blockierschwelle`. The abort reason reads `above
  Stall threshold for 1s` (`1s über Blockierschwelle`), the report line
  `Stall threshold  highest 0.077A, limit 2.00A: PASS`
  (`Blockierschwelle Höchstwert 0.077A, Grenze 2.00A: ...`), the note on
  the AUTOMATIC TEST card and in the report `Stall threshold 2.00A must be
  below current limit 2.00A` and `Stall threshold 2.00A must be below
  INA3221 range 1.638A` (`Blockierschwelle 2.00A: muss unter
  Strombegrenzung 2.00A`, `Blockierschwelle 2.00A: muss unter
  INA3221-Bereich 1.638A`). `STALL AT` and `BLOCKIERT AB` are gone.
- RUDDER AUTO's report: the programming head reads `PROGRAMMING (end
  points)`, German `PROGRAMMIEREN (Endpoints)`; each line below names its
  unit, `(counts)` on a Hitec D series servo, `(raw value)` else.
- IOmcu update: the question on the menu is gone. An IOmcu that runs
  another build opens UPDATES at step 2 (IOMCU), once per offer, on the
  menu with the bench SAFE, the supply output off, Wi-Fi off and no panel
  install under way; its 2s hold starts the update. SKIP THIS STEP or the
  home tag that leaves UPDATES declines the offer until the panel
  restarts. The band lines name UPDATES (`IOmcu runs a different build.
  UPDATES opens once SAFE with the supply off.`). The progress returns to
  UPDATES. An update run and an offer due together open UPDATES once, and
  while the run waits the band carries its line only.
- FILES (LOG > FILES > FILES): RESCAN selects each pane's newest file, the
  run log or report with the highest run number, as LOGS ranks runs. The
  rows stay in name order and each pane keeps its page; the list scrolls
  the selected row on screen. A newest file on another page brings the
  page PREV or NEXT reaches from the page shown. Folders and files without
  a run number are never selected; a folder without runs keeps its
  selection. The way back into FILES and the Wi-Fi page's RESCAN keep each
  selection on its entry.
- M5Stack Dial: a title that the 8x16 face does not hold inside radius 101
  (12 to 14 cells) is drawn in the new 6x12 face, so PANEL UPDATE shows
  whole instead of as PANEL UPDAT. Only a title of more than 14 cells is
  cut. The 6x12 face holds the same 104 glyphs as the other text faces and
  adds 7,522 bytes to the Dial's image, 850,800 bytes in all.
- UPDATES: a tap or a hold on the grey HOLD 2s TO UPDATE THE IOMCU shows
  the section's line on the alert band, for example `IOmcu runs the build
  included on this panel.`, as the grey holds of the C6 radio and the
  devices do. It gave no answer before.
- OUTPUTS board view: a grey key whose pin is held draws its number in
  16 x 28 over a tag in 8 x 16 that names the holder: `ESC` (MOTOR PWM and
  the four DShot entries), `SERVO`, `PPM`, `PORT` or `PORT1` to `PORT4`,
  `BUS`, `PD` and `TAP` (German `PHASE`), at most 5 cells. A grey key
  without a tag is one the selected protocol cannot add. The Dial names a
  tagged key with its tag, `GPIO 7 ESC`. The grid view draws the name of a
  pin another protocol holds in full ink in every protocol's view, not only
  on OFF.
- OUTPUTS: a tap on a pin another protocol holds asks to move it to the
  protocol selected, in both views. A card over the board, or beside the
  tapped cell on the grid and the rbmod carrier, names the pin and its
  holder, what the holder keeps, the channel's new role when it changes and,
  in amber, the lead that gets the new signal from the next ARM. A tap on
  MOVE PIN writes the binding once, with every channel number kept; CANCEL,
  the home tag or a press off the card writes nothing, and the card closes
  when the binding changes under it. Moving the pin back is the undo. A tap
  on a pin that asks nothing says why under the count: a programming port's
  pin (`GPIO 13: PROG PORT 1. FREE IT ON ITS ENTRY`), a pin of the sensor
  bus, the PD mini or the phase tap with the screen that sets it, OFF
  selected (`GPIO 7: DSHOT600. PICK A PROTOCOL FIRST`), a full protocol or
  a PWM rule the move breaks.
- UPDATES: the IOmcu section and its hold, the C6 RADIO row with its
  reinstall and the WIRELESS DEVICES entry with its page move to the new
  page SINGLE UPDATES, opened from the row Single updates in OPTIONS. Each
  keeps its place, 2s hold and gates; BACK in the footer and the home tag
  close the page, and leaving UPDATES ends a hold under way without
  starting anything.
- UPDATES leads through the updates as steps: PANEL, IOMCU, C6 RADIO,
  DIAL, POWER NODE and BALANCE NODE in a list under CHECK FOR UPDATES,
  each with its version and a tag (`NEXT`, `CURRENT`, `LATER`, `FAILED`,
  `SKIPPED`, `NOT CONNECTED`, `NOT BOUND` and others). The card on the
  right shows only the current step: its versions, what its update does,
  why it waits, the last failed attempt's reason, and its one control, a
  2s hold, grey with the reason on the band while a gate holds it. HOLD 2s
  TO DOWNLOAD & INSTALL moves from the footer to PANEL's card. SKIP THIS
  STEP passes a step until the panel restarts; on the IOmcu's step it
  declines the IOmcu's offer as CANCEL on its question does. With no step
  left the card reads `All firmware is current.` and names the steps not
  connected, not updatable and skipped, with SHOW SKIPPED STEPS. CANCEL
  UPDATE stands in the footer while a device's transfer runs. OPTIONS is
  grey while any update runs as well. The panel hands the card the IOmcu's,
  the C6's and each device's last failure and whether an update run stands
  after a restart.

### Fixed

- SUPPLY's OUTPUT OFF and PROG 5V OFF, and on the HITEC session MOVE
  SERVO's ON and the FIND STOP key whose side searches, stopped under a
  lone finger only when it lifted inside the control: a finger that slid
  off stopped nothing, and on HITEC neither did a touch loss under the
  press. Each acts on the press of every contact, the first included; the
  release asks nothing. The HITEC session names both controls to the
  router, so a press on one under the alert band or the help box stops,
  and SERVO hands it through a press held on WRITE or on a panel.
- ABORT on the KST and HITEC sessions' PORT row and PORT PWM OFF on
  OUTPUTS acted on a completed tap. Both act on the press of every
  contact, as the ESC session's ABORT does.
- A press on OUTPUT, on PROG 5V, or on ARM on MOTOR & ESC and SERVO,
  between the hold's ask and the answer started a second hold. The button
  reads OUTPUT OFF, PROG 5V OFF or DISARM from the ask on, and a press
  takes the ON or the ARM back.
- PD mini pin driver: `pd_uart_send()` waits for nothing. It writes a
  request into the transmit FIFO's 8 entries whole, or sends none of it
  when the entries free are fewer than its bytes (`pdmini_tx_fits()`); it
  called `pio_sm_put_blocking()` from the IOmcu's main loop.
- STOP reset: a STOP pressed 24.86 days (2^31ms) or more after the previous
  STOP or contact break is reset by its own 2s hold, and a STOP that stands
  that long is reset by one hold. The reset machine forgets the latest STOP
  or break after 60000ms and keeps the 500ms floor as a flag.
- FAULT 10 and the HWSTOP chip show again from 1000ms after a STOP reset for
  the rest of the uptime; the grace hid them from 24.86 to 49.71 days after
  a reset.
- A reset hold of STOP that is refused (a second touch on STOP or a contact
  break inside the hold) raises the alert `STOP not reset: a second touch or
  a touch dropout broke the hold. Hold STOP 2s again.`
- IOmcu: a flash window of 17 to 25ms (an erase of the output store, a
  sector of an IOmcu update) no longer makes the heartbeat monitor reject
  the line for 80ms. The loop tells the monitor the window's length and the
  monitor adds it to the two intervals beside the edge sampled after it:
  no FAULT 10, no arm latch, no refused ARM or supply ON.
- Settings: the number grid is counted in decimal. `sup_v_max` and
  `sup_v_start` reach 21.00V in 885 steps from 3.30V (point 885 was
  20.999998 and took one more step that changed no digit), and the defaults
  of `rud_zero` and `bal_trial_g` are grid points.
- A touch loss while an ARM is handed to the screen has one answer from
  both places that look for it: a stop (heartbeat withheld until the next
  ARM, bank SAFE, supply output off) with `Touch signal lost while switching
  to ARMED. Stopped.` The texts `ALERT_TOUCH_ARM_AGAIN` and
  `ALERT_TOUCH_LOST_STOP` are removed.
- Charge and energy totals: the running sums of SUPPLY, of a SERVO run's
  rail and of BENCH without the INA228's totals are double. A float sum
  of 50mA in 50ms steps added 35mAh an hour from 4,096mAh and nothing
  from 16,384mAh.
- A speed above 65,535rpm read 65535 as a valid reading. The IOmcu clears
  the rpm valid bit and the register holds 65535; MOTOR & ESC shows
  `>65535` for the speed and for a peak of 65,535rpm or more, and the
  log's `rpm` cell holds `>65535`. LOGS reads a cell that begins with `>`
  as the number after it, so the column stays numeric.
- IMU: a link that ended in the 50ms between two commands of a group
  (unlock, register writes, SAVE) left the rest in the outbox. At the next
  connection the register write and SAVE went without their unlock, and
  the write was not due again. The rest is dropped, and the whole group is
  sent again at the next connection. A calibration's exit is covered the
  same way.
- IMU: SCAN FOR SENSORS, SCAN AGAIN and SERVO's SEARCH FOR IMU start no
  scan while ARMED (`NO IMU SCAN WHILE ARMED: SWITCH TO SAFE FIRST`), and
  a running scan stops at the switch to ARMED, as the Dial's and the
  nodes' scans do. A scan that waits for Bluetooth LE is dropped by `NO
  BLUETOOTH ON C6`, by CLOSE and by ARMED.
- Hitec MOVE SERVO: the live line showed 995mA to 999mA of each ampere as
  x.99A. The current is rounded once to 10mA: 1,996mA reads `2.00A`.
- UPDATES: a check that started beside a wireless device's transfer took
  the card, the device's ask and CANCEL UPDATE away for up to 30s. The
  check's gate counts a wireless device's update, as the IOmcu's and the
  C6 radio's: CHECK FOR UPDATES is grey with
  `Waiting for the wireless device update to finish.`, the start-up check
  waits, and a check under way ends when such an update starts. In the
  step model an update outranks PANEL's check as the current step.
- UPDATES: the last card's heading follows the steps. `All firmware is
  current.` shows only with PANEL checked and `CURRENT` and every other
  step `CURRENT` or `NOT BOUND`; `Not checked for a panel release.` with
  PANEL `NOT CHECKED` or `FAILED` and the rest so; `No step is open.` with
  a step skipped or without an update here.
- UPDATES: a bound Dial, power node or balance node whose switch on
  WIRELESS is OFF no longer waits in an update run with `Switch the Dial
  on and keep it within range.` Its row reads `OFF`, the step is passed
  and the last card names it.
- UPDATES: after an install that failed behind a checked download, step 1
  stayed on `UPDATING` with `Download checked. Installing now.` and
  OPTIONS grey until the next check. The download's result becomes a
  failed install (`WA_GOT_INSTALL`): PANEL reads `FAILED`, the card says
  `The installation failed. The panel firmware is unchanged.` and
  `CHECK FOR UPDATES offers the release again.`, and OPTIONS and the later
  steps are live.
- RUDDER AUTO refuses the start while a goal, TARGET x (1 + MARGIN), does
  not exceed 2 x TOLERANCE: `GOALS MUST EXCEED 2 x TOLERANCE` on the
  card's first line and the alert band, before a part is switched. With a
  goal of TOLERANCE or less a servo that never moved ended PASS, and with
  a goal under 2 x TOLERANCE two end pulses deflecting to one side did.
- SERVO: the Dial's 1s hold ends a test, a LIMIT RUN and a RUDDER AUTO
  run in every phase. The hold did nothing while the run held the bench
  SAFE for its programmer session, in its ARM phase, or ended only the
  supplies between the run's SAFE request and its read-back; the run then
  armed again by itself. The hold also takes back an ARM that is on its
  way.
- C6 radio update: from its start to the panel's restart the supply's
  OUTPUT ON, PROG 5V ON and a programmer session's start are refused with
  an alert, as ARM is. No update starts while a servo or ESC programmer
  holds a port. After a success the update run's note and the restart wait
  for a bench that is SAFE with the supply output and PROG 5V off and no
  programmer on a port; the band reads `C6 radio updated to <version>. The
  panel restarts once SAFE with all outputs off.`. From the success to the
  restart the C6 step shows no live hold.
- Panel flash writes: an ARM queued earlier in a frame holds back that
  frame's settings save, Wi-Fi settings write, run note erase and trial
  keep.
- Panel install: the wait for the control task is 1500ms, above one
  unanswered link exchange of 1000ms. A wait that runs out ends the
  install with `install of <version> failed: the control task did not stand still` on
  the console, with nothing written.

- LOGS: a rising first column named as a counter (`step`, `row`, `index`,
  `sample`, `count`, `n`, `#`) is no time axis. `RUDDRnnn.CSV` plots
  against the row index; its header showed `5.00s   1Hz` for 6 steps.
- LOGS: a time unit after an underscore in the header is read (`time_ms`,
  `t_us`, `elapsed_s`). 4s of rows under `time_ms` opened as 4,000s.
- LOGS: DELETE is refused while the bench is ARMED or a run is being
  logged, as every write in FILES, with `Bench ARMED. The card is
  read-only.` or `A run is being logged. The card is read-only.` An ARM or
  a run that starts while the question is open refuses its DELETE.
- LOGS: the USER tab's line and the help name `RUDDRnnn.CSV`.
- FILES: a COPY blocked by a leftover `<name>.NEW` names `<name>.NEW` in
  `... already exists there.`
- FILES and SETUP > SD CARD: `BENCH/BALANCE` is a FIXED folder (no RENAME,
  no MOVE) and is refused as a log folder, as the other bench folders.
- FILES: a SAVE over a file that grew after its checksum was read is
  refused as changed. A row the balance node's solve appended to
  `BALANCE.CSV` during the save is kept.
- Bus fault screen: the German titles are `CAN-BUS-FEHLER` and
  `VERBINDUNG VERLOREN`.
- BATTERY: a cell count outside 1 to 14 is taken as no pack.
- RUDDER AUTO on the IMU took the angle while the sensor still crept
  after the step: the BWT901CL in 6-AXIS passes the 500ms still test 0.6s
  to 2.3s after the surface arrives, 0.8° to 0.9° from where it settles,
  so a run passed with ends 0.63° and 1.04° off the goal at a 0.5°
  tolerance. A measure on the IMU also waits until the readings over
  the last IMU settling time span IMU precision or less: with the defaults
  the angle lies within 0.07° of the settled value, taken 6.5s to 10.4s
  after the surface arrives. The measure's wait grows by 10,000ms plus the
  settling time, 16,000ms with the defaults; `surface not settled in
  time` replaces `surface not still within 3s`.
- STOP's reset: a frame longer than 100ms at the press let the 2s hold
  complete up to 250ms early on the panel's frame clock, and the control
  task refused it (less than 1900ms after the press) with the fill full
  and no reset. The frame that dispatches the press and the frame after
  it add nothing to the hold, so it completes 2000ms or more after the
  press, 2 frames later than before at an even frame rate.
- ESC signal-wire session: READ AGAIN with edits not written opens a page
  with `Edits not written are lost.` and reads on a 2s hold; with no edit
  the tap reads.
- ESC signal-wire session: HOLD 2s: NO BACKUP stands for the write it
  confirms. The next write saves the session's backup if the card has
  none, then its record `ESCW.TXT`, and asks again when the card refuses.
- ESC signal-wire session: a refused settings file and a refused restore
  name the reason in words with the code and, for a file, the line:
  `File refused, code 15, line 4: no field or line has this name.`
  `docs/EscWire.md` lists the 18 file codes and the 11 restore codes.
- ESC signal-wire session: timing and temperature rows, lists and the
  keypad show `°` and `°C`; ESCape32's timing help line gives 0.9375° to
  29.0625°. Bluejay's bytes 0x04 and 0x09 have the help line of the
  layout's own field. CONNECT's TARGET row takes no tap while no throttle
  slot and no DShot port is bound.
- RECEIVER: RATE is the frames of a window of at least 1000ms divided by
  its length and reads `---` for the first second and after a silence. A
  dropout draws a line in all sixteen lanes. In NO SIGNAL the last values
  are faint. FAILSAFE, FRAME LOST, DIGITAL and RAW DATA's counter names
  come from the text table.
- ESC link: a fetch of the read copy keeps the block count of the length
  it started with, so a shorter length reported during the fetch copies
  nothing past the image (64 bytes before). A STOP acknowledged in place
  of a command the page never took ends the request as dropped, not as
  done.

- Bidirectional DShot: a slot is bound in the first PIO block, PIO2 down
  to PIO0, with two adjacent free state machines and 16 free instructions.
  The slot orders DSHOT, bidirectional, bidirectional and three DSHOT then
  one bidirectional were refused with 2 blocks empty, and the whole
  OUTPUTS write with them.
- OUTPUTS: the reason line names the tap made last. A refused tap on a
  free key kept the line of the tap before it (`GPIO 13: PROG PORT 1. FREE
  IT ON ITS ENTRY` over `PPM USES 1 PIN`).
- OUTPUTS: for 400ms after MOVE PIN or CANCEL closes the card, a press
  inside the card's former box is spent. On the grid view of a learned
  board with 15 or more pins, the second tap of a double tap on MOVE PIN
  bound the cell under the button.
- OUTPUTS: a press on PORT PWM OFF with the pulse on is not spent by the
  400ms box of a closed MOVE PIN card. The pulse stops on the press.
- Alert band: a notice that waits behind an alert is dropped after 30s
  (`UI_NOTICE_WAIT_S`) and on a change of screen. Behind a held alert the
  reason of a refused tap showed after any time, on any screen.
- LOGS: the plot's header line of a file without a time column gives the
  name and the rows (`RUDDR012.CSV   6 ROWS`). It gave a duration and a
  rate counted from the row index (`5.00s   1Hz`).
- German texts: `2s HALTEN ZUM AUSLESEN` on the ESC signal-wire session's
  READ AGAIN hold and `PIN NICHT AUSGELESEN` on ESC STICK's tag follow the
  glossary of `docs/Language-de.md`.
- SERVO limit run: the line `%s LEFT %u RIGHT %u` declares 34 cells, the
  longest phase name with two 16-bit values; `test_text_formats` measures
  it with those arguments.
- IOmcu: a channel whose role changes reads its new rest on the CHANNELS
  page; the register kept the command written under the old role.
- IOmcu: a stored OUTPUTS slot with a driver number above 4 or a pin above
  GPIO 63 starts unbound. A pin register above 255 was narrowed to 8 bits
  and bound another GPIO.
- Help and comments: on the rbmod carrier the bound outputs take slots and
  channels in the order PWM01 to PWM04; the texts said slot n is PWM0(n+1).
- UPDATES: from the end of a C6 radio update to the restart after it, a
  C6 on the carried version (a reinstall) read `CURRENT`, so the last card
  showed `All firmware is current.` with the amber line `Waiting for the
  IOmcu update to finish.` beside an IOmcu step that read `CURRENT`. C6
  RADIO now reads `CHECKING` and stays the current step until the restart.
  The line under a grey CHECK FOR UPDATES names the update that holds it
  (`upd_c6_holds()`, the IOmcu's section, a device's row) and reads
  `Waiting: a check or installation is already running.` when no step
  shows one. The gate itself is unchanged.

## 0.23.14 - 2026-11-15

0.23.14 is a testing release. It adds a switch-off to the M5Stack Dial (a 5s
hold of the screen button, then the choice OFF or KEEP ON), turns the Dial's
knob the right way round and ends a device update at once when the device has
no update service. The hardware files are licensed CC BY-NC-SA 4.0. The video
tool gains storyboards for the Dial, the rbmod carrier and the MiniRcBench.
Its minor number, 23, is odd. GitHub publishes it as a pre-release and does
not mark it as latest. It runs on the ESP32-P4 panel, as 0.23.13 does; an
ESP32-S3 panel stays on the 0.22 line and is not offered it. The link
protocol is 4.37, unchanged from 0.23.13. The assets are
`rcbench-panel-p4-v0.23.14.zip`, `rcbench-panel-p4-v0.23.14.bin`,
`rcbench-iomcu-v0.23.14.zip`, `rcbench-iomcu-rbmod-v0.23.14.zip`,
`rcbench-c6-2.13.0.bin`, `rcbench-c6-merged-2.13.0.bin`,
`rcbench-node-pwr-0.23.14.bin`, `rcbench-node-pwr-merged-0.23.14.bin`,
`rcbench-node-bal-0.23.14.bin`, `rcbench-node-bal-merged-0.23.14.bin`,
`rcbench-node-display-merged-0.23.14.bin`, `rcbench-dial-0.23.14.bin`,
`rcbench-dial-merged-0.23.14.bin` and `SHA256SUMS`.

A bench on 0.23.13 gets 0.23.14 over Wi-Fi: SETUP > UPDATES, RELEASES: TESTING,
CHECK FOR UPDATES, then hold the install button for 2s. With RELEASES: STABLE the
check reads `releases/latest`, which names 0.22.1, and offers nothing. At
link-up the panel offers to update the IOmcu over CAN (Controller Area Network)
when the IOmcu runs a different build. The panel carries the images of the
Dial and of the power and balance nodes and sends them over Bluetooth LE from
SETUP > UPDATES; the display node's image is loaded over USB (Universal Serial
Bus). To set up a new bench, load both boards over USB as
[First run, §1](docs/FirstRun.md#1-flash-both-boards) describes.

The entries below cover the 7 pull requests merged since v0.23.13: #847,
#857 to #860, #862 and #863.

### Added

- M5Stack Dial: a 5s hold of the screen button beeps (600Hz, 150ms) and
  the face blinks red, 500ms red and 500ms dark: `RELEASE NOW TO SWITCH
  OFF`, `HOLD ON TO UNBIND`. A release before 10s opens the choice
  `KEEP ON` / `OFF`, the focus on `KEEP ON`; a turn moves the focus, a
  press takes it, and a 1s hold or 10s without input takes `KEEP ON`.
  `OFF` drives GPIO46 low and the power drops on the cell; on USB the Dial
  stays on and shows its faces again. The 10s hold forgets the bound panel
  and opens no choice. Neither the warning nor the choice sends a
  turn, PRESS or HOLD to the panel.
- `tools/make_video.py` renders a storyboard under `tools/video/storyboards/`
  into an MP4 video: the case as a 3D model, the panel's screens from the
  host renderer with pointer bubbles, and a recap. Storyboard `kst-rbmod`
  shows programming a KST servo on the rbmod carrier in 8 steps and 100.4s;
  storyboard `features` shows every screen of the bench in 8 chapters and
  755.92s. `tools/video_audio.py` computes the sound track: synthesizer
  pads and one sound per event, no percussion. `tools/video_voice.py`
  narrates a storyboard with the Kokoro text-to-speech model on the
  machine. `tools/video_cad.py` converts the case's STEP assembly into
  the model the opening of `features` shows
  ([Videos from storyboards](https://github.com/subtilitas/rcbench/blob/f35dd779dd0ce22230875d79963d8945affc2520/tools/video/README.md)).
- Storyboard `rbmod-rework`: the rework of a rev 1 rbmod carrier in 4
  steps and 83s. A `board` scene draws a circuit board flat, with a net
  lit up, a track cut, a wire and a part soldered across two pads;
  `tools/video_board.py` converts a KiCad board file into the board it
  draws, each module with the parts, prints and pin names of its spec
  under `hardware/kicad/modules/`. `--keep` keeps the captured parts per
  scene, so that a changed scene is captured alone; a kept part of
  1024 bytes or less is captured again ([Videos from storyboards](https://github.com/subtilitas/rcbench/blob/f35dd779dd0ce22230875d79963d8945affc2520/tools/video/README.md)).
- Storyboard `minircbench-build`: building a MiniRcBench in 10 steps,
  narrated, 505.57s. A `case` scene with the model `mini` draws the bench
  from its assembly, seats its components, shows stills on its display
  and rolls it over; `tools/video_cad.py --parts` converts a STEP
  assembly with one node a component. A wire of a `board` scene can be
  `thin`, a `fit` of the kind `link` is a 0402 chip resistor taken off
  the board; the inset `latch` shows a contact leaving a 1.0mm plug
  ([Videos from storyboards](https://github.com/subtilitas/rcbench/blob/f35dd779dd0ce22230875d79963d8945affc2520/tools/video/README.md)).
- Storyboard `dial`: bringing the M5Stack Dial into use in 7 steps and
  295.69s, narrated. A `case` scene with the model `dial` draws the
  Dial from its STEP model, shows its faces on the display and turns its
  knob; `tools/video_cad.py --solids` converts a STEP part with one mesh
  a solid. A storyboard's `dial_base` puts the Dial into its printed
  hand-held base; its parts, the ring nut, the cell, a foam pad and the
  4 screws stand apart (`parts`) and the whole rolls over (`flip`) ([Videos from storyboards](https://github.com/subtilitas/rcbench/blob/f35dd779dd0ce22230875d79963d8945affc2520/tools/video/README.md)).
- Storyboard `rbmod-build`: building a rev 1 rbmod carrier and wiring
  the panel in 13 steps and 347.32s, narrated. A `board` scene mounts parts, shows solder
  joints and a cross-section card, and takes narration cues. Music bed
  `vivaldi-spring`; a storyboard's `music_gain` sets a bed's level
  ([Videos from storyboards](https://github.com/subtilitas/rcbench/blob/f35dd779dd0ce22230875d79963d8945affc2520/tools/video/README.md)).
- `imu_feed_angles()` in `shared/bench/imu.c`: one frame of another
  sensor's roll, pitch and yaw, in degrees, at a time in ms, through the
  same filter, still time, rate and stale time as a WitMotion angle frame
  through `imu_feed()`. The same angles at the same times give the same
  reading on both paths. An angle below -180° or at 180° and above is
  wrapped first; a frame with an angle that is not finite is dropped. The
  WitMotion path is unchanged. No firmware calls it. Under `test_imu_angles`
  ([The Bluetooth IMU](docs/IMU.md#the-filter)).
- `hardware/mechanical/`: a hand-held base for the M5Stack Dial in two
  printed parts, `dial_base_top` and `dial_base_bottom`, each as STEP and
  STL. The top part seats the dial in a 45.2mm hole; the bottom part holds
  the 1000mAh cell 102540; 4 M3 x 12 screws join them from below. The base
  is a body of revolution 72.0mm across and 32.5mm high with a rounded
  underside for the palm and 18 flutes round the belly. `_gen_dial_base.py`
  builds it with OpenCASCADE and its `--check`, run in CI, fails when a part
  shares volume with the dial, its nut or the cell
  ([Mechanical parts](hardware/mechanical/README.md)).
- `protocols/sbus` encodes frames. `sbus_encode()` packs an
  `sbus_frame_t` into the 25 bytes the decoder reads: header 0x0F, 16
  channels of 11 bits, the flag byte with CH17, CH18, frame lost and
  failsafe in bits 0 to 3, footer 0x00. A channel above 2047 refuses the
  frame and leaves the output unwritten. `sbus_from_us()` maps a pulse
  width to a raw value on 172 = 1000us and 1811 = 2000us, rounded to the
  nearest and clamped to 0 to 2047; from 895us to 2144us `sbus_to_us()`
  gives the same pulse back. The module has no pin driver
  ([sbus](protocols/sbus/README.md)).

### Changed

- Licence: the hardware is under CC BY-NC-SA 4.0 (Creative Commons
  Attribution-NonCommercial-ShareAlike 4.0 International) in place of MIT:
  everything in `hardware/` (board and pin documents, part lists and
  sourcing, the component research, the 3D models, the KiCad module library,
  their renders and the Python scripts that draw them, each script marked
  `SPDX-License-Identifier: CC-BY-NC-SA-4.0`) and the carrier board's page
  `docs/Carrier.md`. Commercial use needs a separate licence from the
  copyright holder. M5Stack's Dial mesh, `m5dial.step`, `m5dial_nut.step`
  and `_font.py` stay MIT, as does the software
  ([hardware/LICENSE](hardware/LICENSE)).

### Fixed

- M5Stack Dial: the knob turned the wrong way. Clockwise now counts up, as
  the protocol says.
- Device update over Bluetooth LE: a Dial or node whose firmware predates
  the update has no update service. The update ends at once with
  `no update service, flash it by USB` instead of `no connection` after
  30s.

## 0.23.13 - 2026-11-15

0.23.13 is a testing release. It adds the M5Stack Dial v1.1 as a Bluetooth LE
(Low Energy) knob, the power node with an INA228 current sensor and the
balance node on the ESP32-C6, and the display node on the LCDWIKI ES3C28P
board. The panel updates the Dial and both nodes over Bluetooth LE. The KST
and HITEC programmers write their values after a 2s hold. Its minor number,
23, is odd. GitHub publishes it as a pre-release and does not mark it as
latest. It runs on the ESP32-P4 panel, as 0.23.12 does; an ESP32-S3 panel
stays on the 0.22 line and is not offered it. The link protocol is 4.37,
unchanged from 0.23.12. The assets are
`rcbench-panel-p4-v0.23.13.zip`, `rcbench-panel-p4-v0.23.13.bin`,
`rcbench-iomcu-v0.23.13.zip`, `rcbench-iomcu-rbmod-v0.23.13.zip`,
`rcbench-c6-2.13.0.bin`, `rcbench-c6-merged-2.13.0.bin`,
`rcbench-node-pwr-0.23.13.bin`, `rcbench-node-pwr-merged-0.23.13.bin`,
`rcbench-node-bal-0.23.13.bin`, `rcbench-node-bal-merged-0.23.13.bin`,
`rcbench-node-display-merged-0.23.13.bin`, `rcbench-dial-0.23.13.bin`,
`rcbench-dial-merged-0.23.13.bin` and `SHA256SUMS`.

A bench on 0.23.12 gets 0.23.13 over Wi-Fi: SETUP > UPDATES, RELEASES: TESTING,
CHECK FOR UPDATES, then hold the install button for 2s. With RELEASES: STABLE the
check reads `releases/latest`, which names 0.22.1, and offers nothing. At
link-up the panel offers to update the IOmcu over CAN (Controller Area Network)
when the IOmcu runs a different build. The panel carries the images of the
Dial and of the power and balance nodes and sends them over Bluetooth LE from
SETUP > UPDATES; the display node's image is loaded over USB (Universal Serial
Bus). To set up a new bench, load both boards over USB as
[First run, §1](docs/FirstRun.md#1-flash-both-boards) describes.

The entries below cover the 52 pull requests merged since v0.23.12: #803 to
#846 and #848 to #855.

### Added

- The display node: the power node on the LCDWIKI ES3C28P 2.8" ESP32-S3
  display board (ILI9341V 240 x 320 over SPI, FT6336G touch), powered with
  5V from the pack. It shows voltage, current and power in 32x44 digits, 5
  frames a second, each the mean of the INA228's 20ms windows since the
  last frame, with the highest and lowest single window beside each; a tap
  on a row's highest and lowest resets them, a 2s hold resets all six. It
  runs with or without the panel and serves the panel as the C6 power node
  does. Built with `sdkconfig.s3_es3c28p` (board choice in
  `firmware/node/main/Kconfig.projbuild`, pins in `node_board.h`); the
  release carries `rcbench-node-display-merged-<version>.bin` for 0x0 over
  USB. The panel does not carry its image. Screen logic in `node_view.c`
  under `test_node_view`, screenshots under `tools/render_node.py --check`
  ([Sensor nodes](docs/Nodes.md#the-display-node)).
- `protocols/rcnode`: the control write LANG (0x06, 0 English, 1 German),
  which the panel sends a linked power node after INFO and at each change
  of its language; INFO's board 2 is the ES3C28P. `protocols/bleota`: kind
  4, the display node, which neither power node's image passes for the
  other.
- `hardware/mechanical/` and `hardware/kicad/`: STEP models, drawn part by
  part with the print of both sides, of 4 module boards: an INA219 board with
  the print CJMCU (24.2mm x 21.9mm, 225 solids), a lithium polymer charger
  board with 5V boost output (15.2mm x 24.0mm), a 5V boost board with an
  enable pad (13.7mm x 21.7mm) and the Waveshare ESP32-C6-Zero (18.0mm x
  23.5mm, 263 solids). Each has a footprint and a symbol in the KiCad
  library, whose 3D model is the same model: a spec's `MODEL` with the key
  `detail` names the mechanical spec that draws it. `lipo_cells.py` draws two
  lithium polymer cells, 702030 with 380mAh and 102540 with 1000mAh, with
  their wires and plug. The boards and cells are measured from three photos
  on 5mm squared paper; the ESP32-C6-Zero's outline and pads follow
  Waveshare's drawing. `_font.py` holds letter outlines for board print,
  written by `_gen_font.py`; `_board.py` places parts by their position on a
  board
  ([Mechanical parts](hardware/mechanical/README.md)).
- `hardware/mechanical/`: STEP models of the INA228 current sensor module
  with its two XT90PW connectors (`ina228_xt90.step`, 225 solids,
  83.95mm x 48.6mm x 12.6mm) and of its printed case with 4 screws
  (`ina228_xt90_case.step`), generated from `ina228_xt90.py`. The board is
  measured from three photos on 5mm squared paper with `_photo_grid.py`,
  which fits the paper's grid and corrects a size for its height over the
  paper; the connectors follow a dimension drawing of XT90PW; the shunt is
  1.2mm high at its ends and 1.8mm in the middle.
  `_trace_ina228_print.py` traces the printed legends from the top photo.
  `_solid.py` writes round rods along a path of lines and arcs as cylinders
  and pieces of tori, used for the connectors' bent tails.
  `check_overlap.py` checks the module together with its case
  ([Mechanical parts](hardware/mechanical/README.md)).
- `hardware/mechanical/`: a STEP model of the panel board, the Waveshare
  ESP32-P4-WIFI6-Touch-LCD-7B, generated from `panel_7b.py`: 164.28mm x
  99.18mm of glass, 15.1mm thick, 1497 solids. `_measure_step.py` measures
  the stack, the board's outline and the place of every part in Waveshare's
  STEP file of the board, which is not in the repository. The 7 wire sockets
  of 2.0mm pitch, the shield can over the ESP32-P4 and the coin-cell holder
  come from Waveshare's photo of the board's rear, because that file draws
  other sockets than the board carries. `_solid.py` writes profiles of
  straight sides and arcs as solids with flat and cylindrical faces;
  `check_overlap.py` fails in CI on two solids that share volume
  ([Mechanical parts](hardware/mechanical/README.md)).
- Firmware update over Bluetooth LE for the M5Stack Dial and both sensor
  node roles. Protocol module `protocols/bleota`: a GATT service with CTRL
  (write with response, notify) and DATA (write without response); BEGIN
  with kind, size, version and the image's SHA-256; chunks with their
  offset, up to 240 bytes at an MTU of 247; a credit window of 2,048 bytes
  notified in steps of 512, with a gap mark for lost bytes so a lossless
  link sends every byte once; END with the SHA-256 compare; refusal codes
  for another device's kind, a size over the slot and the running version;
  the image's head (chip and role, `DEVOTA_ROLE` after the application
  descriptor) checked before the first flash write
  ([protocols/bleota](protocols/bleota/README.md)). The device side
  (`firmware/devota`) erases nothing before a physical confirmation within
  30s: a press of the Dial's screen button (a 1s hold refuses), or a node's
  BOOT key (GPIO9) held 1s. A new image starts on trial
  (`CONFIG_BOOTLOADER_APP_ROLLBACK_ENABLE` on the Dial and the node) and
  marks itself valid at its first connection; a device flashed before this
  firmware has no trial or rollback until one USB flash. A lost link or an
  ABORT during the install lets the install finish; the panel settles the
  result by the device's version. The node does not sleep while an update
  runs and switches off for an empty cell only under 3.0V. The panel carries the Dial's
  and both nodes' images, checked by `tools/c6_image.py device` in CI and
  again at start. SETUP > UPDATES gets the WIRELESS DEVICES entry, which
  counts the connected devices and those with another version and opens a
  page with the DIAL FIRMWARE, POWER NODE FIRMWARE and BALANCE NODE
  FIRMWARE rows: each with the device's and the carried version, a 2s
  hold, the device's confirmation countdown (PRESS THE DIAL TO ACCEPT,
  HOLD BOOT 1s ON THE NODE) and the progress
  ([Screens: The wireless devices](docs/Screens.md#the-wireless-devices)).
  One update runs at a time; CANCEL UPDATE, a plain tap, ends it before
  END, and from END on the result is waited for. A transfer whose device
  answers without moving on ends after 30s with no progress. An unknown
  install is settled by its own device's version and reported before
  another device's update starts. A row's hold is live only after its
  image's check. The device's own client gives the link up for the update and
  takes it back after it (`pnode_ctl_hold()`, `bal_ctl_hold()`, the Dial's
  hold); a node's update reads as no loss on the band, and the row reads
  the node's version from its first STATUS packet after the reconnect.
  ARM is refused while a device update runs, and the C6 radio's update
  waits for it. No pairing and no signature: integrity rests on the
  SHA-256 alone ([SECURITY.md](SECURITY.md)).
- `protocols/bleuart`: a profile entry may share a UUID with another, and
  every matching entry takes the characteristic; the found value handles
  and properties are recorded.
- The power node on the panel: a third Bluetooth LE client on the panel's
  hub, SETUP > WIRELESS > POWER NODE with Power node ON or OFF, INA228
  SOURCE (WIRED or NODE, WIRED by default), SCAN FOR NODE (refused while
  ARMED, stopped at the switch to ARMED), BOUND NODE and NODE BATTERY.
  With NODE the node's windows feed MOTOR & ESC's voltage, current, power
  and peaks, and its 40-bit accumulators the run's charge and energy, as
  differences from the last packet before the arm with the restart rule.
  The node's readings feed no protection. With NODE an ARM of MOTOR & ESC
  or ESC STICK is refused while the node is OFF or sent no reading in the
  last 100ms, and in such a run a gap of up to 300ms rides once in 10s,
  a longer one or a second one within 10s ends the run as an error; SERVO
  and OUTPUTS runs do not count on the node. INA228 SOURCE does not change
  while ARMED. The bench log's `source` column reads `node` on such rows. At
  each switch to ARMED the panel writes RUN with the run's tag
  ([The sensor nodes](docs/Nodes.md#the-panel)).

- The sensor nodes' firmware (`firmware/node`), one ESP-IDF v6.1 project
  for the ESP32-C6 on a Waveshare ESP32-C6-Zero, the role chosen at build
  time. The power node reads a MATEK I2C-INA-BM's INA228 (0x45, 200µΩ, the
  bench's 540/540/50µs set-up) on GPIO19 (SDA) and GPIO18 (SCL), sends a
  window every 20ms (mean and highest current, mean and lowest voltage,
  the sample count) and the raw 40-bit CHARGE and ENERGY every 500ms over
  Bluetooth LE as `rcbench-pwr-XXXX`, reads its cell through a
  200kΩ/200kΩ divider on GPIO3, sleeps after 120s without a link or a
  pack and checks for a pack every 10s, and prints a console line every
  second. CI builds the image and a release carries
  `rcbench-node-pwr-<version>.bin` and `rcbench-node-pwr-merged-<version>.bin`
  ([The sensor nodes](docs/Nodes.md)).
- Protocol module `protocols/rcnode`: the nodes' service and
  characteristic UUIDs (STREAM, STATUS, CONTROL, INFO), the power node's
  window, accumulator, run-extreme and status packets, the balance report
  (shared/vibe's flags bit for bit, quality, revolutions, rpm, period
  spread, 1x, 2x and blade-pass magnitudes, 1x phase, rms), the control
  writes, the advertising and its match, and the panel's rule for a
  restart of the accumulators
  ([protocols/rcnode](protocols/rcnode/README.md)).
- Protocol module `protocols/dialknob` for the M5Stack Dial v1.1 as a
  wireless knob over BLE: the packets in both directions (EVENT, STATUS,
  INFO; SCREEN, NAV, VALUE_META, VALUE, LIVE_MOTOR, LIVE_SERVO, STATE and
  SCALE, the readings' full scales for the face's rings),
  20 bytes or less, every field bounded; the panel's turn tracker (the
  first packet after a connect, a packet more than 300ms late and a jump
  over 16 detents move nothing, a repeated seq is dropped); the link's
  DEGRADED at 500ms and LOST at the disconnect or at 1,000ms, counted from
  the first EVENT of a connection, a loss while ARMED being an error; the
  Dial's rule that it sends no EVENT and no keepalive while no panel packet
  came for 500ms or none since the connection (`dk_link_lost()`); the
  Dial's model of its face, in which another face or title empties the
  rows, the value and the full scales, and its encoder detent with 3 counts
  of hysteresis; host suites
  `test_dialknob`, `test_dialknob_track`, `test_dialknob_face`. Protocol 1
  is not final until the first release that carries the Dial.
- Firmware for the M5Stack Dial v1.1 (`firmware/dial`, ESP-IDF v6.1,
  ESP32-S3): the power latch on GPIO46, the encoder on PCNT, the buttons,
  the FT3267 touch glass, a 3ms click per detent (default ON), the GC9A01
  display with the faces below, a NimBLE peripheral serving the
  dialknob service that binds the first panel to subscribe and then
  accepts that panel only (a 10s button hold forgets it), sends no EVENT
  from 500ms after the panel's last packet and ends the link at 1,000ms,
  the internal heap free and its lowest in the log at start and in
  `status`, and a USB console
  (`dial>`) whose test build injects turns, presses, holds, taps and a
  battery reading and marks each injected detent on GPIO1. The battery's
  reading pin is unknown, and STATUS reports the battery as unknown
  ([The M5Stack Dial](docs/Dial.md)).
- The M5Stack Dial's faces (`shared/dial`), drawn with the panel's
  rasteriser, fonts and dark palette from the panel's packets: a list with
  rim ticks, a value with its range, its step and one ring, MOTOR & ESC and
  SERVO with six readings in a grid of equal cells inside radius 100 and
  six antialiased 1px rings from radius 118 inward at 3px, each from 12
  o'clock clockwise to its reading's share of the full scale, LINK LOST
  (`NO TURN IS SENT` while connected, `THE BENCH IS SAFE` after the link
  ended), waiting, not bound, and a screen the knob does nothing on; a line
  too wide drops a whole part, never a number's digits; the title
  tag, the SAFE or ARMED pill with the run clock, the link bars, the
  battery and two press hints on every face; `--` for a reading without
  its valid bit; the words in English and German (`UI_DIAL_TEXT` in
  `ui_text.def`), the language from the SCREEN packet. Only what changed is
  drawn: a cell, a row, and of a ring the pixels between its old and new
  end; the Dial sends only the rectangles written (a 300rpm change sends
  3,920 of 57,600 pixels). The six ring tables, 25,032 bytes, are const
  data in flash, generated by `tools/gen_dial_rings.py` (CI runs
  `--check`). Host suites `test_dial_face` and
  `test_dial_fit`; `tools/render_dial.py` writes the 20 images in
  `docs/img` and CI's `--check` holds them
  ([The M5Stack Dial](docs/Dial.md#the-faces)).
- The M5Stack Dial navigates the panel while it is linked and the bench is
  SAFE: the menu, SETUP's tiles and lists, SERVO's tiles and SETTINGS
  list, OUTPUTS' board view, the choice lists and the leave warning. A 2px
  ring in the accent colour marks the focused item; a detent moves it and
  wraps, PRESS taps it in one frame, HOLD does what the home tag does. A
  number is set on its keypad by turning, PRESS OK, HOLD CANCEL; an on/off
  or option row is stepped by its keys, PRESS keeps, HOLD restores. The
  Dial shows NAV and VALUE. The ring keeps the pixels under it: a move
  costs about 1,060 cache-line fills on the menu, held under 1,300 by the
  `overview-focus` frame-cost mode. No 2s hold completes from the Dial.
  The Dial's input wakes a dimmed panel; on an idle bench the waking input
  does nothing else, as a waking touch
  ([Navigation and SET](docs/Dial.md#navigation-and-set)).
- `gfx_ring_aa()` in `shared/gfx`: a 1px ring antialiased by each pixel's
  coverage clamp(1 - |d - r|, 0, 1), from a table of the pixels the ring
  touches sorted by angle, 3 bytes each; `gfx_ring_move()` repaints only
  the pixels between an arc's old and new end (`test_gfx_ring`, against a
  reference from the same formula).
- CI builds the Dial's image and its test build (`.github/workflows/dial.yml`,
  artifact `dial`); a release carries `rcbench-dial-<version>.bin` and
  `rcbench-dial-merged-<version>.bin`. `tools/image_slot.py` takes the
  image's file name as a second argument.
- Module `shared/vibe`, host-tested: the balance
  node's index comparator and its demodulator of the 1x, 2x and blade-pass
  against the index (integer only, for the ESP32-C6), a no-index mode at an
  rpm the panel gives, and the two-run and four-run balance corrections for
  the panel. Angles count from the index mark in the order points pass the
  index sensor ([vibe](shared/vibe/README.md)).
- The balance node's firmware (`firmware/node`, role `bal`): an ADXL335 or
  ADXL337 axis on GPIO0, the TCRT5000 module's D0 on GPIO1 and the battery
  divider on GPIO3 in one ADC1 stream (continuous mode, 30,120 conversions
  a second, 10,040Hz a channel), the index found in the stream with the
  mark's polarity taken from the shorter level, shared/vibe's demodulator,
  and a balance report every 250ms on STREAM (`RCNODE_T_BAL_REPORT`).
  BLADES sets the blade count, RPM the no-index mode. The scale comes from
  the chip's ADC calibration and 330mV/g. The TCRT5000 module runs from
  GPIO20, switched off before a sleep; the node sleeps after 120s without
  a link until the RESET key. CI builds the image and a release carries
  `rcbench-node-bal-<version>.bin` and
  `rcbench-node-bal-merged-<version>.bin`
  ([The sensor nodes](docs/Nodes.md#the-balance-node)).
- `shared/vibe`: the node's ADC frames split into channels with a lost
  conversion found (`vibe_frame_split()`), a read checked against the
  driver's overflow count (`vibe_frame_whole()`), a conversion dated from
  the newest frame done (`vibe_frame_time()`), the scale and the DC window from
  two points of the ADC's calibration curve (`vibe_cfg_scale()`), and the
  index with its polarity found (`vibe_index_scan()`); host suite
  `test_vibe_frame`.
- The panel's side of the balance node. SETUP > WIRELESS has a BALANCE
  NODE entry: ON/OFF, a 10s scan for nodes whose manufacturer data names
  the balance role (`rcnode_adv_maker_role()`), the name taken from the advertising or the scan
  response (refused while ARMED, stopped at the switch to ARMED), the bound
  node kept over a restart, the node's cell from the STATUS packets it
  sends on STREAM, and the trial mass (0.01g to 20.00g, 0.50g by default).
  The panel reads INFO and takes reports only from a balance node of
  protocol 1, writes the blade count and, after 2 reports without an index
  edge, the bench's rpm, at most one CONTROL write every 250ms. BALANCE
  shows the node's 1x magnitude, angle, rpm and a quality word from the
  report's flags; `--` for a report older than 1000ms, for a report
  without a counted revolution (the magnitude) and while the link of a
  bound node is down; SIMULATED only while BALANCE NODE is OFF or no node
  is bound. A new report repaints the four readings' values alone, on the
  BALANCE pane only (`balance-node` in `tools/frame_cost.py`, held at
  1,000 fills by CI). MOTOR & ESC gets a BALANCE tab beside PLOT and
  TABLE: a TAKE key for each run of the two-run and four-run methods (8
  reports, 2s, each; a report with the sensor's DC level out, a clipped
  sample, an rpm out of range, a lost or refused index edge or a changed
  mode fails the run at once with its own word, and a trial whose mean rpm
  lies more than 5% from the baseline's fails as `NOT BASELINE RPM`;
  the runs clear with CLEAR, the method, BLADES, PROPELLER or EDF,
  Balance node OFF or ON, another node bound and a node restart, which
  INFO's clock shows at the link-up, and a reconnect of the same node
  keeps them), the correction through
  shared/vibe as ADD and WHERE,
  solved again when the trial mass changes, and a row in
  `BENCH/BALANCE/BALANCE.CSV` for each solution; the hint under ADD says
  whether the row was written. A file whose last row was cut gets a line
  end before the next row
  ([Balancing](docs/Balance.md#measuring-with-the-balance-node)).
- `protocols/bleuart`: a connect that goes unanswered doubles the gap
  before the next, from 1,000ms (7,000ms after a failure the host stack
  reports) up to 30,000ms (`BLEU_BACKOFF_MAX_MS`); a scan, a bind or a
  link that comes up starts it over. A bound peripheral that is away so
  holds the host stack's one connect less often, and the other clients'
  connects wait less.

- The IOmcu's 3s console report ends with the main loop's pass times since
  the report before it: the longest pass, the passes over 500us, the
  longest `can_service()` call and the longest report pass
  (`loop max`, `over 500us`, `can max`, `report max`), then the passes
  ended, sorted into five bins (at most 250us, 500us, 1000us, 2000us and
  over 2000us), and the XIP cache's misses (`xip miss`). A line after the
  boot line gives the flash's read set-up, QMI M0's RCMD, RFMT and TIMING
  (`flash read`). Its CAN line ends with `txq_max`, the most reply frames
  queued at once ([Bringup](docs/Bringup.md#iomcu)).

- Column `throttle (%)` in the MOTOR run log, after `rpm`: the throttle
  the panel commands at the sample, 0 to 100% to 0.1%, for PWM and DShot
  outputs. On a measured row it is the THROTTLE in force at the IOmcu
  when the sample was read, the last one it acknowledged; on a modelled
  row the throttle the model runs at; 0.0 while the motor is not ARMED. A MOTOR file has 24 columns with 3 INA3221 groups. SERVO
  files are unchanged. LOGS reads files without the column
  ([Screens](docs/Screens.md#table-and-what-the-esc-says)).

- Profile field `scheme.announce.loop_marker`: `true` where the ESC sounds
  one sound that is no item between the highest item and the lowest of each
  pass of its item loop. Absent, null or `false`: none
  ([ESC profiles](docs/EscProfiles.md)).
- ESC profile `flycolor-flydragon-lite` for the FlyDragon Lite: the 40A
  2-4S from its label and measured on one ESC, and the 60A to 120A 3-6S
  from manual 251400-1111 V1.2. Item 8 is Battery cells, with 4 values on
  the 40A and 6 on the others. The profile states `beep_ms` 128, `long_ms`
  384 and `loop_marker`. 74 profiles, 462 models; ESC STICK runs 26.
- The panel's console prints Dim after's state every 300 frames: the
  setting, dim or awake, the seconds since the minutes last started, what
  started them (a touch event with its type, track id and source, the
  screenshot gate's first busy fact, or 0 minutes) and the backlight's
  duty ([Performance](docs/Performance.md#on-the-board)).
- `protocols/bleuart` takes a profile (`bleu_profile_t`): the service
  UUID, up to 4 characteristics by role and the connection parameters.
  The ISSC Transparent UART profile is the default. A hub
  (`bleuart_hub.h`) runs up to 5 central machines on one host stack:
  events go to their machine by the owner in the token's top 3 bits or by
  the connection handle, and one scan or connect runs at a time, a second
  answered busy ([bleuart](protocols/bleuart/README.md#the-hub)).
- A console line `ble: connect refused by the C6 radio, HCI 0x09: ...`
  when the C6's controller refuses a connect for want of a link
  ([The Bluetooth IMU](docs/IMU.md#console-lines)).
- The panel's side of the M5Stack Dial. SETUP > WIRELESS > DIAL: Dial ON
  or OFF (OFF by default), a 10s scan for Dials (refused while ARMED, with
  a band text), the bound Dial by address (`dial_ble`, `dial_name`),
  reconnected without a scan, and the steps of a detent, 0.5% to 5% of
  throttle and 0.5° to 5° of horn angle (1% and 1° by default). A Dial's
  detent moves the throttle on MOTOR & ESC and the horn on SERVO LIVE
  through the rotary knob's path and rules; nothing moves while SAFE. Its
  PRESS sets 0% or CENTER while ARMED, its HOLD DISARMs, and no Dial event
  switches anything on. A Dial lost while ARMED, 1,000ms without an EVENT
  or the disconnect, is an error: SAFE, all outputs off, band text
  `DIAL LOST WHILE ARMED: SWITCHED TO SAFE, ALL OUTPUTS OFF`; 500ms is a
  notice. The panel streams its screen to the Dial: SCREEN, VALUE_META,
  VALUE, SCALE, LIVE_MOTOR and LIVE_SERVO at 20Hz, STATE, the whole model
  again at each connect. Console lines under the tag `dial`. Navigation
  from the Dial is a later slice
  ([The M5Stack Dial](docs/Dial.md#the-panel)).
- `bleu_profile_t` names the service a scan lists (`adv_svc`,
  `adv_uuid16`), so each Bluetooth LE client lists its own devices; a
  PARAM characteristic's value is kept to 20 bytes, up from 8
  ([protocols/bleuart](protocols/bleuart/README.md#scan)). A write without
  response is answered at once with the host call's status
  (`bleu_hub_written()`), never through the event queue; a client ends an
  unusable link as a failed GATT step with `bleu_fail_link()`.

- `hardware/mechanical/`: STEP models of the M5Stack Dial (SKU K130) and
  its ring nut, generated from `m5dial.py`. The 9 plastic parts come from
  M5Stack's mesh, copied to `vendor/m5stack_dial/Dial.stl` under its MIT
  licence: `_refit.py` fits its 29240 triangles with 3929 faces on planes,
  cylinders, cones, tori and, for the thread of 2.6mm pitch, B-spline
  surfaces along the helix, within 0.124mm of the mesh.
  `check_refit.py` holds the written solids against the mesh in CI. The
  power terminal, PORT.A, PORT.B and the USB-C receptacle are added from
  their makers' drawings and M5Stack's Stamp-S3 model; the display lens
  and module, the main board and the 2 M2 screw heads from the mesh's
  pockets and estimates. `step_gen.py` writes solids with faces on
  curved surfaces (`"brep"`) besides prisms and turned profiles
  ([Mechanical parts](hardware/mechanical/README.md)).

### Changed

- KiCad module `INA228_BIFRC_XT90_80x48mm`: board 80.1mm x 48.6mm (was
  79.9mm x 48.3mm), screw holes 70.15mm x 38.8mm apart (was 70.42mm x
  38.58mm), header, bars, shunt, slots and connector outlines moved by up
  to 1.2mm to their places in three photos on squared paper; 16 slots under
  the connectors added to the fabrication drawing.
- SETUP > WIRELESS: SCAN FOR DIAL and SCAN FOR NODE, on POWER NODE and
  BALANCE NODE, open the found list while they read `FOUND n`; in their
  other states a tap scans as before. The found list, from these rows and
  from the BOUND rows, shows up to 6 devices and `SCAN AGAIN` last, which
  starts a new 10s scan with the same refusals while ARMED and before
  Bluetooth LE runs. A tap on BOUND NODE with no list says why on the
  band, `NO NODE LISTED: TAP SCAN FOR NODE FIRST` or
  `A SCAN IS RUNNING: PICK THE NODE WHEN IT ENDS`
  ([Screens](docs/Screens.md#wireless-the-imu-and-the-dial)).
- A bind from SETUP goes first on the panel's Bluetooth LE hub. The first
  connect after a bind of the Dial, a node or the IMU carries
  `BLEU_ACT_F_HURRY` (`bleu_hurry()`); while another client's connect
  runs, the hub keeps the next turn for it and answers
  `BLEU_STATUS_TURN`, the machine tries again every 20ms, and other
  clients' connects are answered busy until it takes the slot. The
  attempt under way is not cut. A kept turn lapses 200ms after the slot
  became free without its client. Beside an IMU and a power node bound
  to devices out of range, the Dial's first connect after the pick comes
  at most 5,061ms after the tap in the host model, where it came up to
  10,101ms
  ([bleuart: the hub](protocols/bleuart/README.md#the-hub)).
- The nodes advertise the service's 128-bit UUID and the manufacturer
  data, and send the name in the scan response, so a central that filters
  duplicates lists a node from its first report. `rcnode_rsp_build()` takes
  the role and the address. The nodes send their STATUS packet on STREAM
  as well, for a central that subscribes to STREAM alone
  ([protocols/rcnode](protocols/rcnode/README.md)).
- SETUP has a WIRELESS tile, `IMU, DIAL`, for the panel's Bluetooth LE
  devices. The IMU's 7 rows move from SENSORS to its IMU entry, unchanged
  in key and behaviour; SENSORS has 8 entries. The IMU screen's OPTIONS
  opens WIRELESS on the IMU entry. The SETUP page's 9 slots are full on
  the rbmod carrier ([Screens](docs/Screens.md#wireless-the-imu-and-the-dial)).
- The panel's Bluetooth LE host and the C6 radio's image hold 5
  connections, up from 1 and 3: the IMU, the Dial, 2 sensor nodes and 1
  spare. The C6 image sets `CONFIG_BT_LE_MAX_CONNECTIONS=5` from
  `firmware/c6/sdkconfig.rcbench`, and `tools/c6_image.py check` fails an
  image without it ([The ESP32-C6 radio](docs/C6.md#the-c6-image)).
- The IMU's link runs on the `blec` task, the one task of every Bluetooth
  LE client, through the hub, in place of the `imu` task. The event queue
  holds 64 events (4,096 bytes of internal RAM), up from 32, and keeps up
  to 8 dropped DISCONNECTs, up from 1. The IMU's scan, bind, connect
  parameters and console texts are unchanged
  ([The Bluetooth IMU](docs/IMU.md#the-link)).
- The panel's host runs up to 10 GATT client procedures at once, up from
  4: 2 for each of the 5 links. The pool takes 600 bytes of PSRAM, up
  from 240 ([Performance](docs/Performance.md#on-the-board)).
- On a C6 that reports the carried version, the C6 RADIO row on UPDATES
  offers `HOLD 2s TO REINSTALL THIS PANEL'S C6 FIRMWARE` and the hold sends
  the image; an update no longer ends at the link-up with the C6 on that
  version. An image of the same esp_hosted version can carry other
  settings, such as 3 Bluetooth LE connections in place of 5
  ([Screens](docs/Screens.md#the-c6-radio)).
- `tools/c6_image.py` reads `# CONFIG_X is not set` as `CONFIG_X=n`.

- The IOmcu queues each CAN reply whole, up to 16 frames, and sends it
  through the controller's 3 transmit buffers, up to 3 frames per pump and
  two pumps a pass, each batch after the one before it has left; no pass
  waits for a transmit buffer. A batch still unsent 5000us after its request to
  send is aborted with the rest of the queue and counted in `tx_drop`; a
  reply frame waited up to 1,000us for the one transmit buffer before.
  The firmware update's restart sends the queue first
  ([DShot](docs/DShot.md), [Bringup](docs/Bringup.md#iomcu)).
- The IOmcu image runs from SRAM: the start-up code copies its code and
  read-only data out of the flash slot before `main()`. SRAM in use rises
  from 87,536 to 365,040 bytes of 524,288. On the station, from flash with
  the dual-I/O read at 50MHz the boot ROM sets up, against SRAM, medians
  per 3s: loop max 2701us and 204us, can max 1218us and 165us, report max
  1404us and 94us, passes over 500us 1440 and 0. DShot runs 1,000 frames a
  second with a longest gap of 1,189us and no frame more than 500us late.
  STOP to the last frame over 10 presses: median 4.5ms, at most 15.3ms. A
  CAN update received by this image takes 24.3s
  ([Bringup](docs/Bringup.md#iomcu)).
- The IOmcu's 3s console report hands out one line a pass, only when the
  USB transmit buffer has room for 256 bytes: a host that holds the port
  and stops reading holds no pass. The text of the report is unchanged.

- A screen guide's badge takes the first of 11 places beside or on its
  control that covers no string the screen draws, in either language: the
  places run from inside the top-left corner through the other corners,
  both sides, the middle and the left edge to above and under the control
  ([Screens](docs/Screens.md#the-screen-guide)).
- A screen guide's badge is a 24px accent disc in a 2px dark ring, and
  shows on a lit accent button such as WI-FI's ACCESS POINT.
- A number typed on a setting's keypad between two steps shows a notice in
  the alert band with the value stored and the step:
  `Dim after: 5min stored, steps of 5min.` after 7 for Dim after, and
  `Current max: 1.00A stored, steps of 0.05A.` after 1.03 for SUPPLY's
  cap, which rounds down.
- The time labels of a plot, `NOW` or `END` and the span, sit on the plot's
  background: a trace along the bottom runs under them.
- The band names RUDDER and RUDDER AUTO as their tiles and footers do:
  RUDER and RUDER AUTO in German.
- `tools/render_ui.py --fit` fails on a string of the screen under a badge
  of the screen guide, in either language.
- The simulated ESC sounds an 808ms tone before each pass of its item loop
  where the profile sets `loop_marker`.
- KST and HITEC programmers: WRITE n VALUES writes after a 2s hold, on
  the SERVO tab and in the footer; a tap shows `Hold 2s to write.` The
  ENABLE WRITE TO SERVO row and the write page are removed. The model's
  write gate opens for the one write, restore or pairing release a hold
  sends and shuts at its end. With no card the SERVO tab says `No card.
  No backup file will be saved.` while edits wait
  ([Servo programmer](docs/ServoProgrammer.md#writing),
  [Hitec](docs/HitecProgrammer.md#writing)).
- KST and HITEC programmers: LEAVE PROGRAMMING with unwritten edits lists
  them and offers HOLD 2s TO LEAVE WITHOUT WRITING, which drops them, and
  BACK, which keeps them
  ([Servo programmer](docs/ServoProgrammer.md#leaving)).
- HITEC programmer: while edits wait, the SERVO tab says what their write
  does besides the values: `The servo saves and restarts. It ignores
  signals for 1s.` for a D series servo, `Each stored value is followed by
  a write of the checksum in 0x1C.` for a classic one, and `Stored values
  outside the settings written too: n.` where the draft holds such values
  ([Hitec](docs/HitecProgrammer.md#writing)).
- KST and HITEC programmers: a card in the slot at WRITE n VALUES' press
  and gone when its 2s hold completes, on the tab or in the footer, stops
  the write. Nothing is sent, the edits stay, and the band says `Card
  removed. Hold again to write without a backup.` The press asks a
  mounted card one SEND_STATUS (CMD13) and sends nothing with none
  mounted. The next hold, its press without a card, writes without the
  backup file
  ([Servo programmer](docs/ServoProgrammer.md#without-a-card)).
- SUPPLY: DISCARD of a lowered VOLTAGE MAX or CURRENT MAX gives the set
  point the cap brought down its value from before the edit, never above
  the cap. With the output on the set point stays down until the next OFF,
  and the band says so in one line, such as `Current limit stays at 1.00A
  until the output is off.` A set point changed since the clamp, or a cap
  saved at another value, gives nothing back.
  ([Screens](docs/Screens.md#supply-settings)).
- Dim after: FAULT 01, LINK_SILENT, alone no longer keeps the screen lit.
  The IOmcu reports it after a restart of the panel until the next ARM, so
  the screen never dimmed until then. Every other FAULT bit keeps the
  screen lit, and the FAULT chip shows every bit
  ([PANEL: Dim after](docs/Screens.md#panel-dim-after)).

### Fixed

- The panel's Bluetooth LE hub gives every connect that waits a turn. A
  connect after a link loss, at Dial, node or IMU ON or at start-up took
  no turn: on 1,000ms retries that fell right behind other clients'
  attempts it was answered busy every time, and in the host model a
  client beside two devices out of range got no slot in 40,000ms. Each
  connect answered busy or with the turn waits in a queue, first come
  first, a hurried one ahead of the others. The next turn is kept for the
  queue's first client, which is answered `BLEU_STATUS_TURN` and tries
  again every 20ms, so it takes the slot when the attempt under way ends;
  an unhurried one is answered busy while a scan holds the slot. A
  connect a scan cut waits in front. A waiting client takes the slot after
  at most one attempt of each other client: at most 10,046ms beside two
  devices out of range and 20,092ms beside four in the host model, the
  device update's connect too. A client that does not come back leaves
  the queue 200ms after the slot is free and its retry was due
  ([bleuart: the hub](protocols/bleuart/README.md#the-hub)).
- SETUP > WIRELESS > DIAL: a tap on BOUND DIAL with no list, before a scan,
  after one that found none or while a scan runs, says why on the band
  instead of nothing. A pick the controller refuses, because a scan started
  first or the list changed, says so on the band and the console. Settings
  read before the frame kept a bind in SETUP no longer unbind the Dial just
  picked; such a post left SETUP holding no Dial
  ([The M5Stack Dial](docs/Dial.md#scan-and-bind)).
- SETUP > WIRELESS > POWER NODE and BALANCE NODE: a pick the controller
  refuses, because a scan started first or the list changed, says so on
  the band and the console. A tap on SCAN FOR NODE while a scan runs, and
  a scan the controller refuses while another runs or an arm waits, say
  why on the band instead of nothing. Settings read before the frame kept
  a bind in SETUP, an INA228 SOURCE change among them, no longer unbind
  the node just picked; such a post left SETUP holding no node
  ([Sensor nodes](docs/Nodes.md#the-panel)).
- SETUP: a press on INA228 SOURCE or SCREEN ROTATION while ARMED shows
  `Set on a SAFE bench only` on the band and in place of the row's help
  line, as MOTOR & ESC's pulse rows do; it showed nothing.
- HITEC programmer: while a write runs, the SERVO tab no longer shows
  `Writing was interrupted. The settings may be incomplete.` for the record
  of that same write; the state line shows the write's step.
- German guide texts of the IMU's ZERO and UNZERO: "löscht er den
  Nullpunkt" and "löscht es den RUDER-Nullpunkt".
- Dim after dims the backlight. The link report's line to the card's
  fault log, every 60s while the IOmcu is linked, counted as a busy bench
  and started the minutes again, so no setting from 5 to 60min was ever
  reached. The line no longer counts for Dim after; the screenshot's popup
  still waits for it ([PANEL: Dim after](docs/Screens.md#panel-dim-after)).
- ESC STICK selects items 1 and 2 of a Flycolor FlyDragon. The ESC sounds
  its 12321 melody, about 808ms, before every pass of its item loop; the
  order rule took it for a group out of order, so item 1 never followed
  item 10 and the run ended with TIMEOUT after 180s. In a profile with
  `loop_marker` the item loop lets one group out of order pass right after
  its highest item; a second breaks the order, and the value loops let
  none pass. The FlyDragon Lite Plus profile sets the field, from one
  FlyDragon Lite 40A recorded on 2026-11-11
  ([Stick programming](docs/StickProgramming.md#how-the-beeps-are-counted)).

## 0.23.12 - 2026-11-11

0.23.12 is a testing release. It counts the beeps of an ESC STICK run from the
phase tap or an INA3221 channel, takes a stick run's beep timing from the ESC
profile where the profile states it, and adds the field `long_ms` to the ESC
profiles. Its minor number, 23, is odd. GitHub publishes it as a pre-release
and does not mark it as latest. It runs on the ESP32-P4 panel, as 0.23.11
does; an ESP32-S3 panel stays on the 0.22 line and is not offered it. The
link protocol is 4.37, unchanged from 0.23.11. The assets are
`rcbench-panel-p4-v0.23.12.zip`, `rcbench-panel-p4-v0.23.12.bin`,
`rcbench-iomcu-v0.23.12.zip`, `rcbench-iomcu-rbmod-v0.23.12.zip`,
`rcbench-c6-2.13.0.bin`, `rcbench-c6-merged-2.13.0.bin` and `SHA256SUMS`.

A bench on 0.23.11 gets 0.23.12 over Wi-Fi: SETUP > UPDATES, RELEASES: TESTING,
CHECK FOR UPDATES, then hold the install button for 2s. With RELEASES: STABLE the
check reads `releases/latest`, which names 0.22.1, and offers nothing. At
link-up the panel offers to update the IOmcu over CAN (Controller Area Network)
when the IOmcu runs a different build. To set up a new bench, load both boards over USB
(Universal Serial Bus) as [First run, §1](docs/FirstRun.md#1-flash-both-boards)
describes.

The entries below cover the 2 pull requests merged since v0.23.11: #800 to
#801.

### Added

- Profile field `scheme.announce.long_ms`: a long beep's length in ms, 0 to
  60000 or null, in a `short_long` profile only, longer than `beep_ms` and
  stated together with it ([ESC profiles](docs/EscProfiles.md)).

### Changed

- ESC STICK counts the ESC's beeps from the phase tap or from an INA3221
  channel; the PD mini's current does not count them. The PD mini reads
  every 100 to 152ms, and a Flycolor FlyDragon Lite 40A sounds short beeps
  of 127.9ms. A run takes its source at RUN and keeps it: the phase tap
  while its capture runs, else the lowest INA3221 channel with a shunt that
  watches SUPPLY while its 50ms windows come in. With neither, RUN is
  refused with `No beep source. Switch the phase tap on, or set an INA3221
  channel to SUPPLY, on SENSORS.` The tap's beeps go into the groups with
  the IOmcu's own start times and lengths. A tap group ends only on a tap
  status that shows no beep under way, no tone in its last 8ms window and
  every beep taken, with that window ending GROUP GAP or more after the
  last beep. The PD mini powers the ESC, and its readings decide every
  power rule. The run's page and the warning name the source
  ([Stick programming](docs/StickProgramming.md#where-the-beeps-come-from)).
- A run ends with BEEP LOST when a tap beep number is missing, with TAP
  STOPPED when the tap's capture stops, and with INA3221 LOST when no window
  of the channel comes for 1000ms. READING RATE judges the INA3221's windows.
- A stick run takes its timing from the profile where the profile states
  it: BEEP MIN half the short beep, LONG midway between the short and the
  long beep, LONG MAX twice the long beep, GAP MIN half the gap (without
  a gap, the lower of the setting and half the short beep) and GROUP GAP
  midway between the gap and the group gap. The settings apply where
  the profile states nothing. The run's top card shows BEEP MIN and LONG,
  marked (profile) or (setting); the profile page shows them where the
  profile states its beep lengths
  ([Stick programming](docs/StickProgramming.md#timing-from-the-profile)).
- The Flycolor FlyDragon Lite Plus profile states `beep_ms` 128 and
  `long_ms` 384, measured over the phase tap on one FlyDragon Lite 40A. Its
  run uses BEEP MIN 64ms, GAP MIN 64ms, LONG 256ms and LONG MAX 768ms
  with every setting at its default. Its gaps are not measured: GROUP GAP
  stays the setting's 700ms.

## 0.23.11 - 2026-11-11

0.23.11 is a testing release. It adds the input-supply check of the rbmod
carrier, labels in log names with RENAME LOG on MOTOR & ESC, a cursor in the
name keyboard, the plot of the servo supply on every SERVO function screen
and the ESC STICK profile for the Flycolor FlyDragon Lite Plus. LIMIT RUN and
RUDDER AUTO program at 5.0V and refuse the IMU's yaw axis. Its minor number,
23, is odd. GitHub publishes it as a pre-release and does not mark it as
latest. It runs on the ESP32-P4 panel, as 0.23.10 does; an ESP32-S3 panel
stays on the 0.22 line and is not offered it. The link protocol is 4.37, as
in 0.23.10. The assets are
`rcbench-panel-p4-v0.23.11.zip`, `rcbench-panel-p4-v0.23.11.bin`,
`rcbench-iomcu-v0.23.11.zip`, `rcbench-iomcu-rbmod-v0.23.11.zip`,
`rcbench-c6-2.13.0.bin`, `rcbench-c6-merged-2.13.0.bin` and `SHA256SUMS`.

A bench on 0.23.10 gets 0.23.11 over Wi-Fi: SETUP > UPDATES, RELEASES: TESTING,
CHECK FOR UPDATES, then hold the install button for 2s. With RELEASES: STABLE the
check reads `releases/latest`, which names 0.22.1, and offers nothing. At
link-up the panel offers to update the IOmcu over CAN (Controller Area Network)
when the IOmcu runs a different build. To set up a new bench, load both boards over USB
(Universal Serial Bus) as [First run, §1](docs/FirstRun.md#1-flash-both-boards)
describes.

The entries below cover the 26 pull requests merged since v0.23.10: #773 to
#798.

### Added

- On the rbmod carrier the panel warns about a low input supply: while the
  PD mini, which runs from the same input as the +15V net, reads it under
  13.5V, the alert band shows `INPUT 5.1V: NEEDS 15V. CHECK THE SUPPLY
  VOLTAGE` once, SUPPLY's head line and the PROG 5V box name the input in
  red, and the PROG 5V row of the READY card on KST, HITEC, LIMIT RUN and
  RUDDER AUTO reads `INPUT 5.1V < 15V` in red. PROG 5V ON, a KST or Hitec
  CONNECT and ARM + START of LIMIT RUN and RUDDER AUTO are refused with
  that text, and no output is switched. An input that goes low during the
  2s hold, during ARM's or ARM + START's steps up to the read-back, or
  before a run's CONNECT ends them the same way, with every output off.
  Without a PD mini reading there is no warning.
- After every ON of the carrier's programming-port 5V, the PROG 5V box's,
  ARM's and a KST or Hitec session's, INA3221 0x40 CH3 must read 4750mV or
  more within 200ms; otherwise every output goes off with `PROG 5V
  MISSING: 3.1V AFTER 200ms. CHECK THE SUPPLY VOLTAGE`.
- The name keyboard of FILES (RENAME, NEW FOLDER, NEW TEXT FILE) and of
  the screenshot popup edits at a cursor, a 2px bar. `<-` and `->` in the
  bottom row move it one character, Ä or ß one character too; a tap in
  the text field puts it in the nearest gap. A key types at the cursor,
  DEL takes the character before it, and a key past 59 bytes types
  nothing with the cursor kept. RENAME of a file starts with the cursor
  before the last full stop (`NOTES` before `.TXT`); a folder or a name
  without a full stop starts at the end. A name longer than the field's
  48 characters shows the part around the cursor. The bottom row is
  SPACE 3 columns, CLR, `<-` and `->` 1 each, CANCEL and OK 2 each; the
  screenshot popup's word keys draw in 12 x 24 in German.
- A run's name may carry a label behind its number,
  `MOTOR042_kv1200.CSV`: one `_` and 1 or more bytes, up to 46 behind a
  five-letter prefix. Every prefix (SERVO, MOTOR, SUPPL, ATEST, LIMIT,
  RUDDR and the older BENCH and ESC) reads it as the same run: LOGS and
  FILES keep its number, kind and place in the list, DELETE takes its
  plain report, and the next run takes one above a labelled number.
- RENAME LOG on MOTOR & ESC (German `LOG UMBENENNEN`), a 180 x 40px tap
  button in the strip row on LIVE and PROGRAM's list, gives the MOTOR log
  closed since power-on a label: `MOTOR042.CSV` becomes
  `MOTOR042_kv1200.CSV`. The name keyboard over the body edits the label
  alone, up to 46 bytes, with its cursor starting at the label's end; OK
  on an empty field gives the plain name back.
  The button acts only while the bench is SAFE with ARM not held, no log
  file is open and the log's card is still mounted; dimmed, a tap names
  the reason in the alert band until the button is live again or the
  keyboard opens. The logger renames the closed file as a FILES rename
  under the card's job lock (100ms wait), and the alert band says
  `Log renamed: MOTOR042_kv1200.CSV` as an amber notice for 4s, or why
  not in red. After a power cycle
  the button stays dimmed until the next MOTOR run ends.

- Every SERVO function screen shows the plot of what feeds the servo, one
  widget with a legend of volts, amps and watts in the traces' colours
  (`5.02V  0.120A  0.60W`): KST and HITEC under their READY rows (356px
  wide), TEST under SUPPLY's caps, LIMIT RUN under its state lines
  (600 x 58px), RUDDER AUTO right of ZERO and RESET MAX (260 x 48px), and
  LIVE, SWEEP and RUDDER right of SET A. A new reading repaints the plot
  and the rail line alone. The plots span 30.0s over 600 columns and scale
  over the same 600 points; a narrower one shows the newest of them.
- The PROG 5V box on SUPPLY shows the watts of the window,
  `5.02V  0.120A  0.60W`, and a 72 x 20px plot of the windows right of
  that line. On the SERVO hub the footer reads
  `PROG 5V ON 5.02V 0.120A` while the 5V is on, `--V --A` without a
  reading.
- The run's current limit, SUPPLY's SET A, is on the screens that run:
  TEST's PD MINI row reads `ON 2.00A` (amber `ON AT START 2.00A` while the
  steps switch it on), and LIMIT RUN's and RUDDER AUTO's PD MINI row
  `5.0V 2.00A`. A tap on the row opens SUPPLY's keypad, CURRENT LIMIT
  within SUPPLY's caps and OUTPUT LIMITS; with the output on and Confirm
  keypad on, SUPPLY's question comes first. No keypad opens while a run or
  its start steps are under way or while a programming port holds the
  supply. LIMIT RUN's and RUDDER AUTO's lists hold it as CURRENT, `SET A
  2.00A`, locked as `--` where no PD mini feeds the servo.
- RUDDER AUTO's list has Wait before PWM, the KST programmer's wait its
  sessions' LEAVE sends.
- A tap on TEST's METER row, while the run would read the PD mini, opens
  SETUP > SENSORS on the INA3221 part that watches the tester's target; the
  home tag returns to TEST.
- Each SERVO function screen sets the settings it runs on. A tap on the
  type pill of LIVE, SWEEP and RUDDER opens the servo profile, the hub's
  list, with TYPE in view; a tap on the RANGE row of LIMIT RUN's and
  RUDDER AUTO's READY cards, or on OUTPUT in TEST's list, opens it with
  PULSE MIN in view. LIVE's SETTINGS opens the profile. Each opens on a
  SAFE bench only and closes as the bench goes live, with the keypad,
  choice list or warning a row opened over it: nothing typed, picked or
  held there is taken.
- TEST's list adds RANGE (Range and OUTPUT) and DUT (DUT name and
  Report), and TEST's READY row RANGE opens the list on Range. SWEEP's list
  adds Dwell time. LIMIT RUN's and RUDDER AUTO's lists add DUT name and
  User logs. Range, Dwell time, DUT name, Report and User logs stay one
  setting each, whichever list sets them.
- TEST's READY card adds LOG: User logs `ON`, or `OFF` in amber. A tap
  switches and saves it; under a run or its start steps the tap is refused
  with `LOG: The run keeps its setting. Switch it after the run.`. LIMIT
  RUN's and RUDDER AUTO's cards hold 10 rows already, so User logs is a
  list row there.
- ESC STICK has a profile for the Flycolor FlyDragon Lite Plus (Lite+)
  20A, 30A, 40A and 50A (2-4S) and 30A and 40A 6S (3-6S),
  `flycolor-flydragon-lite-plus`. The menu is two-stage with 10 items in
  short and long beeps. It opens at full throttle before power-on, 7000ms
  to the menu. It sets brake, battery type, low voltage threshold, timing,
  startup mode, PWM frequency, voltage cutoff option and running mode.
  25 of the 73 profiles run; at 20V the list opens 24.

### Changed

- The STALL AT note on TEST and in the servo test's report states the
  rule: `STALL AT 2.00A must be below current limit 2.00A` and
  `STALL AT 2.00A must be below INA3221 range 1.638A`, German
  `BLOCKIERT AB 2.00A muss unter Strombegrenzung 2.00A sein` and
  `BLOCKIERT AB 2.00A muss unter INA3221-Bereich 1.638A sein`. It shows
  while STALL AT is at or above the limit or the range, and replaces
  `STALL AT 2.00A cannot be reached: current limit 2.00A`.
- LIMIT RUN's list has no Programming current row: without a PD mini the
  IOmcu stores a session's current limit and applies none, and with one
  the run takes SET A. The KST and HITEC pages keep Programming current
  for their own sessions.

- RUDDER AUTO's report and box show end points as the programming page
  does, with the unit named: a Hitec D series servo's in position counts,
  8192 the center (`LEFT END (0xB2): 3351 before, 3466 after (counts)`,
  where they read 4841, the distance from NEUTRAL), KST's and a classic
  Hitec servo's raw value (`(raw value)`). The HITEC page's TRAVEL names the unit in
  its D series labels: `NEUTRAL (COUNTS)`, `LEFT END (COUNTS)`, `RIGHT END
  (COUNTS)`.
- RUDDER's zero on the AS5600 survives a restart: ZERO saves it
  (`rud_zero`, `rud_zero_key`), and it comes back while the AS5600 is
  ANGLE SOURCE. Another source drops the saved zero. A zero on the IMU
  lasts until the restart and is never saved: its BLE link is not
  authenticated.
- RUDDER AUTO bounds each write: a register's new value lies within 50%
  of the model's first estimate for it, value0 x goal / measured0. A value
  past it ends the run as FAIL `end point too far from its estimate`
  before the write, with every output off and RESTORE offered.
- RUDDER AUTO refuses the IMU's AXIS Z (yaw) in 6-AXIS and in 9-AXIS. On
  a BWT901CL yaw drifts 2.4° in 100s in 6-AXIS; in 9-AXIS it rose 24°
  while the rudder moved and settled 38° off with the servo unpowered;
  the tolerance is 0.5°. The ANGLE row reads `YAW REFUSED` in red, the
  alert band `IMU YAW REFUSED: HINGE ON X OR Y`, ARM + START is refused, and a tap opens `TURN THE IMU 90°
  SO THE HINGE IS X OR Y` with `USE IMU AXIS X (ROLL)` and `USE IMU AXIS
  Y (PITCH)`, each written and saved as SETUP > SENSORS does. Roll and
  pitch stay allowed in either algorithm. The panel sends IMU algorithm
  to the sensor only when it changes, with one SAVE; a connection adds no
  write. Another IMU algorithm drops RUDDER's zero and MAX, as another
  axis does.
- The PROG 5V lost error on the carrier watches a KST or Hitec session's
  5V as well: under a session a finding waits for a PROG_SUPPLY page read
  that still reads GPIO 21 on.
- CONNECT on the KST and HITEC programmers is a 2s hold, as OUTPUT ON,
  where the session switches the servo's supply on: the carrier's PROG
  5V, a PD mini that answers, or a CLASSIC session. A release before 2s
  sends nothing and shows `Hold 2s to connect and switch the port's supply
  on.` On the rbmod carrier a low input refuses the press and ends a
  running hold. For a servo the operator powers, with no PD mini, CONNECT
  switches nothing on and stays a tap, so the sync keeps its 250ms after
  the tap. ABORT, LEAVE and RELEASE take a tap. READY's SERVO row says
  `Hold CONNECT 2s in the session.` where CONNECT holds; the session's
  messages name CONNECT without a gesture: `No servo connected. CONNECT
  first.`
- DONE of a stick run's manual step before a power-up is a 2s hold: the
  run switches the supply on after it. A release before 2s confirms
  nothing and shows `Hold 2s to confirm the step before the supply
  switches on.` The other steps' DONE stays a tap. A touch loss found
  after DONE's hold completed, before the supply reads on, ends the run
  with no ON written; CONNECT acts on the frame after its hold completes,
  so a touch loss found in between takes it back. Every control that
  switches a voltage, a supply or an output on is a 2s hold.

- The READY card on the SERVO screens (LIVE, SWEEP, RUDDER, TEST, LIMIT
  RUN, RUDDER AUTO, KST and HITEC) draws each row's state on a raised tag
  24px high in the button fill, its right end cut at 30° from vertical, so
  a row reads as a control that takes a tap. The tags of one card share
  the left edge the widest state needs. The label column is 10 cells wide,
  and the German label PROGRAMMIERER reads PROGRAMMER.
- English texts spell center: the CENTER button on SERVO LIVE and RUDDER,
  PULSE CENTER on the servo list, ENC CENTER on RUDDER's list, AS5600 center
  in SETUP > SENSORS, CENTER on the Hitec TRAVEL page, the warnings of the
  KST and Hitec pages, LIMIT RUN's refusal, the ESC WIRE notes, the servo
  reports, the help pages and the docs. German texts are unchanged. The
  BLHeli_S field CENTRE THROTTLE on ESC WIRE keeps its name, a field line of
  the ESC backup files, and the settings key `enc_centre` keeps its name, so
  saved files and settings keep loading.
- LIMIT RUN and RUDDER AUTO each keep their own SERVO, KST/CHASERVO, HITEC
  D SERIES or HITEC CLASSIC, saved in the settings (`lim_family`,
  `rauto_family`). A tap on the READY card's SERVO row opens the three
  over the left column; the SETTINGS list's SERVO row opens the same three.
  A pick is refused off a PROG PORT, while the bench is not SAFE, while a
  run or a start sequence runs and while a programmer holds the port. The
  series a Hitec run connects with is its screen's SERVO, not the HITEC
  page's SERIES. With HITEC D SERIES the list shows Hitec D receive under
  SERVO, the HITEC page's setting.
- HITEC's READY card has a SERIES row under PORT, D SERIES or CLASSIC: a
  tap opens the two over the left card and a pick writes the Hitec series
  the next CONNECT enters, the same setting as the SERVO tab's SERIES. The
  row is refused while the page holds the port or a CONNECT is under way.
- LIMIT RUN and RUDDER AUTO program at 5.0V. Every programmer session of a
  run, KST/Chaservo and Hitec, asks 5000mV with or without a PD mini; the
  KST and HITEC pages' Programming voltage settings (`SET_SERVO_PROG_V`) do not
  reach a run, and LIMIT RUN's list has no Programming voltage row. With
  a PD mini feeding the servo, START sets it to 5.0V, SET A kept, and the
  start sequence's read-back waits for the PD mini's reading at 5.0V; the
  PD mini stays at 5.0V after the run. SUPPLY's limits that leave out 5.0V
  refuse the hold with `PD MINI: 5.0V OUTSIDE ITS LIMITS` on the supply
  row, and a tap there opens SUPPLY's settings at OUTPUT LIMITS. The
  supply row reads `5.0V` for PROG 5V and PD MINI. The `TAP: HV WARNING`
  and `PROGRAMMING: SUPPLY SET BELOW 4.8V` refusals leave both screens.

- RUDDER's and RUDDER AUTO's READY row ANGLE, and the ANGLE SOURCE row of
  their SETTINGS lists, open the ANGLE SOURCE list on a SAFE bench, with a
  reading or without: `AS5600` (`AS5600: OFF IN SETUP`, which opens SETUP
  > SENSORS on the AS5600, while it is off), the IMUs the last scan found
  with name, full address, address type (`P` public, `R` random) and RSSI,
  `NO IMU FOUND` after a scan that found none, and `SEARCH FOR IMU`, which
  switches the IMU on when it is off and scans once Bluetooth LE runs. A
  pick sets ANGLE SOURCE, and an IMU pick binds the sensor and switches the
  IMU on. While the IMU link takes no bind (no sync with the C6, the
  calibration running, the IMU off) the sensors but the bound one are
  refused with the reason in the alert band.
- SETUP > SENSORS > IMU shows Angle source as its second row, also while
  the IMU is off, so the source goes back to the AS5600 without switching
  the IMU on. SCAN FOR SENSORS on the IMU screen takes a press with the IMU
  off: it switches the IMU on and scans once Bluetooth LE runs. The card's
  state line reads `IMU OFF: SCAN SWITCHES IT ON`.
- TEST's and LIMIT RUN's READY cards show an ANGLE row after METER: the
  angle source in green while a run reads it, `AS5600 OFF` or `IMU X+ NO
  READING` in amber while it does not. The row refuses nothing; a tap opens
  the ANGLE SOURCE list on a SAFE bench, and the AS5600 entry's SETUP jump
  returns to TEST or LIMIT RUN. LIMIT RUN's card holds 10 rows.

### Fixed

- LIMIT RUN's card names the output of the last run, such as
  `PROG PORT 1 GPIO 13`, in the language selected in SETUP > PANEL >
  Language: after a change of that setting the line follows on the next
  frame, as the card's other lines do. The report keeps the language of the run.
- A hardware stop button pressed while the bench is ARMED clears when it
  is released: HWSTOP, or FAULT 10, goes 80 to about 180ms after the line
  closes, and no later than about 700ms after the press. The panel's stop
  from the IOmcu withholds the heartbeat for 300ms
  (`ARMING_STOP_WITHHOLD_MS`) and then edges the line again; the stop
  stays latched, the bench stays SAFE with every output off, and only a
  new ARM hold switches to ARMED. Only that stop, the IOmcu's refusal of
  ARM, has the window: an operator's STOP, a link lost or found, an arm's
  handshake past its deadline, touch lost under an arm and a stalled
  render loop withhold the line until an ARM hold or the STOP reset, and
  so does any of them after the refusal.

- LIVE, SWEEP and RUDDER set the PD mini's voltage and current limit and
  show the supply's plot. A SET row under the READY rows holds
  SET V and SET A, 80 x 48px each: a tap opens SUPPLY's keypad inside its
  OUTPUT LIMITS, a value typed while the output is on asks SUPPLY's
  question where SETTINGS > KEYPAD asks it, ARMED or SAFE, a voltage
  raised past 6.0V waits for HV SERVOS ONLY, and a programming port
  holding the PD mini refuses the tap and names the hold. Right of SET A
  a 180 x 48px plot shows the volts, amps and watts of the last 9.0s on
  TEST's series and scales. On the rbmod carrier's programming port the
  row reads `PROG 5V`, `5V FIXED` and takes no tap, and the plot and the
  rail line show the INA3221 channel that watches the PROG 5V. OUTPUT ON
  stays off these screens: ARM's 2s hold switches the supply on. SPEED,
  the type pill (32px tall), the buttons and the rail line move down
  to make room: the rail line sits at y 412.
- On the rbmod carrier's programming port the rail line and the plot of
  every SERVO function screen read the PROG 5V's INA3221 channel. Without
  a window of it the line reads `PROG 5V NO READING` and `--V  --A`
  instead of the rail meter's values, which could be the PD mini's.
- LIMIT RUN's ARM + START failed with `PD MINI FAILED: SERVO SUPPLY BELOW
  3.0V OR NOT READ` when the PD mini read its output ON before the rail
  had risen, and the RAIL row read red for a frame. READ-BACK judges a
  rail read low on every window until its 1000ms are up: a rail that
  rises in that time starts the run, one still under 3.0V at 1000ms fails
  the step with every output off. The same holds for RUDDER AUTO's and
  LIMIT RUN's `PROGRAMMING: SERVO RAIL BELOW 4.8V` after PROG 5V on the
  rbmod carrier. While READ-BACK waits the row reads amber.
- SEARCH FOR IMU beside a bound sensor that holds the link read `NO IMU
  FOUND` while that sensor's row stood above it: a connected sensor does
  not advertise, so no scan lists it. The list reads `NO OTHER IMU FOUND`
  then, the IMU screen `NO OTHER SENSOR FOUND: THE BOUND ONE IS LINKED`.
- RUDDER AUTO's `LOAD HITEC015 IN FILES` or `RESTORE IN KST` stayed after
  the servo's values were put back or written otherwise on the HITEC or
  KST page, until the next run. The line names the report once a
  read or write there shows the values before the run, or values the run
  did not leave; after an end with a write's answer missing, only the
  values before the run.
- RUDDER AUTO could program the 1000us side's end point for the 2000us
  side. Trigger: the 1000us side within TOLERANCE at its first measure,
  so its register was never found by a write, and the 2000us side's first
  write tried LEFT ANGLE or LEFT END first; an angle change from the
  angle source's drift (1.4° against 0.5° expected, IMU in 6-axis mode)
  read as that side moving. The writes after it moved nothing on that side
  and the run went on to `8 writes per side reached`, LEFT END on a
  D485HW left at 6627 counts against 4726 before the run. A Hitec D
  series servo set to CW has its registers from the read: LEFT END at
  1000us, RIGHT END at 2000us. On every other servo the first write of a
  side goes to the register of the side's name, the other one with
  REVERSION (Hitec: CCW) on. Two writes in a row whose expected change
  sums to TOLERANCE or more and that do not move their side, or move it
  the wrong way, end the run as FAIL with `writes do not move the 2000us
  side` (or the 1000us side); so does a side that neither register moves
  while it is being found. The run ends with every output off, and AUTO's
  third line offers RESTORE or names the backup file.
- LIMIT RUN's and RUDDER AUTO's SERVO set to HITEC fell back to
  KST/CHASERVO after a restart and after opening the KST programmer from
  the hub; opening the HITEC programmer set it to HITEC. Both screens
  shared that one value. Each screen's SERVO changes only by a pick on
  that screen.

- A red READY row on RUDDER AUTO, LIMIT RUN, TEST, LIVE, SWEEP, RUDDER,
  KST and HITEC cut a gate text longer than its 20 cells after a whole
  word: `IMU YAW REFUSED:`, `SET ZERO WITH THE`, in German `IMU-GIEREN
  GESPERRT:`. Each such text has a tag of 20 cells or fewer in English and
  German, its own text entry, which the row shows: `YAW REFUSED`, `ZERO
  NOT SET`, `BELOW 3.0V`, `NEEDS 850-2150us` for a Hitec model's travel.
  The alert band and a tap on the row keep the whole text. One table in
  `servo_ready.c` holds the tags for every card, and
  `test_servo_ready_tags` fails on a text that can reach a row and is
  longer than 20 cells after its tag. The PORT row's port line is the PORT
  button's line of up to 25 cells, and a row still cuts it after a whole
  word: `PORT 1 GPIO 13 PWM OFF` reads `PORT 1 GPIO 13 PWM`.
- A KST or Hitec CONNECT on the rbmod carrier with an input supply of 5V
  instead of 15V did nothing and said nothing: M7 cannot make the ports'
  5V from it. CONNECT is refused with the input named while the PD mini
  reads it under 13.5V, and a 5V that does not reach 4750mV within 200ms
  after the session switches it on is an error with every output off.
- SERVO's PORT list on a board without the carrier, with the binding read
  and no output bound as SERVO PWM, offers a way to bind one: its first
  entry reads `OUTPUTS: NO PIN, OPEN OUTPUTS` and a pick opens OUTPUTS on
  the SERVO PWM protocol. The home tag there returns to the SERVO screen
  the list was opened on (LIVE, SWEEP, TEST, LIMIT RUN, RUDDER or RUDDER
  AUTO).
- A tap on LIMIT RUN's red METER row opens SETUP > SENSORS, and the home
  tag there returns to LIMIT RUN instead of the SERVO hub.
- The red METER row on LIMIT RUN and RUDDER AUTO opens SETUP > SENSORS on
  the INA3221 part whose channel watches the tester's target, such as
  0x41, instead of 0x40 every time; with no channel watching, on the first
  part fitted.
- With the IMU as ANGLE SOURCE, RUDDER AUTO, the servo test and the LIMIT
  RUN wait for the still time of the IMU axis setting alone: that axis
  within 0.5° (`IMU_STILL_DEG`) for 500ms. Roll and pitch may move while
  the run reads yaw: a pitch that creeps 1°/s while yaw holds within 0.1°
  leaves yaw's still time running, and RUDDER AUTO takes the angle instead
  of ending with `surface not still within 3s`. The settle of IMU FILTER
  above 1 is judged per axis too.

## 0.23.10 - 2026-11-08

0.23.10 is a testing release. It removes the stall before `app_main()` in
which release 0.23.9 stopped in about 1 start of 5 on the ESP32-P4 panel
(#770). Its minor number, 23, is odd. GitHub publishes it as a pre-release
and does not mark it as latest. It runs on the ESP32-P4 panel, as 0.23.9
does; an ESP32-S3 panel stays on the 0.22 line and is not offered it. The
link protocol is 4.37, as in 0.23.9. The assets are
`rcbench-panel-p4-v0.23.10.zip`, `rcbench-panel-p4-v0.23.10.bin`,
`rcbench-iomcu-v0.23.10.zip`, `rcbench-iomcu-rbmod-v0.23.10.zip`,
`rcbench-c6-2.13.0.bin`, `rcbench-c6-merged-2.13.0.bin` and `SHA256SUMS`.

A bench on 0.23.9 gets 0.23.10 over Wi-Fi: SETUP > UPDATES, RELEASES: TESTING,
CHECK FOR UPDATES, then hold the install button for 2s. With RELEASES: STABLE the
check reads `releases/latest`, which names 0.22.1, and offers nothing. At
link-up the panel offers to update the IOmcu over CAN (Controller Area Network)
when the IOmcu runs a different build. To set up a new bench, load both boards over USB
(Universal Serial Bus) as [First run, §1](docs/FirstRun.md#1-flash-both-boards)
describes.

The entries below cover the 22 pull requests merged since v0.23.9: #750 to
#771.

### Changed

- MOTOR & ESC and SUPPLY end in a common footer of three 328 x 48px
  slots at body y 444: the screen's name with the pins or source it drives
  (warning colour with none), the 2s hold (ARM / DISARM, OUTPUT ON / OFF)
  and SETTINGS. SETTINGS opens a settings list over the body, SETUP's
  category list as a shared widget (`ui_setlist`), only while the screen
  drives nothing, and the list closes when the screen goes live.
- MOTOR & ESC's SETTINGS tab and SUPPLY's LIVE | SETTINGS strip with its
  LIMITS | PD MINI tabs give way to the list: MOTOR & ESC lists the 8 ESC
  settings, SUPPLY the 9 supply settings, the PD mini's wiring under its
  heading and RESET PD MINI. A change applies at once; SAVE asks for the
  write, as on SETUP, and the home tag shows the leave warning over an
  unsaved change. RESET name resets the list's own settings only.
- ARM and OUTPUT ON / OFF move from the CONTROL card to the footer's
  middle slot, x 348 to 676. SUPPLY's plot is 78px tall; its header row
  starts at x 18. SUPPLY offers no guide page while its output is on, as
  either dock covers OUTPUT OFF.
- ESC STICK, IMU, UPDATES, LOGS, FILES, RECEIVER, BATTERY and BALANCE end
  in the footer. ESC STICK's SETTINGS lists the supply and the 12 timing
  settings in place of its TIMING page; IMU's middle slot is
  HOLD 2s: CALIBRATE and its SETTINGS opens SETUP's SENSORS list at the
  IMU entry; UPDATES' middle slot is the download's hold and its SETTINGS
  lists the reminder and the releases; LOGS' and FILES' SETTINGS open
  SETUP's SD CARD list, whose home tag returns to them. RECEIVER, BATTERY
  and BALANCE show the name alone. UPDATES' and ESC STICK's settings write
  on SAVE only.
- LOGS shows 5 files and FILES 4 rows a pane; their rows of buttons are
  48px tall at body y 388. RECEIVER's lanes are 44px, BATTERY's rows 28px,
  BALANCE's disc 128px in radius.
- A press on a locked row of a settings list names the lock in the alert
  band. The PD mini pins alert reads
  `PD mini pins rejected. Check them in SUPPLY's SETTINGS.`
- Every 2s hold flashes on the frame it completes, 300ms in phases of 50ms:
  white, black, then the button's new colour, twice. The flash starts in
  `ui_hold_tick()`, so START TEST, ARM + START, START on AUTO, the
  warnings' and programmer pages' holds, KST EXPERT MODE, HOLD 2s TO RUN,
  the ESC wire holds, UNBIND ALL PINS and OVERWRITE flash as ARM does. A
  button that goes as its hold fires flashes where it was drawn.
  `tools/check_holds.py --check` holds every `ui_hold_begin()` to its draw
  and its step in CI (continuous integration).
- Buttons take their colour from what a press does to an output: green
  available, red while it drives an output, amber while it waits, grey
  refused. CENTRE, SWEEP, the rudder's 1000us, CENTRE, 2000us and ZERO and
  the KST and Hitec programmers' CONNECT, ENABLE WRITE TO SERVO, WRITE n
  VALUES and MOVE SERVO follow it; PAUSE is red while a sweep drives.
  RESET CATEGORY, DISCARD and READ AGAIN are neutral, SAVE on SETUP green
  while values are unsaved and its NOT SAVED a red label on a neutral
  button, LOGS' OPEN and PLOT neutral, DELETE on FILES and LOGS neutral
  with a red label (docs/Screens.md, "Button colours").
- A tap on a grey START TEST, HOLD 2s: ARM + START or HOLD 2s TO START on AUTO
  puts its reason in the alert band for 4s, as a hold's hint.
- SERVO opens on a hub of 8 tiles of 328 x 130px in SETUP's grid: LIVE,
  SWEEP, TEST, LIMIT RUN, RUDDER, RUDDER AUTO, KST and HITEC. Each opens a
  function screen of its own; KST and HITEC are grey with the reason while
  the IOmcu lacks the capability or another session holds the port. The
  strip LIVE | TEST | PROGRAM | RUDDER | SETTINGS, PROGRAM's list and
  RUDDER's AUTO | MANUAL button give way to the tiles. The home tag goes
  from a function screen to the hub and from the hub to the menu.
- The hub's footer holds SERVO with the port line and SETTINGS, which opens
  the servo profile every function uses: OUTPUT (type, rate, pulses, trim,
  travel, reverse, HV) and DUT (name, report). It opens at any time. Each
  function screen's footer holds its name with the port line, ARM / DISARM
  and SETTINGS for that function's list, which opens only while SAFE:
  SWEEP's curve, TEST's and LIMIT RUN's run settings, RUDDER's LENGTH and
  ENC CENTRE, RUDDER AUTO's and HITEC's lists, KST's EXPERT MODE page.
  LIVE has no list.
- The output card's TARGET row gives way to the PORT button, 380 x 48px at
  the card's top: a tap opens OUTPUTS and PROG PORT 1, PROG PORT 2,
  PROG PORT 3 and PROG PORT 4 over the left card, and a pick sets SERVO
  TESTER. It opens nothing while
  ARMED, while ARM is asked, or while a programmer holds the port, and the
  alert band names the lock.
- No SERVO list or page of rows opens while a programmer session holds its
  port or a finger is still on another control of the screen
  (`A finger is still on another control. Lift it first.`), and a page of
  rows closes as the bench goes live. The run card's SETTINGS follows the
  footer's rule and is grey while it refuses. The PORT list takes no open
  and no pick while a finger holds another press.
- A PROG 5V switched on in SERVO's box stays on from one SERVO screen to
  another and goes off when SERVO is left; the hub's footer reads
  `PROG 5V ON` in the warning colour while it is on. Every leave of a
  function screen switches the bench to SAFE. SERVO offers no guide page
  while ARMED, as either dock covers part of DISARM.
- A limit run or a RUDDER AUTO run that wrote names `RESTORE IN KST` in
  place of `RESTORE IN PROGRAM`. The KST programmer's hint on the standard
  outputs reads `Tap PORT and pick a PROG PORT.`
- RUDDER AUTO has a READY card in the output card's place, 380 x 374px:
  one 30px row for each check of the start gate (PORT, SERVO, METER,
  ANGLE, ZERO, RANGE, PROGRAMMER, the supply, PORT PWM, ARM) and the
  meter's volts and amps under them. A row is green when met, amber when
  the hold does it, red when any of its texts refuses the hold, grey while
  it waits on PORT. The PD mini's output off is amber only while the rail
  reads under 3.0V; a rail fed from elsewhere keeps the row red. With
  the PD mini off and a set point past 6.0V the row is red with
  `TAP: HV WARNING`: the hold switches nothing, and a tap on the row opens
  OUTPUT ON's HV warning. A tap on PORT, SERVO, METER, ANGLE or ZERO takes its fix; a tap on
  another red row names it in the alert band.
- RUDDER AUTO's start is the footer's `HOLD 2s: ARM + START`. It switches
  PORT PWM on, then PROG 5V on the carrier or the PD mini where it feeds
  the servo, waits up to 1000ms for the read-back and an INA3221 window
  begun after it, arms, waits up to 500ms for ARMED and starts the run on
  the settings as they read when the hold fired
  (`shared/servo/servo_start_seq.c`). A part or ARMED that reads back only
  after its time fails the step. A failed step switches every output off
  and the alert band names the step of the failing part, for example
  `PROG 5V FAILED: NO READ-BACK IN 1000ms`. A press on the hold during the
  steps ends them the same way, whatever is open over the screen; the left
  card's rows take no press meanwhile. The START button on the left card is
  gone.
- While a finger holds ARM + START, and while its steps run, PORT opens
  nothing and takes no pick, and TARGET, PORT PWM and SETTINGS are locked.
  While any of SERVO's holds has its finger down, the READY card takes no
  tap.
- LIMIT RUN is on the function frame. The left card holds the mode line,
  the output line, LOW END and HIGH END in 295 x 96px cells with the ends
  the last run found first, and the state lines from y 178, 24px apart.
  The READY card in the output card's place has nine rows from
  `lim_blocked()`'s checks: PORT, SERVO, METER, RAIL, RANGE, PROGRAMMER,
  the supply, PORT PWM and ARM, each text on exactly one row. A rail under
  3.0V is amber while SAFE where the hold's supply feeds it.
- LIMIT RUN's start is the footer's `HOLD 2s: ARM + START`, RUDDER AUTO's
  start sequence: PORT PWM, PROG 5V or the PD mini, the read-back in
  1000ms, ARM in 500ms, the run on the settings as they read when the hold
  fired. A row that turns red under the finger drops the hold. After the
  run's last command the bench switches to SAFE; the PROG 5V stays on.
  START LIMIT RUN and the run's box under the card are gone.
- LIMIT RUN's SETTINGS opens a list: MODE, SERVO, SERVO PULSES and the
  programmer's Programming voltage, Programming current and Wait before
  PWM. MODE, SERVO and SERVO PULSES are locked off a PROG PORT with
  `On a PROG PORT only: choose one with PORT`.
- TEST starts from the footer's `HOLD 2s: ARM + START` on the same
  sequence: from SAFE it switches PORT PWM on where the port needs it, arms,
  waits up to 500ms for ARMED and starts the automatic test on the settings
  as they read when the hold fired. The run's steps switch the PD mini at
  each step's voltage. During the run the slot reads STOP TEST and ends the
  run on its press. Every end of a run, PASS included, switches the bench to
  SAFE. START TEST and SETTINGS on the left card are gone; the plot moves
  to the left card under SUPPLY's caps.
- TEST has a READY card in the output card's place: PORT, METER, PD MINI,
  STEPS, RANGE and ARM. A PD mini off while the INA3221 reads 3.0V or more
  on the rail refuses the hold, `RAIL LIVE WITH THE PD MINI OFF: FED FROM
  ELSEWHERE`. A step past 6.0V turns the hold into a tap that opens HV
  SERVOS ONLY, whose 2s hold arms and starts.
- TEST's SETTINGS is one list of 17 rows under four headings, VOLTAGE
  STEPS, BROWN-OUT, PASS/FAIL LIMITS and LENGTH AND TIMING, in place of the
  automatic test's page of rows and the brown-out walk's page. Each
  heading's line names what its rows give; the BROWN-OUT line names the
  walk with its count, `From 5.00V down in 0.20V steps to 3.30V, 10
  voltages`. Step 7.4V and Step 8.4V take no press with HV SERVO off, Test
  time none by MOVES, Movements none by TIME. The list writes only on SAVE;
  DISCARD puts the stored values back.
- LIVE, SWEEP and RUDDER show READY rows in the output card's place:
  PORT, SUPPLY and ARM, and on RUDDER ANGLE and ZERO between PORT and
  SUPPLY. SPEED, the type pill and the buttons sit under the rows (CENTRE
  and RELEASE on LIVE, SWEEP and RELEASE on SWEEP), the rail line with the
  meter's volts and amps at y 404. The SET row, the plot and the PROG 5V
  box leave these screens.
- ARM on LIVE, SWEEP and RUDDER switches on what reads off before it arms:
  PORT PWM on a programming port, then PROG 5V on the carrier or the PD
  mini's output, through the steps of RUDDER AUTO's start (read-back
  within 1000ms, ARMED within 500ms). Its hint reads
  `Hold 2s: the port and its supply go on, then ARM.` and it flashes 300ms
  as it fires. ARM leaves the PD mini off past 6.0V, where the red SUPPLY
  row opens OUTPUT ON's HV warning on a tap, and beside a rail an INA3221
  reads at 3.0V or more with the PD mini off. DISARM, STOP and a failed step
  switch every output off; PROG 5V stays on between SERVO screens.
- The rail line under a READY card reads SIMULATED after the meter's name
  while the panel's model is the supply.
- The KST and HITEC sessions have no CLOSE; their tab row runs the session's
  full width, five tabs of 120px. The home tag is the way back: an editor
  closes first, a held port asks for LEAVE, and a session that holds no
  port ends and the screen goes to the hub.
- KST and HITEC show a READY card in the output card's place: PORT, the
  supply CONNECT switches (PROG 5V, PD MINI or SUPPLY) and SERVO, the servo
  read, with the rail line under them. A tap on PORT opens the PORT list,
  locked while the session holds the port; a tap on the supply row while
  it reads ON switches it off, as OUTPUT OFF does, also under a panel over
  the left card; a tap on another row not met names it in the alert band. The output card's SET row, SPEED,
  CENTRE, SWEEP, RELEASE and the PROG 5V box are gone from both screens.
  No SERVO function screen shows the output card.
- The footer's middle slot on KST and HITEC is the session's WRITE n
  VALUES, from any tab, in place of ARM: the same tap as the session's own
  button, grey and naming why before CONNECT and the read, with no value
  changed, while a step runs and while a page is open. A finger on a READY
  row or on WRITE keeps SETTINGS and the PORT list shut.

- The panel sets the Bluetooth IMU's output content register RSW (0x02) to
  0x0C: angle (0x53) and angular rate with the battery (0x52), 2 frames a
  sample in place of the 4 of the sensor's default 0x1E. It writes unlock,
  RSW 0x0C and SAVE once on a connection whose first 8 good frames show
  other types; a sensor that already sends 0x52 and 0x53 only gets no
  write. On one panel the BLE link carried about 570 frames/s (6.3kB/s):
  4 frames a sample overflow it above about 140Hz, 2 frames a sample leave
  room for about 285Hz. The sensor stores RSW, so another device reading it
  afterwards gets 0x52 and 0x53 only until the sensor's app sets RSW back
  ([IMU](docs/IMU.md#the-sensor)).
- Carrier rev 1 rework item 3 is a 5.6V zener of 2W or 5W, for example
  SMBJ5339B-TP (5.6V 5W, SMB package), in place of a 1W one: its dynamic
  impedance is about 1Ω against about 5Ω (typical datasheet values), so
  its clamp stays lower at higher back-feed
  ([Carrier, Rev 1 rework](docs/Carrier.md#rev-1-rework)).

- A further finger on a stop control acts on its press whatever other
  fingers rest on the glass: SUPPLY's OUTPUT OFF and PROG 5V OFF, the
  Hitec programmer's MOVE SERVO ON and the searching FIND STOP key, and the
  supply row of the SERVO screens' READY card. A held tap on a control
  that a stop ended starts nothing on its release. A slider, the SERVO
  dial and SPEED follow only the finger that started the drag; a second
  finger sets SPEED while the first drags the dial.

### Fixed

- The panel starts without the stall before `app_main()` that 0.23.9
  showed in about 1 start of 5: core 0 hung on a store or load in internal
  memory while core 1 read `port_xSchedulerRunning[0]` back to back in
  ESP-IDF's wait for the scheduler, and the watchdog reset the chip after
  10s or the start ended in a store access fault. The build patches that
  wait to one read about every 10us (`firmware/panel/core1_wait.cmake`):
  0 stalls in 60 starts against the release's 11 in 60 in the same hour.
- The steps of ARM and of START on the SERVO screens start with a
  FAILSAFE CLEAR step of up to 500ms while the IOmcu's failsafe is latched
  (`FAULT 01`) and the bench is SAFE. A latched failsafe made the IOmcu
  refuse the supply step, and the steps ended in a read-back timeout. A
  failsafe still latched after the step ends the steps at once with its
  reason in the band.
- UPDATES' release pane says `Waiting for the C6 radio update to finish.`
  while the C6 radio update runs. It said
  `Waiting for the IOmcu update to finish.` for both updates.
- A servo report's current cells print the whole mA as an int. gcc 14.2 on
  aarch64 failed `tools/render_ui.py`'s `-Werror` build with a
  format-truncation warning on the `%ld` text.
- On the rbmod carrier PORT PWM ON on OUTPUTS > PROG PORT n is taken while
  PROG 5V reads OFF. The tap did nothing, and leaving SERVO switches off
  a PROG 5V that SERVO switched on, so PORT PWM could not be switched on
  at all. The pulse still waits for PROG 5V to read ON and comes on only
  while SAFE. The line under the rows reads
  `PORT PWM ON: ARM ON SERVO SWITCHES PROG 5V AND PULSES ON`.
- RUDDER AUTO and START LIMIT RUN with PORT PWM off say what to do:
  `PORT PWM OFF: SWITCH IT ON IN OUTPUTS` while SAFE and
  `PORT PWM OFF: DISARM, SWITCH IT ON IN OUTPUTS` while ARMED. The line
  read `PORT PWM OFF. NO PULSES ON THIS PORT.`, also with PORT PWM on and
  the pulse waiting: that case reads
  `PORT PWM ON, WAITING FOR SAFE: DISARM, THEN ARM` on every board, or
  `PROG 5V OFF: START SWITCHES IT ON` on the carrier with PROG 5V off.
- RUDDER AUTO and START LIMIT RUN name a programmer session that holds
  the port, `LOCKED: SERVO PROGRAMMING USES THE PORT`, before PORT PWM.
  They read `PORT PWM OFF. NO PULSES ON THIS PORT.` while the session held
  it.
- On the rbmod carrier OUTPUT's note in SERVO's settings reads
  `PROG 5V OFF: ARM SWITCHES IT ON` with PORT PWM on and PROG 5V off, and
  the READY card of TEST, RUDDER AUTO and LIMIT RUN reads
  `PROG 5V OFF: START SWITCHES IT ON`. Both named the PROG 5V box, which
  only SUPPLY shows.
- A limit run that ends as FAIL, `900-2100 NOT IN 1000-2000us` among
  them, switches the PD mini's output and the rbmod carrier's PROG 5V off
  once its LEAVE gave the port back, and leaves the bench SAFE. RUDDER
  AUTO's read that finds no servo does the same. Both left the supply on.
- LIMIT RUN's and RUDDER AUTO's ARM row reads SAFE while a session of the
  programmer holds the bench SAFE, as the band does. It read ARMED for the
  whole run.
- The start steps' failure band, `PD MINI FAILED: STOP` among them, goes
  when its SERVO screen is left. It stayed on the next screen for up to
  30s.
- The hub's TEST tile names the steps a run takes, `4.8-6.0V, BROWN-OUT`
  with HV SERVO off. It read `4.8V TO 8.4V, BROWN-OUT` whatever the
  settings.
- On SUPPLY, OUTPUT OFF pressed by a second finger ends the first finger's
  drag on a set point's track: its later moves and its lift change
  nothing. The lift set the point after the output was off.

## 0.23.9 - 2026-11-06

0.23.9 is a testing release. Its minor number, 23, is odd. GitHub
publishes it as a pre-release and does not mark it as latest. It runs on the
ESP32-P4 panel, as 0.23.8 does; an ESP32-S3 panel stays on the 0.22 line and
is not offered it. The link protocol is 4.37; 0.23.8 has 4.36. The assets are
`rcbench-panel-p4-v0.23.9.zip`, `rcbench-panel-p4-v0.23.9.bin`,
`rcbench-iomcu-v0.23.9.zip`, `rcbench-iomcu-rbmod-v0.23.9.zip`,
`rcbench-c6-2.13.0.bin`, `rcbench-c6-merged-2.13.0.bin` and `SHA256SUMS`.

A bench on 0.23.8 gets 0.23.9 over Wi-Fi: SETUP > UPDATES, RELEASES: TESTING,
CHECK FOR UPDATES, then hold the install button for 2s. With RELEASES: STABLE the
check reads `releases/latest`, which names 0.22.1, and offers nothing. At
link-up the panel offers to update the IOmcu over CAN (Controller Area Network)
when the IOmcu runs a different build. To set up a new bench, load both boards over USB
(Universal Serial Bus) as [First run, §1](docs/FirstRun.md#1-flash-both-boards)
describes. The IMU (inertial measurement unit) is read over Bluetooth LE (Low
Energy) in place of an HC-05; an HC-05 binding is not carried over, so scan
and bind the sensor once on SETUP > SENSORS > IMU.

The entries below cover the 14 pull requests merged since v0.23.8: #734 to
#747.

### Added

- IMU filter (SETUP > SENSORS > IMU, key `imu_filter`): a low-pass on the
  IMU's angle, per angle frame and axis, deg += (new - deg) / k with k 1 to
  50, default 1 (no filtering). It covers 63% of a step in about k frames:
  at 10Hz IMU filter 10 takes about 1s. The first frame after a connect, a
  reconnect, a bind or a stale reading seeds it; the difference is wrapped
  at ±180°. The IMU screen, RUDDER, AUTO and the servo runs read the
  filtered angle. The IMU's still time reads 0 until the filtered angle
  lies within 0.05° of the sensor's (`IMU_SETTLE_DEG`), and AUTO waits
  3000ms plus the filter's longest settle (`imu_filter_settle_ms()`,
  11,700ms for IMU filter 10 at 10Hz) before NOT STILL. Host-tested by
  `test_imu_filter` and `test_servo_rauto_filter`.
- Bluetooth LE host on the panel: NimBLE on the P4, the controller on the
  ESP32-C6, HCI over the existing SDIO link (esp_hosted 2.13.0, VHCI).
  `main/panel_ble.c` starts it on the task `blestart`: the C6's link, the
  controller init and enable requests for a C6 that reports 2.5.2 or later
  (the board's C6 reports none and runs its controller without them; it
  gets them only after a missing sync), the host task `nimble_host` and the
  wait of 3,000ms for its sync, logged as `ble: synced in <n>ms` or `ble: no sync within
  3000ms`. Its events go to a queue of 32 x 64 bytes. The first IMU ON
  starts it; the console build's `ble scan` starts it too and prints every
  report of a 10,000ms scan.
- `protocols/bleuart`: a BLE (Bluetooth Low Energy) central for the ISSC
  Transparent UART service of the BWT901CL, without radio code. It parses
  advertising reports into a scan list of 8 devices, connects to the bound
  address, discovers the service, subscribes to 1E4D, reads 6DAA once,
  writes commands on 8841 and reconnects 1000ms after a failure or drop.
  Host-tested by `test_bleuart`, `test_bleuart_link` and
  `test_bleuart_adv`.
- Browser test of the Wi-Fi page's file manager. `test/host/wa_page_dump.c`
  writes the page `wa_page_main()` builds, and `test/host/wa_mock_server.py`
  serves it with a mock of the file API, its refusals and its request guard.
  `test/web/files.spec.ts` runs 18 tests in Chromium in English and German:
  paging through 49 entries, the highlight classes of a report against
  `text_hl_line()`, an edit and save, the 412 round trip with the unsaved
  question, upload, rename, move and delete, and the write buttons while
  writes are closed. The CI job is `Web file manager browser test`.
- The IOmcu console prints the boot ROM's record of each start after its
  reset line: `rcbench-iomcu: boot type NORMAL partition 1 source slot 0
  diagnostic 0x00010355`. It names the boot type, the partition booted, what
  the diagnostic word describes and the word, read through
  `rom_get_boot_info()`. After `picotool reboot -a -g 0` the word shows
  which steps slots A and B passed. Both boards, rp2350_can and rbmod.
- The screen guide covers OUTPUTS and SETUP. "?" opens pages for each
  state: SETUP's tiles, a list and SENSORS (2 pages each); OUTPUTS' board
  view and a PROG PORT entry (2 pages each) and its grid view (1 page). They
  mark up to 5 controls a page and all show while ARMED, since neither
  screen drives an output. An open list, a keypad, a keyboard or the
  warning on leaving SETUP has no guide.
- The screen guide covers LOGS and FILES: LOGS' file list and import view
  (2 pages each) and its plot (1 page), FILES' panes (3 pages). The DELETE
  question, a box, a keyboard and the text viewer have no guide.
- MOVE SERVO on the Hitec programmer's TRAVEL tab moves a D series
  servo's horn to the NEUTRAL, LEFT END or RIGHT END being edited, inside
  the held session, while the bench stays SAFE. A 2s hold switches it on,
  with a PD mini answering with its output on and DIRECTION CW; it is
  refused on the rbmod carrier's fixed 5V. The three positions get `-`
  and `+` keys of 8 counts with repeat. Each pass writes target 0x1E and
  reads position 0x0C, 150 counts at most a pass, inside the reach of the
  stored ends. A lag over 150 counts on 2 passes, 80% of the current
  limit for 400ms or an AS5600 angle that does not follow moves the horn
  back 75 counts. The end writes 0x1E = 3000, restarts the servo and
  holds 16 registers against the start; nothing is saved. STOP, a switch
  to SAFE at the bench, a lost link, the supply off and a failed read end
  it at once with every output off. The thresholds and the target-to-pulse
  model are not measured.
- FIND STOP, in DIRECTION's row while MOVE SERVO runs, searches for the
  mechanical stop of one side: the horn goes to NEUTRAL, then 37 counts
  outward every 2 passes up to the reach's edge, for 40s at most. A bind
  sets LEFT END or RIGHT END in the draft 75 counts inside the stop;
  nothing is written. The search's step, cap and the stop found are not
  measured.
- Host tests of the Hitec line's RP2350 driver and of the end of a LISTEN's
  answer. `test/host/test_hitec_line.c` (13 cases) runs
  `protocols/hitec/rp2350/hitec_line.c` on a fake of the pico-sdk: a
  transaction past its time and every abort stop the state machine, let the
  receive channel take the FIFO and count the bytes before the restart, so a
  byte pushed before the stop reaches the capture and none reaches the next
  transaction. `test/host/test_hitec_pio_answer.c` (3 cases) holds the
  receiver back 1 state machine cycle after the answer's 10th bit time, not
  after the 16 bit times of the answer word.
- KST EXPERT MODE, a row of SERVO > SETTINGS > DUT, OFF by default and kept
  across restarts: ON after a 2s hold, OFF with a tap. With it OFF the KST
  and Chaservo programmer hides DEAD BAND, BOOST and STRETCH on TUNE,
  RELEASE PAIRING in MORE and the LOCKED tab; TUNE closes up and the tab
  strip holds 4 tabs. A file load and a RESTORE still write the whole
  image: the write page, CHECK THIS FILE and the restore's page name each
  hidden value that changes, first and in the warning colour.
- SETUP > PANEL > Hardware stop, OFF by default, for a bench with a stop
  button in the heartbeat line. ON, the band shows the heartbeat bit as a red
  HWSTOP chip in place of FAULT 10, with a help box that names the pressed
  button or a broken cable and how to clear it. While the chip stands the
  panel reads STATUS at every 50ms poll, not every 500ms, so the chip goes
  80 to about 180ms after the line closes, with no ARM. What the bench does
  on the bit is unchanged; OFF, the band and the reads are as before.
- The C6 radio's update. CI and the release build esp_hosted 2.13.0's
  co-processor firmware for the board's ESP32-C6 from the component the
  panel pins (`.github/workflows/c6.yml`, `tools/c6_image.py`,
  `firmware/c6/dependencies.lock`); the release publishes
  `rcbench-c6-2.13.0.bin` (1,283,616 bytes) and
  `rcbench-c6-merged-2.13.0.bin` with SHA256SUMS lines, and the panel image
  carries the first (`RCBENCH_C6_BIN`, 1,284,272 bytes of flash). SETUP >
  UPDATES gets a C6 RADIO row: the C6's version or `not reported`, the
  carried one, and a 2s hold that sends the image over SDIO at SAFE only,
  with a limit on each step, the old firmware kept on every failure, and a
  restart of the panel after a success. ARM is refused while it runs.
  docs/Building.md gives the recovery over header H4.
- SUPPLY and SERVO have screen guides. "?" in the band opens them, as on
  the menu. SERVO has a page or two for each task, LIVE, TEST, PROGRAM,
  RUDDER with and without AUTO's box and SETTINGS' OUTPUT, SWEEP and DUT,
  then two pages for the output card: 12 pages, 47 items. SUPPLY has a
  page for LIVE, LIMITS and PD MINI and a second for LIMITS' trips, then
  two for the readings and the CONTROL card: 6 pages, 25 items. While
  ARMED only the output card's and the rail's pages show. A page whose dock
  would cover OUTPUT OFF is left out while the supply's output is on, and
  SERVO offers no page while a test, a limit run or AUTO runs, so STOP TEST
  and STOP RUN stay in view. A guide item can put its badge in the
  control's top-right corner (`UI_HELP_AT_RIGHT`).

### Changed

- ESC profiles carry an optional `family_de`, the family text in German. The
  ESC STICK crumb, model rows and manual-step pop-ups show it in German and
  show `family` in English and where a profile has none. 36 of the 72
  profiles of record give one, for example `Zählmenü mit 8 Punkten` for
  `8-item count menu`; a family of names and terms only (`brushed`,
  `sensorless`, `ESC`) has none. `tools/gen_esc_profiles.py` and the card
  reader accept 1 to 120 bytes of UTF-8, and `family_de` is held to the
  unit rule of `tools/check_units.py`.
- The link protocol is 4.37. The panel numbers its requests to a 4.37
  IOmcu and sends a request once more when its answer has not come within
  50ms. The IOmcu answers the repeat from its copy of the first answer and
  does not act on it again. A lost answer costs about 50ms, latches no
  `FAULT 01` and keeps the link up. In 0.23.8 it cost the 1000ms timeout,
  the IOmcu latched `FAULT 01` after 200ms of silence, and the link went
  down. ACTIVATE, the update transfer and a request whose wait saw a STOP
  are not repeated. A second loss of the same request ends at the 1000ms
  timeout. The console report and the card's log line count the recovered
  answers as `retried`. An IOmcu older than 4.37 gets unnumbered requests
  and no repeat.
- The bus-fault screen follows the link while it shows. Its counters move
  instead of freezing at the moment it opened. Once the IOmcu has answered
  every poll for 1000ms, the bar reads `LINK BACK` and the hold reads
  `HOLD 2s TO RECONNECT`: it opens the menu on the live bench, SAFE. One poll
  without an answer withdraws it, and the hold is the acknowledgement into
  simulation again. The start-up test's screen offers RECONNECT on the same
  condition. RECONNECT clears no STOP and no fault code; FAULT 01 clears at
  the next ARM. On the station, an IOmcu back from a 12 to 16s BOOTSEL stay
  left the screen showing a frozen snapshot until a panel restart.
- The bus-fault screen's holds show their hint on a release before 2s:
  `Hold 2s to acknowledge.` or `Hold 2s to reconnect.`, amber in place of
  the bar for 4s. The screen has no band to show it on.
- The IMU's angles show two decimals: the IMU screen's X, Y and Z, RUDDER's
  DEFLECTION and MAX with ANGLE SOURCE IMU, SERVO's MEASURED and AUTO's
  `surface binds at x°`. The servo runs' reading carries the IMU's degrees
  beside its AS5600 counts (`servo_test_enc_t` `exact` and `deg`), so
  RUDDER, AUTO, the LIMIT RUN and MEASURED no longer read it in 0.088°
  steps. RUDDER draws a reading of 100.00° or more in the 20 x 36 face.
  The AS5600's readings stay in tenths.
- The Bluetooth IMU reads the WitMotion BWT901CL over Bluetooth LE through
  the board's ESP32-C6, in place of an HC-05 on UART1. The first IMU ON
  starts Bluetooth LE. SCAN FOR SENSORS scans for 10s and lists the
  devices that advertise 0x18F0 or the ISSC UART service, with name,
  address and RSSI, and counts the others as hidden; a tap binds a sensor
  without pairing, and the panel connects to it and again 1s after a drop.
  A connect asks interval 30 to 50ms, latency 0 and supervision timeout
  4s with a 30ms-in-60ms connect scan; a failed connect, HCI 0x3E among
  them, is retried after 7s. Each try logs its values, the last report's
  RSSI and NimBLE's connection record. The console build's `ble
  controller` sends the C6's controller init and enable requests again.
  SETUP keeps the address with its type under the new key `imu_ble`. An
  HC-05 binding is not carried over; scan and bind once. The first start
  erases the HC-05's key `imu_addr` from nvs. The IMU screen and SETUP >
  SENSORS > IMU show STARTING BLUETOOTH, NO BLUETOOTH ON C6, C6 FAILED:
  RESTART, CONNECTING and the errors of the link, of a refused command
  write and of the scan, and the C6's version in place of the HC-05's.
  A failed command write, IMU OFF with one in flight among them, drops the
  rest of its group; a calibration's exit, a RATE or an ALGORITHM in it
  goes again at the next connection. CONNECT TO ANY SENSOR is gone. The panel no longer builds
  `protocols/hc05`; IO4, IO5 and IO29 of header P3 are free. The `imu`
  task's stack is 4,096 bytes.
- The panel's link to the ESP32-C6 is the component `c6_link`, one mutex
  around its reset and start, for Wi-Fi and Bluetooth LE alike. Wi-Fi works
  as before. Its console lines carry the tag `c6`: `c6: C6: esp_hosted
  firmware ...`, `c6: C6: firmware version not reported ...` and `c6: C6
  link failed: C6 held in reset, Wi-Fi and Bluetooth are off until the
  panel restarts`.
- The IMU controller is three parts. `shared/ui/imu_sensor.c` holds the
  sensor's side without a radio: the reading, the outbox of WitMotion
  commands, the calibration, the RATE and ALGORITHM writes, the gaps and the
  handout to SERVO. `shared/ui/imu_ble.c` holds the Bluetooth LE link and
  converts its devices, errors and version into the view's types
  (`imu_dev_t`, `imu_err_t`). `shared/ui/imu_ctl.c` joins the two. The IMU screen, SETUP >
  SENSORS > IMU and the servo runs behave as before. `test_imu_sensor` tests
  the sensor's side alone.

### Fixed

- The KST programmer's lines, titles and button labels hold 233 bytes, two
  rows of 58 cells at 2 bytes a cell and the terminator, in place of 96 and
  of 40 and 64. The German refusal of a latched failsafe on the SERVO tab
  (103 bytes) showed cut at 95 bytes. A host test holds every text the
  overlay copies to its buffer, in both languages.
- The German HWSTOP box says what the 80 to 180ms count from:
  `HWSTOP verschwindet 80 bis 180ms, nachdem die Leitung schließt.`
- SETUP's screen guide names the IMU as the panel's, read over Bluetooth LE
  through the ESP32-C6. The SENSORS entry of the IMU said the IOmcu reads
  it, the SENSORS tile listed the IMU among what the IOmcu reads, and the
  IMU tile named an HC-05.
- ESC STICK's crumb shows a family whole, as its whole words and ` ..`,
  or not at all. The German crumb of XC-12-Lite read
  `(XController Lit..`.
- PROG 5V OFF on SERVO and SUPPLY takes a press under the alert band and
  a chip's help box while the ports' 5V reads ON, as OUTPUT OFF does. The
  screen guide leaves out every page whose dock would cover it.
- On the rbmod carrier with TARGET on a programming port, START of AUTO
  on RUDDER and START LIMIT RUN no longer stay grey after the lines are
  followed in their order. The port's pulse needs the PROG 5V and comes on
  only while SAFE. While SAFE with the PROG 5V box off both read
  `PROG 5V OFF: SWITCH IT ON IN THE PROG 5V BOX` before `ARM FIRST`. ARMED
  with PORT PWM on and the pulse still off, as after a PROG 5V switched on
  while ARMED, both read `PORT PWM ON, WAITING FOR SAFE: DISARM, THEN ARM`
  in place of `PORT PWM OFF. NO PULSES ON THIS PORT.`
- On the rbmod carrier, AUTO on RUDDER and the LIMIT RUN name the
  tester's target before the INA3221. With TARGET on the bench's outputs
  and no output bound as SERVO PWM no channel watches the target, since
  each channel watches a rail; both read
  `INA3221 NOT SET UP TO MEASURE SERVO SUPPLY CURRENT` there. AUTO now
  reads `AUTO PROGRAMS A SERVO ON THE PROG PORT` and the LIMIT RUN
  `NO SERVO PWM PIN`. On every board TARGET on the outputs comes before the
  meter: AUTO names the programming port, the LIMIT RUN `NO SERVO PWM PIN`
  or `PINS NOT READ`.
- The IOmcu's firmware update cannot erase or program flash below 0x2000,
  the boot ROM's boot slots 0 and 1 that hold the partition table. The
  flash calls of the update refused only ranges past the store before. No
  update wrote there; an erase of the table would leave the IOmcu in
  BOOTSEL until a USB load of the install UF2.
- SETUP's lists clip their rows inside the clip they are drawn with. With
  the screen guide open on a list, the rows drew under the dock.
- RESTORE of a Hitec session's backup asks the operator to confirm the
  unit where the bench cannot check it. A second servo of one model, put
  on the port without LEAVE or CONNECT, could get the first one's backup
  when its registers held the first one's last-read values. A D series
  servo has no serial register, and a classic one with a non-digit serial
  cell holds none. For both the RESTORE page says `The bench cannot check
  that this is the servo the backup came from. Hold only if it is.`, names
  the model with its ID 0x32 or `no serial` and the backup's age, and its
  2s hold confirms the unit. A classic servo with the backup's serial,
  cells 0x80 to 0x86, restores as before. The write's second read reads
  that serial again, 43 cells instead of 36, so a servo swapped after the
  last READ ALL ends the write before a step.
- A bidirectional DShot pin that sends no frames is driven low: from the
  bind to the first frame, and at SAFE, STOP, an error, a lost link and the
  failsafe edge until the next ARM. It rested high on its pull-up, the
  bootloader entry condition of family S (BLHeli_S), Bluejay and AM32 ESCs.
  On ARM the IOmcu releases the line to its high idle and sends the first
  frame 1000µs later, one frame period at 1kHz; the extended telemetry ask
  keeps its 10 frames. A pin held by the ESC signal wire session is not
  driven low. Plain DShot also sets its PIO latch to 0 before the pad is
  handed to the block, so a latch another program left at 1 shows no high
  between the bind and the first frame. What an ESC does after the low rest
  is not measured.

- SERVO's own repaints, the SET row, the rail's plot, ARM and RUDDER's
  readout among them, stay inside the screen guide's live half. They drew
  over the dock, on RUDDER's guide page with each new angle reading.
- SERVO > TEST, SERVO > PROGRAM and the SERVO settings pages no longer repaint
  the whole screen when the arm moves or the AS5600 angle changes in its
  tenths. None of these pages shows either value. The station measured 15.1
  to 23.8fps on SERVO > TEST during an automatic test, during a LIMIT RUN and
  while SAFE with a weak magnet, with DRAW peaks of 58ms. In the host frame
  model the TEST page with a moving arm and a new reading in every frame
  costs 0 cache-line fills, against 30,731 before. CI holds the new
  `servo-test` mode to 1,000.
- The ESC STICK crumb names the Dualsky XController profile's model
  `XController`. It read `XController (model not named in the programming
  sheet)` in both languages. The Hacker X-Pro (January 2006 edition)
  profile's model reads `X-Pro (BEC, Opto)`. It read `X-Pro series (BEC and
  Opto versions)` in both languages.
- STATUS.md's open item on screens that do not name the output they drive
  lists the one case left: a programming port held after SERVO is left.
  ARM names its roles, and the programmers name their port and pin.
- A refused ARM returns MOTOR & ESC and SERVO to SAFE at once. The screen
  no longer stays on ARMING with TARGET, Idle pulse, Full pulse and ARM
  locked until STOP or leaving the screen. Every refusal counts: a
  programmer on the port, a servo release or rate not taken, the pulse
  endpoints owed, the arm's deadline, the line never trusted, a STOP that
  stands, and a NACK (negative acknowledgement) of CLEAR or of the arming
  frame from the IOmcu. The band's alert still says why. Each ARM carries a
  32-bit stamp, and a refusal reaches only the ask still waiting under its
  stamp: one that arrives after a DISARM, after a STOP, behind a newer ARM or
  for an ARM asked on the other screen changes nothing. A refusal moves no
  STOP latch and arms nothing.
- The IMU screen no longer repaints whole for every angle frame or for every
  frame of the 2s hold on HOLD 2s: CALIBRATE ACCELEROMETER. A reading
  repaints the card lines that read differently, and the hold its button and
  the age on the RATE line. In the host frame model an angle frame in every
  frame costs 101 cache-line fills, against 31,247 before, and the hold 690,
  against 31,243. CI holds the new `imu` and `imu-hold` modes to 1,000.
- The KST and Hitec sessions on SERVO > PROGRAM no longer repaint for a PD
  mini reading their state line does not show: with the port in PWM the
  line shows the set point, and in programming the reading in 10mV and 1mA.
  In the host frame model a reading 3mV and 1mA off the one before in every
  frame costs 0 cache-line fills on either session, against 16,860 (KST) and
  16,246 (Hitec) before. CI holds the new `servo-kst` and `servo-hitec`
  modes to 1,000.
- WI-FI no longer repaints whole once a second while the idle time counts
  down. The page shows the idle time in whole minutes and repaints when the
  minute changes. In the host frame model an idle second in every frame costs 0
  cache-line fills, against 20,331 before. CI holds the new `wifi-idle`
  mode to 1,000.
- SUPPLY no longer repaints the PLOT and TABLE tabs and its heading row for
  every sample. They repaint when the supply starts or stops answering. In
  the host frame model a sample in every frame costs 8,138 cache-line fills,
  against 9,692 before.

## 0.23.8 - 2026-11-05

0.23.8 is a testing release. Its minor number, 23, is odd. GitHub
publishes it as a pre-release and does not mark it as latest. It runs on the
ESP32-P4 panel, as 0.23.7 does; an ESP32-S3 panel stays on the 0.22 line and
is not offered it. The link protocol is 4.36, as in 0.23.7. The assets are
`rcbench-panel-p4-v0.23.8.zip`, `rcbench-panel-p4-v0.23.8.bin`,
`rcbench-iomcu-v0.23.8.zip`, `rcbench-iomcu-rbmod-v0.23.8.zip` and
`SHA256SUMS`.

A bench on 0.23.7 gets 0.23.8 over Wi-Fi: SETUP > UPDATES, RELEASES: TESTING,
CHECK FOR UPDATES, then hold the install button for 2s. With RELEASES: STABLE the
check reads `releases/latest`, which names 0.22.1, and offers nothing. At
link-up the panel offers to update the IOmcu over CAN (Controller Area Network)
when the IOmcu runs a different build. To set up a new bench, load both boards over USB
(Universal Serial Bus) as [First run, §1](docs/FirstRun.md#1-flash-both-boards)
describes.

The entries below cover the 3 pull requests merged since v0.23.7: #730, #731
and #733.

### Changed

- The interface's texts are revised in English and German: 797 of the 3,191
  entries in `shared/text/include/ui_text.def` change, 385 in English and
  769 in German. The revision covers screen labels, help lines, alerts,
  programming instructions, the servo reports, settings and the Wi-Fi page.
  German instructions use the du-imperative, and an angle the reports print
  reads `°` instead of `deg`. IDs, widths, format conversions, NULL
  fallbacks and the CSV columns stay as they are. The manual, the web help,
  the tests and 394 screenshots (132 in English, 262 in German) quote the
  new texts.
- The documentation and the web help are revised in English and German:
  59 pages under `docs/` (30 in English, 29 in German), 56 files under
  `help/` (27 page pairs, the example page and the format guide), and 42
  further Markdown files: the READMEs,
  STATUS, CONTRIBUTING, SECURITY, both changelogs, and the hardware,
  protocol, configurator and testbench pages. The configurator's 482
  catalogue texts, its interface and PDF export texts, the texts of the 72
  ESC profiles (`shared/esc/profiles/`, regenerated into
  `esc_profiles_gen.c`), the help strings of 13 tools, the comments in
  `can_twai.c`, `panel_poll.c`, `link_pages.h` and `motor_program_page.c`
  and the panel's CAN error-counter log line follow the same revision. The
  German screenshots `motor-stick-hand-info`, `-warning`, `-prompt` and
  `-end` show the new profile texts. Commands, IDs, version facts,
  measured values and the catalogue's source anchors stay as they are.
- The configurator's first-load budget in `configurator/tools/size.ts` is
  260kB, up from 250kB: the revised texts take the first load to 250.9kB.

### Fixed

- LEAVE PROGRAMMING after a write with a switchable servo supply reads
  `LEAVE switches the supply off for 1s, then on. The port then returns to
  servo PWM.` (German `VERLASSEN schaltet die Versorgung 1s aus und wieder
  ein. Danach wechselt der Port zu Servo-PWM.`). The line named the PD mini
  on the carrier too, where the port's fixed 5V is the supply switched.
- SERVO LIVE: the readings along the card's foot take columns of 192, 216
  and 188px. MEASURED at its widest, `-180.0` in the 32 x 44 numerals
  (192px), ends at least 24px before CURRENT's first numeral, so `+174.0`
  and `0.00` no longer read as `+174.00.00`.
- The German HOME guide's SETUP line names the screens by their titles
  (`PANEL, SENSORS, OUTPUTS, SD CARD, WI-FI und UPDATES`), and SENSORS and
  SD CARD are on the list of titles that stay English (`docs/Language.md`).
- KST PULSE tab: the note names the SERVO tab's button, `Write these values
  with WRITE VALUES on the SERVO tab.` (German `... mit WERTE SCHREIBEN im
  Reiter SERVO.`), in place of a CHANGES control that does not exist.
- OUTPUTS: LAST WRITE before any write reads `NONE YET` (German `NOCH
  KEINER`) in place of `NOT WRITTEN`. The overview entry OFF reads AUS in
  German in the protocol lists, on their faces and in the LAYOUT rows.
- The HOME guide's fourth page title reads `MENU: TAKING A SCREENSHOT`
  (German `MENÜ: SCREENSHOT AUFNEHMEN`), upper case as pages 1 to 3.
- ESC STICK > Great Planes: the C-25, C-35 and C-55 rows show their family,
  `C Series brushed`, beside the MANUAL tag and the reason `menu entry after
  power-on` (German `Menü erst nach Einschalten`); the row showed `C..`.
  The MANUAL tag is 4px narrower.
- SERVO TEST's summary gives every step its unit and a comma between the
  parts: `4.8V, 6.0V, BROWN-OUT, 60s EACH` (German `..., JE 60s`).
- SERVO OPTIONS > OUTPUT: the active-rate note names the port's number,
  `Active: PROG PORT 1 GPIO 13 runs at 50Hz.`, and `Active: 50Hz on PROG
  PORT 1. No pin is assigned to it.`
- FILES text viewer: a line wraps at a space; a word that does not fit the
  rest of the row with its space starts the next row, so a number keeps its
  unit (`600ms`). A word longer than the row breaks at the row's end. The
  editor's cursor, taps and the scroll follow the same rows.
- Servo test report: the ENCODER table's values start at the columns of
  their headings in English and German; the counts were right-aligned
  under left-aligned German headings.
- MOTOR & ESC LIVE: EFF reads WIRK. in German. rpm and rpm/V are units and
  stay; `docs/Language.md` lists them.
- The alert `STOP pressed: hold STOP 2s to reset.` leaves the band in the
  frame after the STOP's reset completes instead of after its 30s; every
  other alert keeps its timing.
- LOGS: the list's tab counts the files of every list with a file in it,
  `FILES 1 TO 7 OF 7` (German `DATEIEN 1 BIS 7 VON 7`); an empty folder
  reads `FILES`.

## 0.23.7 - 2026-11-04

0.23.7 is a testing release. Its minor number, 23, is odd. GitHub
publishes it as a pre-release and does not mark it as latest. It runs on the
ESP32-P4 panel, as 0.23.6 does; an ESP32-S3 panel stays on the 0.22 line and
is not offered it. The link protocol is 4.36, as in 0.23.6. The assets are
`rcbench-panel-p4-v0.23.7.zip`, `rcbench-panel-p4-v0.23.7.bin`,
`rcbench-iomcu-v0.23.7.zip`, `rcbench-iomcu-rbmod-v0.23.7.zip` and
`SHA256SUMS`.

A bench on 0.23.6 gets 0.23.7 over Wi-Fi: SETUP > UPDATES, RELEASES: TESTING,
CHECK FOR UPDATES, then hold the install button for 2s. With RELEASES: STABLE the
check reads `releases/latest`, which names 0.22.1, and offers nothing. At
link-up the panel offers to update the IOmcu over CAN (Controller Area Network)
when the IOmcu runs a different build. To set up a new bench, load both boards over USB
(Universal Serial Bus) as [First run, §1](docs/FirstRun.md#1-flash-both-boards)
describes.

The entries below cover the 16 pull requests merged since v0.23.6: #713 to
#727 and #729.

### Added

- RUDDER on SERVO shows a live side view of the control surface: a grey
  fixed surface, its hinge and a cyan flap. Positive deflection moves the
  trailing edge up. The 62px flap occupies a 190 x 152px area to the right
  of the state lines and shows the measured angle from -90 to +90°.
  Beyond this range, the drawing stops at ±90° while the numeric reading
  continues. Ticks mark 0, ±30, ±60 and ±90°. Dashed lines mark each side's
  MAX; amber dashed lines in AUTO mark the two targets. Without a reading,
  the flap is dimmed on the neutral line. The state lines, AUTO's START
  button and its text occupy x 18 to 418; AUTO's text wraps at spaces.
- The AUTOMATIC TEST's brown-out sequence has a separate settings page.
  Open it with BROWN-OUT in the automatic test settings; the row shows
  `ON 3.0/0.2V` or `OFF`. LOWEST VOLTAGE sets the final voltage from 2.0 to
  4.8V. STEP sets each reduction from 0.1 to 1.0V. Both settings persist
  across restarts. Their defaults, 3.0V and 0.2V, reproduce the sequence
  in 0.23.6. The sequence starts at 5.0V or the voltage cap, whichever is
  lower. A final step smaller than STEP reaches LOWEST VOLTAGE exactly.
  If LOWEST VOLTAGE is at or above the starting voltage, only that starting
  voltage is tested. The sequence requests up to 31 voltages. The report's
  `Brown-out:` line records the selected step.
- `protocols/witmotion` decodes WitMotion serial frames (0x55, type,
  4 x int16, sum) into m/s², °/s, ° and µT. It encodes the 5-byte commands
  unlock, SAVE, RATE, RSW, CALSW and AXIS6. The module has host tests and
  no pin driver.
- ANGLE SOURCE under SETUP > SENSORS > IMU (inertial measurement unit)
  selects AS5600 or IMU, with AXIS and SIGN for the IMU. The servo test,
  LIMIT RUN and SERVO run log use the selected source. The IMU angle is
  represented in AS5600 counts (0.088°). The test CSV adds `angle source`
  as its final column, and both reports name the source in
  `Angle source:`. A run with the IMU that ends on an IMU gap names it:
  `IMU not answering` (German `IMU antwortet nicht`) or
  `IMU dropped out twice in 10s` (German `IMU 2x in 10s ausgefallen`).
- The Hitec programmer accepts run-controlled writes through
  `hitec_panel_run_*`. It writes both end points in one session, using
  save and reboot for D series and the checksum balance for classic
  servos. It saves a backup before the first write and offers RESTORE
  afterward. Travel values are counts from NEUTRAL 0xC2 for D series, or
  raw cells 0x13 and 0x14 interpreted by DIRECTION for classic servos.
  The run's 2s start hold confirms the end-point rule for that run's edits
  only. The run interface performs no writes outside a run.
- RUDDER is one of the five tasks in SERVO's strip. While ARMED, it drives
  the servo to 1000us, CENTRE or 2000us, or lets the rotary knob set its
  position. It shows control-surface deflection from AS5600 or IMU in
  0.1°. With LENGTH set, it also shows trailing-edge travel, L x sin, in
  0.1mm. LENGTH is the hinge-to-trailing-edge distance: 10 to 500mm, kept
  across restarts; 0 means unset. ZERO records neutral. MAX retains the
  largest deflection on each side until ZERO or RESET MAX. A state line
  names the angle source and explains a missing reading. The screen guide
  identifies the output card's TARGET row and ARM, shared by all tasks.
  SERVO's tabs are 120px wide; the German strip uses the 8 x 16 face.
- `protocols/hc05` implements HC-05 AT setup as an SPP (serial port
  profile) master from supplied bytes and a clock. It supports PROBE
  (115200, 38400, 9600 baud), SCAN (INQ for 11.5s, then names), BIND
  (PAIR for 20s, BIND, CMODE 0, UART 115200) and CONNECT TO ANY (CMODE 1).
  It handles firmware 3.0's quoted PIN and ERROR:(1F) response to INQ.
  Host tests use scripted replies from both firmware versions; there is
  no pin driver.
- A WitMotion BWT901CL connects through an HC-05 on panel UART1
  (`PANEL_IMU_*` in board_pins.h). The HC-05's RXD is on IO4, its TXD on
  IO5 and its KEY on IO29 of header P3. Its 5V and GND come from pins 1
  and 2 of H9, the RS485 header. SETUP > SENSORS > IMU provides ON/OFF,
  AXIS, SIGN, RATE (10 to 200Hz) and ALGORITHM (6-AXIS or 9-AXIS). The
  IMU tile under SETUP scans for 11.5s, binds, calibrates the accelerometer
  after a 2s hold and 3s without movement, and shows battery level, rate
  and live angles. The bench configures the HC-05 through AT commands at
  115200, 38400 or 9600 baud. With ANGLE SOURCE set to IMU, servo runs and
  RUDDER use the IMU angle. The left SENSORS list has 9 entries, each 48px
  high at a 48px pitch.
- AUTO on RUDDER programs KST or Chaservo end points so that 1000us and
  2000us reach each side's requested deflection multiplied by 1 + MARGIN,
  within TOLERANCE. Deflection ranges from 0.5 to 90.0° (default 20.0°),
  MARGIN from 0 to 50% (default 10%), and TOLERANCE from 0.1 to 5.0°
  (default 0.5°). Each side permits at most 8 writes, each in a separate
  programmer session. The limit run's current guard remains active; a
  stall before reaching the goal ends the run with SURFACE BINDS AT.
  RUDDER's ZERO row contains ZERO, RESET MAX and AUTO, each 160px wide.
  AUTO's box replaces LENGTH, the drive buttons and the state lines;
  MANUAL restores them. The run writes RUDDRnnn.TXT and RUDDRnnn.CSV.
  RESET MAX is labelled MAX LÖSCHEN in German.
- LIMIT RUN and AUTO support Hitec servos. The SERVO row in LIMIT RUN
  settings selects KST/CHASERVO or HITEC and follows the programmer last
  opened under PROGRAM. A D series run writes LEFT END (0xB2) and RIGHT
  END (0xB0) as counts from NEUTRAL (0xC2), then saves and reboots. A
  classic run writes cells 0x13/0x14. SERVO PULSES remains KST-only. The
  Hitec search uses a pulse model with NEUTRAL at 1500.0us and full travel
  at 850.0 and 2150.0us for D series, or 900.0 and 2100.0us for classic
  servos. PULSE MIN and MAX must include that range. To restore a Hitec
  servo, load its HITECnnn backup from FILES.
- LIMIT RUN treats an unanswered write handed to the programmer before
  the run ends as potentially written. It offers RESTORE, and the report
  names the backup saved by that write's session.

### Changed

- STOP acts as an emergency stop button. One touch from any screen puts
  the bench in SAFE, switches off all outputs, the PD mini output and the
  programming ports' 5V, withholds the heartbeat and latches the stop.
  While latched, STOP remains red in a yellow frame and shows `STOPPED`
  above `HOLD 2s TO RESET` (German `GESTOPPT`, `2s HALTEN ZUM LÖSEN`). The
  arm chip shows STOP. ARM, OUTPUT ON, PROG 5V ON, CONNECT and starting a
  test or run are refused with `STOP pressed: hold STOP 2s to reset.`
  ARM does not reset the latch.

  Hold STOP for 2s with uninterrupted contact to request a reset. A
  release, sliding off STOP, a second contact on the band, lost touch
  events, a screen change or 100ms without a touch-controller reply
  cancels the hold. One state machine performs the reset. It reads the
  IOmcu's STATUS, SUPPLY and PROG_SUPPLY pages every 50ms. Once they
  report SAFE and all outputs off, and at least 500ms has elapsed since
  STOP, it resumes the heartbeat and writes CLEAR once. STOP from any
  state returns it to LATCHED. The bench stays SAFE. If the required
  report does not arrive within 2000ms, the stop remains latched and the
  alert band explains why. A panel restart starts unlatched. Host tests
  cover `test_stop_latch`, `test_stop_hold` and two wire-level cases in
  `test_safety_gate`.
- The band suppresses FAULT 10 (HEARTBEAT) while STOP is latched and for
  1000ms after reset, because the panel deliberately withholds the
  heartbeat then. The hardware emergency stop on the heartbeat line and
  an open heartbeat wire still produce FAULT 10.
- An AS5600 output encoder enabled at the start of an AUTOMATIC TEST or
  LIMIT RUN produces a measurement gap if it stops answering. A gap may
  last up to 300ms (`SERVO_GAP_MAX_MS`) and must start at least 10s
  (`SERVO_GAP_EVERY_MS`) after the previous gap began. The run continues
  through an allowed gap without evaluating angles. The report records
  the count and longest gap under `AS5600 gaps:` (German
  `AS5600-Lücken:`). The automatic test CSV records each gap's duration
  in `angle gap (ms)`.

  A longer gap ends the run with `AS5600 not answering`. A second gap
  starting too soon ends it with `AS5600 dropped out twice in 10s`. Both
  errors switch the output off and return the bench to SAFE. Previously,
  disconnecting the encoder permanently did not end the run. This
  allowance applies to angle measurements, which high-current motor and
  ESC runs can interrupt on the sensor bus. Losing INA3221 windows still
  ends a run immediately because they supply STALL AT and the limit run's
  current checks.

### Fixed

- The AUTOMATIC TEST card under SERVO > TEST shows why the last run was
  aborted, in the warning colour: `LAST: ABORTED - link lost` (German
  `ZULETZT: ABGEBROCHEN - Link verloren`). Previously, the card
  showed only `ABORTED` and the filenames; the reason appeared only in
  LIVE's result box and the report. A run ending while TEST was visible
  therefore left no on-screen reason, and the band's last alert could
  be mistaken for it.
- `AS5600 is not responding at 0x36.` clears from the band after the first
  successful encoder read. Previously, a transient missed read while
  reconnecting the AS5600 could leave the alert visible for 30s after
  readings resumed.
- The rotary knob on LIVE sends no pulse while a LIMIT RUN drives the
  horn, and until the run's session ends with LEAVE. Previously, a turn
  moved the horn during the run.

## 0.23.6 - 2026-11-03

0.23.6 is a testing release. Its minor number, 23, is odd. GitHub
publishes it as a pre-release and does not mark it as latest. It runs on the
ESP32-P4 panel, as 0.23.5 does; an ESP32-S3 panel stays on the 0.22 line and
is not offered it. The link protocol is 4.36, as in 0.23.5. The assets are
`rcbench-panel-p4-v0.23.6.zip`, `rcbench-panel-p4-v0.23.6.bin`,
`rcbench-iomcu-v0.23.6.zip`, `rcbench-iomcu-rbmod-v0.23.6.zip` and
`SHA256SUMS`.

A bench on 0.23.5 gets 0.23.6 over Wi-Fi: SETUP > UPDATES, RELEASES: TESTING,
CHECK FOR UPDATES, then hold the install button for 2s. With RELEASES: STABLE the
check reads `releases/latest`, which names 0.22.1, and offers nothing. At
link-up the panel offers to update the IOmcu over CAN (Controller Area Network)
when the IOmcu runs a different build. To set up a new bench, load both boards over USB
(Universal Serial Bus) as [First run, §1](docs/FirstRun.md#1-flash-both-boards)
describes.

The entries below cover the 4 pull requests merged since v0.23.5: #632 and
#709 to #711.

### Added

- rbmod carrier: PROG 5V lost is an error. While the panel's PROG 5V ON stands (the PROG_SUPPLY page reads it on or acknowledged it, no programming port holds it, the heartbeat runs), two new INA3221 windows in a row under 3000mV on the channel watching PROG 5V, both read 500ms or more after the ON, put the bench SAFE with every output off and the PROG_SUPPLY OFF written. The band reads `PROG 5V lost: INA3221 0x40 CH3 read 0.12V while ON. All outputs off.`, the console one line with both windows and the time since the ON. One error an ON. M7's controller latches off above about 6.0V for 20us or below 3.25V for 200us and restarts only on an EN toggle, which the next PROG 5V ON gives; the known cause is a braking servo feeding energy back into PROG 5V. Rev 1 rework item 3, a 5.6V 1W zener from VCC_PROGPORT_DCDC to GND, absorbs the feedback; the firmware does not rely on it. No watch without a channel watching PROG 5V or while a programmer session holds the 5V ([Carrier, PROG 5V lost](docs/Carrier.md#prog-5v-missing-or-lost)). `sense_win_link_last()` also hands out the window's number.

### Changed

- The IOmcu's sensor bus runs on `protocols/i2c_txq`: core 1 hands each
  transaction to the queue as a hard one, due now, and waits for its end
  with interrupts on (`shared/sense/sense_txq.c`,
  `firmware/iomcu/src/sense_i2c.c`). The schedule, bus policy, 400kHz clock, 1000us limit, 10us settle,
  50us pull-up probe before a start and 9-clock bus clear are unchanged.
  The changes are:
  - No transaction runs with core 1's interrupts off; the FIFO load is at
    most 13 register writes with them off. The flash lock-out may land
    during a transaction, which ends on the wire while core 1 is parked.
  - A read is timestamped when the block's interrupt or core 1's poll
    reports its completion. If reported more than 100us late, its timestamp
    is its start time plus its bus time.
  - A pointer read is one transaction loaded into the FIFO whole, not two
    pico-sdk calls. The sequence on the wire stays: START, address,
    pointer, repeated START, address, bytes, STOP. The gaps between bytes
    are not measured.
  - The block is reset after a timeout and by the bus clear, not after a
    NACK or a lost arbitration.
  - A NACK is identified from the block's abort source, rather than the
    subsequent line levels; a line held after a NACK is reported by the next transaction's
    line check. A lost arbitration with a line still low 10us after the
    end is SENSE_BUS_LOW without the pad pull-up probe.
  - The bus clear runs with interrupts on, 24 half-clock steps of 5us,
    115us from the first to the last without SCL held.
  - Core 1 polls the queue once a tick; a wait for a transaction asks for
    an abort after 5000us and gives up after 10000us when the driver never
    reports one.
  - The open is refused when the I2C block or its interrupt is taken.
  `protocols/i2c_txq` does not start a soft transaction while its bus
  time plus 20us (`I2C_TXQ_GUARD_US`) would run past a queued hard one's
  release, checked at the pick and again after the line settle. Host-tested in `test_sense_txq`, `test_sense_txq_svc` (the service on
  the queue against the direct wire: every snapshot equal over 4000 ticks
  with faults) and `test_sense_i2c`.

### Fixed

- On the rbmod carrier's programming port with the PROG 5V box OFF, the
  LIMIT RUN card names the box (`PROG 5V OFF: SWITCH IT ON IN THE PROG 5V
  BOX`) when SEARCH+PROG or SERVO PULSES is chosen, not a missing PD mini.

## 0.23.5 - 2026-11-03

0.23.5 is a testing release. Its minor number, 23, is odd. GitHub
publishes it as a pre-release and does not mark it as latest. It runs on the
ESP32-P4 panel, as 0.23.4 does; an ESP32-S3 panel stays on the 0.22 line and
is not offered it. The link protocol is 4.36 (4.33 in 0.23.4). The assets are
`rcbench-panel-p4-v0.23.5.zip`, `rcbench-panel-p4-v0.23.5.bin`,
`rcbench-iomcu-v0.23.5.zip`, `rcbench-iomcu-rbmod-v0.23.5.zip` and
`SHA256SUMS`.

A bench on 0.23.4 gets 0.23.5 over Wi-Fi: SETUP > UPDATES, RELEASES: TESTING,
CHECK FOR UPDATES, then hold the install button for 2s. With RELEASES: STABLE the
check reads `releases/latest`, which names 0.22.1, and offers nothing. At
link-up the panel offers to update the IOmcu over CAN (Controller Area Network)
when the IOmcu runs a different build. To set up a new bench, load both boards over USB
(Universal Serial Bus) as [First run, §1](docs/FirstRun.md#1-flash-both-boards)
describes.

The entries below cover the 23 pull requests merged since v0.23.4: #684 and
#686 to #707.

### Added

- rbmod carrier: the programming port is chosen on the panel and kept over a restart. A tap on the KST or Hitec programmer's PORT row before CONNECT opens PROGP01 to PROGP04 with their GPIO, and the carrier's PROG PORT entries on OUTPUTS offer SERVO TESTER and PORT PWM. The choice is SERVO TESTER (`srv_target`), so the servo tester, the KST limit search and LEFT/RIGHT drive the chosen port. It is locked under the SERVO TARGET rules, with the reason under the rows. PROGP04 is refused by name while PWM04, on PWM slice 0, carries a PWM output. The pulse goes out only while PROG 5V reads ON; PORT PWM ON, a servo test and a limit run say `PROG 5V OFF: SWITCH IT ON IN THE PROG 5V BOX` otherwise, and a servo test on the port says `PROG PORTS RUN AT 5V FIXED: NO STEPS`. A chosen port that does not read SERVO PWM yet takes no tester command, so nothing goes to the servo outputs in its place. For the limit run the PROG 5V box stands for the PD mini: SEARCH+PROG and SERVO PULSES are offered with the box ON, the servo rails' PD mini is neither asked nor watched, and an aborted run switches PROG 5V off.
- Link 4.36: the rbmod carrier's programming ports take FUNC SERVO PWM besides NONE; DShot stays refused, and every start begins on NONE. An OUTPUTS write or BIND commit that puts a PWM slot on a SERVO PWM port's slice sets that port back to NONE, its pulse off and TARGET 0 where it names it, so PWM04 takes a PWM protocol beside a chosen PROGP04; a port a KST or HITEC session holds refuses such a write. A PWM slot bound on a port's slice lets the port go first, so the binding of PWM01 to PWM04 keeps its rate.
- ESC signal wire: POWER keeps SWITCHED or BY HAND over a panel restart, in the panel's settings (`escw_by_hand`); with nothing stored it is SWITCHED.
- ESC signal wire: a backup's name carries the firmware, `ESCW001-AM32.TXT`, `ESCW002-BLHELI_S.TXT`, `ESCW003-BLUEJAY.TXT`, `ESCW004-ESCAPE32.TXT`, for a backup before a write and one saved by hand. One sequence of numbers is shared across the folder; `ESCWnnn.TXT` and other names list and load as they did.
- ESC signal wire: DELETE A FILE in the session's FILES list deletes a file on a red 2s hold, and the list reads the card again. A backup the session saved is not deleted inside the session.
- Debug builds: the IOmcu's bench console over CAN. A panel built with `RCBENCH_PANEL_CONSOLE` relays its serial ports to an IOmcu built with `IOMCU_CONSOLE`, through the CONSOLE page (0xE0), at most one exchange a control pass: 6,000 bytes/s of output at a 5ms pass, calculated. Every console command runs on the IOmcu, `ewline` included. Both options are off in every released image, and CI reads the images for it. Such a panel carries the console image, and UPDATES offers it over CAN. The console build holds the IOmcu's lines from its start, the reset cause first, for whoever comes. The relay's own lines land between the IOmcu's lines, never inside one; a gap of 1500ms or more in the control passes, as during an IOmcu update, says `console: no pass from t_ms=<a> to t_ms=<b>`.
- WI-FI: HOTSPOT PASSWORD and WEB CODE, each RANDOM (the default) or a value of 8 to 63 printable ASCII characters typed on the panel, kept in NVS (non-volatile storage) under `ap_pass` and `web_code`, in plain form. BACK TO RANDOM takes one tap. A change takes effect at the next start of the radio. FORGET HOME NETWORK keeps both. A kept code stays valid until changed; 16 wrong codes still switch the radio off. The page's code entry takes 63 characters, its body limit is 200 bytes, and the cookie carries the code percent-encoded. The panel takes no screenshot while it shows a kept value. `tools/check_wifi_secrets.py` fails CI on a log call that names a kept value.
- Panel: MOTOR & ESC > PROGRAM's row `AM32, Bluejay, BLHeli_S, ESCape32`, `SIGNAL WIRE` at its right, dimmed until the IOmcu reports `LINK_CAP_PROGRAM`: [ESC signal wire](docs/EscWire.md). CONNECT, identity, tabs of fields, a draft, WRITE with the warning that names each hazardous field, the backup and the record on the card, a file loaded, RESTORE FROM BACKUP on an erased AM32, LEAVE. Voltage and limit are SUPPLY's until typed.
- ESC signal wire, screen behaviour:
  - A hold's fill reaches the screen: MOTOR & ESC's session path reads the page set's hold revision and redraws the hold's button alone in each framebuffer, 251 cache-line fills a frame (`motor-wire-hold`).
  - The action row, BACK, value rows, NEXT, PREV, CANCEL and list entries show the pressed state from press to release, and a press redraws that button alone. A move redraws nothing.
  - A steady session page keeps its revision when the outputs are read again: targets are compared by field, excluding their padding byte. `motor-wire` draws 0 cache-line fills a frame, 19,271 with the padding moving.
  - PIN HELD shows `A stop or a fault ended this session` only for a stop or a fault; after a SUPPLY OFF with neither, the `SUPPLY_OFF` refusal's line is the only one.
  - After a stop or a fault PIN HELD offers PIN BACK only, with a line that names CONNECT after it. The SUPPLY page reports its latched OFF, and an ENTER under it is refused with `LINK_ESC_REF_SUPPLY_OFF` (17).
  - With the panel's STOP standing, STOPPED offers PIN BACK only, with `The bench's STOP stands: PIN BACK first.` A page's stop keeps CLEAR STOP.
  - ESCape32's 3 sound and light fields (`volume`, `beacon`, `led`) sit on the tab `INPUT, SOUND` with input and telemetry, 11 rows. Every tab of every firmware is selectable in the strip of 6.
  - A press on the place of a hidden button, or between two tabs, clears no line.
  - A line stays on its stage and the page its end leads to; the next press clears it. Arriving on CONNECT with the pin free clears all but `LEFT`, the link's state and an error that ended the flow.
  - A lost link closes an open keypad, choice list or hold page at any stage, and `ABORT ended it` gives way to the link's state.
  - VOLTAGE's and LIMIT's keypads end at SUPPLY's limits for this board and setting, and a connect above them is refused with the range message.
  - RELEASE, RESTORE and NO BACKUP each have their own hold hint, and RELEASE's page names the pin. The German `STOPPED` title reads `GESTOPPT`.
- SUPPLY: an ESC session's hold counts on every board. On the carrier SUPPLY refuses set points and ON under it (`SUP_HELD_REFUSED_ESC`); KST and Hitec sessions there do not lock it.
- Panel's editor: an ESC settings file changed there has `edited` as its last line that is not blank, behind any lines added to it, and no checksum line.
- Panel: its half of the `ESC_WIRE` and `ESC_DATA` pages (`esc_link`, `esc_prog`,
  `esc_prog_file`). A panel restart closes what the page holds at
  the first read, and again every 1000ms; a pin that does not come back is an error
  and an alert that names the slot or port. The STOP key is the page's STOP. `FAULT`
  and `NOT_BACK` count as errors, so all outputs go off. A held pin counts for ARM,
  the motor's TARGET row, ESC STICK and the limit run.
  10 failed reads of the page over a hold are an error and a STOP. A STOP is sent
  until a read answered since the ask shows a free page, and one pressed with the link
  down goes when it is back. A hold that ends with this end's wiring not written gets
  the OFF of any start, then the wiring.
- Link 4.34: the pages `ESC_WIRE` (0x3A) and `ESC_DATA` (0x3B) read and write an
  ESC's settings over its signal wire, on the pin of a throttle slot or a DShot
  programming port, and the IOmcu reports `LINK_CAP_PROGRAM`. The output gets back
  what it had. While a page holds a pin the bank does not arm, CONTROL refuses a
  non-zero ARM, SUPPLY and PROG_SUPPLY are held, and PROG, OUTPUTS, CHAN_CFG, BIND,
  TONE's set-up, SUPPLY's wiring, KST and HITEC refuse. A pin its output does not
  take back keeps the hold until a CLOSE succeeds or the IOmcu restarts. ARM and THROTTLE
  are 0 when the hold begins and at its end. SUPPLY's wiring in force is taken during the hold; a change answers BUSY. An error, TORN and LOST included, parks the line and switches the
  PD mini and PROG_SUPPLY off; a STOP or an ABORT does as well. RAM 7344B: 3856B for the
  page and 3488B for the line. A bidirectional
  DShot pin resting high on SAFE stays as it is, a current
  limitation ([The ESC settings pages](docs/LinkEsc.md#current-limitations)).
- Bench console: `esc` runs the page's operations.
- `protocols/escwire/`: the core for reading and writing ESC settings over the
  signal wire, for BLHeli_S layout 33, Bluejay layout 208 and AM32 settings
  revisions 3 and 4; older layouts are shown read-only. It holds protocol A at
  52us a bit, a guard every outgoing frame passes, identification, field maps
  and a non-blocking session with read-back. Written from a behavioural
  specification, without access to the firmware sources. A data announcement
  is followed by 520us before its data on every firmware: a gap of 104us loses
  the data on AM32, which ends a message only on more than 234us of idle line.
  A leave frame is followed by 500us of idle line before the line goes low.
- `protocols/escwire/ew_file.c`: an ESC's settings as a text file of at most
  5280B, with the page as read, whole, and a CRC-32 (32-bit cyclic redundancy
  check). A load takes editable fields only, into the same firmware and layout.
  A verified file of an AM32 restores an ESC whose 192B read 0xFF when its pin
  code, flash code, bootloader protocol and name are the ESC's. Files go to
  `BENCH/ESCW/CONF`, `ESCW001.TXT` to `ESCW999.TXT`.
  ESCape32's file holds its 46 keys as `key: value` lines and `music`, up to 255
  characters. A load takes the keys and never writes `music`.
- `protocols/escwire/`: ESCape32's text interface at 38400baud. It holds the
  lines `info`, `show`, `set` and `save`, their replies, the 46 numeric keys of
  revision 17 as data, and the session's branch: after 3 silent first contacts a
  2500ms hold with the line high, then `info`; `set` per changed key, `save` and
  a read-back. A clipped `set` ends with no `save`. Other revisions are shown
  read-only. A reply takes up to 1536B of a new buffer in the session.
- `protocols/escwire/rp2350/`: the pin driver of the signal wire, one PIO
  (programmable input/output) state machine of 25 words and 2 DMA (direct memory
  access) channels behind `ew_driver_t`. 16 cycles a bit, 52us and 38400baud,
  8N1, idle high; the pad is released 1 bit time after the last stop bit's edge
  and receives with its pull-up. An abort or a capture marked aborted or
  overflow leaves the pad an input with its pull-down. The IOmcu links it.
- Bench console: `ewline <gpio> tx|abort|rx`, in the `IOMCU_CONSOLE` build, runs
  the pin driver on a free pin for a logic analyser. Fixed bytes, SAFE only.
- Screenshot: a 1000ms hold on the empty part of the band, on any screen with
  the band, takes the frame at once, in any bench state. One picture is held in
  1,305,600B of PSRAM and its popup opens once the bench is idle. SAVE writes
  `screenshots/<name>.PNG`, an 8-bit RGB PNG of 1024 x 600px, on the card. The
  menu's guide has a fourth page for it. The IOmcu update's question and the
  release reminder take no hold, since they cannot say whether a box covers
  them. A save that the bench stopped by leaving idle shows `The bench was
  busy. Nothing saved. Tap SAVE again.` when the popup opens again; a failure
  answered while the popup is shut shows its own text the same way.

### Changed

- An ARM refused by a programmer's hold names its holder: the alert, the supply's line and ESC STICK's note say ESC programmer under an `ESC_WIRE` hold. An ARM dropped by a hold, and a hold of ARM ended by one, give the alert.
- `frame_cost.py --check-doc`: tolerance 3%, at least 500 fills. Rows under about 700 fills are not held by it.
- SUPPLY link: after a start the panel reads the page before it writes. A port's hold
  found there is adopted, and no OFF of the panel's goes over it; the operator's OFF and
  an error's cut stay. A wiring request answered `BUSY` is retried after the hold rather than
  treated as a refusal.

### Fixed

- Link: a read asks for at most 16 registers, 4 reply frames, which the panel's TWAI receive FIFO holds while its interrupt is held on core 0. A wider read (PROG 28, ESC_WIRE status 21, SUPPLY 18, the windows and pages of 28 and 32) is a read of 16 and a READ_HELD (op 6, protocol 4.35) of the rest, which the IOmcu reads in the same page call, so the two parts are one state of the page. An IOmcu older than 4.35 is read in one exchange. The bench console's window is 28 bytes.
- Link report: the panel's bus line and card row carry the TWAI driver's `rx overrun` and `rx missed`; the IOmcu's 3s CAN line carries `tx_drop`, reply frames given up at a full transmit buffer.
- OUTPUTS: the line under a port's rows names an ESC or Hitec session's hold. At SAFE with no test it does not read `LOCKED WHILE ARMED OR A TEST OR SWEEP RUNS`.
- OUTPUTS: a FUNCTION or pin ask settles after a panel or IOmcu start. The sweep's state is unknown from the link-up and a TARGET change or a position settles it; a port on a DShot function, or no port wanted by the SERVO screen, gives neither, so the ask settles it. The amber line names what holds an ask: SAFE, a servo test or sweep, the servo, Hitec or ESC programmer, or a read of the ports.
- Wi-Fi: the same wrong code in a browser's cookie counts once toward the 16 wrong codes, for a RANDOM and a kept code. A tab open from before a change of the code does not switch the radio off. The panel remembers the last 4 wrong cookie values as keyed hashes, emptied at every start of the radio. A different value and every `POST /code` count as before.
- `docs/BLHeli32.md` no longer says AM32 is fully supported.
- IOmcu: a non-zero ARM written while a programming port is out of PWM, on KST
  or Hitec, is refused with NOT_ARMED. The ARM and THROTTLE registers are 0 when
  the hold begins and whenever it ends, whether or not the pin is returned. A stored ARM armed the bank in
  the pass the port returned to PWM, with no new ask; only the panel's press
  guards stood in the way, and a panel just restarted over a held port had none.

### Removed

- `shared/ui/prog_models.c` and its parameter tables and texts.

## 0.23.4 - 2026-10-31

0.23.4 is a testing release. Its minor number, 23, is odd. GitHub
publishes it as a pre-release and does not mark it as latest. It runs on the
ESP32-P4 panel, as 0.23.3 does; an ESP32-S3 panel stays on the 0.22 line and
is not offered it. The link protocol is 4.33, as in 0.23.3. The assets are
`rcbench-panel-p4-v0.23.4.zip`, `rcbench-panel-p4-v0.23.4.bin`,
`rcbench-iomcu-v0.23.4.zip`, `rcbench-iomcu-rbmod-v0.23.4.zip` and
`SHA256SUMS`.

A bench on 0.23.3 gets 0.23.4 over Wi-Fi: SETUP > UPDATES, RELEASES: TESTING,
CHECK FOR UPDATES, then hold the install button for 2s. With RELEASES: STABLE the
check reads `releases/latest`, which names 0.22.1, and offers nothing. At
link-up the panel offers to update the IOmcu over CAN (Controller Area Network)
when the IOmcu runs a different build. To set up a new bench, load both boards over USB
(Universal Serial Bus) as [First run, §1](docs/FirstRun.md#1-flash-both-boards)
describes.

The entries below cover the 15 pull requests merged since v0.23.3: #668 and
#670 to #683.

### Added

- SETUP > PANEL > Demo mode (Demo-Modus), ON or OFF, OFF by default, stored as
  `demo_mode`: ON hides the SIMULATION watermark from the next frame. The
  band's SIM chip, the tiles' SIMULATED chips and every other statement that
  values are simulated stay. A bench with an IOmcu draws no watermark either
  way.
- Openers replace texts that named a path, each returning by the home tag:
  SERVO's caps line under TEST's cards and on DUT is a button to SUPPLY's
  SETTINGS, LIMITS; DUT's AS5600 note is a button to SENSORS' AS5600 entry;
  UPDATES' no-network line is a button to WI-FI. SERVO's two are grey under
  TARGET's lock: ARMED, a sweep, a run, or a programmer holding the port.
  TARGET in a programmer asking for a port opens PROG PORT 1's entry, which
  holds SERVO TESTER.
- SERVO > SETTINGS > OUTPUT names the port SERVO TESTER is set to and its home
  OUTPUTS, read-only.
- SETUP > SENSORS is a split pane: a left list of 8 entries (SENSOR BUS, INA228,
  INA3221 0x40 to 0x43, AS5600, PHASE TAP) with each entry's state under its
  name, and the selected entry's rows beside it. A sensor's rows appear when it
  is enabled. Each entry keeps its scroll. RESET names the entry and resets its
  rows alone. The INA228 entry reads ONLINE, NOT ANSWERING, ANOTHER ID ANSWERS
  and NOT ACCEPTED BY THE IOMCU from what SENSE holds and reads.
- WI-FI's page changes the card: UPLOAD (one text file up to 1MiB, with
  a progress bar and a REPLACE question), NEW FOLDER, NEW TEXT FILE,
  RENAME, MOVE and DELETE, through FILES' jobs, rules and write gate. The
  file API takes `PUT /api/file` with `If-Match` (412 `CHANGED` when the
  file's CRC-32 moved since it was read) or `If-None-Match: *`, and
  `POST /api/mkdir`, `/api/rename` and `/api/delete`. A write waits up to
  2000ms for FILES on the panel and is answered 503 `PANEL_BUSY` with
  `Retry-After: 2` after that.
- SETUP > SD CARD > Browser writes: OPEN (default), ACCESS CODE, HOLD or
  OFF. HOLD shows `HOLD 2s: ALLOW BROWSER WRITES` on WI-FI; a line under
  the rows names the mode and counts the writes.
- WI-FI's page edits a text file: EDIT in the viewer opens a text box
  over the coloured lines, and SAVE writes it back with `If-Match`, the
  file's line ends (LF, CR LF or CR) and its BOM kept, within the
  viewer's 1MiB and 65,536 line ends. A file changed on the card since it
  was read is answered 412 `CHANGED`, and the editor asks STAY or READ
  AGAIN. A KST file loses its checksum lines on SAVE, as on the panel; an
  ESC profile says it is read at the next start. A file with mixed line
  ends is saved with LF ends; a file that is not UTF-8 opens in the viewer
  only. CLOSE and leaving the page ask first while the text has changes.
  A SAVE that needs the access code asks for it in the editor and keeps
  the text.

### Changed

- WI-FI has its own tile on SETUP's hub, in the second row after SD CARD: PANEL,
  SENSORS, OUTPUTS / SD CARD, WI-FI, UPDATES; the carrier adds LAYOUT. 3 slots
  stay free, 2 on the carrier. Its home tag returns to SETUP, or to what opened
  it: LOGS' WI-FI button, in LOGS' footer, or UPDATES' button. PANEL UPDATE's
  CLOSE after a failed upload's install goes there too.
- The LOGS tile holds LOGS and FILES under one strip of two tabs of 499px, on
  each screen's first level. The home tag of each leads to the menu. LOGS shows
  6 file rows, FILES 5 a pane. WI-FI draws no strip: its buttons and card start
  at body y 16, its radio-on rows are 56px from y 16. LOGS' footer holds
  RESCAN and WI-FI; FILES has no WI-FI button.
- FILES and the Wi-Fi page allow DELETE on an empty bench folder, including
  one created with NEW. RENAME and MOVE remain unavailable. The bench
  recreates the folder before its next write there.
- The Wi-Fi page's PUT compares `If-Match` and `If-None-Match` before its body
  is read and again directly before the write.
- UPLOAD's REPLACE asks `GET /api/info` with `etag=1` for the ETag; the file does
  not cross the network, and a file that is not text is compared too.
- A write on the Wi-Fi page that requires the access code is retried once
  the code is accepted, without reloading the page. A response after CANCEL
  sends nothing.
- SETUP's PANEL and SD CARD tiles name their content in place of a count. TEST's
  run cards are 188px tall, 12px less, and their START holds 48px, 8px less.
- UI texts name one tile at most: alerts read `Check SENSORS.`, and MOTOR &
  ESC's say TARGET, which opens OUTPUTS in one tap. Kept paths are the supply
  question's row, Hitec's checksum hint and the browser's texts.
- SETUP's INTERFACES tile goes. The PD mini's enable, TX, RX and baud move to a
  PD MINI tab on SUPPLY > SETTINGS, beside LIMITS: a change applies at once and
  is saved when the bench is idle, and LIMITS' reset leaves them. They take no
  press while the output is on or an ON is on its way, while a programming port
  holds the supply, or while the bench is ARMED, so a mistaken pin cuts no live
  supply. Hitec D receive moves to the Hitec tab's MORE list, offered only while
  the tester has the port. Stored keys stay and a panel's values load unchanged.
- SUPPLY's source line on the model reads `SIMULATED: SWITCH ON IN PD MINI`, a
  button that opens the PD MINI tab.
- OUTPUTS and PICK A PIN are one screen named OUTPUTS, with one SETUP tile. A
  board with a drawing or a shape shows the board as the pin control, the PROG
  PORT rows in the column beside it, LAST WRITE right of the protocol list and
  UNBIND ALL PINS under IN USE. A board with neither, and the rbmod carrier,
  show the pin grid. The carrier keeps its LAYOUT tile, the last one. The
  cat stays on the board view: a cat the entry's column covers moves to the
  other spot. TARGET rows open the screen on their entry.
- The rows of the INA228, the sensor bus, the AS5600 and the phase tap move from
  SETUP > INTERFACES to SENSORS; their stored keys stay and a panel's values load
  unchanged. Vibration and
  Optical tacho keep their keys and show no row: no firmware reads them.
- SETUP's texts and alerts about those rows name SENSORS, and six help lines and
  three state words are shorter to fit the pane.
- A flick that lands on RESET or on the warning's DISCARD arms nothing.
- FILES' editor saves only over the file as it opened it or last saved
  it: SAVE compares the file's CRC-32, the Wi-Fi page's ETag, before it
  writes, and a file the Wi-Fi page changed since is not overwritten. The
  question UNSAVED CHANGES then offers STAY, READ AGAIN or OVERWRITE.
- OVERWRITE, behind a 2s hold in both editors, saves over the file as the
  refused SAVE found it. A further change, also during the hold, is
  refused the same way, and a file that is gone offers no OVERWRITE. A 412
  `CHANGED` of the file API carries `etag`, the ETag of the file it found.

### Fixed

- A request rejected by the Wi-Fi page before its body is read receives
  the status and JSON response. Incoming bytes are read and discarded for
  up to 10s, allowing the connection to close without a reset at the client.
- A form over 1,024B is answered `FORM_TOO_LARGE`, with the form's limit in its
  text, in place of the file's.
- WI-FI's line says `1 write so far`, `bisher 1 Schreibvorgang`, for one write.
- A shunt or maximum edited on SETUP > SENSORS with the INA3221 parts on SENSE_MAP
  reaches the IOmcu. The panel takes the INA228 alone off for the frame. The
  frame that took both monitors off changed the map's mirror bit, which the
  page refuses, and every value but the one held read `Not accepted by the
  IOmcu.`.
- The band says why the INA228's shunt and maximum are refused:
  `INA228 shunt x maximum is over 163.84mV: on 1000uΩ up to 163.8A. Check
  SENSORS.`. A page that keeps its parts because the bank drives says
  `IOmcu is ARMED and keeps the sensor set-up.`, not that the sensor pins are
  rejected.
- INA228 shunt and INA228 max current name, on the row, the highest value that
  works with the other row: `Up to 300.0A on 200uΩ (163.84mV)`.
- SERVO LIVE's three readings end 4px above the alert band, so a hold hint
  leaves them whole. The readings moved up 28px, the dial's shaft up 14px, and
  the dial's +90 and -90 labels moved left of their ticks.
- Ending a KST session clears its current-state messages: `All 32
  registers read.`, `KST004 loaded.`, and the edit and load lines. Messages
  about a past write, saved file or refusal, and danger lines remain. Hitec
  sessions behave the same way, including on a lost link or with an IOmcu
  that lacks the page.

- FILES' editor header shows the file's size as read when it opens and as
  written after SAVE, not the size listed before the open.
- The IOmcu's update question is declined by CANCEL and the home tag only. A
  fault screen after a lost link, or a panel update's download, over the
  question records no decline, and the next link-up's check offers again.
  A CANCEL on a question whose offer a newer link-up has replaced declines
  nothing, and the question shows the new offer.
- A cold start of panel and IOmcu from one supply shows no CAN BUS FAULT for a
  working link. The IOmcu opens CAN after its supply boot-off, up to 3500ms
  when the PD mini starts at the same moment. The panel asks the IOmcu for its
  status for up to 5000ms and starts the echo test, 1200ms, at the first
  answer. `bus_err` on the bus-fault screen counts the test's bus errors only.
- The CAN BUS FAULT screen's acknowledgement does not fill by itself. Leaving
  the screen drops a press that is still held, so the next fault, such as a
  pulled CAN cable, waits for a finger; a held press would acknowledge it
  after 2s.
- STOP clears a hold button's amber hint on the alert band in the frame of
  the press, and so do a new FAULT code and a switch from ARMED to SAFE.
  An alert is left as it is.
- The screen guide's PREV and NEXT keep one place on every page: in the
  band, in the home tag's place, from x 8 to 264. A second tap at the
  spot of NEXT turns the next page instead of landing on a tile and
  closing the guide. CLOSE stays in the dock, centred at its bottom.
- An INA3221 channel over its limit writes one INFO line to the console
  for each channel at each trip: the part, the channel, what it watches,
  the limit and the highest window current read, for example
  `INA3221 0x40 CH1 (PORT 1) over its limit of 0.010A: highest window read
  0.153A`.

## 0.23.3 - 2026-10-30

0.23.3 is a testing release. Its minor number, 23, is odd. GitHub
publishes it as a pre-release and does not mark it as latest. It runs on the
ESP32-P4 panel, as 0.23.2 does; an ESP32-S3 panel stays on the 0.22 line
and is not offered it. The link protocol is 4.33 (0.23.2: 4.30). A panel running
0.23.3 with an IOmcu running 0.23.2 keeps the supply on through an error while a programming port
holds it and sends no bit 4 with a Hitec write, since that
IOmcu would cut a write to the servo's memory in the middle. On the rbmod
carrier, an IOmcu image older than 4.33 refuses the INA3221 map, and
SETUP > SENSORS reads `NOT ACCEPTED BY THE IOMCU` on 0x40 until the IOmcu
runs the panel's image. The IOmcu build for the carrier is new; an IOmcu of
0.23.2 has no PROG_SUPPLY page and refuses it with BAD_PAGE. An IOmcu running
0.23.3 with a panel running 0.23.2 holds that panel's OFF for a write to the
servo's memory, 10000ms at most. It never switches the programming ports'
own 5V on, since a panel before 4.32 does not write the page's register 4.

A bench on 0.23.2 gets 0.23.3 over Wi-Fi: SETUP > UPDATES, RELEASES:
TESTING, CHECK FOR UPDATES, then hold the install button for 2s. With RELEASES:
STABLE the check reads `releases/latest`, which names 0.22.1, and offers
nothing. At link-up the panel offers to update the IOmcu over CAN
(Controller Area Network) when the IOmcu runs a different build. To set up a new bench,
load the firmware over USB (Universal Serial Bus) as
[First run, §1](docs/FirstRun.md#1-flash-both-boards) describes, with
`rcbench-panel-p4-v0.23.3.zip` and `rcbench-iomcu-install.uf2`; on the
rbmod carrier the IOmcu loads from `rcbench-iomcu-rbmod-v0.23.3.zip` with
its `rcbench-iomcu-rbmod-install.uf2`.

The entries below cover the 30 pull requests merged since v0.23.2: #637
and #639 to #667.

### Added

- SERVO asks after a KST or Hitec LEAVE that leaves the PD mini's output on
  at the session's set points: `Restore your supply set points 5.50V 2.00A
  on the live output?`, YES or NO. YES gives the live output the set points
  from before CONNECT, through HV SERVOS ONLY and its 2s hold where the
  voltage rises from 6.0V or below to above it. NO keeps the session's set
  points; the operator's come back at the output's next OFF.
  No question while a port holds the supply, under another of SERVO's
  panels or questions or OUTPUT ON's hold, after an OFF, an error or a
  STOP, inside a limit run, or when the set points moved since the LEAVE
  ([Servo programmer, The supply](docs/ServoProgrammer.md#the-supply);
  [Hitec programmer, LEAVE](docs/HitecProgrammer.md#leave)).
- The Hitec programmer reads the addresses a write's plan depends on a
  second time before its plan runs: classic cells 0x00 to 0x23 (36), with the
  factory block 0x30 to 0x53 (72 in all) for FACTORY DEFAULT; the 12 D
  series registers a plan writes. Every write is covered: WRITE n VALUES,
  a loaded file's, REPAIR CHECKSUM, RESTORE and FACTORY DEFAULT. Two reads
  that differ refuse the write, `Two reads differ at 0x17: read again with
  READ ALL.`, with nothing planned, recorded, saved or sent. On the host
  model the second read takes 1152ms classic, 2304ms for FACTORY DEFAULT
  and 704ms D series at a frame of 16ms
  ([Hitec programmer, The second read](docs/HitecProgrammer.md#the-second-read)).
- The screen guide: "?" in the band, 8px left of STOP, opens numbered marks
  on the screen's controls and a dock of 480 x 488px that says what each
  one does, 3 rows each, with PREV, NEXT, CLOSE and the web help's address
  ([Screens, The screen guide](docs/Screens.md#the-screen-guide)). The menu
  has a guide of 3 pages; the other screens follow. STOP, DISARM and the
  other controls that stop an output act through it; the knob moves
  nothing while it is open; while ARMED it offers only pages that cover no
  such control. `test_help_router` and `test_help_pages` hold it.
- Hold buttons: a release before 2s shows the button's hint in the alert
  band, for example `Hold 2s to switch to ARMED.`, and sends nothing. It
  applies to ARM, OUTPUT ON, START TEST, START LIMIT RUN, APPLY and the other
  buttons labelled `HOLD 2s TO ...`. The hint is a notice: amber, 4s, cleared
  by a tap on the band, and never over an alert; an alert that arrives
  replaces it. A slide-off, a lost touch, a release that is not a tap, a
  second finger's contact and a screen without the status band show no hint ([Screens, Hold buttons](docs/Screens.md#hold-buttons)).
- `protocols/hitec`: `hitec_session_move()` moves a Hitec servo inside its
  programming session: D series 0x1E = target (0 to 6000), then a read of
  0x0C; classic `66` (3600 to 8400, 0.25us), then `65`. It writes RAM only
  and changes nothing in the image. `hitec_live.c` holds the D series
  target-to-position mapping through the stored end points, the reach, a
  pass's command (150 counts at most, inside the reach), the judges of a
  pass (lag, current, AS5600) and FIND STOP. No screen calls them yet
  ([hitec, Live loop](protocols/hitec/README.md#live-loop);
  [Safety, A Hitec servo moved while SAFE](docs/Safety.md#a-hitec-servo-moved-while-safe)).
- `hardware/mechanical/`: STEP models of the M16 emergency stop button, its
  nut and its square anti-rotation shim as separate files, and an assembly
  of the three for a 1.6mm panel, generated from `estop_m16.py` by
  `gen_models.py` (`--check` in CI). Dimensions from the seller's drawing;
  the parts it does not dimension are estimated and listed in the spec.
  `step_gen.py` writes turned solids, `step_check.py` checks these models
  too, and `step_render.py --step` renders any STEP file.
- SETUP → PANEL → Keyboard see-through: OFF (default), 25% or 50% of the
  text shows through the text editor's keyboard, the rows under it
  included; labels stay opaque. Other keyboards stay opaque
  ([Screens, The text editor](docs/Screens.md#the-text-editor)).
- The rbmod carrier, a board that holds the RP2350-CAN module and solders
  every lead to a fixed GPIO: an IOmcu image of its own,
  `rcbench-iomcu-rbmod-vX.Y.Z.zip` in the release, built with
  `-DIOMCU_BOARD=rbmod`. It reports board 2 on IDENTITY register 5. Each
  role starts on its pin and the IOmcu refuses any other: PWM01 to PWM04 on
  GPIO 2, 4, 5 and 1, PROGP01 to PROGP04 on GPIO 13, 14, 15 and 0 with
  FUNC NONE, the sensor bus on GPIO 16 and GPIO 17, the PD mini on GPIO 7
  and GPIO 6, the tap on GPIO 22
  ([Link, Boards with soldered pins](docs/Link.md#boards-with-soldered-pins)).
  GPIO 21, the enable of the programming ports' 5V, is driven low from the
  start of `main()`.
- Link 4.32, the PROG_SUPPLY page (0x39): the programming ports' own supply
  on a board that switches one, the rbmod carrier's GPIO 21 and its 5V buck
  M7. A port gets it only after the panel's write of register 4 (PANEL)
  since the heartbeat last went, so a panel before 4.32 never powers it. The KST and Hitec programmers switch it for a session in place of the
  PD mini. Every error writes its OFF, held
  for a write to the servo's memory 10000ms at most; a lost heartbeat or a
  silent link switches it off. SUPPLY shows `PROG PORTS 5V, GPIO 21: ON` or
  `OFF` under OUTPUT, and the programmers' MORE list reads
  `PROGRAMMING VOLTAGE: 5V FIXED, GPIO 21` in place of the voltage and the
  current; they take no reading of the PD mini there, so neither its set
  point nor the SUPPLY screen's limits refuse a CONNECT, and the ports' 5V
  read on is power-cycled at CONNECT and after a write. A firmware install, an IOmcu update, a flash write
  and the Wi-Fi wait for the ports' 5V as for the PD mini's output, and
  the render-loop watchdog watches while it is live
  ([Safety, The carrier's programming-port 5V](docs/Safety.md#the-carriers-programming-port-5v)).
- The PROG 5V box on SERVO's output card and SUPPLY's LIVE task, on a
  board that switches the programming ports' own 5V (the rbmod carrier's
  GPIO 21): `PROG PORTS 5V, GPIO 21: OFF`, the last 50ms window of the
  INA3221 channel watching it (`5.02V  0.120A`), and PROG 5V ON (a 2s
  hold) and PROG 5V OFF (a tap). An ON follows the PD mini's OUTPUT ON
  rules: taken SAFE or ARMED, dropped after a STOP, an OFF or a touch loss
  since the hold, refused while a programming port holds the 5V, written
  once as PROG_SUPPLY OUTPUT 1, refused after an error, an OFF or a link
  restart since its hold began, an OFF written after one without an answer;
  an ON taken across lost touch events is an error. The install, update,
  flash and Wi-Fi gates count an ON from the moment it is queued. While a port holds the 5V the box reads `HELD BY PROG PORT n` and
  takes no press. Leaving the screen whose box switched it on switches it
  off ([Carrier, The PROG 5V box](docs/Carrier.md#the-prog-5v-box)).
- Link 4.33: SENSE_MAP takes the WATCH values of a board's own rails, 0x30
  servo rail A, 0x31 servo rail B and 0x32 the programming ports' 5V. On
  the rbmod carrier the INA3221 at 0x40 is fixed as the board solders it:
  the IOmcu keeps it fitted with CH1 on rail B (PWM03, PWM02), CH2 on rail
  A (PWM01, PWM04) and CH3 on the programming ports' 5V, refuses a map
  that moves them with BAD_VALUE, and starts a kept map with them in
  force. SETUP > SENSORS shows those rows without keys (`SERVO RAIL B`,
  `SERVO RAIL A`, `PROG PORTS 5V`); shunts and limits stay settings, and
  0x41 to 0x43 stay free. The channel read at 1kHz is the rail of the
  lowest GPIO the servo tester drives, CH3 for a programming port. SERVO,
  the limit run, the limit alert, WATCHED BY and the run log's columns
  name the rail (`INA RAIL A`, `rail a`)
  ([Carrier, The current monitor](docs/Carrier.md#the-current-monitor)).
  The SENSE pages move from `link_pages.h` to `link_pages_sense.h`.
- The panel follows the board the IOmcu reports. On the rbmod carrier
  OUTPUTS shows PWM01 to PWM04 as its four cells and refuses a surface and
  a throttle protocol on PWM02 and PWM03 together, by name
  (`PWM03 GPIO 5: SAME PWM SLICE AS PWM02 GPIO 4`); the PROG PORT entries
  name their pin and offer no pin, no function and no tester; INTERFACES
  shows Sensor SDA and SCL, Tap pin and PD mini TX and RX at the carrier's
  pins with no keys
  ([Screens, On the rbmod carrier](docs/Screens.md#on-the-rbmod-carrier)).
  The PICK A PIN tile opens LAYOUT there: J1 and J2 in their position
  order with each position's role, GPIO, net and the protocol bound on it,
  and the other connectors ([Screens, Layout](docs/Screens.md#layout)).
- The panel carries the IOmcu images of both boards and offers each IOmcu
  the image of the board it reports. A board it carries no image for gets
  no offer, and UPDATES reads
  `No IOmcu image for this board in this panel build.`.
- The Wi-Fi page's server provides a read-only file API for scripts:
  `GET /api/status`, `/api/list` (a page of up to 48 entries of a folder,
  by the entry at its edge), `/api/info` (an entry's size and time; a
  folder's entries) and `/api/file` (a text file up to 1MiB and 65,536 line
  ends, byte for byte, with an ETag of its CRC-32 and its line ends). The
  card calls are FILES' own (`fm_req.h`), with its rules and refusals; a
  refusal is an HTTP status, a reason word and a text in EN or DE
  ([Screens, The file API](docs/Screens.md#the-file-api)).
- The Wi-Fi page shows the card in two panes, as FILES does, through the
  file API: the root and the User log folder, 48 entries a page with PREV
  and NEXT, RESCAN, INFO, DOWNLOAD and OPEN on the selected entry, and a
  read-only viewer whose lines are coloured by FILES' rules, words and
  palettes. The page writes nothing on the card. Its script, written once
  in `shared/webaccess/web/`, is carried as C strings generated by
  `tools/gen_web_blob.py` (`--check` in CI); node holds its highlighter to
  `text_hl_line()` on 25,761 fixture cases (`test_wa_hl`,
  `check_wa_hl.py`) ([Screens, The page](docs/Screens.md#the-page)).

### Changed

- SERVO's question `Restore your supply set points 5.50V 2.00A on the
  live output?` follows a KST or Hitec LEAVE that leaves the output on, and
  no other end of a programming port's hold on the supply: RELEASE PORT, a
  STOP, an error, a lost link, a restart of the panel or the IOmcu, a port
  the IOmcu gives back without a LEAVE, and ports that turn to their own
  supply under a session ask nothing, and the session's set points stay
  until the next OFF. The programmers count the LEAVEs that end in PWM
  (`kst_prog_leaves()`, `hitec_prog_leaves()`) and the overlays hand each
  one to the SUPPLY screen before the release it ends. The SUPPLY page's
  own word that a port holds it (`LINK_SP_PORT`) is a word of its own
  there, not the Hitec programmer's: its release a read after a KST LEAVE
  asks
  ([Servo programmer, The supply](docs/ServoProgrammer.md#the-supply)).
- The band keeps 40px left of STOP for "?" on every screen. The chips stand
  4px apart (6px before), their labels 22px into the chip (28px before),
  and a tap finds a chip 2px beside it (3px before), so the widest row, a
  run clock of 10 hours, ARMED MOTOR, FEHLER 7F, BENCH and LINK in German,
  starts at x 270, 2px right of MOTOR & ESC's home tag
  ([Screens, The status band](docs/Screens.md#the-status-band)).
- `render_ui.py --fit` skips a string wholly outside its clip, such as a
  tile under the guide's dock.
- The panel firmware builds on ESP-IDF v6.1 (v5.5.5 before): CI, the
  release workflow, `dependencies.lock` (ESP-IDF 6.1.0, lock file version
  3.0.0; the five managed components keep their versions) and
  [Building](docs/Building.md). The SD card mount leaves the start of
  SDMMC slot 0 to ESP-IDF's mount: v6.1 answers a second start of a started
  slot with `ESP_ERR_INVALID_STATE`, which would keep every card from
  mounting. The panel job is named `Panel (ESP-IDF v6.1, ESP32-P4)`, and
  the branch ruleset requires that name. The task stack table in
  [Performance](docs/Performance.md) follows the GCC 15.2 and picolibc
  build. `flash_args` in a release archive is written for esptool 5
  ([First run](docs/FirstRun.md)).
- The Wi-Fi page no longer lists every file of the card, folder by folder;
  the two panes read a folder a page at a time. The ZIP link and its sizes
  stay. `/api/status` adds the User log folder (`user_logs`) and
  `/api/info` the time as INFO shows it (`time`).
- The text editor's keyboard has no digit row: 4 rows of keys of
  93 x 56px (5 rows of 93 x 59px before), and the text over it shows 8 rows
  (4 before), 10 with SMALL (5 before). `123`, left of DEL, shows the
  digits and 17 marks; `#+=` on that page shows the other 15 marks.

- An error switches every output off and the bench to SAFE
  ([Safety, Errors](docs/Safety.md#errors)). The panel asks DISARM for an
  ARMED bench, or one on its way to ARMED, when: the supply trips on CURRENT
  TRIP or VOLTAGE TRIP, stops answering, gives no reading, is switched off by
  the IOmcu or by the PD mini's own protection, sags, refuses an ON or does
  not take an output or a set point, or an ON is undone for lost touch
  events; an INA3221 channel passes its limit
  (until now an alert only); a card write fails during a run. The supply's
  output goes off with each; with an IOmcu older than link 4.31, not when a
  programming port holds it. The
  automatic servo test and the limit run switch the bench to SAFE when an
  error ends them: the supply or the meter failing, STALL AT, constant
  current, the 3.0A ceiling, 1.0A for 400ms.
- Link protocol 4.31: a programming port's supply goes off on an error,
  after a write to the servo's memory that runs
  ([Safety, A programming port's supply](docs/Safety.md#a-programming-ports-supply)).
  The panel writes the OFF on every error. The IOmcu's SUPPLY page holds an
  OFF of a supply a port holds back from the PD mini while the port writes,
  10000ms after the OFF at most: a KST WRITE, RESTORE or RELEASE from its
  first write frame to the read-backs of its last and 150ms after, a
  Hitec SEND whose
  frame writes and 150ms after it, and the gap after a Hitec step whose
  command carries the new HITEC bit 4 (`MORE`, more steps of this write
  follow). The IOmcu tells a writing Hitec frame from its bytes; an OFF
  during a read or a LISTEN is not held. The panel's Hitec programmer
  sets the bit on every step of a write but the last; the bench console
  sets it with `more`. After the panel's OFF the port's own ON is refused
  until the port lets go: a KST power cycle ends with result 32, a Hitec
  POWER's ON is refused. A lost heartbeat or a silent link still cuts at
  once. Every OFF the panel writes is held for a write this way, the
  operator's and the supply trips' included. A KST or Hitec operation that
  ends in a fault of the servo or the wire (no servo, a failed read, a
  write that failed, a read-back or verify that differs) is an error. A
  panel of this version beside an IOmcu of 4.30 keeps a supply a port
  holds through an error and sends no bit 4; an IOmcu of this version
  beside an older panel holds that panel's OFF for a write the same way.
- The IOmcu switches off a PD mini that was left on before continuing
  its start-up: right after the wiring is restored and before the sensor bus,
  the store's erases, core 1 and the CAN controller. WHO_AM_I goes again as
  soon as one fails, so under AUTO all seven rates are tried in 2.9s. The
  wait ends when the module reads off, or after 3500ms, which delays the
  link by as much when a wired module does not answer.
- The panel's error sites apply the rule through
  `shared/safety/error_sites.c`, and the KST link module counts its session
  faults (`kst_link_faults()`). Host-tested in `test_error_sites`: every
  site against a SAFE, an ARMED and an arming bench, an IOmcu of link 4.31,
  of 4.30 and without the SUPPLY page, with and without a port holding the
  supply; OUTPUT OFF and STOP TEST leave the bench ARMED. What the bench
  does is unchanged.
- With an IOmcu older than link 4.31, a programming port keeps the PD
  mini's output through an error only while the SUPPLY page's FLAGS bit 11
  (`LINK_SP_PORT`), as the panel last read it, and a KST or Hitec session
  with a port both say it holds the supply (`supply_link_port_holds()`). A
  session alone no longer counts: a Hitec session between two POWERs on an
  IOmcu older than 4.29 gets the OFF. Nor does the bit alone once the
  session has ended: a port that lets go counts until the first read of the
  SUPPLY page or of its own page that shows it gone. From 4.31 nothing
  changes: the panel writes the OFF either way
  ([Safety, Errors](docs/Safety.md#errors)).
- On a board whose programming ports have their own supply (the rbmod
  carrier), a KST or Hitec session no longer keeps the operator off the PD
  mini: SUPPLY and the SERVO screen's SET row take OUTPUT ON and set points
  through a session (`supply_link_session_blocks()`,
  `supply_screen_set_ports_own()`). Other boards keep the lock
  ([Carrier, Power](docs/Carrier.md#power)).

### Fixed

- The file viewer of the Wi-Fi page draws its scroll bar in the page's
  dim token on the viewer's background (`scrollbar-color`). In the
  browser's dark scheme the bar was white on the dark text area.
- `card.zip` reads each file in pieces of 16KiB at offsets that are
  multiples of 16KiB, into a buffer of PSRAM aligned for the card's DMA
  (direct memory access): one card transfer a piece. The headers before a
  file shifted every read of 4,096 bytes off the file's sectors: two
  card transfers a read, one of a single sector, into a destination that
  the SD driver copies through a buffer of its own when it is not on a
  cache line. Each download logs its end, and for a failure the cause and
  the entry it was at ([Screens, The page](docs/Screens.md#the-page)).
- The Wi-Fi page follows the browser's dark scheme as a whole: the page,
  its panes, boxes and the viewer's header take the panel's dark theme
  colours, where only the viewer's text area did. Every colour of the page
  is a token of the panel's theme, light and dark
  ([Screens, The page](docs/Screens.md#the-page)).
- The file API's `X-Rcbench-Lines` counts the lines as FILES' viewer and the
  page's `LINE n OF m` do: a line end at the file's end starts no line, so
  a file of 58 lines that ends in LF gives 58, not 59; an empty file gives
  0 ([Screens, The file API](docs/Screens.md#the-file-api)).
- A read of the file API with a body, or with a `Host` that is not the
  panel, gets `{"error":"BODY",...}` with 400 and `{"error":"HOST",...}`
  with 421, as the API's other refusals carry JSON, where the answer had
  no body.
- An install whose build does not start showed no rolled-back banner: the
  build before started again without `Panel firmware … failed to start.`
  on the band. The restart note moves from LP (low-power) RAM, whose
  retention ESP-IDF does not test on the ESP32-P4 and whose address follows
  the build's layout, to one NVS (non-volatile storage) entry, which a
  power cut keeps too. Each start states its check in one console line,
  `start check: note …, last invalid slot …, result …`
  ([Screens, Installing](docs/Screens.md#installing-panel-update)).
- Errors with an IOmcu older than link 4.31: a programming port that holds
  the PD mini keeps it through every error the panel finds but the panel's
  own trips, as [Safety, Errors](docs/Safety.md#errors) says. A supply that
  stops answering or gives no reading, an ON taken across lost touch
  events, and an ON the SUPPLY page refuses while a port's ON is on it ask
  DISARM and write no OFF over the port's supply. A reading fault the port
  keeps is acted on and named once while it stands, and the output goes
  off when the port lets go. The PD mini's own protection and a sagging
  input are followed off whoever holds the supply. An IOmcu of 4.31 or
  later gets the OFF on every error as before. The panel's model is
  switched off on every error, a programming port taken or not.
- A failed final commit or close of the run log or automatic test's CSV
  counts as a card error for the run. It switches the bench to SAFE and
  the supply off, once per run, unless an earlier write failure has already
  done so. The report written after the automatic test is excluded.
- `tools/frame_cost.py` gives the same fills on every run: cachegrind gets
  the ESP32-P4's L1 instruction cache (16KB, 4-way, 64-byte lines) instead
  of the runner CPU's, the bench draws from a stack at a fixed offset
  within 64KB, and the 1-frame and 11-frame runs pass argvs of one length.
  The table holds CI's figures under the new model.
- Safety: removed the claim that the IOmcu acts on overcurrent,
  over-temperature and stall. Those fault bits are defined, but nothing
  sets them.
- Hitec programmer: a D series servo swapped for another of the same
  model inside a session kept the first servo's backup, so RESTORE of the
  session's backup wrote the first servo's values into it and its first
  write saved no backup file. A D series read is of the servo before it
  only while every register a write sends holds the value of the read
  before, or, after a write left unverified, while the record's verdict
  explains the values. Otherwise the read is another servo's backup, with
  `Other values than the last read: taken as another servo.` A servo with
  the values of the last read is not told apart
  ([Hitec programmer, The backup before the first write](docs/HitecProgrammer.md#the-backup-before-the-first-write)).
- SUPPLY: an ON refused while the IOmcu reports its failsafe (FAULT 01,
  the link silent for 200ms, or FAULT 10, the heartbeat) says
  `Supply refused to switch on: IOmcu failsafe latched. Hold ARM, then
  DISARM.` instead of `Supply refused to switch on. Output off.`
- KST and Hitec CONNECT refused for the failsafe name it and the way out:
  `The IOmcu refused: its failsafe is latched. Hold ARM, then DISARM, to
  clear it.` (KST, before `The IOmcu has not yet accepted the link. Try
  again.`); the Hitec line says `Hold ARM, then DISARM, to clear it.`
- Hitec: the German count of stored values outside the settings, loaded,
  restored or written, fits one row of 60 characters at 255; the count no
  longer stands alone on a second row.
- FILES: AKTUALISIEREN and VERSCHIEBEN in the footer are drawn in the
  10 x 20 face of the other buttons, with 4px either side (6px before).
- FILES: the DELETE question names a run's report only when the pane's
  page lists it, or when the report would stand on another page. German
  `Ihr Bericht %s wird mitgelöscht.` (`Sein Bericht` before).
- The panel's link report is printed by the logger task, not by the
  control task that beats the heartbeat: once a minute the report stalled
  that task for 46 to 56ms on the console. A queue of 2 reports carries the
  counters; a full queue prints on the control task, so no line is lost.
- The supply's set points after a KST or Hitec session: the port's (for
  example 1.00A from a Hitec CONNECT) took the place of the operator's on
  the SUPPLY screen and the SERVO screen's SET row for good. The operator's
  come back at the first read of the supply that shows no port holding it
  and the output off: at once when the session ends with the output off, at
  the next OFF after a LEAVE that leaves it on. A set point changed after
  the port let go stands ([Servo programmer, The
  supply](docs/ServoProgrammer.md#the-supply)).
- The Hitec classic LEAVE page and the Hitec docs gave the supply's off
  time as 500ms. The 500ms count from the PD mini's read that shows the
  output off, 250ms after the OFF; the output is off about 760ms, 762ms
  measured on one module
  ([Hitec programmer, LEAVE](docs/HitecProgrammer.md#leave)).

## 0.23.2 - 2026-10-28

0.23.2 is a testing release. Its minor number, 23, is odd. GitHub
publishes it as a pre-release and does not mark it as latest. It runs on the
ESP32-P4 panel, as 0.23.1 does; an ESP32-S3 panel stays on the 0.22 line
and is not offered it. The link protocol is 4.30 (0.23.1: 4.29). A panel running
0.23.2 with an IOmcu running 0.23.1 requests the wait on a LEAVE after a
write when a PD mini is in use and WAIT BEFORE PWM is above 0; that IOmcu refuses it,
and the panel sends the REBOOT without the wait and says `This IOmcu
firmware applies no WAIT BEFORE PWM after the cycle.` The servo then gets
PWM 1000ms after the supply reads on (see Changed). An IOmcu running 0.23.2
with a panel running 0.23.1 receives no REBOOT with the wait and runs the
cycle as 0.23.1 does.

A bench on 0.23.1 gets 0.23.2 over Wi-Fi: SETUP > UPDATES, RELEASES:
TESTING, CHECK FOR UPDATES, then hold the install button for 2s. With RELEASES:
STABLE the check reads `releases/latest`, which names 0.22.1, and offers
nothing. At link-up the panel offers to update the IOmcu over CAN
(Controller Area Network) when the IOmcu runs a different build. To set up a new bench,
load the firmware over USB (Universal Serial Bus) as
[First run, §1](docs/FirstRun.md#1-flash-both-boards) describes, with
`rcbench-panel-p4-v0.23.2.zip` and `rcbench-iomcu-install.uf2`.

### Added

- FILES' text editor: EDIT in the text viewer opens a keyboard of three
  layers under 4 rows of the text (`shared/ui/text_view_keys.c`, the
  keyboard's editor mode in `ui_textkey.c`). ENTER types the file's own
  line end; a tap or `<-` and `->` move the cursor; the text holds 1MiB
  and 65,536 line ends. SAVE writes `<name>.NEW`, deletes the file and
  renames the new one, on the card task, shut while the bench is ARMED or a
  run is logged, and refused on a NUL byte in the first 4kB; a changed KST
  file loses every line the servo programmer reads as a checksum line
  (`kst_file_checksum_line()`), so the programmer reads it as edited; an
  ESC profile's save says it is read at the next start. REVERT and the home tag over unsaved text ask UNSAVED
  CHANGES with STAY and DISCARD; an open from LOGS or FILES over unsaved
  text asks first too. Leaving FILES by another route keeps the editor
  and its text ([The text editor](docs/Screens.md#the-text-editor)).
- FILES' text viewer (`shared/ui/text_view.c`): OPEN on any file but a
  CSV file of LOGS' folders shows it read-only, up to 1MiB and 65,536 line
  ends, read through `cardjob`. 18 rows of 92 cells, or with SMALL 22 rows
  of 115 cells; a line wider than a row wraps with a `..` mark; PAGE UP,
  PAGE DOWN, a drag and the scroll bar scroll it. The bench's words take
  colours by `text_hl`: headings, labels, PASS and FAIL in every language,
  the words of what was not measured, a number by its unit, comments,
  register lines, and JSON and CSV by the file's name. A file with a NUL
  byte in its first 4KiB, over 65,536 line ends or over 1MiB is refused
  with the reason
  ([The text viewer](docs/Screens.md#the-text-viewer)).
- `tools/check_prose.py`: checks Markdown documents against the writing rules.
  Rules: " -- " as a dash, the marketing words, "we"/"our"/"us" and
  "wir"/"unser", history words, exclamation marks, emoji, the stale names
  ESP32-S3, SIMULATION, coprocessor and "usable release". `--check` exits 1
  on a hit, `--long` lists sentences over 40 words, `--report FILE` writes
  the hits grouped by file. Exceptions are in `tools/check_prose_allow.txt`.
  CI runs `--check` in the Host suite job. Units stay with `tools/check_units.py`.
- `protocols/i2c_txq`: a transaction queue for one I2C bus master and its
  driver on the RP2350's I2C blocks. A transaction (up to 5 bytes written,
  6 read, STOP included) goes to the 16-entry FIFO whole and the block's
  interrupt reports its end; nothing waits with interrupts off. Hard
  transactions go before soft ones, then the earliest deadline; a soft one
  past its deadline is dropped. The queue ends a transaction after 1000us,
  checks the lines before a start (10us settle, 50us pull-up probe), tells
  an address NACK from a data NACK, aborts after the byte under way, and
  runs the 9-clock bus clear one half clock per poll with a trial after it.
  A poll from inside a done callback runs after the callback returns, up to
  16 times per outer call, so queue calls never nest deeper than one. A held
  queue starts nothing, also a transaction picked while a line settled: it
  goes back to the queue in its place. The driver's close refuses submits
  from its own callbacks (`I2C_TXQ_E_CLOSED`), so nothing stays queued on a
  closed bus. A callback may shut the queue at any point that runs one; no
  driver function is called after it, and a bus clear it would have
  followed does not start.
  Host-tested over a modelled bus (`test_i2c_txq`, `test_i2c_txq_calls`,
  `test_i2c_txq_wire`).
  The IOmcu links the module but does not call it yet; the sensor bus still
  runs on `sense_i2c.c`.
- `tools/check_protocols.py` takes an `rp2350/` folder without a `.pio`
  file when the module's README says "no PIO program".
- `hardware/kicad/rcbench_modules.3dshapes/`: a STEP model of each of the 12
  modules, generated from a `MODEL` block in its spec by
  `hardware/kicad/tools/step_gen.py`. Each footprint names its model as
  `${RCBENCH_MODULES_3D}/<footprint>.step`. Outlines and positions are the
  footprint's; part heights come from the maker 3D models of the WeAct and
  MATEK boards, from part datasheets, or from part class figures.
  `gen_all.py --check` covers the models, and
  `hardware/kicad/tools/step_check.py` reads each one with OpenCASCADE in CI.
  The AS5600 model carries right-angle headers whose pins leave
  horizontally.
- `hardware/kicad/tools/step_render.py`: renders every STEP model with
  OpenCASCADE; the renders are in `hardware/kicad/renders/` and in the
  library README.

### Changed

- Link protocol 4.30: LEAVE after a write with a PD mini applies WAIT
  BEFORE PWM after the supply cycle. The programmer's REBOOT carries bit 5
  of the KST page's command and the wait in register 28; the port holds the
  line low for 1000ms after the supply reads on and then for the wait, 0 to
  10,000ms, before PWM. ABORT in that wait leaves the port in programming
  mode with the output on, and the next LEAVE has no cycle; STOP, a lost
  heartbeat or the output off releases the pin to PWM. An IOmcu of 4.15 to
  4.29 refuses the bit; the panel sends it the REBOOT without the wait and
  says `This IOmcu firmware applies no WAIT BEFORE PWM after the cycle.`
  ([The wait after a supply cycle](docs/LinkKST.md#the-wait-after-a-supply-cycle)).
- The KST and Chaservo programmer's files on the card use the store of the
  Hitec programmer, `shared/logfile/servo_store.c`, with the stem `KST`; the
  duplicate `kst_store.c` is removed. File names, the folder `BENCH/KST/CONF`,
  the proposed names `KST001` to `KST999`, the reserved name `KST` and every
  refusal stay as they were; `test_kst_store` is replaced by a KST case in
  `test_servo_store`.
- LOGS' OPEN on a report opens it in FILES' text viewer instead of LOGS'
  own text view, which held 32KiB of a file; the home tag returns to LOGS
  with the report chosen again. LOGS' text view and `log_text.c` are
  removed.

### Fixed

- SERVO's TARGET comes back to the programming port within 500ms after the
  IOmcu restarts or a programming session takes the target, with no
  standard servo output bound as a surface. The pending release for a position
  written to the port went to the standard outputs. Finding nothing to
  centre, it remained pending, so the panel never wrote the port back as
  `TARGET`: the row read NO SERVO PWM PIN and the servo test sent no pulse
  (`write_servo()` in `shared/outputs/servo_link.c`, since 0.17.0).
- FILES' RESCAN and the way back into FILES list an entry new on the card
  that ranks before the first row of a pane's first page, such as a log
  the logger wrote as `ATEST001.CSV` into a folder of `SERVO` logs
  (`fm_tree_page()` reads `FM_GO_SAME` on the first page from the
  folder's first entry). Such an entry stayed off the page until the
  bench restarted. A list scrolled to its top stays at the top.
- A turn of the panel's knob while a chip's help bubble is open closes the
  bubble and moves nothing, as a tap does (`ui_router_take_knob()`); before,
  the turn moved the throttle on MOTOR & ESC or the target on SERVO behind
  the bubble.
- The Hitec write switch's page says that an interrupted write leaves a
  wrong checksum and that the servo may ignore PWM and draw current up to
  the supply limit (`HP_ENABLE_3C`).
- CI runs on Ubuntu 26.04 (`runs-on: ubuntu-26.04`) in every workflow. The
  host suite is five parallel jobs, joined by the required job `Host suite,
  coverage and the checks that hold prose to the tree`. `test_settings_sensors`
  formats its keys into a 32-byte buffer (gcc 15 `-Werror=format-truncation`),
  `test_picker_screen` initialises its button coordinates (clang-tidy 21
  `clang-analyzer-core.UndefinedBinaryOperatorResult`), `unqueue()` of
  `protocols/i2c_txq/` does not wrap the queue length below 0
  (`clang-analyzer-security.ArrayBound`), the IOmcu stack figures
  are those of arm-none-eabi-gcc 14.2.1, `tools/render_ui.py` and
  `tools/frame_cost.py` compile with `-ffp-contract=off` so that a compiler
  targeting x86-64-v3 draws the committed images, and the coverage table is the
  one of gcc 15.2's gcov. `tools/coverage.py --from-json` writes the table from
  the `coverage` artifact of a CI run.

## 0.23.1 - 2026-10-27

0.23.1 is a testing release. Its minor number, 23, is odd. GitHub
publishes it as a pre-release and does not mark it as latest. It runs on the
ESP32-P4 panel, as 0.23.0 does; an ESP32-S3 panel stays on the 0.22 line
and is not offered it. The link protocol is 4.29 (0.23.0: 4.28). A panel running
0.23.1 with an IOmcu running 0.23.0 reads the supply-hold flag from either version and
uses the same writes; that IOmcu holds SUPPLY only while a POWER
runs (see Changed).

A bench on 0.23.0 gets 0.23.1 over Wi-Fi: SETUP > UPDATES, RELEASES:
TESTING, CHECK FOR UPDATES, then hold the install button for 2s. With RELEASES:
STABLE the check reads `releases/latest`, which names 0.22.1, and offers
nothing. At link-up the panel offers to update the IOmcu over CAN
(Controller Area Network) when the IOmcu runs a different build. To set up a new bench,
load the firmware over USB (Universal Serial Bus) as
[First run, §1](docs/FirstRun.md#1-flash-both-boards) describes, with
`rcbench-panel-p4-v0.23.1.zip` and `rcbench-iomcu-install.uf2`.

### Added

- `hardware/kicad/`: a KiCad 10 library of the 12 modules the bench is built
  from, for a carrier PCB: RP2350-CAN, INA3221, two INA228 boards (MATEK
  I2C-INA-BM, XT90 board "BIFRC V1.1"), AS5600, WeAct PD Power Mini, the
  USB-C tap, ADS1115, ADXL345 (GY-291), INA219, a USB-C PD trigger and a
  mini buck DC-DC with EN. Footprints and symbols are generated from one
  spec per module (`tools/gen_all.py`, `--check` in CI); geometry comes from
  maker drawings, maker 3D models and photos, each spec naming its source
  and accuracy. MIT, as the rest of the tree. KiCad 10.0.7 or newer opens
  it; 10.0.3 shows the symbol library empty without an error message, and
  the versions between are not tested.
- The register models of servos by Hitec, in `protocols/hitec/hitec_reg.c`:
  the classic EEPROM cells (HS-5xxx, HS-7xxx) and the D series registers
  as one 256-byte image, a parameter table of 34 parameters with the
  registers or cells, encoding, edit limits, layouts and source of each,
  the HFP-30's encodings for the D series and the HPP-21 Plus's for
  classic servos, a stored value that fits no encoding shown raw and
  replaced only by a value of the table on an edit, model identification from register 0x00 or the name cells, and
  write plans: the classic balance in 0x1C after every setting of cells
  up to 0x1B, the D series registers per setting, then save and reboot
  ([Register model](protocols/hitec/README.md#register-model)).
- The session for servos by Hitec, in `protocols/hitec/hitec_session.c`:
  a state machine that hands out steps (a transaction, a supply cycle with
  a listen, a wait) and takes their results. The classic entry cycles the
  supply, answers the servo's `+` and sends `67 00 00 99`; the D series
  entry waits 1000ms after the supply comes on and reads the model. Reads
  of the full set or of any set of addresses with 3 tries each, write
  plans with the classic balance after each setting and the D series
  save, 100ms, reboot and 1000ms, a read-back against the draft, leave,
  abort at every step, and gaps of 2ms (classic) and 20ms (D series) on a
  32-bit microsecond or millisecond clock
  ([Session](protocols/hitec/README.md#session)).
- The panel's link half for servos by Hitec, in
  `shared/bench/hitec_link.c`: one session step (SEND, LISTEN, LEVEL or
  POWER) turned into frames of the HITEC page (0x34) and the page's answer
  into the step's result, and OPEN, CLEAR and CLOSE, the last for any port
  the page holds. The staged registers in 5 frames, the command with `SEQ`,
  check and key, 3 tries of a command whose answer is lost, the page's
  `SEQ` deciding whether a command sent without an answer was taken, a
  read of registers 0 to 15 every 5ms while a request runs, ABORT, the
  25,000ms limit, at most 4 exchanges a pass, and a readout of the held
  port, its flags and pin and whether this module opened it. The servo
  model of the page suites moves to `test/host/hitec_sim.h` and gains the
  classic entry
  ([The panel's link half](docs/LinkHitec.md#the-panels-link-half)).
- The programmer for servos by Hitec on SERVO > PROGRAM, row
  `Hitec servos`: a SERIES row (D SERIES or CLASSIC, kept in the settings
  as SET_HITEC_SERIES), CONNECT with the entry of either series and a read
  of the full set (21 D series registers or 100 classic cells), the model
  identified, MOTION, TRAVEL, PROTECT and INFO with every value decoded and
  its stored value beside it, READ ALL, LEAVE by a 2s hold, CLEAR after a
  switch to SAFE at the bench, and RELEASE PORT by a 2s hold for a port the
  HITEC page holds for another session, after which the switch to ARMED
  clears the IOmcu's latched failsafe. CONNECT is refused, with nothing
  sent, on an ARMED bench, with STOP latched, with the tester on the
  standard outputs, with no pin, before the IOmcu holds the D series
  receive mode, for a classic servo without a PD mini and above the SUPPLY
  limits. While a programmer holds a port, KST or Hitec, ARM, the supply's
  set points and ON, MOTOR & ESC's TARGET row and ESC STICK's run are
  locked, and a press on a locked supply control says why in the alert
  band ([Servo programmer for Hitec servos](docs/HitecProgrammer.md)).
- Writing to servos by Hitec on SERVO > PROGRAM: every writable value of
  both series edited in a draft on the panel (a list of up to 6 entries or
  the keypad, with the range and step of `hitec_reg.c`), CHECK THIS CHANGE
  by a 2s hold for 7 soft rules, ENABLE WRITE TO SERVO by a 2s hold (off at
  every screen entry, CONNECT, LEAVE, STOP, link loss and unverified
  write), WRITE n VALUES by a 2s hold with the changed values listed, and
  the write with its read-back. The values before a write are recorded
  first, on the card in `BENCH/HITEC/CONF/HITEC.TXT` or in RAM without a
  card; the next full read compares the servo with the record, and
  RESTORE writes the values back or discards the record. REPAIR CHECKSUM
  under MORE writes the classic balance in cell 0x1C alone. The file
  manager shows `HITEC.TXT` and `HITEC.NEW` as LOCKED
  ([Writing](docs/HitecProgrammer.md#writing)).
- Servo files, backups, RESTORE and FACTORY DEFAULT for servos by Hitec
  on SERVO > PROGRAM. FILES, in the SERIES row's place while the port is
  held, lists the servo files in `BENCH/HITEC/CONF` 5 a page with each
  file's model, saves the servo as read under a proposed name (`HITEC001`
  to `HITEC999`) or one typed on the text keyboard, and loads a file's
  editable values, raw values included, into the draft; a file of the
  other series or layout, a damaged or hand-edited file is refused, and
  one of another model or past a soft rule opens CHECK THIS FILE. The file
  text is `RCBENCH HITEC 1` with series, model, the read set, a `backup=`
  line and a CRC-16 (cyclic redundancy check). The first write of a
  session saves the servo as found to a backup file first and sends
  nothing when the card refuses it or does not answer in 5000ms; without
  a card the backup stays in RAM. RESTORE writes the session's backup back, every writable address
  included. MORE > FACTORY DEFAULT writes a classic servo's cells 0x00 to
  0x23 from its factory cells 0x30 to 0x53, as the HPP-21 Plus does; the D
  series has none. `shared/logfile/servo_store.c` holds the folder's
  names, proposed names, saves, lists and loads for a file-name stem
  ([Servo files](docs/HitecProgrammer.md#servo-files)).
- A backup file of the Hitec servo read loads every address a write sends,
  the cells outside the settings included: cell 0x22, RESOLUTION, which a
  FACTORY DEFAULT changes and no edit reaches, comes back from the backup
  file saved before it, after LEAVE and a power cycle. `backup=1` marks the
  automatic backup file and a save of the servo as the session found it,
  before the first write; every other save carries `backup=0`. A file
  without the line counts as a backup when its name is `HITEC001` to
  `HITEC999`. The file is of the servo read when series and layout match
  and, for a classic servo, the name cells 0x60 to 0x6F, the date cells
  0x70 to 0x73, the serial cells 0x80 to 0x87 and the version; for the D
  series, the model in register 0x00. CHECK THIS FILE names the count,
  `Stored values outside the settings loaded too: 1.`, and WRITE n VALUES
  counts those cells. A D series file is 149 bytes, the longest classic
  file 290 bytes, of at most 320
  ([Loading a backup file](docs/HitecProgrammer.md#loading-a-backup-file)).

### Changed

- The KST and Chaservo programmer cycles the servo's supply: with a PD
  mini's output on, CONNECT switches it off for 1s, on, and sends the sync
  1s later; LEAVE after a write, a restore or a pairing release switches
  it off for 1s and on before PWM. Without a PD mini the line under the
  state asks for the supply off and on and CONNECT 1s later, the sync
  250ms after the tap, and a write and LEAVE say that the values act after
  the supply is switched off and on. A Chaservo entered programming mode
  from a power-up only and acted on a written value from the next one
  ([The power cycle](docs/ServoProgrammer.md#the-power-cycle)).
- The KST and Chaservo programmer's SERVO tab has a TYPE row where the
  operator sets V6 or V8. Until then, the type suggested by 20k_sel appears
  as `V6?`. A
  save writes the type set, a load is held to it, and a file tapped with
  no type set asks for it first. The LOCKED tab shows 20k_sel as 20K SEL,
  ON or OFF. The tab's rows are SERVO and TYPE, FILES and MORE, ENABLE
  WRITE TO SERVO, RESTORE and WRITE n VALUES
  ([The servo type](docs/ServoProgrammer.md#the-servo-type)).
- Servo files are format 2: the type line states the operator's type and
  may be absent; 20k_sel is a register like any other. Format-1 files
  load, as files that state no type
  ([Servo type](protocols/kst/README.md#servo-type)).
- `KST_PORT_RAIL_OFF_MS` is 1000ms, from 2000ms: a supply cycle of the
  programming port keeps the supply off for 1s.
- A limit run on the programming port without a PD mini writes nothing:
  SEARCH + PROGRAM and SERVO PULSES at 1000-2000 are not offered and the
  card says `PROGRAMMING: NO PD MINI TO SWITCH THE SERVO OFF AND ON`. The
  report's servo line names 20k_sel in place of a type.
- `Servo not in programming mode. Tap LEAVE, then CONNECT.`: the advice
  names the control the state shows.
- FILES' footer runs as LOGS' does: RESCAN at the left, 140 x 52px, then
  COPY, MOVE, RENAME, DELETE, NEW and INFO, and OPEN at the right margin,
  118 x 52px each, 6px apart. One enum (`fs_foot_t`) orders the buttons
  for the drawing and the touch test alike.
- FILES' RESCAN reads each pane again at the page it shows, from the
  page's first entry, and keeps the pane's place: the top row's entry
  stays on top, the selection stays on its entry, and a selected entry gone
  from the card, or moved to another page, leaves nothing selected, as
  after a DELETE, since MOVE and RENAME act on the selection without a
  question. A page that holds fewer rows shows its last 6
  ([RESCAN](docs/Screens.md#rescan)).
- LOGS' file list shows each file's date between its name and its size:
  the modification time the card holds, as FILES INFO shows it, in the
  zone of SETUP > PANEL's Time zone, `2026-10-26 09:41`, in a column of
  160px. A file stamped in 1980, an unset clock's, or with no stamp leaves
  the column empty. The card's directory read carries the FAT (File
  Allocation Table) stamp of each entry (`storage_entry_t.stamp`), so the
  list takes no extra lookup per file. The size box is 100px, and a name
  of more than 60 characters shows its first 58 and `..`
  ([Logs](docs/Screens.md#logs)).
- The panel names a pin `GPIO 13` on every screen, alert and report, as
  SETUP's pin rows do, in place of `GP13`: OUTPUTS' grid and clash lines
  (`SLICE OF GPIO 13`, `GPIO 28: SHARES PWM SLICE WITH PROG PORT GPIO 13`),
  PICK A PIN's PINS and IN USE tables, the TARGET rows of SERVO and MOTOR
  & ESC (`SERVO PWM GPIO 2`, `PROG PORT 1 GPIO 13`), the servo programmer,
  SUPPLY's header (`PD MINI TX GPIO 12 RX GPIO 13`), the sensor and phase
  tap alerts and the limit run's report line `Output:`. One function,
  `ui_pin_name()`, writes the name; a text table entry writes `GPIO %u`.
  OUTPUTS and PICK A PIN draw the name in the 16 x 28 face (112px for
  `GPIO 28`), SUPPLY draws its set point range in the 8 x 16 face, and a
  lone DShot programming port reads `DSHOT300 PORT 2 GPIO 14` in MOTOR &
  ESC's 25-character TARGET box. A TARGET row holds fewer pins before
  `+N`: `SERVO PWM GPIO 2 +2` for three pins.
- Link protocol 4.29: the HITEC page holds the SUPPLY page from the OPEN
  that takes a port to the CLOSE that gives it back, a stopped port
  included, as the KST page holds it out of PWM. SUPPLY sets FLAGS bit 11
  and refuses every write of OUTPUT, SET_MV and SET_MA but an OFF or a
  repeat of the set points in force; POWER switches the supply as staged.
  CLOSE, an ABORT or a stop in STOPPING, an OPEN that ends `NO_LINE` and a
  restart of the IOmcu end the hold. An IOmcu of 4.23 to 4.28 holds SUPPLY
  while a POWER runs only; the panel reads bit 11 from either and writes
  nothing differently
  ([The supply while a port is held](docs/LinkHitec.md#the-supply-while-a-port-is-held)).
- The Hitec programmer's classic texts name a servo's memory addresses
  stored values (`gespeicherte Werte`), as the RESTORE page does, in place
  of cells: `Checksum of stored values 0x00-0x1C is wrong.`, `Writes stored
  value 0x1C: 0x5F -> 0x5E. Stored values 0x00-0x1C then sum to 0.`, the
  interrupted-write lines and FACTORY DEFAULT's lines. A wrong checksum
  says that the servo may ignore PWM (pulse-width modulation) and draw
  current up to the supply limit: one HS-7955TG with a wrong checksum drew
  0.88 to 0.89A under ARM and SWEEP at the PD mini's 1.00A limit, the
  supply falling to 4.0 to 4.2V, and 0.12 to 0.28A with a correct one
  (measured once). REPAIR CHECKSUM tapped while the record of an
  interrupted write stands says `Writes and REPAIR CHECKSUM wait for the
  record of an interrupted write: restore or discard it under RESTORE.`
  ([REPAIR CHECKSUM](docs/HitecProgrammer.md#repair-checksum)).
- The SERVO test report's step table fits the log viewer's row of 92
  characters: currents in whole mA, 6 characters at most, `--` for a
  current that is not a number or beyond 99.999A; the heading in two lines
  with each word right-aligned to its column; `(cut short)` and
  `NOT MEASURABLE` on a line under the step. The heading reads
  `RESULTS PER STEP (currents in mA, times in ms)`. The German encoder
  heading starts each word at the English column
  ([Files](docs/Servo.md#files)).
- The BROWN-OUT result names what is measured: `Movement seen at every
  step down to 4.80V; lower not tested.`, `Movement seen at 5.00V; no
  movement seen at 4.80V.`, and the rule line defines `Movement seen` as a
  reading of a move more than Thresh from the level before it.
- The console's link report diagnoses the counts since the previous
  report, in place of the totals since start-up. It runs every 60s while
  the link is up and every 5s while it is down. A burst of late answers no
  longer keeps it at `LINK answers arrive too late` for the rest of the
  run: a healthy window reads `link healthy` at the next report. A new
  line, `last 60s  polls ... replies ... timeouts ...`, gives the window's
  counts; the other lines give the totals. A window of under 4 polls says
  `link healthy`. An IOmcu that restarts and counts past its previous
  figure before the next report gives a window count short by that figure
  ([Link report](docs/Bringup.md#link-report)).
- The docs, the READMEs, `STATUS.md`, the test bench notes and the
  configurator (pad names, the IOmcu wiring drawing in English and German,
  the setup list, the help texts and the PDF export) name the IOmcu's pins
  `GPIO 13`, as the panel does. The Osoyoo breakout drawing keeps the
  board's print, `GP2`, and a text that names its strip gives it once:
  `GPIO 2 (print GP2)`. The configurator's 81 repository anchors quote the
  docs at `v0.23.1`.
- CI runs every job of `ci.yml`, `docs.yml`, `mutation.yml`, `pages.yml`
  and `release.yml` on `ubuntu-24.04` in place of `ubuntu-latest`, which
  resolves to Ubuntu 26.04 since 2026-10-26. On 26.04 four checks fail on
  code this release does not change: a gcc `-Werror=format-truncation` in
  a host test, a clang-tidy finding in another, the IOmcu stack figures and
  the web help's screenshots.
- The ESP32-P4 panel's code carries Doxygen comments (`@brief`, `@param`,
  `@return`, `/**< */` on members); the X-macro tables over `ui_text.def`
  sit in `@cond X_MACRO`. The baseline of `tools/doc_check.py` loses 1,521
  entries. No executable token changes.

### Removed

- The modelled parameter table for Hitec D-series servos in
  `shared/ui/prog_models.c` and its texts: the Hitec programmer shows the
  register model of `protocols/hitec/hitec_reg.c`.

### Fixed

- A press on the disabled ARM on SERVO or MOTOR & ESC while a programmer
  holds a port shows `Cannot switch to ARMED: a port is in use by the servo
  programmer.` in the alert band.
- The Hitec programmer with STOP latched offers no CLEAR: the foot line
  says `Stopped. The pin is released. LEAVE, then switch to ARMED once to
  clear the STOP.`, as the state line does.
- The Hitec line's answer to the first byte of a LISTEN is 10 bit times:
  start bit, 8 data bits, stop bit. The receiver waits for the next start
  bit from the end of the answer's stop bit, so a byte the servo starts
  right after the answer is received. The PIO (programmable input/output)
  program drops the 6 released bit times at the front of the answer word
  with `out null, 12` and is 30 words long.
- A Hitec transaction that the driver ends 1ms past its longest time
  keeps every byte the state machine pushed before the end: the machine
  is stopped and the receive channel takes the words still in the FIFO
  (first in, first out) before the bytes are counted and the machine
  restarts.
- The KST programmer checks the write's gate again when the card has taken
  the servo's file and when it has taken the write's record, before a
  frame goes to the servo: the port in programming mode on the write's
  port with no operation running, no STOP, the bench not ARMED and ENABLE
  WRITE TO SERVO on. A switch turned off while the card writes, or a port
  that reads PWM by then, ends the write with nothing sent, clears its
  record on the card and keeps the pending values, with the refusal's line
  (`kst_prog_held_gate()`, [Writing](docs/ServoProgrammer.md#writing)).
- A new build's first start logs `kept: ...` or `kept at the 30s bound
  ...` only after the start check has kept it (`FW_BOOT_UPDATED`). A check
  that does not keep it logs `not kept: otadata not written; the next
  start goes back to the build before`. A `RCBENCH_TRIAL_CRASH` build
  aborts before the check and before any `kept` line.

## 0.23.0 - 2026-10-25

0.23.0 is a testing release. Its minor number, 23, is odd. GitHub
publishes it as a pre-release and does not mark it as latest. It is the first
release for the ESP32-P4 panel, the 7-inch ESP32-P4 display board from
Waveshare (ESP32-P4-WIFI6-Touch-LCD-7B, chip revision 3.2, 1024 x 600
pixels). 0.22 is the last release line for the ESP32-S3 panel and 0.22.1
its last release: an ESP32-S3 panel is offered 0.22.x patch releases only,
and no 0.23.0 or later release. The IO board and the CAN (Controller Area
Network) link are as in 0.22.1; the IOmcu image adds the reset-cause report
listed below, and the link protocol stays 4.28.

A new bench loads 0.23.0 over USB (Universal Serial Bus) as
[First run, §1](docs/FirstRun.md#1-flash-both-boards) describes: the IOmcu
with `rcbench-iomcu-install.uf2`, the panel with `rcbench-panel-p4-v0.23.0.zip`
and `esptool.py --chip esp32p4`. A later release reaches an ESP32-P4 panel
over Wi-Fi: CHECK FOR UPDATES with RELEASES: STABLE reads `releases/latest`,
which names 0.22.1 until a stable release for the ESP32-P4 panel exists, so
it reads `Up to date. Panel version: 0.23.0.`; with RELEASES: TESTING it reads the 10 newest
releases. At link-up the panel offers to update the IOmcu over CAN when the
IOmcu runs another build. The USB-C socket for flashing and the procedure for entering download
mode are not documented for this release.

### Added

- PICK A PIN draws a cat: one of 8 drawings (3 sitting, 1 with a paw
  raised, 2 asleep, 1 looking over an edge, 1 loaf), picked at random on
  each visit among those whose spot, bottom left or bottom right, has no
  row, key or list within 4px. It is drawn with the screen's static parts,
  so a frame that repaints nothing draws nothing for it, and it takes no
  taps. `tools/gen_cats.py` draws the cats and writes them as run-length
  encoded RGB565 (red, green, blue in 5, 6 and 5 bits) with 4-bit alpha,
  117579 bytes for the 8; CI (continuous integration) checks the table
  with `--check` ([Screens](docs/Screens.md)).
- The panel sets its clock by NTP (Network Time Protocol). Each join of
  the home network, the release check at start included, asks
  `pool.ntp.org` once, for at most 30000ms, and logs
  `ntp: pool.ntp.org set 2026-10-24 14:03:12 UTC, offset +...s from the old
  clock`. A join that ends before the answer, the release check's own end
  included, keeps the radio up for it, 30000ms from the request at most;
  ARM, STOP, the supply, a log run, an install and a failed radio take it
  down at once. SETUP > PANEL has a Time zone row: UTC, LONDON, BERLIN, HELSINKI,
  NEW YORK, CHICAGO, DENVER, LOS ANGELES, TOKYO and SYDNEY, BERLIN by
  default, with daylight saving. File stamps, FILES INFO, the Wi-Fi page and
  the ZIP file use it. The board has no RTC (real-time clock) chip: the
  clock starts unset at each power-on, and a software restart keeps it. A
  1980 stamp, an unset clock's, reads `not known` on FILES INFO and leaves
  the Wi-Fi page's time cell empty
  ([Building](docs/Building.md#the-panels-clock)).
- The panel's RTC timer, which keeps the clock across a software restart,
  counts the board's 32.768kHz crystal Y3 instead of the internal RC
  oscillator. The crystal's drift is at most about 30ppm, measured over
  65min; the RC's is not a fixed figure (584ppm over 2h04min in one run,
  under 15ppm over 1h51min in another). A crystal that does not
  start leaves the panel on the RC. Each start logs the slow clock, e.g.
  `clock: rtc slow clock 32k crystal, 32768.012Hz calibrated`
  ([Building](docs/Building.md#the-rtc-slow-clock)).
- A SERVO run's log, `SERVOnnn.CSV`, has `pulse (us)` and `angle (deg)`
  before `source`: the pulse COMMANDED shows and the AS5600 angle MEASURED
  shows, empty without one. While an INA3221 channel is the servo rail's
  meter, `voltage`, `current` and `power` are its newest 50ms window's,
  otherwise the supply's. A MOTOR run's header and rows stay as they are.
  LOGS reads up to 25 columns, the fullest SERVO file, and opens a SERVO
  file with `pulse`, `angle`, `current` and `voltage` chosen.

- The IOmcu says why it last started. A console line at start-up and every
  3s names the cause and carries every raw value it was read from:
  `reset FLASH_UPDATE (chip_reset 0x00010000 reason 0x1 boot ... params ...
  scratch ...)`, from POWMAN CHIP_RESET, WATCHDOG REASON, the boot ROM's
  boot word and reboot parameters, and WATCHDOG SCRATCH2 and SCRATCH3. The
  words are POR, BOR, RUN_PIN, GLITCH, DEBUGGER, POWER_DOWN, FLASH_UPDATE,
  RAM_IMAGE, BOOTSEL_REBOOT, SW_RESET, WATCHDOG and UNKNOWN
  ([Bring-up](docs/Bringup.md#why-the-iomcu-last-started)).
- A tap on a number's value opens the keypad on every row that sets a
  number: SETUP's PANEL, INTERFACES and SENSORS lists, ESC STICK's TIMING
  and BALANCE's blade count, beside the `-` and `+` keys, which stay. The
  keypad names the setting, its range and its unit and takes the step's
  digits after the point. OK sets the value through the call a step ends
  in, onto the nearer step, and SAVE keeps it as it keeps a step. A value
  outside the range keeps the keypad open and names the range in the
  warning colour. A value the step keys cannot reach also keeps it open, with the reason
  replacing the range until the next key: `0 or 5.0 to 1000.0mΩ` for
  a SENSORS shunt between 0 and 5.0mΩ, `0 or 10 to 32767mA` for a
  LIMIT row between 0 and 10mA, `Pins the bus takes: 0 4 6 14
  16 18 20 26` for a Sensor SDA pin the bus cannot have, listed from the
  check the row's keys use, and `The other PD mini pin holds this GPIO`.
  A shunt of 44.4mΩ from the 100.0 default is five keys, where `-`
  takes 556 steps.
- SERVO > SETTINGS > OUTPUT > TRIM opens a signed keypad: a `+/-` key
  between the point and OK, -200 to +200us, onto the 5us steps of `-` and
  `+`. Keypads of unsigned rows keep their keys where they were; a pin's
  -1, not set, is still set with `-`.
- A settings value with a step finer than 0.1 shows the step's digits after
  the point, and one with a step of 1 none: ESC STICK's Current limit reads
  1.25A where it read 1.2A, MOTOR & ESC's Internal R 18mΩ where it
  read 18.0.
- ESP32-P4 panel: Wi-Fi through the board's ESP32-C6 on SDIO (Secure
  Digital input/output) slot 1, CLK GPIO18, CMD GPIO19, D0 to D3 GPIO14 to
  GPIO17, the C6's enable on GPIO54, 4 bits at 40MHz. The `esp_wifi` calls
  of the WI-FI session, the release check and the download reach the C6
  through the managed components `esp_wifi_remote` 1.6.5 and `esp_hosted`
  2.13.0 (Apache-2.0; esp_hosted carries the protobuf-c runtime,
  BSD-2-Clause, in NOTICE), pinned in `firmware/panel/dependencies.lock`. The
  first Wi-Fi start logs the C6's firmware version. A C6 that does not
  answer at the first start, or an SDIO link that fails later, ends the
  session, holds the C6 in reset (GPIO54 low) and leaves Wi-Fi off until
  the next start; the panel does not restart for it. The card's mount
  starts SDMMC slot 0 before ESP-IDF's mount, so a slot 0 that does not
  start leaves the controller and the C6's link running. Every task created
  through `xTaskCreate()` or `xTaskCreatePinnedToCore()` without a core
  runs on core 0, so esp_hosted's 6 tasks at priority 23 stay off the
  control task's core; the console lists every task's core and priority at
  start-up.
- Four glyph tables for the 1024 x 600 panel: 10x20, 12x24 and 20x36 text
  faces and a 32x44 numeral face (20,400, 29,376, 73,440 and 38,016 bytes
  of flash), and the roles `UI_FONT_FINE` (8x16) and `UI_FONT_BODY`
  (12x24). Cap heights are 12, 15, 23 and 40px. The 32x44 numeral face
  cuts `#` (5px), `$` (16px), `(` (12px), `)` (12px), `,` (23px) and
  `/` (6px) at the cell edge; the three text faces cut nothing, which
  `gen_font.py --check` verifies. The screens draw with them (see Changed).
- The console names each SERVO test file as it opens and closes:
  `logging to .../ATEST004.TXT` when the report opens after the CSV,
  `.../ATEST004.CSV closed, 212 lines` or `... closed short: a write or the
  close failed, 212 lines sent` at its close, and the same for
  `LIMITnnn.TXT`. A test that gets no file logs `no test file in ... (take
  n); this test is not recorded`.
- ESP32-P4 panel: the frame cost and the stacks are modelled and held in
  CI. `tools/frame_cost.py` counts L2 cache-line fills under the P4's L1
  (64KiB, 2-way) and L2 (128KiB, 8-way) caches and holds 27 modes to
  ceilings; `tools/stack_check.py` decodes the P4's RISC-V code
  (`tools/stack_riscv.py`) and holds every panel task's deepest chain and
  1024 bytes to its stack. The console logs, with the build option
  `RCBENCH_PERF_LOG` (default ON), at most one line a frame: a rate line
  every 300 frames with fps, DRAW, WAIT, TURN and VSYNC, a window line with
  DRAW, WAIT and TURN as min/mean/max on the screen shown, the PSRAM probe
  at start-up, and every stack's high-water mark and the internal heap's
  lowest figure, the stacks scanned every 6th rate line on a SAFE bench
  with the supply off ([Performance](docs/Performance.md#on-the-board)).

- FILES, the SD card in two panes. SETUP's ninth tile, FOLDERS AND FILES,
  and a FILES key in LOGS' footer open it. Each pane is 500px wide, shows 6
  rows at a 48px pitch in pages of 48 entries and has a 56px scroll bar.
  The footer keys are OPEN, COPY, MOVE, RENAME, DELETE, NEW, INFO and
  RESCAN. An entry that starts with `.` or is longer than 63 bytes is
  counted as `+ n NOT LISTED`. A name takes 59 bytes at most.
  Writes run only while the bench is SAFE and no log file is open; a key
  the rule refuses is drawn dimmed, and a tap says why. A copy, move or
  delete runs on its own task (`cardjob`, priority 1, core 0, 6656 bytes of
  stack) in chunks of 16KiB. It stops before the next chunk on CANCEL, on a
  switch to ARMED and when a run starts logging, and it removes its `.NEW`
  part file. The bench's folders are FIXED, the servo programmer's record
  is LOCKED, a file the logger writes shows WRITING, and the fault log can
  be copied or deleted only with the IOmcu link up. After each copy the
  console logs the size, the time and the rate in kB/s. OPEN on a log CSV
  or a report in the three log folders opens it on LOGS; OPEN on any other
  file names where LOGS opens files. The text viewer and editor are not in
  this release. The message line is worded when it is drawn, so a result or
  refusal on it follows a change of the interface language.
- SETUP > PANEL has a Screen rotation row, NORMAL or 180°, NORMAL by
  default, after Contrast. A step applies on the next frame without a
  restart, and SAVE keeps it. The row is held while the bench is ARMED:
  it has no keys and the settings calls leave it. NORMAL draws into the
  frame buffer as before. 180° draws into two logical buffers in PSRAM
  (2 x 1,228,800 bytes, allocated at start-up in both settings) and
  copies what a frame changed, in rectangles of 16-row bands, at most 8
  per flip, into the frame buffer at the turned place with the PPA
  (pixel-processing accelerator). Touch turns with the picture; the touch
  injector's contacts stay in logical pixels. A flip has 50ms for its
  copies. A copy that times out or that the PPA refuses makes the flip
  copy the logical buffer unturned with the CPU; picture and touch both
  fall back to NORMAL until the next start, the stored setting stays 180°,
  and the band says `Screen rotation 180° failed. NORMAL until restart.`.
  The PPA's copy time on the board is not measured; the console's
  300-frame line carries `TURN <n> us`, the last flip's copy time. The
  build copies ESP-IDF's `esp_driver_ppa` with the change that Espressif's
  `esp_lvgl_adapter` 0.6.4 ships for the PPA hang DIG-734.
- The touch injector (`testbench/touch-injector`) runs up to 5 contacts
  at once, as the GT911 reports them: a frame carries every contact that
  is down, lowest ID first. `tap`, `hold` and `swipe` take `id=N` (0 to
  15), `release` takes it, `contacts` lists the contacts, and a sixth
  contact answers `err full`. A command without `id=` drives contact 0 and
  its reply is word for word as before; `ping` still reports protocol 1.
  The station can press DISARM or STOP with a second contact while a drag
  is under way.
- The console says when the rotary knob's MT6701 first answers a poll and
  when it stops: `knob: found at 0x06 on I2C1 (GPIO30/31)` and `knob:
  lost at 0x06 on I2C1 (GPIO30/31)`. One line per change; a panel without a
  knob prints nothing.
- The release workflow names the panel's assets `rcbench-panel-p4-<tag>.zip`
  and `rcbench-panel-p4-<tag>.bin`, and `SHA256SUMS` lists them. The update
  check of an ESP32-P4 panel looks for `rcbench-panel-p4-vX.Y.Z.bin`
  (`shared/fwupdate/fw_release.c`), so an ESP32-S3 panel, whose assets carry
  no `p4`, finds no entry for 0.23.0. The ESP32-P4 panel's release line is
  not capped: a check on STABLE or TESTING offers any release newer than the
  running build (`FW_REL_LINE_CAPPED` 0); the ESP32-S3 panel's line stays
  at 0.22.x.
- The panel stops the bench when its render loop stands still. While the
  bench is ARMED or the supply output is on, a render loop that completes
  no pass for 1000ms (`FRAME_WATCH_MS`) is answered as a STOP: the
  heartbeat drops, the IOmcu fails safe within 150ms and the supply output
  goes off. The alert reads `Screen stopped updating for 1s. Switched to
  SAFE, output off.` (`Bildschirm 1s ohne Aktualisierung. Auf SAFE
  geschaltet, Ausgang aus.`). A SAFE bench with the supply off is never
  stopped. Current limits: one card read of 1000ms or more on LOGS while a
  programming port holds the supply on, and the servo programmer's card
  look while its session holds the supply on, stop the bench; a display that
  sends no frame-done event makes each flip wait 200ms and does not trip
  the watch ([Safety](docs/Safety.md)).

### Fixed

- LOGS lists every report: `ATESTnnn.TXT` beside its `ATESTnnn.CSV`, which
  it left off its list, now stands as a row of its own after the run's CSV
  and opens as text. FILES' OPEN on a file its list labels REPORT
  (BERICHT) in ROOT, USER or BENCH opens it in LOGS on that tab, where it
  refused `ATESTnnn.TXT` beside its CSV with `LOGS opens .csv files and
  reports in ROOT, USER and BENCH.` Both take one rule
  (`log_select_lists()`), the one FILES labels a report by. A file the
  logger still writes greys OPEN and reads `ATEST012.TXT is being written.`;
  a file gone since FILES listed it reads
  `LIMIT013.TXT is not on the card. Tap RESCAN.` The panel walks a folder
  once a page; the second walk and its 1,750 bytes of PSRAM are gone.
- The `wifi_ctl` task, which stops the radio and logs the NTP result,
  runs on a stack of 6912 bytes instead of 5120. Its deepest call chain,
  3744 bytes through `snprintf()`, left 352 bytes above the 1024-byte
  margin and now leaves 2144. The 1792 bytes come from internal RAM
  ([Performance](docs/Performance.md#stacks)).
- In the light theme a button that takes no press drew as a dark slab,
  darker than the enabled buttons beside it. A disabled button now takes
  the theme's ground colour with a dim edge and a faint label in both
  themes. The overview's `rcbench` mark was near-black on a near-black
  box in the light theme; its text now takes the panel colour on a dark
  fill.
- UPDATES without a home network said `No home network saved.` and the
  line under it twice, once in the status lines and once as the check's
  result. The result is left out while the status lines say it.
- RECEIVER drew CH17 and CH18 as buttons that took no tap. They are lamps
  now: a pill whose dot lights while the channel is set.
- A host Release build (`-DCMAKE_BUILD_TYPE=Release`) stopped on -Werror
  warnings that the Debug build does not raise: a buffer of 8 bytes for
  `+%u` on MOTOR & ESC's TARGET, and four host tests. It builds and passes.
- LOGS formats its footer message when drawing it, so changing SET_LANGUAGE
  also translates a message already displayed: a refused open or delete,
  a deleted file's name or the reader's verdict on a file.

- A new panel build's first start is kept once the panel works as a whole:
  the card tried, the settings loaded, the control and logger tasks one
  pass each, a whole frame on the display and a screen loop tick after it,
  or 30s after the start once the screen loop ticks. The IOmcu is not
  waited for. A panic or reset before that goes back to the build before
  it. A build accepted after only display and touch checks could fail later,
  restart indefinitely and require USB (Universal Serial Bus) recovery
  ([Screens: PANEL UPDATE](docs/Screens.md#installing-panel-update)).

- A glass GT911 that latches I2C (Inter-Integrated Circuit) address 0x14
  at its reset is read as the glass, with both axes mirrored and the 180°
  turn, and no longer as the touch injector through its unmirrored map,
  which landed every touch point-reflected: STOP missed, and a finger on
  the reflected point of ARM held ARM. The panel tells the injector by its
  product ID `9INJ`, which no Goodix controller reports, not by its
  address. Beside a glass at 0x5D, a GT911 at 0x14 without it is not read.
  The touch injector reports `9INJ` and its `ping` reply ends with
  `id=9INJ`; an injector image without it has to be flashed again
  ([touch injector](testbench/touch-injector/README.md)).

- A line on OUTPUTS and PICK A PIN no longer ends with a number alone on
  the next line: `SERVO TESTER DRIVES PROG PORT 1` broke before its `1` at
  30 cells, and now breaks before `PORT 1`. A word of digits alone goes
  down with the word before it.

- STOP and DISARM on MOTOR & ESC and on SERVO act on the press, not on the
  release. On the panel a STOP held 600ms stopped the pulses 0.62s after
  the press, at the lift, and a DISARM held 600ms 0.618s after it. The
  control task's own STOP test and the router's both act at the press; a
  press on DISARM takes no hold, so a finger left on it arms nothing. ARM
  stays a 2s hold.
- A press handled by the router -- on the band, STOP, the home tag, a chip
  or the alert band -- ends another finger's dial or slider drag, as a
  press on the screen does. A STOP pressed during a SERVO dial
  drag let the pulse follow the drag for the whole press.
- The SERVO dial's drag filter stops where it is when a press, a release
  at the band's edge or a touch loss ends the drag, and at every command
  other than its own and a restated position, the knob's included when it
  comes to the filter's last pulse.
- ESP32-P4 panel: the .bss that `firmware/panel/main/psram_bss.lf` names
  is in PSRAM (pseudo-static random-access memory): 29 objects, 166,472
  bytes of `.ext_ram.bss`; internal .bss is 29,408 bytes instead of
  195,880. The fragment
  defines its own scheme, `rcbench_extram_bss`: the `extram_bss` scheme it
  named is defined only in `esp_wifi`'s fragment, which the P4 build does
  not include, and ldgen skipped the mappings without a message. CI fails
  through `tools/psram_bss.py` when a named object keeps .bss in internal
  RAM.
- WI-FI > CHOOSE HOME NETWORK: a failed scan no longer reads as an empty
  list. A scan session starts one scan, however often the station's start
  is reported: esp_hosted 2.13.0 sends it from `req_wifi_start()` and from
  its event handler, and a second `esp_wifi_scan_start()` replaces the
  first, which then reports done with nothing found. Each scan has a token
  that the refusal, the done report and the retry carry: a callback from a completed scan
  cannot affect a session started after it. At the
  radio's stop the worker waits, 2000ms at most (`DRAIN_MS`), until the
  event loop has handled the radio's last events, so a done report of a
  radio taken down is never read as the next radio's. A failed
  scan, a list that cannot be read and a read that does not hold what the
  report counts (or a full buffer of 24) run the scan again, 3 scans at
  most (`WA_SCAN_TRIES`) within the 10s; then the list's place says
  `Wi-Fi could not start.` instead of `No WPA2 or WPA3 network found.`, as
  it does for a scan the radio refuses. The console logs each scan's start,
  its done report (status, counted, read, listed, left off) and an ignored
  report.
- A SERVO run's log, `SERVOnnn.CSV`, carries the supply's figures in
  `voltage`, `current`, `power`, `charge` and `energy`: the PD mini's last
  reading at each row, current to 0.001A, and charge and energy counted
  from those readings since the switch to ARMED. These cells were empty on
  a bench without an ESC or an INA228. The header and a MOTOR run's rows
  stay as they are.

- Taking the radio down no longer waits for a name lookup that has not
  answered. `radio_down()` gives the GitHub fetch task 1.5s
  (`FETCH_GRACE_MS`), then stops the station, destroys the interface and
  sets the radio down; the 20s wait for the task (`FETCH_EXIT_MS`) is gone.
  While the task lives no fetch job starts (BUSY), and a WI-FI session does
  not wait for it; its late report is dropped by the job's generation.
  With the first DNS (Domain Name System) server not answering, an ARM
  during the release check at start left a WI-FI JOIN tapped then waiting
  13.9s; the station dropped 1.55s after the ARM on the bench. Not
  measured on the board with this build. lwIP tries a first DNS server at
  0s, 1s, 2s and 4s and the next at 7s, so a first server that does not
  answer delays each name lookup after a join by about 7s;
  `DNS_MAX_RETRIES` and `DNS_TMR_INTERVAL` are not in ESP-IDF v5.5.5's
  Kconfig and stay at lwIP's defaults. The console logs one line per join
  with the servers the interface holds: `wifi: dns <first>, <second>`.
- UPDATES: a job ended or refused for the WI-FI screen shows no result line
  once the radio is off and nothing asks for it, so `Stopped: the WI-FI
  screen is using Wi-Fi.` no longer stays after the WI-FI session ended.
- The panel's web page refuses requests that come from another site. The
  Host header has to name the panel (`rcbench-XXXX.local`, the bare name
  or the IPv4 address the connection came in on), otherwise the answer is
  421. POST /code and POST /update need an `Origin`, or without one a
  `Referer`, of `http://` plus such a host, otherwise 403; POST /update
  also needs `X-Rcbench-Upload: 1`. A refused POST to /code does not count
  toward the 16 wrong codes. A /code body over 95 bytes gets 413. The
  Cookie header is read up to 1025 bytes. The SHA-256 check of an uploaded
  image runs outside the lock the page's other requests take. Receive and
  send time-outs are 5s; an upload ends after 30s without data. Three
  limits on the home network stay and are listed in `SECURITY.md`: NTP
  answers are not checked, mDNS (multicast DNS) answers unicast queries
  from any source, and a slow request head holds the single server task.
- The web page's listing of the card reads each folder once per pass
  through FatFs's directory handle instead of one `f_stat()` per entry,
  and stops at once on an abort. On the host model, 1000 files in one
  folder cost 4,012 directory records instead of 2,006,020. The time on
  the panel is not measured; the station measured 25.9s for a 168-row
  listing before the change.
- FILES' COPY and DELETE refuse `RCBENCH.LOG` and `RCBENCH.OLD` as busy
  while the fault log has a line waiting or being written; OPEN still
  works and RENAME stays refused.
- SERVO > TEST names the running test as the reason: START LIMIT RUN reads
  `AUTOMATIC TEST IS RUNNING` (`AUTOMATISCHER TEST LÄUFT`) while the
  automatic test runs, and START TEST reads `LIMIT RUN IS RUNNING`
  (`ENDLAGENLAUF LÄUFT`) during a limit run. `LAST REPORT STILL WRITING`
  stays for a report that is being written.
- MOTOR & ESC with TARGET `NO MOTOR PIN`: ARM is drawn dimmed and takes no
  press; a tap says `Cannot switch to ARMED: no motor pin. Choose a TARGET
  on OUTPUTS.` (`ARMED gesperrt: kein Motor-Pin. Unter OUTPUTS ein ZIEL
  wählen.`). DISARM stays live. A hold under way when the pin goes ends
  without arming.
- The mode line of a limit run report says that no search ran if the run
  ended before its first search.
- INTERFACES, Tap pin offers the pins of the RP2350-CAN module that are
  brought out and not reserved: 0, 1, 2, 4 to 7 and 13 to 22, without the
  ADC (analog-to-digital converter) pins GP26 to GP29. GP23, which the
  module does not bring out, is gone. A stored pin outside the set becomes
  the default 22; the keypad refuses a typed one and lists the pins
  (`Pins the tap takes: %s`, `Pins, die der Abgriff nimmt: %s`).

### Changed

- The ARMED chip in the band draws the dark text of the buttons on bright
  fills: 5.45:1 in the dark theme (3.51:1 before), 4.94:1 in the light one
  (4.67:1 before).
- The help pages name the IOmcu release where they named a link protocol
  number: `older than 0.18.0`, not `older than protocol 4.18`.
- Release images are built with `RCBENCH_PERF_LOG=OFF`: the panel prints no
  rate, window, PSRAM probe, stack or heap lines. The CI build, the bench
  builds and a local `idf.py build` keep the option ON. `release.yml` and
  `ci.yml` run `tools/check_perf_log.py`, which fails when a release image
  holds the start-up probe's text, the stack scan's text or `scan_stacks`
  ([Performance](docs/Performance.md#on-the-board)).
- CI keeps cppcheck's build directory between runs, so cppcheck re-reads
  only the files whose content or included files changed. cppcheck runs in
  a job of its own, `cppcheck`, beside `Lint and static analysis`, which
  runs clang-tidy over every file on every run.
  `test/host/render_screen.c` poses the views of each screen group in a
  function of its own; cppcheck's exhaustive check of the file takes 144s
  instead of 673s on one core of an AMD EPYC 7402P.
- An IOmcu too old for a page is named by the first release whose IOmcu
  speaks it, the number UPDATES shows, not by the link protocol: `IOMCU
  OLDER THAN 0.22.0: SERVO PWM ONLY` instead of `4.26`, `Update the IOmcu
  to version 0.17.0 or later.` instead of `4.13`. Protocol 4.6 is 0.13.0,
  4.9 0.15.0, 4.11 0.16.0, 4.13 and 4.15 0.17.0, 4.23 0.21.1, 4.24 to 4.27
  0.22.0; 13 texts in English and German.
- Every hold names its time in one pattern: `HOLD 2s TO ...`, in German
  `2s HALTEN ZUM ...`. The KST programmer's holds, HOLD 2s TO APPLY, ESC
  STICK's HOLD 2s TO RUN, UPDATES' `HOLD 2s TO DOWNLOAD & INSTALL` and
  `HOLD 2s TO UPDATE THE IOMCU`, WI-FI's `HOLD 2s TO INSTALL` and OUTPUTS'
  `HOLD 2s TO CLEAR ALL PIN ASSIGNMENTS` follow the BUSFAULT and SERVO
  holds.
- German texts that were English outside the text table: the pin holders
  on OUTPUTS and PICK A PIN (`HEARTBEAT`, `BELEGT` for in use), RECEIVER's
  `ENDBYTE FALSCH` for BAD TAIL, and the splash's `Panel-Firmware` and
  `Protokoll 4.28, Firmware 0.22.1` lines. The plot legends VOLT, CURR,
  PWR, RPM, VSET and ISET stay English, as the channel names.
- Units: MOTOR & ESC's temperatures read `ESC 33°C`; SERVO's dial says
  `deg` after its angle, as the readout under it; the SETUP leave question
  names a pin's -1 as the row's help does and writes a pin as `GPIO 4`,
  the word first, in the question, on the row, in the keypad's entry and in
  its range line (`GPIO 0 to 54`): `PD mini TX: open -> GPIO 4`.

- A battery's cell count joins its number as a unit symbol: the pack's
  Cells keypad gives its range as `1 to 14S` (`1 bis 14S`). A unit keeps
  its own case in a label of capitals: SERVO's run cards say `HOLD 2s TO
  START` (`2s HALTEN ZUM STARTEN`), and the automatic test's steps read
  `4.8 6.0V BROWN-OUT`. `tools/check_units.py --check` fails on a cell count
  after a space and on a unit in capitals after a number in the texts the
  panel shows (`500MS`, `50 HZ`).
- The ESC profiles' texts the panel shows write a number and its unit
  together, as the rest of the interface does: `1.2-1.8ms`, `Nach 2s`,
  `8kHz`, 683 numbers in 624 texts of 67 of the 72 profiles. These are the
  strings `tools/gen_esc_profiles.py` compiles into the panel, and
  `tools/check_units.py --check` holds them; a word after a number keeps
  its space (`3 beeps`), and the profiles' research fields stay as written.
- A resistance reads with the ohm sign: `120Ω`, `2.2kΩ`, `100.0mΩ`, in the
  screens' texts, the settings' units (`uΩ` for the INA228's shunt) and the
  servo test's and the limit run's `.TXT` reports, in English and German.
  The panel font's O reads close to a zero, so `120Ohm` read as `1200hm`.
  The five text faces carry U+03A9, 1,784 bytes of glyphs more. The docs
  and the web help write Ω too; the settings' stored keys (`pack_mohm`,
  `ina228_uohm`) stay as they are.

- A number and its unit stand together, with no space: `40s`, `6.00V`,
  `20ms`, `100%`, `180°`, `100.0mΩ`, in English and German. This holds
  for every screen text, the servo test's and the limit run's `.TXT`
  reports, the Wi-Fi page, the web help, the docs and the code's comments.
  A word after a number keeps its space (`3 servos`), and so do the log
  and console lines, the CSV headers and the KST servo configuration file.
  `tools/check_units.py --check` holds the rule in CI; its exceptions are
  in `tools/check_units_allow.txt`, each with its reason.

- `tools/check_sizes.py` counts code lines: a line that is not blank and
  not comment-only. Block and `//` comments, Doxygen blocks included, and in
  Python `#` comments and docstrings do not count; a line with code and a
  trailing comment does. The limits are 1,000 and 1,300 code lines. 26
  entries of `tools/check_sizes.txt` whose files hold 1,000 code lines or
  fewer are removed, and the figure recorded for `shared/bench/kst_prog.c`
  is 1,938 code lines.
- Every text the interface shows or writes in the operator's language is
  one entry of `shared/text/include/ui_text.def`, with its English and its
  German side by side: the screens' strings, the settings' labels, help
  lines, categories and options, the servo test's words and the Wi-Fi
  page's. `shared/ui/ui_text_de.c` and the English in the settings schema,
  `servo_str.c` and `wa_page.c` are gone; every string is unchanged.
  `tools/merge_texts.py merge` carries text changes made in the old form
  into the table ([Interface language](docs/Language.md#the-tables)).
- The panel firmware targets the 7-inch ESP32-P4 display board from
  Waveshare (ESP32-P4-WIFI6-Touch-LCD-7B, chip revision 3.2) and no longer
  builds for the ESP32-S3-Touch-LCD-7. ESP-IDF v5.5.5, target `esp32p4`,
  32MB flash with two application slots of 7936kB. The EK79007 panel runs
  on 2 MIPI DSI (Display Serial Interface) lanes at 1000Mbit/s each, 1024 x
  600 RGB565 at 60.38Hz (measured on the console's VSYNC figure), two
  frame buffers in PSRAM; the UI draws the whole glass. Touch is polled
  (the GT911's INT line does not reach the chip) and mirrored in x and y.
  The card
  mounts over SDMMC with 4 data lines; CAN runs on GPIO22 (TX) and GPIO21
  (RX) from the 40MHz crystal; the rotary knob has an I2C controller of its
  own. The heartbeat pin is IO28 and the knob pins are IO30 (SDA) and
  IO31 (SCL), all on the 12-pin header P3. Its Wi-Fi radio is the
  board's ESP32-C6 on SDIO, listed under Added.

- The user interface is laid out for the 1024 x 600 glass; it is not the
  800 x 480 layout scaled up. `shared/ui/include/ui_layout.h` holds the
  geometry once: the band is 60px, the body 540px, the alert band 44px
  (y 556 to 599), the margin 8px, a button 48px (tall 56px) and the
  smallest tap target 48px. The type roles are 10x20 (`UI_FONT_BAND`,
  labels, notes), 12x24 (`UI_FONT_BODY`, prose), 20x36 (`UI_FONT_TAG`,
  heads) and the 32x44 numerals. STOP is 168 x 48px from x 850; the band's
  chips are 44px tall, the home tag 44px; a help bubble is 640px (60
  cells) and the FAULT bubble 1008px (97 cells); the alert band holds up to
  2 rows of 97 cells. The hold flash runs by time, two cycles of 25ms
  white, black and settled, 150ms in all, at any frame rate. Every stop
  control ends above the alert band. The screens laid out: OVERVIEW (4 x 2
  tiles of 243 x 255px), SETUP and its lists (3 x 3 tiles of 328 x 130px;
  984 x 428px lists of 6 rows at a 70px pitch), the keypad (keys 145 x
  84px) and the on-screen keyboards (key labels 10x20 to 20x36), LOGS,
  SERVO (LIVE, TEST, SETTINGS, PROGRAM, the KST programmer and the limit
  run), MOTOR & ESC (LIVE, TABLE, SETTINGS, PROGRAM and ESC STICK), SUPPLY,
  OUTPUTS and PICK A PIN, RECEIVER, BATTERY, BALANCE, WI-FI, UPDATES, the
  update screens, BUS FAULT and SPLASH. A plot holds 1,024 samples, 51.2s
  at 20Hz. The touch map and the touch injector use 1024 x 600.
- A clipped repaint draws what lies in its clip: a glyph, a seven-segment
  digit, a disc, a capsule or a ring outside the clip is not walked, an
  arc walks only the directions of the clip, and the band is repainted
  only when what it shows has changed. Every golden image is unchanged. Host
  model, instructions a frame: SERVO LIVE ARMED with a position held
  2,376,262 to 943,052, sweeping 4,780,742 to 2,038,879; OVERVIEW SAFE at
  rest 518,425 to 2,813. The frame rate on the board after the change is
  not measured; before it, SERVO LIVE ran 60.4fps SAFE at rest and 30.2fps
  ARMED.
- The SERVO arm moves in fractions of a pixel. A change of the arm
  repaints three boxes of LIVE's card: the horns, the angle's numerals and
  the COMMANDED and MEASURED numerals. The arm, its holes and its rings are
  placed at float positions: on a sweep the drawn tip's error against its
  angle is 0.012px rms, 0.026px at most, where it was 0.675px and
  1.337px (host render). A drag on the dial is filtered by a one-pole
  filter with a 20ms time constant (`SV_DRAG_TAU_MS`): the press commands
  at once, a move sets the goal, and each frame commands the filtered
  angle, so the drawn arm and the posted pulse follow one target. The pulse
  step per frame of a drag at 90°/s is 5 to 10us (3 to 12us before); the
  finger leads the drawn arm by 1.65° on average (0.49° before). DISARM,
  STOP and SAFE end the filter.
- The configurator describes the 7-inch ESP32-P4 display board as the
  panel: its part and buy row (chip revision 3.2) and its CAN pins on
  header H11. It describes release 0.23.0. The ESP32-S3 catalogue stays at
  the tag v0.22.0.
- Keypad range lines and the supply trip texts write no space before a unit
  symbol, through `ui_unit_gap()`; a word unit keeps its space.
- C and C++ files carry Doxygen comments (`@file`, `@brief`, `@param`,
  `@return`), and Python files carry Google docstrings. `tools/doc_check.py` fails CI
  for a new or touched file that lacks them, against the baseline
  `tools/doc_check_baseline.txt`, and the Doxygen HTML is published on
  GitHub Pages under `api/`.
- The screens that `tools/check_sizes.txt` held whole (LOGS, SUPPLY, MOTOR
  & ESC, the pin picker, SETTINGS and WI-FI) and the SERVO, KST programmer
  and ESC STICK screens are split by concept into files under 1,000 code
  lines, and nine host test files of more than 2,000 lines are split into
  suites of at most 946 lines. Functions and cases move unchanged.
- CI caches the ARM toolchain's `.deb` files (`tools/install_arm_toolchain.sh`)
  and bounds the apt download with a 30s timeout; the Configurator smoke
  and matrix jobs have a 35min limit and the Chromium install a step limit
  of its own, 15min.
- MOTOR & ESC > SETTINGS: the keypad of Idle pulse refuses a value that is
  not 100us or more below Full pulse, and the keypad of Full pulse one that
  is not 100us or more above Idle pulse. The keypad stays open with the
  reason in the warning colour and the row keeps its value. The panel's
  send of the pair holds the same gap (`LINK_CC_THROTTLE_GAP_US`, 100us).
  The IOmcu's own write check holds each pulse to 400 to 2500us and does
  not read the gap, so a pair 1 to 99us apart written by another host is
  taken.
- The FAULT chip draws the dark text of the buttons on its warning fill:
  11.83:1 in the dark theme (1.62:1 before), 10.30:1 in the light one
  (9.73:1 before). Every chip of the band reads at 4.5:1 or more in both
  themes.
- Screen and tile names stay English in German: SETUP's categories read
  INTERFACES, SD CARD, SENSORS, ESC / BENCH, SUPPLY and SERVO TEST, and the
  INTERFACES headings BALANCE SENSORS and SUPPLY. The tab names (WUCHTEN,
  PRÜFGESTELL, GRAFIK, TABELLE), the group heading PROG-PORT and the
  option NETZTEIL stay German. In the limit run's German report
  `blockiert` replaces `angelaufen`; UPDATES asks `Läuft:` where it asked
  `Aktuelle Version:`.
- A key of the FILES footer or of LOGS' RESCAN keeps 6px at each side of
  its label: a label that does not leave 6px in the 10x20 face is drawn in
  the 8x16 face (German VERSCHIEBEN and AKTUALISIEREN). English keeps
  10x20 on every key.
- The text keyboard draws its characters, and the keypad its digits, in
  the largest of 20x36, 16x28, 12x24 and 10x20 whose cell fits the key
  with its padding (4px keyboard, 6px keypad); 20x36 needs a key of 28x44px
  on the keyboard and 32x48px on the keypad. The word keys share one face
  per overlay, never larger than the characters'. The 145px keypads keep
  German `ABBRECHEN` in 12x24, which needs a 120px key (192px at 20x36).

### Removed

- The panel firmware no longer builds for the ESP32-S3-Touch-LCD-7. 0.22.1
  is the last release for the ESP32-S3 panel.

## 0.22.1 - 2026-10-22

0.22.1 is a stable release. Its minor number, 22, is even. GitHub marks
it as the latest release. It is a patch release of 0.22.0, the last release
line for the ESP32-S3 panel, and fixes three defects: LOGS did not list a
standalone report, the card ZIP download failed when a log grew
during the download, and a limit run on a servo that is not a KST or a Chaservo
ended with a message that did not explain the cause. The link protocol stays
4.28.

A panel on 0.20.0 to 0.22.0 is offered 0.22.1 by CHECK FOR UPDATES with
RELEASES: STABLE, which reads `releases/latest`; 0.20.0 has no RELEASES
setting and reads the same. The steps for each release are in
[First run, §1](docs/FirstRun.md#1-flash-both-boards):

1. SETUP > UPDATES, `CHECK FOR UPDATES`, with a saved home network, the
   bench SAFE, the supply output off and no log run open. The card says
   `Version 0.22.1 is available.`.
2. Hold `HOLD 2 s: DOWNLOAD & INSTALL`. The panel restarts and keeps 0.22.1
   once the display and touch are up.
3. At link-up the panel offers to update the IOmcu over CAN (Controller Area
   Network). Hold START 2 s on the question on the menu, or `HOLD 2 s:
   UPDATE IOMCU` on SETUP > UPDATES. The band then says `IOmcu updated to
   0.22.1.`.

The SD card layout is unchanged from 0.22.0; a card from 0.21.0 or older needs the migration that
[From 0.21.0](docs/FirstRun.md#the-sd-card-of-0210-and-older) describes. The settings and the
Wi-Fi settings are kept. The IOmcu's store record is kept; an IOmcu older
than 0.22.0 writes record version 8 at its first save. The release line is
unchanged: a panel on 0.22.1 is offered 0.22.x patch releases only.

### Fixed

- A limit run on PROG PORT whose first CONNECT finds no servo that answers
  (a Hitec servo, for one) ends FAIL with `no KST or Chaservo servo read`,
  not ABORTED with `programming port did not finish`. Every other failed CONNECT,
  LEAVE and timed-out step reads `programming port session failed`, in
  German `PROG-PORT-Sitzung gescheitert`.
- The card's ZIP download remains valid while a log on the card grows.
  Each file is sent at its size when the download started; files added
  during the download are omitted. A file that shrinks, or an entry
  removed or renamed during the download, still causes the archive to fail.
- LOGS lists a report standing alone: a LIMIT RUN's `LIMITnnn.TXT` in
  `USER/LOGS`, and in the root a `SERVOnnn.TXT` with no `SERVOnnn.CSV`
  beside it, the limit run of firmware 0.21.0 and older. It ranks by its
  number among the runs, and the newest is selected when LOGS opens. OPEN
  shows it as text: 14 rows of up to 86 characters, scrolled by a drag or
  the scroll bar, the first 32 KiB of a file. A report beside its run's
  CSV, `ATESTnnn.TXT`, stays off the list, and OPEN on the run reads the
  CSV. The Wi-Fi page lists every file, these reports included, as a
  download.

## 0.22.0 - 2026-10-21

0.22.0 starts the last release line for the ESP32-S3 panel. Later release
lines are for
the 7-inch ESP32-P4 display board from Waveshare. A panel on 0.22.0 is
offered 0.22.x patch releases only, with RELEASES on STABLE and on TESTING,
and SETUP > UPDATES says so at the foot of its card
([Screens: The release line](docs/Screens.md#the-release-line)). No
0.22.x patch release is planned.

0.22.0 is a stable release. Its minor number, 22, is even. GitHub marks
it as the latest release. It reads up to four INA3221 current monitors at
0x40 to 0x43, with 12 channels in total, set up on the new SETUP > SENSORS tile with a
shunt, a watch target and a current limit of 10 to 32767 mA for each
channel, and logs them by target. A window above its channel's limit
raises a band alert and nothing else; an IOmcu running link protocol
older than 4.27 does not evaluate these limits. It drives four programming ports, PROG PORT 1 to
4, each with a FUNCTION of SERVO PWM, DSHOT150 to DSHOT600 or NONE; the
servo tester and the KST and Chaservo programmer run on any of them. Hitec D series servos answer
without a pull-up with PRECHARGE receive. The link protocol is 4.28. It
fixes defects of 0.21.2: SERVO's TARGET after a programming session, an SD
card swapped while the panel runs, and Wi-Fi page downloads whose receiver
stops reading.

A panel on 0.20.0 to 0.21.2 is offered 0.22.0 by CHECK FOR UPDATES with
RELEASES: STABLE, which reads `releases/latest`; 0.20.0 has no RELEASES
setting and reads the same. The steps for each release are in
[First run, §1](docs/FirstRun.md#1-flash-both-boards):

1. SETUP > UPDATES, `CHECK FOR UPDATES`, with a saved home network, the
   bench SAFE, the supply output off and no log run open. The card says
   `Version 0.22.0 is available.`.
2. Hold `HOLD 2 s: DOWNLOAD & INSTALL`. The panel restarts and keeps 0.22.0
   once the display and touch are up.
3. At link-up the panel offers to update the IOmcu over CAN (Controller Area
   Network). Hold START 2 s on the question on the menu, or `HOLD 2 s:
   UPDATE IOMCU` on SETUP > UPDATES. The band then says `IOmcu updated to
   0.22.0.`.

The INA3221 rows of SETUP > INTERFACES seed SETUP > SENSORS at the first
start ([From 0.21.2](docs/FirstRun.md)). Manually migrate a card from 0.21.0 or
older as [From 0.21.0](docs/FirstRun.md#the-sd-card-of-0210-and-older) describes.
The IOmcu's store record becomes version 8 at its first save; an IOmcu
image older than 0.22.0 reads no version 8 record. 0.20.0 to 0.21.2 run
link protocol 4.22 or 4.23, the same major as 4.28, so both boards link
before and after the IOmcu's update. A panel older than 0.22.0 is offered
any newer release GitHub names, also one for the ESP32-P4 panel, and its
checks refuse an image built for another chip. The time of the download
and of the update over CAN is not measured.

### Added

- The panel's release line, 0.22 (`FW_REL_LINE_MAJOR`,
  `FW_REL_LINE_MINOR` in `shared/fwupdate/include/fw_release.h`): a check
  offers a release of 0.22 only, newer than the running build, on
  RELEASES: STABLE and TESTING. A newer release past the line, 0.23.0,
  0.24.0 or 1.0.0, reads `No newer release for the ESP32-S3 panel. Panel
  version: 0.22.0.` with `Latest release on GitHub: 0.23.0.`; it is not
  offered, and the reminder at start does not open for it. With TESTING,
  the highest release of the line among the 10 newest stands in for a
  higher one past the line when it is newer than the running build. With
  STABLE, a latest release past the line and newer than the running build
  is followed by one request of the release list, whose newest 0.22.x is
  offered when it is newer; when that request fails, the result is as
  without it. The foot of the UPDATES card starts with `0.22 is the last
  release for the ESP32-S3 panel. Later releases are for the 7-inch
  ESP32-P4 display board from Waveshare.`.
- Hitec D series servos answer with no pull-up on the signal wire: SETUP >
  INTERFACES > Hitec D receive (PROG PORT, German `Hitec-D-Empfang`)
  chooses PULL-UP, the default, or PRECHARGE. With PRECHARGE the IOmcu
  drives the programming port's pad high for 100.0 ns every 1086.7 ns at
  2 mA and slow slew, samples it 113.3 ns after the release, and decodes
  the samples into the capture the PULL-UP receiver gives. The sampler is a
  second PIO state machine with its own DMA channel; the decode runs a few
  words per main-loop pass, in integer arithmetic. A LISTEN that answers
  and a window above 30,000 us are refused on such a line; writes and LEVEL
  run as before. A stop, CLOSE, ABORT, link loss, heartbeat loss and the
  supply switched off end the sampling with the pad released and its
  registers restored. The window was measured on one D485HW: every read
  passed with the sample 40 to 187 ns after the release and a precharge of
  6.7 to 200 ns, and none from 267 ns. Classic servos need neither and
  ignore the setting.
- Link protocol 4.24: HITEC write register 23 (`RX_MODE`), `STATE` bit 7
  and `VIEW` 2 register 25 bit 8. A 4.23 IOmcu refuses the register and
  receives with the pull-up; SETUP then says `IOmcu older than 4.24:
  receives with PULL-UP.` with PRECHARGE set. With an IOmcu older than
  4.23 it says `IOmcu older than 4.23: no Hitec line.`
- The bench console's `hitec open <port> d [od|pp] [pu|pre]` writes the
  receive mode before the OPEN, and the report names it (`rx=pu|pre`).
- Link protocol 4.25: SENSE_MAP (0x35) sets up to 4 INA3221 at 0x40 to
  0x43, a shunt of 5 mOhm to 1 Ohm (0 off) and a watch target (an output
  channel, a programming port or the supply) for each of their 12
  channels, and the FAST channel. SENSE_WIN_A and SENSE_WIN_B (0x37,
  0x38) carry every channel's last 50 ms window. Until it is first
  written the map is SENSE's one INA3221; once written, SENSE's INA3221
  bit and registers 8 to 10 mirror it and a SENSE write that would change
  them is refused. With a map in force, IDENTITY's capability bit 3
  (`SERVO_SENSE`) is set while a channel it reads watches an output
  channel or a programming port. The panel writes SENSE_MAP from SETUP >
  SENSORS (below) and reads SENSE_WIN_A and SENSE_WIN_B for the run log
  (below).
- The IOmcu's store record is version 8, 308 bytes in a slot of two
  256-byte flash pages, 16 slots in the store; it keeps the map. Records
  of version 3 to 7 are read until the first version 8 save, and the
  sector that holds the last of them is kept until then. An IOmcu image
  older than this build reads no version 8 record and starts as from an
  empty store.
- Link protocol 4.27: SENSE_LIMIT (0x36) holds a current limit of 1 to
  32767 mA (0 none) for each of SENSE_MAP's 12 channels, kept in the store
  record. Core 1 judges each 50 ms window as it closes. A window above
  its channel's limit -- its highest current, or a sample at the top of a
  range above the limit -- sets the
  channel's bit in OVER, which a read of the register clears, and counts
  in OVER_COUNT. An alert only: nothing stops or switches to SAFE. The
  panel writes the limits from SETUP > SENSORS (below).
- SETUP > SENSORS has a LIMIT row per channel, `0x40 CH1 limit` (German
  `0x40 CH1 Grenze`): OFF, or 10 to 32767 mA in 10 mA steps on the
  arrows. The panel writes the 12 limits to SENSE_LIMIT 500 ms after the
  last edit, in any bank state, and reads OVER and OVER_COUNT every 200 ms
  while a limit is held. The band says `INA3221 0x41 CH2 (PORT 1) over its
  0.80 A limit.` with the limit the window was judged by, at most once
  every 5 s, and once every 30 s for a channel that keeps passing;
  channels over at the same time take turns. `An INA3221 channel passed
  its limit; which one was lost on the link.` follows the link-up after a
  reply with the bits did not arrive, and not an IOmcu restart.
  `INA3221 limits rejected. Check SETUP > SENSORS.` follows a refused write
  or a BAD_PAGE answer from an IOmcu that names 4.27 or later. A
  LIMIT row the IOmcu does not hold is marked; on an IOmcu older than
  4.27 the line reads `IOmcu older than 4.27: no limit is judged.` and
  nothing is sent to the page.
- The IOmcu console prints a third sensor line, `sense map`: the parts
  fitted, FAST, the map's flags, each channel's mean current in mA, and
  SENSE_LIMIT's OVER and OVER_COUNT.
- Four programming ports on the IOmcu, PROG PORT 1 to PROG PORT 4. Each
  has a FUNCTION: SERVO PWM, a pulse from the PWM generator, or NONE, the
  pin held as an input with its pull-down. Port 1 defaults to SERVO PWM,
  ports 2 to 4 to NONE with no pin, so a bench that sets nothing on ports
  2 to 4 runs as with one port. PIN and FUNCTION are kept in the IOmcu's
  flash; the panel writes them only when the operator sets them, on the
  PROG PORT entry of SETUP > OUTPUTS or in PICK A PIN, and only on a bench
  in SAFE with no test, sweep or servo programmer running.
- SETUP > OUTPUTS: one PROG PORT entry per port with PIN (opens PICK A
  PIN on that port), FUNCTION, WATCHED BY (no current channel yet), SERVO
  TESTER and PORT PWM. PICK A PIN lists the programming ports and rejects
  a SERVO PWM pin that shares a PWM slice with an output.
- The servo tester's target is OUTPUTS or PORT 1 to PORT 4 (SETUP > SERVO
  > SERVO TESTER). A stored PROG PORT reads as PORT 1. The TARGET row names
  the port: `PROG PORT 2 GP14`. A port without a SERVO PWM pin, or one the
  IOmcu does not have, reads `PROG PORT 2` in the warning colour, and the
  tester then sends the standard outputs no command but a release.
- Link protocol 4.26: PROG page registers 24 to 27 (`FUNC`) and `FLAGS`
  bits 4 to 7 (port parked). The functions are kept in the store record's
  word before the ports, spare until 4.26, in version 7 and 8 records
  alike. An image of 4.25 writes the word back as 0. An older image cannot read
  a version 8 record and starts with an empty store: after such a downgrade and
  an upgrade the ports are on their default functions. With an IOmcu
  older than 4.26 every port is SERVO PWM and OUTPUTS says `IOMCU OLDER
  THAN 4.26: SERVO PWM ONLY`.
- The KST and Chaservo programmer runs on the port SERVO TESTER names,
  PORT 1 to PORT 4, with that port's pin. SERVO > PROGRAM's row names the
  port and pin (`PROG PORT 2 GP14`) and is dimmed `PORT IN USE` while a
  Hitec session opened from the bench console holds the port; the panel
  reads the HITEC page's STATE with the PROG page every 500 ms. With
  OUTPUTS the programmer says `Set SERVO TESTER to PORT 1 to PORT 4 on
  SETUP > OUTPUTS.`
- The HITEC page opens on any of the 4 ports, a NONE port's parked pin
  included, which goes back to NONE at CLOSE.
- A programming port's FUNCTION takes DSHOT150, DSHOT300 and DSHOT600:
  plain DShot from a PIO state machine of its own, a frame every 1 ms. The
  port is a throttle: ARM THROTTLE arms it, the MOTOR & ESC throttle drives
  it, and SAFE, ARM SURFACE, STOP, heartbeat loss and link silence send no
  frame, as on a motor slot. A DShot pin is under no PWM slice rule. The
  servo tester never drives a DShot port.
- Link protocol 4.28: PROG `FUNC` values 2 to 4 (DSHOT150 to DSHOT600)
  and `FLAGS` bits 12 to 15 (port DShot bound). A `CMD` write on a DShot
  port is refused. The store keeps a DShot function as 3 to 5 in the
  `prog_func` word; an image of 4.26 or 4.27 starts such a port at its
  default function. With an IOmcu older than 4.28 the panel offers SERVO
  PWM and NONE only.
- SETUP > SENSORS (German `SENSOREN`), the eighth tile: up to four INA3221
  current monitors at 0x40 to 0x43. Per part `0x40 fitted`; per channel
  `0x40 CH1 watches` (NONE, OUT 1 to OUT 8, PORT 1 to 4, SUPPLY) and
  `0x40 CH1 shunt` (OFF, 5.0 to 1000.0 mOhm). A fitted part's heading shows
  its state: `ONLINE`, `NOT ANSWERING`, `IOMCU OLDER THAN 4.25: NOT READ`
  and eight more. The panel writes the map to SENSE_MAP (link protocol
  4.25) in one write of 26 registers; an IOmcu older than 4.25 gets SENSE's
  one-part frame. The channel read at 1 kHz is the lowest one on a fitted
  part that watches the servo tester's target.
- The band says `INA3221 0x41 has every channel off. Check SETUP >
  SENSORS.` for a fitted part with all three shunts OFF; no map is written
  then.

### Fixed

- SERVO > TARGET reads the set programming port in SAFE within 500 ms after
  a programming session gives the port back and after an IOmcu restart,
  without waiting for the next ARM.
- The bench console's Hitec section says what `flags=PRECHARGE` and the
  `rx=` of `hitec line` each read: register 23, the mode of the next OPEN,
  and the mode of the open line. They differ after register 23 is written
  while a line is open, as the panel does at every edit of SETUP >
  INTERFACES > Hitec D receive, saved or not. It also says that `hitec`
  and `hitec state` print the report with `now`, that an option of
  `send`, `listen` or `power` left out is 0 (`answer` left out answers
  nothing), that a 5-byte D series SEND has its 117.2 us lead with or
  without `lead=`, and gives the raw `send` of a D series read with its sum
  byte.
- A POWER on a PRECHARGE line answers: its LISTEN starts in the pass of the
  ON, while the PD mini's output still reads off, and is cut only when the
  output reads off after it read on, when the supply is asked off, or when
  the PD mini stops answering. It was cut in the first pass, 2.4 ms into
  the window. A LISTEN whose output reads off for its whole window, 30 ms
  at most, ends `DONE` with what it heard.
- SETUP > INTERFACES > Hitec D receive at PRECHARGE reads `PRECHARGE: no
  pull-up on the signal wire` (German `PRECHARGE: kein Pull-up an der
  Signalleitung`); PULL-UP keeps `PULL-UP needs 2.2 kOhm on the signal
  wire`. A mark's line goes before both.
- The D series answer delay through PRECHARGE is given as measured: 5.93
  to 6.52 ms over 153 reads (D485HW, 2026-10-20).
- Downloads from the Wi-Fi page on a home network run without Wi-Fi power
  save and with a TCP (transmission control protocol) send buffer of
  11,520 bytes instead of 5,760. On 0.21.2 a station measured 15,900 and
  about 64,000 B/s; the expected rate is 300,000 to 1,000,000 B/s, not
  measured ([Performance](docs/Performance.md#wi-fi-downloads)).
- A download ends and resets its connection when the receiver closes,
  fails or accepts no data for 30 s. The page can then answer the next
  request. A receiver that stopped reading held the page's server, and
  with it every other request, until the connection timed out: about
  7.5 min for one that kept its connection open.
- A card put in, taken out or swapped while the panel runs is found by the
  next RESCAN, opening of LOGS, page or OPEN of LOGS, run start or servo
  test start, with no restart. A mounted card is asked with one SEND_STATUS
  (CMD13) command at those events and not once a frame; one that does not
  answer is unmounted and the slot mounted again, so the volume label, the
  list, the run alerts and the card state are the card's in the slot. A
  card swapped for one with no FAT volume said `No card.` on LOGS and kept
  the old label; it says `Card is neither FAT32 nor exFAT. Format it on a
  computer.`. The look logs no E line. A card taken out during a run closes
  the run's file at the first failed write and the run goes on unrecorded
  under `Data can no longer be saved to the card. Recording stopped here.`;
  the next ARM names the slot's state now. A card that answers SEND_STATUS and
  fails a read is unreadable and is mounted once per look. The volume is
  unmounted only with no file or folder open on it from LOGS, the run log or
  the Wi-Fi access. The `runlog` task's stack is 6,656 bytes (5,632), for
  the mount it makes.

### Changed

- The last line of the UPDATES card reads `TESTING also reads testing
  releases. Both offer only 0.22.x.` (German `TESTING liest auch
  Testing-Releases. Beide bieten nur 0.22.x an.`), in place of `TESTING
  also offers testing releases: odd minor numbers.`.
- The four INA3221 rows leave SETUP > INTERFACES (23 settings now). A panel
  updated from 0.21 seeds SENSORS from them at start-up: the part at the old
  address fitted when the INA3221 was ON, its CH1 on the old shunt, CH2 and
  CH3 on it with CH1+2+3 and OFF with CH1, and CH1 watching PORT 1 when the
  servo tester's target was the programming port, OUT 1 otherwise. The old
  keys stay stored and unchanged for one release, for a panel taken back to
  0.21.
- `INA3221 settings rejected. Check SETUP > SENSORS.` names SENSORS in
  place of INTERFACES.
- The servo rail's INA3221 meter is the channel watching the servo
  tester's target, any of the 12, with an IOmcu of protocol 4.25; CH1 of
  the one part SENSE reads with an older IOmcu. SERVO names it over the
  plot, `INA 0x41 CH2`, the TEST card beside STOP TEST likewise, the
  LIMIT RUN line `CURRENT INA3221 0x41 CH2`, and both reports
  `INA3221 0x41 CH2`. Beside the channel's 96 px name the voltage on that
  line has 52 px and shows tenths from 10 V, `26.0 V`.
- The run log's INA3221 columns follow the sensor map with an IOmcu of
  protocol 4.25: one group of current, max and voltage per watching
  channel, named after its target (`port 1 current (A)`, `out 3 max (A)`,
  `supply voltage (V)`), the FAST channel first, at most 3 groups. FAST's
  group comes from the window ring and is on every row; the others from
  SENSE_WIN_A and SENSE_WIN_B, read on every poll after SERVO_WIN at most
  every 40 ms while a part on the page is fitted, and miss about 1 row in
  17 at a 53 ms poll. Watching channels after the third are not logged.
  An older IOmcu, or a map derived from SENSE, keeps `ch1` to `ch3`.
- OUTPUTS' PROG PORT entry names the channel watching the port,
  `WATCHED BY INA3221 0x41 CH2`.
- `INA3221 0x40 CH1 clipped at 1.64 A. Reading shows only the limit.`
  names the part's address.
- The IOmcu's sensor schedule reads up to 4 INA3221 at 0x40 to 0x43, 12
  channels, each with its own shunt. One channel, FAST, is read every 1 ms
  and carries the window ring and the move capture; the other channels
  are read in turn beside it, one a tick (500 Hz each for CH2 and CH3 of
  one part, 90.9 Hz each with 11); each bus voltage every 24 ms; each
  part's Mask/Enable and Configuration at 25 Hz. SENSE's one INA3221 is
  the part at its address with CH1 as FAST, so a bench set up today reads
  CH1 as before. The longest tick is 742.5 us of bus time at 400 kHz;
  4 parts, 12 channels, the INA228 and the AS5600 take 60.8 % of the bus.
  At most one INA3221 is probed a tick. The schedule's pair option (CH2
  and CH3 at 1000 Hz), which no link register switched on, is removed.
- LOGS lists its tabs in the order ROOT (German STAMM), USER, BENCH, and
  shows the card's name right-aligned at the end of the header row, with
  the folder after the tabs. The tab ids, the remembered tab and the
  folders are as before.

## 0.21.2 - 2026-10-20

0.21.2 is a testing release. Its minor number, 21, is odd. GitHub lists
it as a pre-release. It mounts SD (Secure Digital) cards formatted exFAT
(extended File Allocation Table) as well as FAT12, FAT16 and FAT32, and stores
file sizes as 64-bit values. It fixes defects of 0.21.1: DISARM, OUTPUT OFF and a
run's STOP or ABORT act on the first press while the alert band covers them
or a help box is open; a card with no FAT volume reads `not FAT32/exFAT` and
a card that does not mount `unreadable`, not `no card`; the update check on
RELEASES: TESTING reads GitHub's chunked answer, the start-up check
included; OUTPUTS and PICK A PIN show the pins SETUP > INTERFACES holds as
taken; a setup alert clears from the band when its cause ends; PD mini TX and
RX never share a pin; Backlight leaves SETUP > PANEL.

A panel on 0.21.0 or 0.21.1 is offered 0.21.2 with RELEASES: TESTING on
SETUP > UPDATES only; RELEASES: STABLE reads `releases/latest`, which names
v0.20.0. The steps from 0.21.1 are in
[First run, §1](docs/FirstRun.md#1-flash-both-boards):

1. SETUP > UPDATES, `RELEASES: TESTING`, `CHECK FOR UPDATES`, with a home
   network kept, the bench SAFE, the supply output off and no log run open.
   0.21.0 and 0.21.1 read only an answer that states its size: a panel that
   says `Unexpected answer from GitHub.` gets the cached answer, which
   does, with `CHECK FOR UPDATES` pressed again at once
   ([the check on 0.21.0 and 0.21.1](docs/FirstRun.md)).
2. Hold `HOLD 2 s: DOWNLOAD & INSTALL`. The panel restarts and keeps 0.21.2
   once the display and touch are up.
3. At link-up the panel offers to update the IOmcu over CAN (Controller Area
   Network). Hold START 2 s on the question on the menu, or `HOLD 2 s:
   UPDATE IOMCU` on SETUP > UPDATES. The band then says `IOmcu updated to
   0.21.2.`. The test of unwired sensor pins runs on the IOmcu and comes
   with this step.

The SD card layout is unchanged from 0.21.1; a card from 0.21.0 or older needs the migration that
[From 0.21.0](docs/FirstRun.md#the-sd-card-of-0210-and-older) describes. The card holds a FAT32,
FAT16, FAT12 or exFAT volume; 0.21.1 does not read exFAT. 0.21.2 does not
read NTFS (New Technology File System), a card with a GPT (GUID partition
table) or a volume over 2 TiB, and formats no card ([The SD card's
format](docs/Screens.md#the-sd-cards-format)). A set-up stored with PD mini
TX and RX on one GPIO (general-purpose input/output) loads as stored, and
the PD mini stays off until one pin assignment changes. Without a home network,
upload the image through the panel's browser page. 0.21.1 and 0.21.2 run link
protocol 4.23; 0.21.0 runs 4.22, the same major, so both boards link before
and after the IOmcu's update. The time of the download and of the update
over CAN is not measured.

### Added

- The panel mounts SD cards formatted exFAT, the format SDXC cards of 64 GB
  to 2 TB come in, beside FAT12, FAT16 and FAT32. The build takes ESP-IDF's
  fatfs component with `FF_FS_EXFAT` 1 (`firmware/panel/fatfs_exfat.cmake`);
  ESP-IDF v5.4 and v5.5 have no Kconfig option for it. The application image
  grows by 9,184 bytes. The serial log names the format at mount: `storage:
  SK64G mounted, exFAT, 61002 MB`.
- File sizes are 64-bit from the card to the screen: LOGS lists a file of
  4 GiB and more with its size (`8.00 GB`), and WI-FI lists and downloads
  it whole. OPEN refuses a file of 2 GiB and more with `<name> is 2 GB or
  larger. Not opened.`; the reader's seek reaches 2 GiB less 1 byte. GPT
  cards and volumes over 2 TiB do not mount (`FF_LBA64` stays 0).

### Fixed

- WI-FI lists and downloads a FAT32 file of 2 GiB to 4 GiB less 1 byte with
  its size. The fault log and servo files also read such file sizes
  correctly. Each took the size from stat(), whose 32-bit `st_size` gave a
  negative number. LOGS refuses such a file at OPEN instead of reading it
  through a seek that does not reach its end.
- A card in the panel's SD slot that holds no FAT volume -- NTFS, a GPT or
  no format -- reads `Card is neither FAT32 nor exFAT. Format it on a
  computer.` on LOGS, `not FAT32/exFAT` on the splash, and its own line in
  the run and servo test alerts and the servo programmer's card notes. A
  card that does not mount for another reason reads `Cannot read the card.`.
  Both read `No card` before. The console line names the FatFs result: `W
  storage: card holds no FAT volume (FatFs 13): format it FAT32 or exFAT`. A
  card that starts and does not mount is started once more to ask FatFs why.
- A press on a control that stops what the bench drives acts on the first
  press while the alert band covers it or a chip's help box is open:
  DISARM, OUTPUT OFF, a stick run's ABORT, STOP TEST and STOP RUN. The
  press clears the band or closes the box. The alert band covers the lower
  22 px of SERVO's DISARM (panel y 446 to 467); a DISARM tap there only
  cleared the alert, and the bench stayed ARMED until a second tap. A press
  on ARM or OUTPUT ON under the band or the box still starts no hold.
- The update check with RELEASES: TESTING reads GitHub's API (application
  programming interface) answer in chunks (`Transfer-Encoding: chunked`, no
  `Content-Length`), the form GitHub sends when its cache does not hold the
  request. The check ended with "Unexpected answer from GitHub." and "The
  response does not specify a size." whenever the answer came in that form,
  the start-up check included. The console prints each GitHub job's last
  answer: HTTP (Hypertext Transfer Protocol) status, `Content-Length`,
  chunked, body bytes read and the reason code.
- OUTPUTS and PICK A PIN show the pins SETUP > INTERFACES holds as taken
  and take no tick on them: Sensor SDA and SCL (GP16 and GP17 by default)
  while the INA228, the INA3221 or the AS5600 is on, PD mini TX and RX
  while the PD mini is on, the tap pin while the phase tap is on. OUTPUTS
  names `SENSOR BUS`, `PD MINI` or `PHASE TAP` under the pin; PICK A PIN
  draws the key grey and lists the pins under those names in IN USE, after
  the programming port. While the IOmcu answers, the pins are the ones
  each page holds by its last read: a refused move keeps the old pins, a
  refused part holds none. With no IOmcu answering they follow the
  settings. Both screens listed these pins as free, and the IOmcu refused
  a binding on them.
- The settings of AUTOMATIC TEST and LIMIT RUN on SERVO > TEST have CLOSE at
  the top right; it goes back to the run cards, as the home tag does.
- With a band chip's help box open, a tap on another chip closes the box
  and opens that chip's box in one tap. It took two taps.
- An alert about a SETUP > INTERFACES setting clears from the band when
  its cause is resolved, before its 30 s timeout: a value the IOmcu rejected, once the IOmcu holds
  the value it is stepped back to (at once when that is the value it still
  holds), and unset sensor pins or both monitors on one address with the
  edit that puts them right. This covers the current monitors, the phase
  tap (Tap gap 2 ms at 400 Hz and back to 3 ms), the PD mini pins (RX on
  the sensor bus's SCL and back) and the PD mini wiring held for a module
  read. On MOTOR & ESC, a rejected pole count or pulse range and an
  inverted Idle pulse and Full pulse leave the band once a later value is
  taken. A rejected alert that never reached the band and is over by its
  next turn is not shown.
- The AS5600 weak, strong or no-magnet alert is said once while the
  magnet status bits stay the same; an edit of another INTERFACES row no
  longer says it again. It is said again when a bit changes (weak to strong
  included), after the field read right, after the sensor was reported not
  answering, after the sensor was switched off, and after a link-up.
- Sensor bus pins with nothing wired to them (no part, no pull-up) no longer
  raise `Sensor bus blocked: SDA low.`: the IOmcu tests a line that is low
  at idle on its own pad pull-up for up to 50 µs, and a line that rises is
  held by nothing. The monitors then read as not answering. Sensor SDA steps
  16 to 14 because GP15 is an SCL pin (an I2C (Inter-Integrated Circuit)
  block's SDA is an even GPIO and its SCL the next one).
- INA228 address and INA3221 address stop at the ends of their range
  (0x40 to 0x4F, 0x40 to 0x43) and have `-` and `+` keys; minus at 0x40
  wrapped to 0x43.
- An SD card mount tried again with no card sets the SPI (Serial Peripheral
  Interface) bus up once and logs `no card` at I (info) level once per try.
  It logged two E (error) lines each try: `spi_bus_initialize(802): SPI bus
  already initialized.` and `sdmmc_card_init failed (0x107).`.
- The link report's `nack` column is documented: it counts each NACK
  (negative acknowledgement) the IOmcu answers, one per set-up value
  rejected from SETUP among them, and a NACK is an answer, not a link fault
  ([Bring-up](docs/Bringup.md#link-report)).
- PD mini TX and PD mini RX on SETUP > INTERFACES step over the GPIO the
  other row holds, so the rows never set both to one pin: with RX on GP18,
  TX steps from GP19 to GP17. At the end of the range the key does nothing
  (TX stops at GP46 with RX on GP47). A set-up stored with both on one
  GPIO loads as stored: the PD mini stays off, the SUPPLY header says
  `PD MINI NO PINS`, and both rows say `TX and RX on one pin. The PD mini
  stays off.`. The rows took one pin for both, and the panel switched the
  supply off for it with the header still naming the pins.
- The bench console build (`IOMCU_CONSOLE`) sends a line longer than the
  free space in the USB (Universal Serial Bus) transmit buffer in pieces,
  sending the remaining pieces before another line. With the SDK's (software development kit) 64-byte buffer a
  line of 65 bytes or more never left, and no reply came after it. A pass
  never waits for the host. The IOmcu's own `rcbench-iomcu:` lines go
  through the console's output in this build, so none lands inside a reply,
  and the transmit buffer is 1,024 bytes.
- docs/BenchConsole.md gives a D series read 117.2 us of lead, not 88 us:
  88 us is asked, and the 13 bit times that pad the PIO (programmable
  input/output) stream to a word make it longer; a write gets 89.0 us.
  `lead_ns` in `hitec line` runs from the lead's first edge to the release
  of the line, the lead and every bit time: 559,886 ns for a read, as the
  bench reports.
- The Hitec D series wiring names the tested pull-up: 2.2 kΩ from the signal
  wire to the servo supply, with which a D485HW answers every read. With the
  RP2350 pad's pull-up alone it answers none.

### Removed

- Backlight on SETUP > PANEL. The board switches the backlight only on or
  off, and no part of the firmware applied the setting. The backlight is on
  while the panel runs. A panel that stored the row keeps the old `backlight`
  key in its settings storage; no setting reads or writes it.

## 0.21.1 - 2026-10-19

0.21.1 is a testing release. Its minor number, 21, is odd. GitHub lists
it as a pre-release. It adds the HITEC link page and the bench console,
writes run logs to `BENCH/LOGS` and `USER/LOGS` on the SD (Secure Digital)
card, keeps the bench's own files under `BENCH`, and names the release
kind STABLE. Every panel image, the release images included, checks once at
startup for a touch injector at I2C (Inter-Integrated Circuit) address
0x14 ([SECURITY](SECURITY.md) states the limitation).

The panel does not read files from the locations used by 0.21.0 and older: ESC
profiles come from `BENCH/ESC/CONF`, not `/ESC/`; servo files, `KST.TXT`
and `KST.NEW` from `BENCH/KST/CONF`, not `/KST/`; the fault log is
`BENCH/RCBENCH.LOG`, and `/RCBENCH.LOG` is not read. The files are moved by
hand on a computer. Run logs in the card's root stay readable on the ROOT
tab of LOGS.

A panel on 0.21.0 is offered 0.21.1 with RELEASES: TESTING on SETUP >
UPDATES only. Its other value reads USABLE on 0.21.0 and STABLE from 0.21.1
on; it reads `releases/latest`, which names v0.20.0. The steps are in
[First run, §1](docs/FirstRun.md#1-flash-both-boards):

1. Switch the panel off. On a computer, move the files from `/ESC/` to
   `/BENCH/ESC/CONF/` and from `/KST/` to `/BENCH/KST/CONF/`.
2. SETUP > UPDATES, `RELEASES: TESTING`, `CHECK FOR UPDATES`, with a home
   network kept, the bench SAFE, the supply output off and no log run open.
3. Hold `HOLD 2 s: DOWNLOAD & INSTALL`. The panel restarts and keeps 0.21.1
   once the display and touch are up.
4. At link-up the panel offers to update the IOmcu over CAN (Controller Area
   Network). Hold START 2 s on the question on the menu, or `HOLD 2 s:
   UPDATE IOMCU` on SETUP > UPDATES. The band then says `IOmcu updated to
   0.21.1.`.

Without a home network, upload the image through the panel's browser
page. A bench on 0.20.0 loads as for 0.21.0, with the files of 0.21.1
([From 0.20.0](docs/FirstRun.md#1-flash-both-boards)). The link protocol is 4.23;
0.19.0, 0.20.0 and 0.21.0 run 4.22, the same major, so both boards link
before and after the IOmcu's update. Download and CAN update durations are not measured.

### Added

- `protocols/hitec/`: the signal-wire layer for programming Hitec servos,
  both wire families. Classic (HS-5xxx, HS-7xxx: 19 200 bit/s, normal
  polarity, 4-byte commands that sum to 0) and D series (115 200 bit/s,
  inverted, `96`/`69` frames with a byte sum): frame builders, transactions
  to send, listen with an answer to the first byte, or hold a level, and
  reply decoders with one result code per failed check. `rp2350/` holds the
  pin driver: one PIO program of 29 words for both families, 16 cycles a
  bit from the clock divider, open drain or, for the D series, push-pull,
  2 DMA channels. The IOmcu image holds its words to the host test's.
  `test_hitec_wire` and `test_hitec_pio`, 33 cases, run the core and the
  program in a model of the state machine. No byte has been on a wire.
  ([README](protocols/hitec/README.md))
- The HITEC link page (0x34), protocol 4.23: raw Hitec transactions on a
  programming port. OPEN takes the port's pin from PWM after 50 ms and
  opens the line, classic or D series; SEND, LISTEN, LEVEL and POWER run
  one transaction each and leave the capture, up to 16 bytes with their
  start times, and its decoding on the page. Every SEND, and a LISTEN or
  POWER that answers, needs the write key 0x48A5; every staged
  transaction needs its CRC-16. POWER switches the PD mini off, holds it
  off 0 to 10,000 ms and on at 4800 to 6000 mV, and listens from the ON. A
  stop aborts the transaction, keeps the port with the pin released and
  refuses transactions until CLEAR. The panel does not use the page.
  `shared/outputs/hitec_port.c`, `test_hitec_port` and
  `test_hitec_port_stop`, 39 cases.
  ([The programming port for Hitec servos](docs/LinkHitec.md))
- The bench console, IOmcu build option `IOMCU_CONSOLE`, off by default:
  command lines on the USB serial port read and write every link page
  through the link's page handlers, without feeding the link's silence
  watchdog; `hitec` commands stage, check and send HITEC transactions and
  report the capture. CI builds it and fails when the default image holds
  a console symbol. `shared/outputs/page_console.c`, `test_page_console`,
  13 cases. ([The bench console](docs/BenchConsole.md))
- SETUP > SD CARD, a new category tile: Auto logs and User logs, both ON
  by default. OFF writes no file and takes no number. With User logs OFF the
  SERVO screen names `USER LOGS OFF` where a test's files would be.
- SETUP > SD CARD sets the two log folders: Auto log folder (setting
  `log_auto_dir`, `BENCH/LOGS` by default) and User log folder
  (`log_user_dir`, `USER/LOGS`). A tap on a folder's row opens the
  keyboard in its folder mode, where the `.` key types `/`. OK takes 1 or 2
  folders of 1 to 8 characters of A-Z, 0-9, `_` and `-`, stored in upper
  case, and refuses a Windows device name and `BENCH/ESC`, `BENCH/KST` and
  `BENCH/HITEC`; a refused OK keeps the keyboard open and says why. A
  changed folder takes the next file, numbered from what it holds; the
  LOGS tabs USER and BENCH list the folders set. `card_folder_check()` in
  `shared/logfile/card_tree.c`; `test_card_tree`, `test_keypad`,
  `test_settings`, `test_settings_folders`, `test_log_take` and
  `test_logview`, 30 cases more.
- First run §1 describes updating a 0.21.0 bench in four steps: moving the
  files on the card, downloading with RELEASES: TESTING, installing, and
  updating the IOmcu over CAN afterward. The table of the SD card of
  0.21.0 and older names `KST.NEW` beside `KST.TXT`.

### Changed

- Every panel build, release images included, looks once at start-up for a
  touch injector at I2C 0x14: `RCBENCH_TOUCH_INJECTOR` defaults to ON, and
  `-D RCBENCH_TOUCH_INJECTOR=OFF` builds a panel without it. A panel that
  finds none stops reading and probing 0x14 until the next start. Touch
  then comes only from the glass, and the band never shows INJECT. The INJECT bubble no
  longer opens with `This is a test-bench build, not a release version.`
  The default image is 3,824 bytes larger, holds 112 bytes less internal
  RAM, and CI builds the option OFF as the extra build.
- The bench's own files live under `BENCH` on the SD card. ESC profiles
  are read from `BENCH/ESC/CONF`, the servo programmer's files and its
  write record `KST.TXT` are in `BENCH/KST/CONF`, and the fault log is
  `BENCH/RCBENCH.LOG`. A save makes each missing folder level. The panel
  reads no folder of 0.21.0 and older and moves nothing: the files of
  `/ESC/` and `/KST/` work again once they are moved to the new folders on a
  computer ([First run](docs/FirstRun.md#the-sd-card-of-0210-and-older)).
  The texts `These numbers are also saved in BENCH/RCBENCH.LOG on the
  card.` and `Cannot save: card write-protected, or BENCH/KST/CONF is not a
  folder.` name the new places.
- The fault log is held to 1 MiB (1,048,576 bytes). A line that would pass
  that renames the file to `BENCH/RCBENCH.OLD`, replacing the one there:
  at most 2 MiB of fault log on the card. It is written whatever SETUP >
  SD CARD says. `shared/logfile/fault_log.c`, `test_fault_log`, 9 cases;
  `shared/logfile/card_tree.c`, `test_card_tree`, 7 cases.
- The runlog task's stack is 5,632 bytes, 1,024 more:
  `tools/stack_check.py` follows the card callbacks of the fault log, the
  servo files and the folder maker (`CARD_CALLS`, `FAULT_CALLS`,
  `KST_CALLS`), and a servo save with its folder levels needs 3,744 bytes.
- Run logs go to two folders of the SD (Secure Digital) card, made one
  level at a time on the first write: `BENCH/LOGS` holds `SERVOnnn.CSV` (an
  arm from SERVO), `MOTORnnn.CSV` (an arm from MOTOR & ESC or ESC STICK) and
  `SUPPLnnn.CSV` (a supply run); `USER/LOGS` holds the AUTOMATIC TEST's
  `ATESTnnn.CSV` and `.TXT` and the LIMIT RUN's `LIMITnnn.TXT`. The numbers
  are one series per folder. The name follows the roles the arm asked for.
  `BENCHnnn`, `ESCnnn` and `SERVOnnn` runs of 0.21.0 and older stay in the
  root, nothing moves them, and LOGS lists them on its ROOT tab. A folder
  that cannot be made says `Cannot make folder BENCH/LOGS. Run not
  recorded.` Firmware 0.21.0 and older does not read the two folders.
- LOGS lists one folder at a time, chosen by three tabs in its header row:
  USER, BENCH and ROOT (STAMM in German). It opens on the tab of the file
  written last when one was written since its last visit, BENCH after a
  start. The header names the card and the folder; an empty folder names
  what goes there or the switch that is OFF.
- The release kind and the RELEASES value are named STABLE, not USABLE:
  `tools/release_kind.py` prints `kind=stable`, SETUP > UPDATES shows
  RELEASES: STABLE | TESTING, English and German. A panel set to USABLE
  keeps its setting, now shown as STABLE (setting `upd_channel` and its
  stored value 0 are unchanged).
- The KST page refuses ENTER, and a REBOOT taken in PWM, with BUSY while
  the HITEC page holds the port.
- The bench configurator describes release 0.21.1 and moves to a release in
  the release pull request, with `rcbench_version.h`. Every repository source
  of its data is a file and line at the tag `v0.21.1`: 83 sources, 9 of them
  on the line the text moved to, in `docs/FirstRun.md`, `docs/Servo.md` and
  `STATUS.md`. Until the tag exists, the data check reads the sources at
  `HEAD` when `CONFIGURATOR_BEFORE_TAG` is 1 and the header there names the
  release of `configurator/package.json`, and `--strict` passes; the
  Configurator workflow sets the variable on its clone, which holds every
  tag. Once the tag exists, it reads them at the tag. A clone without the
  tag and without the variable fails `--strict`. A release tag older than the data is no
  warning, a newer one is. `gitTree()` in `configurator/core/tools/check.ts`;
  one test case in `configurator/core/test/catalogue.test.ts`.
- The bench configurator describes release 0.21.0. Every repository source
  of its data is a file and line at the tag `v0.21.0`: 83 sources, 53 of
  them on the line the text moved to, in `shared/outputs/out_bind.c`,
  `shared/settings/settings.c`, `STATUS.md`, `docs/FirstRun.md`,
  `docs/Servo.md` and `docs/ServoProgrammer.md`. 9 sources name the text
  as the tag words it, IOmcu for coprocessor, ESC STICK on MOTOR & ESC >
  PROGRAM, the alert `Protocol versions do not match. ARMED is blocked.`
  and SERVO TESTER on SETUP > OUTPUTS. The AS5600 board's OUT and GPO,
  the GPO strap and the board's check name build guide stage 4: the rows of
  `docs/Building.md` they cited describe the panel's knob, an MT6701 since
  0.21.0, and are gone.
- The configurator's notes name the panel as 0.21.0 shows it: the
  protocol alert `Protocol versions do not match. ARMED is blocked.`
  (German `Protokollversionen passen nicht zusammen. ARMED ist gesperrt.`),
  SERVO TESTER and PORT PWM on the PROG PORT entry of SETUP > OUTPUTS in
  place of SETTINGS > DUT > PWM TARGET. The German texts take the German
  panel's words: SERVO-TESTER, PROG-PORT and PORT-PWM with the hyphen, EIN
  and AUS, TRIMMUNG, WEG and UMKEHREN, ZENTRIEREN and FREIGEBEN, VERBINDEN,
  HV-SERVO, ANSCHLÜSSE for INTERFACES, and Pulsrate for the frame rate.

### Fixed

- Each time LOGS opens from the menu or returns from WI-FI, it reads the
  card's first page and selects the newest run. A run recorded while LOGS
  was closed is on the list without RESCAN. A file's import or plot view
  left open stays open, with the list behind it read again. The card was
  read on the first opening after a start only.

## 0.21.0 - 2026-10-18

0.21.0 is a testing release. Its minor number, 21, is odd. GitHub lists
it as a pre-release.

A bench on 0.20.0 loads the panel over Wi-Fi or over USB (Universal Serial
Bus), and the IOmcu over CAN (Controller Area Network) from the image the
new panel carries. CHECK FOR UPDATES on a 0.20.0 panel does not find
0.21.0: it reads `releases/latest`, which names the newest usable release,
v0.20.0. The panel's browser page accepts the upload with workarounds for three
faults in 0.20.0. The English page has a JavaScript syntax error, and the
browser sends the form without the file; the German page takes the
upload. JOIN HOME NETWORK can report `Join failed: password refused.` even with
a correct password; ACCESS POINT joins no network. A panel with Rotary
knob ON saved blanks at the knob's first poll after each start, takes CAN
off the link and can hold the touch controller in reset, so update that panel over
USB. The steps are in [First run, §1](docs/FirstRun.md#1-flash-both-boards):

1. `sha256sum -c SHA256SUMS` prints `OK` for each of the three files.
2. SETUP > APPLICATION, Language `DEUTSCH`, not saved; a panel in German
   skips this. The restart in step 4 starts 0.21.0 in the language saved.
3. With the bench SAFE, the supply output off and no log run open:
   LOGS > WLAN > ACCESS POINT. Join the network the screen names with its
   password, open `http://192.168.4.1/` and enter the access code.
4. Upload `rcbench-panel-v0.21.0.bin`. On the panel, hold `2 s HALTEN:
   INSTALL`. The panel writes the slot it does not run from, restarts and
   keeps 0.21.0 once the display and touch are up. Its settings in NVS
   (non-volatile storage) and its board drawing stay.
5. At link-up the panel finds another build on the IOmcu by SHA-256 (Secure
   Hash Algorithm) and raises `IOmcu runs a different build. Update it
   under SETUP > UPDATES.`. Hold START 2 s on the question on the menu, or
   `HOLD 2 s: UPDATE IOMCU` on SETUP > UPDATES, with the bench SAFE, the
   supply output off and the Wi-Fi radio off. The band then says `IOmcu
   updated to 0.21.0.`.

A panel with Rotary knob ON saved, or a bench without a phone or computer
on Wi-Fi, takes `rcbench-panel-v0.21.0.zip` over USB as for 0.19.0, and
step 5 follows. Flashing the individual parts with `write_flash @flash_args` keeps the settings,
Rotary knob ON included, which 0.21.0 reads from an MT6701 at 0x06;
`rcbench-panel-merged.bin` at 0x0 erases them. A bench on 0.19.0 loads the
panel over USB and the IOmcu over CAN; a new bench and a bench on 0.18.0
or older load both boards over USB. The link protocol stays 4.22, so both
boards link before and after the IOmcu's update. Upload and CAN update durations are not measured.

### Added

- SETUP > UPDATES has RELEASES: USABLE | TESTING (the same words in
  German, setting `upd_channel`, USABLE by default), kept with SAVE on
  SETUP. USABLE keeps the check on
  `https://github.com/subtilitas/rcbench/releases/latest`, which never names
  a pre-release. TESTING asks
  `GET https://api.github.com/repos/subtilitas/rcbench/releases?per_page=10`
  with `Accept: application/vnd.github+json` and
  `X-GitHub-Api-Version: 2022-11-28`, reads `tag_name` and `draft` of the
  10 newest releases by date, testing or usable, and takes the highest
  version among non-draft releases. The scan retains only the current tag
  and the highest version found. The answer needs status 200 and a
  `Content-Length` from 1 to 262144 bytes; the 10 newest releases on
  2026-10-18 were 108198 bytes. A `tag_name` that is missing, over 18
  bytes, not a plain JSON (JavaScript Object Notation) string, or not `v`
  and MAJOR.MINOR.PATCH in any of the 10 releases refuses the whole answer,
  each with its own second line under `Unexpected answer from GitHub.` A 403 or 429
  answer is `GitHub's request limit is reached: HTTP 403.`, with no retry.
  The same 30 s budget for the join, the address and the request applies.
  The start-up check and its reminder follow RELEASES. A switch of RELEASES
  hides the last check's result, so a release found on the other setting is
  not offered.
- On both settings a check offers only a release newer than the running
  build: a panel on testing release 0.21.0 with USABLE is not offered
  0.20.0. A running build whose version does not parse is offered nothing
  (`The panel's own version is not MAJOR.MINOR.PATCH: no update offered.`).
- The LOG VIEWER reaches every file on the card in pages of 48, newest
  runs first. PREV and NEXT (German `VORIGE` and `NÄCHSTE`) in the header
  row turn the page; they show only on a card of more than 48 files.
  Pages are cut from the top, so PREV with fewer than 48 entries ahead
  of the page, after a run was recorded, shows the first page. One page
  costs one walk of the card's root directory and holds 48 entries in
  memory. RESCAN reads the page shown again, and a page emptied by DELETE
  or a shrunk card shows the last page left.
- The LOG VIEWER list has a scroll bar 42 px (8.1 mm) wide at the right
  edge. Its thumb represents the visible rows as a proportion of the page.
  Touching the track centres the thumb there; dragging it scrolls the page.
- The LOG VIEWER header names the card by its FAT (File Allocation Table)
  volume label, read once per mount through `f_getlabel`
  (`CONFIG_FATFS_USE_LABEL=y`). A card without a label shows the name the
  card reports of itself, as before.
- The SERVO screen runs the installed-limit search: START LIMIT RUN on
  TEST's LIMIT RUN card, a 2 s hold while ARMED. On a SERVO PWM pin it searches from
  PULSE CENTRE to PULSE MIN and to PULSE MAX; on the programming port it
  reads the KST or Chaservo servo first, in a session of the programmer,
  and searches from the servo's NEUTRAL to its own PULSE LOWER and PULSE
  UPPER, never past them. A servo whose PULSE LOWER to PULSE UPPER lies
  outside the bench's PULSE MIN to PULSE MAX ends the run before anything
  is driven, `servo pulses outside MIN/MAX`, the bench left SAFE and both
  ranges named. The search runs in 10 us steps on INA3221 CH1's 50 ms
  windows, reports both endpoints in a `SERVOnnn.TXT` of its own, and changes
  nothing of the bench's own pulse range. It runs only with the INA3221 as
  the servo rail's meter, on a rail of 3.0 V or more in the last window
  (`SERVO RAIL UNDER 3.0 V OR NOT READ`), and on the bench's outputs only
  with an output bound as SERVO PWM; the line under the button names the
  output it drives and why it cannot start. The search and its protections
  read the current's magnitude, so a shunt fitted the other way round finds
  the same ends. The protections are active: 3.0
  A at every 1 ms sample, above 1.0 A for 400 ms, no window for 200 ms, 40 s
  a search, and a search's window without the rail voltage (`no rail
  voltage in a window`). A window without a current reading is not counted
  as a window. The supply's set points and output are held as at the start
  in every phase but the programmer's sessions.
- SERVO PULSES in the LIMIT RUN card's settings, KEEP or 1000-2000, for a servo on the
  programming port: 1000-2000 writes the servo's PULSE LOWER and PULSE
  UPPER to 1000.0 and 2000.0 us in the run's read session, before anything
  is driven, and reads them back. NEUTRAL is not written. It works with
  SEARCH ONLY and with SEARCH+PROG.
- SEARCH+PROG lowers LEFT ANGLE and RIGHT ANGLE of a KST or Chaservo servo
  on the programming port until neither end binds. The run takes the travel
  as linear in the pulse from NEUTRAL to PULSE LOWER and PULSE UPPER; that
  is not measured. Each bound side gets 2 writes: an overset 3 % above the
  share of travel at the first search's first bound pulse, which keeps the
  stop reachable, and the final value from the share the overset's search
  found free. A side free after the overset ends the run as FAIL, `no stop
  after the overset write`. At most 8 values are written a run. The
  register for each side is found from the run's first write. A later
  session that reads another type, REVERSION, other pulses or another range
  of values ends the run, `servo holds other values`. A run that ends while it waits for ARMED asks SAFE, so an
  ARM not yet taken does not arm the bench. A run's write refused before it
  is sent switches ENABLE WRITE TO SERVO off again. A write that fails once
  sent counts as written, so the box and the report offer RESTORE; a run
  that sent no write reports no backup. During a run the supply log writes
  no row and its time runs on. A run that fails inside a session completes LEAVE before ending the
  programmer's part of the run. A current reading of
  -32768 mA counts as 32768 mA in the protections. Without a PD mini a run
  on PROG PORT needs 4.8 V or more on the servo rail in the INA3221's last
  window, `PROGRAMMING: SERVO RAIL BELOW 4.8 V`. From a servo run's start,
  and from an automatic test's OPEN on, to the close of its file, Wi-Fi
  and an update wait. The FOUND and FREE boxes name the output the run
  started on. A PD mini that answers with its output off at a run's start
  stays off: switched on outside a session it ends the run, `supply or rail
  voltage changed`, and a run on PROG PORT does not start,
  `PROGRAMMING: PD MINI OUTPUT OFF`. A PD mini first heard after the
  start ends the run the same way, its output on or off, and no CONNECT
  goes to a PD mini the run did not start with. A search window
  under 3.0 V, the first one included, ends the run, `supply or rail
  voltage changed`. A run's `Backup:` line names the file
  its own first write saved, also when that write is sent and lost. No
  automatic test or limit run starts until the card has taken the last
  run's file open and close. RESTORE offers `Values
  before the limit run`, LEFT ANGLE, RIGHT ANGLE, PULSE LOWER and PULSE
  UPPER as the run found them; a session after the run saves its own backup
  file at its first write.
- A touch injector for the measurement bench: a Waveshare RP2350-Zero that
  answers as a GT911 at 0x14 and presses where a USB serial command says
  (`testbench/touch-injector`). It starts listen-only, names the line that
  carries SCL, and attaches only after `confirm scl=GP5`. The wiring check
  counts agreement over the transactions that name a line, and needs 20 of
  them and at least half of all; the verdict line reports them as
  `named=`. A panel built with `RCBENCH_TOUCH_INJECTOR=ON` reads 0x14 after
  the glass, merges both with the glass first, shows `INJECT` in the MODE
  chip, and counts a silent injector as lost touch. After 1000 ms without
  an answer it detaches the injector, so the glass alone decides touch and
  the heartbeat returns with the bench SAFE; it reads the product ID once
  every 1000 ms and re-attaches the injector on the first answer, with no
  contacts down. Release images are built without the option.
- The home tag that leaves SETUP for the menu with values unsaved opens a
  warning, `UNSAVED CHANGES`. It lists each value that differs from the
  stored one as `name: stored -> now`, 9 lines and `and N more` past 10
  changes. STAY closes it; DISCARD sets every value back through the path a
  key takes and opens the menu, and is refused while the bench is ARMED;
  SAVE asks for the write and opens the menu. A save asked (`WHEN IDLE`)
  opens no warning; a refused one does. STOP, the tool tiles and every
  screen the panel opens by itself pass without it. After a refused save,
  DISCARD also asks for a write of the values put back. The copy of the
  stored values takes 400 bytes of internal RAM; the heap left with the
  largest Wi-Fi mode up is 91,224 bytes.
- `tools/check_sizes.py --check` holds the files over 1,000 lines to
  `tools/check_sizes.txt`, one reason per file and a line count with a
  tolerance of 100 for six of them. It fails on an unlisted file over
  1,000 lines, a listed file at or under 1,000 and a count outside its
  tolerance. CI runs it with the tree checks.
- SETUP > UPDATES has an IOmcu section under its buttons: the version
  the IOmcu runs, the version of the image the panel carries, a line
  of state and `HOLD 2 s: UPDATE IOMCU`. The 2 s hold starts the
  update the link-up's question starts, also after that question was
  declined, and the progress returns to UPDATES. It takes what the question
  takes: another build, SAFE, the supply output off, the Wi-Fi radio wholly
  off and no panel install. Otherwise it is grey and the line names the
  first of 11 reasons that holds. After an image found on trial is kept,
  the panel compares the IOmcu's build with its own again, and after
  an update of an IOmcu of another protocol major ends, its next
  answer to the 1 s identity probe starts that comparison.
- Releases come in two kinds by the tag's minor number. An odd minor
  number is a testing release (0.21.x, 0.23.x), published as a GitHub
  pre-release and never marked latest; an even minor number is a usable
  release (0.22.x, 0.24.x), published as a full release and marked latest.
  The patch number carries fixes in either kind. `tools/release_kind.py`
  reads the tag in the form the panel's update check reads and prints
  `kind`, `prerelease` and `latest`; it exits 1 on a tag out of form.
  `release.yml` runs it before it waits for CI, which fails a tag out of
  form before anything is built, and again at the publish with the tags
  of the full releases GitHub holds then: a usable tag older than one of
  them is not marked latest, so `releases/latest` never moves back.
  Publish jobs run one at a time across tags.
  [Building](docs/Building.md#releases) states the rule.
- First run §1 names what a bench loads by the release it runs, and gives
  the load of a 0.20.0 bench in five steps: the panel over Wi-Fi through
  the German browser page, or over USB for a panel with Rotary knob ON
  saved, and the IOmcu's update over CAN that follows.

### Changed

- The TARGET row behaves the same on MOTOR & ESC and on SERVO: a tap opens
  SETUP > OUTPUTS on what the workbench drives, and the home tag there
  comes back to the workbench on the task the row was tapped on. From
  MOTOR & ESC OUTPUTS opens on the protocol the throttle's pins are bound
  as (the overview while they are bound as several or none is known),
  from SERVO on what the row shows (the PROG PORT entry while the IOmcu
  drives the port, SERVO PWM while it drives the outputs, the overview
  while the target is not known), not on the TARGET setting; from SETUP's
  tile on the overview. The row keeps its locks: ARMED, a sweep or a run,
  the servo programmer holding the port.
- OUTPUTS lists the IOmcu's programming ports as outputs: its protocol
  list ends in one PROG PORT entry per port the IOmcu reports (1 today, at
  most 4; one while the count is not known; none for an IOmcu older than
  protocol 4.13), its rows 41 px tall instead of
  46 px so 9 rows fit. The entry shows the port's pin lit and read-only
  (`PIN GP13`), what the port carries (`CARRIES SERVO PWM AND KST/CHASERVO
  PROGRAMMING`; no throttle protocol), and on port 1 SERVO TESTER (OUTPUTS
  | PROG PORT) and PORT PWM (ON | OFF) as segments, locked under the
  SERVO screen's rules with the reason under them. These two are the one
  home of the PWM target and Port PWM settings. The servo programmer's
  locked line reads `Set SERVO TESTER to PROG PORT on SETUP > OUTPUTS.`.
  OUTPUTS and PICK A PIN hold every reported port's pin and check the PWM
  slice rule against each, as the IOmcu does.
- SUPPLY is a workbench with the LIVE | SETTINGS strip (German `LIVE`,
  `OPTIONEN`) of MOTOR & ESC and SERVO, two tabs of 112 x 24 px at the top
  left. The SETTINGS button at the top right and the overlay's CLOSE are
  gone: SETTINGS is a tab, its page takes the left column under the strip,
  and the menu's tile opens LIVE. A tab switch closes an open keypad
  unchanged; while the question about a live output is open, the strip
  takes no tap. The header (source, ONLINE or NOT ANSWERING, the range)
  is the row right of the strip and stays in sight on both tasks and under
  the keypad and the question. PLOT | TABLE sit under the strip on LIVE,
  and the rail's four cards are 54 px high from y 38. The title SUPPLY
  SETTINGS (German `NETZTEIL-OPTIONEN`) is removed. A frame of the
  `supply` mode costs 8,034 cache-line fills (8,580 before), a full repaint
  30,543 (31,606).
- The menu tile ANALYSER and the title of its screen read RECEIVER, in
  English and in German. The SETUP category and tile APPLICATION read PANEL
  (German `ANWENDUNG` reads `PANEL`). The identifiers `SCREEN_ANALYSER` and
  `analyser_screen_*`, the render view names and the help page file
  `analyser.md` keep their names.
- The 8 menu tiles carry new lines under the name, 2 rows of at most 23
  characters: MOTOR & ESC `drive, V/A, rpm`, SERVO `travel, current,
  program`, SUPPLY `set and log V/A`, LOGS `runs and files`, RECEIVER
  `S.BUS, PPM, frames`, BATTERY `cells, iR, mAh`, BALANCE `vibration,
  phase`, SETUP `pins, sensors, panel`. The German lines are in
  `docs/Screens-de.md`.
- SETUP > INTERFACES shows its 26 settings under 4 headings: I2C BUS, PHASE
  TAP, BALANCE SENSORS and SUPPLY (German `I2C-BUS`, `PHASENABGRIFF`,
  `BALANCE-SENSOREN`, `NETZTEIL`). A heading is a row of its own, 54 px at
  the 58 px pitch, with no keys; the list is 30 rows long.
- The RP2350 board is named IOmcu (German `der IOmcu`) in the panel texts,
  the help pages, the configurator and the documentation. It was called the
  coprocessor (German `Koprozessor`). Upper-case texts read `IOMCU`, for
  example `IOMCU UPDATE`. Identifiers, file names, CAN page names and the
  entries of released versions keep their wording.
- The alert for an IOmcu on another build names the place of the update:
  `IOmcu runs a different build. Update it under SETUP > UPDATES.` (German
  `IOmcu nutzt einen anderen Build. Update unter SETUP > UPDATES.`). It said
  that an update is available in the menu.
- Band titles follow their tiles: SETUP (was SETTINGS), LOGS (was LOG
  VIEWER) and WI-FI (was FILES & UPDATE), English in both languages.
- SETUP has a WI-FI tile between PICK A PIN and UPDATES, line `NETWORK,
  FILES, UPLOAD` (German `NETZWERK, DATEIEN, UPLOAD`). It opens the WI-FI
  screen, which LOGS' WI-FI button opens too. WI-FI's home tag returns to
  the screen that opened it, and so does CLOSE on PANEL UPDATE after an
  upload's install failed. UPDATES' `Stopped:` line for it reads `Stopped:
  the WI-FI screen is using Wi-Fi.`
- The home tag climbs one level on PROGRAMMER and LOGS, as their BACK
  does: a device page to its protocols, a maker's models to the makers, a
  list to the classes, the plot to the import, the import to the file
  list. Over the RUN warning it is CANCEL, over the manual steps OK, over
  the DELETE question CANCEL. A stick run under way ends as ABORT ends it,
  and its result stays on the page. The home tag leaves PROGRAMMER from
  the classes and LOGS from the file list.
- The band's chips use their 24 px label inset until a row would reach
  x 226, where MOTOR & ESC's home tag ends, the widest. ARMED with a FAULT
  code still reaches under that tag, to x 224, in German x 216.
- UPDATES' hint without a home network reads
  `Save a network under SETUP > WI-FI.` (German
  `Speichere ein Netzwerk unter SETUP > WI-FI.`).
- `ram_budget.py --check-doc` holds the PSRAM .bss table in Performance
  and its German page to the build's map file: each object
  `psram_bss.lf` names, the count, the total and ESP-IDF's own 13,742
  bytes.
- `stack_check.py --iomcu --check-doc` holds the count of calls through a
  register reachable from core 0's `main` in both Performance pages, and
  core 0's sentence in `STATUS.md`.
- Run logs are named by the writer that made them: `SERVOnnn.CSV` and
  `SERVOnnn.TXT` for the automatic servo test and the limit run,
  `ESCnnn.CSV` for a switch of the throttle outputs to ARMED (MOTOR & ESC, a
  stick run on PROGRAMMER), `BENCHnnn.CSV` for a switch of the surfaces to
  ARMED from SERVO and for a SUPPLY run. With an IOmcu older than
  protocol 4.18 every switch to ARMED covers the throttle outputs, so a
  switch to ARMED from SERVO writes `ESCnnn.CSV`. The numbers 001 to 999 are
  one series across the three names: a run takes one above the highest
  number on the card under any name, and a card holding a number 999 takes
  no further run. A card holding only `BENCHnnn` files continues above their
  numbers. The LOG VIEWER lists, pages and deletes all three, newest number
  first across the names, opens on the highest number, and deletes a run's
  report under the run's own name. Two runs with one number, which only a
  card edited on a computer holds, follow by name. Its empty card reads
  `Runs are saved as BENCHnnn, ESCnnn or SERVOnnn.CSV.` Firmware 0.20.0 and
  older numbers runs above the highest `BENCHnnn` file only: going back to
  it on a card written since can give a run a number that an `ESCnnn` or
  `SERVOnnn` file already carries, and nothing is overwritten.
- The LOG VIEWER tab reads `FILES 1 TO 48 OF 200` (`DATEIEN 1 BIS 48 VON
  200`) on a card of more than one page.
- The LOG VIEWER draws the rows of a page newest run first, the order the
  pages run in, where it drew them by name.
- After DELETE the LOG VIEWER keeps the scroll and selects nothing, so
  DELETE and OPEN are grey until a row is chosen; it selected the page's
  newest run, which can be out of sight.
- The panel's directory walk reads a directory through FatFs `f_readdir`
  and takes each file's size from the directory entry. The 48 `stat`
  calls a LOG VIEWER listing made are gone; on a card of 999 runs each of
  them read up to 63 directory sectors.
- OUTPUTS and PICK A PIN open on the overview on every visit: OFF selected,
  every bound pin named by its protocol in full-brightness text. A tap on a
  pin changes nothing and writes nothing until a protocol is picked in the
  list; picking OFF goes back to the overview. The line under the list reads
  `CHOOSE A PROTOCOL, THEN TAP PINS` (German
  `PROTOKOLL WÄHLEN, DANN PIN TIPPEN`). OUTPUTS shows no pin count and PICK
  A PIN no PINS table on OFF. OFF stays selected across leaving the screen
  and read-backs. A change of board, such as an IOmcu that answers or
  is swapped during the visit, selects OFF whatever was selected, so a
  protocol picked before is not carried to it. Opening either screen writes
  nothing to the IOmcu.
- A value stepped back to the one stored is no change: SAVE returns to
  `SAVED`, and a write asked for and not yet taken is dropped. After a
  refused save the label stays `NOT SAVED` or `SAVE` until a save
  succeeds.
- The bench configurator describes release 0.20.0. Every repository source
  of its data is a file and line at the tag `v0.20.0`; 24 sources carry the
  line of that tag, in `STATUS.md`, `docs/Building.md` and
  `docs/FirstRun.md`. Release 0.20.0 adds no bench function.
- The automatic servo test on the INA3221 ends ABORTED after 200 ms without
  a window, `no INA3221 window for 0.2 s`, in place of 500 ms. The limit
  run shares the figure (`SERVO_TEST_WIN_STALE_MS`).
- A servo run's `SERVOnnn.TXT` report counts as an open log run until the
  card has closed it, as its CSV does: Wi-Fi and an update wait for it, and
  the log viewer neither lists nor opens it while it is written.
- The SERVO settings' line that says the setup is not saved spans the
  card: the German text is 296 px wide.
- The panel's texts are reworked: 846 English and 895 German strings change
  wording in `shared/ui/ui_text.def` and `shared/ui/ui_text_de.c`, and one
  string, `MO_THROTTLE`, is new. The pages that quote a string show the new
  wording, and `docs/Language.md` lists the German terms that change, among
  them VERBINDUNG for the link, ZUORDNUNG for a binding, GAS for the
  throttle and FIRMWARE for an image.
- SERVO is a workbench. A strip under the band holds LIVE, TEST, PROGRAM
  and SETTINGS (German `LIVE`, `TEST`, `PROGRAMMIEREN`, `OPTIONEN`), 112 px
  a tab; the tile
  opens LIVE, each task keeps its page for the session, and a tab switch is
  no navigation level. LIVE holds the dial. TEST holds two run cards,
  AUTOMATIC TEST and LIMIT RUN, each with a summary line, its start hold,
  the last result and its file; the card's SETTINGS opens the run's own
  settings one level down, and the home tag closes them. SETTINGS holds the
  pages OUTPUT, SWEEP (CURVE, SPEED, RANGE) and DUT (NAME, REPORT, ENC
  CENTRE, PORT PWM).
- SERVO's TARGET row on the output card reads `protocol pins`
  (`SERVO PWM GP2 GP4`, `PROG PORT GP13`) and is the control that picks
  the target: a tap opens OUTPUTS / PROG PORT. It is locked while ARMED,
  during a sweep or a run, and while the servo programmer holds the port.
  PWM TARGET leaves the DUT page, and AS5600 leaves it for SETUP >
  INTERFACES alone.
- SERVO > PROGRAM lists the programmers from one table,
  `shared/ui/prog_registry.c`, a row each: its name, and what it drives
  with the pin. The one row, `KST and Chaservo servos` (German `KST- und
  Chaservo-Servos`) with `PROG PORT GP13`, opens the KST and Chaservo
  programmer over the left column, one level down. CLOSE or the home tag
  returns to the list; while the port is in programming both open LEAVE
  PROGRAMMING, and over an editor in the programmer the home tag closes the
  editor. A row whose capability the IOmcu does not report is dimmed with
  its reason, `IOMCU HAS NO SERVO PWM`, and opens nothing: with no IOmcu
  answering, the KST row too. A row whose port another row's programmer
  holds reads `PORT IN USE`. A list of more than 9 rows gets SEARCH,
  more than 8 rows shown get group headings, and a list taller than the
  page pages with `^` and `v`. Back on SERVO with the port held, the
  programmer is open on PROGRAM.
- Programming is on the workbenches: ESCs on MOTOR & ESC > PROGRAM, servos
  on SERVO > PROGRAM. The PROGRAMMER tile and its screen are gone. The menu
  is a grid of 4 x 2 tiles of 190 x 204 px by kind: MOTOR & ESC, SERVO,
  SUPPLY and LOGS in the first row, ANALYSER, BATTERY, BALANCE and SETUP in
  the second. A fourth workbench or instrument fails the build at 4
  columns.
- MOTOR & ESC > PROGRAM lists the ESC programmers from the table SERVO's
  list comes from. Its one row, `ESCs by throttle stick` (German `ESCs per
  Gasknüppel`) in the group STICK MENU (German `STICK-MENÜ`), opens ESC
  STICK full width: over the left column, the rail and the tabs, one level
  down. In place of the tabs the strip row holds the output strip, `TARGET
  DSHOT300 GP0 GP1   SUPPLY 7.60 V  1.00 A   SAFE` (German `ZIEL`,
  `NETZTEIL`), at most 97 characters. Opening ESC STICK on a bench that
  is not SAFE switches it to SAFE. The home tag climbs ESC STICK one
  level at a time, then closes it to the list; leaving MOTOR & ESC ends a
  run, switches the bench to SAFE and closes the session.
- MOTOR & ESC is a workbench. The strip holds LIVE, PROGRAM and SETTINGS
  (German `LIVE`, `PROGRAMMIEREN`, `OPTIONEN`), 112 px a tab; the tile opens LIVE, and LIVE keeps
  PLOT or TABLE across a switch. LIVE holds the plot or the table and the
  throttle; PLOT, TABLE, the poll rate and the link's errors sit on a line
  under the strip. SETTINGS holds the 8 ESC / BENCH settings under PACK,
  MOTOR and THROTTLE OUTPUT (German `AKKU`, `MOTOR`, `GASAUSGANG`), each
  set on a keypad. A value is in force at once and asks for a write, which
  the panel makes when the bench is SAFE and idle; the write takes every
  unsaved value, SETUP's included. A line under the rows names the store's
  state: `SAVED`, `SAVE PENDING`, `NOT SAVED` or `SETUP CHANGES NOT SAVED`.
  Idle pulse and Full pulse take a value only on a SAFE bench with ARM not
  held, `Set on a SAFE bench only`. Over the keypad the home tag closes it; otherwise it
  leaves and the bench switches to SAFE. The rotary knob moves the throttle
  on LIVE only.
- ESC / BENCH leaves the SETUP hub, which holds APPLICATION, INTERFACES,
  OUTPUTS, PICK A PIN, WI-FI and UPDATES, with 3 slots free.
- MOTOR & ESC's TARGET row moves from the throttle panel to the top of the
  CONTROL card and names the protocol with the pins, `DSHOT300 GP0 GP1`,
  in a box of 18 characters: `MIXED` for two or more protocols, `NO MOTOR
  PIN` and `PINS NOT READ` in the warning colour. A tap opens OUTPUTS, and
  OUTPUTS' home tag returns to MOTOR & ESC on the task it left. The row is
  locked while the bench is not SAFE, while ARM is held and while the servo
  programmer holds a port.
- SUPPLY's voltage and current caps are no longer set on SERVO. TEST and
  DUT show them read-only, `Caps 21.00 V 5.00 A: SUPPLY > SETTINGS`.
- The limit run's report and box name the output with its protocol,
  `SERVO PWM GP2`. The automatic test's report heads its limit section
  `AGAINST THE PASS/FAIL LIMITS`.

### Removed

- SERVO's own choice OUTPUTS / PROG PORT behind its TARGET row, and the
  PORT PWM row of SETTINGS > DUT; both settings are set on OUTPUTS' PROG
  PORT entry.
- The modelled ESC and SERVO classes of the PROGRAMMER screen, with their
  CONNECT, READ and WRITE on the panel's own copy of a device. Their
  parameter tables for BLHeli_S, AM32, ESCape32, VESC and Hitec D-series
  stay as data (`shared/ui/prog_models.c`); no PROGRAM list has a row for
  them.

### Fixed

- The home tag on SUPPLY, WI-FI, OUTPUTS and PICK A PIN climbs one level a
  tap, as on MOTOR & ESC, SERVO, SETUP and LOGS. On SUPPLY it drops the
  change a question holds, as CANCEL does, then closes a keypad with the
  value unchanged; SETTINGS is a task of its strip, no level, and the tag
  leaves from it as from LIVE. On WI-FI it climbs from a keyboard to the
  network list, keeping nothing typed, and from the list to the buttons;
  over the question about an uploaded image it is CANCEL, and a second tap
  while the image is still there leaves. On OUTPUTS
  and PICK A PIN it closes the open protocol list, choosing nothing. The
  first tap left the screen before, and a typed SSID or password went with
  it. A SUPPLY drag that ends without its finger lifting, at the home tag
  under a second finger or a contact the touch controller loses, asks no
  question.
- A switch to ARMED with the IOmcu connected is refused while the IOmcu
  does not hold the panel's Idle pulse and Full pulse: the CHAN_CFG read
  refused, Idle pulse not below Full pulse, the write refused, or an
  acknowledgement whose throttle channels stored another pair. Each has its
  own text, which names what to change (`No pulse range from the IOmcu.
  Update the IOmcu firmware, then hold ARM again.`, `Idle pulse is not below
  Full pulse. Change one, then hold ARM again.`, `The IOmcu rejected the
  pulse range. Change Idle pulse, Full pulse or OUTPUTS.`, `The IOmcu holds
  another pulse range. Change Idle pulse or Full pulse.`, in German as
  well). The refusal ends at the first synchronization that confirms the
  pair is in force after an edit, a binding written on OUTPUTS or PICK A
  PIN, or a link-up.
  A refused pair ran the throttle on the IOmcu's own range before.
- An Idle pulse or Full pulse edit published while the frame that switches
  to ARMED is on the wire switches the bench to SAFE again in the next
  exchange, with `Pulse range not yet sent to the IOmcu. Hold ARM again.`.
- A switch to ARMED with the IOmcu connected is refused while an Idle pulse
  or Full pulse edit is still owed to it, with `Pulse range not yet sent to
  the IOmcu. Hold ARM again.` (German `Pulsbereich noch nicht an den IOmcu
  gesendet. ARM erneut halten.`). The frame that switches to ARMED carries
  no CHAN_CFG, and an edit reaches the IOmcu at the first poll 300 ms or
  more after it, so a switch that won the race ran the throttle on the
  range held before the edit. The panel asks before CLEAR, writing nothing,
  and again after it. The bench stays SAFE, ARM is held again, and STOP is
  unchanged. The update is complete when the IOmcu acknowledges the pair
  or a read shows that the page already holds it. An unanswered read or
  write leaves it pending. Link-up requires synchronization again at the
  first poll.
- Performance and its German page give `log_viewer_screen`'s PSRAM .bss
  as 35,400 bytes and the 17 objects' total as 162,904 bytes, as the
  ESP-IDF v5.4 build places them.
- Performance, its German page and `STATUS.md` give 133 calls through a
  register reachable from core 0's `main`, the figure of the image CI
  builds with arm-none-eabi-gcc 13.2.1; ARM GNU 14.2 gives 142.
- `hardware/docs/IOBoard.md` cites `STATUS.md` by section and item name
  instead of by line, so a coverage table that grows does not move the
  citations. Its capability-word rows state that the panel reads the word
  at bring-up, at each link-up and after a SENSE set-up the IOmcu
  takes.
- SETUP, APPLICATION, Rotary knob ON no longer blanks the panel. 0.20.0's
  knob read an AS5600 at 0x36 on the panel's I2C (Inter-Integrated Circuit)
  bus, and 0x36 is one of the CH422G I/O expander's command addresses: the
  register pointer the knob wrote became the expander's output byte, which
  switched the backlight off, took CAN (Controller Area Network) off the
  link and could hold the touch controller in reset, until a restart. The
  knob is an MT6701 at 0x06: each poll reads 0x03 (angle bits 13 to 6),
  0x04 (bits 5 to 0) and 0x03 again, one byte each with a 5 ms timeout,
  every 10 ms, and every 100 ms while it does not answer. A poll whose two
  0x03 bytes differ is no reading. While the knob has no reference, an
  address-only probe comes first, which the bus driver does not log. A
  clockwise turn seen from the chip's top raises the value on the -STD
  part with DIR at 0; a step is 360/16384 deg. The panel refuses to put the
  knob, or any device of the builder's, at an address the board answers at
  on that bus, 0x14, 0x20 to 0x27, 0x30 to 0x3F and 0x5D, or at the I2C
  reserved 0x00 to 0x03 and 0x78 to 0x7F
  (`shared/bench/include/panel_i2c.h`). With no sensor fitted, Rotary knob
  ON probes 0x06 every 100 ms; in the host tests' bus model that changes
  nothing else, and on the panel it is not measured. The setting's help
  line reads `MT6701 turns the active slider` (German `MT6701 dreht den
  aktiven Regler`).
- A HOLD on the SERVO screen that reaches the control task more than
  500 ms after the far end last took one keeps the release it owes. The
  pause ends there, the screen shows the surfaces released, and the next
  pass writes the range and the centre pulse; a SWEEP asked next waits for
  that centre. The release was dropped on that path: no centre was written,
  a SWEEP asked next started where the surfaces had rested, and a HOLD
  naming a frame rate above the one in force (50 Hz by default) still
  sent its FRAME_HZ write. A control-task pass longer than 500 ms, or HOLD
  repeats left unanswered with the link up, led there. The far end's
  500 ms channel timeout rested the surfaces either way.
- OUTPUTS and PICK A PIN no longer offer a SERVO PWM or MOTOR PWM pin that
  the IOmcu's slice and compare-register rules refuse, which ended in
  `LAST WRITE: REFUSED` with no reason.
  A pin on the programming port's PWM slice (GP28 while the port holds
  GP13, both slice 6) and a pin on the compare register of a pin bound as
  PWM (GP16 beside GP0, and the pairs GP1/17, GP2/18, GP4/20, GP5/21,
  GP6/22) are held: grey, the cell `SLICE OF GP13` or `PWM CH OF GP0`, and
  a tap puts `GP28: PWM SLICE OF PROG PORT GP13` or `GP16: SAME PWM CHANNEL
  AS GP0` under the protocol. The panel decides with the IOmcu's own
  `out_pwm_same_slice()` and `out_pwm_same_compare()`
  (`outbind_pwm_clash()`). DShot and PPM are offered both pins.
- The LOG VIEWER's footer buttons are reachable while an alert shows. They
  sat at body y 392 to 433 on the file list and 390 to 431 on the plot,
  under the alert band (body y 398 to 431), which takes the touches there;
  the import view's ran 16 px into it. Every footer sits at body y 352 to
  393, 4 px above the band. The file list shows 6 rows instead of 7, and the
  plot is 242 px high instead of 276.
- The INJECT mode chip of a panel built with `RCBENCH_TOUCH_INJECTOR=ON`
  opens a bubble with two paragraphs: where touch comes from, the I2C
  address 0x14, how old touch counts, and what a silent injector does
  through the 200 ms, 500 ms and 1000 ms steps to the detach and the probe
  that re-attaches it. It showed the title alone. The released image holds
  neither the mode name nor the text.
- Upload on the English page of the browser access works. The script of
  the page wrote the texts `The file is larger than the panel's slot.` and
  `The upload broke off.` inside single quotes unescaped; the apostrophe
  of the first text ended the string, the script did not parse, the form had
  no handler, and the browser sent the form itself: it went to `/?` and
  the file was dropped. The German page was not affected. The writer
  `wa_out_js()` escapes backslash, `'`, `"`, `<` (as `\x3c`), control
  characters, and U+2028 and U+2029 in every text inside the script. The
  file input is `required`, so Upload with no file chosen shows the
  browser's own message. An answer other than HTTP 200 with an empty body
  (403 stale cookie, 503 access closed) shows `The panel did not take the
  upload: HTTP 403.` (German: `Das Panel hat den Upload nicht angenommen:
  HTTP 403.`) and the progress bar ends on every answer and on a broken
  connection. `test/host/check_wa_page.py` hands every script of both pages
  to `node --check`; the CI host job runs it.
- The start-up check of 0.20.0 can end with `Join failed: password
  refused.` on a correct password, and JOIN HOME NETWORK pressed after it
  joins. One auth-class drop of the station ended a join: ESP-IDF reports
  a wrong password and a key handshake answered late with the same
  reasons, 15 and 204. A join ends as `password refused` after 3
  auth-class drops in a row within 20 s (`WA_AUTH_TRIES`, `WA_JOIN_MS`);
  a single one connects again, and any other drop sets the count back to
  0. A join that reaches 20 s ends as `password refused` when its last
  drop was auth-class, and as `network not found` after any other drop or
  none. The GitHub check, the download and JOIN HOME NETWORK count alike.
  Every drop goes to the serial log as one line with its reason number.
- The panel's picture can sit 17 px to the left, with the tail of each
  line wrapped one line down, until the panel restarts. It happens after a
  frame whose bounce-buffer refill interrupt is held off for more than
  512 us, which a main-flash operation on a scanning panel does for its
  whole length: a settings save, the board drawing's keep, a panel update.
  ESP-IDF v5.4 and v5.5 restart the scan at the first VBlank (vertical
  blanking interval) interrupt after the operation ends, which can be
  mid-frame, through a DMA (direct memory access) link that skips 17 px of
  an LCD (liquid crystal display) FIFO (first-in, first-out buffer) they
  have just emptied. The panel links a copy of that driver, written at
  configure time by `tools/patch_rgb_driver.py`, in which every restart is
  the clean start of boot: the first whole frame after a restart is in
  place. The console logs each restart as
  `display: scan restarted, N since start`.
- `tools/stack_check.py` counts the chain through `cu_port_exchange()` in
  the control task's depth. The IOmcu update's requests go through
  that port, which recovers the bus and then calls `exchange()`; the
  check followed only `port_exchange()` and counted the other call as
  followed (`PORT_CALLS`).
- `tools/stack_check.py` reports each task's deepest chain with no
  function on it twice, whatever the functions' addresses. The check kept
  a depth cut short where a chain met a function already on it, and gave
  that depth to every later caller, so a chain through a cycle read up to
  416 bytes low: `main_task` 5,024 bytes for 5,440, `control_task` 4,032
  for 4,448, `fetch_task` 2,400 for 2,816, `log_task` 2,992 for 3,408. The
  check splits the call graph into its strongly connected components,
  keeps the depth of each function entered from outside its component, and
  tries every way through a component. The `runlog` task's stack is 4,608
  bytes, 256 more: its deepest chain is 80 bytes over the limit of its
  4,352-byte stack.

## 0.20.0 - 2026-10-15

To update from 0.19.0, flash only the panel over USB (Universal Serial Bus). A 0.19.0 panel takes no image over Wi-Fi: ACCESS POINT
stops with `Wi-Fi did not start.` as it is pressed, and the internal RAM (random-access memory) estimate indicates that
JOIN HOME NETWORK also fails.
The panel takes the parts from `rcbench-panel-v0.20.0.zip` with
`esptool.py --chip esp32s3 -p PORT write_flash @flash_args`, which keeps the
settings in NVS (non-volatile storage) at 0x9000, or
`rcbench-panel-merged.bin` at 0x0, which erases them; a browser flasher such
as the ESP Web Tool writes the merged image. Both writes end with the
application, about 2.1 MB from 0x0, and keep the stored board drawing at
0x7E0000.

The coprocessor needs no USB update: at link-up the 0.20.0 panel
finds another build on it by SHA-256 (Secure Hash Algorithm), and the menu
offers the update over CAN (Controller Area Network) from the image the
panel carries, behind a 2 s hold of START, while the bench is SAFE with the
supply output off. The update writes the slot the coprocessor does not run
from, and its bindings stay in the store. For a coprocessor that did not receive the
0.19.0 USB update the band says `coprocessor takes no update over CAN --
load it once over USB`, and it takes `rcbench-iomcu-install.uf2` from
`rcbench-iomcu-v0.20.0.zip`.

A new bench and a bench on 0.18.0 or older load
both boards over USB, as for 0.19.0. The steps are in [First run,
§1](docs/FirstRun.md#1-flash-both-boards). From 0.20.0 on, the panel
installs a release over Wi-Fi or downloads it from GitHub on UPDATES. The
link protocol stays 4.22; the coprocessor's sources are those of 0.19.0
apart from the version. The CAN update duration is not measured.

### Added

- The bench configurator lists 2 more functions of the base setup: the panel
  update and the card files in a browser over Wi-Fi (the FILES & UPDATE
  screen), and the coprocessor firmware update over CAN (Controller Area
  Network) from the panel. Neither needs a part beyond the panel and the
  coprocessor; the panel update needs no microSD card. The base setup runs
  12 functions.
- Web help for the panel at
  [subtilitas.github.io/rcbench/help/](https://subtilitas.github.io/rcbench/help/),
  in English and German, published to GitHub Pages beside the bench
  configurator. `tools/help_site.py` builds it from `help/content/` and the
  screenshots of `tools/render_ui.py`, with no package outside the Python
  standard library. Its format is in `help/site/FORMAT.md`. The pages carry
  no script and load nothing from other servers. The README in both
  languages and the configurator's footer link to it; the footer link adds
  0.2 kB to the configurator's first load, 249.1 kB of 250.0 kB.
- `tools/help_site.py --check` in CI (continuous integration) fails on a
  screen without a page in either language, a screenshot that
  `render_ui.py` does not render or that has no PNG (Portable Network
  Graphics) file in the page's language, an English and a German page whose
  headings or screenshots differ, a link to a missing page or heading, and
  Markdown outside the subset.
- SETUP has an UPDATES tile, which opens the UPDATES screen. CHECK FOR UPDATES joins the home network kept
  on FILES & UPDATE, sends one HTTPS (hypertext transfer protocol over
  transport layer security) request to
  `https://github.com/subtilitas/rcbench/releases/latest`, reads the newest
  release's tag from the redirect's `Location` header and
  switches the radio off again, within 30 s for the join, the address and
  the request. The card then says `Version 0.20.0 is available.`,
  `Up to date: this panel runs 0.19.0.` or why the check failed. The tag is
  read strictly: `v`, then MAJOR.MINOR.PATCH, digits only, each 0 to 65535
  in at most 5 digits without a leading zero.
- REMINDER AT START (setting `upd_remind`, on by default) runs the same
  check once after each start, at the first moment the bench is SAFE with
  the supply output off, no log run open, FILES & UPDATE closed and no
  coprocessor update offered or running, and within 10 min of the start.
  When it finds a newer release, a reminder opens on the menu with IGNORE
  NOW (until the next start), NEVER REMIND ME (switches the setting off and
  saves it) and HOLD 2 s: DOWNLOAD & INSTALL. It waits while the bench is
  ARMED, the supply output is on, or the coprocessor's update question or
  progress is up.
- HOLD 2 s: DOWNLOAD & INSTALL, on UPDATES and on the reminder, downloads
  `SHA256SUMS` and `rcbench-panel-vX.Y.Z.bin` of the release found over
  HTTPS into PSRAM (pseudo-static random-access memory), following at most
  3 redirects and only to `github.com`, `release-assets.githubusercontent.com`
  and `objects.githubusercontent.com`. The image's SHA-256 must equal its
  `SHA256SUMS` line and the image passes every check an uploaded one does;
  then the install runs as INSTALL runs it. The download takes 180 s at
  most from the hold, ends on CANCEL, STOP, ARMED, the supply output, a log
  run or a board drawing being fetched, and writes nothing before every
  check has passed. A download and the coprocessor's update exclude each
  other as an install and the update do.
- The panel checks HTTPS servers against ESP-IDF's (Espressif
  Internet-of-Things Development Framework) bundle of common certificate
  authorities (16,984 bytes), with mbedTLS's memory in PSRAM. The panel
  image grows by 127,856 bytes, and the free static internal RAM goes from
  42,806 to 40,174 bytes. How long the check and the download take on a real
  network is not measured.
- A radio start that fails logs the step, the error's name and the free
  internal heap with its largest block. The panel logs the free internal
  heap, its largest block and the free PSRAM once at start-up.
- `tools/ram_budget.py` estimates the internal heap left with each Wi-Fi
  mode up from the panel build, the panel's task stacks, queues and
  buffers and three allowances, and fails under 32,768 bytes. CI runs it
  after both panel builds; on ESP-IDF v5.4 it holds the table in
  [Performance](docs/Performance.md#internal-ram).
- First run §1 lists the USB files for each running release and describes
  the panel-only update of a 0.19.0 bench in four steps. It explains what
  each panel flash preserves and the coprocessor update over CAN that
  follows.

### Changed

- SETUP opens on a page of 3 by 3 tiles in the menu's style: ESC / BENCH,
  APPLICATION and INTERFACES with their number of settings, and OUTPUTS,
  PICK A PIN and UPDATES with a line each; 3 slots are free. A category's
  list spans 776 px of the panel's 800 and shows 6 rows, over a strip with
  the category's name, RESET CATEGORY and SAVE that ends 4 px above the
  alert band. The home tag climbs one level: from a list
  to the tiles, from OUTPUTS, PICK A PIN and UPDATES to the tiles, from the
  tiles to the menu. SAVE shows on the tiles as on every list. The texts
  `PINS: A LIST OR THE BOARD` and the UPDATES key are gone; the tiles add
  `PROTOCOLS AND PINS`, `ON THE BOARD DRAWING` and `RELEASES ON GITHUB`.
- Every menu tile's icon is centred in its box above the tile's name. On 0.19.0 the icons of MOTOR & ESC, SERVO, ANALYSER, LOGS, SETUP
  and PROGRAMMER sit 15 px right of the name, and those of SUPPLY, BATTERY
  and BALANCE 15 px higher than the others.
- Screens describes the menu's MODELLED mark per tile, in English and
  German. The mark follows the capability bits the coprocessor reports and
  the sensors enabled on SETUP under INTERFACES; it does not classify each
  value. MOTOR & ESC goes without it when the coprocessor drives ESCs (electronic speed controllers) and
  holds an INA228 set-up enabled on SETUP, SERVO when it drives servo PWM
  (pulse-width modulation) outputs, SUPPLY when the PD mini is enabled.
  ANALYSER, BATTERY, BALANCE and PROGRAMMER carry it in this release; LOGS
  and SETUP never do. With no coprocessor answering, MOTOR & ESC and SERVO
  carry it too.
- The bench configurator describes release 0.19.0. Every repository source
  of its data is a file and line at the tag `v0.19.0`; 23 sources carry the
  line of that tag, in `STATUS.md`, `docs/Building.md` and
  `docs/FirstRun.md`.

### Fixed

- ACCESS POINT fails on 0.19.0 with "Wi-Fi did not start." the moment it
  is pressed: internal RAM (random-access memory) cannot hold the Wi-Fi
  driver's static buffers, 51,200 bytes of DMA-capable (direct memory
  access) memory that `esp_wifi_init()` takes. By the same estimate a home
  network, the network search and the release check fail the same way.
  The zero-initialised data of 15 screen, card and page objects, 161,340
  bytes, and that of lwIP (lightweight IP stack) and the Wi-Fi driver's
  libraries, 13,742 bytes, move to PSRAM. The internal heap at start goes
  from 126,768 to 299,320 bytes, and the heap left with the largest Wi-Fi
  mode up from an estimated -81,168 to 91,384 bytes. The free heap on a
  panel and the frame rate with the screens' state in PSRAM are not
  measured.

## 0.19.0 - 2026-10-15

Flash both boards over USB (Universal Serial Bus) when setting up a
new bench or updating from 0.18.0 or older. The coprocessor takes
`rcbench-iomcu-install.uf2` from `rcbench-iomcu-v0.19.0.zip` on its
`RP2350` drive in BOOTSEL mode: the partition table and the image in slot
A. The panel takes the parts from `rcbench-panel-v0.19.0.zip` with
`esptool.py --chip esp32s3 -p PORT write_flash @flash_args`, which keeps
the settings in NVS (non-volatile storage) at 0x9000, or
`rcbench-panel-merged.bin` at 0x0, which erases them. The panel's stored
board drawing is lost once and fetched again at the next link-up. The
coprocessor keeps its bindings; on an RP2350 of stepping A2 the load can
erase the old store's second sector at 0x3FF000. The steps are in
[First run, §1](docs/FirstRun.md#1-flash-both-boards).

After this USB update, the
panel installs a release over Wi-Fi from `rcbench-panel-vX.Y.Z.bin`, and the
coprocessor takes its image from the panel over CAN (Controller Area
Network). The link protocol is 4.22, and a 0.18 board still links with a
0.19 one: a 0.19 panel shows `coprocessor takes no update over CAN -- load
it once over USB` for a 0.18 coprocessor, and a 0.18 panel never asks a
0.19 coprocessor's update pages.

The coprocessor's flash has two image slots
of 2036 KiB and the output store at 0x3FC000. A panel built with
`RCBENCH_IOMCU_BIN`, as the release is, carries the coprocessor image of its
build, compares builds by SHA-256 at link-up and offers the update behind a
2 s hold of START: 64-byte blocks with a CRC-16 (cyclic redundancy check)
each, a SHA-256 over the image, a trial boot confirmed by the panel with BUY, and
a return to the old image after 16.7 s without confirmation.

The panel's flash has two
application slots of 4,063,232 bytes. LOGS → WI-FI opens FILES & UPDATE,
which runs an access point or joins a home network (WPA2 or WPA3 personal)
behind an 8-character access code, takes an uploaded panel image, checks
it and installs it on a 2 s hold of INSTALL on the panel, and starts the new
build on trial with rollback to the previous build. The same page lists the
files on the card, offers individual downloads or the whole card as one stored
ZIP. The radio runs only while that screen is open on a bench in SAFE with
the supply output off and no log run, and goes off after 10 min without a
request. A panel install and the coprocessor's update exclude each other.

The coprocessor counts the CAN frames it refuses (protocol 4.21, STATUS
registers 8 and 9), and MOTOR & ESC (electronic speed controller) shows the
count above 0. A tap on a chip of the status band opens a help bubble for
that chip. The time of a whole update over CAN is not measured (the bus
time of its 26,946 exchanges is 9.0 to 37.7 s for the 0.18 image), nor are
the transfer rate of the Wi-Fi page and the duration of a panel install's
erase and write.

### Added

- The coprocessor counts the CAN frames it receives and refuses to decode:
  a receive buffer with an 11-bit identifier, a remote frame or a DLC above
  8, and a frame the link decode refuses (an unknown op, a count past a
  page, a DLC that disagrees with the count). Protocol 4.21: STATUS (0x01)
  has 10 registers, the count in registers 8 and 9, low half first, 32 bits,
  0 at power-up and wrapping at 2^32. The panel reads 10 STATUS registers
  from a 4.21 coprocessor and 8 from an older one, whose count reads 0.
  MOTOR & ESC shows `Link frames refused: N` (German `Abgelehnte
  Link-Frames: N`) in its header strip after the error count, while the link
  is up and N is above 0; the bring-up log line `iomcu` adds `refused N`.
- The panel updates the coprocessor's firmware over CAN. Protocol 4.22 adds
  UPDATE_CTL (0xF0) and UPDATE_DATA (0xF1); with registers 0 to 6 of
  IDENTITY they are frozen and answer under every later protocol major. The
  coprocessor's flash carries a boot ROM partition table: slots A and B of
  2036 KiB, the output store in its own 8 KiB data partition at 0x3FC000, the
  last 8 KiB unused. The panel sends 64-byte blocks, each committed with a
  CRC-16, checks a SHA-256 over the image, restarts the coprocessor into the
  new slot on trial and keeps it with BUY; without the BUY the boot ROM
  returns to the old image after 16.7 s. The coprocessor refuses ARM for the
  whole update and writes flash only while the bank is not driving, the
  supply's output is off and no servo programming session runs. A session
  ends after 5 s without a request to UPDATE_CTL or UPDATE_DATA, and a panel
  that finds one at its check ends it with ABORT. After the BUY the
  coprocessor erases the old slot's first sector and retries the erase once
  a second until it holds; `SLOT` bit 9 says it is owed. A panel
  built with `RCBENCH_IOMCU_BIN` carries the coprocessor image of its own
  build, compares builds by SHA-256 at link-up and offers the update on a
  question that START takes with the 2 s hold, an older image included; a
  progress screen without band follows. New texts: the question, the five
  progress steps, three notes and the alerts `coprocessor runs another build
  -- the menu offers its update`, `coprocessor takes no update over CAN --
  load it once over USB`, `coprocessor updated to %u.%u.%u`, `coprocessor's
  new image kept` and `coprocessor update stopped: %s -- the old image runs`.
- A tap on a chip of the status band opens a help bubble under the band
  that says what the chip's state means for the bench and what to do: LINK
  or NO LINK, BENCH or SIM, FAULT, SAFE or ARMED and the run clock. The
  FAULT bubble has one paragraph per set bit of the code, names the four
  bits this release never sets, and gives the bits the panel has no name
  for as a code. The LINK bubble ends with `Link frames refused: N` while
  the link is up and N is above 0. The text follows the state while the
  bubble is open. Any tap closes it and does nothing else; a press on STOP
  closes it and stops at once. Leaving the screen, or the chip going,
  closes it. German text in `ui_text_de.c`.
- The panel updates its own firmware over Wi-Fi. LOGS → WI-FI opens FILES &
  UPDATE, which starts the radio as an access point (2.4 GHz, channel 6,
  WPA2, `rcbench-` and 4 hex digits, an 8-character password new at every
  start, 1 client, `http://192.168.4.1/`) or joins a home network (WPA2 or
  WPA3 personal) chosen from a scan of up to 16 networks or typed as a
  hidden network on the panel's keyboard. A browser uploads
  `rcbench-panel-vX.Y.Z.bin` into PSRAM; the panel checks the whole image
  (ESP32-S3 image header, project name, version, appended SHA-256, size
  against the slot) and asks with both versions, saying when the image is
  older. INSTALL is a 2 s hold on the panel; the browser cannot start it. The
  write switches the radio off, withholds the heartbeat so the coprocessor
  holds its outputs in failsafe, shows the bytes and the percentage on a
  full screen without band and restarts the panel. The new build's first
  start is a trial: it is kept once display and touch are up, otherwise the
  build before starts again and says so on the band. A failed start is
  never marked valid, also when marking it invalid fails; a good start
  whose otadata write fails says on the band that the next start goes back.
- The same page lists every file on the card with its size in bytes and its
  modification time, sends each one, and sends the whole card as one stored
  ZIP file (ZIP64 over 4 GiB − 1 B or 65,535 entries) with its size shown
  before the click. The page reads the card only.
- An 8-character access code, new at every start of the radio, guards the
  page; 16 wrong codes switch the radio off. ACCESS CODE switches it off
  for both ways in; the screen then says the page is open to every device
  on the network.
- The radio runs only while FILES & UPDATE is open, with the bench SAFE,
  the supply output off and no log run open. It is off at every start and
  goes off on ARMED, STOP, the supply output, a log run, 10 min without a
  request and before an install writes the flash. Wi-Fi that cannot be set
  up at start leaves the screen grey with a line saying so.
- A Wi-Fi settings change that NVS cannot save remains pending, is retried
  3 times at intervals of 10 s, and shows `Not saved: the flash write
  failed.` until a write succeeds. A name responder (mDNS) that fails to
  start is tried again 3 times 5 s apart in each join.
- The panel's keyboard has a Wi-Fi mode: lower case, upper case (`ABC`) and
  the 32 ASCII marks (`#+=`), 8 to 63 characters for a password, 1 to 32
  bytes for a network name, the password shown as dots until SHOW.
- Each release carries the panel application on its own,
  `rcbench-panel-vX.Y.Z.bin`, covered by `SHA256SUMS`, for the upload.
- A panel install and the coprocessor's update exclude each other. INSTALL
  waits while the coprocessor's update or the BUY of an image on trial runs
  (`Install waits: the coprocessor's update runs.`, German `Installation
  wartet: das Update des Koprozessors läuft.`). The coprocessor's question
  opens only with the panel's radio wholly off and no install under way; a
  START pressed while either condition holds is consumed without starting
  the update, and the question opens again.
- First run §1 lists the four release assets and gives the USB load of both
  boards from them in four steps, with what each panel flash keeps and
  loses.

### Changed

- The panel's flash has two application slots of 4,063,232 bytes, `ota_0`
  at 0x20000 and `ota_1` at 0x400000, and `otadata` at 0x10000. The 1 MiB
  `storage` partition is gone, and `boardart` is 128 KiB at 0x7E0000 with
  8 slots of 16 KiB. `nvs` and `phy_init` keep their offsets. A panel
  flashed with an earlier release needs one flash over USB to reach this
  layout; the parts keep the settings, the merged image at 0x0 erases them,
  and the stored board drawing is fetched again
  ([First run, §1](docs/FirstRun.md#1-flash-both-boards)).
- The panel's application version (`esp_app_desc_t.version`) is the release
  number from `shared/link/include/rcbench_version.h`.
- The panel's bootloader is built with application rollback.
- A coprocessor loaded with protocol 4.21 or older has no partition table
  and takes one USB load of `rcbench-iomcu-install.uf2` (table and slot A).
  Bindings are read from the old store at 0x3FE000 until the first save. On
  an RP2350 of stepping A2 the load can erase 0x3FF000, the old store's
  second sector. Later coprocessor images come over CAN. See
  [First run](docs/FirstRun.md#the-iomcus-partition-table).
- The bench configurator describes release 0.18.0. Every repository source
  of its data is a file and line at the tag `v0.18.0`; 28 sources carry the
  line of that tag. The sources of the logger, of the arm decision and of the
  protocol mismatch alert carry the wording of that tag, which names the
  switch to ARMED, and the alert is quoted as `protocol mismatch -- will not
  switch to ARMED`.
- The configurator states the cap of the PD mini set point as 0.7 V under the
  input voltage of the module, in the texts of the supply, the ESC power
  safety note, the wire from the T-plug, both PD power sources and the 20 V
  charger row of the parts list. The parts list row of the PD mini Buck
  version keeps the 0.5 V of the vendor.

### Fixed

- Two SETUP hints fit their 36 cells: "For the remaining-charge estimate"
  and "If the ESC reports none; 0 = empty". The LOGS import range shows no
  decimal from 1000 in magnitude, 999.95 included, which one decimal rounds
  up to 1000.0, and has a space before the unit. A range wider than the 17
  glyphs of its 140 px box drops the decimal, then that space, so two
  5-digit negative ends with a 3-letter unit fit; a wider range is cut at
  the box's edge. `render_ui.py` lists no known overflow.
- When Tab focuses a checkbox during smooth scrolling, the configurator
  stops that scroll and immediately brings the row and its help bubble
  into view.

## 0.18.0 - 2026-10-14

The link protocol is 4.20. A 0.17 board still links and arms with a 0.18
one, since only the protocol's major number has to match, and an arm then
drives every output: a 0.18 panel writes ARM 1 to a coprocessor older than
4.18, and a 0.17 panel writes 1 to a 0.18 coprocessor. Arming by screen
role requires both boards to run 0.18. The SERVO frame rate on the PWM
(pulse-width modulation) target alone and the refusal of a pulse longer
than its frame need a 0.18 coprocessor. A 0.18 panel draws the board of a
0.17 coprocessor from its shape, and a 0.17 panel reads neither the drawing
a 0.18 coprocessor serves nor a version 2 record of an interrupted servo
write. Flash both boards.

PICK A PIN draws the coprocessor's board from a
drawing the coprocessor serves: the outline, the parts and every pad in
0.01 mm, 1,560 bytes with 40 pads and 102 shapes for the RP2350-CAN, checked
by the panel before it is shown. The board photograph is removed, and the
coprocessor image is 203,808 bytes smaller (184,360 bytes). PICK A PIN has
the protocol list of the Outputs screen, the count of the 8 slots in use and
a PAD column, and shows the programming port's pin (GP13 by default) as
taken.

An arm drives only the outputs of the screen's role: MOTOR & ESC
(electronic speed controller) and a PROGRAMMER stick run arm the throttle
channels, SERVO the surfaces and programming ports. The band reads ARMED
MOTOR or ARMED SERVO, and an arm for the other role switches to SAFE first
and arms after 100 ms. The screens that drive an output name its pins:
`TARGET: GP0 GP1` on MOTOR & ESC, the TARGET row on SERVO, `PD MINI TX GP12
RX GP13` on SUPPLY. RUN on ESC STICK is refused while no pin is bound as a
throttle, and leaving SUPPLY, SERVO or ESC STICK switches off a PD mini
output that screen switched on.

The coprocessor refuses a PWM endpoint
longer than the frame (1999 µs at 500 Hz) and a slew above 3000 (300 %/s),
and its TONE page answers BUSY (6) for a pin in use. The supply state shows
no valid reading after 1.5 s without a new one, and an output that is on
goes off after 3 s. A PD mini set point is capped 700 mV under the module's
input, 200 mV above the line a live output is cut at.

The panel build stops
on ESP-IDF (Espressif IoT Development Framework) v5.5.0 and v5.5.1: their
TWAI (two-wire automotive interface) driver sends a CAN (Controller Area
Network) frame of DLC (data length code) 0 as DLC 8, and a panel built there
never links. CI (continuous integration) builds v5.4 and v5.5.3. The bench
states read SAFE and ARMED in English and German. The bench log and the
supply log end in a column `source` (`measured` or `model`), and a last row
without a line feed is left out. The ESC and SERVO classes of PROGRAMMER
carry the MODELLED mark. The bench configurator adds the function "Program
a KST or Chaservo servo", a list of the parts to buy with a "Have it" tick
per row, a help bubble for each function and part in English and German,
the heat per resistor of the motor simulator, and the 7 to 12 V DC (direct
current) supply of the Osoyoo breakout board, and it keeps the selection and
the language in the browser.

The reply time of a real PD mini module, the
voltage drop on a real source and the signal level of the servo's reply on GP13
are not measured; the current the Osoyoo board's DC supply must deliver is
not stated.

### Added

- PICK A PIN draws the coprocessor's board from a drawing the coprocessor
  serves: the outline, the parts as flat shapes and every pad, to scale in
  0.01 mm on the board's real pad grid. Protocol 4.20: ARTWORK (0x26) has 9
  registers; format 2 (`LINK_ART_DRAWING`) is the drawing laid out under
  `LINK_DRAW_*` in `link_pages.h`, and registers 7 and 8 carry an FNV-1a
  hash of the payload next to its CRC. Each new board carries its drawing, coordinates and pad types in its
  coprocessor image. The panel checks
  the drawing (`link_drawing_parse()`) and its agreement with the board's
  shape, catalogue and pads (`board_drawing_agrees()`) before it shows it,
  and draws the board from its shape otherwise. The kept copy in the
  `boardart` partition is keyed on the board ID, format, outline, length,
  CRC and hash, so a coprocessor flashed with another drawing for the same
  board is fetched again. A 4.19 or older coprocessor is drawn from its
  shape.
- `tools/gen_board_drawing.py` writes
  `firmware/iomcu/src/board_drawing_rp2350_can.c` (1,560 bytes, 40 pads,
  102 shapes) from the configurator's `configurator/drawings/panel.json` and
  refuses a drawing the panel would refuse; CI runs it with `--check`.
  `npm run drawings` writes `panel.json` and `npm run drawings:check`
  compares it. The configurator's SVG drawings are unchanged.
- Configurator: the card of the motor simulator calculates the heat per
  resistor. Inputs: the LiPo pack (1S to 6S at 4.2 V per cell, default 4S,
  16.8 V), the resistance (the 21 E12 values from 100 Ω to 4.7 kΩ, default
  470 Ω), the rating (0.25, 0.5, 1, 2, 3 or 5 W, default 2 W) and the wiring
  (delta, the default, or star). The load case is 1 commutation step held at
  the full pack voltage V: in delta 1 resistor takes V²/R and 2 take V²/(4R),
  in star 2 take V²/(4R) and 1 none. The card shows current in mA, power in
  W and the share of the rating, a warning above the rating and a hint from
  50 % of it. The current limit of the ESC is not modelled. The link key `m`
  stores the values that differ from the default; a link without it opens
  the default values. The name of the part, its row in the parts list, the
  text and CSV copies and the PDF follow the values; a change of the
  resistance or the rating takes the "have it" tick off that row. The
  drawing of the motor simulator shows no colour bands and names no
  resistance.
- PICK A PIN has the protocol list of the Outputs screen, top left. It names
  the selected protocol; a pick selects it on both screens and writes
  nothing. Under it stand `N OF 8 SLOTS IN USE`, counted over every
  protocol, and in amber the reason no pin can be added, in the Outputs
  screen's words (`ALL 8 SLOTS IN USE`, `NEEDS 8 CHANNELS, 4 FREE`,
  `SERVO PWM TAKES 8 PINS`). The PINS table has a PAD column with the pad
  number printed on the board. Free keys are ivory in the row nearer the
  board and ebony in the row beyond it; a ground is a 36 px white round
  marker with a large G, 40 px in from its pad; a rail is a 32 px amber round
  marker with its voltage (5V0, 3V3, PWR), 30 px or 78 px in, alternating;
  RUN and 3V3_EN carry a dim cross. `ui_choice_face()`, `ui_choice_list()`
  and `ui_choice_row()` draw the protocol list on both screens. OFF picked
  on PICK A PIN ends when the screen is left, as on the Outputs screen
  (`outputs_screen_end_off()`). IN USE lists every pin: when 28 px pin rows
  run past the table's foot, as with OFF selected, the programming port
  listed and 8 pins over 6 protocols, the pin rows are 20 px;
  `picker_screen_in_use()` returns each line and its box.
- Configurator: every function with a tick and every part under "Parts you
  own" has a help bubble in English and German. It says what the item does
  and what it needs: the bench parts, the test object and the variant the
  resolver adds for it, and for a part its supply wires, logic and power.
  The bubble opens on the keyboard focus of the tick and on the "i" mark at
  the end of the row; a tap on the mark opens it without changing the tick.
  Escape, the loss of the focus and a press elsewhere close it. One bubble
  shows at a time. It opens under the row, or over it when the room under
  the row in the viewport and the scrolling chooser is too small and the
  room over it holds the whole bubble. `core/help.ts` holds the text of the
  12 functions; `tools/check.ts` checks it.
- The bench log and the supply log end in a column `source`: `measured` for a
  row a meter or the PD mini produced, `model` for a row the panel's model
  produced (`LINK_BN_SIMULATED`, `supply_state_t.modelled`). A file without
  the column is read as before; the column is text and is never plotted. The
  servo test's CSV is unchanged: its `meter` column names `MODEL`.

- The MOTOR & ESC throttle panel names the pins the throttle drives
  (`TARGET: GP0 GP1`), from the output pages the coprocessor's throttle role
  reads. No pin bound as a motor and a binding not read show in the warning
  colour. The SUPPLY header names the PD mini's UART pins
  (`PD MINI TX GP12 RX GP13`; `PD MINI NO PINS` when either is not set).
- `ui_pinlist()` formats a GPIO mask as a pin list within a cell budget:
  the pins that fit, then the count of the rest (`GP2 GP4 GP5 +2`).
  `outputs_role_pins()` returns the GPIOs of the slots whose channels carry a
  role.
- The DShot module exports the extended telemetry units: `DSHOT_EDT_MV_PER_COUNT`
  (250), `DSHOT_EDT_A_PER_COUNT` (1), `DSHOT_EDT_DEGC_PER_COUNT` (1) and
  `dshot_edt_millivolts()`, `dshot_edt_amps()`, `dshot_edt_celsius()`. The
  coprocessor firmware reads its ESC voltage, current and temperature through
  them.

- `CONTRIBUTING.md`, section "The active output": every screen, tab,
  overlay, prompt and automatic run that drives an output names the pin,
  port or supply it drives, from the state the drive path reads, with a
  warning when nothing is bound. A screen added or changed meets it with a
  host test; `STATUS.md` lists the screens that do not meet it.
- `tools/security_parsers.py --check`, run in CI, fails when the parser table
  in `SECURITY.md` and the parse functions in the public headers differ. The
  table holds the modules the name rule finds plus the forced ones in the
  tool, `shared/settings` (values and texts from NVS, non-volatile storage)
  and `shared/touch` (GT911 point list): 19 modules; it listed 4. The check also finds functions named
  `*_write`, `*_read`, `*_done` and `*_utf8_next`; `NOT_UNTRUSTED` is empty.
  The check fails if a forced entry names a missing module or duplicates
  one already found by the naming rule.
- `mutation.yml` runs every mutant of `shared/safety` and `shared/outputs`
  each Sunday at 03:17 UTC and on demand. A survivor does not fail it.
- The bench configurator offers "Program a KST or Chaservo servo"
  (`servoprog`, link `#v=1&f=servoprog`). It needs the panel and the
  coprocessor alone. Its tick puts the servo signal on wire 64, from pad 17
  (GP13), the programming port, in place of wire 7 on pad 4 (GP2). The
  result states that SETTINGS → DUT → PWM TARGET is PROG PORT, what the PD
  mini sets when it is part of the setup (4.8 to 6.0 V or up to 8.4 V with
  HV SERVO on, 50 to 3000 mA), that without it the programming voltage and
  current limit are stored and not applied, and that the level of the
  servo's reply on GP13 is not measured. Existing links keep their meaning:
  `kst` stays an unknown id.
- The bench configurator adds the DC supply of the Osoyoo breakout board,
  7 to 12 V DC (part `dcsup`, rule `osoyoo-dc`), to every setup in which the
  servo takes the V pin of a strip: a servo, no PD mini, servo power B
  (`servoPower: bench`) and the Osoyoo connection. In these setups the
  jumper V Selector sits on 5V, which takes its power from the DC input
  alone. The supply has 2 leads, wires 65 and 66, drawn as stubs to the DC
  jack, the VIN terminal or the header H4 (pin 2 PWRIN, pin 1 VIN-), exactly
  1 of them. The DC jack takes a 5.5 x 2.1 mm plug, centre positive; its
  minus is GND of the board, with no reverse-polarity protection. The
  product page names the socket DC005-2.1: the 2.1 mm pin follows from that
  name, and the 5.5 mm outer diameter is the usual size of that socket
  family, not stated by the vendor. The SI2302 in the lead VIN- protects the
  VIN terminal and H4 only, and the board notes state so. Above 12 V the
  gate-source voltage of the SI2302 exceeds its ±12 V rating: its gate sits
  at PWRIN through R7. The current the supply must deliver is not stated.
  The supply is the first modelled part (`Part.modelled`): the data states
  the range it needs, not a product, and the page and the PDF tag it
  "Modelled part: no product chosen". The drawing `dcsup` is a generic
  plug-in supply.
- The bench configurator lists the parts to buy for a setup, under "Parts
  to buy" ("Teile zum Kaufen") on the page and in the PDF export. Each row
  gives quantity, maker, ordering name, a check line, the maker page and a
  web search link (`https://www.google.com/search?q=` with the quoted maker
  and ordering name, or the quoted spec of a generic or modelled part). A
  disclaimer above the list names the release of the data. A part with a
  tick of its own under "Parts you own" is left out. The variant of a setup
  names its row: `o=osoyoo` adds the Osoyoo breakout board, `o=xt90` lists
  the XT90 INA228 module in place of the Matek board. The servo, the ESC,
  the servo supply and the ESC battery stand in a separate list "You bring"
  without links. "Copy as text" copies the setup link and the list; "Copy as
  CSV" copies 6 columns per row (RFC 4180). The links open in a new tab with
  `rel="noopener noreferrer"`; the page requests nothing from Google or a
  maker before a click. In the PDF each maker page and web search is a link
  annotation. Data: `Part.buy` with `maker`, `order`, `check`, `page`, `qty`
  and `only`, and `Part.yours`; `npm run check` reports a part without a row
  for a set of options, a variant without a row of its own, a page that is
  not https or carries a tracking parameter, and a brought part that names a
  maker.
- Each row of "Parts to buy" in the bench configurator has a tick "Have it"
  ("Habe ich"). A ticked row leaves the rows to buy and stands under "You
  have" ("Hast du"); removing the tick returns it. The rows under "You bring"
  have no tick. The URL hash keeps the ticks under the new key `h`, one row
  token each: the part id, or the part id, a dot and the row id
  (`#v=1&f=escpow&h=panel,wire.dmm`). A token that names no row to buy of the
  setup is dropped and named in the notice. Links without `h` open the same
  setup as before; the hash version stays 1. "Copy as text" lists the ticked
  rows under "You have", "Copy as CSV" leaves them out, and the PDF lists
  them under "You have". The tick works on a part that a function adds as
  well. Data: `Buy.id` names a row within its part; `npm run check`
  reports more than 1 row of a part without an id, an id that occurs twice
  in a part, and a malformed id.

- Every test of `test/host` stops after 120 s unless it sets its own limit,
  and every CI job has a `timeout-minutes` limit.
- `tools/check_protocols.py` checks the `_Static_assert` rule of CONTRIBUTING
  "Where code goes": the files outside `protocols/` with an assertion on a
  module's macros or enumerators are listed in the tool, and a new or a
  removed assertion fails the check.
- `tools/check_docs.py` checks every "N binaries" count of `STATUS.md` and the
  "N `test_kst_*` binaries" count, holds the pico-sdk and ESP-IDF tags of
  `docs/Building.md`, `docs/Performance.md` and their German pages to
  `ci.yml` and `release.yml`, and requires the SPDX line in the scripts
  under `tools/` and `test/tools/`. The 18 scripts without one carry it.

### Changed

- The splash's credit line reads "Designed by JuWi" in English and German.
- PICK A PIN places every pad, key and marker at the nearest pixel of its
  0.01 mm position instead of truncating it, so a drawn pad and its key
  meet. Positions move by up to 1 px.
- The panel's artwork store (`shared/artwork`) keeps any format with its
  hash: header version 2. Logs and comments name the board drawing; the
  `boardart` partition (2 MB, 8 slots) is unchanged. The panel image is
  4,256 bytes larger (1,127,872 to 1,132,128 bytes).
- Docs, configurator and the panel band name the input voltage of the PD mini
  and of the boards as "input voltage" (DE "Eingangsspannung") where a
  voltage is meant. The band text `ALERT_PDMINI_SAG` reads "PD mini input
  voltage ...". The German configurator and docs use the glossary terms
  Frame Rate, Ruderhorn and Pieptöne.

- The T-plug of the PD mini (`usbtap`) has no tick in the bench
  configurator: the PD mini brings it by the rule `pd-tplug`, and it stays in
  the setup, the parts list, the wires and the drawings whenever the PD mini
  is there. A link with `p=usbtap` loads; the id is dropped without a notice,
  and without the PD mini the setup holds no T-plug. A part that a rule adds
  along with a bench part reads "Included with these parts: PD mini."
  ("Enthalten bei diesen Teilen: PD mini."); a part that a rule adds for
  another cause keeps "Needed by: ". Copy link, its fallback field, the print
  header and the PDF link drop `p=usbtap`, the id of a function without a
  tick and a test object under `p`, which they name as the tick of its
  function; the address of the page keeps the link until a change. `f=usbtap`
  and `o=usbtap` keep their notice. Functions that the parts of the setup
  bring read "Enthalten bei diesen Teilen." in German. The sweep covers 8
  selectable parts, 4096 sets.

- The bench states are named SAFE and ARMED in English and German, as the
  status band shows them: in the panel texts, the docs and the configurator.
  The action reads "switches the bench to SAFE" / "schaltet den Prüfstand
  auf SAFE". The ESC STICK red-light results DISARMED and NOT ARMED read SAFE
  and STILL SAFE (German NOCH SAFE); the servo report's abort reason reads
  `bench SAFE`. The ARM and DISARM buttons, the protocol's command, register
  and error names (NOT_ARMED) and the OpenYGE state `DISARMED` keep their
  names.
- `tools/check_protocols.py` checks that a module's `README.md` has an
  "Interface" heading, a heading with "Trademark" in it where it names a
  brand, and the words "no pin driver" where the module has no `rp2350/`
  folder; the Interface heading and "no pin driver" count outside fenced
  code blocks and HTML comments only. That heading is any heading that contains
  "trademark", in any case, emphasis and link markup ignored. Brand names
  match anywhere in the file (paths, addresses, code blocks and comments
  included), in any case, with a version suffix (`DShot300`, `S.BUS2`) and
  inside an identifier, file name or number (`kst_session_t`, `hitec_x.c`,
  `www.futaba.com`, `2kst`), not next to a letter (`KSTART`, `KstSession`).
  An include path
  with a `..` component or an absolute path in a module fails; so does an
  include the tool cannot resolve (a macro operand, or the name
  `__has_include` outside a literal, also as the body of a macro; as the
  operand of `#ifdef`, `#ifndef`, `#elifdef` and `#elifndef` it passes, and
  as the operand of a `defined` term on an `#if` or `#elif` line that holds
  nothing but such terms, white space, `(`, `)`, `!`, `&` and `|`, on the
  directive's line as GCC reads it, which a comment or raw string literal
  across a line break continues), an
  `#include_next` of anything but a C standard header or, in a
  C file under `rp2350/`, a pico-sdk header, a line
  of only `#` or `%:`, any trigraph (`??` followed by one of
  `= / ' ( ) ! < > -`) anywhere in the C of the file, a token after an
  include operand, and a NUL byte anywhere in the file.
  `#import`, the `%:` digraph, line continuations (LF
  and CRLF, also with blanks between the backslash and the newline), a
  lone CR as a line end, `//` inside a string or a raw string literal, a
  quote without its closing quote, which runs to the line end (a
  backslash before that line end escapes nothing), a number with digit
  separators (`1'000`; a `'` before a `.`, a `$`, a universal character
  name or a character outside ASCII ends it), an exponent sign (`1e-x`),
  `$`, universal character names (also `\u{e9}` and `\N{...}` in gnu11,
  gnu17, gnu23, gnu++11 or later and C++23) and the characters outside
  ASCII that GCC 13 takes into an identifier (the ranges of ISO C11 Annex
  D.1; a number starts only at an ASCII digit, and a number or raw string
  literal starts after any character outside the ranges, as in C), a leading
  byte order mark, form feed and vertical tab are read. Each file is read under the literal rules
  of ISO C11 and C17, C++11 (raw strings), gnu11, gnu17 and gnu++11 (raw
  strings and delimited and named universal character names), C23 (digit separators), C++14 to
  C++20 (raw strings and digit separators), and gnu23, C++23 and gnu++14
  or later (all three); an include found under any of them counts. A line continuation inside a raw string literal is
  kept. The C of a `.pio` file is the text pioasm 2.3.0 writes into the
  generated header: the `% c-sdk {` blocks after the first `.program`,
  found as pioasm lexes the file (a `;` inside a `/* */` comment ends
  nothing, an empty block name is c-sdk, a lone CR is a character of its
  line, a block ends only at `%}` in column 0). The CMake include
  directories and link targets of a module are not checked, and a
  `__has_include` that a macro pastes together with `##` passes. `""R"(`
  and `''R"(` are read as C reads them, as a literal and a raw string,
  while C++11 or later reads `R` as a literal suffix, so an include that
  such a sequence hides in C and C++ reads is not found.

- The bench configurator states the supply of the V pins of the Osoyoo
  breakout board from its schematic REV 1.0, the XL1509 datasheet and the
  product page. The jumper V Selector (header H3, print 5V and 3V3) sets the
  V pins of all 40 strips: 5V from the XL1509 converter, fed by the DC jack,
  the VIN terminal or the 2-pin header H4 (chip input 7 to 40 V, print 7 to
  16 V, 2 A rated), 3V3 from the regulator fed by VSYS of the Pico board
  (500 mA rated, vendor values). Without a DC supply the 5V position gives 0 V. The data carries
  a warning to check the jumper before a servo is plugged in, since a servo
  gets 3.3 V in position 3V3, where the regulator is powered; whether USB
  alone powers it is not resolved. The data states that exactly 1 of the DC
  jack, the VIN terminal and the header H4 is connected. The vendor's
  workaround for USB alone, a Dupont cable from the S pin of the 3.3 V row to
  a V pin, is marked as not for the servo: that S pin is the 3V3 pin of the
  coprocessor board (pad 36), and with the jumper cap on 5V the cable puts
  5 V on it. With the servo on the external supply or the PD mini, the check
  entry `strip-servo-plus` states that the plus wire of the servo lead goes
  to that supply, through VIN1- and VIN1+ of the INA3221 board where it is in
  the setup, and the V pin of the strip stays free. The pro "plugs
  straight in" names the setup without the servo programmer and without the
  INA3221 current sensor. The data states that the Pico accepts 3.3 V I/O
  only, that the jumper cap sits on 3V3 as delivered, the voltage expected
  at the V pin per jumper position, and that without USB voltage the
  converter also feeds VSYS of the Pico board. Each check of the strip holds
  the facts of one source: schematic, product page, product photos, XL1509
  datasheet or SN74HC04 datasheet. A source of the kind `doc` names a
  document, its address and the place in it; the data check rejects one
  without them. The drawing of the board shows the jumper cap on the 5V
  pair, labelled "cap on 5V".

- An arm drives only the outputs of the screen's role (link protocol 4.18).
  ARM on the CONTROL page takes 0, 1 (every output), 0x0002 (throttle
  channels), 0x0004 (surfaces and programming ports) or 0x0006; any other
  value is refused with BAD_VALUE, and so is a change from one non-zero ARM
  to another. MOTOR & ESC and a PROGRAMMER stick run write 0x0002, SERVO
  writes 0x0004. A pin of a role the arm does not name sends no pulse. An
  arm for the other role disarms first and arms after 100 ms. SERVO sweeps,
  RESUME and SERVO_SENSE captures need the surfaces armed and answer
  NOT_ARMED on a bench armed for the throttle alone. STOP, heartbeat loss,
  link silence and a disarm still zero the whole ARM. A 4.18 panel writes 1
  to a coprocessor older than 4.18, which arms every output.
- The band's arm chip reads ARMED MOTOR, ARMED SERVO or, for an arm of every
  output, ARMED.
- The servo programmer takes no port while the bench is armed for the motor.
- Protocol 4.19: SERVO's frame rate drives the PWM target alone. With
  OUTPUTS as target it runs every PWM slot whose first channel is a surface,
  every programming port at 50 Hz. With PROG PORT as target it runs that
  port's pin alone; every slot keeps its OUTPUTS rate and every other port
  runs at 50 Hz. A SERVO rate change moves no throttle and no other output,
  and the pulse-longer-than-frame refusal (BAD_VALUE) judges the target
  alone. A change of PROG `TARGET` sets the rate to 0, and the panel sends
  it again with the next position. A port whose pin shares its RP2350 PWM
  slice with another port's pin takes 0 or 50 Hz only; a `PIN` write onto
  the slice of a target running at another rate is refused with BAD_VALUE.
  The SERVO screen's note in force names the target the coprocessor holds
  (`prog_link_drive()`): "OUTPUTS run at" or "PROG PORT GP13 runs at", in
  the warning colour while that target differs from the PWM TARGET setting,
  while the port has no pin, while PORT PWM is OFF and while the target is
  not known. The refusal note reads "a pin shares a PWM slice"; against a
  4.1 to 4.18 coprocessor the note in force reads "every PWM surface runs
  at". With no link the note in force names no rate: "No link: the rate in
  force is not known.". A PROG write refused because the silicon
  cannot bind a pin leaves SERVO's rate, its sweep and the slots' rates as
  they were.
- RUN on ESC STICK is refused while no pin is bound as a throttle, while the
  output binding is not read, and while the supply is the panel's model; the
  line beside RUN names the reason, in English and German, and such a reason
  closes an open warning.
- Leaving SUPPLY, SERVO or ESC STICK switches off a PD mini output that
  screen switched on: reported on, or an ON on its way. An output another
  screen switched on stays. Overlays, keypads, questions and the servo
  programmer on SERVO are no leave. A PD mini output switched on by the
  servo programmer's CONNECT is SERVO's. If SERVO switched the output on and the servo programmer still holds
  its port, leaving SERVO keeps the output on until the port is released.
  It then goes off unless SERVO has been shown again first; an ON
  SERVO asked for that is on its way when the port takes the supply counts
  as switched on. A touch loss during a hold on OUTPUT ON drops the ON. The
  screen drops one not yet sent. The control task drops one already sent, or
  switches the output off (`touch lost while switching on -- output off`)
  until a frame with an unbroken touch stream has seen it on. That frame can
  come up to 50 ms (one supply sample) before SUPPLY shows the output on. An
  ON a loss meets after that frame stays on, stays the screen's and goes off
  with the leave. MOTOR & ESC switches no supply; an ESC run there is
  powered from its own source.
- The servo programmer's record of an interrupted write (`KST/KST.TXT`) is
  version 2: `RCBENCH KST 2` with a `pin=` line, the GPIO the port drove.
  The record's lines name that pin (`Connect it on GP13 and READ ALL.`). A
  version 1 record, one with no pin (`FF`) and one with a pin above GP47
  are read and name the port. A record discarded leaves no pin behind: the
  next record names the pin of its own port. A panel of an earlier release
  does not read a version 2 record.
- The SERVO screen's right card has a TARGET row (German ZIEL) between SPEED
  and CENTRE that names the active PWM TARGET with its pins: `GP4` or
  `GP2 GP4` for the pins bound as SERVO PWM (as many pins as fit the 23
  cells of the value, then `+N`), `PROG PORT GP13` for the programming port (German
  `PROG-PORT GP13`), `PROG PORT` for a port target without a usable pin,
  with `PWM OFF` after either while PORT PWM is off
  (`PROG-PORT GP13 PWM AUS`). `NO LINK` (`KEIN LINK`) shows while no
  coprocessor answers and `NOT KNOWN` (`UNBEKANNT`) while the PROG page is
  not read or a write to it was not acknowledged; the tester sends no command
  in either. While the servo programmer holds the port, the row does not
  change: it keeps naming the target the coprocessor holds. The warning
  colour marks five states: the programming port, no SERVO PWM pin
  (`NO SERVO PWM PIN`), a binding not read, no link and a target not known.
  The pins come from the binding the tester drives. The row follows the
  target the coprocessor holds (`prog_link_drive()`), not the PWM TARGET
  setting. The right card stays in sight under the settings, their keypads
  and the servo programmer, so the row names the pin while they cover the
  left card.
- The SERVO screen's type row carries the pulse range after the type and the
  frame rate, `STANDARD PWM  50 Hz  1000-2000`, in place of the RANGE row
  (`BEREICH`) under SPEED, which the TARGET row takes.
- The SERVO screen names the supply on the line over the power plot
  `PD MINI` in both languages, in place of `SUPPLY` (`NETZTEIL`). While the
  panel's model stands in for the PD mini, a MODELLED pill (`SIMULIERT`),
  20 px high and 24 px plus the word wide, at least 88 px (88 px for
  MODELLED, 96 px for SIMULIERT), sits on the plot's top-left corner. With INA3221 CH1 as
  the meter the line shows no pill.
- `sbus_to_us()` rounds to the nearest on both sides of 1000 us. Below raw
  172 it rounded the other way: raw 0 gave 896 us, now 895 us; raw 171 gave
  1000 us, now 999 us.
- `docs/Receivers.md`, `docs/Screens.md` and the S.BUS module README state that
  no firmware feeds the analyser screen: the S.BUS core is in the panel image
  and the host tests, no byte source exists, and the screen shows SILENT. The
  German pages follow.
- The OpenYGE and the output driver headers state what the code does: a frame
  of version 3 or above is read with the 6-byte header, `crc_errors` and
  `rejected` count a failing candidate once, at the front of the buffer, and
  `out_dshot_bind()` / `out_ppm_bind()` return false and keep the old binding
  for a bound pin with other settings. The DShot module README,
  `docs/DShot.md` and `docs/DShot-de.md` state this.
- `dshot_throttle()` maps a command above its span to 0 (motor stop), as
  `dshot_frame()` maps a value above 2047 to 0. It mapped it to 2047. A
  command equal to the span still maps to 2047. The firmware passes
  `outputs_actual()` against a span of 1000, so no stored value of 0 to 1000
  changes.
- The coprocessor refuses a PWM (pulse-width modulation) endpoint longer
  than the frame of the output that renders it, with BAD_VALUE, on CHAN_CFG,
  OUTPUTS, a BIND commit, SERVO's frame rate and PROG's `PWM`, `MIN_US` and
  `MAX_US`. The longest endpoint is the period minus 1 µs: 1784 µs at
  560 Hz, 1999 µs at 500 Hz, 2499 µs at 400 Hz; below 400 Hz the 2500 µs
  ceiling governs. A standard 1000 to 2000 µs servo is refused at
  500 Hz and 560 Hz. A stored PWM slot that breaks the rule starts unbound.
  Link protocol 4.16. The panel writes a programming port the range the
  SERVO screen names before it switches the port's pulse on.
- Text corrections, no behaviour change: SECURITY.md lists the input
  parsers of 19 modules; the Manifest drops its state column and points to STATUS.md;
  STATUS.md, Building and the READMEs list the `pages.yml` workflow and the
  directory layout; sizes, counts and figures in the KST, DShot, configurator,
  NOTICE and First run texts match the code; the Servo, OpenYGE and
  monostable comments no longer say that unwired code runs; DShot, Servo,
  Bringup and Manifest German pages match the English ones.
- The host tests are built with the flags of the libraries, `-Wall -Wextra
  -Werror -Wshadow -Wconversion -Wno-sign-conversion`, and
  `tools/render_ui.py` builds `render_screen.c` with the same flags. clang-tidy
  and cppcheck run over `test/host/` in CI; the checks that are off for the
  tests are listed with their reasons in `test/host/.clang-tidy`, and
  cppcheck's `constParameterCallback` on the page callbacks of the link tests
  is suppressed inline, with the reason. The `analysis` job
  timeout is 30 min. Test code fixed under the stricter rules: canvases built
  with a zero clip rectangle in `test_kst_panel`, ids cast to a 16-bit type for
  an 8-bit field, an out-of-range float to integer conversion in the settings
  record helper, and allocations used without a check (`REQUIRE_ALLOC` and
  `REQUIRE_REALLOC` in `greatest.h` end the case with the line).
- The cppcheck command in CONTRIBUTING.md names the include directories the
  way CI does, and the list of failing changes names the flags and the scope
  of both analysers.
- The supply state reports no valid voltage or current (`ok` 0) when the
  supply's reading count has not moved for 1.5 s (`SUPPLY_LINK_STALE_MS`),
  with the last values kept. If the count stays unchanged for 3 s
  (`SUPPLY_LINK_BLIND_MS`) while the page still answers, an active output
  is switched off, and the band says `supply sends no readings -- output
  off`. The PD mini driver takes a reading 400 ms past its due
  (`PDMINI_POLL_LATE_MS`) -- the display, the output state, the input or
  the slot -- before the next set-point write, one at a time with another
  transaction between two. A slider dragged with SLIDER AND STEPS off, a
  new set point about every 50 ms, then gets a display read 500 ms after
  the last one with a module answering at once and a state read 900 ms after the last one, so the count
  keeps moving, and an output the module switches on while an OFF is
  asked, or off by its protection, is seen during the drag. The state read,
  and the input read before a write, may also follow another reading
  straight away. The input read before a set-point write or an ON goes out
  only when one is waiting, and not between the reads for an ON, so set
  points and an ON reach a module that answers up to 390 ms late: one set
  point within 2.5 s, an ON within 3.6 s at set points already written and
  up to 7.5 s right after a set point change, a state the module changes
  itself seen within 2.1 s during a drag (host model, 40 start phases; the
  real module's reply time is not measured). Current limitation: a module
  answering late stretches the 500 ms state and input reads at rest -- the
  input 850 ms apart at 100 ms late, 2.5 s at 390 ms, the state up to
  1.5 s -- so a sagging input is cut 1.7 s after the sag at 100 ms late
  and up to 4.7 s up to 390 ms (about 1.0 s with a module answering at
  once), and an output the module switches on while OFF is asked stays on
  up to 1.8 s at rest. Current limitation: with replies 279 ms or more late, a drag
  holds the display read 3.7 s to 5.0 s, past `SUPPLY_LINK_BLIND_MS`, and
  the panel switches an output that is on off, possible from 263 ms with
  the panel's page read every 100 ms; at rest the display read stands up
  to 2.5 s at 390 ms, and the cards can show dashes from about 260 ms.
  The INA228 temperature and diagnostic flags go with the part on the tick it goes offline. An AS5600 STATUS byte with both the magnet-too-weak and magnet-too-strong bits set is a failed
  sample. A mark kind passed as a trace trigger is ignored, and the trace
  drops a sample while a shunt or configuration record is owed and counts
  it after that record.
- The servo limit search and the synchroniser keep every command inside 500
  to 2500 µs. The search refuses a step of 0 µs (fault `BAD_CONFIG`), keeps
  an endpoint backed off past the centre at the centre, and ends at the end
  of the pulse range. A last step shorter than `step_us` reaches the end of
  the travel, so the end is measured before `NO_LIMIT`. Both stop on a current that is not a number. The
  synchroniser reports `NO_MINIMUM` for a minimum at the edge of a scan
  window and runs at least one round.
- `tools/sense_trace.py` starts a new boot only when the tick runs back by
  more than 100 ms; a smaller inversion stays in the boot and keeps the
  signed difference. The `$D` line is documented as written about 50 ms after
  its `t=`, and `servo_move.h`, `bench_frame.c` and `servo_sync.h` describe
  what the code does.
- Link protocol 4.17: the TONE page refuses a pin held by an output, SENSE,
  SUPPLY or a programming port, and a capture the coprocessor cannot start
  for now, with the new NACK reason BUSY (6), and keeps BAD_VALUE for values
  no freed pin makes good and for an enabled tap on a coprocessor whose core
  1 did not start at boot. The panel shows that last case as `PIN NOT
  FREE` as well when the coprocessor's saved set-up has the tap enabled,
  and otherwise the refused message and `NOT RUNNING`; it clears only with
  a restart of the coprocessor. The
  panel offers a first frame refused with BUSY
  again every 5 s and writes one refused with BAD_VALUE again only after the
  next change of the set-up or link-up. From a 4.16 or older coprocessor,
  which says BAD_VALUE for both, it offers the frame again every 5 s when
  its tone range and gap are valid.
- The phase tap readout shows `WAITING` when the TONE page's flags say the
  tap runs and its window number has not moved for 1.5 s
  (`TONE_LINK_WINDOW_STALE_MS`).
- A read-back of FFFFh of the INA228's ADC_CONFIG or the INA3221's
  Configuration takes the part offline on that one read and counts in
  `RESETS`; another value that differs is still read a second time. The
  readings themselves are not checked for all ones.
- The CSV file of `tools/sense_trace.py` has a fourth column, `clipped`: 1
  at or past the top of the range, -1 at or past the bottom, 0 for a value.
- Trace format version 3: a `$D` line ends `cmd=` with its command's `$C`
  time, and `tools/sense_trace.py` ends that command with it, also when the
  output was let go and the next command came within 30 ms. The tool reads
  version 2 files with the 30 ms rule as before.
- The journal file's check in `kst_prog.c` calls `link_crc()`; a known-answer
  test holds the value CRC-16/CCITT-FALSE gives for a journal file.
- The programmer's pass gate uses C11 `<stdatomic.h>` in place of the
  `__atomic_*` builtins.
- The configurator takes the limit of 2 pictures per part from the core
  and uses one function to generate the assembly order for the page and PDF.
- `hardware/docs/pinmap.json` is `hardware/docs/ioboard-pinmap-draft.json`;
  `Pins.md` states that it is the draft of the planned IO board.
- The research workflow scripts are no longer in the repository. They are kept
  on the owner's machine, outside it; `ci.yml` no longer runs
  `session.py check`.
- The KST README names Tool Card #2 and Chaservo in its list of what is
  measured. `docs/Screens.md` and its German page state the 19,178 us
  window of a coprocessor flash save as 1 sample, with the flash part not
  yet identified.
- The release of the bench configurator is stated once, in the `version`
  field of `configurator/package.json`. The data file, the page header, the
  trademark notice, the print head, the source-link tag and the data check
  read it from there. `npm run check` in `configurator/core` compares that
  version with `RCBENCH_VERSION_*` in `shared/link/include/rcbench_version.h`.
  A header one release ahead, whose tag does not exist yet, is a warning,
  since the release pull request moves the header before the tag exists and
  `package.json` follows after the tag. A header ahead whose tag exists,
  `package.json` ahead of the header, a differing `version` field in
  `package-lock.json` and a README that names another release (in prose or
  as `"release": "X.Y.Z"`) are errors. The Configurator workflow also runs
  on a change of that header.
- `testbench/host/capture.sh` warns when a capture holds no samples or the
  read-back fails, and still prints the path. `selftest.sh` no longer reports
  `sigrok-cli --scan` error output as the analyser found, and skips a
  non-numeric `SWD_SWCLK` or `SWD_SWDIO`.
- `docs/Servo.md` and `docs/Servo-de.md` state that the limit search and the
  synchroniser are not called by the coprocessor image, give the scan windows
  of the synchroniser (±40, ±13, ±4 µs) and correct the half-turn example.
  The testbench documents carry no development history and the corrected
  splash hold (1.6 s), heartbeat rate and run state.
- The bench configurator describes release 0.17.0. Every repository source
  of its data is a file and line at the tag `v0.17.0`: 11 sources carry the
  line of that tag, and the source of the entry on serial ESC programming
  carries the line and the wording of `STATUS.md` at that tag. The list
  "Not in a release" holds 4 entries: the entry on the programming port for
  KST and Chaservo servos is removed, since 0.17.0 contains the servo
  programmer.
- The Configurator workflow shows each warning of the data check, such as a
  release tag newer than the data, as an annotation and in the run summary.
  The Release workflow runs the same check on every tag push and shows its
  warnings the same way. The check holds no release back.
- CI installs pillow 12.3.0, gcovr 8.6, ruff 0.16.5 and pytest 9.1.1 at
  exact versions.

### Removed

- The board photograph: `firmware/iomcu/artwork/rp2350-can.png`, its
  206,000-byte table `art_rp2350_can.c` and `tools/gen_board_art.py`. The
  coprocessor image is 203,808 bytes smaller (388,168 to 184,360 bytes). A
  photograph kept by an older panel is found as empty and replaced by the
  drawing.
- The placeholder screen for a screen id without a screen, its 16 English and
  16 German strings, the SOON tile mark and the per-file coverage exemption
  that existed for it. A screen id that names no screen draws the overview.
- Six exported functions used in one file are `static`: `esc_det_drop_group`,
  `esc_det_floor_only`, `ina228_ct_us`, `servo_test_start_str`,
  `balance_screen_angle` and `ui_tabs_label`.
- `ui_hero_render`, which no screen draws; `ui_hero_def_t` stays for the
  motor screen's rail cards.
- `board_lcd_reset()` in the panel firmware, which has no caller. The panel
  keeps `storage_deinit()`, the unmount for the SD card remount. Also the `conflicts` field of the configurator's resolved setup,
  which is always empty.

### Fixed

- The panel does not build on ESP-IDF v5.5.0 or v5.5.1. Their TWAI
  (two-wire automotive interface) driver sends a CAN frame queued with
  DLC (data length code) 0 as DLC 8 with 8 zero bytes. Every link read
  and the self-test status request are DLC 0, so the coprocessor refused
  them all and a panel built there never linked; the self-test echoes,
  which are DLC 8, passed. can_twai.c stops the build on those two
  releases. The CI matrix builds v5.4 and v5.5.3, and the docs check
  compares ESP-IDF point releases in full.
- PICK A PIN shows the pin of the coprocessor's programming port (GP13 by
  default) grey, lists it first under `PROG PORT` in IN USE, and a tap on it
  changes nothing. It was drawn as free, and a tap took it from the port.
- Configurator: the part "Emergency stop" states that the coprocessor
  switches the bench to SAFE and the PD mini output off when the heartbeat
  stops; the button breaks no power line.
- `gfx_utf8_next` rejects a four-byte sequence above U+10FFFF (lead `F4`,
  second byte `90` to `BF`) as malformed, one `?` cell per byte.
- `as5600_cdeg` computes in 64 bits. It overflowed `int32_t` above
  |counts| 59,652; the result now saturates at +-2,147,483,647 above
  |counts| 244,335,917.
- The wiki mirror points each link that leaves `docs/` at the repository on
  GitHub: `blob/main/<path>` for a file, `tree/main/<path>/` for a directory
  and `raw/main/<path>` for an image, with the anchor, the title, angle
  brackets around the target and spaces inside the parentheses kept.
  A target is a directory when it ends in `/` or names a directory of the
  repository, so a link to `..` or to `../protocols/kst` opens the tree view.
  The legal-notice link on the servo programmer pages and the KST link on
  the Link pages open the repository instead of a missing wiki page.
  `tools/wiki_links.py` exits 1 on a link that still leaves `docs/`, and the
  CI step "The wiki link rewrite still works" converts a copy of `docs/` and
  runs `wiki_links.py --verify` on it.
  Reference definitions (`[label]: ../README.md "title"`) are rewritten and
  checked the same way; a link title in `"..."`, `'...'` or `(...)` stays;
  a bare target may hold backslash escapes and one level of parentheses
  (`API_(v2).md`); a name that starts with two dots (`..notes.md`) is a page
  inside `docs/`, and only `..` or `../` leaves it.
  Links in code spans, in fenced code blocks, in URI and email autolinks
  and after an escaped `[` stay as written; backslash escapes count in
  pairs, so `\\` before a backtick leaves it to open a code span. A
  definition that an image uses (`![alt][label]`) gets the `raw` form, and
  labels match after collapsing spaces, tabs and line endings only. A label
  may nest brackets to any depth, a URL scheme may hold `+`, `-` and `.`
  (`git+https:`), and a definition may put its target and title on the
  next line. An image may stand in link text, `\![` is not an image, `\]`
  stays in link text, a fence opens at 0 to 3 spaces of indent or after
  `>` markers and ends with its block quote, a line ending may follow `(`,
  and a blank line before a title ends the link.
  Every page is parsed with markdown-it-py 3.0.0 (a CommonMark parser)
  before and after the rewrite, in the rewrite and in `--check`. The two
  token streams match token by token in kind, tag, text and attributes,
  and each link href and image src is what the rewrite rule gives the
  original. A difference exits 1 with page, line and both values, and the
  page is not written. A definition in a block quote or list item, a
  definition line right after paragraph text, a label over two lines and a
  link-shaped text in a raw HTML block or indented code block fail this
  way; the tool's description gives the form that converts.
  A query string on a link target stays out of the check for a
  directory, so `../protocols/kst?tab=x` is a `/tree/main/` URL. Only the
  path of a target is normalised; its query string is kept as written, so
  `?a=b/../c` and `?u=http://x/y` are not altered.
  `tools/wiki_links.py --verify`, run by the CI step, reads every converted
  page with the same parser and fails on a link that is not an absolute
  URL, an anchor or a page name without `.md` and `../` (a title that
  ends in `.md` passes when a mirrored page has it), on a link to
  `/raw/main/` unless an image shares its definition, and on an image that is not relative inside `docs/` or
  `/raw/main/` above it. It prints page and line. The docs workflow
  installs markdown-it-py 3.0.0 before the rewrite.

- The panel writes the board drawing to its flash only on a bench in SAFE,
  with no arm waiting, and with the supply output off and no ON queued. The
  write (2 erases of 4 kB, 1 sector written and read back and the header for
  the 1,560-byte drawing of the RP2350-CAN; at most 3 erases for the
  largest drawing, 5,328 bytes) runs on the control task, one step per 5 ms
  pass, and pauses between two steps when the bench is armed or the supply
  comes on. It resumes from the same step on the first safe pass. Arming and
  the supply are not refused while it waits. Before, the write started after
  every fetch on a task of its own, armed or not, and each erase stalled
  both cores: STOP, OUTPUT OFF, the supply trips and the heartbeat waited
  for it, and a stall over 150 ms disarmed the bench. The settings save and
  the drawing keep ask one rule, `flash_gate_open()` in
  `shared/safety/flash_gate.c`, under the new host suite `test_flash_gate`.
  The settings save now also waits while an arm is waiting. The `artkeep`
  task and its 4,096-byte stack are gone. `tools/stack_check.py` follows the
  artwork store's flash callbacks by name (`FLASH_CALLS`).
- The log reader omits a final row without a line feed. A
  write cut off by a power loss or a full card leaves the bytes the card
  took: a row cut after `95` of `9554` read back as 95 rpm. The panel's
  reader (`log_reader_row`) ends a row at its line feed and nothing else,
  leaves an unterminated last row out, and reports it in
  `log_analysis_t.cut_row`. Past the row cap (60000 rows) the cut row is
  decided from the file's last bytes: the source reports its size and
  seeks (`log_source_t.size` and `.seek`, on the card's stdio file up to
  2 GiB and on memory), and at most 4096 bytes before the end are read. A
  source without them, or a file whose last 4096 bytes are all blanks, is
  read on to its end. Past the cap, a quoted field left open with a line
  feed as the file's last byte is not reported as a cut row. The import
  view shows ROWS in the warning colour and `LAST ROW CUT OFF - LEFT OUT`,
  on its own line below any other import warning. `tools/sense_trace.py
  --servo-csv` applies the same rule and says so in its report. The
  delimiter is sniffed from the first 2048 bytes up to their last line
  feed, so a cut row cannot change how the rows before it split. Only
  space, tab and CR after the last line feed are blank; a vertical tab or
  form feed there is a cut row, in the panel's reader and in
  `tools/sense_trace.py`.
- The BALANCE pane carries the MODELLED pill and the words "Not measured."
  (SIMULIERT, "Nicht gemessen." in German) under its readings: the angle of
  265° and the 0.42 g and 0.35 g readings are fixed values.
- A frame of a held plus or minus key on SETUP counts for at most 0.25 s
  (`ui_hold_credit()`). A 1 s stall steps at most 3 times at 8 Hz and 8
  times at 30 Hz; the repeat rate of a normal hold is unchanged.
- A pulse that ends on tick 0 of the millisecond clock starts the quiet
  window of the ESC menu detector at the fall. A supply reading or INA3221
  window stamped on tick 0 keeps that stamp on the servo screen. A flag
  marks each stamp (`esc_det_t.fell`, `stamped` in `supply_state_t` and
  `sense_link_win_t`) where the value 0 stood for "none".

- A CHAN_CFG slew above 3000 (300 %/s of the span) is refused with
  BAD_VALUE and nothing is stored; before, any value to 65535 reached the
  output bank. The PROG page's port slew has the same limit. Link protocol
  4.16. A CHAN_CFG or
  PROG slew above 3000 kept in the coprocessor's flash by an older build
  starts as 3000, on the page, in BIND_CFG and in the output bank; the
  role, endpoints and pins kept with it start as kept.
- The coprocessor's CAN receive takes the next buffer after one holding a
  frame it refuses (11-bit identifier, remote frame, length above 8), so a
  valid frame in receive buffer 1 is served in the same pass.
- A KST panel row coordinate that names no row gives no row (empty
  rectangle, no label or button text, not live) instead of the first row.
- **A PD mini set point at the input cap lies 200 mV above the sag cut
  line.** The voltage set point is capped 700 mV under the module's input
  (`PDMINI_CAP_MV`), 200 mV above the line a live output is cut at, the set
  point plus 500 mV (`PDMINI_HEADROOM_MV`). In 0.17.0 both lines were the
  same: 20000 mV asked from a 19990 mV input ran at 19490 mV, and a 10 mV
  dip to 19980 mV on 2 input reads switched it off. 200 mV is
  3000 mA through 1 m of 20 AWG cable out and back; the drop on a real
  source is not measured. The panel's voltage cap, the servo test's
  brown-out cap and the programming port's ENTER check (SUPPLY_RANGE) use
  the same 700 mV.
- An input reading under 1500 mV caps a PD mini set point at 1000 mV in
  place of passing the set point asked, and an ON asked then is not
  written: the output is held off as for a sag (bit 10 of the SUPPLY flags)
  until an OFF. The SUPPLY screen and the servo test offer the cap the
  driver writes (`pdmini_cap_mv()`): an input of 1 to 1700 mV shows 1 V, in
  place of 20 V; 20 V stays for an input not yet read.
- `who_failed` of the PD mini driver is stated as a change count that wraps
  from 65535 to 0; the SUPPLY page's AUTO rate search steps across the
  wrap.
- The run clock counts a run that starts on tick 0 from that tick. A flag
  (`in_run` in `arming_t`) marks a run, so every 32-bit tick, 0 and
  0xFFFFFFFF included, is a valid start. A start time of 0 stood for "no
  run", and a run that began on tick 0 restarted at its next pass and lost
  that pass from its length. The tick passes 0 every 2^32 ms (49.7 days).

- The ESC and SERVO classes of PROGRAMMER show that they are a model. No
  transport carries their protocols, and CONNECT, READ and WRITE send
  nothing on a wire. The class tiles, the protocol rows and the device line
  carry the MODELLED mark (SIMULIERT in German). The device line's dot sits
  in the mark, amber while a session is open and grey otherwise, and is
  never green. The device page says "Modelled on the panel: no device is
  reached." `docs/Screens.md`, `STATUS.md` and `testbench/README.md`
  describe the two classes as a model.
- The phase tap's readout on a stick run's page shows PITCH and LOST as
  `--` and no OVERRUN once the last TONE status read is 500 ms old
  (`TONE_LINK_STALE_MS`), or while the state does not come from that read.
  `tone_link_readout()` clears the status's 7 values and sets
  `tone_readout_t.read` only while a read younger than 500 ms gives the
  state; the head's warning colour follows the state.
- Aborting the servo programmer does not resend a command sent to the
  coprocessor without an answer. The panel reads registers 0 to 3 of the
  KST page instead: the `SEQ` before the command ends the request as
  dropped, with nothing written, and any other `SEQ` as restarted; a page
  that took the command runs it, and the ABORT that follows ends it with
  result ABORTED. A read that stays unanswered 3 times ends the request with
  no answer. The command's `SEQ` counts as taken only with the command's
  operation in `OP` or a refusal in `RESULT`: at the command after `SEQ`
  0xFFFF, whose `SEQ` is 0, a coprocessor that started again ends the
  request as restarted, not as done with result OK. A page whose `OP` reads
  0 after a read that named an operation started again at any `SEQ`: a
  WRITE taken at `SEQ` 1 after `SEQ` 0 by a coprocessor that then starts
  again ends as restarted, not as dropped after an abort and not as refused
  after the frame was sent again. An ABORT that the page refuses keeps these
  checks on the read after it: a coprocessor that started again under a
  running operation, or after the read that found the command taken, and
  refused the ABORT with BAD_VALUE for its `SEQ`, ends the operation as
  restarted, not as done with result OK, so the servo programmer keeps the
  record held before the write. Before, a WRITE whose answer was lost was
  sent again ahead of the ABORT and could run.
- `kst_session_power_cycled()` drops the session's backup, the record of
  its writes (`wrote_regs`) and the lock, after the end of an operation that
  runs. An edit, a write and a restore end with `KST_SES_ERR_NO_BACKUP`
  until a read of all registers takes the servo then on the line as the new
  backup, so a servo of the same type swapped in during the power cycle gets
  no value of the first. The coprocessor's port begins a new session at
  each ENTER from PWM, so on the bench the backup was already gone after a
  power cycle; `docs/ServoProgrammer.md` and its German page state it.
- The docs workflow no longer cancels a publish in progress when a later push
  starts one (`cancel-in-progress: false`).
- With the environment variable `CI` set, a missing C++ compiler fails the
  CMake configure step of `test/host`, and a missing `git`, `cmake`, `cc` or
  `c++` fails the cases of `test/tools` that need it. These checks previously skipped the affected cases and exited 0.
- The docs job and the job of the Release workflow that waits for CI with
  `tools/ci_gate.py` time out after 100 min; the gate waits up to 5400 s
  (90 min). A shorter limit ends the job while it waits.
- `tools/check_docs.py` fails when `docs/Building.md` or
  `docs/Building-de.md` has no "vX.Y and vX.Z" ESP-IDF statement.
- `tools/check_protocols.py` lists each `_Static_assert` on a module's
  constants by file and condition; removing one of two assertions in a file
  fails the check. `static_assert` counts as well.
- The cppcheck step over `shared/` resolves the headers under
  `shared/*/include`; its pathspec matched no file. `ui_seg_hero()` names its
  local `st`, which no longer shadows the file-scope `s` of the screens that
  include `ui_theme.h`, and the unused member `warn.id` is removed from the
  servo screen.
- `testbench/host/capture.sh` checks for a channel that never changed in
  time linear in the samples. The check keeps two flags per channel in place
  of the joined samples: 6 channels of 1 M samples take 0.6 s, where the
  joined string took 8 s, and 6 channels of 4 M samples take 2.2 s, where it
  took 187 s. The output is unchanged. `test/tools/test_capture_sh.py` covers
  flat, toggling, first-sample and last-sample changes, an empty capture and
  several channels.
- `docs/ServoProgrammer.md` and its German page name the servo the
  register layout and the timing come from: 1 Chaservo servo.
- The bench configurator keeps the selection and the chosen language in the
  browser (`localStorage`, key `rcbench.configurator`). Opening the page
  without a URL hash shows the stored setup in the stored language instead
  of the base setup in the browser language. A link with a setup wins
  over the stored one and stores nothing until the visitor changes it. The
  stored setup holds ids alone, so it is the same in English and German. A
  blocked or full store and an entry of another shape give the base setup
  without an error.

## 0.17.0 - 2026-10-12

The link protocol is 4.15. A 0.16 board still links and arms with a 0.17
one, since only the protocol's major number has to match. The servo
programmer for KST and Chaservo servos needs both boards at 0.17: nothing is
sent to the pages 0x32 and 0x33 unless both are 4.13 or later, no LEAVE is
sent unless both are 4.15, and a 0.17 panel with an older coprocessor explains why
the programmer is unavailable. Flash both boards.

PROGRAM on
the SERVO screen opens the programmer on the coprocessor's programming port
(GP13 on pad 17 by default): it reads all 32 registers, edits them within
the protocol core's limits, writes the changed registers only and reads each
back, keeps a backup from the first read of a session, and saves and loads a
configuration as a text file of 35 lines on the SD card. Writing requires the
ENABLE WRITE TO SERVO switch, which is off by default and takes a hold of
2 s. With a PD mini answering, CONNECT sets the supply (4.8 to 8.4 V, 50 to
3000 mA), and the coprocessor arms no bank while the port is out of PWM. The
protocol core is the module `protocols/kst/`.

Every interface to external
hardware is a module under `protocols/`, and `tools/check_protocols.py
--check` holds the modules to that rule. The READMEs carry a trademark
notice and a disclaimer, and makers and brands are named descriptively. The
READMEs and the wiki home link the bench configurator; a release carries the
2 firmware archives and `SHA256SUMS`.

The timing and the register layout
come from 1 programming card and 1 servo of unidentified model. Register effects on servo motion and programming-port pulse timing
are not measured.

### Added

- SERVO screen: a programmer for KST and Chaservo servos. PROGRAM opens an
  overlay of 5 tabs (SERVO, TUNE, PULSE, FAILSAFE, LOCKED) over the left
  card. It takes the coprocessor's programming port (GP13 on pad 17 by
  default, link protocol 4.13), reads all 32 registers, and edits dead
  band, maximum duty, boost, stretch, soft start, the speed limit, the
  pulse ends, neutral, the angles, reversion and the failsafe with the plus
  and minus keys, the keypad and choice lists. The limits are the protocol
  core's: a value past a hard limit cannot be entered, and a value past a
  soft limit shows the limit's warning and is taken after a hold of 2 s.
  Frequency, lock, the servo and gyro mode and the protection block are
  shown and never written. A write needs the switch ENABLE WRITE TO SERVO,
  which is off by default, takes a hold of 2 s, and goes off at every entry
  of the screen, link loss, coprocessor restart, stop, connect and leave;
  the first write of a session asks for a free horn. The coprocessor writes
  the changed registers only and reads each back. A backup is kept from the
  first read of a session and written back by RESTORE to the servo it was
  read from: a servo that differs from the backup in a register no write of
  the session changed takes no register of it, and the port asks for a
  read. A write that fails after earlier registers were written says that
  those changes remain. Any outcome that leaves the servo's settings
  uncertain switches the write permission off.
- SERVO screen, DUT page: PWM TARGET selects what the tester drives, the
  pins bound as SERVO PWM (OUTPUTS) or the programming port (PROG PORT), and
  PORT PWM switches the port's pulse. Sweep, hold and the automatic test
  run on the port. The programmer connects only with PROG PORT; with
  OUTPUTS it names the setting and CONNECT is locked. Both rows change only
  on a disarmed bench with no sweep and no test running and the port not in
  programming. OUTPUTS shows the port's pin as `PROG PORT` and does not
  bind it.
- Servo programmer, supply: with a PD mini answering, CONNECT sets
  PROGRAMMING VOLTAGE (4.8 to 8.4 V, default 5.0 V) and CURRENT LIMIT (50 to
  3000 mA, default 1000 mA) on the PD mini. An output that is on runs the
  session at the lower of the two voltages and the lower of the two current
  limits. Under 4.8 V CONNECT is
  refused, and so it is with programming values above the SUPPLY screen's
  limits. While the port is out of PWM the coprocessor refuses every change
  of the supply's set points and every ON, and the SET row of the SERVO
  screen and the SUPPLY screen dim those controls; OUTPUT OFF works, and an
  OFF during a frame reaches the PD mini after the port has cut the frame,
  12 ms later at most. The coprocessor arms no bank while a port is out of
  PWM and refuses the port on an armed bench. A voltage above 6.0 V needs
  HV SERVO on and a hold of 2 s, and is not stored: a stored value above
  6.0 V is loaded as 6.0 V. The SERVO tab shows the measured voltage
  and current. The port's refusals for a port without a pin, a supply
  outside the range, a bench it does not trust and a supply that does not
  reach its voltage within 3000 ms each have their own line. A supply
  command the port sets is shown on SUPPLY. The panel's STOP ends a
  session through the port's abort, with the supply off.
- Servo programmer, leaving: LEAVE returns the port to PWM without a supply
  cycle, with and without a PD mini, through the port's LEAVE operation of
  link protocol 4.15. The port holds its line low for WAIT BEFORE PWM (0 to
  10000 ms, default 100 ms, kept with the SERVO settings) before the first
  pulse; the tester's controls stay off until the port reports PWM, and
  ABORT during the wait keeps the session. A port that asks for a read or
  holds a servo in doubt is not left with a PD mini's supply on: the line
  names READ ALL or RESTORE, and STOP ends the session with the supply off.
  A coprocessor of protocol 4.13 or 4.14 gets no LEAVE: without a PD mini
  the port returns to PWM without the wait and the line says so, with a PD
  mini the line asks for the update and the session stays. Whether a KST
  servo follows PWM in programming mode, whether a written value acts
  before the next power-up, and the wait a servo needs are not measured.
- Servo programmer and ARM: CONNECT is refused on a bench that is armed,
  asked to arm or has a finger on ARM, and so are the read, the verify,
  the write, the restore and the pairing release. While the programmer
  holds the port no screen arms the bench: ARM on SERVO and on MOTOR & ESC
  is drawn disabled and takes no press, a run of the ESC stick programmer
  does not start and names the reason, and the panel refuses any other arm
  with an alert. A card put in after the panel started is mounted when the
  programmer opens or one of its actions is tapped, and the record of an
  interrupted write on it is read then.
- Servo programmer, backups: the session's backup is not offered and not
  restored once a read shows another servo than the one it was read from,
  a servo that differs in a field no write of the session set out to
  change. A write that did not start, or that the coprocessor ends with
  no register written, counts as none. LEAVE and CONNECT begin a session with that servo's own backup.
  A locked session whose backup the panel holds takes ENABLE WRITE TO
  SERVO with no servo read, for the restore of that backup alone.
- Servo programmer, files: FILES saves the servo's 32 registers as a servo
  file in the folder `KST` on the SD card under a preset name (`KST001` on)
  that the text keyboard changes, and never replaces a file. The first
  write of a session saves such a file without asking: a mounted card that
  is full or fails the write ends it with its own line. With no card
  mounted the write is sent without a file; its page says that no backup
  file is saved and that the session's backup lives in the bench until the
  session ends or the bench loses power, and the SERVO tab shows `No backup
  file: no card. Session restore only.` until a card takes the file at a
  later write. That file holds the servo as the session found it, also
  after a link loss or a panel start under a session the coprocessor
  keeps; the servo as last read is not saved as the backup file once it
  may hold written values. A card that is write protected, or that has a
  file named `KST` in place of the folder, shows `Card takes no file: write
  protected or KST is no folder.` A file is loaded from a list of every
  servo file of the folder, sorted by name without case with the proposed
  names at the place of `KST000`, the highest number first, 5 a page, that
  names each file's servo type, V6 or V8 after the 20k_sel field. The time
  a page behind the first 64 files takes is not measured. The file's editable values become pending changes and reach the servo
  only through the ordinary write procedure; a file of the other type, a
  damaged file, a file of a later format and a value past a hard limit are
  refused with the reason, a hand-edited file is named as one with the
  count of the 27 values its lines give, values past
  a soft limit wait for a hold of 2 s, and locked values that differ are
  counted as not written.
- Servo programmer, the pages before a write: the write page lists each
  changed value as `DEAD BAND: 2.0 -> 1.6 us`, the servo's value, the new
  value and the unit, a value past a soft limit in the warning colour, and
  counts the rest (`and 4 more`) past the page's 12 lines; the page of a
  file load lists the differing values the same way. CHECK THIS CHANGE
  counts from the value of the session's backup, and a confirmed soft limit
  is asked again for a value further from it. The horn lines stand on the
  first write of a session and on every write that changes REVERSION,
  NEUTRAL, PULSE LOWER, PULSE UPPER, LEFT ANGLE or RIGHT ANGLE. A tap on
  **WRITE n VALUES** with the write switch off opens the switch's page. A
  running write shows `Writing 3 registers. Frames sent: 94.` and `Writing:
  do not unplug.` and no interrupted write. A row that takes no tap is
  drawn off. The PORT row names the programming voltage and current limit
  in PWM, and the servo tester's COMMANDED reads `---` while the programmer
  holds the port. The German texts write numbers with a decimal point and
  keep SPEED LIMIT, SPEED and AFTER. The panel sends no ENTER while it
  reads a PD mini output that is on and set under 4.8 V.
- Servo programmer, interrupted writes: a record of a running write is
  stored in `KST/KST.TXT` (at most 400 bytes of text) before the write
  starts; after a link loss, a restart, an abort or a power loss during a
  write the programmer reports that the servo may hold part of it, asks for
  a read and offers the restore. The record names its port, and a servo
  that is not the record's takes no restore and no write: one on another
  port, or one with a register that holds neither the record's value nor
  the write's target. A servo whose 32 registers equal the image before
  the write or the write's target keeps the record, and the panel asks
  whether it is the servo of the write; nothing is written until the record
  is discarded. No backup file is saved while a record is held. A backup whose
  values pass a soft limit shows its warnings on a page of its own before
  the restore page. `KST/KST.TXT` is replaced through `KST/KST.NEW`, and a
  record the card does not take is written again every 5 s. An image that
  fails the layout fingerprint is shown and not written. PROGRAM ends a
  running automatic test. A coprocessor without the programming port's
  page shows the programmer as unavailable with the reason. German texts
  for every new string; 118 screenshots. Host tests: `test_kst_prog`,
  `test_kst_panel`, `test_kst_card`, `test_prog_link`.
  ([Servo programmer for KST and Chaservo servos](docs/ServoProgrammer.md))
- Servo programmer, the port is the programmer's alone: from **CONNECT**
  to the port back in PWM, **PWM TARGET** and **PORT PWM** change by no
  call of the settings (`settings_held()`), the panel writes nothing to
  the port's page and the tester sends the port no command
  (`prog_link_hold()`). A command the control task does not take within
  2 s is withdrawn and dropped when it leaves the queue
  (`kst_prog_gate_t`). A refusal of an exchange after the coprocessor took
  the operation asks for **READ ALL** before an edit, a save or a write. A
  restore, a release or a write that does not start leaves the pending
  values and the record of an interrupted write as they were. A record
  loaded from a card with a servo already read is compared with that servo
  at once.
- Servo programmer, stops and losses: a port found back in PWM without a
  command of the programmer ends the session on the panel with `Session
  ended by the port: supply off or a restart.` and the request to switch
  the servo's supply off and on; the line of a coprocessor restart asks for
  the same. An outcome applies only to the request number it carries, so a late
  result cannot end another operation. A card response for an older record
  does not release a write. **ABORT** reaches an operation the port still
  reports running after the programmer gave it up. An operation is given up
  120 s after its start however long the port reports it running. A code
  the panel has no line for is shown with its number. A save completed by the card
  after its 5 s timeout is still recognised as a saved file. A status read the coprocessor
  refuses with a code other than BAD_PAGE is sent again, and a coprocessor
  that loses the page keeps the port as it was last read. The session marks
  a register as written when its write frame is on the wire, not before.
  **PORT PWM** does not go off during a sweep or a test. A record on a
  card put in later that the programmer does not use stays on the card.
- `tools/sense_trace.py --loaded-channel N` (repeatable): names the output
  channels that have a servo connected. The `$C` and `$D` lines of every
  other channel are no moves and do not count for the 30 ms within which 2
  commands are not replayed; an edge line within 30 ms of such a command
  that no named channel's command takes is left out. The report's second
  line names the channels and counts the lines left out. With 2 servo
  outputs bound and 1 servo connected, the tool replays that servo's
  moves; without the option it replays none, as every command has the
  other output's command in the same frame. Without the option the report
  is unchanged (`test/host/fixtures/sense-trace-sim.report.txt`).
  ([First run](docs/FirstRun.md) §8.9)
- `protocols/kst/`: the protocol core for programming KST and Chaservo
  servos over the signal wire. Frame coding, the reply decoder with one
  result code per failed check, the 32-register image with raw and displayed
  values, a layout fingerprint, 24 hard and 25 soft limits, write planning
  for fields that lie in 2 registers, and a non-blocking session that reads
  every write back and undoes a plan whose write does not take. The module
  includes C standard headers only and reaches the wire through a driver of
  3 functions. The host suite runs it against a servo and
  line model (`test_kst_wire`, `test_kst_reg`, `test_kst_plan`,
  `test_kst_session`) and links its 6 headers from C++11
  (`kst_headers_cxx`). The timing
  and the register layout come from 1 programming card and 1 servo of
  unidentified model, and the effect of a register on servo motion is not
  measured. ([README](protocols/kst/README.md))
- `protocols/kst/rp2350/`: the RP2350 pin driver for the signal wire of
  KST and Chaservo servos. 1 PIO
  (programmable input/output) state machine with a program of 24 words and
  2 DMA (direct memory access) channels per line, no interrupt. It clocks a
  frame out at 25.40 us per half-cell, releases the pad, stamps every level
  change of the reply window at 26.7 ns and drives the pad low again. The
  open refuses a system clock that misses the half-cell by more than 0.2 %.
  `test_kst_pio` runs the program's words in a model of the state machine,
  and the coprocessor build fails when the assembled program differs from
  those words.
  ([README](protocols/kst/README.md#rp2350-pin-driver))
- **A programming port for KST and Chaservo servos on the coprocessor.**
  A programming port is an output of its own kind with its own pin, no
  standard servo port. Link page PROG (0x33) holds 4 ports, 1 in the
  bring-up build, on GP13 unless another pin is stored. In PWM
  (pulse-width modulation) the port renders a servo pulse from the bank's
  generator: a manual command, the SERVO page's sweep and hold through
  `TARGET`, and a SERVO_SENSE capture reach it, and a `PWM` bit switches
  the pulse. A port's pin and a slot's pin are refused both ways.
  Link page KST (0x32) runs the programming session on one port: the port
  renders no pulse for 50 ms, the pin is held low for 100 ms, then the wire
  driver has it. A port is PWM or programming, never both. The servo's
  supply is the PD mini of the SUPPLY page: ENTER switches it on at the
  voltage the panel stages, 1000 to 8400 mV, or lowers an output that is
  on above it, and never raises one. POWER_CYCLED and the operation REBOOT
  switch it off for 2000 ms and on again, and the port returns to PWM
  1000 ms after it reads on. Both times are set values; what a KST servo
  needs is not measured. With no PD mini answering the port switches
  nothing and POWER_CYCLED is the operator's word. The supply ends off
  when the heartbeat or the link is lost.
  The session runs on the coprocessor with the core's planner and limits:
  the panel sends an operation and a target image, not register writes. A
  write, a restore and a pairing release are refused unless the command
  carries the key 0x57A5, which the panel sends only with its write switch
  on. A stop, a disarm, a lost heartbeat or a silent link ends the running
  operation after the frame on the wire, at most 12 ms, and the port then
  accepts a read of all registers before any write.
  `shared/bench/kst_link.c` is the panel's half: it stages the images and
  the supply, sends the command, polls every 50 ms and fetches the image
  and the results. The servo programmer of the SERVO screen is its caller.
  The port plans a WRITE and a RESTORE after the command's frame, one
  slice of the planner in each pass of the coprocessor's main loop: bit 3
  of register 0 is set and the result reads 35 while it plans, and a
  request ends with result 33 when no order of writes exists and 34 when
  216,000 units of planner work are spent first. A stop, a disarm, an
  ABORT, a lost heartbeat, a silent link or a supply found off ends the
  planning at the next pass with nothing sent.
  LEAVE (operation 10) returns a port from PROGRAMMING to PWM without
  switching the supply: the port holds the line low for the wait in write
  register 28, 0 to 10,000 ms and 100 ms until a panel writes it, then the
  PWM generator has the pin. A wait above 10,000 ms is refused and not
  clamped. A LEAVE is refused while the port runs or plans an operation,
  while a READ_ALL is owed and while only RESTORE is accepted. In the wait
  an ABORT or a disarm returns the port to PROGRAMMING, and a supply that
  reads off ends it as under a session. Not measured on a KST or Chaservo
  servo: the wait it needs, whether it follows PWM in programming mode,
  and whether a written value acts before its next power-up.
  The link protocol is 4.15; PROG and the ports are 4.13, the planning in
  slices 4.14. Every combination of a 4.15 and an older panel and
  coprocessor links and arms, nothing is sent to 0x32 or 0x33 unless both
  are 4.13 or later, and no LEAVE is sent unless both are 4.15.
  Host tests: `test_kst_port`, `test_prog_port`, `test_kst_link`. No pulse
  of a port is measured.
  ([Link](docs/LinkKST.md))
- **A servo configuration as a text file.** `protocols/kst/kst_file.c`
  writes the 32 registers of a KST or Chaservo servo as 35 lines of ASCII
  (American Standard Code for Information Interchange) text, fewer than
  1024 bytes: one line per field with its value and unit, the registers
  in hexadecimal and a CRC-32 (cyclic redundancy check) line. A file with
  a fitting checksum is read from its registers; one with a wrong
  checksum is refused as damaged; one without the line is read as a
  person's input, field line by field line, with 15 refusal codes and the
  line number. `kst_file_load()` holds a file against the connected
  servo: a file of the other servo type is denied, only editable fields
  are taken, a hard-limit violation refuses the file and names field and
  line, soft-limit findings are returned, and a locked field that differs
  is reported and not written. `kst_type()` gives the servo type, V6 or
  V8, from `20k_sel` (register 0x04 bit 6); the mapping rests on the
  manufacturer's stated defaults and is read on 1 servo.
  `shared/logfile/kst_store.c` keeps the files in the directory `KST` of
  the card as `<name>.TXT`: it proposes `KST001` to `KST999`, checks a
  name of 32 characters or fewer with 5 distinct refusals, never
  replaces a file, and lists the files sorted by name. The name `KST`,
  regardless of letter case, is refused and `KST.TXT` is omitted from the list: the file
  is a caller's record of a write under way. FILES of the servo
  programmer uses both. Host tests: `test_kst_file`, `test_kst_store`.
  ([README](protocols/kst/README.md#configuration-file))
- **A trademark notice and a disclaimer.** `README.md` and `README-de.md`
  carry the section "Legal notice and disclaimer": KST, CHASERVO and Hitec
  are marks of their manufacturers, the names are used descriptively for
  compatibility, the project has no connection to the manufacturers, and
  the author accepts no liability, to the extent the law permits, for
  damage to servos, to connected hardware or from operating the hardware.
  `NOTICE` has the section "Trademarks" with the same paragraph and one
  sentence for every other product and company name;
  `protocols/kst/README.md`, the 7 public headers of `protocols/kst`, its
  pin driver's header and `protocols/openyge/include/openyge.h` carry a
  short form. The protocol of KST and Chaservo servos is implemented from
  wire captures of hardware the project owns, with no vendor code or
  documentation; the licensing rule in `CONTRIBUTING.md`, the manifest,
  `STATUS.md`, `README.md` and `NOTICE` names captures of the wire beside
  published specifications. The documents name the brands before a generic noun
  ("KST and Chaservo servos") and write Chaservo in full.

### Changed

- The documentation no longer marks single features as run or not run on
  hardware. The READMEs and `docs/Safety.md` state once that the project is
  under development and its functions are not verified on hardware.
- The READMEs and the wiki home link the bench configurator at
  https://subtilitas.github.io/rcbench/ in place of the build guide PDFs.
  `release.yml` attaches the 2 image archives and `SHA256SUMS` and no
  longer carries the PDFs over from the latest release.
- **The write planner for KST and Chaservo servos works in slices and a
  session plans its own writes.** `kst_plan_edit_begin()` and `kst_plan_restore_begin()` start a
  job in 176 bytes the caller holds, and `kst_plan_step(job, budget)`
  returns `KST_PLAN_BUSY` after `budget` to `budget + 9` units of work, a
  unit being a fixed piece of the search. `kst_session_edit()`,
  `kst_session_restore()` and `kst_session_release_pairing()` plan inside
  the session, 100 units per `kst_session_step()` call, and run the plan
  that results: 1 planner run per operation, and the session executes no
  plan but the one it built. On a Cortex-M33 at 150 MHz a slice costs at
  most 892 us and a begin call 64 us, computed in an emulator from the
  instructions executed with ARM GNU 14.2 at -O3 and not measured on
  hardware. A session ends planning after 216,000 units, at most 2,161
  slices, with `KST_SES_ERR_NO_PLAN` and `KST_PLAN_ERR_TOO_COMPLEX`; the
  costliest request found takes 120,136 units, and a costlier one is not
  ruled out. An abort while the session plans ends the operation with
  nothing sent. The session object is 848 bytes on a 32-bit target, up
  from 648.
  `kst_plan_edit()`, `kst_plan_restore()` and `kst_session_write()` remain
  and run the same job to its end without a cap. Every plan is the same
  byte for byte as before: the pinned digests of `test_kst_plan` and
  `test_kst_session` are unchanged, and 6,300,000 random requests give the
  plan of the planner this one replaces. The search skips work whose
  result is known: the costliest run found takes 397 to 647 ms by the
  same estimate, down from 1.2 to 3.0 s.
  The programming port of the coprocessor (`shared/outputs/kst_port.c`)
  calls `kst_session_edit()`, `kst_session_restore()` and
  `kst_session_release_pairing()`: a write command starts the planner's
  job, and each pass of core 0's main loop runs 1 slice. A write command
  reaches 1,304 bytes of stack and a pass that plans 1,016. The time of a
  pass is not measured on hardware.
  ([Performance](docs/Performance.md#the-iomcu))
- **The write planner for KST and Chaservo servos takes 488 bytes of
  stack, down from 1,272.**
  Measured by `tools/stack_check.py --iomcu` from `kst_plan_edit` down on
  the coprocessor image built with ARM GNU 14.2; 176 of them are the job
  state. The search over write
  orders is a loop over one working image with three 7-byte arrays, not a
  recursion of 7 levels with an image copy each, and the search for an
  extra write keeps a 256-bit set of candidates in place of a 512-byte
  cost table. Every plan is the same byte for byte: `test_kst_plan` pins a
  digest over the result, the violated rules and the whole plan of
  495,068 planner calls. No function signature differs.
  ([Performance](docs/Performance.md#the-iomcu))
- **`kst_session_write()` takes 56 bytes of stack, down from 256.** The
  session builds the planner's plan for the comparison into its own copy
  of the running plan, which no operation reads at that time, and holds no
  second 208-byte plan in its frame. A write command to the
  programming port for KST and Chaservo servos reaches 1,432 bytes of core 0's stack with ARM GNU
  14.2, down from 2,416, and is no longer core 0's deepest chain: that is
  a request that binds an output, 1,556 bytes of 4,096 on the image CI
  builds, down from 2,392. The session takes and refuses the same plans
  with the same results: `test_kst_session` pins a digest over the answers
  to 120,671 calls with the planner's plans and with every single-member
  change of each. One answer is added: a plan that is the session's own
  copy, or overlaps it, is refused with `KST_SES_ERR_ARG`.

- **Every interface to external hardware is a module under `protocols/`.**
  `protocols/dshot`, `ppm`, `sbus`, `openyge`, `pdmini` and `phase_tap`
  each hold a core in C11 that includes C standard headers only, the
  RP2350 pin driver in `rp2350/` where one exists (`dshot`, `ppm`,
  `pdmini`, `phase_tap`) and a `README.md` with the CMake lines for another
  pico-sdk project. The driver of a module is the INTERFACE library
  `rcbench_<name>_rp2350`. `openyge` carries its CRC-16/XMODEM
  (`openyge_crc()`), `ppm` its channel range (400 us to 2500 us) and the
  DShot and PPM drivers their pin count (8, set by `OUT_DSHOT_MAX_PINS`
  and `OUT_PPM_MAX_PINS`); `outputs_hw.c` holds each equal to the output
  bank's constant at compile time. No wire, link page or public function
  name differs, and the four PIO programs assemble to the same words. The
  rule is in `CONTRIBUTING.md`, "Where code goes".
- **`tools/check_protocols.py --check` holds the modules to the rule.** It
  fails on an include that leaves a module, on a pico-sdk header outside
  `rp2350/` or in a driver's header, on a public header without
  `extern "C"` or one that does not compile by itself as C11 and as C++17,
  on a module without a `README.md`, and on a CMake file that names another
  module. CI runs it in the host suite job.
- **Makers and brands are named descriptively, and the trademark notice
  covers every name in the tree.** The docs, the hardware pages and the
  UI name the rcbench part generically and the brand as whose product it
  works with ("servo programmer for KST and Chaservo
  servos", "the 9 profiles for YGE ESCs", "parameter table for Hitec
  servos"). The section "Legal notice and disclaimer" of `README.md` and
  `README-de.md` has a second paragraph after the one for KST, CHASERVO and
  Hitec: it names 5 groups (servo makers, ESC makers, protocol and firmware
  names, board, module and component makers, distributors) and covers every
  other maker, product, protocol and firmware name. `NOTICE`, "Trademarks",
  lists the names in 6 groups with the same statement. The public headers
  of `protocols/sbus`, `protocols/pdmini` and `protocols/dshot` carry the
  short form in their top comment, and the READMEs of `protocols/openyge`,
  `sbus`, `pdmini` and `dshot` have a section "Trademarks". The header and
  the README of `protocols/dshot` and `NOTICE` state DShot as the name of a
  protocol, without an owner or a trademark, and that the project claims no
  right in the name. `NOTICE` states that the project includes no logo or
  artwork of another party as its own artwork and that photographs of parts
  show the parts as their makers mark them. The footer of the configurator
  page links to `NOTICE` as "Trademark notice", in German "Markenhinweis".
  The name in `test_settings` is a generic one. The SETUP help lines of
  "INA228 address" and "INA3221 address" name the module of a maker, "Matek
  module" and "DAOKAI module", in German "Matek-Modul" and "DAOKAI-Modul",
  within the 36 cells of the help field. The device line of the servo
  protocol on the PROGRAMMER screen names the maker and the series, "Hitec
  servo, D-series", in German "Hitec-Servo, D-Serie", and no model.
- Configurator: below 1024 px width a control that takes the focus scrolls
  to above the bottom bar. The page sets `scroll-padding-bottom` and the
  space under the footer to the rendered height of the bar plus 16 px,
  73 px with labels of 1 line. The keyboard tests of the 4 phone cells in
  `e2e/matrix/keyboard.spec.ts` run (60 tests).

## 0.16.0 - 2026-10-10

The link protocol is 4.11. A 0.15 board still links and arms with a 0.16
one, since only the protocol's major number has to match. The SERVO_WIN page,
the INA3221 as the servo rail's meter in the automatic servo test and in the
bench log, and the `RESETS` count need both boards at 0.16: a 0.16 panel
with a 4.10 coprocessor reads the PD mini as the meter and takes the
INA3221's windows from SERVO_SENSE, and a 4.10 panel never reads the new
page. The sensor pins are a pair: a 0.16 panel offers only pairs and works
with either coprocessor, and a 0.15 panel paired with a 0.16 coprocessor
sees the pins it sets refused at the edit. Flash both boards.

The automatic
servo test reads the INA3221's CH1 when it is the rail's meter, writes a CSV
file of 19 columns (21 with the AS5600), and ends a run in which the supply
reports constant current for 1 s. Sensor SCL follows Sensor SDA, a current
monitor that resets itself is found and set up again, and coprocessor core 0
runs on a 4096-byte stack. A coprocessor debug build, `-DSENSE_TRACE=ON`,
prints the servo current's 1 ms samples, which `tools/sense_trace.py` reads
and replays.

CI adds repository checks through `tools/mutate.py`,
tests for the tools, `stack_check.py --iomcu`, `ci_gate.py` and the numbers
`check_docs.py` takes from constants.

The changes in this release have run only in the host test suite;
there is no hardware validation. The coprocessor's stack usage is not measured on a board. Neither
current monitor's response to a supply dip is measured.

### Added

- **A coprocessor debug build prints the servo current's 1 ms samples.**
  Built with `-DSENSE_TRACE=ON`, the coprocessor writes INA3221 CH1's 1 ms
  samples and CH1's bus voltage as text on its USB console: for 4 s after
  a PWM output renders another pulse width or after a capture edge, and
  for 10 s after `t` on the console. A trigger during a trace extends it.
  Core 1 samples as in the released image and copies each sample into a
  ring of 4096 records (49,152 bytes); no bus transaction is added. A
  change of the part's set-up or state is a record in the same ring and
  keeps its place among the samples, with the start time of the tick it
  was seen in. A trace whose lines a connected console has not taken
  29.8 h after its end is dropped. Core 0 writes whole lines that fit in the console's 64-byte transmit
  buffer and writes nothing without a terminal. A trigger line and the end line
  wait until core 1 has finished a tick that started at or after their
  time, 100 ms at most; an end line written without that carries its
  reason as a capital letter, and the tool reports the trace as a
  problem. A full ring drops records, and the
  trace says where and how many; its end line counts every one from
  before its end. A trace is about 8.6 bytes a sample. The
  option is off by default: a released image holds none of this code, and
  CI fails when it does. `tools/sense_trace.py` reads every line of a
  captured console against the format and each trace against its end
  line: a line inside a trace that is neither a whole line of the format
  nor a console line starting `rcbench-iomcu:` is damage, the trace is
  reported, none of its moves is replayed and the exit code is 1. The
  format has no check value, so a line cut inside its last number is read
  as cut. The tool writes a CSV file for each trace and replays every move through
  the movement rules (`shared/servo/servo_move.c`) with the
  filter at 1, 4 and 8 samples and the band at 0.02, 0.05 and 0.10 A. From
  the traces alone it prints which settings see and time every move, each
  setting's median arrival and how far apart the settings put one move's
  arrival, and says that no arrival is compared with the horn. With a
  servo test's CSV file recorded with the AS5600 it prints each arrival
  less the encoder's travel time and the median per setting. A move is
  not replayed when a window its levels come from has no sample, missing
  records or a change of the part's state; a clipped sample in a level
  counts as 4094 steps, as in the replay.
  [First run](docs/FirstRun.md) §8.9 has the bench procedure in two parts,
  the first without an encoder. Host suite only; not run on hardware. Not measured:
  the time the lines add to a pass of core 0.
- **`tools/mutate.py`.** Changes one line of `shared/` at a time in a copy
  of the tree (a comparison flipped, a bound plus or minus 1, a stored
  assignment dropped), builds and runs the host suite and reports the
  changes the suite passes with. By default the lines changed since
  `origin/main`, at most 60 mutants, a run within 2700 s. CI runs it on
  pull requests and does not fail on a survivor.
- **Tests for the tools.** `test/tools/` holds pytest cases for
  `coverage.py`, `check_docs.py`, `check_sanitizers.py`, `render_ui.py`,
  `stack_check.py`, `mutate.py`, `ci_gate.py`, `pinmap_check.py` and
  `wiki_links.py`; CI runs them in a job of their own.
- **A stack check for the coprocessor.** `tools/stack_check.py --iomcu`
  reads each core's deepest call chain and the deepest interrupt handler
  out of the RP2350 image and fails when chain, one interrupt and 256 bytes
  exceed the core's stack. The pico-sdk's `panic()` and what it calls to
  print are part of a chain. With `--check-doc` it holds core 0's row of
  the table in `docs/Performance.md` and its German page. CI runs it after
  the coprocessor build.
- **The coverage figure in the READMEs.** `README.md` and `README-de.md`
  state the total, the line counts and the two floors; `tools/coverage.py`
  writes them and `--check` fails when they differ from the measurement.
- **`tools/ci_gate.py`.** Waits for the CI run on a commit and fails unless
  one passed.
- **The coprocessor keeps the last 4 windows of the servo's current.** The
  new read-only page SERVO_WIN (0x31, protocol 4.11) holds the last 4
  complete 50 ms windows of INA3221 CH1, 200 ms, newest first: for each the
  mean, highest and lowest current in mA, the mean and lowest bus voltage in
  mV, whether a window closed with that number, and how many of its samples
  read an end of the range. SERVO_SENSE shows the last window alone, and a
  host that reads it more than 50 ms apart misses windows. A clipped sample
  counts in SERVO_WIN at the end of the range, 1.638 A or -1.6384 A on the
  0.1 Ω shunt, and is counted; SERVO_SENSE's figures leave it out as
  before. The page also carries the capture's state and count. Host suite
  only; not run on hardware.
- **The bench log has every 50 ms window of the servo's current.** On a
  4.11 coprocessor with INA3221 CH1 enabled the panel reads SERVO_WIN every
  poll and takes each window number once, in order. A poll that brings more
  than one window writes one row for each: the rows of one poll carry the
  same `time`, the sample is in the last, and the rows before it hold the
  window alone. No window is lost while two reads lie at most 200 ms apart,
  and a reply lost on the link loses none; beyond the ring's 4 windows the
  lost ones are counted. A log read from SERVO_SENSE alone, as with an
  older coprocessor or with CH1 off, skips 1 window in 17 at a 53 ms poll.
  CH1's figures in the log count a clipped sample at the end of the range,
  1.638 A on the 0.1 Ω shunt. The read costs 6 CAN frames more per poll,
  0.93 ms of bus time, 16 frames in place of 10.
- **The panel names the servo rail's meter.** Once per poll it is the
  INA3221's CH1, the PD mini or the model: the INA3221 after 1000 ms in
  which it is on with CH1, the coprocessor speaks 4.11 and holds the
  set-up, the part is online and identified on a bus that is not stuck, a
  window with current samples closed in the last 200 ms and its reset count
  stands. The band says `coprocessor older than 4.11 -- servo current read
  from PD mini` once per link-up for a 4.7 to 4.10 coprocessor, and
  `INA3221 reset itself -- check its supply` once per reset. Host suite
  only; not run on hardware.
- **The profile generator and the card reader are held to one verdict.**
  The host suite's `esc_parity` test (`test/host/fuzz_parity.py`, Python 3)
  changes the profiles of record in structure and in text, 1500 cases from
  each of 2 fixed seeds, and fails on a file `tools/gen_esc_profiles.py`
  and `esc_profile_parse()` read differently. 6.2 s on one x86-64 host,
  8.1 s in the sanitizer build; ctest stops it after 120 s. It is not in
  the coverage build. `tools/mutate.py` copies the generator beside the
  suite.
- **Heartbeat cases at the limits.** `test_heartbeat` holds an interval of
  3, 4, 150 and 151 ms, the 150 ms of silence, the run of 4 good intervals,
  the counters, the generator's 20 ms period and its resume after a stop,
  each at tick 0 and across the wrap of the millisecond count. The suite
  fails on each of the 36 mutants `tools/mutate.py` makes of
  `shared/safety/heartbeat.c`; `heartbeat.c` is unchanged.

### Changed

- **Coprocessor core 0 runs on a 4096-byte stack.** `PICO_STACK_SIZE` is
  0x1000 in `firmware/iomcu/CMakeLists.txt`; the pico-sdk's default is
  2048 bytes. The deepest chain from `main()` is 1516 bytes and one
  interrupt 528. The stack fills the RAM region `SCRATCH_Y`, 0x20081000 to
  0x20082000.
- **The wiki and a release wait for CI.** `docs.yml` and `release.yml`
  start as before, on a push to `main` that touches `docs/` and on a `v*`
  tag, and their first step waits for the CI run on the same commit, at
  most 5400 s. Nothing is published when that run fails, is cancelled or
  does not exist after 600 s. A manual run is held to the same rule.
- **`coverage.py --check` fails on a source that is not measured.** A C
  file under `shared/` that is in neither of the tool's two lists, that the
  suite does not compile, or that no test links fails the check; a file no
  test links is measured at 0%.
- **`check_sanitizers.py` holds the flags whole.** Every compile command of
  the sanitizer build carries `-fsanitize=address,undefined`,
  `-fno-sanitize-recover=all` and `-fno-omit-frame-pointer` and no other
  flag of that family; a build with AddressSanitizer alone fails.
- **`check_docs.py` holds numbers to constants.** The protocol version, the
  heartbeat and link timings, the heartbeat and CAN pins, the coverage
  floors and the stack margin the pages state, every table row that names
  a C constant, the frame-cost ceiling table against `ci.yml`, and the IO
  board's pin counts against `pinmap.json`.
- **`render_ui.py --fit` fails on an English overflow.** Three English
  overflows the layout has are listed by name in the tool and printed as
  `known`; any other fails, in either language.
- **`stack_check.py --check-doc`.** Holds the task table and the count of
  calls through a pointer in `docs/Performance.md` and its German page to
  the ESP-IDF v5.4 build; the count reads 176.
- **CI.** `pinmap_check.py` runs in the coprocessor job. cppcheck's
  warning, performance and portability classes run over `firmware/`. A
  failed Codecov upload fails the host job. The CI run of a push to `main`
  is not cancelled by a later push.

- **The automatic servo test reads the servo rail's meter, and one meter
  per run.** A run started while the INA3221 is the rail's meter and the
  supply is the PD mini reads CH1's 50 ms windows, 20 a second: idle and
  holding current from the windows that lie wholly in the phase, the peak
  from a window's highest or lowest 1 ms sample, the step's voltage and the
  new `V min` column from CH1's bus voltage at the load side of the shunt.
  The supply is read for its state only, and none of its voltages or
  currents is used or logged. Moves are timed by the panel from the
  windows: a travel time is late by up to 145 ms, an upper bound, and
  TRAVEL TIME is reported and not checked, as on the PD mini. A run on the
  INA3221 ends ABORTED, the output off and the servo released, when the
  INA3221 stops being the meter (`INA3221 reset itself`, `INA3221 not
  answering`, `INA3221 window without current`, `INA3221 set-up not held`)
  and when no window reaches it for 500 ms; it never goes on with the PD
  mini. A run that starts on the PD mini reads it to its end. The report
  names the supply, the meter of the current and of the voltage, the shunt
  and its range, and, on the PD mini with the INA3221 on in SETUP, why the
  INA3221 was not read. The result box on the SERVO screen names the meter.
  Windows that one read brings carry times 50 ms apart, each the latest it
  can have closed.
  A negative current is a reading: the limits, the peak and STALL AT take
  its magnitude, the CSV keeps the sign, and a run whose idle current is
  below -0.020 A says `Current reads negative at rest: shunt direction`. A
  window with a sample at an end of the INA3221's range is a reading like
  any other; the CSV counts its clipped samples and the report the clipped
  windows. Host suite only; not run on hardware.
- **A supply in constant current for 1 s ends a servo test.** A supply at
  its current limit reads the limit, so no reading was above a STALL AT at
  or above that limit, and both default to 2.00 A: a servo on a stop ran the
  whole test and read PASS. A run ends `constant current for 1 s` once the
  supply reports constant current in every reading for 1000 ms, on either
  meter and whatever STALL AT is. A shorter period neither ends nor fails the test;
  the report's `Const. current` line counts its readings and gives the
  longest stretch. A STALL AT at or above the current limit, or at or above
  the INA3221's range (1.638 A on the 0.1 Ohm shunt, under the default
  2.00 A), does not stop START TEST: the TEST page and the report say
  `STALL AT 2.00 A cannot be reached: current limit 2.00 A`. Not measured:
  what a PD mini reports with a servo on a stop.
- **A reading equal to a LIMITS value passes it.** IDLE CURRENT, HOLD
  CURRENT and STALL AT are compared in whole mA, by one function the
  verdict and the report share. A reading of 0.050 A against a limit of
  0.05 A read FAIL for 138 of the 500 values a limit takes, and for 8 of
  STALL AT's 99, because the setting and the reading are different floats
  for the same number of mA.
- **The servo test's CSV names its meter.** Six columns follow the ones a
  file had: `meter` (`INA3221`, `PDMINI` or `MODEL`) on every row, and on
  the INA3221 `window`, `current max (A)`, `current min (A)`, `voltage min
  (V)` and `clipped`. The first 13 columns, and the two of the AS5600 after
  them, keep their places; the log viewer reads files with and without the
  new columns. The report's step table has a `V min` column.
- **One CSV per servo test.** The armed bench's own log writes no row while
  a servo test runs; its time column steps over the test and its rows start
  again when the test ends. The SERVO screen tells the panel of a run's
  start and end in the call that makes them.
- **The SERVO screen shows the servo rail's meter.** The CURRENT row, the
  line over the plot and the plot show the reading of the meter the panel
  names: with the INA3221 as the meter, CH1's 50 ms windows -- the mean
  current, the mean bus voltage at the load side of the shunt and their
  product, one point of the plot per window -- under the name
  `INA3221 CH1`; otherwise the supply's samples under `SUPPLY`, the PD
  mini's or the model's. The CURRENT row no longer shows the feedback's
  current, which no firmware supplied: it read `---` on every panel. A
  current is signed, in hundredths of an amp, and `-0.02 A` is shown as
  that. A window with a sample at an end of the INA3221's range shows its
  mean in the warning colour. A reading that did not arrive is `---` in the
  row and `--` on the line; a link that goes down takes the INA3221's last
  window with it. The plot is emptied when the INA3221 becomes or stops
  being the meter, and each window and supply sample carries the meter of
  the poll that took it, so the trace holds the readings taken under the
  meter it names and no others. The row's value is repainted by itself when its digits
  or colour change; `frame_cost.py servo-current` measures an armed frame
  with a window at 4,056 cache-line fills and CI holds it to 4,500. Host
  suite only; not run on hardware.
- **Sensor SCL follows Sensor SDA, and a set-up the coprocessor does not
  hold is marked on its row.** On SETUP > INTERFACES Sensor SDA steps
  through −1, 0, 4, 6, 14, 16, 18, 20 and 26 and stops at both ends: −1
  for no sensor bus, and the SDA pins of an I2C block's pair that the
  RP2350-CAN brings out and does not reserve. Sensor SCL is the GPIO after
  it, shown without keys. A stored `sns_scl` is not read; a stored
  Sensor SDA outside those values loads as 16. A row whose value the
  coprocessor's page does not hold (not written yet, or refused) has its
  edge and value in the warning colour and reads `Not taken by the
  coprocessor`, until the page holds it: the current monitors' rows, the
  two pins, AS5600 and the phase tap's rows. The 30 s alert is unchanged.
  The coprocessor's SENSE page refuses SDA and SCL that are not one I2C
  block's pair whatever ENABLE holds; with ENABLE 0 it took them and
  refused the part enabled afterwards. ENABLE 0 with SDA or SCL 0, a
  panel's pins that are not set, is taken as before. No register changes;
  the protocol stays 4.11. Host suite only; not run on hardware.
- **The INA3221 address hint names the A0 bridge.** The DAOKAI module ships
  with all four A0 solder bridges open and its address floats between 0x40
  and 0x41; 0x40, the default, needs A0 bridged to GND. The hint on SETUP
  and the INTERFACES table say so.
- **A capture's holding level is a signed register.** SERVO_SENSE's
  `CAP_HOLD_MA` takes -32768 to 32767 mA where it took 0 to 32767 and
  refused the rest: an end that holds near 0 A reads below zero by the
  INA3221's offset and can be armed. A value of 0 to 32767 means what it
  meant. The panel arms no capture.
- **The die temperature and the INA3221's flags are read 25 times a
  second.** The INA228's DIETEMP and the INA3221's Mask/Enable give every
  second of their 50 Hz slots to the read-back of a set-up register. Every
  other read keeps its rate, and no tick takes more bus time: 690 µs at
  most on an even tick, 742.5 µs in the tick that reads a set-up register a
  second time.

- **The throttle changes only on an armed bench.** On MOTOR & ESC the
  slider, its `-1` and `+1` steps and the rotary knob are refused while the
  bench is not armed: nothing is sent, and the slider and the readout stay
  at 0.0 %. They are drawn dimmed and the line under the track reads
  `ARM FIRST`. Not armed runs from the disarm until the bench reports armed,
  so a control touched between a completed ARM hold and the bench's answer
  is refused too, and so is one touched from a DISARM the screen asks for,
  or a STOP on an armed bench, until the bench reports disarmed. SERVO's
  position controls follow the same rule, from one definition both screens
  read (`ui_value_gate.h`), and a sweep, a pause, a held position and a run
  of the automatic test end where the DISARM or STOP is asked. The screen returns the throttle to 0 % at every disarm
  itself and drops a throttle posted and not yet sent. A knob turn made
  while not armed is not kept. Host suite only; not run on hardware.
- **RELEASE on SERVO sets the value shown to the rest.** On an armed bench
  RELEASE puts the pins at the rest, and the commanded value becomes that
  rest, as at an arm: 1500 us for STANDARD PWM, 760 us for NARROW 760,
  without TRIM. A drag under way ends, and the first drag or knob turn after
  it starts from the rest, where it counted from the position before the
  release. The release a run of the automatic test ends with and the one a
  changed type sends on a resting bench do the same. On a disarmed bench
  RELEASE is sent and the value stays. Host suite only; not run on hardware.
- **A servo position changes only on an armed bench.** On SERVO the dial,
  the rotary knob, CENTRE and SWEEP are refused while the bench is disarmed:
  nothing is sent, and the horn and COMMANDED stay at the position last
  driven. CENTRE is drawn dimmed with SWEEP, the horn is drawn dimmed and
  the left card reads `ARM FIRST`. At every arm the commanded value becomes
  the rest the pins drive, the midpoint of the channel's endpoints (1500 us
  for STANDARD PWM, 760 us for NARROW 760), and the first drag or knob turn
  starts from it. A knob turn made while disarmed is not kept. A drag ends
  at an arm, a disarm and a stop, and a position, a sweep or a pause posted
  and not yet sent at a disarm or a stop is not sent. A bench disarmed while
  ARM's flash runs shows ARM in its own green. Host suite only; not run on
  hardware.

### Fixed

- **`tools/gen_esc_profiles.py` refuses two malformed profiles it ended
  on with a Python exception.** An `applies_to` entry that is a list or an
  object raised `TypeError`, and a file nested about 1,000 levels or deeper
  raised `RecursionError`. Both are refused with the generator's own
  message, as the card reader refuses them; nesting is checked before the
  NUL check, so a file with both faults names the nesting.
- **A current monitor that resets itself is found and set up again.** An
  INA228 or INA3221 whose supply dips answers every read afterwards on its
  power-on set-up, and stayed online on it until the coprocessor restarted
  or the set-up was written again. The INA228 then reads a quarter of the
  current on the default MATEK set-up (200 µΩ, 204.8 A, ADCRANGE 1), with
  the valid flags set and its charge and energy counting from 0 as the
  run's: 25 A for 100 A in the host model. The INA3221 gives one CH1 result
  every 6.6 ms where the bench reads one every 1 ms. The coprocessor reads
  the INA228's ADC_CONFIG and the INA3221's Configuration back every 40 ms.
  A value other than the one written, read twice in a row, takes the part
  offline, empties the 50 ms window being filled from it, ends the INA228's
  charge and energy for the run, ends a move capture as lost, and counts in
  SENSE register 31 (`RESETS`, protocol 4.11: INA228 low byte, INA3221 high
  byte, each modulo 256). The part is set up again 1000 ms later. Samples
  read in the up to 40 ms before the reset is found stay in the window that
  closed in that time. Host suite only; whether either module resets on a
  supply dip is not measured.
- **Scrolling the SETUP list changes no value.** A `-` or `+` key stepped
  its setting when the finger came down, and the list scrolls by a drag that
  starts anywhere on it, the key columns included (`-` at x 556 to 599, `+`
  at x 726 to 769, the whole height of the list). A scroll swipe that
  started on a key column had stepped the setting under the finger before
  it scrolled: INTERFACES scrolled twice from its bottom row showed INA3221
  shunt 99.9 mOhm and Sensor SDA 15, one step under their defaults, and a
  stepped value is in force at once. A key is a tap: it steps once when the
  finger that pressed it lifts inside it, no more than 8 px from the press
  in x and in y. A key held steps for the first time 0.45 s after the press
  and then as before (8 a second, 30 a second from 2.25 s; 5 steps after
  1.00 s, 38 after 3.00 s); the lift after a hold adds none. Sideways travel
  of more than 8 px gives the key up. A second finger does nothing on SETUP
  while one presses or scrolls. A key is its column over its own row; the
  4 px between two rows step nothing. Host suite only; not run on hardware.
- **PROGRAMMER's controls take a tap.** Every control previously acted on
  the initial press, including the stick timing's DEFAULTS and step keys.
  Touching one and then moving away had already activated it. A control
  acts when the finger lifts inside it, no more than 8 px from the press.
  ABORT of a stick run still acts on the press, HOLD TO RUN keeps its 2 s
  hold and the search keyboard its keys.
- **A LOGS button acts where it was pressed.** RESCAN, OPEN, DELETE, the
  import view's buttons and the plot's footer acted on the lift wherever the
  finger was: a press on DELETE that slid away still asked the delete
  question. A button or a row acts when the finger that pressed it lifts
  inside it, having moved no more than 8 px. A second finger on the file
  list or the import view does nothing.
- **A release the panel makes presses nothing.** A touch carried from the
  screen into the status band is released for the screen at its last point
  there, and a contact that is more than 120 px from its previous report is
  released where it was. Both could land on the control that was pressed
  and activate it: a tile or a tab carried into the band, a keypad key under
  a contact that jumped. Such a release ends the press or the drag and
  activates no tile, tab, key, button or row, on every screen. STOP, DISARM,
  OUTPUT OFF and START TEST while a servo test runs take it as before. The
  press that follows a jump is a press, except on a key of the SETUP list,
  where it scrolls and steps nothing.
- **An armed bench's log has a row for every sample, and its time column is
  wall time.** The panel wrote a row only in a pass of its control task in
  which the 50 ms poll gate and a second, independent 50 ms gate were both
  open. A command's write ahead of the poll shifted the 5 ms passes against
  the two gates, and no row was written until they lined up again. Two runs
  on hardware with firmware 0.14.0 showed it: 2508 of 3817 INA3221 windows
  (65.7 %) not logged in a run of 190.8 s, with gaps of up to 605 windows
  (30.25 s), and 1712 of 2986 (57.3 %) in a run of 149.3 s; 28 of 28 and 20
  of 21 gaps began within 0.15 s of a servo command. The time column grew
  only with a written row and ended at 69.0 s for the 190.8 s run. Every
  armed run's log was thinned this way, a motor run's included. A row is
  written for every sample the poll takes, and `time` is the wall time since
  the arm, across the tick's wrap at 2^32 ms; a stretch without samples and
  rows dropped by a full queue show as a step in it. Charge and energy were
  integrated on the sample's own interval and are unchanged. A supply run's
  log and a servo test's CSV have one gate each and are unchanged. The rule
  is `shared/bench/log_cadence.c`, tested on the host against a model of the
  pass grid; it has not run on hardware. Single windows are still skipped
  where the poll (52.9 ms measured) is longer than the 50 ms window.

## 0.15.0 - 2026-10-09

The link protocol is 4.10. A 0.14 board still links and arms with a 0.15
one, since only the protocol's major number has to match; the binding write
on OUTPUTS needs both boards at 0.15, because the panel prepares and commits the binding pages only with
a 4.10 coprocessor. The AS5600 encoder requires a 4.9 coprocessor. Flash both boards.

The panel and the coprocessor keep an arm latch, a
restarted coprocessor is not armed again, a touch has one owner from its
press to its release, and an edit on OUTPUTS with a current sensor enabled
no longer loses the binding. The log viewer's plot pans with one finger on
request, and an AS5600 can serve as a rotary knob or as a servo's output
encoder.

The touch contact ownership, the arm latch and the OUTPUTS binding
write have run on the host suite only; none of the AS5600 work has run on
hardware.

### Fixed

- **A restarted coprocessor is not armed again.** The coprocessor starts with
  an arm latch set and sets it on 200 ms of link silence, on a distrusted
  heartbeat and when it refuses an ARM; only CLEAR releases it, and the
  panel writes CLEAR only for an arm an operator held. The supply's ON and
  the STATUS page do not read the latch. The panel latches a stop, disarms
  its bank and zeroes the throttle when the link goes quiet while armed, and
  when a coprocessor starts answering under a bank armed without one. Any request left unanswered while the link is up takes the link down on
  the control task's next pass, regardless of which service sent it, and the panel
  sends nothing more until then; armed or arming, the stop is latched as the
  request ends. This changes no register and no frame.
- **The first arm after a STOP is taken on the first hold.** After its 100 ms
  settle the panel reads the STATUS fault register once a pass until the
  coprocessor reports the heartbeat trusted, for at most 200 ms more, and
  writes CLEAR only then. If the coprocessor does not report a trusted heartbeat, the arm request
  is abandoned without writing anything.
- **CHAN_CFG and OUTPUTS while armed.** The coprocessor refuses with
  BAD_VALUE an OUTPUTS write that changes a slot and a CHAN_CFG write that
  changes a role or anything of a throttle channel. A surface's slew and
  pulse range are taken armed, as the SERVO screen writes them.

The decisions are `shared/safety/safety_gate.c` and
`shared/safety/arming.c`, host-tested in `test_safety_gate` and
`test_arming`. Not run on hardware.

- **A failed write on OUTPUTS no longer loses the binding.** Known issue in
  0.14.0: with a current sensor enabled under SETUP, INTERFACES, a tap on
  OUTPUTS or PICK A PIN can end with `NO LINK` and `FAULT 01` and leave the
  stored binding empty or mixed. Workaround on 0.14.0: switch the sensor off
  under SETUP, INTERFACES, edit the binding, wait 3 s, restart both boards,
  switch the sensor on again. Why a frame is lost only with a sensor
  enabled is not known. What changes:
  - A binding is written one frame per exchange, each acknowledged before
    the next is sent, in place of 8 frames back to back into the
    coprocessor's 2 receive buffers. Every write wider than one frame goes
    out this way.
  - Protocol 4.10 adds the pages BIND_CFG (0x2E), BIND_OUT (0x2F) and BIND
    (0x30). The panel prepares both output pages on a 4.10 coprocessor and
    one commit, carrying their CRC-16, puts both in force or neither. A
    frame lost anywhere in the sequence leaves the binding in force and the
    binding in flash as they were. A coprocessor older than 4.10 is written
    entry by entry and can still be left with a mixed page by a lost frame.
  - A binding that did not read is shown as not read, and one whose pages
    describe no binding as that, with the last binding read kept on the
    screen, dimmed. Neither is treated as nothing bound: no tap on OUTPUTS
    or PICK A PIN writes until a read succeeds. For pages that describe no
    binding, `HOLD: UNBIND ALL PINS`, held 2 s, writes a binding with no
    pin.
  - A write refused because the SERVO frame rate could not be put back says
    `REFUSED`, not `NO LINK`.
- **Picking a protocol on OUTPUTS writes nothing.** It selects which
  protocol's pins appear ticked and which protocol the next tick assigns.
  Only ticking or unticking a pin writes a binding.
- **OFF stays picked.** With OFF picked every bound pin shows its protocol's
  name, and no pin can be ticked; the screen says `OFF SHOWS ALL, EDITS
  NOTHING`. OFF is kept until another entry is picked or the screen is left.
  From 0.8.1 to 0.14.0 the list went back to a protocol after one write.
- **`DSHOT300 BIDIR` and `DSHOT600 BIDIR` fit the protocol list and a pin's
  cell.** The list is 266 px wide for the 224 px of the name; a cell prints
  the protocol under the pin's box and name, 112 px in 121.

The sequences are `shared/link/link_port.c`, `shared/outputs/bind_link.c`
and `shared/outputs/out_stage.c`, host-tested in `test_bind_link` against a
model of the 2-frame receive buffer. Not run on hardware.

The log viewer's plot has a setting, SETUP → APPLICATION → One finger pans
(Ein Finger schiebt), off by default. While it is on and the view is zoomed
in, a finger that moves more than 10 px pans the view; a shorter touch still
selects a value. With it off, one finger moves the cursor and two fingers pan,
as before.

### Added

- **A rotary knob on the panel.** An AS5600 magnetic angle sensor on the
  panel's I2C terminal (GPIO8 and GPIO9, 0x36) turns the throttle on MOTOR &
  ESC and the horn on SERVO by how far it turns, with the touch slider's
  rules: relative, never arming, back to zero on a disarm, dropped on a frame
  that lost touch events or changed screen, never replacing a waiting arm,
  disarm, release or peak reset, and a sensor that stops answering adds nothing.
  SETUP, APPLICATION has Rotary knob (OFF by default) and Knob scale (90 to
  720 deg of knob per full slider span, 270 by default). A task of its own
  reads STATUS, RAW ANGLE and MAGNITUDE as three transactions every 10 ms,
  each with a 5 ms bus timeout.
  `shared/bench/knob.c` decodes RAW ANGLE, STATUS and MAGNITUDE and maps
  steps across the 4095 to 0 wrap. Not run on hardware. Known limitation: on the Waveshare ESP32-S3 Touch
  LCD 7 panel the board's CH422G I/O expander answers at I2C addresses 0x20
  to 0x27 and 0x30 to 0x3F, which includes the AS5600's fixed address 0x36,
  so an AS5600 knob cannot be read on that bus. Rotary knob is OFF by
  default.

### Added

- **Output encoder on the SENSE page (protocol 4.9).** An ams OSRAM AS5600
  magnetic angle sensor on a servo's output shaft, at 0x36 on the sensor bus
  beside the INA parts. SENSE's ENABLE takes bit 2 for it, and registers 26
  to 31 carry its flags (answering, magnet detected, too weak, too strong,
  an impossible STATUS, angle valid), RAW ANGLE (0 to 4095, 0.0879 degrees a
  count), MAGNITUDE, an angle sample count and the time the angle has stayed
  within 12 counts (1.05 degrees) of an anchor, in ms. The coprocessor reads
  STATUS and RAW ANGLE at 500 Hz on the 1 ms schedule's ticks without a
  rotation item, each register in a transaction of its own; one slot in 25
  reads RAW ANGLE, AGC and MAGNITUDE instead of STATUS, so the angle is
  sampled every 2 ms. The still time is kept at the 2 ms sample interval, so the panel times the end of a move whatever its
  polling interval. The panel writes bit 2 and reads registers 26 to 31 only
  from a coprocessor that names 4.9 and says
  `coprocessor older than 4.9 -- AS5600 not read` for an older one; it says
  `AS5600 not answering at 0x36` and the three magnet messages once each.
  An angle read with STATUS MD clear (no magnet, field below 8 mT) is not a
  position: the coprocessor holds no still time for it and the panel hands it
  to no consumer, so MEASURED shows `---`, ENC CENTRE stores nothing and a
  run judges no angle. With ML or MH set beside MD the angle is used and the
  condition is reported. STATUS bits 7, 6, 2, 1 and 0 are blank in the
  datasheet and are masked off; the probe takes any answer at 0x36 as the
  part except ML and MH both set. The driver is `shared/sense/as5600.c`.
- **AS5600 in SETUP, INTERFACES, and on SERVO.** An AS5600 row (OFF at the
  start) and AS5600 centre, the sensor's count at the servo's neutral. The
  SERVO screen's MEASURED row shows the angle from the centre, and ENC CENTRE
  on the DUT page takes the live count as the centre.
- **Angle results in the automatic servo test.** With AS5600 on, each step
  reports the end angles, the angle error against the commanded angle and a
  travel time measured from the angle: the command to the start of 100 ms
  within 1.05 degrees (`SERVO_TEST_ENC_TOL_COUNTS`, `SERVO_TEST_ENC_HOLD_MS`),
  beside the supply current's, which is unchanged. The CSV gains `angle (deg)`
  and `travel angle (ms)` columns, each row taking the newest angle taken at
  or before it, and the report an ENCODER section; the
  deadband is reported as not measured, since the moves go end to end. With
  AS5600 off, the CSV and the report are as before. Angles are compared and
  averaged on the circle: movement the shortest way round, end angles as
  offsets from the step's first, the error wrapped to -180 to +180 degrees.
  An end more than 180 degrees from the centre count is reported 360 degrees
  off; turns are not counted. The report says how often the sensor reported
  no magnet and how many readings had the field too weak or too strong.

None of the encoder work has run on hardware.

### Changed

- **Arming returns the MOTOR & ESC throttle to 0 %.** The slider, the readout
  and the `-1` and `+1` steps are at 0.0 % when the ARM hold completes,
  whatever was set on the disarmed bench: a slider at 60.5 % before the arm
  posts 1.0 % on the first `+1`, where it posted 61.5 %. A throttle command
  waiting at that moment is dropped, and a drag under way ends there and at a
  disarm. A throttle set after the hold completes is kept. A bench armed
  without the hold (a stick run on PROGRAMMER) returns the slider to 0 % when
  it reports armed.
- **One finger drags the SERVO dial.** A press by a second finger anywhere on
  the screen ends a drag on the dial, as it ends a drag on a slider.

### Fixed

- **A touch has one owner from its press to its release.** The router hands
  a screen a move or a release only for a contact whose press it handed that
  screen. A contact that slides from the screen into the status band (the top
  48 px) is released for the screen at its last point on the screen; one that
  comes down on the band reaches no screen, and neither does one that was
  down when the screen changed or touch events were lost. A drag that ended
  on the band stayed latched to its track id: on an armed MOTOR & ESC a later
  touch that landed in the 6 px of band under STOP and crossed into the
  screen moved the throttle by its own distance from the first drag's origin
  (14.5 % to 100.0 % in the host test); on SUPPLY the next hold on OUTPUT ON
  switched nothing on and its lift moved the voltage set point from 6.72 V to
  the 21.00 V cap. The same latch held SERVO's dial and SPEED. Assumes the
  GT911 gives a lone finger the same track id on successive touches; not
  measured on a panel.
- **The SERVO dial's drag ends with every press and when the screen is
  left.** A home tap by a second finger during a drag left the dial latched;
  back on SERVO a contact that pressed beside the dial and slid onto it
  commanded a position.
- **SUPPLY drops a held press when a press with the same track id arrives.**
- **A knob command withdrawn after a stop or a disarm leaves SERVO holding
  nothing.** The withdrawal restored the screen's record of a held output on
  a disarmed bench, and the next change of SPEED posted the position again.
  The coprocessor holds a disarmed bank at rest, so no pin moved.

## 0.14.0 - 2026-10-09

The link protocol is 4.8. A 0.13 board still links and arms with a 0.14
one, since only the protocol's major number has to match; the current
monitors and the phase tap need both boards at 0.14, because the panel
reads SENSE only from a 4.7 coprocessor and TONE only from a 4.8 one.
The coprocessor reads an INA228 in the ESC's power path and an INA3221 on the
servo rail over I2C at 400 kHz, and the panel sets them up under SETUP →
INTERFACES and shows them on MOTOR & ESC, in alerts and in the run log.
The coprocessor captures an ESC's beeps on one motor phase (the phase tap,
GP22 by default), and the panel sets it up under SETUP → INTERFACES and
shows it on PROGRAMMER → ESC STICK; stick programming still detects beeps
from the supply current. The servo test no longer fails small servos it
cannot measure, the coprocessor refuses the module's own pins, and the log
viewer zooms and pans with two fingers. None of the sensor or tap work has
run on hardware.

### Added

- **TONE link page and the phase tap's capture (protocol 4.8).** TONE
  (0x2D) sets up and reads the tap that hears an ESC's beeps on one motor
  phase through a series resistor and a zener clamp: enable, the GPIO
  (default 22, pad 29), the lowest and highest tone (50 to 2000 Hz and up to
  6900 Hz), the pitch change that splits a beep (0 to 50 %), the silence that
  ends one (1 to 100 ms, at least the lowest tone's period) and the periods
  that make one (1 to 64). The GPIO is refused past the bank, on a reserved
  pin, on an output's, SENSE's or SUPPLY's, and on an ADC pin (GP26 to GP29,
  GP40 to GP47) while the tap is enabled, and an OUTPUTS write on it, or one
  whose slot the silicon cannot bind beside the running tap (no PIO state
  machine, instruction memory or DMA channel left), is refused with
  BAD_VALUE, keeps the slots in force and saves nothing. The page holds the last 64 beeps: start in ms since the capture,
  length in 0.1 ms, pitch in 0.1 Hz, bursts, carrier in 100 Hz steps and
  whether a pitch change bounds it, read by number through EVT_SEL without
  consuming one. The set-up, registers 0 to 6, is kept in the coprocessor's
  flash (store record version 6; records of version 3 to 5 still read), and
  the tap starts at boot, and a saved enabled pin the board reserves starts
  refused (PIN_REFUSED), the set-up kept. GLITCHES (register 23) counts lows
  under 500 ns, which the capture's 8 µs hold-off removes first, so it reads
  0 on the tap. The read at 20 Hz is registers 8 to 23, one request
  and four data frames, about 1.7 % of the bus. No capability bit. A 4.7
  coprocessor answers the page with BAD_PAGE; a 4.7 panel never writes it.
- **The coprocessor captures the phase tap's edges.** A PIO state machine
  (`firmware/iomcu/src/tone_cap.pio`, 22 instructions) counts a 31-bit
  down counter every 4 clocks (26.7 ns at 150 MHz) and pushes a word for each
  edge: the counter and the level. A fall is pushed only after the line has
  stayed low for the hold-off, 8 µs (300 counts), and carries the time it
  fell; a low that ends sooner is never pushed. A DMA channel writes the words
  endlessly into a ring of 4096 words (16 kB, 42.7 ms at 96,000 edges/s), and
  core 1 reads it on its 1 ms tick and feeds the detector
  (`shared/sense/edge_ring.c`, `tone_svc.c`), extending the 31-bit count to 64
  bits against the microsecond timer, counting a lap of the ring, also one
  before the first read (the ring is cleared at the start), or a FIFO
  overflow as an overrun that ends the beep under way; the words read in the
  pass that sees the overflow and in the next are discarded, since they hold
  edges from both sides of the dropped word. Core 0 waits up to 5 ms for core 1 to finish its pass before it stops or
  moves the capture; a pass still running then refuses the change and
  leaves the capture as it was. A refused change that has to restart the old
  capture keeps the ring and the time base of EVT_START_MS and shows
  OVERRUN, since a beep under way was cut. A core 1 that does not start leaves a
  saved tap refused, its capture let go. The pin is an input
  with its pull-down on while the tap is disabled. The host suite assembles
  the PIO program from its source, runs it in a cycle-counting model and
  holds it to `tone_holdoff_edge()`: every decrement of the counter 4 cycles
  after the one before on every path, a low of 1200 cycles always kept and one
  of 1196 never. The firmware build holds pioasm's words to the same list.
  Not run on hardware. Core 1's stack is 4 kB.
- **The panel sets up and reads the phase tap (TONE page, protocol 4.8).**
  SETUP INTERFACES gains seven rows after the bus's pins: Phase tap (ON or
  OFF, default OFF), Tap pin (0 to 47, default 22), Tap lowest tone (50 to
  2000 Hz, default 400), Tap highest tone (100 to 6900 Hz, default 6500),
  Tap pitch split (0 to 50 %, default 8), Tap gap (1 to 100 ms, default 3)
  and Tap min periods (1 to 64, default 3), with German labels. The panel
  writes them to the TONE page (0x2D) in two frames, 500 ms after the last
  edit and only what differs from what the page holds, the frame that leaves
  the page a valid set-up first. While the page holds the tap on it reads
  registers 8 to 23 every 50 ms and takes the coprocessor's last 64 beeps one
  by one by number, from 1 to 65535 and round to 1; a lost reply loses no
  beep, and beeps the ring moved past are counted as missed. A coprocessor
  older than 4.8 is sent nothing, and with the tap enabled the band says
  "coprocessor has no tone page". Switching the tap off writes the first
  frame with the values the page holds, so a refused range cannot keep it
  on; a saved tap refused at boot for a busy pin is written again every
  5 s; across a change of ENABLE, of the pin or of the range the panel keeps
  its place in the numbering, so every beep after the change is read and one
  it had not read before counts as missed. While the supply's wiring waits
  for flash, the coprocessor refuses a tap start that would take the PIO
  room the supply attaches into. The band also says a
  refused set-up, a pin the coprocessor does not hold free, and a capture
  overrun, each once: an overrun stays said while the capture goes on, so an
  edit of the range does not say it again, and a restarted capture says a
  new one.
  The ESC STICK run's page shows the tap read only under the current line:
  its state, the last window's pitch, the beeps lost and the beeps not read,
  and the last four beeps with number, length in ms and
  pitch in Hz. The run still counts its beeps from the supply current. Needs
  the coprocessor's TONE page; not run against hardware.
- **Zoom in the log viewer's plot.** Two fingers spread to zoom in, pinch to
  zoom out and move together to pan; the view stays where they leave it, from
  8 samples to the whole run. A bar under the plot shows which part of the run
  is on screen. The cursor and the `<` and `>` buttons work as before, and a
  cursor stepped past the edge carries the view with it. The plot's left
  button reads BACK (ZURÜCK) instead of FIELDS (FELDER), which is what it
  does. RESCAN (NEU LESEN), and every read of the card, selects the newest
  run, so OPEN opens the run just recorded. Requested by a beta tester.
- **SENSE and SERVO_SENSE link pages (protocol 4.7).** SENSE (0x2B) sets
  up an I2C (Inter-Integrated Circuit) bus on two coprocessor pins for a TI
  INA228 in the ESC's power path and a TI INA3221 on the servo rail:
  enable, SDA, SCL and the clock, 400 kHz only; the INA228's address,
  shunt (50 to 20000 µΩ) and range (1.0 to 300.0 A, the bench's design maximum); the INA3221's address, shunt (5 mΩ
  to 1 Ω, default 0.1 Ω for 1.638 A full scale) and channels. The INA228's
  shunt and range are held to the driver's `ina228_calibrate()`: SHUNT_CAL
  4096, ADCRANGE from the range, refused past 163.84 mV or 2000 A full
  scale. Registers 7 and 11 are reserved and take only 0. SDA and SCL must
  be one I2C block's
  pair (GP16 and GP17 by default), and are refused on a reserved pin, an
  output's pin or a SUPPLY pin; any change is refused while the bank is
  armed. The set-up is kept in the coprocessor's flash. SERVO_SENSE (0x2C)
  carries each INA3221 channel's 50 ms window, with a clipped bit where a
  reading hit the top of the range, and a move capture on CH1 armed by the
  panel, which ends arrived, at a stop, late, unseen or lost.
  BENCH gains bit 5 (the INA228's voltage, current and power) and bit 6
  (the INA228's charge and energy totals). The coprocessor serves both
  pages and holds the pins. A 4.6 peer
  still links and arms.
- **The coprocessor reads the INA228 and the INA3221.** It has not run on
  hardware: both images compile, and the host suite runs core 1's step
  (`shared/sense/sense_svc.c`) and the pages against modelled parts. Core 1
  runs the sensor bus and nothing else, on a 1 ms tick: the I2C block at
  400 kHz on the SENSE page's pins with the pads' pulls off, 1 ms at most
  per transaction, a bus clear of 9 clocks and a STOP when SDA or SCL
  sticks, and an address scan for PRESENT, repeated every 1 s while a part
  is missing. Core 0 publishes FLAGS, the IDs, the readings, the 50 ms
  windows and the move capture. BENCH carries the INA228's voltage,
  current, power, peaks, charge and energy at the existing scales, with
  bits 5 and 6; a run that starts with the INA228 answering keeps it as
  the source to its end. The edge into driving clears bit 6 and the charge
  and energy registers in that pass, so no read after an arm carries the
  last run's totals. Capability bits 3 and 4 say what the SENSE set-up
  enables and change only when a SENSE write is taken; whether a part
  answers is SENSE FLAGS and BENCH bit 5. A capture's edge is the start of
  the PWM frame that first carries the new pulse, stamped from the slice's
  counter to 1 µs, and its level before the command is CH1's mean over the
  50 ms before the edge. A capture is refused on a PWM slot the silicon did
  not bind, and one given no edge within 3000 ms of its arm ends lost. An
  OUTPUTS write on a pin the sensor bus has not yet let go of is refused. Nothing trips: a
  part that stops answering is reported in FLAGS and the bench stays
  armed. The flash store's erases and programs run through
  `flash_safe_execute()`, which parks core 1 in RAM. A boot whose core 1
  does not register for that lock-out switches the store off: nothing is
  saved, set-ups run from RAM, and STATUS fault bit 6 (new) is set. A new
  SENSE set-up clears every register read under the old one. A held line
  or timeouts during the address scan mark the bus stuck and start its
  recovery. `cmake
  -DIOMCU_SENSE_BRINGUP=ON` builds a coprocessor image that enables both
  parts at the page's defaults while no set-up is stored, and while a part
  is enabled the console prints the sensors' state every 3 s; the bench
  session is in [First run](docs/FirstRun.md) §8. The coprocessor image
  grows by 20,636 bytes, to 321,464.
- **Output store record version 5.** The record keeps the sensor set-up
  beside the bindings and the supply's wiring. Version 3 and 4 records
  still load, with the parts they lack off.
- **The panel sets up and reads the current monitors.** Not run on
  hardware. SETUP INTERFACES gains INA228 address (0x40 to 0x4F, default
  0x45), INA228 shunt (50 to 20000 µΩ, default 200), INA228 max current
  (1.0 to 300.0 A, default 204.8), INA3221, INA3221 address (0x40 to
  0x43, default 0x40), INA3221 shunt (5.0 to 1000.0 mΩ, default 100.0),
  INA3221 channels (CH1 or CH1+2+3) and Sensor SDA and SCL (default GP16
  and GP17). INA228 shunt in 0.1 mΩ and I2C speed are gone: the first
  could not hold 250 µΩ, and the coprocessor takes 400 kHz only. The INA228
  address has a new key, so an address chosen before reads 0x45 again. The
  panel reads SENSE at every link-up, writes the set-up 500 ms after its
  last edit while the bank is disarmed, only where it differs, and reads
  the identity page again once a write is taken; a coprocessor older than
  4.7 is sent nothing. It reads SENSE every 50 ms while a part is enabled
  and SERVO_SENSE every 50 ms window while the INA3221 is. The band says, once
  each, a set-up refused or not sent, a part not answering, another
  identity at a part's address, a stuck bus, a clipped reading and STATUS
  fault bit 6. MOTOR & ESC's TABLE pane shows the ESC's own voltage and
  current beside the INA228's, with the difference; the totals are the
  INA228's while BENCH bit 6 is set; a run's CSV file gains
  `ina voltage (V)`, `ina current (A)` and `esc current (A)`, and each
  INA3221 window once: `window` and per channel the mean and highest current
  and the lowest bus voltage; the log
  viewer groups them under INA228 and ESC.

### Fixed

- **The log viewer's traces are unbroken on long runs.** A run longer than
  the plot's 752 columns drew each column from its own samples only, so a
  steep stretch, such as rpm on a ramp, came apart into dashes. Every
  column now reaches its neighbour. The span before a column's first value is left blank instead of drawing
  a line along the bottom of the scale.
- A reading at or past a move's window no longer counts as its arrival.
  The window is 3000 ms plus the meter's lag: 3300 ms on the PD mini, and
  3005 ms for the coprocessor's capture on INA3221 CH1. The servo test
  took a reading that came in after the window ended, but before the next
  pass, as the arrival and timed the move at 3300 ms or more. Such a move
  is now late.
- The coprocessor refuses GP23, GP24, GP25 and GP29 for an output slot and for
  the PD mini's pins. The RP2350-CAN module uses them (GP23 is the MODE pin of
  its power converter, GP24 senses VBUS, GP25 drives LED1, GP29 senses VSYS)
  and does not bring them out.
- The coprocessor refuses GP30 to GP63 on the module whatever board file the
  SDK is built for. The default image targets an RP2350B board file with 48
  GPIOs and did not refuse GP30 to GP47. One reserved set, from the pin
  catalogue, serves the OUTPUTS and SUPPLY pages.

- **The automatic servo test sees small servos move.** Movement is a
  reading more than max(0.020 A, 3 x the idle noise) from the level before
  the command, per step and in the brown-out walk, where it was 0.10 A. The
  idle noise is the standard deviation of the IDLE readings. On the PD mini
  an MG90S moves at 0.04 to 0.077 A over a 0.001 A hold: 0.13.0 saw no
  move, counted all 34 late at 3000 ms and read FAIL; a replay of that run
  times all 82 counted moves at 771 to 989 ms and reads PASS. The report's
  step table gives each step's threshold (`Thresh`). Arrival stays the
  first reading back within 0.05 A of the holding level: replays with the
  band at the threshold time the same moves.
- **A move the current cannot show is not a failure.** A counted move with
  no reading beyond the threshold during its window is classified as
  unseen. It is neither timed nor marked late and is counted in an `Unseen` column. A step with no move seen reads NOT
  MEASURABLE (NICHT MESSBAR), and a run with unseen moves and no limit
  exceeded reads NOT MEASURABLE, with how many of its counted moves showed
  no movement. A 1102HB, holding 0.015 to 0.029 A and peaking at 0.039 to
  0.044 A, read FAIL with 34 late moves; its replay reads NOT MEASURABLE,
  25 of 46 unseen, none late. A brown-out walk with no movement at 5.00 V
  reads not measurable, and makes the run NOT MEASURABLE: a run of the walk
  alone that sees nothing no longer reads PASS. The result line then names
  that voltage, and a `Brown-out start` line under the limits gives it. With no move arrived the
  `Travel time` line reads `longest --` and `not measured`, not `0 ms`.
- **A move's window adds the meter's lag.** A move is late when it has not
  arrived 3000 ms plus the meter's lag after its command: 3300 ms on the PD
  mini, whose readings show an arrival about 300 ms late. A servo arriving
  at 2900 ms is timed, not late; one that never arrives is still late.
- **Travel times on the PD mini are an upper bound.** Its readings come
  every 102 to 106 ms, show a change of current about 0.3 s after the
  command (median 0.31 s) and often repeat. The report says so on `Lag`,
  `Repeats` and `Travel times` lines, and TRAVEL TIME is reported against
  the longest travel time and not checked: `upper bound, not checked against
  the limit`. The run is told what reads the current (`servo_test_meter_t`),
  so a faster current sensor can have it checked.

## 0.13.1 - 2026-10-07

Opening PROGRAMMER no longer restarts the panel: the panel's main task, which runs
the interface, has 8192 bytes of stack instead of 3584, and PROGRAMMER's
drawing takes 3184 bytes of it at most. `tools/stack_check.py` holds every
panel task's deepest call chain to its stack in CI. The link protocol stays
4.6, so a 0.13.0 coprocessor works with this panel; the fix is in the panel
image alone.

### Fixed

- **PROGRAMMER no longer restarts the panel.** The UI runs on ESP-IDF's main
  task, whose stack is 8192 bytes (ESP-IDF's default is 3584). The deepest
  call chain on it is 3856 bytes; with PROGRAMMER's pages in one 1760-byte
  frame it reached 5120. Each PROGRAMMER page is drawn by its own function,
  so `render()`'s frame is 32 bytes and the largest page's 464. The stack
  costs 4608 bytes more internal RAM (random-access memory).

### Added

- **`tools/stack_check.py`.** Reads every panel task's deepest call chain out
  of the ELF (Executable and Linkable Format) file and fails when one
  exceeds its stack less 1024 bytes; CI runs it after both panel builds.
  Calls it cannot follow (through a pointer, into ROM (read-only memory),
  recursion) are counted and named, and make the depth a lower bound
  ([Performance](docs/Performance.md#stacks)).

## 0.13.0 - 2026-10-07

ESC STICK asks for an ESC's manual steps: a jumper, a button or a stick
move named in the profile, shown before power-up, at power-up, in the menu
or before the supply goes off, with a red MANUAL INTERVENTION REQUIRED
button that opens them. The ESC list is grouped by maker, then model. VOLTAGE and
CURRENT LIMIT are held to the selected model's stated ratings; a model with
no voltage rating runs with a warning. A page offers only the items on the
selected model. A run cut short while the ESC stores a change marks it
UNSURE. SERVO's sweep button pauses and resumes the curve where it stopped,
and SPEED's row says when it limits a sweep. The status band reads BENCH or
SIM. None of it has run on hardware, and no ESC has been programmed by it.

The link protocol is 4.6. The coprocessor preserves a paused sweep's phase
and resumes it through SWEEP register 5, RESUME. Flash both images. A 0.12.0
coprocessor (4.5) still links, arms and sweeps with this panel, but does
not support RESUME: a paused sweep restarts from the curve's beginning,
and the alert band explains this limitation.

### Added

- **RESUME on the SERVO link page (protocol 4.6).** A hold (SWEEP 4) keeps
  the phase of a sweep that was running; SWEEP 5 written alone carries it
  on from there. Refused with BAD_VALUE when no phase is kept or registers
  2 to 5 changed since the hold, NOT_ARMED on a disarmed bench. A write of
  0, a curve written over the hold, a disarm, 500 ms unwritten or a
  restart forget the phase.
- **SERVO says when SPEED limits a sweep.** SPEED's row on the right card
  reads SPEED LIMITS THE SWEEP (TEMPO BEGRENZT DEN SWEEP in German), in the
  warning colour, while SPEED is slower than the fastest change the TEST
  page's curve asks for: 2 pi f A for a sine, 4 f A for a triangle, and a
  jump for a square, which every SPEED below 100 % limits. The curves then
  move alike, as ramps at SPEED's rate. It follows the settings, before
  SWEEP is pressed and while a sweep runs. With the TEST page's defaults
  (sine, 0.5 Hz, RANGE 80 %) and TRAVEL +/-90 deg it clears at SPEED 63 %.
- **Manual steps in ESC profiles.** A profile lists in `manual` what a
  person does at the ESC besides the throttle and the power -- a jumper
  fitted before the power-up and pulled after the entry tones, a button
  pressed -- and when: `before_power`, `at_power_up`, `before_menu`,
  `during_menu`, `before_power_off`, `after_programming`. 24 profiles
  carry them: the 22
  Kontronik families, `turnigy-aquastar` and
  `greatplanes-electrifly-c-series`. The generator and the card reader take
  the same files, at most 4 steps of at most 120 bytes each.
- **MANUAL INTERVENTION REQUIRED.** A profile with manual steps shows a red
  button in the header of its item list, and a red MANUAL tag on its row in
  the list. The button opens the steps over the whole screen; they open by
  themselves the first time the profile is opened after a start. A row
  that does not run but has steps opens them too.
- **The run asks for each step.** The warning lists the steps due before
  the power-up. A run stops before a power-up for an `at_power_up` step and
  for `before_power` steps from the second power-up on, and after the entry
  for a `before_menu` step, powered with the stick at the value's power-up
  position; DONE goes on, ABORT and STOP end it, and no DONE within 60 s
  ends it with NOT CONFIRMED, red light lit. Steps before the power-up that
  do not fit the warning whole are counted there, and HOLD TO RUN counts
  only once ALL STEPS has shown them. The result lists the
  `after_programming` steps in two lines, or counts them where they need
  more; when a run ends they open by themselves over the result, and
  MANUAL INTERVENTION REQUIRED in the result's header opens them again.
- **A value's own power-up position.** `values[].entry_throttle` names
  the stick position the manual programs a value from where it is not the
  entry's. A run powers the ESC up there for that value, with the stick
  moved only while the supply reads off: the Kontronik car modes start
  from the middle, the neutral they teach. A one-stage menu uses each
  value's position at its own power-up; a two-stage menu whose changes need
  different positions is refused. The warning and the run show POWER-UP AT
  when the position is not MIN.
- **A value's own entry time.** `values[].entry_hold_ms` gives the wait
  from power-on to the menu where the manual names one for that value:
  Kontronik SUN PLUS modes 4 to 6 wait 5 s, the others 2 s, and the button
  is asked for at that time. The entry also lasts at least the longest
  `at_power_up` hold.
- **Moves after a selection.** `values[].after_select` lists the stick
  moves a value asks for after its select move: PIX mode 2 and the
  Kontronik car modes go to the brake after full throttle. A run makes each
  STORE after the one before, then switches the supply off; the simulated
  ESC stores nothing without them. A two-stage profile takes none.
- **Makers, then models.** ESC STICK lists the makers, alphabetical, each
  with how many of its models run and a MANUAL tag where one has manual
  steps. A maker opens its models, one row a model by current, voltage and
  name, with its family and its run state; a model opens its family's
  profile, named with the model, and the supply takes the model's own cell
  count. The search filters both levels and is retained when moving between them; card
  profiles join their maker, at most 512 models a maker. The count is on
  the line under the rows. The steps, the page, RUN and the warning judge
  the model tapped, at its own voltage.
- **The menu-starting step is listened through.**
  `manual[].starts_menu` marks the step whose action starts the series:
  pulling the jumper or pressing the button starts the Kontronik mode
  series at once, while the operator's hand is at the ESC. The run counts
  beeps from the moment it asks for that step; the menu heard in order, or
  DONE, takes it as done, and SILENCE and TIMEOUT run from then. Every
  other step waits for DONE. Both the generator and card reader allow one such step per profile,
  only as the final `before_menu` step and only when the menu rests at
  the power-up position. 16 Kontronik profiles mark their
  pull or press.
- **No step at an ESC that may be powered.** RUN is refused while the
  supply does not read off: a reading no older than 1000 ms with the
  supply's own state off and the current at or under 20 mA for 200 ms.
  The warning shows its before-power steps and counts HOLD TO RUN only
  while the supply reads off. The run asks the supply off at its start,
  keeps the stick at MIN, and moves it, asks for a step at an unpowered
  ESC or powers anything only once its own readings say off (else SUPPLY
  STAYS ON); a reading with the output on or the current up after that
  ends the run at once, and readings that stop end it with NO READINGS.
  The result says not to touch the ESC while the supply does not read
  off.
- **The supply stays on until the ESC has confirmed.** A
  `before_power_off` step holds the run after the store's last move, the
  ESC powered and the stick where the store left it, until DONE; the
  prompt says not to touch the ESC. Every Kontronik profile that runs
  carries one: the ESC repeats the stored mode as tones before the manual
  disconnects it. No DONE within 60 s ends the run with NOT CONFIRMED; that
  end, and any other from the selection of the value on, says on the
  result that the mode may not be stored and marks the change UNSURE; so
  does an end before the last move that stores a value. `manual[].locks` marks the step where the ESC
  locks itself instead (8 to 10 LED flashes): the KOBY, JIVE Pro, KOLIBRI,
  KONTROL-X / KOLIBRI-X and KOSMIK profiles, where the result says the ESC
  may be locked.
- **Manual steps in German.** A step carries its German in `action_de`
  (1-120 bytes of UTF-8), shown when the interface is German, with the
  English as the fallback. All 24 profiles' steps have it.
- **The ESC's ratings hold the stick run's set points.** VOLTAGE, or the
  cell count's voltage, is refused over the model's `v_max_mv` and under
  its `v_min_mv`, and CURRENT LIMIT over its `current_a`; the row, the
  page and RUN say which, with both figures. A model that states no
  `v_max_mv` runs with a warning on its row and beside RUN: at VOLTAGE set
  by hand, or at the family's lowest cell count where it states none of
  its own. Profiles carry `models[].v_min_mv` from the JSON, in the
  generator and the card reader alike.
- **A page offers only the model's items.** An item with `applies_to` is
  listed only on the models it names, and RUN refuses a change to an item
  not on the model: Jeti's Cutoff mode and Switching frequency share item
  3 on different models.

### Changed

- **SERVO's sweep button pauses and resumes.** While a sweep runs it reads
  PAUSE (in English and German) where it read HOLD. A tap holds the output
  where it has got to, as HOLD did, and the button reads PAUSED (German:
  PAUSIERT), filled in the warning colour instead of the accent. A tap on
  PAUSED carries the sweep on from the point of the curve it was paused at,
  its dwell and its count of ends included. Changing SPEED preserves the pause; resuming uses the new speed. CENTRE, RELEASE, a finger on the dial,
  STOP, a disarm, leaving the screen, a hold unrepeated for 500 ms, a HOLD
  answered only at a retry or after longer than 500 ms, the link going,
  and a changed type, frame rate, pulse, trim, travel or reverse end a
  pause, and the button reads SWEEP. A HOLD answered late or at a retry
  releases the surfaces to their centre, since where the coprocessor holds
  is then not known. The link going ends a sweep or a pause, and the
  output is drawn at rest, as the coprocessor rests the surfaces. A HOLD
  acknowledged after PAUSED was tapped still moves the horn to the output
  the coprocessor held, and the resume goes on from there. Touch events
  going missing pause a running sweep. SWEEP is offered only with a surface
  bound and the link up, greyed otherwise.
- **SERVO draws a sweep as the coprocessor runs it.** A started, resumed
  or restarted sweep is drawn only from the coprocessor's acknowledgement
  of it; until then the horn stays where the output is, and during a
  restart the old curve is drawn on. A PAUSE draws the curve on until the
  HOLD is acknowledged, for at most 500 ms. Two taps on the sweep button in
  one frame, before the first one's command has left, cancel out: nothing
  is sent.
- **At SPEED 100 % the horn is drawn at the command at once** when nothing
  measures the servo; it was drawn moving at 360 deg/s. The coprocessor
  takes the command at once at 100 %, and the drawing now does the same.
- **SERVO's CENTRE button reads ZENTRIEREN in German.** CENTRE stays
  English as a pulse name (PULS CENTRE).
- **The status band's mode reads BENCH or SIM.** It read LINK with the link
  up, the word the link chip beside it already showed. BENCH is the panel
  driving the coprocessor's outputs, SIM the panel running on its own
  models while no coprocessor answers. Both stay English in German.

### Fixed

- **Kontronik profiles run.** Every Kontronik ESC needs a jumper or a
  button to enter its programming mode, and stick programming refused all
  22 as `needs a person at the ESC`. 10 now run with their manual steps
  asked at their moment: `kontronik-3sl`, `-beat`, `-beat-car`,
  `-beat-fai`, `-jazz`, `-kontrol-x`, `-pix`, `-smile`, `-star-line` and
  `-sun-plus`; 24 of the 72 profiles run. The others name `manual step`
  where a jumper moves during the menu, or their menu's reason.
- **Kontronik profile data.** MINIJAZZ enters with a button, not a jumper;
  the 3SL and Star-Line jumper sits on the two gold contacts; the JIVE Pro
  jumper cable is pulled within 10 s; the OPTO and BEC procedure is on
  pages 3-4 of their manuals.

## 0.12.0 - 2026-10-07

SERVO runs an automatic servo test: supply steps, currents, travel time, a
brown-out walk and a CSV and TXT report. PROGRAMMER programs an ESC through
its throttle-stick menu, with a search over 72 profiles and a stack light
for beeps and faults; 14 profiles run, and all beep timings are defaults
because no ESC has been recorded. The interface and the servo report are in
English or German. The PD mini cuts a sagging input, holds a wiring change
for a fresh state read, and a STOP closes the OUTPUT IS ON question. None of
it has run on hardware. The link protocol is 4.5. A 0.11.0 coprocessor
(4.4) still links and arms with this panel, but without the sag cut-off and
the held wiring change, which run on the coprocessor: flash both images.

### Added

- **The automatic servo test.** START TEST on the SERVO screen's TEST page,
  a 2 s hold on an armed bench, steps the supply through 4.8 and 6.0 V, and
  with HV SERVO on (TEST page, off at every restart) through 7.4 and 8.4 V,
  which start only through HV SERVOS ONLY held for 2 s. Each step waits for
  the set point to read back and for SETTLE, then measures the idle current,
  the moving current, the holding current at each end and the travel time
  end to end, timed from the supply's current: from the command to the first
  reading back within 0.05 A of the destination end's holding level, after a
  reading 0.1 A above it, so ends held at different currents do not end a
  move early. A brown-out walk follows, from 5.0 V (or the voltage cap in
  force) down in 0.2 V steps to 3.0 V or the supply's lowest set point, until
  no reading of a move lies 0.1 A from the level before it. A step above the
  caps is refused before any warning opens. The run writes `BENCHnnn.CSV`,
  one row per supply reading, and with REPORT on `BENCHnnn.TXT`: the device,
  the settings in
  force, the results per step, the brown-out voltage, the reading rate and
  its time resolution, and PASS or FAIL against the LIMITS page. STOP, a
  disarm, link loss, leaving the screen, taking the servo, a supply that
  trips, goes off, stops answering or sends no reading for 1.5 s, and 1 s
  above STALL AT end a run with the output off and the report marked
  ABORTED. Afterwards, whichever screen is up, SUPPLY's set points go back
  to their values before the run, once its OFF has gone, a reading after it
  shows the output off and OUTPUT ON is held on neither SERVO nor SUPPLY;
  not if they were changed
  since. A number carried by a `BENCHnnn.TXT` alone is not reused, and the
  log viewer's DELETE removes a run's report with it. Progress and the
  result show on the left card. The engine is
  `shared/servo/servo_test.c`, host-tested against the servo and supply
  models; nothing of it has run on hardware. The supply's state carries the
  module's reading count (the SUPPLY page's SAMPLES) and the time of the
  page read that first showed it, so a page read with no new reading behind
  it is not taken for one; readings skipped between two page reads are
  counted in the report.

- **Stick programming.** PROGRAMMER has a third class, ESC STICK, that
  programs an ESC through its throttle-stick menu: pick a profile and the
  values to change, hold the red warning NO PROPELLER, MOTOR SECURED? for
  2 s, and the bench arms, holds the throttle at the entry position, switches
  the supply on and counts the menu's beeps in the supply current, moving
  the throttle on the group that names the wanted item or value. 14 of the
  72 profiles are of a kind it runs: 13 two-stage, 1 one-stage. Beeps are
  counted with a threshold and hysteresis over the idle floor, from a quiet
  line, with pulse and gap lengths judged in readings. The run acts on a group
  only when both it and the preceding group match the menu order. A missed
  beep therefore skips a group rather than selecting the preceding number. Reset
  and exit items are actions and are not offered. A run that ends as
  planned switches the supply off and moves the stick only once the supply
  itself reports the output off, with the current down. STOP, a
  disarm, a lost link, the supply going off or silent, ABORT and leaving
  the screen end a run with the throttle at minimum, the supply off and the
  bench disarmed; a STOP or a lost touch event also takes back an ARM the
  run queued and the panel had not yet sent. The beep timings are 14
  settings on a TIMING page, every one a default: no ESC has been recorded.
  With the PD mini off, the panel's modelled supply draws a simulated ESC's
  current. Never run against an ESC.
  [Stick programming](docs/StickProgramming.md).
- **The stick warning asks for no propeller.** The ESC enters its
  programming menu during a run and does not drive, but in rare cases a
  motor may start and run. The warning says so: a connected motor must be
  mounted solid and carry no propeller, and a resistor load in place of the
  motor works as well. The beeps are counted from the current either way.
- **Search in the ESC STICK list.** A SEARCH field filters the profiles as
  each key is typed, on the text keyboard docked to the right of the list.
  A profile is found when the text appears in its maker and name read as
  one text, or in its maker and a model name; case does not matter, and `*`
  stands for any run of characters (`kontr*jazz*55` finds the Kontronik
  Jazz by its model JAZZ 55 LV). The header counts what was found, OK keeps
  the search, CANCEL restores it and X clears it. The text keyboard has a
  search mode in which its `_` key types `*` and OK takes an empty text;
  the SERVO name keyboard is unchanged. The matcher is
  `esc_profile_matches()`, host-tested.
- **A stack light on the stick run.** A red-over-green signal tower beside
  the beep count. Green is on while the beep detector holds a pulse, at
  least 150 ms (`ESC_STICK_BEEP_LIGHT_MS`) so a beep shorter than a frame
  shows. Red is lit on a result that ended because something was not as
  expected (every end except DONE, a STOP pressed, ABORT and leaving the
  screen, decided in `esc_stick_reason_is_fault()`), until OK. A stop the
  bench raises itself -- touch silent or lost, the coprocessor's refusal or
  failsafe -- ends a run with BENCH STOPPED and lights red; the arming
  policy counts pressed stops (`arming_stop_pressed()`) apart from the
  rest, and `tools/check_docs.py` holds the docs' red light table to the
  code.
- **Where the stick rests, and the move that stores.** An ESC profile may
  name `scheme.listen`, the stick position while the menu sounds, and
  `scheme.store`, the move that stores a selection; the generator and the
  card reader take the same rules. The nine YGE profiles carry
  `scheme.listen` and the eight YGE mode setups `scheme.store`.
- **A German interface.** SETUP, APPLICATION, Language switches every
  screen between English and German on the next frame, with no restart.
  Labels, setting names and help, alerts, warnings, refusal notes and the
  servo test's TXT report are translated; ARM, DISARM, STOP, SWEEP, HOLD,
  the screen titles, protocol and mode names, units and the field's own
  terms stay English, as does the servo test's CSV. The strings are IDs in
  `shared/ui/include/ui_text.def` with English as the fallback, and German
  is `shared/ui/ui_text_de.c`. Text is UTF-8: `gfx` decodes it, one cell a
  code point, and the two text fonts carry Ä Ö Ü ß ä ö ü, 102 glyphs each.
  `tools/render_ui.py` renders every screenshot in German into
  `docs/img/de/` as well, the German wiki pages show those, and
  `render_ui.py --fit`, run in CI, fails on a German string that is cut,
  runs past its field, overlaps another or is painted over by a fill drawn
  after it. `tools/check_formats.py`, run in
  CI, compiles `shared/` with each English string in place of its lookup
  under `-Wformat=2 -Wformat-nonliteral -Wformat-signedness` and fails on
  any warning; `test_text` holds every German format to its English's
  conversions and every string no screenshot shows to its field, and
  `tools/check_docs.py` fails on a German page that quotes in backticks the
  English of an interface string, a format's output, a setting's label,
  help, option or category, or a servo test word the screen shows in
  German. Numbers
  keep the decimal point in every language. The new Language page describes the procedure and glossary.

### Changed

- **Alerts hold 127 bytes.** The alert band took 47 bytes of an alert and
  cut the rest, so `coprocessor has no SUPPLY page -- PD mini not driven`
  lost its last five characters; `UI_ALERT_MAX` is 128 and the control
  task's copy is the same size.
- **Four bus-fault headings fit the screen.** "this panel is
  rejoining the bus", "this panel's controller has stopped", "probes cross,
  and not all of them" and "probes go missing without a bus error" ran under
  the measured numbers in the heading face; the screen now heads them "this
  panel is rejoining", "the controller has stopped", "not every probe
  crosses" and "probes lost, no bus error". The console keeps the longer
  words.

- **The Silver Series profile is not a counted menu.**
  `greatplanes-electrifly-silver-series` is `scheme.type` `other`: its stick
  procedure toggles the brake and sounds no menu of values, so stick
  programming does not run it.

### Fixed

- **SERVO's commanded pulse reads PULSBREITE in German.** It read SOLL, the
  same word as the supply's SET line beneath it.
- **A sagging input switches a live PD mini off.** While the output is on,
  the coprocessor switches it off when the module's input reads under the
  set point plus 0.5 V (`PDMINI_HEADROOM_MV`) on 2 input reads in a row
  (`PDMINI_SAG_READS`, one read every 500 ms), holds it off until an OFF,
  and sets SUPPLY flag bit 10; the panel switches its ON off and names the
  input and the set point in the band. One low reading switches nothing,
  and a failed read neither counts nor clears. A live output's set point is
  no longer lowered to follow a falling input. The rule is chosen without a
  bench measurement and may cut a run that would have survived.
- **A PD mini wiring change waits for a fresh state read.** A change to
  ENABLE, TX, RX or BAUD in the up to 500 ms after a state read that showed
  the output off was taken at once, and closed the UART of a module that
  might have switched itself on since, leaving it no OFF path. Once a module
  has answered, the coprocessor now holds the change (SUPPLY flag bit 8)
  until a state read sent after it, at most about 1.2 s, and takes it only
  if that read shows the output off; on, or a failed read, refuses it (bit
  9), and the band says `PD mini wiring refused -- its output may be on`.
  An ON is refused while a change is held. Protocol 4.5.
- **A wiring edit on SETUP is followed before each SUPPLY write.** The
  control task followed the PD mini's wiring once per service pass, and an
  edit published by the render core during an earlier write's exchange let
  an ON taken before it reach the page with the old wiring. The edit count
  and the wiring word are followed straight before every write, with no
  exchange between; an edit that has counted and not yet stored its word
  counts as a change.
- **STOP closes the OUTPUT IS ON question.** A STOP and a complete APPLY
  tap in the same render frame (about 50 ms) applied the typed set point on
  SERVO and on SUPPLY: the stop was seen before the tap, and the question
  still stood until the supply reported its output off a sample later. Each screen counts its stops, and a question remains valid only while
  that count matches the one at opening. The tap therefore applies
  nothing, and the question closes in the same frame.
- **The servo test's set points wait for the supply's own OFF.** After a
  run, SUPPLY's set points went back once a reading after the run's OFF
  showed the panel's own request off; the PD mini follows that request a
  link exchange and a module transaction later, so a set point could reach
  an output still on. They now wait for a reading in which the supply
  reports its output off.

- **OUTPUT ON on SERVO above 6.0 V takes the HV hold.** The HV SERVOS ONLY
  warning opened only when the SET line raised the voltage across 6.0 V. A
  set point above 6.0 V made on SUPPLY, or already in force, reached the
  servo after the ordinary 2 s OUTPUT ON hold with no warning. OUTPUT ON on
  SERVO with a set point above 6.0 V now opens HV SERVOS ONLY, and the
  output comes on only after its HOLD TO APPLY is held for 2 s. A set point
  that rises above 6.0 V during the ordinary hold opens the warning as the
  hold completes, and nothing comes on. OUTPUT ON on SUPPLY is unchanged.
- **OUTPUT ON's flash on SERVO ends with the output.** An output switched
  off during the flash that marks it coming on left one of the two screen
  buffers drawing the button in the flash's red until the next change.

## 0.11.0 - 2026-10-06

SERVO sets and switches the supply itself; raising its voltage above
6.0 V opens a warning and requires a 2 s hold before applying the change. 72 ESC programming profiles
are built in and replaceable from the SD card; nothing uses them yet. An
alert clears after 30 s or on a tap. The link protocol stays 4.4, so a
0.10.1 coprocessor works with this panel; update both firmware images.

### Added

- **SERVO sets and switches the supply.** A SET line under the supply plot
  holds SUPPLY's voltage and current limit set points, each opening the
  keypad on a tap, and OUTPUT ON (two-second hold) and OFF (tap). They are
  SUPPLY's own set points and switch, with its caps and its question before
  a live output changes. The supply plot is 48 px high, from 72 px.
  A voltage raised past 6.0 V there opens the warning HV SERVOS ONLY and is
  applied after a 2 s hold: above 6.0 V only a servo specified as HV is
  within its rating, and a standard servo can be destroyed immediately.
- **ESC programming profiles.** 72 profiles describe how 451 ESC
  (electronic speed controller) models are programmed through their
  throttle-stick menus: the entry gesture, how a number is sounded, and the
  menu's items, values and defaults. They are JSON files in
  `shared/esc/profiles/`, compiled into the panel by
  `tools/gen_esc_profiles.py`; CI runs its `--check`. A file in `/ESC/` on the
  SD card, named after its id, replaces the built-in profile with that id or
  adds a new one, read once at start-up; up to 32 card profiles, 64 KiB
  each. The panel's card now reads long file names (FATFS LFN, up to 63
  characters listed); before, only 8.3 names. Every profile
  is unverified, and no beep timing is known. Nothing uses the profiles
  yet; the mode-programming function is not built.

### Fixed

- **The PD mini's rate is no longer an alert.** With "PD mini baud" at AUTO,
  the rate found filled the red alert band at the foot of every screen, over
  the SUPPLY current limit, until another alert replaced it (bench,
  2026-10-06). The SUPPLY header shows it after ONLINE instead, e.g.
  `ONLINE 38400`, for AUTO and a fixed rate alike.
- **An alert clears.** The red alert band at the foot of the screen stayed
  until another alert replaced it, covering ARM and the controls beneath. It
  now clears after 30 s, or on a tap on the band, marked `x`; that tap
  reaches no screen. "touch did not answer -- the bench will not arm" at
  start stays until restart, as nothing can tap it away.
- **A protocol mismatch is reported once.** A coprocessor on another
  protocol major raised "protocol mismatch -- will not arm" at every
  one-second identity probe, so the alert never expired and a tap cleared it
  for a second. It is now raised and logged once per mismatch; a probe that
  matches or goes unanswered allows the next mismatch to be reported again.

## 0.10.1 - 2026-10-06

The PD mini driver adds automatic baud-rate detection and reset support. The coprocessor finds the module's UART rate
itself, the requested voltage stays at least 0.5 V below the module's input, and
SUPPLY's SETTINGS restarts a module in ERR. The link protocol is 4.4; with a
4.3 coprocessor the panel sends 19200 for AUTO, and RESET PD MINI shows
"coprocessor too old to reset the PD mini". The voltage cap and the reset
have not been tested with a physical module.

### Added

- **RESET PD MINI.** SUPPLY's SETTINGS offers it while the PD mini is the
  supply: the output goes off and the module is sent SYSTEM_RESET, for a
  module in ERR, without unplugging it. SUPPLY register 17 (protocol 4.4)
  carries it. The driver sends it once the output reads off and identifies
  the module again about 1 s later.

- **PD mini baud AUTO.** With "PD mini baud" at AUTO, the default, the
  coprocessor finds the module's UART rate itself: after every WHO_AM_I
  without a valid answer it tries the next of the 7 rates, starting at
  19200, until a module has answered once, and holds that rate. The band
  says the rate found. Link protocol 4.4: SUPPLY's BAUD takes 7 for AUTO
  and register 16 (BAUD_FOUND) reports the rate in use. A 4.3 coprocessor
  is sent 19200 for AUTO, and its 16-register page is read as it is.

### Fixed

- **The PD mini is never asked for more than its input.** A set point over
  the module's input voltage put it into ERR until it was power cycled
  (bench, 2026-10-06: 5.88 V asked from a 4.88 V input). The driver now
  writes no more than the reported input less 0.5 V, and the SUPPLY
  screen's voltage cap follows the input the same way. The 0.5 V margin is
  not measured.

## 0.10.0 - 2026-10-06

This release implements the servo tester's first three steps (#223) and the PD mini driver. SERVO gets a
SETTINGS overlay with the servo type, frame rate, pulse widths, trim,
travel and reverse, a text keyboard and the supply's live power plot; the
coprocessor runs the frame rate and a square, sine or triangle sweep, and
holds a position on HOLD. The PD mini (WeAct PD Power Mini V1 Buck) is
driven by the coprocessor on a PIO UART on two pins SETUP INTERFACES
names, and the SUPPLY screen drives it through the coprocessor when it is
enabled. The link protocol is 4.3: a panel and a coprocessor of this
release use the SERVO and SUPPLY pages; with an older coprocessor the
frame rate, the sweep and the PD mini are not offered. The PD mini driver has not
been tested with a physical module.

### Added

- **SUPPLY drives the PD mini** when SETUP INTERFACES enables it, through
  the coprocessor's SUPPLY page; the panel's model otherwise.
  - The panel writes the page and reads it every 100 ms: an OFF first,
    then the wiring once a read shows the output off, then the command.
  - The header says PD MINI and the menu tile drops MODELLED. The set
    points are capped to the module's 1 to 20 V and 0.05 to 3 A, in 10 mV
    and 10 mA steps.
  - Output off, with a line in the band: readings older than 1500 ms, a
    coprocessor without the page, an ON refused or let go at the far end.
    The band also says when the pins are refused, the output would not
    switch, or the set points would not take.
  - A change to the PD mini's pins or baud on SETUP switches the output
    off, as enabling or disabling it does. An ON queued before such a change is
    dropped rather than applied after it.
- **The coprocessor drives the PD mini** on a PIO UART, on the two pins the
  SUPPLY link page (0x2A, protocol 4.3) names.
  - Wiring: refused on a pin that is reserved, bound to an output or the
    other pin, and while the output is asked on or may be on -- read on,
    an ON not yet confirmed, or an OFF owed to a module that stopped
    answering. The pins are reserved from the outputs while held.
  - Output: an ON needs a live heartbeat and its set points in the same
    frame, and the output goes off when the heartbeat stops -- applied to
    the driver before it steps, so an ON queued in that pass is not sent.
  - New wiring is attached only once it is in flash; until then the pins
    are reserved and the UART only tried. A module that has answered and
    is not read off now counts as maybe on, so its wiring is held.
  - Wiring attached -- restored at boot or newly given -- holds the module
    as maybe on until a state read shows it off, or until 10 WHO_AM_I in
    a row, about 10 s, get not a byte back; any answer starts that count
    again. Disabling the supply schedules no attach.
  - SUPPLY traffic goes at control priority on CAN, as CONTROL, LIMITS
    and FAILSAFE do, so telemetry cannot hold back the supply's OFF. An
    OFF written alone names no set points.
  - Until a command is written the driver is asked for the output off and
    no set points, so attaching or restoring the wiring leaves the
    module's own set points alone. TX and RX swapped count as rewiring.
  - An ON waits for wiring just written to reach flash (NOT_ARMED until
    then), and the wiring is restored at boot whether or not it is
    enabled. An OUTPUTS write whose slot the UART leaves no PIO for is
    refused rather than kept unbound.
  - Set points below the module's minimum values, 1000 mV and 50 mA, are
    accepted and read back at those minimum values.
  - Flash saves wait while the supply is asked on or may be on, as they do
    while the outputs drive; a wiring write checks the driver itself, not
    the flags of the pass before.
  - No output slot is bound on a pin the supply holds: the OUTPUTS write is
    refused rather than stored.
  - The wiring is kept in the coprocessor's flash with the output bindings
    and driven at boot, after the outputs' hardware, with the output off,
    so a module left on is
    switched off after a restart. The store's record is version 4; output
    bindings saved by the build before still load.
  - The PD mini driver counts failed state reads separately. Three in a
    row mark the module as absent regardless of other read responses. If
    the last failed state read was silent, a pending OFF is sent blind.
  - Reading back: the page carries what the module last said, with flags
    for an output that would not switch, set points that would not take,
    and an output that is or may be on.
- **A driver for the WeAct PD Power Mini V1 Buck** (`pdmini`).
  - Protocol: the CRC8 (polynomial 0x31, initial 0xFF) checked against all
    fifteen values the vendor's sheet prints. Reply framing with WHO_AM_I
    ending in 0x0A or a CRC. A reply has 400 ms to start, 60 ms more per
    byte, and 600 ms from the request in all. Set points clamped to the module's 1 to 20 V
    and 0.05 to 3 A.
  - Behaviour:
    - one transaction at a time, with the pins pulled down between them;
    - nothing said before WHO_AM_I is answered with a text holding
      "PD Power Mini", so another device on the pins is never written;
    - every write confirmed by the matching read, since the module answers
      a write with nothing;
    - the output confirmed 250 ms after OUTPUT_EN, with no state read in
      between;
    - a module that misses three transactions in a row is taken as gone;
    - a slot number above 4, or set points for a different slot than
      requested, fail the transaction.
  - OUTPUT_EN's argument for on is learnt from the module: 1 first, then 0,
    and kept across a module going quiet and answering again. It is
    learnt only from an output seen to come on after a write towards on,
    and relied on once two ONs with it have taken,
    never from one seen to go off, which the module's overcurrent
    protection does by itself. Once a
    read-back has shown it, only that argument is written. The output is
    written only when it reads otherwise than asked, so an OFF cannot
    switch on an output that was off.
  - Ordering: an OFF goes first.
    - An ON not yet sent when an OFF is asked for, or when the set points
      read back for it change, is dropped, and so are set points no longer
      the ones asked, or any while the output is or may be on. A read under way other
      than the state's is left.
    - An OFF that does not take is written again without pause; four
      that do not take raise the stuck flag.
    - An OFF asked for while an ON is being confirmed is written at once
      when the argument is known. Otherwise the state is read back to back
      for 1000 ms from the ON, and the output switched off the moment it
      reads on.
    - An ON waits until the active slot reads back the set points asked
      for. The set points and then the slot are read again straight before
      it, so the output never comes on at what a slot held before.
  - A module that stops answering with its output on is owed an OFF until
    a state read shows it off. The OFF is sent blind after each WHO_AM_I
    answered by not one byte, while one is asked for, with the argument a
    read-back showed to mean on. A module that answers is read, never
    written blind.
  - The slot and its set points are read again every second, so a change
    made on the module's buttons is put back.
  - The readings take turns by how late each is, so a slow module does
    not starve any of them, past 2^31 ms of uptime too.
  - Four OUTPUT_EN writes that do not take put the learnt argument in
    doubt, and both are tried again. READ_INPUT_STATE unanswered 3 times
    is not asked again until the module is identified again.
  - Set points that do not take, or replies naming no slot or another, are
    tried three times, then flagged and left alone for two seconds while
    the readings go on.
    With the output on, that switches it off, and it stays off until an
    OFF and a new ON are asked for.

- **SERVO has SETTINGS of its own.** The overlay sets the servo type --
  STANDARD PWM, NARROW 760, WIDE, HELI CYCLIC (1520 us, +/-700 us, up to
  333 Hz) and HELI TAIL 760 (+/-350 us, up to 560 Hz) -- the frame rate,
  the pulse widths, trim, travel and reverse, and the automatic test's
  curve, speed, range, length, dwell, settle, supply steps, brown-out, its
  pass/fail limits, stall threshold and the device under test's name.
  STANDARD PWM keeps at least 1 ms between pulses, so its fastest rate is
  1 / (longest pulse + 1 ms). A heli type or a frame rate above 60 Hz opens
  a warning that it can destroy a servo not made for it and applies only
  after a 2 s hold; the profile in force shows red, and every restart is
  STANDARD PWM at 50 Hz. The test, limit and name settings are kept in NVS
  (non-volatile storage). No automatic test runs: the TEST, LIMITS and DUT
  settings are kept for it.
- **SERVO plots the supply's live power.** Voltage, current and power of the
  supply that feeds the servo, read and plotted on the right card.
- **The SERVO screen's frame rate reaches the pins.** A SERVO link page
  (0x29, protocol 4.1) holds one frame rate, 40 to 560 Hz, for every PWM
  output whose first channel is a surface; 0 is each slot's own rate. It is
  refused with BAD_VALUE when a surface would leave the rate of the output
  beside it on its PWM slice, and it is not kept across a coprocessor
  restart. The panel writes it with every held position and with the rest
  an armed servo takes when its profile changes: a rising rate after all
  pulse widths have landed, any other before them, holding the pulse widths
  back until it lands. It puts the page back to 0 at link-up and before
  every binding, and does not write a binding while that goes unanswered.
  The OUTPUT page shows whether the rate is in force, refused, or not taken
  by a protocol 4.0 coprocessor. The PWM
  driver's ceiling is 560 Hz.
- **SWEEP drives the servo through a curve on the coprocessor.** The
  SERVO page's registers 1 to 4 (protocol 4.2) start a square, sine or
  triangle about the surfaces' centre, at the TEST page's speed, range and
  dwell, run each pass by `servo_sweep` where the pins are; register 5
  ends it after a number of movements and register 6 counts them. It needs
  the bench armed, stops on a disarm and after 500 ms unwritten, and a
  finished sweep is not restarted by a repeat. The right card's SWEEP
  starts it, its HOLD stops it where the horn is, and the horn follows the
  same curve.
- **An on-screen keyboard** (`ui_textkey`) for names, and string settings
  beside the numbers (`settings_text()`), kept by the same store.

- **MOTOR & ESC counts the run's charge and energy.** Both read 0 on hardware
  because nothing filled them. The panel now counts them from the current and
  voltage it shows, while the bank is armed, from the arm
  (`bench_totals_t`): the ESC's own readings over extended DShot telemetry
  while the link is up, its model's while it is down. One count runs through
  the run whatever the source does, so the totals never go back within one
  log, and they stay after the run until the next arm. The time between two
  samples is measured, and a gap longer than 1 s counts as 1 s. A total
  nothing has counted is shown as `--` and written as an empty CSV cell,
  not as a 0. The totals count what the ESC reports: an ESC without a
  current sensor, such as the one in #172 that reports 72 A at idle, gives
  meaningless ones. The BENCH page's charge and energy registers are not
  used, and the protocol is unchanged.
- **SUPPLY sets, switches and records a programmable supply.** The initial
  screen was for the PD mini, a USB-PD (USB Power Delivery) trigger controlled over
  a UART (universal asynchronous receiver-transmitter): a voltage of 3.3 to
  21 V in 20 mV steps, a current limit of 0.5 to 5 A in 50 mA steps, a plot
  of voltage, current and power, the run's extremes, CV or CC, and the run's
  mAh and Wh. Each set point is shown beside its reading, in brackets on the
  rail and dashed in the plot. A tap on a card or a set point opens a
  keypad. OUTPUT ON is a 2 s hold and OUTPUT OFF a tap. Every stop the bench
  counts, a trip, an ON whose touch events went missing and a supply that
  stops answering switch the output off; leaving the screen does not. A run
  is one switch-on, recorded to a `BENCHnnn.CSV` of its own with the columns
  time, set voltage, voltage, limit, current, power, mode, charge and
  energy; an armed bench takes the log over. At that stage, the PD mini's
  protocol was not in this repository, so the panel ran a model of a supply
  (`supply_sim_t`) and the tile was marked MODELLED. The hardware path
  described above was added later in the same release.
- **SUPPLY has SETTINGS of its own**, kept in NVS (non-volatile storage):
  caps on the set points, the set points after a restart, a current trip
  and a voltage trip with a trip time, and whether a change to a live output
  asks first, for the slider and for the keypad separately. Both questions
  default to on. The PD mini's wiring -- enable, TX and RX pins, baud rate --
  is on SETUP under INTERFACES. At the initial model-only stage, no driver
  read that wiring.
- **The plot draws a series on another's scale** (`ui_plot_series_t.follows`),
  dashed and without a legend entry, and a numeric keypad widget
  (`ui_keypad`) is available to every screen.

### Changed

- **SERVO's trim (the CENTRE row), TRAVEL and TYPE are in its SETTINGS
  overlay** (trim as TRIM); the supply's plot takes their place on the right
  card.
- **The plot leaves a gap for a reading that did not arrive** instead of
  drawing it as zero.
- **A channel's endpoints may go down to 400 us** (`OUT_FLOOR_US`,
  `LINK_CC_FLOOR_US`), from 500 us, so a 760 us tail servo's travel, 410 to
  1110 us, reaches the pin. The coprocessor and the panel must both carry
  it: a coprocessor with the 500 us floor refuses HELI TAIL 760's range with
  BAD_VALUE.
- **The menu is five tiles by two**, 150 x 204 px each, with SUPPLY third.
  The tiles' lines are 16 characters or fewer to fit.

### Fixed

- **An output the PD mini switches off by itself stays off.** Its
  overcurrent protection or its button switching the output off while ON
  is asked no longer gets it switched on again: the driver holds it off
  and says so (SUPPLY flags bit 7), and the panel switches its own output
  off with a line in the band. A new 2 s hold switches it on again.

- **The bench does not arm while the SERVO page's rate is unknown.** A
  panel that restarted while the coprocessor held a heli rate, and whose
  reset to each slot's own rate at link-up went unanswered, could arm the
  surfaces at that rate from any screen, or pass on an arm made during a
  link outage once the link came back. Each arm now retries the reset and
  is refused with `servo frame rate not known -- arm again` while it goes
  unanswered; a bank already armed is not passed on to the coprocessor
  until the reset lands, and the reset is tried every pass until then,
  before a pending release is sent.
- **The panel's model and the log's clock ran slow while the link was
  down.** Each pass stepped them by a fixed 50 ms, and while the link is
  down a probe for the coprocessor's identity can hold a pass for its whole
  1000 ms timeout, so the modelled speed, voltage and temperature, the
  plot and the CSV's time column advanced up to twenty times too
  slowly throughout an outage. They now step by the measured time since the last
  sample, capped at 1 s.

Versions 0.9.1 and older are in [CHANGELOG-0.9.md](CHANGELOG-0.9.md).
