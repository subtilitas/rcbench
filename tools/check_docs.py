#!/usr/bin/env python3
"""Check the docs against the code for the claims a machine can verify.

Not a linter and not a spell checker.  This looks only at assertions whose
truth is decidable from the tree: does that screenshot exist, does that link
go anywhere, does CMake build that test binary, is that count the count.

Covered: docs/ (the wiki source), README.md and README-de.md, STATUS.md, and
the pages under hardware/; CONTRIBUTING.md, SECURITY.md and CHANGELOG.md for
their links and anchors only.  A screenshot the web help (help/content) shows
by view name counts as shown.  The wiki pages are additionally held to the
sidebar, to the Home page of their language and to having a German
counterpart.  The `Who compiles what` table in
docs/Building.md is derived from the three build files.  The stick pages'
table of how a run ends is held to esc_stick_reason_is_fault().  A German
page that quotes an interface string in backticks quotes the German the
screen shows, not its English.

A table cell of docs/Link.md and docs/Link-de.md is at most 600 characters.

Numbers a page states are held to the constant that sets them: the link
protocol's version, the heartbeat and link timings, the heartbeat and CAN
pins, the coverage floors and the stack margin, each as one sentence in
FACTS below; every table row that names a C constant; the ceiling table in
Performance.md against the --max-lines arguments in ci.yml; and the pin
counts in hardware/docs/Pins.md against ioboard-pinmap-draft.json.  A sentence
in FACTS that is reworded so its pattern matches nowhere fails, so a check
does not lapse with an edit.

    python3 tools/check_docs.py

A count that grows with every change (test binaries, screenshots, views,
texts) stands as a floor, "more than 1,000", and is held as one.

    python3 tools/check_docs.py --figures    # the counts themselves

Prints one line per problem and exits 1 if there were any.  Frame-cost numbers
are checked separately by `tools/frame_cost.py --check-doc`, and the coverage
figure by `tools/coverage.py --check`, because both of those have to run a
measurement first.

SPDX-License-Identifier: MIT
"""

from __future__ import annotations

import argparse
import pathlib
import re
import sys

import frame_cost
from lib.git import tracked
import textdb

REPO = pathlib.Path(__file__).resolve().parent.parent
DOCS = REPO / "docs"
IMG = DOCS / "img"
HARDWARE = REPO / "hardware"
# The pages whose table cells stay short, and how long a cell may be.  What a
# register page needs beyond that stands under its table.
CELL_PAGES = ("docs/Link.md", "docs/Link-de.md")
CELL_LIMIT = 600
# The web help's pages show screenshots by view name, `view:<name>`: an
# English page shows docs/img/<name>.png, a German one docs/img/de/<name>.png.
HELP = REPO / "help" / "content"

# Markdown outside docs/ that the link and anchor checks also cover: the
# README in both languages, the running record, and the hardware pages.
ROOT_PAGES = [REPO / "README.md", REPO / "README-de.md", REPO / "STATUS.md"]

# Pages held to the link and anchor checks alone.  The changelog's released
# sections state what a release was, so the checks of what the tree is now
# (option lists, constants) do not read it; a link in it still has to open.
LINK_ONLY_PAGES = [REPO / "CONTRIBUTING.md", REPO / "SECURITY.md",
                   REPO / "CHANGELOG.md", REPO / "testbench" / "OPEN.md",
                   REPO / "test" / "host" / "README.md",
                   REPO / "shared" / "rsn9" / "README.md",
                   REPO / "firmware" / "rpbb" / "README.md"]

# Pages that are navigation rather than content, and so are not expected to be
# linked from the sidebar like the rest.
SIDEBAR_EXEMPT = {"_Sidebar.md", "Home.md", "Home-de.md"}

# The wiki is bilingual: every English page has a German one beside it, named
# with a -de suffix because a wiki page is addressed by its title and there is
# no folder to put a language in.  Checked rather than trusted: the sidebar
# offers a translation whether or not the file exists.
DE_SUFFIX = "-de.md"


def english_pages() -> list[pathlib.Path]:
    """The English pages under docs/."""
    return [p for p in pages() if not p.name.endswith(DE_SUFFIX)]

WORDS = {
    "no": 0, "one": 1, "two": 2, "three": 3, "four": 4, "five": 5, "six": 6,
    "seven": 7, "eight": 8, "nine": 9, "ten": 10, "eleven": 11, "twelve": 12,
    "thirteen": 13, "fourteen": 14, "fifteen": 15, "sixteen": 16,
    "seventeen": 17, "eighteen": 18, "nineteen": 19, "twenty": 20,
}

LINK_RE = re.compile(r"\]\(([^)\s#]+)(?:#[^)\s]*)?\)")


def as_number(text: str) -> int | None:
    """The integer @p text spells as digits or as a number word, or None."""
    text = text.strip().lower().replace(",", "")
    if text.isdigit():
        return int(text)
    return WORDS.get(text)


def read(path: pathlib.Path) -> str:
    """The text of @p path as UTF-8, with its line endings unchanged."""
    with open(path, encoding="utf-8", newline="") as fh:
        return fh.read()


def pages() -> list[pathlib.Path]:
    """Every Markdown page under docs/, sorted."""
    return sorted(DOCS.glob("*.md"))


def hardware_pages() -> list[pathlib.Path]:
    """Every Markdown page under the hardware folder, sorted."""
    return sorted(HARDWARE.rglob("*.md"))


def linked_pages() -> list[pathlib.Path]:
    """Every markdown file held to the tree: links, anchors and claims.

    A root page that does not exist is reported by check_translations rather
    than crashing the link walk.

    Returns:
        The paths, sorted, of the pages, the root pages that exist and the
        hardware pages.
    """
    return pages() + [p for p in ROOT_PAGES if p.exists()] + hardware_pages()


def walked_pages() -> list[pathlib.Path]:
    """Every markdown file whose links and anchors are checked.

    Returns:
        linked_pages() and the pages of LINK_ONLY_PAGES that exist.
    """
    return linked_pages() + [p for p in LINK_ONLY_PAGES if p.exists()]


HEADING_RE = re.compile(r"^#{1,6}\s+(.*?)\s*$", re.M)
# An anchor of its own, for a heading whose old name a released section of
# the changelog or a page outside the repository links.
ANCHOR_ID_RE = re.compile(
    r'<a id="([^"]+)"></a>(?=[ \t]*$|\[|<a id=)', re.M)


def anchors(text: str) -> set[str]:
    """The fragment ids GitHub derives from a page's headings.

    Lowercase, punctuation dropped, each space to a hyphen, so
    "Files & update" is "files--update".  Close enough to GitHub's rule for
    the links this project actually writes.  A line `<a id="name"></a>` is
    an anchor as well, and so is one directly before a link: Screens.md
    keeps the old names of the sections of its two other pages that way.

    Returns:
        The ids, one for each heading and each such `<a id>`.
    """
    out = set(ANCHOR_ID_RE.findall(text))
    for heading in HEADING_RE.findall(text):
        slug = re.sub(r"[^\w\s-]", "", heading.lower()).strip()
        out.add(re.sub(r"\s", "-", slug))
    return out


ANCHOR_RE = re.compile(r"\]\(([^)\s#]*)#([^)\s]+)\)")


def check_anchors(problems: list[str]) -> None:
    """A link to a heading points at a heading that exists.

    A link check on the file alone passes a dead fragment: the reader lands
    at the top of the page.
    """
    known = {}
    for page in walked_pages():
        known[page.resolve()] = anchors(read(page))

    for page in walked_pages():
        for target, fragment in ANCHOR_RE.findall(read(page)):
            if "://" in target:
                continue
            resolved = ((page.parent / target).resolve() if target
                        else page.resolve())
            if resolved not in known:
                continue          # a non-markdown target; check_links has it
            if fragment not in known[resolved]:
                where = ("itself" if resolved == page.resolve()
                         else resolved.name)
                problems.append(
                    f"{page.name}: #{fragment} points into {where}, "
                    "which has no such heading")


def help_images() -> set[pathlib.Path]:
    """The screenshots the web help shows as images.

    The help's own parser decides what is an image, so view syntax in a code
    span or in prose counts for nothing; tools/help_site.py --check holds that
    each one exists.

    Returns:
        The paths of the screenshots, relative to the repository.
    """
    sys.path.insert(0, str(pathlib.Path(__file__).resolve().parent))
    try:
        import help_site
    finally:
        sys.path.pop(0)
    files = help_site.view_files()
    shown: set[pathlib.Path] = set()
    for lang, folder in (("en", IMG), ("de", IMG / "de")):
        for page in sorted((HELP / lang).glob("*.md")):
            if page.name.startswith("_"):
                continue
            parsed = help_site.parse(page, lang, help_site.Problems(), files,
                                     img_root=IMG)
            for view, _ in parsed.views:
                shown.add((folder / files.get(view, f"{view}.png")).resolve())
    return shown


def drawn_images() -> set[pathlib.Path]:
    """The screenshots that other pictures of docs/img are drawn on.

    hardware/carrier/first_servo_pictures.py, bus_sensor_pictures.py,
    menu_pictures.py, supply_setup_pictures.py, first_balance_pictures.py,
    first_linkage_pictures.py, menu_first_pictures.py and
    servo_pages_pictures.py name each without its suffix, and draw numbers
    and arrows over it; a page shows the result, which counts as shown by the
    page alone.

    Returns:
        The paths of the screenshots, both languages; empty without the files.
    """
    scripts = [HARDWARE / "carrier" / f"{name}_pictures.py"
               for name in ("first_servo", "bus_sensor", "menu",
                            "supply_setup", "first_balance", "first_linkage",
                            "menu_first", "servo_pages")]
    names = [name for script in scripts if script.is_file()
             for name in re.findall(r'"([a-z][a-z0-9-]*)"', read(script))]
    return {(folder / f"{name}.png").resolve()
            for name in names for folder in (IMG, IMG / "de")
            if not name.startswith(("first-", "menu-"))}


def check_links(problems: list[str]) -> None:
    """Every relative link and image reference resolves to a real file."""
    referenced: set[pathlib.Path] = set()
    for page in walked_pages():
        base = page.parent
        for target in LINK_RE.findall(read(page)):
            if "://" in target or target.startswith("mailto:"):
                continue
            resolved = (base / target).resolve()
            if not resolved.exists():
                problems.append(f"{page.name}: link to {target} goes nowhere")
            elif resolved.suffix.lower() == ".png":
                referenced.add(resolved)

    referenced |= help_images() | drawn_images()

    # docs/img/de holds the same screens in German, for the German pages.
    for image in sorted(IMG.rglob("*.png")):
        if image.resolve() not in referenced:
            problems.append(
                f"docs/img/{image.relative_to(IMG)} is committed but no page "
                "shows it")


def check_translations(problems: list[str]) -> None:
    """Every page exists in both languages, and each says so at the top."""
    for page in english_pages():
        if page.name == "_Sidebar.md":
            continue
        german = DOCS / (page.stem + DE_SUFFIX)
        if not german.exists():
            problems.append(f"{page.name} has no {german.name}")
            continue
        # The switch is the only way across, so a page without one is a page
        # the other language cannot be reached from.
        if f"]({german.name})" not in read(page):
            problems.append(f"{page.name} does not link {german.name}")
        if f"]({page.name})" not in read(german):
            problems.append(f"{german.name} does not link {page.name}")

    for page in pages():
        if not page.name.endswith(DE_SUFFIX):
            continue
        english = DOCS / (page.name[:-len(DE_SUFFIX)] + ".md")
        if not english.exists():
            problems.append(f"{page.name} translates {english.name}, "
                            "which does not exist")

    # The README pair follows the same rule as a wiki page.
    english, german = REPO / "README.md", REPO / "README-de.md"
    if not german.exists():
        problems.append(f"{english.name} has no {german.name}")
    else:
        if f"]({german.name})" not in read(english):
            problems.append(f"{english.name} does not link {german.name}")
        if f"]({english.name})" not in read(german):
            problems.append(f"{german.name} does not link {english.name}")


def check_sidebar(problems: list[str]) -> None:
    """The sidebar is the wiki's only navigation, so it has to be complete."""
    sidebar = read(DOCS / "_Sidebar.md")
    linked = {t for t in LINK_RE.findall(sidebar) if t.endswith(".md")}
    for page in pages():
        if page.name in SIDEBAR_EXEMPT:
            continue
        if page.name not in linked:
            problems.append(f"_Sidebar.md does not link {page.name}")


def check_home(problems: list[str]) -> None:
    """Home.md and Home-de.md each link every page of their language."""
    for name, german in (("Home.md", False), ("Home-de.md", True)):
        linked = {t.split("#")[0] for t in LINK_RE.findall(read(DOCS / name))}
        for page in pages():
            if (page.name in SIDEBAR_EXEMPT
                    or page.name.endswith(DE_SUFFIX) != german):
                continue
            if page.name not in linked:
                problems.append(f"{name} does not link {page.name}")


