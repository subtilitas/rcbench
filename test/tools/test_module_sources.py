"""module_sources.py: a module's CMakeLists.txt is the one list of its files.

SPDX-License-Identifier: MIT
"""

import subprocess

import pytest

import module_sources as ms
from conftest import REPO, skip_or_fail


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


@pytest.fixture(autouse=True)
def nothing_moved(monkeypatch, request):
    """The small trees have files in the old places of the real one."""
    if request.node.name != "test_the_tree_has_every_file_in_its_list":
        monkeypatch.setattr(ms, "MOVED", {})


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


HEADERS = {
    "m/a.h": "", "m/z.c": "", "m/log/b_int.h": "", "m/log/deep/c.h": "",
    "m/art/d.def": "", "m/empty/e.c": "", "m/include/m.h": "",
    "m/include/log/l.h": "", "m/include/log/k.h": "",
    "m/log/include/n.h": "", "none/x.c": "",
}


@pytest.mark.parametrize("folder, dirs", [
    ("m", ["m", "m/art", "m/log", "m/log/deep", "m/log/include"]),
    ("m/include", ["m/include", "m/include/log"]),
    ("none", ["none"])])
def test_the_build_and_the_tools_read_the_same_header_folders(
        tmp_path, folder, dirs):
    """header_dirs() and rcbench_header_dirs() give one list."""
    root = tree(tmp_path, HEADERS)
    assert ms.header_dirs(folder, root) == dirs
    script = tmp_path / "s.cmake"
    script.write_text(f'include("{REPO}/shared/header_dirs.cmake")\n'
                      f'rcbench_header_dirs(OUT "{root}/none/../{folder}")\n'
                      'message("${OUT}")\n')
    try:
        out = subprocess.run(["cmake", "-P", script], check=True, text=True,
                             capture_output=True).stderr
    except FileNotFoundError:
        skip_or_fail("cmake is not on the PATH")
    assert out.strip().split(";") == [f"{root}/{d}" for d in dirs]


def test_a_flat_module_shows_no_private_header(tmp_path):
    """Two modules can have a private header of one name."""
    root = tree(tmp_path, HEADERS)
    assert ms.private_dirs("m/art", root) == []
    assert ms.private_dirs("m/log", root) == ["m/log", "m/log/deep"]


def test_a_file_in_the_old_place_is_named(tmp_path):
    """Once the files of a folder lie in subfolders, a new one does too."""
    root = tree(tmp_path, {
        **GOOD, "shared/ui/new_int.h": "", "shared/ui/README.md": "",
        "shared/ui/logs/l.c": "", "shared/ui/include/u.h": ""})
    assert ms.old_places(root, {}) == []
    assert ms.old_places(root, {"shared/ui": ("a.c",)}) == [
        "shared/ui/new_int.h lies in shared/ui itself, whose files lie in "
        "its subfolders: git mv it to one of logs, plane"]
    assert ms.old_places(root, {"shared/ui": ("new_int.h", "gone.c")}) == [
        "shared/ui/a.c lies in shared/ui itself, whose files lie in its "
        "subfolders: git mv it to one of logs, plane and its entry in the "
        "CMake file with it",
        "tools/module_sources.py: MOVED names shared/ui/gone.c, and there "
        "is no such file"]


def test_the_check_holds_the_old_places(tmp_path, monkeypatch):
    """problems() reads MOVED."""
    root = tree(tmp_path, GOOD)
    monkeypatch.setattr(ms, "MOVED", {"shared/ui": ()})
    [said] = ms.problems(root)
    assert said.startswith("shared/ui/a.c lies in shared/ui itself")


def test_a_file_the_tests_alone_link_is_named(tmp_path):
    """A call, a table and a macro reach a file; a declaration does not."""
    root = tree(tmp_path, {
        "firmware/panel/main.c": '#include "a.h"\nvoid m(void)\n{\n'
                                 "    a_go(); /* sim_go() */\n}\n",
        "shared/a/CMakeLists.txt": "set(SRCS a.c b.c c.c d.c sim.c sim2.c)\n",
        "shared/a/include/a.h": "void a_go(void);\nvoid sim_go(void);\n"
                                "#define A_D() d_go()\n"
                                "static inline int a_c(void)\n{\n"
                                "    return c_go(1);\n}\n",
        "shared/a/a.c": "void a_go(void)\n{\n    use(k_b);\n}\n",
        "shared/a/b.c": "const int k_b[2] = { 1, 2 };\n",
        "shared/a/c.c": "int c_go(int a)\n{\n    return a;\n}\n",
        "shared/a/d.c": "void d_go(void)\n{\n}\n",
        "shared/a/sim.c": "void sim_go(void)\n{\n}\n"
                          "static void use(void)\n{\n}\n",
        "shared/a/sim2.c": "void sim2_go(void)\n{\n    sim_go();\n}\n",
        "protocols/p/CMakeLists.txt": "set(SRCS p.c)\n",
        "protocols/p/p.c": "void p_go(void)\n{\n}\n"})
    assert [line.split()[0] for line in ms.unreached(root)] == [
        "shared/a/sim.c", "shared/a/sim2.c"]


def test_the_tree_has_every_file_in_its_list():
    """No C file of shared/ and protocols/ is in no list."""
    assert ms.problems() == []
    assert ms.unreached() == []
    assert len(ms.host_sources()) > 500
