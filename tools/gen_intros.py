#!/usr/bin/env python3
"""Write the intro shot lists of tools/video/intros/.

The three lists, the bench, the Dial and the sensor node, are data in this
file: one tuple per shot with its slot, id, view, move, card and source.

    tools/gen_intros.py            write the three files
    tools/gen_intros.py --check    exit 1 when a file differs from this data

A list that has its times set is edited in its JSON file from then on, and
its data here is removed.

SPDX-License-Identifier: MIT
"""
# ruff: noqa: E501  the shot tuples are one line each

import json
import sys
from pathlib import Path

OUT = Path(__file__).resolve().parents[1] / "tools" / "video" / "intros"

M = "hardware/mechanical/models/"

def film(name, title, sub, models, shots, open_points, licence):
    """One shot list as the dictionary its JSON file holds."""
    out = []
    for s in shots:
        slot, sid, view, move = s[0], s[1], s[2], s[3]
        text = None
        if len(s) > 4 and s[4]:
            text = {"big": s[4][0], "small": s[4][1] if len(s[4]) > 1 else None}
        d = {"id": sid, "slot": slot, "from": None, "to": None, "view": view,
             "move": move, "text": text}
        if len(s) > 5:
            d["source"] = s[5]
        out.append(d)
    return {
        "name": name, "frame": [1920, 1080], "fps": 30, "length_s": None,
        "voice": False,
        "music": {"source": "YouTube Audio Library", "track": None,
                  "markers_s": None,
                  "sync": "shot times follow markers placed by ear in the cut marker tool; none are set"},
        "slots": {
            "long": "one take of 6s or more",
            "medium": "one take of 1s to 5s; a card of two lines needs 2s or more",
            "short": "three cuts in a row on one triplet marker; shots a, b and c"},
        "text_style": "white, dark outline; a big line keeps its place when its small line appears later",
        "models": models, "shots": out,
        "end": {
            "title": {"big": title, "small": sub},
            "links": [
                {"content": "https://subtilitas.github.io/rcbench/", "text": "subtilitas.github.io/rcbench"},
                {"content": "https://github.com/subtilitas/rcbench", "text": "github.com/subtilitas/rcbench"},
                {"content": "mailto:RCBench@doesnt.fly", "text": "RCBench@doesnt.fly"}],
            "credits": ["Design: Julian Wingert", "Implemented by Claude and Julian",
                        "Copyright 2026 Julian Wingert", licence],
            "rule": "the picture alone fades to black over the last 2.5s; title, link codes and credits stay to the last frame"},
        "open": open_points}

LIC = "Hardware licence: CC BY-NC-SA 4.0 · Firmware licence: MIT"
orbit = "orbit at 30 degrees elevation, {} turns 12 degrees a second; the display shows {}"

