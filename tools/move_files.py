#!/usr/bin/env python3
"""Move files to other folders and rewrite every place that names them.

The table has one move a line: the old path, a TAB, the new path; `#` starts
a comment line.  Only the folder changes, so no `#include "x.h"` changes and
the objects of a build keep their names.

    move_files.py TABLE                  what would move, what would change
    move_files.py TABLE --apply          git mv and rewrite, no commit
    move_files.py TABLE --check BASE     prove that the working tree is BASE
                                         moved, and nothing else
    move_files.py TABLE --left           after --apply: what is by hand
    move_files.py TABLE --hashes TREE FILE   the hashes of a build's objects
    move_files.py TABLE --objects A B    compare two builds: trees, or files
                                         of --hashes; A before, B after

Rewritten in every text file git tracks, but for the change logs, the
records of hardware/research/ and third_party/:

- a path from the repository root, also after `../`, in a URL of main or
  after `third_party/rcbench/`, and the short forms `shared/ui/x.h` and
  `include/x.h` of a public header and `main/x.c` of the one file whose
  path ends so;
- in a CMake file a path relative to it, or after a variable that a set()
  of the same file gives a folder;
- in Python and TypeScript the parts of a path, `ROOT / "shared" / "ui" /
  "x.c"`, `UI / "x.c"` and `join('shared', 'ui', 'x.c')`;
- a pattern, `shared/ui/log_*.c`, whose files all go to one folder;
- a relative `#include` with a folder and a relative Markdown link.

--check rewrites BASE in memory and compares every file.  One that differs
is a change by hand and stands in --hand FILE, one `path | reason` a line;
the code tokens of a C file are held to BASE's there too.

CONTRIBUTING.md, "Moving files", has the steps of a move.

SPDX-License-Identifier: MIT
"""

from __future__ import annotations

import argparse
import concurrent.futures
import difflib
import fnmatch
import hashlib
import os
import pathlib
import posixpath
import re
import subprocess
import sys
import tempfile
from typing import NoReturn

import check_api_modules
import module_sources

#: Files whose text is history, where an old path is right, and this tool
#: with its test, whose paths are examples.
KEPT = re.compile(r"CHANGELOG[^/]*\.md|tools/changelog_changed\.txt"
                  r"|hardware/research/.*|tools/move_files\.py"
                  r"|test/tools/test_move_files\.py")
#: Folders with files of other projects.
FOREIGN = ("third_party/",)
C = (".c", ".h", ".cpp", ".def")
#: The CMake variables of a file's own folder.
HERE = ("CMAKE_CURRENT_LIST_DIR", "CMAKE_CURRENT_SOURCE_DIR")
#: The longest line of a Python file (ruff.toml).
PYTHON_WIDTH = 79

_PATH = re.compile(r"(?<![\w$}-])(?:[\w-]+/)+[\w.-]*\w")
_PATTERN = re.compile(r"(?<![\w./-])((?:shared|protocols|firmware|test|tools)"
                      r"(?:/[\w-]+)*)/"
                      r"([\w.-]*(?:[*?]|\{[\w, .-]*\})[\w.*?-]*)")
_CMAKE = re.compile(r"(?:\$\{(\w+)\}/)?((?:[\w.-]+/)*[\w-][\w.-]*"
                    r"\.(?:cpp|c|h|S|def|lf|pio))(?![\w/])")
_SET = re.compile(r"^[ \t]*set\((\w+)\s+\"?(?:\$\{(\w+)\}/)?([\w./-]+)\"?"
                  r"\s*\)", re.M)
#: What stands before a path in a URL of a release or a commit.
_PINNED = re.compile(r"/(?:blob|raw|tree)/(?!main/)[^/\s]+/$")
_PARTS = re.compile(r"""(?:\b([A-Za-z_][\w.]*)\s*/\s*)?"""
                    r"""((?:f?"[\w./-]+"\s*/\s*)*)"([\w./-]+\.\w+)\"""")
