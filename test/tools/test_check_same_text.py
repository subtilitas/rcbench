"""The texts four pin drivers share stay one text (tools/check_same_text.py).

SPDX-License-Identifier: MIT
"""

from __future__ import annotations

import shutil

import check_same_text as cst
import pytest


@pytest.fixture
def repo(tmp_path):
    """The four drivers alone, as the tree has them."""
    for rel in cst.PREFIX:
        (tmp_path / rel).parent.mkdir(parents=True)
        shutil.copy(cst.REPO / rel, tmp_path / rel)
    return tmp_path


def change(repo, rel, old, new):
    """Puts @p new for the first @p old of a driver."""
    text = (repo / rel).read_text(encoding="utf-8")
    assert old in text
    (repo / rel).write_text(text.replace(old, new, 1), encoding="utf-8")


def test_the_tree_holds():
    """The repository's own drivers."""
    assert cst.check() == []


@pytest.mark.parametrize("rel", sorted(cst.PREFIX))
def test_a_correction_in_one_driver_names_what_differs(repo, rel):
    """The step left out in one, whichever file it is."""
    change(repo, rel, "    dma_channel_unclaim((uint)line->dma_rx);\n", "")
    found = cst.check(repo)
    assert found
    assert all("release differs from" in line for line in found)
    assert any(line.startswith(rel) for line in found) or rel == cst.KST


def test_comments_and_line_breaks_do_not_count(repo):
    """The text is compared by its words."""
    change(repo, cst.OY, "    dma_channel_unclaim((uint)line->dma_rx);\n",
           "    /* The second. */\n    dma_channel_unclaim(\n"
           "        (uint)line->dma_rx);   // it\n")
    assert cst.check(repo) == []


def test_another_modules_name_is_a_difference(repo):
    """The prefix is the file's own, and only at the start of a name."""
    change(repo, cst.OY, "return OY_LINE_ERR_PIO;", "return EW_LINE_ERR_PIO;")
    found = cst.check(repo)
    assert len(found) == 1
    assert "'EW_LINE_ERR_PIO" in found[0]
    assert "there 'X_LINE_ERR_PIO" in found[0]


def test_what_is_outside_the_marks_may_differ(repo):
    """The drive strength is each driver's own."""
    change(repo, cst.OY, "GPIO_DRIVE_STRENGTH_4MA", "GPIO_DRIVE_STRENGTH_8MA")
    assert cst.check(repo) == []


def test_marks_that_are_gone_or_wrong_are_named(repo):
    """No block, half a block, one twice, and one nobody listed."""
    change(repo, cst.KST, "/* end of same text: claim */", "")
    assert cst.check(repo) == [
        f"{cst.KST}: the mark /* same text: keep */ is out of place",
        f"{cst.KST}: the mark /* end of same text: keep */ is out of place",
        f"{cst.KST}: the mark /* same text: release */ is out of place",
        f"{cst.KST}: the mark /* end of same text: release */ is out of "
        "place",
        f"{cst.KST}: the mark /* same text: send */ is out of place",
        f"{cst.KST}: the mark /* end of same text: send */ is out of place",
        f"{cst.KST}: claim has no end",
        *(f"{cst.KST}: no text marked {name}" for name in cst.BLOCKS)]
    one = "/* same text: keep */ x; /* end of same text: keep */\n"
    assert cst.blocks(one + one)[1][0] == "keep is marked twice"
    change(repo, cst.EW, "same text: send", "same text: sent")
    found = cst.check(repo)
    assert f"{cst.EW}: no text marked send" in found


def test_a_block_of_a_file_not_listed_is_named(repo):
    """A fifth driver that takes a text goes into BLOCKS and PREFIX."""
    other = repo / "protocols" / "new" / "rp2350" / "new_line.c"
    other.parent.mkdir(parents=True)
    other.write_text("/* same text: keep */\n/* end of same text: keep */\n")
    assert cst.check(repo) == [
        "protocols/new/rp2350/new_line.c: keep is not listed for this file "
        "in BLOCKS"]
