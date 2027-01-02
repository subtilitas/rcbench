#!/usr/bin/env python3
"""Hold every text to the glossary's words.

shared/text/glossary.tsv names a word for each concept and the words that
are not to be used for it.  This tool finds those forbidden words in

- every text with an English and a German (tools/textdb.py): the text
  tables of the panel and of the nodes, the ESC profiles and the web
  pages;
- the prose of the Markdown pages tools/check_prose.py reads: docs/,
  help/content/, the READMEs.  Code, code spans, link targets and the
  glossary's own table are not prose.

English texts are held to the English list, German ones to the German list.
On a page a word in capitals is not counted: it names a label, which the
texts are held for, or a register.  A word the glossary writes with "!"
(RSN9) is counted there in capitals too.

--check also holds every text of the two tables that refuses something to
naming a way out, or to a line in tools/check_texts_refusals.txt
(tools/refusal_texts.py), and every buffer of the C code to the texts it
takes (tools/text_buffers.py), and each device to one way of writing its
name (tools/device_names.py), and the error texts to a number of words
(tools/text_length.py), and every German text to "die RCbench"
(tools/rcbench_gender.py).

The uses that stand in the tree are counted in
tools/check_texts_baseline.txt, one count for each file, term and language.
--check fails where a file holds more of them than its count, and where a
count of the two text tables has no reason.  Fewer is no failure: the run
names what --update takes off.

    tools/check_texts.py                 the uses by term and kind of place
    tools/check_texts.py --list TERM     every use of one term, such as node
    tools/check_texts.py --check         exit 1 on a use over the baseline
    tools/check_texts.py --update        lower the counts to today's
    tools/check_texts.py --update PATH|TERM...
                                         write today's counts of these files
                                         or terms, higher ones too: for a
                                         page that moved or was split, and
                                         for a word new in the glossary

SPDX-License-Identifier: MIT
"""

from __future__ import annotations

import argparse
import functools
import re
import sys
from collections import Counter, defaultdict
from collections.abc import Iterator
from dataclasses import dataclass
from pathlib import Path

import check_prose
import device_names
import rcbench_gender
import refusal_texts
import state_words
import text_buffers
import text_length
import textdb

ROOT = Path(__file__).resolve().parent.parent
BASELINE_PATH = "tools/check_texts_baseline.txt"

BASELINE_HEAD = """\
# The forbidden words of shared/text/glossary.tsv that stand in the tree.
# One count a line: the file, the term with its language, the number of
# uses, split by tabs; for the two text tables also the reason why they stay.
# tools/check_texts.py --check fails on a file with more; a change that
# removes some lowers the counts with tools/check_texts.py --update.
"""

# The generated table on the Language pages (tools/gen_glossary.py).
GLOSSARY_BLOCK = re.compile(r"<!-- glossary -->.*?<!-- /glossary -->", re.S)
# What a web text holds besides words: markup and its fields.
MARKUP = re.compile(r"<[^<>]*>|\$?\{[^{}]*\}")
# The kinds of place of the report, in its order.
PLACES = ("table", "node", "profile", "web", "help", "docs")
SHOWN = 12      # the uses named for one count that is exceeded


@dataclass(frozen=True)
class Use:
    """One forbidden word in one text."""

    path: str       # the file, from the root
    line: int       # its line, 1-based
    place: str      # one of PLACES
    term: str       # the glossary's key and the language: "node.de"
    word: str       # the forbidden word as it stands there
    text: str       # the text or the line that holds it
    name: str = ""  # the text's ID, "" on a page


def pattern(word: str) -> str:
    """Turns a forbidden word of the glossary into a regular expression.

    Args:
        word: The word as glossary.tsv writes it ("=Link", "Node*").

    Returns:
        The expression.  A space matches any run of white space.
    """
    word = word.removeprefix("!")
    exact = word.startswith("=")
    body = word[1:] if exact else word
    body = re.escape(body).replace(r"\*", r"[\w-]*")
    body = re.sub(r"(?:\\ )+", lambda _: r"\s+", body)
    return (r"(?<![\w-])" + ("" if exact else "(?i:") + body
            + ("" if exact else ")") + r"(?![\w-])")


@functools.lru_cache(maxsize=8)
def rules(terms: tuple[textdb.Term, ...],
          lang: str) -> tuple[tuple[str, str, re.Pattern[str], bool], ...]:
    """Gives the expressions of the forbidden words.

    Args:
        terms: The glossary.
        lang: "en" or "de".

    Returns:
        (the term's key with the language, a part every match holds, in
        lower case, the expression, whether a page's word in capitals is
        a use) per word.
    """
    out = []
    for term in terms:
        for word in term.not_en if lang == "en" else term.not_de:
            part = max(re.split(r"[\s*]+", word.lstrip("!=")), key=len)
            out.append((f"{term.key}.{lang}", part.lower(),
                        re.compile(pattern(word)), word.startswith("!")))
    return tuple(out)


