#!/usr/bin/env python3
"""One command to build, test, check and render the bench's source tree.

    ./rc setup [--install]        what this machine lacks, and getting it
    ./rc build IMAGE...           build firmware images as CI builds them
    ./rc test [PATTERN]           build and run the host suite
    ./rc check [--fast|--changed] run CI's checks on this machine
    ./rc render SCREEN [--de]     draw a screen into docs/img/
    ./rc size                     hold what is built to its size limits
    ./rc release ...              tools/release.py
    ./rc list [WHAT]              images, checks, screens and tools
    ./rc help [COMMAND]           this text, or the options of a command

``rc`` calls the tools of this folder, CMake, idf.py and npm and holds no
command of its own: the checks are the steps of .github/workflows/, the
images and their options those of the image workflows, the screens those of
the render tools (tools/rc_ci.py reads the workflows).  tools/checks.toml
says which changed files a job concerns, what it needs and why rc leaves it
to CI; ``rc list --check``, a step of ci.yml, holds it to the workflows.

``build`` configures and builds in the folders docs/Building.md names, then
runs CI's checks of that image.  The panel carries the IOmcu images that
``rc build iomcu iomcu-rbmod`` left in the tree.

``test`` keeps its build in test/host/build.  A pattern is a regular
expression: the tests of the suite whose name it matches, and the files
test/tools/test_*.py whose name it matches.

``check`` runs the text checks, the tools' tests and the Doxygen check in
parallel, each with a scratch folder of its own in a folder of the run.
Then it builds the host suite from nothing and runs it.  When C code differs
from --base, clang-tidy over the changed files, the suite under sanitizers,
cppcheck and the images of the IOmcu and the panel follow.  --fast stops
after the first part.

``check --changed`` runs the jobs of every workflow the change concerns, the
web pages and all images included, the cheap ones first, and names at the
end what it did not run and why (tools/rc_changed.py).  --plan names both
and runs nothing.

A tool this machine lacks is named with the way to get it, and what needs it
counts as not run.  The exit status is 0 when everything asked for ran and
passed, 1 when something failed, and 2 when something could not run.

It runs on Linux and in Git Bash on Windows, with Python 3.11 or newer.

SPDX-License-Identifier: MIT
"""

from __future__ import annotations

import argparse
import concurrent.futures
import contextlib
import dataclasses
import difflib
import functools
import importlib
import importlib.util
import json
import os
import pathlib
import re
import shutil
import subprocess
import sys
import tempfile
import time

import rc_ci
import rc_table

REPO = pathlib.Path(__file__).resolve().parent.parent
TOOLS = REPO / "tools"
HOST = REPO / "test" / "host"
HOST_BUILD = HOST / "build"
# cppcheck reads a file again only when it changed, so its records stay.
CPPCHECK_RECORDS = HOST / "build-cppcheck"
WINDOWS = os.name == "nt"
# Where rc setup --install puts what is no Python package.
TOOL_HOME = pathlib.Path(os.environ.get("RC_TOOLS") or pathlib.Path.home()
                         / ".local" / "share" / "rcbench-tools")
TEXT_JOBS = 8
# From this many minutes on, a step says so before it starts.
LONG = 5
# A skipped case in the output of pytest -rs and of ctest.
SKIPPED = re.compile(r"SKIPPED \[\d+\] (?P<case>[^:]+(?::\d+)?): (?P<why>.*)"
                     r"|\s*\d+ - (?P<test>\S+) \(Skipped\)")

# The steps of ci.yml that need a build of the tree or read all of it, as
# (job, step), in the order they run.  The first runs on every full check,
# the others when C code changed.
SUITE = (("host-build", "Unit tests"),)
ANALYSERS = (
    (("clang-tidy", "Describe the build"), ("clang-tidy", "clang-tidy")),
    (("host-sanitizers", "Unit tests under sanitizers"),),
    (("cppcheck", "Describe the cppcheck run"), ("cppcheck", "cppcheck")),
    (("cppcheck-firmware", "cppcheck over the firmware"),),
)
IMAGES = ("iomcu", "iomcu-rbmod", "panel")

RENDERERS = {
    "ui": ("render_ui", "SCREENS"),
    "dial": ("render_dial", "FACES"),
    "node": ("render_node", "SCENES"),
    "rnode": ("render_rnode", "SCENES"),
}


# -- What the machine has -------------------------------------------------

@dataclasses.dataclass(frozen=True)
class Need:
    """A tool or package, how to see that something needs it, how to get it.

    ``uses`` matches the script or the tool source that needs it.  ``pin``
    is its name in rc_ci.pins().
    """

    name: str
    uses: str
    programs: tuple[str, ...] = ()
    module: str = ""
    linux: str = ""
    windows: str = ""
    pin: str = ""
    # Its name in tools/checks.toml, and a command that gets it without
    # administrator rights, where there is one.
    key: str = ""
    install: str = ""


