"""Put the `/** */` line above each export of a generated TypeScript file.

A generator that writes `export const NAME = ...` lines passes its text and
a table of NAME to the description.  The description comes from the source
the generator reads, so the generated file needs no hand edit.

SPDX-License-Identifier: MIT
"""

from __future__ import annotations

import re

EXPORT = re.compile(r"^export (?:const|type|interface|class|function|enum) "
                    r"(\w+)")
ONE_LINE = re.compile(r"^/\*\* .* \*/$")


def annotate(text: str, docs: dict[str, str]) -> str:
    """Write the description above each export the table names.

    A one-line `/** */` block that already stands above such an export is
    replaced, so a comment that covers a group of exports gives way to one
    for each.  A longer block stays, and the table must not name its export.

    Args:
        text: The generated file.
        docs: Each exported name and the sentence that describes it.

    Returns:
        The text with the blocks.

    Raises:
        KeyError: An export of the file has no entry in @p docs and no block
            above it, or has both a longer block and an entry.
    """
    out: list[str] = []
    for line in text.split("\n"):
        match = EXPORT.match(line)
        if match:
            name = match.group(1)
            above = bool(out) and out[-1].rstrip().endswith("*/")
            if name in docs:
                if above and ONE_LINE.match(out[-1]):
                    out.pop()
                elif above:
                    raise KeyError(f"export {name} has a block and an entry")
                out.append(f"/** {docs[name]} */")
            elif not above:
                raise KeyError(f"export {name} has no description")
        out.append(line)
    return "\n".join(out)
