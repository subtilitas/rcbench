"""The pictures of docs/FirstServo.md, drawn by gen_build_pictures.py.

docs/Servo.md shows first-servo-ports, the pages of the two programmers show
first-servo-program.

The screens are the files of docs/img and docs/img/de that tools/render_ui.py
writes, so a changed screen shows as a changed picture here.  Numbers and
arrows are a layer on top; an arrow comes from the side on which it crosses no
other control.

SPDX-License-Identifier: MIT
"""

from __future__ import annotations

import math
import pathlib

from build_canvas import CARD, INK, MARK, SOFT, TITLE, Canvas
from matplotlib.patches import Polygon

ROOT = pathlib.Path(__file__).resolve().parents[2]
IMG = ROOT / "docs" / "img"
PARTS = ROOT / "hardware" / "mechanical" / "renders" / "parts"

BLUE, RED, DARK = "#1565c0", "#d32f2f", "#2b2b2b"
SW, SH = 1024, 600              # the panel's pixels


class Screen:
    """A screen of the panel on a canvas; points are the panel's pixels."""

    def __init__(self, c, name, lang, x, y, k):
        """Draw docs/img/NAME.png at x, y, k canvas units a pixel."""
        self.c, self.x, self.y, self.k = c, x, y, k
        path = IMG / ("de" if lang == "de" else "") / f"{name}.png"
        c.image(path, x, y, SW * k, SH * k)

    def at(self, px, py):
        """A pixel of the panel as a place on the canvas."""
        return self.x + px * self.k, self.y + py * self.k

    def mark(self, n, disc, tip):
        """Number n at disc with an arrow to tip, both the panel's pixels."""
        self.c.arrow(*self.at(*disc), *self.at(*tip), 6)
        number(self.c, *self.at(*disc), n)

    def frame(self, x, y, w, h):
        """A frame around a tile."""
        k = self.k
        self.c.rect(self.x + x * k - 5, self.y + y * k - 5, w * k + 10,
                    h * k + 10, edge=MARK, line=8, round_=10)


def number(c, x, y, n):
    """A large disc with a number, legible at half the size."""
    c.disc(x, y, 27, fill=BLUE, edge="white", line=3)
    c.text(x, y + 12, str(n), 34, bold=True, ha="center", colour="white")


def legend(c, y, rows, first=1):
    """The lines below a screen, numbered from first; y is the card's top."""
    c.rect(30, y, c.w - 60, 26 + 58 * len(rows), CARD, MARK, 3, 12)
    for i, (head, s) in enumerate(rows):
        at = y + 43 + 58 * i
        number(c, 74, at, i + first)
        c.pair(120, at + 11, head, s, 30, c.w - 190)


# --- where the plug goes -----------------------------------------------------

# The two connectors of the case as every picture of it names them, J2 first:
# seen from the front it is the left one.
SOCKETS = {
    "de": (("Servo-Port (J2)", "Servos bewegen und prüfen",
            "Spannung einstellbar"),
           ("Programmierport (J1)", "Einstellungen im Servo ändern",
            "immer 5V")),
    "en": (("Servo port (J2)", "move and test servos",
            "adjustable voltage"),
           ("Programming port (J1)", "change settings in the servo",
            "always 5V")),
}

# The connectors in the renders of the closed case, their pixels: the middle
# of each row in bench_ports.png, and of the enlarged rows of
# bench_ports_rows.png the part to show and the pins 1 and 4.
ROWS = ((1020, 756), (1201, 796))
BIG = (((40, 40, 260, 200), (90, 230)), ((390, 115, 270, 200), (448, 598)))

PORTS = {
    "de": ("Wohin mit dem Servo?", "Ausgang XT60", "Eingang USB-C"),
    "en": ("Where does the servo go?", "XT60 output", "USB-C input"),
}


