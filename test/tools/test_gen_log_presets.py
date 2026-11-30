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
    assert "export const LOG_MAX_COLUMNS = 32;" in text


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
