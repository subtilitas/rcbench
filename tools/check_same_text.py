#!/usr/bin/env python3
"""Hold the set-up text that pin drivers of several modules share to one text.

A module under protocols/ is built without any other (CONTRIBUTING.md, "Where
code goes"), so two pin drivers that do the same step each carry its text.  A
correction in one has to reach the others.  A driver marks such a text:

    /* same text: claim */
    ...
    /* end of same text: claim */

This tool reads the marks of every C file in an rp2350/ folder and fails when

- a file of BLOCKS lacks a block BLOCKS lists for it, or has one it does not
  list, a block twice, or a mark without its other half;
- the texts of one block differ.  Comments and white space are left out, and
  the module's own prefix (PREFIX) is read as one name in every file.

What lies outside the marks differs between the drivers on purpose: the pad's
level at rest, pulls, drive strength, slew rate and the shift registers.
Nothing is generated: the text is corrected by hand in each file.

    tools/check_same_text.py --check    exit 1 on a broken rule

SPDX-License-Identifier: MIT
"""

from __future__ import annotations

import argparse
import pathlib
import re
import sys

REPO = pathlib.Path(__file__).resolve().parent.parent
KST = "protocols/kst/rp2350/kst_line.c"
HITEC = "protocols/hitec/rp2350/hitec_line.c"
EW = "protocols/escwire/rp2350/ew_line.c"
OY = "protocols/openyge/rp2350/oy_line.c"

#: The prefix of a file's own names.
PREFIX = {KST: "kst", HITEC: "hitec", EW: "ew", OY: "oy"}
#: The blocks and the files that carry them.
BLOCKS = {
    # A state machine, the program and two DMA channels, or nothing.
    "claim": (KST, HITEC, EW, OY),
    # What was claimed goes into the line.
    "keep": (KST, HITEC, EW, OY),
    # The channels, the state machine and the program go back.
    "release": (KST, HITEC, EW, OY),
    # The transmit channel's set-up and its start.
    "send": (KST, HITEC, EW),
}

MARK = re.compile(r"/\* (end of )?same text: (\w+) \*/")
COMMENT = re.compile(r"/\*.*?\*/|//[^\n]*", re.S)


def blocks(text: str) -> tuple[dict[str, str], list[str]]:
    """Reads the marked blocks of a file.

    Args:
        text: The file.

    Returns:
        Block name to its text, and one line per mark out of place.
    """
    found: dict[str, str] = {}
    problems = []
    name, start = "", 0
    for mark in MARK.finditer(text):
        end, what = mark.groups()
        if end and what == name:
            found[name] = text[start:mark.start()]
            name = ""
        elif end or name:
            problems.append(f"the mark {mark[0]} is out of place")
        elif what in found:
            problems.append(f"{what} is marked twice")
        else:
            name, start = what, mark.end()
    if name:
        problems.append(f"{name} has no end")
    return found, problems


def plain(text: str, prefix: str) -> list[str]:
    """Returns a block's code word by word, the prefix taken out."""
    text = COMMENT.sub(" ", text)
    text = re.sub(rf"(?<![A-Za-z0-9_]){prefix}_", "x_", text)
    text = re.sub(rf"(?<![A-Za-z0-9_]){prefix.upper()}_", "X_", text)
    return re.findall(r"\w+|[^\w\s]", text)


def check(repo: pathlib.Path = REPO) -> list[str]:
    """Returns one line per broken rule, none when all hold.

    Args:
        repo: The repository.
    """
    problems = []
    code: dict[str, dict[str, list[str]]] = {name: {} for name in BLOCKS}
    for path in sorted((repo / "protocols").glob("*/rp2350/*.c")):
        rel = path.relative_to(repo).as_posix()
        found, wrong = blocks(path.read_text(encoding="utf-8"))
        problems += [f"{rel}: {line}" for line in wrong]
        for name, text in found.items():
            if rel in BLOCKS.get(name, ()):
                code[name][rel] = plain(text, PREFIX[rel])
            else:
                problems.append(f"{rel}: {name} is not listed for this file "
                                "in BLOCKS")
    for name, files in BLOCKS.items():
        for rel in files:
            if rel not in code[name]:
                problems.append(f"{rel}: no text marked {name}")
        texts = [(rel, code[name][rel]) for rel in files if rel in code[name]]
        for rel, words in texts[1:]:
            first, want = texts[0]
            if words != want:
                n = min(len(want), len(words))
                at = next((i for i in range(n) if want[i] != words[i]), n)
                problems.append(
                    f"{rel}: {name} differs from {first} at "
                    f"'{' '.join(words[at:at + 8])}', there "
                    f"'{' '.join(want[at:at + 8])}'")
    return problems


def main() -> int:
    """Prints the problems.

    Returns:
        The exit status: 1 with a problem.
    """
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("--check", action="store_true",
                    help="exit 1 on a broken rule")
    ap.parse_args()
    problems = check()
    for line in problems:
        print(line)
    if not problems:
        print(f"{len(BLOCKS)} texts are the same in the drivers that share "
              "them")
    return 1 if problems else 0


if __name__ == "__main__":
    sys.exit(main())
