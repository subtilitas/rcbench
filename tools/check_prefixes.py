#!/usr/bin/env python3
"""Hold the first words of file and function names to one table.

`tools/prefixes.txt` has two parts:

    [files]       shared/gfx: gfx
    [functions]   nsp: node_srv_pw

The first names the words the C files and headers of a folder begin with, up
to the first `_`.  A module's `include/` folder counts with the folder it
serves.  The second names each short form: a first word of at most 5
characters of a function a header declares, that is no word of any file name.
A reader who meets `nsp_ask()` finds its header there.  A header stands
without `.h`, `_int` and `_test`: these three are one family.

    python3 tools/check_prefixes.py --check    exit 1 on a difference

`--check` fails on

- a file that begins with a word the line of its folder does not name;
- a short form without a line, or declared by a header its line does not name;
- a word or a header of the table the tree does not use.

A new name takes a word its folder has.  A new word gets its entry, and a short
form that a second header family declares gets another name.  A function whose
first word is a word of a file name is not held to that file.

SPDX-License-Identifier: MIT
"""

from __future__ import annotations

import argparse
import collections
import pathlib
import re
import sys

from check_layers import without_comments
from lib.git import tracked

REPO = pathlib.Path(__file__).resolve().parent.parent
TABLE = "tools/prefixes.txt"
#: The folders whose names are held.
ROOTS = ("shared/", "protocols/", "firmware/")
#: The longest first word that is taken for a short form.
SHORT = 5

_DECLARED = re.compile(
    r"^(?!typedef\b|return\b)[A-Za-z_][\w \t*]*?\b([a-z]\w*)\s*\(", re.M)
_FAMILY = re.compile(r"(_int|_test)?\.h$")


def read_table(text: str) -> tuple[dict[str, dict[str, set[str]]], list[str]]:
    """Read tools/prefixes.txt.

    Args:
        text: The file's text.

    Returns:
        Part to name to words, and one sentence a line that is wrong.
    """
    parts: dict[str, dict[str, set[str]]] = {"files": {}, "functions": {}}
    problems, part = [], None
    for no, raw in enumerate(text.splitlines(), 1):
        line = raw.split("#", 1)[0].strip()
        name, colon, words = line.partition(":")
        if line[1:-1] in parts and line == f"[{line[1:-1]}]":
            part = parts[line[1:-1]]
        elif line and (part is None or not colon or not words.strip()):
            problems.append(f"{TABLE}:{no}: neither [files] or [functions] "
                            f"nor `name: word word`: {line}")
        elif line and name in part:
            problems.append(f"{TABLE}:{no}: {name} has two lines: keep one")
        elif line:
            part[name] = set(words.split())
    return parts, problems


def used(root: pathlib.Path, files: list[str]
         ) -> dict[str, dict[str, set[str]]]:
    """Read the names of the tree in the form of the table.

    Args:
        root: The repository root.
        files: The files of the tree.

    Returns:
        Part to name to words, as read_table() gives them.
    """
    first = collections.defaultdict(set)
    short = collections.defaultdict(set)
    files = [p for p in files if p.startswith(ROOTS)
             and p.endswith((".c", ".h")) and (root / p).is_file()]
    words = set()
    for path in files:
        folder, _, name = path.rpartition("/")
        folder = "/".join(p for p in folder.split("/") if p != "include")
        split = name.rsplit(".", 1)[0].split("_")
        first[folder].add(split[0])
        words.update(split)
    for path in files:
        if not path.endswith(".h"):
            continue
        text = (root / path).read_text(encoding="utf-8", errors="replace")
        for name in _DECLARED.findall(without_comments(text)):
            word, more, _ = name.partition("_")
            if more and len(word) <= SHORT and word not in words:
                short[word].add(_FAMILY.sub("", path.rsplit("/", 1)[1]))
    return {"files": dict(first), "functions": dict(short)}


def compare(table: dict[str, dict[str, set[str]]],
            tree: dict[str, dict[str, set[str]]]) -> list[str]:
    """Compare the table with the names of the tree.

    Args:
        table: read_table()'s parts.
        tree: used()'s.

    Returns:
        One sentence a name.
    """
    out = []
    for part, what in (("files", "a file there begins with"),
                       ("functions", "it is declared by")):
        listed, found = table[part], tree[part]
        for name in sorted(listed.keys() | found.keys()):
            here, there = listed.get(name, set()), found.get(name, set())
            out += [f"{name}: {what} {word}, which {TABLE} does not name: "
                    "take a name the table has, or add it to the line under "
                    f"[{part}]" for word in sorted(there - here)]
            out += [f"{name}: {TABLE} names {word} under [{part}], and the "
                    "tree does not use it: take it out"
                    for word in sorted(here - there)]
    return out


def main(argv: list[str] | None = None) -> int:
    """Print the differences; with --check, fail on one.

    Args:
        argv: The arguments, sys.argv's when None.

    Returns:
        The exit code.
    """
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("--check", action="store_true",
                    help="exit 1 when the names and the table differ")
    args = ap.parse_args(argv)
    table, found = read_table((REPO / TABLE).read_text(encoding="utf-8"))
    if not found:
        found = compare(table, used(REPO, tracked(root=REPO, new=True)))
    for line in found:
        print(line)
    if not found:
        print(f"prefixes: {len(table['files'])} folders and "
              f"{len(table['functions'])} short forms, as the tree has them")
    return 1 if args.check and found else 0


if __name__ == "__main__":
    sys.exit(main())
