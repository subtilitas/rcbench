"""The LED strip's send has one caller, and that caller caps first.

firmware/node/main/node_strip_hw.h hides the RMT (Remote Control
Transceiver) behind strip_hw_send().  The 0.80A cap holds only while every
byte that reaches it went through ls_limit() and ls_check(): test_node_strip
records what the send gets, and this test holds that no other code calls
the send at all, so the recorded path is the only one.

SPDX-License-Identifier: MIT
"""

import pathlib
import re

REPO = pathlib.Path(__file__).resolve().parents[2]
MAIN = REPO / "firmware" / "node" / "main"
CALL = re.compile(r"\bstrip_hw_send\s*\(")


def _body(src: str, head: str) -> str:
    """The braces' content of a function.

    Args:
        src: The C source.
        head: The start of the function's definition.

    Returns:
        The body from its opening brace to its closing one.
    """
    start = src.index(head)
    i = src.index("{", start)
    depth = 0
    for j in range(i, len(src)):
        if src[j] == "{":
            depth += 1
        elif src[j] == "}":
            depth -= 1
            if depth == 0:
                return src[i:j + 1]
    raise AssertionError(f"no end to {head}")


def test_only_node_strip_c_calls_the_send():
    """No file but node_strip.c calls the send; two more name it."""
    users = []
    for base in ("firmware", "shared", "protocols"):
        for p in (REPO / base).rglob("*.[ch]"):
            if CALL.search(p.read_text(encoding="utf-8", errors="replace")):
                users.append(p.relative_to(REPO).as_posix())
    assert sorted(users) == [
        "firmware/node/main/node_strip.c",       # the one call
        "firmware/node/main/node_strip_hw.h",    # the declaration
        "firmware/node/main/node_strip_rmt.c",   # the definition
    ]


def test_the_one_call_comes_after_the_cap_and_the_check():
    """The one call sits in show(), after ls_limit() and ls_check()."""
    src = (MAIN / "node_strip.c").read_text(encoding="utf-8")
    assert len(CALL.findall(src)) == 1
    body = _body(src, "static bool show(")
    send = CALL.search(body).start()
    assert 0 <= body.index("ls_limit(s_tx") < send
    assert 0 <= body.index("ls_check(s_tx") < send
    assert "strip_hw_send(s_tx," in body


def test_the_rmt_file_defines_the_send_and_calls_it_nowhere():
    """node_strip_rmt.c names the send once: its definition."""
    src = (MAIN / "node_strip_rmt.c").read_text(encoding="utf-8")
    assert len(CALL.findall(src)) == 1
    assert re.search(r"^bool strip_hw_send\(", src, re.M)
