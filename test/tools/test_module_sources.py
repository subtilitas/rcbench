"""module_sources.py: a module's CMakeLists.txt is the one list of its files.

SPDX-License-Identifier: MIT
"""

import pytest

import module_sources as ms


def tree(root, files):
    """Writes files under a root and returns it."""
    for path, text in files.items():
        (root / path).parent.mkdir(parents=True, exist_ok=True)
        (root / path).write_text(text, encoding="utf-8")
    return root


GOOD = {
    "shared/ui/CMakeLists.txt": "# old.c\nset(SRCS\n    a.c  # b_old.c\n"
                                "    plane/p.c\n)\n"
                                'target_x("../gfx/g.c" ${V}/v.c)\n',
    "shared/ui/a.c": "", "shared/ui/plane/p.c": "",
    "shared/gfx/CMakeLists.txt": "add_library(g STATIC g.c)\n",
    "shared/gfx/g.c": "",
    "shared/ncore/CMakeLists.txt": 'include("${CMAKE_X}/led.cmake")\n',
    "shared/ncore/led.cmake": "list(APPEND S led.c)\n",
    "shared/ncore/led.c": "",
    "shared/head/CMakeLists.txt": "add_library(h INTERFACE)\n",
    "protocols/kst/CMakeLists.txt": "set(SRCS k-w.c)\n",
    "protocols/kst/k-w.c": "",
    "protocols/kst/rp2350/CMakeLists.txt":
        'target_sources(k INTERFACE "${CMAKE_CURRENT_LIST_DIR}/pin.c")\n',
    "protocols/kst/rp2350/pin.c": "",
    "protocols/printers/x.prn": "",
}


def test_the_files_come_in_the_order_of_the_list(tmp_path):
    """Comments, other folders and variables are no files of the module."""
    root = tree(tmp_path, GOOD)
    assert ms.problems(root) == []
    assert ms.sources("shared/ui", root) == ["shared/ui/a.c",
                                             "shared/ui/plane/p.c"]
    assert ms.sources("shared/ncore", root) == ["shared/ncore/led.c"]
    assert ms.sources("shared/head", root) == []
    assert ms.sources("protocols/kst", root) == [
        "protocols/kst/k-w.c", "protocols/kst/rp2350/pin.c"]


def test_the_host_compiles_no_pin_driver(tmp_path):
    """The host's files are every module's but those of rp2350/."""
    root = tree(tmp_path, GOOD)
    assert ms.host_sources(root) == [
        "shared/gfx/g.c", "shared/ncore/led.c", "shared/ui/a.c",
        "shared/ui/plane/p.c", "protocols/kst/k-w.c"]


@pytest.mark.parametrize("path", ["shared/ui/new.c", "shared/ui/plane/new.c",
                                  "shared/ui/deep/er/new.c"])
def test_a_file_in_no_list_fails_at_any_depth(tmp_path, path):
    """The sentence names the entry and where it goes."""
    root = tree(tmp_path, {**GOOD, path: ""})
    name = path.removeprefix("shared/ui/")
    assert ms.problems(root) == [
        f"{path} is in no CMake file of shared/ui, so no build compiles it: "
        f"add {name} to shared/ui/CMakeLists.txt"]


def test_a_name_without_a_file_fails(tmp_path):
    """A file taken away leaves its name."""
    root = tree(tmp_path, GOOD)
    (root / "shared/ui/plane/p.c").unlink()
    assert ms.problems(root) == [
        "shared/ui/CMakeLists.txt names plane/p.c, and there is no such "
        "file: correct the name or take it out"]


def test_a_name_twice_in_one_list_fails(tmp_path):
    """Two branches that add one file; two lists may name it."""
    root = tree(tmp_path, {
        **GOOD, "shared/gfx/CMakeLists.txt": "set(A g.c)\nset(B g.c)\n"})
    assert ms.problems(root) == []
    tree(root, {"shared/gfx/CMakeLists.txt": "set(A g.c\n    g.c)\n"})
    assert ms.problems(root) == ["shared/gfx/CMakeLists.txt names g.c twice "
                                 "in one list: take one out"]


def test_two_files_of_one_name_fail(tmp_path):
    """The coverage counters are found by the name."""
    root = tree(tmp_path, {
        **GOOD, "shared/gfx/a.c": "",
        "shared/gfx/CMakeLists.txt": "set(A g.c a.c)\n"})
    out = ms.problems(root)
    assert len(out) == 1
    assert out[0].startswith("shared/ui/a.c and shared/gfx/a.c have one name")


def test_a_list_it_cannot_read_ends_the_run(tmp_path):
    """An empty answer for a folder with C files would hide them all."""
    root = tree(tmp_path, {**GOOD, "shared/ui/CMakeLists.txt": "glob()\n"})
    with pytest.raises(SystemExit, match="names none of the C files"):
        ms.sources("shared/ui", root)
    with pytest.raises(SystemExit, match="is no module"):
        ms.sources("shared/none", root)


def test_a_file_a_check_skips_is_named(tmp_path):
    """A flat glob over a module with a subfolder."""
    root = tree(tmp_path, GOOD)
    ui = root / "shared/ui"
    assert ms.unread("shared/ui", list(ui.rglob("*.c")), root) == []
    assert ms.unread("shared/ui", list(ui.glob("*.c")), root) == [
        "shared/ui/plane/p.c is built and was not read by this check"]


def test_the_tree_has_every_file_in_its_list():
    """No C file of shared/ and protocols/ is in no list."""
    assert ms.problems() == []
    assert len(ms.host_sources()) > 500
