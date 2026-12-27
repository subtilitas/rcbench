"""Find the texts of the tables that a buffer in the C code cuts.

A German letter with an umlaut takes 2 bytes, so a text that fits its cells
can be longer than the buffer it is formatted into, and snprintf() cuts it
without a word.  tools/check_texts.py --check runs this rule over every C
file of shared/ and firmware/:

- a call snprintf(NAME, sizeof(NAME), ...) whose format or arguments are
  texts of the tables, with NAME an array of the function, the file or a
  struct;
- snprintf(NAME + k, sizeof(NAME) - k, ...), with a number for k, or with
  what k = snprintf(NAME, sizeof(NAME), ...) wrote before it;
- the same inside a function that takes the buffer and its size as two
  parameters, held to the array each of its callers hands in, through any
  number of such functions.

A text can come through a local pointer, const char *t = TR(...): each of the
values the function gives it before the call counts.  A field is looked up in
the struct its variable has, so that two structs may have a field of one name.
A module's state under the short name its header gives it, #define hp
hitec_panel_h, is looked up too.
A text that a function writes for some constants of a parameter alone,
if (form == LONG) or case LONG:, counts for the calls that pass one of them.

A text counts with its shortest arguments: 1 digit for a number, nothing
for a string that is no text of the tables.  What this finds is cut every
time it is shown.

What it does not see:

- a text that comes in as a parameter, out of an array, or as the value of
  another function, such as why_text(): it counts as 0 bytes;
- an offset k that is no number and no such snprintf(): it counts as 0;
- a call through a function pointer.

Run by itself it lists the calls with a text whose buffer it cannot size: a
size that is no number, or a struct it does not find.

SPDX-License-Identifier: MIT
"""

from __future__ import annotations

import functools
import re
import sys
from collections.abc import Callable
from dataclasses import dataclass, field
from pathlib import Path

import textdb

DIRS = ("shared", "firmware/panel/main", "firmware/node/main")
LOOKUP = re.compile(r"\bTR\(\s*(\w+)\s*\)|\bTX_(\w+)\b|\b(NSS?R?_T?X?_?\w+)\b")
CONVERSION = re.compile(
    r"%(?:%|[-+ #0]*(\d*)(?:\.(\d+|\*))?(?:hh|h|ll|l|z|j|t)?([a-zA-Z]))")
DEFINE = re.compile(r"^[ \t]*#[ \t]*define[ \t]+(\w+)[ \t]+(.+?)[ \t]*$",
                    re.M)
STRUCT = re.compile(r"\b(?:struct|union)\s*(\w*)\s*\{([^{}]*)\}")
FIELD = re.compile(r"(\w+)((?:\[[^\]]*\])*)\s*(?::\s*\w+\s*)?$")
NAME = r"\w+(?:\[[^\]]*\])?(?:(?:\.|->)\w+(?:\[[^\]]*\])?)*"
ARRAYS = re.compile(r"\bchar\s+(?=\w+\s*[\[,=])([^;]*);")
FUNCTION = re.compile(r"^(?!static_assert|_Static)[A-Za-z_][^;{}=#\n]*?"
                      r"\b(\w+)\(([^;{}]*?)\)\s*\n\{", re.M)


# For a parameter by its place, the constants it may have.
Guards = frozenset[tuple[int, frozenset[str]]]


@dataclass
class Function:
    """One C function."""

    path: str
    line: int       # the line its body starts on
    name: str
    params: list[str]
    body: str
    head: str = ""  # its parameters as written
    # What it formats into parameter i, by the constants its other parameters
    # must have for it: (bytes, the texts' keys).
    needs: dict[int, dict[Guards, tuple[int, str]]] = field(
        default_factory=dict)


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


def char_arrays(src: str) -> list[tuple[str, str]]:
    """Reads the arrays of char in some source.

    Args:
        src: The source.

    Returns:
        (the name, the words between its last brackets) of each.
    """
    out = []
    for m in ARRAYS.finditer(src):
        for d in split_args(m[1], 0)[0]:
            a = re.match(r"(\w+)(?:\[[^\]]*\])*\[([^\]]+)\]", d)
            if a is not None:
                out.append((a[1], a[2]))
    return out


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
                            params, src[m.end():end if end > 0 else None],
                            m[2]))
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


