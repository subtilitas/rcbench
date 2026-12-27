#!/usr/bin/env python3
"""Measure the contrast of every word the panel draws, in both themes.

The renderer of render_ui.py is built with GFX_TEXT_TRACE, draws every view of
SCREENS and FIT_ONLY in English in the dark and in the light theme, and
reports each string with its colour and the colour most pixels under it have.
This tool gives each pair of the two its contrast (Web Content Accessibility
Guidelines 2.x) and names both by their roles in shared/theme/ui_theme.c.

The limits: 4.5 to 1 for every word, 7 to 1 for UI_C_TEXT, UI_C_TEXT_DIM and
UI_C_TEXT_FAINT of the light theme, which is the theme for sunshine.  Free of
them are the label of a key that takes no press (UI_C_TEXT_OFF), never a fact,
and the pairs of ALLOWED, each with its reason.

A dimmed panel holds no limit: at 20% BRIGHTNESS no pair does.  There the
ink on a fill (STOP, an OFF, a warning, an ON) is the better of the theme's
two, measured on DIM_VIEWS views a fill at 20 and 50%.

    tools/ui_contrast.py            every pair under its limit
    tools/ui_contrast.py --all      every pair
    tools/ui_contrast.py --check    exit 1 with a pair under its limit

SPDX-License-Identifier: MIT
"""

from __future__ import annotations

import argparse
import collections
import concurrent.futures
import fnmatch
import os
import pathlib
import sys
import tempfile

sys.path.insert(0, str(pathlib.Path(__file__).resolve().parent))

import check_palette as cp  # noqa: E402
import render_ui  # noqa: E402

#: The least contrast of a word, and of the light theme's words and labels on a
#: surface; the ink of a fill is a word like any other.
LIMIT = cp.WORDS
LIMIT_SUN = cp.WORDS_SUN
#: The roles LIMIT_SUN is for.
SUN_ROLES = frozenset(cp.SUN_INKS)
#: The surfaces.
GROUNDS = frozenset(cp.GROUNDS)
#: The role of a dead key's label.
OFF_ROLE = "UI_C_TEXT_OFF"

#: The views each fill's ink is measured on while dimmed.
DIM_VIEWS = 12

#: Pairs under their limit that stay: a view's name (a pattern), the text (a
#: pattern) and why.
ALLOWED: tuple[tuple[str, str, str], ...] = (
    ("setup-backup-loaded", "HOLD 2s TO LOAD",
     "a dead key; the file loaded has set the other theme"),
    ("servo-kst-row-down", "96%", "the fill for as long as a finger is on it"),
    ("files-edit-see50", "DONE",
     "the keyboard at 50% over the text, the most SETUP offers"),
)


