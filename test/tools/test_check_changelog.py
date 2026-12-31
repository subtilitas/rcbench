"""check_changelog.py: released sections, entries that stand twice, tags.

SPDX-License-Identifier: MIT
"""

import pathlib
import subprocess

import pytest

import check_changelog as cc

REPO = pathlib.Path(__file__).resolve().parent.parent.parent

TOP = "# Changelog\n\n## Unreleased\n\n"
ONE = "## 0.1.0 - 2026-01-01\n\n- The first entry of all.\n"
ALPHA = "- Alpha switches the supply off when the link is lost.\n"
BETA = "- Beta draws the throttle in the colour of the band.\n"


def git(root, *args, ok=True):
    """Run git in @p root; its output."""
    done = subprocess.run(
        ["git", "-c", "user.name=a", "-c", "user.email=a@b", *args],
        cwd=root, capture_output=True, text=True, check=False)
    assert done.returncode == 0 or not ok, done.stderr
    return done.stdout


def write(root, text):
    """Commit @p text as the change log of @p root."""
    (root / cc.LOG).write_text(text, encoding="utf-8")
    git(root, "add", "-A")
    git(root, "commit", "-q", "-m", "x")


@pytest.fixture
def tree(tmp_path):
    """A repository with a release 0.1.0 and the attributes of this one."""
    root = tmp_path / "repo"
    (root / "tools").mkdir(parents=True)
    git(root, "init", "-q", "-b", "main")
    (root / cc.CHANGED).write_text("# x\n", encoding="utf-8")
    [line] = [line for line in (REPO / ".gitattributes").read_text(
        encoding="utf-8").splitlines() if line.startswith(cc.LOG)]
    (root / ".gitattributes").write_text(line + "\n", encoding="utf-8")
    write(root, TOP + ONE)
    git(root, "tag", "v0.1.0")
    return root


def check(root, capsys):
    """The exit status of --check and what it printed."""
    status = cc.main(["--check"], root)
    return status, capsys.readouterr().out


def branches(root, ours, theirs):
    """Commit two versions on two branches and merge them."""
    git(root, "checkout", "-q", "-b", "topic")
    write(root, theirs)
    git(root, "checkout", "-q", "main")
    write(root, ours)
    git(root, "merge", "-q", "--no-edit", "topic")
    return (root / cc.LOG).read_text(encoding="utf-8")


def test_two_branches_that_add_an_entry_merge(tree, capsys):
    """Both entries stand, and the check passes."""
    text = branches(tree, TOP + ALPHA + "\n" + ONE, TOP + BETA + "\n" + ONE)
    assert ALPHA in text and BETA in text
    assert "<<<" not in text
    assert check(tree, capsys)[0] == 0


def test_an_entry_that_lands_in_a_released_section_fails(tree, capsys):
    """A branch from before the release merges without a conflict."""
    write(tree, TOP + ALPHA + "\n" + ONE)
    release = "# Changelog\n\n## Unreleased\n\n## 0.2.0 - 2026-02-02\n\n"
    git(tree, "checkout", "-q", "-b", "topic")
    write(tree, TOP + BETA + ALPHA + "\n" + ONE)
    git(tree, "checkout", "-q", "main")
    write(tree, release + ALPHA + "\n" + ONE)
    git(tree, "tag", "v0.2.0")
    assert check(tree, capsys)[0] == 0
    git(tree, "merge", "-q", "--no-edit", "topic")
    assert BETA in cc.sections((tree / cc.LOG).read_text())["0.2.0"]
    status, out = check(tree, capsys)
    assert status == 1
    assert ("the section 0.2.0 differs from its tag's in 1 entries, first "
            '"- Beta draws') in out


def test_an_entry_that_two_branches_edit_fails(tree, capsys):
    """Union keeps both versions."""
    write(tree, TOP + ALPHA + "\n" + ONE)
    text = branches(
        tree, TOP + ALPHA.replace("lost.", "lost for 200ms.") + "\n" + ONE,
        TOP + ALPHA.replace("lost.", "gone.") + "\n" + ONE)
    assert text.count("- Alpha") == 2
    status, out = check(tree, capsys)
    assert status == 1
    assert "two entries of Unreleased are nearly one" in out


@pytest.mark.parametrize("first, second, pairs", [
    ("- " + "a" * 58 + " one", "- " + "a" * 58 + " two", 1),
    ("- " + "a" * 57 + " one", "- " + "a" * 57 + "b two", 0),
    ("- Now nine words of ten are the same here",
     "- Then nine words of ten are the same here", 1),
    ("- Two entries on the port", "- Two pages on the band", 0)])
def test_what_counts_as_one_entry(first, second, pairs):
    """The first 60 characters, or 65% of the words."""
    assert len(cc.twice([first, second])) == pairs


