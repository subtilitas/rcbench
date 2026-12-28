"""ci.yml: the pinned analyser and the jobs a merge waits for.

SPDX-License-Identifier: MIT
"""

import os
import pathlib
import re
import subprocess
import sys

import pytest

REPO = pathlib.Path(__file__).resolve().parent.parent.parent
WORKFLOWS = REPO / ".github" / "workflows"
CI = (WORKFLOWS / "ci.yml").read_text(encoding="utf-8")

sys.path.insert(0, str(REPO / "tools"))
import ci_changes  # noqa: E402
import rc_ci  # noqa: E402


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
    analysis = job("clang-tidy")
    assert re.search(r"CLANG_TIDY_VERSION: \d+\.\d+\.\d+\n", analysis)
    assert re.search(r"CLANG_TIDY_SHA256: [0-9a-f]{64}\n", analysis)
    assert "--require-hashes" in analysis
    assert not re.search(r"apt-get install[^\n]*clang-tidy", analysis)


@pytest.mark.parametrize("page", ["CONTRIBUTING.md", "docs/Building.md",
                                  "docs/Building-de.md"])
def test_the_pages_name_the_pinned_clang_tidy_release(page):
    """A local run with another release finds other things."""
    [version] = re.findall(r"CLANG_TIDY_VERSION: ([\d.]+)", CI)
    text = (REPO / page).read_text(encoding="utf-8")
    stated = set(re.findall(r"clang-tidy(?: |==)(\d+\.\d+\.\d+)", text))
    assert stated == {version}


def test_no_required_job_waits_for_codecov():
    """The coverage gate runs offline; an outage of Codecov blocks nothing.

    host-tests is the job the branch ruleset requires, and no job it needs
    uploads.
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


def hidden_checks(workflow):
    """List the checks of the tree that share a step with another command.

    Args:
        workflow: What rc_ci.load() gives.

    Returns:
        "step: command" of each `python3 tools/x.py --check` in a script of
        several commands.  One that takes a variable needs what its step
        prepared, and is left out.
    """
    out = []
    for step in rc_ci.script_steps(workflow):
        lines = rc_ci.commands(step.script)
        out += [f"{step.name}: {line}" for line in lines
                if len(lines) > 1 and "$" not in line
                and re.search(r"python3 tools/\S+\.py\b.* --check\b", line)]
    return out


def test_every_check_of_the_tree_has_a_step_of_its_own(tmp_path):
    """A local runner takes the one-line steps, and a name says what failed."""
    assert hidden_checks(rc_ci.load("ci.yml")) == []
    one = "        run: python3 tools/gen_log_presets.py --check\n"
    assert one in CI
    (tmp_path / "ci.yml").write_text(CI.replace(one, (
        "        run: |\n"
        "          python3 tools/gen_log_presets.py --check\n"
        "          echo done\n")), encoding="utf-8")
    assert hidden_checks(rc_ci.load("ci.yml", tmp_path)) == [
        "The log viewer's tables match the C sources: "
        "python3 tools/gen_log_presets.py --check"]


def test_ctest_runs_the_whole_suite_in_parallel():
    """Every test, one job a processor; the limit is CMakeLists.txt's."""
    text = re.sub(r"\s*\\\n\s*", " ", job("host-build"))
    assert re.findall(r"^ *(ctest .*)$", text, re.M) == [
        'ctest --test-dir test/host/build -j"$(nproc)" --output-on-failure']


def test_the_sanitizer_jobs_run_every_part_of_the_suite_once():
    """Parts 1 to N of N; tools/suite_shards.py puts a test in one part."""
    text = re.sub(r"\s*\\\n\s*", " ", job("host-sanitizers"))
    parts = re.findall(r"^        shard: \[(.*)\]$", text, re.M)[0].split(", ")
    assert parts == [f"{at}/{len(parts)}" for at in range(1, len(parts) + 1)]
    assert len(parts) > 1
    assert "          SHARD: ${{ matrix.shard }}\n" in text
    assert re.findall(r"^ *(.*suite_shards.*)$", text, re.M) == [
        'python3 tools/suite_shards.py run test/host/build-san '
        '--shard "${SHARD:-1/1}" -j "$(nproc)"']
    assert "-DENABLE_SANITIZERS=ON" in text
    assert "ctest " not in text


def test_valgrind_is_installed_where_a_job_uses_it():
    """It brings the C library's debug files, the slowest download."""
    asks = [name for name in re.findall(r"^  ([a-z][\w-]*):$", CI, re.M)
            if "          valgrind: true\n" in job(name)]
    assert asks == ["host-frames", "tools"]


