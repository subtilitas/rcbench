"""tools/checks.toml, rc check --changed, rc setup, rc size and ./rc.

SPDX-License-Identifier: MIT
"""

import argparse
import dataclasses
import os
import pathlib
import shutil
import subprocess
import sys

import pytest

REPO = pathlib.Path(__file__).resolve().parent.parent.parent
sys.path.insert(0, str(REPO / "tools"))
import rc  # noqa: E402
import rc_changed  # noqa: E402
import rc_ci  # noqa: E402
import rc_setup  # noqa: E402
import rc_table  # noqa: E402

NEEDS = {need.key for need in rc.needs() if need.key}


# -- The table against the workflows --------------------------------------

def gaps(folder=rc_ci.WORKFLOWS, table=None):
    """What drift() finds."""
    return rc_table.drift(NEEDS, rc.held_steps(), folder, table)


def test_the_table_holds_the_workflows(capsys):
    """As the step of ci.yml calls it."""
    assert gaps() == []
    assert rc.main(["list", "--check"]) == 0
    text = (rc_ci.WORKFLOWS / "ci.yml").read_text(encoding="utf-8")
    assert "run: python3 tools/rc.py list --check\n" in text


@pytest.fixture
def workflows(tmp_path):
    """A copy of the workflows a case can change."""
    shutil.copytree(rc_ci.WORKFLOWS.parent, tmp_path / ".github")
    return tmp_path / ".github" / "workflows"


@pytest.mark.parametrize("name, old, new, gap", [
    ("ci.yml", "\n  host-checks:\n", "\n  other-checks:\n",
     "[ci.other-checks]: missing in tools/checks.toml"),
    ("ci.yml", "\n  host-frames:\n", "\n  other-frames:\n",
     "[ci.host-frames]: no such job in ci.yml"),
    ("ci.yml", "run: python3 tools/ci_shards.py --check", "run: ./new.sh",
     "[ci.host-checks]: the step 'The shards of the analysers hold every C "
     "file once' is neither a check nor in tools/checks.toml"),
    ("pages.yml", "run: node tools/single.ts", "run: ./new.sh",
     "[pages.inlay]: the step 'The page as one file' is neither a check nor "
     "in tools/checks.toml"),
    ("pages.yml", "name: Write the PDF samples", "name: PDF",
     "[pages.build.steps.'Write the PDF samples']: the job has no such "
     "step"),
    ("panel.yml", "matrix.variant == 'noinject'\n        uses",
     "matrix.variant == 'bare'\n        uses",
     "[panel.panel.images.'panel-noinject']: the job has no such image"),
    ("panel.yml", "run: python3 tools/image_slot.py firmware/panel/build",
     "run: ./new.sh",
     "[panel.panel]: the step 'The image fits its update slot' is neither a "
     "check nor in tools/checks.toml")])
def test_a_workflow_that_moves_on_is_a_gap(workflows, name, old, new, gap):
    """A job, step or image that is new, gone or renamed."""
    path = workflows / name
    text = path.read_text(encoding="utf-8")
    assert old in text
    path.write_text(text.replace(old, new, 1), encoding="utf-8")
    assert gap in gaps(workflows)


def test_a_new_workflow_is_a_gap(workflows):
    """Each file is in the table, with its jobs or with a reason."""
    (workflows / "new.yml").write_text(
        "jobs:\n  a:\n    steps:\n    - run: python3 tools/x.py\n")
    assert gaps(workflows) == ["[new.a]: missing in tools/checks.toml"]
    (workflows / "docs.yml").unlink()
    assert "[docs]: no workflow docs.yml" in gaps(workflows)


@pytest.mark.parametrize("words, gap", [
    ({"run": "sometimes"}, "run is 'sometimes'"),
    ({"run": "never"}, "why is missing"),
    ({"run": "always", "why": "x"}, "why stands beside"),
    ({"run": "changed"}, "has no paths"),
    ({"run": "always", "needs": ["magic"]}, "unknown need 'magic'"),
    ({"run": "changed", "paths": ["image:x"]}, "'image:x' is no list"),
    ({"run": "changed", "paths": ["gone/"]}, "'gone/' is no list"),
    ({"run": "always", "path": []}, "unknown word 'path'")])
