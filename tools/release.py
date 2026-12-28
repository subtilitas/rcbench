#!/usr/bin/env python3
"""Move the version of the tree, or the release the web pages describe.

    python3 tools/release.py version            # print the tree's version
    python3 tools/release.py bump X.Y.Z[-rcN]   # move the tree to a version
    python3 tools/release.py pages X.Y.Z[-rcN]  # move the web pages to a
                                                # published release
    python3 tools/release.py size [BUILD]       # write the panel image's size
    python3 tools/release.py --check            # fail if a text disagrees

The one source of the version is shared/link/include/rcbench_version.h.  No
command makes a tag, a commit or a release.

`bump` opens the release's pull request.  It writes the header, every place
of docs/ and help/ that tools/release_texts.tsv names, and every picture of
the panel, the Dials and the nodes (RENDERERS; --no-render leaves them
out).  Then it lists what a person does: the section of CHANGELOG.md,
the measured figures, and the statements that name the version left behind.
It refuses a tree that fails --check and a version that is not newer;
--back takes an older one, which undoes a bump byte for byte.

`size` reads the built release image of the panel, firmware/panel/build-release
or BUILD, and writes its bytes, the room under its slot and the version into
the measured texts of docs/Performance.md and its German page.  It refuses an
image of another version than the tree's and one without the IOmcu images.

`pages` follows the published release, so it comes after the tag.  The pages
go online with every merge, and a reader has the released panel, not the
tree's.  It writes the release into configurator/package.json, its lock file
and drawings/anchors.json, moves each anchor of the data file
(core/catalogue.ts) to the line that holds its text at the tag, and runs
tools/gen_panel_words.py, which reads the words of the panel at that tag and
those of the newest stable release for the flasher.  Where the text stands
in as many lines as at the release before, the anchor keeps its place among
them.  An anchor whose line is still not certain is listed and stays.
Without the tag it stops; with CONFIGURATOR_BEFORE_TAG=1 it reads HEAD when
the header there names the release, as gen_panel_words.py does.

`--check` fails when

- the header's comment or a place of the table names another version than
  the header's numbers;
- a row of the table matches no text;
- the tree is at a release candidate, and a text outside the table names it
  or a later candidate of the same number.  At a final release the version
  also stands in examples and older statements: those are listed, and the
  exit status stays 0;
- the files of the configurator name more than one release, or one newer
  than the header.

Not read: CHANGELOG.md, test/, the tests of the pages, generated files.

An odd minor number is a testing release and an even one a stable release; a
release candidate is a testing release and a GitHub pre-release
(tools/release_kind.py).

SPDX-License-Identifier: MIT
"""

from __future__ import annotations

import argparse
import dataclasses
import fnmatch
import json
import re
import subprocess
import sys
from pathlib import Path

import c6_image
import gen_panel_words
import image_slot
from lib.git import output_or_none, tracked
import release_kind

ROOT = Path(__file__).resolve().parent.parent
HEADER = "shared/link/include/rcbench_version.h"
TABLE = "tools/release_texts.tsv"
KINDS = ("place", "measured", "limit", "fact")
# The kinds whose text holds {V}, a version of any number.
MOVING = ("place", "measured")

# What makes the panel's release image, and what follows the measured text in
# the docs: the image's bytes, the bytes left and their share, and the slot's.
RELEASE_BUILD = "firmware/panel/build-release"
BUILD_IT = "./rc build iomcu iomcu-rbmod panel-release"
#: The reason of the measured rows that `size` writes; it leaves the sizes of
#: the other images, which name the release they were measured at.
PANEL_SIZE = "the panel image's size"
NUMBER = r"\d{1,3}(?:[ ,.]\d{3})+"
FIGURES = re.compile(rf"(\s+)({NUMBER})(\D+)({NUMBER})(\s+\()(\d+[.,]\d)"
                     rf"(%\)\D+)({NUMBER})")

# The tools that draw the pictures of docs/img.  A bump runs each in full: the
# version stands on the pages of UPDATES, Wi-Fi, LOGS, FILES and SETUP and on
# the Dials and nodes, and a list of those screens goes out of date.
RENDERERS = (("tools/render_ui.py", "--lang", "all"),
             ("tools/render_dial.py",), ("tools/render_node.py",),
             ("tools/render_rnode.py",))

