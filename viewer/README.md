# rcbench log viewer

This static page plots a run file of the bench on a computer, or compares
up to 4 run files of one kind, and shows a [plane's batch](#a-planes-batch)
left against right. It is served at `/rcbench/logs/` on the
repository's GitHub Pages site, beside the configurator at `/rcbench/` and
the web flasher at `/rcbench/flash/`. The user picks `.CSV` files or drops
them on the page; the browser reads them and the page uploads nothing. The
panel's own graph is LOGS ([Screens](../docs/Screens-bench.md#logs)).

## What it reads

The reader (`src/reader/`) is the panel's CSV reader (`shared/logfile`,
`log_csv.c`, `log_reader.c`, `log_numbers.c`, `log_fields.c`,
`log_preset.c`, `log_name.c`) written in TypeScript, on the file's bytes:

- the delimiter, sniffed from the first 2,048 bytes: `;`, `,`, tab or `|`;
- the decimal form, voted on by every cell: German `1.234,5` or English
  `1,234.5`, with `1,234` alone read as 1234;
- the unit of a column from its header (`current (A)`) or its cells
  (`12%`), a `>` bound (`>65535`) read as the number;
- the time column by name, then by a header holding `time`, `zeit`,
  `elapsed` or `timestamp`, then a first column that only rises and is no
  counter (`step`, `row`); its unit from the header (`time_ms`) or its
  span;
- a row that ends without its line feed left out; a row longer than 1,024
  bytes cut, its later cells read as empty; quoted cells with doubled
  quotes and line feeds;
- the kind of run and the columns it shows first, by the header and then
  by the name (`MOTOR042_kv1200.CSV` is a MOTOR run).

| Kind | Header holds | Name | Lanes shown first |
| --- | --- | --- | --- |
| AUTOMATIC TEST | `test`, `phase`, `command` | `ATESTnnn` | `command`, `current`, `voltage`, `angle` |
| SUPPLY run | `set`, `limit`, `mode` | `SUPPLnnn` | `set`, `voltage`, `limit`, `current` |
| MOTOR run | `rpm` and `throttle` | `MOTORnnn`, `ESCnnn` | `throttle`, `rpm`, `current`, `voltage` |
| SERVO run | `pulse`, `angle`, `source` | `SERVOnnn`, `BENCHnnn` | `pulse`, `angle`, `current`, `voltage` |
| LIMIT RUN | `search`, `side`, `pulse`, `state` | `LIMITnnn` | `current`, `angle`, over `pulse` |
| RUDDER AUTO, SEARCH | `step`, `side`, `write`, `within` | `RUDDRnnn` | `current`, `measured`, over `pulse` |
| RUDDER AUTO, STEPS | as SEARCH | as SEARCH | `measured`, `goal`, over `step` |
| any other CSV file | - | - | the first 4 columns of numbers |

On a time run a lane whose column the file leaves empty takes the INA3221
channel of the same name (`ch1 current` for `current`), as on the panel.

The tables of that list are not copied by hand. `tools/gen_log_presets.py`
reads them from the C sources and writes `src/gen/tables.ts`: the presets
and header signatures, the run names' prefixes, the time and counter
names, the units after a space, the time units, the column groups, the
reader's ceilings (32 columns, 1,024 bytes a row, 28 bytes a name, 12 a
unit), the gap rule, the kind texts, marker words and RUDDER AUTO's tab
names of `ui_text.def`, the 4 file colours of a comparison and the colours of the quantities from the
panel's themes (`ui_theme.c`). `src/gen/page_words.ts` and
`src/gen/fig_words.ts` hold the words of the page and of TABLE that LOGS
shows as well. `--check` fails when a file differs; CI
runs it in `ci.yml` and `pages.yml`.

