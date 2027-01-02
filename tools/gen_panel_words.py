#!/usr/bin/env python3
"""Generate the words of the panel that the web pages quote.

A page that tells the reader which button to tap takes the button's word
from the text table (shared/text), as the panel shows it in English and in
German.  The pages go online with every merge, the panel gets a new word
with a release: the words are read at a release's tag, not from the tree.

    python3 tools/gen_panel_words.py            # write the files
    python3 tools/gen_panel_words.py --check    # fail if a file differs
    python3 tools/gen_panel_words.py --strict   # --check, and the tag must
                                                # be there

- configurator/core/panel_words.ts: the release of
  configurator/package.json, whose tag the page's data names;
- flasher/src/panel_words.ts: the stable release, which the page offers
  first.  The file names it; a run without --check takes the newest.

The log viewer and the inlay creator quote no control of the panel.  The
viewer's words for its own figures come from tools/gen_log_presets.py.

A source of the page names a word by its ID in a template literal,
`${EN.WLS_BIND}` in the English text and `${DE.WLS_BIND}` in the German
one, an option of a setting as `${EN['i228_src[1]']}`.  A Dial or a node
shows English until a panel gives it a language: both texts name what such
a device shows as `${FRESH.DIAL_NOT_BOUND}`.  The file holds the IDs the
page names and no other.  tools/texts.py shows the sentence with
the words in it.

`--check` compares the file with the tag.  A clone without the tag, as the
`Lint` job of ci.yml has, checks the IDs of the sources against the file
and the literals below, and says so; pages.yml passes `--strict` on a clone
with every tag.  Before the release's tag exists, CONFIGURATOR_BEFORE_TAG=1
reads HEAD when its firmware header names the release, as
configurator/core/tools/check.ts does.  Two reports leave the exit status
at 0: a word that the tree's table writes in another way than the release,
or that it no longer has, and a stable release newer than the flasher's.

A device's word in capitals that stands in a text of these two pages as a
literal fails, unless tools/panel_words_literal.tsv lists it with its
reason, or it is the label of a control of the page itself.  An entry with
an ID holds the word to the release: it fails when the panel shows another
word in one of the languages.  An ID with `+` before it is one the release
does not have yet; the row fails with the first release that has it, and
the page quotes the ID from there on.  An ID or `-` with `/EN` behind it
is a word of the English texts alone: the release is held to its English,
and a German text that writes the word fails.

SPDX-License-Identifier: MIT
"""

from __future__ import annotations

import argparse
import functools
import json
import os
import re
import sys
from pathlib import Path

import release_kind
import textdb
from lib.git import output_or_none

ROOT = Path(__file__).resolve().parent.parent
LITERALS = "tools/panel_words_literal.tsv"
HEADER = "shared/link/include/rcbench_version.h"
BEFORE_TAG_ENV = "CONFIGURATOR_BEFORE_TAG"
# The page, its generated file, and the file that holds its release, None
# where the generated file names it.
PAGES = {
    "configurator": (textdb.QUOTED["configurator"],
                     "configurator/package.json"),
    "flasher": (textdb.QUOTED["flasher"], None),
}
NAMED = re.compile(r"at the tag (v[\w.-]+)")
# A label in capitals: at least 2 letters, no conversion.
ENGLISH = "/EN"
LABEL = re.compile(r"[A-ZÄÖÜ0-9][A-ZÄÖÜ0-9.&/+ -]*[A-ZÄÖÜ0-9]")
FIELD = re.compile(r"\$?\{[^{}]*\}")


class WordError(Exception):
    """A word, a tag or a file is not as the tool needs it."""


Words = dict[str, tuple[str, str]]


def tags(root: Path) -> list[str]:
    """Gives the release tags of the clone, newest first."""
    out = (output_or_none("tag", "--list", "v[0-9]*", root=root)
           or "").split()
    return sorted((t for t in out if re.fullmatch(
        r"v\d+\.\d+\.\d+(-rc\d+)?", t)), key=release_kind.order_key,
        reverse=True)