def test_a_wrong_word_in_the_table_is_a_gap(words, gap):
    """A typing error would leave a check out."""
    table = rc_table.load()
    table.given["ci"]["lint"] = words
    [found] = gaps(table=table)
    assert found.startswith("[ci.lint]: ")
    assert gap in found


def test_drift_ends_the_command_with_1(monkeypatch, capsys):
    """CI's step fails on it."""
    monkeypatch.setattr(rc_table, "drift", lambda *_: ["[a.b]: gone"])
    assert rc.main(["list", "--check"]) == 1
    assert "[a.b]: gone" in capsys.readouterr().out


# -- What a change starts -------------------------------------------------

def plan(*changed):
    """The plan of a change."""
    return rc_changed.make_plan(list(changed), rc_table.load())


def names(items):
    """The names of items or steps."""
    return [item.name for item in items]


def test_a_page_starts_the_jobs_of_the_pages():
    """The flasher's browser test among them, and no C check."""
    made = plan("flasher/src/main.ts")
    found = names(made.items)
    assert found.index("flasher") < found.index("flasher-e2e")
    assert {"iomcu", "panel", "cppcheck", "host-build"} <= set(made.beside)
    assert not any("images" in name for name in found)
    assert any("matrix" in line and "e2e:matrix" in line
               for line in made.left)


def test_c_code_starts_the_images_and_the_analysers():
    """The console image and the default one with four IOmcu images."""
    made = plan("shared/safety/heartbeat.c")
    found = names(made.items)
    [images] = [name for name in found if name.startswith("the images ")]
    for name in ("iomcu", "iomcu-rbmod", "panel", "panel-console"):
        assert name in images.removeprefix("the images ").split(", ")
    assert "panel-release" not in images
    assert any("panel-release" in line for line in made.left)
    assert {"Unit tests", "Unit tests under sanitizers", "cppcheck",
            "clang-tidy over the changed files"} <= set(found)


def test_a_document_starts_the_checks_of_every_change_alone():
    """No build of any kind."""
    made = plan("docs/Safety.md")
    assert made.items == []
    assert len(made.text) > 50


def test_every_job_is_run_left_or_beside():
    """None is dropped without a word."""
    table = rc_table.load()
    made = plan("docs/Safety.md")
    for workflow, job, row in table.jobs():
        if row.run == "changed":
            assert job in made.beside or f"{workflow} {job}" in made.beside


def test_the_cheap_ones_come_first():
    """The Doxygen check first of all, then from short to long."""
    made = plan("shared/safety/heartbeat.c", "flasher/src/main.ts")
    assert names(made.first) == ["Every new or changed C file is documented"]
    assert "Every new or changed C file is documented" not in names(made.text)
    found = names(made.items)
    assert found.index("flasher-e2e") < found.index("Unit tests")
    assert found.index("Unit tests") < found.index("cppcheck")


def test_the_steps_of_a_full_run_of_the_pages_need_one():
    """A step with the condition `full` runs for the configurator only."""
    table, parsed = rc_table.load(), rc_ci.load("pages.yml")
    steps = rc_ci.script_steps(parsed)
    some = names(rc_changed.job_steps(table, "pages", steps, "build", set()))
    every = names(rc_changed.job_steps(table, "pages", steps, "build",
                                       {"pages:full"}))
    assert "Build" in some
    assert "Size budget" not in some
    assert "Size budget" in every


# -- The run --------------------------------------------------------------

@pytest.fixture
def run(tmp_path):
    """A run in a folder whose name holds a space."""
    own = tmp_path / "a folder"
    own.mkdir()
    return rc.Run(own, 3, "origin/main")


def step(name, script):
    """A step of the job j."""
    return rc_ci.Step("j", name, script, {})


@pytest.fixture
def small(monkeypatch):
    """No step is measured or left out."""
    monkeypatch.setattr(rc_table.Table, "step",
                        lambda *_: rc_table.Row("always"))
    monkeypatch.setattr(rc_changed, "cppcheck_changed", lambda *_: None)


