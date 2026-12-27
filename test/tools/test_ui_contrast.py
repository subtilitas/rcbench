"""ui_contrast.py: which drawn words are under their limit.

SPDX-License-Identifier: MIT
"""

import ui_contrast as uc

ROLES = {uc.pack((255, 255, 255)): ["UI_C_PANEL"],
         uc.pack((96, 96, 96)): ["UI_C_TEXT_DIM"],
         uc.pack((160, 160, 160)): ["UI_C_TEXT_OFF"]}
WHITE = uc.pack((255, 255, 255))
GREY = uc.pack((96, 96, 96))
PALE = uc.pack((160, 160, 160))


def test_a_trace_is_read_up_to_its_last_frame():
    """Strings with spaces, a new frame, a string that is clipped away."""
    trace = ("T 1 2 3 4 0 0 9 9 0 0 0 0 OLD\nC 1 2\nF\nB 1 2 3 4\n"
             "T 1 2 3 4 0 0 9 9 0 0 0 0 HOLD 2s TO ARM\nC 65535 0\n"
             "T 1 2 3 4 0 0 0 0 0 0 0 0 CLIPPED\n")
    assert uc.read_pairs(trace) == [(65535, 0, "HOLD 2s TO ARM")]


def test_a_pixel_goes_there_and_back():
    """5-6-5 to 8 bits and back."""
    for px in (0, 65535, 0x1234, 0xF800, 0x07E0, 0x001F):
        assert uc.pack(uc.unpack(px)) == px


def test_a_label_fails_in_the_light_theme_only():
    """The same grey on white: 7 to 1 is the light theme's limit."""
    drawn = {"a-view": [(GREY, WHITE, "RAIL")]}
    assert not uc.judge("dark", drawn, ROLES)
    (line,) = uc.judge("light", drawn, ROLES)
    assert line.startswith("FAIL light")
    assert "TEXT_DIM on PANEL" in line and "a-view" in line


def test_a_dead_keys_label_has_no_limit():
    """The off role passes; a role that shares its colour does not."""
    drawn = {"a-view": [(PALE, WHITE, "START")]}
    assert not uc.judge("light", drawn, ROLES)
    shared = {**ROLES, PALE: ["UI_C_TEXT_FAINT", "UI_C_TEXT_OFF"]}
    assert uc.judge("light", drawn, shared)


def test_all_lists_what_holds():
    """A pair over its limit is listed with every set."""
    drawn = {"a-view": [(GREY, WHITE, "RAIL")]}
    (line,) = uc.judge("dark", drawn, ROLES, every=True)
    assert line.startswith("ok")


def test_a_colour_of_no_role_is_named_by_its_value():
    """A mixed colour shows as hex."""
    (line,) = uc.judge("dark", {"v": [(0x31A7, 0, "9")]}, ROLES)
    assert "#31a7 on #0000" in line


def test_every_allowed_pair_has_its_reason():
    """No entry without a word on why."""
    for view, text, why in uc.ALLOWED:
        assert view and text and len(why.split()) > 3


def test_a_dimmed_fill_takes_the_better_ink():
    """Dark words on the dark theme's red pass at 100% and fail at 50%."""
    palette = uc.cp.read_palettes(
        uc.cp.THEME.read_text(encoding="utf-8"))["dark"]

    def view(ink: str, percent: int) -> dict:
        def px(role: str) -> int:
            r, g, b = uc.cp.pixel(palette[role], percent)
            return r << 11 | g << 5 | b
        return {"a-view": [(px(ink), px("UI_C_DANGER_FILL"), "STOP")]}

    def bad(ink: str, percent: int) -> list[str]:
        return uc.judge_dim("dark", percent, view(ink, percent), palette)

    (line,) = bad("UI_C_TEXT_ON_FILL", 50)
    assert line.startswith("FAIL dark  at 50%") and "'STOP'" in line
    assert not bad("UI_C_TEXT", 50)
    assert not bad("UI_C_TEXT_ON_FILL", 100)
    assert not uc.judge_dim("dark", 50, {"v": [(1, 2, "X")]}, palette)


def test_each_fill_is_measured_on_a_few_views():
    """The first DIM_VIEWS views with a word on a fill, each view once."""
    red = uc.pack((200, 0, 0))
    roles = {red: ["UI_C_DANGER_FILL"], WHITE: ["UI_C_PANEL"]}
    drawn = {f"v{i:02}": [(GREY, red, "STOP"), (GREY, red, "OFF")]
             for i in range(uc.DIM_VIEWS + 3)}
    drawn["a-plain"] = [(GREY, WHITE, "RAIL")]
    assert uc.fill_views(drawn, roles) == [
        f"v{i:02}" for i in range(uc.DIM_VIEWS)]
