#!/usr/bin/env python3
"""Generate the inlay creator's element catalogue from the CAD models.

The browser tool under inlay/ draws a pocket for each device it places.  The
pocket follows the device's top-down outline.  This tool reads the models in
hardware/mechanical/models/ and writes inlay/src/catalogue.json: for each
element its names, its source files, its height, the orientation it lies in
and its outline polygon.

    python3 tools/inlay_catalogue.py           # write the file
    python3 tools/inlay_catalogue.py --check   # fail if the file differs

How an outline is made:

- Elements with a binary STL model: every triangle of the listed files is
  projected on the floor plane and filled into a raster of 0.1mm cells.  The
  union of the files is dilated by the clearance (0.5mm, a disc), its outer
  boundary is traced along the cell edges and simplified with the
  Douglas-Peucker rule to 0.1mm (coarser, in 0.05mm steps, when the polygon
  would hold more than 200 points).  Holes in the silhouette are not
  followed: a pocket has no island.
- An element with no STL (the INA228 XT90 case, the rsn9 carrier): a
  rectangle from the vertex points of the model's STEP file or from the
  numbers listed in ELEMENTS, grown by the clearance.
- The bench case's STEP assembly places the XT60 housing outside the STL:
  its vertex box is taken through the assembly's transformations.

An element lies with its bottom face down.  `flip` turns an element that the
model holds upside down by 180 degrees about the x axis.  The outline is
centered on its bounding box; the height is the extent of the listed models
in the direction the element stands up.

SPDX-License-Identifier: MIT
"""

import argparse
import json
import math
import pathlib
import re
import struct
import sys

ROOT = pathlib.Path(__file__).resolve().parent.parent
MODELS = ROOT / "hardware" / "mechanical" / "models"
OUT = ROOT / "inlay" / "src" / "catalogue.json"

GRID = 0.1
CLEARANCE = 0.5
SIMPLIFY = 0.1
SIMPLIFY_STEP = 0.05
MAX_POINTS = 200
# The standoff between the rsn9 carrier and the display board is not in the
# repository: 11.0mm is an assumption, enough for 2.54mm pin headers of the
# 9 servo ports (8.5mm) under the display's back parts (4.7mm in the model).
RSN9_CARRIER = (50.0, 96.0)
RSN9_PCB = 1.6
RSN9_STANDOFF = 11.0

ELEMENTS = [
    {
        "id": "bench",
        "en": "Bench with panel",
        "de": "Bench mit Panel",
        "stl": ["casing/rcbench_case_body.stl"],
        "step": ["casing/rcbench_case.step", "pcb/panel_7b.step"],
        "flip": True,
    },
    {
        "id": "power_node",
        "en": "Power node, INA228 case",
        "de": "Power-Node, INA228-Gehäuse",
        "stl": ["casing/ina228_node_plate.stl", "casing/ina228_node_frame.stl",
                "casing/ina228_node_bezel.stl"],
    },
    {
        "id": "ina228_xt90",
        "en": "INA228 XT90 module case",
        "de": "INA228-XT90-Modulgehäuse",
        "box_step": "casing/ina228_xt90_case.step",
    },
    {
        "id": "angle185",
        "en": "Angle node, 1.85in",
        "de": "Angle-Node, 1,85in",
        "stl": ["casing/lcd185_case.stl"],
    },
    {
        "id": "c6147",
        "en": "C6-1.47 node",
        "de": "C6-1.47-Node",
        "stl": ["casing/c6lcd147_case.stl"],
    },
    {
        "id": "display_node",
        "en": "Display node box",
        "de": "Display-Node-Box",
        "stl": ["casing/display_node_box.stl", "casing/display_node_lid.stl"],
    },
    {
        "id": "display_node_xt60",
        "en": "Display node box with XT60 seat",
        "de": "Display-Node-Box mit XT60-Sitz",
        "stl": ["casing/display_node_xt60_box.stl",
                "casing/display_node_xt60_lid.stl"],
    },
    {
        "id": "balance_node",
        "en": "Balance node box",
        "de": "Balance-Node-Box",
        "stl": ["casing/balance_node_case.stl",
                "casing/balance_node_lid.stl"],
    },
    {
        "id": "balance_sensor",
        "en": "Balance sensor case",
        "de": "Balance-Sensor-Gehäuse",
        "stl": ["casing/balance_sensor_case.stl",
                "casing/balance_sensor_lid.stl"],
    },
    {
        "id": "rsn9",
        "en": "rsn9 servo node with display",
        "de": "rsn9-Servo-Node mit Display",
        "rsn9": True,
    },
    {
        "id": "dial",
        "en": "M5Stack Dial in its hand-held base",
        "de": "M5Stack Dial in der Handhalterung",
        "stl": ["casing/dial_base_bottom.stl", "casing/dial_base_top.stl"],
        "height_step": "parts/m5dial.step",
    },
    {
        "id": "knob",
        "en": "Rotary knob (Dial base bottom, knob case, rotor)",
        "de": "Drehknopf (Dial-Basis unten, Knopf-Gehäuse, Rotor)",
        "stl": ["casing/dial_base_bottom.stl", "casing/knob_case.stl",
                "casing/knob_rotor.stl", "casing/knob_bezel.stl"],
    },
]