def needs() -> tuple[Need, ...]:
    """What the commands of rc can need, with the releases CI uses."""
    pin = rc_ci.pins()

    def pip(package):
        return f"python3 -m pip install {package}=={pin[package]}"

    def package(name, uses, pip_name="", module="", programs=()):
        how = pip(pip_name or name.lower())
        return Need(name, uses, programs, module, how,
                    how.replace("python3", "python"), pip_name,
                    pip_name or name.lower(), how)

    def script(name):
        folder = quoted(TOOL_HOME / name)
        return "" if WINDOWS else (
            f"tools/install_{name}.sh {pin[name]} {pin[name + '-sha256']} "
            f"{folder}")
    return (
        Need("a C compiler", r"\bcmake\b|which\(\"cc\"", ("cc", "gcc"),
             linux="sudo apt-get install build-essential zlib1g-dev",
             windows="winget install BrechtSanders.WinLibs.POSIX.UCRT"),
        Need("CMake", r"\bcmake\b", ("cmake",),
             linux="sudo apt-get install cmake",
             windows="winget install Kitware.CMake"),
        Need("Ninja", r"\bcmake\b" if WINDOWS else r"-G Ninja", ("ninja",),
             linux="sudo apt-get install ninja-build",
             windows="winget install Ninja-build.Ninja"),
        Need("valgrind", r'"valgrind"', ("valgrind",),
             linux="sudo apt-get install valgrind",
             windows="valgrind has no Windows build: use WSL (Windows "
                     "Subsystem for Linux) or leave the check to CI"),
        Need("Node.js", r"\bnode --test\b", ("node",),
             linux=f"Node.js {pin['node']} from https://nodejs.org",
             windows="winget install OpenJS.NodeJS.LTS", pin="node",
             key="node"),
        Need("Doxygen", r"\bdoxygen\b", ("doxygen",),
             linux="./rc setup --install",
             windows="winget install DimitriVanHeesch.Doxygen --version "
                     f"{pin['doxygen']}", pin="doxygen", key="doxygen",
             install=script("doxygen")),
        Need("cppcheck", r"\bcppcheck -j", ("cppcheck",),
             linux="./rc setup --install",
             windows="winget install Cppcheck.Cppcheck --version "
                     f"{pin['cppcheck']}", pin="cppcheck", key="cppcheck",
             install=script("cppcheck")),
        package("clang-tidy", r"\bclang-tidy -p", "clang-tidy",
                programs=("clang-tidy",)),
        package("ruff", r"\bruff check\b", "ruff", programs=("ruff",)),
        package("Pillow", r"\bfrom PIL\b", module="PIL"),
        package("markdown-it-py", r"\bfrom markdown_it\b",
                module="markdown_it"),
        package("pytest", r"-m pytest\b", module="pytest"),
        Need("Chromium for Playwright", r"\bnpm run e2e\b", key="chromium",
             linux="./rc setup --install",
             windows="./rc setup --install",
             install="cd flasher\nnpm ci\nnpx playwright install chromium"),
        Need("Open CASCADE", r"\bfrom OCP\b", module="OCP", key="ocp",
             linux=(ocp := "python3 -m pip install cadquery-ocp=="
                    + pin["cadquery-ocp"]),
             windows=ocp.replace("python3", "python"), install=ocp),
    )


def present(need: Need) -> bool:
    """Whether this machine has @p need."""
    if need.key == "chromium":
        return any(browsers().glob("chromium*"))
    if need.module:
        return importlib.util.find_spec(need.module) is not None
    return any(shutil.which(program) for program in need.programs)


def browsers() -> pathlib.Path:
    """Where Playwright keeps its browsers."""
    if given := os.environ.get("PLAYWRIGHT_BROWSERS_PATH"):
        return pathlib.Path(given)
    if WINDOWS:
        return pathlib.Path(os.environ.get("LOCALAPPDATA", "")
                            ) / "ms-playwright"
    return pathlib.Path.home() / ".cache" / "ms-playwright"


def how_to_get(need: Need) -> str:
    """The command that installs @p need here."""
    return need.windows if WINDOWS else need.linux


def tool_text(script: str) -> str:
    """@p script and the source of every tool it runs, imports included."""
    out, open_ = [script], re.findall(r"tools/(\w+)\.py", script)
    seen = set()
    while open_:
        name = open_.pop()
        path = TOOLS / f"{name}.py"
        if name in seen or not path.exists():
            continue
        seen.add(name)
        text = path.read_text(encoding="utf-8")
        out.append(text)
        open_ += re.findall(r"^(?:import|from) (\w+)", text, re.M)
    return "\n".join(out)


def missing(script: str) -> list[Need]:
    """What @p script, or a tool it runs, uses and this machine lacks."""
    text = tool_text(script)
    return [need for need in needs()
            if re.search(need.uses, text) and not present(need)]


def print_missing(lacking) -> None:
    """Name each of @p lacking with the way to get it."""
    for need in lacking:
        print(f"missing: {need.name}\n         {how_to_get(need)}")


# -- Running scripts ------------------------------------------------------

@functools.cache
def bash() -> str:
    """The bash that runs CI's scripts; exits when there is none.

    On Windows the first bash on the path can be the one of WSL, which sees
    another file system; the one of Git for Windows is meant.

    Returns:
        The path of bash.
    """
    found = shutil.which("bash")
    if WINDOWS and (not found or "system32" in found.lower()
                    or "windowsapps" in found.lower()):
        git = shutil.which("git")
        found = None
        for parent in pathlib.Path(git).parents if git else ():
            if (parent / "bin" / "bash.exe").exists():
                found = str(parent / "bin" / "bash.exe")
                break
    if not found:
        sys.exit("rc: no bash; on Windows: winget install Git.Git")
    return found


def posix(path) -> str:
    """@p path with forward slashes, as bash and CMake take it."""
    return pathlib.Path(path).as_posix()


# python3 is the interpreter rc runs on and nproc the jobs asked for.
PRELUDE = ('python3() { "$RC_PYTHON" "$@"; }\n'
           'nproc() { echo "$RC_JOBS"; }\n')


