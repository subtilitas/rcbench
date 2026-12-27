#!/usr/bin/env python3
"""Hold the screens of `shared/ui` to their own files.

A screen is a `ui_screen_t` table behind a function that a header in
`shared/ui/include` declares: that header is the screen's.  This tool reads
the sources and fails on

- a table without `.invalidate`: the screen would keep its old colours after
  a change of theme or language;
- a press (`ui_press_down()` of ui_press.h) that no table's `.leave` drops: a
  finger held over a change of screen lifts on the next one, and the screen it
  pressed would take no other contact from then on;
- an include of a screen's header from another folder of `shared/ui`, or from
  the file of another screen's table, that OPEN below does not name with its
  reason.  The way into SETUP and back is settings_nav.h, no screen's header;
- an entry of OPEN that no include needs;
- two headers of one name under `shared/`: which one a file gets would depend
  on where it stands.

The router's tables, TABLES below, name every screen and may include them all.

    python3 tools/check_screens.py --check     exit 1 on a broken rule

SPDX-License-Identifier: MIT
"""

from __future__ import annotations

import argparse
import collections
import pathlib
import re
import sys
from typing import NamedTuple

REPO = pathlib.Path(__file__).resolve().parent.parent
#: The files that name every screen: the router's table and the Dial's.
TABLES = ("ui_router_screens.c", "ui_focus_screens.c")


class Open(NamedTuple):
    """A screen's header that others may include.

    Attributes:
        by: The folders of `shared/ui`, or single files, that include it.
        why: What they need of the screen.
    """

    by: tuple[str, ...]
    why: str


#: The headers of screens that other screens include.
OPEN = {
    "supply_screen.h": Open(
        ("frame", "motor", "prog_esc", "prog_servo", "receiver", "servo",
         "servo_run", "setup"),
        "the one state of the supply: its set points, the asks for ON and "
        "OFF, and what it reads"),
    "srvn_screen.h": Open(
        ("frame", "logs", "node_link", "plane", "servo", "servo_run"),
        "the servo node as last heard, and the test runs on its channels"),
    "outputs_screen.h": Open(
        ("motor", "node_link", "receiver", "servo", "setup", "supply",
         "layout_screen.c", "picker_screen.c"),
        "the one binding of pins and the way into OUTPUTS; LAYOUT and the "
        "board view show the same binding"),
    "outputs_node.h": Open(
        ("motor", "outputs", "servo_run"),
        "OUTPUTS' third view: the servo node's pins"),
    "picker_screen.h": Open(
        ("outputs_view.c",), "OUTPUTS' second view: the board"),
    "servo_screen.h": Open(
        ("frame", "label", "logs", "node_link", "outputs", "prog_servo",
         "receiver", "servo_run", "setup", "supply", "wireless"),
        "SERVO's one target and what runs on it"),
    "motor_screen.h": Open(
        ("prog_esc", "servo_node", "wireless"),
        "the throttle and the outputs it drives; the ESC programmers are "
        "pages of MOTOR & ESC"),
    "plane_screen.h": Open(
        ("logs", "servo", "servo_run", "setup"),
        "the batch that runs, a scanned id, and PLANE's name on its tile"),
    "log_viewer_screen.h": Open(
        ("files", "plane", "servo", "servo_node"),
        "GRAPH: LOGS opened on one run's file"),
    "files_screen.h": Open(
        ("logs", "motor"),
        "a text file opened, and the words for an error, a size and a time"),
    "balance_screen.h": Open(
        ("motor",), "the rotor and its blades, one for both BALANCE pages"),
    "wl_search.h": Open(
        ("label",), "SEARCH opened for the label printer"),
    "settings_screen.h": Open(
        ("controls", "label", "outputs", "wireless"),
        "SETUP's own rows and lists, which stand in these folders"),
    "upd_screen.h": Open(
        ("setup", "coproc_update_screen.c"),
        "the IOmcu's version, and the offer of its update"),
    "iomcu_screen.h": Open(
        ("coproc_update_screen.c",),
        "whether the hold that switches the image is still down"),
    "board_ask.h": Open(
        ("iomcu_screen.c",), "the question ASK AGAIN opens, and its answer"),
    "wifi_screen.h": Open(
        ("update",), "the views of PANEL UPDATE and of the Wi-Fi join"),
}

_COMMENT = re.compile(r"/\*.*?\*/|//[^\n]*", re.S)
_GIVES = re.compile(r"^const ui_screen_t \*(\w+)\(", re.M)
_TABLE = re.compile(r"\bconst ui_screen_t (\w+)\s*=\s*\{([^}]*)\}")
_FUNCTION = re.compile(r"^(\w[\w *]*[ *])(\w+)\([^;{}]*\)\s*"
                       r"\{([^\n]*\}$|.*?^\})", re.M | re.S)
_CALL = re.compile(r"\b(\w+)\s*\(")
_LEAVE = re.compile(r"\.leave\s*=\s*(?!NULL\b)(\w+)")
_DOWN = re.compile(r"\bui_press_down\(\s*&([\w.>-]+)")
_DROP = re.compile(r"\bui_press_(?:drop|lost)\(\s*&([\w.>-]+)")
_INCLUDE = re.compile(r'^\s*#\s*include\s+"([^"]+)"', re.M)


def read(path: pathlib.Path) -> str:
    """Returns a C file's text without its comments."""
    return _COMMENT.sub("", path.read_text(encoding="utf-8"))


