"""The plans of the menus: which page leads where and what it is for.

Drawn by gen_build_pictures.py.  menu-plan-start is the start page with its
tiles, menu-plan-servo the SERVO page with its own.  A box carries the name as
the panel shows it in that language, the text in the second color beside it
says what the page is for.  test_gen_build_pictures.py compares the names with
the panel's sources.

SPDX-License-Identifier: MIT
"""

from __future__ import annotations

from build_canvas import CARD, INK, MARK, SOFT, TITLE, Canvas
from matplotlib.patches import Polygon

WORDS = "#1565c0"               # what a page is for
TRUNK, LEFT, WIDE = 84, 150, 410    # the line down, the boxes and their width
RIGHT, END = LEFT + WIDE + 30, 1576     # the texts beside the boxes
TOP, ONCE = 84, 438             # heights: a box on the way, the frame
PORTS = {"j2": "#2e7d32", "j1": "#7b1fa2", "node": "#a14a00"}

# --- SERVO -------------------------------------------------------------------

SERVO = {
    "de": {
        "title": "Der Plan von SERVO",
        "once": ("Vorher einmal, für den", "Alle Seiten mit dieser Marke "
                 "brauchen es, die anderen nicht.", (
            (("SUPPLY", "OPTIONEN", "PD mini: EIN", "SPEICHERN"),
             "gibt J2 seine Spannung"),
            (("SETUP", "OUTPUTS", "SERVO PWM", "J2-1"),
             "sagt, was an J2 steckt: Servo oder Motorregler, hier ein "
             "Servo"))),
        "top": (("rcbench", "die Startseite"),
                ("SERVO", "Servos bewegen, prüfen, einstellen")),
        "groups": (
            ("Zum Anfangen", (
                ("LIVE", "Servo manuell bewegen", "j2"),
                ("SWEEP", "Servo fährt von allein hin und her", "j2"))),
            ("Prüfen und messen", (
                ("TEST", "bei mehreren Spannungen prüfen", "j2"),
                ("LIMIT RUN", "finden, wo das Servo anstößt", "j2"))),
            ("Servo einstellen", (
                ("MODELL", "alle Servos eines Modells einstellen", "j1"),
                ("KST", "Servos von KST und Chaservo", "j1"),
                ("HITEC", "Servos von Hitec", "j1"))),
            ("Mit Zusatzgerät", (
                ("RUDER", "Ausschlag messen, mit Winkelmodul", "j2"),
                ("RUDER AUTO", "Ausschlag und Gestänge einstellen, mit Winkelmodul",
                 "j1"),
                ("SERVO MODUL", "9 weitere Servos, ohne Kabel", "node"))),
            ("Die Taste unten rechts", (
                ("OPTIONEN", "Servotyp, Name und Etikett", ""),))),
        "ports": {"j2": ("Servo-Port", "J2"),
                  "j1": ("Programmier-", "port J1"),
                  "node": ("am Servo", "Modul")},
        "plug": "Hier steckt das Servo:",
        "back": "Zurück: links oben auf den Namen der Seite tippen.",
    },
    "en": {
        "title": "The plan of SERVO",
        "once": ("Once before, for the", "All pages with this mark need it, "
                 "the others do not.", (
            (("SUPPLY", "OPTIONS", "PD mini: ON", "SAVE"),
             "gives J2 its voltage"),
            (("SETUP", "OUTPUTS", "SERVO PWM", "J2-1"),
             "says what is in J2: servo or speed controller, here a "
             "servo"))),
        "top": (("rcbench", "the start page"),
                ("SERVO", "move, test and set up servos")),
        "groups": (
            ("To begin with", (
                ("LIVE", "move a servo from the panel", "j2"),
                ("SWEEP", "servo runs back and forth alone", "j2"))),
            ("Test and measure", (
                ("TEST", "test a servo at several voltages", "j2"),
                ("LIMIT RUN", "find where the servo hits a stop", "j2"))),
            ("Set up a servo", (
                ("PLANE", "set up all servos of a model", "j1"),
                ("KST", "servos from KST and Chaservo", "j1"),
                ("HITEC", "servos from Hitec", "j1"))),
            ("With an extra device", (
                ("RUDDER", "measure the deflection, with the angle node",
                 "j2"),
                ("RUDDER AUTO", "set deflection and linkage, with the angle node",
                 "j1"),
                ("SERVO NODE", "9 more servos, without a cable", "node"))),
            ("The button at the bottom right", (
                ("OPTIONS", "servo type, name and label", ""),))),
        "ports": {"j2": ("Servo port", "J2"), "j1": ("Programming", "port J1"),
                  "node": ("on the", "servo node")},
        "plug": "The servo goes here:",
        "back": "Back: tap the name of the page at the top left.",
    },
}

# --- the start page ----------------------------------------------------------

