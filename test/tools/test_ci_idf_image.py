"""A job that builds in the ESP-IDF container pulls its image with retries.

espressif/esp-idf-ci-action pulls its image once, so one 502 of Docker Hub
fails the job.  .github/actions/idf-image pulls it before, with retries.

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
