#!/usr/bin/env python3
"""Render the M5Stack Dial's faces on the host and save them as PNG images.

The faces are drawn by shared/dial, the code the Dial's firmware runs,
from the fixed models in test/host/dial_models.h.  A PNG (Portable
Network Graphics) image is written for each face, 240 x 240 as the Dial's
frame holds it (the Guition JC3636K518C's boot face at its 360 x 360),
English into docs/img/dial-<name>.png and German into
docs/img/de/dial-<name>.png.

    python3 tools/render_dial.py                 # every face, both languages
    python3 tools/render_dial.py motor-armed -o /tmp/m.png --lang de
    python3 tools/render_dial.py --check         # the committed images match

--check compares pixels, not encoded bytes, and fails on any difference.
That every string fits where it is drawn is test_dial_fit's, in the host
suite.

SPDX-License-Identifier: MIT
"""

from __future__ import annotations

import argparse
import os
import pathlib
import shutil
import subprocess
import sys
import tempfile

REPO = pathlib.Path(__file__).resolve().parent.parent

# The flags of the libraries in test/host/CMakeLists.txt, with -Werror.
STRICT = ["-Wall", "-Wextra", "-Werror", "-Wshadow", "-Wconversion",
          "-Wno-sign-conversion"]

# No fused multiply-add, as in render_ui.py: the committed images are
# those of separate multiply and add.
FP_FLAGS = ["-ffp-contract=off"]

SOURCES = [
    "test/host/render_dial.c",
    "shared/dial/dial_scene.c",
    "shared/dial/dial_draw.c",
    "shared/dial/dial_lay.c",
    "shared/dial/dial_text.c",
    "shared/dial/dial_rings.c",
    "shared/dial/dial_batt.c",
    "shared/dial/dk518_boot.c",
    "shared/dial/dk518_draw.c",
    "shared/theme/ui_theme.c",
    "protocols/dialknob/dialknob.c",
    "protocols/dialknob/dk_face.c",
    "protocols/dialknob/dk_track.c",
    *sorted(str(p.relative_to(REPO))
            for p in (REPO / "shared" / "gfx").glob("*.c")),
]

INCLUDES = [
    "shared/dial/include",
    "shared/gfx/include",
    "shared/theme/include",
    "shared/text/include",
    "shared/link/include",
    "protocols/dialknob/include",
    "test/host",
]

# The faces, in dial_models.h's order: name -> what it shows.
FACES = {
    "navigation": "a list on SETUP, the focused row in brackets",
    "value-set": "a setting's value being set",
    "servo-live": "SERVO, ARMED",
    "motor-armed": "MOTOR & ESC, ARMED, the run clock in the pill",
    "motor-safe": "MOTOR & ESC, SAFE, readings at half strength",
    "link-lost": "no panel packet for 500ms: LINK LOST, no EVENT is sent",
    "link-ended": "LINK LOST held for 500ms more: the Dial ended the link",
    "waiting": "connected, no panel packet yet",
    "bind": "no bound panel",
    "other": "a screen the knob does nothing on",
    "update-ask": "a firmware update offered: a press accepts it",
    "update-send": "a firmware update coming in, 42% taken",
    "off-warn": "the screen button held 5,000ms: blinks red, release to "
                "switch off, hold on to unbind",
    "off-ask": "the screen button released after 5,000ms: OFF or KEEP ON",
    "bond-unread": "the bound panel cannot be read: closed until the 10s "
                   "hold forgets it",
    "k518-boot": "the Guition JC3636K518C's boot face, 360 x 360; no words "
                 "to translate, the same in both languages",
    "k518-motor-armed": "MOTOR & ESC, ARMED, as the K518 draws it, 360 x 360",
    "k518-motor-safe": "MOTOR & ESC, SAFE, as the K518 draws it",
    "k518-servo-live": "SERVO, ARMED, as the K518 draws it",
    "k518-navigation": "a list on SETUP, as the K518 draws it",
    "k518-value-set": "a setting's value being set, as the K518 draws it",
    "k518-link-lost": "LINK LOST, as the K518 draws it",
    "k518-link-ended": "the Dial ended the link, as the K518 draws it",
    "k518-waiting": "connected, no panel packet yet, as the K518 draws it",
    "k518-bind": "no bound panel, as the K518 draws it",
    "k518-other": "a screen the knob does nothing on, as the K518 draws it",
    "k518-update-ask": "a firmware update offered, as the K518 draws it",
    "k518-update-send": "a firmware update coming in, as the K518 draws it",
    "k518-off-warn": "the switch-off's warning, as the K518 draws it",
    "k518-off-ask": "the switch-off's choice, as the K518 draws it",
    "k518-batt-empty": "the cell is empty: BATTERY EMPTY for 6s, then the "
                       "K518 switches itself off",
    "k518-bond-unread": "the bound panel cannot be read, as the K518 draws "
                        "it: the hold is on the glass",
    "k518-touch-silent": "the touch controller does not answer: the knob is "
                         "off, as the K518 draws it",
}

