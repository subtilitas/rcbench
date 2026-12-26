#!/usr/bin/env python3
"""Hold every 2s hold of the panel to its flash and its colour, in the source.

A hold flashes as it fires: ui_hold_tick() starts the flash, the screen
steps it with ui_hold_flash_step() every frame and draws the button with
ui_action_hold(), ui_hold_button(), ui_hold_button_fill() or
ui_hold_ghost() (shared/ui/ui_widgets.c).  A hold that is begun and never
stepped keeps its first phase, white, on the glass; one that is never drawn
through those calls shows no flash at all.

The check: every ui_hold_begin(&X, ...) in the C files of
shared/ui and its subfolders names a hold X, and so does every
servo_run_press(&X, ...), which begins the caller's hold.
Its path after the root, `arm` of `s.arm`, `page.hold` of `hp.page.hold`,
must appear as the last part of the hold argument of a ui_hold_flash_step()
call and of a ui_action_hold(), ui_hold_button(), ui_hold_button_fill() or
ui_hold_ghost() call in a file of the same module: the files that share the
name's first word (servo_*.c, kst_*.c, prog5v_*.c; sprog.c with sprog_*.c,
whose holds are `sprog_t.hold` and `sprog_t.page.hold`).  A function of the
module that takes a `ui_hold_t *` and hands it to one of those calls
counts as that call (upd_screen.c's hold_fill(), servo_screen_sweep.c's
flash_frame()), and
so does a function that hands it to such a function.
An element of an array of holds, `ea.hold[h]`, counts by the array's
name: one element drawn and stepped passes for all of them.
ui_widgets.c, which defines the calls, is not checked.  A hold drawn by
another module is an entry in EXCEPTIONS below, with the reason.

A hold that switches an output on, arms or starts a run is drawn by
ui_action_hold(), which gives it the fill and the fade of docs/Screens.md,
"Button colours".  A call that gives a hold its own fill, ui_hold_button()
or ui_hold_button_fill(), needs an entry in OWN_FILL below with what the
hold does instead; an entry without such a call fails too, and so does a
call that writes ui_action_fill() out by hand.

    tools/check_holds.py            each hold, its draw, step and fill
    tools/check_holds.py --check    and exit 1 when one is wrong

SPDX-License-Identifier: MIT
"""

from __future__ import annotations

import argparse
import pathlib
import re
import sys

import module_sources

ROOT = pathlib.Path(__file__).resolve().parent.parent
UI = ROOT / "shared" / "ui"

#: Holds drawn outside their module, by (file of the begin, path): why.
EXCEPTIONS = {
    ("stop_hold.c", "hold"): "STOP is drawn by ui_band.c's stop_body() "
                               "from stop_hold_flash_ms(), its own red and "
                               "frame around the flash",
    ("servo_run.c", "h"): "servo_run_press() begins its caller's hold: "
                          "each call of it is checked as a begin",
}

BEGINS = ("ui_hold_begin", "servo_run_press")

#: Holds that switch nothing on, arm nothing and start no run, by (file of
#: the draw, path of the hold): what they do.  They keep the neutral fill,
#: or the sunk one of a question's page.
OWN_FILL = {
    ("esc_wire_draw.c", "hold"): "a question's page: write, read, leave, "
                                 "release, delete, restore",
    ("yge_panel_draw.c", "hold"): "a question's page: read, leave, release",
    ("sprog_draw.c", "page.hold"): "a question's page that neither connects "
                                   "nor moves the servo",
    ("sprog_draw.c", "list.hold"): "takes a record off a list",
    ("servo_settings_draw.c", "kx_hold"): "KST EXPERT MODE, a setting",
    ("servo_settings_draw.c", "warn.hold"): "applies a servo type or rate",
    ("servo_settings_draw.c", "ask.hold"): "applies a set point; ON and "
                                           "START go through the action",
    ("srvn_test_draw.c", "idle"): "HV SERVO, a choice of the run",
    ("ui_setlist_hold.c", "hold"): "a row's calibration, pairing or forget; "
                                   "an ARM row goes through the action",
    ("wl_search_draw.c", "unbind"): "forgets a device",
    ("plane_pop.c", "hold"): "OVERWRITE or DELETE of a plane's file",
    ("plane_fine_draw.c", "h"): "the way back to the old center",
    ("text_view_draw.c", "over"): "OVERWRITE of a file",
    ("sbk_draw.c", "hold"): "loads a settings file",
    ("scanner_code.c", "hold"): "the scanner's factory reset",
    ("outputs_grid_draw.c", "clear"): "clears the pin assignments",
    ("iomcu_screen.c", "hold"): "installs an image",
    ("update_screen.c", "hold"): "installs an image",
    ("upd_screen.c", "h"): "installs an image",
    ("upd_wiz_view.c", "hold"): "installs an image",
    ("upd_c6.c", "p.hold"): "installs an image",
    ("upd_dev.c", "p.hold"): "installs an image",
    ("upd_prn.c", "hold"): "fetches the printer files",
    ("wifi_screen.c", "hold"): "installs an upload or allows browser writes",
}