def suite_list(text: str) -> str:
    """What stands between `foreach(suite` and its `)`; exits without one."""
    m = re.search(r"foreach\s*\(\s*suite([^)]*)\)", text)
    if not m:
        sys.exit("could not find the `foreach(suite ...)` list in "
                 "test/host/CMakeLists.txt")
    return m.group(1)


def suites() -> list[str]:
    """The suite names test/host/CMakeLists.txt actually builds."""
    text = read(REPO / "test" / "host" / "CMakeLists.txt")
    # Suites added one line each after the list: rcbench_suite(<name>).
    singles = re.findall(r"^rcbench_suite\s*\(\s*(\w+)\s*\)", text,
                         re.MULTILINE)
    return suite_list(text).split() + singles


def floor(problems: list[str], page: str, text: str, pattern: str,
          real: int, what: str) -> None:
    """Holds a "more than N" of a page to the tree.

    A count that grows with every change is a floor in the pages, so two
    branches do not write the same line; --figures prints the count.

    Args:
        problems: Gets one line per finding.
        page: The page's name.
        text: Its text.
        pattern: The sentence, N as its one group; a space is any gap.
        real: The count in the tree.
        what: What is counted, for the message.
    """
    found = re.findall(pattern.replace(" ", r"\s+"), text)
    if not found:
        problems.append(f"{page}: no sentence matches /{pattern}/")
    for said in found:
        if real <= int(re.sub(r"[,.]", "", said)):
            problems.append(f"{page}: says more than {said} {what}; the "
                            f"tree has {real}")


# The pages that name suites of the host tests outside docs/.
SUITE_PAGES = ("STATUS.md", "test/host/README.md", "testbench/OPEN.md",
               "shared/rsn9/README.md", "firmware/rpbb/README.md")

# STATUS.md tells a reader what works and under which condition.  What a test
# asserts stands in the test's file, a figure still to be measured in
# testbench/OPEN.md.
STATUS_WORDS = 4000


def check_status_size(problems: list[str], limit: int = STATUS_WORDS) -> None:
    """STATUS.md stays a page a person reads to the end.

    Args:
        problems: Gets a line when the page is over the limit.
        limit: The most words, table bars left out.
    """
    words = len(read(REPO / "STATUS.md").replace("|", " ").split())
    if words > limit:
        problems.append(
            f"STATUS.md: {words} words, the limit is {limit}; what a test "
            "asserts goes into the test's @brief, a figure not measured yet "
            "into testbench/OPEN.md")


def check_suites(problems: list[str]) -> None:
    """The pages name no binary that is not built, and their counts hold.

    The list of the binaries is test/host/CMakeLists.txt, one name a line
    and sorted, so two branches that add a suite each merge.
    """
    names = suites()
    built = set(names)
    for doc in SUITE_PAGES:
        text = read(REPO / doc) if (REPO / doc).exists() else ""
        for ghost in sorted(set(re.findall(r"`test_(\w+)`", text)) - built):
            problems.append(f"{doc}: names test_{ghost}, which CMake does "
                            "not build")
        # A "<N> `test_<prefix>_*` binaries" is a count of the binaries with
        # that prefix.
        for word, prefix in re.findall(r"(\w+) `test_(\w+?)_\*` binaries",
                                       text):
            have = sum(1 for n in built if n.startswith(prefix + "_"))
            if as_number(word) != have:
                problems.append(f"{doc}: says {word} test_{prefix}_* "
                                f"binaries; CMake builds {have}")
    for twice in sorted({n for n in names if names.count(n) > 1}):
        problems.append(f"test/host/CMakeLists.txt: names {twice} twice")
    listed = suite_list(read(REPO / "test" / "host" / "CMakeLists.txt"))
    lines = [line.strip() for line in listed.split("\n") if line.strip()]
    if lines != sorted(lines) or any(" " in line for line in lines):
        problems.append("test/host/CMakeLists.txt: the list of "
                        "foreach(suite ...) is not one name a line, sorted")

    floor(problems, "STATUS.md", read(REPO / "STATUS.md"),
          r"more than ([\d,]+) binaries", len(built), "binaries")


# Not implemented: a check that every settings row shown on screen reaches
# code.

# Every word the interface shows in the operator's language, with its
# English and German (docs/Language.md).
TEXT_DEF = REPO / "shared" / "text" / "include" / "ui_text.def"

# Option lists that are no menu prose enumerates.  The current monitors'
# I2C addresses (ina228_addr, 0x40 to 0x4F; old_addr, 0x40 to 0x43) are
# numbers offered one by one: prose names the address it means.  The kept
# INA3221 of 0.21 (old_addr, old_ch) is on no screen.  What a SENSORS
# channel watches (watch) is the outputs' and ports' own names, which prose
# names one at a time.  Keyboard see-through's OFF, 25% and 50% (kb_see)
# are a word and two numbers prose uses for much else.  Browser writes'
# OPEN, ACCESS CODE, HOLD and OFF (web_writes) are words every screen's
# prose uses for its own buttons and states.  The IMU's AXIS (imu_axis: X,
# Y, Z) and SIGN (imu_sign: +, -) are single characters any page holds,
# and its RATE (imu_rate, 10Hz to 200Hz) frequencies prose gives for much
# else.  The PD mini's baud rates (pdmini_baud) are numbers prose names one
# at a time, and their AUTO is also RUDDER's AUTO.  The Dial's steps
# (dial_thr: 0.5% to 5%; dial_srv: 0.5° to 5°) are percentages and angles
# prose gives for much else.  The angle sources (angle_source: AS5600, IMU,
# NODE) are the names of the parts themselves, which prose names together
# wherever it compares the AS5600 with the IMU, its gaps, its counts or its
# resolution; the pages that list ANGLE SOURCE's choices name all three.
# SERVO TESTER (servo_target) lists NODE S1 to NODE S9 only while SERVO
# NODE is ON: prose on the local choice names OUTPUTS and PORT 1 to 4, and
# the node's nine are named as a range where the list shows them.  INA228
# SOURCE (i228_src: WIRED, NODE, SERVO NODE) holds NODE inside SERVO NODE,
# the servo node's name on every page that mentions it; the pages that list
# INA228 SOURCE's choices name all three.
NOT_MENUS = {"ina228_addr", "old_addr", "old_ch", "watch", "kb_see",
             "web_writes", "imu_axis", "imu_sign", "imu_rate", "pdmini_baud",
             "dial_thr", "dial_srv", "angle_source", "servo_target",
             "i228_src"}


def option_lists() -> dict[str, list[str]]:
    """Collects the option lists prose may enumerate.

    Returns:
        The English options of every list of the text table with more than
        one option, by "ui_text.def:<name>", those in NOT_MENUS left out.
    """
    lists: dict[str, list[str]] = {}
    for text in textdb.read_table(TEXT_DEF):
        if text.group and text.group not in NOT_MENUS:
            lists.setdefault(f"{TEXT_DEF.name}:{text.group}",
                             []).append(text.en)
    return {name: en for name, en in lists.items() if len(en) > 1}


# The sentence on each Language page that says how much a new language
# translates: the entries with an ID and the options.
TEXT_COUNTS = (
    ("Language.md", r"more than ([\d,]+) entries with an ID",
     r"more than (\d+) options"),
    ("Language-de.md", r"mehr als ([\d.]+) Einträge mit ID",
     r"mehr als (\d+) Optionen"),
)


def text_counts() -> tuple[int, int, int]:
    """The entries with an ID, the options, and the empty English of both."""
    entries = table_entries()
    options = [t for t in textdb.read_table(TEXT_DEF) if t.group]
    empty = sum(1 for _, _, en, _ in entries if en == "")
    return (len(entries), len(options),
            empty + sum(1 for t in options if t.en == ""))


def check_text_counts(problems: list[str]) -> None:
    """Holds the Language pages' floors to the text table.

    Args:
        problems: Gets one line per finding.
    """
    entries, options, empty = text_counts()
    for page, *patterns in TEXT_COUNTS:
        text = read(DOCS / page)
        for pattern, real, what in zip(patterns, (entries, options),
                                       ("entries", "options"), strict=True):
            floor(problems, page, text, pattern, real, what)
    if not empty:
        problems.append("Language.md and Language-de.md say that some "
                        "English is empty; the table has none")


def check_option_lists(problems: list[str]) -> None:
    """A doc that enumerates a menu enumerates all of it.

    A paragraph that names two or more members of an option list and not the
    rest is treated as an incomplete enumeration.
    """
    lists = option_lists()
    for page in linked_pages():
        # Paragraphs, not lines: prose wraps, and a list that happens to break
        # across two lines counts as one enumeration.
        line_no = 1
        for para in re.split(r"\n\s*\n", read(page)):
            at = line_no
            line_no += para.count("\n") + 2
            for name, members in lists.items():
                present = [m for m in members if m in para]
                if len(present) < 2 or len(present) == len(members):
                    continue
                missing = [m for m in members if m not in para]
                problems.append(
                    f"{page.name}:{at}: names {len(present)} of the "
                    f"{len(members)} {name} options; missing "
                    f"{', '.join(missing)}")


UI_DIR = REPO / "shared" / "ui"

