"""check_literals.py: a screen's words come from the text table.

SPDX-License-Identifier: MIT
"""

import pytest

import check_literals as cl

#: A file the rule reads.
SCREEN = "shared/ui/srvn_tabs.c"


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


def test_a_word_of_one_file_fails_in_another():
    """OFF is the rail register's state in srvn_model.c alone."""
    assert cl.find_literals("shared/ui/srvn_model.c", '"OFF"') == []
    assert cl.find_literals("shared/ui/srvn_draw.c", '"OFF"') != []


def test_the_tree_draws_every_word_from_the_table():
    """No hit in the tree, and every word of ENGLISH is drawn."""
    assert cl.check() == []
