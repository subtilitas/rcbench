#!/usr/bin/env python3
"""Build input and check of the C6 radio's image the panel carries.

The board's ESP32-C6 runs esp_hosted's co-processor firmware.  The panel
pins esp_hosted for its host side (firmware/panel/components/wifi_access/
idf_component.yml) and the release builds the C6's firmware from the
``slave/`` folder of that same component, so host and C6 run one version.

    tools/c6_image.py prepare COMPONENT OUT
        copy COMPONENT/slave to OUT (emptied first) with the committed lock
        file firmware/c6/dependencies.lock, append the panel's settings,
        firmware/c6/sdkconfig.rcbench, to OUT/sdkconfig.defaults.esp32c6,
        and set the "build" field of the C6's version answer in
        OUT/main/slave_control.c from -1 to FW_C6_BUILD
        (shared/fwupdate/include/fw_c6.h), the rcbench build the panel
        compares;
        COMPONENT is the managed
        component firmware/panel/managed_components/espressif__esp_hosted
        and must be the version the panel pins.  Run where the build runs:
        the lock's one local component (cmd_system, an ESP-IDF example
        component) is written as a path from OUT to $IDF_PATH
    tools/c6_image.py check PROJECT BUILD DEST
        check the build of PROJECT in BUILD and copy its image to
        DEST/rcbench-c6-<version>.bin and DEST/rcbench-c6-merged-<version>.bin

    tools/c6_image.py device ROLE IMAGE
        check a wireless device's image the panel carries as well
        (firmware/panel/main/panel_devupd.c): ROLE is dial, node-pwr or
        node-bal, IMAGE the application image the release names
        rcbench-dial-<version>.bin or rcbench-node-<role>-<version>.bin;
        or ROLE node-display, the display node's image
        rcbench-node-display-<version>.bin, or ROLE dial-k518, the Dial
        firmware on the Guition JC3636K518C, rcbench-dial-k518-<version>.bin,
        or ROLE node-ws185, the node on the Waveshare
        ESP32-S3-Touch-LCD-1.85, rcbench-node-ws185-<version>.bin, or ROLE
        node-c6147, the node on the Waveshare ESP32-C6-Touch-LCD-1.47,
        rcbench-node-c6147-<version>.bin, or ROLE node-srv, the servo
        node's, rcbench-node-srv-<version>.bin, whose role record names
        kind 0 (no update over Bluetooth LE); the panel carries none of the
        five

    tools/c6_image.py version
        print the tree's version text, MAJOR.MINOR.PATCH or
        MAJOR.MINOR.PATCH-rcN (shared/link/include/rcbench_version.h): the
        <version> of the image names above

``device`` fails when the image is not an application of the role's chip and
project (ESP32-S3 and rcbench-dial, ESP32-C6 and rcbench-node, ESP32-S3 and
rcbench-node for node-display and node-ws185, ESP32-S3 and rcbench-dial for
dial-k518, ESP32-C6 and rcbench-node for node-c6147), when its version is not
the tree's (shared/link/include/rcbench_version.h), when its SHA-256 is not
appended, when it is larger than ota_0 of the role's partitions.csv, and when
the image's role is another one: the role's BLEOTA_KIND_* differs, or the
balance role's start-up text ``bal: ADC `` is missing from a C6 node image
(both C6 images carry the power and the balance role) or is in the display
node's, the 1.85 node's or the C6-1.47 node's image.  It prints the image's
version, size and SHA-256.

``check`` fails when the image is not an ESP32-C6 application of project
network_adapter whose version is the pinned one, when its SHA-256 is not
appended, when it is larger than the C6's ota_0 slot of
PROJECT/partitions.esp32c6.csv, when the sdkconfig lacks the settings below
(BT controller over the SDIO link, which the panel's NimBLE over VHCI
needs, and the 8 BLE connections and LE encryption of
firmware/c6/sdkconfig.rcbench), when the project's slave_control.c does
not answer FW_C6_BUILD, and
when the build moved a registry component of the lock file to another
version or hash, or ESP-IDF to another version.

SPDX-License-Identifier: MIT
"""

import hashlib
import os
import re
import shutil
import struct
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
PIN = ROOT / "firmware" / "panel" / "components" / "wifi_access" / \
    "idf_component.yml"
