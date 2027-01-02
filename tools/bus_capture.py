#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Turn a logic analyser's recording of a telemetry wire into a test file.

Input is a CSV (comma-separated values) export with a time column and one
column a channel, 0 or 1: a row for every change, as Kingst's program
writes it, or a row for every sample.  The time is in seconds, or in the
unit the heading names in brackets ([s], [ms], [us], [ns]).  A heading is
optional; lines that start with # or ; are left out.

The tool decodes one channel as a UART (universal asynchronous
receiver-transmitter) and writes one line a character:

    <us> <value> [P] [F]

`us` is the start of the character in whole us after the first one,
`value` its data bits in hexadecimal, P a wrong parity bit and F a low
stop bit.  Lines that start with # say which wire it is.  The suites under
test/host read the file with bus_capture.h.

    tools/bus_capture.py export.csv --bus sport --sensor fas40
    tools/bus_capture.py export.csv --bus hott --sensor unisens --column 2

The file goes to test/host/fixtures/bustel_<bus>_<sensor>.txt, or to
--out.  The report on the terminal names the idle level on the wire, the
characters, the errors and the gaps between characters: the longest gap
inside a burst and the shortest between two.  A level that rests against
the bus's own idle level is refused, since every character would be wrong.
"""

from __future__ import annotations

import argparse
import dataclasses
import pathlib
import re
import sys

REPO = pathlib.Path(__file__).resolve().parent.parent
FIXTURES = REPO / "test" / "host" / "fixtures"

#: Seconds in one unit of a heading's time.
UNITS = {"s": 1.0, "ms": 1e-3, "us": 1e-6, "µs": 1e-6, "ns": 1e-9}
#: Characters of silence that end a burst.
BURST_CHARS = 4


@dataclasses.dataclass(frozen=True)
class Form:
    """The line format of a bus.

    Attributes:
        baud: Bits a second.
        bits: Data bits.
        parity: "none", "even" or "odd".
        stop: Stop bits.
        inverted: True for a wire that rests low.
    """

    baud: int
    bits: int
    parity: str
    stop: int
    inverted: bool


#: The buses, by the name --bus takes.
BUSES = {
    "sport": Form(57600, 8, "none", 1, True),
    "hott": Form(19200, 8, "none", 1, False),
    "jeti": Form(9600, 9, "odd", 2, False),
    "exbus": Form(125000, 8, "none", 1, False),
    "sbus2": Form(100000, 8, "even", 2, True),
}


@dataclasses.dataclass(frozen=True)
class Char:
    """One character.

    Attributes:
        us: The start bit's edge, us in the recording.
        value: The data bits.
        parity: True for a wrong parity bit.
        framing: True for a low first stop bit.
    """

    us: float
    value: int
    parity: bool = False
    framing: bool = False


class CaptureError(Exception):
    """A recording the tool does not read."""


def read_csv(text: str, column: int) -> list[tuple[float, int]]:
    """The level changes of one channel.

    Args:
        text: The export.
        column: The channel's column, 1 for the first after the time.

    Returns:
        Time in us and level: the first row, then each change.

    Raises:
        CaptureError: No rows, a cell that is no number, or a time that
            goes back.
    """
    unit = 1.0
    edges: list[tuple[float, int]] = []
    last = None
    for number, line in enumerate(text.lstrip("﻿").splitlines(), 1):
        line = line.strip()
        if not line or line[0] in "#;":
            continue
        cells = [c.strip().strip('"') for c in line.split(",")]
        try:
            at = float(cells[0])
        except ValueError:
            if edges:
                raise CaptureError(f"line {number}: no time") from None
            found = re.search(r"\[(\w+)\]", cells[0])
            if found and found[1] in UNITS:
                unit = UNITS[found[1]]
            continue
        if column >= len(cells) or cells[column] not in ("0", "1"):
            raise CaptureError(f"line {number}: no 0 or 1 in column {column}")
        us = at * unit * 1e6
        if last is not None and us < last:
            raise CaptureError(f"line {number}: the time goes back")
        last = us
        level = int(cells[column])
        if not edges or edges[-1][1] != level:
            edges.append((us, level))
    if not edges:
        raise CaptureError("no row with a time and a level")
    return edges


def decode(edges: list[tuple[float, int]], form: Form) -> list[Char]:
    """The characters of a wire, each bit sampled in its middle.

    Args:
        edges: From read_csv().
        form: The line format.

    Returns:
        The characters, in order.  One whose first stop bit lies behind the
        last change reads on with the last level.
    """
    bit = 1e6 / form.baud
    mark = 0 if form.inverted else 1
    chars = []
    at = 0

    def level(us: float, start: int) -> tuple[int, int]:
        """The line at a time, 1 the idle level, and the edge it is behind."""
        while start + 1 < len(edges) and edges[start + 1][0] <= us:
            start += 1
        return int(edges[start][1] == mark), start

    with_parity = form.parity != "none"
    while at < len(edges):
        us, lv = edges[at]
        # The first row is the level at the start, not an edge.
        if lv == mark or at == 0:
            at += 1
            continue
        if level(us + bit / 2, at)[0] == 1:  # a spike
            at += 1
            continue
        value, ones, pos = 0, 0, at
        for i in range(form.bits + int(with_parity)):
            b, pos = level(us + (i + 1.5) * bit, pos)
            ones += b
            if i < form.bits:
                value |= b << i
        stop, pos = level(us + (form.bits + with_parity + 1.5) * bit, pos)
        bad = with_parity and ones % 2 != int(form.parity == "odd")
        chars.append(Char(us, value, bad, stop == 0))
        at = pos + 1
    return chars


def gaps(chars: list[Char], form: Form) -> tuple[float, float | None]:
    """The silences between characters.

    Args:
        chars: The characters.
        form: The line format.

    Returns:
        The longest gap inside a burst and the shortest between two bursts,
        us; None for a single burst.
    """
    length = (1 + form.bits + (form.parity != "none") + form.stop)
    length *= 1e6 / form.baud
    inside, between = 0.0, None
    for one, two in zip(chars, chars[1:], strict=False):
        gap = max(0.0, two.us - one.us - length)
        if gap < BURST_CHARS * length:
            inside = max(inside, gap)
        elif between is None or gap < between:
            between = gap
    return inside, between


def fixture(chars: list[Char], bus: str, sensor: str, note: str) -> str:
    """The test file.

    Args:
        chars: The characters.
        bus: A key of BUSES.
        sensor: What answered.
        note: A line on where the recording is from, or "".

    Returns:
        The text.
    """
    form = BUSES[bus]
    head = [
        f"# bus {bus}, sensor {sensor}",
        f"# {form.baud} baud, {form.bits} data bits, parity {form.parity}, "
        f"{form.stop} stop, {'inverted' if form.inverted else 'not inverted'}",
    ]
    if note:
        head.append(f"# {note}")
    digits = (form.bits + 3) // 4
    body = [
        f"{round(c.us - chars[0].us)} {c.value:0{digits}X}"
        + (" P" if c.parity else "") + (" F" if c.framing else "")
        for c in chars]
    return "\n".join(head + body) + "\n"


def report(edges: list[tuple[float, int]], chars: list[Char],
           form: Form) -> str:
    """What the terminal shows.

    Args:
        edges: The level changes.
        chars: The characters.
        form: The line format.

    Returns:
        The lines.
    """
    inside, between = gaps(chars, form)
    return "\n".join([
        f"level at the start: {'high' if edges[0][1] else 'low'}",
        f"characters: {len(chars)}, wrong parity "
        f"{sum(c.parity for c in chars)}, low stop bit "
        f"{sum(c.framing for c in chars)}",
        f"longest gap inside a burst: {inside:.0f}us",
        "shortest gap between bursts: "
        + ("none" if between is None else f"{between:.0f}us"),
    ])


def convert(args: argparse.Namespace, form: Form) -> tuple[str, str]:
    """A recording into the test file's text and the report.

    Args:
        args: The command line.
        form: The line format of its bus.

    Returns:
        The test file's text and the report.

    Raises:
        CaptureError: A recording the tool does not read.
    """
    edges = read_csv(args.csv.read_text(encoding="utf-8"), args.column)
    if (edges[0][1] == 1) == form.inverted:
        raise CaptureError(
            "the recording starts at the level the bus is busy with: "
            "start it in a pause, or look at --column and --bus")
    chars = decode(edges, form)
    if not chars:
        raise CaptureError("no character on this channel")
    return (fixture(chars, args.bus, args.sensor, args.note),
            report(edges, chars, form))


def main(argv: list[str] | None = None) -> int:
    """Runs the tool.

    Args:
        argv: The arguments, or None for the command line's.

    Returns:
        0, or 1 for a recording it refuses.
    """
    parser = argparse.ArgumentParser(
        description=__doc__,
        formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("csv", type=pathlib.Path)
    parser.add_argument("--bus", required=True, choices=sorted(BUSES))
    parser.add_argument("--sensor", required=True,
                        help="a-z, 0-9: the end of the file's name")
    parser.add_argument("--column", type=int, default=1,
                        help="the channel, 1 for the first after the time")
    parser.add_argument("--note", default="", help="one more comment line")
    parser.add_argument("--out", type=pathlib.Path)
    args = parser.parse_args(argv)
    if not re.fullmatch(r"[a-z0-9]+", args.sensor):
        parser.error("--sensor takes a-z and 0-9")
    if args.column < 1:
        parser.error("--column starts at 1")
    try:
        text, said = convert(args, BUSES[args.bus])
    except (CaptureError, OSError, UnicodeDecodeError) as err:
        print(f"bus_capture: {err}", file=sys.stderr)
        return 1
    out = args.out or FIXTURES / f"bustel_{args.bus}_{args.sensor}.txt"
    out.write_text(text, encoding="utf-8", newline="\n")
    print(said)
    print(f"wrote {out}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
