"""check_shapes.py: cards and keys come from the parts, not from a screen.

SPDX-License-Identifier: MIT
"""

import check_shapes as cs

CARD = "void r(void) { gfx_fill_round_rect(c, 0, 0, 9, 9, 5, x); }\n"
CUT = "void r(void) { gfx_draw_chamfer_rect_ex(c, 0, 0, 9, 9, 5, 0, 5, 0); }\n"


def test_the_tree_draws_no_corner_of_its_own():
    """Every file of the tree is a part or an entry with its reason."""
    lines = cs.check()
    assert lines and not [ln for ln in lines if ln.startswith("FAIL")]
    assert all(n > 0 and what for n, what in cs.OWN.values())


def test_a_screens_own_card_fails():
    """A round one, a cut one, and none in a comment or in the parts."""
    files = {"a.c": CARD, "b.c": CUT, "c.c": "/* gfx_fill_round_rect( */\n",
             "controls/ui_shapes.c": CARD + CUT}
    lines = cs.check(files, {}, {})
    assert [ln.split(":")[0] for ln in lines] == ["FAIL shared/ui/a.c",
                                                 "FAIL shared/ui/b.c"]


def test_an_entry_holds_its_number_of_calls():
    """One call more or one less than the entry fails."""
    own = {"icon.c": (1, "an icon")}
    assert cs.check({"icon.c": CARD}, own, {}) == ["ok   shared/ui/icon.c: 1, "
                                               "an icon"]
    for text in (CARD * 2, ""):
        (line,) = cs.check({"icon.c": text}, own, {})
        assert line.startswith("FAIL") and "holds 1" in line


def test_a_key_needs_the_press_it_stands_for():
    """A key's outline without an entry fails, and one more than its entry."""
    key = "void r(void) { ui_key_face(c, r, f, e); }\n"
    (line,) = cs.check({"table.c": key}, {}, {})
    assert line.startswith("FAIL") and "ui_row_flat()" in line
    keys = {"table.c": (1, "a row opens")}
    assert cs.check({"table.c": key}, {}, keys)[0].startswith("ok")
    assert cs.check({"table.c": key * 2}, {}, keys)[0].startswith("FAIL")
    assert all(n > 0 and what for n, what in cs.KEYS.values())