def unpack(px: int) -> tuple[int, int, int]:
    """Returns a 5-6-5 pixel as 8 bits a channel."""
    return (((px >> 11) & 31) * 255 // 31, ((px >> 5) & 63) * 255 // 63,
            (px & 31) * 255 // 31)


def pack(rgb: tuple[int, int, int]) -> int:
    """Returns 8-bit red, green and blue as a 5-6-5 pixel."""
    return (rgb[0] >> 3) << 11 | (rgb[1] >> 2) << 5 | rgb[2] >> 3


def read_pairs(trace: str) -> list[tuple[int, int, str]]:
    """Reads a trace's strings.

    Args:
        trace: The trace of a view; an "F" line starts a new frame, and the
            last frame counts.

    Returns:
        Each string's colour, the colour under it and its text.
    """
    out: list[tuple[int, int, str]] = []
    text = ""
    for line in trace.splitlines():
        if line == "F":
            out = []
        elif line.startswith("T "):
            text = line.split(" ", 13)[13]
        elif line.startswith("C "):
            fg, bg = line.split()[1:3]
            out.append((int(fg), int(bg), text))
    return out


def roles_of(palette: dict[str, tuple[int, int, int]]) -> dict[int, list[str]]:
    """Returns the roles each 5-6-5 colour of a theme stands for."""
    out: dict[int, list[str]] = collections.defaultdict(list)
    for role, rgb in palette.items():
        out[pack(rgb)].append(role)
    return out


def limit_of(theme: str, roles: list[str], ground: list[str]) -> float:
    """Returns the least contrast of a word in a colour of these roles.

    Args:
        theme: "dark" or "light".
        roles: The roles of the word's colour.
        ground: The roles of the colour under it.

    Returns:
        The limit; 0 for a dead key's label alone.
    """
    if roles == [OFF_ROLE]:
        return 0.0
    if theme == "light" and SUN_ROLES & set(roles) and GROUNDS & set(ground):
        return LIMIT_SUN
    return LIMIT


def allowed(view: str, text: str) -> bool:
    """Returns whether ALLOWED holds a view's text."""
    return any(fnmatch.fnmatchcase(view, v) and fnmatch.fnmatchcase(text, t)
               for v, t, _ in ALLOWED)


def judge(theme: str, drawn: dict[str, list[tuple[int, int, str]]],
          roles: dict[int, list[str]], every: bool = False) -> list[str]:
    """Judges a theme's strings.

    Args:
        theme: "dark" or "light".
        drawn: Per view, read_pairs()'s strings.
        roles: roles_of() the theme.
        every: Also the pairs that hold their limit.

    Returns:
        A line a pair of colours, "FAIL" first in one under its limit.
    """
    pairs: dict[tuple[int, int], list] = collections.defaultdict(
        lambda: [0, set(), set()])
    for view, strings in drawn.items():
        for fg, bg, text in strings:
            limit = limit_of(theme, roles.get(fg, []), roles.get(bg, []))
            low = cp.contrast(unpack(fg), unpack(bg)) < limit
            if low and allowed(view, text):
                continue
            if low or every:
                p = pairs[fg, bg]
                p[0] += 1
                p[1].add(view)
                p[2].add(text)

    def name(px: int) -> str:
        return "/".join(r[5:] for r in roles.get(px, [])) or f"#{px:04x}"

    lines = []
    for (fg, bg), (n, views, texts) in sorted(
            pairs.items(), key=lambda kv: (-kv[1][0], kv[0])):
        ratio = cp.contrast(unpack(fg), unpack(bg))
        limit = limit_of(theme, roles.get(fg, []), roles.get(bg, []))
        mark = "FAIL" if ratio < limit else "ok  "
        lines.append(f"{mark} {theme:5} {ratio:5.2f} {n:5} "
                     f"{name(fg)} on {name(bg)}: "
                     f"{', '.join(sorted(views)[:3])}: "
                     f"{', '.join(repr(t) for t in sorted(texts)[:3])}")
    return lines


def fill_views(drawn: dict[str, list[tuple[int, int, str]]],
               roles: dict[int, list[str]]) -> list[str]:
    """Returns DIM_VIEWS views with a word on it for each fill."""
    out: dict[str, None] = {}
    for fill in cp.FILLS:
        with_it = [view for view, strings in sorted(drawn.items())
                   if any(fill in roles.get(bg, []) for _, bg, _ in strings)]
        out.update(dict.fromkeys(with_it[:DIM_VIEWS]))
    return list(out)


def judge_dim(theme: str, percent: int,
              drawn: dict[str, list[tuple[int, int, str]]],
              palette: dict[str, tuple[int, int, int]]) -> list[str]:
    """Judges the inks on the fills of a dimmed panel.

    Args:
        theme: "dark" or "light".
        percent: The BRIGHTNESS.
        drawn: Per view, read_pairs()'s strings at that BRIGHTNESS.
        palette: The theme's colours at 100%.

    Returns:
        A "FAIL" line a word whose ink reads worse than the theme's other one.
    """
    def px(role: str) -> int:
        r, g, b = cp.pixel(palette[role], percent)
        return r << 11 | g << 5 | b

    inks = {px(i) for i in ("UI_C_TEXT", "UI_C_TEXT_ON_FILL")}
    fills = {px(f): f for f in cp.FILLS}
    bad: dict[tuple[int, int], tuple[str, str]] = {}
    for view, strings in drawn.items():
        for fg, bg, text in strings:
            if fg not in inks or bg not in fills:
                continue
            best = max(cp.contrast(unpack(i), unpack(bg)) for i in inks)
            if cp.contrast(unpack(fg), unpack(bg)) < cp.INK_SLACK * best:
                bad.setdefault((fg, bg), (view, text))
    return [f"FAIL {theme:5} at {percent}%: "
            f"{cp.contrast(unpack(fg), unpack(bg)):.2f} on {fills[bg]}, the "
            f"other ink reads better: {view}: {text!r}"
            for (fg, bg), (view, text) in sorted(bad.items())]


def draw(exe: pathlib.Path, tmp: pathlib.Path, theme: str,
         names: list[str] | None = None,
         percent: int = 100) -> dict[str, list[tuple[int, int, str]]]:
    """Draws every view in a theme.

    Args:
        exe: The renderer, built with the trace.
        tmp: A directory for its files.
        theme: "dark" or "light".
        names: The views; None draws every one.
        percent: The BRIGHTNESS.

    Returns:
        Per view, read_pairs()'s strings.
    """
    views = {**render_ui.SCREENS, **render_ui.FIT_ONLY}

    def one(name: str) -> tuple[str, list[tuple[int, int, str]]]:
        path = tmp / f"{name}-{theme}.trace"
        render_ui.render_one(exe, tmp, name, views[name][1], theme,
                             trace=path,
                             env={"RENDER_BRIGHTNESS": str(percent)})
        found = read_pairs(path.read_text(encoding="utf-8"))
        path.unlink()
        (tmp / f"{name}-en.ppm").unlink()
        return name, found

    with concurrent.futures.ThreadPoolExecutor(os.cpu_count()) as pool:
        return dict(pool.map(one, views if names is None else names))


def main() -> int:
    """Runs the measurement.

    Returns:
        0, or 1 with --check and a pair under its limit.
    """
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("--all", action="store_true",
                    help="list the pairs that hold their limit too")
    ap.add_argument("--check", action="store_true",
                    help="exit 1 with a pair under its limit")
    args = ap.parse_args()
    palettes = cp.read_palettes(cp.THEME.read_text(encoding="utf-8"))
    failed = 0
    with tempfile.TemporaryDirectory() as d:
        tmp = pathlib.Path(d)
        exe = render_ui.build(tmp, trace=True)
        for theme, palette in sorted(palettes.items()):
            drawn = draw(exe, tmp, theme)
            lines = judge(theme, drawn, roles_of(palette), args.all)
            for line in lines:
                print(line)
            bad = sum(line.startswith("FAIL") for line in lines)
            some = fill_views(drawn, roles_of(palette))
            for percent in cp.DIMS[:-1]:
                dim = judge_dim(theme, percent,
                                draw(exe, tmp, theme, some, percent), palette)
                for line in dim:
                    print(line)
                bad += len(dim)
            failed += bad
            print(f"{theme}: {len(drawn)} views, "
                  f"{sum(map(len, drawn.values()))} words, "
                  f"{bad} pairs under their limit")
    return 1 if args.check and failed else 0


if __name__ == "__main__":
    sys.exit(main())
