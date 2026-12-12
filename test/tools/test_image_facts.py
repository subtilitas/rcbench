"""image_facts.py: the facts of a node or Dial image against a baseline.

The failures this is about: a console table read from the wrong field or
taken from an object that is not one, a partition entry read at the wrong
offset, a probe found where the image does not hold it, and a check that
passes on a build whose facts differ.

SPDX-License-Identifier: MIT
"""

import json
import struct

import image_facts as fx

RODATA = 0x3C000000
TEXT = 0x42000000


def elf(rodata, text, symbols, funcs=()):
    """A 32-bit little-endian ELF with .rodata, .text and a symbol table.

    Args:
        rodata: the bytes of .rodata, loaded at RODATA.
        text: the bytes of .text, loaded at TEXT, executable.
        symbols: (name, address, size) of each object symbol.
        funcs: (name, address) of each function symbol.

    Returns:
        The file's bytes.
    """
    strtab = b"\0"
    syms = b"\0" * 16
    for name, addr, size in symbols:
        syms += struct.pack("<IIIBBH", len(strtab), addr, size, 1, 0, 1)
        strtab += name.encode() + b"\0"
    for name, addr in funcs:
        syms += struct.pack("<IIIBBH", len(strtab), addr, 4, 2, 0, 2)
        strtab += name.encode() + b"\0"
    names = [b"", b".rodata", b".text", b".symtab", b".strtab", b".shstrtab"]
    shstr = b"\0".join(names) + b"\0"
    offs = [shstr.index(n + b"\0") if n else 0 for n in names]
    body = [rodata, text, syms, strtab, shstr]
    pos = 52
    starts = []
    for b in body:
        starts.append(pos)
        pos += len(b)
    shoff = pos
    head = bytearray(52)
    head[:6] = b"\x7fELF\x01\x01"
    struct.pack_into("<I", head, 0x20, shoff)
    struct.pack_into("<HHH", head, 0x2E, 40, 6, 5)
    sh = bytes(40)
    sh += struct.pack("<10I", offs[1], 1, 0x2, RODATA, starts[0], len(rodata),
                      0, 0, 4, 0)
    sh += struct.pack("<10I", offs[2], 1, 0x6, TEXT, starts[1], len(text),
                      0, 0, 4, 0)
    sh += struct.pack("<10I", offs[3], 2, 0, 0, starts[2], len(syms),
                      4, 1, 4, 16)
    sh += struct.pack("<10I", offs[4], 3, 0, 0, starts[3], len(strtab),
                      0, 0, 1, 0)
    sh += struct.pack("<10I", offs[5], 3, 0, 0, starts[4], len(shstr),
                      0, 0, 1, 0)
    return bytes(head) + b"".join(body) + sh


def cmd(word_at, help_at, func):
    """One esp_console_cmd_t entry of ESP-IDF v6.1."""
    return struct.pack("<7I", word_at, help_at, 0, func, 0, 0, 0)


def image():
    """An ELF with a two-command table, a refused table and a probe text.

    Returns:
        The ELF's bytes.
    """
    texts = b"status\0print it\0off\0Bad\0panel\0"
    a_status = RODATA
    a_help = RODATA + texts.index(b"print it")
    a_off = RODATA + texts.index(b"off\0")
    a_bad = RODATA + texts.index(b"Bad")
    pad = texts + bytes((-len(texts)) % 4)
    table = cmd(a_status, a_help, TEXT) + cmd(a_off, 0, TEXT + 4)
    upper = cmd(a_bad, 0, TEXT)              # an upper-case word
    nofunc = cmd(a_status, a_help, RODATA)   # a handler at no function
    rodata = pad + table + upper + nofunc
    t0 = RODATA + len(pad)
    syms = [("cmds.0", t0, 56), ("upper", t0 + 56, 28),
            ("nofunc", t0 + 84, 28), ("texts", RODATA, len(texts))]
    return elf(rodata, b"\0" * 16, syms, [("f0", TEXT), ("f1", TEXT + 4)])


def load(tmp_path, data):
    """Write ELF bytes to a file and read it with the tool's reader."""
    p = tmp_path / "x.elf"
    p.write_bytes(data)
    return fx.stack_elf.Elf(p)


def test_a_console_table_gives_its_words(tmp_path):
    """A table of two entries gives both command words."""
    assert fx.console_commands(load(tmp_path, image())) == ["off", "status"]


def test_a_table_with_a_bad_entry_gives_no_word(tmp_path):
    """An upper-case word or a handler at no function refuses a table."""
    words = fx.console_commands(load(tmp_path, image()))
    assert "Bad" not in words
    # nofunc alone would add "status" a second time; the set holds it once.
    assert words.count("status") == 1


def test_a_probe_is_present_only_with_its_nul(tmp_path):
    """A text probe matches the text with its NUL only."""
    blob = fx._blob(load(tmp_path, image()))
    assert fx.PROBES["nvs:dial/panel"] in blob
    assert fx.PROBES["nvs:node/name"] not in blob


def test_partitions_read_label_type_subtype_offset_size():
    """An entry gives label, type, subtype, offset and size."""
    e = b"\xAA\x50" + struct.pack("<BBII", 0, 16, 0x20000, 0x180000)
    e += b"ota_0".ljust(16, b"\0") + bytes(4)
    end = b"\xEB\xEB" + bytes(30)
    assert fx.partitions(e + end) == [["ota_0", 0, 16, 0x20000, 0x180000]]


