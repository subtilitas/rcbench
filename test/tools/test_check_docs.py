"""check_docs.py: the numbers a page states are held to their constants.

SPDX-License-Identifier: MIT
"""

import re

import pytest

import check_docs as cd

TABLE = {
    "PERIOD_MS": "20u",
    "GOOD_RUN": "4u",
    "SETTLE_MS": "(GOOD_RUN * PERIOD_MS + PERIOD_MS)",
    "ALIAS": "PERIOD_MS",
    "HEX": "0x5D",
    "RATIO": "0.020f",
    "PIN": "GPIO_NUM_6",
    "CAST": "((uint16_t)7)",
    "TWICE": None,                    # defined with two values
    "TEXT": '"hello"',
}


@pytest.mark.parametrize("name, value", [
    ("PERIOD_MS", 20), ("SETTLE_MS", 100), ("ALIAS", 20), ("HEX", 0x5D),
    ("RATIO", 0.02), ("PIN", 6), ("CAST", 7),
])
def test_a_constant_is_a_number_an_alias_or_arithmetic(name, value):
    """A constant is a number an alias or arithmetic."""
    assert cd.constant(name, TABLE) == pytest.approx(value)


@pytest.mark.parametrize("name", ["TWICE", "TEXT", "MISSING"])
def test_what_is_not_one_number_is_unknown(name):
    """What is not one number is unknown."""
    assert cd.constant(name, TABLE) is None


def test_a_number_is_read_as_its_language_writes_it():
    """A number is read as its language writes it."""
    assert cd.doc_number("15,600", german=False) == 15600
    assert cd.doc_number("0.020", german=False) == pytest.approx(0.02)
    assert cd.doc_number("15 600", german=True) == 15600
    assert cd.doc_number("15.600", german=True) == 15600
    assert cd.doc_number("1.228.800", german=True) == 1228800
    assert cd.doc_number("1.500,5", german=True) == pytest.approx(1500.5)
    assert cd.doc_number("0.020", german=True) == pytest.approx(0.02)
    assert cd.doc_number("0,020", german=True) == pytest.approx(0.02)
    assert cd.doc_number("seven", german=False) == 7
    assert cd.doc_number("sieben", german=True) == 7
    assert cd.doc_number("many", german=False) is None


@pytest.fixture
def tree(tmp_path, monkeypatch):
    """A temporary tree that check_docs reads as the repository."""
    monkeypatch.setattr(cd, "REPO", tmp_path)
    return tmp_path


def facts(tree, text, fact):
    """The problems check_facts finds in @p text for one fact."""
    (tree / "Page.md").write_text(text, encoding="utf-8")
    problems = []
    cd.check_facts(problems, facts=[fact], table=TABLE)
    return problems


FACT = ("Page.md", rf"edges every {cd.N} ms and waits {cd.N} ms",
        ("PERIOD_MS", "GOOD_RUN * PERIOD_MS"))


def test_a_statement_that_agrees_passes(tree):
    """A statement that agrees passes."""
    assert facts(tree, "It edges every 20 ms and\nwaits 80 ms.", FACT) == []


def test_a_statement_that_disagrees_fails(tree):
    """A statement that disagrees fails."""
    out = facts(tree, "It edges every 25 ms and waits 80 ms.", FACT)
    assert out == ["Page.md: says 25 in 'edges every 25 ms and waits 80 "
                   "ms'; PERIOD_MS makes it 20"]


def test_a_statement_that_is_gone_fails(tree):
    """A statement that is gone fails."""
    out = facts(tree, "It edges now and then.", FACT)
    assert len(out) == 1 and out[0].startswith("Page.md: no statement")


def test_a_constant_with_two_values_fails(tree):
    """A constant with two values fails."""
    out = facts(tree, "limit 5 ms", ("Page.md", rf"limit {cd.N} ms",
                                     ("TWICE",)))
    assert out == ["Page.md: TWICE is not a constant with one value in "
                   "the tree"]


def test_a_factor_changes_the_unit(tree):
    """A factor changes the unit."""
    fact = ("Page.md", rf"after {cd.N} s", (("SETTLE_MS", 0.001),))
    assert facts(tree, "after 0.1 s", fact) == []
    assert len(facts(tree, "after 1 s", fact)) == 1


def test_every_fact_has_one_value_per_group():
    """Every fact has one value per group."""
    for page, pattern, wants in cd.FACTS:
        assert re.compile(pattern).groups == len(wants), (page, pattern)
        assert (cd.REPO / page).is_file(), page


def test_the_tree_meets_every_fact():
    """The tree meets every fact."""
    problems = []
    cd.check_facts(problems)
    assert problems == []


def test_a_register_and_a_count_are_values(tree):
    """A page's 0x number is read as hex; a count is a file's matches."""
    (tree / "a.h").write_text("A_ONE,\nA_TWO,\nB,\n", encoding="utf-8")
    fact = ("Page.md", rf"reads {cd.HEX}, (\w+) kinds",
            ("HEX", r"count a.h ^A_\w+,"))
    assert facts(tree, "It reads 0x005D, two kinds.", fact) == []
    assert len(facts(tree, "It reads 0x005C, three kinds.", fact)) == 2


