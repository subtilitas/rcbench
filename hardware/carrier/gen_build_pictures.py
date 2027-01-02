#!/usr/bin/env python3
r"""Draw the pictures of docs/BuildBench.md, Home.md and FirstServo.md.

    uv run --with matplotlib==3.10.8 python \
        hardware/carrier/gen_build_pictures.py [--check] [NAME ...]

Writes docs/img/NAME.png in English and docs/img/de/NAME.png in German, 1600
pixels wide.  NAME is one of the names in PICTURES; without a name all are
drawn.  --check draws into memory and exits 1 when a picture differs from its
file.  --out takes another folder than docs/img.

The photos of boards are renders of hardware/mechanical/renders, shown
unchanged: arrows and texts are a layer on top.  The two measuring pictures
stand on images/pads-top.png, and their rings take the places of the pads from
kicad/rbmod.kicad_pcb, so gen_pad_maps.py runs first when the board changes.
The pictures of docs/FirstServo.md are in first_servo_pictures.py, those of
docs/FirstSweep.md, FirstServoTest.md, FirstLimitRun.md and FirstRudder.md in
servo_pages_pictures.py with their flows in flow_pictures.py, those of
docs/FirstBalance.md in first_balance_pictures.py, those of
docs/FirstLinkage.md in first_linkage_pictures.py, those of
docs/FirstMotor.md and of the menu pages in menu_pictures.py, those of
docs/FirstSupply.md and docs/FirstSetup.md in supply_setup_pictures.py, those
of docs/FirstLogs.md and docs/FirstReceiver.md in menu_first_pictures.py, those
of docs/FirstBusSensor.md in bus_sensor_pictures.py, those
of docs/Home.md and docs/FirstRun.md in start_pictures.py.  They show screens
of docs/img, so tools/render_ui.py runs first when a screen changes.  The
plans of the menus are in menu_plan_pictures.py and show no screen.
A text that does not fit its box or column ends the run with an error.

SPDX-License-Identifier: MIT
"""

from __future__ import annotations

import argparse
import io
import pathlib
import sys

import bus_sensor_pictures
import first_balance_pictures
import first_linkage_pictures
import first_servo_pictures
import flow_pictures
import gen_pad_maps as maps
import menu_first_pictures
import menu_pictures
import menu_plan_pictures
import servo_pages_pictures
import start_pictures
import supply_setup_pictures
from build_canvas import CARD, INK, MARK, SOFT, TITLE, Canvas
from PIL import Image

HERE = pathlib.Path(__file__).resolve().parent
ROOT = HERE.parents[1]
RENDERS = ROOT / "hardware" / "mechanical" / "renders"
PADS = HERE / "images" / "pads-top.png"
LANGS = ("en", "de")

RED, GREEN, BLUE, DARK = "#d32f2f", "#2e7d32", "#1565c0", "#2b2b2b"
ORANGE, VIOLET = "#e07b20", "#7b1fa2"


def labels(c, at, rows, texts):
    """Arrows and labels on a render.

    Args:
        c: The canvas.
        at: Where the render's upper left corner is, units.
        rows: (key, x, y and width of the label, target in the render,
            start of the arrow) for each label.
        texts: The head and the lines of each key.
    """
    for _key, _x, _y, _w, tx, ty, sx, sy in rows:
        c.arrow(sx, sy, at[0] + tx, at[1] + ty)
    for key, x, y, w, *_ in rows:
        head, *lines = texts[key]
        c.box(x, y, w, head, lines)


# --- step 1: the parts -------------------------------------------------------

PARTS = {
    "de": (
        "Alle Teile",
        ("Bild", "Teil", "Anzahl", "Wofür?", "Woher?"),
        (("pcb/panel_7b", "Panel", "Waveshare ESP32-P4-WIFI6-Touch-LCD-7B",
          "1", "Bildschirm und Rechner. Damit bedienst du die RCbench.",
          "Amazon oder Waveshare. Vorher fragen: Chip-Revision 3.2"),
         ("pcb/rbmod_v2_smd", "Carrier", "rbmod V2, mit bestückten "
          "Kleinteilen", "1", "Die Grundplatine. Sie verbindet alles.",
          "Sammelbestellung im RC-Network, oder selbst fertigen lassen"),
         ("pcb/rp2350_can", "RP2350-CAN", "von Waveshare, der zweite kleine "
          "Rechner", "1", "Steuert Servo und Motorregler und misst.",
          "Amazon oder Waveshare"),
         ("pcb/ina3221_module", "INA3221", "von DAOKAI, 3 Kanäle, Aufdruck "
          "R100", "1", "Misst Strom und Spannung der Servos.", "Amazon"),
         ("pcb/usbc_pd_trigger", "USB-C-Platine", "PD-Trigger, 31 x 20mm, "
          "mit 3 Schaltern", "1", "Holt 15V vom Steckernetzteil.",
          "Amazon (ARCELI), 3 Stück im Pack"),
         ("pcb/dcdc_buck_mini", "Spannungswandler", "Mini560, Ausgang 5V, "
          "mit EN-Anschluss", "2", "Machen aus 15V die 5V: einer für das "
          "Panel, einer zum Programmieren der Servos.",
          "Amazon, 6 Stück im Pack. Vorher prüfen: 5V, 30 x 18mm, "
          "Anschluss EN"),
         ("pcb/pd_buck_weact_pdmini", "PD mini", "WeAct PD Power Mini V1 "
          "Buck", "1", "Liefert die einstellbare Spannung für Servo oder "
          "Regler, 1 bis 14V.", "AliExpress, Shop des Herstellers: "
          "WeActStudio.aliexpress.com"),
         ("casing/rcbench_case_body", "Gehäuse", "aus dem 3D-Drucker", "1",
          "Hält alles zusammen.", "Druckdatei beim Projekt")),
        "Kleinteile und Werkzeug",
        (("Stecker", "Stiftleisten sind bei der Platine aus der "
          "Sammelbestellung dabei. Selbst besorgen: 2 JST-PH mit 2 Pins, "
          "3 JST-PH mit 4 Pins (Rastermaß 2,0mm, Amazon: QWORK)"),
         ("Buchsen und Taster", "1 XT60-Buchse zum Einbau (XT60E-F, Amazon: "
          "RUNCCI-YUN), 1 USB-C-Verlängerung zum Einbau mit Winkelstecker "
          "(USB 3.1 oder 3.2, Amazon: HuaLiSiJi), 1 USB-C-Stecker mit "
          "Lötpunkten (für den PD mini, Amazon), 1 STOP-Taster (Not-Aus "
          "16mm, rastend, mit Öffner NC, Amazon: Leloco)"),
         ("Schrauben", "Einkaufsliste mit Reserve: 12 Senkkopf M3x6, "
          "6 Senkkopf M2,5x16, 8 Kunststoffscheiben M3 (7mm, 0,5mm dick), "
          "10 Gewindeeinsätze M3, 4mm lang. Der PD mini bringt seine "
          "4 Schrauben mit."),
         ("Kabel", "Fertig gecrimpt bei der Platine aus der "
          "Sammelbestellung dabei. Selbst besorgen: Litze 1 bis 1,5mm² für "
          "PD mini und XT60"),
         ("Werkzeug", "Lötkolben, Lötzinn, Seitenschneider, Multimeter, "
          "Computer mit USB"),
         ("Steckernetzteil", "mit USB-C und PD, mindestens 45W, 15V bei 3A "
          "(Amazon: Anker 65W). Im Laden heißt es meist "
          "USB-C-Ladegerät."),
         ("Speicherkarte", "1 microSD-Karte, für die gespeicherten "
          "Messungen. Es geht auch ohne."))),
    "en": (
        "All parts",
        ("Picture", "Part", "Count", "What for?", "Where from?"),
        (("pcb/panel_7b", "Panel", "Waveshare ESP32-P4-WIFI6-Touch-LCD-7B",
          "1", "Screen and computer. You operate the RCbench with it.",
          "Amazon or Waveshare. Ask first: chip revision 3.2"),
         ("pcb/rbmod_v2_smd", "Carrier", "rbmod V2, with its small parts "
          "fitted", "1", "The base board. It connects everything.",
          "Group order at RC-Network (German forum), or have it made"),
         ("pcb/rp2350_can", "RP2350-CAN", "by Waveshare, the second small "
          "computer", "1", "Drives servo and motor controller, and "
          "measures.", "Amazon or Waveshare"),
         ("pcb/ina3221_module", "INA3221", "by DAOKAI, 3 channels, print "
          "R100", "1", "Measures the current and voltage of the servos.",
          "Amazon"),
         ("pcb/usbc_pd_trigger", "USB-C board", "PD trigger, 31 x 20mm, "
          "with 3 switches", "1", "Gets 15V from the USB-C charger.",
          "Amazon (ARCELI), 3 in the pack"),
         ("pcb/dcdc_buck_mini", "Voltage converter", "Mini560, 5V output, "
          "with EN pad", "2", "Make 5V from the 15V: one for the panel, one "
          "for programming the servos.",
          "Amazon, 6 in the pack. Check first: 5V, 30 x 18mm, pad EN"),
         ("pcb/pd_buck_weact_pdmini", "PD mini", "WeAct PD Power Mini V1 "
          "Buck", "1", "Gives the adjustable voltage for servo or motor "
          "controller, 1 to 14V.", "AliExpress, shop of the maker: "
          "WeActStudio.aliexpress.com"),
         ("casing/rcbench_case_body", "Case", "from the 3D printer", "1",
          "Holds everything together.", "Print file in the project")),
        "Small parts and tools",
        (("Connectors", "The pin headers come with the board from the group "
          "order. Get yourself: 2 JST PH with 2 pins, 3 JST PH with 4 pins "
          "(pitch 2.0mm, Amazon: QWORK)"),
         ("Sockets and button", "1 XT60 socket for panel mounting (XT60E-F, "
          "Amazon: RUNCCI-YUN), 1 USB-C extension for panel mounting with "
          "an angled plug (USB 3.1 or 3.2, Amazon: HuaLiSiJi), 1 USB-C plug "
          "with solder pads (for the PD mini, Amazon), 1 STOP button "
          "(emergency stop 16mm, latching, normally closed NC, Amazon: "
          "Leloco)"),
         ("Screws", "Shopping list with spares: 12 countersunk M3x6, "
          "6 countersunk M2.5x16, 8 plastic washers M3 (7mm, 0.5mm thick), "
          "10 threaded inserts M3, 4mm long. The PD mini comes with its "
          "4 screws."),
         ("Cables", "Ready crimped with the board from the group order. Get "
          "yourself: stranded wire 1 to 1.5mm² for PD mini and XT60"),
         ("Tools", "Soldering iron, solder, side cutters, multimeter, "
          "computer with USB"),
         ("USB-C charger", "with PD, at least 45W, 15V at 3A (Amazon: "
          "Anker 65W)"),
         ("Memory card", "1 microSD card, for the saved measurements. The "
          "RCbench also runs without it."))),
}


