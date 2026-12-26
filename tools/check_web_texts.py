#!/usr/bin/env python3
"""Fail when a web page shows a text in one language only.

The sources of the configurator, the flasher, the log viewer and the inlay
creator hold each text as a pair of English and German, which
tools/textdb.py reads.  Three things pass that by, and each is a finding:

- a text or a label of index.html that is in no pair of the page, so the
  page keeps it when the language changes.  Text inside an element with a
  `lang` attribute is left out: the noscript sentences stand there once in
  each language, and the EN and DE buttons;
- a word written into a template literal of markup: `<b>Files</b>`;
- a choice by the language in the code, `lang === 'de' ? '...' : '...'`,
  which belongs into the page's table.  The language's own code, a locale
  and a folder are no text.

    python3 tools/check_web_texts.py           # list the findings
    python3 tools/check_web_texts.py --check   # and fail on one

The page's own tests hold its tables to a text in both languages.  A text
the code puts together from single words is not found.

SPDX-License-Identifier: MIT
"""

from __future__ import annotations

import argparse
import html
import re
import sys
from html.parser import HTMLParser
from pathlib import Path

import textdb

ROOT = Path(__file__).resolve().parent.parent
PAGES = ("configurator", "flasher", "viewer", "inlay")
LABELS = ("title", "aria-label", "placeholder", "alt")
# Elements without an end tag.
VOID = {"meta", "link", "br", "img", "input", "hr", "source", "wbr"}
WORD = re.compile(r"[A-Za-zÄÖÜäöüß]{2}")
TEMPLATE = re.compile(r"`(?:[^`\\]|\\.)*`", re.S)
IN_MARKUP = re.compile(
    r">\s*([^<>${}`&|=]*[A-Za-zÄÖÜäöüß]{2}[^<>${}`&|=]*?)\s*</"
    r"|\b(?:title|aria-label|placeholder|alt)=\"([^\"${}]+)\"")
CHOICE = re.compile(
    r"""\blang\s*[!=]==?\s*['"](?:de|en)['"]\s*\?\s*\(?\s*(['"`])(.*?)\1""")
NO_TEXT = re.compile(r"(?:de|en)(?:-[A-Z]{2})?|[\w.-]*/[\w./-]*")


def plain(text: str) -> str:
    """A text without markup, its entities resolved, white space folded."""
    return " ".join(html.unescape(re.sub(r"<[^>]*>", "", text)).split())


class Page(HTMLParser):
    """Collects the visible texts of an index.html, with their lines."""

    def __init__(self) -> None:
        """Starts outside of every element."""
        super().__init__()
        self.found: list[tuple[int, str]] = []
        self._open: list[tuple[str, bool]] = []

    def handle_starttag(self, tag: str,
                        attrs: list[tuple[str, str | None]]) -> None:
        """Takes the labels of an element."""
        names = dict(attrs)
        skip = tag in ("script", "style") or bool(self._open) \
            and self._open[-1][1] or "lang" in names and tag != "html"
        if not skip:
            for name in LABELS:
                self._take(names.get(name) or "")
        if tag not in VOID:
            self._open.append((tag, skip))

    def handle_endtag(self, tag: str) -> None:
        """Leaves the element."""
        while self._open and self._open.pop()[0] != tag:
            pass

    def handle_data(self, data: str) -> None:
        """Takes a text."""
        if not (self._open and self._open[-1][1]):
            self._take(data)

    def _take(self, text: str) -> None:
        """Keeps a text that holds a word."""
        if WORD.search(text):
            self.found.append((self.getpos()[0], plain(text)))


def check(root: Path | None = None) -> list[str]:
    """Finds the texts that stand in one language.

    Args:
        root: The tree's root; the repository when None.

    Returns:
        "path:line: what" per finding.
    """
    root = root or ROOT
    out = []
    files = [p for p in textdb.tree_files(root)
             if textdb.reader_of(p) is textdb.ts_pairs
             and (root / p).is_file()]
    for page in PAGES:
        sources = {p: (root / p).read_text(encoding="utf-8")
                   for p in files if textdb.web_kind(p) == page}
        # The generated tables too: a page shows the panel's words.
        known = {plain(w) for t in textdb.filled(
            [t for p, src in sources.items() for t in textdb.ts_pairs(p, src)],
            root) for w in (t.en, t.german)}
        index = root / page / "index.html"
        if index.is_file():
            parser = Page()
            parser.feed(index.read_text(encoding="utf-8"))
            out += [f"{page}/index.html:{n}: {text!r} is in no pair of the "
                    "page" for n, text in parser.found if text not in known]
        for path, src in sources.items():
            for m in CHOICE.finditer(src):
                if WORD.search(m[2]) and not NO_TEXT.fullmatch(m[2]):
                    out.append(f"{path}:{src.count(chr(10), 0, m.start()) + 1}"
                               f": {m[2]!r} is chosen by the language here: "
                               "put the pair into the page's table")
            for t in TEMPLATE.finditer(src):
                for m in IN_MARKUP.finditer(t[0]):
                    at = t.start() + m.start()
                    text = m[1] or m[2]
                    if WORD.search(text):
                        out.append(f"{path}:{src.count(chr(10), 0, at) + 1}: "
                                   f"{text!r} is in one language")
    return out


def main(argv: list[str] | None = None) -> int:
    """Runs the check.

    Args:
        argv: The arguments; those of the command line when None.

    Returns:
        1 with --check and a finding, else 0.
    """
    parser = argparse.ArgumentParser(description=__doc__.split("\n\n")[0])
    parser.add_argument("--check", action="store_true",
                        help="exit 1 on a finding")
    args = parser.parse_args(argv)
    textdb.require_tables(ROOT)
    found = check()
    for line in found:
        print(line)
    if not found:
        print("web texts: each in English and in German")
    return 1 if args.check and found else 0


if __name__ == "__main__":
    sys.exit(main())
