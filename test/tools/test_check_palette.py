"""check_palette.py: LOGS' comparison colours stay apart for every eye.

SPDX-License-Identifier: MIT
"""

import check_palette as cp

#: A palette of both themes in ui_theme.c's form.
THEMES = """
static const ui_rgb_t k_base[UI_THEME_COUNT][UI_C_COUNT] = {
    [UI_THEME_DARK] = {
        [UI_C_TEXT]          = { 232, 248, 255 },
        [UI_C_VOLT]          = { 255, 190,  26 },
        [UI_C_CURR]          = { 255,  36, 112 },
        [UI_C_POWER]         = {   0, 208, 255 },
        [UI_C_RPM]           = { 132, 255,  56 },
    },
    [UI_THEME_LIGHT] = {
        [UI_C_TEXT]          = {  10,  18,  28 },
        [UI_C_VOLT]          = { %s },
        [UI_C_CURR]          = { 208,  24,  78 },
        [UI_C_POWER]         = {   0, 132, 186 },
        [UI_C_RPM]           = {  46, 148,  22 },
    },
};
"""


def test_the_tree_keeps_the_four_colours_apart():
    """Every theme and vision of ui_theme.c is at 28 or more."""
    lines = cp.check()
    assert len(lines) == 2 * len(cp.VISIONS)
    assert not [line for line in lines if line.startswith("FAIL")]


def test_the_figures_of_the_plan_are_reproduced():
    """The plan's figures: amber and green 9.1, the closest pair 28.8.

    Amber and green on the dark theme for a deuteranope; the comparison's
    closest pair for a protanope.
    """
    pal = cp.read_palettes(THEMES % "196, 122,   0")["dark"]
    amber = cp.seen(pal["UI_C_VOLT"], "deuteranopia")
    green = cp.seen(pal["UI_C_RPM"], "deuteranopia")
    assert round(cp.delta_e(amber, green), 1) == 9.1
    d, a, b = cp.closest(pal, "protanopia")
    assert round(d, 1) == 28.8
    assert {a, b} == {"UI_C_TEXT", "UI_C_POWER"}


def test_two_close_colours_fail():
    """A light amber next to the light red fails under deuteranopia."""
    lines = cp.check(THEMES % "208,  30,  80")
    assert any(line.startswith("FAIL light") for line in lines)


def test_a_missing_colour_fails():
    """A theme without one of the 4 colours fails."""
    text = (THEMES % "196, 122,   0").replace(
        "[UI_C_POWER]         = {   0, 132, 186 },", "")
    assert any(line.startswith("FAIL light: no UI_C_POWER")
               for line in cp.check(text))
