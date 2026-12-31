"""pages_changes.py: a full run of pages.yml, an API-only one or none.

The check "Web apps" of pages.yml, which joins the jobs, is run here with
the results GitHub hands it.

SPDX-License-Identifier: MIT
"""

import json
import os
import pathlib
import re
import shutil
import subprocess
import textwrap

import pytest

import pages_changes as pc
from conftest import skip_or_fail

REPO = pathlib.Path(__file__).resolve().parent.parent.parent
PAGES = (REPO / ".github" / "workflows" / "pages.yml").read_text(
    encoding="utf-8")

# The paths of three merged pull requests: their only full-run
# inputs are files directly in a FULL_PATHS folder.
PR_345 = """
.github/workflows/ci.yml CHANGELOG.md NOTICE README-de.md README.md
SECURITY.md STATUS.md configurator/README.md docs/Bringup-de.md
docs/Building-de.md docs/Building.md docs/DShot-de.md docs/FirstRun-de.md
docs/FirstRun.md docs/Home-de.md docs/Home.md docs/Link-de.md docs/Link.md
docs/Manifest-de.md docs/Manifest.md docs/OpenYGE-de.md docs/OpenYGE.md
docs/Safety-de.md docs/Safety.md docs/Servo-de.md docs/Servo.md
docs/ServoProgrammer-de.md firmware/iomcu/include/iomcu_pins.h
firmware/iomcu/src/main.c firmware/panel/CMakeLists.txt
firmware/panel/main/knob_task.c protocols/dshot/README.md
protocols/dshot/include/dshot.h protocols/kst/README.md
shared/servo/include/servo_limit.h shared/servo/include/servo_sync.h
shared/ui/include/controls/ui_plot.h testbench/README.md
""".split()
PR_239 = """
CHANGELOG.md STATUS.md docs/Link-de.md docs/Link.md docs/Screens-de.md
docs/Screens.md docs/img/splash.png firmware/iomcu/src/main.c
firmware/iomcu/src/pd_uart.c firmware/iomcu/src/pd_uart.h
firmware/panel/main/main.c shared/bench/include/pdmini.h
shared/bench/include/supply_link.h shared/bench/pdmini.c
shared/bench/supply_link.c shared/link/include/link_pages.h
shared/outputs/include/supply_page.h shared/outputs/supply_page.c
shared/settings/settings.c test/host/test_supply_link.c
test/host/test_supply_page.c
""".split()
PR_233 = """
CHANGELOG.md STATUS.md docs/Link-de.md docs/Link.md docs/img/splash.png
firmware/iomcu/CMakeLists.txt firmware/iomcu/src/main.c
firmware/iomcu/src/out_store.c firmware/iomcu/src/out_store.h
firmware/iomcu/src/pd_uart.c firmware/iomcu/src/pd_uart.h
firmware/iomcu/src/pd_uart.pio shared/bench/include/pdmini.h
shared/bench/pdmini.c shared/link/include/link_can.h
shared/link/include/link_pages.h shared/link/link_can.c
shared/outputs/CMakeLists.txt shared/outputs/include/supply_page.h
shared/outputs/supply_page.c test/host/CMakeLists.txt
test/host/test_link_can.c test/host/test_pdmini.c
test/host/test_supply_page.c tools/coverage.py
""".split()


@pytest.mark.parametrize("path, full", [
    ("configurator/package.json", True),
    ("configurator/package-lock.json", True),
    ("configurator/vite.config.ts", True),
    ("configurator/README.md", True),
    ("configurator/src/app.ts", True),
    ("docs/img/x.png", True),
    ("docs/img/de/x.png", True),
    ("help/content/en/home.md", True),
    (".github/workflows/pages.yml", True),
    ("shared/ui/include/frame/ui_screen.h", True),
    ("shared/link/include/rcbench_version.h", True),
    ("tools/render_ui.py", True),
    ("viewer/src/main.ts", True),
    ("viewer/package.json", True),
    ("inlay/src/main.ts", True),
    ("inlay/package.json", True),
    ("tools/inlay_catalogue.py", True),
    ("tools/inlay_step_check.py", True),
    ("tools/inlay_assembly_stl.py", True),
    ("test/tools/test_inlay_assembly_stl.py", True),
    ("test/tools/test_inlay_catalogue.py", True),
    ("shared/x.c", False),
    ("firmware/panel/main/main.c", False),
    ("Doxyfile", False),
    ("tools/install_doxygen.sh", False),
    ("tools/doxygen/modules_shared.dox", False),
    ("docs/Building.md", False),
    ("configurator", False),
    ("configurator.md", False),
    ("tools/render_ui.pyc", False),
    ("shared/ui/include/ui_screen.h.orig", False),
])
def test_a_folder_entry_matches_every_path_under_it_and_a_file_itself(
        path, full):
    """A folder entry is a prefix, top-level files included."""
    assert pc.is_full_path(path) is full


