"""coverage.py: the measurement covers every source.

Every source under shared/, every protocol core and every node firmware file
with a host test is in the measurement, and the README figure is rendered
from it.

SPDX-License-Identifier: MIT
"""

import json
import sys

import pytest

import coverage as cov

SOURCES = ["shared/a/a.c", "shared/a/table.c"]
TRACKED = ["shared/a/a.c"]
DATA = {"shared/a/table.c"}


def problems(sources=SOURCES, tracked=TRACKED, data=DATA,
             compiled=("a.c", "table.c"), counted=("a.c",), with_code=(),
             no_test=()):
    """The completeness problems for the given source lists."""
    return cov.completeness(list(sources), list(tracked), set(data),
                            set(compiled), set(counted), set(with_code),
                            set(no_test))


def test_a_complete_measurement_has_no_problem():
    """A complete measurement has no problem."""
    assert problems() == []


def test_a_source_in_neither_list_fails():
    """A source in neither list fails."""
    out = problems(sources=SOURCES + ["shared/a/new.c"],
                   compiled=("a.c", "table.c", "new.c"))
    assert len(out) == 1
    assert out[0].startswith("shared/a/new.c is in no CMakeLists.txt")


def test_a_source_the_suite_does_not_compile_fails():
    """A source the suite does not compile fails."""
    out = problems(compiled=("table.c",), counted=())
    assert out == ["shared/a/a.c is not compiled into the host suite: the "
                   "build has no .gcno for it"]


def test_a_tracked_source_without_counters_fails():
    """A tracked source without counters fails."""
    out = problems(counted=())
    assert out == ["shared/a/a.c has no counters: no test links code from "
                   "it, and it is measured at 0%"]


def test_a_table_that_holds_a_function_fails():
    """A table that holds a function fails."""
    out = problems(with_code=("table.c",))
    assert out == ["shared/a/table.c is in DATA_ONLY and holds a function; "
                   "move it to TRACKED"]


def test_a_listed_file_that_is_gone_fails():
    """A listed file that is gone fails."""
    out = problems(tracked=TRACKED + ["shared/a/gone.c"])
    assert out == ["shared/a/gone.c is listed in tools/coverage.py and is "
                   "not in the tree"]


def test_a_file_in_both_lists_fails():
    """A file in both lists fails."""
    out = problems(data=DATA | {"shared/a/a.c"})
    assert "shared/a/a.c is in TRACKED and in DATA_ONLY" in out


def test_two_sources_of_one_name_fail():
    """Two sources of one name fail."""
    out = problems(sources=SOURCES + ["shared/b/a.c"],
                   tracked=TRACKED + ["shared/b/a.c"])
    assert out[0].startswith(
        "two sources in the measurement are named a.c")


def test_a_core_of_the_same_name_as_a_shared_source_fails():
    """A core of the same name as a shared source fails."""
    out = problems(sources=SOURCES + ["protocols/p/a.c"],
                   tracked=TRACKED + ["protocols/p/a.c"])
    assert out[0].startswith(
        "two sources in the measurement are named a.c")


def test_a_protocol_core_in_neither_list_fails():
    """A protocol core in neither list fails."""
    out = problems(sources=SOURCES + ["protocols/p/p.c"],
                   compiled=("a.c", "table.c", "p.c"))
    assert len(out) == 1
    assert out[0].startswith("protocols/p/p.c is in no CMakeLists.txt")


NODE = "firmware/node/main/node_x.c"


def test_a_node_file_no_suite_compiles_fails():
    """A new node file asks for a host test or an entry in NO_HOST_TEST."""
    out = problems(sources=SOURCES + [NODE], tracked=TRACKED + [NODE])
    assert out == [f"{NODE} is not compiled into the host suite: the build "
                   "has no .gcno for it (without a host test it belongs in "
                   "NO_HOST_TEST)"]
    assert problems(sources=SOURCES + [NODE], no_test=(NODE,)) == []


