"""jlc_stock.py: the gate, the rows of Parts.md and the report, offline.

Every answer of JLCPCB and Digi-Key comes from a table in this file.

SPDX-License-Identifier: MIT
"""

import json

import pytest

import jlc_stock as js

HEAD = ("| Function | Part number | Manufacturer | LCSC | "
        "Placements per board | Second source | Alternate | Held |\n"
        "| --- | --- | --- | --- | --- | --- | --- | --- |\n")


def row(part, lcsc="", placements="1", source="none", alt="none", held="no"):
    """One line of a parts table."""
    return (f"| f | `{part}` | Acme Inc | {lcsc} | {placements} | {source} | "
            f"{alt} | {held} |\n")


@pytest.fixture
def shop(tmp_path, monkeypatch):
    """Set Parts.md and the vendors' stock; no call leaves the machine.

    Returns:
        A function (selected rows, other rows, JLCPCB's {LCSC: (stock,
        presale)}, Digi-Key's {part: stock}).
    """
    def fill(selected, others="", jlc=None, dk=None):
        path = tmp_path / "Parts.md"
        path.write_text(f"# Parts\n\n## {js.SELECTED}\n\n{HEAD}{selected}\n"
                        f"## {js.OTHERS}\n\n{HEAD}{others}\n## Rest\n\n"
                        f"{HEAD}{row('NOT-READ', 'C999')}")
        monkeypatch.setattr(js, "PARTS_MD", path)
        monkeypatch.setattr(js, "REPO", tmp_path)
        monkeypatch.setattr(js.read_rows, "__defaults__", (path,))

        def http(url, data=None, headers=None, timeout=40):
            if url == js.JLC_URL:
                key = json.loads(data)["keyword"]
                # A neighbor first: the first result is not the answer.
                found = [{"componentCode": key + "0", "stockCount": 10 ** 6}]
                if key in (jlc or {}):
                    stock, presale = jlc[key]
                    found.append({"componentCode": key, "stockCount": stock,
                                  "canPresaleNumber": presale})
                return 200, json.dumps({"data": {"componentPageInfo": {
                    "list": found}}}).encode()
            if url == js.DK_TOKEN_URL:
                return 200, b'{"access_token": "t"}'
            for part, stock in (dk or {}).items():
                if url == js.DK_DETAILS_URL.format(part):
                    return 200, json.dumps({"Product": {
                        "QuantityAvailable": stock}}).encode()
            return 404 if "productdetails" in url else 200, b"{}"

        monkeypatch.setattr(js, "http", http)
        for name in ("CLIENT_ID", "CLIENT_SECRET", "ENV_FILE"):
            monkeypatch.delenv(f"DIGIKEY_{name}", raising=False)
        if dk is not None:
            monkeypatch.setenv("DIGIKEY_CLIENT_ID", "id")
            monkeypatch.setenv("DIGIKEY_CLIENT_SECRET", "hidden")

    return fill


def report(capsys, boards=5):
    """The [FAIL] lines and the count check() returns."""
    count = js.check(boards)
    out = capsys.readouterr().out
    fails = [line for line in out.splitlines() if line.startswith("[FAIL]")]
    assert len(fails) == count
    assert out.endswith(f"{count} problem(s)\n")
    assert "hidden" not in out
    return fails, out


def test_the_gate_is_five_times_the_need_and_never_under_50():
    """Rule 4 for a build of 5."""
    assert js.gate(5, 1) == 50
    assert js.gate(5, 2) == 50
    assert js.gate(5, 3) == 75


def test_stock_at_the_gate_passes_and_one_under_it_fails(shop, capsys):
    """The exact LCSC number counts, not the first result."""
    shop(row("A1", "C100", "3"), jlc={"C100": (75, 0)})
    assert report(capsys)[0] == []
    shop(row("A1", "C100", "3"), jlc={"C100": (74, 0)})
    assert report(capsys)[0] == ["[FAIL] A1: stock 74, gate 75"]
    shop(row("A1", "C100", "3"), jlc={"C100": (75, -1)})
    assert report(capsys)[0] == ["[FAIL] A1: presale -1"]
    shop(row("A1", "C100"), jlc={})
    assert report(capsys)[0] == [
        "[FAIL] A1: no exact match for C100 at JLCPCB"]


def test_an_alternate_that_passes_makes_a_warning(shop, capsys):
    """Both short is two failures; one short is none."""
    part = row("A1", "C100", alt="`B2` (C200)")
    shop(part, jlc={"C100": (0, 0), "C200": (50, 0)})
    fails, out = report(capsys)
    assert fails == []
    assert "[warn] A1 fails rule 4 and its alternate B2 passes" in out
    shop(part, jlc={"C100": (0, 0), "C200": (49, 0)})
    assert report(capsys)[0] == ["[FAIL] B2: stock 49, gate 50",
                                 "[FAIL] A1: stock 0, gate 50"]


def test_digikey_is_read_as_the_second_vendor(shop, capsys):
    """Without credentials the row is a failure, not a pass."""
    part = row("A1", "C100", source="Digi-Key `A1-ND`")
    shop(part, jlc={"C100": (50, 0)}, dk={"A1-ND": 49})
    assert report(capsys)[0] == [
        "[FAIL] A1 (second vendor): stock 49, gate 50"]
    shop(part, jlc={"C100": (50, 0)}, dk={"A1-ND": 50})
    assert report(capsys)[0] == []
    shop(part, jlc={"C100": (50, 0)})
    assert report(capsys)[0] == [
        "[FAIL] A1: second vendor not checked, no Digi-Key credentials"]


def test_a_held_part_is_held_to_the_need(shop, capsys):
    """Rule 6: 5 boards of 2 need 10, whatever JLCPCB has."""
    shop(row("A1", "C100", "2", held="10 on 2026-01-02"),
         jlc={"C100": (0, 0)})
    fails, out = report(capsys)
    assert fails == []
    assert "held 10 (stated 2026-01-02), need 10" in out
    shop(row("A1", "C100", "2", held="9 on 2026-01-02"),
         jlc={"C100": (0, 0)})
    assert report(capsys)[0] == [
        "[FAIL] A1: held 9 (stated 2026-01-02) is under the need of 10"]


def test_a_part_that_is_not_selected_only_warns(shop, capsys):
    """The table of alternates is a report; other tables are not read."""
    shop(row("A1", "C100"), others=row("Q9", "C300"),
         jlc={"C100": (50, 0), "C300": (0, 0)})
    fails, out = report(capsys)
    assert fails == []
    assert "[warn] Q9 (C300), not selected" in out
    assert "NOT-READ" not in out


def test_check_gives_the_exit_status(shop, capsys, monkeypatch):
    """Only --check exits 1; a build of 0 boards is refused."""
    shop(row("A1", "C100"), jlc={"C100": (0, 0)})
    for args, want in ((["5"], 0), (["--check", "5"], 1)):
        monkeypatch.setattr(js.sys, "argv", ["jlc_stock.py", *args])
        assert js.main() == want
    monkeypatch.setattr(js.sys, "argv", ["jlc_stock.py", "0"])
    with pytest.raises(SystemExit):
        js.main()


def test_the_rows_of_the_committed_page_are_read():
    """Every selected part has a number and a count per board or is held."""
    rows = js.read_rows()
    selected = [r for r in rows if r.table == js.SELECTED]
    assert len(selected) > 40
    assert all(r.part for r in rows)
    assert all(r.placements or r.held for r in selected)
