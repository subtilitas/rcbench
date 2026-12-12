#!/usr/bin/env python3
"""Generate the log viewer's copy of the panel's CSV tables.

The browser log viewer under viewer/ reads a run file with the rules of the
panel's CSV reader (shared/logfile).  The word lists and presets those rules
use are C tables; this tool reads them from the C sources as written and
writes them to viewer/src/gen/tables.ts, so the viewer and the panel cannot
name a column, a unit or a preset differently.

    python3 tools/gen_log_presets.py           # write the file
    python3 tools/gen_log_presets.py --check   # fail if the file differs

Tables read, each with its source and use:

- `k_presets`, `k_sigs`, `k_old_bench`, `k_by_prefix` (log_preset.c): the
  presets and the match of a file to one;
- `k_prefix`, `log_prefix_t` (log_name.c, log_name.h): the run names'
  prefixes;
- `k_time_names`, `k_counter_names` (log_csv.c): the time column's names,
  a counter's names;
- `k_bare_units`, `k_time_units` (log_numbers.c): units after a space,
  seconds per time unit;
- `k_rules` (log_fields.c): the group of a column by its name;
- `log_csv_delimiters` (log_reader.c): the delimiters, in scoring order;
- `LOG_KIND_*` (shared/text/include/ui_text.def): the kind of a run in
  words, English and German;
- `LOG_MARK_*`, `LOG_TAB_SEARCH`, `LOG_TAB_STEPS`, `LOG_SWEEP_PERIOD`
  (ui_text.def): the XY graph's marker words, RUDDER AUTO's tabs and a
  SERVO run's sweep period;
- `k_base` (shared/ui/ui_theme.c): the 4 colours a comparison gives its
  files, UI_C_TEXT, UI_C_VOLT, UI_C_POWER and UI_C_CURR, in both themes;

and the ceilings of log_csv.h, log_numbers.h and log_name.h, and the gap
rule of shared/ui/log_graph_int.h.  Strings are written as byte strings:
each byte of the C literal is one UTF-16 code unit below 0x100, as the
viewer's reader handles a file.

SPDX-License-Identifier: MIT
"""

from __future__ import annotations

import argparse
import pathlib
import re
import sys

sys.path.insert(0, str(pathlib.Path(__file__).resolve().parent))

from c_tables import TableError, table_body  # noqa: E402

ROOT = pathlib.Path(__file__).resolve().parent.parent
LOGFILE = ROOT / "shared" / "logfile"
OUT = ROOT / "viewer" / "src" / "gen" / "tables.ts"
OUT_NAME = "viewer/src/gen/tables.ts"

# The constants the reader's limits are made of: header, macro.
CONSTANTS = (
    ("log_csv.h", "LOG_MAX_COLUMNS"),
    ("log_csv.h", "LOG_MAX_SERIES"),
    ("log_csv.h", "LOG_NAME_MAX"),
    ("log_csv.h", "LOG_SAMPLE_MAX"),
    ("log_csv.h", "LOG_SAMPLES"),
    ("log_csv.h", "LOG_ROW_MAX"),
    ("log_csv.h", "LOG_DEFAULT_MAX_ROWS"),
    ("log_numbers.h", "LOG_DIGITS_MAX"),
    ("log_numbers.h", "LOG_UNIT_MAX"),
    ("log_numbers.h", "LOG_UNIT_SLOTS"),
    ("log_name.h", "LOG_RUN_FIRST"),
    ("log_name.h", "LOG_RUN_LAST"),
)

TOKEN = re.compile(r"""
    (?P<space>\s+|/\*.*?\*/|//[^\n]*)
  | (?P<str>"(?:[^"\\\n]|\\.)*")
  | (?P<chr>'(?:[^'\\\n]|\\.)')
  | (?P<word>[A-Za-z_]\w*|[0-9][0-9A-Za-z_.+-]*)
  | (?P<punct>[{}\[\],=.])
  | (?P<op>[-+*/()])
""", re.S | re.X)