def read_stl(path):
    """Read a binary STL file.

    Args:
        path: The file.

    Returns:
        A list of triangles, each a tuple of 9 floats (3 vertices).

    Raises:
        ValueError: The file is not a binary STL file of its stated size.
    """
    data = pathlib.Path(path).read_bytes()
    if len(data) < 84:
        raise ValueError(f"{path}: not a binary STL file")
    count = struct.unpack_from("<I", data, 80)[0]
    if 84 + 50 * count != len(data):
        raise ValueError(f"{path}: size does not match {count} triangles")
    return [rec[3:12] for rec in struct.iter_unpack("<12fH", data[84:])]


def orient(tris, flip):
    """Turn triangles to the way the element lies.

    Args:
        tris: Triangles from read_stl.
        flip: True for a half turn about the x axis (y and z change sign).

    Returns:
        The triangles in the new frame.
    """
    if not flip:
        return tris
    return [(a, -b, -c, d, -e, -f, g, -h, -i)
            for a, b, c, d, e, f, g, h, i in tris]


def z_range(tris):
    """Return the lowest and highest z of a list of triangles.

    Args:
        tris: Triangles from read_stl.

    Returns:
        A tuple (low, high).
    """
    low = min(min(t[2], t[5], t[8]) for t in tris)
    high = max(max(t[2], t[5], t[8]) for t in tris)
    return low, high