def test_a_node_file_with_a_test_leaves_the_list_of_those_without():
    """NO_HOST_TEST cannot hide a file a suite compiles."""
    out = problems(sources=SOURCES + [NODE], no_test=(NODE,),
                   compiled=("a.c", "table.c", "node_x.c"))
    assert out == [f"{NODE} is in NO_HOST_TEST and a suite compiles it; "
                   "take it out of the list"]


def test_a_node_file_that_is_gone_leaves_the_list():
    """NO_HOST_TEST names files of the tree only."""
    assert problems(no_test=(NODE,)) == [
        f"{NODE} is listed in tools/coverage.py and is not in the tree"]


def report(tmp_path, counts, name="node_x.c"):
    """One object's gcov report: line -> count of @p name."""
    return {"current_working_directory": str(tmp_path), "files": [
        {"file": name, "lines": [{"line_number": n, "count": c}
                                 for n, c in counts.items()]},
        {"file": "other.h", "lines": [{"line_number": 1, "count": 9}]}]}


def test_a_line_counts_when_one_suite_runs_it(tmp_path):
    """The objects of one file add up, over the lines any of them has."""
    merged = cov.merge_lines(
        [report(tmp_path, {1: 1, 2: 0, 3: 0}),
         report(tmp_path, {1: 0, 2: 4, 9: 0})], tmp_path / "node_x.c")
    assert merged == {1: 1, 2: 4, 3: 0, 9: 0}


def test_every_object_of_a_name_is_found(tmp_path, monkeypatch):
    """A node file has one object in each suite that compiles it."""
    for suite in ("test_a.dir", "test_b.dir"):
        (tmp_path / suite).mkdir()
        (tmp_path / suite / "node_x.c.gcda").write_text("")
    monkeypatch.setattr(cov, "BUILD_DIR", tmp_path)
    assert [p.parent.name for p in cov.build_files(".gcda")["node_x.c"]] == [
        "test_a.dir", "test_b.dir"]


def test_a_pin_driver_is_not_a_source_of_the_measurement(tmp_path,
                                                         monkeypatch):
    """A pin driver is not a source of the measurement."""
    for name in ("shared/a/a.c", "protocols/p/p.c", "protocols/p/deep/q.c",
                 "protocols/p/rp2350/p_pin.c",
                 "protocols/p/rp2350/deep/r.c"):
        path = tmp_path / name
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_text("int x;\n")
    monkeypatch.setattr(cov, "REPO", tmp_path)
    monkeypatch.setattr(cov, "SHARED", tmp_path / "shared")
    monkeypatch.setattr(cov, "PROTOCOLS", tmp_path / "protocols")
    assert cov.library_sources() == [
        "protocols/p/deep/q.c", "protocols/p/p.c", "shared/a/a.c"]


def test_a_tree_without_protocols_still_lists_shared(tmp_path, monkeypatch):
    """A tree without protocols still lists shared."""
    (tmp_path / "shared" / "a").mkdir(parents=True)
    (tmp_path / "shared" / "a" / "a.c").write_text("int x;\n")
    monkeypatch.setattr(cov, "REPO", tmp_path)
    monkeypatch.setattr(cov, "SHARED", tmp_path / "shared")
    monkeypatch.setattr(cov, "PROTOCOLS", tmp_path / "protocols")
    assert cov.library_sources() == ["shared/a/a.c"]


def test_the_lists_name_every_source_in_the_tree():
    """TRACKED and DATA_ONLY together are the C files of the measurement.

    The files are those under shared/ and the protocol cores.
    """
    listed = set(cov.TRACKED) | cov.DATA_ONLY | cov.NO_HOST_TEST
    assert listed == set(cov.library_sources() + cov.firmware_sources())
    assert not set(cov.TRACKED) & cov.NO_HOST_TEST
    assert len(cov.TRACKED) == len(set(cov.TRACKED))