PACKAGE = "configurator/package.json"
LOCK = "configurator/package-lock.json"
DRAWINGS = "configurator/drawings/anchors.json"
WORDS = "configurator/core/panel_words.ts"
CATALOGUE = "configurator/core/catalogue.ts"

# The texts read for a version outside the table.
SUFFIXES = (".md", ".c", ".h", ".def", ".txt", ".cmake", ".py", ".sh", ".yml",
            ".ts", ".html")
SKIP = ("CHANGELOG.md", "test/*", "*/test/*", "*/e2e/*", "*_gen.c",
        "configurator/core/panel_words.ts", "flasher/src/panel_words.ts")

VERSION = r"(?:0|[1-9]\d*)\.(?:0|[1-9]\d*)\.(?:0|[1-9]\d*)(?:-rc[1-9]\d*)?"
PARTS = ("MAJOR", "MINOR", "PATCH", "RC")


class ReleaseError(Exception):
    """A version, a file or the table is not as the tool needs it."""


@dataclasses.dataclass(frozen=True)
class Row:
    """One row of the table: its kind, files, text, reason and line."""

    kind: str
    files: tuple[str, ...]
    text: str
    reason: str
    line: int

    def reads(self, path: str) -> bool:
        """Tells whether the row is for the file @p path."""
        return any(fnmatch.fnmatchcase(path, f) for f in self.files)

    def pattern(self) -> re.Pattern[str]:
        """Gives the row's text as a pattern; the group is the version."""
        if self.kind not in MOVING:
            # A line break in a text that a tool wraps is a space.
            return re.compile(r"\s+".join(map(re.escape,
                                              self.text.split(" "))))
        return re.compile(self.text.replace("{V}", f"({VERSION})"), re.M)


def key(version: str) -> tuple[int, ...]:
    """Gives the order of @p version; ReleaseError when it is out of form."""
    try:
        return release_kind.order_key(f"v{version}")
    except ValueError as e:
        raise ReleaseError(str(e)) from None


def read(root: Path, path: str) -> str:
    """Reads a file of the tree with its line ends as they are."""
    try:
        return (root / path).read_bytes().decode("utf-8")
    except OSError as e:
        raise ReleaseError(f"{path}: {e.strerror}") from None


def write(root: Path, path: str, text: str) -> bool:
    """Writes a file when its text differs; tells whether it did."""
    if read(root, path) == text:
        return False
    (root / path).write_bytes(text.encode("utf-8"))
    return True


def tree_version(header: str) -> str:
    """Gives the version the numbers of the header make."""
    got = []
    for part in PARTS:
        m = re.search(rf"^#define RCBENCH_VERSION_{part}[ \t]+(\d+)[ \t]*$",
                      header, re.M)
        if m is None:
            raise ReleaseError(f"{HEADER} has no RCBENCH_VERSION_{part}")
        got.append(int(m.group(1)))
    return "%d.%d.%d" % tuple(got[:3]) + (f"-rc{got[3]}" if got[3] else "")


def with_version(header: str, version: str) -> str:
    """Gives the header with the numbers of @p version."""
    for part, number in zip(PARTS, release_kind.parse(f"v{version}"),
                            strict=True):
        header = re.sub(
            rf"^(#define RCBENCH_VERSION_{part}[ \t]+)\d+", rf"\g<1>{number}",
            header, flags=re.M)
    return header


def table(root: Path) -> list[Row]:
    """Reads the rows of the table."""
    rows = []
    for n, line in enumerate(read(root, TABLE).splitlines(), 1):
        if not line or line.startswith("#"):
            continue
        cells = line.split("\t")
        if len(cells) != 4 or not all(cells) or cells[0] not in KINDS:
            raise ReleaseError(f"{TABLE}:{n}: not kind, files, text, reason")
        if (cells[0] in MOVING) != ("{V}" in cells[2]):
            raise ReleaseError(f"{TABLE}:{n}: {{V}} belongs in a row of the "
                               f"kind {' or '.join(MOVING)}, and in no other")
        rows.append(Row(cells[0], tuple(cells[1].split()), cells[2], cells[3],
                        n))
    return rows


