"""tools/printer_bundle.py: the release's printer files bundle.

--bundle writes the bundle of the files of record and --check-bundle reads
it back; a file that breaks a rule, a tag out of form, a file without its
last line end and over 16 files write nothing; the reader's codes for a
change of each kind.  test/host/prn_bundle_parity.py holds the reader to
prnb_read() on changed bundles in ctest.

SPDX-License-Identifier: MIT
"""

import hashlib
import pathlib

import pytest

import printer_bundle as pb
import printer_files as pf

REPO = pathlib.Path(__file__).resolve().parent.parent.parent
T50M = REPO / "protocols" / "printers" / "supvan-t50m-pro.prn"
TAG = "v0.24.0"


def test_the_bundle_of_the_files_of_record_reads_back(tmp_path, capsys):
    """--bundle writes the form, and --check-bundle takes it."""
    out = tmp_path / pb.asset_name(TAG)
    assert out.name == "rcbench-printers-v0.24.0.txt"
    assert pf.main(["--bundle", str(out), "--version", TAG, str(T50M)]) == 0
    data = out.read_bytes()
    body = T50M.read_bytes()
    sha = hashlib.sha256(body).hexdigest()
    assert data == (b"rcbench printers, bundle 1, release v0.24.0\n"
                    + f"file supvan-t50m-pro 1 {len(body)} {sha}\n".encode()
                    + b"begin supvan-t50m-pro\n" + body
                    + b"end-file\nend-bundle\n")
    assert pf.main(["--check-bundle", "--version", TAG, str(out)]) == 0
    assert "1 printer file(s) hold" in capsys.readouterr().out
    # Another release's tag is B03.
    assert pf.main(["--check-bundle", "--version", "v0.24.1",
                    str(out)]) == 1
    assert "B03 line 1" in capsys.readouterr().err


def test_the_files_go_in_the_order_of_their_ids(tmp_path):
    """Two files are written in the byte order of their ids."""
    other = tmp_path / "a-first.prn"
    other.write_bytes(T50M.read_bytes().replace(b"id supvan-t50m-pro\n",
                                                b"id a-first\n"))
    blob = pb.build([T50M, other], TAG, pf.parse)
    files = pb.read(blob, TAG, pf.parse)
    assert [f[0] for f in files] == ["a-first", "supvan-t50m-pro"]
    assert blob[files[0][2]:files[0][2] + len(files[0][3])] == files[0][3]


def test_a_release_candidates_bundle_names_its_rc(tmp_path):
    """An rc tag names the asset and the header, and reads back."""
    out = tmp_path / pb.asset_name("v0.24.0-rc1")
    assert out.name == "rcbench-printers-v0.24.0-rc1.txt"
    assert pf.main(["--bundle", str(out), "--version", "v0.24.0-rc1",
                    str(T50M)]) == 0
    assert out.read_bytes().startswith(
        b"rcbench printers, bundle 1, release v0.24.0-rc1\n")
    assert pf.main(["--check-bundle", "--version", "v0.24.0-rc1",
                    str(out)]) == 0
    # The final release's tag is another release: B03.
    assert pf.main(["--check-bundle", "--version", "v0.24.0",
                    str(out)]) == 1


@pytest.mark.parametrize("tag", ["0.24.0", "v0.24", "v0.24.0-rc0",
                                 "v0.24.0-rc256", "v0.24.0-rc01",
                                 "v0.24.0-RC1", "v0.24.0rc1", "v01.2.3",
                                 "v0.24.100000", "v0.24.65536"])
def test_a_tag_out_of_form_writes_nothing(tmp_path, tag):
    """The tag is vMAJOR.MINOR.PATCH[-rcN] or nothing is written."""
    out = tmp_path / "b.txt"
    assert pf.main(["--bundle", str(out), "--version", tag, str(T50M)]) == 1
    assert not out.exists()


def test_a_file_that_breaks_a_rule_writes_nothing(tmp_path):
    """A refused file, no last LF, over 16 files: no bundle."""
    out = tmp_path / "b.txt"
    bad = tmp_path / "supvan-t50m-pro.prn"
    bad.write_bytes(T50M.read_bytes().replace(b"mtu_min 131", b"mtu_min x"))
    assert pf.main(["--bundle", str(out), "--version", TAG, str(bad)]) == 1
    bad.write_bytes(T50M.read_bytes().rstrip(b"\n"))
    with pytest.raises(ValueError, match="line end"):
        pb.build([bad], TAG, pf.parse)
    many = []
    for i in range(17):
        p = tmp_path / f"p{i}.prn"
        p.write_bytes(T50M.read_bytes().replace(b"id supvan-t50m-pro\n",
                                                f"id p{i}\n".encode()))
        many.append(p)
    with pytest.raises(ValueError, match="1 to 16"):
        pb.build(many, TAG, pf.parse)
    assert not out.exists()
    assert pf.main(["--bundle", str(out), str(T50M)]) == 1


@pytest.mark.parametrize("old,new,code,line", [
    (b"bundle 1,", b"bundle 2,", 2, 1),
    (b"file supvan-t50m-pro 1 ", b"file supvan-t50m-pro 0 ", 4, 2),
    (b"begin supvan-t50m-pro", b"begin supvan", 7, 3),
    (b"end-file\n", b"end-file \n", 8, 4),
    (b"label feed top", b"label feed tip", 9, 4),
    (b"end-bundle\n", b"end-bundle\nx", 12, 0),
])
def test_each_change_gets_its_code(old, new, code, line):
    """A change of each kind is refused with its code and line."""
    blob = pb.build([T50M], TAG, pf.parse).replace(old, new, 1)
    with pytest.raises(pb.BundleError) as e:
        pb.read(blob, TAG, pf.parse)
    assert e.value.code == code
    if line:
        assert e.value.line == line
