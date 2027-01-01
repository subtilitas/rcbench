#!/usr/bin/env python3
"""Hold the German state words of the tables to what they promise.

EIN and AUS name what an output does, and SICHER promises that nothing is
on.  Three ways of writing them say something else, and the glossary's list
of forbidden words cannot tell them apart:

- SICHER stands in the entries of SICHER_IN only, where a program has read
  the supplies as off as well, or a text asks for that state.
- "Halte EIN" is the German for "stop": the hold is named by its button
  ("Halte SERVO EIN 2s").
- EIN SERVO and EIN MOTOR read as "a servo" and "a motor": the noun comes
  first, as in NETZTEIL EIN.

tools/check_texts.py --check runs it.

SPDX-License-Identifier: MIT
"""

from __future__ import annotations

import re
import sys
from pathlib import Path

import refusal_texts
import textdb

ROOT = Path(__file__).resolve().parent.parent

#: The entries that may say SICHER, each with what stands behind the word.
SICHER_IN = {
    "BAND_SAFE": "the band, while ui_band_all_off()",
    "NSS_T_SAFE": "the servo node's pill, while nss_all_off()",
    "HG_OV_ARM": "the guide's item at the band's chip",
    "CREV_WHY_LOCKED": "asks for the supplies off as well",
    "IOM_RB_WAIT": "asks for the supplies off as well",
}

SICHER = re.compile(r"(?<!\w)SICHER(?!\w)")
HOLD_ON = re.compile(r"(?<!\w)(?:Halte|halte|HALTE) EIN(?!\w)")
ARTICLE = re.compile(r"EIN (?:SERVO|MOTOR)")


def faults(name: str, german: str) -> list[str]:
    """Finds what is wrong with the state words of one text.

    Args:
        name: The text's ID.
        german: Its German.

    Returns:
        One sentence a fault.
    """
    out = []
    if SICHER.search(german) and name not in SICHER_IN:
        out.append("SICHER promises that the supply is off too; the state "
                   "without pulses is SIGNAL AUS")
    if HOLD_ON.search(german):
        out.append("\"Halte EIN\" means stop; name the button, "
                   "\"Halte SERVO EIN 2s\"")
    if ARTICLE.fullmatch(german.strip()):
        out.append("EIN before the noun is the article; write SERVO EIN "
                   "or MOTOR EIN")
    return out


def check(texts: list[textdb.Text], root: Path) -> int:
    """Prints every fault of the two tables.

    Args:
        texts: The texts of the tree; those of other files are left out.
        root: The tree's root, unused: the texts carry their place.

    Returns:
        1 with a fault, or with an entry of SICHER_IN that does not say
        SICHER any more, else 0.
    """
    del root
    bad = 0
    table = [t for t in texts if t.path in refusal_texts.TABLES]
    for text in table:
        for why in faults(text.name, text.de or ""):
            print(f"{text.path}:{text.line}: {text.name}: {why}",
                  file=sys.stderr)
            bad = 1
    german = {t.name: t.de or "" for t in table}
    for name in SICHER_IN:
        if name in german and not SICHER.search(german[name]):
            print(f"tools/state_words.py: SICHER_IN names {name}, which does "
                  "not say SICHER", file=sys.stderr)
            bad = 1
    if not bad:
        print(f"SICHER stands in {len(SICHER_IN)} named entries")
    return bad
