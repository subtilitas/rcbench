#!/usr/bin/env python3
"""Hold privacy/index.html to what a static policy page may contain.

The page is plain HTML with inline styles. It fails on

- a script, a stylesheet or font link, an image, a frame, an embedded
  object, a form, a CSS url() or @import, or an event handler attribute;
- a link whose target is not an anchor of the page, the contact address,
  the GitHub privacy statement or the Anthropic privacy policy the policy
  names;
- a placeholder token in capitals and square brackets, as [EMAIL];
- a missing language section (id en with lang en, id de with lang de), a
  missing language switch, or a title other than the expected one;
- a missing section on deleting data (id delete, id loeschen) or its link.

Usage: check_privacy_page.py [--page FILE]

SPDX-License-Identifier: MIT
"""

import argparse
import pathlib
import re
import sys

ROOT = pathlib.Path(__file__).resolve().parent.parent
PAGE = ROOT / "privacy" / "index.html"

TITLE = "RCBench for Android: privacy policy"

# The links of the page: its anchors, the contact address, GitHub's
# statement and Anthropic's privacy policy, named in the text.
ALLOWED_LINKS = {
    "#en",
    "#de",
    "#delete",
    "#loeschen",
    "mailto:rcbench@doesnt.fly",
    "https://docs.github.com/site-policy/privacy-policies/"
    "github-general-privacy-statement",
    "https://www.anthropic.com/legal/privacy",
}

FORBIDDEN = re.compile(
    r"<\s*(?:script|link|img|iframe|object|embed|form|video|audio|source)\b"
    r"|\burl\s*\(|@import\b|\son[a-z]+\s*=",
    re.IGNORECASE)


PLACEHOLDER = re.compile(r"\[[A-Z][A-Z ]*\]")


def check(text: str) -> list[str]:
    """List the problems of a page.

    Args:
        text: The HTML of the page.

    Returns:
        One message per problem; empty when the page passes.
    """
    bad = []
    # The comments hold prose, not markup.
    body = re.sub(r"<!--.*?-->", "", text, flags=re.DOTALL)
    for hit in FORBIDDEN.finditer(body):
        bad.append(f"not allowed on the page: {hit.group(0).strip()!r}")
    for token in sorted(set(PLACEHOLDER.findall(body))):
        bad.append(f"placeholder left: {token}")
    for target in re.findall(r"""\b(?:href|src)\s*=\s*["']([^"']*)["']""",
                             body, re.IGNORECASE):
        if target not in ALLOWED_LINKS:
            bad.append(f"link target not allowed: {target}")
    for lang in ("en", "de"):
        if not re.search(rf"""<main\b[^>]*\bid="{lang}"[^>]*\blang="{lang}"
                          |<main\b[^>]*\blang="{lang}"[^>]*\bid="{lang}"
                          """, body, re.VERBOSE):
            bad.append(f"no section with id and lang {lang}")
        if f'href="#{lang}"' not in body:
            bad.append(f"no link to #{lang} at the top")
    # Google Play's listing links to these two for deletion requests.
    for anchor in ("delete", "loeschen"):
        if f'<h2 id="{anchor}">' not in body:
            bad.append(f"no section with id {anchor}")
        if f'href="#{anchor}"' not in body:
            bad.append(f"no link to #{anchor} at the top")
    if not re.search(r"<html\b[^>]*\blang=", body):
        bad.append("the html element has no lang")
    title = re.search(r"<title>(.*?)</title>", body, re.DOTALL)
    if not title or title.group(1).strip() != TITLE:
        bad.append(f"the title is not {TITLE!r}")
    return bad


def main() -> int:
    """Check the page and print the problems.

    Returns:
        0 when the page passes, 1 otherwise.
    """
    parser = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    parser.add_argument("--page", type=pathlib.Path, default=PAGE)
    args = parser.parse_args()
    bad = check(args.page.read_text(encoding="utf-8"))
    for line in bad:
        print(f"{args.page}: {line}")
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main())
