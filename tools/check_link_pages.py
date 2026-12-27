#!/usr/bin/env python3
"""Hold the headers of the link's pages apart.

`shared/link/include/` has one header per page of the link, or per group of
pages that belong together (`link_pages_*.h`), one with the page numbers
(`link_page_ids.h`) and one with the protocol's version (`link_version.h`).
A register added to a page rebuilds the files that include the page's header,
so each C file includes the headers whose names it uses, and no others.  This
tool fails on

- a C file that uses a macro, an enumerator, a type or a function of one of
  these headers and includes that header neither itself nor through its own
  header, `x.h` of `x.c`;
- a C file that includes one of them and uses no name of it, a page header
  that includes another one included;
- an include of ALL_PAGES, a header of every page, which the tree does not
  have;
- a name that two of the headers define;
- a header of more than LIMIT code lines.

A name in a comment or a string is no use.  The reasons a NACK carries are in
`link_msg.h`, which this tool does not hold.

    python3 tools/check_link_pages.py --check   exit 1 on a broken rule
    python3 tools/check_link_pages.py --write   correct the include lines

`--write` also turns an include of ALL_PAGES into the includes the file
needs: that brings a branch made with one header for all pages along.

SPDX-License-Identifier: MIT
"""

from __future__ import annotations

import argparse
import os
import pathlib
import re
import sys

import check_sizes
from lib.git import tracked

REPO = pathlib.Path(__file__).resolve().parent.parent
FOLDER = "shared/link/include/"
#: The header of every page, which no file may bring back.
ALL_PAGES = "link_pages.h"
#: The most code lines a header of a page may have.
LIMIT = 200

HEADERS = (".h", ".hpp", ".def", ".inc")
SOURCES = (".c", ".cc", ".cpp", ".h", ".hpp", ".def", ".inc", ".pio")
_SKIPPED = ("third_party/", "hardware/")

_HEADER = re.compile(r"link_pages_\w+\.h|link_page_ids\.h|link_version\.h")
_BLANKED = re.compile(r'/\*.*?\*/|//[^\n]*|"(?:\\.|[^"\\\n])*"', re.S)
_INCLUDE = re.compile(r'^[ \t]*#[ \t]*include[ \t]*"([^"\n]+)"')
_ANY_INCLUDE = re.compile(r'^[ \t]*#[ \t]*include\b')
_WORD = re.compile(r"[A-Za-z_]\w*")


def code(text: str) -> str:
    """Blank the comments, the strings and the include lines of a C source.

    Args:
        text: The source.

    Returns:
        The rest, with every line in its place.
    """
    def blank(m: re.Match[str]) -> str:
        """Keep the newlines of a comment or a string."""
        return " " + "\n" * m[0].count("\n")

    lines = _BLANKED.sub(blank, text).split("\n")
    return "\n".join("" if _ANY_INCLUDE.match(ln) else ln for ln in lines)


def names(text: str) -> set[str]:
    """List what a header of a page defines.

    Args:
        text: The header.

    Returns:
        Its macros, enumerators, types and inline functions, without its
        include guard.
    """
    bare = code(text)
    guard = set(re.findall(r"^#ifndef (\w+)\n#define \1$", bare, re.M))
    out = set(re.findall(r"^[ \t]*#[ \t]*define[ \t]+(\w+)", bare, re.M))
    out |= set(re.findall(r"\}\s*(\w+)\s*;", bare))
    out |= set(re.findall(r"^static inline [\w ]+?\W(\w+)\(", bare, re.M))
    for body in re.findall(r"\benum\b[^{;]*\{(.*?)\}", bare, re.S):
        out |= set(re.findall(r"(?:^|,)\s*(\w+)", body))
    return out - guard


def included(text: str) -> dict[str, int]:
    """List the quoted includes of a source.

    Args:
        text: The source.

    Returns:
        Each file's name as written, to the number of its first line.
    """
    out: dict[str, int] = {}
    for no, line in enumerate(text.split("\n"), 1):
        if m := _INCLUDE.match(line):
            out.setdefault(m[1], no)
    return out