def newest_stable(root: Path) -> str | None:
    """Gives the newest stable release's tag, None without one."""
    return next((t for t in tags(root) if not release_kind.is_testing(t)),
                None)


def ref_of(root: Path, tag: str) -> str | None:
    """Gives the commit a release's files are read at.

    Args:
        root: The repository.
        tag: The release's tag.

    Returns:
        The tag; HEAD before the tag exists, when BEFORE_TAG_ENV is 1 and
        the firmware header at HEAD names the release; None otherwise.
    """
    if output_or_none("rev-parse", "--quiet", "--verify",
                      f"refs/tags/{tag}^{{commit}}", root=root) is not None:
        return tag
    if os.environ.get(BEFORE_TAG_ENV) != "1":
        return None
    src = output_or_none("show", f"HEAD:{HEADER}", root=root) or ""
    found = dict(re.findall(
        r"#define\s+RCBENCH_VERSION_(MAJOR|MINOR|PATCH|RC)\s+(\d+)", src))
    if not {"MAJOR", "MINOR", "PATCH"} <= found.keys():
        return None
    name = "v{MAJOR}.{MINOR}.{PATCH}".format(**found)
    if int(found.get("RC", "0")):
        name += f"-rc{found['RC']}"
    return "HEAD" if name == tag else None


@functools.lru_cache(maxsize=8)
def table_at(root: Path, ref: str) -> tuple[textdb.Text, ...]:
    """Reads the device's texts at a commit.

    Args:
        root: The repository.
        ref: The commit or tag.

    Returns:
        The entries of the text tables; before node_text.def, the pairs in
        the nodes' own sources as well.

    Raises:
        WordError: The commit has no text table.
    """
    src = output_or_none("show", f"{ref}:{textdb.TABLE_PATH}", root=root)
    if src is None:
        raise WordError(f"{ref} has no {textdb.TABLE_PATH}")
    out = list(textdb.parse_table(src))
    node = output_or_none("show", f"{ref}:{textdb.NODE_TABLE_PATH}",
                          root=root)
    if node is not None:
        return (*out, *textdb.parse_table(node, textdb.NODE_TABLE_PATH))
    names = (output_or_none("ls-tree", "-r", "--name-only", ref,
                            "firmware/node/main/", root=root)
             or "").split("\n")
    for name in names:
        if name.endswith(".c"):
            out += textdb.c_pairs(name, output_or_none(
                "show", f"{ref}:{name}", root=root) or "")
    return tuple(out)


def tree_table(root: Path) -> tuple[textdb.Text, ...]:
    """Reads the device's texts of the working tree."""
    return (*textdb.read_table(root / textdb.TABLE_PATH),
            *textdb.read_table(root / textdb.NODE_TABLE_PATH))


def word_of(key: str, texts: tuple[textdb.Text, ...],
            now: tuple[textdb.Text, ...]) -> tuple[str, str] | None:
    """Gives a word in English and German.

    Args:
        key: Its ID.
        texts: The device's texts of the release.
        now: Those of the tree.

    Returns:
        The pair without the spaces that indent it; for an ID the release
        does not have, that of the release's node text with the ID's
        English, whose array names no ID.  None when there is none.

    Raises:
        WordError: The key has more than one text.
    """
    # A setting's label and its help line have one ID; a page quotes the
    # label.
    hit = [t for t in texts if t.key == key and t.macro != "UI_SETTING_HELP"]
    if not hit:
        en = {t.en for t in now if t.key == key and t.kind == "node"}
        hit = [t for t in texts if t.kind == "code" and t.en in en]
    pairs = {(t.en.strip(), t.german.strip()) for t in hit}
    if len(pairs) > 1:
        raise WordError(f"{key} has {len(pairs)} different texts")
    return pairs.pop() if pairs else None


def sources(root: Path, page: str) -> dict[str, str]:
    """Reads the sources of a page that can hold a text.

    Args:
        root: The repository.
        page: One of PAGES.

    Returns:
        The text by path, without the generated file.
    """
    return {p: (root / p).read_text(encoding="utf-8")
            for p in textdb.tree_files(root)
            if p.startswith(page + "/") and p != PAGES[page][0]
            and textdb.reader_of(p) is textdb.ts_pairs
            and (root / p).is_file()}


