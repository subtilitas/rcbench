#!/usr/bin/env python3
"""``rc check --changed``: the jobs of CI a change concerns, cheap ones first.

The order:

1. the comments of the changed C files against the base (doc_check.py), and
   cppcheck over the changed C files, those of the tests included, with the
   options of CI, the style class among them;
2. the checks of every change, in parallel;
3. the jobs whose paths in tools/checks.toml hold a changed file, from the
   shortest to the longest: the host suite, clang-tidy, the web pages with
   their browser tests, the images, the sanitizers and cppcheck over all
   files.

A failure in 1 or 2 ends the run, and what 3 would have run counts as not
run.  A job that takes 5min or more on CI's runner says so before it starts.

At the end stands what did not run: what this machine lacks, a case a test
run skipped, a job whose job before it failed (exit status 2), then what is
left to CI by tools/checks.toml, and the jobs the change does not concern
(neither changes the exit status).

SPDX-License-Identifier: MIT
"""

from __future__ import annotations

import concurrent.futures
import dataclasses
import pathlib
import re
import shutil
import subprocess
import sys
import tempfile
from collections.abc import Callable

import rc
import rc_ci
import rc_table


@dataclasses.dataclass(frozen=True)
class Item:
    """One thing step 3 runs."""

    name: str
    minutes: int
    start: Callable[[rc.Run], None]
    # How many builds of that length it is.
    count: int = 1


# -- cppcheck over the changed files --------------------------------------

def cppcheck_changed(run: rc.Run, changed: list[str]) -> None:
    """Run cppcheck over the changed files of its list, with CI's options.

    A header is read with the files that include it, by the full run.
    """
    names = [name for name in shard_files("cppcheck") if name in changed]
    if not names:
        print("skipped         cppcheck: no file it reads changed")
        return
    files = run.own / "cppcheck-files"
    files.write_text("\n".join(names) + "\n", encoding="utf-8", newline="\n")
    run.step(f"cppcheck over {len(names)} changed files, tests included",
             'python3 tools/ci_shards.py options > "$RUNNER_TEMP/options"\n'
             'cppcheck -j "$(nproc)" $(cat "$RUNNER_TEMP/options" '
             '"$RC_OWN/cppcheck-files")')


def shard_files(analyser: str) -> list[str]:
    """The files CI gives @p analyser."""
    return subprocess.run(
        [sys.executable, str(rc.TOOLS / "ci_shards.py"), "files", analyser],
        cwd=rc.REPO, capture_output=True, text=True, check=True
        ).stdout.split()


# -- The jobs of the web pages --------------------------------------------

def npm_is_current(folder: pathlib.Path) -> bool:
    """Whether ``npm ci`` ran in @p folder after its lock file changed."""
    made = folder / "node_modules" / ".package-lock.json"
    lock = folder / "package-lock.json"
    return (made.exists() and lock.exists()
            and made.stat().st_mtime >= lock.stat().st_mtime)


def before(body: dict) -> list[str]:
    """The jobs a job waits for."""
    return re.findall(r"[\w-]+", str(body.get("needs") or ""))


def job_steps(table: rc_table.Table, workflow: str, steps: list[rc_ci.Step],
              job: str, words: set[str]) -> list[rc_ci.Step]:
    """The steps of a job that rc runs, in their order.

    Args:
        table: tools/checks.toml.
        workflow: The workflow file without its suffix.
        steps: Its steps.
        job: The job.
        words: What rc_table.touched() gives for the change.

    Returns:
        The steps without those that set a runner up, those left to CI and
        those CI runs for a full run of pages.yml alone.
    """
    return [step for step in steps
            if step.job == job and step.name not in table.setup
            and table.step(workflow, step).run != "never"
            and ("outputs.full" not in step.when or "pages:full" in words)]


