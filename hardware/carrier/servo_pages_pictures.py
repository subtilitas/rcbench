"""The pictures of the pages on SWEEP, TEST, LIMIT RUN and RUDDER.

Drawn by gen_build_pictures.py for docs/FirstSweep.md, FirstServoTest.md,
FirstLimitRun.md and FirstRudder.md.  Each page has the way to it with the
tile in a frame, a drawing of what the page is about, and its screens with
numbers.  The screens are files of docs/img that tools/render_ui.py writes:
a servo on J2-1 of the carrier.  The flows are in flow_pictures.py.

SPDX-License-Identifier: MIT
"""

from __future__ import annotations

import math

from build_canvas import CARD, INK, MARK, SOFT, TITLE, Canvas
from first_servo_pictures import (
    BLUE,
    HOME,
    RED,
    SERVO,
    legend,
    number,
    numbered,
    pair,
)
from matplotlib.patches import Polygon

GREEN, GREY, PINK = "#2e7d32", "#444444", "#c2187a"
HORN = ((380, 580), (440, 545))     # the number at the hold at the bottom

# --- the way to each page ----------------------------------------------------

# The tiles of the SERVO page, the panel's pixels.
TILES = {"SWEEP": (348, 176), "TEST": (686, 176), "LIMIT RUN": (10, 282),
         "RUDDER": (348, 282)}
NAMES = {"de": {"RUDDER": "RUDER"}, "en": {}}
WAY = {
    "de": ("So kommst du zu {}", "Startseite: SERVO antippen",
           "Seite SERVO: {} antippen"),
    "en": ("The way to {}", "Start page: tap SERVO", "SERVO page: tap {}"),
}


def way(tile, lang):
    """The start page and the SERVO page with the tile in a frame."""
    title, first, second = WAY[lang]
    name = NAMES[lang].get(tile, tile)
    c = Canvas(1600, 660, title.format(name))
    pair(c, lang, ((HOME, SERVO, first),
                   ("servo-hub-first-rbmod", (*TILES[tile], 328, 96),
                    second.format(name))))
    return c


# --- the screens with their numbers ------------------------------------------

