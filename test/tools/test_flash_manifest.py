"""flash_manifest.py: the web flasher's fw/ folder from downloaded releases.

The cases build a fake release folder: the ZIP archives and merged images
a release publishes, its SHA256SUMS and the IOmcu partition table, with
synthetic image bytes.

SPDX-License-Identifier: MIT
"""

import hashlib
import json
import pathlib
import re
import struct
import subprocess
import sys
import zipfile

import pytest

import flash_manifest as fm

TOOL = fm.__file__
ABS = 0xE48BFF57
ARM_S = 0xE48BFF59

PARTITIONS = {
    "partitions": [
        {"name": "A", "id": 0, "start": "8K", "size": "2036K",
         "families": ["rp2350-arm-s"]},
        {"name": "B", "id": 1, "start": "2044K", "size": "2036K",
         "families": ["rp2350-arm-s"], "link": ["a", 0]},
        {"name": "store", "id": 2, "start": "4080K", "size": "8K",
         "families": ["data"]},
    ],
}


def esp_image(chip_id, offset=0, app=False, size=8192):
    """An ESP-IDF image with its header at `offset`."""
    data = bytearray(b"\xff" * offset + bytes(i & 0xFF for i in range(size)))
    data[offset] = 0xE9
    struct.pack_into("<H", data, offset + 12, chip_id)
    struct.pack_into("<I", data, offset + 32,
                     0xABCD5432 if app else 0x50000000)
    return bytes(data)


def uf2(addr, count, family=ABS, e10=True):
    """A UF2 file of `count` pages from `addr`, the E10 block first."""
    blocks = []
    if e10:
        blocks.append(block(0x10FFFF00, 0, 2, ABS, 0xA000))
    for i in range(count):
        blocks.append(block(addr + i * 256, i, count, family, 0x2000))
    return b"".join(blocks)


def block(addr, no, count, family, flags):
    """One 512-byte UF2 block."""
    head = struct.pack("<8I", 0x0A324655, 0x9E5D5157, flags, addr, 256, no,
                       count, family)
    return head + bytes(476) + struct.pack("<I", 0x0AB16F30)


S3_BOARDS = ("dial-k518", "node-srv", "node-ws185")

ROOT = pathlib.Path(fm.__file__).resolve().parent.parent
RSN9_PARTITIONS = json.loads(
    (ROOT / "firmware/iomcu/partitions-rsn9.json").read_text())


