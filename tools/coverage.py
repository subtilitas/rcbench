#!/usr/bin/env python3
"""Measure the host tests' coverage, enforce the floors, hold the README.

The pure-C core under shared/, the protocol cores under protocols/ and the
node firmware's files with a host test build and run on the host.  This
script builds the suite with gcov instrumentation, runs it, and holds the
result to the floors and to the figure between the ``coverage:start`` and
``coverage:end`` markers in README.md and README-de.md.  The README badge
comes from Codecov, which measures the same build in CI (continuous
integration).

    python3 tools/coverage.py            # measure, write the README figure
    python3 tools/coverage.py --check    # fail on the floors and the figure
    python3 tools/coverage.py --json coverage.json --table coverage.md
    python3 tools/coverage.py --from-json coverage.json

``--check`` is what CI runs, on a pull request and on main alike.  The
READMEs state the total in whole percent.  The figure fails when it is more
than README_TOLERANCE from the measurement or when the text around it is not
the one this script writes; a smaller difference passes.  The floors and the
completeness rules have no tolerance: they compare the measured numbers.
A slow fall over many changes therefore shows: each percentage point below
the stated figure fails the check until a commit lowers the figure in both
READMEs, and the floors end it.

The table per file is not in the tree.  ``--table`` writes it as Markdown and
``--json`` writes the raw numbers; CI puts both into the ``coverage``
artifact and the table into the job summary.  gcov counts the lines of a file
by the rules of its GCC release, so another release gives other numbers.
``--from-json`` takes the numbers of a CI run without building or measuring
anything.

A line with a condition counts as covered when it ran once.  For the files of
BRANCH_FLOORS the branches are held as well: the share of gcov's branches a
test took, each side of each part of a condition.  They are the files of
shared/safety and shared/outputs and the C files that take input from
outside (security_parsers.py, parser_files()).  Each group has a floor for
its total and one for each file; BRANCH_LOW holds the files below their
group's, each at a floor of its own.  A file under a floor is named with its
value.

Every C file under shared/ and protocols/ has to be in the measurement,
except a module's rp2350/ folder: a pin driver is compiled by the
IOmcu build only.  The CMakeLists.txt of its module names it
(module_sources.py): it is in TRACKED and has counters, or is in DATA_ONLY
and holds no function.  A file no CMakeLists.txt names, a file the suite does
not compile, a TRACKED file no test links (it has no counters, and is
measured at 0%), and a DATA_ONLY file that holds a function each fail the
run.

The nodes' firmware (firmware/node/main, firmware/nodecore, firmware/devota)
and the rpbb control core (firmware/rpbb/core) are measured too, less the
files NO_HOST_TEST names.  Several suites compile a node file, each as an
object of its own: a line counts as covered when one of them runs it.  A new
file is in the measurement at once, and fails the run until a suite compiles
it or NO_HOST_TEST names it; a file NO_HOST_TEST names and a suite compiles
fails the run as well.

SPDX-License-Identifier: MIT
"""

from __future__ import annotations

import argparse
import json
import pathlib
import re
import shutil
import subprocess
import sys

import module_sources
import security_parsers

REPO = pathlib.Path(__file__).resolve().parent.parent
TEST_DIR = REPO / "test" / "host"
BUILD_DIR = TEST_DIR / "build"
SHARED = REPO / "shared"
PROTOCOLS = REPO / "protocols"
# The folder of a protocol module that holds its pin driver.
PIN_DRIVER = module_sources.PIN_DRIVER
# The firmware folders in the measurement: every file less NO_HOST_TEST's.
FIRMWARE_DIRS = ("firmware/node/main", "firmware/nodecore",
                 "firmware/devota", "firmware/rpbb/core")
READMES = {"en": REPO / "README.md", "de": REPO / "README-de.md"}

# The README figure stands between these.  This tool is the offline gate (the
# floors below) and the per-file breakdown; Codecov reports the same
# measurement in CI.
START = "<!-- coverage:start -->"
END = "<!-- coverage:end -->"

