"""problems.py: the Problems pages, the help page and the JSON file.

What the source gives, and each rule of --check with the fault it names.

SPDX-License-Identifier: MIT
"""

import json

import pytest

import problems as pr
import textdb as db
from test_textdb import HEAD, git_tree

INDEX = '''
[page.en]
title = "Problems and solutions"
intro = ["""First paragraph. It is long enough to need a second line when it \\
  is written out."""]

[page.de]
title = "Probleme und Lösungen"
intro = ["Erster Absatz."]

[where]
band = { en = "alert band", de = "Warnband" }
build = { en = "building", de = "Aufbau" }

[[section]]
id = "one"
en = "One"
de = "Eins"

[[section]]
id = "two"
en = "Two"
de = "Zwei"
'''

ONE = '''
[[problem]]
id = "no-answer"
number = 7
where = ["band"]
texts = ["ALERT_NO_ANSWER"]
from = "0.20.0"
to = "0.24.1-rc6"

[problem.en]
title = "`NO ANSWER 12` on the band"
see = "this line: `NO ANSWER 12`"
why = "the board is off."
do = "Switch it on."
steps = ["Plug it in.", "Hold ARM. See [the carrier](Carrier.md#plugs)."]
more = "[Carrier](Carrier.md#plugs)"

[problem.de]
title = "`KEINE ANTWORT 12` im Band"
see = "diese Zeile: `KEINE ANTWORT 12`"
why = "das Board ist aus."
do = "Schalte es ein."
steps = ["Stecke es an.", "Halte ARM. Siehe [Carrier](Carrier-de.md#stecker)."]
more = "[Carrier](Carrier-de.md#stecker)"
'''

TWO = '''
[[problem]]
id = "wire"
number = 2
where = ["build"]

[problem.en]
title = "A wire is loose"
see = "a wire hangs."
why = "it was not soldered."
steps = ["Solder it."]
why_table = [["Wire", "Use"], ["red", "plus"]]

[problem.de]
title = "Ein Draht ist lose"
see = "ein Draht hängt."
why = "er wurde nicht gelötet."
steps = ["Löte ihn."]
why_table = [["Draht", "Zweck"], ["rot", "Plus"]]
'''

TABLE = HEAD + '''UI_TEXT(ALERT_NO_ANSWER, 94,
    "NO ANSWER %u",
    "KEINE ANTWORT %u")
UI_TEXT(ALERT_FAILED_TO_SAVE, 94,
    "Could not save the file.",
    "Die Datei konnte nicht gespeichert werden.")
UI_TEXT(BF_NOIO_TITLE, 0, "NO IOMCU", "KEIN IOMCU")
'''
NODE = 'UI_NODE_TEXT(NS_TX_A, "a", NULL)\n'
CARRIER = "# Carrier\n\n## Plugs\n"
CARRIER_DE = "# Carrier\n\n## Stecker\n"


@pytest.fixture
def tree(tmp_path):
    """A tree with a source of 2 problems, the text tables and 2 pages."""
    root = git_tree(tmp_path, {
        f"{pr.SOURCE_PATH}/index.toml": INDEX,
        f"{pr.SOURCE_PATH}/one.toml": ONE,
        f"{pr.SOURCE_PATH}/two.toml": TWO, db.TABLE_PATH: TABLE,
        db.NODE_TABLE_PATH: NODE,
        "docs/Carrier.md": CARRIER, "docs/Carrier-de.md": CARRIER_DE})
    assert pr.main([], root) == 0
    return root


def edit(root, old, new):
    """Replaces a text that stands once in the files of the source."""
    found = [p for p in sorted((root / pr.SOURCE_PATH).glob("*.toml"))
             if old in p.read_text(encoding="utf-8")]
    assert len(found) == 1, (old, found)
    text = found[0].read_text(encoding="utf-8")
    found[0].write_text(text.replace(old, new), encoding="utf-8")


def faults(root):
    """The faults of --check."""
    return pr.check(root)