def ports(lang):
    """The closed case from the front with both connectors named."""
    title, xt60, usb = PORTS[lang]
    c = Canvas(1600, 1226, title)
    top, cut = 80, (0, 90, 1600, 840)
    c.image(PARTS / "bench_ports.png", 0, top, cut[2], cut[3], cut)
    down = top - cut[1]
    for s, x, y, tip in ((xt60, 60, 790, (220, 642)),
                         (usb, 330, 850, (500, 600))):
        c.line([(x + 110, y - 32), (tip[0], tip[1] + down)], INK, 3)
        c.text(x, y, s, 30)
    for n, (head, first, second) in enumerate(SOCKETS[lang]):
        x, y, w = 20 + 790 * n, 940, 770
        (px, py), (part, (one, four)) = ROWS[n], BIG[n]
        c.arrow((620, 1230)[n], y, px, py + down + 58, 8)
        c.rect(x, y, w, 270, CARD, MARK, 4, 12)
        c.image(PARTS / "bench_ports_rows.png", x + 20, y + 58, part[2],
                part[3], part)
        for i in range(4):
            c.text(x + 20 + one - part[0] + (four - one) * i / 3, y + 46,
                   str(i + 1), 34, bold=True, ha="center", colour=BLUE)
        at = x + part[2] + 40
        room = x + w - at - 10
        c.text(at, y + 96, head, 34, bold=True, room=room)
        c.text(at, y + 150, first, 28, room=room)
        c.text(at, y + 196, second, 28, room=room)
    return c


PLUG = {
    "de": ("Hier kommt das Servo hin: J2, ganz links",
           "J2 von vorn", "Signal", "orange, gelb oder weiß",
           "Plus", "rot", "Minus", "braun oder schwarz"),
    "en": ("The servo goes here: J2, far left",
           "J2 from the front", "Signal",
           "orange, yellow or white", "Plus", "red", "Minus",
           "brown or black"),
}


def plug(lang):
    """J2 in the case and enlarged, with the plug of the servo."""
    title, front, sig, sig_c, plus, plus_c, minus, minus_c = PLUG[lang]
    c = Canvas(1600, 800, title)
    x, y, q, cut = 30, 90, 0.6, (0, 90, 1600, 900)
    c.image(PARTS / "bench_ports.png", x, y, cut[2] * q, cut[3] * q, cut)
    spots = [(x + px * q, y + (py - cut[1]) * q) for px, py in ROWS]
    for (head, s, _), bx, start, (px, py) in zip(
            SOCKETS[lang], (30, 520), (420, 760), spots, strict=True):
        c.arrow(start, 670, px, py + 42, 6)
        c.rect(bx, 670, 470, 96, CARD, MARK, 3, 10)
        c.text(bx + 235, 710, head, 30, bold=True, ha="center", room=450)
        c.text(bx + 235, 748, s, 27, ha="center", room=450)
    c.rect(spots[0][0] - 38, spots[0][1] - 36, 76, 72, edge=MARK, line=6,
           round_=6)
    # J2 enlarged in a frame of the same colour: 4 places of 3 pins each
    bx, by, w, pitch = 1030, 160, 540, 125
    c.rect(bx, by, w, 330, "#dfe5ea", MARK, 6, 14)
    c.text(bx + w / 2, by - 22, front, 32, bold=True, ha="center",
           room=w)
    colours = ("#f39c12", RED, "#5d3a1a")
    for i in range(4):
        px = bx + 82 + i * pitch
        if i == 0:
            c.rect(px - 40, by + 62, 80, 236, "#1f2429", "#000000", 3, 10)
        for j, colour in enumerate(colours):
            py = by + 104 + j * 76
            if i == 0:
                c.rect(px - 24, py - 24, 48, 48, colour, "white", 3, 6)
            else:
                c.rect(px - 15, py - 15, 30, 30, "#c9a23a", "#7a5f14", 3, 3)
        c.text(px, by + 44, str(i + 1), 32, bold=True, ha="center",
               colour=TITLE if i == 0 else SOFT)
    for j, (head, s) in enumerate(((sig, sig_c), (plus, plus_c),
                                   (minus, minus_c))):
        y0 = by + 400 + j * 66
        c.rect(bx, y0 - 34, 46, 46, colours[j], "white", 3, 6)
        c.pair(bx + 64, y0, head, s, 30, w - 64)
    return c


