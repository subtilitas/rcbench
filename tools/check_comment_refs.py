#!/usr/bin/env python3
"""Fail on a comment that names a function, macro, test or file that is gone.

A reader who meets "(test_nui)" or "see sbus_publish()" in a comment
greps for the name.  When it is not in the tree, the comment misleads.  The
tool reads the comments of the tracked sources (the parts that
tools/check_units.py finds: C, headers, PIO, Python, shell, YAML, CMake,
TypeScript, JavaScript) and resolves five kinds of reference:

- a test, `test_<name>`: a file `test_<name>.*` or an identifier in code;
- a call, `name()`, and a type, `name_t`, in snake case with an underscore:
  an identifier in code (a function, type, macro or variable of the tree,
  or anything else the code of the tree spells);
- a name with an underscore and no brackets, `press_pane` or
  `RCNODE_SEV_STOP`: an identifier in code, or whole segments at the end of
  one: `pop_end` for `adxl345_marks_pop_end`.  A capital name may be any run
  of segments: `PORT_WANT` for `LINK_PW_PORT_WANT`, `SV_STEP` for
  `SV_STEP_START`;
- a file with a path, `shared/ui/include/frame/ui_screen.h` or
  `rp2350/out_sbus.c`: a tracked path that ends with it, with or without the
  module's `include/` folder;
- a file without a path, `sbus.c`, `sbus.h`, `doc_check.py`, `STATUS.md`: a
  tracked file of that name, or a header some file includes.

What the tool leaves alone, by rule and not by list:

- Calls, types and names are judged in C, headers and PIO under `shared/`,
  `protocols/`, `firmware/`, `testbench/` and `test/host/`, and only when
  the name starts with a prefix that at least OWN_MIN definitions of the
  tree share (`sbus_`, `fw_`, `SV_`): a name in a namespace the tree does
  not define is another project's.  A name before `*`, `<`, `{`, `/`, `-` or
  `.` is a pattern or a part of a path, and the word after `@cond` is
  Doxygen's.
- A file name without a path is judged when it starts with such a prefix
  and is a code or build file, or is a Markdown file named in capitals
  (`DESIGN.md`); a path is judged when its first folder is a folder of
  the tree.  Names without a path in `test/tools/` are the fixtures the
  tests write into a scratch tree, and are not read.  A name whose stem is a
  single letter or has the segment `x` (`r.h`, `hitec_x.c`) or has
  capitals and lower case in its stem (`BRAND_panel.c`) is a placeholder.
- A paragraph of a comment (the lines between two blank comment lines) that
  names an SDK (ESP-IDF, esp_hosted, NimBLE, FreeRTOS, FatFs, the pico-sdk,
  a datasheet) may name the SDK's functions, types and files.
- A path under `build/`, `~`, `$` or `/`, and a path with `*`, `<` or `{`,
  is generated, outside the tree or a pattern.
- A name inside a Markdown or text file is not read: only code comments.

tools/check_comment_refs_allow.txt lists the names that are right and stand
outside the tree: a chip's registers, a schematic's nets, an SDK's symbols, a
printer's commands.  A line is a name, a tab and the reason.  A line whose name
no comment needs any more fails too.

    tools/check_comment_refs.py            list each dead name, one per line
    tools/check_comment_refs.py --check    the same, exit 1 when there is one

SPDX-License-Identifier: MIT
"""

from __future__ import annotations

import argparse
import collections
import pathlib
import re
import subprocess
import sys
from typing import NamedTuple

import check_units as cu

ROOT = pathlib.Path(__file__).resolve().parent.parent
ALLOW = pathlib.Path("tools") / "check_comment_refs_allow.txt"

# Where a call or a type is judged.
NAME_ROOTS = ("shared/", "protocols/", "firmware/", "testbench/",
              "test/host/")
# Files named without a path are judged when they are code or build files.
BARE_SUFFIXES = (".c", ".h", ".cpp", ".py", ".def", ".pio", ".cmake", ".sh")
# Definitions a prefix needs to be the tree's own.
OWN_MIN = 3
# Where a definition makes a prefix the tree's own.
OWN_ROOTS = ("shared/", "protocols/", "firmware/", "testbench/")
# Comments here name the files a test writes into a scratch tree.
FIXTURE_ROOTS = ("test/tools/",)
SKIP = ("third_party/",)
SKIP_PARTS = ("/managed_components/", "node_modules/")