@pytest.mark.parametrize("first, text", [("false", "true"),
                                         ("true", "false")])
def test_a_cheap_failure_ends_the_run(run, small, capfd, first, text):
    """And what it kept from running is named."""
    started = []
    made = rc_changed.Plan(
        [step("text", text)], [step("first", first)],
        [rc_changed.Item("long", 30, started.append)], [], [])
    rc_changed.run_plan(run, made, ["a.c"])
    assert started == []
    assert run.finish() == 1
    assert "not run: long: a check above failed\n" in capfd.readouterr().out


def test_a_long_job_says_so_before_it_starts(run, capfd):
    """From 5min on CI's runner."""
    run.step("short", "true", minutes=4)
    run.step("long", "true", minutes=19)
    lines = capfd.readouterr().out.splitlines()
    assert lines[0].startswith("ok ")
    assert lines[1] == ("starts          long: up to 19min on CI's runner")
    assert lines[2].startswith("ok ")


def job(monkeypatch, tmp_path, second="true", needs="[]"):
    """A chain of two jobs in a tree of their own."""
    (tmp_path / "page dir").mkdir()
    monkeypatch.setattr(rc, "REPO", tmp_path)
    monkeypatch.setattr(rc_changed.rc, "REPO", tmp_path)
    parsed = {"jobs": {
        "a": {"defaults": {"run": {"working-directory": "page dir"}},
              "steps": [{"name": "one", "run": "touch made"},
                        {"name": "two", "run": second},
                        {"name": "three", "run": "touch last"}]},
        "b": {"needs": "a", "steps": [{"name": "four", "run": "true"}]}}}
    row = {"run": "changed", "paths": ["code"],
           "needs": [] if needs == "[]" else [needs]}
    table = rc_table.Table({"w": {"a": row, "b": row}})
    bad = set()
    return [rc_changed.job_item(table, "w", parsed, name, set(), bad)
            for name in ("a", "b")]


def test_the_steps_of_a_job_run_in_its_folder(run, monkeypatch, tmp_path):
    """One after the other, a space in the path included."""
    for item in job(monkeypatch, tmp_path):
        item.start(run)
    assert run.finish() == 0
    assert (tmp_path / "page dir" / "last").exists()


def test_a_failed_step_ends_its_job_and_those_behind_it(
        run, monkeypatch, tmp_path, capfd):
    """Each is named as not run."""
    for item in job(monkeypatch, tmp_path, second="false"):
        item.start(run)
    assert run.failed == ["a: two"]
    assert run.not_run == [
        "a: three: the step before it did not pass",
        "b: the job a before it did not pass"]


def test_a_job_without_its_tool_does_not_start(run, monkeypatch, tmp_path,
                                               capfd):
    """Named with the tool and the way to get it; exit status 2."""
    monkeypatch.setattr(rc, "present", lambda need: need.key != "chromium")
    for item in job(monkeypatch, tmp_path, needs="chromium"):
        item.start(run)
    assert run.finish() == 2
    out = capfd.readouterr().out
    assert "not run: a: needs Chromium for Playwright\n" in out
    assert "missing: Chromium for Playwright\n" in out
    assert not (tmp_path / "page dir" / "made").exists()


def test_a_skipped_case_counts_as_not_run(run, capfd):
    """CI has what the case asks for and fails on a skip there."""
    run.step("pytest", "echo 'SKIPPED [1] test/x.py:5: no pyserial'")
    run.step("suite", "printf '\\t 12 - esc_parity (Skipped)\\n'")
    assert run.finish() == 2
    out = capfd.readouterr().out
    assert "not run: pytest, test/x.py:5: no pyserial\n" in out
    assert "not run: suite, esc_parity: skipped by the test\n" in out


def test_npm_ci_runs_after_a_change_of_the_lock_file(tmp_path):
    """And not again before the next one."""
    lock = tmp_path / "package-lock.json"
    lock.touch()
    assert not rc_changed.npm_is_current(tmp_path)
    made = tmp_path / "node_modules" / ".package-lock.json"
    made.parent.mkdir()
    made.touch()
    os.utime(lock, (100, 100))
    assert rc_changed.npm_is_current(tmp_path)
    os.utime(made, (50, 50))
    assert not rc_changed.npm_is_current(tmp_path)