def test_the_pages_the_help_and_the_json_are_written(tree):
    """Each file is there and a second run changes nothing."""
    for rel in (*pr.DOC_PAGES.values(), *pr.HELP_PAGES.values(),
                pr.JSON_PATH):
        assert (tree / rel).is_file()
    page = (tree / "docs/Problems.md").read_text(encoding="utf-8")
    assert page.startswith(
        "# Problems and solutions\n\n"
        "<sub>**English** · [Deutsch](Problems-de.md)</sub>\n\n"
        "First paragraph. It is long enough to need a second line when it is "
        "written\n"
        "out.\n\n## Contents\n\n- [One](#one)\n- [Two](#two)\n\n"
        "## One\n\n### `NO ANSWER 12` on the band\n\nProblem 7\n\n"
        "- **What you see:** this line: `NO ANSWER 12`\n"
        "- **Why:** the board is off.\n- **What to do:** Switch it on.\n"
        "  1. Plug it in.\n"
        "  2. Hold ARM. See [the carrier](Carrier.md#plugs).\n"
        "- **More:** [Carrier](Carrier.md#plugs)\n")
    assert ("- **Why:** it was not soldered.\n\n| Wire | Use |\n"
            "| --- | --- |\n| red | plus |\n\n- **What to do:**\n"
            "  1. Solder") in page
    assert pr.main(["--check"], tree) == 0
    assert faults(tree) == []


def test_the_german_page_has_its_own_words(tree):
    """The labels, the switch line and the contents are German."""
    page = (tree / "docs/Problems-de.md").read_text(encoding="utf-8")
    assert "<sub>[English](Problems.md) · **Deutsch**</sub>" in page
    assert "## Inhalt\n" in page
    assert "- **Was du siehst:** diese Zeile: `KEINE ANTWORT 12`\n" in page
    assert "- **Was du tust:** Schalte es ein.\n  1. Stecke es an.\n" in page


def test_the_help_page_is_in_the_helps_format(tree):
    """Bold labels, a numbered list, a bare table, addresses for links."""
    page = (tree / "help/content/en/problems.md").read_text(encoding="utf-8")
    assert page.startswith("---\nscreen: none\ntitle: Problems and solutions\n"
                           "order: 90\n---\n\n# Problems and solutions\n\n")
    assert "**What to do:** Switch it on.\n\n1. Plug it in.\n2. Hold ARM." \
        in page
    assert "[the carrier](https://github.com/subtilitas/rcbench/wiki/" \
        "Carrier#plugs)" in page
    assert "| Wire | Use |\n|---|---|\n| red | plus |\n" in page


def test_the_json_carries_the_texts_and_the_versions(tree):
    """A problem has its texts in both languages and absolute links."""
    doc = json.loads((tree / pr.JSON_PATH).read_text(encoding="utf-8"))
    assert doc["schema"] == 1
    first, second = doc["problems"]
    assert first["texts"] == [{"id": "ALERT_NO_ANSWER",
                               "en": "NO ANSWER %u",
                               "de": "KEINE ANTWORT %u"}]
    assert (first["from"], first["to"]) == ("0.20.0", "0.24.1-rc6")
    assert (second["from"], second["to"]) == (None, None)
    assert first["en"]["more"] == (
        "[Carrier](https://github.com/subtilitas/rcbench/wiki/"
        "Carrier#plugs)")
    assert first["url_de"] == ("https://github.com/subtilitas/rcbench/wiki/"
                               "Problems-de#keine-antwort-12-im-band")
    assert second["en"]["why_table"] == [["Wire", "Use"], ["red", "plus"]]


@pytest.mark.parametrize("rel", [*pr.DOC_PAGES.values(),
                                 *pr.HELP_PAGES.values(), pr.JSON_PATH,
                                 pr.TABLE_PATH])
def test_a_file_that_differs_fails(tree, rel):
    """A page edited by hand, and a file that is gone."""
    path = tree / rel
    good = path.read_text(encoding="utf-8")
    path.write_text(good + "x\n", encoding="utf-8")
    assert faults(tree) == [f"{rel}: differs from {pr.SOURCE_PATH}; run "
                            "tools/problems.py"]
    path.unlink()
    assert len(faults(tree)) == 1


