#!/usr/bin/env python3
"""Check the intro shot lists in tools/video/intros/.

An intro is a title film: music, text cards, no voice.  Its shot list names
a slot for each shot, long, medium or short, as the cut marker tool does.
The times stay empty until a track has its markers.

    tools/intro_check.py            every list in tools/video/intros/
    tools/intro_check.py FILE...    the lists named

Exit code 1 when a list has a fault.

SPDX-License-Identifier: MIT
"""

import json
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
INTROS = ROOT / "tools" / "video" / "intros"
SLOTS = ("long", "medium", "short")
BIG_MAX = 22     # characters of a card's big line
SMALL_MAX = 34   # characters of a card's small line
LONG_MIN = 6.0   # s, a long take
MEDIUM = (1.0, 5.0)  # s, a medium take
TWO_LINES_MIN = 2.0  # s, a medium take that shows a card of two lines


def check(intro, root=ROOT):
    """The faults of one shot list, as lines of text."""
    out = []
    shots = intro.get("shots")
    if not isinstance(shots, list) or not shots:
        return ["shots is missing or empty"]
    seen = set()
    for i, s in enumerate(shots):
        sid = s.get("id", f"#{i}")
        if sid in seen:
            out.append(f"{sid}: id used twice")
        seen.add(sid)
        if s.get("slot") not in SLOTS:
            out.append(f"{sid}: slot is {s.get('slot')!r}, "
                       f"not one of {SLOTS}")
        if not s.get("view"):
            out.append(f"{sid}: no view")
        out += _text(sid, s.get("text"))
        out += _source(sid, s, root)
        out += _times(sid, s)
    out += _triplets(shots)
    out += _order(shots, intro.get("length_s"))
    return out


def _text(sid, text):
    """A card's lines and their lengths."""
    if text is None:
        return []
    out = []
    big, small = text.get("big"), text.get("small")
    if not big:
        out.append(f"{sid}: a card without a big line")
    elif len(big) > BIG_MAX:
        out.append(f"{sid}: big line of {len(big)} characters, "
                   f"{BIG_MAX} at most")
    if small and len(small) > SMALL_MAX:
        out.append(f"{sid}: small line of {len(small)} characters, "
                   f"{SMALL_MAX} at most")
    return out


def _source(sid, shot, root):
    """A source names a file of the repository, with or without a line."""
    src = shot.get("source")
    if src is None:
        return []
    path = src.split(":")[0]
    if not (root / path).is_file():
        return [f"{sid}: source {path} is not a file"]
    return []


def _times(sid, shot):
    """A timed shot's length against its slot."""
    a, b = shot.get("from"), shot.get("to")
    if a is None and b is None:
        return []
    if a is None or b is None:
        return [f"{sid}: one of from and to is set, the other is not"]
    out, n = [], b - a
    if n <= 0:
        return [f"{sid}: ends at or before its start"]
    slot, text = shot.get("slot"), shot.get("text")
    if slot == "long" and n < LONG_MIN:
        out.append(f"{sid}: a long take of {n:.2f}s, {LONG_MIN}s at least")
    if slot == "medium":
        if not MEDIUM[0] <= n <= MEDIUM[1]:
            out.append(f"{sid}: a medium take of {n:.2f}s, "
                       f"{MEDIUM[0]}s to {MEDIUM[1]}s")
        elif text and text.get("small") and n < TWO_LINES_MIN:
            out.append(f"{sid}: a card of two lines in {n:.2f}s, "
                       f"{TWO_LINES_MIN}s at least")
    return out


def _triplets(shots):
    """Short shots come in runs of three."""
    out, run = [], []
    for s in shots + [{}]:
        if s.get("slot") == "short":
            run.append(s.get("id"))
            continue
        if run and len(run) % 3:
            out.append(f"{run[0]}: a run of {len(run)} short shots, "
                       "not a multiple of 3")
        run = []
    return out


def _order(shots, length):
    """Timed shots follow one another without a gap."""
    timed = [s for s in shots
             if s.get("from") is not None and s.get("to") is not None]
    if not timed:
        return []
    out = []
    if len(timed) != len(shots):
        out.append("some shots have times and some have none")
    for a, b in zip(timed, timed[1:], strict=False):
        if abs(a["to"] - b["from"]) > 1e-6:
            out.append(f"{a['id']}: ends at {a['to']}, "
                       f"{b['id']} starts at {b['from']}")
    if length is not None and abs(timed[-1]["to"] - length) > 1e-6:
        out.append(f"the last shot ends at {timed[-1]['to']}, "
                   f"length_s is {length}")
    return out


def main(argv):
    """Check the lists named, or every list in the tree."""
    files = [Path(a) for a in argv] or sorted(INTROS.glob("*.json"))
    bad = 0
    for f in files:
        faults = check(json.loads(f.read_text(encoding="utf-8")))
        for line in faults:
            print(f"{f.name}: {line}")
        bad += bool(faults)
        if not faults:
            print(f"{f.name}: ok")
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
