"""The pictures of docs/FirstSupply.md and docs/FirstSetup.md.

gen_build_pictures.py draws them.  The render of the closed case and the
screens of docs/img and docs/img/de, which tools/render_ui.py writes, are
shown unchanged; labels, numbers and arrows are a layer on top.

SPDX-License-Identifier: MIT
"""

from __future__ import annotations

from build_canvas import CARD, MARK, Canvas
from first_servo_pictures import (
    HOME,
    IMG,
    PARTS,
    SETUP,
    SH,
    SW,
    Screen,
    legend,
    number,
    pair,
)
from flow_pictures import flow

# --- where the voltage goes in and comes out ---------------------------------

PORTS = {
    "de": ("Wo kommt die Spannung heraus?",
           (("Eingang USB-C", "Spannungsversorgung", "(Steckernetzteil)"),
            ("Ausgang XT60", "für andere Geräte,", "nie ein Akku"),
            ("Servo-Port (J2)", "für Servos,", "dieselbe Spannung"))),
    "en": ("Where does the voltage come out?",
           (("USB-C input", "power supply", "(USB-C charger)"),
            ("XT60 output", "for other devices,", "never a battery"),
            ("Servo port (J2)", "for servos,", "the same voltage"))),
}
# For each label: x of its left side, start of the arrow, its tip in the
# render's pixels.
PLACES = ((570, 660, (508, 592)), (20, 200, (236, 632)),
          (1120, 1250, (1022, 796)))


def ports(lang):
    """The closed case: one input, two outputs of the supply unit."""
    title, texts = PORTS[lang]
    c = Canvas(1600, 1100, title)
    top, cut = 80, (0, 90, 1600, 840)
    c.image(PARTS / "bench_ports.png", 0, top, cut[2], cut[3], cut)
    for (head, *lines), (x, start, tip) in zip(texts, PLACES, strict=True):
        c.arrow(start, 910, tip[0], tip[1] + top - cut[1], 8)
        c.rect(x, 910, 460, 170, CARD, MARK, 4, 12)
        c.text(x + 230, 960, head, 38, bold=True, ha="center", room=440)
        for i, s in enumerate(lines):
            c.text(x + 230, 1008 + 44 * i, s, 34, ha="center", room=440)
    return c


# --- the tiles of SETUP ------------------------------------------------------

TILES = {
    "de": ("SETUP: Welche Kachel ist wofür?", (
        ("PANEL:", "Sprache, Helligkeit, helles oder dunkles Bild."),
        ("SENSORS:", "Sensoren, die mit Kabel angeschlossen sind."),
        ("OUTPUTS:", "was am Servo-Port (J2) steckt: Servo oder "
                     "Motorregler."),
        ("SD CARD:", "was auf die SD-Speicherkarte aufgezeichnet wird."),
        ("WI-FI:", "mit deinem WLAN verbinden."),
        ("WIRELESS:", "Zusatzgeräte, die ohne Kabel verbunden sind."),
        ("UPDATES:", "neue Software aus dem Internet."),
        ("IOMCU:", "Spezialwerkzeug für Signale. Brauchst du nicht."),
        ("LAYOUT:", "wo J1 und J2 sitzen und wie herum der Stecker "
                    "gehört."))),
    "en": ("SETUP: which tile is for what?", (
        ("PANEL:", "language, brightness, light or dark picture."),
        ("SENSORS:", "sensors that are connected by cable."),
        ("OUTPUTS:", "what is in the servo port (J2): servo or ESC."),
        ("SD CARD:", "what is recorded on the SD memory card."),
        ("WI-FI:", "connect to your Wi-Fi."),
        ("WIRELESS:", "add-on devices that are connected without a cable."),
        ("UPDATES:", "new software from the internet."),
        ("IOMCU:", "a special tool for signals. You do not need it."),
        ("LAYOUT:", "where J1 and J2 are and which way round the plug "
                    "goes."))),
}
TILE_ROWS = 490                 # the panel's rows down to the last tile


