#!/usr/bin/env python3
"""Render the display node's and the servo node's screens on the host as PNG.

The screen is drawn by firmware/node/main/screen/node_view.c (the values
screen, over the model of node_vmodel.c), node_gview.c (the graph
screen) and node_setup_view.c (the boot splash and SETUP), the code the
display node's firmware runs, and by node_srv_draw.c (the servo node's
screen, over node_srv_view.c), from the fixed models in
test/host/render_node.c; the graph scenes replay the F5B
run of test/host/f5b_replay.c.  A PNG (Portable Network Graphics) image is
written for each scene, 320 x 240 as the node's frame holds it: English
(the node without a link) into docs/img/node-<scene>.png, German (linked
to a panel set to German, or the last panel's language on the splash and
SETUP) into docs/img/de/node-<scene>.png.

    python3 tools/render_node.py                 # every scene, both languages
    python3 tools/render_node.py hold -o /tmp/h.png --lang de
    python3 tools/render_node.py --check         # the committed images match

--check compares pixels, not encoded bytes, and fails on any difference.
That every string fits where it is drawn is test_node_view's,
test_node_gview's, test_node_setup's and test_node_srv_view's, in the host
suite.

SPDX-License-Identifier: MIT
"""

from __future__ import annotations

import argparse
import pathlib
import shutil
import subprocess
import sys
import tempfile

import module_sources

REPO = pathlib.Path(__file__).resolve().parent.parent

# The flags of the libraries in test/host/CMakeLists.txt, with -Werror.
STRICT = ["-Wall", "-Wextra", "-Werror", "-Wshadow", "-Wconversion",
          "-Wno-sign-conversion"]

# No fused multiply-add, as in render_ui.py: the committed images are
# those of separate multiply and add.
FP_FLAGS = ["-ffp-contract=off"]

SOURCES = [
    "test/host/render_node.c",
    "test/host/f5b_replay.c",
    "firmware/node/main/screen/node_view.c",
    "firmware/node/main/screen/node_vmodel.c",
    "firmware/node/main/screen/node_graph.c",
    "firmware/node/main/screen/node_gview.c",
    "firmware/node/main/sensor/node_temp.c",
    "firmware/node/main/board/node_light.c",
    "firmware/node/main/screen/node_setup.c",
    "firmware/node/main/screen/node_board_vals.c",
    "firmware/node/main/screen/node_text.c",
    "firmware/node/main/screen/node_setup_view.c",
    "firmware/node/main/screen/node_ui.c",
    "firmware/node/main/servo_screen/node_srv_spl.c",
    "firmware/node/main/common/node_scan.c",
    "firmware/node/main/servo/node_srv_bind.c",
    "firmware/node/main/servo/node_srv_poll.c",
    "shared/link/link_uart.c",
    "shared/link/link_crc.c",
    "firmware/node/main/servo_screen/node_srv_view.c",
    "firmware/node/main/servo_screen/node_srv_draw.c",
    "firmware/node/main/servo_screen/node_srv_bscr.c",
    "firmware/node/main/servo_screen/node_srv_rail.c",
    "firmware/node/main/servo_screen/node_srv_touch.c",
    "firmware/node/main/servo_screen/node_srv_menu.c",
    "firmware/node/main/servo_screen/node_srv_uiset.c",
    "shared/ncore/ncore_store.c",
    "shared/link/link_pw_names.c",
    "protocols/rcnode/rcnode.c",
    "protocols/rcnode/rcnode_cfg.c",
    "protocols/rcnode/rcnode_ang.c",
    "protocols/rcnode/rcnode_srv.c",
    "protocols/rcnode/rcnode_sub.c",
    *sorted(str(p.relative_to(REPO))
            for p in (REPO / "shared" / "dial").glob("nui_*.c")),
    "shared/theme/ui_theme.c",
    "shared/sense/ina228.c",
    "shared/sense/ina228_board.c",
    "shared/sense/sense_bus.c",
    "shared/sense/tmp1075.c",
    "shared/ledstrip/ledstrip.c",
    "shared/ledstrip/ledstrip_cap.c",
    "shared/ledstrip/ledstrip_ramp.c",
    *sorted(str(p.relative_to(REPO))
            for p in (REPO / "shared" / "gfx").glob("*.c")),
]

INCLUDES = [
    "test/host",
    *module_sources.header_dirs("firmware/node/main"),
    "shared/gfx/include",
    "shared/dial/include",
    "shared/theme/include",
    "protocols/dialknob/include",
    "shared/text/include",
    "protocols/rcnode/include",
    "shared/sense/include",
    "shared/ledstrip/include",
    "shared/link/include",
    *module_sources.header_dirs("shared/outputs/include"),
    "shared/mstime/include",
    "shared/base/include",
    "shared/ncore/include",
]

