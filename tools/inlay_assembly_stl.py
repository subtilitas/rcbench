#!/usr/bin/env python3
"""Write the inlay creator's assemblies as STL files.

The inlay creator needs a device's top-down silhouette as it is packed.
Two devices have no STL as a whole:

- bench: hardware/mechanical/models/casing/rcbench_case.step, an assembly
  (the case body, the XT60 housing and its 2 contacts), with the M16
  emergency stop of parts/estop_m16_button.step, estop_m16_nut.step and
  estop_m16_shim.step placed by the 4x4 matrices of
  casing/rcbench_estop_placement.json (from the owner's full assembly, in
  the case's frame).  Written to casing/rcbench_case_assembly.stl.
- ina228_xt90: casing/ina228_xt90_case.step (17 solids, rounded walls) and
  the module pcb/ina228_xt90.step with its XT90 connectors.  Written to
  casing/ina228_xt90_case_assembly.stl.

The tool reads each with Open CASCADE (the `cadquery-ocp` package),
tessellates the whole with 0.1mm linear deflection and writes a binary STL.
tools/inlay_catalogue.py reads these files with the standard library.

    python3 tools/inlay_assembly_stl.py           # write both files
    python3 tools/inlay_assembly_stl.py --check   # compare them to the STEP
    python3 tools/inlay_assembly_stl.py --only ina228_xt90

--check needs Open CASCADE: the committed file's box must match the STEP's
within 0.1mm and its silhouette area the silhouette of a fresh tessellation
within 0.5%.  The silhouette is the union of the triangles' projections on
the x-y plane in a 0.1mm raster, as tools/inlay_catalogue.py makes it.

SPDX-License-Identifier: MIT
"""

import argparse
import json
import math
import pathlib
import struct
import sys

import inlay_catalogue as ic

CASING = ic.MODELS / "casing"
CASE = CASING / "rcbench_case.step"
PLACEMENT = CASING / "rcbench_estop_placement.json"
XT90_CASE = CASING / "ina228_xt90_case.step"
XT90_MODULE = ic.MODELS / "pcb" / "ina228_xt90.step"
OUT = CASING / "rcbench_case_assembly.stl"
OUT_XT90 = CASING / "ina228_xt90_case_assembly.stl"
DEFLECTION = 0.1
ANGULAR = 0.5
BOX_TOLERANCE = 0.1
AREA_TOLERANCE = 0.005


def load(path):
    """Read a STEP file into one shape, every placement applied.

    Args:
        path: The STEP file.

    Returns:
        The OCP shape.

    Raises:
        ValueError: Open CASCADE cannot read the file.
    """
    from OCP.IFSelect import IFSelect_RetDone
    from OCP.STEPControl import STEPControl_Reader

    reader = STEPControl_Reader()
    if reader.ReadFile(str(path)) != IFSelect_RetDone:
        raise ValueError(f"{path}: cannot read the file")
    reader.TransferRoots()
    return reader.OneShape()


def shape_box(shape):
    """Return the box of a shape.

    Args:
        shape: An OCP shape.

    Returns:
        A tuple (xmin, ymin, zmin, xmax, ymax, zmax) in mm.
    """
    from OCP.Bnd import Bnd_Box
    from OCP.BRepBndLib import BRepBndLib

    box = Bnd_Box()
    BRepBndLib.AddOptimal_s(shape, box, False, False)
    lo, hi = box.CornerMin(), box.CornerMax()
    return (lo.X(), lo.Y(), lo.Z(), hi.X(), hi.Y(), hi.Z())


