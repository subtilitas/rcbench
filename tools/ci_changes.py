#!/usr/bin/env python3
"""Decide which firmware images a CI run builds, and hold every skip to it.

A pull request builds the images its changes can reach.  A push to main, a
tag and a manual run build all of them.

    tools/ci_changes.py --event pull_request --head SHA
    tools/ci_changes.py --join
    tools/ci_changes.py --covers AREA BUILD_DIR
    tools/ci_changes.py --check

An area is a job of ci.yml that builds images (AREAS).  What an area reads
comes from three places:

- the folders of its project (PROJECTS);
- every path with ``../`` in the CMake files there, followed into the CMake
  files of the folders it names.  A path under shared/ or protocols/ counts
  as its whole module, and a path with a variable as the folder in front of
  the variable;
- READS: the files a step of the workflow reads and CMake does not name.

A changed file starts the areas that read it.  A file no area reads starts
none when it is under NO_IMAGE, and all of them otherwise: an unknown path
is a full run.  panel-images carries the IOmcu images, so it needs
iomcu-images.

On a pull request HEAD is GitHub's merge commit, and the changes are those
against its first parent, the base branch.  A HEAD that is not the merge of
--head, or a git command that fails, is a full run.  The first command
prints ``AREA=true`` or ``AREA=false`` for each area for $GITHUB_OUTPUT.

``--join`` is the step of a required check that waits for image jobs.  It
reads the `needs` context as JSON from the environment variable NEEDS and
fails unless each job succeeded, or was skipped while the job `changes`
succeeded and gave its area as ``false``.  A job that failed, was cancelled,
or was skipped for any other reason fails the check.

``--covers`` runs after a build and holds the first three places to it: each
source file, include folder and file of an -include option in
BUILD_DIR/compile_commands.json that is in the repository has to be in what
AREA reads.  ``--check`` holds what no option shows: no tracked source an image
can be built from has an #include with ``../``, which would reach past those
folders.

SPDX-License-Identifier: MIT
"""

from __future__ import annotations

import argparse
import json
import os
import pathlib
import posixpath
import re
import shlex
import subprocess
import sys

REPO = pathlib.Path(__file__).resolve().parent.parent

# The folders of each area's project.  The area is the id of its job in
# ci.yml and the name of an output of the job `changes`.
PROJECTS = {
    "iomcu-images": ("firmware/iomcu/",),
    # The panel image carries the IOmcu images.
    "panel-images": ("firmware/panel/", "firmware/iomcu/"),
    "c6": ("firmware/c6/",),
    "node": ("firmware/node/",),
    "dial": ("firmware/dial/",),
    "rpbb": ("firmware/rpbb/",),
    "touch-injector": ("testbench/touch-injector/",),
}
AREAS = tuple(PROJECTS)
# area: the areas whose artifacts it downloads.
NEEDS = {"panel-images": ("iomcu-images",)}

PERFORMANCE = ("docs/Performance.md", "docs/Performance-de.md")
# What a step of the area's workflow reads besides the project.
READS = {
    "iomcu-images": PERFORMANCE + (
        "hardware/docs/ioboard-pinmap-draft.json",),
    # panel.yml builds one host suite, on the FatFs of the ESP-IDF there.
    "panel-images": PERFORMANCE + (
        "test/host/fatfs/", "test/host/plane_fat_rig.h",
        "test/host/test_plane_store_fat.c"),
    # The C6 image is esp_hosted's, from the panel's managed component.
    "c6": ("firmware/panel/components/wifi_access/idf_component.yml",
           "firmware/panel/dependencies.lock",
           "shared/fwupdate/", "shared/link/"),
}

# The tools the image workflows run, with the modules they import, and the
# baseline they read: a change starts every area.
IMAGE_TOOLS = (
    "tools/c6_image.py",
    "tools/check_panel_console.py",
    "tools/check_perf_log.py",
    "tools/check_ram.py",
    "tools/check_sdkconfig.py",
    "tools/ci_changes.py",
    "tools/image_facts.json",
    "tools/image_facts.py",
    "tools/image_slot.py",
    "tools/install_arm_toolchain.sh",
    "tools/module_sources.py",
    "tools/pinmap_check.py",
    "tools/psram_bss.py",
    "tools/stack_check.py",
    "tools/stack_elf.py",
    "tools/stack_iomcu.py",
    "tools/stack_riscv.py",
)

