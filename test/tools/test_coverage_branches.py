"""coverage.py: the floors of the branches, by group and by file.

SPDX-License-Identifier: MIT
"""

import json
import shutil
import subprocess
import sys

import pytest
from conftest import skip_or_fail

import coverage as cov
import security_parsers

FLOORS = {"shared/safety": (95.0, 87.0), "parsers": (90.0, 80.0)}
GROUPS = {"shared/safety": ["shared/safety/a.c", "shared/safety/b.c"],
          "parsers": ["shared/x/x_rx.c"]}


def lines(branches, taken):
    """The numbers of a file whose lines all ran."""
    return {"percent": 100.0, "lines": 1000, "covered": 1000,
            "branches": branches, "taken": taken}


@pytest.fixture(autouse=True)
def floors(monkeypatch):
    """The floors of this file's cases, and no file below them."""
    monkeypatch.setattr(cov, "BRANCH_FLOORS", FLOORS)
    monkeypatch.setattr(cov, "BRANCH_LOW", {})


def problems(a=(1000, 1000), b=(100, 100), x=(100, 100)):
    """The problems of the three files with (branches, taken) each."""
    names = [rel for files in GROUPS.values() for rel in files]
    return cov.branch_problems(
        {rel: lines(*n) for rel, n in zip(names, (a, b, x), strict=True)},
        GROUPS)


def test_values_at_the_floors_pass():
    """95.0% of the group, 87.0% and 80.0% of a file."""
    assert problems(a=(1000, 958), b=(100, 87)) == []
    assert problems(x=(1000, 900)) == []


def test_a_file_under_its_floor_is_named_with_its_value():
    """The group's total still passes: 1,086 of 1,100."""
    assert problems(b=(100, 86)) == [
        "shared/safety/b.c takes 86.0% of its 100 branches, below its floor "
        "of 87.0%"]


def test_a_group_under_its_floor_is_named_with_its_value():
    """Each file passes its own floor."""
    assert problems(a=(1000, 940)) == [
        "shared/safety: 94.55% of 1100 branches in 2 files are taken, below "
        "the floor of 95.0%"]


def test_a_low_file_has_a_floor_of_its_own(monkeypatch):
    """It passes at that floor, and fails under it; the group counts it."""
    monkeypatch.setattr(cov, "BRANCH_LOW", {"shared/safety/b.c": 60.0})
    assert problems(b=(100, 60)) == []
    [line] = problems(b=(100, 59))
    assert line.endswith("59.0% of its 100 branches, below its floor of "
                         "60.0%")


def test_an_entry_of_no_group_fails(monkeypatch):
    """A file that moved keeps no floor under its old name."""
    monkeypatch.setattr(cov, "BRANCH_LOW", {"shared/safety/old.c": 60.0})
    [line] = problems()
    assert "names shared/safety/old.c, which is in no group" in line


def test_numbers_without_branches_fail():
    """A file without a condition has 0 branches and passes."""
    assert problems(b=(0, 0)) == []
    found = cov.branch_problems({"shared/safety/a.c": {
        "percent": 100.0, "lines": 1, "covered": 1}}, GROUPS)
    assert found[0] == ("shared/safety/a.c has no branch figures in the "
                        "numbers")


def test_check_fails_on_a_branch_floor(tmp_path, monkeypatch, capsys):
    """Through main(), as CI calls it, with every line covered."""
    monkeypatch.setattr(cov, "TRACKED", ["shared/safety/a.c"])
    readmes = {}
    for lang in cov.READMES:
        readmes[lang] = tmp_path / f"README-{lang}.md"
        readmes[lang].write_text(cov.START + cov.render_readme(100, lang)
                                 + cov.END, encoding="utf-8")
    monkeypatch.setattr(cov, "READMES", readmes)
    numbers = tmp_path / "coverage.json"
    table = tmp_path / "coverage.md"
    monkeypatch.setattr(sys, "argv", [
        "coverage.py", "--check", "--from-json", str(numbers), "--table",
        str(table)])
    for taken, status in ((190, 0), (189, 1)):
        numbers.write_text(json.dumps({"files": {
            "shared/safety/a.c": lines(200, taken)}}))
        assert cov.main() == status
    assert "shared/safety: 94.50% of 200 branches" in capsys.readouterr().err
    text = table.read_text(encoding="utf-8")
    assert "| shared/safety | 1 | 200 | 94.5% | 95.0% | 87.0% |\n" in text
    assert "| `shared/safety/a.c` | 1000 | 1000 | 100.0% | 200 | 94.5% |\n" \
        in text


def test_gcov_counts_both_sides_of_each_part(tmp_path):
    """`a && b`, called with (0, 0) and (1, 0): 3 of 4 branches."""
    for tool in ("gcc", "gcov"):
        if shutil.which(tool) is None:
            skip_or_fail(f"{tool} is not on PATH")
    (tmp_path / "t.c").write_text(
        "static int both(int a, int b)\n{\n    if (a && b) {\n"
        "        return 1;\n    }\n    return 0;\n}\n"
        "int main(void)\n{\n    return both(0, 0) + both(1, 0);\n}\n")
    for cmd in (["gcc", "--coverage", "-O0", "-c", "t.c"],
                ["gcc", "--coverage", "t.o", "-o", "t"], ["./t"]):
        subprocess.run(cmd, cwd=tmp_path, check=True)
    text = subprocess.run(["gcov", "-b", "t.gcda"], cwd=tmp_path, check=True,
                          capture_output=True, text=True).stdout
    assert cov.branch_numbers(text) == {"branches": 4, "taken": 3}
    assert cov.branch_numbers("Lines executed:100.00% of 2\nNo branches\n"
                              ) == {"branches": 0, "taken": 0}


def test_the_groups_of_the_tree(monkeypatch):
    """Every measured file of the two folders, and every parser file."""
    monkeypatch.undo()
    groups = cov.branch_groups()
    assert list(groups) == ["shared/safety", "shared/outputs", "parsers"]
    for folder in ("shared/safety", "shared/outputs"):
        assert groups[folder] == [rel for rel in cov.TRACKED
                                  if rel.startswith(folder + "/")]
    every = [rel for files in groups.values() for rel in files]
    assert len(every) == len(set(every))
    assert set(security_parsers.parser_files()) <= set(every)
    for rel in ("shared/esc/esc_json.c", "protocols/sbus/sbus.c"):
        assert rel in groups["parsers"]
    assert set(cov.BRANCH_LOW) <= set(every)


def test_a_low_file_is_under_its_groups_floor(monkeypatch):
    """An entry at or over the group's floor for a file has no effect."""
    monkeypatch.undo()
    for name, files in cov.branch_groups().items():
        for rel in set(files) & set(cov.BRANCH_LOW):
            assert cov.BRANCH_LOW[rel] < cov.BRANCH_FLOORS[name][1], rel
