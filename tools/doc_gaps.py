#!/usr/bin/env python3
"""Count the gaps in the Doxygen comments that Doxygen does not report.

tools/doc_check.py calls this module; it runs nothing by itself.  Seven kinds
of gap, counted for each file:

- `param`: a `static` function of a `.c` file with a parameter and no
  `@param`.  Doxygen reports it as "parameters of member X are not
  documented";
- `return`: such a function that returns a value and has no `@return`;
- `brief`: a `/**` or `/*!` block without `@brief`, which Doxygen takes as
  detailed text;
- `enumerator`: an enumerator with neither a block above it nor a trailing
  `/**< */`.  Doxygen gives no warning for one;
- `long_brief`, `type_param` and `same_field`: the limits of
  tools/doc_forms.py, a `@brief` of more than 40 words, a `@param` that names
  only a type, and a trailing field comment past the third copy of one text in
  a file.

tools/doc_gaps_baseline.txt holds the count of each file and kind.  It only
falls: a count above it fails, a count below it is taken off by
`tools/doc_check.py --update`, and `--update FILE` alone lets the counts of a
file rise.

tools/doc_gaps_names.txt lists the enumerators whose name says it all: a
line is a file pattern, a name pattern and the reason, split by tabs.  A line
that excuses no enumerator fails.

SPDX-License-Identifier: MIT
"""

from __future__ import annotations

import fnmatch
import pathlib
import re
from collections import Counter
from typing import NamedTuple

BASELINE_PATH = "tools/doc_gaps_baseline.txt"
NAMES_PATH = "tools/doc_gaps_names.txt"
KINDS = ("param", "return", "brief", "enumerator", "long_brief", "type_param",
         "same_field")
BASELINE_HEAD = """\
# Gaps in the Doxygen comments that Doxygen does not report, by file.
# One count a line: the file, the kind (tools/doc_gaps.py) and the number,
# split by tabs.  tools/doc_check.py --check fails on a file with more; a
# change that closes some lowers the counts with tools/doc_check.py --update.
"""

_ENUM_RE = re.compile(r"\benum\b\s*(\w*)\s*\{")
_TOKEN_RE = re.compile(
    r"/\*.*?(?:\*/|\Z)|//[^\n]*|^[ \t]*#(?:\\\n|[^\n])*"
    r"|\"(?:\\.|[^\"\\\n])*\"|'(?:\\.|[^'\\\n])*'|[A-Za-z_]\w*|[(){},=]",
    re.S | re.M)


class Gap(NamedTuple):
    """One gap.

    Attributes:
        file: The path relative to the repository root.
        line: The line it stands on.
        kind: One of KINDS.
        name: The function or enumerator; empty for a block.
    """

    file: str
    line: int
    kind: str
    name: str = ""


class NameRule(NamedTuple):
    """One line of tools/doc_gaps_names.txt.

    Attributes:
        line: Its line in the list.
        file: The pattern of the files it covers.
        name: The pattern of the enumerators it covers.
    """

    line: int
    file: str
    name: str


def _masked(text: str) -> str:
    """Blank the comments, strings and preprocessor lines of a source.

    Args:
        text: The source.

    Returns:
        A text of the same length, newlines kept.
    """
    return _TOKEN_RE.sub(
        lambda m: re.sub(r"[^\n]", " ", m.group(0))
        if m.group(0).lstrip()[:1] in ("/", "#", '"', "'") else m.group(0),
        text)


def enumerators(text: str) -> list[tuple[int, str, bool]]:
    """Read the enumerators of a C source.

    Args:
        text: The source.

    Returns:
        The line, the name and whether it has a text, for each enumerator
        in the order of the source.  An entry a macro makes (`X(A)`) has no
        name in the source and is left out.
    """
    found = []
    for head in _ENUM_RE.finditer(_masked(text)):
        rows: list[list] = []
        depth = 0
        above = False      # a block stands above the next entry
        entry = True       # the next name starts an entry
        named = False      # the token before was that name
        for m in _TOKEN_RE.finditer(text, head.end()):
            tok = m.group(0)
            if tok.startswith(("/**<", "/*!<")):
                if rows:
                    rows[-1][2] = True
                continue
            if tok.startswith(("/**", "/*!")):
                above = not re.search(r"[@\\][{}]", tok)
                continue
            if tok.lstrip()[0] == "#":
                above = False
                continue
            if tok[0] in "/\"'":
                continue
            if tok == "}" and depth == 0:
                break
            if tok == "(" and named:
                rows.pop()     # X(A): a macro makes the entry
                entry = True
            if tok in "({":
                depth += 1
            elif tok in ")}":
                depth -= 1
            elif depth == 0 and tok == ",":
                entry = True
            elif depth == 0 and entry:
                rows.append([text.count("\n", 0, m.start()) + 1, tok, above])
                entry, above, named = False, False, True
                continue
            named = False
        found += [tuple(r) for r in rows]
    return found


