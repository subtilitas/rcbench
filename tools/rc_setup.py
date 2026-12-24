#!/usr/bin/env python3
"""``rc setup`` and ``rc size``.

``setup`` names each tool the checks and builds need and this machine lacks,
with the way to get it.  --install runs the commands that need no
administrator rights, each shown before it runs: Python packages, Doxygen,
cppcheck, the pico-sdk and Playwright's Chromium.  rc calls no sudo and no
winget; those lines are for the reader.  What is no Python package goes to
~/.local/share/rcbench-tools, or to the folder RC_TOOLS names, and rc finds
it there.

``size`` holds the firmware images and web pages that are built in the tree
to the limits CI holds them to: the update slot, the SRAM margin and the
size budget of a page.

SPDX-License-Identifier: MIT
"""

from __future__ import annotations

import pathlib
import re
import sys
import sysconfig

import rc
import rc_ci

SIZE = re.compile(r"python3 tools/(?:image_slot|check_ram)\.py ")


def lacking() -> list[rc.Need]:
    """What a check or a build needs and this machine lacks."""
    found = {need.name: need for need in rc.needs() if not rc.present(need)}
    for image in rc_ci.images().values():
        found.update({need.name: need for need in rc.image_needs(image)})
    return list(found.values())


def takes_packages() -> bool:
    """Whether pip installs into this Python (PEP 668, a marker file)."""
    marker = pathlib.Path(sysconfig.get_path("stdlib"),
                          "EXTERNALLY-MANAGED")
    return sys.prefix != sys.base_prefix or not marker.exists()


def setup(args) -> int:
    """``rc setup``.

    Args:
        args: The command line.

    Returns:
        0 when nothing is missing, 1 when a command failed, 2 when something
        is left to get.
    """
    missing = lacking()
    failed = 0
    for need in missing if args.install else ():
        if not need.install:
            continue
        if "-m pip install" in need.install and not takes_packages():
            print(f"left: {need.name}: the system manages this Python and "
                  "pip refuses to install into it; make an environment with "
                  "python3 -m venv, activate it and run rc again")
            continue
        if tools := [one.name for one in rc.needs() if one.name in (
                "a C compiler", "CMake", "Ninja") and not rc.present(one)
                and "install_cppcheck" in need.install]:
            print(f"left: {need.name}: its build needs "
                  + ", ".join(tools) + " first")
            continue
        for line in need.install.split("\n"):
            print(f"$ {line}", flush=True)
        if rc.run_script(need.install, args.jobs):
            print(f"FAILED  {need.name}")
            failed = 1
    if args.install:
        rc.use_installed()
        missing = lacking()
    rc.print_missing(missing)
    for line in rc.other_releases():
        print(line)
    if not missing:
        print("nothing is missing")
    elif not args.install and any(need.install for need in missing):
        print("./rc setup --install gets "
              + ", ".join(need.name for need in missing if need.install))
    return failed or (2 if missing else 0)


def size_checks() -> list[tuple[str, pathlib.Path]]:
    """The size checks of what is built, each with its folder."""
    out = []
    for image in rc_ci.images().values():
        for line in image.checks:
            folder = "firmware/iomcu/build*" if "*" in line else image.build
            if SIZE.match(line) and any(
                    path.is_dir() for path in rc.REPO.glob(folder)):
                out.append((line, rc.REPO))
    for step in rc_ci.script_steps(rc_ci.load("pages.yml")):
        folder = rc.REPO / step.folder
        if step.script.strip() == "npm run size" and (
                folder / "dist").is_dir():
            out.append((step.script, folder))
    return out


def size(args) -> int:
    """``rc size``.

    Args:
        args: The command line.

    Returns:
        0 when every limit holds, 1 when one does not, 2 when nothing is
        built.
    """
    checks = size_checks()
    if not checks:
        print("rc: nothing is built; rc build IMAGE builds firmware, "
              "npm run build in its folder a page")
        return 2
    status = 0
    for line, folder in checks:
        where = "" if folder == rc.REPO else f"{folder.name}: "
        print(f"-- {where}{line.strip()}", flush=True)
        status |= bool(rc.run_script(line, args.jobs, cwd=folder))
    return status
