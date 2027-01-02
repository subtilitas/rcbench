"""gen_panel_words.py: a page quotes the words its release shows.

SPDX-License-Identifier: MIT
"""

import json
import subprocess

import pytest

import gen_panel_words as gw
import textdb as db

TABLE = """\
UI_TEXT(BIND, 0, "BIND", "BINDEN")
UI_TEXT(TAB, 0, "  TRAVEL", "  WEG")
UI_TEXT(FMT, 0, "%u ROWS", "%u ZEILEN")
UI_SERVO_TEXT(STOP, "STOP", "STOP")
UI_SETTING_LABEL(SET_N, "Node", "Modul")
UI_SETTING_HELP(SET_N, "A node", "Ein Modul")
UI_OPTIONS(src)
UI_OPTION("WIRED", NULL)
UI_OPTIONS_END(src)
"""
NODE_C = ('static const char *const k[2][2] = '
          '{ { "ROLE", "ROLLE" }, { "A", "B" } };\n')
CONF = """\
const S = {
  x: [`Tap ${EN.BIND} on ${EN.SET_N}.`, `Tippe ${DE.BIND}, ${DE.SET_N}.`],
  y: [`${FRESH.ROLE} is ${EN['src[0]']}`,
    `${FRESH.ROLE} auf ${DE['src[0]']}`],
};
"""
LITERALS = "*\tSTOP\tSTOP\tthe command\n"


def git(root, *args):
    """Runs git in the toy tree."""
    subprocess.run(["git", "-c", "user.name=a", "-c", "user.email=a@b",
                    *args], cwd=root, check=True, capture_output=True)


def put(root, name, text):
    """Writes a file of the toy tree."""
    path = root / name
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(text, encoding="utf-8")


def change(root, name, old, new):
    """Replaces a text in a file of the toy tree."""
    src = (root / name).read_text(encoding="utf-8")
    assert old in src
    put(root, name, src.replace(old, new))


@pytest.fixture
def tree(tmp_path, monkeypatch, capsys):
    """Two releases, the pages written for them, and a clean check.

    v0.2.0 is stable and has BIND as ZUORDNEN, v0.3.0-rc1 the words of
    TABLE with the nodes' words still in a C array; node_text.def follows.
    """
    monkeypatch.delenv(gw.BEFORE_TAG_ENV, raising=False)
    git(tmp_path, "init", "-q")
    put(tmp_path, db.TABLE_PATH, TABLE.replace("BINDEN", "ZUORDNEN"))
    put(tmp_path, "firmware/node/main/a.c", NODE_C)
    git(tmp_path, "add", ".")
    git(tmp_path, "commit", "-qm", "a")
    git(tmp_path, "tag", "v0.2.0")
    put(tmp_path, db.TABLE_PATH, TABLE)
    git(tmp_path, "commit", "-qam", "b")
    git(tmp_path, "tag", "v0.3.0-rc1")
    put(tmp_path, db.NODE_TABLE_PATH, 'UI_NODE_TEXT(ROLE, "ROLE", "ROLLE")\n')
    put(tmp_path, "configurator/package.json",
        json.dumps({"version": "0.3.0-rc1"}))
    put(tmp_path, "configurator/core/a.ts", CONF)
    put(tmp_path, "flasher/src/i18n.ts",
        "const S = { a: [`Tap ${EN.BIND}. STOP`,\n"
        "  `Tippe ${DE.BIND}. STOP`] };\n")
    put(tmp_path, gw.LITERALS, LITERALS)
    assert gw.main([], tmp_path) == 0
    git(tmp_path, "add", ".")
    git(tmp_path, "commit", "-qm", "c")
    assert gw.main(["--strict"], tmp_path) == 0
    capsys.readouterr()
    return tmp_path


def words(root, page):
    """The words of a page's generated file."""
    return db.panel_words((root / db.QUOTED[page]).read_text("utf-8"))


