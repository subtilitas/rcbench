"""tools/intro_check.py: slots, cards, sources and times of an intro.

SPDX-License-Identifier: MIT
"""

import copy
import json
import sys
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools"))
import intro_check  # noqa: E402

SHOT = {"id": "A", "slot": "long", "from": None, "to": None,
        "view": "front", "move": None, "text": None}


def shot(**kw):
    """A shot with the keys given changed."""
    s = copy.deepcopy(SHOT)
    s.update(kw)
    return s


def trip(times=None):
    """Three short shots, timed or not."""
    out = []
    for k in range(3):
        t = times[k] if times else (None, None)
        out.append(shot(id=f"S{k}", slot="short",
                        **{"from": t[0], "to": t[1]}))
    return out


@pytest.mark.parametrize("path", sorted(intro_check.INTROS.glob("*.json")),
                         ids=lambda p: p.name)
def test_the_lists_in_the_tree_pass(path):
    """Every committed shot list is free of faults."""
    intro = json.loads(path.read_text(encoding="utf-8"))
    assert intro_check.check(intro) == []


def test_three_lists_are_in_the_tree():
    """The tree holds the bench, the dial and the sensor node."""
    assert sorted(p.stem for p in intro_check.INTROS.glob("*.json")) == [
        "bench", "dial", "sensor-node"]


def test_an_untimed_list_passes():
    """A list without times has no fault."""
    assert intro_check.check({"shots": [shot()] + trip()}) == []


def test_no_shots_is_a_fault():
    """A list needs shots."""
    assert intro_check.check({}) == ["shots is missing or empty"]


@pytest.mark.parametrize("change, word", [
    ({"slot": "tiny"}, "slot is"),
    ({"view": ""}, "no view"),
    ({"text": {"big": "", "small": "x"}}, "without a big line"),
    ({"text": {"big": "X" * 23, "small": None}}, "big line of 23"),
    ({"text": {"big": "X", "small": "y" * 35}}, "small line of 35"),
    ({"source": "docs/NoSuchFile.md:3"}, "is not a file"),
    ({"from": 1.0}, "one of from and to"),
    ({"from": 2.0, "to": 2.0}, "ends at or before"),
    ({"from": 0.0, "to": 5.9}, "a long take of 5.90s"),
    ({"slot": "medium", "from": 0.0, "to": 0.9}, "a medium take of 0.90s"),
    ({"slot": "medium", "from": 0.0, "to": 5.1}, "a medium take of 5.10s"),
    ({"slot": "medium", "from": 0.0, "to": 1.5,
      "text": {"big": "A", "small": "b"}}, "a card of two lines in 1.50s"),
])
def test_a_fault_in_one_shot(change, word):
    """Each fault of a single shot is named."""
    faults = intro_check.check({"shots": [shot(**change)]})
    assert any(word in f for f in faults), faults


def test_a_medium_take_of_one_line_may_be_1s():
    """A card of one line fits a take of 1s."""
    s = shot(slot="medium", **{"from": 0.0, "to": 1.0},
             text={"big": "A", "small": None})
    assert intro_check.check({"shots": [s]}) == []


def test_a_source_with_a_line_names_a_file():
    """The line after the colon is not checked."""
    assert intro_check.check({"shots": [shot(source="README.md:11")]}) == []


def test_an_id_used_twice():
    """Ids are unique."""
    assert "A: id used twice" in intro_check.check({"shots": [shot(), shot()]})


def test_short_shots_come_in_threes():
    """A run of short shots is a multiple of 3."""
    faults = intro_check.check({"shots": trip()[:2]})
    assert faults == ["S0: a run of 2 short shots, not a multiple of 3"]
    assert intro_check.check({"shots": trip() + [shot()] + [
        shot(id=f"T{k}", slot="short") for k in range(3)]}) == []


def test_timed_shots_join_and_end_at_the_length():
    """Timed shots leave no gap and end at length_s."""
    a = shot(id="A", **{"from": 0.0, "to": 6.0})
    b = shot(id="B", **{"from": 6.5, "to": 13.0})
    faults = intro_check.check({"length_s": 14.0, "shots": [a, b]})
    assert "A: ends at 6.0, B starts at 6.5" in faults
    assert "the last shot ends at 13.0, length_s is 14.0" in faults
    b["from"] = 6.0
    assert intro_check.check({"length_s": 13.0, "shots": [a, b]}) == []


def test_times_on_some_shots_only():
    """Times are on every shot or on none."""
    a = shot(id="A", **{"from": 0.0, "to": 6.0})
    faults = intro_check.check({"shots": [a, shot(id="B")]})
    assert "some shots have times and some have none" in faults


def test_main_reports_and_returns_1(tmp_path, capsys):
    """The command prints each fault and returns 1."""
    good, bad = tmp_path / "good.json", tmp_path / "bad.json"
    good.write_text(json.dumps({"shots": [shot()]}), encoding="utf-8")
    bad.write_text(json.dumps({"shots": [shot(slot="x")]}), encoding="utf-8")
    assert intro_check.main([str(good)]) == 0
    assert intro_check.main([str(good), str(bad)]) == 1
    out = capsys.readouterr().out
    assert "good.json: ok" in out and "bad.json: A: slot is" in out


def test_the_generator_matches_the_tree():
    """tools/gen_intros.py --check finds the three files as it writes them."""
    import gen_intros
    assert gen_intros.main(["--check"]) == 0


def test_the_generator_names_a_file_that_differs(tmp_path, monkeypatch,
                                                 capsys):
    """A file that is missing or changed is named, and the code is 1."""
    import gen_intros
    monkeypatch.setattr(gen_intros, "OUT", tmp_path)
    assert gen_intros.main(["--check"]) == 1
    assert "bench.json: differs" in capsys.readouterr().out
    assert gen_intros.main([]) == 0
    assert gen_intros.main(["--check"]) == 0