def parts(lang):
    """The table of all parts with a picture of each."""
    title, heads, rows, second, small = PARTS[lang]
    c = Canvas(1560, 1530, title)
    x = (44, 187, 502, 606, 1060)
    room = (115, 300, 95, 440, 456)
    c.rect(30, 92, 1500, 48, TITLE)
    for i, s in enumerate(heads):
        c.text(x[i], 123, s, 20, bold=True, colour="white", room=room[i])
    y = 140
    for pic, name, sub, count, use, source in rows:
        c.rect(30, y + 1, 1500, 106, "white")
        c.image(RENDERS / f"{pic}.png", 44, y + 10, 115, 86)
        lines = c.wrap(sub, 17, room[1])
        base = y + 60 - 10 * len(lines)
        c.text(x[1], base, name, 22, bold=True, room=room[1])
        for i, s in enumerate(lines):
            c.text(x[1], base + 23 + 20 * i, s, 17, colour=SOFT)
        c.text(x[2], y + 60, count, 20)
        for i, s in ((3, use), (4, source)):
            lines = c.wrap(s, 20, room[i])
            for n, part in enumerate(lines):
                c.text(x[i], y + 72 - 12 * len(lines) + 24 * n, part, 20,
                       room=room[i])
        y += 107
        c.line([(30, y), (1530, y)], "#cfd8e1", 1.2)
    c.text(30, y + 52, second, 26, bold=True, colour=TITLE)
    y += 70
    for head, s in small:
        lines, left = c.wrap(s, 20, 1220), c.wrap(head, 20, 225, True)
        h = 21 + 24 * max(len(lines), len(left))
        c.rect(30, y + 1, 1500, h - 1, "white")
        c.line([(30, y + h), (1530, y + h)], "#cfd8e1", 1.2)
        for texts, at, bold in ((left, 44, True), (lines, 292, False)):
            for i, part in enumerate(texts):
                c.text(at, y + h / 2 + 19 - 12 * len(texts) + 24 * i, part,
                       20, bold=bold)
        y += h
    if y > c.h - 10:
        raise ValueError(f"the table ends at {y}, the picture at {c.h}")
    return c


# --- step 2: the two small switches ------------------------------------------

TERMINATION = {
    "de": ("Der kleine Schalter am RP2350-CAN: in Richtung ON schieben",
           "USB-C-Buchse", "Grüne Klemme", "vergrößert",
           (("1.", "Schutzfolie abziehen, falls eine"),
            ("", "darauf klebt. Sie kommt nicht"),
            ("", "wieder drauf."),
            ("2.", "Den hellen Schieber bis zum"),
            ("", "Anschlag in Richtung ON schieben.")),
           "Am Computer erzeugtes Bild. Der RP2350-CAN sitzt hier schon auf "
           "dem Carrier."),
    "en": ("The small switch on the RP2350-CAN: push it towards ON",
           "USB-C socket", "Green terminal", "enlarged",
           (("1.", "Pull off the protective film, if"),
            ("", "there is one. It does not go"),
            ("", "back on."),
            ("2.", "Push the light slider towards ON"),
            ("", "as far as it goes.")),
           "Computer-made picture. The RP2350-CAN is already on the carrier "
           "here."),
}