def test_the_frame_cost_job_holds_the_ceilings_in_one_call():
    """One build of the bench, one measurement a mode."""
    assert re.findall(r"^        run: (.*frame_cost.*)$", job("host-frames"),
                      re.M) == ["python3 tools/frame_cost.py --check"]


@pytest.mark.parametrize("restorer, saver, when", [
    ("cppcheck-shared", "cppcheck", ""),
    ("cppcheck-firmware", "cppcheck-firmware",
     "(success() || failure()) && ")])
def test_only_main_saves_the_cppcheck_directory(restorer, saver, when):
    """No other branch can restore what a pull request saves."""
    assert job(restorer).count("actions/cache/restore@") == 1
    save = job(saver).split("- name: Save the cppcheck build directory\n")[1]
    assert save.startswith(f"        if: {when}"
                           "github.ref == 'refs/heads/main'\n")
    assert "actions/cache/save@" in save
    key = re.compile(r"^          key: (.*)$", re.M)
    assert key.findall(save)[0] == key.findall(job(restorer))[0]
    assert CI.count("uses: actions/cache/save@") == 2


# The checks the branch ruleset requires, by the id of their job.  The names
# are the ruleset's; a job renamed here alone blocks every merge.
REQUIRED = {
    "analysis": "Lint and static analysis",
    "host-tests": "Host suite, coverage and the checks that hold prose to "
                  "the tree",
    "iomcu": "IOmcu (pico-sdk 2.3.0)",
    "cppcheck": "cppcheck",
    "doc-comments": "Doxygen comments",
    "panel": "Panel (ESP-IDF v6.1, ESP32-P4)",
}
# The checks whose jobs depend on the base of the pull request, and what
# follows their name when it is not main.
BASE_BOUND = ("doc-comments", "iomcu", "panel")
OTHER_BASE = ("${{ github.event_name == 'pull_request' && github.base_ref != "
              "'main' && ' (base is not main)' || '' }}")
# What reports and gates nothing.
ADVISORY = {"coverage-upload", "mutation"}
IDS = re.findall(r"^  ([a-z][\w-]*):\n", CI[CI.index("\njobs:\n"):], re.M)
SKIP = "github.event_name != 'pull_request' || github.event.label.name == 'ci'"


def needs_of(name):
    """List the jobs a job of ci.yml needs."""
    m = re.search(r"^    needs: (?:\[([^\]]*)\]|([\w-]+))$", job(name), re.M)
    return re.findall(r"[\w-]+", m[1] or m[2]) if m else []


def condition(name):
    """Return the job-level `if:` of a job of ci.yml, or an empty text."""
    m = re.search(r"^    if: (.*)$", job(name), re.M)
    return m[1] if m else ""


@pytest.mark.parametrize("name, title", REQUIRED.items())
def test_a_required_check_reports_on_every_run(name, title):
    """A skipped required check counts as passed, so none can be skipped."""
    suffix = OTHER_BASE if name in BASE_BOUND else ""
    assert f"    name: {title}{suffix}\n" in job(name)
    assert condition(name) == ("${{ always() }}" if needs_of(name) else "")


@pytest.mark.parametrize("event, base, required", [
    ("push", "", True), ("workflow_dispatch", "", True),
    ("pull_request", "main", True), ("pull_request", "rework-bundle", False)])
@pytest.mark.parametrize("name", BASE_BOUND)
def test_a_run_against_another_base_gives_no_required_check(
        name, event, base, required):
    """The checks of a pull request outlive a change of its base.

    The image jobs a run left out and the lines the Doxygen check read were
    compared with the old base.  GitHub evaluates the name; this evaluates
    the expression the same way.
    """
    title = re.search(r"^    name: (.*)$", job(name), re.M)[1]
    text, expression = re.fullmatch(r"(.*?)\$\{\{ (.*) \}\}", title).groups()
    for old, new in (("github.event_name", repr(event)),
                     ("github.base_ref", repr(base)),
                     ("&&", "and"), ("||", "or")):
        expression = expression.replace(old, new)
    shown = text + eval(expression)  # noqa: S307
    assert (shown == REQUIRED[name]) is required


def test_the_checks_bound_to_the_base_are_those_that_read_it():
    """A join that asks the path table, and a check given the base's name."""
    joins = {name for name in REQUIRED if "changes" in needs_of(name)}
    compare = {name for name in REQUIRED
               if "github.base_ref)" in job(name).split("    steps:\n")[1]}
    assert joins == {"iomcu", "panel"}
    assert compare == {"doc-comments"}
    assert joins | compare == set(BASE_BOUND)


