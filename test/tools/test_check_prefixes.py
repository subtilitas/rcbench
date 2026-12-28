"""check_prefixes.py: the table has the first words the tree uses.

SPDX-License-Identifier: MIT
"""

import pytest

import check_prefixes as cp

TABLE = """\
# a comment
[files]
firmware/node: node
shared/ui: ui
[functions]
nsp: node_srv_pw
"""

TREE = {
    "firmware/node/node_srv_pw.h":
        "/* nsx_gone(int a); */\nvoid nsp_ask(int a);\nint node_x(void);\n",
    "firmware/node/node_srv_pw.c":
        '#include "node_srv_pw.h"\nvoid zz_c(void)\n{\n}\n',
    "firmware/node/node_srv_spl.h": "void splash_draw(void);\n",
    "shared/ui/include/ui_x.h":
        "#define ui_m(x) (x)\nstatic inline int ui_y(void)\n"
        "{\n    return qq_z(1);\n}\n",
    "test/host/rig.h": "void xy_rig(void);\n",
}


def found(root, change=None, table=TABLE):
    """The problems of the small tree with some files changed."""
    files = {**TREE, **(change or {})}
    for path, text in files.items():
        (root / path).parent.mkdir(parents=True, exist_ok=True)
        (root / path).write_text(text, encoding="utf-8")
    parts, problems = cp.read_table(table)
    return problems + cp.compare(parts, cp.used(root, list(files)))


def test_the_small_tree_matches(tmp_path):
    """Comments, C files, macros, calls and long words need no line."""
    assert found(tmp_path) == []


@pytest.mark.parametrize(("change", "said"), [
    ({"shared/ui/box.c": ""},
     "shared/ui: a file there begins with box"),
    ({"firmware/node/node_srv_spl.h": "void nsp_draw(void);\n"},
     "nsp: it is declared by node_srv_spl"),
    ({"shared/ui/ui_a_int.h": "const char *nn_b(\n    int a);\n"},
     "nn: it is declared by ui_a, which"),
    ({"firmware/node/node_srv_pw.h": ""},
     "nsp: tools/prefixes.txt names node_srv_pw under [functions]"),
])
def test_a_name_beside_the_table(tmp_path, change, said):
    """Each change gives one sentence with the name and its place."""
    problems = found(tmp_path, change)
    assert len(problems) == 1
    assert problems[0].startswith(said)


@pytest.mark.parametrize("line", [
    "shared/gfx:", "shared/gfx", "shared/ui: ui", "[types]"])
def test_a_line_that_is_none(tmp_path, line):
    """A line without words, a second one and an unknown part."""
    table = TABLE.replace("[functions]", f"{line}\n[functions]")
    assert len(found(tmp_path, table=table)) == 1


def test_the_seam_and_the_private_header_are_one_family(tmp_path):
    """nsp_ may stand in node_srv_pw_int.h and node_srv_pw_test.h."""
    assert found(tmp_path, {
        "firmware/node/node_srv_pw_int.h": "void nsp_i(void);\n",
        "firmware/node/node_srv_pw_test.h": "void nsp_t(void);\n"}) == []


def test_the_tree_matches_its_table():
    """The table of the repository."""
    assert cp.main(["--check"]) == 0
