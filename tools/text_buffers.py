"""Find the texts of the tables that a buffer in the C code cuts.

A German letter with an umlaut takes 2 bytes, so a text that fits its cells
can be longer than the buffer it is formatted into, and snprintf() cuts it
without a word.  tools/check_texts.py --check runs this rule over every C
file of shared/ and firmware/:

- a call snprintf(NAME, sizeof(NAME), ...) whose format or arguments are
  texts of the tables, with NAME an array of the function, the file or a
  struct;
- the same inside a function that takes the buffer and its size as two
  parameters, held to the array each of its callers hands in, through any
  number of such functions.

A text counts with its shortest arguments: 1 digit for a number, nothing
for a string that is no text of the tables.  What this finds is cut every
time it is shown.  An array in a struct counts with the longest of its name.
A size that is no number after the macros are read, and a call through a
pointer, are not followed.

SPDX-License-Identifier: MIT
"""

from __future__ import annotations

import re
import sys
from dataclasses import dataclass, field
from pathlib import Path

import textdb

DIRS = ("shared", "firmware/panel/main", "firmware/node/main")
LOOKUP = re.compile(r"\bTR\(\s*(\w+)\s*\)|\bTX_(\w+)\b|\b(NSS?R?_T?X?_?\w+)\b")
CONVERSION = re.compile(
    r"%(?:%|[-+ #0]*(\d*)(?:\.(\d+|\*))?(?:hh|h|ll|l|z|j|t)?([a-zA-Z]))")
DEFINE = re.compile(r"^[ \t]*#[ \t]*define[ \t]+(\w+)[ \t]+(.+?)[ \t]*$",
                    re.M)
ARRAY = re.compile(r"\bchar\s+(?:\w+(?:\[[^\]]*\])?\s*(?:=[^;,]*)?,\s*)*"
                   r"(\w+)\[([^\]\[]+)\]")
FUNCTION = re.compile(r"^(?!static_assert|_Static)[A-Za-z_][^;{}=#\n]*?"
                      r"\b(\w+)\(([^;{}]*?)\)\s*\n\{", re.M)


@dataclass
class Function:
    """One C function."""

    path: str
    line: int       # the line its body starts on
    name: str
    params: list[str]
    body: str
    # What it formats into parameter i: (bytes, the texts' keys).
    needs: dict[int, tuple[int, str]] = field(default_factory=dict)


def blank_comments(src: str) -> str:
    """Puts spaces for comments, so that offsets and lines stay.

    Args:
        src: A C source.

    Returns:
        The source without the words of its comments.
    """
    return re.sub(r'"(?:[^"\\\n]|\\.)*"|/\*.*?\*/|//[^\n]*',
                  lambda m: m[0] if m[0][0] == '"'
                  else re.sub(r"[^\n]", " ", m[0]), src, flags=re.S)


def split_args(src: str, start: int) -> tuple[list[str], int]:
    """Splits a call's arguments.

    Args:
        src: The source.
        start: The offset after the call's opening parenthesis.

    Returns:
        (the arguments, the offset of the closing parenthesis).
    """
    out, depth, at, i = [], 0, start, start
    while i < len(src):
        c = src[i]
        if c == '"':
            i += 1
            while i < len(src) and src[i] != '"':
                i += 2 if src[i] == "\\" else 1
        elif c in "([{":
            depth += 1
        elif c in ")]}":
            if depth == 0:
                break
            depth -= 1
        elif c == "," and depth == 0:
            out.append(src[at:i].strip())
            at = i + 1
        i += 1
    out.append(src[at:i].strip())
    return out, i


