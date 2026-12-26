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


def judged(tmp_path: Path, code: str) -> tuple[list[str], list[str]]:
    """What is cut and what is not followed where the C file is @p code."""
    root = git_tree(tmp_path, {
        db.TABLE_PATH: TABLE,
        db.NODE_TABLE_PATH: 'UI_NODE_TEXT(N, "x", "y")\n',
        "shared/ui/a.c": code})
    return tb.judge(root, {t.key: t for t in db.read_all(root) if t.macro})


def cut(tmp_path: Path, code: str) -> list[str]:
    """The texts a buffer cuts."""
    return judged(tmp_path, code)[0]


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


def test_a_text_through_a_local_pointer_counts(tmp_path):
    """Each value the pointer gets before the call, and none after it."""
    out = cut(tmp_path, """static void f(bool on)
{
    char s[8];
    const char *t = TR(SHORT);
    snprintf(s, sizeof(s), "%s", t);
    if (on) {
        t = TR(WIDE);
    }
    snprintf(s, sizeof(s), "%s", t);
}
""")
    assert out == ["shared/ui/a.c:9: f(): s[8] cuts WIDE, 16 bytes"]


@pytest.mark.parametrize("size, found", [(19, 1), (20, 0)])
def test_a_text_after_an_offset_adds_to_what_stands_there(tmp_path, size,
                                                          found):
    """SHORT is 3 bytes, a blank 1, WIDE 15 and the end 1."""
    body = """static void f(void)
{
    char s[%d];
    int k = snprintf(s, sizeof(s), "%%s ", TR(SHORT));
    snprintf(s + k, sizeof(s) - (size_t)k, "%%s", TR(WIDE));
}
"""
    assert len(cut(tmp_path, body % size)) == found


def test_a_number_as_the_offset_counts(tmp_path):
    """15 bytes and the end after 4."""
    body = """static void f(void)
{
    char s[%d];
    snprintf(&s[4], sizeof(s) - 4, "%%s", TR(WIDE));
}
"""
    assert len(cut(tmp_path / "a", body % 19)) == 1
    assert cut(tmp_path / "b", body % 20) == []


def test_a_field_is_its_own_struct_s(tmp_path):
    """Two structs with a field of one name: the short one is found."""
    out = cut(tmp_path, """typedef struct { char note[64]; } long_t;
typedef struct { struct { char note[10]; } in; long_t *far; } st_t;
static st_t k;
static void f(long_t *a, st_t *b)
{
    snprintf(a->note, sizeof(a->note), "%s", TR(WIDE));
    snprintf(b->in.note, sizeof(b->in.note), "%s", TR(WIDE));
    snprintf(k.far->note, sizeof(k.far->note), "%s", TR(WIDE));
}
""")
    assert out == ["shared/ui/a.c:7: f(): b->in.note[10] cuts WIDE, 16 bytes"]


def test_the_size_of_another_array_cuts_too(tmp_path):
    """The smaller of the size passed and the array's own counts."""
    out = cut(tmp_path, """static void low(char *a, char *b, size_t n)
{
    snprintf(b, n, "%s", TR(WIDE));
}

static void f(void)
{
    char a[8], b[64];
    low(a, b, sizeof(a));
}
""")
    assert out == ["shared/ui/a.c:9: f(): b[8] cuts WIDE, 16 bytes"]


@pytest.mark.parametrize("arg, found", [
    ("FORM_SHORT", 0), ("FORM_LONG", 1), ("FORM_PORT", 1), ("k", 1)])
def test_a_text_of_one_constant_counts_for_that_one(tmp_path, arg, found):
    """FORM_PORT becomes FORM_LONG in the function; k can be any."""
    for n, body in enumerate(("""    if (form == FORM_LONG && on) {
        snprintf(buf, cap, "%s", TR(WIDE));
        return;
    }
""", """    switch (form) {
    case FORM_LONG:
        snprintf(buf, cap, "%s", TR(WIDE));
        break;
    default:
        break;
    }
""")):
        code = """static void low(int form, char *buf, size_t cap)
{
    form = (form == FORM_PORT) ? FORM_LONG : form;
""" + body + """    snprintf(buf, cap, "%s", TR(SHORT));
}

static void f(int k)
{
    char s[8];
    low(""" + arg + """, s, sizeof(s));
}
"""
        assert len(cut(tmp_path / str(n), code)) == found


def test_a_state_by_the_short_name_of_a_header_is_sized(tmp_path):
    """#define hp panel_h: the struct of panel_h has the buffer."""
    head = tmp_path / "shared/ui/a.h"
    head.parent.mkdir(parents=True)
    head.write_text("""typedef struct {
    struct {
        char apply[8];
    } page;
} state_t;
extern state_t panel_h;
#define hp panel_h
""", encoding="utf-8")
    code = """static void f(void)
{
    snprintf(hp.page.apply, sizeof(hp.page.apply), "%s", TR(WIDE));
}
"""
    out, unseen = judged(tmp_path, code)
    assert unseen == [] and len(out) == 1
    assert "hp.page.apply[8] cuts WIDE" in out[0]
    # Two headers that give the name away differently say nothing.
    (tmp_path / "shared/ui/b.h").write_text("#define hp other_h\n",
                                            encoding="utf-8")
    out, unseen = judged(tmp_path, code)
    assert out == [] and len(unseen) == 1


def test_a_buffer_without_a_size_is_listed(tmp_path):
    """Neither cut nor passed over in silence."""
    out, unseen = judged(tmp_path, """static void f(who_t *w)
{
    snprintf(w->note, sizeof(w->note), "%s", TR(WIDE));
}
""")
    assert out == [] and len(unseen) == 1
    assert unseen[0].startswith("shared/ui/a.c:3: f(): w->note")


def test_the_tree_cuts_no_text():
    """Every buffer of shared/ and firmware/ holds its texts."""
    root = Path(__file__).resolve().parents[2]
    texts = {t.key: t for t in db.read_all(root) if t.macro}
    assert tb.problems(root, texts) == []
