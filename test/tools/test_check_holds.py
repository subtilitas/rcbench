"""check_holds.py: every 2s hold is drawn and stepped for its flash.

SPDX-License-Identifier: MIT
"""

import re

import check_holds as ch
import pytest


def tree(tmp_path, files):
    """Writes @p files into a directory of screens' sources.

    Args:
        tmp_path: pytest's directory.
        files: Name to text.

    Returns:
        The directory.
    """
    for name, text in files.items():
        (tmp_path / name).write_text(text, encoding="utf-8")
    return tmp_path


BEGIN = "void d(void) { ui_hold_begin(&s.arm, 1); }\n"
DRAW = ("void r(gfx_canvas_t *c) { ui_hold_button(c, r, \"ARM\", a, b,"
        " &s.arm, false, true, f); }\n")
STEP = "void t(float dt) { ui_hold_flash_step(&s.arm, dt); }\n"


def test_the_tree_holds_every_hold_to_its_flash():
    """Every ui_hold_begin() of shared/ui is drawn and stepped."""
    assert ch.check() == []


def test_a_hold_drawn_and_stepped_in_its_module_passes(tmp_path):
    """The begin, the draw and the step may be in three files of one module."""
    ui = tree(tmp_path, {"servo_a.c": BEGIN, "servo_b.c": DRAW,
                         "servo_c.c": STEP})
    assert ch.check(ui) == []


def test_a_file_named_as_its_module_shares_it(tmp_path):
    """Counts sprog.c, sprog_draw.c and sprog_page.c as one module.

    The servo programmers' frame holds sprog_t.hold and page.hold.
    """
    begin = ("void d(sprog_t *f) { ui_hold_begin(&f->hold, 1);"
             " ui_hold_begin(&f->page.hold, 2); }\n")
    draw = ("void r(sprog_t *f) { ui_hold_button(c, r, l, a, b, &f->hold,"
            " false, true, x); ui_hold_ghost(c, &f->page.hold); }\n")
    step = ("void t(sprog_t *f) { ui_hold_flash_step(&f->hold, 1.0f);"
            " ui_hold_flash_step(&f->page.hold, 1.0f); }\n")
    ui = tree(tmp_path, {"sprog.c": begin, "sprog_draw.c": draw,
                         "sprog_page.c": step})
    assert ch.check(ui) == []
    ui = tree(tmp_path, {"sprog_draw.c": "\n"})
    assert len(ch.check(ui)) == 2


def test_a_hold_in_a_subfolder_is_read(tmp_path, monkeypatch):
    """A hold without its step fails in shared/ui/plane too.

    A reading that leaves the folder out names the file it skipped.
    """
    ui = tmp_path / "shared" / "ui"
    (ui / "plane").mkdir(parents=True)
    tree(ui, {"CMakeLists.txt": "set(SRCS plane/plane_a.c)\n",
              "plane/plane_a.c": BEGIN + DRAW})
    assert ch.check(ui) == ["plane_a.c: &s.arm is not stepped by "
                            "ui_hold_flash_step"]
    monkeypatch.setattr(type(ui), "rglob", type(ui).glob)
    assert ch.check(ui) == ["shared/ui/plane/plane_a.c is built and was not "
                            "read by this check"]


def test_a_hold_never_stepped_fails(tmp_path):
    """A flash nobody steps stays white: named."""
    ui = tree(tmp_path, {"servo_a.c": BEGIN + DRAW})
    assert ch.check(ui) == ["servo_a.c: &s.arm is not stepped by "
                            "ui_hold_flash_step"]


def test_a_hold_begun_through_servo_run_press_is_checked(tmp_path):
    """servo_run_press() begins its caller's hold; its own `h` is none."""
    press = ("void servo_run_press(ui_hold_t *h, int hint, bool hv)"
             " { ui_hold_begin(h, hint); }\n")
    begin = "void d(void) { servo_run_press(&s.arm, 1, false); }\n"
    ui = tree(tmp_path, {"servo_run.c": press, "servo_a.c": begin})
    assert len(ch.check(ui)) == 2
    ui = tree(tmp_path, {"servo_b.c": DRAW, "servo_c.c": STEP})
    assert ch.check(ui) == []