def tree_files(root: Path) -> list[str]:
    """Lists the files of the tree that git tracks."""
    try:
        files = tracked(root=root)
    except subprocess.CalledProcessError as err:
        raise ReleaseError(f"git ls-files: {err.stderr.strip()}") from err
    return [f for f in files if (root / f).is_file()]


def line_of(text: str, at: int) -> int:
    """Gives the line number of the offset @p at."""
    return text.count("\n", 0, at) + 1


@dataclasses.dataclass
class Text:
    """One file's text with what the table says of it.

    `places` are (start, end, version) of the versions bump writes; `kept`
    are (start, end, row) of the texts it leaves.
    """

    path: str
    text: str
    places: list[tuple[int, int, str]]
    kept: list[tuple[int, int, Row]]


def scan(root: Path, rows: list[Row]) -> tuple[list[Text], list[Row]]:
    """Reads the files of the tree against the table.

    Returns:
        The texts, and the rows that match none.
    """
    texts, used = [], set()
    for path in tree_files(root):
        if path == TABLE or not path.endswith(SUFFIXES) \
                or any(fnmatch.fnmatchcase(path, s) for s in SKIP):
            continue
        mine = [r for r in rows if r.reads(path)]
        text = read(root, path)
        t = Text(path, text, [], [])
        for row in mine:
            if row.kind != "place":
                t.kept += [(m.start(), m.end(), row)
                           for m in row.pattern().finditer(text)]
        used.update(row for _, _, row in t.kept)
        for row in mine:
            if row.kind != "place":
                continue
            for m in row.pattern().finditer(text):
                used.add(row)
                a, b = m.span(1)
                if not any(s <= a and b <= e for s, e, _ in t.kept) \
                        and (a, b, m.group(1)) not in t.places:
                    t.places.append((a, b, m.group(1)))
        t.places.sort()
        texts.append(t)
    return texts, [r for r in rows if r not in used]


def strays(t: Text, version: str) -> list[tuple[int, str]]:
    """Lists the texts outside the table that name the tree's version.

    Args:
        t: The file.
        version: The tree's version.

    Returns:
        (line, version found), a later candidate of the same number included.
    """
    base = version.split("-rc")[0]
    if base not in t.text:
        return []
    own = [(a, b) for a, b, _ in t.places] + [(a, b) for a, b, _ in t.kept]
    out = []
    for m in re.finditer(rf"(?<![\d.]){re.escape(base)}(?:-rc[1-9]\d*)?"
                         r"(?![\d?]|\.\d|-rc)", t.text):
        got = m.group(0)
        later = "-rc" in got and "-rc" in version and key(got) > key(version)
        if (got == version or later) \
                and not any(a <= m.start() and m.end() <= b for a, b in own):
            out.append((line_of(t.text, m.start()), got))
    return out


def page_releases(root: Path) -> list[tuple[str, str]]:
    """Lists (place, release) of the configurator's files."""
    package = json.loads(read(root, PACKAGE))
    lock = json.loads(read(root, LOCK))
    words = gen_panel_words.NAMED.search(read(root, WORDS))
    return [(PACKAGE, package["version"]), (LOCK, lock["version"]),
            (f"{LOCK} packages", lock["packages"][""]["version"]),
            (DRAWINGS, json.loads(read(root, DRAWINGS))["release"]),
            (WORDS, words.group(1)[1:] if words else "none")]


def problems(root: Path) -> tuple[list[str], list[str]]:
    """Holds the texts of the tree to its version.

    Returns:
        The problems, and notes that leave the exit status at 0.
    """
    version = tree_version(read(root, HEADER))
    key(version)
    texts, idle = scan(root, table(root))
    bad = [f"{TABLE}:{r.line}: matches no text: {r.text}" for r in idle]
    notes: list[str] = []
    for t in texts:
        bad += [f"{t.path}:{line_of(t.text, a)}: names {got}; the tree is at "
                f"{version}" for a, _, got in t.places if got != version]
        say = bad if "-rc" in version else notes
        say += [f"{t.path}:{n}: names {got} outside {TABLE}: write \"the "
                f"current release\", or add a row"
                for n, got in strays(t, version)]
    pages = page_releases(root)
    first = pages[0][1]
    bad += [f"{place} names release {got}, {PACKAGE} {first}"
            for place, got in pages if got != first]
    if key(first) > key(version):
        bad.append(f"{PACKAGE} names release {first}, newer than the tree's "
                   f"{version}")
    return bad, notes


