"""check_layers.py: a module includes lower modules of its line only.

Each rule has a small tree that keeps it and a change that breaks it.

SPDX-License-Identifier: MIT
"""

import subprocess

import pytest

import check_layers as cl

LIST = """\
[code 3 | Images | Images]
firmware/panel: protocols/kst shared/ui
[code 2 | Screens | Bildschirme]
shared/ui: shared/bench
    shared/gfx
shared/log: shared/gfx
[code 1 | Models | Modelle]
shared/bench: protocols/kst
shared/gfx:
[code 0 | Wires | Leitungen]
protocols/*:
[web 1 | Page | Seite]
viewer/src: viewer/src/gen
viewer/tools: tests
[web 0 | Tables | Tabellen]
viewer/src/gen:
"""

TREE = {
    "firmware/panel/main/main.c": '#include "ui.h"\n#include "kst/kst.h"\n',
    "shared/ui/ui.c": '#include "ui.h"\n#include "ui_int.h"\n'
                      "#include <string.h>\n",
    "shared/ui/plane/plane.c": '#include "bench.h"\n\n#include "gfx.h"\n',
    "shared/ui/ui_int.h": "",
    "shared/ui/include/ui.h": "",
    "shared/log/log.c": '#include "gfx.h"\n',
    "shared/log/log.h": "",
    "shared/bench/bench.c": '/* #include "ui.h" */\n#include "kst.h"\n',
    "shared/bench/include/bench.h": "",
    "shared/gfx/include/gfx.h": "",
    "protocols/kst/include/kst/kst.h": "",
    "protocols/hitec/hitec.h": "",
    "viewer/src/main.ts": "import {\n  A,\n} from './gen/tables.ts';\n"
                          "import './style.css';\n",
    "viewer/src/gen/tables.ts": "export const A = 1;\n",
    "viewer/tools/size.ts": "import { f } from '../test/fix.ts';\n"
                            "const d = new URL('../dist/', x);\n",
    "viewer/test/fix.ts": "import '../src/main.ts';\n",
    "viewer/vite.config.ts": "import './src/main.ts';\n",
    "test/host/test_a.c": '#include "ui_int.h"\n',
}


def problems(tmp_path, change=None, text=LIST):
    """The problems of TREE with some files changed.

    Args:
        tmp_path: pytest's directory.
        change: Path to text, over TREE's; None takes the file out.
        text: The list.

    Returns:
        The sentences, those of the list itself first.
    """
    files = {p: t for p, t in {**TREE, **(change or {})}.items()
             if t is not None}
    for path, body in files.items():
        (tmp_path / path).parent.mkdir(parents=True, exist_ok=True)
        (tmp_path / path).write_text(body, encoding="utf-8")
    layers, out = cl.read_list(text)
    return out + cl.check(tmp_path, layers, sorted(files))


def test_a_tree_that_keeps_to_its_list_passes(tmp_path):
    """Lower uses, the own headers, comments, tests and libraries pass."""
    assert problems(tmp_path) == []


def test_an_upward_include_fails_with_its_way_out(tmp_path):
    """A model that includes a screen: the file, the rule, what to do."""
    out = problems(tmp_path, {
        "shared/gfx/gfx.c": '#include "gfx.h"\n\n#include "ui.h"\n'})
    assert out[0] == (
        "shared/gfx/gfx.c:3 includes ui.h of shared/ui: upward include, "
        "shared/ui (level 2) is above shared/gfx (level 1), and a module "
        "uses lower levels only. Move what shared/gfx needs down into a "
        "module both may use, or let the caller pass it in")


def test_a_sideways_include_fails(tmp_path):
    """Two modules of one level do not include each other."""
    out = problems(tmp_path, {
        "shared/ui/ui.c": '#include "log.h"\n'})
    assert len(out) == 1
    assert out[0].startswith("shared/ui/ui.c:1 includes log.h of shared/log: "
                             "sideways include, shared/log (level 2) is "
                             "beside shared/ui (level 2)")


def test_two_protocol_modules_are_beside_each_other(tmp_path):
    """A starred line is one module a folder."""
    out = problems(tmp_path, {
        "protocols/kst/kst.c": '#include "hitec.h"\n'})
    assert len(out) == 1
    assert "sideways include, protocols/hitec (level 0)" in out[0]


