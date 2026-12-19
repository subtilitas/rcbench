"""inlay_catalogue.py: the raster, the outline rules and the checked file.

SPDX-License-Identifier: MIT
"""

import json
import math
import pathlib
import re
import struct

import inlay_catalogue as ic
import pytest


def write_stl(path, tris):
    """Write triangles as a binary STL file."""
    data = bytearray(80) + struct.pack("<I", len(tris))
    for t in tris:
        data += struct.pack("<12fH", 0, 0, 1, *t, 0)
    pathlib.Path(path).write_bytes(bytes(data))


def box_tris(x0, y0, x1, y1, z0, z1):
    """Twelve triangles of a box."""
    p = [(x0, y0), (x1, y0), (x1, y1), (x0, y1)]
    out = []
    for z in (z0, z1):
        out.append((*p[0], z, *p[1], z, *p[2], z))
        out.append((*p[0], z, *p[2], z, *p[3], z))
    for i in range(4):
        a, b = p[i], p[(i + 1) % 4]
        out.append((*a, z0, *b, z0, *b, z1))
        out.append((*a, z0, *b, z1, *a, z1))
    return out


def test_read_stl_round_trip(tmp_path):
    """A written box reads back as 12 triangles with its height."""
    tris = box_tris(0, 0, 4, 3, 0, 2)
    write_stl(tmp_path / "b.stl", tris)
    got = ic.read_stl(tmp_path / "b.stl")
    assert len(got) == 12
    assert ic.z_range(got) == (0, 2)


def test_read_stl_refuses_a_wrong_size(tmp_path):
    """A file whose size does not fit its triangle count is refused."""
    (tmp_path / "x.stl").write_bytes(bytes(80) + struct.pack("<I", 5))
    with pytest.raises(ValueError):
        ic.read_stl(tmp_path / "x.stl")


def test_orient_half_turn_about_x():
    """The half turn changes the sign of y and z."""
    t = [(1, 2, 3, 4, 5, 6, 7, 8, 9)]
    assert ic.orient(t, True) == [(1, -2, -3, 4, -5, -6, 7, -8, -9)]
    assert ic.orient(t, False) == t


def test_box_outline_is_the_box_grown_by_the_clearance():
    """A box grows by 0.5mm a side and its corners are rounded."""
    tris = box_tris(0, 0, 20, 10, 0, 5)
    poly = ic.outline_of([tris])
    out, w, length = ic.centered(poly)
    assert abs(w - 21.0) < 0.15
    assert abs(length - 11.0) < 0.15
    assert ic.area(out) > 0
    assert 4 <= len(out) <= 24


def test_a_disc_outline_has_the_discs_radius_and_few_points():
    """A disc grows to radius 10.5mm with a few dozen points."""
    n = 90
    pts = [(10 * math.cos(2 * math.pi * i / n),
            10 * math.sin(2 * math.pi * i / n)) for i in range(n)]
    tris = [(0, 0, 0, *pts[i], 0, *pts[(i + 1) % n], 0) for i in range(n)]
    out, w, _ = ic.centered(ic.outline_of([tris]))
    assert abs(w - 21.0) < 0.2
    assert 12 <= len(out) <= ic.MAX_POINTS
    radius = [math.hypot(*p) for p in out]
    assert max(radius) < 10.5 + 0.12
    assert min(radius) > 10.5 - 0.2


def test_the_outline_of_a_ring_has_no_hole():
    """The outline follows the outer boundary: the ring is filled."""
    outer = box_tris(0, 0, 30, 30, 0, 1)
    # Four boxes round an empty middle: the silhouette has a hole.
    ring = (box_tris(0, 0, 30, 5, 0, 1) + box_tris(0, 25, 30, 30, 0, 1)
            + box_tris(0, 5, 5, 25, 0, 1) + box_tris(25, 5, 30, 25, 0, 1))
    del outer
    out, _, _ = ic.centered(ic.outline_of([ring]))
    assert abs(ic.area(out) - 31 * 31) < 8


