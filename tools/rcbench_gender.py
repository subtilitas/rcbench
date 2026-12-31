"""Hold the German texts to "die RCbench".

The name of the bench is feminine in German: die RCbench, der RCbench in the
genitive and the dative, von der, zur, an der, in der, bei der.
tools/check_texts.py --check runs this over every text file of the tree and
fails on an article, a possessive or a contraction of another gender before
RCbench, in any case of letters:

- "den", "dem", "des", "das", "ein", "einen", "dein", "vom", "zum", "am",
  "im", "beim" and their like, which no feminine word takes;
- "der", "dieser", "jeder" where it is the masculine nominative: the feminine
  one stands after a noun ("Teile der RCbench") or a preposition ("mit der
  RCbench"), so any other word before it, and the start of a sentence, is a
  fault.

One or two adjectives may stand between, and "von Hand".  A line break
between the words is read over, also one between two string literals of a
source file and one with a comment mark.

Not held: a compound ("dem rcbench-Image"), a path or a node's name, a code
span, and CHANGELOG.md, which is English.  A pronoun in a later sentence is
not found.

SPDX-License-Identifier: MIT
"""

from __future__ import annotations

import re
import sys
from collections.abc import Iterator
from pathlib import Path

import check_prose
import textdb

# The files that hold texts; the models and boards have none in German.
SUFFIXES = (".md", ".ts", ".js", ".mjs", ".html", ".json", ".toml", ".py",
            ".c", ".h", ".cpp", ".def", ".tsv", ".csv", ".txt", ".yml",
            ".yaml", ".svg", ".sh", ".in", ".kt", ".xml")
# English, and the rule's own examples.
SKIPPED = ("CHANGELOG.md", "tools/rcbench_gender.py",
           "test/tools/test_rcbench_gender.py")

# Between two words: white space with what a source file puts at a line's end
# and start (quotes, a plus, a comment mark), markup and emphasis.
GAP = (r"(?:(?:\s|\\n|<[^<>\n]*>|&nbsp;|\*\*|__|\[)"
       r"|[\"']\s*[+\\]?\s*\n\s*\+?\s*[a-z]{0,2}[\"']"
       r"|\n\s*(?:\*|//+|\#+|>)\s)+")
# Words that end like an adjective and are none: "ein Netzteil, das die".
NO_ADJECTIVE = (r"(?!(?:die|der|den|dem|des|sie|wie|ohne|alle|diese[nmrs]?"
                r"|(?:[dmsk]?ein|ihr|unser|eur|jed|jen|welch)e[nmrs]?)\b)")
# "von Hand" and up to two adjectives.
MIDDLE = (rf"(?P<mid>(?:von{GAP}Hand{GAP})?"
          rf"(?:{NO_ADJECTIVE}[a-zäöüß-]+e[nmrs]?{GAP}){{0,2}})")
NAME = r"[\"'„“*_]?(?P<name>rcbench)\b(?![-/@_]|\.\w)"
NAME_RULE = re.compile(NAME, re.I)
REACH = 200     # how far before the name its article is looked for
# The words no feminine noun takes.
WRONG = (r"(?:den|dem|des|das|die(?:s|ses|sem|sen)|jede[nms]|jene[nms]"
         r"|welche[nms]|(?:ein|kein|mein|dein|sein|ihr|unser|euer)"
         r"|(?:ein|kein|mein|dein|sein|ihr|unser|eur)e[nms]"
         r"|vom|zum|beim|am|im|ans|ins|aufs|durchs|fürs|ums|vors|übers|unters"
         r"|vorm|überm|unterm|hinterm)")
# The words that are masculine in the nominative and feminine after a noun or
# a preposition.
EITHER = r"(?:der|dieser|jeder|jener|welcher)"
RULE = re.compile(rf"(?<![\w-])(?P<art>{WRONG}|{EITHER}){GAP}{MIDDLE}{NAME}",
                  re.I)
