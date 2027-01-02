# Interface language

[Deutsch](Language-de.md)

The panel interface is available in English and German. Select ENGLISH
or DEUTSCH under SETUP > PANEL > Language. The panel applies the
language and theme on the next frame.
Tap SAVE to store the language in NVS (non-volatile storage).

![SETUP in German](img/de/setup.png)

## What follows the language and what does not

| Follows the language | Stays as it is |
| --- | --- |
| labels, setting names and their help, alerts in the band, warning panels, refusal notes, the splash's details | the terms listed under [Terms that stay English](#terms-that-stay-english) |
| the servo test's TXT (plain text) report, in the language selected when the run starts | the servo test's CSV (comma-separated values) file: its header and the words in its rows (`test`, `phase`, `mode`), so tools read every run alike |
| the stick programmer's notes and refusals, and an ESC profile's family and manual steps where the profile gives them in German (`family_de`, `action_de`) | the ESC (electronic speed controller) profile names, items and values as given in the manuals |
| | firmware parameter names and values, as shown in the corresponding configurators; the switches and the direction of a YGE ESC are translated |
| | the console log |

Current limitations:

- An alert keeps the language it first appears in. A new alert, a tap on
  the band or the 30s timeout (`UI_ALERT_SHOW_S`) clears it.
  The alert held for a touch controller that did not answer at start is
  raised in the language kept in NVS and stays until restart; without touch
  the language cannot change meanwhile.
- The LOGS message line, such as an open/delete error or a deletion
  confirmation, keeps its language until the next open or delete operation
  replaces or clears it.
- An open keypad or choice list keeps its title in the original language
  until you close it.

## Numbers

The screens, TXT report and CSV use a decimal point in every language:
7.4V, 0.05A. This matches the transmitter, ESC configurators and the supply's
own display. A CSV with a decimal comma would need a different field
separator. The German pages of this
documentation write the German decimal comma in their prose (7,4V); a
string quoted from the screen keeps its point (`seit 1.5s kein Messwert`).
The German pages group the thousands of a number with a dot, as the German
screens do: 10.000ms, 1.228.800 Bytes. A space or a comma does not group
digits there. `tools/check_prose.py` fails on a German page that does
(`thousands-de`); code, link targets and addresses are not read.

## Terms that stay English

These are the words an operator meets on the transmitter, in an ESC
configurator, a manual or a datasheet, and STOP, which reads the same in
every language.

- The controls STOP, SWEEP and PAUSE. The SERVO
  rows are German where the word has a German equivalent: TRIMMUNG,
  UMKEHREN, PULS MITTE; the button that moves the servo to the center reads
  ZENTRIEREN. HOLD stays
  English as the servo test's phase name. PAUSED, the sweep button of a
  paused sweep, is a state rather than the control and reads PAUSIERT;
  PAUSE, the control, stays English.
- The screen titles: MOTOR & ESC, SERVO, SUPPLY, RECEIVER, LOGS, SETUP,
  BALANCE, OUTPUTS, SENSORS, SD CARD, WI-FI, FILES, UPDATES, UPDATE,
  PANEL UPDATE, ABOUT, BACKUP, LAYOUT, SEARCH, SETUP CODE,
  IOMCU, KST, HITEC, and SERVO's LIVE, SWEEP, TEST, and
  LIMIT RUN. PLANE is MODELL, RUDDER is RUDER, RUDDER AUTO is RUDER AUTO and SERVO NODE is SERVO MODUL. The run itself
  is the Endlagenlauf in German prose. The titles of the bus fault screen are translated:
  CAN BUS FAULT is CAN-BUS-FEHLER and LINK LOST is VERBINDUNG VERLOREN. A tile, a tab of LOGS' strip and the
  band of the screen it opens carry the same word. A note that names a screen names it by its
  title: "der Seite SUPPLY".
- Protocol and mode names: DShot, PWM (pulse-width modulation), PPM
  (pulse-position modulation), OneShot, S.BUS, CAN (Controller Area
  Network), BLHeli_S, AM32, ESCape32, VESC, KISS, PD mini, AUTO, CV
  (constant voltage), CC (constant current), STANDARD PWM, HELI CYCLIC,
  ESC STICK, BUS OFF, and the status band's BENCH and SIM.
- SERVO NODE's tabs PASS, LOG, TEST and BUS, its sources PASS-THROUGH and
  BENCH, its column heads CH, PORT, DIFF and FRAMES, VIN, GLITCHES, and the
  rail's states and trip reasons as the IOmcu's registers name them (RUN,
  RAMP, FAULT, CRIT S4). The other tabs and heads are German: KANÄLE,
  VERSORGUNG, GRAFIK, QUELLE, VERPASST, ZUSTAND, SPANN.
- YGE's parameter names, among them DIRECTION, F3C AUTOROTATION, KEEP MAH
  and BEC UP TO 12V. Their values are German: EIN, AUS, NORMAL, UMGEKEHRT.