bench = film("bench-intro", "RCBENCH", "MOTOR, ESC AND SERVO TEST BENCH",
 {"case": M + "casing/rcbench_case.step", "panel": M + "pcb/panel_7b.step",
  "carrier": M + "pcb/rbmod_v2.step", "iomcu": M + "pcb/rp2350_can.step",
  "stop button": M + "parts/estop_m16_assembly.step",
  "servo": M + "parts/kst_x10.step", "dial": M + "parts/m5dial.step",
  "screens": "the panel's own renderer, tools/render_ui.py"},
 [
 ("long", "A1", "macro across the head of the emergency stop button, 100mm lens, f/4", "fade in from black; focus pulls from the button to the edge of the display glass; camera pushes in 4mm"),
 ("long", "A2", "macro along the angled 3 x 4 servo headers of the rbmod carrier, 100mm lens, f/4", "dissolve, 0.5s; camera travels 20mm along the header row"),
 ("short", "B1", "bench from the front, display dark", "hard cut; bench turns 1 degree"),
 ("short", "B2", "bench in a low 3/4 view, 30mm above the table", "hard cut; bench turns 3 degrees"),
 ("short", "B3", "bench straight from above, display lit with the home screen", "hard cut; camera pulls back 10mm", ("RCBENCH", "MOTOR, ESC AND SERVO TEST BENCH")),
 ("medium", "C1", orbit.format("bench", "the home screen"), "jump cut", ("7 INCH TOUCH", "1024 x 600"), "README.md:11"),
 ("medium", "C2", orbit.format("bench", "SERVO LIVE"), "jump cut", ("SERVO LIVE", "COMMANDED AND MEASURED POSITION"), "README.md:74"),
 ("medium", "C3", orbit.format("bench", "SERVO LIMIT RUN"), "jump cut", ("LIMIT RUN", "END STOPS IN 10µs STEPS"), "docs/Servo.md:29"),
 ("medium", "C4", orbit.format("bench", "SERVO RUDDER"), "jump cut", ("RUDDER", "DEFLECTION IN DEGREES AND mm"), "docs/Servo.md:1673"),
 ("medium", "C5", orbit.format("bench", "SERVO TEST"), "jump cut", ("AUTOMATIC TEST", "CSV FILE AND TEXT REPORT"), "README.md:74"),
 ("medium", "C6", orbit.format("bench", "SERVO KST after READ ALL"), "jump cut", ("KST · CHASERVO", "PROGRAMMER FOR 32 REGISTERS"), "docs/ServoProgrammer.md:5"),
 ("medium", "C7", orbit.format("bench", "SERVO HITEC"), "jump cut", ("HITEC", "D SERIES AND CLASSIC"), "docs/HitecProgrammer.md:3"),
 ("medium", "C8", orbit.format("bench", "MOTOR & ESC LIVE"), "jump cut", ("BIDIRECTIONAL DSHOT", "TELEMETRY ON THE SIGNAL WIRE"), "README.md:73"),
 ("medium", "C9", orbit.format("bench", "MOTOR & ESC PROGRAM"), "jump cut", ("462 ESC PROFILES", "74 FAMILIES"), "README.md:77"),
 ("medium", "C10", orbit.format("bench", "SUPPLY LIVE"), "jump cut", ("SUPPLY 1V TO 20V", "0.05A TO 3A · USB-PD"), "docs/Screens.md:3282"),
 ("medium", "C11", orbit.format("bench", "LOGS"), "jump cut", ("SD CARD LOGS", "EVERY RUN AS A CSV FILE"), "README.md:80"),
 ("medium", "C12", orbit.format("bench", "WI-FI"), "jump cut", ("WI-FI", "THE WHOLE CARD AS ONE ZIP FILE"), "README.md:82"),
 ("long", "D1", "3/4 view from above; the case opens: the panel lifts 60mm, the carrier with the IOmcu stays in the shell", "hard cut; the parts move apart over the first 2s, then the group turns 6 degrees a second"),
 ("short", "D2", "close on the panel board from behind", "hard cut", ("ESP32-P4",), "README.md:23"),
 ("short", "D3", "close on the rbmod carrier", "hard cut", ("RBMOD CARRIER",), "docs/Carrier.md:5"),
 ("short", "D4", "close on the RP2350-CAN module on the carrier", "hard cut", ("RP2350 IOMCU",), "README.md:33"),
 ("medium", "E1", "the open bench, 3/4 view, turning 12 degrees a second", "jump cut", ("TWO PROCESSORS", "CAN AT 1Mbit/s"), "README.md:35"),
 ("medium", "E2", "the carrier's two header blocks", "jump cut", ("4 SERVO PORTS", "4 PROGRAMMING PORTS"), "docs/Carrier.md:13"),
 ("medium", "E3", "the INA3221 module on the carrier", "jump cut", ("INA3221", "BOTH SERVO RAILS AND PROG 5V"), "docs/Carrier.md:329"),
 ("medium", "E4", "the display, ARM held: the hold ring fills", "jump cut", ("HOLD 2s TO ARM", "STOP ON ONE TOUCH"), "README.md:52"),
 ("medium", "E5", "the heartbeat header J3 on the carrier", "jump cut", ("HEARTBEAT", "OUTPUTS OFF AFTER 150ms"), "docs/Safety.md:183"),
 ("medium", "E6", "the emergency stop button, pressed on the cut", "jump cut", ("EMERGENCY STOP", "OPENS THE HEARTBEAT LINE"), "docs/Safety.md:536"),
 ("short", "F1", "the open bench from the side; the panel comes down one third", "hard cut"),
 ("short", "F2", "same view; the panel comes down two thirds", "hard cut"),
 ("short", "F3", "same view; the case is shut", "hard cut"),
 ("medium", "G1", "the bench with the Dial beside it; the Dial turns, the servo horn on the bench follows", "jump cut", ("WIRELESS KNOB", "BLUETOOTH LE"), "docs/Dial.md:5"),
 ("medium", "G2", "the display, the language row of SETUP > PANEL", "jump cut", ("ENGLISH · DEUTSCH",), "docs/Language.md:3"),
 ("medium", "G3", "the closed bench from the front", "jump cut", ("172 x 110 x 37mm",), "hardware/mechanical/README.md:65"),
 ("long", "H", "3/4 view of the closed bench, display lit", "hard cut on the last hit; bench turns 2 degrees a second; after 2s the bench dims to 40% and the link codes and credits appear"),
 ],
 ["The model rcbench_case.step holds 4 solids; which solid is which part is not read. D1 needs the split.",
  "The emergency stop model leaves no room for the 5mm travel; the pressed state in E6 is a pose of the head alone.",
  "C2 shows a measured position; the panel draws it from a model while no feedback sensor is fitted.",
  "The supply range on C10 is the vendor's figure for the PD mini."],
 LIC)

