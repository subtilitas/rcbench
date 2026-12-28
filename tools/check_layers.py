#!/usr/bin/env python3
"""Hold the modules of the repository to their layers.

`tools/layers.txt` puts every module of `shared/`, `protocols/`,
`firmware/`, the touch injector and the web pages on a level and names the
modules it uses.  This tool reads the `#include` lines of the C sources and
the relative imports of the TypeScript and JavaScript sources and fails on

- an include of a module on a higher level (upward) or on the same level
  (sideways);
- an include of a lower module that the line of the including module does
  not name;
- a cycle between modules, with its path;
- a private header, `*_int.h`, included outside its module;
- a test seam, a `*_test.h` outside an `include/` folder, included outside its
  module: what only the host tests call is not the firmware's to call;
- any header named `*_test.h` included by a firmware file, so that the name
  alone tells;
- a header name two other modules own, since the reader cannot tell which
  one a build takes;
- a source in no module of the list, a module of the list without a source,
  and a use of the list that no include needs, so the list is the graph.

An include is found by its path as written, matched against the end of the
headers' paths; a file the tree does not have is a library's or a build's.
Tests (`test/`, `e2e/`) may include anything and are not read; `tests` stands
for the web tests where a line of the list allows a module to import them.
check_cmake_edges.py holds the CMake files to the same includes.

The tables of the levels in docs/Building.md and docs/Building-de.md are
written from the list; check_api_modules.py writes the levels of the C
reference from it.

    python3 tools/check_layers.py --check     exit 1 on a broken rule
    python3 tools/check_layers.py --update    write the tables

SPDX-License-Identifier: MIT
"""

from __future__ import annotations

import argparse
import collections
import dataclasses
import pathlib
import posixpath
import re
import sys

from lib.git import tracked

REPO = pathlib.Path(__file__).resolve().parent.parent
LIST = "tools/layers.txt"
DOCS = {"en": "docs/Building.md", "de": "docs/Building-de.md"}
START = "<!-- layers:start -->"
END = "<!-- layers:end -->"

#: The folders whose sources belong to a module of the list.
ROOTS = ("shared/", "protocols/", "firmware/", "third_party/",
         "testbench/touch-injector/", "configurator/", "inlay/", "flasher/",
         "viewer/", "web/shared/")
#: The name that stands for the tests in the list.
TESTS = "tests"
C_SOURCES = (".c", ".cc", ".cpp", ".S", ".h", ".hpp", ".def", ".inc", ".pio")
HEADERS = (".h", ".hpp", ".def", ".inc")
WEB_SOURCES = (".ts", ".tsx", ".js", ".mjs")

_HEAD = re.compile(r"\[(\w+) (\d+) \| ([^|\]]+) \| ([^|\]]+)\]")
_LINE = re.compile(r"([\w./*-]+):((?: [\w./-]+)*)")
_COMMENT = re.compile(r'/\*.*?\*/|//[^\n]*|"(?:\\.|[^"\\\n])*"', re.S)
_INCLUDE = re.compile(r'^[ \t]*#[ \t]*include[ \t]*[<"]([^">\n]+)[">]', re.M)
_IMPORT = re.compile(
    r"""^[ \t]*(?:import|export)\b[^'"`;=()]*['"](\.{1,2}/[^'"\n]+)['"]"""
    r"""|\b(?:import|require)\(\s*['"](\.{1,2}/[^'"\n]+)['"]"""
    r"""|\bnew URL\(\s*['"](\.{1,2}/[^'"\n]+)['"]""", re.M)


@dataclasses.dataclass
class Layers:
    """The list: levels from the top down, and each module's line.

    Attributes:
        levels: (stack, number, English, German, modules) in file order.
        rank: Module to (stack, number).
        uses: Module to the modules its line names.
        row: Module to the number of its line.
    """

    levels: list[tuple[str, int, str, str, list[str]]]
    rank: dict[str, tuple[str, int]]
    uses: dict[str, list[str]]
    row: dict[str, int]


@dataclasses.dataclass(frozen=True)
class Edge:
    """One include of another module.

    Attributes:
        path: The including file.
        line: The include's line number.
        name: The header or import as written.
        source: The including module.
        target: The included module.
        seam: Whether the header is a test seam of the target.
    """

    path: str
    line: int
    name: str
    source: str
    target: str
    seam: bool = False


