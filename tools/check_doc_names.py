#!/usr/bin/env python3
"""Check the names a page quotes against the tree.

Three rules over the Markdown pages git tracks:

- path: a backtick quote that is a path of the repository exists.  A path
  starts at the root, at the page's folder or ends a tracked path
  (`rp2350/ew_line.c`); a file name alone is the name of a tracked file.
  `*`, `<name>`, `...` and `{a,b}` stand for any text.  A line number behind
  the path (`x.c:12-30`) is in the file.
- pair: in "`name` in `file`" the file holds each name, as a word.  A list
  before "in" is read whole.  A title in quotation marks before
  "in [PAGE](link)" stands in the page, and the words of
  "`file` (comment ...)" in the file.
- word: on a German page, words in capitals and quoted messages are the
  German the interface shows (shared/text/include/ui_text.def, the nodes'
  table and the web pages).  An English text of the interface whose German
  differs is a hit; so are two or more words in capitals no text holds.
  Words the C sources print themselves (console lines, CSV heads), names of
  the code and the names of the workflows' jobs and steps are no hits.  A
  single word in capitals is read on the pages of the web help alone: the
  other pages name fields and commands of the code, which are English.

tools/check_docs.py holds the backtick quotes of the interface's English;
this tool adds the words outside backticks and the words no text holds.

Not read: the changelogs, the research records and code blocks.  A deliberate
exception is a line of tools/check_doc_names_allow.txt with its reason; an
exception that matches nothing fails.

    python3 tools/check_doc_names.py --check

Prints one line per hit and exits 1 if there were any.  A hit on a page of
REPORT_ONLY is printed and does not fail.

SPDX-License-Identifier: MIT
"""

from __future__ import annotations

import argparse
import fnmatch
import functools
import re
import sys
from collections.abc import Callable, Iterator
from dataclasses import dataclass
from pathlib import Path

import textdb
from lib.git import tracked

ROOT = Path(__file__).resolve().parent.parent
ALLOW = ROOT / "tools" / "check_doc_names_allow.txt"

# The pages whose `word` hits are printed and do not fail, as fnmatch
# patterns.  An empty tuple holds every page.
REPORT_ONLY: tuple[str, ...] = (
    "help/content/de/*", "docs/Bringup-de.md", "docs/Carrier-de.md",
    "docs/Dial-de.md", "docs/FirstRun-de.md", "docs/Hitec*-de.md",
    "docs/IMU-de.md", "docs/Nodes*-de.md", "docs/Planes-de.md",
    "docs/Printers-de.md", "docs/Problems-de.md", "docs/Receivers-de.md",
    "docs/Safety-de.md", "docs/Screens-de.md", "docs/Servo*-de.md",
    "docs/StickProgramming-de.md")

# Pages that state what was: released versions and the research's records.
SKIPPED = ("CHANGELOG*.md", "hardware/research/*", "third_party/*")

# The German web help: its pages name no code, so a single English word of
# the interface is a hit there too.
HELP_DE = "help/content/de/"

# The endings that make a lone file name a name of this tree.
SOURCE_ENDINGS = (
    "c", "cpp", "h", "py", "sh", "pio", "def", "tsv", "toml", "yml", "ts",
    "cmake", "md")

PAIR_NAME = re.compile(r"[A-Za-z_]\w*(?:\(\))?")
LINE_PART = re.compile(r":(\d+)(?:-(\d+))?$")
QUOTE = re.compile(r"(?<!`)(?P<marks>`+)(?!`)(?P<name>(?:(?!\n\n).)+?)"
                   r"(?<!`)(?P=marks)(?!`)", re.S)
PAIR = re.compile(
    r"((?:`[^`]+`(?:,? (?:and|und) |, ))*`[^`]+`) in `([^`]+)`")
TITLE = re.compile(r'"([^"]{4,120})" in \[[^\]]+\]\(([^)#\s]+)(?:#[^)]*)?\)')
COMMENT = re.compile(r'`([^`]+)` \(comment "([^"]+)"')
HOLE = re.compile(r"<[^<>]*>|\*+|\.\.\.|…|\bnnn\b|\bNNN\b")

CAPS_WORD = r"[A-ZÄÖÜ][A-ZÄÖÜ0-9]*(?:[-/&.][A-ZÄÖÜ0-9]+)*"
CAPS_RUN = re.compile(
    rf"(?<![\w`/.-]){CAPS_WORD}(?: (?:& )?{CAPS_WORD})*(?![\w`/])")