- The field's own terms: Failsafe, Brown-out, Timing, Endpoint, Live,
  Online, Touch, Display, Pin, Slot, Slice, Pad, Resync, Bad tail, tx err,
  rx err, bus err, Frame, Upload, Build.
- Units, among them rpm (the RPM tile and its unit on MOTOR & ESC) and
  rpm/V, the stick positions MIN, MID and MAX, and the key legends DEL, CLR
  and OK.
- The vendor tool's names of a KST or Chaservo servo's settings, as the
  rows of the servo programmer: DEAD BAND, MAX. DUTY, BOOST, STRETCH, SOFT
  START, NEUTRAL, PULSE LOWER, PULSE UPPER, LEFT ANGLE, RIGHT ANGLE,
  REVERSION and the rows of its LOCKED tab; and PORT, BACKUP and Pairing.
  The Hitec programmer's rows of the same kind: DEAD BAND, SOFT START,
  NEUTRAL and SMART SENSOR.

## Refusals

A text that says something is refused, failed or not possible names what
happened and then what to do: `WHAT: WAY OUT`. The way out is an action
in the imperative and names a control by the words on the screen:
`No ARM: pass-through is off. Switch PASS-THROUGH ON first.` Where one text would
serve causes with different ways out, each cause has its own text. An error
code or a register name stands at the end in brackets, or in the log. A
READY tag keeps its 20 cells; a tap on it shows the long line.

`tools/check_texts.py --check` finds the texts of both tables that say
"refused", "cannot", "not saved" and the like in more than 30 characters
and name no action, in English or in German (`tools/refusal_texts.py`). An
action is an imperative at the start of the text or of a clause after ":" or
"."; in German the whole imperative ("Lege", not "einlegen"). A text without an action stands in `tools/check_texts_refusals.txt` with its
reason: the panel acts by itself, the value has no write, or the text shown
with it has the way out.

An error says what to do first, then why. The same check counts words
(`tools/text_length.py`), in both languages: 20 at most for an alert, a line of
the bus-fault screen and every text that refuses something, 40 at most for the
box of a chip of the band and for a page's explanation. There is no list of
exceptions.

## The states in German

ARM, DISARM, ARMED and SAFE are German on the screens: EIN and AUS behind the
noun of what is switched, as in NETZTEIL EIN. English keeps the four words,
and so do the protocol, the registers, the console, the log columns and the
file names.

| English | German | Where |
|---|---|---|
| HOLD 2s: ARM | 2s HALTEN: SERVO EIN, 2s HALTEN: MOTOR EIN | the button |
| DISARM | SERVO AUS, MOTOR AUS | the button |
| ARMED SERVO, ARMED MOTOR | SERVO EIN, MOTOR EIN | the band; SIGNAL EIN for both roles at once |
| SAFE | SICHER | the band, while the link is up, every supply is read as off, no fault stands, no programming port is held and on the servo node the rail and the ports are off, the rail is below 500mV, the PD mini of a board 3 node is read as off and no STOP or fault stands (`ui_band_all_off()`) |
| SAFE | SIGNAL AUS | the band in every other state without pulses: a supply is on, or something was not read |

A board 3 servo node says in its frame that its PD mini is read as off
([Nodes](Nodes-servo.md)); with one on an older release the band stays at
SIGNAL AUS. Board 4 has no PD mini. With either board the frame also says when
STATUS or POWER is not read, and the band stays at SIGNAL AUS meanwhile. The
servo node's screen follows the same rule for its own rail and ports
(`nss_all_off()`). The Dial knows no supply and says SIGNAL AUS. The words
change no hold, no STOP and no output.

`tools/check_literals.py` finds one of the English words in a C literal that
a screen draws, `tools/check_texts.py` one in a German text or a German page,
and `tools/state_words.py`, part of the same check, holds SICHER to 3 named
entries of the tables and finds "Halte EIN", which means "stop".

## Glossary

One German word per English concept, on every screen and in the report.

The table is written from `shared/text/glossary.tsv` by
`tools/gen_glossary.py`. "Not" holds the words that are not to be used for
the concept; "…" stands for more letters. `tools/check_texts.py --check`
finds them in both text tables, in the ESC profiles and the web pages, and in the prose of the Markdown pages. A word in
capitals on a page names a label or a register and is not counted. The uses
that stand in the tree are counted per file in
`tools/check_texts_baseline.txt`: one more use than the count fails. A count
of the two text tables stands there with the reason why the word stays.
After a change that removes some, `tools/check_texts.py --update` lowers
the counts.

A device of the bench has one name. `tools/device_names.py`, run by the same
check, holds the panel, the nodes, the web pages and the Markdown pages to the
glossary's spelling of the nodes and boards: `Servo-Modul` and `PD Mini` fail.
A web text whose English names a device names it in German too.