The reader is held to the C reader figure for figure. The host test
`log_figures` (`test/host/log_figures.c`) writes the C reader's analysis
and build of every file in `test/host/fixtures/` and `test/cases/` to
`test/reader-figures.json` and fails when the file differs.
`test/reader.test.ts` reads the same files with the viewer's reader and
compares every figure exactly: delimiter, convention and votes, each
column's name, unit, samples, counts, minimum, maximum, first and last
value, the time column and unit, the preset and its columns, the row
count, duration, median interval, largest gap and rate, and every sample
array as a 32-bit FNV-1a (Fowler-Noll-Vo) hash of its float bytes. A
change to the C reader fails the host test until the JSON is written
again, and then the viewer's tests until the reader follows:

```bash
test/host/build/log_figures --write viewer/test/reader-figures.json \
    test/host/fixtures viewer/test/cases
```

## The XY graphs

A LIMIT RUN and a RUDDER AUTO file are drawn as on the panel's graph
(`shared/logfile/log_marks.c`, written again in `src/plot/marks.ts`):

| File | x | Traces | Markers |
| --- | --- | --- | --- |
| LIMIT RUN | `pulse (us)` | one a `search` and `side`; search 1 solid, searches 2 and 3 dashed | CENTER at the first row's pulse; a side that bound: BOUND at its last BOUND row's pulse (red) and END POINT at that row's `end point (us)` (green); LAST POSITION at a side's outermost pulse where it is not its BOUND; FREE and THRESHOLD of a side as levels of `current` from CENTER to that side's end |
| RUDDER AUTO, SEARCH | `pulse (us)` | the SEARCH rows, a new trace where the pulse turns back | CENTER at the first SEARCH row; END POINT at the STEP rows' `side (us)`, one a side; LAST POSITION where a trace ends short of it |
| RUDDER AUTO, STEPS | `step` | the STEP rows, one a `side (us)`; the VERIFY rows as points | a row with `within` 0 in the warning colour, a tick under a row whose `write` is above 0 |

A file of firmware 0.23.17, without the `kind` column, has its rows told
apart by `write`: `S`, `V` or a count. The tabs SEARCH and STEPS switch a
RUDDER AUTO file's picture. A SERVO run has X AXIS: TIME, or PULSE, the
panel's SERVO_PULSE view (`shared/logfile/log_sweep.c`, written again in
`src/plot/sweep.ts`). A row's direction is the sign of the step in
`pulse` from the row before it with a number; a step of 0 keeps it, and
the rows before the first move take the first move's direction. The
rising rows are drawn as the file's line, the falling rows 1px wide and
dimmed. A reversal's row joins from the last row drawn of either
direction (LOG_ROW_TURN, `log_link_step()`), so the two directions meet at
the turn and no line runs back across the plot. A sweep that repeats
shows its period in the summary, `PERIOD 2.00s`: the mean of the top-to-
top and bottom-to-bottom times that agree within 10% of their median,
from 2 periods (4 reversals) on, with every end within 2% of the pulse's
span.

## Comparing up to 4 files

ADD FILE, or a drop while a file is open, adds files; OPEN FILE starts
again. File 1 is the reference. Only files of the reference's kind join;
a file of another kind, a fifth file, a file whose `pulse` unit does not
convert to file 1's, and a file the reader refuses are named in a note
and left out; a pick the reader refuses whole shows its reason as the
error. A `pulse` in a unit of time (`us`, `ms`) is drawn in us, as the
figures read it. As on the panel (3.11.2 of the plan):

| File | Colour (light, dark) | Line |
| --- | --- | --- |
| 1, the reference | `#081018`, `#e8f8ff` (UI_C_FILE_1) | solid, 2px |
| 2 | `#187194`, `#08aec5` (UI_C_FILE_2) | dashed, 8 on 4 off, 1.5px |
| 3 | `#6214d5`, `#ac65ff` (UI_C_FILE_3) | dotted, 2 on 3 off, 1.5px |
| 4 | `#6a2800`, `#cd6120` (UI_C_FILE_4) | dash-dot, 8, 3, 2, 3, 1.5px |

