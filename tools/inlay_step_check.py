#!/usr/bin/env python3
"""Read an inlay STEP file with Open CASCADE and check the solid.

The inlay creator under inlay/ writes its STEP files with its own writer.
This tool is the independent reader: Open CASCADE (the `cadquery-ocp`
package) loads the file, and the tool checks that the file holds one valid
closed solid and that its volume is the one expected.

    python3 tools/inlay_step_check.py FILE.step --volume MM3 [--faces N]

Exit code 0 when every check passes, 1 when one fails, 2 when the package
is missing.  `pip install cadquery-ocp` installs it.

SPDX-License-Identifier: MIT
"""

import argparse
import sys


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


def main(argv=None):
    """Run the tool.

    Args:
        argv: Arguments; the command line when None.

    Returns:
        The exit code.
    """
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("file")
    ap.add_argument("--volume", type=float, help="expected volume, mm3")
    ap.add_argument("--faces", type=int, help="expected number of faces")
    ap.add_argument("--tolerance", type=float, default=1e-4,
                    help="relative volume tolerance (default 1e-4)")
    args = ap.parse_args(argv)
    try:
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
