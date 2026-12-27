"""gen_sign_vectors.py: the header the host test of the verifier reads.

SPDX-License-Identifier: MIT
"""

import re
import shutil
import subprocess

import pytest
from conftest import skip_or_fail

import gen_sign_vectors as gen


@pytest.fixture(autouse=True)
def openssl():
    """Skip without openssl; fail in CI."""
    if shutil.which("openssl") is None:
        skip_or_fail("openssl is not on PATH")


def run(monkeypatch, capsys, *args):
    """Run the tool; return its exit status and what it prints."""
    monkeypatch.setattr(gen.sys, "argv", ["gen_sign_vectors.py", *args])
    return gen.main(), capsys.readouterr().out


def test_an_image_is_the_one_the_c_test_builds():
    """64 + 13 * i bytes of (i * 31 + j * 7), as test_fw_sign.c has them."""
    assert gen.image(0)[:4] == bytes((0, 7, 14, 21))
    assert [len(gen.image(i)) for i in (0, 1, 47)] == [64, 77, 675]
    assert gen.image(9)[40] == (9 * 31 + 40 * 7) & 0xFF


def test_the_committed_header_verifies(monkeypatch, capsys):
    """Openssl takes every signature of test/host/sign_vectors.h."""
    assert run(monkeypatch, capsys, "--check") == (0, "sign_vectors.h: ok\n")


def test_a_changed_signature_is_named(monkeypatch, capsys, tmp_path):
    """The last byte of signature 3 off by one bit fails number 3 alone."""
    rows = re.findall(r"^    \{0x.*\},$", gen.OUT.read_text(), re.M)
    body, last = rows[3].removesuffix("},").rsplit("0x", 1)
    bad = f"{body}0x{int(last, 16) ^ 1:02X}}},"
    out = tmp_path / "sign_vectors.h"
    out.write_text(gen.OUT.read_text().replace(rows[3], bad))
    monkeypatch.setattr(gen, "OUT", out)
    assert run(monkeypatch, capsys, "--check") == (
        1, "sign_vectors.h: signature 3 does not verify\n"
           "sign_vectors.h: drift\n")


def test_a_new_header_verifies_and_holds_no_private_key(
        monkeypatch, capsys, tmp_path):
    """Three public keys, 48 signatures, and nothing of a private key."""
    out = tmp_path / "sign_vectors.h"
    monkeypatch.setattr(gen, "OUT", out)
    monkeypatch.setattr(gen, "REPO", tmp_path)
    assert run(monkeypatch, capsys)[0] == 0
    text = out.read_text()
    assert text.count("BEGIN PUBLIC KEY") == 3
    assert "PRIVATE" not in text
    assert len(re.findall(r"^    \{0x", text, re.M)) == gen.COUNT == 48
    assert "sv_pem_p384" in text
    assert run(monkeypatch, capsys, "--check")[0] == 0


def test_a_failing_command_stops_the_tool():
    """No header is written from half a key."""
    with pytest.raises(subprocess.CalledProcessError):
        gen.run("openssl", "ec", "-in", "/nonexistent.pem")
