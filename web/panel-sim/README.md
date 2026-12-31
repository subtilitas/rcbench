# web/panel-sim

The panel's screens in a browser. The UI (user interface) C code of the panel
is compiled to WebAssembly with Emscripten and draws its 1024 x 600 frame to a
canvas. A pointer on the canvas is a finger on the panel's glass. The page
runs the panel as a panel without an IOmcu: the link never comes up, the
numbers are the panel's own simulation, and its watermark covers every
screen.

| File | Content |
|---|---|
| `sim_main.c` | The render loop: the start-up's splash, the touch, the commands, the band, the frame as RGBA (red, green, blue, alpha). In place of `panel_boot.c`, `panel_frame.c` and `panel_render.c`. |
| `sim_bench.c` | The control task's part that runs without an IOmcu: STOP and its 2s reset, the arming policy, the output bank, the SERVO screen's link and the bench model, every 5ms. In place of `panel_control.c`, `panel_arm.c` and `panel_stop.c`. |
| `build.sh` | The build: the sources of `tools/ui_sources.py`, the modules `sim_bench.c` runs, the two files above. |
| `index.html` | The page: the canvas, the pointer events, one frame per animation frame. |

## Build and run

```bash
web/panel-sim/build.sh                  # writes web/panel-sim/out
cd web/panel-sim/out
python3 -m http.server 8765 --bind 127.0.0.1
```

Then open `http://127.0.0.1:8765/`. The build needs `emcc` on the path or an
emsdk at `$EMSDK` or `~/tools/emsdk`, and `uv` or `python3`. A page opened
from `file://` does not load: the browser refuses `sim.wasm` there.

The compiler flags are those of `tools/render_ui.py`: `-O2`,
`-ffp-contract=off` and `RCBENCH_TOUCH_INJECTOR`. The page targets Chrome 85,
Firefox 79, Safari 15 and newer, the oldest versions this Emscripten builds
for. It loads `sim.js` and `sim.wasm` from its own folder and nothing else. It
sets no cookie and stores nothing.

## What the page runs

| Part | As on the panel |
|---|---|
| Splash | The steps of a panel whose CAN (Controller Area Network) link did not open, with no card and no settings store: STORAGE, SETTINGS, LINK and IOMCU warn. |
| Settings | The defaults, on every load. Demo mode is off. |
| STOP | Applied at the press, as `control_pump()` applies it. The router's own STOP is the backstop. |
| STOP reset | The 2s hold on STOP, through `stop_latch.c` with the link down. |
| ARM | The 2s hold, through `cmd_judge.c`, `arming.c` and `servo_link.c`. An ARM while a STOP stands is refused with the panel's alert. |
| Bench numbers | `telemetry_sim.c` every 50ms at throttle 0. |
| Timing | Control passes every 5ms of the page's clock, caught up at each frame, 250ms at most. |

## Current limitations

- Reachable by taps: the splash, the menu, the SERVO hub and its function
  screens. The menu's other screens open and draw. Their commands go
  nowhere: MOTOR & ESC, SUPPLY, RECEIVER and the programmers do not arm or
  switch on. MOTOR & ESC shows `---` for its readings: the model's numbers
  do not reach that screen.
- No servo moves. Without an IOmcu the panel's servo link drops positions,
  as on a panel without one: MEASURED and CURRENT show `---`.
- One language (English) and the dark theme. A setting changed on SETUP
  lasts until the page reloads.
- The touch stream never loses an event, so the loss rules of
  `touch_loss.c` never act.
- Frame time measured only in Node.js, not in a browser.
