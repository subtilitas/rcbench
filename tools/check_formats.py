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

The nodes' own screens follow in place: the sources tools/render_node.py
and tools/render_rnode.py build from firmware/node/main, with a text of
node_text.def or a round face's that is a format (`ns_text(lang, ID)`,
`nss_text(ID, lang)` or `nb_tx(lang, ID)` as the format argument of
snprintf()) replaced by its English literal.

Not covered: firmware/node/main/board/node_ws185.c, node_ws169.c and the other
sources of a node that need ESP-IDF, which hold no format of the table, and
firmware/panel/main/, which needs ESP-IDF to compile.  Its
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

import module_sources
import textdb

ROOT = Path(__file__).resolve().parent.parent
SHARED = ROOT / "shared"
PROTOCOLS = ROOT / "protocols"
THIRD_PARTY = ROOT / "third_party"
DEF = SHARED / "text" / "include" / "ui_text.def"
NODE_DEF = SHARED / "text" / "include" / "node_text.def"
NODE_DIR = "firmware/node/main/"
UI_TEXT_H = SHARED / "ui" / "include" / "frame" / "ui_text.h"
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


def english(macro: str) -> list[tuple[str, str]]:
    """Reads the English column of one kind of entry of the text table.

    Args:
        macro: The entry macro, such as UI_TEXT.

    Returns:
        (ID, English) per entry, adjacent literals on one line.
    """
    return [(t.key, " ".join(t.en_src)) for t in textdb.read_table(DEF)
            if t.macro == macro]


def literals_from_def() -> str:
    """Writes the screens' strings as macros of their English.

    Returns:
        A header with `#define TXS_<ID> "<English>"` for every UI_TEXT entry.
    """
    out = ["#pragma once"]
    for ident, en in english("UI_TEXT"):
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
           for ident, en in english("UI_SERVO_TEXT")]
    if not out:
        sys.exit("no UI_SERVO_TEXT entries in %s" % DEF)
    return "\n".join(out) + "\n"


def literals_from_dial() -> str:
    """Writes the Dial faces' words as macros of their English.

    Returns:
        `#define DFS_<ID> <English>` for every UI_DIAL_TEXT entry.
    """
    out = ["#define DFS_%s %s" % (ident, en)
           for ident, en in english("UI_DIAL_TEXT")]
    if not out:
        sys.exit("no UI_DIAL_TEXT entries in %s" % DEF)
    return "\n".join(out) + "\n"


def node_literals(src: str, english_of: dict[str, str]) -> str:
    """Puts the English of a node's text where snprintf() takes its format.

    Args:
        src: A C source of firmware/node/main.
        english_of: The English literals by ID.

    Returns:
        The source with each `ns_text(lang, ID)`, `nb_tx(lang, ID)` or
        `nss_text(ID, lang)` that is snprintf()'s format replaced by its
        literals.
    """
    call = re.compile(r"(snprintf\(\s*[^,;()]+,\s*[^,;()]+(?:\[[^\]]*\])?,\s*)"
                      r"(?:(?:ns_text|nb_tx)\([^,;()]+,([^,;()]+)\)"
                      r"|nss_text\(([^,;()]+),[^,;()]+\))")
    # `ID` or `test ? ID : ID`; another expression stays, and with it the
    # compiler's warning.
    return call.sub(lambda m: m[1] + "(" + re.sub(
        r"\w+", lambda w: english_of.get(w[0], w[0]), m[2] or m[3]) + ")"
        if set(re.findall(r"\w+", m[2] or m[3])) & set(english_of)
        else m[0], src)


def node_failures(cc: str, td: Path) -> tuple[int, list[str]]:
    """Compiles the nodes' screens with literal formats.

    Args:
        cc: The compiler.
        td: A folder for the changed sources.

    Returns:
        (the files compiled, the compiler's output per failure).
    """
    import render_node
    import render_rnode
    texts = {t.key: " ".join(t.en_src) for t in textdb.read_table(NODE_DEF)}
    if not texts:
        sys.exit("no entries in %s" % NODE_DEF)
    texts.update(english("UI_DIAL_TEXT"))
    out, done = [], {}
    for tool in (render_node, render_rnode):
        includes = [a for d in tool.INCLUDES for a in ("-I", str(ROOT / d))]
        for name in tool.SOURCES:
            if name.startswith(NODE_DIR) and name not in done:
                done[name] = includes
    for name, includes in done.items():
        copy = td / Path(name).name
        copy.write_text(node_literals(
            (ROOT / name).read_text(encoding="utf-8"), texts),
            encoding="utf-8")
        run = subprocess.run(
            [cc, *FLAGS, "-D_GNU_SOURCE", *includes, str(copy)],
            capture_output=True, text=True)
        said = (run.stdout + run.stderr).strip()
        if run.returncode != 0 or "warning:" in said:
            out.append(said.replace(str(td) + os.sep, NODE_DIR))
    return len(done), out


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
            for sub in module_sources.header_dirs(
                    d.relative_to(tree).as_posix(), tree):
                includes += ["-I", str(tree / sub)]
        # The private headers of a module with subfolders, for its sources
        # there.  They come last: a source's own folder is read first.
        for d in sorted(tree.glob("*/")):
            for sub in module_sources.private_dirs(d.name, tree):
                includes += ["-I", str(tree / sub)]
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
        nodes, bad = node_failures(cc, Path(td))
        for out in bad:
            failed = True
            print(out)
        if failed:
            print("\na format string does not match its call", file=sys.stderr)
            return 1
        print("%d files: every format matches its arguments"
              % (len(sources) + nodes))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
