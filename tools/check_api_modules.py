#!/usr/bin/env python3
"""Hold the module pages of the C reference to the tree.

The reference (Doxygen, the Doxyfile at the repository root) has a main page
and a page for each module.  The text is in tools/doxygen/:
modules_shared.dox, modules_protocols.dox and modules_firmware.dox have one
`@dir` block for each module folder of their layer, mainpage.dox the layers
and the tables of modules.  This tool keeps what can be read from the code
out of the hand-written text:

- the modules are the folders that hold the C sources Doxygen reads:
  `shared/<name>`, a folder with sources of its own in one of those
  (`shared/ui/plane`, with the headers of `shared/ui/include/plane`),
  `protocols/<name>`, `firmware/<name>`, `firmware/panel/components/<name>` and
  `testbench/touch-injector/core`. A module with no `@dir` block fails, and so
  does a block for a folder that is not a module or has no `@brief`;
- the lines "Entry points:", "Uses:", "Used by:" and "Documentation:" at the
  end of each block are written while Doxygen reads the file and are not in
  the tree.  They come from the `#include "x.h"` lines of the module's
  files and from its README.md.  The entry points are the file with `main()`
  or `app_main()` and the headers other modules include, the one with the
  most modules first; the tables of mainpage.dox and the groups at the end of
  each layer's file (the "Topics" of the reference, which its search
  lists) are written then too and come from the blocks' briefs;
- the line "Level:" of a block and the table of the levels on the main page
  come from tools/layers.txt.  tools/check_layers.py holds the includes to
  that list; this tool judges none.

An include is resolved by the header's file name among the headers Doxygen
reads.  A name that two modules own resolves to the module of the file that
includes it, then to the one below the same folder of `shared/`
(`shared/ui/servo` and `shared/ui/plane`), and fails when neither is one of
them.

The Doxyfile names this tool as the filter of the *.dox files
(FILTER_PATTERNS), so every run of Doxygen gets the lines of its tree.  Two
branches that change an include do not write the same line of a file.

    tools/check_api_modules.py --check        exit 1 on a problem, listing it
    tools/check_api_modules.py --update       take generated lines out of the
                                              files (a branch from before the
                                              filter brings them in a merge)
    tools/check_api_modules.py --filter FILE  the file as Doxygen reads it

SPDX-License-Identifier: MIT
"""

from __future__ import annotations

import argparse
import collections
import pathlib
import re
import sys

import check_layers
import doc_check

REPO = pathlib.Path(__file__).resolve().parent.parent
DOXYGEN_DIR = pathlib.Path("tools") / "doxygen"
# One page file for each layer; a module's block is in its layer's file.
MODULE_FILES = {layer: DOXYGEN_DIR / f"modules_{layer}.dox"
                for layer in ("shared", "protocols", "firmware")}
MAINPAGE_DOX = DOXYGEN_DIR / "mainpage.dox"
REPO_URL = "https://github.com/subtilitas/rcbench/blob/main"

# The layers of mainpage.dox, in the order of its tables, with the title of
# the table.  A module's layer is the first part of its path.
LAYERS = (("shared", "shared"), ("protocols", "protocols"),
          ("firmware", "firmware and test bench"))
# What the groups of the three layers say; a layer's modules are its
# subgroups, so the reference's "Topics" page and its search list them.
LAYER_BRIEFS = {
    "shared": "Logic of the panel and the IOmcu that the host suite runs "
              "without hardware.",
    "protocols": "Wire formats and pin drivers; nothing here includes "
                 "`shared/` or `firmware/`.",
    "firmware": "The images, and the code that needs an SDK.",
}

_BLOCK_RE = re.compile(r"/\*\*\s*\n\s*\*\s*@dir\s+(\S+)\s*\n(.*?)\*/", re.S)
_GENERATED_RE = re.compile(
    r"^ \* (Level|Entry points|Uses|Used by|Documentation): ")
_INCLUDE_RE = re.compile(r'^\s*#\s*include\s+"([^"]+)"', re.M)
_MAIN_RE = re.compile(r"^(?:void app_main|int main)\([^;{]*\)\s*\{", re.M)
# Entry points a page names; the rest are in the module's list of files.
ENTRY_MAX = 8
# The groups as a file from before the filter holds them.
_GROUPS_RE = re.compile(
    r"\n*/\* BEGIN GROUPS[^\n]*\*/\n.*?/\* END GROUPS \*/", re.S)