def test_each_page_has_the_words_of_its_release(tree):
    """The label, not the help; an option; the node's word by its English."""
    assert words(tree, "configurator") == {
        "BIND": ("BIND", "BINDEN"), "ROLE": ("ROLE", "ROLLE"),
        "SET_N": ("Node", "Modul"), "src[0]": ("WIRED", "WIRED")}
    assert words(tree, "flasher") == {"BIND": ("BIND", "ZUORDNEN")}
    src = (tree / db.QUOTED["flasher"]).read_text(encoding="utf-8")
    assert "at the tag v0.2.0" in src


def test_the_tools_show_the_sentence_with_its_words(tree):
    """textdb.filled(), as tools/texts.py prints it."""
    texts = [t for t in db.filled(db.read_all(tree), tree)
             if t.kind == "configurator"]
    assert [(t.en, t.de) for t in texts] == [
        ("Tap BIND on Node.", "Tippe BINDEN, Modul."),
        ("ROLE is WIRED", "ROLE auf WIRED")]


def test_a_word_of_the_tree_changes_no_page_and_is_named(tree, capsys):
    """A renamed button and one that is gone: status 0, both listed."""
    change(tree, db.TABLE_PATH, "BINDEN", "KOPPELN")
    # The page names ROLE as a device without a language shows it.
    change(tree, db.NODE_TABLE_PATH, "ROLLE", "AUFGABE")
    change(tree, db.TABLE_PATH, "UI_SETTING_LABEL(SET_N,",
           "UI_SETTING_LABEL(SET_NODE,")
    assert gw.main(["--strict"], tree) == 0
    out = capsys.readouterr().out
    assert "ROLE" not in out
    assert ("note: configurator: BIND is 'BIND', 'BINDEN' in v0.3.0-rc1 and "
            "'BIND', 'KOPPELN' in the tree") in out
    assert "SET_N 'Node', 'Modul' of v0.3.0-rc1 is no longer" in out


def test_the_next_release_brings_its_words(tree, capsys):
    """The check fails after the bump until the file is written again."""
    change(tree, db.TABLE_PATH, "BINDEN", "KOPPELN")
    git(tree, "commit", "-qam", "d")
    git(tree, "tag", "v0.4.0")
    put(tree, "configurator/package.json", json.dumps({"version": "0.4.0"}))
    assert gw.main(["--check"], tree) == 1
    said = capsys.readouterr()
    assert "panel_words.ts differs from the words of v0.4.0" in said.err
    assert "flasher: its words are those of v0.2.0; v0.4.0 is the" in said.out
    assert gw.main([], tree) == 0
    assert words(tree, "configurator")["BIND"] == ("BIND", "KOPPELN")
    assert words(tree, "flasher")["BIND"] == ("BIND", "KOPPELN")


def test_before_the_tag_the_release_commit_is_read(tree, monkeypatch, capsys):
    """With the header at HEAD naming the release, and the variable set."""
    put(tree, "configurator/package.json",
        json.dumps({"version": "0.3.0-rc2"}))
    put(tree, gw.HEADER, "#define RCBENCH_VERSION_MAJOR 0\n"
        "#define RCBENCH_VERSION_MINOR 3\n#define RCBENCH_VERSION_PATCH 0\n"
        "#define RCBENCH_VERSION_RC 2\n")
    git(tree, "add", ".")
    git(tree, "commit", "-qm", "d")
    assert gw.main([], tree) == 1
    assert "no tag v0.3.0-rc2" in capsys.readouterr().err
    monkeypatch.setenv(gw.BEFORE_TAG_ENV, "1")
    assert gw.main([], tree) == 0
    assert gw.main(["--strict"], tree) == 0
    put(tree, "configurator/package.json",
        json.dumps({"version": "0.3.0-rc3"}))
    capsys.readouterr()
    assert gw.main(["--strict"], tree) == 1
    assert "no tag v0.3.0-rc3" in capsys.readouterr().err


