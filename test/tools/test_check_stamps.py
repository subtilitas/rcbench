"""check_stamps.py: an age taken from another task's stamp in one expression.

SPDX-License-Identifier: MIT
"""

import subprocess

import pytest

import check_stamps as cs


@pytest.mark.parametrize("line", [
    "return now - (uint32_t)atomic_load(&s_ok_ms);",
    "return now_ms() - atomic_load(&s_ok_ms);",
    "x = (uint32_t)(now_ms - (uint32_t)atomic_load(&s_turn)) >= 5u;",
    "x = ble_now_ms() - atomic_load(&s_host_t0);",
    "x = (uint32_t)(esp_us()) - atomic_load_explicit(&s_at, order);",
    "x = now\n    - (uint32_t)atomic_load(&s_ok_ms);",
])
def test_an_age_in_one_expression_is_found(line):
    """A clock minus an atomic_load() is found, over a line break too.

    Args:
        line: The code.
    """
    assert len(cs.find(line)) == 1


@pytest.mark.parametrize("line", [
    "const uint32_t at = atomic_load(&s_ok_ms);\nreturn now_ms() - at;",
    "n = (size_t)(at - atomic_load(&r->out_out));",
    "n = atomic_load(&r->out_in) - atomic_load(&r->out_out);",
    "/* now - atomic_load(&s_ok_ms) */",
    "// now_ms() - atomic_load(&s_ok_ms)",
    'puts("now - atomic_load(&s_ok_ms)");',
])
def test_the_stamp_first_and_a_count_are_left_alone(line):
    """The right order, a ring's counts, comments and strings pass.

    Args:
        line: The code.
    """
    assert cs.find(line) == []


def test_the_line_is_the_sources(tmp_path):
    """The path, the line number and the text are those of the file.

    Args:
        tmp_path: A scratch directory.
    """
    path = tmp_path / "shared" / "a.c"
    path.parent.mkdir()
    path.write_text("/* one\n * two */\nx = now - atomic_load(&s_a);\n",
                    encoding="utf-8")
    subprocess.run(["git", "init", "-q", str(tmp_path)], check=True)
    subprocess.run(["git", "add", "-A"], cwd=tmp_path, check=True)
    assert cs.check(tmp_path) == [
        ("shared/a.c", 3, "x = now - atomic_load(&s_a);")]


def test_check_fails_on_a_line_and_passes_without(monkeypatch, capsys):
    """--check exits 1 with a line, 0 without one.

    Args:
        monkeypatch: pytest's patcher.
        capsys: The captured output.
    """
    monkeypatch.setattr(cs, "check", lambda _: [("shared/a.c", 3, "x")])
    assert cs.main(["--check"]) == 1
    assert "shared/a.c:3:" in capsys.readouterr().out
    assert cs.main([]) == 0
    monkeypatch.setattr(cs, "check", lambda _: [])
    assert cs.main(["--check"]) == 0


def test_the_tree_has_none():
    """The sources of the tree load the stamp first."""
    assert cs.check(cs.ROOT) == []