@dataclass(frozen=True)
class Hit:
    """One name that is not in the tree."""

    page: str   # from the root, with "/"
    line: int
    kind: str   # path, pair or word
    name: str   # the name as the page writes it
    why: str

    def __str__(self) -> str:
        """The hit as one line of the output."""
        return f"{self.page}:{self.line}: {self.kind}: {self.name}: {self.why}"


@dataclass(frozen=True)
class Prose:
    """One page without its code blocks; the offsets stay in the lines."""

    page: str
    text: str

    def line(self, at: int) -> int:
        """The line of an offset."""
        return self.text.count("\n", 0, at) + 1


def flat(text: str) -> str:
    """The text with each run of white space as one space."""
    return " ".join(text.split())


def read_page(root: Path, page: str) -> Prose:
    """Reads one page and blanks its code blocks and comments."""
    text = (root / page).read_text(encoding="utf-8")
    blank = functools.partial(re.sub, r"[^\n]", " ")
    text = re.sub(r"^ *```.*?^ *```", lambda m: blank(m.group()), text,
                  flags=re.S | re.M)
    text = re.sub(r"<!--.*?-->", lambda m: blank(m.group()), text, flags=re.S)
    return Prose(page, text)


class Tree:
    """The tracked files, asked by path, by ending and by name."""

    def __init__(self, root: Path, files: list[str]) -> None:
        """Takes the tracked paths of @p root."""
        self.root = root
        self.files = files
        self.paths = set(files)
        for path in files:
            self.paths.update(str(p) for p in Path(path).parents)
        self.paths.discard(".")
        self.tops = {p.split("/")[0] for p in files if "/" in p}
        self.names: dict[str, list[str]] = {}
        for path in sorted(self.paths):
            self.names.setdefault(path.rsplit("/", 1)[-1], []).append(path)

    def find(self, name: str, page: str) -> list[str]:
        """Finds the tracked paths a quoted path can mean.

        Args:
            name: The path as the page writes it, without a line number.
            page: The page, whose folder a path can start at.

        Returns:
            The paths; none when the tree has no such path.
        """
        name = name.rstrip("/").removeprefix("./")
        here = page.rsplit("/", 1)[0] if "/" in page else ""
        while name.startswith("../"):
            name = name[3:]
            here = here.rsplit("/", 1)[0] if "/" in here else ""
            if (joined := f"{here}/{name}".lstrip("/")) in self.paths:
                return [joined]
        if name in self.paths:
            return [name]
        if here and f"{here}/{name}" in self.paths:
            return [f"{here}/{name}"]
        if not HOLE.search(name) and "{" not in name:
            return [p for p in self.names.get(name.rsplit("/", 1)[-1], [])
                    if p == name or p.endswith("/" + name)]
        found = []
        for one in braces(name):
            body = "[^/]*".join(re.escape(part) for part in HOLE.split(one))
            pattern = re.compile(rf"(?:.*/)?{body}")
            hits = [p for p in self.paths if pattern.fullmatch(p)]
            if not hits:
                return []
            found += hits
        return found

    @functools.lru_cache(maxsize=None)  # noqa: B019 (one tree a run)
    def words(self, path: str) -> frozenset[str]:
        """The identifiers of a tracked file."""
        text = (self.root / path).read_text(encoding="utf-8", errors="replace")
        return frozenset(re.findall(r"\w+", text))


    @functools.lru_cache(maxsize=None)  # noqa: B019 (one tree a run)
    def text(self, path: str) -> str:
        """The text of a tracked file, its comment marks and breaks gone."""
        text = (self.root / path).read_text(encoding="utf-8", errors="replace")
        return flat(re.sub(r"^\s*(?:\*(?!\*)|//+|#)+ ?", " ", text,
                           flags=re.M))


def braces(name: str) -> list[str]:
    """Writes out the first `{a,b}` of a path, and so every one."""
    m = re.search(r"\{([^{}]*,[^{}]*)\}", name)
    if m is None:
        return [name]
    return [one for part in m.group(1).split(",")
            for one in braces(name[:m.start()] + part.strip()
                              + name[m.end():])]


def is_path(name: str, tree: Tree) -> bool:
    """Tells a path of this repository from any other quote."""
    if re.search(r"[\s()=\"'$~;|#@^\\]|://|^/|^-", name):
        return False
    name = LINE_PART.sub("", name)
    if "/" in name.rstrip("/"):
        first = name.split("/")[0]
        return first in tree.tops or first in (".", "..") or (
            name.rsplit(".", 1)[-1] in SOURCE_ENDINGS)
    stem, dot, ending = name.rpartition(".")
    return bool(dot and re.search(r"\w", stem)
                and ending in SOURCE_ENDINGS and "." not in stem)