# Sources that hold data and no function.  gcov has no line to count and makes
# no counter, so there is nothing to measure.
DATA_ONLY = {
    "protocols/escwire/ew_map_s.c",
    "protocols/escwire/ew_map_bj.c",
    "protocols/escwire/ew_map_am.c",
    "protocols/escwire/ew_map_e32.c",
    # The LA's pin tables of the three IOmcu boards.
    "protocols/la/la_board.c",
    # The ABOUT screen's table and notices, written by tools/gen_licenses.py.
    "shared/ui/setup/about_gen.c",
    # Glyph bitmaps written by tools/gen_font.py.
    "shared/gfx/gfx_font8x16.c",
    "shared/gfx/gfx_font16x28.c",
    "shared/gfx/gfx_font_num24x30.c",
    "shared/gfx/gfx_font10x20.c",
    "shared/gfx/gfx_font12x24.c",
    "shared/gfx/gfx_font6x12.c",
    "shared/gfx/gfx_font20x36.c",
    "shared/gfx/gfx_font_num32x44.c",
    # The scanner's setup code written by tools/gen_scanner_codes.py.
    "shared/scanner/scanner_codes.c",
    # The LED strip's colour ramp written by tools/gen_ledstrip_ramp.py.
    "shared/ledstrip/ledstrip_ramp.c",
    # The Dial's ring tables written by tools/gen_dial_rings.py.
    "shared/dial/dial_rings.c",
    # The cats' drawings written by tools/gen_cats.py.
    "shared/ui/frame/ui_cats_art.c",
    # The ESC profile tables written by tools/gen_esc_profiles.py.
    "shared/esc/esc_profiles_gen.c",
    # The built-in printer files written by tools/gen_printer_builtin.py.
    "protocols/prnengine/prn_builtin_gen.c",
    # The servo node's pin catalogue and role table.
    "shared/outputs/out_board_rsn.c",
    # The rsn9 carrier's pin catalogue and role table.
    "shared/outputs/out_board_rsn9.c",
    # The Wi-Fi page's file manager as C strings, by tools/gen_web_blob.py.
    "shared/webaccess/wa_web_blob.c",
    # The settings' schema, one row per setting.
    "shared/settings/settings_schema.c",
}

# Files under FIRMWARE_DIRS no suite compiles: ESP-IDF's tasks, drivers and
# Bluetooth LE (Low Energy), without a stand-in in test/host.
NO_HOST_TEST = {
    "firmware/devota/devota.c",
    "firmware/nodecore/ble/nc_ble.c",
    "firmware/nodecore/lcd/gc9a01.c",
    "firmware/nodecore/lcd/ili9341.c",
    "firmware/nodecore/lcd/nc_lcd.c",
    "firmware/nodecore/lcd/st7789.c",
    "firmware/nodecore/lcd/st77916.c",
    "firmware/nodecore/store/nc_console.c",
    "firmware/nodecore/store/nc_nvs.c",
    "firmware/node/main/sensor/node_ang.c",
    "firmware/node/main/sensor/node_ang_bus.c",
    "firmware/node/main/sensor/node_b345.c",
    "firmware/node/main/sensor/node_bal.c",
    "firmware/node/main/common/node_bat.c",
    "firmware/node/main/common/node_console.c",
    "firmware/node/main/screen/node_disp.c",
    "firmware/node/main/board/node_lcd.c",
    "firmware/node/main/board/node_led.c",
    "firmware/node/main/common/node_main.c",
    "firmware/node/main/sensor/node_pwr.c",
    "firmware/node/main/screen/node_rdisp.c",
    "firmware/node/main/common/node_set.c",
    "firmware/node/main/servo_ble/node_srv_bsec.c",
    "firmware/node/main/servo_ble/node_srv_chan.c",
    "firmware/node/main/servo_screen/node_srv_disp.c",
    "firmware/node/main/servo/node_srv_hb.c",
    "firmware/node/main/servo/node_srv_link.c",
    "firmware/node/main/servo/node_srv_stallq.c",
    "firmware/node/main/servo_ble/node_srv_stream.c",
    "firmware/node/main/servo_ble/node_srv_subq.c",
    "firmware/node/main/board/node_strip_rmt.c",
    "firmware/node/main/board/node_ws169.c",
    "firmware/node/main/board/node_ws185.c",
    "firmware/node/main/board/node_ws185_pwr.c",
}


