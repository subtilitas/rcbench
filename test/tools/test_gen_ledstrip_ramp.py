# SPDX-License-Identifier: MIT
"""Tests of tools/gen_ledstrip_ramp.py.

The checked-in ramp file is what the generator writes, the ends are teal
and orange exactly, and every channel moves one way from end to end.
test_ledstrip holds the C table to the formula within 1 count.
"""

import gen_ledstrip_ramp as g


def test_the_checked_in_file_is_what_the_generator_writes():
    """--check passes on the tree as committed."""
    assert g.main(["--check"]) == 0


def test_the_ends_are_teal_and_orange():
    """Share 0 is (26, 217, 242), share 255 is (255, 89, 20)."""
    t = g.table()
    assert len(t) == 256
    assert t[0] == (26, 217, 242)
    assert t[255] == (255, 89, 20)


def test_the_share_is_clamped():
    """Below 0 and above 1 the ends hold."""
    assert g.light_colour(-0.5) == g.C0
    assert g.light_colour(1.5) == g.C1


def test_red_rises_green_and_blue_fall():
    """Each entry is at least as red and at most as green and blue."""
    t = g.table()
    for a, b in zip(t, t[1:], strict=False):
        assert b[0] >= a[0]
        assert b[1] <= a[1]
        assert b[2] <= a[2]


def test_the_middle_follows_share_to_the_power_0_8():
    """Share 128 / 255 is u = 0.5762: red 26 + 229 u = 157.94, cut to 157."""
    u = (128 / 255) ** 0.8
    assert g.table()[128][0] == int(26 + 229 * u) == 157
