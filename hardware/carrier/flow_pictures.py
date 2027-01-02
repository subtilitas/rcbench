"""The flows of the beginner's pages, drawn by gen_build_pictures.py.

FLOWS has those of SERVO.  The linkage, the format of the card and the bus
sensor keep their texts with their other pictures and draw them with flow().

A flow has five signs and no other: the dot where it begins, boxes for what
you do, arrows, a diamond for a question and the ring where it ends.  The
arrow down from a diamond is Yes, the one to the right is No; what follows a No
ends in a ring of its own or goes back to a box on the left.  A second question
on the right has its Yes down too, and its No leads to the next box on the
left.

SPDX-License-Identifier: MIT
"""

from __future__ import annotations

from build_canvas import INK, TITLE, Canvas
from matplotlib.patches import Polygon

WIDE = 1240                     # the picture's width, units
MAIN, SIDE, BACK = 385, 965, 1214   # the two columns, the way back
BOX, NO_BOX, HALF = 590, 450, 320   # the widths, half a diamond's
TALL = 120                      # half a diamond's height
GAP = 70                        # an arrow's length between two signs
NEXT, NEXT_HALF, NEXT_TALL = 1000, 225, 170  # a second question after a No
YES, NO = "#2e7d32", "#b3261e"

ANSWERS = {"de": ("Ja", "Nein"), "en": ("Yes", "No")}

# A step is ("do", lines) or ("ask", lines, boxes after No, back): back is
# None for a ring after them, else the number of the step to go on with.  A
# fifth part is a second question after the boxes, with the box after its Yes.
FLOWS = {
    "sweep": {
        "de": ("Ist mein Servo in Ordnung?", (
            ("do", ("Servo anstecken,", "SWEEP starten")),
            ("ask", ("Fährt es sauber,", "ohne Wackler?"), (
                ("Es springt: ein Zahn.", "Es zittert oder hakt:",
                 "das Poti."),), None),
            ("do", ("Wasserflasche", "anhängen")),
            ("ask", ("Hebt es sie, ohne", "zu springen?"), (
                ("Es springt: ein Zahn.", "Es bleibt stehen:",
                 "weniger Wasser."),), None),
            ("do", ("Das Servo ist", "in Ordnung")))),
        "en": ("Is my servo all right?", (
            ("do", ("Plug the servo in,", "start SWEEP")),
            ("ask", ("Does it run clean,", "no wobble?"), (
                ("It jumps: a tooth.", "It trembles or catches:",
                 "the potentiometer."),), None),
            ("do", ("Hang the water", "bottle on")),
            ("ask", ("Does it lift it", "without a jump?"), (
                ("It jumps: a tooth.", "It stops: take",
                 "less water."),), None),
            ("do", ("The servo is", "all right")))),
    },
    "test": {
        "de": ("Hat mein Servo bestanden?", (
            ("do", ("Servohorn frei,", "TEST starten")),
            ("ask", ("Steht nach 3min", "BESTANDEN da?"), (
                ("NICHT BESTANDEN:", "Grund im Ergebnis",
                 "lesen, Servohorn frei,",
                 "TEST noch einmal"),), None,
             (("Wieder nicht", "bestanden?"),
              ("Mit einem gleichen", "Servo vergleichen.", "Besteht nur das",
               "andere: nicht einbauen"))),
            ("do", ("Das Servo ist in", "Ordnung. Schreibe",
                    "die Werte auf.")))),
        "en": ("Did my servo pass?", (
            ("do", ("Servo horn free,", "start TEST")),
            ("ask", ("After 3min, does", "it say PASS?"), (
                ("FAIL: read the reason", "in the result, free the",
                 "horn, run TEST again"),), None,
             (("Again", "no PASS?"),
              ("Compare it with one", "of the same type.",
               "Only the other passes:", "do not install yours"))),
            ("do", ("The servo is all", "right. Write the", "values down.")))),
    },
    "limit": {
        "de": ("Stößt mein Servo an?", (
            ("do", ("LIMIT RUN starten",)),
            ("ask", ("Steht dort", "GEFUNDEN?"), (
                ("FREI: Es stößt nicht an.", "ABGEBROCHEN: Grund",
                 "lesen, neu starten"),), None),
            ("ask", ("Beide Enden weit", "weg von 1500us?"), (
                ("Meist klemmt das", "Gestänge: leichtgängig", "machen"),), 0),
            ("do", ("Beide Werte im", "Sender einstellen")))),
        "en": ("Does my servo hit a stop?", (
            ("do", ("Start LIMIT RUN",)),
            ("ask", ("Does it say", "FOUND?"), (
                ("FREE: it hits nothing.", "ABORTED: read the",
                 "reason, start again"),), None),
            ("ask", ("Both ends far", "from 1500us?"), (
                ("Usually the linkage", "jams: make it move", "freely"),), 0),
            ("do", ("Set both values in", "the transmitter")))),
    },
    "rudder": {
        "de": ("Passt mein Ausschlag?", (
            ("do", ("1000us und 2000us", "antippen")),
            ("ask", ("Ändert sich", "der Winkel?"), (
                ("Modul-Achse von X", "auf Y stellen"),), 0),
            ("ask", ("Ist er so groß,", "wie du willst?"), (
                ("Das Gestänge in ein", "anderes Loch hängen"),), 0),
            ("do", ("Grad und mm", "aufschreiben")))),
        "en": ("Is my throw right?", (
            ("do", ("Tap 1000us", "and 2000us")),
            ("ask", ("Does the", "angle change?"), (
                ("Set Node axis", "from X to Y"),), 0),
            ("ask", ("Is it as large", "as you want?"), (
                ("Hang the pushrod", "into another hole"),), 0),
            ("do", ("Write degrees and", "mm down")))),
    },
}


