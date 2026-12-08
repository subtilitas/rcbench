"""stack_iomcu.py: the Thumb decoder, frames, needles and core 0's row.

The Thumb decoder, a function's frame, the strstr()
needles, and core 0's row in the docs.

SPDX-License-Identifier: MIT
"""

import re
import struct

import pytest

import stack_iomcu as si


# Instructions as arm-none-eabi-objdump prints them for the IOmcu
# image: (address, first halfword, second halfword) -> what thumb() says.
@pytest.mark.parametrize("pc, hw1, hw2, want", [
    (0x100021B4, 0xE92D, 0x4FF0, (4, "push", 36)),      # stmdb sp!, {r4-fp,lr}
    (0x100021B8, 0xB0CF, 0, (2, "push", 316)),          # sub sp, #316
    (0x10000000, 0xB510, 0, (2, "push", 8)),            # push {r4, lr}
    (0x10000000, 0xBD10, 0, (2, "pop", (8, True))),     # pop {r4, pc}
    (0x10000000, 0xBC10, 0, (2, "pop", (4, False))),    # pop {r4}
    (0x10000000, 0xB002, 0, (2, "pop", (8, False))),    # add sp, #8
    (0x10000000, 0xE8BD, 0x8FF0, (4, "pop", (36, True))),
    (0x10000000, 0xED2D, 0x8B02, (4, "push", 8)),       # vpush {d8}
    (0x10000000, 0xF5AD, 0x7D02, (4, "push", 520)),     # sub.w sp, sp, #520
    (0x10000000, 0xF2AD, 0x4D1C, (4, "push", 1052)),    # subw sp, sp, #1052
    (0x1000833C, 0xF7FF, 0xFC22, (4, "call", 0x10007B84)),
    (0x100021BA, 0xF008, 0xFF4D, (4, "call", 0x1000B058)),
    (0x10008EE4, 0xD4F8, 0, (2, "branch", 0x10008ED8)),
    (0x10008F06, 0xE002, 0, (2, "jump", 0x10008F0E)),
    (0x10000000, 0xB120, 0, (2, "branch", 0x1000000C)),  # cbz r0, +8
    (0x10000000, 0x4770, 0, (2, "end", None)),           # bx lr
    (0x10000000, 0x4718, 0, (2, "jumpx", None)),         # bx r3
    (0x10000000, 0x4798, 0, (2, "callx", None)),         # blx r3
    (0x10000000, 0x46BD, 0, (2, "dynamic", None)),       # mov sp, r7
    (0x10008338, 0x490C, 0, (2, "lit", (1, 0x1000836C))),
    (0x1001FBA8, 0xF85F, 0xF000, (4, "jumplit", 0x1001FBAC)),
    (0x10000000, 0xE8DF, 0xF003, (4, "jumpx", None)),    # tbb [pc, r3]
    (0x10000000, 0x2307, 0, (2, None, None)),            # movs r3, #7
])
def test_thumb_decodes(pc, hw1, hw2, want):
    """Thumb decodes."""
    assert si.thumb(pc, hw1, hw2) == want


def test_code_spans_leave_the_literal_pools_out():
    """Code spans leave the literal pools out."""
    marks = [(0x100, "t"), (0x120, "d"), (0x128, "t"), (0x140, "d")]
    assert si.code_spans(0x100, 0x48, marks) == [(0x100, 0x120),
                                                 (0x128, 0x140)]
    # A function that starts inside code another symbol opened.
    assert si.code_spans(0x110, 0x8, marks) == [(0x110, 0x118)]
    assert si.code_spans(0x120, 0x8, marks) == []


class Image:
    """What analyse_thumb() asks of an ELF: bytes at an address."""

    def __init__(self, base, halfwords, data=None):
        """An image of @p halfwords at @p base with the data words @p data."""
        self.base = base
        self.code = b"".join(struct.pack("<H", h) for h in halfwords)
        self.data = data or {}

    def read(self, addr, n):
        """The @p n bytes at @p addr, or None.

        None when the image does not hold them.
        """
        if addr in self.data:
            return struct.pack("<I", self.data[addr])[:n]
        off = addr - self.base
        if 0 <= off and off + n <= len(self.code):
            return self.code[off: off + n]
        return None


def analyse(halfwords, installers=frozenset(), data=None):
    """Analyse the Thumb code in @p halfwords."""
    image = Image(0x1000, halfwords, data)
    return si.analyse_thumb(image, 0x1000, 2 * len(halfwords), "f",
                            [(0x1000, "t")], set(installers))


