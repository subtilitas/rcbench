#!/usr/bin/env python3
"""Hold the module pages of the C reference to the tree.

The reference (Doxygen, the Doxyfile at the repository root) has a main page
and a page for each module.  The text is in tools/doxygen/: modules.dox has
one `@dir` block for each module folder, mainpage.dox the layers and the
tables of modules.  This tool keeps what can be read from the code out of
the hand-written text:

- the modules are the folders that hold the C sources Doxygen reads:
  `shared/<name>`, `protocols/<name>`, `firmware/<name>`,
  `firmware/panel/components/<name>` and `testbench/touch-injector/core`.
  A module with no `@dir` block fails, and so does a block for a folder that
  is not a module or has no `@brief`;
- the lines "Uses:", "Used by:" and "Documentation:" at the end of each
  block come from the `#include "x.h"` lines of the module's files and from
  its README.md; the tables of mainpage.dox and the groups at the end of
  modules.dox (the "Topics" of the reference, which its search lists) come
  from the blocks' briefs;
- the three layers of the picture on the main page hold: a file in
  `protocols/` includes no header of `shared/` or `firmware/`, and a file
  in `shared/` includes no header of `firmware/`.

An include is resolved by the header's file name among the headers Doxygen
reads.  A name that two modules own resolves to the module of the file that
includes it, and fails when that module is not one of them.

    tools/check_api_modules.py --check     exit 1 on a difference, listing it
    tools/check_api_modules.py --update    rewrite the generated lines

SPDX-License-Identifier: MIT
"""

from __future__ import annotations

import argparse
import collections
import pathlib
import re
import sys

import doc_check

REPO = pathlib.Path(__file__).resolve().parent.parent
MODULES_DOX = pathlib.Path("tools") / "doxygen" / "modules.dox"
MAINPAGE_DOX = pathlib.Path("tools") / "doxygen" / "mainpage.dox"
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
# Layers a layer may include.
MAY_INCLUDE = {"protocols": {"protocols"},
               "shared": {"shared", "protocols"}}

_BLOCK_RE = re.compile(r"/\*\*\s*\n\s*\*\s*@dir\s+(\S+)\s*\n(.*?)\*/", re.S)
_GENERATED_RE = re.compile(r"^ \* (Uses|Used by|Documentation): ")
_INCLUDE_RE = re.compile(r'^\s*#\s*include\s+"([^"]+)"', re.M)
_GROUPS_RE = re.compile(
    r"(/\* BEGIN GROUPS[^\n]*\*/\n).*?(/\* END GROUPS \*/)", re.S)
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
    """Group the files Doxygen reads by module.

    Args:
        root: The repository root.

    Returns:
        Each module's folder mapped to its files, relative to root.
    """
    settings = doc_check.read_doxyfile(root / "Doxyfile")
    found: dict[str, list[str]] = collections.defaultdict(list)
    for rel in doc_check.source_files(root, settings):
        module = module_of(rel)
        if module is not None:
            found[module].append(rel)
    return dict(found)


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
            if rel.endswith(".h"):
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
                if len(found) > 1:
                    problems.append(f"{rel}: #include \"{inc}\" is in "
                                    f"{', '.join(sorted(found))}")
                    continue
                uses[module].update(found)
    return uses, problems


def layer_problems(uses: dict[str, set[str]]) -> list[str]:
    """Find the includes that break the layers of the main page.

    Args:
        uses: The modules each module uses.

    Returns:
        One line for each module that uses a module of a layer it may not.
    """
    found = []
    for module in sorted(uses):
        allowed = MAY_INCLUDE.get(layer_of(module))
        if allowed is None:
            continue
        for used in sorted(uses[module]):
            if layer_of(used) not in allowed:
                found.append(f"{module} includes {used}: "
                             f"{layer_of(module)} may not include "
                             f"{layer_of(used)}")
    return found


def read_blocks(text: str) -> dict[str, str]:
    """Read the `@dir` blocks of modules.dox.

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


def generated_lines(module: str, uses: dict[str, set[str]],
                    used_by: dict[str, set[str]],
                    root: pathlib.Path) -> list[str]:
    """Write the generated lines of a block.

    Args:
        module: The module's folder.
        uses: The modules each module uses.
        used_by: The modules that use each module.
        root: The repository root.

    Returns:
        The lines for the end of the block, each ` * Uses: ...` style.
    """
    def refs(names: set[str]) -> str:
        if not names:
            return "no other module of this reference."
        return ", ".join(f"\\ref {n}" for n in sorted(names)) + "."

    lines = [f" * Uses: {refs(uses.get(module, set()))}", " *",
             f" * Used by: {refs(used_by.get(module, set()))}"]
    if (root / module / "README.md").is_file():
        lines += [" *", f" * Documentation: [README]({REPO_URL}/{module}/"
                  "README.md)"]
    return lines


def rewrite_block(body: str, extra: list[str]) -> str:
    """Replace the generated lines at the end of a block.

    Args:
        body: A block's body.
        extra: The generated lines.

    Returns:
        The body with its old generated lines removed and `extra` after a
        blank comment line at its end.
    """
    kept = [ln for ln in body.splitlines() if not _GENERATED_RE.match(ln)]
    while kept and kept[-1].strip() in ("*", ""):
        kept.pop()
    return "\n".join(kept + [" *"] + extra) + "\n "


def table(modules: list[str], blocks: dict[str, str]) -> list[str]:
    """Write the module table of a layer.

    Args:
        modules: The layer's modules.
        blocks: The blocks of modules.dox.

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


