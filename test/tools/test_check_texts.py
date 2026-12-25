"""check_texts.py: the forbidden words of the glossary and their baseline.

A scratch tree with a table, a node source, a web page and two Markdown
pages is checked, then a word is put into each.

SPDX-License-Identifier: MIT
"""

import re

import pytest

import check_texts as ct
import textdb as db
from test_textdb import COLUMNS, HEAD, git_tree

GLOSSARY = COLUMNS + (
    "node\tnode\tModul\t\t\twireless device\tNode; *-Node\n"
    "link\tlink\tVerbindung\t\t\t\t=Link\n"
    "armed\tARMED\tARMED\t\t\t\tscharf*\n"
    "trip\ttrip\tAbschaltung\t\t\t\t=TRIPPED\n")
FILES = {
    db.GLOSSARY_PATH: GLOSSARY,
    db.TABLE_PATH: HEAD + 'UI_TEXT(A, 0, "NODE", "MODUL")\n'
                          'UI_TEXT(B, 0, "x", NULL)\n',
    db.NODE_TABLE_PATH: 'UI_NODE_TEXT(N, "x", "y")\n',
    "firmware/node/main/a.c":
        'static const char *const k[1][2] = { { "x", "y" } };\n',
    "viewer/src/a.ts": "const S = { a: ['x', 'y'] };\n",
    "docs/A.md": "# A\n\nThe node.\n",
    "docs/A-de.md": "# A\n\nDas Modul und sein Node.\n",
    "help/content/de/a.md": "# A\n\nDas Modul.\n",
    ct.BASELINE_PATH: "docs/A-de.md\tnode.de\t1\n",
}


@pytest.fixture
def tree(tmp_path):
    """The scratch tree, green as it is."""
    return git_tree(tmp_path, FILES)


def swap(root, name, old, new):
    """Replaces one text of a file that holds it once."""
    path = root / name
    text = path.read_text(encoding="utf-8")
    assert text.count(old) == 1
    path.write_text(text.replace(old, new), encoding="utf-8", newline="\n")


def test_the_tree_as_it_is_passes(tree, capsys):
    """The one use in the tree is in the baseline."""
    assert ct.main(["--check"], tree) == 0
    assert "1 in the baseline" in capsys.readouterr().out


@pytest.mark.parametrize("name, old, new, line, term", [
    (db.TABLE_PATH, '"MODUL"', '"NODE"', 4, "node.de"),
    (db.TABLE_PATH, '"NODE"', '"WIRELESS DEVICE"', 4, "node.en"),
    (db.TABLE_PATH, '"MODUL"', '"TRIPPED"', 4, "trip.de"),
    ("firmware/node/main/a.c", '"y"', '"ALLES SCHARF"', 1, "armed.de"),
    (db.NODE_TABLE_PATH, '"y"', '"ALLES SCHARF"', 1, "armed.de"),
    ("viewer/src/a.ts", "'y'", "'Der Link'", 1, "link.de"),
    ("docs/A.md", "The node", "The wireless\ndevice", 3, "node.en"),
    ("docs/A-de.md", "Modul", "Node", 3, "node.de"),
    ("help/content/de/a.md", "Modul", "Servo-Node", 3, "node.de"),
])
def test_a_new_use_fails_in_every_place(tree, capsys, name, old, new, line,
                                        term):
    """The file, the line, the term and the glossary's word are named."""
    swap(tree, name, old, new)
    assert ct.main(["--check"], tree) == 1
    err = capsys.readouterr().err
    assert f"{name}: {term}: " in err and f"{name}:{line}:" in err
    assert ct.advice(term, db.glossary(tree / db.GLOSSARY_PATH)) in err


@pytest.mark.parametrize("name, old, new", [
    ("docs/A-de.md", "Das Modul", "Das `Node` ([x](Node-de.md))"),
    ("docs/A-de.md", "Das Modul", "SERVO NODE"),
    ("docs/A-de.md", "Das Modul", "<!-- glossary -->\nNode\n"
                                  "<!-- /glossary -->\nDas Modul"),
    ("docs/A.md", "The node", "Der Link, scharf"),
    ("viewer/src/a.ts", "'y'", "'{Link} <b class=\"Link\">y</b>'"),
    (db.TABLE_PATH, '"MODUL"', '"LINK, Link-Page, Sub-Link, Nodes-Datei"'),
])
def test_what_is_no_use_passes(tree, name, old, new):
    """Code, targets, capitals on a page, markup, a longer word."""
    swap(tree, name, old, new)
    assert ct.main(["--check"], tree) == 0


