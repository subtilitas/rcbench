"""Ask git: the output of a command, and the files of the tree.

SPDX-License-Identifier: MIT
"""

from __future__ import annotations

import os
import pathlib
import subprocess
from typing import Callable

REPO = pathlib.Path(__file__).resolve().parent.parent.parent


def output(*args: str, root: pathlib.Path | None = REPO) -> str:
    """Run git and return what it writes.

    Args:
        *args: The git arguments.
        root: The directory it runs in; None for the one the tool runs in.

    Returns:
        Its standard output.  A byte that is no UTF-8 is kept as a surrogate
        escape, the form Python opens such a file name by.

    Raises:
        subprocess.CalledProcessError: git exits non-zero; its `stderr` is
            text.
    """
    return subprocess.run(["git", *args], cwd=root, capture_output=True,
                          text=True, encoding="utf-8",
                          errors="surrogateescape", check=True).stdout


def completed(*args: str, root: pathlib.Path | None = REPO,
              env: dict[str, str] | None = None
              ) -> subprocess.CompletedProcess:
    """Run git where the exit code is an answer.

    Args:
        *args: The git arguments.
        root: The directory it runs in; None for the one the tool runs in.
        env: Variables added to the environment, or None.

    Returns:
        The finished process, output as text in the form `output` returns it;
        a non-zero exit is not raised.
    """
    return subprocess.run(
        ["git", *args], cwd=root, capture_output=True, text=True,
        encoding="utf-8", errors="surrogateescape", check=False,
        env={**os.environ, **env} if env else None)


def output_or_fail(*args: str, fail: Callable[[str], BaseException],
                   root: pathlib.Path | None = REPO) -> str:
    """Run git and raise a tool's own error when it fails.

    Args:
        *args: The git arguments.
        fail: Makes the exception to raise from the message
            `git ARGS: STDERR`, for example a tool's `Stop` or
            `lambda text: SystemExit("tool: " + text)`.
        root: The directory it runs in; None for the one the tool runs in.

    Returns:
        Its standard output.
    """
    done = completed(*args, root=root)
    if done.returncode:
        raise fail(f"git {' '.join(args)}: {done.stderr.strip()}")
    return done.stdout


def call(*args: str, root: pathlib.Path | None = REPO) -> None:
    """Run git with the tool's own standard output and error.

    Args:
        *args: The git arguments.
        root: The directory it runs in; None for the one the tool runs in.

    Raises:
        subprocess.CalledProcessError: git exits non-zero.
    """
    subprocess.run(["git", *args], cwd=root, check=True)


def output_or_none(*args: str,
                   root: pathlib.Path | None = REPO) -> str | None:
    """Run git where a failure is an answer: no such tag, no such file.

    Args:
        *args: The git arguments.
        root: The directory it runs in.

    Returns:
        Its standard output, None when git exits non-zero.
    """
    try:
        return output(*args, root=root)
    except subprocess.CalledProcessError:
        return None


def tracked(*patterns: str, root: pathlib.Path = REPO,
            new: bool = False) -> list[str]:
    """List the files git tracks.

    Args:
        *patterns: `git ls-files` patterns; every file without one.
        root: The directory the paths start at.
        new: Add the files git does not track yet and does not ignore.

    Returns:
        The paths relative to @p root, with /, each once and sorted by code
        point.  A file deleted on disk and not in the index is still listed.

    Raises:
        subprocess.CalledProcessError: git exits non-zero.
    """
    more = ("--cached", "--others", "--exclude-standard") if new else ()
    out = output("ls-files", "-z", *more, "--", *patterns, root=root)
    return sorted({path for path in out.split("\0") if path})
