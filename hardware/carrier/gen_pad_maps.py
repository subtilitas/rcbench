#!/usr/bin/env python3
r"""Draw the pad maps of the rbmod carrier from its KiCad board file.

    uv run --with matplotlib==3.10.8 python \
        hardware/carrier/gen_pad_maps.py [--check]

Writes images/pads-top.png and images/pads-bottom.png beside this file.
--check draws into memory and exits 1 when a picture differs from the file.
--board and --out take other paths.  KiCad is not needed.

Pads, holes, outlines and nets come from kicad/rbmod.kicad_pcb.  The labels of
J1 and J2 are derived: position 1 is the lowest row in the view from the top,
the leftmost seen from the front of the closed case.  The GPIO
(general-purpose input/output) number is read from the net behind the series
resistor of the signal pad.

SPDX-License-Identifier: MIT
"""

from __future__ import annotations

import argparse
import io
import pathlib
import re
import sys

import matplotlib
matplotlib.use("Agg")
from matplotlib import font_manager  # noqa: E402
from matplotlib import image as mpimg  # noqa: E402
from matplotlib.figure import Figure  # noqa: E402
from matplotlib.patches import Circle, Polygon, Rectangle  # noqa: E402

HERE = pathlib.Path(__file__).resolve().parent
WIDTH, HEIGHT = 1390, 1417      # pixels
SCALE = 13                      # pixels per mm
LEFT, TOP = 175, 130            # pixel of the upper left board corner
PORTS = ("J1", "J2")

INK, GREY, EDGE = "#111111", "#9aa8a8", "#3a5a3a"
BOARD, MODULE, FRAME = "#edf4ed", "#dce6f5", "#666a80"
COLOURS = {
    "GND": "#30323a", "AGND": GREY, "+15V": "#c0392b", "+5V": "#e08020",
    "+3.3V": "#b8862b", "VCC_PDMINI": "#8e44ad",
    "VCC_PROGPORT_DCDC": "#6b8e23", "VCC_PROGPORT": "#2e8b57",
    "VCC_SERVOPORT_A": "#1f77b4", "VCC_SERVOPORT_B": "#1a9aa8",
}
MODULES = {"M1": "M1 RP2350-CAN", "M5": "M5 INA3221", "M6": "M6 USB-C PD",
           "M7": "M7 PROG 5V", "M8": "M8 +5V"}


# --- board file --------------------------------------------------------------

def parse(text):
    """The S-expression as nested lists of strings."""
    stack, cur = [], []
    for tok in re.findall(r'"(?:\\.|[^"\\])*"|[()]|[^\s()]+', text):
        if tok == "(":
            stack.append(cur)
            cur = []
        elif tok == ")":
            done, cur = cur, stack.pop()
            cur.append(done)
        else:
            cur.append(tok[1:-1] if tok[0] == '"' else tok)
    return cur[0]


def subs(node, name):
    """The children of node that begin with name."""
    return [n for n in node if isinstance(n, list) and n and n[0] == name]


def sub(node, name):
    """The values of the first such child, None without one."""
    found = subs(node, name)
    return found[0][1:] if found else None


def nums(values):
    """The strings as numbers."""
    return [float(v) for v in values]


def turn(x, y, deg):
    """KiCad's rotation, y down; the footprints here sit at steps of 90."""
    c, s = {0: (1, 0), 90: (0, 1), 180: (-1, 0),
            270: (0, -1)}[round(deg) % 360]
    return x * c + y * s, -x * s + y * c


class Part:
    """A footprint: its place, its pads on the board and its outline."""

    def __init__(self, node):
        """Read the footprint from its S-expression."""
        at = nums(sub(node, "at"))
        self.x, self.y, self.rot = at[0], at[1], at[2] if len(at) > 2 else 0
        self.ref = next(p[2] for p in subs(node, "property")
                        if p[1] == "Reference")
        self.pads = []
        for p in subs(node, "pad"):
            net = sub(p, "net")
            at = nums(sub(p, "at"))
            dx, dy = turn(at[0], at[1], self.rot)
            drill = [v for v in sub(p, "drill") or [] if isinstance(v, str)
                     and re.fullmatch(r"[\d.]+", v)]
            self.pads.append({
                "num": p[1], "type": p[2], "shape": p[3],
                "x": self.x + dx, "y": self.y + dy,
                "size": min(nums(sub(p, "size"))),
                "drill": float(drill[0]) if drill else 0,
                "net": net[-1] if net else "",
            })
        pts = []
        for kind in ("fp_line", "fp_rect"):
            for g in subs(node, kind):
                if sub(g, "layer") == ["F.Fab"]:
                    pts += [turn(*nums(sub(g, k))[:2], self.rot)
                            for k in ("start", "end")]
        for g in subs(node, "fp_poly"):
            if sub(g, "layer") == ["F.Fab"]:
                pts += [turn(*nums(p[1:3]), self.rot)
                        for p in subs(["pts", *sub(g, "pts")], "xy")]
        self.box = (self.x + min(p[0] for p in pts),
                    self.y + min(p[1] for p in pts),
                    self.x + max(p[0] for p in pts),
                    self.y + max(p[1] for p in pts)) if pts else None

    def pad(self, num):
        """The pad of number num."""
        return next(p for p in self.pads if p["num"] == str(num))


