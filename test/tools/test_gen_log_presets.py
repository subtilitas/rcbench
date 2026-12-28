"""gen_log_presets.py: the log viewer's tables from the C sources.

SPDX-License-Identifier: MIT
"""

import pathlib

import pytest

import gen_log_presets as g

REPO = pathlib.Path(__file__).resolve().parent.parent.parent


def test_the_checked_in_file_is_current():
    """--check passes on the tree as it is."""
    assert g.main(["--check"]) == 0


def test_check_fails_on_drift(tmp_path, monkeypatch, capsys):
    """A file that differs from the generator fails --check."""
    out = tmp_path / "tables.ts"
    out.write_text(g.emit().replace("'LIMIT'", "'LIMITS'", 1))
    monkeypatch.setattr(g, "OUT", out)
    assert g.main(["--check"]) == 1
    assert "out of date" in capsys.readouterr().err
    out.unlink()
    assert g.main(["--check"]) == 1


def test_the_presets_follow_the_c_table():
    """Each k_presets entry becomes one line, in order, with its columns."""
    text = g.emit()
    assert ("{ id: 'LIMIT', plot: 'XY', x: 'pulse', series: ['current', "
            "'angle'], split: 'search' }") in text
    assert ("{ id: 'SUPPL', plot: 'TIME', x: 'time', series: ['set', "
            "'voltage', 'limit', 'current'], split: null }") in text
    assert "export const LOG_MAX_COLUMNS = 64;" in text


def test_a_c_escape_becomes_its_bytes():
    """The degree sign's two bytes, split across two literals, join."""
    assert g.unescape(r"\xC2\xB0") == "Â°"
    toks = g.tokens('{ "\\xC2\\xB0" /* x */ "C", NULL }')
    value, _ = g.parse(toks)
    assert value == [(None, ("str", "Â°C")), (None, ("word", "NULL"))]
    assert g.ts_str("Â°C'") == "'\\u00c2\\u00b0C\\''"


def test_designators_and_kinds():
    """[NAME] = value pairs keep their name; every kind has its text."""
    value, _ = g.parse(g.tokens('{ [A] = B, [C] = "d" }'))
    assert value == [("A", ("word", "B")), ("C", ("str", "d"))]
    lines = "\n".join(g.kinds())
    assert "SUPPL: ['SUPPLY RUN', 'NETZTEIL-LAUF']" in lines


def test_an_escape_it_does_not_read_is_refused():
    """An octal escape is an error, not a guess."""
    with pytest.raises(g.TableError):
        g.unescape(r"\101")


def test_marker_words_and_file_colours():
    """Marker words from ui_text.def, 4 file colours from both themes."""
    lines = "\n".join(g.texts())
    assert "END: ['END POINT', 'ENDPUNKT']" in lines
    assert "STEPS: ['STEPS', 'SCHRITTE']" in lines
    colours = "\n".join(g.file_colors())
    assert "dark: ['#e8f8ff', '#08aec5', '#ac65ff', '#cd6120']" in colours
    assert "light: ['#081018', '#187194', '#6214d5', '#6a2800']" in colours


def test_series_have_the_panels_colours_by_quantity():
    """The units' roles, the measured columns and each role's colour."""
    text = "\n".join(g.series_colors())
    assert "  'mA': 'CURR'," in text and "  'deg': 'ACCENT'," in text
    assert "MEASURED: readonly string[] = ['angle', 'measured'];" in text
    assert "ACCENT: '#00f0ff'" in text and "MEASURED: '#081018'" in text


def test_a_missing_theme_is_refused(monkeypatch, tmp_path):
    """A theme file without a palette is an error, not an empty table."""
    path = tmp_path / "shared" / "theme"
    path.mkdir(parents=True)
    (path / "ui_theme.c").write_text("", encoding="utf-8")
    monkeypatch.setattr(g, "ROOT", tmp_path)
    with pytest.raises(g.TableError):
        g.themes()


def test_a_missing_marker_text_is_refused(monkeypatch):
    """A text the viewer needs that ui_text.def lacks is an error."""
    monkeypatch.setattr(g, "GRAPH_TEXTS", (("X", "LOG_MARK_NOWHERE"),))
    with pytest.raises(g.TableError):
        g.texts()


def test_the_words_of_the_page_lose_their_indent(monkeypatch):
    """A figure's name as the page shows it; a format is refused."""
    text = g.word_file("FIG_TEXT", "Words", (("speed", "LOG_FIG_SPEED"),))
    assert "export const FIG_TEXT = {\n  speed: ['SPEED', " in text
    with pytest.raises(g.TableError):
        g.word_file("X", "Words", (("a", "LOG_SWEEP_PERIOD"),))
    with pytest.raises(g.TableError):
        g.word_file("X", "Words", (("a", "LOG_NO_SUCH"),))


def test_a_format_becomes_a_field_of_the_page():
    """A conversion takes the name the row gives it; one beyond is cut."""
    text = g.word_file("W", "Words", (
        ("n", "LOG_FIG_STEP_NO", ("n",)), ("bare", "LOG_FIG_STEP_NO", ()),
        ("v", "LOG_FIG_STEP_TEST", ("v",))))
    assert "n: ['STEP {n}', 'SCHRITT {n}']," in text
    assert "bare: ['STEP', 'SCHRITT']," in text
    assert "v: ['STEP TEST {v}V', 'STEP-TEST {v}V']," in text
    with pytest.raises(g.TableError, match="2 name"):
        g.word_file("W", "Words", (("a", "LOG_FIG_STEP_NO", ("a", "b")),))


def test_check_fails_on_a_changed_word(tmp_path, monkeypatch, capsys):
    """Each file is compared, not the tables alone."""
    monkeypatch.setattr(g, "OUT", tmp_path / "tables.ts")
    assert g.main([]) == 0 and g.main(["--check"]) == 0
    path = tmp_path / "fig_words.ts"
    path.write_text(path.read_text(encoding="utf-8").replace("GAIN", "X"),
                    encoding="utf-8")
    assert g.main(["--check"]) == 1
    assert "fig_words.ts is out of date" in capsys.readouterr().err
