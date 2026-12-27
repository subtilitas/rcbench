"""Hold panel_shot_frame() to every reading the screenshot gate takes.

SPDX-License-Identifier: MIT
"""

import pathlib
import re

REPO = pathlib.Path(__file__).resolve().parent.parent.parent


def fields():
    """Return the fields of shot_bench_t, from the header."""
    text = (REPO / "shared/ui/include/frame/shot_gate.h").read_text(
        encoding="utf-8")
    start = text.index("} shot_facts_t;")
    body = text[start:text.index("} shot_bench_t;")]
    return re.findall(r"^\s*(?:bool|uint8_t|uint16_t)\s+(\w+);", body, re.M)


def test_the_panel_fills_every_reading_of_the_gate():
    """A reading left out would read as idle."""
    names = fields()
    assert len(names) == 21
    text = (REPO / "firmware/panel/main/panel_shot.c").read_text(
        encoding="utf-8")
    body = text[text.index("const shot_bench_t b = {"):]
    body = body[:body.index("};")]
    missing = [n for n in names if f".{n} =" not in body]
    assert missing == []


def test_a_screenshot_waits_for_every_programmers_file():
    """The gate reads one question over the list of the programmers.

    A request is out from the hand-over to the logger task until its answer,
    in both counts of KST and Hitec and in the one of the ESC and the YGE
    programmer.
    """
    main = REPO / "firmware/panel/main"
    shot = (main / "panel_shot.c").read_text(encoding="utf-8")
    assert re.search(r"\.card_job_out =\s+prog_card_busy\(\) \|\|", shot)
    assert "return PROG_FAMILIES(PROG_CARD_OUT) false;" in shot
    text = "".join((main / name).read_text(encoding="utf-8") for name in (
        "panel_card.c", "hitec_files.c", "panel_esc_card.c"))
    for name, asks in (
            ("kst", ("card_job_busy(&s_kst_record)",
                     "card_job_busy(&s_kst_card)")),
            ("hitec", ("card_job_busy(&s_hitec_record)",
                       "card_job_busy(&s_hitec_card)")),
            ("esc", ("atomic_load(&s_esc_card_sent) "
                     "!= atomic_load(&s_esc_card_answered)",)),
            ("yge", ("atomic_load(&s_yge_card_sent) "
                     "!= atomic_load(&s_yge_card_answered)",))):
        body = re.search(rf"^bool {name}_card_busy\(void\)\n{{\n(.*?)^}}",
                         text, re.M | re.S)[1]
        assert " ".join(body.split()) == f"return {' || '.join(asks)};", name