def path_hits(prose: Prose, tree: Tree) -> Iterator[Hit]:
    """Finds the quoted paths the tree does not have."""
    for m in QUOTE.finditer(prose.text):
        name = m.group("name")
        if not is_path(name, tree):
            continue
        lines = LINE_PART.search(name)
        found = tree.find(LINE_PART.sub("", name), prose.page)
        if not found:
            yield Hit(prose.page, prose.line(m.start()), "path", name,
                      "the tree has no such file or folder")
        elif lines and len(found) == 1:
            count = len((tree.root / found[0]).read_text(
                encoding="utf-8", errors="replace").splitlines())
            if int(lines.group(2) or lines.group(1)) > count:
                yield Hit(prose.page, prose.line(m.start()), "path", name,
                          f"the file has {count} lines")


def pair_hits(prose: Prose, tree: Tree) -> Iterator[Hit]:
    """Finds "`name` in `file`" where the file does not hold the name."""
    text = re.sub(r"\n(?!\n)", " ", prose.text)
    for m in PAIR.finditer(text):
        file = LINE_PART.sub("", m.group(2))
        if not is_path(file, tree):
            continue
        found = [p for p in tree.find(file, prose.page)
                 if (tree.root / p).is_file()]
        if not found:
            continue        # path_hits() has it
        held = frozenset().union(*(tree.words(p) for p in found))
        for one in QUOTE.finditer(m.group(1)):
            name = one.group("name")
            if PAIR_NAME.fullmatch(name) and name.rstrip("()") not in held:
                yield Hit(prose.page, prose.line(m.start()), "pair",
                          f"{name} in {file}", "the file does not hold it")
    quoted = [(m, m.group(2), m.group(1)) for m in TITLE.finditer(text)]
    quoted += [(m, m.group(1), m.group(2)) for m in COMMENT.finditer(text)]
    for m, file, words in quoted:
        found = tree.find(file, prose.page)
        if found and not any(flat(words) in tree.text(p) for p in found
                             if (tree.root / p).is_file()):
            yield Hit(prose.page, prose.line(m.start()), "pair",
                      f"{flat(words)} in {file}", "the file does not hold it")


# ------------------------------------------------- the German on the screen

CONVERSION = re.compile(
    r"%[-+ #0]*(?:\d+|\*)?(?:\.(?:\d+|\*))?(?:hh|h|ll|l|z)?[diouxXfeEgGcs]")
WORKFLOW_NAME = re.compile(r"^[ -]*name: *(.+)$", re.M)
LITERAL = re.compile(r'"((?:[^"\\\n]|\\.)*)"')
SENTENCE = re.compile(r"(?<=[.:;!?]) |(?<=,) ")



@dataclass(frozen=True)
class Words:
    """The words of the interface, for the German pages."""

    texts: frozenset[str]       # every German text, whole
    german: str                 # the same in one string, " | " between two
    english: dict[str, str]     # an English text whose German differs
    code: str                   # the C sources' strings, the workflows' names
    names: frozenset[str]       # the words in capitals of the C sources
    # Texts and literals with a value: the longest fixed part, the pattern.
    formats: tuple[tuple[str, re.Pattern[str]], ...]

    def shows(self, text: str) -> bool:
        """Whether the interface or the code shows @p text, whole."""
        return text in self.texts or any(
            part in text and pattern.fullmatch(text)
            for part, pattern in self.formats)


def format_pattern(text: str) -> tuple[str, re.Pattern[str]]:
    """A text with printf conversions as a pattern of what it shows.

    Args:
        text: The format.

    Returns:
        Its longest fixed part, for a quick look, and the pattern.
    """
    parts = [p.replace("%%", "%") for p in CONVERSION.split(text)]
    return (max(parts, key=len),
            re.compile(".+?".join(re.escape(p) for p in parts)))


