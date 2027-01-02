"""The pictures of docs/FirstBusSensor.md.

gen_build_pictures.py draws them: where the sensor goes, the way to its page
on the panel, and what to do when no value comes, as an activity diagram: dot,
box, arrow, diamond and ring.  The screens are those of docs/img and
docs/img/de that tools/render_ui.py writes.

SPDX-License-Identifier: MIT
"""

from __future__ import annotations

from build_canvas import CARD, INK, MARK, TITLE, Canvas
from first_servo_pictures import (
    BIG,
    BLUE,
    HOME,
    PARTS,
    RED,
    SETUP,
    SH,
    SW,
    Screen,
    legend,
    pair,
)
from matplotlib.patches import Polygon

ORANGE, BROWN = "#f39c12", "#5d3a1a"

# --- where the sensor goes ---------------------------------------------------

PLUG = {
    "de": ("So misst der Sensor mit", "Akku", "Sensor", "Strom + Spannung",
           "Motorregler", "Programmierport (J1)", "Platz 1, ganz links",
           (("Impuls (S.Port),", "kommt nach oben"),
            ("+ (rot),", "5V, falls benötigt"),
            ("Minus,", "kommt nach unten")),
           "Oben fließt der Strom für den Motor durch den Sensor.",
           "Unten sagt der Sensor der RCbench, was er misst."),
    "en": ("This is how the sensor measures", "Battery", "Sensor",
           "current + voltage", "ESC", "Programming port (J1)",
           "place 1, far left",
           (("Signal (S.Port),", "goes on top"),
            ("+ (red),", "5V, if needed"),
            ("Minus,", "goes to the bottom")),
           "At the top the motor's current flows through the sensor.",
           "At the bottom the sensor tells the RCbench what it measures."),
}


def plug(lang):
    """The battery, the sensor and the ESC in a row; three wires to J1."""
    (title, akku, sensor, both, esc, port, place, wires, above,
     below) = PLUG[lang]
    c = Canvas(1600, 1010, title)
    for x, w, name, fill in ((40, 300, akku, "#2e7d32"),
                             (560, 360, sensor, "#3b6ea5"),
                             (1180, 380, esc, "#2f3b4a")):
        c.rect(x, 110, w, 170, fill, "#111111", 4, 14)
        c.text(x + w / 2, 190 if name == sensor else 208, name, 38,
               bold=True, ha="center", colour="white", room=w - 20)
    c.text(740, 240, both, 29, ha="center", colour="white", room=340)
    for a, b in ((340, 560), (920, 1180)):
        c.line([(a, 160), (b, 160)], RED, 16)
        c.line([(a, 230), (b, 230)], "#222222", 16)
    part, (one, four) = BIG[1]
    k, x, y = 1.4, 1190, 522
    c.rect(1170, 350, 410, 480, CARD, MARK, 4, 12)
    c.text(1375, 394, port, 30, bold=True, ha="center", room=390)
    c.text(1375, 436, place, 30, bold=True, ha="center", colour=BLUE,
           room=390)
    c.image(PARTS / "bench_ports_rows.png", x, y, part[2] * k, part[3] * k,
            part)
    at = [x + (one - part[0] + (four - one) * i / 3) * k for i in range(4)]
    for i, px in enumerate(at):
        c.text(px, 506, str(i + 1), 30 if i else 42, bold=not i, ha="center",
               colour=INK if i else BLUE)
    c.rect(at[0] - 32, y + 12, 68, 222, edge=BLUE, line=6, round_=10)
    for i, (colour, (name, s)) in enumerate(
            zip((ORANGE, RED, BROWN), wires, strict=True)):
        down = 680 - 50 * i
        wy = 500 + 115 * i
        c.line([(down, 280), (down, wy), (1080, wy),
                (at[0] - 34, 578 + 62 * i)], colour, 11)
        left = 1070 - max(c.width(name, 27, True), c.width(s, 26))
        c.text(max(left, 700), wy - 50, name, 27, bold=True, room=380)
        c.text(max(left, 700), wy - 18, s, 26,
               room=1075 - max(left, 700))
    c.rect(30, 860, 1540, 124, CARD, MARK, 3, 12)
    c.text(60, 910, above, 31, bold=True, colour=TITLE, room=1480)
    c.text(60, 958, below, 31, room=1480)
    return c


# --- the way to the page -----------------------------------------------------

WAY = {
    "de": ("Den Sensor einschalten", "Startseite: SETUP antippen",
           "SETUP: SENSORS antippen", (
               ("BUS-SENSOR:", "Liste links nach oben ziehen, antippen."),
               ("Bus-Sensor:", "mit > auf EIN stellen."),
               ("Port:", "antippen und J1-1 wählen."),
               ("PROG 5V EIN:", "nur wenn nötig, 2 Sekunden halten."))),
    "en": ("Switch the sensor on", "Start page: tap SETUP",
           "SETUP: tap SENSORS", (
               ("BUS SENSOR:", "drag the list on the left up, tap it."),
               ("Bus sensor:", "set it to ON with >."),
               ("Port:", "tap it and choose J1-1."),
               ("PROG 5V ON:", "only if needed, hold it for 2 seconds."))),
}