def firmware_sources(root: pathlib.Path = REPO) -> list[str]:
    """List every C file under FIRMWARE_DIRS, as repo paths, sorted."""
    return sorted(p.relative_to(root).as_posix() for top in FIRMWARE_DIRS
                  for p in (root / top).rglob("*.c"))


# Files the host suite is expected to cover, in the order of the table: every
# file the CMake files of shared/ and protocols/ name but the pin drivers and
# DATA_ONLY, then FIRMWARE_DIRS' but NO_HOST_TEST.  A new file is one entry
# in its module's CMakeLists.txt.
TRACKED = [path for path in module_sources.host_sources()
           if path not in DATA_ONLY]
TRACKED += [path for path in firmware_sources() if path not in NO_HOST_TEST]

# Below this, CI fails.  Raise it when the suite gets better; never lower it
# to make a red build go green.
MIN_TOTAL_COVERAGE = 94.0

# No single file may fall far below the whole: a healthy total can hide a file
# that is barely tested, so each tracked file carries its own floor.  It is
# lower than the total because its purpose is to catch a hole, not to demand
# every file match the best.  Raise it as the suite improves.
MIN_FILE_COVERAGE = 85.0

# The floors of the branches, in percent, by group of files: (the group's
# total, each file).  They stand just under what the suite takes on GCC 15.2,
# CI's compiler.  Raise them as the suite improves.
BRANCH_FLOORS: dict[str, tuple[float, float]] = {
    "shared/safety": (95.0, 87.0),
    "shared/outputs": (93.5, 80.0),
    "parsers": (91.0, 80.0),
}

# The files below their group's floor for a file, each with its own.  Take a
# file out when its branches pass the group's; no new file goes in.
BRANCH_LOW: dict[str, float] = {
    "protocols/la/la_con.c": 77.0,
    "shared/bench/yge_prog_file.c": 75.5,
    "shared/esc/esc_json.c": 65.0,
    "shared/outputs/la_page_run.c": 77.5,
    "shared/ui/prog_esc/yge_panel.c": 74.0,
    "shared/ui/prog_servo/kst_panel_run.c": 79.0,
}

# How far the whole percent in the READMEs may be from the measured total, in
# percentage points.  The figure is rounded to the nearest percent, so a figure
# just written stays valid for a move of at least half a point either way.
README_TOLERANCE = 1.0

# Parallel jobs of the build and of ctest.  The test programs add to shared
# .gcda files; libgcov locks each file while it merges its counts.
JOBS = "4"

# The lines shown of a failed command's output: ctest names the failed tests
# in its last ones.
FAIL_LINES = 60

LINES_RE = re.compile(r"Lines executed:([0-9.]+)% of (\d+)")
TAKEN_RE = re.compile(r"Taken at least once:([0-9.]+)% of (\d+)")


def run(cmd: list[str], **kw) -> subprocess.CompletedProcess:
    """Run @p cmd, capture its output and raise when it fails.

    The end of a failed command's output goes to stderr first: without it
    the log of the CI job names no failed test.

    Returns:
        The finished process, with its output captured.
    """
    done = subprocess.run(cmd, check=False, cwd=kw.pop("cwd", REPO),
                          capture_output=True, text=True, **kw)
    if done.returncode != 0:
        text = (done.stdout or "") + (done.stderr or "")
        print("\n".join(text.splitlines()[-FAIL_LINES:]), file=sys.stderr)
        done.check_returncode()
    return done


