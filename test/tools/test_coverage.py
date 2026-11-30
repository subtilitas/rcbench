"""coverage.py: the measurement covers every source.

Every source under shared/ and every protocol core is in
the measurement, and the README figure is rendered from it.

SPDX-License-Identifier: MIT
"""

import pytest

import coverage as cov

SOURCES = ["shared/a/a.c", "shared/a/table.c"]
TRACKED = ["shared/a/a.c"]
DATA = {"shared/a/table.c"}


def problems(sources=SOURCES, tracked=TRACKED, data=DATA,
             compiled=("a.c", "table.c"), counted=("a.c",), with_code=()):
    """The completeness problems for the given source lists."""
    return cov.completeness(list(sources), list(tracked), set(data),
                            set(compiled), set(counted), set(with_code))


def test_a_complete_measurement_has_no_problem():
    """A complete measurement has no problem."""
    assert problems() == []


def test_a_source_in_neither_list_fails():
    """A source in neither list fails."""
    out = problems(sources=SOURCES + ["shared/a/new.c"],
                   compiled=("a.c", "table.c", "new.c"))
    assert len(out) == 1
    assert out[0].startswith("shared/a/new.c is in neither TRACKED nor "
                             "DATA_ONLY")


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
                   "not under shared/ or protocols/"]


def test_a_file_in_both_lists_fails():
    """A file in both lists fails."""
    out = problems(data=DATA | {"shared/a/a.c"})
    assert "shared/a/a.c is in TRACKED and in DATA_ONLY" in out


def test_two_sources_of_one_name_fail():
    """Two sources of one name fail."""
    out = problems(sources=SOURCES + ["shared/b/a.c"],
                   tracked=TRACKED + ["shared/b/a.c"])
    assert out[0].startswith(
        "two sources under shared/ and protocols/ are named a.c")


def test_a_core_of_the_same_name_as_a_shared_source_fails():
    """A core of the same name as a shared source fails."""
    out = problems(sources=SOURCES + ["protocols/p/a.c"],
                   tracked=TRACKED + ["protocols/p/a.c"])
    assert out[0].startswith(
        "two sources under shared/ and protocols/ are named a.c")


def test_a_protocol_core_in_neither_list_fails():
    """A protocol core in neither list fails."""
    out = problems(sources=SOURCES + ["protocols/p/p.c"],
                   compiled=("a.c", "table.c", "p.c"))
    assert len(out) == 1
    assert out[0].startswith("protocols/p/p.c is in neither TRACKED nor "
                             "DATA_ONLY")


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
    listed = set(cov.TRACKED) | cov.DATA_ONLY
    assert listed == set(cov.library_sources())
    assert len(cov.TRACKED) == len(set(cov.TRACKED))


RESULTS = {
    "shared/a/a.c": {"percent": 90.0, "lines": 1000, "covered": 900},
    "shared/a/b.c": {"percent": 100.0, "lines": 2345, "covered": 2345},
}


def test_the_english_figure():
    """The English figure."""
    assert cov.render_readme(RESULTS, "en") == (
        "\nHost-suite line coverage of `shared/` and `protocols/`: "
        "**97.0%**, 3,245 of 3,345 "
        "lines in 2 files. CI fails below 94% in total or below 85% in any "
        "file. "
        "[STATUS.md](STATUS.md#tests-and-ci) has the table per file.\n")


def test_the_german_figure_uses_a_decimal_comma_and_spaced_thousands():
    """The German figure uses a decimal comma and spaced thousands."""
    text = cov.render_readme(RESULTS, "de")
    assert "**97,0%**, 3 245 von 3 345 Zeilen in 2 Dateien" in text
    assert "unter 94% gesamt oder unter 85% in einer Datei fehl. " in text