def way(lang):
    """SETUP and SENSORS in small, the sensor's page with what to tap."""
    title, home, setup, rows = WAY[lang]
    k, top = 1.25, 640
    c = Canvas(1600, round(top + SH * k + 292), title)
    pair(c, lang, ((HOME, SETUP, home),
                   ("setup-rbmod", (348, 70, 328, 129), setup)))
    screen = Screen(c, "setup-bus-sensor-5v-rbmod", lang,
                    (1600 - SW * k) / 2, top, k)
    screen.mark(3, (-68, 477), (12, 477))
    screen.mark(4, (1092, 100), (984, 100))
    screen.mark(5, (1092, 170), (984, 170))
    screen.mark(6, (1092, 240), (984, 240))
    legend(c, top + SH * k + 16, rows, 3)
    return c


# --- no value comes ----------------------------------------------------------

CHECK = {
    "de": ("Kommt ein Messwert?", "Sensor angesteckt, Bus-Sensor auf EIN",
           "Steht links ein|Messwert in Grün?", "Ja", "Nein",
           "Leuchtet am|Sensor eine Lampe?",
           "Der Sensor hat|keine Spannung:|PROG 5V EIN halten.",
           "Steht der Sensor|auf FrSky?",
           "Am Sensor auf|FrSky umstellen.",
           "Stecker prüfen: Impuls oben,|dann Suchen antippen.", "Fertig"),
    "en": ("Does a reading arrive?", "Sensor plugged in, Bus sensor ON",
           "Is there a green|reading on the left?", "Yes", "No",
           "Is a lamp lit|on the sensor?",
           "The sensor has|no voltage: hold|PROG 5V ON.",
           "Is the sensor|set to FrSky?",
           "Set the sensor|to FrSky.",
           "Check the plug: signal on top,|then tap Search.", "Done"),
}


def check(lang):
    """An activity diagram: three questions from the dot to the ring."""
    (title, start, reading, yes, no, lamp, feed, frsky, change, last,
     done) = CHECK[lang]
    c = Canvas(1600, 1560, title)
    mid, right = 540, 1260

    def lines(x, y, s, size, colour=INK):
        """Lines parted by |, their middle at y."""
        rows = s.split("|")
        for i, row in enumerate(rows):
            c.text(x, y + 12 + 44 * (i - (len(rows) - 1) / 2), row, size,
                   ha="center", colour=colour, room=700)

    def go(points):
        """A line through the points with an arrow at its end."""
        c.line(points, TITLE, 6)
        (x0, y0), (x1, y1) = points[-2:]
        n = abs(x1 - x0) + abs(y1 - y0)
        ux, uy = (x1 - x0) / n, (y1 - y0) / n
        bx, by = x1 - 26 * ux, y1 - 26 * uy
        c.ax.add_patch(Polygon(
            [(x1, y1), (bx - 14 * uy, by + 14 * ux),
             (bx + 14 * uy, by - 14 * ux)], closed=True, fc=TITLE,
            ec="none", zorder=c._top()))

    def box(x, y, w, h, s):
        """A step."""
        c.rect(x - w / 2, y - h / 2, w, h, "white", TITLE, 4, 22)
        lines(x, y, s, 32)

    def ask(y, s):
        """A question."""
        c.ax.add_patch(Polygon(
            [(mid, y - 130), (mid + 330, y), (mid, y + 130),
             (mid - 330, y)], closed=True, fc=CARD, ec=MARK,
            lw=4 * c.k * 0.72, zorder=c._top()))
        lines(mid, y, s, 32)

    c.disc(mid, 110, 22, TITLE)
    go([(mid, 132), (mid, 180)])
    box(mid, 225, 760, 90, start)
    for y, s in ((450, reading), (800, lamp), (1150, frsky)):
        ask(y, s)
    go([(mid, 270), (mid, 320)])
    go([(mid, 580), (mid, 670)])
    go([(mid, 930), (mid, 1020)])
    go([(mid, 1280), (mid, 1370)])
    c.text(mid + 20, 632, no, 34, bold=True, colour=RED)
    c.text(mid + 20, 982, yes, 34, bold=True, colour="#2e7d32")
    c.text(mid + 20, 1332, yes, 34, bold=True, colour="#2e7d32")
    for y, s in ((800, feed), (1150, change)):
        go([(mid + 330, y), (right - 210, y)])
        c.text(mid + 360, y - 16, no, 34, bold=True, colour=RED)
        box(right, y, 420, 170, s)
    box(mid, 1430, 760, 120, last)
    # Each step leads back to the first question.
    c.line([(right + 210, 800), (1540, 800)], TITLE, 6)
    c.line([(right + 210, 1150), (1540, 1150)], TITLE, 6)
    go([(mid + 380, 1430), (1540, 1430), (1540, 295), (mid, 295),
        (mid, 320)])
    go([(mid + 330, 450), (right - 44, 450)])
    c.text(mid + 360, 434, yes, 34, bold=True, colour="#2e7d32")
    c.disc(right, 450, 40, "white", TITLE, 6)
    c.disc(right, 450, 24, TITLE)
    c.text(right, 536, done, 34, bold=True, ha="center")
    return c


PICTURES = {
    "first-bus-sensor-plug": plug,
    "first-bus-sensor-way": way,
    "first-bus-sensor-check": check,
}
