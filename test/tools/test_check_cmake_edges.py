"""check_cmake_edges.py: a CMake file names what its module includes.

Each rule has a small tree that keeps it and a change that breaks it.

SPDX-License-Identifier: MIT
"""

import pytest

import check_cmake_edges as ce
import check_layers

LIST = """\
[code 2 | Images | Images]
firmware/iomcu: protocols/kst shared/bench
firmware/panel: shared/bench shared/ui
[code 1 | Screens | Bildschirme]
shared/ui: shared/bench shared/gfx
[code 0 | Models | Modelle]
shared/bench:
shared/gfx:
protocols/*:
"""

MODULE = """\
set(SRCS {src})
if(ESP_PLATFORM)
    idf_component_register(SRCS ${{SRCS}} INCLUDE_DIRS include {esp})
else()
    add_library(rcbench_{name} STATIC ${{SRCS}} {extra})
    target_include_directories(rcbench_{name} PUBLIC include)
    target_link_libraries(rcbench_{name} PUBLIC m {lib})
endif()
"""


def module(name, src, esp="", lib="", extra=""):
    """The CMakeLists.txt of a module with both branches."""
    return MODULE.format(name=name, src=src, esp=esp, lib=lib, extra=extra)


TREE = {
    "shared/ui/CMakeLists.txt": module(
        "ui", "ui.c", "REQUIRES gfx PRIV_REQUIRES bench",
        "rcbench_gfx PRIVATE rcbench_bench"),
    "shared/ui/ui.c": '#include "ui.h"\n#include "bench.h"\n',
    "shared/ui/include/ui.h": '#include "gfx.h"\n',
    "shared/bench/CMakeLists.txt": module("bench", "bench.c"),
    "shared/bench/bench.c": "",
    "shared/bench/hinge.c": "",
    "shared/bench/include/bench.h": "",
    "shared/gfx/CMakeLists.txt": module("gfx", "gfx.c"),
    "shared/gfx/gfx.c": "",
    "shared/gfx/include/gfx.h": "",
    "protocols/kst/CMakeLists.txt": module("kst", "kst.c"),
    "protocols/kst/kst.c": "",
    "protocols/kst/include/kst.h": "",
    "protocols/kst/rp2350/CMakeLists.txt":
        "add_library(rcbench_kst_rp2350 INTERFACE)\n",
    "protocols/kst/rp2350/pin.h": "",
    "firmware/iomcu/CMakeLists.txt":
        'add_subdirectory("${CMAKE_CURRENT_LIST_DIR}/../../shared/gfx")\n'
        "add_executable(rcbench-iomcu src/main.c)\n"
        "target_include_directories(rcbench-iomcu PRIVATE\n"
        '    "${CMAKE_CURRENT_LIST_DIR}/../../shared/bench/include")\n'
        "target_link_libraries(rcbench-iomcu pico_stdlib rcbench_kst_rp2350)"
        "\n",
    "firmware/iomcu/src/main.c": '#include "pin.h"\n#include "bench.h"\n',
    "firmware/panel/main/CMakeLists.txt":
        "set(REQS bt)\nif(CONFIG_X)\n    list(APPEND REQS ui)\nendif()\n"
        "idf_component_register(SRCS main.c PRIV_REQUIRES ${REQS})\n",
    "firmware/panel/main/main.c": '#include "ui.h"\n#include "bench.h"\n',
    "firmware/panel/parts/math/CMakeLists.txt":
        'set(BENCH "${CMAKE_CURRENT_LIST_DIR}/../../../../shared/bench")\n'
        'idf_component_register(SRCS "${BENCH}/hinge.c"\n'
        '    EMBED_TXTFILES "../../../../shared/gfx/key.pem")\n',
}


def problems(tmp_path, change=None, exceptions=None):
    """The problems of TREE with some files changed.

    Args:
        tmp_path: pytest's directory.
        change: Path to text, over TREE's.
        exceptions: EXCEPTIONS for the run.

    Returns:
        The sentences.
    """
    files = {**TREE, **(change or {})}
    for path, text in files.items():
        (tmp_path / path).parent.mkdir(parents=True, exist_ok=True)
        (tmp_path / path).write_text(text, encoding="utf-8")
    layers, wrong = check_layers.read_list(LIST)
    assert wrong == []
    return ce.check(tmp_path, sorted(files), layers, exceptions or {})


def test_a_tree_that_names_what_it_includes_passes(tmp_path):
    """Requirements, libraries, include folders, variables and sources."""
    assert problems(tmp_path) == []


def test_the_header_folders_of_a_module_name_it(tmp_path):
    """rcbench_header_dirs() reads them from the tree."""
    path = "firmware/iomcu/CMakeLists.txt"
    folder = '"${CMAKE_CURRENT_LIST_DIR}/../../shared/bench/include"'
    text = TREE[path].replace(folder, "${DIRS}")
    assert text != TREE[path]
    assert problems(tmp_path, {
        path: f"rcbench_header_dirs(DIRS {folder})\n{text}"}) == []
    [out] = problems(tmp_path, {path: text})
    assert "does not name shared/bench" in out