def interface_words(root: Path, files: list[str]) -> Words:
    """Collects the texts of the interface and the words of the code.

    Args:
        root: The tree.
        files: Its tracked files.

    Returns:
        The words the German pages are held to.
    """
    texts = textdb.read_all(root)
    shown = {flat(t.german) for t in texts}
    english: dict[str, str] = {}
    for t in texts:
        en = flat(t.en)
        if en not in shown:
            english.setdefault(en, flat(t.german))
    literals: set[str] = set()
    names: set[str] = set()
    tables = {textdb.TABLE_PATH, textdb.NODE_TABLE_PATH}
    for path in files:
        if not path.endswith((".c", ".h", ".cpp", ".pio")) \
                or path.startswith(("test/", "third_party/")) \
                or path in tables:
            continue
        src = (root / path).read_text(encoding="utf-8", errors="replace")
        literals.update(flat(one) for one in LITERAL.findall(src))
        for name in re.findall(r"\b[A-Z][A-Z0-9_]+\b", src):
            names.update(name.split("_"))
    for path in files:
        if path.startswith(".github/workflows/"):
            literals.update(flat(one) for one in WORKFLOW_NAME.findall(
                (root / path).read_text(encoding="utf-8")))
    return Words(
        frozenset(shown), " | ".join(["", *sorted(shown), ""]), english,
        " | ".join(["", *sorted(literals), ""]), frozenset(names),
        tuple(format_pattern(t) for t in sorted(shown | literals)
              if CONVERSION.search(t)
              and sum(c.isalpha() for c in CONVERSION.sub("", t)) >= 4))


def holds(text: str, words: str) -> bool:
    """Whether @p words stand in @p text, not inside a longer word."""
    at = text.find(words)
    while at >= 0:
        end = at + len(words)
        if not (at and is_word(text[at - 1])) \
                and not (end < len(text) and is_word(text[end])):
            return True
        at = text.find(words, at + 1)
    return False


def is_word(char: str) -> bool:
    """Whether a character is part of a word."""
    return char == "_" or char.isalnum()


def is_made_of(parts: list[str], join: str,
               known: Callable[[str], bool]) -> bool:
    """Whether the parts in a row join to texts that are all known.

    Args:
        parts: The words or sentences of a quote.
        join: What stands between two of them.
        known: Tells whether one text is shown.

    Returns:
        True when a split of the parts leaves no unknown text.
    """
    reached = {0}
    for end in range(1, len(parts) + 1):
        if any(known(join.join(parts[start:end]))
               for start in reached if start < end):
            reached.add(end)
    return len(parts) in reached


def english_part(run: str, words: Words) -> str | None:
    """The longest English text of two or more words in a run, or None."""
    parts = run.split(" ")
    for size in range(len(parts), 1, -1):
        for start in range(len(parts) - size + 1):
            text = " ".join(parts[start:start + size])
            if text in words.english:
                return text
    return None


def caps_reason(run: str, words: Words) -> str | None:
    """Judges two or more words in capitals of a German page.

    Args:
        run: The words, one space between two.
        words: The words of the interface.

    Returns:
        Why the run is a hit; None for one the screen or the code shows.
    """
    if holds(words.german, run) or holds(words.code, run):
        return None
    if (text := english_part(run, words)) is not None:
        return f"the German of {text} is {words.english[text]}"

    def known(text: str) -> bool:
        """A whole German text, or one word of the code or a type number."""
        return words.shows(text) or (
            " " not in text and (text in words.names
                                 or re.search(r"\d", text) is not None))

    if is_made_of(run.split(" "), " ", known):
        return None
    return "no German text of the interface holds it"


def message_reason(quote: str, words: Words) -> str | None:
    """Judges a quoted message of a German page.

    A `...` of the page stands for any text.

    Args:
        quote: The message, one space between two words.
        words: The words of the interface.

    Returns:
        Why the message is a hit; None for one the screen or the code shows.
    """
    if quote in words.english:
        return f"the screen shows {words.english[quote]}"

    def known(text: str) -> bool:
        """A text, or a part of one, with or without its last mark."""
        return any(holds(words.german, one) or holds(words.code, one)
                   or words.shows(one)
                   for one in {text, text.rstrip(".:;,")} if one)

    for piece in re.split(r" ?(?:\.\.\.|…) ?", quote):
        if piece and not known(piece) and not is_made_of(
                SENTENCE.split(piece), " ", known):
            return "no German text of the interface holds it"
    return None


def is_message(quote: str) -> bool:
    """Tells a sentence of the screen from a name, a command or a path."""
    words = quote.split(" ")
    return (len(words) >= 3 and re.match(r"[A-ZÄÖÜ]", quote) is not None
            and sum(bool(re.search(r"[a-zäöüß]{3}", w)) for w in words) >= 2)