def _tall(lines, size):
    """The height of a box with these lines."""
    return 44 + round(size * 1.3) * len(lines)


def _arrow(c, points):
    """A line through the points with its head on the last one."""
    (x0, y0), (x1, y1) = points[-2:]
    dx, dy = (x1 > x0) - (x1 < x0), (y1 > y0) - (y1 < y0)
    c.line([*points[:-1], (x1 - 14 * dx, y1 - 14 * dy)], TITLE, 6)
    c.ax.add_patch(Polygon(
        [(x1, y1), (x1 - 26 * dx - 15 * dy, y1 - 26 * dy - 15 * dx),
         (x1 - 26 * dx + 15 * dy, y1 - 26 * dy + 15 * dx)], closed=True,
        fc=TITLE, ec="none", zorder=c._top()))


def _lines(c, x, mid, lines, size, room):
    """Centered lines around mid."""
    step = round(size * 1.3)
    first = mid - step * (len(lines) - 1) / 2 + size * 0.36
    for i, s in enumerate(lines):
        c.text(x, first + step * i, s, size, bold=True, ha="center",
               colour=INK, room=room)


def _box(c, x, y, w, lines, size):
    """A box with its top at y; where it ends."""
    h = _tall(lines, size)
    c.rect(x - w / 2, y, w, h, "white", TITLE, 5, 26)
    _lines(c, x, y + h / 2, lines, size, w - 30)
    return y + h


def _ring(c, x, y):
    """The end, its top at y; where it ends."""
    c.disc(x, y + 34, 32, "white", TITLE, 6)
    c.disc(x, y + 34, 20, TITLE)
    return y + 68


def _no(c, y, boxes, back, to):
    """What follows a No, from a diamond whose middle is y.

    Args:
        c: The canvas.
        y: The diamond's middle.
        boxes: The lines of each box.
        back: Whether the last box leads back instead of into a ring.
        to: Where the way back arrives, the y of a box's middle.

    Returns:
        Where it ends.
    """
    at, start = y + 92, [(MAIN + HALF, y), (SIDE, y)]
    for lines in boxes:
        _arrow(c, [*start, (SIDE, at)])
        mid = at + _tall(lines, 31) / 2
        at = _box(c, SIDE, at, NO_BOX, lines, 31)
        start, at = [(SIDE, at)], at + GAP - 10
    if back:
        _arrow(c, [(SIDE + NO_BOX / 2, mid), (BACK, mid), (BACK, to),
                   (MAIN + BOX / 2, to)])
        return at
    _arrow(c, [*start, (SIDE, at)])
    return _ring(c, SIDE, at)


