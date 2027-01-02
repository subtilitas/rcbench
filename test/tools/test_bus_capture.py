# SPDX-License-Identifier: MIT
"""tools/bus_capture.py: a recorded wire into a file the host suites read."""

import pathlib

import bus_capture as bc
import pytest

REPO = pathlib.Path(__file__).resolve().parents[2]

#: A poll of sensor 0x53 and its answers, as the made fixture holds them.
#: FrSky's layout as PX4's driver writes it: 23.28V, then 36.0A.
POLL = [0x7E, 0x53]
VOLT = [0x10, 0x10, 0x02, 0x18, 0x09, 0x00, 0x00, 0xBC]
AMPS = [0x10, 0x00, 0x02, 0x68, 0x01, 0x00, 0x00, 0x84]
EMPTY = [0x00] * 7 + [0xFF]


def wire(chars, form, start=100.0, unit=1e-6):
    """CSV rows, one a change, for (us, value) characters."""
    bit = 1e6 / form.baud
    mark = 0 if form.inverted else 1
    rows = [(0.0, mark)]
    for us, value, *flaw in chars:
        bits = [0] + [value >> i & 1 for i in range(form.bits)]
        if form.parity != "none":
            odd = sum(bits) % 2 == 0
            bits.append(int(odd == (form.parity == "odd")))
            if "P" in flaw:
                bits[-1] ^= 1
        bits.append(0 if "F" in flaw else 1)
        for i, b in enumerate(bits + [1]):
            level = mark if b else 1 - mark
            if rows[-1][1] != level:
                rows.append((start + us + i * bit, level))
    return "".join(f"{t * 1e-6 / unit:.9f},{v}\n" for t, v in rows)


def exchange():
    """Three polls 12ms apart, each with an answer 0.5ms behind it."""
    chars = []
    step = 1e7 / 57600
    for k, answer in enumerate((VOLT, AMPS, EMPTY)):
        t = 12000.0 * k
        for i, b in enumerate(POLL):
            chars.append((t + i * step, b))
        t += 2 * step + 500.0
        for i, b in enumerate(answer):
            chars.append((t + i * step, b))
    return chars


def run(tmp_path, text, *more):
    """The tool on a text: its exit code and the file it writes."""
    src, out = tmp_path / "in.csv", tmp_path / "out.txt"
    src.write_text(text, encoding="utf-8")
    code = bc.main([str(src), "--out", str(out), *more])
    return code, out.read_text(encoding="utf-8") if out.exists() else None


def test_the_made_fixture_is_what_the_tool_writes(tmp_path):
    """The file test_sport.c reads comes out of the tool, byte by byte."""
    text = "Time[s], Channel 0\n" + wire(exchange(), bc.BUSES["sport"],
                                         unit=1.0)
    code, got = run(tmp_path, text, "--bus", "sport", "--sensor", "made",
                    "--note", "made by test_bus_capture.py, no recording")
    assert code == 0
    assert got == (bc.FIXTURES / "bustel_sport_made.txt").read_text(
        encoding="utf-8")


@pytest.mark.parametrize("bus", sorted(bc.BUSES))
def test_every_bus_reads_its_own_characters_back(bus):
    """Characters without a pause, all bits low and all bits high."""
    form = bc.BUSES[bus]
    length = (3 + form.bits + (form.parity != "none")) * 1e6 / form.baud
    top = (1 << form.bits) - 1
    sent = [(i * length, v) for i, v in enumerate((0, top, 0x55, 0xAA, 1))]
    got = bc.decode(bc.read_csv("t[us],a\n" + wire(sent, form), 1), form)
    assert [c.value for c in got] == [v for _, v in sent]
    assert not any(c.parity or c.framing for c in got)


@pytest.mark.parametrize("off", (0.97, 1.03))
def test_a_sender_three_percent_off_is_read(off):
    """The stop bit of a sender 3% fast or slow is still hit."""
    form = bc.BUSES["sport"]
    sender = bc.Form(round(form.baud * off), 8, "none", 1, True)
    sent = [(i * 1e7 / sender.baud, v) for i, v in enumerate((0, 0xFF, 0x7E))]
    got = bc.decode(bc.read_csv("t[us],a\n" + wire(sent, sender), 1), form)
    assert [c.value for c in got] == [0, 0xFF, 0x7E]


def test_a_wrong_parity_and_a_low_stop_bit_are_marked():
    """P and F stand behind the character they belong to."""
    form = bc.BUSES["sbus2"]
    sent = [(0.0, 0x21, "P"), (500.0, 0x22, "F"), (1000.0, 0x23)]
    got = bc.decode(bc.read_csv("t[us],a\n" + wire(sent, form), 1), form)
    assert [(c.parity, c.framing) for c in got] == [
        (True, False), (False, True), (False, False)]
    text = bc.fixture(got, "sbus2", "x", "")
    assert text.splitlines()[2:] == ["0 21 P", "500 22 F", "1000 23"]


def test_a_spike_is_no_character():
    """A low shorter than half a bit starts nothing."""
    form = bc.BUSES["hott"]
    assert bc.decode([(0.0, 1), (10.0, 0), (20.0, 1)], form) == []


def test_a_row_a_sample_and_a_second_column_read_the_same():
    """Rows without a change, comments and a second channel."""
    rows = "t[ms];x\n# note\n\n0,1,0\n0.1,1,0\n0.2,1,1\n0.3,0,1\n"
    assert bc.read_csv("time[ms],a,b\n" + rows.split("\n", 1)[1], 2) == [
        (0.0, 0), (pytest.approx(200.0), 1)]


def test_the_gaps_inside_and_between_bursts():
    """4 characters of silence part two bursts."""
    form = bc.BUSES["sport"]
    step = 1e7 / form.baud
    chars = [bc.Char(0.0, 1), bc.Char(step + 20.0, 2), bc.Char(5000.0, 3),
             bc.Char(9000.0, 4)]
    inside, between = bc.gaps(chars, form)
    assert inside == pytest.approx(20.0)
    assert between == pytest.approx(4000.0 - step)
    assert bc.gaps(chars[:1], form) == (0.0, None)


@pytest.mark.parametrize("text, why", [
    ("", "no row"),
    ("t,a\n0,1\n1,2\n", "no 0 or 1"),
    ("t,a\n0,1\nx,1\n", "no time"),
    ("t,a\n5,1\n4,0\n", "goes back"),
    ("t,a\n0,0\n", "no character"),
    ("t,a\n0,1\n1,0\n", "busy"),
])
def test_what_it_refuses(tmp_path, capsys, text, why):
    """A refused recording writes no file and says why."""
    code, got = run(tmp_path, text, "--bus", "sport", "--sensor", "x")
    assert (code, got) == (1, None)
    assert why in capsys.readouterr().err


@pytest.mark.parametrize("more", (["--sensor", "FAS 40"],
                                  ["--sensor", "x", "--column", "0"]))
def test_a_bad_argument(tmp_path, more):
    """The name of the file and the column are checked."""
    with pytest.raises(SystemExit):
        run(tmp_path, "0,0\n", "--bus", "sport", *more)