def test_two_shapes_are_one_union():
    """Two overlapping boxes give one outline of their union."""
    a = box_tris(0, 0, 10, 10, 0, 1)
    b = box_tris(5, 5, 20, 12, 0, 1)
    out, w, length = ic.centered(ic.outline_of([a, b]))
    assert abs(w - 21) < 0.15 and abs(length - 13) < 0.15
    assert 6 <= len(out) <= 24


def test_simplify_keeps_the_corners_of_a_staircase_line():
    """Douglas-Peucker drops a wobble and keeps the corners."""
    line = [(0, 0), (1, 0.01), (2, 0), (3, 0.02), (4, 0), (4, 4), (0, 4)]
    out = ic.simplify(line, 0.1)
    assert (4, 0) in out and (4, 4) in out and (0, 4) in out
    assert len(out) <= 5


def test_area_is_positive_counter_clockwise():
    """The sign of the area tells the winding."""
    assert ic.area([(0, 0), (1, 0), (1, 1), (0, 1)]) == 1
    assert ic.area([(0, 1), (1, 1), (1, 0), (0, 0)]) == -1


def test_rect_outline():
    """A rectangle grows by the clearance on every side."""
    assert ic.rect_outline(10, 4) == [[-5.5, -2.5], [5.5, -2.5],
                                      [5.5, 2.5], [-5.5, 2.5]]


STEP = """ISO-10303-21;
DATA;
#1 = CARTESIAN_POINT('',(0.,0.,0.));
#2 = CARTESIAN_POINT('',(2.,0.,0.));
#3 = CARTESIAN_POINT('',(2.,3.,0.));
#4 = CARTESIAN_POINT('',(2.,3.,5.));
#5 = VERTEX_POINT('',#1);
#6 = VERTEX_POINT('',#2);
#7 = VERTEX_POINT('',#3);
#8 = VERTEX_POINT('',#4);
#9 = EDGE_CURVE('',#5,#6,#1,.T.);
#10 = EDGE_CURVE('',#7,#8,#1,.T.);
#11 = ORIENTED_EDGE('',*,*,#9,.T.);
#12 = ORIENTED_EDGE('',*,*,#10,.T.);
#13 = EDGE_LOOP('',(#11,#12));
#14 = FACE_OUTER_BOUND('',#13,.T.);
#15 = ADVANCED_FACE('',(#14),#1,.T.);
#16 = CLOSED_SHELL('',(#15));
#17 = MANIFOLD_SOLID_BREP('part',#16);
ENDSEC;
"""


def test_vertex_box_of_a_solid(tmp_path):
    """The vertex box of a STEP solid is read from its vertex points."""
    f = tmp_path / "a.step"
    f.write_text(STEP)
    assert ic.file_box(f) == (0, 0, 0, 2, 3, 5)
    assert ic.first_solid_box(f) == (0, 0, 0, 2, 3, 5)


def test_the_committed_catalogue_is_well_formed():
    """Every element of the file has an outline, a height, names and files."""
    cat = json.loads(ic.OUT.read_text(encoding="utf-8"))
    assert cat["clearance"] == ic.CLEARANCE
    ids = [e["id"] for e in cat["elements"]]
    assert ids == [s["id"] for s in ic.ELEMENTS]
    for e in cat["elements"]:
        assert 4 <= len(e["outline"]) <= ic.MAX_POINTS
        assert ic.area(e["outline"]) > 0
        assert e["height"] > 0
        assert e["name"]["en"] and e["name"]["de"]
        for f in e["files"]:
            assert (ic.MODELS / f).exists(), f


def test_a_part_inside_the_outline_adds_its_height(tmp_path):
    """A part's z range joins the height; a part outside is refused."""
    f = tmp_path / "a.step"
    f.write_text(STEP)
    low, high, notes = ic.extra_z(tmp_path, ["a.step"], (-1, -1, 3, 4))
    assert (low, high) == (0, 5)
    assert len(notes) == 1
    with pytest.raises(ValueError):
        ic.extra_z(tmp_path, ["a.step"], (0, 0, 1, 1))


