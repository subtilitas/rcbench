#!/usr/bin/env python3
"""Generate the log viewer's copy of what the panel knows of a plane.

The browser log viewer shows a batch of a plane, `batch_NNN.csv`, as SUMMARY
does on the panel (shared/plane, shared/ui/plane).  The positions, the counts
of a type, the heads of the files, the reasons and every word come from the C
sources, so the viewer and the panel cannot name one of them differently.

    python3 tools/gen_plane_tables.py           # write the files
    python3 tools/gen_plane_tables.py --check   # fail if one differs

- `viewer/src/gen/plane_tables.ts`: the positions (`k_pos`, plane.c) with
  their names, the counts of a type (`k_ask`), the words of the files
  (plane_file.c, plane_batch_file.c), and the reasons (`k_why`,
  plane_batch_why.c) by number;
- `viewer/src/gen/plane_words.ts`: the words of SUMMARY, `WORDS`, from
  shared/text/include/ui_text.def of the tree.  A batch's file comes from a
  panel that has these words, so none is older or newer than its panel's by
  more than the page's own release.

SPDX-License-Identifier: MIT
"""

from __future__ import annotations

import argparse
import re
import sys

import gen_log_presets as base
from c_tables import TableError
from lib.tsdoc import annotate

PLANE = base.ROOT / "shared" / "plane"
PLANE_C = PLANE / "plane.c"
FILE_C = PLANE / "plane_file.c"
BATCH_C = PLANE / "plane_batch_file.c"
WHY_C = base.ROOT / "shared" / "ui" / "plane" / "plane_batch_why.c"
# Where the reasons get their numbers.
CODES = (base.ROOT / "shared" / "ui" / "include" / "servo_run" / "servo_run.h",
         PLANE / "include" / "plane_batch_file.h")
GEN = base.ROOT / "viewer" / "src" / "gen"

