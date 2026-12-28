#!/usr/bin/env python3
"""Write the list of the host suites in STATUS.md from their test files.

Every suite of test/host/CMakeLists.txt is a file test/host/test_<name>.c
(or .cpp) that opens with a Doxygen block holding `@file` and `@brief`.
This tool writes the `@brief` of each suite, one bullet a suite in the order
of the CMake list, between the two marks

    <!-- suites -->
    <!-- /suites -->

of STATUS.md.  A new suite needs no line there: the tool writes it.  What a
suite holds is written in the file, in the brief and in the block below it,
and not in STATUS.md.

    tools/gen_status_suites.py --write    write the list
    tools/gen_status_suites.py --check    exit 1 if it differs from the files

Two branches that each add a suite change the list in two places.  When git
reports a conflict inside the marks, run `--write` and take its result.

SPDX-License-Identifier: MIT
"""

from __future__ import annotations

import argparse
import re
import sys
from pathlib import Path

import check_docs

ROOT = Path(__file__).resolve().parent.parent
STATUS = ROOT / "STATUS.md"
HOST = ROOT / "test" / "host"
BLOCK = re.compile(r"(<!-- suites -->\n).*?(<!-- /suites -->)", re.S)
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


def rewritten(text: str, names: list[str], host: Path = HOST) -> str:
    """Puts the bullets between the marks of a page.

    Args:
        text: The page.
        names: The suites, as CMake lists them.
        host: The folder of the host tests.

    Returns:
        The page with its list.

    Raises:
        SuiteError: The page has no marks, or a suite is not readable.
    """
    if not BLOCK.search(text):
        raise SuiteError("STATUS.md has no <!-- suites --> and "
                         "<!-- /suites --> marks")
    block = listing(names, host)
    return BLOCK.sub(lambda m: m.group(1) + block + m.group(2), text, 1)


def main(argv: list[str] | None = None) -> int:
    """Runs the tool.

    Args:
        argv: The arguments; sys.argv[1:] when None.

    Returns:
        0, or 1 when --check finds the list changed or a suite unreadable.
    """
    parser = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    mode = parser.add_mutually_exclusive_group(required=True)
    mode.add_argument("--write", action="store_true")
    mode.add_argument("--check", action="store_true")
    args = parser.parse_args(argv)
    names = sorted(set(check_docs.suites()))
    text = STATUS.read_text(encoding="utf-8")
    try:
        new = rewritten(text, names, HOST)
    except SuiteError as err:
        print(f"gen_status_suites: {err}", file=sys.stderr)
        return 1
    if args.write:
        if new != text:
            STATUS.write_text(new, encoding="utf-8")
        print(f"wrote the list of {len(names)} suites in {STATUS.name}")
        return 0
    if new != text:
        print("STATUS.md: the list of the host suites is out of date; "
              "run tools/gen_status_suites.py --write", file=sys.stderr)
        return 1
    print(f"the list of {len(names)} suites in STATUS.md is up to date")
    return 0


if __name__ == "__main__":
    sys.exit(main())