# A servo plugged into place 1 of a connector: the render, the connector as
# its index in SOCKETS, and in the render's pixels the start and the tip of
# the arrow to the plug, the tip of the arrow to its signal wire and the upper
# left corner of the label of that wire.
PLUGGED = {
    "program": ("bench_ports_servo_j1.png", 1, (1290, 130), (1290, 392),
                (1226, 470), (786, 480)),
    "servo": ("bench_ports_servo_j2.png", 0, (1060, 130), (1048, 342),
              (1006, 408), (580, 290)),
}
PLUGGED_TEXT = {
    "de": (("Das Servo steckt im Servo-Port",
            "Das Servo steckt im Programmierport"),
           "Platz 1, ganz links", "Signal nach oben",
           "orange, gelb oder weiß"),
    "en": (("The servo sits in the servo port",
            "The servo sits in the programming port"),
           "place 1, far left", "Signal on top", "orange, yellow or white"),
}


def plugged(what, lang):
    """The closed case with a servo on place 1 of one connector."""
    render, n, start, tip, wire, (x, y) = PLUGGED[what]
    titles, left, signal, colours = PLUGGED_TEXT[lang]
    c = Canvas(1600, 1280, titles[n])
    c.image(PARTS / render, 0, 80, 1600, 1200)
    c.arrow(start[0], start[1] + 80, tip[0], tip[1] + 80, 8)
    c.rect(start[0] - 230, start[1] - 22, 460, 104, CARD, MARK, 4, 10)
    c.text(start[0], start[1] + 20, SOCKETS[lang][n][0], 32, bold=True,
           ha="center", room=440)
    c.text(start[0], start[1] + 62, left, 30, ha="center", room=440)
    y += 80
    c.arrow(x + 370, y + 52, wire[0], wire[1] + 80, 8)
    c.rect(x, y, 380, 104, CARD, MARK, 4, 10)
    c.text(x + 190, y + 42, signal, 32, bold=True, ha="center", room=360)
    c.text(x + 190, y + 84, colours, 30, ha="center", room=360)
    return c


# --- the way to a page -------------------------------------------------------

HOME = "overview"
SERVO, SUPPLY, SETUP = (263, 70, 243, 255), (516, 70, 243, 255), \
    (769, 335, 243, 255)

WAY = {
    "de": ("So kommst du zu LIVE", "Startseite: SERVO antippen",
           "Seite SERVO: LIVE antippen"),
    "en": ("The way to LIVE", "Start page: tap SERVO",
           "SERVO page: tap LIVE"),
}


def pair(c, lang, screens):
    """Two small screens side by side, the tile to tap in a frame.

    Args:
        c: The canvas.
        lang: The language of the screens.
        screens: (file, tile, heading) of the first and of the second.
    """
    k = 0.72
    for n, (x, (name, tile, head)) in enumerate(
            zip((20, 1580 - SW * k), screens, strict=True)):
        number(c, x + 30, 118, n + 1)
        c.text(x + 72, 130, head, 32, bold=True, colour=TITLE, room=660)
        Screen(c, name, lang, x, 170, k).frame(*tile)
    c.arrow(764, 400, 838, 400, 9)


def way(lang):
    """The start page and the SERVO page."""
    title, first, second = WAY[lang]
    c = Canvas(1600, 660, title)
    pair(c, lang, ((HOME, SERVO, first),
                   ("servo-hub-first-rbmod", (10, 176, 328, 96), second)))
    return c


# --- the two settings made once ----------------------------------------------

