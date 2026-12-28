"""Hold every device of the bench to one way of writing its name.

shared/text/glossary.tsv gives each device its English and its German name;
DEVICES below are the keys of those rows.  tools/check_texts.py --check runs
two rules over the texts tools/textdb.py reads, which are the panel's, the
nodes', the web flasher's, the configurator's, the inlay creator's and the
log viewer's, and the first over the prose of the Markdown pages too:

- a device's name stands as the glossary writes it: "Servo-Modul",
  "servomodul" and "Servo Modul" are one name, and the glossary's is right.
  The first letter may be a capital, the whole name may be in capitals, a
  German name may have an ending and takes hyphens inside a compound
  ("PD-mini-Ausgang").  A form in small letters without a space ("iomcu",
  "power-node") is a folder, a command or an adjective.  On a page a word in
  capitals is not held: it names a label or a net;
- a text of a web page whose English names a device names the same device in
  German.

A wrong word, not a wrong spelling ("rbmod-Träger"), stands in the glossary's
not_en and not_de fields.

SPDX-License-Identifier: MIT
"""

from __future__ import annotations

import re
import sys
from collections.abc import Iterator
from pathlib import Path

import check_prose
import textdb

# The glossary's rows that name a device.
DEVICES = ("iomcu", "servo-node", "power-node", "balance-node", "angle-node",
           "display-node", "carrier", "m5stack-dial", "k518", "pd-mini",
           "rp2350-can", "core2350b", "es3c28p", "ina3221", "ina228",
           "as5600")
# The wiki's side bar has both languages on one page.
BOTH = "docs/_Sidebar.md"
# The kinds of textdb.Text that the panel and the nodes show: their cells are
# few, so a German text there may say "Modul" alone.
SHORT = ("table", "node", "code", "profile")
# The endings a German name takes.
ENDING = r"(?:s|es|e|en|n)?"
GLOSSARY_BLOCK = re.compile(r"<!-- glossary -->.*?<!-- /glossary -->", re.S)
MARKUP = re.compile(r"<[^<>]*>|\$?\{[^{}]*\}")


def name_of(term: textdb.Term, lang: str) -> str:
    """The name of a device, without the article the glossary may add."""
    return re.sub(r" \(\w+\)$", "", term.en if lang == "en" else term.de)


def loose(name: str) -> re.Pattern[str]:
    """An expression that finds a name however it is written.

    Args:
        name: The name as the glossary has it, "Servo Modul".

    Returns:
        The words of the name in any case, with a space, a hyphen, a line
        break or nothing between two, and an ending.
    """
    words = [re.escape(w) for w in re.split(r"[\s-]+", name)]
    return re.compile(r"(?<!\w)(" + r"[\s-]*".join(words) + ")"
                      + ENDING + r"(?![\w])", re.I)


def written_well(found: str, name: str, compound: bool) -> bool:
    """Whether a name found is written as the glossary has it.

    Args:
        found: The name in the text, without its ending.
        name: The glossary's.
        compound: A hyphen follows: the name is part of a German compound.

    Returns:
        True for the glossary's form, with a capital first letter or in
        capitals throughout, and for its hyphens inside a compound.
    """
    found = " ".join(found.split())
    forms = [name] + ([name.replace(" ", "-")] if compound else [])
    return any(found in (f, f[:1].upper() + f[1:], f.upper()) for f in forms)


def misspelled(text: str, names: dict[str, str], page: bool = False
               ) -> Iterator[tuple[int, str, str]]:
    """Finds the names of one text that are written otherwise.

    Args:
        text: The text.
        names: The devices' names of its language, by key.
        page: True for a Markdown page.

    Yields:
        (offset, the name found, the glossary's name) per fault.
    """
    for name in names.values():
        for m in loose(name).finditer(text):
            word = m.group(1)
            if (page and word.isupper()) or (word.islower()
                                             and not re.search(r"\s", word)):
                continue
            compound = re.match(r"-\w", text[m.end():]) is not None
            if not written_well(m.group(1), name, compound):
                yield m.start(), " ".join(m.group().split()), name


def faults(root: Path) -> list[str]:
    """Runs both rules.

    Args:
        root: The tree's root.

    Returns:
        One line per fault.
    """
    terms = {t.key: t for t in textdb.glossary(root / textdb.GLOSSARY_PATH)}
    names = {lang: {k: name_of(terms[k], lang) for k in DEVICES if k in terms}
             for lang in ("en", "de")}
    out = []
    for text in textdb.read_all(root):
        words = {"en": MARKUP.sub(" ", text.en),
                 "de": MARKUP.sub(" ", text.german)}
        for lang, said in words.items():
            out += [f"{text.path}:{text.line}: {text.name}: \"{have}\" is "
                    f"written \"{want}\""
                    for _, have, want in misspelled(said, names[lang])]
        if text.kind in SHORT or text.de is None:
            continue
        out += [f"{text.path}:{text.line}: {text.name}: the English names "
                f"\"{names['en'][k]}\", the German not \"{names['de'][k]}\""
                for k in names["en"]
                if loose(names["en"][k]).search(words["en"])
                and not loose(names["de"][k]).search(words["de"])]
    for path in textdb.tree_files(root):
        if (path == BOTH or not check_prose.in_scope(path)
                or not (root / path).is_file()):
            continue
        src = (root / path).read_text(encoding="utf-8")
        view = check_prose.prose_view(GLOSSARY_BLOCK.sub(check_prose.blank,
                                                         src))
        lang = "de" if check_prose.is_german(path) else "en"
        out += [f"{path}:{view.count(chr(10), 0, at) + 1}: \"{have}\" is "
                f"written \"{want}\""
                for at, have, want in misspelled(view, names[lang], True)]
    return out


def check(root: Path) -> int:
    """Prints the faults.

    Args:
        root: The tree's root.

    Returns:
        1 when a device's name is written otherwise somewhere, else 0.
    """
    found = faults(root)
    for line in found:
        print(line, file=sys.stderr)
    if found:
        print(f"a device has one name ({textdb.GLOSSARY_PATH})",
              file=sys.stderr)
        return 1
    print(f"{len(DEVICES)} devices, one name each")
    return 0
