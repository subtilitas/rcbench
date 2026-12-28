"""tools/rc: what it reads out of the workflows, and what it runs.

SPDX-License-Identifier: MIT
"""

import dataclasses
import os
import pathlib
import re
import shutil
import subprocess
import sys

import pytest
from conftest import import_or_fail

REPO = pathlib.Path(__file__).resolve().parent.parent.parent
sys.path.insert(0, str(REPO / "tools"))
import rc  # noqa: E402
import rc_ci  # noqa: E402
import rc_table  # noqa: E402

CI = rc_ci.WORKFLOWS / "ci.yml"
STEPS = rc_ci.script_steps(rc_ci.load("ci.yml"))


# -- Reading the workflows ------------------------------------------------

def test_the_reader_takes_the_forms_the_workflows_use():
    """Maps, lists, folded and literal text, quotes and comments."""
    assert rc_ci.parse(
        "# a comment\n"
        "a: 'x: y'  # note\n"
        "empty:\n"
        "list:\n"
        "- name: one\n"
        "  run: |\n"
        "    # kept\n"
        "    if x; then\n"
        "      y\n"
        "    fi\n"
        "\n"
        "- plain\n"
        "map:\n"
        "  folded: >-\n"
        "    a\n"
        "    b\n"
        "  long: python3 x\n"
        "        --check\n") == {
        "a": "x: y", "empty": None,
        "list": [{"name": "one",
                  "run": "# kept\nif x; then\n  y\nfi"}, "plain"],
        "map": {"folded": "a b", "long": "python3 x --check"}}


def test_a_line_the_reader_does_not_know_stops_it():
    """A check behind such a line would be lost without a word."""
    with pytest.raises(ValueError, match="line 2 is not read"):
        rc_ci.parse("a: b\n? c\n")


@pytest.mark.parametrize("text, value", [
    (r'"/*\n!/hardware/**/*.step"', "/*\n!/hardware/**/*.step"),
    (r'"a\tb\\c\"d\/e"', 'a\tb\\c"d/e'),
    (r'"\x41\u00e4\U0001F600"', "A\u00e4\U0001F600"),
    (r'"\0\a\b\v\f\r\e\ \N\_\L\P"',
     "\0\a\b\v\f\r\x1b \x85\xa0\u2028\u2029"),
    (r'"no escape"', "no escape"),
    (r'"x" # a comment', "x"),
    ("'a\\nb'", "a\\nb"),
    ("'it''s'", "it's"),
    ("'' # empty", ""),
    ('"say # not a comment"', "say # not a comment"),
])
def test_a_quoted_scalar_reads_as_yaml_does(text, value):
    """Double quotes decode their escapes; single quotes keep a backslash."""
    assert rc_ci.unquote(text) == value
    assert rc_ci.parse(f"k: {text}\n") == {"k": value}


@pytest.mark.parametrize("text, message", [
    (r'"\q"', r"line 7: \\q is not an escape"),
    (r'"\x4"', "line 7: .x needs 2 hexadecimal digits"),
    (r'"\u12g4"', "line 7: .u needs 4 hexadecimal digits"),
    ('"open', "line 7: the quoted scalar has no closing quote"),
    ("'open", "line 7: the quoted scalar has no closing quote"),
    ('"a" b', "line 7: text after the closing quote"),
])
def test_a_quoted_scalar_that_yaml_rejects_is_an_error_with_its_line(
        text, message):
    """An unknown escape or an open quote is not passed on as text."""
    with pytest.raises(ValueError, match=message):
        rc_ci.unquote(text, 7)
    with pytest.raises(ValueError, match=message.replace("7", "3")):
        rc_ci.parse(f"a: b\nc:\n  d: {text}\n")


def test_a_quoted_scalar_of_two_lines_is_one_line_of_text():
    """YAML folds the line break of a quoted scalar to a space."""
    assert rc_ci.parse('k: "a\n  \\tb"\nm: 1\n') == {"k": "a \tb", "m": "1"}