def require(tool: str) -> str:
    """The path of @p tool on PATH; exits when it is missing."""
    path = shutil.which(tool)
    if not path:
        sys.exit(f"required tool not found on PATH: {tool}")
    return path


def build_and_run() -> None:
    """Build the suite with coverage instrumentation and run ctest."""
    require("cmake")
    require("gcov")
    if BUILD_DIR.exists():
        shutil.rmtree(BUILD_DIR)
    run(["cmake", "-S", str(TEST_DIR), "-B", str(BUILD_DIR),
         "-DENABLE_COVERAGE=ON", "-DCMAKE_BUILD_TYPE=Debug"])
    run(["cmake", "--build", str(BUILD_DIR), "-j", JOBS])
    run(["ctest", "-j", JOBS, "--output-on-failure"], cwd=BUILD_DIR)


def library_sources() -> list[str]:
    """Every C file under shared/ and every protocol core's C file.

    The protocol cores are under protocols/; the paths are spelled as TRACKED
    spells them.

    Returns:
        The paths of the C files, sorted.
    """
    cores = [p for p in PROTOCOLS.rglob("*.c")
             if PIN_DRIVER not in p.relative_to(PROTOCOLS).parts]
    return sorted(p.relative_to(REPO).as_posix()
                  for p in [*SHARED.rglob("*.c"), *cores])


def build_files(suffix: str) -> dict[str, list[pathlib.Path]]:
    """Source basename -> its .gcno or .gcda files in the build.

    CMake mangles object paths, so a file is found by basename; only the
    libraries and the files under FIRMWARE_DIRS are instrumented, so a test
    file has neither.  A library's file has one; a firmware file has one in
    each suite that compiles it.

    Returns:
        The paths of the files for each source basename; a firmware file has
        one path for each suite that compiles it.
    """
    found: dict[str, list[pathlib.Path]] = {}
    for path in sorted(BUILD_DIR.rglob("*" + suffix)):
        found.setdefault(path.name[: -len(suffix)], []).append(path)
    return found


def holds_code(gcno: pathlib.Path) -> bool:
    """Whether the translation unit behind @p gcno has a function."""
    proc = subprocess.run(["gcov", "-n", gcno.name], cwd=gcno.parent,
                          capture_output=True, text=True)
    return LINES_RE.search(proc.stdout) is not None


def completeness(sources: list[str], tracked: list[str],
                 data_only: set[str], compiled: set[str],
                 counted: set[str], with_code: set[str],
                 no_test: frozenset[str] | set[str] = frozenset()
                 ) -> list[str]:
    """What keeps the measurement from covering every source.

    One line per problem.  @p compiled, @p counted and @p with_code are
    basenames: the sources with a .gcno, with a .gcda, and the DATA_ONLY ones
    whose .gcno holds a function.  @p no_test holds the paths NO_HOST_TEST
    names; @p sources holds them too.

    measure() looks only at TRACKED, so a file missing from it is absent
    from the total and from the floors.

    Returns:
        One line for each problem; empty when the measurement covers every
        source.
    """
    problems = []
    names = [pathlib.Path(rel).name for rel in sources]
    for name in sorted({n for n in names if names.count(n) > 1}):
        problems.append(f"two sources in the measurement are named {name}; "
                        "the build's counters are found by that name")
    for rel in sorted(set(tracked) & data_only):
        problems.append(f"{rel} is in TRACKED and in DATA_ONLY")
    for rel in sorted((set(tracked) | data_only | no_test) - set(sources)):
        problems.append(f"{rel} is listed in tools/coverage.py and is not "
                        "in the tree")
    for rel in sources:
        name = pathlib.Path(rel).name
        if rel in no_test:
            if name in compiled:
                problems.append(f"{rel} is in NO_HOST_TEST and a suite "
                                "compiles it; take it out of the list")
        elif rel not in tracked and rel not in data_only:
            problems.append(
                f"{rel} is in no CMakeLists.txt of its module, so it is not "
                "compiled and counts towards neither the total nor a floor")
        elif name not in compiled:
            hint = (" (without a host test it belongs in NO_HOST_TEST)"
                    if rel.startswith(FIRMWARE_DIRS) else "")
            problems.append(f"{rel} is not compiled into the host suite: "
                            f"the build has no .gcno for it{hint}")
        elif rel in data_only and name in with_code:
            problems.append(f"{rel} is in DATA_ONLY and holds a function; "
                            "move it to TRACKED")
        elif rel in tracked and name not in counted:
            problems.append(f"{rel} has no counters: no test links code "
                            "from it, and it is measured at 0%")
    return problems