def test_a_lower_module_the_line_does_not_name_fails(tmp_path):
    """The way down is open, and the list says it."""
    out = problems(tmp_path, {
        "firmware/panel/main/main.c": '#include "ui.h"\n#include "kst.h"\n'
                                      '#include "gfx.h"\n'})
    assert out == [
        "firmware/panel/main/main.c:3 includes gfx.h of shared/gfx: "
        "shared/gfx is below firmware/panel, and the line of firmware/panel "
        "does not name it. When firmware/panel is meant to depend on it, add "
        "shared/gfx to that line, tools/layers.txt:2"]


def test_a_cycle_fails_with_its_path(tmp_path):
    """The two includes that close it are named."""
    out = problems(tmp_path, {
        "shared/bench/bench.c": '#include "kst.h"\n#include "ui.h"\n'})
    assert len(out) == 2
    assert out[1].startswith(
        "cycle shared/bench -> shared/ui -> shared/bench "
        "(shared/bench/bench.c:2, shared/ui/plane/plane.c:1): ")


def test_a_private_header_of_another_module_fails(tmp_path):
    """_int.h stays in its module, also for a module above it."""
    out = problems(tmp_path, {
        "firmware/panel/main/main.c": '#include "ui.h"\n#include "kst.h"\n'
                                      '#include "ui_int.h"\n'})
    assert len(out) == 1
    assert "a header named _int.h is private to its module" in out[0]


def test_a_test_seam_of_another_module_fails(tmp_path):
    """No firmware file includes one; its own module and the tests do."""
    seam = {"shared/ui/plane/plane_test.h": "",
            "shared/ui/plane/plane.c": '#include "bench.h"\n'
                                       '#include "gfx.h"\n'
                                       '#include "plane_test.h"\n',
            "test/host/test_a.c":
                '#include "../../shared/ui/plane/plane_test.h"\n'}
    assert problems(tmp_path, seam) == []
    out = problems(tmp_path, seam | {
        "firmware/panel/main/main.c": '#include "ui.h"\n#include "kst.h"\n'
                                      '#include "plane_test.h"\n'})
    assert len(out) == 1
    assert out[0].startswith("firmware/panel/main/main.c:3 includes "
                             "plane_test.h of shared/ui: ")
    assert "the seam of the host tests" in out[0]


def test_a_public_header_named_test_is_for_shared_modules_only(tmp_path):
    """servo_test.h in include/ is the servo test's interface."""
    run = {"shared/gfx/include/run_test.h": ""}
    assert problems(tmp_path, run | {
        "shared/ui/plane/plane.c": '#include "bench.h"\n#include "gfx.h"\n'
                                   '#include "run_test.h"\n'}) == []
    out = problems(tmp_path, {
        "shared/ui/include/run_test.h": "",
        "firmware/panel/main/main.c": '#include "run_test.h"\n'
                                      '#include "kst.h"\n'})
    assert len(out) == 1
    assert "no firmware includes one" in out[0]


def test_a_header_name_two_other_modules_own_fails(tmp_path):
    """The build's include path would decide; an own header is the own."""
    out = problems(tmp_path, {
        "shared/bench/include/gfx.h": ""})
    assert len(out) == 2
    assert all("shared/bench and shared/gfx each have a header of that name"
               in p for p in out)
    assert not any(p.startswith("shared/bench/") for p in out)


def test_a_source_in_no_module_fails(tmp_path):
    """A new folder needs its line."""
    out = problems(tmp_path, {"shared/new/new.c": ""})
    assert out == ["shared/new/new.c is in no module of tools/layers.txt: "
                   "give its folder a line on the level above the modules it "
                   "uses"]


def test_a_use_no_include_needs_fails(tmp_path):
    """The list is the graph, not a permission left over."""
    out = problems(tmp_path, {"shared/log/log.c": ""})
    assert out == ["tools/layers.txt:6: shared/log includes nothing of "
                   "shared/gfx: take the name out"]


def test_a_module_without_a_source_fails(tmp_path):
    """A line outlives its folder."""
    out = problems(tmp_path, {"shared/log/log.c": None,
                              "shared/log/log.h": None})
    assert out == ["tools/layers.txt:6: shared/log holds no source: take the "
                   "line out"]


@pytest.mark.parametrize("code", [
    "import type { M } from '../main.ts';", "export * from '../main.ts';",
    "const m = await import('../main.ts');", "import '../main.ts';",
    "import {\n  a,\n  b,\n} from '../main.ts';",
])
def test_an_upward_import_of_a_page_fails(tmp_path, code):
    """Every form of a relative import is read."""
    out = problems(tmp_path, {"viewer/src/gen/tables.ts": code + "\n"})
    line = code.count("\n") + 1
    assert out[0].startswith(f"viewer/src/gen/tables.ts:{line} includes "
                             "../main.ts of viewer/src: upward include")
    assert out[1].startswith("cycle viewer/src -> viewer/src/gen -> ")