def same(ours, theirs):
    """Whether rc_ci.parse() and PyYAML read one value alike."""
    if isinstance(theirs, dict) and isinstance(ours, dict):
        return ours.keys() == theirs.keys() and all(
            same(ours[key], theirs[key]) for key in ours)
    if isinstance(ours, list):
        return isinstance(theirs, list) and len(ours) == len(theirs) and all(
            map(same, ours, theirs))
    if ours is None:
        return theirs == ""
    if ours[:1] in ("[", "{") and not isinstance(theirs, str):
        return True  # a flow list stays text
    return isinstance(theirs, str) and ours.split() == theirs.split()


@pytest.mark.parametrize("path", sorted(rc_ci.WORKFLOWS.glob("*.yml")),
                         ids=lambda path: path.name)
def test_the_reader_agrees_with_pyyaml(path):
    """On every workflow of the tree."""
    yaml = import_or_fail("yaml", "PyYAML is not installed")
    text = path.read_text(encoding="utf-8")
    assert same(rc_ci.parse(text), yaml.load(text, yaml.BaseLoader))


def test_the_pins_are_the_ones_of_the_workflows():
    """The releases rc names when something is missing."""
    pins = rc_ci.pins()
    text = CI.read_text(encoding="utf-8")
    assert f"ruff=={pins['ruff']}\n" in text
    assert f"CLANG_TIDY_VERSION: {pins['clang-tidy']}\n" in text
    assert f"PICO_SDK_TAG: '{pins['pico-sdk']}'\n" in text
    assert re.fullmatch(r"v\d+\.\d+", pins["esp-idf"])
    for need in rc.needs():
        assert need.linux and need.windows, need.name


# -- The checks -----------------------------------------------------------

def test_every_tool_step_of_ci_is_a_check_or_left_out_by_name():
    """The one-line steps, found again without the reader."""
    text, held = rc.plan(STEPS)
    run = {step.script for step in text}
    table = rc_table.load()
    left = {job for name, job, row in table.jobs()
            if name == "ci" and row.run != "always"}
    job = ""
    found = 0
    for line in CI.read_text(encoding="utf-8").splitlines():
        if m := re.match(r"  ([a-z][\w-]*):$", line):
            job = m[1]
        m = re.match(r"\s+(?:- )?run: ((?:python3 tools/|ruff ).*)$", line)
        if m and "$" not in m[1] and (
                job not in left or "check_sanitizers" in m[1]):
            assert m[1] in run, line
            found += 1
    assert found > 30
    assert "python3 -m pytest test/tools -q -rs" in run
    assert len(held) == 7


def test_a_step_added_to_ci_is_a_check_without_an_entry():
    """No second list: the plan follows ci.yml."""
    new = rc_ci.Step("host-checks", "New", "python3 tools/new.py --check", {})
    assert new in rc.plan([*STEPS, new])[0]
    assert new not in rc.plan(STEPS)[0]


def test_a_renamed_step_with_a_build_stops_rc():
    """The steps rc runs by name are held to ci.yml."""
    steps = [dataclasses.replace(step, name="Other")
             if step.name == "Unit tests under sanitizers" else step
             for step in STEPS]
    with pytest.raises(SystemExit, match="no step.*Unit tests under"):
        rc.plan(steps)


def test_no_check_installs_a_package_or_writes_outside_the_run():
    """CI's setup lines and fixed paths are not for this machine."""
    text, held = rc.plan(STEPS)
    for step in (*text, *held.values()):
        script, env = rc.here(step, "origin/x")
        assert "pip install" not in script or step.name == "clang-tidy"
        assert "/tmp/" not in script
        assert not re.search(r"(?<![\w/\"])test/host/build(?!-)", script)
        assert not any("${{" in value for value in env.values())


def test_the_doxygen_check_compares_with_the_base_asked_for():
    """GitHub fills in the base in CI."""
    text, _ = rc.plan(STEPS)
    [step] = [step for step in text if "doc_check.py" in step.script]
    assert rc.here(step, "origin/other")[1]["BASE"] == "origin/other"


@pytest.fixture
def run(tmp_path):
    """A run in a folder whose name holds a space, as on Windows."""
    own = tmp_path / "a folder"
    own.mkdir()
    return rc.Run(own, 3, "origin/main")


