#!/usr/bin/env python3
"""The links between the web pages of the project, from one list.

Eight pages lie on one site: the configurator, the panel in the browser, the
web flasher, the log viewer, the inlay creator, the panel help, the models
from users and "What belongs to the bench", a page of the help.  PAGES names
them once.  Every page carries the list under its header: open on a wide screen, behind "All
rcbench pages" on a narrow one.  It needs no script.

    tools/web_nav.py           write the block into the five tools' pages
    tools/web_nav.py --check   exit 1 when a block differs from the list

The configurator, the flasher, the viewer and the inlay creator hold it
between two marks in their index.html, in English and German: the page's
own language switch sets `html[lang]`, and the style sheet shows that
language.  The four share the rules in web/shared/nav.css, which holds
them between two marks and which web/shared/shell.css imports.  The panel in
the browser (web/panel-sim/index.html) has no build step: it holds the block
and the rules in its one file, and shows the list folded at every width, as
the last entry of the column beside or under the panel.
help/site/help.css holds them for the help and the models from users;
tools/help_site.py and tools/contributions_site.py call render() for a page
in one language.  Links are relative to the page, so a build under another
address keeps them.

SPDX-License-Identifier: MIT
"""

import argparse
import html
import pathlib
import re
import sys

REPO = pathlib.Path(__file__).resolve().parent.parent
LANGS = ("en", "de")

# The pages in their order: id, folder on the site by language, name by
# language.  An empty folder is the site's root.
PAGES = (
    ("configurator", ("", ""), ("Configurator", "Konfigurator")),
    ("panel-sim", ("panel-sim/", "panel-sim/"),
     ("Try RCbench in the browser", "RCbench im Browser ausprobieren")),
    ("flasher", ("flash/", "flash/"), ("Web flasher", "Web-Flasher")),
    ("viewer", ("logs/", "logs/"), ("Log viewer", "Log-Viewer")),
    ("inlay", ("inlay/", "inlay/"), ("Inlay creator", "Inlay-Creator")),
    ("help", ("help/index.html", "help/de/index.html"),
     ("Panel help", "Panel-Hilfe")),
    ("models", ("contributions/index.html", "contributions/de/index.html"),
     ("Models from users", "Modelle von Nutzern")),
    ("parts", ("help/parts.html", "help/de/parts.html"),
     ("What belongs to the bench", "Was zum Prüfstand gehört")),
)
SUMMARY = ("All rcbench pages", "Alle rcbench-Seiten")

# The tools with an index.html of their own, and how far below the site's
# root each lies.
TOOLS = {"configurator": "", "flasher": "../", "viewer": "../",
         "inlay": "../"}

HTML_MARKS = ("<!-- web_nav.py -->\n", "<!-- /web_nav.py -->\n")
CSS_MARKS = ("/* web_nav.py */\n", "/* /web_nav.py */\n")

# The rules, with the names the shared tokens give the colours.
CSS = """\
/* The links to the other pages: tools/web_nav.py writes this block. */
.sites { background: var(--surface); border-bottom: 1px solid var(--hair); font-size: 15px; }
.sites summary { font-weight: 400; min-height: 44px; padding: 10px 16px; cursor: pointer; }
.sites ul { list-style: none; margin: 0; padding: 0 16px 8px; }
.sites li { margin: 0; }
.sites a { color: var(--accent); display: inline-flex; align-items: center; min-height: 44px; }
.sites a[aria-current] { color: inherit; font-weight: 600; text-decoration: none; }
html[lang="en"] .sites [lang="de"], html[lang="de"] .sites [lang="en"] { display: none; }
@supports selector(::details-content) {
  @media (min-width: 900px) {
    .sites summary { display: none; }
    .sites details::details-content { display: block; content-visibility: visible; }
    .sites ul { display: flex; flex-wrap: wrap; column-gap: 20px; padding: 0 16px; }
  }
}
@media print { .sites { display: none; } }
"""  # noqa: E501