STEPS = {
    "de": {
        "first-sweep-run": ("Das Servo von allein laufen lassen", (
            ("SWEEP", "antippen. Das Servo fährt hin und her."),
            ("Strom:", "Er soll bei jeder Fahrt etwa gleich sein."),
            ("SERVO AUS", "antippen, wenn du fertig bist."))),
        "first-sweep-options": ("Langsam und nicht zu weit", (
            ("Tempo:", "auf - tippen, bis 0.20 da steht."),
            ("Bereich:", "auf - tippen, bis 30 da steht."),
            ("SPEICHERN", "antippen."))),
        "first-test-ready": ("Vor dem Start von TEST", (
            ("J2-1", "muss hier stehen, denn dort steckt dein Servo."),
            ("Stufen:", "die Spannungen. 6.0V muss dein Servo vertragen."),
            ("Bereich:", "1100-1900us, wie ab Werk."),
            ("SERVO EIN + START", "2 Sekunden gedrückt halten."))),
        "first-test-run": ("TEST läuft", (
            ("Stufe 1 von 3:", "bei 4,8V. Darunter, was es gerade tut."),
            ("TEST BEENDEN", "bricht ab. Alles geht aus."))),
        "first-test-pass": ("Das Servo hat bestanden", (
            ("BESTANDEN", "in Grün."),
            ("Stellzeit:", "die längste Fahrt von Ende zu Ende."),
            ("Haltestrom:", "der Strom, wenn es nur die Stellung hält."),
            ("ATEST012:", "die Dateien. Den Bericht öffnest du auf LOGS."))),
        "first-test-fail": ("Das Servo hat nicht bestanden", (
            ("NICHT BESTANDEN", "in Rot."),
            (".TXT:", "der Bericht. Er nennt den Grund. Du öffnest ihn auf "
                      "LOGS."))),
        "first-limit-ready": ("Vor dem Start von LIMIT RUN", (
            ("J2-1", "muss hier stehen, denn dort steckt dein Servo."),
            ("NUR SUCHEN:", "Im Servo wird nichts verstellt."),
            ("SERVO EIN + START", "2 Sekunden gedrückt halten."))),
        "first-limit-found": ("Beide Enden gefunden", (
            ("Unteres Ende:", "Kürzer darf der Impuls nicht werden."),
            ("Oberes Ende:", "Länger darf er nicht werden."),
            ("GEFUNDEN:", "Das Servo ist auf beiden Seiten angestoßen."),
            ("GRAFIK", "zeigt den Strom als Kurve."))),
        "first-rudder-ready": ("RUDER vorbereiten", (
            ("Winkel:", "antippen und dein Winkelmodul wählen."),
            ("Länge:", "wie lang das Ruder ist, in Millimetern."),
            ("SET V", "ist die Spannung. Stelle 5,0V ein."),
            ("SERVO EIN", "2 Sekunden gedrückt halten."))),
        "first-rudder-live": ("Den Ausschlag ablesen", (
            ("NULLPUNKT", "antippen, solange das Ruder gerade steht."),
            ("1000us:", "ganz zur einen Seite."),
            ("2000us:", "ganz zur anderen Seite."),
            ("Ausschlag", "in Grad, so wie das Ruder jetzt steht."),
            ("Hinterkante:", "derselbe Ausschlag in Millimetern."),
            ("MAX", "merkt sich den größten Wert jeder Seite."))),
    },
    "en": {
        "first-sweep-run": ("Let the servo run on its own", (
            ("SWEEP:", "tap it. The servo runs back and forth."),
            ("Current:", "about the same on every movement."),
            ("DISARM", "(switch off): tap it when you are done."))),
        "first-sweep-options": ("Slowly and not too far", (
            ("Speed:", "tap - until it reads 0.20."),
            ("Range:", "tap - until it reads 30."),
            ("SAVE:", "tap it."))),
        "first-test-ready": ("Before TEST starts", (
            ("J2-1", "must stand here, because your servo is there."),
            ("Steps:", "the voltages. Your servo has to take 6.0V."),
            ("Range:", "1100-1900us, as from the factory."),
            ("ARM + START:", "hold it for 2 seconds."))),
        "first-test-run": ("TEST is running", (
            ("Step 1 of 3:", "at 4.8V. Below it, what the servo does."),
            ("STOP TEST", "ends it. Everything goes off."))),
        "first-test-pass": ("The servo has passed", (
            ("PASS", "in green."),
            ("Travel:", "the longest movement from end to end."),
            ("Hold:", "the current while it only holds its position."),
            ("ATEST012:", "the files. You open the report on LOGS."))),
        "first-test-fail": ("The servo has failed", (
            ("FAIL", "in red."),
            (".TXT:", "the report. It names the reason. You open it on "
                      "LOGS."))),
        "first-limit-ready": ("Before LIMIT RUN starts", (
            ("J2-1", "must stand here, because your servo is there."),
            ("SEARCH ONLY:", "nothing in the servo is changed."),
            ("ARM + START:", "hold it for 2 seconds."))),
        "first-limit-found": ("Both ends found", (
            ("Low end:", "the pulse must not get shorter."),
            ("High end:", "it must not get longer."),
            ("FOUND:", "the servo hit a stop on both sides."),
            ("GRAPH", "shows the current as a curve."))),
        "first-rudder-ready": ("Prepare RUDDER", (
            ("Angle:", "tap it and choose your angle node."),
            ("Length:", "how long the surface is, in millimeters."),
            ("SET V", "is the voltage. Set 5.0V."),
            ("ARM", "(switch on): hold it for 2 seconds."))),
        "first-rudder-live": ("Read the deflection", (
            ("ZERO:", "tap it while the surface is straight."),
            ("1000us:", "all the way to one side."),
            ("2000us:", "all the way to the other side."),
            ("Deflection", "in degrees, as the surface stands now."),
            ("Trailing edge:", "the same deflection in millimeters."),
            ("MAX", "keeps the largest value of each side."))),
    },
}