class Raster:
    """A grid of cells, one big integer a row, bit i for column i."""

    def __init__(self, x0, y0, cols, rows):
        """Make an empty grid.

        Args:
            x0: The x of the lower-left corner in mm.
            y0: The y of the lower-left corner in mm.
            cols: The number of columns.
            rows: The number of rows.
        """
        self.x0 = x0
        self.y0 = y0
        self.cols = cols
        self.rows = [0] * rows

    def fill_triangle(self, tri):
        """Fill the cells whose centers lie in a triangle's projection.

        Args:
            tri: 9 floats, 3 vertices (x, y, z); z is ignored.
        """
        ax, ay, bx, by, cx, cy = (tri[0], tri[1], tri[3], tri[4], tri[6],
                                  tri[7])
        area = (bx - ax) * (cy - ay) - (cx - ax) * (by - ay)
        if abs(area) < 1e-9:
            return
        pts = ((ax, ay), (bx, by), (cx, cy))
        j0 = max(0, math.ceil((min(ay, by, cy) - self.y0) / GRID - 0.5))
        j1 = min(len(self.rows) - 1,
                 math.floor((max(ay, by, cy) - self.y0) / GRID - 0.5))
        for j in range(j0, j1 + 1):
            y = self.y0 + (j + 0.5) * GRID
            xs = []
            for k in range(3):
                px, py = pts[k]
                qx, qy = pts[(k + 1) % 3]
                if (py - y) * (qy - y) <= 0 and py != qy:
                    xs.append(px + (y - py) * (qx - px) / (qy - py))
            if len(xs) < 2:
                continue
            lo = math.ceil((min(xs) - self.x0) / GRID - 0.5 - 1e-9)
            hi = math.floor((max(xs) - self.x0) / GRID - 0.5 + 1e-9)
            lo = max(lo, 0)
            hi = min(hi, self.cols - 1)
            if hi >= lo:
                self.rows[j] |= ((1 << (hi - lo + 1)) - 1) << lo

    def fill_rect(self, xmin, ymin, xmax, ymax):
        """Fill the cells whose centers lie in a rectangle.

        Args:
            xmin: Left edge in mm.
            ymin: Lower edge in mm.
            xmax: Right edge in mm.
            ymax: Upper edge in mm.
        """
        quad = ((xmin, ymin, 0, xmax, ymin, 0, xmax, ymax, 0),
                (xmin, ymin, 0, xmax, ymax, 0, xmin, ymax, 0))
        for tri in quad:
            self.fill_triangle(tri)

    def dilate(self, radius_mm):
        """Return a grid grown by a disc.

        Args:
            radius_mm: The disc's radius in mm.

        Returns:
            A new Raster.
        """
        r = round(radius_mm / GRID)
        half = [int(math.sqrt(r * r - d * d)) for d in range(r + 1)]
        out = Raster(self.x0, self.y0, self.cols, len(self.rows))
        spread = {}
        for j, row in enumerate(self.rows):
            if row == 0:
                continue
            for w in set(half):
                m = row
                for s in range(1, w + 1):
                    m |= (row << s) | (row >> s)
                spread[(j, w)] = m & ((1 << self.cols) - 1)
        for j in range(len(self.rows)):
            acc = 0
            for d in range(-r, r + 1):
                k = j + d
                if 0 <= k < len(self.rows):
                    acc |= spread.get((k, half[abs(d)]), 0)
            out.rows[j] = acc
        return out

    def cell(self, i, j):
        """Tell whether a cell is set.

        Args:
            i: Column.
            j: Row.

        Returns:
            True when the cell is inside the grid and set.
        """
        if j < 0 or j >= len(self.rows) or i < 0 or i >= self.cols:
            return False
        return bool((self.rows[j] >> i) & 1)

    def outer_boundary(self):
        """Trace the outer boundary of the lowest, leftmost shape.

        Returns:
            Corner points (x, y) in mm, counter-clockwise, with a point at
            every turn.

        Raises:
            ValueError: The grid is empty.
        """
        j0 = next((j for j, row in enumerate(self.rows) if row), None)
        if j0 is None:
            raise ValueError("empty raster")
        row = self.rows[j0]
        i0 = (row & -row).bit_length() - 1
        # The boundary runs with the shape on its left.  It arrives at the
        # lowest, leftmost cell's lower-left corner heading south (d = 3).
        x, y, d = i0, j0, 3
        dirs = ((1, 0), (0, 1), (-1, 0), (0, -1))
        # Cells ahead-left and ahead-right of a corner, by incoming heading.
        ahead = (((0, 0), (0, -1)), ((-1, 0), (0, 0)),
                 ((-1, -1), (-1, 0)), ((0, -1), (-1, -1)))
        pts = []
        for _ in range(4 * self.cols * len(self.rows)):
            (fl, fr) = ahead[d]
            if self.cell(x + fr[0], y + fr[1]):
                nd = (d - 1) % 4
            elif self.cell(x + fl[0], y + fl[1]):
                nd = d
            else:
                nd = (d + 1) % 4
            if nd != d:
                pts.append((x, y))
            d = nd
            x += dirs[d][0]
            y += dirs[d][1]
            if (x, y) == (i0, j0) and d == 3:
                break
        else:
            raise ValueError("boundary does not close")
        return [(self.x0 + px * GRID, self.y0 + py * GRID)
                for px, py in pts]


def area(poly):
    """Return the signed area of a polygon, positive counter-clockwise.

    Args:
        poly: A list of (x, y).

    Returns:
        The area in square units.
    """
    return sum(poly[i][0] * poly[(i + 1) % len(poly)][1]
               - poly[(i + 1) % len(poly)][0] * poly[i][1]
               for i in range(len(poly))) / 2


def _seg_dist(p, a, b):
    """Distance of a point from a segment."""
    dx, dy = b[0] - a[0], b[1] - a[1]
    n = dx * dx + dy * dy
    t = 0.0 if n == 0 else max(
        0.0, min(1.0, ((p[0] - a[0]) * dx + (p[1] - a[1]) * dy) / n))
    return math.hypot(p[0] - a[0] - t * dx, p[1] - a[1] - t * dy)