def hits(text: str, terms: tuple[textdb.Term, ...], lang: str,
         page: bool = False) -> list[tuple[int, str, str]]:
    """Finds the forbidden words of one text.

    Args:
        text: The text.
        terms: The glossary.
        lang: "en" or "de".
        page: True for a Markdown page, where a word in capitals names a
            label or a register and is no use, except for a word the
            glossary writes with "!".

    Returns:
        (offset, term with language, word) per use, in order.  Where two
        words overlap, the one that starts first counts, and of two at one
        place the longer.
    """
    low = text.lower()
    found = [(m.start(), -m.end(), key, m.group())
             for key, part, rule, always in rules(terms, lang) if part in low
             for m in rule.finditer(text)
             if always or not (page and m.group().isupper())]
    out = []
    end = 0
    for start, stop, key, word in sorted(found):
        if start >= end:
            out.append((start, key, " ".join(word.split())))
            end = -stop
    return out


def place_of(text: textdb.Text) -> str:
    """The place of PLACES a text is counted under."""
    if text.kind == "code":
        return "node"
    return text.kind if text.kind in PLACES else "web"


def uses(root: Path | None = None) -> Iterator[Use]:
    """Finds every forbidden word of the tree.

    Args:
        root: The tree's root; the repository when None.

    Yields:
        The uses, the texts' first, then the pages'.
    """
    root = root or ROOT
    terms = tuple(textdb.glossary(root / textdb.GLOSSARY_PATH))
    for text in textdb.read_all(root):
        for lang, words in (("en", text.en), ("de", text.de or "")):
            words = MARKUP.sub(" ", words)
            for _, key, word in hits(words, terms, lang):
                yield Use(text.path, text.line, place_of(text), key, word,
                          words, text.name)
    for path in textdb.tree_files(root):
        if not check_prose.in_scope(path) or not (root / path).is_file():
            continue
        src = (root / path).read_text(encoding="utf-8")
        view = check_prose.prose_view(
            GLOSSARY_BLOCK.sub(check_prose.blank, src))
        lang = "de" if check_prose.is_german(path) else "en"
        lines = src.split("\n")
        for at, key, word in hits(view, terms, lang, True):
            row = src.count("\n", 0, at)
            yield Use(path, row + 1,
                      "help" if path.startswith("help/") else "docs", key,
                      word, lines[row].strip())


def counted(found: list[Use]) -> Counter[tuple[str, str]]:
    """Counts the uses by file and term."""
    return Counter((u.path, u.term) for u in found)


def read_baseline(path: Path) -> Counter[tuple[str, str]]:
    """Reads the baseline.

    Args:
        path: The file; a missing one is an empty baseline.

    Returns:
        The count of each (file, term).

    Raises:
        SystemExit: A line is not a file, a term and a count split by tabs, a
            line of a text table has no reason, or a line stands twice.
    """
    out: Counter[tuple[str, str]] = Counter()
    if not path.is_file():
        return out
    for num, line in enumerate(path.read_text(encoding="utf-8").splitlines(),
                               1):
        if not line.strip() or line.startswith("#"):
            continue
        cells = line.split("\t")
        if len(cells) not in (3, 4) or not cells[2].isdigit():
            raise SystemExit(f"{path.name}:{num}: not a file, a term and a "
                             "count split by tabs")
        if (cells[0] in refusal_texts.TABLES
                and not "".join(cells[3:]).strip()):
            raise SystemExit(f"{path.name}:{num}: a word of a text table "
                             "stays with a reason, after a tab, or is changed")
        if (cells[0], cells[1]) in out:
            raise SystemExit(f"{path.name}:{num}: stands twice")
        out[cells[0], cells[1]] = int(cells[2])
    return out


def reasons(path: Path) -> dict[tuple[str, str], str]:
    """Reads the reasons of the baseline by file and term."""
    if not path.is_file():
        return {}
    rows = [line.split("\t") for line in
            path.read_text(encoding="utf-8").splitlines()
            if not line.startswith("#")]
    return {(r[0], r[1]): r[3] for r in rows if len(r) == 4}


def write_baseline(path: Path, counts: Counter[tuple[str, str]]) -> None:
    """Writes the baseline, sorted, a count of 0 left out, reasons kept."""
    why = reasons(path)
    rows = [f"{file}\t{term}\t{n}"
            + (f"\t{why[file, term]}" if (file, term) in why else "") + "\n"
            for (file, term), n in sorted(counts.items()) if n]
    path.write_text(BASELINE_HEAD + "".join(rows), encoding="utf-8",
                    newline="\n")


def lowered(have: Counter[tuple[str, str]], base: Counter[tuple[str, str]],
            named: list[str]) -> Counter[tuple[str, str]]:
    """Gives the baseline --update writes.

    Args:
        have: Today's counts.
        base: The baseline.
        named: The files and the terms ("node" or "node.de") whose counts
            may rise.

    Returns:
        Today's count for what is named, and the lower of the two for
        every other line.
    """
    rise = set(named)
    return Counter({(path, term): have[path, term]
                    if rise & {path, term, term.rsplit(".", 1)[0]}
                    else min(have[path, term], base[path, term])
                    for path, term in set(have) | set(base)})


