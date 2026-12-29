"""doc_gaps.py: the comment gaps Doxygen does not report.

SPDX-License-Identifier: MIT
"""

import subprocess

import pytest

import doc_check as dc
import doc_gaps as dg

BLOCK = "/**\n * @file\n * @brief x\n */\n"
HELPER = BLOCK + "/** @brief Double. */\nstatic int twice(int a)\n{\n}\n"
# Doxygen's two warnings about HELPER's function.
LOG = ("{0}/src/a.c:5: warning: parameters of member twice are not "
       "documented\n"
       "{0}/src/a.c:5: warning: return type of member twice is not "
       "documented\n")


@pytest.mark.parametrize("body, expected", [
    ("A, B = 2,", [("A", False), ("B", False)]),
    ("A, /**< a */ B", [("A", True), ("B", False)]),
    ("/** @brief a */ A, B", [("A", True), ("B", False)]),
    ("/** @name g @{ */ A,", [("A", False)]),
    ("A, /* plain */ B /**< b */", [("A", False), ("B", True)]),
    ("A = F(1, 2), B = (3), /**< b */", [("A", False), ("B", True)]),
    ("X(ONE) A,", [("A", False)]),
    ("X(ONE, 1), A,", [("A", False)]),
    ("/** t */\n#define X(a) a,\n#include \"t.def\"\n A", [("A", False)]),
    ("A = 'x', /* } */ B = sizeof(\"},\"),", [("A", False), ("B", False)])])
def test_the_enumerators_and_their_texts(body, expected):
    """A text stands above an entry or behind its comma."""
    found = dg.enumerators(f"int a;\ntypedef enum {{ {body} }} t;\n")
    assert [(n, d) for _, n, d in found] == expected


def test_an_enumerator_has_its_line():
    """Two enums, one of them in a function."""
    text = "enum a { A,\n B };\nvoid f(void)\n{\n  enum { C } x = C;\n}\n"
    assert [(r[0], r[1]) for r in dg.enumerators(text)] == [
        (1, "A"), (2, "B"), (5, "C")]


def make_repo(tmp_path, source, names=""):
    """Write a scratch repository of one C file and a log about it.

    Args:
        tmp_path: The directory to make it in.
        source: The text of src/a.c.
        names: The text of the list of names.

    Returns:
        The root, and the arguments that make doc_check.py read the log.
    """
    root = tmp_path / "repo"
    (root / "src").mkdir(parents=True)
    (root / "tools").mkdir()
    (root / "Doxyfile").write_text(
        "INPUT = src\nFILE_PATTERNS = *.c *.h\nRECURSIVE = YES\n",
        encoding="utf-8")
    (root / "src" / "a.c").write_text(source, encoding="utf-8")
    if names:
        (root / dg.NAMES_PATH).write_text(names, encoding="utf-8")
    subprocess.run(["git", "init", "-q", str(root)], check=True)
    log = tmp_path / "log"
    log.write_text(LOG.format(root) if "twice" in source else "",
                   encoding="utf-8")
    return root, ["--root", str(root), "--log", str(log)]


def counts(root):
    """Read the lines of the baseline of a scratch repository.

    Args:
        root: The repository root.

    Returns:
        The lines without the comment at the top.
    """
    text = (root / dg.BASELINE_PATH).read_text(encoding="utf-8")
    return [ln for ln in text.splitlines() if not ln.startswith("#")]


def test_the_first_update_takes_every_kind(tmp_path, capsys):
    """One gap of each kind, then the check passes."""
    source = HELPER + "/** no brief */\nint x;\nenum { A, B, };\n"
    root, args = make_repo(tmp_path, source)
    assert dc.main(["--check", *args]) == 1
    out = capsys.readouterr().out
    assert "src/a.c: 2 enumerator gap(s), the baseline has 0" in out
    assert "src/a.c:11: enumerator B" in out
    assert dc.main(["--update", *args]) == 0
    assert counts(root) == [
        "src/a.c\tbrief\t1", "src/a.c\tenumerator\t2", "src/a.c\tparam\t1",
        "src/a.c\treturn\t1"]
    assert dc.main(["--check", *args]) == 0


