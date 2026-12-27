#!/usr/bin/env python3
"""Find, show, preview and check the texts of the interface.

    tools/texts.py find WORDS...     the texts that hold the words or are
                                     like them, in English or German, the
                                     nearest first, then the pages
    tools/texts.py show ID           a text: both languages, cells, who
                                     uses it, the glossary's words in it
    tools/texts.py preview ID        render the views that draw it, in
                                     English and German, into
                                     build/texts/ID/
    tools/texts.py check [--list]    run the checks that apply after a
                                     changed text

The texts are those of tools/textdb.py: ui_text.def, the nodes'
node_text.def, the ESC profiles and the web pages.  An ID is a table's
(`PL_GRP_PROG_PORT`, with or without `TX_`, or `NSS_T_ROLE`), an option as
`theme[1]`, or `path:key` for a text outside the tables, as `find` prints it;
the end of the path is enough (`i18n.ts:title`).

preview needs a C compiler and Pillow.  It renders the panel, the Dial and
the nodes (tools/text_preview.py).  The web pages, the Wi-Fi page and the
ESC profiles have no picture here; it names the command that shows them.

check compares the tree with --base (origin/main) and runs, for the texts
that changed, the steps CI runs for them: the word, unit and quote checks,
the format check, the pictures, the fit of every view and the host tests of
the texts.  The exit status is 0 when all passed, 1 when one failed and 2
when one could not run on this machine.

It runs on Linux and in Git Bash on Windows, there as `python tools/texts.py`.

SPDX-License-Identifier: MIT
"""

from __future__ import annotations

import argparse
import difflib
import re
import shutil
import subprocess
import sys
from dataclasses import dataclass
from pathlib import Path

import check_prose
import check_texts
import textdb

ROOT = Path(__file__).resolve().parent.parent
# The kinds of the web pages.
WEB = ("configurator", "flasher", "viewer", "inlay")
# The folders of the pages that quote a word of the panel.
PAGES = tuple(f"{page}/" for page in textdb.QUOTED)
NEAR = 0.6      # the similarity from which a text is listed


def cells(text: str) -> int:
    """The cells a text takes: one a code point."""
    return len(text)


def folded(text: str) -> str:
    """A text in lower case, its white space folded."""
    return " ".join(text.casefold().split())


# -------------------------------------------------------------------- find

def nearness(want: str, have: str) -> float:
    """Rates how near a text is to the words looked for.

    Args:
        want: The words, folded.
        have: The text, folded.

    Returns:
        4 for the same text, 3 to 4 for one that holds the words as they
        stand, 2 to 3 for one that holds each word, the shorter the
        higher; else the similarity of the two from NEAR to 1, and 0
        below.
    """
    if not have:
        return 0.0
    if want == have:
        return 4.0
    share = min(1.0, len(want) / len(have))
    if want in have:
        return 3.0 + share * 0.99
    if all(w in have for w in want.split()):
        return 2.0 + share * 0.99
    rate = difflib.SequenceMatcher(None, want, have, autojunk=False)
    if rate.real_quick_ratio() < NEAR or rate.quick_ratio() < NEAR:
        return 0.0
    ratio = rate.ratio()
    return ratio if ratio >= NEAR else 0.0


def search(words: str, texts: list[textdb.Text],
           ) -> list[tuple[float, textdb.Text]]:
    """Finds the texts that hold some words or are like them.

    Args:
        words: The words, in English or German, or a part of an ID.
        texts: The texts.

    Returns:
        (nearness, text), the nearest first; an ID that holds the words
        counts as a text that holds each of them.
    """
    want = folded(words)
    out = []
    for text in texts:
        rate = max(nearness(want, folded(text.en)),
                   nearness(want, folded(text.german)))
        if want.replace(" ", "_") in text.key.casefold():
            rate = max(rate, 2.0)
        if rate:
            out.append((rate, text))
    return sorted(out, key=lambda r: (-r[0], textdb.KINDS.index(r[1].kind),
                                      r[1].path, r[1].line))


def shown_german(text: textdb.Text) -> str:
    """The German of a text, "EN only" where the English is shown."""
    return f"{text.en}  (EN only)" if text.de is None else text.de