def read_names(root: pathlib.Path) -> list[NameRule]:
    """Read the list of enumerators whose name says it.

    Args:
        root: The repository root.

    Returns:
        The rules in the order of the list; none when it is missing.

    Raises:
        ValueError: A line has no reason.
    """
    path = root / NAMES_PATH
    if not path.is_file():
        return []
    rules = []
    lines = path.read_text(encoding="utf-8").splitlines()
    for number, line in enumerate(lines, 1):
        if not line.strip() or line.startswith("#"):
            continue
        cells = line.split("\t")
        if len(cells) != 3 or not cells[2].strip():
            raise ValueError(f"{NAMES_PATH}:{number}: not a file, a name "
                             "and a reason")
        rules.append(NameRule(number, cells[0], cells[1]))
    return rules


def enumerator_gaps(root: pathlib.Path, files: list[str],
                    rules: list[NameRule]) -> tuple[list[Gap], list[NameRule]]:
    """Find the enumerators without a text.

    Args:
        root: The repository root.
        files: The files to read.
        rules: The names that need none.

    Returns:
        The gaps, and the rules that excuse no enumerator.
    """
    gaps = []
    used = set()
    for rel in files:
        text = (root / rel).read_text(encoding="utf-8", errors="replace")
        if "enum" not in text:
            continue
        mine = [r for r in rules if fnmatch.fnmatchcase(rel, r.file)]
        for line, name, documented in enumerators(text):
            if documented:
                continue
            hit = [r for r in mine if fnmatch.fnmatchcase(name, r.name)]
            used.update(hit)
            if not hit:
                gaps.append(Gap(rel, line, "enumerator", name))
    return gaps, [r for r in rules if r not in used]


def read_baseline(root: pathlib.Path) -> Counter[tuple[str, str]]:
    """Read the counts.

    Args:
        root: The repository root.

    Returns:
        The count of each file and kind; none when the file is missing.

    Raises:
        ValueError: A line is not a file, a kind and a count.
    """
    out: Counter[tuple[str, str]] = Counter()
    path = root / BASELINE_PATH
    if not path.is_file():
        return out
    lines = path.read_text(encoding="utf-8").splitlines()
    for number, line in enumerate(lines, 1):
        if not line.strip() or line.startswith("#"):
            continue
        cells = line.split("\t")
        if len(cells) != 3 or cells[1] not in KINDS \
                or not cells[2].isdigit():
            raise ValueError(f"{BASELINE_PATH}:{number}: not a file, a kind "
                             "and a count")
        out[cells[0], cells[1]] = int(cells[2])
    return out


def write_baseline(root: pathlib.Path, gaps: list[Gap],
                   named: list[str], taken: list[str] | None = None) -> int:
    """Write the counts, each the lower of today's and the baseline's.

    Args:
        root: The repository root.
        gaps: The gaps of the tree.
        named: The files whose counts may rise.
        taken: The kinds whose counts may rise: the first baseline of a kind
            that is new to the limits.

    Returns:
        The sum of the counts written.
    """
    have = Counter((g.file, g.kind) for g in gaps)
    path = root / BASELINE_PATH
    # The first baseline takes every gap.
    base = read_baseline(root) if path.is_file() else have
    counts = {k: n if k[0] in named or k[1] in (taken or ())
              else min(n, base[k])
              for k, n in have.items()}
    path.write_text(BASELINE_HEAD + "".join(
        f"{file}\t{kind}\t{n}\n"
        for (file, kind), n in sorted(counts.items()) if n),
        encoding="utf-8", newline="\n")
    return sum(counts.values())


def report(root: pathlib.Path, gaps: list[Gap],
           idle: list[NameRule]) -> tuple[list[str], int]:
    """Compare the gaps with the baseline.

    Args:
        root: The repository root.
        gaps: The gaps of the tree.
        idle: The rules that excuse nothing.

    Returns:
        The lines of what fails, none when nothing does, and by how many
        gaps the tree is below the baseline.
    """
    have = Counter((g.file, g.kind) for g in gaps)
    base = read_baseline(root)
    out = [f"{NAMES_PATH}:{r.line}: {r.file} {r.name} excuses no enumerator"
           for r in idle]
    for key in sorted(k for k in have if have[k] > base[k]):
        out.append(f"{key[0]}: {have[key]} {key[1]} gap(s), the baseline has "
                   f"{base[key]}; document what you add:")
        out += [f"  {g.file}:{g.line}: {g.kind} {g.name}".rstrip()
                for g in gaps if (g.file, g.kind) == key]
    return out, sum(n - have[k] for k, n in base.items() if have[k] < n)