# What no image is built from, unless an area reads it by the rules above.
# A folder ends in /.
NO_IMAGE = (
    "configurator/", "contributions/", "docs/", "flasher/", "hardware/",
    "help/", "inlay/", "privacy/", "test/", "tools/", "viewer/",
    ".clang-tidy", ".cppcheck-suppress", ".gitignore", "CHANGELOG-0.9.md",
    "CHANGELOG.md", "CONTRIBUTING.md", "Doxyfile", "LICENSE", "NOTICE",
    "README-de.md", "README.md", "SECURITY.md", "STATUS.md", "codecov.yml",
    "rc", "ruff.toml",
)

# Where the sources of the images are, and what one can be.
SOURCE_ROOTS = ("firmware/", "protocols/", "shared/",
                "testbench/touch-injector/", "third_party/")
SOURCE_SUFFIXES = (".c", ".cc", ".cpp", ".def", ".h", ".hpp", ".inc", ".pio",
                   ".S")
UPWARD_INCLUDE = re.compile(r"^\s*#\s*include\s*[\"<](?:[^\">]*/)?\.\./",
                            re.M)

# The compiler options that name a folder of headers, longest first where one
# starts another, and those that name a file.
FOLDER_OPTIONS = ("-isystem", "-iquote", "-idirafter", "-I")
FILE_OPTIONS = ("-include", "-imacros")

# A path in a CMake file that leaves the file's folder.
UPWARD = re.compile(r"(?:\$\{CMAKE_CURRENT_(?:LIST|SOURCE)_DIR\}/)?"
                    r"((?:[\w.-]+/)*\.\./[^\s\"');]*)")
CMAKE_FILES = ("CMakeLists.txt", "*.cmake")
MODULE_ROOTS = ("shared", "protocols", "third_party")


def under(path: str, entries) -> bool:
    """Tell whether a path is one of a list's.

    Args:
        path: A path relative to the repository root.
        entries: Folders, which end in /, and files.

    Returns:
        True when a folder holds the path or a file is it.
    """
    return any(path.startswith(entry) if entry.endswith("/")
               else path == entry for entry in entries)


def named_paths(cmake: pathlib.Path, root: pathlib.Path) -> set[str]:
    """Collect what a CMake file names outside its folder.

    Args:
        cmake: The file.
        root: The repository root.

    Returns:
        Folders, with a / at the end, and files, relative to the root.
    """
    here = cmake.parent.relative_to(root).as_posix()
    out = set()
    for line in cmake.read_text(encoding="utf-8").splitlines():
        if line.lstrip().startswith("#"):
            continue
        for raw in UPWARD.findall(line):
            whole = "$" not in raw
            fixed = raw if whole else raw[:raw.index("$")].rpartition("/")[0]
            path = posixpath.normpath(posixpath.join(here, fixed))
            parts = path.split("/")
            if parts[0] == "..":
                continue
            if parts[0] in MODULE_ROOTS:
                path = "/".join(parts[:2])
            # Both for a path that is no folder here: the job `changes`
            # checks out the folders with CMake files only.
            out.add(path + "/")
            if whole and not (root / path).is_dir():
                out.add(path)
    return out


def reads(area: str, root: pathlib.Path = REPO) -> set[str]:
    """Collect what an area reads.

    Args:
        area: One of AREAS.
        root: The repository root.

    Returns:
        Folders, with a / at the end, and files, relative to the root.
    """
    found = set(PROJECTS[area])
    todo = list(found)
    while todo:
        folder = root / todo.pop()
        if not folder.is_dir():
            continue
        for pattern in CMAKE_FILES:
            for cmake in sorted(folder.rglob(pattern)):
                new = named_paths(cmake, root) - found
                found |= new
                todo += [path for path in new if path.endswith("/")]
    return found | set(READS.get(area, ()))


