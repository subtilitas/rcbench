"""A job that builds in the ESP-IDF container pulls its image with retries.

espressif/esp-idf-ci-action pulls its image once, so one 502 of Docker Hub
fails the job.  .github/actions/idf-image pulls it before, with retries.

The action puts its ``command`` inside ``bash -c '...'``, so a single quote
in it ends that string and the shell reads the rest as its own words.

SPDX-License-Identifier: MIT
"""

import os
import pathlib
import subprocess
import sys

import pytest

REPO = pathlib.Path(__file__).resolve().parent.parent.parent
sys.path.insert(0, str(REPO / "tools"))
import rc_ci  # noqa: E402

ACTION = REPO / ".github" / "actions" / "idf-image" / "action.yml"
BUILDER = "espressif/esp-idf-ci-action@"
PULL = "./.github/actions/idf-image"


def idf_jobs():
    """(workflow, job, steps) of every job with a step in the container."""
    found = []
    for path in sorted((REPO / ".github" / "workflows").glob("*.yml")):
        jobs = rc_ci.parse(path.read_text(encoding="utf-8"))["jobs"]
        for name, job in jobs.items():
            steps = job.get("steps", [])
            if any(s.get("uses", "").startswith(BUILDER) for s in steps):
                found.append((path.name, name, steps))
    return found


def test_the_jobs_are_found():
    """The four workflows that build ESP-IDF images, and no other."""
    assert {workflow for workflow, _, _ in idf_jobs()} == {
        "c6.yml", "dial.yml", "node.yml", "panel.yml"}


@pytest.mark.parametrize("workflow, name, steps", idf_jobs())
def test_the_image_is_pulled_before_the_first_build(workflow, name, steps):
    """The pull stands first and names the version the builds use."""
    uses = [s.get("uses", "") for s in steps]
    first = next(i for i, u in enumerate(uses) if u.startswith(BUILDER))
    assert PULL in uses[:first], f"{workflow}: {name}"
    pull = steps[uses.index(PULL)]
    # release.yml can check out a tag that has no such action.
    assert pull["if"] == (
        "hashFiles('.github/actions/idf-image/action.yml') != ''")
    pulled = pull["with"]["version"]
    built = {s["with"]["esp_idf_version"] for s in steps
             if s.get("uses", "").startswith(BUILDER)}
    assert built == {pulled}, f"{workflow}: {name}"


def action_line(command):
    """The shell line the action makes of a command, without the docker."""
    return f"/bin/bash -c '{command}'"


def quoted(steps):
    """The names of the container steps whose command has a single quote."""
    return [s["name"] for s in steps
            if s.get("uses", "").startswith(BUILDER)
            and "'" in s["with"]["command"]]


@pytest.mark.parametrize("workflow, name, steps", idf_jobs())
def test_no_command_ends_the_quotes_of_the_action(workflow, name, steps):
    """The command stands inside the action's single quotes."""
    assert not quoted(steps), f"{workflow}: {name}: use double quotes"


def test_a_single_quote_in_a_command_is_found():
    """And only in a step of this action."""
    steps = [
        {"name": "bad", "uses": BUILDER + "v1",
         "with": {"command": "ctest -R '^(a|b)$'"}},
        {"name": "good", "uses": BUILDER + "v1",
         "with": {"command": 'ctest -R "^(a|b)$"'}},
        {"name": "other", "uses": "actions/checkout@v6",
         "with": {"command": "echo 'a'"}},
        {"name": "run", "run": "echo 'a'"}]
    assert quoted(steps) == ["bad"]


@pytest.mark.parametrize("quote, code", [("'", 2), ('"', 0)])
def test_the_shell_refuses_the_single_quotes(quote, code):
    """What bash makes of a regex in either quotes: the reason for it."""
    command = f"printf %s {quote}^(a|b)${quote}"
    done = subprocess.run(["bash", "-c", action_line(command)],
                          capture_output=True, text=True, check=False)
    assert done.returncode == code, done.stderr
    assert done.stdout == ("^(a|b)$" if code == 0 else "")


def test_the_suites_on_fatfs_fail_the_step_when_none_is_found():
    """A regex that matches nothing leaves ctest at 0, so it needs the flag."""
    commands = [s["with"]["command"] for _, _, steps in idf_jobs()
                for s in steps if s.get("uses", "").startswith(BUILDER)]
    tests = [c for c in commands if "ctest" in c]
    assert tests
    assert all("--no-tests=error" in c for c in tests)


def run_action(tmp_path, failures):
    """Run the action's script with a docker that fails that many times."""
    action = rc_ci.parse(ACTION.read_text(encoding="utf-8"))
    [step] = action["runs"]["steps"]
    count = tmp_path / "count"
    count.write_text("0")
    for name, body in {
        "docker": f'n=$(cat {count}); echo $((n + 1)) > {count}\n'
                  f'echo "$*" >> {tmp_path}/calls\n[ "$n" -ge {failures} ]\n',
        "sleep": "exit 0\n",
    }.items():
        tool = tmp_path / name
        tool.write_text("#!/bin/sh\n" + body)
        tool.chmod(0o755)
    env = dict(os.environ, PATH=f"{tmp_path}:{os.environ['PATH']}",
               IMAGE="espressif/idf:v6.1")
    done = subprocess.run(["bash", "-e", "-c", step["run"]], env=env,
                          capture_output=True, text=True, check=False)
    return done, int(count.read_text())


@pytest.mark.parametrize("failures, attempts, code", [
    (0, 1, 0), (1, 2, 0), (3, 4, 0), (4, 4, 1)])
def test_a_failed_pull_is_tried_again(tmp_path, failures, attempts, code):
    """Up to 4 attempts; the job fails after the fourth."""
    done, pulls = run_action(tmp_path, failures)
    assert (pulls, done.returncode) == (attempts, code), done.stdout
    calls = (tmp_path / "calls").read_text().splitlines()
    assert set(calls) == {"pull --quiet espressif/idf:v6.1"}
    assert ("::error::" in done.stdout) == (code == 1)