def _dp(pts, tol):
    """Douglas-Peucker on an open chain; keeps both end points."""
    if len(pts) < 3:
        return list(pts)
    far, at = 0.0, 0
    for i in range(1, len(pts) - 1):
        dist = _seg_dist(pts[i], pts[0], pts[-1])
        if dist > far:
            far, at = dist, i
    if far <= tol:
        return [pts[0], pts[-1]]
    return _dp(pts[:at + 1], tol)[:-1] + _dp(pts[at:], tol)


def simplify(poly, tol):
    """Simplify a closed polygon with the Douglas-Peucker rule.

    Args:
        poly: A list of (x, y).
        tol: The largest distance a dropped point may have from the result.

    Returns:
        The simplified polygon.
    """
    if len(poly) <= 3:
        return list(poly)
    far = max(range(len(poly)),
              key=lambda i: math.hypot(poly[i][0] - poly[0][0],
                                       poly[i][1] - poly[0][1]))
    first = _dp(poly[:far + 1], tol)
    second = _dp(poly[far:] + [poly[0]], tol)
    return first[:-1] + second[:-1]


def outline_of(tris_list, rects=()):
    """Make the clearance outline of a set of triangles and rectangles.

    Args:
        tris_list: A list of triangle lists, all in the element's frame.
        rects: Rectangles (xmin, ymin, xmax, ymax) added to the shape.

    Returns:
        A counter-clockwise polygon in mm, not yet centered.
    """
    xs, ys = [], []
    for tris in tris_list:
        for t in tris:
            xs += (t[0], t[3], t[6])
            ys += (t[1], t[4], t[7])
    for r in rects:
        xs += (r[0], r[2])
        ys += (r[1], r[3])
    margin = CLEARANCE + 2 * GRID
    x0 = math.floor((min(xs) - margin) / GRID) * GRID
    y0 = math.floor((min(ys) - margin) / GRID) * GRID
    cols = math.ceil((max(xs) + margin - x0) / GRID) + 1
    rows = math.ceil((max(ys) + margin - y0) / GRID) + 1
    grid = Raster(x0, y0, cols, rows)
    for tris in tris_list:
        for t in tris:
            grid.fill_triangle(t)
    for r in rects:
        grid.fill_rect(*r)
    boundary = grid.dilate(CLEARANCE).outer_boundary()
    tol = SIMPLIFY
    poly = simplify(boundary, tol)
    while len(poly) > MAX_POINTS:
        tol += SIMPLIFY_STEP
        poly = simplify(boundary, tol)
    return poly


def centered(poly):
    """Center a polygon on its bounding box and round it to 0.01mm.

    Args:
        poly: A list of (x, y).

    Returns:
        A tuple (polygon, width, length) with the polygon around (0, 0).
    """
    xs = [p[0] for p in poly]
    ys = [p[1] for p in poly]
    cx = (min(xs) + max(xs)) / 2
    cy = (min(ys) + max(ys)) / 2
    out = [[round(p[0] - cx, 2) + 0.0, round(p[1] - cy, 2) + 0.0]
           for p in poly]
    return out, round(max(xs) - min(xs), 2), round(max(ys) - min(ys), 2)


def rect_outline(width, length):
    """Make the clearance outline of a rectangle around (0, 0).

    Args:
        width: Size in x, mm.
        length: Size in y, mm.

    Returns:
        A counter-clockwise polygon of 4 points.
    """
    hx = round(width / 2 + CLEARANCE, 2)
    hy = round(length / 2 + CLEARANCE, 2)
    return [[-hx, -hy], [hx, -hy], [hx, hy], [-hx, hy]]


# --- STEP reading: vertex boxes and the assembly's transformations --------

def read_step(path):
    """Read the entities of a STEP file.

    Args:
        path: The file.

    Returns:
        A tuple (entities, scale): a dict from entity number to its text
        without spaces, and the factor from the file's unit to mm.
    """
    text = pathlib.Path(path).read_text(encoding="latin-1")
    ents = {}
    for m in re.finditer(r"#(\d+)\s*=\s*(.*?);", text, re.S):
        ents[int(m.group(1))] = re.sub(r"\s+", "", m.group(2))
    scale = 1.0
    if re.search(r"SI_UNIT\(\$,\.METRE\.\)", re.sub(r"\s+", "", text)):
        scale = 1000.0
    return ents, scale


def _vec(entity):
    """The numbers of a CARTESIAN_POINT or DIRECTION."""
    group = re.search(r"\(([^()]*)\)\)$", entity).group(1)
    return [float(v) for v in group.split(",")]