_LEVELS_RE = re.compile(r"( \* <!-- BEGIN LEVELS -->\n).*?"
                        r"( \* <!-- END LEVELS -->)", re.S)
_MARK_RE = re.compile(r"( \* <!-- BEGIN MODULES -->\n).*?"
                      r"( \* <!-- END MODULES -->)", re.S)


def module_of(rel: str) -> str | None:
    """Name the module a source file belongs to.

    Args:
        rel: The path relative to the repository root.

    Returns:
        The module's folder, or None for a file in no module.
    """
    parts = rel.split("/")
    if parts[:3] == ["firmware", "panel", "components"] and len(parts) > 4:
        return "/".join(parts[:4])
    if parts[0] == "shared" and len(parts) > 3 and parts[2] != "include":
        return "/".join(parts[:3])
    if parts[0] in ("shared", "protocols", "firmware") and len(parts) > 2:
        return "/".join(parts[:2])
    if parts[:3] == ["testbench", "touch-injector", "core"]:
        return "testbench/touch-injector/core"
    return None


def layer_of(module: str) -> str:
    """Name the layer of a module.

    Args:
        module: A module's folder.

    Returns:
        "shared", "protocols" or "firmware"; the test bench counts as
        "firmware".
    """
    top = module.split("/")[0]
    return top if top in ("shared", "protocols") else "firmware"


def sources(root: pathlib.Path) -> dict[str, list[str]]:
    """Group the files Doxygen reads by module, the *.def tables with them.

    Args:
        root: The repository root.

    Returns:
        Each module's folder mapped to its files, relative to root.  A
        `shared/<name>` whose files all lie in folders of their own is a
        module without a file.
    """
    settings = doc_check.read_doxyfile(root / "Doxyfile")
    found: dict[str, list[str]] = collections.defaultdict(list)
    tables = doc_check.git_lines(root, "ls-files", "--", "shared/*.def")
    for rel in doc_check.source_files(root, settings) + tables:
        module = module_of(rel)
        if module is not None:
            found[module].append(rel)
    for parent in [m for m in found if m.startswith("shared/")
                   and m.count("/") == 1]:
        for rel in list(found[parent]):
            folder = rel.removeprefix(f"{parent}/include/").split("/")
            part = f"{parent}/{folder[0]}"
            if len(folder) == 2 and part in found:
                found[parent].remove(rel)
                found[part].append(rel)
    return dict(found)


def nearest(found: set[str], module: str) -> set[str]:
    """Pick the module an include of a name with several owners means.

    Args:
        found: The modules that own a header of the name.
        module: The module of the file that includes it.

    Returns:
        The owners below the module's own `shared/<name>` when there is one,
        else found: a private header there is on the include path of every
        file of that component, another component's is not.
    """
    if len(found) < 2 or not module.startswith("shared/"):
        return found
    own = "/".join(module.split("/")[:2])
    return {m for m in found if f"{m}/".startswith(f"{own}/")} or found


def dependencies(root: pathlib.Path, files: dict[str, list[str]]
                 ) -> tuple[dict[str, set[str]], list[str]]:
    """Read which module includes which.

    Args:
        root: The repository root.
        files: The module's files, from sources().

    Returns:
        The modules each module uses, and the problems found: an include
        that two modules could satisfy and neither is the includer's own.
    """
    owners: dict[str, set[str]] = collections.defaultdict(set)
    for module, names in files.items():
        for rel in names:
            if rel.endswith((".h", ".def")):
                owners[rel.rsplit("/", 1)[-1]].add(module)
    uses: dict[str, set[str]] = {m: set() for m in files}
    problems = []
    for module, names in files.items():
        for rel in names:
            text = (root / rel).read_text(encoding="utf-8", errors="replace")
            for inc in _INCLUDE_RE.findall(text):
                found = owners.get(inc.rsplit("/", 1)[-1], set())
                if not found or module in found:
                    continue
                found = nearest(found, module)
                if len(found) > 1:
                    problems.append(f"{rel}: #include \"{inc}\" is in "
                                    f"{', '.join(sorted(found))}")
                    continue
                uses[module].update(found)
    return uses, problems


