#!/usr/bin/env python3
"""Hold the words of some screens to the text tables.

A word drawn from a C literal stays English in German.  On the panel's
SERVO NODE screens and in the YGE programmer's values every word comes from
shared/text/include/ui_text.def, on the nodes' own screens from it or from
node_text.def beside it, but for those of ENGLISH, which are the same in
German.  A word of ENGLISH that no file draws fails, so an exception does
not outlive its text.

The bench's states and the words that switch it (STATE_WORDS) fail as a
literal in every C file that draws (STATE_FILES): their German differs.

A text in English and German outside the tables fails in every C file of
firmware/ and shared/: a private array of pairs, or `de ? "..." : "..."`
(tools/textdb.py finds them).

    tools/check_literals.py            every hit, one per line
    tools/check_literals.py --check    and exit 1 if there is one

SPDX-License-Identifier: MIT
"""

from __future__ import annotations

import argparse
import pathlib
import re
import sys

from lib.git import tracked
import textdb

ROOT = pathlib.Path(__file__).resolve().parent.parent

#: The files the rule reads, as `git ls-files` patterns: in a subfolder of
#: shared/ui as well.
LITERAL_FILES = (
    ":(glob)shared/ui/**/srvn_*.c", ":(glob)shared/ui/**/wireless_srv.c",
    ":(glob)shared/ui/**/yge_panel_edit.c", "shared/ncore/ncore_latch.c",
    "firmware/node/main/board/node_ws185.c",
    # The nodes' own screens: the display and touch nodes', the servo node's.
    "firmware/node/main/screen/node_text.c",
    "firmware/node/main/screen/node_ui.c",
    "firmware/node/main/screen/node_view.c",
    "firmware/node/main/screen/node_gview.c",
    "firmware/node/main/board/node_light.c",
    "firmware/node/main/sensor/node_temp.c",
    ":(glob)firmware/node/main/screen/node_setup*.c",
    ":(glob)firmware/node/main/screen/node_bui*.c",
    ":(glob)firmware/node/main/screen/node_?face.c",
    "firmware/node/main/servo_screen/node_srv_view.c",
    "firmware/node/main/servo_screen/node_srv_draw.c",
    "firmware/node/main/servo_screen/node_srv_rail.c",
    "firmware/node/main/servo/node_srv_bind.c",
    "firmware/node/main/servo_screen/node_srv_bscr.c",
    "firmware/node/main/servo_screen/node_srv_menu.c",
    "firmware/node/main/servo_screen/node_srv_spl.c",
)
#: The words those files draw without the table: the same in German.
ENGLISH = {
    "the bench's states, controls and sources":
        ("STOP", "BENCH", "PASS", "PASS-THROUGH"),
    "a screen's title": ("SERVO NODE",),
    "protocols, makers and boards":
        ("KST", "HITEC", "HITEC D", "YGE", "ESC WIRE", "SERVO PWM",
         "MOTOR PWM", "PPM", "PWM", "BD", "DSHOT", "CORE2350B",
         "WAVESHARE", "INA228", "TMP1075"),
    "the nodes' key legends": ("DEL", "CLR", "OK", "ABC", "OPQ"),
    "the nodes' keyboards": ("ABCDEFGHIJKLMN", "OPQRSTUVWXYZ",
                             "QWERTYUIOPASDFGHJKLZXCVBNM"),
    "the servo node's marks: a source, a pin, the firmware":
        ("PT", "BN", "PG", "GP", "FW"),
    "the display node's name without one": ("RPN",),
    "the strip's cap and mode on the console":
        ("SCALED", "REFUSED", "TEMPERATURE", "POWER"),
    "a modeller's terms and column heads":
        ("BEC", "VIN", "CH", "PORT", "FRAMES", "DIFF"),
    "the rail's states, as the IOmcu's register names them":
        ("OFF", "ACK", "RAMP", "PORTS", "RUN", "HOLD", "FAULT"),
    "YGE's parameters, as its manual names them":
        ("DIRECTION", "F3C AUTOROTATION", "KEEP MAH", "BEC UP TO"),
    "a file's ending": ("TXT",),
}
#: Where a word of ENGLISH passes in some files only: the word, and the files
#: or the folder.
ONLY_IN = {"OFF": ("shared/ui/servo_node/srvn_model.c",
                   "firmware/node/main/board/node_light.c"),
           "POWER": ("firmware/node/main/board/node_light.c",),
           "SCALED": ("firmware/node/main/board/node_light.c",),
           "REFUSED": ("firmware/node/main/board/node_light.c",),
           "TEMPERATURE": ("firmware/node/main/board/node_light.c",),
           **{word: ("firmware/node/",) for word in (
               "BD", "INA228", "TMP1075", "DEL", "CLR", "OK", "ABC", "OPQ",
               "ABCDEFGHIJKLMN", "OPQRSTUVWXYZ",
               "QWERTYUIOPASDFGHJKLZXCVBNM", "PT", "BN", "PG", "GP", "FW",
               "RPN")}}

