#!/usr/bin/env python3
"""Write the Problems pages, the help's page, problems.json and a table.

help/problems/ holds every problem once, in English and German: what the
person sees, where, the cause, the steps, the versions that show it and the
link into the documentation.  index.toml has the page texts and the sections;
the problems of a section stand in <section id>.toml.  This tool writes from
them

- docs/Problems.md and docs/Problems-de.md, the wiki pages;
- help/content/en/problems.md and help/content/de/problems.md, the page of
  the panel's web help, built by tools/help_site.py;
- help/problems.json, the list for the website and for a program that
  answers questions (a support bot);
- shared/text/include/ui_problems.def, the panel's texts with the number of
  their problem, which the panel shows with an error (ui_problem.h).

    tools/problems.py              write the four pages, the JSON file and
                                   the panel's table
    tools/problems.py --check      fail on a file that differs, and on a
                                   source that breaks a rule below
    tools/problems.py --coverage   list the alerts, the bus fault and the
                                   refusals of the panel's text table, and
                                   the ones no problem names
    tools/problems.py --coverage --list   the same with every key

--check fails when

- a page, the JSON file or the panel's table differs from what the source
  gives, so a number the panel shows is one the page has;
- a problem has no number, or two have the same;
- a text ID in `texts` is not in the tree's text tables or other places
  (tools/textdb.py), or the problem's prose in one language quotes none of
  it: the text of that language must stand in the prose in backticks,
  whole or as the start of its sentence;
- a problem has no English or no German, or the two differ in the number of
  steps or in the shape of a table, or a section has one language only;
- the help's build in .github/workflows/pages.yml does not copy
  help/problems.json into its output;
- a link of the prose goes nowhere: a file that is not there, a heading
  that is not on the page, a documentation page of the other language.

Links to https:// addresses are not fetched.

SPDX-License-Identifier: MIT
"""

from __future__ import annotations

import argparse
import json
import re
import sys
import tomllib
from pathlib import Path

import check_docs
import refusal_texts
import textdb

ROOT = Path(__file__).resolve().parent.parent
# The folder of the source: index.toml and one <section id>.toml a section.
SOURCE_PATH = "help/problems"
JSON_PATH = "help/problems.json"
# The panel's texts and the number of their problem.
TABLE_PATH = "shared/text/include/ui_problems.def"
LANGS = ("en", "de")

# The pages written from the source, by language.
DOC_PAGES = {"en": "docs/Problems.md", "de": "docs/Problems-de.md"}
HELP_PAGES = {"en": "help/content/en/problems.md",
              "de": "help/content/de/problems.md"}

REPO_URL = "https://github.com/subtilitas/rcbench"
WIKI_URL = REPO_URL + "/wiki/"
SITE_URL = "https://subtilitas.github.io/rcbench/help/"
# The step of pages.yml that puts the JSON file into the help's folder.
PAGES_WORKFLOW = ".github/workflows/pages.yml"
PUBLISH = "cp help/problems.json help-site/problems.json"
HELP_ORDER = 90
WIDTH = 79

# The words of a page, by language.
WORDS = {
    "en": {
        "switch": "<sub>**English** · [Deutsch](Problems-de.md)</sub>",
        "contents": "Contents",
        "help_title": "Problems and solutions",
    },
    "de": {
        "switch": "<sub>[English](Problems.md) · **Deutsch**</sub>",
        "contents": "Inhalt",
        "help_title": "Probleme und Lösungen",
    },
}
LABELS = {
    "en": {"see": "What you see", "why": "Why", "do": "What to do",
           "check": "Check", "limit": "Limit", "more": "More"},
    "de": {"see": "Was du siehst", "why": "Warum", "do": "Was du tust",
           "check": "Prüfung", "limit": "Grenze", "more": "Mehr"},
}

# The fields of a problem in one language, in page order, and the tables
# that follow a field.
FIELDS = ("title", "see", "why", "why_table", "do", "steps", "do_table",
          "check", "limit", "more")
TEXT_FIELDS = ("title", "see", "why", "do", "check", "limit", "more")
TABLE_FIELDS = ("why_table", "do_table")
REQUIRED = ("title", "see", "why")
PROBLEM_KEYS = {"id", "number", "section", "where", "texts", "from", "to",
                "en", "de"}
