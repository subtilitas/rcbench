"""The texts the configurator's catalogue quotes from the node pages.

The configurator's own tests hold every quote to the file at the release
tag.  A page reworded since then would lose the quote at the next release,
so the node pages hold their quotes in the tree too.

SPDX-License-Identifier: MIT
"""

import pathlib
import re

REPO = pathlib.Path(__file__).resolve().parents[2]
QUOTE = re.compile(
    r"repo\('(docs/Nodes(?:-[a-z0-9]+)?\.md)', \d+,\s*'((?:[^'\\]|\\.)*)'\)")


def test_the_node_pages_hold_what_the_catalogue_quotes_from_them():
    """The node pages hold what the catalogue quotes from them."""
    source = (REPO / "configurator/core/catalogue.ts").read_text("utf-8")
    quotes = [(path, text.replace("\\'", "'"))
              for path, text in QUOTE.findall(source)]
    assert len(quotes) >= 5
    missing = [f"{path}: {text}" for path, text in quotes
               if text not in (REPO / path).read_text("utf-8")]
    assert missing == []
