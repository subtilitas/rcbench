#!/usr/bin/env python3
"""Say whether a commit is older than the one the wiki holds.

docs.yml publishes docs/ of a commit of `main` to the wiki, and the wiki's
last commit names the commit it holds.  A run for a commit that is older
than that one publishes nothing.  The order comes from the commit history
alone, read from a clone that holds commits and no trees or files, so
GitHub builds no diff (its compare call answers HTTP 422 when the diff
takes too long to generate).

    tools/wiki_order.py --git-dir HISTORY.git --this COMMIT
        [--published COMMIT]

Prints one line, `state=` and one of:

- `ahead`: no commit is published yet, or COMMIT is newer than it;
- `identical`: the same commit;
- `diverged`: neither is an ancestor of the other;
- `behind`: COMMIT is an ancestor of the published commit.

docs.yml publishes in every state but `behind`.

Exit code 2, with a line starting `::error::` on standard error, when a
commit is not in the history or git fails.  An unknown commit is never read
as "not an ancestor": a clone that lacks the published commit cannot say
which one is newer.

SPDX-License-Identifier: MIT
"""

from __future__ import annotations

import argparse
import pathlib
import subprocess
import sys

from lib import git as lib_git


class HistoryError(Exception):
    """A commit is missing from the history or git failed."""


def ask(git_dir: pathlib.Path, *args: str) -> subprocess.CompletedProcess:
    """Run git on a repository, without raising on a non-zero exit.

    A clone with a filter would fetch a commit it lacks from its remote; the
    history in hand is the answer, so git asks nobody.

    Args:
        git_dir: The repository's git directory.
        *args: The git arguments.

    Returns:
        The finished process with text output.
    """
    return lib_git.completed(*args, root=git_dir,
                             env={"GIT_NO_LAZY_FETCH": "1"})


def has_commit(git_dir: pathlib.Path, sha: str) -> bool:
    """Say whether a commit is in the history.

    Args:
        git_dir: The repository's git directory.
        sha: A commit name.

    Returns:
        True when git finds a commit object of that name.
    """
    return ask(git_dir, "cat-file", "-e", f"{sha}^{{commit}}").returncode == 0


def order(git_dir: pathlib.Path, this: str, published: str) -> str:
    """Compare a commit with the published one by their history.

    Args:
        git_dir: The repository's git directory.
        this: The commit a run would publish.
        published: The commit the wiki holds, or "" for none.

    Returns:
        One of ahead, identical, diverged, behind.

    Raises:
        HistoryError: A commit is not in the history, or git fails.
    """
    if not published:
        return "ahead"
    for name, sha in (("this run's commit", this),
                      ("the commit the wiki holds", published)):
        if not has_commit(git_dir, sha):
            raise HistoryError(
                f"{name} {sha} is not in the history of the clone; the "
                "order of the two commits is unknown")
    if ask(git_dir, "rev-parse", f"{this}^{{commit}}").stdout.strip() == \
            ask(git_dir, "rev-parse",
                f"{published}^{{commit}}").stdout.strip():
        return "identical"
    behind = ask(git_dir, "merge-base", "--is-ancestor", this, published)
    if behind.returncode == 0:
        return "behind"
    if behind.returncode != 1:
        raise HistoryError(f"git merge-base --is-ancestor {this} {published}"
                           f" exited {behind.returncode}: "
                           f"{behind.stderr.strip()}")
    ahead = ask(git_dir, "merge-base", "--is-ancestor", published, this)
    if ahead.returncode == 0:
        return "ahead"
    if ahead.returncode != 1:
        raise HistoryError(f"git merge-base --is-ancestor {published} {this}"
                           f" exited {ahead.returncode}: "
                           f"{ahead.stderr.strip()}")
    return "diverged"


def main(argv: list[str] | None = None) -> int:
    """Print the state of a commit against the published one.

    Args:
        argv: The arguments; the process's own when None.

    Returns:
        0 with the state printed, 2 on a history error.
    """
    ap = argparse.ArgumentParser(description=(__doc__ or "").splitlines()[0])
    ap.add_argument("--git-dir", type=pathlib.Path, required=True)
    ap.add_argument("--this", required=True)
    ap.add_argument("--published", default="")
    args = ap.parse_args(argv)
    try:
        print(f"state={order(args.git_dir, args.this, args.published)}")
    except HistoryError as err:
        print(f"::error::{err}", file=sys.stderr)
        return 2
    return 0


if __name__ == "__main__":
    sys.exit(main())
