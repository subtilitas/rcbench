"""hardware/carrier/gen_build_pictures.py: its texts, pins and files.

The pictures are not drawn here, so matplotlib and Pillow are replaced by
empty stand-ins.

SPDX-License-Identifier: MIT
"""

import importlib
import pathlib
import re
import sys
from unittest import mock

import pytest

ROOT = pathlib.Path(__file__).resolve().parents[2]
CARRIER = ROOT / "hardware" / "carrier"
FAKE = ("matplotlib", "matplotlib.figure", "matplotlib.patches",
        "matplotlib.backends", "matplotlib.backends.backend_agg",
        "matplotlib.font_manager", "PIL")
OWN = ("gen_build_pictures", "build_canvas", "gen_pad_maps",
       "first_servo_pictures", "menu_pictures", "start_pictures",
       "supply_setup_pictures", "menu_first_pictures")


@pytest.fixture(name="gen", scope="module")
def _gen():
    """The script, loaded without matplotlib and Pillow."""
    fake = {name: mock.MagicMock() for name in FAKE}
    with mock.patch.dict(sys.modules, fake), \
            mock.patch.object(sys, "path", [str(CARRIER), *sys.path]):
        for name in OWN:
            sys.modules.pop(name, None)
        yield importlib.import_module("gen_build_pictures")


def shape(texts):
    """The build of a table of texts: its keys, its lengths, no words."""
    if isinstance(texts, dict):
        return {key: shape(value) for key, value in texts.items()}
    if isinstance(texts, tuple) and any(
            isinstance(value, (tuple, dict)) for value in texts):
        return [shape(value) for value in texts]
    return type(texts).__name__


def test_both_languages_have_the_same_texts(gen):
    """No label stands in one language only."""
    for table in (gen.PARTS, gen.TERMINATION, gen.DIP, gen.CARRIER,
                  gen.CONTINUITY, gen.VOLTAGE, gen.USB_PANEL, gen.USB_CAN,
                  gen.PANEL_IN, gen.CABLES, gen.CASE):
        assert shape(table["en"]) == shape(table["de"])


def test_every_arrow_has_its_label(gen):
    """The rows of arrows name keys of the texts."""
    for rows, texts in ((gen.CARRIER_ROWS, gen.CARRIER["de"][1]),
                        (gen.OPEN_ROWS, gen.CASE["de"]),
                        (gen.ALL_ROWS, gen.CASE["de"])):
        assert {row[0] for row in rows} <= set(texts)


def test_the_cable_plan_has_the_pins_of_the_board(gen):
    """J3, J6, J7 and J8 stand in the plan in the order of the board file."""
    seen = {}
    with mock.patch.object(gen, "Canvas"), \
            mock.patch.object(gen, "device"), \
            mock.patch.object(gen, "wire"), \
            mock.patch.object(gen, "plug") as plug:
        plug.side_effect = lambda c, x, y, w, head, pins: (
            seen.update({head: pins}) or [0] * len(pins))
        gen.cables("en")
    board = gen.maps.Board(CARRIER / "kicad" / "rbmod.kicad_pcb")

    def nets(ref):
        """The nets of a connector, pin 1 first."""
        return [p["net"] for p in sorted(board.parts[ref].pads,
                                         key=lambda p: int(p["num"]))]

    assert nets("J7") == ["+5V", "+5V", "GND", "GND"]
    assert seen["Connector J7"] == (
        "1  +5V", "2  stays free", "3  GND", "4  stays free")
    assert nets("J3") == ["GPIO03_HEARTBEAT", "GND"]
    assert seen["Connector J3"] == ("1  STOP", "2  GND")
    assert nets("J6") == ["+15V", "GPIO07_PDMINI_TX", "GPIO06_PDMINI_RX",
                          "GND"]
    assert seen["Pads J6"] == ("+15V", "TX", "RX", "GND")
    assert nets("J8") == ["VCC_PDMINI", "GND"]
    assert seen["Pads J8"] == ("VCC PD", "GND")


def test_the_pages_show_the_pictures_of_the_script(gen):
    """Each page shows every picture of the guide, in its own language."""
    own = {name for name in gen.PICTURES if name.startswith("build-")}
    for page, folder in (("BuildBench.md", "img/"),
                         ("BuildBench-de.md", "img/de/")):
        text = (ROOT / "docs" / page).read_text("utf-8")
        shown = re.findall(r"\]\((img/(?:de/)?)([\w-]+)\.png\)", text)
        assert {part for part, _ in shown} == {folder}
        assert {name for _, name in shown} == own | {"gehaeuse-teile"}
        for name in gen.PICTURES:
            assert (ROOT / "docs" / folder / f"{name}.png").is_file()