# The viewer's key of each word and its id in ui_text.def.
WORDS = (
    ("summary", "PS_SUMMARY"),
    ("allOk", "PS_ALL_OK"), ("allFree", "PS_ALL_FREE"),
    ("someOk", "PS_SOME_OK"), ("someFree", "PS_SOME_FREE"),
    ("nFailed", "PS_N_FAILED"), ("nBind", "PS_N_BIND"),
    ("nOpen", "PS_N_OPEN"), ("nSkipped", "PS_N_SKIPPED"),
    ("batch", "PS_BATCH"),
    ("above", "PS_ABOVE"), ("portAmps", "PS_PORT_AMPS"),
    ("apart", "PS_APART"), ("changed", "PS_CHANGED"),
    ("diff", "PS_DIFF"),
    ("time", "PS_TIME"), ("hold", "PS_HOLD"), ("peak", "PS_PEAK"),
    ("otherServo", "PS_OTHER_SERVO"), ("oldAngles", "PS_OLD_ANGLES"),
    ("noAxis", "PS_NO_AXIS"), ("noAbout", "PS_NO_ABOUT"),
    ("noWay", "PS_NO_WAY"), ("noRest", "PS_NO_REST"),
    ("highRest", "PS_HIGH_REST"), ("noSupply", "PS_NO_SUPPLY"),
    ("xAxis", "PS_X_AXIS"), ("xAbout", "PS_X_ABOUT"),
    ("xWay", "PS_X_WAY"), ("xRest", "PS_X_REST"),
    ("xSupply", "PS_X_SUPPLY"), ("xAlone", "PS_X_ALONE"),
    ("older", "PS_NX_OLDER"),
    ("asked", "PS_ASKED"),
    ("ends", "PS_D_ENDS"), ("bindsAt", "PS_D_BINDS"),
    ("free", "PS_D_FREE"), ("rest", "PS_D_REST"),
    ("restAll", "PS_D_REST_ALL"),
    ("about", "PS_D_ABOUT"), ("line", "PS_D_LINE"),
    ("axis", "PS_D_AXIS"), ("unknown", "PS_D_UNKNOWN"),
    ("ofAbove", "PS_D_ABOVE"), ("ofPort", "PS_D_OF_PORT"),
    ("ofRail", "PS_D_RAIL"),
    ("supply", "PS_D_SUPPLY"), ("run", "PS_D_RUN"),
    ("before", "PS_D_BEFORE"), ("openRun", "PS_OPEN_RUN"),
    ("restore", "PS_RESTORE"),
    ("angle", "RDY_ANGLE"), ("noAngles", "PB_NO_ANGLES"),
    ("travelUsed", "LK_TITLE"), ("travelGood", "LK_GOOD"),
    ("travelLittle", "LK_LITTLE"), ("travelShort", "LK_SHORT"),
    ("changeLever", "PB_LK_CHANGE"), ("orLever", "PB_LK_OR"),
    ("arm", "LK_ARM"), ("horn", "LK_HORN"),
    ("shorter", "LK_SHORTER"), ("longer", "LK_LONGER"),
    ("up", "PL_UP"), ("down", "PL_DOWN"),
    ("left", "PL_LEFT"), ("right", "PL_RIGHT"),
    ("passed", "PB_V_PASSED"), ("failed", "PB_V_FAILED"),
    ("skipped", "PB_V_SKIPPED"), ("open", "PB_V_OPEN"),
    ("freeEnd", "PB_FREE_END"), ("binds", "PB_BINDS"),
    ("noServo", "PB_V_NONE"),
    ("rudder_auto", "LOG_KIND_RUDDR"), ("test", "LOG_KIND_ATEST"),
    ("search", "PB_SEARCH"), ("searchProg", "PB_SEARCH_PROG"),
    ("standard", "PB_PU_STANDARD"), ("narrow_760", "PB_PU_NARROW"),
    ("wide", "PB_PU_WIDE"),
    ("glider", "PL_T_GLIDER"), ("aerobatics", "PL_T_AERO"),
    ("motor", "PL_T_MOTOR"), ("delta", "PL_T_DELTA"),
    ("helicopter", "PL_T_HELI"), ("servos", "PL_T_SERVOS"),
    ("bench", "PL_BENCH"), ("node", "PL_NODE"),
    ("servo", "PL_K_SERVO"), ("port", "PL_PORT"),
    ("kst", "SVH_KST"), ("hitec", "SVH_HITEC"),
    # Why a file is refused, by plane_file_err_t (fault_text(),
    # plane_text.c).
    ("atLine", "PB_F_LINE"), ("OVERSIZED", "PL_F_LARGE"),
    ("NOT_PLANE", "PL_F_NOT"), ("VERSION", "PL_F_NOT"),
    ("TRUNCATED", "PL_F_CUT"), ("CHECKSUM", "PL_F_SUM"),
    ("MALFORMED", "PL_F_CELLS"), ("KEY", "PL_F_KEY"),
    ("TWICE", "PL_F_TWICE"), ("VALUE", "PL_F_VALUE"),
    ("RULE", "PL_F_VALUE"), ("MISSING", "PL_F_MISSING"),
)
# The viewer's name of each number, its header and its macro.
NUMBERS = (
    ("PLANE_FORMAT", "plane_file.h", "PLANE_FORMAT"),
    ("BATCH_FORMAT", "plane_batch_file.h", "PLANE_BATCH_FORMAT"),
    ("PLANE_MAX", "plane_file.h", "PLANE_FILE_MAX"),
    ("BATCH_MAX", "plane_batch_file.h", "PLANE_BATCH_MAX"),
    ("REST_MA", "plane_sum.h", "PLANE_SUM_REST_MA"),
)
# The first lines of the two files, then the heads of their tables.
HEADS = (
    ("PLANE_HEAD", FILE_C, "HEAD"),
    ("BATCH_HEAD", BATCH_C, "HEAD"),
    ("GROUP_COLUMNS", FILE_C, "GROUPS"),
    ("PLANE_COLUMNS", FILE_C, "COLUMNS"),
    ("BATCH_COLUMNS", BATCH_C, "COLUMNS"),
)
# The heads of a batch file's rows, by its format from 1 on.
BATCH_HEADS = ("COLUMNS_1", "COLUMNS_2", "COLUMNS_3", "COLUMNS_4",
               "COLUMNS")
