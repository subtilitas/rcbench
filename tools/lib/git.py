"""Ask git: the output of a command, and the files of the tree.

SPDX-License-Identifier: MIT
"""

from __future__ import annotations

import pathlib
import subprocess

REPO = pathlib.Path(__file__).resolve().parent.parent.parent


def output(*args: str, root: pathlib.Path = REPO) -> str:
    """Run git and return what it writes.

    Args:
        *args: The git arguments.
        root: The directory it runs in.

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


def output_or_none(*args: str, root: pathlib.Path = REPO) -> str | None:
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
