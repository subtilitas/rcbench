#!/usr/bin/env python3
"""Write the colours of the web pages from the panel's table.

shared/theme/ui_theme.c is the one table of colours.  The pages name them by
role, as custom properties of CSS (Cascading Style Sheets), light by default
and dark where the browser asks for a dark scheme.  This tool writes

- web/shared/tokens.css, the tokens of the configurator, the web flasher, the
  log viewer and the inlay creator;
- the block between the two marks in help/site/help.css, for the help and the
  models from users, in privacy/index.html and in web/panel-sim/index.html;
- the sign ``rc`` as the icon of the browser's tab in every page of PAGES.

The Wi-Fi page of the panel holds its own copy of the colours
(shared/webaccess/wa_page.c), which test_wa_hl compares with the table; this
tool writes its icon and reads its colours.

Every pair of PAIRS, and of PANEL_PAIRS on the Wi-Fi page, has the contrast
named there
(Web Content Accessibility Guidelines 2.x), measured as
tools/check_palette.py measures the panel's.

    python3 tools/gen_web_tokens.py            # write the files
    python3 tools/gen_web_tokens.py --check    # exit 1 where one differs

SPDX-License-Identifier: MIT
"""

from __future__ import annotations

import argparse
import pathlib
import re
import sys
import urllib.parse

from check_palette import THEME, contrast, read_palettes

REPO = pathlib.Path(__file__).resolve().parent.parent

Rgb = tuple[int, int, int]

#: How much of a state's colour the ground of its note takes.
TINT = 0.10

#: The tokens: name, role of the table, and True for the role's tint on a card.
TOKENS = (
    ("bg", "UI_C_BG", False), ("surface", "UI_C_PANEL", False),
    ("key", "UI_C_PANEL_HI", False), ("well", "UI_C_PANEL_SUNK", False),
    ("ink", "UI_C_TEXT", False), ("muted", "UI_C_TEXT_DIM", False),
    ("border", "UI_C_EDGE", False), ("hair", "UI_C_GRID", False),
    ("accent", "UI_C_ACCENT", False),
    ("on-accent", "UI_C_TEXT_ON_FILL", False),
    ("danger", "UI_C_DANGER", False), ("danger-bg", "UI_C_DANGER", True),
    ("ok", "UI_C_OK", False), ("ok-bg", "UI_C_OK", True),
    ("note", "UI_C_ACCENT", False), ("note-bg", "UI_C_ACCENT", True),
    ("warn", "UI_C_WARN", False), ("warn-bg", "UI_C_WARN", True),
)
#: The names the help's sheet has for the same roles.
HELP = {"bg": "surface", "fg": "ink", "muted": "muted", "line": "hair",
        "panel": "well", "link": "accent", "on-link": "on-accent",
        "code-bg": "key"}

_GROUNDS = ("bg", "surface", "key", "well")
#: Inks, their grounds, and the least contrast in the light and the dark theme.
PAIRS = (
    (("ink", "muted"), _GROUNDS, 7.0, 4.5),
    (("accent", "danger", "ok", "warn", "note"), _GROUNDS, 4.5, 4.5),
    (("on-accent",), ("accent",), 4.5, 4.5),
    (("ink", "danger"), ("danger-bg",), 4.5, 4.5),
    (("ink", "ok"), ("ok-bg",), 4.5, 4.5),
    (("ink", "note"), ("note-bg",), 4.5, 4.5),
    (("ink", "warn"), ("warn-bg",), 4.5, 4.5),
    (("border", "accent"), ("bg", "surface"), 3.0, 3.0),
)

#: The same for the tokens ``--pg-`` of the Wi-Fi page.  A key that is held
#: (app.css, .btn.hold) has its word in fg on key and in ink on hold.
PANEL_PAIRS = (
    (("fg", "dim"), ("bg", "key"), 7.0, 4.5),
    (("faint",), ("bg",), 7.0, 4.5),
    (("hi", "warn"), ("bg",), 4.5, 4.5),
    (("on",), ("hi",), 4.5, 4.5),
    (("ink",), ("hold",), 4.5, 4.5),
)

