"""move_files.py: a small tree moved, proved and compared.

SPDX-License-Identifier: MIT
"""

import pathlib
import subprocess

import pytest

import module_sources
import move_files as mf

TABLE = ("# old TAB new\n"
         "shared/ui/log_a.c\tshared/ui/logs/log_a.c\n"
         "shared/ui/log_b.c\tshared/ui/logs/log_b.c\n"
         "shared/ui/log_int.h\tshared/ui/logs/log_int.h\n"
         "shared/ui/include/log.h\tshared/ui/include/logs/log.h\n"
         "firmware/io/src/la.c\tfirmware/io/src/la/la.c\n")

CODE = ('/** @file The log, drawn by shared/ui/log_b.c. */\n'
        '#include "log.h"\n#include "../../gfx/g.h"\n'
        'const char *log_a(void) { return "/* no comment */ a"; }\n')

#: Each file before the move and after it.
FILES = {
    "shared/ui/log_a.c": (
        CODE.replace("../../gfx", "../gfx"),
        CODE.replace("ui/log_b.c", "ui/logs/log_b.c")),
    "shared/ui/log_b.c": ('#include "plane/p.h"\nint b;\n',
                          '#include "../plane/p.h"\nint b;\n'),
    "shared/ui/log_int.h": ("int i;\n", "int i;\n"),
    "shared/ui/include/log.h": ("int l;\n", "int l;\n"),
    "shared/ui/plane/p.h": (
        "/* As shared/ui/log.h and include/log.h say, src/la.c too, not\n"
        " * x/src/la.c. */\n",
        "/* As shared/ui/include/logs/log.h and include/logs/log.h say, "
        "src/la/la.c too, not\n * x/src/la.c. */\n"),
    "shared/ui/stay.c": ("int s;\n", "int s;\n"),
    "shared/gfx/g.h": ("int g;\n", "int g;\n"),
    "firmware/io/src/la.c": ("int la;\n", "int la;\n"),
    "shared/ui/CMakeLists.txt": (
        "set(SRCS\n    log_a.c  # log_b.c draws\n    log_b.c stay.c\n"
        "    plane/p.c)\nset_source_files_properties(\n"
        '    "${CMAKE_CURRENT_LIST_DIR}/log_a.c" X)\n',
        "set(SRCS\n    logs/log_a.c  # logs/log_b.c draws\n"
        "    logs/log_b.c stay.c\n"
        "    plane/p.c)\nset_source_files_properties(\n"
        '    "${CMAKE_CURRENT_LIST_DIR}/logs/log_a.c" X)\n'),
    "test/host/CMakeLists.txt": (
        'set(SHARED "${CMAKE_CURRENT_SOURCE_DIR}/../../shared")\n'
        'set(UI "${SHARED}/ui")\n'
        'add_executable(a "${SHARED}/ui/log_a.c" ${UI}/log_b.c\n'
        '    "${CMAKE_CURRENT_SOURCE_DIR}/../../shared/ui/log_a.c"\n'
        '    ${OTHER}/log_a.c)\n',
        'set(SHARED "${CMAKE_CURRENT_SOURCE_DIR}/../../shared")\n'
        'set(UI "${SHARED}/ui")\n'
        'add_executable(a "${SHARED}/ui/logs/log_a.c" ${UI}/logs/log_b.c\n'
        '    "${CMAKE_CURRENT_SOURCE_DIR}/../../shared/ui/logs/log_a.c"\n'
        '    ${OTHER}/log_a.c)\n'),
    "firmware/io/cmake/la.cmake": ("add_executable(la src/la.c)\n",
                                   "add_executable(la src/la/la.c)\n"),
    "tools/t.py": (
        'UI = ROOT / "shared" / "ui"\nA = UI / "log_a.c"\n'
        'B = ROOT / "shared" / "ui" / "log_b.c"\n'
        'C = (ROOT / "shared/ui/log_int.h").read_text()\n'
        'ALL = sorted(UI.glob("*.c")) + ["shared/ui/log_?.c"]\n'
        'D = UI / name("log_a.c")\n',
        'UI = ROOT / "shared" / "ui"\nA = UI / "logs" / "log_a.c"\n'
        'B = ROOT / "shared" / "ui" / "logs" / "log_b.c"\n'
        'C = (ROOT / "shared/ui/logs/log_int.h").read_text()\n'
        'ALL = sorted(UI.glob("*.c")) + ["shared/ui/logs/log_?.c"]\n'
        'D = UI / name("log_a.c")\n'),
    "web/a.ts": ("const f = join('shared', 'ui', 'log_a.c');\n",
                 "const f = join('shared', 'ui', 'logs', 'log_a.c');\n"),
    "docs/P.md": (
        "[a](../shared/ui/log_a.c#L3), `log_a.c`, `shared/ui/{log_a,log_b}.c`,"
        " `shared/ui/*.c`,\n"
        "https://x.y/r/blob/main/shared/ui/log_a.c,\n"
        "https://x.y/r/blob/v0.24.0/shared/ui/log_a.c\n",
        "[a](../shared/ui/logs/log_a.c#L3), `log_a.c`, "
        "`shared/ui/logs/{log_a,log_b}.c`, `shared/ui/*.c`,\n"
        "https://x.y/r/blob/main/shared/ui/logs/log_a.c,\n"
        "https://x.y/r/blob/v0.24.0/shared/ui/log_a.c\n"),
    "CHANGELOG.md": ("- `shared/ui/log_a.c`\n", "- `shared/ui/log_a.c`\n"),
    "tools/doxygen/m.dox": ("/**\n * @dir shared/ui\n */\n",
                            "/**\n * @dir shared/ui\n */\n"),
}
MOVES = dict(line.split("\t") for line in TABLE.splitlines()[1:])


