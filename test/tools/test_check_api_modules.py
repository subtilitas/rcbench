"""check_api_modules.py: the module pages of the C reference.

SPDX-License-Identifier: MIT
"""

import pathlib
import subprocess

import check_api_modules as cam

REPO = pathlib.Path(__file__).resolve().parent.parent.parent

DOXYFILE = """INPUT = shared protocols firmware tools/doxygen
FILE_PATTERNS = *.c *.h *.dox
RECURSIVE = YES
"""

MAINPAGE = """/** @mainpage x
 * <!-- BEGIN MODULES -->
 * <!-- END MODULES -->
 */
"""


def block(module, brief="Does a thing.", extra=""):
    """Write one `@dir` block.

    Args:
        module: The folder.
        brief: The `@brief` text.
        extra: Lines for the end of the block.

    Returns:
        The block's text.
    """
    return f"/**\n * @dir {module}\n * @brief {brief}\n{extra} */\n\n"


def make_repo(tmp_path, sources, blocks, readmes=()):
    """Write a scratch repository with its Doxyfile and module pages.

    Args:
        tmp_path: The directory to make it in.
        sources: Source paths mapped to their text.
        blocks: The text of modules.dox after its header.
        readmes: Folders that get a README.md.

    Returns:
        The repository root; its files are tracked.
    """
    root = tmp_path / "repo"
    files = dict(sources)
    files["Doxyfile"] = DOXYFILE
    files["tools/doxygen/modules.dox"] = (
        "/* header */\n\n" + blocks
        + "/* BEGIN GROUPS (written by the tool) */\n/* END GROUPS */\n")
    files["tools/doxygen/mainpage.dox"] = MAINPAGE
    for folder in readmes:
        files[f"{folder}/README.md"] = "# x\n"
    for name, text in files.items():
        path = root / name
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_text(text, encoding="utf-8")
    subprocess.run(["git", "init", "-q", str(root)], check=True)
    subprocess.run(["git", "add", "-A"], cwd=root, check=True)
    return root


SOURCES = {
    "protocols/sbus/include/sbus.h": "int sbus_a(void);\n",
    "shared/rxbus/include/rxbus.h": '#include "sbus.h"\n',
    "shared/rxbus/rxbus.c": '#include "rxbus.h"\n',
    "firmware/panel/main/panel.c": '#include "rxbus.h"\n#include "sbus.h"\n',
    "firmware/panel/components/gt911/gt911.c": "int x;\n",
}
BLOCKS = "".join(block(m) for m in (
    "protocols/sbus", "shared/rxbus", "firmware/panel",
    "firmware/panel/components/gt911"))


def test_the_module_of_a_file():
    """Components of the panel are modules of their own."""
    assert cam.module_of("shared/ui/include/a.h") == "shared/ui"
    assert cam.module_of("protocols/sbus/rp2350/x.c") == "protocols/sbus"
    assert cam.module_of("firmware/panel/main/a.c") == "firmware/panel"
    assert cam.module_of(
        "firmware/panel/components/gt911/include/gt.h"
    ) == "firmware/panel/components/gt911"
    assert cam.module_of(
        "testbench/touch-injector/core/injector.c"
    ) == "testbench/touch-injector/core"
    assert cam.module_of("tools/doxygen/modules.dox") is None


def test_update_writes_uses_and_used_by(tmp_path):
    """The lines come from the include lines of the files."""
    root = make_repo(tmp_path, SOURCES, BLOCKS)
    assert cam.main(["--root", str(root), "--check"]) == 1
    assert cam.main(["--root", str(root), "--update"]) == 0
    text = (root / cam.MODULES_DOX).read_text(encoding="utf-8")
    sbus = text[text.index("@dir protocols/sbus"):text.index("@dir shared")]
    assert " * Uses: no other module of this reference." in sbus
    assert (" * Used by: \\ref firmware/panel, \\ref shared/rxbus."
            in sbus)
    panel = text[text.index("@dir firmware/panel\n"):
                 text.index("@dir firmware/panel/comp")]
    assert (" * Uses: \\ref protocols/sbus, \\ref shared/rxbus." in panel)
    assert cam.main(["--root", str(root), "--check"]) == 0


def test_update_writes_the_tables_of_the_main_page(tmp_path):
    """The table of a layer holds each module's brief."""
    root = make_repo(tmp_path, SOURCES, BLOCKS)
    cam.main(["--root", str(root), "--update"])
    main = (root / cam.MAINPAGE_DOX).read_text(encoding="utf-8")
    assert "| \\ref protocols/sbus | Does a thing. |" in main
    assert "@subsection api_shared shared" in main
    assert main.count("| \\ref ") == 4


