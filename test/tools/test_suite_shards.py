"""suite_shards.py: every test of the host suite is in exactly one part.

The rules run on made-up tests, and on a small project of real CMake, CTest
and Ninja with fixtures, a script and a program nothing runs.

SPDX-License-Identifier: MIT
"""

import json
import pathlib
import random
import shutil
import subprocess
import sys

import pytest

REPO = pathlib.Path(__file__).resolve().parent.parent.parent
sys.path.insert(0, str(REPO / "tools"))
import suite_shards as ss  # noqa: E402

PROJECT = """cmake_minimum_required(VERSION 3.16)
project(small C)
enable_testing()
add_subdirectory(lib)
foreach(suite a b c d broken)
    add_executable(test_${suite} main.c)
    target_link_libraries(test_${suite} PRIVATE one)
    add_test(NAME ${suite} COMMAND test_${suite} ${suite})
endforeach()
target_compile_definitions(test_broken PRIVATE BROKEN)
add_executable(spare main.c)
target_compile_definitions(spare PRIVATE BROKEN)
set_tests_properties(d PROPERTIES FIXTURES_SETUP files)
add_test(NAME a_reads COMMAND ${CMAKE_COMMAND} -E true
         "${CMAKE_CURRENT_BINARY_DIR}/files")
set_tests_properties(a_reads PROPERTIES FIXTURES_REQUIRED files)
add_test(NAME symbols COMMAND ${CMAKE_COMMAND} -E cat $<TARGET_FILE:one>)
"""
MAIN = """#include <stdio.h>
#ifdef BROKEN
#error broken
#endif
int main(int n, char **v)
{
    FILE *f = fopen("ran.txt", "a");
    fprintf(f, "%s\\n", v[n - 1]);
    return fclose(f);
}
"""


def test(name, *ties, targets=()):
    """A made-up test."""
    return ss.Test(name, tuple(targets), ties)


test.__test__ = False


def names(parts):
    """The names of each part."""
    return [[one.name for one in part] for part in parts]


@pytest.mark.parametrize("seed", range(6))
def test_every_test_is_in_exactly_one_part(seed):
    """Any names, ties and number of parts, in any order of the tests."""
    rng = random.Random(seed)
    tests = [test(f"t{at:03d}", *(f"fixture f{rng.randrange(20)}"
                                  for _ in range(rng.choice([0, 0, 0, 1, 2]))))
             for at in range(100)]
    count = rng.randrange(1, 7)
    parts = ss.divide(tests, count)
    assert len(parts) == count
    assert sorted(sum(names(parts), [])) == [one.name for one in tests]
    where = {one.name: at for at, part in enumerate(parts) for one in part}
    for one in tests:
        for other in tests:
            if set(one.ties) & set(other.ties):
                assert where[one.name] == where[other.name]
    rng.shuffle(tests)
    assert names(ss.divide(tests, count)) == names(parts)


def test_neighbours_are_in_different_parts():
    """The long suites of one family have names in a row."""
    tests = [test(f"run_{at}") for at in range(6)]
    assert names(ss.divide(tests, 3)) == [
        ["run_0", "run_3"], ["run_1", "run_4"], ["run_2", "run_5"]]


def test_a_chain_of_ties_stays_in_one_part():
    """A sets up for B, and B for C."""
    tests = [test("a", "fixture x"), test("b", "fixture x", "fixture y"),
             test("c", "fixture y"), test("d"), test("e", "test d")]
    assert names(ss.divide(tests, 2)) == [["a", "b", "c"], ["d", "e"]]


def test_both_forms_of_a_name_are_read():
    """CMake brackets a name since 3.21."""
    text = ('add_test([=[a b]=] "/b/x" "--say" "a \\"b\\"")\n'
            'set_tests_properties([=[a b]=] PROPERTIES  X "1")\n'
            'add_test(plain "/b/y")\n')
    assert ss.programs(text) == {"a b": ["/b/x", "--say", 'a "b"'],
                                 "plain": ["/b/y"]}


def test_a_program_without_a_target_is_named():
    """It would be missing as the test starts."""
    with pytest.raises(ss.SuiteError, match="no target"):
        ss.targets_of(["/b/gone"], pathlib.Path("/b"), {"here"})
    assert ss.targets_of(["/usr/bin/x", "/b/here", "/b/folder"],
                         pathlib.Path("/b"), {"here"}) == ["here"]


@pytest.fixture(name="build")
def fixture_build(tmp_path):
    """The small project, configured with Ninja."""
    for tool in ("cmake", "ctest", "ninja", "cc"):
        if not shutil.which(tool):
            pytest.skip(f"no {tool}")
    (tmp_path / "lib").mkdir()
    (tmp_path / "CMakeLists.txt").write_text(PROJECT)
    (tmp_path / "main.c").write_text(MAIN)
    (tmp_path / "lib/CMakeLists.txt").write_text("add_library(one one.c)\n")
    (tmp_path / "lib/one.c").write_text("int one(void);\n"
                                        "int one(void) { return 1; }\n")
    build = tmp_path / "build"
    subprocess.run(["cmake", "-S", tmp_path, "-B", build, "-G", "Ninja"],
                   check=True, capture_output=True)
    return build


def test_the_parts_of_a_real_suite_run_each_test_once(build, capfd):
    """A part builds its own programs: the broken one fails its part alone."""
    everything = {"a", "b", "c", "d", "broken", "a_reads", "symbols"}
    status, ran = [], []
    for at in (1, 2, 3):
        status.append(ss.main(["run", str(build), "--shard", f"{at}/3"]))
        path = build / "ran.txt"
        ran += path.read_text().split() if path.exists() else []
        path.unlink(missing_ok=True)
    tests, _ = zip(*(ss.part(build, at, 3) for at in (1, 2, 3)), strict=True)
    assert sorted(sum(tests, [])) == sorted(everything)
    broken = next(at for at, part in enumerate(tests) if "broken" in part)
    assert [bool(code) for code in status] == [at == broken
                                               for at in range(3)]
    assert sorted(ran) == sorted({"a", "b", "c", "d"} - set(tests[broken]))
    assert not (build / "spare").exists()
    assert "part 1/3: " in capfd.readouterr().out


def test_a_part_ctest_would_change_does_not_run(build, monkeypatch, capsys):
    """CTest adds what a fixture needs; the part has to hold it already."""
    monkeypatch.setattr(ss, "divide", lambda tests, count: [
        [one for one in tests if one.name == "a_reads"]])
    assert ss.main(["run", str(build)]) == 1
    assert "another part: d" in capsys.readouterr().err
    assert not (build / "ran.txt").exists()


def test_a_test_ctest_alone_knows_stops_the_run(build, capsys):
    """A test of a folder below is not in the file that is read."""
    with (build / "CTestTestfile.cmake").open("a") as out:
        out.write('foreach(name x)\nadd_test("${name}" "/bin/true")\n'
                  "endforeach()\n")
    assert json.loads(ss.call("ctest", "--test-dir", str(build),
                              "--show-only=json-v1"))["tests"]
    assert ss.main(["list", str(build)]) == 1
    assert "name other tests" in capsys.readouterr().err
