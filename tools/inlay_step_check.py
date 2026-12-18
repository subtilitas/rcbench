#!/usr/bin/env python3
"""Read an inlay STEP file with Open CASCADE and check the solid.

The inlay creator under inlay/ writes its STEP files with its own writer.
This tool is the independent reader: Open CASCADE (the `cadquery-ocp`
package) loads the file, and the tool checks that the file holds one valid
closed solid and that its volume is the one expected.

    python3 tools/inlay_step_check.py FILE.step --volume MM3 [--faces N]
    python3 tools/inlay_step_check.py --designs inlay/test/ocp-designs.txt

The second form writes each design of the file (one hash text of the page a
line) with `node inlay/tools/export.ts` and checks the STEP file of each
against the volume and the face count the exporter reports.

Exit code 0 when every check passes, 1 when one fails, 2 when the package
is missing.  `pip install cadquery-ocp` installs it.

SPDX-License-Identifier: MIT
"""

import argparse
import json
import pathlib
import subprocess
import sys
import tempfile

ROOT = pathlib.Path(__file__).resolve().parent.parent


def check(path, volume=None, faces=None, tolerance=1e-4):
    """Load a STEP file and return the facts of its shape.

    Args:
        path: The STEP file.
        volume: The volume the solid should have, mm3, or None.
        faces: The number of faces the solid should have, or None.
        tolerance: The relative volume difference that still passes.

    Returns:
        A tuple (facts, problems): a dict of what was read and a list of
        the checks that failed.
    """
    from OCP.BRepCheck import BRepCheck_Analyzer
    from OCP.BRepGProp import BRepGProp
    from OCP.GProp import GProp_GProps
    from OCP.IFSelect import IFSelect_RetDone
    from OCP.STEPControl import STEPControl_Reader
    from OCP.TopAbs import TopAbs_FACE, TopAbs_SHELL, TopAbs_SOLID
    from OCP.TopExp import TopExp_Explorer

    def count(shape, kind):
        ex = TopExp_Explorer(shape, kind)
        n = 0
        while ex.More():
            n += 1
            ex.Next()
        return n

    reader = STEPControl_Reader()
    if reader.ReadFile(str(path)) != IFSelect_RetDone:
        return {}, [f"{path}: Open CASCADE cannot read the file"]
    reader.TransferRoots()
    shape = reader.OneShape()
    props = GProp_GProps()
    BRepGProp.VolumeProperties_s(shape, props)
    facts = {
        "valid": BRepCheck_Analyzer(shape).IsValid(),
        "solids": count(shape, TopAbs_SOLID),
        "shells": count(shape, TopAbs_SHELL),
        "faces": count(shape, TopAbs_FACE),
        "volume": props.Mass(),
    }
    problems = []
    if not facts["valid"]:
        problems.append("BRepCheck_Analyzer: the shape is not valid")
    if facts["solids"] != 1 or facts["shells"] != 1:
        problems.append(f"expected 1 solid with 1 shell, found "
                        f"{facts['solids']} and {facts['shells']}")
    if facts["volume"] <= 0:
        problems.append("the volume is not positive: the shell is open or "
                        "turned inside out")
    if faces is not None and facts["faces"] != faces:
        problems.append(f"expected {faces} faces, found {facts['faces']}")
    off = abs(facts["volume"] - volume) if volume is not None else 0
    if volume is not None and off > tolerance * volume:
        problems.append(f"volume {facts['volume']:.3f}mm3 against "
                        f"{volume:.3f}mm3 expected")
    return facts, problems


def check_designs(listing, tolerance):
    """Export each design of a file with the page's code and check it.

    Args:
        listing: A text file with one design (the page's hash text) a line;
            empty lines and lines that start with # are skipped.
        tolerance: The relative volume difference that still passes.

    Returns:
        The number of designs that failed.
    """
    failed = 0
    lines = pathlib.Path(listing).read_text(encoding="utf-8").splitlines()
    for line in (ln.strip() for ln in lines):
        if not line or line.startswith("#"):
            continue
        with tempfile.TemporaryDirectory() as tmp:
            run = subprocess.run(
                ["node", "tools/export.ts", line, tmp], cwd=ROOT / "inlay",
                capture_output=True, text=True, check=False)
            if run.returncode != 0:
                print(f"FAIL export of {line}: {run.stderr.strip()}",
                      file=sys.stderr)
                failed += 1
                continue
            info = json.loads(run.stdout.strip().splitlines()[-1])
            step = pathlib.Path(tmp) / f"{info['stem']}.step"
            facts, problems = check(step, info["volume"], info["faces"],
                                    tolerance)
            print(f"{line[:60]}: {facts}")
            for p in problems:
                print(f"FAIL {p}", file=sys.stderr)
            failed += 1 if problems else 0
    return failed


def main(argv=None):
    """Run the tool.

    Args:
        argv: Arguments; the command line when None.

    Returns:
        The exit code.
    """
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("file", nargs="?")
    ap.add_argument("--designs", help="a file of designs to export and check")
    ap.add_argument("--volume", type=float, help="expected volume, mm3")
    ap.add_argument("--faces", type=int, help="expected number of faces")
    ap.add_argument("--tolerance", type=float, default=1e-4,
                    help="relative volume tolerance (default 1e-4)")
    args = ap.parse_args(argv)
    try:
        if args.designs:
            return 1 if check_designs(args.designs, args.tolerance) else 0
        if not args.file:
            ap.error("name a STEP file or --designs")
        facts, problems = check(args.file, args.volume, args.faces,
                                args.tolerance)
    except ImportError:
        print("the package cadquery-ocp is missing: "
              "pip install cadquery-ocp", file=sys.stderr)
        return 2
    print(f"{args.file}: {facts}")
    for p in problems:
        print(f"FAIL {p}", file=sys.stderr)
    return 1 if problems else 0


if __name__ == "__main__":
    sys.exit(main())