def page_lines(words: str, root: Path) -> list[str]:
    """Finds the lines of the Markdown pages that hold some words.

    Args:
        words: The words.
        root: The tree's root.

    Returns:
        "path:line: text" per line, quotes and code included.
    """
    want = folded(words)
    out = []
    for path in textdb.tree_files(root):
        if not check_prose.in_scope(path) or not (root / path).is_file():
            continue
        src = (root / path).read_text(encoding="utf-8")
        if want not in folded(src):
            continue
        out += [f"{path}:{n}: {check_prose.excerpt(line, words, 120)}"
                for n, line in enumerate(src.split("\n"), 1)
                if want in folded(line)]
    return out


def find(words: str, limit: int, root: Path) -> int:
    """Prints the texts and the page lines for some words.

    Args:
        words: The words.
        limit: The most texts, and the most page lines, to print.
        root: The tree's root.

    Returns:
        0 when a text or a page holds something, else 1.
    """
    found = search(words, textdb.filled(textdb.read_all(root), root))
    for _, text in found[:limit]:
        where = f"  {text.path}:{text.line}" if text.macro \
            else f"  line {text.line}"
        print(f"{text.name}{where}\n  EN {text.en}\n  DE {shown_german(text)}")
    if len(found) > limit:
        print(f"... {len(found) - limit} more texts: --limit N")
    lines = page_lines(words, root)
    if lines:
        print(f"\n{len(lines)} line(s) of the pages hold the words:")
        print("\n".join(lines[:limit]))
        if len(lines) > limit:
            print(f"... {len(lines) - limit} more lines: --limit N")
    if not found and not lines:
        print(f"no text is like {words!r}")
        return 1
    return 0


# -------------------------------------------------------------------- show

def resolve(ident: str, texts: list[textdb.Text]) -> list[textdb.Text]:
    """Finds the texts an ID names.

    Args:
        ident: The ID, or the end of `path:key`.
        texts: The texts.

    Returns:
        The texts of that ID; a setting has a label and a help line.

    Raises:
        SystemExit: No text or several places have it.
    """
    bare = ident.removeprefix("TX_")
    found = [t for t in texts if t.name in (ident, bare)] \
        or [t for t in texts if t.macro
            and t.key.casefold() == bare.casefold()] \
        or [t for t in texts if t.name.endswith(("/" + ident, ":" + ident))]
    if not found:
        near = difflib.get_close_matches(
            bare.upper(), [t.key for t in texts], 5, 0.6)
        raise SystemExit(f"no text {ident}"
                         + (f"; near: {', '.join(near)}" if near else ""))
    names = sorted({t.name for t in found})
    if len(names) > 1:
        raise SystemExit(f"{ident} is in several places: "
                         + ", ".join(names[:10]))
    return found


def use_pattern(text: textdb.Text) -> str:
    """The regular expression that finds a text's uses in the sources."""
    key = re.escape(text.key)
    if text.macro == "UI_OPTION":
        return rf"\bENUM_OPTS\({re.escape(text.group)}\)"
    if text.macro == "UI_TEXT":
        # A short ID such as ON is a word of its own elsewhere.
        bare = rf"|\b{key}\b" if "_" in text.key else ""
        return rf"\bTX_{key}\b|\b[A-Z]\w*\({key}\b{bare}"
    if text.macro == "UI_SERVO_TEXT":
        short = re.escape(text.key.removeprefix("SERVO_STR_"))
        return rf"\b{key}\b|\bL?S\({short}\)"
    if text.macro or text.kind == "code":
        return rf"\b{key}\b"
    # A web text: t('key'), or S.key.
    return rf"['\"`]{key}['\"`]|\.{key}\b"