def german(files: dict[str, str]) -> set[str]:
    """Gives the IDs a page quotes in German."""
    return {m[2] or m[3] for src in files.values()
            for m in textdb.QUOTE.finditer(src) if m[1] == "DE"}


def quoted(files: dict[str, str]) -> dict[str, str]:
    """Finds the words a page quotes.

    Args:
        files: Its sources by path.

    Returns:
        The place that names it first, by ID, in the order of the IDs.
    """
    out: dict[str, str] = {}
    for path, src in files.items():
        for m in textdb.QUOTE.finditer(src):
            row = src.count("\n", 0, m.start()) + 1
            out.setdefault(m[2] or m[3], f"{path}:{row}")
    return dict(sorted(out.items()))


def rendered(page: str, tag: str, words: Words) -> str:
    """Writes a page's file.

    Args:
        page: One of PAGES.
        tag: The release.
        words: The words by ID.

    Returns:
        The TypeScript source.
    """
    def table(name: str, at: int) -> list[str]:
        language = ("English", "German")[at]
        out = ["/**",
               f" * The {language} words of the panel and its devices that "
               "the page quotes, by the ID of the text table.",
               " * Written by tools/gen_panel_words.py.", " */",
               f"export const {name} = {{"]
        for key, pair in words.items():
            word = pair[at].replace("\\", "\\\\").replace("'", "\\'")
            name = key if key.isidentifier() else f"'{key}'"
            out.append(f"  {name}: '{word}',")
        return [*out, "} as const;"]

    return "\n".join([
        "// Generated by tools/gen_panel_words.py: do not edit.  The words of",
        "// the panel and its devices this page quotes, by their ID in "
        "shared/text,",
        f"// at the tag {tag}, the release the {page} describes.",
        "", *table("EN", 0), "", *table("DE", 1), "",
        "/** What a device shows that no panel has given a language yet. */",
        "export const FRESH = EN;", ""])


def tag_of(root: Path, page: str, newest: bool) -> str:
    """Gives the release a page describes.

    Args:
        root: The repository.
        page: One of PAGES.
        newest: Take the newest stable release for a page whose generated
            file names it, not the one it names.

    Returns:
        The tag.

    Raises:
        WordError: The page names no release and the clone has no tag.
    """
    path, source = PAGES[page]
    if source is not None:
        data = json.loads((root / source).read_text(encoding="utf-8"))
        return f"v{data['version']}"
    named = NAMED.search((root / path).read_text(encoding="utf-8")) \
        if (root / path).is_file() else None
    tag = newest_stable(root) if newest or named is None else None
    if tag is None and named is None:
        raise WordError(f"{path} names no release and the clone has no tag")
    return tag or named[1]


def literals(root: Path) -> list[tuple[str, str, str, str]]:
    """Reads the words that stand as literals.

    Returns:
        (page or "*", word, ID or "", reason) per row.

    Raises:
        WordError: A row is not page, word, ID or -, reason.
    """
    out = []
    src = (root / LITERALS).read_text(encoding="utf-8")
    for n, line in enumerate(src.split("\n"), 1):
        if not line or line.startswith("#"):
            continue
        cols = line.split("\t")
        if len(cols) != 4 or not all(cols):
            raise WordError(f"{LITERALS}:{n}: not page, word, ID or -, "
                            "reason")
        out.append((cols[0], cols[1], "" if cols[2] == "-" else cols[2],
                    cols[3]))
    return out