def size_of(expr: str, macros: dict[str, str], depth: int = 0) -> int | None:
    """Works out an array's size.

    Args:
        expr: The expression between the brackets.
        macros: Every macro without parameters.
        depth: How many macros led here.

    Returns:
        The number, or None for an expression that is not one.
    """
    if depth > 8:
        return None
    words = {}
    for w in set(re.findall(r"\b[A-Za-z_]\w*\b", expr)):
        if w not in macros:
            return None
        n = size_of(macros[w], macros, depth + 1)
        if n is None:
            return None
        words[w] = n
    text = re.sub(r"\b[A-Za-z_]\w*\b", lambda m: str(words[m[0]]),
                  re.sub(r"\b(\d+)[uUlL]+\b", r"\1", expr))
    if not re.fullmatch(r"[\d+*/() -]+", text):
        return None
    try:
        return int(eval(text.replace("/", "//"),  # noqa: S307 - digits only
                        {"__builtins__": {}}))
    except (SyntaxError, ZeroDivisionError):
        return None


def ids_of(arg: str, texts: dict[str, textdb.Text]) -> list[str]:
    """The tables' texts an argument can be.

    Args:
        arg: A call's argument.
        texts: The tables' entries by key.

    Returns:
        Their keys.
    """
    return [k for m in LOOKUP.finditer(arg)
            for k in [m[1] or m[2] or m[3]] if k in texts]


def shortest(fmt: str, given: list[int]) -> int:
    """The bytes a format writes at least.

    Args:
        fmt: The format.
        given: The bytes of each argument that is a text, else 0.

    Returns:
        The bytes without the end.
    """
    left = list(given)
    total = 0
    last = 0
    for m in CONVERSION.finditer(fmt):
        total += len(fmt[last:m.start()].encode())
        last = m.end()
        if m[0] == "%%":
            total += 1
            continue
        have = left.pop(0) if left else 0
        if m[2] and m[2].isdigit() and m[3] == "s":
            have = min(have, int(m[2]))
        total += max(have, int(m[1] or 0), 0 if m[3] == "s" else 1)
    return total + len(fmt[last:].encode())


def need_of(args: list[str], texts: dict[str, textdb.Text]) -> tuple[int, str]:
    """What an snprintf() writes at least, in the longer language.

    Args:
        args: Its arguments from the format on.
        texts: The tables' entries by key.

    Returns:
        (bytes without the end, the keys of the texts); (0, "") for a call
        without a text.
    """
    fmt_ids = ids_of(args[0], texts)
    arg_ids = [ids_of(a, texts) for a in args[1:]]
    if not fmt_ids and not any(arg_ids):
        return 0, ""
    best = (0, "")
    for lang in ("en", "german"):
        def size(k: str, lang: str = lang) -> int:
            return len(getattr(texts[k], lang).encode())
        longest = [max(i, key=size) if i else "" for i in arg_ids]
        given = [size(k) if k else 0 for k in longest]
        formats = [(k, getattr(texts[k], lang)) for k in fmt_ids]
        if not formats:
            lits = re.findall(r'"((?:[^"\\]|\\.)*)"', args[0])
            formats = [("", "".join(lits))]
        for key, fmt in formats:
            n = shortest(fmt, given)
            if n > best[0]:
                best = (n, " ".join(k for k in [key, *longest] if k))
    return best


def functions(path: str, src: str) -> list[Function]:
    """Reads the functions of a file.

    Args:
        path: The file, from the root.
        src: Its source without comments.

    Returns:
        Each with its parameters' names and its body.
    """
    out = []
    for m in FUNCTION.finditer(src):
        end = src.find("\n}", m.end())
        params = [re.sub(r"\[[^\]]*\]", "", p).split()[-1].lstrip("*")
                  if p.strip() else "" for p in m[2].split(",")]
        out.append(Function(path, src.count("\n", 0, m.end()) + 1, m[1],
                            params, src[m.end():end if end > 0 else None]))
    return out


def calls(body: str) -> list[tuple[str, list[str], int]]:
    """Every call in a function's body.

    Args:
        body: The body.

    Returns:
        (the function's name, its arguments, the offset) of each.
    """
    return [(m[1], split_args(body, m.end())[0], m.start())
            for m in re.finditer(r"\b([A-Za-z_]\w*)\(", body)
            if m[1] not in ("if", "for", "while", "switch", "return",
                            "sizeof", "TR")]