def test_a_list_of_receiver_buses_is_the_table_s(tree):
    """A bus too many, or one left out, fails."""
    folder = tree / "shared" / "rxbus"
    folder.mkdir(parents=True)
    (folder / "rxbus.c").write_text(
        '[A] = { "S.BUS", 1u, 2u, 3u, 4u, false, true, true, false },\n'
        '[B] = { "IBUS", 1u, 2u, 3u, 4u, false, false, false, false },\n'
        '[C] = { "PPM", 1u, 2u, 3u, 4u, false, true, false, false },\n',
        encoding="utf-8")
    lists = [("Page.md", True, r"It lists (.+?)\."),
             ("Page.md", False, r"Of (\S+) the bytes")]
    for text, count in (("It lists S and PPM. Of iBUS the bytes", 1),
                        ("It lists PPM, SBUS. Of iBUS the bytes", 1),
                        ("Nothing", 2)):
        (tree / "Page.md").write_text(text, encoding="utf-8")
        problems = []
        cd.check_bus_lists(problems, lists=lists)
        assert len(problems) == count, problems
    problems = []
    (tree / "Page.md").write_text("It lists PPM and iBUS. Of iBUS the bytes",
                                  encoding="utf-8")
    cd.check_bus_lists(problems, lists=lists)
    assert problems == ["Page.md: 'It lists PPM and iBUS.' names other buses "
                        "than rxbus.c: PPM, S.BUS"]


def test_defines_reads_a_value_and_marks_a_conflict(tree):
    """Defines reads a value and marks a conflict."""
    (tree / "shared").mkdir()
    (tree / "firmware").mkdir()
    (tree / "shared" / "a.h").write_text(
        "#define ONE 1u /* one */\n#define TWO \\\n    (ONE + 1)\n"
        "#define GUARD\n#define BOTH 3\n", encoding="utf-8")
    (tree / "firmware" / "b.c").write_text(
        "#define BOTH 4\n#define ONE 1u // again\n", encoding="utf-8")
    table = cd.defines()
    assert table["ONE"] == "1u"
    assert cd.constant("TWO", table) == 2
    assert "GUARD" not in table
    assert table["BOTH"] is None


def rows(tree, text, name="Servo.md"):
    """The problems the constant-table check finds in a page of @p text."""
    page = tree / name
    page.write_text(text, encoding="utf-8")
    problems = []
    cd.check_constant_tables(problems, table=TABLE, docs=[page])
    return problems


def test_a_constant_row_is_held_to_its_header(tree):
    """A constant row is held to its header."""
    good = "| `PERIOD_MS` | 20 ms | the period |\n"
    assert rows(tree, good) == []
    out = rows(tree, "| `PERIOD_MS` | 25 ms | the period |\n")
    assert out == ["Servo.md:1: gives PERIOD_MS as 25; the header says 20"]


def test_a_german_constant_row_uses_a_comma(tree):
    """A German constant row uses a comma."""
    assert rows(tree, "| `RATIO` | 0,020 A | x |\n", "Servo-de.md") == []
    assert len(rows(tree, "| `RATIO` | 0,030 A | x |\n", "Servo-de.md")) == 1


def test_a_row_that_names_no_constant_is_left_alone(tree):
    """A row that names no constant is left alone."""
    assert rows(tree, "| `WAITING` | 500 ms | a label |\n") == []


CI = """
      - name: ceilings and tables
        run: python3 tools/frame_cost.py --check
"""
CEILINGS = [
    (frozenset({"frame", "sim", "supply"}), 15600),
    (frozenset({"servo"}), 17000),
    (frozenset({"servo-grip"}), 4000),
    (frozenset({"analyser", "logs", "picker"}), 1200),
    (frozenset({"a-sim", "b-sim"}), 2800),
]

HEADER = "| Modes | Ceiling (fills) | Catches |"
DOC = HEADER + """
| --- | ---: | --- |
| `frame`, `sim`, `supply` | 15,600 | a |
| `servo` | 17,000 | b |
| `servo-grip` | 4,000 | c |
| the three per-screen modes | 1,200 | d |
| the two `-sim` modes | 2,800 | e |

After the table.
"""


def ceilings(tree, doc, ci=CI, held=CEILINGS):
    """The problems the ceiling check finds in a Performance page."""
    page = tree / "Performance.md"
    page.write_text(doc, encoding="utf-8")
    problems = []
    cd.check_ceilings(problems, ci_text=ci, pages=[(page, HEADER)],
                      ceilings=held)
    return problems


def test_a_ceiling_table_that_matches_the_tool_passes(tree):
    """A ceiling table that matches the tool passes."""
    assert ceilings(tree, DOC) == []


def test_a_changed_ceiling_fails(tree):
    """A changed ceiling fails."""
    out = ceilings(tree, DOC.replace("15,600", "15,700"))
    assert out == ["Performance.md: the ceiling table gives '`frame`, "
                   "`sim`, `supply`' as 15700; frame_cost.py holds it to "
                   "15600"]


def test_a_changed_count_fails(tree):
    """A changed count fails."""
    out = ceilings(tree, DOC.replace("the three per", "the four per"))
    assert len(out) == 2            # the row fits no call; a call has no row


def test_a_mode_the_tool_holds_and_the_table_omits_fails(tree):
    """A mode the tool holds and the table omits fails."""
    out = ceilings(tree, DOC.replace("| `servo-grip` | 4,000 | c |\n", ""))
    assert out == ["Performance.md: the ceiling table has no row for "
                   "servo-grip, which frame_cost.py holds to 4000"]


