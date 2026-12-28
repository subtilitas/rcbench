#!/usr/bin/env python3
"""Hold the palette of both themes to its limits.

It reads the base palettes from shared/theme/ui_theme.c and checks

- the contrast (Web Content Accessibility Guidelines 2.x) of every ink on every
  ground it is drawn on (PAIRS): 4.5 to 1 for a word, 7 to 1 for the text,
  labels and notes of the light theme, the theme for sunshine, and 3 to 1 for
  the edge of a card;
- the distance of colours that stand for different things (APART): the four
  files LOGS compares, the quantities, a quantity and a state;
- that no screen writes a colour of its own: a GFX_RGB in shared/ui stands in
  LITERALS with its reason, or fails.  The nodes and the Dial draw with
  the dark theme's roles: the same for their folders and NODE_LITERALS.

A distance is the CIE76 colour difference (Delta E, the distance in CIELAB, D65
white point) in the vision where it is least: normal, protanopia, deuteranopia
and tritanopia, each simulated at severity 1.0 with the matrices
of Machado, Oliveira and Fernandes (2009) in linear RGB (red, green, blue).

What the screens draw is measured by tools/ui_contrast.py.

    tools/check_palette.py            the least contrast and distances
    tools/check_palette.py --check    and exit 1 under a limit

The ink ui_fill_ink() takes on a fill is checked at 20, 50 and 100%
BRIGHTNESS: it reads as well as the better of the theme's two inks.

The brightness and contrast settings scale the palette at run time; the
figures are the base palette's.

SPDX-License-Identifier: MIT
"""

from __future__ import annotations

import argparse
import itertools
import pathlib
import re
import sys

ROOT = pathlib.Path(__file__).resolve().parent.parent
THEME = ROOT / "shared" / "theme" / "ui_theme.c"

UI = ROOT / "shared" / "ui"

#: The least contrast: a word, a word of the light theme, a card's edge.
WORDS = 4.5
WORDS_SUN = 7.0
EDGES = 3.0

#: The surfaces words stand on.
GROUNDS = ("UI_C_BG", "UI_C_PANEL", "UI_C_PANEL_HI", "UI_C_PANEL_SUNK")
#: The inks that hold WORDS_SUN in the light theme.
SUN_INKS = ("UI_C_TEXT", "UI_C_TEXT_DIM", "UI_C_TEXT_FAINT")
#: The colours of the quantities, one each on every device.
QUANTITIES = ("UI_C_VOLT", "UI_C_CURR", "UI_C_POWER", "UI_C_RPM")
#: The comparison's colours, file 1 to file 4.
FILES = ("UI_C_FILE_1", "UI_C_FILE_2", "UI_C_FILE_3", "UI_C_FILE_4")
#: The states a word tells.
STATES = ("UI_C_OK", "UI_C_WARN", "UI_C_DANGER")
#: The inks that are words on every surface.
INKS = (*SUN_INKS, "UI_C_ACCENT", *STATES)

#: Inks and the grounds each is drawn on.  UI_C_TEXT_OFF, the label of a key
#: that takes no press and never a fact, has no limit.
PAIRS = (
    (INKS, GROUNDS),
    ((*QUANTITIES, "UI_C_TEMP", "UI_C_MEASURED", *FILES),
     ("UI_C_BG", "UI_C_PANEL", "UI_C_PANEL_SUNK")),
    (("UI_C_TEXT_ON_FILL",), ("UI_C_ACCENT", "UI_C_OK", "UI_C_DANGER_FILL")),
)
#: The amber fill's ink: the page's in the light theme, whose amber is bright.
AMBER_INK = {"dark": "UI_C_TEXT_ON_FILL", "light": "UI_C_TEXT"}

#: The BRIGHTNESS steps the inks of a fill are checked at, percent.
DIMS = (20, 50, 100)
#: The fills that carry a word: STOP and every OFF, a warning, an ON, the act.
FILLS = ("UI_C_DANGER_FILL", "UI_C_WARN_FILL", "UI_C_OK", "UI_C_ACCENT")
#: How far under the better ink's contrast the ink of a fill may be.
INK_SLACK = 0.98

