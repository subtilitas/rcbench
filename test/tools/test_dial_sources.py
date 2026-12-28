# SPDX-License-Identifier: MIT
"""The Dial's own code, where an order between two tasks matters."""

import pathlib
import re

REPO = pathlib.Path(__file__).resolve().parents[2]
BLE = REPO / "firmware" / "dial" / "main" / "dial_ble.c"


def _function(name: str) -> str:
    """The body of a function in dial_ble.c, without comments."""
    code = re.sub(r"/\*.*?\*/", "", BLE.read_text(encoding="utf-8"),
                  flags=re.S)
    m = re.search(rf"^[\w\s\*]*\b{name}\([^;{{]*\)\s*\{{(.*?)^\}}", code,
                  flags=re.S | re.M)
    assert m, f"{name}() not found in {BLE.name}"
    return m[1]


def test_a_bond_change_and_its_try_read_the_clock_under_the_mutex():
    """A change by another task is stamped later than a clock read before.

    The wait would then read as over.
    """
    for name, call in (("bind_store", "dial_bond_change"),
                       ("dial_ble_poll", "dial_bond_step")):
        body = _function(name)
        held = body[body.index("xSemaphoreTake(s_way_mx"):
                    body.index("xSemaphoreGive(s_way_mx")]
        args = re.search(rf"{call}\((.*?)\)\s*(?:\)|;)", held, flags=re.S)
        assert args, f"{call}() is not under s_way_mx in {name}()"
        clock = args[1].rsplit(",", 1)[1].strip()
        assert "esp_timer_get_time()" in clock or re.search(
            rf"\b{re.escape(clock)}\s*=[^;]*esp_timer_get_time\(\)", held), \
            f"{name}(): the time of {call}() is read before the mutex"
