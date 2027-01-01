# web/panel-sim

The web page "Try RCbench in the browser", served at `/rcbench/panel-sim/` on
the repository's GitHub Pages site. The UI (user interface) C code of the panel
is compiled to WebAssembly with Emscripten and draws its 1024 x 600 frame to a
canvas. A pointer on the canvas is a finger on the panel's glass. The page
opens an example bench; one button shows the panel alone, with nothing
connected. No IOmcu runs behind either: the numbers are the panel's own
simulation. The chip SIM in the panel's header and the text beside the picture
say so.

| File | Content |
|---|---|
| `sim_main.c`, `sim_main.h` | The render loop: the splash, the touch, the commands, the band, the frame as RGBA (red, green, blue, alpha), the functions the page calls. In place of `panel_boot.c`, `panel_frame.c` and `panel_render.c`. |
| `sim_bench.c` | The control task's part that runs without an IOmcu: STOP and its 2s reset, the arming policy, the output bank, the SERVO screen's link and the bench model, every 5ms. In place of `panel_control.c`, `panel_arm.c` and `panel_stop.c`. |
| `sim_supply.c` | The panel's supply model on a servo-like load: SUPPLY's output, the trips, the servo rail's CURRENT. In place of `panel_supply.c`. |
| `sim_example.c`, `sim_iomcu.c` | The example bench: what the screens are shown of an IOmcu that answers with nothing connected, its outputs, a servo node and a PD mini. |
| `sim_card.c`, `sim_plane.c` | The card: FILES, LOGS, SETUP > SD CARD's settings backup and PLANE. The panel alone has an empty slot. |
| `sim_real.c` | What needs a real RCbench: the requests the page cannot answer, counted for the line beside the panel. |
| `sim_routes.c` | The address of each screen. |
| `sim_scroll.c`, `sim_scroll_logs.c`, `sim_scroll_files.c` | The mouse wheel: the list under the pointer moves, and nothing is pressed. |
| `build.sh` | The build: the sources of `tools/ui_sources.py`, the modules the files above run, the files above. It fetches emsdk 7.0.5 itself or takes one, and checks the version. |
| `index.html` | The page: the canvas, the pointer events, the switches, the list of screens, the line for what needs a real RCbench. `tools/gen_web_tokens.py` writes its colors, `tools/web_nav.py` its links to the other pages. |
| `e2e/`, `playwright.config.ts` | The browser test, in English at 1280 x 800px and in German at 360 x 740px. |
| `tools/size.ts` | The size budget: `index.html` 30,000B, all files 3,600,000B. |
| `pages-job.yml.example` | A proposal for `.github/workflows/pages.yml`: the job that builds the page and publishes it under `panel-sim/`. Not run by GitHub. |

## Build and run

```bash
web/panel-sim/build.sh --fetch-emsdk ~/emsdk   # from a clean checkout
web/panel-sim/build.sh --emsdk ~/tools/emsdk   # an emsdk with 7.0.5 active
web/panel-sim/build.sh                         # emcc on PATH, $EMSDK or ~/tools/emsdk
cd web/panel-sim/out
python3 -m http.server 8765 --bind 127.0.0.1
```

Then open `http://127.0.0.1:8765/`. The page is built with Emscripten 7.0.5.
`--fetch-emsdk DIR` clones emsdk at tag 7.0.5 into DIR and installs SDK 7.0.5
there, 1.6GB; a second run finds it and downloads nothing. Every way
checks that `emcc` reports 7.0.5, stops with exit code 1 when it does not, and
prints which emsdk it took. An optional last argument names the output folder.
The build also needs `uv` or `python3`, and `git` for `--fetch-emsdk`. Nothing
has to be generated first. A page opened from `file://` does not load: the
browser refuses `sim.wasm` there.

`out/` holds `index.html` (21kB), `sim.js` (11kB) and `sim.wasm` (3.1MB, 1.2MB
with gzip). The 618 sources compile in 10s on 48 cores; `--fetch-emsdk` into an
empty folder takes 17s more at the download rate of that machine.

```bash
npm ci
npx playwright install chromium
npm run typecheck
npm run size
npm run e2e        # port 4176, E2E_PORT names another
```

The browser test opens every address of the list, holds ARM for 2s, presses
STOP, turns the wheel, switches the language and turns the phone. The host suite
`test/host/test_panel_sim.c` runs the C files on a clock of its own, in the
ordinary and in the sanitizer job. The job `panel-sim` of `pages.yml` builds,
tests and keeps the page; the deploy publishes it when every web job passed.