In German the bench is feminine: die RCbench, Teile der RCbench, von der, zur,
an der RCbench. `tools/rcbench_gender.py`, run by the same check, reads every
text file of the repository except `CHANGELOG.md` and fails on a masculine or
neuter word before the name, also over a line break and with one or two
adjectives between: `den RCbench`, `vom RCbench`, `der fertige RCbench`.
Compounds such as `rcbench-Image` and the names of files are exempt. The tool
does not find a pronoun in the sentence after.

<!-- glossary -->
| English | German | Meaning or use | Not |
| --- | --- | --- | --- |
| SAFE | SICHER, SIGNAL AUS | the bench state in which no output can move or drive; German says SICHER only while every supply is read as off too, and SIGNAL AUS otherwise | disarmed, SAFE, entschärf…, Modul sicher |
| ARMED | SERVO EIN, MOTOR EIN, SIGNAL EIN | the bench state in which the outputs follow their set points; to arm is "schaltet ein" | ARMED, ARMING, scharf…, schärf…, geschärft…, ungeschärft…, armt, armen |
| ARM, DISARM | SERVO EIN, SERVO AUS; MOTOR EIN, MOTOR AUS | the two buttons, by what they switch, and the commands on the wire, which stay English; the servo node's are MODULSIGNAL EIN and MODULSIGNAL AUS | ARM, ARM-…, DISARM |
| STOP | STOP | the control and its command | STOPP |
| stop | Stopp | the event: a run or the outputs were stopped | |
| STOP latched | STOP GESETZT | STOP acted and holds until it is reset; a refusal reads `STOP ist gesetzt: Halte STOP 2s, um ihn zu lösen.` | STOP held, STOP is held, STOP active, STOP is active, STOP gehalten, STOP ist gehalten, STOPP gehalten, STOPP am Panel gehalten, STOP am Panel gehalten, STOP gesperrt, STOP am Panel gesperrt, STOP aktiv, STOP ist aktiv, STOP eingerastet, STOP ist eingerastet, eingerastete… STOP, gehaltene… STOP, Stopp eingerastet, STOP rastet, Stopp rastet, verriegelte… STOP, STOP verriegelt, gehaltene… Stopp, eingerastete… Stopp |
| reset a STOP | STOP LÖSEN | a 2s hold: `2s HALTEN ZUM LÖSEN` fills the 19 cells of the STOP button | clear… STOP, clear… the STOP, clear… a STOP, clear… the latched STOP, clear… a latched STOP, STOP löschen, STOP gelöscht, löscht den STOP, löscht einen STOP, löscht STOP, STOP aufheben, STOP aufgehoben, hebt den STOP auf, Zurücksetzen von STOP, STOP zurückgesetzt, Stopp aufheben, Stopp aufgehoben |
| emergency stop | Not-Aus | the hardware button in the heartbeat wire | E-STOP, ESTOP, kill switch, Notstopp, Not-Stopp, Notaus |
| hold, hold to … | halten, … halten | the 2s press; never a state | gedrückt halten, gedrückt gehalten |
| HOLD 2s TO … | 2s HALTEN ZUM … | the label of a hold that confirms, with one verb (`2s HALTEN ZUM SCHREIBEN`); `HOLD 2s: ` and `2s HALTEN: ` stand before what a hold switches on, arms or starts (`2s HALTEN: NETZTEIL EIN`) and before a phrase of more than one word (`2s HALTEN: OHNE SCHREIBEN VERLASSEN`) | |
| trip, current trip, voltage trip | Abschaltung, Überstrom, Überspannung | the supply or a port cut itself off: ABGESCHALTET as a state | TRIPPED |
| lost | VERLOREN | a link or a device stopped answering | LINK GONE, NODE GONE, IOMCU GONE, PANEL GONE, RX GONE, LINK WEG, MODUL WEG, IOMCU WEG, PANEL WEG, RX WEG |
| bench | Prüfstand | the panel, the IOmcu and what is wired to them | test stand, Bench, Teststand, Messplatz |
| BENCH | BENCH | a source: the bench drives this channel, not the receiver | |
| Bank | Bank | an RP2350 GPIO bank or a group of 8 channels, never the bench | |
| IOmcu | IOmcu (der) | the RP2350 board | coprocessor…, co-processor…, Koprozessor…, Coprozessor… |
| panel | Panel | the touch display with the ESP32-P4 | Bedienteil… |
| supply | Netzteil | the bench's PD mini, set by the panel | PSU, PSUs, power supply, power supplies, Speisung, Speisungen |
| power, feed | Versorgung | what feeds a servo, an ESC or a board, whatever its source | Stromversorgung, Stromversorgungen |
| rail | Schiene | the switched servo voltage of the IOmcu board or of a node | Rail, Rails, Rail-…, …-Rail |
| port | Port | one connector of a servo or an ESC | |
| PROG PORT, programming port | PROG-PORT, Programmierport | one of the 4 programming ports of the IOmcu: capitals on a screen, the word in prose | programmer port, Programmieranschluss, Programmieranschlüsse |
| node | Modul (das) | a device of the bench with a radio link: Leistungsmodul (power), Auswuchtmodul (balance), Winkelmodul (angle), Servo Modul (servo), Anzeigemodul (display) | Node, Nodes, Node-…, …-Node, …-Nodes |
| servo node | Servo Modul | the node that drives servos and ports, whichever board it has; genitive "des Servo Moduls" | remote servo…, servo module, Servomodul…, Servo-Modul…, Servo-Fernmodul…, Remote-Servo…, Servo-Node… |
| servo node(9x) | Servo Modul(9x) | the servo node with board 4, 9 servo ports and a rail of its own; no space before the bracket, the name is not inflected; rsn9 only as code: a file, a command, a build target | rsn9… |
| round node | rundes Modul | the Waveshare 1.85 board as a node | Rundmodul… |
| power node | Leistungsmodul | reads voltage and current with an INA228 | Power-Modul… |
| balance node | Auswuchtmodul | measures vibration for BALANCE | Wuchtmodul… |
| angle node | Winkelmodul | measures the angle of a control surface | |
| display node | Anzeigemodul | shows the bench's readings on the ES3C28P | |
| node scan | Modulsuche | | |
| Dial | Dial (das) | the wireless knob, as its maker names it | |
| M5Stack Dial | M5Stack Dial | the Dial's board | M5 Dial |
| JC3636K518C | JC3636K518C | Guition's knob board, K518 in short | |
| rbmod carrier | rbmod-Carrier | the board that holds the RP2350-CAN module | rbmod-Träger… |
| PD mini | PD mini | the bench's supply module, WeAct Studio PD Power Mini | |
| RP2350-CAN | RP2350-CAN | the IOmcu's Waveshare board | |
| Core2350B | Core2350B | a Waveshare board of the servo node | |
| ES3C28P | ES3C28P | the board of the display node and of a servo node | |
| INA3221 | INA3221 | the current sensor with 3 channels | |
| INA228 | INA228 | the battery current sensor | |
| AS5600 | AS5600 | the magnetic angle sensor | |
| link, NO LINK | Verbindung, KEINE VERBINDUNG | the CAN link to the IOmcu and the radio link to a node; LINK stays on the pill, and the protocol's Link-Page keeps its name | Link, Links |
| protocol page | Page | a page of the link's registers | |
| output | Ausgang | | |
| channel | Kanal | | |
| input, wiring | Eingang, Anschlüsse | the input of a supply; the connections of the PD mini | |
| pack, cell | Akku, Zelle | | |
| device under test | Prüfling | | |
| model | Modell | an aircraft, an ESC product | |
| terminator, branch | Abschluss, Stichleitung | of a bus | |
| probe | Testframe | of the CAN self-test | |
| firmware, install, download | Firmware, installieren, laden | download is the panel update's hold | |
| screen | Seite | one page of the interface | |
| screen, display | Bildschirm | the glass of a device | |
| board | Platine | a printed circuit board; Board stays in product names and in "Board 4" | |
| card | Karte | | |
| setting | Einstellung | a SETUP entry | |
| OPTIONS | OPTIONEN | a screen's own settings | |
| ADVANCED | ERWEITERT | the heading over a list's rows that few benches change | |
| defaults | Vorgaben | | |
| GRAPH, plot, table | GRAFIK, Grafik, Tabelle | tabs and columns | GRAPH |
| POWER, SOURCE | VERSORGUNG, QUELLE | SERVO NODE's tab for the ports' feed, and a channel's source; POWER in watts is LEISTUNG | POWER, SOURCE |
| separator, row, column | Trennzeichen, Zeile, Spalte | | |
| ON, OFF | EIN, AUS | | |
| NORMAL, REVERSED | NORMAL, UMGEKEHRT | of a motor | REVERSED |
| MISSED | VERPASST | pulses | MISSED |
| VOLT | SPANN. | a column head | VOLT |
| LINKED | VERBUNDEN | the servo node's view of the panel | LINKED |
| FAULT | FEHLER | a state | |
| refused | abgelehnt | | |
| SILENT | KEIN SIGNAL | the RECEIVER's verdict | |
| press, hold | DRÜCKEN, HALTEN | the Dial's screen button (`DRÜCKEN: ÖFFNEN`, `HALTEN: ZURÜCK`) | |
| save, reset, apply, close | speichern, zurücksetzen, übernehmen, schließen | | |
| cancel, abort | abbrechen | | |
| start | starten | START on a button | |
| acknowledge, confirm | bestätigen | | |
| refresh, rescan, SCAN AGAIN | aktualisieren, AKTUALISIEREN | a list | |
| set point | Sollwert | | |
| commanded pulse | SOLL-PULSBREITE | SERVO, COMMANDED: like PULS MIN, PULS MITTE and PULS MAX; the supply's SET line is SOLL | |
| current limit | Strombegrenzung | | |
| cap | Grenze | Obergrenze only for the upper end of a pair | |
| step | Stufe | of the supply | |
| threshold | Schwelle | | |
| reading | Messwert | | |
| EFF | WIRK. | the drivetrain estimate on MOTOR & ESC, LIVE | |
| peak | Spitze | max on a card | |
| zero, RESET MAX | Nullpunkt, MAX LÖSCHEN | the neutral taken | |
| simulated, modelled | simuliert | computed by the panel | |
| throttle | Gas | | |
| run | Lauf | | |
| report | Bericht | | |
| pass, fail, aborted | bestanden, nicht bestanden, abgebrochen | a verdict | |
| idle current, holding current | Ruhestrom, Haltestrom | | |
| travel, travel time | Weg, Stellzeit | | |
| stall | blockieren | | |
| movement, dwell, settle | Bewegung, Haltezeit, Einschwingzeit | | |
| PAUSED | PAUSIERT | the sweep button of a paused sweep | |
| speed, speed limit, range | Tempo, Tempogrenze, Bereich | of the servo test and of a programmed servo | |
| horn, servo horn, servo arm | Servohorn, Horn | the lever on a servo's output shaft | Ruderhornweg…, Ruderhörner… |
| control horn, rudder horn | Ruderhorn | the horn glued to a control surface, where the linkage ends | |
| surface | Ruder | an output's role | |
| deflection, trailing edge, hinge line | Ausschlag, Hinterkante, Scharnierlinie | of a surface | |
| frame rate | Pulsrate | of a servo | |
| log, log run | Aufzeichnung, Aufzeichnungslauf | a recording | |
| servo programmer | Servoprogrammierung | | |
| NOT READ | NICHT AUSGELESEN | the device has not been asked yet | NICHT GELESEN, noch nicht gelesen |
| connect, disconnect, read, write | verbinden, trennen, auslesen, schreiben | a device | |
| restore | zurückspielen | a backup to a servo | |
| enable | freigeben | the write to a servo | |
| release | freigeben | a held programming port (PORT FREIGEBEN) | |
| series, classic | Serie, klassisch | of servos | |
| record | Vermerk | of an interrupted write | |
| store, stored | speichern, gespeichert | a backup | |
| verify | prüfen | a servo against what was read | |
| locked | gesperrt | a value shown and not written | |
| binding, bind | Zuordnung, zuordnen | a pin's role | |
| beep | Piepton | | |
| item, value | Punkt, Wert | of an ESC menu | |
| entry, power-up | Einstieg, Einschalten | into an ESC menu | |
| manual step, MANUAL INTERVENTION REQUIRED, MANUAL | Handgriff, MANUELLER EINGRIFF NÖTIG, MANUELL | at the ESC; MANUAL is a tag | |
| DONE | ERLEDIGT | a manual step confirmed | |
| floor | Grund | of the current, stick programmer | |
| Wi-Fi | WLAN | | |
| network, home network, network name, hidden network | Netzwerk, Heimnetz, Netzwerkname, verstecktes Netzwerk | | |
| access point | WLAN-Hotspot | the panel's own Wi-Fi | |
| access code | Zugangscode | | |
| IP address | IP-Adresse | | |
| forget, unbind | löschen | a saved network, a bound device | |
| upload, download | hochladen, herunterladen | | |
<!-- /glossary -->