def test_a_frame_is_the_lowest_the_stack_pointer_goes():
    """A frame is the lowest the stack pointer goes."""
    f = analyse([
        0xB510,             # push {r4, lr}        8
        0xB082,             # sub sp, #8          16
        0xF000, 0xF87C,     # bl 0x1100
        0xB002,             # add sp, #8
        0xBD10,             # pop {r4, pc}
    ])
    assert f.frame == 16
    assert f.calls == {0x1100}
    assert (f.callx, f.tails, f.dynamic) == (0, 0, False)


def test_a_block_after_a_return_starts_at_the_lowest_point():
    """A block after a return starts at the lowest point."""
    f = analyse([
        0xB510,             # push {r4, lr}        8
        0xBD10,             # pop {r4, pc}
        0xB084,             # sub sp, #16         24: entered by a branch
        0xB004,             # add sp, #16
        0xBD10,             # pop {r4, pc}
    ])
    assert f.frame == 24


def test_a_jump_out_of_the_function_is_a_call():
    """A jump out of the function is a call."""
    f = analyse([0xB510, 0xE7FE - 0x100])       # push; b far below
    assert f.tails == 1 and len(f.calls) == 1
    assert all(not 0x1000 <= c < 0x1004 for c in f.calls)


def test_calls_through_a_register_are_counted():
    """Calls through a register are counted."""
    f = analyse([0xB510, 0x4798, 0x4718])       # push; blx r3; bx r3
    assert f.callx == 2


def test_an_installed_handler_is_read_from_the_literal():
    """An installed handler is read from the literal."""
    # ldr r1, [pc, #4]; bl 0x1100: the literal at 0x1008 is the handler.
    f = analyse([0x4901, 0xF000, 0xF87D], installers={0x1100},
                data={0x1008: 0x2001})
    assert f.handlers == {0x2000}
    assert f.unread == 0


def test_an_install_without_a_literal_is_counted_as_unread():
    """An install without a literal is counted as unread."""
    f = analyse([0xF000, 0xF87E], installers={0x1100})
    assert f.handlers == set() and f.unread == 1


def test_a_handler_loaded_on_one_of_two_paths_is_not_taken_as_read():
    """A handler loaded on one of two paths is not taken as read."""
    # ldr r1, [pc, #8]; cbz r0, join; ldr r1, [pc, #8]; join: bl 0x1100.
    # Two handlers reach the call; the tool reads neither and says so.
    f = analyse([0x4902, 0xB100, 0x4902, 0xF000, 0xF87B],
                installers={0x1100},
                data={0x100C: 0x2001, 0x1010: 0x3001})
    assert f.handlers == set() and f.unread == 1


def test_an_installer_reached_by_a_tail_jump_installs_its_handler():
    """An installer reached by a tail jump installs its handler."""
    # ldr r1, [pc, #4]; b.w 0x1100
    f = analyse([0x4901, 0xF000, 0xB87D], installers={0x1100},
                data={0x1008: 0x2001})
    assert f.handlers == {0x2000} and f.tails == 1
    f = analyse([0xF000, 0xB87E], installers={0x1100})
    assert f.unread == 1


def test_a_comment_that_names_strstr_is_not_a_call(tmp_path, monkeypatch):
    """A comment that names strstr is not a call."""
    src = tmp_path / "a.c"
    src.write_text('/* strstr() is slow */\n// strstr(a, b)\n'
                   'char *p = strstr(s, "CAN");\n', encoding="utf-8")
    monkeypatch.setattr(si, "NEEDLE_DIRS", (tmp_path,))
    monkeypatch.setattr(si, "ROOT", tmp_path)
    assert si.long_needles() == []
    src.write_text("char *p = strstr(s, needle);\n", encoding="utf-8")
    assert si.long_needles() == ["a.c:1"]


def test_a_board_build_reads_its_image_and_not_the_la_image(tmp_path):
    """A board's build reads its image; a named LA image ELF is read."""
    (tmp_path / "rcbench-iomcu-rbmod.elf").write_bytes(b"")
    (tmp_path / "rcbench-iomcu-rbmod-la.elf").write_bytes(b"")
    assert si.iomcu_elf(tmp_path) == tmp_path / "rcbench-iomcu-rbmod.elf"
    named = tmp_path / "rcbench-iomcu-rbmod-la.elf"
    assert si.iomcu_elf(named) == named


def test_no_strstr_needle_is_long():
    """The reason NOT_TAKEN gives for strstr() holds in the tree."""
    assert si.long_needles() == []


def test_both_pages_carry_core_0s_row_of_the_coprocessor_table():
    """Both pages carry core 0's row of the coprocessor table."""
    for page, header, name in si.IOMCU_PERFORMANCE:
        said = si.doc_rows(page.read_text(encoding="utf-8"), header)
        assert said and len(said[name]) == 4, page.name


