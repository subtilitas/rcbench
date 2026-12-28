"""gen_status_suites.py: the list of the host suites.

The tool reads the `@brief` of each test file; the cases here build a folder
of their own.

SPDX-License-Identifier: MIT
"""

import pytest

import gen_status_suites as gs

PAGE = "# S\n\n<!-- suites -->\nold\n<!-- /suites -->\n\nend\n"


def host(tmp_path, files):
    """A test/host folder with the given files."""
    folder = tmp_path / "test" / "host"
    folder.mkdir(parents=True)
    for name, text in files.items():
        (folder / name).write_text(text, encoding="utf-8")
    return folder


def block(brief, rest=""):
    """A test file's opening block."""
    return f"/**\n * @file\n * @brief {brief}\n{rest} */\n#include <x.h>\n"


def test_the_brief_is_one_line_and_names_of_code_are_spans(tmp_path):
    """Line breaks and stars go; paths, files, calls and identifiers span."""
    folder = host(tmp_path, {"test_a.c": block(
        "The queue (shared/q/q.c) and q.h\n *        with q_push() and\n"
        " *        MAX_Q at 5ms.", " *\n * Detail below.\n *\n")})
    assert gs.brief_of(folder / "test_a.c") == (
        "The queue (`shared/q/q.c`) and `q.h` with `q_push()` and `MAX_Q` "
        "at 5ms.")


def test_the_full_stop_after_a_path_is_outside_its_span(tmp_path):
    """A brief that ends with a path or a file closes the span before it."""
    for name in ("protocols/x", "shared/q/q.c", "q.h"):
        folder = host(tmp_path / name.replace("/", "-"),
                      {"test_a.c": block(f"The queue of {name}.")})
        assert gs.brief_of(folder / "test_a.c") == f"The queue of `{name}`."


def test_only_the_brief_is_taken(tmp_path):
    """The block below the brief and a tag after it stay out."""
    folder = host(tmp_path, {"test_a.c": (
        "/**\n * @file\n * @brief What it holds, in words.\n *\n"
        " * Cases:\n * - one\n */\n")})
    assert gs.brief_of(folder / "test_a.c") == "What it holds, in words."
    folder = host(tmp_path / "x", {"test_b.c": (
        "/** @file\n * @brief The first part.\n * @note Not this.\n */\n")})
    assert gs.brief_of(folder / "test_b.c") == "The first part."


@pytest.mark.parametrize("text, message", [
    ("int x;\n", "no @brief"),
    ("/** @file */\n", "no @brief"),
    ("/**\n * @brief Two words\n */\n", "shorter than 3"),
    ("/* plain */\n/** @brief Not the opening block. */\n", "no @brief"),
])
def test_a_file_without_a_brief_is_refused(tmp_path, text, message):
    """The brief must be in the opening block and have 3 words."""
    folder = host(tmp_path, {"test_a.c": text})
    with pytest.raises(gs.SuiteError, match=message):
        gs.brief_of(folder / "test_a.c")


def test_a_suite_may_be_c_or_cpp(tmp_path):
    """The file is found with either suffix, and a missing one is named."""
    folder = host(tmp_path, {"test_a.cpp": block("A cpp suite here.")})
    assert gs.source_of("a", folder).name == "test_a.cpp"
    with pytest.raises(gs.SuiteError, match="test_b: no test/host/test_b.c"):
        gs.source_of("b", folder)


def test_the_list_has_one_linked_bullet_a_suite(tmp_path):
    """The names go in the order given, each linking its file."""
    folder = host(tmp_path, {"test_a.c": block("Suite a holds this."),
                             "test_b.c": block("Suite b holds that.")})
    assert gs.listing(["a", "b"], folder) == (
        "- [`test_a`](test/host/test_a.c): Suite a holds this.\n"
        "- [`test_b`](test/host/test_b.c): Suite b holds that.\n")


def test_the_list_and_the_check(tmp_path, monkeypatch, capsys):
    """Without an option one line a suite; --check gives their number."""
    folder = host(tmp_path, {"test_a.c": block("Suite a holds this."),
                             "test_b.c": block("Suite b holds that.")})
    monkeypatch.setattr(gs, "HOST", folder)
    monkeypatch.setattr(gs.check_docs, "suites", lambda: ["b", "a", "a"])
    assert gs.main([]) == 0
    assert capsys.readouterr().out == (
        "- [`test_a`](test/host/test_a.c): Suite a holds this.\n"
        "- [`test_b`](test/host/test_b.c): Suite b holds that.\n")
    assert gs.main(["--check"]) == 0
    assert capsys.readouterr().out == "each of the 2 suites has its @brief\n"


def test_a_suite_without_a_brief_fails_both_modes(tmp_path, monkeypatch,
                                                  capsys):
    """The message names the file."""
    folder = host(tmp_path, {"test_a.c": "int x;\n"})
    monkeypatch.setattr(gs, "HOST", folder)
    monkeypatch.setattr(gs.check_docs, "suites", lambda: ["a"])
    for args in ([], ["--check"]):
        assert gs.main(args) == 1
        assert "test_a.c: no @brief" in capsys.readouterr().err


def test_every_suite_of_the_tree_has_a_brief():
    """The committed test files pass."""
    assert gs.main(["--check"]) == 0
