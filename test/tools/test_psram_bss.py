"""psram_bss.py: the objects a linker fragment maps to PSRAM.

The objects a linker fragment maps to PSRAM and where the
linker map places their .bss.

SPDX-License-Identifier: MIT
"""

import psram_bss as pb

FRAGMENT = """\
# A comment that names lone (rcbench_extram_bss)
[scheme:rcbench_extram_bss]
entries:
    bss -> extern_ram

[mapping:ui]
archive: libui.a
entries:
    servo_screen (rcbench_extram_bss)
    picker_screen (noflash)

[mapping:bench]
archive: libbench.a
entries:
    kst_card (rcbench_extram_bss)  # trailing comment
"""

UI = "esp-idf/ui/libui.a({}.c.obj)"
BENCH = "esp-idf/bench/libbench.a(kst_card.c.obj)"

MAP = f"""\
Discarded input sections

 .bss           0x00000000        0x0 {UI.format("servo_screen")}
 .bss.gone      0x00000000      0x100 {UI.format("servo_screen")}

Linker script and memory map

.dram0.bss      0x4ff37d40     0x72e0
 *(.bss .bss.*)
 .bss.k         0x4ff37d40       0x20 {UI.format("picker_screen")}
 .sbss.small    0x4ff37d60        0x4 {UI.format("servo_screen")}
                0x4ff37d64                _bss_end
.ext_ram.bss    0x48000000    0x28a48
 .bss.s         0x48000000     0x7348 {UI.format("servo_screen")}
 .bss.a_name_too_long_for_one_line
                0x48007348       0x40 {UI.format("servo_screen")}
 COMMON         0x48007388       0x10 {BENCH}
 *fill*         0x48007398        0x8
 .bss.loose     0x480073a0       0x10 main.c.obj
"""


GOOD = FRAGMENT.replace("    picker_screen (noflash)\n", "")


def test_the_fragment_names_the_objects_its_scheme_maps():
    """The fragment names the objects its scheme maps."""
    assert pb.named(GOOD) == ([("libui.a", "servo_screen"),
                               ("libbench.a", "kst_card")], [])


def test_an_entry_in_another_form_is_a_stray():
    """An entry in another form is a stray."""
    stray = GOOD.replace(
        "    servo_screen (rcbench_extram_bss)\n",
        "    servo_screen (rcbench_extram_bss)\n"
        "    motor_screen (extram_bss)\n"
        "    ui_band:s_para (rcbench_extram_bss)\n"
        "    * (rcbench_extram_bss)\n")
    names, strays = pb.named(stray)
    assert names == [("libui.a", "servo_screen"), ("libbench.a", "kst_card")]
    assert strays == [
        "line 10: 'motor_screen (extram_bss)' is not "
        "'<object> (rcbench_extram_bss)'",
        "line 11: 'ui_band:s_para (rcbench_extram_bss)' is not "
        "'<object> (rcbench_extram_bss)'",
        "line 12: '* (rcbench_extram_bss)' is not "
        "'<object> (rcbench_extram_bss)'"]
    assert pb.problems(names, pb.bss_by_object(MAP), strays) == [
        "psram_bss.lf " + s for s in strays]


def test_the_map_sums_bss_and_common_per_section_and_object():
    """The map sums BSS and common per section and object."""
    placed = pb.bss_by_object(MAP)
    assert placed[".ext_ram.bss"] == {("libui.a", "servo_screen"): 0x7388,
                                      ("libbench.a", "kst_card"): 0x10}
    # .sbss is not .bss; the discarded sections are not placed.
    assert placed[".dram0.bss"] == {("libui.a", "picker_screen"): 0x20}


def test_a_build_with_every_named_object_in_psram_passes():
    """A build with every named object in PSRAM passes."""
    assert pb.problems(pb.named(GOOD)[0], pb.bss_by_object(MAP)) == []