def users(text: textdb.Text, root: Path) -> list[str]:
    """Finds the sources that name a text.

    Args:
        text: The text.
        root: The tree's root.

    Returns:
        "path:line: source line" per use, tests last.  A text of ui_text.def
        is looked for in the C sources, the tests and the web pages that
        quote it, any other in the folder of its app or in its own
        directory.
    """
    if text.kind == "profile" or re.match(r"line-\d+", text.key):
        return []
    rule = re.compile(use_pattern(text))
    if text.kind == "table":
        within = ("firmware/", "shared/", "test/", "tools/", *PAGES)
    elif text.kind in ("node", "code"):
        within = ("firmware/node/", "test/host/", *PAGES)
    else:
        within = (textdb.web_kind(text.path) + "/",)
    ends = (".ts",) if text.kind in WEB else (".c", ".h", ".py", ".ts")
    out = []
    for path in textdb.tree_files(root):
        if not path.startswith(within) or not path.endswith(ends) \
                or path in textdb.QUOTED.values() \
                or not (root / path).is_file():
            continue
        src = (root / path).read_text(encoding="utf-8", errors="replace")
        if (text.group or text.key).removeprefix("SERVO_STR_") not in src:
            continue
        for n, line in enumerate(src.split("\n"), 1):
            if rule.search(line) and (path, n) != (text.path, text.line):
                out.append((bool(textdb.NO_TEXTS.search(path)), path, n,
                            line.strip()[:100]))
    return [f"{path}:{n}: {line}" for _, path, n, line in sorted(out)]


def glossary_lines(text: textdb.Text, terms: list[textdb.Term]) -> list[str]:
    """Names the glossary's words in a text.

    Args:
        text: The text.
        terms: The glossary.

    Returns:
        A line per term whose English stands in the English, with its
        German, and one per forbidden word.
    """
    out = []
    for term in terms:
        for word in re.split(r", ", term.en):
            if word.endswith("…") or not re.search(
                    rf"(?<![\w-]){re.escape(word)}s?(?![\w-])", text.en,
                    0 if word.isupper() else re.I):
                continue
            note = f" ({term.note_en})" if term.note_en else ""
            out.append(f"{word}: {term.de}{note}")
            break
    for lang, words in (("en", text.en), ("de", text.de or "")):
        for _, key, word in check_texts.hits(words, tuple(terms), lang):
            out.append(f"NOT {word}: the word is "
                       f"\"{check_texts.advice(key, terms)}\"")
    return out


def show(ident: str, limit: int, root: Path) -> int:
    """Prints what is known of a text.

    Args:
        ident: Its ID.
        limit: The most uses to print.
        root: The tree's root.

    Returns:
        0.
    """
    texts = textdb.filled(textdb.read_all(root), root)
    found = resolve(ident, texts)
    terms = textdb.glossary(root / textdb.GLOSSARY_PATH)
    for text in found:
        print(f"{text.name}  {text.macro or text.kind}  "
              f"{text.path}:{text.line}")
        print(f"  EN {cells(text.en):>3} cells  {text.en}")
        print(f"  DE {cells(text.german):>3} cells  {shown_german(text)}")
        if text.de is None:
            print("  EN only: NULL in the German column, the German "
                  "interface shows the English")
        if text.cells is not None:
            print(f"  field: {text.cells} cells" if text.cells else
                  "  field: 0, measured by tools/render_ui.py --fit")
        same = [t for t in texts if t is not text
                and folded(t.en) == folded(text.en)
                and folded(t.german) != folded(text.german)]
        for other in same[:limit]:
            print(f"  other German: {other.name}: {other.german}")
        for line in glossary_lines(text, terms):
            print(f"  glossary: {line}")
    uses = users(found[0], root)
    print(f"  {len(uses)} use(s) in the sources" + (":" if uses else ""))
    for line in uses[:limit]:
        print(f"    {line}")
    if len(uses) > limit:
        print(f"    ... {len(uses) - limit} more: --limit N")
    return 0


# ----------------------------------------------------------------- preview

def no_picture(text: textdb.Text) -> str:
    """Says how to see a text that no renderer draws, "" for the others."""
    if text.macro == "UI_WEB_TEXT":
        return ("the Wi-Fi page: test/host/wa_mock_server.py serves it "
                "(docs/Building.md)")
    if text.kind == "profile":
        return "an ESC profile: ESC STICK shows it for the ESC chosen"
    if text.kind in WEB:
        return f"a web page: npm ci and npm run dev in {text.kind}/"
    return ""


