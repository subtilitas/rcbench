"""hardware/carrier/gen_pad_maps.py: its labels of J1 and J2 are the panel's.

The script reads each row's GPIO from the nets of the board file; the panel has
its own table in shared/outputs/out_board_rbmod.c.  The pictures are not drawn
here, so matplotlib is replaced by an empty stand-in.

SPDX-License-Identifier: MIT
"""

import importlib.util
import pathlib
import re
import sys
import types
from unittest import mock

ROOT = pathlib.Path(__file__).resolve().parents[2]
CARRIER = ROOT / "hardware" / "carrier"


def pad_maps():
    """Loads the script without matplotlib.

    Returns:
        The module.
    """
    fake = {"matplotlib": mock.MagicMock()}
    for name in ("figure", "patches"):
        fake[f"matplotlib.{name}"] = mock.MagicMock(spec=types.ModuleType)
        for cls in ("Figure", "Circle", "Polygon", "Rectangle"):
            setattr(fake[f"matplotlib.{name}"], cls, object)
    spec = importlib.util.spec_from_file_location(
        "gen_pad_maps", CARRIER / "gen_pad_maps.py")
    module = importlib.util.module_from_spec(spec)
    with mock.patch.dict(sys.modules, fake):
        spec.loader.exec_module(module)
    return module


def panel(conn):
    """The GPIOs of a connector's positions 1 to 4 in the panel's table, V2.

    Args:
        conn: "J1" or "J2".

    Returns:
        The four numbers.
    """
    text = (ROOT / "shared/outputs/out_board_rbmod.c").read_text("utf-8")
    found = re.search(
        r"k_conns\[\] = \{\s*RBMOD_J1\(([^)]*)\)" if conn == "J1"
        else r"define RBMOD_J2\b.*?\{ (\d+u[^}]*) \}", text, re.S)
    return [int(n) for n in re.findall(r"(\d+)u", found[1])]


def test_the_pictures_name_the_rows_as_the_panel_does():
    """Position n has the panel's GPIO, and the square pad is position 4."""
    maps = pad_maps()
    board = maps.Board(CARRIER / "kicad" / "rbmod.kicad_pcb")
    for conn in maps.PORTS:
        rows = board.rows(conn)
        assert [n for _, n, _ in rows] == [1, 2, 3, 4]
        assert [gpio for _, _, gpio in rows] == panel(conn)
        assert [p["shape"] == "rect" for p, _, _ in rows] == [
            False, False, False, True]
