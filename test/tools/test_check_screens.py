"""The screens keep to their own files (tools/check_screens.py).

SPDX-License-Identifier: MIT
"""

from __future__ import annotations

import check_screens as cs

TABLE = "static const ui_screen_t k = {{ .render = r, {} }};\n"


def tree(tmp_path, files):
    """Writes `files`, a path under shared to its text, and returns it."""
    for name, text in files.items():
        path = tmp_path / name
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_text(text, encoding="utf-8")
    return tmp_path


def two_screens(tmp_path, a_source):
    """A screen A and a screen B of one folder, and `a_source` as A's file."""
    return tree(tmp_path, {
        "ui/include/one/a_screen.h": "const ui_screen_t *a_screen(void);\n",
        "ui/include/one/b_screen.h": "const ui_screen_t *b_screen(void);\n",
        "ui/one/a_screen.c": a_source
        + "const ui_screen_t *a_screen(void) { return &k; }\n",
        "ui/one/a_draw.c": '#include "a_screen.h"\n#include "b_screen.h"\n',
    }) / "ui"


def test_the_tree_holds():
    """The repository's own screens."""
    assert cs.check(cs.REPO / "shared") == []


def test_a_table_without_invalidate_is_named(tmp_path):
    """Left out, or NULL."""
    for field in ("", ".invalidate = NULL,"):
        ui = two_screens(tmp_path, TABLE.format(field))
        assert cs.check_tables(ui) == [
            "one/a_screen.c: k has no .invalidate"]
    ui = two_screens(tmp_path, TABLE.format(".invalidate = forget,"))
    assert cs.check_tables(ui) == []


PRESS = """static void event(void) { (void)ui_press_down(&s.press, e, 1); }
static void letgo(void)
{
    if (s.on) {
        ui_press_lost(&s.press, NULL, 0);
    }
}
"""


def test_a_press_no_leave_drops_is_named(tmp_path):
    """`.leave` left out, NULL, or of a function that drops nothing."""
    leave = "static void leave(void) { s.open = false; }\n"
    for field in ("", ".leave = NULL,", ".leave = leave,"):
        ui = two_screens(tmp_path, PRESS + leave + TABLE.format(field))
        assert cs.check_presses(ui) == [
            "one/a_screen.c: no .leave drops the press s.press "
            "(ui_press_drop() or ui_press_lost())"], field
    leave = "static void leave(void)\n{\n    letgo();\n}\n"
    ui = two_screens(tmp_path,
                     PRESS + leave + TABLE.format(".leave = leave,"))
    assert cs.check_presses(ui) == []


def test_a_press_of_a_part_is_dropped_by_the_screen_that_shows_it(tmp_path):
    """In another file, by a call the table's leave() makes."""
    part = PRESS + "void part_close(void) { letgo(); }\n"
    leave = "static void leave(void) { part_close(); }\n"
    ui = two_screens(tmp_path, leave + TABLE.format(".leave = leave,"))
    tree(ui, {"one/part.c": part})
    assert cs.check_presses(ui) == []
    tree(ui, {"one/a_screen.c": TABLE.format("")})
    assert len(cs.check_presses(ui)) == 1


def test_a_screen_that_includes_another_is_named(tmp_path):
    """Of its own folder; the folder's other files may."""
    ui = two_screens(tmp_path, '#include "a_screen.h"\n'
                               '#include "b_screen.h"\n')
    found = cs.check_includes(ui, {})
    assert len(found) == 1
    assert "one/a_screen.c includes b_screen.h" in found[0]
    entry = {"b_screen.h": cs.Open(("a_screen.c",), "a reason")}
    assert cs.check_includes(ui, entry) == []


def test_another_folder_needs_an_entry_and_the_entry_a_need(tmp_path):
    """A header counts as a source does; the router's tables are free."""
    ui = two_screens(tmp_path, "")
    line = '#include "a_screen.h"\n'
    tree(ui, {"two/x.c": line, "include/two/x.h": line,
              "frame/ui_router_screens.c": line,
              "two/y.c": '/* #include "a_screen.h" */\n'})
    found = cs.check_includes(ui, {})
    assert [f.split()[0] for f in found] == ["include/two/x.h", "two/x.c"]
    entry = {"a_screen.h": cs.Open(("two", "three"), "a reason")}
    assert cs.check_includes(ui, entry) == [
        "OPEN: a_screen.h by three: no include needs it"]


def test_two_headers_of_one_name_are_named(tmp_path):
    """Anywhere under shared."""
    shared = tree(tmp_path, {"ui/one/x_int.h": "", "esc/x_int.h": "",
                             "esc/y_int.h": ""})
    assert cs.check_names(shared) == [
        "2 headers are named x_int.h: esc/x_int.h, ui/one/x_int.h"]