def test_a_missing_table_fails(tree):
    """A missing table fails."""
    out = ceilings(tree, "no table here")
    assert out == [f"Performance.md: no table headed '{HEADER}'"]


@pytest.mark.parametrize("ci", [
    "      - name: x\n        run: true\n",
    CI.replace("run: python3", "# run: python3"),
    CI.replace("--check", "--check-doc"),
    CI.replace("--check", "servo --max-lines 17000"),
])
def test_a_ci_that_holds_no_ceiling_fails(tree, ci):
    """ci.yml has to run the tool's --check."""
    assert ceilings(tree, DOC, ci=ci) == [
        "ci.yml: no step runs tools/frame_cost.py --check, which holds the "
        "modes to their ceilings"]


def test_a_table_with_no_ceiling_in_the_tool_fails(tree):
    """A table with no ceiling in the tool fails."""
    assert ceilings(tree, DOC, held=[]) == [
        "Performance.md: has the ceiling table, and frame_cost.py holds no "
        "ceiling"]


def test_no_table_and_no_ceiling_in_the_tool_passes(tree):
    """No table and no ceiling in the tool passes."""
    assert ceilings(tree, "no table here", held=[]) == []


def test_the_tree_passes_the_new_checks():
    """The tree passes the new checks."""
    problems = []
    cd.check_constant_tables(problems)
    cd.check_ceilings(problems)
    cd.check_pin_counts(problems)
    assert problems == []


def modules_tree(tree, shared, protocols, listed, german=None):
    """The problems the module list check finds for a tree of modules.

    Args:
        tree: The temporary repository.
        shared: The folders under shared/.
        protocols: The folders under protocols/.
        listed: The modules Building.md's tree lists.
        german: Those of Building-de.md, @p listed without it.
    """
    for root, names in (("shared", shared), ("protocols", protocols)):
        for name in names:
            (tree / root / name).mkdir(parents=True)
    (tree / "docs").mkdir()
    for page, names in (("Building.md", listed),
                        ("Building-de.md",
                         listed if german is None else german)):
        (tree / "docs" / page).write_text(
            "```\n" + "".join("    %s/   text\n" % n for n in names)
            + "```\n", encoding="utf-8")
    problems = []
    cd.check_shared_modules(problems)
    return problems


def test_the_tree_lists_the_modules_of_both_roots(tree, monkeypatch):
    """The tree lists the modules of both roots."""
    monkeypatch.setattr(cd, "DOCS", tree / "docs")
    assert modules_tree(tree, ["gfx"], ["ppm"], ["gfx", "ppm"]) == []
    assert cd.shared_modules() == ["gfx", "ppm"]
    assert cd.module_dirs()["ppm"] == tree / "protocols" / "ppm"


def test_a_protocol_module_the_tree_omits_fails(tree, monkeypatch):
    """A protocol module the tree omits fails."""
    monkeypatch.setattr(cd, "DOCS", tree / "docs")
    assert modules_tree(tree, ["gfx"], ["ppm", "kst"], ["gfx", "ppm"]) == [
        "Building.md: the tree omits protocols/kst/",
        "Building-de.md: the tree omits protocols/kst/"]


def test_a_module_the_german_tree_alone_omits_fails(tree, monkeypatch):
    """The German page's tree is held to the folders by itself."""
    monkeypatch.setattr(cd, "DOCS", tree / "docs")
    assert modules_tree(tree, ["gfx"], ["ppm"], ["gfx", "ppm"], ["gfx"]) == [
        "Building-de.md: the tree omits protocols/ppm/"]


def test_one_name_in_both_roots_fails(tree, monkeypatch):
    """One name in both roots fails."""
    monkeypatch.setattr(cd, "DOCS", tree / "docs")
    out = modules_tree(tree, ["ppm"], ["ppm"], ["ppm"])
    assert out == ["protocols/ppm/ and shared/ppm/ share a name; the builds "
                   "name a module by its folder"]


def test_a_tree_without_protocols_is_read(tree, monkeypatch):
    """A tree without protocols is read."""
    monkeypatch.setattr(cd, "DOCS", tree / "docs")
    assert modules_tree(tree, ["gfx"], [], []) == [
        "Building.md: the tree omits shared/gfx/",
        "Building-de.md: the tree omits shared/gfx/"]


def compile_tables(tree, monkeypatch, german_cell):
    """The problems the compile table check finds for one module.

    Args:
        tree: The temporary repository.
        monkeypatch: Replaces the build file readers.
        german_cell: The panel cell of Building-de.md; the build files and
            the other two pages say panel, no IOmcu, host.
    """
    monkeypatch.setattr(cd, "DOCS", tree / "docs")
    monkeypatch.setattr(cd, "shared_modules", lambda: ["gfx"])
    monkeypatch.setattr(cd, "panel_modules", lambda: {"gfx"})
    monkeypatch.setattr(cd, "modules_built_by",
                        lambda cmake: set() if "iomcu" in str(cmake)
                        else {"gfx"})
    (tree / "docs").mkdir(exist_ok=True)
    for path, yes in ((tree / "docs" / "Building.md", "yes"),
                      (tree / "docs" / "Building-de.md", german_cell)):
        path.write_text("| Module | panel | iomcu | host |\n"
                        f"| `gfx` | {yes} | no | {yes} |\n",
                        encoding="utf-8")
    problems = []
    cd.check_compile_table(problems)
    return problems


