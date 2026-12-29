#!/usr/bin/env python3
"""Find the forms a Doxygen comment does not take.

tools/doc_check.py lists what this module finds with Doxygen's own warnings
and holds both to its baseline:

- text behind `@file` on its line: Doxygen takes it for the file's name, which
  a rename leaves wrong.  Every C file git tracks, the tests too;
- a `@return` that names no value: `true then`, `it`, `the value`,
  `true when it does`.  The Doxygen page shows it without the brief beside it;
- a `@param` whose name ends in a unit (`now_ms`, `rate_hz`) or is a clock
  (`now The clock.`) and whose text names none.

The last two hold for the files Doxygen reads.

Three limits count, for each file, what tools/doc_gaps_baseline.txt holds and
tools/doc_check.py may only lower (`long_brief`, `type_param`, `same_field`):

- a `@brief` of more than BRIEF_WORDS words;
- a `@param` whose text names only a type or says only "the value": `buf The
  bytes.` tells what the type of `buf` already says;
- a trailing `/**< */` comment whose text stands more than FIELD_REPEATS times
  in one file: each copy past the third.  A text that says the same of many
  fields says nothing of any of them.

    python3 tools/doc_forms.py --check    exit 1 on text behind `@file`
    python3 tools/doc_forms.py --write    take the text behind `@file` out

SPDX-License-Identifier: MIT
"""

from __future__ import annotations

import argparse
import pathlib
import re
import sys

from lib.git import tracked

REPO = pathlib.Path(__file__).resolve().parent.parent

NAMED_FILE = "@file block names the file: write @file alone"
BARE_RETURN = "@return names no value: {}"
NO_UNIT = "@param {} names no unit: {}"

SOURCES = (".c", ".cc", ".cpp", ".h", ".hpp", ".def", ".inc", ".pio",
           ".c.in", ".h.in")
_SKIPPED = ("third_party/", "hardware/")

#: The words that alone say nothing of what a function returns.
EMPTY_WORDS = frozenset(
    "a an answer both do does done else false if is it not otherwise result "
    "so that the them then this to true value verdict what when "
    "whether".split())

#: The end of a parameter's name, and what its text may call the unit.
UNITS = {
    "ms": r"ms|milliseconds?", "us": r"us|µs|microseconds?",
    "ns": r"ns|nanoseconds?", "s": r"s|seconds?",
    "mv": r"mV|millivolts?", "v": r"V|volts?",
    "ma": r"\d*mA|milliamperes?|milliamps?", "mw": "mW",
    "hz": r"Hz|kbit/s|(?:ticks|frames|samples) (?:a|per) second",
    "khz": "kHz", "rpm": "rpm", "mm": "mm", "um": "um|µm",
    "px": "px|pixels?", "pct": r"%|percent", "mah": "mAh",
    "deg": r"deg|degrees?|°",
}
#: The names of a point in time or a span, and the texts that say it is one.
CLOCKS = frozenset("now then since age elapsed timeout period delay "
                   "interval duration".split())
_CLOCK_TEXT = re.compile(
    r"(?:the |its )?(?:clock|time|now|age|arrival|start)\b", re.I)
_TIME_UNIT = r"ms|us|µs|ns|s|ticks?|(?:milli|micro|nano)?seconds?|time unit"

#: The most words a `@brief` holds; a longer one belongs in the details.
BRIEF_WORDS = 40
#: How often one trailing field comment may stand in a file.
FIELD_REPEATS = 3
#: The words a `@param` text may hold and still name nothing but a type.
TYPE_WORDS = frozenset(
    "a an the of to value values byte bytes number numbers integer int uint "
    "signed unsigned long short char float double bool boolean void const "
    "struct enum pointer ptr".split())

_TYPE_NAME = re.compile(r"u?int\d+_t|[a-z]\w*_t|[us](?:8|16|32|64)")

_BLOCK = re.compile(r"/\*[*!](?!/).*?\*/", re.S)
_FILE = re.compile(
    r"([@\\]file)\b[ \t]+(?!\*/|[@\\])[^\n]*?(?=[ \t]*(?:\*/|\n))")
_TAG = re.compile(
    r"[@\\](return|returns|param(?:\[[^\]]*\])?)(?!\w)[ \t]*(.*?)"
    r"(?=\n\s*\n|[@\\](?:param|returns?|retval|note|brief|warning|pre|post|"
    r"see|sa)\b|[@\\]\}|\*/)", re.S)


def named_files(text: str) -> list[int]:
    """Find the `@file` commands with text behind them.

    Args:
        text: A source.

    Returns:
        The line of each.
    """
    return [text.count("\n", 0, block.start() + m.start()) + 1
            for block in _BLOCK.finditer(text)
            for m in _FILE.finditer(block[0])]


def bare_file(text: str) -> str:
    """Take the text behind `@file` out.

    Args:
        text: A source.

    Returns:
        The source with each `@file` alone.
    """
    return _BLOCK.sub(lambda b: _FILE.sub(r"\1", b[0]), text)


def tags(text: str) -> list[tuple[int, str, str]]:
    """List the `@param` and `@return` of a source.

    Args:
        text: A source.

    Returns:
        Each one's line, `param` or `return`, and its text on one line.
    """
    found = []
    for block in _BLOCK.finditer(text):
        # The star that begins a line is no text; the offsets stay.
        body = re.sub(r"(\n[ \t]*)\*(?!/)", r"\1 ", block[0])
        for m in _TAG.finditer(body):
            line = text.count("\n", 0, block.start() + m.start()) + 1
            found.append((line, "param" if m[1].startswith("param")
                          else "return", " ".join(m[2].split())))
    return found