def write_release(root, tag, *, panel=True, dial=True, sums=True,
                  dial_chip=9, panel_member="rcbench-panel-merged.bin",
                  s3=False, s3_chip=9, s3_app=False, rsn9=False,
                  rsn9_table=None, rsn9_install=None, rsn9_console=False):
    """Write the assets of one release into root/<tag>/.

    `s3` adds the merged images of the K518, the servo node and the 1.85
    round node, each with a signature beside it.  `rsn9` adds the rsn9
    carrier's archive and its partition table (`rsn9_table`, the 2MB
    table of the tree by default); `rsn9_install` replaces its install
    image.  `rsn9_console` adds the rsn9 console image's archive.
    """
    folder = root / tag
    folder.mkdir(parents=True)
    ver = tag[1:]
    assets = {}
    if panel:
        with zipfile.ZipFile(folder / f"rcbench-panel-p4-{tag}.zip",
                             "w") as z:
            z.writestr(panel_member, esp_image(18, offset=0x2000))
            z.writestr("rcbench-panel.bin", esp_image(18, app=True))
        assets[f"rcbench-panel-p4-{tag}.zip"] = None
    for board in ("iomcu", "iomcu-rbmod"):
        with zipfile.ZipFile(folder / f"rcbench-{board}-{tag}.zip", "w") as z:
            z.writestr(f"rcbench-{board}-install.uf2",
                       uf2(0x10000000, 1) + uf2(0x10002000, 8, e10=False))
            z.writestr(f"rcbench-{board}.uf2", uf2(0x10000000, 8, ARM_S))
        assets[f"rcbench-{board}-{tag}.zip"] = None
    if rsn9:
        with zipfile.ZipFile(folder / f"rcbench-iomcu-rsn9-{tag}.zip",
                             "w") as z:
            z.writestr("rcbench-iomcu-rsn9-install.uf2", rsn9_install or (
                uf2(0x10000000, 1) + uf2(0x10002000, 8, e10=False)))
            z.writestr("rcbench-iomcu-rsn9.uf2", uf2(0x10000000, 8, ARM_S))
        (folder / "iomcu-rsn9-partitions.json").write_text(
            json.dumps(rsn9_table or RSN9_PARTITIONS))
    if rsn9_console:
        with zipfile.ZipFile(
                folder / f"rcbench-iomcu-rsn9-console-{tag}.zip", "w") as z:
            z.writestr("rcbench-iomcu-rsn9-console-install.uf2",
                       uf2(0x10000000, 1) + uf2(0x10002000, 4, e10=False))
            z.writestr("rcbench-iomcu-rsn9-console.uf2",
                       uf2(0x10000000, 4, ARM_S))
    if dial:
        (folder / f"rcbench-dial-merged-{ver}.bin").write_bytes(
            esp_image(dial_chip))
        (folder / f"rcbench-dial-{ver}.bin").write_bytes(
            esp_image(9, app=True))
    if s3:
        for name in ("dial-k518", "node-srv", "node-ws185"):
            image = folder / f"rcbench-{name}-merged-{ver}.bin"
            image.write_bytes(esp_image(s3_chip, app=s3_app))
            (folder / (image.name + ".sig")).write_bytes(name.encode())
    (folder / f"rcbench-node-pwr-merged-{ver}.bin").write_bytes(
        esp_image(13))
    (folder / "rcbench-c6-merged-2.13.0.bin").write_bytes(esp_image(13))
    (folder / "iomcu-partitions.json").write_text(json.dumps(PARTITIONS))
    if sums:
        lines = []
        for p in sorted(folder.iterdir()):
            if p.suffix in (".zip", ".bin"):
                digest = hashlib.sha256(p.read_bytes()).hexdigest()
                lines.append(f"{digest}  ./{p.name}")
        (folder / "SHA256SUMS").write_text("\n".join(lines) + "\n")
    return folder


def listing(*tags, drafts=()):
    """A `gh release list` answer."""
    out = [{"tagName": t, "isDraft": False, "isPrerelease": False,
            "publishedAt": "2026-11-18T21:49:31Z"} for t in tags]
    out += [{"tagName": t, "isDraft": True, "isPrerelease": False,
             "publishedAt": ""} for t in drafts]
    return out


def test_select_keeps_the_newest_by_version_and_the_newest_stable():
    """The newest N by version, drafts out, plus the newest stable one."""
    tags = [f"v0.23.{i}" for i in range(12)] + ["v0.22.1", "v0.22.0",
                                                 "nightly"]
    picked = [r["tagName"] for r in fm.select(
        listing(*tags, drafts=["v0.23.99"]), keep=3)]
    assert picked == ["v0.23.11", "v0.23.10", "v0.23.9", "v0.22.1"]
    picked = [r["tagName"] for r in fm.select(
        listing("v0.24.0", "v0.23.5"), keep=6)]
    assert picked == ["v0.24.0", "v0.23.5"]


def test_select_orders_an_rc_below_its_release_and_calls_it_testing():
    """rc2 above rc1, the final above both; an rc is never the stable one."""
    picked = [r["tagName"] for r in fm.select(
        listing("v0.24.0-rc1", "v0.24.0", "v0.24.0-rc2", "v0.23.18"),
        keep=6)]
    assert picked == ["v0.24.0", "v0.24.0-rc2", "v0.24.0-rc1", "v0.23.18"]
    assert fm.kind("v0.24.0-rc1") == "testing"
    assert fm.kind("v0.24.0") == "stable"
    # Without a stable release among the newest, the newest stable one is
    # added; an rc of an even minor number does not count as one.
    picked = [r["tagName"] for r in fm.select(
        listing("v0.24.0-rc2", "v0.24.0-rc1", "v0.22.4"), keep=2)]
    assert picked == ["v0.24.0-rc2", "v0.24.0-rc1", "v0.22.4"]


