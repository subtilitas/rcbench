"""check_literals.py: a screen's words come from the text table.

SPDX-License-Identifier: MIT
"""

import subprocess

import pytest

import check_literals as cl

#: A file the rule reads.
SCREEN = "shared/ui/servo_node/srvn_tabs.c"


@pytest.mark.parametrize("code", [
    'cell(c, "VOLT");', 's == 2 ? "OFF" : "--"', 'snprintf(b, n, "CRIT %d");',
    'puts("POWER");', "*q = toupper(*q);", 'x = "PASS ON";',
])
def test_a_word_drawn_without_the_table_fails(code):
    """A capital word in a literal of a SERVO NODE screen is a hit."""
    assert len(cl.find_literals(SCREEN, f"int a;\n{code}\n")) == 1
    assert cl.find_literals(SCREEN, f"int a;\n{code}\n")[0][0] == 2


@pytest.mark.parametrize("code", [
    'cell(c, "PASS-THROUGH");', '"BENCH"', 'snprintf(b, n, "VIN %s", v);',
    '"%sS%u-S%u"', '"%uHz %u-%uus"', '/* "VOLT" */', '// "VOLT"',
    '#include "VOLT"', '_Static_assert(1, "TEST\'s rows end over it");',
    'ESP_LOGI(TAG, "VOLT");', 'TR(SVN_H_VOLT)',
])
def test_a_term_a_unit_a_log_line_and_a_comment_pass(code):
    """The words of ENGLISH and what no screen draws are no hits."""
    assert cl.find_literals(SCREEN, code) == []


@pytest.mark.parametrize("code", [
    'text(c, "ARMED");', 'snprintf(b, n, "ARMED %s", t);', '"ARM + START"',
    'armed ? "DISARM" : x', '"ARMING"', 'return "SAFE";', '"SAFE %u"',
])
def test_a_state_word_in_a_literal_fails(code):
    """The bench's states and its switch words come from the table."""
    assert [row for row, _ in cl.find_states(f"int a;\n{code}\n")] == [2]


@pytest.mark.parametrize("code", [
    '/* "SAFE" */', 'ESP_LOGI(TAG, "SAFE");', '"not SAFE"', '"FAILSAFE"',
    '_Static_assert(1, "the row ends left of DISARM");', "TR(BAND_SAFE)",
])
def test_no_drawn_state_word_passes(code):
    """A comment, a log line, an assertion, and a longer word."""
    assert cl.find_states(code) == []


def test_a_state_word_fails_in_any_screen_of_the_tree(tmp_path, monkeypatch):
    """A screen no pattern of LITERAL_FILES names is read for them too."""
    subprocess.run(["git", "init", "-q"], cwd=tmp_path, check=True)
    path = tmp_path / "shared" / "ui" / "motor" / "a.c"
    path.parent.mkdir(parents=True)
    path.write_text('const char *s = "DISARM";\n', encoding="utf-8")
    subprocess.run(["git", "add", "-A"], cwd=tmp_path, check=True)
    monkeypatch.setattr(cl, "ENGLISH", {})
    monkeypatch.setattr(cl, "LITERAL_FILES", ())
    assert ("shared/ui/motor/a.c:1: 'DISARM' is drawn without the table, its "
            "German is another word") in cl.check(tmp_path)


def test_a_word_of_one_file_fails_in_another():
    """OFF is the rail register's state in srvn_model.c alone."""
    assert cl.find_literals("shared/ui/servo_node/srvn_model.c", '"OFF"') == []
    assert cl.find_literals("shared/ui/servo_node/srvn_draw.c", '"OFF"') != []


def test_a_word_of_the_nodes_fails_on_the_panel():
    """The keyboards' DEL passes in every source of the nodes."""
    assert cl.find_literals("firmware/node/main/screen/node_setup.c",
                            '"DEL"') == []
    assert cl.find_literals(SCREEN, '"DEL"') != []


@pytest.mark.parametrize("code, said", [
    ('static const char *const k[1][2] = { { "On", "Ein" } };',
     "a.c:1: 'On', 'Ein' is a pair outside"),
    ('const char *f(int de) { return de ? "Ein" : "On"; }',
     "a.c:1: 'On', 'Ein' is a pair outside"),
])
def test_a_pair_outside_the_tables_fails(tmp_path, monkeypatch, code, said):
    """A private array and a choice by the language, in any C source."""
    subprocess.run(["git", "init", "-q"], cwd=tmp_path, check=True)
    path = tmp_path / "firmware" / "node" / "main" / "a.c"
    path.parent.mkdir(parents=True)
    path.write_text(code + "\n", encoding="utf-8")
    monkeypatch.setattr(cl, "ENGLISH", {})
    monkeypatch.setattr(cl, "LITERAL_FILES", ())
    assert [p for p in cl.check(tmp_path) if said in p]
    path.write_text("int a;\n", encoding="utf-8")
    assert cl.check(tmp_path) == []


def test_the_tree_draws_every_word_from_the_table():
    """No hit in the tree, and every word of ENGLISH is drawn."""
    assert cl.check() == []


def test_a_pattern_without_a_file_fails(monkeypatch):
    """A file moved away from its pattern is named, not passed over."""
    monkeypatch.setattr(cl, "LITERAL_FILES",
                        (*cl.LITERAL_FILES, "shared/ui/gone_*.c"))
    assert cl.check() == ["tools/check_literals.py: shared/ui/gone_*.c "
                          "matches no file, so its words are not read: "
                          "correct the pattern"]


def test_a_screen_in_a_subfolder_is_read(tmp_path):
    """The patterns of shared/ui match at any depth."""
    subprocess.run(["git", "init", "-q"], cwd=tmp_path, check=True)
    for name in ("srvn_a.c", "srvn/srvn_b.c", "node/srvn/srvn_c.c"):
        path = tmp_path / "shared" / "ui" / name
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_text("", encoding="utf-8")
    subprocess.run(["git", "add", "."], cwd=tmp_path, check=True)
    assert len(cl.drawn_files(cl.LITERAL_FILES, tmp_path)) == 3