def merge_lines(reports: list[dict], src: pathlib.Path) -> dict[int, int]:
    """Add up the line counts of @p src over the objects that hold it.

    Args:
        reports: Gcov's JSON report of each object.
        src: The source file.

    Returns:
        How often each line ran, by line number, over every line one of the
        objects has code on.
    """
    counts: dict[int, int] = {}
    for report in reports:
        here = pathlib.Path(report["current_working_directory"])
        for entry in report["files"]:
            if (here / entry["file"]).resolve() != src.resolve():
                continue
            for line in entry["lines"]:
                number = line["line_number"]
                counts[number] = counts.get(number, 0) + line["count"]
    return counts


def measure_merged(objects: list[pathlib.Path], src: pathlib.Path
                   ) -> dict[str, float]:
    """The coverage of @p src over every object compiled from it."""
    reports = []
    for path in objects:
        proc = subprocess.run(["gcov", "--json-format", "--stdout",
                               path.name], cwd=path.parent,
                              capture_output=True, text=True)
        reports += [json.loads(line) for line in proc.stdout.splitlines()
                    if line.startswith("{")]
    counts = merge_lines(reports, src)
    if not counts:
        sys.exit(f"gcov produced no data for {src}")
    covered = sum(1 for count in counts.values() if count > 0)
    return {"percent": round(100.0 * covered / len(counts), 2),
            "lines": len(counts), "covered": covered}


def branch_groups() -> dict[str, list[str]]:
    """The files of TRACKED each group of BRANCH_FLOORS holds.

    Returns:
        {group: repo paths}; a file is in the first group that takes it.
    """
    parsers = set(security_parsers.parser_files())
    groups: dict[str, list[str]] = {name: [] for name in BRANCH_FLOORS}
    for rel in TRACKED:
        folder = "/".join(rel.split("/")[:2])
        if folder in groups:
            groups[folder].append(rel)
        elif rel in parsers:
            groups["parsers"].append(rel)
    return groups


def branch_numbers(text: str) -> dict[str, float]:
    """The branches in gcov's summary of one file.

    Args:
        text: What `gcov -b` prints of the file.

    Returns:
        The branches and the taken ones, as {"branches", "taken"}; both 0 for
        a file without a condition.
    """
    m = TAKEN_RE.search(text)
    if m is None:
        return {"branches": 0, "taken": 0}
    total = int(m.group(2))
    return {"branches": total,
            "taken": round(total * float(m.group(1)) / 100.0)}


