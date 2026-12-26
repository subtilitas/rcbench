#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
r"""tools/sense_trace.py against the synthetic console log.

Run by ctest (the `sense_trace_tool` test) with the two host programs the
suite builds:

    python3 test/host/test_sense_trace_tool.py --replay <sense_trace_replay>
        --gen <sense_trace_gen> --fixtures test/host/fixtures --work <dir>

Under test: the checked-in fixtures are what sense_trace_gen writes; the
tool's report on them -- two traces whose counts match, four moves seen
and arrived at every setting, each arrival at the model's own, the
difference to the horn's travel time and its median; the CSV files; a log
with CR LF and with LF line ends; a log cut off inside a trace, with a
sample line missing, with a trace starting inside another, with records
the IOmcu dropped, with no trace, with another format version and
with a trace that has no shunt; times across the 2^32 wrap of the 0.1ms
count; clipped samples and their mark in the CSV file; edge lines with
the command line nearest to each, a command line with no edge line and an
edge line with no command line; commands within 30ms of each other; the
report of record without --loaded-channel, and with it the commands, $D
lines and edge lines of the other channels left out, a command of another
channel 30ms and 31ms from a move, two loaded channels in one frame,
every channel loaded, a loaded channel with no command in the log, a log
with no command line and the option's values; a trace with trigger lines
not written, a move with records missing inside it and a slewed command
with its $D line before and after its $C line; a version 3 $D line bound
to the command its cmd= names, a version 2 one to the latest command
30ms after it, one naming no command line, and each version's $D line in
a trace of the other; what the traces alone give; a servo CSV that pairs
at two offsets, one set by hand, and one without the columns; two boots
whose rows lie in their order, among each other and alike; the grammar of
every line type, with each field missing, doubled, out of its range and
out of its order; lines that are no line of a trace inside a trace and a
trace's lines outside one; line ends; a second $H line and one after a
record; a trace length and a sample period versions 2 and 3 do not write;
samples out of the order of time and two voltages for one; a $S line that
changes nothing; clipped samples, missing records and a state change in
each window a move's levels come from, and a trace with no sample before
its first command; a replay that answers fewer moves than sent; files
that cannot be read or written; the range of every number on the command
line; and every line of a log with every line type cut at every byte,
which is damage or changes nothing, but for a cut inside a line's last
number.

Regenerate the fixtures after a change that moves them:

    <build>/sense_trace_gen /tmp/sim.log /tmp/sim.csv
    tr -d '\r' < /tmp/sim.log > test/host/fixtures/sense-trace-sim.log
    cp /tmp/sim.csv test/host/fixtures/sense-trace-sim.csv
"""

from __future__ import annotations

import argparse
import contextlib
import functools
import importlib.util
import io
import pathlib
import subprocess
import sys
import traceback

REPO = pathlib.Path(__file__).resolve().parent.parent.parent
TOOL = REPO / "tools" / "sense_trace.py"

spec = importlib.util.spec_from_file_location("sense_trace", TOOL)
sense_trace = importlib.util.module_from_spec(spec)
spec.loader.exec_module(sense_trace)

ARGS: argparse.Namespace
FAILED: list[str] = []
SETTINGS = [(n, band) for n in (1, 4, 8) for band in ("0.02", "0.05", "0.10")]


def check(cond: bool, what: str) -> None:
    """Raise AssertionError with @p what unless @p cond holds."""
    if not cond:
        raise AssertionError(what)


def tool(*args: str) -> subprocess.CompletedProcess:
    """Run tools/sense_trace.py with the replay program and @p args.

    In this process: its main() with sys.argv set, stdout and stderr
    caught, and the exit status as a process of its own has it.  A start
    of the script as a process costs about 90ms; without_loaded_channel_
    the_report_is_the_one_of_record and a_replay_that_answers_fewer_moves_
    than_sent_is_exit_2 start it as one.
    """
    argv = [str(TOOL), "--replay", str(ARGS.replay), *args]
    out, err = io.StringIO(), io.StringIO()
    saved = sys.argv
    sys.argv = argv
    try:
        with contextlib.redirect_stdout(out), contextlib.redirect_stderr(err):
            try:
                code = sense_trace.main()
            except SystemExit as end:
                if end.code is None or isinstance(end.code, int):
                    code = end.code or 0
                else:
                    print(end.code, file=sys.stderr)
                    code = 1
            except Exception:  # noqa: BLE001 - a crash is exit 1, as a process
                traceback.print_exc()
                code = 1
    finally:
        sys.argv = saved
    return subprocess.CompletedProcess(argv, code, out.getvalue(),
                                       err.getvalue())


def work(name: str, text: str | None = None) -> pathlib.Path:
    """The path @p name in the work folder.

    Write @p text to it as ASCII when given.
    """
    path = ARGS.work / name
    path.parent.mkdir(parents=True, exist_ok=True)
    if text is not None:
        path.write_bytes(text.encode("ascii"))
    return path


def is_sample(line: str) -> bool:
    """Whether @p line is a sample line of a trace."""
    got = sense_trace.read_line(line)
    return got is not None and got[0] == "s"


def fixture_log() -> str:
    """The text of the simulated console log fixture."""
    return (ARGS.fixtures / "sense-trace-sim.log").read_text("ascii")


def setting_rows(out: str, after: str) -> dict[tuple[int, str], list[str]]:
    """The nine rows of the table that follows the line @p after."""
    lines = out.splitlines()
    at = next(k for k, line in enumerate(lines) if line.startswith(after))
    rows = {}
    for line in lines[at + 2: at + 11]:
        cells = line.split()
        rows[(int(cells[0]), cells[1])] = cells[2:]
    return rows


# --- the cases ---------------------------------------------------------------

def the_fixtures_are_what_the_generator_writes() -> None:
    """The fixtures are what the generator writes."""
    log, csv = work("gen/sim.log"), work("gen/sim.csv")
    subprocess.run([str(ARGS.gen), str(log), str(csv)], check=True)
    raw = log.read_bytes()
    check(raw.count(b"\r\n") == raw.count(b"\n") > 9000,
          "the console's lines end CR LF")
    check(raw.replace(b"\r\n", b"\n")
          == (ARGS.fixtures / "sense-trace-sim.log").read_bytes(),
          "fixtures/sense-trace-sim.log is not what sense_trace_gen "
          "writes; see this file's head")
    check(csv.read_bytes()
          == (ARGS.fixtures / "sense-trace-sim.csv").read_bytes(),
          "fixtures/sense-trace-sim.csv is not what sense_trace_gen writes")
    # About 8 bytes a sample, line end included.
    samples = sum(1 for line in raw.split(b"\r\n")
                  if is_sample(line.decode("ascii")))
    check(samples == 562 + 8881, f"{samples} sample lines")
    check(len(raw) / samples < 8.7, "more than 8.7 bytes a sample")


def the_report_on_the_fixture() -> None:
    """The report on the fixture."""
    out_dir = work("report")
    r = tool(str(ARGS.fixtures / "sense-trace-sim.log"), "--servo-csv",
             str(ARGS.fixtures / "sense-trace-sim.csv"), "--out",
             str(out_dir))
    check(r.returncode == 0, f"exit {r.returncode}: {r.stderr}")
    out = r.stdout
    check("2 trace(s), 2 other line(s)" in out, "two traces, two others")
    check("4 travel time(s), 4 paired with a move" in out, "the pairing")
    check("trace 1: trigger key at tick 20400 ms, 562 samples over "
          "561.0 ms, 23 voltages, 0 records missing" in out, "trace 1")
    check("trace 2: trigger cmd at tick 22020 ms, 8881 samples over "
          "8880.0 ms, 370 voltages, 0 records missing" in out, "trace 2")
    check("ended by the console" in out and "ended by its time" in out,
          "how each ended")
    check(out.count("counts match the end line") == 2, "the counts")
    check("PROBLEM" not in out, "no problem")
    check("shunt 0.1 Ohm, Configuration 0x4007, part online, reset count 0"
          in out, "the set-up")
    # The model's noise is 0.02A peak to peak: 0.0104A from the mean.
    check("noise of the whole trace, 562 samples:" in out, "noise, trace 1")
    check("filter 1: mean 0.1204 A, standard deviation 0.0058 A, largest "
          "distance from the mean 0.0104 A" in out, "its figures")
    check("move 1 at 0.0 ms, channel 0 to 1800 us: before 0.119 A, holding "
          "0.119 A (idle level), threshold 0.020 A, horn 240 ms" in out,
          "move 1")
    check("move 3 at 3200.0 ms, channel 0 to 1800 us: before 0.120 A, "
          "holding 0.120 A (held before move 2), threshold 0.020 A, horn "
          "490 ms" in out, "move 3 takes the level its end was held at")
    # The model's horn takes 250ms for 300us and 500ms for 600us; a
    # mean of n samples shows the fall n - 1 samples later.
    arrival = setting_rows(out, "  arrival, ms from the command:")
    diff = setting_rows(out, "  arrival less the horn's travel time")
    total = setting_rows(out, "all traces, 4 move(s):")
    for n, band in SETTINGS:
        late = n - 1
        check(arrival[(n, band)] == [
            "4/4", "4/4", f"{250 + late}.0", f"{500 + late}.0",
            f"{500 + late}.0", f"{500 + late}.0"], f"arrival at {n} {band}")
        check(diff[(n, band)] == [f"+{10 + late}.0"] * 4,
              f"difference at {n} {band}")
        check(total[(n, band)] == ["4/4", "4/4", f"+{10 + late}.0", "ms",
                                   "over", "4", "move(s)"],
              f"median at {n} {band}")
    # The CSV files: a row a sample, the voltage on the rows that have one.
    one = (out_dir / "sense-trace-sim-trace-1.csv").read_text().splitlines()
    two = (out_dir / "sense-trace-sim-trace-2.csv").read_text().splitlines()
    check(one[0] == "time (ms);current (A);bus voltage (V);clipped",
          "the header")
    check(len(one) == 1 + 562 and len(two) == 1 + 8881, "a row a sample")
    check(one[1] == "-62.0;0.1244;;0", f"the first row: {one[1]}")
    check(all(row.endswith(";0") for row in one[1:] + two[1:]),
          "no clipped sample in the fixture")
    check(sum(1 for row in one[1:] if row.split(";")[2]) == 23,
          "23 voltages in trace 1")
    check(sum(1 for row in two[1:] if row.split(";")[2]) == 370,
          "370 voltages in trace 2")
    volts = [float(row.split(";")[2]) for row in two[1:]
             if row.split(";")[2]]
    # 6.0V less 0.4V an ampere: 5.952V holding, 5.62V moving.
    check(max(volts) == 5.952 and min(volts) == 5.616, "the rail's sag")
    times = [float(row.split(";")[0]) for row in two[1:]]
    check(all(b - a == 1.0 for a, b in zip(times, times[1:], strict=False)),
          "1 ms a row")
    check(max(float(row.split(";")[1]) for row in two[1:]) > 0.94,
          "the travel current")


def cr_lf_and_lf_read_the_same() -> None:
    """CR LF and LF read the same."""
    lf = work("eol/lf.log", fixture_log())
    crlf = work("eol/crlf.log", fixture_log().replace("\n", "\r\n"))
    a = tool(str(lf), "--no-csv")
    b = tool(str(crlf), "--no-csv")
    check(a.returncode == 0 and b.returncode == 0, "both read")
    check(a.stdout.splitlines()[1:] == b.stdout.splitlines()[1:],
          "the same report")
    check(not list((ARGS.work / "eol").glob("*.csv")), "--no-csv writes none")


def a_log_cut_off_inside_a_trace() -> None:
    """A log cut off inside a trace."""
    lines = fixture_log().splitlines()
    cut = work("cut.log", "\n".join(lines[:-1]) + "\n")
    r = tool(str(cut))
    check(r.returncode == 1, f"exit {r.returncode}")
    check("PROBLEM: no end line: the log stops inside the trace"
          in r.stdout, r.stdout[-400:])
    check("1 trace(s) with a problem" in r.stderr, r.stderr)
    # What was read is still written.
    check((ARGS.work / "cut-trace-2.csv").exists(), "the CSV of the rest")


def a_missing_line_does_not_match_the_end_line() -> None:
    """A missing line does not match the end line."""
    lines = fixture_log().splitlines()
    at = next(k for k, line in enumerate(lines) if line == "10,302")
    r = tool(str(work("short.log",
                      "\n".join(lines[:at] + lines[at + 1:]) + "\n")),
             "--no-csv")
    check(r.returncode == 1, f"exit {r.returncode}")
    check("PROBLEM: 561 sample line(s) read, the end line counts 562"
          in r.stdout, "the sample count")
    # A sample line the terminal lost inside the second trace's first
    # move: nobody knows where, so no move of that trace is replayed.
    move = next(k for k, line in enumerate(lines) if line.startswith("$C"))
    r = tool(str(work("short3.log", "\n".join(
        lines[:move + 200] + lines[move + 201:]) + "\n")), "--no-csv")
    check(r.returncode == 1, f"exit {r.returncode}")
    check("no move of this trace is replayed" in r.stdout
          and "arrival, ms from the command" not in r.stdout
          and "all traces" not in r.stdout, "not replayed")
    volt = next(k for k, line in enumerate(lines) if line.startswith("v"))
    mark = next(k for k, line in enumerate(lines) if line.startswith("$C"))
    text = "\n".join(line for k, line in enumerate(lines)
                     if k not in (volt, mark)) + "\n"
    r = tool(str(work("short2.log", text)), "--no-csv")
    check(r.returncode == 1, f"exit {r.returncode}")
    check("PROBLEM: 22 voltage line(s) read, the end line counts 23"
          in r.stdout, "the voltage count")
    check("PROBLEM: 3 trigger line(s) read, the end line counts 4"
          in r.stdout, "the trigger count")


def a_trace_that_starts_inside_another() -> None:
    """A trace that starts inside another."""
    lines = fixture_log().splitlines()
    end = next(k for k, line in enumerate(lines) if line.startswith("$Z"))
    r = tool(str(work("nested.log",
                      "\n".join(lines[:end] + lines[end + 1:]) + "\n")),
             "--no-csv")
    check(r.returncode == 1, f"exit {r.returncode}")
    check("PROBLEM: no end line: the next trace starts inside it"
          in r.stdout, "said")
    check("trace 2:" in r.stdout and r.stdout.count("counts match") == 1,
          "the trace after it is read")


def dropped_records_are_counted_against_the_end_line() -> None:
    """Dropped records are counted against the end line."""
    lines = fixture_log().splitlines()
    at = next(k for k, line in enumerate(lines) if line == "10,302")
    end = next(k for k, line in enumerate(lines) if line.startswith("$Z"))
    gap = lines[:at] + ["$L n=3", "40," + lines[at + 3].split(",")[1]]
    body = gap + lines[at + 4:end] + ["$Z n=1 s=559 v=23 l=3 m=1 ml=0 e=k"]
    r = tool(str(work("lost.log", "\n".join(body + lines[end + 1:]) + "\n")))
    check(r.returncode == 0, f"exit {r.returncode}: {r.stdout[:600]}")
    check("559 samples over 561.0 ms, 23 voltages, 3 records missing"
          in r.stdout, "the gap keeps its time")
    rows = (ARGS.work / "lost-trace-1.csv").read_text().splitlines()
    check(rows[2].startswith("-61.0;") and rows[3].startswith("-57.0;"),
          f"4 ms across the gap: {rows[2]} {rows[3]}")
    # The end line counting another number of them is a problem.
    body[-1] = "$Z n=1 s=559 v=23 l=2 m=1 ml=0 e=k"
    r = tool(str(work("lost2.log", "\n".join(body) + "\n")), "--no-csv")
    check(r.returncode == 1, f"exit {r.returncode}")
    check("PROBLEM: the $L lines count 3 missing record(s), the end line 2"
          in r.stdout, "said")


def a_log_with_no_trace() -> None:
    """A log with no trace."""
    r = tool(str(work("none.log", "rcbench-iomcu: CAN up\n10,300\nv6000\n")))
    check(r.returncode == 1, f"exit {r.returncode}")
    # A sample line and a voltage line with no trace around them are a
    # trace's lines whose start line is lost.
    check("0 trace(s), 1 other line(s)" in r.stdout, r.stdout)
    check("PROBLEM: 2 line(s) of a trace outside a trace, the first is "
          "line 2: '10,300'" in r.stdout, r.stdout)
    check("no trace in the log" in r.stderr, r.stderr)
    r = tool(str(ARGS.work / "not-there.log"))
    check(r.returncode == 1 and "sense_trace:" in r.stderr, "a missing file")


def another_version_and_a_trace_without_a_shunt() -> None:
    """Another version and a trace without a shunt."""
    text = ("$T v=4 n=7 trig=key t=100 ms=10 len=10000\n"
            "$H dt_us=1000 shunt_uohm=0 cfg=0x0000 on=0 rst=0\n"
            "$K t=100\n"
            "$Z n=7 s=0 v=0 l=0 m=1 ml=0 e=t\n")
    r = tool(str(work("v4.log", text)))
    check(r.returncode == 1, f"exit {r.returncode}")
    check("PROBLEM: format version 4; this tool reads versions 2 and 3"
          in r.stdout, "the version")
    check("part not online" in r.stdout, "the part")
    check(not (ARGS.work / "v4-trace-7.csv").exists(),
          "no CSV without a shunt")
    # Version 1 is no version this tool reads either.
    r = tool(str(work("v1.log", text.replace("v=4", "v=1"))))
    check("PROBLEM: format version 1; this tool reads versions 2 and 3"
          in r.stdout, "version 1")
    # A header lost by the terminal.
    r = tool(str(work("noh.log", "$T v=2 n=1 trig=key t=100 ms=10 len=10\n"
                                 "$Z n=1 s=0 v=0 l=0 m=0 ml=0 e=t\n")))
    check(r.returncode == 1 and "PROBLEM: no $H line" in r.stdout, "no $H")
    r = tool(str(work("otherz.log",
                      "$T v=2 n=1 trig=key t=100 ms=10 len=10\n"
                      "$H dt_us=1000 shunt_uohm=100000 cfg=0x4007 on=1 "
                      "rst=0\n$Z n=2 s=0 v=0 l=0 m=0 ml=0 e=t\n")))
    check(r.returncode == 1
          and "PROBLEM: the end line is trace 2's" in r.stdout, "another n")


