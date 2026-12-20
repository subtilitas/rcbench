#!/usr/bin/env python3
"""Hold the IOmcu images' SRAM margin above a floor.

The IOmcu runs from SRAM (copy_to_ram): the code, the read-only data, the
initialised data and the zero-initialised data of the image share the 512KiB
at 0x20000000, and each core's stack has a 4KiB region of its own beside
them.  The linker places the DMA (direct memory access) rings of the rsn and
rsn9 images at the top of the 512KiB (firmware/iomcu/ld/) and ends the heap
below them.  The margin is the gap from the end of .bss (`__end__`) to the
heap limit (`__HeapLimit`): the bytes the image can still grow by before
the link fails.  The firmware allocates nothing from the heap.

    tools/check_ram.py [BUILD|ELF ...]        print each image's SRAM figures
    tools/check_ram.py --check [BUILD|ELF ...] and exit 1 on a failure

A BUILD is an IOmcu build directory: every rcbench-iomcu*.elf in it is read,
the logic analyser image (`-la.elf`) included.  An ELF is read as it is.
Without an argument the build directory firmware/iomcu/build is read.

The linker starts .bss on a multiple of the largest alignment among its
objects.  A ring the DMA wraps on its size is aligned to it, so growing the
code by 1 byte can move .bss up by that alignment less 1: the "step".  An
image of the rsn and rsn9 boards keeps its rings outside .bss, and its step
is the 1024 bytes of the UART ring.

It fails on

- an image whose margin is under MIN_MARGIN (4096) bytes, or `--min-margin`;
- an image of NO_STEP, whose margin less its step is under that floor: a
  ring back in .bss shows as a step of 16KiB or 32KiB;
- an image without the symbols the figures need.

SPDX-License-Identifier: MIT
"""

import argparse
import sys
from pathlib import Path

from stack_elf import Elf

ROOT = Path(__file__).resolve().parent.parent
IOMCU_BUILD = ROOT / "firmware" / "iomcu" / "build"

# The margin below which an image fails: the bytes between the end of .bss
# and the heap limit.  A change of one function moves an -O3 image by
# several hundred bytes, and a change that adds a module by several
# thousand.
MIN_MARGIN = 4096

# The start of SRAM, and the 512KiB that the linker's RAM region holds.
SRAM_ORIGIN = 0x20000000
SRAM_BYTES = 512 * 1024

# The images that keep their rings outside .bss, by file name: the margin
# less the step must hold the floor as well.  The images of boards 1 and 2
# keep the tone capture's 16KiB ring and the receiver line's rings in .bss.
NO_STEP = ("rcbench-iomcu-rsn.elf", "rcbench-iomcu-rsn9.elf",
           "rcbench-iomcu-rsn9-console.elf")

# The symbols the figures are read from.
NEEDED = ("__data_end__", "__end__", "__HeapLimit")


def symbols_of(elf: Elf) -> dict:
    """The address of each symbol of @p elf, by name.

    Args:
        elf: The image.

    Returns:
        A dict from symbol name to address.
    """
    return {s[3]: s[0] for s in elf.symbols if s[3]}


def bss_align(elf: Elf) -> int:
    """The alignment of the .bss section of @p elf, in bytes.

    Args:
        elf: The image.

    Returns:
        The section's alignment; 1 when the image has no .bss.
    """
    return max((a for n, _, _, a in elf.section_table if n == ".bss"),
               default=1)