LANGS = {"en": ".", "de": "de"}


def build(tmp: pathlib.Path) -> pathlib.Path:
    """Build the face renderer.

    Args:
        tmp: The folder the program goes into.

    Returns:
        The program's path.
    """
    exe = tmp / "render_dial"
    cmd = ["cc", "-O2", "-g", *STRICT, *FP_FLAGS, "-o", str(exe)]
    cmd += [str(REPO / s) for s in SOURCES]
    for inc in INCLUDES:
        cmd += ["-I", str(REPO / inc)]
    cmd += ["-lm"]
    subprocess.run(cmd, check=True)
    return exe


def other(name: str):
    """Read the name of a face of a screen the knob does nothing on.

    Args:
        name: "other-TITLE-safe" or "other-TITLE-armed", the title's words
            in lower case joined by hyphens: "other-rudder-auto-armed".

    Returns:
        The value of RCBENCH_VIDEO_DIAL_OTHER for it, "RUDDER AUTO:armed",
        or None when the name is not of that form.
    """
    parts = name.split("-")
    if len(parts) < 3 or parts[0] != "other" or parts[-1] not in (
            "safe", "armed") or not all(p.isalnum() for p in parts):
        return None
    title = " ".join(parts[1:-1]).upper()
    return title + (":armed" if parts[-1] == "armed" else "")


def render(exe: pathlib.Path, tmp: pathlib.Path, name: str, lang: str):
    """Render one face.

    Args:
        exe: The renderer.
        tmp: A folder for the PPM (portable pixmap) file.
        name: The face, a key of FACES, or a name other() reads.
        lang: "en" or "de".

    Returns:
        The face as an RGB (red, green, blue) image.
    """
    from PIL import Image
    ppm = tmp / f"{name}-{lang}.ppm"
    posed = other(name)
    if posed is None:
        subprocess.run([str(exe), str(ppm), name, lang], check=True)
    else:
        subprocess.run([str(exe), str(ppm), "other", lang], check=True,
                       env={**os.environ, "RCBENCH_VIDEO_DIAL_OTHER": posed})
    return Image.open(ppm).convert("RGB")


def main() -> int:
    """Render the faces, or check them with --check.

    Returns:
        The exit status.
    """
    ap = argparse.ArgumentParser()
    ap.add_argument("faces", nargs="*",
                    help=f"subset of {', '.join(FACES)} (default: all)")
    ap.add_argument("-o", "--output", type=pathlib.Path,
                    help="write a single face here instead of docs/img/")
    ap.add_argument("--dir", type=pathlib.Path,
                    default=REPO / "docs" / "img")
    ap.add_argument("--lang", choices=sorted(LANGS) + ["all"], default="all",
                    help="language to render (default: all; German images "
                         "go to docs/img/de/)")
    ap.add_argument("--check", action="store_true",
                    help="fail if any render differs from the committed "
                         "image")
    args = ap.parse_args()

    if not shutil.which("cc"):
        sys.exit("no C compiler on PATH")
    try:
        from PIL import Image
    except ImportError:
        sys.exit("Pillow is required: pip install pillow")

    wanted = args.faces or list(FACES)
    for name in wanted:
        if name not in FACES:
            sys.exit(f"unknown face {name!r}; expected one of "
                     f"{', '.join(FACES)}")
    langs = list(LANGS) if args.lang == "all" else [args.lang]
    if args.output and (len(wanted) != 1 or len(langs) != 1):
        sys.exit("--output takes exactly one face and one --lang")

    failed = False
    with tempfile.TemporaryDirectory() as td:
        tmp = pathlib.Path(td)
        exe = build(tmp)
        for lang in langs:
            for name in wanted:
                out = args.output or (args.dir / LANGS[lang]
                                      / f"dial-{name}.png")
                shown = f"{LANGS[lang]}/{out.name}".lstrip("./")
                image = render(exe, tmp, name, lang)
                if not args.check:
                    out.parent.mkdir(parents=True, exist_ok=True)
                    image.save(out)
                    print(f"wrote {out}")
                    continue
                if not out.exists():
                    print(f"{out} does not exist; run tools/render_dial.py",
                          file=sys.stderr)
                    failed = True
                    continue
                committed = Image.open(out).convert("RGB")
                if committed.size != image.size:
                    print(f"{shown} is {committed.size}, the render is "
                          f"{image.size}", file=sys.stderr)
                    failed = True
                    continue
                a = committed.tobytes()
                b = image.tobytes()
                if a != b:
                    diff = sum(1 for i in range(0, len(a), 3)
                               if a[i:i + 3] != b[i:i + 3])
                    print(f"{shown} is out of date: {diff:,} pixels differ",
                          file=sys.stderr)
                    failed = True
                else:
                    print(f"{shown} matches")
    if failed:
        print("\nRun tools/render_dial.py and review the new images.",
              file=sys.stderr)
    return 1 if failed else 0


if __name__ == "__main__":
    raise SystemExit(main())