def test_the_number_stands_on_the_pages_in_the_json_and_in_the_table(tree):
    """The panel's table gives a text the number its page shows."""
    for rel in (*pr.DOC_PAGES.values(), *pr.HELP_PAGES.values()):
        page = (tree / rel).read_text(encoding="utf-8")
        assert "\n\nProblem 7\n\n" in page
        assert "\n\nProblem 2\n\n" in page
    data = json.loads((tree / pr.JSON_PATH).read_text(encoding="utf-8"))
    assert [p["number"] for p in data["problems"]] == [7, 2]
    table = (tree / pr.TABLE_PATH).read_text(encoding="utf-8")
    assert table.endswith(" */\nUI_PROBLEM(ALERT_NO_ANSWER, 7)\n")


def test_a_text_of_two_problems_goes_to_the_one_whose_title_quotes_it(tree):
    """Without a title that quotes it, to the first of the page."""
    edit(tree, 'where = ["build"]',
         'where = ["build"]\ntexts = ["BF_NOIO_TITLE", "ALERT_NO_ANSWER"]')
    edit(tree, 'where = ["band"]\ntexts = ["ALERT_NO_ANSWER"]',
         'where = ["band"]\ntexts = ["ALERT_NO_ANSWER", "BF_NOIO_TITLE"]')
    edit(tree, 'title = "A wire is loose"', 'title = "`NO IOMCU` at start"')
    data = pr.read_source(tree)
    texts = {t.name: t for t in db.read_all(tree)}
    assert pr.numbered_texts(data, texts) == [("ALERT_NO_ANSWER", 7),
                                              ("BF_NOIO_TITLE", 2)]


def test_a_text_of_the_nodes_is_not_in_the_panels_table(tree):
    """The nodes' screens show no number."""
    edit(tree, 'texts = ["ALERT_NO_ANSWER"]',
         'texts = ["ALERT_NO_ANSWER", "NS_TX_A"]')
    data = pr.read_source(tree)
    texts = {t.name: t for t in db.read_all(tree)}
    assert [k for k, _ in pr.numbered_texts(data, texts)] == [
        "ALERT_NO_ANSWER"]


def test_a_text_id_that_does_not_exist_fails(tree):
    """The ID is looked up in the tables."""
    edit(tree, '["ALERT_NO_ANSWER"]', '["ALERT_NO_ANSWR"]')
    assert any("no text ALERT_NO_ANSWR in the text tables" in f
               for f in faults(tree))


@pytest.mark.parametrize("lang, old, new", [
    ("en", "this line: `NO ANSWER 12`", "this line: `NO ANSWER`"),
    ("de", "diese Zeile: `KEINE ANTWORT 12`",
     "diese Zeile: `KEIN ANTWORT 12`"),
])
def test_a_text_that_is_not_quoted_word_for_word_fails(tree, lang, old, new):
    """A format stands for a number; a changed word is a fault.

    The title quotes the text as well, so the title is changed with it.
    """
    edit(tree, old, new)
    edit(tree, "`NO ANSWER 12` on the band", "the band")
    edit(tree, "`KEINE ANTWORT 12` im Band", "das Band")
    found = faults(tree)
    assert any(f"problem no-answer.{lang} does not quote ALERT_NO_ANSWER"
               in f for f in found)


def test_a_quote_that_is_the_start_of_a_text_is_enough(tree):
    """A quote of 10 characters or more that is part of the text counts."""
    edit(tree, 'texts = ["ALERT_NO_ANSWER"]',
         'texts = ["ALERT_FAILED_TO_SAVE"]')
    edit(tree, "this line: `NO ANSWER 12`", "this line: `Could not save`")
    edit(tree, "diese Zeile: `KEINE ANTWORT 12`",
         "diese Zeile: `Die Datei konnte nicht`")
    assert [f for f in faults(tree) if "quote" in f] == []