def test_cppcheck_reads_the_changed_tests_with_the_options_of_ci(
        run, monkeypatch, capfd):
    """The style class finds an unread variable in a test."""
    seen = {}
    monkeypatch.setattr(rc.Run, "step", lambda self, name, script: (
        seen.update({name: script})))
    rc_changed.cppcheck_changed(run, [
        "test/host/test_arming.c", "shared/safety/heartbeat.c", "README.md",
        "firmware/panel/main/main.c"])
    [(name, script)] = seen.items()
    assert name == "cppcheck over 2 changed files, tests included"
    assert "ci_shards.py options" in script
    assert (run.own / "cppcheck-files").read_text().split() == [
        "shared/safety/heartbeat.c", "test/host/test_arming.c"]
    options = subprocess.run(
        [sys.executable, str(REPO / "tools" / "ci_shards.py"), "options"],
        capture_output=True, text=True, check=True).stdout
    assert "style" in options


def test_plan_runs_nothing(monkeypatch, capsys):
    """The command rc check --plan."""
    monkeypatch.setattr(rc, "changed_files", lambda base: ["viewer/x.ts"])
    monkeypatch.setattr(rc, "run_script", None)
    assert rc.main(["check", "--plan"]) == 0
    out = capsys.readouterr().out
    assert "then: viewer-e2e\n" in out
    assert "left to CI: pages.yml, matrix: " in out
    assert "not concerned by the change: " in out


# -- setup, size, release, help, ./rc -------------------------------------

@pytest.fixture
def lacks(monkeypatch):
    """A machine that lacks one tool with a command and one without."""
    monkeypatch.setattr(rc_setup, "lacking", lambda: [
        rc.Need("easy", "", linux="how", windows="how", install="echo got\n"
                                                                "echo it"),
        rc.Need("hard", "", linux="sudo x", windows="winget x")])
    ran = []
    monkeypatch.setattr(rc, "run_script",
                        lambda script, jobs: ran.append(script) or 0)
    return ran


def test_setup_names_what_is_missing_and_runs_nothing(lacks, capsys):
    """Without --install."""
    assert rc.main(["setup"]) == 2
    out = capsys.readouterr().out
    assert lacks == []
    assert "missing: hard\n" in out
    assert "./rc setup --install gets easy\n" in out


def test_install_shows_each_command_before_it_runs(lacks, capsys):
    """And leaves the one that needs an administrator."""
    assert rc.main(["setup", "--install"]) == 2
    assert lacks == ["echo got\necho it"]
    assert capsys.readouterr().out.startswith("$ echo got\n$ echo it\n")


def test_no_command_of_install_asks_for_an_administrator(monkeypatch):
    """On Linux and on Windows."""
    monkeypatch.setattr(rc.shutil, "which", lambda name: None)
    monkeypatch.delenv("PICO_SDK_PATH", raising=False)
    for windows in (False, True):
        monkeypatch.setattr(rc, "WINDOWS", windows)
        found = [*rc.needs(), *rc.image_needs(rc_ci.images()["iomcu"])]
        assert any(need.install for need in found)
        for need in found:
            assert "sudo" not in need.install
            assert "winget" not in need.install
            assert "--with-deps" not in need.install


def test_a_python_of_the_system_gets_no_package(monkeypatch, capsys):
    """There pip refuses; the way out is named."""
    monkeypatch.setattr(rc_setup, "takes_packages", lambda: False)
    monkeypatch.setattr(rc_setup, "lacking", lambda: [
        rc.Need("p", "", linux="x", windows="x",
                install="python3 -m pip install p==1")])
    monkeypatch.setattr(rc, "run_script", None)
    assert rc.main(["setup", "--install"]) == 2
    assert "python3 -m venv" in capsys.readouterr().out


