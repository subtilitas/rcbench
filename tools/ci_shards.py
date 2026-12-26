#!/usr/bin/env python3
"""The C files clang-tidy and cppcheck read in CI, and their shards.

ci.yml runs each analyser in parallel jobs, the shards, over a part of the
files each.  This tool holds the one list of files an analyser reads and
splits it, so every file is in exactly one shard.

    tools/ci_shards.py files clang-tidy --shard 2/3
    tools/ci_shards.py files cppcheck
    tools/ci_shards.py options
    tools/ci_shards.py pack BUILD_DIR OUT
    tools/ci_shards.py --check

``files`` prints the files of a shard, or all of them without --shard, one a
line.  The files are the tracked C files of shared/, protocols/, test/host/,
the touch injector's core and the rpbb control core.  Left out are the font
tables and the pin drivers of protocols/*/rp2350/, which the cppcheck run
over the firmware reads, and for clang-tidy the files of
NO_COMPILE_COMMAND.

A shard is a function of the list and the file sizes: the files are taken
from the largest to the smallest, and each goes to the shard with the least
work so far.  The work of a file is its size plus the OVERHEAD of the
analyser, in bytes, for the headers it includes.  Files of one name go to
one shard, in the order of the list: cppcheck numbers its records by file
name.

``options`` prints the options and include paths of the cppcheck run over
these files.

``pack`` copies the records cppcheck wrote for the files of its last run
(files.txt in its --cppcheck-build-dir) to OUT, and beside each record x.aN
the summary x.sN: a later run reads there which functions return.  The
records of all shards in one directory are the build directory of a run over
every file: that run reads no file again and does the whole-program checks.

``--check`` fails unless the shards of each matrix in ci.yml hold every file
of the list exactly once, every tracked C file outside firmware/ is either
in the cppcheck list or left out for a reason above, and NO_COMPILE_COMMAND
names tracked files only.

SPDX-License-Identifier: MIT
"""

from __future__ import annotations

import argparse
import pathlib
import re
import shutil
import subprocess
import sys

REPO = pathlib.Path(__file__).resolve().parent.parent
CI_YML = REPO / ".github" / "workflows" / "ci.yml"

# What the analysers read, as folders; every C file below one is read.
ROOTS = ("shared/", "protocols/", "test/host/",
         "testbench/touch-injector/core/", "firmware/rpbb/core/")
# The font tables are data; a pin driver needs the pico-sdk headers.
FONT = "gfx_font"
PIN_DRIVER = "/rp2350/"

# Built by tools/render_ui.py, tools/render_dial.py, tools/render_node.py,
# tools/render_rnode.py and tools/frame_cost.py, not by CMake, so they have
# no compile command for clang-tidy.  The four render tools build all but
# bench_frame.c with -Werror; cppcheck reads all.  test_plane_store_fat.c is
# built with ESP-IDF's FatFs, which the job does not have.
NO_COMPILE_COMMAND = frozenset(f"test/host/{name}.c" for name in (
    "render_screen", "render_files", "render_hitec", "render_esc_wire",
    "render_yge", "render_help", "render_shot", "render_rudder",
    "render_imu", "render_scanner", "render_about", "render_printer",
    "render_dial", "render_node", "render_bnode", "render_upd_wiz",
    "render_outputs", "render_servo_label", "render_iomcu", "bench_frame",
    "test_plane_store_fat"))

ANALYSERS = ("clang-tidy", "cppcheck")
# The job of ci.yml that runs the shards of each.
JOBS = {"clang-tidy": "clang-tidy", "cppcheck": "cppcheck-shared"}

# The bytes of source an empty file costs as much as.  Measured over 69 files:
# clang-tidy takes 0.22s a kB and nothing for a file as such, cppcheck 0.10s a
# kB and 3.4s a file.
OVERHEAD = {"clang-tidy": 0, "cppcheck": 35000}