START = {
    "de": {
        "title": "Der Plan der Startseite",
        "top": ("rcbench", "die Startseite"),
        "once": ("Vorher einmal: SETUP > OUTPUTS:",
                 "was an J2 steckt, für MOTOR & ESC und SERVO"),
        "tiles": (
            ("MOTOR & ESC", "Motor laufen lassen, Motorregler einstellen",
             ("LIVE", "PROGRAMMIEREN", "OPTIONEN")),
            ("SERVO", "Servos bewegen, prüfen, einstellen",
             ("MODELL", "LIVE", "SWEEP", "TEST", "LIMIT RUN", "RUDER",
              "RUDER AUTO", "KST", "HITEC", "SERVO MODUL", "OPTIONEN")),
            ("SUPPLY", "Spannung einstellen, Gerät versorgen",
             ("OPTIONEN",)),
            ("LOGS", "gespeicherte Messungen ansehen",
             ("FILES", "WI-FI", "OPTIONEN")),
            ("RECEIVER", "sehen, was der Empfänger ausgibt",
             ("KANÄLE", "ROHDATEN", "ZUORDNEN")),
            ("BALANCE", "Propeller auswuchten, mit Auswuchtmodul",
             ("WUCHTEN", "PRÜFGESTELL", "FLUGMODELL")),
            ("SETUP", "die RCbench einrichten",
             ("PANEL", "SENSORS", "OUTPUTS", "SD CARD", "WI-FI", "WIRELESS",
              "UPDATES", "IOMCU", "LAYOUT"))),
        "inside": "Darin:",
        "back": "Zurück: links oben auf den Namen der Seite tippen.",
    },
    "en": {
        "title": "The plan of the start page",
        "top": ("rcbench", "the start page"),
        "once": ("Once before: SETUP > OUTPUTS:",
                 "what is in J2, for MOTOR & ESC and SERVO"),
        "tiles": (
            ("MOTOR & ESC", "run a motor, set up its speed controller",
             ("LIVE", "PROGRAM", "OPTIONS")),
            ("SERVO", "move, test and set up servos",
             ("PLANE", "LIVE", "SWEEP", "TEST", "LIMIT RUN", "RUDDER",
              "RUDDER AUTO", "KST", "HITEC", "SERVO NODE", "OPTIONS")),
            ("SUPPLY", "set a voltage, feed a device",
             ("OPTIONS",)),
            ("LOGS", "look at saved measurements",
             ("FILES", "WI-FI", "OPTIONS")),
            ("RECEIVER", "see what the receiver puts out",
             ("CHANNELS", "RAW DATA", "MAPPING")),
            ("BALANCE", "balance a propeller, with the balance node",
             ("BALANCE", "TEST RIG", "AIRCRAFT")),
            ("SETUP", "set up RCbench",
             ("PANEL", "SENSORS", "OUTPUTS", "SD CARD", "WI-FI", "WIRELESS",
              "UPDATES", "IOMCU", "LAYOUT"))),
        "inside": "Inside:",
        "back": "Back: tap the name of the page at the top left.",
    },
}


def head(c, x, y, tip, down=False):
    """The head of an arrow with its tip at x, y.

    Args:
        c: The canvas.
        x: The tip's place, units.
        y: The same downwards.
        tip: The length of the head, units.
        down: Whether it points down instead of right.
    """
    side = tip * 0.55
    points = ([(x, y), (x - side, y - tip), (x + side, y - tip)] if down
              else [(x, y), (x - tip, y - side), (x - tip, y + side)])
    c.ax.add_patch(Polygon(points, closed=True, fc=TITLE, ec="none",
                           zorder=c._top()))


def box(c, x, y, h, name, fill="white"):
    """A page: its name in a box WIDE units wide."""
    c.rect(x, y, WIDE, h, fill, TITLE, 4, 8)
    c.text(x + WIDE / 2, y + h / 2 + 15, name, 42, bold=True, ha="center",
           colour=TITLE, room=WIDE - 24)


def words(c, x, y, h, s, room):
    """What a page is for, on one or two lines from x on."""
    first, comma, rest = s.partition(", ")
    lines = [s] if c.width(s, 36) <= room else \
        [first + comma.strip(), rest] if comma else c.wrap(s, 36, room)
    at = y + h / 2 + 13 - 22 * (len(lines) - 1)
    for line in lines:
        c.text(x, at, line, 36, colour=WORDS, room=room)
        at += 44


def top(c, y, page):
    """A page on the way, with its words; where its box ends."""
    name, what = page
    box(c, 30, y, TOP, name)
    words(c, 30 + WIDE + 30, y, TOP, what, END - RIGHT)
    return y + TOP


def mark(c, x, y, h, port, lines):
    """The mark of a port, END - 1330 units wide."""
    w = END - 1330
    c.rect(x, y, w, h, PORTS[port], round_=12)
    for i, line in enumerate(lines):
        c.text(x + w / 2, y + 36 + 34 * i, line, 29, bold=True, ha="center",
               colour="white", room=w - 10)