def termination(lang):
    """The switch of the RP2350-CAN's 120Ω resistor.

    How the slider looks at ON is not known: the render shows it in the
    middle, and an arrow points towards the print ON.

    Returns:
        The canvas.
    """
    title, usb, clamp, larger, steps, note = TERMINATION[lang]
    c = Canvas(1800, 1040, title)
    x, y, k = 30, 100, 0.7
    render = RENDERS / "pcb" / "rp2350_can_on_carrier.png"
    c.image(render, x, y, 1600 * k, 1200 * k)
    cut = (955, 262, 376, 240)
    q, dx, dy = 1.6, 1185, 250
    w, h = cut[2] * q, cut[3] * q
    fx, fy = x + cut[0] * k, y + cut[1] * k
    c.line([(fx + cut[2] * k, fy), (dx, dy)], MARK, 4)
    c.line([(fx + cut[2] * k, fy + cut[3] * k), (dx, dy + h)], MARK, 4)
    c.rect(fx, fy, cut[2] * k, cut[3] * k, edge=MARK, line=6, round_=8)
    c.image(render, dx, dy, w, h, cut)
    c.rect(dx, dy, w, h, edge=MARK, line=6)
    c.arrow(dx + (1170 - cut[0]) * q, dy + (323 - cut[1]) * q,
            dx + (1092 - cut[0]) * q, dy + (287 - cut[1]) * q, 9)
    for s, bx, by, tx, ty in ((usb, 50, 480, 330, 800),
                              (clamp, 560, 120, 1180, 190)):
        c.line([(bx + 85, by + 22), (x + tx * k, y + ty * k)], TITLE, 4)
        c.rect(bx, by, 170, 44, "white", TITLE, 2, 8)
        c.text(bx + 85, by + 30, s, 21, ha="center", room=164)
    c.text(dx + w / 2, dy - 18, larger, 21, ha="center", colour=SOFT)
    c.rect(dx, 690, w, 250, CARD, MARK, 3, 12)
    for i, (n, s) in enumerate(steps):
        c.text(dx + 24, 738 + 42 * i, n, 25, bold=True)
        c.text(dx + 66, 738 + 42 * i, s, 25, room=w - 76)
    c.text(x, c.h - 30, note, 19, colour=SOFT)
    return c


DIP = {
    "de": ("USB-C-Platine: DIP-Schalter auf 15V stellen",
           ("3: ein", "Schieber zu „ON“"),
           ("1 und 2: aus", "Schieber zu den", "Zahlen"),
           "Für 15V:", "Schieber 1 und 2 zu den Zahlen = aus. Schieber 3 zu "
           "„ON“ = ein. Beides steht auf dem Schalter.",
           "Danach das Steckernetzteil anstecken, 15V zwischen VCC und GND "
           "nachmessen, wieder abziehen."),
    "en": ("USB-C board: set the DIP switch to 15V",
           ("3: on", "slider towards “ON”"),
           ("1 and 2: off", "sliders towards", "the numbers"),
           "For 15V:", "sliders 1 and 2 towards the numbers = off. Slider 3 "
           "towards “ON” = on. Both are printed on the switch.",
           "Then plug in the USB-C charger, measure 15V between VCC and "
           "GND, and unplug it again."),
}


def dip(lang):
    """The DIP switch of the USB-C board at 15V: 1 and 2 off, 3 on."""
    title, on, off, head, first, second = DIP[lang]
    c = Canvas(1760, 900, title)
    c.image(RENDERS / "pcb" / "usbc_pd_trigger.png", 30, 150, 720, 540)
    c.disc(285, 336, 84, edge=MARK, line=6)
    x, y = 810, 90
    c.image(RENDERS / "pcb" / "usbc_pd_trigger_dip.png", x, y, 600, 640,
            (300, 60, 600, 640))
    c.rect(x, y, 600, 640, edge=MARK, line=5)
    c.arrow(368, 322, 806, 300, 5)
    c.arrow(1440, 285, x + 740 - 300, y + 436 - 60, 5)
    c.arrow(1440, 650, x + 630 - 300, y + 522 - 60, 5)
    c.box(1440, 250, 300, *on[:1], on[1:])
    c.box(1440, 600, 300, *off[:1], off[1:])
    c.rect(30, 765, 1700, 104, CARD, MARK, 3, 10)
    c.pair(54, 808, head, first, 24, 1652)
    c.text(54, 845, second, 24, room=1652)
    return c


# --- step 3: the carrier -----------------------------------------------------

CARRIER_ROWS = (
    ("j3", 20, 120, 390, 262, 312, 410, 190),
    ("j7", 20, 320, 320, 142, 375, 340, 365),
    ("rp", 20, 520, 320, 335, 405, 340, 560),
    ("buck", 20, 930, 390, 400, 585, 410, 960),
    ("usb", 560, 1060, 390, 600, 735, 740, 1060),
    ("can", 450, 75, 330, 510, 235, 640, 175),
    ("j1", 1390, 80, 350, 742, 152, 1390, 120),
    ("j2", 1390, 230, 350, 872, 216, 1390, 265),
    ("dip", 1000, 1060, 390, 636, 626, 1090, 1060),
    ("ina", 1390, 430, 350, 1040, 405, 1390, 480),
    ("pd", 1390, 800, 350, 1095, 530, 1390, 830),
)
CARRIER = {
    "de": ("Der Carrier: was sitzt wo?", {
        "j3": ("Sicherheitsleitung (J3)", "Hier hängt der STOP-Taster",
               "(Not-Aus), ein Öffner (NC)"),
        "j7": ("Stecker J7 zum Panel", "Versorgungsspannung",
               "des Panels, 5V"),
        "rp": ("RP2350-CAN", "Der zweite kleine", "Rechner"),
        "buck": ("Zwei Spannungswandler", "5V für das Panel und",
                 "5V zum Programmieren"),
        "usb": ("USB-C-Platine", "Versorgungsspannung, 15V",
                "vom Steckernetzteil"),
        "can": ("Grüne Klemme", "Datenleitung zum", "Panel (CAN)"),
        "j1": ("Programmierport (J1)", "von vorn rechts:",
               "Einstellungen im Servo ändern"),
        "j2": ("Servo-Port (J2)", "von vorn links:",
               "Servos bewegen und prüfen"),
        "dip": ("DIP-Schalter", "Auf 15V stellen:", "1 aus, 2 aus, 3 ein"),
        "ina": ("INA3221", "misst Strom und", "Spannung der Servos"),
        "pd": ("Kabel vom PD mini", "Hier wird der",
               "PD mini angelötet.")}),
    "en": ("The carrier: what goes where?", {
        "j3": ("Safety wire (J3)", "The STOP button (emergency",
               "stop) goes here, a normally", "closed (NC) button"),
        "j7": ("J7, to the panel", "Supply voltage",
               "of the panel, 5V"),
        "rp": ("RP2350-CAN", "The second small", "computer"),
        "buck": ("Two voltage converters", "5V for the panel and",
                 "5V for programming"),
        "usb": ("USB-C board", "Supply voltage, 15V",
                "from the USB-C charger"),
        "can": ("Green terminal", "Data wires to the", "panel (CAN)"),
        "j1": ("Programming port (J1)", "right, seen from the front:",
               "change settings in the servo"),
        "j2": ("Servo port (J2)", "left, seen from the front:",
               "move and test servos"),
        "dip": ("DIP switch", "Set it to 15V:", "1 off, 2 off, 3 on"),
        "ina": ("INA3221", "measures current and", "voltage of the servos"),
        "pd": ("Wires of the PD mini", "The PD mini is",
               "soldered on here.")}),
}


def carrier(lang):
    """The finished carrier with every board named."""
    title, texts = CARRIER[lang]
    c = Canvas(1760, 1190, title)
    at = (240, 110)
    c.image(RENDERS / "pcb" / "rbmod_v2.png", *at, 1280, 960)
    labels(c, at, CARRIER_ROWS, texts)
    return c


# --- steps 4 and 6: measuring on the pads ------------------------------------