def job_item(table: rc_table.Table, workflow: str, parsed: dict, job: str,
             words: set[str], ended_badly: set[str]) -> Item:
    """Make the item of a job whose steps follow each other.

    Args:
        table: tools/checks.toml.
        workflow: The workflow file without its suffix.
        parsed: The workflow.
        job: The job.
        words: What rc_table.touched() gives for the change.
        ended_badly: The jobs that did not pass; a job adds itself.

    Returns:
        The item.
    """
    row = table.job(workflow, job)
    steps = job_steps(table, workflow, rc_ci.script_steps(parsed), job, words)

    def start(run: rc.Run) -> None:
        if lost := [name for name in before(parsed["jobs"][job])
                    if name in ended_badly]:
            ended_badly.add(job)
            run.skip(job, f"the job {lost[0]} before it did not pass")
            return
        if lacking := [need for need in rc.needs() if need.key in row.needs
                       and not rc.present(need)]:
            ended_badly.add(job)
            run.skip(job, "", lacking)
            return
        run.announce(job, row.minutes)
        temp = run.own / f"job-{job}"
        temp.mkdir()
        for at, step in enumerate(steps):
            cwd = rc.REPO / step.folder
            if step.script.strip() == "npm ci" and npm_is_current(cwd):
                continue
            script, env = rc.here(dataclasses.replace(
                step, script=rc.without_setup(step.script)), run.base)
            if not run.step(f"{job}: {step.name}", script,
                            {**env, "RUNNER_TEMP": rc.posix(temp)}, cwd):
                ended_badly.add(job)
                for rest in steps[at + 1:]:
                    run.skip(f"{job}: {rest.name}",
                             "the step before it did not pass")
                break
        shutil.rmtree(temp, ignore_errors=True)
    return Item(job, row.minutes, start)


def in_order(jobs: list[str], bodies: dict) -> list[str]:
    """@p jobs, each behind the ones it waits for."""
    out: list[str] = []

    def add(job: str) -> None:
        for one in before(bodies[job]):
            if one in jobs:
                add(one)
        if job not in out:
            out.append(job)
    for job in jobs:
        add(job)
    return out


# -- The plan -------------------------------------------------------------

@dataclasses.dataclass
class Plan:
    """What a change starts, and what it leaves out."""

    text: list[rc_ci.Step]
    first: list[rc_ci.Step]
    items: list[Item]
    left: list[str]
    beside: list[str]


def make_plan(changed: list[str], table: rc_table.Table) -> Plan:
    """Decide what runs.

    Args:
        changed: The changed files.
        table: tools/checks.toml.

    Returns:
        The plan; a job of the table is in exactly one of its parts, but for
        the jobs of ci.yml that join others.
    """
    words = rc_table.touched(changed)

    def hit(row: rc_table.Row) -> bool:
        return rc_table.reached(row.paths, changed, words)
    parsed = {name: rc_ci.load(f"{name}.yml") for name in table.given}
    text, held = rc.plan(rc_ci.script_steps(parsed["ci"]), table)
    images = [image for image in rc_ci.images().values()
              if hit(table.image(image))]
    wanted = [image for image in images if table.image(image).run != "never"]
    items, beside, chains = [], [], {}
    built = {(image.workflow, image.job)
             for image in rc_ci.images().values()}
    heavy = {job for job, _ in held}
    for workflow, job, row in table.jobs():
        if row.run != "changed":
            continue
        if not hit(row):
            beside.append(job if workflow in ("ci", "pages", job) else
                          f"{workflow} {job}")
        elif (workflow, job) not in built and (workflow != "ci"
                                               or job not in heavy):
            chains.setdefault(workflow, []).append(job)
    for group in (rc.SUITE, *rc.ANALYSERS):
        if group[-1][0] in beside:
            continue
        name = held[group[-1]].name
        minutes = table.step("ci", held[group[-1]]).minutes
        if group is rc.SUITE:
            items.append(Item(name, minutes, lambda run, m=minutes: run.ci(
                held[rc.SUITE[0]], None, m)))
        elif group is rc.ANALYSERS[0]:
            items.append(Item("clang-tidy over the changed files", minutes,
                              lambda run: rc.tidy(run, held, changed)))
        else:
            items.append(Item(name, minutes, lambda run, g=group: rc.analyse(
                run, held, g, table)))
    for workflow, jobs in chains.items():
        bad: set[str] = set()
        chain = [job_item(table, workflow, parsed[workflow], job, words, bad)
                 for job in in_order(jobs, parsed[workflow]["jobs"])]
        # A job stays behind the ones it waits for, however short it is.
        at = {item.name: item.minutes for item in chain}
        for item in chain:
            at[item.name] = max([at[item.name], *(
                at[one] for one in before(parsed[workflow]["jobs"][item.name])
                if one in at)])
            items.append(dataclasses.replace(item, minutes=at[item.name]))
    if wanted:
        items.append(Item(
            "the images " + ", ".join(image.name for image in wanted),
            max(table.image(image).minutes for image in wanted),
            lambda run: rc.check_images(
                run, wanted, lambda image: table.image(image).minutes),
            len(wanted)))
    # One without a figure is shorter than LONG.
    items.sort(key=lambda item: (item.minutes or rc.LONG - 1) * item.count)
    return Plan([step for step in text if not table.step("ci", step).first],
                [step for step in text if table.step("ci", step).first],
                items, left_to_ci(table, parsed, hit, images), beside)