# Quotes on a German page that stay English although the screen translates
# the same word: values of the servo test's CSV, which is English in every
# language, values of an ESC profile's fields, the register names of a
# link page, and the words of the IOmcu's console.
ENGLISH_QUOTES = {
    # SAFE as a value of the CSV column `event`, English in every language.
    ("help/content/de/logs.md", "SAFE"),
    ("Screens-bench-de.md", "SAFE"),
    # The servo node's own screen, whose buttons the page names in English.
    ("Nodes-servo-de.md", "RAIL OFF"),
    ("Nodes-servo-de.md", "PORT OFF"),
    ("Nodes-servo-de.md", "ENGLISH"),
    # The STREAM frame's fields and the console's `srv` line, named as the
    # wire names them.
    ("Nodes-servo-de.md", "LINKED"),
    ("Nodes-servo-de.md", "PANEL LOST"),
    ("Nodes-servo-de.md", "ARM WAIT"),
    ("Nodes-servo-de.md", "ARM WRITE"),
    ("Nodes-servo-de.md", "SAFE"),
    ("Nodes-servo-de.md", "ARMED"),
    ("Nodes-de.md", "LINKED"),
    ("Nodes-de.md", "PANEL LOST"),
    ("Nodes-de.md", "ARM WAIT"),
    ("Nodes-de.md", "ARM WRITE"),
    ("Nodes-de.md", "SAFE"),
    ("Nodes-de.md", "ARMED"),
    # A code of the web pages' answer, named as it stands in the JSON.
    ("Screens-setup-de.md", "ARMED"),
    # The refusal ARMED of a page's RESULT register.
    ("Link-de.md", "ARMED"),
    ("LinkEsc-de.md", "ARMED"),
    ("LinkHitec-de.md", "ARMED"),
    ("LinkYge-de.md", "ARMED"),
    # Registers of the link pages, which SERVO NODE shows in German.
    ("Link-de.md", "SOURCE"),
    ("Link-de.md", "MISSED"),
    ("Link-de.md", "STATE"),
    ("LinkEsc-de.md", "STATE"),
    ("LinkHitec-de.md", "STATE"),
    ("LinkKST-de.md", "STATE"),
    ("LinkRx-de.md", "STATE"),
    ("LinkYge-de.md", "STATE"),
    ("Link-de.md", "TARGET"),
    # The state of an ESC wire message, PROG_MSG_LEFT.
    ("EscWire-de.md", "LEFT"),
    # The RX_PASS page's registers and states, named as the wire names them.
    ("LinkRx-de.md", "CHANNELS"),
    ("LinkRx-de.md", "OFF"),
    ("LinkRx-de.md", "WAIT"),
    ("LinkRx-de.md", "HOLD"),
    # The value of a source setting (ANGLE SOURCE, INA228 SOURCE), whose
    # column is English; the touch nodes' tile NODE reads MODUL.
    ("Screens-bench-de.md", "NODE"),
    ("Screens-setup-de.md", "NODE"),
    ("Servo-de.md", "NODE"),
    # The flags of the RX_FRAME page.
    ("LinkRx-de.md", "ON"),
    ("LinkRx-de.md", "LINK"),
    ("LinkKST-de.md", "TARGET"),
    ("DShot-de.md", "TARGET"),
    ("Servo-de.md", "STEP"),
    ("Servo-de.md", "SET"),
    ("Servo-de.md", "SETTLE"),
    ("Servo-de.md", "IDLE"),
    ("Servo-de.md", "MOVE"),
    ("Servo-de.md", "MODEL"),
    ("Servo-de.md", "OFF"),
    ("Servo-de.md", "HOLD"),
    # The info cell's meter, written in English (log_info.h).
    ("Screens-bench-de.md", "MODEL"),
    # The event cell's words and sites, written in English (log_event.h).
    ("Screens-bench-de.md", "OFF"),
    ("Screens-bench-de.md", "END"),
    ("Screens-bench-de.md", "CARD"),
    ("Screens-bench-de.md", "SUPPLY"),
    ("Screens-bench-de.md", "DIAL"),
    ("Screens-bench-de.md", "LINK"),
    ("help/content/de/logs.md", "OFF"),
    ("help/content/de/logs.md", "END"),
    ("help/content/de/logs.md", "CARD"),
    # LIMITnnn.CSV's and RUDDRnnn.CSV's cells, written in English.
    ("Servo-de.md", "LOW"),
    ("Servo-de.md", "HIGH"),
    ("Servo-de.md", "FREE"),
    ("Servo-de.md", "BOUND"),
    ("Servo-de.md", "within"),
    ("Servo-de.md", "VERIFY"),
    ("Servo-de.md", "SEARCH"),
    # RUDDRnnn.CSV's column name in the table of LOGS' presets.
    ("Screens-bench-de.md", "within"),
    # SETTINGS.TXT's switches, the file API's words and the console's lines,
    # written in English.
    ("Screens-setup-de.md", "ON"),
    ("Screens-setup-de.md", "OFF"),
    ("Screens-setup-de.md", "open"),
    ("Screens-setup-de.md", "OPEN"),
    ("Screens-setup-de.md", "HOLD"),
    ("Screens-setup-de.md", "FOLDER"),
    ("Screens-setup-de.md", "RUN"),
    ("Screens-setup-de.md", "REPORT"),
    ("Screens-setup-de.md", "OTHER"),
    ("Screens-setup-de.md", "FREE"),
    ("Screens-setup-de.md", "FIXED"),
    ("Screens-setup-de.md", "LOCKED"),
    ("Screens-setup-de.md", "no card"),
    ("Screens-setup-de.md", "none"),
    ("Screens-setup-de.md", "unreadable"),
    # OUTPUTS' tag of an S.BUS copy, the same in both languages.
    ("Screens-setup-de.md", "COPY"),
    ("EscProfiles-de.md", "none"),
    ("Bringup-de.md", "none"),
    # Protocol state LINK_ESC_OPEN, not the translated OPEN file control.
    ("EscWire-de.md", "OPEN"),
    ("StickProgramming-de.md", "none"),
    # The servo node's console line.
    ("Nodes-de.md", "none"),
    ("Nodes-de.md", "refused"),
    ("LinkHitec-de.md", "RESULT"),
    ("LinkHitec-de.md", "SUPPLY"),
    ("LinkHitec-de.md", "RANGE"),
    ("LinkHitec-de.md", "STOPPED"),
    ("LinkEsc-de.md", "CLIPPED"),
    ("LinkEsc-de.md", "FREE"),
    ("LinkEsc-de.md", "OPEN"),
    ("LinkEsc-de.md", "POWER"),
    ("LinkEsc-de.md", "PROTOCOL"),
    ("LinkEsc-de.md", "RANGE"),
    ("LinkEsc-de.md", "READY"),
    ("LinkEsc-de.md", "RESULT"),
    ("LinkEsc-de.md", "RUN"),
    ("LinkEsc-de.md", "STOPPED"),
    ("LinkEsc-de.md", "SUPPLY"),
    ("LinkEsc-de.md", "TARGET"),
    ("LinkEsc-de.md", "TIMEOUT"),
    ("LinkEsc-de.md", "WRITING"),
    ("LinkYge-de.md", "ABORTED"),
    ("LinkYge-de.md", "FREE"),
    ("LinkYge-de.md", "OPEN"),
    ("LinkYge-de.md", "POWER"),
    ("LinkYge-de.md", "RANGE"),
    ("LinkYge-de.md", "READY"),
    ("LinkYge-de.md", "RESULT"),
    ("LinkYge-de.md", "RUN"),
    ("LinkYge-de.md", "STOPPED"),
    ("LinkYge-de.md", "SUPPLY"),
    ("LinkYge-de.md", "TARGET"),
    ("LinkYge-de.md", "TIMEOUT"),
    ("LinkYge-de.md", "TYPE"),
    ("LinkYge-de.md", "WRITING"),
    ("LinkRx-de.md", "FREE"),
    ("LinkRx-de.md", "RESULT"),
    ("LinkRx-de.md", "RUN"),
    ("LinkRx-de.md", "STOPPED"),
    ("LinkRx-de.md", "TARGET"),
    ("LinkTelemetry-de.md", "CURR"),
    ("LinkTelemetry-de.md", "FOUND"),
    ("LinkTelemetry-de.md", "IDLE"),
    ("LinkTelemetry-de.md", "RESULT"),
    ("LinkTelemetry-de.md", "STATE"),
    ("LinkTelemetry-de.md", "STOPPED"),
    ("LinkTelemetry-de.md", "TARGET"),
    ("LinkTelemetry-de.md", "VOLT"),
    ("OpenYGE-de.md", "READY"),
    ("LinkSensors-de.md", "WATCH"),
    ("BenchConsole-de.md", "none"),
    ("Bringup-de.md", "UNKNOWN"),
}

# One printf conversion, and what each kind prints: a number, a character,
# or any text.
CONVERSION = re.compile(
    r"%[-+ #0]*(?:\d+|\*)?(?:\.(?:\d+|\*))?(?:hh|h|ll|l|z)?([diouxXfeEgGcs])")
PRINTS = {"c": ".", "s": ".+?"}
NUMBER = r"[-+]?[0-9A-Fa-f][0-9A-Fa-f.,]*"

# A format is matched against a quote only when its words say something:
# "%ums" would match any number of milliseconds a page mentions.
MIN_FORMAT_LETTERS = 4


def table_entries() -> list[tuple[str, str, str, str | None]]:
    """Reads every entry of the text table that has an ID.

    Returns:
        (macro, ID, English, German) per entry, German None for NULL.
    """
    return [(t.macro, t.key, t.en, t.de)
            for t in textdb.read_table(TEXT_DEF) if not t.group]


def screen_words(lang: str) -> dict[str, str]:
    """Gives the screens' strings in one language.

    Args:
        lang: "en" or "de".

    Returns:
        The string of every UI_TEXT entry by ID, the English where the
        German is NULL.
    """
    return {ident: (de if lang == "de" and de is not None else en)
            for macro, ident, en, de in table_entries()
            if macro == "UI_TEXT"}


def string_pairs() -> list[tuple[str, str]]:
    """Pairs every translated word with its English.

    The interface strings, setting labels, help lines, options, categories
    and servo test words the table translates; not the Wi-Fi page's, which
    no wiki page quotes.  Runs of spaces are one space on both sides, as in a
    quote.

    Returns:
        (English, German) for every entry whose German differs from its
        English and whose English has two characters or more.
    """
    pairs = [(en, de) for macro, _, en, de in table_entries()
             if de is not None and macro != "UI_WEB_TEXT"]
    pairs += [(t.en, t.de) for t in textdb.read_table(TEXT_DEF)
              if t.group and t.de is not None]

    # A quote's spaces are collapsed (quoted_spans), so both sides are too:
    # a column padded with two spaces is quoted with one.
    flat = [(" ".join(e.split()), " ".join(d.split())) for e, d in pairs]
    return [(e, d) for e, d in flat if len(e) >= 2 and e != d]


def format_pattern(fmt: str) -> re.Pattern[str] | None:
    """A format as a pattern a quote of its output matches.

    None for a literal or a format with too few words of its own.

    Returns:
        The compiled pattern; None for a literal or a format with too few words
        of its own.
    """
    pieces = CONVERSION.split(fmt.replace("%%", "\0"))
    if len(pieces) == 1:
        return None
    literal = "".join(pieces[0::2])
    if sum(ch.isalpha() for ch in literal) < MIN_FORMAT_LETTERS:
        return None
    body = ""
    for n, piece in enumerate(pieces):
        if n % 2:
            body += PRINTS.get(piece, NUMBER)
        else:
            body += re.escape(piece).replace("\0", "%")
    return re.compile(body)


def quoted_spans(page: pathlib.Path):
    """(line, quote) for every backtick quote outside a code block.

    (line, quote) for every backtick quote outside a code block, a quote
    wrapped over two lines joined with one space, and whether it follows
    "Konsole: ".

    Yields:
        The line number of each quote, the quote with its line breaks
        collapsed, and whether it follows "Konsole: ".
    """
    # A span in double backticks holds a backtick of its own: neither is the
    # start or the end of a quote.
    text = re.sub(r"```.*?```|``[^`].*?``",
                  lambda m: "\n" * m.group().count("\n"),
                  read(page), flags=re.S)
    for m in re.finditer(r"`([^`]+)`", text):
        if "\n\n" in m.group(1):
            continue
        line = text.count("\n", 0, m.start()) + 1
        quote = " ".join(m.group(1).split())
        console = text[:m.start()].endswith("Konsole: ")
        yield line, quote, console


def german_pages() -> list[tuple[pathlib.Path, str]]:
    """List the German pages whose quotes are held to the screen's German.

    Returns:
        (page, the name a problem and ENGLISH_QUOTES call it by): the
        `-de.md` pages of docs/ and README-de.md by file name, the pages of
        the web help under help/content/de by their path in the repository.
    """
    found = [(page, page.name) for page in pages() + [REPO / "README-de.md"]
             if page.name.endswith(DE_SUFFIX)]
    help_de = REPO / "help" / "content" / "de"
    found += [(page, page.relative_to(REPO).as_posix())
              for page in sorted(help_de.glob("*.md"))]
    return found


def check_quoted_labels(problems: list[str]) -> None:
    """A German page quotes the German of a translated interface string.

    Covers the interface strings, the settings' labels, help, options and
    categories, and the servo test's words; a format matches any quote of
    its output.  A quote that is a whole German text of the screen passes
    even where it begins with the English name of a label.  Only backtick
    quotes are held to it: prose also names
    protocol pages, supply commands and board markings that share a word
    with a label.  A quote right after "Konsole: " is the console's, which
    stays English.  The pages are german_pages(): docs/, README-de.md and
    the German web help.
    """
    literal: dict[str, str] = {}
    formats: list[tuple[re.Pattern[str], re.Pattern[str] | None, str]] = []
    whole: set[str] = set()
    for english, german in string_pairs():
        whole.add(german)
        pattern = format_pattern(english)
        if pattern is not None:
            formats.append((pattern, format_pattern(german), german))
        elif CONVERSION.search(english) is None:
            literal.setdefault(english, german)
    for page, name in german_pages():
        for no, quote, console in quoted_spans(page):
            if console or (name, quote) in ENGLISH_QUOTES or quote in whole:
                continue
            shown = literal.get(quote)
            if shown is None:
                for pattern, german, text in formats:
                    if pattern.fullmatch(quote) and not (
                            german is not None and german.fullmatch(quote)):
                        shown = text
                        break
            if shown is not None:
                problems.append(
                    f"{name}:{no}: quotes `{quote}`, which the screen "
                    f"shows as `{shown}`")


# The two directories three build systems read: the project's own pure-C
# modules, and the protocol modules that are also built outside this
# repository (CONTRIBUTING.md, "Where code goes").
MODULE_ROOTS = ("shared", "protocols")
# Folders of data beside the modules: no build compiles them, so the compile
# tables leave them out; Building.md's tree still lists them.
DATA_DIRS = ("protocols/printers",)


def module_dirs() -> dict[str, pathlib.Path]:
    """Module name -> its directory, over MODULE_ROOTS.

    The three builds name a module by its last path element, so a name is in
    one root.  DATA_DIRS are no modules.

    Returns:
        The directory of each module, by its name.
    """
    found: dict[str, pathlib.Path] = {}
    for root in MODULE_ROOTS:
        base = REPO / root
        if not base.is_dir():
            continue
        for p in sorted(base.iterdir()):
            if p.is_dir() and f"{root}/{p.name}" not in DATA_DIRS:
                found.setdefault(p.name, p)
    return found


def check_shared_modules(problems: list[str]) -> None:
    """The tree of Building.md and of Building-de.md lists every module once.

    Each lists every module under shared/ and protocols/, and no module name
    is in both.

    They are the directories three build systems read, so an undocumented
    module is one a build can miss.
    """
    trees = {name: read(DOCS / name)
             for name in ("Building.md", "Building-de.md")}
    seen: dict[str, str] = {}
    for root in MODULE_ROOTS:
        base = REPO / root
        if not base.is_dir():
            continue
        for module in sorted(p.name for p in base.iterdir() if p.is_dir()):
            if module in seen:
                problems.append(f"{root}/{module}/ and {seen[module]}/"
                                f"{module}/ share a name; the builds name a "
                                "module by its folder")
            seen.setdefault(module, root)
            problems += [f"{name}: the tree omits {root}/{module}/"
                         for name, text in trees.items()
                         if not re.search(rf"^\s+{re.escape(module)}/", text,
                                          re.M)]


