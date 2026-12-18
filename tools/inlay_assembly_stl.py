#!/usr/bin/env python3
"""Write the whole bench as an STL file: the case assembly and its E-stop.

The inlay creator needs the bench's top-down silhouette as it is packed:
the case, the XT60 connector and the emergency stop button, which stands
out of the case's end wall.  hardware/mechanical/models/casing/
rcbench_case.step is an assembly (the case body, the XT60 housing and its 2
contacts) with no STL.  This tool reads it with Open CASCADE (the
`cadquery-ocp` package), puts the M16 emergency stop of
parts/estop_m16_assembly.step into the case's M16 bore, tessellates the
whole with 0.1mm linear deflection and writes
hardware/mechanical/models/casing/rcbench_case_assembly.stl, a binary file.
tools/inlay_catalogue.py reads that file with the standard library.

    python3 tools/inlay_assembly_stl.py           # write the file
    python3 tools/inlay_assembly_stl.py --check   # compare it to the STEP

The E-stop's place: the bore is the case's only cylindrical face of radius
8.10mm (the M16 hole, 16.2mm).  The assembly's z axis, with the panel's
front face at z = 0, runs outward along the bore's axis and its origin lies
on the bore's outer end.  The case's end wall is 2.0mm thick and the model
of the button assumes a 1.6mm panel; the 0.4mm difference lies inside the
case.  The turn about the axis is not read: the head is round.

--check needs Open CASCADE: the committed file's box must match the STEP's
within 0.1mm and its silhouette area the silhouette of a fresh tessellation
within 0.5%.  The silhouette is the union of the triangles' projections on
the case's x-y plane in a 0.1mm raster, as tools/inlay_catalogue.py makes it.

SPDX-License-Identifier: MIT
"""

import argparse
import math
import pathlib
import struct
import sys

import inlay_catalogue as ic

CASING = ic.MODELS / "casing"
CASE = CASING / "rcbench_case.step"
ESTOP = ic.MODELS / "parts" / "estop_m16_assembly.step"
OUT = CASING / "rcbench_case_assembly.stl"
DEFLECTION = 0.1
ANGULAR = 0.5
BORE_RADIUS = 8.10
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


def find_bore(case):
    """Find the M16 bore of the case.

    Args:
        case: The case assembly's shape.

    Returns:
        A tuple (origin, direction): the center of the bore's outer end and
        the unit vector pointing out of the case, as 3-tuples.

    Raises:
        ValueError: The case has no or more than one bore of 8.10mm.
    """
    from OCP.BRepAdaptor import BRepAdaptor_Surface
    from OCP.GeomAbs import GeomAbs_Cylinder
    from OCP.TopAbs import TopAbs_FACE
    from OCP.TopExp import TopExp_Explorer
    from OCP.TopoDS import TopoDS

    found = []
    ex = TopExp_Explorer(case, TopAbs_FACE)
    while ex.More():
        face = TopoDS.Face(ex.Current())
        surf = BRepAdaptor_Surface(face)
        if (surf.GetType() == GeomAbs_Cylinder
                and abs(surf.Cylinder().Radius() - BORE_RADIUS) < 0.01):
            found.append((face, surf.Cylinder().Axis()))
        ex.Next()
    axes = {(round(a.Location().X(), 3), round(a.Location().Y(), 3),
             round(a.Location().Z(), 3)) for _, a in found}
    if len(axes) != 1:
        raise ValueError(f"{len(axes)} bores of radius {BORE_RADIUS}mm")
    face, axis = found[0]
    loc, d = axis.Location(), axis.Direction()
    lo = shape_box(case)
    centre = [(lo[i] + lo[i + 3]) / 2 for i in range(3)]
    fbox = shape_box(face)
    fc = [(fbox[i] + fbox[i + 3]) / 2 for i in range(3)]
    direction = [d.X(), d.Y(), d.Z()]
    sign = 1 if sum(direction[i] * (fc[i] - centre[i])
                    for i in range(3)) > 0 else -1
    direction = [sign * v for v in direction]
    corners = [(x, y, z) for x in (fbox[0], fbox[3])
               for y in (fbox[1], fbox[4]) for z in (fbox[2], fbox[5])]
    base = (loc.X(), loc.Y(), loc.Z())
    reach = max(sum((c[i] - base[i]) * direction[i] for i in range(3))
                for c in corners)
    origin = tuple(base[i] + direction[i] * reach for i in range(3))
    return origin, tuple(direction)


