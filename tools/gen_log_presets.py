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
- `k_sources`, `k_no_charge` (log_meas.c): the sources whose current and
  voltage give an energy, the columns in A that give no charge;
- `log_csv_delimiters` (log_reader.c): the delimiters, in scoring order;
- `LOG_KIND_*` (shared/text/include/ui_text.def): the kind of a run in
  words, English and German;
- `LOG_MARK_*`, `LOG_TAB_SEARCH`, `LOG_TAB_STEPS`, `LOG_SWEEP_PERIOD`
  (ui_text.def): the XY graph's marker words, RUDDER AUTO's tabs and a
  SERVO run's sweep period;
- the words the page, its TABLE and its two cursors share with LOGS
  (`PAGE_TEXTS`, `FIG_TEXTS`, `PAIR_TEXTS`, ui_text.def), in page_words.ts,
  fig_words.ts and pair_words.ts beside it;
- `k_base` (shared/theme/ui_theme.c): the 4 colours a comparison gives its
  files, UI_C_TEXT, UI_C_VOLT, UI_C_POWER and UI_C_CURR, in both themes;

and the ceilings of log_csv.h, log_numbers.h and log_name.h, and the gap
rule of log_meas.h.  Strings are written as byte strings:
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

import textdb  # noqa: E402
from c_tables import TableError, table_body  # noqa: E402
from lib.tsdoc import annotate  # noqa: E402

ROOT = pathlib.Path(__file__).resolve().parent.parent
LOGFILE = ROOT / "shared" / "logfile"
OUT = ROOT / "viewer" / "src" / "gen" / "tables.ts"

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

#: What each export of tables.ts without a comment of its own is, for
#: tools/lib/tsdoc.py.  The numbers and the words come from the C sources.
DOCS = {
    "LOG_MAX_COLUMNS": "Most columns the reader keeps of a file.",
    "LOG_MAX_SERIES": "Most series the reader builds of a file.",
    "LOG_NAME_MAX": "Room for a column name, in bytes with its terminator.",
    "LOG_SAMPLE_MAX": "Room for one sample cell, in bytes with its "
                      "terminator.",
    "LOG_SAMPLES": "Number of sample cells the reader keeps for each "
                   "column.",
    "LOG_ROW_MAX": "Most bytes in one row.",
    "LOG_DEFAULT_MAX_ROWS": "The row cap of a read that names none, in "
                            "rows.",
    "LOG_DIGITS_MAX": "Longest numeric body and unit suffix the parser "
                      "reads in one cell.",
    "LOG_UNIT_MAX": "Longest unit suffix the parser reads in one cell, in "
                    "characters.",
    "LOG_UNIT_SLOTS": "Number of unit suffixes a column tallies, in "
                      "first-seen order.",
    "LOG_RUN_FIRST": "The first run number the panel writes.",
    "LOG_RUN_LAST": "The highest run number the panel writes.",
    "LOG_LABEL_SEP": "What stands between a run's number and its label: "
                     "`MOTOR042_kv1200.CSV`.",
    "LG_GAP_MIN_S": "The shortest step in time that is a gap, whatever the "
                    "rate, in s.",
    "LG_GAP_MEDIANS": "A step in time is a gap past this many median row "
                      "intervals.",
    "DELIMITERS": "The delimiters the reader tries, in order.",
    "PresetId": "The id of a preset: the kind of a run file.",
    "PlotKind": "How a preset plots: against time or as an XY graph.",
    "Preset": "A preset: its id, plot kind, x column, series and the column "
              "that splits the series.",
    "TIME_NAMES": "The column names taken for a time column, in lower case.",
    "COUNTER_NAMES": "The column names of a counter, in lower case: a "
                     "rising first column under one of them is no time "
                     "axis.",
    "BARE_UNITS": "The units accepted after a space in a column name, such "
                  "as `altitude m`.",
    "METER_SOURCES": "What stands before `current` and before `voltage` in "
                     "the names of one meter's columns: `#` is one or more "
                     "digits, `@` one hexadecimal digit.",
    "NO_CHARGE": "The columns in A that are a setting, a level or a peak: "
                 "no charge comes from them.  `*` stands for any "
                 "beginning.",
    "MatchKind": "How a field rule matches a column name: by prefix, "
                 "exactly, by prefix in any case or against a list.",
}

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
    src = (LOGFILE / "include" / header).read_text(encoding="utf-8")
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
                 f"{define('log_meas.h', 'LOG_GAP_MIN_S')};")
    lines.append(f"export const LG_GAP_MEDIANS = "
                 f"{define('log_meas.h', 'LOG_GAP_MEDIANS')};")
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
                          ("k_bare_units", "log_numbers.c", "BARE_UNITS"),
                          ("k_sources", "log_meas.c", "METER_SOURCES"),
                          ("k_no_charge", "log_meas.c", "NO_CHARGE")):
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
    lines.extend(series_colors())
    return annotate("\n".join(lines) + "\n", DOCS)