def affected(paths: list[str], table: dict[str, set[str]]
             ) -> tuple[set[str], str]:
    """Pick the areas a change can reach.

    Args:
        paths: The changed paths.
        table: What each area reads.

    Returns:
        The areas, those another one needs included, and why.
    """
    areas: set[str] = set()
    for path in paths:
        if under(path, IMAGE_TOOLS):
            return set(AREAS), f"{path} is a tool of the image jobs"
        hit = {area for area in AREAS if under(path, table[area])}
        if not hit and not under(path, NO_IMAGE):
            return set(AREAS), f"{path} is in no list"
        areas |= hit
    for area in tuple(areas):
        areas |= set(NEEDS.get(area, ()))
    return areas, f"{len(paths)} path(s) changed"


def git(*args: str) -> str:
    """Run git in the repository.

    Args:
        *args: The git arguments.

    Returns:
        Its output; a failure raises subprocess.CalledProcessError.
    """
    return subprocess.run(("git",) + args, cwd=REPO, capture_output=True,
                          text=True, encoding="utf-8",
                          errors="surrogateescape", check=True).stdout


def changed_paths(head: str) -> list[str] | None:
    """List what a pull request changes.

    Args:
        head: The head commit of the pull request.

    Returns:
        Both sides of every change between the first parent of the merge
        commit HEAD and HEAD; None when HEAD is not the merge of head.
    """
    parents = git("rev-list", "--parents", "-n", "1", "HEAD").split()[1:]
    if len(parents) != 2 or parents[1] != head:
        return None
    # -z: without it git quotes a name with a character outside ASCII.
    out = git("diff", "--name-only", "-z", "--no-renames", "--no-ext-diff",
              parents[0], "HEAD")
    return [path for path in out.split("\0") if path]


def decide(event: str, head: str) -> tuple[set[str], str]:
    """Decide a run.

    Args:
        event: The GitHub event name.
        head: The head commit of a pull request.

    Returns:
        The areas to build, and why.
    """
    if event != "pull_request":
        return set(AREAS), f"event {event or '?'}"
    try:
        paths = changed_paths(head)
    except subprocess.CalledProcessError as error:
        return set(AREAS), f"git failed: {error.stderr.strip()}"
    if paths is None:
        return set(AREAS), "HEAD is not the merge of the pull request's head"
    return affected(paths, {area: reads(area) for area in AREAS})


def join(needs: dict) -> list[str]:
    """Check the jobs a required check waits for.

    Args:
        needs: The `needs` context of the check.

    Returns:
        One line per job that did not end as it has to.
    """
    changes = needs.get("changes", {})
    out = []
    for name, job in sorted(needs.items()):
        result = job.get("result")
        if result == "success":
            continue
        unchanged = (changes.get("outputs") or {}).get(name) == "false"
        if result == "skipped" and name in AREAS and unchanged:
            continue
        out.append(f"{name} ended as {result}")
    if "changes" not in needs:
        out.append("the job changes is not among the needs")
    return out


def build_root(area: str, cache: str) -> str:
    """Read where the repository was for a build.

    A build in the ESP-IDF container names the checkout by its path there.

    Args:
        area: One of AREAS.
        cache: The text of the build's CMakeCache.txt.

    Returns:
        The absolute path of the repository root in the build's files.
    """
    project = "/" + PROJECTS[area][0].rstrip("/")
    home = re.search(r"^CMAKE_HOME_DIRECTORY:INTERNAL=(.*)$", cache, re.M)
    if home is None or not home[1].endswith(project):
        raise SystemExit(f"ci_changes: no build of {project[1:]}")
    return home[1].removesuffix(project)


def named_inputs(words: list[str]) -> list[str]:
    """Collect the header folders and files a compiler command names.

    Args:
        words: The command, one word an entry.

    Returns:
        The folders, with a / at the end, and the files, as written.
    """
    out = []
    for i, word in enumerate(words):
        for option in FOLDER_OPTIONS + FILE_OPTIONS:
            if not word.startswith(option):
                continue
            path = word[len(option):] or "".join(words[i + 1:i + 2])
            out.append(path + "/" if option in FOLDER_OPTIONS else path)
            break
    return out