def figures(sym: dict, align: int) -> dict | None:
    """The SRAM figures of an image, in bytes.

    Args:
        sym: The image's symbols, from symbols_of().
        align: The alignment of the image's .bss, from bss_align().

    Returns:
        A dict with `image` (code, read-only data and initialised data,
        from 0x20000000 with the vector table), `bss` (from the end of the
        initialised data to the end of .bss, the alignment gap included),
        `rings` (the DMA rings at the top, 0 when the image has none),
        `margin` (the end of .bss to the heap limit), `step` (the largest
        move of .bss that 1 byte more of code can cause, `align` less 1) and
        `total` (the sum, 512KiB); None when a symbol of NEEDED is missing.
    """
    if any(n not in sym for n in NEEDED):
        return None
    rings = 0
    if "__ring_zone_start__" in sym and "__ring_zone_end__" in sym:
        rings = sym["__ring_zone_end__"] - sym["__ring_zone_start__"]
    top = sym["__HeapLimit"] + rings
    return {
        "image": sym["__data_end__"] - SRAM_ORIGIN,
        "bss": sym["__end__"] - sym["__data_end__"],
        "margin": sym["__HeapLimit"] - sym["__end__"],
        "rings": rings,
        "step": max(align - 1, 0),
        "total": top - SRAM_ORIGIN,
    }


def failures(name: str, fig: dict | None, min_margin: int) -> list:
    """The failures of one image.

    Args:
        name: The image's file name.
        fig: The image's figures, or None.
        min_margin: The smallest margin that passes, in bytes.

    Returns:
        A list of messages, empty when the image passes.
    """
    if fig is None:
        return [f"{name}: no {', '.join(NEEDED)} symbol: not an IOmcu "
                f"image of the pico-sdk linker script"]
    out = []
    if fig["total"] != SRAM_BYTES:
        out.append(f"{name}: the figures add up to {fig['total']} bytes, "
                   f"not the {SRAM_BYTES} of the SRAM")
    if fig["margin"] < min_margin:
        out.append(f"{name}: RAM margin {fig['margin']} bytes is under "
                   f"{min_margin}; .data and .bss end {fig['margin']} bytes "
                   f"below the heap limit")
    elif name in NO_STEP and fig["margin"] - fig["step"] < min_margin:
        out.append(f"{name}: RAM margin {fig['margin']} bytes less a step "
                   f"of {fig['step']} bytes of .bss alignment is under "
                   f"{min_margin}: an object aligned to {fig['step'] + 1} "
                   f"bytes sits in .bss; the DMA rings belong in "
                   f"firmware/iomcu/ld/")
    return out


def elves(args: list) -> list:
    """The ELF files a command line names.

    Args:
        args: Build directories and ELF files; empty for the default build.

    Returns:
        The paths, in the order given, a directory's files sorted.
    """
    out = []
    for a in args or [str(IOMCU_BUILD)]:
        p = Path(a)
        if p.is_dir():
            found = sorted(p.glob("rcbench-iomcu*.elf"))
            if not found:
                sys.exit(f"check_ram: no rcbench-iomcu*.elf in {p}")
            out += found
        elif p.is_file():
            out.append(p)
        else:
            sys.exit(f"check_ram: {p} not found")
    return out


def main(argv: list) -> int:
    """Print the figures of each image and fail on a margin under the floor.

    Args:
        argv: The command line, without the program name.

    Returns:
        1 when --check is given and an image fails, else 0.
    """
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("images", nargs="*", help="build directories or ELFs")
    ap.add_argument("--check", action="store_true",
                    help="exit 1 when an image fails")
    ap.add_argument("--min-margin", type=int, default=MIN_MARGIN,
                    help=f"smallest passing margin in bytes ({MIN_MARGIN})")
    args = ap.parse_args(argv)

    fails = []
    print(f"{'image':<40} {'code+data':>10} {'bss':>8} {'rings':>7} "
          f"{'margin':>8} {'step':>6}")
    for path in elves(args.images):
        elf = Elf(path)
        fig = figures(symbols_of(elf), bss_align(elf))
        if fig is not None:
            print(f"{path.name:<40} {fig['image']:>10} {fig['bss']:>8} "
                  f"{fig['rings']:>7} {fig['margin']:>8} {fig['step']:>6}")
        fails += failures(path.name, fig, args.min_margin)
    for f in fails:
        print("FAIL " + f)
    print(f"{len(fails)} failure(s)")
    return 1 if fails and args.check else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