def entry_points(root: pathlib.Path, files: dict[str, list[str]]
                 ) -> dict[str, list[str]]:
    """Find the files a reader of a module starts at.

    Args:
        root: The repository root.
        files: The module's files, from sources().

    Returns:
        For each module the files that define `main()` or `app_main()`, then
        the headers other modules include, by the number of those modules
        and then by path.  An include of a name that two modules own counts
        for neither.
    """
    owners: dict[str, list[str]] = collections.defaultdict(list)
    home = {rel: module for module, names in files.items() for rel in names}
    for rel in home:
        if rel.endswith((".h", ".def")):
            owners[rel.rsplit("/", 1)[-1]].append(rel)
    users: dict[str, set[str]] = collections.defaultdict(set)
    starts: dict[str, list[str]] = {module: [] for module in files}
    for rel in sorted(home):
        text = (root / rel).read_text(encoding="utf-8", errors="replace")
        if rel.endswith(".c") and _MAIN_RE.search(text):
            starts[home[rel]].append(rel)
        for inc in _INCLUDE_RE.findall(text):
            found = owners.get(inc.rsplit("/", 1)[-1], [])
            if len(found) == 1 and home[found[0]] != home[rel]:
                users[found[0]].add(home[rel])
    for header in sorted(users, key=lambda h: (-len(users[h]), h)):
        starts[home[header]].append(header)
    return starts


def level_table(layers: check_layers.Layers, modules: set[str]) -> list[str]:
    """Write the table of the levels of the C code.

    Args:
        layers: tools/layers.txt.
        modules: The modules with a page.

    Returns:
        The table's lines, each starting ` * `, the top level first.
    """
    rows = [" * | Level | Holds | Modules |", " * | ---: | --- | --- |"]
    for stack, number, holds, _, members in layers.levels:
        if stack != "code":
            continue
        # Doxygen reads a slash with a star as a comment that opens.
        names = [f"\\ref {m}" if m in modules
                 else f"every folder of `{m[:-2]}`" if m.endswith("/*")
                 else f"`{m}`" for m in members]
        rows.append(f" * | {number} | {holds} | {', '.join(names)} |")
    return rows


def read_blocks(text: str) -> dict[str, str]:
    """Read the `@dir` blocks of a module file.

    Args:
        text: The file's text.

    Returns:
        Each folder mapped to the body of its block, the lines between the
        `@dir` line and the closing mark.
    """
    return {m.group(1): m.group(2) for m in _BLOCK_RE.finditer(text)}


def brief_of(body: str) -> str:
    """Read the summary of a block.

    Args:
        body: A block's body, from read_blocks().

    Returns:
        The text of the `@brief` paragraph on one line; empty when the
        block has none.
    """
    out = []
    started = False
    for line in body.splitlines():
        stripped = re.sub(r"^\s*\*\s?", "", line).strip()
        if not started:
            if stripped.startswith("@brief"):
                started = True
                out.append(stripped[len("@brief"):].strip())
            continue
        if not stripped:
            break
        out.append(stripped)
    return " ".join(out)


def whole(uses: dict[str, set[str]], files: dict[str, list[str]]) -> None:
    """Give a module without a file the uses of the folders below it.

    Args:
        uses: The modules each module uses; changed in place.
        files: The module's files, from sources().
    """
    for module in [m for m, names in files.items() if not names]:
        below = [m for m in uses if m.startswith(f"{module}/")]
        uses[module] = {name for m in below for name in uses[m]
                        if name not in below}
        for name in uses:
            if name != module and name not in below \
                    and uses[name].intersection(below):
                uses[name].add(module)


