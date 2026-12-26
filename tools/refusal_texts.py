"""Find the texts that refuse something without naming a way out.

A text of the two tables (shared/text/include/ui_text.def and
node_text.def) that says something was refused, failed or is not possible
has to say what the person can do now: an action in the imperative, in
English and in German.  tools/check_texts.py --check runs this rule.

- SAYS are the words such a text has.  A text of SHORT characters or fewer
  is a state or a tag: the long line beside it, or the one a tap shows, has
  the way out.
- HELP are the keys of descriptions, which explain and refuse nothing.
- An action is a verb of VERBS_EN, or a whole German imperative of
  VERBS_DE, at the start of the text or of a clause after ":" or ".".

A text that names no action stands in tools/check_texts_refusals.txt: its
key, or the start of keys with a "*", a tab and the reason.  A reason that
starts with "with KEY" names the text that is shown with it and has the
way out; that one is held to the rule.  An entry that no text needs fails.

SPDX-License-Identifier: MIT
"""

from __future__ import annotations

import re
import sys
from pathlib import Path

import textdb

ALLOW_PATH = "tools/check_texts_refusals.txt"
SHORT = 30      # characters of a text that is a state, not a sentence
TABLES = (textdb.TABLE_PATH, textdb.NODE_TABLE_PATH)

SAYS = re.compile(
    r"refus|reject|\bcannot\b|could not|fail|\berror\b|invalid|\bmissing\b"
    r"|\blost\b|damaged|write-protected|blocked|\bbusy\b|\bwrong\b|\btoo \w+"
    r"|unavailable"
    r"|(?:does|did|do) not\b"
    r"|\bnot (?:started|saved|switched|taken|written|read|recorded|sent"
    r"|loaded|found|answering|connected|linked|possible|changed|confirmed"
    r"|kept|allowed|accepted|supported|on the|valid|set|shown|known|filed"
    r"|printed|ready|bound|enough|signed|there|yet|back|while|stored|armed"
    r"|programmed)\b"
    r"|\bno (?:answer|card|sd card|link|reading|values?|angle|signal|memory"
    r"|servo|pin|port|pd mini|iomcu|arm|bind|node|sensor|supply|free|file"
    r"|room|change|connection|heartbeat|printer|label|current|pulse|space"
    r"|longer)\b"
    r"|\block(?:s|ed)\b|\bwent (?:off|away)\b|\bended\b|\bstopped\b"
    r"|\bis full\b|\bin use\b|\blatched\b|\bholds (?:a|the)\b"
    r"|\bstays? (?:off|safe)\b|\bstill (?:stopped|being)", re.I)
HELP = re.compile(r"^(?:HG_|BH_|SERVO_STR|HOLD_HINT|BF_|ABOUT|KP_W_|EW_H"
                  r"|PBC_)|_HELP$")

VERBS_EN = (
    "add allow assign bind calibrate change charge check choose clear close "
    "complete connect copy delete disarm disconnect do download edit end "
    "enter finish fit fix format free give hold insert install keep leave "
    "link load look lower make map measure move open pair pick plug press "
    "pull put raise read refresh reload remove rename repeat report reset "
    "restart restore retry run save scan see select send set shorten show "
    "start switch take tap test try turn type unbind unplug update upload use "
    "wait write correct release repair reinsert complete").split()
# German imperatives in their whole form: an infinitive or "neu" alone tells
# nobody what to do.
VERBS_DE = (
    "aktualisiere ändere bearbeite beende benenne benutze berühre bewege "
    "binde bringe drehe drücke drucke entferne erhöhe erlaube formatiere füge "
    "gehe gib halte hänge hole installiere kalibriere klemme kopiere "
    "kopple kürze lade lass leere lege lies löse lösche mache melde miss "
    "nimm nutze öffne ordne prüfe richte scanne schalte schaue schiebe "
    "schließe schliesse schreibe sende senke setze sichere sieh speichere "
    "starte stecke stelle stoppe suche tausche teile teste tippe trage "
    "trenne unterbrich verbinde vergrößere verkleinere verlasse "
    "verringere verschiebe versuche verwende verwirf wähle warte wechsle "
    "weise wiederhole zeige ziehe korrigiere spiele führe siehe disarm "
    "repariere").split()