def test_a_check_runs_as_in_ci(run):
    """-e, nproc, python3, and a scratch folder of its own."""
    assert run.step("a", 'test "$(nproc)" = 3\n'
                         f'test "$(python3 -c "import sys; '
                         f'print(sys.prefix)")" = "{sys.prefix}"\n'
                         'touch "$TMPDIR/x" "$RUNNER_TEMP/y"\n'
                         'test -d "$RC_OWN"')
    assert not run.step("b", "false\ntrue")
    assert run.failed == ["b"]
    assert sorted(p.name for p in run.own.iterdir()) == ["001.log", "002.log"]


def test_a_failed_check_shows_its_output_and_fails_the_run(run, capfd):
    """The end of the log; exit status 1."""
    run.step("good", "true")
    run.step("bad", "echo the reason; exit 3")
    assert run.finish() == 1
    out = capfd.readouterr().out
    assert "        | the reason\n" in out
    assert "failed: bad\n" in out
    assert "ALL GREEN" not in out


def test_a_check_without_its_tool_is_not_run_and_says_how(
        run, capfd, monkeypatch):
    """Exit status 2, and no claim that all is green."""
    monkeypatch.setattr(rc, "present", lambda need: need.name != "ruff")
    run.step("ruff", "exit 127; ruff check tools/")
    run.step("good", "true")
    assert run.finish() == 2
    out = capfd.readouterr().out
    pin = rc_ci.pins()["ruff"]
    assert f"missing: ruff\n         python3 -m pip install ruff=={pin}" in out
    assert "NOT COMPLETE" in out
    assert "ALL GREEN" not in out


def test_what_an_imported_tool_needs_counts(tmp_path, monkeypatch):
    """A check needs what the modules of its tool need."""
    monkeypatch.setattr(rc, "TOOLS", tmp_path)
    monkeypatch.setattr(rc, "present", lambda need: False)
    (tmp_path / "a.py").write_text("import b\nimport a\n")
    (tmp_path / "b.py").write_text("from PIL import Image\n")
    assert [need.name for need in rc.missing("python3 tools/a.py")] == [
        "Pillow"]


def test_a_passed_run_is_green(run, capfd):
    """Exit status 0."""
    run.step("good", "true")
    assert run.finish() == 0
    assert "ALL GREEN: 1 checks\n" in capfd.readouterr().out


@pytest.fixture
def recorded(monkeypatch):
    """The names of the checks a run starts, in place of the checks."""
    names = []

    def step(self, name, script, env=None, cwd=None, minutes=0):
        names.append(name)
        self.scripts = {**getattr(self, "scripts", {}), name: (script, env)}
        return True
    monkeypatch.setattr(rc.Run, "step", step)
    monkeypatch.setattr(rc, "image_needs", lambda image: [])
    monkeypatch.setattr(rc, "spaced", lambda image, build: "")
    return names


def test_a_change_of_c_code_starts_the_analysers_and_images(
        run, recorded, tmp_path, monkeypatch):
    """In the order that fails first on the cheap ones."""
    monkeypatch.setattr(rc, "CPPCHECK_RECORDS", tmp_path / "records")
    _, held = rc.plan(STEPS)
    rc.full_check(run, held, ["shared/safety/heartbeat.c", "README.md"])
    assert recorded == [
        "Unit tests", "Describe the build",
        "clang-tidy over 1 changed files", "Unit tests under sanitizers",
        "Describe the cppcheck run", "cppcheck",
        "cppcheck over the firmware", "image iomcu and its checks",
        "image iomcu-rbmod and its checks", "image panel and its checks"]
    script, env = run.scripts["clang-tidy over 1 changed files"]
    assert "ci_shards.py" not in script
    files = pathlib.Path(env["RUNNER_TEMP"]) / "files"
    assert files.read_text() == "shared/safety/heartbeat.c\n"
    assert run.scripts["cppcheck"][1]["RUNNER_TEMP"] == rc.posix(
        tmp_path / "records" / "cppcheck")