ONCE = {
    "de": {
        "supply": ("Das Netzteil freigeben", "Startseite: SUPPLY antippen",
                   "SUPPLY: OPTIONEN antippen", (
                       ("PD mini", "auf EIN stellen. Die Zeile steht weit "
                                   "unten in der Liste."),
                       ("SPEICHERN", "antippen."))),
        "outputs": ("Den Platz J2-1 anmelden", "Startseite: SETUP antippen",
                    "SETUP: OUTPUTS antippen", (
                        ("PROTOKOLL", "antippen und SERVO PWM wählen."),
                        ("J2-1", "antippen. Das Kästchen ist dann "
                                 "gefüllt."))),
    },
    "en": {
        "supply": ("Enable the supply unit", "Start page: tap SUPPLY",
                   "SUPPLY: tap OPTIONS", (
                       ("PD mini:", "set it to ON. The row is far down in "
                                    "the list."),
                       ("SAVE:", "tap it."))),
        "outputs": ("Assign the place J2-1", "Start page: tap SETUP",
                    "SETUP: tap OUTPUTS", (
                        ("PROTOCOL:", "tap it and choose SERVO PWM."),
                        ("J2-1:", "tap it. Its box is filled then."))),
    },
}

# The tile on the start page, the second screen with its tile, the third with
# the disc and the tip of the numbers 3 and 4.
ONCE_SCREENS = {
    "supply": (SUPPLY, "supply-first-rbmod", (686, 504, 328, 48),
               "supply-first-list-rbmod",
               (((1092, 254), (984, 254)), ((760, 580), (800, 545)))),
    "outputs": (SETUP, "setup-rbmod", (686, 69, 328, 129),
                "outputs-first-rbmod",
                (((-68, 136), (18, 136)), ((215, 240), (326, 122)))),
}


def once(what, lang):
    """The way to a page in small and the page itself with what to set."""
    title, first, second, rows = ONCE[lang][what]
    tile, name, second_tile, page, marks = ONCE_SCREENS[what]
    k, top = 1.25, 640
    c = Canvas(1600, round(top + SH * k + 176), title)
    pair(c, lang, ((HOME, tile, first), (name, second_tile, second)))
    screen = Screen(c, page, lang, (1600 - SW * k) / 2, top, k)
    for n, (disc, tip) in enumerate(marks):
        screen.mark(n + 3, disc, tip)
    legend(c, top + SH * k + 16, rows, 3)
    return c


# --- the steps on LIVE and SWEEP ---------------------------------------------

STEPS = {
    "de": {
        "arm": ("Das Servo einschalten", (
            ("SAFE", "heißt Ruhezustand: Das Servo bekommt kein Signal."),
            ("J2-1", "muss hier stehen, denn da kommt dein Servo hin."),
            ("SET V", "ist die Spannung. Stelle 5,0V ein."),
            ("ARM", "(einschalten) 2 Sekunden gedrückt halten."))),
        "live": ("Das Servo von Hand bewegen", (
            ("ARMED", "in Rot heißt: eingeschaltet."),
            ("Hier ziehen,", "nach oben oder unten. Das Servo geht mit."),
            ("Strom:", "beim Fahren hoch, im Stand wieder runter."),
            ("DISARM", "(ausschalten) antippen, wenn du fertig bist."),
            ("STOP", "drücken, wenn etwas nicht stimmt."))),
        "sweep": ("Das Servo von allein laufen lassen", (
            ("SWEEP", "antippen. Das Servo fährt hin und her."),
            ("Strom:", "Er soll bei jeder Fahrt etwa gleich sein."),
            ("DISARM", "(ausschalten) antippen, wenn du fertig bist."))),
    },
    "en": {
        "arm": ("Switch the servo on", (
            ("SAFE", "means at rest: the servo gets no signal."),
            ("J2-1", "must stand here, because your servo goes there."),
            ("SET V", "is the voltage. Set 5.0V."),
            ("ARM", "(switch on): hold it for 2 seconds."))),
        "live": ("Move the servo by hand", (
            ("ARMED", "in red means: switched on."),
            ("Drag here,", "up or down. The servo follows."),
            ("Current:", "up while it moves, down again at rest."),
            ("DISARM", "(switch off): tap it when you are done."),
            ("STOP:", "press it when something is wrong."))),
        "sweep": ("Let the servo run on its own", (
            ("SWEEP:", "tap it. The servo runs back and forth."),
            ("Current:", "about the same on every movement."),
            ("DISARM", "(switch off): tap it when you are done."))),
    },
}