def synthetic(t0: int, moves: list[tuple[int, int]], edges: bool = False,
              high: int = 2000, edge_after: int = 120) -> str:
    """A trace at @p t0.

    0.12A held, and after each (ms, us) command a burst of @p high codes for
    100ms.  With @p edges an edge line @p edge_after tenths of a ms after each
    command line's time.
    """
    out = [f"$T v=2 n=1 trig=cmd t={t0} ms=0 len=4000",
           "$H dt_us=1000 shunt_uohm=100000 cfg=0x4007 on=1 rst=0"]
    n = 0
    last = moves[-1][0] + 600
    for ms in range(-60, last):
        for at, us in moves:
            if ms == at:
                t = (t0 + at * 10) & 0xFFFFFFFF
                out.append(f"$C t={t} ch=2 us={us}")
                if edges:
                    out.append(f"$E t={(t + edge_after) & 0xFFFFFFFF}")
        moving = any(at + 13 <= ms < at + 113 for at, _ in moves)
        out.append(f"{-600 if n == 0 else 10},{high if moving else 300}")
        n += 1
    marks = len(moves) * (2 if edges else 1)
    out.append(f"$Z n=1 s={n} v=0 l=0 m={marks} ml=0 e=t")
    return "\n".join(out) + "\n"


def times_run_across_the_wrap_of_the_count() -> None:
    """Times run across the wrap of the count."""
    # The trigger 20ms before the 0.1ms count wraps; the second command
    # 1s after it.
    t0 = (1 << 32) - 200
    traces, other, _ = sense_trace.parse_log(
        synthetic(t0, [(0, 1900), (1000, 1100)]))
    check(other == 0 and len(traces) == 1, "one trace")
    tr = traces[0]
    sense_trace.check(tr)
    check(not tr.problems, str(tr.problems))
    check([m[1] for m in tr.marks] == [0, 10000], "the commands' times")
    check(tr.t[0] == -600 and tr.t[-1] == tr.t[0] + 10 * (len(tr.t) - 1),
          "the samples' times")
    r = tool(str(work("wrap.log", synthetic(t0, [(0, 1900), (1000, 1100)]))),
             "--no-csv")
    check(r.returncode == 0, f"exit {r.returncode}: {r.stderr}")
    arrival = setting_rows(r.stdout, "  arrival, ms from the command:")
    check(arrival[(1, "0.05")] == ["2/2", "2/2", "113.0", "113.0"],
          f"the arrivals: {arrival[(1, '0.05')]}")
    # A second trace later in the log lies later, wrap or not.
    two = (synthetic(t0, [(0, 1900)])
           + synthetic(5000, [(0, 1100)]).replace(" n=1 ", " n=2 "))
    traces, _, _ = sense_trace.parse_log(two)
    check(traces[1].t0_abs - traces[0].t0_abs == 5200, "0.52 s on")


def clipped_samples_are_said_and_time_no_arrival() -> None:
    """Clipped samples are said and time no arrival."""
    r = tool(str(work("clip.log", synthetic(1000, [(0, 1900)], high=4095))),
             "--no-csv")
    check(r.returncode == 0, f"exit {r.returncode}: {r.stderr}")
    check("100 sample(s) at the end of the range: at or past it"
          in r.stdout, "said")
    arrival = setting_rows(r.stdout, "  arrival, ms from the command:")
    # Seen at the first clipped sample; arrived at the first with a value.
    check(arrival[(1, "0.05")] == ["1/1", "1/1", "113.0"],
          f"{arrival[(1, '0.05')]}")
    # The last code before the end is a value: nothing is said, and the
    # bottom's end code is a clip as the top's is.
    r = tool(str(work("near.log", synthetic(1000, [(0, 1900)], high=4094))),
             "--no-csv")
    check("at the end of the range" not in r.stdout, "4094 is a value")
    r = tool(str(work("low.log", synthetic(1000, [(0, 1900)], high=-4096))),
             "--no-csv")
    check("100 sample(s) at the end of the range" in r.stdout, "-4096")
    r = tool(str(work("low2.log", synthetic(1000, [(0, 1900)], high=-4095))),
             "--no-csv")
    check("at the end of the range" not in r.stdout, "-4095 is a value")


def a_clipped_sample_is_marked_in_the_csv() -> None:
    """Each end code and the code next to it, at the top and the bottom.

    The end codes are clipped rows, the codes inside are values.
    """
    for high, clip in ((4095, "1"), (4094, "0"), (-4096, "-1"),
                       (-4095, "0")):
        log = work(f"csv{high}.log", synthetic(1000, [(0, 1900)], high=high))
        r = tool(str(log), "--out", str(ARGS.work))
        check(r.returncode == 0, f"exit {r.returncode}: {r.stderr}")
        rows = (ARGS.work / f"csv{high}-trace-1.csv").read_text().splitlines()
        check(rows[0].split(";") == ["time (ms)", "current (A)",
                                     "bus voltage (V)", "clipped"],
              f"the header at {high}")
        cells = [row.split(";") for row in rows[1:]]
        check(all(len(c) == 4 for c in cells), f"four columns at {high}")
        moving = [c for c in cells if 13.0 <= float(c[0]) < 113.0]
        check(len(moving) == 100 and all(c[3] == clip for c in moving),
              f"{high} reads clipped {clip}")
        check(all(c[3] == "0" for c in cells if c not in moving),
              f"the held level at {high} is a value")


def edge_lines_are_the_moves_when_there_are_any() -> None:
    """Edge lines are the moves when there are any."""
    text = synthetic(1000, [(0, 1900), (1000, 1100)], edges=True)
    r = tool(str(work("edge.log", text)), "--no-csv")
    check(r.returncode == 0, f"exit {r.returncode}: {r.stderr}")
    # Each edge 12ms after its command line, with that line's pulse.
    check("move 1 at 12.0 ms, channel 2 to 1900 us" in r.stdout, "move 1")
    check("move 2 at 1012.0 ms, channel 2 to 1100 us" in r.stdout, "move 2")
    arrival = setting_rows(r.stdout, "  arrival, ms from the command:")
    check(arrival[(1, "0.05")] == ["2/2", "2/2", "101.0", "101.0"],
          f"{arrival[(1, '0.05')]}")


def an_edge_takes_the_command_line_nearest_to_it() -> None:
    """An edge takes the command line nearest to it."""
    # A command line's time one frame late: 20ms after its edge.  The
    # edge still has its channel and pulse, and with them the level its
    # end was held at.
    moves = [(0, 1900), (1000, 1100), (2000, 1900)]
    r = tool(str(work("late.log", synthetic(1000, moves, edges=True,
                                            edge_after=-200))), "--no-csv")
    check(r.returncode == 0, f"exit {r.returncode}: {r.stderr}")
    check("move 1 at -20.0 ms, channel 2 to 1900 us" in r.stdout, "move 1")
    check("move 3 at 1980.0 ms, channel 2 to 1900 us" in r.stdout
          and "(held before move 2)" in r.stdout, "move 3's level")
    # 31ms apart is another command's: the edge is a move with no
    # channel, and the command a move at its own time.
    r = tool(str(work("far.log", synthetic(1000, moves, edges=True,
                                           edge_after=-310))), "--no-csv")
    check("move 1 at -31.0 ms, edge" in r.stdout, r.stdout[-900:])
    check("move 2 at 0.0 ms, channel 2 to 1900 us" in r.stdout
          and "move 6 at 2000.0 ms, channel 2 to 1900 us" in r.stdout,
          "the commands are moves")


def a_command_with_no_edge_line_is_a_move() -> None:
    """A command with no edge line is a move."""
    # Three commands, an edge line for the first and the third: the
    # second is a move at its command line's time.
    lines = synthetic(1000, [(0, 1900), (1000, 1100), (2000, 1900)],
                      edges=True).splitlines()
    at = [k for k, line in enumerate(lines) if line.startswith("$E")][1]
    del lines[at]
    lines[-1] = lines[-1].replace("m=6", "m=5")
    r = tool(str(work("noedge.log", "\n".join(lines) + "\n")), "--no-csv")
    check(r.returncode == 0, f"exit {r.returncode}: {r.stdout[-600:]}")
    check("move 1 at 12.0 ms, channel 2 to 1900 us" in r.stdout, "move 1")
    check("move 2 at 1000.0 ms, channel 2 to 1100 us" in r.stdout, "move 2")
    check("move 3 at 2012.0 ms, channel 2 to 1900 us: before 0.120 A, "
          "holding 0.120 A (held before move 2)" in r.stdout, "move 3")
    arrival = setting_rows(r.stdout, "  arrival, ms from the command:")
    check(arrival[(1, "0.05")] == ["3/3", "3/3", "101.0", "113.0", "101.0"],
          f"{arrival[(1, '0.05')]}")
    # A command line is one edge's: of two edge lines within 30ms of it
    # the nearer has its channel and pulse, the other none.
    lines = synthetic(1000, [(0, 1900), (1000, 1100)],
                      edges=True).splitlines()
    at = next(k for k, line in enumerate(lines) if line.startswith("$E"))
    t = int(lines[at].split("=")[1])
    lines.insert(at + 1, f"$E t={t + 100}")
    lines[-1] = lines[-1].replace("m=4", "m=5")
    r = tool(str(work("twoedge.log", "\n".join(lines) + "\n")), "--no-csv")
    check("move 1 at 12.0 ms, channel 2 to 1900 us" in r.stdout
          and "move 2 at 22.0 ms, edge" in r.stdout
          and "move 3 at 1012.0 ms, channel 2 to 1100 us" in r.stdout,
          r.stdout[-900:])


def edges_and_commands_are_paired_as_many_as_can_be() -> None:
    """Edges and commands are paired as many as can be."""
    limit = 300
    pair = sense_trace.pair_near
    # Commands at 80 and 115ms, edges at 100 and 140ms: the nearest
    # pair of all, 100 with 115, leaves the edge at 140ms none.
    check(pair([1000, 1400], [800, 1150], limit) == {0: 0, 1: 1},
          f"{pair([1000, 1400], [800, 1150], limit)}")
    # The same with the lists not in the order of their times.
    check(pair([1400, 1000], [1150, 800], limit) == {0: 0, 1: 1}, "order")
    # The limit itself pairs, 0.1ms more does not.
    check(pair([1000], [700], limit) == {0: 0}, "at the limit")
    check(pair([1000], [699], limit) == {}, "past it")
    check(pair([1000], [1300], limit) == {0: 0}, "at the limit, after")
    check(pair([1000], [1301], limit) == {}, "past it, after")
    # With as many pairs either way, the least distance in sum: of two
    # edges at one command the nearer has it, and of two commands at one
    # edge the nearer.
    check(pair([1000, 1100], [1090], limit) == {1: 0}, "two edges")
    check(pair([1000], [900, 1020], limit) == {0: 1}, "two commands")
    # A chain: every line within the limit of two others, one way to pair
    # all three.
    check(pair([1000, 1250, 1500], [1240, 1490, 1740], limit)
          == {0: 0, 1: 1, 2: 2}, "the chain")
    # None of either.
    check(pair([], [5], limit) == {} and pair([5], [], limit) == {}, "none")
    # Lines at one time: each edge one command.
    check(sorted(pair([1000, 1000], [1000, 1000], limit).values()) == [0, 1],
          "equal times")
    # Through the tool: the commands' lines 20ms and 25ms before their
    # edges, 35ms apart.
    out = synthetic(1000, [(0, 1900), (35, 1100), (1000, 1500)]
                    ).splitlines()
    # Edge lines at 20ms and 60ms, each behind the samples of before
    # it: 15 sample lines before the second command's line, and 25 after.
    second = next(k for k, line in enumerate(out)
                  if line.startswith("$C t=1350 "))
    out.insert(second + 26, "$E t=1600")
    out.insert(second - 15, "$E t=1200")
    out[-1] = out[-1].replace("m=3", "m=5")
    r = tool(str(work("chain.log", "\n".join(out) + "\n")), "--no-csv")
    check("move 1 at 20.0 ms, channel 2 to 1900 us" in r.stdout
          and "move 2 at 60.0 ms, channel 2 to 1100 us" in r.stdout
          and "move 3 at 1000.0 ms, channel 2 to 1500 us" in r.stdout,
          r.stdout[-1200:])
    check(", edge" not in r.stdout, "no edge without its command")


def commands_within_30_ms_are_not_replayed() -> None:
    """Commands within 30ms are not replayed."""
    # Two outputs commanded in one frame, and one alone 1s later.
    lines = synthetic(1000, [(0, 1900), (1000, 1100)]).splitlines()
    at = next(k for k, line in enumerate(lines) if line.startswith("$C"))
    lines.insert(at + 1, lines[at].replace("ch=2", "ch=3"))
    lines[-1] = lines[-1].replace("m=2", "m=3")
    r = tool(str(work("frame.log", "\n".join(lines) + "\n")), "--no-csv")
    check(r.returncode == 0, f"exit {r.returncode}: {r.stdout[-600:]}")
    for n, ch in ((1, 2), (2, 3)):
        check(f"move {n} at 0.0 ms, channel {ch} to 1900 us: another "
              "command within 30 ms, the current is of both, not replayed"
              in r.stdout, f"move {n}")
    arrival = setting_rows(r.stdout, "  arrival, ms from the command:")
    check(arrival[(1, "0.05")] == ["1/3", "1/3", "-", "-", "113.0"],
          f"{arrival[(1, '0.05')]}")
    # 30ms apart is together.  31ms is not: both are replayed, the
    # first ends at the second, and the second starts inside the first's
    # current and does not come back to its level.
    for apart, want in ((30, ["1/3", "1/3", "-", "-", "113.0"]),
                        (31, ["2/3", "1/3", "cut", "cut", "113.0"])):
        text = synthetic(1000, [(0, 1900), (apart, 1100), (1000, 1500)])
        r = tool(str(work(f"apart{apart}.log", text)), "--no-csv")
        arrival = setting_rows(r.stdout, "  arrival, ms from the command:")
        check(arrival[(1, "0.05")] == want,
              f"{apart} ms: {arrival[(1, '0.05')]}")


def outputs_log(cmds: list[tuple[int, int, int]], drawing: tuple = (2,),
                ends: tuple = (), edges: tuple = (),
                trig: str = "cmd") -> str:
    """A trace of several outputs on the one shunt.

    0.12A held, and after each (ms, channel, us) command of a channel in @p
    drawing a burst of 0.8A for 100ms.  @p ends are (ms, channel, us) $D lines,
    @p edges the ms of edge lines.
    """
    t0 = 1000
    out = [f"$T v=2 n=1 trig={trig} t={t0} ms=0 len=4000",
           "$H dt_us=1000 shunt_uohm=100000 cfg=0x4007 on=1 rst=0"]
    n = 0
    marks = 0
    last = max([at for at, _, _ in cmds] + list(edges) + [0]) + 600
    for ms in range(-60, last):
        t = t0 + ms * 10
        for kind, lines in (("C", cmds), ("D", ends)):
            for at, ch, us in lines:
                if at == ms:
                    out.append(f"${kind} t={t} ch={ch} us={us}")
                    marks += 1
        if ms in edges:
            out.append(f"$E t={t}")
            marks += 1
        moving = any(at + 13 <= ms < at + 113 for at, ch, _ in cmds
                     if ch in drawing)
        out.append(f"{-600 if n == 0 else 10},{2000 if moving else 300}")
        n += 1
    out.append(f"$Z n=1 s={n} v=0 l=0 m={marks} ml=0 e=t")
    return "\n".join(out) + "\n"


LOADED = "--loaded-channel"
REFUSED = "another command within 30 ms, the current is of both"


def body(r: subprocess.CompletedProcess, drop: int = 1) -> list[str]:
    """A report without its first @p drop lines.

    The log's, which has the path, and with 2 the line on the loaded channels.
    """
    return r.stdout.splitlines()[drop:]


def without_loaded_channel_the_report_is_the_one_of_record() -> None:
    """Without loaded channel the report is the one of record."""
    # fixtures/sense-trace-sim.report.txt is the report on the fixtures,
    # named as they are in their directory, with no --loaded-channel.
    want = (ARGS.fixtures / "sense-trace-sim.report.txt").read_text("ascii")
    args = [sys.executable, str(TOOL), "--replay",
            str(ARGS.replay.resolve()), "sense-trace-sim.log",
            "--servo-csv", "sense-trace-sim.csv", "--no-csv"]
    r = subprocess.run(args, cwd=ARGS.fixtures, capture_output=True,
                       text=True)
    check(r.returncode == 0 and r.stderr == "", f"exit {r.returncode}")
    check(r.stdout == want, "the report on the fixtures is not "
          "fixtures/sense-trace-sim.report.txt")
    check("loaded channel" not in r.stdout, "no line on the option")
    # Its one channel named as loaded: the same report with the one line.
    r = subprocess.run([*args, LOADED, "0"], cwd=ARGS.fixtures,
                       capture_output=True, text=True)
    lines = want.splitlines()
    lines.insert(1, "loaded channel(s) 0: no line of another channel in "
                    "the log")
    check(r.returncode == 0 and r.stdout.splitlines() == lines,
          r.stdout[:400])


ONE = [(0, 2, 1900), (1000, 2, 1100), (2000, 2, 1900)]