def run_script(script: str, jobs: int, env: dict | None = None,
               cwd: pathlib.Path = REPO, log=None) -> int:
    """Run @p script in bash as a step of CI: stop at the first failure.

    Args:
        script: The script.
        jobs: What nproc answers.
        env: More environment.
        cwd: The folder to run in.
        log: A file for the output, or None for the terminal.

    Returns:
        The exit status.
    """
    full = {**os.environ, "PYTHONUTF8": "1", "RC_JOBS": str(jobs),
            "RC_PYTHON": posix(sys.executable), **(env or {})}
    if WINDOWS:
        # CMake's own choice there is Visual Studio, which takes no gcc.
        full.setdefault("CMAKE_GENERATOR", "Ninja")
    sys.stdout.flush()
    return subprocess.run(
        [bash(), "-e", "-c", PRELUDE + script], cwd=cwd, env=full,
        stdin=subprocess.DEVNULL, stdout=log,
        stderr=subprocess.STDOUT if log else None, check=False).returncode


def git(*args: str) -> str:
    """The output of a git command; exits when it fails."""
    done = subprocess.run(["git", *args], cwd=REPO, capture_output=True,
                          text=True, encoding="utf-8", check=False)
    if done.returncode:
        sys.exit(f"rc: git {' '.join(args)}: {done.stderr.strip()}")
    return done.stdout


def changed_files(base: str) -> list[str]:
    """The files that differ from the merge base with @p base.

    Committed, staged, unstaged and untracked ones; a deleted file counts.

    Returns:
        The paths of the files, sorted.
    """
    fork = git("merge-base", base, "HEAD").strip()
    names = git("diff", "--name-only", "--no-renames", fork).splitlines()
    return sorted({*names, *git("ls-files", "--others",
                                "--exclude-standard").splitlines()})


# -- rc check -------------------------------------------------------------

def without_setup(script: str) -> str:
    """@p script without the lines that install Python packages."""
    return "\n".join(line for line in script.split("\n")
                     if not line.strip().startswith("python3 -m pip install"))


def held_steps() -> set[tuple[str, str]]:
    """The steps of SUITE and ANALYSERS, as (job, step)."""
    return {key for group in (SUITE, *ANALYSERS) for key in group}


def plan(steps: list[rc_ci.Step], table: rc_table.Table | None = None
         ) -> tuple[list[rc_ci.Step], dict]:
    """Sort CI's steps.

    Args:
        steps: The steps of ci.yml with a script.
        table: tools/checks.toml; read when None.

    Returns:
        The checks of every change, those that run first in front, and the
        steps of SUITE and ANALYSERS by (job, name).
    """
    table, heavy = table or rc_table.load(), held_steps()
    text, held, scripts = [], {}, set()
    for step in steps:
        key = (step.job, step.name)
        script = without_setup(step.script)
        if key in heavy:
            if key in held:
                sys.exit(f"rc: ci.yml has two steps {key}")
            held[key] = step
        elif table.step("ci", step).run == "always" and (
                rc_table.CHECK.search(script) and script not in scripts):
            scripts.add(script)
            text.append(dataclasses.replace(step, script=script))
    if lost := heavy - set(held):
        sys.exit(f"rc: ci.yml has no step {sorted(lost)}")
    text.sort(key=lambda step: not table.step("ci", step).first)
    return text, held


def here(step: rc_ci.Step, base: str) -> tuple[str, dict[str, str]]:
    """The script and the environment of @p step on this machine.

    CI's fixed paths become folders of the run, $RC_OWN.  A value GitHub
    fills in is left out, but for the base of a comparison and the folder
    of the repository.

    Returns:
        The script and the environment variables to run it with.
    """
    script = re.sub(r"(?<![\w/])test/host/build(-san)?(?![\w-])",
                    lambda m: '"$RC_OWN"/' + ("san" if m[1] else "host"),
                    step.script)
    script = re.sub(r"(?<![\w/])/tmp/", '"$RC_OWN"/', script)
    # CI installs Doxygen for the job; here it is on the path.
    script = script.replace('"$RUNNER_TEMP/doxygen/bin/doxygen"', "doxygen")
    env = {}
    for name, value in step.env.items():
        if "github.base_ref" in value:
            env[name] = base
        elif value.startswith("${{ github.workspace }}/test/host/build/"):
            env[name] = "$RC_OWN/host/" + value.rpartition("/")[2]
        elif "${{" not in value:
            env[name] = value
    return script, env