class Pads:
    """The pad picture on a canvas, and the places of its pads."""

    X, Y, K = 20, 90, 0.72

    def __init__(self, c):
        """Put images/pads-top.png on the canvas."""
        self.c = c
        self.b = maps.Board(HERE / "kicad" / "rbmod.kicad_pcb")
        self.view = maps.View(self.b, False)
        c.image(PADS, self.X, self.Y, maps.WIDTH * self.K,
                maps.HEIGHT * self.K)

    def at(self, x, y):
        """A pixel of the pad picture as a place on the canvas."""
        return self.X + x * self.K, self.Y + y * self.K

    def pad(self, ref, num, net, nth=0):
        """The place of a pad, whose net has to be net.

        Returns:
            x and y on the canvas.

        Raises:
            ValueError: the pad carries another net.
        """
        p = [p for p in self.b.parts[ref].pads if p["num"] == str(num)][nth]
        if p["net"] != net:
            raise ValueError(f"{ref} pad {num} is {p['net']}, not {net}")
        return self.at(self.view.px(p["x"]), self.view.py(p["y"]))

    def row(self, ref, nets):
        """The first and last place of the + pads of J1 or J2.

        Returns:
            Two pairs of x and y on the canvas.

        Raises:
            ValueError: the middle column carries other nets.
        """
        part = self.b.parts[ref]
        x = sorted({round(p["x"], 2) for p in part.pads})[1]
        mid = sorted((p for p in part.pads if abs(p["x"] - x) < 0.01),
                     key=lambda p: p["y"])
        if {p["net"] for p in mid} != nets:
            raise ValueError(f"{ref}: the middle row is not {nets}")
        return [self.at(self.view.px(p["x"]), self.view.py(p["y"]))
                for p in (mid[0], mid[-1])]


CONTINUITY = {
    "de": ("Durchgangsprüfung: Kabel und Steckernetzteil sind abgesteckt",
           "Hier darf es nicht dauerhaft piepen",
           ("USB-C-Platine: +15V und GND",
            "Stecker J7: Stift 1 (+5V) und Stift 3 (GND)",
            "Stecker J4: +3.3V und GND"),
           "Kurzer Piepser: normal (Kondensator). Dauerton: Kurzschluss.",
           "Hier muss es piepen",
           ("Stecker J7: Stift 1 und 2, dann Stift 3 und 4",
            "PD-mini-Anschluss (VCC) und das INA3221-Loch PDMINI"),
           "Piept es nicht, ist eine Lötstelle nicht verbunden.",
           "Stecker J7 vergrößert, von oben", "4: piept",
           "2: darf nicht dauerhaft piepen",
           "Messspitzen ein paar Sekunden dranhalten:",
           "Beim kurzen Piepser lädt sich nur ein Kondensator auf."),
    "en": ("Continuity check: cables and USB-C charger are unplugged",
           "Here it must not keep beeping",
           ("USB-C board: +15V and GND",
            "Connector J7: pin 1 (+5V) and pin 3 (GND)",
            "Connector J4: +3.3V and GND"),
           "Short beep: normal (capacitor). Steady tone: short circuit.",
           "Here it must beep",
           ("Connector J7: pins 1 and 2, then pins 3 and 4",
            "PD mini pad (VCC) and the INA3221 hole PDMINI"),
           "No beep means a solder joint is not connected.",
           "Connector J7 enlarged, from above", "4: beeps",
           "2: must not keep beeping",
           "Hold the probes on for a few seconds:",
           "A short beep is only a capacitor that charges."),
}


def card(c, y, colour, head, rows, foot, values=()):
    """A card with numbered lines at the right; its height comes back."""
    x, h = 1050, 118 + 58 * len(rows)
    c.rect(x, y, 690, h, "white", colour, 4, 12)
    c.text(x + 22, y + 42, head, 27, bold=True, colour=colour, room=646)
    for i, (n, s) in enumerate(rows):
        c.number(x + 42, y + 84 + 58 * i, n, colour)
        if values:
            c.text(x + 668, y + 95 + 58 * i, values[i], 32, bold=True,
                   ha="right", colour=colour)
        c.text(x + 74, y + 92 + 58 * i, s, 21, room=480 if values else 600)
    c.text(x + 22, y + h - 18, foot, 19, colour=SOFT, room=650)
    return h


def continuity(lang):
    """Five measurements with the beeper, before the first voltage."""
    (title, quiet, quiet_rows, quiet_foot, loud, loud_rows, loud_foot,
     big, beeps, silent, hold, why) = CONTINUITY[lang]
    c = Canvas(1760, 1130, title)
    p = Pads(c)
    # 1: the USB-C board
    a, b = p.pad("M6", 2, "GND"), p.pad("M6", 1, "+15V")
    c.line([(a[0], a[1] + 18), (b[0], b[1] - 18)], RED, 5)
    for q in (a, b):
        c.disc(*q, 18, edge=RED, line=4)
    c.number(a[0] + 52, (a[1] + b[1]) / 2, 1, RED)
    # 2 and 4: J7, its four pins and their names in one frame
    a, b = p.pad("J7", 1, "+5V"), p.pad("J7", 4, "GND")
    p.pad("J7", 2, "+5V")
    p.pad("J7", 3, "GND")
    c.rect(a[0] - 12, a[1] - 66, b[0] - a[0] + 24, 78, edge=RED, line=4,
           round_=8)
    mid = (a[0] + b[0]) / 2
    c.number(mid - 22, a[1] - 88, 2, RED)
    c.number(mid + 22, a[1] - 88, 4, GREEN)
    # 3: J4
    a, b = p.pad("J4", 1, "+3.3V"), p.pad("J4", 4, "GND")
    c.line([(a[0], a[1] + 9), (a[0], a[1] + 14), (b[0], b[1] + 14),
            (b[0], b[1] + 9)], RED, 4)
    for q in (a, b):
        c.disc(*q, 9.5, edge=RED, line=4)
    c.number((a[0] + b[0]) / 2, a[1] - 92, 3, RED)
    # 5: the PD mini's pad and its hole on the INA3221
    a, b = p.pad("M5", 10, "VCC_PDMINI"), p.pad("J8", 1, "VCC_PDMINI")
    n = ((a[0] - b[0]) ** 2 + (a[1] - b[1]) ** 2) ** 0.5
    ux, uy = (a[0] - b[0]) / n, (a[1] - b[1]) / n
    c.line([(a[0] - ux * 22, a[1] - uy * 22),
            (b[0] + ux * 17, b[1] + uy * 17)], GREEN, 5)
    c.disc(*a, 22, edge=GREEN, line=4)
    c.rect(b[0] - 15, b[1] - 15, 30, 30, edge=GREEN, line=4, round_=4)
    c.number(*p.at(1035, 1120), 5, GREEN)

    y = 100
    y += card(c, y, RED, quiet, list(enumerate(quiet_rows, 1)),
              quiet_foot) + 26
    y += card(c, y, GREEN, loud, list(enumerate(loud_rows, 4)),
              loud_foot) + 26
    x = 1050
    c.rect(x, y, 690, 330, CARD, MARK, 3, 12)
    c.text(x + 22, y + 40, big, 24, bold=True, room=646)
    a, base = x + 130, y + 175
    for i, (s, colour) in enumerate((("+5V", ORANGE), ("+5V", ORANGE),
                                     ("GND", DARK), ("GND", DARK))):
        px = a + i * 145
        c.text(px, base - 62, s, 24, bold=True, ha="center", colour=colour)
        if i:
            c.disc(px, base, 32, fill=colour)
        else:
            c.rect(px - 32, base - 32, 64, 64, colour)
        c.text(px, base + 11, str(i + 1), 30, bold=True, ha="center",
               colour="white")
    c.line([(a + 12, base + 40), (a + 12, base + 108), (a + 278, base + 108),
            (a + 278, base + 40)], RED, 5)
    for x1, x2, at in ((a - 12, a + 145, a + 82),
                       (a + 302, a + 435, a + 368)):
        c.line([(x1, base + 40), (x1, base + 62), (x2, base + 62),
                (x2, base + 40)], GREEN, 5)
        c.text(at, base + 90, beeps, 22, bold=True, ha="center",
               colour=GREEN)
    c.text(a + 145, base + 138, silent, 22, bold=True, ha="center",
           colour=RED)
    c.text(x, y + 366, hold, 20, colour=SOFT, room=690)
    c.text(x, y + 394, why, 20, colour=SOFT, room=690)
    return c