A label is a noun where a noun will do. An instruction speaks to the
operator in the du-imperative (Prüfe, Tippe, Halte); no "Sie". An uppercase label
writes ß as SS (SCHLIESSEN, GRÖSSE); mixed-case text writes ß. The capital
ẞ (U+1E9E) is not in the fonts.

## The encoding

Every string is UTF-8 (Unicode Transformation Format, 8-bit), from the C
source to the TXT report on the card. `gfx` decodes it, and one code point
is one cell:

- The six text faces hold printable ASCII (American Standard Code for
  Information Interchange, 0x20 to 0x7E), the degree sign ° (U+00B0), the
  seven German letters Ä Ö Ü ß ä ö ü (U+00C4, U+00D6, U+00DC, U+00DF,
  U+00E4, U+00F6, U+00FC) and the ohm sign Ω (U+03A9), 104 glyphs each.
  The two numeral faces hold digits and punctuation only.
- A resistance is written with Ω, in the screens' texts, the settings'
  units and the `.TXT` reports: `120Ω`, `2.2kΩ`, `100.0mΩ`, `uΩ` for the
  INA228's shunt. The faces' O reads close to a zero, so `120Ohm` would
  read as `1200hm`. `every_string_writes_the_ohm_as_its_sign` in
  `test_text` fails on an `Ohm` or `ohm` in any of them.
