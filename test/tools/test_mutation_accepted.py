"""mutation_accepted.py: which survivors of the weekly run are new.

SPDX-License-Identifier: MIT
"""

import json
import pathlib

import pytest

import mutate as mu
import mutation_accepted as ma

ON_C = """\
#define LIMIT 9u
static int
on(int n) /* the first */
{
    return n < 3 || n < 3;   /* twice */
}

void off(struct s *p)
{
    p->a = 0;
    p->b = 0;
    p->a = 0;
}
"""
HIGH_C = "int high(int n)\n{\n    return n > 7;\n}\n"
ENTRY = """\
[[accepted]]
path = "{path}"
in = "{function}"
line = "{line}"
changes = {changes}
reason = "{reason}"
"""


def entry(path="shared/safety/on.c", function="off", line="p->a = 0;",
          changes=("drop",), reason="p is written once more below."):
    """One entry of the list."""
    return ENTRY.format(path=path, function=function, line=line,
                        changes=json.dumps(list(changes)), reason=reason)


@pytest.fixture
def tree(tmp_path, monkeypatch):
    """A tree with one file a folder; returns (root, write the list)."""
    for folder, name, text in (("safety", "on.c", ON_C),
                               ("outputs", "high.c", HIGH_C)):
        (tmp_path / "shared" / folder).mkdir(parents=True)
        (tmp_path / "shared" / folder / name).write_text(text)
    (tmp_path / "test").mkdir()
    monkeypatch.setattr(mu, "REPO", tmp_path)

    def write(*entries):
        (tmp_path / ma.LIST).write_text("# head\n" + "\n".join(entries))

    write()
    return tmp_path, write


def shard(root, survived, index=0, count=1, left=None, rename=str):
    """Write a shard's results: every mutant, and these survive.

    Args:
        root: The tree.
        survived: (line, after) of each survivor in either file.
        index: The shard.
        count: The number of shards.
        left: {path: mutants not run}.
        rename: What the result's path becomes.

    Returns:
        The folder of the results.
    """
    folder = root / "results"
    folder.mkdir(exist_ok=True)
    out = []
    for path in ("shared/safety/on.c", "shared/outputs/high.c"):
        for m in mu.file_mutants(path, (root / path).read_text()):
            hit = (m.line, m.after) in survived or (
                m.line, m.after, m.column) in survived
            out.append({"path": rename(m.path), "line": m.line,
                        "column": m.column, "kind": m.kind,
                        "before": m.before, "after": m.after,
                        "result": "survived" if hit else "killed"})
    (folder / f"{index}.json").write_text(json.dumps({
        "shard": f"{index}/{count}", "results": out[index::count],
        "not_run_files": left or {}}))
    return folder


def run(root, *args):
    """Run the tool on the tree."""
    return ma.main([str(a) for a in args], root)


def test_a_mutant_is_named_by_function_code_and_change(tree):
    """Comments and gaps do not count; a #define is in no function."""
    root, _ = tree
    got = {(line, kind, after): name for (line, _, kind, after), name in
           ma.names("shared/safety/on.c", ON_C).items()}
    assert got[1, "bound", "10u"] == (
        ("shared/safety/on.c", "", "#define LIMIT 9u"), "9u -> 10u")
    assert got[5, "flip", "<="] == (
        ("shared/safety/on.c", "on", "return n < 3 || n < 3;"), "< -> <=")
    assert got[10, "drop", "(void)0;"] == (
        ("shared/safety/on.c", "off", "p->a = 0;"), "drop")


def test_a_name_survives_a_line_that_moves():
    """New lines above change no name."""
    before = ma.names("shared/safety/on.c", ON_C)
    after = ma.names("shared/safety/on.c", "/* new */\n\n" + ON_C)
    assert list(before.values()) == list(after.values())


def test_a_new_survivor_in_safety_fails_the_run(tree, capsys):
    """And is named with its line, its change and the summary's row."""
    root, _ = tree
    folder = shard(root, {(11, "(void)0;")})
    page = root / "summary.md"
    assert run(root, "--judge", folder, "--shards", 1,
               "--summary", page) == 1
    out = capsys.readouterr().out
    assert ("::error file=shared/safety/on.c,line=11::new survivor: drop in "
            "`p->b = 0;`") in out
    assert "1 survived, 1 new, 1 of them in shared/safety/" in out
    assert "| `shared/safety/on.c:11` | off | `drop` in `p->b = 0;` |" in (
        page.read_text())


def test_an_accepted_survivor_passes(tree, capsys):
    """The same run with the entry."""
    root, write = tree
    write(entry(line="p->b = 0;"))
    assert run(root, "--check") == 0
    folder = shard(root, {(11, "(void)0;")})
    assert run(root, "--judge", folder, "--shards", 1) == 0
    assert "1 survived, 0 new" in capsys.readouterr().out


def test_a_new_survivor_elsewhere_is_named_and_passes(tree, capsys):
    """shared/outputs is a report."""
    root, _ = tree
    folder = shard(root, {(3, ">=")})
    page = root / "summary.md"
    assert run(root, "--judge", folder, "--shards", 1,
               "--summary", page) == 0
    assert "::notice file=shared/outputs/high.c,line=3::" in (
        capsys.readouterr().out)
    assert "New elsewhere." in page.read_text()


