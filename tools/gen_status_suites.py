#!/usr/bin/env python3
"""List the host suites with the @brief of their test files.

Every suite of test/host/CMakeLists.txt is a file test/host/test_<name>.c
(or .cpp) that opens with a Doxygen block holding `@file` and `@brief`.
What a suite holds is written there, in the brief and in the block below it,
and on no page.

    tools/gen_status_suites.py            print one line a suite, sorted
    tools/gen_status_suites.py --check    exit 1 if a suite has no file or
                                          no brief of 3 words or more

SPDX-License-Identifier: MIT
"""

from __future__ import annotations

import argparse
import re
import sys
from pathlib import Path

import check_docs

ROOT = Path(__file__).resolve().parent.parent
HOST = ROOT / "test" / "host"
BRIEF = re.compile(r"@brief[ \t]+(.*?)(?=\n[ \t]*\*[ \t]*(?:\n|@)|\*/)", re.S)
HEAD = re.compile(r"\s*/\*\*.*?\*/", re.S)
SUFFIXES = (".c", ".cpp")
# A word of a brief that names code: a path, a file, a call or an identifier
# with an underscore.  It is written as a code span, which the prose checks
# of the pages leave alone.
CODE = re.compile(r"""
    (?<![`\w/.])                  # not inside a span or a longer word
    (?:[\w.*<>-]*/[\w./*<>-]*(?<!\.)     # a path, without a full stop
      |[\w*-]+\.(?:c|h|cpp|hpp|py|js|pio|txt|def|json|ts|md)\b   # a file
      |[A-Za-z_]\w*(?:\(\))         # a call
      |[A-Za-z]\w*_[\w*]*(?:\(\))? # an identifier with an underscore
    )""", re.X)


class SuiteError(Exception):
    """A suite has no file, or its file has no `@brief` of its own."""


def source_of(name: str, host: Path = HOST) -> Path:
    """Finds the file of a suite.

    Args:
        name: The suite as CMake lists it, without `test_`.
        host: The folder of the host tests.

    Returns:
        The path of test_<name>.c or test_<name>.cpp.

    Raises:
        SuiteError: Neither file exists.
    """
    for suffix in SUFFIXES:
        path = host / f"test_{name}{suffix}"
        if path.is_file():
            return path
    raise SuiteError(f"test_{name}: no test/host/test_{name}.c")


def brief_of(path: Path) -> str:
    """Reads the `@brief` of a test file.

    Args:
        path: The test file.

    Returns:
        The brief on one line, the comment stars and the line breaks gone,
        each name of code in a code span.

    Raises:
        SuiteError: The file does not open with a block holding a `@brief`
            of 3 words or more.
    """
    text = path.read_text(encoding="utf-8", errors="replace")
    head = HEAD.match(text)
    found = BRIEF.search(head.group(0)) if head else None
    if not found:
        raise SuiteError(f"{path.name}: no @brief in the opening block")
    words = " ".join(line.strip().lstrip("*").strip()
                     for line in found.group(1).split("\n")).split()
    if len(words) < 3:
        raise SuiteError(f"{path.name}: the @brief is shorter than 3 words")
    return CODE.sub(lambda m: f"`{m.group(0)}`", " ".join(words))


def listing(names: list[str], host: Path = HOST) -> str:
    """Writes the bullets.

    Args:
        names: The suites, as CMake lists them.
        host: The folder of the host tests.

    Returns:
        One line a suite: the name as a link to its file, then its brief.

    Raises:
        SuiteError: A suite has no file or no brief.
    """
    rows = []
    for name in names:
        path = source_of(name, host)
        rel = path.relative_to(host.parent.parent).as_posix()
        rows.append(f"- [`test_{name}`]({rel}): {brief_of(path)}\n")
    return "".join(rows)


def main(argv: list[str] | None = None) -> int:
    """Runs the tool.

    Args:
        argv: The arguments; sys.argv[1:] when None.

    Returns:
        0, or 1 when a suite is unreadable.
    """
    parser = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    parser.add_argument("--check", action="store_true",
                        help="print the number of suites, not the list")
    args = parser.parse_args(argv)
    names = sorted(set(check_docs.suites()))
    try:
        rows = listing(names, HOST)
    except SuiteError as err:
        print(f"gen_status_suites: {err}", file=sys.stderr)
        return 1
    print(f"each of the {len(names)} suites has its @brief" if args.check
          else rows.rstrip("\n"))
    return 0


if __name__ == "__main__":
    sys.exit(main())
