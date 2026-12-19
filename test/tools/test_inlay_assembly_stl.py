"""inlay_assembly_stl.py: the STL writer and the silhouette, without OCP.

SPDX-License-Identifier: MIT
"""

import struct

import inlay_assembly_stl as ia
import inlay_catalogue as ic

TRIS = [(0, 0, 0, 10, 0, 0, 10, 5, 3), (0, 0, 0, 10, 5, 3, 0, 5, 3)]


def test_the_stl_has_one_record_per_triangle():
    """80 header bytes, a count and 50 bytes a triangle."""
    data = ia.stl_bytes(TRIS, b"test")
    assert len(data) == 84 + 50 * 2
    assert struct.unpack_from("<I", data, 80)[0] == 2


def test_the_written_file_reads_back(tmp_path):
    """The catalogue's reader takes the file and finds the same box."""
    f = tmp_path / "a.stl"
    f.write_bytes(ia.stl_bytes(TRIS, b"test"))
    back = ic.read_stl(f)
    assert ia.tris_box(back) == (0, 0, 0, 10, 5, 3)


def test_the_silhouette_of_a_rectangle_is_its_area():
    """Two triangles of 10 x 5mm cover 50mm2 within a raster cell's edge."""
    area = ia.silhouette_area(TRIS)
    assert abs(area - 50) < 1.5
