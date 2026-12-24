#!/usr/bin/env python3
"""Hold the words of some screens to the text table.

A word drawn from a C literal stays English in German.  On the panel's
SERVO NODE screens, in the YGE programmer's values and on the round node's
boot face every word comes from shared/text/include/ui_text.def, but for
those of ENGLISH, which are the same in German.  A word of ENGLISH that no
file draws fails, so an exception does not outlive its text.

    tools/check_literals.py            every hit, one per line
    tools/check_literals.py --check    and exit 1 if there is one

SPDX-License-Identifier: MIT
"""

from __future__ import annotations

import argparse
import pathlib
import re
import subprocess
import sys

ROOT = pathlib.Path(__file__).resolve().parent.parent

#: The files the rule reads, as `git ls-files` patterns: in a subfolder of
#: shared/ui as well.
LITERAL_FILES = (
    ":(glob)shared/ui/**/srvn_*.c", ":(glob)shared/ui/**/wireless_srv.c",
    ":(glob)shared/ui/**/yge_panel_edit.c", "shared/ncore/ncore_latch.c",
    "firmware/node/main/node_ws185.c",
)
#: The words those files draw without the table: the same in German.
ENGLISH = {
    "the bench's states, controls and sources":
        ("SAFE", "ARMED", "STOP", "DISARM", "BENCH", "PASS", "PASS-THROUGH"),
    "a screen's title": ("SERVO NODE",),
    "protocols, makers and boards":
        ("KST", "HITEC", "HITEC D", "YGE", "ESC WIRE", "SERVO PWM",
         "MOTOR PWM", "PPM", "DSHOT", "RSN9", "CORE2350B", "WAVESHARE"),
    "a modeller's terms and column heads":
        ("BEC", "VIN", "CH", "PORT", "FRAMES", "DIFF"),
    "the rail's states, as the IOmcu's register names them":
        ("OFF", "ACK", "RAMP", "PORTS", "RUN", "HOLD", "FAULT"),
    "YGE's parameters, as its manual names them":
        ("DIRECTION", "F3C AUTOROTATION", "KEEP MAH", "BEC UP TO"),
    "the round node's role: LEISTUNG is longer than its large line":
        ("POWER",),
    "a file's ending": ("TXT",),
}
#: Where a word of ENGLISH passes in some files only: the word, the files.
ONLY_IN = {"OFF": ("shared/ui/srvn_model.c",),
           "POWER": ("firmware/node/main/node_ws185.c",)}

#: A comment, or a string literal.
C_TOKEN = re.compile(r'/\*.*?\*/|//[^\n]*|"((?:[^"\\\n]|\\.)*)"', re.S)
#: A line whose literals no screen draws.
NOT_DRAWN = re.compile(r"^\s*#\s*include|ESP_LOG[EWID]\(|\bTAG\b")
#: A printf conversion.
CONVERSION = re.compile(r"%[-+ #0]*\d*(?:\.\d+)?(?:hh|h|ll|l|z)?[a-zA-Z%]")


def tracked(patterns: tuple[str, ...], root: pathlib.Path) -> list[str]:
    """Returns the tracked files that match the patterns.

    Args:
        patterns: `git ls-files` patterns.
        root: The tree's root.

    Returns:
        The paths relative to root, sorted.
    """
    out = subprocess.run(["git", "ls-files", "-z", "--", *patterns], cwd=root,
                         check=True, capture_output=True).stdout.decode()
    return sorted(p for p in out.split("\0")
                  if p and (root / p).is_file())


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
                    if path in ONLY_IN.get(w, (path,))),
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
                 for pattern in LITERAL_FILES if not tracked((pattern,), root)]
    for path in tracked(LITERAL_FILES, root):
        text = (root / path).read_text(encoding="utf-8")
        drawn += " ".join(m[1] for m in C_TOKEN.finditer(text) if m[1])
        problems += [f"{path}:{row}: {lit!r} is drawn without the table"
                     for row, lit in find_literals(path, text)]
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
    problems = check()
    for line in problems:
        print(line)
    if not problems:
        print("literals: every word comes from the table")
    return 1 if args.check and problems else 0


if __name__ == "__main__":
    sys.exit(main())