def test_an_element_of_an_array_counts_by_its_array(tmp_path):
    """Holds in an array, each lacking its draw or its step when none is."""
    begin = BEGIN.replace("s.arm", "s.hold[h]")
    draw = DRAW.replace("s.arm", "s.hold[2]")
    step = STEP.replace("s.arm", "s.hold[i]")
    assert ch.check(tree(tmp_path, {"servo_a.c": begin + draw + step})) == []
    for text in (begin + draw, begin + step):
        assert len(ch.check(tree(tmp_path, {"servo_a.c": text}))) == 1
    other = STEP.replace("s.arm", "s.other[i]")
    assert len(ch.check(tree(tmp_path,
                             {"servo_a.c": begin + draw + other}))) == 1


def test_a_hold_drawn_without_the_helpers_fails(tmp_path):
    """A fill of its own shows no flash: named."""
    ui = tree(tmp_path, {"kst_a.c": BEGIN + STEP + (
        "void r(void) { ui_button_font(c, r, l, ui_hold_fill(a, b,"
        " s.arm.held_s), false, true, f); }\n")})
    assert len(ch.check(ui)) == 1
    assert "drawn by none" in ch.check(ui)[0]


def test_another_modules_draw_does_not_count(tmp_path):
    """A draw in a file of another module is not this hold's."""
    ui = tree(tmp_path, {"kst_a.c": BEGIN + STEP, "hitec_b.c": DRAW})
    assert len(ch.check(ui)) == 1


def test_a_wrapper_and_its_wrapper_count(tmp_path):
    """A function that hands the hold on, and one that calls it, count."""
    ui = tree(tmp_path, {"upd_a.c": BEGIN + DRAW + (
        "static void one(ui_hold_t *h, float dt)"
        " { ui_hold_flash_step(h, dt); }\n"
        "static void two(ui_hold_t *g, float dt) { one(g, dt); }\n"
        "void t(float dt) { two(&s.arm, dt); }\n")})
    assert ch.check(ui) == []


def test_a_comment_is_no_call(tmp_path):
    """A call in a comment draws and steps nothing."""
    ui = tree(tmp_path, {"servo_a.c": BEGIN + DRAW
                         + "/* ui_hold_flash_step(&s.arm, dt); */\n"})
    assert len(ch.check(ui)) == 1


def test_main_fails_only_with_check():
    """Without --check it lists; with it, the tree passes."""
    assert ch.main([]) == 0
    assert ch.main(["--check"]) == 0


def test_every_hold_of_the_tree_has_its_fill_or_its_reason():
    """The action holds use ui_action_hold(), the rest is listed."""
    assert ch.check_fills() == []


ACTION = ("void r(gfx_canvas_t *c) { ui_action_hold(c, r, \"ARM\", 0, 1,"
          " &s.arm, false, true, f); }\n")


def test_the_action_hold_counts_as_a_draw_and_passes_the_fill(tmp_path):
    """ui_action_hold() draws the flash and needs no entry."""
    ui = tree(tmp_path, {"servo_a.c": BEGIN + ACTION + STEP})
    assert ch.check(ui) == []
    assert ch.check_fills(ui, {}, {}) == []


ARM = ("servo_a.c", "r", "arm")


def fills(ui, own=None, ghosts=None):
    """check_fills() with no list but the ones given.

    Args:
        ui: The directory of the screens' sources.
        own: The entries of OWN_FILL.
        ghosts: The entries of GHOSTS.

    Returns:
        The problems.
    """
    return ch.check_fills(ui, own or {}, ghosts or {})


def test_a_fill_of_its_own_needs_an_entry(tmp_path):
    """An unlisted ui_hold_button() fails, a listed one passes."""
    ui = tree(tmp_path, {"servo_a.c": DRAW})
    assert "arm is drawn by ui_hold_button()" in fills(ui)[0]
    assert fills(ui, {ARM: ch.Own("why")}) == []


def test_a_fill_computed_for_a_hold_needs_an_entry(tmp_path):
    """ui_hold_button_fill() is held to the list as well."""
    ui = tree(tmp_path, {"upd_a.c": "int f(ui_hold_t *h) { return "
                                    "ui_hold_button_fill(a, b, h); }\n"})
    assert "h is drawn by ui_hold_button_fill()" in fills(ui)[0]


