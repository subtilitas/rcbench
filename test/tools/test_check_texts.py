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


def test_the_owners_manifest_is_not_read():
    """The Manifest is the owner's own text, word for word."""
    assert rules("mit allem und scharf", "docs/Manifest-de.md") == []


def test_the_line_of_a_hit_is_the_line_it_begins_on():
    """A phrase over two lines counts for its first line."""
    assert ct.find_words("a", "x\nModul\nsicher\n")[0][0] == 2
