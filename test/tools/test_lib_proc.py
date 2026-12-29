"""tools/lib/proc.py: a program's output, its failure and its time limit.

SPDX-License-Identifier: MIT
"""

import pathlib
import signal
import subprocess
import sys
import time

import pytest

from lib import proc


def ended(pid: int) -> bool:
    """Whether a process is gone, or dead and not yet collected."""
    try:
        stat = pathlib.Path(f"/proc/{pid}/stat").read_text(encoding="utf-8")
    except (FileNotFoundError, ProcessLookupError):
        return True
    return stat.rsplit(")", 1)[1].split()[0] == "Z"


def test_a_failed_program_is_the_tools_own_error():
    """The message is the program and its error text."""
    class Stop(Exception):
        """A tool's stop."""

    out = proc.output_or_fail([sys.executable, "-c", "print('ok')"],
                              fail=Stop)
    assert out == "ok\n"
    code = "import sys; sys.stderr.write('bad\\n'); sys.exit(3)"
    with pytest.raises(Stop, match=r"^.*python.*: bad$"):
        proc.output_or_fail([sys.executable, "-c", code], fail=Stop)


def test_capture_gives_bytes_and_takes_input():
    """Standard input in, standard output out; a failure raises."""
    code = "import sys; sys.stdout.buffer.write(sys.stdin.buffer.read()[::-1])"
    assert proc.capture(sys.executable, "-c", code,
                        data=b"abc") == b"cba"
    with pytest.raises(subprocess.CalledProcessError):
        proc.capture(sys.executable, "-c", "raise SystemExit(2)")


def test_a_failed_run_prints_the_end_of_its_output(capsys):
    """Only the last lines, then the error."""
    code = ("import sys\n"
            "[print(n) for n in range(100)]\n"
            "sys.stderr.write('last\\n'); sys.exit(1)")
    with pytest.raises(subprocess.CalledProcessError):
        proc.run_tail([sys.executable, "-c", code], tail=3)
    shown = capsys.readouterr().err.split()
    assert shown == ["98", "99", "last"]
    assert proc.run_tail([sys.executable, "-c", "print(1)"]).stdout == "1\n"


def test_a_program_past_its_limit_is_stopped_with_its_children(tmp_path):
    """None for the code, the output so far, the child gone."""
    code = ("import subprocess, sys, time\n"
            "subprocess.Popen([sys.executable, '-c', 'import time; "
            "time.sleep(30)'])\nprint('begun', flush=True)\ntime.sleep(30)")
    status, out = proc.run_limited([sys.executable, "-c", code], tmp_path, 1)
    assert status is None and out.strip() == "begun"
    status, out = proc.run_limited(
        [sys.executable, "-c", "print('quick')"], tmp_path, 10)
    assert (status, out) == (0, "quick\n")


def test_an_interrupt_takes_the_program_and_its_child(tmp_path):
    """Neither goes on in a folder that the caller removes."""
    code = ("import os, pathlib, subprocess, sys, time\n"
            "child = subprocess.Popen([sys.executable, '-c', "
            "'import time; time.sleep(60)'])\n"
            "pathlib.Path('new').write_text(f'{os.getpid()} {child.pid}')\n"
            "os.rename('new', 'pids')\ntime.sleep(60)")
    pids = tmp_path / "pids"

    def interrupt(_signum, _frame):
        if pids.exists():
            raise KeyboardInterrupt

    old = signal.signal(signal.SIGALRM, interrupt)
    signal.setitimer(signal.ITIMER_REAL, 0.05, 0.05)
    try:
        with pytest.raises(KeyboardInterrupt):
            proc.run_limited([sys.executable, "-c", code], tmp_path, 50)
    finally:
        signal.setitimer(signal.ITIMER_REAL, 0)
        signal.signal(signal.SIGALRM, old)
    for pid in map(int, pids.read_text(encoding="ascii").split()):
        for _ in range(100):
            if ended(pid):
                break
            time.sleep(0.05)
        assert ended(pid)