def a_loaded_channel_leaves_out_the_other_channels_commands() -> None:
    """A loaded channel leaves out the other channels commands."""
    # Three outputs that start in one frame, then two commanded in every
    # frame, and a servo on one of them.
    both = sorted(ONE + [(at, 3, us) for at, _, us in ONE] + [(0, 1, 1000)])
    alone = tool(str(work("one.log", outputs_log(ONE))), "--no-csv")
    check(alone.returncode == 0 and "3/3" in alone.stdout, "one output")
    log = str(work("both.log", outputs_log(both)))
    r = tool(log, "--no-csv")
    check(r.returncode == 0, f"exit {r.returncode}: {r.stderr}")
    check(r.stdout.count(REFUSED) == 7, "all seven are refused")
    check("all traces, 7 move(s):\n  7 move(s) not replayed" in r.stdout,
          "the sum says them")
    arrival = setting_rows(r.stdout, "  arrival, ms from the command:")
    check(all(row[:2] == ["0/7", "0/7"] for row in arrival.values()),
          f"{arrival}")
    r = tool(log, "--no-csv", LOADED, "2")
    check(r.returncode == 0 and r.stderr == "",
          f"exit {r.returncode}: {r.stderr}")
    check(r.stdout.splitlines()[1] == "loaded channel(s) 2: 4 command "
          "line(s) of channel(s) 1, 3 left out", r.stdout.splitlines()[1])
    # What is left is the report of the log with that output alone.
    check(body(r, 2) == body(alone), "not the report of the one output")
    check(REFUSED not in r.stdout, "none is refused")
    # The other one named: its commands are the moves, at their times
    # and with their pulses, and the current after each is read as its.
    r = tool(log, "--no-csv", LOADED, "3")
    check(r.stdout.splitlines()[1] == "loaded channel(s) 3: 4 command "
          "line(s) of channel(s) 1, 2 left out", r.stdout.splitlines()[1])
    check(body(r, 2) == [line.replace("channel 2 to", "channel 3 to")
                         for line in body(alone)], "channel 3's report")


def a_command_of_another_channel_30_ms_before_and_after_a_move() -> None:
    """A command of another channel 30ms before and after a move."""
    # Channel 3 commanded 30ms before the first move, 30ms after the
    # second, 1ms before the third and 31ms after the fourth: within
    # the 30ms each time but the last.
    moves = [*ONE, (3000, 2, 1100)]
    near = [(-30, 3, 1900), (1030, 3, 1100), (1999, 3, 1900),
            (3031, 3, 1100)]
    alone = tool(str(work("near-one.log", outputs_log(moves))), "--no-csv")
    log = str(work("near.log", outputs_log(sorted(moves + near))))
    r = tool(log, "--no-csv")
    check(r.returncode == 0, f"exit {r.returncode}: {r.stderr}")
    check(r.stdout.count(REFUSED) == 6, f"{r.stdout.count(REFUSED)} of 8")
    for n, at, ch in ((7, "3000.0", 2), (8, "3031.0", 3)):
        check(f"move {n} at {at} ms, channel {ch} to 1100 us: before"
              in r.stdout, f"31 ms apart: move {n} is replayed")
    r = tool(log, "--no-csv", LOADED, "2")
    check(r.returncode == 0, f"exit {r.returncode}: {r.stderr}")
    check(r.stdout.splitlines()[1] == "loaded channel(s) 2: 4 command "
          "line(s) of channel(s) 3 left out", r.stdout.splitlines()[1])
    # The trace is 31ms longer by its last command; below the trace's
    # own line the report is the one of the output alone.
    check(body(r, 3) == body(alone, 2) and len(body(r, 3)) > 20,
          "not the report of the one output")
    arrival = setting_rows(r.stdout, "all traces, 4 move(s):")
    check(all(row[:2] == ["4/4", "4/4"] for row in arrival.values()),
          f"{arrival}")


def two_loaded_channels_in_one_frame_are_still_not_replayed() -> None:
    """Two loaded channels in one frame are still not replayed."""
    both = sorted(ONE + [(at, 3, us) for at, _, us in ONE[:2]]
                  + [(0, 1, 1000)])
    log = str(work("loaded-both.log", outputs_log(both, drawing=(2, 3))))
    # Every channel of the log named, in any order and one twice: the
    # report without the option, with the one line.
    plain = tool(log, "--no-csv")
    r = tool(log, "--no-csv", LOADED, "3", LOADED, "1", LOADED, "2",
             LOADED, "3")
    check(r.returncode == 0, f"exit {r.returncode}: {r.stderr}")
    check(r.stdout.splitlines()[1] == "loaded channel(s) 1, 2, 3: no line "
          "of another channel in the log", r.stdout.splitlines()[1])
    check(body(r, 2) == body(plain) and r.stdout.count(REFUSED) == 5,
          "every channel loaded is the report without the option")
    # Channels 2 and 3 loaded: channel 1 is left out, and the two in one
    # frame are of both.  The move channel 2 makes alone is replayed.
    r = tool(log, "--no-csv", LOADED, "2", LOADED, "3")
    check(r.stdout.splitlines()[1] == "loaded channel(s) 2, 3: 1 command "
          "line(s) of channel(s) 1 left out", r.stdout.splitlines()[1])
    for n, at, ch, us in ((1, "0.0", 2, 1900), (2, "0.0", 3, 1900),
                          (3, "1000.0", 2, 1100), (4, "1000.0", 3, 1100)):
        check(f"move {n} at {at} ms, channel {ch} to {us} us: {REFUSED}, "
              "not replayed" in r.stdout, f"move {n}")
    check("move 5 at 2000.0 ms, channel 2 to 1900 us: before" in r.stdout,
          "move 5")
    check("all traces, 5 move(s):\n  4 move(s) not replayed" in r.stdout,
          "the sum says them")
    arrival = setting_rows(r.stdout, "  arrival, ms from the command:")
    check(arrival[(1, "0.05")][:2] == ["1/5", "1/5"],
          f"{arrival[(1, '0.05')]}")


def a_loaded_channel_with_no_command_in_the_log() -> None:
    """A loaded channel with no command in the log."""
    log = str(work("absent.log", outputs_log(ONE)))
    r = tool(log, "--no-csv", LOADED, "5")
    check(r.returncode == 0 and r.stderr == "",
          f"exit {r.returncode}: {r.stderr}")
    check(r.stdout.splitlines()[1] == "loaded channel(s) 5: 3 command "
          "line(s) of channel(s) 2 left out; no command line of "
          "channel(s) 5", r.stdout.splitlines()[1])
    # No move: the trace's noise is of all its samples, and nothing is
    # replayed or summed.
    # Below the first line, which names the log by its path.
    said = r.stdout.split("\n", 1)[1]
    check("noise of the whole trace, 2660 samples:" in said
          and "move" not in said and "all traces" not in said,
          r.stdout[-600:])
    # One of three named is in the log: its moves, and the others said.
    r = tool(log, "--no-csv", LOADED, "2", LOADED, "65535", LOADED, "0")
    check(r.stdout.splitlines()[1] == "loaded channel(s) 0, 2, 65535: no "
          "line of another channel in the log; no command line of "
          "channel(s) 0, 65535", r.stdout.splitlines()[1])
    check("all traces, 3 move(s):" in r.stdout, "channel 2's moves")
    # A log whose traces have no command line: a key trace.
    key = outputs_log([], trig="key").splitlines()
    key[0] = key[0].replace("len=4000", "len=10000")
    key.insert(2, "$K t=1000")
    key[-1] = key[-1].replace("m=0", "m=1")
    log = str(work("key.log", "\n".join(key) + "\n"))
    plain = tool(log, "--no-csv")
    r = tool(log, "--no-csv", LOADED, "2")
    check(plain.returncode == 0 and r.returncode == 0,
          f"exit {plain.returncode}, {r.returncode}: {r.stderr}")
    check(r.stdout.splitlines()[1] == "loaded channel(s) 2: no line of "
          "another channel in the log; no command line of channel(s) 2",
          r.stdout.splitlines()[1])
    check(body(r, 2) == body(plain), "the key trace's report")


def a_loaded_channel_is_a_channel_as_a_command_line_writes_it() -> None:
    """A loaded channel is a channel as a command line writes it."""
    log = str(work("value.log", outputs_log(ONE)))
    for value in ("-1", "65536", "2.0", "02", "+2", "1_0", " 2", "2 ",
                  "0x2", "x", "", "2,3", "-0", "99999999999999999999"):
        r = tool(log, "--no-csv", LOADED, value)
        check(r.returncode == 2 and "is no channel" in r.stderr
              and r.stdout == "", f"{value!r}: exit {r.returncode}")
    r = tool(log, "--no-csv", LOADED)
    check(r.returncode == 2 and "expected one argument" in r.stderr,
          "no value")
    # A refused value beside a good one refuses the run.
    r = tool(log, "--no-csv", LOADED, "2", LOADED, "65536")
    check(r.returncode == 2 and r.stdout == "", "one of two refused")
    for value in ("0", "65535"):
        r = tool(log, "--no-csv", LOADED, value)
        check(r.returncode == 0
              and r.stdout.splitlines()[1].startswith(
                  f"loaded channel(s) {value}: 3 command line(s) of "
                  "channel(s) 2 left out"), f"{value}: {r.stderr}")
    # A trace with a problem stays one: nothing of it is replayed.
    lines = outputs_log(ONE).splitlines()
    del lines[5]
    r = tool(str(work("value-short.log", "\n".join(lines) + "\n")),
             "--no-csv", LOADED, "2")
    check(r.returncode == 1 and "no move of this trace is replayed"
          in r.stdout and r.stdout.splitlines()[1].startswith(
              "loaded channel(s) 2: no line of another"), r.stdout[:300])


def lines_that_end_and_stamp_another_channels_command_are_left_out() -> None:
    """Lines that end and stamp another channel's command are left out."""
    # Channel 2's command is slewed and ends at 1950us; channel 3's too,
    # at 1150us, and its $D line is no end of channel 2's command.
    cmds = [(0, 2, 1900), (500, 3, 1100), (1000, 2, 1100)]
    ends = [(40, 2, 1950), (540, 3, 1150)]
    log = str(work("ends.log", outputs_log(cmds, ends=ends)))
    r = tool(log, "--no-csv", LOADED, "2")
    check(r.returncode == 0, f"exit {r.returncode}: {r.stderr}")
    check(r.stdout.splitlines()[1] == "loaded channel(s) 2: 1 command "
          "line(s), 1 $D line(s) of channel(s) 3 left out",
          r.stdout.splitlines()[1])
    check("2 move(s)" in r.stdout
          and "move 1 at 0.0 ms, channel 2 to 1950 us" in r.stdout
          and "move 2 at 1000.0 ms, channel 2 to 1100 us" in r.stdout,
          r.stdout[-900:])
    # Edge lines carry no channel.  The first stands 12ms after a frame
    # with both channels in it: the loaded one's command has it.  The
    # second has channel 3's command alone near it and is that output's.
    # The fourth has no command near it and is a move, as without the
    # option.
    cmds = [(0, 2, 1900), (0, 3, 1900), (1000, 3, 1100), (2000, 2, 1100)]
    log = str(work("stamps.log",
                   outputs_log(cmds, edges=(12, 1012, 2012, 2400))))
    r = tool(log, "--no-csv", LOADED, "2")
    check(r.returncode == 0, f"exit {r.returncode}: {r.stderr}")
    check(r.stdout.splitlines()[1] == "loaded channel(s) 2: 2 command "
          "line(s), 1 edge line(s) of channel(s) 3 left out",
          r.stdout.splitlines()[1])
    check("3 move(s)" in r.stdout
          and "move 1 at 12.0 ms, channel 2 to 1900 us" in r.stdout
          and "move 2 at 2012.0 ms, channel 2 to 1100 us" in r.stdout
          and "move 3 at 2400.0 ms, edge" in r.stdout, r.stdout[-1500:])
    # 31ms from channel 3's command the edge is no command's: a move.
    log = str(work("stamps-far.log",
                   outputs_log(cmds, edges=(12, 1031, 2012))))
    r = tool(log, "--no-csv", LOADED, "2")
    check(r.stdout.splitlines()[1] == "loaded channel(s) 2: 2 command "
          "line(s) of channel(s) 3 left out", r.stdout.splitlines()[1])
    check("move 2 at 1031.0 ms, edge" in r.stdout
          and "move 3 at 2012.0 ms, channel 2 to 1100 us" in r.stdout,
          r.stdout[-1500:])
    # 30ms from it the edge is channel 3's.
    log = str(work("stamps-near.log",
                   outputs_log(cmds, edges=(12, 1030, 2012))))
    r = tool(log, "--no-csv", LOADED, "2")
    check("1 edge line(s) of channel(s) 3 left out" in r.stdout
          and "2 move(s)" in r.stdout and ", edge" not in r.stdout,
          r.stdout[-1500:])


def the_traces_alone_say_which_settings_time_every_move() -> None:
    """The traces alone say which settings time every move."""
    r = tool(str(ARGS.fixtures / "sense-trace-sim.log"), "--no-csv")
    check(r.returncode == 0, f"exit {r.returncode}: {r.stderr}")
    out = r.stdout
    check("not compared with the horn: no --servo-csv given. An arrival "
          "is when the current is back at the holding level, which can "
          "lead or lag the horn." in out, "said plainly")
    check("arrival less the horn" not in out
          and "median difference to the horn" not in out, "no comparison")
    every = ", ".join(f"filter {n} band {band} A" for n, band in SETTINGS)
    check("settings that see every move and time its arrival: " + every
          in out, "all nine")
    med = setting_rows(out, "median arrival, and the median distance from "
                            "filter 4 band 0.05 A")
    for n, band in SETTINGS:
        late = n - 1
        check(med[(n, band)] == [f"{500 + late}.0", "4", f"{late - 3:+d}.0",
                                 "4"],
              f"median at {n} {band}: {med[(n, band)]}")
    check("latest less earliest arrival of one move across the settings: "
          "median 7.0 ms, largest 7.0 ms over 4 move(s)" in out,
          "the spread")
    # A floor no move passes: no setting times every move.
    r = tool(str(ARGS.fixtures / "sense-trace-sim.log"), "--no-csv",
             "--floor", "1.5")
    check("settings that see every move and time its arrival: none"
          in r.stdout, "none")
    # Rows that pair with no move: said, and not compared.
    rows = (ARGS.fixtures / "sense-trace-sim.csv").read_text()
    r = tool(str(ARGS.fixtures / "sense-trace-sim.log"), "--no-csv",
             "--servo-csv", str(work("off.csv", rows)), "--csv-offset", "0")
    check("not compared with the horn: no row of the servo test's CSV "
          "file pairs with a move." in r.stdout, "no row pairs")


def a_trace_with_trigger_lines_not_written_is_not_replayed() -> None:
    """A trace with trigger lines not written is not replayed."""
    lines = synthetic(1000, [(0, 1900), (1000, 1100)]).splitlines()
    lines[-1] = lines[-1].replace("ml=0", "ml=1")
    r = tool(str(work("ml.log", "\n".join(lines) + "\n")), "--no-csv")
    check(r.returncode == 1, f"exit {r.returncode}")
    check("PROBLEM: 1 trigger line(s) were not written: a move may be "
          "missing" in r.stdout
          and "no move of this trace is replayed" in r.stdout, "said")
    check("arrival, ms from the command" not in r.stdout
          and "settings that see every move" not in r.stdout,
          "no replay")


def a_move_with_records_missing_inside_it_is_not_replayed() -> None:
    """A move with records missing inside it is not replayed."""
    lines = synthetic(1000, [(0, 1900), (1000, 1100)]).splitlines()
    # 3 records dropped 50ms into the first move's burst.
    first = next(k for k, line in enumerate(lines) if line == "10,2000")
    at = first + 50
    body = (lines[:at] + ["$L n=3", "40,2000"] + lines[at + 4:-1])
    n = sum(1 for line in body if is_sample(line))
    body.append(f"$Z n=1 s={n} v=0 l=3 m=2 ml=0 e=t")
    r = tool(str(work("gap.log", "\n".join(body) + "\n")), "--no-csv")
    check(r.returncode == 0, f"exit {r.returncode}: {r.stdout[-600:]}")
    check("move 1 at 0.0 ms, channel 2 to 1900 us: records are missing "
          "among its samples, not replayed" in r.stdout, "said")
    arrival = setting_rows(r.stdout, "  arrival, ms from the command:")
    check(arrival[(1, "0.05")] == ["1/2", "1/2", "-", "113.0"],
          f"{arrival[(1, '0.05')]}")
    check("1 move(s) not replayed; they count as not seen below"
          in r.stdout, "counted")
    check("settings that see every move and time its arrival: none"
          in r.stdout, "no setting sees every move")


def gap(lines: list[str], at: int) -> list[str]:
    """@p lines with the 3 sample lines before line @p at dropped."""
    code = lines[at].split(",")[1]
    body = lines[:at - 3] + ["$L n=3", f"40,{code}"] + lines[at + 1:-1]
    n = sum(1 for line in body if is_sample(line))
    return body + [f"$Z n=1 s={n} v=0 l=3 m=2 ml=0 e=t"]


def records_missing_at_the_ends_of_a_moves_samples() -> None:
    """Records missing at the ends of a move's samples."""
    lines = synthetic(1000, [(0, 1900), (1000, 1100)]).splitlines()
    cmd2 = next(k for k, line in enumerate(lines)
                if line.startswith("$C") and "us=1100" in line)
    # The last 3 samples before the second command: the end of the first
    # move's samples, and inside the 50ms the second takes its level
    # from.
    r = tool(str(work("gap-end.log", "\n".join(gap(lines, cmd2 - 1)) + "\n")),
             "--no-csv")
    arrival = setting_rows(r.stdout, "  arrival, ms from the command:")
    check(arrival[(1, "0.05")] == ["0/2", "0/2", "-", "-"],
          f"before the command: {arrival[(1, '0.05')]}")
    # The 3 samples before the first of the second move's 50ms: the
    # first move's samples, and the edge of the second's.
    r = tool(str(work("gap-edge.log",
                      "\n".join(gap(lines, cmd2 - 50)) + "\n")), "--no-csv")
    arrival = setting_rows(r.stdout, "  arrival, ms from the command:")
    check(arrival[(1, "0.05")] == ["0/2", "0/2", "-", "-"],
          f"at the window's edge: {arrival[(1, '0.05')]}")
    # 100ms before the second command: the first move's samples, and
    # the 200ms the second takes its threshold from.
    r = tool(str(work("gap-hold.log",
                      "\n".join(gap(lines, cmd2 - 100)) + "\n")), "--no-csv")
    check("move 2 at 1000.0 ms, channel 2 to 1100 us: records are missing "
          "in the 200 ms before it, not replayed" in r.stdout,
          r.stdout[-900:])
    arrival = setting_rows(r.stdout, "  arrival, ms from the command:")
    check(arrival[(1, "0.05")] == ["0/2", "0/2", "-", "-"],
          f"in the 200 ms: {arrival[(1, '0.05')]}")
    # 250ms before the second command: the first move alone.
    r = tool(str(work("gap-one.log",
                      "\n".join(gap(lines, cmd2 - 250)) + "\n")), "--no-csv")
    arrival = setting_rows(r.stdout, "  arrival, ms from the command:")
    check(arrival[(1, "0.05")] == ["1/2", "1/2", "-", "113.0"],
          f"the first alone: {arrival[(1, '0.05')]}")


