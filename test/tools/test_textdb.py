"""textdb.py: the reader of the texts in English and German.

The table's forms and what it refuses, each form of a pair outside the
table, and the glossary's file.  The last cases read the repository.

SPDX-License-Identifier: MIT
"""

import subprocess

import pytest

import textdb as db

HEAD = '#ifndef UI_TEXT\n#define UI_TEXT(id, cells, en, de)\n#endif\n'
TABLE = HEAD + r'''
/* UI_TEXT(IN_A_COMMENT, 0, "x", "y") */
UI_TEXT(PLAIN, 12,
    "PORT %u",
    "PORT %u")
#ifdef RCBENCH_TOUCH_INJECTOR
UI_TEXT(TWO, 0,
    "a \"b\" "  /* the first half */
    "c\\d", "eins "
    "zwei")
#endif
UI_SETTING_LABEL(SET_THEME, "Theme", "Farben")
UI_SETTING_HELP(SET_THEME, "", NULL)
UI_OPTIONS(theme)
UI_OPTION("DARK", "DUNKEL")
UI_OPTION("LIGHT", NULL)
UI_OPTIONS_END(theme)
UI_DIAL_TEXT(DIAL_DEG, "10\302\260", "10\xC2\xB0")
#undef UI_TEXT
'''


def test_every_form_of_an_entry_is_read():
    """Cells, literals in a row, NULL, options and escapes."""
    got = db.parse_table(TABLE)
    assert [(t.macro, t.key, t.cells, t.en, t.de) for t in got] == [
        ("UI_TEXT", "PLAIN", 12, "PORT %u", "PORT %u"),
        ("UI_TEXT", "TWO", 0, 'a "b" c\\d', "eins zwei"),
        ("UI_SETTING_LABEL", "SET_THEME", None, "Theme", "Farben"),
        ("UI_SETTING_HELP", "SET_THEME", None, "", None),
        ("UI_OPTION", "theme[0]", None, "DARK", "DUNKEL"),
        ("UI_OPTION", "theme[1]", None, "LIGHT", None),
        ("UI_DIAL_TEXT", "DIAL_DEG", None, "10°", "10°")]
    assert got[1].en_src == (r'"a \"b\" "', r'"c\\d"')
    assert (got[0].line, got[1].line, got[4].group) == (6, 10, "theme")
    assert got[5].german == "LIGHT" and got[4].name == "theme[0]"


@pytest.mark.parametrize("entry, said", [
    ('UI_TEXT(A, "x", "y")', "A: the cells expected"),
    ('UI_TEXT(A, 0, , "y")', "A: the English expected"),
    ('UI_TEXT(A, 0, "x")', "A: the English expected"),
    ('UI_TEXT(A, 0, "x", y)', "A: the German or NULL expected"),
    ('UI_TEXT(A, 0, "x", "y", "z")', "A: a closing bracket expected"),
    ('UI_TEXT(A, 0, "x", "y")\nUI_TEXT(A, 0, "x", "y")',
     "2: UI_TEXT: A stands on line 1 already"),
    ('UI_TEXTS(A, 0, "x", "y")', "no macro of the table"),
    ('UI_OPTION("x", "y")', "outside a UI_OPTIONS list"),
    ('UI_OPTIONS(a)\nUI_OPTIONS_END(b)', "open or closed already"),
    ('UI_OPTIONS(a)\nUI_OPTION("x", "y")', "has no UI_OPTIONS_END"),
    ('int x;', "not an entry"),
])
def test_an_entry_of_no_known_form_is_an_error(entry, said):
    """Nothing is skipped in silence: the line and the reason are named."""
    with pytest.raises(db.TextError) as err:
        db.parse_table(entry)
    assert said in str(err.value) and db.TABLE_PATH in str(err.value)


C_SOURCE = r'''
/* static const char *const k_no[1][2] = { { "x", "y" } }; */
static const char *const k_text[T_COUNT][2] = {
    [T_A] = { "RAIL", "SCHIENE" },
    [T_NONE] = { "", "" },
    [T_B] = { "OFF " "NOW", "JETZT AUS", },
};
static const char *const k_list[2][2] = {
    { "ONE", "EINS" }, { "TWO", "ZWEI" } };
static const int k_num[2] = { 1, 2 };
const char *f(int de, int on)
{
    const char *u = on ? "ON" : "OFF";
    out(de ? "de" : "en");
    return de ? "LEER" : "SPACE";
}
'''


def test_the_pairs_of_a_c_source():
    """Arrays with and without designators, and `de ? :`."""
    got = db.c_pairs("firmware/node/main/a.c", C_SOURCE)
    assert [(t.key, t.en, t.de) for t in got] == [
        ("T_A", "RAIL", "SCHIENE"), ("T_B", "OFF NOW", "JETZT AUS"),
        ("k_list[0]", "ONE", "EINS"), ("k_list[1]", "TWO", "ZWEI"),
        ("line-15", "SPACE", "LEER")]
    assert got[0].name == "firmware/node/main/a.c:T_A"