def word_hits(prose: Prose, words: Words) -> Iterator[Hit]:
    """Finds the words of a German page the screen does not show."""
    text = re.sub(r"\]\([^)]*\)", lambda m: " " * len(m.group()), prose.text)
    for m in QUOTE.finditer(text):
        quote = flat(m.group("name"))
        if is_message(quote) and (why := message_reason(quote, words)):
            yield Hit(prose.page, prose.line(m.start()), "word", quote, why)
    text = QUOTE.sub(lambda m: "\x01" * len(m.group()), text)
    for m in CAPS_RUN.finditer(text.replace("\n", " ")):
        run = flat(m.group())
        why = None
        if " " in run:
            why = caps_reason(run, words)
        elif (prose.page.startswith(HELP_DE) and len(run) > 1
              and run in words.english and not holds(words.german, run)):
            why = f"the German of {run} is {words.english[run]}"
        if why:
            yield Hit(prose.page, prose.line(m.start()), "word", run, why)


# --------------------------------------------------------------- the run

def read_allowed(path: Path) -> list[tuple[str, str, str]]:
    """Reads the exceptions.

    Args:
        path: The file: comment lines with the reason, then
            `page: kind: name` lines, page and name as fnmatch patterns.

    Returns:
        (page, kind, name) of each exception.

    Raises:
        ValueError: A line has another form, or no reason above it.
    """
    allowed = []
    reason = False
    for no, line in enumerate(
            path.read_text(encoding="utf-8").splitlines(), 1):
        if not line.strip():
            reason = False
        elif line.startswith("#"):
            reason = True
        else:
            page, kind, name = ([*line.split(": ", 2), "", ""])[:3]
            if kind not in ("path", "pair", "word") or not name:
                raise ValueError(f"{path.name}:{no}: not `page: kind: name`")
            if not reason:
                raise ValueError(f"{path.name}:{no}: no reason above it")
            allowed.append((page, kind, name))
    return allowed


def matches(pattern: str, text: str) -> bool:
    """Whether a text fits a pattern whose one wildcard is `*`."""
    return fnmatch.fnmatchcase(text, pattern.replace("[", "[[]")
                               .replace("?", "[?]"))


def page_names(files: list[str]) -> list[str]:
    """The Markdown pages this tool reads."""
    return [p for p in files if p.endswith(".md")
            and not any(fnmatch.fnmatchcase(p, one) for one in SKIPPED)]


def is_german(page: str) -> bool:
    """Whether a page is a German one."""
    return page.endswith("-de.md") or page.startswith(HELP_DE)


def find_hits(root: Path, files: list[str]) -> list[Hit]:
    """Reads every page of a tree and gives every hit, none left out."""
    tree = Tree(root, files)
    words = interface_words(root, files)
    hits: list[Hit] = []
    for page in page_names(files):
        prose = read_page(root, page)
        hits += path_hits(prose, tree)
        hits += pair_hits(prose, tree)
        if is_german(page):
            hits += word_hits(prose, words)
    return sorted(hits, key=lambda h: (h.page, h.line, h.kind, h.name))


def main(argv: list[str] | None = None) -> int:
    """Checks the pages; the exit code."""
    parser = argparse.ArgumentParser(
        description=(__doc__ or "").splitlines()[0])
    parser.add_argument("--check", action="store_true",
                        help="exit 1 on a hit and on an exception that "
                        "matches nothing")
    args = parser.parse_args(argv)
    try:
        allowed = read_allowed(ALLOW)
    except ValueError as err:
        print(err)
        return 1
    used: set[tuple[str, str, str]] = set()
    failed = reported = 0
    for hit in find_hits(ROOT, tracked(root=ROOT)):
        rows = [row for row in allowed
                if row[1] == hit.kind and matches(row[0], hit.page)
                and matches(row[2], hit.name)]
        used.update(rows)
        if rows:
            continue
        if hit.kind == "word" and any(fnmatch.fnmatchcase(hit.page, one)
                                      for one in REPORT_ONLY):
            reported += 1
            print(f"report only: {hit}")
        else:
            failed += 1
            print(hit)
    for page, kind, name in allowed:
        if (page, kind, name) not in used:
            failed += 1
            print(f"{ALLOW.name}: {page}: {kind}: {name}: matches nothing")
    print(f"check_doc_names: {failed} hit(s), {reported} report only")
    return 1 if args.check and failed else 0


if __name__ == "__main__":
    sys.exit(main())
