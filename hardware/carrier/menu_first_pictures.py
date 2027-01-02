"""The pictures of docs/FirstLogs.md and docs/FirstReceiver.md.

gen_build_pictures.py draws them.  Each is a screen of docs/img and docs/img/de
that tools/render_ui.py writes, with numbers and one line for each number
below; web-logs, the page in the browser, is written by
test/web/pictures.spec.ts.  first-receiver-path is drawn, and first-logs-card stands on a render.

SPDX-License-Identifier: MIT
"""

from __future__ import annotations

from build_canvas import CARD, INK, MARK, TITLE, Canvas
from first_servo_pictures import (
    BIG,
    BLUE,
    HOME,
    IMG,
    PARTS,
    RED,
    SH,
    SW,
    Screen,
    legend,
    number,
)

ORANGE, BROWN = "#f39c12", "#5d3a1a"

# The tiles RECEIVER and LOGS on the start page.
RECEIVER, LOGS = (10, 335, 496, 255), (769, 70, 243, 255)


# --- the way from the transmitter to the panel -------------------------------

PATH = {
    "de": ("So kommt das Signal auf das Panel", "Sender", "Empfänger",
           "S.BUS", "Programmierport (J1)", "Platz 1, ganz links",
           (("Impuls (Signal),", "kommt nach oben"),
            ("+ (rot),", "5V von der RCbench"),
            ("Minus,", "kommt nach unten")),
           "Der Empfänger bekommt seine Spannung nur von der RCbench.",
           "Kein Akku und kein Motorregler am Empfänger."),
    "en": ("How the signal gets to the panel", "Transmitter", "Receiver",
           "S.BUS", "Programming port (J1)", "place 1, far left",
           (("Signal,", "goes on top"),
            ("+ (red),", "5V from the RCbench"),
            ("Minus,", "goes to the bottom")),
           "The receiver gets its voltage from the RCbench only.",
           "No battery and no ESC on the receiver."),
}


def path(lang):
    """The transmitter, the receiver and the three wires to J1."""
    (title, tx, rx, bus, port, place, wires, only, none) = PATH[lang]
    c = Canvas(1600, 800, title)
    # The transmitter: a case, two sticks, an antenna.
    c.line([(150, 250), (150, 130)], "#222222", 14)
    c.rect(30, 250, 240, 250, "#2f3b4a", "#111111", 3, 20)
    for x in (95, 205):
        c.disc(x, 350, 40, "#11181f", "#8a949e", 4)
        c.line([(x, 350), (x + 12, 318)], "#d0d6dc", 12)
        c.disc(x + 12, 318, 12, "#d0d6dc")
    c.text(150, 470, tx, 30, bold=True, ha="center", colour="white",
           room=225)
    # Radio waves.
    for i in range(3):
        c.line([(300 + 30 * i, 340 - 16 * i), (316 + 30 * i, 375),
                (300 + 30 * i, 410 + 16 * i)], BLUE, 7)
    # The receiver.
    c.line([(440, 230), (440, 130)], "#222222", 6)
    c.line([(600, 230), (600, 130)], "#222222", 6)
    c.rect(410, 230, 220, 290, "#3b6ea5", "#16324f", 4, 14)
    c.text(520, 310, rx, 31, bold=True, ha="center", colour="white",
           room=205)
    c.rect(545, 335, 85, 150, "#11181f", "#d0d6dc", 3, 6)
    c.text(535, 422, bus, 29, bold=True, ha="right", colour="white",
           room=118)
    # The port with its places counted.
    part, (one, four) = BIG[1]
    k, x, y = 1.4, 1190, 262
    c.rect(1170, 90, 410, 480, CARD, MARK, 4, 12)
    c.text(1375, 134, port, 30, bold=True, ha="center", room=390)
    c.text(1375, 176, place, 30, bold=True, ha="center", colour=BLUE,
           room=390)
    c.image(PARTS / "bench_ports_rows.png", x, y, part[2] * k, part[3] * k,
            part)
    at = [x + (one - part[0] + (four - one) * i / 3) * k for i in range(4)]
    for i, px in enumerate(at):
        c.text(px, 246, str(i + 1), 30 if i else 42, bold=not i, ha="center",
               colour=INK if i else BLUE)
    c.rect(at[0] - 32, y + 12, 68, 222, edge=BLUE, line=6, round_=10)
    for i, (colour, (head, s)) in enumerate(
            zip((ORANGE, RED, BROWN), wires, strict=True)):
        wy = 300 + 110 * i
        end = (at[0] - 34, 318 + 62 * i)
        c.line([(590, 365 + 45 * i), (680, wy), (1080, wy), end], colour, 11)
        c.text(700, wy - 50, head, 27, bold=True, room=440)
        c.text(700, wy - 18, s, 26, room=440)
    c.rect(30, 625, 1540, 130, CARD, MARK, 3, 12)
    c.text(60, 678, only, 31, bold=True, colour=TITLE, room=1480)
    c.text(60, 726, none, 31, room=1480)
    return c


