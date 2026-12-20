"""check_ram.py: the SRAM margin of the IOmcu images.

SPDX-License-Identifier: MIT
"""

import check_ram as cr

# The symbols of an image whose rings sit at the top: code and data to
# 0x20057d80, .bss to 0x20068220, the ring zone 0x2006c000 to 0x20080000.
RINGS = {
    "__data_end__": 0x20057D80,
    "__end__": 0x20068220,
    "__HeapLimit": 0x2006C000,
    "__ring_zone_start__": 0x2006C000,
    "__ring_zone_end__": 0x20080000,
}
# An image with no ring zone: the heap runs to the end of the SRAM.
PLAIN = {
    "__data_end__": 0x20050C6C,
    "__end__": 0x2006B3BC,
    "__HeapLimit": 0x20080000,
}


def test_the_figures_add_up_to_the_sram():
    """Code and data, .bss, margin and rings are the 512KiB."""
    for sym in (RINGS, PLAIN):
        fig = cr.figures(sym, 1024)
        assert fig["total"] == cr.SRAM_BYTES
        assert (fig["image"] + fig["bss"] + fig["margin"] + fig["rings"]
                == cr.SRAM_BYTES)


def test_the_margin_is_the_gap_to_the_heap_limit():
    """The margin runs from the end of .bss to the ring zone."""
    fig = cr.figures(RINGS, 1024)
    assert fig["margin"] == 0x2006C000 - 0x20068220 == 15840
    assert fig["rings"] == 80 * 1024
    assert fig["step"] == 1023
    assert cr.figures(PLAIN, 16384)["rings"] == 0


def test_a_missing_symbol_is_a_failure():
    """An ELF without the linker's symbols is not read as passing."""
    assert cr.figures({"__end__": 1}, 4) is None
    assert cr.failures("x.elf", None, 4096)


def test_a_margin_under_the_floor_fails():
    """4095 bytes fail and 4096 pass, in any image."""
    sym = dict(PLAIN, __end__=0x20080000 - 4095)
    assert cr.failures("rcbench-iomcu.elf", cr.figures(sym, 4), 4096)
    sym = dict(PLAIN, __end__=0x20080000 - 4096)
    assert not cr.failures("rcbench-iomcu.elf", cr.figures(sym, 4), 4096)


def test_a_step_counts_only_for_the_images_without_one():
    """A 15,840-byte margin passes with a 1,023-byte step, not a 32KiB one."""
    name = "rcbench-iomcu-rsn9.elf"
    assert not cr.failures(name, cr.figures(RINGS, 1024), 4096)
    big = cr.figures(RINGS, 32768)
    found = cr.failures(name, big, 4096)
    assert len(found) == 1 and "32768" in found[0]
    # The module's image keeps the tone ring in .bss and is not held to it.
    assert not cr.failures("rcbench-iomcu.elf", big, 4096)


def test_the_sum_must_be_the_sram():
    """Symbols that do not cover the 512KiB are reported."""
    sym = dict(RINGS, __ring_zone_end__=0x20070000)
    assert any("add up" in f
               for f in cr.failures("x.elf", cr.figures(sym, 4), 4096))
