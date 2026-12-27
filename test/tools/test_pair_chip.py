"""The band's word for the servo node goes to the band alone.

One word hides another: NODE RAIL ON stands over a card that waits.  A state
is read from bench_pair_waits() or bench_pair_quiet().

SPDX-License-Identifier: MIT
"""

import pathlib
import re

ROOT = pathlib.Path(__file__).resolve().parents[2]
#: The files that may name the word: its maker, its way to the band, the band.
MAY = {"shared/safety/bench_pair.c", "shared/safety/include/bench_pair.h",
       "firmware/panel/main/panel_pair.c", "firmware/panel/main/panel_pair.h",
       "shared/ui/frame/ui_band.c", "shared/ui/include/frame/ui_screen.h"}
WORD = re.compile(r"\bPAIR_CHIP_\w+|\bUI_NODE_\w+|\bbench_pair_chip\(")


def test_no_state_is_read_from_the_word():
    """Only the band compares it; the frame task hands it to the band."""
    calls = []
    for part in ("shared", "firmware/panel"):
        for path in (ROOT / part).rglob("*.[ch]"):
            name = path.relative_to(ROOT).as_posix()
            if name in MAY:
                continue
            text = path.read_text(encoding="utf-8")
            if "UI_NODE_" not in text and "pair_chip" not in text.lower():
                continue
            assert not WORD.search(text), name
            calls += [(name, line.strip()) for line in text.splitlines()
                      if "panel_pair_chip()" in line]
    assert calls == [("firmware/panel/main/panel_frame.c",
                      ".node        = panel_pair_chip(),")]