def placed_estop(origin, direction):
    """Move the E-stop assembly into the bore.

    Args:
        origin: The center of the bore's outer end.
        direction: The unit vector out of the case.

    Returns:
        The E-stop shape with its z axis along `direction`.

    Raises:
        ValueError: A probe point of the placement does not land where the
            bore's axis puts it.
    """
    from OCP.BRepBuilderAPI import BRepBuilderAPI_Transform
    from OCP.gp import gp_Ax3, gp_Dir, gp_Pnt, gp_Trsf

    target = gp_Ax3(gp_Pnt(*origin), gp_Dir(*direction))
    trsf = gp_Trsf()
    trsf.SetTransformation(target, gp_Ax3())
    trsf.Invert()
    probe = gp_Pnt(0, 0, 10).Transformed(trsf)
    want = [origin[i] + 10 * direction[i] for i in range(3)]
    got = [probe.X(), probe.Y(), probe.Z()]
    if max(abs(got[i] - want[i]) for i in range(3)) > 1e-6:
        trsf.Invert()
        probe = gp_Pnt(0, 0, 10).Transformed(trsf)
        got = [probe.X(), probe.Y(), probe.Z()]
        if max(abs(got[i] - want[i]) for i in range(3)) > 1e-6:
            raise ValueError("the E-stop's placement is wrong")
    return BRepBuilderAPI_Transform(load(ESTOP), trsf, True).Shape()


def whole_bench():
    """Build the case assembly with its E-stop in the bore.

    Returns:
        The compound of both.
    """
    from OCP.BRep import BRep_Builder
    from OCP.TopoDS import TopoDS_Compound

    case = load(CASE)
    origin, direction = find_bore(case)
    comp = TopoDS_Compound()
    builder = BRep_Builder()
    builder.MakeCompound(comp)
    builder.Add(comp, case)
    builder.Add(comp, placed_estop(origin, direction))
    return comp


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


def stl_bytes(tris):
    """Write triangles as a binary STL file.

    Args:
        tris: Triangles from `triangles`.

    Returns:
        The file's bytes.
    """
    head = b"rcbench_case_assembly: rcbench_case.step with the M16 E-stop"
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


def check(out=OUT):
    """Compare the committed STL with the STEP files.

    Args:
        out: The STL file to compare.

    Returns:
        A list of the differences found; empty when the file matches.
    """
    bench = whole_bench()
    fresh = triangles(bench)
    problems = []
    want = shape_box(bench)
    have_tris = ic.read_stl(out)
    have = tris_box(have_tris)
    for name, w, h in zip(("xmin", "ymin", "zmin", "xmax", "ymax", "zmax"),
                          want, have, strict=True):
        if abs(w - h) > BOX_TOLERANCE:
            problems.append(f"{name}: STEP {w:.3f}mm, STL {h:.3f}mm")
    a_fresh = silhouette_area(fresh)
    a_have = silhouette_area(have_tris)
    if abs(a_have - a_fresh) > AREA_TOLERANCE * a_fresh:
        problems.append(f"silhouette area: STEP {a_fresh:.1f}mm2, "
                        f"STL {a_have:.1f}mm2")
    print(f"box {[round(v, 2) for v in want]}; silhouette "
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
                    help="compare the committed file with the STEP files")
    ap.add_argument("--out", default=str(OUT))
    args = ap.parse_args(argv)
    try:
        if args.check:
            problems = check(pathlib.Path(args.out))
            for p in problems:
                print(f"FAIL {p}", file=sys.stderr)
            return 1 if problems else 0
        tris = triangles(whole_bench())
        data = stl_bytes(tris)
        pathlib.Path(args.out).write_bytes(data)
        print(f"wrote {args.out}: {len(tris)} triangles, "
              f"{len(data)} bytes")
        return 0
    except ImportError:
        print("the package cadquery-ocp is missing: "
              "pip install cadquery-ocp", file=sys.stderr)
        return 2


if __name__ == "__main__":
    sys.exit(main())