class Run:
    """One ``rc check``: its folder, its results."""

    def __init__(self, own: pathlib.Path, jobs: int, base: str) -> None:
        """Set up a run in the folder @p own."""
        self.own, self.jobs, self.base = own, jobs, base
        self.count = 0
        self.failed: list[str] = []
        self.not_run: list[str] = []
        self.lacking: dict[str, Need] = {}

    def skip(self, name: str, reason: str, lacking=()) -> None:
        """Count @p name as not run, for @p reason or for what is missing."""
        reason = reason or "needs " + ", ".join(n.name for n in lacking)
        print(f"not run         {name}: {reason}", flush=True)
        self.lacking.update({need.name: need for need in lacking})
        self.not_run.append(f"{name}: {reason}")

    def announce(self, name: str, minutes: int) -> None:
        """Say before a long check that it is one."""
        if minutes >= LONG:
            print(f"starts          {name}: up to {minutes}min on CI's "
                  "runner", flush=True)

    def step(self, name: str, script: str, env: dict | None = None,
             cwd: pathlib.Path = REPO, minutes: int = 0) -> bool:
        """Run one check and print its result.

        Args:
            name: What to call it.
            script: The script.
            env: Its environment, beside the folder of the run.
            cwd: The folder it runs in.
            minutes: How long CI's runner takes, for announce().

        Returns:
            Whether it passed.
        """
        self.announce(name, minutes)
        self.count += 1
        place = self.own / f"{self.count:03d}"
        place.mkdir()
        log = self.own / f"{self.count:03d}.log"
        start = time.monotonic()
        with log.open("wb") as out:
            code = run_script(script, self.jobs, {
                "RC_OWN": posix(self.own), "RUNNER_TEMP": posix(place),
                **dict.fromkeys(("TMPDIR", "TMP", "TEMP"), posix(place)),
                **{key: value.replace("$RC_OWN", posix(self.own))
                   for key, value in (env or {}).items()}},
                cwd=cwd, log=out)
        shutil.rmtree(place, ignore_errors=True)
        took = f"{time.monotonic() - start:5.0f}s"
        if code == 0:
            print(f"ok      {took}  {name}", flush=True)
            self.skipped_cases(name, log)
            return True
        lacking = missing(script)
        tail = log.read_text(encoding="utf-8", errors="replace"
                             ).rstrip().splitlines()[-15:]
        word = "not run" if lacking else "FAILED "
        needed = "".join(f", needs {need.name}" for need in lacking)
        print("\n".join([f"{word} {took}  {name}{needed}",
                         *(f"        | {line[:300]}" for line in tail)]),
              flush=True)
        self.lacking.update({need.name: need for need in lacking})
        (self.not_run if lacking else self.failed).append(name + needed)
        return False

    def skipped_cases(self, name: str, log: pathlib.Path) -> None:
        """Count the cases a test run skipped as not run: CI runs them."""
        for line in log.read_text(encoding="utf-8", errors="replace"
                                  ).splitlines():
            if m := SKIPPED.match(line):
                self.skip(f"{name}, {m['case'] or m['test']}",
                          m["why"] or "skipped by the test")

    def ci(self, step: rc_ci.Step, env: dict | None = None,
           minutes: int = 0) -> bool:
        """Run a step of ci.yml."""
        script, given = here(step, self.base)
        return self.step(step.name, script, {**given, **(env or {})},
                         minutes=minutes)

    def finish(self) -> int:
        """Print the outcome; returns the exit status."""
        print_missing(self.lacking.values())
        for word, names in (("failed", self.failed),
                            ("not run", self.not_run)):
            for name in names:
                print(f"{word}: {name}")
        if self.failed or self.not_run:
            for line in other_releases():
                print(line)
        if self.failed:
            return 1
        if self.not_run:
            print("NOT COMPLETE: CI runs what is named above")
            return 2
        print(f"ALL GREEN: {self.count} checks")
        return 0


def tidy(run: Run, held: dict, changed: list[str]) -> None:
    """Run clang-tidy over the changed files CI gives it."""
    describe, analyse = (held[key] for key in ANALYSERS[0])
    listed = subprocess.run(
        [sys.executable, str(TOOLS / "ci_shards.py"), "files", "clang-tidy"],
        cwd=REPO, capture_output=True, text=True, check=True)
    names = [name for name in listed.stdout.split() if name in changed]
    if not names:
        print("skipped         clang-tidy: no file it reads changed")
        return
    files = run.own / "tidy" / "files"
    files.parent.mkdir()
    files.write_text("\n".join(names) + "\n", encoding="utf-8", newline="\n")
    # CI's step writes the files of its shard first; here they are written.
    script = "\n".join(line for line in rc_ci.commands(analyse.script)
                       if '> "$RUNNER_TEMP/files"' not in line)
    if run.ci(describe):
        run.ci(dataclasses.replace(
            analyse, name=f"clang-tidy over {len(names)} changed files",
            script=script), {"RUNNER_TEMP": posix(files.parent)})


def analyse(run: Run, held: dict, group, table: rc_table.Table) -> None:
    """Run one group of ANALYSERS; cppcheck keeps its records."""
    env = {}
    if "cppcheck" in group[0][0]:
        records = CPPCHECK_RECORDS / group[-1][0]
        records.mkdir(parents=True, exist_ok=True)
        env = {"RUNNER_TEMP": posix(records)}
    for key in group:
        # The last step is the check; one before it writes its options.
        minutes = table.step("ci", held[key]).minutes
        if not run.ci(held[key], env, minutes if key == group[-1] else 0):
            break
    shutil.rmtree(run.own / "san", ignore_errors=True)


def full_check(run: Run, held: dict, changed: list[str]) -> None:
    """Run what needs a build: the suite, and for changed code the rest."""
    for key in SUITE:
        run.ci(held[key])
    if not rc_table.is_code(changed):
        print(f"skipped         sanitizers, analysers and images: no C code "
              f"differs from {run.base}")
        return
    tidy(run, held, changed)
    shutil.rmtree(run.own / "host", ignore_errors=True)
    table = rc_table.load()
    for group in ANALYSERS[1:]:
        analyse(run, held, group, table)
    check_images(run, [rc_ci.images()[name] for name in IMAGES])


def check_images(run: Run, images: list[rc_ci.Image], minutes=lambda _: 0
                 ) -> None:
    """Build images in the folder of the run and check them.

    A panel carries the IOmcu images built before it in the same run.
    """
    place = run.own / "images"
    for image in images:
        name = f"image {image.name} and its checks"
        if lacking := image_needs(image):
            run.skip(name, "", lacking)
            continue
        build = place / image.build
        if reason := spaced(image, build):
            run.skip(name, reason)
            continue
        build.parent.mkdir(parents=True, exist_ok=True)
        script, env, cwd = image_script(image, build, place)
        run.step(name, f"cd {quoted(cwd)}\n{script}", env,
                 minutes=minutes(image))
        if image.project != "firmware/iomcu":
            shutil.rmtree(build, ignore_errors=True)
    shutil.rmtree(place, ignore_errors=True)