# The help's style sheet, which the models' page takes too, has its own
# names for the colours and one narrow column.
HELP_CSS = "help/site/help.css"
# The panel in the browser: one file, folded at every width.
PANEL_SIM = "web/panel-sim/index.html"
PANEL_SIM_RULES = re.sub(r"@supports .*?\n}\n", "", CSS, flags=re.S)
NAV_CSS = "web/shared/nav.css"
HELP_RULES = (CSS.replace("--surface", "--panel").replace("--hair", "--line")
              .replace("--accent", "--link")
              + ".sites > *, .sites ul { max-width: 48rem; "
                "margin: 0 auto; }\n")


def link(page: tuple, lang: str, root: str, current: str,
         tagged: bool) -> str:
    """One link of the list.

    Args:
        page: An entry of PAGES.
        lang: en or de.
        root: The way from the page to the site's root, "" or "../".
        current: The id of the page the list stands on.
        tagged: Name the language in the link, on a page with both.

    Returns:
        The <a> element.
    """
    at = LANGS.index(lang)
    mark = f' lang="{lang}"' if tagged else ""
    mark += ' aria-current="page"' if page[0] == current else ""
    target = (root + page[1][at]) or "./"
    return f'<a{mark} href="{target}">{html.escape(page[2][at])}</a>'


def render(current: str, root: str, langs: tuple[str, ...] = LANGS) -> str:
    """The list for one page.

    Args:
        current: The id of the page in PAGES, or "" for a page that is none
            of them.
        root: The way from the page to the site's root, "" or "../".
        langs: The languages it holds; two on a page that switches itself.

    Returns:
        A <nav> element, ending in a line end.
    """
    both = len(langs) > 1
    names = "".join(
        f'<span lang="{la}">{SUMMARY[LANGS.index(la)]}</span>' if both
        else SUMMARY[LANGS.index(la)] for la in langs)
    rows = "\n".join(
        "  <li>" + "".join(link(p, la, root, current, both) for la in langs)
        + "</li>" for p in PAGES)
    return ('<nav class="sites"><details>'
            f"<summary>{names}</summary><ul>\n{rows}\n"
            "</ul></details></nav>\n")


def put(text: str, marks: tuple[str, str], block: str) -> str | None:
    """The text with @p block between its marks.

    Args:
        text: A file.
        marks: The line that opens the block and the one that closes it.
        block: What stands between them.

    Returns:
        The file, or None when it does not hold each mark once.
    """
    if text.count(marks[0]) != 1 or text.count(marks[1]) != 1:
        return None
    pattern = re.escape(marks[0]) + ".*?" + re.escape(marks[1])
    return re.sub(pattern, lambda _: marks[0] + block + marks[1], text,
                  count=1, flags=re.S)


def main(argv: list[str] | None = None) -> int:
    """Write the blocks, or compare them with --check.

    Args:
        argv: The arguments; sys.argv[1:] when None.

    Returns:
        0, or 1 when a file has no marks or --check finds a difference.
    """
    parser = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    parser.add_argument("--check", action="store_true",
                        help="compare and write nothing")
    parser.add_argument("--root", type=pathlib.Path, default=REPO,
                        help=argparse.SUPPRESS)
    args = parser.parse_args(argv)
    files = [(HELP_CSS, CSS_MARKS, HELP_RULES), (NAV_CSS, CSS_MARKS, CSS)]
    for tool, root in TOOLS.items():
        files += [(f"{tool}/index.html", HTML_MARKS, render(tool, root))]
    files += [(PANEL_SIM, HTML_MARKS, render("panel-sim", "../")),
              (PANEL_SIM, CSS_MARKS, PANEL_SIM_RULES)]
    bad = 0
    for name, marks, block in files:
        path = args.root / name
        before = path.read_text(encoding="utf-8")
        after = put(before, marks, block)
        if after is None:
            print(f"{name}: the marks of web_nav.py are missing")
            bad = 1
        elif after != before and args.check:
            print(f"{name}: run tools/web_nav.py")
            bad = 1
        elif after != before:
            path.write_text(after, encoding="utf-8")
            print(f"wrote {name}")
    if not bad:
        print(f"{len(PAGES)} pages link to each other")
    return bad


if __name__ == "__main__":
    sys.exit(main())