LOCK = ROOT / "firmware" / "c6" / "dependencies.lock"
RCBENCH = ROOT / "firmware" / "c6" / "sdkconfig.rcbench"
TARGET_DEFAULTS = "sdkconfig.defaults.esp32c6"
FW_C6_H = ROOT / "shared" / "fwupdate" / "include" / "fw_c6.h"
SLAVE_CONTROL = Path("main") / "slave_control.c"
# esp_hosted's version answer: the build field it sends, -1 in its own
# builds, and the value the rcbench build writes in its place.
BUILD_LINE = re.compile(r"(resp_payload->build\s*=\s*)(-?\d+);")
IMAGE = "network_adapter.bin"
MERGED = "rcbench-c6-merged.bin"
PROJECT = "network_adapter"
CHIP_ESP32C6 = 0x000D
CHIP_ESP32S3 = 0x0009
VERSION_H = ROOT / "shared" / "link" / "include" / "rcbench_version.h"
# The wireless devices' images: chip, project, partition table, whether
# the balance role's text must be in it (True), must not be (False) or is
# not checked (None), and the
# BLEOTA_KIND_* its role names (protocols/bleota, bleota_role_t).
BAL_MARK = b"bal: ADC "
DEVICES = {
    "dial": (CHIP_ESP32S3, "rcbench-dial",
             ROOT / "firmware" / "dial" / "partitions.csv", None, 1),
    "node-pwr": (CHIP_ESP32C6, "rcbench-node",
                 ROOT / "firmware" / "node" / "partitions.csv", True, 2),
    "node-bal": (CHIP_ESP32C6, "rcbench-node",
                 ROOT / "firmware" / "node" / "partitions.csv", True, 3),
    "node-display": (CHIP_ESP32S3, "rcbench-node",
                    ROOT / "firmware" / "node" / "partitions.csv", False, 4),
    "dial-k518": (CHIP_ESP32S3, "rcbench-dial",
                  ROOT / "firmware" / "dial" / "partitions.csv", None, 5),
    "node-srv": (CHIP_ESP32S3, "rcbench-node",
                 ROOT / "firmware" / "node" / "partitions.csv", False, 0),
    "node-ws185": (CHIP_ESP32S3, "rcbench-node",
                   ROOT / "firmware" / "node" / "partitions.csv", False, 6),
    "node-c6147": (CHIP_ESP32C6, "rcbench-node",
                   ROOT / "firmware" / "node" / "partitions.csv", False, 7),
}
# The role an image is built for, right after esp_app_desc_t
# (BLEOTA_HEAD_ROLE, BLEOTA_ROLE_MAGIC, BLEOTA_PROTO in bleota.h).
ROLE_OFFSET = 288
ROLE_MAGIC = 0x52626372
ROLE_PROTO = 1
IMAGE_MAGIC = 0xE9
DESC_MAGIC = 0xABCD5432

# What the panel's host side needs of the C6 build: the SDIO slave, the BT
# controller alone (no host stack on the C6), its HCI (host controller
# interface) over the transport in RAM (VHCI), Wi-Fi, and the panel's own
# settings of firmware/c6/sdkconfig.rcbench: 8 BLE connections, as many as
# the panel's host holds, and LE encryption for the servo node's bond.
NEEDED = {
    "CONFIG_IDF_TARGET": '"esp32c6"',
    "CONFIG_ESP_SDIO_HOST_INTERFACE": "y",
    "CONFIG_BT_ENABLED": "y",
    "CONFIG_BT_CONTROLLER_ONLY": "y",
    "CONFIG_BT_LE_HCI_INTERFACE_USE_RAM": "y",
    "CONFIG_ESP_WIFI_ENABLED": "y",
    "CONFIG_BT_LE_MAX_CONNECTIONS": "8",
    "CONFIG_BT_LE_LL_CFG_FEAT_LE_ENCRYPTION": "y",
}


IDF_MARK = "${IDF_PATH}/"
# Kconfig's line for a bool that is off.
NOT_SET = re.compile(r"#\s*(CONFIG_\w+) is not set")


class C6Error(Exception):
    """A check failed; the message names it."""


