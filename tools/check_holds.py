#!/usr/bin/env python3
"""Hold every 2s hold of the panel to its flash and its colour, in the source.

A hold flashes as it fires: ui_hold_tick() starts the flash, the screen
steps it with ui_hold_flash_step() every frame and draws the button with
ui_action_hold(), ui_hold_button(), ui_hold_button_fill() or
ui_hold_ghost() (shared/ui/controls/ui_widgets.c).  A hold that is begun and
never stepped keeps its first phase, white, on the glass; one that is never
drawn through those calls shows no flash at all.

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

The two ESC sessions share a frame that has the hold (esc_frame.c), so a
session names its frame, `&ygp_s.t`, and not the hold.  Each frame begun by a
call in FRAMES below owes a draw and a step of that same frame in the files of
the session's own module: the frame's own functions do not count for it.

A hold that switches an output on, arms or starts a run is drawn by
ui_action_hold(), which gives it the fill and the fade of docs/Screens.md,
"Button colours".  A call that gives a hold its own fill, ui_hold_button()
or ui_hold_button_fill(), needs an entry in OWN_FILL below with what the
hold does instead.  The entry names the file, the function and the hold, and
counts the calls, so a second hold in a listed file fails.  Where the
function draws what its caller hands it, a label or a hold, the entry names
its callers too, each with its file: a CONNECT handed to the question page's
draw fails, and so does the draw of a page in another module.
ui_hold_ghost() draws the flash of a button that has gone, over whatever
fill the button had: each call needs an entry in GHOSTS, or a plain button
with a ghost over it would pass for a hold.  An entry the source does not
have fails, and so does a call that writes ui_action_fill() out by hand.

A 2s hold is a ui_hold_t: a change of its rule reaches every screen.  A file
that counts a hold itself takes the parts ui_hold_tick() and
ui_hold_button() are made of, PARTS below: the credit of a frame, the time
of the hold, the fade, the flash and its time.  Each one a file uses needs an
entry in HAND_MADE with what it is instead of a hold.

    tools/check_holds.py            each hold, its draw, step and fill
    tools/check_holds.py --check    and exit 1 when one is wrong

SPDX-License-Identifier: MIT
"""

from __future__ import annotations

import argparse
import pathlib
import re
import sys
from typing import NamedTuple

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


class Frame(NamedTuple):
    """The calls of a frame that has the hold of several screens.

    Attributes:
        draws: The calls that draw the hold's button; none that draws a flash
            over a button that has gone.
        step: The call that steps it.
    """

    draws: tuple[str, ...]
    step: str


#: The call that begins the hold of the frame it is handed: its other calls.
FRAMES = {
    "ef_hold_begin": Frame(("ef_action_hold", "ef_question_hold"), "ef_tick"),
}


class Own(NamedTuple):
    """What a hold with a fill of its own does.

    Attributes:
        why: What it does in place of switching on, arming or starting.
        calls: The calls that draw it, in that function.
        callers: The functions that call a function drawing what it is
            handed, as `file:function`; None for one that draws its own
            hold and label.
    """

    why: str
    calls: int = 1
    callers: tuple[str, ...] | None = None


