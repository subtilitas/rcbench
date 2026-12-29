#!/usr/bin/env python3
"""Hold the files outside C and Python to the opening comment of their kind.

C under `shared/`, `protocols/` and `firmware/` is held by tools/doc_check.py
and Python by ruff.  This tool holds the rest, one rule per kind of file:

- TypeScript and JavaScript of the web apps (`configurator/`, `flasher/`,
  `viewer/`, `inlay/`, `web/`): the file opens with a comment that says what
  it holds (3 words or more, not a licence line), and each exported function,
  constant, type, interface, class and enum of a file outside `test/` and
  `e2e/` has a `/** */` block above it that says what it is.  A block
  that only repeats the name, and one that tells a history or says "we", does
  not count.
- C and C++ of `test/host/`: the file opens with a `/** */` block that holds
  `@file` and a `@brief` with text, as the project's C files do.
- Shell scripts, CMake files and the workflows of `.github/workflows/`: the
  first comment line after the shebang, the licence line and the workflow's
  `name:` is a comment of 3 words or more that says what the file does.  The
  files of `third_party/` and `pico_sdk_import.cmake`, a copy of the SDK's
  file, are not read.

- Comments of C and C++ (`firmware/`, `shared/`, `protocols/`, `test/host/`,
  `testbench/`) and of Python (`tools/`, `test/`, `testbench/`), docstrings
  included: no number of a pull request or an issue (`pull request 345`,
  `PR 12`, `issue 7`, `(#345)`), no `previously` or `formerly`, no `used to`
  that tells what a thing did before, and no first person (`we`, `our`).  The
  comment says what the code does now; git and CHANGELOG.md hold the history.
  A word between quotation marks or backticks is a mention and passes.  A
  `used to` after a form of "be" or a modal verb ("is used to") passes.

A finding is a line `file<TAB>kind<TAB>name`; a finding of a comment names its
line and word.  There is no baseline: every file is held to the rules.

    tools/check_file_comments.py            list every finding
    tools/check_file_comments.py --check    exit 1 on a finding

SPDX-License-Identifier: MIT
"""

from __future__ import annotations

import argparse
import io
import pathlib
import re
import sys
import tokenize

from check_prose import PASSIVE
from lib.git import REPO, tracked

WEB_ROOTS = ("configurator/", "flasher/", "viewer/", "inlay/", "web/")
WEB_SUFFIXES = (".ts", ".tsx", ".mts", ".js", ".mjs")
C_SUFFIXES = (".c", ".h", ".cpp", ".hpp")
SKIPPED = ("third_party/",)
#: Copies of a vendor's file: the comment is the vendor's.
VENDORED = ("pico_sdk_import.cmake",)
MIN_WORDS = 3

EXPORT = re.compile(
    r"^export\s+(?:declare\s+)?(?:default\s+)?(?:async\s+function|function\*?"
    r"|const|let|var|type|interface|class|abstract\s+class|enum|const\s+enum)"
    r"\s+(\w+)")
TEST_PATH = re.compile(r"(^|/)(test|e2e)/|\.(test|spec)\.[mc]?[jt]sx?$")
LICENCE = re.compile(r"^\s*(?:SPDX-License-Identifier|Copyright)\b", re.I)
PRAGMA = re.compile(r"^\s*(?:@ts-|eslint|prettier|istanbul|c8 |shellcheck|"
                    r"vim:|-\*-)", re.I)
WORDING = re.compile(
    r"\b(?:we|we're|we've|we'll|our|ours|previously|formerly|used to|"
    r"no longer|todo|fixme)\b|#\d{2,}", re.I)
#: Where the comments of C and Python are held to the history rule.
COMMENT_ROOTS = {
    "c": ("firmware/", "shared/", "protocols/", "test/host/", "testbench/"),
    "py": ("tools/", "test/", "testbench/"),
}
#: A pull request or an issue by its number, and a number in brackets.
PR_NUMBER = re.compile(
    r"\b(?:PRs?|pull requests?|issues?|merged|fix(?:es|ed)?|closes?)\b"
    r"(?:\s+\w+){0,3}?\s*#\d{2,}|\bPRs?\s+\d{2,}|\(#\d{2,}\)", re.I)