def test_a_text_of_another_place_is_found_by_its_name(tree):
    """A text outside the tables is named path:key."""
    root = tree
    (root / "viewer/src").mkdir(parents=True)
    (root / "viewer/src/i18n.ts").write_text(
        "export const S = { gone: ['Sorry, gone.', 'Weg.'] };\n",
        encoding="utf-8")
    edit(root, 'texts = ["ALERT_NO_ANSWER"]',
         'texts = ["viewer/src/i18n.ts:gone"]')
    found = faults(root)
    assert not any("no text" in f for f in found)
    assert any("does not quote viewer/src/i18n.ts:gone" in f for f in found)


@pytest.mark.parametrize("old, new, message", [
    ('where = ["band"]', 'where = ["bnad"]', "where 'bnad' is not in [where]"),
    ('from = "0.20.0"', 'from = "v0.20"', "from 'v0.20' is not a version"),
    ('id = "wire"', 'id = "no-answer"', "or is used twice"),
    ("number = 2\n", "number = 7\n", "number 7 is not a whole number from 1, "
     "or is used twice"),
    ("number = 2\n", "number = 0\n", "number 0 is not a whole number"),
    ("number = 2\n", "number = true\n", "number True is not a whole number"),
    ("number = 2\n", "", "keys are"),
    ('steps = ["Solder it."]', 'steps = ["Solder it.", "Test it."]',
     "differ in the number of steps"),
    ('why_table = [["Wire", "Use"], ["red", "plus"]]',
     'why_table = [["Wire", "Use"], ["red"]]', "another shape"),
    ('more = "[Carrier](Carrier.md#plugs)"\n\n[problem.de]',
     'more = "[Carrier](Carrier.md#plugs)"\ncheck = "x"\n\n[problem.de]',
     "check is in one language only"),
])
def test_a_source_that_breaks_its_shape_fails(tree, old, new, message):
    """Each fault of the schema is named."""
    edit(tree, old, new)
    assert any(message in f for f in faults(tree)), faults(tree)


def test_a_missing_language_fails(tree):
    """A problem without its German is no problem."""
    path = tree / pr.SOURCE_PATH / "two.toml"
    text = path.read_text(encoding="utf-8")
    cut = text.index("[problem.de]\ntitle = \"Ein Draht")
    path.write_text(text[:cut], encoding="utf-8")
    assert any("problem wire: keys are" in f for f in faults(tree))


def test_a_problem_that_names_its_section_fails(tree):
    """The section of a problem is the name of its file."""
    edit(tree, 'id = "wire"\n', 'id = "wire"\nsection = "one"\n')
    with pytest.raises(pr.SourceError, match="the name of the file"):
        pr.read_source(tree)
    assert pr.main(["--check"], tree) == 1


def test_a_section_without_a_file_and_a_file_without_a_section_fail(tree):
    """index.toml and the files of the sections name each other."""
    folder = tree / pr.SOURCE_PATH
    (folder / "extra.toml").write_text("", encoding="utf-8")
    with pytest.raises(pr.SourceError, match="extra.toml: no section"):
        pr.read_source(tree)
    (folder / "extra.toml").unlink()
    (folder / "two.toml").unlink()
    with pytest.raises(pr.SourceError, match="two.toml"):
        pr.read_source(tree)


def test_a_section_id_is_a_file_name(tree):
    """An id that is no lower case word is not read as a path."""
    edit(tree, 'id = "two"', 'id = "../two"')
    assert faults(tree) == [
        f"{pr.SOURCE_PATH}/index.toml: section id '../two' is not lower "
        "case words with hyphens"]


def test_the_helps_build_must_carry_the_list(tree):
    """pages.yml copies the JSON file into the help's folder."""
    workflow = tree / pr.PAGES_WORKFLOW
    workflow.parent.mkdir(parents=True)
    workflow.write_text("run: python3 tools/help_site.py --out help-site\n",
                        encoding="utf-8")
    assert any(pr.PUBLISH in f for f in faults(tree))
    workflow.write_text(f"run: {pr.PUBLISH}\n", encoding="utf-8")
    assert faults(tree) == []