# --- the compile table -------------------------------------------------------

# The host suite spells the path "${SHARED}/gfx" or "${PROTOCOLS}/ppm", the
# IOmcu ".../../shared/link": the last path element is the module
# either way.
MODULE_DIR_RE = re.compile(r'add_subdirectory\(\s*"[^"]*?/(\w+)"')
# A REQUIRES list runs to the closing parenthesis, over several lines.
REQUIRES_RE = re.compile(r"REQUIRES\s+([^)]+)")
TABLE_ROW_RE = re.compile(
    r"^\|\s*((?:`\w+`\s*(?:·\s*)?)+)\|([^|]*)\|([^|]*)\|([^|]*)\|\s*$", re.M)


def shared_modules() -> list[str]:
    """Every module under shared/ and protocols/, by name."""
    return sorted(module_dirs())


def modules_built_by(cmake: pathlib.Path) -> set[str]:
    """The shared modules that the CMake file @p cmake builds."""
    return set(MODULE_DIR_RE.findall(read(cmake))) & set(shared_modules())


def panel_modules() -> set[str]:
    """The modules the panel compiles.

    main's REQUIRES, closed over each module's own REQUIRES.

    Returns:
        The names of the modules, REQUIRES followed to the end.
    """
    dirs = module_dirs()
    shared = set(dirs)
    wanted = set()
    text = read(REPO / "firmware" / "panel" / "main" / "CMakeLists.txt")
    for req in REQUIRES_RE.findall(text):
        wanted |= set(req.split()) & shared
    frontier = list(wanted)
    while frontier:
        mod = frontier.pop()
        for req in REQUIRES_RE.findall(read(dirs[mod] / "CMakeLists.txt")):
            for dep in set(req.split()) & shared:
                if dep not in wanted:
                    wanted.add(dep)
                    frontier.append(dep)
    return wanted


def compile_table(text: str) -> dict[str, tuple[bool, bool, bool]]:
    """The `Module | panel | iomcu | host` rows a page carries."""
    out = {}
    for mods, panel, iomcu, host in TABLE_ROW_RE.findall(text):
        for mod in re.findall(r"`(\w+)`", mods):
            out[mod] = tuple(cell.strip() in ("yes", "ja")
                             for cell in (panel, iomcu, host))
    return out


def check_compile_table(problems: list[str]) -> None:
    """The `Who compiles what` table matches the three build files.

    docs/Building.md and docs/Building-de.md carry it.

    Derived from firmware/panel/main/CMakeLists.txt (REQUIRES, closed over
    each module's REQUIRES), firmware/iomcu/CMakeLists.txt and
    test/host/CMakeLists.txt (add_subdirectory), not copied from the page.
    """
    truth = {}
    panel = panel_modules()
    iomcu = modules_built_by(REPO / "firmware" / "iomcu" / "CMakeLists.txt")
    host = modules_built_by(REPO / "test" / "host" / "CMakeLists.txt")
    for mod in shared_modules():
        truth[mod] = (mod in panel, mod in iomcu, mod in host)

    for doc in (DOCS / "Building.md", DOCS / "Building-de.md"):
        table = compile_table(read(doc))
        if not table:
            problems.append(f"{doc.name}: no `Module | panel | iomcu | host` "
                            "table found")
            continue
        for mod, want in truth.items():
            have = table.get(mod)
            if have is None:
                problems.append(f"{doc.name}: the compile table omits "
                                f"`{mod}`")
            elif have != want:
                cols = ("panel", "iomcu", "host")
                said = ", ".join(c for c, v in zip(cols, have, strict=True)
                                 if v) or "none"
                real = ", ".join(c for c, v in zip(cols, want, strict=True)
                                 if v) or "none"
                problems.append(f"{doc.name}: says `{mod}` is compiled by "
                                f"{said}; the build files say {real}")
        for mod in table:
            if mod not in truth:
                problems.append(f"{doc.name}: the compile table names "
                                f"`{mod}`, which is not under shared/ "
                                "or protocols/")


def check_screenshot_count(problems: list[str]) -> None:
    """STATUS.md's floor of the committed screenshots, and its two languages.

    Each view has one in docs/img and one in docs/img/de.
    """
    floor(problems, "STATUS.md", read(REPO / "STATUS.md"),
          r"more than ([\d,]+) committed screenshots",
          len(list(IMG.rglob("*.png"))), "committed screenshots")
    en = {path.name for path in IMG.glob("*.png")}
    de = {path.name for path in (IMG / "de").glob("*.png")}
    for name in sorted(en - de):
        problems.append(f"docs/img/de: no German {name}")
    for name in sorted(de - en):
        problems.append(f"docs/img: no English {name}")

    # And the views the fit check draws, in the language page: render_ui's
    # SCREENS and FIT_ONLY tables, one view per entry.
    views = render_ui_views()
    for name, pattern in (
            ("Language.md", r"draws more than ([\d,]+) views"),
            ("Language-de.md", r"zeichnet mehr als ([\d.]+) Ansichten")):
        floor(problems, name, read(DOCS / name), pattern, views, "views")


def render_ui_views() -> int:
    """How many views tools/render_ui.py --fit draws.

    The SCREENS table and the FIT_ONLY table (which has no committed images)
    are filled in part by code, not by literal keys: FIT_ONLY gains one view
    per cat pose with update().  The module is run to build them, so the
    count is the panel's: the views --fit takes from its two tables.
    Returns -1 when the module has no SCREENS table.

    Returns:
        The number of views; -1 when the tool has no SCREENS table.
    """
    import importlib.util
    tools = REPO / "tools"
    sys.path.insert(0, str(tools))
    try:
        spec = importlib.util.spec_from_file_location(
            "_render_ui_for_count", tools / "render_ui.py")
        module = importlib.util.module_from_spec(spec)
        spec.loader.exec_module(module)
    finally:
        sys.path.pop(0)
    screens = getattr(module, "SCREENS", None)
    if screens is None:
        return -1
    return len({**screens, **getattr(module, "FIT_ONLY", {})})


VERSION_H = REPO / "shared" / "link" / "include" / "rcbench_version.h"


def header_version(text: str) -> tuple[str | None, str]:
    """The version rcbench_version.h defines, as text.

    Args:
        text: the header.

    Returns:
        (MAJOR.MINOR.PATCH, or MAJOR.MINOR.PATCH-rcN when RCBENCH_VERSION_RC
        is N > 0; the define that is missing, or "" when none is).
    """
    got = {}
    for part in ("MAJOR", "MINOR", "PATCH", "RC"):
        m = re.search(rf"^#define RCBENCH_VERSION_{part}\s+(\d+)$", text,
                      re.MULTILINE)
        if m is None:
            return None, f"RCBENCH_VERSION_{part}"
        got[part] = int(m.group(1))
    base = "%d.%d.%d" % (got["MAJOR"], got["MINOR"], got["PATCH"])
    return (base + (f"-rc{got['RC']}" if got["RC"] else "")), ""


def changelog_version(text: str) -> str | None:
    """The newest released version heading of CHANGELOG.md.

    Args:
        text: the changelog.

    Returns:
        "MAJOR.MINOR.PATCH" or "MAJOR.MINOR.PATCH-rcN" of the first
        "## X.Y.Z - " or "## X.Y.Z-rcN - " heading; None without one.
    """
    m = re.search(r"^## (\d+\.\d+\.\d+(?:-rc[1-9]\d{0,2})?) - ", text,
                  re.MULTILINE)
    return None if m is None else m.group(1)


def check_version(problems: list[str]) -> None:
    """The version on the wire is the version in the changelog.

    The IOmcu publishes MAJOR.MINOR.PATCH on its identity page, and every
    image carries the version text, a release candidate's -rcN included, so
    a release cut without moving them ships a board that misreports what it
    is running -- and nobody notices until one is asked in the field.
    """
    text = read(VERSION_H)
    have, missing = header_version(text)
    if have is None:
        problems.append(f"rcbench_version.h has no {missing}")
        return

    want = changelog_version(read(REPO / "CHANGELOG.md"))
    if want is None:
        problems.append("CHANGELOG.md has no released version heading")
        return
    if have != want:
        problems.append(
            "rcbench_version.h says %s; the newest CHANGELOG entry is %s"
            % (have, want))

    # RCBENCH_VERSION_STRING composes its value from the defines, so a
    # wrong number in the comment above it changes nothing and compiles.  It
    # is the one place in that file a reader looks for the version, and it
    # was hand-bumped at every release until one was missed.
    m = re.search(r'^/\*\* (?:@brief )?"(\d+\.\d+\.\d+(?:-rc\d+)?)", for '
                  r'anything that prints it',
                  text, re.MULTILINE)
    if m is None:
        problems.append(
            "rcbench_version.h has no documented RCBENCH_VERSION_STRING")
    elif m.group(1) != have:
        problems.append(
            "rcbench_version.h documents RCBENCH_VERSION_STRING as %s; the "
            "defines make it %s" % (m.group(1), have))

    # The servo test's sample report prints RCBENCH_VERSION_STRING on its
    # Firmware line, so the sample shows what this release writes.
    # Servo.md holds the sample; the German page links to it.
    samples = 0
    for page in sorted(DOCS.glob("Servo*.md")):
        for n, line in enumerate(read(page).splitlines(), 1):
            m = re.match(r"\s*Firmware:\s+rcbench\s+(\S+)", line)
            if m is None:
                continue
            if page.name == "Servo.md":
                samples += 1
            if m.group(1) != have:
                problems.append(
                    "%s:%d: the sample report says rcbench %s; this release "
                    "writes %s" % (page.name, n, m.group(1), have))
    if samples == 0:
        problems.append(
            "Servo.md has no sample report Firmware line to hold to the "
            "version")


STICK_C = REPO / "shared" / "esc" / "esc_stick_read.c"

# The table in each stick programming page that gives every end of a run
# its red light: the page, the header row, and the words for lit and dark.
RED_TABLES = [
    (DOCS / "StickProgramming.md", "| Result | Cause | Red light |",
     "en", {"lit": True, "dark": False}),
    (DOCS / "StickProgramming-de.md", "| Ergebnis | Ursache | Rote Leuchte |",
     "de", {"an": True, "aus": False}),
]


def reason_faults() -> dict[str, bool]:
    """ESC_STICK_R_* suffix -> whether esc_stick_reason_is_fault() lights red.

    Read from the switch's case labels and their returns.

    Returns:
        Each suffix with True when the reason is a fault.
    """
    src = read(STICK_C)
    start = src.index("bool esc_stick_reason_is_fault(")
    body = src[start:src.index("\n}\n", start)]
    faults: dict[str, bool] = {}
    pending: list[str] = []
    for line in body.splitlines():
        m = re.match(r"\s*case ESC_STICK_R_(\w+):", line)
        if m:
            pending.append(m.group(1))
        m = re.search(r"return (true|false);", line)
        if m and pending:
            for name in pending:
                faults[name] = m.group(1) == "true"
            pending = []
    return faults


def check_red_light_tables(problems: list[str]) -> None:
    """Holds the stick pages' table of how a run ends to the code.

    The table says, for every reason, what esc_stick_reason_is_fault() does
    with it, under the words the screen shows in that language: one row per
    reason, DONE dark, nothing else.

    Args:
        problems: Gets one line per finding.
    """
    faults = reason_faults()
    if not faults:
        problems.append(
            "esc_stick_read.c: no esc_stick_reason_is_fault() cases")
        return
    english = screen_words("en")
    german = screen_words("de")
    for page, header, lang, words in RED_TABLES:
        names = english if lang == "en" else german
        want: dict[str, bool] = {names["SP_PH_DONE"]: False}
        for reason, lit in faults.items():
            if reason == "NONE":
                continue
            word = names.get(f"SP_R_{reason}")
            if word is None:
                problems.append(f"{page.name}: ESC_STICK_R_{reason} has no "
                                f"SP_R_{reason} in {lang}")
                continue
            want[word] = lit
        text = read(page)
        if header not in text:
            problems.append(f"{page.name}: no table headed '{header}'")
            continue
        rows = text[text.index(header):].split("\n\n", 1)[0].splitlines()[2:]
        have: dict[str, bool | None] = {}
        for row in rows:
            cells = [c.strip() for c in row.strip().strip("|").split("|")]
            have[cells[0]] = words.get(cells[-1])
        for word, lit in want.items():
            if word not in have:
                problems.append(f"{page.name}: the red light table has no "
                                f"row for {word}")
            elif have[word] is not lit:
                problems.append(f"{page.name}: the red light table says "
                                f"{word} is {'dark' if lit else 'lit'}; "
                                "esc_stick_reason_is_fault() says otherwise")
        for word in have:
            if word not in want:
                problems.append(f"{page.name}: the red light table has a "
                                f"row for {word}, which is no end of a run")