_JOIN = re.compile(r"""((?:'[\w.-]+',\s*)+)'([\w.-]+\.\w+)'""")
_INCLUDE = re.compile(r'(#\s*include\s+")([^"]*/[^"]*)(")')
_LINK = re.compile(r"(\]\()([^)#\s:]+)((?:#[^)\s]*)?\))")
_CONST = re.compile(r"^([A-Z_]\w*)\s*=\s*([\w.]+)((?:\s*/\s*\"[\w./-]+\")+)"
                    r"\s*$", re.M)


def git(*args: str) -> str:
    """Run git and return its output."""
    return subprocess.run(["git", *args], check=True, capture_output=True,
                          text=True).stdout


def die(text: str) -> NoReturn:
    """End with a message and exit code 2."""
    print(f"move_files: {text}", file=sys.stderr)
    raise SystemExit(2)


def table(path: str) -> dict[str, str]:
    """Read the table.

    Args:
        path: The table's file.

    Returns:
        The new path by old path.
    """
    moves: dict[str, str] = {}
    seen: set[str] = set()
    to: set[str] = set()
    for n, line in enumerate(open(path, encoding="utf-8"), 1):
        line = line.rstrip("\n")
        if not line.strip() or line.startswith("#"):
            continue
        cells = line.split("\t")
        if len(cells) != 2:
            die(f"{path}:{n}: not `old TAB new`")
        old, new = cells
        if posixpath.basename(old) != posixpath.basename(new):
            die(f"{path}:{n}: the name changes, only the folder may")
        if old.endswith((".cmake", "CMakeLists.txt")):
            die(f"{path}:{n}: a CMake file: what it names is by hand")
        if old in seen or new in to:
            die(f"{path}:{n}: named twice")
        seen.add(old)
        to.add(new)
        if old != new:
            moves[old] = new
    return moves