def test_build_writes_manifest_images_and_index(tmp_path):
    """Each image with board, chip, size, SHA-256 and offset; the index."""
    rel = tmp_path / "rel"
    write_release(rel, "v0.23.15")
    write_release(rel, "v0.22.1", panel=False, dial=False)
    out = tmp_path / "fw"
    fm.build(rel, listing("v0.22.1", "v0.23.15"), out)
    index = json.loads((out / "index.json").read_text())
    assert [r["tag"] for r in index["releases"]] == ["v0.23.15", "v0.22.1"]
    assert [r["kind"] for r in index["releases"]] == ["testing", "stable"]
    assert index["keep"] == 6
    m = json.loads((out / "v0.23.15" / "manifest.json").read_text())
    assert m["format"] == 1 and m["tag"] == "v0.23.15"
    boards = {i["board"]: i for i in m["images"]}
    assert list(boards) == ["panel", "iomcu", "iomcu-rbmod", "dial",
                            "node-pwr", "c6"]
    panel = boards["panel"]
    assert panel["file"] == "rcbench-panel-p4-merged-v0.23.15.bin"
    assert panel["chip"] == "esp32p4" and panel["offset"] == 0
    data = (out / "v0.23.15" / panel["file"]).read_bytes()
    assert panel["size"] == len(data)
    assert panel["sha256"] == hashlib.sha256(data).hexdigest()
    assert boards["dial"]["chip"] == "esp32s3"
    assert boards["node-pwr"]["chip"] == "esp32c6"
    iomcu = boards["iomcu"]
    assert iomcu["format"] == "uf2"
    assert iomcu["file"] == "rcbench-iomcu-install-v0.23.15.uf2"
    assert iomcu["erase"] == [{"offset": 2044 * 1024, "size": 2036 * 1024}]
    old = json.loads((out / "v0.22.1" / "manifest.json").read_text())
    assert [i["board"] for i in old["images"]] == [
        "iomcu", "iomcu-rbmod", "node-pwr", "c6"]
    assert sorted(p.name for p in (out / "v0.23.15").iterdir()) == sorted(
        [i["file"] for i in m["images"]] + ["manifest.json"])


def test_signatures_are_copied_beside_their_images(tmp_path):
    """A signature in the ZIP file or beside the asset goes with the image."""
    rel = tmp_path / "rel"
    folder = write_release(rel, "v0.24.0")
    zpath = folder / "rcbench-panel-p4-v0.24.0.zip"
    with zipfile.ZipFile(zpath, "a") as z:
        z.writestr("rcbench-panel-merged.bin.sig", b"panel-sig")
    sums = (folder / "SHA256SUMS").read_text().splitlines()
    digest = hashlib.sha256(zpath.read_bytes()).hexdigest()
    (folder / "SHA256SUMS").write_text("\n".join(
        f"{digest}  ./{zpath.name}" if zpath.name in line else line
        for line in sums) + "\n")
    (folder / "rcbench-dial-merged-0.24.0.bin.sig").write_bytes(b"dial-sig")
    out = tmp_path / "fw"
    fm.build(rel, listing("v0.24.0"), out)
    dest = out / "v0.24.0"
    assert (dest / "rcbench-panel-p4-merged-v0.24.0.bin.sig").read_bytes() \
        == b"panel-sig"
    assert (dest / "rcbench-dial-merged-0.24.0.bin.sig").read_bytes() \
        == b"dial-sig"
    # An image without a signature has none beside it.
    assert not (dest / "rcbench-iomcu-install-v0.24.0.uf2.sig").exists()
    assert not (dest / "rcbench-c6-merged-2.13.0.bin.sig").exists()


def test_the_k518_the_servo_node_and_the_round_node_are_rows_of_the_page(
        tmp_path):
    """Each S3 image of a release gets a row, its signature and no clash."""
    rel = tmp_path / "rel"
    write_release(rel, "v0.24.0", s3=True)
    out = tmp_path / "fw"
    fm.build(rel, listing("v0.24.0"), out)
    m = json.loads((out / "v0.24.0" / "manifest.json").read_text())
    boards = {i["board"]: i for i in m["images"]}
    assert list(boards) == ["panel", "iomcu", "iomcu-rbmod", "node-srv",
                            "node-ws185", "dial", "dial-k518", "node-pwr",
                            "c6"]
    for board in S3_BOARDS:
        row = boards[board]
        assert row["chip"] == "esp32s3" and row["offset"] == 0
        assert row["format"] == "bin"
        assert row["file"] == f"rcbench-{board}-merged-0.24.0.bin"
        data = (out / "v0.24.0" / row["file"]).read_bytes()
        assert row["size"] == len(data)
        assert row["sha256"] == hashlib.sha256(data).hexdigest()
        sig = out / "v0.24.0" / (row["file"] + ".sig")
        assert sig.read_bytes() == board.encode()
    assert boards["dial"]["file"] == "rcbench-dial-merged-0.24.0.bin"