#: The marks round the block in a file that holds more than the tokens.
START, END = "/* gen_web_tokens.py */", "/* /gen_web_tokens.py */"

TOKENS_CSS = "web/shared/tokens.css"
HELP_CSS = "help/site/help.css"
PRIVACY = "privacy/index.html"
#: The panel simulator's page: its block holds the tokens it names.
PANEL_SIM = "web/panel-sim/index.html"
PANEL_SIM_TOKENS = ("bg", "surface", "ink", "muted", "key", "border", "hair",
                    "accent", "on-accent", "warn", "danger")
#: The pages with an icon for the browser's tab.
PAGES = ("configurator/index.html", "flasher/index.html", "viewer/index.html",
         "inlay/index.html", "help/site/page.html", "web/panel-sim/index.html")
#: The panel's Wi-Fi page: the same sign, as one C string between two marks.
PANEL = "shared/webaccess/wa_page.c"
C_ICON = re.compile(r'(?<=/\* gen_web_tokens\.py: icon \*/\n)(?: +"[^\n]*"\n)*'
                    r'(?= */\* /gen_web_tokens\.py \*/)')
ICON = re.compile(r'<link rel="icon" href="[^"]*">')


def colours(theme: str) -> dict[str, Rgb]:
    """The tokens of one theme.

    Args:
        theme: ``light`` or ``dark``.

    Returns:
        Per token its red, green and blue.
    """
    table = read_palettes(THEME.read_text(encoding="utf-8"))[theme]
    card = table["UI_C_PANEL"]
    out = {}
    for name, role, tint in TOKENS:
        c = table[role]
        out[name] = tuple(
            round(a + (b - a) * TINT)
            for a, b in zip(card, c, strict=True)) if tint else c
    return out


def hexed(c: Rgb) -> str:
    """A colour as ``#rrggbb``.

    Args:
        c: Its red, green and blue.

    Returns:
        The text.
    """
    return "#%02x%02x%02x" % c


def block(names: dict[str, str]) -> str:
    """The two ``:root`` rules.

    Args:
        names: Per custom property the token it takes.

    Returns:
        The rules, a line a property.
    """
    def rules(theme: str, pad: str) -> str:
        c = colours(theme)
        return "".join(f"{pad}--{n}: {hexed(c[t])};\n"
                       for n, t in names.items()) + (
                           f"{pad}color-scheme: {theme};\n")
    return (":root {\n" + rules("light", "  ") + "}\n"
            "@media (prefers-color-scheme: dark) {\n  :root {\n"
            + rules("dark", "    ") + "  }\n}\n")


def icon() -> str:
    """The link to the sign: ``rc`` in the square tag, cut at two corners.

    Returns:
        The element with the picture inside it, so no page loads a file.  The
        name space of the picture has its "//" escaped: a page holds no
        address that a reader could take for a server's.
    """
    c = colours("dark")
    svg = ("<svg xmlns='http://www.w3.org/2000/svg' viewBox='0 0 32 32'>"
           f"<path fill='{hexed(c['accent'])}' "
           "d='M0 0h26l6 6v26H6l-6-6z'/>"
           f"<path fill='none' stroke='{hexed(c['on-accent'])}' "
           "stroke-width='4' d='M7 25V11m0 6q1-5 7-5M27 13.5q-9-3-9 5t9 5'/>"
           "</svg>")
    return ('<link rel="icon" href="data:image/svg+xml,'
            + urllib.parse.quote(svg, safe=" =:/'").replace("//", "%2F%2F")
            + '">')


def between(text: str, body: str, name: str) -> str:
    """Replaces the part of a file between the marks.

    Args:
        text: The file.
        body: The new part.
        name: The file's name, for the message.

    Returns:
        The file.

    Raises:
        SystemExit: The file has not both marks, in this order.
    """
    a, b = text.find(START), text.find(END)
    if a < 0 or b < a:
        raise SystemExit(f"{name}: no {START} ... {END}")
    return text[:a] + START + "\n" + body + text[b:]