# The screen of each picture and, for each number, the disc and the tip.
MARKS = {
    "first-sweep-run": ("servo-sweep-first-rbmod", (
        ((590, 380), (652, 424)), ((362, 468), (420, 468)), HORN)),
    "first-sweep-options": ("servo-sweep-first-list-rbmod", (
        ((630, 170), (698, 170)), ((630, 240), (698, 240)),
        ((1092, 528), (1018, 528)))),
    "first-test-ready": ("servo-test-first-rbmod", (
        ((1092, 92), (1018, 92)), ((1092, 274), (1006, 291)),
        ((1092, 338), (1006, 321)), HORN)),
    "first-test-run": ("servo-test-first-run-rbmod", (
        ((-68, 308), (22, 308)), HORN)),
    "first-test-pass": ("servo-test-first-pass-rbmod", (
        ((-68, 250), (22, 284)), ((-68, 308), (22, 308)),
        ((-68, 366), (22, 334)), ((-68, 424), (22, 358)))),
    "first-test-fail": ("servo-test-first-fail-rbmod", (
        ((-68, 284), (22, 284)), ((-68, 366), (22, 358)))),
    "first-limit-ready": ("servo-limrun-first-rbmod", (
        ((1092, 92), (1018, 92)), ((1092, 201), (1006, 201)), HORN)),
    "first-limit-found": ("servo-limrun-first-found-rbmod", (
        ((-68, 178), (22, 184)), ((470, 290), (470, 218)),
        ((-68, 258), (16, 252)), ((572, 412), (572, 354)))),
    "first-rudder-ready": ("servo-rudder-first-rbmod", (
        ((1092, 201), (1006, 201)), ((580, 204), (522, 204)),
        ((586, 334), (644, 334)), HORN)),
    "first-rudder-live": ("servo-rudder-first-armed-rbmod", (
        ((-68, 334), (16, 326)), ((-68, 264), (16, 264)),
        ((578, 264), (522, 264)), ((-68, 106), (16, 118)),
        ((578, 124), (490, 124)), ((-68, 178), (16, 162)))),
}


# The English panel writes TRAVEL and HOLD on one line.
MARKS_EN = {
    "first-test-pass": ("servo-test-first-pass-rbmod", (
        ((-68, 250), (22, 284)), ((-68, 308), (22, 308)),
        ((340, 268), (300, 298)), ((-68, 366), (22, 334)))),
    "first-test-fail": ("servo-test-first-fail-rbmod", (
        ((-68, 284), (22, 284)), ((-68, 342), (22, 334)))),
}


def screen(what, lang):
    """A screen with its numbers and the line of each number below."""
    title, rows = STEPS[lang][what]
    marks = MARKS_EN.get(what, MARKS[what]) if lang == "en" else MARKS[what]
    return numbered(title, *marks, rows, lang)


# --- what a fault looks like -------------------------------------------------

FAULTS = {
    "de": ("So sieht es aus", (
        ("Sauber", "fährt gleichmäßig", "von Ende zu Ende"),
        ("Zahn defekt", "das Servohorn", "springt"),
        ("Poti verschlissen", "es zittert", "oder hakt")),
           "Die Linie ist das Servohorn: einmal hin und zurück, und noch "
           "einmal."),
    "en": ("This is how it looks", (
        ("Clean", "moves evenly", "from end to end"),
        ("Broken tooth", "the servo horn", "jumps"),
        ("Worn potentiometer", "it trembles", "or catches")),
           "The line is the servo horn: once there and back, and once "
           "more."),
}


def _clean(t):
    """The horn's place at t, 0 to 2 movements, -1 to 1."""
    return -math.cos(2 * math.pi * t)