dial = film("dial-intro", "THE DIAL", "WIRELESS KNOB FOR RCBENCH",
 {"dial": M + "parts/m5dial.step", "ring nut": M + "parts/m5dial_nut.step",
  "base top": M + "casing/dial_base_top.step", "base bottom": M + "casing/dial_base_bottom.step",
  "cell": M + "parts/lipo_102540_1000mah.step", "bench": M + "casing/rcbench_case.step",
  "servo": M + "parts/kst_x10.step",
  "faces": "docs/img/dial-*.png"},
 [
 ("long", "A1", "macro on the rim of the Dial's ring and the edge of the round glass, 100mm lens, f/4", "fade in from black; focus pulls along the rim; camera pushes in 3mm"),
 ("short", "B1", "the Dial in its base straight from above, display dark", "hard cut"),
 ("short", "B2", "low 3/4 view, 20mm above the table", "hard cut"),
 ("short", "B3", "3/4 view from above, display lit with the THROTTLE face", "hard cut; camera pulls back 8mm", ("THE DIAL", "WIRELESS KNOB FOR RCBENCH")),
 ("medium", "C1", "close on the display, the THROTTLE face", "jump cut", ("ROUND DISPLAY", "1.28 INCH · 240 x 240"), "docs/Dial.md:71"),
 ("medium", "C2", "the ring turns 4 detents; the face's value steps with it", "jump cut", ("16 DETENTS A TURN", "A CLICK FOR EACH"), "docs/Dial.md:73"),
 ("medium", "C3", "3/4 view, base turning 12 degrees a second", "jump cut", ("ESP32-S3", "8MB FLASH"), "docs/Dial.md:70"),
 ("medium", "C4", "the Dial in front, the bench behind it out of focus", "jump cut", ("BLUETOOTH LE", "NO CABLE TO THE PANEL"), "docs/Dial.md:5"),
 ("long", "D1", "the Dial beside the bench; the ring turns, the servo horn on the bench follows, the panel shows SERVO LIVE", "hard cut; camera travels 40mm from the Dial to the servo", ("TURN", "THE SERVO FOLLOWS"), "docs/Dial.md:393"),
 ("medium", "E1", "the display, the screen button tapped: the mark of the touch, the value jumps to 0%", "jump cut", ("ONE TAP: ZERO", "THROTTLE 0% · SERVO CENTER"), "docs/Dial.md:104"),
 ("medium", "E2", "the display, the screen button held: the hold ring fills", "jump cut", ("HOLD 1s: DISARM",), "docs/Dial.md:105"),
 ("medium", "E3", "the panel's ARM button behind the Dial", "jump cut", ("NEVER ARMS", "ARM STAYS A 2s HOLD ON THE PANEL"), "docs/Dial.md:90"),
 ("medium", "E4", "the Dial's display shows LINK LOST; the bench's band behind it turns to SAFE", "jump cut", ("LINK LOST FOR 1s", "THE BENCH GOES SAFE"), "docs/Dial.md:95"),
 ("long", "F1", "exploded view along the axis: 4 screws, base bottom, cell, ring nut, base top, Dial", "hard cut; the parts drift apart over the first 2s, then the group turns 6 degrees a second", ("TWO PRINTED PARTS", "37g IN PLA"), "CHANGELOG.md:1219"),
 ("short", "F2", "same view; the Dial sits in the top part, the ring nut is on", "hard cut"),
 ("short", "F3", "same view; the cell lies in the bottom part", "hard cut"),
 ("short", "F4", "same view; the base is shut, the 4 screws are in", "hard cut"),
 ("medium", "G1", "the base from below, the 4 screws", "jump cut", ("4 BRASS INSERTS", "4 M3 SCREWS"), "CHANGELOG.md:1215"),
 ("medium", "G2", "cut-away view of the base with the cell", "jump cut", ("ONE LIPO CELL", "1,000mAh OR LESS"), "docs/Dial.md:79"),
 ("medium", "G3", "the display, the update face", "jump cut", ("UPDATES OVER BLUETOOTH", "ONE PRESS TO ACCEPT"), "docs/Dial.md"),
 ("long", "H", "3/4 view of the Dial in its base, display lit", "hard cut on the last hit; base turns 2 degrees a second; after 2s the picture dims to 40% and the link codes and credits appear"),
 ],
 ["The film shows the M5Stack Dial in the printed base. The printed knob (knob_*) and the Guition K518 board are not in it.",
  "The base is not printed; its fit is not tried.",
  "No latency and no range of the link is stated in the docs; no card names one."],
 LIC)