PAGE_KEYS = {"title", "intro"}
ID_RE = re.compile(r"[a-z0-9]+(?:-[a-z0-9]+)*\Z")
VERSION_RE = re.compile(r"\d+\.\d+\.\d+(?:-rc\d+)?\Z")

LINK_RE = re.compile(r"\]\(([^)\s]+)\)")
SPAN_RE = re.compile(r"`([^`]+)`")
# A word that would start a list item, a heading or a quote at the start of
# a wrapped line.
LINE_START = re.compile(r"(?:[-+*>]|\d+[.)]|#+)\Z")
# Markdown that the help's page format reads as emphasis or a break.
MIN_QUOTE = 10


class SourceError(Exception):
    """The source is not in the shape this tool reads."""


# ------------------------------------------------------------------ reading

def read_source(root: Path) -> dict:
    """Reads the source folder, help/problems/.

    Args:
        root: The tree's root.

    Returns:
        index.toml with the problems of every section file under "problem",
        each with its "section" set to the name of its file.

    Raises:
        SourceError: A file is not there or is not TOML, a section has no
            file, a file has no section, or a problem names its section.
    """
    folder = root / SOURCE_PATH

    def load(name: str) -> dict:
        try:
            return tomllib.loads((folder / name).read_text(encoding="utf-8"))
        except (OSError, tomllib.TOMLDecodeError) as err:
            raise SourceError(f"{SOURCE_PATH}/{name}: {err}") from err

    data = load("index.toml")
    data["problem"] = []
    named = {"index.toml"}
    for sec in data.get("section", []):
        sid = sec.get("id") if isinstance(sec, dict) else None
        if not isinstance(sid, str):
            continue
        if not ID_RE.match(sid):
            raise SourceError(f"{SOURCE_PATH}/index.toml: section id "
                              f"{sid!r} is not lower case words with "
                              "hyphens")
        named.add(f"{sid}.toml")
        for prob in load(f"{sid}.toml").get("problem", []):
            if "section" in prob:
                raise SourceError(f"{SOURCE_PATH}/{sid}.toml: problem "
                                  f"{prob.get('id')}: the section is the "
                                  "name of the file, not a key")
            data["problem"].append({**prob, "section": sid})
    for path in sorted(folder.glob("*.toml")):
        if path.name not in named:
            raise SourceError(f"{SOURCE_PATH}/{path.name}: no section of "
                              "index.toml has this name")
    return data


def slug(heading: str) -> str:
    """The anchor GitHub gives a heading.

    Args:
        heading: The heading's text.

    Returns:
        Lower case, punctuation dropped, each space a hyphen.
    """
    text = re.sub(r"[^\w\s-]", "", heading.lower()).strip()
    return re.sub(r"\s", "-", text)


def help_slug(heading: str) -> str:
    """The anchor tools/help_site.py gives a heading.

    Args:
        heading: The heading's text.

    Returns:
        Lower case, each run of other characters than letters and digits one
        hyphen, none at either end.
    """
    return re.sub(r"[\W_]+", "-", heading.lower()).strip("-")


def collapse(text: str) -> str:
    """One space for every run of white space.

    Args:
        text: Any text.

    Returns:
        The text, trimmed.
    """
    return " ".join(text.split())


# ------------------------------------------------------------------ checks

def text_pattern(text: str) -> re.Pattern[str]:
    """A pattern that finds a table text, with its conversions, in prose.

    Args:
        text: A text of the table, English or German.

    Returns:
        A number or any text stands where a printf conversion stands.
    """
    flat = collapse(text).replace("%%", "\0")
    body = ""
    for n, piece in enumerate(check_docs.CONVERSION.split(flat)):
        if n % 2:
            body += check_docs.PRINTS.get(piece, check_docs.NUMBER)
        else:
            body += re.escape(piece).replace("\0", "%")
    return re.compile(body)


def prose(entry: dict) -> str:
    """All the words of a problem in one language.

    Args:
        entry: The problem's table for one language.

    Returns:
        Title, text fields, steps and table cells, collapsed.
    """
    parts = [entry.get(k, "") for k in TEXT_FIELDS]
    parts += entry.get("steps", [])
    for key in TABLE_FIELDS:
        parts += [cell for row in entry.get(key, []) for cell in row]
    return collapse(" ".join(parts))