def test_a_change_without_c_code_runs_the_suite_alone(run, recorded, capsys):
    """And says what it skipped."""
    _, held = rc.plan(STEPS)
    rc.full_check(run, held, ["README.md", "tools/rc.py"])
    assert recorded == ["Unit tests"]
    assert "no C code differs from origin/main" in capsys.readouterr().out


@pytest.mark.parametrize("script, status, left", [
    ("true", 0, 0), ("false", 1, 1)])
def test_check_ends_with_the_status_and_keeps_logs_of_a_failure(
        tmp_path, monkeypatch, script, status, left):
    """The folder of a run stays for a failed one only."""
    step = rc_ci.Step("j", "one", script, {})
    monkeypatch.setattr(rc, "plan", lambda steps: ([step], {}))
    monkeypatch.setattr(rc, "changed_files", lambda base: [])
    monkeypatch.setattr(rc.tempfile, "tempdir", str(tmp_path))
    assert rc.main(["-j", "2", "check", "--fast"]) == status
    assert len(list(tmp_path.glob("rc-check-*"))) == left


def test_the_change_holds_committed_edited_and_new_files(
        tmp_path, monkeypatch):
    """What the push will hold, committed or not."""
    monkeypatch.setattr(rc, "REPO", tmp_path)

    def git(*args):
        subprocess.run(["git", "-c", "user.name=a", "-c", "user.email=a@b",
                        *args], cwd=tmp_path, check=True,
                       capture_output=True)
    git("init", "-q", "-b", "main")
    for name in ("edited.c", "same.c", "gone.c"):
        (tmp_path / name).write_text("x\n")
    git("add", ".")
    git("commit", "-q", "-m", "one")
    git("checkout", "-q", "-b", "topic")
    (tmp_path / "committed.h").write_text("x\n")
    git("add", ".")
    git("commit", "-q", "-m", "two")
    (tmp_path / "edited.c").write_text("y\n")
    (tmp_path / "gone.c").unlink()
    (tmp_path / "new.c").write_text("x\n")
    assert rc.changed_files("main") == ["committed.h", "edited.c", "gone.c",
                                        "new.c"]


# -- The images -----------------------------------------------------------

IMAGES = rc_ci.images()


def test_every_image_ci_builds_has_a_name_and_a_folder_of_its_own():
    """Found again without the reader."""
    folders = [image.build for image in IMAGES.values()]
    assert len(set(folders)) == len(folders)
    for name in ("iomcu.yml", "rpbb.yml"):
        text = (rc_ci.WORKFLOWS / name).read_text(encoding="utf-8")
        for build in re.findall(r"cmake -S firmware/\w+ -B (\S+)", text):
            assert build in folders
    node = (rc_ci.WORKFLOWS / "node.yml").read_text(encoding="utf-8")
    roles = re.findall(r"- role: (\w+)", node)
    assert len(roles) == 6
    assert {f"node-{role}" for role in roles} <= set(IMAGES)
    assert {"panel", "panel-release", "panel-noinject", "panel-console",
            "dial", "dial-hooks", "dial-k518", "c6", "iomcu", "iomcu-rbmod",
            "touch-injector", "rpbb"} <= set(IMAGES)


def test_an_image_is_built_with_the_options_of_ci():
    """The options stand in the workflows alone."""
    assert "-DIOMCU_BOARD=rbmod" in IMAGES["iomcu-rbmod"].commands[0]
    assert "RCBENCH_PERF_LOG=OFF" in IMAGES["panel-release"].commands[0]
    assert "RCBENCH_PERF_LOG" not in IMAGES["panel"].commands[0]
    ws185 = IMAGES["node-ws185"].commands[0]
    assert "-D IDF_TARGET=esp32s3" in ws185
    assert 'SDKCONFIG_DEFAULTS="sdkconfig.defaults;sdkconfig.ws185"' in ws185
    for image in IMAGES.values():
        assert "${{" not in " ".join(image.commands), image.name


