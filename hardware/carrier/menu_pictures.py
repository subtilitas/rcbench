"""The pictures at the start of the menu pages and of docs/FirstMotor.md.

gen_build_pictures.py draws them.  Each is a screen of docs/img and docs/img/de
that tools/render_ui.py writes, with numbers and one line for each number
below; first-motor-wiring is drawn.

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

ORANGE, BROWN = "#f39c12", "#5d3a1a"

# The tile MOTOR & ESC on the start page, and OUTPUTS on SETUP.
MOTOR = (10, 70, 243, 255)
OUTPUTS = (686, 69, 328, 129)

# The place under ARM and under OPTIONS from which an arrow meets no other
# control.
ARM = ((380, 582), (456, 552))
OPTIONS = ((990, 582), (914, 552))


# --- the first motor's wires -------------------------------------------------

WIRING = {
    "de": ("So schließt du den Motor an", "Servo-Port (J2)",
           "Platz 2, von links",
           (("oben: Impuls (Signal)", "orange, gelb oder weiß"),
            ("Mitte: rot", "bleibt frei und isoliert"),
            ("unten: Minus", "braun oder schwarz")),
           "Motorregler", "Motor", ("fest montiert,", "ohne Propeller"),
           "Akku",
           "zuletzt anstecken,", "zuerst abziehen"),
    "en": ("How to connect the motor", "Servo port (J2)",
           "place 2, from the left",
           (("top: signal", "orange, yellow or white"),
            ("middle: red", "stays free and insulated"),
            ("bottom: minus", "brown or black")),
           "ESC", "Motor", ("mounted solid,", "no propeller"), "Battery",
           "plug in last,", "unplug first"),
}


def wiring(lang):
    """The ESC between the servo port, its battery and the motor."""
    (title, port, place, wires, esc, motor, solid, pack, last,
     first) = WIRING[lang]
    c = Canvas(1600, 1010, title)
    # The enlarged port with the places counted.
    part, (one, four) = BIG[0]
    k, x, y = 1.5, 40, 200
    c.rect(20, 90, 430, 420, CARD, MARK, 4, 12)
    c.text(40, 134, port, 34, bold=True, room=390)
    c.image(PARTS / "bench_ports_rows.png", x, y, part[2] * k, part[3] * k,
            part)
    at = [x + (one - part[0] + (four - one) * i / 3) * k for i in range(4)]
    for i, px in enumerate(at):
        c.text(px, 188, str(i + 1), 40 if i == 1 else 30, bold=i == 1,
               ha="center", colour=BLUE if i == 1 else INK)
    c.rect(at[1] - 28, y + 14, 66, 216, edge=BLUE, line=6, round_=10)
    c.text(40, 553, place, 30, bold=True, colour=BLUE, room=420)
    # The 3 wires to the ESC: the middle one ends in tape.
    for i, (colour, (head, s)) in enumerate(
            zip((ORANGE, RED, BROWN), wires, strict=True)):
        wy = 200 + 120 * i
        if i == 1:
            c.line([(860, wy), (1010, wy)], colour, 12)
            c.rect(825, wy - 17, 60, 34, "#222222", round_=8)
        else:
            c.line([(450, wy), (1010, wy)], colour, 12)
        c.text(480, wy - 46 if i != 1 else wy - 8, head, 28, bold=True,
               room=340 if i == 1 else 520)
        c.text(480, wy - 16 if i != 1 else wy + 26, s, 25,
               room=335 if i == 1 else 520)
    c.rect(1010, 160, 270, 320, "#2f3b4a", "#111111", 3, 14)
    c.text(1145, 334, esc, 34, bold=True, ha="center", colour="white",
           room=250)
    # The motor on its bracket.
    for i in range(3):
        c.line([(1280, 262 + 58 * i), (1400, 262 + 58 * i)], "#222222", 9)
    c.rect(1548, 200, 26, 240, "#8a6a4a", "#5b3f22", 3)
    c.rect(1500, 285, 49, 70, "#777777", "#333333", 3)
    c.disc(1445, 320, 78, "#b9c0c7", "#333333", 5)
    c.disc(1445, 320, 16, "#444444")
    c.text(1445, 212, motor, 32, bold=True, ha="center", room=200)
    for i, s in enumerate(solid):
        c.text(1575, 490 + 38 * i, s, 28, ha="right", bold=True,
               colour=TITLE, room=280)
    # The battery below the ESC.
    for wx, colour in ((1105, RED), (1185, "#222222")):
        c.line([(wx, 480), (wx, 720)], colour, 14)
    c.rect(1075, 610, 140, 60, "#e0b030", "#7a5a10", 4, 8)
    c.rect(960, 720, 370, 150, "#3b6ea5", "#16324f", 4, 14)
    c.text(1145, 808, pack, 36, bold=True, ha="center", colour="white")
    c.arrow(840, 640, 1068, 640, 8)
    c.rect(440, 580, 400, 120, CARD, MARK, 4, 12)
    c.text(640, 630, last, 32, bold=True, ha="center", room=380)
    c.text(640, 674, first, 32, bold=True, ha="center", room=380)
    c.text(30, 960, NOTE[lang], 28, colour=INK, room=1540)
    return c


NOTE = {
    "de": "Den Strom für den Motor liefert der Akku, nicht die RCbench.",
    "en": "The current for the motor comes from the battery, not from the "
          "RCbench.",
}


# --- the way to a page -------------------------------------------------------

WAY = {
    "de": {
        "outputs": ("Den Platz J2-2 für den Motorregler anmelden",
                    "Startseite: SETUP antippen", "SETUP: OUTPUTS antippen",
                    (("PROTOKOLL", "antippen und MOTOR PWM wählen."),
                     ("J2-2", "antippen. Das Kästchen ist dann gefüllt."))),
        "way": ("So kommst du zum Gasregler",
                "Startseite: MOTOR & ESC", "Bei ZIEL steht J2-2", ()),
    },
    "en": {
        "outputs": ("Assign the place J2-2 to the ESC",
                    "Start page: tap SETUP", "SETUP: tap OUTPUTS",
                    (("PROTOCOL:", "tap it and choose MOTOR PWM."),
                     ("J2-2:", "tap it. Its box is filled then."))),
        "way": ("The way to the throttle",
                "Start page: MOTOR & ESC", "TARGET reads J2-2", ()),
    },
}


def way(what, lang):
    """The start page and a second screen; for OUTPUTS the page below."""
    title, first, second, rows = WAY[lang][what]
    k, top = 1.25, 640
    below = SH * k + 176 if rows else 20
    c = Canvas(1600, round(top + below), title)
    if not rows:
        pair(c, lang, ((HOME, MOTOR, first),
                       ("motor-first-rbmod", (738, 370, 266, 46), second)))
        return c
    pair(c, lang, ((HOME, SETUP, first), ("setup-rbmod", OUTPUTS, second)))
    screen = Screen(c, "outputs-motor-rbmod", lang, (1600 - SW * k) / 2, top,
                    k)
    screen.mark(3, (-68, 136), (18, 136))
    screen.mark(4, (215, 260), (326, 192))
    legend(c, top + SH * k + 16, rows, 3)
    return c


# --- a screen and what is where ----------------------------------------------

# For each picture its screen and, for each number, the disc and the tip.
MARKS = {
    "first-motor-arm": ("motor-first-rbmod", (
        ((684, -42), (684, 14)), ((1092, 392), (1004, 392)), ARM)),
    "first-motor-live": ("motor-first-armed-rbmod", (
        ((650, -42), (650, 10)), ((270, 382), (166, 418)), ARM,
        ((980, -42), (960, 14)))),
    "menu-motor": ("motor-first-meter-rbmod", (
        ((-68, 87), (10, 87)), ((-68, 270), (16, 270)),
        ((-68, 432), (18, 432)), ARM, ((1092, 220), (1016, 220)),
        ((1092, 392), (1004, 392)), OPTIONS)),
    "menu-supply": ("supply-rbmod", (
        ((-68, 379), (18, 379)), ((-68, 461), (18, 461)), ARM,
        ((1092, 210), (1016, 210)), OPTIONS)),
    "menu-receiver": ("analyser-rbmod", (
        ((372, -42), (372, 68)), ((472, -42), (474, 68)),
        ((300, 582), (300, 490)), ((1092, 112), (1008, 112)),
        ((-68, 300), (10, 300)))),
    "menu-logs": ("logs", (
        ((-68, 135), (12, 135)), ((-68, 219), (14, 219)),
        ((1092, 472), (1018, 472)), ((1092, 84), (1018, 84)),
        ((1092, 527), (1016, 527)))),
    "menu-files": ("files", (
        ((-68, 270), (8, 270)), ((1092, 270), (1018, 270)),
        ((206, 582), (206, 498)), ((1092, 472), (1018, 472)))),
    "menu-program": ("motor-program-rbmod", (
        ((-68, 149), (18, 149)), ((-68, 205), (18, 205)),
        ((-68, 261), (18, 261)))),
    "menu-stick": ("motor-stick-items-rbmod", (
        ((1092, 104), (985, 104)), ((-68, 275), (16, 275)), ARM)),
    "menu-esc-wire": ("motor-wire-hand-rbmod", (
        ((-68, 170), (6, 170)), ((-68, 226), (6, 226)),
        ((-68, 527), (10, 527)))),
    "menu-yge": ("motor-yge-hand-rbmod", (
        ((-68, 170), (6, 170)), ((-68, 226), (6, 226)),
        ((-68, 527), (10, 527)))),
}

TEXTS = {
    "de": {
        "first-motor-arm": ("Den Motorregler einschalten", (
            ("SICHER", "heißt: An der RCbench ist alles aus. Der Akku "
                       "bleibt an."),
            ("J2-2", "muss hier stehen, denn da steckt dein Regler."),
            ("MOTOR EIN", "2 Sekunden gedrückt halten."))),
        "first-motor-live": ("Gas geben", (
            ("MOTOR EIN", "in Rot: Der Motor kann anlaufen."),
            ("Hier ziehen,", "langsam nach rechts. Der Motor läuft an."),
            ("MOTOR AUS", "antippen, wenn du fertig bist."),
            ("STOP", "drücken, wenn etwas nicht stimmt."))),
        "menu-motor": ("MOTOR & ESC auf einen Blick", (
            ("LIVE", "lässt den Motor laufen, PROGRAMMIEREN stellt den "
                     "Regler ein."),
            ("Grafik", "der letzten 30 Sekunden."),
            ("Gas:", "am Balken ziehen."),
            ("MOTOR EIN:", "2 Sekunden halten. Aus geht es mit einem Tipp."),
            ("Messwerte:", "Spannung, Strom, Leistung, Drehzahl."),
            ("ZIEL:", "der Platz, an dem dein Regler steckt."),
            ("OPTIONEN:", "Angaben zu Akku, Motor und Gasweg."))),
        "menu-supply": ("SUPPLY auf einen Blick", (
            ("SPANNUNG", "einstellen."),
            ("STROMBEGRENZUNG:", "mehr Strom lässt das Netzteil nicht zu."),
            ("NETZTEIL EIN", "2 Sekunden halten. Aus geht es mit einem Tipp."),
            ("Messwerte:", "was gerade wirklich anliegt und fließt."),
            ("OPTIONEN:", "Grenzen, und das Netzteil einmal freigeben."))),
        "menu-receiver": ("RECEIVER auf einen Blick", (
            ("Signalart:", "auf AUTO stellen, dann sucht die RCbench."),
            ("Platz,", "an dem der Empfänger steckt, hier J1-1."),
            ("PROG 5V EIN", "2 Sekunden halten: Spannung für den Empfänger."),
            ("LIVE", "in Grün heißt: Das Signal vom Sender kommt an."),
            ("Kanäle:", "Knüppel bewegen, die Linie bewegt sich mit."))),
        "menu-logs": ("LOGS auf einen Blick", (
            ("Ordner:", "BENCH für Läufe mit SERVO oder MOTOR EIN, "
                        "USER für Tests."),
            ("Aufzeichnung", "antippen. Der Name sagt, was lief."),
            ("ÖFFNEN", "zeigt sie als Grafik."),
            ("FILES:", "Dateien kopieren, umbenennen, löschen."),
            ("OPTIONEN:", "ob von selbst aufgezeichnet wird."))),
        "menu-files": ("FILES auf einen Blick", (
            ("Linker Bereich:", "ein Ordner der Karte."),
            ("Rechter Bereich:", "ein zweiter Ordner der Karte."),
            ("KOPIEREN", "legt die gewählte Datei in den anderen Bereich."),
            ("ÖFFNEN", "zeigt die gewählte Datei."))),
        "menu-program": ("Welcher Motorregler, welche Zeile?", (
            ("Regler, die du sonst", "mit dem Gasknüppel einstellst."),
            ("Regler mit der Software", "AM32, Bluejay, BLHeli_S, "
                                        "ESCape32."),
            ("Regler von YGE", "mit Telemetriekabel."))),
        "menu-stick": ("Einen Regler per Gasknüppel einstellen", (
            ("Weg:", "Hersteller und Modell, die du gewählt hast."),
            ("Werte", "mit - und + ändern. BEHALTEN ändert nichts."),
            ("START", "zeigt, wie viele Werte geändert werden."))),
        "menu-esc-wire": ("Mit dem Regler verbinden", (
            ("ZIEL:", "der Platz, an dem dein Regler steckt."),
            ("VERSORGUNG", "auf VON HAND: Der Regler läuft am Akku."),
            ("VERBINDEN", "2 Sekunden halten. Erst danach der Akku."))),
        "menu-yge": ("Mit dem YGE-Regler verbinden", (
            ("PORT:", "der Platz, an dem das Telemetriekabel steckt."),
            ("VERSORGUNG", "auf VON HAND: Der Regler läuft am Akku."),
            ("VERBINDEN", "2 Sekunden halten. Erst danach der Akku."))),
    },
    "en": {
        "first-motor-arm": ("Switch the ESC on", (
            ("SAFE", "means at rest: the ESC gets no signal."),
            ("J2-2", "must stand here, because your ESC is plugged in there."),
            ("ARM", "(switch on): hold it for 2 seconds."))),
        "first-motor-live": ("Open the throttle", (
            ("ARMED", "in red means: switched on."),
            ("Drag here,", "slowly to the right. The motor starts."),
            ("DISARM", "(switch off): tap it when you are done."),
            ("STOP:", "press it when something is wrong."))),
        "menu-motor": ("MOTOR & ESC at a glance", (
            ("LIVE", "runs the motor, PROGRAM sets up the ESC."),
            ("Plot", "of the last 30 seconds."),
            ("Throttle:", "drag the bar."),
            ("ARM", "(switch on) and DISARM (switch off)."),
            ("Readings:", "voltage, current, power, speed."),
            ("TARGET:", "the place your ESC is plugged into."),
            ("OPTIONS:", "battery, motor and throttle range."))),
        "menu-supply": ("SUPPLY at a glance", (
            ("VOLTAGE:", "set it here."),
            ("CURRENT LIMIT:", "the supply unit allows no more current."),
            ("OUTPUT ON:", "hold for 2 seconds. A tap switches it off."),
            ("Readings:", "the real voltage and current."),
            ("OPTIONS:", "limits, and enabling the supply unit once."))),
        "menu-receiver": ("RECEIVER at a glance", (
            ("Kind of signal:", "set it to AUTO, the RCbench searches."),
            ("Place", "the receiver is plugged into, here J1-1."),
            ("PROG 5V ON:", "hold for 2 seconds: voltage for the receiver."),
            ("LIVE", "in green means: the transmitter's signal arrives."),
            ("Channels:", "move a stick, its line moves along."))),
        "menu-logs": ("LOGS at a glance", (
            ("Folders:", "BENCH for runs with ARM, USER for tests."),
            ("Recording:", "tap it. The name says what ran."),
            ("OPEN", "shows it as a plot."),
            ("FILES:", "copy, rename and delete files."),
            ("OPTIONS:", "whether the RCbench records on its own."))),
        "menu-files": ("FILES at a glance", (
            ("Left pane:", "a folder of the card."),
            ("Right pane:", "a second folder of the card."),
            ("COPY", "puts the chosen file into the other pane."),
            ("OPEN", "shows the chosen file."))),
        "menu-program": ("Which ESC, which row?", (
            ("ESCs that you set up", "with the throttle stick otherwise."),
            ("ESCs with the software", "AM32, Bluejay, BLHeli_S, "
                                       "ESCape32."),
            ("ESCs from YGE", "with a telemetry cable."))),
        "menu-stick": ("Set up an ESC by throttle stick", (
            ("Path:", "the maker and the model that you chose."),
            ("Values:", "change them with - and +. KEEP changes nothing."),
            ("START", "shows how many values change."))),
        "menu-esc-wire": ("Connect to the ESC", (
            ("TARGET:", "the place your ESC is plugged into."),
            ("POWER", "to BY HAND: the ESC runs on its battery."),
            ("CONNECT:", "hold for 2 seconds. Only then the battery."))),
        "menu-yge": ("Connect to the YGE ESC", (
            ("PORT:", "the place the telemetry cable is plugged into."),
            ("POWER", "to BY HAND: the ESC runs on its battery."),
            ("CONNECT:", "hold for 2 seconds. Only then the battery."))),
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
    "first-motor-wiring": wiring,
    "first-motor-outputs": lambda lang: way("outputs", lang),
    "first-motor-way": lambda lang: way("way", lang),
    **{name: (lambda lang, name=name: glance(name, lang)) for name in MARKS},
}
