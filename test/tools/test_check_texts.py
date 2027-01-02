"""check_texts.py: the forbidden words of the glossary and their baseline.

A scratch tree with a table, a node source, a web page and two Markdown
pages is checked, then a word is put into each.

SPDX-License-Identifier: MIT
"""

import re

import pytest

import check_texts as ct
import device_names as dn
import refusal_texts as rt
import text_length as tl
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


# Terms whose German word is forbidden for another concept: "Ruderhorn" is
# the control horn's word and the servo horn's forbidden one.
CONTEXT_WORDS = {"control-horn"}


def test_no_word_of_the_glossary_is_forbidden_by_it():
    """The repository's glossary does not forbid its own words."""
    terms = tuple(db.glossary())
    for term in terms:
        if term.key in CONTEXT_WORDS:
            continue
        for lang, words in (("en", term.en), ("de", term.de)):
            found = [h for h in ct.hits(words, terms, lang)]
            assert found == [], (term.key, found)


@pytest.mark.parametrize("text, found", [
    ("Ändere das Ruderhorn am Ruder.", []),
    ("Prüfe den Ruderhornweg.", ["Ruderhornweg"]),
    ("Halte die Ruderhörner frei.", ["Ruderhörner"]),
    ("Das Servohorn fährt auf NEUTRAL.", []),
    ("Prüfe Horn und Gestänge.", []),
])
def test_the_servos_lever_is_a_servohorn_not_a_ruderhorn(text, found):
    """Ruderhorn names the horn of a control surface alone.

    The linkage check names both levers, so the word itself is allowed; its
    travel and its plural are the servo's and stay forbidden.
    """
    terms = tuple(db.glossary())
    assert [w for _, _, w in ct.hits(text, terms, "de")] == found


# ------------------------------------------------- a refusal's way out

def refusal(tree, en, de, allowed=""):
    """Puts one text in the table and the list, and runs the check."""
    path = tree / db.TABLE_PATH
    path.write_text(path.read_text(encoding="utf-8")
                    + f'UI_TEXT(R, 94, "{en}", {de})\n',
                    encoding="utf-8", newline="\n")
    (tree / rt.ALLOW_PATH).parent.mkdir(exist_ok=True)
    (tree / rt.ALLOW_PATH).write_text(allowed, encoding="utf-8",
                                      newline="\n")
    return ct.main(["--check"], tree)


@pytest.mark.parametrize("en, de", [
    ("The card is full: the run is not saved.", '"Die Karte ist voll."'),
    ("NOT SAVED, THE CARD IS FULL: DELETE FILES",
     '"NICHT GESPEICHERT, DIE KARTE IST VOLL"'),
    ("The IOmcu could not hold the update now.", "NULL"),
    ("The sensor did not answer the last read.", "NULL"),
])
def test_a_refusal_without_a_way_out_fails(tree, capsys, en, de):
    """In English, or in German alone; the key and the list are named."""
    assert refusal(tree, en, de) == 1
    err = capsys.readouterr().err
    assert f"{db.TABLE_PATH}:6: R refuses" in err and rt.ALLOW_PATH in err


@pytest.mark.parametrize("en, de", [
    ("NOT SAVED, THE CARD IS FULL: DELETE FILES",
     '"NICHT GESPEICHERT, KARTE VOLL: LÖSCHE DATEIEN"'),
    ("The card does not read. Insert it again.",
     '"Die Karte ist nicht lesbar: Lege sie neu ein."'),
    ("%s: NO CHANNELS. SWITCH IT OFF AND ON; IF IT STAYS SO, UPDATE IT",
     '"%s: KEINE KANÄLE. BLEIBT ES SO, AKTUALISIERE ES"'),
    ("NOT ARMED", '"NICHT ARMED"'),
    ("The outputs are off and stay so for 1s.", '"Alles ist 1s aus."'),
])
def test_a_way_out_a_tag_and_a_statement_pass(tree, en, de):
    """An action in both languages, a short state, no refusal at all."""
    assert refusal(tree, en, de) == 0


@pytest.mark.parametrize("en, de", [
    ("The card is locked and nothing was saved.",
     '"Karte gesperrt: Schiebe den Riegel."'),
    ("The run ended after 3 of 4 steps, move on.",
     '"Der Lauf endete: Starte neu."'),
    ("The supply went off in the middle of it.",
     '"Die Versorgung ging aus: Prüfe sie."'),
    ("LIST CHANGED, PIN NOT KEPT, PICK IT AGAIN",
     '"LISTE GEÄNDERT: WÄHLE NEU"'),
    ("The card does not read. Insert it again.",
     '"Karte nicht lesbar: neu einstecken."'),
    ("The card does not read. Insert it again.",
     '"Karte nicht lesbar, noch einmal."'),
])
def test_a_verb_counts_after_a_colon_or_a_full_stop_alone(tree, en, de):
    """After a comma, as a German infinitive or as "neu" it is no action."""
    assert refusal(tree, en, de) == 1