def outputs() -> dict[str, str]:
    """Every file as it has to be.

    Returns:
        Per path from the repository's root its text.

    Raises:
        SystemExit: A file has no marks, or a page not one icon.
    """
    out = {TOKENS_CSS: (
        "/* The colour tokens of the web apps, from the panel's table: "
        "written by\n   tools/gen_web_tokens.py. The theme follows "
        "prefers-color-scheme.\n   An app adds the tokens only it uses after "
        "its own import of this file. */\n"
        + block({n: n for n, _, _ in TOKENS}))}
    for path, names in ((HELP_CSS, HELP),
                        (PRIVACY, {n: n for n in ("bg", "ink", "accent",
                                                  "on-accent")}),
                        (PANEL_SIM, {n: n for n in PANEL_SIM_TOKENS})):
        text = (REPO / path).read_text(encoding="utf-8")
        out[path] = between(text, block(names), path)
    for path in PAGES:
        # A page with a block as well takes its icon in the same text.
        text = out.get(path) or (REPO / path).read_text(encoding="utf-8")
        new, n = ICON.subn(lambda _: icon(), text)
        if n != 1:
            raise SystemExit(f"{path}: {n} icon links, 1 expected")
        out[path] = new
    text = (REPO / PANEL).read_text(encoding="utf-8")
    # Percent signs and single quotes only: no C escape.
    uri = re.search(r'href="([^"]*)"', icon()).group(1)
    link = f"<link rel=icon href=\\\"{uri}\\\">"
    parts = re.findall(r'(?:\\"|[^"\\]){1,54}', link)
    lines = "".join(f'{" " * 18}"{p}"\n' for p in parts)
    new, n = C_ICON.subn(lambda _: lines, text)
    if n != 1:
        raise SystemExit(f"{PANEL}: no marks for the icon")
    out[PANEL] = new
    return out


def panel_colours(theme: str) -> dict[str, Rgb]:
    """The tokens of the panel's Wi-Fi page as its source has them.

    Args:
        theme: ``light`` or ``dark``.

    Returns:
        Per token, without ``--pg-``, its red, green and blue.

    Raises:
        SystemExit: The page has not one block of tokens a theme.
    """
    text = (REPO / PANEL).read_text(encoding="utf-8")
    blocks = re.findall(r":root\{([^}]*--pg-bg[^}]*)\}", text)
    if len(blocks) != 2:
        raise SystemExit(f"{PANEL}: {len(blocks)} blocks of tokens, "
                         "2 expected")
    return {n: tuple(bytes.fromhex(v)) for n, v in re.findall(
        r"--pg-(\w+):#([0-9a-f]{6})(?![0-9a-f])",
        blocks[("light", "dark").index(theme)])}


def faults() -> list[str]:
    """The pairs under their contrast.

    Returns:
        A line a pair.
    """
    bad = []
    for theme, at in (("light", 2), ("dark", 3)):
        for c, pairs, pre in ((colours(theme), PAIRS, "--"),
                              (panel_colours(theme), PANEL_PAIRS, "--pg-")):
            for pair in pairs:
                for ink in pair[0]:
                    for ground in pair[1]:
                        got = contrast(c[ink], c[ground])
                        if got < pair[at]:
                            bad.append(f"{theme}: {pre}{ink} on {pre}{ground} "
                                       f"{got:.2f}, under {pair[at]}")
    return bad


def main() -> int:
    """Write the files, or compare them with what they have to be.

    Returns:
        1 on a difference or a pair under its limit, else 0.
    """
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("--check", action="store_true",
                    help="write nothing; exit 1 where a file differs")
    args = ap.parse_args()
    bad = faults()
    for path, text in outputs().items():
        file = REPO / path
        old = file.read_text(encoding="utf-8") if file.exists() else ""
        if old == text:
            continue
        if args.check:
            bad.append(f"{path} differs: run tools/gen_web_tokens.py")
        else:
            file.write_text(text, encoding="utf-8", newline="\n")
            print(f"wrote {path}")
    for line in bad:
        print(f"FAIL {line}")
    print(f"gen_web_tokens: {len(TOKENS)} tokens, {len(bad)} failure(s)")
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main())