#: Linear-RGB matrices, severity 1.0 (Machado et al. 2009).
VISIONS = {
    "normal": ((1.0, 0.0, 0.0), (0.0, 1.0, 0.0), (0.0, 0.0, 1.0)),
    "protanopia": ((0.152286, 1.052583, -0.204868),
                   (0.114503, 0.786281, 0.099216),
                   (-0.003882, -0.048116, 1.051998)),
    "deuteranopia": ((0.367322, 0.860646, -0.227968),
                     (0.280085, 0.672501, 0.047413),
                     (-0.011820, 0.042940, 0.968881)),
    "tritanopia": ((1.255528, -0.076749, -0.178779),
                   (-0.078411, 0.930809, 0.147602),
                   (0.004733, 0.691367, 0.303900)),
}

#: Groups whose colours stand apart, the least distance of two of them and the
#: visions it holds in.  A state always has its word or its sign beside it, and
#: a quantity its unit: their distance counts for normal vision.
APART = (
    ("files", FILES, FILES, 28.0, tuple(VISIONS)),
    ("quantities", QUANTITIES, QUANTITIES, 28.0,
     tuple(VISIONS)),
    ("a temperature", ("UI_C_TEMP",), QUANTITIES, 22.0, tuple(VISIONS)),
    ("a command and its measurement", ("UI_C_ACCENT",), ("UI_C_MEASURED",),
     40.0, ("normal",)),
    ("a command and its measurement", ("UI_C_ACCENT",), ("UI_C_MEASURED",),
     11.0, tuple(VISIONS)),
    ("a quantity and a state", (*QUANTITIES, "UI_C_TEMP"), STATES, 23.0,
     ("normal",)),
)

#: The files of shared/ui that hold colours of their own, and why.
LITERALS = {
    "outputs/picker_draw.c": "the picture of the module: board, pads, pins",
    "outputs/picker_screen_int.h": "the picture of the module: its keys",
}


#: Where the nodes' and the Dial's screens are drawn.
NODE_DIRS = ("firmware/node/main", "shared/dial")
#: A colour written in numbers, or gfx.h's black and grey.  Its white stays:
#: a pressed face and a key's hairline are blended toward it.
NUMBERS = re.compile(r"GFX_RGB\(\s*\d|GFX_(?:GREY|BLACK|RED|GREEN|BLUE)\b")
#: Their files with a colour of their own, and why.
NODE_LITERALS: dict[str, str] = {}


def read_palettes(text: str) -> dict[str, dict[str, tuple[int, int, int]]]:
    """Reads the base palettes of ui_theme.c.

    Args:
        text: The source of ui_theme.c.

    Returns:
        Per theme ("dark", "light"), each colour id's 8-bit RGB.
    """
    out: dict[str, dict[str, tuple[int, int, int]]] = {}
    for theme, body in re.findall(
            r"\[UI_THEME_(DARK|LIGHT)\]\s*=\s*\{(.*?)\n\s*\},", text, re.S):
        colours = {}
        for cid, r, g, b in re.findall(
                r"\[(UI_C_\w+)\]\s*=\s*\{\s*(\d+),\s*(\d+),\s*(\d+)\s*\}",
                body):
            colours[cid] = (int(r), int(g), int(b))
        out[theme.lower()] = colours
    return out


def _linear(c: float) -> float:
    """Returns an sRGB channel of 0 to 255 in linear light, 0 to 1."""
    c /= 255.0
    return c / 12.92 if c <= 0.04045 else ((c + 0.055) / 1.055) ** 2.4


def _lab(rgb: tuple[float, float, float]) -> tuple[float, float, float]:
    """Returns linear RGB, 0 to 1, as CIELAB under D65."""
    r, g, b = rgb
    x = (0.4124 * r + 0.3576 * g + 0.1805 * b) / 0.95047
    y = 0.2126 * r + 0.7152 * g + 0.0722 * b
    z = (0.0193 * r + 0.1192 * g + 0.9505 * b) / 1.08883

    def f(t: float) -> float:
        return t ** (1.0 / 3.0) if t > 0.008856 else 7.787 * t + 16.0 / 116.0

    fx, fy, fz = f(x), f(y), f(z)
    return (116.0 * fy - 16.0, 500.0 * (fx - fy), 200.0 * (fy - fz))


def seen(rgb: tuple[int, int, int], vision: str) -> tuple[float, float, float]:
    """Returns a colour in CIELAB as one vision sees it.

    Args:
        rgb: The colour, 8 bits a channel.
        vision: A key of VISIONS.

    Returns:
        L*, a*, b*.
    """
    m = VISIONS[vision]
    lin = [_linear(float(c)) for c in rgb]
    sim = [min(1.0, max(0.0, sum(m[i][j] * lin[j] for j in range(3))))
           for i in range(3)]
    return _lab((sim[0], sim[1], sim[2]))


