"""check_palette.py: every ink reads, and what differs in meaning stays apart.

SPDX-License-Identifier: MIT
"""

import check_palette as cp
import pytest


def edited(theme: str, **rgb: tuple[int, int, int]) -> str:
    """Returns ui_theme.c's source with colours of one theme replaced.

    Args:
        theme: "dark" or "light".
        **rgb: Per colour id without its UI_C_, the 8-bit colour.
    """
    palettes = cp.read_palettes(cp.THEME.read_text(encoding="utf-8"))
    for name, value in rgb.items():
        palettes[theme][f"UI_C_{name}"] = value
    return "".join(
        f"    [UI_THEME_{t.upper()}] = {{\n"
        + "".join(f"        [{cid}] = {{ {r}, {g}, {b} }},\n"
                  for cid, (r, g, b) in colours.items())
        + "    },\n" for t, colours in palettes.items())


def fails(text: str) -> list[str]:
    """Returns the lines of check() that fail."""
    return [line for line in cp.check(text) if line.startswith("FAIL")]


def test_the_tree_holds_every_limit():
    """The palette of the tree passes, and no screen has its own colour."""
    lines = cp.check()
    assert len(lines) > 100
    assert not fails(cp.THEME.read_text(encoding="utf-8"))
    assert not cp.check_literals()
    assert not cp.check_nodes()
    assert not fails(edited("dark"))


def test_the_contrast_of_black_and_white():
    """The two ends of the scale and a known middle."""
    assert cp.contrast((0, 0, 0), (255, 255, 255)) == pytest.approx(21.0)
    assert cp.contrast((9, 9, 9), (9, 9, 9)) == pytest.approx(1.0)
    assert cp.contrast((255, 255, 255), (118, 118, 118)) == pytest.approx(
        4.54, abs=0.01)


def test_a_pale_word_fails():
    """A cyan that reads 2 to 1 on the light card."""
    bad = fails(edited("light", ACCENT=(0, 196, 232)))
    assert any("UI_C_ACCENT on UI_C_PANEL" in line for line in bad)


def test_a_label_of_the_light_theme_holds_seven_to_one():
    """6 to 1 passes in the dark theme and fails in sunshine."""
    grey = (96, 96, 96)
    assert cp.contrast(grey, (255, 255, 255)) > cp.WORDS
    assert any("UI_C_TEXT_DIM" in line and "of 7.0" in line
               for line in fails(edited("light", TEXT_DIM=grey)))


def test_white_ink_on_the_dark_themes_red_fails():
    """The dark theme's red takes dark ink."""
    assert any("UI_C_DANGER_FILL" in line for line in
               fails(edited("dark", TEXT_ON_FILL=(255, 255, 255))))


def test_two_close_files_fail():
    """Two files' colours that a deuteranope takes for one."""
    bad = fails(edited("light", FILE_2=(98, 24, 213)))
    assert any("files: UI_C_FILE_2 UI_C_FILE_3" in line for line in bad)


def test_two_close_quantities_fail():
    """Volts in the amber of a warning."""
    bad = fails(edited("dark", VOLT=(255, 166, 0)))
    assert any("a quantity and a state: UI_C_VOLT UI_C_WARN" in line
               for line in bad)


def test_a_missing_colour_fails():
    """A theme without a role."""
    text = "\n".join(
        line for line in edited("dark").splitlines()
        if "UI_C_FILE_4" not in line)
    assert fails(text) == ["FAIL dark: no UI_C_FILE_4",
                           "FAIL light: no UI_C_FILE_4"]


def test_a_colour_written_in_a_screen_fails():
    """A literal needs its reason, and a reason its literal."""
    pictures = dict.fromkeys(cp.LITERALS, "x = GFX_RGB(1, 2, 3);")
    assert not cp.check_literals(pictures)
    new = {**pictures, "motor/motor_draw.c": "GFX_RGB(9, 9, 9)"}
    assert len(cp.check_literals(new)) == 1
    assert "motor/motor_draw.c" in cp.check_literals(new)[0]
    gone = dict(list(pictures.items())[1:])
    assert "holds no colour" in cp.check_literals(gone)[0]


def test_a_colour_of_a_nodes_own_is_named():
    """Numbers, black and grey fail; a role and a mix toward white pass."""
    held = {"a.c": "GFX_RGB(r, g, b) GFX_WHITE nui_color(UI_C_BG)"}
    assert not cp.check_nodes(held)
    for own in ("GFX_RGB(9, 9, 9)", "GFX_RGB( 0,0,0)", "GFX_GREY(28)",
                "GFX_BLACK"):
        bad = cp.check_nodes({**held, "b.c": f"x = {own};"})
        assert bad == ["FAIL b.c: a colour of its own; use a role of nui.h"]


def test_the_ink_of_a_fill_is_the_better_one_at_every_brightness():
    """The tree's rule holds; one without the light on the glass does not."""
    palettes = cp.read_palettes(cp.THEME.read_text(encoding="utf-8"))
    source = (cp.UI / "controls" / "ui_widgets.c").read_text(encoding="utf-8")
    lines = cp.check_inks(palettes)
    assert len(lines) == 2 * len(cp.FILLS) * len(cp.DIMS)
    assert not [line for line in lines if line.startswith("FAIL")]
    no_glass = source.replace("10000u / 20u", "10000u / 99999u")
    assert no_glass != source
    bad = [line for line in cp.check_inks(palettes, no_glass)
           if line.startswith("FAIL")]
    assert any("UI_C_DANGER_FILL at 50%" in line for line in bad)


def test_a_rule_that_is_not_found_fails():
    """Tables under another name."""
    assert cp.check_inks({}, "int x;") == [
        "FAIL ui_widgets.c: no k_light5, k_light6 or GLASS_LIGHT"]
    assert cp.read_rule("int x;") == ([], [], 0)
