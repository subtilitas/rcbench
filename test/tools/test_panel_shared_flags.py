# SPDX-License-Identifier: MIT
"""The flags the panel's tasks share are atomic (firmware/panel).

No host test compiles this code.  The compiler may keep an old copy of a plain
or volatile variable another task writes, so the source is held to the rule.
"""

import re
from pathlib import Path

PANEL = Path(__file__).resolve().parents[2] / "firmware" / "panel"
MAIN = PANEL / "main"


def _code(path: Path) -> str:
    """A file's code without its comments."""
    text = path.read_text(encoding="utf-8")
    return re.sub(r"/\*.*?\*/|//[^\n]*", " ", text, flags=re.S)


def _sources() -> list[Path]:
    """The panel's own C files; the managed components are not its own."""
    tops = (MAIN, PANEL / "components")
    files = [p for top in tops for p in top.rglob("*.[ch]")]
    assert len(files) > 100
    return files


def test_no_volatile_flag():
    """`volatile` orders nothing between two tasks."""
    bad = [p.name for p in _sources() if re.search(r"\bvolatile\b", _code(p))]
    assert bad == []


def test_flags_read_by_another_task_are_atomic():
    """One flash writer at a time, the IOmcu's minor, the last loss notice."""
    header = _code(MAIN / "panel.h")
    for name in ("s_artbusy", "s_far_minor", "s_pump_notice", "s_pumps",
                 "s_outputs_lost", "s_supply_port_on"):
        assert re.search(rf"extern\s+atomic_\w+\s+{name}\s*;", header), name


def test_touch_producer_stays_in_the_control_task():
    """`s_tq_tx` is a plain struct: only the control task's files name it."""
    users = {p.name for p in _sources() if "s_tq_tx" in _code(p)}
    assert users == {"main.c", "panel.h", "panel_arm.c", "panel_control.c",
                     "panel_supply.c"}
