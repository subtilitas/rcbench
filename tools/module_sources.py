#!/usr/bin/env python3
"""The C files of a module, read from its CMake files.

The `CMakeLists.txt` of a module under `shared/` or `protocols/`, with the
`*.cmake` files beside it, is the one list of the module's C files.  The
panel, the IOmcu, the nodes and the host suite build from it, and every
tool that needs the files of a module asks this one: `ui_sources.py`
(render_ui.py and frame_cost.py), `coverage.py`, `check_holds.py`,
`stack_check.py`, `render_dial.py`, `render_node.py` and `render_rnode.py`.
A new C file is one entry there, in a subfolder with the subfolder's name:
`plane/plane_art.c`.

header_dirs() lists the include folders below a folder, as the CMake
function of that job does (`shared/header_dirs.cmake`).

    python3 tools/module_sources.py --check    exit 1 on a difference

`--check` fails on

- a C file in a module's folder, at any depth, that no CMake file of the
  module names: no build compiles it;
- a name in a CMake file with no file behind it;
- a file named twice in one `set()` or in one `list()`;
- two C files of one name: the coverage counters are found by that name;
- a C file or a header in a folder of MOVED, whose files lie in subfolders;
- a C file of `shared/` that no firmware reaches: no name it defines stands in
  a source under `firmware/`, or in a module's file such a source reaches.
  What the tests alone link lies in `test/host`.  The modules of `protocols/`
  are left out: each is a library that leaves the repository whole.

SPDX-License-Identifier: MIT
"""

from __future__ import annotations

import argparse
import pathlib
import re
import sys

REPO = pathlib.Path(__file__).resolve().parent.parent
#: The folders whose subfolders are modules.
ROOTS = ("shared", "protocols")
#: The folder of a protocol module that holds its pin driver, which the
#: IOmcu's build alone compiles.
PIN_DRIVER = "rp2350"
#: The folders whose files lie in subfolders, each with the C files and
#: headers that stay in it: `"shared/ui": ()`.  A move adds its folder here
#: (tools/move_files.py --left), so a branch from before it is told where its
#: new file goes.
MOVED: dict[str, tuple[str, ...]] = {
    "shared/ui": (),
    "shared/ui/include": (),
    "firmware/node/main": (),
}

# A C file of the module: no path out of the folder, no CMake variable.
_OWN = re.compile(r"(?:[\w-]+/)*[\w-][\w.-]*\.c")
_HERE = re.compile(r"\$\{CMAKE_CURRENT_(?:LIST|SOURCE)_DIR\}/")
# What a C file defines at the start of a line, no static name.
_DEFINED = re.compile(
    r"^(?!static\b|typedef\b|extern\b)[A-Za-z_][\w \t*]*?\b(\w+)\s*"
    r"(?=[(\[=;])",
    re.M)
_C_COMMENT = re.compile(r'/\*.*?\*/|//[^\n]*|"(?:\\.|[^"\\\n])*"', re.S)
_INCLUDE = re.compile(r'^[ \t]*#[ \t]*include[ \t]*[<"]([^">\n]+)[">]', re.M)
_WORD = re.compile(r"[A-Za-z_]\w*")
_LISTS = re.compile(r"\b(?:set|list)\s*\(([^()]*)\)")


def without_comments(text: str) -> str:
    """Take the comments out of a CMake file.

    Args:
        text: The file's text.

    Returns:
        The text with every line cut at its first `#`.
    """
    return "\n".join(line.split("#", 1)[0] for line in text.splitlines())


def names(text: str) -> list[str]:
    """Find the C files of the own folder a CMake text names.

    Args:
        text: The text, comments included.

    Returns:
        The names, less a CMAKE_CURRENT_LIST_DIR before them, in the text's
        order, repeats included.  A path with `..` or another variable is
        another folder's file and left out.
    """
    plain = _HERE.sub("", without_comments(text))
    words = re.split(r'[\s"();]+', plain)
    return [word for word in words if _OWN.fullmatch(word)]


def cmake_files(folder: pathlib.Path) -> list[pathlib.Path]:
    """List the CMake files of a module.

    Args:
        folder: The module's folder.

    Returns:
        Its CMakeLists.txt files and *.cmake files, the top one first.
    """
    found = [*folder.rglob("CMakeLists.txt"), *folder.rglob("*.cmake")]
    return sorted(found, key=lambda p: (len(p.parts), p.suffix, p.name,
                                        p.as_posix()))


