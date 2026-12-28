# SPDX-License-Identifier: MIT
"""The node's own code, where an order between two tasks matters."""

import pathlib
import re

REPO = pathlib.Path(__file__).resolve().parents[2]
PWR = REPO / "firmware" / "node" / "main" / "sensor" / "node_pwr.c"


def test_what_goes_out_follows_the_settings_the_last_sample_had():
    """A setting is posted, then s_unread cleared, then a sample applies it.

    A reader of s_unread after the sample sees the setting as known while the
    part still works without it: only `pwr` reads it, before the sample.
    """
    code = re.sub(r"/\*.*?\*/", "", PWR.read_text(encoding="utf-8"),
                  flags=re.S)
    reads = [m.start() for m in re.finditer(r"atomic_load\(&s_unread\)", code)]
    assert len(reads) == 1, "s_unread is read once, by pwr_task()"
    task = code.index("static void pwr_task(")
    sample = code.index("sample_step(now_ms, &s);", task)
    assert task < reads[0] < sample
    held = code.index("atomic_store(&s_held, no);", sample)
    assert held < code.index("psens_gate_win(&s_gate,", sample)
