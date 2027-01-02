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

import textdb

ROOT = pathlib.Path(__file__).resolve().parents[2]
CARRIER = ROOT / "hardware" / "carrier"
FAKE = ("matplotlib", "matplotlib.figure", "matplotlib.patches",
        "matplotlib.backends", "matplotlib.backends.backend_agg",
        "matplotlib.font_manager", "PIL")
OWN = ("gen_build_pictures", "build_canvas", "gen_pad_maps",
       "first_servo_pictures", "menu_pictures", "start_pictures",
       "supply_setup_pictures", "menu_first_pictures",
       "menu_plan_pictures", "servo_pages_pictures", "flow_pictures",
       "first_linkage_pictures", "bus_sensor_pictures")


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
        assert {name for _, name in shown} == (
            own - set(other) | {"menu-plan-servo"})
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
                  first.STEPS):
        assert shape(table["en"]) == shape(table["de"])
    assert set(first.MARKS) == set(first.STEPS["en"])
    for what, (name, marks) in first.MARKS.items():
        assert len(marks) == len(first.STEPS["en"][what][1])
        for folder in ("img", "img/de"):
            assert (ROOT / "docs" / folder / f"{name}.png").is_file()


@pytest.mark.parametrize(("page", "start"), [
    ("FirstSweep", "first-sweep-"), ("FirstServoTest", "first-test-"),
    ("FirstLimitRun", "first-limit-"), ("FirstRudder", "first-rudder-")])
def test_the_servo_pages_show_their_pictures(gen, page, start):
    """Each page shows its own pictures and the servo on its port."""
    own = {name for name in gen.PICTURES if name.startswith(start)}
    assert own == {name for name in (*gen.servo_pages_pictures.PICTURES,
                                     *gen.flow_pictures.PICTURES)
                   if name.startswith(start)}
    for name, folder in ((f"{page}.md", "img/"), (f"{page}-de.md",
                                                 "img/de/")):
        text = (ROOT / "docs" / name).read_text("utf-8")
        shown = re.findall(r"\]\((img/(?:de/)?)([\w-]+)\.png\)", text)
        assert {part for part, _ in shown} == {folder}
        assert {n for _, n in shown} == own | {"first-servo-plugged"}


def test_the_servo_pages_have_a_line_for_each_number(gen):
    """Both languages have one shape; each screen is a file."""
    pages = gen.servo_pages_pictures
    for table in (pages.WAY, pages.STEPS, pages.FAULTS, pages.LOAD,
                  pages.STAIRS, pages.STOPS, pages.THROW):
        assert shape(table["en"]) == shape(table["de"])
    assert set(pages.MARKS) == set(pages.STEPS["en"])
    for what, (name, marks) in pages.MARKS.items():
        assert len(marks) == len(pages.STEPS["en"][what][1])
        for folder in ("img", "img/de"):
            assert (ROOT / "docs" / folder / f"{name}.png").is_file()


def test_a_flow_has_its_five_signs_and_no_other(gen):
    """Boxes and questions; a way back goes to an earlier box."""
    flows = (*gen.flow_pictures.FLOWS.values(),
             gen.first_linkage_pictures.FLOW,
             gen.supply_setup_pictures.FORMAT_WAY,
             gen.bus_sensor_pictures.CHECK)
    for texts in flows:
        assert shape(texts["en"]) == shape(texts["de"])
        for _, steps in texts.values():
            assert {step[0] for step in steps} == {"do", "ask"}
            assert steps[0][0] == steps[-1][0] == "do"
            for at, step in enumerate(steps):
                if step[0] == "ask" and step[3] is not None:
                    assert steps[step[3]][0] == "do" and step[3] < at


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
    for table in (own.PORTS, own.TILES, own.STEPS, own.PANEL,
                  own.FORMAT, own.FORMAT_WAY):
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


def test_the_linkage_page_shows_its_pictures(gen):
    """Each picture stands on the page, and each number has its line."""
    own = gen.first_linkage_pictures
    for page, folder in (("FirstLinkage.md", "img/"),
                         ("FirstLinkage-de.md", "img/de/")):
        shown = set(re.findall(rf"\]\({folder}(first-linkage-[\w-]+)\.png\)",
                               (ROOT / "docs" / page).read_text("utf-8")))
        assert shown == set(own.PICTURES)
    for table in (own.LEVERS, own.STEPS, own.FLOW):
        assert shape(table["en"]) == shape(table["de"])
    assert set(own.MARKS) == set(own.STEPS["en"])
    for what, (name, marks) in own.MARKS.items():
        assert len(marks) == len(own.STEPS["en"][what][1])
        for folder in ("img", "img/de"):
            assert (ROOT / "docs" / folder / f"{name}.png").is_file()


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