#: Holds that switch nothing on, arm nothing and start no run, by (file,
#: function, path of the hold).  They keep the neutral fill, or the sunk one
#: of a question's page.
OWN_FILL = {
    ("busfault_screen.c", "render", "hold"): Own(
        "acknowledges a bus fault or goes back to the live bench, SAFE; "
        "from the danger's red to green"),
    ("esc_frame_draw.c", "ef_question_hold", "hold"): Own(
        "a question's page of the two ESC sessions: cyan for write and "
        "restore, red for read, leave, release, delete",
        callers=("esc_wire_draw.c:draw_page",
                 "yge_panel_draw.c:draw_page")),
    ("fmt_draw.c", "draw_side", "hold"): Own(
        "erases and formats the SD card, SAFE; to the danger's red"),
    ("iomcu_screen.c", "draw_install", "hold"): Own(
        "installs an image"),
    ("iomcu_screen.c", "draw_controls", "hold"): Own(
        "installs an image"),
    ("outputs_grid_draw.c", "outputs_unbind_draw", "clear"): Own(
        "clears the pin assignments"),
    ("plane_fine_draw.c", "hold_button", "h"): Own(
        "the way back to the old center",
        callers=("plane_fine_draw.c:draw_check",
                 "plane_fine_draw.c:draw_linkage",
                 "plane_fine_draw.c:pf_draw")),
    ("plane_pop.c", "draw_question", "hold"): Own(
        "OVERWRITE or DELETE of a plane's file"),
    ("sbk_draw.c", "draw_side", "hold"): Own(
        "loads a settings file"),
    ("scanner_code.c", "draw_side", "hold"): Own(
        "the scanner's factory reset"),
    ("servo_settings_draw.c", "draw_kx_value", "kx_hold()"): Own(
        "KST EXPERT MODE, a setting"),
    ("servo_settings_draw.c", "draw_warn_apply", "warn.hold"): Own(
        "applies a servo type or rate"),
    ("servo_settings_draw.c", "draw_ask_apply", "ask.hold"): Own(
        "applies a set point, red with the bolt on a live output; ON and "
        "START go through the action", calls=2),
    ("sprog_draw.c", "draw_entry_two", "list.hold"): Own(
        "takes a record off a list"),
    ("sprog_draw.c", "draw_page", "page.hold"): Own(
        "a question's page that neither connects nor moves the servo: red "
        "with sprog_page_cuts(), else cyan"),
    ("srvn_test_draw.c", "hv_hold", "idle"): Own(
        "HV SERVO, a choice of the run"),
    ("text_view_draw.c", "draw_question", "over"): Own(
        "OVERWRITE of a file"),
    ("ui_setlist_hold.c", "hold_button", "hold"): Own(
        "a row's calibration, pairing or forget; an ARM row goes "
        "through the action",
        callers=("ui_setlist_hold.c:sl_hold_draw",)),
    ("upd_c6.c", "upd_c6_render", "p.hold"): Own(
        "installs an image"),
    ("upd_dev.c", "upd_dev_render_page", "p.hold"): Own(
        "installs an image"),
    ("upd_prn.c", "upd_prn_render", "hold"): Own(
        "fetches the printer files"),
    ("upd_screen.c", "upd_hold_fill", "h"): Own(
        "installs an image",
        callers=("upd_remind.c:r_render",
                 "upd_single.c:render_coproc")),
    ("upd_wiz_view.c", "controls_render", "hold"): Own(
        "installs an image"),
    ("update_screen.c", "u_render", "hold"): Own(
        "installs an image"),
    ("wifi_screen.c", "hold_fill", "hold"): Own(
        "installs an upload or allows browser writes"),
    ("wl_search_draw.c", "draw_card", "unbind"): Own(
        "forgets a device"),
}

#: Flashes drawn over a button that has gone as its hold fired, by (file,
#: function, path of the hold): what went.
GHOSTS = {
    ("esc_stick_draw.c", "esc_stick_panel_render", "st.hold"):
        "RUN, as the warning goes",
    ("esc_stick_draw.c", "esc_stick_panel_render", "st.done"):
        "DONE, as its prompt goes",
    ("esc_frame_draw.c", "ef_draw_end", "hold"):
        "CONNECT or a question's hold, as its page goes",
    ("iomcu_screen.c", "render", "hold"):
        "an install, as its page goes",
    ("plane_batch_draw.c", "draw_hold", "hold"):
        "the hold that began the run, as STOP takes its place",
    ("plane_fine_draw.c", "pf_draw", "fine.hold"):
        "the hold that began the adjustment",
    ("sprog_draw.c", "sprog_render", "page.hold"):
        "a question's hold, as its page goes",
    ("sprog_draw.c", "sprog_render", "list.hold"):
        "a record's hold, as its list goes",
    ("srvn_screen.c", "render", "hold"):
        "a hold whose button went as it fired",
    ("text_view_draw.c", "text_view_render", "over"):
        "OVERWRITE, as the question goes",
    ("upd_wiz_view.c", "controls_render", "hold"):
        "an install, as its step goes",
}

#: What a hold is made of, in ui_widgets.c alone.
PARTS = ("ui_hold_credit", "UI_HOLD_S", "UI_HOLD_MAX_CREDIT_S",
         "ui_hold_fill", "ui_hold_flash", "ui_hold_flash_left",
         "UI_HOLD_FLASH_MS")