def kind_line(version: str) -> str:
    """Says what kind of release @p version is."""
    if release_kind.is_testing(f"v{version}"):
        return f"{version} is a testing release, a pre-release on GitHub"
    return f"{version} is a stable release"


def changelog_has(root: Path, version: str) -> bool:
    """Tells whether CHANGELOG.md has the section of @p version."""
    return re.search(rf"^## {re.escape(version)} - ",
                     read(root, "CHANGELOG.md"), re.M) is not None


def left(root: Path, was: str, version: str) -> list[str]:
    """Lists what a person does after a bump from @p was to @p version."""
    out = []
    if not changelog_has(root, version):
        out.append(f"CHANGELOG.md: the section \"## {version} - <date>\"; "
                   f"tools/check_docs.py fails without it")
    texts, _ = scan(root, table(root))
    names = re.compile(rf"(?<![\d.]){re.escape(was)}(?![\d.])")
    for t in texts:
        for a, _, row in sorted(t.kept, key=lambda k: k[0]):
            at = f"{t.path}:{line_of(t.text, a)}"
            if row.kind == "measured":
                out.append(f"{at}: {row.reason}: {BUILD_IT}, then "
                           f"python3 tools/release.py size")
            elif row.kind == "limit" and names.search(row.text):
                out.append(f"{at}: \"{row.text}\": still true of {version}? "
                           f"({row.reason})")
    out.append(f"after the release v{version} is published: "
               f"python3 tools/release.py pages {version}")
    return out


def render(root: Path) -> None:
    """Draws every picture of the docs, in both languages."""
    for tool in RENDERERS:
        done = subprocess.run([sys.executable, *tool], cwd=root, check=False)
        if done.returncode:
            raise ReleaseError(f"{tool[0]} failed: the texts are written, "
                               f"the pictures are not")


def bump(root: Path, version: str, back: bool, draw: bool) -> None:
    """Moves the tree to @p version and says what is left.

    Args:
        root: The tree.
        version: The new version.
        back: Take an older version.
        draw: Draw the screenshots as well.

    Raises:
        ReleaseError: The tree is at the version already, the version is older
            and --back is not given, or the tree disagrees with itself.
    """
    new = key(version)
    was = tree_version(read(root, HEADER))
    if new == key(was):
        raise ReleaseError(f"the tree is at {was} already")
    if (new < key(was)) != back:
        raise ReleaseError(f"{version} is older than {was}: --back takes it"
                           if not back else f"{version} is newer than {was}")
    bad, _ = problems(root)
    if bad:
        raise ReleaseError("the tree disagrees with itself before the bump:\n"
                           + "\n".join(bad))
    texts, _ = scan(root, table(root))
    count = 0
    for t in texts:
        text = t.text
        for a, b, _ in reversed(t.places):
            text = text[:a] + version + text[b:]
        if t.path == HEADER:
            text = with_version(text, version)
        if write(root, t.path, text):
            print(f"wrote {t.path} ({len(t.places)})")
            count += 1
    print(f"{count} files, from {was} to {version}", flush=True)
    if draw:
        render(root)
    print(kind_line(version))
    if not back:
        print("left for a person:")
        print("\n".join(f"- {line}" for line in left(root, was, version)))


def image_facts(build: Path, version: str) -> tuple[int, int]:
    """Gives the bytes of the panel image in @p build and of its slot.

    ReleaseError when the image is not the whole release image of @p version.

    Returns:
        The size of the image in bytes and the size of the smaller of its
        slots.

    Raises:
        ReleaseError: The image is not the whole release image of the version.
    """
    try:
        data = (build / image_slot.IMAGE).read_bytes()
        slots = image_slot.ota_slots((build / image_slot.TABLE).read_bytes())
        cache = (build / "CMakeCache.txt").read_text(encoding="utf-8")
        got = c6_image.image_info(data)[1]
    except (OSError, c6_image.C6Error) as e:
        raise ReleaseError(f"{build}: {e}: {BUILD_IT} makes it") from None
    if got != version:
        raise ReleaseError(f"{build} holds {got}, the tree is at {version}: "
                           f"{BUILD_IT}")
    for name in ("RCBENCH_IOMCU_BIN", "RCBENCH_IOMCU_RBMOD_BIN"):
        if not re.search(rf"^{name}:\w+=.*\S", cache, re.M):
            raise ReleaseError(f"the image in {build} carries no {name}: "
                               f"{BUILD_IT}")
    wrong = image_slot.problems(len(data), slots)
    if wrong:
        raise ReleaseError("\n".join(wrong))
    return len(data), min(slots.values())