class Rewriter:
    """The rewriting of one move table.

    Attributes:
        moves: The new path by old path.
        old: Every path of the tree before the move.
    """

    def __init__(self, moves: dict[str, str], old: set[str]) -> None:
        """Take the table and the paths before the move."""
        self.moves = moves
        self.old = old
        self.module = ""
        self.hits: dict[str, int] = {}
        self.by_folder: dict[str, list[str]] = {}
        self.ends: dict[str, list[str]] = {}
        for path in old:
            self.by_folder.setdefault(posixpath.dirname(path),
                                      []).append(path)
            parts = path.split("/")
            for i in range(1, len(parts) - 1):
                self.ends.setdefault("/".join(parts[i:]), []).append(path)
        for src in moves:
            if src not in old:
                die(f"{src} is not in the tree")
            if moves[src] in old and moves[src] not in moves:
                die(f"{moves[src]} exists")

    def _count(self, kind: str) -> None:
        self.hits[kind] = self.hits.get(kind, 0) + 1

    def _path(self, m: re.Match) -> str:
        """Rewrite a path that ends in one of the table, root-relative."""
        parts = m.group(0).split("/")
        before = m.string[max(0, m.start() - 80):m.start()]
        for i in range(len(parts) - 1):
            new = self.moves.get("/".join(parts[i:]))
            if not new:
                # A comment names `shared/ui/x.h` and means include/x.h, or
                # `include/x.h` and means that of its own module.
                folder, name = "/".join(parts[i:-1]), parts[-1]
                short = f"{folder}/include/{name}"
                if folder == "include" and i == 0:
                    short = f"{self.module}/include/{name}"
                    new = self.moves.get(short)
                    new = new and new[len(self.module) + 1:]
                elif "/".join(parts[i:]) not in self.old:
                    new = self.moves.get(short)
            # What stands before the path is `..`, a URL or a submodule.
            if new:
                if _PINNED.search(before + "".join(
                        part + "/" for part in parts[:i])):
                    return m.group(0)
                self._count("path")
                return "/".join([*parts[:i], new])
        whole = self.ends.get(m.group(0), [])
        if len(whole) == 1 and whole[0] in self.moves \
                and not before.endswith("/"):
            above = whole[0][:-len(m.group(0))]
            new = self.moves[whole[0]]
            if new.startswith(above):
                self._count("path")
                return new[len(above):]
        return m.group(0)

    def _pattern(self, m: re.Match) -> str:
        """Rewrite a star or brace pattern whose files went to one folder."""
        folder, name = m.group(1), m.group(2)
        alts = [name]
        brace = re.search(r"\{([^{}]*)\}", name)
        if brace:
            alts = [name[:brace.start()] + b.strip() + name[brace.end():]
                    for b in brace.group(1).split(",")]
        meant = [p for p in self.by_folder.get(folder, ())
                 if any(fnmatch.fnmatchcase(posixpath.basename(p), a)
                        for a in alts)]
        to = {posixpath.dirname(self.moves.get(p, p)) for p in meant}
        if len(to) != 1 or to == {folder}:
            return m.group(0)
        self._count("pattern")
        return f"{to.pop()}/{name}"

    def _folders(self, here: str, text: str) -> dict[str, str]:
        """Read the folders the variables of a CMake file stand for.

        Args:
            here: The file's folder.
            text: Its text.

        Returns:
            The folder by variable, from the repository root.
        """
        out = dict.fromkeys(HERE, here)
        twice = set()
        for name, var, rel in _SET.findall(text):
            if var not in out and (var or not rel.startswith("..")):
                continue
            path = posixpath.normpath(posixpath.join(out.get(var, here), rel))
            if out.setdefault(name, path) != path:
                twice.add(name)
        return {name: path for name, path in out.items()
                if name not in twice}

    def _cmake(self, path: str, text: str) -> str:
        """Rewrite the paths of a CMake file that are relative to it.

        A `*.cmake` file is included, so its paths can also be relative to
        a folder above it.

        Returns:
            The rewritten text.
        """
        here = posixpath.dirname(path)
        folders = self._folders(here, text)
        bases = [here]
        while path.endswith(".cmake") and bases[-1]:
            bases.append(posixpath.dirname(bases[-1]))

        def one(m: re.Match) -> str:
            var, rel = m.groups()
            if var and var not in folders:
                return m.group(0)
            for base in [folders[var]] if var else bases:
                old = posixpath.normpath(posixpath.join(base, rel))
                if old not in self.moves:
                    continue
                self._count("cmake")
                # A variable for the file's own folder moves with the file.
                at = base
                if base == here and var in (None, *HERE):
                    at = posixpath.dirname(self.moves.get(path, path))
                new = posixpath.relpath(self.moves[old], at or ".")
                return "${%s}/%s" % (var, new) if var else new
            return m.group(0)
        return _CMAKE.sub(one, text)

    def _python(self, text: str) -> str:
        """Rewrite the paths a Python or TypeScript file joins of parts."""
        consts: dict[str, str] = {}
        for name, root, tail in _CONST.findall(text):
            parts = re.findall(r'"([^"]+)"', tail)
            base = consts.get(root, "")
            consts[name] = "/".join([base, *parts]).strip("/")

        def one(m: re.Match) -> str:
            head, mid, last = m.groups()
            parts = re.findall(r'"([^"]+)"', mid or "")
            given = consts.get(head or "", "")
            whole = "/".join([p for p in (given, *parts, last) if p])
            new = self.moves.get(whole)
            if not new or (not parts and not given):
                return m.group(0)
            if given and not new.startswith(given + "/"):
                return m.group(0)
            rest = new[len(given) + 1:] if given else new
            self._count("python")
            # Folder constants and one-part strings keep their style.
            joined = " / ".join(f'"{p}"' for p in rest.split("/"))
            return (f"{head} / " if head else "") + joined

        def joined(m: re.Match) -> str:
            parts = re.findall(r"'([^']+)'", m.group(0))
            new = self.moves.get("/".join(parts))
            if not new:
                return m.group(0)
            self._count("join")
            return ", ".join(f"'{p}'" for p in new.split("/"))
        return _JOIN.sub(joined, _PARTS.sub(one, text))

    def _relative(self, rx: re.Pattern, path: str, text: str) -> str:
        """Rewrite links or includes relative to their file.

        Args:
            rx: _LINK or _INCLUDE.
            path: The file's path before the move.
            text: Its text.

        Returns:
            The rewritten text.
        """
        here = posixpath.dirname(path)
        there = posixpath.dirname(self.moves.get(path, path))

        def one(m: re.Match) -> str:
            """Rewrite one of them."""
            target = posixpath.normpath(posixpath.join(here, m.group(2)))
            new = self.moves.get(target, target)
            if new == target and here == there:
                return m.group(0)
            if target not in self.old:
                return m.group(0)
            self._count("relative")
            return m.group(1) + posixpath.relpath(new, there) + m.group(3)
        return rx.sub(one, text)

    def text(self, path: str, text: str) -> str:
        """Return the text of a file after the move.

        Args:
            path: The file's path before the move.
            text: Its text before the move.
        """
        if KEPT.fullmatch(path) or path.startswith(FOREIGN):
            return text
        # Relative ones first: they are read against the old place.
        if path.endswith(".md"):
            text = self._relative(_LINK, path, text)
        if path.endswith(C):
            text = self._relative(_INCLUDE, path, text)
        self.module = "/".join(path.split("/")[:2])
        text = _PATH.sub(self._path, text)
        text = _PATTERN.sub(self._pattern, text)
        if path.endswith((".cmake", "CMakeLists.txt")):
            text = self._cmake(path, text)
        if path.endswith((".py", ".ts", ".mjs", ".js")):
            text = self._python(text)
        return text