@pytest.mark.parametrize("paths", [PR_345, PR_239, PR_233],
                         ids=["345", "239", "233"])
def test_the_merged_pull_requests_with_top_level_inputs_run_full(paths):
    """configurator/README.md and docs/img/splash.png start a full run."""
    assert pc.needs_full(paths)


def test_c_sources_alone_run_api_only():
    """A change of the C sources, the Doxyfile and the docs is API only."""
    assert not pc.needs_full(["shared/x.c", "firmware/panel/main/main.c",
                              "Doxyfile", "docs/Building.md"])


def runs(*items):
    """Make a workflow-runs answer.

    Args:
        *items: (head_sha, conclusion) pairs, newest first.

    Returns:
        The answer as the GitHub API gives it.
    """
    return {"workflow_runs": [{"head_sha": sha, "conclusion": conclusion}
                              for sha, conclusion in items]}


@pytest.mark.parametrize("answer, reachable, expected", [
    (runs(("b", "success"), ("a", "success")), {"a", "b"}, "b"),
    (runs(("c", "failure"), ("b", "success")), {"b", "c"}, "b"),
    (runs(("b", "success")), set(), None),
    (runs(), {"a"}, None),
    ({}, {"a"}, None),
])
def test_a_push_counts_from_the_newest_successful_run(answer, reachable,
                                                      expected):
    """A push counts from the newest successful run's commit.

    None when there is none or it is not an ancestor of HEAD.
    """
    assert pc.pick_base(answer, lambda sha: sha in reachable) == expected


def fake_diff(paths):
    """Make a paths_since that returns fixed paths and records its call.

    Args:
        paths: The paths to return.

    Returns:
        The function and the list its calls are appended to.
    """
    calls = []

    def paths_since(since, merge_base):
        calls.append((since, merge_base))
        return paths
    return paths_since, calls


def test_a_push_of_c_sources_after_a_successful_run_is_api_only():
    """The diff runs from the last successful run's commit, two dots."""
    paths_since, calls = fake_diff(["shared/x.c"])
    web, full, _ = pc.decide("push", "", runs(("s", "success")),
                             lambda sha: True, paths_since)
    assert (web, full, calls) == (True, False, [("s", False)])


def test_a_push_with_no_successful_run_is_full():
    """No base: everything is tested."""
    paths_since, calls = fake_diff([])
    web, full, reason = pc.decide("push", "", runs(("f", "failure")),
                                  lambda sha: True, paths_since)
    assert web and full and calls == []
    assert "no reachable" in reason


def test_a_pull_request_counts_from_the_merge_base(monkeypatch):
    """Three dots from the base commit."""
    monkeypatch.setattr(pc, "_exists", lambda sha: sha == "base")
    paths_since, calls = fake_diff(["configurator/package.json"])
    web, full, _ = pc.decide("pull_request", "base", {}, lambda sha: True,
                             paths_since)
    assert (web, full, calls) == (True, True, [("base", True)])


@pytest.mark.parametrize("paths, web, full", [
    (["STATUS.md", "viewer/src/main.ts"], True, True),
    (["web/shared/lang.ts"], True, True),
    (["Doxyfile"], True, False),
    (["tools/doxygen/modules_shared.dox"], True, False),
    (["shared/x.c", "tools/install_doxygen.sh"], True, False),
    (["shared/x.c", "docs/Building.md", ".github/workflows/ci.yml"],
     False, False),
    (["flasher/x.ts", "test/host/fixtures/en.csv"], True, True),
    (["test/host/fixtures/en.csv"], True, False),
    (["firmware/iomcu/partitions.json"], True, False),
    (["hardware/mechanical/models/pcb/x.step"], True, False),
    (["shared/outputs/out_bind.c"], True, True),
    (["web/panel-sim/sim_main.c"], True, False),
    (["test/host/fm_fake.c"], True, False),
    (["tools/ui_sources.py"], True, False),
    (["README.md", "NOTICE"], False, False),
    (["Doxyfile.md"], False, False),
    ([], False, False),
])
def test_a_pull_request_has_web_work_when_it_changes_a_web_part(
        monkeypatch, paths, web, full):
    """Neither list matched means no web work; one match is enough."""
    monkeypatch.setattr(pc, "_exists", lambda sha: True)
    assert pc.decide("pull_request", "base", {}, lambda sha: True,
                     fake_diff(paths)[0])[:2] == (web, full)


