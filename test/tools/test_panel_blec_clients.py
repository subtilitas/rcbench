# SPDX-License-Identifier: MIT
"""The panel's Bluetooth LE clients come from one list (firmware/panel).

PANEL_BLEC_CLIENTS() makes the owners, the hub's entries and the calls.  What
the compiler does not see is held here: a client's file whose line is missing,
a function of a client that its line does not name, a frame function nobody
calls, and the stack check's table of the same calls.
"""

import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools"))

import stack_check as sc  # noqa: E402

MAIN = ROOT / "firmware" / "panel" / "main"

# The slot of a function that only some clients have, by its declaration.
SLOTS = {
    "text_changed": r"void panel_{}_text_changed\(setting_text_id_t id\)",
    "setting_changed": r"void panel_{}_settings_changed\(setting_id_t id\)",
    "set_live": r"void panel_{}_set_live\(bool live\)",
    "ext": r"const uint8_t \*panel_{}_blec_ext\(",
}
# The Dial is told of a servo node's run as well (panel_supply.c).
OWN_LIVE = {"dial"}


def _clients() -> dict[str, dict[str, str]]:
    """The list: each client's name with the functions its line names."""
    text = (MAIN / "panel_blec.h").read_text(encoding="utf-8")
    m = re.search(r"#define PANEL_BLEC_CLIENTS\(X\)((?:.*\\\n)*.*)", text)
    lines = re.findall(r"X\(\w+,\s*(\w+),(.*?)\)", m[1].replace("\\\n", ""))
    return {name: {s: f for s, f in re.findall(r"\.(\w+) = (\w+)", slots)
                   if f != "NULL"} for name, slots in lines}


def _headers() -> dict[str, str]:
    """The header of each file that polls in the clients' task."""
    texts = {p.stem.removeprefix("panel_"): p.read_text(encoding="utf-8")
             for p in MAIN.glob("panel_*.h")}
    return {name: t for name, t in texts.items()
            if f"void panel_{name}_blec_poll(uint32_t now);" in t}


def test_every_clients_file_has_its_line():
    """A client that is written and not listed would never run."""
    assert len(_clients()) == 8
    assert set(_clients()) == set(_headers())


def test_a_line_names_every_function_its_client_declares():
    """A slot left out would leave the client without its settings."""
    clients = _clients()
    for name, header in _headers().items():
        want = {slot: re.search(r"panel_\w+", decl.format(name))[0]
                for slot, decl in SLOTS.items()
                if re.search(decl.format(name), header)}
        if name in OWN_LIVE:
            assert want.pop("set_live")
        assert clients[name] == want, name


def test_every_clients_frame_function_is_called():
    """Its arguments are its own, so the frame loop calls it by name."""
    frame = (MAIN / "panel_frame.c").read_text(encoding="utf-8")
    for name, header in _headers().items():
        if f"void panel_{name}_frame(" in header:
            assert f"panel_{name}_frame(" in frame, name


def test_client_calls_name_every_function_of_the_list():
    """A slot CLIENT_CALLS leaves out is a chain the graph does not follow."""
    code = (MAIN / "panel_blec.c").read_text(encoding="utf-8")
    callers = {}
    for m in re.finditer(r"^\w[^;{}]*?\b(\w+)\((?!\()[^;{}]*\)\n\{(.*?)^\}",
                         code,
                         re.S | re.M):
        for slot in re.findall(r"k_clients\[\w+\]\.(\w+)\(", m[2]):
            assert callers.setdefault(m[1], slot) == slot, m[1]
    clients = _clients()
    every = {"boot": "start", "poll": "blec_poll", "event": "blec_event",
             "step": "blec_step", "publish": "blec_publish"}
    want = {caller: tuple(f"panel_{n}_{every[slot]}" for n in clients)
            if slot in every else tuple(s[slot] for s in clients.values()
                                        if slot in s)
            for caller, slot in callers.items()}
    assert set(callers.values()) == set(every) | set(SLOTS)
    assert sc.CLIENT_CALLS == want
