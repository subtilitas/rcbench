"""check_comment_refs.py: a comment that names a thing that is gone.

SPDX-License-Identifier: MIT
"""

import subprocess

import pytest

import check_comment_refs as ccr


def make_tree(tmp_path, files):
    """Write a scratch repository.

    Args:
        tmp_path: The directory to make it in.
        files: Paths mapped to their text.

    Returns:
        The repository root; its files are tracked.
    """
    root = tmp_path / "repo"
    for name, text in files.items():
        path = root / name
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_text(text, encoding="utf-8")
    subprocess.run(["git", "init", "-q", str(root)], check=True)
    subprocess.run(["git", "add", "-A"], cwd=root, check=True)
    return root


def dead(tmp_path, files):
    """List the dead references of a scratch repository.

    Args:
        tmp_path: The directory to make it in.
        files: Paths mapped to their text.

    Returns:
        (path, name, kind) of each dead reference.
    """
    return [(p, n, k) for p, _, n, k in ccr.check(make_tree(tmp_path, files))]


# Three definitions give the prefix `sbus_` to the tree.
SBUS = ("int sbus_a(void);\nint sbus_b(void);\nint sbus_c(void);\n"
        "typedef struct { int x; } sbus_state_t;\n")


def test_a_function_that_is_gone_is_dead(tmp_path):
    """The review's `sbus_publish()`: a call with the tree's own prefix."""
    files = {"shared/sbus/sbus.h": SBUS,
             "firmware/panel/main/panel_sbus.c":
             "/* The counts go to the screen through sbus_publish(). */\n"}
    assert dead(tmp_path, files) == [
        ("firmware/panel/main/panel_sbus.c", "sbus_publish", "function")]


def test_a_function_that_exists_resolves(tmp_path):
    """A call to a function, a macro or a variable of the code is alive."""
    files = {"shared/sbus/sbus.h": SBUS,
             "shared/sbus/use.c":
             "/* sbus_a() and sbus_b() and sbus_state_t. */\n"}
    assert dead(tmp_path, files) == []


def test_a_type_that_is_gone_is_dead(tmp_path):
    """A type named in a comment must be spelled in the code."""
    files = {"shared/sbus/sbus.h": SBUS,
             "shared/sbus/use.c": "/* A sbus_old_state_t. */\n"}
    assert dead(tmp_path, files) == [
        ("shared/sbus/use.c", "sbus_old_state_t", "type")]


def test_a_name_in_another_namespace_is_not_judged(tmp_path):
    """`gpio_` is no prefix the tree defines: the SDK's names are left."""
    files = {"shared/sbus/sbus.h": SBUS,
             "shared/sbus/use.c": "/* gpio_set_dir() sets the pin. */\n"}
    assert dead(tmp_path, files) == []


def test_a_prefix_with_one_or_two_definitions_is_not_the_trees(tmp_path):
    """A stray `httpd_` helper does not make the SDK's names the tree's."""
    files = {"shared/sbus/sbus.h": SBUS + "int httpd_x(void);\n"
             "int httpd_y(void);\n",
             "shared/sbus/use.c": "/* Ends in httpd_req_delete(). */\n"}
    assert dead(tmp_path, files) == []


def test_a_comment_that_names_an_sdk_may_name_its_symbols(tmp_path):
    """The same prefix as the tree's, in a comment that says whose it is."""
    files = {"shared/sbus/sbus.h": SBUS,
             "shared/sbus/use.c":
             "/* The ESP-IDF's sbus_probe() is not used here. */\n"}
    assert dead(tmp_path, files) == []


def test_an_sdk_in_another_paragraph_covers_nothing(tmp_path):
    """The review's `kst_store.h`: "no ESP-IDF" a paragraph above is no cover."""
    files = {"shared/kst/kst.h": "int kst_a(void);\nint kst_b(void);\n"
             "int kst_c(void);\n",
             "shared/kst/store.h":
             "/*\n * Pure C, no ESP-IDF.\n *\n * It is kst_store.h's layer.\n"
             " */\n"}
    assert dead(tmp_path, files) == [("shared/kst/store.h", "kst_store.h",
                                      "file")]


def test_a_type_suffix_is_no_placeholder(tmp_path):
    """The review's `injector_t.c`: `_t` ends a type's name, `_x` a blank."""
    files = {"testbench/inj/injector.h": "int injector_a(void);\n"
             "int injector_b(void);\nint injector_c(void);\n",
             "testbench/inj/injector.c": "/* The size of injector_t.c. */\n"}
    assert dead(tmp_path, files) == [
        ("testbench/inj/injector.c", "injector_t.c", "file")]


def test_calls_are_judged_in_c_and_not_in_python(tmp_path):
    """A name in a Python comment is not read as a C symbol."""
    files = {"shared/sbus/sbus.h": SBUS,
             "tools/x.py": "# Calls sbus_gone() in the firmware.\n"}
    assert dead(tmp_path, files) == []


def test_a_test_that_is_gone_is_dead(tmp_path):
    """The review's `(test_node_ui)`: no file and no identifier."""
    files = {"firmware/node/main/node_ui.h":
             "/* Under the host suite (test_node_ui). */\n",
             "test/host/test_nui.c": "int main(void) { return 0; }\n"}
    assert dead(tmp_path, files) == [
        ("firmware/node/main/node_ui.h", "test_node_ui", "test")]


def test_a_test_resolves_by_its_file_or_its_name(tmp_path):
    """A test is a file stem, a function of a file or a CMake target."""
    files = {"firmware/node/main/node_ui.h":
             "/* (test_nui, test_inner, test_target). */\n",
             "test/host/test_nui.c": "static void test_inner(void) {}\n",
             "test/host/CMakeLists.txt": "add_executable(test_target a.c)\n"}
    assert dead(tmp_path, files) == []