def test_an_action_fill_written_out_fails_even_when_listed(tmp_path):
    """The table's colours come from the one call, not from its parts."""
    by_hand = DRAW.replace(" a,", " ui_action_fill(0),")
    ui = tree(tmp_path, {"servo_a.c": by_hand})
    assert "by hand" in fills(ui, {ARM: ch.Own("why")})[0]


def test_an_entry_without_its_draw_fails(tmp_path):
    """A hold that went takes its entry with it."""
    ui = tree(tmp_path, {"servo_a.c": ACTION})
    assert "draws no arm" in fills(ui, {ARM: ch.Own("why")})[0]
    assert "draws no ghost of arm" in fills(ui, None, {ARM: "why"})[0]


def test_a_second_hold_in_a_listed_file_fails(tmp_path):
    """In another function by its name, in the same one by the count."""
    more = DRAW.replace("void r(", "void q(")
    ui = tree(tmp_path, {"servo_a.c": DRAW + more})
    assert "q(): arm is drawn by" in fills(ui, {ARM: ch.Own("why")})[0]
    twice = DRAW.replace("; }", "; ui_hold_button(c, r, \"ON\", a, b, &s.arm,"
                                " false, true, f); }")
    ui = tree(tmp_path, {"servo_a.c": twice})
    assert "drawn by 2 calls" in fills(ui, {ARM: ch.Own("why")})[0]
    assert fills(ui, {ARM: ch.Own("why", calls=2)}) == []


def test_a_plain_button_under_a_ghost_fails(tmp_path):
    """ui_button_font() with ui_hold_ghost() over it is no hold's draw."""
    text = ("void r(gfx_canvas_t *c) { ui_button_font(c, r, \"ARM\", a, false,"
            " true, f); ui_hold_ghost(c, &s.arm); }\n")
    ui = tree(tmp_path, {"servo_a.c": BEGIN + STEP + text})
    assert ch.check(ui) == []
    assert "needs its entry in GHOSTS" in fills(ui)[0]
    assert fills(ui, None, {ARM: "why"}) == []


def test_a_hold_handed_to_a_listed_draw_fails(tmp_path):
    """A function that draws the label it is handed names its callers."""
    btn = ("static void hold_btn(gfx_canvas_t *c, const char *label)"
           " { ui_hold_button(c, r, label, a, b, &s.arm, false, true, f); }\n"
           "static void draw_page(gfx_canvas_t *c) { hold_btn(c, \"WRITE\"); }"
           "\n")
    con = ("static void draw_connect(gfx_canvas_t *c)"
           " { hold_btn(c, \"GO\"); }\n")
    own = {("esc_a.c", "hold_btn", "arm"): ch.Own("a question",
                                                 callers=("esc_a.c:draw_page",))}
    ui = tree(tmp_path, {"esc_a.c": btn})
    assert fills(ui, own) == []
    ui = tree(tmp_path, {"esc_a.c": btn + con})
    assert ("handed over by esc_a.c:draw_connect, esc_a.c:draw_page"
            in fills(ui, own)[0])


def test_connect_of_the_esc_pages_back_on_the_question_draw_fails(tmp_path):
    """The two pages as they are, their CONNECT on ef_question_hold()."""
    pieces = "esc_frame_draw.c"
    names = ("esc_wire_draw.c", "yge_panel_draw.c")
    src = {n: next(ch.UI.rglob(n)).read_text(encoding="utf-8")
           for n in (pieces, *names)}
    own = {k: v for k, v in ch.OWN_FILL.items() if k[0] == pieces}
    ghosts = {k: v for k, v in ch.GHOSTS.items() if k[0] == pieces}
    assert own and ghosts
    assert fills(tree(tmp_path, src), own, ghosts) == []
    hit = re.compile(r"ef_action_hold\(c, (&\w+\.t), \w+\(\), "
                     r"TR\(EW_HOLD_CONNECT_BTN\),[^;]*;")
    for name in names:
        back, n = hit.subn(r"ef_question_hold(c, \1, "
                           r"TR(EW_HOLD_CONNECT_BTN));", src[name])
        assert n == 1
        where = tmp_path / name.removesuffix(".c")
        where.mkdir()
        ui = tree(where, {**src, name: back})
        assert f"{name}:draw_connect" in fills(ui, own, ghosts)[0]