def _diamond(c, x, mid, half, lines, size):
    """A question around x and mid; half is half its width and height."""
    wide, tall = half
    c.ax.add_patch(Polygon(
        [(x, mid - tall), (x + wide, mid), (x, mid + tall), (x - wide, mid)],
        closed=True, fc="#fff6df", ec="#e09b00", lw=7 * c.k * 0.72,
        zorder=c._top()))
    _lines(c, x, mid, lines, size, 1.45 * wide)


def _second(c, y, boxes, question, answers):
    """Boxes after a No, then a second question and the box after its Yes.

    Args:
        c: The canvas.
        y: The middle of the first question.
        boxes: The lines of each box.
        question: The lines of the second question and of the box after Yes.
        answers: The words for Yes and No.

    Returns:
        The middle of the second question, and where the column ends.
    """
    at, start = y + 92, [(MAIN + HALF, y), (NEXT, y)]
    for lines in boxes:
        _arrow(c, [*start, (NEXT, at)])
        at = _box(c, NEXT, at, NO_BOX, lines, 31)
        start, at = [(NEXT, at)], at + GAP - 10
    _arrow(c, [*start, (NEXT, at)])
    mid = at + NEXT_TALL
    _diamond(c, NEXT, mid, (NEXT_HALF, NEXT_TALL), question[0], 28)
    at = mid + NEXT_TALL
    _arrow(c, [(NEXT, at), (NEXT, at + GAP)])
    c.text(NEXT + 26, at + 46, answers[0], 38, bold=True, colour=YES)
    at = _box(c, NEXT, at + GAP, NO_BOX, question[1], 31)
    _arrow(c, [(NEXT, at), (NEXT, at + GAP - 10)])
    _arrow(c, [(NEXT - NEXT_HALF, mid), (MAIN + BOX / 2, mid)])
    c.text(MAIN + BOX / 2 + 16, mid - 24, answers[1], 38, bold=True,
           colour=NO)
    return mid, _ring(c, NEXT, at + GAP - 10)


def _draw(c, lang, steps):
    """The flow on the canvas; where it ends."""
    yes, no = ANSWERS[lang]
    c.disc(MAIN, 118, 24, TITLE)
    y, mids, side, low, label, join = 142, [], 0, 0, None, None
    for step in steps:
        top = y + GAP
        if step[0] == "ask":
            top = max(top, side + 24 - TALL)
        elif join:
            top, join = join - _tall(step[1], 38) / 2, None
        _arrow(c, [(MAIN, y), (MAIN, top)])
        if label:
            c.text(MAIN + 26, y + 46, label, 38, bold=True, colour=YES)
        label = None
        if step[0] == "do":
            mids.append(top + _tall(step[1], 38) / 2)
            y = _box(c, MAIN, top, BOX, step[1], 38)
            continue
        mid = top + TALL
        mids.append(mid)
        _diamond(c, MAIN, mid, (HALF, TALL), step[1], 36)
        c.text(MAIN + HALF + 20, mid - 18, no, 38, bold=True, colour=NO)
        if len(step) > 4:
            join, side = _second(c, mid, step[2], step[4], (yes, no))
        else:
            side = _no(c, mid, step[2], step[3] is not None,
                       mids[step[3]] if step[3] is not None else 0)
        low, y, label = max(low, side), mid + TALL, yes
    _arrow(c, [(MAIN, y), (MAIN, y + GAP)])
    return max(low, _ring(c, MAIN, y + GAP))


def flow(texts, lang):
    """One flow: drawn once to measure it, then on a canvas of its height.

    Args:
        texts: The title and the steps in each language, as in FLOWS.
        lang: The language.
    """
    title, steps = texts[lang]
    tall = _draw(Canvas(WIDE, 2000, title), lang, steps)
    c = Canvas(WIDE, round(tall) + 30, title)
    _draw(c, lang, steps)
    return c


PICTURES = {
    "first-sweep-flow": lambda lang: flow(FLOWS["sweep"], lang),
    "first-test-flow": lambda lang: flow(FLOWS["test"], lang),
    "first-limit-flow": lambda lang: flow(FLOWS["limit"], lang),
    "first-rudder-flow": lambda lang: flow(FLOWS["rudder"], lang),
}
