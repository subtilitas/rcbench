"""tools/ci_shards.py: every C file is in exactly one shard.

SPDX-License-Identifier: MIT
"""

import pathlib
import random
import re
import shutil
import subprocess
import sys

import pytest
from conftest import skip_or_fail

REPO = pathlib.Path(__file__).resolve().parent.parent.parent
sys.path.insert(0, str(REPO / "tools"))
import ci_shards  # noqa: E402

CI = ci_shards.CI_YML.read_text(encoding="utf-8")


def test_the_shards_of_ci_hold_every_file_once():
    """The tree as it is."""
    assert ci_shards.problems(CI, ci_shards.tracked()) == []


@pytest.mark.parametrize("analyser", ci_shards.ANALYSERS)
def test_the_files_are_those_git_lists(analyser):
    """Derived a second way, with git's own patterns."""
    out = subprocess.run(
        ["git", "ls-files", "shared/**/*.c", "protocols/**/*.c",
         "test/host/*.c", "testbench/touch-injector/core/*.c",
         "firmware/rpbb/core/*.c", "web/panel-sim/*.c"], cwd=REPO,
        check=True,
        capture_output=True, text=True).stdout.split()
    want = {path for path in out
            if "gfx_font" not in path and "/rp2350/" not in path}
    if analyser == "clang-tidy":
        want -= ci_shards.NO_COMPILE_COMMAND
    got = [path for index in (1, 2, 3)
           for path in ci_shards.files(analyser, index, 3)]
    assert len(got) == len(set(got))
    assert set(got) == want


@pytest.mark.parametrize("count", [1, 2, 3, 7, 40])
def test_a_split_holds_every_file_once_and_is_even(count):
    """Any sizes, any number of shards."""
    rng = random.Random(count)
    sizes = {f"d{i % 5}/f{i // 2}.c": rng.randrange(1, 60000)
             for i in range(400)}
    shards = ci_shards.split(sizes, count, 1000)
    assert len(shards) == count
    assert sorted(path for shard in shards for path in shard) == sorted(sizes)
    work = [sum(sizes[path] + 1000 for path in shard) for shard in shards]
    assert max(work) - min(work) <= 2 * 61000


def test_files_of_one_name_share_a_shard():
    """The records of cppcheck are numbered by file name: x.a1, x.a2."""
    sizes = {f"{folder}/{name}.c": 100 for folder in "abc"
             for name in "vwxyz"}
    for shard in ci_shards.split(sizes, 4):
        names = [path[2:] for path in shard]
        assert all(names.count(name) == 3 for name in names)


@pytest.mark.parametrize("old, new, said", [
    ("shard: [1/3, 2/3, 3/3]", "shard: [1/3, 2/3]", "is in 0 shards"),
    ("shard: [1/3, 2/3, 3/3]", "shard: [1/3, 2/3, 3/3, 3/3]",
     "is in 2 shards"),
    ("shard: [1/4, 2/4, 3/4, 4/4]", "shard: [1/4, 2/4, 3/4, 5/4]",
     "shard 5/4: want I/N"),
    ("shard: [1/4, 2/4, 3/4, 4/4]", "part: [1/4]",
     "job cppcheck-shared has no shard list")])
def test_a_wrong_matrix_is_named(old, new, said):
    """A shard left out, run twice, out of range, or no list."""
    # The matrix of host-sanitizers, a job before these, can read the same.
    before, job, rest = CI.partition("\n  clang-tidy:\n")
    assert rest.count(old) == 1
    out = ci_shards.problems(before + job + rest.replace(old, new),
                             ci_shards.tracked())
    assert any(said in line for line in out)


def test_every_folder_with_a_header_is_an_include_path(monkeypatch):
    """A header in a subfolder is read, a private one too.

    The private headers of a flat module are found beside its files.
    """
    monkeypatch.setattr(ci_shards, "tracked", lambda **_: [
        "shared/ui/include/u.h", "shared/ui/include/logs/l.h",
        "shared/ui/logs/l_int.h", "shared/ui/logs/l.c", "shared/ui/x_int.h",
        "shared/servo/x_int.h", "shared/servo/x.c",
        "protocols/kst/include/k.h", "protocols/kst/rp2350/pin.h"])
    assert [o for o in ci_shards.cppcheck_options()
            if o.startswith("-Ishared") or o.startswith("-Iprotocols")] == [
        "-Ishared/ui/include", "-Ishared/ui/include/logs",
        "-Iprotocols/kst/include", "-Ishared/ui", "-Ishared/ui/logs"]


def test_a_c_file_in_a_new_folder_is_named():
    """A folder no analyser reads is a fault, not a gap."""
    out = ci_shards.problems(CI, ci_shards.tracked() + ["newlib/x.c"])
    assert out == ["newlib/x.c: no analyser reads it; add its folder to "
                   "ROOTS"]


def test_each_shard_step_runs_its_shard_of_the_tool():
    """The matrix value reaches the tool in both jobs."""
    for analyser, name in ci_shards.JOBS.items():
        body = CI[CI.index(f"\n  {name}:\n"):]
        body = body[:re.search(r"\n\n  [a-z]", body).start()]
        assert "          SHARD: ${{ matrix.shard }}\n" in body
        assert f'ci_shards.py files {analyser} --shard "$SHARD"' in body


def test_pack_takes_the_records_of_the_last_run_only(tmp_path):
    """A restored directory holds stale records of the other shards."""
    build = tmp_path / "build"
    build.mkdir()
    (build / "files.txt").write_text("a.a1::shared/a.c\nb.a1::shared/b.c\n")
    for name in ("a.a1", "a.s1", "b.a1", "stale.a1", "stale.s1"):
        (build / name).write_text(name)
    assert ci_shards.pack(build, tmp_path / "out") == 2
    assert sorted(p.name for p in (tmp_path / "out").iterdir()) == [
        "a.a1", "a.s1", "b.a1"]


def test_a_fault_across_two_shards_is_found_by_the_join(tmp_path):
    """The records of two shards give the whole-program checks.

    set() writes through its pointer, and main() passes a null pointer: one
    file alone shows no fault.
    """
    if shutil.which("cppcheck") is None:
        skip_or_fail("cppcheck is not installed")
    # cppcheck knows a function by the place of its declaration.
    (tmp_path / "set.h").write_text("void set(int *p);\n")
    (tmp_path / "set.c").write_text(
        '#include "set.h"\nvoid set(int *p) { *p = 1; }\n')
    (tmp_path / "use.c").write_text(
        '#include "set.h"\nint main(void) { int *q = 0; set(q); '
        'return 0; }\n')

    def run(build, *names):
        build.mkdir(exist_ok=True)
        return subprocess.run(
            ["cppcheck", "-j", "2", f"--cppcheck-build-dir={build}",
             "--error-exitcode=1", "--quiet", "--enable=warning", *names],
            cwd=tmp_path, capture_output=True, text=True, check=False)

    for name in ("set.c", "use.c"):
        build = tmp_path / f"shard-{name}"
        assert run(build, name).returncode == 0
        ci_shards.pack(build, tmp_path / "join")
    stamps = {path.name: path.stat().st_mtime_ns
              for path in (tmp_path / "join").iterdir()}
    assert set(stamps) == {"set.a1", "set.s1", "use.a1", "use.s1"}
    done = run(tmp_path / "join", "set.c", "use.c")
    assert done.returncode == 1
    assert "ctunullpointer" in done.stderr
    assert stamps == {name: (tmp_path / "join" / name).stat().st_mtime_ns
                      for name in stamps}
