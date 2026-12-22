"""ci.yml: the pinned analyser and the jobs a merge waits for.

SPDX-License-Identifier: MIT
"""

import pathlib
import re

import pytest

REPO = pathlib.Path(__file__).resolve().parent.parent.parent
CI = (REPO / ".github" / "workflows" / "ci.yml").read_text(encoding="utf-8")


def job(name):
    """Return the text of one job of ci.yml.

    Args:
        name: The job's id, as under `jobs:`.

    Returns:
        The lines from the id to the next job's id.
    """
    m = re.search(rf"^  {re.escape(name)}:\n(.*?)(?=^  [a-z][\w-]*:\n|\Z)",
                  CI, re.M | re.S)
    assert m, f"no job {name} in ci.yml"
    return m.group(1)


def test_clang_tidy_is_pinned_by_release_and_hash():
    """The runner's package moves with its image; the wheel does not."""
    analysis = job("analysis")
    assert re.search(r"CLANG_TIDY_VERSION: \d+\.\d+\.\d+\n", analysis)
    assert re.search(r"CLANG_TIDY_SHA256: [0-9a-f]{64}\n", analysis)
    assert "--require-hashes" in analysis
    assert not re.search(r"apt-get install[^\n]*clang-tidy", analysis)


@pytest.mark.parametrize("page", ["CONTRIBUTING.md", "STATUS.md",
                                  "docs/Building.md", "docs/Building-de.md"])
def test_the_pages_name_the_pinned_clang_tidy_release(page):
    """A local run with another release finds other things."""
    [version] = re.findall(r"CLANG_TIDY_VERSION: ([\d.]+)", CI)
    text = (REPO / page).read_text(encoding="utf-8")
    stated = set(re.findall(r"clang-tidy(?: |==)(\d+\.\d+\.\d+)", text))
    assert stated == {version}


def test_no_required_job_waits_for_codecov():
    """The coverage gate runs offline; an outage of Codecov blocks nothing.

    host-tests is the job the branch ruleset requires; it needs the five
    host jobs, and none of them uploads.
    """
    needs = re.search(r"needs: \[([^\]]*)\]", job("host-tests")).group(1)
    names = [n.strip() for n in needs.split(",")]
    assert "coverage-upload" not in names
    for name in names:
        assert "codecov/codecov-action" not in job(name), name
    assert "python3 tools/coverage.py --check " in job("host-coverage")
    assert "codecov/codecov-action" in job("coverage-upload")


def test_the_coverage_check_is_the_same_on_every_event():
    """A pull request that passes the check holds on main."""
    coverage = job("host-coverage")
    assert "github.event_name ==" not in coverage
    assert "$EVENT" not in coverage
    assert coverage.count("tools/coverage.py --check") == 1


def test_the_coverage_table_reaches_the_artifact_and_the_summary():
    """The table per file is in no page; both also after a failed check."""
    coverage = job("host-coverage")
    assert "--json coverage.json" in coverage
    assert "--table coverage.md" in coverage
    summary = coverage.split("coverage.md >> \"$GITHUB_STEP_SUMMARY\"")[0]
    assert "if: always()" in summary[summary.rindex("- name:"):]
    upload = coverage.split("          name: coverage\n")[0]
    assert "if: always()" in upload[upload.rindex("- uses:"):]
    files = coverage.split("          name: coverage\n")[1].split("- ")[0]
    assert "            coverage.json\n            coverage.md\n" in files


@pytest.mark.parametrize("name, build, limit", [
    ("host-build", "build", ""),
    ("host-sanitizers", "build-san", "--timeout 240 ")])
def test_ctest_runs_the_whole_suite_in_parallel(name, build, limit):
    """Every test, one job a processor."""
    text = re.sub(r"\s*\\\n\s*", " ", job(name))
    assert re.findall(r"^ *(ctest .*)$", text, re.M) == [
        f'ctest --test-dir test/host/{build} -j"$(nproc)" '
        f'{limit}--output-on-failure']


def test_the_frame_cost_job_holds_the_ceilings_in_one_call():
    """One build of the bench, one measurement a mode."""
    assert re.findall(r"^        run: (.*frame_cost.*)$", job("host-frames"),
                      re.M) == ["python3 tools/frame_cost.py --check"]


@pytest.mark.parametrize("name", ["cppcheck-shared", "cppcheck-firmware"])
def test_only_main_saves_the_cppcheck_directory(name):
    """No other branch can restore what a pull request saves."""
    text = job(name)
    assert text.count("actions/cache/restore@") == 1
    save = text.split("- name: Save the cppcheck build directory\n")[1]
    assert save.startswith("        if: (success() || failure()) && "
                           "github.ref == 'refs/heads/main'\n")
    assert "actions/cache/save@" in save