DRAWS = ("ui_action_hold", "ui_hold_button", "ui_hold_button_fill",
         "ui_hold_ghost")

#: The calls that take the fill from their caller, and the place of the hold
#: among their arguments.
FILLED = {"ui_hold_button": 5, "ui_hold_button_fill": 2}
STEP = "ui_hold_flash_step"


def strip_comments(text: str) -> str:
    """Returns C source without its comments and string literals.

    Args:
        text: The source.

    Returns:
        The source, comments and strings blanked, lines kept.
    """
    out = re.sub(r"/\*.*?\*/", lambda m: "\n" * m.group(0).count("\n"),
                 text, flags=re.S)
    out = re.sub(r"//[^\n]*", "", out)
    return re.sub(r'"(?:\\.|[^"\\])*"', '""', out)


def calls(text: str, name: str) -> list[str]:
    """Returns the argument lists of every call of @p name in @p text.

    Args:
        text: C source without comments.
        name: The function.

    Returns:
        Each call's arguments, as written between its parentheses.
    """
    found = []
    for m in re.finditer(r"\b" + re.escape(name) + r"\s*\(", text):
        depth, i = 1, m.end()
        while i < len(text) and depth:
            depth += {"(": 1, ")": -1}.get(text[i], 0)
            i += 1
        found.append(text[m.end():i - 1])
    return found


def path_of(arg: str) -> str:
    """Returns the hold's path after its root: `page.hold` of `&hp.page.hold`.

    Args:
        arg: The hold argument as written.

    Returns:
        The path after the root, or the name itself for a plain variable;
        without an index at its end.
    """
    a = re.sub(r"(?:\s*\[[^\]]*\])+\s*$", "", arg).strip().lstrip("&").strip()
    parts = re.split(r"\.|->", a)
    return ".".join(parts[1:]) if len(parts) > 1 else parts[0]


def holds_arg(args: str, path: str) -> bool:
    """Returns whether a call's arguments name the hold @p path.

    Args:
        args: The call's arguments.
        path: The hold's path after its root.

    Returns:
        True when an argument ends in the path, after a `.` or `->`, or is
        a copy named as the path's last part.
    """
    tail = re.escape(path).replace(r"\.", r"(?:\.|->)")
    if re.search(r"(?:\.|->)" + tail + r"\b", args):
        return True
    return re.search(r"&\s*" + tail + r"\b", args) is not None


def wrappers(text: str, names: tuple[str, ...]) -> tuple[str, ...]:
    """Returns the functions of @p text that hand a hold to one of @p names.

    Args:
        text: C source without comments.
        names: The calls.

    Returns:
        The names of the functions that take a `ui_hold_t *` and pass it
        to one of @p names.
    """
    found = []
    for m in re.finditer(r"\b(\w+)\s*\(([^()]*\bui_hold_t\s*\*\s*(\w+)"
                         r"[^()]*)\)\s*\{", text):
        fn, param = m.group(1), m.group(3)
        depth, i = 1, m.end()
        while i < len(text) and depth:
            depth += {"{": 1, "}": -1}.get(text[i], 0)
            i += 1
        body = text[m.end():i]
        if any(re.search(r"\b" + re.escape(param) + r"\b", a)
               for n in names for a in calls(body, n)):
            found.append(fn)
    return tuple(found)


def closure(texts: list[str], names: tuple[str, ...]) -> tuple[str, ...]:
    """Returns @p names and every wrapper of them, wrappers of wrappers too.

    Args:
        texts: The module's sources without comments.
        names: The calls.

    Returns:
        The calls and their wrappers.
    """
    known = tuple(names)
    while True:
        more = tuple(w for t in texts for w in wrappers(t, known)
                     if w not in known)
        if not more:
            return known
        known += tuple(dict.fromkeys(more))