class Structs:
    """The structs of the sources, and the variables that have them."""

    def __init__(self, sources: dict[str, str]) -> None:
        """Reads them.

        Args:
            sources: Each file's source without comments.
        """
        # A struct's fields: the type and the array sizes of each.
        self.fields: dict[str, dict[str, tuple[str, list[str]]]] = {}
        self.alias: dict[str, str] = {}
        self.flat: dict[str, str] = {}
        self.externs: list[str] = []
        given: dict[str, set[str]] = {}
        for path, src in sources.items():
            if path.endswith(".h"):
                for m in DEFINE.finditer(src):
                    if re.fullmatch(r"[A-Za-z_]\w*", m[2]) and m[1] != m[2]:
                        given.setdefault(m[1], set()).add(m[2])
        # A name that two headers give away differently tells nothing.
        self.names = {k: v.pop() for k, v in given.items() if len(v) == 1}
        for path, src in sources.items():
            src = re.sub(r"\benum\s*\w*\s*\{[^{}]*\}", "int", src)
            while (m := STRUCT.search(src)) is not None:
                key = m[1] or f"anon{len(self.fields)}_"
                if key in self.fields:
                    key = f"{key}_{len(self.fields)}_"
                self.fields[key] = self.read(m[2])
                src = f"{src[:m.start()]} {key} {src[m.end():]}"
            self.flat[path] = src
            self.externs += re.findall(r"^extern[^;]*;", src, re.M)
            for m in re.finditer(r"\btypedef\s+(?:struct\s+)?(\w+)\s+(\w+)"
                                 r"\s*;", src):
                self.alias.setdefault(m[2], m[1])

    @staticmethod
    def read(body: str) -> dict[str, tuple[str, list[str]]]:
        """Reads a struct's fields.

        Args:
            body: The words between its braces.

        Returns:
            By name, (the type, the array sizes).
        """
        out = {}
        for line in body.split(";"):
            words = re.sub(r"\b(?:const|volatile|struct|unsigned|signed)\b",
                           " ", line).split(None, 1)
            if len(words) < 2:
                continue
            for d in split_args(words[1], 0)[0]:
                m = FIELD.search(d.strip())
                if m is not None:
                    out[m[1]] = (words[0], re.findall(r"\[([^\]]*)\]", m[2]))
        return out

    def of(self, name: str) -> str | None:
        """Follows a type's typedefs.

        Args:
            name: The type.

        Returns:
            The struct's key in fields, or None for no struct.
        """
        for _ in range(8):
            if name in self.fields:
                return name
            name = self.alias.get(name, "")
        return None

    @functools.cache  # noqa: B019 - one instance a run
    def outside(self, path: str) -> str:
        """A file without its functions' bodies.

        Args:
            path: The file.

        Returns:
            Its source.
        """
        return re.sub(r"^\{.*?^\}", "", self.flat[path], flags=re.S | re.M)

    def declared(self, src: str, name: str) -> tuple[str, list[str]] | None:
        """The last declaration of a variable in some source.

        Args:
            src: The source.
            name: The variable.

        Returns:
            (its type, its array sizes), or None.
        """
        last = None
        for m in re.finditer(
                rf"\b(\w+)[\s*]+(?:const\s+)?(?<!\w){name}\b"
                r"((?:\[[^\]]*\])*)\s*(?=[;=,)]|$)", src):
            if m[1] == "char" or self.of(m[1]) is not None:
                last = (m[1], re.findall(r"\[([^\]]*)\]", m[2]))
        return last

    def sizes(self, f: Function, at: int, expr: str) -> str:
        """Puts an array's size for each sizeof() in an expression.

        Args:
            f: The function it stands in.
            at: Its offset in the body.
            expr: The expression.

        Returns:
            It, with the sizeof() of what is no array left as it is.
        """
        for _ in range(4):
            out = re.sub(
                rf"\bsizeof\s*(?:\(\s*({NAME})\s*\)|({NAME}))",
                lambda m: "(" + (self.size(f, at, m[1] or m[2]) or m[0]) + ")",
                expr)
            if out == expr:
                break
            expr = out
        return expr

    def size(self, f: Function, at: int, expr: str) -> str | None:
        """The size of the array an expression names.

        Args:
            f: The function it stands in.
            at: Its offset in the body.
            expr: The expression: s->note, line, t[i], k.f.name.

        Returns:
            The words between the array's last brackets, or None.
        """
        parts = re.findall(r"(\w+)((?:\[[^\]]*\])*)",
                           re.sub(r"->", ".", expr))
        param = parts[0][0] in f.params
        outside = "" if param else self.outside(f.path)
        if len(parts) == 1 and not parts[0][1]:
            for src in (f.body[:at], outside):
                last = [size for name, size in char_arrays(src)
                        if name == parts[0][0]]
                if last:
                    return last[-1]
        got = (self.declared(f.body[:at], parts[0][0])
               or self.declared(f.head, parts[0][0])
               or self.declared(outside, parts[0][0]))
        if got is None and not param:
            others = {str(d): d for line in self.externs
                      if parts[0][0] in line
                      for d in [self.declared(line, parts[0][0])] if d}
            got = next(iter(others.values())) if len(others) == 1 else None
        if got is None and not param and parts[0][0] in self.names:
            # A state that a header gives a short name: #define hp panel_h.
            return self.size(f, at, self.names[parts[0][0]]
                             + expr[len(parts[0][0]):])
        for name, _ in parts[1:]:
            key = self.of(got[0]) if got is not None else None
            got = self.fields[key].get(name) if key is not None else None
        if got is None or got[0] != "char":
            return None
        index = parts[-1][1].count("[")
        return got[1][-1] if len(got[1]) == index + 1 else None


