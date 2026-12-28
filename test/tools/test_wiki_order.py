"""wiki_order.py: the order of two commits from the history, no diff.

SPDX-License-Identifier: MIT
"""

import pathlib
import re
import subprocess
import sys

import pytest

REPO = pathlib.Path(__file__).resolve().parent.parent.parent
sys.path.insert(0, str(REPO / "tools"))
import wiki_order  # noqa: E402

GIT = ["git", "-c", "user.name=t", "-c", "user.email=t@t"]


def run(cwd, *args):
    """Run git in a folder and give its output without the last newline."""
    return subprocess.run([*GIT, *args], cwd=cwd, check=True, text=True,
                          capture_output=True).stdout.strip()


@pytest.fixture(name="history")
def history_fixture(tmp_path):
    """A repository with a line a-b-c and a branch d off b.

    Returns:
        (git dir, {"a": sha, "b": sha, "c": sha, "d": sha}).
    """
    run(tmp_path, "init", "-q", "-b", "main")
    sha = {}
    for name in ("a", "b"):
        run(tmp_path, "commit", "-q", "--allow-empty", "-m", name)
        sha[name] = run(tmp_path, "rev-parse", "HEAD")
    run(tmp_path, "checkout", "-q", "-b", "side")
    run(tmp_path, "commit", "-q", "--allow-empty", "-m", "d")
    sha["d"] = run(tmp_path, "rev-parse", "HEAD")
    run(tmp_path, "checkout", "-q", "main")
    run(tmp_path, "commit", "-q", "--allow-empty", "-m", "c")
    sha["c"] = run(tmp_path, "rev-parse", "HEAD")
    return tmp_path / ".git", sha


@pytest.mark.parametrize("this, published, state", [
    ("c", "b", "ahead"), ("c", "a", "ahead"), ("b", "c", "behind"),
    ("a", "c", "behind"), ("c", "c", "identical"), ("c", "d", "diverged"),
    ("d", "c", "diverged"), ("d", "b", "ahead"), ("b", "d", "behind"),
])
def test_the_state_of_two_commits(history, this, published, state):
    """Ahead, behind, identical and diverged follow the ancestry."""
    git_dir, sha = history
    assert wiki_order.order(git_dir, sha[this], sha[published]) == state


def test_no_published_commit_is_ahead_without_reading_the_history(tmp_path):
    """A wiki without a sync commit takes this one."""
    assert wiki_order.order(tmp_path / "none.git", "0" * 40, "") == "ahead"


def test_an_abbreviated_name_is_the_same_commit(history):
    """A name git resolves counts as that commit."""
    git_dir, sha = history
    assert wiki_order.order(git_dir, sha["c"][:12], sha["c"]) == "identical"


@pytest.mark.parametrize("missing", ["this", "published"])
def test_a_commit_missing_from_the_history_is_an_error(history, missing):
    """Exit status 128 of git is no answer of "not an ancestor"."""
    git_dir, sha = history
    unknown = "1" * 40
    pair = ((unknown, sha["c"]) if missing == "this"
            else (sha["c"], unknown))
    with pytest.raises(wiki_order.HistoryError, match=unknown):
        wiki_order.order(git_dir, *pair)


def test_main_prints_the_state_and_exits_2_on_an_error(history, capsys):
    """The workflow reads `state=...` and stops on exit status 2."""
    git_dir, sha = history
    assert wiki_order.main(["--git-dir", str(git_dir), "--this", sha["b"],
                            "--published", sha["c"]]) == 0
    assert capsys.readouterr().out == "state=behind\n"
    assert wiki_order.main(["--git-dir", str(git_dir), "--this", "2" * 40,
                            "--published", sha["c"]]) == 2
    captured = capsys.readouterr()
    assert captured.out == ""
    assert captured.err.startswith("::error::this run's commit")


def test_a_clone_of_commits_without_trees_gives_the_same_answers(
        history, tmp_path):
    """The workflow's clone: --filter=tree:0 holds no tree and no file."""
    git_dir, sha = history
    run(git_dir, "config", "uploadpack.allowFilter", "true")
    bare = tmp_path / "treeless.git"
    subprocess.run(["git", "clone", "-q", "--bare", "--filter=tree:0",
                    "--single-branch", "--branch", "main",
                    f"file://{git_dir}", str(bare)], check=True,
                   capture_output=True)
    assert wiki_order.order(bare, sha["c"], sha["a"]) == "ahead"
    assert wiki_order.order(bare, sha["a"], sha["c"]) == "behind"
    # The side branch is not in a single-branch clone: unknown, not diverged.
    with pytest.raises(wiki_order.HistoryError):
        wiki_order.order(bare, sha["d"], sha["c"])


#: What makes GitHub build a diff of two commits or of a pull request.
DIFF_CALLS = re.compile(
    r"repos/[^\s\"']*/compare\b|/compare/[^\s\"']*\.\.\.|"
    r"pulls/[^\s\"']*/files|gh pr diff|vnd\.github[^\s\"']*(?:diff|patch)|"
    r"github\.com/[^\s\"']*\.(?:diff|patch)\b")


def test_no_workflow_and_no_tool_asks_github_for_a_diff():
    """The compare call answers 422 when a diff takes too long (docs.yml)."""
    files = sorted((REPO / ".github").rglob("*.yml"))
    files += sorted((REPO / "tools").glob("*.py"))
    files += sorted((REPO / "tools").glob("*.sh"))
    assert len(files) > 100
    found = [f"{path.relative_to(REPO)}: {m.group(0)}" for path in files
             for m in DIFF_CALLS.finditer(path.read_text(encoding="utf-8"))]
    assert found == []


def test_the_diff_pattern_catches_the_calls_it_is_for():
    """Each form of the request matches."""
    for text in ('gh api "repos/$REPO/compare/$last...$SHA"',
                 "gh api repos/o/r/pulls/12/files", "gh pr diff 12",
                 "https://github.com/o/r/pull/12.diff",
                 "-H 'Accept: application/vnd.github.v3.diff'",
                 "https://api.github.com/repos/o/r/compare/a...b"):
        assert DIFF_CALLS.search(text), text


def test_docs_yml_orders_the_commits_with_wiki_order():
    """The step reads the history; no step calls GitHub's compare."""
    docs = (REPO / ".github" / "workflows" / "docs.yml").read_text(
        encoding="utf-8")
    assert "tools/wiki_order.py" in docs
    assert "--filter=tree:0" in docs