def screens(ui: pathlib.Path) -> dict[str, tuple[str, set[str]]]:
    """Finds the screens' headers.

    Args:
        ui: `shared/ui`.

    Returns:
        Header name to its folder and the functions that give a table.
    """
    found = {}
    for path in sorted((ui / "include").rglob("*.h")):
        gives = set(_GIVES.findall(read(path)))
        if gives:
            found[path.name] = (path.parent.name, gives)
    return found


def check_tables(ui: pathlib.Path) -> list[str]:
    """Returns one line per table without `.invalidate`."""
    return [f"{path.relative_to(ui)}: {name} has no .invalidate"
            for path in sorted(ui.rglob("*.c"))
            for name, body in _TABLE.findall(read(path))
            if not re.search(r"\.invalidate\s*=\s*(?!NULL\b)\w", body)]


def functions(text: str) -> dict[str, tuple[bool, str]]:
    """Returns the functions a C file defines: whether static, and the body."""
    return {name: ("static" in head, body)
            for head, name, body in _FUNCTION.findall(text)}


def reached(ui_files: dict[str, dict[str, tuple[bool, str]]], file: str,
            name: str) -> list[tuple[str, str]]:
    """Follows the calls of a function through the sources.

    Args:
        ui_files: File to its functions, as functions() gives them.
        file: The file of the first function.
        name: Its name.

    Returns:
        File and body of every function reached, the first included.
    """
    shared = {fn: path for path, fns in ui_files.items()
              for fn, (static, _) in fns.items() if not static}
    seen, todo = {}, [(file, name)]
    while todo:
        path, fn = todo.pop()
        path = path if fn in ui_files[path] else shared.get(fn, "")
        if not path or (path, fn) in seen:
            continue
        seen[path, fn] = body = ui_files[path][fn][1]
        todo += [(path, call) for call in _CALL.findall(body)]
    return [(path, body) for (path, _), body in seen.items()]


def check_presses(ui: pathlib.Path) -> list[str]:
    """Returns one line per press that no table's `.leave` drops.

    A press is named by its file and the expression ui_press_down() takes.
    When its file holds a table, that table's own `.leave` must drop it.
    """
    texts = {str(path.relative_to(ui)): read(path)
             for path in sorted(ui.rglob("*.c"))}
    ui_files = {path: functions(text) for path, text in texts.items()}
    drops = {}
    for path, text in texts.items():
        for _, body in _TABLE.findall(text):
            leave = _LEAVE.search(body)
            drops.setdefault(path, []).append(
                {(at, press) for at, code in
                 (reached(ui_files, path, leave[1]) if leave else [])
                 for press in _DROP.findall(code)})
    problems = []
    for path, text in texts.items():
        for press in sorted(set(_DOWN.findall(text))):
            own = drops.get(path)
            ok = (all((path, press) in one for one in own) if own else
                  any((path, press) in one
                      for many in drops.values() for one in many))
            if not ok:
                problems.append(f"{path}: no .leave drops the press {press} "
                                "(ui_press_drop() or ui_press_lost())")
    return problems


def check_includes(ui: pathlib.Path,
                   allowed: dict[str, Open] | None = None) -> list[str]:
    """Holds the includes of the screens' headers to a list.

    Args:
        ui: `shared/ui`.
        allowed: The list; OPEN when None.

    Returns:
        One line per include it does not name and per entry none needs.
    """
    allowed = OPEN if allowed is None else allowed
    heads = screens(ui)
    problems = []
    used = set()
    for path in sorted(ui.rglob("*.[ch]")):
        if path.name in TABLES:
            continue
        text = read(path)
        own = set(_GIVES.findall(text)) if path.suffix == ".c" else set()
        for name in map(posix_name, _INCLUDE.findall(text)):
            if name not in heads:
                continue
            folder, gives = heads[name]
            here = path.parent.name
            if here == folder and (not own or own & gives):
                continue
            who = path.name if here == folder else here
            if who in allowed.get(name, Open((), "")).by:
                used.add((name, who))
                continue
            problems.append(
                f"{path.relative_to(ui)} includes {name}, another screen's: "
                "the ways into SETUP and back are settings_nav.h; else name "
                "the need in OPEN")
    problems += [f"OPEN: {name} by {who}: no include needs it"
                 for name, entry in allowed.items() for who in entry.by
                 if (name, who) not in used]
    return problems


def posix_name(include: str) -> str:
    """Returns the file name at the end of an include's path."""
    return include.rsplit("/", 1)[-1]


def check_names(shared: pathlib.Path) -> list[str]:
    """Returns one line per name that several headers have."""
    by_name = collections.defaultdict(list)
    for path in sorted(shared.rglob("*.h")):
        by_name[path.name].append(str(path.relative_to(shared)))
    return [f"{len(paths)} headers are named {name}: {', '.join(paths)}"
            for name, paths in by_name.items() if len(paths) > 1]


def check(shared: pathlib.Path) -> list[str]:
    """Returns every problem, empty when all rules hold.

    Args:
        shared: The folder `shared`.
    """
    ui = shared / "ui"
    return (check_tables(ui) + check_presses(ui) + check_includes(ui)
            + check_names(shared))


def main() -> int:
    """Prints the problems.

    Returns:
        The exit status: 1 with a problem.
    """
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("--check", action="store_true",
                    help="exit 1 on a broken rule")
    ap.parse_args()
    problems = check(REPO / "shared")
    for line in problems:
        print(line)
    return 1 if problems else 0


if __name__ == "__main__":
    sys.exit(main())