RESULTS = {
    "shared/a/a.c": {"percent": 90.0, "lines": 1000, "covered": 900},
    "shared/a/b.c": {"percent": 100.0, "lines": 2345, "covered": 2345},
}


def test_the_english_figure():
    """The English figure."""
    assert cov.render_readme(97, "en") == (
        "\nHost-suite line coverage of `shared/`, `protocols/` and the files "
        "of the node and rpbb firmware with a host test: **97%**. CI "
        "fails below 94% in total or below 85% in any file, and when "
        "this figure is more than 1 percentage point from the "
        "measurement. The table per file is in the summary of each CI run "
        "and in its `coverage` artifact.\n")


def test_the_german_figure():
    """The German figure."""
    text = cov.render_readme(97, "de")
    assert "**97%**. CI schlägt unter 94% gesamt oder unter 85% in " in text
    assert "um mehr als 1 Prozentpunkt von der Messung abweicht" in text


def test_the_table_totals_its_rows(monkeypatch):
    """The table totals its rows."""
    monkeypatch.setattr(cov, "TRACKED", list(RESULTS))
    table = cov.render(RESULTS)
    assert "| `shared/a/a.c` | 1000 | 900 | 90.0% | | |\n" in table
    assert "| **total** | **3345** | **3245** | **97.0%** | | |\n" in table
    assert cov.total_percent(RESULTS) == pytest.approx(97.01, abs=0.01)


def test_splice_replaces_what_is_between_the_markers():
    """Splice replaces what is between the markers."""
    text = "a\n<!-- coverage:start -->old<!-- coverage:end -->\nb\n"
    assert cov.splice(text, "\nnew\n", "x") == (
        "a\n<!-- coverage:start -->\nnew\n<!-- coverage:end -->\nb\n")


def test_splice_stops_without_the_markers():
    """Splice stops without the markers."""
    with pytest.raises(SystemExit):
        cov.splice("no markers", "x", "README.md")


def test_both_readmes_carry_the_markers():
    """Both readmes carry the markers."""
    for path in cov.READMES.values():
        text = path.read_text(encoding="utf-8")
        assert cov.START in text and cov.END in text


def test_numbers_that_cover_exactly_the_tracked_files_match(monkeypatch):
    """Numbers that cover exactly the tracked files match."""
    monkeypatch.setattr(cov, "TRACKED", list(RESULTS))
    assert cov.tracked_mismatch(RESULTS) == []


def test_a_tracked_file_without_numbers_is_named(monkeypatch):
    """A tracked file without numbers is named."""
    monkeypatch.setattr(cov, "TRACKED", list(RESULTS) + ["shared/c/c.c"])
    assert cov.tracked_mismatch(RESULTS) == [
        "shared/c/c.c is in TRACKED and not in the numbers"]


def test_numbers_for_an_untracked_file_are_named(monkeypatch):
    """Numbers for an untracked file are named."""
    monkeypatch.setattr(cov, "TRACKED", list(RESULTS)[:1])
    assert cov.tracked_mismatch(RESULTS) == [
        f"{list(RESULTS)[1]} is in the numbers and not in TRACKED"]


def readme(percent, lang="en"):
    """A README of @p lang that states @p percent."""
    return (f"a\n{cov.START}{cov.render_readme(percent, lang)}{cov.END}\n"
            "b\n")


@pytest.mark.parametrize("total, passes", [
    (97.0, True), (96.99, False), (97.7, True), (98.3, True), (99.0, True),
    (99.01, False), (94.0, False), (100.0, False)])
def test_a_figure_may_be_one_point_off_and_no_more(total, passes):
    """98% stands for a measurement from 97.0% to 99.0%."""
    problem = cov.readme_problem(readme(98), "en", total, "README.md")
    assert (problem is None) is passes
    if not passes:
        assert problem == (f"README.md states 98% coverage; {total:.2f}% is "
                           "measured, more than 1 percentage point away")


