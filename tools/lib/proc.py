"""Run a program for a tool: its output, its failure and its time limit.

SPDX-License-Identifier: MIT
"""

from __future__ import annotations

import os
import pathlib
import signal
import subprocess
import sys
from typing import Callable

REPO = pathlib.Path(__file__).resolve().parent.parent.parent


def output_or_fail(command: tuple[str, ...] | list[str], *,
                   fail: Callable[[str], BaseException],
                   root: pathlib.Path | None = None) -> str:
    """Run a command and raise a tool's own error when it fails.

    Args:
        command: The program and its arguments.
        fail: Makes the exception to raise from the message
            `PROGRAM: STDERR`.
        root: The directory it runs in; None for the one the tool runs in.

    Returns:
        Its standard output as text.
    """
    done = subprocess.run(command, cwd=root, capture_output=True, text=True,
                          check=False)
    if done.returncode:
        raise fail(f"{command[0]}: {done.stderr.strip()}")
    return done.stdout


def capture(*command: str, data: bytes | None = None) -> bytes:
    """Run a command and return what it writes.

    Args:
        *command: The program and its arguments.
        data: Its standard input, or None.

    Returns:
        Its standard output as bytes.

    Raises:
        subprocess.CalledProcessError: The command exits non-zero.
    """
    return subprocess.run(command, input=data, check=True,
                          capture_output=True).stdout


def run_tail(command: list[str], tail: int = 60,
             cwd: pathlib.Path = REPO) -> subprocess.CompletedProcess:
    """Run a command, capture its output and raise when it fails.

    The end of a failed command's output goes to stderr first: without it
    the log of a CI job names no failed test.

    Args:
        command: The program and its arguments.
        tail: How many lines of the end of the output a failure prints.
        cwd: The directory it runs in.

    Returns:
        The finished process, with its output captured.

    Raises:
        subprocess.CalledProcessError: The command exits non-zero.
    """
    done = subprocess.run(command, check=False, cwd=cwd,
                          capture_output=True, text=True)
    if done.returncode != 0:
        text = (done.stdout or "") + (done.stderr or "")
        print("\n".join(text.splitlines()[-tail:]), file=sys.stderr)
        done.check_returncode()
    return done


def run_limited(command: list[str], cwd: pathlib.Path, timeout: float
                ) -> tuple[int | None, str]:
    """Run a command in its own process group, stopped at a time limit.

    A stop takes the compiler or the test the command started along, and so
    does an exception in the caller, such as Ctrl-C.

    Args:
        command: The program and its arguments.
        cwd: The directory it runs in.
        timeout: The seconds it may take.

    Returns:
        The exit code, None when the command was stopped at the limit, and
        its output with the error stream mixed in.
    """
    proc = subprocess.Popen(command, cwd=cwd, stdout=subprocess.PIPE,
                            stderr=subprocess.STDOUT, text=True,
                            start_new_session=True)
    try:
        out, _ = proc.communicate(timeout=timeout)
        return proc.returncode, out
    except subprocess.TimeoutExpired:
        os.killpg(proc.pid, signal.SIGKILL)
        out, _ = proc.communicate()
        return None, out
    except BaseException:
        # Its own session gets no Ctrl-C of the caller's.
        os.killpg(proc.pid, signal.SIGKILL)
        proc.wait()
        raise