def test_the_german_compile_table_is_held_to_the_build_files(tree,
                                                             monkeypatch):
    """The German compile table is held to the build files."""
    assert compile_tables(tree, monkeypatch, "ja") == []
    assert compile_tables(tree, monkeypatch, "nein") == [
        "Building-de.md: says `gfx` is compiled by none; the build files "
        "say panel, host"]


# The paths are built from pieces, so that this file holds none itself.
HOME = "/ho" + "me/"
USERS = "/Us" + "ers/"
WINDOWS = "C:" + "\\Us" + "ers\\"


def machine_paths(tree, text, allow="", name="a.md"):
    """The problems check_machine_paths finds in one file of @p text."""
    (tree / name).write_text(text, encoding="utf-8")
    (tree / "allow.txt").write_text(allow, encoding="utf-8")
    problems = []
    cd.check_machine_paths(problems, [name], tree / "allow.txt")
    return problems


@pytest.mark.parametrize("path", [HOME + "alice/work/a.json",
                                  USERS + "bob/a",
                                  WINDOWS + "carol\\a",
                                  "C:/Us" + "ers/carol/a"])
def test_a_path_of_a_persons_machine_fails(tree, path):
    """Each of the three forms of a machine path fails, with its line."""
    out = machine_paths(tree, f"x\nrun {path} now\n")
    assert len(out) == 1
    assert out[0].startswith("a.md:2: ")
    assert out[0].endswith("is a path of a person's machine")


def test_the_generic_paths_pass(tree):
    """The CI runner, placeholders, variables and folders named home pass."""
    text = "\n".join([HOME + "runner/work", HOME + "<user>/x",
                      HOME + "you/x", USERS + "username/x", HOME + "$USER/x",
                      "shared/ui/home/home.c", "/users/x.png",
                      "~" + HOME + "x"])
    assert machine_paths(tree, text) == []


def test_an_exception_needs_its_reason_and_a_file(tree):
    """A row with a reason lets a name pass.

    A row without a reason, or one that no file needs, fails.
    """
    text = f"see {HOME}dora/x\n"
    row = "a.md | dora | a fixture"
    assert machine_paths(tree, text, row + "\n") == []
    assert machine_paths(tree, text, "a.md | dora |\n")[0].startswith(
        "allow.txt:1: not `file | user name | reason`")
    assert machine_paths(tree, "clean\n", row + "\n") == [
        "allow.txt: `a.md | dora` matches no file"]


def test_the_tracked_files_hold_no_path_of_a_machine():
    """No tracked file of the repository holds one."""
    problems = []
    cd.check_machine_paths(problems)
    assert problems == []


def suite_tree(tree, status, names="gfx\n    kst_reg\n    kst_wire"):
    """The problems the suite check finds for a STATUS.md of @p status."""
    host = tree / "test" / "host"
    host.mkdir(parents=True)
    (host / "CMakeLists.txt").write_text(
        f"foreach(suite\n    {names})\nendforeach()\n")
    (tree / "STATUS.md").write_text(status, encoding="utf-8")
    problems = []
    cd.check_suites(problems)
    return problems


def test_a_floor_below_the_binaries_cmake_builds_holds(tree):
    """A suite more changes no page."""
    said = "The suite is more than 2 binaries, `test_gfx` one of them.\n"
    assert suite_tree(tree, said) == []


def test_a_floor_the_tree_does_not_reach_is_a_problem(tree):
    """More than 3 of 3 is wrong, and so is a sentence that is gone."""
    assert suite_tree(tree, "The suite is more than 3 binaries.\n") == [
        "STATUS.md: says more than 3 binaries; the tree has 3"]
    problems = []
    (tree / "STATUS.md").write_text("Many.\n", encoding="utf-8")
    cd.check_suites(problems)
    [problem] = problems
    assert problem.startswith("STATUS.md: no sentence matches")


def test_a_suite_cmake_does_not_build_is_a_problem(tree):
    """A page that keeps the name of a removed suite."""
    assert suite_tree(tree, "More: more than 2 binaries, `test_gone`.\n") == [
        "STATUS.md: names test_gone, which CMake does not build"]


@pytest.mark.parametrize("names, problem", [
    ("kst_reg\n    gfx\n    kst_wire", "not one name a line, sorted"),
    ("gfx kst_reg\n    kst_wire", "not one name a line, sorted"),
    ("gfx\n    gfx\n    kst_wire", "names gfx twice")])
def test_the_list_of_the_suites_is_sorted_one_a_line(tree, names, problem):
    """Two branches that add a suite each write different lines."""
    [found] = suite_tree(tree, "It is more than 1 binaries.\n", names)
    assert problem in found


def test_the_status_page_has_a_limit_of_words(tree):
    """Table bars are no words; one word over the limit is a problem."""
    (tree / "STATUS.md").write_text("| a | b | c |\n", encoding="utf-8")
    problems = []
    cd.check_status_size(problems, limit=3)
    assert problems == []
    cd.check_status_size(problems, limit=2)
    [problem] = problems
    assert problem.startswith("STATUS.md: 3 words, the limit is 2;")


def test_a_count_of_one_prefix_is_checked(tree):
    """A count of one prefix is checked."""
    out = suite_tree(
        tree, "More than 1: more than 1 binaries. Of the 5 `test_kst_*` "
        "binaries.\n")
    assert out == ["STATUS.md: says 5 test_kst_* binaries; CMake builds 2"]


