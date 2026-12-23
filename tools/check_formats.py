#!/usr/bin/env python3
"""Hold every translated format string to the call that formats it.

A format from the string tables reaches snprintf() through a lookup --
`TR(ID)` on the screens, `S(ID)` in the servo report and `LS(ID)` in the
limit run's report -- so the compiler's -Wformat never sees it.
`test_text` holds each translation to its English; this holds the English
to the call site.

It compiles every C file of `shared/` once more with the lookups replaced by
the English literals, generated here from the screens', the servo test's
and the Dial faces' entries of `shared/text/include/ui_text.def`, under
-Wformat=2
-Wformat-nonliteral, and fails on any warning.  A format that is still not
a literal after that is a warning too, so a new lookup that bypasses the
tables cannot slip past.

    tools/check_formats.py

shared/fwupdate/fw_sign.c includes the Mbed TLS headers.  They are read
from the release source tree RCBENCH_MBEDTLS_DIR names, else from the one a
host build fetched under test/host/build*/_deps/mbedtls-src.  Without
either, a file that includes them is skipped with a line that says so.

Not covered: firmware/panel/main/, which needs ESP-IDF to compile.  Its
translated formats are ALERT_FW_UPDATED, ALERT_FW_ROLLED_BACK and
ALERT_FW_UNCONFIRMED in main.c; ALERT_SUPPLY_TRIP and ALERT_PDMINI_SAG in
panel_supply.c; ALERT_SENSE_SAME_ADDR, ALERT_SENSE_PINS, ALERT_SENSE_SILENT,
ALERT_SENSE_SILENT_FOUND, ALERT_SENSE_WRONG, ALERT_SENSE_I3221_CLIPPED,
ALERT_TONE_PIN and ALERT_TONE_BUSY in panel_services.c; CU_WHY_REFUSED,
ALERT_CU_FAILED and ALERT_CU_DONE in panel_update.c; and DEV_FAIL_OTHER,
ALERT_DEV_DONE, ALERT_DEV_FAILED and ALERT_DEV_UNKNOWN in panel_devupd.c.

SPDX-License-Identifier: MIT
"""

from __future__ import annotations

import os
import re
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
SHARED = ROOT / "shared"
PROTOCOLS = ROOT / "protocols"
THIRD_PARTY = ROOT / "third_party"
DEF = SHARED / "text" / "include" / "ui_text.def"
UI_TEXT_H = SHARED / "ui" / "include" / "ui_text.h"
# The files that look the servo test's words up, each with its macro: the
# automatic test's report, the limit run's and AUTO end points'.
LOOKUPS = ((SHARED / "servo" / "servo_report.c", "S"),
           (SHARED / "servo" / "servo_limrun_report.c", "LS"),
           (SHARED / "servo" / "servo_rudder_auto_report.c", "LS"))
# The Dial's faces look their formats up with DF(ID) (UI_DIAL_TEXT).
DIAL_LOOKUP = SHARED / "dial" / "dial_scene.c"
DIAL_MACRO = "#define DF(id) dial_text(l, (id))"

FLAGS = ["-std=c11", "-fsyntax-only", "-Wformat=2", "-Wformat-nonliteral",
         "-Wformat-signedness"]

STRING = r'"(?:[^"\\]|\\.)*"'


def english(macro: str, first: str) -> list[tuple[str, str]]:
    """Reads the English column of one kind of entry of the text table.

    Args:
        macro: The entry macro, such as UI_TEXT.
        first: A pattern for the columns between the ID and the English,
            "" for none.

    Returns:
        (ID, English) per entry, adjacent literals on one line.
    """
    pat = re.compile(r"^%s\((\w+),%s\s*((?:%s\s*)+)," % (macro, first, STRING),
                     re.M)
    return [(ident, " ".join(x.strip() for x in lits.strip().split("\n")))
            for ident, lits in pat.findall(DEF.read_text(encoding="utf-8"))]


def literals_from_def() -> str:
    """Writes the screens' strings as macros of their English.

    Returns:
        A header with `#define TXS_<ID> "<English>"` for every UI_TEXT entry.
    """
    out = ["#pragma once"]
    for ident, en in english("UI_TEXT", r"\s*\d+,"):
        out.append("#define TXS_%s %s" % (ident, en))
    if len(out) < 2:
        sys.exit("no UI_TEXT entries in %s" % DEF)
    return "\n".join(out) + "\n"


def literals_from_report() -> str:
    """Writes the servo test's words as macros of their English.

    Returns:
        `#define SVS_<ID> <English>` for every UI_SERVO_TEXT entry, the ID
        without SERVO_STR_.
    """
    out = ["#define SVS_%s %s" % (ident.removeprefix("SERVO_STR_"), en)
           for ident, en in english("UI_SERVO_TEXT", "")]
    if not out:
        sys.exit("no UI_SERVO_TEXT entries in %s" % DEF)
    return "\n".join(out) + "\n"


def literals_from_dial() -> str:
    """Writes the Dial faces' words as macros of their English.

    Returns:
        `#define DFS_<ID> <English>` for every UI_DIAL_TEXT entry.
    """
    out = ["#define DFS_%s %s" % (ident, en)
           for ident, en in english("UI_DIAL_TEXT", "")]
    if not out:
        sys.exit("no UI_DIAL_TEXT entries in %s" % DEF)
    return "\n".join(out) + "\n"