@pytest.mark.parametrize("board", S3_BOARDS)
def test_a_release_without_the_s3_image_leaves_its_row_out(tmp_path, board):
    """The rows are optional: an older release lists the boards it has."""
    rel = tmp_path / "rel"
    folder = write_release(rel, "v0.24.0", s3=True)
    (folder / f"rcbench-{board}-merged-0.24.0.bin").unlink()
    (folder / "SHA256SUMS").unlink()
    fm.build(rel, listing("v0.24.0"), tmp_path / "fw")
    m = json.loads((tmp_path / "fw" / "v0.24.0" / "manifest.json")
                   .read_text())
    names = [i["board"] for i in m["images"]]
    assert board not in names
    assert [b for b in S3_BOARDS if b in names] == [
        b for b in S3_BOARDS if b != board]


@pytest.mark.parametrize("board", S3_BOARDS)
@pytest.mark.parametrize("kwargs, text", [
    ({"s3_chip": 13}, "chip ID 13"),
    ({"s3_app": True}, "an application image"),
])
def test_an_s3_image_of_another_chip_or_an_application_fails(
        tmp_path, board, kwargs, text):
    """Every S3 row is held to the ESP32-S3 and to the merged kind."""
    rel = tmp_path / "rel"
    folder = write_release(rel, "v0.24.0", s3=True)
    for other in S3_BOARDS:
        if other != board:
            (folder / f"rcbench-{other}-merged-0.24.0.bin").unlink()
    (folder / f"rcbench-{board}-merged-0.24.0.bin").write_bytes(
        esp_image(kwargs.get("s3_chip", 9), app=kwargs.get("s3_app", False)))
    (folder / "SHA256SUMS").unlink()
    with pytest.raises(fm.BuildError, match=text):
        fm.build(rel, listing("v0.24.0"), tmp_path / "fw")


def add_c6147(folder, ver, chip=13, app=False):
    """Write the C6-1.47 node's merged image and its signature."""
    image = folder / f"rcbench-node-c6147-merged-{ver}.bin"
    image.write_bytes(esp_image(chip, app=app))
    (folder / (image.name + ".sig")).write_bytes(b"node-c6147")
    (folder / "SHA256SUMS").unlink(missing_ok=True)


def test_the_c6147_node_is_a_row_of_the_page(tmp_path):
    """The image gets a row between the balance node's place and the C6."""
    rel = tmp_path / "rel"
    add_c6147(write_release(rel, "v0.24.0"), "0.24.0")
    out = tmp_path / "fw"
    fm.build(rel, listing("v0.24.0"), out)
    m = json.loads((out / "v0.24.0" / "manifest.json").read_text())
    boards = {i["board"]: i for i in m["images"]}
    assert list(boards) == ["panel", "iomcu", "iomcu-rbmod", "dial",
                            "node-pwr", "node-c6147", "c6"]
    row = boards["node-c6147"]
    assert row["chip"] == "esp32c6" and row["offset"] == 0
    assert row["format"] == "bin"
    assert row["file"] == "rcbench-node-c6147-merged-0.24.0.bin"
    data = (out / "v0.24.0" / row["file"]).read_bytes()
    assert row["size"] == len(data)
    assert row["sha256"] == hashlib.sha256(data).hexdigest()
    sig = out / "v0.24.0" / (row["file"] + ".sig")
    assert sig.read_bytes() == b"node-c6147"


