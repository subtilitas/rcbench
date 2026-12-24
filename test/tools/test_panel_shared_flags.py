# SPDX-License-Identifier: MIT
"""The flags the panel's tasks share, and who asks them (firmware/panel).

No host test compiles this code.  The compiler may keep an old copy of a plain
or volatile variable another task writes, so the source is held to the rule.
A gate that nobody asks holds nothing back: the places that must ask the
Bluetooth key store's are held here as well.
"""

import re
from pathlib import Path

import pytest

PANEL = Path(__file__).resolve().parents[2] / "firmware" / "panel"
MAIN = PANEL / "main"


def _code(path: Path) -> str:
    """A file's code without its comments."""
    text = path.read_text(encoding="utf-8")
    return re.sub(r"/\*.*?\*/|//[^\n]*", " ", text, flags=re.S)


def _sources() -> list[Path]:
    """The panel's own C files; the managed components are not its own."""
    tops = (MAIN, PANEL / "components")
    files = [p for top in tops for p in top.rglob("*.[ch]")]
    assert len(files) > 100
    return files


def test_no_volatile_flag():
    """`volatile` orders nothing between two tasks."""
    bad = [p.name for p in _sources() if re.search(r"\bvolatile\b", _code(p))]
    assert bad == []


def test_flags_read_by_another_task_are_atomic():
    """One flash writer at a time, the IOmcu's minor, the last loss notice."""
    header = _code(MAIN / "panel.h")
    for name in ("s_artbusy", "s_far_minor", "s_pump_notice", "s_pumps",
                 "s_outputs_lost", "s_supply_port_on"):
        assert re.search(rf"extern\s+atomic_\w+\s+{name}\s*;", header), name


def test_touch_producer_stays_in_the_control_task():
    """`s_tq_tx` is a plain struct: only the control task's files name it."""
    users = {p.name for p in _sources() if "s_tq_tx" in _code(p)}
    assert users == {"main.c", "panel.h", "panel_arm.c", "panel_control.c",
                     "panel_supply.c"}


def _function(name: str, file: str) -> str:
    """The body of a function in a file of the panel, without comments."""
    code = _code(MAIN / file)
    m = re.search(rf"^[\w\s\*\(\)]*\b{name}\([^;{{]*\)\s*\{{(.*?)^\}}", code,
                  flags=re.S | re.M)
    assert m, f"{name}() not found in {file}"
    return m[1]


@pytest.mark.parametrize(("name", "file", "alert"), [
    ("drain_commands", "panel_arm.c", "ALERT_ARM_PAIRING"),
    ("prog_start_refused_upd", "panel_services.c", "ALERT_PROG_PAIRING"),
])
def test_what_drives_asks_for_a_running_pairing(name, file, alert):
    """An ARM and a session's start are refused, with the alert."""
    assert re.search(rf"panel_ble_sec_writing\(\)[^;]*\{{\s*control_alert\("
                     rf"TR\({alert}\)\)", _function(name, file)), name


def test_an_on_is_judged_after_the_pump():
    """Both supplies' ONs meet cmd_on_judge(), the pairing among its facts."""
    assert "c.pairing = panel_ble_sec_writing();" \
        in _function("on_facts", "panel_supply.c")
    judge = _function("on_counts", "panel_supply.c")
    assert judge.index("on_facts(pc, line)") < judge.index("cmd_on_judge(&c)")
    assert re.search(r"case CMD_ON_PAIRING:\s*"
                     r"control_alert\(TR\(ALERT_ON_PAIRING\)\);", judge)
    assert "return v == CMD_ON_GO;" in judge
    for name, on in (("apply_supply_cmd", "supply_switch(true)"),
                     ("apply_prog5v_cmd", "prog_supply_link_ask_on(")):
        body = _function(name, "panel_supply.c")
        assert body.index("control_pump()") < body.index("if (on_counts(pc)") \
            < body.index(on), name