# --- numbers the docs state, held to the constants that set them -------------

DEFINE_RE = re.compile(
    r"^[ \t]*#[ \t]*define[ \t]+(\w+)[ \t]+((?:[^\n\\]|\\\n)+)$", re.M)
C_COMMENT = re.compile(r"/\*.*?\*/|//[^\n]*", re.S)

# Where a constant the docs quote is defined.  Every #define with a value in
# these trees is read; one defined with two different values is ambiguous
# and counts as unknown, so a fact that names it fails.
DEFINE_DIRS = ("shared", "protocols", "firmware")

CI_YML = REPO / ".github" / "workflows" / "ci.yml"


# The project the C6's build copies out of esp_hosted (tools/c6_image.py).
C6_COPY = "firmware/c6/slave"


def own_folders(folder: str, names: list[str]) -> list[str]:
    """The folders of the repository among those a walk finds, sorted.

    Left out are build trees (build, build-san, build-cov) with a toolchain's
    own probe files, and what a build fetches or copies in, which carries its
    own licences: managed_components and C6_COPY.

    Args:
        folder: The folder the walk is in.
        names: The folders in it.

    Returns:
        The names kept, sorted.
    """
    copy = REPO / C6_COPY
    return sorted(name for name in names if not name.startswith("build")
                  and name != "managed_components"
                  and pathlib.Path(folder, name) != copy)


def defines() -> dict[str, str | None]:
    """NAME -> the text of its value, for every #define with one.

    The defines are those under shared/, protocols/ and firmware/; None where
    two definitions disagree.

    Returns:
        The value text of each name; None for a name two definitions disagree
        on.
    """
    import os
    found: dict[str, str | None] = {}
    for base in DEFINE_DIRS:
        for dp, dn, fn in os.walk(REPO / base):
            dn[:] = own_folders(dp, dn)
            for f in sorted(fn):
                if not f.endswith((".c", ".h")):
                    continue
                text = C_COMMENT.sub(" ", read(pathlib.Path(dp) / f))
                for name, value in DEFINE_RE.findall(text):
                    value = " ".join(value.replace("\\\n", " ").split())
                    if not value:
                        continue
                    if name in found and found[name] != value:
                        found[name] = None
                    else:
                        found[name] = value
    return found


C_NUMBER = re.compile(
    r"\b(0[xX][0-9A-Fa-f]+|\d+\.\d*(?:[eE][-+]?\d+)?|\d+)[uUlLfF]*\b")


def constant(name: str, table: dict[str, str | None],
             depth: int = 0) -> float | None:
    """The value of the #define @p name.

    A number, another constant, or arithmetic over both.  None when it is not
    one, or not known.

    Returns:
        The value; None when the name is not defined or its text is no number.
    """
    import ast
    text = table.get(name)
    if text is None or depth > 8:
        return None
    # GPIO_NUM_6 is ESP-IDF's name for pin 6.
    text = re.sub(r"\bGPIO_NUM_(\d+)\b", r"\1", text)
    text = re.sub(r"\(\s*(?:u?int\d+_t|unsigned|int|float)\s*\)", "", text)

    def number(m: re.Match[str]) -> str:
        raw = m.group(1)
        return str(int(raw, 16)) if raw[:2].lower() == "0x" else raw

    text = C_NUMBER.sub(number, text)

    def evaluate(node: ast.AST) -> float | None:
        if isinstance(node, ast.Expression):
            return evaluate(node.body)
        if isinstance(node, ast.Constant) and isinstance(node.value,
                                                         (int, float)):
            return float(node.value)
        if isinstance(node, ast.Name):
            return constant(node.id, table, depth + 1)
        if isinstance(node, ast.UnaryOp) and isinstance(node.op, ast.USub):
            inner = evaluate(node.operand)
            return None if inner is None else -inner
        if isinstance(node, ast.BinOp):
            a, b = evaluate(node.left), evaluate(node.right)
            if a is None or b is None:
                return None
            if isinstance(node.op, ast.Add):
                return a + b
            if isinstance(node.op, ast.Sub):
                return a - b
            if isinstance(node.op, ast.Mult):
                return a * b
            if isinstance(node.op, ast.Div) and b != 0:
                return a / b
        return None

    try:
        return evaluate(ast.parse(text.strip(), mode="eval"))
    except SyntaxError:
        return None


def doc_number(text: str, german: bool) -> float | None:
    """A number as a page writes it.

    15,600 and 0.020 in English, 15.600 and 0,020 in German.  A German
    number of 1 to 3 digits, then groups of 3 after dots, is grouped
    thousands: 1.500 is 1500.

    Returns:
        The number; None when the text is no number.
    """
    text = re.sub(r"[\s  ]", "", text)
    if german and re.fullmatch(r"[1-9]\d{0,2}(?:\.\d{3})+(?:,\d+)?", text):
        text = text.replace(".", "")
    text = text.replace(",", ".") if german else text.replace(",", "")
    try:
        return float(text)
    except ValueError:
        return WORDS_DE.get(text.lower()) if german else as_number(text)


WORDS_DE = {
    "eine": 1, "zwei": 2, "drei": 3, "vier": 4, "fünf": 5, "sechs": 6,
    "sieben": 7, "acht": 8, "neun": 9, "zehn": 10, "elf": 11, "zwölf": 12,
}


def python_constant(tool: str, name: str) -> float | None:
    """A number a tool assigns to a module-level name."""
    m = re.search(rf"^{name}\s*=\s*([0-9.]+)\s*$",
                  read(REPO / "tools" / tool), re.M)
    return float(m.group(1)) if m else None


# One statement a page makes: the page, a pattern over its text with line
# breaks folded to spaces, and what each group has to read.  A value is a
# constant's name, arithmetic over constants, a number, or (name, factor)
# for a constant in another unit.  A pattern that matches nowhere fails: a
# reworded sentence takes its check along.
N = r"(\d[\d,.]*)"
# A register as a console line prints it.
HEX = r"(0x[0-9A-F]{4})"
# How many drivers the enum of outputs.h names, OUT_DRIVER_NONE left out.
DRIVERS = (r"count shared/outputs/include/outputs.h "
           r"^\s*OUT_DRIVER_(?!NONE)\w+(?: = \d+)?,")
# A German number of four digits or more, 32.768: a dot between the groups
# of three.
N_DE = r"(\d{1,3}(?:\.\d{3})*)"
# STOP as drawn, its left edge, and what takes its press (ui_band_stop_area()).
STOP_BOX = ("STOP_W", "UI_BAND_H - 2 * STOP_M", "UI_PANEL_W - STOP_W - STOP_M",
            "STOP_W + STOP_M", "UI_BAND_H - STOP_M",
            "UI_PANEL_W - STOP_W - STOP_M", "UI_PANEL_W - 1",
            "UI_BAND_H - STOP_M - 1")