def problems(root: Path, texts: dict[str, textdb.Text]) -> list[str]:
    """Holds every buffer to the texts it takes.

    Args:
        root: The tree's root.
        texts: The tables' entries by key.

    Returns:
        One line for each text a buffer cuts.
    """
    sources = {}
    macros: dict[str, str] = {}
    for d in DIRS:
        for p in sorted((root / d).rglob("*.[ch]")):
            src = blank_comments(p.read_text(encoding="utf-8",
                                             errors="replace"))
            sources[p.relative_to(root).as_posix()] = src
            macros.update((m[1], m[2]) for m in DEFINE.finditer(src))
    funcs = [f for path, src in sources.items() if path.endswith(".c")
             for f in functions(path, src)]
    by_name: dict[str, list[Function]] = {}
    for f in funcs:
        by_name.setdefault(f.name, []).append(f)
    found_calls = {id(f): calls(f.body) for f in funcs}
    fields: dict[str, int] = {}
    for src in sources.values():
        for m in ARRAY.finditer(src):
            room = size_of(m[2], macros)
            if room is not None:
                fields[m[1]] = max(room, fields.get(m[1], 0))
    known: dict[tuple[str, ...], tuple[int, str]] = {}

    def wants(f: Function, name: str, args: list[str], i: int
              ) -> tuple[int, str]:
        """What the call writes into its argument i, with i + 1 its size."""
        if name == "snprintf":
            if i != 0 or len(args) < 3:
                return 0, ""
            given = tuple(args[2:])
            if given not in known:
                known[given] = need_of(args[2:], texts)
            return known[given]
        here = [g for g in by_name.get(name, []) if g.path == f.path] \
            or by_name.get(name, [])
        return max((g.needs.get(i, (0, "")) for g in here), default=(0, ""))

    changed = True
    while changed:
        changed = False
        for f in funcs:
            for name, args, _ in found_calls[id(f)]:
                for i in range(len(args) - 1):
                    if args[i] not in f.params:
                        continue
                    k = f.params.index(args[i])
                    if f.params[k + 1:k + 2] != [args[i + 1]]:
                        continue
                    n = wants(f, name, args, i)
                    if n[0] > f.needs.get(k, (0, ""))[0]:
                        f.needs[k] = n
                        changed = True
    out = []
    for f in funcs:
        outside = {m[1]: m[2] for m in ARRAY.finditer(
            re.sub(r"^\{.*?^\}", "", sources[f.path], flags=re.S | re.M))}
        inside = [(m.start(), m[1], m[2]) for m in ARRAY.finditer(f.body)]
        for name, args, at in found_calls[id(f)]:
            for i in range(len(args) - 1):
                m = re.fullmatch(r"sizeof\s*\(?\s*([\w.>-]+)\s*\)?",
                                 args[i + 1])
                if m is None or m[1] != args[i]:
                    continue
                if re.search(r"[.>]", args[i]):
                    room = fields.get(re.split(r"\.|->", args[i])[-1])
                else:
                    # The declaration last seen before the call.
                    size = next((e for start, who, e in reversed(inside)
                                 if who == args[i] and start < at),
                                outside.get(args[i]))
                    room = size_of(size, macros) if size is not None else None
                n, keys = wants(f, name, args, i)
                if room is not None and n + 1 > room:
                    line = f.line + f.body.count("\n", 0, at)
                    out.append(f"{f.path}:{line}: {f.name}(): {args[i]}"
                               f"[{room}] cuts {keys}, {n + 1} bytes")
    return sorted(set(out))


def check(texts: list[textdb.Text], root: Path) -> int:
    """Prints the texts a buffer cuts.

    Args:
        texts: The entries of textdb.read_all().
        root: The tree's root.

    Returns:
        1 when there are any, else 0.
    """
    found = problems(root, {t.key: t for t in texts if t.macro})
    for line in found:
        print(line, file=sys.stderr)
    if found:
        print("a buffer is shorter than the text it takes: make it larger",
              file=sys.stderr)
        return 1
    print("every buffer holds the texts it takes")
    return 0
