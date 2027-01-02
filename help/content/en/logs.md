---
screen: LOGS
title: Logs
order: 50
---

# Logs

First time here? [Look at saved measurements](https://github.com/subtilitas/rcbench/wiki/FirstLogs) shows every step with pictures.

LOGS lists CSV (comma-separated values) recordings and reports on the panel's SD (Secure Digital) card. It previews the CSV import, plots up to 4 columns, and opens reports in the [Files text viewer](files.md#the-text-viewer). Open it from the LOGS tile on the [menu](overview.md).

The four tabs at the top left select a folder: ROOT for the card root, USER for the User log folder (`USER/LOGS` by default), BENCH for the Auto log folder (`BENCH/LOGS` by default), and PLANES for the planes of the PLANE screen and their batches. WI-FI at the bottom left opens [Wi-Fi](wifi.md). FILES in the strip above the tabs opens [Files](files.md) to copy, move, rename or delete card files.

The home tag works like BACK, returning one level at a time: the plot to where it came from (the file list after OPEN, the import view after PLOT, the result card after its GRAPH), import view to file list, file list to menu. Over MORE's list it closes the list. In the DELETE question, it acts as CANCEL.

## No card

![LOGS with no card in the slot](view:logs-nocard)

Without a mounted card, the box shows `NO RECORDINGS` and `No card. Insert one and tap RESCAN.` An empty or uncreated folder shows `No .csv files in BENCH/LOGS.` or `No .csv files in USER/LOGS.` At the root, it shows `No .csv files in the top-level folder.`

The line below describes the selected tab: `Runs are saved as SERVOnnn, MOTORnnn or SUPPLnnn.CSV.`, `Tests are saved as ATESTnnn, LIMITnnn and RUDDRnnn.CSV.` or `Runs of firmware 0.21.0 and older.` When AUTO LOGS or USER LOGS is off under [SETUP > SD CARD](setup.md), BENCH or USER instead shows `AUTO LOGS OFF on SD CARD.` or `USER LOGS OFF on SD CARD.`

RESCAN reads the card again. Tabs remain usable without a card; each tab press also checks for an inserted card.

## A card that does not mount

![LOGS with a card that holds no FAT volume](view:logs-nofat)

A card containing NTFS (New Technology File System), a GPT (GUID partition table) or no filesystem shows `Card is not FAT32 or exFAT: SETUP > SD CARD > Format card.` Other mount failures show `Cannot read the card. Check it on a computer, then tap RESCAN.` See [Card formats](#card-formats) for supported formats and formatting instructions. Formatting erases the card. After reinserting it, tap RESCAN to mount it.

## The file list

![The file list](view:logs)

The header shows the selected folder, such as `BENCH/LOGS`, to the right of the tabs. At the far right it shows the volume label, such as `UNITEST`, or falls back to the card's reported name or `SD CARD`. The list shows 5 files with their sizes. Each row has a 48px (about 7.2mm) touch target.

| Tab | Folder | Holds |
|---|---|---|
| ROOT | the card's root | the runs of firmware 0.21.0 and older |
| USER | User log folder, `USER/LOGS` by default | the AUTOMATIC TEST's, the LIMIT RUN's and RUDDER AUTO's files, and SERVO NODE's manual logs |
| BENCH | Auto log folder, `BENCH/LOGS` by default | the automatic log of each ARMED and supply run and of each ARMED time of the servo node |
| PLANES | `Planes` | one folder a plane, `Planes/<plane>`. OPEN enters it and shows its batches, the latest first; OPEN on `batch_NNN.csv` shows that batch's summary, OPEN on `plane.csv` the plane, both on the PLANE screen and only while the bench is SAFE. UP leaves the folder |

LOGS opens on the tab containing the last file written by the panel. After startup, it uses BENCH until a file is written. If nothing has been written since the last visit, it retains the tab you left. Selecting a tab reads its folder from the first page.

The top strip, LOGS | FILES, switches between the tile's two screens. Each screen's home tag returns to the menu. The strip appears only on the file list, not over an open file, question or box.

GRAPH on LIMIT RUN, RUDDER AUTO, TEST, MOTOR & ESC and SUPPLY opens that card's last run since power-on here, in the graph. The card switches the bench to SAFE as it is left. The home tag on the graph returns to the card, whose result still shows. The key is grey while the bench is ARMED or the run's file is still open; a tap on it then says why.

WI-FI in the row of buttons opens [Wi-Fi](wifi.md) for browser downloads; its home tag returns here. The button is hidden over the DELETE question or an open file. It can open Wi-Fi while ARMED, but Wi-Fi's own controls enforce their restrictions.

| Button | What it does |
|---|---|
| RESCAN | reads the page on screen again and selects its newest run |
| PREV, NEXT | the page before and after; shown with more than 48 files on the card |
| DELETE | asks, then removes the selected file; grey with nothing selected, while ARMED and while a run is being logged |
| OPEN | opens a run file the bench wrote in the plot, any other CSV file in the import view, a report in the text viewer; grey with nothing selected |

The footer under the list names the screen, LOGS. OPTIONS at its right opens the SD CARD list of [SETUP](setup.md#sd-card): the log switches and the two log folders. Its home tag returns here.

![The fourth page of a full card](view:logs-pages)

- A page holds 48 entries; a card holds up to 999 runs. Pages run newest run first, a report by its own number and after its run's CSV, then the files the bench did not write, and the rows of a page run the same way, the newest run at the top. With more than 48 files the tab names the page's part of the card, `FILES 145 TO 192 OF 1000`; on a single page it counts the whole list, `FILES 1 TO 7 OF 7`, and an empty folder reads `FILES`.
- Pages are cut from the top, 48 at a time. With fewer than 48 entries ahead of the page on screen, for example after a run was recorded, PREV shows the first page.
- Runs recorded while a later page is open are on page 1. PREV back from page 3 or later then passes over as many entries as were recorded; NEXT from page 1 shows them, and the tab numbers show the shift.
- The scroll bar at the right edge, 56px (about 8.4mm) wide, scrolls within the page: tap the track to jump, drag the thumb to scroll.
- Opening LOGS reads the card: the first page, its newest run selected. A run recorded while LOGS was closed is listed without RESCAN.
- On a page past the first, RESCAN reads from that page's first entry; when the card holds fewer entries, it shows the last page.
- After DELETE the page is read again and the scroll stays; nothing is selected, so DELETE and OPEN are grey until a row is chosen.
- A card put in, taken out or swapped while the panel runs is found by the next RESCAN, the next opening of LOGS, the next page or OPEN, and the next run's start, with no restart. A new card opens on its first page; an empty slot says `No card. Insert one and tap RESCAN.`.
- Newest means the highest number in the name. A file's date is only as good as the panel's clock: it starts unset at each power-on, and until NTP sets it on the home network the panel dates files 1980 ([Setup](setup.md#panel)).
- A run being written is not listed. Its number in another folder is.
- A row takes a tap. A drag of more than 8px on the rows scrolls the list and selects nothing.

## What a run writes

One file is one run, in the folder of its kind. Its name says what started it:

| Folder | Name | Run |
|---|---|---|
| `BENCH/LOGS` | `SERVOnnn.CSV` | one switch to ARMED from SERVO's LIVE, SWEEP or RUDDER; LIMIT RUN, RUDDER AUTO, the AUTOMATIC TEST and a plane's batch start none |
| `BENCH/LOGS` | `MOTORnnn.CSV` | one switch to ARMED from MOTOR & ESC's ARM or a stick run on its PROGRAM |
| `BENCH/LOGS` | `SUPPLnnn.CSV` | one switch-on of the SUPPLY output while the bench is SAFE |
| `BENCH/LOGS` | `RSRVnnn.CSV` | one ARMED time of the servo node, a row a window packet ([SERVO NODE](servo_node.md)) |
| `USER/LOGS` | `ATESTnnn.CSV` | one AUTOMATIC TEST; its report is `ATESTnnn.TXT` |
| `USER/LOGS` | `LIMITnnn.CSV` | one LIMIT RUN, a row a judged position; its report is `LIMITnnn.TXT`, alone for a run that judged no position or one of firmware 0.23.17 and older |
| `USER/LOGS` | `RUDDRnnn.CSV` | one AUTO end points run on RUDDER, a row a measure; its report is `RUDDRnnn.TXT` |
| `USER/LOGS` | `RSRVnnn.CSV` | one manual log of SERVO NODE, START LOG to STOP LOG |
| `USER/LOGS` | `NTESTnnn.CSV` | one run of SERVO NODE's TEST, a row a window; its report is `NTESTnnn.TXT` |
| root | `BENCHnnn.CSV`, `ESCnnn.CSV`, `SERVOnnn.CSV` | runs of firmware 0.21.0 and older; in the root, `SERVOnnn` is a servo test |
| root | `SERVOnnn.TXT` alone | a limit run of firmware 0.21.0 and older |

The last column of each CSV the bench writes but `RSRVnnn.CSV` and `NTESTnnn.CSV`, `info`, describes the run on the first data row: `dut=MG90S&note=greased&date=2026-11-24T10:31&fw=0.24.2-rc5`. `dut` is DUT name and `note` the Run note from the [SERVO lists](servo-settings.md), each up to 23 characters; `date` is the panel's local date and time at the start, left out while the clock is unset; `fw` is the firmware. AUTOMATIC TEST, LIMIT RUN and RUDDER AUTO add `servo`, `meter` and `angle`; MOTOR and SUPPLY files carry no `dut`. Inside a value each `&`, `=`, `;` and `"` is written `_`. Firmware 0.23.17's LOGS reads every such file but a SERVO file with three INA3221 groups, which has 26 columns.

The name follows the screen whose ARM armed the bench, also on an IOmcu older than 0.18.0, which arms the throttle outputs with every switch to ARMED.

A run's name may carry a label behind its number, such as `MOTOR042_kv1200.CSV`; RENAME LOG on [Motor and ESC](motor.md#the-log-of-a-run) writes one. The label follows one `_`, holds up to 46 bytes behind a five-letter prefix, and may hold full stops and further `_`. The run keeps its number, its kind and its place in the list, and the next run takes one above it.

Auto logs off on [SETUP > SD CARD](setup.md) writes no file to `BENCH/LOGS` and takes no number; User logs off writes none to `USER/LOGS`, and the SERVO screen names `USER LOGS OFF` in place of the file. Both are on after a start from a new panel or an update.

Choose different folders with Auto log folder and User log folder under [SETUP > SD CARD](setup.md#sd-card). A change applies to the next file, whose number follows the contents of the new folder. Files left in the previous folder reappear only when you select that folder again.

The panel makes each folder the first time it writes there, one level at a time. A file named `BENCH` or `USER` in the root stops that: the band reads `No folder BENCH/LOGS on the card: run not recorded. Check the card.`

Each folder has its own sequence. A new run uses one above the highest number found there, regardless of filename prefix, including names from firmware 0.21.0. Deleted numbers are not reused. Once a folder contains number 999, it accepts no further run, even if lower numbers are free.

The list includes reports named like runs: `ATESTnnn.TXT` with or without its `ATESTnnn.CSV`, `LIMITnnn.TXT` with or without its `LIMITnnn.CSV`, and root-level `SERVOnnn.TXT` from firmware 0.21.0 and older. A run and its report occupy separate rows, CSV first. DELETE on the run removes its report too. Other `.TXT` files appear only in FILES.

Runs are ordered by descending number across all prefixes: `MOTOR043.CSV`, then `SERVO042.CSV`, then `SUPPL041.CSV`.

Firmware 0.21.0 and older writes to the root and does not read `BENCH/LOGS` or `USER/LOGS`.

A run is committed to the card every 20 rows or 1000ms, whichever comes first. A power loss mid-run costs under 1.0s of rows while the card keeps up, up to 84 rows, 4.20s at 20Hz, when it has stalled.

The band reports card errors affecting a run:

| Message | Meaning |
|---|---|
| `No card: this run is not recorded. Insert one, then arm again.` | nothing is mounted |
| `No folder BENCH/LOGS on the card: run not recorded. Check the card.` | a level of the folder cannot be made: a file holds its name, or the card takes no new folder |
| `The card does not read: this run is not recorded. Insert it again.` | the card does not list |
| `The card takes no file: run not recorded. Check its lock slider, or delete files in FILES.` | no run file could be created |
| `The card is too slow: run not recorded. Use another card.` | every row was dropped |
| `The card was too slow: the recording has gaps. Use another card.` | some rows were dropped; the time column shows where |
| `The card takes no more data: the recording stopped here. Check the card.` | a write failed mid-run |
| `The card stopped taking data: the end of this run is missing. Check the card.` | the same, said again when the run closes |
| `The card failed at the last write: the end of the log is missing. Check the card.` | the rows since the last commit are not in the file |

The first five leave no file. The last four leave a file that stops early.

## A report

![A LIMIT RUN's report in the text viewer](view:logs-report)

OPEN on a report opens it in the [text viewer](files.md#the-text-viewer), read-only. The band then reads FILES. The home tag returns to LOGS, with the report chosen on the list again. A report over 1MiB stays on the list, and the footer reads `Over 1MB: too large to open. Download it over Wi-Fi.`

[Wi-Fi](wifi.md) downloads every report as well.

## What opens where

OPEN reads the file's header. A run file the bench wrote opens in the plot at once, with the columns of its kind. The kind comes from the header's column names first and from the file's name second, so a labelled name (`MOTOR042_kv1200.CSV`), a name in lower case and the files of firmware 0.21.0 and later are recognised too.

| Kind | Name | Columns plotted |
|---|---|---|
| LIMIT RUN | `LIMITnnn.CSV` | `pulse`, `current`, `angle` |
| RUDDER AUTO | `RUDDRnnn.CSV` | `pulse`, `current`, `measured` |
| AUTOMATIC TEST | `ATESTnnn.CSV` | `command`, `current`, `voltage`, `angle` |
| SUPPLY run | `SUPPLnnn.CSV` | `set`, `voltage`, `limit`, `current` |
| MOTOR run | `MOTORnnn.CSV`, `ESCnnn.CSV` | `throttle`, `rpm`, `current`, `voltage` |
| SERVO run | `SERVOnnn.CSV`, `BENCHnnn.CSV` | `pulse`, `angle`, `current`, `voltage` |
| SERVO NODE log | `RSRVnnn.CSV` | `s1 current`, `s2 current`, `s3 current`, `s4 current` |

An AUTOMATIC TEST, SUPPLY, MOTOR or SERVO run that lacks a column takes the first numeric column whose name ends in that name: a run with empty `current` and `voltage` cells plots INA3221 channel 1's `ch1 current` and `ch1 voltage`. Any other column the file lacks is left out. A LIMIT RUN or RUDDER AUTO file opens in [the graph](#the-graph-of-a-limit-run-or-rudder-auto) over its pulse, the other kinds in [the graph over their time](#a-run-over-its-time). Other CSV files open in the import view. A file with a run name but without recognised run columns also opens there.

## The import view

![What the import detected](view:logs-import)

The import view previews the detected format before plotting. MORE > COLUMNS on the plot opens it for a run file, with the plot's columns selected.

| Line | Shows |
|---|---|
| SEPARATOR | SEMICOLON, COMMA, TAB or PIPE |
| NUMBER FORMAT | ENGLISH (decimal point) or GERMAN (decimal comma) |
| ROWS, COLUMNS | the data rows and columns found |
| TIME AXIS | the column taken as time, or ROW INDEX. A unit after an underscore in the header is read (`time_ms`, `t_us`). A first column named as a counter (`step`, `row`, `index`, `sample`, `n`) is no time: `RUDDRnnn.CSV` plots against the row index, and the plot's header line gives its rows without a duration or a rate |
| UNEVEN ROWS | rows with another cell count than the header |
| EVIDENCE | the cells that proved German, English or neither |

The right list shows each column's first value and minimum-to-maximum range. For a file of no kind, up to 4 columns are selected automatically: numeric `pulse`, `angle`, `current` and `voltage` columns first where the file has a numeric `pulse`, followed by other numeric columns; any other file starts with its first 4 numeric columns.

Tap a numeric column to add or remove it; the title counts the selection, for example `PLOT  4/4`. If columns or values look wrong, use SEP and NUM to cycle through the format choices, starting with AUTO. BACK returns to the file list. PLOT draws the selected columns.

A final row without a line feed is treated as incomplete, as can happen after power loss or a full card. It is skipped, ROWS uses the warning colour, and the view shows `INCOMPLETE LAST ROW. SKIPPED.`.

## The plot

![The plot with four columns](view:logs-plot)

The header names the file, its rows, its duration and its sample rate. Each column has a chip with its range and the value at the cursor.

- One finger, `<` and `>` move the cursor. Held, `<` and `>` repeat: the first repeat after 0.45s, then 8 a second, 30 a second from 2.25s. The line under the plot, at its right end, shows the cursor's time and sample.
- A turn of the knob or the Dial moves the cursor: a row a Dial detent, 64 rows a turn of the knob.
- `+` halves the view around the cursor, `-` doubles it; held, they repeat. FIT shows the whole run.
- Two fingers zoom: spread to zoom in, pinch to zoom out, move both to pan. The narrowest view is 8 samples, the widest the whole run.
- CURSOR sets a second cursor and measures between the two ([two cursors](#two-cursors)).
- With SETUP, PANEL, One finger pans on, a finger that moves more than 10px drags a zoomed view sideways.
- BACK returns to the file list, or to the import view when its PLOT opened the plot.
- MORE opens a list with COLUMNS, which goes to the import view to pick other columns. On a SERVO run the list adds X AXIS: TIME and X AXIS: PULSE above it ([a SERVO run over its pulse](#a-servo-run-over-its-pulse)). On a run's graph COMPARE stands on top. A press beside the list closes it.

![MORE's list](view:logs-plot-more)

A run file the bench wrote stands over its time, as the next section shows. A file opened by the import view's PLOT is spaced evenly by row number: its labels are the file's time column, so a gap in the rows is a jump in the labels.

## Two cursors

![Cursors A and B on a MOTOR run: the values at both and B-A](view:logs-plot-cursors)

Put the cursor where the measurement starts and tap CURSOR. Cursor B appears a quarter of the plot beside it, the first cursor is A, and each chip becomes a card with its value at A, at B and the difference `B-A`. A second tap on CURSOR removes B.

- Drag a cursor by its line: a finger within 24px of it takes it. A cursor taken stays on its row until the finger has gone 6px, so a tap on a cursor only chooses it. Between two in reach the nearer one is taken.
- The cursor touched last is the one that `<`, `>`, the knob, the Dial and a tap elsewhere on the plot move. It has a solid line and the filled tag `<B>`; the other one a dashed line and an outlined tag.
- Two fingers, `-`, `+` and FIT change the view and leave both cursors on their rows. A cursor outside the view has its tag at the plot's edge, `<A` or `B>`: tap the tag to go there. A cursor dragged to the edge moves the view on.
- The line under the plot shows both times, their distance and its frequency: `A 5.300s  |  B 9.300s  |  B-A 4.000s  |  0.25Hz`. Without a time column it counts rows.
- `---` stands where a row holds no number for the series.

![The same cursors with ANALYSIS on](view:logs-plot-analysis)

ANALYSIS turns the cards to the figures from A to B, both rows included. Tap it again for the values.

| Figure | Meaning |
|---|---|
| MIN, MAX, MEAN | the smallest, the largest and the mean value |
| P-P | peak to peak: MAX less MIN |
| SLOPE | `B-A` for each second |
| mAh | a current's charge |
| Wh, MEAN W | its energy and mean power, where its own voltage is plotted too: `current` with `voltage`, `ch1 current` with `ch1 voltage`, `s1 current` with `s1 voltage` |
| `GAPS` | rows or cells are missing between the cursors: charge and energy leave the gap out |

- A negative current takes away from charge and energy.
- Without a time column and on a graph over the pulse there is no slope, charge or energy.
- The table and a comparison have no second cursor: CURSOR is grey there and names the reason.

## A run over its time

![An AUTOMATIC TEST: its steps and its phases, holds included](view:logs-atest-graph)

An AUTOMATIC TEST, a SUPPLY, a MOTOR and a SERVO run open in the graph with each row at its time. The summary adds the kind to the duration and the rate: `ATEST012.CSV   1734 ROWS   186.20s   9Hz   AUTOMATIC TEST`.

- A step in time longer than 3 median row intervals and longer than 0.5s is a gap: the lines break and the gap is hatched, with `ROWS MISSING` where it fits. The AUTOMATIC TEST writes a row for every meter reading, holds included, so a hold is no gap.
- A file whose time column steps back is placed by row number and shows no duration.
- Each step of an AUTOMATIC TEST starts a line with the step's number on a tag.
- A bar at the plot's top marks rows above their range (`>65535` rpm, tag `>`) in the warning colour and clipped meter windows (`clipped` above 0, tag `CLIPPED`) in the danger colour.
- A SERVO, MOTOR or SUPPLY run's `event` column marks what happened to the run: a line with the word on a tag. `STOP` and `ERROR` with its site (`ERROR TRIP`) end the run in the danger colour; `SAFE`, `OFF` and `END` end it dim; `CARD` in the warning colour stands on the first row after rows the card was too slow for. A file of firmware 0.23.18 or older has no events.
- Tap a chip to focus its series, again to hide it, a third time to bring it back. Two fingers zoom and pan in time: the time between the fingers stays under them. One finger and `<`, `>` work as on the plot.

![A SUPPLY run: the CC and MODEL strips, a gap with CARD and the STOP that ended it](view:logs-supply-graph)

Up to two strips of 6px stand under the lines, each with its label at its left end:

| Strip | Runs | Coloured where |
|---|---|---|
| PHASE | AUTOMATIC TEST | each `phase` in its own colour; the label names the phase at the cursor, `PHASE MOVE` |
| CC | AUTOMATIC TEST, SUPPLY | `mode` is CC |
| MODEL | SERVO, MOTOR, SUPPLY | `source` is `model`: the row came from the panel's model |

A strip shows only where a row sets it.

## A SERVO run over its pulse

![A SERVO run over its pulse: rising 2px, falling 1px and dim](view:logs-servo-pulse)

MORE > X AXIS: PULSE draws a SERVO run's `current`, `angle` and `voltage` over its `pulse`; X AXIS: TIME draws it over its time again. OPEN always opens a run over its time.

- The rows rising are drawn 2px in the series' colour, the rows falling 1px in its dim shade. A dwell, a pause and a square's flat stay with the move before them.
- Each reversal starts a new line, so the strokes do not join across the plot.
- A sweep that repeats adds its period to the summary, over the time and over the pulse: `SERVO RUN   PERIOD 10.0s`. The period is shown from 4 reversals on, when 2 in 3 of the periods agree within 10% and the ends within 2% of the pulse's span. LIVE drags, a run with fewer reversals and a sweep above about 1Hz show none.
- X AXIS needs a `pulse` column and at most 2,048 rows.

![MORE on a SERVO run](view:logs-servo-more)

## The graph of a LIMIT RUN or RUDDER AUTO

![A LIMIT RUN: current and angle over the pulse](view:logs-limit-graph)

A LIMIT RUN's and a RUDDER AUTO's file open in the graph: each row placed over its pulse, a line for each search and side. The summary names the file, its rows and its kind, `LIMIT006.CSV   116 ROWS   LIMIT RUN`. The graph shows the whole file of up to 2,048 rows; a longer one opens in the plot by row number.

| Letter | Marker | Where |
|---|---|---|
| C | center | the pulse every search starts from |
| B | bound | the pulse at which the side's last search found the stop |
| E | end point | the end point written for that side, 25us short of the bound |
| L | last position | the outermost pulse of a side where that is not its bound: a side with no bound, or an earlier search that ran further |
| F | free current | a level across the side's pulses |
| T | threshold | the current above which a position counts as bound |

- The first search is drawn solid; the search after the overset (2) and the last check (3) dashed.
- The lowest and the highest pulse stand on the plot's first and last column.
- Tap a chip: its series is drawn 2px thick and its scale's top and foot show at the plot's left edge. Tap again to hide the series, a third time to bring it back.
- One finger puts the cursor on the nearest point; `<` and `>` step to the next point drawn. Each chip shows its value at the cursor; the line under the plot reads `pulse 1040us   row 112 of 116`.
- Two fingers, `-`, `+` and FIT do not zoom the graph: it shows the whole file. CURSOR works as on the plot, over the points drawn, and the distance is in the x column's unit: `A 1040us  |  B 1480us  |  B-A 440us`. ANALYSIS takes every point drawn between the two lines, in all searches.

![Two cursors on a LIMIT RUN](view:logs-limit-cursors)

![A RUDDER AUTO's search](view:logs-ruddr-search)

RUDDER AUTO's file has two pictures on the tabs SEARCH and STEPS. SEARCH draws the current and the angle over the search's pulses, a line a side, with C, E at each side's end point and L at each side's outermost position.

![A RUDDER AUTO's steps](view:logs-ruddr-steps)

STEPS draws each measure and its goal over the step, a line a side, and the 3 verifies as points. A measure outside the tolerance is drawn in the warning colour; a tick at the plot's foot marks each measure after a write.

## Comparing up to 4 files

![Four LIMIT RUNs of one servo: dry, greased, loaded, another meter](view:logs-compare-limit)

MORE > COMPARE on a run's graph lays up to 3 more runs of the same kind from the same folder over it: a servo before and after greasing, free and loaded, or two servos. The open file is file 1, the reference.

![The COMPARE panel with a row's list open](view:logs-compare-pick)

- The panel has 4 rows: the file's number and line, its name and date, the servo's name (DUT NAME) and the run's note (RUN NOTE). Row 1 is the open file.
- Tap row 2, 3 or 4 for a list of the folder's files of this kind, newest first, and NONE. Files renamed on a computer or in FILES, such as `MYTEST.CSV`, follow the numbered ones; a renamed file of another kind is refused when it loads. NEWER FILES and OLDER FILES turn the folder's pages of 48 entries. Drag the list to scroll it.
- A file of another kind, a file with a column in other units (mA against A), an XY file of more than 2,048 rows and a file the memory does not hold are refused; the panel says why, and the other files stay.
- `UNLIKE 1:` names what a file does not share with file 1: another METER, another ANGLE SOURCE, a SET VOLTAGE more than 100mV apart. A file without an `info` cell, from firmware 0.23.17 and older, names none.
- CLOSE closes the panel.

| File | Colour | Line |
|---|---|---|
| 1 | white, black in the light theme | solid, 2px |
| 2 | blue-green | dashed |
| 3 | violet | dotted |
| 4 | brown | dash-dot |

- One quantity shows at a time on one scale for every file; QUANTITY steps through the columns. Its name and scale stand at the plot's left edge.
- Each chip is a file: its number, line and name, and its value at the cursor. The name is what tells the file from the others: servo and note, the note, the servo's id, or the file's name. A `!` marks a file whose conditions differ. Tap a chip to switch its file off, again to switch it on.
- The bar under the plot marks the range every file covers. Time runs are aligned at their first rows.
- One finger and `<`, `>` move the cursor over file 1's rows; each other file shows its value at its nearest x. Two fingers do not zoom a comparison.
- A RUDDER AUTO compares up to 3 files: its SEARCH and STEPS tabs keep the fourth chip's place.
- Opening another file ends the comparison.

## The table of figures

![TABLE of a LIMIT RUN](view:logs-compare-table-limit)

A LIMIT RUN, an AUTOMATIC TEST and a SERVO run show GRAPH and TABLE at the right end of the summary line. TABLE shows the run's figures, a column a file: the conditions the file names (NAME, NOTE, DATE, FIRMWARE, SERVO, METER, ANGLE SOURCE), then the figures of its kind. Beside a comparison the table holds its files, each in its row's column.

- Drag the table to scroll it a line at a time; `<`, `>` and a turn of the knob or the Dial scroll 14 lines. The line under the table reads `LINES 1-14 OF 21`. `-`, `+`, FIT, CURSOR and ANALYSIS are grey.
- With more than one file, columns 2 to 4 show the value and its difference to file 1: a current or a gain in %, `0.182A  -31%`; any other figure in its unit, `212ms  -48ms`. A figure a file cannot give reads `--`.
- The table says nothing about better or worse. A different METER or ANGLE SOURCE than file 1's is drawn in the warning colour.
- LIMIT and SERVO figures use the pulses every file covers, named under the table: `MATCHED RANGE 960-2060us`.

| Kind | Figures |
|---|---|
| LIMIT RUN | free current a side, mean and peak current, current noise, bound pulse and end point a side, gain overall and a side, center offset, largest and RMS deviation from the line in degrees and in % of its span, mean voltage |
| SERVO run | sweep period, mean and peak current rising and falling, current noise, reversal peak, gain, center offset, deviations, mean and largest hysteresis, mean voltage |
| AUTOMATIC TEST | a step at a time: idle current and noise, move current and peak, hold current, mean and longest travel time, travel time from the angle, speed in s/60°, moves without a time |

![TABLE of an AUTOMATIC TEST](view:logs-compare-table-atest)

An AUTOMATIC TEST's table has a heading a step, `STEP TEST 4.80V`, with each file's step number. Steps of two files are matched by their test and their set voltage, not by their number.

The spread of these figures over three runs of one untouched servo is not known. Until it is, a difference in the table is a difference of two runs.

## Deleting a file

![The DELETE question](view:logs-delete)

DELETE asks for confirmation and shows the filename and size. To remove the file, press and release DELETE within that dialog. CANCEL or leaving the screen keeps the file. A run still open for logging cannot be deleted. While the bench is ARMED or a run is being logged, DELETE is grey; a tap on it shows `The bench is ARMED, the card is read-only: DISARM first.` or `A run is being logged, the card is read-only: wait for its end.`

## Card formats

The panel reads cards formatted FAT12, FAT16, FAT32 or exFAT (extended File Allocation Table): the whole card, or the first of the 4 partitions of an MBR (master boot record) that holds one of them. SDHC cards (4GB to 32GB) come as FAT32, SDXC cards (64GB to 2TB) as exFAT; both mount as they come.

- Not supported: GPT (GUID Partition Table; GUID: globally unique identifier) partitioning, volumes over 2TiB, NTFS, ext4, HFS+ and APFS. Such a card does not mount. [SETUP > SD CARD > Format card](setup-backup.md#format-card) gives it a format the panel reads.
- To format a card on a computer, use the SD Association's SD Memory Card Formatter, or choose FAT32 or exFAT on an MBR (on macOS: Scheme `Master Boot Record`).
- A file of 4GiB and more on an exFAT card is listed with its size, for example `8.00GB`. OPEN reads files up to 2GiB less 1 byte; a larger one stays on the list and OPEN says `BENCH001.CSV is 2GB or more: open it on a computer.` The panel writes kB, MB and GB for multiples of 1,024: `2GB` is 2GiB. [Wi-Fi](wifi.md) downloads it.

## Related pages

- [Wi-Fi](wifi.md): download the card's files in a browser.
- [Motor and ESC](motor.md), [Supply](supply.md) and [Servo](servo.md): the runs these files hold.