def lock_for(text: str, out: Path, idf_path: str) -> str:
    """The committed lock file with its local paths for this machine.

    Args:
        text: firmware/c6/dependencies.lock, whose local paths start with
            ``${IDF_PATH}/``.
        out: the project folder the lock goes into.
        idf_path: ESP-IDF's folder here.

    Returns:
        The lock file, each such path made relative to @p out.

    Raises:
        C6Error: a ``${IDF_PATH}`` path and no ESP-IDF folder given.
    """
    lines = []
    for line in text.splitlines(keepends=True):
        key, _, value = line.partition("path: ")
        if value.startswith(IDF_MARK):
            if not idf_path:
                raise C6Error("IDF_PATH is not set: run where the build runs")
            target = Path(idf_path) / value[len(IDF_MARK):].strip()
            line = f"{key}path: {os.path.relpath(target, out.resolve())}\n"
        lines.append(line)
    return "".join(lines)


def lock_pins(text: str) -> dict[str, tuple[str, str]]:
    """The pins of a lock file: each component's version and hash.

    Local components (a ``path:`` source) are left out: their entry is a
    path on the machine that wrote it.

    Args:
        text: a dependencies.lock.

    Returns:
        {name: (version, component_hash)}; ESP-IDF as "idf" with no hash.
    """
    pins = {}
    name, fields = None, {}

    def close():
        if name is not None and "path" not in fields:
            pins[name] = (fields.get("version", ""), fields.get("hash", ""))

    in_deps = False
    for line in text.splitlines():
        if not line.startswith(" "):
            close()
            name, fields = None, {}
            in_deps = line.startswith("dependencies:")
            continue
        if not in_deps:
            continue
        if line.startswith("  ") and not line.startswith("   "):
            close()
            name, fields = line.strip().rstrip(":"), {}
        elif line.startswith("    component_hash: "):
            fields["hash"] = line.split(": ", 1)[1].strip()
        elif line.startswith("    version: "):
            fields["version"] = line.split(": ", 1)[1].strip().strip("'")
        elif line.strip().startswith("path: "):
            fields["path"] = True
    close()
    return pins


def pinned_version(text: str) -> str:
    """The esp_hosted version the panel pins.

    Args:
        text: idf_component.yml of components/wifi_access.

    Returns:
        MAJOR.MINOR.PATCH.

    Raises:
        C6Error: no exact pin of espressif/esp_hosted.
    """
    m = re.search(r'espressif/esp_hosted:\s*\n\s*version:\s*'
                  r'"==(\d+\.\d+\.\d+)"', text)
    if not m:
        raise C6Error("no exact pin of espressif/esp_hosted in " + PIN.name)
    return m.group(1)


def component_version(text: str) -> str:
    """The version a component's own idf_component.yml states.

    Args:
        text: the component's idf_component.yml.

    Returns:
        MAJOR.MINOR.PATCH.

    Raises:
        C6Error: no top-level version line.
    """
    m = re.search(r"^version:\s*['\"]?(\d+\.\d+\.\d+)", text, re.M)
    if not m:
        raise C6Error("the component states no version")
    return m.group(1)


def slot_bytes(csv: str) -> int:
    """The size of ota_0 in a partition table's CSV.

    Args:
        csv: partitions.esp32c6.csv.

    Returns:
        Bytes.

    Raises:
        C6Error: no ota_0, or a size it cannot read.
    """
    for line in csv.splitlines():
        cols = [c.strip() for c in line.split("#", 1)[0].split(",")]
        if len(cols) >= 5 and cols[0] == "ota_0":
            size = cols[4]
            m = re.fullmatch(r"(\d+)([KM]?)", size, re.I)
            if m:
                mult = {"": 1, "K": 1024, "M": 1024 * 1024}[m.group(2).upper()]
                return int(m.group(1)) * mult
            if size.lower().startswith("0x"):
                return int(size, 16)
            raise C6Error("ota_0's size is not readable: " + size)
    raise C6Error("no ota_0 in the partition table")