def _tooth(t):
    """A tooth is missing: the horn slips where the weight is highest."""
    way = t % 1.0
    return _clean(t) - (0.62 * (1 - (way - 0.3) / 0.16)
                        if 0.3 < way < 0.46 else 0.0)


def _pot(t):
    """A worn track: trembling on one stretch, a stop and a jerk."""
    way = t % 1.0
    if 0.14 < way < 0.30:
        return _clean(t) + 0.17 * math.sin(2 * math.pi * 34 * way)
    if 0.66 < way < 0.76:
        return _clean(0.66)
    return _clean(t)


def faults(lang):
    """A servo that runs clean and two that do not, as lines over time."""
    title, rows, note = FAULTS[lang]
    c = Canvas(1200, 980, title)
    for n, ((head, *lines), fn, colour) in enumerate(
            zip(rows, (_clean, _tooth, _pot), (GREEN, RED, RED),
                strict=True)):
        y = 90 + 276 * n
        c.rect(24, y, 1152, 256, CARD, MARK, 3, 12)
        c.text(50, y + 84, head, 38, bold=True, colour=colour, room=442)
        for i, s in enumerate(lines):
            c.text(50, y + 138 + 48 * i, s, 36, room=430)
        c.rect(500, y + 20, 650, 216, "white", SOFT, 2, 6)
        c.line([(520 + 610 * i / 900, y + 128 - 84 * fn(i / 450))
                for i in range(901)], colour, 7)
    c.text(600, 952, note, 30, ha="center", colour=SOFT, room=1160)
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


# --- what TEST does ----------------------------------------------------------

STAIRS = {
    "de": ("Was TEST macht", "Spannung", "Zeit, zusammen etwa 3 Minuten",
           ("4,8V", "6,0V", "5,0V", "3,0V"), (
               ("4,8V:", "1 Minute hin und her"),
               ("6,0V:", "1 Minute hin und her"),
               ("5,0V abwärts:", "Wann bleibt es stehen?"))),
    "en": ("What TEST does", "Voltage", "Time, about 3 minutes in all",
           ("4.8V", "6.0V", "5.0V", "3.0V"), (
               ("4.8V:", "1 minute back and forth"),
               ("6.0V:", "1 minute back and forth"),
               ("5.0V downwards:", "when does it stand still?"))),
}


def stairs(lang):
    """The voltages of a run over its time."""
    title, volts, time, labels, rows = STAIRS[lang]
    c = Canvas(1200, 860, title)
    x0, floor, per = 110, 560, 150

    def at(v):
        """The height of a voltage."""
        return floor - (v - 2.7) * per * 0.86

    c.line([(x0, 120), (x0, floor), (1170, floor)], TITLE, 5)
    c.text(x0 + 16, 128, volts, 32, colour=SOFT)
    c.text(1170, floor + 42, time, 32, ha="right", colour=SOFT, room=800)
    way = [(x0 + 30, at(4.8)), (x0 + 330, at(4.8)), (x0 + 330, at(6.0)),
           (x0 + 630, at(6.0))]
    x = x0 + 630
    for i in range(11):
        v = 5.0 - 0.2 * i
        way += [(x, at(v)), (x + 36, at(v))]
        x += 36
    c.line(way, BLUE, 9)
    for s, px, v in ((labels[0], x0 + 90, 4.8), (labels[1], x0 + 390, 6.0),
                     (labels[2], x0 + 676, 5.0), (labels[3], x0 + 965, 3.3)):
        c.text(px, at(v) - 22, s, 34, bold=True, room=160)
    for n, (px, v) in enumerate(((x0 + 230, 4.8), (x0 + 530, 6.0),
                                 (x0 + 820, 3.7))):
        number(c, px, at(v) + 46, n + 1)
    legend(c, 628, rows)
    return c


# --- what LIMIT RUN looks for ------------------------------------------------

