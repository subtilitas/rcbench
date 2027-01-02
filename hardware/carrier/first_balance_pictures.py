"""The pictures of docs/FirstBalance.md, drawn by gen_build_pictures.py.

first-balance-rig and first-balance-strips are drawn; the others are screens
of docs/img and docs/img/de that tools/render_ui.py writes, with numbers and
one line for each number below.

SPDX-License-Identifier: MIT
"""

from __future__ import annotations

from build_canvas import CARD, INK, MARK, Canvas
from first_servo_pictures import (
    BLUE,
    HOME,
    RED,
    SETUP,
    SH,
    SW,
    Screen,
    legend,
    number,
    pair,
)

GREEN, TAPE, GREY = "#2e7d32", "#ffd34d", "#444444"
WIRELESS = (686, 209, 328, 129)     # the tile on SETUP
ARM = ((380, 582), (456, 552))      # as in menu_pictures.py


# --- the rig and who stands where --------------------------------------------

RIG = {
    "de": ("So baust du auf, und hier stehst du", "Hier stehst du",
           ("hinter dem Motor,", "STOP in Reichweite"), "Hier steht niemand",
           ("neben und vor", "dem Propeller"), "Sensor",
           "am Motorträger angeschraubt", "Kasten des Moduls", "Motorträger",
           "am Tisch fest verschraubt", "Motor", "Tisch"),
    "en": ("How to set up, and where you stand", "You stand here",
           ("behind the motor,", "STOP within reach"), "Nobody stands here",
           ("beside and in front", "of the propeller"), "Sensor",
           "screwed to the motor mount", "Box of the node", "Motor mount",
           "screwed firmly to the table", "Motor", "Table"),
}


def rig(lang):
    """The motor on its mount from the side, the node and both zones."""
    (title, here, behind, nobody, beside, sensor, screwed, box, mount, bolted,
     motor, table) = RIG[lang]
    c = Canvas(1600, 1010, title)
    c.rect(20, 90, 400, 670, "#e3f2e4", GREEN, 4, 12)
    c.rect(1030, 90, 550, 670, "#fde0e0", RED, 4, 12)
    c.text(220, 140, here, 34, bold=True, ha="center", colour=GREEN, room=380)
    for i, s in enumerate(behind):
        c.text(220, 184 + 38 * i, s, 28, ha="center", room=380)
    c.text(1330, 140, nobody, 34, bold=True, ha="center", colour=RED,
           room=440)
    for i, s in enumerate(beside):
        c.text(1330, 184 + 38 * i, s, 28, ha="center", room=440)
    # you, and the RCbench with STOP
    c.disc(110, 350, 42, INK)
    c.line([(110, 400), (110, 740)], INK, 70)
    c.line([(110, 450), (226, 560)], INK, 26)
    c.rect(220, 590, 180, 150, "#2f3b4a", "#111111", 3, 10)
    c.rect(236, 606, 148, 84, "#05080d", round_=4)
    c.rect(316, 612, 62, 26, RED, round_=4)
    c.text(347, 631, "STOP", 17, bold=True, ha="center", colour="white")
    c.text(310, 724, "RCbench", 26, bold=True, ha="center", colour="white")
    # the table, the mount and the motor
    c.rect(20, 760, 1560, 34, "#b98a5a", "#5b3f22", 3)
    c.text(1560, 838, table, 28, ha="right", colour="#5b3f22")
    c.rect(660, 728, 330, 32, "#8a6a4a", "#5b3f22", 3)
    for x in (690, 950):
        c.rect(x, 714, 24, 70, GREY)
    c.rect(700, 400, 56, 330, "#8a6a4a", "#5b3f22", 3)
    c.rect(756, 440, 130, 60, "#777777", "#333333", 3)
    c.rect(886, 396, 124, 148, "#b9c0c7", "#333333", 4, 12)
    c.text(948, 480, motor, 28, bold=True, ha="center", room=116)
    c.rect(1010, 460, 72, 20, "#777777", "#333333", 2)
    c.rect(1076, 230, 28, 480, INK, round_=12)
    c.disc(1090, 470, 30, GREY)
    # the sensor on the mount and the cable to the node's box
    c.line([(790, 420), (640, 420), (560, 560), (560, 690)], "#c9c4a8", 12)
    c.rect(766, 394, 90, 46, BLUE, "#0b3c75", 3, 6)
    c.rect(480, 690, 150, 70, "#2b2b2b", "#111111", 3, 8)
    for x, y, head, s, tip in (
            (440, 250, sensor, screwed, (806, 388)),
            (600, 860, mount, bolted, (700, 790))):
        c.arrow(x + 260, y + 50, *tip, 8)
        c.rect(x, y, 540, 104, CARD, MARK, 4, 12)
        c.text(x + 270, y + 44, head, 32, bold=True, ha="center", room=520)
        c.text(x + 270, y + 84, s, 28, ha="center", room=520)
    c.arrow(300, 870, 510, 766, 8)
    c.rect(60, 870, 420, 74, CARD, MARK, 4, 12)
    c.text(270, 918, box, 32, bold=True, ha="center", room=400)
    return c