def empty_return(text: str) -> bool:
    """Tell whether a `@return` says nothing of the value.

    Args:
        text: Its text.

    Returns:
        True when each word is one of EMPTY_WORDS, and for no text.
    """
    return all(word in EMPTY_WORDS
               for word in re.findall(r"\w+", text.lower()))


def lacks_unit(name: str, text: str) -> bool:
    """Tell whether a parameter has a unit that its text does not name.

    Args:
        name: The parameter.
        text: What `@param` says of it.

    Returns:
        True for a name that ends in a unit, or a clock, without the unit in
        the text.  A constant with the unit at its end names it, and a
        parameter that is not used needs none.
    """
    if re.match(r"(?:not used|unused)\b", text, re.I):
        return False
    end = name.rsplit("_", 1)[-1].lower() if "_" in name else ""
    if end in UNITS:
        want = UNITS[end]
        if re.search(rf"\w_{end}\b", re.sub(rf"\b{name}\b", "", text), re.I):
            return False
    elif name in CLOCKS and _CLOCK_TEXT.match(text):
        want = _TIME_UNIT
    else:
        return False
    return not re.search(rf"(?<![A-Za-z])(?:{want})(?![A-Za-z])", text, re.I)


def tag_problems(text: str) -> list[tuple[int, str]]:
    """Find the bare `@return` and the `@param` without its unit.

    Args:
        text: A source.

    Returns:
        The line and the message of each.
    """
    found = []
    for line, kind, said in tags(text):
        if kind == "return":
            if empty_return(said):
                found.append((line, BARE_RETURN.format(said or "no text")))
            continue
        name, _, said = said.partition(" ")
        if lacks_unit(name, said):
            found.append((line, NO_UNIT.format(name, said)))
    return found


def _stripped(block: str) -> str:
    """Take the star that begins each line out of a comment block.

    Args:
        block: A comment block.

    Returns:
        The block, the offsets kept.
    """
    return re.sub(r"(\n[ \t]*)\*(?!/)", r"\1 ", block)


_BRIEF = re.compile(
    r"[@\\]brief\b(.*?)(?=\n[ \t]*\n|\n[ \t]*[@\\][A-Za-z]+|\*/|\Z)", re.S)


def long_briefs(text: str) -> list[tuple[int, str]]:
    """Find the `@brief` of more than BRIEF_WORDS words.

    The brief ends at a blank line or at a command that starts a line.

    Args:
        text: A source.

    Returns:
        The line and the first words of each.
    """
    found = []
    for block in _BLOCK.finditer(text):
        for m in _BRIEF.finditer(_stripped(block[0])):
            words = m[1].split()
            if len(words) > BRIEF_WORDS:
                line = text.count("\n", 0, block.start() + m.start()) + 1
                found.append((line, " ".join(words[:4])))
    return found


def type_only(said: str) -> bool:
    """Tell whether the text of a `@param` names only a type.

    Args:
        said: The text after the parameter's name.

    Returns:
        True when each word is a word of TYPE_WORDS or a C type's name, and
        there is at least one.  `The bytes.` and `the value` count; `The
        bytes of the frame.` does not.
    """
    words = re.findall(r"[A-Za-z_0-9]+", said.lower())
    return bool(words) and all(
        w in TYPE_WORDS or _TYPE_NAME.fullmatch(w) for w in words)


def type_params(text: str) -> list[tuple[int, str]]:
    """Find the `@param` that says only what its type says.

    Args:
        text: A source.

    Returns:
        The line and the parameter of each.
    """
    found = []
    for line, kind, said in tags(text):
        name, _, rest = said.partition(" ")
        if kind == "param" and type_only(rest):
            found.append((line, name))
    return found


_FIELD = re.compile(r"/\*\*<(.*?)\*/", re.S)


def same_fields(text: str) -> list[tuple[int, str]]:
    """Find the trailing field comments that one file says again and again.

    Args:
        text: A source.

    Returns:
        The line and the text of each copy of a text that stands more than
        FIELD_REPEATS times, from the copy after the allowed ones on.
    """
    seen: dict[str, int] = {}
    found = []
    for m in _FIELD.finditer(text):
        said = " ".join(_stripped(m[1]).split()).rstrip(".").lower()
        if not said:
            continue
        seen[said] = seen.get(said, 0) + 1
        if seen[said] > FIELD_REPEATS:
            found.append((text.count("\n", 0, m.start()) + 1, said))
    return found


def c_files(root: pathlib.Path) -> list[str]:
    """List the C sources git tracks or would track.

    Args:
        root: The repository root.

    Returns:
        Their paths, without third-party code and the research records.
    """
    return [p for p in tracked(new=True, root=root)
            if p.endswith(SOURCES) and not p.startswith(_SKIPPED)
            and (root / p).is_file()]


def main(argv: list[str] | None = None) -> int:
    """Run the command line.

    Args:
        argv: Arguments after the program name; sys.argv when None.

    Returns:
        0 when every `@file` stands alone, 1 otherwise.
    """
    ap = argparse.ArgumentParser(description=(__doc__ or "").split("\n")[0])
    how = ap.add_mutually_exclusive_group(required=True)
    how.add_argument("--check", action="store_true")
    how.add_argument("--write", action="store_true")
    args = ap.parse_args(argv)
    bad = 0
    for path in c_files(REPO):
        text = (REPO / path).read_text(encoding="utf-8")
        lines = named_files(text)
        if lines and args.write:
            (REPO / path).write_text(bare_file(text), encoding="utf-8")
            print(f"doc_forms: wrote {path}")
        else:
            bad += len(lines)
            for line in lines:
                print(f"{path}:{line}: {NAMED_FILE}", file=sys.stderr)
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main())
