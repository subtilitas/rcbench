"""The pictures of docs/FirstServo.md, drawn by gen_build_pictures.py.

docs/Servo.md shows first-servo-ports too, and first-servo-pins; the pages of
the two programmers show first-servo-program.

The screens are the files of docs/img and docs/img/de that tools/render_ui.py
writes, so a changed screen shows as a changed picture here.  Numbers and
arrows are a layer on top; an arrow comes from the side on which it crosses no
other control.

SPDX-License-Identifier: MIT
"""

from __future__ import annotations

import pathlib

from build_canvas import CARD, INK, MARK, TITLE, Canvas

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
    "de": ("Wohin mit dem Servo?", "Ausgang XT60", "Eingang USB-C",
           ("Spannungsversorgung", "(Steckernetzteil)")),
    "en": ("Where does the servo go?", "XT60 output", "USB-C input",
           ("power supply", "(USB-C charger)")),
}


def ports(lang):
    """The closed case from the front with both connectors named."""
    title, xt60, usb, feed = PORTS[lang]
    c = Canvas(1600, 1226, title)
    top, cut = 80, (0, 90, 1600, 840)
    c.image(PARTS / "bench_ports.png", 0, top, cut[2], cut[3], cut)
    down = top - cut[1]
    for s, x, y, tip in ((xt60, 60, 790, (220, 642)),
                         (usb, 330, 780, (500, 600))):
        c.line([(x + 110, y - 32), (tip[0], tip[1] + down)], INK, 3)
        c.text(x, y, s, 30)
    for i, s in enumerate(feed):
        c.text(330, 818 + 34 * i, s, 26)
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


PINS = {
    "de": ("So herum, bei J1 und J2 gleich",
           (("oben: Impuls (Signal)", "orange, gelb oder weiß"),
            ("Mitte: +", "rot"),
            ("unten: Minus", "braun oder schwarz"))),
    "en": ("This way round, the same on J1 and J2",
           (("top: signal", "orange, yellow or white"),
            ("middle: +", "red"),
            ("bottom: minus", "brown or black"))),
}
# In bench_ports_plug.png: the 3 wires at the plug, and the places 1 and 4.
WIRES = ((112, 174), (112, 232), (106, 288))
PLACES = (194, 379)


def pins(lang):
    """A plug on place 1 of a connector and what is where."""
    title, rows = PINS[lang]
    c = Canvas(1600, 760, title)
    x, y, k = 760, 140, 1.7
    c.image(PARTS / "bench_ports_plug.png", x, y, 440 * k, 350 * k)
    for i in range(4):
        c.text(x + (PLACES[0] + (PLACES[1] - PLACES[0]) * i / 3) * k, y - 14,
               str(i + 1), 44, bold=True, ha="center", colour=BLUE)
    for i, (colour, (head, s), (px, py)) in enumerate(
            zip(("#f39c12", RED, "#5d3a1a"), rows, WIRES, strict=True)):
        at = 230 + 180 * i
        c.arrow(620, at + 65, x + px * k, y + py * k, 8)
        c.rect(30, at, 600, 130, CARD, MARK, 4, 12)
        c.rect(52, at + 30, 70, 70, colour, "white", 3, 8)
        c.text(146, at + 58, head, 38, bold=True, room=470)
        c.text(146, at + 104, s, 34, room=470)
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


def pair(c, lang, screens, y=0, first=1):
    """Two small screens side by side, the tile to tap in a frame.

    Args:
        c: The canvas.
        lang: The language of the screens.
        screens: (file, tile, heading) of the first and of the second.
        y: How far down from the top of the canvas the pair starts.
        first: The number of the first screen.
    """
    k = 0.72
    for n, (x, (name, tile, head)) in enumerate(
            zip((20, 1580 - SW * k), screens, strict=True)):
        number(c, x + 30, y + 118, n + first)
        c.text(x + 72, y + 130, head, 32, bold=True, colour=TITLE, room=660)
        Screen(c, name, lang, x, y + 170, k).frame(*tile)
    c.arrow(764, y + 400, 838, y + 400, 9)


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


# --- the steps on LIVE -------------------------------------------------------

STEPS = {
    "de": {
        "arm": ("Das Servo einschalten", (
            ("SICHER", "heißt: An der RCbench ist alles aus."),
            ("J2-1", "muss hier stehen, denn da kommt dein Servo hin."),
            ("SET V", "ist die Spannung. Stelle 5,0V ein."),
            ("SERVO EIN", "2 Sekunden gedrückt halten."))),
        "live": ("Das Servo manuell bewegen", (
            ("SERVO EIN", "in Rot: Das Servo kann sich bewegen."),
            ("Hier ziehen,", "nach oben oder unten. Das Servo geht mit."),
            ("Strom:", "beim Fahren hoch, im Stand wieder runter."),
            ("SERVO AUS", "antippen, wenn du fertig bist."),
            ("STOP", "drücken, wenn etwas nicht stimmt."))),
    },
    "en": {
        "arm": ("Switch the servo on", (
            ("SAFE", "means at rest: the servo gets no signal."),
            ("J2-1", "must stand here, because your servo goes there."),
            ("SET V", "is the voltage. Set 5.0V."),
            ("ARM", "(switch on): hold it for 2 seconds."))),
        "live": ("Move the servo from the panel", (
            ("ARMED", "in red means: switched on."),
            ("Drag here,", "up or down. The servo follows."),
            ("Current:", "up while it moves, down again at rest."),
            ("DISARM", "(switch off): tap it when you are done."),
            ("STOP:", "press it when something is wrong."))),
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
}


def steps(what, lang):
    """A screen with its numbers and the line of each number below."""
    title, rows = STEPS[lang][what]
    return numbered(title, *MARKS[what], rows, lang)


def numbered(title, name, marks, rows, lang):
    """A screen with its numbers and the line of each number below.

    Args:
        title: The picture's title.
        name: The screen's file.
        marks: For each number the disc and the tip, the panel's pixels.
        rows: For each number the bold words and the rest of its line.
        lang: The language of the screen.

    Returns:
        The canvas.
    """
    k, top = 1.25, 90
    if any(disc[1] < 0 for disc, _ in marks):
        top = 160
    c = Canvas(1600, round(top + SH * k + 60 + 58 * len(rows)), title)
    screen = Screen(c, name, lang, (1600 - SW * k) / 2, top, k)
    for n, (disc, tip) in enumerate(marks):
        screen.mark(n + 1, disc, tip)
    legend(c, top + SH * k + 16, rows)
    return c


PICTURES = {
    "first-servo-plugged": lambda lang: plugged("servo", lang),
    "first-servo-ports": ports,
    "first-servo-program": lambda lang: plugged("program", lang),
    "first-servo-pins": pins,
    "first-servo-way": way,
    "first-servo-supply": lambda lang: once("supply", lang),
    "first-servo-outputs": lambda lang: once("outputs", lang),
    "first-servo-arm": lambda lang: steps("arm", lang),
    "first-servo-live": lambda lang: steps("live", lang),
}