def test_the_menu_plans_stand_on_their_pages(gen):
    """Each plan stands on its pages, in the language of the page."""
    places = {"menu-plan-servo": ("FirstServo", "Servo"),
              "menu-plan-start": ("FirstRun", "Home")}
    assert set(gen.menu_plan_pictures.PICTURES) == set(places)
    for name, pages in places.items():
        for page in pages:
            for end, folder in ((".md", "img/"), ("-de.md", "img/de/")):
                text = (ROOT / "docs" / f"{page}{end}").read_text("utf-8")
                assert text.count(f"]({folder}{name}.png)") == 1


def test_the_menu_plans_have_the_same_shape_in_both_languages(gen):
    """No page, text or port stands in one language only."""
    plan = gen.menu_plan_pictures
    for table in (plan.SERVO, plan.START):
        assert shape(table["en"]) == shape(table["de"])
    ports = [[port for _, group in plan.SERVO[lang]["groups"]
              for *_, port in group] for lang in ("en", "de")]
    assert ports[0] == ports[1]
    assert set(ports[0]) - {""} == set(plan.PORTS)


# Each page in a tile of the start page: its key in ui_text.def, or its name
# where the panel shows the screen's title in both languages.
INSIDE = {
    "MOTOR & ESC": ("WB_LIVE", "KP_PROGRAM", "FOOT_SETTINGS"),
    "SERVO": ("PLANE_NAME", "SVH_LIVE", "SVH_SWEEP", "SVH_TEST", "SVH_LIMRUN",
              "SVH_RUDDER", "SVH_RAUTO", "SVH_KST", "SVH_HITEC", "SVN_TITLE",
              "FOOT_SETTINGS"),
    "SUPPLY": ("FOOT_SETTINGS",),
    "LOGS": ("= FILES", "LOG_WIFI", "FOOT_SETTINGS"),
    "RECEIVER": ("AN_TAB_CHANNELS", "AN_TAB_RAW", "AN_TAB_MAP"),
    "BALANCE": ("BAL_TAB_BALANCE", "BAL_TAB_RIG", "BAL_TAB_AIRCRAFT"),
    "SETUP": ("SET_CAT_APP", "SET_CAT_SENSORS", "= OUTPUTS", "SET_CAT_CARD",
              "= WI-FI", "SET_CAT_WIRELESS", "= UPDATES", "= IOMCU",
              "= LAYOUT"),
}


def test_the_menu_plans_name_the_pages_as_the_panel_does(gen):
    """Each box and each page in it has the panel's name in its language."""
    plan = gen.menu_plan_pictures
    texts = {text.key: text for text in textdb.read_table()
             if text.macro != "UI_SETTING_HELP"}
    source = "".join(path.read_text("utf-8") for path in sorted(
        (ROOT / "shared" / "ui").rglob("*.c")))
    titles = set(re.findall(r'\.title\s*=\s*"([^"]+)"', source))
    tiles = re.findall(r'\{ SCREEN_\w+,\s+"([^"]+)",\s+TX_OV_', source)
    assert set(tiles) == set(INSIDE)
    for lang in ("en", "de"):
        def name(key, lang=lang):
            """What the panel shows for a key of INSIDE."""
            if key.startswith("= "):
                assert key[2:] in titles
                return key[2:]
            return texts[key].en if lang == "en" else texts[key].german

        inside = {tile: pages
                  for tile, _, pages in plan.START[lang]["tiles"]}
        assert inside == {tile: tuple(map(name, keys))
                          for tile, keys in INSIDE.items()}
        boxes = [row[0] for _, group in plan.SERVO[lang]["groups"]
                 for row in group]
        assert sorted(boxes) == sorted(inside["SERVO"])
        supply, outputs = (way for way, _ in plan.SERVO[lang]["once"][2])
        assert supply == ("SUPPLY", name("FOOT_SETTINGS"),
                          f"{name('SET_PDMINI_EN')}: {name('ON')}",
                          name("SET_SAVE"))
        assert outputs == ("SETUP", name("= OUTPUTS"), "SERVO PWM", "J2-1")


def test_only_the_servo_port_needs_the_way_once_before(gen):
    """The pages at J2 carry its mark, those at J1 and the node do not."""
    for lang, j2 in (("en", "RUDDER"), ("de", "RUDER")):
        groups = gen.menu_plan_pictures.SERVO[lang]["groups"]
        assert {name for _, group in groups for name, _, port in group
                if port == "j2"} == {"LIVE", "SWEEP", "TEST", "LIMIT RUN", j2}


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