def branch_problems(results: dict[str, dict[str, float]],
                    groups: dict[str, list[str]]) -> list[str]:
    """Hold the branches of every group to its floors.

    Args:
        results: The measurement, by file.
        groups: What branch_groups() gives.

    Returns:
        One line per group and per file under its floor, with the value; per
        file without branch figures; per BRANCH_LOW entry of no group.
    """
    out = []
    for name, files in groups.items():
        total_floor, file_floor = BRANCH_FLOORS[name]
        total = taken = 0
        for rel in files:
            r = results.get(rel, {})
            if "branches" not in r:
                out.append(f"{rel} has no branch figures in the numbers")
                continue
            total += int(r["branches"])
            taken += int(r["taken"])
            floor = BRANCH_LOW.get(rel, file_floor)
            if r["branches"] and 100.0 * r["taken"] / r["branches"] < floor:
                out.append(
                    f"{rel} takes {100.0 * r['taken'] / r['branches']:.1f}% "
                    f"of its {int(r['branches'])} branches, below its floor "
                    f"of {floor:.1f}%")
        if total and 100.0 * taken / total < total_floor:
            out.append(f"{name}: {100.0 * taken / total:.2f}% of {total} "
                       f"branches in {len(files)} files are taken, below the "
                       f"floor of {total_floor:.1f}%")
    known = {rel for files in groups.values() for rel in files}
    out += [f"BRANCH_LOW in tools/coverage.py names {rel}, which is in no "
            "group of BRANCH_FLOORS"
            for rel in sorted(set(BRANCH_LOW) - known)]
    return out


def measure() -> dict[str, dict[str, float]]:
    """Coverage per tracked file: {path: {lines, covered, percent}}.

    A file of BRANCH_FLOORS has its branches as well: {branches, taken}.

    Returns:
        Each tracked file with its lines, its covered lines and its percent,
        and for a file of BRANCH_FLOORS its branches and the taken ones.
    """
    branched = {rel for files in branch_groups().values() for rel in files}
    results: dict[str, dict[str, float]] = {}
    notes, data = build_files(".gcno"), build_files(".gcda")

    for rel in TRACKED:
        src = REPO / rel
        # A source no test links has no .gcda; its .gcno alone gives the
        # line count, none of them run.
        objects = data.get(src.name) or notes.get(src.name)
        if not objects:
            sys.exit(f"no {src.name}.gcno under {BUILD_DIR}; "
                     "was the suite built and run?")
        if rel.startswith(FIRMWARE_DIRS):
            results[rel] = measure_merged(objects, src)
            continue
        gcda = objects[0]
        proc = subprocess.run(
            ["gcov", *(["-b"] if rel in branched else []), gcda.name],
            cwd=gcda.parent, capture_output=True, text=True,
        )
        # gcov prints one "File '...'" / "Lines executed:..." pair per source
        # it touched; pick out the requested one.
        blocks = proc.stdout.split("File '")
        for block in blocks[1:]:
            name, _, rest = block.partition("'")
            if pathlib.Path(name).resolve() != src.resolve():
                continue
            m = LINES_RE.search(rest)
            if not m:
                continue
            pct = float(m.group(1))
            total = int(m.group(2))
            results[rel] = {
                "percent": pct,
                "lines": total,
                "covered": round(total * pct / 100.0),
            }
            if rel in branched:
                results[rel].update(branch_numbers(rest))
            break
        else:
            sys.exit(f"gcov produced no data for {rel}\n"
                     f"{proc.stdout}\n{proc.stderr}")

    return results


def tracked_mismatch(results: dict[str, dict[str, float]]) -> list[str]:
    """Name the files the raw numbers and the TRACKED list disagree on.

    Args:
        results: The "files" object of a coverage JSON file.

    Returns:
        One message per file in one and not in the other; empty when the
        numbers cover exactly TRACKED.
    """
    out = [f"{rel} is in TRACKED and not in the numbers"
           for rel in TRACKED if rel not in results]
    out += [f"{rel} is in the numbers and not in TRACKED"
            for rel in results if rel not in TRACKED]
    return out


def total_percent(results: dict[str, dict[str, float]]) -> float:
    """The covered share of every line in @p results, in percent."""
    lines = sum(int(r["lines"]) for r in results.values())
    covered = sum(int(r["covered"]) for r in results.values())
    return (100.0 * covered / lines) if lines else 0.0


