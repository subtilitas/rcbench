"""The pictures of docs/Home.md and docs/FirstRun.md for a first start.

Drawn by gen_build_pictures.py.  The render of the closed case and the screens
are shown unchanged; labels, numbers and arrows are a layer on top.

start-language shows the English screens on both pages: a new panel speaks
English until its language is changed (SET_LANGUAGE, settings_schema.c).

SPDX-License-Identifier: MIT
"""

from __future__ import annotations

from build_canvas import CARD, MARK, TITLE, Canvas
from first_servo_pictures import (HOME, PARTS, SETUP, SH, SW, Screen, legend,
                                  number, pair)

# --- the finished bench ------------------------------------------------------

BENCH = {
    "de": ("Die RCbench",
           ("XT60-Buchse", "nur ein Ausgang"),
           ("USB-C-Buchse", "Steckernetzteil"),
           ("Servo-Port (J2)", "Servos bewegen und prüfen"),
           ("Panel", "Hier tippst du."),
           ("Programmier-", "port (J1)", "Einstellungen im", "Servo ändern"),
           ("Dein Servo", "")),
    "en": ("RCbench",
           ("XT60 socket", "an output only"),
           ("USB-C socket", "USB-C charger"),
           ("Servo port (J2)", "move and test servos"),
           ("Panel", "You tap here."),
           ("Programming", "port (J1)", "change settings", "in the servo"),
           ("Your servo", "")),
}


def label(c, x, y, w, lines, bold=1):
    """A label of short lines, the first ones bold; its height comes back."""
    lines = [s for s in lines if s]
    h = 26 + 44 * len(lines)
    c.rect(x, y, w, h, CARD, MARK, 4, 10)
    for i, s in enumerate(lines):
        c.text(x + w / 2, y + 46 + 44 * i, s, 34 if i < bold else 31,
               bold=i < bold, ha="center", room=w - 16)
    return h


def bench(lang):
    """The closed bench with a servo, every place to plug in named."""
    title, xt60, usb, servo_port, panel, program, servo = BENCH[lang]
    c = Canvas(1700, 1190, title)
    k, top = 0.8, 220
    c.image(PARTS / "bench_ports_servo_j2.png", 0, top, 1600 * k, 1200 * k)

    def at(x, y):
        """A pixel of the render as a place on the canvas."""
        return x * k, top + y * k

    c.arrow(150, 180, *at(175, 62), 8)
    c.arrow(470, 180, *at(486, 128), 8)
    c.arrow(850, 180, *at(1048, 342), 8)
    c.arrow(1330, 280, *at(1430, 75), 8)
    c.arrow(1330, 620, *at(1392, 455), 8)
    c.arrow(200, 1080, *at(290, 940), 8)
    label(c, 16, 78, 290, xt60)
    label(c, 322, 78, 310, usb)
    label(c, 648, 78, 500, servo_port)
    label(c, 1310, 230, 374, panel)
    label(c, 1310, 520, 374, program, 2)
    label(c, 40, 1070, 300, servo)
    return c


# --- the first start ---------------------------------------------------------

FIRST = {
    "de": ("So startet die RCbench richtig", "Zuerst das Startbild",
           "Dann die Startseite", (
               ("OK", "steht in jeder Zeile. Nur bei SPEICHER steht --, "
                      "solange keine Karte steckt."),
               ("Die Kacheln", "erscheinen von allein. Die RCbench ist "
                               "bereit."))),
    "en": ("RCbench starts like this", "First the startup screen",
           "Then the start page", (
               ("OK", "stands in every line. Only STORAGE shows -- while "
                      "no card is in."),
               ("The tiles", "appear on their own. RCbench is ready."))),
}


def first(lang):
    """The startup screen and the start page."""
    title, splash, home, rows = FIRST[lang]
    c = Canvas(1600, 790, title)
    k = 0.72
    for n, (x, name, head) in enumerate(
            ((20, "splash", splash), (1580 - SW * k, HOME, home))):
        number(c, x + 30, 118, n + 1)
        c.text(x + 72, 130, head, 32, bold=True, colour=TITLE, room=660)
        Screen(c, name, lang, x, 170, k)
    c.arrow(764, 400, 838, 400, 9)
    legend(c, 170 + SH * k + 24, rows)
    return c


LANGUAGE = {
    "de": ("Das Panel auf Deutsch stellen", "Startseite: SETUP antippen",
           "SETUP: PANEL antippen", (
               ("Language:", "Tippe auf den Pfeil rechts, bis dort DEUTSCH "
                             "steht."),
               ("SAVE / SPEICHERN", "antippen, sonst startet das Panel "
                             "wieder auf Englisch."))),
    "en": ("Change the language of the panel", "Start page: tap SETUP",
           "SETUP: tap PANEL", (
               ("Language:", "tap the arrow at the right until your language "
                             "stands there."),
               ("SAVE:", "tap it. Otherwise the panel starts in English "
                         "again."))),
}


def language(lang):
    """The way from the English start page to the row Language."""
    title, home, setup, rows = LANGUAGE[lang]
    k, top = 1.25, 640
    c = Canvas(1600, round(top + SH * k + 176), title)
    pair(c, "en", ((HOME, SETUP, home),
                   ("setup-rbmod", (10, 70, 328, 129), setup)))
    screen = Screen(c, "setup-dirty", "en", (1600 - SW * k) / 2, top, k)
    screen.mark(3, (1092, 310), (978, 310))
    screen.mark(4, (1092, 527), (1008, 527))
    legend(c, top + SH * k + 16, rows, 3)
    return c


PICTURES = {"start-bench": bench, "start-first": first,
            "start-language": language}