def test_an_included_module_not_named_fails_in_its_branch(tmp_path):
    """The plain branch names it, the ESP-IDF one does not."""
    out = problems(tmp_path, {"shared/ui/CMakeLists.txt": module(
        "ui", "ui.c", "REQUIRES gfx", "rcbench_gfx PRIVATE rcbench_bench")})
    assert out == ["shared/ui (ESP-IDF): shared/ui/ui.c:2 includes bench.h, "
                   "and the CMake file does not name shared/bench: add it to "
                   "the requirements"]
    out = problems(tmp_path, {"shared/ui/CMakeLists.txt": module(
        "ui", "ui.c", "REQUIRES gfx PRIV_REQUIRES bench", "rcbench_gfx")})
    assert len(out) == 1
    assert out[0].startswith("shared/ui (plain CMake): shared/ui/ui.c:2 ")


def test_a_named_module_nothing_includes_fails(tmp_path):
    """A requirement left over, in either branch."""
    out = problems(tmp_path, {"shared/gfx/CMakeLists.txt": module(
        "gfx", "gfx.c", "REQUIRES kst")})
    assert out == ["shared/gfx (ESP-IDF): the CMake file names protocols/kst, "
                   "and nothing built there includes a header of it: take it "
                   "out"]
    out = problems(tmp_path, {"shared/gfx/CMakeLists.txt": module(
        "gfx", "gfx.c", lib="rcbench_kst")})
    assert [o[:26] for o in out] == ["shared/gfx (plain CMake): "]


@pytest.mark.parametrize("esp, lib, branch", [
    ("PRIV_REQUIRES bench gfx", "rcbench_gfx PRIVATE rcbench_bench",
     "ESP-IDF"),
    ("REQUIRES gfx PRIV_REQUIRES bench", "PRIVATE rcbench_gfx rcbench_bench",
     "plain CMake"),
])
def test_what_a_public_header_includes_is_named_for_its_users(
        tmp_path, esp, lib, branch):
    """ui.h includes gfx.h, so every user of ui needs gfx."""
    out = problems(tmp_path, {"shared/ui/CMakeLists.txt": module(
        "ui", "ui.c", esp, lib)})
    assert len(out) == 1
    assert out[0].startswith(f"shared/ui ({branch}): shared/ui/include/ui.h:1 "
                             "includes gfx.h for every user")


def test_a_file_one_branch_builds_counts_there_alone(tmp_path):
    """The host's extra file and its header ask nothing of ESP-IDF."""
    change = {
        "shared/bench/host.c": '#include "host.h"\n',
        "shared/bench/include/host.h": '#include "kst.h"\n',
        "shared/bench/CMakeLists.txt": module(
            "bench", "bench.c", lib="rcbench_kst", extra="host.c")}
    assert problems(tmp_path, change) == []
    change["shared/bench/CMakeLists.txt"] = module(
        "bench", "bench.c host.c", lib="rcbench_kst")
    out = problems(tmp_path, change)
    assert len(out) == 1 and out[0].startswith("shared/bench (ESP-IDF): ")


def test_a_source_of_another_module_names_it(tmp_path):
    """Compiling shared/gfx's file without an include of it is an edge."""
    out = problems(tmp_path, {
        "firmware/panel/parts/more/CMakeLists.txt":
            'idf_component_register(SRCS "../../../../shared/gfx/gfx.c")\n'})
    assert out == ["firmware/panel (ESP-IDF): the CMake file names "
                   "shared/gfx, and nothing built there includes a header of "
                   "it: take it out"]


def test_an_exception_holds_and_a_stale_one_fails(tmp_path):
    """The reason stays only as long as the difference."""
    change = {"shared/gfx/CMakeLists.txt": module(
        "gfx", "gfx.c", "REQUIRES kst")}
    key = ("shared/gfx", ce.ESP, "protocols/kst")
    assert problems(tmp_path, change, {key: "why"}) == []
    change["shared/gfx/CMakeLists.txt"] = module("gfx", "gfx.c")
    out = problems(tmp_path, change, {key: "why"})
    assert len(out) == 1 and "no longer applies" in out[0]


def test_the_reader_keeps_the_branches_apart():
    """Nested conditions, NOT, quotes and brackets."""
    text = ('if(NOT ESP_PLATFORM)\n  a(1 "x) (y" z)\nelse()\n  if(Y)\n'
            "    b((2) 3)\n  else()\n    c()\n  endif()\nendif()\nd() # e()\n")
    got = [(c.name, c.words, c.branch) for c in ce.commands(text, "f")]
    assert got == [("a", ["1", "x) (y", "z"], ce.LIB),
                   ("b", ["2", "3"], ce.ESP), ("c", [], ce.ESP),
                   ("d", [], None)]


def test_the_tree_names_what_it_includes(capsys):
    """Today's CMake files pass, and every exception has its reason."""
    assert ce.main(["--check"]) == 0, capsys.readouterr().out
    assert all(why.strip() for why in ce.EXCEPTIONS.values())
