#!/usr/bin/env python3
"""Render the touch nodes' faces on the host and save them as PNG images.

The faces are built by firmware/node/main/node_rface.c, the code the node
firmware of the Waveshare ESP32-S3-Touch-LCD-1.85 and of the Waveshare
ESP32-C6-Touch-LCD-1.47 runs, from the fixed states in
test/host/render_rnode.c.  The 1.85's are drawn by dk518_render_scene() at
360 x 360, the C6-1.47's by dkr_render_scene() at 172 x 320 and, turned to
landscape with USB-C at the left (ORIENTATION, the ANGLE role only), at
320 x 172 (shared/dial).  A PNG (Portable Network Graphics) image is
written for each face as the node's frame holds it: English into
docs/img/rnode-<scene>.png, docs/img/c6node-<scene>.png and
docs/img/c6land-<scene>.png, German into docs/img/de/.

    python3 tools/render_rnode.py                 # every face, every board
    python3 tools/render_rnode.py meter -o /tmp/m.png --lang de
    python3 tools/render_rnode.py --board c6147 angle
    python3 tools/render_rnode.py --board c6147l angle   # landscape
    python3 tools/render_rnode.py --check         # the committed images match

--check compares pixels, not encoded bytes, and fails on any difference.
That every string fits the glass (inside radius 150 on the 1.85, inside
the rounded text area on the C6-1.47) is test_node_rface's and
test_node_aface's, in the host suite.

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
    "test/host/render_rnode.c",
    "firmware/node/main/node_rface.c",
    "firmware/node/main/node_rmeter.c",
    "firmware/node/main/node_aface.c",
    "firmware/node/main/node_setup.c",
    "firmware/node/main/node_scan.c",
    "firmware/node/main/node_vmodel.c",
    "shared/dial/dial_scene.c",
    "shared/dial/dial_text.c",
    "shared/dial/dk518_draw.c",
    "shared/dial/dkr_draw.c",
    "shared/dial/dkr_land.c",
    "shared/ui/ui_theme.c",
    "shared/ncore/ncore_latch.c",
    "shared/ncore/ncore_policy.c",
    "shared/dial/dial_button.c",
    "protocols/dialknob/dialknob.c",
    "protocols/dialknob/dk_face.c",
    "protocols/rcnode/rcnode.c",
    "protocols/rcnode/rcnode_cfg.c",
    "protocols/rcnode/rcnode_ang.c",
    "shared/sense/ina228.c",
    "shared/sense/sense_bus.c",
    "shared/sense/tmp1075.c",
    *sorted(str(p.relative_to(REPO))
            for p in (REPO / "shared" / "gfx").glob("*.c")),
]

INCLUDES = [
    "firmware/node/main",
    "shared/dial/include",
    "shared/gfx/include",
    "shared/ui/include",
    "shared/text/include",
    "shared/ncore/include",
    "shared/sense/include",
    "protocols/dialknob/include",
    "protocols/rcnode/include",
]

# The faces, in render_rnode.c's order: name -> what it shows.
SCENES = {
    "boot": "the boot face 3s in: role, BLE name, firmware, SETUP offered",
    "meter": "METER in a run on a 6S pack, linked",
    "no-sensor": "METER without a window from the INA228, on USB",
    "extremes": "EXTREMES: the run's highest and lowest",
    "setup-list": "SETUP's list on SHUNT",
    "setup-role": "ROLE's choice: POWER or ANGLE",
    "setup-addr": "INA228 ADDRESS's choice on 0x45",
    "setup-shunt": "SHUNT's value face at 125uOhm",
    "setup-name": "NAME 4 characters into F5B-PACK",
    "setup-scan": "I2C SCAN of the board's bus, its own parts named",
    "update-ask": "an update offered: the BOOT key held accepts",
    "angle": "ANGLE linked, +12.4 deg, LENGTH 60mm from the panel",
    "angle-local": "ANGLE without a link, -23.0 deg, HOLD: ZERO",
    "angle-steep": "about Y, HINGE STEEP 0.62g, NOT CALIBRATED",
    "angle-too-steep": "HINGE TOO STEEP 0.31g, number dimmed, ring red",
    "angle-no-length": "no LENGTH: SET LENGTH FOR mm",
    "zero-hold": "the middle held 600ms: the second ring",
    "zero-set": "ZERO SET: this screen only, not saved",
    "zero-panel": "ZERO refused while linked: ZERO ON THE PANEL",
    "cal-step": "CALIBRATE step 3 of 6, held still 1.2s of 2s",
    "cal-taken": "CALIBRATE step 3 taken: PRESS: NEXT",
    "cal-result": "CALIBRATE's result: |g| per face, ACCEPTED",
    "cal-edge": "CALIBRATE step 5: the long edge the screen names",
    "angle-setup": "the ANGLE SETUP's list on LENGTH",
    "angle-length": "LENGTH's value face at 55mm, 60mm before",
    "angle-turn": "ORIENTATION's choice on USB-C LEFT",
    "angle-boot": "the boot face 3s in, in the ANGLE role",
    "battery-low": "the cell at 3.48V: BATTERY LOW",
    "off-warn": "the PWR key held 5s: release to switch off, hold to unbind",
    "off-ask": "the PWR key released after 5s: OFF or KEEP ON",
    "battery-empty": "the cell under 3.30V: BATTERY EMPTY, SWITCHING OFF",
    "on-usb": "OFF on USB: UNPLUG TO SWITCH OFF",
}

LANGS = {"en": ".", "de": "de"}

# The scenes the C6-1.47 shows in the POWER role only: its landscape frame
# is the ANGLE role's.
POWER_ONLY = {"boot", "meter", "no-sensor", "extremes", "setup-list",
              "setup-role", "setup-addr", "setup-shunt", "setup-name",
              "setup-scan"}

# The boards: the images' prefix, the renderer's last arguments, and the
# scenes the board never shows (the C6-1.47 has no latch: its off is deep
# sleep, so no ON USB message; only its screen turns, so only it has
# ORIENTATION and the landscape boot face).
BOARDS = {
    "ws185": ("rnode", [], {"cal-edge", "angle-turn", "angle-boot"}),
    "c6147": ("c6node", ["c6147"], {"on-usb", "angle-boot"}),
    "c6147l": ("c6land", ["c6147", "left"], {"on-usb"} | POWER_ONLY),
}


def build(tmp: pathlib.Path) -> pathlib.Path:
    """Build the faces' renderer.

    Args:
        tmp: The folder the program goes into.

    Returns:
        The program's path.
    """
    exe = tmp / "render_rnode"
    cmd = ["cc", "-O2", "-g", *STRICT, *FP_FLAGS, "-o", str(exe)]
    cmd += [str(REPO / s) for s in SOURCES]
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
    subprocess.run([str(exe), str(ppm), name, lang, *BOARDS[board][1]],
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
                    help=f"subset of {', '.join(SCENES)} (default: all)")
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

    wanted = args.scenes or list(SCENES)
    for name in wanted:
        if name not in SCENES:
            sys.exit(f"unknown scene {name!r}; expected one of "
                     f"{', '.join(SCENES)}")
    langs = list(LANGS) if args.lang == "all" else [args.lang]
    boards = list(BOARDS) if args.board == "all" else [args.board]
    if args.output and (len(wanted) != 1 or len(langs) != 1
                        or len(boards) != 1):
        sys.exit("--output takes exactly one scene, one --lang and one "
                 "--board")

    failed = False
    with tempfile.TemporaryDirectory() as td:
        tmp = pathlib.Path(td)
        exe = build(tmp)
        for board in boards:
            prefix, _, skip = BOARDS[board]
            for lang in langs:
                for name in wanted:
                    if name in skip:
                        continue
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
