"""rcbench_gender.py: "die RCbench" in every German text.

SPDX-License-Identifier: MIT
"""

from pathlib import Path

import pytest

import check_texts as ct
import rcbench_gender as rg
from test_check_texts import FILES
from test_textdb import git_tree

ROOT = Path(__file__).resolve().parents[2]


def found(text):
    """The words each fault of a text names."""
    return [words for _, words in rg.faults_of(text)]


@pytest.mark.parametrize("text", [
    "Den RCbench aufbauen", "Teile des RCbench", "mit dem RCbench",
    "Das RCbench misst", "vom RCbench fern", "der Weg zum RCbench",
    "am RCbench", "im RCbench", "beim RCbench", "dein RCbench",
    "auf deinen RCbench", "ein RCbench", "für den rcbench",
    # The masculine nominative.
    "Der RCbench sendet 8.", "Hier kann der RCbench messen", "nur der RCbench",
    "was der RCbench misst", "Was soll der RCbench tun?",
    "Kann der RCbench das?", "ein Netzteil, das der RCbench steuert",
    "Dieser RCbench ist neu", "Teile, der RCbench und Kabel",
    # An adjective between, and "von Hand".
    "zum fertigen RCbench", "der fertige RCbench", "den ganzen RCbench",
    "Beim von Hand verdrahteten RCbench", "das gute neue RCbench",
    "den kleinen neuen RCbench",
    # A line break: a page's, a quotation's, a comment's, a source file's.
    "abseits des\nRCbench", "> des\n> RCbench", " * des\n * RCbench",
    '"Damit bedienst du den "\n    "RCbench."',
    "'mit dem ' +\n      'fertigen ' +\n      'RCbench'",
    # Emphasis, a link and markup.
    "den **RCbench**", "den [RCbench](Home-de.md)", "den <b>RCbench</b>",
])
def test_another_gender_is_a_fault(text):
    """Each of them is found once, up to the name."""
    assert len(found(text)) == 1
    assert found(text)[0].lower().rstrip("\"'").endswith("rcbench")


@pytest.mark.parametrize("text", [
    "Die RCbench aufbauen", "Teile der RCbench", "die Hände der\nRCbench",
    "mit der RCbench", "Von der RCbench", "in der fertigen RCbench",
    "die fertige RCbench", "bei der von Hand verdrahteten RCbench",
    "zur RCbench", "an deiner RCbench", "einer RCbench", "eine RCbench",
    '"schaltet alle Ausgänge",\n  "der RCbench ab"',
    "Alle Ausgänge **der RCbench**", "innerhalb dieser RCbench",
    # The article belongs to another word.
    "ein Netzteil, das die RCbench steuert", "mit dem die RCbench läuft",
    "RCbench ist ein Prüfstand", "der Prüfstand", "am Panel: RCbench",
    "Das Projekt\n\nCopyright\n\nRCBench", "der IOmcu der RCbench",
    # The name of the repository, a file, a command, a node; a compound.
    "kein rcbench-Image", "vom rcbench-Release-Schlüssel", "das RCbench-Team",
    "den rcbench/docs", "das rcbench_a", "den rcbench.elf",
    "am rcbench-pwr-1a2b", "der Release-Schlüssel von rcbench",
    # English.
    "the RCbench", "What should RCbench do?", "in the case of RCbench",
])
def test_the_feminine_and_the_exceptions_pass(text):
    """None of them is a fault."""
    assert found(text) == []


@pytest.mark.parametrize("name, text, line", [
    ("docs/B-de.md", "# B\n\nDie Teile des\nRCbench.\n", 3),
    ("docs/_Sidebar.md", "- [Den RCbench aufbauen](B-de.md)\n", 1),
    ("hardware/draw.py", 'T = ("Damit bedienst du den "\n     "RCbench.")\n',
     1),
    ("privacy/index.html", "<p>\nam RCbench\n</p>\n", 2),
])
def test_check_texts_fails_on_it(tmp_path, capsys, name, text, line):
    """--check names the file and the line; without the file it passes."""
    root = git_tree(tmp_path, FILES)
    assert ct.main(["--check"], root) == 0
    path = root / name
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(text, encoding="utf-8", newline="\n")
    capsys.readouterr()
    assert ct.main(["--check"], root) == 1
    assert f"{name}:{line}: " in capsys.readouterr().err


def test_code_and_the_change_log_are_not_held(tmp_path):
    """A code span quotes a wrong form; CHANGELOG.md keeps its words."""
    root = git_tree(tmp_path, {
        "docs/B-de.md": "Falsch ist `den RCbench`.\n",
        "CHANGELOG.md": "- \"Den RCbench aufbauen\" is a page.\n"})
    assert rg.faults(root) == []


def test_the_tree_says_die():
    """No false alarm on the repository."""
    assert rg.faults(ROOT) == []