def a_move_the_part_went_offline_in_is_not_replayed() -> None:
    """A move the part went offline in is not replayed."""
    lines = synthetic(1000, [(0, 1900), (1000, 1100)]).splitlines()
    first = next(k for k, line in enumerate(lines) if line == "10,2000")
    # Offline 50ms into the first burst, back 30ms of samples later.
    body = (lines[:first + 50] + ["$S on=0 rst=0"]
            + lines[first + 50:first + 80] + ["$S on=1 rst=0"]
            + lines[first + 80:])
    r = tool(str(work("offline.log", "\n".join(body) + "\n")), "--no-csv")
    check(r.returncode == 0, f"exit {r.returncode}: {r.stdout[-500:]}")
    check("move 1 at 0.0 ms, channel 2 to 1900 us: the part's state "
          "changed inside it, not replayed" in r.stdout, "said")
    arrival = setting_rows(r.stdout, "  arrival, ms from the command:")
    check(arrival[(1, "0.05")] == ["1/2", "1/2", "-", "113.0"],
          f"{arrival[(1, '0.05')]}")


def settings_are_compared_on_the_moves_both_time() -> None:
    """Settings are compared on both times of a move."""
    # Two moves: a burst of 100ms, and one of a single sample 0.04A
    # above the level, which a mean of 4 samples does not lift past the
    # threshold of 0.020A: the second is timed by filter 1 alone.
    lines = synthetic(1000, [(0, 1900), (1000, 1100)], high=400).splitlines()
    cmd2 = next(k for k, line in enumerate(lines)
                if line.startswith("$C") and "us=1100" in line)
    quiet = 0
    for k in range(cmd2, len(lines)):
        if lines[k] == "10,400":
            quiet += 1
            if quiet > 1:
                lines[k] = "10,300"
    r = tool(str(work("subset.log", "\n".join(lines) + "\n")), "--no-csv")
    check(r.returncode == 0, f"exit {r.returncode}: {r.stdout[-500:]}")
    arrival = setting_rows(r.stdout, "  arrival, ms from the command:")
    check(arrival[(1, "0.05")][:2] == ["2/2", "2/2"]
          and arrival[(4, "0.05")][:2] == ["1/2", "1/2"]
          and arrival[(8, "0.05")][:2] == ["1/2", "1/2"],
          f"{arrival[(1, '0.05')]} {arrival[(8, '0.05')]}")
    med = setting_rows(r.stdout, "median arrival, and the median distance "
                                 "from filter 4 band 0.05 A")
    # Filter 1 times both moves, the reference one of them: the distance
    # is over that one move, 1ms, not the medians' 50.5ms.
    check(med[(1, "0.05")] == ["63.5", "2", "-1.0", "1"],
          f"filter 1: {med[(1, '0.05')]}")
    check(med[(4, "0.05")] == ["114.0", "1", "+0.0", "1"],
          f"the reference: {med[(4, '0.05')]}")
    check(med[(8, "0.05")][1] == "1" and med[(8, "0.05")][3] == "1",
          f"filter 8: {med[(8, '0.05')]}")


def a_slewed_command_ends_at_its_d_line() -> None:
    """A slewed command ends at its D line."""
    # Three commands on a slewed channel: each $C line has the slew's
    # first pulse, each $D line the pulse it ended at.
    moves = [(0, 1501), (1000, 1799), (2000, 1101)]
    ends = {1501: 1900, 1799: 1100, 1101: 1900}
    lines = []
    for line in synthetic(1000, moves).splitlines():
        lines.append(line)
        got = sense_trace.read_line(line)
        if got is not None and got[1][0] == "C":
            # The last change before the frame the $C line is timed at.
            lines.append(f"$D t={got[1][1] - 150} ch=2 "
                         f"us={ends[got[1][3]]}")
    lines[-1] = lines[-1].replace("m=3", "m=6")
    r = tool(str(work("slew.log", "\n".join(lines) + "\n")), "--no-csv")
    check(r.returncode == 0, f"exit {r.returncode}: {r.stdout[-600:]}")
    check("move 1 at 0.0 ms, channel 2 to 1900 us" in r.stdout, "move 1")
    check("move 2 at 1000.0 ms, channel 2 to 1100 us" in r.stdout, "move 2")
    # Back at 1900us: the level it was held at before move 2.
    check("move 3 at 2000.0 ms, channel 2 to 1900 us: before 0.120 A, "
          "holding 0.120 A (held before move 2)" in r.stdout,
          "move 3's level")
    # The lines in the order of their times, each $D line before its $C
    # line: the same moves.
    swapped = list(lines)
    for k in range(len(swapped) - 1):
        if swapped[k].startswith("$C") and swapped[k + 1].startswith("$D"):
            swapped[k], swapped[k + 1] = swapped[k + 1], swapped[k]
    check(swapped != lines, "swapped")
    s = tool(str(work("slew2.log", "\n".join(swapped) + "\n")), "--no-csv")
    check(s.returncode == 0 and s.stdout.splitlines()[1:]
          == r.stdout.splitlines()[1:], "the same report")
    # A $D line of another channel, and one with no command before it,
    # change no move.
    odd = list(lines)
    at = next(k for k, line in enumerate(odd) if line.startswith("$C"))
    odd.insert(at, "$D t=100 ch=2 us=1234")
    odd.insert(at + 2, odd[at + 1].replace("ch=2", "ch=7")
               .replace("$C", "$D").replace("us=1501", "us=1777"))
    odd[-1] = odd[-1].replace("m=6", "m=8")
    r = tool(str(work("slew3.log", "\n".join(odd) + "\n")), "--no-csv")
    check(r.returncode == 0, f"exit {r.returncode}: {r.stdout[-600:]}")
    check("move 1 at 0.0 ms, channel 2 to 1900 us" in r.stdout
          and "1234" not in r.stdout and "1777" not in r.stdout, "move 1")


def let_go_log(version: int, cmd: str | None, t0: int = 1000) -> str:
    """Two commands of channel 2 at 0 and 1000ms.

    The first slews to 1700us and is let go at 980ms, 20ms before the second.
    Its $D line names @p cmd as its command (version 3), or none.
    """
    lines = synthetic(t0, [(0, 1501), (1000, 1101)]).splitlines()
    lines[0] = lines[0].replace("v=2", f"v={version}")
    at = next(k for k, line in enumerate(lines) if line.startswith("$C"))
    d_t = (t0 + 9800) & 0xFFFFFFFF
    lines.insert(at + 1, f"$D t={d_t} ch=2 us=1700"
                 + (f" cmd={cmd}" if cmd is not None else ""))
    lines[-1] = lines[-1].replace("m=2", "m=3")
    return "\n".join(lines) + "\n"


def a_d_line_ends_the_command_it_names() -> None:
    """A D line ends the command it names."""
    # Version 3: the $D line is the first command's end, also with its
    # command's time across the wrap of the 0.1ms count.
    for t0 in (1000, (1 << 32) - 200):
        r = tool(str(work(f"let3-{t0}.log", let_go_log(3, str(t0), t0))),
                 "--no-csv")
        check(r.returncode == 0, f"exit {r.returncode}: {r.stdout[-600:]}")
        check("move 1 at 0.0 ms, channel 2 to 1700 us" in r.stdout,
              f"v3 move 1 at {t0}")
        check("move 2 at 1000.0 ms, channel 2 to 1101 us" in r.stdout,
              f"v3 move 2 at {t0}")
    # Version 2, the same lines with no cmd=: the latest command no more
    # than 30ms after the $D line's time takes it, as before.
    r = tool(str(work("let2.log", let_go_log(2, None))), "--no-csv")
    check(r.returncode == 0, f"exit {r.returncode}: {r.stdout[-600:]}")
    check("move 1 at 0.0 ms, channel 2 to 1501 us" in r.stdout, "v2 move 1")
    check("move 2 at 1000.0 ms, channel 2 to 1700 us" in r.stdout,
          "v2 move 2")
    # A command time no $C line of the channel has: the line ends no move
    # of this trace, and nothing is wrong with it.
    r = tool(str(work("let3x.log", let_go_log(3, "999"))), "--no-csv")
    check(r.returncode == 0, f"exit {r.returncode}: {r.stdout[-600:]}")
    check("move 1 at 0.0 ms, channel 2 to 1501 us" in r.stdout
          and "move 2 at 1000.0 ms, channel 2 to 1101 us" in r.stdout,
          "an unknown command")
    # The same 500ms after the first command and before the second: the
    # earlier command of the channel is not taken for the one it names.
    r = tool(str(work("let3y.log", let_go_log(3, "6000"))), "--no-csv")
    check(r.returncode == 0, f"exit {r.returncode}: {r.stdout[-600:]}")
    check("move 1 at 0.0 ms, channel 2 to 1501 us" in r.stdout
          and "move 2 at 1000.0 ms, channel 2 to 1101 us" in r.stdout,
          "a command time between two commands")
    # A $D line of the other version's form is damage.
    for name, text in (("v3-old-d", let_go_log(3, None)),
                       ("v2-new-d", let_go_log(2, "1000"))):
        r = tool(str(work(f"{name}.log", text)), "--no-csv")
        check(r.returncode == 1
              and "1 line(s) that are no whole line of a trace" in r.stdout,
              f"{name}: {r.stdout[-400:]}")
    # cmd= past 32 bits is no number of the line.
    r = tool(str(work("big.log", let_go_log(3, str(1 << 32)))), "--no-csv")
    check(r.returncode == 1 and "no whole line" in r.stdout, "cmd= range")
    # A command of channel 1 in the same 0.1ms tick as channel 2's first,
    # either line first: the $D line of channel 1 at that time ends channel
    # 1's move alone.
    for first in (2, 1):
        lines = synthetic(1000, [(0, 1501), (1000, 1101)]).splitlines()
        lines[0] = lines[0].replace("v=2", "v=3")
        at = next(k for k, line in enumerate(lines) if line.startswith("$C"))
        lines.insert(at + (1 if first == 2 else 0),
                     "$C t=1000 ch=1 us=1301")
        lines.insert(at + 2, "$D t=9800 ch=1 us=1700 cmd=1000")
        lines[-1] = lines[-1].replace("m=2", "m=4")
        r = tool(str(work(f"tick{first}.log", "\n".join(lines) + "\n")),
                 "--no-csv")
        check(r.returncode == 0, f"exit {r.returncode}: {r.stdout[-600:]}")
        check("channel 2 to 1501 us" in r.stdout
              and "channel 1 to 1700 us" in r.stdout
              and "channel 2 to 1700 us" not in r.stdout,
              f"one tick, channel {first} first: {r.stdout[-900:]}")


def a_move_with_no_end_reads_cut_and_one_unseen_unseen() -> None:
    """A move with no end reads cut and one unseen unseen."""
    # The second command 50ms into the first move's burst; the third
    # with no burst at all.
    text = synthetic(1000, [(0, 1900), (63, 1100), (2000, 1900)])
    lines = text.splitlines()
    at = next(k for k, line in enumerate(lines)
              if line.startswith("$C") and "us=1900" in line and k > 100)
    quiet = lines[:at + 1] + ["10,300" if "," in line else line
                              for line in lines[at + 1:]]
    r = tool(str(work("cutmove.log", "\n".join(quiet) + "\n")), "--no-csv")
    check(r.returncode == 0, f"exit {r.returncode}: {r.stderr}")
    arrival = setting_rows(r.stdout, "  arrival, ms from the command:")
    check(arrival[(1, "0.05")] == ["2/3", "1/3", "cut", "113.0", "cut"],
          f"{arrival[(1, '0.05')]}")


def a_tail_of_vertical_tab_or_form_feed_is_a_cut_row() -> None:
    """A tail of vertical tab or form feed is a cut row."""
    whole = (ARGS.fixtures / "sense-trace-sim.csv").read_bytes()
    path = work("tail.csv")
    for tail, want in ((b" \t\r", False), (b"\x0b", True), (b"\x0c", True),
                       (b"\r\x0b", True)):
        path.write_bytes(whole + tail)
        rows, cut = sense_trace.read_travel(path)
        check(cut == want and len(rows) == 4,
              f"tail {tail!r}: cut {cut}, {len(rows)} rows")


def a_csv_row_without_its_line_feed_is_left_out() -> None:
    """A CSV row without its line feed is left out."""
    whole = (ARGS.fixtures / "sense-trace-sim.csv").read_bytes()
    check(whole.endswith(b"\n"), "the fixture ends on its line feed")
    last = whole.rindex(b"\n", 0, len(whole) - 1) + 1
    full = [(10.055, 240.0), (11.905, 490.0), (13.505, 490.0),
            (15.105, 490.0)]
    # Every cut inside the last row, its line feed included, reads as the
    # three rows before it; a cut at the row's start or after its line feed
    # is a whole file.
    for at in range(last, len(whole) + 1):
        path = work("cut.csv")
        path.write_bytes(whole[:at])
        rows, cut = sense_trace.read_travel(path)
        if at == len(whole):
            check(rows == full and not cut, f"whole: {rows} {cut}")
        else:
            check(rows == full[:3], f"cut at {at}: {rows}")
            check(cut == (at > last), f"cut at {at}: {cut}")
    # CR LF line ends read the same, and a cut between CR and LF is a cut.
    crlf = whole.replace(b"\n", b"\r\n")
    path = work("cut.csv")
    path.write_bytes(crlf)
    check(sense_trace.read_travel(path) == (full, False), "CR LF")
    path.write_bytes(crlf[:-1])
    check(sense_trace.read_travel(path) == (full[:3], True), "CR, no LF")
    # And the report says so.  Three of four equally spaced rows pair one
    # move along as well; the offset is given.
    path.write_bytes(whole[:-3])
    r = tool(str(ARGS.fixtures / "sense-trace-sim.log"), "--servo-csv",
             str(path), "--csv-offset", "12.345", "--no-csv")
    check(r.returncode == 0, f"exit {r.returncode}: {r.stderr}")
    check("3 travel time(s), 3 paired with a move" in r.stdout, r.stdout)
    check("its last row has no line feed: cut off, and left out"
          in r.stdout, "the cut is said")
    r = tool(str(ARGS.fixtures / "sense-trace-sim.log"), "--servo-csv",
             str(ARGS.fixtures / "sense-trace-sim.csv"), "--no-csv")
    check("no line feed" not in r.stdout, "a whole file says nothing")


def the_servo_csv_pairs_by_time() -> None:
    """The servo CSV pairs by time."""
    log = str(ARGS.fixtures / "sense-trace-sim.log")
    rows = (ARGS.fixtures / "sense-trace-sim.csv").read_text().splitlines()
    # Two rows of four equally spaced moves fit one move along as well.
    two = work("two.csv", "\n".join([rows[0], rows[2], rows[3]]) + "\n")
    r = tool(log, "--servo-csv", str(two), "--no-csv")
    check(r.returncode == 1, f"exit {r.returncode}")
    check("PROBLEM: another offset between the two clocks pairs as many"
          in r.stdout, "the tie is said")
    check("more than one way" in r.stderr, r.stderr)
    # Set by hand: the CSV's clock is 12.345s behind.
    r = tool(log, "--servo-csv", str(two), "--csv-offset", "12.345",
             "--no-csv")
    check(r.returncode == 0, f"exit {r.returncode}: {r.stderr}")
    check("2 travel time(s), 2 paired with a move" in r.stdout, "paired")
    diff = setting_rows(r.stdout, "  arrival less the horn's travel time")
    check(diff[(4, "0.05")] == ["-", "+13.0", "+13.0", "-"],
          f"moves 2 and 3: {diff[(4, '0.05')]}")
    total = setting_rows(r.stdout, "all traces, 4 move(s):")
    check(total[(4, "0.05")][2:] == ["+13.0", "ms", "over", "2", "move(s)"],
          "the median over the two")
    # Two rows nearest to one move: with the offset given the nearer one
    # is the move's, and the count is of moves.  With the offset to find
    # either row may be the move's: two answers.
    twice = work("twice.csv", "\n".join(
        [rows[0], rows[1], rows[1].replace("10.055", "10.105")]
        + rows[2:]) + "\n")
    check(twice.read_text().count("\n") == 6, "a row more")
    for extra, code in (([], 1), (["--csv-offset", "12.345"], 0)):
        r = tool(log, "--servo-csv", str(twice), "--no-csv", *extra)
        check(r.returncode == code, f"{extra}: exit {r.returncode}")
        check("5 travel time(s), 4 paired with a move" in r.stdout,
              f"{extra}: {r.stdout.splitlines()[1]}")
        check(("PROBLEM: another offset" in r.stdout) == (code == 1),
              f"{extra}: the tie")
    diff = setting_rows(r.stdout, "  arrival less the horn's travel")
    check(diff[(1, "0.05")] == ["+10.0"] * 4, f"{diff[(1, '0.05')]}")
    # Spacings that differ between the files: commands 1.6s apart in the
    # trace, rows 1.8s apart.  Only an offset between the two that put a
    # row on a command pairs both.
    def shifted(row: str, by: float) -> str:
        cells = row.split(";")
        cells[0] = f"{float(cells[0]) + by:.3f}"
        return ";".join(cells)
    apart = work("apart.csv", "\n".join(
        [rows[0], shifted(rows[2], -0.1), shifted(rows[3], 0.1)]) + "\n")
    r = tool(log, "--servo-csv", str(apart), "--no-csv", "--csv-offset",
             "12.345")
    check("2 travel time(s), 2 paired with a move" in r.stdout, "by hand")
    r = tool(log, "--servo-csv", str(apart), "--no-csv", "--pair-ms", "120")
    check("2 travel time(s), 2 paired with a move" in r.stdout,
          f"found: {r.stdout.splitlines()[1]}")
    # An offset that pairs nothing, and a decimal comma.
    r = tool(log, "--servo-csv", str(two), "--csv-offset", "0", "--no-csv")
    check(r.returncode == 0 and "0 paired with a move" in r.stdout
          and "arrival less" not in r.stdout, "nothing paired")
    comma = work("comma.csv", "\n".join(
        [rows[0]] + [row.replace(".", ",") for row in rows[1:]]) + "\n")
    r = tool(log, "--servo-csv", str(comma), "--no-csv")
    check(r.returncode == 0 and "4 paired with a move" in r.stdout,
          "a decimal comma")
    # A file without the encoder's column.
    bare = work("bare.csv", "time (s);test;step\n1.0;a;b\n")
    r = tool(log, "--servo-csv", str(bare), "--no-csv")
    check(r.returncode != 0 and "travel angle (ms)" in r.stderr, r.stderr)