class Board:
    """The board file: its parts, edge lines and mounting holes."""

    def __init__(self, path):
        """Read the board from its file."""
        root = parse(path.read_text(encoding="utf-8"))
        self.parts = {p.ref: p for p in map(Part, subs(root, "footprint"))}
        self.lines, self.holes = [], []
        for g in subs(root, "gr_line"):
            if sub(g, "layer") == ["Edge.Cuts"]:
                self.lines.append((nums(sub(g, "start")), nums(sub(g, "end"))))
        for g in subs(root, "gr_circle"):
            if sub(g, "layer") == ["Edge.Cuts"]:
                c, e = nums(sub(g, "center")), nums(sub(g, "end"))
                self.holes.append((*c, ((c[0] - e[0]) ** 2
                                        + (c[1] - e[1]) ** 2) ** 0.5))
        xs = [p[0] for ln in self.lines for p in ln]
        ys = [p[1] for ln in self.lines for p in ln]
        self.x0, self.x1, self.y0, self.y1 = min(xs), max(xs), min(ys), max(ys)

    def outline(self):
        """The edge lines joined to one polygon."""
        left = list(self.lines)
        a, b = left.pop(0)
        path = [a, b]
        while left:
            for i, (p, q) in enumerate(left):
                if path[-1] in (p, q):
                    path.append(q if path[-1] == p else p)
                    del left[i]
                    break
            else:
                raise ValueError("the board outline is not closed")
        return path

    def gpio(self, net):
        """The GPIO number of a net, through one series resistor."""
        names = [net]
        for ref, part in self.parts.items():
            nets = [p["net"] for p in part.pads]
            if ref[0] == "R" and net in nets:
                names += nets
        found = {int(m[1]) for n in names
                 if (m := re.match(r"GPIO(\d+)", n))}
        if len(found) != 1:
            raise ValueError(f"{net}: GPIO not unique: {sorted(found)}")
        return found.pop()

    def rows(self, ref):
        """(pad of the signal column, position, GPIO) of a servo connector."""
        part = self.parts[ref]
        col = min(p["x"] for p in part.pads)
        sig = sorted((p for p in part.pads if abs(p["x"] - col) < 0.01),
                     key=lambda p: -p["y"])
        return [(p, n, self.gpio(p["net"])) for n, p in enumerate(sig, 1)]


# --- picture -----------------------------------------------------------------

