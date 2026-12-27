#!/usr/bin/env python3
"""Hold the panel's screens to two shapes: a cut card says, a round key takes.

A cut corner carries something to read: a reading, a title, a plot, a state.
A round corner takes a finger: a key, a tile, a field, a row that opens.
shared/ui/controls/ui_shapes.c draws both, ui_widgets.c the keys with a label
and the title tags; a screen calls those and draws no corner of its own.

The check: a C file under shared/ui that calls gfx_fill_round_rect(),
gfx_draw_round_rect(), a gfx_*_chamfer_rect*() or gfx_fill_trapezoid() needs
an entry in OWN below, with what it draws and how many calls it has.  Those
are pictures of things: an icon, a board, a connector, a servo.  A call more
fails, and so does an entry the source does not have.

    tools/check_shapes.py            each file with corners of its own
    tools/check_shapes.py --check    and exit 1 when one is not listed

SPDX-License-Identifier: MIT
"""

from __future__ import annotations

import argparse
import pathlib
import re
import sys

UI = pathlib.Path(__file__).resolve().parent.parent / "shared" / "ui"

#: A corner drawn by hand.
CORNER = re.compile(r"\bgfx_(?:(?:fill|draw)_(?:round|chamfer)_rect\w*"
                    r"|fill_trapezoid)\(")
#: Comments, which name the calls too.
COMMENT = re.compile(r"/\*.*?\*/|//[^\n]*", re.S)

#: The files that draw the two shapes for all others.
PARTS = frozenset({"controls/ui_shapes.c", "controls/ui_widgets.c"})

#: Pictures and single parts, by file: how many calls and what they draw.
OWN: dict[str, tuple[int, str]] = {
    "controls/ui_icons.c": (
        7, "the icons"),
    "controls/ui_slider.c": (
        5, "the slider's track, its fill and its thumb"),
    "frame/splash_screen.c": (
        1, "the mark on the splash"),
    "frame/ui_band.c": (
        5, "the band's chips and STOP"),
    "outputs/board_drawing.c": (
        2, "the picture of a board"),
    "outputs/picker_draw.c": (
        4, "the board and the discs on its pads"),
    "outputs/ports_view.c": (
        24, "the picture of the carrier's connectors"),
    "prog_esc/esc_stick_draw.c": (
        2, "the MANUAL tag and a change's mark"),
    "receiver/analyser_lanes.c": (
        4, "a channel's trace and its bar"),
    "servo/servo_screen_draw.c": (
        6, "the picture of the servo"),
    "servo_run/servo_ready.c": (
        3, "the READY card's raised tags"),
    "wireless/balance_screen.c": (
        38, "the pictures of the test rig and the aircraft"),
}


def corners(files: dict[str, str]) -> dict[str, int]:
    """Counts the corners each file draws itself.

    Args:
        files: Per path under shared/ui its source.

    Returns:
        Per path with one the number of calls, the parts' files left out.
    """
    found = {name: len(CORNER.findall(COMMENT.sub("", text)))
             for name, text in files.items() if name not in PARTS}
    return {name: n for name, n in found.items() if n}


def check(files: dict[str, str] | None = None,
          own: dict[str, tuple[int, str]] | None = None) -> list[str]:
    """Holds every file's corners against OWN.

    Args:
        files: Per path under shared/ui its source; None reads the tree's.
        own: The entries; None takes OWN.

    Returns:
        A line a file with a corner, "FAIL" first where OWN does not hold it.
    """
    if files is None:
        files = {p.relative_to(UI).as_posix(): p.read_text(encoding="utf-8")
                 for p in sorted(UI.rglob("*.c"))}
    own = OWN if own is None else own
    found = corners(files)
    lines = []
    for name in sorted({*found, *own}):
        n, (want, what) = found.get(name, 0), own.get(name, (0, ""))
        if n == want:
            lines.append(f"ok   shared/ui/{name}: {n}, {what}")
        elif want == 0:
            lines.append(f"FAIL shared/ui/{name}: {n} corner(s) of its own; "
                         "use ui_card(), ui_well() or ui_key_face()")
        else:
            lines.append(f"FAIL shared/ui/{name}: {n} corner(s), its entry "
                         f"holds {want}: {what}")
    return lines


def main() -> int:
    """Prints the files and says whether every one is listed."""
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("--check", action="store_true",
                    help="exit 1 when a file is not listed")
    args = ap.parse_args()
    lines = check()
    for line in lines:
        print(line)
    failed = any(line.startswith("FAIL") for line in lines)
    print(f"check_shapes: {len(lines)} files with corners of their own")
    return 1 if args.check and failed else 0


if __name__ == "__main__":
    sys.exit(main())