@pytest.mark.parametrize("total", [94.0, 96.5, 97.49, 97.5, 98.499, 100.0])
@pytest.mark.parametrize("move", [-0.3, 0.3])
def test_a_figure_just_written_holds_a_move_of_0_3_points(total, move):
    """The rounded figure stays valid when coverage moves by 0.3 points."""
    text = readme(round(total))
    assert cov.readme_problem(text, "en", total + move, "x") is None


def test_a_slow_fall_cannot_pass_without_a_lower_figure():
    """0.3 points a change: every point lost takes a commit to the READMEs."""
    total, stated, lowered = 98.0, 98, []
    while total >= cov.MIN_TOTAL_COVERAGE:
        if cov.readme_problem(readme(stated), "en", total, "x"):
            stated = round(total)
            lowered.append(stated)
        total -= 0.3
    assert lowered == [97, 96, 95]


@pytest.mark.parametrize("change", [
    ("**98%**", "**98.0%**"), ("**98%**", "98%"), ("below 94%", "below 90%"),
    ("below 85%", "below 80%"), ("artifact.", "artifact, mostly.")])
def test_a_changed_text_around_the_figure_fails(change):
    """The floors and the wording are the ones the tool writes."""
    text = readme(98)
    assert change[0] in text
    assert cov.readme_problem(text.replace(*change), "en", 98.0, "x")


def test_the_tree_states_the_figure_in_the_tools_words():
    """Each README's text is the tool's, whatever its percent."""
    for lang, path in cov.READMES.items():
        text = path.read_text(encoding="utf-8")
        stated = int(cov.STATED_RE.search(cov.block(text, "x")).group(1))
        assert cov.readme_problem(text, lang, stated, path.name) is None


def test_the_status_page_holds_no_coverage_table():
    """The table per file is an artifact, not a page."""
    text = (cov.REPO / "STATUS.md").read_text(encoding="utf-8")
    assert cov.START not in text
    assert "| File | Lines | Covered | Coverage |" not in text


def scratch(tmp_path, monkeypatch, results, percent):
    """A tree whose READMEs state @p percent, and @p results as numbers."""
    monkeypatch.setattr(cov, "TRACKED", list(results))
    numbers = tmp_path / "coverage.json"
    numbers.write_text(json.dumps({"files": results}))
    readmes = {}
    for lang in cov.READMES:
        path = tmp_path / f"README-{lang}.md"
        path.write_text(readme(percent, lang), encoding="utf-8")
        readmes[lang] = path

    def no_build():
        raise AssertionError("--from-json builds nothing")

    monkeypatch.setattr(cov, "REPO", tmp_path)
    monkeypatch.setattr(cov, "BRANCH_LOW", {})
    monkeypatch.setattr(cov, "READMES", readmes)
    monkeypatch.setattr(cov, "build_and_run", no_build)
    monkeypatch.setattr(cov, "measure", no_build)
    return numbers, readmes


def run_main(monkeypatch, *args):
    """cov.main() with @p args on the command line."""
    monkeypatch.setattr(sys, "argv", ["coverage.py", *map(str, args)])
    return cov.main()


def test_from_json_writes_the_figure_and_the_table(tmp_path, monkeypatch):
    """--from-json writes both READMEs and the table without measuring."""
    numbers, readmes = scratch(tmp_path, monkeypatch, RESULTS, 50)
    table = tmp_path / "coverage.md"
    assert run_main(monkeypatch, "--from-json", numbers,
                    "--table", table) == 0
    for lang, path in readmes.items():
        assert path.read_text(encoding="utf-8") == readme(97, lang)
    assert table.read_text(encoding="utf-8") == cov.render(RESULTS)
    assert run_main(monkeypatch, "--check", "--from-json", numbers) == 0