def quotes(text: str, words: str) -> bool:
    """Whether prose quotes a table text word for word.

    Args:
        text: The text of the table in the language of the prose.
        words: The prose, collapsed.

    Returns:
        True when the whole text stands in the prose, or a quote in
        backticks of MIN_QUOTE characters or more is a part of it.
    """
    if text_pattern(text).search(words):
        return True
    flat = collapse(text)
    return any(len(q) >= MIN_QUOTE and q in flat
               for q in map(collapse, SPAN_RE.findall(words)))


def check_shape(data: dict, problems: list[str]) -> None:
    """Holds the source to its schema.

    Args:
        data: The parsed source.
        problems: Receives one line per fault.
    """
    for lang in LANGS:
        page = data.get("page", {}).get(lang)
        if not isinstance(page, dict) or set(page) != PAGE_KEYS:
            problems.append(f"{SOURCE_PATH}: [page.{lang}] needs "
                            f"{', '.join(sorted(PAGE_KEYS))} and no other key")
    where = data.get("where", {})
    for key, names in where.items():
        if set(names) != set(LANGS):
            problems.append(f"{SOURCE_PATH}: where.{key} needs a name in "
                            "English and in German")
    sections = {}
    for sec in data.get("section", []):
        if set(sec) != {"id", *LANGS}:
            problems.append(f"{SOURCE_PATH}: section {sec.get('id')!r} needs "
                            "id, en and de")
            continue
        if sec["id"] in sections:
            problems.append(f"{SOURCE_PATH}: section {sec['id']} twice")
        sections[sec["id"]] = len(sections)
    seen: set[str] = set()
    numbers: set[int] = set()
    last = -1
    for prob in data.get("problem", []):
        pid = prob.get("id", "?")
        missing = {"id", "number", "section", "en", "de"} - set(prob)
        if set(prob) - PROBLEM_KEYS or missing:
            problems.append(f"{SOURCE_PATH}: problem {pid}: keys are "
                            f"{', '.join(sorted(PROBLEM_KEYS))}; id, section, "
                            "en and de are required")
            continue
        if not ID_RE.match(pid) or pid in seen:
            problems.append(f"{SOURCE_PATH}: problem id {pid!r} is not "
                            "lower case words with hyphens, or is used twice")
        seen.add(pid)
        number = prob["number"]
        if type(number) is not int or number < 1 or number in numbers:
            problems.append(f"{SOURCE_PATH}: problem {pid}: number "
                            f"{number!r} is not a whole number from 1, or is "
                            "used twice")
        numbers.add(number)
        if prob["section"] not in sections:
            problems.append(f"{SOURCE_PATH}: problem {pid}: no section "
                            f"{prob['section']!r}")
        else:
            if sections[prob["section"]] < last:
                problems.append(f"{SOURCE_PATH}: problem {pid} is not in the "
                                "order of the sections")
            last = max(last, sections[prob["section"]])
        for key in prob.get("where", []):
            if key not in where:
                problems.append(f"{SOURCE_PATH}: problem {pid}: where "
                                f"{key!r} is not in [where]")
        for key in ("from", "to"):
            if key in prob and not VERSION_RE.match(prob[key]):
                problems.append(f"{SOURCE_PATH}: problem {pid}: {key} "
                                f"{prob[key]!r} is not a version like "
                                "0.24.1 or 0.24.1-rc6")
        for lang in LANGS:
            entry = prob[lang]
            if not isinstance(entry, dict) or set(entry) - set(FIELDS):
                problems.append(f"{SOURCE_PATH}: problem {pid}.{lang}: "
                                f"fields are {', '.join(FIELDS)}")
                continue
            for key in REQUIRED:
                if not entry.get(key):
                    problems.append(f"{SOURCE_PATH}: problem {pid}.{lang} "
                                    f"has no {key}")
            if not entry.get("do") and not entry.get("steps"):
                problems.append(f"{SOURCE_PATH}: problem {pid}.{lang} has "
                                "neither do nor steps")
        a, b = prob["en"], prob["de"]
        if len(a.get("steps", [])) != len(b.get("steps", [])):
            problems.append(f"{SOURCE_PATH}: problem {pid}: English and "
                            "German differ in the number of steps")
        for key in (*TABLE_FIELDS, *(k for k in TEXT_FIELDS
                                     if k not in REQUIRED)):
            if bool(a.get(key)) != bool(b.get(key)):
                problems.append(f"{SOURCE_PATH}: problem {pid}: {key} is "
                                "in one language only")
        for key in TABLE_FIELDS:
            shape = [[len(r) for r in e.get(key, [])] for e in (a, b)]
            if shape[0] != shape[1]:
                problems.append(f"{SOURCE_PATH}: problem {pid}: {key} has "
                                "another shape in the other language")