def modules(root: pathlib.Path = REPO) -> list[str]:
    """List the modules: the folders of ROOTS with a CMakeLists.txt.

    Args:
        root: The repository root.

    Returns:
        The folders relative to the root, `shared/ui` style.
    """
    return [f"{top}/{p.name}" for top in ROOTS if (root / top).is_dir()
            for p in sorted((root / top).iterdir())
            if (p / "CMakeLists.txt").is_file()]


def sources(module: str, root: pathlib.Path = REPO) -> list[str]:
    """List the C files a module's CMake files name.

    Args:
        module: The module's folder, `shared/ui` style.
        root: The repository root.

    Returns:
        Repo paths in the order of the CMake files, each once.

    Raises:
        SystemExit: The module has no CMake file, or names no C file that
            exists while its folder holds one.
    """
    folder = root / module
    if not (folder / "CMakeLists.txt").is_file():
        sys.exit(f"{module} is no module: it has no CMakeLists.txt")
    out = []
    for cmake in cmake_files(folder):
        here = cmake.parent.relative_to(root).as_posix()
        out += [f"{here}/{name}"
                for name in names(cmake.read_text(encoding="utf-8"))]
    found = [path for path in dict.fromkeys(out) if (root / path).is_file()]
    if not found and on_disk(module, root):
        sys.exit(f"{module}/CMakeLists.txt names none of the C files in "
                 f"{module}/")
    return found


def on_disk(module: str, root: pathlib.Path = REPO) -> list[str]:
    """List the C files in a module's folder, at any depth.

    Args:
        module: The module's folder.
        root: The repository root.

    Returns:
        Repo paths, sorted.
    """
    return sorted(p.relative_to(root).as_posix()
                  for p in (root / module).rglob("*.c"))


def header_dirs(folder: str, root: pathlib.Path = REPO) -> list[str]:
    """List the include folders of a folder's headers, at any depth.

    What rcbench_header_dirs() of shared/header_dirs.cmake gives a build.

    Args:
        folder: A folder of the tree, a module's `include` as well.
        root: The repository root.

    Returns:
        The folder, then each folder below it with a *.h or *.def file, in
        the order of the paths; its own `include` is left out.
    """
    top = root / folder
    found = sorted(p.relative_to(root).as_posix() for p in top.rglob("*")
                   if p.suffix in (".h", ".def"))
    dirs = [folder, *(path.rsplit("/", 1)[0] for path in found
                      if not path.startswith(f"{folder}/include/"))]
    return list(dict.fromkeys(dirs))


def private_dirs(module: str, root: pathlib.Path = REPO) -> list[str]:
    """List the include folders of a module's private headers.

    Args:
        module: The module's folder.
        root: The repository root.

    Returns:
        header_dirs() of a module that has headers in subfolders.  None of
        a flat module: its files lie beside its headers, and two modules
        can have a private header of one name.
    """
    dirs = header_dirs(module, root)
    return dirs if len(dirs) > 1 else []


def old_places(root: pathlib.Path = REPO,
               moved: dict[str, tuple[str, ...]] | None = None) -> list[str]:
    """Name the files in a folder whose files lie in subfolders.

    Args:
        root: The repository root.
        moved: The folders with what stays in each; MOVED when None.

    Returns:
        One sentence a file, and one a name of the list with no file.
    """
    out = []
    for folder, stay in (MOVED if moved is None else moved).items():
        here = {p.name for p in (root / folder).glob("*.[ch]")}
        below = sorted(p.name for p in (root / folder).glob("*/")
                       if p.name != "include")
        out += [f"{folder}/{name} lies in {folder} itself, whose files lie "
                f"in its subfolders: git mv it to one of {', '.join(below)}"
                + (" and its entry in the CMake file with it"
                   if name.endswith(".c") else "")
                for name in sorted(here - set(stay))]
        out += [f"tools/module_sources.py: MOVED names {folder}/{name}, and "
                "there is no such file" for name in sorted(set(stay) - here)]
    return out


def host_sources(root: pathlib.Path = REPO) -> list[str]:
    """List the C files of every module the host suite can compile.

    Args:
        root: The repository root.

    Returns:
        The files the modules' CMake files name, less the pin drivers.
    """
    return [path for module in modules(root)
            for path in sources(module, root)
            if PIN_DRIVER not in path.split("/")[2:]]


