#!/usr/bin/env python3
"""Hold what a module names in its CMake files to what it includes.

`check_layers.py` holds the `#include` lines to tools/layers.txt.  This tool
holds the CMake files to the same includes, for every module of the C code
with a `CMakeLists.txt`:

- a module that includes a header of another module names that module, as a
  requirement (`REQUIRES`, `PRIV_REQUIRES`), a library
  (`target_link_libraries()`) or an include folder; one that comes along
  behind a third module is not named, and goes when that module changes;
- a module names no module it includes nothing of;
- a module that a header under `include/` includes is named for the users as
  well: in `REQUIRES` and not in `PRIV_REQUIRES`, `PUBLIC` and not `PRIVATE`.

A source of another module that a CMake file compiles, `${BENCH}/hinge.c`,
names that module too.  The two branches of a module are read apart:
`if(ESP_PLATFORM)` is the panel's, the nodes' and the Dial's, its `else()`
the IOmcu's and the host's.  A C file one branch alone builds counts there,
and so does the header of its name.  Any other condition counts as met.

`EXCEPTIONS` holds what stays against the rule, each with its reason; one
that no longer applies fails.  Folders of components
(`EXTRA_COMPONENT_DIRS`, `add_subdirectory()`), embedded files and the tests
of test/host, which link everything, are not read.

    python3 tools/check_cmake_edges.py --check    exit 1 on a difference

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

import check_layers
import module_sources

REPO = pathlib.Path(__file__).resolve().parent.parent
#: The branches of a module's CMakeLists.txt and what builds them.
ESP, LIB = "ESP-IDF", "plain CMake"

#: (module, branch, other module): why the difference stays.
EXCEPTIONS: dict[tuple[str, str, str], str] = {
    ("firmware/panel", ESP, "firmware/panel/components/settings_nvs"):
        "the panel calls settings_nvs_store(), which that component defines "
        "and settings.h of shared/settings declares: a use without a header",
}

_COMMAND = re.compile(r"([A-Za-z_]\w*)\s*\(")
_WORD = re.compile(r'"((?:[^"\\]|\\.)*)"|([^\s"();]+)')
_VARIABLE = re.compile(r"\$\{(\w+)\}")
#: The words that start a list in the commands read here.
_KEYS = {"SRCS", "INCLUDE_DIRS", "PRIV_INCLUDE_DIRS", "REQUIRES",
         "PRIV_REQUIRES", "LDFRAGMENTS", "EMBED_FILES", "EMBED_TXTFILES",
         "REQUIRED_IDF_TARGETS", "KCONFIG", "WHOLE_ARCHIVE",
         "PUBLIC", "PRIVATE", "INTERFACE", "STATIC", "OBJECT", "BEFORE",
         "SYSTEM", "AFTER"}
_HIDDEN = {"PRIV_REQUIRES", "PRIV_INCLUDE_DIRS", "PRIVATE"}
_PATHS = {"idf_component_register", "target_include_directories",
          "target_sources", "add_library", "add_executable"}


@dataclasses.dataclass
class Command:
    """One command of a CMake file.

    Attributes:
        name: Its name in small letters.
        words: Its arguments, without quotes.
        branch: ESP, LIB, or None outside both.
        folder: The folder of the file, relative to the repository.
    """

    name: str
    words: list[str]
    branch: str | None
    folder: str


@dataclasses.dataclass
class Named:
    """What the CMake files of a module name in one branch.

    Attributes:
        shown: Modules named for the module and its users.
        hidden: Modules named for the module alone.
        built: The C files, relative to the repository.
    """

    shown: set[str] = dataclasses.field(default_factory=set)
    hidden: set[str] = dataclasses.field(default_factory=set)
    built: set[str] = dataclasses.field(default_factory=set)


def commands(text: str, folder: str) -> list[Command]:
    """Read the commands of a CMake file with the branch they stand in.

    Args:
        text: The file's text.
        folder: Its folder.

    Returns:
        The commands but if(), else() and endif(), in order.
    """
    text = module_sources.without_comments(text)
    out: list[Command] = []
    branches: list[str | None] = []
    at = 0
    while m := _COMMAND.search(text, at):
        depth, at = 1, m.end()
        quoted = False
        while depth and at < len(text):
            c = text[at]
            if c == "\\":
                at += 1
            elif c == '"':
                quoted = not quoted
            elif not quoted:
                depth += (c == "(") - (c == ")")
            at += 1
        name = m[1].lower()
        words = [a or b for a, b in _WORD.findall(text[m.end():at - 1])]
        if name == "if":
            plain = [w for w in words if w != "NOT"]
            branches.append((LIB if "NOT" in words else ESP)
                            if plain == ["ESP_PLATFORM"] else None)
        elif name in ("else", "elseif") and branches:
            branches[-1] = {ESP: LIB, LIB: ESP}.get(branches[-1])
        elif name == "endif" and branches:
            branches.pop()
        else:
            branch = next((b for b in reversed(branches) if b), None)
            out.append(Command(name, words, branch, folder))
    return out


def variables(cmds: list[Command]) -> dict[str, list[str]]:
    """Collect the values of the lists the commands set.

    Args:
        cmds: The commands of a module.

    Returns:
        Each name with the words of every set() and list(APPEND) of it, and
        with the folder of its rcbench_header_dirs(), whose subfolders are
        the same module's.
    """
    out: dict[str, list[str]] = collections.defaultdict(list)
    for c in cmds:
        if c.name in ("set", "rcbench_header_dirs") and c.words:
            out[c.words[0]] += c.words[1:]
        elif c.name == "list" and c.words[:1] == ["APPEND"]:
            out[c.words[1]] += c.words[2:]
    return out


def expand(words: list[str], folder: str, values: dict[str, list[str]],
           depth: int = 0) -> list[str]:
    """Put the values of the variables into words.

    Args:
        words: The words.
        folder: What CMAKE_CURRENT_LIST_DIR stands for.
        values: The variables, from variables().
        depth: How many variables lead here.

    Returns:
        The words; one with an unknown variable stays as it is.
    """
    out = []
    for word in words:
        m = _VARIABLE.search(word)
        if m is None or depth > 8:
            out.append(word)
        elif m[1] in ("CMAKE_CURRENT_LIST_DIR", "CMAKE_CURRENT_SOURCE_DIR"):
            out += expand([word.replace(m[0], "/" + folder)], folder, values,
                          depth + 1)
        elif m[1] in values:
            out += expand([word.replace(m[0], v) for v in values[m[1]]],
                          folder, values, depth + 1)
        else:
            out.append(word)
    return out


def grouped(cmd: Command, values: dict[str, list[str]]
            ) -> list[tuple[str, str]]:
    """Give each argument of a command the keyword it stands behind.

    Args:
        cmd: The command.
        values: The variables.

    Returns:
        (keyword or "", word); the first word of a target's command, the
        target, is left out.
    """
    words = expand(cmd.words, cmd.folder, values)
    if cmd.name != "idf_component_register":
        words = words[1:]
    out, key = [], ""
    for word in words:
        if word in _KEYS:
            key = word
        else:
            out.append((key, word))
    return out


def libraries(cmds: dict[str, list[Command]]) -> dict[str, str]:
    """Map the names CMake files use to the modules.

    Args:
        cmds: The commands of each module.

    Returns:
        Each library of an add_library() mapped to its module.
    """
    return {c.words[0]: module for module, found in cmds.items()
            for c in found if c.name == "add_library" and c.words}


def components(modules: list[str], cmds: dict[str, list[Command]]
               ) -> dict[str, str]:
    """Map the names of the ESP-IDF components to the modules.

    Args:
        modules: The modules.
        cmds: The commands of each module.

    Returns:
        The folder's name of each module that registers a component there.
    """
    return {m.rsplit("/", 1)[-1]: m for m in modules
            if any(c.name == "idf_component_register" and c.folder == m
                   for c in cmds[m])}


def read(module: str, cmds: list[Command], libs: dict[str, str],
         comps: dict[str, str], layers: check_layers.Layers
         ) -> dict[str, Named]:
    """Read what the CMake files of a module name.

    Args:
        module: The module.
        cmds: Its commands.
        libs: The libraries, from libraries().
        comps: The components, from components().
        layers: tools/layers.txt.

    Returns:
        ESP and LIB mapped to what that branch names; a branch the module
        does not have is left out.
    """
    values = variables(cmds)
    esp = any(c.name == "idf_component_register" for c in cmds)
    lib = any(c.name in ("add_library", "add_executable") for c in cmds)
    out = {b: Named() for b, has in ((ESP, esp), (LIB, lib)) if has}
    for c in cmds:
        if c.name not in _PATHS and c.name != "target_link_libraries":
            continue
        branches = [c.branch] if c.branch in out else (
            list(out) if c.branch is None else [])
        for key, word in grouped(c, values):
            other = None
            if c.name == "target_link_libraries":
                other = libs.get(word)
            elif key in ("REQUIRES", "PRIV_REQUIRES"):
                other = comps.get(word)
            elif not key.startswith("EMBED") and key != "LDFRAGMENTS":
                path = posixpath.normpath(
                    word[1:] if word.startswith("/")
                    else posixpath.join(c.folder, word))
                if "$" in word:
                    continue
                other = check_layers.named(path, layers)
                if word.endswith(".c"):
                    for b in branches:
                        out[b].built.add(path)
            if other is None or other == module:
                continue
            for b in branches:
                (out[b].hidden if key in _HIDDEN else out[b].shown).add(other)
    return out


def used(edges: list[check_layers.Edge], branch: str,
         named: dict[str, Named]) -> dict[str, check_layers.Edge]:
    """Find the modules one branch of a module includes.

    Args:
        edges: The module's includes.
        branch: ESP or LIB.
        named: What the CMake files name, from read().

    Returns:
        Each module with one include of it, one of a header under include/
        first.
    """
    elsewhere = {p for b, n in named.items() if b != branch
                 for p in n.built} - named[branch].built
    stems = {p.rsplit("/", 1)[-1][:-2] for p in elsewhere}
    out: dict[str, check_layers.Edge] = {}
    for e in sorted(edges, key=lambda e: ("/include/" not in e.path, e.path)):
        name = e.path.rsplit("/", 1)[-1]
        if e.path in elsewhere or (name.endswith(".h")
                                   and name[:-2] in stems):
            continue
        out.setdefault(e.target, e)
    return out


def check(root: pathlib.Path, files: list[str],
          layers: check_layers.Layers,
          exceptions: dict[tuple[str, str, str], str]) -> list[str]:
    """Hold the CMake files of the tree to its includes.

    Args:
        root: The repository root.
        files: The files of the tree.
        layers: tools/layers.txt.
        exceptions: The differences that stay, EXCEPTIONS' form.

    Returns:
        One sentence a problem.
    """
    edges, _, held = check_layers.graph(root, layers, files)
    cmds: dict[str, list[Command]] = collections.defaultdict(list)
    for path in files:
        name = path.rsplit("/", 1)[-1]
        module = check_layers.named(path, layers)
        if ((name == "CMakeLists.txt" or name.endswith(".cmake"))
                and module is not None):
            cmds[module] += commands(
                (root / path).read_text(encoding="utf-8"),
                posixpath.dirname(path))
    libs = libraries(cmds)
    comps = components(sorted(cmds), cmds)
    out, met = [], set()
    for module in sorted(cmds):
        if module not in held:
            continue
        named = read(module, cmds[module], libs, comps, layers)
        mine = [e for e in edges if e.source == module]
        for branch, n in named.items():
            uses = used(mine, branch, named)
            found = []
            for other, e in uses.items():
                if other not in n.shown | n.hidden:
                    found.append((other, (
                        f"{module} ({branch}): {e.path}:{e.line} includes "
                        f"{e.name}, and the CMake file does not name "
                        f"{other}: add it to the requirements")))
                elif "/include/" in e.path and other not in n.shown:
                    found.append((other, (
                        f"{module} ({branch}): {e.path}:{e.line} includes "
                        f"{e.name} for every user of the header, and the "
                        f"CMake file names {other} for {module} alone: move "
                        "it to REQUIRES or PUBLIC")))
            found += [(other, (
                f"{module} ({branch}): the CMake file names {other}, and "
                "nothing built there includes a header of it: take it out"))
                for other in sorted((n.shown | n.hidden) - set(uses))]
            for other, said in found:
                if (module, branch, other) in exceptions:
                    met.add((module, branch, other))
                else:
                    out.append(said)
    out += [f"tools/check_cmake_edges.py: the exception {key} no longer "
            "applies: take it out" for key in exceptions if key not in met]
    return out


def main(argv: list[str] | None = None) -> int:
    """Print the problems; with --check, fail on one.

    Args:
        argv: The arguments, sys.argv's when None.

    Returns:
        The exit code.
    """
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("--check", action="store_true",
                    help="exit 1 when a CMake file and the includes differ")
    args = ap.parse_args(argv)
    layers, problems = check_layers.read_list(
        (REPO / check_layers.LIST).read_text(encoding="utf-8"))
    problems += check(REPO, check_layers.tree_files(REPO), layers, EXCEPTIONS)
    for line in problems:
        print(line)
    if not problems:
        print("cmake edges: every CMake file names what its module includes, "
              f"{len(EXCEPTIONS)} exception(s)")
    return 1 if args.check and problems else 0


if __name__ == "__main__":
    sys.exit(main())