# --- where the card goes -----------------------------------------------------

SLOT = {
    "de": ("Hier kommt die SD-Speicherkarte hinein", "Rückseite des Panels",
           "Schlitz TF Card", "für eine microSD-Karte"),
    "en": ("The SD card goes in here", "Back of the panel",
           "Slot TF Card", "for a microSD card"),
}


def card(lang):
    """The open case; the slot on the back of the panel, also enlarged."""
    title, back, slot, kind = SLOT[lang]
    c = Canvas(1600, 860, title)
    top, k = 80, 1.2
    c.image(PARTS / "bench_open.png", 0, top, 920 * k, 650 * k,
            (30, 30, 920, 650))
    c.rect(20, top + 20, 420, 62, "#2b2b2b")
    c.text(40, top + 63, back, 32, bold=True, colour="white", room=390)
    x, y, big = 1130, 250, 2.9
    c.image(PARTS / "bench_open.png", x, y, 150 * big, 110 * big,
            (465, 425, 150, 110))
    c.rect(x, y, 150 * big, 110 * big, edge=MARK, line=6)
    c.arrow(x, y + 180, (583 - 30) * k, top + (478 - 30) * k, 10)
    c.rect(x, y + 345, 435, 120, CARD, MARK, 4, 12)
    c.text(x + 218, y + 395, slot, 36, bold=True, ha="center", room=420)
    c.text(x + 218, y + 441, kind, 30, ha="center", room=420)
    return c


# --- from the start page to a page -------------------------------------------

WAY = {
    "de": {
        "first-logs-open": ("Eine Messung öffnen",
                            "Startseite: LOGS antippen", (
                                ("Deine Messung", "antippen. Die neueste "
                                 "steht ganz oben."),
                                ("ÖFFNEN", "antippen."))),
        "first-receiver-set": ("Empfänger einstellen und einschalten",
                               "Startseite: RECEIVER antippen", (
                                   ("S.BUS", "muss hier stehen."),
                                   ("J1-1", "muss hier stehen: der Platz "
                                    "ganz links."),
                                   ("PROG 5V EIN", "2 Sekunden halten: 5V "
                                    "für den Empfänger."))),
    },
    "en": {
        "first-logs-open": ("Open a measurement", "Start page: tap LOGS", (
            ("Your measurement:", "tap it. The newest is at the top."),
            ("OPEN:", "tap it."))),
        "first-receiver-set": ("Set up and switch on the receiver",
                               "Start page: tap RECEIVER", (
                                   ("S.BUS", "must stand here."),
                                   ("J1-1", "must stand here: the place at "
                                    "the far left."),
                                   ("PROG 5V ON:", "hold for 2 seconds: 5V "
                                    "for the receiver."))),
    },
}

# The tile on the start page, the page below and the numbers from 2 on it.
WAY_MARKS = {
    "first-logs-open": (LOGS, "logs", (
        ((-68, 267), (16, 267)), ((1092, 472), (1016, 472)))),
    "first-receiver-set": (RECEIVER, "analyser-first-off-rbmod", (
        ((390, 26), (390, 69)), ((606, 196), (606, 117)),
        ((304, 582), (304, 490)))),
}


def way(what, lang):
    """The start page in small, the page itself below with its numbers."""
    title, first, rows = WAY[lang][what]
    tile, name, marks = WAY_MARKS[what]
    small, k, top = 0.62, 1.25, 620
    c = Canvas(1600, round(top + SH * k + 60 + 58 * len(rows)), title)
    number(c, 50, 120, 1)
    c.text(92, 132, first, 32, bold=True, colour=TITLE, room=1400)
    Screen(c, HOME, lang, 420, 165, small).frame(*tile)
    c.arrow(800, 545, 800, 612, 10)
    screen = Screen(c, name, lang, (1600 - SW * k) / 2, top, k)
    for n, (disc, tip) in enumerate(marks):
        screen.mark(n + 2, disc, tip)
    legend(c, top + SH * k + 16, rows, 2)
    return c