node = film("sensor-node-intro", "SENSOR NODE", "INA228 · XT90 · BLUETOOTH LE",
 {"module": M + "pcb/ina228_xt90.step", "layout": M + "pcb/ina228_node_layout.step",
  "display": M + "pcb/es3c28p.step", "buck converter": M + "pcb/matek_mbec12s.step",
  "plate": M + "casing/ina228_node_plate.step", "frame": M + "casing/ina228_node_frame.step",
  "bezel": M + "casing/ina228_node_bezel.step",
  "screens": "docs/img/node-values.png, docs/img/node-splash.png"},
 [
 ("long", "A1", "macro into an XT90 plug, the gold contacts, 100mm lens, f/4", "fade in from black; focus pulls from the contacts to the shunt on the board; camera pushes in 4mm"),
 ("short", "B1", "the closed node from the display side, display dark", "hard cut"),
 ("short", "B2", "low view on the two XT90 plugs", "hard cut"),
 ("short", "B3", "3/4 view from above, display lit with the meter", "hard cut; camera pulls back 8mm", ("SENSOR NODE", "INA228 · XT90 · BLUETOOTH LE")),
 ("medium", "C1", "close on the display: V, A and W", "jump cut", ("V · A · W", "EACH WITH HIGHEST AND LOWEST"), "docs/Nodes.md:420"),
 ("medium", "C2", "the two XT90 plugs, node turning 12 degrees a second", "jump cut", ("2 x XT90", "PACK IN · ESC OUT"), "hardware/mechanical/README.md:32"),
 ("medium", "C3", "3/4 view from the display side", "jump cut", ("2.8 INCH TOUCH", "240 x 320 · ESP32-S3"), "docs/Nodes.md:437"),
 ("medium", "C4", "the node in front, the bench behind it out of focus", "jump cut", ("BLUETOOTH LE", "NO WIRE TO THE BENCH"), "docs/Nodes.md:3"),
 ("long", "D1", "exploded view along the stack: plate, INA228 module, frame, buck converter, display board, bezel", "hard cut; the parts drift apart over the first 2s, then the group turns 6 degrees a second", ("3 PRINTED PARTS", "8 M3 INSERTS"), "CHANGELOG.md:1070"),
 ("medium", "E1", "close on the INA228 and the shunt on the module", "jump cut", ("INA228", "20-BIT CURRENT"), "docs/Nodes.md:230"),
 ("medium", "E2", "the shunt between the minus bars", "jump cut", ("SHUNT IN THE MINUS", "±40.96mV RANGE"), "docs/Nodes.md:196"),
 ("medium", "E3", "the module from above", "jump cut", ("A RESULT EVERY 1130µs", "BUS AND SHUNT 540µs EACH"), "docs/Nodes.md:194"),
 ("medium", "E4", "the display board's back", "jump cut", ("20ms WINDOWS", "MEAN, HIGHEST, LOWEST"), "docs/Nodes.md:226"),
 ("medium", "E5", "the display board's back, turning", "jump cut", ("CHARGE AND ENERGY", "40 BITS · EVERY 500ms"), "docs/Nodes.md:227"),
 ("medium", "E6", "the buck converter beside the plus bar", "jump cut", ("5V FROM THE PACK", "BUCK CONVERTER, 6V TO 60V IN"), "hardware/STATUS.md:72"),
 ("short", "F1", "same exploded view; plate and module are joined", "hard cut"),
 ("short", "F2", "the frame is on, the buck converter lies on the module", "hard cut"),
 ("short", "F3", "display board and bezel are on, the node is shut", "hard cut"),
 ("medium", "G1", "the display, SETUP on the node", "jump cut", ("SETUP ON THE NODE", "NAME, ADDRESS, SHUNT"), "docs/Nodes.md:494"),
 ("medium", "G2", "the display, the update notice", "jump cut", ("UPDATES OVER BLUETOOTH",), "docs/Nodes.md:516"),
 ("long", "H", "3/4 view of the closed node, display lit with the meter", "hard cut on the last hit; node turns 2 degrees a second; after 2s the picture dims to 40% and the link codes and credits appear"),
 ],
 ["The docs wire the display node to the MATEK I2C-INA-BM with XT60. No doc describes the XT90 module's wiring to the node; the layout model and the case hold it.",
  "The XT90 module's shunt value and current rating are stated in no file; no card names a current range.",
  "No part of the node's case is printed.",
  "Which XT90 plug is the pack side is taken from configurator/core/catalogue.ts:1647."],
 LIC)


def text(intro):
    """A shot list as the text of its file."""
    return json.dumps(intro, indent=1, ensure_ascii=False) + "\n"


def main(argv):
    """Write the files, or compare them with --check."""
    check = "--check" in argv
    bad = 0
    for intro in (bench, dial, node):
        path = OUT / (intro["name"].replace("-intro", "") + ".json")
        want = text(intro)
        if check:
            if not path.is_file() or path.read_text(encoding="utf-8") != want:
                print(f"{path.name}: differs from tools/gen_intros.py")
                bad = 1
        else:
            path.write_text(want, encoding="utf-8")
            print(f"{path.name}: {len(intro['shots'])} shots")
    return bad


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