# Where a clause that tells what to do begins: the text's start, or after
# ":", "." or ";", with "%s" or a condition ("IF IT STAYS SO,") before it.
START = r"(?:^\s*|[:.;?] ?)(?:%\w+[:.]? )?(?:(?:if|wenn|bleibt)\b[^,:.]*, ?)?"
ACTION_EN = re.compile(
    START + r"(?:(?:then|first|or|otherwise) )?(?:" + "|".join(VERBS_EN)
    + r")\b(?! (?:refused|failed|error|data|state)\b)", re.I)
ACTION_DE = re.compile(
    START + r"(?:(?:dann|zuerst|erst|oder|sonst) )?(?:" + "|".join(VERBS_DE)
    + r")\b", re.I)


def refuses(text: textdb.Text) -> bool:
    """Whether a text says that something is not done or not possible.

    Args:
        text: An entry of textdb.read_all().

    Returns:
        True for a sentence of the two tables that does.
    """
    return (text.path in TABLES and len(text.en) > SHORT
            and SAYS.search(text.en) is not None
            and HELP.search(text.key) is None)


def names_a_way(text: textdb.Text) -> bool:
    """Whether a text names an action in every language it has.

    Args:
        text: An entry of textdb.read_all().

    Returns:
        True when the English, and the German where there is one, do.
    """
    return (ACTION_EN.search(text.en) is not None
            and (not text.de or ACTION_DE.search(text.de) is not None))


def read_allowed(path: Path) -> dict[str, str]:
    """Reads the texts that need no action.

    Args:
        path: tools/check_texts_refusals.txt, or a file that is not there.

    Returns:
        The reason by key, or by the start of keys with its "*".

    Raises:
        SystemExit: A line is no key, tab and reason, or a key stands twice.
    """
    out: dict[str, str] = {}
    if not path.exists():
        return out
    for no, line in enumerate(path.read_text(encoding="utf-8").splitlines(),
                              1):
        if not line or line.startswith("#"):
            continue
        key, tab, why = line.partition("\t")
        if not tab or not key or not why.strip() or key in out:
            sys.exit(f"{path.name}:{no}: not one key, a tab and its reason: "
                     f"{line}")
        out[key] = why.strip()
    return out


def problems(texts: list[textdb.Text], allowed: dict[str, str]) -> list[str]:
    """Holds the texts to the rule and the list to the texts.

    Args:
        texts: The entries of textdb.read_all().
        allowed: The list of read_allowed().

    Returns:
        One line for each text and each entry that breaks the rule.
    """
    out: list[str] = []
    by_key = {t.key: t for t in texts if t.path in TABLES}
    used: set[str] = set()
    for t in texts:
        if not refuses(t) or names_a_way(t):
            continue
        entry = next((k for k in allowed
                      if k == t.key
                      or (k.endswith("*") and t.key.startswith(k[:-1]))), None)
        if entry is None:
            out.append(f"{t.path}:{t.line}: {t.key} refuses and names no way "
                       f"out in both languages: {t.en}")
        else:
            used.add(entry)
    for key, why in allowed.items():
        if key not in used:
            out.append(f"{ALLOW_PATH}: no text needs {key}: take it off")
        if why.startswith("with "):
            other = by_key.get(why.split()[1].rstrip(":,."))
            if other is None or not names_a_way(other):
                out.append(f"{ALLOW_PATH}: {key}: "
                           f"{why.split()[1].rstrip(':,.')} is no "
                           "text that names a way out")
    return out


def check(texts: list[textdb.Text], root: Path) -> int:
    """Prints what breaks the rule.

    Args:
        texts: The entries of textdb.read_all().
        root: The tree's root.

    Returns:
        1 when something does, else 0.
    """
    allowed = read_allowed(root / ALLOW_PATH)
    found = problems(texts, allowed)
    for line in found:
        print(line, file=sys.stderr)
    if found:
        print("a refusal says what happened and what to do now "
              '("WHAT: WAY OUT"); a text with no way out stands with its '
              f"reason in {ALLOW_PATH}", file=sys.stderr)
        return 1
    said = [t for t in texts if refuses(t)]
    ways = sum(map(names_a_way, said))
    print(f"{ways} texts refuse and name a way out; {len(said) - ways} do "
          f"not, by {len(allowed)} entries of {ALLOW_PATH}")
    return 0