def said_core0():
    """Core 0's row and its call count in Performance.md.

    Core 0's row as Performance.md gives it, and the count of calls
    through a register its prose gives: a measurement the docs agree
    with.
    """
    page, header, name = si.IOMCU_PERFORMANCE[0]
    text = page.read_text(encoding="utf-8")
    row = si.doc_rows(text, header)[name]
    calls = si.number(re.findall(si.IOMCU_PROSE[0][1],
                                 " ".join(text.split()))[0])
    return row, calls


CORE1 = ("core 1", "core1_main", 1, 2, 3, 4, 5)


def test_core_0s_row_is_held_to_the_measurement():
    """Core 0's row is held to the measurement."""
    said, calls = said_core0()
    assert si.check_iomcu_doc([("core 0", "main", *said, calls),
                               CORE1]) == []
    moved = [said[0], said[1] + 8, said[2], said[3] - 8]
    out = si.check_iomcu_doc([("core 0", "main", *moved, calls), CORE1])
    assert out == [
        f"Performance.md: the IOmcu table gives core 0 as {said}; "
        f"measured {moved}",
        f"Performance-de.md: the IOmcu table gives Kern 0 as {said}; "
        f"measured {moved}",
        f"STATUS.md: gives core 0's depth as {said[1]}; measured {moved[1]}",
        f"STATUS.md: gives core 0's spare as {said[3]}; measured {moved[3]}",
    ]


def test_the_count_of_calls_through_a_register_is_held_on_every_page():
    """The count drifted from 137 to 133 under a green CI once.

    The table was held and the sentence was not.
    """
    said, calls = said_core0()
    out = si.check_iomcu_doc([("core 0", "main", *said, calls + 4), CORE1])
    assert out == [
        f"{page}: gives core 0's calls as {calls}; measured {calls + 4}"
        for page in ("Performance.md", "Performance-de.md", "STATUS.md")]


def test_every_prose_pattern_finds_its_sentence_once():
    """Every prose pattern finds its sentence once."""
    for page, pattern, names in si.IOMCU_PROSE:
        text = " ".join(page.read_text(encoding="utf-8").split())
        found = re.findall(pattern, text)
        assert len(found) == 1, page.name
        assert len(names) == (len(found[0]) if isinstance(found[0], tuple)
                              else 1), page.name


def test_a_page_without_the_sentence_fails(tmp_path, monkeypatch):
    """A page without the sentence fails."""
    page = tmp_path / "Performance.md"
    page.write_text("137 such calls are reachable from `main`;\n",
                    encoding="utf-8")
    monkeypatch.setattr(si, "IOMCU_PROSE",
                        ((page, si.IOMCU_PROSE[0][1], ("calls",)),))
    assert si.check_iomcu_prose({"calls": 137}) == [
        "Performance.md: the sentence with core 0's calls is there 0 "
        "times, not once; IOMCU_PROSE no longer matches the page"]


def test_a_sentence_given_twice_fails(tmp_path, monkeypatch):
    """A sentence given twice fails."""
    page = tmp_path / "Performance.md"
    line = "133 such calls are reachable from `main` in the image CI builds"
    page.write_text(f"{line}.\n{line}.\n", encoding="utf-8")
    monkeypatch.setattr(si, "IOMCU_PROSE",
                        ((page, si.IOMCU_PROSE[0][1], ("calls",)),))
    assert "there 2 times" in si.check_iomcu_prose({"calls": 133})[0]


def test_the_sentence_is_read_across_a_line_break(tmp_path, monkeypatch):
    """The sentence is read across a line break."""
    page = tmp_path / "Performance-de.md"
    page.write_text("liest: 1 133 solche Aufrufe sind von `main` aus\n"
                    "  erreichbar, im Image, das CI baut (gcc);\n",
                    encoding="utf-8")
    monkeypatch.setattr(si, "IOMCU_PROSE",
                        ((page, si.IOMCU_PROSE[1][1], ("calls",)),))
    assert si.check_iomcu_prose({"calls": 1133}) == []
    assert si.check_iomcu_prose({"calls": 133}) == [
        "Performance-de.md: gives core 0's calls as 1 133; measured 133"]


@pytest.mark.parametrize("text, value", [
    ("8,192", 8192), ("8 192", 8192), ("8\u202f192", 8192), ("133", 133)])
def test_a_number_in_either_language(text, value):
    """A number in either language."""
    assert si.number(text) == value


def test_a_run_that_did_not_measure_core_0_does_not_hold_its_row():
    """A run that did not measure core 0 does not hold its row."""
    assert si.check_iomcu_doc([CORE1]) == [
        "core 0 is not measured; its row in the docs is not held"]