def test_check_passes_within_the_tolerance_and_writes_nothing(tmp_path,
                                                              monkeypatch):
    """98% stands beside a measurement of 97.01%."""
    numbers, readmes = scratch(tmp_path, monkeypatch, RESULTS, 98)
    assert run_main(monkeypatch, "--check", "--from-json", numbers) == 0
    assert readmes["en"].read_text(encoding="utf-8") == readme(98)


def test_check_fails_past_the_tolerance(tmp_path, monkeypatch, capsys):
    """99% beside 97.01% fails, names both READMEs and the way out."""
    numbers, readmes = scratch(tmp_path, monkeypatch, RESULTS, 99)
    assert run_main(monkeypatch, "--check", "--from-json", numbers) == 1
    assert readmes["en"].read_text(encoding="utf-8") == readme(99)
    err = capsys.readouterr().err
    assert "README-en.md states 99% coverage; 97.01% is measured" in err
    assert "README-de.md states 99% coverage; 97.01% is measured" in err
    assert "tools/coverage.py --from-json" in err


def test_one_readme_past_the_tolerance_fails(tmp_path, monkeypatch):
    """The German figure alone fails the check."""
    numbers, readmes = scratch(tmp_path, monkeypatch, RESULTS, 97)
    readmes["de"].write_text(readme(99, "de"), encoding="utf-8")
    assert run_main(monkeypatch, "--check", "--from-json", numbers) == 1


def one_file(covered, lines=10000):
    """Numbers of one file, with its percent as gcov prints it."""
    return {"lines": lines, "covered": covered,
            "percent": round(100.0 * covered / lines, 2)}


@pytest.mark.parametrize("covered, rc", [(9400, 0), (9399, 1)])
def test_the_total_floor_has_no_tolerance(tmp_path, monkeypatch, covered,
                                          rc):
    """94.00% passes and 93.99% fails, with a figure that is current."""
    numbers, _ = scratch(tmp_path, monkeypatch,
                         {"shared/a/a.c": one_file(covered)}, 94)
    assert run_main(monkeypatch, "--check", "--from-json", numbers) == rc


@pytest.mark.parametrize("covered, rc", [(8500, 0), (8499, 1)])
def test_the_file_floor_has_no_tolerance(tmp_path, monkeypatch, covered, rc):
    """85.00% passes and 84.99% fails, with a total far above its floor."""
    results = {"shared/a/a.c": one_file(covered),
               "shared/b/b.c": one_file(1000000, 1000000)}
    numbers, _ = scratch(tmp_path, monkeypatch, results, 100)
    assert run_main(monkeypatch, "--check", "--from-json", numbers) == rc


def test_check_fails_on_an_incomplete_measurement(tmp_path, monkeypatch):
    """--check fails when the numbers hold a file not in TRACKED."""
    numbers, _ = scratch(tmp_path, monkeypatch, RESULTS, 97)
    monkeypatch.setattr(cov, "TRACKED", list(RESULTS)[:1])
    assert run_main(monkeypatch, "--check", "--from-json", numbers) == 1


def test_the_table_is_written_when_the_check_fails(tmp_path, monkeypatch):
    """The artifact and the summary show the numbers of a failed run."""
    results = {"shared/a/a.c": one_file(5000)}
    numbers, _ = scratch(tmp_path, monkeypatch, results, 50)
    table = tmp_path / "coverage.md"
    assert run_main(monkeypatch, "--check", "--from-json", numbers,
                    "--table", table) == 1
    assert "| `shared/a/a.c` | 10000 | 5000 | 50.0% |" in table.read_text()


def test_a_failed_command_shows_the_end_of_its_output(capfd):
    """A failed command shows the end of its output, and still raises."""
    code = ("import sys\nfor i in range(200): print('line', i)\n"
            "sys.stderr.write('7 - servo_run (Timeout)')\nsys.exit(8)")
    with pytest.raises(cov.subprocess.CalledProcessError):
        cov.run([sys.executable, "-c", code])
    err = capfd.readouterr().err
    assert "7 - servo_run (Timeout)" in err
    assert "line 199" in err and "line 10\n" not in err