def check_texts(data: dict, texts: dict[str, textdb.Text],
                problems: list[str]) -> None:
    """Holds the text IDs to the tree's texts.

    Args:
        data: The parsed source.
        texts: Every text of textdb.read_all(), by name.
        problems: Receives one line per fault.
    """
    for prob in data.get("problem", []):
        for tid in prob.get("texts", []):
            text = texts.get(tid)
            if text is None:
                problems.append(f"{SOURCE_PATH}: problem {prob['id']}: no "
                                f"text {tid} in the text tables")
                continue
            for lang in LANGS:
                entry = prob.get(lang)
                if not isinstance(entry, dict):
                    continue
                shown = text.en if lang == "en" else text.german
                if not quotes(shown, prose(entry)):
                    problems.append(
                        f"{SOURCE_PATH}: problem {prob['id']}.{lang} does "
                        f"not quote {tid} word for word: `{shown}`")


def link_pieces(entry: dict) -> list[str]:
    """Every field of one language that can hold a link.

    Args:
        entry: The problem's table for one language.

    Returns:
        The text fields, the steps and the table cells.
    """
    pieces = [entry.get(k, "") for k in TEXT_FIELDS if k != "title"]
    pieces += entry.get("steps", [])
    for key in TABLE_FIELDS:
        pieces += [cell for row in entry.get(key, []) for cell in row]
    return pieces


def page_anchors(data: dict, lang: str) -> set[str]:
    """The anchors of a language's documentation page.

    Args:
        data: The parsed source.
        lang: "en" or "de".

    Returns:
        What check_docs.anchors() finds in the page the source gives.
    """
    return check_docs.anchors(render_doc(data, lang))


def check_links(data: dict, root: Path, problems: list[str]) -> None:
    """Holds every link of the prose to a target that exists.

    Args:
        data: The parsed source.
        root: The tree's root.
        problems: Receives one line per fault.
    """
    docs = (root / "docs").resolve()
    own = {lang: page_anchors(data, lang) for lang in LANGS}
    cache: dict[Path, set[str]] = {}
    for prob in data.get("problem", []):
        for lang in LANGS:
            entry = prob.get(lang)
            if not isinstance(entry, dict):
                continue
            where = f"{SOURCE_PATH}: problem {prob['id']}.{lang}"
            for piece in link_pieces(entry):
                for target in LINK_RE.findall(piece):
                    path, _, frag = target.partition("#")
                    if "://" in path:
                        continue
                    if not path:
                        if frag not in own[lang]:
                            problems.append(f"{where}: #{frag} is no heading "
                                            "of the page")
                        continue
                    found = (docs / path).resolve()
                    if not found.exists():
                        problems.append(f"{where}: {path} goes nowhere")
                        continue
                    if found.parent == docs and found.suffix == ".md":
                        german = found.name.endswith("-de.md")
                        if german != (lang == "de"):
                            problems.append(f"{where}: {path} is a page of "
                                            "the other language")
                    if frag and found.suffix == ".md":
                        if found not in cache:
                            cache[found] = check_docs.anchors(
                                found.read_text(encoding="utf-8"))
                        if frag not in cache[found]:
                            problems.append(f"{where}: {path} has no "
                                            f"heading #{frag}")


def check_files(data: dict, root: Path, texts: dict[str, textdb.Text],
                problems: list[str]) -> None:
    """Holds the written files to the source.

    Args:
        data: The parsed source.
        root: The tree's root.
        texts: Every text of textdb.read_all(), by name.
        problems: Receives one line per fault.
    """
    for rel, want in outputs(data, texts).items():
        path = root / rel
        have = path.read_text(encoding="utf-8") if path.exists() else None
        if have != want:
            problems.append(f"{rel}: differs from {SOURCE_PATH}; run "
                            "tools/problems.py")