def cmd_check(args) -> int:
    """``rc check``."""
    changed = changed_files(args.base)
    text, held = plan(rc_ci.script_steps(rc_ci.load("ci.yml")))
    if args.changed or args.plan:
        import rc_changed
        return rc_changed.check(args, changed)
    code = rc_table.is_code(changed)
    own = pathlib.Path(tempfile.mkdtemp(prefix="rc-check-"))
    run = Run(own, args.jobs, args.base)
    pool = concurrent.futures.ThreadPoolExecutor(min(args.jobs, TEXT_JOBS))
    try:
        # The tools' tests take the longest, so they start first.
        text.sort(key=lambda step: "-m pytest" not in step.script)
        table = rc_table.load()
        waiting = [pool.submit(run.ci, step, None,
                               table.step("ci", step).minutes
                               if "-m pytest" in step.script else 0)
                   for step in text]
        for one in waiting:
            one.result()
        if not args.fast:
            full_check(run, held, changed)
        status = run.finish()
        if args.fast and code:
            print(f"C code differs from {args.base}: run rc check without "
                  "--fast before the push")
        return status
    finally:
        pool.shutdown(wait=True, cancel_futures=True)
        clear(run)


def clear(run: Run) -> None:
    """Delete the folder of a run; a failed one keeps its logs."""
    if not run.failed:
        shutil.rmtree(run.own, ignore_errors=True)
        return
    for path in run.own.iterdir():
        if path.is_dir():
            shutil.rmtree(path, ignore_errors=True)
    print(f"the full output: {run.own}")


# -- rc build -------------------------------------------------------------

def quoted(path) -> str:
    """@p path in double quotes, for bash and for cmd.exe."""
    return f'"{posix(path)}"'


def idf_folder() -> pathlib.Path | None:
    """ESP-IDF's folder: IDF_PATH, or where its installer puts CI's release."""
    version = rc_ci.pins()["esp-idf"]
    given = os.environ.get("IDF_PATH")
    home = pathlib.Path.home()
    for path in ([pathlib.Path(given)] if given else [
            home / "esp" / f"esp-idf-{version}", home / "esp" / "esp-idf",
            home / "esp" / version / "esp-idf",
            home / ".espressif" / version / "esp-idf",
            pathlib.Path("C:/Espressif/frameworks") / f"esp-idf-{version}",
            pathlib.Path("C:/esp") / version / "esp-idf"]):
        if (path / "tools" / "idf.py").exists():
            return path
    return None


def spaced(image: rc_ci.Image, build: pathlib.Path) -> str:
    """Why @p image cannot be built in @p build for a space in a path."""
    for path in (REPO, build):
        if image.kind == "idf" and " " in str(path):
            return (f"ESP-IDF takes no path with a space ({path}); TMPDIR, "
                    "on Windows TEMP, names the folder of a check")
    return ""


def image_needs(image: rc_ci.Image) -> list[Need]:
    """What the build of @p image needs and this machine lacks."""
    pin = rc_ci.pins()
    if image.kind == "idf":
        # The C6's project is a copy out of the panel's components.
        copied = re.findall(r"\S+/managed_components/\S+",
                            " ".join(image.commands))
        out = [Need("the panel's components", "", linux="tools/rc build panel",
                    windows="tools/rc build panel")
               for path in copied
               if not (REPO / image.project / path).exists()]
        if shutil.which("idf.py") or idf_folder():
            return out
        how = (f"git clone -b {pin['esp-idf']} --recursive "
               "https://github.com/espressif/esp-idf.git, then its install "
               "script, then IDF_PATH set to the folder")
        return [*out, Need(f"ESP-IDF {pin['esp-idf']}", "", linux=how,
                           windows=how)]
    out = [need for need in needs()
           if need.name in ("CMake", "Ninja") and not present(need)]
    if not shutil.which("arm-none-eabi-gcc"):
        out.append(Need(
            "the ARM toolchain (arm-none-eabi-gcc)", "",
            linux="sudo apt-get install gcc-arm-none-eabi "
                  "libnewlib-arm-none-eabi libstdc++-arm-none-eabi-newlib",
            windows="winget install Arm.GnuArmEmbeddedToolchain, then its "
                    "bin folder on PATH"))
    if not os.environ.get("PICO_SDK_PATH"):
        how = (f"git clone -b {pin['pico-sdk']} --recursive "
               "https://github.com/raspberrypi/pico-sdk.git, then "
               "PICO_SDK_PATH set to the folder; or ./rc setup --install")
        out.append(Need(
            f"the pico-sdk {pin['pico-sdk']}", "", linux=how, windows=how,
            install=f"git clone --depth 1 -b {pin['pico-sdk']} --recursive "
                    "--shallow-submodules https://github.com/raspberrypi/"
                    f"pico-sdk.git {quoted(TOOL_HOME / 'pico-sdk')}"))
    return out


CARRIED = re.compile(r"-D (RCBENCH_IOMCU_\w*BIN)=iomcu(-\w+)?/(\S+)")


def carried(command: str, root: pathlib.Path) -> tuple[str, bool]:
    """@p command with the IOmcu images it embeds taken from @p root.

    CI hands them over as artifacts, <image>/<file>; rc build leaves them in
    firmware/iomcu/build* below the root.  One that is not there is left out
    and named.

    Returns:
        The command, and whether every image is there.
    """
    whole = True

    def place(m):
        nonlocal whole
        path = root / "firmware" / "iomcu" / f"build{m[2] or ''}" / m[3]
        if path.exists():
            return f"-D {m[1]}={quoted(path)}"
        whole = False
        print(f"rc: the panel carries no {m[3]}: tools/rc build "
              f"iomcu{m[2] or ''} makes it")
        return f"-D {m[1]}="
    return CARRIED.sub(place, command), whole


