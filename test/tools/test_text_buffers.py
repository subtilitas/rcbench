"""text_buffers.py: a buffer shorter than the text it takes.

A scratch tree with one table and one C file; each case puts a function in.

SPDX-License-Identifier: MIT
"""

from pathlib import Path

import pytest

import text_buffers as tb
import textdb as db
from test_textdb import HEAD, git_tree

TABLE = (HEAD
         + 'UI_TEXT(SHORT, 0, "Off", "Aus")\n'
         + 'UI_TEXT(WIDE, 0, "Loosen it now", "Löse ihn jetzt")\n'
         + 'UI_TEXT(CODE, 0, "Code %u for %s", "Code %u für %s")\n')


def cut(tmp_path: Path, code: str) -> list[str]:
    """The findings of a tree whose C file is @p code."""
    root = git_tree(tmp_path, {
        db.TABLE_PATH: TABLE,
        db.NODE_TABLE_PATH: 'UI_NODE_TEXT(N, "x", "y")\n',
        "shared/ui/a.c": code})
    return tb.problems(root, {t.key: t for t in db.read_all(root) if t.macro})


@pytest.mark.parametrize("size, found", [
    ("15", 1),              # 14 letters, one of them 2 bytes, and the end
    ("16", 0),
    ("ROOM", 1),            # a macro of a macro: 15
    ("ROOM + 1u", 0),
])
def test_a_german_letter_takes_two_bytes(tmp_path, size, found):
    """The size is held to bytes, not to letters."""
    out = cut(tmp_path, f"""#define HALF 7u
#define ROOM (2u * HALF + 1u)
static void f(void)
{{
    char line[{size}];
    snprintf(line, sizeof(line), "%s", TR(WIDE));
}}
""")
    assert len(out) == found
    if found:
        assert out[0].startswith("shared/ui/a.c:6: f(): line[15] cuts WIDE")


def test_a_format_counts_its_words_and_one_digit(tmp_path):
    """CODE is 14 bytes with 1 digit and nothing for the name."""
    body = """static void f(unsigned n, const char *who)
{
    static char s[%d];
    snprintf(s, sizeof(s), TR(CODE), n, who);
}
"""
    assert len(cut(tmp_path / "a", body % 12)) == 1
    assert cut(tmp_path / "b", body % 13) == []


def test_a_text_in_a_text_counts_whole(tmp_path):
    """CODE with WIDE for its %s."""
    body = """static void f(void)
{
    char s[%d];
    snprintf(s, sizeof(s), TR(CODE), 1u, on ? TR(SHORT) : TR(WIDE));
}
"""
    assert len(cut(tmp_path / "a", body % 27)) == 1
    assert cut(tmp_path / "b", body % 28) == []


def test_the_caller_s_array_is_the_one_that_cuts(tmp_path):
    """Through two functions that take a buffer and its size."""
    out = cut(tmp_path, """static void low(char *out, size_t n)
{
    snprintf(out, n, "%s", TR(WIDE));
}

static void mid(int k, char *buf, size_t cap)
{
    low(buf, cap);
}

static void f(st_t *st)
{
    char small[8];
    mid(1, small, sizeof(small));
    char big[64];
    mid(1, big, sizeof(big));
}
""")
    assert out == ["shared/ui/a.c:14: f(): small[8] cuts WIDE, 16 bytes"]


def test_the_declaration_before_the_call_counts(tmp_path):
    """Two arrays of one name in two blocks, and a struct's field."""
    out = cut(tmp_path, """typedef struct {
    char note[10];
} st_t;

static void f(st_t *st)
{
    {
        char s[4];
        snprintf(s, sizeof(s), "%s", TR(SHORT));
    }
    {
        char s[32];
        snprintf(s, sizeof(s), "%s", TR(WIDE));
    }
    snprintf(st->note, sizeof(st->note), "%s", TR(WIDE));
}
""")
    assert len(out) == 1 and "st->note[10] cuts WIDE" in out[0]


def test_the_tree_cuts_no_text():
    """Every buffer of shared/ and firmware/ holds its texts."""
    root = Path(__file__).resolve().parents[2]
    texts = {t.key: t for t in db.read_all(root) if t.macro}
    assert tb.problems(root, texts) == []
