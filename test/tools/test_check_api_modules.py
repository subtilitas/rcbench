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

LAYERS = """[code 2 | Images | Images]
firmware/panel: protocols/sbus shared/rxbus
firmware/panel/components/gt911:
[code 1 | Buses | Busse]
shared/rxbus: protocols/sbus
[code 0 | Wires | Leitungen]
protocols/*:
"""

MAINPAGE = """/** @mainpage x
 * <!-- BEGIN LEVELS -->
 * <!-- END LEVELS -->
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


def make_repo(tmp_path, sources, modules, readmes=(), extra=""):
    """Write a scratch repository with its Doxyfile and module pages.

    Args:
        tmp_path: The directory to make it in.
        sources: Source paths mapped to their text.
        modules: The folders that get a `@dir` block, in the file of their
            layer.
        readmes: Folders that get a README.md.
        extra: Text added to the end of the shared layer's blocks.

    Returns:
        The repository root; its files are tracked.
    """
    root = tmp_path / "repo"
    files = dict(sources)
    files["Doxyfile"] = DOXYFILE
    files["tools/layers.txt"] = LAYERS
    for layer, path in cam.MODULE_FILES.items():
        mine = "".join(block(m) for m in modules
                       if cam.layer_of(m) == layer)
        files[path.as_posix()] = (
            "/* header */\n\n" + mine + (extra if layer == "shared" else "")
)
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


def module_text(root):
    """Read the module files as Doxygen gets them.

    Args:
        root: The repository root.

    Returns:
        The text of the three module files, one after the other.
    """
    texts, _ = cam.render(root)
    return "".join(texts[path] for path in cam.MODULE_FILES.values())


def block_of(text, module):
    """Cut one module's `@dir` block out of the module files' text.

    Args:
        text: The text from module_text().
        module: The module's folder.

    Returns:
        The block, from its `@dir` line to its end.
    """
    start = text.index(f"@dir {module}\n")
    return text[start:text.index("*/", start)]


SOURCES = {
    "protocols/sbus/include/sbus.h": "int sbus_a(void);\n",
    "shared/rxbus/include/rxbus.h": '#include "sbus.h"\n',
    "shared/rxbus/rxbus.c": '#include "rxbus.h"\n',
    "firmware/panel/main/panel.c": '#include "rxbus.h"\n#include "sbus.h"\n',
    "firmware/panel/components/gt911/gt911.c": "int x;\n",
}
MODULES = ("protocols/sbus", "shared/rxbus", "firmware/panel",
           "firmware/panel/components/gt911")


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
    assert cam.module_of("tools/doxygen/modules_shared.dox") is None
    assert cam.module_of("shared/ui/plane/plane_draw.c") == "shared/ui/plane"
    assert cam.module_of("shared/ui/ui_screen.c") == "shared/ui"


def test_a_block_gets_its_uses_and_used_by(tmp_path):
    """The lines come from the include lines of the files."""
    root = make_repo(tmp_path, SOURCES, MODULES)
    text = module_text(root)
    sbus = block_of(text, "protocols/sbus")
    assert " * Uses: no other module of this reference." in sbus
    assert (" * Used by: \\ref firmware/panel, \\ref shared/rxbus."
            in sbus)
    panel = block_of(text, "firmware/panel")
    assert (" * Uses: \\ref protocols/sbus, \\ref shared/rxbus." in panel)
    assert cam.main(["--root", str(root), "--check"]) == 0


def test_the_tables_are_those_of_the_main_page(tmp_path):
    """The table of a layer holds each module's brief."""
    root = make_repo(tmp_path, SOURCES, MODULES)
    main = cam.render(root)[0][cam.MAINPAGE_DOX]
    assert "| \\ref protocols/sbus | Does a thing. |" in main
    assert "@subsection api_shared shared" in main
    assert main.split("BEGIN MODULES")[1].count("| \\ref ") == 4


def test_there_is_a_group_for_each_layer_and_module(tmp_path):
    """The groups are the module list of "Topics" and of the search."""
    root = make_repo(tmp_path, SOURCES, MODULES)
    text = module_text(root)
    groups = text[text.index("@defgroup"):]
    assert "@defgroup grp_shared shared\n" in groups
    assert ("@defgroup grp_shared_rxbus shared/rxbus\n"
            " * @ingroup grp_shared\n * @brief Does a thing.") in groups
    assert ("@defgroup grp_firmware_panel_components_gt911 "
            "firmware/panel/components/gt911\n * @ingroup grp_firmware"
            in groups)
    assert groups.count("@defgroup") == 3 + 4
    assert "The module's folder: \\ref shared/rxbus." in groups