def the_offset_that_pairs_the_most_is_found_between_the_obvious() -> None:
    """The offset that pairs the most is found between the obvious."""
    class At:
        def __init__(self, abs_s: float) -> None:
            self.abs_s = abs_s
            self.horn_ms = None
            self.horn_row = None
    # Commands at 0.22, 0.32, 0.49 and 0.85s; rows whose commands lie at
    # 0, 0.09 and 0.14s.  An offset of 0.27s pairs all three, each with
    # a move of its own; no offset that puts a row on a command does.
    moves = [At(t) for t in (0.22, 0.32, 0.49, 0.85)]
    rows = [(c + 0.1 + 0.1, 100.0) for c in (0.0, 0.09, 0.14)]
    n, _ = sense_trace.pair_rows(moves, rows, 0.15, None)
    check(n == 3, f"{n} paired")
    check([mv.horn_row for mv in moves[:3]] == [0, 1, 2],
          f"{[mv.horn_row for mv in moves]}")


def an_offset_that_puts_rows_at_the_tolerance_itself_is_tried() -> None:
    """An offset that puts rows at the tolerance itself is tried."""
    class At:
        def __init__(self, abs_s: float) -> None:
            self.abs_s = abs_s
            self.horn_ms = None
            self.horn_row = None

    def rows_at(*cmds: float) -> list[tuple[float, float]]:
        # The command lies the travel time and the 100ms hold before
        # the row: both exact in binary.
        return [(c + 0.5, 400.0) for c in cmds]
    # Commands at 0 and 1s, rows whose commands lie at 0 and 0.75s, 125
    # ms allowed: only the offset of 0.125s pairs both, each at the
    # tolerance itself.
    moves = [At(0.0), At(1.0)]
    n, tie = sense_trace.pair_rows(moves, rows_at(0.0, 0.75), 0.125, None)
    check(n == 2 and not tie, f"{n} paired, tie {tie}")
    check([mv.horn_row for mv in moves] == [0, 1], "each its own")
    # 1ms less allowed: no offset pairs both.
    moves = [At(0.0), At(1.0)]
    n, tie = sense_trace.pair_rows(moves, rows_at(0.0, 0.75), 0.124, None)
    check(n == 1 and tie, f"{n} paired, tie {tie}")
    # Times that are not exact in binary: 0.3s apart and 0.1s apart,
    # 100ms allowed.
    moves = [At(0.1), At(0.4)]
    n, tie = sense_trace.pair_rows(moves, rows_at(0.7, 0.8), 0.1, None)
    check(n == 2 and not tie, f"{n} paired, tie {tie}")
    # An offset given by hand that puts a row at the tolerance pairs it.
    moves = [At(0.0), At(1.0)]
    n, _ = sense_trace.pair_rows(moves, rows_at(0.0, 0.75), 0.125, 0.125)
    check(n == 2, f"{n} paired by hand")


def offsets_that_give_rows_to_other_moves_are_two_answers() -> None:
    """Offsets that give rows to other moves are two answers."""
    class At:
        def __init__(self, abs_s: float) -> None:
            self.abs_s = abs_s
            self.horn_ms = None
            self.horn_row = None

    def rows_at(*cmds: float) -> list[tuple[float, float]]:
        return [(c + 0.1 + 0.1, 100.0) for c in cmds]
    # Commands 50ms apart, rows whose commands lie at 0, 0.05 and 0.10s:
    # rows 1 and 2 fit as exactly as rows 2 and 3, at offsets 50ms apart,
    # which is inside the 150ms a pair may lie apart.
    moves = [At(0.0), At(0.05)]
    n, tie = sense_trace.pair_rows(moves, rows_at(0.0, 0.05, 0.10), 0.15,
                                   None)
    check(n == 2 and tie, f"{n} paired, tie {tie}")
    # The other direction: more commands than rows.
    moves = [At(0.0), At(0.05), At(0.10)]
    n, tie = sense_trace.pair_rows(moves, rows_at(0.0, 0.05), 0.15, None)
    check(n == 2 and tie, f"{n} paired, tie {tie}")
    # One row, two commands far apart: either may be its command.
    moves = [At(0.0), At(5.0)]
    n, tie = sense_trace.pair_rows(moves, rows_at(0.0), 0.15, None)
    check(n == 1 and tie, f"{n} paired, tie {tie}")
    # As many rows as commands, 50ms apart: one answer, however many
    # offsets inside the tolerance give it.
    moves = [At(0.0), At(0.05), At(0.10)]
    n, tie = sense_trace.pair_rows(moves, rows_at(0.0, 0.05, 0.10), 0.15,
                                   None)
    check(n == 3 and not tie, f"{n} paired, tie {tie}")
    check([mv.horn_row for mv in moves] == [0, 1, 2], "each its own")
    # Two rows that both lie at one command: either may be the command's,
    # with other commands paired and with none.
    moves = [At(0.0), At(1.0), At(2.5)]
    n, tie = sense_trace.pair_rows(moves, rows_at(0.0, 0.04, 1.0, 2.5),
                                   0.15, None)
    check(n == 3 and tie, f"{n} paired, tie {tie}")
    moves = [At(0.0)]
    n, tie = sense_trace.pair_rows(moves, rows_at(0.0, 0.05), 0.15, None)
    check(n == 1 and tie, f"{n} paired, tie {tie}")
    # One row and one command: one answer.
    moves = [At(0.0)]
    n, tie = sense_trace.pair_rows(moves, rows_at(7.0), 0.15, None)
    check(n == 1 and not tie and moves[0].horn_row == 0,
          f"{n} paired, tie {tie}")
    # No row, and no command.
    check(sense_trace.pair_rows([At(0.0)], [], 0.15, None) == (0, False),
          "no row")
    check(sense_trace.pair_rows([], rows_at(0.0), 0.15, None) == (0, False),
          "no command")
    # An offset given by hand is the answer.
    moves = [At(0.0), At(0.05)]
    n, tie = sense_trace.pair_rows(moves, rows_at(0.0, 0.05, 0.10), 0.15,
                                   -0.05)
    check(n == 2 and not tie, f"{n} paired, tie {tie}")
    check([mv.horn_row for mv in moves] == [1, 2], "rows 2 and 3")


def pairing_arguments_are_checked() -> None:
    """Pairing arguments are checked."""
    log = str(ARGS.fixtures / "sense-trace-sim.log")
    csv = str(ARGS.fixtures / "sense-trace-sim.csv")
    for bad in ("0", "-1", "nan", "inf", "-inf", "60000.001", "1e308"):
        r = tool(log, "--servo-csv", csv, "--no-csv", f"--pair-ms={bad}")
        check(r.returncode == 2 and "--pair-ms is a time above 0 ms"
              in r.stderr, f"--pair-ms {bad}: exit {r.returncode}")
    for bad in ("nan", "inf", "-inf", "1e300", "-1.1e9"):
        r = tool(log, "--servo-csv", csv, "--no-csv", f"--csv-offset={bad}")
        check(r.returncode == 2 and "--csv-offset is a number of seconds"
              in r.stderr, f"--csv-offset {bad}: exit {r.returncode}")
    # An offset with nothing to pair.
    r = tool(log, "--no-csv", "--csv-offset", "12.345")
    check(r.returncode == 2 and "--csv-offset needs --servo-csv"
          in r.stderr, f"exit {r.returncode}")
    # A negative offset and a small tolerance are values.
    r = tool(log, "--servo-csv", csv, "--no-csv", "--csv-offset", "-3",
             "--pair-ms", "0.5")
    check(r.returncode == 0 and "0 paired with a move" in r.stdout,
          f"exit {r.returncode}")
    # Cells that are no travel time: not a number, not finite, below 0.
    rows = pathlib.Path(csv).read_text().splitlines()

    def with_travel(row: str, travel: str) -> str:
        cells = row.split(";")
        cells[14] = travel
        return ";".join(cells)
    odd = work("odd.csv", "\n".join(
        [rows[0], with_travel(rows[1], "nan"), with_travel(rows[2], "inf"),
         with_travel(rows[3], "-5"), rows[4]]) + "\n")
    r = tool(log, "--servo-csv", str(odd), "--no-csv", "--csv-offset",
             "12.345")
    check(r.returncode == 0, f"exit {r.returncode}: {r.stderr}")
    check("1 travel time(s), 1 paired with a move" in r.stdout,
          r.stdout.splitlines()[1])


def a_capital_end_reason_is_a_problem() -> None:
    """A capital end reason is a problem."""
    text = synthetic(1000, [(0, 1900), (1000, 1100)])
    for letter, words in (("T", "its time"), ("K", "the console"),
                          ("S", "a changed set-up")):
        late = text.replace(" e=t\n", f" e={letter}\n")
        check(late != text, "the end line is there")
        r = tool(str(work(f"late{letter}.log", late)), "--no-csv")
        check(r.returncode == 1, f"e={letter}: exit {r.returncode}")
        check(f"ended by {words}" in r.stdout, f"e={letter}: the reason")
        check("PROBLEM: the sampling core was not seen past a trigger line "
              "or the end in time" in r.stdout, f"e={letter}: said")
        check("no move of this trace is replayed" in r.stdout,
              f"e={letter}: not replayed")
    # A letter that is no reason is no end line.
    r = tool(str(work("lateX.log", text.replace(" e=t\n", " e=X\n"))),
             "--no-csv")
    check(r.returncode == 1 and "no end line" in r.stdout, "e=X")


def a_restart_of_the_coprocessor_is_a_clock_of_its_own() -> None:
    """A restart of the coprocessor is a clock of its own."""
    # Two boots in one log: the second numbers its traces from 1 again
    # and its clock starts low.
    a = synthetic(900000, [(0, 1900), (1000, 1100), (2500, 1900)])
    b = synthetic(3000, [(0, 1900), (700, 1100), (1900, 1900)])
    traces, _, _ = sense_trace.parse_log(a + b)
    check([tr.boot for tr in traces] == [0, 1], "two boots")
    check(traces[1].t0_abs == 3000, "the second boot's own clock")
    # Trace numbers that run on are one boot.
    traces, _, _ = sense_trace.parse_log(a + b.replace("n=1 ", "n=2 "))
    check([tr.boot for tr in traces] == [0, 0], "one boot")

    def numbered(text: str, n: int, ms: int) -> str:
        return (text.replace("n=1 ", f"n={n} ")
                .replace(" ms=0 ", f" ms={ms} "))

    def boots_of(*parts: tuple[int, int]) -> list[int]:
        traces, _, _ = sense_trace.parse_log("".join(
            numbered(b, n, ms) for n, ms in parts))
        return [tr.boot for tr in traces]
    # Numbers missing between two traces are traces no console took: one
    # boot, by 1, by many and across the number's wrap from 65535 to 0.
    check(boots_of((1, 5000), (2, 9000), (7, 20000), (300, 90000))
          == [0, 0, 0, 0], "gaps")
    check(boots_of((65534, 5000), (65535, 9000), (0, 20000), (1, 30000))
          == [0, 0, 0, 0], "65535 to 0")
    check(boots_of((65530, 5000), (4, 9000)) == [0, 0], "a gap at the wrap")
    check(boots_of((1, 5000), (32768, 9000)) == [0, 0], "32767 on")
    # A number that is not past the last one's is a restart: the same,
    # one less, and 32768 on, which is 32768 back.
    check(boots_of((3, 5000), (3, 9000)) == [0, 1], "the same number")
    check(boots_of((3, 5000), (2, 9000)) == [0, 1], "a number back")
    check(boots_of((1, 5000), (32769, 9000)) == [0, 1], "32768 on")
    # A millisecond tick that lies before the last one's by more than
    # INVERSION_MS is a restart, whatever the number: by 101ms, and by
    # 2^31ms, which is as far on.  Up to INVERSION_MS back with the
    # number on is the same boot: a command trigger's time is computed,
    # a frame ahead of the next trace's mark.
    check(boots_of((1, 5000), (2, 4899)) == [0, 1], "101 ms back")
    check(boots_of((1, 5000), (2, 4900)) == [0, 0], "100 ms back")
    check(boots_of((1, 5000), (2, 4990)) == [0, 0], "10 ms back")
    check(boots_of((1, 5000), (1, 4990)) == [0, 1], "10 ms back, same number")
    check(boots_of((1, 5000), (2, 4990), (3, 4985)) == [0, 0, 0],
          "two inversions")
    check(boots_of((1, 5000), (2, 5000)) == [0, 0], "the same tick")
    check(boots_of((1, 5000), (2, 4999 + (1 << 31))) == [0, 0],
          "2^31 ms less 1 on")
    check(boots_of((1, 5000), (2, 5000 + (1 << 31))) == [0, 1],
          "2^31 ms back")
    # The second trace starts 10ms before the first and is one boot, on
    # the first's clock.
    early = synthetic(899900, [(0, 1900), (1000, 1100), (2500, 1900)])
    traces, _, _ = sense_trace.parse_log(numbered(a, 1, 20120)
                                         + numbered(early, 2, 20110))
    check([tr.boot for tr in traces] == [0, 0], "an inversion is no boot")
    check(traces[1].t0_abs - traces[0].t0_abs == -100,
          f"{traces[1].t0_abs - traces[0].t0_abs} apart")
    # The tick across its wrap is one boot.
    check(boots_of((1, (1 << 32) - 3000), (2, 2000)) == [0, 0],
          "the tick's wrap")
    check(boots_of((1, 5000), (2, 9000), (1, 3000), (3, 8000), (2, 9000))
          == [0, 0, 1, 1, 2], "two restarts")
    # Two traces of one boot 6 days apart: the 0.1ms count wrapped once
    # between them, and the millisecond tick says so.
    day = 86400000
    first = numbered(a, 1, 5000)
    later_t = (900000 + 6 * day * 10) & 0xFFFFFFFF
    later = numbered(a.replace("t=900000 ", f"t={later_t} "), 2,
                     5000 + 6 * day)
    traces, _, _ = sense_trace.parse_log(first + later)
    check([tr.boot for tr in traces] == [0, 0], "one boot")
    check(traces[1].t0_abs - traces[0].t0_abs == 6 * day * 10,
          f"{traces[1].t0_abs - traces[0].t0_abs} apart")
    # 2 days apart: no wrap, with the tick and without it.
    later_t = 900000 + 2 * day * 10
    for ms in (5000 + 2 * day, 5000):
        later = numbered(a.replace("t=900000 ", f"t={later_t} "), 2, ms)
        traces, _, _ = sense_trace.parse_log(first + later)
        check(traces[1].t0_abs - traces[0].t0_abs == 2 * day * 10,
              f"ms={ms}: {traces[1].t0_abs - traces[0].t0_abs} apart")
    head = ("time (s);test;step;phase;command (us);position (us);set (V);"
            "voltage (V);limit (A);current (A);power (W);mode;travel (ms);"
            "angle (deg);travel angle (ms)")
    rows = [head]
    # The CSV's clock: 50s at the first boot's first command, 80s at
    # the second's.
    for base, at in ((50.0, (0.0, 1.0, 2.5)), (80.0, (0.0, 0.7, 1.9))):
        for cmd in at:
            rows.append(f"{base + cmd + 0.090 + 0.1:.3f}" + ";" * 14 + "90")
    r = tool(str(work("boots.log", a + b)), "--no-csv", "--servo-csv",
             str(work("boots.csv", "\n".join(rows) + "\n")))
    check(r.returncode == 0, f"exit {r.returncode}: {r.stdout[:400]}")
    check("6 travel time(s), 6 paired with a move" in r.stdout,
          r.stdout.splitlines()[1])
    check("the IOmcu restarted 1 time(s) in the log" in r.stdout,
          "said")
    total = setting_rows(r.stdout, "all traces, 6 move(s):")
    check(total[(1, "0.05")][:3] == ["6/6", "6/6", "+23.0"],
          f"{total[(1, '0.05')]}")

    def csv_of(*blocks: tuple[float, tuple[float, ...]]) -> str:
        out = [head]
        for base, at in blocks:
            for cmd in at:
                out.append(f"{base + cmd + 0.090 + 0.1:.3f}" + ";" * 14
                           + "90")
        return "\n".join(out) + "\n"

    def no_row_paired(r: subprocess.CompletedProcess, what: str) -> None:
        check(r.returncode == 1, f"{what}: exit {r.returncode}")
        check("more than one way" in r.stderr, f"{what}: {r.stderr}")
        check("arrival less the horn" not in r.stdout, f"{what}: compared")
    # The first boot's rows are not in the file, and its two moves lie
    # as two of the second boot's: each boot pairs with the same rows.
    # No row is paired.
    short = synthetic(900000, [(0, 1900), (700, 1100)])
    r = tool(str(work("boots2.log", short + b)), "--no-csv", "--servo-csv",
             str(work("boots2.csv", csv_of((80.0, (0.0, 0.7, 1.9))))))
    no_row_paired(r, "the same rows")
    check("3 travel time(s), 0 paired with a move" in r.stdout
          and "PROBLEM: the rows that pair with one boot's moves do not "
          "lie after those of the boot before it" in r.stdout,
          r.stdout[:500])
    # The rows of the second boot before those of the first.
    r = tool(str(work("boots.log", a + b)), "--no-csv", "--servo-csv",
             str(work("boots3.csv", csv_of((50.0, (0.0, 0.7, 1.9)),
                                           (80.0, (0.0, 1.0, 2.5))))))
    no_row_paired(r, "the other order")
    check("6 travel time(s), 0 paired with a move" in r.stdout,
          r.stdout[:500])
    # Two boots with the same moves: either block of rows fits each.
    r = tool(str(work("boots4.log", a + a.replace("t=900000", "t=3000"))),
             "--no-csv", "--servo-csv",
             str(work("boots4.csv", csv_of((50.0, (0.0, 1.0, 2.5)),
                                           (80.0, (0.0, 1.0, 2.5))))))
    no_row_paired(r, "alike")
    check("6 travel time(s), 0 paired with a move" in r.stdout,
          r.stdout[:500])
    # An offset by hand is the first boot's: the second is found.
    r = tool(str(work("boots.log", a + b)), "--no-csv", "--servo-csv",
             str(work("boots.csv", "\n".join(rows) + "\n")),
             "--csv-offset", "40")
    check(r.returncode == 0 and "6 paired with a move" in r.stdout,
          f"by hand: exit {r.returncode}")