# The scenes, in render_node.c's order: name -> what it shows.
SCENES = {
    "values": "a run's values with their highest and lowest",
    "no-sensor": "no window from the INA228",
    "not-readable": "the stored shunt cannot be read: no value shows",
    "splash": "the boot splash 3.5s in: name, role, firmware, SETUP",
    "setup-list": "SETUP's page 1: NAME, SCREEN, LIGHT",
    "setup-page2": "SETUP's page 2: BOARD, SHUNT, VOLTAGE FACTOR",
    "setup-not-readable": "page 2: shunt and factor cannot be read",
    "setup-page3": ("SETUP's page 3: CURRENT DIRECTION, INA228 ADDRESS, "
                    "INA228 RANGE"),
    "setup-page4": "SETUP's page 4: I2C SCAN",
    "setup-name": "NAME's keyboard, ABC page, with a name typed",
    "setup-digits": "NAME's keyboard, 123 page, with a name typed",
    "setup-scan": "I2C SCAN's answers, two INA228s and two TMP1075s",
    "setup-addr": "INA228 ADDRESS's choice with 0x45 in force",
    "setup-board": "BOARD's choice list with XT90 in force",
    "setup-shunt": "SHUNT's keypad with a value refused",
    "setup-factor": "VOLTAGE FACTOR's keypad at 4.030",
    "setup-screen": "SCREEN's choice list with VALUES in force",
    "setup-light": "LIGHT's choice list with OFF in force",
    "setup-range": "INA228 RANGE's choice list with AUTO in force",
    "graph-idle": "the graph screen at rest before the F5B run",
    "graph-not-readable": "the stored address cannot be read",
    "graph-run": "the graph screen 0.6s into the F5B run",
    "graph-peak": "the graph screen 1.5s into the F5B run",
    "graph-temps": "the graph screen with 7 TMP1075 readings and one lost",
    "graph-light": "LIGHT POWER 1.0s into the F5B run: the chip's colour",
    "graph-light-temp": "LIGHT TEMPERATURE at 71C: the chip orange",
    "srv-1": "the servo node with S1 active: one tile of 312px",
    "srv-3": "the servo node with 3 active, S2 PASS-THROUGH",
    "srv-6": "6 active, ARMED, S6's port without power",
    "srv-9": "9 active, ARMED, S3 a DShot600 throttle, S2's receiver lost",
    "srv-none": "the IOmcu's start state, nothing bound: no active output",
    "srv-chan": "the channel view of S2, PASS-THROUGH",
    "srv-hold": "MENU's RESET PEAKS 1.2s into its hold: the bar at 60%",
    "srv-splash": "the servo node's splash 3.8s in: the bar at 62%, MENU",
    "srv-bad-fw": "an image whose servo role has no write gate",
    "srv-menu": "MENU, SAFE with everything off: RESTART acts",
    "srv-menu-busy": "MENU, board 4 ARMED with the rail on: RESTART grey",
    "srv-info": "NODE INFO: name, firmware, board, address, IOmcu, link",
    "srv-lang": "LANGUAGE: FROM THE PANEL in force",
    "srv-bright": "BRIGHTNESS at 75%",
    "srv-rail-on": "board 4, ARMED, the rail on at 5.02V: RAIL OFF",
    "srv-rail-fault": "board 4, the rail stopped: PORT NOT FOUND S9",
    "srv-refused": "board 4, a RAIL ON refused: no heartbeat",
    "srv-port": "board 4's view of S2, its port off, 1.2s into its hold",
    "srv-ask": ("board 4, the panel's ARM: the ARM card 1.2s into its "
                "hold, RAIL OFF at hand"),
    "srv-run": ("board 4, a paired panel's hold runs S3: the RUN page, the "
                "output on at 5.02V, STOP"),
    "srv-run-all": ("board 4 on a carrier without port switches: a panel's "
                    "run on S3, every port on"),
    "srv-run-next": ("board 4, between two ports of a row: S3 done, the "
                     "output off, STOP"),
    "srv-free": ("board 4, a panel paired and APP MODE on: a run may start "
                 "without a hold here"),
    "srv-bond": "the BOND screen: the panel bonded, 1.2s into PAIR's hold",
    "srv-bond-open": ("the pairing window with 21s left, an app linked "
                      "without a bond, APP MODE off"),
    "srv-bond-cmp": ("the comparison: 123 456, 24s left, 1.2s into "
                     "SAME NUMBER, the rail on: ALL OFF"),
}

LANGS = {"en": ".", "de": "de"}


def build(tmp: pathlib.Path) -> pathlib.Path:
    """Build the screen's renderer.

    Args:
        tmp: The folder the program goes into.

    Returns:
        The program's path.
    """
    exe = tmp / "render_node"
    cmd = ["cc", "-O2", "-g", *STRICT, *FP_FLAGS, "-o", str(exe)]
    cmd += [str(REPO / s) for s in SOURCES]
    for inc in INCLUDES:
        cmd += ["-I", str(REPO / inc)]
    cmd += ["-lm"]
    subprocess.run(cmd, check=True)
    return exe


def render(exe: pathlib.Path, tmp: pathlib.Path, name: str, lang: str):
    """Render one scene.

    Args:
        exe: The renderer.
        tmp: A folder for the PPM (portable pixmap) file.
        name: The scene, a key of SCENES.
        lang: "en" or "de".

    Returns:
        The scene as an RGB (red, green, blue) image.
    """
    from PIL import Image
    ppm = tmp / f"{name}-{lang}.ppm"
    subprocess.run([str(exe), str(ppm), name, lang], check=True)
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
        print(f"{out} does not exist; run tools/render_node.py",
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
    if args.output and (len(wanted) != 1 or len(langs) != 1):
        sys.exit("--output takes exactly one scene and one --lang")

    failed = False
    with tempfile.TemporaryDirectory() as td:
        tmp = pathlib.Path(td)
        exe = build(tmp)
        for lang in langs:
            for name in wanted:
                out = args.output or (args.dir / LANGS[lang]
                                      / f"node-{name}.png")
                shown = f"{LANGS[lang]}/{out.name}".lstrip("./")
                image = render(exe, tmp, name, lang)
                if args.check:
                    failed |= not compare(out, shown, image)
                    continue
                out.parent.mkdir(parents=True, exist_ok=True)
                image.save(out)
                print(f"wrote {out}")
    if failed:
        print("\nRun tools/render_node.py and review the new images.",
              file=sys.stderr)
    return 1 if failed else 0


if __name__ == "__main__":
    raise SystemExit(main())