def test_a_diff_names_each_fact_that_differs():
    """Each differing fact is one line; equal facts give none."""
    want = {"kind": 2, "commands": ["off"]}
    got = {"kind": 3, "commands": ["off"]}
    assert fx.diff("node-pwr", want, got) == [
        "node-pwr: kind: baseline 2, build 3"]
    assert fx.diff("node-pwr", want, dict(want)) == []


def build_dir(tmp_path, kind):
    """A build directory with an app image, its ELF and a partition table.

    Args:
        tmp_path: pytest's folder.
        kind: the DEVOTA kind the image carries, None for an image with
            no role record.

    Returns:
        The directory.
    """
    b = tmp_path / f"build{kind}"
    (b / "partition_table").mkdir(parents=True)
    app = bytearray(400)
    app[0] = 0xE9
    struct.pack_into("<H", app, 12, 0x000D)
    app[23] = 1
    struct.pack_into("<I", app, 32, 0xABCD5432)
    app[80:92] = b"rcbench-node"
    if kind is not None:
        struct.pack_into("<IBB", app, fx.c6_image.ROLE_OFFSET,
                         fx.c6_image.ROLE_MAGIC, kind, fx.c6_image.ROLE_PROTO)
    (b / "x.bin").write_bytes(bytes(app))
    (b / "x.elf").write_bytes(image())
    (b / "partition_table" / "partition-table.bin").write_bytes(
        b"\xEB\xEB" + bytes(30))
    (b / "project_description.json").write_text(
        json.dumps({"app_bin": "x.bin", "app_elf": "x.elf"}))
    return b


def test_facts_read_project_chip_kind_and_commands(tmp_path):
    """A build gives its project, chip, kind, commands and probes."""
    f = fx.facts(build_dir(tmp_path, 2))
    assert f["project"] == "rcbench-node"
    assert f["chip"] == "esp32c6"
    assert f["kind"] == 2
    assert f["commands"] == ["off", "status"]
    assert f["present"] == ["nvs:dial/panel"]


def test_check_fails_on_a_changed_kind_and_update_takes_it(
        tmp_path, monkeypatch, capsys):
    """A changed kind fails the check; an image not in the baseline too."""
    monkeypatch.setattr(fx, "BASELINE", tmp_path / "facts.json")
    b2 = build_dir(tmp_path, 2)
    b3 = build_dir(tmp_path, 3)
    assert fx.main(["--update", f"node-pwr={b2}"]) == 0
    assert fx.main(["--check", f"node-pwr={b2}"]) == 0
    assert fx.main(["--check", f"node-pwr={b3}"]) == 1
    assert "kind: baseline 2, build 3" in capsys.readouterr().out
    assert fx.main(["--check", f"dial={b2}"]) == 1


def test_a_missing_build_is_a_usage_error(tmp_path):
    """A folder without a build and a bad argument exit 2."""
    assert fx.main(["show", str(tmp_path)]) == 2
    assert fx.main(["--check", "no-equals-sign"]) == 2


def test_an_image_without_the_record_has_no_kind(tmp_path):
    """No record reads as None, not as kind 0 (the servo node's kind)."""
    assert fx.facts(build_dir(tmp_path, None))["kind"] is None
    assert fx.facts(build_dir(tmp_path, 0))["kind"] == 0


def test_a_record_of_another_protocol_is_no_record(tmp_path):
    """A record whose protocol byte is not BLEOTA_PROTO gives no kind."""
    b = build_dir(tmp_path, 4)
    app = bytearray((b / "x.bin").read_bytes())
    app[fx.c6_image.ROLE_OFFSET + 5] = fx.c6_image.ROLE_PROTO + 1
    (b / "x.bin").write_bytes(bytes(app))
    assert fx.facts(b)["kind"] is None


def test_check_fails_on_a_missing_record_even_against_kind_0(
        tmp_path, monkeypatch, capsys):
    """The servo node's baseline kind 0 does not pass an image without one."""
    monkeypatch.setattr(fx, "BASELINE", tmp_path / "facts.json")
    with_record = build_dir(tmp_path, 0)
    without = build_dir(tmp_path, None)
    assert fx.main(["--update", f"node-srv={with_record}"]) == 0
    assert fx.main(["--check", f"node-srv={with_record}"]) == 0
    assert fx.main(["--check", f"node-srv={without}"]) == 1
    out = capsys.readouterr().out
    assert "node-srv: no role record at byte 288" in out


def test_check_fails_on_a_missing_record_in_the_baseline_too(
        tmp_path, monkeypatch, capsys):
    """A baseline that holds no kind does not excuse an image without one."""
    p = tmp_path / "facts.json"
    monkeypatch.setattr(fx, "BASELINE", p)
    without = build_dir(tmp_path, None)
    p.write_text(json.dumps({"node-srv": fx.facts(without)}))
    assert fx.main(["--check", f"node-srv={without}"]) == 1
    assert "no role record" in capsys.readouterr().out


def test_update_refuses_an_image_without_the_record(
        tmp_path, monkeypatch, capsys):
    """--update does not write an image without a role record."""
    p = tmp_path / "facts.json"
    monkeypatch.setattr(fx, "BASELINE", p)
    assert fx.main(["--update", f"node-srv={build_dir(tmp_path, None)}"]) == 2
    assert not p.exists()
    assert "no role record" in capsys.readouterr().err