def read_list(text: str) -> tuple[Layers, list[str]]:
    """Read tools/layers.txt.

    Args:
        text: The file's text.

    Returns:
        The list, and what is wrong with it: a line that is none, a level
        out of order, a module twice, a use of an unknown, an equal or a
        higher module.
    """
    out = Layers([], {}, {}, {})
    problems = []
    joined: list[tuple[int, str]] = []
    for no, raw in enumerate(text.splitlines(), 1):
        line = raw.split("#", 1)[0].rstrip()
        if not line:
            continue
        if line[0] in " \t" and joined:
            joined[-1] = (joined[-1][0], f"{joined[-1][1]} "
                          + " ".join(line.split()))
        else:
            joined.append((no, line))
    for no, line in joined:
        head, item = _HEAD.fullmatch(line), _LINE.fullmatch(line)
        if head:
            stack, number = head[1], int(head[2])
            last = [lv[1] for lv in out.levels if lv[0] == stack]
            if last and number != last[-1] - 1:
                problems.append(f"{LIST}:{no}: level {stack} {number} stands "
                                f"below {stack} {last[-1]}: the levels go "
                                "down by 1")
            out.levels.append((stack, number, head[3], head[4], []))
        elif item and out.levels:
            module, used = item[1], item[2].split()
            if module in out.rank:
                problems.append(f"{LIST}:{no}: {module} has two lines: keep "
                                "one")
                continue
            out.rank[module] = out.levels[-1][:2]
            out.uses[module] = used
            out.row[module] = no
            out.levels[-1][4].append(module)
        else:
            problems.append(f"{LIST}:{no}: neither a level "
                            "`[stack 3 | English | German]` nor a module "
                            f"`folder: used used`: {line}")
    for module, used in out.uses.items():
        for name in used:
            if name == TESTS:
                continue
            if used.count(name) > 1:
                problems.append(f"{LIST}:{out.row[module]}: {module} names "
                                f"{name} twice")
            home = module_of(name, out)
            if home is None or (home != name and not home.endswith("/*")):
                problems.append(f"{LIST}:{out.row[module]}: {module} uses "
                                f"{name}, which has no line")
            elif not below(out, name, module):
                problems.append(f"{LIST}:{out.row[module]}: {module} uses "
                                f"{name}, which is not on a lower level of "
                                "its stack")
    return out, list(dict.fromkeys(problems))


def module_of(path: str, layers: Layers) -> str | None:
    """Find the line of the list that covers a path.

    Args:
        path: A file or a folder, relative to the repository.
        layers: The list.

    Returns:
        The longest module that holds it, `protocols/*` for a folder under a
        starred line, or None.
    """
    parts = path.split("/")
    for n in range(len(parts), 0, -1):
        name = "/".join(parts[:n])
        if name in layers.rank:
            return name
        star = "/".join([*parts[:n - 1], "*"])
        if star in layers.rank:
            return star
    return None


def named(path: str, layers: Layers) -> str | None:
    """Name the module of a path, the folder itself under a starred line.

    Args:
        path: A file, relative to the repository.
        layers: The list.

    Returns:
        `protocols/kst` style, or None when no line covers it.
    """
    line = module_of(path, layers)
    if line is None or not line.endswith("/*"):
        return line
    return "/".join(path.split("/")[:line.count("/") + 1])


def rank_of(module: str, layers: Layers) -> tuple[str, int]:
    """Give the stack and the level of a module.

    Args:
        module: A module as named() gives it.
        layers: The list.

    Returns:
        (stack, level).
    """
    return layers.rank[module_of(module, layers) or module]


def below(layers: Layers, lower: str, upper: str) -> bool:
    """Tell whether one module is on a lower level of the other's stack.

    Args:
        layers: The list.
        lower: The module that is used.
        upper: The module that uses it.

    Returns:
        True when it is.
    """
    a, b = rank_of(lower, layers), rank_of(upper, layers)
    return a[0] == b[0] and a[1] < b[1]


def tree_files(root: pathlib.Path) -> list[str]:
    """List the files of the tree, new ones included.

    Args:
        root: The repository root.

    Returns:
        Paths relative to it, with /, less those deleted on disk.
    """
    return [p for p in tracked(root=root, new=True) if (root / p).is_file()]


def is_test(path: str) -> bool:
    """Tell whether a path is a test's or a build tool's configuration.

    Args:
        path: The path.

    Returns:
        True under a folder `test` or `e2e`, and for `*.config.ts`.
    """
    parts = path.split("/")
    return (any(p in ("test", "e2e") for p in parts[:-1])
            or parts[-1].endswith(".config.ts"))


def is_seam(path: str) -> bool:
    """Tell whether a header is a test seam: what the host tests alone call.

    Args:
        path: The header, relative to the repository.

    Returns:
        True for a `*_test.h` that is not in an `include/` folder.
        `shared/servo/include/servo_test.h` is the servo test's interface.
    """
    return path.endswith("_test.h") and "include" not in path.split("/")