def unescape(lit: str) -> str:
    r"""Decodes a C string or character literal into a byte string.

    Args:
        lit: The literal's text between its quotes.

    Returns:
        One character per byte, each below 0x100.

    Raises:
        TableError: An escape this tool does not read.
    """
    out = []
    i = 0
    simple = {"n": "\n", "t": "\t", "r": "\r", "\\": "\\", '"': '"',
              "'": "'", "0": "\0"}
    while i < len(lit):
        c = lit[i]
        if c != "\\":
            out.append(c.encode("utf-8").decode("latin-1"))
            i += 1
            continue
        e = lit[i + 1]
        if e == "x":
            m = re.match(r"[0-9A-Fa-f]+", lit[i + 2:])
            if m is None:
                raise TableError("an empty \\x escape")
            out.append(chr(int(m.group(0), 16) & 0xFF))
            i += 2 + len(m.group(0))
        elif e in simple:
            out.append(simple[e])
            i += 2
        else:
            raise TableError(f"the escape \\{e}")
    return "".join(out)


def tokens(text: str) -> list[tuple[str, str]]:
    """Splits an initialiser into tokens.

    Args:
        text: The text between an initialiser's braces, braces included.

    Returns:
        (kind, value) pairs: str with the decoded bytes, chr, word, punct.

    Raises:
        TableError: A character no token starts with.
    """
    out = []
    i = 0
    while i < len(text):
        m = TOKEN.match(text, i)
        if m is None:
            raise TableError(f"cannot read {text[i:i + 20]!r}")
        i = m.end()
        kind = m.lastgroup
        if kind == "space":
            continue
        if kind == "str":
            value = unescape(m.group(0)[1:-1])
            if out and out[-1][0] == "str":
                out[-1] = ("str", out[-1][1] + value)
                continue
            out.append(("str", value))
        elif kind == "chr":
            out.append(("chr", unescape(m.group(0)[1:-1])))
        else:
            out.append(("word" if kind in ("word", "op") else "punct",
                        m.group(0)))
    return out


def parse(toks: list[tuple[str, str]], i: int = 0):
    """Reads one initialiser value.

    Args:
        toks: tokens() of the text.
        i: The index of the value's first token.

    Returns:
        (value, next index).  A brace list is a list of (designator, value)
        pairs with designator None or the name in `[NAME] =`; a string is
        ("str", bytes); a run of words is ("word", "w1 w2").

    Raises:
        TableError: The braces do not pair up.
    """
    kind, val = toks[i]
    if kind == "punct" and val == "{":
        items = []
        i += 1
        while toks[i] != ("punct", "}"):
            desig = None
            if toks[i] == ("punct", "["):
                words = []
                i += 1
                while toks[i] != ("punct", "]"):
                    words.append(toks[i][1])
                    i += 1
                desig = " ".join(words)
                if toks[i + 1] != ("punct", "="):
                    raise TableError("a designator without =")
                i += 2
            value, i = parse(toks, i)
            items.append((desig, value))
            if toks[i] == ("punct", ","):
                i += 1
        return items, i + 1
    if kind in ("str", "chr"):
        return (kind, val), i + 1
    words = []
    while i < len(toks) and toks[i][0] == "word":
        words.append(toks[i][1])
        i += 1
    if not words:
        raise TableError(f"unexpected {val!r}")
    return ("word", " ".join(words)), i


def table(path: pathlib.Path, name: str) -> list:
    """Reads a C array's initialiser.

    Args:
        path: The C source.
        name: The array's name.

    Returns:
        The parse() list of its items.
    """
    src = path.read_text(encoding="utf-8")
    start, end = table_body(src, name)
    value, _ = parse(tokens(src[start - 1:end + 1]))
    return value


def define(header: str, name: str) -> str:
    """Reads the value of a #define.

    Args:
        header: The header's file name under shared/logfile/include.
        name: The macro.

    Returns:
        The value as written, without a trailing comment.

    Raises:
        TableError: No such macro.
    """
    path = LOGFILE / "include" / header
    if header == "log_graph_int.h":
        path = ROOT / "shared" / "ui" / header
    src = path.read_text(encoding="utf-8")
    m = re.search(rf"^#define\s+{name}\s+(.+?)\s*(?:/\*.*)?$", src, re.M)
    if m is None:
        raise TableError(f"no macro {name} in {header}")
    return m.group(1).strip()


def enum_names(path: pathlib.Path, prefix: str) -> list[str]:
    """Reads an enum's members that start with a prefix, in order.

    Args:
        path: The header.
        prefix: The members' common prefix.

    Returns:
        The members, the COUNT member left out.
    """
    src = path.read_text(encoding="utf-8")
    src = re.sub(r"/\*.*?\*/", "", src, flags=re.S)
    names = re.findall(rf"\b({prefix}\w+)\s*(?:=\s*\w+\s*)?,", src)
    return [n for n in dict.fromkeys(names) if not n.endswith("_COUNT")]