def own_header(path: str, text: str, texts: dict[str, str]) -> str:
    """Find the header a C file implements.

    Args:
        path: The source, relative to the repository.
        text: Its text.
        texts: Path to text, for every C source.

    Returns:
        The text of the header with the file's name that it includes, the
        nearest one of several; empty without one.
    """
    folder, _, name = path.rpartition("/")
    if name.endswith(HEADERS):
        return ""
    own = name.rsplit(".", 1)[0] + ".h"
    if not any(n.rsplit("/", 1)[-1] == own for n in included(text)):
        return ""
    near = [p for p in texts if p.rsplit("/", 1)[-1] == own]
    return texts[max(near, key=lambda p: len(os.path.commonpath(
        [p, folder])))] if near else ""


def wrong_includes(path: str, text: str, owner: dict[str, str],
                   own: str = "") -> tuple[dict[str, str], dict[str, int]]:
    """Compare the page headers a source includes with those it uses.

    Args:
        path: The source, relative to the repository.
        text: Its text.
        owner: Name to the header that defines it.
        own: The text of the C file's own header.

    Returns:
        Each header that is missing, to a name that needs it; and each
        include that is one too many, to its line.
    """
    need: dict[str, str] = {}
    for word in _WORD.findall(code(text)):
        if word in owner:
            need.setdefault(owner[word], word)
    need.pop(path.rsplit("/", 1)[-1], None)
    have = {name: no for name, no in included(text).items()
            if _HEADER.fullmatch(name) or name == ALL_PAGES}
    there = have.keys() | included(own).keys()
    return ({h: w for h, w in sorted(need.items()) if h not in there},
            {h: no for h, no in have.items() if h not in need})


def owners(texts: dict[str, str]) -> tuple[dict[str, str], list[str]]:
    """Find the header of each name.

    Args:
        texts: Header's file name to its text.

    Returns:
        Name to the header that defines it, and what is wrong.
    """
    owner: dict[str, str] = {}
    problems = []
    for header, text in sorted(texts.items()):
        for name in sorted(names(text)):
            if name in owner:
                problems.append(f"{FOLDER}{header}: {name} is defined in "
                                f"{owner[name]} as well: keep one")
            owner.setdefault(name, header)
    return owner, problems


def check(texts: dict[str, str]) -> list[str]:
    """Hold a tree to the rules.

    Args:
        texts: Path to text, for every C source.

    Returns:
        What is wrong, a line each.
    """
    heads = {p[len(FOLDER):]: t for p, t in texts.items()
             if p.startswith(FOLDER) and _HEADER.fullmatch(p[len(FOLDER):])}
    owner, problems = owners(heads)
    for header, text in sorted(heads.items()):
        lines = check_sizes.count(header, text.encode()) or 0
        if lines > LIMIT:
            problems.append(f"{FOLDER}{header}: {lines} code lines, {LIMIT} "
                            "at most: a header for each page")
    if FOLDER + ALL_PAGES in texts:
        problems.append(f"{FOLDER}{ALL_PAGES}: a header of every page "
                        "rebuilds the users of all of them with each "
                        "register: include the pages' own headers")
    for path, text in sorted(texts.items()):
        missing, extra = wrong_includes(path, text, owner,
                                        own_header(path, text, texts))
        problems += [f"{path}: uses {word} without #include \"{header}\""
                     for header, word in missing.items()]
        problems += [f"{path}:{no}: includes {header} and uses no name of it"
                     for header, no in extra.items()
                     if path != FOLDER + ALL_PAGES]
    return problems


def _blocks(lines: list[str]) -> tuple[list[list[tuple[str, int]]], int]:
    """Group the quoted includes that no condition guards.

    Args:
        lines: The source's lines.

    Returns:
        The groups of lines that follow each other, as (name, index); and the
        index of the last include, of the include guard, or -1.
    """
    depth, last = 0, -1
    blocks: list[list[tuple[str, int]]] = []
    for i, line in enumerate(lines):
        if re.match(r"[ \t]*#[ \t]*if", line):
            follows = lines[i + 1] if i + 1 < len(lines) else ""
            if last < 0 and re.match(r"#define \w+$", follows) \
                    and line.split()[-1] == follows.split()[-1]:
                last = i + 1
            else:
                depth += 1
        elif re.match(r"[ \t]*#[ \t]*endif", line):
            depth -= 1
        elif depth == 0 and _ANY_INCLUDE.match(line):
            if m := _INCLUDE.match(line):
                if not blocks or blocks[-1][-1][1] != i - 1:
                    blocks.append([])
                blocks[-1].append((m[1], i))
            last = i
    return blocks, last