- The 10x20, 12x24 and 20x36 faces have cap heights of 12, 15 and 23px and
  draw every glyph inside the cell; `gen_font.py --check` fails otherwise.
  The 32x44 numeral face (cap height 40px) cuts ink at the cell edge in six
  characters: `#` 5px, `$` 16px, `(` 12px, `)` 12px, `,` 23px and `/`
  6px (pixels of coverage 128 or more outside the cell). `gen_font.py
  --check` prints these counts.
- A code point a face does not hold draws as `?`. A byte that does not start
  a well-formed sequence, a sequence cut short and an overlong form are one
  `?` each, and the decoder never reads past the terminator.
- A width is cells times the cell width: `gfx_text_width()` and
  `gfx_text_cells()` count code points, and `gfx_text_prefix()` gives the
  byte length of the first n cells, so a cut falls between characters.
- Buffer capacity is measured in bytes. Each of the German letters listed
  above takes two bytes. The alert band holds `UI_ALERT_MAX`: 128 bytes,
  including the terminator.

UTF-8 keeps the tables readable in the source and lets a PC editor display
the report correctly. Unlike a single-byte code page, it does not allow
text width to be derived from `strlen()`. The screens must measure width
with the functions above.

## The tables

Every text the interface shows or writes in the operator's language is one
entry of `shared/text/include/ui_text.def`, with its English and its German
side by side, each on a line of its own:

```c
UI_TEXT(PL_GRP_PROG_PORT, 40,
    "PROG PORT SERVOS",
    "SERVOS AM PROG-PORT")
```

| Entry | Holds |
| --- | --- |
| `UI_TEXT(ID, cells, en, de)` | a screen's string, `TR(ID)`, and the cells its field has where no screenshot shows it (0 where `--fit` measures it) |
| `UI_SETTING_LABEL(SET_..., en, de)` | a setting's label |
| `UI_SETTING_HELP(SET_..., en, de)` | a setting's help line |
| `UI_SETTING_CATEGORY(SET_CAT_..., en, de)` | a category's name |
| `UI_OPTIONS(name)`, `UI_OPTION(en, de)`, `UI_OPTIONS_END(name)` | an enum setting's options, one row each in order |
| `UI_SERVO_TEXT(SERVO_STR_..., en, de)` | the servo test's words and its TXT report |
| `UI_WEB_TEXT(P_..., en, de)` | the panel's Wi-Fi page |

`NULL` in the German column shows the English: the servo test's entries
whose English is empty, and the options that are the same word in every
language (the language names, addresses, channels, baud rates, `STABLE` and
`TESTING`, `PULL-UP` and `PRECHARGE`). A translated format converts the
same arguments in the same order as its English.

The table is kept in one file, listed in `tools/check_sizes.txt`. Each
consumer defines the macros it needs before including the table. The
table defines the remaining macros as empty and undefines all of them at
the end. Only `UI_TEXT`
entries stand under a condition, `#ifdef RCBENCH_TOUCH_INJECTOR`, and the
define comes with the include path of `shared/text`, so every file that
reads the table sees the same entries; `test/tools/test_merge_texts.py`
fails on any other entry under a condition.

| File | Reads |
| --- | --- |
| `shared/ui/include/frame/ui_text.h` | the `TX_` IDs |
| `shared/ui/frame/ui_text.c` | the English and the cells of the screens' strings, every other language's tables, and the lookup: `TR(ID)`, `ui_setting_label()`, `ui_servo_str()` and the rest |
| `shared/settings/settings_text.c`, `settings.c`, `settings_opts.h` | the settings' English: labels, help lines, options, categories |
| `shared/servo/servo_str.c` | the servo test's English, which the CSV also uses |
| `shared/webaccess/wa_page.c` | the Wi-Fi page's English and German |

The words on the nodes' own screens have a table of the same form beside
it, `shared/text/include/node_text.def`. Each of its macros has one reader,
so a node's image links the texts of its own screens; the round faces' words
are the `UI_DIAL_TEXT` entries of `ui_text.def`. An image of the ESP32-C6
has no screen and links none.

| Entry | Read by | Screens |
| --- | --- | --- |
| `UI_NODE_TEXT(NS_TX_..., en, de)` | `firmware/node/main/screen/node_text.c`, `ns_text(lang, ID)` | the display node, the 1.85 and the 1.69 node |
| `UI_NODE_SRV_TEXT(NSS_T_..., en, de)` | `firmware/node/main/servo_screen/node_srv_view.c`, `nss_text(ID, lang)` | the servo node |
| `UI_NODE_NOTE(NSR_N_..., en, de)` | `firmware/node/main/servo_screen/node_srv_rail.c` | the servo node's refused ON |

A `NULL` German shows the English there too, and `tools/texts.py` marks the
text `EN only`. `test_node_text` holds the table to the rules below, and the
suite of each screen that its texts fit. `tools/check_literals.py --check`
fails on a pair of English and German in a C source outside the two tables:
an array `[n][2]`, an array `[2]` indexed by the language, both sides of a
`?` that asks for `de`, `..._LANG_DE` or `..._LANG_EN`, two `return` after an
`if` that asks for one of them, and the members `en` and `de` of a struct the
same file declares.
The reasons the IOmcu gives for a refused or tripped rail stay English on the
node and the panel: they are the console's names (`shared/link/link_pw_names.c`).