def test_the_table_totals_its_rows(monkeypatch):
    """The table totals its rows."""
    monkeypatch.setattr(cov, "TRACKED", list(RESULTS))
    body, total = cov.render(RESULTS)
    assert "| `shared/a/a.c` | 1000 | 900 | 90.0% |" in body
    assert "| **total** | **3345** | **3245** | **97.0%** |" in body
    assert total == pytest.approx(97.01, abs=0.01)


def test_splice_replaces_what_is_between_the_markers():
    """Splice replaces what is between the markers."""
    text = "a\n<!-- coverage:start -->old<!-- coverage:end -->\nb\n"
    assert cov.splice(text, "\nnew\n", cov.START, cov.END, "x") == (
        "a\n<!-- coverage:start -->\nnew\n<!-- coverage:end -->\nb\n")


def test_splice_stops_without_the_markers():
    """Splice stops without the markers."""
    with pytest.raises(SystemExit):
        cov.splice("no markers", "x", cov.START, cov.END, "README.md")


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


def test_from_json_renders_the_blocks_without_measuring(tmp_path, monkeypatch):
    """From JSON renders the blocks without measuring."""
    import json
    import sys
    monkeypatch.setattr(cov, "TRACKED", list(RESULTS))
    numbers = tmp_path / "coverage.json"
    numbers.write_text(json.dumps({"files": RESULTS, "total_percent": 97.01}))
    status = tmp_path / "STATUS.md"
    status.write_text(f"{cov.START}\nold\n{cov.END}\n")
    readmes = {}
    for lang in cov.READMES:
        path = tmp_path / f"README-{lang}.md"
        path.write_text(f"{cov.START}\nold\n{cov.END}\n")
        readmes[lang] = path

    def no_build():
        raise AssertionError("--from-json builds nothing")

    monkeypatch.setattr(cov, "REPO", tmp_path)
    monkeypatch.setattr(cov, "STATUS", status)
    monkeypatch.setattr(cov, "READMES", readmes)
    monkeypatch.setattr(cov, "build_and_run", no_build)
    monkeypatch.setattr(cov, "measure", no_build)
    monkeypatch.setattr(sys, "argv", ["coverage.py", "--from-json",
                                      str(numbers)])
    assert cov.main() == 0
    assert "| **total** | **3345** | **3245** | **97.0%** |" in \
        status.read_text()
    assert cov.main() == 0
    monkeypatch.setattr(sys, "argv", ["coverage.py", "--check",
                                      "--from-json", str(numbers)])
    assert cov.main() == 0


def stale_tree(tmp_path, monkeypatch, results):
    """A tree whose blocks carry a 96.4% table, and @p results as numbers."""
    import json
    monkeypatch.setattr(cov, "TRACKED", list(results))
    numbers = tmp_path / "coverage.json"
    numbers.write_text(json.dumps({"files": results}))
    status = tmp_path / "STATUS.md"
    status.write_text(f"{cov.START}\n| **total** | **10** | **9** | "
                      f"**96.4%** |\n{cov.END}\n")
    readmes = {}
    for lang in cov.READMES:
        path = tmp_path / f"README-{lang}.md"
        path.write_text(f"{cov.START}\nold\n{cov.END}\n")
        readmes[lang] = path
    summary = tmp_path / "summary.md"
    monkeypatch.setattr(cov, "REPO", tmp_path)
    monkeypatch.setattr(cov, "STATUS", status)
    monkeypatch.setattr(cov, "READMES", readmes)
    monkeypatch.setenv("GITHUB_STEP_SUMMARY", str(summary))
    return numbers, status, summary


def run_main(monkeypatch, *args):
    """cov.main() with @p args on the command line."""
    import sys
    monkeypatch.setattr(sys, "argv", ["coverage.py", *args])
    return cov.main()


def test_check_fails_on_drift(tmp_path, monkeypatch):
    """--check fails on figures out of date and writes no summary."""
    numbers, status, summary = stale_tree(tmp_path, monkeypatch, RESULTS)
    before = status.read_text()
    assert run_main(monkeypatch, "--check", "--from-json", str(numbers)) == 1
    assert status.read_text() == before
    assert not summary.exists()