#: The words that tell what a thing was or did before.
HISTORY = re.compile(r"\b(?:previously|formerly|we|we're|we've|we'll|our|"
                     r"used to)\b", re.I)
#: A mention: a word in quotation marks or in backticks.
QUOTED = re.compile(r"\"[^\"\n]*\"|`[^`\n]*`")
STOP = frozenset("a an the of is are for to and or in on at by with".split())


def words(text: str) -> list[str]:
    """Split a text into its lower-case words.

    Args:
        text: Any text.

    Returns:
        The runs of letters and digits, lower-cased.
    """
    return re.findall(r"[a-z0-9]+", text.lower())


def name_words(name: str) -> set[str]:
    """Split an identifier into the words it is made of.

    Args:
        name: A camelCase, PascalCase, snake_case or UPPER_CASE name.

    Returns:
        The lower-case words, the plain name and its plural forms.
    """
    parts = re.findall(r"[A-Z]+(?![a-z])|[A-Z]?[a-z]+|\d+", name)
    out = {p.lower() for p in parts} | {name.lower()}
    return out | {p + "s" for p in out}


def judge(description: str, name: str) -> str | None:
    """Tell what is wrong with the description of a name.

    Args:
        description: The text of the comment, without its tags.
        name: The identifier the comment is above.

    Returns:
        "filler" when the text only repeats the name or has fewer than 2
        words, "wording" when it tells a history or says "we", else None.
    """
    got = words(description)
    if len(got) < 2 or all(w in STOP or w in name_words(name) for w in got):
        return "filler"
    if WORDING.search(description):
        return "wording"
    return None


def block_text(lines: list[str]) -> str:
    """Take the text out of the lines of a block comment.

    Args:
        lines: The lines of a `/** ... */` or `/* ... */` comment.

    Returns:
        The words of the comment without its stars, its `@tags` and the
        lines of a tag.
    """
    kept = []
    for raw in lines:
        line = re.sub(r"^\s*(/\*+|\*+/?)\s?", "", raw)
        line = re.sub(r"\*+/\s*$", "", line).strip()
        if line.startswith("@"):
            break
        kept.append(line)
    return " ".join(kept).strip()


def doc_above(lines: list[str], at: int) -> str | None:
    """Find the `/** */` block that stands above a line.

    Args:
        lines: The lines of the file.
        at: The index of the line the block should describe.

    Returns:
        The text of the block, or None when none stands there.
    """
    j = at - 1
    while j >= 0 and not lines[j].strip():
        j -= 1
    if j < 0 or not lines[j].rstrip().endswith("*/"):
        return None
    i = j
    while i >= 0 and "/*" not in lines[i]:
        i -= 1
    if i < 0 or not lines[i].lstrip().startswith("/**"):
        return None
    return block_text(lines[i:j + 1])


def opening_text(lines: list[str]) -> str:
    """Take the comment a TypeScript or JavaScript file opens with.

    Args:
        lines: The lines of the file.

    Returns:
        The words of the first comment, without licence and pragma lines;
        empty when the file opens with code.
    """
    i = 0
    while i < len(lines) and (not lines[i].strip() or lines[i].startswith("#!")
                              or lines[i].startswith("///")):
        i += 1
    if i >= len(lines):
        return ""
    first = lines[i].lstrip()
    if first.startswith("//"):
        out = []
        while i < len(lines) and lines[i].lstrip().startswith("//"):
            out.append(lines[i].lstrip()[2:].strip())
            i += 1
        text = out
    elif first.startswith("/*"):
        j = i
        while j < len(lines) and "*/" not in lines[j]:
            j += 1
        text = [block_text(lines[i:j + 1])]
    else:
        return ""
    keep = [t for t in text if not LICENCE.match(t) and not PRAGMA.match(t)]
    return " ".join(keep)