def preview(ident: str, limit: int, out: Path | None, root: Path) -> int:
    """Renders the views that draw a text.

    Args:
        ident: Its ID.
        limit: The most views to write.
        out: The folder of the pictures; build/texts/<ID> when None.
        root: The tree's root.

    Returns:
        0 when a view was written, 1 when none draws the text, 2 when it
        cannot be rendered here.
    """
    found = resolve(ident, textdb.read_all(root))
    where = no_picture(found[0])
    if where:
        print(f"{found[0].name}: {where}")
        return 2
    if shutil.which("cc") is None:
        print("no C compiler on PATH as cc", file=sys.stderr)
        return 2
    try:
        import PIL  # noqa: F401
    except ImportError:
        print("Pillow is required: pip install pillow", file=sys.stderr)
        return 2
    import text_preview
    views = text_preview.find_views(found)
    if not views:
        width = found[0].cells
        print(f"no view draws {found[0].name}" + (
            f"; the table declares its field with {width} cells"
            if width else ""))
        return 1
    print(f"{len(views)} view(s): {', '.join(v.title for v in views)}")
    if len(views) > limit:
        print(f"the first {limit} are written: --limit N")
    folder = out or root / "build" / "texts" / re.sub(
        r"[^\w.-]+", "-", found[0].name)
    for path in text_preview.write(views[:limit], folder):
        print(f"wrote {path}")
    return 0


# ------------------------------------------------------------------- check

@dataclass(frozen=True)
class Step:
    """One check that a changed text calls for."""

    command: tuple[str, ...]    # after the Python, or npm and its words
    paths: str                  # it applies to a changed file that matches
    needs: str = ""             # the program it needs on PATH
    cwd: str = ""               # the folder it runs in


TABLE = r"shared/text/"
NODE = r"firmware/node/main/.*\.[ch]"
PAGE = r".*\.md"
WEB = r"(?:configurator|flasher|viewer|inlay)/(?:src|core|drawings)/.*"
# Quick ones first.
STEPS = (
    Step(("tools/gen_glossary.py", "--check"),
         rf"{TABLE}glossary\.tsv|docs/Language(?:-de)?\.md"),
    Step(("tools/check_texts.py", "--check"),
         rf"{TABLE}.*|{NODE}|shared/esc/profiles/.*|{WEB}|{PAGE}"),
    Step(("tools/check_units.py", "--check"),
         rf"{TABLE}.*|{NODE}|shared/esc/profiles/.*|{WEB}|{PAGE}"),
    Step(("tools/check_literals.py", "--check"),
         rf"{TABLE}.*\.def|{NODE}|shared/(?:ui|ncore)/.*\.c"),
    Step(("tools/check_web_texts.py", "--check"), WEB),
    Step(("tools/gen_panel_words.py", "--check"),
         rf"{TABLE}.*\.def|{WEB}|tools/panel_words_literal\.tsv"),
    Step(("tools/check_docs.py",), rf"{TABLE}.*|{PAGE}"),
    Step(("tools/problems.py", "--check"),
         rf"{TABLE}.*\.def|help/problems(?:/.*\.toml|\.json)|tools/problems\.py"
         r"|docs/Problems(?:-de)?\.md|help/content/(?:en|de)/problems\.md"),
    Step(("tools/gen_log_presets.py", "--check"), rf"{TABLE}.*\.def"),
    Step(("tools/gen_plane_tables.py", "--check"), rf"{TABLE}.*\.def"),
    Step(("tools/gen_esc_profiles.py", "--check"), r"shared/esc/profiles/.*"),
    Step(("tools/check_formats.py",), rf"{TABLE}.*\.def|{NODE}", "cc"),
    Step(("tools/render_dial.py", "--check"), rf"{TABLE}.*\.def", "cc"),
    Step(("tools/render_node.py", "--check"), rf"{TABLE}.*\.def|{NODE}",
         "cc"),
    Step(("tools/render_rnode.py", "--check"), rf"{TABLE}.*\.def|{NODE}",
         "cc"),
    Step(("tools/rc.py", "test",
          "^test_(text|dial_fit|wa_page|settings|servo_report|node_)"),
         rf"{TABLE}.*\.def|{NODE}", "cmake"),
    Step(("tools/render_ui.py", "--fit"), rf"{TABLE}.*\.def", "cc"),
    Step(("tools/render_ui.py", "--check"), rf"{TABLE}.*\.def", "cc"),
    *(Step(("npm", "test"), rf"{app}/.*", "npm", app)
      for app in ("configurator", "flasher", "viewer", "inlay")),
)