- **Legend.** A chip a file: its number, a sample of its line, the servo's
  name and the run's note from the `info` cell (`MG90S greased`) or the
  file's name, then the file's name and the first lane's value at the
  cursor. A chip too narrow for a file's name keeps the prefix, the number
  and the extension of a run (`MOTOR042` and `.CSV`), and of any other name
  the end from the last number on. A tap switches the file off and on; a file that is off is dim
  and leaves the scales. × removes it; with file 1 removed, file 2 is the
  reference. A chip names the conditions unlike file 1's: another meter,
  another angle source, a first `set` more than 0.1V apart (`mV` and `kV`
  read in `V`).
- **Lanes.** A lane is a column's name and unit: another file's column of
  the same name and unit is drawn in it, and RUDDER AUTO's
  `measured (deg)` and `measured (mm)` are two lanes.
- **Keyboard.** A chip's switch and × keep the focus when the legend is
  drawn again; a removed file's focus goes to the chip in its place, and
  to OPEN FILE after the last file.
- **Scales.** Each lane has one scale over every file shown. The x range is
  the union of the files' ranges; the matched range, the part every file
  covers, is a bar under the x axis with its figures. Over the pulse of
  LIMIT RUN and SERVO files it is the figures' range (`log_fig_matched()`:
  the rows the figures use, a LIMIT RUN's BOUND rows and later searches
  left out), so the bar and TABLE name one range. A LIMIT RUN's or RUDDER
  AUTO's markers in a file with its pulse in `ms` are placed in `us`; END
  POINT is read in its own column's unit (`end point`, `side`) and compared
  with CENTER in the pulse's. FREE and THRESHOLD are read in `current`'s
  unit; a `free` or `threshold` whose unit does not convert leaves both
  out, with a note.
- **Drawing.** An XY trace draws, of the rows of one stroke in one pixel
  column, the first point, the lowest, the highest and the last: at most 4
  lines a pixel column a stroke, so 1,000,000 rows paint in the order of
  the plot's width. A line between two rows wholly left or right of the
  window builds no path. A SERVO row with an empty `pulse` cell is in no
  direction, on the panel as here. Time runs are aligned at their first rows.
- **Markers** are drawn for one file only.
- **GRAPH | TABLE.** LIMIT RUN, AUTOMATIC TEST and SERVO files have a
  TABLE: one column a file, first the conditions any file's `info` cell
  names (NAME, NOTE, DATE, FIRMWARE, SERVO, METER, ANGLE SOURCE), then the
  kind's figures. Columns 2 to 4 hold the value and its difference to file
  1: `0.056A  -4%` for a figure compared in %, `+100us` for another. A
  figure a file cannot give is `--`. The table judges nothing.

The figures are the panel's (`shared/logfile/log_fig.c` and
`log_fig_read.c`, `log_fig_kinds.c`, written again in `src/figures/`):
row values as 32-bit floats, sums as doubles, each column read in the
figure's unit (`A` from `mA` and `uA`, `V` from `mV` and `kV`, `us` from
`ms`, `ms` from `s` and `us`, `°` from `deg`; a column in another unit or
in mixed units is left out), each figure's rows, bins of 10us over the matched range, the noise
about a 5-row moving mean, the reversal peak within 0.2s, the sweep's
period as the graph shows it, a least-squares line, the steps of an
AUTOMATIC TEST matched by `test` and set voltage within 50mV in whole
millivolts. A time column that steps back gives no period and no
reversal peak. `test/figures/log_fig.json` is the host
suite's output (`test_log_fig`) for 6 fixtures; `test/figures.test.ts`
compares every figure to 5 significant digits and fails when the host
suite's own copy of the JSON differs from the viewer's. The table's code
is loaded when TABLE is first shown.

## A plane's batch

