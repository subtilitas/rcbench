"""gen_glossary.py: the glossary's table on the two Language pages.

SPDX-License-Identifier: MIT
"""

import pytest

import gen_glossary as gg
import textdb as db
from test_textdb import COLUMNS, git_tree

PAGE = "# L\n\n<!-- glossary -->\nold\n<!-- /glossary -->\n\nend\n"


@pytest.fixture
def tree(tmp_path):
    """A glossary of 2 terms and both pages."""
    return git_tree(tmp_path, {
        db.TABLE_PATH: 'UI_TEXT(A, 0, "a", "b")\n',
        db.NODE_TABLE_PATH: 'UI_NODE_TEXT(NS_TX_A, "a", NULL)\n',
        db.GLOSSARY_PATH: COLUMNS + "node\tnode\tModul\ta device\tein Gerät"
        "\tE-STOP\tE-STOP; =Node; Node-*\nrun\trun\tLauf\n",
        "docs/Language.md": PAGE, "docs/Language-de.md": PAGE})


def test_the_tables_are_written_between_the_marks(tree):
    """Each page has its language's titles and notes; the rest stays."""
    assert gg.main([], tree) == 0
    assert (tree / "docs/Language.md").read_text(encoding="utf-8") == (
        "# L\n\n<!-- glossary -->\n"
        "| English | German | Meaning or use | Not |\n"
        "| --- | --- | --- | --- |\n"
        "| node | Modul | a device | E-STOP, Node, Node-… |\n"
        "| run | Lauf | | |\n"
        "<!-- /glossary -->\n\nend\n")
    assert "| node | Modul | ein Gerät |" in (
        tree / "docs/Language-de.md").read_text(encoding="utf-8")
    assert gg.main(["--check"], tree) == 0


@pytest.mark.parametrize("name", list(gg.PAGES))
def test_a_changed_page_or_glossary_fails(tree, capsys, name):
    """An edit of the table by hand, and one of the glossary alone."""
    gg.main([], tree)
    path = tree / name
    good = path.read_text(encoding="utf-8")
    path.write_text(good.replace("Lauf", "Fahrt"), encoding="utf-8")
    assert gg.main(["--check"], tree) == 1
    assert f"{name}: the glossary is out of date" in capsys.readouterr().err
    path.write_text(good, encoding="utf-8")
    with (tree / db.GLOSSARY_PATH).open("a", encoding="utf-8") as f:
        f.write("card\tcard\tKarte\n")
    assert gg.main(["--check"], tree) == 1


def test_a_page_without_the_marks_is_an_error(tree):
    """Nothing is written into a page that lost its marks."""
    (tree / "docs/Language.md").write_text("# L\n", encoding="utf-8")
    with pytest.raises(db.TextError, match="are not there once"):
        gg.main([], tree)


def test_the_repositorys_pages_are_up_to_date():
    """docs/Language.md and its twin hold today's glossary."""
    assert gg.main(["--check"]) == 0
