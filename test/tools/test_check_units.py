"""check_units.py: a number and its unit with no space between.

SPDX-License-Identifier: MIT
"""

import re

import pytest

import check_units as cu


def gaps(path, text):
    """Lists each hit's line with its space marked.

    Args:
        path: The file's path in the tree.
        text: Its text.

    Returns:
        Each hit's line, the space before the unit replaced by "|".
    """
    out = []
    for _, gap, line in cu.find(path, text):
        start = text.index(line)
        cut = [k - start for k in gap]
        out.append(line[:cut[0]] + "|" + line[cut[-1] + 1:])
    return out


@pytest.mark.parametrize("prose", [
    "settle 40 s a search", "6.00 V", "20 ms", "1.6 MB/s", "180 °", "100 mΩ",
    "4.8 to 6.0 V", "100 %.", "0,42 g", "1024x600 px", "2392..14639 rpm",
    "120 Ohm", "30 °C", "10 min", "**97,9 %**",
])
def test_a_number_with_a_space_before_its_unit_is_found(prose):
    """A number, a space and a unit symbol is one hit."""
    assert len(gaps("docs/A.md", prose + "\n")) == 1


@pytest.mark.parametrize("prose", [
    "40s", "6.00V", "3 servos", "8 values", "115200 baud", "1024x600",
    "20 AWG", "frames=2 ms=110", "+-0.1", "GP13 A", "slot A",
    "### 8.4 A run", "60 ohms", "40 sec",
])
def test_a_word_a_key_or_a_section_number_is_not_a_unit(prose):
    """A word, a key=value, a size or a section number is no hit."""
    assert gaps("docs/A.md", prose + "\n") == []


def test_a_format_string_of_the_interface_is_held_and_a_log_line_is_not():
    """An interface file's format is held, a log line's is not."""
    src = ('snprintf(b, n, "%u ms", t);\n'
           'snprintf(b, n, "%u.%02u V", a, b);\n'
           'snprintf(b, n, "%d %%", p);\n'
           'snprintf(b, n, "%6s %-6s %+d %.*f", a, b, c, d, e);\n'
           'snprintf(b, n, "ENTRY %u.%u s%s", a, b, m);\n'
           'snprintf(b, n, "%u s%d", a, b);\n')
    assert gaps("shared/ui/x.c", src) == [
        'snprintf(b, n, "%u|ms", t);',
        'snprintf(b, n, "%u.%02u|V", a, b);',
        'snprintf(b, n, "%d|%%", p);',
        'snprintf(b, n, "ENTRY %u.%u|s%s", a, b, m);',
    ]
    assert gaps("firmware/panel/main/x.c", src) == []


def test_a_number_and_its_unit_in_two_literals_are_found():
    """A number and its unit split over two literals is one hit."""
    src = 'UI_TEXT(X, 0,\n    "in the last 200 "\n    "ms",\n    NULL)\n'
    hits = cu.find("shared/text/include/ui_text.def", src)
    assert len(hits) == 1
    assert src[hits[0][1][0]] == " "


def test_a_comment_is_held_in_every_language():
    """Comments of C, Python, YAML and PIO are held."""
    assert gaps("a.c", "/* every 20 ms */ x = 1; // 5 V\n") == [
        "/* every 20|ms */ x = 1; // 5 V",
        "/* every 20 ms */ x = 1; // 5|V",
    ]
    assert len(gaps("a.py", '"""Wait 3 s."""\nx = "3 s"  # 3 s\n')) == 2
    assert len(gaps("a.yml", 'run: echo "# 3 s"  # 3 s\n')) == 1
    assert gaps("a.pio", "; 2 us a bit\n") == ["; 2|us a bit"]


def test_only_the_unreleased_changelog_is_held():
    """A released CHANGELOG section is history and not held."""
    text = "# Changelog\n\n## Unreleased\n\n- 5 ms\n\n## 0.1.0\n\n- 5 ms\n"
    assert len(gaps("CHANGELOG.md", text)) == 1


def test_a_block_a_tool_writes_is_left_as_printed():
    """The frame cost table stays as frame_cost.py prints it."""
    text = ("5 ms\n<!-- framecost:start -->\nframe 7,874 984 KiB\n"
            "<!-- framecost:end -->\n")
    assert gaps("docs/Performance.md", text) == ["5|ms"]


def test_a_page_outside_the_documents_is_not_held():
    """Research records and stray pages are not held."""
    assert gaps("hardware/research/round1/T1/a.md", "5 ms\n") == []
    assert gaps("notes/a.md", "5 ms\n") == []


def test_an_allowlist_entry_needs_a_reason():
    """An entry needs a reason; a re: entry is a pattern."""
    with pytest.raises(SystemExit):
        cu.parse_allow("docs/A.md: 5 ms\n")
    entries = cu.parse_allow(
        "# the console prints it\ndocs/A.md: re:\\d ms\n")
    assert entries[0][:3] == ["docs/A.md", "re:\\d ms",
                              "the console prints it"]
    assert cu.allows(entries[0][1], "took 5 ms")
    assert not cu.allows(entries[0][1], "took 5ms")


PROFILE = "shared/esc/profiles/x.json"