# The words a file spells a number with.
LISTS = (
    ("TYPES", FILE_C, "k_types"), ("ASKS", FILE_C, "k_asks"),
    ("TAILS", FILE_C, "k_tails"), ("TARGETS", FILE_C, "k_targets"),
    ("RUNS", BATCH_C, "k_run"), ("STATES", BATCH_C, "k_state"),
    ("PULSES", BATCH_C, "k_pulses"), ("BOUND", BATCH_C, "k_bound"),
    ("MAKERS", BATCH_C, "k_maker"), ("CENTERS", BATCH_C, "k_center"),
)
# The words of a position's kind and of a pair of it, by plane_kind_t.
KINDS = {
    "AILERON": "AILERONS", "FLAP": "FLAPS", "AIRBRAKE": "AIRBRAKES",
    "ELEVON": "ELEVONS", "VTAIL": "VTAIL", "ELEVATOR": "ELEVATORS",
    "RUDDER": "RUDDERS",
}

#: What each export of plane_tables.ts is, for tools/lib/tsdoc.py.
DOCS = {
    "PLANE_FORMAT": "The newest format of a plane file that the page reads.",
    "BATCH_FORMAT": "The newest format of a batch file that the page reads.",
    "PLANE_MAX": "The most bytes of a plane file the page reads.",
    "BATCH_MAX": "The most bytes of a batch file the page reads.",
    "REST_MA": "The rest current in mA up to which the currents of two runs "
               "are compared.",
    "PLANE_HEAD": "Line 1 of a plane file without the number of the format.",
    "BATCH_HEAD": "Line 1 of a batch file without the number of the format.",
    "GROUP_COLUMNS": "The head of the table of the groups in a plane file.",
    "PLANE_COLUMNS": "The head of the table of the positions in a plane "
                     "file.",
    "BATCH_CELLS": "How many cells a row of a batch file has, from format 1 "
                   "on.",
    "BATCH_COLUMNS": "The head of the rows of a batch file in the newest "
                     "format; an older one has the first cells of it.",
    "TYPES": "The words of the types of a plane, by their number.",
    "ASKS": "The words of the counts a plane asks for, by their number.",
    "TAILS": "The words of the tail forms, by their number.",
    "TARGETS": "The words of the targets a batch runs on, by their number.",
    "RUNS": "The words of the runs a batch row names, by their number.",
    "STATES": "The words of the result of a row, by their number.",
    "PULSES": "The words of the pulse ranges, by their number.",
    "BOUND": "The words of the ends that bind, by their number.",
    "MAKERS": "The words of the makers and servo families, by their number.",
    "CENTERS": "The words of the center a row was set to, by their number.",
    "POSITIONS": "Every position of a plane, in the order of the C table.",
}


def quoted(text: str) -> str:
    """Writes a text as a TypeScript literal, its umlauts as they are."""
    return "'" + text.replace("\\", "\\\\").replace("'", "\\'") + "'"


def pair(words: tuple[str, str]) -> str:
    """Writes a text in both languages."""
    return f"[{quoted(words[0].strip())}, {quoted(words[1].strip())}]"


def macro(path, name: str) -> str:
    """Reads a macro made of string literals and of other macros.

    Args:
        path: The C source.
        name: The macro.

    Returns:
        Its text.

    Raises:
        TableError: No such macro.
    """
    src = path.read_text(encoding="utf-8")
    m = re.search(rf"^#define {name}\b((?:.*\\\n)*.*)$", src, re.M)
    if m is None:
        raise TableError(f"no macro {name} in {path.name}")
    out = []
    for lit, word in re.findall(r'"([^"]*)"|\b([A-Z_0-9]+)\b',
                                m.group(1).split("/*")[0]):
        out.append(macro(path, word) if word else lit)
    return "".join(out)


def number(path, name: str) -> int:
    """Reads a macro that is one number."""
    m = re.search(rf"^#define {name} (\d+)u", path.read_text(encoding="utf-8"),
                  re.M)
    if m is None:
        raise TableError(f"no number {name} in {path.name}")
    return int(m.group(1))


def words_of(path, name: str) -> list[str]:
    """Reads an array of strings.  An empty one stays in the list."""
    return base.strings(base.table(path, name))


def members(name: str) -> list[str]:
    """Reads an enum of plane.h, without its prefix PLANE_ and its count."""
    return [n.removeprefix(name) for n in
            base.enum_names(PLANE / "include" / "plane.h", name)]