def branch_rows(results: dict[str, dict[str, float]]) -> list[str]:
    """The table rows of the groups of BRANCH_FLOORS.

    Args:
        results: The measurement, by file.

    Returns:
        One Markdown row for each group: its branches, the share taken and
        the floors.
    """
    rows = []
    for name, files in branch_groups().items():
        total = sum(int(results[f].get("branches", 0)) for f in files)
        taken = sum(int(results[f].get("taken", 0)) for f in files)
        floor, file_floor = BRANCH_FLOORS[name]
        rows.append(f"| {name} | {len(files)} | {total} | "
                    f"{100.0 * taken / total if total else 0.0:.1f}% | "
                    f"{floor:.1f}% | {file_floor:.1f}% |")
    return rows


def render(results: dict[str, dict[str, float]]) -> str:
    """The Markdown table of @p results, the total first."""
    rows = ["## Host suite line coverage",
            "",
            f"Floors: {MIN_TOTAL_COVERAGE:.0f}% in total, "
            f"{MIN_FILE_COVERAGE:.0f}% in every file.",
            "",
            "| Branches of | Files | Branches | Taken | Floor | "
            "Floor of a file |",
            "| --- | ---: | ---: | ---: | ---: | ---: |",
            *branch_rows(results),
            "",
            "| File | Lines | Covered | Coverage | Branches | Taken |",
            "| --- | ---: | ---: | ---: | ---: | ---: |",
            "| **total** | **%d** | **%d** | **%.1f%%** | | |"
            % (sum(int(r["lines"]) for r in results.values()),
               sum(int(r["covered"]) for r in results.values()),
               total_percent(results))]
    for rel in TRACKED:
        r = results[rel]
        branches = (f" {int(r['branches'])} | "
                    f"{100.0 * r['taken'] / r['branches']:.1f}% |"
                    if r.get("branches") else " | |")
        rows.append("| `%s` | %d | %d | %.1f%% |"
                    % (rel, int(r["lines"]), int(r["covered"]), r["percent"])
                    + branches)
    return "\n".join(rows) + "\n"


def render_readme(percent: int, lang: str) -> str:
    """The text the README of @p lang carries for @p percent.

    The figure, the two floors and where the table per file is.

    Returns:
        The text to set between the markers.
    """
    if lang == "de":
        text = ("Zeilenabdeckung von `shared/`, `protocols/` und den "
                "Dateien der Modul- und der rpbb-Firmware mit Host-Test durch "
                "die Host-Suite: **%d%%**. CI schlägt unter %d%% gesamt oder "
                "unter %d%% in einer Datei fehl, und wenn diese Zahl um mehr "
                "als %d Prozentpunkt von der Messung abweicht. Die Tabelle "
                "je Datei steht in der Zusammenfassung jedes CI-Laufs und in "
                "seinem Artefakt `coverage`.")
    else:
        text = ("Host-suite line coverage of `shared/`, `protocols/` and "
                "the files of the node and rpbb firmware with a host test: "
                "**%d%%**. CI fails below %d%% in total or below %d%% in any "
                "file, and when this figure is more than %d percentage point "
                "from the measurement. The table per file is in the summary "
                "of each CI run and in its `coverage` artifact.")
    return "\n" + text % (percent, MIN_TOTAL_COVERAGE, MIN_FILE_COVERAGE,
                          README_TOLERANCE) + "\n"


def block(text: str, what: str) -> str:
    """The part of @p text between the markers; exits when one is missing."""
    if START not in text or END not in text:
        sys.exit(f"{what} is missing the {START} / {END} markers")
    return text.split(START)[1].split(END)[0]


def splice(text: str, body: str, what: str) -> str:
    """@p text with the part between the markers set to @p body."""
    block(text, what)
    return text.split(START)[0] + START + body + END + text.split(END)[1]


STATED_RE = re.compile(r"\*\*(\d+)%\*\*")