@pytest.mark.parametrize("release, code", [("true", 0), ("false", 2)])
def test_only_a_release_of_an_old_tag_goes_without_the_sram_check(
        tmp_path, release, code):
    """A commit without tools/check_ram.py."""
    iomcu = (WORKFLOWS / "iomcu.yml").read_text(encoding="utf-8")
    step = iomcu.split("- name: Each IOmcu image keeps 4KiB of SRAM\n")[1]
    script = step.split("        run: |\n")[1].split("\n\n")[0]
    done = subprocess.run(["bash", "-e", "-c", script], cwd=tmp_path,
                          env={"RELEASE": release, "PATH": os.environ["PATH"]},
                          capture_output=True, text=True, check=False)
    assert done.returncode == code
    assert ("::notice::" in done.stdout) == (code == 0)


def test_a_docs_run_that_publishes_nothing_enters_no_group():
    """A group on the workflow would drop a waiting publish for it."""
    docs = (WORKFLOWS / "docs.yml").read_text(encoding="utf-8")
    assert not re.search(r"^concurrency:", docs, re.M)
    publish = docs[docs.index("\n  publish:\n"):]
    assert "\n    concurrency:\n      group: docs\n" in publish


def test_every_job_is_behind_a_required_check():
    """A red job outside the advisory ones fails a required check."""
    reached = set(REQUIRED)
    for name in REQUIRED:
        reached |= set(needs_of(name))
    assert set(IDS) - reached == ADVISORY


@pytest.mark.parametrize("name", ["host-tests", "analysis", "cppcheck"])
def test_a_join_of_jobs_that_always_run_takes_success_only(name):
    """These jobs do not depend on what changed: a skipped one is a fault."""
    step = job(name).split("    steps:\n")[1].split("      - ")[1]
    assert "RESULTS: ${{ join(needs.*.result, ' ') }}" in step
    script = step.split("        run: |\n")[1]
    for results, code in (("success success", 0), ("success skipped", 1),
                          ("failure success", 1), ("cancelled", 1)):
        done = subprocess.run(["bash", "-e", "-c", script], check=False,
                              env={"RESULTS": results}, capture_output=True)
        assert done.returncode == code, results
    for need in needs_of(name):
        assert condition(need) == SKIP, need


@pytest.mark.parametrize("name", ["iomcu", "panel"])
def test_a_join_of_image_jobs_asks_the_path_table(name):
    """A skipped image job passes only when `changes` named it."""
    text = job(name)
    assert "changes" in needs_of(name)
    assert "NEEDS: ${{ toJSON(needs) }}" in text
    assert ("        run: |\n"
            "          python3 tools/ci_changes.py --join\n") in text


def test_the_image_jobs_are_the_areas_of_the_path_table():
    """Each area is an output of `changes` and the condition of its job."""
    outputs = re.findall(r"^      ([\w-]+): \$\{\{ steps\.decide\.outputs\."
                         r"([\w-]+) \}\}$", job("changes"), re.M)
    assert outputs == [(area, area) for area in ci_changes.AREAS]
    for area in ci_changes.AREAS:
        assert condition(area) == f"needs.changes.outputs.{area} == 'true'"
        assert set(needs_of(area)) == {"changes",
                                       *ci_changes.NEEDS.get(area, ())}
    assert condition("changes") == SKIP
    assert set(ci_changes.AREAS) <= set(needs_of("panel"))
    assert "          fetch-depth: 2\n" in job("changes")


def test_a_release_builds_with_the_workflows_ci_runs():
    """No image of a release has build steps of its own."""
    release = (WORKFLOWS / "release.yml").read_text(encoding="utf-8")
    assert not re.search(r"idf\.py|cmake |esp-idf-ci-action", release)
    called = set(re.findall(r"uses: \./\.github/workflows/([\w-]+\.yml)",
                            release))
    assert called == {"panel.yml", "iomcu.yml", "c6.yml", "node.yml",
                      "dial.yml"}
    assert called < set(re.findall(
        r"uses: \./\.github/workflows/([\w-]+\.yml)", CI))


def test_ci_builds_the_panel_of_a_release():
    """The variant `release` is one step, the same for CI and a release."""
    panel = (WORKFLOWS / "panel.yml").read_text(encoding="utf-8")
    [variants] = re.findall(r"^        variant: >-\n((?: {10}.*\n)+)", panel,
                            re.M)
    assert " ".join(variants.split()) == (
        "${{ fromJSON(inputs.release && '[\"release\"]' || "
        "'[\"release\", \"default\", \"noinject\", \"console\"]') }}")
    steps = re.split(r"^      - ", panel, flags=re.M)
    build = [step for step in steps if "esp-idf-ci-action" in step
             and "matrix.variant == 'release'" in step]
    assert len(build) == 1
    assert "-D RCBENCH_PERF_LOG=OFF build" in build[0]
    assert "RCBENCH_TOUCH_INJECTOR" not in build[0]
    assert "inputs." not in build[0]
    for tool in ("stack_check.py", "image_slot.py", "check_sdkconfig.py",
                 "psram_bss.py", "check_perf_log.py"):
        ifs = [m[1] if (m := re.search(r"\n        if: (.*)", step)) else ""
               for step in steps if f"python3 tools/{tool} " in step]
        [when] = [when for when in ifs if rc_ci.for_variant(when, "release")]
        assert "inputs." not in when, tool


