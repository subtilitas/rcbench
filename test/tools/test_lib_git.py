"""tools/lib/git.py: what the tools ask git, and that they ask it there.

SPDX-License-Identifier: MIT
"""

import os
import pathlib
import re
import subprocess
import sys

import pytest

from lib import git

TOOLS = pathlib.Path(__file__).resolve().parents[2] / "tools"


@pytest.fixture
def tree(tmp_path):
    """A repository with two tracked files, a new one and an ignored one."""
    def run(*args):
        subprocess.run(["git", "-c", "user.name=t", "-c", "user.email=t@t",
                        *args], cwd=tmp_path, check=True,
                       capture_output=True)

    run("init", "-q")
    (tmp_path / "b").mkdir()
    (tmp_path / "b" / "ä.c").write_text("int a;\n", encoding="utf-8")
    (tmp_path / "a.h").write_text("int a;\n")
    (tmp_path / ".gitignore").write_text("*.o\n")
    run("add", "a.h", "b")
    run("commit", "-q", "-m", "one")
    (tmp_path / "x.o").write_text("")
    (tmp_path / "gone.c").write_text("")
    run("add", "gone.c")
    (tmp_path / "gone.c").unlink()
    return tmp_path


def test_the_tracked_files_are_listed_by_name(tree):
    """Unquoted, sorted, from the given root; a deleted one stays listed."""
    assert git.tracked(root=tree) == ["a.h", "b/ä.c", "gone.c"]
    assert git.tracked("*.c", root=tree) == ["b/ä.c", "gone.c"]
    assert git.tracked(root=tree, new=True) == [
        ".gitignore", "a.h", "b/ä.c", "gone.c"]
    assert git.tracked("*.md", root=tree) == []


def test_a_name_that_is_no_utf8_opens_its_file(tree):
    """The name comes back in the form the file system calls take."""
    name = os.fsdecode(b"r\xe9.c")
    try:
        (tree / name).write_text("int r;\n")
    except OSError:
        pytest.skip("the file system takes UTF-8 names only")
    [found] = [p for p in git.tracked(root=tree, new=True)
               if p.startswith("r")]
    assert (tree / found).read_text() == "int r;\n"


def test_a_failure_raises_or_is_none(tree):
    """The error carries git's words; output_or_none() drops them."""
    assert git.output("show", "HEAD:a.h", root=tree) == "int a;\n"
    assert git.output_or_none("show", "HEAD:a.h", root=tree) == "int a;\n"
    assert git.output_or_none("show", "HEAD:none", root=tree) is None
    with pytest.raises(subprocess.CalledProcessError) as error:
        git.output("show", "HEAD:none", root=tree)
    assert "none" in error.value.stderr


def test_the_repository_is_the_default_root(tmp_path, monkeypatch):
    """From any directory a tool is started in."""
    monkeypatch.chdir(tmp_path)
    assert "tools/lib/git.py" in git.tracked("tools", new=True)


def test_one_place_lists_the_tracked_files():
    """A tool that wants the list takes tracked()."""
    own = [path.name for path in sorted(TOOLS.glob("*.py")) if re.search(
        r'subprocess\.run\(\s*\["git"[^\]]*"ls-files"',
        path.read_text(encoding="utf-8"))]
    assert own == []


def test_a_tool_checked_out_alone_needs_no_other():
    """release.yml runs these two from a checkout of the two files."""
    for name in ("ci_gate.py", "release_kind.py"):
        found = set(re.findall(r"^(?:import|from) (\w+)",
                               (TOOLS / name).read_text(encoding="utf-8"),
                               re.M))
        assert found <= sys.stdlib_module_names, name


def test_an_exit_code_is_an_answer_with_completed(tree):
    """No raise; text output; a variable added to the environment."""
    done = git.completed("show", "HEAD:none", root=tree)
    assert done.returncode != 0 and "none" in done.stderr
    assert git.completed("show", "HEAD:a.h", root=tree).stdout == "int a;\n"
    done = git.completed("var", "GIT_AUTHOR_IDENT", root=tree,
                         env={"GIT_AUTHOR_NAME": "Some One",
                              # git guesses it from the host's name else,
                              # and fails where that has no domain.
                              "GIT_AUTHOR_EMAIL": "one@example.org"})
    assert done.stdout.startswith("Some One <")


def test_a_failure_is_the_tools_own_error(tree):
    """The message is `git ARGS: STDERR` and the tool picks the exception."""
    class Stop(Exception):
        """A tool's stop."""

    assert git.output_or_fail("show", "HEAD:a.h", fail=Stop,
                              root=tree) == "int a;\n"
    with pytest.raises(Stop, match=r"^git show HEAD:none: .*none"):
        git.output_or_fail("show", "HEAD:none", fail=Stop, root=tree)
    with pytest.raises(SystemExit, match=r"^rc: git show HEAD:none: "):
        git.output_or_fail("show", "HEAD:none", root=tree,
                           fail=lambda text: SystemExit(f"rc: {text}"))


def test_the_directory_is_the_one_the_tool_runs_in_with_no_root(
        tree, monkeypatch):
    """root=None leaves the working directory alone."""
    monkeypatch.chdir(tree)
    assert git.output("show", "HEAD:a.h", root=None) == "int a;\n"
    assert git.completed("show", "HEAD:a.h", root=None).stdout == "int a;\n"
    git.call("status", "--short", root=None)
    with pytest.raises(subprocess.CalledProcessError):
        git.call("show", "HEAD:none", root=None)


def test_no_tool_defines_a_git_function_of_its_own():
    """A tool that asks git takes lib/git.py: one place to fix."""
    own = [path.name for path in sorted(TOOLS.glob("*.py"))
           if re.search(r"^\s*def git\(", path.read_text(encoding="utf-8"),
                        re.M)]
    assert own == []