def as_text(data: bytes) -> str | None:
    """Decode a file, None for a binary one."""
    if b"\0" in data:
        return None
    try:
        return data.decode("utf-8")
    except UnicodeDecodeError:
        return None


def tracked() -> list[str]:
    """List the regular files git tracks: no submodule, no symbolic link."""
    return [line.split("\t", 1)[1]
            for line in git("ls-files", "-s").splitlines()
            if line[:3] == "100"]


def changed_lines(old: str, new: str) -> int:
    """Count the lines a rewrite changed, also when it joined or split some.

    Args:
        old: The text before.
        new: The text after.

    Returns:
        The number of lines changed.
    """
    a, b = old.splitlines(), new.splitlines()
    if len(a) == len(b):
        return sum(x != y for x, y in zip(a, b, strict=True))
    return sum(max(i2 - i1, j2 - j1) for tag, i1, i2, j1, j2
               in difflib.SequenceMatcher(None, a, b).get_opcodes()
               if tag != "equal")


def apply(moves: dict[str, str], dry: bool) -> int:
    """Move and rewrite; with dry, print only.

    Args:
        moves: The table.
        dry: Change nothing.

    Returns:
        The exit status, 0.
    """
    if not dry and git("status", "--porcelain", "-uno"):
        die("the working tree has changes: commit them first, --check "
            "compares with a commit")
    files = tracked()
    rw = Rewriter(moves, set(files))
    changed = {}
    for path in files:
        old = as_text(pathlib.Path(path).read_bytes())
        if old is None:
            continue
        new = rw.text(path, old)
        if new != old:
            changed[path] = (changed_lines(old, new), new)
    for path, (lines, _) in sorted(changed.items()):
        print(f"{lines:5}  {path}")
    print(f"{len(moves)} files move; {len(changed)} files change in "
          f"{sum(n for n, _ in changed.values())} lines: "
          + ", ".join(f"{k} {n}" for k, n in sorted(rw.hits.items())))
    if dry:
        return 0
    for path, (_, new) in changed.items():
        pathlib.Path(path).write_text(new, encoding="utf-8", newline="")
    for old, new in moves.items():
        os.makedirs(posixpath.dirname(new), exist_ok=True)
        git("mv", old, new)
    git("add", "-u")
    print("moved.  Commit this alone, then what --left lists.")
    return 0