def test_a_page_of_another_module_on_the_question_draw_fails(tmp_path):
    """The caller's file counts: a draw_page() elsewhere is not listed."""
    names = ("esc_frame_draw.c", "esc_wire_draw.c", "yge_panel_draw.c")
    src = {n: next(ch.UI.rglob(n)).read_text(encoding="utf-8") for n in names}
    own = {k: v for k, v in ch.OWN_FILL.items() if k[0] == names[0]}
    ghosts = {k: v for k, v in ch.GHOSTS.items() if k[0] == names[0]}
    other = ("static void draw_page(gfx_canvas_t *c)"
             " { ef_question_hold(c, &kst.t, \"ON\"); }\n")
    ui = tree(tmp_path, {**src, "kst_a.c": other})
    assert "kst_a.c:draw_page" in fills(ui, own, ghosts)[0]


def session_sources(name):
    """Reads the files of one ESC session and of the frame it shares.

    Args:
        name: The session's module, the first word of its files.

    Returns:
        File name to its source.
    """
    return {p.name: p.read_text(encoding="utf-8")
            for p in (ch.UI / "prog_esc").glob("*.c")
            if p.name.startswith(("esc_frame", name))}


@pytest.mark.parametrize(("name", "root"), [("yge_", "ygp_s"),
                                            ("esc_wire", "ewp_s")])
def test_a_session_owes_its_frames_hold_a_button(tmp_path, name, root):
    """Every hold button a plain one, or no step: the session is named."""
    src = session_sources(name)
    assert ch.check(tree(tmp_path, src)) == []
    draw = next(n for n in src if n.startswith(name) and n.endswith("_draw.c"))
    plain, n = re.subn(r"\bef_(?:action|question)_hold\(", "plain_btn(",
                       src[draw])
    assert n >= 3
    ui = tree(tmp_path, {draw: plain})
    assert [f"the hold of &{root}.t is drawn by none" in p
            for p in ch.check(ui)] == [True]
    touch = draw.replace("_draw", "_touch")
    still = src[touch].replace("ef_tick(", "no_tick(")
    ui = tree(tmp_path, {**src, touch: still})
    assert ch.check(ui) == [f"{touch}: the hold of &{root}.t is not stepped "
                            "by ef_tick"]


def test_no_screen_of_the_tree_makes_a_hold_by_hand():
    """The parts of a hold are ui_widgets.c's, the rest is listed."""
    assert ch.check_hand_made() == []


def test_a_hand_made_hold_fails(tmp_path):
    """A timer of its own: by the credit, by the time, by the flash."""
    ui = tree(tmp_path, {
        "ui_widgets.c": "float ui_hold_credit(float dt) { return dt; }\n",
        "bus_a.c": "void t(float dt) { s.held += ui_hold_credit(dt); }\n",
        "bus_b.c": "bool f(void) { return s.held >= UI_HOLD_S; }\n",
        "bus_c.c": "void d(void) { s.f = ui_hold_flash_left(s.f, 1.0f); }\n",
        "bus_d.c": "/* UI_HOLD_S */ void n(void) { }\n"})
    found = ch.check_hand_made(ui, {})
    assert [f.split(":")[0] for f in found] == ["bus_a.c", "bus_b.c",
                                                "bus_c.c"]
    assert ch.check_hand_made(ui, {("bus_a.c", "ui_hold_credit"): "why",
                                   ("bus_b.c", "UI_HOLD_S"): "why",
                                   ("bus_c.c", "ui_hold_flash_left"): "why"}
                              ) == []


def test_a_listed_use_that_went_fails(tmp_path):
    """HAND_MADE keeps no entry the source does not have."""
    ui = tree(tmp_path, {"bus_a.c": "\n"})
    assert ch.check_hand_made(ui, {("bus_a.c", "UI_HOLD_S"): "why"}) == [
        "HAND_MADE: bus_a.c takes no UI_HOLD_S"]
