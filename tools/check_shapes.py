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

A key's outline is only round what takes a press: a row of a table is flat
(ui_row_flat()), a figure stands in a well.  So a screen that calls
ui_key_face() needs an entry in KEYS, with the press each call stands for.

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

#: A key's outline, and the parts that draw one with a label.
KEY = re.compile(r"\bui_key_face\(")

#: The keys of a screen's own, by file: how many calls and what a press does.
KEYS: dict[str, tuple[int, str]] = {
    "controls/ui_setlist_draw.c": (
        3, "a row that opens, a setting's row, a choice"),
    "controls/ui_target_row.c": (1, "the target opens its list"),
    "files/files_draw.c": (1, "a file's row opens it"),
    "logs/log_compare_draw.c": (1, "a file's chip"),
    "logs/log_graph_draw.c": (1, "a trace's chip switches it"),
    "logs/log_viewer_draw.c": (2, "a run's row, on the list and to compare"),
    "node_link/outputs_node_draw.c": (1, "a port's row opens it"),
    "outputs/outputs_grid_draw.c": (2, "UNBIND ALL PINS, a pin"),
    "outputs/picker_draw.c": (1, "a pin of the picker"),
    "plane/plane_batch_draw.c": (1, "a run"),
    "plane/plane_pages.c": (2, "a plane's row, a type's tile"),
    "plane/plane_sum_draw.c": (1, "a servo's row of SUMMARY"),
    "prog_esc/esc_stick_draw.c": (3, "SEARCH, a maker, a model"),
    "prog_servo/sprog_draw.c": (1, "a value, where it takes a press"),
    "receiver/analyser_screen.c": (1, "the state, while a tap asks again"),
    "servo/servo_hub.c": (1, "a tile"),
    "servo/servo_screen_draw.c": (1, "the profile's line opens TYPE"),
    "servo_node/srvn_bus_draw.c": (1, "a port's row opens its session"),
    "servo_node/srvn_draw.c": (1, "a source, where it can change"),
    "servo_node/srvn_graph_tab.c": (1, "a channel's plot opens it"),
    "servo_node/srvn_tabs.c": (1, "a channel's row opens it"),
    "servo_node/srvn_test_draw.c": (
        2, "a choice, a channel's row while it has steps to show"),
    "servo_run/servo_drive_ready.c": (1, "SET V and SET A open the keypad"),
    "setup/sbk_draw.c": (1, "a backup's row"),
    "setup/settings_draw.c": (1, "an entry opens"),
    "supply/prog_registry.c": (2, "SEARCH, a programmer's row"),
    "supply/supply_draw.c": (2, "a programming port's box, a set point"),
}


def corners(files: dict[str, str],
            what: re.Pattern[str] = CORNER) -> dict[str, int]:
    """Counts the corners each file draws itself.

    Args:
        files: Per path under shared/ui its source.
        what: The calls counted: CORNER, or KEY for the keys' outlines.

    Returns:
        Per path with one the number of calls, the parts' files left out.
    """
    found = {name: len(what.findall(COMMENT.sub("", text)))
             for name, text in files.items() if name not in PARTS}
    return {name: n for name, n in found.items() if n}


def held(name: str, n: int, entry: tuple[int, str], hint: str) -> str:
    """One file's count against its entry.

    Args:
        name: The file under shared/ui.
        n: How many calls it has.
        entry: The calls its entry holds and what they are; 0 for no entry.
        hint: What to do about a file without one.

    Returns:
        The line, "ok" or "FAIL" first.
    """
    want, what = entry
    if n == want:
        return f"ok   shared/ui/{name}: {n}, {what}"
    if want == 0:
        return f"FAIL shared/ui/{name}: {n} {hint}"
    return f"FAIL shared/ui/{name}: {n}, its entry holds {want}: {what}"


def check(files: dict[str, str] | None = None,
          own: dict[str, tuple[int, str]] | None = None,
          keys: dict[str, tuple[int, str]] | None = None) -> list[str]:
    """Holds every file's corners against OWN and its keys against KEYS.

    Args:
        files: Per path under shared/ui its source; None reads the tree's.
        own: The corners' entries; None takes OWN.
        keys: The keys' entries; None takes KEYS.

    Returns:
        A line a file with a corner and one a file with a key of its own,
        "FAIL" first where the table does not hold it.
    """
    if files is None:
        files = {p.relative_to(UI).as_posix(): p.read_text(encoding="utf-8")
                 for p in sorted(UI.rglob("*.c"))}
    lines = []
    for what, table, hint in (
            (CORNER, OWN if own is None else own,
             "corner(s) of its own; use ui_card(), ui_well() or "
             "ui_key_face()"),
            (KEY, KEYS if keys is None else keys,
             "key(s) without an entry in KEYS; what takes no press is "
             "ui_row_flat() or ui_well()")):
        found = corners(files, what)
        lines += [held(name, found.get(name, 0), table.get(name, (0, "")),
                       hint)
                  for name in sorted({*found, *table})]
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
    print(f"check_shapes: {len(lines)} entries, corners and keys")
    return 1 if args.check and failed else 0


if __name__ == "__main__":
    sys.exit(main())