def code(text: str) -> str:
    """Return C code without comments and white space.

    An include keeps the base name of its header only.  A string or character
    literal stays word for word, its white space too.
    """
    text = _INCLUDE.sub(lambda m: m.group(1) + posixpath.basename(m.group(2))
                        + '"', text)
    literals: list[str] = []

    def hold(m: re.Match) -> str:
        if m.group(1) is None:
            return " "
        literals.append(m.group(1))
        return f"\0{len(literals) - 1}\0"
    out = re.sub(r"""("(?:\\.|[^"\\\n])*"|'(?:\\.|[^'\\\n])*')"""
                 r"""|/\*.*?\*/|//[^\n]*""", hold, text, flags=re.S)
    return re.sub("\0(\\d+)\0", lambda m: literals[int(m.group(1))],
                  " ".join(out.split()))


def check(moves: dict[str, str], base: str, hand_file: str | None) -> int:
    """Hold the working tree to BASE moved by the table.

    Args:
        moves: The table.
        base: The commit before the move.
        hand_file: The list of files changed by hand, or None.

    Returns:
        The exit status: 1 when the tree differs from BASE moved by the table,
        else 0.
    """
    hand = {}
    if hand_file:
        for line in open(hand_file, encoding="utf-8"):
            if "|" in line and not line.startswith("#"):
                path, why = line.split("|", 1)
                hand[path.strip()] = why.strip()
    names = {}
    for line in git("ls-tree", "-r", base).splitlines():
        meta, path = line.split("\t", 1)
        if meta[:3] == "100":
            names[path] = meta.split()[2]
    rw = Rewriter(moves, set(names))
    now = set(tracked())
    want = {moves.get(p, p) for p in names}
    bad = [f"{p} is new and not of the table" for p in sorted(now - want)
           if p not in hand]
    bad += [f"{p} is gone" for p in sorted(want - now) if p not in hand]
    used = {p for p in hand if p in now - want or p in want - now}
    with subprocess.Popen(["git", "cat-file", "--batch"], text=False,
                          stdin=subprocess.PIPE,
                          stdout=subprocess.PIPE) as cat:
        for old, sha in names.items():
            new = moves.get(old, old)
            if new not in now:
                continue
            cat.stdin.write(f"{sha}\n".encode())
            cat.stdin.flush()
            size = int(cat.stdout.readline().split()[2])
            was = cat.stdout.read(size)
            cat.stdout.read(1)
            got = pathlib.Path(new).read_bytes()
            text = as_text(was)
            if text is None:
                if got != was:
                    bad.append(f"{new}: a binary file changed")
                continue
            expect = rw.text(old, text)
            if got == expect.encode():
                continue
            if new not in hand:
                bad.append(f"{new} is not what the table makes of {old}")
            used.add(new)
            if new.endswith((".c", ".h", ".cpp")) and \
                    code(text) != code(got.decode()):
                bad.append(f"{new}: a code token changed")
        cat.stdin.close()
    bad += [f"{p} is on the list by hand and is what the table makes"
            for p in hand if p not in used]
    for line in bad:
        print(line)
    if not bad:
        print(f"{len(moves)} files moved, {len(names)} files are what the "
              f"table makes of {base}, {len(used)} changed by hand: "
              + ", ".join(sorted(used)))
    return 1 if bad else 0


def hashes(moves: dict[str, str], tree: str) -> dict[str, str]:
    """Hash the objects of a build tree without debug information.

    Args:
        moves: The table; a moved source's object is matched by its name.
        tree: The build tree, or a file --hashes wrote.

    Returns:
        The SHA-256 of each object, by its key.
    """
    if os.path.isfile(tree):
        return dict(line.rstrip("\n").split("\t")
                    for line in pathlib.Path(tree).read_text(
                        encoding="utf-8").splitlines())
    strips = [t for t in (os.environ.get("OBJCOPY"), "objcopy") if t]
    names = {posixpath.basename(p) for p in moves}

    def one(path: pathlib.Path) -> tuple[str, str]:
        key = path.relative_to(tree).as_posix()
        src = path.name.rsplit(".", 1)[0]
        if src in names:
            # The folder inside the target's folder is what moved.
            key = re.sub(r"\.dir/.*", ".dir/", key) + src
        with tempfile.NamedTemporaryFile() as tmp:
            # A firmware build holds objects of the host too, pioasm's.
            for strip in strips:
                run = subprocess.run(
                    [strip, "--strip-debug", str(path), tmp.name],
                    check=False, capture_output=True, text=True)
                if run.returncode == 0:
                    return key, hashlib.sha256(
                        pathlib.Path(tmp.name).read_bytes()).hexdigest()
        die(f"{path}: {run.stderr.strip()}: name the compiler's objcopy in "
            "OBJCOPY")
    found = [p for p in pathlib.Path(tree).rglob("*")
             if p.suffix in (".o", ".obj")]
    with concurrent.futures.ThreadPoolExecutor(6) as pool:
        return dict(pool.map(one, found))