def test_a_pull_request_without_its_base_does_everything(monkeypatch):
    """What cannot be decided is tested."""
    monkeypatch.setattr(pc, "_exists", lambda sha: False)
    assert pc.decide("pull_request", "base", {}, lambda sha: True,
                     fake_diff([])[0])[:2] == (True, True)


def test_a_failed_diff_does_everything(monkeypatch, capsys):
    """A git error prints true for both outputs."""
    monkeypatch.setattr(pc, "_exists", lambda sha: True)

    def broken(since, merge_base):
        raise RuntimeError("no such commit")
    monkeypatch.setattr(pc, "changed_paths", broken)
    assert pc.main(["--event", "pull_request", "--base", "x"]) == 0
    assert capsys.readouterr().out == "web=true\nfull=true\n"


def test_another_event_is_full():
    """A manual start tests everything."""
    paths_since, calls = fake_diff([])
    assert pc.decide("workflow_dispatch", "", {}, lambda sha: True,
                     paths_since)[:2] == (True, True)
    assert calls == []


def test_a_pull_request_has_no_path_filter():
    """A check of a workflow that does not start never reports."""
    trigger = PAGES.split("  pull_request:\n", 1)[1].split("  push:\n", 1)[0]
    assert "types: [labeled]" in trigger
    assert "paths" not in trigger


def test_the_path_lists_are_the_triggers_of_a_push():
    """The three lists and the C sources are what starts a push run.

    A trigger that is in no list and no source of the API reference would
    skip the tests it stands for.  A list's entry that starts no push would
    be tested on the pull request and not on main.
    """
    push = PAGES.split("  push:\n", 1)[1].split("  workflow_dispatch:", 1)[0]
    paths = [p.replace("/**", "/") for p in re.findall(r"- '([^']+)'", push)]
    sources = {"shared/", "protocols/", "firmware/panel/", "firmware/iomcu/",
               "firmware/dial/", "firmware/node/", "firmware/devota/",
               "testbench/touch-injector/core/"}
    lists = pc.FULL_PATHS + pc.PART_PATHS + pc.API_PATHS
    assert set(paths) - set(lists) == sources
    assert [entry for entry in lists if entry not in paths
            and not pc.matches(entry, sources)] == []
    assert len(paths) == len(set(paths)) and len(lists) == len(set(lists))


def git_at(folder, *args):
    """Run git in a folder with a fixed author."""
    subprocess.run(["git", "-c", "user.name=t", "-c", "user.email=t@t",
                    "-c", "commit.gpgsign=false", "-c", "tag.gpgsign=false",
                    *args], cwd=folder, check=True, capture_output=True)


@pytest.fixture
def clone(tmp_path, monkeypatch):
    """A repository with a tagged release, as the current directory."""
    (tmp_path / "configurator").mkdir()
    (tmp_path / "configurator" / "package.json").write_text(
        '{"version": "1.2.3"}')
    (tmp_path / "a.txt").write_text("a\n")
    git_at(tmp_path, "init", "-q")
    git_at(tmp_path, "add", "-A")
    git_at(tmp_path, "commit", "-qm", "a")
    git_at(tmp_path, "tag", "v1.2.3")
    git_at(tmp_path, "tag", "base")
    monkeypatch.chdir(tmp_path)
    return tmp_path


@pytest.mark.parametrize("name, out", [
    ("docs/img/B\u00fcgel \u6f22.png", "web=true\nfull=true\n"),
    ("viewer/test/\u00e9 \"x\".csv", "web=true\nfull=true\n"),
    ("test/host/fixtures/\u00fc.csv", "web=true\nfull=false\n"),
    ("docs/\u00fc.md", "web=false\nfull=false\n"),
])
def test_a_name_outside_ascii_matches_its_folder(clone, capsys, name, out):
    """Git quotes such a name unless it is asked for the bare one."""
    path = clone / name
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text("x\n", encoding="utf-8")
    git_at(clone, "add", "-A")
    git_at(clone, "commit", "-qm", "b")
    assert pc.changed_paths("base", True) == [name]
    assert pc.main(["--event", "pull_request", "--base", "base"]) == 0
    assert capsys.readouterr().out == out


@pytest.mark.parametrize("version", ['{"version": "1.2.4"}', "{}", "{"])
def test_a_run_before_the_release_tag_is_full(clone, capsys, version):
    """The data check reads the sources at HEAD until the tag exists."""
    (clone / "a.txt").write_text("b\n")
    git_at(clone, "commit", "-qam", "b")
    assert pc.main(["--event", "pull_request", "--base", "base"]) == 0
    assert capsys.readouterr().out == "web=false\nfull=false\n"
    (clone / "configurator" / "package.json").write_text(version)
    assert pc.main(["--event", "pull_request", "--base", "base"]) == 0
    assert capsys.readouterr().out == "web=true\nfull=true\n"


