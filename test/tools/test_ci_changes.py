"""tools/ci_changes.py: which images a change reaches, and which skip passes.

SPDX-License-Identifier: MIT
"""

import json
import pathlib
import re
import subprocess
import sys

import pytest

REPO = pathlib.Path(__file__).resolve().parent.parent.parent
sys.path.insert(0, str(REPO / "tools"))
import ci_changes as cc  # noqa: E402

TABLE = {area: cc.reads(area) for area in cc.AREAS}
ALL = set(cc.AREAS)
WORKFLOWS = REPO / ".github" / "workflows"
IMAGE_WORKFLOWS = ("iomcu.yml", "panel.yml", "c6.yml", "node.yml",
                   "dial.yml", "rpbb.yml")


@pytest.mark.parametrize("path, want", [
    ("docs/Servo.md", set()),
    ("CHANGELOG.md", set()),
    ("test/host/test_servo.c", set()),
    ("tools/render_ui.py", set()),
    ("configurator/core/data.json", set()),
    ("web/shared/tokens.css", set()),
    ("hardware/mechanical/models/x.step", set()),
    ("docs/Performance.md", {"iomcu-images", "panel-images"}),
    ("hardware/docs/ioboard-pinmap-draft.json", {"iomcu-images"}),
    ("test/host/fixtures/kst_line_words.txt",
     {"iomcu-images", "panel-images"}),
    ("firmware/panel/main/main.c", {"iomcu-images", "panel-images"}),
    ("firmware/iomcu/src/main.c", {"iomcu-images", "panel-images"}),
    ("firmware/node/main/common/node_main.c", {"node"}),
    ("firmware/nodecore/x.c", {"node", "dial"}),
    ("firmware/dial/main/main.c", {"dial"}),
    ("firmware/c6/sdkconfig.rcbench", {"c6"}),
    ("firmware/rpbb/core/x.c", {"rpbb"}),
    ("testbench/touch-injector/core/injector.c", {"touch-injector"}),
    ("shared/ui/rx_screen.c", {"iomcu-images", "panel-images"}),
    ("shared/theme/ui_theme.c",
     {"iomcu-images", "panel-images", "node", "dial"}),
    ("shared/link/include/rcbench_version.h", ALL - {"touch-injector"}),
    ("protocols/mcp4728/mcp4728.c",
     {"iomcu-images", "panel-images", "rpbb"}),
    ("tools/stack_riscv.py", ALL),
    (".github/workflows/ci.yml", ALL),
    ("shared/a_new_module/x.c", {"iomcu-images", "panel-images"}),
    ("a_new_folder/x.c", ALL),
    ("firmware/a_new_board/main.c", ALL),
])
def test_a_change_starts_what_reads_it(path, want):
    """One path of each kind."""
    assert cc.affected([path], TABLE)[0] == want


def test_the_areas_of_several_paths_add_up():
    """The daily pull request touches nearly everything."""
    got, _ = cc.affected(["docs/Servo.md", "firmware/rpbb/core/x.c",
                          "firmware/dial/main/main.c"], TABLE)
    assert got == {"rpbb", "dial"}
    got, _ = cc.affected(["docs/Servo.md", "new/x"], TABLE)
    assert got == ALL


@pytest.mark.parametrize("event", ["push", "workflow_dispatch", ""])
def test_main_tags_and_manual_runs_build_all(event):
    """Only a pull request can leave an image out."""
    assert cc.decide(event, "")[0] == ALL


def test_a_module_named_by_a_module_is_followed(tmp_path):
    """A file a module compiles from another module's folder counts."""
    for folder, text in (
            ("firmware/dial", 'add("${CMAKE_CURRENT_LIST_DIR}/../../shared/'
                              'dial")\n# ../../shared/old\n'),
            ("shared/dial", 'SRCS "../ui/theme.c"\n'),
            ("shared/ui", 'set(X "${CMAKE_CURRENT_LIST_DIR}/../../protocols/'
                          '${m}")\n')):
        (tmp_path / folder).mkdir(parents=True)
        (tmp_path / folder / "CMakeLists.txt").write_text(text)
    assert cc.reads("dial", tmp_path) == {
        "firmware/dial/", "shared/dial/", "shared/ui/", "protocols/"}


def tools_named(text):
    """The files of tools/ a text names, by path or by import."""
    names = set(re.findall(r"tools/([\w.]+\.(?:py|sh|json))", text))
    names |= {f"{m}.py" for m in
              re.findall(r"^\s*(?:import|from) (\w+)", text, re.M)}
    return {f"tools/{name}" for name in names
            if (REPO / "tools" / name).is_file()}