# --- the three runs ----------------------------------------------------------

STRIPS = {
    "de": ("Die 3 Messungen", "Blatt A", "Blatt B",
           (("OHNE", "kein Klebestreifen"),
            ("STREIFEN A", "Streifen auf ein Blatt"),
            ("STREIFEN B", "derselbe auf das andere")),
           "Immer gleich weit von der Mitte kleben, immer gleiche Drehzahl."),
    "en": ("The 3 measurements", "Blade A", "Blade B",
           (("BARE", "no strip of tape"),
            ("STRIP ON A", "strip on one blade"),
            ("STRIP ON B", "the same on the other")),
           "Always the same distance from the center, always the same speed."),
}


def strips(lang):
    """A two-blade propeller bare, with the strip on A and on B."""
    title, blade_a, blade_b, runs, note = STRIPS[lang]
    c = Canvas(1600, 830, title)
    for n, (head, s) in enumerate(runs):
        x = 20 + 525 * n
        mid, cy = x + 255, 440
        c.rect(x, 90, 510, 650, CARD, MARK, 3, 12)
        number(c, x + 46, 138, n + 1)
        c.text(x + 88, 150, head, 34, bold=True, room=410)
        c.text(mid, 206, s, 28, ha="center", room=490)
        c.rect(mid - 24, cy - 200, 48, 400, INK, round_=22)
        c.disc(mid, cy, 44, GREY)
        c.disc(mid, cy, 12, "#dddddd")
        for blade, y in ((blade_a, cy - 120), (blade_b, cy + 130)):
            c.text(mid + 60, y, blade, 30, room=180)
        if n:
            y = cy + (-150 if n == 1 else 118)
            c.rect(mid - 30, y, 60, 32, TAPE, "#8a6a00", 3)
            c.arrow(x + 70, y + 16, mid - 36, y + 16, 8)
    c.text(800, 796, note, 30, ha="center", room=1540)
    return c


# --- the node and the screens ------------------------------------------------

NODE = {
    "de": ("Das Auswuchtmodul verbinden", "Startseite: SETUP antippen",
           "SETUP: WIRELESS antippen",
           (("AUSWUCHTMODUL", "antippen."),
            ("Pfeil >", "antippen, bis EIN da steht."),
            ("Modul suchen", "antippen und 10 Sekunden warten."),
            ("SPEICHERN", "antippen, wenn das Modul gebunden ist."))),
    "en": ("Connect the balance node", "Start page: tap SETUP",
           "SETUP: tap WIRELESS",
           (("BALANCE NODE:", "tap it."),
            ("Arrow >:", "tap it until it reads ON."),
            ("Scan for node:", "tap it and wait 10 seconds."),
            ("SAVE:", "tap it when the node is bound."))),
}
NODE_MARKS = (((-68, 188), (8, 188)), ((1092, 101), (984, 101)),
              ((1092, 170), (1000, 170)), ((760, 582), (800, 552)))


def node(lang):
    """The way to WIRELESS and the rows of the balance node."""
    title, first, second, rows = NODE[lang]
    k, top = 1.25, 640
    c = Canvas(1600, round(top + SH * k + 60 + 58 * len(rows)), title)
    pair(c, lang, ((HOME, SETUP, first), ("setup-rbmod", WIRELESS, second)))
    screen = Screen(c, "setup-wireless-bal", lang, (1600 - SW * k) / 2, top,
                    k)
    for n, (disc, tip) in enumerate(NODE_MARKS):
        screen.mark(n + 3, disc, tip)
    legend(c, top + SH * k + 16, rows, 3)
    return c