TS_SOURCE = r'''
// no: ['x', 'y']
const quote = /["']/;
export const S = {
  title: ['It\'s "it"', "Es ist's"],
  'b_a-b': ['one ' + 'two', 'eins ' +
    'zwei'],
  three: ['a', 'b', 'c'],
  path: ['help/index.html', 'help/de/index.html'],
};
const parts = [{ en: 'Board', de: 'Platine' }];
function t(en: string, de: string): Text { return { en, de }; }
const help = t('Help', 'Hilfe');
const x = lang === 'de' ? 'Ja' : 'Yes';
const y = lang === 'de' ? 'de-DE' : 'en-GB';
'''


def test_the_pairs_of_a_web_source():
    """Each form of a pair, and what only looks like one."""
    got = db.ts_pairs("viewer/src/a.ts", TS_SOURCE)
    assert [(t.key, t.en, t.de) for t in got] == [
        ("title", 'It\'s "it"', "Es ist's"),
        ("b_a-b", "one two", "eins zwei"),
        ("line-11", "Board", "Platine"), ("line-13", "Help", "Hilfe"),
        ("line-14", "Yes", "Ja")]
    assert {t.kind for t in got} == {"viewer"}


def test_the_pairs_of_a_json_file():
    """`x` beside `x_de`, and an object of en and de, with their lines."""
    src = ('{"family": "One",\n "family_de": "Eins",\n "manual": [\n'
           '  {"action": "Go", "action_de": "Geh"}],\n'
           ' "name": {"en": "A", "de": "Ä"}}\n')
    got = db.json_pairs("shared/esc/profiles/a.json", src)
    assert [(t.kind, t.key, t.line, t.en, t.de) for t in got] == [
        ("profile", "family", 2, "One", "Eins"),
        ("profile", "manual[0].action", 4, "Go", "Geh"),
        ("profile", "name", 5, "A", "Ä")]


def test_a_byte_that_is_no_utf8_is_a_code_point():
    """TypeScript's xB0 escape is the degree sign."""
    assert db.unquote(r'"5\xB0 \u00b0 \u{b0} \101\t"') == "5° ° ° A\t"


def git_tree(root, files):
    """Writes files into a new git repository."""
    for name, text in files.items():
        path = root / name
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_text(text, encoding="utf-8", newline="\n")
    subprocess.run(["git", "init", "-q"], cwd=root, check=True)
    return root


def test_the_places_are_found_by_folder_and_form(tmp_path):
    """A new file is read; tests, tools and generated files are not."""
    pair = "export const S = { a: ['A', 'B'] };\n"
    root = git_tree(tmp_path, {
        db.TABLE_PATH: HEAD + 'UI_TEXT(A, 0, "a", "b")\n',
        "firmware/node/main/new.c":
            'static const char *const k[1][2] = { { "x", "y" } };\n',
        "viewer/src/new.ts": pair, "viewer/test/a.test.ts": pair,
        "viewer/tools/a.ts": pair,
        "viewer/src/gen/t.ts": "// Generated by tools/gen_x.py.\n" + pair})
    assert [t.name for t in db.read_all(root)] == [
        "A", "firmware/node/main/new.c:k[0]", "viewer/src/new.ts:a"]


COLUMNS = "\t".join(db.COLUMNS) + "\n"


def test_the_glossary_is_read():
    """Comments, empty fields at the end and lists of forbidden words."""
    got = db.parse_glossary("# c\n" + COLUMNS + "node\tnode\tModul\tn\tm\t\t"
                            "Node; =Link\nrun\trun\tLauf\n")
    assert [(t.line, t.key, t.de, t.not_en, t.not_de) for t in got] == [
        (3, "node", "Modul", (), ("Node", "=Link")),
        (4, "run", "Lauf", (), ())]


@pytest.mark.parametrize("src, said", [
    ("key\ten\n", "the columns are not"),
    (COLUMNS + "a\tb\n", "a key, an English and a German"),
    (COLUMNS + "a\tb\tc\na\tb\tc\n", "a stands twice"),
    (COLUMNS + "a\tb\tc\t\t\t\t\tx\n", "8 fields"),
    (COLUMNS, "no term"),
])
def test_a_glossary_of_another_form_is_an_error(src, said):
    """Each refusal names its line."""
    with pytest.raises(db.TextError, match=said):
        db.parse_glossary(src)


def test_the_repository_is_read_whole():
    """Every place gives texts, and no entry of the table is lost."""
    texts = db.read_all()
    assert {t.kind for t in texts} == set(db.KINDS)
    src = db.TABLE.read_text(encoding="utf-8")
    starts = [ln for ln in src.split("\n") if ln.startswith("UI_")
              and not ln.startswith("UI_OPTIONS")]
    assert len(db.read_table()) == len(starts)
    names = [t.name for t in texts if not t.macro.startswith("UI_SETTING")]
    assert len(names) == len(set(names))


def test_the_node_arrays_are_read_whole():
    """An item of the nodes' arrays that is no pair would end the read."""
    for name, last in (("node_srv_view.c", "NSS_T_ROLE"),
                       ("node_srv_rail.c", "NSR_N_ON_BUSY")):
        path = f"firmware/node/main/{name}"
        got = db.c_pairs(path, (db.ROOT / path).read_text(encoding="utf-8"))
        assert last in {t.key for t in got}