def check_published(root: Path, problems: list[str]) -> None:
    """Holds the web help's build to the JSON file.

    Args:
        root: The tree's root.
        problems: Receives one line per fault.
    """
    path = root / PAGES_WORKFLOW
    if path.is_file() and PUBLISH not in path.read_text(encoding="utf-8"):
        problems.append(f"{PAGES_WORKFLOW}: the help's build does not "
                        f"carry the list: add `{PUBLISH}`")


def check(root: Path) -> list[str]:
    """Runs every check of --check.

    Args:
        root: The tree's root.

    Returns:
        One line per fault; empty when the source and the files agree.
    """
    try:
        data = read_source(root)
    except SourceError as err:
        return [str(err)]
    problems: list[str] = []
    check_shape(data, problems)
    if problems:
        return problems
    texts = {t.name: t for t in textdb.read_all(root)}
    check_texts(data, texts, problems)
    check_links(data, root, problems)
    check_files(data, root, texts, problems)
    check_published(root, problems)
    return problems


# ------------------------------------------------------------------ writing

def wrap(text: str, first: str, rest: str) -> str:
    """Breaks a paragraph at WIDTH columns.

    Args:
        text: The paragraph on one line.
        first: What the first line starts with.
        rest: What every other line starts with.

    Returns:
        The lines, each ended by a line break.  No line starts with a word
        that Markdown reads as a list item, a heading or a quote.
    """
    lines: list[str] = []
    line = first
    fresh = True
    for word in text.split():
        if (not fresh and len(line) + 1 + len(word) > WIDTH
                and not LINE_START.match(word)):
            lines.append(line)
            line = rest + word
        else:
            line += ("" if fresh else " ") + word
        fresh = False
    lines.append(line)
    return "".join(f"{ln}\n" for ln in lines)


def table(rows: list[list[str]], bare: bool = False) -> str:
    """A Markdown table.

    Args:
        rows: The header row, then the others.
        bare: Write the separator row as `|---|---|`, as the web help's
            pages do.

    Returns:
        The table's lines.
    """
    def row(cells: list[str]) -> str:
        return "| " + " | ".join(cells) + " |\n"
    sep = ("|" + "---|" * len(rows[0]) + "\n" if bare
           else row(["---"] * len(rows[0])))
    return row(rows[0]) + sep + "".join(row(r) for r in rows[1:])


def sections_of(data: dict) -> list[tuple[dict, list[dict]]]:
    """The sections with their problems.

    Args:
        data: The parsed source.

    Returns:
        (section, problems) in the source's order.
    """
    return [(sec, [p for p in data.get("problem", [])
                   if p["section"] == sec["id"]])
            for sec in data.get("section", [])]


def render_doc(data: dict, lang: str) -> str:
    """The wiki page of one language.

    Args:
        data: The parsed source.
        lang: "en" or "de".

    Returns:
        The page's text.
    """
    page = data["page"][lang]
    words, labels = WORDS[lang], LABELS[lang]
    out = [f"# {page['title']}\n\n{words['switch']}\n\n"]
    out += [wrap(p, "", "") + "\n" for p in page["intro"]]
    out.append(f"## {words['contents']}\n\n")
    out += [f"- [{sec[lang]}](#{slug(sec[lang])})\n"
            for sec, _ in sections_of(data)]
    for sec, probs in sections_of(data):
        out.append(f"\n## {sec[lang]}\n")
        for prob in probs:
            entry = prob[lang]
            out.append(f"\n### {entry['title']}\n\n")
            out.append(f"Problem {prob['number']}\n\n")
            for key in ("see", "why", "do", "check", "limit", "more"):
                lead = f"- **{labels[key]}:**"
                body = entry.get(key, "")
                if key == "do":
                    steps = entry.get("steps", [])
                    out.append(wrap(body, lead + " ", "  ") if body
                               else lead + "\n")
                    for n, step in enumerate(steps, 1):
                        out.append(wrap(step, f"  {n}. ", "     "))
                elif body:
                    out.append(wrap(body, lead + " ", "  "))
                else:
                    continue
                tab = entry.get(key + "_table")
                if tab:
                    out.append("\n" + table(tab) + "\n")
    return "".join(out)


