"""texts.py and text_preview.py: find, show, preview and check.

The commands run on a scratch tree; the preview's way to a view runs on
the repository's servo node, the smallest renderer with texts of its own.

SPDX-License-Identifier: MIT
"""

import shutil
import subprocess
import sys
import types

import pytest

import render_dial
import render_node
import render_rnode
import text_preview as tp
import textdb as db
import texts
from conftest import skip_or_fail
from test_textdb import COLUMNS, HEAD, git_tree

TABLE = HEAD + '''
UI_TEXT(RUN_STOP, 24,
    "STOP LATCHED",
    "STOP GEHALTEN")
UI_TEXT(RUN_LONG, 0,
    "The run ends: STOP LATCHED by the panel.",
    "Der Lauf endet: STOP GESETZT.")
UI_TEXT(ON, 0, "ON", "EIN")
UI_SETTING_LABEL(SET_BEEP, "Beep", "Piepton")
UI_SETTING_HELP(SET_BEEP, "", NULL)
UI_OPTIONS(theme)
UI_OPTION("DARK", "DUNKEL")
UI_OPTIONS_END(theme)
UI_SERVO_TEXT(SERVO_STR_STEP, "Step", "Schritt")
UI_WEB_TEXT(P_TITLE, "Files", "Dateien")
'''
FILES = {
    db.TABLE_PATH: TABLE,
    db.GLOSSARY_PATH: COLUMNS
    + "stop-latched\tSTOP latched\tSTOP GESETZT\tuntil it is reset\t\t\t"
      "STOP gehalten\n"
    + "beep\tbeep\tPiepton\n",
    db.NODE_TABLE_PATH: 'UI_NODE_SRV_TEXT(NSS_T_PK, "PK %s", NULL)\n'
                        'UI_NODE_TEXT(NS_TX_OFF, "OFF", "AUS")\n',
    "firmware/node/main/b.c": "draw(NS_TX_OFF);\n",
    "firmware/node/main/a.c":
        'static const char *const k[N][2] = {\n'
        '    [N_STOP] = { "STOP LATCHED", "STOP AKTIV" } };\n',
    "viewer/src/a.ts": "const S = { ttl: ['Title', 'Titel'] };\n"
                       "document.title = tr('ttl');\n",
    "viewer/e2e/a.ts": "expect(S.ttl);\n",
    "shared/ui/a.c": "a = TX_RUN_STOP;\nb = TR(ON);\n/* ON the way */\n"
                     "c = S(STEP);\nd = ENUM_OPTS(theme);\n"
                     "e = SET_BEEP;\nf = BEEP(RUN_LONG);\n",
    "test/host/test_a.c": "CHECK(TX_RUN_STOP);\n",
    "docs/A.md": "# A\n\nSee `STOP  LATCHED`.\n",
}


@pytest.fixture
def tree(tmp_path):
    """The scratch tree."""
    return git_tree(tmp_path, FILES)


def run(tree, capsys, *args):
    """Runs a command and gives its status and its output."""
    status = texts.main(list(args), tree)
    return status, capsys.readouterr().out


# -------------------------------------------------------------------- find

def test_find_gives_the_nearest_first_in_every_place(tree, capsys):
    """The same text, one that holds it, then the pages' lines."""
    status, out = run(tree, capsys, "find", "stop", "latched")
    order = [out.index(x) for x in (
        "RUN_STOP ", "firmware/node/main/a.c:N_STOP", "RUN_LONG",
        "docs/A.md:3:")]
    assert status == 0 and order == sorted(order)
    assert "ON  shared" not in out


def test_find_looks_in_the_german_and_takes_a_near_word(tree, capsys):
    """A German phrase and a misspelt word find their text."""
    assert "SET_BEEP" in run(tree, capsys, "find", "Pieptöne")[1]
    assert "P_TITLE" in run(tree, capsys, "find", "Dateien")[1]
    assert "RUN_LONG" in run(tree, capsys, "find", "run long")[1]


def test_find_says_when_it_found_nothing(tree, capsys):
    """Status 1, and --limit cuts the list."""
    assert run(tree, capsys, "find", "zzzzzz")[0] == 1
    out = run(tree, capsys, "find", "stop", "latched", "--limit", "1")[1]
    assert "2 more texts" in out and "RUN_LONG" not in out


