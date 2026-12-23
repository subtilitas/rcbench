"""The reason codes of servo_run.h and their tables in the docs.

The same names with the same numbers, none used twice, in docs/Servo.md and
docs/Servo-de.md.

SPDX-License-Identifier: MIT
"""

import pathlib
import re

REPO = pathlib.Path(__file__).resolve().parent.parent.parent
HEADER = REPO / "shared/ui/include/servo_run.h"
#: The number a person's end stays under; it names no reason itself.
FIRST_FAULT = 100


def codes():
    """Read the enum.

    Returns:
        The (number, name) pairs in the header's order, the bound left out.
    """
    text = HEADER.read_text(encoding="utf-8")
    found = re.findall(r"^    SERVO_RUN_C_(\w+) = (\d+),", text, re.M)
    return [(int(n), name) for name, n in found if name != "FAULTS"]


def table(path):
    """Read a doc's table.

    Args:
        path: The doc, from the repository's root.

    Returns:
        The (number, name) pairs in its order.
    """
    text = (REPO / path).read_text(encoding="utf-8")
    return [(int(n), name)
            for n, name in re.findall(
                r"^\| (\d+) \| `SERVO_RUN_C_(\w+)` \| \S", text, re.M)]


def test_no_number_is_used_twice():
    """Every reason has its own number, in rising order."""
    numbers = [n for n, _ in codes()]
    assert len(numbers) > 70
    assert numbers == sorted(set(numbers))


def test_both_docs_hold_the_codes_of_the_header():
    """A code added, renamed or renumbered is so in both tables."""
    assert table("docs/Servo.md") == codes()
    assert table("docs/Servo-de.md") == codes()


def test_a_persons_end_is_under_the_faults():
    """The bound the verdict goes by separates the two groups."""
    text = HEADER.read_text(encoding="utf-8")
    assert f"SERVO_RUN_C_FAULTS = {FIRST_FAULT}," in text
    assert [name for n, name in codes() if 0 < n < FIRST_FAULT] == [
        "STOP", "LEFT", "SETTINGS", "DECLINED", "NO_ANSWER"]