# The options of the cppcheck run, before the include paths.
CPPCHECK_OPTIONS = (
    "--error-exitcode=1 --std=c11 --quiet",
    "--enable=warning,style,performance,portability",
    "--inline-suppr --suppressions-list=.cppcheck-suppress",
    "--check-level=exhaustive -Itest/host -Ifirmware/iomcu/include",
)
CPPCHECK_LAST = (
    "-Itestbench/touch-injector/core/include",
    "-Ifirmware/rpbb/core",
    "-Ifirmware/rpbb/include",
)


def tracked() -> list[str]:
    """List the files git tracks.

    Returns:
        The paths relative to the repository root, sorted.
    """
    out = subprocess.run(["git", "ls-files", "-z"], cwd=REPO, check=True,
                         capture_output=True, text=True).stdout
    return sorted(path for path in out.split("\0") if path)


def is_read(path: str, analyser: str) -> bool:
    """Tell whether an analyser reads a file.

    Args:
        path: A path relative to the repository root.
        analyser: One of ANALYSERS.

    Returns:
        True for a C file below one of ROOTS that is not left out.
    """
    if not path.endswith(".c") or not path.startswith(ROOTS):
        return False
    if FONT in path or PIN_DRIVER in path:
        return False
    return analyser != "clang-tidy" or path not in NO_COMPILE_COMMAND


def split(sizes: dict[str, int], count: int, overhead: int = 0
          ) -> list[list[str]]:
    """Split files into shards of about the same work.

    Args:
        sizes: The size in bytes of each file.
        count: The number of shards.
        overhead: The bytes each file counts on top of its size.

    Returns:
        The files of each shard, sorted; every file is in exactly one.
    """
    groups: dict[str, list[str]] = {}
    for path in sorted(sizes):
        groups.setdefault(path.rsplit("/", 1)[-1], []).append(path)
    work = {name: sum(sizes[path] + overhead for path in paths)
            for name, paths in groups.items()}
    shards: list[list[str]] = [[] for _ in range(count)]
    load = [0] * count
    for name in sorted(groups, key=lambda n: (-work[n], n)):
        least = load.index(min(load))
        shards[least] += groups[name]
        load[least] += work[name]
    return [sorted(shard) for shard in shards]


def files(analyser: str, index: int = 1, count: int = 1) -> list[str]:
    """List the files of one shard of an analyser.

    Args:
        analyser: One of ANALYSERS.
        index: The shard, from 1.
        count: The number of shards.

    Returns:
        The files, sorted.
    """
    sizes = {path: (REPO / path).stat().st_size for path in tracked()
             if is_read(path, analyser)}
    return split(sizes, count, OVERHEAD[analyser])[index - 1]


def parse_shard(text: str) -> tuple[int, int]:
    """Read a shard argument.

    Args:
        text: ``I/N`` with 1 <= I <= N.

    Returns:
        I and N.
    """
    m = re.fullmatch(r"(\d+)/(\d+)", text)
    if not m or not 1 <= int(m[1]) <= int(m[2]):
        raise argparse.ArgumentTypeError(f"{text}: want I/N, 1 <= I <= N")
    return int(m[1]), int(m[2])


def cppcheck_options() -> list[str]:
    """Collect the options and include paths of the cppcheck run.

    Returns:
        One or more options a line.  Every folder of include/ with a
        header in shared/ and protocols/ is an include path, then every
        folder with a private header of a module of shared/ that has them
        in subfolders.  A flat module needs none: its files lie beside
        them, and two modules can have a private header of one name.
    """
    paths = tracked()
    out = list(CPPCHECK_OPTIONS)
    for root in ("shared/", "protocols/"):
        out += sorted({"-I" + path.rsplit("/", 1)[0] for path in paths
                       if path.startswith(root) and "/include/" in path})
    private = {path.rsplit("/", 1)[0] for path in paths
               if path.startswith("shared/") and path.endswith(".h")
               and "/include/" not in path}
    deep = {"/".join(folder.split("/")[:2]) for folder in private
            if folder.count("/") > 1}
    out += sorted(f"-I{folder}" for folder in private
                  if "/".join(folder.split("/")[:2]) in deep)
    return out + list(CPPCHECK_LAST)


