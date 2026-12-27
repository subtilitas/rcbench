#!/usr/bin/env python3
"""The facts of each node and Dial image, held against a committed baseline.

Each wireless device image (firmware/node and firmware/dial) carries facts
a device in the field depends on: the project name and chip its update
check reads, the update kind its device end accepts (DEVOTA_ROLE), the
partition table its flash was written with, the USB console's commands,
the NVS (non-volatile storage) namespaces and keys its settings live
under, the GATT (generic attribute profile) UUIDs (universally unique
identifiers) and the advertised name's pattern.  This tool reads them from
a build directory and compares them with tools/image_facts.json.

Facts and where they come from:

- project, chip: the application image's header and esp_app_desc_t
  (tools/c6_image.py image_info()).
- kind: the DEVOTA_ROLE record after the descriptor (magic, kind, protocol
  version), null without one.  Every image carries the record; kind 0 is
  the servo node's, which takes no update over Bluetooth LE.  An image
  without the record fails --check whatever its baseline holds, and
  --update refuses it.
- partitions: the build's partition_table/partition-table.bin, each entry
  as label, type, subtype, offset and size.
- commands: every esp_console_cmd_t table in the ELF's symbol table, read
  as 28-byte entries (command, help, hint, func, argtable, func_w_context,
  context) of ESP-IDF v6.1, each handler at a function symbol; the ELF
  reader is tools/stack_elf.py's.
- present: which entries of PROBES, NUL-terminated texts and 16-byte UUIDs,
  occur in the ELF's loaded sections.  A probe detects a text that goes
  missing or changes; a new text needs a new probe.

Usage:
    image_facts.py show BUILD                      the facts of one build
    image_facts.py --check NAME=BUILD [NAME=BUILD ...]
    image_facts.py --update NAME=BUILD [NAME=BUILD ...]

NAME is a key of the baseline: node-pwr, node-bal, node-display, node-srv,
node-ws185, node-ws169, dial, dial-hooks, dial-k518.  --check exits 1 on
the first image whose facts differ and prints each difference; --update
rewrites the entries of the images named and keeps the others.

SPDX-License-Identifier: MIT
"""

from __future__ import annotations

import json
import struct
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
BASELINE = ROOT / "tools" / "image_facts.json"

sys.path.insert(0, str(ROOT / "tools"))
import c6_image  # noqa: E402
import stack_elf  # noqa: E402

CHIPS = {0x0009: "esp32s3", 0x000D: "esp32c6"}

# esp_console_cmd_t in ESP-IDF v6.1: seven 32-bit fields.
CMD_SIZE = 28

# rcnode's UUID base, least significant byte first, with the 16-bit id
# (bytes 6 and 7) zero: protocols/rcnode/rcnode.c, rcnode_uuid().
RCNODE_BASE = bytes([0, 0, 0, 0, 0, 0, 0, 0,
                     0x00, 0x68, 0x63, 0x6E, 0x65, 0x62, 0x63, 0x72])


def _dk_uuid(xx: int) -> bytes:
    """A dialknob UUID, least significant byte first (DK_UUID_LE)."""
    return bytes([xx, 0x00, 0x4E, 0x42, 0x43, 0x52, 0x1A, 0x9B,
                  0x6E, 0x4D, 0x7B, 0x2A, 0x10, 0x9D, 0x3C, 0x8F])


def _text(s: str) -> bytes:
    """A NUL-terminated text probe."""
    return s.encode("ascii") + b"\0"


