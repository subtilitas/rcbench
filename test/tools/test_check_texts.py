"""check_texts.py: one German word for each thing of safety.

SPDX-License-Identifier: MIT
"""

import pytest

import check_texts as ct


def rules(text, path="docs/A-de.md"):
    """Lists the word rules that fire on a text, one name per hit.

    Args:
        text: The file's text.
        path: Its path in the tree.

    Returns:
        The rule names in line order.
    """
    return [h[1] for h in ct.find_words(path, text)]


def test_the_tree_holds_every_rule():
    """No hit in the tree, and every exception matches its text."""
    assert ct.check() == []


@pytest.mark.parametrize("text", [
    "ALLE AUSGÄNGE SCHARF", "das Modul ist scharf", "beim Schärfen",
    "der Prüfstand ist entschärft", "die Bank armt nicht",
    "ERST DAS MODUL ARMEN", '"Modul sicher"', "Modul\nsicher",
])
def test_another_word_for_safe_or_armed_fails(text):
    """The states are SAFE and ARMED, in any case and over a line's end."""
    assert rules(text) == ["state-word"]


@pytest.mark.parametrize("text", [
    "ALLE AUSGÄNGE ARMED", "schaltet auf ARMED", "ARM Modul", "SAFE Modul",
    "halte ARM", "sicher befestigt", "MOTOR GESICHERT?",
])
def test_the_words_of_the_glossary_pass(text):
    """SAFE, ARMED and ARM pass, and a motor that is tied down."""
    assert rules(text) == []


@pytest.mark.parametrize("text", [
    "STOPP AM PANEL GEHALTEN", "STOP AM PANEL GESPERRT", "STOP GEHALTEN",
    "STOP ist eingerastet: Halte STOP 2s", "ABGELEHNT: STOP AKTIV",
    "STOP LÖSCHEN", "der STOP des Panels rastet ein",
    "BEI GEHALTENEM STOPP", "bei eingerastetem\nStopp",
    "es kann den Stopp nicht aufheben", "das Zurücksetzen von STOP",
    "die STOP-Sperre",
])
def test_another_word_for_a_latched_stop_fails(text):
    """A STOP is gesetzt and is reset with lösen."""
    assert rules(text) == ["stop-word"]


@pytest.mark.parametrize("text", [
    "STOP GESETZT", "STOP AM PANEL GESETZT", "STOP LÖSEN",
    "bis STOP 2s gehalten ist", "während STOP gehalten wird",
    "STOP und die Chips bleiben aktiv", "Durch einen Stopp beendet",
])
def test_the_words_of_a_stop_pass(text):
    """The state, the reset, the press and the event pass."""
    assert rules(text) == []


def test_the_owners_manifest_is_not_read():
    """The Manifest is the owner's own text, word for word."""
    assert rules("mit allem und scharf", "docs/Manifest-de.md") == []


def test_the_line_of_a_hit_is_the_line_it_begins_on():
    """A phrase over two lines counts for its first line."""
    assert ct.find_words("a", "x\nModul\nsicher\n")[0][0] == 2