def test_the_tree_holds_no_generated_line(tmp_path, capsys):
    """A branch from before the filter brings them; --update takes them out."""
    root = make_repo(tmp_path, SOURCES, MODULES)
    assert cam.main(["--root", str(root), "--update"]) == 0
    texts, _ = cam.render(root)
    kept = {path: (root / path).read_text(encoding="utf-8")
            for path in texts}
    for path, text in texts.items():
        (root / path).write_text(text + "/* BEGIN GROUPS (x) */\nold\n"
                                 "/* END GROUPS */\n", encoding="utf-8")
    assert cam.main(["--root", str(root), "--check"]) == 1
    assert "holds generated lines" in capsys.readouterr().out
    assert cam.main(["--root", str(root), "--update"]) == 0
    path = cam.MODULE_FILES["shared"]
    text = (root / path).read_text(encoding="utf-8")
    assert "Uses:" not in text and "BEGIN GROUPS" not in text
    assert (root / cam.MAINPAGE_DOX).read_text(encoding="utf-8").startswith(
        kept[cam.MAINPAGE_DOX].rstrip("\n"))
    assert cam.main(["--root", str(root), "--check"]) == 0


def test_the_filter_prints_a_file_with_its_lines(tmp_path, capsys):
    """As the Doxyfile calls it: the lines on standard output, exit 0."""
    root = make_repo(tmp_path, SOURCES, MODULES)
    path = root / cam.MODULE_FILES["shared"]
    assert cam.main(["--root", str(root), "--filter", str(path)]) == 0
    assert "Used by: \\ref firmware/panel." in capsys.readouterr().out
    other = root / "tools" / "doxygen" / "other.dox"
    other.write_text("/** as it is */\n", encoding="utf-8")
    assert cam.main(["--root", str(root), "--filter", str(other)]) == 0
    assert capsys.readouterr().out == "/** as it is */\n"
    doxyfile = (REPO / "Doxyfile").read_text(encoding="utf-8")
    assert '*.dox="python3 tools/check_api_modules.py --filter"' in doxyfile


def test_a_module_without_a_block_fails(tmp_path, capsys):
    """A new folder of sources needs its page."""
    root = make_repo(tmp_path, SOURCES,
                     [m for m in MODULES if m != "shared/rxbus"])
    assert cam.main(["--root", str(root), "--check"]) == 1
    assert "no @dir block for shared/rxbus" in capsys.readouterr().out


def test_a_block_for_no_module_fails(tmp_path, capsys):
    """A page for a folder that is gone or reads no source."""
    root = make_repo(tmp_path, SOURCES, MODULES, extra=block("shared/gone"))
    assert cam.main(["--root", str(root), "--check"]) == 1
    assert "@dir shared/gone is no module" in capsys.readouterr().out


def test_a_block_in_the_file_of_another_layer_fails(tmp_path, capsys):
    """Each layer's blocks are in the layer's own file."""
    root = make_repo(tmp_path, SOURCES, [m for m in MODULES
                                         if m != "protocols/sbus"],
                     extra=block("protocols/sbus"))
    assert cam.main(["--root", str(root), "--check"]) == 1
    assert ("@dir protocols/sbus is a module of protocols, not of shared"
            in capsys.readouterr().out)


def test_a_block_without_a_brief_fails(tmp_path, capsys):
    """The summary line is the page's purpose."""
    bare = "/**\n * @dir shared/rxbus\n * Does a thing.\n */\n"
    root = make_repo(tmp_path, SOURCES, MODULES, extra=bare)
    assert cam.main(["--root", str(root), "--check"]) == 1
    assert "has no @brief" in capsys.readouterr().out


def test_a_readme_is_linked(tmp_path):
    """A module with a README.md gets its Documentation line."""
    root = make_repo(tmp_path, SOURCES, MODULES, readmes=["protocols/sbus"])
    text = module_text(root)
    assert (" * Documentation: [README](" + cam.REPO_URL
            + "/protocols/sbus/README.md)") in text
    assert text.count("Documentation:") == 1


def test_the_levels_come_from_the_list_of_the_layers(tmp_path):
    """A page names its level, the main page has the table."""
    root = make_repo(tmp_path, SOURCES, MODULES)
    text = module_text(root)
    assert " * Level: 1, Buses.\n" in block_of(text, "shared/rxbus")
    assert " * Level: 0, Wires.\n" in block_of(text, "protocols/sbus")
    page = cam.render(root)[0][cam.MAINPAGE_DOX]
    assert (" * | 1 | Buses | \\ref shared/rxbus |\n"
            " * | 0 | Wires | every folder of `protocols` |\n") in page
    path = root / "tools" / "layers.txt"
    path.write_text(LAYERS.replace("Buses", "Lines"), encoding="utf-8")
    assert " * Level: 1, Lines.\n" in block_of(
        module_text(root), "shared/rxbus")


def test_a_header_two_modules_own_fails_for_a_third(tmp_path, capsys):
    """An include that two modules satisfy has no one answer."""
    sources = dict(SOURCES)
    sources["shared/rxbus/include/sbus.h"] = "int twin;\n"
    root = make_repo(tmp_path, sources, MODULES)
    assert cam.main(["--root", str(root), "--check"]) == 1
    assert 'firmware/panel/main/panel.c: #include "sbus.h" is in' \
        in capsys.readouterr().out


