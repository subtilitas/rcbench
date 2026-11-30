#!/usr/bin/env python3
"""Write the printer files the firmware carries as a C table, or check it.

The panel carries the text of each built-in printer file in flash and
reads it at boot with the same prn_parse() it uses for a card file, so the
firmware has one reader.  The table is protocols/prnengine/prn_builtin_gen.c
(prn_builtin.h); its texts are the files of BUILTIN in protocols/printers/,
byte for byte, each read by tools/printer_files.py first.

    tools/gen_printer_builtin.py            write the table
    tools/gen_printer_builtin.py --check    exit 1 when the table differs
                                            from the files, or a file is
                                            refused

SPDX-License-Identifier: MIT
"""

from __future__ import annotations

import argparse
import pathlib
import sys

import printer_files

REPO = pathlib.Path(__file__).resolve().parent.parent
PRINTERS = REPO / "protocols" / "printers"
OUT = REPO / "protocols" / "prnengine" / "prn_builtin_gen.c"

# The files the firmware carries, in table order.
BUILTIN = ("supvan-t50m-pro.prn",)

# Bytes a C string line holds before it is cut: with its escapes and
# indent a source line stays under 100 characters.
CHUNK = 76


def c_string(data: bytes) -> list[str]:
    """Write bytes as C string literal lines.

    Args:
        data: the file's bytes, 0x09, 0x0A, 0x0D and 0x20 to 0x7E only.

    Returns:
        The literal lines, each cut after a line end or CHUNK bytes.
    """
    out: list[str] = []
    cur = ""
    n = 0
    for b in data:
        if b == 0x0A:
            cur += "\\n"
        elif b == 0x0D:
            cur += "\\r"
        elif b == 0x09:
            cur += "\\t"
        elif b in (0x22, 0x5C):
            cur += "\\" + chr(b)
        elif b == 0x3F:
            # "??" would start a trigraph: the question mark goes escaped.
            cur += "\\?"
        else:
            cur += chr(b)
        n += 1
        if b == 0x0A or n >= CHUNK:
            out.append(f'    "{cur}"')
            cur = ""
            n = 0
    if cur:
        out.append(f'    "{cur}"')
    return out


def render(files: list[tuple[str, bytes]]) -> str:
    """The C table for the files.

    Args:
        files: (file name, bytes) in table order.

    Returns:
        The text of prn_builtin_gen.c.
    """
    lines = [
        "/**",
        " * @file",
        " * @brief The printer files the firmware carries (prn_builtin.h),",
        " *        written by tools/gen_printer_builtin.py from",
        " *        protocols/printers/.  Do not edit: CI runs the tool with",
        " *        --check.",
        " *",
        " * SPDX-License-Identifier: MIT",
        " */",
        '#include "prn_builtin.h"',
        "",
    ]
    names = []
    for i, (name, data) in enumerate(files):
        var = f"k_file{i}"
        names.append((name, var, len(data)))
        lines.append(f"/** @brief {name}, {len(data)}B. */")
        lines.append(f"static const char {var}[] =")
        body = c_string(data)
        body[-1] += ";"
        lines.extend(body)
        lines.append("")
    lines.append("const prn_builtin_t prn_builtin[] = {")
    for name, var, n in names:
        lines.append(f'    {{ "{name}", {var}, {n}u }},')
    lines.append("};")
    lines.append("")
    lines.append(f"const unsigned prn_builtin_n = {len(names)}u;")
    return "\n".join(lines) + "\n"


def problems(files: list[tuple[str, bytes]]) -> list[str]:
    """Refusals of the reader for the files.

    Args:
        files: (file name, bytes).

    Returns:
        One line per refused file, empty when all are taken.
    """
    found = []
    for name, data in files:
        spec, code, line = printer_files.parse(data, name)
        if spec is None:
            found.append(f"{name}: E{code:02d} line {line}")
    return found


def main(argv: list[str] | None = None) -> int:
    """Write or check the table.

    Args:
        argv: the arguments, sys.argv[1:] when None.

    Returns:
        0, or 1 on a refused file or, with --check, a table that differs.
    """
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("--check", action="store_true",
                    help="exit 1 when the table differs from the files")
    args = ap.parse_args(argv)
    files = [(n, (PRINTERS / n).read_bytes()) for n in BUILTIN]
    found = problems(files)
    for p in found:
        print(f"gen_printer_builtin: {p}", file=sys.stderr)
    if found:
        return 1
    text = render(files)
    if args.check:
        have = OUT.read_text() if OUT.exists() else ""
        if have != text:
            print(f"gen_printer_builtin: {OUT.relative_to(REPO)} is out of "
                  "date; run tools/gen_printer_builtin.py", file=sys.stderr)
            return 1
        return 0
    OUT.write_text(text)
    return 0


if __name__ == "__main__":
    sys.exit(main())
