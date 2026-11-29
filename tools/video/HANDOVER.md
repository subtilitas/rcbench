# Video tooling: handover

State of the video work on branch `claude/new-session-7wgr7m` as of
2026-11-13. The branch holds `ccr-4bc6238f-kl3k21` merged into `main`.
[README.md](README.md) is the reference for the tool; this page holds what
a new session needs beyond it.

## Start here

1. Read this page, then [README.md](README.md).
2. `rbmod-rework` is rendered once and waits for the owner's review
   ([below](#the-rbmod-rework-video)).
3. No pull request is open.
4. `rcbench-video-handover.zip`, sent to the owner on 2026-11-13, holds
   this page, the sources of the tool as plain files, a git bundle of
   the branch, `kst-rbmod.mp4`, the Bach version of the feature tour,
   the thumbnail, the owner's STEP archive and the converted model. The
   Pachelbel version was sent beside it as a file of its own: an upload
   takes 400MiB at most. Neither holds the speech model or
   `node_modules/`.

## What exists

| Item | State |
| --- | --- |
| `tools/make_video.py`, `tools/video/player/` | renders a storyboard into an MP4 of 1920 x 1080 at 30 frames per second |
| `tools/video_audio.py` | sound track: music bed, event sounds, record brake at freezes, ducking under the narrator |
| `tools/video_voice.py` | narration with the Kokoro model, steps stretched to their sentences |
| `tools/video_cad.py`, `player/case_cad.js` | the case from its STEP assembly, 12 movable components |
| `storyboards/kst-rbmod.json` | programming a KST servo on the rbmod carrier in 8 steps, 29 screen steps, narrated; 169.4s as written; rendered with its narration, 248.87s; not seen by the owner. The file `kst-rbmod.mp4` of 2026-11-13 shows the 100.4s form without narration and with an ENABLE WRITE page the panel no longer has |
| `storyboards/features.json` | feature tour, 755.92s, approved by the owner on 2026-11-13 |
| `tools/video_board.py`, `player/board.js` | a KiCad board drawn flat, with a net lit up, a cut, a wire and a part across two pads |
| `storyboards/rbmod-rework.json` | the rev 1 rework in 4 steps, 83s, no narration |
| `storyboards/rbmod-build.json` | the build of a rev 1 carrier and the panel's wiring in 13 steps, 347.32s, narrated in the voice of `features`, bed `pachelbel-canon` at half level |
| `storyboards/dial.json` | the M5Stack Dial going into its printed base and coming into use in 7 steps, 295.69s, narrated, bed `pachelbel-canon` at half level; `dial_base` puts the Dial into its printed hand-held base, and step 1 assembles it |
| `player/mini3d.js`, `boards/minircbench-wiring.json` | the `mini` model and the wiring drawing of the MiniRcBench; its storyboards `minircbench-build` and `minircbench-features` and their stills are in the MiniRcBench repository under `docs/video/` and render here by path; `tools/video_cad.py --parts` converts its assembly |
| `storyboards/rbmod-first-program.json`, `player/part3d.js`, `player/windows.js`, `web/capture.js` | first programming of a bench with the rbmod carrier in 6 chapters, 321.22s, narrated, bed `pachelbel-canon` at half level; STEP models of the panel, the carrier and the RP2350-CAN, captures of the releases page and of the ESP Web Tool, a drawn Windows desktop for the drive RP2350 |
| `storyboards/auto-rudder.json`, `player/rudder3d.js`, `test/host/video_rauto.c` | setting a rudder's end points with RUDDER AUTO in 4 steps, 300.77s, narrated, bed `pachelbel-canon` at half level; the wing slice, the IMU on Gecko Tape, the Dial in its base and the cased bench in one 3D scene, the display and the flap following one run of the host suites' rig |
| `storyboards/hitec-rbmod.json` | programming a Hitec D series servo on the rbmod carrier in 8 steps, 46 screen steps; rendered with its narration, 310.07s; not heard and not seen by the owner |
| `storyboards/origin.json` | the project's origin in 7 chapters; rendered with its narration, 474.90s; not heard and not seen by the owner |
| `storyboards/stop.json` | STOP as an emergency stop in 4 steps, 12 screen steps, each touch on STOP as press and release, and the red stop button pressed and released in a case scene; 113.9s as written, 131.53s rendered with the narration; not heard and not seen by the owner in this form |
| `storyboards/wurstblinker.json` | the Wurstblinker node and the kinetic Wurstblinker, 4 chapters, with a dog that jumps below the first node on its mast, the sausage's bounce off a traffic light and the kinetic node again for approval, beta test and Senfglas update; 115.34s as written; rendered in Blender by `blender/wurstblinker/` with its narration, 115.34s, 3460 frames, on 2026-11-26 from 0d7bac3c2 with Senfglas spoken as /zˈɛnfɡlɑs/; the owner saw its stills and chose that pronunciation |
| `tools/make_thumb.py`, the `thumb` block of 14 storyboards | a thumbnail per video, 1280 x 720; the look is approved by the owner on drafts of 2026-11-27, the 14 files as the tool writes them are not seen by the owner |
| `tools/video_scope.py`, `player/scope.js`, `plots/hitec-precharge.json` | the `scope` scene: plots and a circuit from a figure; the figure of the D series signal wire is simulated with ngspice 42 |
| `storyboards/hitec-precharge.json` | precharge and sample on an RP2350 pin in 6 steps, narrated in the voice of `features`, bed `pachelbel-canon` at half level; 348.67s, 10,460 frames, rendered on 2026-11-22 from 1547c7dca with Blender 5.3.0 for its 910 3D frames (EEVEE on 7 MI50 cards, 114s) and the browser player for its 2D layer (596s). Owner, 2026-11-22, in 3 rounds: the video is abstract. It shows the technique and the solution: no pull-up is possible because several protocols share the pin. It names no servo maker and not rcbench, and it keeps the graphs and the measurements. The script before it, with the servo and rcbench named, was rendered at 361.63s from dac65c733; the first, with the panel's screens, at 339.20s from 2b5940f3a. It opens with 1 `part` scene, `rp2350_can`; the 6 `scope` scenes that follow have no 3D layer, and the sixth step draws the 3 captures of `testbench/captures/hitec32` (branch `inbox/hitec32-captures`) |
| `tools/video_tap.py`, `plots/phase-tap.json`, `storyboards/phase-tap.json` | ESC STICK programming from the phase tap in 7 steps, narrated in the voice of `features`, bed `bach-cello` at half level; 354.27s (10,628 frames) as rendered. Its tour shows the FlyDragon's own RUN and DONE (`motor-stick-flydragon-run`, `-done`). Its 4 `part` scenes are `rbmod_v2`, `rp2350_can`, `esc_motor_set` (the FlyDragon Lite 40A and a T-Motor AT2814 lead to lead, tags from the point table of `hardware/mechanical/ESC_MOTOR.md`) and `motor_simulator`. No capture: the owner chose the simulation and the documented figures (2026-11-22). Owner, 2026-11-22: the ESC is powered from the bench's XT60; the throttle signal comes from a programming port, as PWM or DShot; no servo is on the servo pins during a tap run, because they carry the ESC's voltage; a video that puts an ESC's signal lead on a port always says to take the red wire out of the plug |
| `test/tools/test_video_tap.py` | 7 cases; the lead's model, the detector on a group, the figure |
| `test/tools/test_make_video.py`, `test/tools/test_video_scope.py` | 52 and 15 cases; the storyboard check, the script, the freezes, the phonemes and the trim of the narration, the figure, the scope scene |

No pull request is open. CI has not been looked at for this branch.

## Files that are not in the tree

| File | Size | Source | Goes to |
| --- | --- | --- | --- |
| `rcbench_case.stp` | 65MB | the owner's CAD export | any path; input of `tools/video_cad.py` |
| `case.glb` | 35MB | `python3 tools/video_cad.py rcbench_case.stp`, 54s | `tools/video/cad/` |
| `rbmod.kicad_pcb` of rev 1 | 251kB | repository `subtilitas/kicad`, `projects/rcbench/rcbench_modular/rbmod/rbmod-backups/rbmod-2026-10-25_215831.zip` | any path; input of `tools/video_board.py` |
| `rbmod-rev1.json` | 40kB | `python3 tools/video_board.py rbmod.kicad_pcb -o tools/video/cad/rbmod-rev1.json` | `tools/video/cad/` |
| `m5dial.glb` | 0.9MB | `python3 tools/video_cad.py --solids hardware/mechanical/models/parts/m5dial.step -o tools/video/cad/m5dial.glb`, 10s | `tools/video/cad/` |
| `kokoro-v1.0.onnx`, `voices-v1.0.bin` | 354MB | github.com/thewh1teagle/kokoro-onnx, release `model-files-v1.0` | `tools/video/tts/` |
| `node_modules/` | | `npm install` in `tools/video/` | `tools/video/` |

Python packages: `pillow numpy kokoro-onnx misaki==0.9.4 spacy num2words espeakng-loader phonemizer piper-tts cadquery-ocp==8.0.1.1.0`, and `en_core_web_sm` 3.8.0 from
github.com/explosion/spacy-models for spacy. misaki goes in without its `en` extra, which pulls in PyTorch.
Node needs `playwright` with its Chromium. ffmpeg and a C compiler are
needed.

## Rendering

```sh
python3 tools/make_video.py features --jobs 12 --keep build/video/parts \
    --music bach-prelude,pachelbel-canon
```

| Machine | Jobs | Time for `features` |
| --- | --- | --- |
| cloud container, 4 cores | 3 | about 60 min |
| the owner's server, 48 cores | 12 | 43 min |

- The capture is the slow part; the 3D opening is its slowest section.
- `--keep` names the parts of each scene by a hash of what its frames
  show: the scene, its start, the video's length, the steps before it,
  its board and the player's files. A change to one scene that leaves
  every length as it was captures that scene alone. A change to the
  player captures everything; a change to sound alone captures nothing.
- A narration change alters step lengths. To keep the picture, set the
  changed step's `dur` to its length before the change, as the
  signal-wire step of `features` does (18.65).
- `RCBENCH_VIDEO_GL` selects a GPU renderer. On the server's MI50 cards
  its pixels differ from SwiftShader's by 0.031 of 255 on average on
  the Dial video. `rbmod-first-program` takes
  112s there with 47 jobs, `auto-rudder` 201s with 12 jobs and `auto-rudder-de` 224s with 14 jobs on the kernel's own amdgpu driver.
- Chromium takes the first Vulkan device: 47 browsers with the full
  case model filled one card's 16GiB. A browser of a long scene with
  the full case needs about 0.4GB; the server spreads the jobs over its
  cards.
- The server's fonts had no glyph for 4 symbols of the File Explorer
  windows; `rbmod-first-program` was rendered with Noto Sans Symbols,
  Noto Sans Symbols 2 and Noto Sans Math installed there. The windows
  draw those icons as SVG since.
- Video texts carry no statement of a feature's test state: narration,
  labels, notes, chapter cards and `README.md` say what a feature
  does (owner's rule, 2026-11-15).
- A video does not do what it shows: the narration says "This video
  shows how ...", never "This video sets ..." or "This video loads ..."
  (owner's correction, twice, 2026-11-19).
- The sound track has no servo sound. Two synthesized gear sounds for
  the `rudder` model's flap were rejected by ear (owner, 2026-11-19): a
  tone following the flap's speed squeaked, a noise rattle with a steady
  whine was refused outright. A servo sound needs a recording.
- Every touch a video shows carries its ring animation: the tap ring or
  the 2s hold ring of a `screen` or `tour` step, `touches` in a 3D
  scene, a pointer's `click` in a window (owner's rule, 2026-11-19).
  `auto-rudder` holds 15 touches, every screen change among them. The 3D scenes of `dial`, `features`
  and the other storyboards written before that date hold none.
- The server session "RCBench 261111" has a worktree with everything
  installed and has rendered `features` three times.

## Decisions the owner made for `features`

- Scope: the rbmod carrier in its case only. No board wired by hand, no
  INA228 page. Hitec MOVE SERVO and FIND STOP are left out:
  `docs/HitecMove.md` states they are refused on the carrier.
- RECEIVER, BATTERY and BALANCE: chapter 5, "In development", nothing
  more.
- Music: the Bach prelude is preferred; both beds are rendered.
- Voice: a blend of `af_heart` 0.6 and `af_nicole` 0.4 at speed 0.94.
- Wording: "electronic speed controller" in the opening and on the
  chapter 2 card, "the controller" after that; "CAN bus" as two words
  (written `can, bus` for the speaker); "AM32" written `A-M 32`.
- The narration states what a screen is for before what it shows.
- The model leaves the assembly's power bank out.
- German narration is spoken by Piper `de_DE-thorsten-high`
  (`"engine": "piper"`), acceptable to the owner ("bearable",
  2026-11-19). Piper `kerstin` and Chatterbox Multilingual were rejected
  by ear, and Chatterbox also misread "XT60" and "74". `SPELL_DE` holds
  how German names are written for the speaker; the owner has not heard
  its spellings ("Dail", "Sett-ap", "Laif", "Hai-Teck", "Tscha-Servo"). The
  owner chose "Resärwe" for "Reserve" by ear from five spellings and
  "Schub Stange" for "Schubstange" from six (2026-11-20). The
  tape is "Gecko Tape" in both languages, never "gel tape" or
  "Gel-Klebeband" (owner), written
  "Gekko Tehp" for the German speaker.
- `auto-rudder-de` is `auto-rudder` in German. Both come from one
  generator outside the tree; the German texts are a table by their
  English ones. A change to one storyboard goes into both.

## The rbmod rework video

`storyboards/rbmod-rework.json`: a case scene of 9s, a board scene of 67s
and a recap of 7s. Rendered on the cloud container with 3 jobs.

Which board is rev 1:

- The rev 1 order is `production/jlcpcb1.0.zip` of the KiCad project,
  gerbers of 2026-10-25 22:01, 4 copper layers (owner, 2026-11-13).
- The backup `rbmod-2026-10-25_215831.zip` holds the board file of that
  order: each end of its 143 track segments is a coordinate of the
  gerber of its layer.
- `rbmod.kicad_pcb` at the project's first commit (`08a8d74`,
  2026-10-26) and the STEP assembly of the case hold a later layout, with
  PROGP03 on GPIO 15.

What rev 1 holds, and what the owner did (2026-11-13):

- None of the eight 120Ω resistors R1 to R8 is fitted. A front track of
  0.3mm joins the two pads of each footprint and carries the signal.
- PROGP03 runs from module pad 31 (GPIO 26) to R1's inner pad, between
  R1's pads, and from R1's outer pad to J1. R1 is the end footprint of
  the row, next to J1 pin 1. `docs/Carrier.md` names this resistor R4 and
  states a 120Ω series resistor on every signal; neither holds for a
  rev 1 board as built.
- Step 1: the track between R1's pads is scratched open. Step 2: a wire
  runs from module pad 20 (GP15) to R1's outer pad.
- Step 3: 2.2kΩ from M7's EN pad to the GND pad beside it. Step 4: a
  5.6V zener from M7's OUT+ to GND, cathode on OUT+. Both are soldered on
  top of the module.
- D1 (3V zener) and R9 (4.7kΩ) are the input of TAP on GPIO 22 and J9.

How the modules are mounted (owner, 2026-11-13):

- On straight 2.54mm pin strips with the plastic between module and
  carrier; without it the through-hole parts can short out. The pins are
  soldered on both sides. The modules sit level because the display
  leaves little headroom.
- The large holes of the PD trigger (M6, 2) and of the INA3221 (M5, 9)
  take a wire through both boards and solder.
- J6, on the back, takes no connector. Four wires are soldered to its
  pads and run to a USB-C plug board that goes into the PD mini: 15V on
  V, GND on G, TX (GPIO 7) on D-, RX (GPIO 6) on D+. The owner asked for
  the polarity and TX and RX to be checked against the PD mini; the
  check is `docs/Screens.md` ("TX connects to module DM, RX to DP") and
  the module's note that it sends on DP.
- The panel's back is shown redrawn, not as the maker's photo, with the
  wiring to the carrier; the wires of the 12-pin plug that are not used
  are taken out of the plug.
- The panel's supply: J7 on the carrier (5V twice, GND twice) to the
  5V and GND pins of the panel's RS485 header. The CAN cable carries H and
  L only; its GND and 5V wires are taken out. Ground reaches the panel
  through J7 and no other wire.
- The owner found the modules too plain as rectangles. They carry the
  parts and prints of the module specs (`video_board.py --modules`);
  the panel's headers are labelled in its drawing.
- The owner asked for the pins to be named, with the number on each
  pad and the name under it, and for the pin strips to
  be shown with their counts: the intro shows 20, 20, 8, 2 x 8 and 1,
  65 pins.
- The narrator read "I N A 3221" as a number of thousands; it is
  written `I-N-A 32 21`, as `A-M 32` is.
- The narrator said "G P I O" with pauses; abbreviations are written
  with hyphens, `G-P-I-O`, `G-P 15`, `J-S-T`, `P-D`.
- Music of `rbmod-build`: Vivaldi's Spring, at the owner's wish. Its
  notes are from memory. At 0.3s an eighth and full level the owner
  found it too fast and much too loud; it plays at 0.42s an eighth and
  `music_gain` 0.5. The owner then chose Pachelbel's Canon for
  `rbmod-build` (2026-11-13); the Spring bed stays in the tool and no
  storyboard uses it.
- The narration of `rbmod-build` has not been heard or checked with a
  speech recogniser.

Not known:

- the order of the build steps on the owner's bench; the video's order
  is by part height, with the cut at R1 first;
- the zener's type and package on the owner's board; the video draws an
  axial part and names 2W or 5W as `docs/Carrier.md` does;
- whether the seven other bridged footprints stay as they are in a
  later revision.

## The Dial video

Requested on 2026-11-14: a video of the M5Stack Dial's integration, with
the 3D model only and a battery taken as fitted. `storyboards/dial.json`
follows `docs/Dial.md`: flashing, the bind, the knob on MOTOR & ESC and
on SERVO LIVE, the loss rule and the 10s hold that forgets the panel.
Mounting the Dial in a panel with its ring nut is not in the video; the
owner has not asked for it.

Owner, 2026-11-14:

- The values and rings are animated and shown in step with the bench:
  the bench and the Dial stand in one 3D scene, seen from the side with
  a moving camera, both displays following one run (`run`, model `duo`).
- The menu and the SET of a value are shown on bench and Dial together
  (step 3), and SERVO LIVE follows a run as MOTOR & ESC does. The owner
  chose to build on the branch `dial/nav`, which is merged into this
  branch and is not in `main`: the pull request of the video work waits
  for `dial/nav` to reach `main`.
- When the owner accepts the Dial video, the video branches are squashed
  and a pull request is opened. Not before.

## The intros

`intros/` holds three shot lists for title films in the form of the rsn9 intro: `bench.json`, `dial.json`, `sensor-node.json`. They carry slots, views, cards and the source of each card. They carry no times: the owner picks a track per film and places markers in the cut marker tool. `tools/intro_check.py` checks a list before and after it is timed.

Next steps per film: the track, the markers, the times, a preview at 854 x 480, the final render. Each file's `open` key lists what is not settled.

## Limits that still hold

- Step 7 of `hitec-rbmod` shows MOVE SERVO and FIND STOP on the carrier,
  which the firmware refuses there: `hitec_prog_move_gate()`
  (`shared/bench/hitec_move.c`) takes only a PD mini's reading, and the
  carrier measures the ports' 5V on INA3221 0x40 CH3. The owner asked for
  the move to be faked and listed as work to do (2026-11-24): the views
  come from a rig whose fixed 5V carries a reading (`g_fixed_reads`), and
  `STATUS.md` lists the firmware change under its open items. The
  video's texts say nothing of this (owner's rule on test state).
- `hitec-rbmod`, `stop` and `origin` are in English only.
- The thumbnail of `hitec-rbmod` shows the part `servo_standard`, a
  generic servo labelled "Standard Servo", not the Hitec D485HW the
  video programs. `tools/video/cad/servo_standard.glb` and the other
  models of a thumb scene are not in the tree: `make_thumb.py` writes no
  frame until `tools/video_cad.py --solids` has made them from
  `hardware/mechanical/models/parts/*.step`.
- `hardware/mechanical/models/parts/estop_m16_button.step` has the head's
  underside on the bezel's front face: the model leaves no room for the
  5mm of travel, and the pressed head passes through the bezel. The head
  covers it at the cameras of `stop`.
- In the screen scenes of `hitec-rbmod` a card's leader line crosses
  text on the display where the target is a button's centre; a step's
  `point` moves the line's end, as in `stop`. The narration stretches
  `hitec-rbmod` by 43% over the written length.
- `origin` shows the test bench in 3 frames of the bench's camera,
  `origin-bench-host`, `-panel` and `-top`, 2560 x 1440 with labels drawn
  on, released by the owner for the tree; the camera's other frames are
  not. A 3D model of the bench is not in the tree; no dimension of the
  bench is recorded. The stills `origin-post*` are
  captures of the author's own posts in the RC-Network thread
  `rcbench-universal-test-und-programmiergerät.12133255`, posts 1, 50,
  124, 166, 167 and 193. The stills `origin-order*` are posts 1 and 13
  of `rcbench-sammelbestellungsthread.12146578`; the narration names no
  forum member but the author. Its generator is outside the tree.
- The two storyboards come from one generator outside the tree, as
  `auto-rudder` does.
- The colours of the model are set by part name in `case_cad.js`; the
  STEP file has none.
- The sound and the voice were judged by the owner's ear, not measured
  beyond loudness (-19 LUFS, loudness units relative to full scale;
  peak -3dBFS, decibels relative to full scale).