def placed_estop():
    """Place the M16 emergency stop's parts as the owner's assembly does.

    Returns:
        A list of OCP shapes in the frame of rcbench_case.step: the button,
        the nut and the shim, each moved by its matrix of PLACEMENT.

    Raises:
        ValueError: A matrix is not a rigid motion (rotation part not
            orthonormal).
    """
    from OCP.BRepBuilderAPI import BRepBuilderAPI_Transform
    from OCP.gp import gp_Trsf

    shapes = []
    for part in json.loads(PLACEMENT.read_text(encoding="utf-8"))["parts"]:
        m = part["matrix"]
        for i in range(3):
            for j in range(3):
                dot = sum(m[i][k] * m[j][k] for k in range(3))
                if abs(dot - (1.0 if i == j else 0.0)) > 1e-6:
                    raise ValueError(f"{part['model']}: matrix is not rigid")
        trsf = gp_Trsf()
        trsf.SetValues(*m[0][:4], *m[1][:4], *m[2][:4])
        shape = load(ic.MODELS / part["model"])
        shapes.append(BRepBuilderAPI_Transform(shape, trsf, True).Shape())
    return shapes


def compound(shapes):
    """Put shapes in one compound.

    Args:
        shapes: OCP shapes.

    Returns:
        The compound.
    """
    from OCP.BRep import BRep_Builder
    from OCP.TopoDS import TopoDS_Compound

    comp = TopoDS_Compound()
    builder = BRep_Builder()
    builder.MakeCompound(comp)
    for shape in shapes:
        builder.Add(comp, shape)
    return comp


def whole_bench():
    """Build the case assembly with its E-stop in the bore.

    Returns:
        The compound of both.
    """
    return compound([load(CASE), *placed_estop()])


def xt90_module():
    """Build the INA228 XT90 case with the module and its XT90 connectors.

    Returns:
        The compound of the case's 17 solids and the module.
    """
    return compound([load(XT90_CASE), load(XT90_MODULE)])


def triangles(shape):
    """Tessellate a shape.

    Args:
        shape: An OCP shape.

    Returns:
        A list of triangles, each a tuple of 9 floats, counter-clockwise
        seen from outside.
    """
    from OCP.BRep import BRep_Tool
    from OCP.BRepMesh import BRepMesh_IncrementalMesh
    from OCP.TopAbs import TopAbs_FACE, TopAbs_REVERSED
    from OCP.TopExp import TopExp_Explorer
    from OCP.TopLoc import TopLoc_Location
    from OCP.TopoDS import TopoDS

    BRepMesh_IncrementalMesh(shape, DEFLECTION, False, ANGULAR, True)
    out = []
    ex = TopExp_Explorer(shape, TopAbs_FACE)
    while ex.More():
        face = TopoDS.Face(ex.Current())
        loc = TopLoc_Location()
        tri = BRep_Tool.Triangulation_s(face, loc)
        if tri is not None:
            trsf = loc.Transformation()
            flip = face.Orientation() == TopAbs_REVERSED
            pts = [tri.Node(i + 1).Transformed(trsf)
                   for i in range(tri.NbNodes())]
            for i in range(tri.NbTriangles()):
                a, b, c = tri.Triangle(i + 1).Get()
                if flip:
                    b, c = c, b
                p = [pts[a - 1], pts[b - 1], pts[c - 1]]
                out.append(tuple(v for q in p
                                 for v in (q.X(), q.Y(), q.Z())))
        ex.Next()
    return out


def stl_bytes(tris, head):
    """Write triangles as a binary STL file.

    Args:
        tris: Triangles from `triangles`.
        head: The 80-byte header's text, as bytes.

    Returns:
        The file's bytes.
    """
    data = bytearray(head.ljust(80, b" "))
    data += struct.pack("<I", len(tris))
    for t in tris:
        u = [t[3 + k] - t[k] for k in range(3)]
        v = [t[6 + k] - t[k] for k in range(3)]
        n = [u[1] * v[2] - u[2] * v[1], u[2] * v[0] - u[0] * v[2],
             u[0] * v[1] - u[1] * v[0]]
        m = math.sqrt(sum(c * c for c in n)) or 1.0
        data += struct.pack("<12fH", *(c / m for c in n), *t, 0)
    return bytes(data)