READ_SUFFIXES = cu.C_SUFFIXES + (".def", ".pio", ".py") + cu.HASH_SUFFIXES
DATA_SUFFIXES = (".json", ".txt")

# A comment that says one of these may name that system's own symbols.
SDK_WORDS = re.compile(
    r"esp-idf|\bidf\b|esp[_-]hosted|nimble|freertos|fatfs|pico[- ]sdk"
    r"|\bsdk\b|newlib|\blibc\b|mbed ?tls|lwip|tinyusb|boot rom"
    r"|datasheet|libsigrok|sigrok|ffconf", re.I)

_IDENT = re.compile(r"[A-Za-z_]\w*")
_DEFS = (
    re.compile(r"^\s*#\s*define\s+([A-Za-z_]\w*)", re.M),
    re.compile(r"^[A-Za-z_][\w \t*]*[ \t*]([A-Za-z_]\w*)\s*\(", re.M),
    re.compile(r"\}\s*([A-Za-z_]\w*)\s*;"),
    re.compile(r"\b(?:struct|enum|union)\s+([A-Za-z_]\w*)"),
    re.compile(r"^\s*([A-Z][A-Z0-9]*_\w+)\s*(?:=[^,\n]*)?,", re.M),
)
_SNAKE = r"[a-z][a-z0-9]*(?:_[a-z0-9]+)+"
_CALL = re.compile(rf"(?<![\w.>:])({_SNAKE})\(\)")
_TYPE = re.compile(rf"(?<![\w.>:])({_SNAKE}_t)\b")
_BEFORE = r"(?<![\w.>:*/<\"-])"
_AFTER = r"\b(?![*<{(/-]|\.\w|_)"
_NAME = re.compile(rf"{_BEFORE}({_SNAKE})(?<!_t){_AFTER}")
_CAPITALS = re.compile(
    rf"{_BEFORE}(?<!@cond )([A-Z][A-Z0-9]*(?:_[A-Z0-9]+)+){_AFTER}")
_TEST = re.compile(r"(?<![\w./-])(test_[a-z0-9]+(?:_[a-z0-9]+)*)\b(?![._*<{])")
_PATH = re.compile(
    r"(?<![\w./~$*<{-])((?:[\w-]+/)*[\w-]+\.(?:c|h|cpp|py|md|def|json|ts|js"
    r"|cmake|sh|yml|pio))\b(?![\w/*]|\.\w)")
_PARAGRAPH_END = re.compile(r"\n[ \t]*(?:\*|//|#|;)?[ \t]*(?=\n)")
_NOT_NEWLINE = re.compile(r"[^\n]")
_INCLUDE = re.compile(r'^\s*#\s*include\s+[<"]([^>"]+)[>"]', re.M)


class Source:
    """One tracked file read for the check.

    Attributes:
        path: The path relative to the repository root.
        text: The file's text.
        parts: The (start, end) offsets of its comments.
    """

    def __init__(self, path: str, text: str, parts: list):
        """Keep the file's text and where its comments are.

        Args:
            path: The path relative to the repository root.
            text: The file's text.
            parts: The (start, end) offsets of its comments.
        """
        self.path = path
        self.text = text
        self.parts = parts

    def code(self) -> str:
        """Return the text with every comment blanked.

        Returns:
            The text, as long as the file, newlines kept.
        """
        pieces = []
        at = 0
        for start, end in sorted(self.parts):
            pieces.append(self.text[at:start])
            pieces.append(_NOT_NEWLINE.sub(" ", self.text[start:end]))
            at = end
        pieces.append(self.text[at:])
        return "".join(pieces)

    def blocks(self) -> list[tuple[int, int]]:
        """Join comments that stand side by side into blocks.

        Returns:
            The (start, end) offsets; two comments with only white space
            between them are one block, so the lines of a `//` or `#` run
            read as one comment.
        """
        joined: list[list[int]] = []
        for start, end in sorted(self.parts):
            if joined and not self.text[joined[-1][1]:start].strip():
                joined[-1][1] = end
            else:
                joined.append([start, end])
        return [(a, b) for a, b in joined]