def test_every_element_names_what_it_includes():
    """The catalogue lists the parts of each element."""
    cat = json.loads(ic.OUT.read_text(encoding="utf-8"))
    for e in cat["elements"]:
        assert e["includes"], e["id"]


def test_the_bench_comes_from_the_assembly_with_the_estop():
    """The bench outline reaches the released E-stop head, 23.4mm out."""
    cat = json.loads(ic.OUT.read_text(encoding="utf-8"))
    bench = next(e for e in cat["elements"] if e["id"] == "bench")
    assert bench["files"][0] == "casing/rcbench_case_assembly.stl"
    assert bench["size"][1] > 128
    assert bench["height"] == 36.8


def test_a_point_outside_the_outline_is_found():
    """The containment check reports a part's vertex beyond the outline."""
    poly = [(-5, -5), (5, -5), (5, 5), (-5, 5)]
    assert ic.points_outside([(0, 0), (5.04, 0)], poly) == []
    far = ic.points_outside([(0, 0), (8, 0)], poly)
    assert len(far) == 1 and abs(far[0][1] - 3) < 1e-9


def test_an_outline_without_a_part_fails_the_containment_check():
    """Dropping a part from the union leaves its vertices outside."""
    case = box_tris(-10, -10, 10, 10, 0, 5)
    clip = box_tris(-30, -3, 30, 3, -5, 0)
    whole, _, _ = ic.centered(ic.outline_of([case, clip]))
    case_only, _, _ = ic.centered(ic.outline_of([case]))
    pts = [(t[k], t[k + 1]) for t in clip for k in (0, 3, 6)]
    assert ic.points_outside(pts, whole) == []
    assert ic.points_outside(pts, case_only) != []


def test_every_part_of_every_element_lies_inside_its_outline():
    """Every part's vertices, seen from above, lie in the outline.

    That is every vertex of every included part's top-down projection, in
    its element's outline (0.05mm tolerance), so no part is dropped
    silently.

    The rsn9 case model is private: its entry is checked only where
    RCBENCH_PRIVATE_MODELS names it.
    """
    cat = json.loads(ic.OUT.read_text(encoding="utf-8"))
    by_id = {e["id"]: e for e in cat["elements"]}
    checked = []
    for spec in ic.ELEMENTS:
        got = ic.element_parts(spec, source=ic.private_source())
        if got is None:
            continue
        parts, (cx, cy) = got
        poly = by_id[spec["id"]]["outline"]
        for name, pts in parts.items():
            moved = [(x - cx, y - cy) for x, y in pts]
            bad = ic.points_outside(moved, poly)
            worst = max((d for _, d in bad), default=0)
            assert not bad, (f"{spec['id']} {name}: {len(bad)} vertices "
                             f"outside, worst {worst:.2f}mm")
        checked.append(spec["id"])
    for must in ("angle185", "c6147", "ina228_xt90"):
        assert must in checked
    assert len(checked) >= len(ic.ELEMENTS) - 1


def test_the_rsn9_entry_holds_no_model_and_its_hash():
    """The committed rsn9 entry names no file and records the SHA-256."""
    cat = json.loads(ic.OUT.read_text(encoding="utf-8"))
    rsn9 = next(e for e in cat["elements"] if e["id"] == "rsn9")
    assert rsn9["files"] == []
    assert rsn9["source"] == "private-stl"
    assert any(re.search(r"SHA-256 [0-9a-f]{64}", n) for n in rsn9["notes"])
    assert rsn9["height"] == 30.0


def test_the_catalogue_check_keeps_rsn9_without_its_model(tmp_path):
    """Without the private model, build() keeps the committed entry."""
    cat = json.loads(ic.OUT.read_text(encoding="utf-8"))
    assert ic.build(source=None, committed=cat) == cat
    with pytest.raises(ValueError):
        ic.build(source=None, committed=None)
    assert ic.private_source({}) is None
    assert ic.private_source({ic.PRIVATE_ENV: str(tmp_path)}) is None
