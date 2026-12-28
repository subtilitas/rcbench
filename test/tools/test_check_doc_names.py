"""check_doc_names.py: the names a page quotes are held to the tree.

SPDX-License-Identifier: MIT
"""

import subprocess

import pytest

import check_doc_names as dn


@pytest.fixture
def tree(tmp_path):
    """A small tree with a module, a page's folder and a workflow."""
    for path, text in {
            "shared/a/include/one.h": "#define ONE_MAX 4\nint one_go(void);\n",
            "shared/a/one.c": "/* The first part of\n * the engine. */\n",
            "docs/Other.md": "# Other\n\n## The second part\n"}.items():
        file = tmp_path / path
        file.parent.mkdir(parents=True, exist_ok=True)
        file.write_text(text, encoding="utf-8")
    files = ["docs/Other.md", "shared/a/include/one.h", "shared/a/one.c"]
    return dn.Tree(tmp_path, files)


def paths(tree, text):
    """The names path_hits() finds gone in @p text."""
    return [hit.name for hit in dn.path_hits(dn.Prose("docs/P.md", text),
                                             tree)]


def pairs(tree, text):
    """The pairs pair_hits() refuses in @p text."""
    return [hit.name for hit in dn.pair_hits(dn.Prose("docs/P.md", text),
                                             tree)]


@pytest.mark.parametrize("name", [
    "shared/a/one.c", "one.h", "include/one.h", "shared/a/", "shared/a/*.c",
    "shared/<module>/one.c", "shared/a/{one.c,include/one.h}",
    "shared/a/one.c:1-2",
])
def test_a_path_of_the_tree_passes(tree, name):
    """A path, its end, a folder, a hole and a line number resolve."""
    assert paths(tree, f"See `{name}`.") == []


@pytest.mark.parametrize("name", [
    "shared/b/one.c", "two.h", "shared/a/one.c:3", "shared/a/*.py",
])
def test_a_path_that_is_gone_is_a_hit(tree, name):
    """A gone file, a gone line and a pattern without a file are hits."""
    assert paths(tree, f"See `{name}`.") == [name]


def test_a_name_of_no_file_is_not_judged(tree):
    """A call, a unit and an address are no paths."""
    assert paths(tree, "`one_go()`, `52kB/s`, `http://x.y/z.c`") == []


def test_a_name_stands_in_its_file(tree):
    """Each name of the list before "in" is in the file."""
    assert pairs(tree, "`ONE_MAX` in `one.h`") == []
    assert pairs(tree, "`ONE_MAX`, `ONE_MIN` in\n`one.h`") == [
        "ONE_MIN in one.h"]


def test_a_quoted_title_and_comment_stand_in_their_file(tree):
    """A title and a comment are read over line breaks and stars."""
    assert pairs(tree, '"The second part" in [Other](Other.md#x)') == []
    assert pairs(tree, '"The third part" in [Other](Other.md)') == [
        "The third part in Other.md"]
    assert pairs(tree, '`one.c` (comment "part of the engine")') == []
    assert pairs(tree, '`one.c` (comment "part of the motor")') == [
        "part of the motor in one.c"]


@pytest.fixture(scope="module")
def words():
    """The words of the interface as the repository holds them."""
    return dn.interface_words(dn.ROOT, dn.tracked(root=dn.ROOT))


def said(words, text, page="docs/P-de.md"):
    """The words word_hits() refuses in @p text."""
    return [hit.name for hit in dn.word_hits(dn.Prose(page, text), words)]


def test_the_german_of_the_interface_passes(words):
    """A German key, a workflow job and a constant are known."""
    assert said(words, "NETZTEIL EIN schaltet, `OUT_MAX_SLOTS`.") == []


def test_an_english_key_on_a_german_page_is_a_hit(words):
    """The hit names the German text."""
    hits = list(dn.word_hits(dn.Prose("docs/P-de.md", "Tippe SUPPLY ON."),
                             words))
    assert [h.name for h in hits] == ["SUPPLY ON"]
    assert "NETZTEIL EIN" in str(hits[0])


def test_words_the_interface_does_not_show_are_a_hit(words):
    """Two words in capitals and a quoted message have to be a text."""
    assert said(words, "Unter GELBE WOLKE steht es.") == ["GELBE WOLKE"]
    assert said(words, "Es steht `Der Mond ist heute nicht da.` da.") == [
        "Der Mond ist heute nicht da."]


def test_a_single_english_word_is_judged_in_the_web_help_alone(words):
    """The other pages name fields and commands of the code."""
    assert said(words, "Tippe CANCEL.") == []
    assert said(words, "Tippe CANCEL.",
                "help/content/de/x.md") == ["CANCEL"]


def test_an_exception_needs_a_reason_and_a_form(tmp_path):
    """A line without a comment above it, or without a kind, is refused."""
    file = tmp_path / "allow.txt"
    file.write_text("# Why.\na.md: path: x/*\n*: word: A B: C\n",
                    encoding="utf-8")
    assert dn.read_allowed(file) == [("a.md", "path", "x/*"),
                                     ("*", "word", "A B: C")]
    file.write_text("# Why.\n\na.md: path: x\n", encoding="utf-8")
    with pytest.raises(ValueError, match="no reason"):
        dn.read_allowed(file)
    file.write_text("# Why.\na.md: x\n", encoding="utf-8")
    with pytest.raises(ValueError, match="page: kind: name"):
        dn.read_allowed(file)


@pytest.fixture
def repo(tmp_path, monkeypatch):
    """A git tree of two pages that main() reads as the repository."""
    (tmp_path / "docs").mkdir()
    (tmp_path / "docs" / "A.md").write_text("`docs/B.md`\n", encoding="utf-8")
    subprocess.run(["git", "init", "-q"], cwd=tmp_path, check=True)
    subprocess.run(["git", "add", "docs"], cwd=tmp_path, check=True)
    allow = tmp_path / "allow.txt"
    allow.write_text("", encoding="utf-8")
    monkeypatch.setattr(dn, "ROOT", tmp_path)
    monkeypatch.setattr(dn, "ALLOW", allow)
    monkeypatch.setattr(dn, "interface_words",
                        lambda root, files: dn.Words.__new__(dn.Words))
    return tmp_path


def test_check_fails_on_a_hit_and_on_an_unused_exception(repo, capsys):
    """An exception clears its hit; one that matches nothing is a hit."""
    assert dn.main(["--check"]) == 1
    assert dn.main([]) == 0
    dn.ALLOW.write_text("# Why.\ndocs/A.md: path: docs/B.md\n",
                        encoding="utf-8")
    assert dn.main(["--check"]) == 0
    dn.ALLOW.write_text("# Why.\ndocs/A.md: path: docs/*.md\n"
                        "docs/A.md: path: docs/C.md\n", encoding="utf-8")
    capsys.readouterr()
    assert dn.main(["--check"]) == 1
    assert "docs/C.md: matches nothing" in capsys.readouterr().out


def test_a_page_of_report_only_does_not_fail(monkeypatch, capsys):
    """Its hits are printed; a page outside the list fails."""
    hit = dn.Hit("docs/P-de.md", 3, "word", "A B", "no text holds it")
    monkeypatch.setattr(dn, "find_hits", lambda root, files: [hit])
    monkeypatch.setattr(dn, "read_allowed", lambda path: [])
    monkeypatch.setattr(dn, "REPORT_ONLY", ("docs/P-*",))
    assert dn.main(["--check"]) == 0
    assert "report only: docs/P-de.md:3" in capsys.readouterr().out
    monkeypatch.setattr(dn, "REPORT_ONLY", ())
    assert dn.main(["--check"]) == 1