def test_an_exception_needs_its_reason_and_its_text(tree, capsys):
    """An entry stands with a reason while a text needs it."""
    text = ("The sensor did not answer the last read.", "NULL")
    assert refusal(tree, *text, "# why\nR\tthe panel asks again\n") == 0
    (tree / rt.ALLOW_PATH).write_text("R*\ta\nOLD\tb\n", encoding="utf-8")
    assert ct.main(["--check"], tree) == 1
    assert "no text needs OLD" in capsys.readouterr().err
    (tree / rt.ALLOW_PATH).write_text("R\n", encoding="utf-8")
    with pytest.raises(SystemExit, match="refusals.txt:1: not one key"):
        ct.main(["--check"], tree)


def test_an_exception_with_a_text_that_has_no_way_out_fails(tree, capsys):
    """"with KEY" names a text of the tables that has the way out."""
    text = ("The sensor did not answer the last read.", "NULL")
    assert refusal(tree, *text, "R\twith A: its second line\n") == 1
    assert "A is no text that names a way out" in capsys.readouterr().err
    swap(tree, db.TABLE_PATH, '"NODE", "MODUL"',
         '"Check the node", "Prüfe das Modul"')
    assert ct.main(["--check"], tree) == 0


@pytest.mark.parametrize("name, old, new, want", [
    (db.TABLE_PATH, '"NODE", "MODUL"', '"x", "Servo-Modul"',
     '"Servo-Modul" is written "Servo Modul"'),
    (db.TABLE_PATH, '"NODE", "MODUL"', '"SERVONODE", "x"',
     '"SERVONODE" is written "servo node"'),
    ("viewer/src/a.ts", "['x', 'y']", "['Pd Mini', 'PD mini']",
     '"Pd Mini" is written "PD mini"'),
    ("viewer/src/a.ts", "['x', 'y']", "['The servo node', 'Das Ding']",
     'the English names "servo node", the German not "Servo Modul"'),
    ("docs/A-de.md", "Das Modul und", "Des Servomoduls",
     '"Servomoduls" is written "Servo Modul"'),
])
def test_a_device_written_otherwise_fails(tree, capsys, name, old, new, want):
    """Other case, other joint, and a German that names no device."""
    with (tree / db.GLOSSARY_PATH).open("a", encoding="utf-8") as f:
        f.write("servo-node\tservo node\tServo Modul\n"
                "pd-mini\tPD mini\tPD mini\n")
    assert ct.main(["--check"], tree) == 0
    capsys.readouterr()
    swap(tree, name, old, new)
    assert ct.main(["--check"], tree) == 1
    err = capsys.readouterr().err
    assert want in err
    assert "a device has one name" in err


@pytest.mark.parametrize("en, de", [
    ("Servo nodes", "Des Servo Moduls"),
    ("SERVO NODE", "SERVO MODUL"),
    ("The PD mini's output", "Der PD-mini-Ausgang"),
    ("a servo-node port", "Ein Servo Modul"),
    ("servo", "Modulo"),
])
def test_a_devices_forms_pass(en, de):
    """Capitals, endings, the hyphens of a compound."""
    names = {"en": {"s": "servo node", "p": "PD mini"},
             "de": {"s": "Servo Modul", "p": "PD mini"}}
    assert not list(dn.misspelled(en, names["en"]))
    assert not list(dn.misspelled(de, names["de"]))


def test_every_device_is_in_the_glossary():
    """A row taken out of the glossary would take its rule with it."""
    keys = {t.key for t in db.glossary()}
    assert [k for k in dn.DEVICES if k not in keys] == []


@pytest.mark.parametrize("key, en, de, want", [
    ("ALERT_X", 20, 20, None),
    ("ALERT_X", 21, 3, "ALERT_X: 21 words in English, at most 20"),
    ("BF_X", 3, 21, "BF_X: 21 words in German, at most 20"),
    ("BH_X", 40, 40, None),
    ("BH_X", 3, 41, "BH_X: 41 words in German, at most 40"),
    ("KP_LONG", 60, 60, None),
])
def test_an_error_text_has_a_number_of_words(key, en, de, want):
    """A line 20, a box 40, and a text that is no error any number."""
    text = db.Text("table", db.TABLE_PATH, 5, key, "word " * en, "Wort " * de,
                   macro="UI_TEXT")
    found = tl.problems([text])
    assert found == ([] if want is None else [f"{db.TABLE_PATH}:5: {want}"])


def test_a_refusal_counts_as_an_error():
    """Whatever its key: 21 words that refuse are one too many."""
    text = db.Text("table", db.TABLE_PATH, 5, "KP_X",
                   "refused " + "word " * 20, None, macro="UI_TEXT")
    assert len(tl.problems([text])) == 2


def test_a_word_of_a_text_table_stays_with_a_reason(tree):
    """--update keeps the reason; without one the baseline is no baseline."""
    swap(tree, db.TABLE_PATH, '"NODE", "MODUL"', '"NODE", "NODE"')
    base = tree / ct.BASELINE_PATH
    with base.open("a", encoding="utf-8") as f:
        f.write(f"{db.TABLE_PATH}\tnode.de\t2\tthe option's name\n")
    assert ct.main(["--check"], tree) == 0
    assert ct.main(["--update"], tree) == 0
    assert (f"{db.TABLE_PATH}\tnode.de\t1\tthe option's name\n"
            in base.read_text(encoding="utf-8"))
    swap(tree, ct.BASELINE_PATH, "\tthe option's name", "")
    with pytest.raises(SystemExit, match="stays with a reason"):
        ct.main(["--check"], tree)