# The rows of SERVO NODE's tabs as srvn_part_rect() gives them.
NODE_ROWS = ("SN_ROW_P", "SN_PROW_P", "SN_T_ROW_H", "SN_PROW_H")
FACTS = [
    # The link protocol's version.
    ("docs/Link.md", rf"Protocol version {N}\.{N}\.",
     ("LINK_PROTOCOL_MAJOR", "LINK_PROTOCOL_MINOR")),
    ("docs/Link-de.md", rf"Protokollversion {N}\.{N}\.",
     ("LINK_PROTOCOL_MAJOR", "LINK_PROTOCOL_MINOR")),
    ("STATUS.md", rf"Protocol version {N}\.{N}\.",
     ("LINK_PROTOCOL_MAJOR", "LINK_PROTOCOL_MINOR")),
    ("docs/FirstRun.md", rf"The panel's link protocol is {N}\.{N},",
     ("LINK_PROTOCOL_MAJOR", "LINK_PROTOCOL_MINOR")),
    ("docs/FirstRun-de.md", rf"Link-Protokoll des Panels ist {N}\.{N},",
     ("LINK_PROTOCOL_MAJOR", "LINK_PROTOCOL_MINOR")),
    ("docs/BenchConsole.md", rf"reads the protocol version, {N}\.{N}\.",
     ("LINK_PROTOCOL_MAJOR", "LINK_PROTOCOL_MINOR")),
    ("docs/BenchConsole.md", rf"firmware \S+, protocol {N}\.{N}`",
     ("LINK_PROTOCOL_MAJOR", "LINK_PROTOCOL_MINOR")),
    ("docs/BenchConsole.md", rf"page=0x00 off=0 n=2: {HEX} {HEX}",
     ("LINK_PROTOCOL_MAJOR", "LINK_PROTOCOL_MINOR")),
    ("docs/BenchConsole-de.md", rf"liest die Protokollversion, {N}\.{N}\.",
     ("LINK_PROTOCOL_MAJOR", "LINK_PROTOCOL_MINOR")),
    ("docs/BenchConsole-de.md", rf"firmware \S+, protocol {N}\.{N}`",
     ("LINK_PROTOCOL_MAJOR", "LINK_PROTOCOL_MINOR")),
    ("docs/BenchConsole-de.md", rf"page=0x00 off=0 n=2: {HEX} {HEX}",
     ("LINK_PROTOCOL_MAJOR", "LINK_PROTOCOL_MINOR")),
    # The output bank: drivers, DShot's pins and the ports' channels.
    ("docs/DShot.md", r"The IOmcu has (\w+) output drivers:", (DRIVERS,)),
    ("docs/DShot-de.md", r"Der IOmcu hat (\w+) Ausgangstreiber:", (DRIVERS,)),
    ("docs/Link.md", rf"{N} pins, the {N} slots and the {N} ports\.",
     ("OUT_MAX_SLOTS + LINK_PG_PORTS_MAX", "OUT_MAX_SLOTS",
      "LINK_PG_PORTS_MAX")),
    ("docs/Link-de.md", rf"{N} Pins, die {N} Slots und die {N} Ports",
     ("OUT_MAX_SLOTS + LINK_PG_PORTS_MAX", "OUT_MAX_SLOTS",
      "LINK_PG_PORTS_MAX")),
    ("docs/Link.md", rf"the ports' bank channels {N} to {N}:",
     ("PROG_PORT_CHANNEL0", "PROG_PORT_CHANNEL0 + LINK_PG_PORTS_MAX - 1")),
    ("docs/Link-de.md", rf"in die Bank-Kanäle {N} bis {N} der Ports:",
     ("PROG_PORT_CHANNEL0", "PROG_PORT_CHANNEL0 + LINK_PG_PORTS_MAX - 1")),
    # The version of the output store's record.
    ("docs/Link.md", rf"both halves in record version {N},",
     ("OUT_STORE_VERSION",)),
    ("docs/Link-de.md", rf"beide Hälften in Speichersatz-Version {N},",
     ("OUT_STORE_VERSION",)),
    ("docs/Link.md", rf"\(store record version {N},", ("OUT_STORE_VERSION",)),
    ("docs/Link-de.md", rf"\(Speicher-Record Version {N},",
     ("OUT_STORE_VERSION",)),
    # The heartbeat.
    ("docs/Safety.md", rf"\| Panel edge interval \| {N}ms \|",
     ("HEARTBEAT_PERIOD_MS",)),
    ("docs/Safety-de.md", rf"\| Flankenabstand des Panels \| {N}ms \|",
     ("HEARTBEAT_PERIOD_MS",)),
    ("docs/Safety.md", rf"\| Accepted interval \| {N}–{N}ms \|",
     ("HEARTBEAT_MIN_GAP_MS", "HEARTBEAT_MAX_GAP_MS")),
    ("docs/Safety-de.md", rf"\| Akzeptierter Abstand \| {N}–{N}ms \|",
     ("HEARTBEAT_MIN_GAP_MS", "HEARTBEAT_MAX_GAP_MS")),
    ("docs/Safety.md",
     rf"\| Good intervals before the line is trusted \| {N} \| {N}ms",
     ("HEARTBEAT_GOOD_RUN", "HEARTBEAT_GOOD_RUN * HEARTBEAT_PERIOD_MS")),
    ("docs/Safety-de.md",
     rf"\| Gute Abstände, bevor der Leitung vertraut wird \| {N} \| {N}ms",
     ("HEARTBEAT_GOOD_RUN", "HEARTBEAT_GOOD_RUN * HEARTBEAT_PERIOD_MS")),
    ("docs/Safety.md", rf"The panel waits {N}ms, then reads the STATUS",
     ("HEARTBEAT_SETTLE_MS",)),
    ("docs/Safety-de.md", rf"Das Panel wartet {N}ms, liest dann",
     ("HEARTBEAT_SETTLE_MS",)),
    ("docs/Safety.md",
     rf"one interval under {N}ms or over {N}ms, or {N}ms without an edge",
     ("HEARTBEAT_MIN_GAP_MS", "HEARTBEAT_MAX_GAP_MS",
      "HEARTBEAT_MAX_GAP_MS")),
    ("docs/Safety-de.md",
     rf"ein Abstand unter {N}ms oder über {N}ms, oder {N}ms ohne Flanke",
     ("HEARTBEAT_MIN_GAP_MS", "HEARTBEAT_MAX_GAP_MS",
      "HEARTBEAT_MAX_GAP_MS")),
    ("STATUS.md", rf"\({N} to {N}ms between edges",
     ("HEARTBEAT_MIN_GAP_MS", "HEARTBEAT_MAX_GAP_MS")),
    ("STATUS.md", rf"The task runs every {N}ms; the line edges every {N}ms",
     ("CONTROL_PERIOD_MS", "HEARTBEAT_PERIOD_MS")),
    ("docs/Safety.md", rf"runs every {N}ms on the core that does not draw",
     ("CONTROL_PERIOD_MS",)),
    ("docs/Safety-de.md", rf"läuft alle {N}ms auf dem Kern, der nicht",
     ("CONTROL_PERIOD_MS",)),
    # The link's two time limits.
    ("docs/Safety.md", rf"IOmcu silence watchdog, {N}ms",
     ("LINK_DEV_SILENCE_MS",)),
    ("docs/Safety-de.md", rf"Stille-Watchdog des IOmcu, {N}ms",
     ("LINK_DEV_SILENCE_MS",)),
    ("docs/Safety.md", rf"\| Link silence \| {N}ms without a request",
     ("LINK_DEV_SILENCE_MS",)),
    ("docs/Safety-de.md", rf"\| Stille auf dem Link \| {N}ms ohne Anfrage",
     ("LINK_DEV_SILENCE_MS",)),
    ("docs/Link.md", rf"failsafe values after {N}ms without a request",
     ("LINK_DEV_SILENCE_MS",)),
    ("STATUS.md", rf"fails safe after {N}ms of link silence",
     ("LINK_DEV_SILENCE_MS",)),
    ("docs/Safety.md", rf"after the {N}ms exchange timeout",
     ("LINK_HOST_TIMEOUT_MS",)),
    ("docs/Safety-de.md", rf"nach dem Timeout von {N}ms bemerkt",
     ("LINK_HOST_TIMEOUT_MS",)),
    ("STATUS.md", rf"the panel escalates after {N}s\.",
     (("LINK_HOST_TIMEOUT_MS", 0.001),)),
    # The IOmcu's two bounded waits in one pass.
    ("docs/Performance.md",
     rf"A `printf\(\)` to the USB console waits at most {N}us for room in "
     rf"the {N}-byte transmit buffer",
     ("IOMCU_USB_STDOUT_WAIT_US", "IOMCU_USB_TX_BUFFER_BYTES")),
    ("docs/Performance-de.md",
     rf"wartet höchstens {N}us auf Platz im Sendepuffer von {N_DE} Bytes",
     ("IOMCU_USB_STDOUT_WAIT_US", "IOMCU_USB_TX_BUFFER_BYTES")),
    ("docs/Performance.md",
     rf"queued whole in\s+a queue of {N} frames and leaves in batches of up "
     rf"to {N} frames.*?A batch still requested {N}us after",
     ("CAN_TXQ_DEPTH", "CAN_TXQ_BUFFERS", "CAN_TXQ_STUCK_US")),
    ("docs/Performance-de.md",
     rf"Warteschlange von {N}\s+Frames und geht in Stapeln von bis zu {N} "
     rf"Frames hinaus.*?Ein Stapel, der {N}us",
     ("CAN_TXQ_DEPTH", "CAN_TXQ_BUFFERS", "CAN_TXQ_STUCK_US")),
    ("docs/Bringup.md",
     rf"did not fit the {N}-frame transmit queue, and\s+the frames still "
     rf"waiting when a batch was still requested {N}us.*?repeats its "
     rf"request after {N}ms.*?times out after {N}ms",
     ("CAN_TXQ_DEPTH", "CAN_TXQ_STUCK_US", "LINK_HOST_RETRY_MS",
      "LINK_HOST_TIMEOUT_MS")),
    ("docs/Bringup-de.md",
     rf"Sendewarteschlange von {N} Frames keinen Platz hatte, und die noch"
     rf"\s+wartenden Frames, wenn ein Stapel {N}us.*?Anfrage nach {N}ms"
     rf".*?nach {N}ms im Timeout",
     ("CAN_TXQ_DEPTH", "CAN_TXQ_STUCK_US", "LINK_HOST_RETRY_MS",
      "LINK_HOST_TIMEOUT_MS")),
    # Pins.
    ("docs/Safety.md", rf"The safety line is panel GPIO{N} ",
     ("PANEL_HEARTBEAT_PIN",)),
    ("docs/Safety-de.md", rf"Die Sicherheitsleitung ist GPIO{N} ",
     ("PANEL_HEARTBEAT_PIN",)),
    ("docs/Safety.md", rf"IOmcu's GPIO {N} by a direct wire",
     ("IOMCU_HEARTBEAT_PIN",)),
    ("docs/Safety-de.md", rf"den GPIO {N} des IOmcu",
     ("IOMCU_HEARTBEAT_PIN",)),
    ("STATUS.md", rf"control task drives GPIO{N} \(`PANEL_HEARTBEAT_PIN`",
     ("PANEL_HEARTBEAT_PIN",)),
    ("docs/Building.md", rf"`BOARD_SCAN_PIN_TX` GPIO{N} and"
     rf"\s+`BOARD_SCAN_PIN_RX` GPIO{N} ",
     ("BOARD_SCAN_PIN_TX", "BOARD_SCAN_PIN_RX")),
    ("docs/Building-de.md", rf"`BOARD_SCAN_PIN_TX` GPIO{N} und"
     rf"\s+`BOARD_SCAN_PIN_RX` GPIO{N} ",
     ("BOARD_SCAN_PIN_TX", "BOARD_SCAN_PIN_RX")),
    ("docs/Link.md", rf"on GPIO{N} \(RX\) and GPIO{N} \(TX\)",
     ("PANEL_CAN_PIN_RX", "PANEL_CAN_PIN_TX")),
    ("docs/Link-de.md", rf"auf GPIO{N} \(RX\) und GPIO{N} \(TX",
     ("PANEL_CAN_PIN_RX", "PANEL_CAN_PIN_TX")),
    ("docs/Link.md",
     rf"SCK GPIO {N}, MOSI GPIO {N}, MISO GPIO {N}, "
     rf"CS GPIO {N}, INT GPIO {N};",
     ("IOMCU_CAN_PIN_SCK", "IOMCU_CAN_PIN_MOSI", "IOMCU_CAN_PIN_MISO",
      "IOMCU_CAN_PIN_CS", "IOMCU_CAN_PIN_INT")),
    ("docs/Link-de.md",
     rf"SCK GPIO {N}, MOSI GPIO {N}, MISO GPIO {N}, "
     rf"CS GPIO {N}, INT GPIO {N};",
     ("IOMCU_CAN_PIN_SCK", "IOMCU_CAN_PIN_MOSI", "IOMCU_CAN_PIN_MISO",
      "IOMCU_CAN_PIN_CS", "IOMCU_CAN_PIN_INT")),
    ("docs/Link.md", rf"\| Bus \| classic CAN [^|]*?, {N}Mbit/s",
     (("IOMCU_CAN_BITRATE", 1e-6),)),
    ("docs/Link.md", rf"\| Bus \| classic CAN [^|]*?, {N}Mbit/s",
     (("PANEL_CAN_BITRATE", 1e-6),)),
    # RUDDER's step keys: the step and the shared key repeat.
    ("docs/Servo.md", rf"move the commanded pulse {N}us \(`RUD_STEP_US`\)",
     ("RUD_STEP_US",)),
    ("docs/Servo-de.md",
     rf"verschieben den Sollpuls um {N}us \(`RUD_STEP_US`\)",
     ("RUD_STEP_US",)),
    ("docs/Servo.md",
     rf"a hold repeats after {N}s at {N} steps a second and from {N}s at {N},",
     ("UI_REPEAT_DELAY_S", "UI_REPEAT_SLOW_HZ",
      "UI_REPEAT_DELAY_S + UI_REPEAT_FAST_S", "UI_REPEAT_FAST_HZ")),
    ("docs/Servo-de.md",
     rf"Halten wiederholt nach {N}s mit {N} Schritten je Sekunde und ab {N}s "
     rf"mit {N},",
     ("UI_REPEAT_DELAY_S", "UI_REPEAT_SLOW_HZ",
      "UI_REPEAT_DELAY_S + UI_REPEAT_FAST_S", "UI_REPEAT_FAST_HZ")),
    # The status band, STOP in it and what takes a press on less than 48px.
    ("docs/Screens.md", rf"status band occupies the top {N}px",
     ("UI_BAND_H",)),
    ("docs/Screens-de.md", rf"Statusband belegt die oberen {N}px",
     ("UI_BAND_H",)),
    ("docs/Screens.md",
     rf"STOP is {N} x {N}px at the right end of the band, starting at x "
     rf"{N}\. Its touch area runs on to the edges of the glass: {N} x {N}px, "
     rf"x {N} to {N} and y 0 to {N}\.", STOP_BOX),
    ("docs/Screens-de.md",
     rf"STOP ist {N} x {N}px groß und beginnt am rechten Ende des Bands bei "
     rf"x {N}\. Seine Berührungsfläche reicht bis an die Ränder des Glases: "
     rf"{N} x {N}px, x {N} bis {N} und y 0 bis {N}\.", STOP_BOX),
    ("docs/Screens.md",
     rf"\| the band's \"\?\" \| {N}px wide \| it takes the band's whole {N}px",
     ("GUIDE_W + 4", "UI_BAND_H")),
    ("docs/Screens-de.md",
     rf"\| \"\?\" im Band \| {N}px breit \| es nimmt die ganze Höhe des Bands "
     rf"von {N}px", ("GUIDE_W + 4", "UI_BAND_H")),
    ("docs/Screens.md", rf"the READY rows of SERVO \| {N}px \|",
     ("READY_ROW_H",)),
    ("docs/Screens-de.md", rf"die BEREIT-Zeilen von SERVO \| {N}px \|",
     ("READY_ROW_H",)),
    ("docs/Screens.md",
     rf"CHANNELS, PASS, TEST and BUS \| {N}, {N}, {N} and {N}px \|",
     NODE_ROWS),
    ("docs/Screens-de.md",
     rf"KANÄLE, PASS, TEST und BUS auf SERVO MODUL \| {N}, {N}, {N} und {N}px "
     rf"\|", NODE_ROWS),
    ("docs/Screens.md", rf"the chips of a graph \| {N}px \|", ("CHIP_H",)),
    ("docs/Screens-de.md", rf"die Chips einer Grafik \| {N}px \|",
     ("CHIP_H",)),
    ("docs/Screens.md", rf"LIVE and PROGRAM on MOTOR & ESC \| {N}px \|",
     ("MO_STRIP_H + 6",)),
    ("docs/Screens-de.md",
     rf"LIVE und PROGRAMMIEREN auf MOTOR & ESC \| {N}px \|",
     ("MO_STRIP_H + 6",)),
    ("docs/Screens.md", rf"RENAME LOG on MOTOR & ESC \| {N}px \|",
     ("MO_STRIP_H",)),
    ("docs/Screens-de.md", rf"LOG UMBENENNEN auf MOTOR & ESC \| {N}px \|",
     ("MO_STRIP_H",)),
    ("docs/Screens.md", rf"profile's line on SERVO's output card \| {N}px \|",
     ("DRV_TAG_H",)),
    ("docs/Screens-de.md",
     rf"Zeile des Profils auf dem Ausgangsfeld von SERVO \| {N}px \|",
     ("DRV_TAG_H",)),
    # Limits a check enforces.
    ("CONTRIBUTING.md",
     rf"coverage drops below {N}% overall, or any single file below {N}%",
     ("coverage.py:MIN_TOTAL_COVERAGE", "coverage.py:MIN_FILE_COVERAGE")),
    ("test/host/README.md",
     rf"Coverage floors: {N}% overall, {N}% for every file",
     ("coverage.py:MIN_TOTAL_COVERAGE", "coverage.py:MIN_FILE_COVERAGE")),
    ("codecov.yml", rf"{N}% overall and {N}% for any single file",
     ("coverage.py:MIN_TOTAL_COVERAGE", "coverage.py:MIN_FILE_COVERAGE")),
    ("codecov.yml", rf"project: default: target: {N}%",
     ("coverage.py:MIN_TOTAL_COVERAGE",)),
    ("docs/Performance.md", rf"exceeds its stack less {N} bytes",
     ("stack_check.py:MARGIN",)),
    ("docs/Performance-de.md", rf"abzüglich {N} Bytes überschreitet",
     ("stack_check.py:MARGIN",)),
]