def test_the_start_pages_show_their_pictures(gen):
    """Home, FirstRun and Glossary show the start pictures."""
    own = {name for name in gen.PICTURES if name.startswith("start-")}
    assert own == set(gen.start_pictures.PICTURES)
    places = {"start-bench": ("Home", "Glossary"),
              "start-first": ("FirstRun",), "start-language": ("FirstRun",)}
    assert own == set(places)
    for name, pages in places.items():
        for page in pages:
            for end, folder in ((".md", "img/"), ("-de.md", "img/de/")):
                text = (ROOT / "docs" / (page + end)).read_text("utf-8")
                assert f"]({folder}{name}.png)" in text


def test_the_start_pictures_have_the_same_texts_in_both_languages(gen):
    """No label of a start picture stands in one language only."""
    start = gen.start_pictures
    for table in (start.BENCH, start.FIRST, start.LANGUAGE):
        assert shape(table["en"]) == shape(table["de"])


def test_the_first_servo_shows_its_pictures(gen):
    """The page shows each picture of the first servo, in its language."""
    own = {name for name in gen.PICTURES if name.startswith("first-servo-")}
    assert own == set(gen.first_servo_pictures.PICTURES)
    other = {"first-servo-pins": ("Servo",),
             "first-servo-program": ("ServoProgrammer", "HitecProgrammer")}
    for page, folder in (("FirstServo.md", "img/"),
                         ("FirstServo-de.md", "img/de/")):
        text = (ROOT / "docs" / page).read_text("utf-8")
        shown = re.findall(r"\]\((img/(?:de/)?)([\w-]+)\.png\)", text)
        assert {part for part, _ in shown} == {folder}
        assert {name for _, name in shown} == own - set(other)
        for name, pages in other.items():
            for other_page in pages:
                there = other_page + page.removeprefix("FirstServo")
                assert f"]({folder}{name}.png)" in (
                    ROOT / "docs" / there).read_text("utf-8")


def test_the_first_servo_has_a_line_for_each_number(gen):
    """Each arrow has its line below, in both languages, on a real screen."""
    first = gen.first_servo_pictures
    for table in (first.SOCKETS, first.PORTS, first.PINS,
                  first.PLUGGED_TEXT, first.WAY, first.ONCE,
                  first.STEPS, first.LOAD):
        assert shape(table["en"]) == shape(table["de"])
    assert set(first.MARKS) == set(first.STEPS["en"])
    for what, (name, marks) in first.MARKS.items():
        assert len(marks) == len(first.STEPS["en"][what][1])
        for folder in ("img", "img/de"):
            assert (ROOT / "docs" / folder / f"{name}.png").is_file()


def test_the_supply_and_setup_pages_show_their_pictures(gen):
    """Each page shows its pictures in its own language, and no other's."""
    own = set(gen.supply_setup_pictures.PICTURES)
    for page, start in (("FirstSupply", "first-supply-"),
                        ("FirstSetup", "first-setup-")):
        for end, folder in ((".md", "img/"), ("-de.md", "img/de/")):
            text = (ROOT / "docs" / (page + end)).read_text("utf-8")
            shown = re.findall(r"\]\((img/(?:de/)?)([\w-]+)\.png\)", text)
            assert {part for part, _ in shown} == {folder}
            assert {name for _, name in shown if name.startswith(start)} == {
                name for name in own if name.startswith(start)}


def test_the_supply_and_setup_pictures_have_a_line_for_each_number(gen):
    """Each number has its line, in both languages, on a real screen."""
    own = gen.supply_setup_pictures
    for table in (own.PORTS, own.TILES, own.STEPS, own.PANEL):
        assert shape(table["en"]) == shape(table["de"])
    assert len(own.PLACES) == len(own.PORTS["en"][1])
    assert set(own.MARKS) == set(own.STEPS["en"])
    for what, (name, marks) in own.MARKS.items():
        assert len(marks) == len(own.STEPS["en"][what][1])
        for folder in ("img", "img/de"):
            assert (ROOT / "docs" / folder / f"{name}.png").is_file()


MENU_PAGES = {
    "first-motor-": ("FirstMotor",),
    "first-balance-": ("FirstBalance",),
    "menu-": ("Screens-bench", "StickProgramming", "EscWire",
              "YgeProgramming", "Receivers"),
}