_C_TOKEN = re.compile(r"/\*.*?(?:\*/|\Z)|//[^\n]*|\"(?:\\.|[^\"\\\n])*\"?"
                      r"|'(?:\\.|[^'\\\n])*'?|`(?:\\.|[^`\\])*`?", re.S)


def c_comments(text: str) -> list[tuple[int, int]]:
    """Find the comments of C, C++, TypeScript and JavaScript.

    Strings and character constants are skipped so that a `//` inside one
    starts nothing.  tools/check_units.py's c_parts() finds the same
    parts; this one is a single regular expression, which reads the 3,400
    files of the tree in a fraction of the time.

    Args:
        text: The source.

    Returns:
        The (start, end) offsets of the comments.
    """
    return [(m.start(), m.end()) for m in _C_TOKEN.finditer(text)
            if m.group(0).startswith(("/*", "//"))]


def comment_parts(path: str, text: str) -> list:
    """Find the comments of a file.

    Args:
        path: The path relative to the repository root.
        text: The file's text.

    Returns:
        The (start, end) offsets of its comments; none for a file of a
        kind the tool does not read.
    """
    name = path.rsplit("/", 1)[-1]
    if path.endswith(cu.C_SUFFIXES + (".def",)):
        return c_comments(text)
    if path.endswith(".pio"):
        return cu.c_parts(text, False, pio=True)
    if path.endswith(".py"):
        return cu.python_parts(text)
    if path.endswith(cu.HASH_SUFFIXES) or name in cu.HASH_NAMES:
        return cu.hash_parts(text)
    return []


def tracked(root: pathlib.Path) -> list[str]:
    """List the tracked files the tool reads.

    Args:
        root: The repository root.

    Returns:
        The paths relative to the root, tracked or not yet tracked and
        not ignored, without third-party code.
    """
    out = subprocess.run(["git", "ls-files", "-z", "--cached", "--others",
                          "--exclude-standard"], cwd=root, check=True,
                         capture_output=True).stdout.decode()
    return [p for p in out.split("\0")
            if p and not p.startswith(SKIP)
            and not any(part in "/" + p for part in SKIP_PARTS)]


def load(root: pathlib.Path) -> tuple[list[Source], list[str]]:
    """Read the files whose comments or code the tool needs.

    Args:
        root: The repository root.

    Returns:
        The sources with their comments, and every tracked path.
    """
    paths = tracked(root)
    sources = []
    for path in paths:
        name = path.rsplit("/", 1)[-1]
        readable = (path.endswith(READ_SUFFIXES + DATA_SUFFIXES)
                    or name in cu.HASH_NAMES or name == "CMakeLists.txt")
        # The list of allowed names defines none of them.
        if not readable or path == ALLOW.as_posix():
            continue
        try:
            text = (root / path).read_text(encoding="utf-8")
        except (OSError, UnicodeDecodeError):
            continue
        sources.append(Source(path, text, comment_parts(path, text)))
    return sources, paths


def universe(sources: list[Source], paths: list[str]
             ) -> tuple[set[str], set[str], set[str], set[str], set[str]]:
    """Collect what a name or file in a comment can resolve to.

    Args:
        sources: The files read.
        paths: Every tracked path.

    Returns:
        The identifiers of the code (and the stem of every tracked file),
        the prefixes that OWN_MIN definitions of the tree share, the base
        names of the headers that some file includes, the base names of the
        tracked files and the names of the tree's folders.
    """
    known: set[str] = set()
    owned: collections.Counter = collections.Counter()
    included: set[str] = set()
    for src in sources:
        code = src.code()
        known.update(_IDENT.findall(code))
        included.update(i.rsplit("/", 1)[-1] for i in _INCLUDE.findall(code))
        if src.path.startswith(OWN_ROOTS) and src.path.endswith((".c", ".h")):
            for rx in _DEFS:
                for m in rx.finditer(code):
                    name = m.group(1)
                    if "_" in name:
                        owned[name.split("_")[0]] += 1
    names = {p.rsplit("/", 1)[-1] for p in paths}
    folders = {part for p in paths for part in p.split("/")[:-1]}
    for name in names:
        known.add(name)
        known.add(name.rsplit(".", 1)[0] if "." in name else name)
    return (known, {p for p, n in owned.items() if n >= OWN_MIN}, included,
            names, folders)