def test_cppcheck_waits_for_the_tools_of_its_build(monkeypatch, capsys):
    """Its script configures with Ninja."""
    [need] = [need for need in rc.needs() if need.key == "cppcheck"]
    monkeypatch.setattr(rc_setup, "lacking", lambda: [dataclasses.replace(
        need, install="tools/install_cppcheck.sh")])
    monkeypatch.setattr(rc, "present", lambda need: need.name != "Ninja")
    monkeypatch.setattr(rc, "run_script", None)
    assert rc.main(["setup", "--install"]) == 2
    assert "left: cppcheck: its build needs Ninja first\n" in (
        capsys.readouterr().out)


def test_a_path_with_a_space_leaves_the_images_of_esp_idf(
        run, monkeypatch, capfd):
    """Its export script does not take one; the pico-sdk's builds do."""
    monkeypatch.setattr(rc, "image_needs", lambda image: [])
    ran = []
    monkeypatch.setattr(rc.Run, "step", lambda self, name, *_, **__: (
        ran.append(name)))
    images = rc_ci.images()
    rc.check_images(run, [images["iomcu"], images["panel"]])
    assert ran == ["image iomcu and its checks"]
    assert run.finish() == 2
    assert "ESP-IDF takes no path with a space" in capfd.readouterr().out


def test_size_checks_what_is_built(tmp_path, monkeypatch, capsys):
    """The slot of an image, the SRAM of an IOmcu, the budget of a page."""
    monkeypatch.setattr(rc, "REPO", tmp_path)
    args = argparse.Namespace(jobs=1)
    assert rc_setup.size(args) == 2
    for name in ("firmware/panel/build-console", "firmware/iomcu/build-rsn9",
                 "viewer/dist"):
        (tmp_path / name).mkdir(parents=True)
    ran = []
    monkeypatch.setattr(rc, "run_script", lambda script, jobs, cwd: (
        ran.append((script.strip(), cwd.name)) or 0))
    assert rc_setup.size(args) == 0
    assert ran == [
        ("python3 tools/check_ram.py --check firmware/iomcu/build*",
         tmp_path.name),
        ("python3 tools/image_slot.py firmware/panel/build-console",
         tmp_path.name), ("npm run size", "viewer")]


def test_release_hands_its_words_on(monkeypatch):
    """--check is release.py's."""
    seen = []
    monkeypatch.setattr(rc.subprocess, "run", lambda call, **_: (
        seen.append(call[1:]) or argparse.Namespace(returncode=3)))
    assert rc.main(["release", "--check"]) == 3
    assert seen == [[str(REPO / "tools" / "release.py"), "--check"]]


def test_help_names_every_command(capsys):
    """With and without a command behind it."""
    assert rc.main(["help"]) == 0
    out = capsys.readouterr().out
    for word in ("setup", "build", "test", "check", "render", "size",
                 "release", "list", "help"):
        assert f"./rc {word} " in out
    assert rc.main(["help", "check"]) == 0
    assert "--changed" in capsys.readouterr().out


@pytest.mark.parametrize("call", ["sh", "python"])
def test_the_file_at_the_root_is_shell_and_python(call, tmp_path):
    """./rc and python rc, from a folder with a space in its path."""
    root = tmp_path / "a tree"
    shutil.copytree(REPO / "tools", root / "tools",
                    ignore=shutil.ignore_patterns("__pycache__"))
    shutil.copytree(REPO / ".github", root / ".github")
    shutil.copy(REPO / "rc", root / "rc")
    if call == "sh" and not shutil.which("sh"):
        pytest.skip("no sh")
    done = subprocess.run(
        [shutil.which("sh") if call == "sh" else sys.executable,
         str(root / "rc"), "help", "check"], cwd=tmp_path, check=False,
        capture_output=True, text=True)
    assert done.returncode == 0, done.stderr
    assert "--changed" in done.stdout


def test_an_older_python_is_named(tmp_path):
    """The module tomllib came with Python 3.11."""
    (tmp_path / "tomllib.py").write_text("raise ImportError\n")
    done = subprocess.run(
        [sys.executable, str(REPO / "tools" / "rc.py"), "help"],
        env={**os.environ, "PYTHONPATH": str(tmp_path)}, check=False,
        capture_output=True, text=True)
    assert done.returncode == 1
    assert "rc: Python 3.11 or newer is needed, this is 3." in done.stderr