def through(f: Function, at: int, arg: str, texts: dict[str, textdb.Text]
            ) -> str:
    """Puts the texts a local pointer can hold in its place.

    Args:
        f: The function.
        at: The call's offset in its body.
        arg: The call's argument.
        texts: The tables' entries by key.

    Returns:
        The argument, or for a pointer's name the values the function gives
        it before the call that are texts.
    """
    if not re.fullmatch(r"[A-Za-z_]\w*", arg):
        return arg
    before = f.body[:at]
    start = max((m.start() for m in re.finditer(
        rf"\bchar\s*\*\s*(?:const\s+)?{arg}\b", before)), default=-1)
    if start < 0:
        return arg
    given = [m[1] for m in re.finditer(rf"\b{arg}\s*=(?!=)([^;]*);",
                                       before[start:])]
    return " : ".join(g for g in given if ids_of(g, texts)) or arg


def stands_for(f: Function, at: int, arg: str) -> str:
    """Puts the value of a local pointer or size in its place.

    Args:
        f: The function.
        at: The call's offset in its body.
        arg: The argument.

    Returns:
        What b stands for after char *b = s.line, or n after
        const size_t n = sizeof(s.line); else the argument.
    """
    if not re.fullmatch(r"[A-Za-z_]\w*", arg):
        return arg
    given = re.findall(rf"\b(?:char\s*\*\s*(?:const\s+)?|size_t\s+){arg}"
                       rf"\s*=\s*([^;]*);", f.body[:at])
    return given[-1].strip() if given and re.fullmatch(
        rf"(?:sizeof\s*\(?\s*)?{NAME}\s*\)?", given[-1].strip()) else arg