def size(root: Path, build: Path) -> None:
    """Writes the panel image's size into the measured texts of the docs."""
    version = tree_version(read(root, HEADER))
    image, slot = image_facts(build, version)
    share = f"{100 * (slot - image) / slot:.1f}"
    texts, _ = scan(root, table(root))
    for t in texts:
        rows = {row for _, _, row in t.kept
                if row.kind == "measured" and row.reason == PANEL_SIZE}
        text = t.text
        for row in rows:
            m = row.pattern().search(text)
            f = FIGURES.match(text, m.end())
            if f is None:
                raise ReleaseError(f"{t.path}:{line_of(text, m.start())}: no "
                                   f"size, room, share and slot follow")
            a, b = m.span(1)
            parts = list(f.groups())
            for at, bytes_ in ((1, image), (3, slot - image), (7, slot)):
                mark = next((c for c in ",." if c in parts[at]), " ")
                parts[at] = f"{bytes_:,}".replace(",", mark)
            parts[5] = share.replace(".", "," if "," in parts[5] else ".")
            text = (text[:a] + version + text[b:m.end()] + "".join(parts)
                    + text[f.end():])
        if rows:
            wrote = write(root, t.path, text)
            print(f"{'wrote' if wrote else 'holds'} {t.path}: {image:,} "
                  f"bytes, {slot - image:,} ({share}%) free")


def squash(text: str) -> str:
    """Reads each run of white space as one space, as check.ts does."""
    return " ".join(text.split())


ANCHOR = re.compile(
    r"\brepo\((?P<path>'[^']*'|[A-Z][A-Z0-9_]*), (?P<line>\d+), "
    r"(?P<has>'(?:[^'\\]|\\.)*'|\"(?:[^\"\\]|\\.)*\")\)")
CONSTANT = re.compile(r"^const ([A-Z][A-Z0-9_]*) = '([^']*)';", re.M)
PAD_ROWS = re.compile(r"^const PAD_ROWS\b[^=]*= \[\n(.*?)^\];", re.M | re.S)
PAD = re.compile(r"\[(\d+), '[^']*', (\d+|null), (\d+)\]")


def moved_anchors(source: str, read_at, read_was
                  ) -> tuple[str, int, list[str]]:
    """Moves the anchors of the data file to the lines that hold their text.

    Args:
        source: The text of core/catalogue.ts.
        read_at: Gives the text of a path at the release, None without it.
        read_was: The same at the release the anchors are of.

    Returns:
        The new text, the count of anchors moved, and the anchors that need
        a person.
    """
    names = dict(CONSTANT.findall(source))
    files: dict[tuple[bool, str], list[str] | None] = {}
    edits: list[tuple[int, int, str]] = []
    odd: list[str] = []

    def lines_of(path: str, old: bool) -> list[str] | None:
        if (old, path) not in files:
            text = (read_was if old else read_at)(path)
            files[old, path] = None if text is None \
                else [squash(x) for x in text.split("\n")]
        return files[old, path]

    def place(path: str, has: str, line: int, span: tuple[int, int]) -> None:
        lines, want = lines_of(path, False), squash(has)
        if lines is None:
            odd.append(f"{path}:{line}: the release has no such file")
            return
        hits = [n for n, x in enumerate(lines, 1) if want in x]
        was = [n for n, x in enumerate(lines_of(path, True) or [], 1)
               if want in x]
        if len(hits) == 1:
            new = hits[0]
        elif len(hits) == len(was) and line in was:
            new = hits[was.index(line)]
        elif line in hits and not was:
            new = line
        else:
            new = 0
        if new:
            if new != line:
                edits.append((*span, str(new)))
        else:
            where = f"lines {', '.join(map(str, hits))}" if hits else "no line"
            odd.append(f"{path}:{line}: \"{has}\" stands in {where}")

    for m in ANCHOR.finditer(source):
        path = m["path"]
        path = path[1:-1] if path[0] == "'" else names.get(path, path)
        place(path, re.sub(r"\\(.)", r"\1", m["has"][1:-1]), int(m["line"]),
              m.span("line"))
    block = PAD_ROWS.search(source)
    for m in PAD.finditer(source, *block.span(1)) if block else ():
        pad, gpio = m[1], m[2]
        place(names["OUT_BIND"], f"{{ {pad}, LINK_PAD_" if gpio == "null"
              else f"{{ {gpio}, {pad},", int(m[3]), m.span(3))
    for a, b, new in sorted(edits, reverse=True):
        source = source[:a] + new + source[b:]
    return source, len(edits), odd