def web_findings(path: str, text: str) -> list[tuple[str, str]]:
    """Judge a TypeScript or JavaScript file.

    Args:
        path: The path relative to the repository.
        text: The text of the file.

    Returns:
        (kind, name) pairs: "opening" for a file with no opening comment,
        "export", "filler" and "wording" with the exported name.
    """
    lines = text.split("\n")
    out = []
    head = opening_text(lines)
    if len(words(head)) < MIN_WORDS:
        out.append(("opening", ""))
    elif WORDING.search(head):
        out.append(("wording", ""))
    if TEST_PATH.search(path) or path.endswith(".d.ts"):
        return out
    for i, line in enumerate(lines):
        m = EXPORT.match(line)
        if not m:
            continue
        doc = doc_above(lines, i)
        if doc is None:
            out.append(("export", m.group(1)))
            continue
        bad = judge(doc, m.group(1))
        if bad:
            out.append((bad, m.group(1)))
    return out


def c_findings(text: str) -> list[tuple[str, str]]:
    """Judge a C or C++ file of the host tests.

    Args:
        text: The text of the file.

    Returns:
        [("opening", "")] when the file does not open with a `/** */` block
        that holds `@file` and a `@brief` with text, else [].
    """
    m = re.match(r"\s*/\*[*!](.*?)\*/", text, re.S)
    ok = bool(m and "@file" in m.group(1)
              and re.search(r"@brief\s+\S", m.group(1)))
    return [] if ok else [("opening", "")]


def hash_findings(path: str, text: str) -> list[tuple[str, str]]:
    """Judge a shell script, a CMake file or a workflow.

    Args:
        path: The path relative to the repository.
        text: The text of the file.

    Returns:
        [("opening", "")] when the first line after the shebang, the
        licence lines and a workflow's `name:` is no comment of
        MIN_WORDS words or more, else [].
    """
    for raw in text.split("\n"):
        line = raw.strip()
        if not line or raw.startswith("#!"):
            continue
        if line.startswith("name:") and path.endswith(".yml"):
            continue
        if not line.startswith("#"):
            break
        body = line.lstrip("#").strip()
        if not body or LICENCE.match(body) or PRAGMA.match(body):
            continue
        if len(words(body)) >= MIN_WORDS and not WORDING.search(body):
            return []
        break
    return [("opening", "")]


def c_comments(text: str) -> list[tuple[int, str]]:
    """Take the comments out of a C or C++ source.

    Args:
        text: The source.

    Returns:
        The line each comment starts on and its text, without the markers.
        Strings and character constants are skipped.
    """
    out = []
    i, line, n = 0, 1, len(text)
    while i < n:
        char, nxt = text[i], text[i + 1:i + 2]
        if char == "\n":
            line += 1
            i += 1
        elif char == "/" and nxt == "/":
            j = text.find("\n", i)
            j = n if j < 0 else j
            out.append((line, text[i + 2:j]))
            i = j
        elif char == "/" and nxt == "*":
            j = text.find("*/", i + 2)
            j = n if j < 0 else j
            body = text[i + 2:j]
            out.append((line, body))
            line += body.count("\n")
            i = j + 2
        elif char in "\"'":
            j = i + 1
            while j < n and text[j] not in (char, "\n"):
                j += 2 if text[j] == "\\" else 1
            i = j + 1
        else:
            i += 1
    return out


def py_comments(text: str) -> list[tuple[int, str]]:
    """Take the comments and the docstrings out of a Python source.

    Args:
        text: The source.

    Returns:
        The line and the text of each `#` comment and of each string that
        stands alone as a statement; empty for a source that does not parse.
    """
    out = []
    try:
        previous = tokenize.NEWLINE
        for tok in tokenize.generate_tokens(io.StringIO(text).readline):
            if tok.type == tokenize.COMMENT:
                out.append((tok.start[0], tok.string[1:]))
            elif tok.type == tokenize.STRING and previous in (
                    tokenize.NEWLINE, tokenize.INDENT, tokenize.NL,
                    tokenize.DEDENT):
                out.append((tok.start[0], re.sub(
                    r"""^[A-Za-z]*(?:\"\"\"|'''|\"|')|(?:\"\"\"|'''|\"|')$""",
                    "", tok.string)))
            if tok.type not in (tokenize.COMMENT, tokenize.NL):
                previous = tok.type
    except (tokenize.TokenError, IndentationError, SyntaxError):
        return []
    return out