def test_a_session_is_claimed_before_the_pairing_is_read():
    """Each side publishes its claim, then reads the other's."""
    body = _function("prog_start_refused_upd", "panel_services.c")
    assert body.index("atomic_store(&s_prog_open, true)") \
        < body.index("panel_ble_sec_writing()")
    assert "fw_c6_prog_release(" in body
    body = _function("keys_claim", "panel_srv.c")
    assert body.index("panel_ble_sec_hold(true)") \
        < body.index("panel_ble_sec_quiet()")


def test_the_quiet_bench_asks_everything_that_drives():
    """ARM, the node, the supplies, a port's supply and a programmer."""
    quiet = _function("panel_ble_sec_quiet", "panel_ble_sec.c")
    for ask in ("arm_live_or_coming()", "panel_pair_node_live()",
                "supplies_live_or_coming()", "!atomic_load(&s_prog_open)"):
        assert ask in quiet, ask
    supplies = _function("supplies_live_or_coming", "panel_render.c")
    assert "atomic_load(&s_supply_port_on)" in supplies


def test_every_session_start_asks():
    """Each programmer's start, on a port of the bench and on a node's."""
    for file, starts in (("panel_services.c", 2), ("panel_hitec.c", 2),
                         ("panel_esc.c", 2), ("panel_yge.c", 2)):
        calls = _code(MAIN / file).count("prog_start_refused_upd()")
        assert calls == starts, file


def test_a_run_on_the_node_is_live_at_once():
    """panel_pair_node_live() does not wait for the next pass."""
    assert "atomic_store(&s_node_live" in _function("panel_pair_arm_run",
                                                    "panel_pair.c")


def test_the_key_store_is_wrapped():
    """The host sets its store callbacks anew at each sync."""
    cmake = (MAIN / "CMakeLists.txt").read_text(encoding="utf-8")
    assert re.search(r'^\s*"-Wl,--wrap=ble_store_config_init"\)', cmake, re.M)
    wrap = _function("__wrap_ble_store_config_init", "panel_ble_sec.c")
    for line in ("store_write_cb = store_write;",
                 "store_delete_cb = store_delete;"):
        assert line in wrap
    for name in ("store_write", "store_delete"):
        assert "if (store_may_write())" in _function(name, "panel_ble_sec.c")


def test_safe_node_does_not_wait_in_the_queue():
    """SETUP's SAFE is served before the Bluetooth task's queue."""
    poll = _function("panel_srv_blec_poll", "panel_srv.c")
    assert poll.index("safe_service(now)") < poll.index("xQueueReceive(")
    assert "atomic_fetch_add(&s_safe_asks" in _function("panel_srv_frame",
                                                        "panel_srv.c")


def test_an_off_the_node_did_not_take_holds_every_arm():
    """Before the clear and the arm; an error and its cause in one reading."""
    take = _code(MAIN / "panel_arm.c")
    gate = take.index("if (arms && panel_srv_off_late())")
    assert "arming_refuse_ask(&s_arm, ask);" in take[gate:gate + 200]
    assert take.index("if (arms && arming_held(&s_arm))") < gate \
        < take.index("if (pc.kind == PANEL_CMD_CLEAR)")
    publish = _function("panel_srv_blec_publish", "panel_srv.c")
    assert publish.index("atomic_store(&s_off_late,") \
        < publish.index("s_err_pub = errs;")
    errors = _function("panel_srv_errors", "panel_srv.c")
    assert errors.index("s_err_seen = s_err_pub;") \
        < errors.index("s_errs_seen = ")
    alert = _function("panel_srv_alert", "panel_srv.c")
    assert "srv_err_pick(&seen, &s_errs_seen)" in alert
    assert "srv_off_late_line(late, sizeof(late), s_err_seen.off_err)" in alert


def test_a_test_whose_arm_is_not_taken_ends():
    """TEST waits for no card the controller never asked for."""
    poll = _function("run_arm_poll", "panel_srv.c")
    refused = poll[poll.index("if (!srvn_req_apply("):]
    assert "run_arm_tell(false);" in refused


def test_a_session_on_the_node_hears_of_a_late_off():
    """Both node halves refuse what switches a port's power on."""
    assert "out->off_late = panel_srv_off_late();" \
        in _function("bench_now", "panel_rio_prog.c")
    assert "out->off_late = in->off_late;" \
        in _function("esc_now", "panel_rio_prog.c")