def advice(term: str, terms: list[textdb.Term]) -> str:
    """The word the glossary has for a term such as "node.de"."""
    key, lang = term.rsplit(".", 1)
    row = next(t for t in terms if t.key == key)
    return row.en if lang == "en" else row.de


def check(found: list[Use], base: Counter[tuple[str, str]],
          terms: list[textdb.Term]) -> int:
    """Prints what is over the baseline and what is under it.

    Args:
        found: The uses of the tree.
        base: The baseline.
        terms: The glossary.

    Returns:
        1 when a file holds more uses of a term than its count, else 0.
    """
    have = counted(found)
    over = sorted(k for k in have if have[k] > base[k])
    under = sum(base[k] - have[k] for k in base if have[k] < base[k])
    for path, term in over:
        print(f"{path}: {term}: {have[path, term]} uses, the baseline has "
              f"{base[path, term]}; the glossary's word is "
              f"\"{advice(term, terms)}\"", file=sys.stderr)
        rows = [u for u in found if (u.path, u.term) == (path, term)]
        for u in rows[:SHOWN]:
            name = f" {u.name}" if u.name else ""
            print(f"  {path}:{u.line}:{name} {u.word}: "
                  f"{check_prose.excerpt(u.text, u.word, 100)}",
                  file=sys.stderr)
        if len(rows) > SHOWN:
            print(f"  and {len(rows) - SHOWN} more: tools/check_texts.py "
                  f"--list {term}", file=sys.stderr)
    if under:
        print(f"{under} use(s) fewer than the baseline: "
              "tools/check_texts.py --update takes them off")
    if over:
        print("a new use of a word the glossary forbids "
              f"({textdb.GLOSSARY_PATH})", file=sys.stderr)
        return 1
    print(f"no new forbidden word; {sum(have.values())} in the baseline")
    return 0


def summary(found: list[Use]) -> str:
    """The uses by term and place, as a table."""
    by: dict[str, Counter[str]] = defaultdict(Counter)
    for u in found:
        by[u.term][u.place] += 1
    rows = [f"{'term':<20}" + "".join(f"{p:>8}" for p in (*PLACES, "all"))]
    for term, n in sorted(by.items(), key=lambda x: (-x[1].total(), x[0])):
        rows.append(f"{term:<20}" + "".join(f"{n[p]:>8}" for p in PLACES)
                    + f"{n.total():>8}")
    rows.append(f"{'all':<20}" + "".join(
        f"{sum(n[p] for n in by.values()):>8}" for p in PLACES)
        + f"{len(found):>8}")
    return "\n".join(rows)


def main(argv: list[str] | None = None, root: Path | None = None) -> int:
    """Lists, checks or counts the forbidden words.

    Args:
        argv: The arguments; None takes the command line's.
        root: The tree's root; the repository when None.

    Returns:
        1 for --check with a use over the baseline or a refusal without a
        way out, else 0.
    """
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    group = ap.add_mutually_exclusive_group()
    group.add_argument("--check", action="store_true",
                       help="exit 1 on a use the baseline does not hold and "
                       "on a refusal that names no way out")
    group.add_argument("--update", nargs="*", metavar="PATH|TERM",
                       help="lower the baseline to today's counts; for the "
                       "files and terms named, write today's counts")
    group.add_argument("--list", metavar="TERM",
                       help="every use of a term: node, or node.de")
    args = ap.parse_args(argv)
    root = root or ROOT
    # A Windows console writes the text in its own code page otherwise.
    for stream in (sys.stdout, sys.stderr):
        if hasattr(stream, "reconfigure"):
            stream.reconfigure(encoding="utf-8")
    terms = textdb.glossary(root / textdb.GLOSSARY_PATH)
    found = list(uses(root))
    base = read_baseline(root / BASELINE_PATH)
    if args.check:
        return max(check(found, base, terms),
                   refusal_texts.check(textdb.read_all(root), root),
                   text_buffers.check(textdb.read_all(root), root),
                   device_names.check(root),
                   rcbench_gender.check(root),
                   state_words.check(textdb.read_all(root), root),
                   text_length.check(textdb.read_all(root)))
    if args.update is not None:
        named = [Path(p).as_posix() for p in args.update]
        write_baseline(root / BASELINE_PATH,
                       lowered(counted(found), base, named))
        print(f"wrote {BASELINE_PATH}")
        return 0
    if args.list:
        keys = {t.key for t in terms}
        if args.list.rsplit(".", 1)[0] not in keys:
            sys.exit(f"no term {args.list}; the terms are "
                     f"{', '.join(sorted(keys))}")
        for u in found:
            if args.list in (u.term, u.term.rsplit(".", 1)[0]):
                name = f" {u.name}" if u.name else ""
                print(f"{u.path}:{u.line}:{name} {u.word}: "
                      f"{check_prose.excerpt(u.text, u.word, 100)}")
        return 0
    print(summary(found))
    return 0


if __name__ == "__main__":
    sys.exit(main())