def guards(f: Function, at: int) -> Guards:
    """The constants a function's parameters must have at a call.

    Args:
        f: The function.
        at: The call's offset in its body.

    Returns:
        For a parameter p, what the if (p == A) and the case A: around the
        call name; nothing for one the function gives another value, except by
        p = (p == A) ? B : p, after which A counts as B.
    """
    out = []
    opened: list[int] = []
    for m in re.finditer(r"[{}]", f.body[:at]):
        if m[0] == "{":
            opened.append(m.start())
        elif opened:
            opened.pop()
    for k, p in enumerate(f.params):
        given = re.findall(rf"\b{p}\s*=(?!=)\s*([^;]*);", f.body) if p else []
        turns = [re.fullmatch(rf"\(?{p}\s*==\s*(\w+)\)?\s*\?\s*(\w+)"
                              rf"\s*:\s*{p}", g) for g in given]
        if not p or None in turns:
            continue
        for b in opened:
            head = f.body[:b].rstrip()
            cond = re.search(r"\bif\s*\(((?:[^(){};]|\([^(){};]*\))*)\)$",
                             head)
            names = None
            if cond is not None:
                every = cond[1].split("||")
                each = [re.search(rf"(?:^|&&|\()\s*{p}\s*==\s*([A-Z]\w+)", t)
                        for t in every]
                names = {e[1] for e in each if e} if all(each) else None
            elif re.search(rf"\bswitch\s*\(\s*{p}\s*\)$", head):
                last = re.findall(r"((?:\b(?:case\s+\w+|default)\s*:\s*)+)",
                                  f.body[b:at])
                if last and "default" not in last[-1]:
                    names = set(re.findall(r"case\s+(\w+)", last[-1]))
            if names:
                names |= {t[1] for t in turns if t[2] in names}
                out.append((k, frozenset(names)))
    return frozenset(out)


def split_offset(buf: str, size: str) -> tuple[str, str] | None:
    """Takes a call's buffer and size apart.

    Args:
        buf: NAME or NAME + k.
        size: sizeof(NAME) or sizeof(NAME) - k.

    Returns:
        (NAME, k), k "" for none; None for a size that is not the name's.
    """
    buf, size = (re.sub(r"\((?:size_t|unsigned|int)\)\s*", "", x)
                 for x in (buf, size))
    buf = re.sub(r"^&\s*(.+)\[([^\]]*)\]$", r"\1 + \2", buf)
    b = re.fullmatch(rf"({NAME})(?:\s*\+\s*(.+))?", buf)
    z = re.fullmatch(rf"sizeof\s*\(?\s*({NAME})\s*\)?(?:\s*-\s*(.+))?", size)
    if b is None or z is None or b[1] != z[1] or (b[2] or "") != (z[2] or ""):
        return None
    return b[1], b[2] or ""