def pack(build: pathlib.Path, out: pathlib.Path) -> int:
    """Copy the records of cppcheck's last run in a build directory.

    A build directory restored from an earlier run holds the records of
    every file, the stale ones of the other shards included; files.txt
    names those of the last run.

    Args:
        build: The --cppcheck-build-dir of the run.
        out: The folder to copy to; made when missing.

    Returns:
        The number of records.
    """
    names = [line.split(":", 1)[0] for line in
             (build / "files.txt").read_text(encoding="utf-8").splitlines()]
    out.mkdir(parents=True, exist_ok=True)
    for name in names:
        shutil.copy2(build / name, out / name)
        stem, _, number = name.rpartition(".a")
        summary = f"{stem}.s{number}"
        # A file without a function has none.
        if (build / summary).is_file():
            shutil.copy2(build / summary, out / summary)
    return len(names)


def matrix(ci_text: str, job: str) -> list[str]:
    """Read the shards a job of ci.yml runs.

    Args:
        ci_text: The text of ci.yml.
        job: The job's id.

    Returns:
        The entries of its `shard:` list, for example 1/3, 2/3 and 3/3.
    """
    body = re.search(rf"^  {re.escape(job)}:\n(.*?)(?=^  [a-z][\w-]*:\n|\Z)",
                     ci_text, re.M | re.S)
    shards = body and re.search(r"^        shard: \[([^\]]*)\]$", body[1],
                                re.M)
    return [entry.strip(" '\"") for entry in shards[1].split(",")] \
        if shards else []


def problems(ci_text: str, paths: list[str]) -> list[str]:
    """Hold the shards of ci.yml to the files.

    Args:
        ci_text: The text of ci.yml.
        paths: The tracked files.

    Returns:
        One line per fault.
    """
    out = []
    for analyser, job in JOBS.items():
        want = [path for path in paths if is_read(path, analyser)]
        got: list[str] = []
        shards = matrix(ci_text, job)
        if not shards:
            out.append(f"ci.yml: job {job} has no shard list")
            continue
        for shard in shards:
            try:
                got += files(analyser, *parse_shard(shard))
            except argparse.ArgumentTypeError as error:
                out.append(f"ci.yml: job {job}: shard {error}")
        out += [f"{analyser}: {path} is in {got.count(path)} shards"
                for path in want if got.count(path) != 1]
        out += [f"{analyser}: {path} is in a shard and not in the list"
                for path in sorted(set(got) - set(want))]
    out += [f"{path}: no analyser reads it; add its folder to ROOTS"
            for path in paths
            if path.endswith(".c") and not path.startswith("firmware/")
            and FONT not in path and PIN_DRIVER not in path
            and not path.startswith("testbench/touch-injector/rp2350/")
            and not path.startswith("third_party/")
            and not is_read(path, "cppcheck")]
    out += [f"NO_COMPILE_COMMAND: {path} is not in the tree"
            for path in sorted(NO_COMPILE_COMMAND - set(paths))]
    return out


def main(argv: list[str] | None = None) -> int:
    """Run the command line.

    Args:
        argv: The arguments; sys.argv[1:] when None.

    Returns:
        0, or 1 when --check finds a fault.
    """
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("--check", action="store_true")
    sub = ap.add_subparsers(dest="command")
    lister = sub.add_parser("files")
    lister.add_argument("analyser", choices=ANALYSERS)
    lister.add_argument("--shard", type=parse_shard, default=(1, 1),
                        metavar="I/N")
    sub.add_parser("options")
    packer = sub.add_parser("pack")
    packer.add_argument("build", type=pathlib.Path)
    packer.add_argument("out", type=pathlib.Path)
    args = ap.parse_args(argv)
    if args.check:
        found = problems(CI_YML.read_text(encoding="utf-8"), tracked())
        for line in found:
            print(line)
        if not found:
            print("ci_shards: every file is in exactly one shard")
        return 1 if found else 0
    if args.command == "files":
        print("\n".join(files(args.analyser, *args.shard)))
    elif args.command == "options":
        print("\n".join(cppcheck_options()))
    elif args.command == "pack":
        print(f"ci_shards: {pack(args.build, args.out)} records")
    else:
        ap.error("want files, options, pack or --check")
    return 0


if __name__ == "__main__":
    sys.exit(main())
