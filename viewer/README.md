# rcbench log viewer

This static page plots a run file of the bench on a computer. It is served
at `/rcbench/logs/` on the repository's GitHub Pages site, beside the
configurator at `/rcbench/` and the web flasher at `/rcbench/flash/`. The
user picks a `.CSV` file or drops it on the page; the browser reads it and
the page uploads nothing. The panel's own graph is LOGS
([Screens](../docs/Screens.md#logs)).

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
| LIMIT RUN | `search`, `side`, `pulse`, `state` | `LIMITnnn` | `pulse`, `current`, `angle`, over the row number |
| RUDDER AUTO | `step`, `side`, `write`, `within` | `RUDDRnnn` | `pulse`, `current`, `measured`, over the row number |
| any other CSV file | - | - | the first 4 columns of numbers |

On a time run a lane whose column the file leaves empty takes the INA3221
channel of the same name (`ch1 current` for `current`), as on the panel.

The tables of that list are not copied by hand. `tools/gen_log_presets.py`
reads them from the C sources and writes `src/gen/tables.ts`: the presets
and header signatures, the run names' prefixes, the time and counter
names, the units after a space, the time units, the column groups, the
reader's ceilings (32 columns, 1,024 bytes a row, 28 bytes a name, 12 a
unit), the gap rule and the kind texts of `ui_text.def`. `--check` fails
when the file differs; CI runs it in `ci.yml` and `pages.yml`.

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

## The page

| Part | Shows |
| --- | --- |
| Open | OPEN FILE, a button the keyboard reaches (Enter or Space), and the drop area; a file dropped anywhere on the page opens too; of two files opened in quick succession the later one is shown, whichever read ends first |
| Summary | file, rows, duration, rate (median interval) and the kind: `MOTOR042_kv1200.CSV   40 ROWS   4.07s   18.9Hz   MOTOR RUN` |
| Notes | the rows past the cap, a cut last row, rows with another cell count, rows over 1,024 bytes, cells that are no number, both decimal forms in one file, a time column that runs backwards |
| Keys | `<` and `>` move the cursor one row; `-` and `+` show twice and half the time around the cursor; FIT shows the whole run; the cursor's row and time |
| Graph | one lane a column, 132px high (96px below 600px width), on the run's time axis in s, or the row number when the file has no time column |
| Columns | a box a column of numbers; a lane comes and goes with its box |
| Cursor table | each lane's value at the cursor and its minimum, maximum and mean over the rows from the window's start to its end, both included |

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
  value in each lane's title, as `0.50A`, `1500us`, `38.5°`.
- The zoom stops at 8 rows (7 median intervals, the median taken over the
  intervals above 0, so rows of equal time do not count) and at the whole
  run.
- The traces, gaps and statistics of a window are computed once for its
  run, range, width and lanes; a cursor move redraws from them, at most once
  an animation frame.

| Input | Does |
| --- | --- |
| mouse over the graph | the cursor follows the pointer |
| tap or click | the cursor to the nearest row |
| drag | pans the window |
| mouse wheel | zooms by 0.8 or 1.25 around the pointer |
| arrow keys on the graph | the cursor one row; with Shift 10 rows |
| `+`, `-`, `0` on the graph | half the time, twice the time, the whole run |

## Commands

Node.js 24 is required.

```bash
cd viewer
npm ci
python3 ../tools/gen_log_presets.py --check
npm run typecheck   # tsc --noEmit
npm test            # unit tests, the reader against the C reader's figures
npm run build       # writes dist/
npm run size        # initial load at most 60kB, dist/ at most 80kB
npx playwright install chromium
npm run e2e         # browser test at 1280px in English, 360px in German
npm run dev         # http://localhost:5173/rcbench/logs/
```

The page has no runtime dependency. The build measures 43.0kB at the first
load and in all.

## Language

English and German; the start language follows the browser, the buttons EN
and DE switch it. Light and dark theme follow the system setting. The page
stores nothing.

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
- A LIMIT RUN and a RUDDER AUTO file are drawn over their row number, not
  over the pulse as on the panel; there are no markers, strips or
  comparison of files.