def generated_lines(module: str, uses: dict[str, set[str]],
                    used_by: dict[str, set[str]],
                    starts: list[str], layers: check_layers.Layers,
                    root: pathlib.Path) -> list[str]:
    """Write the generated lines of a block.

    Args:
        module: The module's folder.
        uses: The modules each module uses.
        used_by: The modules that use each module.
        starts: The module's entry points, from entry_points().
        layers: tools/layers.txt.
        root: The repository root.

    Returns:
        The lines for the end of the block, each ` * Uses: ...` style.
    """
    def refs(names: set[str]) -> str:
        if not names:
            return "no other module of this reference."
        return ", ".join(f"\\ref {n}" for n in sorted(names)) + "."

    lines = []
    line = check_layers.module_of(module, layers)
    if line is not None:
        number, holds = next((lv[1], lv[2]) for lv in layers.levels
                             if line in lv[4])
        lines += [f" * Level: {number}, {holds}.", " *"]
    if starts:
        names = [f'\\ref {rel} "{rel.rsplit("/", 1)[-1]}"'
                 for rel in starts[:ENTRY_MAX]]
        more = len(starts) - ENTRY_MAX
        tail = f" and {more} more headers" if more > 1 else (
            " and 1 more header" if more == 1 else "")
        lines += [f" * Entry points: {', '.join(names)}{tail}.", " *"]
    lines += [f" * Uses: {refs(uses.get(module, set()))}", " *",
              f" * Used by: {refs(used_by.get(module, set()))}"]
    if (root / module / "README.md").is_file():
        lines += [" *", f" * Documentation: [README]({REPO_URL}/{module}/"
                  "README.md)"]
    return lines


def stored(text: str) -> str:
    """A file of tools/doxygen/ as the tree holds it.

    Args:
        text: The file's text.

    Returns:
        The text without the generated lines, tables and groups.
    """
    def bare(match: re.Match) -> str:
        if not any(map(_GENERATED_RE.match, match.group(2).splitlines())):
            return match.group(0)
        cut = match.start(2) - match.start(0)
        return (match.group(0)[:cut] + rewrite_block(match.group(2), [])
                + "*/")

    text = _GROUPS_RE.sub("", _BLOCK_RE.sub(bare, text))
    for mark in (_LEVELS_RE, _MARK_RE):
        text = mark.sub(lambda m: m.group(1) + m.group(2), text)
    return text


def rewrite_block(body: str, extra: list[str]) -> str:
    """Replace the generated lines at the end of a block.

    Args:
        body: A block's body.
        extra: The generated lines.

    Returns:
        The body with its old generated lines removed and `extra`, if any,
        after a blank comment line at its end.
    """
    kept = [ln for ln in body.splitlines() if not _GENERATED_RE.match(ln)]
    while kept and kept[-1].strip() in ("*", ""):
        kept.pop()
    return "\n".join(kept + ([" *"] + extra if extra else [])) + "\n "


def table(modules: list[str], blocks: dict[str, str]) -> list[str]:
    """Write the module table of a layer.

    Args:
        modules: The layer's modules.
        blocks: The blocks of the module files.

    Returns:
        The table's lines, each starting ` * `.
    """
    rows = [" * | Module | Summary |", " * | --- | --- |"]
    for module in sorted(modules):
        rows.append(f" * | \\ref {module} | {brief_of(blocks[module])} |")
    return rows


def group_name(module: str) -> str:
    """Name the group of a module or of a layer.

    Args:
        module: A module's folder, or a layer.

    Returns:
        A Doxygen group name made of the folder's letters and digits.
    """
    return "grp_" + re.sub(r"[^A-Za-z0-9]+", "_", module)


def groups(layer: str, blocks: dict[str, str]) -> str:
    """Write the groups of a layer and its modules.

    Args:
        layer: "shared", "protocols" or "firmware".
        blocks: The blocks of the layer's file.

    Returns:
        The text between the group marks: one `@defgroup` for the layer
        and one for each module, whose summary is the module's.
    """
    out = [f"/**\n * @defgroup {group_name(layer)} {layer}\n"
           f" * @brief {LAYER_BRIEFS[layer]}\n */\n"]
    for module in sorted(blocks):
        out.append(f"/**\n * @defgroup {group_name(module)} {module}\n"
                   f" * @ingroup {group_name(layer)}\n"
                   f" * @brief {brief_of(blocks[module])}\n *\n"
                   f" * The module's folder: \\ref {module}.\n */\n")
    return "\n".join(out)