def test_an_esc_profiles_texts_the_panel_carries_are_held():
    """The value names, the entry steps and the manual steps are held."""
    text = ('{\n  "family": "Avian 160 A",\n'
            '  "scheme": {"entry": {"steps": ["Wait 2 s"],\n'
            '    "description": "beeps after 5 s"}},\n'
            '  "items": [{"name": "Cutoff", "note": "3.0 V a cell",\n'
            '    "values": [{"name": "1.2-1.8 ms", "number": 1}]}],\n'
            '  "manual": [{"action": "after 2 s", "action_de": "Nach 2 s",\n'
            '    "source": "p.5 at 2 s"}],\n'
            '  "unknowns": ["the 7 s hold"]\n}\n')
    assert [line.strip() for line in gaps(PROFILE, text)] == [
        '"family": "Avian 160|A",',
        '"scheme": {"entry": {"steps": ["Wait 2|s"],',
        '"values": [{"name": "1.2-1.8|ms", "number": 1}]}],',
        '"manual": [{"action": "after 2|s", "action_de": "Nach 2 s",',
        '"manual": [{"action": "after 2 s", "action_de": "Nach 2|s",',
    ]


def test_a_key_a_word_and_a_json_file_elsewhere_are_not_held():
    """A key is no text, a word is no unit, other JSON is data."""
    text = '{"5 ms": {"name": "x"}, "items": [{"name": "3 beeps"}]}\n'
    assert gaps(PROFILE, text) == []
    assert gaps("configurator/x.json", '{"family": "2 s"}\n') == []


def test_a_broken_profile_still_holds_what_it_reads():
    """An unclosed string ends at the line's end; an escape is left out."""
    assert gaps(PROFILE, '{"family": "2 s\n') == ['{"family": "2|s']
    assert gaps(PROFILE, '{"family": "a\\"2 s"}\n') == [
        '{"family": "a\\"2|s"}']


def test_every_text_the_generator_compiles_is_held():
    """The strings gen_esc_profiles.py puts into the C are the ones held."""
    import gen_esc_profiles as gen

    for path in sorted(gen.SRC.glob("*.json")):
        text = path.read_text(encoding="utf-8")
        held = {text[a:b] for where, a, b in cu.json_strings(text)
                if where in cu.PROFILE_TEXTS}
        p = gen.check(path)
        compiled = [p["brand"], p["family"], p["family_de"], p["note"],
                    *p["steps"],
                    *(m["name"] for m in p["models"]),
                    *(m[k] for m in p["manual"] for k in ("action", "de")),
                    *(it[k] for it in p["items"] for k in ("name", "when")),
                    *(v["name"] for it in p["items"] for v in it["values"])]
        for s in compiled:
            assert s == "" or s in held, (path.name, s)


def test_the_panels_unit_symbols_are_the_checkers():
    """ui_text.c's k_unit_symbols holds UNITS, "%%" as "%", once each."""
    src = (cu.ROOT / "shared" / "ui" / "frame" / "ui_text.c").read_text(
        encoding="utf-8")
    start = src.index("k_unit_symbols[] = {")
    body = src[start:src.index("};", start)]
    panel = re.findall(r'"([^"]*)"', body)
    assert len(panel) == len(set(panel))
    assert set(panel) == {"%" if u == "%%" else u for u in cu.UNITS}


def test_a_cell_count_joins_its_number_and_a_name_keeps_its_s():
    """A cell count after a space is a hit; 6S and ROXXY's S-BEC are not."""
    assert gaps("docs/A.md", "a 6 S pack\n") == ["a 6|S pack"]
    assert gaps("docs/A.md", "a 6S pack, 2-6S, 1 to 14S\n") == []
    assert gaps("docs/A.md", "ROXXY BL-Control 725 S-BEC\n") == []


def caps(path, text):
    """The lines find_caps() reports.

    Args:
        path: The file's path in the tree.
        text: Its text.

    Returns:
        Each hit's line.
    """
    return [line for _, line in cu.find_caps(path, text)]


@pytest.mark.parametrize("label", [
    "HOLD 500 MS", "50HZ", "2 KHZ", "20 MA", "6.0 MV", "100 US",
    "%u MS", "1000 MAH",
])
def test_a_unit_in_capitals_in_a_panel_text_is_found(label):
    """An upper-case unit after a number in a panel text is one hit."""
    src = f'snprintf(b, n, "{label} LEFT");\n'
    assert len(caps("shared/ui/x.c", src)) == 1


@pytest.mark.parametrize("label", [
    "HOLD 2s TO START", "6S", "12.6V", "40A", "1200RPM", "100MΩ", "5G",
    "2 MINUTES", "3 MSG",
])
def test_a_cell_count_a_capital_unit_or_a_word_is_no_capitals_hit(label):
    """6S, V, A, RPM and MΩ are units in capitals; a word is no unit."""
    src = f'snprintf(b, n, "{label}");\n'
    assert caps("shared/ui/x.c", src) == []


def test_capitals_are_held_in_panel_texts_only():
    """A comment, a document and a log line keep a bit's name: bit 3 MH."""
    assert caps("shared/ui/x.c", "/* bit 3 MH */\n") == []
    assert caps("docs/A.md", "bit 3 MH, 2 PPM\n") == []
    assert caps("firmware/iomcu/x.c", 'printf("500 MS");\n') == []