EITHER_RULE = re.compile(EITHER, re.I)
# The word before "der", at the end of what stands before it.  The lines of a
# label can be one string each: "schaltet alle Ausgänge", "der RCbench ab".
BEFORE = re.compile(rf"(?P<word>[\w-]+)(?:{GAP}|[\"'],\s*[\"'])$")
PREPOSITIONS = frozenset(
    "ab an anstatt anstelle auf aus außer außerhalb bei bezüglich dank "
    "einschließlich entlang gegenüber gemäß hinter in infolge inklusive "
    "inmitten innerhalb jenseits laut mit mithilfe mitsamt nach nahe neben "
    "ober oberhalb samt seit seitens statt trotz unter unterhalb von vor "
    "wegen während zu zwischen zuliebe abseits seitlich über".split())
# A capital first letter at the start of a sentence that is no noun's.
NO_NOUN = re.compile(
    r"(?:Was|Wie|Wo|Womit|Wann|Warum|Wenn|Ob|Dass|Weil|Da|Damit|Sobald"
    r"|Solange|Bevor|Nachdem|Während|Falls|Bis|Und|Oder|Aber|Nur|Auch|Dann"
    r"|Dort|Hier|So|Jetzt|Danach|Dabei|Dazu|Ist|War|Hat|Kann|Soll|Muss|Darf"
    r"|Wird|Will|Läuft|Misst|Braucht|Bekommt|Zeigt|Startet|Schaltet|Steht"
    r"|Sendet|Liest|Geht|Findet|Bleibt|Hört|Macht|Meldet)$")
CODE_SPAN = re.compile(r"(`+)(?!`)[^`\n]*(?:\n[^`\n]+)?\1")


def is_feminine(before: str) -> bool:
    """Whether a "der" is a feminine genitive or dative.

    Args:
        before: The text before the "der".

    Returns:
        True after a preposition or a noun.
    """
    m = BEFORE.search(before)
    if m is None:
        return False
    word = m.group("word")
    if word.lower() in PREPOSITIONS:
        return True
    return word[:1].isupper() and not NO_NOUN.match(word)


def faults_of(text: str) -> Iterator[tuple[int, str]]:
    """Finds the wrong articles of one text.

    Args:
        text: The text, German or not: no English word is an article here.

    Yields:
        (offset, the words from the article to the name) per fault.
    """
    for name in NAME_RULE.finditer(text):
        start = max(0, name.start() - REACH)
        part = text[start:name.end() + 2]
        m = next((m for m in RULE.finditer(part)
                  if start + m.start("name") == name.start("name")), None)
        if m is None:
            continue
        art = m.group("art")
        if EITHER_RULE.fullmatch(art):
            words = re.findall(r"[a-zäöüß-]+", m.group("mid"))
            # "der fertigen RCbench" is feminine, "der fertige" is not.
            masculine = bool(words) and words[-1].endswith("e")
            if (not masculine and art[0].islower()
                    and is_feminine(part[:m.start()])):
                continue
        yield start + m.start(), " ".join(m.group().split())


def faults(root: Path) -> list[str]:
    """Runs the rule over the tree.

    Args:
        root: The tree's root.

    Returns:
        One line per fault.
    """
    out = []
    for path in textdb.tree_files(root):
        if (path in SKIPPED or not path.endswith(SUFFIXES)
                or not (root / path).is_file()):
            continue
        raw = (root / path).read_bytes()
        if b"rcbench" not in raw.lower():
            continue
        text = raw.decode("utf-8", errors="replace")
        if path.endswith(".md"):
            text = CODE_SPAN.sub(check_prose.blank, text)
        out += [f"{path}:{text.count(chr(10), 0, at) + 1}: \"{words}\""
                for at, words in faults_of(text)]
    return out


def check(root: Path) -> int:
    """Prints the faults.

    Args:
        root: The tree's root.

    Returns:
        1 when a German text gives the name another gender, else 0.
    """
    found = faults(root)
    for line in found:
        print(line, file=sys.stderr)
    if found:
        print("in German the name is feminine: die RCbench, der RCbench, "
              "von der, zur, an der RCbench", file=sys.stderr)
        return 1
    print("die RCbench: no article of another gender")
    return 0