def git(*args):
    """Run git in the working folder."""
    return subprocess.run(["git", *args], check=True, capture_output=True,
                          text=True).stdout


@pytest.fixture
def tree(tmp_path, monkeypatch):
    """A repository with FILES before the move, and the table beside it."""
    root = tmp_path / "r"
    for name, (before, _) in FILES.items():
        path = root / name
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_text(before, encoding="utf-8")
    (root / "shot.png").write_bytes(b"\x89PNG\0shared/ui/log_a.c")
    (tmp_path / "table").write_text(TABLE, encoding="utf-8")
    monkeypatch.chdir(root)
    git("init", "-q")
    git("config", "user.email", "a@b.c")
    git("config", "user.name", "a")
    git("add", ".")
    git("commit", "-qm", "base")
    return root


def run(*args):
    """The tool with the table: its exit code."""
    return mf.main(["../table", *args])


def test_every_place_that_names_a_moved_file_follows(tree, capsys):
    """A dry run changes nothing; --apply gives each file of FILES."""
    assert run() == 0
    assert "5 files move; 9 files change" in capsys.readouterr().out
    assert git("status", "--porcelain") == ""
    assert run("--apply") == 0
    for name, (_, after) in FILES.items():
        now = tree / MOVES.get(name, name)
        assert now.read_text(encoding="utf-8") == after, name
        assert name == MOVES.get(name, name) or not (tree / name).exists()
    assert (tree / "shot.png").read_bytes().endswith(b"shared/ui/log_a.c")


def test_the_tools_own_examples_stay():
    """Its help and this file name files that are none."""
    rw = mf.Rewriter({"shared/ui/x.c": "shared/ui/a/x.c"}, {"shared/ui/x.c"})
    said = "`shared/ui/x.c`"
    assert rw.text("tools/other.py", said) == "`shared/ui/a/x.c`"
    for path in ("tools/move_files.py", "test/tools/test_move_files.py"):
        assert (mf.pathlib.Path(__file__).parents[2] / path).is_file()
        assert rw.text(path, said) == said


def test_the_check_proves_a_move(tree, capsys):
    """Before the commit and after it."""
    run("--apply")
    assert run("--check", "HEAD") == 0
    git("commit", "-qm", "move")
    assert run("--check", "HEAD~1") == 0
    assert "5 files moved, 17 files are what the table makes of HEAD~1, " \
        "0 changed by hand" in capsys.readouterr().out


