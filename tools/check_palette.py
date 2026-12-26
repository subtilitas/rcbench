#!/usr/bin/env python3
"""Hold the 4 colours of LOGS' comparison apart for colour-blind eyes.

LOGS' comparison of up to 4 files (shared/ui/logs/log_compare_int.h) gives each
file a colour: UI_C_TEXT, UI_C_VOLT, UI_C_POWER and UI_C_CURR.  This tool
reads the base palettes of both themes from shared/theme/ui_theme.c and
measures every pair of the 4 as the eye sees them:

- with normal colour vision;
- under protanopia, deuteranopia and tritanopia, each simulated at
  severity 1.0 with the matrices of Machado, Oliveira and Fernandes (2009)
  in linear RGB (red, green, blue);

as the CIE76 colour difference (Delta E, the distance in CIELAB, D65 white
point).  The tool fails when a pair is closer than MIN_DELTA_E (28) in any
of them.  The series colours of the plain plot (amber and green 9.1 apart
for a deuteranope on the dark theme) are the reason for the rule.

    tools/check_palette.py            each theme's closest pair a vision
    tools/check_palette.py --check    and exit 1 under MIN_DELTA_E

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

#: The comparison's colours, file 1 to file 4.
FILES = ("UI_C_TEXT", "UI_C_VOLT", "UI_C_POWER", "UI_C_CURR")
#: The least CIE76 difference between two of them in any vision.
MIN_DELTA_E = 28.0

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


def closest(palette: dict[str, tuple[int, int, int]],
            vision: str) -> tuple[float, str, str]:
    """Returns the closest pair of FILES' colours in one vision.

    Args:
        palette: A theme's colours.
        vision: A key of VISIONS.

    Returns:
        The difference and the two colour ids.
    """
    labs = {cid: seen(palette[cid], vision) for cid in FILES}
    return min((delta_e(labs[a], labs[b]), a, b)
               for a, b in itertools.combinations(FILES, 2))


def check(text: str | None = None) -> list[str]:
    """Measures every theme and vision.

    Args:
        text: The source of ui_theme.c; None reads the tree's.

    Returns:
        One line a theme and vision, "FAIL" in those under MIN_DELTA_E.
    """
    src = THEME.read_text(encoding="utf-8") if text is None else text
    lines = []
    for theme, palette in sorted(read_palettes(src).items()):
        missing = [cid for cid in FILES if cid not in palette]
        if missing:
            lines.append(f"FAIL {theme}: no {', '.join(missing)}")
            continue
        for vision in VISIONS:
            d, a, b = closest(palette, vision)
            mark = "FAIL" if d < MIN_DELTA_E else "ok  "
            lines.append(f"{mark} {theme:5} {vision:12} {d:5.1f}  {a} {b}")
    return lines


def main() -> int:
    """Runs the check.

    Returns:
        0, or 1 with --check when a pair is under MIN_DELTA_E.
    """
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("--check", action="store_true",
                    help="exit 1 when a pair is under MIN_DELTA_E")
    args = ap.parse_args()
    lines = check()
    for line in lines:
        print(line)
    failed = any(line.startswith("FAIL") for line in lines)
    return 1 if (args.check and (failed or not lines)) else 0


if __name__ == "__main__":
    sys.exit(main())