def test_a_release_without_the_c6147_image_leaves_its_row_out(tmp_path):
    """The row is optional: an older release lists the boards it has."""
    rel = tmp_path / "rel"
    write_release(rel, "v0.24.0")
    fm.build(rel, listing("v0.24.0"), tmp_path / "fw")
    m = json.loads((tmp_path / "fw" / "v0.24.0" / "manifest.json")
                   .read_text())
    assert "node-c6147" not in [i["board"] for i in m["images"]]


@pytest.mark.parametrize("kwargs, text", [
    ({"chip": 9}, "chip ID 9"),
    ({"app": True}, "an application image"),
])
def test_a_c6147_image_of_another_chip_or_an_application_fails(
        tmp_path, kwargs, text):
    """The row is held to the ESP32-C6 and to the merged kind."""
    rel = tmp_path / "rel"
    add_c6147(write_release(rel, "v0.24.0"), "0.24.0", **kwargs)
    with pytest.raises(fm.BuildError, match=text):
        fm.build(rel, listing("v0.24.0"), tmp_path / "fw")


def test_every_board_of_the_manifest_is_a_board_of_the_page():
    """The ids of IMAGES are the ids of flasher/src/boards.ts."""
    boards = pathlib.Path(fm.__file__).parent.parent / "flasher/src/boards.ts"
    ids = set(re.findall(r"\{ id: '([a-z0-9-]+)'", boards.read_text()))
    assert {row[0] for row in fm.IMAGES} <= ids
    assert set(S3_BOARDS) | {"node-c6147"} <= {row[0] for row in fm.IMAGES}


def test_an_image_of_another_chip_fails(tmp_path):
    """A Dial image with the chip ID of an ESP32-C6 fails the build."""
    rel = tmp_path / "rel"
    write_release(rel, "v0.23.15", dial_chip=13)
    with pytest.raises(fm.BuildError, match="chip ID 13, 9"):
        fm.build(rel, listing("v0.23.15"), tmp_path / "fw")


def test_an_application_image_fails(tmp_path):
    """An application alone in place of the merged panel image fails."""
    rel = tmp_path / "rel"
    folder = write_release(rel, "v0.23.15", sums=False)
    with zipfile.ZipFile(folder / "rcbench-panel-p4-v0.23.15.zip", "w") as z:
        z.writestr("rcbench-panel-merged.bin",
                   esp_image(18, offset=0x2000, app=True))
    with pytest.raises(fm.BuildError, match="application image"):
        fm.build(rel, listing("v0.23.15"), tmp_path / "fw")


def test_an_asset_that_differs_from_sha256sums_fails(tmp_path):
    """A changed byte after SHA256SUMS fails the build."""
    rel = tmp_path / "rel"
    folder = write_release(rel, "v0.23.15")
    path = folder / "rcbench-c6-merged-2.13.0.bin"
    path.write_bytes(b"\x00" + path.read_bytes()[1:])
    with pytest.raises(fm.BuildError, match="differs from SHA256SUMS"):
        fm.build(rel, listing("v0.23.15"), tmp_path / "fw")


def test_a_zip_without_its_member_fails(tmp_path):
    """The panel archive without the merged image fails."""
    rel = tmp_path / "rel"
    write_release(rel, "v0.23.15", panel_member="other.bin")
    with pytest.raises(fm.BuildError, match="holds no rcbench-panel-merged"):
        fm.build(rel, listing("v0.23.15"), tmp_path / "fw")


def test_an_install_image_of_another_family_fails():
    """The install image must be absolute: its blocks go where they say."""
    with pytest.raises(fm.BuildError, match="not absolute"):
        fm.uf2_sectors(uf2(0x10000000, 2, ARM_S, e10=False), "x.uf2")
    assert fm.uf2_sectors(uf2(0x10002000, 20), "x.uf2") == {0x2000, 0x3000}


def test_partition_sizes_and_the_ranges_to_erase():
    """K and M suffixes; data partitions and written slots are kept."""
    assert fm.size_bytes("8K") == 8192
    assert fm.size_bytes("2M") == 2 * 1048576
    assert fm.size_bytes(4096) == 4096
    assert fm.erase_ranges(PARTITIONS, {0, 0x2000}) == [
        {"offset": 0x1FF000, "size": 0x1FD000}]
    assert fm.erase_ranges(PARTITIONS, {0x1FF000}) == [
        {"offset": 0x2000, "size": 0x1FD000}]