def used_to_is_history(view: str, m: re.Match) -> bool:
    """Tell whether a `used to` says what a thing did before.

    Args:
        view: The text of the comment.
        m: The match of "used to".

    Returns:
        False after a form of "be" or a modal verb, as in "is used to".
    """
    prev = re.findall(r"[A-Za-z]+", view[max(0, m.start() - 20):m.start()])
    return not (prev and prev[-1].lower() in PASSIVE | {"or", "and"})


def comment_findings(kind: str, text: str) -> list[tuple[str, str]]:
    """Judge the comments of a C or Python source for history.

    Args:
        kind: "c" or "py".
        text: The source.

    Returns:
        ("history", "LINE: WORD") for each number of a pull request and each
        word of HISTORY in a comment, quoted words left out.
    """
    out = []
    for line, body in (c_comments(text) if kind == "c" else py_comments(text)):
        view = QUOTED.sub(lambda m: " " * len(m.group(0)), body)
        for pat in (PR_NUMBER, HISTORY):
            for m in pat.finditer(view):
                if pat is HISTORY and m.group(0).lower() == "used to" \
                        and not used_to_is_history(view, m):
                    continue
                at = line + view.count("\n", 0, m.start())
                out.append(("history", f"{at}: {m.group(0)}"))
    return out


def comment_kind(path: str) -> str | None:
    """Tell whether the comments of a file are held to the history rule.

    Args:
        path: The path relative to the repository.

    Returns:
        "c", "py", or None.
    """
    if "third_party/" in path or "managed_components/" in path:
        return None
    for kind, roots in COMMENT_ROOTS.items():
        suffixes = C_SUFFIXES if kind == "c" else (".py",)
        if path.startswith(roots) and path.endswith(suffixes):
            return kind
    return None


def kind_of(path: str) -> str | None:
    """Tell which rule reads a file.

    Args:
        path: The path relative to the repository.

    Returns:
        "web", "c", "hash", or None for a file no rule reads.
    """
    name = path.rsplit("/", 1)[-1]
    if (path.startswith(SKIPPED) or "node_modules/" in path
            or name in VENDORED):
        return None
    if path.startswith(WEB_ROOTS) and path.endswith(WEB_SUFFIXES):
        return "web"
    if path.startswith("test/host/") and path.endswith(C_SUFFIXES):
        return "c"
    if (path.endswith(".sh") or name == "CMakeLists.txt"
            or path.endswith(".cmake")
            or (path.startswith(".github/workflows/")
                and path.endswith(".yml"))):
        return "hash"
    return None


def scan(root: pathlib.Path = REPO) -> list[str]:
    """Judge every tracked file.

    Args:
        root: The repository.

    Returns:
        The findings as `file<TAB>kind<TAB>name` lines, sorted.
    """
    out = []
    for path in tracked(root=root):
        kind = kind_of(path)
        spoken = comment_kind(path)
        if kind is None and spoken is None:
            continue
        try:
            text = (root / path).read_text(encoding="utf-8")
        except (OSError, UnicodeDecodeError):
            continue
        if spoken:
            out += [f"{path}\t{k}\t{n}"
                    for k, n in comment_findings(spoken, text)]
        if kind is None:
            continue
        if kind == "web":
            found = web_findings(path, text)
        elif kind == "c":
            found = c_findings(text)
        else:
            found = hash_findings(path, text)
        out += [f"{path}\t{k}\t{n}" for k, n in found]
    return sorted(out)


def main(argv: list[str] | None = None) -> int:
    """Run the tool.

    Args:
        argv: The arguments; sys.argv[1:] when None.

    Returns:
        0, or 1 when --check finds a finding.
    """
    parser = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    parser.add_argument("--check", action="store_true")
    parser.add_argument("--root", type=pathlib.Path, default=REPO,
                        help=argparse.SUPPRESS)
    args = parser.parse_args(argv)
    found = scan(args.root)
    if not args.check:
        print("\n".join(found))
        return 0
    for ln in found:
        print(f"{ln.replace(chr(9), ': ', 1).replace(chr(9), ' ')}"
              " (see tools/check_file_comments.py)")
    print(f"check_file_comments: {len(found)} finding(s)")
    return 1 if found else 0


if __name__ == "__main__":
    sys.exit(main())