def readme_problem(text: str, lang: str, total: float, what: str
                   ) -> str | None:
    """What is wrong with the figure in a README, or None.

    Args:
        text: The text of the README.
        lang: Its language, "en" or "de".
        total: The measured total, in percent.
        what: The README's name, for the message.

    Returns:
        One line; None when the text is the one render_readme() writes and its
        figure is within README_TOLERANCE of @p total.
    """
    body = block(text, what)
    stated = STATED_RE.search(body)
    if stated is None:
        return f"{what} states no coverage in whole percent"
    percent = int(stated.group(1))
    if body != render_readme(percent, lang):
        return (f"{what}'s coverage text is not the one tools/coverage.py "
                "writes")
    if abs(total - percent) > README_TOLERANCE:
        return (f"{what} states {percent}% coverage; {total:.2f}% is "
                f"measured, more than {README_TOLERANCE:.0f} percentage point "
                "away")
    return None


def main() -> int:
    """Measure or read the coverage, then write or check the figures."""
    ap = argparse.ArgumentParser()
    ap.add_argument("--check", action="store_true",
                    help="write no README; fail when a README figure is more "
                         f"than {README_TOLERANCE:.0f} percentage point from "
                         "the measurement")
    ap.add_argument("--json", type=pathlib.Path,
                    help="also write the measurement data to this file")
    ap.add_argument("--table", type=pathlib.Path,
                    help="also write the table per file to this file, as "
                         "Markdown")
    ap.add_argument("--skip-build", action="store_true",
                    help="reuse an existing instrumented build")
    ap.add_argument("--from-json", type=pathlib.Path,
                    help="take the --json measurement data (CI coverage "
                         "artifact) without measuring again")
    args = ap.parse_args()

    if args.from_json:
        results = json.loads(args.from_json.read_text())["files"]
        incomplete = tracked_mismatch(results)
    else:
        if not args.skip_build:
            build_and_run()
        notes, data = build_files(".gcno"), build_files(".gcda")
        incomplete = completeness(
            library_sources() + firmware_sources(), TRACKED, DATA_ONLY,
            set(notes), set(data),
            {pathlib.Path(rel).name for rel in DATA_ONLY
             if pathlib.Path(rel).name in notes
             and holds_code(notes[pathlib.Path(rel).name][0])},
            NO_HOST_TEST)
        results = measure()
    total_pct = total_percent(results)

    if args.json:
        args.json.write_text(json.dumps(
            {"files": results, "total_percent": round(total_pct, 2)},
            indent=2) + "\n")
    if args.table:
        args.table.write_text(render(results), encoding="utf-8")

    failed = False
    for line in incomplete:
        print(line, file=sys.stderr)
        failed = True

    stale = False
    for lang, path in READMES.items():
        original = path.read_text(encoding="utf-8")
        if args.check:
            problem = readme_problem(original, lang, total_pct, path.name)
            print(problem or f"{path.name} coverage figure is current",
                  file=sys.stderr if problem else sys.stdout)
            stale = stale or problem is not None
        else:
            updated = splice(original, render_readme(round(total_pct), lang),
                             path.name)
            if updated != original:
                path.write_text(updated, encoding="utf-8")
            print(f"updated {path.relative_to(REPO)}")
    if stale:
        print("run tools/coverage.py --from-json on the coverage.json of this "
              "CI run's coverage artifact and commit the READMEs",
              file=sys.stderr)
        failed = True

    print(f"total line coverage: {total_pct:.1f}% "
          f"(floor {MIN_TOTAL_COVERAGE:.1f}%)")
    if total_pct < MIN_TOTAL_COVERAGE:
        print("coverage below the floor", file=sys.stderr)
        failed = True

    for rel in TRACKED:
        pct = results[rel]["percent"]
        if pct < MIN_FILE_COVERAGE:
            print(f"{rel} at {pct:.1f}% is below the per-file floor "
                  f"of {MIN_FILE_COVERAGE:.1f}%", file=sys.stderr)
            failed = True

    for line in branch_problems(results, branch_groups()):
        print(line, file=sys.stderr)
        failed = True
    return 1 if failed else 0


if __name__ == "__main__":
    raise SystemExit(main())