def literal_hits(root: Path, page: str, files: dict[str, str],
                 now: tuple[textdb.Text, ...]) -> tuple[list[str], set[str]]:
    """Finds the device's words a page writes itself.

    Args:
        root: The repository.
        page: One of PAGES.
        files: Its sources by path.
        now: The device's texts of the tree.

    Returns:
        (a problem per literal without a reason, the listed words seen).
    """
    texts = [t for path, src in files.items()
             for t in textdb.ts_pairs(path, src)]
    english = {w for p, w, key, _ in literals(root)
               if p in ("*", page) and key.endswith(ENGLISH)}
    # The page's own controls: a text that is a label and nothing else.
    own = {w for t in texts for w in (t.en, t.german) if LABEL.fullmatch(w)}
    listed = {w for p, w, _, _ in literals(root) if p in ("*", page)}
    words = {w.strip() for t in now for w in (t.en, t.german)
             if LABEL.fullmatch(w.strip())
             and len(re.findall(r"[A-ZÄÖÜ]", w)) > 1} | listed
    rule = re.compile(r"(?<![\w-])(?:" + "|".join(
        re.escape(w) for w in sorted(words, key=len, reverse=True))
        + r")(?![\w-])")
    out, seen = [], set()
    for t in texts:
        for lang, text in (("EN", t.en), ("DE", t.german)):
            if text in own:
                continue
            for m in rule.finditer(FIELD.sub("\0", text)):
                if m[0] in english and lang == "DE":
                    out.append(f"{t.path}:{t.line}: DE {m[0]!r} is a word "
                               f"of the English texts alone ({LITERALS})")
                elif m[0] in listed:
                    seen.add(m[0])
                elif m[0] not in own:
                    out.append(f"{t.path}:{t.line}: {lang} {m[0]!r} is a "
                               "word of the panel's table: quote its ID, or "
                               f"give the reason in {LITERALS}")
    return out, seen


def pair_hits(files: dict[str, str]) -> list[str]:
    """Finds a quote of the other language in a text.

    Args:
        files: A page's sources by path.

    Returns:
        A problem per quote.  One language may quote a word the other
        writes in its sentence ("trim" beside TRIMMUNG).
    """
    out = []
    for path, src in files.items():
        for t in textdb.ts_pairs(path, src):
            en, de = (textdb.QUOTE.findall(" ".join(FIELD.findall(s)))
                      for s in (t.en, t.german))
            for name, found in (("EN", en), ("DE", de)):
                out += [f"{path}:{t.line}: {q[0]}.{q[1] or q[2]} in the "
                        f"{name} text" for q in found
                        if q[0] not in (name, "FRESH")]
    return out


def words_at(root: Path, tag: str, ref: str, names: dict[str, str],
             now: tuple[textdb.Text, ...]) -> tuple[Words, list[str]]:
    """Reads the words a page quotes at its release.

    Args:
        root: The repository.
        tag: The release.
        ref: The commit it is read at.
        names: The place by ID.
        now: The device's texts of the tree.

    Returns:
        (the words by ID, a problem per ID the release has no word for).
    """
    out: Words = {}
    bad = []
    texts = table_at(root, ref)
    for key, place in names.items():
        pair = word_of(key, texts, now)
        if pair is None:
            bad.append(f"{place}: {tag} has no text {key}")
        elif "%" in pair[0]:
            bad.append(f"{place}: {key} is a format: {pair[0]!r}")
        else:
            out[key] = pair
    return out, bad


def drift(page: str, tag: str, words: Words, in_german: set[str],
          now: tuple[textdb.Text, ...]) -> list[str]:
    """Names what changes with the next release.

    Args:
        page: One of PAGES.
        tag: Its release.
        words: The words by ID as the page has them.
        in_german: The IDs it quotes in German; of another only the
            English counts, which a device without a language shows.
        now: The device's texts of the tree.

    Returns:
        A line per word the tree writes in another way or has no more.
    """
    out = []
    for key, pair in words.items():
        new = word_of(key, now, now)
        if new is None:
            out.append(f"{page}: {key} {pair[0]!r}, {pair[1]!r} of {tag} is "
                       "no longer in the table: name another ID with the "
                       "next release")
        elif new[0] != pair[0] or key in in_german and new != pair:
            out.append(f"{page}: {key} is {pair[0]!r}, {pair[1]!r} in {tag} "
                       f"and {new[0]!r}, {new[1]!r} in the tree")
    return out