def tiles(lang):
    """The 9 tiles of SETUP with a number each and its line below."""
    title, rows = TILES[lang]
    k, top = 1.5, 90
    c = Canvas(1600, round(top + TILE_ROWS * k + 60 + 58 * len(rows)), title)
    x = (1600 - SW * k) / 2
    path = IMG / ("de" if lang == "de" else "") / "setup-rbmod.png"
    c.image(path, x, top, SW * k, TILE_ROWS * k, (0, 0, SW, TILE_ROWS))
    for n in range(len(rows)):
        number(c, x + (40 + 338 * (n % 3)) * k,
               top + (100 + 140 * (n // 3)) * k, n + 1)
    legend(c, top + TILE_ROWS * k + 16, rows)
    return c


# --- the steps on a page -----------------------------------------------------

STEPS = {
    "de": {
        "first-supply-off": ("Spannung einstellen und einschalten", (
            ("SPANNUNG:", "Tippe auf die Zahl und gib 5,0 ein."),
            ("STROMBEGRENZUNG:", "2,00A bleibt für ein Servo stehen."),
            ("NETZTEIL EIN:", "2 Sekunden gedrückt halten."))),
        "first-supply-on": ("Spannung und Strom ablesen", (
            ("5.0V EIN", "in Rot heißt: Die Spannung liegt an."),
            ("SPANN.:", "die Spannung, die wirklich anliegt."),
            ("STROM:", "was das Servo gerade braucht."),
            ("NETZTEIL AUS:", "antippen, wenn du fertig bist."),
            ("STOP", "drücken, wenn etwas nicht stimmt."))),
    },
    "en": {
        "first-supply-off": ("Set the voltage and switch on", (
            ("VOLTAGE:", "tap the number and enter 5.0."),
            ("CURRENT LIMIT:", "leave it at 2.00A for a servo."),
            ("OUTPUT ON:", "hold it for 2 seconds."))),
        "first-supply-on": ("Read voltage and current", (
            ("5.0V ON", "in red means: the voltage is there."),
            ("VOLT:", "the voltage that is really there."),
            ("CURR:", "what the servo needs right now."),
            ("OUTPUT OFF:", "tap it when you are done."),
            ("STOP:", "press it when something is wrong."))),
    },
}

# The screen of each picture and, for each number, the disc and the tip; a
# number with four values more has a frame around that field instead.
MARKS = {
    "first-supply-off": ("supply-first-off-rbmod", (
        ((620, 350), (498, 356, 120, 48)),
        ((620, 432), (498, 438, 120, 48)),
        ((400, 584), (456, 552)))),
    "first-supply-on": ("supply-first-on-rbmod", (
        ((592, -42), (592, 10)), ((1092, 150), (1016, 150)),
        ((1092, 216), (1016, 216)), ((400, 584), (456, 552)),
        ((960, -42), (960, 8)))),
}
# The first number where the German band has its chip at another place:
# SIGNAL AUS is 6 cells longer than SAFE and moves 5.0V EIN to the left.
FIRST_DE = {"first-supply-on": ((533, -42), (533, 10))}


def steps(what, lang):
    """A screen with its numbers and the line of each number below."""
    title, rows = STEPS[lang][what]
    name, marks = MARKS[what]
    if lang == "de" and what in FIRST_DE:
        marks = (FIRST_DE[what], *marks[1:])
    k = 1.25
    top = 160 if any(disc[1] < 0 for disc, _ in marks) else 90
    c = Canvas(1600, round(top + SH * k + 60 + 58 * len(rows)), title)
    screen = Screen(c, name, lang, (1600 - SW * k) / 2, top, k)
    for n, (disc, tip) in enumerate(marks):
        if len(tip) == 2:
            screen.mark(n + 1, disc, tip)
        else:
            screen.frame(*tip)
            number(c, *screen.at(*disc), n + 1)
    legend(c, top + SH * k + 16, rows)
    return c


PANEL = {
    "de": ("Sprache und Helligkeit einstellen", "Startseite: SETUP antippen",
           "SETUP: PANEL antippen", (
               ("Sprache:", "Tippe auf >, bis deine Sprache dort steht."),
               ("Helligkeit:", "- macht das Bild dunkler, + heller."),
               ("SPEICHERN", "antippen, sonst ist es nach dem Ausschalten "
                             "weg."))),
    "en": ("Set the language and the brightness", "Start page: tap SETUP",
           "SETUP: tap PANEL", (
               ("Language:", "tap > until your language stands there."),
               ("Brightness:", "- makes the picture darker, + brighter."),
               ("SAVE:", "tap it, or it is gone after switching off."))),
}


def panel(lang):
    """The way to PANEL in small and its list with what to tap."""
    title, home, setup, rows = PANEL[lang]
    k, top = 1.25, 640
    c = Canvas(1600, round(top + SH * k + 234), title)
    pair(c, lang, ((HOME, SETUP, home),
                   ("setup-rbmod", (10, 70, 328, 129), setup)))
    screen = Screen(c, "setup-dirty", lang, (1600 - SW * k) / 2, top, k)
    screen.mark(3, (1092, 310), (984, 310))
    screen.mark(4, (1092, 170), (984, 170))
    screen.mark(5, (1092, 527), (1012, 527))
    legend(c, top + SH * k + 16, rows, 3)
    return c


# --- FORMAT CARD -------------------------------------------------------------

FORMAT = {
    "de": ("Die SD-Karte formatieren", "Startseite: SETUP antippen",
           "SETUP: SD CARD antippen", "Liste nach oben schieben, antippen",
           "2 Sekunden gedrückt halten"),
    "en": ("Format the SD card", "Start page: tap SETUP",
           "SETUP: tap SD CARD", "Push the list up, tap the last row",
           "Hold it for 2 seconds"),
}


def format_card(lang):
    """The way to FORMAT CARD and its hold, four small screens."""
    title, home, setup, row, hold = FORMAT[lang]
    c = Canvas(1600, 1180, title)
    pair(c, lang, ((HOME, SETUP, home),
                   ("setup-rbmod", (10, 210, 328, 129), setup)))
    pair(c, lang, (("setup-card-backup", (10, 432, 984, 64), row),
                   ("setup-format", (680, 397, 328, 63), hold)), 540, 3)
    return c


FORMAT_WAY = {
    "de": ("Erst sichern, dann formatieren", (
        ("do", ("Karte formatieren", "antippen")),
        ("ask", ("Ist alles gesichert,", "was du brauchst?"), (
            ("WI-FI: ERST", "HERUNTERLADEN. Die", "ZIP-Datei ansehen"),), 0),
        ("do", ("2s HALTEN ZUM", "FORMATIEREN")),
        ("ask", ("Steht dort", "Formatiert?"), (
            ("Den Grund lesen,", "AKTUALISIEREN", "antippen"),), 0),
        ("do", ("Die Karte ist leer", "und bereit")))),
    "en": ("Save first, then format", (
        ("do", ("Tap", "Format card")),
        ("ask", ("Is everything saved", "that you need?"), (
            ("WI-FI: DOWNLOAD", "FIRST. Look into", "the ZIP file"),), 0),
        ("do", ("HOLD 2s", "TO FORMAT")),
        ("ask", ("Does it say", "Formatted?"), (
            ("Read the reason,", "then tap", "RESCAN"),), 0),
        ("do", ("The card is empty", "and ready")))),
}


PICTURES = {
    "first-setup-format": format_card,
    "first-setup-format-way": lambda lang: flow(FORMAT_WAY, lang),
    "first-supply-ports": ports,
    "first-setup-tiles": tiles,
    "first-setup-panel": panel,
    **{name: (lambda lang, name=name: steps(name, lang)) for name in MARKS},
}