@pytest.mark.parametrize("name, old, new, term", [
    (db.TABLE_PATH, '"NODE"', '"THE BATCH NEEDS AN RSN9"', "node9.en"),
    (db.TABLE_PATH, '"MODUL"', '"NUR AM RSN9"', "node9.de"),
    ("docs/A.md", "The node", "The RSN9", "node9.en"),
    ("docs/A.md", "The node", "The rsn9 carrier", "node9.en"),
    ("docs/A-de.md", "Das Modul", "Der rsn9-Carrier", "node9.de"),
    ("help/content/de/a.md", "Modul", "RSN9", "node9.de"),
])
def test_a_word_with_an_exclamation_mark_fails_in_capitals_too(
        tree, capsys, name, old, new, term):
    """A name no page shows, in capitals or not; as code it passes."""
    path = tree / db.GLOSSARY_PATH
    path.write_text(path.read_text(encoding="utf-8")
                    + "node9\tnode(9x)\tModul(9x)\t\t\t!rsn9*\t!rsn9*\n",
                    encoding="utf-8", newline="\n")
    assert ct.main(["--check"], tree) == 0
    swap(tree, name, old, new)
    assert ct.main(["--check"], tree) == 1
    assert f"{name}: {term}: " in capsys.readouterr().err


def test_the_servo_node_has_one_name():
    """The repository's glossary forbids RSN9 and the older names."""
    terms = tuple(db.glossary())
    for lang, page, bad in (("en", True, "RSN9"), ("en", False, "RSN9 4.47"),
                            ("en", True, "the remote servo node"),
                            ("de", True, "der rsn9-Carrier"),
                            ("de", True, "das Servomodul"),
                            ("de", False, "SERVO-MODUL")):
        assert ct.hits(bad, terms, lang, page), bad
    for lang, good in (("en", "the servo node(9x), SERVO NODE(9x)"),
                       ("de", "das Servo Modul(9x), des Servo Moduls")):
        assert ct.hits(good, terms, lang) == [], good


def test_a_removed_use_passes_and_update_lowers_the_count(tree, capsys):
    """--update takes the count off, and the old use fails from then on."""
    swap(tree, "docs/A-de.md", "sein Node", "sein Teil")
    assert ct.main(["--check"], tree) == 0
    assert "1 use(s) fewer" in capsys.readouterr().out
    assert ct.main(["--update"], tree) == 0
    text = (tree / ct.BASELINE_PATH).read_text(encoding="utf-8")
    assert text == ct.BASELINE_HEAD
    swap(tree, "docs/A-de.md", "sein Teil", "sein Node")
    assert ct.main(["--check"], tree) == 1


@pytest.mark.parametrize("named", ["docs/A.md", "node", "node.en"])
def test_update_raises_a_count_only_where_it_is_named(tree, named):
    """A bare --update cannot hide a new use; one with its name writes it."""
    swap(tree, "docs/A.md", "The node", "The wireless device")
    assert ct.main(["--update"], tree) == 0
    assert ct.main(["--check"], tree) == 1
    assert ct.main(["--update", named], tree) == 0
    assert ct.main(["--check"], tree) == 0
    assert "docs/A.md\tnode.en\t1\n" in (
        tree / ct.BASELINE_PATH).read_text(encoding="utf-8")


def test_the_longer_of_two_words_at_one_place_counts():
    """A use counts once, under the word that covers it."""
    terms = tuple(db.parse_glossary(
        COLUMNS + "a\tx\tx\t\t\t\tServo-Node; Node\n"
        "b\ty\ty\t\t\t\tServo-Node am Panel; *-Node\n"))
    assert ct.hits("Der Servo-Node am  Panel, ein Node", terms, "de") == [
        (4, "b.de", "Servo-Node am Panel"), (30, "a.de", "Node")]


def test_the_list_and_the_table_of_uses(tree, capsys):
    """--list names each use; no argument counts by place."""
    assert ct.main(["--list", "node"], tree) == 0
    assert "docs/A-de.md:3: Node:" in capsys.readouterr().out
    assert ct.main([], tree) == 0
    assert re.search(r"node\.de +0 +0 +0 +0 +0 +1 +1\n",
                     capsys.readouterr().out)
    with pytest.raises(SystemExit, match="no term nodes"):
        ct.main(["--list", "nodes"], tree)


@pytest.mark.parametrize("line", ["a\tb\n", "a\tb\tx\n",
                                  "a\tb\t1\na\tb\t2\n"])
def test_a_baseline_of_another_form_stops_the_tool(tree, line):
    """A merge that leaves a line twice is no silent pass."""
    (tree / ct.BASELINE_PATH).write_text(line, encoding="utf-8")
    with pytest.raises(SystemExit, match="check_texts_baseline.txt:"):
        ct.main(["--check"], tree)


def test_no_word_of_the_glossary_is_forbidden_by_it():
    """The repository's glossary does not forbid its own words."""
    terms = tuple(db.glossary())
    for term in terms:
        for lang, words in (("en", term.en), ("de", term.de)):
            found = [h for h in ct.hits(words, terms, lang)]
            assert found == [], (term.key, found)