def settings_of(text: str) -> dict[str, str]:
    """The settings of an sdkconfig or a defaults file.

    Args:
        text: the file; a ``NAME=value`` line sets a value, and
            ``# NAME is not set``, Kconfig's form of a bool that is off,
            sets ``n``; every other line starting with ``#`` is a comment.

    Returns:
        {NAME: value}, the last line of a name winning.
    """
    have = {}
    for line in text.splitlines():
        off = NOT_SET.fullmatch(line.strip())
        if off:
            have[off.group(1)] = "n"
        elif "=" in line and not line.startswith("#"):
            k, v = line.split("=", 1)
            have[k.strip()] = v.strip()
    return have


def rcbench_defaults(text: str) -> str:
    """The panel's settings checked against NEEDED, as a defaults block.

    Args:
        text: firmware/c6/sdkconfig.rcbench.

    Returns:
        The block appended to the project's target defaults: a comment
        naming its source, then the file.

    Raises:
        C6Error: a setting that NEEDED does not hold with the same value,
            which check would not hold the image to.
    """
    for k, v in settings_of(text).items():
        if NEEDED.get(k) != v:
            raise C6Error(f"{RCBENCH.name} sets {k}={v}, which NEEDED in "
                          f"tools/c6_image.py does not hold")
    return f"\n# tools/c6_image.py: firmware/c6/{RCBENCH.name}\n{text}"


def sdkconfig_missing(text: str) -> list[str]:
    """The settings of NEEDED the sdkconfig does not have.

    Args:
        text: the build's sdkconfig.

    Returns:
        Each missing NAME=value, in NEEDED's order.
    """
    have = settings_of(text)
    return [f"{k}={v}" for k, v in NEEDED.items() if have.get(k) != v]


def image_info(data: bytes) -> tuple[int, str, str, bool]:
    """Chip, version, project and the hash flag of an ESP-IDF app image.

    Args:
        data: the image.

    Returns:
        (chip ID, version text, project name, SHA-256 appended).

    Raises:
        C6Error: not an application image with its descriptor.
    """
    if len(data) < 24 + 8 + 256 or data[0] != IMAGE_MAGIC:
        raise C6Error("not an ESP-IDF application image")
    chip = struct.unpack_from("<H", data, 12)[0]
    hashed = data[23] == 1
    if struct.unpack_from("<I", data, 32)[0] != DESC_MAGIC:
        raise C6Error("no application descriptor")
    version = data[48:80].split(b"\0", 1)[0].decode("ascii", "replace")
    project = data[80:112].split(b"\0", 1)[0].decode("ascii", "replace")
    return chip, version, project, hashed


def c6_build(text: str) -> int:
    """The rcbench build of the C6 image, FW_C6_BUILD of fw_c6.h.

    Args:
        text: shared/fwupdate/include/fw_c6.h.

    Returns:
        The build, 1 or more.

    Raises:
        C6Error: no FW_C6_BUILD, or one under 1.
    """
    m = re.search(r"^#define FW_C6_BUILD\s+(\d+)\b", text, re.MULTILINE)
    if not m or int(m.group(1)) < 1:
        raise C6Error("fw_c6.h: no FW_C6_BUILD of 1 or more")
    return int(m.group(1))


def patch_build(text: str, build: int) -> str:
    """slave_control.c with its version answer's build set to @p build.

    Args:
        text: esp_hosted's slave/main/slave_control.c.
        build: the rcbench build.

    Returns:
        The file with its one ``resp_payload->build = -1;`` answering
        @p build.

    Raises:
        C6Error: not exactly one such line answering -1.
    """
    found = BUILD_LINE.findall(text)
    if len(found) != 1 or found[0][1] != "-1":
        raise C6Error("slave_control.c: not one version answer with "
                      "build -1 to set")
    return BUILD_LINE.sub(lambda m: f"{m.group(1)}{build};", text)


def build_of(text: str) -> int:
    """The build a prepared slave_control.c answers.

    Args:
        text: the prepared project's main/slave_control.c.

    Returns:
        The build.

    Raises:
        C6Error: not exactly one build line.
    """
    found = BUILD_LINE.findall(text)
    if len(found) != 1:
        raise C6Error("slave_control.c: not one build in the version answer")
    return int(found[0][1])