def image_script(image: rc_ci.Image, build: pathlib.Path,
                 root: pathlib.Path | None = None
                 ) -> tuple[str, dict[str, str], pathlib.Path]:
    """The build of an image and its checks.

    Args:
        image: The image.
        build: The build folder.
        root: Where firmware/iomcu/build* hold the images a panel carries;
            the tree when None.  The task tables of the docs are those of a
            panel with all of them, so without one they are not compared.

    Returns:
        The script, its environment and the folder it runs in.
    """
    taken = [carried(line.replace("{build}", quoted(build)), root or REPO)
             for line in image.commands]
    lines = [line for line, _ in taken]
    ours = list(image.checks)
    if not all(whole for _, whole in taken):
        print("rc: the task tables of docs/Performance.md are not compared: "
              "they are those of a panel with every image")
        ours = [line.replace(" --check-doc", "") for line in ours]
    env = {"RC_BUILD": posix(build)}
    if image.kind == "idf":
        cwd = REPO / image.project
        joined = " && ".join(lines)
        idf = idf_folder()
        if WINDOWS:
            # ESP-IDF refuses the shell of MSYS, so cmd.exe runs it.
            batch = pathlib.Path(tempfile.gettempdir(),
                                 f"rc-{os.getpid()}.bat")
            before = "" if shutil.which("idf.py") or not idf else (
                f'call "{idf / "export.bat"}" && ')
            env["RC_BATCH"] = str(batch)
            env["RC_BATCH_TEXT"] = (
                f"@echo off\r\n{before}{joined}\r\n".replace(
                    "python3 ", "python "))
            script = ("trap 'rm -f \"$RC_BATCH\"' EXIT\n"
                      'printf %s "$RC_BATCH_TEXT" > "$RC_BATCH"\n'
                      'env -u MSYSTEM MSYS2_ARG_CONV_EXCL="*" cmd.exe /c '
                      '"$RC_BATCH"')
        else:
            before = "" if shutil.which("idf.py") or not idf else (
                f". {quoted(idf / 'export.sh')} > /dev/null && ")
            script = f"({before}{joined})"
    else:
        cwd = REPO
        cache = build / "CMakeCache.txt"
        if cache.exists() and "CMAKE_GENERATOR:INTERNAL=Ninja\n" not in (
                cache.read_text(encoding="utf-8", errors="replace")):
            lines = [line.replace(" -G Ninja", "") for line in lines]
        script = "\n".join(lines)
    checks = [re.sub(re.escape(image.build) + r"(?![\w-])", '"$RC_BUILD"',
                     line) for line in ours]
    return "\n".join([script, f"cd {quoted(REPO)}", *checks]), env, cwd


def drop_old_sdkconfig(image: rc_ci.Image, build: pathlib.Path) -> None:
    """Delete a generated sdkconfig older than a file it is made from.

    ESP-IDF reads the defaults only where no sdkconfig exists.
    """
    made = build / "sdkconfig"
    if image.kind != "idf" or not made.exists():
        return
    newest = max((path.stat().st_mtime for path in
                  (REPO / image.project).glob("sdkconfig.*")
                  if path.name != "sdkconfig.old"), default=0)
    if made.stat().st_mtime < newest:
        made.unlink()
        print(f"rc: {made.relative_to(REPO).as_posix()} was older than its "
              "defaults and is made again")


def cmd_build(args) -> int:
    """``rc build``."""
    known = rc_ci.images()
    for name in args.images:
        if name not in known:
            sys.exit(unknown("image", name, known))
    status = 0
    for name in args.images:
        image = known[name]
        if lacking := image_needs(image):
            print(f"rc: {name} cannot be built here")
            print_missing(lacking)
            status = max(status, 2)
            continue
        build = REPO / image.build
        if reason := spaced(image, build):
            print(f"rc: {name} cannot be built here: {reason}")
            status = 2
            continue
        drop_old_sdkconfig(image, build)
        script, env, cwd = image_script(image, build)
        code = run_script(script, args.jobs, env, cwd)
        print(f"{'FAILED' if code else 'ok    '}  {name}: {image.build}/")
        if code:
            return 1
    return status


# -- rc test --------------------------------------------------------------

def suite_tests(pattern: str) -> list[dict]:
    """The tests of the configured suite, filtered as ctest filters them."""
    done = subprocess.run(
        ["ctest", "--test-dir", str(HOST_BUILD), "-N", "-R", pattern,
         "--show-only=json-v1"], capture_output=True, text=True,
        encoding="utf-8", check=False)
    if done.returncode:
        sys.exit(f"rc: ctest: {done.stderr.strip()}")
    return json.loads(done.stdout)["tests"]


def targets(tests: list[dict], build: pathlib.Path, known: str
            ) -> list[str]:
    """The targets to build before @p tests run.

    ctest gives the command of a test whose program is built, and none
    before.  A program has the name of its test, or that name with test_ in
    front; a script that reads what a test wrote names that test's file.

    Args:
        tests: The tests, from suite_tests().
        build: The build folder.
        known: What ``--target help`` prints.

    Returns:
        The targets, or an empty list for all: a test has none that shows.
    """
    out, names = set(), set(re.findall(r"[\w.-]+", known))
    for test in tests:
        inside = {pathlib.Path(word).stem for word in test.get("command", [])
                  if pathlib.Path(word).parent == build} or {test["name"]}
        found = {name for word in inside for name in (word, f"test_{word}")
                 if name in names}
        if not found:
            return []
        out |= found
    return sorted(out)


