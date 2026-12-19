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
- An element with no STL and no assembly (a box element, `box_step`): a
  rectangle from the vertex points of the model's STEP file, grown by the
  clearance.  No element uses it now.
- The bench and the INA228 XT90 case have no STL as a whole:
  tools/inlay_assembly_stl.py tessellates rcbench_case.step and adds the M16
  emergency stop in its released position (casing/rcbench_estop_in_place.stl)
  into casing/rcbench_case_assembly.stl, and ina228_xt90_case.step with its
  module into casing/ina228_xt90_case_assembly.stl, which this tool reads.
- The rsn9 servo node: its case is not in this repository.  The outline
  and height come from a private STL (the case with the board inside)
  that the environment variable RCBENCH_PRIVATE_MODELS names a folder of.
  Only the outline polygon, the height and the file's SHA-256 enter
  catalogue.json.  Without the file, `--check` keeps the committed entry
  and says so; with it, `--check` rebuilds the entry and compares it.
- A part that lies inside the device's outline (a board in its case) adds
  only its height: its STEP file's vertex box must lie inside the outline's
  box, in the same frame as the STL files.

An element lies with its bottom face down.  `flip` turns an element that the
model holds upside down by 180 degrees about the x axis.  The outline is
centered on its bounding box; the height is the extent of the listed models
in the direction the element stands up.