# Label -> bytes.  Texts are NVS namespaces and keys and name patterns;
# the UUIDs are the protocols' 128-bit values as the image holds them.
PROBES: dict[str, bytes] = {
    "nvs:node": _text("node"),
    "nvs:pwr": _text("pwr"),
    "nvs:node/name": _text("name"),
    "nvs:node/i228": _text("i228"),
    "nvs:pwr/shunt_uohm": _text("shunt_uohm"),
    "nvs:node/shunt_agr": _text("shunt_agr"),
    "nvs:node/range": _text("range"),
    "nvs:node/lang": _text("lang"),
    "nvs:node/screen": _text("screen"),
    "nvs:node/light": _text("light"),
    "nvs:node/role": _text("role"),
    "nvs:dial": _text("dial"),
    "nvs:dial/panel": _text("panel"),
    "name:rcbench-": _text("rcbench-"),
    "name:DIAL-%02X%02X": _text("DIAL-%02X%02X"),
    "uuid:rcnode-base": RCNODE_BASE,
    "uuid:dialknob-svc": _dk_uuid(0x00),
    "uuid:dialknob-event": _dk_uuid(0x01),
    "uuid:dialknob-status": _dk_uuid(0x02),
    "uuid:dialknob-screen": _dk_uuid(0x03),
    "uuid:dialknob-info": _dk_uuid(0x04),
}


class FactsError(Exception):
    """A build directory without the files the facts come from."""


def _string(elf: stack_elf.Elf, addr: int) -> str | None:
    """The NUL-terminated printable text at an address.

    Args:
        elf: the image's ELF.
        addr: the address.

    Returns:
        The text, None outside the sections or for an empty or binary one.
    """
    for base, off, size in elf.sections:
        if base <= addr < base + size:
            start = off + addr - base
            end = elf.data.find(b"\0", start, off + size)
            raw = elf.data[start:end] if end >= 0 else b""
            if raw and all(0x20 <= c < 0x7F for c in raw):
                return raw.decode("ascii")
            return None
    return None


def _blob(elf: stack_elf.Elf) -> bytes:
    """Every section's contents, joined."""
    return b"".join(elf.data[off:off + size] for _, off, size in elf.sections)