# -------------------------------------------------------------------- show

def test_show_names_all_there_is(tree, capsys):
    """Both languages, cells, the glossary, another German, the users."""
    out = run(tree, capsys, "show", "TX_RUN_STOP")[1]
    for line in ("RUN_STOP  UI_TEXT  " + db.TABLE_PATH + ":5",
                 "EN  12 cells  STOP LATCHED", "DE  13 cells  STOP GEHALTEN",
                 "field: 24 cells",
                 "other German: firmware/node/main/a.c:N_STOP: STOP AKTIV",
                 "glossary: STOP latched: STOP GESETZT (until it is reset)",
                 'glossary: NOT STOP GEHALTEN: the word is "STOP GESETZT"',
                 "2 use(s)", "shared/ui/a.c:1: a = TX_RUN_STOP;"):
        assert line in out, line
    assert out.index("shared/ui/a.c") < out.index("test/host/test_a.c")


@pytest.mark.parametrize("ident, uses", [
    ("ON", ["shared/ui/a.c:2"]), ("run_long", ["shared/ui/a.c:7"]),
    ("SERVO_STR_STEP", ["shared/ui/a.c:4"]),
    ("theme[0]", ["shared/ui/a.c:5"]), ("SET_BEEP", ["shared/ui/a.c:6"]),
    ("NS_TX_OFF", ["firmware/node/main/b.c:1"]),
    ("a.ts:ttl", ["viewer/src/a.ts:2", "viewer/e2e/a.ts:1"]), ("P_TITLE", []),
])
def test_show_finds_the_users_of_each_kind(tree, ident, uses):
    """Each kind of text has its own form of a use."""
    text = texts.resolve(ident, db.read_all(tree))[0]
    got = [u.split(": ")[0] for u in texts.users(text, tree)]
    assert got == uses


def test_a_text_without_german_is_en_only_and_no_error(tree, capsys):
    """Commands show and find say it, both with status 0."""
    status, out = run(tree, capsys, "show", "NSS_T_PK")
    assert status == 0
    assert "NSS_T_PK  UI_NODE_SRV_TEXT  " + db.NODE_TABLE_PATH in out
    assert "DE   5 cells  PK %s  (EN only)" in out
    assert "EN only: NULL in the German column" in out
    status, out = run(tree, capsys, "find", "PK", "%s")
    assert status == 0 and "NSS_T_PK  " + db.NODE_TABLE_PATH + ":1" in out
    assert "DE PK %s  (EN only)" in out
    assert "EN only" not in run(tree, capsys, "show", "ON")[1]


def test_an_unknown_id_names_near_ones(tree):
    """A typing error stops with the IDs that are like it."""
    with pytest.raises(SystemExit, match="no text RUN_STOPP; near: RUN_STOP"):
        texts.main(["show", "RUN_STOPP"], tree)


def test_an_id_in_two_places_is_no_answer(tree):
    """A bare web key that two pages have is named with both paths."""
    path = tree / "inlay" / "src" / "a.ts"
    path.parent.mkdir(parents=True)
    path.write_text("const S = { ttl: ['x', 'y'] };\n", encoding="utf-8")
    with pytest.raises(SystemExit, match="inlay/src/a.ts:ttl, viewer"):
        texts.main(["show", "ttl"], tree)


# ----------------------------------------------------------------- preview

@pytest.mark.parametrize("ident, said", [
    ("P_TITLE", "wa_mock_server.py"), ("a.ts:ttl", "npm run dev")])
def test_preview_says_how_to_see_a_text_without_a_renderer(
        tree, capsys, ident, said):
    """Status 2: nothing is rendered."""
    status, out = run(tree, capsys, "preview", ident)
    assert status == 2 and said in out


def test_preview_without_a_compiler_is_not_run(tree, capsys, monkeypatch):
    """Status 2 on a machine without cc."""
    monkeypatch.setattr(texts.shutil, "which", lambda _: None)
    assert run(tree, capsys, "preview", "ON")[0] == 2


def entry(macro, key, en, de="x"):
    """A text of the table."""
    return db.Text("table", db.TABLE_PATH, 1, key, en, de, macro, 0,
                   en_src=(f'"{en}"',))


