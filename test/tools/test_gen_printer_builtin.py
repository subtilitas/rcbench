"""Tests for gen_printer_builtin.py.

SPDX-License-Identifier: MIT
"""

import gen_printer_builtin as g


def unquote(lines):
    """The bytes C string literal lines stand for."""
    out = ""
    for line in lines:
        body = line.strip().rstrip(";")
        assert body[0] == '"' and body[-1] == '"'
        out += body[1:-1]
    return (out.replace("\\n", "\n").replace("\\r", "\r")
            .replace("\\t", "\t").replace('\\"', '"').replace("\\?", "?")
            .replace("\\\\", "\\")).encode()


def test_the_committed_table_is_the_tools_output():
    """--check holds prn_builtin_gen.c to protocols/printers/."""
    assert g.main(["--check"]) == 0


def test_the_table_carries_the_t50m_pro_file_byte_for_byte():
    """The literal of the T50M Pro file reads back as the file."""
    data = (g.PRINTERS / "supvan-t50m-pro.prn").read_bytes()
    assert unquote(g.c_string(data)) == data
    text = g.render([("supvan-t50m-pro.prn", data)])
    assert f'{{ "supvan-t50m-pro.prn", k_file0, {len(data)}u }},' in text
    assert "const unsigned prn_builtin_n = 1u;" in text


def test_quotes_backslashes_tabs_and_question_marks_are_escaped():
    """Every byte that a C literal cannot hold as it is goes escaped."""
    data = b'a"b\\c\td??=e\r\n'
    lines = g.c_string(data)
    assert unquote(lines) == data
    assert "??" not in "".join(lines)


def test_a_long_line_is_cut_and_no_source_line_reaches_100():
    """A 120B line is cut into literals under 100 characters each."""
    data = b"x" * 120 + b"\n"
    lines = g.c_string(data)
    assert len(lines) == 2
    assert all(len(line) < 100 for line in lines)
    assert unquote(lines) == data


def test_a_refused_file_fails_the_tool(monkeypatch, tmp_path):
    """A built-in file that the reader refuses stops the write."""
    (tmp_path / "supvan-t50m-pro.prn").write_bytes(b"not a printer\n")
    monkeypatch.setattr(g, "PRINTERS", tmp_path)
    out = tmp_path / "out.c"
    monkeypatch.setattr(g, "OUT", out)
    assert g.main([]) == 1
    assert not out.exists()


def test_a_stale_table_fails_the_check(monkeypatch, tmp_path):
    """--check exits 1 when the table on disk differs."""
    out = tmp_path / "prn_builtin_gen.c"
    out.write_text("/* old */\n")
    monkeypatch.setattr(g, "OUT", out)
    monkeypatch.setattr(g, "REPO", tmp_path)
    assert g.main(["--check"]) == 1