#: The files that draw: the panel's screens, the Dial's, the nodes'.
STATE_FILES = (
    ":(glob)shared/ui/**/*.c", ":(glob)shared/ui/**/*.h",
    ":(glob)shared/dial/**/*.c", ":(glob)shared/dial/**/*.h",
    ":(glob)firmware/node/main/screen/*.c",
    ":(glob)firmware/node/main/servo_screen/*.c",
)
#: Generated from the licences of other projects, which name ARM Ltd.
NOT_STATES = ("shared/ui/setup/about_gen.c",)
#: The words whose German is another: SAFE is SICHER or SIGNAL AUS.
STATE_WORDS = re.compile(r"(?<![A-Za-z])(?:SAFE|ARM|DISARM|ARMED|ARMING)"
                         r"(?![A-Za-z])")

#: A comment, or a string literal.
C_TOKEN = re.compile(r'/\*.*?\*/|//[^\n]*|"((?:[^"\\\n]|\\.)*)"', re.S)
#: A line whose literals no screen draws.
NOT_DRAWN = re.compile(r"^\s*#\s*include|ESP_LOG[EWID]\(|\bTAG\b")
#: A printf conversion, or a byte written as an escape.
CONVERSION = re.compile(r"%[-+ #0]*\d*(?:\.\d+)?(?:hh|h|ll|l|z)?[a-zA-Z%]"
                        r"|\\x[0-9A-Fa-f]{2}")


def drawn_files(patterns: tuple[str, ...], root: pathlib.Path) -> list[str]:
    """Returns the tracked files that match the patterns.

    Args:
        patterns: `git ls-files` patterns.
        root: The tree's root.

    Returns:
        The paths relative to root, sorted.
    """
    return [p for p in tracked(*patterns, root=root) if (root / p).is_file()]


def find_states(text: str) -> list[tuple[int, str]]:
    """Finds the state words a C file draws without the table.

    Args:
        text: The file's text.

    Returns:
        (line number, literal) a hit; a literal with a word in small
        letters is a log line or an assertion and is skipped.
    """
    lines = text.split("\n")
    hits = []
    for m in C_TOKEN.finditer(text):
        if m[1] is None:
            continue
        bare = CONVERSION.sub(" ", m[1])
        row = text.count("\n", 0, m.start())
        if (STATE_WORDS.search(bare) and not re.search(r"[a-z]{3}", bare)
                and not NOT_DRAWN.search(lines[row])):
            hits.append((row + 1, m[1]))
    return hits


def find_literals(path: str, text: str) -> list[tuple[int, str]]:
    """Finds the capital words a C file draws without the table.

    A literal with a word in small letters is a log line, a CSV head or an
    assertion, and is skipped, as are units.

    Args:
        path: The file's path.
        text: Its text.

    Returns:
        (line number, literal) a hit.
    """
    words = sorted((w for group in ENGLISH.values() for w in group
                    if path.startswith(ONLY_IN.get(w, (path,)))),
                   key=len, reverse=True)
    known = re.compile(r"(?<![A-Z])(?:" + "|".join(map(re.escape, words))
                       + r")(?![A-Z])")
    lines = text.split("\n")
    hits = []
    for m in C_TOKEN.finditer(text):
        if m[1] is None:
            continue
        row = text.count("\n", 0, m.start())
        bare = CONVERSION.sub(" ", m[1])
        if NOT_DRAWN.search(lines[row]) or re.search(r"[a-z]{3}", bare):
            continue
        if re.search(r"[A-ZÄÖÜ]{2}", known.sub(" ", bare)):
            hits.append((row + 1, m[1]))
    # A name in small letters raised for the screen is one too.
    hits += [(k + 1, "toupper()") for k, line in enumerate(lines)
             if "toupper(" in line]
    return hits


def check(root: pathlib.Path = ROOT) -> list[str]:
    """Reads every file of LITERAL_FILES.

    Args:
        root: The tree's root.

    Returns:
        One line a problem.
    """
    problems, drawn = [], ""
    problems += [f"tools/check_literals.py: {pattern} matches no file, so "
                 "its words are not read: correct the pattern"
                 for pattern in LITERAL_FILES
                 if not drawn_files((pattern,), root)]
    problems += [f"{path}:{row}: {lit!r} is drawn without the table, its "
                 "German is another word"
                 for path in drawn_files(STATE_FILES, root)
                 if path not in NOT_STATES
                 for row, lit in find_states(
                     (root / path).read_text(encoding="utf-8"))]
    for path in drawn_files(LITERAL_FILES, root):
        text = (root / path).read_text(encoding="utf-8")
        drawn += " ".join(m[1] for m in C_TOKEN.finditer(text) if m[1])
        problems += [f"{path}:{row}: {lit!r} is drawn without the table"
                     for row, lit in find_literals(path, text)]
    problems += [f"{t.path}:{t.line}: {t.en!r}, {t.de!r} is a pair outside "
                 "the text tables" for t in textdb.read_places(root)
                 if t.kind == "code"]
    problems += [f"tools/check_literals.py: ENGLISH holds {word!r}, which no "
                 "file draws" for words in ENGLISH.values() for word in words
                 if word not in drawn]
    return problems


def main() -> int:
    """Runs the check.

    Returns:
        0, or 1 with --check when there is a hit.
    """
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("--check", action="store_true",
                    help="exit 1 when there is a hit")
    args = ap.parse_args()
    textdb.require_tables(ROOT)
    problems = check()
    for line in problems:
        print(line)
    if not problems:
        print("literals: every word comes from the table")
    return 1 if args.check and problems else 0


if __name__ == "__main__":
    sys.exit(main())