VOLTAGE = {
    "de": ("Spannung messen: Welche Spannung muss wo anliegen?",
           "schwarz: GND", "Hier muss Spannung anliegen",
           ("USB-C-Platine, +15V", "Stecker J7, Stift 1 (Panel)",
            "Stecker J4, Stift 1"), ("15V", "5V", "3,3V"),
           "1 zeigt nur 5V? DIP-Schalter und Steckernetzteil prüfen "
           "(15V, 45W).",
           "Hier darf keine Spannung anliegen",
           ("Servo-Port (J2), mittlere Reihe",
            "Programmierport (J1), mittlere Reihe"),
           "Diese Anschlüsse schaltet die RCbench erst später ein.",
           "So misst du",
           ("Multimeter auf Gleichspannung (V mit geradem Strich), "
            "Bereich 20V.",
            "Schwarze Messspitze bleibt auf GND der USB-C-Platine.",
            "Rote Messspitze nacheinander auf die Punkte 1 bis 5.",
            "Stimmt ein Wert nicht: Steckernetzteil abziehen, dann "
            "suchen.")),
    "en": ("Measuring voltage: which voltage belongs where?",
           "black: GND", "Here there must be voltage",
           ("USB-C board, +15V", "Connector J7, pin 1 (panel)",
            "Connector J4, pin 1"), ("15V", "5V", "3.3V"),
           "1 reads only 5V? Check DIP switch and charger (15V, 45W).",
           "Here there must be no voltage",
           ("Servo port (J2), middle row",
            "Programming port (J1), middle row"),
           "The RCbench switches these ports on later.",
           "How to measure",
           ("Multimeter to DC voltage (V with a straight line), range 20V.",
            "The black probe stays on GND of the USB-C board.",
            "The red probe goes to the points 1 to 5, one by one.",
            "If a value is wrong: unplug the charger, then search.")),
}


def voltage(lang):
    """Five points to measure with the USB-C charger plugged in."""
    (title, black, live, live_rows, values, live_foot, dead, dead_rows,
     dead_foot, how, steps) = VOLTAGE[lang]
    c = Canvas(1760, 1130, title)
    p = Pads(c)
    a = p.pad("M6", 2, "GND")
    c.disc(*a, 18, edge=DARK, line=4)
    c.rect(a[0] - 134, a[1] - 58, 154, 34, DARK, round_=6)
    c.text(a[0] - 57, a[1] - 34, black, 18, bold=True, ha="center",
           colour="white", room=146)
    a = p.pad("M6", 1, "+15V")
    c.disc(*a, 18, edge=BLUE, line=4)
    c.number(a[0] + 52, a[1], 1, BLUE)
    for ref, net, n in (("J7", "+5V", 2), ("J4", "+3.3V", 3)):
        a = p.pad(ref, 1, net)
        c.disc(*a, 9.5, edge=BLUE, line=4)
        c.number(a[0], a[1] - 92, n, BLUE)
    for ref, nets, n in (
            ("J2", {"VCC_SERVOPORT_A", "VCC_SERVOPORT_B"}, 4),
            ("J1", {"VCC_PROGPORT"}, 5)):
        a, b = p.row(ref, nets)
        c.rect(a[0] - 11, a[1] - 11, 22, b[1] - a[1] + 22, edge=RED, line=4,
               round_=10)
        c.number(a[0] - 66, (a[1] + b[1]) / 2, n, RED)
    y = 100
    y += card(c, y, BLUE, live, list(enumerate(live_rows, 1)), live_foot,
              values) + 26
    y += card(c, y, RED, dead, list(enumerate(dead_rows, 4)), dead_foot,
              ("0V", "0V")) + 26
    c.rect(1050, y, 690, 230, CARD, MARK, 3, 12)
    c.text(1072, y + 42, how, 24, bold=True)
    for i, s in enumerate(steps):
        c.text(1072, y + 84 + 37 * i, s, 19, colour="#333333", room=658)
    return c


# --- step 5: the USB-C cable -------------------------------------------------

USB_PANEL = {
    "de": ("Das Panel mit dem PC verbinden", "PC", "USB-C-Kabel",
           "Panel (Rückseite)",
           ("Eine der beiden Buchsen,", "egal welche")),
    "en": ("Connect the panel to the PC", "PC", "USB-C cable",
           "Panel (rear side)",
           ("One of the two sockets,", "no matter which")),
}
USB_CAN = {
    "de": ("Den RP2350-CAN mit dem PC verbinden", "PC", "vergrößert",
           "Hier nicht",
           ("USB-C-Kabel ganz einstecken", "BOOT halten",
            "RESET kurz drücken", "BOOT loslassen")),
    "en": ("Connect the RP2350-CAN to the PC", "PC", "enlarged", "Not here",
           ("Plug the USB-C cable in fully", "Hold BOOT",
            "Press RESET briefly", "Let go of BOOT")),
}


def tag(c, x, y, w, lines, colour=MARK):
    """A label of short lines in letters that a page 800px wide shows."""
    c.rect(x, y, w, 24 + 36 * len(lines), CARD, colour, 4, 10)
    for i, s in enumerate(lines):
        c.text(x + w / 2, y + 42 + 36 * i, s, 28, bold=True, ha="center",
               room=w - 20)


def usb_panel(lang):
    """The panel on the cable of the PC; both of its sockets work."""
    title, pc, cable, panel, both = USB_PANEL[lang]
    c = Canvas(1600, 1160, title)
    c.step = 2
    c.image(RENDERS / "pcb" / "panel_usb_pc.png", 0, 80, 1600, 1080,
            (0, 0, 1600, 1080))
    c.arrow(1210, 205, 1385, 235, 6)
    tag(c, 1090, 170, 120, (pc,))
    c.arrow(1330, 910, 1272, 748, 6)
    tag(c, 1200, 910, 260, (cable,))
    c.arrow(300, 390, 380, 640, 6)
    tag(c, 120, 330, 340, (panel,))
    c.rect(955, 696, 88, 132, edge=MARK, line=6, round_=14)
    c.arrow(1010, 376, 1003, 692, 6)
    tag(c, 740, 280, 430, both)
    return c