def test_the_baseline_falls_and_rises_by_name_only(tmp_path, capsys):
    """--update never takes a new gap unless its file is named."""
    root, args = make_repo(tmp_path, BLOCK + "enum { A, B };\n")
    path = root / "src" / "a.c"
    dc.main(["--update", *args])
    path.write_text(BLOCK + "enum { A, B /**< b */ };\n", encoding="utf-8")
    capsys.readouterr()
    assert dc.main(["--check", *args]) == 0
    assert "1 gap(s) fewer than the baseline" in capsys.readouterr().out
    dc.main(["--update", *args])
    assert counts(root) == ["src/a.c\tenumerator\t1"]
    path.write_text(BLOCK + "enum { A, B, C };\n", encoding="utf-8")
    dc.main(["--update", *args])
    assert counts(root) == ["src/a.c\tenumerator\t1"]
    assert dc.main(["--check", *args]) == 1
    dc.main(["--update", "src/a.c", *args])
    assert counts(root) == ["src/a.c\tenumerator\t3"]


def test_a_listed_name_is_no_gap_and_an_idle_line_fails(tmp_path, capsys):
    """The list excuses names by file and pattern."""
    names = "# x\nsrc/*\t*_COUNT\tthe count\n"
    _, args = make_repo(tmp_path / "a", BLOCK + "enum { A_COUNT };\n", names)
    assert dc.main(["--check", *args]) == 0
    _, args = make_repo(tmp_path / "b", BLOCK, names)
    capsys.readouterr()
    assert dc.main(["--check", *args]) == 1
    assert "doc_gaps_names.txt:2: src/* *_COUNT excuses no" \
        in capsys.readouterr().out


def test_a_line_without_a_reason_is_refused(tmp_path):
    """A file, a name and a reason, or no line."""
    root, _ = make_repo(tmp_path, BLOCK, "src/*\tA\n")
    with pytest.raises(ValueError, match="not a file, a name and a reason"):
        dg.read_names(root)


# Folders without a known gap.
EMPTY = ("protocols/", "firmware/iomcu/", "firmware/panel/",
         "shared/artwork/",
         "shared/bench/", "shared/can/", "shared/dial/", "shared/files/",
         "shared/fwupdate/", "shared/gfx/", "shared/la_sr/",
         "shared/ledstrip/", "shared/link/", "shared/logfile/",
         "shared/outputs/", "shared/rsn9/", "shared/rxbus/",
         "shared/safety/", "shared/scanner/", "shared/sense/",
         "shared/servo/", "shared/settings/", "shared/touch/",
         "shared/webaccess/")


def test_the_finished_folders_stay_empty():
    """The folders of EMPTY have no known gap of the first four kinds.

    The limits of doc_forms.py (long_brief, type_param, same_field) hold old
    findings in these folders too, and only fall.
    """
    assert [f for f, kind in dg.read_baseline(dc.REPO)
            if f.startswith(EMPTY) and kind in dg.KINDS[:4]] == []


def test_the_limits_of_doc_forms_are_gaps_of_their_own_kind(tmp_path, capsys):
    """A long brief, a type-only param and a field said again are counted."""
    long = " ".join(["word"] * 41)
    source = (f"/**\n * @brief {long}\n * @param p The bytes.\n */\n"
              + "".join(f"int f{i}; /**< same */\n" for i in range(5)))
    root, args = make_repo(tmp_path, source)
    assert dc.main(["--update", *args]) == 0
    assert dc.main(["--update", *args]) == 0
    assert counts(root) == [
        "src/a.c\tlong_brief\t1", "src/a.c\tsame_field\t2",
        "src/a.c\ttype_param\t1"]
    assert dc.main(["--check", *args]) == 0
    (root / "src" / "a.c").write_text(source + "int g; /**< same */\n",
                                      encoding="utf-8")
    capsys.readouterr()
    assert dc.main(["--check", *args]) == 1
    assert "src/a.c: 3 same_field gap(s), the baseline has 2" \
        in capsys.readouterr().out


def test_a_kind_new_to_the_baseline_is_taken_by_name_only(tmp_path):
    """--update alone leaves a new kind at zero; --take takes today's gaps."""
    root, args = make_repo(tmp_path, BLOCK + "enum { A };\n")
    assert dc.main(["--update", *args]) == 0
    long = " ".join(["word"] * 41)
    (root / "src" / "a.c").write_text(
        BLOCK + f"enum {{ A }};\n/** @brief {long} */\nint x;\n",
        encoding="utf-8")
    assert dc.main(["--update", *args]) == 0
    assert counts(root) == ["src/a.c\tenumerator\t1"]
    assert dc.main(["--update", "--take", "long_brief", *args]) == 0
    assert counts(root) == ["src/a.c\tenumerator\t1", "src/a.c\tlong_brief\t1"]