def asks() -> list[list[str]]:
    """Reads the range of each count, by type and by plane_ask_t."""
    src = PLANE_C.read_text(encoding="utf-8")
    m = re.search(r"k_ask\[PLANE_TYPE_COUNT\]\[PLANE_ASK_COUNT\] = \{(.*?)"
                  r"\n\};", src, re.S)
    if m is None:
        raise TableError("no k_ask")
    kinds = members("PLANE_ASK_")
    tails = {"PLANE_TAIL_CROSS": "0", "PLANE_TAIL_T": "1",
             "PLANE_TAIL_V": "2"}
    out = []
    for block in re.findall(r"\[PLANE_\w+\] = \{(.*?)\n    \}", m.group(1),
                            re.S):
        row = ["null"] * len(kinds)
        for ask, low, high in re.findall(
                r"\[PLANE_ASK_(\w+)\]\s*=\s*\{\s*(\w+),\s*(\w+),", block):
            low, high = (tails.get(v, v.rstrip("u")) for v in (low, high))
            row[kinds.index(ask)] = f"[{low}, {high}]"
        out.append(row)
    return out


def side_words(name: str, texts) -> tuple[str, str]:
    """What stands behind a kind in a position's name (pl_pos_name()).

    Args:
        name: The plane_name_t, AILERON_OUTER_L.
        texts: base.ui_texts().

    Returns:
        " LEFT OUTER" and its German.
    """
    ids = []
    if name.endswith(("_L", "_R")):
        ids.append("PL_LEFT" if name.endswith("_L") else "PL_RIGHT")
    for which in ("OUTER", "INNER"):
        if f"_{which}_" in name:
            ids.append(f"PL_{which}")
    if re.search(r"_\d$", name):
        return (f" {name[-1]}",) * 2
    return tuple("".join(f" {texts[i][lang]}" for i in ids)
                 for lang in (0, 1))


def positions(texts) -> list[str]:
    """Writes the positions, by plane_key_t."""
    keys = [k for k, _ in base.table(PLANE_C, "k_pos")]
    ask_names = members("PLANE_ASK_")
    tail = {"PLANE_TAIL_V": "2"}
    out = []
    for _, row in base.table(PLANE_C, "k_pos"):
        text, kind, ask, nth, side, partner, one, many = (v[1] for _, v in row)
        kind = kind.removeprefix("PLANE_KIND_")
        word = texts[f"PL_K_{kind}"]
        named = []
        for name in (one, many):
            behind = side_words(name.removeprefix("PLANE_NAME_"), texts)
            named.append(pair((word[0] + behind[0], word[1] + behind[1])))
        both = "null"
        if kind in KINDS:
            group = texts.get(f"PL_G_{KINDS[kind]}", word)
            which = [w for w in ("OUTER", "INNER") if f"_{w}_" in many]
            more = tuple(
                g + "".join(f" {texts[f'PL_{w}'][i]}" for w in which)
                for i, g in enumerate(group))
            both = f"[{pair(group)}, {pair(more)}]"
        mate = keys.index(partner) if partner in keys else -1
        group = (KINDS[kind].lower() if kind in KINDS
                 else text if kind == "SERVO" else "")
        out.append(
            f"  {{ key: '{text}', ask: {ask_names.index(ask[10:])}, "
            f"nth: {tail.get(nth, nth.rstrip('u'))}, "
            f"right: {'true' if side.endswith('RIGHT') else 'false'}, "
            f"mate: {mate}, group: '{group}',\n"
            f"    one: {named[0]}, many: {named[1]},\n    pair: {both} }},")
    return out


def reasons(texts) -> list[str]:
    """Writes the reasons by number: what happened and what to check."""
    number_of = {}
    for path in CODES:
        number_of.update(re.findall(
            r"^    ((?:SERVO_RUN_C|PLANE_WHY)_\w+) = (\d+),",
            path.read_text(encoding="utf-8"), re.M))
    rows = [[v[1] for _, v in row] for _, row in base.table(WHY_C, "k_why")]
    checks = list(dict.fromkeys(r[2] for r in rows))
    out = ["", "/** What to check, by the second number of WHY. */",
           "export const CHECKS: readonly Words[] = ["]
    out += [f"  {pair(texts[c[3:]])}," for c in checks]
    out += ["];", "", "/** Why a servo has no pass: the reason's number, what "
            "happened, what to check. */",
            "export const WHY: Readonly<Record<number, readonly [Words, "
            "number]>> = {"]
    for code, what, check in rows:
        out.append(f"  {number_of[code]}: [{pair(texts[what[3:]])}, "
                   f"{checks.index(check)}],")
    return [*out, "};"]