def test_report_drift_warns_and_passes(tmp_path, monkeypatch, capsys):
    """--report-drift exits 0 on drift and names the files and totals."""
    numbers, status, summary = stale_tree(tmp_path, monkeypatch, RESULTS)
    before = status.read_text()
    assert run_main(monkeypatch, "--report-drift", "--from-json",
                    str(numbers)) == 0
    assert status.read_text() == before
    warning = [line for line in capsys.readouterr().out.splitlines()
               if line.startswith("::warning")]
    assert warning == [
        "::warning title=Coverage figures out of date::STATUS.md, "
        "README-en.md, README-de.md: total 96.4%25 in the tree, 97.0%25 "
        "measured. Run tools/coverage.py --from-json on this run's coverage "
        "artifact and commit the result; main fails on this drift."]
    text = summary.read_text()
    assert "## Coverage figures out of date" in text
    assert "Files: STATUS.md, README-en.md, README-de.md" in text
    assert "Total in the tree: 96.4%. Measured: 97.0%." in text


def test_report_drift_is_quiet_when_current(tmp_path, monkeypatch, capsys):
    """--report-drift prints no warning when the blocks are current."""
    numbers, _, summary = stale_tree(tmp_path, monkeypatch, RESULTS)
    assert run_main(monkeypatch, "--from-json", str(numbers)) == 0
    capsys.readouterr()
    assert run_main(monkeypatch, "--report-drift", "--from-json",
                    str(numbers)) == 0
    assert "::warning" not in capsys.readouterr().out
    assert not summary.exists()


def test_report_drift_still_fails_below_the_total_floor(tmp_path,
                                                         monkeypatch):
    """--report-drift fails when the total is below its floor."""
    low = {"shared/a/a.c": {"lines": 100, "covered": 90, "percent": 90.0},
           "shared/b/b.c": {"lines": 100, "covered": 90, "percent": 90.0}}
    numbers, _, summary = stale_tree(tmp_path, monkeypatch, low)
    assert run_main(monkeypatch, "--report-drift", "--from-json",
                    str(numbers)) == 1
    assert summary.exists()


def test_report_drift_still_fails_below_the_file_floor(tmp_path,
                                                        monkeypatch):
    """--report-drift fails when one file is below the per-file floor."""
    low = {"shared/a/a.c": {"lines": 10, "covered": 8, "percent": 80.0},
           "shared/b/b.c": {"lines": 1000, "covered": 1000,
                            "percent": 100.0}}
    numbers, _, _ = stale_tree(tmp_path, monkeypatch, low)
    assert run_main(monkeypatch, "--report-drift", "--from-json",
                    str(numbers)) == 1


def test_report_drift_still_fails_on_an_incomplete_measurement(tmp_path,
                                                                monkeypatch):
    """--report-drift fails when the numbers hold a file not in TRACKED."""
    numbers, _, _ = stale_tree(tmp_path, monkeypatch, RESULTS)
    monkeypatch.setattr(cov, "TRACKED", list(RESULTS)[:1])
    assert run_main(monkeypatch, "--report-drift", "--from-json",
                    str(numbers)) == 1


def test_check_and_report_drift_exclude_each_other(monkeypatch):
    """--check and --report-drift together are refused."""
    with pytest.raises(SystemExit):
        run_main(monkeypatch, "--check", "--report-drift")


def test_the_table_total_reads_the_total_row():
    """The total comes from the total row; a missing block is unknown."""
    text = f"{cov.START}\n| **total** | **5** | **4** | **80.0%** |\n{cov.END}"
    assert cov.table_total(text) == "80.0%"
    assert cov.table_total("no markers") == "unknown"
    assert cov.table_total(f"{cov.START}\n{cov.END}") == "unknown"