def render(root: pathlib.Path
           ) -> tuple[dict[pathlib.Path, str], list[str]]:
    """Compute the files as Doxygen reads them, and the problems found.

    Args:
        root: The repository root.

    Returns:
        The text of each file of tools/doxygen/ with its generated lines,
        and the problems.
    """
    files = sources(root)
    uses, problems = dependencies(root, files)
    layers, wrong = check_layers.read_list(
        (root / check_layers.LIST).read_text(encoding="utf-8"))
    problems += wrong
    whole(uses, files)
    starts = entry_points(root, files)
    used_by: dict[str, set[str]] = collections.defaultdict(set)
    for module, names in uses.items():
        for name in names:
            used_by[name].add(module)

    texts: dict[pathlib.Path, str] = {}
    found: dict[str, str] = {}
    for layer, path in MODULE_FILES.items():
        old = stored((root / path).read_text(encoding="utf-8"))
        blocks = read_blocks(old)
        for module in sorted(blocks):
            if module in files and layer_of(module) != layer:
                problems.append(f"{path}: @dir {module} is a module of "
                                f"{layer_of(module)}, not of {layer}")
            if module not in files:
                problems.append(f"{path}: @dir {module} is no module "
                                "Doxygen reads")
            elif not brief_of(blocks[module]):
                problems.append(f"{path}: @dir {module} has no @brief")
        found.update({m: b for m, b in blocks.items()
                      if m in files and layer_of(m) == layer})

        def regenerate(match: re.Match, layer=layer) -> str:
            module = match.group(1)
            if module not in files or layer_of(module) != layer:
                return match.group(0)
            extra = generated_lines(module, uses, used_by,
                                    starts[module], layers, root)
            cut = match.start(2) - match.start(0)
            return (match.group(0)[:cut]
                    + rewrite_block(match.group(2), extra) + "*/")

        new = _BLOCK_RE.sub(regenerate, old)
        mine = {m: b for m, b in blocks.items()
                if m in files and layer_of(m) == layer}
        texts[path] = new.rstrip("\n") + "\n\n" + groups(layer, mine)
    for module in sorted(set(files) - set(found)):
        problems.append(f"{DOXYGEN_DIR}: no @dir block for {module}, "
                        f"in {MODULE_FILES[layer_of(module)].name}")

    main = (root / MAINPAGE_DOX).read_text(encoding="utf-8")
    lines = []
    for layer, title in LAYERS:
        members = [m for m in found if layer_of(m) == layer]
        lines += [f" * @subsection api_{layer} {title}", " *"]
        lines += table(members, found) + [" *"]
    main = _LEVELS_RE.sub(
        lambda m: m.group(1) + "\n".join(level_table(layers, set(found)))
        + "\n" + m.group(2), main)
    texts[MAINPAGE_DOX] = _MARK_RE.sub(
        lambda m: m.group(1) + "\n".join(lines) + "\n" + m.group(2), main)
    return texts, problems


def main(argv: list[str]) -> int:
    """Check tools/doxygen/, or write one of its files for Doxygen.

    Args:
        argv: The arguments: --check, --update or --filter FILE.

    Returns:
        1 for --check and --update when a problem stands, else 0.
    """
    parser = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    mode = parser.add_mutually_exclusive_group(required=True)
    mode.add_argument("--check", action="store_true",
                      help="exit 1 on a problem or a generated line in a file")
    mode.add_argument("--update", action="store_true",
                      help="take the generated lines out of the files")
    mode.add_argument("--filter", type=pathlib.Path, metavar="FILE",
                      help="print the file as Doxygen reads it")
    parser.add_argument("--root", type=pathlib.Path, default=REPO)
    args = parser.parse_args(argv)
    root = args.root

    texts, problems = render(root)
    if args.filter:
        path = args.filter.resolve()
        full = {(root / p).resolve(): text for p, text in texts.items()}
        sys.stdout.reconfigure(encoding="utf-8", newline="\n")
        print(full.get(path) or path.read_text(encoding="utf-8"), end="")
        return 0
    for p in texts:
        text = (root / p).read_text(encoding="utf-8")
        if stored(text) == text:
            continue
        if args.update:
            (root / p).write_text(stored(text), encoding="utf-8",
                                  newline="\n")
        else:
            problems.append(f"{p}: holds generated lines; run "
                            "tools/check_api_modules.py --update")
    for line in problems:
        print(line)
    return 1 if problems else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
