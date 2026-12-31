# web/panel-sim

The panel's screens in a browser. The UI (user interface) C code of the panel
is compiled to WebAssembly with Emscripten and draws its 1024 x 600 frame to a
canvas. A pointer on the canvas is a finger on the panel's glass. The page
runs the panel as a panel without an IOmcu: the link never comes up, the
numbers are the panel's own simulation, and its watermark covers every
screen.

| File | Content |
|---|---|
| `sim_main.c`, `sim_main.h` | The render loop: the splash, the touch, the commands, the band, the frame as RGBA (red, green, blue, alpha), the functions the page calls. In place of `panel_boot.c`, `panel_frame.c` and `panel_render.c`. |
| `sim_bench.c` | The control task's part that runs without an IOmcu: STOP and its 2s reset, the arming policy, the output bank, the SERVO screen's link and the bench model, every 5ms. In place of `panel_control.c`, `panel_arm.c` and `panel_stop.c`. |
| `sim_supply.c` | The panel's supply model on a servo-like load: SUPPLY's output, the trips, the servo rail's CURRENT. In place of `panel_supply.c`. |
| `sim_example.c`, `sim_iomcu.c` | The example bench: what the screens are shown of an IOmcu that answers with nothing connected, its outputs, a servo node and a PD mini. |
| `sim_card.c`, `sim_plane.c` | The card: FILES, LOGS, SETUP > SD CARD's settings backup and PLANE. Without the example the slot is empty. |
| `sim_real.c` | What needs a real RCbench: the requests the page cannot answer, counted for the line beside the panel. |
| `sim_routes.c` | The address of each screen. |
| `build.sh` | The build: the sources of `tools/ui_sources.py`, the modules the files above run, the files above. It fetches emsdk 7.0.5 itself or takes one, and checks the version. |
| `index.html` | The page: the canvas, the pointer events, the switches, the list of screens, the line for what needs a real RCbench. |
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
there, about 1.6GB; a second run finds it and downloads nothing. Every way
checks that `emcc` reports 7.0.5, stops with exit code 1 when it does not, and
prints which emsdk it took. An optional last argument names the output folder.
The build also needs `uv` or `python3`, and `git` for `--fetch-emsdk`. Nothing
has to be generated first. A page opened from `file://` does not load: the
browser refuses `sim.wasm` there.

The compiler flags are those of `tools/render_ui.py`: `-O2`,
`-ffp-contract=off` and `RCBENCH_TOUCH_INJECTOR`. The page targets Chrome 85,
Firefox 79, Safari 15 and newer, the oldest versions this Emscripten builds
for. It loads `sim.js` and `sim.wasm` from its own folder and nothing else.
Its icon is the repository's, inline. It sets no cookie and stores nothing.

## Layout

The canvas keeps 1024:600 and fits the window at every size: beside the
switches when the window is wider than high, above them otherwise. It fits
again on every resize, turn of a phone and change of the visual viewport, and
when the page is first opened upright. The sizes come from the root element's
`clientWidth` and `clientHeight`, which keep a phone's width while a wider
canvas overflows it, and the canvas has a CSS `max-width` of 100%. Checked
headless in Chromium 131 at 360 x 740, 740 x 360, 390 x 844, 844 x 390,
320 x 568, 1024 x 600 and 1280 x 800px, desktop and mobile emulation, opened
both ways: the canvas ends inside the window, and the page has no sideways
scroll. Not checked on a real phone.

## Address

| Part | Example | Effect |
|---|---|---|
| `lang` | `?lang=de` | German; `en` English. Without it, the browser's first language: German for one that starts with `de`, else English. The DE and EN switch and SETUP > PANEL change it. |
| `mode` | `?mode=example` | The example bench. Without it, the panel with nothing connected. A switch of mode loads the page again. |
| `perf` | `?perf=1` | The frame time under the panel, a mean of 60 frames. |
| `#` | `#servo/live` | The screen of that name at once, without the splash; an address without one starts on the splash. The address follows the screen on top. The page lists the screens under Screens, by the names their tiles carry, grouped as the menu groups them. |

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
| Splash | Panel only: the steps of a panel whose CAN (Controller Area Network) link did not open, with no card; STORAGE, SETTINGS, LINK and IOMCU warn. Example: the card, the link and the IOmcu answer. SETTINGS warns: there is no settings store. |
| Settings | The defaults, on every load. Demo mode is off. |
| STOP | Applied at the press, as `control_pump()` applies it. The router's own STOP is the backstop. Every stop switches the supply's output off. |
| STOP reset | The 2s hold on STOP, through `stop_latch.c` with the link down. |
| ARM | The 2s hold, through `cmd_judge.c`, `arming.c` and `servo_link.c`. An ARM while a STOP stands is refused with the panel's alert. |
| Supply | The panel's model (`supply_sim_t`): 6.0Ω with a 1.4A burst for 0.6s every 3s. An ON is judged by `cmd_on_judge()`; a step every 50ms; the trips. In the example, the example servo's load in its place. |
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
panel. The bench under them is the one without an IOmcu above: ARM, STOP and
the supply run as there.

| Device | From |
|---|---|
| IOmcu | Its capabilities as `render_screen.c` poses the menu: every output, the receiver, the pack's sense. It answers with nothing connected: KST and HITEC idle with their ports in PWM (`render_srvn_bus.c`), RECEIVER hears no S.BUS frame, its pass-through OFF, IOMCU runs the normal image (`render_iomcu.c`). Its PROG page reads J1-1 to J1-4 as programming ports in SERVO PWM and takes SERVO's TARGET: PORT > J1-1 PROG-PORT on KST or HITEC brings their CONNECT step. |
| rbmod carrier V2 | `pose_carrier_views()`: SERVO PWM on GPIO 2 and 4, DSHOT300 on GPIO 1. SERVO drives J2-2, MOTOR & ESC's throttle is J2-1. |
| PD mini | On TX GPIO 7 and RX GPIO 6. Its readings are the panel's supply model with the example servo as the load. |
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
- The touch stream never loses an event, so the loss rules of
  `touch_loss.c` never act.
- Frame time measured only in Node.js, not in a browser.