def test_the_floors_of_the_language_pages(tree, monkeypatch):
    """Entries, options and views, with the separator of each language."""
    monkeypatch.setattr(cd, "DOCS", tree / "docs")
    monkeypatch.setattr(cd, "IMG", tree / "docs" / "img")
    monkeypatch.setattr(cd, "text_counts", lambda: (1500, 40, 1))
    monkeypatch.setattr(cd, "render_ui_views", lambda: 1100)
    for lang in ("img", "img/de"):
        (tree / "docs" / lang).mkdir(parents=True)
        (tree / "docs" / lang / "a.png").touch()
    (tree / "STATUS.md").write_text("more than 1 committed screenshots\n")
    en = ("draws more than 1,000 views; more than 1,400\nentries with an ID "
          "and more than 30 options\n")
    de = ("zeichnet mehr als 1.000 Ansichten; mehr\nals 1.500 Einträge mit "
          "ID und mehr als 30 Optionen\n")
    (tree / "docs" / "Language.md").write_text(en, encoding="utf-8")
    (tree / "docs" / "Language-de.md").write_text(de, encoding="utf-8")
    problems = []
    cd.check_text_counts(problems)
    cd.check_screenshot_count(problems)
    assert problems == [
        "Language-de.md: says more than 1.500 entries; the tree has 1500"]
    (tree / "docs" / "img" / "b.png").touch()
    problems = []
    cd.check_screenshot_count(problems)
    assert problems == ["docs/img/de: no German b.png"]


def test_the_figures_are_printed(capsys):
    """What a page gives as a floor."""
    assert cd.main(["--figures"]) == 0
    out = capsys.readouterr().out
    assert re.search(r"^ *\d{4,} binaries of the host suite$", out, re.M)
    assert "texts with an ID" in out


def test_spdx_covers_the_tool_scripts(tree):
    """SPDX covers the tool scripts."""
    for rel, text in (("shared/a.c", "/* SPDX-License-Identifier: MIT */\n"),
                      ("tools/ok.py", "# SPDX-License-Identifier: MIT\n"),
                      ("tools/bad.py", "x = 1\n"),
                      ("tools/bad.js", "const x = 1;\n"),
                      ("tools/data.json", "{}\n"),
                      ("test/tools/bad.py", "x = 1\n"),
                      ("test/tools/__pycache__/c.py", "x = 1\n")):
        f = tree / rel
        f.parent.mkdir(parents=True, exist_ok=True)
        f.write_text(text)
    problems = []
    cd.check_spdx(problems)
    assert sorted(problems) == [
        "test/tools/bad.py has no SPDX-License-Identifier",
        "tools/bad.js has no SPDX-License-Identifier",
        "tools/bad.py has no SPDX-License-Identifier"]


def test_what_a_build_leaves_in_the_tree_is_not_read(tree):
    """A build tree, fetched components and the C6's copied project."""
    for folder in ("firmware/c6/slave/main", "firmware/panel/build-x",
                   "firmware/panel/managed_components/a",
                   "firmware/node/slave"):
        path = tree / folder / "x.c"
        path.parent.mkdir(parents=True)
        path.write_text("#define SOME_LIMIT 3\n")
    (tree / "shared").mkdir(exist_ok=True)
    problems = []
    cd.check_spdx(problems)
    assert problems == [
        "firmware/node/slave/x.c has no SPDX-License-Identifier"]
    (tree / "firmware/node/slave/x.c").write_text("#define SOME_LIMIT 4\n")
    assert cd.defines()["SOME_LIMIT"] == "4"


def sdk_tree(tree, **change):
    """The CI files and pages that agree on pico-sdk 2.3.0 and ESP-IDF v6.1.

    The workflows and the build and performance pages, agreeing on
    pico-sdk 2.3.0 and ESP-IDF v6.1, the panel job named as the ruleset
    requires it, unless a name in @p change
    replaces its text.
    """
    files = {
        ".github/workflows/ci.yml":
            "env:\n  PICO_SDK_TAG: '2.3.0'\n"
            "    name: Panel (ESP-IDF v6.1, ESP32-P4)${{ x && ' y' || '' }}\n"
            "    name: IOmcu (pico-sdk 2.3.0)\n",
        ".github/workflows/iomcu.yml":
            "env:\n  PICO_SDK_TAG: '2.3.0'\n",
        ".github/workflows/panel.yml":
            "          esp_idf_version: v6.1\n"
            "          esp_idf_version: v6.1\n",
        ".github/workflows/rpbb.yml":
            "env:\n  PICO_SDK_TAG: '2.3.0'\n"
            "    name: rpbb (pico-sdk 2.3.0)\n",
        "docs/Building.md":
            "| pico-sdk | 2.0 or newer | CI builds 2.3.0 |\n"
            "CI builds v6.1\n"
            "IOmcu build on pico-sdk 2.3.0 with\n",
        "docs/Building-de.md":
            "| pico-sdk | 2.0 oder neuer | CI baut 2.3.0 |\n"
            "CI baut v6.1\n"
            "IOmcu-Build mit pico-sdk 2.3.0 mit\n",
        "docs/Performance.md": "the image CI builds, pico-sdk 2.3.0 with\n",
        "docs/Performance-de.md": "Image, das CI baut, pico-sdk 2.3.0 mit\n",
    }
    for rel, text in files.items():
        for old, new in change.get(rel, ()):
            assert old in text
            text = text.replace(old, new)
        f = tree / rel
        f.parent.mkdir(parents=True, exist_ok=True)
        f.write_text(text, encoding="utf-8")
    problems = []
    cd.check_sdk_tags(problems)
    return problems


