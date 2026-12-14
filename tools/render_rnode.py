#!/usr/bin/env python3
"""Render the touch nodes' screens on the host and save them as PNG images.

The screens are the bench-style pages of firmware/node/main/node_bui*.c
from the fixed states in test/host/bui_scenes.h (test/host/render_bnode.c),
drawn by nui_draw(): on the Waveshare ESP32-S3-Touch-LCD-1.85 at 360 x 360,
on the Waveshare ESP32-C6-Touch-LCD-1.47 at 172 x 320 and, turned to
landscape (ORIENTATION USB-C LEFT: the boot screen, the ANGLE home, the
popups and CALIBRATE), at 320 x 172, and with ORIENTATION USB-C BOTTOM
(the boot screen, the ANGLE home and CALIBRATE) at 172 x 320.  A PNG
(Portable Network Graphics) image is written for each screen as the
node's frame holds it: English into docs/img/rnode-<scene>.png,
docs/img/c6node-<scene>.png, docs/img/c6land-<scene>.png and
docs/img/c6bottom-<scene>.png, German into docs/img/de/.

    python3 tools/render_rnode.py                 # every screen, every board
    python3 tools/render_rnode.py meter -o /tmp/m.png --lang de --board ws185
    python3 tools/render_rnode.py --board c6147 angle
    python3 tools/render_rnode.py --board c6147l angle   # landscape
    python3 tools/render_rnode.py --board c6147b cal-edge   # USB-C BOTTOM
    python3 tools/render_rnode.py --check         # the committed images match

--check compares pixels, not encoded bytes, and fails on any difference.
That every text and every target fits the glass (inside radius 174 on the
1.85, inside the rounded outline on the C6-1.47) is test_node_bui's, in
the host suite.

SPDX-License-Identifier: MIT
"""

from __future__ import annotations

import argparse
import pathlib
import shutil
import subprocess
import sys
import tempfile

REPO = pathlib.Path(__file__).resolve().parent.parent

# The flags of the libraries in test/host/CMakeLists.txt, with -Werror.
STRICT = ["-Wall", "-Wextra", "-Werror", "-Wshadow", "-Wconversion",
          "-Wno-sign-conversion"]

# No fused multiply-add, as in render_ui.py: the committed images are
# those of separate multiply and add.
FP_FLAGS = ["-ffp-contract=off"]

SOURCES = [
    "test/host/render_bnode.c",
    "firmware/node/main/node_bui.c",
    "firmware/node/main/node_bui_set.c",
    "firmware/node/main/node_bui_page.c",
    "firmware/node/main/node_bui_ang.c",
    "firmware/node/main/node_bui_keys.c",
    "firmware/node/main/node_rface.c",
    "firmware/node/main/node_aface.c",
    "firmware/node/main/node_setup.c",
    "firmware/node/main/node_scan.c",
    "firmware/node/main/node_vmodel.c",
    "shared/dial/nui_frame.c",
    "shared/dial/nui_draw.c",
    "shared/dial/nui_build.c",
    "shared/dial/dial_scene.c",
    "shared/dial/dial_text.c",
    "shared/ui/ui_theme.c",
    "shared/ncore/ncore_latch.c",
    "shared/ncore/ncore_policy.c",
    "shared/dial/dial_button.c",
    "protocols/dialknob/dialknob.c",
    "protocols/dialknob/dk_face.c",
    "protocols/rcnode/rcnode.c",
    "protocols/rcnode/rcnode_cfg.c",
    "protocols/rcnode/rcnode_ang.c",
    "protocols/rcnode/rcnode_srv.c",
    "protocols/rcnode/rcnode_sub.c",
    "shared/sense/ina228.c",
    "shared/sense/sense_bus.c",
    "shared/sense/tmp1075.c",
    *sorted(str(p.relative_to(REPO))
            for p in (REPO / "shared" / "gfx").glob("*.c")),
]

INCLUDES = [
    "firmware/node/main",
    "test/host",
    "shared/dial/include",
    "shared/gfx/include",
    "shared/ui/include",
    "shared/text/include",
    "shared/ncore/include",
    "shared/sense/include",
    "protocols/dialknob/include",
    "protocols/rcnode/include",
]