def test_a_section_with_one_language_fails(tree):
    """A section needs its English and its German."""
    edit(tree, 'de = "Zwei"\n', "")
    assert any("section 'two' needs id, en and de" in f for f in faults(tree))


@pytest.mark.parametrize("old, new, message", [
    ("(Carrier.md#plugs)\"\n\n[problem.de]", "(Missing.md)\"\n\n[problem.de]",
     "problem no-answer.en: Missing.md goes nowhere"),
    ("(Carrier.md#plugs)\"\n\n[problem.de]",
     "(Carrier.md#sockets)\"\n\n[problem.de]",
     "Carrier.md has no heading #sockets"),
    ("Carrier-de.md#stecker)\"", "Carrier.md#plugs)\"",
     "Carrier.md is a page of the other language"),
    ("(Carrier.md#plugs).\"]", "(#nowhere).\"]",
     "#nowhere is no heading of the page"),
])
def test_a_link_that_goes_nowhere_fails(tree, old, new, message):
    """A missing file, a missing heading, the other language, own anchor."""
    edit(tree, old, new)
    assert any(message in f for f in faults(tree)), faults(tree)


def test_a_link_to_a_heading_of_the_page_itself_passes(tree):
    """The anchor of a problem's title is a heading of the page."""
    edit(tree, "(Carrier.md#plugs).\"]", "(#a-wire-is-loose).\"]")
    assert [f for f in faults(tree) if "wire" not in f or "differs" in f
            ] == [f for f in faults(tree) if "differs" in f]
    assert not any("is no heading" in f for f in faults(tree))


def test_coverage_names_the_alerts_no_problem_shows(tree):
    """The alert and the bus fault text are counted; the covered one is."""
    data = pr.read_source(tree)
    found = pr.coverage(data, db.read_all(tree))
    assert found["alert"] == (["ALERT_NO_ANSWER"], ["ALERT_FAILED_TO_SAVE"])
    assert found["bus fault"] == ([], ["BF_NOIO_TITLE"])


def test_coverage_prints_the_families_and_with_list_the_keys(tree, capsys):
    """The default is the count by family, --list is every key."""
    assert pr.main(["--coverage"], tree) == 0
    out = capsys.readouterr().out
    assert "alert: 2 texts, 1 named by a problem, 1 not" in out
    assert "without: ALERT 1" in out
    assert pr.main(["--coverage", "--list"], tree) == 0
    assert ("  ALERT_FAILED_TO_SAVE\tCould not save the file.\n"
            in capsys.readouterr().out)


def test_wrap_keeps_a_list_marker_off_the_start_of_a_line():
    """A word that would open a list or a heading stays on the line."""
    text = "x" * 77 + " 1. y " + "z" * 10
    lines = pr.wrap(text, "", "  ").splitlines()
    assert lines[0].endswith(" 1.")
    assert lines[1] == "  y " + "z" * 10
    assert pr.wrap("a b", "- ", "  ") == "- a b\n"


@pytest.mark.parametrize("target, want", [
    ("Screens.md#wi-fi", pr.WIKI_URL + "Screens#wi-fi"),
    ("../README.md#nodes", pr.REPO_URL + "/blob/main/README.md#nodes"),
    ("../hardware/mechanical/README.md",
     pr.REPO_URL + "/blob/main/hardware/mechanical/README.md"),
    ("https://example.org/a#b", "https://example.org/a#b"),
    ("#x", pr.WIKI_URL + "Problems#x"),
])
def test_a_link_becomes_an_address(target, want):
    """Wiki pages, files of the repository and addresses."""
    assert pr.absolute(target, "Problems") == want


def test_the_help_page_keeps_underscores_out_of_emphasis():
    """A word with an underscore is escaped outside backticks only."""
    assert pr.help_escape("VCC_PDMINI and `VCC_PDMINI`") == (
        "VCC\\_PDMINI and `VCC_PDMINI`")


def test_the_anchor_of_a_help_heading_differs_from_the_wikis():
    """The help joins a run of other characters into one hyphen."""
    assert pr.slug("A & B") == "a--b"
    assert pr.help_slug("A & B") == "a-b"