def test_sdk_tags_that_agree_pass(tree):
    """SDK tags that agree pass."""
    assert sdk_tree(tree) == []


@pytest.mark.parametrize("rel, old, new, said", [
    (".github/workflows/iomcu.yml", "'2.3.0'", "'2.3.1'",
     "iomcu.yml PICO_SDK_TAG says pico-sdk 2.3.1"),
    (".github/workflows/rpbb.yml", "'2.3.0'", "'2.3.1'",
     "rpbb.yml PICO_SDK_TAG says pico-sdk 2.3.1"),
    (".github/workflows/rpbb.yml", "(pico-sdk 2.3.0)", "(pico-sdk 2.2.0)",
     "rpbb.yml job name says pico-sdk 2.2.0"),
    ("docs/Building.md", "CI builds 2.3.0", "CI builds 2.2.0",
     "Building.md requirements says pico-sdk 2.2.0"),
    ("docs/Building-de.md", "mit pico-sdk 2.3.0", "mit pico-sdk 2.4.0",
     "Building-de.md CI row says pico-sdk 2.4.0"),
    ("docs/Performance.md", "pico-sdk 2.3.0", "pico-sdk 2.1.0",
     "Performance.md says pico-sdk 2.1.0"),
    (".github/workflows/ci.yml", "(pico-sdk 2.3.0)", "(pico-sdk 2.0.0)",
     "ci.yml job name says pico-sdk 2.0.0"),
    ("docs/Building-de.md", "CI baut v6.1", "CI baut v5.5.3",
     "Building-de.md says ESP-IDF v5.5.3"),
    ("docs/Building.md", "CI builds v6.1", "CI builds v5.5",
     "Building.md says ESP-IDF v5.5;"),
    (".github/workflows/ci.yml", "Panel (ESP-IDF v6.1,",
     "Panel (ESP-IDF v5.5.5,",
     "the ci.yml panel job is named 'Panel (ESP-IDF v5.5.5, ESP32-P4)'; the "
     "ruleset requires 'Panel (ESP-IDF v6.1, ESP32-P4)'"),
])
def test_a_copy_that_differs_is_named(tree, rel, old, new, said):
    """A copy that differs is named."""
    out = sdk_tree(tree, **{rel: [(old, new)]})
    assert len(out) == 1 and said in out[0]


@pytest.mark.parametrize("rel, old, new", [
    ("docs/Building.md", "CI builds v6.1", "CI builds the newest"),
    ("docs/Building-de.md", "CI baut v6.1", "CI baut das neueste"),
])
def test_a_page_without_the_esp_idf_statement_is_named(tree, rel, old, new):
    """A page without the ESP-IDF statement is named."""
    out = sdk_tree(tree, **{rel: [(old, new)]})
    page = rel.split("/")[-1]
    assert len(out) == 1 and f"ESP-IDF statement in {page}" in out[0]


def test_two_esp_idf_versions_in_ci_are_named(tree):
    """The build without the injector names the same ESP-IDF as the first."""
    ci = {".github/workflows/panel.yml": [
        ("          esp_idf_version: v6.1\n"
         "          esp_idf_version: v6.1\n",
         "          esp_idf_version: v6.1\n"
         "          esp_idf_version: v5.5.3\n")]}
    out = sdk_tree(tree, **ci)
    assert out == ["SDK tags: panel.yml builds the panel with 2 ESP-IDF "
                   "versions (v5.5.3, v6.1); it names one"]


def test_a_ci_without_a_panel_build_is_named(tree):
    """A CI without a panel build is named."""
    ci = {".github/workflows/panel.yml": [
        ("          esp_idf_version: v6.1\n"
         "          esp_idf_version: v6.1\n", "")]}
    assert sdk_tree(tree, **ci)[0].endswith("(none); it names one")


def test_the_tree_holds_the_sdk_tags():
    """The tree holds the SDK tags."""
    problems = []
    cd.check_sdk_tags(problems)
    assert problems == []


def test_only_a_help_image_block_counts_a_view_as_shown(tmp_path, monkeypatch):
    """Only a help image block counts a view as shown."""
    help_root, img = tmp_path / "help", tmp_path / "img"
    for lang in ("en", "de"):
        (help_root / lang).mkdir(parents=True)
    (img / "de").mkdir(parents=True)
    head = "---\nscreen: none\ntitle: T\norder: 1\n---\n\n"
    (help_root / "en" / "a.md").write_text(
        head + "Text with `](view:motor)` and ](view:servo) in prose.\n\n"
        "![The motor](view:motor-table)\n", encoding="utf-8")
    monkeypatch.setattr(cd, "HELP", help_root)
    monkeypatch.setattr(cd, "IMG", img)
    shown = {p.name for p in cd.help_images()}
    assert shown == {"motor-table.png"}


def test_a_source_without_a_licence_line_fails(tree):
    """A source file of the tree without its SPDX line is reported."""
    src = tree / "firmware" / "panel" / "main"
    src.mkdir(parents=True)
    (src / "a.c").write_text("int a;\n", encoding="utf-8")
    problems = []
    cd.check_spdx(problems)
    assert problems == [
        "firmware/panel/main/a.c has no SPDX-License-Identifier"]