def test_the_rsn9_carrier_is_a_row_with_its_own_slot_b(tmp_path):
    """The rsn9 install erases slot B of the 2MB table: 1020K + 1012K."""
    rel = tmp_path / "rel"
    write_release(rel, "v0.24.0", rsn9=True)
    out = tmp_path / "fw"
    fm.build(rel, listing("v0.24.0"), out)
    m = json.loads((out / "v0.24.0" / "manifest.json").read_text())
    boards = {i["board"]: i for i in m["images"]}
    assert list(boards) == ["panel", "iomcu", "iomcu-rbmod", "iomcu-rsn9",
                            "dial", "node-pwr", "c6"]
    row = boards["iomcu-rsn9"]
    assert row["chip"] == "rp2350" and row["format"] == "uf2"
    assert row["file"] == "rcbench-iomcu-rsn9-install-v0.24.0.uf2"
    assert row["erase"] == [{"offset": 1020 * 1024, "size": 1012 * 1024}]
    for e in row["erase"]:
        assert e["offset"] + e["size"] <= 2 * 1048576
    # The module keeps the 4MB table's slot B.
    assert boards["iomcu"]["erase"] == [
        {"offset": 2044 * 1024, "size": 2036 * 1024}]


def test_the_rsn9_console_image_is_a_row_on_the_rsn9_table(tmp_path):
    """The console image erases the same slot B; the asset is optional."""
    rel = tmp_path / "rel"
    write_release(rel, "v0.24.0", rsn9=True, rsn9_console=True)
    out = tmp_path / "fw"
    fm.build(rel, listing("v0.24.0"), out)
    m = json.loads((out / "v0.24.0" / "manifest.json").read_text())
    boards = {i["board"]: i for i in m["images"]}
    assert list(boards)[:5] == ["panel", "iomcu", "iomcu-rbmod",
                                "iomcu-rsn9", "iomcu-rsn9-console"]
    row = boards["iomcu-rsn9-console"]
    assert row["file"] == "rcbench-iomcu-rsn9-console-install-v0.24.0.uf2"
    assert row["chip"] == "rp2350" and row["format"] == "uf2"
    assert row["erase"] == [{"offset": 1020 * 1024, "size": 1012 * 1024}]
    # Without the asset the row is left out, the rsn9 row stays.
    rel2 = tmp_path / "rel2"
    write_release(rel2, "v0.24.0", rsn9=True)
    fm.build(rel2, listing("v0.24.0"), tmp_path / "fw2")
    m = json.loads((tmp_path / "fw2" / "v0.24.0" / "manifest.json")
                   .read_text())
    names = [i["board"] for i in m["images"]]
    assert "iomcu-rsn9" in names and "iomcu-rsn9-console" not in names


def test_the_4mb_table_on_the_rsn9_console_image_fails(tmp_path):
    """The console image is held to the 2MB flash as the rsn9 image is."""
    rel = tmp_path / "rel"
    folder = write_release(rel, "v0.24.0", rsn9_console=True)
    (folder / "iomcu-rsn9-partitions.json").write_text(
        json.dumps(PARTITIONS))
    with pytest.raises(fm.BuildError, match="past the 2048K flash"):
        fm.build(rel, listing("v0.24.0"), tmp_path / "fw")


def test_the_4mb_table_on_the_rsn9_image_fails(tmp_path):
    """Slot B of the 4MB table starts inside 2MB and runs past its end."""
    rel = tmp_path / "rel"
    write_release(rel, "v0.24.0", rsn9=True, rsn9_table=PARTITIONS)
    with pytest.raises(fm.BuildError, match="past the 2048K flash"):
        fm.build(rel, listing("v0.24.0"), tmp_path / "fw")


def test_an_rsn9_image_that_writes_past_2mb_fails(tmp_path):
    """A sector at 2MB or above wraps to the flash start on the part."""
    rel = tmp_path / "rel"
    write_release(rel, "v0.24.0", rsn9=True, rsn9_install=(
        uf2(0x10000000, 1) + uf2(0x10200000, 2, e10=False)))
    with pytest.raises(fm.BuildError, match="sector at 0x200000, past"):
        fm.build(rel, listing("v0.24.0"), tmp_path / "fw")
    # The last sector below 2MB is taken.
    rel2 = tmp_path / "rel2"
    write_release(rel2, "v0.24.0", rsn9=True, rsn9_install=(
        uf2(0x10000000, 1) + uf2(0x101FFF00, 1, e10=False)))
    fm.build(rel2, listing("v0.24.0"), tmp_path / "fw2")