def upward_includes(files: dict[str, str]) -> list[str]:
    """List the sources with an #include that has ``../``.

    Args:
        files: The text of each file.

    Returns:
        The paths, sorted.
    """
    return sorted(path for path, text in files.items()
                  if UPWARD_INCLUDE.search(text))


def sources() -> dict[str, str]:
    """Read the tracked files an image can be compiled from.

    Returns:
        The text of each file of SOURCE_SUFFIXES under SOURCE_ROOTS.
    """
    return {path: (REPO / path).read_text(encoding="utf-8", errors="replace")
            for path in git("ls-files", "-z", *SOURCE_ROOTS).split("\0")
            if path.endswith(SOURCE_SUFFIXES)}


def uncovered(area: str, commands: list[dict], root: str) -> list[str]:
    """List what a build compiled that the area does not read.

    Args:
        area: One of AREAS.
        commands: The entries of the build's compile_commands.json.
        root: The repository root in the build's files.

    Returns:
        The sources and what named_inputs() gives inside the repository, in
        nothing reads() gives, sorted.
    """
    seen = set()
    for entry in commands:
        folder = entry["directory"]
        words = entry.get("arguments") or shlex.split(entry["command"])
        for path in [entry["file"]] + named_inputs(words):
            slash = "/" if path.endswith("/") else ""
            full = posixpath.normpath(posixpath.join(folder, path))
            if full.startswith(f"{root}/"):
                seen.add(full[len(f"{root}/"):] + slash)
    known = reads(area)
    return sorted(path for path in seen if not under(path, known))


def ignored(path: str) -> bool:
    """Tell whether a path is a build folder or a managed component.

    Args:
        path: A path relative to the repository root.

    Returns:
        True when git tracks nothing at or below it.
    """
    return not git("ls-files", "--", path)


def main(argv: list[str] | None = None) -> int:
    """Run the command line.

    Args:
        argv: The arguments; sys.argv[1:] when None.

    Returns:
        0, or 1 when --join, --covers or --check finds a fault.
    """
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("--event")
    ap.add_argument("--head", default="")
    ap.add_argument("--join", action="store_true")
    ap.add_argument("--check", action="store_true")
    ap.add_argument("--covers", nargs=2, metavar=("AREA", "BUILD_DIR"))
    args = ap.parse_args(argv)
    if args.join:
        faults = join(json.loads(os.environ["NEEDS"]))
        for line in faults:
            print(f"::error::{line}")
        return 1 if faults else 0
    if args.check:
        faults = upward_includes(sources())
        for path in faults:
            print(f"{path}: #include with ../; name the header by its include "
                  f"folder")
        if not faults:
            print("ci_changes: no source of an image includes with ../")
        return 1 if faults else 0
    if args.covers:
        area, build = args.covers
        if area not in AREAS:
            ap.error(f"{area}: want one of {', '.join(AREAS)}")
        commands = json.loads((pathlib.Path(build) / "compile_commands.json")
                              .read_text(encoding="utf-8"))
        root = build_root(area, (pathlib.Path(build) / "CMakeCache.txt")
                          .read_text(encoding="utf-8"))
        faults = [path for path in uncovered(area, commands, root)
                  if not ignored(path)]
        for path in faults:
            print(f"::error::the {area} build reads {path}, and "
                  f"tools/ci_changes.py does not know it")
        if not faults:
            print(f"ci_changes: {area}: {len(commands)} commands covered")
        return 1 if faults else 0
    if args.event is None:
        ap.error("want --event, --join, --covers or --check")
    areas, reason = decide(args.event, args.head)
    for area in AREAS:
        print(f"{area}={'true' if area in areas else 'false'}")
    print(f"ci_changes: {reason}", file=sys.stderr)
    return 0


if __name__ == "__main__":
    sys.exit(main())