def kinds() -> list[str]:
    """Reads the summary's kind texts of the panel's graph.

    Returns:
        TypeScript lines of the KIND_TEXT table, one a preset.

    Raises:
        TableError: A preset has no LOG_KIND_ text.
    """
    found = {ident.removeprefix("LOG_KIND_"): pair
             for ident, pair in ui_texts().items()
             if ident.startswith("LOG_KIND_")}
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
    """Reads every screen text of ui_text.def.

    Returns:
        Each text's id and its English and German string.
    """
    return {t.key: (t.en, t.german)
            for t in textdb.read_table(ROOT / textdb.TABLE_PATH)
            if t.macro == "UI_TEXT"}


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


# TABLE's words: the viewer's key, the ui_text.def id.
FIG_TEXTS = (
    ("figNone", "LOG_FIG_NONE"),
    ("condDut", "LOG_FIG_NAME"),
    ("condNote", "LOG_FIG_NOTE"),
    ("condDate", "LOG_FIG_DATE"),
    ("condFw", "LOG_FIG_FW"),
    ("condServo", "LOG_FIG_SERVO"),
    ("condMeter", "LOG_FIG_METER"),
    ("condAngle", "LOG_FIG_ANGLE"),
    ("fig_free_low", "LOG_FIG_FREE_LOW"),
    ("fig_free_high", "LOG_FIG_FREE_HIGH"),
    ("fig_mean_cur", "LOG_FIG_MEAN_CUR"),
    ("fig_peak_cur", "LOG_FIG_PEAK_CUR"),
    ("fig_mean_rise", "LOG_FIG_MEAN_RISE"),
    ("fig_mean_fall", "LOG_FIG_MEAN_FALL"),
    ("fig_peak_rise", "LOG_FIG_PEAK_RISE"),
    ("fig_peak_fall", "LOG_FIG_PEAK_FALL"),
    ("fig_noise", "LOG_FIG_NOISE"),
    ("fig_reversal", "LOG_FIG_REVERSAL"),
    ("fig_period", "LOG_FIG_PERIOD"),
    ("fig_bound_low", "LOG_FIG_BOUND_LOW"),
    ("fig_bound_high", "LOG_FIG_BOUND_HIGH"),
    ("fig_end_low", "LOG_FIG_END_LOW"),
    ("fig_end_high", "LOG_FIG_END_HIGH"),
    ("fig_gain", "LOG_FIG_GAIN"),
    ("fig_gain_low", "LOG_FIG_GAIN_LOW"),
    ("fig_gain_high", "LOG_FIG_GAIN_HIGH"),
    ("fig_center", "LOG_FIG_CENTER"),
    ("fig_dev_max", "LOG_FIG_DEV_MAX"),
    ("fig_dev_rms", "LOG_FIG_DEV_RMS"),
    ("fig_dev_max_pct", "LOG_FIG_DEV_MAX_PCT"),
    ("fig_dev_rms_pct", "LOG_FIG_DEV_RMS_PCT"),
    ("fig_hyst_mean", "LOG_FIG_HYST_MEAN"),
    ("fig_hyst_max", "LOG_FIG_HYST_MAX"),
    ("fig_volt", "LOG_FIG_VOLT"),
    ("fig_idle_cur", "LOG_FIG_IDLE_CUR"),
    ("fig_idle_noise", "LOG_FIG_IDLE_NOISE"),
    ("fig_move_cur", "LOG_FIG_MOVE_CUR"),
    ("fig_move_peak", "LOG_FIG_MOVE_PEAK"),
    ("fig_hold_cur", "LOG_FIG_HOLD_CUR"),
    ("fig_travel_mean", "LOG_FIG_TRAVEL_MEAN"),
    ("fig_travel_max", "LOG_FIG_TRAVEL_MAX"),
    ("fig_travel_ang", "LOG_FIG_TRAVEL_ANG"),
    ("fig_speed", "LOG_FIG_SPEED"),
    ("fig_untimed", "LOG_FIG_UNTIMED"),
    # A text with a format names the variable of each conversion; a
    # conversion left without a name is cut with the space before it.
    ("fig_step", "LOG_FIG_STEP_NO", ()),
    ("stepNo", "LOG_FIG_STEP_NO", ("n",)),
    ("stepTest", "LOG_FIG_STEP_TEST", ("v",)),
    ("brownout", "LOG_FIG_BROWNOUT", ("v",)),
    ("otherTest", "LOG_FIG_OTHER_TEST", ("v",)),
)