def console_commands(elf: stack_elf.Elf) -> list[str]:
    """The command words of every esp_console_cmd_t table in the image.

    A table is an object symbol whose size is a multiple of CMD_SIZE and
    whose every entry has a lower-case command word, a help text or none,
    and a handler (func or func_w_context) at a function symbol.

    Args:
        elf: the image's ELF.

    Returns:
        The words, sorted, each once.
    """
    funcs = {s[0] for s in elf.symbols if s[1] == stack_elf.STT_FUNC}
    words = set()
    for value, kind, size, *_ in elf.symbols:
        if kind != stack_elf.STT_OBJECT or not size or size % CMD_SIZE:
            continue
        raw = elf.read(value, size)
        if raw is None:
            continue
        found = []
        for k in range(size // CMD_SIZE):
            f = struct.unpack_from("<7I", raw, k * CMD_SIZE)
            word = _string(elf, f[0]) if f[0] else None
            help_ok = f[1] == 0 or _string(elf, f[1]) is not None
            if (word is None or not help_ok or (f[3] or f[5]) not in funcs
                    or not all(c.islower() or c.isdigit() or c == "_"
                               for c in word)):
                found = []
                break
            found.append(word)
        words.update(found)
    return sorted(words)


def partitions(table: bytes) -> list[list]:
    """The entries of an ESP-IDF partition table binary.

    Args:
        table: partition-table.bin.

    Returns:
        [label, type, subtype, offset, size] of each entry.
    """
    out = []
    for off in range(0, len(table) - 31, 32):
        e = table[off:off + 32]
        if e[:2] != b"\xAA\x50":
            break
        ptype, sub, start, size = struct.unpack_from("<BBII", e, 2)
        label = e[12:28].split(b"\0", 1)[0].decode("ascii")
        out.append([label, ptype, sub, start, size])
    return out


def facts(build: Path) -> dict:
    """Read the facts of one build directory.

    Args:
        build: the idf.py build directory.

    Returns:
        The facts, as tools/image_facts.json holds them; "kind" is None
        for an image without a role record.

    Raises:
        FactsError: a file the facts come from is missing.
    """
    desc = build / "project_description.json"
    if not desc.is_file():
        raise FactsError(f"{build}: no project_description.json")
    d = json.loads(desc.read_text())
    app = build / d["app_bin"]
    elf_path = build / d["app_elf"]
    table = build / "partition_table" / "partition-table.bin"
    for p in (app, elf_path, table):
        if not p.is_file():
            raise FactsError(f"{build}: no {p.name}")
    data = app.read_bytes()
    chip, _, project, _ = c6_image.image_info(data)
    kind = None
    if len(data) >= c6_image.ROLE_OFFSET + 8:
        magic, got, proto = struct.unpack_from("<IBB", data,
                                               c6_image.ROLE_OFFSET)
        if magic == c6_image.ROLE_MAGIC and proto == c6_image.ROLE_PROTO:
            kind = got
    elf = stack_elf.Elf(elf_path)
    blob = _blob(elf)
    return {
        "project": project,
        "chip": CHIPS.get(chip, f"0x{chip:04X}"),
        "kind": kind,
        "partitions": partitions(table.read_bytes()),
        "commands": console_commands(elf),
        "present": sorted(k for k, v in PROBES.items() if v in blob),
    }


def missing_role(name: str, got: dict) -> list[str]:
    """The line for an image without the role record.

    Args:
        name: the image's key.
        got: the facts read.

    Returns:
        One line when the record is absent, else none.
    """
    if got.get("kind") is None:
        return [f"{name}: no role record at byte {c6_image.ROLE_OFFSET} "
                "(DEVOTA_ROLE): readers cannot tell the image from another "
                "node image"]
    return []


def diff(name: str, want: dict, got: dict) -> list[str]:
    """The differences between an image's baseline and its facts.

    Args:
        name: the image's key.
        want: the baseline's entry.
        got: the facts read.

    Returns:
        One line per differing fact, empty when they agree.
    """
    lines = []
    for key in sorted(set(want) | set(got)):
        if want.get(key) != got.get(key):
            lines.append(f"{name}: {key}: baseline {want.get(key)!r}, "
                         f"build {got.get(key)!r}")
    return lines


def _pairs(args: list[str]) -> list[tuple[str, Path]]:
    """NAME=BUILD arguments as (name, path)."""
    out = []
    for a in args:
        if "=" not in a:
            raise FactsError(f"{a!r}: not NAME=BUILD")
        n, p = a.split("=", 1)
        out.append((n, Path(p)))
    return out


def main(argv: list[str]) -> int:
    """Run the tool.

    Args:
        argv: the arguments after the program's name.

    Returns:
        0 when the facts agree (or were written), 1 on a difference, 2 on a
        usage error or a missing file.

    Raises:
        FactsError: A role of an image is missing.
    """
    try:
        if len(argv) == 2 and argv[0] == "show":
            print(json.dumps(facts(Path(argv[1])), indent=2))
            return 0
        if len(argv) >= 2 and argv[0] in ("--check", "--update"):
            pairs = _pairs(argv[1:])
            base = (json.loads(BASELINE.read_text())
                    if BASELINE.is_file() else {})
            if argv[0] == "--update":
                for n, p in pairs:
                    got = facts(p)
                    if missing_role(n, got):
                        raise FactsError(missing_role(n, got)[0])
                    base[n] = got
                BASELINE.write_text(json.dumps(base, indent=2,
                                               sort_keys=True) + "\n")
                print(f"wrote {len(pairs)} image(s) to {BASELINE.name}")
                return 0
            bad = []
            for n, p in pairs:
                if n not in base:
                    bad.append(f"{n}: not in {BASELINE.name}")
                    continue
                got = facts(p)
                bad += missing_role(n, got) + diff(n, base[n], got)
            for line in bad:
                print(line)
            if bad:
                print(f"{len(bad)} fact(s) differ from {BASELINE.name}; a "
                      "change a device in the field depends on, or "
                      "--update after a deliberate one")
                return 1
            print(f"{len(pairs)} image(s) agree with {BASELINE.name}")
            return 0
    except (FactsError, c6_image.C6Error, OSError, ValueError) as e:
        print(f"image_facts: {e}", file=sys.stderr)
        return 2
    print(__doc__, file=sys.stderr)
    return 2


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
