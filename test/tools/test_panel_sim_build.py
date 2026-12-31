"""The panel in the browser: its build, its test and the runs that build it.

web/panel-sim/build.sh names the C files the page is built from beside the
screens' own.  A pull request that changes only one of them has web work when
the file is in a path list of tools/pages_changes.py, and the host suite
test_panel_sim runs the same files as the page does.

SPDX-License-Identifier: MIT
"""

import json
import pathlib
import re

import pages_changes as pc
import ui_sources

REPO = pathlib.Path(__file__).resolve().parent.parent.parent
FOLDER = REPO / "web" / "panel-sim"
BUILD = (FOLDER / "build.sh").read_text(encoding="utf-8")
# The panel's own C sources: main builds the page again when they change, and
# a pull request compiles them in ci.yml.
PRODUCT = ("shared/", "protocols/", "firmware/iomcu/")


def listed(path):
    """Tell whether a change of a file builds the page."""
    return path.startswith(PRODUCT) or pc.matches(
        path, pc.FULL_PATHS + pc.PART_PATHS)


def extra_sources():
    """The files build.sh adds to the screens' own."""
    block = re.search(r"^SOURCES\+=\(\n(.*?)^\)", BUILD, re.M | re.S)
    return block.group(1).split()


def test_every_source_exists_and_builds_the_page_when_it_changes():
    """A file in no list would change the page and not be built."""
    paths = extra_sources() + ui_sources.SOURCES
    assert [p for p in paths if not (REPO / p).is_file()] == []
    assert [p for p in paths if not listed(p)] == []
    assert len(paths) == len(set(paths))


def test_every_header_of_the_host_suite_it_reads_is_listed():
    """The example's card and node come from headers of test/host."""
    host = REPO / "test" / "host"
    queue = [p for p in extra_sources() if not p.startswith(PRODUCT)]
    seen = set()
    while queue:
        path = queue.pop()
        text = (REPO / path).read_text(encoding="utf-8")
        for name in re.findall(r'^#include "(\w+\.h)"', text, re.M):
            place = f"test/host/{name}"
            if (host / name).is_file() and place not in seen:
                seen.add(place)
                queue.append(place)
    assert "test/host/srvn_push.h" in seen
    assert [p for p in sorted(seen) if not listed(p)] == []


def test_the_page_and_its_host_suite_run_every_file_of_the_folder():
    """A new sim_*.c is compiled for both."""
    files = {p.name for p in FOLDER.glob("*.c")}
    assert {pathlib.PurePosixPath(p).name for p in extra_sources()
            if p.startswith("web/panel-sim/")} == files
    cmake = (REPO / "test" / "host" / "CMakeLists.txt").read_text(
        encoding="utf-8")
    assert set(re.findall(r'"\$\{PANEL_SIM\}/(\w+\.c)"', cmake)) == files


def test_every_exported_function_is_declared():
    """build.sh keeps what sim_main.h names for the page, and no other."""
    names = re.search(r"-sEXPORTED_FUNCTIONS=(\S+)", BUILD).group(1)
    header = (FOLDER / "sim_main.h").read_text(encoding="utf-8")
    declared = re.findall(r"^[\w ]+[ *](sim_\w+)\(", header, re.M)
    assert sorted(n.removeprefix("_") for n in names.split(",")) == \
        sorted(declared)


def test_the_browser_test_runs_the_playwright_of_the_other_pages():
    """One Chromium serves every browser test of a machine."""
    def dev(folder):
        text = (folder / "package.json").read_text(encoding="utf-8")
        return json.loads(text)["devDependencies"]
    mine = dev(FOLDER)
    theirs = dev(REPO / "flasher")
    assert mine == {name: theirs[name] for name in mine}
