#!/usr/bin/env python3
"""Open the sigrok files test_la_sr wrote with Python's zipfile.

Each <name>.sr must open, testzip() must find no bad CRC, the entries must
be `version`, `metadata` and `logic-1-1` onwards in order, `version` must
hold "2", and the metadata must read as INI (configparser) with the keys
libsigrok's session loader reads: capturefile, total probes, samplerate,
unitsize and probe1 to probeN.  The chunks together hold one byte a
sample; their sizes must add up to a whole number of samples.

Usage: check_la_sr.py <folder>
"""

import configparser
import pathlib
import sys
import zipfile

WANT = ("empty", "raw8", "nib1", "probe8", "edges", "div4")


def check(path):
    """The problem with one file, or None."""
    with zipfile.ZipFile(path) as z:
        bad = z.testzip()
        if bad is not None:
            return f"bad CRC in {bad}"
        names = z.namelist()
        if names[:2] != ["version", "metadata"]:
            return f"first entries {names[:2]}"
        chunks = names[2:]
        if not chunks or chunks != [f"logic-1-{i}" for i in
                                    range(1, len(chunks) + 1)]:
            return f"chunks {chunks}"
        if z.read("version") != b"2":
            return "version is not 2"
        meta = configparser.ConfigParser()
        meta.read_string(z.read("metadata").decode("ascii"))
        dev = meta["device 1"]
        if dev["capturefile"] != "logic-1" or dev["unitsize"] != "1":
            return "capturefile or unitsize"
        probes = int(dev["total probes"])
        if not 1 <= probes <= 8:
            return f"total probes {probes}"
        for i in range(1, probes + 1):
            if not dev.get(f"probe{i}"):
                return f"probe{i} missing"
        if not dev["samplerate"].endswith("Hz"):
            return f"samplerate {dev['samplerate']}"
        if "sigrok version" not in meta["global"]:
            return "sigrok version missing"
    return None


def main():
    """Check every expected file; exit 1 on the first problem."""
    folder = pathlib.Path(sys.argv[1])
    for name in WANT:
        path = folder / f"{name}.sr"
        if not path.is_file():
            print(f"{path}: missing")
            return 1
        problem = check(path)
        if problem is not None:
            print(f"{path}: {problem}")
            return 1
        print(f"ok    {path.name}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