def ts_str(s: str) -> str:
    r"""Writes a byte string as a TypeScript literal.

    Args:
        s: The byte string.

    Returns:
        A single-quoted literal, bytes above 0x7E as \\u00XX.
    """
    out = []
    for c in s:
        o = ord(c)
        if c in "'\\":
            out.append("\\" + c)
        elif 0x20 <= o < 0x7F:
            out.append(c)
        else:
            out.append(f"\\u{o:04x}")
    return "'" + "".join(out) + "'"


def strings(items: list) -> list[str]:
    """Reads a list of string literals, NULL entries left out.

    Args:
        items: A parse() list.

    Returns:
        The strings.
    """
    return [v[1] for _, v in items if v[0] == "str"]


def preset_name(ident: str) -> str:
    """Names a preset id as the viewer does.

    LOG_PRESET_RUDDR_SEARCH is RUDDR_SEARCH.

    Args:
        ident: The C enum member.

    Returns:
        The name.
    """
    return ident.removeprefix("LOG_PRESET_")


def emit() -> str:
    """Writes the TypeScript file.

    Returns:
        Its text.
    """
    lines = [
        "// Generated by tools/gen_log_presets.py from the C sources of",
        "// shared/logfile; do not edit.  `python3 tools/gen_log_presets.py`",
        "// writes it, `--check` fails when it differs from the C tables.",
        "// Strings are byte strings: one character a byte of the C literal.",
        "",
    ]
    for header, name in CONSTANTS:
        lines.append(f"export const {name} = {define(header, name)};")
    sep = unescape(define("log_name.h", "LOG_LABEL_SEP")[1:-1])
    lines.append(f"export const LOG_LABEL_SEP = {ts_str(sep)};")
    lines.append(f"export const LG_GAP_MIN_S = "
                 f"{define('log_graph_int.h', 'LG_GAP_MIN_S')};")
    lines.append(f"export const LG_GAP_MEDIANS = "
                 f"{define('log_graph_int.h', 'LG_GAP_MEDIANS')};")
    lines.append("")

    delims = [v[1] for _, v in table(LOGFILE / "log_reader.c",
                                     "log_csv_delimiters")]
    lines.append("export const DELIMITERS: readonly string[] = ["
                 + ", ".join(ts_str(d) for d in delims) + "];")

    prefixes = enum_names(LOGFILE / "include" / "log_name.h", "LOG_PREFIX_")
    k_prefix = dict((d, v[1]) for d, v in table(LOGFILE / "log_name.c",
                                                 "k_prefix"))
    lines.append("/** The run names' prefixes, in log_prefix_t order. */")
    lines.append("export const PREFIXES: readonly string[] = ["
                 + ", ".join(ts_str(k_prefix[p]) for p in prefixes) + "];")
    lines.append("")

    ids = enum_names(LOGFILE / "include" / "log_preset.h", "LOG_PRESET_")
    ids = [preset_name(i) for i in ids if i != "LOG_PRESET_NONE"]
    lines.append("export type PresetId = 'NONE' | "
                 + " | ".join(f"'{i}'" for i in ids) + ";")
    lines.append("export type PlotKind = 'TIME' | 'XY';")
    lines.append("export interface Preset { readonly id: PresetId; "
                 "readonly plot: PlotKind; readonly x: string; "
                 "readonly series: readonly string[]; "
                 "readonly split: string | null }")
    lines.append("/** The presets, in log_preset_id_t order. */")
    lines.append("export const PRESETS: readonly Preset[] = [")
    for _, entry in table(LOGFILE / "log_preset.c", "k_presets"):
        (_, pid), (_, plot), (_, x), (_, series), (_, split) = entry
        plot_kind = plot[1].removeprefix("LOG_PLOT_")
        split_ts = ts_str(split[1]) if split[0] == "str" else "null"
        lines.append(f"  {{ id: '{preset_name(pid[1])}', plot: '{plot_kind}', "
                     f"x: {ts_str(x[1])}, series: ["
                     + ", ".join(ts_str(s) for s in strings(series))
                     + f"], split: {split_ts} }},")
    lines.append("];")
    lines.append("/** The header signatures, in the order they are tried. */")
    lines.append("export const SIGS: readonly { readonly id: PresetId; "
                 "readonly cols: readonly string[] }[] = [")
    for _, entry in table(LOGFILE / "log_preset.c", "k_sigs"):
        (_, pid), (_, cols) = entry
        lines.append(f"  {{ id: '{preset_name(pid[1])}', cols: ["
                     + ", ".join(ts_str(s) for s in strings(cols)) + "] },")
    lines.append("];")
    lines.append("/** A bench file of firmware 0.21.0 and older. */")
    lines.append("export const OLD_BENCH: readonly string[] = ["
                 + ", ".join(ts_str(s) for s in strings(
                     table(LOGFILE / "log_preset.c", "k_old_bench"))) + "];")
    by_prefix = dict((d, v[1]) for d, v in table(LOGFILE / "log_preset.c",
                                                  "k_by_prefix"))
    lines.append("/** The preset of a run name's prefix, in PREFIXES "
                 "order. */")
    lines.append("export const BY_PREFIX: readonly PresetId[] = ["
                 + ", ".join(f"'{preset_name(by_prefix[p])}'"
                             if p in by_prefix else "'NONE'"
                             for p in prefixes) + "];")
    lines.append("")

    for name, src, ts in (("k_time_names", "log_csv.c", "TIME_NAMES"),
                          ("k_counter_names", "log_csv.c", "COUNTER_NAMES"),
                          ("k_bare_units", "log_numbers.c", "BARE_UNITS")):
        lines.append(f"export const {ts}: readonly string[] = ["
                     + ", ".join(ts_str(s) for s in strings(
                         table(LOGFILE / src, name))) + "];")
    lines.append("/** Seconds per time unit, in table order. */")
    lines.append("export const TIME_UNITS: readonly (readonly [string, "
                 "number])[] = [")
    for _, entry in table(LOGFILE / "log_numbers.c", "k_time_units"):
        (_, name), (_, scale) = entry
        lines.append(f"  [{ts_str(name[1])}, {scale[1]}],")
    lines.append("];")
    lines.append("")

    lines.append("export type MatchKind = 'PREFIX' | 'EXACT' | 'PREFIX_CI' "
                 "| 'ANY_OF';")
    lines.append("/** A column's group by its name; the first match wins. */")
    lines.append("export const FIELD_RULES: readonly (readonly [MatchKind, "
                 "string, string, string])[] = [")
    for _, entry in table(LOGFILE / "log_fields.c", "k_rules"):
        (_, kind), (_, pat), (_, group), (_, unit) = entry
        lines.append(f"  ['{kind[1].removeprefix('M_')}', {ts_str(pat[1])}, "
                     f"{ts_str(group[1])}, {ts_str(unit[1])}],")
    lines.append("];")
    lines.append("")
    lines.extend(kinds())
    lines.extend(texts())
    lines.extend(file_colors())
    return "\n".join(lines) + "\n"


