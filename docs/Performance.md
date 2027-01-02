# Performance

<sub>**English** · [Deutsch](Performance-de.md)</sub>

The rendering budget for anyone adding or changing a screen.

## The constraint

The ESP32-P4 draws into one of two DPI (display pixel interface) frame
buffers of 1,228,800 bytes in PSRAM (pseudo-static random-access memory)
while the DPI scans the other out: 1024 x 600px of RGB565 at 60.38Hz,
74MB/s of reads. The CPU reaches the buffers through two write-back caches:
the L1 data cache (64KB, 2-way, 64-byte lines) and the L2 cache (128KB,
8-way, 64-byte lines). Every line the L2 does not hold costs a 64-byte fill
from PSRAM and, once written, a 64-byte write-back. The table below counts
those fills, which can be measured exactly on the host.

A frame's rendering time depends on its PSRAM traffic and the instructions it
executes. Which of these limits rendering on this board is not measured. The one screen with
figures from both sides points at the instructions: SERVO > LIVE during a
sweep is 2,216 fills in the table, 277KiB of traffic, and the console read
DRAW 13.8 to 16.5ms ([On the board](#on-the-board)); as traffic alone that
is 17 to 21MB/s. The fill count tracks memory traffic; `test_frame_work` limits
rendering work through pixel visits ([Rules](#rules)).

With Screen rotation 180°, a screen draws into a logical buffer of the same
size in PSRAM, and the flip uses the PPA (pixel-processing accelerator) to copy
the changed blocks, rotated, into the frame buffer before
presenting it. The model counts the drawing, not the copy. The copy's time is
the console's TURN; it is part of WAIT and adds to every frame that changes.

`tools/frame_cost.py` builds the real screens for the host and runs them under
cachegrind with the ESP32-P4's caches: the L1 data and instruction caches as
cachegrind's first level, the L2 as its last, sized from
`firmware/panel/sdkconfig.defaults`. It reports the difference between
rendering one frame and eleven, so process start-up and the first paint of
each buffer cancel out. The model sends every data access through the L1 data
cache and the L2, the stack's included. Instruction fetches go through the L1
instruction cache (16KB, 4-way, 64-byte lines), and its misses fill the L2
beside the data. The code fetched is the host's x86 code, whose size and
layout differ from the RISC-V code's; how far that moves the fills is not
measured.

The time per fill depends on the effective bandwidth of the CPU's writes into
PSRAM while the DPI reads. It is not measured, so the table gives fills and
traffic and no time. The panel measures it at start-up ([On the
board](#on-the-board)); `PROBE_CLEAR_US` in the tool takes that figure, and
the table then gives an estimated time and frame rate for each mode, from
the traffic only.

<!-- framecost:start -->
```
$ python3 tools/frame_cost.py
panel 60.4 Hz, 64-byte lines; effective bandwidth not measured

mode                   lines/frame     traffic
----------------------------------------------
frame                        8,302    1038 KiB
frame-idle                       0       0 KiB
held                         5,102     638 KiB
sim                         11,991    1499 KiB
throttle                    10,078    1260 KiB
chrome                      48,248    6031 KiB
overview                         0       0 KiB
overview-guide                 361      45 KiB
overview-focus               1,062     133 KiB
servo                        2,817     352 KiB
servo-grip                     589      74 KiB
servo-current                2,484     310 KiB
servo-rudder                 4,615     577 KiB
servo-test                       0       0 KiB
servo-kst                        0       0 KiB
servo-hitec                      0       0 KiB
supply                       7,697     962 KiB
supply-chrome               45,677    5710 KiB
analyser                         0       0 KiB
logs                             0       0 KiB
settings                         0       0 KiB
settings-list                    0       0 KiB
balance                          0       0 KiB
motor-stick                  1,592     199 KiB
motor-wire                       0       0 KiB
motor-wire-hold                251      31 KiB
balance-sim                  3,272     409 KiB
settings-sim                 3,374     422 KiB
analyser-chrome             55,204    6900 KiB
logs-chrome                 28,260    3532 KiB
settings-chrome             35,958    4495 KiB
settings-list-chrome        38,727    4841 KiB
balance-chrome              57,992    7249 KiB
motor-stick-chrome          42,805    5351 KiB
motor-wire-chrome           40,331    5041 KiB
picker                           0       0 KiB
picker-chrome               41,655    5207 KiB
wifi                             0       0 KiB
wifi-chrome                 22,502    2813 KiB
wifi-keys                   36,944    4618 KiB
wifi-idle                        0       0 KiB
imu                              3       0 KiB
imu-hold                       183      23 KiB
balance-node                   683      85 KiB
node-graph                  42,788    5348 KiB
clear                       19,207    2401 KiB
vlines                      10,201    1275 KiB
hlines                         180      22 KiB

est. ms and est. fps: not measured
```
<!-- framecost:end -->

| Mode | What it measures |
| --- | --- |
| `frame` | the motor bench on a frame where a telemetry sample lands |
| `frame-idle` | the motor bench on a frame between samples, nothing touched |
| `held` | the motor bench between runs: live readouts over a plot that is holding the last one |
| `sim` | as `frame`, with the SIMULATION watermark |
| `throttle` | the motor bench with a finger on the throttle, the drag case |
| `chrome` | the motor bench with nothing cached, repainted in full |
| `overview` | the menu, chrome cached |
| `overview-guide` | the menu with its screen guide open at page 1: the dock cached, the badges and corner brackets of 4 tiles drawn every frame |
| `overview-focus` | the menu with the M5Stack Dial linked and its focus moved one tile every frame: the 2px ring put back and drawn again, no tile repainted |
| `servo` | the servo screen with the arm redrawn |
| `servo-grip` | the servo screen with only the grip repainted |
| `servo-current` | as `servo-grip`, with the INA3221 as the servo rail's meter and a window in every frame whose current differs in the digits shown: the grip, the CURRENT row's value, the line and the plot repainted, each clipped to itself |
| `servo-rudder` | SERVO > RUDDER with an AS5600 reading in every frame, 0.26° from the one before: the readout, the state lines and the side view's flap repainted, each clipped to itself |
| `servo-test` | SERVO > TEST with the arm moved and an AS5600 reading in every frame, as an automatic test or a limit run gives: the page shows neither, so nothing is repainted |
| `servo-kst` | SERVO > KST's session on a port in PWM, the PD mini's reading 3mV and 1mA off the one before in every frame: there the state line shows the set point, so nothing is repainted |
| `servo-hitec` | the same on the Hitec session |
| `supply` | the supply screen with its output on, a sample landing every frame: the plot, the readings and the totals repainted; the PLOT and TABLE tabs and the heading row only when the supply starts or stops answering |
| `motor-wire-hold` | the ESC signal wire session on LEAVE's page, a finger on its 2s hold |
| `analyser`, `logs`, `settings`, `balance`, `motor-stick`, `motor-wire`, `picker`, `wifi` | one steady frame of that screen, chrome cached; `settings` is SETUP's tiles, `motor-stick` ESC STICK open on MOTOR & ESC > PROGRAM |
| `settings-list` | SETUP with PANEL's list open, chrome cached |
| `wifi-keys` | WI-FI with the Wi-Fi keyboard open, a key typed every frame |
| `wifi-idle` | WI-FI with the access point up, the idle time 1s shorter in every frame: the page shows it in whole minutes, so nothing is repainted |
| `imu` | SETUP > WIRELESS > IMU with an angle frame in every frame, X 0.1° from the one before: the value boxes of Angle X and Frames repainted, each clipped to itself |
| `imu-hold` | SETUP > WIRELESS > IMU scrolled to CALIBRATE, a finger on its HOLD 2s: CALIBRATE: the button repainted, clipped to itself |
| `balance-node` | BALANCE with a balance node linked and a report in every frame whose magnitude, angle, rpm and quality differ from the one before: the four values VIBRATION, ANGLE, SPEED and SIGNAL repainted in their boxes |
| `node-graph` | SERVO NODE's GRAPH with a window of the node in every frame: nine plots drawn new. The node sends 10 or 20 windows a second |
| `<screen>-sim` | the same screen with the SIMULATION watermark |
| `<screen>-chrome` | the same screen invalidated on every frame |
| `clear` | a full-screen clear |
| `vlines` | seventeen full-height vertical lines |
| `hlines` | the same pixel count as horizontal lines |

The count repeats exactly on every run of the same tree: the tool gives
cachegrind the geometry of all three caches, so none is taken from the host's
CPU, the bench draws from a stack at a fixed offset within 64KB, and it reads
1MiB in order before the first frame, which leaves every modelled cache holding
only those lines, so argv, the environment and the paths do not move it. `test_frame_cost.py` measures
five modes twice and fails on one fill of difference. The compiler, the C
library and valgrind still shape the count. The table holds the figures of the
ubuntu-26.04 runner of CI (continuous integration), and a machine with other
versions measures other figures. A change anywhere in the measured sources
moves the addresses of code and data, and with them the count of modes it does
not touch: one change of texts and Hitec code moved 24 of the 37 modes then
in the table by up to 22 fills. Fills depend on code layout: 18 builds of one tree, with other paddings and link
orders, gave frame 9466 to 9810 fills, servo 2236 to 2693
and settings-list-chrome 36320 to 37282. `frame_cost.py --check-doc` therefore checks
the table to a tolerance of 3%, and never less than 500 fills. No two of the 18 builds
differ by more than that. This check does not tightly constrain rows under about 700 fills. It fails, too, when the line
that names the panel's rate and the bandwidth differs from the tool's profile.

## Rules

**Draw row-major.** Seventeen full-height vertical lines cost 10,204 fills;
the same pixel count as horizontal lines costs 180, because each line is
resident from the previous pixel. The shell is laid out in horizontal bands, and a
vertical rule is a deliberate expense.

**Cache the chrome.** Repainting everything costs 22,000 to 64,000 fills,
the `-chrome` modes, and a cached steady frame of the same screen none:
55,204 fills for RECEIVER's full repaint against 0 for its steady frame. Every screen keeps a per-framebuffer bitmask of what it has already
painted; that is what the `buffer_index` argument of `render()` is for. The
panel alternates between two buffers, so a screen that invalidates only the
buffer being drawn leaves the other one a frame behind, causing visible flicker.

**Cache a stencil that does not move.** SIMULATION is drawn on every frame
whenever the bench numbers carry `LINK_BN_SIMULATED`, which includes an
IOmcu answering with simulated numbers. Rotated text scans its rotated
bounding box, which corner to corner is the whole canvas, and rotates and
divides per pixel to write the pixels the mark covers: 3,439 on an
800 x 480px canvas, 0.9% of it, and 5,377 on 1024 x 600px. `ui_watermark`
records those points once, in a table of 6,144, and writes them thereafter:
on 800 x 480px, 144,721 instructions per frame in place of 8,412,078. The
count on 1024 x 600px is not measured.

**A count of fills is not a count of cycles.** The table above measures
cache-line fills, and the mark costs only 3,698 of them, `sim` against
`frame`: its time is spent on arithmetic per pixel, which the traffic table cannot
show. Where a mode's measured frame time exceeds what its fills
predict, count instructions before trusting the estimate.

**Give a control that moves every frame its own counter.** A drag delivers a
touch per frame. Sharing a revision counter with adjacent controls would
repaint them all on every touch. The motor screen's throttle carries its
own, and repaints the readout's box and the slider's painted region: the `throttle` mode in the table above measures it against a sample
frame. The flip quantises to whole panel frames: 60.4, 30.2 or 20.1fps.
The drag's frame time on the board is not measured.

Clear what a widget paints, not what it occupies. The slider's thumb and its
shadow extend beyond the track by 5px above and 7px below, and the hero
numerals are 32px tall with 3px of slant on a 30px row, so a clear sized
to the track or to the row leaves a thumb at every position the finger passed
and the numerals' feet behind. `ui_slider_painted_rect()` reports the region
rather than leaving a caller to derive it.

**Paint only on frames that have something to paint.** Samples arrive at 20Hz
and the panel refreshes at 60.38Hz (measured, the console's VSYNC figure),
so two frames in three have nothing new. The DPI clock is 48MHz, not the
52MHz `board_pins.h` requests; at 48MHz its 1354 x 636 frame alone would
give 55.74Hz. ESP-IDF keeps the requested line time by shortening the
bridge's front porch to a 1250-clock line, so the frame takes as long as
1354 x 636 clocks at 52MHz: 60.38Hz, the rate `tools/frame_cost.py`
computes from `board_pins.h`. That this sets the rate is read from
ESP-IDF's source, not from the registers.
The bench screen keeps the plot's push count and a control revision, each per
framebuffer, and repaints the plot, the readouts and the controls only when the
corresponding counter has moved. `each_framebuffer_is_updated_independently` in
`test_motor_draw` pins the per-buffer counters.

**A clipped repaint walks only what lies in its clip.** A clip limits what a
primitive writes, not what it computes. The SERVO card repaints its breathing
grip through a box 73px square and a moving horn through boxes of about 170px
square, each by drawing the whole card under the clip. So the rasteriser skips
a glyph or a seven-segment digit whose cell lies outside the clip, walks an arc
only in the directions in which the clip lies, walks the antialiased disc,
capsule and ring over the pixels each row of them can cover, and works out a
partial ring's angle per pixel only near its ends and its fade.
`test_gfx_clip` holds each shortcut to the loop over the whole box, pixel for
pixel.

**The band is repainted when it changes.** Drawn whole, the band costs 102,288
pixel visits SAFE and 114,281 ARMED, with its red chip and run clock. The
router keeps `ui_band_key()` of the band each framebuffer last got and repaints
it only when the key moves: the run clock once a second while the bench is
ARMED, a chip, a press of STOP or the home tag. Over a simulated bench it is
drawn every frame, under the watermark. `test_frame_work` counts the pixels the
rasteriser visits per frame (`gfx_work()`, built into the host suite only) and
holds ARMED at rest to SAFE at rest plus the band once a second, a held
position to SAFE plus six layers of the grip's box, a swept or dragged horn to
140,000 visits a frame and MOTOR & ESC LIVE ARMED at rest to 300,000.

## Ceilings

CI holds each mode below to a ceiling of fills per
frame. A ceiling sits 13 to 29% above the largest figure of its modes in the
table above, and a mode under 700 fills is held at 1,000. The fills move with
the addresses of code and data, so a mode above its ceiling is measured again in
three builds with other addresses, and the least figure counts. A ceiling detects
increased drawing work in the model; it does not detect a missed display deadline:

| Modes | Ceiling (fills) | Catches |
| --- | ---: | --- |
| `overview`, `analyser`, `logs`, `settings`, `settings-list`, `balance`, `motor-wire`, `motor-wire-hold`, `picker`, `wifi` | 1,000 | a screen with cached chrome that has started repainting |
| `overview-guide` | 1,000 | guide marks that draw more than their badges and brackets |
| `overview-focus` | 1,300 | a focus move that repaints a tile or the screen |
| `servo` | 3,000 | a growing arm and grip drawing |
| `servo-grip` | 1,000 | a breath that repaints more than its box |
| `servo-current` | 4,000 | a changed digit of the current that repaints the whole card |
| `servo-rudder` | 4,800 | a new angle on RUDDER that repaints more than the readout, the state lines and the flap's two boxes |
| `servo-test` | 1,000 | a moving arm or a new reading that repaints the TEST page |
| `servo-kst`, `servo-hitec`, `wifi-idle`, `imu`, `imu-hold`, `balance-node` | 1,000 | a PD mini reading the state line does not show that repaints the session, an idle second inside the minute shown that repaints WI-FI, a reading or the hold's fill that repaints SETUP > WIRELESS > IMU whole, or a balance node's report that repaints BALANCE whole |
| `motor-stick` | 2,000 | a growing steady frame of ESC STICK, 1,592 fills in the table above |
| the two `-sim` modes | 3,600 | a watermark that has grown past the full canvas |
| the ten `-chrome` modes | 72,000 | a growing full repaint |
| `node-graph` | 52,000 | nine plots of SERVO NODE's GRAPH that draw more in a window |
| `wifi-keys` | 42,000 | a key of the Wi-Fi keyboard that repaints more than the screen |

`tools/check_docs.py` holds this table to `CEILINGS` in
`tools/frame_cost.py`, which CI runs with `--check`: a ceiling that differs, a
mode the tool holds that has no row here, and a row the tool does not hold
each fail. `test_frame_work` holds
budgets in pixel visits beside it ([Rules](#rules)).

No ceiling holds the bench frame (`frame`, `sim`, `supply`) to one telemetry
sample. A sample arrives every 50ms, every third panel frame, and a frame
keeps up with the samples while its traffic fits three panel frames at the
effective bandwidth. That bandwidth is not measured, so the ceiling is not
set.

If a future pane needs more room, the remaining options, from broadest to most targeted,
are reducing the plot's height, reducing its width, and clipping the simulation
watermark to the repainted region.

## On the board

The console lines in this section are enabled by the build option
`RCBENCH_PERF_LOG`, ON by default (`firmware/panel/CMakeLists.txt`):

```sh
idf.py -D RCBENCH_PERF_LOG=OFF build
```

builds a panel without the start-up probe, the lines and the code behind
them: the render loop then reads no clock for DRAW and calls nothing for
them. CI builds that, with the touch injector left out as well, as the
extra panel build.

Release images are built with `RCBENCH_PERF_LOG=OFF` and print none of
these lines. The CI build, a local `idf.py build` and a build with
`-D RCBENCH_PERF_LOG=ON` keep them; to measure on a release's sources,
build without the flag. `tools/check_perf_log.py` holds the release image
to the setting: it fails when the image holds the start-up probe's text,
the stack scan's text or the `scan_stacks` symbol.

The console is UART0 at 115,200 baud with no driver installed, beside the
USB Serial/JTAG port. A line that does not fit the UART's 128-byte transmit
FIFO (first in, first out) holds the render loop 87us for each byte past
it, and 128 bytes drain in 11.1ms, inside a frame of 16.6ms at 60.4fps. The
panel therefore prints at most one of these lines a frame:

- every 300 frames, 5.0s at 60.4fps and 9.9s at 30.2fps, the rate line;
- on the frame after it, the window line;
- on the frame after that, Dim after's line
  ([PANEL: Dim after](Screens-setup.md#panel-dim-after)), at most 101 bytes;
- on the frames between, one line of the lows while one is due: the stack
  scan's time, the internal heap, then one stack.

```text
I (…) rcbench: <f> fps  DRAW <n> us  WAIT <n> us  TURN <n> us  VSYNC <f> Hz  FLIP TIMEOUTS <n>  TOUCHLOST <panel>/<driver>
I (…) rcbench: frames <n> on <title> #<id>: DRAW <min>/<mean>/<max> WAIT <min>/<mean>/<max> TURN <min>/<mean>/<max> us
I (…) rcbench: dim: after <min>min <dim|awake>, <s>s since <cause>, PWM <pct>%
```

The two lines are 110 to 135 bytes, by the counters' digits and the
screen's title; a byte past 128 holds the loop 87us. The rate line's DRAW,
WAIT and TURN are those of its frame; VSYNC is the panel's refresh as the
panel counts it since the rate line before; FLIP TIMEOUTS counts the flips
since start-up that waited 200ms for a frame-done event in vain. DRAW is the
paint time of a frame, WAIT how long the flip blocked after it, and TURN
the part of WAIT Screen rotation 180° spent copying the frame turned, 0 in
NORMAL. The window line covers the frames drawn on the screen shown since
the rate line before, fewer than 300 when the screen changed in between;
its figures are minimum, mean and maximum in us. A healthy frame is mostly
WAIT; DRAW climbing until WAIT reaches zero is the frame budget being spent.

What the option costs each frame when ON: the frame added to the window,
about ten comparisons and three 64-bit additions, and a test for a due line;
every 300 frames one query of the internal heap; every 6th rate line one
stack scan ([High-water marks on the board](#high-water-marks-on-the-board)).
Their time on the board is not measured, except the stack scan's, which the
panel logs.

At start-up, before the splash's first frame, the panel clears the back buffer
once without timing it, then times four more clears:

```text
I (…) rcbench: PSRAM probe: 4 clears of 1228800B in <n> us, <n> us each
```

A clear writes the buffer once: 2,457,600 bytes of traffic in the model, a
fill and a write-back for every line. The time of one clear, set as
`PROBE_CLEAR_US`, is what turns the table's traffic into time.

| Mode | On the panel | DRAW min (ms) | DRAW mean (ms) | DRAW max (ms) | WAIT mean (ms) | fps |
| --- | --- | ---: | ---: | ---: | ---: | ---: |
| `clear` | the start-up probe; DRAW mean is the time of one clear | not measured | not measured | not measured | not measured | not measured |
| `overview` | OVERVIEW, untouched | not measured | not measured | not measured | not measured | not measured |
| `frame` | MOTOR & ESC > LIVE during an ESC run | not measured | not measured | not measured | not measured | not measured |
| `sim` | MOTOR & ESC > LIVE with the IOmcu's simulated numbers | not measured | not measured | not measured | not measured | not measured |
| `servo` | SERVO > LIVE during a sweep | not measured | not measured | not measured | not measured | not measured |
| `servo-grip` | SERVO > LIVE with the arm at rest | not measured | not measured | not measured | not measured | not measured |
| `supply` | SUPPLY with its output on | not measured | not measured | not measured | not measured | not measured |
| `analyser` | RECEIVER with no receiver connected | not measured | not measured | not measured | not measured | not measured |
| `logs` | LOGS, the file list | not measured | not measured | not measured | not measured | not measured |
| `settings` | SETUP's tiles | not measured | not measured | not measured | not measured | not measured |
| `settings-list` | SETUP > PANEL's list | not measured | not measured | not measured | not measured | not measured |
| `balance` | BALANCE | not measured | not measured | not measured | not measured | not measured |
| `motor-stick` | ESC STICK open on MOTOR & ESC > PROGRAM | not measured | not measured | not measured | not measured | not measured |
| `motor-wire` | the ESC signal wire session at rest on a read ESC, MOTOR & ESC > PROGRAM | not measured | not measured | not measured | not measured | not measured |
| `motor-wire-hold` | a finger on the 2s hold of the ESC signal wire session's LEAVE page | not measured | not measured | not measured | not measured | not measured |
| `picker` | OUTPUTS, board view | not measured | not measured | not measured | not measured | not measured |
| `wifi` | WI-FI with ACCESS POINT on | not measured | not measured | not measured | not measured | not measured |
| `wifi-keys` | WI-FI > CHOOSE HOME NETWORK, the password keyboard, a key typed every second | not measured | not measured | not measured | not measured | not measured |

`frame_cost.py --check-doc` reads this table: a mode the tool does not draw
fails, and the clear row's DRAW mean and `PROBE_CLEAR_US` are measured
together or not at all and agree to 0.05ms. The other figures record board measurements and are not checked automatically.
The minimum, mean and maximum frame times for a screen are compared
with the model's estimate for that mode.

No window line has been read on a board yet. The rate line of a station run
on SERVO > LIVE, the bench ARMED, gave:

| The arm | Screen rotation | fps | DRAW (ms) | TURN (ms) |
| --- | --- | ---: | ---: | ---: |
| at rest | NORMAL | 60.4 | not measured | 0 |
| at rest | 180° | not measured | not measured | not measured |
| sweeping | NORMAL | 39 to 45 | not measured | 0 |
| sweeping | 180° | 30.2 | not measured | 3.8 to 4.8 |

VSYNC read 60.38Hz. A second run, of an earlier build of the same frame
path, read DRAW 13.8 to 16.5ms on the sweep in NORMAL, at 35 to 43fps. The
flip quantises to whole panel frames, 60.4, 30.2 or 20.1fps, so a rate
between two of them is a mix of frames that met one panel frame and frames
that took two. With TURN in the flip, a sweep's DRAW and TURN together are
17.6 to 21.3ms (derived from the two runs), over the 16.6ms of one panel
frame, and every frame takes two.

## Stacks

Every panel task runs on a fixed stack, and a call chain that runs past the
end of one restarts the panel. `tools/stack_check.py` reads each task's
deepest call chain out of the panel ELF (Executable and Linkable Format)
file. The ESP32-P4 runs RISC-V code, which `tools/stack_riscv.py` decodes:
the frame of every function is the lowest point its stack pointer reaches
(`addi sp, sp, -N` and its compressed forms), and the depth is the largest
sum of frames along any chain from the task's entry point. A jump out of a
function, the form a tail call takes, counts as a call. The analysis covers every task created by
`xTaskCreatePinnedToCore()` or `xTaskCreate()` in the panel's own code
under `firmware/panel`, excluding `managed_components/`, plus the main task.
CI runs the tool after the panel build and fails when a task's depth exceeds
its stack less 1024 bytes.

| Task | Entry | Stack (bytes) | Deepest chain (bytes) | Spare below the margin (bytes) |
| --- | --- | ---: | ---: | ---: |
| `main` | `main_task`, which calls `app_main` and runs the UI | 8,192 | 6,656 | 496 |
| `control` | `control_task` | 6,144 | 4,256 | 848 |
| `runlog` | `log_task` | 6,656 | 4,400 | 1,216 |
| `knob` | `knob_task`, the rotary knob's reader | 3,072 | 1,168 | 864 |
| `scan` | `scan_task`, the QR scanner's UART1 and its GM861 sequence (`panel_scan.c`) | 3,072 | 1,296 | 736 |
| `blec` | `blec_task`, every Bluetooth LE client's link through the hub: the IMU's, the Dial's and the nodes' SETUP values, the host stack's events and the actions to NimBLE (`panel_blec.c`, the IMU's side in `panel_imu.c`, the Dial's in `panel_dial.c`, the power node's in `panel_pnode.c`, the balance node's in `panel_bal.c`, the angle node's in `panel_ang.c`, the servo node's in `panel_srv.c`, the wireless devices' update in `panel_devupd.c`, the label printer's link, the printer engine's job (`prn_job`), layout and encoding in `panel_print.c`, 1,664 bytes deep, and its long write through `panel_ble_write_long()`) | 4,096 | 2,048 | 1,008 |
| `rio` | `rio_task`, the servo node's IOmcu through the page tunnel: its snapshot, the requests of the other tasks and the KST and HITEC sessions on node ports (`panel_rio.c`, `shared/node_link/rio.c`, `panel_rio_prog.c`, `shared/node_link/rio_prog.c`, its service followed by name); the depth counts the link code's calls through the port as the control task's exchange, which `rio`'s batch port does not reach | 5,120 | 3,392 | 688 |
| `blestart` | `ble_start_task`, the C6's link, its controller requests, the host's start and the wait for its sync, then gone (`panel_ble.c`) | 4,096 | 1,712 | 1,344 |
| `nimble_host` | `ble_host_task`, NimBLE's host: HCI (host controller interface) to and from the C6, the scan's reports, the connection's and GATT's answers (`panel_ble.c`) | 5,120 | 2,032 | 2,048 |
| `touch` | `touch_task`, the GT911 reader (`components/gt911`) | 4,096 | 1,408 | 1,648 |
| `wifi_ctl` | `worker`, which starts and stops the radio and the page's server (`components/wifi_access`) | 6,912 | 2,912 | 2,960 |
| `mdns` | `mdns_task`, the mDNS (multicast domain name system) responder while the panel is joined to a home network | 4,096 | 1,440 | 1,616 |
| `wifi_get` | `fetch_task`, one release check or download from GitHub, the panel's image or a device's (`components/wifi_access`) | 8,192 | 1,904 | 5,248 |
| `cardjob` | `files_task`, FILES' card operations (`panel_files.c`) | 6,656 | 2,432 | 3,184 |
| `c6upd` | `c6_task`, the C6 radio's update, one step at a time (`panel_c6.c`) | 4,096 | 1,280 | 1,776 |
| `devimg` | `devimg_task`, a device image's read from the SD card, its checks and its release signature, then gone (`panel_devimg.c`) | 8,192 | 3,936 | 3,216 |
| `prnfetch` | `prnfetch_task`, the printer files bundle's checks and its card writes, then gone (`panel_prnfetch.c`) | 8,192 | 2,656 | 4,496 |
| `shot` | `shot_task`, one screenshot job, then gone (`panel_shot.c`) | 7,168 | 2,432 | 3,696 |
| `lasave` | `la_save_task`, one logic analyser capture to the card, then gone (`panel_la.c`) | 8,192 | 4,640 | 2,512 |

The page's HTTP (hypertext transfer protocol) server runs on a task of
8,192 bytes, and the TCP/IP (transmission control protocol, internet
protocol) stack, the event loop and esp_hosted's link to the ESP32-C6 on
tasks of their own. ESP-IDF and esp_hosted create them, so they are not in
the table: their depth is not measured, and the console reports what they
leave unused (below). `wifi_get`'s depth leaves out the TLS (transport layer
security) handshake and every read under it: esp_http_client reaches its
transport through a function pointer. Its stack uses the page server's allocation; the two tasks
never run concurrently; the handshake's depth is not measured. `devimg`'s
depth runs into the release key's verifier (`fw_sig_verify()`); the Mbed
TLS calls under it that go through a function pointer are not in it, and
their depth is not measured.

The Bluetooth LE (Low Energy) tasks start at the first IMU ON
(`panel_imu.c` calls `panel_ble_start()`), or at the console build's `ble
scan`, and stay until the panel restarts. ESP-IDF's
`nimble_port_freertos_init()` creates `nimble_host` with the panel's entry,
priority 21 on core 0 and the stack `CONFIG_BT_NIMBLE_HOST_TASK_STACK_SIZE`.
Its depth follows NimBLE's events and the IMU scan's callback by name
(`NIMBLE_CALLS`); the host's other calls through a pointer, the
connection's and GATT's callbacks among them, are not followed, and the
tool's output counts them. The security manager's pairing with the servo
node, its P-256 key exchange among it, runs through such calls: its depth
is not measured, and the stack is 5,120 bytes, 1,024 over the default. `blestart` ends once the wait for the host's
sync has ended. The `blec` task's depth stops at the NimBLE calls of
`panel_ble_do()` that go through a pointer. The label printer's deepest
chain is the label's layout (`print_ctl_poll()`, `label_layout_test_geom()`
and its `snprintf()`); the engine's write (`print_ctl_step()`,
`prn_job_tx()`) reaches 320 bytes and its answers (`print_ctl_event()`)
368 bytes.

The console build (`RCBENCH_PANEL_CONSOLE`, [The bench
console](BenchConsole.md)) has one task more.

| Task of the console build | Entry | Stack (bytes) | Deepest chain (bytes) | Spare below the margin (bytes) |
| --- | --- | ---: | ---: | ---: |
| `console` | `console_task`, the serial ports to the IOmcu's console, `ble scan`, `scan` with the QR scanner's zones and `scan <text>` to the scan flow, `la get` to the control task (`panel_console.c`) | 4,096 | 1,616 | 1,440 |

`runlog`'s deepest chain mounts the SD card: the RENAME of a plane
(`panel_plane_card_serve()`, `plane_store_run()`, `pst_rename()`,
`io_walk()`, `storage_walk()`), the mount again of a card found gone
(`storage_read_end()`, `mount_locked()`), `f_mkfs()` under the mount and
the time stamp it writes (`get_fattime()`, `localtime_r()`, picolibc's
time-zone parse `_tzset_unlocked()` and the `sscanf()` under it). The tool
follows every call the mount can make, `f_mkfs()` among them, which a
mount that never formats does not reach. A run's start mounts the card on this task as well
(`storage_check()`). The chain needs 4,400 bytes, a line of a run's files of
576 bytes (`TEST_LINE_MAX`) in `log_task()`'s frame among them; the
stack of 6,656 bytes leaves 1,216 above the 1,024-byte margin.

`wifi_ctl`'s deepest chain is the start of the network stack in `worker()`:
`esp_netif_init()` into lwIP's `netif_add()` and `netif_set_addr()`, the
TCP code under it down to `ip6_frag()` and `pbuf_alloc()`, and the heap
allocation and log call below those. It leaves 2,960 bytes above the margin.

Measured on the ESP32-P4 build with ESP-IDF v6.1 at -O2. Of the margin,
560 bytes are spent outside the frames:

- 128 for the registers an interrupt saves on the task's stack before it
  moves to the interrupt stack;
- 32 for the coprocessor save area's header at the top of every stack;
- 384 for the contexts the port takes from the bottom of a stack the first
  time its task uses the unit: the FPU (floating-point unit) 132, the
  hardware loops 24, the vector unit 216, and up to 12 of alignment;
- 16 for FreeRTOS's canary at the bottom of the stack.

The thread-local storage at the top of each stack is read from the ELF and
charged on top; the panel's build has none. The other 464 bytes cover what
the tool cannot see, and each depth above is a lower bound for that reason:

- calls through a function pointer, except the router's calls into a screen,
  which the tool reads out of every screen's table, and the link port's
  callbacks, the drawing store's flash callbacks, the start check's after
  an update, the SERVO screen link's callbacks into the panel, the
  hooks of the sessions SERVO > KST, SERVO > HITEC and MOTOR & ESC > PROGRAM open,
  the card functions the run logs, the fault log and the servo files
  are written through, the screen guide's text watch, a screen's
  translated band title and the servo programmers' look at the card slot,
  which it follows by name
  (`PORT_CALLS`, `FLASH_CALLS`, `BOOT_CALLS`, `SERVO_CALLS`,
  `CU_CALLS`,
  `PROG_CALLS`, `UI_HOOK_CALLS`, `TAKE_CALLS`, `CARD_CALLS`, `FAULT_CALLS`,
  `SERVO_STORE_CALLS`):
  527 such
  calls are reachable from `main_task`, most of them in ESP-IDF's storage
  and display drivers;
- jumps through a register: a switch table, which stays inside its
  function, or a tail call through a pointer, which the decode cannot tell
  apart;
- calls into the ESP32-P4's ROM (read-only memory), whose frames are not in
  the ELF;
- a function that moves its stack pointer by an amount known only at run
  time: its frame is the part the constants give;
- recursion: a function already on a chain is not entered again, so a
  chain runs round a cycle at most once.

CI runs the tool with `--check-doc`, which fails when the first table above
or the count of calls through a pointer differs from the default build, or
the table of the console build differs from the console build.

### High-water marks on the board

The first rate line and every 6th after it, 30s apart at 60.4fps, request a
scan of every task's stack. The scan is FreeRTOS's `uxTaskGetSystemState()`.
It holds the kernel lock, with the render core's interrupts masked, while it
reads each task's unused stack byte by byte, so a kernel call on the other
core, the control task's among them, waits for it. The scan therefore runs
on a quiet frame only, by `flash_gate_open()`'s rule: the bench not ARMED
and no arm waiting, the supply's output off and no ON queued. A scan wanted
while the bench is ARMED runs on the first rate line after it is SAFE; the
high-water mark keeps what the run used. The scan reports each task's name
as a pointer into the task's control block, which a task that ends frees:
the panel copies the names at once, 15 bytes at most, and keeps the scan
only if the number of tasks after the copy is the number the scan read;
otherwise the next rate line scans again. The panel logs the scan's time at
the first scan and at every scan that takes longer than all before it, and
after each scan every task whose high-water mark fell, one line a frame:

```text
I (…) rcbench: stack scan: <n> tasks in <n> us
I (…) rcbench: stack <task>: <n> B never used
```

The first scan lists every task, ESP-IDF's and esp_hosted's included, over
the frames after it, one task a frame. The scan's time on the board is not
measured.

The figure is FreeRTOS's high-water mark: the bytes at the bottom of the
stack that no frame has written since the task started, the coprocessor
contexts left out. It covers only executed paths and cannot bound the stack usage of paths
no run executed. Comparing it with the deepest chain above reveals usage that the
tool does not follow.

| Task | Stack (bytes) | Never used on the board (bytes) |
| --- | ---: | ---: |
| `main` | 8,192 | not measured |
| `control` | 6,144 | not measured |
| `runlog` | 6,656 | not measured |
| `knob` | 3,072 | not measured |
| `scan` | 3,072 | not measured |
| `blec` | 4,096 | not measured |
| `touch` | 4,096 | not measured |
| `wifi_ctl` | 6,912 | not measured |
| `mdns` | 4,096 | not measured |
| `wifi_get` | 8,192 | not measured |
| `cardjob` | 6,656 | not measured |
| `c6upd` | 4,096 | not measured |
| `devimg` | 8,192 | not measured |
| `prnfetch` | 8,192 | not measured |
| `shot` | 7,168 | not measured |
| `lasave` | 8,192 | not measured |

The tasks of ESP-IDF and esp_hosted are not in the table: their names and
figures come from the console of a sample, and none is recorded.

### The Dial and the sensor nodes

The Dials and the nodes, except the servo node, run the firmware update's device side
on the task `ota` (`firmware/devota`): 8,192 bytes of stack from the heap at
start, the size of ESP-IDF's OTA examples, priority 3, a step every 10ms. `esp_ota_end()` reads the written
image back and checks it on this stack. Its depth is not measured: no tool
reads the Dial's Xtensa image or the node's image for it, and no
high-water mark is recorded.

### The IOmcu

`tools/stack_check.py --iomcu` reads the RP2350 image the same way. Core 0
runs `main()` on the pico-sdk's main stack: 4096 bytes, `__StackBottom` to
`__StackTop` in the ELF, set by `PICO_STACK_SIZE=0x1000` in
`firmware/iomcu/CMakeLists.txt`. Core 1 runs `core1_main()` on the 4096-byte array
its launch passes. Neither stack has a guard. An interrupt runs on the stack
of the core it interrupts, so each core is charged its deepest chain and one
interrupt: a 108-byte exception frame and the deepest handler the image
installs. CI runs the tool after the IOmcu build and fails when a
core's chain, one interrupt and a margin of 256 bytes exceed its stack.

| Core | Entry | Stack (bytes) | Deepest chain (bytes) | One interrupt (bytes) | Spare below the margin (bytes) |
| --- | --- | ---: | ---: | ---: | ---: |
| core 0 | `main` | 4,096 | 1,748 | 528 | 1,564 |
| core 1 | `core1_main` | 4,096 | 644 | 528 | 2,668 |

Measured on the image CI builds, pico-sdk 2.3.0 with arm-none-eabi-gcc
14.2.1 (the package `gcc-arm-none-eabi` 15:14.2.rel1 of Ubuntu 26.04, the
same compiler as ARM GNU 14.2.Rel1). CI runs the tool with `--check-doc`,
which fails when core 0's row, or the count of calls through a register
below, differs from that build. Core 1's row is not held: its chain moves
with the compiler (arm-none-eabi-gcc 13.2.1 gives 640 bytes), and CI builds
the image with the runner's packaged one. The frames named below are those
of the same build.

Core 0's deepest chain is a request that binds an output and fails in the
pico-sdk: `main` (256 bytes), `can_service` (16), `can_serve` (336),
`link_dev_dispatch`,
`slots_write`, `slots_take`, `ports_apply`, `slots_rerate`,
`outputs_hw_apply_only`, `out_render_apply`, `out_render_hw_bind`,
`out_dshot_bind`, the
pico-sdk's claim of a PIO (programmable input/output) state machine, and
`panic()` with what it calls to print, 228 bytes. The deepest handler is
the USB stack's worker, `low_priority_worker_irq`, at 420 bytes; its chain
ends in `panic()` as well.

A write command to the programming port for KST and Chaservo servos reaches 1,104 bytes: `main`
(264), `can_service` (344), `link_dev_dispatch` (32), `kst_write` (24),
`kst_port_write` (88), `kst_session_edit` (40) and the start of a planner
job, 312 bytes from `kst_plan_edit_begin` down: `kst_plan_edit_begin`
(40), the limit check `kst_limits_edit` (248), `load` (16) and
`kst_field_get` (8). A pass that plans reaches 824 bytes: `main`,
`kst_port_step` (48), `step_programming` (40), `kst_session_step` (264) and one slice of the
planner, 208 bytes from `kst_plan_step` down. The planner does not
recurse. The planner's job, the plan and the staged image are held in the
session's and the port's state, not on the stack.

The port plans a write in slices. The write command checks the request and
starts the planner's job, 64us of planner work. Each pass of core 0's
main loop then runs 1 slice in `kst_session_step()`, 100 to 109 units of
work: 892us at most, 816us the longest found. The planning ends after
216,000 units, at most 2,161 passes, with a plan, with no plan, or with
the result "too complex" when the units are spent first. The costliest
request found takes 120,136 units, at most 1,202 passes and 397 to 647ms
of planner time. All times are for 150MHz, computed in an emulator from
the instructions executed with ARM GNU 14.2 at -O3, and not measured on
hardware. The time of a pass with the link, the heartbeat and the outputs
in it is not recorded here; the console report's loop line gives it on the
board ([Bringup](Bringup.md#iomcu)). The heartbeat gap that switches every
output off is 150ms. The 3s console report waits for no USB host: it hands
out one line a pass, and only when the transmit buffer has room for 256
bytes. A `printf()` to the USB console waits at most 1,000us for room in
the 2,048-byte transmit buffer after the host last took bytes, then drops
the rest of the line; only the boot lines and the store's lines use it,
and a host that holds the port open and stops reading costs that wait
once. A reply on CAN waits for no transmit buffer: it is queued whole in
a queue of 16 frames and leaves in batches of up to 3 frames, one batch
per pump and two pumps a pass, each batch only after the one before it has
left. A batch still requested 5000us after its request to send is aborted
with the rest of the queue, and its frames not yet sent and the queued
ones are counted as `tx_drop`.

Each depth is a lower bound:

- calls through a register are not followed, except a page's read and write
  handler, which the tool reads out of the link's page table: 338 such calls
  are reachable from `main` in the image CI builds (arm-none-eabi-gcc
  14.2.1);
- 17 hand-written arithmetic routines of the pico-sdk carry no size in the
  ELF, and their frames are not read;
- one interrupt is counted, not a second one on top of it;
- recursion: a function already on a chain is not entered again, so a
  chain runs round a cycle at most once.

Core 0's stack is the whole of the RAM region `SCRATCH_Y`, 0x20081000 to
0x20082000; the image places nothing else in it, and linking fails if
anything else is placed there. Below it, in `SCRATCH_X`, lies the 4096-byte array the
pico-sdk reserves as its own core 1 stack, which this image does not run
on. The same definition sizes that array.

`-v` lists all of them, and each task's deepest chain.

The panel's UI keeps stack frames small where this requires little overhead.
Each page has a separate drawing function, so only the visible page holds its buffers: in
ESC STICK, `esc_stick_panel_render()` calls the page on screen, and MOTOR &
ESC's `mo_render()` calls the session's way and its body's as two
functions, so a session's pages do not sit on the body's frame. A line
copied for display is copied without `snprintf()`, which reaches picolibc's
float conversion. The frame sizes on the ESP32-P4 are not measured.

## IOmcu SRAM

The IOmcu image runs from SRAM (`copy_to_ram`): its code, read-only data,
initialised data and zero-initialised data (`.bss`) share the 512KiB at
0x20000000. Each core's 4KiB stack has a region of its own beside them
([The IOmcu](#the-iomcu)). The firmware allocates nothing from the heap, so
the gap from the end of `.bss` (`__end__`) to the heap limit (`__HeapLimit`)
is the margin: the bytes the image can grow by before the link fails.

| Image | Code and data (bytes) | `.bss` with its alignment gap (bytes) | DMA rings (bytes) | Margin (bytes) | Step (bytes) |
| --- | ---: | ---: | ---: | ---: | ---: |
| default (board 1) | 330,860 | 108,368 | 0 | 85,060 | 16,383 |
| `rbmod` (board 2) | 332,804 | 106,424 | 0 | 85,060 | 16,383 |
| `rsn` (board 3) | 337,316 | 66,112 | 81,920 | 38,940 | 1,023 |
| `rsn9` (board 4) | 359,808 | 66,720 | 81,920 | 15,840 | 1,023 |
| `rsn9` console | 376,828 | 73,936 | 16,384 | 57,140 | 1,023 |
| default, `SENSE_TRACE=ON` | 356,268 | 149,416 | 0 | 18,604 | 16,383 |
| default, `IOMCU_CONSOLE=ON` | 353,108 | 111,976 | 0 | 59,204 | 16,383 |

The figures are those of the images CI builds with arm-none-eabi-gcc 14.2.1
at -O3. A change of one function moves an image by hundreds of bytes. The
logic analyser images of boards 1 and 2 keep 7,772 bytes, and 8,072 with
the console.

A DMA channel wraps its write address on the size of its ring, so each ring
starts on a boundary of its size: the phase tap's capture ring 16KiB (all
boards) and the pass-through's two rings 32KiB each (boards 3 and 4). The
linker starts `.bss` on a multiple of the largest alignment of its objects,
so 1 byte more of code can move the end of `.bss` up by the alignment less
1, the step in the table. In the images of boards 1 and 2 the tone ring is
in `.bss` and the step is 16,383 bytes.

In the `rsn` and `rsn9` images the rings are outside `.bss`. The linker
script includes in `firmware/iomcu/ld/` place them at the top of the SRAM,
and `RING_ZONE_BYTES` in `firmware/iomcu/CMakeLists.txt` is their total:

| Ring | Size (bytes) | Address in the `rsn` and `rsn9` images | In the `rsn9` console image |
| --- | ---: | --- | --- |
| phase tap capture | 16,384 | 0x2006C000 | 0x2007C000 |
| pass-through states | 32,768 | 0x20070000 | none |
| pass-through stamps | 32,768 | 0x20078000 | none |

The heap limit is the start of the first ring, and the link fails when
`.bss` runs past it. `.bss` then starts on 1,024 bytes (the UART link's
receive ring), so the step is 1,023 bytes. `tone_cap_start()` and
`pass_cap_start()` clear the rings; the start-up code does not. The `rsn9`
console image holds no pass-through: with the console's code its rings would
overflow the SRAM by 8,396 bytes. The pass-through's rings hold 8192 events
each, 42ms at 195,000 events/s ([Link: The PASS and PASS_STAT pages](Link.md#the-pass-and-pass_stat-pages)).

`tools/check_ram.py --check` reads the ELF (Executable and Linkable Format)
files of the builds and fails when an image's margin is under 4,096 bytes,
and when an `rsn` or `rsn9` image's margin less its step is under 4,096
bytes, which is the case when a ring is back in `.bss`. CI runs it after the
IOmcu builds. Not measured on hardware: the heap is unused, so the margin is
not a figure the firmware reads at run time.

## Internal RAM

The ESP32-P4 has no radio. Wi-Fi runs on the ESP32-C6 of the 7-inch board,
which the P4 reaches over SDIO (secure digital input output) through
`esp_wifi_remote` and `esp_hosted`. No tool estimates the internal RAM free
at run time: the radio's host side allocates its buffers and tasks at run
time, which the build's map does not show. The panel prints the figures
instead. At start-up, every task of the panel running and the radio off:

```text
I (…) rcbench: internal RAM: <n> B free, largest block <n> B; PSRAM: <n> B free
```

When the radio is up, the mode numbered as in `wa_session.h` (0 ACCESS
POINT, 1 joined to a home network, 2 a network scan, 3 a release check or
download):

```text
I (…) wifi: radio up, mode <n>; internal RAM <n> B free
```

On a frame after a rate line, it also reports a new minimum in free memory
since start-up ([On the board](#on-the-board)):

```text
I (…) rcbench: internal RAM: <n> B free at the lowest, <n> B free now, largest block <n> B
```

| When | Free (bytes) | Lowest since start-up (bytes) |
| --- | ---: | ---: |
| start-up, the radio off | 20,107 on 0.24.1-rc2 (largest block 17,408; a tester's panel, 2026-12-15); this tree not measured | not measured |
| mode 0, ACCESS POINT | not measured | not measured |
| mode 1, joined to a home network | not measured | not measured |
| mode 2, a network scan | not measured | not measured |
| mode 3, a release check | not measured | not measured |

PSRAM free at start-up: 25,727,072 bytes on 0.24.1-rc2 (the same panel);
this tree not measured.

On that 0.24.1-rc2 panel the C6 link's start, the first after power-up,
found 608 bytes of internal RAM in one block and failed: the SDIO card's
start needs a 512-byte aligned DMA buffer ([The ESP32-C6 radio:
Failures](C6.md#failures)). What the image itself holds in internal RAM,
from `idf.py size` and `tools/psram_bss.py` (ESP-IDF v6.1, default build):

| Build | DIRAM used (bytes) | .bss (bytes) | .data (bytes) | .bss and .data, `psram_bss.py` (bytes) |
| --- | ---: | ---: | ---: | ---: |
| 0.24.0-rc5 | 334,752 | 238,648 | 20,708 | 259,356 |
| 0.24.1-rc1 | 425,352 | 316,752 | 33,204 | 349,956 |
| 0.24.1-rc2 | 425,688 | 317,088 | 33,204 | 350,292 |
| this tree | 305,400 | 193,664 | 33,884 | 227,548 |

From 0.24.0-rc5 to 0.24.1-rc1 `libui.a` grew by 56,730 bytes of DIRAM
(44,310 .bss, 12,420 .data) and `libmain.a` by 33,782; `libbt.a`, NimBLE,
by 17. The largest new objects are the servo node's screen,
`srvn_screen.c` (36,600 bytes of .bss), its test tab, `srvn_test_tab.c`
(12,276 bytes of .data), and `panel_srv.c` (15,156), `panel_rio_prog.c`
(7,104), `wireless_srv.c` (3,848) and `panel_rio.c` (2,596). NimBLE's pools
are in PSRAM (`CONFIG_BT_NIMBLE_MEM_ALLOC_MODE_EXTERNAL`) and the host
starts after the link. This tree moves the .bss of 14 screen objects to
PSRAM (`psram_bss.lf`): `ui_focus.c` 42,832 bytes, `srvn_screen.c` 36,668,
`esc_wire_panel.c` 21,228, `prn_index.c` 8,766, `yge_panel.c` 9,552,
`wireless_srv.c` 3,904, `log_graph_draw.c` 3,080, `upd_wiz_card.c`
2,836, `esc_wire_draw.c` 1,447, `upd_wiz_view.c` 1,420, `graph_key.c`
1,300, `settings_screen.c` 1,048, `yge_panel_draw.c` 758 and
`supply_refusal.c` 288, 135,127 bytes. The console build holds 233,940 bytes
of internal .bss and .data. The file lists of `esc_card.c` and `yge_card.c`,
2,368 bytes each, are in PSRAM as well. `tools/psram_bss.py` fails a
build over 240,000
bytes of internal .bss and .data (`DRAM_MAX`). The heap the radio's
start finds at run time on this tree is not measured; the console line
`c6: C6: link start; internal RAM <n> B free, largest DMA block <n> B`
gives it.

Bluetooth LE (Low Energy) runs on the C6 as well; the P4 runs its host,
NimBLE ([The ESP32-C6 radio, Bluetooth LE through the
ESP32-C6](C6.md#bluetooth-le-through-the-esp32-c6)). The host starts
at `panel_ble_start()`, which the IMU's, the Dial's and the power node's sides of the `blec` task call at the first IMU ON, Dial ON or Power node ON and
the console build's `ble scan` calls, and stays until the panel restarts. The start logs the free memory before and
after it:

```text
I (…) ble: host started; internal RAM <n>B free before, <n>B after; PSRAM <n>B before, <n>B after
```

Its internal RAM: the `nimble_host` stack of 5,120 bytes for good, the
`blestart` stack of 4,096 bytes until the start has ended, and in .bss the
event queue of 64 x 64 = 4,096 bytes, the 8 kept DISCONNECTs of 512 bytes
and the clients' hub (`bleu_hub_t`) of 1,240 bytes. esp_hosted takes a
buffer per HCI packet; those are not counted. NimBLE's pools and buffers
are in PSRAM (`CONFIG_BT_NIMBLE_MEM_ALLOC_MODE_EXTERNAL`); they grow with
`CONFIG_BT_NIMBLE_MAX_CONNECTIONS`, 8, by an amount not measured; the
message (MSYS) and ACL buffers for 8 links are not measured. The static
internal RAM (DIRAM) of the build is 339,608 bytes used and 315,752 left,
the same at 6 and at 8 links. The pool of
GATT client procedures holds 16 of 60 bytes, 960 bytes against 240 bytes
at NimBLE's default of 4 (`CONFIG_BT_NIMBLE_GATT_MAX_PROCS`). On one
panel (station, 2026-11-05, console build, 1 connection) the start took
5,152 bytes of internal RAM, 264,307 free before and 259,155 after, and
25,176 bytes of PSRAM; with the access point up after it, 251,103 bytes of
internal RAM were free. With 8 connections these are not measured.

The Bluetooth LE part of the image, from the linker map (`esp_idf_size`),
ESP-IDF v6.1, built without the IOmcu images. Both builds hold the host,
since the IMU and the Dial start it:

| Build | Application image (bytes) | Of it NimBLE, `libbt.a`, flash (bytes) | Of it the central, `libbleuart.a`, flash (bytes) | Internal RAM the image holds, DIRAM (bytes) | Of it NimBLE (bytes) |
| --- | ---: | ---: | ---: | ---: | ---: |
| default | 3,325,088 | 62,062 | 13,249 | 192,426 | 693 |
| console (`RCBENCH_PANEL_CONSOLE`) | 3,325,872 | 62,102 | 12,419 | 197,880 | 693 |

The console row is measured without the Dial's client (`panel_dial.c`,
`dial_ctl.c`, `dial_stream.c`, `dial_panel.c` and `protocols/dialknob`); with
it, not measured. The Dial's client adds 4,376 bytes of DIRAM, 4,368 of them
.bss, and 23,536 bytes of image to the default build. The power node's
client, its objects alone (`panel_pnode.c`, `pnode_ctl.c`, `pnode_meter.c`,
`wireless_pnode.c` and `protocols/rcnode`), adds 3,869 bytes of DIRAM,
3,861 of them .bss, and 11,748 bytes of image (`esp_idf_size --files`);
its texts and its calls in other files are not counted.
The wireless devices' update, from the linker map of the default build:
`panel_devupd.c` holds 2,008 bytes of DIRAM (1,580 .bss, 428 .data) and
5,050 bytes of code; `upd_dev.c` 566 bytes of .bss and 3,926 of code;
`shared/devupd` 3,540 bytes of code and `protocols/bleota` 446. The panel
image carries neither these devices' images nor the C6's: an update
downloads its device's file into PSRAM ([Screens: Device images](Screens-setup.md#device-images)).
At 0.23.16 the four files are 850,816 (Dial), 646,336 (power node),
642,768 (balance node) and 1,283,616 (C6) bytes. The release build of
the panel at 0.24.2-rc4 with both IOmcu images is 5,889,120 bytes,
2,237,344 (27.5%) under the slot of 8,126,464.
The event queue's 4,096 bytes, the kept DISCONNECTs and the hub are in the
DIRAM figure, outside `libbt.a`. The hub and 5 connections add 3,704 bytes
of DIRAM and 3,570 bytes of `libbleuart.a` to the default build of one
connection; `libbt.a`'s figures are the same with 1 connection and 5.
esp_hosted (157,827 bytes of flash, 1,571 of DIRAM) carries Wi-Fi and
Bluetooth LE together; its Bluetooth LE share is not measured.

The .bss in PSRAM is 2,648,207 bytes in the default build. The build
without Bluetooth LE is not measured at this state.

A radio start that fails logs the step, the error's name and the internal
heap at that moment:

```text
E (…) wifi: esp_wifi_init: ESP_ERR_NO_MEM; internal RAM <n> B free, largest block <n> B
```

The steps are `esp_netif_init`, `esp_event_loop_create_default`, the two
event handlers, the network interface, `esp_wifi_init`,
`esp_wifi_set_mode`, `esp_wifi_set_config`, `esp_wifi_start`,
`httpd_start`, and the creation of the `wifi_ctl`, `wifi_get` and `mdns`
tasks. A network interface ESP-IDF cannot allocate stops the panel with an
assertion inside ESP-IDF instead, and the panel restarts.

The radio task `wifi_ctl` takes 6,912 bytes of internal RAM for its stack
at the first radio start or release check and keeps it until the panel
restarts. This allocation is not reflected in the build's static internal-memory figures below.

FILES' card task `cardjob` takes 6,656 bytes of internal RAM for its stack
and 16,384 bytes of DMA-capable internal RAM for its copy buffer. Both are
taken at FILES' first request, not at start-up, and the panel logs the
internal RAM free before and after:

```text
I (…) rcbench: files: cardjob started; internal RAM <n>B free before, <n>B after
```

Without the RAM the line is `W (…) rcbench: files: no internal RAM for
cardjob` and FILES says `Too little memory: open it on a computer.` The task stays until the
panel restarts, so the `wifi: radio up` figure is lower at every radio
start after FILES' first request. On one panel on 2026-10-29 it fell by
23,456 bytes, from 318,195 to 294,739, between two radio starts with
FILES and the Wi-Fi page's file API used in between: the stack, the
buffer and the task's control block of 108 bytes make 23,148 bytes of it,
and the other 308 bytes are not attributed. The file API takes no
internal RAM ([Screens, The file API](Screens-setup.md#the-file-api)). Its
writes take the body into the same PSRAM and share FILES' card task's
lock, one FreeRTOS mutex taken from the heap at start-up; its bytes are
not measured. Each write logs the internal RAM left free after it, and the
stack the server's task left unused:

```text
I (…) wifi: api: put OK, 1048576B in <t>ms; httpd stack <n>B unused, internal RAM <n>B free
```

The server's stack after a 1MiB write is not measured on a panel.

`firmware/panel/main/psram_bss.lf` places the zero-initialised data (.bss)
of 68 objects in PSRAM (pseudo-static random-access memory): the screens'
state and the card, page, settings and output helpers. The fragment names
each object and the rules it meets. `tools/psram_bss.py` reads the build's
linker map and fails CI when a named object keeps .bss in internal RAM.
Static figures of the P4 build at ESP-IDF v5.5.5 with 30 objects in the
fragment, from `idf.py size`; not repeated on v6.1:

| Item | With the fragment | Without it |
| --- | ---: | ---: |
| .bss in internal RAM (DIRAM) | 30,952 | 243,504 |
| .bss in PSRAM (`.ext_ram.bss`) | 212,552 | 0 |
| internal RAM the image holds: .text, .data and .bss in DIRAM, of 655,360 | 128,624 | 341,176 |
| application image, built without `RCBENCH_IOMCU_BIN` (no IOmcu image carried) | 2,439,488 | 2,439,488 |

All figures are bytes. The column without the fragment adds the PSRAM .bss
to the internal figures; it is not a build of its own. ESP-IDF's own PSRAM entries for lwIP (lightweight
IP stack) and wpa_supplicant use a scheme that only `esp_wifi`'s fragment
defines, which the P4 build does not include; lwIP's 3,774 bytes of .bss
stay in internal RAM.

## Wi-Fi downloads

A card file or the ZIP file is sent from the panel to the browser over one TCP
(transmission control protocol) connection. The page's server answers one
request at a time: a request that arrives during a download waits for its
end. On a home network a download of a 16MiB file ran at 688-757kB/s, the
card read and the radio together, not separated, at a ping average of
14.6ms, and an upload of a 2.56MB image to `/update` at 556-599kB/s. The
panel logged no SDIO (Secure Digital input/output) error and drew 60fps
during the downloads. Factors that limit the transfer rate:

| Link | Setting | Bound |
| --- | --- | --- |
| power save | none while joined to a home network (`esp_wifi_set_ps(WIFI_PS_NONE)`); an access point does not sleep | none |
| send buffer | 11,520 bytes, 8 segments of 1,440 bytes (`CONFIG_LWIP_TCP_SND_BUF_DEFAULT`) | 11,520 bytes per round trip: 1,152,000B/s at a 10ms round trip, 576,000B/s at 20ms |
| card | SDMMC (the SD/MMC host), 4 data lines at 20MHz (`BOARD_SD_FREQ_KHZ`), 10,000,000B/s on the wire | not measured |
| radio | the ESP32-C6 over SDIO, 4 data lines at 40MHz (`BOARD_C6_FREQ_KHZ`), 20,000,000B/s on the wire, on the SDMMC host the card uses | not measured |
| processor | the server's task at priority 1 on core 0, beside the UI (user interface) loop at priority 1 | not measured |

ESP-IDF's default power save, `WIFI_PS_MIN_MODEM`, wakes the radio for
each DTIM (delivery traffic indication message) beacon only. The access
point holds the frames for the panel until then, TCP's acknowledgements
among them, so each send buffer waits up to one DTIM period: 102.4ms at
the common beacon interval and a DTIM period of 1, 307.2ms at a DTIM
period of 3. With ESP-IDF's default send buffer of 5,760 bytes, that is
18,750 to 56,250B/s. Without power save the radio draws more current
while it runs; how much more on the panel is not measured.

The page's piece buffer, 4,096 bytes, is in PSRAM. ESP-IDF v6.1 reads a
piece into it by DMA (direct memory access) when the buffer is aligned to a
cache line, and through a buffer of its own otherwise; which of the two the
page's buffer takes is not measured. At the measured 14.6ms round trip the
send buffer bounds a download at 789kB/s (11,520 bytes a round trip,
derived), above the measured 688-757kB/s. While a download runs, the
server's task takes processor time from the UI loop; the panel drew 60fps
during the measured downloads.

A download ends early, and the connection is reset, when

- the receiver closes the connection: seen within 250ms
  (`WA_SEND_SLICE_MS`, `shared/webaccess/include/wa_send.h`);
- the connection fails;
- the receiver takes nothing for 30s (`WA_SEND_QUIET_MS`);
- the radio goes off: within 250ms;
- the card read fails, or the file is not the size the response announced.

The browser then has fewer bytes than announced and reports the download
as failed. The reset frees the bytes still queued for the connection at
once (`CONFIG_LWIP_SO_LINGER`); the server takes the next request. The
console logs each file:

```text
I (…) wifi: file: sent, 16777216 of 16777216 B read in <n> ms
W (…) wifi: file: receiver gone, <n> of 16777216 B read in <n> ms
```

Other termination messages are `nothing taken for 30 s`, `radio going off` and
`card read failed`.

### Measuring a download

On a computer on the same home network as the panel, with `curl` and, on
Linux, `iw`:

1. Copy a file of 16,777,216 bytes to the card's root:
   `head -c 16777216 /dev/urandom > RATE16M.BIN`.
2. Open WI-FI on the panel, join the home network and switch the access
   code off. `<panel>` below is the address WI-FI shows.
3. Note the computer's own link and switch its power save off:
   `iw dev wlan0 link`, `iw dev wlan0 get power_save`,
   `sudo iw dev wlan0 set power_save off`. Note the round trip:
   `ping -c 20 <panel>`.
4. The rate, 3 times:
   `curl -s -o /dev/null --max-time 600 -w '%{http_code} %{size_download} B %{time_total} s %{speed_download} B/s\n' http://<panel>/card/RATE16M.BIN`.
   Each run answers `200 16777216 B`, and the console logs
   `file: sent, 16777216 of 16777216 B read in <n> ms`.
5. A download broken off part way, and the next request:
   `curl -s -o /dev/null --max-time 5 http://<panel>/card/RATE16M.BIN; curl -s -o /dev/null -w '%{http_code} %{time_total} s\n' --max-time 10 http://<panel>/`.
   The second answers `200`; the console logs `file: receiver gone`.
6. A receiver that stops reading: a connection that asks for the file and
   then reads nothing,
   `python3 -c 'import socket,time; s=socket.create_connection(("<panel>",80)); s.sendall(b"GET /card/RATE16M.BIN HTTP/1.1\r\nHost: p\r\n\r\n"); time.sleep(60)' &`,
   then after 35s
   `curl -s -o /dev/null -w '%{http_code} %{time_total} s\n' --max-time 10 http://<panel>/`.
   The console logs `file: nothing taken for 30 s`; the request
   answers `200`.

## The SD card's file system

The panel reads FAT12, FAT16, FAT32 and exFAT (extended File Allocation
Table) through FatFs, the file system library in ESP-IDF. ESP-IDF v6.1
builds FatFs without exFAT, and no Kconfig option turns it on. The panel
build takes a copy of ESP-IDF's `fatfs` component with `FF_FS_EXFAT` set to
1 (`firmware/panel/fatfs_exfat.cmake`), and `storage_list.c` stops a build
whose FatFs has no exFAT. Long file names stay as `sdkconfig.defaults` sets
them: on, 255 characters, the working buffer on the heap.

The following exFAT costs come from a P4 build with ESP-IDF v5.5.5; the
measurement has not been repeated on v6.1. The comparison uses the same
source tree with the `fatfs_exfat.cmake` include and build check removed.
Both builds omit `RCBENCH_IOMCU_BIN`:

| Item | Without exFAT | With exFAT | Where |
| --- | ---: | ---: | --- |
| application image | 2,425,520 | 2,434,880 | flash, `ota_0` holds 8,126,464 |
| internal RAM the image holds: .text, .data and .bss in DIRAM, from `idf.py size` | 128,576 | 128,576 | internal |
| the mount's context: `FATFS`, 4 open files (`FIL`) and ESP-IDF's VFS (virtual file system) state | 25,376 | 25,560 | heap, PSRAM first |
| the long name working buffer, held for one FatFs call | 512 | 1,120 | heap, PSRAM first |
| one directory walk's buffer (`storage_walk()`) | 328 | 368 | heap, internal |
| `FILINFO`, one entry as FatFs reads it, in `storage_stat()`'s buffer beside the path, for one call | 280 | 288 | heap, internal |

All figures are bytes. The heap rows are `sizeof()` values read with GDB
from the two builds; the heap at run time is not measured. FatFs puts its
long name buffer on the heap, not on the calling task's stack.

A file's size is 64-bit from FatFs to the screen. stat() through the VFS
gives a size in `st_size`, an `off_t` of 32 bits on the panel, so every
size the panel uses comes from FatFs's `f_stat()` or `f_readdir()`
instead.

`FF_LBA64` (64-bit sector numbers) stays 0. It is needed for a card
partitioned GPT (GUID Partition Table; GUID: globally unique identifier) and for a volume over 2TiB. With
it the P4 image grows by a further 5,056 bytes, `FATFS` from 4,160 to 4,184
bytes and `FIL` from 4,176 to 4,192 bytes.