def left_to_ci(table: rc_table.Table, parsed: dict, hit, images) -> list[str]:
    """What the change concerns and rc leaves to CI, with the reason.

    Args:
        table: tools/checks.toml.
        parsed: The workflows.
        hit: Whether the change concerns a row.
        images: The images it concerns.

    Returns:
        One line for each reason of a job.
    """
    found: dict[tuple[str, str], list[str]] = {}
    for workflow, job, row in table.jobs():
        if row.run == "never":
            if hit(row):
                found.setdefault((workflow, row.why), []).append(job)
            continue
        for step in rc_ci.script_steps(parsed[workflow]):
            own = table.step(workflow, step)
            if step.job == job and own.run == "never" and hit(own):
                found.setdefault((workflow, own.why), []).append(step.name)
    for image in images:
        own = table.image(image)
        if own.run == "never":
            found.setdefault((image.workflow, own.why), []).append(
                f"image {image.name}")
    return [f"{workflow}.yml, {'; '.join(names)}: {why}"
            for (workflow, why), names in found.items()]


# -- The run --------------------------------------------------------------

def print_rest(plan: Plan) -> None:
    """Name what is left to CI and what the change does not concern."""
    for line in plan.left:
        print(f"left to CI: {line}")
    if plan.beside:
        print("not concerned by the change: " + ", ".join(plan.beside))


def print_plan(plan: Plan, changed: list[str], base: str) -> None:
    """Name what would run, in its order."""
    print(f"{len(changed)} files differ from {base}")
    for step in plan.first:
        print(f"first: {step.name}")
    if rc_table.is_code(changed):
        print("first: cppcheck over the changed files, tests included")
    print(f"then: {len(plan.text)} checks of every change (rc list checks)")
    for item in plan.items:
        long = (f": up to {item.minutes}min{' each' * (item.count > 1)} on "
                "CI's runner")
        print(f"then: {item.name}{long if item.minutes >= rc.LONG else ''}")
    print_rest(plan)


def run_plan(run: rc.Run, plan: Plan, changed: list[str]) -> None:
    """Run the plan; a failure before the long part ends it."""
    table = rc_table.load()
    for step in plan.first:
        run.ci(step)
    if rc_table.is_code(changed):
        cppcheck_changed(run, changed)
    if not run.failed:
        # The tools' tests take the longest, so they start first.
        text = sorted(plan.text, key=lambda s: "-m pytest" not in s.script)
        with concurrent.futures.ThreadPoolExecutor(
                min(run.jobs, rc.TEXT_JOBS)) as pool:
            waiting = [pool.submit(
                run.ci, step, None, table.step("ci", step).minutes
                if "-m pytest" in step.script else 0) for step in text]
            for one in waiting:
                one.result()
    elif plan.text:
        run.skip(f"{len(plan.text)} checks of every change",
                 "a check above failed")
    if run.failed:
        for item in plan.items:
            run.skip(item.name, "a check above failed")
        return
    for item in plan.items:
        item.start(run)


def check(args, changed: list[str]) -> int:
    """``rc check --changed`` and ``rc check --plan``.

    Args:
        args: The command line.
        changed: The files that differ from the base.

    Returns:
        The exit status.
    """
    plan = make_plan(changed, rc_table.load())
    if args.plan:
        print_plan(plan, changed, args.base)
        return 0
    own = pathlib.Path(tempfile.mkdtemp(prefix="rc-check-"))
    run = rc.Run(own, args.jobs, args.base)
    try:
        run_plan(run, plan, changed)
        print_rest(plan)
        return run.finish()
    finally:
        rc.clear(run)