def module(name: str) -> str:
    """Returns a file's module: the first word of its name.

    The extension is left out, so sprog.c and sprog_draw.c are one module.
    """
    return name.removesuffix(".c").split("_", 1)[0]


def check(ui: pathlib.Path = UI) -> list[str]:
    """Returns one line per hold that lacks its draw or its step.

    Args:
        ui: The directory of the screens' sources.

    Returns:
        The problems, empty when every hold flashes.
    """
    files = sorted(ui.rglob("*.c"))
    sources = {p.name: strip_comments(p.read_text(encoding="utf-8"))
               for p in files if p.name != "ui_widgets.c"}
    # A reading that skips a folder would pass with its holds unchecked.
    root = ui.parent.parent
    problems = (module_sources.unread("shared/ui", files, root)
                if (ui / "CMakeLists.txt").is_file() else [])
    for name, text in sources.items():
        for args in (a for b in BEGINS for a in calls(text, b)):
            hold = args.split(",", 1)[0]
            if re.match(r"\s*ui_hold_t\b", hold):
                continue        # the function itself, not a call
            path = path_of(hold)
            if (name, path) in EXCEPTIONS:
                continue
            mates = [t for n, t in sources.items()
                     if module(n) == module(name)]
            draws = closure(mates, DRAWS)
            steps = closure(mates, (STEP,))
            drawn = any(holds_arg(a, path) for t in mates
                        for d in draws for a in calls(t, d))
            stepped = any(holds_arg(a, path) for t in mates
                          for d in steps for a in calls(t, d))
            if not drawn:
                problems.append(f"{name}: {hold.strip()} is drawn by none "
                                f"of {', '.join(DRAWS)}")
            if not stepped:
                problems.append(f"{name}: {hold.strip()} is not stepped by "
                                f"{STEP}")
    return problems


def split_args(args: str) -> list[str]:
    """Returns a call's arguments one by one.

    Args:
        args: The text between the call's parentheses.

    Returns:
        The arguments, stripped; a comma inside brackets separates none.
    """
    out, depth, cur = [], 0, ""
    for ch in args:
        depth += {"(": 1, "[": 1, "{": 1, ")": -1, "]": -1, "}": -1}.get(ch, 0)
        if ch == "," and depth == 0:
            out.append(cur.strip())
            cur = ""
        else:
            cur += ch
    return [*out, cur.strip()]


def check_fills(ui: pathlib.Path = UI,
                own: dict[tuple[str, str], str] | None = None) -> list[str]:
    """Returns one line per hold whose fill is its caller's without a reason.

    Args:
        ui: The directory of the screens' sources.
        own: The holds that may have a fill of their own; None for OWN_FILL.

    Returns:
        The problems, empty when every hold that switches on, arms or
        starts takes its fill from ui_action_hold().
    """
    own = OWN_FILL if own is None else own
    problems, seen = [], set()
    for p in sorted(ui.rglob("*.c")):
        if p.name == "ui_widgets.c":
            continue
        text = strip_comments(p.read_text(encoding="utf-8"))
        for name, at in FILLED.items():
            for args in calls(text, name):
                parts = split_args(args)
                if len(parts) <= at:
                    continue
                # `mine ? &sn.hold : &idle` ends in the plain one's name.
                path = path_of(parts[at].rsplit(":", 1)[-1])
                seen.add((p.name, path))
                if "ui_action_fill" in args:
                    problems.append(f"{p.name}: {path} takes ui_action_fill() "
                                    "by hand: draw it with ui_action_hold()")
                elif (p.name, path) not in own:
                    problems.append(
                        f"{p.name}: {path} is drawn by {name}() with a fill "
                        "of its own: a hold that switches on, arms or starts "
                        "is drawn by ui_action_hold(), another needs its "
                        "entry in OWN_FILL")
    problems += [f"OWN_FILL: {f} draws no {h} with a fill of its own"
                 for f, h in own if (f, h) not in seen]
    return problems


def main(argv: list[str] | None = None) -> int:
    """Prints the problems; with --check, fails on one."""
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("--check", action="store_true",
                    help="exit 1 when a hold lacks its draw, step or fill")
    args = ap.parse_args(argv)
    problems = check() + check_fills()
    for p in problems:
        print(p)
    if args.check and problems:
        print(f"{len(problems)} hold(s) without their flash or fill",
              file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