def ts_list(items: list[str]) -> str:
    """Writes a list of texts."""
    return "[" + ", ".join(quoted(i) for i in items) + "]"


def batch_cells() -> list[str]:
    """Counts the cells of a batch file's rows in each format.

    Returns:
        The counts, from format 1 on.

    Raises:
        SystemExit: An older head is not the start of the newest one.
    """
    heads = [macro(BATCH_C, name).split(",") for name in BATCH_HEADS]
    for head in heads:
        if heads[-1][:len(head)] != head:
            raise SystemExit("a batch file's older head is not the start of "
                             "the newest one")
    return [str(len(head)) for head in heads]


def emit_tables() -> str:
    """Writes plane_tables.ts."""
    texts = base.ui_texts()
    head = PLANE / "include"
    out = [
        "// Generated by tools/gen_plane_tables.py from shared/plane, "
        "shared/ui/plane",
        "// and shared/text; do not edit.", "",
        "/** A text, [English, German]. */",
        "export type Words = readonly [string, string];", "",
        "/** The newest formats read, a file's most bytes, and the rest up to "
        "which currents are compared, mA. */",
        *(f"export const {name} = {number(head / file, macro_name)};"
          for name, file, macro_name in NUMBERS),
        "", "/** Line 1 of each file, without the format's number. */",
        *(f"export const {name} = {quoted(macro(path, macro_name))};"
          for name, path, macro_name in HEADS[:2]),
        "", "/** The heads of the tables. */",
        *(f"export const {name} = {quoted(macro(path, macro_name))};"
          for name, path, macro_name in HEADS[2:]),
        f"export const BATCH_CELLS = [{', '.join(batch_cells())}];",
        "", "/** The words of the files, each at its number. */",
        *(f"export const {name} = {ts_list(words_of(path, array))} as const;"
          for name, path, array in LISTS),
        "", "/** The least and the most of each count, by type and by ASKS; "
        "null for one the type does not have. */",
        "export const ASK_RANGE: readonly (readonly (readonly [number, "
        "number] | null)[])[] = ["]
    out += [f"  [{', '.join(row)}]," for row in asks()]
    out += ["];", "",
            "/** A position: the count it depends on and the least that has "
            "it, its side and its counterpart (-1 for none),",
            " *  its group ('' without a hinge), its name at a count of 1 and "
            "over it, and a pair's. */",
            "export interface Position {",
            "  key: string; ask: number; nth: number; right: boolean; mate: "
            "number; group: string;",
            "  one: Words; many: Words; pair: readonly [Words, Words] | null;",
            "}", "export const POSITIONS: readonly Position[] = ["]
    out += positions(texts)
    out += ["];", *reasons(texts), ""]
    return annotate("\n".join(out), DOCS)


def emit_words() -> str:
    """Writes plane_words.ts."""
    texts = base.ui_texts()
    out = ["// Generated by tools/gen_plane_tables.py from "
           "shared/text/include/ui_text.def;", "// do not edit.", "",
           "/** SUMMARY's words on the panel, [English, German]; `%s`, `%u` "
           "and `%.1f` as there. */", "export const WORDS = {"]
    for key, ident in WORDS:
        if ident not in texts:
            raise TableError(f"no {ident} in ui_text.def")
        out.append(f"  {key}: {pair(texts[ident])},")
    return "\n".join([*out, "} as const;", ""])


def main(argv: list[str] | None = None) -> int:
    """Write the files, or check the checked-in ones with --check.

    Args:
        argv: The arguments; None takes the command line's.

    Returns:
        0 when written or up to date, 1 when --check finds a difference.
    """
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("--check", action="store_true",
                    help="fail if a file differs from the C sources")
    args = ap.parse_args(argv)
    files = {GEN / "plane_tables.ts": emit_tables(),
             GEN / "plane_words.ts": emit_words()}
    stale = [path for path, text in files.items() if not path.exists()
             or path.read_text(encoding="utf-8") != text]
    if args.check:
        for path in stale:
            print(f"viewer/src/gen/{path.name} is out of date; run "
                  "tools/gen_plane_tables.py", file=sys.stderr)
        return 1 if stale else 0
    for path in stale:
        path.write_text(files[path], encoding="utf-8")
        print(f"wrote viewer/src/gen/{path.name}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