def help_link(target: str, titles: dict[str, str]) -> str:
    """A link target of the prose as the help page writes it.

    Args:
        target: The target as the wiki page writes it.
        titles: The page's headings by their GitHub anchor.

    Returns:
        An address; the same page's anchors in the help's own form.
    """
    if target.startswith("#"):
        frag = target[1:]
        return "#" + help_slug(titles.get(frag, frag))
    return absolute(target)


def absolute(target: str, own: str = "") -> str:
    """A link target of the prose as an address.

    Args:
        target: The target relative to docs/, an anchor or an address.
        own: The wiki page an anchor of the page itself belongs to.

    Returns:
        https://... for a wiki page, a file of the repository or an
        address.
    """
    if "://" in target:
        return target
    path, hash_, frag = target.partition("#")
    if not path:
        return WIKI_URL + own + hash_ + frag
    parts = [p for p in path.split("/") if p != "."]
    up = bool(parts) and parts[0] == ".."
    while parts and parts[0] == "..":
        parts.pop(0)
    if not up and len(parts) == 1 and parts[0].endswith(".md"):
        return WIKI_URL + parts[0][:-3] + hash_ + frag
    return f"{REPO_URL}/blob/main/{'/'.join(parts)}{hash_}{frag}"


def convert_links(text: str, how) -> str:
    """Rewrites the link targets of a text.

    Args:
        text: Markdown.
        how: A function from a target to its replacement.

    Returns:
        The text with every `](target)` replaced.
    """
    return LINK_RE.sub(lambda m: f"]({how(m.group(1))})", text)


def help_escape(text: str) -> str:
    """Makes a text safe for the help's page format.

    Args:
        text: Wiki Markdown.

    Returns:
        The text with an underscore that sits in a word escaped, outside
        backticks, because the help's format reads a pair as emphasis.
    """
    parts = re.split(r"(`[^`]*`)", text)
    return "".join(p if p.startswith("`") else re.sub(r"(?<=\w)_(?=\w)",
                                                      r"\\_", p)
                   for p in parts)


def render_help(data: dict, lang: str) -> str:
    """The page of the web help in one language.

    Args:
        data: The parsed source.
        lang: "en" or "de".

    Returns:
        The page in the help's format (help/site/FORMAT.md).
    """
    page = data["page"][lang]
    labels = LABELS[lang]
    titles = {slug(sec[lang]): sec[lang] for sec, _ in sections_of(data)}
    for prob in data.get("problem", []):
        titles[slug(prob[lang]["title"])] = prob[lang]["title"]

    def fix(text: str) -> str:
        return help_escape(convert_links(
            text, lambda t: help_link(t, titles)))

    out = [f"---\nscreen: none\ntitle: {page['title']}\n"
           f"order: {HELP_ORDER}\n---\n\n# {page['title']}\n\n"]
    out += [fix(p) + "\n\n" for p in page["intro"]]
    for sec, probs in sections_of(data):
        out.append(f"## {sec[lang]}\n\n")
        for prob in probs:
            entry = prob[lang]
            out.append(f"### {fix(entry['title'])}\n\n")
            out.append(f"Problem {prob['number']}\n\n")
            for key in ("see", "why", "do", "check", "limit", "more"):
                body = entry.get(key, "")
                if key == "do":
                    steps = entry.get("steps", [])
                    if body:
                        out.append(f"**{labels[key]}:** {fix(body)}\n\n")
                    else:
                        out.append(f"**{labels[key]}:**\n\n")
                    if steps:
                        out.append("".join(
                            f"{n}. {fix(s)}\n"
                            for n, s in enumerate(steps, 1)) + "\n")
                elif body:
                    out.append(f"**{labels[key]}:** {fix(body)}\n\n")
                tab = entry.get(key + "_table")
                if tab:
                    rows = [[fix(c) for c in r] for r in tab]
                    out.append(table(rows, bare=True) + "\n")
    return "".join(out).rstrip("\n") + "\n"