@pytest.mark.parametrize("name, old, new, said", [
    ("shared/ui/logs/log_a.c", "comment */ a", "comment */ b",
     ["is not what the table makes of shared/ui/log_a.c",
      "a code token changed"]),
    ("shared/ui/logs/log_a.c", "no comment */ a", "no comment */  a",
     ["is not what the table makes of shared/ui/log_a.c",
      "a code token changed"]),
    ("shared/ui/logs/log_a.c", "The log", "A log",
     ["is not what the table makes of shared/ui/log_a.c"]),
    ("web/a.ts", "const", "let", ["is not what the table makes of web/a.ts"]),
    ("shot.png", "", "", ["a binary file changed"]),
])
def test_the_check_names_a_change(tree, capsys, name, old, new, said):
    """A token, a comment, another file and a binary one."""
    run("--apply")
    path = tree / name
    if name.endswith(".png"):
        path.write_bytes(b"\0")
    else:
        path.write_text(path.read_text().replace(old, new))
    capsys.readouterr()
    assert run("--check", "HEAD") == 1
    out = capsys.readouterr().out.splitlines()
    assert len(out) == len(said)
    assert all(s in line for s, line in zip(said, out, strict=True))


@pytest.mark.parametrize("a, b, same", [
    ('s = "A  B";', 's = "A B";', False),
    ("c = ' ';", "c = '  ';", False),
    ('s  =  "A B"; /* x */ t;', 's = "A B";\n// y\nt;', True),
    ('s = "a /* b */ c";', 's = "a /* b */  c";', False),
    ('#include "a/h.h"\n', '#include "b/h.h"\n', True),
    ('#include "a/h.h"\n', '#include "a/g.h"\n', False),
])
def test_code_holds_the_literals_word_for_word(a, b, same):
    """Hold literals word for word, and compare an include by base name."""
    assert (mf.code(a) == mf.code(b)) is same


def test_a_literal_with_two_blanks_is_held_by_the_check(tree, capsys):
    """A changed "A  B" fails with and without the list by hand."""
    run("--apply")
    hand = tree.parent / "hand"
    hand.write_text("shared/ui/logs/log_a.c | its string\n")
    log = tree / "shared/ui/logs/log_a.c"
    log.write_text(log.read_text().replace("comment */ a", "comment */  a"))
    capsys.readouterr()
    assert run("--check", "HEAD", "--hand", str(hand)) == 1
    assert "log_a.c: a code token changed" in capsys.readouterr().out


def test_a_path_over_two_lines_becomes_one(tree, capsys):
    """The count of changed lines does not need equal lengths."""
    two = tree / "tools/two.py"
    two.write_text('p = (ROOT / "shared" / "ui"\n     / "log_a.c")\nx = 1\n')
    git("add", ".")
    git("commit", "-qm", "two")
    assert run() == 0
    assert "    2  tools/two.py" in capsys.readouterr().out
    assert run("--apply") == 0
    assert two.read_text() == \
        'p = (ROOT / "shared" / "ui" / "logs" / "log_a.c")\nx = 1\n'
    assert run("--check", "HEAD") == 0


def test_a_file_nobody_named_is_found(tree, capsys):
    """New, gone, and still in its old place."""
    run("--apply")
    (tree / "new.c").write_text("int n;\n")
    git("add", "new.c")
    git("rm", "-q", "shared/ui/stay.c")
    git("mv", "shared/ui/logs/log_b.c", "shared/ui/log_b.c")
    capsys.readouterr()
    assert run("--check", "HEAD") == 1
    assert capsys.readouterr().out.splitlines() == [
        "new.c is new and not of the table",
        "shared/ui/log_b.c is new and not of the table",
        "shared/ui/logs/log_b.c is gone", "shared/ui/stay.c is gone"]


def test_a_change_by_hand_stands_on_the_list(tree, capsys):
    """Its code tokens are held all the same, and a stale entry fails."""
    run("--apply")
    hand = tree.parent / "hand"
    hand.write_text("# by hand\nweb/a.ts | the reader\n"
                    "shared/ui/logs/log_a.c | its comment\nnew.md | a page\n")
    (tree / "web/a.ts").write_text("other\n")
    (tree / "new.md").write_text("new\n")
    git("add", "new.md")
    log = tree / "shared/ui/logs/log_a.c"
    log.write_text(log.read_text().replace("The log", "A log"))
    capsys.readouterr()
    assert run("--check", "HEAD", "--hand", str(hand)) == 0
    assert "3 changed by hand: new.md, shared/ui/logs/log_a.c, web/a.ts" \
        in capsys.readouterr().out
    log.write_text(log.read_text().replace("a(void)", "c(void)"))
    assert run("--check", "HEAD", "--hand", str(hand)) == 1
    assert "log_a.c: a code token changed" in capsys.readouterr().out
    git("checkout", "web/a.ts")
    assert run("--check", "HEAD", "--hand", str(hand)) == 1
    assert "web/a.ts is on the list by hand and is what the table makes" \
        in capsys.readouterr().out