# --- the check "Web apps" ---------------------------------------------------

# The jobs of a run that is not a full one skips.
CONFIGURATOR = {"core", "smoke", "matrix"}


def web_jobs():
    """Read the jobs of pages.yml.

    Returns:
        {id: the job's text}.
    """
    body = PAGES.split("\njobs:\n", 1)[1]
    parts = re.split(r"(?m)^  ([a-z][\w-]*):\n", body)
    return dict(zip(parts[1::2], parts[2::2], strict=True))


def needed():
    """The ids web-apps needs."""
    text = re.search(r"needs: \[([^\]]*)\]", web_jobs()["web-apps"]).group(1)
    return [name.strip() for name in text.split(",")]


def test_web_apps_needs_every_job_but_the_deploy():
    """A job it does not need could fail beside a green check."""
    assert set(needed()) == set(web_jobs()) - {"web-apps", "deploy"}


def test_web_apps_runs_whatever_happened_and_keeps_its_name():
    """The ruleset names the check; a skipped required check passes."""
    job = web_jobs()["web-apps"]
    assert "    name: Web apps\n" in job
    assert "    if: ${{ always() }}\n" in job


@pytest.mark.parametrize("name", sorted(set(web_jobs())
                                        - {"changes", "web-apps", "deploy"}))
def test_every_job_waits_for_the_decision(name):
    """A job runs on web work alone, or needs a job that does."""
    jobs = web_jobs()

    def gate(job):
        text = jobs[job]
        if re.search(r"    if: needs\.changes\.outputs\.(web|full) == "
                     r"'true'\n", text):
            return True
        needs = re.search(r"    needs: \[?([\w, -]+)", text).group(1)
        assert "\n    if:" not in text
        return any(gate(n.strip()) for n in needs.split(","))
    assert gate(name)


def join(web, full, **results):
    """Run the script of web-apps.

    Args:
        web: The output `web` of the job changes.
        full: Its output `full`.
        **results: The result of a job, `_` for `-` in its id, where it is
            not the one the outputs ask for.

    Returns:
        The exit code and the output.
    """
    for tool in ("bash", "jq"):
        if not shutil.which(tool):
            skip_or_fail(f"{tool} is not on PATH")
    script = textwrap.dedent(
        web_jobs()["web-apps"].split("        run: |\n", 1)[1])
    needs = {}
    for name in needed():
        run = web == "true" and (full == "true" or name not in CONFIGURATOR)
        needs[name] = {"result": "success" if run or name == "changes"
                       else "skipped", "outputs": {}}
    needs["changes"]["outputs"] = {"web": web, "full": full} if web else {}
    for name, result in results.items():
        assert name.replace("_", "-") in needs
        needs[name.replace("_", "-")]["result"] = result
    out = subprocess.run(["bash", "-e", "-c", script], text=True, check=False,
                         capture_output=True,
                         env={**os.environ, "NEEDS": json.dumps(needs)})
    return out.returncode, out.stdout + out.stderr


@pytest.mark.parametrize("web, full", [("true", "true"), ("true", "false"),
                                       ("false", "false")])
def test_web_apps_passes_when_every_needed_job_did(web, full):
    """A full run, an API-only one and one without web work."""
    code, out = join(web, full)
    assert code == 0, out


@pytest.mark.parametrize("result", ["failure", "cancelled", "skipped"])
@pytest.mark.parametrize("name", needed())
def test_web_apps_fails_on_each_job_of_a_full_run(name, result):
    """No needed job may end as anything but success."""
    code, out = join("true", "true", **{name.replace("-", "_"): result})
    assert code == 1
    assert f"{name} ended as {result}, not success" in out


@pytest.mark.parametrize("name", sorted(set(needed()) - CONFIGURATOR))
def test_web_apps_fails_on_each_job_of_an_api_only_run(name):
    """Only the configurator's test jobs may be skipped there."""
    assert join("true", "false", **{name.replace("-", "_"): "skipped"})[0]
    assert join("true", "false", **{name.replace("-", "_"): "failure"})[0]


@pytest.mark.parametrize("result", ["failure", "cancelled", "skipped"])
def test_web_apps_fails_without_a_decision(result):
    """A failed changes job, or another label, which skips every job."""
    names = {n.replace("-", "_"): "skipped" for n in needed()}
    assert join("", "", **{**names, "changes": result})[0] == 1


def test_web_apps_fails_when_the_decision_is_empty():
    """The step passed and printed nothing: every job is skipped."""
    names = {n.replace("-", "_"): "skipped" for n in needed()}
    assert join("", "", **{**names, "changes": "success"})[0] == 1