def fact_value(want, table: dict[str, str | None]) -> float | None:
    """The value of a fact's right side, scaled by its factor, or None.

    "count FILE PATTERN" is the number of matches of a pattern in a file.

    Returns:
        The value; None when a name in it is no constant.
    """
    factor = 1.0
    if isinstance(want, tuple):
        want, factor = want
    if isinstance(want, (int, float)):
        return float(want) * factor
    if want.startswith("count "):
        _, path, pattern = want.split(" ", 2)
        return float(len(re.findall(pattern, read(REPO / path), re.M)))
    if ":" in want:
        tool, name = want.split(":")
        value = python_constant(tool, name)
    else:
        value = constant("", {**table, "": want})
    return None if value is None else value * factor


def same(a: float, b: float) -> bool:
    """Whether two numbers agree to a relative 1e-6."""
    return abs(a - b) <= 1e-6 * max(1.0, abs(a), abs(b))


def check_facts(problems: list[str], facts=None,
                table: dict[str, str | None] | None = None) -> None:
    """Every statement in FACTS reads what its constant is."""
    table = defines() if table is None else table
    for page, pattern, wants in (FACTS if facts is None else facts):
        path = REPO / page
        name = path.name
        # Comment markers of a YAML file go with the line breaks.
        text = " ".join(re.sub(r"^\s*#", "", read(path), flags=re.M).split())
        matches = list(re.finditer(pattern, text))
        if not matches:
            problems.append(f"{name}: no statement matches /{pattern}/, "
                            f"which held {', '.join(map(str, wants))}")
            continue
        german = name.endswith(DE_SUFFIX)
        for m in matches:
            for group, want in zip(m.groups(), wants, strict=True):
                value = fact_value(want, table)
                label = want[0] if isinstance(want, tuple) else want
                if value is None:
                    problems.append(f"{name}: {label} is not a constant "
                                    "with one value in the tree")
                    continue
                said = (float(int(group, 16)) if group.startswith("0x")
                        else doc_number(group, german))
                if said is None or not same(said, value):
                    problems.append(
                        f"{name}: says {group} in '{m.group(0)}'; "
                        f"{label} makes it {value:g}")


# The lists of receiver buses the pages give: the page, whether the list holds
# the buses with a decoder, and the pattern.
BUS_LISTS = [
    ("docs/Receivers.md", True, r"The bus face lists AUTO, (.+?), and a tap"),
    ("docs/Receivers-de.md", True, r"Das Bus-Feld listet AUTO, (.+?), ein"),
    ("docs/LinkRx.md", False, r"Of (\S+ and \S+) it shows the bytes only"),
    ("docs/LinkRx-de.md", False,
     r"Von (\S+ und \S+) zeigt es nur die Bytes"),
]


def check_bus_lists(problems: list[str], lists=None) -> None:
    """Each list of BUS_LISTS names the buses of rxbus.c's table k_rows."""
    rows = re.findall(r'\{ "([^"]+)",(?:[^,}]+,){5}\s*(true|false)',
                      read(REPO / "shared" / "rxbus" / "rxbus.c"))
    if not rows:
        problems.append("rxbus.c: no row of k_rows reads as name and decoded")
    for page, decoded, pattern in BUS_LISTS if lists is None else lists:
        name = page.rsplit("/", 1)[-1]
        wants = {bus for bus, has in rows if (has == "true") is decoded}
        m = re.search(pattern, " ".join(read(REPO / page).split()))
        if m is None:
            problems.append(f"{name}: no statement matches /{pattern}/, "
                            "which held the receiver buses")
            continue
        said = {bus.upper() for bus in re.split(r", | and | und ", m.group(1))}
        if said != wants:
            problems.append(f"{name}: '{m.group(0)}' names other buses than "
                            f"rxbus.c: {', '.join(sorted(wants))}")


CONSTANT_ROW = re.compile(
    r"^\|\s*`([A-Z][A-Z0-9_]+)`\s*\|\s*([-+]?\d[\d.,  ]*?)\s*"
    r"([A-Za-zµ%°]*)\s*\|", re.M)


def check_constant_tables(problems: list[str],
                          table: dict[str, str | None] | None = None,
                          docs: list[pathlib.Path] | None = None) -> None:
    r"""A table row that gives a C constant by name gives its value.

    The servo test's constants in Servo.md and Servo-de.md, and any row of the
    same shape, `| \`NAME\` | 1000ms |`, on any page.
    """
    table = defines() if table is None else table
    for page in (linked_pages() if docs is None else docs):
        german = page.name.endswith(DE_SUFFIX)
        text = read(page)
        for m in CONSTANT_ROW.finditer(text):
            name, said_text = m.group(1), m.group(2)
            if name not in table:
                continue                  # a register or a label, no #define
            line = text.count("\n", 0, m.start()) + 1
            value = constant(name, table)
            said = doc_number(said_text, german)
            if value is None:
                problems.append(f"{page.name}:{line}: {name} is not a "
                                "constant with one value in the tree")
            elif said is None or not same(said, value):
                problems.append(f"{page.name}:{line}: gives {name} as "
                                f"{said_text.strip()}; the header says "
                                f"{value:g}")


# --- the ceiling table -------------------------------------------------------

CEILING_PAGES = (
    (DOCS / "Performance.md", "| Modes | Ceiling (fills) | Catches |"),
    (DOCS / "Performance-de.md", "| Modi | Obergrenze (Fills) | Fängt |"),
)


# The step of ci.yml that holds the modes to the ceilings.
CI_CEILING_RUN = re.compile(
    r"^\s+run: python3 tools/frame_cost\.py --check$", re.M)


def tool_ceilings() -> list[tuple[frozenset[str], int]]:
    """(modes, ceiling) for every row of CEILINGS in tools/frame_cost.py."""
    return [(frozenset(modes), ceiling)
            for modes, ceiling in frame_cost.CEILINGS]


def doc_ceilings(text: str, header: str, german: bool):
    """(named modes, count, suffix, ceiling) for each row of the ceiling table.

    The modes a row names are in backticks; otherwise it says how many modes it
    speaks of and the suffix they share.

    Returns:
        One (modes named, count, suffix, ceiling, cell text) for each row; None
        when the page has no table under `header`.
    """
    if header not in text:
        return None
    rows = text[text.index(header):].split("\n\n", 1)[0].splitlines()[2:]
    out = []
    for row in rows:
        cells = [c.strip() for c in row.strip().strip("|").split("|")]
        quoted = re.findall(r"`([a-z0-9-]+)`", cells[0])
        suffix = next((q for q in quoted if q.startswith("-")), None)
        named = frozenset(q for q in quoted if not q.startswith("-"))
        count = None
        if not named:
            for word in re.findall(r"\w+", cells[0]):
                n = doc_number(word, german)
                if n is not None:
                    count = int(n)
                    break
        ceiling = doc_number(cells[1], german)
        out.append((named, count, suffix,
                    None if ceiling is None else int(ceiling), cells[0]))
    return out


def check_ceilings(problems: list[str], ci_text: str | None = None,
                   pages=None, ceilings=None) -> None:
    """Hold the ceiling table of the Performance pages to the tool.

    The table gives, for every group of modes in CEILINGS of
    tools/frame_cost.py, its ceiling, and has no other row.  While the tool
    holds no ceiling, the pages carry no such table.  ci.yml has to run the
    tool's --check, which is what holds the modes to the ceilings.

    Args:
        problems: Receives one line per disagreement.
        ci_text: The text of ci.yml; the file in the tree when None.
        pages: (page, table header) pairs; the two Performance pages when
            None.
        ceilings: (modes, ceiling) pairs; the tool's when None.
    """
    calls = tool_ceilings() if ceilings is None else ceilings
    if not calls:
        for page, header in (CEILING_PAGES if pages is None else pages):
            if header in read(page):
                problems.append(f"{page.name}: has the ceiling table, and "
                                "frame_cost.py holds no ceiling")
        return
    if not CI_CEILING_RUN.search(read(CI_YML) if ci_text is None
                                 else ci_text):
        problems.append("ci.yml: no step runs tools/frame_cost.py --check, "
                        "which holds the modes to their ceilings")
    for page, header in (CEILING_PAGES if pages is None else pages):
        german = page.name.endswith(DE_SUFFIX)
        rows = doc_ceilings(read(page), header, german)
        if rows is None:
            problems.append(f"{page.name}: no table headed '{header}'")
            continue
        left = list(calls)
        for named, count, suffix, ceiling, label in rows:
            hit = None
            for call in left:
                modes, limit = call
                if named:
                    fits = modes == named
                else:
                    fits = (count == len(modes) and all(
                        mode.endswith(suffix) if suffix else "-" not in mode
                        for mode in modes))
                if fits:
                    hit = call
                    break
            if hit is None:
                problems.append(f"{page.name}: the ceiling table's row "
                                f"'{label}' is no row of CEILINGS in "
                                "frame_cost.py")
                continue
            left.remove(hit)
            if ceiling != hit[1]:
                problems.append(f"{page.name}: the ceiling table gives "
                                f"'{label}' as {ceiling}; frame_cost.py "
                                f"holds it to {hit[1]}")
        for modes, limit in left:
            problems.append(f"{page.name}: the ceiling table has no row "
                            f"for {', '.join(sorted(modes))}, which "
                            f"frame_cost.py holds to {limit}")


# --- the IO board's pin count ------------------------------------------------

PINMAP = HARDWARE / "docs" / "ioboard-pinmap-draft.json"
PIN_ROWS = {"main": "Main IOmcu", "measurement":
            "Measurement IOmcu"}


def check_pin_counts(problems: list[str]) -> None:
    """Pins.md's GPIO count for each IOmcu is the number its pin map gives.

    The map is the draft pin map; testbench/OPEN.md repeats the same two.
    """
    import json
    chips = {c.get("chip"): len(c.get("pins", []))
             for c in json.loads(read(PINMAP)).get("chips", [])}
    text = read(HARDWARE / "docs" / "Pins.md")
    for chip, label in PIN_ROWS.items():
        m = re.search(rf"^\| {label} \| (\d+) of (\d+) \| (\d+)", text, re.M)
        if m is None:
            problems.append(f"Pins.md: no row for the {label.lower()}")
            continue
        used, total, free = (int(g) for g in m.groups())
        if used != chips.get(chip) or free != total - used:
            problems.append(
                f"Pins.md: says the {label.lower()} uses {used} of {total} "
                f"with {free} free; {PINMAP.name} gives it "
                f"{chips.get(chip)}")
    m = re.search(r"uses (\d+) and (\d+) of their (\d+) GPIO",
                  " ".join(read(REPO / "testbench" / "OPEN.md").split()))
    if m is None:
        problems.append("OPEN.md: no 'uses <N> and <N> of their 48 GPIO'")
    elif (int(m.group(1)), int(m.group(2))) != (chips.get("main"),
                                                chips.get("measurement")):
        problems.append(f"OPEN.md: says {m.group(0)}; {PINMAP.name} gives "
                        f"{chips.get('main')} and "
                        f"{chips.get('measurement')}")


# The panel job's name in ci.yml, as the branch ruleset requires it.  A job
# renamed in ci.yml alone leaves the required check unreported and blocks
# every merge; the ruleset's required check and this constant change
# together.
PANEL_CHECK_NAME = "Panel (ESP-IDF v6.1, ESP32-P4)"


