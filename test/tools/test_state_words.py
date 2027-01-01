"""state_words.py: the German state words keep what they promise.

SPDX-License-Identifier: MIT
"""

import pytest

import state_words as sw
import textdb


def entry(name: str, german: str) -> textdb.Text:
    """One entry of the panel's table."""
    return textdb.Text("table", textdb.TABLE_PATH, 7, name, "x", german,
                       "UI_TEXT")


@pytest.mark.parametrize("german", [
    "Der Prüfstand ist SICHER.", "SICHER", "Halte EIN noch einmal.",
    "HALTE EIN", "EIN SERVO", "EIN MOTOR",
])
def test_a_wrong_state_word_fails(german, tmp_path, capsys):
    """SICHER in an entry of no name, a hold of EIN, an article."""
    assert sw.check([entry("HG_X", german)], tmp_path) == 1
    assert "HG_X" in capsys.readouterr().err


@pytest.mark.parametrize("german", [
    "SIGNAL AUS", "SERVO EIN", "Halte SERVO EIN 2s.", "Es ist sicher.",
    "EIN SERVO AM PROG-PORT", "UNSICHER", "2s HALTEN: MOTOR EIN",
])
def test_the_right_words_pass(german, tmp_path):
    """The states, the named hold, and the article of a sentence."""
    assert sw.check([entry("HG_X", german)], tmp_path) == 0


def test_a_named_entry_may_say_sicher_and_has_to(tmp_path, capsys):
    """An exception does not outlive its text."""
    assert sw.check([entry("BAND_SAFE", "SICHER")], tmp_path) == 0
    assert sw.check([entry("BAND_SAFE", "SIGNAL AUS")], tmp_path) == 1
    assert "BAND_SAFE" in capsys.readouterr().err


def test_an_entry_without_german_passes(tmp_path):
    """A text that shows its English has no German to read."""
    text = textdb.Text("table", textdb.TABLE_PATH, 7, "A", "SAFE", None,
                       "UI_TEXT")
    assert sw.check([text], tmp_path) == 0


def test_the_tree_keeps_them():
    """No fault in the two tables."""
    assert sw.check(textdb.read_all(sw.ROOT), sw.ROOT) == 0