def delta_e(a: tuple[float, float, float],
            b: tuple[float, float, float]) -> float:
    """Returns the CIE76 difference of two CIELAB colours."""
    return sum((p - q) ** 2 for p, q in zip(a, b, strict=True)) ** 0.5


def contrast(a: tuple[int, int, int], b: tuple[int, int, int]) -> float:
    """Returns the contrast of two 8-bit colours, 1 to 21."""
    la, lb = (0.2126 * _linear(c[0]) + 0.7152 * _linear(c[1])
              + 0.0722 * _linear(c[2]) for c in (a, b))
    return (max(la, lb) + 0.05) / (min(la, lb) + 0.05)


def pixel(rgb: tuple[int, int, int], percent: int = 100,
          ) -> tuple[int, int, int]:
    """Returns a colour's 5-6-5 channels at a BRIGHTNESS."""
    r, g, b = (v * percent // 100 for v in rgb)
    return r >> 3, g >> 2, b >> 3


def shown(rgb: tuple[int, int, int], percent: int) -> tuple[int, int, int]:
    """Returns a colour as the panel shows it at a BRIGHTNESS, 8 bits."""
    r, g, b = pixel(rgb, percent)
    return r * 255 // 31, g * 255 // 63, b * 255 // 31


def read_rule(text: str) -> tuple[list[int], list[int], int]:
    """Reads what ui_fill_ink() of ui_widgets.c counts with.

    Args:
        text: The source of ui_widgets.c.

    Returns:
        The light of a 5-bit and of a 6-bit channel, and the glass's share:
        one part in so many of full white's.
    """
    tables = [[int(v) for v in re.findall(r"\d+", body)]
              for body in re.findall(r"k_light[56]\[\d+\] = \{(.*?)\};", text,
                                     re.S)]
    share = re.search(r"GLASS_LIGHT \(65535u \* 10000u / (\d+)u\)", text)
    if len(tables) != 2 or share is None:
        return [], [], 0
    return tables[0], tables[1], int(share.group(1))


def check_inks(palettes: dict[str, dict[str, tuple[int, int, int]]],
               text: str | None = None) -> list[str]:
    """Checks the ink ui_fill_ink() takes on each fill, dimmed as well.

    Args:
        palettes: read_palettes()'s.
        text: The source of ui_widgets.c; None reads the tree's.

    Returns:
        A line a theme, fill and step of DIMS, "FAIL" first where the other
        ink reads better.
    """
    if text is None:
        text = (UI / "controls" / "ui_widgets.c").read_text(encoding="utf-8")
    five, six, share = read_rule(text)
    if (len(five), len(six)) != (32, 64) or not share:
        return ["FAIL ui_widgets.c: no k_light5, k_light6 or GLASS_LIGHT"]
    glass = 65535 * 10000 // share

    def light(rgb: tuple[int, int, int], percent: int) -> int:
        r, g, b = pixel(rgb, percent)
        return 2126 * five[r] + 7152 * six[g] + 722 * five[b] + glass

    lines = []
    for theme, palette in sorted(palettes.items()):
        inks = ("UI_C_TEXT", "UI_C_TEXT_ON_FILL")
        if not {*inks, *FILLS} <= set(palette):
            continue            # check_theme() names what is missing
        for fill, percent in itertools.product(FILLS, DIMS):
            t, o, f = (light(palette[c], percent) for c in (*inks, fill))
            bright = f * f > t * o
            ink = inks[1] if bright == (t > o) else inks[0]
            ratio = {i: contrast(shown(palette[i], percent),
                                 shown(palette[fill], percent)) for i in inks}
            mark = ("FAIL" if ratio[ink] < INK_SLACK * max(ratio.values())
                    else "ok  ")
            lines.append(f"{mark} {theme:5} {ratio[ink]:5.2f} of "
                         f"{max(ratio.values()):4.2f}  {ink} on {fill} at "
                         f"{percent}%")
    return lines


def closest(palette: dict[str, tuple[int, int, int]], a: tuple[str, ...],
            b: tuple[str, ...], visions: tuple[str, ...] = tuple(VISIONS),
            ) -> tuple[float, str, str, str]:
    """Returns the closest pair of two groups of colours.

    Args:
        palette: A theme's colours.
        a: The first group's ids.
        b: The second's; the first's for the pairs within it.
        visions: The keys of VISIONS to look with.

    Returns:
        The difference, the vision and the two colour ids.
    """
    pairs = (itertools.combinations(a, 2) if a == b
             else itertools.product(a, b))
    return min((delta_e(seen(palette[p], v), seen(palette[q], v)), v, p, q)
               for p, q in pairs for v in visions)


def check_theme(theme: str,
                palette: dict[str, tuple[int, int, int]]) -> list[str]:
    """Checks one theme's contrasts and distances.

    Args:
        theme: "dark" or "light".
        palette: Its colours.

    Returns:
        One line a check, "FAIL" first in one under its limit.
    """
    pairs = [(ink, ground, WORDS_SUN if theme == "light" and ink in SUN_INKS
              else WORDS) for inks, grounds in PAIRS
             for ink in inks for ground in grounds]
    pairs.append((AMBER_INK[theme], "UI_C_WARN_FILL", WORDS))
    pairs += [("UI_C_EDGE", g, EDGES) for g in ("UI_C_BG", "UI_C_PANEL")]
    needed = ({p for pair in pairs for p in pair[:2]}
              | {c for _, a, b, *_ in APART for c in (*a, *b)})
    missing = sorted(needed - set(palette))
    if missing:
        return [f"FAIL {theme}: no {', '.join(missing)}"]
    lines = []
    for ink, ground, limit in pairs:
        ratio = contrast(palette[ink], palette[ground])
        mark = "FAIL" if ratio < limit else "ok  "
        lines.append(f"{mark} {theme:5} {ratio:5.2f} of {limit:3.1f}  "
                     f"{ink} on {ground}")
    for what, a, b, limit, visions in APART:
        d, vision, p, q = closest(palette, a, b, visions)
        mark = "FAIL" if d < limit else "ok  "
        lines.append(f"{mark} {theme:5} {d:5.1f} of {limit:3.0f}  {what}: "
                     f"{p} {q}, {vision}")
    return lines


def check_literals(files: dict[str, str] | None = None) -> list[str]:
    """Finds colours a screen writes itself.

    Args:
        files: Per path under shared/ui its source; None reads the tree's.

    Returns:
        A "FAIL" line a file with a GFX_RGB that LITERALS does not hold, and
        an entry of LITERALS whose file holds none.
    """
    if files is None:
        files = {p.relative_to(UI).as_posix(): p.read_text(encoding="utf-8")
                 for p in sorted(UI.rglob("*.[ch]"))}
    found = {name for name, text in files.items() if "GFX_RGB(" in text}
    return ([f"FAIL shared/ui/{name}: a colour of its own; use a role of "
             "ui_theme.h" for name in sorted(found - set(LITERALS))]
            + [f"FAIL LITERALS: shared/ui/{name} holds no colour"
               for name in sorted(set(LITERALS) - found)])


def check_nodes(files: dict[str, str] | None = None) -> list[str]:
    """Finds colours that a node's or the Dial's screen writes itself.

    Args:
        files: Per path from the repository's root its source; None reads
            the tree's.

    Returns:
        A "FAIL" line a file with a colour of numbers that NODE_LITERALS
        does not hold, and an entry of it whose file holds none.
    """
    if files is None:
        files = {p.relative_to(ROOT).as_posix(): p.read_text(encoding="utf-8")
                 for d in NODE_DIRS
                 for p in sorted((ROOT / d).rglob("*.[ch]"))}
    found = {name for name, text in files.items() if NUMBERS.search(text)}
    return ([f"FAIL {name}: a colour of its own; use a role of nui.h"
             for name in sorted(found - set(NODE_LITERALS))]
            + [f"FAIL NODE_LITERALS: {name} holds no colour"
               for name in sorted(set(NODE_LITERALS) - found)])


def check(text: str | None = None) -> list[str]:
    """Checks every theme.

    Args:
        text: The source of ui_theme.c; None reads the tree's.

    Returns:
        check_theme()'s lines, the dark theme's first.
    """
    src = THEME.read_text(encoding="utf-8") if text is None else text
    return [line for theme, palette in sorted(read_palettes(src).items())
            for line in check_theme(theme, palette)]


def main() -> int:
    """Runs the check.

    Returns:
        0, or 1 with --check when something is under its limit.
    """
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("--check", action="store_true",
                    help="exit 1 under a limit")
    args = ap.parse_args()
    lines = (check() + check_inks(read_palettes(
        THEME.read_text(encoding="utf-8")))
        + check_literals() + check_nodes())
    for line in lines:
        print(line)
    failed = any(line.startswith("FAIL") for line in lines)
    return 1 if (args.check and (failed or not lines)) else 0


if __name__ == "__main__":
    sys.exit(main())