def test_a_clone_without_the_tags(tree, capsys):
    """--check compares the sources with the file, --strict fails."""
    git(tree, "tag", "-d", "v0.2.0", "v0.3.0-rc1")
    assert gw.main(["--check"], tree) == 0
    assert "note: configurator: no tag v0.3.0-rc1" in capsys.readouterr().out
    assert gw.main(["--strict"], tree) == 1
    change(tree, "flasher/src/i18n.ts", ".BIND", ".TAB")
    capsys.readouterr()
    assert gw.main(["--check"], tree) == 1
    assert "does not match the page's sources" in capsys.readouterr().err


@pytest.mark.parametrize("old, new, said", [
    ("EN.BIND", "EN.GONE", "a.ts:2: v0.3.0-rc1 has no text GONE"),
    ("EN.BIND", "EN.FMT", "FMT is a format"),
    ("EN.BIND", "DE.BIND", "a.ts:2: DE.BIND in the EN text"),
    ("DE.BIND", "EN.BIND", "a.ts:2: EN.BIND in the DE text"),
    ("${DE.BIND}", "BINDEN", "a.ts:2: DE 'BINDEN' is a word of the panel's"),
    ("Tap", "Tap TRAVEL,", "a.ts:2: EN 'TRAVEL' is a word of the panel's"),
    ("EN.BIND", "EN.TAB", "panel_words.ts differs"),
])
def test_a_wrong_quote_fails(tree, capsys, old, new, said):
    """A missing ID, a format, the other language, and a literal."""
    src = (tree / "configurator/core/a.ts").read_text(encoding="utf-8")
    put(tree, "configurator/core/a.ts", src.replace(old, new, 1))
    assert gw.main(["--check"], tree) == 1
    assert said in capsys.readouterr().err


def test_a_page_quotes_its_own_buttons(tree):
    """TRAVEL as a label of the page itself is the page's word."""
    change(tree, "flasher/src/i18n.ts", "const S = {",
           "const S = { b: ['TRAVEL', 'WEG'], c: ['Tap TRAVEL', 'Tippe WEG'],")
    assert gw.main(["--check"], tree) == 0


@pytest.mark.parametrize("row, said", [
    ("*\tBIND\tBIND\tx", "'BIND': v0.3.0-rc1 shows ('BIND', 'BINDEN')"),
    ("flasher\tTRAVEL\t-\tx", "'TRAVEL' stands in no text of flasher"),
    ("flasher\tSTOP\t+STOP\tx", "v0.2.0 has STOP: quote it"),
    ("flasher\tSTOP\tx", "not page, word, ID or -, reason"),
])
def test_a_listed_literal_is_held_to_the_release(tree, capsys, row, said):
    """A translated word, an unused row, a word that arrived, a bad row."""
    put(tree, gw.LITERALS, LITERALS + row + "\n")
    assert gw.main(["--check"], tree) == 1
    assert said in capsys.readouterr().err


@pytest.mark.parametrize("row, german, said", [
    ("*\tBIND\tBIND/EN\tx", "Binde es", None),
    ("*\tBIND\t-/EN\tx", "Binde es", None),
    ("*\tBIND\tBIND/EN\tx", "Tippe BIND",
     "DE 'BIND' is a word of the English texts alone"),
    ("*\tBIND\t-/EN\tx", "Tippe BIND",
     "DE 'BIND' is a word of the English texts alone"),
    ("*\tBIND\tTAB/EN\tx", "Binde es",
     "'BIND': v0.3.0-rc1 shows ('TRAVEL', 'WEG') for TAB"),
    ("*\tBIND\tNONE/EN\tx", "Binde es", "shows None for NONE"),
])
def test_a_word_of_the_english_texts_alone(tree, capsys, row, german, said):
    """Held to the release's English, and refused in a German text."""
    change(tree, "flasher/src/i18n.ts", "const S = {",
           f"const S = {{ c: ['Tap BIND now', '{german}'],")
    put(tree, gw.LITERALS, LITERALS + row + "\n")
    assert gw.main(["--check"], tree) == (1 if said else 0)
    err = capsys.readouterr().err
    assert said in err if said else not err


def test_the_repository_quotes_what_its_releases_show():
    """The pages as they are; without the tags what a clone can check."""
    assert gw.main(["--check"]) == 0