def groups(blocks: dict[str, str]) -> str:
    """Write the groups of the layers and the modules.

    Args:
        blocks: The blocks of modules.dox that name a module.

    Returns:
        The text between the group marks: one `@defgroup` for each layer
        and one for each module, whose summary is the module's.
    """
    out = []
    for layer, _title in LAYERS:
        out.append(f"/**\n * @defgroup {group_name(layer)} {layer}\n"
                   f" * @brief {LAYER_BRIEFS[layer]}\n */\n")
        for module in sorted(m for m in blocks if layer_of(m) == layer):
            out.append(f"/**\n * @defgroup {group_name(module)} {module}\n"
                       f" * @ingroup {group_name(layer)}\n"
                       f" * @brief {brief_of(blocks[module])}\n *\n"
                       f" * The module's folder: \\ref {module}.\n */\n")
    return "\n".join(out)


def render(root: pathlib.Path) -> tuple[str, str, list[str]]:
    """Compute the two files as they should be, and the problems found.

    Args:
        root: The repository root.

    Returns:
        The text of modules.dox, the text of mainpage.dox and the problems
        that no rewrite fixes.
    """
    files = sources(root)
    uses, problems = dependencies(root, files)
    problems += layer_problems(uses)
    used_by: dict[str, set[str]] = collections.defaultdict(set)
    for module, names in uses.items():
        for name in names:
            used_by[name].add(module)

    old = (root / MODULES_DOX).read_text(encoding="utf-8")
    blocks = read_blocks(old)
    for module in sorted(set(files) - set(blocks)):
        problems.append(f"{MODULES_DOX}: no @dir block for {module}")
    for module in sorted(set(blocks) - set(files)):
        problems.append(f"{MODULES_DOX}: @dir {module} is no module "
                        "Doxygen reads")
    for module in sorted(set(blocks) & set(files)):
        if not brief_of(blocks[module]):
            problems.append(f"{MODULES_DOX}: @dir {module} has no @brief")

    def regenerate(match: re.Match) -> str:
        module = match.group(1)
        if module not in files:
            return match.group(0)
        extra = generated_lines(module, uses, used_by, root)
        cut = match.start(2) - match.start(0)
        return (match.group(0)[:cut]
                + rewrite_block(match.group(2), extra) + "*/")

    new = _BLOCK_RE.sub(regenerate, old)
    known_blocks = {m: b for m, b in blocks.items() if m in files}
    new = _GROUPS_RE.sub(lambda m: m.group(1) + groups(known_blocks) + "\n"
                         + m.group(2), new)

    main = (root / MAINPAGE_DOX).read_text(encoding="utf-8")
    known = {m: b for m, b in blocks.items() if m in files}
    lines = []
    for layer, title in LAYERS:
        members = [m for m in known if layer_of(m) == layer]
        lines += [f" * @subsection api_{layer} {title}", " *"]
        lines += table(members, known) + [" *"]
    main = _MARK_RE.sub(lambda m: m.group(1) + "\n".join(lines) + "\n"
                        + m.group(2), main)
    return new, main, problems


def main(argv: list[str]) -> int:
    """Check or rewrite the generated parts of tools/doxygen/.

    Args:
        argv: The arguments: --check or --update.

    Returns:
        1 for --check when a file differs or a problem stands, else 0.
    """
    parser = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    mode = parser.add_mutually_exclusive_group(required=True)
    mode.add_argument("--check", action="store_true")
    mode.add_argument("--update", action="store_true")
    parser.add_argument("--root", type=pathlib.Path, default=REPO)
    args = parser.parse_args(argv)
    root = args.root

    modules, mainpage, problems = render(root)
    files = ((MODULES_DOX, modules), (MAINPAGE_DOX, mainpage))
    stale = [p for p, text in files
             if (root / p).read_text(encoding="utf-8") != text]
    if args.update:
        for p, text in files:
            (root / p).write_text(text, encoding="utf-8")
        stale = []
    for line in problems:
        print(line)
    for p in stale:
        print(f"{p}: generated lines differ; run tools/check_api_modules.py "
              "--update")
    return 1 if problems or stale else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