# The screen of each picture and, for each number, the disc and the tip.
MARKS = {
    "arm": ("servo-first-rbmod", (
        ((684, -42), (684, 14)), ((1092, 92), (1006, 92)),
        ((586, 312), (646, 306)), ((400, 580), (440, 545)))),
    "live": ("servo-first-armed-rbmod", (
        ((664, -42), (664, 14)), ((345, 135), (462, 198)),
        ((362, 468), (420, 468)), ((400, 580), (440, 545)),
        ((980, -42), (960, 14)))),
    "sweep": ("servo-sweep-first-rbmod", (
        ((590, 380), (652, 424)), ((362, 468), (420, 468)),
        ((400, 580), (440, 545)))),
}


def steps(what, lang):
    """A screen with its numbers and the line of each number below."""
    title, rows = STEPS[lang][what]
    name, marks = MARKS[what]
    k, top = 1.25, 90
    if any(disc[1] < 0 for disc, _ in marks):
        top = 160
    c = Canvas(1600, round(top + SH * k + 60 + 58 * len(rows)), title)
    screen = Screen(c, name, lang, (1600 - SW * k) / 2, top, k)
    for n, (disc, tip) in enumerate(marks):
        screen.mark(n + 1, disc, tip)
    legend(c, top + SH * k + 16, rows)
    return c


# --- the test under load -----------------------------------------------------

LOAD = {
    "de": ("Servo unter Last prüfen", "Tisch", "Schraubzwinge", "Servo",
           "1,5", "Liter", "Volle Flasche = 1,5kg", "Loch bei",
           ("3kg·cm", "7,5kg·cm", "15kg·cm"),
           ("Unter der Stellkraft aus", "dem Datenblatt bleiben."),
           "Füße weg von der Flasche"),
    "en": ("Check a servo under load", "Table", "Clamp", "Servo",
           "1.5", "liters", "Full bottle = 1.5kg", "Hole at",
           ("3kg·cm", "7.5kg·cm", "15kg·cm"),
           ("Stay below the torque", "in the data sheet."),
           "Keep your feet away from the bottle"),
}


def bottle(c, x, y):
    """A full bottle; x is its center, y the top of its cap."""
    c.rect(x - 17, y, 34, 24, "#2277cc", round_=4)
    turn = [math.radians(10 * i) for i in range(10)]
    right = [(14, 24), *((14 + 42 * math.sin(a), 110 - 68 * math.cos(a))
                         for a in turn),
             *((40 + 16 * math.cos(a), 284 + 16 * math.sin(a))
               for a in turn)]
    outline = [(x + a, y + b) for a, b in right]
    outline += [(x - a, y + b) for a, b in reversed(right)]
    c.ax.add_patch(Polygon(outline, closed=True, fc="#bfe3fb", ec="#2277cc",
                           lw=4 * c.k * 0.72, zorder=c._top()))