def usb_can(lang):
    """The RP2350-CAN on the cable of the PC, its two buttons enlarged."""
    title, pc, larger, wrong, steps = USB_CAN[lang]
    c = Canvas(1600, 1280, title)
    c.step = 2
    render, top = RENDERS / "pcb" / "rp2350_can_usb_pc.png", 80
    c.image(render, 0, top, 1600, 1200)
    cut = (750, 728, 252, 200)
    x, y, q = 24, 96, 1.95
    w, h = cut[2] * q, cut[3] * q
    c.rect(cut[0], top + cut[1], cut[2], cut[3], edge=MARK, line=6, round_=8)
    c.image(render, x, y, w, h, cut)
    c.rect(x, y, w, h, edge=MARK, line=6)
    c.rect(x + w - 168, y + h - 42, 160, 34, DARK, round_=6)
    c.text(x + w - 88, y + h - 18, larger, 21, bold=True, ha="center",
           colour="white", room=150)
    for n, px, py in ((1, 978, 805), (2, 772, 762), (3, 868, 885)):
        c.number(x + (px - cut[0]) * q, y + (py - cut[1]) * q, n, BLUE)
    for i, s in enumerate(steps):
        at = y + 78 * i
        c.rect(540, at, 510, 66, CARD, MARK, 3, 10)
        c.number(572, at + 33, i + 1, BLUE)
        c.text(604, at + 43, s, 26, bold=True, room=436)
    c.arrow(1200, 356, 1235, 262, 6)
    tag(c, 1140, 356, 120, (pc,))
    c.arrow(1010, 505, 818, 560, 6)
    tag(c, 1010, 470, 230, (wrong,), RED)
    return c


# --- step 7: the cables ------------------------------------------------------

CABLES = {
    "de": {
        "title": "Kabelplan: Was wird womit verbunden?",
        "panel": ("Panel", "Rückseite"),
        "carrier": ("Carrier", "die Grundplatine"),
        "pd": ("PD mini", "einstellbare Spannung"),
        "can": "Stecker CAN", "p3": "Leiste P3", "green": "Grüne Klemme",
        "j7": "Stecker J7", "j3": "Stecker J3",
        "j6": "Anschluss J6", "j8": "Anschluss J8",
        "free": "bleibt frei", "plug": "USB-C-Stecker*",
        "v": "V (erst messen)",
        "star": ("* steckt in der USB-C-Buchse des PD mini.",
                 "Welcher Lötpunkt V ist: Aufdruck lesen oder messen."),
        "stop": ("STOP-Taster", "äußere Fahnen: C und NC"),
        "xt": ("XT60-Buchse", "nur Ausgang, nie einen Akku anstecken"),
        "m6": "USB-C-Platine", "socket": "USB-C-Buchse",
        "inlet": ("USB-C-Buchse", "im Gehäuse, für das Steckernetzteil"),
        "pin1": ("Weiße Stecker J3 und J7: Stift 1 ist links,",
                 "wenn sie an der oberen Kante liegen."),
        "list": ("Panel: Datenleitung (L, H) und Versorgungsspannung "
                 "(5V, GND)",
                 "Sicherheitsleitung, geht durch den STOP-Taster",
                 "PD mini: 15V vom Carrier und zwei Datenleitungen",
                 "PD mini zurück zum Carrier: Spannung für J2",
                 "XT60: derselbe Ausgang des PD mini",
                 "Fertiges USB-C-Verlängerungskabel, USB 3.1 oder 3.2"),
        "checks": (
            "USB-C-Kabel vom Steckernetzteil abziehen, bevor du etwas "
            "anschließt.",
            "Immer nach dem Aufdruck gehen, nicht nach der Farbe fertiger "
            "Kabel. Jede Ader einzeln anschließen.",
            "Bevor du das Panel ansteckst: am Kabel zwischen 5V und GND "
            "messen, es müssen +5V sein.",
            "Den kleinen Schalter am RP2350-CAN auf ON schieben (siehe "
            "eigenes Bild).")},
    "en": {
        "title": "Cable plan: what connects to what?",
        "panel": ("Panel", "rear side"),
        "carrier": ("Carrier", "the base board"),
        "pd": ("PD mini", "adjustable voltage"),
        "can": "Connector CAN", "p3": "Header P3", "green": "Green terminal",
        "j7": "Connector J7", "j3": "Connector J3",
        "j6": "Pads J6", "j8": "Pads J8",
        "free": "stays free", "plug": "USB-C plug*",
        "v": "V (measure first)",
        "star": ("* goes into the USB-C socket of the PD mini.",
                 "Which pad is V: read the print or measure."),
        "stop": ("STOP button", "outer tabs: C and NC"),
        "xt": ("XT60 socket", "output only, never plug in a battery"),
        "m6": "USB-C board", "socket": "USB-C socket",
        "inlet": ("USB-C socket", "in the case, for the USB-C charger"),
        "pin1": ("White connectors J3 and J7: pin 1 is on the",
                 "left when they are at the upper edge."),
        "list": ("Panel: data wires (L, H) and supply voltage (5V, GND)",
                 "Safety wire, goes through the STOP button",
                 "PD mini: 15V from the carrier and two data wires",
                 "PD mini back to the carrier: voltage for J2",
                 "XT60: the same output of the PD mini",
                 "Ready-made USB-C extension, USB 3.1 or 3.2"),
        "checks": (
            "Unplug the cable of the USB-C charger before you connect "
            "anything.",
            "Go by the print, not by the colour of a ready-made cable. "
            "Connect each wire on its own.",
            "Before you plug in the panel: measure on the cable between 5V "
            "and GND, it must be +5V.",
            "Push the small switch on the RP2350-CAN to ON (see its own "
            "picture).")},
}


def device(c, x, y, w, h, texts, colour):
    """A board or part as a box with its name and a line below."""
    c.rect(x, y, w, h, colour, TITLE, 3, 14)
    c.text(x + w / 2, y + 38, texts[0], 27, bold=True, ha="center",
           colour=TITLE, room=w - 20)
    c.text(x + w / 2, y + 66, texts[1], 17, ha="center", colour="#37474f",
           room=w - 10)


def plug(c, x, y, w, head, pins):
    """A connector with its pins; the heights of the pins come back."""
    c.rect(x, y, w, 34 + 44 * len(pins), "white", SOFT, 2, 8)
    c.text(x + w / 2, y + 24, head, 18, bold=True, ha="center", room=w - 8)
    for i, s in enumerate(pins):
        c.text(x + w / 2, y + 62 + 44 * i, s, 19, ha="center", room=w - 14)
    return [y + 56 + 44 * i for i in range(len(pins))]


def wire(c, points, colour):
    """A wire with a white rim and a dot at both ends."""
    c.line(points, "white", 17)
    c.line(points, colour, 7)
    for x, y in (points[0], points[-1]):
        c.disc(x, y, 7, fill=colour)


def step(x0, y0, x1, y1, mid):
    """The points of a wire that changes its height at mid."""
    return [(x0, y0), (mid, y0), (mid, y1), (x1, y1)]


