#!/usr/bin/env python3
"""Find the views that draw a text, and render them.

`tools/texts.py preview` uses this module.  Two ways lead from a text to
its views:

- the panel (`panel_views()`): tools/render_ui.py's renderer, built with
  GFX_TEXT_TRACE, writes the texts each view looks up and the strings it
  draws.  A view draws a text when it looks the text up and the longest
  part between its conversions stands in the drawn strings.  A setting, an
  option and a word of the servo test leave no lookup: the drawn strings
  alone decide, so a short word finds the views that hold it for another
  reason too;
- the Dial and the nodes (`changed_views()`): the renderer is built a
  second time with the English letters of the text replaced by X, and a
  face draws the text when its picture differs.

A picture is written as <view>-en.png and <view>-de.png.

SPDX-License-Identifier: MIT
"""

from __future__ import annotations

import concurrent.futures
import contextlib
import os
import re
import tempfile
from collections.abc import Iterator
from dataclasses import dataclass
from pathlib import Path
from types import ModuleType

import render_dial
import render_node
import render_rnode
import render_ui
import textdb

ROOT = Path(__file__).resolve().parent.parent
DIAL_TEXT_C = "shared/dial/dial_text.c"
# The source that reads the entries of a macro of the Dial or the nodes.
READERS = {
    "UI_DIAL_TEXT": DIAL_TEXT_C,
    "UI_NODE_TEXT": "firmware/node/main/screen/node_text.c",
    "UI_NODE_SRV_TEXT": "firmware/node/main/servo_screen/node_srv_view.c",
    "UI_NODE_NOTE": "firmware/node/main/servo_screen/node_srv_rail.c",
}
# The render tools of the Dial and the nodes.
TOOLS = (render_dial, render_node, render_rnode)
JOBS = max(1, min(12, (os.cpu_count() or 2) // 2))

# A conversion or an escape of a C string, which altered() keeps.
KEPT = re.compile(r'\\(?:x[0-9A-Fa-f]{1,2}|[0-7]{1,3}|.)'
                  r'|%[-+ 0#]*(?:\d+|\*)?(?:\.(?:\d+|\*))?'
                  r'(?:hh|h|ll|l|z)?[sdiuxXcfegp%]')


@dataclass(frozen=True)
class View:
    """One picture of a renderer."""

    tool: ModuleType    # the render tool
    name: str           # the view's name in it
    board: str = ""     # render_rnode's board

    @property
    def title(self) -> str:
        """The name of the picture, without the language."""
        return f"{self.board}-{self.name}" if self.board else self.name


# ---------------------------------------------------------------- the panel

def draws(text: textdb.Text, lang: str, used: set[str], drawn: str) -> bool:
    """Tells whether a traced view draws a text.

    Args:
        text: The text.
        lang: The language the view was drawn in.
        used: The IDs it looked up.
        drawn: Its drawn strings, joined by spaces.

    Returns:
        True when the text's longest part without a conversion stands in
        the drawn strings, and the view looked the ID up where it has one.
    """
    part = render_ui.literal_part(text.en if lang == "en" else text.german)
    if text.macro == "UI_TEXT":
        return text.key in used and part in drawn
    # Without a lookup only whole words count.
    return part != "" and re.search(
        r"(?<!\w)" + re.escape(part) + r"(?!\w)", drawn) is not None


def trace(exe: Path, tmp: Path, name: str, lang: str) -> tuple[set[str], str]:
    """Draws one view of the panel with the trace on.

    Args:
        exe: The renderer, built with the trace.
        tmp: A folder for its files, which are deleted again.
        name: The view.
        lang: "en" or "de".

    Returns:
        The IDs it looked up, and its drawn strings joined by spaces.
    """
    _, screen, theme = {**render_ui.SCREENS, **render_ui.FIT_ONLY}[name]
    path = tmp / f"{name}-{lang}.trace"
    render_ui.render_one(exe, tmp, name, screen, theme, lang, path)
    items, used = render_ui.read_trace(path)
    path.unlink()
    (tmp / f"{name}-{lang}.ppm").unlink()
    return used, " ".join(" ".join(i[4].split())
                          for i in items if i[0] == "T")


def panel_views(texts: list[textdb.Text], tmp: Path) -> list[View]:
    """Finds the panel's views that draw one of some texts.

    Args:
        texts: The texts.
        tmp: A folder for the renderer.

    Returns:
        The views in the order of render_ui.py, SCREENS before FIT_ONLY.
    """
    exe = render_ui.build(tmp, trace=True)
    names = [*render_ui.SCREENS, *render_ui.FIT_ONLY]
    with concurrent.futures.ThreadPoolExecutor(JOBS) as pool:
        traces = pool.map(lambda n: trace(exe, tmp, n, "en"), names)
        return [View(render_ui, name)
                for name, (used, drawn) in zip(names, traces, strict=True)
                if any(draws(t, "en", used, drawn) for t in texts)]


# ------------------------------------------------------ the Dial, the nodes

def altered(src: str, text: textdb.Text) -> str:
    """Replaces the letters of a text's English in its source.

    Args:
        src: The source the text was read from.
        text: The text.

    Returns:
        The source with each letter an X, an X an O; conversions, escapes
        and every other character stay, so the width stays too.

    Raises:
        textdb.TextError: The source does not hold the text where it was
            read.
    """
    at = textdb.line_starts(src)[text.line - 1]
    for literal in text.en_src:
        start = src.find(literal, at)
        if start < 0:
            raise textdb.TextError(f"{text.path}:{text.line}: {text.key} "
                                   "is not there")
        out, end = '"', 0
        body = literal[1:-1]
        for m in [*KEPT.finditer(body), None]:
            stop = m.start() if m else len(body)
            out += "".join("O" if c in "xX" else "X" if c.isalpha() else c
                           for c in body[end:stop])
            if m:
                out += m.group()
                end = m.end()
        src = src[:start] + out + '"' + src[start + len(literal):]
        at = start + len(out) + 1
    return src


@contextlib.contextmanager
def swapped(tool: ModuleType, text: textdb.Text, tmp: Path) -> Iterator[None]:
    """Lets a render tool build with the altered text.

    Args:
        tool: The render tool.
        text: The text; its source is one of the tool's, or a table.
        tmp: A folder for the altered source.

    Yields:
        Nothing.  The tool's lists are as before afterwards.
    """
    sources, includes = tool.SOURCES, tool.INCLUDES
    folder = tmp / "altered"
    folder.mkdir(exist_ok=True)
    copy = folder / Path(text.path).name
    copy.write_text(altered((ROOT / text.path).read_text(encoding="utf-8"),
                            text), encoding="utf-8", newline="\n")
    try:
        if text.macro:
            tool.INCLUDES = [str(folder), *includes]
        else:
            tool.SOURCES = [str(copy) if s == text.path else s
                            for s in sources]
        yield
    finally:
        tool.SOURCES, tool.INCLUDES = sources, includes


def tools_of(text: textdb.Text) -> list[ModuleType]:
    """The render tools of the Dial and the nodes that build a text in."""
    source = READERS.get(text.macro, text.path)
    return [t for t in TOOLS if source in t.SOURCES]


def views_of(tool: ModuleType) -> list[View]:
    """Every view of the Dial's or a node's render tool."""
    if tool is render_rnode:
        return [View(tool, name, board)
                for board, (_, _, names) in tool.BOARDS.items()
                for name in names]
    names = tool.FACES if tool is render_dial else tool.SCENES
    return [View(tool, name) for name in names]


def build(tool: ModuleType, tmp: Path) -> Path:
    """Builds a renderer into a folder and gives its path."""
    tmp.mkdir(exist_ok=True)
    if tool is render_rnode:
        return tool.build(tmp, tool.SOURCES, "render_bnode")
    return tool.build(tmp)


def picture(view: View, exe: Path, tmp: Path, lang: str):
    """Renders a view.

    Args:
        view: The view.
        exe: Its renderer (build()).
        tmp: A folder for the renderer's file.
        lang: "en" or "de".

    Returns:
        The picture, a PIL image.
    """
    if view.tool is render_ui:
        _, screen, theme = {**render_ui.SCREENS,
                            **render_ui.FIT_ONLY}[view.name]
        return render_ui.render_one(exe, tmp, view.name, screen, theme, lang)
    if view.board:
        return view.tool.render(exe, tmp, view.name, lang, view.board)
    return view.tool.render(exe, tmp, view.name, lang)


def changed_views(text: textdb.Text, tmp: Path) -> list[View]:
    """Finds the faces of the Dial and the nodes that draw a text.

    Args:
        text: A text of the Dial or of a node.
        tmp: A folder for the renderers.

    Returns:
        The views whose English picture differs with the altered text.
    """
    out = []
    for tool in tools_of(text):
        exe = build(tool, tmp / "as-is")
        with swapped(tool, text, tmp):
            other = build(tool, tmp / "other")
        for view in views_of(tool):
            a = picture(view, exe, tmp / "as-is", "en")
            b = picture(view, other, tmp / "other", "en")
            if a.tobytes() != b.tobytes():
                out.append(view)
    return out


def write(views: list[View], out: Path) -> list[Path]:
    """Renders views in English and German.

    Args:
        views: The views.
        out: The folder of the pictures; it is made.

    Returns:
        The files written.
    """
    files = []
    out.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory() as td:
        exes: dict[str, Path] = {}
        for view in views:
            tool = view.tool.__name__
            tmp = Path(td) / tool
            if tool not in exes:
                exes[tool] = build(view.tool, tmp)
            for lang in ("en", "de"):
                path = out / f"{view.title}-{lang}.png"
                picture(view, exes[tool], tmp, lang).save(path)
                files.append(path)
    return files


def find_views(texts: list[textdb.Text]) -> list[View]:
    """Finds every view that draws one of some texts.

    Args:
        texts: The texts, of the table or of a node.

    Returns:
        The panel's views, then the Dial's and the nodes'.
    """
    out: list[View] = []
    with tempfile.TemporaryDirectory() as td:
        panel = [t for t in texts if t.kind == "table"
                 and t.macro not in ("UI_DIAL_TEXT", "UI_WEB_TEXT")]
        if panel:
            out += panel_views(panel, Path(td))
        for text in texts:
            if text not in panel and tools_of(text):
                out += changed_views(text, Path(td))
    return out