class View:
    """One picture: the board from the top, or from the bottom."""

    def __init__(self, board, bottom):
        """An empty picture of the board."""
        self.b, self.bottom = board, bottom
        self.fig = Figure(figsize=(WIDTH / 100, HEIGHT / 100), dpi=100,
                          facecolor="white")
        self.ax = self.fig.add_axes((0, 0, 1, 1))
        self.ax.set_xlim(0, WIDTH)
        self.ax.set_ylim(HEIGHT, 0)
        self.ax.axis("off")
        self.fonts = {
            w: font_manager.FontProperties(family="DejaVu Sans", weight=w)
            for w in ("normal", "bold")}

    def px(self, x):
        """The column of x, pixels."""
        d = self.b.x1 - x if self.bottom else x - self.b.x0
        return LEFT + d * SCALE

    def py(self, y):
        """The line of y, pixels."""
        return TOP + (y - self.b.y0) * SCALE

    def text(self, x, y, s, size=11, ha="center", va="center", bold=False,
             rot=0, dx=0, dy=0, colour=INK):
        """Write s at x, y mm; dx, dy pixels, dx as seen from the top."""
        if self.bottom:
            dx = -dx
            ha = {"left": "right", "right": "left"}.get(ha, ha)
        self.ax.text(self.px(x) + dx, self.py(y) + dy, s, fontsize=size,
                     ha=ha, va=va, rotation=rot, color=colour,
                     fontproperties=self.fonts["bold" if bold else "normal"],
                     zorder=6).set_fontsize(size)

    def lead(self, x0, y0, x1, y1):
        """A thin line from a pad to its text, mm."""
        self.ax.plot([self.px(x0), self.px(x1)], [self.py(y0), self.py(y1)],
                     color="#888888", lw=1, zorder=2)

    def pad(self, p):
        """A pad in the colour of its net, with its hole."""
        x, y, r = self.px(p["x"]), self.py(p["y"]), p["size"] * SCALE / 2
        colour = COLOURS.get(p["net"], GREY)
        if p["shape"] in ("rect", "roundrect"):
            self.ax.add_patch(Rectangle((x - r, y - r), 2 * r, 2 * r,
                                        fc=colour, ec="none", zorder=4))
        else:
            self.ax.add_patch(Circle((x, y), r, fc=colour, ec="none",
                                     zorder=4))
        self.ax.add_patch(Circle((x, y), p["drill"] * SCALE / 2, fc="white",
                                 ec="none", zorder=5))

    def draw(self):
        """The whole picture."""
        b = self.b
        self.ax.add_patch(Polygon(
            [(self.px(x), self.py(y)) for x, y in b.outline()[:-1]],
            closed=True, fc=BOARD, ec=EDGE, lw=2.4, zorder=1))
        for x, y, r in b.holes:
            self.ax.add_patch(Circle((self.px(x), self.py(y)), r * SCALE,
                                     fc="white", ec=EDGE, lw=2, zorder=2))
        for ref, name in MODULES.items():
            x0, y0, x1, y1 = b.parts[ref].box
            xs = sorted((self.px(x0), self.px(x1)))
            self.ax.add_patch(Rectangle(
                (xs[0], self.py(y0)), xs[1] - xs[0], (y1 - y0) * SCALE,
                fc="none" if self.bottom else MODULE, ec=FRAME, lw=1.5,
                ls=(0, (5, 3)) if self.bottom else "-", zorder=2))
            self.text((x0 + x1) / 2, (y0 + y1) / 2, name, 16, bold=True,
                      colour="#30323a")
        for part in b.parts.values():
            for p in part.pads:
                if p["type"] == "thru_hole":
                    self.pad(p)
        self.headers()
        self.ports()
        self.modules()

    def headers(self):
        """The small connectors at the upper and lower edge."""
        b = self.b
        for ref in ("J3", "J4", "J5", "J6", "J7", "J9"):
            pads = b.parts[ref].pads
            up = pads[0]["y"] < (b.y0 + b.y1) / 2
            mid = sum(p["x"] for p in pads) / len(pads)
            self.text(mid, pads[0]["y"], ref, 14, bold=True,
                      dy=36 if up else -32)
            for p in pads:
                edge = b.y0 - 0.3 if up else b.y1 + 0.3
                self.lead(p["x"], p["y"], p["x"], edge)
                self.text(p["x"], edge, self.signal(ref, p), 11,
                          va="bottom" if up else "top", rot=90,
                          dy=-4 if up else 4)
        for p in b.parts["J8"].pads:
            self.text(p["x"], p["y"], p["net"], 11, dy=31)
        xs = [p["x"] for p in b.parts["J8"].pads]
        self.text(sum(xs) / 2, b.parts["J8"].pads[0]["y"], "J8", 14,
                  bold=True, dy=-34)

    def signal(self, ref, p):
        """The name of a pad of a small connector."""
        net = p["net"]
        if ref == "J9":
            return "TAP"
        m = re.match(r"GPIO(\d+)_(.+)", net)
        if not m:
            return net
        name = m[2].replace("PDMINI_", "")
        return f"{name}, GPIO {int(m[1])}" if ref == "J6" else name

    def ports(self):
        """J1 and J2: the columns, and each row by position and GPIO."""
        b = self.b
        for ref in PORTS:
            part = b.parts[ref]
            top = min(p["y"] for p in part.pads)
            cols = sorted({round(p["x"], 2) for p in part.pads})
            self.text(cols[1], top, ref, 14, bold=True, dy=-54)
            for x, s in zip(cols, ("S", "+", "GND"), strict=True):
                self.text(x, top, s, 9.5, bold=True, dy=-22)
            for p, pos, gpio in b.rows(ref):
                label = f"GPIO {gpio}  {ref}-{pos}" if self.bottom \
                    else f"{ref}-{pos}  GPIO {gpio}"
                self.text(b.x1, p["y"], label, 11, ha="left", dx=10)

    def modules(self):
        """The names on and beside the modules."""
        b = self.b
        m1 = b.parts["M1"]
        for n, dy in ((1, -20), (20, -20), (21, 22), (40, 22)):
            p = m1.pad(n)
            self.text(p["x"], p["y"], str(n), 12.5, bold=True, dy=dy)
        rot = -90 if self.bottom else 90
        usb = (m1.pad(1)["y"] + m1.pad(40)["y"]) / 2
        self.text(m1.box[0], usb, "USB-C", 13, bold=True, rot=rot, dx=-14)
        self.text(m1.box[2], usb, "CAN", 13, bold=True, rot=90, dx=14)
        slot = [y for ln in b.lines for x, y in ln
                if b.x0 < x < b.x0 + 10 and b.y0 < y < b.y1]
        self.text(b.x0, (min(slot) + max(slot)) / 2, "USB-C", 13, bold=True,
                  rot=rot, dx=-19)
        for ref, out in (("M7", "OUT 5V"), ("M8", "+5V")):
            pads = b.parts[ref].pads
            for num, s, dy in (("1", "+15V", -25), ("4", out, 26)):
                two = [p for p in pads if p["num"] == num]
                self.text(sum(p["x"] for p in two) / 2, two[0]["y"], s, 9.5,
                          dy=dy)
            for num, dy in (("2", -25), ("5", 26)):
                two = [p for p in pads if p["num"] == num]
                self.text(sum(p["x"] for p in two) / 2, two[0]["y"], "GND",
                          9.5, dy=dy)
            en = b.parts[ref].pad(3)
            self.text(en["x"], en["y"], "EN", 9.5, ha="right", dx=-12)
        for p in b.parts["M6"].pads:
            if p["type"] == "thru_hole":
                self.text(p["x"], p["y"], p["net"], 11.5, ha="right", dx=-30)
        names = {"1": "VS", "2": "GND", "3": "SCL", "4": "SDA", "5": "PV",
                 "6": "CRI", "7": "WAR", "8": "TC", "15": "VPU"}
        m5 = b.parts["M5"]
        for p in m5.pads:
            if p["type"] != "thru_hole":
                continue
            if p["num"] not in names:           # shunt terminals
                self.lead(p["x"], p["y"], b.x1 + 0.6, p["y"])
                self.text(b.x1, p["y"], p["net"].removeprefix("VCC_"), 9.5,
                          ha="left", dx=11)
            elif abs(p["y"] - m5.pad(15)["y"]) < 0.01:     # the row at the top
                self.text(p["x"], p["y"], names[p["num"]], 10, dy=39)
            else:
                self.text(p["x"], p["y"], names[p["num"]], 9.5, ha="left",
                          dx=18)

    def png(self):
        """The picture as a PNG file."""
        self.draw()
        buf = io.BytesIO()
        self.fig.savefig(buf, format="png", dpi=100,
                         metadata={"Software": None})
        return buf.getvalue()


def main():
    """Print the table of J1 and J2; write or compare the pictures."""
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("--board", type=pathlib.Path,
                    default=HERE / "kicad" / "rbmod.kicad_pcb")
    ap.add_argument("--out", type=pathlib.Path, default=HERE / "images")
    ap.add_argument("--check", action="store_true")
    args = ap.parse_args()
    board = Board(args.board)
    for ref in PORTS:
        for p, pos, gpio in board.rows(ref):
            print(f"{ref}-{pos}  GPIO {gpio}  header pin {p['num']}"
                  f"{'  square' if p['shape'] == 'rect' else ''}")
    stale = 0
    for name, bottom in (("pads-top.png", False), ("pads-bottom.png", True)):
        data, path = View(board, bottom).png(), args.out / name
        if args.check:
            same = path.exists() and (
                mpimg.imread(io.BytesIO(data)).tolist()
                == mpimg.imread(path).tolist())
            print(f"{'ok' if same else 'differs'}  {name}")
            stale += not same
        else:
            path.write_bytes(data)
            print(f"wrote {path}")
    return 1 if stale else 0


if __name__ == "__main__":
    sys.exit(main())