def test_update_writes_a_group_for_each_layer_and_module(tmp_path):
    """The groups are the module list of "Topics" and of the search."""
    root = make_repo(tmp_path, SOURCES, BLOCKS)
    cam.main(["--root", str(root), "--update"])
    text = (root / cam.MODULES_DOX).read_text(encoding="utf-8")
    groups = text[text.index("/* BEGIN GROUPS"):]
    assert "@defgroup grp_shared shared\n" in groups
    assert ("@defgroup grp_shared_rxbus shared/rxbus\n"
            " * @ingroup grp_shared\n * @brief Does a thing.") in groups
    assert ("@defgroup grp_firmware_panel_components_gt911 "
            "firmware/panel/components/gt911\n * @ingroup grp_firmware"
            in groups)
    assert groups.count("@defgroup") == 3 + 4
    assert "The module's folder: \\ref shared/rxbus." in groups


def test_a_changed_brief_makes_the_table_stale(tmp_path):
    """--check fails when the table is not the blocks'."""
    root = make_repo(tmp_path, SOURCES, BLOCKS)
    cam.main(["--root", str(root), "--update"])
    path = root / cam.MODULES_DOX
    path.write_text(path.read_text(encoding="utf-8").replace(
        "Does a thing.", "Does another thing.", 1), encoding="utf-8")
    assert cam.main(["--root", str(root), "--check"]) == 1


def test_a_module_without_a_block_fails(tmp_path, capsys):
    """A new folder of sources needs its page."""
    blocks = BLOCKS.replace(block("shared/rxbus"), "")
    root = make_repo(tmp_path, SOURCES, blocks)
    assert cam.main(["--root", str(root), "--check"]) == 1
    assert "no @dir block for shared/rxbus" in capsys.readouterr().out


def test_a_block_for_no_module_fails(tmp_path, capsys):
    """A page for a folder that is gone or reads no source."""
    root = make_repo(tmp_path, SOURCES, BLOCKS + block("shared/gone"))
    assert cam.main(["--root", str(root), "--check"]) == 1
    assert "@dir shared/gone is no module" in capsys.readouterr().out


def test_a_block_without_a_brief_fails(tmp_path, capsys):
    """The summary line is the page's purpose."""
    blocks = BLOCKS.replace("@brief Does a thing.", "Does a thing.", 1)
    root = make_repo(tmp_path, SOURCES, blocks)
    assert cam.main(["--root", str(root), "--check"]) == 1
    assert "has no @brief" in capsys.readouterr().out


def test_a_readme_is_linked(tmp_path):
    """A module with a README.md gets its Documentation line."""
    root = make_repo(tmp_path, SOURCES, BLOCKS, readmes=["protocols/sbus"])
    cam.main(["--root", str(root), "--update"])
    text = (root / cam.MODULES_DOX).read_text(encoding="utf-8")
    assert (" * Documentation: [README](" + cam.REPO_URL
            + "/protocols/sbus/README.md)") in text
    assert text.count("Documentation:") == 1


def test_a_lower_layer_that_includes_a_higher_one_fails(tmp_path, capsys):
    """protocols/ may not include shared/; shared/ not firmware/."""
    sources = dict(SOURCES)
    sources["protocols/sbus/sbus.c"] = '#include "rxbus.h"\n'
    sources["shared/rxbus/rxbus_x.c"] = '#include "panel.h"\n'
    sources["firmware/panel/main/panel.h"] = "int p;\n"
    root = make_repo(tmp_path, sources, BLOCKS)
    cam.main(["--root", str(root), "--update"])
    assert cam.main(["--root", str(root), "--check"]) == 1
    out = capsys.readouterr().out
    assert "protocols/sbus includes shared/rxbus: protocols may not " in out
    assert "shared/rxbus includes firmware/panel: shared may not " in out


def test_a_header_two_modules_own_fails_for_a_third(tmp_path, capsys):
    """An include that two modules satisfy has no one answer."""
    sources = dict(SOURCES)
    sources["shared/rxbus/include/sbus.h"] = "int twin;\n"
    root = make_repo(tmp_path, sources, BLOCKS)
    cam.main(["--root", str(root), "--update"])
    assert cam.main(["--root", str(root), "--check"]) == 1
    assert 'firmware/panel/main/panel.c: #include "sbus.h" is in' \
        in capsys.readouterr().out


def test_the_tree_holds_its_pages():
    """The repository's pages are current and its layers hold."""
    assert cam.main(["--check"]) == 0