def cmd_test(args) -> int:
    """``rc test``."""
    pattern = args.pattern or ""
    try:
        wanted = re.compile(pattern)
    except re.error as e:
        sys.exit(f"rc: {pattern!r} is not a regular expression: {e}")
    lacking = missing("cmake\npython3 -m pytest")
    if any(need.name != "pytest" for need in lacking):
        print_missing(lacking)
        return 2
    if not (HOST_BUILD / "CMakeCache.txt").exists() and run_script(
            f"cmake -S test/host -B {quoted(HOST_BUILD)} "
            "-DCMAKE_BUILD_TYPE=Debug", args.jobs):
        return 1
    tests = suite_tests(pattern)
    files = [path for path in sorted((REPO / "test/tools").glob("test_*.py"))
             if wanted.search(path.stem)]
    if not tests and not files:
        print(f"rc: no test matches {pattern!r}; tools/rc test without a "
              "pattern runs all", file=sys.stderr)
        return 2
    status = 0
    if tests:
        only = targets(tests, HOST_BUILD, subprocess.run(
            ["cmake", "--build", str(HOST_BUILD), "--target", "help"],
            capture_output=True, text=True, check=False).stdout
            ) if pattern else []
        build = 'cmake --build "$RC_BUILD" -j"$(nproc)"' + (
            " --target " + " ".join(only) if only else "")
        status = run_script(
            f'{build}\nctest --test-dir "$RC_BUILD" -j"$(nproc)" '
            '--output-on-failure ${RC_PATTERN:+-R "$RC_PATTERN"}', args.jobs,
            {"RC_BUILD": posix(HOST_BUILD), "RC_PATTERN": pattern})
    if files:
        if lacking:
            print_missing(lacking)
            return 1 if status else 2
        names = " ".join(quoted(path) for path in files)
        status = run_script(f"python3 -m pytest -q {names}",
                            args.jobs) or status
    return 1 if status else 0


# -- rc render ------------------------------------------------------------

def screens() -> dict[str, dict]:
    """The screens each render tool draws, by the short name of the tool."""
    return {short: getattr(importlib.import_module(module), table)
            for short, (module, table) in RENDERERS.items()}


def renderer(name: str) -> tuple[str, str]:
    """The render tool and the screen that @p name stands for.

    A name two tools draw needs the tool in front: ``node:splash``.

    Returns:
        The renderer and the name of the screen.
    """
    known = screens()
    short, _, screen = name.rpartition(":")
    if short:
        if screen not in known.get(short, ()):
            sys.exit(unknown("screen", name, [
                f"{s}:{n}" for s in known for n in known[s]]))
        return RENDERERS[short][0], screen
    found = [short for short, names in known.items() if name in names]
    if not found:
        sys.exit(unknown("screen", name,
                         [n for names in known.values() for n in names]))
    if len(found) > 1:
        sys.exit(f"rc: {name} is a screen of more than one device: "
                 + ", ".join(f"{short}:{name}" for short in found))
    return RENDERERS[found[0]][0], name


def cmd_render(args) -> int:
    """``rc render``."""
    module, screen = renderer(args.screen)
    script = f"python3 tools/{module}.py {screen} --lang " + (
        "de" if args.de else "en")
    if args.output:
        script += " -o " + quoted(args.output.resolve())
    if not (code := run_script(script, args.jobs)):
        return 0
    lacking = missing(script)
    print_missing(lacking)
    return 2 if lacking else code


# -- rc list --------------------------------------------------------------

def unknown(what: str, name: str, known) -> str:
    """The message for a name that is not in @p known."""
    near = difflib.get_close_matches(name, sorted(set(known)), 5, 0.5)
    return (f"rc: no {what} {name!r}"
            + (f"; did you mean {', '.join(near)}?" if near else "")
            + f"\nrc: tools/rc list {what}s names them all")


def release_of(program: str) -> str:
    """The first number with a dot, or a plain one, of ``--version``."""
    with contextlib.suppress(OSError, subprocess.TimeoutExpired):
        done = subprocess.run([program, "--version"], capture_output=True,
                              text=True, timeout=20, check=False)
        if m := re.search(r"\d+(?:\.\d+)+", done.stdout):
            return m[0]
    return ""


def list_images() -> None:
    """Print every image with its folder and what stops its build here."""
    print("images (tools/rc build IMAGE):")
    for image in rc_ci.images().values():
        lacking = ", ".join(need.name for need in image_needs(image))
        print(f"  {image.name:<20} {image.build}/"
              + (f"  needs {lacking}" if lacking else ""))


def list_checks() -> None:
    """Print what rc check runs and what it leaves out."""
    table = rc_table.load()
    text, held = plan(rc_ci.script_steps(rc_ci.load("ci.yml")), table)
    print("checks (rc check --fast):")
    for step in text:
        print(f"  {step.name}")
    print("and without --fast:")
    print("  " + "\n  ".join(held[key].name for key in SUITE))
    print("and when C code differs from --base:")
    print("  clang-tidy over the changed files")
    for group in ANALYSERS[1:]:
        print(f"  {held[group[-1]].name}")
    for name in IMAGES:
        print(f"  image {name} and its checks")
    print("and with --changed, when the change concerns them:")
    for workflow, job, row in table.jobs():
        if row.run == "changed" and (workflow, job) not in {
                ("ci", job) for job, _ in held}:
            print(f"  {workflow}.yml, {job}")
    print("left to CI:")
    for workflow, job, row in table.jobs():
        if row.run == "never":
            print(f"  {workflow}.yml, {job}: {row.why}")


def list_screens() -> None:
    """Print every screen of every render tool."""
    for short, names in screens().items():
        print(f"{short} (tools/{RENDERERS[short][0]}.py):")
        print("  " + "\n  ".join(names))


def other_releases() -> list[str]:
    """One line for each tool here whose release is not CI's."""
    pin, out = rc_ci.pins(), []
    for need in needs():
        program = next((p for p in need.programs if shutil.which(p)), "")
        wanted = pin.get(need.pin, "") if program else ""
        if wanted and not (have := release_of(program)).startswith(wanted):
            out.append(f"{need.name} {have or 'of an unknown release'}, CI "
                       f"uses {wanted}: the findings can differ")
    return out


