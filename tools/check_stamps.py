#!/usr/bin/env python3
"""Fail on an age taken from another task's stamp in one expression.

A time in an atomic is written by another task, by an interrupt or on the
other core.  `now - atomic_load(&stamp)` uses a clock read before the stamp,
and `now_ms() - atomic_load(&stamp)` leaves the order to the compiler.  A stamp
written in between is 1ms ahead, and the unsigned difference reads as 49.7
days: a timeout fires at once.  The stamp is loaded first, into a variable,
and the clock is read after it:

    const uint32_t at = atomic_load(&s_at_ms);
    const uint32_t age = now_ms() - at;

The tool reads the C sources and headers under shared/, protocols/, firmware/
and testbench/ without their comments and lists each clock (`now`, a name that
starts with `now_` or ends in `_now` or `now_ms`, a call that ends in `ms()` or
`us()`) minus an atomic_load() or atomic_load_explicit().

What it cannot see: a stamp loaded into a variable after the clock was read,
a stamp handed over under a lock or in a structure, and one passed to a
function.  Those stay with the reader: read the clock after the stamp, under
the same lock, or take mstime_since() of shared/mstime.

    tools/check_stamps.py            list each line
    tools/check_stamps.py --check    the same, exit 1 when there is one

SPDX-License-Identifier: MIT
"""

from __future__ import annotations

import argparse
import pathlib
import re
import subprocess
import sys

ROOT = pathlib.Path(__file__).resolve().parent.parent
ROOTS = ("shared", "protocols", "firmware", "testbench")

# A comment, or a string or character literal, which may hold "/*".
SKIP = re.compile(r'/\*.*?\*/|//[^\n]*|"(?:\\.|[^"\\\n])*"'
                  r"|'(?:\\.|[^'\\\n])*'", re.S)
CLOCK = r"(?:\bnow(?:_\w+)?|\b\w+_now(?:_\w+)?|\b\w*[mu]s\s*\(\s*\))"
CAST = r"(?:\(\s*\w+\s*\)\s*)*"
AGE = re.compile(CLOCK + r"\s*\)?\s*-\s*\(?\s*" + CAST
                 + r"atomic_load(?:_explicit)?\s*\(")


def strip(text: str) -> str:
    """Blank the comments and literals of a C source, lines kept.

    Args:
        text: The source.

    Returns:
        The source with a space for each character of them but a newline.
    """
    return SKIP.sub(lambda m: re.sub(r"[^\n]", " ", m.group()), text)


def find(text: str) -> list[tuple[int, str]]:
    """List the ages of a source taken in one expression.

    Args:
        text: The source.

    Returns:
        (line number, line) of each.
    """
    code = strip(text)
    lines = text.splitlines()
    out = []
    for m in AGE.finditer(code):
        n = code.count("\n", 0, m.start()) + 1
        out.append((n, lines[n - 1].strip()))
    return out


def check(root: pathlib.Path) -> list[tuple[str, int, str]]:
    """Read the tracked C sources of a tree.

    Args:
        root: The repository.

    Returns:
        (path, line number, line) of each age taken in one expression.
    """
    names = subprocess.run(["git", "ls-files", "-z", "--", *ROOTS], cwd=root,
                           check=True, capture_output=True, text=True).stdout
    out = []
    for name in sorted(names.split("\0")):
        path = root / name
        if name.endswith((".c", ".h")) and path.is_file():
            text = path.read_text(encoding="utf-8")
            out += [(name, n, line) for n, line in find(text)]
    return out


def main(argv: list[str]) -> int:
    """Run the check.

    Args:
        argv: The arguments after the program name.

    Returns:
        1 with --check and a line found, else 0.
    """
    ap = argparse.ArgumentParser(description=(__doc__ or "").splitlines()[0])
    ap.add_argument("--check", action="store_true",
                    help="exit 1 when there is a line")
    args = ap.parse_args(argv)
    found = check(ROOT)
    for name, n, line in found:
        print(f"{name}:{n}: load the stamp first, then read the clock: {line}")
    if not found:
        print("stamps: no age is taken from an atomic in one expression")
    return 1 if found and args.check else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