def unread(module: str, seen: list[pathlib.Path],
           root: pathlib.Path = REPO) -> list[str]:
    """Name the files of a module a check did not read.

    Args:
        module: The module's folder.
        seen: The files the check read.
        root: The repository root.

    Returns:
        One sentence a file the module's CMake files name and seen lacks.
    """
    got = {p.resolve() for p in seen}
    return [f"{path} is built and was not read by this check"
            for path in sources(module, root)
            if (root / path).resolve() not in got]


def problems(root: pathlib.Path = REPO) -> list[str]:
    """Compare the CMake files with the folders.

    Args:
        root: The repository root.

    Returns:
        One sentence a problem.
    """
    out: list[str] = []
    owner: dict[str, str] = {}
    for module in modules(root):
        folder = root / module
        for cmake in cmake_files(folder):
            rel = cmake.relative_to(root).as_posix()
            text = without_comments(cmake.read_text(encoding="utf-8"))
            for name in dict.fromkeys(names(text)):
                if not (cmake.parent / name).is_file():
                    out.append(f"{rel} names {name}, and there is no such "
                               "file: correct the name or take it out")
            for body in _LISTS.findall(text):
                listed = names(body)
                out += [f"{rel} names {name} twice in one list: take one out"
                        for name in dict.fromkeys(listed)
                        if listed.count(name) > 1]
        listed = set(sources(module, root))
        for path in on_disk(module, root):
            if path not in listed:
                name = path[len(module) + 1:]
                out.append(f"{path} is in no CMake file of {module}, so no "
                           f"build compiles it: add {name} to "
                           f"{module}/CMakeLists.txt")
            base = path.rsplit("/", 1)[1]
            if base in owner:
                out.append(f"{path} and {owner[base]} have one name, and the "
                           "coverage counters are found by it: rename one")
            owner.setdefault(base, path)
    return out + old_places(root)


def unreached(root: pathlib.Path = REPO) -> list[str]:
    """Name the C files of `shared/` that no firmware reaches.

    A file is reached when a source under `firmware/`, or a reached file,
    holds a name it defines.  A header counts with what it holds of code: the
    lines that begin with a space or a `#`, so a declaration reaches nothing.

    Args:
        root: The repository root.

    Returns:
        One sentence a file.
    """
    def text(path: pathlib.Path) -> str:
        return _C_COMMENT.sub(
            lambda m: m[0] if m[0][0] == '"' else " ",
            path.read_text(encoding="utf-8", errors="replace"))

    kinds = (".c", ".h", ".def", ".S")
    headers: dict[str, list[pathlib.Path]] = {}
    for top in ROOTS:
        for path in (root / top).rglob("*"):
            if path.suffix in kinds[1:3]:
                headers.setdefault(path.name, []).append(path)
    files = [root / path for module in modules(root)
             for path in sources(module, root)]
    owner: dict[str, list[pathlib.Path]] = {}
    for path in files:
        for name in _DEFINED.findall(text(path)):
            owner.setdefault(name, []).append(path)
    todo = [p for p in (root / "firmware").rglob("*") if p.suffix in kinds]
    seen = set(todo)
    while todo:
        path = todo.pop()
        code = text(path)
        found = [h for name in _INCLUDE.findall(code)
                 for h in headers.get(name.rsplit("/", 1)[-1], [])]
        if path.suffix == ".h":
            code = "\n".join(line for line in code.splitlines()
                             if line[:1] in (" ", "#"))
        found += [p for word in set(_WORD.findall(code))
                  for p in owner.get(word, [])]
        todo += set(found) - seen
        seen.update(found)
    return [f"{path.relative_to(root).as_posix()} is reached by no source "
            "under firmware/: what the tests alone link lies in test/host"
            for path in files
            if path not in seen and path.is_relative_to(root / "shared")]


def main(argv: list[str] | None = None) -> int:
    """Print the problems; with --check, fail on one.

    Args:
        argv: The arguments, sys.argv's when None.

    Returns:
        The exit code.
    """
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("--check", action="store_true",
                    help="exit 1 when a C file and the lists differ")
    args = ap.parse_args(argv)
    found = problems() + unreached()
    for line in found:
        print(line)
    if not found:
        print(f"module sources: {len(host_sources())} host C files in "
              f"{len(modules())} modules, each in its CMake file")
    return 1 if args.check and found else 0


if __name__ == "__main__":
    sys.exit(main())