def workflow_targets():
    """(workflow, project, target) of each ESP-IDF build, read again."""
    out = set()
    for path in sorted(rc_ci.WORKFLOWS.glob("*.yml")):
        jobs = rc_ci.load(path.name)["jobs"]
        for job in jobs.values():
            rows = (job.get("strategy") or {}).get("matrix", {})
            rows = rows.get("include") if isinstance(rows, dict) else None
            for step in job.get("steps") or []:
                given = step.get("with") or {}
                if ("esp-idf-ci-action" not in (step.get("uses") or "")
                        or "idf.py" not in given["command"]):
                    continue
                for row in rows if isinstance(rows, list) else [{}]:
                    target = given["target"].replace(
                        "${{ matrix.target }}", row.get("target", ""))
                    out.add((path.stem, given["path"], row.get("role", ""),
                             target))
    return out


def test_every_image_is_built_for_the_target_of_its_workflow():
    """A build without the target makes an image for the plain ESP32."""
    theirs = workflow_targets()
    seen = set()
    for image in IMAGES.values():
        if image.kind != "idf":
            continue
        builds = [c for c in image.commands if c.endswith(" build")]
        assert len(builds) == 1, image.name
        found = re.findall(r"IDF_TARGET=(\w+)", builds[0])
        assert found == [image.target], image.name
        role = (image.name.removeprefix("node-")
                if image.workflow == "node" else "")
        row = (image.workflow, image.project, role, found[0])
        assert row in theirs, image.name
        seen.add(row)
    # c6.yml also configures the panel, for its components alone.
    assert theirs - seen == {("c6", "firmware/panel", "", "esp32p4")}


def test_a_pico_image_is_configured_as_its_workflow_does():
    """The board and the platform stand in the options of the line."""
    for image in IMAGES.values():
        if image.kind == "pico":
            text = (rc_ci.WORKFLOWS / f"{image.workflow}.yml").read_text(
                encoding="utf-8")
            options = image.commands[0].split(" {build} ", 1)[1]
            assert options in re.sub(r"\s*\\\n\s*", " ", text), image.name


def test_the_c6_image_is_checked_and_named_in_its_build_folder():
    """The check holds the target; c6-dist does not land in the tree."""
    image = IMAGES["c6"]
    assert image.checks == (
        f"python3 tools/c6_image.py check firmware/c6/slave {image.build} "
        f"{image.build}/c6-dist",)


@pytest.mark.parametrize("name", ["panel", "panel-release", "panel-noinject",
                                  "panel-console"])
def test_a_panel_is_checked_as_in_ci(name):
    """Each variant's checks read that variant's folder."""
    checks = "\n".join(IMAGES[name].checks)
    for tool in ("image_slot.py", "psram_bss.py", "stack_check.py",
                 "check_sdkconfig.py"):
        assert tool in checks
    folder = IMAGES[name].build
    for line in IMAGES[name].checks:
        assert re.search(re.escape(folder) + r"(?![\w-])", line)


def test_the_panel_carries_the_iomcu_images_of_the_tree(
        tmp_path, monkeypatch, capsys):
    """Those rc build made; the others are left out and named."""
    monkeypatch.setattr(rc, "REPO", tmp_path)
    made = tmp_path / "firmware/iomcu/build-rbmod/rcbench-iomcu-rbmod.bin"
    made.parent.mkdir(parents=True)
    made.touch()
    line = IMAGES["panel"].commands[0]
    out, whole = rc.carried(line, tmp_path)
    assert not whole
    assert f'-D RCBENCH_IOMCU_RBMOD_BIN="{made.as_posix()}" ' in out
    assert "-D RCBENCH_IOMCU_BIN= " in out
    assert "tools/rc build iomcu makes it" in capsys.readouterr().out
    folder = tmp_path / "firmware/iomcu"
    for name in ("build/rcbench-iomcu.bin", "build/rcbench-iomcu-la.bin",
                 "build-rbmod/rcbench-iomcu-rbmod-la.bin"):
        (folder / name).parent.mkdir(exist_ok=True)
        (folder / name).touch()
    assert rc.carried(line, tmp_path)[1]