# The words the page shares with LOGS and COMPARE on the panel.
PAGE_TEXTS = (
    ("unlike", "LOG_CMP_UNLIKE"),
    ("unlikeMETER", "LOG_FIG_METER"),
    ("unlikeANGLE", "LOG_FIG_ANGLE"),
    ("unlikeVOLT", "LOG_CMP_DIFF_VOLT"),
    ("tabGraph", "LOG_TAB_GRAPH"),
    ("tabTable", "LOG_TAB_TABLE"),
    ("xTime", "LOG_TIME"),
    ("noMatched", "LOG_CMP_NO_COMMON"),
    ("fit", "LOG_KEY_FIT"),
    ("gap", "LOG_ROWS_MISSING"),
    ("setB", "LOG_CUR_SET"),
    ("removeB", "LOG_CUR_REMOVE"),
)
# The words of the figures between two cursors.
PAIR_TEXTS = (
    ("diff", "LOG_CARD_DIFF"),
    ("min", "LOG_CARD_MIN"),
    ("max", "LOG_CARD_MAX"),
    ("mean", "LOG_CARD_MEAN"),
    ("pp", "LOG_CARD_PP"),
    ("slope", "LOG_CARD_SLOPE"),
    ("gaps", "LOG_CARD_GAPS"),
)


# The panel's words of a file of their own, so that TABLE's load with TABLE:
# the file, the constant, what it holds, the words.
WORD_FILES = (
    ("page_words.ts", "PAGE_TEXT",
     "The words the page shares with LOGS and COMPARE", PAGE_TEXTS),
    ("fig_words.ts", "FIG_TEXT", "TABLE's words", FIG_TEXTS),
    ("pair_words.ts", "PAIR_TEXT",
     "The words of the figures between two cursors", PAIR_TEXTS),
)


#: The conversions a word may hold: an integer or a number with decimals.
FORMAT = re.compile(r"%(?:\.\d+)?[df]")


def word_text(ident: str, text: str, names: tuple[str, ...] | None) -> str:
    """Turns the formats of a word into the viewer's `{name}` fields.

    Args:
        ident: The ui_text.def id, for the message.
        text: The word of one language.
        names: The variable of each conversion in order; None for a word
            without a format.  A conversion beyond the names is cut with
            the space before it.

    Returns:
        The word.

    Raises:
        TableError: A word with a format and no names, fewer conversions
            than names, or a stray `%`.
    """
    found = FORMAT.findall(text)
    if names is None:
        names = ()
        if found:
            raise TableError(f"{ident} is a format")
    if len(found) < len(names):
        raise TableError(f"{ident} has {len(found)} conversion(s), "
                         f"{len(names)} name(s)")
    parts = FORMAT.split(text)
    out = parts[0]
    for i, rest in enumerate(parts[1:]):
        if i < len(names):
            out += "{" + names[i] + "}" + rest
        else:
            out = out.rstrip() + rest
    if "%" in out:
        raise TableError(f"{ident} holds a % that is no conversion")
    return out


def word_file(name: str, what: str,
              rows: tuple[tuple[str, ...], ...]) -> str:
    """Writes a file with words of the panel.

    Args:
        name: The constant.
        what: What it holds, for its comment.
        rows: The viewer's key and the ui_text.def id of each word, and for
            a word with a format the variable of each conversion.

    Returns:
        The TypeScript source, the words without the spaces that indent a
        line on the panel.

    Raises:
        TableError: A text is missing from ui_text.def, or a format is not
            named.
    """
    found = ui_texts()
    out = ["// Generated by tools/gen_log_presets.py from "
           "shared/text/include/ui_text.def;",
           "// do not edit.", "",
           f"/** {what}, [English, German]. */",
           f"export const {name} = {{"]
    for key, ident, *names in rows:
        if ident not in found:
            raise TableError(f"no {ident} in ui_text.def")
        fields = names[0] if names else None
        en, de = (word_text(ident, w.strip(), fields).replace("\\", "\\\\")
                  .replace("'", "\\'") for w in found[ident])
        out.append(f"  {key}: ['{en}', '{de}'],")
    return "\n".join([*out, "} as const;", ""])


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
FILE_COLOR_IDS = ("UI_C_FILE_1", "UI_C_FILE_2", "UI_C_FILE_3", "UI_C_FILE_4")

# LOGS' colours by quantity (log_series.c) and the panel's theme.
SERIES = ROOT / "shared" / "ui" / "logs" / "log_series.c"


