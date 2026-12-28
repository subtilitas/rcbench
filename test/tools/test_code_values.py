"""No two codes of one group in the panel-to-node protocol are equal.

Two branches that each add "the next free number" merge without a conflict
and without a compiler warning, as long as no switch names both.

SPDX-License-Identifier: MIT
"""

import re
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[2]
RCNODE = "protocols/rcnode/include/rcnode.h"

# File, the group's prefix, how many codes it has at least, whether they are
# bits of one word.  A name that marks a range (_MAX) repeats a code, and
# _OFFS_SHIFT is a bit's place, not a bit.
GROUPS = [
    (RCNODE, "RCNODE_SOY_", 17, False),
    (RCNODE, "RCNODE_SOR_", 4, False),
    (RCNODE, "RCNODE_SPY_", 9, False),
    (RCNODE, "RCNODE_SPW_", 8, False),
    (RCNODE, "RCNODE_ARMWHY_", 10, False),
    (RCNODE, "RCNODE_OP_", 39, False),
    (RCNODE, "RCNODE_T_", 16, False),
    (RCNODE, "RCNODE_RUN_", 4, False),
    (RCNODE, "RCNODE_SF_(?!OFFS_SHIFT)", 15, True),
    (RCNODE, "RCNODE_SEV_", 8, True),
    (RCNODE, "RCNODE_SWF_", 8, True),
    ("firmware/node/main/servo/node_srv_policy.h",
     "NODE_SRV_ARM_(?!WAIT,|WRITE,)", 10, False),
    ("firmware/node/main/servo/node_srv_policy.h", "NODE_SRV_PW_", 9, False),
    ("shared/ui/include/servo_run/servo_run.h", "SERVO_RUN_C_(?!FAULTS)",
     88, False),
    ("shared/ui/include/servo_node/srvn_test_run.h", "SNT_END_", 20, False),
    ("shared/link/include/link_page_ids.h", "LINK_PAGE_", 50, False),
]


def codes(text, prefix):
    """The codes of one group: macros and enumerators with a number.

    Args:
        text: A header.
        prefix: The names' beginning, a regular expression.

    Returns:
        A list of (name, value), in the header's order.
    """
    bare = re.sub(r"/\*.*?\*/", "", text, flags=re.S)
    got = [(n, int(v, 0)) for n, v in re.findall(
        r"^#define\s+(" + prefix + r"\w+)\s+\(?(0x[0-9A-Fa-f]+|\d+)u?\)?\s*$",
        bare, re.M)]
    for body in re.findall(r"\benum\b[^{;]*\{(.*?)\}", bare, re.S):
        value = -1
        for entry in body.split(","):
            m = re.match(r"\s*(\w+)\s*(?:=\s*(0x[0-9A-Fa-f]+|\d+)u?)?\s*$",
                         entry)
            if m is None:
                continue
            value = int(m[2], 0) if m[2] else value + 1
            if re.match(prefix, m[1] + ","):
                got.append((m[1], value))
    return [(n, v) for n, v in got if not n.endswith(("_MAX", "_COUNT"))]


def equal(got, bits):
    """The pairs of names with one value, or with a bit in common.

    Args:
        got: What codes() gives.
        bits: The codes are bits of one word.

    Returns:
        A list of (name, name).
    """
    return [(a, b) for i, (a, x) in enumerate(got) for b, y in got[i + 1:]
            if x == y or (bits and x & y)]


@pytest.mark.parametrize("path, prefix, least, bits", GROUPS)
def test_no_two_codes_of_a_group_are_equal(path, prefix, least, bits):
    """Each group of the tree, and that the reading finds it.

    Args:
        path: The header.
        prefix: The group.
        least: Its codes at least.
        bits: Its codes are bits.
    """
    got = codes((ROOT / path).read_text(encoding="utf-8"), prefix)
    assert len(got) >= least
    assert equal(got, bits) == []


def test_an_equal_code_is_found():
    """A second 15 among macros and enumerators, and a shared bit."""
    macros = ("#define X_A 14u /**< a */\n#define X_B 15u\n"
              "#define X_C 0x0Fu\n#define X_MAX 15u\n")
    assert equal(codes(macros, "X_"), False) == [("X_B", "X_C")]
    enums = "typedef enum { Y_A, Y_B = 4, /* 5 */ Y_C, Y_D = 5 } y_t;"
    assert codes(enums, "Y_") == [("Y_A", 0), ("Y_B", 4), ("Y_C", 5),
                                  ("Y_D", 5)]
    assert equal(codes(enums, "Y_"), False) == [("Y_C", "Y_D")]
    assert equal([("Z_A", 3), ("Z_B", 2)], True) == [("Z_A", "Z_B")]
