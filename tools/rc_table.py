#!/usr/bin/env python3
"""tools/checks.toml: when a job of the workflows concerns a change.

The commands of a check stand in .github/workflows/ alone (tools/rc_ci.py
reads them).  The table beside them says which changed files a job reads,
what it needs that its script does not show, and why rc leaves it to CI.
Its head describes the format.

``drift()`` holds the table to the workflows in both directions, so a job or
step added to one of them is in rc or left out with a reason.

SPDX-License-Identifier: MIT
"""

from __future__ import annotations

import dataclasses
import pathlib
import re
import sys

try:
    import tomllib
except ImportError:
    sys.exit("rc: Python 3.11 or newer is needed, this is "
             + ".".join(map(str, sys.version_info[:3])))

import ci_changes
import pages_changes
import rc_ci

REPO = pathlib.Path(__file__).resolve().parent.parent
TABLE = REPO / "tools" / "checks.toml"

RUNS = ("always", "changed", "never")
WORDS = {"run", "paths", "needs", "why", "minutes", "first", "steps",
         "images"}

# A step with one of these is a check.
CHECK = re.compile(r"python3 (?:\.\./)*tools/\w+\.py|python3 -m pytest"
                   r"|\bctest\b|\bruff check\b|\bnode --test\b"
                   r"|\bcppcheck -j|\bclang-tidy -p|^\s*npm (?:test|run)\b"
                   r"|\bnode tools/|\bbash tools/|bin/tsc\"", re.M)
CODE = re.compile(r"\.(c|h|def|cmake|lf|pio)$|CMakeLists\.txt$|sdkconfig")
# The lines of an image's step that rc has from rc_ci.images(), and those
# that print.
IMAGE_LINE = re.compile(r"cmake -S |cmake --build |ls -l |sha256sum |#"
                        r"|python3 tools/(?!ci_changes\.py)[^$]*$")
PAGES = {"pages:full": pages_changes.FULL_PATHS,
         "pages:web": (*pages_changes.FULL_PATHS, *pages_changes.PART_PATHS,
                       *pages_changes.API_PATHS)}


@dataclasses.dataclass(frozen=True)
class Row:
    """What the table says of a job, or of one of its steps or images."""

    run: str = ""
    paths: tuple[str, ...] = ()
    needs: tuple[str, ...] = ()
    why: str = ""
    minutes: int = 0
    first: bool = False


def row(given: dict, job: Row | None = None) -> Row:
    """Read a table entry.

    Args:
        given: The entry.
        job: The row of the job a step or image belongs to; what the entry
            does not say comes from there.

    Returns:
        The row.
    """
    job = job or Row()
    return Row(given.get("run", job.run),
               tuple(given.get("paths", job.paths)),
               tuple(given.get("needs", job.needs)), given.get("why", ""),
               given.get("minutes", job.minutes), given.get("first", False))


class Table:
    """The table, by workflow, job, step and image."""

    def __init__(self, given: dict) -> None:
        """Take the parsed file."""
        self.setup = set(given.get("setup", ()))
        self.prepare = set(given.get("prepare", ()))
        self.others = given.get("workflows", {})
        self.given = {name: jobs for name, jobs in given.items()
                      if isinstance(jobs, dict) and name != "workflows"}

    def job(self, workflow: str, job: str) -> Row:
        """The row of a job; exits when there is none."""
        try:
            return row(self.given[workflow][job])
        except KeyError:
            sys.exit(f"rc: tools/checks.toml has no [{workflow}.{job}]; "
                     "tools/rc list --check names every gap")

    def step(self, workflow: str, step: rc_ci.Step) -> Row:
        """The row of a step: its own over its job's."""
        whole = self.job(workflow, step.job)
        own = self.given[workflow][step.job].get("steps", {}).get(step.name)
        return whole if own is None else row(own, whole)

    def image(self, image: rc_ci.Image) -> Row:
        """The row of an image: its own over its job's."""
        whole = self.job(image.workflow, image.job)
        own = self.given[image.workflow][image.job].get("images", {}).get(
            image.name)
        return whole if own is None else row(own, whole)

    def jobs(self) -> list[tuple[str, str, Row]]:
        """Every job, as workflow, job and row."""
        return [(workflow, job, row(given))
                for workflow, jobs in self.given.items()
                for job, given in jobs.items()]


def load(path: pathlib.Path = TABLE) -> Table:
    """Read the table."""
    return Table(tomllib.loads(path.read_text(encoding="utf-8")))


def is_code(paths: list[str]) -> bool:
    """Whether one of @p paths is C code or decides how it is built."""
    return any(CODE.search(path) for path in paths)