# The 1.85's bench-style screens, in bui_scenes.h's order: name -> what it
# shows.
SCENES = {
    "boot": "the boot screen 3s in: board, role, BLE name, firmware, SETUP",
    "meter": "the POWER home in a run on a 6S pack, linked",
    "no-sensor": "the POWER home without a window from the INA228, on USB",
    "extremes": "MAX/MIN: the run's highest and lowest, RESET PEAKS",
    "angle": "the ANGLE home linked, +12.4 deg, LENGTH 60mm from the panel",
    "angle-local": "the ANGLE home without a link, -23.0 deg",
    "angle-steep": "about Y, HINGE STEEP 0.62g, NOT CALIBRATED",
    "angle-too-steep": "HINGE TOO STEEP 0.31g, the number dimmed",
    "angle-no-length": "no LENGTH: SET LENGTH FOR mm",
    "angle-warming": "WARMING UP +0.4C/min in amber after power-up",
    "angle-hidden": "ZERO and SETUP hidden, 5s after the last touch",
    "angle-hold": "the C6-1.47 2.4s into the 5s hold that shows them",
    "angle-remote": "a central runs CALIBRATE: REMOTE CALIBRATION",
    "zero-set": "ZERO SET: this screen only, not saved",
    "zero-panel": "ZERO refused while linked: ZERO ON THE PANEL",
    "zero-warming": "ZERO refused while warming: ZERO AFTER WARM-UP",
    "battery-low": "the cell at 3.48V: BATTERY LOW",
    "setup-hub": "SETUP's hub in the POWER role, nothing to save",
    "setup-hub-dirty": "the hub with changes: SAVE in green",
    "setup-angle-hub": "SETUP's hub in the ANGLE role",
    "setup-node": "NODE's list: ROLE, NAME",
    "setup-sensor": "SENSOR's list: INA228 ADDRESS, SHUNT, INA228 RANGE",
    "setup-light": "LIGHT's list",
    "setup-mount": "MOUNT's list: NODE AXIS, LENGTH, ARC SCALE",
    "setup-screen": "SCREEN's list: DIM AFTER, AUTO OFF",
    "setup-role": "ROLE's popup list",
    "setup-addr": "INA228 ADDRESS's popup list on 0x45",
    "setup-range": "INA228 RANGE's popup list",
    "setup-light-pick": "LIGHT's popup list",
    "setup-axis": "NODE AXIS's popup list",
    "setup-arc": "ARC SCALE's popup list",
    "setup-dim": "DIM AFTER's popup list",
    "setup-turn": "ORIENTATION's popup list down to USB-C BOTTOM",
    "setup-shunt": "SHUNT's keypad at 125uOhm",
    "setup-shunt-refused": "SHUNT's keypad: 20uOhm refused, the range amber",
    "setup-length": "LENGTH's keypad at 55mm",
    "setup-name": "NAME's keyboard, 4 characters in",
    "setup-name-digits": "NAME's keyboard on its digits page",
    "setup-scan": "I2C SCAN of the board's bus, its own parts named",
    "setup-leave": "UNSAVED CHANGES: STAY, DISCARD, SAVE",
    "setup-panel": "SETUP tapped while linked: SETUP ON THE PANEL",
    "cal-step": "CALIBRATE step 3 of 6, held still 1.2s of 2s",
    "cal-moved": "CALIBRATE begun again 0.3s ago: MOVED 11mg in amber",
    "cal-warming": "step 3 while the node warms up: WARMING UP +0.3C/min",
    "cal-taken": "CALIBRATE step 3 taken: NEXT lights",
    "cal-edge": "CALIBRATE step 5 taken: the edge named as the screen reads",
    "cal-result": "CALIBRATE's result: |g| per face, ACCEPTED",
    "cal-refused": "CALIBRATE refused: AGAIN, DONE",
    "off-warn": "the PWR key held 5s: release to switch off",
    "off-ask": "SWITCH OFF?: KEEP ON framed, OFF",
    "battery-empty": "the cell under 3.30V: BATTERY EMPTY",
    "on-usb": "OFF on USB: UNPLUG TO SWITCH OFF",
    "switching-off": "the latch released: SWITCHING OFF",
    "update-ask": "an update offered: the BOOT key held accepts",
    "update-send": "an update under way at 42%",
}

LANGS = {"en": ".", "de": "de"}

# The scenes the C6-1.47 shows in the POWER role only: its landscape frame
# is the ANGLE role's.
# The C6-1.47 upright draws every scene but the keyboard's pages and a
# typed value out of range (it steps values, it does not type them), and
# ON USB and SWITCHING OFF, which it sleeps through (bui_scenes.h,
# bs_on_frame()).
PORT_SKIP = {"setup-name-digits", "setup-shunt-refused", "on-usb",
             "switching-off"}

# The round 1.85 shows ZERO and SETUP on a tap: it has no hold scene; its
# screen does not turn: no ORIENTATION.
ROUND_SKIP = {"angle-hold", "setup-turn"}

# The C6-1.47 turned draws the boot screen, the ANGLE home, the popups and
# CALIBRATE.
LAND_PREFIXES = ("boot", "angle", "zero-", "battery-", "off-", "update-",
                 "cal-")

# The C6-1.47 with ORIENTATION USB-C BOTTOM: the portrait frame, which the
# display turns by 180°; CALIBRATE names the edges as this picture reads.
BOTTOM_SCENES = ["boot", "angle", "cal-step", "cal-edge", "cal-result"]

# board -> (image prefix, the renderer's frame, its scenes).
BOARDS = {
    "ws185": ("rnode", "round", [n for n in SCENES if n not in ROUND_SKIP]),
    "c6147": ("c6node", "port", [n for n in SCENES if n not in PORT_SKIP]),
    "c6147l": ("c6land", "land",
               [n for n in SCENES if n.startswith(LAND_PREFIXES)]),
    "c6147b": ("c6bottom", "bottom", BOTTOM_SCENES),
}