def cables(lang):
    """The cables between panel, carrier, PD mini, button and sockets.

    The order of the pins is that of docs/BuildCarrier.md, "To the PD mini"
    and "To the panel", and of the board file.

    Returns:
        The canvas.
    """
    t = CABLES[lang]
    c = Canvas(1760, 1470, t["title"])
    device(c, 30, 90, 400, 650, t["panel"], "#e3ecf8")
    device(c, 670, 90, 420, 1000, t["carrier"], "#e0f2e4")
    device(c, 1330, 90, 400, 570, t["pd"], "#eceff1")
    device(c, 430, 820, 230, 100, t["stop"], "#fde0e0")
    device(c, 1330, 800, 400, 100, t["xt"], "#fff3cd")
    device(c, 1330, 966, 400, 100, t["inlet"], "#ede7f6")
    can = plug(c, 250, 190, 165, t["can"], ("L", "H", "GND", "5V"))
    p3 = plug(c, 250, 575, 165, t["p3"], ("IO28", "GND"))
    green = plug(c, 685, 170, 190, t["green"],
                 ("CANL", f"GND {t['free']}", "CANH"))
    j7 = plug(c, 685, 350, 190, t["j7"], (
        "1  +5V", f"2  {t['free']}", "3  GND", f"4  {t['free']}"))
    j3 = plug(c, 685, 575, 190, t["j3"], ("1  STOP", "2  GND"))
    j6 = plug(c, 885, 170, 190, t["j6"], ("+15V", "TX", "RX", "GND"))
    j8 = plug(c, 885, 430, 190, t["j8"], ("VCC PD", "GND"))
    usb = plug(c, 1345, 170, 240, t["plug"], (t["v"], "D-", "D+", "G"))
    out = plug(c, 1345, 445, 240, t["green"], ("+", "-"))
    m6 = plug(c, 790, 960, 190, t["m6"], (t["socket"],))
    # 1: the panel
    wire(c, step(415, can[0], 685, green[0], 540), BLUE)
    wire(c, step(415, can[1], 685, green[2], 600), GREEN)
    wire(c, step(415, can[2], 685, j7[2], 500), DARK)
    wire(c, step(415, can[3], 685, j7[0], 570), RED)
    c.number(455, 150, 1, MARK, INK)
    # 2: through the STOP button
    wire(c, [(415, p3[0]), (460, p3[0]), (460, 820)], ORANGE)
    wire(c, [(685, j3[0]), (630, j3[0]), (630, 820)], ORANGE)
    wire(c, [(415, p3[1]), (685, j3[1])], DARK)
    c.disc(545, 820, 7, fill="#90a4ae")
    c.text(478, 806, "C", 18, bold=True, ha="center")
    c.text(608, 806, "NC", 18, bold=True, ha="center")
    c.text(545, 782, "NO", 16, bold=True, ha="center")
    c.text(545, 804, t["free"], 13, bold=True, ha="center", room=88)
    c.number(545, 600, 2, MARK, INK)
    # 3 and 4: the PD mini
    for a, b, colour in zip(j6, usb, (RED, VIOLET, GREEN, DARK),
                            strict=True):
        wire(c, [(1075, a), (1345, b)], colour)
    for a, b, colour in zip(j8, out, (RED, DARK), strict=True):
        wire(c, step(1075, a, 1345, b, 1300), colour)
    c.number(1210, 170, 3, MARK, INK)
    c.number(1210, 440, 4, MARK, INK)
    for i, s in enumerate(t["star"]):
        c.text(1345, 402 + 24 * i, s, 14, colour="#37474f", room=380)
    # 5: XT60
    wire(c, [(1585, out[1]), (1625, out[1]), (1625, 800)], DARK)
    wire(c, [(1585, out[0]), (1680, out[0]), (1680, 800)], RED)
    c.text(1698, 790, "+", 24, bold=True, colour=RED)
    c.text(1598, 790, "-", 24, bold=True)
    c.number(1560, 710, 5, MARK, INK)
    # 6: the extension
    wire(c, [(980, m6[0]), (1330, m6[0])], "#5e35b1")
    c.number(1155, 976, 6, MARK, INK)
    for i, s in enumerate(t["pin1"]):
        c.text(880, 760 + 23 * i, s, 17, ha="center", colour="#37474f",
               room=410)
    c.rect(30, 1115, 1700, 136, CARD, MARK, 3, 12)
    for i, s in enumerate(t["list"]):
        c.pair(54 + i // 3 * 860, 1153 + 36 * (i % 3), str(i + 1), s, 21,
               820)
    c.rect(30, 1270, 1700, 176, "#e8f5e9", GREEN, 3, 12)
    for i, s in enumerate(t["checks"]):
        c.text(54, 1310 + 36 * i, "✓", 21, colour=GREEN)
        c.text(86, 1310 + 36 * i, s, 21, room=1630)
    return c


# --- step 8: the case --------------------------------------------------------

CASE = {
    "de": {
        "open": "Die RCbench von innen: was sitzt wo?",
        "all": "Alle Teile der RCbench",
        "panel": ("Panel", "Bildschirm und Rechner,", "hier umgeklappt"),
        "panel2": ("Panel", "Bildschirm und Rechner"),
        "stop": ("STOP-Taster", "schaltet alle Ausgänge",
                 "der RCbench ab"),
        "pd": ("PD mini", "einstellbare Spannung, 1 bis",
               "14V. Liegt mit der", "Rückseite nach oben"),
        "xt": ("XT60-Buchse", "Ausgang vom PD mini.",
               "Keinen Akku anstecken."),
        "usb": ("Platz der USB-C-Buchse", "Hier kommt die Spannung rein,",
                "vom Steckernetzteil."),
        "m6": ("USB-C-Platine", "holt 15V vom Steckernetzteil"),
        "m8": ("Spannungswandler", "5V für das Panel"),
        "m7": ("Spannungswandler", "5V zum Programmieren"),
        "rp": ("RP2350-CAN", "der IOmcu, der zweite", "kleine Rechner"),
        "ina": ("INA3221", "misst Strom und", "Spannung der Servos"),
        "car": ("Carrier", "die grüne Grundplatine,",
                "sie verbindet alles"),
        "j2": ("Servo-Port (J2)", "Servos bewegen und prüfen"),
        "j1": ("Programmierport (J1)", "Einstellungen im Servo ändern"),
        "case": ("Gehäuse", "aus dem 3D-Drucker")},
    "en": {
        "open": "Inside the RCbench: what goes where?",
        "all": "All parts of the RCbench",
        "panel": ("Panel", "screen and computer,", "folded over here"),
        "panel2": ("Panel", "screen and computer"),
        "stop": ("STOP button", "switches off all outputs",
                 "of the RCbench"),
        "pd": ("PD mini", "adjustable voltage, 1 to",
               "14V. Lies with its back", "facing up"),
        "xt": ("XT60 socket", "output of the PD mini.",
               "Do not plug in a battery."),
        "usb": ("Place of the USB-C socket", "The voltage comes in here,",
                "from the USB-C charger."),
        "m6": ("USB-C board", "gets 15V from the charger"),
        "m8": ("Voltage converter", "5V for the panel"),
        "m7": ("Voltage converter", "5V for programming"),
        "rp": ("RP2350-CAN", "the IOmcu, the second", "small computer"),
        "ina": ("INA3221", "measures current and", "voltage of the servos"),
        "car": ("Carrier", "the green base board,",
                "it connects everything"),
        "j2": ("Servo port (J2)", "move and test servos"),
        "j1": ("Programming port (J1)", "change settings in the servo"),
        "case": ("Case", "from the 3D printer")},
}
OPEN_ROWS = (
    ("panel", 20, 250, 330, 250, 345, 350, 310),
    ("stop", 20, 640, 330, 268, 650, 350, 700),
    ("pd", 20, 900, 330, 330, 945, 350, 960),
    ("xt", 20, 1180, 330, 390, 1195, 350, 1230),
    ("usb", 800, 1310, 370, 630, 1132, 1000, 1310),
    ("m8", 1600, 530, 340, 790, 740, 1600, 565),
    ("m6", 1600, 640, 340, 655, 810, 1600, 675),
    ("rp", 1600, 750, 340, 925, 770, 1600, 790),
    ("m7", 1600, 880, 340, 820, 840, 1600, 920),
    ("car", 1600, 990, 340, 935, 935, 1600, 1035),
    ("ina", 1600, 1105, 340, 800, 980, 1600, 1140),
    ("j2", 1220, 1310, 340, 935, 1065, 1340, 1310),
    ("j1", 1600, 1310, 340, 1035, 1046, 1680, 1310),
)
ALL_ROWS = (
    ("panel2", 20, 300, 330, 300, 330, 350, 340),
    ("pd", 20, 680, 330, 260, 740, 350, 745),
    ("stop", 20, 1000, 330, 75, 960, 350, 1040),
    ("case", 20, 1330, 330, 130, 1210, 350, 1360),
    ("xt", 20, 1530, 330, 455, 1525, 350, 1580),
    ("usb", 830, 1660, 370, 612, 1325, 1040, 1660),
    ("m8", 1600, 480, 340, 700, 575, 1600, 520),
    ("m6", 1600, 590, 340, 590, 620, 1600, 625),
    ("rp", 1600, 700, 340, 872, 612, 1600, 740),
    ("m7", 1600, 830, 340, 790, 660, 1600, 865),
    ("ina", 1600, 940, 340, 800, 730, 1600, 985),
    ("car", 1600, 1070, 340, 1035, 905, 1600, 1115),
    ("j2", 1240, 1660, 330, 905, 955, 1350, 1660),
    ("j1", 1600, 1660, 340, 995, 935, 1700, 1660),
)


