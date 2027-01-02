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
from flow_pictures import flow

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
    "de": ("Kommt ein Messwert?", (
        ("do", ("Sensor anstecken,", "Bus-Sensor auf EIN")),
        ("ask", ("Hat der Sensor", "Spannung?"), (
            ("Akku anstecken oder", "PROG 5V EIN", "2 Sekunden halten"),), 0),
        ("ask", ("Steht er", "auf FrSky?"), (
            ("Am Sensor auf", "FrSky umstellen"),), 0),
        ("ask", ("Steht links ein", "Messwert in Grün?"), (
            ("Stecker prüfen:", "Impuls oben. Dann", "Suchen antippen"),), 0),
        ("do", ("SPEICHERN", "antippen")))),
    "en": ("Does a reading arrive?", (
        ("do", ("Plug the sensor in,", "Bus sensor to ON")),
        ("ask", ("Does the sensor", "have voltage?"), (
            ("Connect the battery", "or hold PROG 5V ON", "for 2 seconds"),), 0),
        ("ask", ("Is it set", "to FrSky?"), (
            ("Set the sensor", "to FrSky"),), 0),
        ("ask", ("A green reading", "on the left?"), (
            ("Check the plug:", "signal on top. Then", "tap Search"),), 0),
        ("do", ("Tap", "SAVE")))),
}


PICTURES = {
    "first-bus-sensor-plug": plug,
    "first-bus-sensor-way": way,
    "first-bus-sensor-check": lambda lang: flow(CHECK, lang),
}