def without_comments(text: str) -> str:
    """Blank the comments of a C text and keep its lines and strings.

    Args:
        text: The text.

    Returns:
        The text with as many lines as before.
    """
    return _COMMENT.sub(
        lambda m: m[0] if m[0][0] == '"' else "\n" * m[0].count("\n"), text)


def includes(path: str, text: str) -> list[tuple[int, str]]:
    """Find what a source includes or imports by a relative path.

    Args:
        path: The file, for its kind.
        text: Its text.

    Returns:
        (line number, name as written) an include.
    """
    if path.endswith(WEB_SOURCES):
        return [(text.count("\n", 0, m.end()) + 1, m[1] or m[2] or m[3])
                for m in _IMPORT.finditer(text)]
    text = without_comments(text)
    return [(text.count("\n", 0, m.end()) + 1, m[1])
            for m in _INCLUDE.finditer(text)]


def graph(root: pathlib.Path, layers: Layers, files: list[str]
          ) -> tuple[list[Edge], list[str], set[str]]:
    """Read the includes between modules.

    Args:
        root: The repository root.
        layers: The list.
        files: The files of the tree.

    Returns:
        The includes that leave their module, the problems found while
        reading, and the modules that hold a source.
    """
    owners = collections.defaultdict(list)
    for path in files:
        if (path.endswith(HEADERS) and path.startswith(ROOTS)
                and not is_test(path)):
            owners[path.rsplit("/", 1)[-1]].append(path)
    edges, problems, held = [], [], set()
    known = set(files)
    for path in files:
        if (not path.startswith(ROOTS) or is_test(path)
                or not path.endswith(C_SOURCES + WEB_SOURCES)):
            continue
        source = named(path, layers)
        if source is None:
            problems.append(f"{path} is in no module of {LIST}: give its "
                            "folder a line on the level above the modules it "
                            "uses")
            continue
        held.add(source)
        web = path.endswith(WEB_SOURCES)
        text = (root / path).read_text(encoding="utf-8", errors="replace")
        for line, name in includes(path, text):
            if web:
                hit = posixpath.normpath(posixpath.join(
                    posixpath.dirname(path), name))
                hits = [hit] if hit in known else []
            else:
                tail = "/" + re.sub(r"^(?:\.{1,2}/)+", "", name)
                hits = [p for p in owners[name.rsplit("/", 1)[-1]]
                        if ("/" + p).endswith(tail)]
            targets = {TESTS if is_test(p) else named(p, layers)
                       for p in hits}
            if not targets or source in targets:
                continue
            if len(targets) > 1:
                problems.append(
                    f"{path}:{line} includes {name}, and "
                    f"{' and '.join(sorted(map(str, targets)))} each have a "
                    "header of that name: rename one, or the include path "
                    "decides which one is read")
                continue
            target = targets.pop()
            if target is None:
                problems.append(f"{path}:{line} includes {name} from "
                                f"{hits[0]}, which is in no module of {LIST}")
                continue
            edges.append(Edge(path, line, name, source, target,
                              any(is_seam(p) for p in hits)))
    return edges, problems, held


def cycles(edges: list[Edge]) -> list[list[str]]:
    """Find the cycles between modules.

    Args:
        edges: The includes.

    Returns:
        For each group of modules that reach each other one shortest cycle,
        from its first module by name back to it.
    """
    after = collections.defaultdict(set)
    for e in edges:
        after[e.source].add(e.target)

    def way(start: str) -> list[str] | None:
        seen = {start: [start]}
        todo = collections.deque([start])
        while todo:
            at = todo.popleft()
            for to in sorted(after[at]):
                if to == start:
                    return [*seen[at], start]
                if to not in seen:
                    seen[to] = [*seen[at], to]
                    todo.append(to)
        return None

    out, told = [], set()
    for module in sorted(after):
        found = None if module in told else way(module)
        if found:
            out.append(found)
            told |= set(found)
    return out