def test_registry_components_are_not_held_to_the_licence_line(tree):
    """Files under managed_components/ are the registry's, not the tree's."""
    fetched = (tree / "firmware" / "panel" / "managed_components"
               / "espressif__esp_hosted")
    fetched.mkdir(parents=True)
    (fetched / "protobuf-c.c").write_text("int b;\n", encoding="utf-8")
    problems = []
    cd.check_spdx(problems)
    assert problems == []


def _render_ui_stub(tree, body):
    tools = tree / "tools"
    tools.mkdir()
    (tools / "render_ui.py").write_text(body, encoding="utf-8")


def test_views_built_by_code_are_counted(tree):
    """FIT_ONLY.update() and a comprehension add views no literal key shows."""
    _render_ui_stub(tree, (
        'SCREENS = {"a": 1, "b": 2}\n'
        'FIT_ONLY = {"c": 3}\n'
        'FIT_ONLY.update({f"cat-{i}": 4 for i in range(1, 5)})\n'))
    assert cd.render_ui_views() == 2 + 1 + 4


def test_a_view_named_in_both_tables_counts_once(tree):
    """--fit draws a name once even when SCREENS and FIT_ONLY both list it."""
    _render_ui_stub(tree, 'SCREENS = {"a": 1, "b": 2}\nFIT_ONLY = {"b": 3}\n')
    assert cd.render_ui_views() == 2


def test_a_renderer_without_a_screens_table_has_no_count(tree):
    """A renderer without a screens table has no count."""
    _render_ui_stub(tree, "FIT_ONLY = {}\n")
    assert cd.render_ui_views() == -1


def test_the_view_count_is_what_the_renderer_draws():
    """The count equals the tables render_ui.py --fit takes, cats included."""
    import render_ui
    literal = cd.render_ui_views()
    assert literal == len({**render_ui.SCREENS, **render_ui.FIT_ONLY})
    assert literal > 422 + 114


def test_the_german_web_help_is_among_the_quoted_label_pages():
    """docs/*-de.md, README-de.md and every page of help/content/de."""
    names = [name for _, name in cd.german_pages()]
    help_de = sorted(p.name for p in
                     (cd.REPO / "help" / "content" / "de").glob("*.md"))
    assert help_de
    assert [n for n in names if n.startswith("help/")] == [
        f"help/content/de/{name}" for name in help_de]
    assert "README-de.md" in names and "Building-de.md" in names
    assert "Building.md" not in names


def test_an_english_label_quoted_in_the_german_help_fails(tree, monkeypatch):
    """A German help page that quotes the English of a label is reported."""
    monkeypatch.setattr(cd, "DOCS", tree / "docs")
    monkeypatch.setattr(cd, "string_pairs",
                        lambda: [("SUPPLY ON", "SPANNUNG EIN")])
    (tree / "docs").mkdir(exist_ok=True)
    (tree / "README-de.md").write_text("Die Bench.\n", encoding="utf-8")
    help_de = tree / "help" / "content" / "de"
    help_de.mkdir(parents=True)
    (help_de / "supply.md").write_text(
        "Taste `SUPPLY ON` 2s halten.\n\nDann `SPANNUNG EIN`.\n",
        encoding="utf-8")
    (tree / "help" / "content" / "en").mkdir()
    (tree / "help" / "content" / "en" / "supply.md").write_text(
        "Hold `SUPPLY ON` for 2s.\n", encoding="utf-8")
    problems = []
    cd.check_quoted_labels(problems)
    assert problems == [
        "help/content/de/supply.md:1: quotes `SUPPLY ON`, which the screen "
        "shows as `SPANNUNG EIN`"]


def test_a_whole_german_text_with_a_label_start_passes(tree, monkeypatch):
    """A German quote that is a whole screen text is no label quote."""
    monkeypatch.setattr(cd, "DOCS", tree / "docs")
    monkeypatch.setattr(cd, "string_pairs", lambda: [
        ("PULSE %s", "PULS %s"),
        ("PULSE LOWER is low.", "PULSE LOWER liegt zu tief."),
        ("SUPPLY ON", "SPANNUNG EIN")])
    (tree / "docs").mkdir(exist_ok=True)
    (tree / "README-de.md").write_text("Die Bench.\n", encoding="utf-8")
    help_de = tree / "help" / "content" / "de"
    help_de.mkdir(parents=True)
    (help_de / "supply.md").write_text(
        "Zeile `PULSE LOWER liegt zu tief.` und `PULSE UPPER` und "
        "`SUPPLY ON`.\n", encoding="utf-8")
    (tree / "help" / "content" / "en").mkdir()
    problems = []
    cd.check_quoted_labels(problems)
    assert problems == [
        "help/content/de/supply.md:1: quotes `PULSE UPPER`, which the "
        "screen shows as `PULS %s`",
        "help/content/de/supply.md:1: quotes `SUPPLY ON`, which the screen "
        "shows as `SPANNUNG EIN`"]


def test_a_backtick_in_double_backticks_ends_no_quote(tree, monkeypatch):
    """A label quoted after a span that holds one backtick is still read."""
    monkeypatch.setattr(cd, "DOCS", tree / "docs")
    page = tree / "docs" / "Keys-de.md"
    page.parent.mkdir(exist_ok=True)
    page.write_text("Die Zeichen `` ` { | } ~ ``. `abc` und\n`SUPPLY`.\n",
                    encoding="utf-8")
    assert [(line, quote) for line, quote, _ in cd.quoted_spans(page)] == [
        (1, "abc"), (2, "SUPPLY")]


