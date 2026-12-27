# SPDX-License-Identifier: MIT
"""What the panel's sources owe each other (firmware/panel), read as text.

No host test compiles this code: a command nobody sends, an allocation nobody
checks and a protocol minor written as a number are found here.
"""

import re
from pathlib import Path

MAIN = Path(__file__).resolve().parents[2] / "firmware" / "panel" / "main"


def _code(path: Path) -> str:
    """A file's code without its comments."""
    text = path.read_text(encoding="utf-8")
    return re.sub(r"/\*.*?\*/|//[^\n]*", " ", text, flags=re.S)


def test_every_command_kind_has_a_sender():
    """A PANEL_CMD_ kind that no screen queues is handled for nothing."""
    enum = re.search(r"typedef enum \{([^}]*)\} panel_cmd_kind_t;",
                     _code(MAIN / "panel_cmd.h"))
    assert enum
    kinds = set(re.findall(r"PANEL_CMD_\w+", enum.group(1)))
    assert len(kinds) >= 6
    sent = set()
    for path in MAIN.rglob("*.c"):
        sent |= set(re.findall(r"\.kind\s*=\s*(PANEL_CMD_\w+)", _code(path)))
    assert kinds - sent == set()


def test_every_allocation_of_the_start_is_checked():
    """app_main() goes on only with every queue, lock and buffer it made."""
    code = _code(MAIN / "main.c")
    made = set(re.findall(r"\b(s_\w+)\s*=\s*(?:xQueueCreate|"
                          r"xSemaphoreCreateMutex|heap_caps_malloc)\s*\(",
                          code))
    assert {"s_cmd_q", "s_snap_lock", "s_drawpub"} <= made
    checks = " ".join(re.findall(r"ESP_ERROR_CHECK\(\((.*?)ESP_ERR_NO_MEM\)",
                                 code, flags=re.S))
    missing = {n for n in made
               if not re.search(rf"\b{n}\s*!=\s*NULL", checks)}
    assert missing == set()


def test_a_protocol_minor_has_a_name():
    """The IOmcu's minor is compared with a LINK_MINOR_, never a number."""
    bad = [p.name for p in MAIN.rglob("*.[ch]")
           if re.search(r"PROTOCOL_MINOR\]\s*(?:>=|<=|<|>|==)\s*\d", _code(p))]
    assert bad == []