def test_docs_are_published_from_a_passed_push_run_on_main():
    """The wiki takes no pull request's run and no failed one."""
    docs = (WORKFLOWS / "docs.yml").read_text(encoding="utf-8")
    assert re.search(r"^  workflow_run:\n    workflows: \[CI\]\n"
                     r"    types: \[completed\]\n    branches: \[main\]\n",
                     docs, re.M)
    assert CI.startswith("name: CI\n")
    for part in ("conclusion == 'success'", "event == 'push'",
                 "head_branch == 'main'"):
        assert f"github.event.workflow_run.{part}" in docs


def test_an_action_has_one_version():
    """Two versions of one action are two behaviors to know and to move."""
    versions = {}
    for path in sorted((REPO / ".github").rglob("*.yml")):
        for name, version in re.findall(
                r"^ *(?:- )?uses: ([\w.-]+/[\w./-]+)@(\S+)",
                path.read_text(encoding="utf-8"), re.M):
            versions.setdefault(name, {}).setdefault(version, []).append(
                path.name)
    assert versions["actions/download-artifact"].keys() == {"v8"}
    assert not {n: v for n, v in versions.items() if len(v) > 1}


#: The patterns of a checkout without the STEP models, as ci.yml spells them.
WITHOUT_MODELS = "/*\n!/hardware/**/*.step"


def sparse_jobs():
    """List the jobs that check out a part of the tree.

    A checkout that leaves out the STEP models only (test_ci_checkout.py)
    holds every tool and the whole history, and is not one of them.

    Returns:
        (workflow, job, steps, {checkout folder: its sparse paths}) of each.
    """
    out = []
    for path in sorted(WORKFLOWS.glob("*.yml")):
        jobs = rc_ci.parse(path.read_text(encoding="utf-8"))["jobs"]
        for name, body in jobs.items():
            asked = [step.get("with") or {} for step in body.get("steps", [])
                     if step.get("uses", "").startswith("actions/checkout@")]
            parts = {w.get("path", "."): w["sparse-checkout"].split()
                     for w in asked if "sparse-checkout" in w
                     and w["sparse-checkout"] != WITHOUT_MODELS}
            if parts:
                out.append((path.name, name, body["steps"], parts))
    return out


def test_a_sparse_checkout_holds_the_tools_its_job_runs():
    """A tool added to such a job is checked out, or the job cannot run it."""
    found = sparse_jobs()
    assert {(w, j) for w, j, _, _ in found} >= {
        ("ci.yml", "changes"), ("docs.yml", "publish"),
        ("pages.yml", "privacy"), ("release.yml", "version")}
    for workflow, name, steps, parts in found:
        text = "\n".join(step.get("run", "") for step in steps)
        for folder, tool in re.findall(
                r"python3 (?:(\w+)/)?(tools/\w+\.py)", text):
            paths = parts.get(folder or ".")
            assert paths is None or {"tools", tool} & set(paths), (
                f"{workflow} {name}: {tool}")


def test_a_job_with_a_sparse_checkout_reads_no_history():
    """The path tables need the merge base; ci.yml's takes two commits."""
    for workflow, name, steps, _ in sparse_jobs():
        text = "\n".join(step.get("run", "") for step in steps)
        assert "merge-base" not in text and "--base" not in text, (
            f"{workflow} {name}")


def test_the_tool_tests_get_the_packages_of_the_cases(tmp_path):
    """pre_ci.sh installs this list locally: a missing module skips a case."""
    packages = rc_ci.test_packages()
    names = {p.split("==")[0] for p in packages}
    assert {"pytest", "pyyaml", "pillow", "markdown-it-py",
            "opencv-python-headless", "pyserial"} <= names
    assert all(re.fullmatch(r"[\w.-]+==[\d.]+", p) for p in packages)
    (tmp_path / "ci.yml").write_text(
        "jobs:\n  tools:\n    steps:\n      - name: x\n"
        "        run: echo\n", encoding="utf-8")
    with pytest.raises(ValueError, match="no pip install step"):
        rc_ci.test_packages(tmp_path)