def themes() -> dict[str, dict[str, str]]:
    """Reads the panel's palettes.

    Returns:
        "dark" and "light", each a role's colour as #rrggbb.

    Raises:
        TableError: A theme is missing from ui_theme.c.
    """
    src = (ROOT / "shared" / "theme" / "ui_theme.c").read_text(
        encoding="utf-8")
    out = {}
    for theme in ("DARK", "LIGHT"):
        m = re.search(rf"\[UI_THEME_{theme}\]\s*=\s*\{{(.*?)\n    \}}",
                      src, re.S)
        if m is None:
            raise TableError(f"no UI_THEME_{theme} in ui_theme.c")
        out[theme.lower()] = {
            c.group(1): "#%02x%02x%02x" % tuple(
                int(v) for v in c.group(2, 3, 4))
            for c in re.finditer(r"\[(UI_C_\w+)\]\s*=\s*\{\s*(\d+),"
                                 r"\s*(\d+),\s*(\d+)\s*\}", m.group(1))}
    return out


def role(ident: str) -> str:
    """Gives a role's name in the viewer.

    Args:
        ident: A ui_color_id_t.

    Returns:
        The name without UI_C_.
    """
    return ident.removeprefix("UI_C_")


def series_colors() -> list[str]:
    """Reads what gives a series of a graph its colour on the panel.

    Returns:
        TypeScript lines: the units' roles, the columns of a measured
        position, the roles of series of no quantity and the roles' colours.

    Raises:
        TableError: A role is missing from a theme.
    """
    units = [(unit[1], role(ident[1]))
             for _, ((_, unit), (_, ident)) in table(SERIES, "k_unit")]
    rest = [role(v[1]) for _, v in table(SERIES, "k_rest")]
    used = sorted({r for _, r in units} | set(rest) | {"MEASURED"})
    out = ["", "/** A unit's colour role (log_series.c). */",
           "export const UNIT_ROLES: Readonly<Record<string, string>> = {"]
    out += [f"  {ts_str(u)}: '{r}'," for u, r in units]
    out += ["};", "/** The columns of a measured position, solid beside "
            "the command's dashes (log_field_measured()). */",
            "export const MEASURED: readonly string[] = ["
            + ", ".join(ts_str(n) for n in strings(
                table(LOGFILE / "log_fields.c", "k_measured"))) + "];",
            "/** The roles of series of no known quantity, by place. */",
            "export const REST_ROLES: readonly string[] = ["
            + ", ".join(f"'{r}'" for r in rest) + "];",
            "/** The roles' colours per theme (ui_theme.c). */",
            "export const SERIES_COLORS: Readonly<Record<'dark' | 'light', "
            "Readonly<Record<string, string>>>> = {"]
    for theme, cols in themes().items():
        for r in used:
            if f"UI_C_{r}" not in cols:
                raise TableError(f"no UI_C_{r} in the {theme} theme")
        out.append(f"  {theme}: {{ "
                   + ", ".join(f"{r}: '{cols[f'UI_C_{r}']}'" for r in used)
                   + " },")
    out.append("};")
    return out


def file_colors() -> list[str]:
    """Reads the 4 file colours of a comparison from the panel's themes.

    Returns:
        TypeScript lines of FILE_COLORS, dark and light, as #rrggbb.

    Raises:
        TableError: A theme or a colour is missing from ui_theme.c.
    """
    out = ["", "/** A comparison's file colours, files 1 to 4, per theme "
           "(ui_theme.c). */",
           "export const FILE_COLORS: Readonly<Record<'dark' | 'light', "
           "readonly string[]>> = {"]
    for theme, cols in themes().items():
        for ident in FILE_COLOR_IDS:
            if ident not in cols:
                raise TableError(f"no {ident} in the {theme} theme")
        out.append(f"  {theme}: ["
                   + ", ".join(f"'{cols[i]}'" for i in FILE_COLOR_IDS)
                   + "],")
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
                    help="fail if a file differs from the C tables")
    args = ap.parse_args(argv)
    files = {OUT: emit(), **{
        OUT.with_name(file): word_file(name, what, rows)
        for file, name, what, rows in WORD_FILES}}
    stale = [path.name for path, text in files.items() if not path.exists()
             or path.read_text(encoding="utf-8") != text]
    if args.check:
        for name in stale:
            print(f"viewer/src/gen/{name} is out of date; run "
                  "tools/gen_log_presets.py", file=sys.stderr)
        if not stale:
            print("viewer/src/gen is up to date")
        return 1 if stale else 0
    OUT.parent.mkdir(parents=True, exist_ok=True)
    for path, text in files.items():
        path.write_text(text, encoding="utf-8")
        print(f"wrote viewer/src/gen/{path.name}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