def check_image(data: bytes, want: str, slot: int) -> None:
    """Hold an image to the C6's slot and the pinned version.

    Args:
        data: the image.
        want: the version it must carry.
        slot: the slot's bytes.

    Raises:
        C6Error: the first check that failed.
    """
    chip, version, project, hashed = image_info(data)
    if chip != CHIP_ESP32C6:
        raise C6Error(f"built for chip 0x{chip:04X}, not the ESP32-C6")
    if project != PROJECT:
        raise C6Error(f"project {project!r}, not {PROJECT!r}")
    if version != want:
        raise C6Error(f"version {version!r}, the panel pins {want!r}")
    if not hashed:
        raise C6Error("built without the appended SHA-256")
    if len(data) > slot:
        raise C6Error(f"{len(data)} bytes, the slot holds {slot}")


def tree_version(text: str) -> str:
    """The release number rcbench_version.h names.

    Args:
        text: the header.

    Returns:
        MAJOR.MINOR.PATCH, and -rcN after it when RCBENCH_VERSION_RC is N,
        1 to 255.

    Raises:
        C6Error: a part is missing, or the rc is out of range.
    """
    parts = []
    for name in ("MAJOR", "MINOR", "PATCH", "RC"):
        m = re.search(rf"^#define RCBENCH_VERSION_{name} (\d+)", text,
                      re.MULTILINE)
        if not m:
            raise C6Error(f"rcbench_version.h: no RCBENCH_VERSION_{name}")
        parts.append(int(m.group(1)))
    rc = parts.pop()
    if rc > 255:
        raise C6Error(f"rcbench_version.h: RCBENCH_VERSION_RC {rc} over 255")
    return ".".join(str(p) for p in parts) + (f"-rc{rc}" if rc else "")


def check_device(role: str, data: bytes, want: str, slot: int) -> str:
    """Hold a wireless device's image to its role.

    Args:
        role: a key of DEVICES.
        data: the image.
        want: the version it must carry.
        slot: its slot's bytes.

    Returns:
        The report's line.

    Raises:
        C6Error: the first check that failed.
    """
    if role not in DEVICES:
        raise C6Error(f"no device role {role!r}: {', '.join(DEVICES)}")
    chip_want, project_want, _, balance, kind = DEVICES[role]
    chip, version, project, hashed = image_info(data)
    if chip != chip_want:
        raise C6Error(f"built for chip 0x{chip:04X}, not 0x{chip_want:04X}")
    if project != project_want:
        raise C6Error(f"project {project!r}, not {project_want!r}")
    if version != want:
        raise C6Error(f"version {version!r}, the tree is {want!r}")
    if not hashed:
        raise C6Error("built without the appended SHA-256")
    if len(data) > slot:
        raise C6Error(f"{len(data)} bytes, the slot holds {slot}")
    if balance is not None and (BAL_MARK in data) != balance:
        raise C6Error("the image carries the other node role")
    if len(data) < ROLE_OFFSET + 8:
        raise C6Error("too short for its role")
    magic, got, proto = struct.unpack_from("<IBB", data, ROLE_OFFSET)
    if magic != ROLE_MAGIC or proto != ROLE_PROTO:
        raise C6Error("no role after the application descriptor "
                      "(DEVOTA_ROLE)")
    if got != kind:
        raise C6Error(f"its role is kind {got}, not {kind}")
    return (f"{role} {version}: {len(data)} bytes of a {slot}-byte slot, "
            f"{100 * len(data) / slot:.1f}%, "
            f"sha256 {hashlib.sha256(data).hexdigest()}")


def device(role: str, image: Path) -> str:
    """Check a device image file against the tree.

    Args:
        role: a key of DEVICES.
        image: the application image.

    Returns:
        The report's line.

    Raises:
        C6Error: the first check that failed.
    """
    if role not in DEVICES:
        raise C6Error(f"no device role {role!r}: {', '.join(DEVICES)}")
    want = tree_version(VERSION_H.read_text())
    slot = slot_bytes(DEVICES[role][2].read_text())
    return check_device(role, image.read_bytes(), want, slot)