@pytest.mark.parametrize("name", ["panel", "panel-console"])
def test_the_task_tables_are_compared_with_every_image_carried(
        name, tmp_path):
    """The table is that of a panel with all of them, as CI builds it."""
    image = IMAGES[name]
    script, _, _ = rc.image_script(image, tmp_path / "b", tmp_path)
    assert "stack_check.py" in script
    assert "--check-doc" not in script
    for m in rc.CARRIED.finditer(image.commands[0]):
        path = tmp_path / f"firmware/iomcu/build{m[2] or ''}/{m[3]}"
        path.parent.mkdir(parents=True, exist_ok=True)
        path.touch()
    script, _, _ = rc.image_script(image, tmp_path / "b", tmp_path)
    assert "--check-doc" in script


@pytest.mark.parametrize("when, variants", [
    ("matrix.variant == 'a' || matrix.variant == 'b'", "ab"),
    ("matrix.variant != 'a' && matrix.variant != 'b'", "c"),
    ("matrix.variant == 'c'", "c"), ("!inputs.release", "abc"),
    ("", "abc")])
def test_a_step_counts_for_the_variants_of_its_condition(when, variants):
    """The stack check differs between the variants of the panel."""
    assert "".join(name for name in "abc"
                   if rc_ci.for_variant(when, name)) == variants
    assert rc_ci.for_variant(when, "")


def test_an_image_needs_its_toolchain(monkeypatch):
    """Each with the way to get it, at CI's release."""
    monkeypatch.setattr(rc.shutil, "which", lambda name: None)
    monkeypatch.setattr(rc, "idf_folder", lambda: None)
    monkeypatch.delenv("PICO_SDK_PATH", raising=False)
    pico = {need.name for need in rc.image_needs(IMAGES["iomcu"])}
    assert len(pico) == 4
    assert f"the pico-sdk {rc_ci.pins()['pico-sdk']}" in pico
    [idf] = rc.image_needs(IMAGES["panel"])
    assert f"git clone -b {rc_ci.pins()['esp-idf']} " in idf.linux


def test_a_build_reports_what_is_missing(monkeypatch, capsys):
    """Exit status 2, and nothing runs."""
    monkeypatch.setattr(rc, "image_needs", lambda image: [
        rc.Need("a thing", "", linux="get it", windows="get it")])
    monkeypatch.setattr(rc, "run_script", None)
    assert rc.main(["build", "iomcu"]) == 2
    assert "missing: a thing\n         get it" in capsys.readouterr().out


def test_an_sdkconfig_older_than_its_defaults_goes(tmp_path, monkeypatch):
    """ESP-IDF would not read the changed defaults."""
    monkeypatch.setattr(rc, "REPO", tmp_path)
    image = IMAGES["panel"]
    build = tmp_path / image.build
    build.mkdir(parents=True)
    defaults = tmp_path / image.project / "sdkconfig.defaults"
    made = build / "sdkconfig"
    for path in (defaults, made):
        path.touch()
    os.utime(defaults, (100, 100))
    rc.drop_old_sdkconfig(image, build)
    assert made.exists()
    os.utime(made, (50, 50))
    rc.drop_old_sdkconfig(image, build)
    assert not made.exists()


def test_on_windows_idf_runs_in_cmd(monkeypatch, tmp_path):
    """ESP-IDF refuses the shell of MSYS."""
    monkeypatch.setattr(rc, "WINDOWS", True)
    monkeypatch.setattr(rc, "idf_folder", lambda: tmp_path)
    monkeypatch.setattr(rc.shutil, "which", lambda name: None)
    script, env, _ = rc.image_script(IMAGES["node-pwr"], tmp_path / "b")
    assert "env -u MSYSTEM" in script
    assert "cmd.exe /c" in script
    assert "idf.py" not in script
    text = env["RC_BATCH_TEXT"]
    assert f'call "{tmp_path / "export.bat"}" && idf.py -B "' in text
    assert text.endswith("\r\n")


def test_on_windows_the_bash_of_git_is_taken(monkeypatch, tmp_path):
    """The first bash of the path can be WSL's."""
    (tmp_path / "bin").mkdir()
    (tmp_path / "bin" / "bash.exe").touch()
    monkeypatch.setattr(rc, "WINDOWS", True)
    monkeypatch.setattr(rc.shutil, "which", {
        "bash": "C:\\Windows\\System32\\bash.EXE",
        "git": str(tmp_path / "cmd" / "git.exe")}.get)
    assert rc.bash.__wrapped__() == str(tmp_path / "bin" / "bash.exe")