def a_floor_is_a_current_above_zero() -> None:
    """A floor is a current above zero."""
    log = str(ARGS.fixtures / "sense-trace-sim.log")
    # The replay takes the threshold as whole uA: below 1uA it is 0,
    # and past 1000A it is no current of a servo.
    for bad in ("0", "-0.01", "nan", "inf", "-inf", "1e30", "1000.1",
                "0.0000009"):
        r = tool(log, f"--floor={bad}", "--no-csv")
        check(r.returncode == 2 and "--floor is a current from 0.000001 A "
              "to 1000 A" in r.stderr,
              f"--floor {bad}: exit {r.returncode}: {r.stderr}")
    for good in ("0.000001", "1000"):
        r = tool(log, "--floor", good, "--no-csv")
        check(r.returncode == 0, f"--floor {good}: exit {r.returncode}")
    # A floor above the travel current: no move is seen.
    r = tool(log, "--floor", "1.5", "--no-csv")
    check(r.returncode == 0, f"exit {r.returncode}")
    arrival = setting_rows(r.stdout, "  arrival, ms from the command:")
    check(arrival[(4, "0.05")][:2] == ["0/4", "0/4"],
          f"{arrival[(4, '0.05')]}")
    check("threshold 1.500 A" in r.stdout, "the threshold is the floor")


def a_replay_that_cannot_run_is_exit_2() -> None:
    """A replay that cannot run is exit 2."""
    r = subprocess.run(
        [sys.executable, str(TOOL), "--replay",
         str(ARGS.work / "no-such-program"), "--no-csv",
         str(ARGS.fixtures / "sense-trace-sim.log")],
        capture_output=True, text=True)
    check(r.returncode == 2 and "the replay failed" in r.stderr,
          f"exit {r.returncode}: {r.stderr}")
    # The replay itself refuses what it cannot read.
    r = subprocess.run([str(ARGS.replay)], input="s 1 2 0\n",
                       capture_output=True, text=True)
    check(r.returncode == 2 and "not understood" in r.stderr, "a sample "
          "before a move")
    r = subprocess.run([str(ARGS.replay)],
                       input="m 100 30050 0 0 20000 50000 10 4\ns 90 0 0\n",
                       capture_output=True, text=True)
    check(r.returncode == 2 and "no end" in r.stderr, "a move left open")
    r = subprocess.run([str(ARGS.replay)],
                       input="m 100 30050 0 0 20000 50000 10 1\n"
                             "s 90 0 0\ns 110 500000 0\ns 120 500000 0\n"
                             "s 130 10000 0\ne\n",
                       capture_output=True, text=True)
    check(r.returncode == 0
          and r.stdout == "arrived 10 30 500000 500000 2 0\n", r.stdout)


# --- the format's grammar ----------------------------------------------------

# The longest line of each type, and each number at an end of its range.
WHOLE = {
    "$T v=2 n=65535 trig=edge t=4294967295 ms=4294967295 len=99999": "T",
    "$T v=0 n=0 trig=key t=0 ms=0 len=0": "T",
    "$H dt_us=9999 shunt_uohm=4294967295 cfg=0xFFFF on=1 rst=255": "H",
    "$H dt_us=0 shunt_uohm=0 cfg=0x0000 on=0 rst=0": "H",
    "$C t=0 ch=65535 us=65535": "C",
    "$C t=4294967295 ch=65535 us=65535": "C",
    "$D t=4294967295 ch=65535 us=65535 cmd=4294967295": "D",
    "$D t=0 ch=0 us=0 cmd=0": "D",
    "$D t=4294967295 ch=0 us=0": "D2",
    "$D t=4294967295 ch=65535 us=65535": "D2",
    "$E t=0": "E",
    "$K t=4294967295": "E",
    "$S on=0 rst=255": "S",
    "$S on=1 rst=0": "S",
    "$L n=1": "L",
    "$L n=16777215": "L",
    "$Z n=65535 s=99999999 v=9999999 l=99999999 m=9999 ml=9999 e=K": "Z",
    "$Z n=0 s=0 v=0 l=0 m=0 ml=0 e=t": "Z",
    "-2147483648,-4096": "s",
    "2147483647,4095": "s",
    "0,0": "s",
    "v-2147483648": "v",
    "v2147483647": "v",
    "v0": "v",
}

# No line of a trace: a field missing, one too many, fields in another
# order, a number out of its range or written another way, a character
# before, between or after the fields.
NOT_WHOLE = [
    # $T
    "$T v=2 n=1 trig=cmd t=1 ms=1",
    "$T v=2 n=1 trig=cmd t=1 ms=1 len=",
    "$T v=2 n=1 trig=cmd t=1 len=4000",
    "$T v=2 n=1 trig=cmd t=1 ms=1 len=4000 x=1",
    "$T v=2 n=1 trig=cmd t=1 ms=1 len=4000 ",
    " $T v=2 n=1 trig=cmd t=1 ms=1 len=4000",
    "$T  v=2 n=1 trig=cmd t=1 ms=1 len=4000",
    "$T n=1 v=2 trig=cmd t=1 ms=1 len=4000",
    "$T v=10 n=1 trig=cmd t=1 ms=1 len=4000",
    "$T v=2 n=65536 trig=cmd t=1 ms=1 len=4000",
    "$T v=2 n=01 trig=cmd t=1 ms=1 len=4000",
    "$T v=2 n=1 trig=tap t=1 ms=1 len=4000",
    "$T v=2 n=1 trig=CMD t=1 ms=1 len=4000",
    "$T v=2 n=1 trig=cmd t=4294967296 ms=1 len=4000",
    "$T v=2 n=1 trig=cmd t=1 ms=4294967296 len=4000",
    "$T v=2 n=1 trig=cmd t=1 ms=-1 len=4000",
    "$T v=2 n=1 trig=cmd t=1 ms=1 len=100000",
    # $H
    "$H dt_us=1000 shunt_uohm=100000 cfg=0x4007 on=1",
    "$H dt_us=1000 shunt_uohm=100000 cfg=0x4007 on=1 rst=",
    "$H dt_us=1000 shunt_uohm=100000 cfg=0x4007 rst=0",
    "$H dt_us=1000 shunt_uohm=100000 cfg=0x4007 on=1 rst=0 rst=0",
    "$H dt_us=10000 shunt_uohm=100000 cfg=0x4007 on=1 rst=0",
    "$H dt_us=1000 shunt_uohm=4294967296 cfg=0x4007 on=1 rst=0",
    "$H dt_us=1000 shunt_uohm=100000 cfg=0x4a07 on=1 rst=0",
    "$H dt_us=1000 shunt_uohm=100000 cfg=0x407 on=1 rst=0",
    "$H dt_us=1000 shunt_uohm=100000 cfg=0x04007 on=1 rst=0",
    "$H dt_us=1000 shunt_uohm=100000 cfg=4007 on=1 rst=0",
    "$H dt_us=1000 shunt_uohm=100000 cfg=0x4007 on=2 rst=0",
    "$H dt_us=1000 shunt_uohm=100000 cfg=0x4007 on=1 rst=256",
    "$H dt_us=1000 shunt_uohm=100000 cfg=0x4007 on=1 rst=00",
    # $C and $D carry a channel and a pulse width
    "$C t=1",
    "$C t=1 ch=2",
    "$C t=1 ch=2 us=",
    "$C t=1 us=1500",
    "$C t=1 us=1500 ch=2",
    "$C t=1 ch=2 us=1500 us=1500",
    "$C t=1 ch=65536 us=1500",
    "$C t=1 ch=2 us=65536",
    "$C t=4294967296 ch=2 us=1500",
    "$C t=1 ch=2 us=01500",
    "$C t=1 ch=2 us=-1500",
    "$C t=1 ch=2 us=1500 ",
    "$C t=1  ch=2 us=1500",
    "$D t=1",
    "$D t=1 ch=2",
    "$D t=1 ch=2 us=",
    "$D t=1 ch=2 us=65536",
    # A $D line's cmd= is its command's time
    "$D t=1 ch=2 us=1500 cmd=",
    "$D t=1 ch=2 us=1500 cmd=4294967296",
    "$D t=1 ch=2 us=1500 cmd=01",
    "$D t=1 ch=2 us=1500 cmd=-1",
    "$D t=1 ch=2 cmd=1 us=1500",
    "$D t=1 ch=2 us=1500 cmd=1 ",
    "$C t=1 ch=2 us=1500 cmd=1",
    # $E and $K carry a time and nothing else
    "$E",
    "$E t=",
    "$E t=-1",
    "$E t=01",
    "$E t=4294967296",
    "$E t=1 ch=2",
    "$E t=1 ch=2 us=1500",
    "$K",
    "$K t=",
    "$K t=1 ch=2 us=1500",
    "$K t=1 ",
    # $S
    "$S",
    "$S on=1",
    "$S on=1 rst=",
    "$S rst=0 on=1",
    "$S on=2 rst=0",
    "$S on=1 rst=256",
    "$S on=1 rst=0 x",
    # $L
    "$L",
    "$L n=",
    "$L n=0",
    "$L n=16777216",
    "$L n=03",
    "$L n=3 n=3",
    # $Z
    "$Z n=1 s=1 v=0 l=0 m=0 ml=0",
    "$Z n=1 s=1 v=0 l=0 m=0 ml=0 e=",
    "$Z n=1 s=1 v=0 l=0 m=0 e=t",
    "$Z n=1 s=1 v=0 l=0 m=0 ml=0 e=t e=t",
    "$Z n=1 s=1 v=0 l=0 m=0 ml=0 e=?",
    "$Z n=1 s=1 v=0 l=0 m=0 ml=0 e=X",
    "$Z n=1 s=1 v=0 l=0 m=0 ml=0 e=tt",
    "$Z n=65536 s=1 v=0 l=0 m=0 ml=0 e=t",
    "$Z n=1 s=100000000 v=0 l=0 m=0 ml=0 e=t",
    "$Z n=1 s=1 v=10000000 l=0 m=0 ml=0 e=t",
    "$Z n=1 s=1 v=0 l=100000000 m=0 ml=0 e=t",
    "$Z n=1 s=1 v=0 l=0 m=10000 ml=0 e=t",
    "$Z n=1 s=1 v=0 l=0 m=0 ml=10000 e=t",
    "$Z n=1 s=01 v=0 l=0 m=0 ml=0 e=t",
    # sample lines
    "10",
    "10,",
    ",300",
    "10,-",
    "-,300",
    "10,300,1",
    "10, 300",
    "10,300 ",
    " 10,300",
    "010,300",
    "10,0300",
    "-0,300",
    "10,-0",
    "+10,300",
    "10.0,300",
    "1e1,300",
    "10,4096",
    "10,-4097",
    "2147483648,0",
    "-2147483649,0",
    # voltage lines
    "v",
    "v-",
    "v06000",
    "v-0",
    "v+6000",
    "v2147483648",
    "v-2147483649",
    "V6000",
    "v6000 ",
    "v 6000",
    "v6000,1",
    # no type of line
    "",
    " ",
    "$",
    "$X t=1",
    "$t v=2 n=1 trig=cmd t=1 ms=1 len=4000",
    "hello",
    "10;300",
]


def judged(text: str) -> tuple[bool, list]:
    """What the tool makes of a log, short of the replay.

    Whether it reports damage, and every value a report is made from.  The
    replay's answer follows from the moves' levels and samples.
    """
    traces, other, stray = sense_trace.parse_log(text)
    damaged = bool(stray) or not traces
    result: list = [other]
    for tr in traces:
        sense_trace.check(tr)
        damaged = damaged or bool(tr.problems)
        moves = sense_trace.find_moves(tr, 0.020)
        result.append((
            tr.number, tr.trig, tr.t0_abs, tr.boot, tr.ms, tr.length,
            tr.version, tr.period_us, tr.shunt_uohm, tr.cfg, tr.online,
            tr.resets, tuple(tr.t), tuple(tr.code),
            tuple(sorted(tr.mv.items())), tr.n_volts, tuple(tr.marks),
            tr.lost, tuple(tr.gaps), tuple(tr.states),
            tuple(sorted(tr.end.items())) if tr.end else None,
            tuple((mv.t, mv.ch, mv.us, mv.why_not, mv.rise_a, mv.ref_a,
                   mv.ref_from, mv.move_a, mv.first, mv.last, mv.clipped)
                  for mv in moves)))
    return damaged, result


def with_line(text: str, at: int, *lines: str) -> str:
    """@p text with @p lines put in before its line @p at, from 0."""
    body = text.splitlines()
    return "\n".join(body[:at] + list(lines) + body[at:]) + "\n"


def counted(lines: list[str], lost: int = 0) -> list[str]:
    """@p lines with the end line counting what stands before it."""
    kinds = [sense_trace.read_line(line) for line in lines[:-1]]
    n = {k: sum(1 for got in kinds if got is not None and got[0] in k)
         for k in ("s", "v", "CE")}
    return lines[:-1] + [f"$Z n=1 s={n['s']} v={n['v']} l={lost} "
                         f"m={n['CE']} ml=0 e=t"]


def every_line_type_has_one_grammar() -> None:
    """Every line type has one grammar."""
    for line, kind in WHOLE.items():
        got = sense_trace.read_line(line)
        check(got is not None and got[0] == kind, f"{line!r}: {got}")
    base = synthetic(1000, [(0, 1900), (1000, 1100)])
    check(not judged(base)[0], "the trace itself is whole")
    for line in NOT_WHOLE:
        check(sense_trace.read_line(line) is None, f"{line!r} is read")
        # Inside a trace it is damage, whatever the counts say.
        traces, _, _ = sense_trace.parse_log(with_line(base, 3, line))
        sense_trace.check(traces[0])
        check(any("1 line(s) that are no whole line of a trace, the first "
                  f"is line 4: {sense_trace.shown(line)}" in p
                  for p in traces[0].problems),
              f"{line!r} inside a trace: {traces[0].problems}")
        check(sense_trace.find_moves(traces[0], 0.020) == [],
              f"{line!r}: replayed")


def the_longest_line_of_each_type_is_62_characters() -> None:
    """The longest line of each type is 62 characters."""
    # The console's line is 64 bytes with CR LF.  The ranges of the
    # numbers keep each type within it: no line the grammar reads is
    # longer.
    longest = {}
    for line, kind in WHOLE.items():
        longest[kind] = max(longest.get(kind, 0), len(line))
    check(longest == {"T": 61, "H": 59, "C": 33, "D": 48, "D2": 33, "E": 15,
                      "S": 15, "L": 13, "Z": 61, "s": 17, "v": 12},
          f"{longest}")
    # One more digit anywhere is out of a range.
    for line in WHOLE:
        for k, c in enumerate(line):
            if c.isdigit() and line[k - 1] in "=,v-" and c != "0":
                more = line[:k] + c + line[k:]
                check(sense_trace.read_line(more) is None
                      or len(more) <= 62, f"{more!r} is read")


def a_line_that_is_no_line_of_a_trace_is_damage() -> None:
    """A line that is no line of a trace is damage."""
    lines = fixture_log().splitlines()
    move = next(k for k, line in enumerate(lines) if line.startswith("$C"))
    text = "\n".join(lines[:move] + ["hello", ""] + lines[move:]) + "\n"
    r = tool(str(work("foreign.log", text)), "--no-csv")
    check(r.returncode == 1, f"exit {r.returncode}")
    check("PROBLEM: 2 line(s) that are no whole line of a trace, the first "
          f"is line {move + 1}: 'hello'" in r.stdout, r.stdout[-900:])
    check("no move of this trace is replayed" in r.stdout
          and "arrival, ms from the command" not in r.stdout, "not replayed")
    check("1 trace(s) with a problem" in r.stderr, r.stderr)
    # A long one is shown by its first 40 characters.
    r = tool(str(work("long.log", with_line(fixture_log(), move, "x" * 90))),
             "--no-csv")
    check(f"line {move + 1}: '{'x' * 40}...'" in r.stdout, r.stdout[-900:])
    # The IOmcu's own console line inside a trace is none of the
    # trace's and no damage.
    r = tool(str(work("console.log", with_line(
        synthetic(1000, [(0, 1900)]), 30, "rcbench-iomcu: CAN up"))),
        "--no-csv")
    check(r.returncode == 0 and "1 trace(s), 1 other line(s)" in r.stdout,
          f"exit {r.returncode}: {r.stdout[:200]}")