def _refs(text):
    return [int(v) for v in re.findall(r"#(\d+)", text)]


def solid_vertices(ents, solid, scale):
    """Collect the vertex points of a solid.

    Args:
        ents: Entities from read_step.
        solid: The entity number of a MANIFOLD_SOLID_BREP.
        scale: Factor to mm.

    Returns:
        A list of (x, y, z) in mm.
    """
    seen = set()
    stack = [solid]
    out = []
    while stack:
        n = stack.pop()
        if n in seen or n not in ents:
            continue
        seen.add(n)
        e = ents[n]
        if e.startswith("VERTEX_POINT"):
            x, y, z = _vec(ents[_refs(e)[0]])
            out.append((x * scale, y * scale, z * scale))
        elif e.startswith(("MANIFOLD_SOLID_BREP", "CLOSED_SHELL",
                           "ADVANCED_FACE", "FACE_OUTER_BOUND",
                           "FACE_BOUND", "EDGE_LOOP", "ORIENTED_EDGE",
                           "EDGE_CURVE")):
            stack += _refs(e)
    return out


def bbox3(points):
    """Return the box of a list of points.

    Args:
        points: A list of (x, y, z).

    Returns:
        A tuple (xmin, ymin, zmin, xmax, ymax, zmax).
    """
    low = tuple(min(p[k] for p in points) for k in range(3))
    high = tuple(max(p[k] for p in points) for k in range(3))
    return low + high


def solids_named(ents, name):
    """Find the MANIFOLD_SOLID_BREPs with a name.

    Args:
        ents: Entities from read_step.
        name: The solid's name.

    Returns:
        A list of entity numbers.
    """
    return [n for n, e in ents.items()
            if e.startswith(f"MANIFOLD_SOLID_BREP('{name}'")]


def _frame(ents, axis, scale):
    """Origin and rotation columns of an AXIS2_PLACEMENT_3D."""
    o, z, x = _refs(ents[axis])[:3]

    org = [v * scale for v in _vec(ents[o])]
    zz = _vec(ents[z])
    xx = _vec(ents[x])
    yy = [zz[1] * xx[2] - zz[2] * xx[1], zz[2] * xx[0] - zz[0] * xx[2],
          zz[0] * xx[1] - zz[1] * xx[0]]
    return org, xx, yy, zz


def _apply(frame_to, frame_from, p):
    """Map p from the from-frame's local system into the to-frame's."""
    org_f, xf, yf, zf = frame_from
    org_t, xt, yt, zt = frame_to
    q = [p[i] - org_f[i] for i in range(3)]
    loc = [sum(q[i] * a[i] for i in range(3)) for a in (xf, yf, zf)]
    return tuple(org_t[i] + loc[0] * xt[i] + loc[1] * yt[i] + loc[2] * zt[i]
                 for i in range(3))


def placed_box(ents, scale, name):
    """Return a solid's vertex box in the root assembly's frame.

    The box is that of the 8 corners of the solid's own vertex box, moved
    through the REPRESENTATION_RELATIONSHIP_WITH_TRANSFORMATION chain from
    the part's representation up to the root.

    Args:
        ents: Entities from read_step.
        scale: Factor to mm.
        name: The solid's name; its SHAPE_REPRESENTATION has the same name.

    Returns:
        A tuple (xmin, ymin, zmin, xmax, ymax, zmax).

    Raises:
        ValueError: The solid or its place is not in the file.
    """
    solids = solids_named(ents, name)
    reps = [n for n, e in ents.items()
            if e.startswith(f"SHAPE_REPRESENTATION('{name}'")]
    if len(solids) != 1 or len(reps) != 1:
        raise ValueError(f"{name}: not one solid and representation")
    pts = solid_vertices(ents, solids[0], scale)
    lo = [min(p[k] for p in pts) for k in range(3)]
    hi = [max(p[k] for p in pts) for k in range(3)]
    corners = [(x, y, z) for x in (lo[0], hi[0]) for y in (lo[1], hi[1])
               for z in (lo[2], hi[2])]
    links = {}
    for e in ents.values():
        if "REPRESENTATION_RELATIONSHIP_WITH_TRANSFORMATION" not in e:
            continue
        child, parent = _refs(e)[:2]
        links[child] = (parent, _refs(e)[2])
    rep = reps[0]
    while rep in links:
        parent, tr = links[rep]
        src, dst = _refs(ents[tr])[:2]
        f_src = _frame(ents, src, scale)
        f_dst = _frame(ents, dst, scale)
        corners = [_apply(f_dst, f_src, c) for c in corners]
        rep = parent
    return (min(c[0] for c in corners), min(c[1] for c in corners),
            min(c[2] for c in corners), max(c[0] for c in corners),
            max(c[1] for c in corners), max(c[2] for c in corners))