def kinds() -> list[str]:
    """Reads the summary's kind texts of the panel's graph.

    Returns:
        TypeScript lines of the KIND_TEXT table, one a preset.

    Raises:
        TableError: A preset has no LOG_KIND_ text.
    """
    src = (ROOT / "shared" / "text" / "include" / "ui_text.def").read_text(
        encoding="utf-8")
    found = dict((m.group(1), (unescape(m.group(2)), unescape(m.group(3))))
                 for m in re.finditer(r'UI_TEXT\(LOG_KIND_(\w+),\s*\d+,\s*'
                                      r'"((?:[^"\\]|\\.)*)",\s*'
                                      r'"((?:[^"\\]|\\.)*)"\)', src))
    out = ["/** A run's kind in words, [English, German] (ui_text.def). */",
           "export const KIND_TEXT: Readonly<Record<string, readonly "
           "[string, string]>> = {"]
    for kind in ("LIMIT", "RUDDR", "ATEST", "SERVO", "MOTOR", "SUPPL",
                 "RSRV"):
        if kind not in found:
            raise TableError(f"no LOG_KIND_{kind} in ui_text.def")
        en, de = found[kind]
        out.append(f"  {kind}: [{ts_str(en)}, {ts_str(de)}],")
    out.append("};")
    return out