def once(c, y, plan):
    """What the servo port needs once: two ways of pages, each with its why.

    Returns:
        Where the frame ends.
    """
    title, note, ways = plan["once"]
    c.rect(LEFT, y, END - LEFT, ONCE, "#eef6ee", PORTS["j2"], 5, 12)
    c.text(LEFT + 24, y + 58, title, 36, bold=True, colour=INK, room=560)
    mark(c, LEFT + 24 + c.width(title, 36, True) + 20, y + 10, 84, "j2",
         plan["ports"]["j2"])
    at = y + 116
    for names, why in ways:
        for n, name in enumerate(names):
            x = LEFT + 24 + 348 * n
            c.rect(x, at, 300, 66, "white", TITLE, 3, 8)
            c.text(x + 150, at + 45, name, 33, bold=True, ha="center",
                   colour=TITLE, room=284)
            if n:
                c.line([(x - 48, at + 33), (x - 16, at + 33)], TITLE, 5)
                head(c, x, at + 33, 20)
        c.text(LEFT + 24, at + 106, why, 32, colour=WORDS, room=1380)
        at += 134
    c.text(LEFT + 24, at + 30, note, 32, colour=INK, room=1380)
    return y + ONCE


def branch(c, y):
    """An arrow from the line down to a box."""
    c.line([(TRUNK, y), (LEFT - 18, y)], TITLE, 6)
    head(c, LEFT, y, 24)


def back(c, y, text):
    """How to get back, with the field the panel shows at the top left."""
    c.rect(24, y, 1552, 84, CARD, MARK, 3, 10)
    c.ax.add_patch(Polygon(
        [(44, y + 16), (150, y + 16), (168, y + 34), (168, y + 68),
         (62, y + 68), (44, y + 50)], closed=True, fc="#00e5ff", ec=TITLE,
        lw=1.5, zorder=c._top()))
    c.ax.add_patch(Polygon([(92, y + 42), (116, y + 27), (116, y + 57)],
                           closed=True, fc=TITLE, ec="none",
                           zorder=c._top()))
    c.text(196, y + 54, text, 36, bold=True, room=1360)


def servo(lang):
    """The SERVO page: its tiles in the order in which they are needed."""
    plan = SERVO[lang]
    groups, h, pitch = plan["groups"], 88, 104
    rows = sum(len(group) for _, group in groups)
    first = 92 + TOP + 34           # the frame of what is done once
    second = first + ONCE + 48      # SERVO itself
    y = second + TOP + 20
    c = Canvas(1600, y + 74 * len(groups) + pitch * rows + 122,
               plan["title"])
    start = top(c, 92, plan["top"][0])
    c.line([(TRUNK, start), (TRUNK, second - 18)], TITLE, 6)
    head(c, TRUNK, second, 22, down=True)
    branch(c, first + 149)
    below = once(c, first, plan)
    c.line([(300, below), (300, second - 18)], TITLE, 6)
    head(c, 300, second, 22, down=True)
    start = top(c, second, plan["top"][1])
    c.text(END, y + 42, plan["plug"], 28, ha="right", colour=SOFT, room=480)
    ends = []
    for n, (title, group) in enumerate(groups):
        c.text(LEFT, y + 44, title, 36, bold=True, colour=INK, room=900)
        y += 62
        for name, what, port in group:
            box(c, LEFT, y, h, name, CARD if n == 0 else "white")
            words(c, RIGHT, y, h, what, (1306 if port else END) - RIGHT)
            if port:
                mark(c, 1330, y + 2, h - 4, port, plan["ports"][port])
            ends.append(y + h / 2)
            y += pitch
        y += 12
    c.line([(TRUNK, start), (TRUNK, ends[-1] + 3)], TITLE, 6)
    for end in ends:
        branch(c, end)
    back(c, y + 14, plan["back"])
    return c


def listed(c, first, pages):
    """The names of pages in lines; a name is not split at a line's end."""
    lines = [first]
    for n, page in enumerate(pages):
        word = page + ("," if n + 1 < len(pages) else "")
        if c.width(f"{lines[-1]} {word}", 32) > END - RIGHT:
            lines.append(word)
        else:
            lines[-1] += f" {word}"
    return lines


def start_page(lang):
    """The start page: each tile, what it is for and the pages in it."""
    plan = START[lang]
    ruler = Canvas(1600, 100, plan["title"])
    tiles = [(name, what, listed(ruler, plan["inside"], pages))
             for name, what, pages in plan["tiles"]]
    c = Canvas(1600, 400 + sum(96 + 38 * len(pages) for *_, pages in tiles),
               plan["title"])
    start, y, ends = top(c, 92, plan["top"]), 296, []
    c.rect(LEFT, 204, END - LEFT, 64, "#eef6ee", PORTS["j2"], 4, 10)
    c.pair(LEFT + 20, 248, *plan["once"], 31, END - LEFT - 40)
    for name, what, pages in tiles:
        box(c, LEFT, y, 88, name)
        c.text(RIGHT, y + 40, what, 36, colour=WORDS, room=END - RIGHT)
        for i, line in enumerate(pages):
            c.text(RIGHT, y + 84 + 38 * i, line, 32, colour=INK,
                   room=END - RIGHT)
        ends.append(y + 44)
        y += 96 + 38 * len(pages)
    c.line([(TRUNK, start), (TRUNK, ends[-1] + 3)], TITLE, 6)
    for end in ends:
        branch(c, end)
    back(c, y, plan["back"])
    return c


PICTURES = {"menu-plan-start": start_page, "menu-plan-servo": servo}