The six text faces hold printable ASCII (0x20 to 0x7E), the degree sign °,
the 7 German letters Ä Ö Ü ä ö ü ß and the ohm sign Ω. Any other code point draws as `?`, and so does a
byte that starts no valid UTF-8 sequence.
`every_drawn_string_has_its_glyphs` in `test_text` holds every string of
the table the panel draws, in every language, to that set and to valid
UTF-8. The Wi-Fi page is drawn by the browser and is not held to it; a
`NULL` German entry shows its English there as well (`test_wa_page_de`).

### The web pages

The configurator, the flasher, the log viewer and the inlay creator keep
their own texts in their sources, one pair a text: `key: ['English',
'Deutsch']` in `i18n.ts` and `{ en, de }` beside the part or the check it
belongs to in `configurator/core/catalogue.ts`. The panel's Wi-Fi page and
its file manager take all of theirs from `ui_text.def`.

A web page goes online with every merge, the panel gets a new word with a
release. A page that names a button therefore takes the word from the table
of a release:

```ts
t(`tap ${EN.PNODE_ROW_SCAN}`, `tippe ${DE.PNODE_ROW_SCAN}`)
```

| Page | Its words come from | Release |
| --- | --- | --- |
| configurator | `configurator/core/panel_words.ts` | that of `configurator/package.json` |
| flasher | `flasher/src/panel_words.ts` | the stable release, which the page offers first |
| log viewer | `viewer/src/gen/` | none: the words name the viewer's own figures and tabs and follow `main` |
| inlay creator | - | quotes no control of the panel |

- `python3 tools/gen_panel_words.py` writes the two files, `--check` compares
  them with the tag. It lists each quoted word that `main` writes in another
  way than the release or does not have, and ends with 0.
- A Dial or a node shows English until a panel gives it a language: both
  texts name what it shows as `${FRESH.DIAL_NOT_BOUND}`.
- A word of the panel in capitals that is the same in both languages stands
  as a literal and has a row in `tools/panel_words_literal.tsv`. With an ID in
  its row the check fails when the release shows another word. A label in
  small letters written as a literal is not found.
- `python3 tools/check_web_texts.py --check` fails on a text of the four pages
  that stands in one language.

## Adding a text

```bash
python3 tools/texts.py find stop latched      # every text like the words, in both languages, and the pages that hold them
python3 tools/texts.py show RDY_TAG_STOP      # one text: cells, who uses it, the glossary's words in it
python3 tools/texts.py preview SVN_TAB_GRAPH  # the views that draw it, EN and DE, into build/texts/SVN_TAB_GRAPH/
python3 tools/texts.py check                  # the checks that apply to the texts changed against origin/main
```

`find` lists the nearest texts first: use an entry that is there instead of a
second one. It reads both text tables, the ESC profiles and the web pages; a text
outside the tables has the name `path:key`.
`preview` needs a C compiler and Pillow and renders the panel, the Dial and
the nodes; for a web page it names the command that shows it. `check`
takes another branch with `--base` and prints its commands with `--list`.
It ends with 0 when every check passed, 1 when one failed and 2 when a
program is missing. On Windows the commands run in Git Bash with `python`.

- An entry stands in the section of the screen that draws it, English first:
  `UI_TEXT(ID, cells, "English", "Deutsch")`. `cells` is the field's width
  in cells of its face where no screenshot shows the string, and 0 where a
  rendered view does. A format string with a declared width is held to it
  as formatted: `test_text_formats` fills each conversion with its widest
  argument, 8 cells for `%s` and 4 digits for `%u`, or with the arguments
  its `k_args` table lists for the entry. A string drawn by a wrap declares
  the cells of all its rows.
- `TR(ID)` draws it. A setting's label and help line are a
  `UI_SETTING_LABEL` and a `UI_SETTING_HELP` entry for its `SET_` ID; an
  option list is a `UI_OPTIONS` block, bound to its setting by
  `ENUM_OPTS(name)` in `shared/settings/settings_schema.c`.
- A number and its unit stand together, in both languages: `40s`,
  `6.00V`, `%ums`, `%.2fV`, `100%`, `180°`. A word after a number keeps its
  space: `3 servos`.
- `test_text` fails on an entry without German, on a German format that
  converts other arguments than its English, on a string wider than its
  declared cells, on a letter the fonts lack, on a byte that is not valid
  UTF-8 and on a `SERVO_STR_` ID whose English is empty where it is not
  meant to be. `servo_str.c` does not build when the count of
  `UI_SERVO_TEXT` entries differs from `SERVO_STR_COUNT`.

A branch that still holds the per-file form of the texts (English in
`shared/ui/include/ui_text.def` and in the settings schema, German in
`shared/ui/ui_text_de.c`) merges with `tools/merge_texts.py`:

```bash
git merge --no-commit origin/main
python3 tools/merge_texts.py merge "$(git merge-base HEAD origin/main)" origin/main
```

It converts both sides of the merge and carries the branch's text changes
into the table by a three-way merge; a change both sides made to the same
lines is left with conflict markers.

## The fit checks

```bash
python3 tools/render_ui.py --fit
```

builds the renderer with `GFX_TEXT_TRACE`, draws more than 1,000 views in English and
in German, and fails when a string in either language

- is wider than the box `gfx_text_in()` was given,
- is cut at the edge of the area it is drawn in, except in a view of the
  screen guide (`help-...`) at the edge of the live half that faces the
  dock, which covers the rest of the screen by design,
- runs past the filled shape it is printed on,
- overlaps another string the frame shows,
- lies under a numbered badge of the screen guide, in a guide view: the
  characters cut to their area count, less 2px at top and bottom, unless a
  fill drawn before the badge hides them, or
- is painted over by a fill drawn after it and not drawn again.
  Only the characters count: a fill over the trailing spaces of a padded
  label is not a finding. OUTPUTS with its protocol list open
  (`outputs-protocol`) is exempt, because the list covers the pins beside
  it by design.

Temporarily accepted English overflows are listed in `KNOWN_OVERFLOWS`
with the view, string and measurement. The list is empty. A listed finding
is printed as `known` and does not fail the check. An identical German
finding for the same string in the same place is also accepted. If a
listed overflow is absent from the results, the check fails until the entry is
removed. It also fails if a string has no declared width and no view draws
it: one that no view looks up, and one that views look up without drawing
it. A string counts as drawn when the longest part between its conversions
stands in the text of a view that looks it up.

```bash
python3 tools/check_formats.py
```

compiles `shared/` with every `TR()` call and every report word replaced
by its English literal, under `-Wformat=2 -Wformat-nonliteral
-Wformat-signedness`, and fails on any warning: each English format
matches the arguments its call passes. The panel's firmware in
`firmware/panel/main/` is not in `shared/` and not covered.

`test_text` covers the rest: every ID has German, every German format
converts what its English does, every string with a declared width fits it
in every language, alerts and splash details fit their buffers, translated
settings fit SETUP and the settings lists, and the report's columns and labels
line up.

`tools/check_docs.py` fails when a German wiki page quotes in backticks the
English of a string the screen shows in German: an interface string, a
format's output, with numbers or text where its conversions are, a setting's label, help,
option or category, or a servo test word, a quote wrapped over two lines
included. Prose without backticks is not checked: it also names protocol
pages, supply commands and board markings that share a word with a label.

## Adding a language

A language is one more column in every entry of the table: more than 6,000
entries with an ID and more than 100 options, some of them with an empty English.

1. Add the column to every entry of `shared/text/include/ui_text.def`, and
   the parameter to every macro that reads a column: 8 empty defaults at the
   head of the table and 24 `#define` lines in 9 files (`ui_text.h`,
   `ui_text.c`, `settings.c`, `settings_text.c`, `settings_opts.h`,
   `servo_str.c`, `wa_page.c`, `dial_text.h`, `dial_text.c`). `NULL` shows
   the English.
2. Add `UI_LANG_xx` to `ui_lang_t` in `shared/ui/include/frame/ui_text.h`, and the
   language's own name to the `language` option list, in the same position.
3. Copy the German block in `shared/ui/frame/ui_text.c` (`DE()`, its tables and
   `ui_lang_de`) for the new column, add `ui_lang_xx` to `k_langs` and its
   declaration to `ui_text.h`.
4. A letter the text faces do not hold goes into the list in `FONTS` in
   `tools/gen_font.py`, and `python3 tools/gen_font.py` regenerates them.
   Each letter takes one byte a pixel in each of the six text faces: 72,
   128, 200, 288, 448 and 720 bytes in the 6x12, 8x16, 10x20, 12x24, 16x28
   and 20x36 faces, 1,856 bytes in all.
5. Add the language to `LANGS` in `tools/render_ui.py` and to the argument
   `test/host/render_screen.c` takes, and run
   `python3 tools/render_ui.py --fit` and `python3 tools/render_ui.py`.
6. Extend `german_has_every_string` in `test/host/test_text.c` to the new
   table, add its columns to `shared/text/glossary.tsv`, and translate this
   page.

The Python tools read the table through `tools/textdb.py`, which takes the
English and the German column by position, and so does the servo controls'
check in `configurator/core/test/help.test.ts`. The Wi-Fi page chooses its language
by a flag, `wifi_access_set_german()`, an ESC profile carries its family
and manual steps in English and in German (`family`, `family_de`, `action`,
`action_de`), and the M5Stack Dial takes its language from the SCREEN
packet's language field, 0 English or 1 German (`DK_LANG_EN`,
`DK_LANG_DE` in `protocols/dialknob`); none takes a third language without
a change of its own.