def pages(root: Path, version: str) -> None:
    """Moves the web pages to the published release @p version."""
    key(version)
    ref = gen_panel_words.ref_of(root, f"v{version}")
    if ref is None:
        raise ReleaseError(f"this clone has no tag v{version}: the pages "
                           f"describe a published release")
    was = page_releases(root)[0][1]
    for path, field, count in ((PACKAGE, "version", 1), (LOCK, "version", 2),
                               (DRAWINGS, "release", 1)):
        text, n = re.subn(rf'^(\s*"{field}": "){re.escape(was)}"',
                          rf'\g<1>{version}"', read(root, path),
                          count=count, flags=re.M)
        if n != count:
            raise ReleaseError(f"{path} names {was} {n} times, not {count}")
        if write(root, path, text):
            print(f"wrote {path} ({n})")

    def at(where: str):
        return lambda path: output_or_none("show", f"{where}:{path}",
                                           root=root)

    source, moved, odd = moved_anchors(read(root, CATALOGUE), at(ref),
                                       at(f"v{was}"))
    if write(root, CATALOGUE, source):
        print(f"wrote {CATALOGUE} ({moved} anchors)")
    done = subprocess.run([sys.executable, "tools/gen_panel_words.py"],
                          cwd=root, check=False)
    print("left for a person:")
    if done.returncode:
        print("- the words gen_panel_words.py names above, then run it again")
    for line in odd:
        print(f"- {CATALOGUE}: {line}")
    print("- tools/panel_words_literal.tsv and the texts of the pages, where "
          "the release has another word")
    print("- npm test and npm run check -- --strict in configurator/core")


def main(argv: list[str] | None = None, root: Path = ROOT) -> int:
    """Runs the tool on @p argv; returns the exit status."""
    ap = argparse.ArgumentParser(
        description="Move the version of the tree, or the release the web "
                    "pages describe.")
    ap.add_argument("--check", action="store_true",
                    help="fail when a text disagrees with the header")
    sub = ap.add_subparsers(dest="command")
    sub.add_parser("version", help="print the tree's version")
    b = sub.add_parser("bump", help="move the tree to a version")
    b.add_argument("version", metavar="X.Y.Z[-rcN]")
    b.add_argument("--back", action="store_true",
                   help="take an older version: undo a bump")
    b.add_argument("--no-render", action="store_true",
                   help="leave the screenshots out")
    p = sub.add_parser("pages",
                       help="move the web pages to a published release")
    p.add_argument("version", metavar="X.Y.Z[-rcN]")
    s = sub.add_parser("size", help="write the panel image's size")
    s.add_argument("build", metavar="BUILD", nargs="?", type=Path,
                   default=root / RELEASE_BUILD)
    args = ap.parse_args(argv)
    if args.check == (args.command is not None):
        ap.error("one of version, bump, pages, size and --check")
    try:
        if args.command == "version":
            print(tree_version(read(root, HEADER)))
        elif args.command == "bump":
            bump(root, args.version, args.back, not args.no_render)
        elif args.command == "pages":
            pages(root, args.version)
        elif args.command == "size":
            size(root, args.build)
        else:
            bad, notes = problems(root)
            print("\n".join([*(f"note: {n}" for n in notes), *bad]
                            or ["every version text agrees with "
                                f"{tree_version(read(root, HEADER))}"]))
            return 1 if bad else 0
    except ReleaseError as e:
        print(f"release: {e}", file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