The compiler flags are those of `tools/render_ui.py`: `-O2`,
`-ffp-contract=off` and `RCBENCH_TOUCH_INJECTOR`. The page targets Chrome 85,
Firefox 79, Safari 15 and newer, the oldest versions this Emscripten builds
for. It loads `sim.js` and `sim.wasm` from its own folder and nothing else.
Its icon is the repository's, inline. It sets no cookie and stores nothing.

## Layout

The canvas keeps 1024:600 and fits the window at every size: beside the
switches when the window is wider than high, above them otherwise. It fits
again on every resize, turn of a phone and change of the visual viewport, and
when the page is first opened upright. The title and its sentence stand over
the panel in a tall window and at the top of the switches in a wide one. The line that names the values as
calculated is part of the title block: it stands in the window at every size. The sizes come from the root element's
`clientWidth` and `clientHeight`, which keep a phone's width while a wider
canvas overflows it, and the canvas has a CSS `max-width` of 100%. The browser
test holds the panel inside the window, without a sideways scroll, at
1280 x 800, 740 x 360, 360 x 740 and 320 x 568px. The layout on a real phone is
not measured.

## Address

| Part | Example | Effect |
|---|---|---|
| `lang` | `?lang=de` | German; `en` English. Without it, the browser's first language: German for one that starts with `de`, else English. The DE and EN switch and SETUP > PANEL change it. |
| `mode` | `?mode=panel` | The panel with nothing connected. Without it, or with any other value, the example bench. A switch of mode loads the page again. |
| `perf` | `?perf=1` | The frame time under the panel, a mean of 60 frames. |
| `#` | `#servo/live` | The screen of that name at once, without the splash; an address without one starts on the splash. The address follows the screen on top. The page lists the screens under Screens, by the names their tiles carry, grouped as the menu groups them. Any other name leads to the menu, or leaves the screen on top as it is. |