def build(tmp: pathlib.Path, sources: list[str], name: str) -> pathlib.Path:
    """Build a renderer.

    Args:
        tmp: The folder the program goes into.
        sources: Its sources.
        name: The program's name.

    Returns:
        The program's path.
    """
    exe = tmp / name
    cmd = ["cc", "-O2", "-g", *STRICT, *FP_FLAGS, "-o", str(exe)]
    cmd += [str(REPO / s) for s in sources]
    for inc in INCLUDES:
        cmd += ["-I", str(REPO / inc)]
    cmd += ["-lm"]
    subprocess.run(cmd, check=True)
    return exe


def render(exe: pathlib.Path, tmp: pathlib.Path, name: str, lang: str,
           board: str = "ws185"):
    """Render one scene.

    Args:
        exe: The renderer.
        tmp: A folder for the PPM (portable pixmap) file.
        name: The scene, a key of SCENES.
        lang: "en" or "de".
        board: A key of BOARDS.

    Returns:
        The scene as an RGB (red, green, blue) image.
    """
    from PIL import Image
    ppm = tmp / f"{board}-{name}-{lang}.ppm"
    subprocess.run([str(exe), str(ppm), name, lang, BOARDS[board][1]],
                   check=True)
    return Image.open(ppm).convert("RGB")


def compare(out: pathlib.Path, shown: str, image) -> bool:
    """Compare a render with its committed image.

    Args:
        out: The committed image.
        shown: Its name in the messages.
        image: The render.

    Returns:
        True when they match.
    """
    from PIL import Image
    if not out.exists():
        print(f"{out} does not exist; run tools/render_rnode.py",
              file=sys.stderr)
        return False
    committed = Image.open(out).convert("RGB")
    if committed.size != image.size:
        print(f"{shown} is {committed.size}, the render is {image.size}",
              file=sys.stderr)
        return False
    a = committed.tobytes()
    b = image.tobytes()
    if a != b:
        diff = sum(1 for i in range(0, len(a), 3) if a[i:i + 3] != b[i:i + 3])
        print(f"{shown} is out of date: {diff:,} pixels differ",
              file=sys.stderr)
        return False
    print(f"{shown} matches")
    return True


def main() -> int:
    """Render the scenes, or check them with --check.

    Returns:
        The exit status.
    """
    ap = argparse.ArgumentParser()
    ap.add_argument("scenes", nargs="*",
                    help="subset of the board's scenes (default: all)")
    ap.add_argument("-o", "--output", type=pathlib.Path,
                    help="write a single scene here instead of docs/img/")
    ap.add_argument("--dir", type=pathlib.Path,
                    default=REPO / "docs" / "img")
    ap.add_argument("--lang", choices=sorted(LANGS) + ["all"], default="all",
                    help="language to render (default: all; German images "
                         "go to docs/img/de/)")
    ap.add_argument("--board", choices=sorted(BOARDS) + ["all"],
                    default="all",
                    help="board to render (default: all)")
    ap.add_argument("--check", action="store_true",
                    help="fail if any render differs from the committed "
                         "image")
    args = ap.parse_args()

    if not shutil.which("cc"):
        sys.exit("no C compiler on PATH")
    try:
        from PIL import Image  # noqa: F401
    except ImportError:
        sys.exit("Pillow is required: pip install pillow")

    langs = list(LANGS) if args.lang == "all" else [args.lang]
    boards = list(BOARDS) if args.board == "all" else [args.board]
    known = set(SCENES)
    for name in args.scenes:
        if name not in known:
            sys.exit(f"unknown scene {name!r}")
    if args.output and (len(args.scenes) != 1 or len(langs) != 1
                        or len(boards) != 1):
        sys.exit("--output takes exactly one scene, one --lang and one "
                 "--board")

    failed = False
    with tempfile.TemporaryDirectory() as td:
        tmp = pathlib.Path(td)
        exe = build(tmp, SOURCES, "render_bnode")
        for board in boards:
            prefix, _, scenes = BOARDS[board]
            wanted = [n for n in (args.scenes or list(scenes))
                      if n in scenes]
            for lang in langs:
                for name in wanted:
                    out = args.output or (args.dir / LANGS[lang]
                                          / f"{prefix}-{name}.png")
                    shown = f"{LANGS[lang]}/{out.name}".lstrip("./")
                    image = render(exe, tmp, name, lang, board)
                    if args.check:
                        failed |= not compare(out, shown, image)
                        continue
                    out.parent.mkdir(parents=True, exist_ok=True)
                    image.save(out)
                    print(f"wrote {out}")
    if failed:
        print("\nRun tools/render_rnode.py and review the new images.",
              file=sys.stderr)
    return 1 if failed else 0


if __name__ == "__main__":
    raise SystemExit(main())