def test_a_page_that_imports_a_test_fails(tmp_path):
    """Only a line with `tests` may."""
    out = problems(tmp_path, {
        "viewer/src/gen/tables.ts": "import '../../test/fix.ts';\n"})
    assert out == ["viewer/src/gen/tables.ts:1 includes ../../test/fix.ts of "
                   "tests: the product uses no test code. Move it out of "
                   "there"]


def test_code_and_web_do_not_use_each_other(tmp_path):
    """The two stacks have no include between them."""
    out = problems(tmp_path, {
        "viewer/src/gen/tables.ts": "import '../../../shared/ui/ui.c';\n"})
    assert out[0].endswith("the web and the code do not use each other")


@pytest.mark.parametrize("old, new, said", [
    ("shared/bench: protocols/kst", "shared/bench: shared/ui",
     "tools/layers.txt:8: shared/bench uses shared/ui, which is not on a "
     "lower level of its stack"),
    ("shared/log: shared/gfx", "shared/log: shared/ui",
     "tools/layers.txt:6: shared/log uses shared/ui, which is not on a lower "
     "level of its stack"),
    ("shared/log: shared/gfx", "shared/log: shared/gone",
     "tools/layers.txt:6: shared/log uses shared/gone, which has no line"),
    ("shared/log: shared/gfx", "shared/log: shared/gfx shared/gfx",
     "tools/layers.txt:6: shared/log names shared/gfx twice"),
    ("shared/gfx:\n", "shared/gfx:\nshared/ui:\n",
     "tools/layers.txt:10: shared/ui has two lines: keep one"),
    ("[code 1 |", "[code 0 |",
     "tools/layers.txt:7: level code 0 stands below code 2: the levels go "
     "down by 1"),
    ("shared/gfx:\n", "shared/gfx\n",
     "tools/layers.txt:9: neither a level `[stack 3 | English | German]` nor "
     "a module `folder: used used`: shared/gfx"),
])
def test_a_wrong_list_fails(old, new, said):
    """An edge that the levels forbid cannot be written down."""
    assert LIST.count(old) == 1
    assert said in cl.read_list(LIST.replace(old, new))[1]


def test_the_tables_are_compared_and_written(tmp_path):
    """A stale table fails, --update writes it, a page without marks fails."""
    layers = cl.read_list(LIST)[0]
    (tmp_path / "docs").mkdir()
    for page in cl.DOCS.values():
        (tmp_path / page).write_text(f"a\n{cl.START}\nold\n{cl.END}\nb\n",
                                     encoding="utf-8")
    assert len(cl.pages(tmp_path, layers, False)) == 2
    assert cl.pages(tmp_path, layers, True) == []
    assert cl.pages(tmp_path, layers, False) == []
    german = (tmp_path / cl.DOCS["de"]).read_text(encoding="utf-8")
    assert "| code 2 | Bildschirme | `shared/ui` · `shared/log` |" in german
    assert german.startswith("a\n") and german.endswith("\nb\n")
    (tmp_path / cl.DOCS["en"]).write_text("no marks", encoding="utf-8")
    assert len(cl.pages(tmp_path, layers, False)) == 1


def test_a_new_file_is_read_before_it_is_added(tmp_path):
    """An untracked source counts, an ignored and a deleted one do not."""
    subprocess.run(["git", "init", "-q"], cwd=tmp_path, check=True)
    (tmp_path / ".gitignore").write_text("build/\n", encoding="utf-8")
    (tmp_path / "build").mkdir()
    (tmp_path / "build" / "x.c").write_text("", encoding="utf-8")
    (tmp_path / "gone.c").write_text("", encoding="utf-8")
    subprocess.run(["git", "add", "gone.c"], cwd=tmp_path, check=True)
    (tmp_path / "gone.c").unlink()
    (tmp_path / "new.c").write_text("", encoding="utf-8")
    assert cl.tree_files(tmp_path) == [".gitignore", "new.c"]


def test_the_tree_keeps_to_its_list(capsys):
    """Today's graph passes and the tables are current."""
    assert cl.main(["--check"]) == 0, capsys.readouterr().out