# For each picture its screen and, for each number, the disc and the tip.
MARKS = {
    "first-balance-set": ("motor-first-bal-set-rbmod", (
        ((375, 88), (266, 150)), ((130, 380), (118, 336)),
        ((345, 380), (372, 336)), ((450, 380), (506, 336)), ARM)),
    "first-balance-bare": ("motor-first-bal-bare-rbmod", (
        ((330, 384), (240, 416)), ((-68, 212), (12, 216)),
        ((-68, 272), (18, 256)), ARM, ((980, -42), (960, 14)))),
    "first-balance-limit": ("motor-first-bal-limit-rbmod", (
        ((140, 432), (220, 432)), ((395, 380), (468, 380)),
        ((331, 374), (331, 274)), ARM)),
    "first-balance-done": ("motor-first-bal-done-rbmod", (
        ((-68, 186), (12, 194)), ((-68, 252), (18, 252)),
        ((245, 384), (245, 336)))),
}

TEXTS = {
    "de": {
        "first-balance-set": ("Die Messung wählen", (
            ("WUCHTEN", "antippen."),
            ("3 LÄUFE", "antippen. Das heißt: 3 Messungen."),
            ("2 BLÄTTER", "muss hier stehen. Ändern mit - und +."),
            ("PROPELLER", "muss gewählt sein."),
            ("MOTOR EIN", "2 Sekunden gedrückt halten."))),
        "first-balance-bare": ("Messen ohne Klebestreifen", (
            ("GAS", "langsam aufziehen, bis der Motor gleichmäßig läuft."),
            ("Diese Zeile", "zeigt Vibration (g) und Drehzahl (rpm)."),
            ("OHNE", "antippen und 2 Sekunden warten."),
            ("MOTOR AUS", "antippen."),
            ("STOP", "drücken, wenn etwas nicht stimmt."))),
        "first-balance-limit": ("Messen mit Streifen: Gas bis zur Marke", (
            ("Die orange Marke", "ist die Grenze: das Gas der ersten "
                                "Messung."),
            ("Die große Zahl", "ist das Gas, das der Motor bekommt."),
            ("STREIFEN A", "antippen und 2 Sekunden warten."),
            ("MOTOR AUS", "antippen."))),
        "first-balance-done": ("Das Ergebnis", (
            ("Hier steht,", "was du tust: 2.0x heißt 2 Streifen, auf "
                            "Blatt B."),
            ("Die 3 Messungen:", "Je kleiner die Zahl, desto ruhiger."),
            ("LÖSCHEN", "antippen, bevor du neu misst."))),
    },
    "en": {
        "first-balance-set": ("Choose the measurement", (
            ("BALANCE:", "tap it."),
            ("3 RUNS:", "tap it. That means 3 measurements."),
            ("2 BLADES", "must stand here. Change it with - and +."),
            ("PROPELLER", "must be chosen."),
            ("ARM", "(switch on): hold it for 2 seconds."))),
        "first-balance-bare": ("Measure without tape", (
            ("THROTTLE:", "open it slowly until the motor runs evenly."),
            ("This line", "shows vibration (g) and speed (rpm)."),
            ("BARE:", "tap it and wait 2 seconds."),
            ("DISARM", "(switch off): tap it."),
            ("STOP:", "press it when something is wrong."))),
        "first-balance-limit": ("Measure with the strip: up to the mark", (
            ("The orange mark", "is the limit: the throttle of the first "
                               "measurement."),
            ("The large figure", "is the throttle the motor gets."),
            ("STRIP ON A:", "tap it and wait 2 seconds."),
            ("DISARM", "(switch off): tap it."))),
        "first-balance-done": ("The result", (
            ("This line says", "what to do: 2.0x means 2 strips, on "
                               "blade B."),
            ("The 3 measurements:", "the smaller, the smoother."),
            ("CLEAR:", "tap it before you measure again."))),
    },
}


def glance(what, lang):
    """A screen with its numbers and the line of each number below."""
    title, rows = TEXTS[lang][what]
    name, marks = MARKS[what]
    k = 1.25
    top = 160 if any(disc[1] < 0 for disc, _ in marks) else 90
    c = Canvas(1600, round(top + SH * k + 60 + 58 * len(rows)), title)
    screen = Screen(c, name, lang, (1600 - SW * k) / 2, top, k)
    for n, (disc, tip) in enumerate(marks):
        screen.mark(n + 1, disc, tip)
    legend(c, top + SH * k + 16, rows)
    return c


PICTURES = {
    "first-balance-rig": rig,
    "first-balance-node": node,
    "first-balance-strips": strips,
    **{name: (lambda lang, name=name: glance(name, lang)) for name in MARKS},
}