@pytest.mark.parametrize("text, used, drawn, want", [
    (entry("UI_TEXT", "A", "RUN %u OF %u"), {"A"}, "x RUN 1 OF 2", True),
    (entry("UI_TEXT", "A", "RUN %u OF %u"), {"B"}, "x RUN 1 OF 2", False),
    (entry("UI_TEXT", "A", "RUN"), {"A"}, "GO", False),
    (entry("UI_TEXT", "A", "%umAh"), {"A"}, "5mAh", True),
    (entry("UI_SETTING_LABEL", "S", "Beep"), set(), "Beep ON", True),
    (entry("UI_OPTION", "o[0]", "ON"), set(), "MONTH", False),
    (entry("UI_OPTION", "o[0]", ""), set(), "MONTH", False),
])
def test_a_view_draws_a_text_by_its_lookup_and_its_words(text, used, drawn,
                                                         want):
    """A lookup alone and a part of a longer word are no picture."""
    assert tp.draws(text, "en", used, drawn) is want


def test_the_altered_text_keeps_its_width_and_conversions():
    """Letters become X, an X an O, over all literals of the entry."""
    src = 'T(A, "RUN %u")\nT(B, "RUN %u\\n" "X-ON", "RUN %u")\n'
    text = db.Text("table", "t", 2, "B", "", "",
                   en_src=('"RUN %u\\n"', '"X-ON"'))
    assert tp.altered(src, text) == (
        'T(A, "RUN %u")\nT(B, "XXX %u\\n" "O-XX", "RUN %u")\n')
    with pytest.raises(db.TextError, match="is not there"):
        tp.altered(src.replace("X-ON", "OFF"), text)


def test_a_text_leads_to_the_tools_that_build_it_in():
    """The Dial's faces are drawn by two tools, a node's source by one."""
    assert tp.tools_of(entry("UI_DIAL_TEXT", "D", "x")) == [
        render_dial, render_rnode]
    assert tp.tools_of(entry("UI_NODE_TEXT", "N", "x")) == [
        render_node, render_rnode]
    for macro in ("UI_NODE_SRV_TEXT", "UI_NODE_NOTE"):
        assert tp.tools_of(entry(macro, "N", "x")) == [render_node]
    assert len(tp.views_of(render_rnode)) == sum(
        len(b[2]) for b in render_rnode.BOARDS.values())


TOY_C = """\
#include <stdio.h>
#include <string.h>
#define UI_DIAL_TEXT(id, en, de) static const char *const id[2] = { en, de };
#include "toy.def"
static const char *const k[1][2] = {
    { "LINK", "VERBINDUNG" } };
int main(int argc, char **argv)
{
    const int de = argc > 2 && strcmp(argv[2], "de") == 0;
    puts(strcmp(argv[1], "one") == 0 ? DIAL_A[de]
         : strcmp(argv[1], "two") == 0 ? k[0][de] : "none");
    return 0;
}
"""


class Drawn:
    """What the toy renderer writes, in place of a picture."""

    def __init__(self, data):
        """Keeps the bytes."""
        self.data = data

    def tobytes(self):
        """The bytes."""
        return self.data

    def save(self, path):
        """Writes them."""
        path.write_bytes(self.data)


@pytest.fixture
def toy(tmp_path, monkeypatch):
    """A render tool of 3 views whose texts are a table and an array."""
    if shutil.which("cc") is None:
        skip_or_fail("no C compiler on PATH")
    files = {"toy.c": TOY_C, "inc/toy.def":
             'UI_DIAL_TEXT(DIAL_A,\n    "OPEN",\n    "AUF")\n'}
    git_tree(tmp_path, files)
    tool = types.ModuleType("toy")
    tool.SOURCES, tool.INCLUDES = ["toy.c"], ["inc"]
    tool.SCENES = {"one": "", "two": "", "three": ""}

    def build(tmp):
        exe = tmp / "toy"
        subprocess.run(
            ["cc", "-o", str(exe), *(str(tmp_path / s) for s in tool.SOURCES),
             *(f"-I{tmp_path / i}" for i in tool.INCLUDES)], check=True)
        return exe
    tool.build = build
    tool.render = lambda exe, tmp, name, lang: Drawn(subprocess.run(
        [str(exe), name, lang], check=True, capture_output=True).stdout)
    monkeypatch.setattr(tp, "ROOT", tmp_path)
    monkeypatch.setattr(tp, "TOOLS", (tool,))
    monkeypatch.setattr(tp, "READERS", {"UI_DIAL_TEXT": "toy.c"})
    return tool