STOPS = {
    "de": ("Was LIMIT RUN sucht", "Servo", "Gestänge", "Ruder", "Anschlag",
           "Strom", "Mitte", "Weg des Servohorns",
           ("UNTERES ENDE", "OBERES ENDE"),
           "Stößt das Ruder an, steigt der Strom."),
    "en": ("What LIMIT RUN looks for", "Servo", "Pushrod", "Surface", "Stop",
           "Current", "Center", "Way of the servo horn",
           ("LOW END", "HIGH END"),
           "When the surface hits a stop, the current rises."),
}


def _turn(x, y, deg, points):
    """The points turned around x, y, where they are measured from."""
    a = math.radians(deg)
    return [(x + px * math.cos(a) + py * math.sin(a),
             y - px * math.sin(a) + py * math.cos(a)) for px, py in points]


def _flap(c, x, y, deg, fill, edge, long=330):
    """A control surface with its hinge at x, y, turned up by deg."""
    c.ax.add_patch(Polygon(
        _turn(x, y, deg, ((0, -34), (long, -5), (long, 5), (0, 34),
                          (-24, 18), (-24, -18))),
        closed=True, fc=fill, ec=edge, lw=4 * c.k * 0.72, zorder=c._top()))


def stops(lang):
    """A servo that moves a surface to its stops, and its current."""
    (title, servo, rod, surface, stop, amps, middle, travel, ends,
     note) = STOPS[lang]
    c = Canvas(1200, 1010, title)
    hx, hy = 690, 260
    # the fixed part, its two stops and the surface
    c.ax.add_patch(Polygon([(hx - 40, hy - 52), (40, hy - 70), (40, hy + 70),
                            (hx - 40, hy + 52)], closed=True, fc="#dfe7ee",
                           ec=TITLE, lw=4 * c.k * 0.72, zorder=c._top()))
    for deg in (24, -24):
        _flap(c, hx, hy, deg, "#eef4f9", SOFT)
    _flap(c, hx, hy, 0, "#8fd3ff", TITLE)
    for sign in (-1, 1):
        c.rect(hx + 22, hy + sign * 92 - 20, 130, 40, RED, TITLE, 3, 6)
    c.arrow(940, 420, hx + 156, hy + 100, 7)
    c.text(950, 446, stop, 36, bold=True, colour=RED, room=240)
    c.text(hx + 344, hy + 13, surface, 36, bold=True, room=160)
    # the servo, its horn and the pushrod
    c.rect(190, hy - 40, 170, 90, "#2f3b4a", "#111111", 3, 8)
    c.text(275, hy + 18, servo, 34, bold=True, ha="center", colour="white")
    c.line([(330, hy + 50), (330, hy + 130)], "#e2c77a", 20)
    c.line([(hx, hy), (hx, hy + 130)], "#e2c77a", 16)
    c.line([(330, hy + 122), (hx, hy + 122)], GREY, 8)
    c.disc(330, hy + 122, 10, GREY)
    c.disc(hx, hy + 122, 10, GREY)
    c.disc(hx, hy, 13, "white", TITLE, 4)
    c.text(510, hy + 172, rod, 34, ha="center", room=300)
    # the current over the way
    x0, x1, floor = 110, 1160, 880
    c.line([(x0, 520), (x0, floor), (x1, floor)], TITLE, 5)
    c.text(x0 + 16, 528, amps, 32, colour=SOFT)
    c.text(x1, floor + 42, travel, 32, ha="right", colour=SOFT, room=500)
    low, high, flat = 330, 960, floor - 60
    c.line([(low - 70, floor - 200), (low - 30, floor - 130), (low, flat),
            (high, flat), (high + 30, floor - 130), (high + 70,
                                                     floor - 200)], PINK, 10)
    for x, s in zip((low, high), ends, strict=True):
        c.line([(x, floor), (x, 634)], RED, 5)
        c.text(x, 620, s, 34, bold=True, ha="center", colour=RED, room=330)
    c.line([(645, floor - 24), (645, floor)], TITLE, 5)
    c.text(645, floor + 42, middle, 32, ha="center")
    c.text(600, 985, note, 36, bold=True, ha="center", room=1160)
    return c