def judge(root: Path, texts: dict[str, textdb.Text]
          ) -> tuple[list[str], list[str]]:
    """Holds every buffer to the texts it takes.

    Args:
        root: The tree's root.
        texts: The tables' entries by key.

    Returns:
        (one line for each text a buffer cuts, one for each call with a text
        whose buffer has no size here).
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
    found_calls = {id(f): [(name, args[:2] + [through(f, at, a, texts)
                                              for a in args[2:]]
                            if name == "snprintf" else args, at)
                           for name, args, at in calls(f.body)]
                   for f in funcs}
    structs = Structs(sources)
    known: dict[tuple[str, ...], tuple[int, str]] = {}

    def wanted(f: Function, name: str, args: list[str], i: int
               ) -> dict[Guards, tuple[int, str]]:
        """What the call writes into its argument i, with i + 1 its size.

        By the constants f's own parameters must have for it.

        Returns:
            The need of the argument for each set of guards, as a (size, text)
            pair; empty when the call writes nothing into it.
        """
        if name == "snprintf":
            if i != 0 or len(args) < 3:
                return {}
            given = tuple(args[2:])
            if given not in known:
                known[given] = need_of(args[2:], texts)
            return {frozenset(): known[given]} if known[given][0] else {}
        out: dict[Guards, tuple[int, str]] = {}
        here = [g for g in by_name.get(name, []) if g.path == f.path] \
            or by_name.get(name, [])
        for g in here:
            for held, n in g.needs.get(i, {}).items():
                mine = []
                for k, names in held:
                    arg = args[k] if k < len(args) else ""
                    if arg in f.params:
                        mine.append((f.params.index(arg), names))
                    elif re.fullmatch(r"[A-Z][A-Z0-9_]+", arg) \
                            and arg not in names:
                        break
                else:
                    key = frozenset(mine)
                    out[key] = max(n, out.get(key, (0, "")))
        return out

    def wants(f: Function, name: str, args: list[str], i: int
              ) -> tuple[int, str]:
        """The most the call can write into its argument i."""
        return max(wanted(f, name, args, i).values(), default=(0, ""))

    changed = True
    while changed:
        changed = False
        for f in funcs:
            for name, args, at in found_calls[id(f)]:
                for i in range(len(args) - 1):
                    if args[i] not in f.params:
                        continue
                    k = f.params.index(args[i])
                    if f.params[k + 1:k + 2] != [args[i + 1]]:
                        continue
                    for held, n in wanted(f, name, args, i).items():
                        key = held | guards(f, at)
                        mine = f.needs.setdefault(k, {})
                        if n[0] > mine.get(key, (0, ""))[0]:
                            mine[key] = n
                            changed = True
    out, unseen = [], []
    for f in funcs:
        for name, args, at in found_calls[id(f)]:
            for i in range(len(args) - 1):
                n, keys = wants(f, name, args, i)
                if n == 0 or args[i] == "NULL" or (
                        args[i] in f.params and args[i + 1] in f.params):
                    continue
                where = f"{f.path}:{f.line + f.body.count(chr(10), 0, at)}: "
                buf, cap = (stands_for(f, at, a) for a in args[i:i + 2])
                took = split_offset(buf, cap) or (buf, "")
                # The size passed and the array's own: the smaller one cuts.
                own = structs.size(f, at, took[0])
                rooms = [size_of(structs.sizes(f, at, x), macros)
                         for x in (own or "", "" if took[1] else cap)]
                room = min((x for x in rooms if x is not None), default=None)
                if room is None:
                    unseen.append(f"{where}{f.name}(): {args[i]}, "
                                  f"{args[i + 1]}: {keys}")
                    continue
                n += offset(f, at, took, macros, found_calls[id(f)], wants)
                if n + 1 > room:
                    out.append(f"{where}{f.name}(): {took[0]}"
                               f"[{room}] cuts {keys}, {n + 1} bytes")
    return sorted(set(out)), sorted(set(unseen))


def offset(f: Function, at: int, took: tuple[str, str],
           macros: dict[str, str], found: list[tuple[str, list[str], int]],
           wants: Callable[..., tuple[int, str]]) -> int:
    """The bytes that stand in the buffer before a call writes.

    Args:
        f: The function.
        at: The call's offset in its body.
        took: The buffer's name and the offset's expression.
        macros: Every macro without parameters.
        found: The function's calls.
        wants: What a call writes at least.

    Returns:
        The number, what the snprintf() that gave the offset its value
        writes at least, or 0 for an offset that is neither.
    """
    name, k = took
    if not k:
        return 0
    k = re.sub(r"\(\s*\w+\s*\)\s*", "", k)
    number = size_of(k, macros)
    if number is not None:
        return number
    if not re.fullmatch(r"\w+", k):
        return 0
    last = None
    for m in re.finditer(rf"\b{k}\s*(\+?=)(?!=)\s*(?:\(\w+\)\s*)?",
                         f.body[:at]):
        last = m
    if last is None or last[1] != "=":
        return 0
    return next((wants(f, n, args, 0)[0] for n, args, start in found
                 if start == last.end() and n == "snprintf"
                 and args[0] == name), 0)


def problems(root: Path, texts: dict[str, textdb.Text]) -> list[str]:
    """The texts a buffer cuts.

    Args:
        root: The tree's root.
        texts: The tables' entries by key.

    Returns:
        One line for each.
    """
    return judge(root, texts)[0]


def check(texts: list[textdb.Text], root: Path, listed: bool = False) -> int:
    """Prints the texts a buffer cuts.

    Args:
        texts: The entries of textdb.read_all().
        root: The tree's root.
        listed: Print the calls it cannot follow too.

    Returns:
        1 when there are any, else 0.
    """
    found, unseen = judge(root, {t.key: t for t in texts if t.macro})
    if listed:
        for line in unseen:
            print(f"not followed: {line}")
    for line in found:
        print(line, file=sys.stderr)
    if found:
        print("a buffer is shorter than the text it takes: make it larger",
              file=sys.stderr)
        return 1
    print("every buffer holds the texts it takes; "
          f"{len(unseen)} calls not followed, "
          "tools/text_buffers.py lists them")
    return 0


def main() -> int:
    """Lists the cut texts and the calls it cannot follow.

    Returns:
        1 when a buffer cuts a text, else 0.
    """
    return check(textdb.read_all(textdb.ROOT), textdb.ROOT, listed=True)


if __name__ == "__main__":
    sys.exit(main())
