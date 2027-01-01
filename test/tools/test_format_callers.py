"""One caller only reaches the routine that erases the SD card.

storage_format() (firmware/panel/components/storage) erases the card in the
slot.  cardjob calls it for the screen FORMAT CARD, from panel_fmt.c, and the
parts it is made of stay inside the component.

SPDX-License-Identifier: MIT
"""

import pathlib
import re

ROOT = pathlib.Path(__file__).resolve().parents[2]
STORAGE = "firmware/panel/components/storage/"
SOURCES = ("firmware/panel/main", "firmware/panel/components", "shared",
           "web/panel-sim")


def callers(name):
    """The C files that name a function, its own header left out.

    Args:
        name: The function.

    Returns:
        The files' paths from the repository's root, sorted.
    """
    word = re.compile(rf"\b{name}\s*\(")
    comment = re.compile(r"/\*.*?\*/|//[^\n]*", re.S)
    found = []
    for folder in SOURCES:
        for path in (ROOT / folder).rglob("*.[ch]"):
            text = comment.sub("", path.read_text(encoding="utf-8"))
            if word.search(text):
                found.append(path.relative_to(ROOT).as_posix())
    return sorted(found)


def test_only_the_format_card_screens_job_erases_the_card():
    """panel_fmt.c is the one file outside the component."""
    outside = [p for p in callers("storage_format")
               if not p.startswith(STORAGE)]
    assert outside == ["firmware/panel/main/panel_fmt.c"]


def test_the_parts_of_the_format_stay_inside_the_component():
    """No other file writes sectors or makes a volume."""
    for name in ("storage_format_begin", "storage_format_end",
                 "storage_mkfs_clear", "storage_mkfs_run", "f_mkfs",
                 "f_fdisk", "sdmmc_write_sectors", "sdmmc_erase_sectors",
                 "sdmmc_full_erase", "esp_vfs_fat_sdcard_format",
                 "esp_vfs_fat_sdcard_format_cfg"):
        assert all(p.startswith(STORAGE) for p in callers(name)), name


def test_the_gate_asks_every_job_of_the_panel():
    """A panel_*_busy() of the panel's headers is one reason more.

    panel_fw_busy() is a part of panel_update_busy().
    """
    main = ROOT / "firmware/panel/main"
    jobs = {name for path in main.glob("*.h") for name in re.findall(
        r"^bool (panel_\w+_busy)\(void\);", path.read_text("utf-8"), re.M)}
    text = (main / "panel_fmt.c").read_text("utf-8")
    assert "panel_update_busy" in jobs
    assert {name for name in jobs if f"{name}()" not in text} == {
        "panel_fw_busy"}


def test_a_mount_never_formats():
    """ESP-IDF's mount is told not to format a card that does not mount."""
    text = (ROOT / STORAGE / "storage.c").read_text(encoding="utf-8")
    assert text.count("format_if_mount_failed") == 1
    assert ".format_if_mount_failed = false" in text