def objects(moves: dict[str, str], a: str, b: str) -> int:
    """Compare the objects of two builds.

    The path of a source stands in __FILE__ (an assert, ESP_ERROR_CHECK):
    an object that differs in it alone is named and looked at by hand.
    __LINE__ does not move, since a rewritten path stays on its line.

    Args:
        moves: The table.
        a: The build before the move, a tree or a hash file.
        b: The build after it.

    Returns:
        The exit status: 1 when an object is only in one build or differs, else
        0.
    """
    old, new = hashes(moves, a), hashes(moves, b)
    bad = [f"{k}: only before" for k in sorted(old.keys() - new.keys())]
    bad += [f"{k}: only after" for k in sorted(new.keys() - old.keys())]
    bad += [f"{k}: the object differs"
            for k in sorted(old.keys() & new.keys()) if old[k] != new[k]]
    for line in bad:
        print(line)
    print(f"{len(old)} objects before, {len(new)} after, {len(bad)} differ")
    return 1 if bad else 0


def tasks(moves: dict[str, str]) -> list[str]:
    """Name what a new folder needs beside its files.

    Args:
        moves: The table.

    Returns:
        One line a task: a folder a file left that module_sources.MOVED
        does not hold, and a new subfolder of a module without a `@dir`
        block.
    """
    out = []
    for folder in sorted({posixpath.dirname(p) for p in moves}):
        if folder not in module_sources.MOVED:
            stay = [p for p in tracked() if posixpath.dirname(p) == folder
                    and p.endswith(C)]
            out.append(f"tools/module_sources.py: MOVED lacks {folder}, "
                       f"where {len(stay)} source file(s) stay")
    said = "".join(path.read_text(encoding="utf-8")
                   for path in pathlib.Path("tools/doxygen").glob("*.dox"))
    for folder in sorted({m for p in moves.values()
                          if (m := check_api_modules.module_of(p))}):
        if not re.search(rf"@dir {re.escape(folder)}$", said, re.M):
            out.append(f"tools/doxygen: no @dir block for {folder}")
    return out