SPDX-License-Identifier: MIT
"""

import argparse
import hashlib
import json
import math
import os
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
PRIVATE_ENV = "RCBENCH_PRIVATE_MODELS"
RSN9_SOURCE = "rsn9_case_with_board.stl"

ELEMENTS = [
    {
        "id": "bench",
        "en": "Bench with panel",
        "de": "Bench mit Panel",
        "stl": ["casing/rcbench_case_assembly.stl"],
        "step": ["casing/rcbench_case.step", "parts/estop_m16_assembly.step",
                 "pcb/panel_7b.step"],
        "flip": True,
        # The head, lifted 5.0mm off its pressed position, leaves a gap in
        # the top view between it and the shaft; the rectangle is the
        # head's swept width (24.9mm) from the case to the head's far end,
        # in the element's frame, so that the pocket is one region.
        "rects": [(9.056, 10.0, 33.956, 31.46)],
        "includes": [
            "case body with the scanner mount",
            "XT60 housing and its 2 contacts",
            "M16 emergency stop: button, nut and shim, standing out of the "
            "end wall",
            "panel (inside the case, glass flush with the rim)",
        ],
    },
    {
        "id": "power_node",
        "en": "Power node, INA228 case",
        "de": "Power-Node, INA228-Gehäuse",
        "stl": ["casing/ina228_node_plate.stl", "casing/ina228_node_frame.stl",
                "casing/ina228_node_bezel.stl"],
        "extra_height": ["pcb/ina228_node_layout.step"],
        "includes": ["bottom plate, frame and display bezel",
                     "INA228 module, buck converter and display board lie "
                     "inside"],
    },
    {
        "id": "ina228_xt90",
        "en": "INA228 XT90 module case",
        "de": "INA228-XT90-Modulgehäuse",
        "stl": ["casing/ina228_xt90_case_assembly.stl"],
        "step": ["casing/ina228_xt90_case.step", "pcb/ina228_xt90.step"],
        "includes": ["printed shell with 4 standoffs and 4 M3 screws, "
                     "rounded walls",
                     "INA228 module with its 2 XT90 connectors, standing "
                     "above the shell"],
    },
    {
        "id": "angle185",
        "en": "Angle node, 1.85in",
        "de": "Angle-Node, 1,85in",
        "stl": ["casing/lcd185_case.stl", "casing/lcd185_clip.stl"],
        "extra_height": ["pcb/esp32_s3_lcd_185.step"],
        "includes": ["case with its flexures", "clip under the case",
                     "1.85in touch display board lies inside, glass "
                     "flush with the rim"],
    },
    {
        "id": "c6147",
        "en": "C6-1.47 node",
        "de": "C6-1.47-Node",
        "stl": ["casing/c6lcd147_case.stl", "casing/c6lcd147_clip.stl"],
        "extra_height": ["pcb/esp32_c6_lcd_147.step"],
        "includes": ["case", "clip under the case",
                     "ESP32-C6 touch display board lies inside, its top "
                     "0.4mm over the case's rim in the models"],
    },
    {
        "id": "display_node",
        "en": "Display node box",
        "de": "Display-Node-Box",
        "stl": ["casing/display_node_box.stl", "casing/display_node_lid.stl"],
        "includes": ["box and lid (the display board lies inside)"],
    },
    {
        "id": "display_node_xt60",
        "en": "Display node box with XT60 seat",
        "de": "Display-Node-Box mit XT60-Sitz",
        "stl": ["casing/display_node_xt60_box.stl",
                "casing/display_node_xt60_lid.stl"],
        "includes": ["box with the XT60 seat and lid (the display board "
                     "lies inside)"],
    },
    {
        "id": "balance_node",
        "en": "Balance node box",
        "de": "Balance-Node-Box",
        "stl": ["casing/balance_node_case.stl",
                "casing/balance_node_lid.stl"],
        "includes": ["box and lid (board and cell lie inside)"],
    },
    {
        "id": "balance_sensor",
        "en": "Balance sensor case",
        "de": "Balance-Sensor-Gehäuse",
        "stl": ["casing/balance_sensor_case.stl",
                "casing/balance_sensor_lid.stl"],
        "includes": ["case with its 2 screw wings and lid (the sensor "
                     "lies inside)"],
    },
    {
        "id": "rsn9",
        "en": "rsn9 servo node with display",
        "de": "rsn9-Servo-Node mit Display",
        "rsn9": True,
        "includes": ["case (bezel, frame and back) with the rsn9 board and "
                     "the ES3C28P display inside; the servo connectors lie "
                     "under the display"],
    },
    {
        "id": "dial",
        "en": "M5Stack Dial in its hand-held base",
        "de": "M5Stack Dial in der Handhalterung",
        "stl": ["casing/dial_base_bottom.stl", "casing/dial_base_top.stl"],
        "extra_height": ["parts/m5dial.step", "parts/m5dial_nut.step"],
        "includes": ["base, bottom and top part",
                     "M5Stack Dial with its ring nut, standing above the "
                     "base"],
    },
    {
        "id": "knob",
        "en": "Rotary knob (Dial base bottom, knob case, rotor)",
        "de": "Drehknopf (Dial-Basis unten, Knopf-Gehäuse, Rotor)",
        "stl": ["casing/dial_base_bottom.stl", "casing/knob_case.stl",
                "casing/knob_rotor.stl", "casing/knob_bezel.stl"],
        "includes": ["base bottom part, knob case, rotor and bezel (carrier, "
                     "display, bearings and AS5600 lie inside)"],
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

def extra_z(models, files, xy):
    """Take the height of parts that lie inside a device's outline.

    Args:
        models: The models folder.
        files: STEP files in the frame of the device's STL files.
        xy: The outline's box (xmin, ymin, xmax, ymax) before the clearance.

    Returns:
        A tuple (low, high, notes): the z range of the parts and the
        notes naming each.

    Raises:
        ValueError: A part's box does not lie inside `xy`.
    """
    low, high, notes = math.inf, -math.inf, []
    for f in files:
        box = file_box(models / f)
        if (box[0] < xy[0] - 0.05 or box[1] < xy[1] - 0.05
                or box[3] > xy[2] + 0.05 or box[4] > xy[3] + 0.05):
            raise ValueError(f"{f} is not inside the outline: {box}")
        low, high = min(low, box[2]), max(high, box[5])
        notes.append(f"{f} (z {box[2]:.2f} to {box[5]:.2f}mm) lies inside "
                     "the outline and adds its height.")
    return low, high, notes


def inside_poly(p, poly):
    """Tell whether a point lies inside a polygon (even-odd rule).

    Args:
        p: A point (x, y).
        poly: A list of (x, y).

    Returns:
        True when the point is inside; a point on the boundary may be
        either.
    """
    odd = False
    for i, a in enumerate(poly):
        b = poly[i - 1]
        if (a[1] > p[1]) != (b[1] > p[1]) and p[0] < (
                (b[0] - a[0]) * (p[1] - a[1]) / (b[1] - a[1]) + a[0]):
            odd = not odd
    return odd


def points_outside(points, poly, tol=0.05):
    """List the points that lie outside a polygon by more than `tol`.

    Args:
        points: Points (x, y).
        poly: A list of (x, y).
        tol: The distance in mm a point may lie outside.

    Returns:
        The points farther than `tol` outside, each with its distance.
    """
    out = []
    for p in points:
        if inside_poly(p, poly):
            continue
        d = min(_seg_dist(p, poly[i - 1], poly[i]) for i in range(len(poly)))
        if d > tol:
            out.append((p, d))
    return out


def element_parts(spec, models=MODELS, source=None):
    """List the top-down vertices of every part an element includes.

    Args:
        spec: An entry of ELEMENTS.
        models: The models folder.
        source: The private rsn9 model, for the rsn9 entry.

    Returns:
        A tuple (parts, center): `parts` maps a file name to its distinct
        vertices (x, y) rounded to 0.05mm, in the frame of the element's
        outline before it is centered; `center` is the shift that centers
        the outline.  Parts of other frames (the bench's STEP files, which
        are not flipped) are left out.  None when the element has no
        source here.
    """
    if "rsn9" in spec:
        if source is None:
            return None
        named = {RSN9_SOURCE: [orient(read_stl(source), False)]}
        sets = {RSN9_SOURCE: named[RSN9_SOURCE][0]}
        files = list(sets)
    elif "stl" in spec:
        sets = {f: orient(read_stl(models / f), spec.get("flip", False))
                for f in spec["stl"]}
        files = list(sets)
    else:
        return None
    raw = outline_of(list(sets.values()), spec.get("rects", []))
    xs = [p[0] for p in raw]
    ys = [p[1] for p in raw]
    center = ((min(xs) + max(xs)) / 2, (min(ys) + max(ys)) / 2)
    parts = {}
    for f in files:
        pts = {(round(t[k] * 20) / 20, round(t[k + 1] * 20) / 20)
               for t in sets[f] for k in (0, 3, 6)}
        parts[f] = sorted(pts)
    steps = list(spec.get("extra_height", []))
    if not spec.get("flip", False):
        steps += spec.get("step", [])
    for f in steps:
        ents, scale = read_step(models / f)
        pts = set()
        for n, e in ents.items():
            if e.startswith("MANIFOLD_SOLID_BREP"):
                for v in solid_vertices(ents, n, scale):
                    pts.add((round(v[0] * 20) / 20, round(v[1] * 20) / 20))
        parts[f] = sorted(pts)
    return parts, center


def build_stl_element(spec, models):
    """Build an element that comes from STL models.

    Args:
        spec: An entry of ELEMENTS.
        models: The models folder.

    Returns:
        A dict for the catalogue.

    Raises:
        ValueError: The panel is larger than the case body.
    """
    flip = spec.get("flip", False)
    tris_list = [orient(read_stl(models / f), flip) for f in spec["stl"]]
    ranges = [z_range(t) for t in tris_list]
    low = min(r[0] for r in ranges)
    high = max(r[1] for r in ranges)
    notes = []
    files = list(spec["stl"])
    xs = [t[k] for tris in tris_list for t in tris for k in (0, 3, 6)]
    ys = [t[k] for tris in tris_list for t in tris for k in (1, 4, 7)]
    if spec["id"] == "bench":
        notes.append(
            "The outline and height are those of rcbench_case.step with the "
            "M16 emergency stop in its released position "
            "(casing/rcbench_estop_in_place.stl, as placed in the owner's "
            "full assembly), tessellated by tools/inlay_assembly_stl.py. "
            "The head stands 23.4mm out of the end wall, 5.0mm above the "
            "pressed position that parts/estop_m16_button.step shows. In "
            "the top view the lifted head is separate from the shaft; the "
            "outline joins them over the head's width of 24.9mm, the "
            "range the head moves in.")
        ents, scale = read_step(models / "casing/rcbench_case.step")
        body = solids_named(ents, "case_front")
        pts = solid_vertices(ents, body[0], scale)
        body_w = max(p[0] for p in pts) - min(p[0] for p in pts)
        body_l = max(p[1] for p in pts) - min(p[1] for p in pts)
        panel = file_box(models / "pcb/panel_7b.step")
        if panel[3] - panel[0] > body_w or panel[4] - panel[1] > body_l:
            raise ValueError("the panel is larger than the case body")
        notes.append(
            "The panel (panel_7b.step, 166.0 x 99.2mm) is smaller than the "
            "case body and lies inside it, glass flush with the rim; its "
            "place is not read and it adds no outline.")
    if spec["id"] == "ina228_xt90":
        notes.append(
            "The outline and height are those of ina228_xt90_case.step (17 "
            "solids, rounded walls) with the module pcb/ina228_xt90.step "
            "and its XT90 connectors, tessellated by "
            "tools/inlay_assembly_stl.py.")
    if "extra_height" in spec:
        lo, hi, more = extra_z(models, spec["extra_height"],
                               (min(xs), min(ys), max(xs), max(ys)))
        low, high = min(low, lo), max(high, hi)
        files += spec["extra_height"]
        notes += more
    rects = spec.get("rects", [])
    poly = outline_of(tris_list, rects)
    poly, width, length = centered(poly)
    return {
        "id": spec["id"],
        "name": {"en": spec["en"], "de": spec["de"]},
        "files": files + [s for s in spec.get("step", []) if s not in files]
        + (["casing/rcbench_estop_in_place.stl"]
           if spec["id"] == "bench" else []),
        "includes": spec["includes"],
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
    low, high = box[2], box[5]
    files = [spec["box_step"]]
    notes = ["No STL model exists: the outline is the rectangle of the "
             "vertex points of the STEP file, corners not rounded."]
    if "extra_height" in spec:
        lo, hi, more = extra_z(models, spec["extra_height"],
                               box[:2] + box[3:5])
        low, high = min(low, lo), max(high, hi)
        files += spec["extra_height"]
        notes += more
    return {
        "id": spec["id"],
        "name": {"en": spec["en"], "de": spec["de"]},
        "files": files,
        "includes": spec["includes"],
        "source": "step-box",
        "height": round(high - low, 2),
        "size": [round(width + 2 * CLEARANCE, 2),
                 round(length + 2 * CLEARANCE, 2)],
        "notes": notes,
        "outline": poly,
    }


def private_source(env=None):
    """Find the private rsn9 case model.

    Args:
        env: The environment; os.environ when None.

    Returns:
        The file's path, or None when the variable is unset or the file
        is not in the folder.
    """
    folder = (os.environ if env is None else env).get(PRIVATE_ENV)
    if not folder:
        return None
    path = pathlib.Path(folder) / RSN9_SOURCE
    return path if path.is_file() else None


def build_rsn9(spec, source):
    """Build the rsn9 servo node from its case model.

    Args:
        spec: The rsn9 entry of ELEMENTS.
        source: The case model's STL file (the case with the board inside).

    Returns:
        A dict for the catalogue.  The model is not in the repository: the
        entry holds the outline, the height and the file's SHA-256.
    """
    data = pathlib.Path(source).read_bytes()
    tris = read_stl(source)
    low, high = z_range(tris)
    poly, width, length = centered(outline_of([tris]))
    return {
        "id": spec["id"],
        "name": {"en": spec["en"], "de": spec["de"]},
        "files": [],
        "includes": spec["includes"],
        "source": "private-stl",
        "height": round(high - low, 2),
        "size": [width, length],
        "notes": [
            "The outline and height come from the rsn9 case model, which is "
            "not in this repository. Only the outline polygon (the "
            "silhouette grown by the clearance), the height and the "
            "model file's SHA-256 are kept here.",
            f"Model file {RSN9_SOURCE}: {len(tris)} triangles, z "
            f"{low + 0.0:.2f} to {high:.2f}mm, SHA-256 "
            f"{hashlib.sha256(data).hexdigest()}."],
        "outline": poly,
    }


def build(models=MODELS, source=None, committed=None):
    """Build the catalogue.

    Args:
        models: The models folder.
        source: The private rsn9 model's path, or None.
        committed: The committed catalogue as a dict; its rsn9 entry is
            kept when `source` is None.

    Returns:
        The catalogue as a dict.

    Raises:
        ValueError: No private model and no committed rsn9 entry.
    """
    items = []
    for spec in ELEMENTS:
        if "rsn9" in spec:
            if source is not None:
                items.append(build_rsn9(spec, source))
                continue
            old = [e for e in (committed or {}).get("elements", [])
                   if e["id"] == spec["id"]]
            if not old:
                raise ValueError(f"the rsn9 entry needs {RSN9_SOURCE} in "
                                 f"the folder {PRIVATE_ENV} names")
            items.append(old[0])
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
    out = pathlib.Path(args.out)
    committed = None
    if out.exists():
        committed = json.loads(out.read_text(encoding="utf-8"))
    source = private_source()
    if source is None:
        print(f"{PRIVATE_ENV} names no {RSN9_SOURCE}: the rsn9 entry is "
              "kept as committed")
    text = render(build(source=source, committed=committed))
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
