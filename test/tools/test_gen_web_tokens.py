"""gen_web_tokens.py: the pages' colours are the panel's, and readable.

SPDX-License-Identifier: MIT
"""

import sys

import gen_web_tokens as gen


def test_the_checked_in_files_match_the_table(monkeypatch, capsys):
    """The tree's files are what the tool writes."""
    monkeypatch.setattr(sys, "argv", ["gen_web_tokens.py", "--check"])
    assert gen.main() == 0, capsys.readouterr().out


def test_a_changed_colour_of_the_table_is_found(monkeypatch, tmp_path, capsys):
    """A blue one step off in the table fails every sheet."""
    text = gen.THEME.read_text(encoding="utf-8")
    table = gen.read_palettes(text)
    r, g, b = table["light"]["UI_C_ACCENT"]
    at = text.index("[UI_THEME_LIGHT]")
    at = text.index("[UI_C_ACCENT]", at)
    end = text.index("}", at)
    other = tmp_path / "ui_theme.c"
    other.write_text(f"{text[:at]}[UI_C_ACCENT] = {{ {r}, {g}, {b + 1} "
                     + text[end:], encoding="utf-8")
    monkeypatch.setattr(gen, "THEME", other)
    monkeypatch.setattr(sys, "argv", ["gen_web_tokens.py", "--check"])
    assert gen.main() == 1
    out = capsys.readouterr().out
    assert "web/shared/tokens.css differs" in out
    assert "help/site/help.css differs" in out


def test_a_pair_under_its_contrast_is_named(monkeypatch):
    """A muted ink in the card's own colour."""
    colours = gen.colours
    monkeypatch.setattr(gen, "colours", lambda theme: {
        **colours(theme), "muted": colours(theme)["surface"]})
    assert any("--muted on --surface 1.00" in line for line in gen.faults())


def test_a_held_keys_word_is_measured_on_its_fill(monkeypatch):
    """The amber of the light theme's words as the fill of a hold."""
    page = gen.panel_colours
    monkeypatch.setattr(gen, "panel_colours", lambda theme: {
        **page(theme), "hold": page("light")["warn"]})
    found = "\n".join(gen.faults())
    assert "light: --pg-ink on --pg-hold 2." in found
    assert "dark: --pg-ink on --pg-hold" in found


def test_the_icon_is_a_picture_inside_the_page():
    """The link holds the drawing and one pair of quotes an attribute."""
    link = gen.icon()
    assert link.startswith('<link rel="icon" href="data:image/svg+xml,%3Csvg')
    assert link.count('"') == 4