def left(moves: dict[str, str]) -> int:
    """List what a person has to look at after --apply.

    The tasks() of the new folders, then each line that may still mean an
    old place.  Of what kind it is stands before it:

    - pattern: a path with a star or a brace in a folder a file left;
    - glob: a glob() of C files or an iterdir(), which reads one folder;
    - name: a moved file's name in quotes, joined to a folder at run time,
      one entry a file;
    - folder: a folder a file left in quotes, as an include path or a root;
    - width: a line of Python with a new folder, over PYTHON_WIDTH.

    Args:
        moves: The table.

    Returns:
        The exit status, 0.
    """
    folders = {posixpath.dirname(p) for p in moves}
    news = {posixpath.dirname(p) for p in moves.values()} - folders
    # A name, and the new folder in quotes before it where it was joined.
    names = {posixpath.basename(p): re.compile(
        r"""["']%s["'],?\s*/?\s*["']%s["']""" % tuple(
            map(re.escape, posixpath.dirname(p).split("/")[-1:]
                + [posixpath.basename(p)]))) for p in moves.values()}
    pattern = re.compile(r"(?:%s)/[\w.*?-]*[*?{][^\s`'\"]*"
                         % "|".join(map(re.escape, sorted(folders))))
    quoted = re.compile(r"""["']([\w.-]+)["']""")
    # A pattern that ends in another suffix reads none of the moved files.
    globs = re.compile(r"""\.glob\(\s*f?["'](?![^"']*\.(?!c\b|h\b|\[)"""
                       r"""[\w.]*["'])|\biterdir\(""")
    # `.../shared/ui"`, `${SHARED}/ui"` and `"shared" / "ui"`.
    ends = []
    for folder in sorted(folders):
        above, last = map(re.escape, posixpath.split(folder))
        parts = r'"\s*/\s*"'.join(map(re.escape, folder.split("/")))
        # `${X}/include` is every module's.
        var = "" if last == "include" else r"|\$\{\w+\}"
        ends += [rf"(?:{above}{var})/{last}(?=[\"'\s)]|$)",
                 rf'"{parts}"(?!\s*/\s*")']
    include_dir = re.compile("|".join(ends))
    found = [f"{'task':8}{line}" for line in tasks(moves)]
    for path in tracked():
        if KEPT.fullmatch(path) or path.startswith(FOREIGN):
            continue
        text = as_text(pathlib.Path(path).read_bytes())
        if text is None:
            continue
        script = path.endswith((".py", ".ts", ".mjs", ".js", ".yml", ".sh",
                                ".toml", ".cmake", "CMakeLists.txt"))
        named = []
        for n, line in enumerate(text.splitlines(), 1):
            why = None
            if pattern.search(line):
                why = "pattern"
            elif script and globs.search(line):
                why = "glob"
            elif script and "#include" not in line and any(
                    q in names and not names[q].search(line)
                    for q in quoted.findall(line)):
                named.append(str(n))
            elif script and "header_dirs(" not in line \
                    and include_dir.search(line):
                why = "folder"
            elif path.endswith(".py") and len(line) > PYTHON_WIDTH \
                    and any(f in line.replace('" / "', "/") for f in news):
                why = "width"
            if why:
                found.append(f"{why:8}{path}:{n}: {line.strip()[:110]}")
        if named:
            found.append(f"{'name':8}{path}: line {', '.join(named)}")
    print("\n".join(found))
    print(f"{len(found)} to look at")
    return 0


def main(argv: list[str] | None = None) -> int:
    """Run one of the modes.

    Args:
        argv: The arguments; the command line's when None.

    Returns:
        0, 1 when --check or --objects finds a difference.
    """
    ap = argparse.ArgumentParser(
        description="Move files to other folders by a table and rewrite "
        "every place that names them.  Run it at the repository's root.  "
        "Without an option it prints what would change.")
    ap.add_argument("table", help="one move a line: old path, TAB, new path")
    how = ap.add_mutually_exclusive_group()
    how.add_argument("--apply", action="store_true",
                     help="move and rewrite; nothing is committed")
    how.add_argument("--check", metavar="BASE",
                     help="prove that the tree is the commit BASE moved")
    how.add_argument("--left", action="store_true",
                     help="after --apply: list what is by hand")
    how.add_argument("--hashes", nargs=2, metavar=("TREE", "FILE"),
                     help="write the hashes of a build's objects")
    how.add_argument("--objects", nargs=2, metavar=("A", "B"),
                     help="compare two builds, trees or --hashes files")
    ap.add_argument("--hand", metavar="FILE",
                    help="with --check: the files changed by hand, one "
                    "`path | reason` a line")
    args = ap.parse_args(argv)
    moves = table(args.table)
    if args.check:
        return check(moves, args.check, args.hand)
    if args.hashes:
        found = hashes(moves, args.hashes[0])
        pathlib.Path(args.hashes[1]).write_text("".join(
            f"{k}\t{v}\n" for k, v in sorted(found.items())))
        print(f"{len(found)} objects")
        return 0
    if args.objects:
        return objects(moves, *args.objects)
    if args.left:
        return left(moves)
    return apply(moves, dry=not args.apply)


if __name__ == "__main__":
    sys.exit(main())
