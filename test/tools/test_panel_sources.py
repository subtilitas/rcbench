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


def _function(path: Path, name: str) -> str:
    """The body of a function, from its head to the closing brace in column 0."""
    m = re.search(rf"^[\w *]+\b{name}\([^)]*\)\s*\{{(.*?)^\}}",
                  _code(path), flags=re.S | re.M)
    assert m, name
    return m.group(1)


def test_the_imu_config_carries_the_binds_kept_so_far():
    """cfg_from_settings() fills bind_seq with the count SETUP has kept.

    The controller leaves the address of a bind that ended before the
    frame kept it; without the count every settings read would override
    that address.  The frame keeps the count a published view reports.
    """
    path = MAIN / "panel_imu.c"
    assert re.search(r"\bout->bind_seq\s*=\s*s_kept_seq\s*;",
                     _function(path, "cfg_from_settings"))
    publish = _function(path, "panel_imu_blec_publish")
    assert re.search(r"\bs_next\.bind_seq\s*=\s*s_ctl\.bind_seq\s*;", publish)
    assert re.search(r"if\s*\(s_seen\.bind_seq\s*!=\s*s_kept_seq\)\s*\{\s*"
                     r"s_kept_seq\s*=\s*s_seen\.bind_seq\s*;", _code(path))


def test_each_card_job_goes_out_with_its_mount():
    """A card job carries the mount its answer is judged by.

    The files of a programmer go to the card in the slot now,
    storage_mount_count(); the KST record goes to the card its model's
    record came from, loaded_mount, so that a card swapped in since keeps
    its own record until the next look reads it.
    """
    path = MAIN / "panel_render.c"
    want = {
        "kst_ui_service": {"s_kst_card": "storage_mount_count()",
                           "s_kst_record": "loaded_mount"},
        "hitec_ui_service": {"s_hitec_card": "storage_mount_count()",
                             "s_hitec_record": "storage_mount_count()"},
        "esc_ui_service": {"s_esc_card": "storage_mount_count()"},
        "yge_ui_service": {"s_yge_card": "storage_mount_count()"},
    }
    sent = {}
    for name in want:
        sent[name] = dict(re.findall(
            r"\bcard_job_send\(&(\w+),\s*([^;]*?)\)\s*;",
            _function(path, name)))
    assert sent == want
    # No job leaves from anywhere else in the file.
    every = re.findall(r"\bcard_job_send\(", _code(path))
    assert len(every) == sum(len(v) for v in want.values())
