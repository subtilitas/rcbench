#!/usr/bin/env python3
"""Name the kind of a release from its tag: testing or stable.

A release candidate, vMAJOR.MINOR.PATCH-rcN, is a testing release
whatever its minor number: published as a GitHub pre-release and never
marked latest.  Without -rcN the minor number decides.  An odd minor
number is a testing release (0.21.x, 0.23.x, 1.3.x), published as a
GitHub pre-release and never marked latest.  An even minor number is a
stable release (0.22.x, 1.4.x), published as a full release and marked
latest.  The patch number carries fixes in either kind.

The order: X.Y.Z-rc1 < X.Y.Z-rc2 < X.Y.Z, and X.Y.(Z-1) < X.Y.Z-rcN.  A
final release counts as rc 0 and sorts above every rc of its number
(order_key()).

    tools/release_kind.py TAG [PUBLISHED ...]

prints three lines for $GITHUB_OUTPUT and exits 0:

    kind=testing        kind=stable
    prerelease=true     prerelease=false
    latest=false        latest=true

PUBLISHED are the tags of the full releases, not pre-releases and not
drafts, that GitHub holds already.  A stable tag older than one of them is
published with latest=false, so a late build of an older tag never moves
releases/latest back; the same tag again, a retry, keeps latest=true.  A
published tag out of form is left out of that comparison.

A TAG out of form prints the reason on stderr and exits 1, and exit 2 is
no TAG.  The form is the one the panel's update check
reads (shared/fwupdate/fw_release.c): `v`, then MAJOR.MINOR.PATCH, digits
only, each number from 0 to 65535 in at most 5 digits and without a
leading zero, then optionally `-rc` and N from 1 to 255 without a leading
zero, and nothing after it.

release.yml runs it in its version job, before anything is built, and
publishes by its lines.  github.com/subtilitas/rcbench/releases/latest names
the newest release that is not a pre-release: the newest stable release.

SPDX-License-Identifier: MIT
"""

from __future__ import annotations

import re
import sys

# The largest value of one number of the tag: a 16-bit field on the panel.
PART_MAX = 65535
# The largest rc number: FW_VERSION_RC_MAX in shared/fwupdate/fw_image.h.
RC_MAX = 255

_PART = r"(0|[1-9][0-9]{0,4})"
_TAG = re.compile(rf"v{_PART}\.{_PART}\.{_PART}(?:-rc([1-9][0-9]{{0,2}}))?",
                  re.ASCII)


def parse(tag: str) -> tuple[int, int, int, int]:
    """(MAJOR, MINOR, PATCH, RC) of `tag`, RC 0 for a final release.

    ValueError when the tag is out of form.

    Returns:
        The four numbers, RC 0 for a final release.

    Raises:
        ValueError: The tag is out of form or a number is above its limit.
    """
    m = _TAG.fullmatch(tag)
    if m is None:
        raise ValueError(f"{tag!r} is not vMAJOR.MINOR.PATCH[-rcN]")
    parts = tuple(int(p) for p in m.groups()[:3])
    if any(p > PART_MAX for p in parts):
        raise ValueError(f"{tag!r} has a number above {PART_MAX}")
    rc = int(m.group(4)) if m.group(4) is not None else 0
    if rc > RC_MAX:
        raise ValueError(f"{tag!r} has an rc above {RC_MAX}")
    return (*parts, rc)  # type: ignore[return-value]


def order_key(tag: str) -> tuple[int, int, int, int, int]:
    """A key that sorts tags oldest first: an rc below its final release."""
    major, minor, patch, rc = parse(tag)
    return (major, minor, patch, 0 if rc else 1, rc)


def is_testing(tag: str) -> bool:
    """True for a testing release: an rc, or an odd minor number."""
    _, minor, _, rc = parse(tag)
    return rc != 0 or minor % 2 == 1


def is_latest(tag: str, published: list[str] = ()) -> bool:
    """True when `tag` is a stable release at or above all of `published`.

    Tags out of form there are left out.

    Returns:
        True when the tag is a stable release at or above every stable one of
        `published`.
    """
    if is_testing(tag):
        return False
    own = order_key(tag)
    for other in published:
        try:
            theirs = order_key(other)
        except ValueError:
            continue
        if theirs > own:
            return False
    return True


def outputs(tag: str, published: list[str] = ()) -> list[str]:
    """The lines for $GITHUB_OUTPUT."""
    testing = is_testing(tag)
    latest = is_latest(tag, published)
    return [
        f"kind={'testing' if testing else 'stable'}",
        f"prerelease={'true' if testing else 'false'}",
        f"latest={'true' if latest else 'false'}",
    ]


def main(argv: list[str]) -> int:
    """Print the $GITHUB_OUTPUT lines for a tag; return the exit status."""
    if not argv:
        print("usage: tools/release_kind.py TAG [PUBLISHED ...]",
              file=sys.stderr)
        return 2
    try:
        lines = outputs(argv[0], argv[1:])
    except ValueError as e:
        print(f"release_kind: {e}", file=sys.stderr)
        return 1
    print("\n".join(lines))
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
