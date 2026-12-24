"""gen_plane_tables.py: what the log viewer knows of a plane.

SPDX-License-Identifier: MIT
"""

import pytest

import gen_plane_tables as g


def test_the_checked_in_files_are_current():
    """--check passes on the tree as it is."""
    assert g.main(["--check"]) == 0


def test_check_fails_on_drift(tmp_path, monkeypatch, capsys):
    """A file that differs from the C sources fails --check."""
    monkeypatch.setattr(g, "GEN", tmp_path)
    assert g.main([]) == 0
    assert g.main(["--check"]) == 0
    words = tmp_path / "plane_words.ts"
    words.write_text(words.read_text(encoding="utf-8").replace(
        "'SUMMARY'", "'TOTAL'"), encoding="utf-8")
    capsys.readouterr()
    assert g.main(["--check"]) == 1
    assert "plane_words.ts is out of date" in capsys.readouterr().err


def test_a_position_has_the_names_of_the_panel():
    """One aileron a wing is LEFT, two are OUTER and INNER; a hinge has a
    group, another servo none."""
    text = g.emit_tables()
    assert ("one: ['AILERON LEFT', 'QUERRUDER LINKS'], "
            "many: ['AILERON LEFT OUTER', 'QUERRUDER LINKS AUSSEN']") in text
    assert "['FLAPS INNER', 'KLAPPEN INNEN']" in text
    assert "key: 'vtail_l', ask: 3, nth: 2, right: false" in text
    assert "group: '',\n    one: ['OTHER SERVO 1', 'EXTRA-SERVO 1']" in text


def test_every_reason_has_its_number():
    """907 is the batch's own, 316 a run's."""
    text = g.emit_tables()
    assert "  316: [['The angle missed at the end'" in text
    assert "  907: [['The surface is too steep'" in text


def test_a_word_that_is_gone_is_an_error(monkeypatch):
    """An id that ui_text.def does not have stops the tool."""
    monkeypatch.setattr(g, "WORDS", (("x", "PS_NO_SUCH_TEXT"),))
    with pytest.raises(g.TableError):
        g.emit_words()