def test_an_object_left_in_internal_ram_fails():
    """An object left in internal RAM fails."""
    placed = pb.bss_by_object(MAP.replace(
        f" COMMON         0x48007388       0x10 {BENCH}\n", "").replace(
        " *(.bss .bss.*)\n", f" .bss.t         0x0 0x40 {BENCH}\n"))
    assert pb.problems(pb.named(GOOD)[0], placed) == [
        "libbench.a(kst_card) has no .bss in .ext_ram.bss: the object is "
        "gone, holds no .bss, or the mapping did not apply",
        "libbench.a(kst_card) keeps 64 bytes of .bss in .dram0.bss"]


def test_an_object_with_bss_on_both_sides_fails():
    """An object with BSS on both sides fails."""
    placed = pb.bss_by_object(MAP)
    placed[".dram0.bss"][("libui.a", "servo_screen")] = 8
    assert pb.problems(pb.named(GOOD)[0], placed) == [
        "libui.a(servo_screen) keeps 8 bytes of .bss in .dram0.bss"]


def test_a_fragment_on_another_scheme_names_nothing_and_fails():
    """A fragment on another scheme names nothing and fails."""
    other = GOOD.replace("(rcbench_extram_bss)", "(extram_bss)")
    assert pb.named(other)[0] == []
    assert pb.problems([], pb.bss_by_object(MAP)) == [
        "the fragment maps no object with (rcbench_extram_bss)"]


def test_a_map_without_the_memory_map_places_nothing():
    """A map without the memory map places nothing."""
    assert pb.bss_by_object("Discarded input sections\n") == {}


def test_main_reads_a_build_directory(tmp_path, capsys, monkeypatch):
    """Main reads a build directory."""
    (tmp_path / pb.MAP).write_text(MAP)
    fragment = tmp_path / "psram_bss.lf"
    fragment.write_text(GOOD)
    monkeypatch.setattr(pb, "FRAGMENT", fragment)
    assert pb.main(["psram_bss.py", "--list", "16", str(tmp_path)]) == 0
    out = capsys.readouterr().out
    assert "2 named objects, 29,592 bytes of .bss in .ext_ram.bss" in out
    assert "libui.a(picker_screen)" in out
    assert pb.main(["psram_bss.py", "--list"]) == 1
    fragment.write_text(FRAGMENT)
    assert pb.main(["psram_bss.py", str(tmp_path)]) == 1
    assert "'picker_screen (noflash)'" in capsys.readouterr().err
    assert pb.main(["psram_bss.py", str(tmp_path / "none")]) == 1


def test_the_internal_bss_and_data_are_summed_and_held_to_the_budget(
        tmp_path, capsys, monkeypatch):
    """.dram0.bss and .dram0.data add up and are held to DRAM_MAX."""
    data = ".dram0.data     0x4ff32700     0x81bc\n"
    assert pb.dram_bytes(MAP) == 0x72e0
    assert pb.dram_bytes(MAP + data) == 0x72e0 + 0x81bc
    assert pb.dram_bytes("Linker script and memory map\n") is None
    (tmp_path / pb.MAP).write_text(MAP + data)
    fragment = tmp_path / "psram_bss.lf"
    fragment.write_text(GOOD)
    monkeypatch.setattr(pb, "FRAGMENT", fragment)
    assert pb.main(["psram_bss.py", str(tmp_path)]) == 0
    assert "internal .bss and .data: 62,620 bytes of" in \
        capsys.readouterr().out
    monkeypatch.setattr(pb, "DRAM_MAX", 0x72e0 + 0x81bc - 1)
    assert pb.main(["psram_bss.py", str(tmp_path)]) == 1
    assert "over DRAM_MAX 62,619" in capsys.readouterr().err
    monkeypatch.setattr(pb, "DRAM_MAX", 0x72e0 + 0x81bc)
    assert pb.main(["psram_bss.py", str(tmp_path)]) == 0
    (tmp_path / pb.MAP).write_text(MAP.replace(".dram0.bss", ".iram0.bss"))
    assert pb.main(["psram_bss.py", str(tmp_path)]) == 1
    assert "names no .dram0.bss" in capsys.readouterr().err


def test_the_budget_is_under_the_release_whose_link_started():
    """DRAM_MAX sits under 0.24.0-rc5's 259,356 bytes."""
    assert pb.DRAM_MAX < 259_356
