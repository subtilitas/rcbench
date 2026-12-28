"""Hold the error texts of the panel to a number of words.

Whoever reads an error stands at the bench.  tools/check_texts.py --check
runs this rule over the texts of the two tables (shared/text/include/
ui_text.def and node_text.def), in English and in German:

- a line that says what went wrong has LINE_WORDS words or fewer: the alerts
  (ALERT_), the bus-fault screen's lines (BF_, CAN_) and every text that
  refuses something (tools/refusal_texts.py);
- the box a chip of the band opens (BH_) and a page's explanation
  (_ABOUT, _NOTE) have BOX_WORDS words or fewer, each paragraph.

A word is what stands between two spaces.  Both limits are the longest text
of their kind that reads well.  A text over its limit is shortened; there is
no list of exceptions.

SPDX-License-Identifier: MIT
"""

from __future__ import annotations

import re
import sys

import refusal_texts
import textdb

LINE_WORDS = 20     # "The bench is in use: ..." (P_UP_GATE), in German
BOX_WORDS = 40      # the logic analyser's box (BH_MODE_LA), in English

BOX = re.compile(r"^BH_|_(?:ABOUT|NOTE)$")
LINE = re.compile(r"^(?:ALERT|BF|CAN)_")


def limit_of(text: textdb.Text) -> int | None:
    """The most words a text may have.

    Args:
        text: An entry of textdb.read_all().

    Returns:
        LINE_WORDS, BOX_WORDS, or None for a text that is no error's.
    """
    if text.path not in refusal_texts.TABLES or not text.macro:
        return None
    if text.key.startswith("BH_"):
        return BOX_WORDS
    if LINE.match(text.key):
        return LINE_WORDS
    if refusal_texts.refuses(text):
        return BOX_WORDS if BOX.search(text.key) else LINE_WORDS
    return None


def problems(texts: list[textdb.Text]) -> list[str]:
    """Finds the error texts with too many words.

    Args:
        texts: The result of textdb.read_all().

    Returns:
        One line per text and language over its limit.
    """
    out = []
    for text in texts:
        limit = limit_of(text)
        if limit is None:
            continue
        for lang, words in (("English", text.en), ("German", text.german)):
            have = len(words.split())
            if have > limit:
                out.append(f"{text.path}:{text.line}: {text.key}: {have} "
                           f"words in {lang}, at most {limit}")
    return out


def check(texts: list[textdb.Text]) -> int:
    """Prints the texts over their limit.

    Args:
        texts: The result of textdb.read_all().

    Returns:
        1 when one is over, else 0.
    """
    found = problems(texts)
    for line in found:
        print(line, file=sys.stderr)
    if found:
        print("an error says what to do first, then why, in few words",
              file=sys.stderr)
        return 1
    count = sum(limit_of(t) is not None for t in texts)
    print(f"{count} error texts within {LINE_WORDS} words a line and "
          f"{BOX_WORDS} a box")
    return 0