def ui_texts() -> dict[str, tuple[str, str]]:
    """Reads every text of ui_text.def.

    Returns:
        Each text's id and its English and German string.
    """
    src = (ROOT / "shared" / "text" / "include" / "ui_text.def").read_text(
        encoding="utf-8")
    return dict((m.group(1), (unescape(m.group(2)), unescape(m.group(3))))
                for m in re.finditer(r'UI_TEXT\((\w+),\s*\d+,\s*'
                                     r'"((?:[^"\\]|\\.)*)",\s*'
                                     r'"((?:[^"\\]|\\.)*)"\)', src))


# The graph's texts the viewer shows: its key, the ui_text.def id.
GRAPH_TEXTS = (
    ("CENTER", "LOG_MARK_CENTER"),
    ("BOUND", "LOG_MARK_BOUND"),
    ("END", "LOG_MARK_END"),
    ("LAST", "LOG_MARK_LAST"),
    ("FREE", "LOG_MARK_FREE"),
    ("THRESHOLD", "LOG_MARK_THRESHOLD"),
    ("SEARCH", "LOG_TAB_SEARCH"),
    ("STEPS", "LOG_TAB_STEPS"),
    ("PERIOD", "LOG_SWEEP_PERIOD"),
)


def texts() -> list[str]:
    """Reads the XY graph's marker words and RUDDER AUTO's tab names.

    Returns:
        TypeScript lines of the GRAPH_TEXT table.

    Raises:
        TableError: A text is missing from ui_text.def.
    """
    found = ui_texts()
    out = ["", "/** The XY graph's marker words and tabs, [English, German] "
           "(ui_text.def). */",
           "export const GRAPH_TEXT: Readonly<Record<string, readonly "
           "[string, string]>> = {"]
    for key, ident in GRAPH_TEXTS:
        if ident not in found:
            raise TableError(f"no {ident} in ui_text.def")
        en, de = found[ident]
        out.append(f"  {key}: [{ts_str(en)}, {ts_str(de)}],")
    out.append("};")
    return out


# A comparison's file colours in file order (log_compare_int.h).
FILE_COLOR_IDS = ("UI_C_TEXT", "UI_C_VOLT", "UI_C_POWER", "UI_C_CURR")


def file_colors() -> list[str]:
    """Reads the 4 file colours of a comparison from the panel's themes.

    Returns:
        TypeScript lines of FILE_COLORS, dark and light, as #rrggbb.

    Raises:
        TableError: A theme or a colour is missing from ui_theme.c.
    """
    src = (ROOT / "shared" / "ui" / "ui_theme.c").read_text(encoding="utf-8")
    out = ["", "/** A comparison's file colours, files 1 to 4, per theme "
           "(ui_theme.c). */",
           "export const FILE_COLORS: Readonly<Record<'dark' | 'light', "
           "readonly string[]>> = {"]
    for theme in ("DARK", "LIGHT"):
        m = re.search(rf"\[UI_THEME_{theme}\]\s*=\s*\{{(.*?)\n    \}}",
                      src, re.S)
        if m is None:
            raise TableError(f"no UI_THEME_{theme} in ui_theme.c")
        rgb = dict((c.group(1), tuple(int(v) for v in c.group(2, 3, 4)))
                   for c in re.finditer(r"\[(UI_C_\w+)\]\s*=\s*\{\s*(\d+),"
                                        r"\s*(\d+),\s*(\d+)\s*\}",
                                        m.group(1)))
        cols = []
        for ident in FILE_COLOR_IDS:
            if ident not in rgb:
                raise TableError(f"no {ident} in UI_THEME_{theme}")
            cols.append("'#%02x%02x%02x'" % rgb[ident])
        out.append(f"  {theme.lower()}: [{', '.join(cols)}],")
    out.append("};")
    return out


def main(argv: list[str] | None = None) -> int:
    """Write the file, or check the checked-in one with --check.

    Args:
        argv: The arguments; None takes the command line's.

    Returns:
        0 when written or up to date, 1 when --check finds a difference.
    """
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("--check", action="store_true",
                    help=f"fail if {OUT_NAME} differs from the C tables")
    args = ap.parse_args(argv)
    text = emit()
    if args.check:
        if not OUT.exists() or OUT.read_text(encoding="utf-8") != text:
            print(f"{OUT_NAME} is out of date; run tools/gen_log_presets.py",
                  file=sys.stderr)
            return 1
        print(f"{OUT_NAME} is up to date")
        return 0
    OUT.parent.mkdir(parents=True, exist_ok=True)
    OUT.write_text(text, encoding="utf-8")
    print(f"wrote {OUT_NAME}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