# --- a screen and what is where ----------------------------------------------

# For each picture its screen and, for each number, the disc and the tip.
MARKS = {
    "first-logs-peak": ("logs-first-peak", (
        ((570, -42), (570, 90)), ((-68, 172), (322, 172)),
        ((720, -42), (720, 110)), ((-68, 525), (8, 525)))),
    "first-logs-cursors": ("logs-first-cursors", (
        ((-68, 400), (344, 400)), ((725, 582), (725, 552)),
        ((1092, 400), (596, 400)), ((1092, 484), (915, 484)))),
    "first-logs-wifi": ("wifi-first", (
        ((1092, 104), (510, 104)), ((1092, 160), (430, 160)),
        ((1092, 216), (648, 216)), ((1092, 272), (430, 272)),
        ((-68, 514), (16, 514)))),
    "first-logs-download": ("web-logs", (
        ((-68, 308), (16, 308)), ((1092, 36), (1008, 36)),
        ((249, 560), (249, 470)))),
    "first-receiver-live": ("analyser-first-on-rbmod", (
        ((1092, 108), (1004, 108)), ((-68, 189), (15, 189)),
        ((315, -42), (309, 180)))),
}
# The numbers whose arrow passes the German screen at another place: between
# LINK and BENCH, which SICHER moves to the left, and between the buttons of
# the page in the browser.
MARKS_DE = {"first-logs-peak": {0: ((550, -42), (550, 90))},
            "first-logs-download": {2: ((307, 560), (307, 470))}}

TEXTS = {
    "de": {
        "first-logs-peak": ("Den höchsten Strom ablesen", (
            ("current", "heißt Strom. 0.1..1.1: höchstens 1,1A."),
            ("Hier antippen:", "die höchste Stelle der rosa Kurve."),
            ("Der Wert", "an der angetippten Stelle."),
            ("ZURÜCK", "führt wieder zur Liste."))),
        "first-logs-cursors": ("Die Zeit zwischen zwei Stellen messen", (
            ("Linie A:", "der Anfang. Hierhin tippst du zuerst."),
            ("CURSOR", "antippen. Dann erscheint die Linie B."),
            ("Linie B:", "mit dem Finger auf das Ende ziehen."),
            ("B-A:", "die Zeit dazwischen, hier 7,95 Sekunden."))),
        "first-logs-wifi": ("Den Computer verbinden", (
            ("Netzwerk:", "am Computer in der WLAN-Liste auswählen."),
            ("Passwort", "dafür. Es ist jedes Mal ein neues."),
            ("IP-Adresse:", "im Browser oben eintippen."),
            ("Zugangscode:", "auf der Seite im Browser eingeben."),
            ("WLAN AUS", "antippen, wenn du fertig bist."))),
        "first-logs-download": ("Die Messung herunterladen", (
            ("Deine Messung:", "die neueste ist schon markiert."),
            ("Rechts", "stehen die Ergebnisse von TEST und LIMIT RUN."),
            ("HERUNTERLADEN", "antippen. Die Datei ist auf dem "
             "Computer."))),
        "first-receiver-live": ("Der Empfänger läuft", (
            ("LIVE", "in Grün heißt: Das Signal vom Sender kommt an."),
            ("Die Linie", "zeigt, wie sich der Kanal bewegt hat."),
            ("Der Balken", "zeigt, wo der Knüppel gerade steht."))),
    },
    "en": {
        "first-logs-peak": ("Read the highest current", (
            ("current:", "0.1..1.1 means 1.1A at most."),
            ("Tap here:", "the highest point of the pink curve."),
            ("The value", "at the point you tapped."),
            ("BACK", "leads to the list again."))),
        "first-logs-cursors": ("Measure the time between two points", (
            ("Line A:", "the start. Tap here first."),
            ("CURSOR:", "tap it. Line B appears then."),
            ("Line B:", "drag it to the end with your finger."),
            ("B-A:", "the time in between, here 7.95 seconds."))),
        "first-logs-wifi": ("Connect the computer", (
            ("Network:", "choose it in the computer's Wi-Fi list."),
            ("Password", "for it. It is a new one each time."),
            ("IP address:", "type it at the top of the browser."),
            ("Access code:", "enter it on the page in the browser."),
            ("WI-FI OFF:", "tap it when you are done."))),
        "first-logs-download": ("Download the measurement", (
            ("Your measurement:", "the newest is marked already."),
            ("On the right", "are the results of TEST and LIMIT RUN."),
            ("DOWNLOAD:", "tap it. The file is on the computer."))),
        "first-receiver-live": ("The receiver works", (
            ("LIVE", "in green means: the transmitter's signal arrives."),
            ("The line", "shows how the channel has moved."),
            ("The bar", "shows where the stick is now."))),
    },
}