def mbedtls_includes(root: Path, env: dict) -> list[Path]:
    """Find the include folders of an Mbed TLS 4 source tree.

    Args:
        root: The repository.
        env: The environment: RCBENCH_MBEDTLS_DIR names a tree first.

    Returns:
        The tree's include, tf-psa-crypto/include and
        tf-psa-crypto/drivers/builtin/include, or [] when no tree has
        mbedtls/pk.h.
    """
    found = [Path(env["RCBENCH_MBEDTLS_DIR"])] \
        if env.get("RCBENCH_MBEDTLS_DIR") else []
    found += sorted((root / "test" / "host").glob("build*/_deps/mbedtls-src"))
    for d in found:
        crypto = d / "tf-psa-crypto"
        if (crypto / "include" / "mbedtls" / "pk.h").is_file():
            return [d / "include", crypto / "include",
                    crypto / "drivers" / "builtin" / "include"]
    return []


def without_mbedtls(sources: list[Path]) -> tuple[list[Path], list[Path]]:
    """Split the sources by whether they include an Mbed TLS header.

    Args:
        sources: The C files.

    Returns:
        (the files that include none, the files that include one).
    """
    kept, skipped = [], []
    for src in sources:
        text = src.read_text(encoding="utf-8", errors="replace")
        if re.search(r'#\s*include\s*[<"](mbedtls|psa)/', text):
            skipped.append(src)
        else:
            kept.append(src)
    return kept, skipped


def main() -> int:
    """Compile shared/ with literal texts; return the exit status."""
    cc = shutil.which("cc") or shutil.which("gcc")
    if cc is None:
        sys.exit("no C compiler on PATH")
    with tempfile.TemporaryDirectory() as td:
        # A copy of shared/ with the two lookups swapped for literals: a
        # header is found next to the file that includes it first, so the
        # swap has to be in place rather than ahead on the include path.
        tree = Path(td) / "shared"
        shutil.copytree(SHARED, tree)
        header = tree / UI_TEXT_H.relative_to(SHARED)
        text = header.read_text(encoding="utf-8")
        tr = "#define TR(id) ui_tr(TX_##id)"
        if tr not in text:
            sys.exit("TR() is not defined as %r in %s" % (tr, UI_TEXT_H))
        (header.parent / "tx_lit.h").write_text(literals_from_def(),
                                                encoding="utf-8")
        header.write_text(
            text.replace(tr, '#include "tx_lit.h"\n#define TR(id) (TXS_##id)'),
            encoding="utf-8")

        svs = literals_from_report()
        for path, name in LOOKUPS:
            copy = tree / path.relative_to(SHARED)
            body = copy.read_text(encoding="utf-8")
            macro = ("#define %s(id) servo_str_in(c->text, SERVO_STR_##id)"
                     % name)
            if macro not in body:
                sys.exit("%s() is not defined as %r in %s"
                         % (name, macro, path))
            copy.write_text(body.replace(
                macro, svs + "#define %s(id) (SVS_##id)" % name),
                encoding="utf-8")

        copy = tree / DIAL_LOOKUP.relative_to(SHARED)
        body = copy.read_text(encoding="utf-8")
        if DIAL_MACRO not in body:
            sys.exit("DF() is not defined as %r in %s"
                     % (DIAL_MACRO, DIAL_LOOKUP))
        copy.write_text(body.replace(
            DIAL_MACRO, literals_from_dial() + "#define DF(id) (DFS_##id)"),
            encoding="utf-8")

        includes = []
        for d in sorted(tree.glob("*/include")):
            includes += ["-I", str(d)]
        # shared/ui's private headers, for the sources in its subfolders.
        includes += ["-I", str(tree / "ui")]
        # The protocol modules' headers, which shared/ includes: read where
        # they are, since no lookup is swapped in them.
        for d in sorted(PROTOCOLS.glob("*/include")):
            includes += ["-I", str(d)]
        # The vendored libraries' headers (third_party/), as system
        # headers: their own warnings are not this check's.
        for d in sorted(THIRD_PARTY.glob("*/")):
            includes += ["-isystem", str(d)]
        sources = sorted(p for p in tree.rglob("*.c")
                         if not p.name.startswith("gfx_font"))
        mbed = mbedtls_includes(ROOT, os.environ)
        for d in mbed:
            includes += ["-isystem", str(d)]
        if not mbed:
            sources, skipped = without_mbedtls(sources)
            for src in skipped:
                print("skipped %s: no Mbed TLS headers found"
                      % str(src).replace(str(tree), "shared"))
        failed = False
        for src in sources:
            run = subprocess.run([cc, *FLAGS, *includes, str(src)],
                                 capture_output=True, text=True)
            out = (run.stdout + run.stderr).strip()
            if run.returncode != 0 or "warning:" in out:
                failed = True
                print(out.replace(str(tree), "shared"))
        if failed:
            print("\na format string does not match its call", file=sys.stderr)
            return 1
        print("%d files: every format matches its arguments" % len(sources))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
