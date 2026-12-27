"""lib/tsdoc.py: the description above each generated export.

SPDX-License-Identifier: MIT
"""

import pytest

from lib import tsdoc


def test_an_export_gets_its_description():
    """The block goes directly above the export line."""
    text = "// head\nexport const A = 1;\nexport type B = 'x';\n"
    assert tsdoc.annotate(text, {"A": "The a.", "B": "The b."}) == (
        "// head\n/** The a. */\nexport const A = 1;\n"
        "/** The b. */\nexport type B = 'x';\n")


def test_a_group_comment_gives_way_to_one_for_each():
    """A one-line block above an export is replaced, a longer one kept."""
    text = "/** The group. */\nexport const A = 1;\nexport const B = 2;\n"
    assert tsdoc.annotate(text, {"A": "The a.", "B": "The b."}) == (
        "/** The a. */\nexport const A = 1;\n"
        "/** The b. */\nexport const B = 2;\n")


def test_an_export_with_a_block_and_no_entry_keeps_its_block():
    """The generator's own comment stands when the table has no name."""
    text = "/** The presets. */\nexport const P = [];\n"
    assert tsdoc.annotate(text, {}) == text


def test_a_long_block_and_an_entry_fail():
    """Two descriptions of one export are one too many."""
    text = "/**\n * The long one.\n */\nexport const A = 1;\n"
    with pytest.raises(KeyError, match="has a block and an entry"):
        tsdoc.annotate(text, {"A": "The a."})


def test_an_export_with_neither_fails():
    """A new export has to be described in the generator."""
    with pytest.raises(KeyError, match="export C has no description"):
        tsdoc.annotate("export const C = 1;\n", {"A": "The a."})


def test_other_lines_stay():
    """Non-export lines and indented exports are not touched."""
    text = "const a = 1;\n  export const B = 1;\n"
    assert tsdoc.annotate(text, {}) == text