def glance(what, lang):
    """A screen with its numbers and the line of each number below."""
    title, rows = TEXTS[lang][what]
    name, marks = MARKS[what]
    if lang == "de":
        other = MARKS_DE.get(what, {})
        marks = tuple(other.get(n, m) for n, m in enumerate(marks))
    k = 1.25
    top = 160 if any(disc[1] < 0 for disc, _ in marks) else 90
    low = 30 if any(disc[1] > 570 for disc, _ in marks) else 0
    c = Canvas(1600, round(top + SH * k + low + 60 + 58 * len(rows)), title)
    screen = Screen(c, name, lang, (1600 - SW * k) / 2, top, k)
    for n, (disc, tip) in enumerate(marks):
        screen.mark(n + 1, disc, tip)
    legend(c, top + SH * k + low + 16, rows)
    return c


# --- the three words of the state field --------------------------------------

STATES = {
    "de": ("Was das Feld rechts oben sagt",
           (("Es kommt nichts an.", "Kabel, Platz und", "Spannung prüfen."),
            ("Alles in Ordnung.", "Das Signal vom", "Sender kommt an."),
            ("Der Empfänger läuft,", "hört aber den", "Sender nicht."))),
    "en": ("What the field at the top right says",
           (("Nothing arrives.", "Check cable, place", "and voltage."),
            ("All is well.", "The transmitter's", "signal arrives."),
            ("The receiver runs", "but does not hear", "the transmitter."))),
}
STATE_SCREENS = ("analyser-first-off-rbmod", "analyser-rbmod",
                 "analyser-failsafe")


def states(lang):
    """The state field of three screens, a sentence below each."""
    title, rows = STATES[lang]
    c = Canvas(1600, 550, title)
    cut, k = (758, 70, 258, 152), 1.95
    for i, (name, lines) in enumerate(zip(STATE_SCREENS, rows, strict=True)):
        x = 30 + 523 * i
        c.image(IMG / ("de" if lang == "de" else "") / f"{name}.png", x, 90,
                cut[2] * k, cut[3] * k, cut)
        for n, s in enumerate(lines):
            c.text(x + 8, 436 + 42 * n, s, 33, bold=not n,
                   room=495)
    return c


# --- the screenshot ----------------------------------------------------------

SHOT = {
    "de": ("Ein Foto vom Bildschirm machen",
           "Die leere Stelle oben 1 Sekunde halten", "SPEICH. antippen",
           "hier halten"),
    "en": ("Take a picture of the screen",
           "Hold the empty spot at the top for 1 second", "Tap SAVE",
           "hold here"),
}


def shot(lang):
    """The start page with the spot to hold, the question below."""
    title, first, second, here = SHOT[lang]
    k = 0.98
    x, a, b = (1600 - SW * k) / 2, 160, 890
    c = Canvas(1600, round(b + SH * k + 30), title)
    for n, (y, s, name) in enumerate(((a, first, HOME),
                                      (b, second, "shot-popup"))):
        number(c, x + 28, y - 40, n + 1)
        c.text(x + 70, y - 28, s, 32, bold=True, colour=TITLE, room=930)
        screen = Screen(c, name, lang, x, y, k)
        if n:
            screen.frame(872, 476, 140, 73)
        else:
            screen.frame(190, 6, 280, 48)
            c.text(*screen.at(330, 40), here, 30, bold=True, ha="center",
                   colour="white", room=270)
    return c


PICTURES = {
    "first-logs-card": card,
    "first-logs-shot": shot,
    "first-receiver-path": path,
    "first-receiver-states": states,
    **{name: (lambda lang, name=name: way(name, lang)) for name in WAY_MARKS},
    **{name: (lambda lang, name=name: glance(name, lang)) for name in MARKS},
}