def test_the_tools_of_the_image_jobs_are_listed():
    """Collected from the commands of the workflows and the imports."""
    commands = ""
    for name in IMAGE_WORKFLOWS + ("ci.yml",):
        text = (WORKFLOWS / name).read_text(encoding="utf-8")
        if name == "ci.yml":
            text = text[text.index("\n  changes:\n"):
                        text.index("\n  web-files:\n")]
        commands += "\n".join(line for line in text.splitlines()
                              if not line.lstrip().startswith("#"))
    found, todo = set(), tools_named(commands)
    while todo:
        tool = todo.pop()
        found.add(tool)
        if tool.endswith(".py"):
            source = (REPO / tool).read_text(encoding="utf-8")
            imports = "\n".join(re.findall(r"^\s*(?:import|from) .*$",
                                           source, re.M))
            todo |= tools_named(imports) - found
    assert "tools/stack_elf.py" in found
    assert found - set(cc.IMAGE_TOOLS) == set()
    assert set(cc.IMAGE_TOOLS) - found == {"tools/image_facts.json"}
    assert all((REPO / tool).is_file() for tool in cc.IMAGE_TOOLS)


def test_what_a_workflow_names_outside_the_code_is_read_by_its_area():
    """A document or a drawing a step takes as an argument."""
    areas = dict(zip(IMAGE_WORKFLOWS, ("iomcu-images", "panel-images", "c6",
                                       "node", "dial", "rpbb"),
                     strict=True))
    for name, area in areas.items():
        text = (WORKFLOWS / name).read_text(encoding="utf-8")
        steps = "\n".join(line for line in text.splitlines()
                          if not line.lstrip().startswith("#"))
        for path in re.findall(r"\b(?:docs|hardware|shared|test)/[\w./-]+",
                               steps):
            # Of the host suites a workflow of an image builds one, whose own
            # files are in the table: the others start no image.
            if (name, path) != ("panel.yml", "test/host"):
                assert cc.under(path, TABLE[area]), (name, path)
        if "--check-doc" in steps:
            assert set(cc.PERFORMANCE) <= TABLE[area]


def test_every_listed_path_exists():
    """An entry of a removed file or folder is stale."""
    for path in cc.NO_IMAGE + sum(cc.PROJECTS.values(), ()) \
            + sum(cc.READS.values(), ()):
        assert (REPO / path).exists(), path


def needs(outputs="false", changes="success", **results):
    """A `needs` context with one output value for every area."""
    out = {"changes": {"result": changes, "outputs":
                       {area: outputs for area in cc.AREAS}
                       if changes == "success" else {}}}
    for name, result in results.items():
        out[name] = {"result": result, "outputs": {}}
    return out


@pytest.mark.parametrize("context, faults", [
    (needs(node="skipped", c6="success"), []),
    (needs("true", node="success"), []),
    # A skip the table did not ask for.
    (needs("true", node="skipped"), ["node ended as skipped"]),
    (needs("", node="skipped"), ["node ended as skipped"]),
    # A failure passes in no case.
    (needs(node="failure"), ["node ended as failure"]),
    (needs(node="cancelled"), ["node ended as cancelled"]),
    # Without a decision nothing is left out.
    (needs(changes="failure", node="skipped"),
     ["changes ended as failure", "node ended as skipped"]),
    (needs(changes="skipped", node="skipped"),
     ["changes ended as skipped", "node ended as skipped"]),
    ({"node": {"result": "success"}},
     ["the job changes is not among the needs"]),
    # A job that is no area cannot be skipped.
    (needs(tools="skipped"), ["tools ended as skipped"]),
])
def test_a_skip_passes_only_when_the_table_asked_for_it(context, faults):
    """The step of the required checks."""
    assert cc.join(context) == faults


def test_the_join_step_exits_by_its_faults(monkeypatch, capsys):
    """Exit 1 fails the required check."""
    monkeypatch.setenv("NEEDS", json.dumps(needs(node="skipped")))
    assert cc.main(["--join"]) == 0
    monkeypatch.setenv("NEEDS", json.dumps(needs(node="failure")))
    assert cc.main(["--join"]) == 1
    assert "::error::node ended as failure" in capsys.readouterr().out


@pytest.fixture
def merge(tmp_path, monkeypatch):
    """A repository whose HEAD merges a pull request, as GitHub makes it."""
    def git(*args):
        return subprocess.run(
            ("git", "-c", "user.name=x", "-c", "user.email=x@x") + args,
            cwd=tmp_path, check=True, capture_output=True,
            text=True).stdout.strip()
    git("init", "-q", "-b", "main")
    (tmp_path / "docs").mkdir()
    (tmp_path / "docs" / "a.md").write_text("a\n")
    (tmp_path / "old.c").write_text("int x;\n")
    git("add", ".")
    git("commit", "-qm", "base")
    git("checkout", "-qb", "work")
    (tmp_path / "docs" / "ä.md").write_text("b\n")
    git("mv", "old.c", "docs/new.c")
    git("add", ".")
    git("commit", "-qm", "work")
    head = git("rev-parse", "HEAD")
    git("checkout", "-q", "main")
    (tmp_path / "main_only.c").write_text("int y;\n")
    git("add", ".")
    git("commit", "-qm", "main moves")
    git("merge", "-q", "--no-ff", "-m", "merge", "work")
    monkeypatch.setattr(cc, "REPO", tmp_path)
    return head