def test_on_windows_cmake_makes_ninja_files(monkeypatch, tmp_path):
    """The compiler rc names there is gcc, and Visual Studio takes none."""
    monkeypatch.delenv("CMAKE_GENERATOR", raising=False)
    ask = 'test "${CMAKE_GENERATOR:-}" = "%s"'
    assert rc.run_script(ask % "", 1) == 0
    monkeypatch.setattr(rc, "WINDOWS", True)
    monkeypatch.setattr(rc, "bash", lambda: shutil.which("bash"))
    assert rc.run_script(ask % "Ninja", 1) == 0


# -- Tests, screens and the launcher --------------------------------------

def test_a_pattern_builds_the_programs_of_its_tests(tmp_path):
    """A program that is not built has no command in ctest's list."""
    known = "... all\n... test_a\n... test_b\n... dump\n"
    tests = [{"name": "test_a"}, {"name": "b"},
             {"name": "check", "command": ["python3", "x.py",
                                           str(tmp_path / "dump")]}]
    assert rc.targets(tests, tmp_path, known) == ["dump", "test_a",
                                                   "test_b"]
    assert rc.targets([*tests, {"name": "script"}], tmp_path, known) == []


@pytest.mark.parametrize("name, tool, screen", [
    ("overview", "render_ui", "overview"),
    ("motor-armed", "render_dial", "motor-armed"),
    ("node:splash", "render_node", "splash"),
    ("ui:splash", "render_ui", "splash")])
def test_a_screen_goes_to_the_tool_that_draws_it(name, tool, screen):
    """The names are the tools' own."""
    assert rc.renderer(name) == (tool, screen)


@pytest.mark.parametrize("name, message", [
    ("splash", "ui:splash, node:splash"), ("overvew", "overview"),
    ("node:overview", "no screen 'node:overview'")])
def test_an_unclear_screen_is_answered_with_names(name, message):
    """A name of two tools, a typing error, a wrong tool."""
    with pytest.raises(SystemExit, match=message):
        rc.renderer(name)


@pytest.mark.parametrize("flags, lang", [([], "en"), (["--de"], "de")])
def test_render_calls_the_tool(monkeypatch, flags, lang):
    """One screen, one language."""
    ran = []
    monkeypatch.setattr(rc, "run_script", lambda script, jobs: (
        ran.append(script) or 0))
    assert rc.main(["render", "overview", *flags]) == 0
    assert ran == [f"python3 tools/render_ui.py overview --lang {lang}"]


def test_list_names_images_checks_and_tools(capsys):
    """Without a word more on the command line."""
    assert rc.main(["list"]) == 0
    out = capsys.readouterr().out
    for word in ("iomcu-rbmod", "The docs agree with the tree",
                 "left to CI:", "Doxygen", "tools/rc list screens"):
        assert word in out


def test_the_launcher_skips_a_python_that_does_not_run(tmp_path):
    """python3 can be the Microsoft Store's stand-in on Windows."""
    if not shutil.which("sh"):
        pytest.skip("no sh")
    for name, text in (
            ("python3", "exit 49"),
            ("python", f'exec "{sys.executable}" "$@"'),
            ("dirname", 'echo "${1%/*}"')):
        (tmp_path / name).write_text(f"#!{shutil.which('sh')}\n{text}\n")
        (tmp_path / name).chmod(0o755)
    call = [shutil.which("sh"), str(REPO / "tools" / "rc"), "--help"]
    done = subprocess.run(call, env={"PATH": str(tmp_path)}, check=False,
                          capture_output=True, text=True)
    assert done.returncode == 0, done.stderr
    assert "render" in done.stdout
    (tmp_path / "python").unlink()
    done = subprocess.run(call, env={"PATH": str(tmp_path)}, check=False,
                          capture_output=True, text=True)
    assert done.returncode == 2
    assert "no Python 3.11 or newer" in done.stderr