def test_the_menu_pages_show_their_pictures(gen):
    """Each picture of menu_pictures.py stands on a page, in its language."""
    own = (set(gen.menu_pictures.PICTURES)
           | set(gen.first_balance_pictures.PICTURES))
    for start, pages in MENU_PAGES.items():
        for end, folder in ((".md", "img/"), ("-de.md", "img/de/")):
            shown = {name for page in pages for name in re.findall(
                rf"\]\({folder}({start}[\w-]+)\.png\)",
                (ROOT / "docs" / f"{page}{end}").read_text("utf-8"))}
            assert shown == {n for n in own if n.startswith(start)}


def test_the_menu_pictures_have_a_line_for_each_number(gen):
    """Each number has its line, on a real screen, and no arrows cross."""
    menu = gen.menu_pictures
    for table in (menu.WIRING, menu.WAY, menu.TEXTS):
        assert shape(table["en"]) == shape(table["de"])
    assert set(menu.MARKS) == set(menu.TEXTS["en"])
    for what, (name, marks) in menu.MARKS.items():
        assert len(marks) == len(menu.TEXTS["en"][what][1])
        assert not any(crosses(p, q) for i, p in enumerate(marks)
                       for q in marks[i + 1:])
        for folder in ("img", "img/de"):
            assert (ROOT / "docs" / folder / f"{name}.png").is_file()


def test_the_balance_pictures_have_a_line_for_each_number(gen):
    """Each number has its line, on a real screen, and no arrows cross."""
    balance = gen.first_balance_pictures
    for table in (balance.RIG, balance.STRIPS, balance.NODE, balance.TEXTS):
        assert shape(table["en"]) == shape(table["de"])
    assert len(balance.NODE_MARKS) == len(balance.NODE["en"][3])
    assert set(balance.MARKS) == set(balance.TEXTS["en"])
    for what, (name, marks) in balance.MARKS.items():
        assert len(marks) == len(balance.TEXTS["en"][what][1])
        assert not any(crosses(p, q) for i, p in enumerate(marks)
                       for q in marks[i + 1:])
        for folder in ("img", "img/de"):
            assert (ROOT / "docs" / folder / f"{name}.png").is_file()


def test_the_first_logs_and_receiver_show_their_pictures(gen):
    """Each picture stands on its page, in its language, with all its lines."""
    first = gen.menu_first_pictures
    own = set(first.PICTURES)
    for page, start in (("FirstLogs", "first-logs-"),
                        ("FirstReceiver", "first-receiver-")):
        for end, folder in ((".md", "img/"), ("-de.md", "img/de/")):
            shown = set(re.findall(
                rf"\]\({folder}({start}[\w-]+)\.png\)",
                (ROOT / "docs" / f"{page}{end}").read_text("utf-8")))
            assert shown == {n for n in own if n.startswith(start)}
    for table in (first.PATH, first.SLOT, first.WAY, first.TEXTS,
                  first.STATES, first.SHOT):
        assert shape(table["en"]) == shape(table["de"])
    screens = {what: (name, marks, first.TEXTS["en"][what][1])
               for what, (name, marks) in first.MARKS.items()}
    screens |= {what: (name, marks, first.WAY["en"][what][2])
                for what, (_, name, marks) in first.WAY_MARKS.items()}
    for name, marks, rows in screens.values():
        assert len(marks) == len(rows)
        assert not any(crosses(p, q) for i, p in enumerate(marks)
                       for q in marks[i + 1:])
        for folder in ("img", "img/de"):
            assert (ROOT / "docs" / folder / f"{name}.png").is_file()


def crosses(p, q):
    """Whether two arrows, each (target, start), cross."""
    def side(a, b, c):
        """Which side of the line a to b the point c is on."""
        return ((b[0] - a[0]) * (c[1] - a[1])
                > (b[1] - a[1]) * (c[0] - a[0]))
    return (side(*p, q[0]) != side(*p, q[1])
            and side(*q, p[0]) != side(*q, p[1]))


@pytest.mark.parametrize("name, at", [
    ("CARRIER_ROWS", (240, 110)), ("OPEN_ROWS", (380, 90)),
    ("ALL_ROWS", (380, 90))])
def test_no_arrow_of_a_label_crosses_another(gen, name, at):
    """Each arrow runs clear, so a label is read at its own part."""
    rows = [(row[0], ((at[0] + row[4], at[1] + row[5]), row[6:]))
            for row in getattr(gen, name)]
    assert [(a, b) for i, (a, p) in enumerate(rows)
            for b, q in rows[i + 1:] if crosses(p, q)] == []


@pytest.mark.parametrize("name", ["OPEN_ROWS", "ALL_ROWS"])
def test_the_servo_port_stands_left_of_the_programming_port(gen, name):
    """The labels of J2 and J1 stand as the connectors do in the case."""
    left = {row[0]: row[1] for row in getattr(gen, name)}
    assert left["j2"] < left["j1"]