def judge(edge: Edge, layers: Layers) -> str | None:
    """Hold one include to the rules.

    Args:
        edge: The include.
        layers: The list.

    Returns:
        A sentence with the rule and what to do, or None.
    """
    a, b = edge.source, edge.target
    said = f"{edge.path}:{edge.line} includes {edge.name} of {b}"
    line = module_of(a, layers) or a
    if b == TESTS:
        if TESTS in layers.uses[line]:
            return None
        return f"{said}: the product uses no test code. Move it out of there"
    if edge.name.endswith("_int.h"):
        return (f"{said}: a header named _int.h is private to its module. "
                f"Use a public header of {b}, or give what {a} needs one "
                "there")
    if edge.seam or (a.startswith("firmware/")
                     and edge.name.endswith("_test.h")):
        return (f"{said}: a header named _test.h is the seam of the host "
                "tests, and no firmware includes one. Move "
                f"what {a} needs to a public header of {b}")
    (sa, na), (sb, nb) = rank_of(a, layers), rank_of(b, layers)
    if sa != sb:
        return f"{said}: the {sa} and the {sb} do not use each other"
    if nb >= na:
        kind = ("upward", "above") if nb > na else ("sideways", "beside")
        return (f"{said}: {kind[0]} include, {b} (level {nb}) is {kind[1]} "
                f"{a} (level {na}), and a module uses lower levels only. "
                f"Move what {a} needs down into a module both may use, or "
                "let the caller pass it in")
    if b not in layers.uses[line]:
        return (f"{said}: {b} is below {a}, and the line of {line} does not "
                f"name it. When {a} is meant to depend on it, add {b} to "
                f"that line, {LIST}:{layers.row[line]}")
    return None


def check(root: pathlib.Path, layers: Layers, files: list[str]) -> list[str]:
    """Hold the tree to the list.

    Args:
        root: The repository root.
        layers: The list.
        files: The files of the tree.

    Returns:
        One sentence a problem.
    """
    edges, problems, held = graph(root, layers, files)
    unread = bool(problems)
    problems += [p for p in (judge(e, layers) for e in edges) if p]
    for way in cycles(edges):
        steps = [next(e for e in edges if (e.source, e.target) == pair)
                 for pair in zip(way, way[1:], strict=False)]
        problems.append(
            "cycle " + " -> ".join(way) + " ("
            + ", ".join(f"{e.path}:{e.line}" for e in steps)
            + "): modules that need each other are one module. Take one of "
            "these includes away")
    real = {(module_of(e.source, layers), e.target) for e in edges}
    lines = {module_of(m, layers) for m in held}
    for module, used in layers.uses.items():
        if module not in lines:
            problems.append(f"{LIST}:{layers.row[module]}: {module} holds no "
                            "source: take the line out")
            continue
        # An include whose module is not known may be the one that needs it.
        problems += [f"{LIST}:{layers.row[module]}: {module} includes "
                     f"nothing of {name}: take the name out"
                     for name in used
                     if not unread and (module, name) not in real]
    return problems


def table(layers: Layers, lang: str) -> str:
    """Write the table of the levels.

    Args:
        layers: The list.
        lang: "en" or "de".

    Returns:
        A Markdown table, the top level first.
    """
    head = {"en": "| Level | Holds | Modules |",
            "de": "| Ebene | Inhalt | Module |"}[lang]
    rows = [head, "| --- | --- | --- |"]
    for stack, number, en, de, modules in layers.levels:
        rows.append(f"| {stack} {number} | {en if lang == 'en' else de} | "
                    + " · ".join(f"`{m}`" for m in modules) + " |")
    return "\n".join(rows)


def pages(root: pathlib.Path, layers: Layers, write: bool) -> list[str]:
    """Compare or write the tables of the docs.

    Args:
        root: The repository root.
        layers: The list.
        write: True to write them.

    Returns:
        One sentence a page that differs or has no marks.
    """
    problems = []
    for lang, page in DOCS.items():
        old = (root / page).read_text(encoding="utf-8")
        if old.count(START) != 1 or old.count(END) != 1:
            problems.append(f"{page}: needs {START} and {END} once each")
            continue
        head, rest = old.split(START)
        new = (f"{head}{START}\n{table(layers, lang)}\n{END}"
               + rest.split(END)[1])
        if new == old:
            continue
        if write:
            (root / page).write_text(new, encoding="utf-8", newline="\n")
            print(f"wrote {page}")
        else:
            problems.append(f"{page}: the table of the levels differs from "
                            f"{LIST}: run python3 tools/check_layers.py "
                            "--update")
    return problems


def main(argv: list[str] | None = None) -> int:
    """Check the tree, or write the tables.

    Args:
        argv: The arguments, sys.argv's when None.

    Returns:
        The exit code.
    """
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("--check", action="store_true",
                    help="exit 1 on a broken rule or a stale table")
    ap.add_argument("--update", action="store_true",
                    help="write the tables of docs/Building*.md")
    args = ap.parse_args(argv)
    layers, problems = read_list((REPO / LIST).read_text(encoding="utf-8"))
    if not problems:
        problems = check(REPO, layers, tree_files(REPO))
        problems += pages(REPO, layers, args.update)
    for line in problems:
        print(line)
    if not problems:
        print(f"layers: {len(layers.rank)} lines, no include against them")
    return 1 if problems and (args.check or args.update) else 0


if __name__ == "__main__":
    sys.exit(main())