@pytest.mark.parametrize("text, view, want", [
    (db.Text("table", "inc/toy.def", 1, "DIAL_A", "OPEN", "AUF",
             "UI_DIAL_TEXT", en_src=('"OPEN"',)), "one", ["OPEN", "AUF"]),
    (db.Text("code", "toy.c", 6, "k[0]", "LINK", "VERBINDUNG",
             en_src=('"LINK"',)), "two", ["LINK", "VERBINDUNG"]),
])
def test_preview_finds_the_view_that_changes_with_the_text(
        toy, tmp_path, text, view, want):
    """A text of the table and one of a source, written in 2 languages."""
    views = tp.find_views([text])
    assert [v.name for v in views] == [view]
    assert (toy.SOURCES, toy.INCLUDES) == (["toy.c"], ["inc"])
    files = tp.write(views, tmp_path / "out")
    assert [f.name for f in files] == [f"{view}-en.png", f"{view}-de.png"]
    assert [f.read_text().strip() for f in files] == want


# ------------------------------------------------------------------- check

def commit(tree):
    """Commits the tree as the base of a comparison."""
    for args in (["add", "-A"], ["-c", "user.name=t", "-c", "user.email=t",
                                 "commit", "-qm", "base"],
                 ["branch", "base"]):
        subprocess.run(["git", *args], cwd=tree, check=True)


def listed(tree, capsys):
    """The commands `check --list` names."""
    assert texts.main(["check", "--base", "base", "--list"], tree) == 0
    return capsys.readouterr().out.splitlines()


def test_check_runs_what_a_changed_file_calls_for(tree, capsys):
    """Nothing, a page, a node source, the table and a web page."""
    commit(tree)
    assert listed(tree, capsys) == ["no text differs from base"]
    (tree / "docs/A.md").write_text("# B\n", encoding="utf-8")
    assert listed(tree, capsys) == [
        "tools/check_texts.py --check", "tools/check_units.py --check",
        "tools/check_docs.py"]
    (tree / "firmware/node/main/a.c").write_text("\n", encoding="utf-8")
    got = listed(tree, capsys)
    assert "tools/render_node.py --check" in got
    assert "tools/render_ui.py --fit" not in got
    (tree / db.TABLE_PATH).write_text(HEAD, encoding="utf-8")
    assert "tools/render_ui.py --fit" in listed(tree, capsys)
    (tree / "viewer/src/new.ts").write_text("\n", encoding="utf-8")
    assert listed(tree, capsys)[-1] == "npm test in viewer/"


def test_check_reports_a_failure_and_what_did_not_run(tree, capsys,
                                                      monkeypatch):
    """1 for a failed step, 2 for one this machine cannot run, else 0."""
    commit(tree)
    (tree / "docs/A.md").write_text("# B\n", encoding="utf-8")

    def steps(*all_steps):
        monkeypatch.setattr(texts, "STEPS", all_steps)
        return texts.main(["check", "--base", "base"], tree)
    good = texts.Step(("-c", "pass"), r"docs/.*")
    bad = texts.Step(("-c", "raise SystemExit(3)"), r"docs/.*")
    gone = texts.Step(("-c", "pass"), r"docs/.*", "no-such-program")
    web = texts.Step(("python", "-c", "pass"), r"docs/.*", sys.executable,
                     "viewer")
    assert steps(good) == 0
    assert steps(good, gone) == 2
    assert "NOT RUN -c pass: no-such-program" in capsys.readouterr().err
    assert steps(web) == 2
    assert "run npm ci there first" in capsys.readouterr().err
    assert steps(gone, bad, good) == 1
    assert "FAILED -c raise" in capsys.readouterr().err


def test_every_step_names_a_tool_and_files_of_the_tree():
    """A renamed tool or folder leaves no step that never runs."""
    files = db.tree_files()
    for step in texts.STEPS:
        assert texts.steps_for(files).count(step) == 1
        if not step.cwd:
            assert (db.ROOT / step.command[0]).is_file()