def _place(path: str, lines: list[str], header: str) -> tuple[int, list[str]]:
    """Find the place of a new include line.

    Args:
        path: The source, relative to the repository.
        lines: The source's lines.
        header: The header to include.

    Returns:
        The index to insert at, and the lines to insert.
    """
    new = f'#include "{header}"'
    own = pathlib.PurePosixPath(path).stem + ".h"
    blocks, last = _blocks(lines)
    # A C file's own header stays the first one.
    blocks = [b for b in ([e for e in b if e[0] != own] for b in blocks) if b]
    family = [b for b in blocks if any(n.startswith("link_") for n, _ in b)]
    if not blocks:
        return last + 1, ["", new]
    block = max(family or blocks, key=len)
    known = [n for n, _ in block]
    if known == sorted(known):
        for name, i in block:
            if name > header:
                return i, [new]
        return block[-1][1] + 1, [new]
    near = [i for name, i in block
            if name.startswith("link_") and name < header]
    return (near[-1] if near else block[-1][1]) + 1, [new]


def corrected(path: str, text: str, owner: dict[str, str],
              own: str = "") -> str:
    """Correct the include lines of one source.

    Args:
        path: The source, relative to the repository.
        text: Its text.
        owner: Name to the header that defines it.
        own: The text of the C file's own header.

    Returns:
        The text with the missing includes and without those too many.
    """
    missing, extra = wrong_includes(path, text, owner, own)
    lines = text.split("\n")
    if ALL_PAGES in extra and missing:
        # The includes take the place of the one they replace.
        at = extra.pop(ALL_PAGES) - 1
        block = [f'#include "{h}"' for h in missing]
        while at + 1 < len(lines) and (m := _INCLUDE.match(lines[at + 1])) \
                and m[1].startswith("link_"):
            block.append(lines.pop(at + 1))
        while at > 0 and (m := _INCLUDE.match(lines[at - 1])) \
                and m[1].startswith("link_"):
            at -= 1
            block.append(lines.pop(at))
        lines[at:at + 1] = sorted(block)
        missing = {}
    gone = {f'#include "{h}"' for h in extra}
    lines = [ln for ln in lines if ln.split("/*")[0].strip() not in gone]
    for header in missing:
        at, new = _place(path, lines, header)
        lines[at:at] = new
    return "\n".join(lines)


def main(argv: list[str] | None = None) -> int:
    """Run the command line.

    Args:
        argv: Arguments after the program name; sys.argv when None.

    Returns:
        0 when the tree keeps the rules, 1 on a broken rule.
    """
    ap = argparse.ArgumentParser(description=(__doc__ or "").split("\n")[0])
    how = ap.add_mutually_exclusive_group(required=True)
    how.add_argument("--check", action="store_true",
                     help="fail on a broken rule")
    how.add_argument("--write", action="store_true",
                     help="correct the include lines")
    args = ap.parse_args(argv)
    texts = {p: (REPO / p).read_text(encoding="utf-8")
             for p in tracked(new=True, root=REPO)
             if p.endswith(SOURCES) and not p.startswith(_SKIPPED)
             and (REPO / p).is_file()}
    if args.write:
        owner, _ = owners({p[len(FOLDER):]: t for p, t in texts.items()
                           if p.startswith(FOLDER)
                           and _HEADER.fullmatch(p[len(FOLDER):])})
        # Headers first: a C file goes by what its own header includes.
        for path in sorted(texts, key=lambda p: not p.endswith(HEADERS)):
            text = texts[path]
            new = corrected(path, text, owner, own_header(path, text, texts))
            if new != text:
                (REPO / path).write_text(new, encoding="utf-8")
                texts[path] = new
                print(f"check_link_pages: wrote {path}")
    problems = check(texts)
    for p in problems:
        print(f"check_link_pages: {p}", file=sys.stderr)
    if not problems:
        print("check_link_pages: every source includes the pages it uses")
    return 1 if problems else 0


if __name__ == "__main__":
    sys.exit(main())