def case_open(lang):
    """The open bench case with every board named."""
    c = Canvas(1960, 1420, CASE[lang]["open"])
    c.image(RENDERS / "parts" / "bench_open.png", 380, 90, 1200, 1280)
    labels(c, (380, 90), OPEN_ROWS, CASE[lang])
    return c


def case_parts(lang):
    """All parts of the bench apart from each other."""
    c = Canvas(1960, 1770, CASE[lang]["all"])
    c.image(RENDERS / "parts" / "bench_exploded.png", 380, 90, 1200, 1604)
    labels(c, (380, 90), ALL_ROWS, CASE[lang])
    return c


PANEL_IN = {
    "de": ("Das Panel ins Gehäuse einsetzen", "Rückseite des Panels",
           "Flachbandkabel", "Vertiefung im Rand",
           (("Den kleinen Schalter ON OFF auf ON stellen und abschneiden. "
             "Er stößt sonst an die Wand.",),
            ("Panel schräg halten, etwa 30 Grad. Zuerst die lange Seite mit "
             "den Flachbandkabeln",
             "in die Vertiefung, an der Wand mit dem STOP-Taster."),
            ("Die andere Seite absenken und hineindrücken.",))),
    "en": ("Put the panel into the case", "Rear side of the panel",
           "Ribbon cables", "Recess in the rim",
           (("Set the small switch ON OFF to ON and cut it off. Otherwise "
             "it hits the wall.",),
            ("Hold the panel tilted, about 30 degrees. First the long side "
             "with the ribbon cables",
             "into the recess, at the wall with the STOP button."),
            ("Lower the other side and press it in.",))),
}


def panel_in(lang):
    """The panel on its way into the case, its rear side as an inset."""
    title, rear, ribbon, recess, steps = PANEL_IN[lang]
    c = Canvas(1600, 1440, title)
    c.step = 2
    top = 80
    c.image(RENDERS / "parts" / "bench_panel_in.png", 0, top, 1600, 1120,
            (0, 60, 1600, 1120))
    top -= 60
    # the rear side: the switch, and the long side that goes in first
    cut = (90, 370, 990, 630)
    x, y, q = 1034, 90, 0.56
    w, h = cut[2] * q, cut[3] * q
    c.image(RENDERS / "pcb" / "panel_usb_pc.png", x, y, w, h, cut)

    def rear_at(px, py):
        """A pixel of the rear side's render as a place on the canvas."""
        return x + (px - cut[0]) * q, y + (py - cut[1]) * q

    c.line([rear_at(148, 984), rear_at(1050, 818)], BLUE, 9)
    c.number(*rear_at(760, 880), 2, BLUE)
    c.disc(*rear_at(925, 457), 20, edge=BLUE, line=5)
    c.number(*rear_at(1005, 420), 1, BLUE)
    c.rect(x, y, w, h, edge=MARK, line=6)
    c.rect(x, y, 290, 38, DARK)
    c.text(x + 145, y + 27, rear, 22, bold=True, ha="center",
           colour="white", room=280)
    c.arrow(1330, 520, *rear_at(612, 866), 6)
    tag(c, 1240, 500, 300, (ribbon,))
    # the case: the recess, and the side that comes down last
    c.line([(1049, top + 582), (1135, top + 703)], BLUE, 7)
    c.arrow(1290, top + 690, 1104, top + 645, 7)
    tag(c, 1240, top + 660, 340, (recess,))
    c.number(1240, top + 720, 2, BLUE)
    c.arrow(230, top + 190, 230, top + 420, 12)
    c.number(230, top + 175, 3, BLUE)
    c.rect(24, 1216, 1552, 206, CARD, MARK, 3, 10)
    at = 1258
    for i, lines in enumerate(steps):
        c.number(60, at - 9, i + 1, BLUE)
        for s in lines:
            c.text(96, at, s, 28, bold=True, room=1464)
            at += 40
        at += 8
    return c


PICTURES = {
    "build-parts": parts, "build-switch-can": termination,
    "build-switch-15v": dip, "build-carrier": carrier,
    "build-continuity": continuity, "build-usb-panel": usb_panel,
    "build-usb-can": usb_can,
    "build-voltage": voltage, "build-cables": cables,
    "build-panel-in": panel_in,
    "gehaeuse-offen": case_open, "gehaeuse-teile": case_parts,
    **bus_sensor_pictures.PICTURES,
    **first_servo_pictures.PICTURES, **menu_pictures.PICTURES,
    **start_pictures.PICTURES, **supply_setup_pictures.PICTURES,
    **first_balance_pictures.PICTURES, **first_linkage_pictures.PICTURES,
    **menu_first_pictures.PICTURES, **menu_plan_pictures.PICTURES,
    **servo_pages_pictures.PICTURES, **flow_pictures.PICTURES,
}


def main():
    """Write or compare the pictures."""
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("names", nargs="*", metavar="NAME",
                    choices=[[], *PICTURES], default=[])
    ap.add_argument("--out", type=pathlib.Path, default=ROOT / "docs" / "img")
    ap.add_argument("--check", action="store_true")
    args = ap.parse_args()
    stale = 0
    for name in args.names or PICTURES:
        for lang in LANGS:
            path = args.out / ("de" if lang == "de" else "") / f"{name}.png"
            data = PICTURES[name](lang).png()
            if args.check:
                same = path.exists() and (
                    Image.open(io.BytesIO(data)).tobytes()
                    == Image.open(path).convert("RGB").tobytes())
                print(f"{'ok' if same else 'differs'}  {lang}  {name}")
                stale += not same
            else:
                path.parent.mkdir(parents=True, exist_ok=True)
                path.write_bytes(data)
                print(f"wrote {path}")
    return 1 if stale else 0


if __name__ == "__main__":
    sys.exit(main())
