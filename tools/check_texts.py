#!/usr/bin/env python3
"""Hold the German texts to one word for each thing of safety.

The rules of docs/Language.md's glossary a machine can hold, each a name in
the output:

- state-word      The states of the bench and of a node are SAFE and ARMED in
                  both languages, and the act is "schaltet auf ARMED".
                  scharf, schärfen, armen and "Modul sicher" fail.
- stop-word       A latched STOP is "gesetzt" and is reset with "lösen":
                  gehalten, gesperrt, aktiv, verriegelt and eingerastet fail
                  beside STOP or Stopp, and so do "STOP LÖSCHEN" and a STOP
                  that is aufgehoben or zurückgesetzt.  "STOP 2s gehalten"
                  and "STOP gehalten wird", the press, pass.

- literal         A word drawn from a C literal stays English in German.  On
                  the panel's SERVO NODE screens, the YGE programmer's
                  values and the round node's boot face every word comes from
                  the table, but for those of ENGLISH.

Read line by line for the first two are the interface's table
(shared/text), the nodes' own texts (firmware/node, shared/ncore), the German
pages of docs/ and help/content/, README-de.md, and the texts of the web
pages.  The Manifest
is the owner's own text, and the glossary (docs/Language-de.md) names the
words it forbids; neither is read.  An exception is an entry of ALLOW;
one that matches nothing fails, so it does not outlive its text.

    tools/check_texts.py            every hit, one per line
    tools/check_texts.py --check    and exit 1 if there is one

SPDX-License-Identifier: MIT
"""

from __future__ import annotations

import argparse
import pathlib
import re
import subprocess
import sys

ROOT = pathlib.Path(__file__).resolve().parent.parent

#: The files the word rules read, as `git ls-files` patterns.
WORD_FILES = (
    "shared/text/include/*.def", "shared/ncore/*.c", "firmware/node/main/*.c",
    "docs/*-de.md", "help/content/de/*.md", "README-de.md",
    "configurator/core/*.ts", "configurator/src/*.ts", "flasher/src/*.ts",
    "viewer/src/*.ts", "inlay/src/*.ts",
)
#: The files left out of them, each with its reason.
WORD_SKIP = {
    "docs/Manifest-de.md": "the owner's own text, word for word",
    "docs/Language-de.md": "the glossary names the words it forbids",
}
#: The word rules: name, pattern.
WORDS = (
    ("state-word",
     re.compile(r"scharf|schärf|\b(?:dis)?arm(?:en|t)\b|\bModul sicher\b",
                re.I)),
    ("stop-word",
     re.compile(r"\bSTOPP?\b(?! 2s)[^.:;,()`\"|]{0,40}?"
                r"\b(?:eingerastet|rastet|verriegelt|gehalten(?! wird)"
                r"|gesperrt|aufheb\w*|aufgehoben|zurückgesetzt)\b"
                r"|\b(?:eingerastet|verriegelt|gehalten|gesperrt|aktiv)"
                r"e[mnrs]? STOPP?\b"
                r"|\bSTOPP? (?:ist |ist nicht )?aktiv\b"
                r"|\bSTOPP? LÖSCHEN\b|\bSTOPP?-Sperre\b"
                r"|\bZurücksetzen (?:von|des) STOPP?\b", re.I)),
)
#: The exceptions: file, a part of the line, the reason.
ALLOW = (
    ("docs/DShot-de.md", "solange er armed ist und der Motor steht, und er",
     "an ESC that arms itself, not a state of the bench"),
    ("configurator/core/catalogue.ts", "drittel des Fotos ist unscharf",
     "a blurred photo"),
)

#: The files the literal rule reads.
LITERAL_FILES = (
    "shared/ui/srvn_*.c", "shared/ui/wireless_srv.c",
    "shared/ui/yge_panel_edit.c", "shared/ncore/ncore_latch.c",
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
                  if p and (root / p).is_file() and ".test." not in p)


def find_words(path: str, text: str) -> list[tuple[int, str, str, str]]:
    """Finds the hits of the word rules in one file.

    A phrase broken over two lines counts for the line it begins on.

    Args:
        path: The file's path; one in WORD_SKIP has no hits.
        text: Its text.

    Returns:
        (line number, rule, matched text, line) a rule and line.
    """
    if path in WORD_SKIP:
        return []
    lines = text.split("\n")
    # One character for each, so the offsets stay.
    flat = text.replace("\n", " ")
    hits = {}
    for name, pattern in WORDS:
        for m in pattern.finditer(flat):
            row = text.count("\n", 0, m.start())
            hits.setdefault((row, name), (row + 1, name, m[0], lines[row]))
    return [hits[k] for k in sorted(hits)]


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
    """Runs every rule over the tree.

    Args:
        root: The tree's root.

    Returns:
        One line a problem.
    """
    problems, used = [], set()
    for path in tracked(WORD_FILES, root):
        text = (root / path).read_text(encoding="utf-8")
        for row, rule, matched, line in find_words(path, text):
            ok = [k for k, a in enumerate(ALLOW)
                  if a[0] == path and a[1].lower() in line.lower()]
            used.update(ok)
            if not ok:
                problems.append(f"{path}:{row}: {rule}: {matched!r}")
    drawn = ""
    for path in tracked(LITERAL_FILES, root):
        text = (root / path).read_text(encoding="utf-8")
        drawn += " ".join(m[1] for m in C_TOKEN.finditer(text) if m[1])
        problems += [f"{path}:{row}: literal: {lit!r} is drawn without the "
                     "table" for row, lit in find_literals(path, text)]
    problems += [f"tools/check_texts.py: ENGLISH holds {word!r}, which no "
                 "file draws" for words in ENGLISH.values() for word in words
                 if word not in drawn]
    for k, (path, part, _) in enumerate(ALLOW):
        if k not in used:
            problems.append(f"tools/check_texts.py: ALLOW matches nothing: "
                            f"{path}: {part}")
    return problems


def main() -> int:
    """Runs the check.

    Returns:
        0, or 1 with --check when a rule has a hit.
    """
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("--check", action="store_true",
                    help="exit 1 when a rule has a hit")
    args = ap.parse_args()
    problems = check()
    for line in problems:
        print(line)
    if not problems:
        print("texts: every rule holds")
    return 1 if args.check and problems else 0


if __name__ == "__main__":
    sys.exit(main())