def test_a_correction_is_pinned_with_its_reason(tree, capsys):
    """And a change after it fails again."""
    fixed = TOP + ONE.replace("first", "very first")
    write(tree, fixed)
    assert check(tree, capsys)[0] == 1
    assert cc.main(["--pin", "0.1.0", "a", "wrong", "word"], tree) == 0
    assert (tree / cc.CHANGED).read_text().endswith(" | a wrong word\n")
    assert check(tree, capsys)[0] == 0
    write(tree, fixed + BETA)
    status, out = check(tree, capsys)
    assert status == 1
    assert f"0.1.0 is not the one {cc.CHANGED} pins" in out
    cc.main(["--pin", "0.1.0", "again"], tree)
    assert (tree / cc.CHANGED).read_text().count("0.1.0 |") == 1
    assert check(tree, capsys)[0] == 0


def test_a_line_that_is_not_needed_or_out_of_form_fails(tree, capsys):
    """A pin that is stale, unknown, twice, or without a reason."""
    cc.main(["--pin", "0.1.0", "x"], tree)
    path = tree / cc.CHANGED
    path.write_text(path.read_text() + "0.1.0 | " + "0" * 16 + " | y\n"
                    "0.0.9 | " + "0" * 16 + " | y\n0.0.8 | 12\n")
    status, out = check(tree, capsys)
    assert status == 1
    assert "0.1.0 is as its tag has it and needs no line" in out
    assert ":3: 0.1.0 stands twice" in out
    assert "0.0.9 is no section" in out
    assert ":5: not VERSION | DIGEST | REASON" in out


def test_only_a_released_section_is_pinned(tree, capsys):
    """Unreleased has no tag, and a pin needs a reason."""
    assert cc.main(["--pin", "Unreleased", "x"], tree) == 1
    assert cc.main(["--pin", "9.9.9", "x"], tree) == 1
    with pytest.raises(SystemExit):
        cc.main(["--pin", "0.1.0"], tree)


def test_a_shallow_clone_says_what_it_skips_and_fetches_it(
        tree, tmp_path, capsys):
    """As CI's checkout: one commit and no tag."""
    write(tree, TOP + "## 0.2.0 - 2026-02-02\n\n" + BETA + "\n"
          + ONE.replace("first", "last"))
    clone = tmp_path / "clone"
    git(tmp_path, "clone", "-q", "--depth", "1", "--no-tags",
        tree.as_uri(), str(clone))
    status, out = check(clone, capsys)
    assert status == 0
    assert "not compared, no tag in this clone: 0.2.0, 0.1.0" in out
    assert cc.main(["--fetch"], clone) == 0
    status, out = check(clone, capsys)
    assert status == 1
    assert "the section 0.1.0 differs" in out
    assert "not compared, no tag in this clone: 0.2.0;" in out


def test_a_shallow_clone_gets_the_change_logs_and_no_other_file(
        tree, tmp_path, capsys, monkeypatch):
    """The files of all tags are too much for one request in CI."""
    git(tree, "config", "uploadpack.allowFilter", "true")
    (tree / "big.bin").write_text("of the tag\n")
    git(tree, "add", "big.bin")
    git(tree, "commit", "-q", "-m", "big")
    git(tree, "tag", "-f", "v0.1.0")
    big = git(tree, "rev-parse", "v0.1.0:big.bin").strip()
    (tree / "big.bin").write_text("of the head\n")
    git(tree, "add", "big.bin")
    write(tree, TOP + BETA + "\n" + ONE.replace("first", "last"))
    clone = tmp_path / "clone"
    git(tmp_path, "clone", "-q", "--depth", "1", "--no-tags",
        tree.as_uri(), str(clone))
    assert cc.main(["--fetch"], clone) == 0
    # Nothing more is fetched from here on.
    monkeypatch.setenv("GIT_NO_LAZY_FETCH", "1")
    status, out = check(clone, capsys)
    assert status == 1
    assert "the section 0.1.0 differs" in out
    assert subprocess.run(["git", "cat-file", "-e", big], cwd=clone,
                          capture_output=True, check=False).returncode != 0


def test_a_full_clone_keeps_its_history(tree, tmp_path, capsys):
    """--depth would make it a shallow one."""
    write(tree, TOP + BETA + "\n" + ONE)
    clone = tmp_path / "clone"
    git(tmp_path, "clone", "-q", "--no-tags", tree.as_uri(), str(clone))
    assert cc.main(["--fetch"], clone) == 0
    assert git(clone, "rev-parse", "--is-shallow-repository") == "false\n"
    assert git(clone, "tag") == "v0.1.0\n"


def test_a_remote_that_does_not_answer_fails_the_fetch(tree, capsys):
    """CI does not pass on a comparison it could not make."""
    write(tree, TOP + "## 0.2.0 - 2026-02-02\n\n" + BETA + "\n" + ONE)
    assert cc.main(["--fetch"], tree) == 1
    assert "cannot be read" in capsys.readouterr().err


def test_the_change_log_of_the_tree_agrees(capsys):
    """The repository's own; without tags the pins alone are held."""
    assert cc.main(["--check"]) == 0