# --- what RUDDER measures ----------------------------------------------------

THROW = {
    "de": ("Was RUDER misst", "Winkelmodul", "am Ruder festgeklemmt",
           "Ausschlag", "in Grad", "Hinterkante", "in Millimetern",
           "Länge: vom Scharnier bis zur Hinterkante"),
    "en": ("What RUDDER measures", "Angle node", "clipped to the surface",
           "Deflection", "in degrees", "Trailing edge", "in millimeters",
           "Length: from the hinge to the trailing edge"),
}


def throw(lang):
    """A surface turned up: its angle, its way and its length."""
    (title, node, clip, defl, deg_, edge, mm, length) = THROW[lang]
    c = Canvas(1200, 800, title)
    hx, hy, long, deg = 420, 480, 500, 24
    c.ax.add_patch(Polygon([(hx - 40, hy - 52), (30, hy - 64), (30, hy + 64),
                            (hx - 40, hy + 52)], closed=True, fc="#dfe7ee",
                           ec=TITLE, lw=4 * c.k * 0.72, zorder=c._top()))
    for i in range(18):
        x = hx + 30 * i
        c.line([(x, hy), (x + 16, hy)], SOFT, 4)
    _flap(c, hx, hy, deg, "#8fd3ff", TITLE, long)
    c.disc(hx, hy, 13, "white", TITLE, 4)
    box = _turn(hx, hy, deg, ((130, -104), (270, -96), (270, -24),
                              (130, -32)))
    c.ax.add_patch(Polygon(box, closed=True, fc="#2f3b4a", ec="#111111",
                           lw=3 * c.k * 0.72, zorder=c._top()))
    c.line(_turn(hx, hy, deg, ((126, -26), (126, 36), (190, 32))), BLUE, 12)
    c.text(40, 150, node, 38, bold=True, room=520)
    c.text(40, 198, clip, 34, room=520)
    c.arrow(330, 214, box[0][0] + 20, box[0][1] + 20, 7)
    # the angle
    r = 400
    c.line([(hx + r * math.cos(math.radians(a)),
             hy - r * math.sin(math.radians(a))) for a in range(0, deg + 1)],
           RED, 7)
    c.text(hx + 130, hy + 74, defl, 38, bold=True, colour=RED, room=330)
    c.text(hx + 130, hy + 120, deg_, 34, room=330)
    c.arrow(hx + 300, hy + 44, hx + r * 0.985, hy - 60, 7)
    # the trailing edge's way
    tx, ty = _turn(hx, hy, deg, ((long, 0),))[0]
    bar = tx + 44
    c.line([(bar, ty), (bar, hy)], GREEN, 8)
    for y in (ty, hy):
        c.line([(bar - 18, y), (bar + 18, y)], GREEN, 8)
    c.text(1180, 190, edge, 38, bold=True, ha="right", colour=GREEN,
           room=420)
    c.text(1180, 238, mm, 34, ha="right", room=420)
    # its length
    y = 690
    c.line([(hx, y), (hx + long, y)], INK, 5)
    for x in (hx, hx + long):
        c.line([(x, y - 16), (x, y + 16)], INK, 5)
    c.text(600, 760, length, 34, ha="center", room=1160)
    return c


PICTURES = {
    "first-sweep-faults": faults, "first-sweep-load": load,
    "first-test-stairs": stairs, "first-limit-stops": stops,
    "first-rudder-throw": throw,
    "first-sweep-way": lambda lang: way("SWEEP", lang),
    "first-test-way": lambda lang: way("TEST", lang),
    "first-limit-way": lambda lang: way("LIMIT RUN", lang),
    "first-rudder-way": lambda lang: way("RUDDER", lang),
    **{name: lambda lang, name=name: screen(name, lang) for name in MARKS},
}
