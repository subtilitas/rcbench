#!/usr/bin/env python3
"""Build and run a part of the host suite.

    python3 tools/suite_shards.py run BUILD [--shard I/N] [-j JOBS]
    python3 tools/suite_shards.py list BUILD [--shard I/N]

BUILD is a configured build folder of test/host, of the Ninja generator: its
targets are the files the build makes, and it builds several at a time where
the makefiles of CMake take one after the other.
``run`` builds the programs the tests of the part run, then runs these
tests.  ``list`` prints the tests and, after an empty line, the targets.
Without --shard the part is the whole suite.

There is no list to keep.  The tests and the programs each one names are
those CMake wrote to BUILD/CTestTestfile.cmake.  The tests go to the parts
in turn, by name, so neighbours such as servo_limrun_* are apart.  Tests that
hand files to each other (CTest fixtures, DEPENDS) stay in one part.  Every
part computes the same division from the same tree, and a test is in exactly
one of them.  ``run`` stops before the build when CTest would run
another set than the part.

A program no test names (lzlit_cli) is not built here; the job `host-build`
of ci.yml builds every target.

SPDX-License-Identifier: MIT
"""

from __future__ import annotations

import argparse
import dataclasses
import json
import pathlib
import re
import subprocess
import sys

from ci_shards import parse_shard

# add_test([=[name]=] "program" "argument" ...), or the name as it is.
ADD_TEST = re.compile(r"^add_test\((?:\[(=*)\[(.*?)\]\1\]|(\S+)) (.*)\)$",
                      re.M)
WORD = re.compile(r'"((?:[^"\\]|\\.)*)"')
# The properties that tie a test to another one.
FIXTURES = ("FIXTURES_SETUP", "FIXTURES_REQUIRED", "FIXTURES_CLEANUP")


class SuiteError(Exception):
    """The build folder does not say what a part needs."""


@dataclasses.dataclass(frozen=True)
class Test:
    """A test: its name, the targets it runs, what ties it to others."""

    name: str
    targets: tuple[str, ...]
    ties: tuple[str, ...]


def call(*command: str) -> str:
    """The output of a command; SuiteError when it fails."""
    done = subprocess.run(command, capture_output=True, text=True,
                          check=False)
    if done.returncode:
        raise SuiteError(f"{command[0]}: {done.stderr.strip()}")
    return done.stdout


def programs(testfile: str) -> dict[str, list[str]]:
    """The command line of each test in the text of a CTestTestfile.cmake."""
    return {m[2] if m[2] is not None else m[3]:
            [re.sub(r"\\(.)", r"\1", word) for word in WORD.findall(m[4])]
            for m in ADD_TEST.finditer(testfile)}


def targets_of(words: list[str], build: pathlib.Path, known: set[str]
               ) -> list[str]:
    """The targets a test's command line names.

    Args:
        words: The command line.
        build: The build folder.
        known: The files the build makes, from the build folder.

    Returns:
        The names of the targets the command line builds.

    Raises:
        SuiteError: The program is in the build folder and no target.
    """
    out = []
    for at, word in enumerate(words):
        path = pathlib.Path(word)
        if not path.is_relative_to(build):
            continue
        name = path.relative_to(build).as_posix()
        if name in known:
            out.append(name)
        elif at == 0:
            raise SuiteError(f"{word}: no target of the build makes it")
        # Any other path is a folder the test writes or reads.
    return out


def read_suite(build: pathlib.Path) -> list[Test]:
    """The tests of a configured build folder."""
    build = build.resolve()
    shown = json.loads(call("ctest", "--test-dir", str(build),
                            "--show-only=json-v1"))["tests"]
    lines = programs((build / "CTestTestfile.cmake").read_text(
        encoding="utf-8"))
    names = [test["name"] for test in shown]
    if sorted(lines) != sorted(names):
        raise SuiteError(
            "CTest and CTestTestfile.cmake name other tests: "
            + ", ".join(sorted(set(lines) ^ set(names)) or ["one twice"]))
    known = {line.rpartition(": ")[0] for line in call(
        "ninja", "-C", str(build), "-t", "targets", "all").splitlines()}
    out = []
    for test in shown:
        given = {p["name"]: p["value"] for p in test.get("properties", [])}
        ties = [f"fixture {name}" for key in FIXTURES
                for name in given.get(key, [])]
        ties += [f"test {name}" for name in given.get("DEPENDS", [])]
        out.append(Test(test["name"], tuple(targets_of(
            lines[test["name"]], build, known)), tuple(ties)))
    return out


def divide(tests: list[Test], count: int) -> list[list[Test]]:
    """Divide the tests into @p count parts, tied ones together.

    Returns:
        The parts, each in the order of the names.
    """
    group = {f"test {test.name}": [test] for test in tests}
    for test in tests:
        for tie in test.ties:
            mine = group[f"test {test.name}"]
            other = group.setdefault(tie, mine)
            if other is not mine:
                mine += other
                group.update(dict.fromkeys(
                    [key for key, value in group.items() if value is other],
                    mine))
    seen: set[int] = set()
    whole = []
    for test in sorted(tests, key=lambda test: test.name):
        mine = group[f"test {test.name}"]
        if id(mine) not in seen:
            seen.add(id(mine))
            whole.append(mine)
    return [sorted((test for one in whole[at::count] for test in one),
                   key=lambda test: test.name) for at in range(count)]


def part(build: pathlib.Path, index: int, count: int
         ) -> tuple[list[str], list[str]]:
    """The names of the tests of part @p index, and the targets they need."""
    tests = divide(read_suite(build), count)[index - 1]
    if not tests:
        raise SuiteError(f"part {index}/{count} has no test")
    return ([test.name for test in tests],
            sorted({name for test in tests for name in test.targets}))


def run(build: pathlib.Path, index: int, count: int, jobs: int) -> int:
    """Build and run a part; returns the exit status."""
    names, targets = part(build, index, count)
    print(f"part {index}/{count}: {len(names)} tests, {len(targets)} targets",
          flush=True)
    chosen = build / f"part-{index}-of-{count}.txt"
    chosen.write_text("".join(f"{name}\n" for name in names),
                      encoding="utf-8")
    ctest = ["ctest", "--test-dir", str(build),
             "--tests-from-file", str(chosen.resolve())]
    shown = json.loads(call(*ctest, "--show-only=json-v1"))["tests"]
    got = {test["name"] for test in shown}
    if got != set(names):
        raise SuiteError("CTest would run another part: "
                         + ", ".join(sorted(got ^ set(names))))
    if targets:
        done = subprocess.run(
            ["cmake", "--build", str(build), "-j", str(jobs), "--target",
             *targets], check=False)
        if done.returncode:
            return done.returncode
    return subprocess.run([*ctest, "-j", str(jobs), "--output-on-failure"],
                          check=False).returncode


def main(argv: list[str] | None = None) -> int:
    """Run the command line; returns the exit status."""
    ap = argparse.ArgumentParser(description="Build and run a part of the "
                                             "host suite.")
    ap.add_argument("command", choices=("run", "list"))
    ap.add_argument("build", type=pathlib.Path, metavar="BUILD")
    ap.add_argument("--shard", type=parse_shard, default=(1, 1),
                    metavar="I/N")
    ap.add_argument("-j", dest="jobs", type=int, default=1, metavar="JOBS")
    args = ap.parse_args(argv)
    try:
        if args.command == "run":
            return run(args.build, *args.shard, args.jobs)
        names, targets = part(args.build, *args.shard)
        print("\n".join([*names, "", *targets]))
    except (SuiteError, OSError) as error:
        print(f"suite_shards: {error}", file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