def load(lang):
    """A servo clamped to a table lifts a bottle of water."""
    (title, table, clamp, servo, amount, unit, full, hole, torques, below,
     feet) = LOAD[lang]
    c = Canvas(1400, 1000, title)
    c.rect(0, 430, 520, 46, "#b98a5a", "#5b3f22", 3)
    c.rect(70, 476, 50, 474, "#a5784b", "#5b3f22", 3)
    c.text(150, 560, table, 30, colour="#5b3f22")
    c.rect(190, 396, 400, 34, "#e6c795", "#7a5a30", 3)
    grey = "#444444"
    c.line([(336, 478), (336, 590)], "#777777", 12)
    c.line([(345, 520), (300, 520), (300, 340), (360, 340), (360, 396)],
           grey, 18)
    c.rect(340, 386, 40, 10, grey)
    c.rect(318, 476, 36, 10, grey)
    c.rect(306, 590, 60, 16, "#cc3333", round_=6)
    for i, colour in enumerate(("#ee8800", "#cc3333", "#663311")):
        c.line([(380, 330 + 16 * i), (430, 330 + 16 * i)], colour, 5)
    c.rect(430, 296, 190, 100, "#2f3b4a", "#111111", 3, 8)
    c.text(455, 355, servo, 28, colour="white")
    # the horn's lever: a hole every cm, cm canvas units apart
    cx, cy, cm = 590, 346, 46

    def ray(deg, r):
        """A point r units from the shaft."""
        a = math.radians(deg)
        return cx + r * math.cos(a), cy + r * math.sin(a)

    for deg, edge, fill in ((-28, "#e2d9b8", "#fff1c9"),
                            (28, "#e2d9b8", "#fff1c9"),
                            (0, "#8a6a00", "#ffd34d")):
        end = ray(deg, 10 * cm + 25)
        for width, colour in ((40, edge), (34, fill)):
            c.line([ray(deg, 0), end], colour, width)
            c.disc(*end, width / 2, colour)
    for i in range(2, 11):
        c.disc(cx + i * cm, cy, 7, "white", "#8a6a00", 3)
    c.disc(cx, cy, 17, "#dddddd", "#333333", 4)
    for i in (2, 5, 10):
        c.text(cx + i * cm, cy - 36, f"{i}cm", 28, ha="center")
    # the way of the sweep
    red, r = "#d32222", 570
    c.line([ray(d, r) for d in range(-24, 25)], red, 8)
    for end, way_ in ((-24, -1), (24, 1)):
        x, y = ray(end + 3.2 * way_, r)
        c.ax.add_patch(Polygon([(x, y), ray(end, r - 20), ray(end, r + 20)],
                               closed=True, fc=red, ec="none",
                               zorder=c._top()))
    c.text(1180, 358, "SWEEP", 36, bold=True, colour=red, room=210)
    x = cx + 5 * cm
    c.line([(x, cy + 4), (x, 610)], "#333333", 4)
    bottle(c, x, 606)
    c.text(x, 782, amount, 34, bold=True, ha="center", colour="#112244")
    c.text(x, 820, unit, 28, ha="center", colour="#112244")
    c.text(920, 640, full, 31, bold=True, room=460)
    for i, (n, s) in enumerate(zip((2, 5, 10), torques, strict=True)):
        c.text(920, 692 + 42 * i, f"{hole} {n}cm:", 29, room=250)
        c.text(1190, 692 + 42 * i, s, 29, room=200)
    for i, s in enumerate(below):
        c.text(920, 834 + 36 * i, s, 28, room=460)
    c.text(205, 300, clamp, 28)
    c.line([(300, 310), (320, 332)], INK, 3)
    c.line([(0, 950), (1400, 950)], "#999999", 4)
    c.text(890, 934, feet, 27, colour="#aa0000", room=500)
    return c


PICTURES = {
    "first-servo-plugged": lambda lang: plugged("servo", lang),
    "first-servo-ports": ports,
    "first-servo-program": lambda lang: plugged("program", lang),
    "first-servo-plug": plug,
    "first-servo-way": way,
    "first-servo-supply": lambda lang: once("supply", lang),
    "first-servo-outputs": lambda lang: once("outputs", lang),
    "first-servo-arm": lambda lang: steps("arm", lang),
    "first-servo-live": lambda lang: steps("live", lang),
    "first-servo-sweep": lambda lang: steps("sweep", lang),
    "first-servo-load": load,
}