def test_the_public_headers_of_a_folder_are_its_own(tmp_path):
    """shared/ui with every file in a folder is the sum of its folders."""
    sources = {
        **SOURCES,
        "shared/ui/logs/logs.c": '#include "logs.h"\n#include "sbus.h"\n',
        "shared/ui/include/logs/logs.h": "int l;\n",
        "shared/ui/home/home.c": '#include "logs.h"\n',
        "firmware/panel/main/panel.c": '#include "logs.h"\n'}
    dirs = [*MODULES, "shared/ui", "shared/ui/home", "shared/ui/logs"]
    root = make_repo(tmp_path, sources, dirs)
    assert cam.main(["--root", str(root), "--check"]) == 0
    files = cam.sources(root)
    assert files["shared/ui"] == []
    assert files["shared/ui/logs"] == ["shared/ui/logs/logs.c",
                                       "shared/ui/include/logs/logs.h"]
    text = module_text(root)
    logs = block_of(text, "shared/ui/logs")
    assert "Used by: \\ref firmware/panel, \\ref shared/ui/home.\n" in logs
    parent = block_of(text, "shared/ui")
    assert "Uses: \\ref protocols/sbus.\n" in parent
    assert "Used by: \\ref firmware/panel.\n" in parent


def test_a_private_header_of_the_own_module_is_the_one_meant(tmp_path):
    """Two folders of shared/ui, and shared/servo with the same name."""
    sources = {
        **SOURCES, "shared/ui/ui.c": "int u;\n",
        "shared/ui/run/run_int.h": "int r;\n",
        "shared/ui/run/run.c": '#include "run_int.h"\n',
        "shared/ui/home/home.c": '#include "run_int.h"\n',
        "shared/servo/run_int.h": "int s;\n"}
    files = {}
    for path in sources:
        files.setdefault(cam.module_of(path), []).append(path)
    root = make_repo(tmp_path, sources, MODULES)
    uses, problems = cam.dependencies(root, files)
    assert problems == []
    assert uses["shared/ui/home"] == {"shared/ui/run"}
    assert uses["shared/ui/run"] == set()
    assert cam.nearest({"shared/ui/run", "shared/servo"}, "shared/uix") \
        == {"shared/ui/run", "shared/servo"}


def test_the_entry_points_are_main_and_the_headers_others_include(tmp_path):
    """main() first, then the header with the most modules that use it."""
    sources = dict(SOURCES)
    sources["protocols/sbus/include/a_one.h"] = "int one;\n"
    sources["protocols/sbus/include/own.h"] = "int own;\n"
    sources["protocols/sbus/sbus.c"] = '#include "own.h"\n'
    sources["shared/rxbus/rxbus.c"] = '#include "a_one.h"\n'
    sources["firmware/panel/main/main.c"] = "void app_main(void)\n{\n}\n"
    root = make_repo(tmp_path, sources, MODULES)
    text = module_text(root)
    assert (' * Entry points: \\ref protocols/sbus/include/sbus.h "sbus.h", '
            '\\ref protocols/sbus/include/a_one.h "a_one.h".\n'
            in block_of(text, "protocols/sbus"))
    assert (' * Entry points: \\ref firmware/panel/main/main.c "main.c".\n'
            in block_of(text, "firmware/panel"))
    assert "Entry points" not in block_of(
        text, "firmware/panel/components/gt911")


def test_a_page_names_eight_entry_points_and_counts_the_rest(tmp_path):
    """A module with many headers keeps a page a person can read."""
    sources = dict(SOURCES)
    names = [f"h{i}.h" for i in range(10)]
    for name in names:
        sources[f"shared/rxbus/include/{name}"] = "int h;\n"
    sources["firmware/panel/main/x.c"] = "".join(
        f'#include "{n}"\n' for n in names)
    root = make_repo(tmp_path, sources, MODULES)
    page = block_of(module_text(root), "shared/rxbus")
    assert '"h7.h" and 3 more headers.' in page
    assert "h8.h" not in page


def test_a_table_of_words_is_a_module(tmp_path):
    """A *.def table and those that include it (shared/text)."""
    sources = dict(SOURCES)
    sources["shared/text/include/words.def"] = "W(A)\n"
    sources["shared/rxbus/rxbus.c"] = '#include "words.def"\n'
    root = make_repo(tmp_path, sources, MODULES + ("shared/text",))
    text = module_text(root)
    assert "Used by: \\ref shared/rxbus." in block_of(text, "shared/text")
    assert "\\ref shared/text" in block_of(text, "shared/rxbus")
    assert cam.main(["--root", str(root), "--check"]) == 0


def test_the_tree_holds_its_pages():
    """The repository's pages are current."""
    assert cam.main(["--check"]) == 0