def check_sdk_tags(problems: list[str]) -> None:
    """Hold the SDK tags of the workflows and the pages together.

    The SDK (software development kit) tags are spelled in ci.yml,
    iomcu.yml, panel.yml, rpbb.yml and the build pages, and the copies agree.
    The pico-sdk tag is env.PICO_SDK_TAG of ci.yml; the ESP-IDF (Espressif
    Internet-of-Things Development Framework) tag is the
    `esp_idf_version` of the builds in panel.yml.  The panel job's name, up
    to the expression that marks a pull request with another base than main, is
    the branch ruleset's required status check and is held to
    PANEL_CHECK_NAME instead of to the tag.

    Args:
        problems: Receives one line per disagreement.
    """
    ci = read(REPO / ".github" / "workflows" / "ci.yml")
    iomcu = read(REPO / ".github" / "workflows" / "iomcu.yml")
    panel = read(REPO / ".github" / "workflows" / "panel.yml")
    rpbb = read(REPO / ".github" / "workflows" / "rpbb.yml")
    found: list[tuple[str, str | None]] = []

    def first(label: str, pattern: str, text: str, group: int = 1) -> str:
        m = re.search(pattern, text)
        if m is None:
            problems.append(f"SDK tags: no {label}")
            return ""
        return m.group(group)

    pico = first("PICO_SDK_TAG in ci.yml",
                 r"PICO_SDK_TAG:\s*'([\d.]+)'", ci)
    found.append(("iomcu.yml PICO_SDK_TAG", first(
        "PICO_SDK_TAG in iomcu.yml", r"PICO_SDK_TAG:\s*'([\d.]+)'", iomcu)))
    found.append(("rpbb.yml PICO_SDK_TAG", first(
        "PICO_SDK_TAG in rpbb.yml", r"PICO_SDK_TAG:\s*'([\d.]+)'", rpbb)))
    found.append(("rpbb.yml job name", first(
        "'rpbb (pico-sdk X)' job name in rpbb.yml",
        r"name: rpbb \(pico-sdk ([\d.]+)\)", rpbb)))
    found.append(("ci.yml job name", first(
        "'IOmcu (pico-sdk X)' job name in ci.yml",
        r"name: IOmcu \(pico-sdk ([\d.]+)\)", ci)))
    for page, build_on, build_by in (
            ("Building.md", r"IOmcu build on pico-sdk ([\d.]+)",
             r"CI builds ([\d.]+) \|"),
            ("Building-de.md", r"IOmcu-Build mit pico-sdk ([\d.]+)",
             r"CI baut ([\d.]+) \|")):
        text = read(REPO / "docs" / page)
        found.append((f"{page} CI row", first(
            f"pico-sdk tag in the CI row of {page}", build_on, text)))
        found.append((f"{page} requirements", first(
            f"'CI builds <tag>' in {page}", build_by, text)))
    for page, pat in (
            ("Performance.md", r"image CI builds, pico-sdk ([\d.]+)"),
            ("Performance-de.md", r"das CI baut, pico-sdk ([\d.]+)")):
        found.append((page, first(f"pico-sdk tag in {page}", pat,
                                  read(REPO / "docs" / page))))
    for what, tag in found:
        if tag and pico and tag != pico:
            problems.append(f"SDK tags: {what} says pico-sdk {tag}; "
                            f"ci.yml builds {pico}")

    idfs = sorted(set(re.findall(r"esp_idf_version:\s*(v[\d.]+)", panel)))
    if len(idfs) != 1:
        problems.append("SDK tags: panel.yml builds the panel with "
                        f"{len(idfs)} ESP-IDF versions "
                        f"({', '.join(idfs) or 'none'}); it names one")
        return
    idf = idfs[0]
    job = first("'Panel (ESP-IDF vX, ...)' job name in ci.yml",
                r"(?m)^    name: (Panel \(ESP-IDF v[\d.]+[,)][^\n$]*)"
                r"(?:\$\{\{.*\}\})?$", ci)
    if job and job != PANEL_CHECK_NAME:
        problems.append(f"SDK tags: the ci.yml panel job is named "
                        f"'{job}'; the ruleset requires "
                        f"'{PANEL_CHECK_NAME}'")
    for page, verb in (("Building.md", "builds"), ("Building-de.md", "baut")):
        text = read(REPO / "docs" / page)
        stated = re.findall(
            r"CI (?:\([^)]*\) )?%s (v\d+\.\d+(?:\.\d+)?)" % verb, text)
        if not stated:
            problems.append(f"SDK tags: no 'CI {verb} vX.Y.Z' ESP-IDF "
                            f"statement in {page}")
        for tag in stated:
            if tag != idf:
                problems.append(f"SDK tags: {page} says ESP-IDF {tag}; "
                                f"panel.yml builds {idf}")


# Where the SPDX line is required: the directories walked and the suffixes
# of the files that carry one.
SPDX_DIRS = (
    ("shared", (".c", ".h")),
    ("protocols", (".c", ".h")),
    ("firmware", (".c", ".h")),
    ("test", (".c", ".h")),
    ("tools", (".py", ".sh", ".js")),
    ("test/tools", (".py", ".sh", ".js")),
)


# A path of a person's machine: /home/<name>, /Users/<name> or
# C:\\Users\\<name>.  The text before it is no word character, so a folder
# of the tree named home (shared/ui/home/) is none; a name with a
# placeholder's brackets or a variable is none either.
MACHINE_UNIX = re.compile(
    r"(?<![\w.~$-])(?<![A-Za-z]:)/(?:home|Users)/([^/\s\"'`<>:;,)\]}\\*$%]+)")
MACHINE_WIN = re.compile(
    r"(?<!\w)[A-Za-z]:[\\/]+Users[\\/]+([^\\/\s\"'`<>:;,)\]}*$%]+)",
    re.I)
# The names that stand for any user: CI's runner and the placeholders of a
# document.
GENERIC_USERS = frozenset({"runner", "you", "user", "username", "yourname",
                           "name", "me"})
MACHINE_ALLOW = pathlib.Path(__file__).with_name(
    "check_machine_paths_allow.txt")


def machine_allow(path: pathlib.Path = MACHINE_ALLOW
                  ) -> tuple[list[tuple[str, str]], list[str]]:
    """Read the exceptions of check_machine_paths().

    A row is `file glob | user name | reason`; the reason is not empty.

    Args:
        path: The list.

    Returns:
        (the (glob, name) pairs, a problem per row that is not one).
    """
    rows, bad = [], []
    for n, line in enumerate(read(path).split("\n"), 1):
        if not line.strip() or line.startswith("#"):
            continue
        cols = [c.strip() for c in line.split("|")]
        if len(cols) != 3 or not all(cols):
            bad.append(f"{path.name}:{n}: not `file | user name | reason`")
        else:
            rows.append((cols[0], cols[1]))
    return rows, bad


def check_machine_paths(problems: list[str],
                        files: list[str] | None = None,
                        allow: pathlib.Path = MACHINE_ALLOW) -> None:
    """No tracked text file holds a path of a person's machine.

    The paths are /home/<name>/, /Users/<name>/ and a Windows user folder, in
    every tracked text file, the raw research records of hardware/research/
    among them.  The runner of CI and the placeholders of GENERIC_USERS are
    allowed.  Another exception is a row of check_machine_paths_allow.txt,
    with its reason; a row that no file needs fails.

    Args:
        problems: Receives one line per path and one per bad row.
        files: The files to read, tracked ones when None.
        allow: The list of exceptions.
    """
    import fnmatch
    rows, bad = machine_allow(allow)
    problems += bad
    used: set[tuple[str, str]] = set()
    for rel in tracked() if files is None else files:
        try:
            text = read(REPO / rel)
        except (UnicodeDecodeError, OSError):
            continue
        for rule in (MACHINE_UNIX, MACHINE_WIN):
            for m in rule.finditer(text):
                name = m[1]
                if name.lower() in GENERIC_USERS:
                    continue
                hit = [r for r in rows
                       if r[1] == name and fnmatch.fnmatchcase(rel, r[0])]
                used.update(hit)
                if not hit:
                    line = text.count("\n", 0, m.start()) + 1
                    problems.append(f"{rel}:{line}: {m[0]} is a path of a "
                                    "person's machine")
    problems += [f"{allow.name}: `{g} | {n}` matches no file"
                 for g, n in rows if (g, n) not in used]


def table_cells(text: str) -> list[tuple[int, str]]:
    """List the cells of the tables of a page.

    Args:
        text: The page.

    Returns:
        The line and the text of each cell.  A line that starts with `|`
        outside a fenced block is a row; a `|` after a backslash is no
        separator.
    """
    out = []
    fenced = False
    for number, line in enumerate(text.split("\n"), 1):
        if line.lstrip().startswith("```"):
            fenced = not fenced
        elif line.startswith("|") and not fenced:
            out += [(number, cell.strip())
                    for cell in re.split(r"(?<!\\)\|", line)[1:-1]]
    return out


def check_table_cells(problems: list[str], pages=CELL_PAGES,
                      limit: int = CELL_LIMIT,
                      root: pathlib.Path = REPO) -> None:
    """No table cell of the link protocol's pages is longer than the limit.

    A reader looks a register up in a table; a cell of thousands of
    characters is a text.  The rest of a long cell goes under its table.

    Args:
        problems: Receives one line per cell over the limit.
        pages: The pages, relative to the repository.
        limit: The most characters a cell holds.
        root: The repository.
    """
    for rel in pages:
        for number, cell in table_cells(read(root / rel)):
            if len(cell) > limit:
                problems.append(f"{rel}:{number}: a table cell of "
                                f"{len(cell)} characters, over {limit}: put "
                                "the rest under the table")


def check_spdx(problems: list[str]) -> None:
    """Check that the C sources and tool scripts carry an SPDX line.

    SPDX is Software Package Data Exchange.  The walk is SPDX_DIRS: the C
    files and headers of shared/, protocols/, firmware/ and test/, and the
    Python, shell and JavaScript files of tools/ and test/tools/.  The
    configurator's TypeScript, .github/, hardware/ and testbench/ are not
    walked.  A new file of the walk without the licence line fails the
    build.  The walk skips build trees, tool caches, the
    registry components a panel build fetches and the C6 build's copy of
    esp_hosted.

    Args:
        problems: Receives one line per file without the licence line.
    """
    import os
    seen = set()
    for base, suffixes in SPDX_DIRS:
        for dp, dn, fn in os.walk(REPO / base):
            # Prune in place, so the walk reaches no build tree and no cache
            # or installed package of a tool.
            dn[:] = [d for d in own_folders(dp, dn)
                     if d not in ("__pycache__", "node_modules")]
            for f in fn:
                path = pathlib.Path(dp) / f
                if not f.endswith(suffixes) or path in seen:
                    continue
                seen.add(path)
                if "SPDX-License-Identifier" not in read(path):
                    rel = path.relative_to(REPO)
                    problems.append(f"{rel} has no SPDX-License-Identifier")


# --- the folder table of the READMEs -----------------------------------------

README_FOLDER_PAGES = ("README.md", "README-de.md")


def top_folders() -> list[str]:
    """The folders at the top of the tree that git tracks, sorted.

    Folders whose name starts with a dot (.github) hold the repository's own
    settings and are left out.

    Returns:
        The folder names, sorted.
    """
    return sorted({p.split("/", 1)[0] for p in tracked(root=REPO) if "/" in p
                   and not p.startswith(".")})


def check_readme_folders(problems: list[str]) -> None:
    """Each README has a table row for every top-level folder, and no other.

    A row is a table line that starts with the folder's name in backticks
    and a slash: | `tools/` | ... |.

    Args:
        problems: Receives one line per folder a README omits or invents.
    """
    folders = top_folders()
    for name in README_FOLDER_PAGES:
        text = read(REPO / name)
        rows = set(re.findall(r"^\| `([\w.-]+)/` \|", text, re.M))
        for folder in folders:
            if folder not in rows:
                problems.append(f"{name}: the folder table omits {folder}/")
        for row in sorted(rows - set(folders)):
            problems.append(f"{name}: the folder table has {row}/, which "
                            "git does not track")


def print_figures() -> None:
    """Print the counts the pages give as a floor."""
    entries, options, empty = text_counts()
    for what, real in (
            ("binaries of the host suite", len(set(suites()))),
            ("committed screenshots", len(list(IMG.rglob("*.png")))),
            ("views the fit check draws", render_ui_views()),
            ("texts with an ID", entries), ("options", options),
            ("of both with an empty English", empty)):
        print(f"{real:6} {what}")


def main(argv: list[str] | None = None) -> int:
    """Run every check and return the exit status."""
    parser = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    parser.add_argument("--figures", action="store_true",
                        help="print the counts the pages give as a floor")
    if parser.parse_args(argv).figures:
        print_figures()
        return 0
    problems: list[str] = []
    check_links(problems)
    check_version(problems)
    check_anchors(problems)
    check_sidebar(problems)
    check_home(problems)
    check_translations(problems)
    check_suites(problems)
    check_status_size(problems)
    check_option_lists(problems)
    check_text_counts(problems)
    check_quoted_labels(problems)
    check_shared_modules(problems)
    check_compile_table(problems)
    check_screenshot_count(problems)
    check_red_light_tables(problems)
    table = defines()
    check_facts(problems, table=table)
    check_bus_lists(problems)
    check_constant_tables(problems, table=table)
    check_ceilings(problems)
    check_pin_counts(problems)
    check_spdx(problems)
    check_table_cells(problems)
    check_machine_paths(problems)
    check_sdk_tags(problems)
    check_readme_folders(problems)

    for problem in problems:
        print(problem, file=sys.stderr)
    if problems:
        print(f"\n{len(problems)} stale claim(s) in the docs", file=sys.stderr)
        return 1
    print("docs agree with the tree")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
