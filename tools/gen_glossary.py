#!/usr/bin/env python3
"""Write the glossary's table on the Language pages.

shared/text/glossary.tsv holds the words of the interface.  This tool
writes them as a table between the two marks

    <!-- glossary -->
    <!-- /glossary -->

of docs/Language.md and docs/Language-de.md, one row a term, the German
page with the German notes.

    tools/gen_glossary.py             write both tables
    tools/gen_glossary.py --check     exit 1 if one differs from the file

SPDX-License-Identifier: MIT
"""

from __future__ import annotations

import argparse
import re
import sys
from pathlib import Path

import textdb

ROOT = Path(__file__).resolve().parent.parent
BLOCK = re.compile(r"(<!-- glossary -->\n).*?(<!-- /glossary -->)", re.S)
# Page: the language of its notes and its column titles.
PAGES = {
    "docs/Language.md": ("en", ("English", "German", "Meaning or use",
                                "Not")),
    "docs/Language-de.md": ("de", ("Englisch", "Deutsch",
                                   "Bedeutung oder Gebrauch", "Nicht")),
}


def avoided(term: textdb.Term) -> str:
    """The forbidden words of a term as a reader sees them.

    Args:
        term: The term.

    Returns:
        The English ones, then the German ones, the marks of the patterns
        taken out ("Node-*" is "Node-…"), each word once.
    """
    words = [w.lstrip("!=").replace("*", "…")
             for w in term.not_en + term.not_de]
    return ", ".join(dict.fromkeys(words))


def table(terms: list[textdb.Term], lang: str,
          titles: tuple[str, ...]) -> str:
    """Writes the glossary as a Markdown table.

    Args:
        terms: The glossary.
        lang: The language of the notes, "en" or "de".
        titles: The titles of the 4 columns.

    Returns:
        The table's lines.
    """
    rows = [titles, ("---",) * len(titles)]
    rows += [(t.en, t.de, t.note_en if lang == "en" else t.note_de,
              avoided(t)) for t in terms]
    return "".join("|" + "".join(f" {c} |" if c else " |" for c in row)
                   + "\n" for row in rows)


def page(text: str, terms: list[textdb.Term], name: str) -> str:
    """Puts the table into a page.

    Args:
        text: The page.
        terms: The glossary.
        name: The page's path, a key of PAGES.

    Returns:
        The page with today's table.

    Raises:
        textdb.TextError: The page does not hold the two marks once.
    """
    if len(BLOCK.findall(text)) != 1:
        raise textdb.TextError(f"{name}: the marks <!-- glossary --> and "
                               "<!-- /glossary --> are not there once")
    lang, titles = PAGES[name]
    body = table(terms, lang, titles)
    return BLOCK.sub(lambda m: m[1] + body + m[2], text)


def main(argv: list[str] | None = None, root: Path | None = None) -> int:
    """Writes the tables, or compares them with --check.

    Args:
        argv: The arguments; None takes the command line's.
        root: The tree's root; the repository when None.

    Returns:
        0 when written or up to date, 1 when --check finds a difference.
    """
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("--check", action="store_true",
                    help="fail if a page's table differs from the glossary")
    args = ap.parse_args(argv)
    root = root or ROOT
    textdb.require_tables(root)
    terms = textdb.glossary(root / textdb.GLOSSARY_PATH)
    stale = 0
    for name in PAGES:
        path = root / name
        have = path.read_text(encoding="utf-8")
        want = page(have, terms, name)
        if args.check:
            if want != have:
                print(f"{name}: the glossary is out of date; run "
                      "tools/gen_glossary.py", file=sys.stderr)
                stale += 1
            continue
        path.write_text(want, encoding="utf-8", newline="\n")
        print(f"wrote {name}")
    if args.check and not stale:
        print(f"{len(terms)} terms, both pages are up to date")
    return 1 if stale else 0


if __name__ == "__main__":
    sys.exit(main())