def json_text(entry: dict, own: str) -> dict:
    """One language of a problem for the JSON file.

    Args:
        entry: The problem's table for one language.
        own: The wiki page the entry's own anchors belong to.

    Returns:
        The fields that are there, links as addresses.
    """
    def fix(text: str) -> str:
        return convert_links(text, lambda t: absolute(t, own))

    out: dict = {}
    for key in FIELDS:
        if key not in entry:
            continue
        value = entry[key]
        if key == "steps":
            out[key] = [fix(s) for s in value]
        elif key in TABLE_FIELDS:
            out[key] = [[fix(c) for c in row] for row in value]
        else:
            out[key] = fix(value)
    return out


def render_json(data: dict, texts: dict[str, textdb.Text]) -> str:
    """The JSON file.

    Args:
        data: The parsed source.
        texts: Every text of textdb.read_all(), by name.

    Returns:
        The file's text.
    """
    pages = {lang: DOC_PAGES[lang][5:-3] for lang in LANGS}
    doc: dict = {
        "schema": 1,
        "source": SOURCE_PATH,
        "page": {lang: WIKI_URL + pages[lang] for lang in LANGS},
        "where": data.get("where", {}),
        "sections": [dict(s) for s in data.get("section", [])],
        "problems": [],
    }
    for prob in data.get("problem", []):
        item: dict = {"id": prob["id"], "number": prob["number"],
                      "section": prob["section"],
                      "where": prob.get("where", []), "texts": []}
        for tid in prob.get("texts", []):
            text = texts.get(tid)
            if text is not None:
                item["texts"].append({"id": tid, "en": text.en,
                                      "de": text.german})
        item["from"] = prob.get("from")
        item["to"] = prob.get("to")
        for lang in LANGS:
            anchor = slug(prob[lang]["title"])
            item["url_" + lang] = f"{WIKI_URL}{pages[lang]}#{anchor}"
            item["help_" + lang] = (
                SITE_URL + ("de/" if lang == "de" else "")
                + "problems.html#" + help_slug(prob[lang]["title"]))
        for lang in LANGS:
            item[lang] = json_text(prob[lang], pages[lang])
        doc["problems"].append(item)
    return json.dumps(doc, ensure_ascii=False, indent=1) + "\n"


def numbered_texts(data: dict, texts: dict[str, textdb.Text]
                   ) -> list[tuple[str, int]]:
    """The panel's texts that a problem names, each with one number.

    A text that several problems name goes to the one whose title quotes
    it, else to the first of the page.

    Args:
        data: The parsed source.
        texts: Every text of textdb.read_all(), by name.

    Returns:
        (text ID, the problem's number), in the order of the page.
    """
    out: dict[str, int] = {}
    in_title: set[str] = set()
    for prob in data.get("problem", []):
        for tid in prob.get("texts", []):
            text = texts.get(tid)
            if (text is None or not text.macro
                    or text.path != textdb.TABLE_PATH):
                continue
            quoted = quotes(text.en, prob["en"]["title"])
            if tid not in out or (quoted and tid not in in_title):
                out[tid] = prob["number"]
            if quoted:
                in_title.add(tid)
    return list(out.items())


def render_table(data: dict, texts: dict[str, textdb.Text]) -> str:
    """The panel's table of the problems' numbers.

    Args:
        data: The parsed source.
        texts: Every text of textdb.read_all(), by name.

    Returns:
        The file's text.
    """
    rows = "".join(f"UI_PROBLEM({tid}, {number})\n"
                   for tid, number in numbered_texts(data, texts))
    return ("""/**
 * @file
 * @brief The texts of ui_text.def that a problem of help/problems/ names,
 *        each with the problem's number: UI_PROBLEM(text, number).
 *
 * Written by tools/problems.py; its --check holds this file to the source.
 * Read by shared/ui/frame/ui_problem.c.
 *
 * SPDX-License-Identifier: MIT
 */
""" + rows)


def outputs(data: dict, texts: dict[str, textdb.Text]) -> dict[str, str]:
    """Every file the source gives.

    Args:
        data: The parsed source.
        texts: Every text of textdb.read_all(), by name.

    Returns:
        The text of each file by its path from the tree's root.
    """
    out = {}
    for lang in LANGS:
        out[DOC_PAGES[lang]] = render_doc(data, lang)
        out[HELP_PAGES[lang]] = render_help(data, lang)
    out[JSON_PATH] = render_json(data, texts)
    out[TABLE_PATH] = render_table(data, texts)
    return out