HEAD = ("#define RCBENCH_VERSION_MAJOR 0\n#define RCBENCH_VERSION_MINOR 24\n"
        "#define RCBENCH_VERSION_PATCH 0\n")


def test_the_header_version_carries_the_rc():
    """RCBENCH_VERSION_RC N > 0 adds -rcN; 0 adds nothing; none is named."""
    assert cd.header_version(HEAD + "#define RCBENCH_VERSION_RC 0\n") == (
        "0.24.0", "")
    assert cd.header_version(HEAD + "#define RCBENCH_VERSION_RC 1\n") == (
        "0.24.0-rc1", "")
    assert cd.header_version(HEAD) == (None, "RCBENCH_VERSION_RC")


def test_the_changelog_heading_may_name_an_rc():
    """The first "## X.Y.Z[-rcN] - " heading is the newest release."""
    log = "# Changelog\n\n## Unreleased\n\n## 0.24.0-rc1 - 2026-12-05\n" \
          "\n## 0.23.18 - 2026-11-27\n"
    assert cd.changelog_version(log) == "0.24.0-rc1"
    assert cd.changelog_version("## 0.23.18 - 2026-11-27\n") == "0.23.18"
    assert cd.changelog_version("## 0.24.0-rc0 - x\n") is None
    assert cd.changelog_version("## Unreleased\n") is None


def test_home_links_every_page_of_its_language(tmp_path, monkeypatch):
    """A page its language's Home does not link is a problem, by name."""
    monkeypatch.setattr(cd, "DOCS", tmp_path)
    for name in ("One.md", "One-de.md", "Two.md", "Two-de.md", "_Sidebar.md"):
        (tmp_path / name).write_text("x\n", encoding="utf-8")
    (tmp_path / "Home.md").write_text("[a](One.md#part) [b](Two.md)\n",
                                      encoding="utf-8")
    (tmp_path / "Home-de.md").write_text("[a](One-de.md) [b](Two.md)\n",
                                         encoding="utf-8")
    problems: list[str] = []
    cd.check_home(problems)
    assert problems == ["Home-de.md does not link Two-de.md"]


def readme_folders(tree, monkeypatch, folders, en, de):
    """The problems check_readme_folders finds for two pages."""
    monkeypatch.setattr(cd, "top_folders", lambda: folders)
    (tree / "README.md").write_text(en, encoding="utf-8")
    (tree / "README-de.md").write_text(de, encoding="utf-8")
    problems = []
    cd.check_readme_folders(problems)
    return problems


def test_a_readme_with_a_row_for_every_folder_passes(tree, monkeypatch):
    """Both READMEs list every tracked top-level folder."""
    page = ("| Folder | Holds |\n| --- | --- |\n"
            "| `docs/` | x |\n| `tools/` | y |\n")
    assert readme_folders(tree, monkeypatch, ["docs", "tools"], page,
                          page) == []


def test_a_folder_the_table_omits_fails_in_the_page_that_omits_it(
        tree, monkeypatch):
    """The omitted folder is named with its page."""
    both = "| `docs/` | x |\n| `tools/` | y |\n"
    out = readme_folders(tree, monkeypatch, ["docs", "tools"], both,
                         "| `docs/` | x |\n")
    assert out == ["README-de.md: the folder table omits tools/"]


def test_a_row_for_a_folder_git_does_not_track_fails(tree, monkeypatch):
    """A row of a folder that is gone fails."""
    page = "| `docs/` | x |\n| `old/` | y |\n"
    out = readme_folders(tree, monkeypatch, ["docs"], page, page)
    assert out == ["README.md: the folder table has old/, which git does not "
                   "track", "README-de.md: the folder table has old/, which "
                   "git does not track"]


def test_the_tracked_folders_have_no_dot_folder():
    """.github is not a folder of the table."""
    assert ".github" not in cd.top_folders()
    assert "tools" in cd.top_folders()


def test_the_cells_of_a_table_are_read_by_their_unescaped_bars():
    """A cell inside a fenced block and an escaped bar are no cell, no bar."""
    text = ("| a | b \\| c |\n| --- | --- |\n```\n| x | y |\n```\n"
            "text | not a row\n| d |\n")
    assert cd.table_cells(text) == [(1, "a"), (1, "b \\| c"), (2, "---"),
                                    (2, "---"), (7, "d")]


def test_a_table_cell_over_the_limit_fails_with_its_line(tmp_path):
    """The limit holds for the pages named; the limit itself passes."""
    page = tmp_path / "docs" / "L.md"
    page.parent.mkdir()
    page.write_text("| a | b |\n| --- | --- |\n"
                    f"| 0x01 | {'x' * 600} |\n| 0x02 | {'x' * 601} |\n"
                    "ordinary text " + "y" * 900 + "\n", encoding="utf-8")
    problems = []
    cd.check_table_cells(problems, ("docs/L.md",), 600, tmp_path)
    assert problems == ["docs/L.md:4: a table cell of 601 characters, over "
                        "600: put the rest under the table"]


def test_the_link_pages_keep_their_cells_short():
    """The pages and the limit of the tree."""
    assert cd.CELL_PAGES == ("docs/Link.md", "docs/Link-de.md")
    problems = []
    cd.check_table_cells(problems)
    assert problems == []