The names: `menu`, `motor`, `servo`, `servo/plane`, `servo/live`,
`servo/sweep`, `servo/test`, `servo/limit-run`, `servo/rudder`,
`servo/rudder-auto`, `servo/kst`, `servo/hitec`, `servo/node`, `supply`,
`logs`, `logs/files`, `receiver`, `balance`, `setup`, `setup/panel`,
`setup/sensors`, `setup/outputs`, `setup/sd-card`, `setup/wifi`,
`setup/wireless`, `setup/updates`, `setup/iomcu`, `setup/layout`,
`setup/about`. The screens the panel opens for its own reasons (the bus
fault, an update's progress, the questions at start) have none.

## What the page runs

| Part | As on the panel |
|---|---|
| Splash | Panel only: the steps of a panel whose CAN (Controller Area Network) link did not open, with no card; STORAGE, LINK and IOMCU warn. Example: the card, the link and the IOmcu answer. |
| Settings | The defaults, on every load. SAVE keeps a change until the page loads again. SETUP > PANEL > Demo mode starts ON, where the firmware's default is OFF: no watermark. OFF draws it. |
| SIM | The chip in the header of every screen that has a header; the splash has none. |
| Touch | Up to 5 contacts. A queue of 64 events a frame; on a full one the oldest goes and every gesture is dropped, as on the panel. A window that loses the focus lifts every contact. |
| Mouse wheel | The panel has none. A turn of the wheel, or two fingers on a trackpad, moves the settings list, the FILES pane, the text viewer, the LOGS list, the comparison's choice list or ABOUT under the pointer, and turns the open guide a page, one in 300ms at most. It sets the list's scroll and is no touch on the list, so no value changes. Where the panel has nothing to scroll, the text beside or under the panel scrolls. |
| STOP | Applied at the press, as `control_pump()` applies it, behind a full queue as well. The router's own STOP is the backstop. Every stop switches the supply's output off. |
| STOP reset | The 2s hold on STOP, through `stop_latch.c` with the link down. |
| ARM | The 2s hold, through `cmd_judge.c`, `arming.c` and `servo_link.c`. An ARM while a STOP stands is refused with the panel's alert. |
| Supply | The panel's model (`supply_sim_t`): 6.0Ω with a 1.4A burst for 0.6s every 3s. An ON is judged by `cmd_on_judge()`; a step every 50ms; the trips. A trip is an error: it switches the output off and an ARMED bench to SAFE. A change of the PD (USB Power Delivery) mini in SETUP switches the output off. In the example, the example servo's load in its place. |
| Bench numbers | `telemetry_sim.c` every 50ms at throttle 0. |
| Timing | Control passes every 5ms of the page's clock, caught up at each frame, 250ms at most. |

## What needs a real RCbench

A line beside the panel says "This needs a real RCbench." ("Das geht nur mit
einer echten RCbench.") for 6s after each try of:

- the 2s hold of ARM on SWEEP and of ARM + START on LIMIT RUN;
- a TEST or LIMIT RUN run's files for the card;
- MOTOR & ESC's ARM, which is refused back to the screen
  (`motor_screen_arm_refused()`), as the panel's bench refuses one;
- a request or a command of SERVO NODE; its OFFs say nothing;
- a command of KST or HITEC; ABORT and CLOSE say nothing.

The requests are taken where the panel's firmware takes them, so the screens
see them leave. The panel's drawing is the panel's.

## Example bench

The devices and their values are examples, and the page says so beside the
panel. ARM, STOP and the supply under them run as described above.

| Device | From |
|---|---|
| IOmcu | Its capabilities as `render_screen.c` poses the menu: every output, the receiver, the pack's sense. It answers with nothing connected: KST and HITEC idle with their ports in PWM (`render_srvn_bus.c`), RECEIVER hears no S.BUS frame, its pass-through OFF, IOMCU runs the normal image (`render_iomcu.c`). Its PROG page reads J1-1 to J1-4 as programming ports in SERVO PWM and takes SERVO's TARGET: PORT > J1-1 PROG-PORT on KST or HITEC brings their CONNECT step. |
| rbmod carrier V2 | `pose_carrier_views()`: SERVO PWM on GPIO 2 and 4, DSHOT300 on GPIO 1. SERVO drives J2-2, MOTOR & ESC's throttle is J2-1. |
| PD mini | On TX GPIO 7 and RX GPIO 6, with the caps of an input of 14.95V: 1.0 to 14.2V, 0.05 to 3.00A. Its readings are the panel's supply model with the example servo as the load. |
| Example servo | The load on the PD mini, ARMED from LIVE: 0.12A at rest, 0.55A more while the horn travels at 333 degrees a second, falling off with 0.08s once it stands; the voltage drops over 0.05Ω. No current limit is reached. |
| INA3221 | At 0x40, the carrier's: the servo rail's meter. A 50ms window of the PD mini's output. |
| Servo node | `render_srvn.c`'s node, bound, SAFE, its rail off, a window every 50ms. |
| Card | `render_files.c`'s folders. `BENCH/LOGS/MOTOR001.CSV` is a 16s run of the bench model; the other files hold the fake card's pattern. PLANE holds `render_plane.c`'s glider DISCUS 3m on the servo node. SD CARD's backup finds the card; no clock is set, so it writes nothing. |

## Current limitations

- MEASURED shows `---`: the panel has no servo model, and nothing reads an
  angle.
- No IOmcu runs behind the example: its screens are told it answers. The
  commands of RECEIVER and the PROG 5V box go nowhere and raise no line.
  MOTOR & ESC shows `---` for its readings.
- SWEEP's button stays dim: no IOmcu offers the sweep.
- TEST runs its steps on the example servo. Its report is never written:
  the result reads WRITING REPORT, and the next TEST or LIMIT RUN is refused
  with REPORT STILL BEING WRITTEN until the page loads again.
- LIMIT RUN in the example ends after its start with PD MINI's read-back
  failure, "NO ANSWER IN 1000ms. CHECK THE CAN CABLE": the line beside the
  panel names the cause.
- The example starts with SERVO's target on J2-2: KST and HITEC read NO PROG
  PORT SET until J1-1 is picked. With J1-1 as the target, LIVE waits for a
  PROG 5V reading that the example does not give.
- No power node, angle node or Dial is bound in the example.
- Two parts of the panel's loss rules (`touch_loss.c`) have no counterpart: the
  driver's own queue, and the watch on an ARM not yet drawn.
- A list that turns by its keys alone, such as the makers and models of
  MOTOR & ESC's PROGRAM pages, takes no wheel.
- Screen rotation and Dim after change nothing.
- `?perf=1` shows the frame time of the device at hand; no figure is recorded
  here.