def a_command_line_without_its_channel_and_pulse_is_damage() -> None:
    """A command line without its channel and pulse is damage."""
    text = synthetic(1000, [(0, 1900), (1000, 1100)], edges=True)
    whole = "$C t=1000 ch=2 us=1900"
    check(whole in text, "the command line is there")
    edge = "$E t=1120"
    check(edge in text, "the edge line is there")
    for was, cut in ((whole, "$C t=1000"), (whole, "$C t=1000 ch=2"),
                     (whole, "$C t=1000 ch=2 us="),
                     (whole, "$D t=1000"), (whole, "$D t=1000 ch=2"),
                     (edge, "$E t=1120 ch=2 us=1900"),
                     (edge, "$K t=1120 ch=2 us=1900"),
                     (edge, "$E t=1120 ch=2")):
        at = text.splitlines().index(was) + 1
        r = tool(str(work("mark.log", text.replace(was, cut))), "--no-csv")
        check(r.returncode == 1, f"{cut!r}: exit {r.returncode}")
        check("PROBLEM: 1 line(s) that are no whole line of a trace, the "
              f"first is line {at}: {cut!r}" in r.stdout,
              f"{cut!r}: {r.stdout[:700]}")
        # The line is no trigger line: the end line counts one more.
        check("PROBLEM: 3 trigger line(s) read, the end line counts 4"
              in r.stdout, f"{cut!r}: counted")
        check("no move of this trace is replayed" in r.stdout
              and "arrival, ms from the command" not in r.stdout,
              f"{cut!r}: replayed")


def a_line_end_is_lf_or_cr_lf_and_nothing_is_taken_off_a_line() -> None:
    """A line end is LF or CR LF and nothing is taken off a line."""
    text = synthetic(1000, [(0, 1900)])

    def run(name: str, raw: str) -> subprocess.CompletedProcess:
        return tool(str(work(name, raw)), "--no-csv")
    whole = run("eol-lf.log", text)
    check(whole.returncode == 0, f"exit {whole.returncode}")
    # The last line without its end is the same line.
    r = run("eol-open.log", text[:-1])
    check(r.returncode == 0
          and r.stdout.splitlines()[1:] == whole.stdout.splitlines()[1:],
          f"no last line end: exit {r.returncode}")
    # CR CR LF, as a terminal that translates twice writes it.
    r = run("eol-crcrlf.log", text.replace("\n", "\r\r\n"))
    check(r.returncode == 1 and "outside a trace" in r.stdout,
          f"CR CR LF: exit {r.returncode}")
    # CR alone ends no line.
    r = run("eol-cr.log", text.replace("\n", "\r"))
    check(r.returncode == 1 and "no trace in the log" in r.stderr,
          f"CR: exit {r.returncode}")
    one = text.replace("10,300\n", "10,300\r\r\n", 1)
    r = run("eol-one.log", one)
    check(r.returncode == 1 and "1 line(s) that are no whole line of a "
          "trace, the first is line 4: '10,300\\r'" in r.stdout,
          f"one CR CR LF: {r.stdout[:500]}")
    for name, was, bad in (("lead", "10,300\n", " 10,300\n"),
                           ("trail", "10,300\n", "10,300 \n"),
                           ("tab", "10,300\n", "10,300\t\n"),
                           ("end", " e=t\n", " e=t \n"),
                           ("head", "$H dt_us", " $H dt_us")):
        check(was in text, f"{name}: the line is there")
        r = run(f"eol-{name}.log", text.replace(was, bad, 1))
        check(r.returncode == 1 and "no whole line of a trace" in r.stdout,
              f"{name}: exit {r.returncode}")


def a_trace_has_one_set_up_line_before_its_records() -> None:
    """A trace has one set up line before its records."""
    text = synthetic(1000, [(0, 1900)])
    lines = text.splitlines()
    r = tool(str(work("h2.log", with_line(text, 40, lines[1]))), "--no-csv")
    check(r.returncode == 1 and "PROBLEM: 2 $H lines" in r.stdout,
          f"two: exit {r.returncode}")
    # The set-up line after the first sample.
    late = "\n".join([lines[0], lines[2], lines[1]] + lines[3:]) + "\n"
    r = tool(str(work("hlate.log", late)), "--no-csv")
    check(r.returncode == 1
          and "PROBLEM: 1 line(s) other than $L before the $H line"
          in r.stdout,
          f"late: exit {r.returncode}")
    check("no move of this trace is replayed" in r.stdout, "not replayed")
    # Records missing before a set-up record at the trace's start: the
    # IOmcu writes their $L line before the $H line.  The trace is
    # whole, and the records are missing at the start of its samples.
    for n_lost in (1, 2):
        ahead = counted([lines[0]] + ["$L n=3"] * n_lost + lines[1:],
                        lost=3 * n_lost)
        traces, _, _ = sense_trace.parse_log("\n".join(ahead) + "\n")
        sense_trace.check(traces[0])
        check(traces[0].problems == [], f"{n_lost}: {traces[0].problems}")
        check(traces[0].lost == 3 * n_lost and traces[0].gaps == [0] * n_lost,
              f"{n_lost}: {traces[0].lost} at {traces[0].gaps}")
        r = tool(str(work("lahead.log", "\n".join(ahead) + "\n")),
                 "--no-csv")
        check(r.returncode == 0 and "PROBLEM" not in r.stdout,
              f"{n_lost}: exit {r.returncode}: {r.stdout[:400]}")
        check("records are missing before the first command, not replayed"
              in r.stdout,
              f"{n_lost}: {r.stdout[-1500:-800]}")
    # Every other line type before the $H line is damage.
    for line in ("10,300", "v6000", "$C t=1000 ch=2 us=1900", "$E t=1000",
                 "$S on=0 rst=0"):
        traces, _, _ = sense_trace.parse_log(
            "\n".join([lines[0], line] + lines[1:]) + "\n")
        sense_trace.check(traces[0])
        check("1 line(s) other than $L before the $H line"
              in traces[0].problems,
              f"{line!r}: {traces[0].problems}")


def a_trace_length_and_a_sample_period_are_version_2s() -> None:
    """A trace length and a sample period are version 2's."""
    text = synthetic(1000, [(0, 1900)])
    for was, bad, said in (
            (" len=4000\n", " len=400\n",
             "PROBLEM: a cmd trace of 400 ms; version 2 writes 4000 ms"),
            (" len=4000\n", " len=10000\n",
             "PROBLEM: a cmd trace of 10000 ms; version 2 writes 4000 ms"),
            (" trig=cmd ", " trig=key ",
             "PROBLEM: a key trace of 4000 ms; version 2 writes 10000 ms"),
            (" trig=cmd ", " trig=edge ", None),
            ("dt_us=1000 ", "dt_us=100 ",
             "PROBLEM: a sample period of 100 us; version 2 writes 1000 us"),
            ("dt_us=1000 ", "dt_us=2000 ",
             "PROBLEM: a sample period of 2000 us; version 2 writes 1000 "
             "us")):
        check(was in text, f"{was!r} is there")
        r = tool(str(work("len.log", text.replace(was, bad))), "--no-csv")
        if said is None:
            check(r.returncode == 0, f"{bad!r}: exit {r.returncode}")
            continue
        check(r.returncode == 1 and said in r.stdout,
              f"{bad!r}: exit {r.returncode}: {r.stdout[:400]}")
        check("no move of this trace is replayed" in r.stdout,
              f"{bad!r}: replayed")


def samples_lie_in_the_order_of_time_with_one_voltage_each() -> None:
    """Samples lie in the order of time with one voltage each."""
    lines = synthetic(1000, [(0, 1900)]).splitlines()
    # The first sample's time is from the trigger and lies before it.
    check(lines[2] == "-600,300", lines[2])
    back = lines[:30] + ["-10,300"] + lines[31:]
    r = tool(str(work("back.log", "\n".join(back) + "\n")), "--no-csv")
    check(r.returncode == 1 and "PROBLEM: 1 sample line(s) timed before the "
          "sample before them" in r.stdout, f"exit {r.returncode}")
    same = lines[:30] + ["0,300"] + lines[31:]
    r = tool(str(work("same.log", "\n".join(same) + "\n")), "--no-csv")
    check(r.returncode == 0, f"the same time: exit {r.returncode}")
    two = counted(lines[:30] + ["v6000", "v6001"] + lines[30:])
    r = tool(str(work("v2.log", "\n".join(two) + "\n")), "--no-csv")
    check(r.returncode == 1 and "PROBLEM: 1 voltage line(s) behind a sample "
          "that has one" in r.stdout, f"exit {r.returncode}")
    # A voltage before the first sample line is its sample's, which the
    # trace starts after.
    first = counted(lines[:2] + ["v6000"] + lines[2:30] + ["v6001"]
                    + lines[30:])
    r = tool(str(work("v0.log", "\n".join(first) + "\n")), "--no-csv")
    check(r.returncode == 0 and "2 voltages" in r.stdout,
          f"exit {r.returncode}: {r.stdout[:300]}")


def a_state_line_that_changes_nothing_is_damage() -> None:
    """A state line that changes nothing is damage."""
    text = synthetic(1000, [(0, 1900)])
    # The set-up line says online, reset count 0.
    r = tool(str(work("s-same.log", with_line(text, 400, "$S on=1 rst=0"))),
             "--no-csv")
    check(r.returncode == 1 and "PROBLEM: 1 $S line(s) that change nothing: "
          "a line before them is missing" in r.stdout,
          f"exit {r.returncode}")
    # Off and on again, with the $S line between the two lost.
    r = tool(str(work("s-lost.log", with_line(
        text, 400, "$S on=0 rst=0", "$S on=0 rst=0"))), "--no-csv")
    check(r.returncode == 1 and "$S line(s) that change nothing" in r.stdout,
          f"exit {r.returncode}")
    # Records missing between the two: the IOmcu compares a state
    # record with the last one it read, so the second line is none of its.
    lines = text.splitlines()
    gap = counted(lines[:400] + ["$S on=0 rst=0", "$L n=2", "$S on=0 rst=0"]
                  + lines[400:], lost=2)
    r = tool(str(work("s-gap.log", "\n".join(gap) + "\n")), "--no-csv")
    check(r.returncode == 1 and "PROBLEM: 1 $S line(s) that change nothing"
          in r.stdout, f"behind $L: exit {r.returncode}")
    r = tool(str(work("s-two.log", with_line(
        text, 400, "$S on=0 rst=0", "$S on=1 rst=1"))), "--no-csv")
    check(r.returncode == 0, f"two changes: exit {r.returncode}")


def lines_of_a_trace_outside_a_trace_are_damage() -> None:
    """Lines of a trace outside a trace are damage."""
    lines = fixture_log().splitlines()
    start = next(k for k, line in enumerate(lines) if line.startswith("$T"))
    end = next(k for k, line in enumerate(lines) if line.startswith("$Z"))
    # The first trace's start line cut short: its lines stand outside a
    # trace, and the second trace is read.
    cut = lines[:start] + ["$T v=2 n=1 trig=key"] + lines[start + 1:]
    r = tool(str(work("stray.log", "\n".join(cut) + "\n")), "--no-csv")
    check(r.returncode == 1, f"exit {r.returncode}")
    check("1 trace(s), 2 other line(s)" in r.stdout, r.stdout[:200])
    check(f"PROBLEM: {end - start + 1} line(s) of a trace outside a trace, "
          f"the first is line {start + 1}: '$T v=2 n=1 trig=key'; a trace's "
          "start line is missing or damaged" in r.stdout, r.stdout[:400])
    check(f"{end - start + 1} line(s) of a trace outside a trace"
          in r.stderr, r.stderr)
    check("trace 2:" in r.stdout and "counts match the end line" in r.stdout,
          "the second trace")
    # The start line lost whole.
    r = tool(str(work("stray2.log",
                      "\n".join(lines[:start] + lines[start + 1:]) + "\n")),
             "--no-csv")
    check(r.returncode == 1
          and f"PROBLEM: {end - start} line(s) of a trace outside a trace"
          in r.stdout, f"exit {r.returncode}")
    # A line that starts as a trace's does after the last trace too.
    r = tool(str(work("stray3.log", fixture_log() + "$Z n=3\n")), "--no-csv")
    check(r.returncode == 1
          and "PROBLEM: 1 line(s) of a trace outside a trace" in r.stdout,
          f"exit {r.returncode}")


# --- the windows a move's levels are taken from ------------------------------

def moves_of(text: str) -> list:
    """The moves of the one trace in @p text."""
    traces, _, stray = sense_trace.parse_log(text)
    check(len(traces) == 1 and not stray, "one trace")
    sense_trace.check(traces[0])
    check(not traces[0].problems, str(traces[0].problems))
    return sense_trace.find_moves(traces[0], 0.020)


def clipped_samples_in_a_level_are_the_last_value_before_the_end() -> None:
    """Clipped samples in a level are the last value before the end."""
    lines = synthetic(1000, [(0, 1900), (1000, 1100)]).splitlines()
    cmd1 = next(k for k, line in enumerate(lines) if line.startswith("$C"))
    cmd2 = next(k for k, line in enumerate(lines)
                if line.startswith("$C") and "us=1100" in line)
    # 0.1Ohm: a code is 0.4mA.  The end codes are 4095 and -4096; the
    # capture judges a sample at either as 4094 steps towards that end.
    for code, last in ((4095, 4094), (-4096, -4094)):
        # The 50ms before the first command clipped: 50 of the 60 samples
        # before it, which are the idle level's and the 200ms's too.
        body = (lines[:cmd1 - 50] + [f"10,{code}"] * 50 + lines[cmd1:])
        moves = moves_of("\n".join(body) + "\n")
        a = last * 0.0004
        idle = (10 * 0.12 + 50 * a) / 60
        dev = max(abs(a - idle), abs(0.12 - idle))
        mv = moves[0]
        check(mv.why_not == "", mv.why_not)
        check(abs(mv.rise_a - a) < 1e-9, f"{code}: before {mv.rise_a}")
        check(abs(mv.ref_a - idle) < 1e-9, f"{code}: holding {mv.ref_a}")
        check(abs(mv.move_a - dev) < 1e-9, f"{code}: threshold {mv.move_a}")
        check(mv.clipped == 50, f"{code}: {mv.clipped} clipped")
        # The second move: its threshold has the idle level's distance.
        check(abs(moves[1].move_a - dev) < 1e-9 and moves[1].clipped == 50,
              f"{code}: move 2 {moves[1].move_a} {moves[1].clipped}")
        # The 200ms before the second command, 5 samples of them: the
        # level the first move is held at is not the second's destination,
        # so the second's levels alone have them.
        body = (lines[:cmd2 - 100] + [f"10,{code}"] * 5
                + lines[cmd2 - 95:])
        moves = moves_of("\n".join(body) + "\n")
        hold = (195 * 0.12 + 5 * a) / 200
        check(moves[0].clipped == 0, f"{code}: move 1 {moves[0].clipped}")
        check(moves[1].clipped == 5
              and abs(moves[1].move_a - abs(a - hold)) < 1e-9
              and abs(moves[1].rise_a - 0.12) < 1e-9,
              f"{code}: move 2 {moves[1].move_a}")
    # The levels and the replay take one sample one way: the level before
    # is the samples the replay is fed first.
    body = lines[:cmd1 - 50] + ["10,4095"] * 50 + lines[cmd1:]
    r = tool(str(work("clip-level.log", "\n".join(body) + "\n")), "--no-csv")
    check(r.returncode == 0, f"exit {r.returncode}: {r.stderr}")
    check("move 1 at 0.0 ms, channel 2 to 1900 us: before 1.638 A, holding "
          "1.385 A (idle level), threshold 1.265 A; 50 clipped sample(s) in "
          "these levels, each taken as the last value before the end of the "
          "range" in r.stdout, r.stdout[:1200])
    r = tool(str(work("clip-none.log", "\n".join(lines) + "\n")), "--no-csv")
    check("clipped sample(s) in these levels" not in r.stdout, "none said")


def three_moves() -> tuple[list[str], list[int]]:
    """A trace of three moves, out, back and out.

    Returns its lines and the line numbers of its command lines.
    """
    lines = synthetic(1000, [(0, 1900), (1000, 1100),
                             (2000, 1900)]).splitlines()
    return lines, [k for k, line in enumerate(lines)
                   if line.startswith("$C")]


def whys(text: str) -> list[str]:
    """The reason each move of @p text is not replayed."""
    return [mv.why_not for mv in moves_of(text)]


def records_missing_in_a_level_window_stop_each_move_that_needs_it() -> None:
    """Records missing in a level window stop each move that needs it."""
    lines, cmd = three_moves()
    check(whys("\n".join(lines) + "\n") == ["", "", ""], "whole")

    def lost(at: int) -> list[str]:
        """Why each move is not replayed.

        The 3 samples before line @p at are dropped.
        """
        code = lines[at].split(",")[1]
        body = counted(lines[:at - 3] + ["$L n=3", f"40,{code}"]
                       + lines[at + 1:], lost=3)
        return whys("\n".join(body) + "\n")
    # Among the samples before the first command, before the 50ms: the
    # idle level, which every move's threshold has.
    idle = "records are missing before the first command"
    check(lost(cmd[0] - 54) == [idle, idle, idle], f"{lost(cmd[0] - 54)}")
    # Before the first sample of all: the start of those samples.
    body = counted(lines[:2] + ["$L n=3"] + lines[2:], lost=3)
    check(whys("\n".join(body) + "\n") == [idle, idle, idle],
          "before the trace")
    # 100ms before the second command: outside its 50ms and its samples,
    # inside its 200ms; the third move returns to the pulse width the
    # second left and takes its holding level from the same window.
    check(lost(cmd[1] - 100) == [
        "records are missing among its samples",
        "records are missing in the 200 ms before it",
        "records are missing in the 200 ms before move 2, its holding "
        "level"], f"{lost(cmd[1] - 100)}")
    # At the start of the second move's 200ms.
    check(lost(cmd[1] - 200)[1:] == [
        "records are missing in the 200 ms before it",
        "records are missing in the 200 ms before move 2, its holding "
        "level"], f"{lost(cmd[1] - 200)}")
    # Before the 200ms: the first move alone.
    check(lost(cmd[1] - 205) == ["records are missing among its samples",
                                 "", ""], f"{lost(cmd[1] - 205)}")
    # In the second move's 50ms.
    check(lost(cmd[1] - 20)[1] == "records are missing in the 50 ms before "
          "it", f"{lost(cmd[1] - 20)}")
    # 100ms before the third command: the second move's samples and the
    # third's 200ms.
    check(lost(cmd[2] - 100) == [
        "", "records are missing among its samples",
        "records are missing in the 200 ms before it"],
        f"{lost(cmd[2] - 100)}")
    # The report says it, and counts the moves as not seen.
    code = lines[cmd[1] - 100].split(",")[1]
    body = counted(lines[:cmd[1] - 103] + ["$L n=3", f"40,{code}"]
                   + lines[cmd[1] - 99:], lost=3)
    r = tool(str(work("gap-ref.log", "\n".join(body) + "\n")), "--no-csv")
    check(r.returncode == 0, f"exit {r.returncode}: {r.stdout[:500]}")
    check("move 3 at 2000.0 ms, channel 2 to 1900 us: records are missing "
          "in the 200 ms before move 2, its holding level, not replayed"
          in r.stdout, r.stdout[:1500])
    check("3 move(s) not replayed; they count as not seen below"
          in r.stdout, "counted")


