"""web_nav.py: the list of pages, the block in each page, --check.

SPDX-License-Identifier: MIT
"""

import pathlib
import re
import shutil

import help_site
import web_nav


def copy_pages(root: pathlib.Path) -> None:
    """Copy the files web_nav.py writes into below @p root."""
    names = [web_nav.HELP_CSS, web_nav.NAV_CSS, web_nav.PANEL_SIM]
    for tool in web_nav.TOOLS:
        names += [f"{tool}/index.html"]
    for name in names:
        (root / name).parent.mkdir(parents=True, exist_ok=True)
        shutil.copy(web_nav.REPO / name, root / name)


def test_the_committed_pages_hold_the_list():
    """The committed pages hold the list."""
    assert web_nav.main(["--check"]) == 0


def test_every_tool_takes_the_rules_from_the_shared_sheet():
    """Each tool imports the shared shell, which holds the navigation rules."""
    for tool in web_nav.TOOLS:
        sheet = (web_nav.REPO / tool / "src" / "style.css").read_text("utf-8")
        assert "@import '../../web/shared/shell.css';" in sheet
        assert "web_nav.py" not in sheet
    shell = (web_nav.REPO / "web" / "shared" / "shell.css").read_text("utf-8")
    assert "@import './nav.css';" in shell


def test_a_changed_block_fails_and_is_written_again(tmp_path, capsys):
    """--check names the page; a run without it repairs the block only."""
    copy_pages(tmp_path)
    page = tmp_path / "viewer" / "index.html"
    good = page.read_text(encoding="utf-8")
    page.write_text(good.replace(">Web flasher<", ">Flasher<"),
                    encoding="utf-8")
    assert web_nav.main(["--check", "--root", str(tmp_path)]) == 1
    assert "viewer/index.html" in capsys.readouterr().out
    assert web_nav.main(["--root", str(tmp_path)]) == 0
    assert page.read_text(encoding="utf-8") == good


def test_a_page_without_the_marks_fails(tmp_path, capsys):
    """A page without the marks fails in both modes."""
    copy_pages(tmp_path)
    page = tmp_path / "inlay" / "index.html"
    page.write_text("<main></main>", encoding="utf-8")
    for mode in (["--check"], []):
        assert web_nav.main([*mode, "--root", str(tmp_path)]) == 1
        assert "inlay/index.html: the marks" in capsys.readouterr().out


def test_each_page_marks_itself_and_reaches_the_others():
    """The page itself is marked once a language; links are relative."""
    for tool, root in web_nav.TOOLS.items():
        block = web_nav.render(tool, root)
        assert block.count('aria-current="page"') == len(web_nav.LANGS)
        links = re.findall(r'<a lang="(\w+)"[^>]* href="([^"]*)"', block)
        assert len(links) == 2 * len(web_nav.PAGES)
        assert all(not href.startswith(("/", "http")) for _, href in links)
    # The configurator is the root of the site.
    assert 'aria-current="page" href="./"' in web_nav.render(
        "configurator", "")
    assert 'href="../"' in web_nav.render("flasher", "../")


def test_the_help_has_the_pages_the_list_names():
    """The help holds every page of its own the list names."""
    for _, folders, _ in web_nav.PAGES:
        for lang, target in zip(web_nav.LANGS, folders, strict=True):
            if target.startswith("help/") and "index" not in target:
                name = pathlib.PurePosixPath(target).stem
                assert (help_site.REPO / "help" / "content" / lang
                        / f"{name}.md").is_file()


def test_a_page_in_one_language_names_no_language():
    """A help page holds its own language alone."""
    block = web_nav.render("help", "../../", ("de",))
    assert "lang=" not in block
    assert "Panel-Hilfe" in block and "Panel help" not in block
    assert 'href="../../help/de/parts.html"' in block