def changed_files(base: str, root: Path) -> list[str]:
    """Lists the files that differ from a branch.

    Args:
        base: The branch or commit; its merge base with HEAD counts.
        root: The tree's root.

    Returns:
        The committed, the uncommitted and the new files.

    Raises:
        SystemExit: git does not know the base.
    """
    def git(*args: str) -> str:
        run = subprocess.run(["git", *args], cwd=root, capture_output=True)
        if run.returncode:
            raise SystemExit(f"git {' '.join(args)}: "
                             + run.stderr.decode("utf-8", "replace").strip())
        return run.stdout.decode("utf-8")
    start = git("merge-base", base, "HEAD").strip()
    names = git("diff", "--name-only", "-z", start) \
        + git("ls-files", "-z", "--others", "--exclude-standard")
    return sorted({n for n in names.split("\0") if n})


def steps_for(files: list[str]) -> list[Step]:
    """The steps that apply to changed files, in order."""
    return [s for s in STEPS
            if any(re.fullmatch(s.paths, f) for f in files)]


def check(base: str, only_list: bool, root: Path) -> int:
    """Runs the checks that apply.

    Args:
        base: What the tree is compared with.
        only_list: True to print the commands and run nothing.
        root: The tree's root.

    Returns:
        0 when all passed, 1 when one failed, 2 when one could not run.
    """
    steps = steps_for(changed_files(base, root))
    if not steps:
        print(f"no text differs from {base}")
        return 0
    failed, missing = [], []
    for step in steps:
        shown = " ".join(step.command) + (f" in {step.cwd}/" if step.cwd
                                          else "")
        if only_list:
            print(shown)
            continue
        tool = shutil.which(step.needs) if step.needs else sys.executable
        if tool is None or (step.cwd and not (
                root / step.cwd / "node_modules").is_dir()):
            missing.append(f"{shown}: " + (
                f"{step.needs} is not on PATH" if tool is None
                else "run npm ci there first"))
            continue
        print(f"== {shown}", flush=True)
        command = [tool, *step.command[1:]] if step.cwd \
            else [sys.executable, *step.command]
        if subprocess.run(command, cwd=root / step.cwd).returncode:
            failed.append(shown)
    if only_list:
        return 0
    for name in failed:
        print(f"FAILED {name}", file=sys.stderr)
    for name in missing:
        print(f"NOT RUN {name}", file=sys.stderr)
    print(f"{len(steps)} check(s): {len(failed)} failed, {len(missing)} not "
          "run")
    return 1 if failed else 2 if missing else 0


def main(argv: list[str] | None = None, root: Path | None = None) -> int:
    """Runs one of the four commands.

    Args:
        argv: The arguments; None takes the command line's.
        root: The tree's root; the repository when None.

    Returns:
        The exit status.
    """
    ap = argparse.ArgumentParser(
        prog="texts.py", description=__doc__.splitlines()[0])
    sub = ap.add_subparsers(dest="command", required=True)
    p = sub.add_parser("find", help="the texts like some words")
    p.add_argument("words", nargs="+")
    p.add_argument("--limit", type=int, default=15)
    p = sub.add_parser("show", help="one text and who uses it")
    p.add_argument("id")
    p.add_argument("--limit", type=int, default=15)
    p = sub.add_parser("preview", help="render the views that draw a text")
    p.add_argument("id")
    p.add_argument("--limit", type=int, default=6)
    p.add_argument("--out", type=Path)
    p = sub.add_parser("check", help="run the checks a changed text needs")
    p.add_argument("--base", default="origin/main")
    p.add_argument("--list", action="store_true",
                   help="print the commands and run nothing")
    args = ap.parse_args(argv)
    root = root or ROOT
    # A Windows console writes the text in its own code page otherwise.
    for stream in (sys.stdout, sys.stderr):
        if hasattr(stream, "reconfigure"):
            stream.reconfigure(encoding="utf-8", errors="replace")
    if args.command == "find":
        return find(" ".join(args.words), args.limit, root)
    if args.command == "show":
        return show(args.id, args.limit, root)
    if args.command == "preview":
        return preview(args.id, args.limit, args.out, root)
    return check(args.base, args.list, root)


if __name__ == "__main__":
    sys.exit(main())