def touched(changed: list[str]) -> set[str]:
    """The words of ``paths`` that stand for a list and hold @p changed.

    Args:
        changed: The changed files.

    Returns:
        ``code``, ``pages:...`` and ``image:...``, each when a file is in it.
    """
    out = {"code"} if is_code(changed) else set()
    out |= {word for word, paths in PAGES.items()
            if any(pages_changes.matches(name, paths) for name in changed)}
    areas = ci_changes.affected(changed, {
        area: ci_changes.reads(area) for area in ci_changes.AREAS})[0]
    return out | {f"image:{area}" for area in areas}


def reached(paths: tuple[str, ...], changed: list[str], words: set[str]
            ) -> bool:
    """Whether a change concerns a row.

    Args:
        paths: The row's paths.
        changed: The changed files.
        words: What touched() gives for them.

    Returns:
        True when a word is among the paths or a path holds a file.
    """
    return any(path in words or ci_changes.under(name, (path,))
               for path in paths for name in changed)


# -- The drift ------------------------------------------------------------

def bad_words(where: str, given: dict, whole: Row, needs: set[str],
              root: pathlib.Path) -> list[str]:
    """What is wrong in one entry of the table by itself."""
    out = [f"{where}: unknown word {word!r}" for word in given
           if word not in WORDS]
    this = row(given, whole)
    if this.run not in RUNS:
        out.append(f"{where}: run is {this.run!r}, not one of "
                   + ", ".join(RUNS))
    if (this.run == "never") != bool(this.why):
        out.append(f"{where}: " + (
            "why is missing" if this.run == "never" else
            "why stands beside a check that runs"))
    if this.run == "changed" and not this.paths:
        out.append(f"{where}: runs on a change and has no paths")
    out += [f"{where}: unknown need {need!r}" for need in this.needs
            if need not in needs]
    known = {"code", *PAGES, *(f"image:{area}" for area in ci_changes.AREAS)}
    out += [f"{where}: {path!r} is no list and not in the tree"
            for path in given.get("paths", ())
            if path not in known and not (root / path).exists()]
    return out


def step_gap(step: rc_ci.Step, table: Table, has_images: bool) -> bool:
    """Whether a step is neither a check, nor setup, nor in the table."""
    if step.name in table.setup | table.prepare:
        return False
    if not has_images:
        return not CHECK.search(step.script)
    return any(not IMAGE_LINE.match(line)
               for line in rc_ci.commands(step.script))


def drift(needs: set[str], held: set[tuple[str, str]],
          folder: pathlib.Path = rc_ci.WORKFLOWS, table: Table | None = None,
          root: pathlib.Path = REPO) -> list[str]:
    """Hold the table to the workflows.

    Args:
        needs: The keys a row can name in ``needs``.
        held: The steps of ci.yml rc.py names itself, as (job, step).
        folder: The workflows.
        table: The table; the one of the tree when None.
        root: The repository root, for the paths.

    Returns:
        One line for each gap.
    """
    table = table or load()
    images = rc_ci.images(folder)
    files = {path.stem: rc_ci.load(path.name, folder)
             for path in sorted(folder.glob("*.yml"))}
    out = [f"[{name}]: no workflow {name}.yml"
           for name in (*table.given, *table.others) if name not in files]
    seen = set()
    for name, workflow in files.items():
        if name in table.others:
            continue
        steps = rc_ci.script_steps(workflow)
        for job in workflow["jobs"]:
            where = f"[{name}.{job}]"
            given = table.given.get(name, {}).get(job)
            mine = [step for step in steps if step.job == job]
            seen |= {step.name for step in mine}
            if given is None:
                if mine:
                    out.append(f"{where}: missing in tools/checks.toml")
                continue
            whole = row(given)
            out += bad_words(where, given, Row(), needs, root)
            built = {image.name for image in images.values()
                     if (image.workflow, image.job) == (name, job)}
            for kind, known in (("steps", {step.name for step in mine}),
                                ("images", built)):
                for entry, words in given.get(kind, {}).items():
                    at = f"[{name}.{job}.{kind}.{entry!r}]"
                    if entry not in known:
                        out.append(f"{at}: the job has no such {kind[:-1]}")
                    out += bad_words(at, words, whole, needs, root)
            if whole.run == "never":
                continue
            out += [f"{where}: the step {step.name!r} is neither a check nor "
                    "in tools/checks.toml" for step in mine
                    if step.name not in given.get("steps", {})
                    and (name != "ci" or (job, step.name) not in held)
                    and step_gap(step, table, bool(built))]
        for job in table.given.get(name, {}):
            if job not in workflow["jobs"]:
                out.append(f"[{name}.{job}]: no such job in {name}.yml")
    out += [f"setup and prepare: no step {name!r} in a workflow"
            for name in sorted((table.setup | table.prepare) - seen)]
    return out