def test_one_accepted_of_two_alike_leaves_the_second_new(tree, capsys):
    """`p->a = 0;` stands twice in off(): one drop is accepted."""
    root, write = tree
    write(entry())
    both = shard(root, {(10, "(void)0;"), (12, "(void)0;")})
    assert run(root, "--judge", both, "--shards", 1) == 1
    assert "2 survived, 1 new" in capsys.readouterr().out
    write(entry(changes=("drop", "drop")))
    assert run(root, "--judge", both, "--shards", 1) == 0
    write(entry(changes=("drop",) * 3))
    assert run(root, "--check") == 1
    assert "accepted 3 time(s), and the tree has 2" in (
        capsys.readouterr().err)


def test_alike_survivors_in_two_shards_count_together(tree):
    """Each shard has one of them; the run has two."""
    root, write = tree
    write(entry())
    alike = {(10, "(void)0;"), (12, "(void)0;")}
    for index in range(3):
        folder = shard(root, alike, index, 3)
    assert run(root, "--judge", folder, "--shards", 3) == 1


def test_a_shard_without_a_result_fails(tree, capsys):
    """A run that lost a shard did not answer."""
    root, _ = tree
    folder = shard(root, set(), 0, 2)
    assert run(root, "--judge", folder, "--shards", 2) == 1
    assert "shards 0/2; want 0/2, 1/2" in capsys.readouterr().err
    empty = root / "none"
    empty.mkdir()
    assert run(root, "--judge", empty, "--shards", 2) == 1


def test_results_of_another_tree_are_refused(tree, capsys):
    """A line that is no mutant here gets no name by chance."""
    root, _ = tree
    folder = shard(root, set())
    path = root / "shared/safety/on.c"
    path.write_text("\n" + path.read_text())
    assert run(root, "--judge", folder, "--shards", 1) == 1
    assert "is no mutant of this tree" in capsys.readouterr().err


def test_what_did_not_run_is_a_warning(tree, capsys):
    """Only the mutants of shared/safety are owed each week."""
    root, _ = tree
    folder = shard(root, set(), left={"shared/safety/on.c": 4,
                                      "shared/outputs/high.c": 90})
    assert run(root, "--judge", folder, "--shards", 1) == 0
    assert "::warning::4 mutants of shared/safety/ did not run" in (
        capsys.readouterr().out)


def test_an_entry_the_suite_kills_is_named(tree):
    """The list gets shorter when a test is added."""
    root, write = tree
    write(entry(line="p->b = 0;"))
    page = root / "summary.md"
    assert run(root, "--judge", shard(root, set()), "--shards", 1,
               "--summary", page) == 0
    text = page.read_text()
    assert "The suite kills these now" in text
    assert "in off(): `p->b = 0;`, `drop`" in text


@pytest.mark.parametrize("entries, said", [
    ([entry(reason=" ")], "gives no reason"),
    ([entry(line="p->c = 0;")], "the tree has 0 such mutant(s)"),
    ([entry(function="on")], "the tree has 0 such mutant(s)"),
    ([entry(changes=())], "changes is a list of texts"),
    ([entry(), entry()], "has 2 entries; want 1"),
    ([entry(line="p->b = 0;"), entry()], "is out of order"),
    ([entry().replace("reason", "why")], "has the fields"),
    (["[accepted"], "test/mutation_accepted.toml:"),
    (["[other]"], "not [[accepted]]")])
def test_a_list_that_does_not_hold_fails_the_check(tree, capsys, entries,
                                                   said):
    """Each with the place or the entry's number."""
    root, write = tree
    write(*entries)
    assert run(root, "--check") == 1
    assert said in capsys.readouterr().err


def test_the_entries_of_a_run_are_the_list_but_for_the_reason(tree, capsys):
    """Paste, write the reason, and the run passes."""
    root, write = tree
    folder = shard(root, {(5, "<="), (12, "(void)0;"), (3, ">=")})
    assert run(root, "--entries", folder) == 0
    text = capsys.readouterr().out
    assert text.count("[[accepted]]") == 3
    assert 'changes = ["< -> <=", "< -> <="]' in text
    write(text)
    assert run(root, "--check") == 1
    write(text.replace('reason = ""', 'reason = "Equal."'))
    assert run(root, "--check") == 0
    assert run(root, "--judge", folder, "--shards", 1) == 0


def test_a_bar_in_the_code_keeps_the_table(tree):
    """A cell with || is escaped."""
    root, _ = tree
    page = root / "summary.md"
    run(root, "--judge", shard(root, {(5, "<=")}), "--shards", 1,
        "--summary", page)
    assert r"`return n < 3 \|\| n < 3;`" in page.read_text()


def test_the_list_of_the_tree_holds():
    """What ci.yml runs."""
    root = pathlib.Path(ma.__file__).resolve().parent.parent
    assert ma.main(["--check"], root) == 0