def file_box(path):
    """Return the vertex box of a STEP file, every solid together.

    Args:
        path: The STEP file.

    Returns:
        A tuple (xmin, ymin, zmin, xmax, ymax, zmax) in mm.
    """
    ents, scale = read_step(path)
    pts = []
    for n, e in ents.items():
        if e.startswith("MANIFOLD_SOLID_BREP"):
            pts += solid_vertices(ents, n, scale)
    return bbox3(pts)


def first_solid_box(path):
    """Return the vertex box of the first solid of a STEP file.

    Args:
        path: The STEP file.

    Returns:
        A tuple (xmin, ymin, zmin, xmax, ymax, zmax) in mm.
    """
    ents, scale = read_step(path)
    first = min(n for n, e in ents.items()
                if e.startswith("MANIFOLD_SOLID_BREP"))
    return bbox3(solid_vertices(ents, first, scale))


# --- elements -------------------------------------------------------------

def _src(rel):
    return str(pathlib.PurePosixPath(rel))


def build_stl_element(spec, models):
    """Build an element that comes from STL models.

    Args:
        spec: An entry of ELEMENTS.
        models: The models folder.

    Returns:
        A dict for the catalogue.
    """
    flip = spec.get("flip", False)
    tris_list = [orient(read_stl(models / f), flip) for f in spec["stl"]]
    ranges = [z_range(t) for t in tris_list]
    low = min(r[0] for r in ranges)
    high = max(r[1] for r in ranges)
    rects = []
    notes = []
    files = list(spec["stl"])
    if spec["id"] == "bench":
        ents, scale = read_step(models / "casing/rcbench_case.step")
        bx = placed_box(ents, scale, "base")
        # The case frame holds the XT60 housing; the half turn about x
        # changes the sign of y and z.
        ymin, ymax = -bx[4], -bx[1]
        rects.append((bx[0], ymin, bx[3], ymax))
        low = min(low, -bx[5])
        high = max(high, -bx[2])
        notes.append(
            "The outline is the union of the case body (STL) and the "
            "vertex box of the XT60 housing 'base' of rcbench_case.step, "
            "placed through the assembly.")
        notes.append(
            "The panel (panel_7b.step, 166.0 x 99.2mm) lies inside the "
            "body's footprint in the case; its place is not read, the "
            "outline is the case's.")
        panel = file_box(models / "pcb/panel_7b.step")
        body_w = max(max(t[0], t[3], t[6]) for t in tris_list[0]) - min(
            min(t[0], t[3], t[6]) for t in tris_list[0])
        body_l = max(max(t[1], t[4], t[7]) for t in tris_list[0]) - min(
            min(t[1], t[4], t[7]) for t in tris_list[0])
        if panel[3] - panel[0] > body_w or panel[4] - panel[1] > body_l:
            raise ValueError("the panel is larger than the case body")
    if "height_step" in spec:
        top = file_box(models / spec["height_step"])[5]
        high = max(high, top)
        files.append(spec["height_step"])
        notes.append(
            "The height includes the Dial seated in the base: the top of "
            "m5dial.step in the base's frame.")
    poly = outline_of(tris_list, rects)
    poly, width, length = centered(poly)
    return {
        "id": spec["id"],
        "name": {"en": spec["en"], "de": spec["de"]},
        "files": files + ([s for s in spec.get("step", [])
                           if s not in files]),
        "source": "stl",
        "height": round(high - low, 2),
        "size": [width, length],
        "notes": notes,
        "outline": poly,
    }