def test_a_test_pattern_is_not_a_name(tmp_path):
    """`test_nav_` and `test_nav_*` end in a pattern, not a name."""
    files = {"test/host/nav_rig.h":
             "/* Included by the test_nav_ suites and test_nav_*.c. */\n"}
    assert dead(tmp_path, files) == []


def test_a_file_that_is_gone_is_dead(tmp_path):
    """The review's `node_srv_thrq.c`: a name with the tree's prefix."""
    files = {"firmware/node/main/node_srv_thr.c": "int node_srv_a(void);\n"
             "int node_srv_b(void);\nint node_srv_c(void);\n",
             "firmware/node/main/node_srv_thr.h":
             "/* Its glue is node_srv_thrq.c and node_srv_thr.c. */\n"}
    assert dead(tmp_path, files) == [
        ("firmware/node/main/node_srv_thr.h", "node_srv_thrq.c", "file")]


def test_a_path_may_leave_out_the_include_folder(tmp_path):
    """`shared/outputs/prog_port.h` is `shared/outputs/include/prog_port.h`."""
    files = {"shared/outputs/include/prog_port.h": "int x;\n",
             "firmware/iomcu/src/iomcu.h":
             "/* See shared/outputs/prog_port.h and include/prog_port.h. */\n"}
    assert dead(tmp_path, files) == []


def test_a_path_in_the_tree_that_is_gone_is_dead(tmp_path):
    """A path under a folder the tree has, to a file it lacks."""
    files = {"tools/jlc.py": "# As tools/research/vendors.py reads them.\n",
             "tools/other.py": "x = 1\n"}
    assert dead(tmp_path, files) == [
        ("tools/jlc.py", "tools/research/vendors.py", "file")]


def test_a_path_outside_the_tree_is_not_judged(tmp_path):
    """A first folder the tree does not have: another project's path."""
    files = {"shared/a/a.h":
             "/* The demo's regs/i2c.h and build/out.c and ~/x/y.py. */\n"}
    assert dead(tmp_path, files) == []


def test_a_header_that_is_included_resolves(tmp_path):
    """An SDK header is in the tree as an include line."""
    files = {"shared/a/a.c": '#include "esp_log.h"\n'
             "/* Logs through esp_log.h. */\n"}
    assert dead(tmp_path, files) == []


def test_a_capital_markdown_name_that_is_gone_is_dead(tmp_path):
    """The review's `RESEARCH-DIAL.md`: a document named in capitals."""
    files = {"README.md": "# x\n",
             "firmware/nodecore/include/nc_board.h":
             '/* Pins (RESEARCH-DIAL.md, "Pin map") and README.md. */\n'}
    assert dead(tmp_path, files) == [
        ("firmware/nodecore/include/nc_board.h", "RESEARCH-DIAL.md", "file")]


@pytest.mark.parametrize("name", ["x.h", "r.h", "hitec_x.c", "BRAND_panel.c",
                                  "spans.json", "Node.js", "out.md"])
def test_a_placeholder_or_an_output_is_not_a_claim(tmp_path, name):
    """One-letter stems, mixed case, data and prose names are left."""
    files = {"shared/sbus/sbus.h": SBUS + "int hitec_a(void);\n"
             "int hitec_b(void);\nint hitec_c(void);\n",
             "shared/sbus/use.c": f"/* Names {name} in prose. */\n"}
    assert dead(tmp_path, files) == []


def test_names_without_a_path_in_the_tests_of_tools_are_fixtures(tmp_path):
    """A test of a tool writes its own wire.c into a scratch tree."""
    files = {"shared/sbus/sbus.h": SBUS + "int wire_a(void);\n"
             "int wire_b(void);\nint wire_c(void);\n",
             "test/tools/test_x.py": "# Writes wire.c and checks it.\n",
             "tools/x.py": "# Writes wire.c and checks it.\n"}
    assert dead(tmp_path, files) == [("tools/x.py", "wire.c", "file")]


def test_a_slash_comment_run_is_one_comment(tmp_path):
    """The SDK word on the next line of a `//` run covers the name."""
    files = {"shared/sbus/sbus.h": SBUS,
             "shared/sbus/use.c":
             "// Calls sbus_probe() of\n// the NimBLE host.\nint x;\n"}
    assert dead(tmp_path, files) == []


def test_a_slash_in_a_string_starts_no_comment(tmp_path):
    """`"//"` in code is a string; the next line's name is code."""
    files = {"shared/sbus/sbus.h": SBUS,
             "shared/sbus/use.c":
             'const char *u = "http://x"; /* sbus_a() */\n'}
    assert dead(tmp_path, files) == []


def test_the_line_of_the_name_is_reported(tmp_path):
    """The report names the line inside a long comment."""
    files = {"shared/sbus/sbus.h": SBUS,
             "shared/sbus/use.c":
             "/*\n * one\n * two sbus_gone() three\n */\n"}
    found = ccr.check(make_tree(tmp_path, files))
    assert [(f, line, n) for f, line, n, _ in found] == [
        ("shared/sbus/use.c", 3, "sbus_gone")]


def test_main_exits_one_on_a_dead_name_with_check(tmp_path, capsys):
    """--check fails and prints one line; the plain run lists and exits 0."""
    root = make_tree(tmp_path, {"shared/sbus/sbus.h": SBUS,
                                "shared/sbus/use.c": "/* sbus_gone() */\n"})
    assert ccr.main(["--root", str(root)]) == 0
    assert ccr.main(["--root", str(root), "--check"]) == 1
    out = capsys.readouterr().out
    assert "shared/sbus/use.c:1: function sbus_gone is not in the tree" in out