#: Files that take a part and count no 2s hold with it, by (file, part): why.
HAND_MADE = {
    ("servo_run.c", "UI_HOLD_S"):
        "asks whether the ui_hold_t of the caller fired",
    ("shot_hold.c", "ui_hold_credit"):
        "the screenshot's press of 1s in the band, which has no button",
    ("ui_band.c", "ui_hold_fill"):
        "STOP in its own red, from stop_hold.c's ui_hold_t",
    ("ui_band.c", "ui_hold_flash"):
        "STOP in its own red, from stop_hold.c's ui_hold_t",
    ("ui_setlist.c", "ui_hold_credit"):
        "the repeats of a held - or + key",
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


def check_frames(sources: dict[str, str]) -> list[str]:
    """Returns one line per frame begun without its session's draw or step.

    Args:
        sources: File name to source without comments.

    Returns:
        The problems, empty when each session draws and steps its frame.
    """
    problems = []
    for name, text in sources.items():
        mates = [t for n, t in sources.items() if module(n) == module(name)]
        for begin, frame in FRAMES.items():
            for args in calls(text, begin):
                of = split_args(args)[0]
                if re.match(r"\w+_t\s*\*", of):
                    continue        # the function itself, not a call
                handed_to = {d for d in (*frame.draws, frame.step)
                             for t in mates for a in calls(t, d)
                             if of in split_args(a)}
                if not handed_to.intersection(frame.draws):
                    problems.append(f"{name}: the hold of {of} is drawn by "
                                    f"none of {', '.join(frame.draws)}")
                if frame.step not in handed_to:
                    problems.append(f"{name}: the hold of {of} is not "
                                    f"stepped by {frame.step}")
    return problems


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
    return problems + check_frames(sources)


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


#: The start of a function's definition: its name, its parameters, its brace.
DEFINITION = re.compile(r"^(?:[A-Za-z_][\w \t*]*?)\b(\w+)\s*"
                        r"\(([^;{}]*)\)\s*\{", re.M)


def functions(text: str) -> list[tuple[str, str, str]]:
    """Returns the functions defined in @p text.

    Args:
        text: C source without comments.

    Returns:
        Each one's name, its parameters and its body.
    """
    found = []
    for m in DEFINITION.finditer(text):
        depth, i = 1, m.end()
        while i < len(text) and depth:
            depth += {"{": 1, "}": -1}.get(text[i], 0)
            i += 1
        found.append((m.group(1), m.group(2), text[m.end():i]))
    return found


def handed(params: str) -> bool:
    """Returns whether a function draws what its caller hands it.

    Args:
        params: Its parameters as written.

    Returns:
        True for a `const char *label` or a `ui_hold_t *` among them.
    """
    return re.search(r"\bui_hold_t\s*\*|\bconst char\s*\*\s*label\b",
                     params) is not None


def tally(ui: pathlib.Path, names: dict[str, int]) -> dict[tuple, list]:
    """Returns the calls of @p names by file, function and hold.

    Args:
        ui: The directory of the screens' sources.
        names: The calls, and the place of the hold among their arguments.

    Returns:
        (file, function, path of the hold) to its calls: each one's name and
        arguments, and the function's parameters.
    """
    found: dict[tuple, list] = {}
    for p in sorted(ui.rglob("*.c")):
        if p.name == "ui_widgets.c":
            continue
        text = strip_comments(p.read_text(encoding="utf-8"))
        for fn, params, body in functions(text):
            for name, at in names.items():
                for args in calls(body, name):
                    parts = split_args(args)
                    if len(parts) <= at:
                        continue
                    # `mine ? &sn.hold : &idle` ends in the plain one's name.
                    path = path_of(parts[at].rsplit(":", 1)[-1])
                    found.setdefault((p.name, fn, path), []).append(
                        (name, args, params))
    return found


def callers_of(ui: pathlib.Path, file: str, name: str) -> tuple[str, ...]:
    """Returns the functions that call @p name, each with its file.

    A static function is looked for in its file's module, any other in every
    file.

    Args:
        ui: The directory of the screens' sources.
        file: The file that defines it.
        name: The function.

    Returns:
        `file:function`, sorted, each once.
    """
    found = set()
    own = strip_comments(next(ui.rglob(file)).read_text(encoding="utf-8"))
    static = re.search(rf"\bstatic\b[^;{{}}]*\b{name}\s*\(", own) is not None
    for p in ui.rglob("*.c"):
        if not static or module(p.name) == module(file):
            text = strip_comments(p.read_text(encoding="utf-8"))
            found |= {f"{p.name}:{fn}" for fn, _, body in functions(text)
                      if calls(body, name)}
    return tuple(sorted(found))


def check_fills(ui: pathlib.Path = UI,
                own: dict[tuple[str, str, str], Own] | None = None,
                ghosts: dict[tuple[str, str, str], str] | None = None,
                ) -> list[str]:
    """Returns one line per hold whose fill is its caller's without a reason.

    Args:
        ui: The directory of the screens' sources.
        own: The holds that may have a fill of their own; None for OWN_FILL.
        ghosts: The flashes drawn over a button that has gone; None for
            GHOSTS.

    Returns:
        The problems, empty when every hold that switches on, arms or
        starts takes its fill from ui_action_hold().
    """
    own = OWN_FILL if own is None else own
    ghosts = GHOSTS if ghosts is None else ghosts
    problems = []
    drawn = tally(ui, FILLED)
    for (file, fn, path), found in drawn.items():
        at = f"{file}: {fn}(): {path}"
        entry = own.get((file, fn, path))
        if any("ui_action_fill" in args for _, args, _ in found):
            problems.append(f"{at} takes ui_action_fill() by hand: draw it "
                            "with ui_action_hold()")
        elif entry is None:
            problems.append(
                f"{at} is drawn by {found[0][0]}() with a fill of its own: a "
                "hold that switches on, arms or starts is drawn by "
                "ui_action_hold(), another needs its entry in OWN_FILL")
        elif len(found) != entry.calls:
            problems.append(f"{at} is drawn by {len(found)} calls with a "
                            f"fill of its own, OWN_FILL has {entry.calls}")
        elif handed(found[0][2]):
            who = callers_of(ui, file, fn)
            if who != tuple(sorted(entry.callers or ())):
                problems.append(f"{at} is handed over by {', '.join(who)}: "
                                "OWN_FILL names "
                                f"{', '.join(entry.callers or ('none',))}")
    problems += [f"OWN_FILL: {f}: {fn}() draws no {h} with a fill of its own"
                 for f, fn, h in own if (f, fn, h) not in drawn]
    flashes = tally(ui, {"ui_hold_ghost": 1})
    for key, found in flashes.items():
        if key not in ghosts or len(found) != 1:
            problems.append(
                f"{key[0]}: {key[1]}(): {key[2]} has {len(found)} "
                "ui_hold_ghost(): the flash of a button that has gone needs "
                "its entry in GHOSTS, a button that stands is drawn by "
                "ui_action_hold()")
    problems += [f"GHOSTS: {f}: {fn}() draws no ghost of {h}"
                 for f, fn, h in ghosts if (f, fn, h) not in flashes]
    return problems


def check_hand_made(ui: pathlib.Path = UI,
                    known: dict[tuple[str, str], str] | None = None,
                    ) -> list[str]:
    """Returns one line per part of a hold used outside ui_widgets.c.

    Args:
        ui: The directory of the screens' sources.
        known: The uses that are no hold of 2s; None for HAND_MADE.

    Returns:
        The problems, empty when every 2s hold is a ui_hold_t.
    """
    known = HAND_MADE if known is None else known
    used = set()
    for p in sorted(ui.rglob("*.c")):
        if p.name != "ui_widgets.c":
            text = strip_comments(p.read_text(encoding="utf-8"))
            used |= {(p.name, part) for part in PARTS
                     if re.search(r"\b" + part + r"\b", text)}
    return ([f"{f}: takes {part}: a 2s hold is a ui_hold_t, begun with "
             "ui_hold_begin() and counted by ui_hold_tick(); a timer that "
             "is none needs its entry in HAND_MADE"
             for f, part in sorted(used - known.keys())]
            + [f"HAND_MADE: {f} takes no {part}"
               for f, part in sorted(known.keys() - used)])


def main(argv: list[str] | None = None) -> int:
    """Prints the problems; with --check, fails on one."""
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("--check", action="store_true",
                    help="exit 1 when a hold lacks its draw, step or fill, "
                         "or is made by hand")
    args = ap.parse_args(argv)
    problems = check() + check_fills() + check_hand_made()
    for p in problems:
        print(p)
    if args.check and problems:
        print(f"{len(problems)} hold(s) without their flash or fill, or made "
              "by hand",
              file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