def test_an_rsn9_image_without_its_table_fails(tmp_path):
    """Without the 2MB table the entry would name no slot B to erase."""
    rel = tmp_path / "rel"
    folder = write_release(rel, "v0.24.0", rsn9=True)
    (folder / "iomcu-rsn9-partitions.json").unlink()
    with pytest.raises(fm.BuildError, match="needs iomcu-rsn9-partitions"):
        fm.build(rel, listing("v0.24.0"), tmp_path / "fw")
    # The module's table stays optional: releases before it have none.
    rel2 = tmp_path / "rel2"
    folder = write_release(rel2, "v0.24.0")
    (folder / "iomcu-partitions.json").unlink()
    fm.build(rel2, listing("v0.24.0"), tmp_path / "fw2")


def test_a_release_without_the_rsn9_asset_leaves_the_row_out(tmp_path):
    """Releases before the rsn9 image list the boards they have."""
    rel = tmp_path / "rel"
    write_release(rel, "v0.24.0")
    fm.build(rel, listing("v0.24.0"), tmp_path / "fw")
    m = json.loads((tmp_path / "fw" / "v0.24.0" / "manifest.json")
                   .read_text())
    assert "iomcu-rsn9" not in [i["board"] for i in m["images"]]


def test_every_rp2350_row_has_a_flash_size_and_its_table_fits():
    """Each RP2350 board names its table and flash; the tree's tables fit."""
    rows = [r[0] for r in fm.IMAGES if r[1] == "rp2350"]
    assert set(rows) == set(fm.RP2350_FLASH)
    files = {"iomcu-partitions.json":
             ROOT / "firmware/iomcu/partitions.json",
             "iomcu-rsn9-partitions.json":
             ROOT / "firmware/iomcu/partitions-rsn9.json"}
    for board, (name, flash, _need) in fm.RP2350_FLASH.items():
        table = json.loads(files[name].read_text())
        fm.check_flash(table, set(), flash, board)
        ends = [fm.size_bytes(p["start"]) + fm.size_bytes(p["size"])
                for p in table["partitions"]]
        assert flash - 8192 <= max(ends) <= flash, board
    assert fm.RP2350_FLASH["iomcu-rsn9"][1] == 2 * 1048576
    with pytest.raises(fm.BuildError, match="partition B ends at 4080K"):
        fm.check_flash(PARTITIONS, set(), 2 * 1048576, "x.uf2")
    with pytest.raises(fm.BuildError, match="ends past the 2048K flash"):
        fm.erase_ranges(PARTITIONS, {0}, 2 * 1048576)


def test_the_command_line_prints_the_tags_and_the_sizes(tmp_path):
    """`select` prints tags; `build` prints a line per release and a sum."""
    rel = tmp_path / "rel"
    write_release(rel, "v0.23.15")
    lst = tmp_path / "list.json"
    lst.write_text(json.dumps(listing("v0.23.15")))
    run = subprocess.run([sys.executable, TOOL, "select", str(lst)],
                         capture_output=True, text=True, check=True)
    assert run.stdout == "v0.23.15\n"
    run = subprocess.run([sys.executable, TOOL, "build", "--releases",
                          str(rel), "--list", str(lst), "--out",
                          str(tmp_path / "fw")],
                         capture_output=True, text=True, check=False)
    assert run.returncode == 0, run.stderr
    assert "v0.23.15: 6 images" in run.stdout
    assert run.stdout.strip().endswith("bytes")
    (rel / "v0.23.15" / "rcbench-c6-merged-2.13.0.bin").write_bytes(b"x")
    run = subprocess.run([sys.executable, TOOL, "build", "--releases",
                          str(rel), "--list", str(lst), "--out",
                          str(tmp_path / "fw2")],
                         capture_output=True, text=True, check=False)
    assert run.returncode == 1
    assert "differs from SHA256SUMS" in run.stderr