@pytest.mark.parametrize("line, said", [
    ("shared/ui/log_a.c", "not `old TAB new`"),
    ("shared/ui/stay.c\tshared/ui/x/go.c", "the name changes"),
    ("shared/ui/log_a.c\tshared/ui/x/log_a.c", "named twice"),
    ("shared/ui/none.c\tshared/ui/x/none.c", "is not in the tree"),
    ("shared/ui/CMakeLists.txt\tshared/x/CMakeLists.txt", "a CMake file"),
])
def test_a_wrong_table_ends_the_run(tree, capsys, line, said):
    """The line is named, and nothing has moved."""
    (tree.parent / "table").write_text(TABLE + line + "\n")
    with pytest.raises(SystemExit) as err:
        run("--apply")
    assert err.value.code == 2 and said in capsys.readouterr().err
    assert git("status", "--porcelain") == ""


def test_a_move_starts_from_a_commit_and_covers_no_file(tree, capsys):
    """--check compares with a commit; git mv would replace a file."""
    (tree / "web/a.ts").write_text("x\n")
    with pytest.raises(SystemExit):
        run("--apply")
    assert "the working tree has changes" in capsys.readouterr().err
    git("checkout", "web/a.ts")
    (tree / "shared/ui/logs").mkdir()
    (tree / "shared/ui/logs/log_a.c").write_text("")
    git("add", ".")
    git("commit", "-qm", "b")
    with pytest.raises(SystemExit):
        run("--apply")
    assert "shared/ui/logs/log_a.c exists" in capsys.readouterr().err


def test_what_is_left_by_hand_is_listed(tree, capsys, monkeypatch):
    """The new folder's block and rule, a flat glob, a name, a root."""
    monkeypatch.setattr(module_sources, "MOVED", {"firmware/io/src": ()})
    run("--apply")
    capsys.readouterr()
    assert run("--left") == 0
    out = capsys.readouterr().out.splitlines()
    assert out == [
        "task    tools/module_sources.py: MOVED lacks shared/ui, where 1 "
        "source file(s) stay",
        "task    tools/module_sources.py: MOVED lacks shared/ui/include, "
        "where 0 source file(s) stay",
        "task    tools/doxygen: no @dir block for firmware/io",
        "task    tools/doxygen: no @dir block for shared/ui/logs",
        "pattern docs/P.md:1: [a](../shared/ui/logs/log_a.c#L3), `log_a.c`, "
        "`shared/ui/logs/{log_a,log_b}.c`, `shared/ui/*.c`,",
        "folder  test/host/CMakeLists.txt:2: set(UI \"${SHARED}/ui\")",
        "folder  tools/t.py:1: UI = ROOT / \"shared\" / \"ui\"",
        "glob    tools/t.py:5: ALL = sorted(UI.glob(\"*.c\")) + "
        "[\"shared/ui/logs/log_?.c\"]",
        "name    tools/t.py: line 6",
        "9 to look at"]


def test_two_builds_are_compared_by_their_objects(tree, capsys):
    """The object of a moved file is found in its new folder."""
    for side, code, name in (("a", "int f(void) { return 1; }", "log_a.c.o"),
                             ("b", "int f(void) { return 1; }",
                              "logs/log_a.c.o")):
        for obj, text in ((name, code), ("stay.c.o", f"int s_{side};")):
            path = tree.parent / side / "ui.dir" / obj
            path.parent.mkdir(parents=True, exist_ok=True)
            subprocess.run(["cc", "-g", "-x", "c", "-c", "-o", path, "-"],
                           input=text, text=True, check=True)
    a, b = str(tree.parent / "a"), str(tree.parent / "b")
    assert run("--hashes", a, a + ".txt") == 0
    assert run("--objects", a + ".txt", a) == 0
    capsys.readouterr()
    assert run("--objects", a + ".txt", b) == 1
    assert capsys.readouterr().out.splitlines() == [
        "ui.dir/stay.c.o: the object differs",
        "2 objects before, 2 after, 1 differ"]
    pathlib.Path(b, "ui.dir", "stay.c.o").unlink()
    assert run("--objects", a, b) == 1
    assert "ui.dir/stay.c.o: only before" in capsys.readouterr().out