def silhouette_area(tris):
    """Return the area of the union of the triangles' projections.

    Args:
        tris: Triangles, 9 floats each.

    Returns:
        The area in mm2, counted in the raster of tools/inlay_catalogue.py.
    """
    xs = [t[k] for t in tris for k in (0, 3, 6)]
    ys = [t[k] for t in tris for k in (1, 4, 7)]
    x0 = math.floor(min(xs) / ic.GRID) * ic.GRID - ic.GRID
    y0 = math.floor(min(ys) / ic.GRID) * ic.GRID - ic.GRID
    grid = ic.Raster(x0, y0, math.ceil((max(xs) - x0) / ic.GRID) + 2,
                     math.ceil((max(ys) - y0) / ic.GRID) + 2)
    for t in tris:
        grid.fill_triangle(t)
    return sum(bin(row).count("1") for row in grid.rows) * ic.GRID ** 2


def tris_box(tris):
    """Return the box of triangles.

    Args:
        tris: Triangles, 9 floats each.

    Returns:
        A tuple (xmin, ymin, zmin, xmax, ymax, zmax).
    """
    cols = [[t[k] for t in tris for k in range(c, 9, 3)] for c in range(3)]
    return tuple(min(c) for c in cols) + tuple(max(c) for c in cols)


ASSEMBLIES = {
    "bench": (whole_bench, OUT,
              b"rcbench_case_assembly: rcbench_case.step with the M16 E-stop"),
    "ina228_xt90": (xt90_module, OUT_XT90,
                    b"ina228_xt90_case_assembly: case, 17 solids, and module"),
}


def check(name="bench", out=None):
    """Compare a committed STL with its STEP files.

    Args:
        name: A key of ASSEMBLIES.
        out: The STL file to compare; the assembly's own when None.

    Returns:
        A list of the differences found; empty when the file matches.
    """
    build, default, _ = ASSEMBLIES[name]
    out = default if out is None else out
    whole = build()
    fresh = triangles(whole)
    problems = []
    want = shape_box(whole)
    have_tris = ic.read_stl(out)
    have = tris_box(have_tris)
    for axis, w, h in zip(("xmin", "ymin", "zmin", "xmax", "ymax", "zmax"),
                          want, have, strict=True):
        if abs(w - h) > BOX_TOLERANCE:
            problems.append(f"{name} {axis}: STEP {w:.3f}mm, "
                            f"STL {h:.3f}mm")
    a_fresh = silhouette_area(fresh)
    a_have = silhouette_area(have_tris)
    if abs(a_have - a_fresh) > AREA_TOLERANCE * a_fresh:
        problems.append(f"{name} silhouette area: STEP {a_fresh:.1f}mm2, "
                        f"STL {a_have:.1f}mm2")
    print(f"{name}: box {[round(v, 2) for v in want]}; silhouette "
          f"{a_fresh:.1f}mm2 (fresh) {a_have:.1f}mm2 (file)")
    return problems


def main(argv=None):
    """Run the tool.

    Args:
        argv: Arguments; the command line when None.

    Returns:
        The exit code: 0, 1 when --check finds a difference, 2 when the
        package is missing.
    """
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("--check", action="store_true",
                    help="compare the committed files with the STEP files")
    ap.add_argument("--only", choices=sorted(ASSEMBLIES),
                    help="one assembly; all when absent")
    args = ap.parse_args(argv)
    names = [args.only] if args.only else sorted(ASSEMBLIES)
    try:
        failed = False
        for name in names:
            build, out, head = ASSEMBLIES[name]
            if args.check:
                problems = check(name)
                for p in problems:
                    print(f"FAIL {p}", file=sys.stderr)
                failed = failed or bool(problems)
                continue
            tris = triangles(build())
            data = stl_bytes(tris, head)
            out.write_bytes(data)
            print(f"wrote {out}: {len(tris)} triangles, {len(data)} bytes")
        return 1 if failed else 0
    except ImportError:
        print("the package cadquery-ocp is missing: "
              "pip install cadquery-ocp", file=sys.stderr)
        return 2


if __name__ == "__main__":
    sys.exit(main())