def test_the_changes_are_those_of_the_pull_request(merge):
    """Both sides of a rename, and nothing main did meanwhile."""
    assert sorted(cc.changed_paths(merge)) == [
        "docs/new.c", "docs/ä.md", "old.c"]


def test_a_head_that_is_not_the_merge_is_a_full_run(merge):
    """Another head, or no repository at all, is never "nothing changed"."""
    assert cc.changed_paths("0" * 40) is None
    assert cc.decide("pull_request", "0" * 40)[0] == ALL


def test_no_change_and_no_answer_are_two_things(monkeypatch):
    """An empty list reaches nothing; None is "not known" and reaches all."""
    monkeypatch.setattr(cc, "changed_paths", lambda head: [])
    assert cc.decide("pull_request", "0" * 40)[0] == set()
    monkeypatch.setattr(cc, "changed_paths", lambda head: None)
    assert cc.decide("pull_request", "0" * 40)[0] == ALL


def test_a_failing_git_is_a_full_run(tmp_path, monkeypatch):
    """No repository."""
    monkeypatch.setattr(cc, "REPO", tmp_path)
    monkeypatch.setenv("GIT_CEILING_DIRECTORIES", str(tmp_path.parent))
    assert cc.decide("pull_request", "0" * 40)[0] == ALL


def test_a_source_outside_the_table_is_named():
    """The build in the container names the checkout by its path there."""
    root = cc.build_root("dial", "CMAKE_HOME_DIRECTORY:INTERNAL="
                                 "/app/o/r/firmware/dial\n")
    assert root == "/app/o/r"
    commands = [
        {"directory": "/app/o/r/firmware/dial/build",
         "file": "/app/o/r/shared/dial/a.c",
         "command": "cc -I/app/o/r/shared/kst/include -I../../../shared/gfx "
                    "-isystem /opt/esp/idf -c a.c"},
        {"directory": "/app/o/r/firmware/dial/build",
         "file": "/app/o/r/protocols/kst/k.c", "command": "cc -c k.c"}]
    assert cc.uncovered("dial", commands, root) == [
        "protocols/kst/k.c", "shared/kst/include/"]


@pytest.mark.parametrize("option, seen", [
    ("-I/r/shared/kst", "shared/kst/"),
    ("-I /r/shared/kst", "shared/kst/"),
    ("'-I/r/shared/k st'", "shared/k st/"),
    ("-isystem /r/shared/kst", "shared/kst/"),
    ("-iquote /r/shared/kst", "shared/kst/"),
    ("-iquote/r/shared/kst", "shared/kst/"),
    ("-idirafter /r/shared/kst", "shared/kst/"),
    ("-include /r/shared/kst/a.h", "shared/kst/a.h"),
    ("-imacros ../../../shared/kst/a.h", "shared/kst/a.h")])
def test_every_option_that_names_a_header_is_read(option, seen):
    """A header reaches a build by a folder or by its own name."""
    entry = {"directory": "/r/firmware/dial/build",
             "file": "/r/shared/dial/a.c", "command": f"cc {option} -c a.c"}
    assert cc.uncovered("dial", [entry], "/r") == [seen]
    entry["arguments"] = cc.shlex.split(entry.pop("command"))
    assert cc.uncovered("dial", [entry], "/r") == [seen]


def test_no_source_of_an_image_includes_out_of_its_folder():
    """The tree as it is."""
    files = cc.sources()
    assert "firmware/panel/main/main.c" in files
    assert cc.upward_includes(files) == []


@pytest.mark.parametrize("line, found", [
    ('#include "../../shared/kst/a.h"', True),
    ("  #  include <x/../a.h>", True),
    ('#include "a.h"  /* not ../a.h */', False),
    ('/* #include "../a.h" */', False),
    ('#include "a../b.h"', False)])
def test_an_include_that_leaves_the_folder_is_named(line, found):
    """Anywhere in the file."""
    files = {"firmware/x.c": f"int a;\n{line}\n"}
    assert cc.upward_includes(files) == (["firmware/x.c"] if found else [])


def test_the_build_of_another_project_is_refused():
    """A wrong folder would cover nothing and pass."""
    with pytest.raises(SystemExit):
        cc.build_root("dial", "CMAKE_HOME_DIRECTORY:INTERNAL=/r/firmware/c\n")


def test_every_image_job_holds_its_build_to_the_table():
    """The C6's project is esp_hosted's, outside the repository."""
    text = "".join((WORKFLOWS / name).read_text(encoding="utf-8")
                   for name in IMAGE_WORKFLOWS + ("ci.yml",))
    covered = set(re.findall(r"ci_changes\.py --covers ([\w-]+)", text))
    assert covered == ALL - {"c6"}