`plane.csv` and `batch_NNN.csv` ([Planes](../docs/Planes.md#the-files)) open
from a folder or as files:

| Control | Takes | Finds a run |
| --- | --- | --- |
| OPEN FOLDER, or a folder dropped | the SD card, its folder `Planes`, or one plane's folder | in `Servos/<id>/` or `USER/LOGS` of the folder |
| OPEN FILE, or files dropped | `plane.csv`, `batch_NNN.csv` and run files, picked together | by its name, when its `info` cell names the same servo |

A phone's browser takes no folder: OPEN FOLDER is not there, and a line names
the files to pick. Of a folder only the names are taken; the page reads
`plane.csv` and the batch chosen, and a run once it is opened.

- **What it shows.** The headline with its counts, a row a pair with left,
  right and difference, a card a servo with every figure, the reason of a
  run without a pass, what the angle is about, and a button for the run.
  BACK TO THE BATCH leads back from the run.
- **Rules.** `src/plane/` is `shared/plane/plane_sum.c` and the two readers
  written again. The host program `test/host/plane_web.c` writes 51 batches
  with the panel's summary and 54 files with one change each, with the reason
  and the line of the refusal, to `test/plane-sums.json`;
  `test/plane.test.ts` compares every figure.
- **Words.** `tools/gen_plane_tables.py` takes the words of SUMMARY, the
  positions and the reasons from the C sources of the tree. A batch's file
  exists once a panel with PLANE has written it, so the page shows no word
  of the panel ahead of its release.
- **Values to restore** are named with the servo's id. In the plane's last
  batch, with that servo still on the surface, the note says how the panel puts
  them back: RESTORE on SERVO > KST or SERVO > HITEC, and where the panel offers
  none the values set by hand, for a Hitec servo the run's backup file under FILES;
  an older batch says what was. The page writes nothing.
- **Two planes.** Of files picked together, two `plane.csv` or two batches of
  one number are refused. Several planes open from a folder.
- **Deleted and renamed planes.** A folder with `plane.del` and no
  `plane.csv` is what is left of a deleted plane and is left out. Two folders
  with the same `plane.ren` are one folder under two names, which a RENAME
  cut short leaves: the new name alone shows, as on the panel.
- **Size.** `plane.csv` over 4,096 bytes and `batch_NNN.csv` over 6,144 bytes are
  refused by their size, before they are read.
- **Formats.** `plane.csv` format 1, `batch_NNN.csv` formats 1 to 3. A
  newer one is named with its number and not shown. A batch of format 1
  does not say what the plane was: it needs `plane.csv` beside it.
- **Not checked.** The node's address, the supply and the learned axis in
  `plane.csv`, a model or a serial number with other than ASCII characters in
  `batch_NNN.csv`, and whether a run's name belongs to the batch's kind of run.
  The panel refuses a file for those; the page shows it.

```bash
python3 tools/gen_plane_tables.py --check
test/host/build/plane_web --write viewer/test/plane-sums.json
```

## The page

| Part | Shows |
| --- | --- |
| Open | OPEN FILE, OPEN FOLDER and ADD FILE, buttons the keyboard reaches (Enter or Space), and the drop area; files dropped anywhere on the page open too, or join the comparison while a file is open; of two opens in quick succession the later one is shown, whichever read ends first |
| Summary | file, rows, duration, rate (median interval) and the kind: `MOTOR042_kv1200.CSV   40 ROWS   4.07s   18.9Hz   MOTOR RUN`; with more files `LIMIT003.CSV   3 FILES   LIMIT RUN` |
| Notes | the files not added and why; for file 1 the rows past the cap, a cut last row, rows with another cell count, rows over 1,024 bytes, cells that are no number, both decimal forms in one file, a time column that runs backwards |
| Legend | a chip a file |
| Tabs | GRAPH and TABLE; SEARCH and STEPS on RUDDER AUTO; X AXIS TIME and PULSE on a SERVO run |
| Keys | `<` and `>` move the cursor one row (on an XY graph one drawn row); `-` and `+` show twice and half the range around the cursor; FIT shows the whole range; SAVE PNG; `CURSOR: SET B` and `CURSOR: REMOVE B`, and with two cursors MOVES with A and B; the cursor's row and x, or both cursors' |
| Graph | one lane a column, 132px high (96px below 600px width), over the run's time in s, the row number when the file has no time column, or the x column of an XY graph |
| Columns | a box a column of numbers of file 1; a lane comes and goes with its box |
| Cursor table | each lane's value at the cursor and its minimum, maximum and mean over the rows from the window's start to its end, both included, a line a lane and a file; with two cursors [their figures](#two-cursors) |
| TABLE | the figures, see above |

The graph:

- Each lane has its own scale over the whole run: its minimum and maximum
  padded 6% each way, never across zero; a constant column 1 each way,
  or the floats next to its value where 1 is below the float spacing
  (above 2^24, 16,777,216).
  This is the scale of the panel's graph (`log_graph_time.c`).
- Rows stand at their time. A step in time longer than the larger of 3
  median intervals and 0.5s, both in whole milliseconds, breaks every trace
  and is hatched with ROWS MISSING, as on the panel.
- A pixel column with many rows draws their minimum to maximum, so a
  spike of one row stays visible at any zoom.
- The cursor is a line through every lane, with a dot on each trace and the
  value in each lane's title, as `0.50A`, `1500us`, `38.5°`. The cursor
  stands on a row of file 1; each other file shows its row nearest the
  cursor's x. A file whose nearest row is further away than the step that
  breaks its line (on an XY graph, than its median step in x) shows no value.
- The zoom stops at 8 rows (7 median intervals of file 1, in time or in
  x; the median taken over the intervals above 0, so rows of equal time
  do not count) and at the whole range.
- SAVE PNG writes the graph as it stands, 1280px wide, on the page's theme:
  the summary and a line a file above it (number, line sample, name,
  file), then the lanes with 132px each, and with two cursors both on the
  graph and their line, tables and notes below it. One file: `LIMIT003.png`; more:
  `LIMIT003-compare.png`.
- The traces, gaps and statistics of a time window are computed once for
  each file's run, range, width and lanes; a cursor move redraws from them,
  at most once an animation frame.

| Input | Does |
| --- | --- |
| mouse over the graph | the cursor follows the pointer; two cursors stay |
| tap or click | the cursor, of two the one moved, to the nearest row |
| drag from a cursor | moves that cursor inside the window |
| drag elsewhere | pans the window |
| mouse wheel | zooms by 0.8 or 1.25 around the pointer |
| arrow keys on the graph | the cursor, of two the one moved, one row; with Shift 10 rows |
| `+`, `-`, `0` on the graph | half the time, twice the time, the whole run |

## Two cursors

`CURSOR: SET B` sets cursor B a quarter of the window from A, on another row
and inside the window. `CURSOR: REMOVE B` takes it away; A stays. The key and
MOVES are buttons the keyboard reaches.

- **Which one moves.** The arrow keys, `<`, `>` and a tap move one of the two:
  the pressed letter at MOVES, on the plot the solid line with the filled
  tag. The other has a dashed line and an outlined tag. A screen reader is
  told the letter and the cursors' line after a key or a button.
- **Dragging.** A finger or a pen takes a cursor within 24px of its line, the
  mouse within 10px: the nearer one, of two equally near the one moved. It
  becomes the one moved. The two may pass each other and keep their letters.
  One cursor alone follows the mouse, so the mouse takes only one of two; a
  finger and a pen take it too.
- **The line** above the plot: `A 0.500s   B 2.000s   B-A 1.500s   0.67Hz`. A
  file without a time column has its rows there and no frequency; at a
  distance of 0 there is none.

The figures are the panel's (`shared/logfile/log_meas.c`, written again in
`src/plot/span.ts`):

| Figure | From |
| --- | --- |
| A, B, B-A | the row's own number. A cell without one is `---` and has no difference, though the trace holds the value before it |
| MIN, MAX, MEAN, P-P (peak to peak) | the numbers from the first cursor's row to the last, both included, a row a weight of 1 |
| SLOPE | B-A over the time from A to B, in the unit a second |
| CHARGE | a current in A, mA or uA: trapezoids over the time, in mAh. `limit`, `free`, `threshold` and names that end in ` max` have none |
| ENERGY, MEAN POWER | the same with the voltage of the current's source, in Wh, and over the time covered, in W |

- **Gaps.** A cell without a number, and a step in time that breaks the
  trace, add nothing to CHARGE and ENERGY. The figure then says GAPS.
- **Sign.** A negative current counts negative.
- **Rows of one time** are one instant: a number in any of them is enough.
- **Which voltage.** By the names the firmware writes (`k_sources` of
  `log_meas.c`, generated into `src/gen/tables.ts`): `current` with
  `voltage`, `ch2 current` with `ch2 voltage`, `s4 current` with
  `s4 voltage`. The voltage need not be shown as a lane. Another name has a
  charge and no energy.
- **An XY graph** gives the values and MIN to P-P over the rows drawn
  between the cursors in the file's order. The frequency, SLOPE, CHARGE and
  ENERGY need the time on the x axis; a note says so.
- **A comparison** over the time gives every file its own figures between its
  own rows nearest to A and B, and no figure where it has no row there. Over
  the pulse or the step it gives A, B and B-A alone.
- **Time to calculate.** 4 columns with a charge and an energy over
  1,000,000 rows take 0.23s for each move of a cursor in Node.js 24 on the
  development machine; a browser's time is not measured. A zoom or a pan
  reads no row again.
- **Held to the panel.** `test/host/cursor_figures.c` writes the C code's
  figures of 16 files, each with its text, to `test/cursor-figures.json`;
  `test/cursor-figures.test.ts` compares every figure exactly.
- **360px width.** Each lane is a block of figures by threes, each under its
  word; the page does not scroll sideways.

## Commands

Node.js 24 is required.

```bash
cd viewer
npm ci
python3 ../tools/gen_log_presets.py --check
npm run typecheck   # tsc --noEmit
npm test            # unit tests, the reader against the C reader's figures
npm run build       # writes dist/
npm run size        # initial load at most 92kB with the static imports, dist/ at most 175kB
npx playwright install chromium
npm run e2e         # browser tests at 1280px in English, 360px in German
npm run dev         # http://localhost:5173/rcbench/logs/
```

The page has no runtime dependency. The build measures 90.8kB at the
first load, the static imports of index.html's script included, and
172.9kB in all; TABLE and the figures (19.2kB) load when TABLE is first
shown or a LIMIT RUN or SERVO file is drawn over its pulse, SAVE PNG's
code (2.1kB) on its first press, the figures of two cursors (7.7kB) once a file
is open.

## Language

English and German; the start language follows the browser, the buttons EN
and DE switch it. The page keeps the language picked with the buttons in
`localStorage` under `rcbench.lang` (`en` or `de`), the key the configurator,
the flasher and the inlay creator share
([`web/shared/README.md`](../web/shared/README.md)); it stores nothing else.
A browser that blocks the store keeps the page at work. Light and dark theme
follow the system setting.

## Limits

- A file is read whole into memory. The viewer reads up to 1,000,000 rows
  (the panel 60,000); a longer file shows its first 1,000,000 rows and says
  so. A run of 200,000 rows and 16 columns (16.7MB) reads in 2.7s in
  Node.js 24 on the development machine; a browser's time is not measured.
- A file of more than 32 columns is refused, as on the panel. The `event`
  column of a MOTOR, SERVO or SUPPL file is read as a text column and not
  drawn: the viewer has no event lines.
- The page reads while the browser waits: a large file holds the page until
  it is read.
- A time run's strips and step lines (phase, CC, model, AUTOMATIC TEST
  steps) are not drawn.
- TABLE takes a file's first 4,096 rows and an AUTOMATIC TEST's first 16
  steps, as the panel (LOG_FIG_ROWS, LOG_FIG_STEPS); an XY graph takes a
  file's first 2,048 rows (LOG_MARKS_ROWS). A note names the rows taken
  (`rows 1-4096 of 5000`). The panel notes the same limits: its TABLE
  `FIGURES FROM ROWS 1-4096 OF 5000`, and, as it draws no XY graph of a
  file of more than 2,048 rows, `NO XY GRAPH: 5000 ROWS, AT MOST 2048`.
- The markers of a comparison's files are not drawn; TABLE lists each
  file's bound pulses and end points.