def build_box_element(spec, models):
    """Build an element from the vertex box of a STEP file.

    Args:
        spec: An entry of ELEMENTS with `box_step`.
        models: The models folder.

    Returns:
        A dict for the catalogue.
    """
    box = file_box(models / spec["box_step"])
    width = round(box[3] - box[0], 2)
    length = round(box[4] - box[1], 2)
    poly = rect_outline(width, length)
    return {
        "id": spec["id"],
        "name": {"en": spec["en"], "de": spec["de"]},
        "files": [spec["box_step"]],
        "source": "step-box",
        "height": round(box[5] - box[2], 2),
        "size": [round(width + 2 * CLEARANCE, 2),
                 round(length + 2 * CLEARANCE, 2)],
        "notes": [
            "No STL model exists: the outline is the rectangle of the "
            "vertex points of the STEP file, corners not rounded."],
        "outline": poly,
    }


def build_rsn9(spec, models):
    """Build the rsn9 servo node: the carrier under the display.

    Args:
        spec: The rsn9 entry of ELEMENTS.
        models: The models folder.

    Returns:
        A dict for the catalogue.

    Raises:
        ValueError: The display board is not 50.0 x 86.0mm.
    """
    path = models / "pcb/es3c28p.step"
    whole = file_box(path)
    board = first_solid_box(path)
    if (abs(board[3] - board[0] - 50.0) > 0.05
            or abs(board[4] - board[1] - 86.0) > 0.05):
        raise ValueError("es3c28p.step: first solid is not the 50 x 86 board")
    # From the glass (z 0) down to the board's back face; the parts on the
    # back reach whole[2].
    glass_to_back = round(-board[2], 2)
    height = round(RSN9_PCB + RSN9_STANDOFF + glass_to_back, 2)
    width, length = RSN9_CARRIER
    poly = rect_outline(width, length)
    return {
        "id": spec["id"],
        "name": {"en": spec["en"], "de": spec["de"]},
        "files": ["pcb/es3c28p.step"],
        "source": "assumed",
        "height": height,
        "size": [round(width + 2 * CLEARANCE, 2),
                 round(length + 2 * CLEARANCE, 2)],
        "notes": [
            "No case exists. Assumed: the carrier is 50.0 x 96.0mm with "
            "square corners and is 1.6mm thick, and the display board "
            "(50.0 x 86.0mm in es3c28p.step) stands on M3 standoffs "
            f"{RSN9_STANDOFF:.1f}mm long above it, inside the carrier's "
            "footprint. The standoff length is not in the repository.",
            f"Height: {RSN9_PCB} + {RSN9_STANDOFF} + {glass_to_back} "
            "(board's back face to the glass, from es3c28p.step).",
            f"The parts on the display's back reach {-whole[2]:.1f}mm "
            "behind the glass."],
        "outline": poly,
    }


def build(models=MODELS):
    """Build the whole catalogue.

    Args:
        models: The models folder.

    Returns:
        The catalogue as a dict.
    """
    items = []
    for spec in ELEMENTS:
        if "rsn9" in spec:
            items.append(build_rsn9(spec, models))
        elif "box_step" in spec:
            items.append(build_box_element(spec, models))
        else:
            items.append(build_stl_element(spec, models))
    return {
        "version": 1,
        "clearance": CLEARANCE,
        "elements": items,
    }


def render(cat):
    """Write the catalogue as text, one element to a line.

    Args:
        cat: The catalogue from build.

    Returns:
        The file's text.
    """
    def dump(value):
        return json.dumps(value, ensure_ascii=False, separators=(",", ":"))

    head = dump({k: v for k, v in cat.items() if k != "elements"})[:-1]
    lines = ",\n".join("  " + dump(e) for e in cat["elements"])
    return f'{head},"elements":[\n{lines}\n]}}\n'


def main(argv=None):
    """Run the tool.

    Args:
        argv: Arguments; the command line when None.

    Returns:
        The exit code.
    """
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("--check", action="store_true",
                    help="fail when the file differs from the models")
    ap.add_argument("--out", default=str(OUT))
    args = ap.parse_args(argv)
    text = render(build())
    out = pathlib.Path(args.out)
    if args.check:
        if not out.exists() or out.read_text(encoding="utf-8") != text:
            print(f"{out}: differs from the models; run "
                  "python3 tools/inlay_catalogue.py", file=sys.stderr)
            return 1
        print(f"{out}: matches the models")
        return 0
    out.write_text(text, encoding="utf-8")
    print(f"wrote {out}: {len(text)} bytes")
    return 0


if __name__ == "__main__":
    sys.exit(main())