def a_state_change_in_a_level_window_stops_each_move_that_needs_it() -> None:
    """A state change in a level window stops each move that needs it."""
    lines, cmd = three_moves()

    def changed(at: int) -> list[str]:
        body = (lines[:at] + ["$S on=0 rst=0", "$S on=1 rst=1"]
                + lines[at:])
        return whys("\n".join(body) + "\n")
    idle = "the part's state changed before the first command"
    check(changed(cmd[0] - 55) == [idle, idle, idle],
          f"{changed(cmd[0] - 55)}")
    check(changed(cmd[1] - 100) == [
        "the part's state changed inside it",
        "the part's state changed in the 200 ms before it",
        "the part's state changed in the 200 ms before move 2, its holding "
        "level"], f"{changed(cmd[1] - 100)}")
    check(changed(cmd[1] - 20)[1] == "the part's state changed in the 50 ms "
          "before it", f"{changed(cmd[1] - 20)}")
    check(changed(cmd[1] - 210) == ["the part's state changed inside it",
                                    "", ""], f"{changed(cmd[1] - 210)}")
    # Before the first sample of all: the start of those samples.
    check(changed(2) == [idle, idle, idle], f"{changed(2)}")


def a_trace_that_starts_at_its_first_command_has_no_idle_level() -> None:
    """A trace that starts at its first command has no idle level."""
    lines = synthetic(1000, [(0, 1900), (1000, 1100)]).splitlines()
    cmd1 = next(k for k, line in enumerate(lines) if line.startswith("$C"))
    check(lines[cmd1 + 1] == "10,300", lines[cmd1 + 1])
    body = counted(lines[:2] + [lines[cmd1], "0,300"] + lines[cmd1 + 2:])
    text = "\n".join(body) + "\n"
    # No sample before the first command: no idle level, and no
    # threshold for either move.
    check(whys(text) == ["no sample before the first command"] * 2,
          f"{whys(text)}")
    r = tool(str(work("no-idle.log", text)), "--no-csv")
    check(r.returncode == 0, f"exit {r.returncode}: {r.stdout[:500]}")
    check("move 2 at 1000.0 ms, channel 2 to 1100 us: no sample before the "
          "first command, not replayed" in r.stdout, r.stdout[:900])
    check("arrival, ms from the command" in r.stdout
          and "2 move(s) not replayed" in r.stdout, "the table")
    # One sample before it is a level.
    body = counted(lines[:2] + ["-10,300", lines[cmd1]] + lines[cmd1 + 1:])
    check(whys("\n".join(body) + "\n") == ["", ""], "one sample")


def a_replay_that_answers_fewer_moves_than_sent_is_exit_2() -> None:
    """A replay that answers fewer moves than sent is exit 2."""
    log = str(ARGS.fixtures / "sense-trace-sim.log")
    for name, script, lines in (
            ("one", "cat > /dev/null\n"
                    "echo 'arrived 10 30 500000 500000 2 0'\n", 1),
            ("none", "cat > /dev/null\n", 0)):
        fake = work(f"replay-{name}.sh", "#!/bin/sh\n" + script)
        fake.chmod(0o755)
        r = subprocess.run([sys.executable, str(TOOL), "--replay", str(fake),
                            "--no-csv", log], capture_output=True, text=True)
        check(r.returncode == 2 and f"the replay wrote {lines} line(s) for "
              "36 move(s) and settings" in r.stderr,
              f"{name}: exit {r.returncode}: {r.stderr}")


def a_file_that_cannot_be_read_or_written_is_exit_2() -> None:
    """A file that cannot be read or written is exit 2."""
    log = str(ARGS.fixtures / "sense-trace-sim.log")
    r = tool(log, "--no-csv", "--servo-csv", str(ARGS.work / "no-such.csv"))
    check(r.returncode == 2 and r.stderr.startswith("sense_trace: ")
          and "Traceback" not in r.stderr and r.stdout == "",
          f"--servo-csv: exit {r.returncode}: {r.stderr}")
    # A directory below a file.
    below = work("a-file", "x\n") / "below"
    r = tool(log, "--out", str(below))
    check(r.returncode == 2 and r.stderr.startswith("sense_trace: ")
          and "Traceback" not in r.stderr,
          f"--out: exit {r.returncode}: {r.stderr}")


# --- a line cut at each byte -------------------------------------------------

def every_type_log() -> str:
    """A log with every type of line.

    A key trace with voltages, state changes and dropped records, and a command
    trace with an edge line, a slewed command and a console line inside it.
    """
    key = ["$T v=3 n=7 trig=key t=50000 ms=5000 len=10000",
           "$H dt_us=1000 shunt_uohm=100000 cfg=0x4007 on=1 rst=12",
           "$K t=50012"]
    for k in range(40):
        key.append(f"{-300 if k == 0 else 10},{300 + k % 7}")
        if k % 10 == 3:
            key.append(f"v{6012 + k}")
        if k == 12:
            key.append("$S on=0 rst=12")
        if k == 15:
            key.append("$S on=1 rst=13")
        if k == 25:
            key += ["$L n=12", "130,301"]
    n = {kind: sum(1 for line in key
                   if sense_trace.read_line(line)[0] == kind)
         for kind in "sv"}
    key.append(f"$Z n=7 s={n['s']} v={n['v']} l=12 m=1 ml=0 e=k")
    cmd = ["$T v=3 n=8 trig=cmd t=90000 ms=9000 len=4000",
           "$H dt_us=1000 shunt_uohm=100000 cfg=0x4007 on=1 rst=13"]
    for ms in range(-60, 130):
        if ms == 0:
            cmd += ["$C t=90000 ch=2 us=1900", "$E t=90120"]
        if ms == 5:
            cmd.append("rcbench-iomcu: CAN up")
        if ms == 20:
            cmd.append("$D t=89990 ch=2 us=1950 cmd=90000")
        cmd.append(f"{-600 if ms == -60 else 10},"
                   f"{2000 if 13 <= ms < 53 else 300 + ms % 3}")
        if ms % 50 == 0:
            cmd.append(f"v{6000 + ms}")
    n = {kind: sum(1 for line in cmd
                   if (sense_trace.read_line(line) or "x")[0] == kind)
         for kind in "sv"}
    cmd.append(f"$Z n=8 s={n['s']} v={n['v']} l=0 m=3 ml=0 e=t")
    return "\n".join(["rcbench-iomcu: SENSE_TRACE", *key,
                      "rcbench-iomcu: between", *cmd,
                      "rcbench-iomcu: after"]) + "\n"


@contextlib.contextmanager
def lines_read_once():
    """sense_trace.read_line with each line's answer kept, inside the block.

    read_line answers from the line alone, with a tuple of strings and
    numbers, so a kept answer is the answer.  The cases that read a log
    once for each byte of a line read the same lines again and again: the
    fixture's 9849 lines 512 times.
    """
    plain = sense_trace.read_line
    sense_trace.read_line = functools.lru_cache(maxsize=None)(plain)
    try:
        yield
    finally:
        sense_trace.read_line = plain


def last_number_cut(whole: str, cut: str) -> bool:
    """Whether @p cut is @p whole with digits taken off its last number.

    Nothing else changed: a whole line of the same type.
    """
    a = sense_trace.read_line(whole)
    b = sense_trace.read_line(cut)
    return (a is not None and b is not None and a[0] == b[0]
            and a[1][:-1] == b[1][:-1] and isinstance(a[1][-1], int)
            and str(abs(a[1][-1])).startswith(str(abs(b[1][-1]))))


def a_line_cut_at_any_byte_is_damage_or_changes_nothing() -> None:
    """A line cut at any byte is damage or changes nothing."""
    with lines_read_once():
        line_cuts_in_every_type_log()


def line_cuts_in_every_type_log() -> None:
    """The body of a_line_cut_at_any_byte_is_damage_or_changes_nothing."""
    text = every_type_log()
    damaged, whole = judged(text)
    check(not damaged, "the log is whole")
    moves = whole[2][-1]
    check(len(whole) == 3 and len(moves) == 1 and moves[0][3] == ""
          and moves[0][2] == 1950, f"two traces, one move: {moves}")
    lines = text.splitlines()
    kinds = {(sense_trace.read_line(line) or "-")[0] for line in lines}
    check(kinds == set("THCDESLZsv-"), f"every type: {sorted(kinds)}")
    # Each line cut to each shorter length, its line end kept: the tool
    # reports damage or makes the same of the log.  The format has no
    # check value, so one kind of cut is neither: digits off the last
    # number of a line whose value nothing else in the trace repeats.
    unseen: dict[str, int] = {}
    cuts = 0
    for at, line in enumerate(lines):
        for k in range(len(line)):
            cuts += 1
            got = judged("\n".join(lines[:at] + [line[:k]]
                                   + lines[at + 1:]) + "\n")
            if got[0] or got[1] == whole:
                continue
            check(last_number_cut(line, line[:k]),
                  f"line {at + 1} {line!r} cut to {line[:k]!r} is read as "
                  "another log")
            kind = sense_trace.read_line(line)[0]
            unseen[kind] = unseen.get(kind, 0) + 1
    # What cannot be told: sample codes, voltages, the pulse widths of
    # $C, the command times of $D, the times of $E and $K, the reset
    # counts of $H and $S.
    # A cut of $T's length, $L's count and every number of $Z is told.
    check(set(unseen) == set("svCDESH"), f"{unseen}")
    check(sum(unseen.values()) == UNSEEN_CUTS and cuts == ALL_CUTS,
          f"{sum(unseen.values())} of {cuts} cuts: {unseen}")
    # The log stopping at each byte: damage, the same, or a log that
    # stops between its two traces, which is a log of one trace, or
    # after them, which is a log with a console line fewer.
    between = text.index("rcbench-iomcu: between")
    second = text.index("$T v=3 n=8")
    after = text.index("rcbench-iomcu: after")
    for k in range(len(text)):
        got = judged(text[:k])
        if got[0] or got[1] == whole:
            continue
        check((between - 1 <= k <= second and len(got[1]) == 2
               and got[1][1] == whole[1])
              or (k >= after - 1 and got[1][1:] == whole[1:]),
              f"the log cut at byte {k} is read as another log")
    check(judged(text[:-1])[1] == whole, "without the last line end")


# The cuts of every_type_log()'s lines, and those of them no check tells.
ALL_CUTS = 1934
UNSEEN_CUTS = 545


def a_fixture_line_cut_at_any_byte_is_no_other_line() -> None:
    """A fixture line cut at any byte is no other line."""
    with lines_read_once():
        line_cuts_in_the_fixture()


def line_cuts_in_the_fixture() -> None:
    """The body of a_fixture_line_cut_at_any_byte_is_no_other_line."""
    # Every line of the fixture at every length: no whole line, or the
    # line with digits off its last number.  Never a line of another
    # type, and never one with another field changed.
    lines = fixture_log().splitlines()
    seen: set[str] = set()
    inside = False
    last = 0
    for line in lines:
        if line.startswith("$T"):
            inside = True
        if line in seen:
            continue
        seen.add(line)
        whole = sense_trace.read_line(line)
        check(whole is not None or not inside
              or line.startswith("rcbench-iomcu:"), f"{line!r}")
        for k in range(len(line)):
            cut = sense_trace.read_line(line[:k])
            if cut is None:
                continue
            check(last_number_cut(line, line[:k]),
                  f"{line!r} cut to {line[:k]!r} is another line")
            last += 1
    check(len(seen) == 118 and last == 292, f"{len(seen)} lines, {last}")
    # The fixture's lines that are no sample and no voltage, cut at each
    # byte in the log itself: damage or the same, but for the last number
    # of $C, $K and $H.
    text = fixture_log()
    damaged, whole = judged(text)
    check(not damaged, "the fixture is whole")
    for at, line in enumerate(lines):
        got = sense_trace.read_line(line)
        if got is not None and got[0] in "sv":
            continue
        for k in range(len(line)):
            cut = judged("\n".join(lines[:at] + [line[:k]]
                                   + lines[at + 1:]) + "\n")
            if cut[0] or cut[1] == whole:
                continue
            check(got is not None and got[0] in "CEH"
                  and last_number_cut(line, line[:k]),
                  f"line {at + 1} {line!r} cut to {line[:k]!r} is read as "
                  "another log")


CASES = [
    the_fixtures_are_what_the_generator_writes,
    the_report_on_the_fixture,
    cr_lf_and_lf_read_the_same,
    a_log_cut_off_inside_a_trace,
    a_missing_line_does_not_match_the_end_line,
    a_trace_that_starts_inside_another,
    dropped_records_are_counted_against_the_end_line,
    a_log_with_no_trace,
    another_version_and_a_trace_without_a_shunt,
    times_run_across_the_wrap_of_the_count,
    clipped_samples_are_said_and_time_no_arrival,
    a_clipped_sample_is_marked_in_the_csv,
    edge_lines_are_the_moves_when_there_are_any,
    an_edge_takes_the_command_line_nearest_to_it,
    a_command_with_no_edge_line_is_a_move,
    edges_and_commands_are_paired_as_many_as_can_be,
    commands_within_30_ms_are_not_replayed,
    without_loaded_channel_the_report_is_the_one_of_record,
    a_loaded_channel_leaves_out_the_other_channels_commands,
    a_command_of_another_channel_30_ms_before_and_after_a_move,
    two_loaded_channels_in_one_frame_are_still_not_replayed,
    a_loaded_channel_with_no_command_in_the_log,
    a_loaded_channel_is_a_channel_as_a_command_line_writes_it,
    lines_that_end_and_stamp_another_channels_command_are_left_out,
    the_traces_alone_say_which_settings_time_every_move,
    a_trace_with_trigger_lines_not_written_is_not_replayed,
    a_move_with_records_missing_inside_it_is_not_replayed,
    records_missing_at_the_ends_of_a_moves_samples,
    a_move_the_part_went_offline_in_is_not_replayed,
    settings_are_compared_on_the_moves_both_time,
    a_slewed_command_ends_at_its_d_line,
    a_d_line_ends_the_command_it_names,
    a_move_with_no_end_reads_cut_and_one_unseen_unseen,
    a_csv_row_without_its_line_feed_is_left_out,
    a_tail_of_vertical_tab_or_form_feed_is_a_cut_row,
    the_servo_csv_pairs_by_time,
    the_offset_that_pairs_the_most_is_found_between_the_obvious,
    an_offset_that_puts_rows_at_the_tolerance_itself_is_tried,
    offsets_that_give_rows_to_other_moves_are_two_answers,
    pairing_arguments_are_checked,
    a_capital_end_reason_is_a_problem,
    a_restart_of_the_coprocessor_is_a_clock_of_its_own,
    a_floor_is_a_current_above_zero,
    a_replay_that_cannot_run_is_exit_2,
    every_line_type_has_one_grammar,
    the_longest_line_of_each_type_is_62_characters,
    a_line_that_is_no_line_of_a_trace_is_damage,
    a_command_line_without_its_channel_and_pulse_is_damage,
    a_line_end_is_lf_or_cr_lf_and_nothing_is_taken_off_a_line,
    a_trace_has_one_set_up_line_before_its_records,
    a_trace_length_and_a_sample_period_are_version_2s,
    samples_lie_in_the_order_of_time_with_one_voltage_each,
    a_state_line_that_changes_nothing_is_damage,
    lines_of_a_trace_outside_a_trace_are_damage,
    clipped_samples_in_a_level_are_the_last_value_before_the_end,
    records_missing_in_a_level_window_stop_each_move_that_needs_it,
    a_state_change_in_a_level_window_stops_each_move_that_needs_it,
    a_trace_that_starts_at_its_first_command_has_no_idle_level,
    a_replay_that_answers_fewer_moves_than_sent_is_exit_2,
    a_file_that_cannot_be_read_or_written_is_exit_2,
    a_line_cut_at_any_byte_is_damage_or_changes_nothing,
    a_fixture_line_cut_at_any_byte_is_no_other_line,
]


def main() -> int:
    """Run every case and return the exit status."""
    global ARGS
    ap = argparse.ArgumentParser()
    ap.add_argument("--replay", type=pathlib.Path, required=True)
    ap.add_argument("--gen", type=pathlib.Path, required=True)
    ap.add_argument("--fixtures", type=pathlib.Path, required=True)
    ap.add_argument("--work", type=pathlib.Path, required=True)
    ARGS = ap.parse_args()
    ARGS.work.mkdir(parents=True, exist_ok=True)
    for case in CASES:
        try:
            case()
        except AssertionError as err:
            FAILED.append(case.__name__)
            print(f"FAIL  {case.__name__}\n      {err}")
        else:
            print(f"ok    {case.__name__}")
    print(f"\nsense_trace_tool: {len(CASES)} case(s), "
          f"{len(FAILED)} failure(s)")
    return 1 if FAILED else 0


if __name__ == "__main__":
    sys.exit(main())
