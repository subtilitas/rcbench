"""doc_forms.py: `@file` alone, a `@return` with a value, a `@param`'s unit.

SPDX-License-Identifier: MIT
"""

import pytest

import doc_check as dc
import doc_forms as df


@pytest.mark.parametrize("text, lines", [
    ("/**\n * @file\n * @brief B.\n */\n", []),
    ("/** @file */\n/** @file @brief B. */\n", []),
    ("/**\n * @file a.c\n * @brief B.\n */\n", [2]),
    ("\n/*!\n * \\file a.c */\n", [3]),
    ("/** @file The log, drawn. */\n", [1]),
    ("/* @file a.c */\nchar *s = \"@file a.c\";\n", []),
])
def test_text_behind_file(text, lines):
    """A name behind @file is found, and --write takes it out."""
    assert df.named_files(text) == lines
    assert df.named_files(df.bare_file(text)) == []
    assert (df.bare_file(text) == text) == (lines == [])


def test_bare_file_keeps_the_rest():
    """Only the name goes, and the end of the comment stays."""
    text = "/** @file a.c */\n/**\n * @file b.c\n * @brief B\n */"
    assert (df.bare_file(text)
            == "/** @file */\n/**\n * @file\n * @brief B\n */")


@pytest.mark.parametrize("said, empty", [
    ("true then.", True), ("It", True), ("the value", True), ("", True),
    ("true when it does", True), ("whether it is so", True),
    ("true when the rail is on", False), ("always true", False),
    ("0 to 8, or -1", False), ("mV", False), ("0", False),
    ("@p buf", False), ("a pair_state_t", False),
])
def test_a_return_that_names_no_value(said, empty):
    """The words that only point at the brief are no value."""
    assert df.empty_return(said) == empty


@pytest.mark.parametrize("name, said, lacks", [
    ("now_ms", "The clock.", True),
    ("now_ms", "The clock, ms.", False),
    ("now_ms", "Milliseconds since the start.", False),
    ("now_ms", "Unused.", False),
    ("hold_ms", "EW_HOLD_MIN_MS to EW_HOLD_MAX_MS.", False),
    ("t_us", "The stamp, ms.", True),
    ("rate_hz", "Its rate.", True),
    ("rate_hz", "Frames per second.", False),
    ("floor_mv", "Out: the floor.", True),
    ("now", "The clock.", True),
    ("now", "the time", True),
    ("now", "The clock, in ticks.", False),
    ("now", "The page.", False),
    ("items", "How many.", False),
    ("pin_a", "Its first pin.", False),
])
def test_a_param_without_its_unit(name, said, lacks):
    """The end of the name, or a clock, asks for the unit in the text."""
    assert df.lacks_unit(name, said) == lacks


def test_the_tags_of_a_block():
    """Tags on one line, over two lines and in a row; no plain comment."""
    text = ("/** @brief B.  @param now_ms The clock.  @return It. */\n"
            "/**\n * @brief B.\n * @param[out] t_us The\n *        stamp.\n"
            " * @return\n *         true then\n *\n * More text, us.\n */\n"
            "/* @return it */\n")
    assert df.tag_problems(text) == [
        (1, "@param now_ms names no unit: The clock."),
        (1, "@return names no value: It."),
        (4, "@param t_us names no unit: The stamp."),
        (6, "@return names no value: true then"),
    ]


def test_doc_check_lists_them(tmp_path, monkeypatch):
    """The tags in what Doxygen reads, @file in every C file."""
    bad = "/**\n * @file a.c\n * @brief B.\n * @return it\n */\n"
    for name in ("shared.c", "test.c"):
        (tmp_path / name).write_text(bad, encoding="utf-8")
    monkeypatch.setattr(df, "tracked",
                        lambda **_: ["shared.c", "test.c", "note.md"])
    found = dc.form_warnings(tmp_path, ["shared.c"])
    assert [(w.file, w.line, w.message) for w in found] == [
        ("shared.c", 2, df.NAMED_FILE),
        ("shared.c", 4, "@return names no value: it"),
        ("test.c", 2, df.NAMED_FILE)]


def test_the_tree():
    """Every @file of this repository stands alone."""
    assert df.main(["--check"]) == 0


def test_a_brief_of_more_than_the_limit_is_long():
    """BRIEF_WORDS words pass; one more fails; the brief ends at a command."""
    ok = " ".join(["word"] * df.BRIEF_WORDS)
    text = (f"/**\n * @brief {ok}\n */\n"
            f"/**\n * @brief {ok} more\n * @param x The pin.\n */\n"
            f"/**\n * @brief {ok}\n *\n * {ok} {ok}\n */\n"
            f"/** @brief {ok} more */\n")
    assert df.long_briefs(text) == [(5, "word word word word"),
                                    (13, "word word word word")]


@pytest.mark.parametrize("said, only", [
    ("The bytes.", True), ("the value", True), ("uint8_t", True),
    ("the iomcu_state_t", True), ("A pointer to an int.", True),
    ("The bytes of the frame.", False), ("The clock, in ms.", False),
    ("", False),
])
def test_a_param_text_that_names_only_a_type(said, only):
    """A type's name or "the value" says what the type says."""
    assert df.type_only(said) is only


def test_the_params_that_say_only_their_type():
    """The line and the parameter of each."""
    text = ("/**\n * @param buf The bytes.\n * @param len How many bytes the"
            " frame holds.\n * @param s the value\n */\n")
    assert df.type_params(text) == [(2, "buf"), (4, "s")]


def test_a_field_comment_stands_three_times_and_no_more():
    """Each copy past FIELD_REPEATS counts; case and the full stop do not."""
    text = "".join(f"int a{i}; /**< Not named. */\n" for i in range(3))
    assert df.same_fields(text) == []
    text += "int b; /**< not named */\nint c; /**< Other. */\n"
    text += "int d; /**<\n * Not   named\n */\n"
    assert df.same_fields(text) == [(4, "not named"), (6, "not named")]
