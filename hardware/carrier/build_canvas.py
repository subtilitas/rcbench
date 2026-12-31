"""The canvas of gen_build_pictures.py: boxes, arrows and texts on a picture.

A picture has units of its own; every size here is in units, y downwards.  A
text that is given its room and does not fit ends the run with an error.

SPDX-License-Identifier: MIT
"""

from __future__ import annotations

import io

from matplotlib import image as mpimg
from matplotlib.backends.backend_agg import FigureCanvasAgg
from matplotlib.figure import Figure
from matplotlib.font_manager import FontProperties
from matplotlib.patches import Circle, FancyBboxPatch, Polygon, Rectangle
from PIL import Image

WIDTH = 1600                    # pixels of every picture

INK, TITLE, SOFT = "#1b1b1b", "#10202f", "#51606e"
PAPER, CARD, MARK = "#f4f6f8", "#fff8e6", "#ffb000"


class Canvas:
    """A picture of w x h units, drawn WIDTH pixels wide."""

    def __init__(self, w, h, title):
        """An empty picture with its title in the center of the top."""
        self.w, self.h, self.k = w, h, WIDTH / w
        self.fig = Figure(figsize=(WIDTH / 100, round(h * self.k) / 100),
                          dpi=100, facecolor=PAPER)
        self.agg = FigureCanvasAgg(self.fig)
        self.ax = self.fig.add_axes((0, 0, 1, 1))
        self.ax.set_xlim(0, w)
        self.ax.set_ylim(h, 0)
        self.ax.axis("off")
        self.z = 1
        self.step = 1
        self.text(w / 2, 52, title, 34, bold=True, ha="center", colour=TITLE,
                  room=w - 40)

    def _top(self):
        """The next layer: what is drawn later lies on top."""
        self.z += 1
        return self.z

    def width(self, s, size, bold=False):
        """The width of a line of text, units."""
        t = self.ax.text(0, 0, s, fontproperties=self._font(size, bold))
        box = t.get_window_extent(self.agg.get_renderer())
        t.remove()
        return box.width / self.k

    def _font(self, size, bold):
        """DejaVu Sans, which matplotlib brings along, size in units."""
        return FontProperties(family="DejaVu Sans", size=size * self.k * 0.72,
                              weight="bold" if bold else "normal")

    def text(self, x, y, s, size, bold=False, ha="left", colour=INK,
             room=None):
        """Write one line, y at its base line; room is the width it may take.

        Raises:
            ValueError: the line is wider than room.
        """
        if room is not None and self.width(s, size, bold) > room:
            raise ValueError(f"{s!r} needs {self.width(s, size, bold):.0f}"
                             f" units, room is {room:.0f}")
        self.ax.text(x, y, s, ha=ha, va="baseline", color=colour,
                     fontproperties=self._font(size, bold),
                     zorder=self._top())

    def pair(self, x, y, head, s, size, room):
        """A bold word and the rest of its line."""
        gap = self.width(head + " x", size, True) \
            - self.width("x", size, True)
        self.text(x, y, head, size, bold=True)
        self.text(x + gap, y, s, size, room=room - gap)

    def wrap(self, s, size, room, bold=False):
        """The text broken into lines no wider than room."""
        lines = [""]
        for word in s.split():
            new = f"{lines[-1]} {word}".strip()
            if self.width(new, size, bold) <= room:
                lines[-1] = new
            else:
                lines.append(word)
        return lines

    def rect(self, x, y, w, h, fill="none", edge="none", line=0, round_=0):
        """A rectangle, with round corners when round_ is a radius."""
        style = {"fc": fill, "ec": edge, "lw": line * self.k * 0.72,
                 "zorder": self._top()}
        if round_:
            self.ax.add_patch(FancyBboxPatch(
                (x + round_, y + round_), w - 2 * round_, h - 2 * round_,
                boxstyle=f"round,pad={round_},rounding_size={round_}",
                **style))
        else:
            self.ax.add_patch(Rectangle((x, y), w, h, **style))

    def disc(self, x, y, r, fill="none", edge="none", line=0):
        """A circle."""
        self.ax.add_patch(Circle((x, y), r, fc=fill, ec=edge,
                                 lw=line * self.k * 0.72, zorder=self._top()))

    def line(self, points, colour, line, alpha=1.0):
        """A line through the points."""
        self.ax.plot([p[0] for p in points], [p[1] for p in points],
                     color=colour, lw=line * self.k * 0.72, alpha=alpha,
                     solid_joinstyle="round", solid_capstyle="butt",
                     zorder=self._top())

    def arrow(self, x0, y0, x1, y1, line=4.5):
        """An arrow with a dark rim; its tip is at x1, y1."""
        n = ((x1 - x0) ** 2 + (y1 - y0) ** 2) ** 0.5
        ux, uy = (x1 - x0) / n, (y1 - y0) / n
        length, half = 4.9 * line, 2.4 * line
        bx, by = x1 - ux * length, y1 - uy * length
        self.line([(x0, y0), (bx, by)], "black", line * 2, 0.55)
        self.line([(x0, y0), (bx + ux, by + uy)], MARK, line)
        self.ax.add_patch(Polygon(
            [(x1, y1), (bx - uy * half, by + ux * half),
             (bx + uy * half, by - ux * half)],
            closed=True, fc=MARK, ec="none", zorder=self._top()))

    def image(self, path, x, y, w, h, cut=None):
        """A picture file at x, y; cut is the part x, y, w, h of the file."""
        data = mpimg.imread(path)[..., :3]
        if cut:
            cx, cy, cw, ch = cut
            data = data[cy:cy + ch, cx:cx + cw]
        self.ax.imshow(data, extent=(x, x + w, y + h, y), aspect="auto",
                       interpolation="antialiased", zorder=self._top())
        self.ax.set_xlim(0, self.w)
        self.ax.set_ylim(self.h, 0)

    def number(self, x, y, n, colour, ink="white"):
        """A disc with a number."""
        self.disc(x, y, 19, fill=colour)
        self.text(x, y + 9, str(n), 25, bold=True, ha="center", colour=ink)

    def box(self, x, y, w, head, lines):
        """A label: its head and its lines below; the height comes back."""
        h = 44 + 27 * len(lines)
        self.rect(x, y, w, h, CARD, MARK, 3, 10)
        self.text(x + 14, y + 31, head, 22, bold=True, room=w - 28)
        for i, s in enumerate(lines):
            self.text(x + 14, y + 60 + 27 * i, s, 19, colour="#333333",
                      room=w - 28)
        return h

    def png(self):
        """The picture as a PNG file.

        A render over the whole picture carries fine noise: step 2 keeps every
        second level of a color and takes a quarter off the file.  A palette
        of 256 colors draws rims in the shadows.

        Returns:
            The bytes of the file.
        """
        self.agg.draw()
        size = self.agg.get_width_height()
        data = Image.frombytes("RGBA", size, bytes(self.agg.buffer_rgba()))
        buf = io.BytesIO()
        data = data.convert("RGB").point(
            lambda v: v // self.step * self.step)
        data.save(buf, format="PNG", optimize=True)
        return buf.getvalue()