def short_forms(known: set[str]) -> set[str]:
    """List the short forms of the code's names.

    Args:
        known: The identifiers of the code.

    Returns:
        Of a name in capitals every run of 2 or more whole segments
        (PW_PORT and PORT_WANT of PW_PORT_WANT), of another name every
        such run at its end.
    """
    found = set()
    for name in known:
        parts = name.split("_")
        last = len(parts)
        ends = range(2, last + 1) if name.isupper() else (last,)
        found.update("_".join(parts[i:j]) for j in ends
                     for i in range(j - 1))
    return found


def read_allow(root: pathlib.Path) -> dict[str, int]:
    """Read the names allowed without a definition in the tree.

    Args:
        root: The repository root.

    Returns:
        Each name with its line; none when the list is missing.

    Raises:
        ValueError: A line has no reason, or a name stands twice.
    """
    found: dict[str, int] = {}
    path = root / ALLOW
    if not path.is_file():
        return found
    lines = path.read_text(encoding="utf-8").splitlines()
    for number, line in enumerate(lines, 1):
        if not line.strip() or line.startswith("#"):
            continue
        name, _, reason = line.partition("\t")
        if not reason.strip():
            raise ValueError(f"{ALLOW}:{number}: {name} has no reason")
        if name in found:
            raise ValueError(f"{ALLOW}:{number}: {name} stands twice")
        found[name] = number
    return found


def judged_file(ref: str, owned: set[str], folders: set[str]) -> bool:
    """Tell whether a file reference is a claim about this tree.

    Args:
        ref: A path or a file name from a comment.
        owned: The prefixes the tree defines.
        folders: The names of the tree's folders.

    Returns:
        False for a placeholder and for a name that may be another
        project's; the rules are in the module docstring.
    """
    parts = ref.split("/")
    stem = re.sub(r"\.[a-z]+$", "", parts[-1])
    segments = re.split(r"[_-]", stem)
    if len(stem) == 1 or "x" in segments:
        return False
    if re.search(r"[A-Z]", stem) and re.search(r"[a-z]", stem):
        return False
    if parts[0] in ("build", "out", "dist", "node_modules"):
        return False
    if len(parts) > 1:
        return parts[0] in folders
    if ref.endswith(".md"):
        return stem.isupper()
    return ref.endswith(BARE_SUFFIXES) and segments[0] in owned


def resolves(ref: str, ends: dict[str, list[str]], included: set[str],
             path_set: set[str]) -> bool:
    """Tell whether a file reference names a file of the tree.

    Args:
        ref: A path or a file name from a comment.
        ends: The tracked paths by base name.
        included: The base names of the included headers.
        path_set: Every tracked path.

    Returns:
        True when a tracked path ends with the reference, with or without
        a module's `include/` folder, or a header of that name is included.
    """
    base = ref.rsplit("/", 1)[-1]
    if ref in path_set:
        return True
    if "/" not in ref:
        return base in ends or base in included
    return any(p == ref or p.endswith("/" + ref)
               or p.replace("/include/", "/") == ref
               or p.replace("/include/", "/").endswith("/" + ref)
               for p in ends.get(base, []))


class Index(NamedTuple):
    """What a reference can resolve to.

    Attributes:
        known: The identifiers of the code and the names of the files.
        shorts: The short forms of the names.
        owned: The prefixes that OWN_MIN definitions of the tree share.
        included: The base names of the headers some file includes.
        folders: The names of the tree's folders.
        paths: Every tracked path.
        ends: The tracked paths by base name.
    """

    known: set[str]
    shorts: set[str]
    owned: set[str]
    included: set[str]
    folders: set[str]
    paths: set[str]
    ends: dict[str, list[str]]


