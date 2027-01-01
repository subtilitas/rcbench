"""The pictures of docs/FirstLinkage.md, drawn by gen_build_pictures.py.

first-linkage-levers and first-linkage-flow are drawn; the others are screens
of docs/img and docs/img/de that tools/render_ui.py writes, with numbers on
top.

SPDX-License-Identifier: MIT
"""

from __future__ import annotations

import math

from build_canvas import CARD, INK, MARK, SOFT, TITLE, Canvas
from first_servo_pictures import BLUE, SH, SW, Screen, legend, number
from matplotlib.patches import Polygon

GOOD, LITTLE = "#2e7d32", "#d32f2f"

# --- the three parts ---------------------------------------------------------

LEVERS = {
    "de": ("Die Teile des Gestänges",
           (("44%: zu wenig", "langes Servohorn, kurzes Ruderhorn"),
            ("98%: gut", "halbes Servohorn: das Servo dreht weiter")),
           (("Servohorn:", "der Hebel auf dem Servo."),
            ("Gestänge:", "die Stange zum Ruder."),
            ("Ruderhorn:", "der Hebel am Ruder.")),
           "Servo", "Ruder: 20° Ausschlag in beiden Bildern"),
    "en": ("The parts of the linkage",
           (("44%: too little", "long servo arm, short rudder horn"),
            ("98%: good", "half the servo arm: the servo turns further")),
           (("Servo arm:", "the lever on the servo."),
            ("Pushrod:", "the rod to the control surface."),
            ("Rudder horn:", "the lever on the control surface.")),
           "Servo", "Control surface: deflected by 20° in both pictures"),
}


def turned(x, y, length, deg):
    """The end of a lever that stands upright at 0° and turns right."""
    a = math.radians(deg)
    return x + length * math.sin(a), y - length * math.cos(a)


def linkage(c, y, arm, arm_deg, colour, servo):
    """A servo, its arm, the pushrod, the horn and the surface.

    Args:
        c: The canvas.
        y: The height of the servo's shaft and of the hinge, units.
        arm: The length of the servo arm, units.
        arm_deg: How far the servo has turned, °.
        colour: The color of the arc the servo turns.
        servo: The name of the servo.

    Returns:
        The middles of the arm, of the pushrod and of the horn.
    """
    sx, hx, horn = 420, 1080, 90
    c.rect(sx - 150, y - 34, 230, 110, "#c9d3dc", TITLE, 4, 10)
    c.text(sx - 130, y + 58, servo, 30, bold=True, colour=TITLE)
    c.rect(hx - 180, y - 16, 168, 32, "#c9d3dc", TITLE, 4, 6)
    tip = turned(hx, y, 360, 90 - 20)
    c.line([(hx, y), (hx + 360, y)], SOFT, 3, 0.5)
    c.line([(hx, y), tip], BLUE, 26)
    top = turned(hx, y, horn, -20)
    end = turned(sx, y, arm, -arm_deg)
    c.line([turned(sx, y, arm + 26, -d * arm_deg / 12)
            for d in range(-12, 13)], colour, 9)
    c.line([(sx, y), turned(sx, y, arm, 0)], SOFT, 3, 0.5)
    c.line([end, top], INK, 7)
    c.line([(sx, y), end], "#f57c00", 22)
    c.line([(hx, y), top], "#f57c00", 22)
    for x, at in ((sx, y), (hx, y)):
        c.disc(x, at, 15, "white", INK, 5)
    for x, at in (end, top):
        c.disc(x, at, 9, INK)
    return ((sx + end[0]) / 2, (y + end[1]) / 2), \
        ((end[0] + top[0]) / 2, (end[1] + top[1]) / 2), \
        ((hx + top[0]) / 2, (y + top[1]) / 2)


def levers(lang):
    """The same deflection with a long servo arm and with half of it."""
    title, heads, rows, servo, below = LEVERS[lang]
    c = Canvas(1600, 1120, title)
    for n, (arm, deg, colour) in enumerate(((150, 12, LITTLE),
                                            (75, 24, GOOD))):
        y = 90 + 380 * n
        c.rect(30, y, 1540, 350, "white", colour, 5, 14)
        c.text(60, y + 52, heads[n][0], 40, bold=True, colour=colour)
        c.text(60 + c.width(heads[n][0], 40, True) + 30, y + 50, heads[n][1],
               32, colour=INK, room=1480 - c.width(heads[n][0], 40, True))
        spots = linkage(c, y + 250, arm, deg, colour, servo)
        if n == 0:
            for i, (px, py) in enumerate(spots):
                number(c, px + (-58 if i != 1 else 0),
                       py + (54 if i == 1 else 0), i + 1)
    c.text(800, 872, below, 30, ha="center", colour=SOFT, room=1500)
    legend(c, 894, rows)
    return c


# --- the two screens ---------------------------------------------------------