def list_tools() -> None:
    """Print what this machine has and how to get the rest."""
    print("tools:")
    other = other_releases()
    for need in needs():
        if not present(need):
            print(f"  {need.name}: missing\n      {how_to_get(need)}")
            continue
        print("\n      ".join([f"  {need.name}: found", *(
            line for line in other if line.startswith(f"{need.name} "))]))
    lacking = {need.name: need for image in rc_ci.images().values()
               for need in image_needs(image)}
    for need in lacking.values():
        if need.name not in {n.name for n in needs()}:
            print(f"  {need.name}: missing\n      {how_to_get(need)}")


LISTS = {"images": list_images, "checks": list_checks,
         "screens": list_screens, "tools": list_tools}


def cmd_list(args) -> int:
    """``rc list``."""
    if args.check:
        gaps = rc_table.drift({need.key for need in needs() if need.key},
                              held_steps())
        print("\n".join(gaps) or "rc: tools/checks.toml holds every job and "
              "step of the workflows")
        return 1 if gaps else 0
    if args.what:
        LISTS[args.what]()
        return 0
    for name in ("images", "checks", "tools"):
        LISTS[name]()
    print(f"screens (tools/rc render SCREEN): "
          f"{sum(map(len, screens().values()))}, tools/rc list screens")
    return 0


# -- The commands ---------------------------------------------------------

def cmd_size(args) -> int:
    """``rc size``."""
    import rc_setup
    return rc_setup.size(args)


def cmd_setup(args) -> int:
    """``rc setup``."""
    import rc_setup
    return rc_setup.setup(args)


def cmd_release(args) -> int:
    """``rc release``: tools/release.py with the arguments as they stand."""
    return subprocess.run([sys.executable, str(TOOLS / "release.py"),
                           *args.words], cwd=REPO, check=False).returncode


def parser() -> argparse.ArgumentParser:
    """The command line."""
    ap = argparse.ArgumentParser(
        prog="rc", description="Build, test, check and render the bench's "
                               "source tree.")
    ap.add_argument("-j", "--jobs", type=int, default=os.cpu_count() or 2,
                    help="parallel jobs (default: every processor)")
    sub = ap.add_subparsers(dest="command", required=True)
    p = sub.add_parser("setup", help="name what this machine lacks")
    p.add_argument("--install", action="store_true",
                   help="get what needs no administrator rights; each "
                        "command is shown before it runs")
    p.set_defaults(run=cmd_setup)
    p = sub.add_parser("build", help="build firmware images as CI does")
    p.add_argument("images", nargs="+", metavar="IMAGE",
                   help="names from: rc list images")
    p.set_defaults(run=cmd_build)
    p = sub.add_parser("test", help="build and run the host suite")
    p.add_argument("pattern", nargs="?",
                   help="a regular expression for the names of the tests")
    p.set_defaults(run=cmd_test)
    p = sub.add_parser("check", help="run CI's checks")
    how = p.add_mutually_exclusive_group()
    how.add_argument("--fast", action="store_true",
                     help="only the checks that need no build of the tree")
    how.add_argument("--changed", action="store_true",
                     help="every job of the workflows that the difference to "
                          "--base concerns, the web pages included")
    p.add_argument("--plan", action="store_true",
                   help="name what --changed would run and leave out")
    p.add_argument("--base", default="origin/main",
                   help="the branch the change goes to (default: "
                        "origin/main)")
    p.set_defaults(run=cmd_check)
    p = sub.add_parser("render", help="draw a screen into docs/img/")
    p.add_argument("screen", help="a name from: rc list screens")
    p.add_argument("--de", action="store_true",
                   help="in German, into docs/img/de/ (default: English)")
    p.add_argument("-o", "--output", type=pathlib.Path,
                   help="write the image here")
    p.set_defaults(run=cmd_render)
    p = sub.add_parser("size", help="hold what is built to its size limits")
    p.set_defaults(run=cmd_size)
    p = sub.add_parser("release", help="move the version: tools/release.py",
                       add_help=False)
    p.add_argument("words", nargs=argparse.REMAINDER)
    p.set_defaults(run=cmd_release)
    p = sub.add_parser("list", help="name images, checks, screens, tools")
    p.add_argument("what", nargs="?", choices=sorted(LISTS))
    p.add_argument("--check", action="store_true",
                   help="hold tools/checks.toml to the workflows")
    p.set_defaults(run=cmd_list)
    p = sub.add_parser("help", help="describe rc, or one command")
    p.add_argument("about", nargs="?", choices=sorted(sub.choices))
    p.set_defaults(run=lambda args: (
        sub.choices[args.about].print_help() if args.about
        else print(__doc__.partition("SPDX")[0].rstrip())) or 0)
    return ap


def use_installed() -> None:
    """Put what rc setup --install got in front of the path."""
    folders = [str(TOOL_HOME / name / "bin") for name in
               ("doxygen", "cppcheck") if (TOOL_HOME / name).is_dir()]
    if folders:
        os.environ["PATH"] = os.pathsep.join([*folders, os.environ["PATH"]])
    if (sdk := TOOL_HOME / "pico-sdk").is_dir():
        os.environ.setdefault("PICO_SDK_PATH", posix(sdk))


def main(argv: list[str] | None = None) -> int:
    """Read the command line and run the command."""
    words = sys.argv[1:] if argv is None else argv
    if words[:1] == ["release"]:
        # argparse would take --check of the words for its own.
        return cmd_release(argparse.Namespace(words=words[1:]))
    ap = parser()
    args = ap.parse_args(words)
    if args.jobs < 1:
        ap.error("--jobs is at least 1")
    # A console whose code page lacks a character still gets the line.
    sys.stdout.reconfigure(errors="replace")
    use_installed()
    return args.run(args)


if __name__ == "__main__":
    # The modules rc loads import this one by its name.
    import rc
    raise SystemExit(rc.main())