def prepare(component: Path, out: Path) -> str:
    """Copy the slave project with the committed lock file and settings.

    Args:
        component: the esp_hosted managed component.
        out: the project folder to write; emptied first.

    Returns:
        The version.

    Raises:
        C6Error: another version than the panel pins, no slave folder, or a
            setting of sdkconfig.rcbench that NEEDED does not hold.
    """
    want = pinned_version(PIN.read_text())
    got = component_version((component / "idf_component.yml").read_text())
    if got != want:
        raise C6Error(f"component {got}, the panel pins {want}")
    if not (component / "slave" / "CMakeLists.txt").is_file():
        raise C6Error(f"no slave project in {component}")
    block = rcbench_defaults(RCBENCH.read_text())
    build = c6_build(FW_C6_H.read_text())
    control = patch_build(
        (component / "slave" / SLAVE_CONTROL).read_text(), build)
    if out.exists():
        shutil.rmtree(out)
    shutil.copytree(component / "slave", out)
    (out / "dependencies.lock").write_text(
        lock_for(LOCK.read_text(), out, os.environ.get("IDF_PATH", "")))
    target = out / TARGET_DEFAULTS
    base = target.read_text() if target.is_file() else ""
    target.write_text(base + block)
    (out / SLAVE_CONTROL).write_text(control)
    return want


def check(project: Path, build: Path, dest: Path) -> list[str]:
    """Check a build and copy its images under release names.

    Args:
        project: the prepared slave project.
        build: its build folder.
        dest: where the named images go.

    Returns:
        The report's lines.

    Raises:
        C6Error: the first check that failed.
    """
    want = pinned_version(PIN.read_text())
    built = lock_pins((project / "dependencies.lock").read_text())
    pinned = lock_pins(LOCK.read_text())
    if built != pinned:
        moved = sorted(k for k in set(built) | set(pinned)
                       if built.get(k) != pinned.get(k))
        raise C6Error("the build moved " + ", ".join(moved) + " off "
                      "firmware/c6/dependencies.lock")
    missing = sdkconfig_missing((project / "sdkconfig").read_text())
    if missing:
        raise C6Error("sdkconfig lacks " + ", ".join(missing))
    number = c6_build(FW_C6_H.read_text())
    got = build_of((project / SLAVE_CONTROL).read_text())
    if got != number:
        raise C6Error(f"slave_control.c answers build {got}, fw_c6.h names "
                      f"FW_C6_BUILD {number}")
    slot = slot_bytes((project / "partitions.esp32c6.csv").read_text())
    data = (build / IMAGE).read_bytes()
    check_image(data, want, slot)
    dest.mkdir(parents=True, exist_ok=True)
    app = dest / f"rcbench-c6-{want}.bin"
    shutil.copy2(build / IMAGE, app)
    lines = [f"{app.name}: rcbench build {number}, "
             f"{len(data)} bytes of a {slot}-byte slot, "
             f"{100 * len(data) / slot:.1f}%, "
             f"sha256 {hashlib.sha256(data).hexdigest()}"]
    merged = build / MERGED
    if merged.is_file():
        m = dest / f"rcbench-c6-merged-{want}.bin"
        shutil.copy2(merged, m)
        lines.append(f"{m.name}: {merged.stat().st_size} bytes, flashed at "
                     f"0x0 over header H4")
    return lines


def main(argv: list[str]) -> int:
    """Run ``prepare``, ``check``, ``device`` or ``version``.

    Args:
        argv: the arguments after the program's name.

    Returns:
        0 on success, 1 on a failed check, 2 on a usage error.
    """
    try:
        if len(argv) == 3 and argv[0] == "prepare":
            v = prepare(Path(argv[1]), Path(argv[2]))
            print(f"c6_image: esp_hosted {v} slave project in {argv[2]}")
            return 0
        if len(argv) == 1 and argv[0] == "version":
            print(tree_version(VERSION_H.read_text()))
            return 0
        if len(argv) == 3 and argv[0] == "device":
            print("c6_image: " + device(argv[1], Path(argv[2])))
            return 0
        if len(argv) == 4 and argv[0] == "check":
            for line in check(Path(argv[1]), Path(argv[2]), Path(argv[3])):
                print("c6_image: " + line)
            return 0
    except (C6Error, OSError) as e:
        print(f"c6_image: {e}", file=sys.stderr)
        return 1
    print(__doc__, file=sys.stderr)
    return 2


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