STEPS = {
    "de": {
        "first-linkage-set": ("Den Lauf einstellen und starten", (
            ("PORT:", "hier steckt das Servo, zum Beispiel J1-1."),
            ("SERVO:", "KST/CHASERVO oder dein Hitec-Servo."),
            ("WINKEL:", "dein Winkelmodul."),
            ("1000us, 2000us:", "so weit soll das Ruder ausschlagen."),
            ("NULLPUNKT:", "antippen, wenn das Ruder gerade steht."),
            ("2s HALTEN:", "schaltet ein und startet."))),
        "first-linkage-result": ("Das Ergebnis lesen", (
            ("WEG GENUTZT:", "so viel von seinem Weg dreht das Servo."),
            ("SERVOHORN:", "kürzer machen. 0.5x heißt halb so lang."),
            ("RUDERHORN:", "oder dieses länger. 2.0x heißt doppelt so lang."),
            ("DANN:", "so viel nutzt das Ruder nach der Änderung."))),
    },
    "en": {
        "first-linkage-set": ("Set up the run and start it", (
            ("PORT:", "the servo is plugged in here, for example J1-1."),
            ("SERVO:", "KST/CHASERVO or your Hitec servo."),
            ("ANGLE:", "your angle node."),
            ("1000us, 2000us:", "how far the surface is to move."),
            ("ZERO:", "tap it while the surface stands straight."),
            ("HOLD 2s:", "switches on and starts."))),
        "first-linkage-result": ("Read the result", (
            ("TRAVEL USED:", "how much of its travel the servo turns."),
            ("SERVO ARM:", "make it shorter. 0.5x means half as long."),
            ("RUDDER HORN:", "or make this longer. 2.0x means twice as long."),
            ("THEN:", "what the surface uses after the change."))),
    },
}

MARKS = {
    "first-linkage-set": ("servo-rudder-auto-rbmod", (
        ((1092, 92), (1006, 92)), ((1092, 201), (1006, 201)),
        ((1092, 282), (1006, 265)), ((-68, 200), (18, 200)),
        ((-68, 320), (18, 320)), ((300, 580), (362, 545)))),
    "first-linkage-result": ("servo-rudder-auto-travel-rbmod", (
        ((590, 130), (646, 168)), ((590, 372), (646, 352)),
        ((590, 440), (646, 378)), ((1092, 300), (1010, 324)))),
}


def glance(what, lang):
    """A screen with its numbers and the line of each number below."""
    title, rows = STEPS[lang][what]
    name, marks = MARKS[what]
    k, top = 1.25, 90
    c = Canvas(1600, round(top + SH * k + 60 + 58 * len(rows)), title)
    screen = Screen(c, name, lang, (1600 - SW * k) / 2, top, k)
    for n, (disc, tip) in enumerate(marks):
        screen.mark(n + 1, disc, tip)
    legend(c, top + SH * k + 16, rows)
    return c


# --- what to do with the number ----------------------------------------------

FLOW = {
    "de": ("Was mache ich mit der Zahl?", "RUDER AUTO", "laufen lassen",
           "80% bis 100%?", "ja", "nein", "fertig",
           ("Ändere einen Hebel", "so, wie es auf dem Panel steht"),
           "noch einmal"),
    "en": ("What do I do with the number?", "RUDDER AUTO", "let it run",
           "80% to 100%?", "yes", "no", "done",
           ("Change one lever", "the way the panel says"), "once more"),
}


def flow(lang):
    """Run, look at the share, change one lever and run again."""
    title, run, run2, ask, yes, no, done, change, again = FLOW[lang]
    c = Canvas(1600, 860, title)
    c.disc(560, 118, 20, TITLE)
    c.arrow(560, 138, 560, 200, 6)
    c.rect(360, 204, 400, 124, CARD, MARK, 4, 12)
    c.text(560, 256, run, 36, bold=True, ha="center", room=380)
    c.text(560, 302, run2, 32, ha="center", room=380)
    c.arrow(560, 330, 560, 396, 6)
    c.ax.add_patch(Polygon([(560, 400), (860, 510), (560, 620), (260, 510)],
                           closed=True, fc="white", ec=TITLE,
                           lw=5 * c.k * 0.72, zorder=c._top()))
    c.text(560, 523, ask, 36, bold=True, ha="center", room=420)
    c.arrow(862, 510, 1180, 510, 6)
    c.text(1010, 490, yes, 34, bold=True, ha="center", colour=GOOD)
    c.disc(1222, 510, 38, "white", TITLE, 5)
    c.disc(1222, 510, 22, TITLE)
    c.text(1280, 522, done, 36, bold=True)
    c.arrow(560, 622, 560, 692, 6)
    c.text(590, 668, no, 34, bold=True, colour=LITTLE)
    c.rect(240, 696, 640, 124, CARD, MARK, 4, 12)
    c.text(560, 748, change[0], 36, bold=True, ha="center", room=620)
    c.text(560, 796, change[1], 32, ha="center", room=620)
    c.line([(238, 758), (120, 758), (120, 266), (330, 266)], MARK, 7)
    c.arrow(300, 266, 356, 266, 6)
    c.text(140, 236, again, 32, colour=INK, room=216)
    return c


PICTURES = {
    "first-linkage-levers": levers,
    "first-linkage-flow": flow,
    "first-linkage-set": lambda lang: glance("first-linkage-set", lang),
    "first-linkage-result": lambda lang: glance("first-linkage-result", lang),
}