def run_page(root: Path, page: str, check: bool,
             strict: bool) -> tuple[list[str], list[str]]:
    """Writes or checks one page's file.

    Args:
        root: The repository.
        page: One of PAGES.
        check: Compare and write nothing.
        strict: A missing tag is a problem.

    Returns:
        (the problems, the notes).
    """
    path = root / PAGES[page][0]
    tag = tag_of(root, page, not check)
    files = sources(root, page)
    now = tree_table(root)
    names = quoted(files)
    bad, _ = literal_hits(root, page, files, now)
    bad += pair_hits(files)
    old = path.read_text(encoding="utf-8") if path.is_file() else ""
    ref = ref_of(root, tag)
    if ref is None:
        words = textdb.panel_words(old)
        if strict or not check:
            bad.append(f"{page}: the clone has no tag {tag}")
        if rendered(page, tag, words) != old \
                or list(words) != list(names):
            bad.append(f"{PAGES[page][0]} does not match the page's "
                       "sources: run tools/gen_panel_words.py on a clone "
                       "with the tags")
        return bad, [f"{page}: no tag {tag} in this clone: the words are "
                     "not compared with the release",
                     *drift(page, tag, words, german(files), now)]
    words, missing = words_at(root, tag, ref, names, now)
    bad += missing
    texts = table_at(root, ref)
    for where, word, key, _ in literals(root):
        if where not in ("*", page) or not key:
            continue
        if key.startswith("+"):
            if word_of(key[1:], texts, now) is not None:
                bad.append(f"{LITERALS}: {word!r}: {tag} has {key[1:]}: "
                           "quote it")
            continue
        name = key.removesuffix(ENGLISH)
        if name == "-":
            continue
        shown = word_of(name, texts, now)
        held = shown[:1] if shown and name != key else shown
        if held != (word, word)[:1 if name != key else 2]:
            bad.append(f"{LITERALS}: {word!r}: {tag} shows {shown} for "
                       f"{name}")
    want = rendered(page, tag, words)
    if not check and not missing:
        path.write_text(want, encoding="utf-8", newline="\n")
    elif want != old:
        bad.append(f"{PAGES[page][0]} differs from the words of {tag}: run "
                   "tools/gen_panel_words.py")
    notes = drift(page, tag, words, german(files), now)
    stable = newest_stable(root)
    if PAGES[page][1] is None and stable not in (None, tag):
        notes.append(f"{page}: its words are those of {tag}; {stable} is "
                     "the newest stable release: run "
                     "tools/gen_panel_words.py")
    return bad, notes


def unused(root: Path) -> list[str]:
    """Names the listed literals no page writes."""
    now = tree_table(root)
    seen = {page: literal_hits(root, page, sources(root, page), now)[1]
            for page in PAGES}
    return [f"{LITERALS}: {word!r} stands in no text of {page}"
            for page, word, _, _ in literals(root)
            if not any(word in seen[p] for p in PAGES
                       if page in ("*", p))]


def main(argv: list[str] | None = None, root: Path | None = None) -> int:
    """Runs the generator.

    Args:
        argv: The arguments; those of the command line when None.
        root: The repository; this one when None.

    Returns:
        0, 1 when a check fails.
    """
    parser = argparse.ArgumentParser(description=__doc__.split("\n\n")[0])
    parser.add_argument("--check", action="store_true",
                        help="fail if a file differs")
    parser.add_argument("--strict", action="store_true",
                        help="--check, and fail without the release's tag")
    args = parser.parse_args(argv)
    root = root or ROOT
    problems: list[str] = []
    try:
        for page in PAGES:
            bad, notes = run_page(root, page, args.check or args.strict,
                                  args.strict)
            problems += bad
            for note in notes:
                print(f"note: {note}")
        problems += unused(root)
    except (WordError, textdb.TextError) as e:
        problems.append(str(e))
    for problem in problems:
        print(problem, file=sys.stderr)
    if not problems:
        print("panel words: the pages quote what their release shows")
    return 1 if problems else 0


if __name__ == "__main__":
    sys.exit(main())