# ----------------------------------------------------------------- coverage

def classify(text: textdb.Text) -> str:
    """Says what kind of message a text of the table is.

    Args:
        text: An entry of textdb.read_all().

    Returns:
        "alert" for a line of the alert band, "bus fault" for the bus-fault
        screen's texts, "refusal" for another text that refuses or reports a
        failure (tools/refusal_texts.py), else "".
    """
    if text.path not in refusal_texts.TABLES or not text.macro:
        return ""
    if text.key.startswith("ALERT_"):
        return "alert"
    if text.key.startswith(("BF_", "CAN_")):
        return "bus fault"
    return "refusal" if refusal_texts.refuses(text) else ""


def coverage(data: dict, texts: list[textdb.Text]
             ) -> dict[str, tuple[list, list]]:
    """Sorts the messages by whether a problem names them.

    Args:
        data: The parsed source.
        texts: The result of textdb.read_all().

    Returns:
        By kind, the keys with a problem and the keys without.
    """
    named = {t for p in data.get("problem", []) for t in p.get("texts", [])}
    out: dict[str, tuple[list, list]] = {}
    for text in texts:
        kind = classify(text)
        if kind:
            have, lack = out.setdefault(kind, ([], []))
            (have if text.key in named else lack).append(text.key)
    return out


def family(key: str) -> str:
    """The first word of a key, which names the screen that owns the text.

    Args:
        key: A text's key.

    Returns:
        The part before the first underscore.
    """
    return key.split("_")[0]


# --------------------------------------------------------------------- main

def main(argv: list[str] | None = None, root: Path | None = None) -> int:
    """Writes the files, checks them or lists the coverage.

    Args:
        argv: The arguments; None takes the command line's.
        root: The tree's root; the repository when None.

    Returns:
        0 when written or in order, 1 when --check finds a fault.
    """
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("--check", action="store_true",
                    help="fail if a file differs or a rule is broken")
    ap.add_argument("--coverage", action="store_true",
                    help="list the messages no problem names")
    ap.add_argument("--list", action="store_true",
                    help="with --coverage: every key, not the families")
    args = ap.parse_args(argv)
    root = root or ROOT
    try:
        if args.check:
            faults = check(root)
            for line in faults:
                print(line, file=sys.stderr)
            if not faults:
                data = read_source(root)
                print(f"{len(data.get('problem', []))} problems in "
                      f"{len(LANGS)} languages, the files are up to date")
            return 1 if faults else 0
        data = read_source(root)
        if args.coverage:
            return print_coverage(data, textdb.read_all(root), args.list)
        problems: list[str] = []
        check_shape(data, problems)
        if problems:
            print("\n".join(problems), file=sys.stderr)
            return 1
        texts = {t.name: t for t in textdb.read_all(root)}
        for rel, text in outputs(data, texts).items():
            path = root / rel
            path.parent.mkdir(parents=True, exist_ok=True)
            path.write_text(text, encoding="utf-8", newline="\n")
            print(f"wrote {rel}")
    except SourceError as err:
        print(err, file=sys.stderr)
        return 1
    return 0


def print_coverage(data: dict, texts: list[textdb.Text],
                   every_key: bool) -> int:
    """Prints how many messages a problem names.

    Args:
        data: The parsed source.
        texts: The result of textdb.read_all().
        every_key: Print each key, not the count by family.

    Returns:
        0.
    """
    for kind, (have, lack) in sorted(coverage(data, texts).items()):
        print(f"{kind}: {len(have) + len(lack)} texts, {len(have)} named by "
              f"a problem, {len(lack)} not")
        if every_key:
            english = {t.key: t.en for t in texts if t.macro}
            for key in lack:
                print(f"  {key}\t{' '.join(english[key].split())}")
        else:
            counts: dict[str, int] = {}
            for key in lack:
                counts[family(key)] = counts.get(family(key), 0) + 1
            print("  without: " + ", ".join(
                f"{k} {n}" for k, n in sorted(counts.items(),
                                              key=lambda kv: -kv[1])))
    return 0


if __name__ == "__main__":
    sys.exit(main())