def sdk_paragraphs(block: str) -> list[tuple[int, int]]:
    """Find the paragraphs of a comment that name an SDK.

    Args:
        block: The comment's text.

    Returns:
        The (start, end) offsets of each paragraph, which a blank comment
        line ends, that holds one of SDK_WORDS.
    """
    found = []
    start = 0
    for m in list(_PARAGRAPH_END.finditer(block)) + [None]:
        end = len(block) if m is None else m.start()
        if SDK_WORDS.search(block, start, end):
            found.append((start, end))
        if m is not None:
            start = m.end()
    return found


def block_refs(block: str, index: Index, judged_names: bool,
               fixture: bool) -> list[tuple[int, str, str]]:
    """Find the references of one comment that do not resolve.

    Args:
        block: The comment's text.
        index: What a reference can resolve to.
        judged_names: True when calls, types and names are judged in this file.
        fixture: True for a file whose names without a path are the
            fixtures of a test.

    Returns:
        (offset in the block, name, kind) for each dead reference.
    """
    dead = [(m.start(), m.group(1), "test") for m in _TEST.finditer(block)
            if m.group(1) not in index.known]
    maybe = []
    if judged_names:
        for rx, kind in ((_CALL, "function"), (_TYPE, "type")):
            maybe += [(m.start(), m.group(1), kind)
                      for m in rx.finditer(block)
                      if m.group(1) not in index.known
                      and m.group(1).split("_")[0] in index.owned
                      and not m.group(1).startswith("test_")]
        maybe += [(m.start(), m.group(1), "name")
                  for rx in (_NAME, _CAPITALS) for m in rx.finditer(block)
                  if m.group(1) not in index.known
                  and m.group(1) not in index.shorts
                  and m.group(1).split("_")[0] in index.owned]
    for m in _PATH.finditer(block):
        ref = m.group(1)
        if not judged_file(ref, index.owned, index.folders):
            continue
        if "/" not in ref and fixture:
            continue
        if not resolves(ref, index.ends, index.included, index.paths):
            maybe.append((m.start(), ref, "file"))
    # A paragraph that names an SDK may name the SDK's symbols and files.
    if maybe:
        covered = sdk_paragraphs(block)
        dead += [m for m in maybe
                 if not any(a <= m[0] < b for a, b in covered)]
    return dead


def check(root: pathlib.Path) -> list[tuple[str, int, str, str]]:
    """Resolve the references of every comment.

    Args:
        root: The repository root.

    Returns:
        (path, line, name, kind) for each reference that does not resolve
        and is not allowed, and for each line of the list of allowed names
        that no comment needs, sorted.
    """
    allowed = read_allow(root)
    needed = set()
    sources, paths = load(root)
    known, owned, included, _names, folders = universe(sources, paths)
    ends: dict[str, list[str]] = collections.defaultdict(list)
    for p in paths:
        ends[p.rsplit("/", 1)[-1]].append(p)
    index = Index(known, short_forms(known), owned, included, folders,
                  set(paths), ends)
    dead = set()
    for src in sources:
        judged_names = (src.path.startswith(NAME_ROOTS)
                        and src.path.endswith((".c", ".h", ".pio", ".cpp")))
        fixture = src.path.startswith(FIXTURE_ROOTS)
        for start, end in src.blocks():
            for offset, name, kind in block_refs(
                    src.text[start:end], index, judged_names, fixture):
                line = src.text.count("\n", 0, start + offset) + 1
                if name in allowed:
                    needed.add(name)
                else:
                    dead.add((src.path, line, name, kind))
    dead.update((ALLOW.as_posix(), line, name, "allowed name")
                for name, line in allowed.items() if name not in needed)
    return sorted(dead)


def main(argv: list[str]) -> int:
    """List the dead references, and fail on one with --check.

    Args:
        argv: The arguments.

    Returns:
        1 with --check when a reference is dead, else 0.
    """
    parser = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    parser.add_argument("--check", action="store_true",
                        help="exit 1 when a reference is dead")
    parser.add_argument("--root", type=pathlib.Path, default=ROOT)
    args = parser.parse_args(argv)
    dead = check(args.root)
    for path, line, name, kind in dead:
        print(f"{path}:{line}: {kind} {name} is "
              + ("in no comment or has a definition now"
                 if kind == "allowed name" else "not in the tree"))
    return 1 if dead and args.check else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
