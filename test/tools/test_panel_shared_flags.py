# SPDX-License-Identifier: MIT
"""The flags the panel's tasks share, and who asks them (firmware/panel).

No host test compiles this code.  The compiler may keep an old copy of a plain
or volatile variable another task writes, so the source is held to the rule.
A gate that nobody asks holds nothing back: the places that must ask the
Bluetooth key store's are held here as well.
"""

import re
from pathlib import Path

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


def test_the_receiver_map_and_its_number_go_together():
    """A reading of the outputs carries a new number, the map read its own."""
    poll = _code(MAIN / "panel_poll.c")
    assert len(re.findall(r"s_outputs_read\s*=\s*\*r;", poll)) == 1
    assert re.search(r"s_outputs_read\s*=\s*\*r;\s*s_outputs_read\.number\s*=\s*"
                     r"rx_pass_rebound\(\);", poll)
    rx = _code(MAIN / "panel_rx.c")
    assert "rx_pass_map_poll(" not in rx
    assert re.search(r"rx_pass_link_take\(&s_rxp_link, map\);.*?"
                     r"rx_pass_link_ask\(&s_rxp_link, cmd, cport, cbus, map,",
                     rx, re.S)


def test_flags_read_by_another_task_are_atomic():
    """One flash writer at a time, the IOmcu's minor, the last loss notice."""
    header = " ".join(_code(p) for p in sorted(MAIN.glob("*.h")))
    for name in ("s_artbusy", "s_far_minor", "s_pump_notice", "s_pumps",
                 "s_outputs_lost", "s_supply_port_on"):
        assert re.search(rf"extern\s+atomic_\w+\s+{name}\s*;", header), name


def test_touch_producer_stays_in_the_control_task():
    """`s_tq_tx` is a plain struct: only the control task's files name it."""
    users = {p.name for p in _sources() if "s_tq_tx" in _code(p)}
    assert users == {"main.c", "panel_touch.h", "panel_arm.c",
                     "panel_control.c", "panel_supply.c"}


# What a header of main says of a variable other files use: one task's own, or
# who writes it, who reads it and what stands between them.
_OWNER = re.compile(
    r"\b(Control task|Render loop) only\."
    r"|\bControl task; bring-up before the task starts\."
    r"|\bConstant\."
    r"|\b(Queue|Mutex), made before the tasks start\b"
    r"|\bbefore the tasks start, read by\b"
    r"|\b([Ww]ritten|Set|Claimed)\b.*\b(by|once by)\b.*"
    r"(atomics?\b|s_\w+_lock|handed over by|plain\b)")


def _unowned(text: str) -> list[str]:
    """The extern variables of a header whose comment names no task."""
    return [m[2] for m in re.finditer(
        r"(?:/\*\*((?:(?!\*/).)*)\*/\n)?extern\s(?!\"C\")[^;(]*?"
        r"(\w+)(?:\[[^\]]*\])*;", text, flags=re.S)
        if not _OWNER.search(re.sub(r"\s*\n \*\s*", " ", m[1] or ""))]


def test_a_shared_variable_names_its_tasks():
    """Every variable a header of main shares says whose it is."""
    bad = [f"{p.name}: {name}" for p in sorted(MAIN.glob("*.h"))
           for name in _unowned(p.read_text(encoding="utf-8"))]
    assert bad == []


def test_a_variable_without_an_owner_is_found():
    """A bare extern and one with a brief alone are named; an owned one not."""
    assert _unowned("extern int s_a;\n"
                    "/** @brief The b. */\nextern bool s_b[4];\n"
                    "/** @brief The c.  Control task only. */\n"
                    "extern int s_c;\n"
                    "/**\n * @brief The d.\n *\n * Written by the render "
                    "loop, read by the\n * control task; atomic.\n */\n"
                    "extern atomic_uint s_d;\n") == ["s_a", "s_b"]


def test_an_outage_is_begun_and_ended_by_the_control_task():
    """The render loop reads the outage and marks its own number alone."""
    writers = {p.name for p in _sources() if re.search(
        r"link_outage_(begin|end|restart)\(&s_link_outage", _code(p))}
    assert writers == {"panel_poll.c", "panel_update.c"}
    for p in _sources():
        assert not re.search(r"s_link_outage\s*\.", _code(p)), p.name
    frame = _code(MAIN / "panel_frame.c")
    assert re.findall(r"outage_shown = (\S+);", frame) \
        == ["0", "out.number", "outage.number"]


def _function(name: str, file: str) -> str:
    """The body of a function in a file of the panel, without comments."""
    code = _code(MAIN / file)
    m = re.search(rf"^[\w\s\*\(\)]*\b{name}\([^;{{]*\)\s*\{{(.*?)^\}}", code,
                  flags=re.S | re.M)
    assert m, f"{name}() not found in {file}"
    return m[1]


def test_a_session_asks_for_a_running_pairing():
    """A session's start is refused, with the alert."""
    assert re.search(r"panel_ble_sec_writing\(\)[^;]*\{\s*control_alert\("
                     r"TR\(ALERT_PROG_PAIRING\)\)",
                     _function("prog_start_refused_upd", "panel_services.c"))


def test_every_command_is_judged_before_it_is_carried_out():
    """cmd_judge() before and after the pump; a refused ARM is answered."""
    facts = _function("cmd_facts", "panel_arm.c")
    for line in ("f.held = arming_held(&s_arm);",
                 "f.node_off_late = panel_srv_off_late();",
                 "f.programming = prog_or_node();",
                 "f.pairing = panel_ble_sec_writing();"):
        assert line in facts, line
    say = _function("arm_refused_say", "panel_arm.c")
    for verdict, alert in (("CMD_PAIRING", "ALERT_ARM_PAIRING"),
                           ("CMD_NODE_OFF_LATE", "SNODE_ARM_OFF_LATE")):
        assert re.search(rf"case {verdict}:\s*control_alert\(TR\({alert}\)\);",
                         say), verdict
    # The node's reason: no reading at all, or a setting it cannot read.
    assert re.search(r"case CMD_NO_METER:\s*control_alert\("
                     r"panel_pnode_unread\(\) \? TR\(ALERT_ARM_PNODE_UNREAD\)"
                     r"\s*: TR\(ALERT_ARM_PNODE\)\);", say)
    judge = _function("cmd_counts", "panel_arm.c")
    assert judge.index("cmd_first(pc, &f)") < judge.index("control_pump()") \
        < judge.index("after.now = cmd_counts_now();") \
        < judge.index("s_tq_tx.lost_notice") \
        < judge.index("cmd_judge(&f, &after)") \
        < judge.index("arming_refuse_ask(&s_arm,")
    assert "return v == CMD_GO;" in judge
    drain = _function("drain_commands", "panel_arm.c")
    gate = drain.index("if (!cmd_counts(&pc))")
    for act in ("apply_clear_cmd(", "servo_link_apply(", "apply_motor_cmd("):
        assert gate < drain.index(act), act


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


def test_what_drives_carries_the_errors_of_its_hold():
    """Every stamped command names the count, and it stands over a start."""
    flush = _function("flush_screen_commands", "panel_render.c")
    asks = re.findall(r"panel_cmd_t pc = \{(.*?)\};", flush, flags=re.S)
    assert len(asks) == 8
    assert all(".errors = before.errors" in ask for ask in asks)
    assert flush.index("send_cmd(&pc);") \
        < flush.index("before.errors = atomic_load(&s_errors_found);")
    assert "if (!waits && !run_span_on())" in flush
    assert "panel_snode_route(&sv, loss_gen, consumed," in flush
    counts = _function("cmd_counts_now", "panel_arm.c")
    assert "c.errors = atomic_load(&s_errors_found);" in counts
    assert "servo_link_apply(pc.servo, link_up, pc.stops + pc.errors);" \
        in _function("drain_commands", "panel_arm.c")
    assert "+ (uint32_t)atomic_load(&s_errors_found);" \
        in _function("servo_ctx_stop_count", "main.c")


def test_every_error_found_is_counted():
    """Also one that finds every output off, before anything else."""
    act = _function("error_act", "panel_supply.c")
    assert act.index("if (found || n > 0u)") < act.index("s_errors_found") \
        < act.index("supply_switch(false)")
    assert "error_act(error_sites_stop(&b), site, true);" \
        in _function("bench_error_stop", "panel_supply.c")
    for name, watch, site in (("card_faults_follow", "s_card_watch", "CARD"),
                              ("prog_faults_follow", "s_prog_watch", "PROG")):
        body = _function(name, "panel_supply.c")
        assert f"const bool found = count != {watch}.seen;" in body, name
        assert re.search(rf"LOG_SITE_{site},\s*found\);", body), name


def test_a_nodes_arm_is_held_to_the_stops_and_errors():
    """SERVO's on a node port, TEST's and SERVO NODE's."""
    assert "it.seq != panel_srv_stop_seq()" \
        in _function("panel_snode_blec", "panel_snode.c")
    for name in ("run_arm_poll", "safe_voids"):
        assert "seq != (uint32_t)atomic_load(&s_stop_seq)" \
            in _function(name, "panel_srv.c"), name
    # TEST's ARM goes back to its START, the others to the frame before.
    frame = _function("panel_srv_frame", "panel_srv.c")
    assert re.search(r"m\.seq = m\.req\.kind == \(uint8_t\)SRVN_REQ_ARM_RUN"
                     r" \? s_nt_seq : seq;", frame)
    assert "s_nt_seq = seq;" in _function("panel_srv_test_stamp",
                                          "panel_srv.c")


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
    for file, starts in (("panel_kst.c", 2), ("panel_hitec.c", 2),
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
    """An error and its cause in one reading; cmd_judge() holds the ARM."""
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


def test_a_programmers_start_goes_back_to_its_tap():
    """A programmer's start carries the errors and OFFs from before its tap.

    The feed brings the errors of the frame before, held still under a run,
    and the OFFs asked until now; the control task answers a start with an
    older count of either ERROR and drops one on its way when an error or an
    OFF comes.
    """
    step = _function("prog_asked_frame", "panel_render.c")
    assert re.search(r"cmd_asked_step\(&s_prog_asked, "
                     r"atomic_load\(&s_errors_found\),\s*run_span_on\(\)\);",
                     step)
    # Once a frame: before the services, and they before the touch events,
    # the flush and the screens' tick, where a hold ends.
    frame = _function("panel_frame_loop", "panel_frame.c")
    assert frame.count("prog_asked_frame();") == 1
    order = [frame.index(x) for x in (
        "prog_asked_frame();", "name##_ui_service();",
        "PROG_FAMILIES(PROG_UI)", "flush_screen_commands(stops_now);")]
    assert order == sorted(order)
    # KST's page is written last in a pass: asked again before each exchange.
    kst = _function("kst_link_service", "panel_kst.c")
    assert kst.index("for (") < kst.index("kst_cuts_follow();") \
        < kst.index("kst_link_next(")
    assert "kst_cuts_follow();" in _function("kst_commands",
                                             "panel_kst.c")
    for m, ui, name, src, take in (
            ("kst", "kst_ui_service", "kst_commands", "panel_kst.c", ""),
            ("hitec", "hitec_ui_service", "hitec_commands", "panel_hitec.c",
             "hitec_command"),
            ("esc", "esc_ui_service", "esc_commands", "panel_esc.c",
             "esc_command"),
            ("yge", "yge_ui_service", "yge_pass", "panel_yge.c",
             "yge_command")):
        feed = _function(ui, "panel_render.c")
        assert "feed.errors = s_prog_asked.asked;" in feed, m
        assert "feed.offs = prog_offs_asked();" in feed, m
        follow = _function("kst_cuts_follow" if m == "kst" else name, src)
        assert "static prog_cuts_t cuts;" in follow, m
        # The ESC wire and YGE share the request and the command's head.
        esc = m in ("esc", "yge")
        cut = (f"page_req_error(&s_{m}_link.req);" if esc
               else f"{m}_link_error(&s_{m}_link);")
        assert cut in follow, m
        assert follow.index("if (prog_cuts_moved(&cuts)) {") \
            < follow.index(cut), m
        judge = _function(take or name, src)
        late = r"prog_cmd_late\(&c->h" if esc \
            else rf"{m}_prog_cmd_late\(&?c(md)?"
        assert re.search(late + r",\s*"
                         r"atomic_load\(&s_errors_found\),\s*"
                         r"prog_offs_asked\(\)\)", judge), m
    now = _function("bench_now", "panel_rio_prog.c")
    assert "out->errors = (uint32_t)atomic_load(&s_errors_found);" in now
    assert "out->offs = prog_offs_asked();" in now
    esc = _function("esc_now", "panel_rio_prog.c")
    assert "out->errors = in->errors;" in esc
    assert "out->offs = in->offs;" in esc
    # What is counted: every supply a session can switch on, before the OFF
    # goes out; and what a link's pass compares.
    count = _function("prog_offs_asked", "panel_supply.c")
    for part in ("atomic_load(&s_supply_offs)", "atomic_load(&s_prog5v_offs)",
                 "panel_srv_offs()"):
        assert part in count
    moved = _function("prog_cuts_moved", "panel_supply.c")
    assert "now.errors != c->errors || now.offs != c->offs" in moved
    node = _function("panel_srv_frame", "panel_srv.c")
    assert node.index("atomic_fetch_add(&s_offs, 1u);") \
        < node.index("(void)xQueueSend(s_q, &m, 0);")
    # And the OFFs pressed on the node, as each of its frames is taken.
    event = _function("panel_srv_blec_event", "panel_srv.c")
    assert event.index("srv_node_event(&s_ctl, e, now);") \
        < event.index("atomic_store(&s_node_offs, srv_node_offs(&s_ctl));")
    offs = _function("panel_srv_offs", "panel_srv.c")
    for part in ("atomic_load(&s_offs)", "atomic_load(&s_node_offs)"):
        assert part in offs


def test_a_stick_run_hears_of_a_refused_ask():
    """The frame hands ESC STICK the refused ONs' count and the ARM's stamp."""
    apply = _function("apply_supply_cmd", "panel_supply.c")
    assert re.search(r"\} else \{[^}]*s_supply_ons_refused, 1u\);", apply)
    frame = _code(MAIN / "panel_frame.c")
    assert "esc_stick_panel_arm_refused(arm_refused_now);" in frame
    assert "esc_stick_panel_on_refused(atomic_load(&s_supply_ons_refused));" \
        in frame


def test_a_command_is_offered_and_dropped_by_cmd_queue():
    """send_cmd() and cmd_dropped() do what cmd_queue.c says, bit for bit."""
    send = _function("send_cmd", "panel_render.c")
    for bit, act in (
            ("LETS_GO", "atomic_fetch_add(&s_lets_go, 1u)"),
            ("DISARM", "atomic_store(&s_disarm_request, true);"),
            ("RELEASE", "servo_link_ask_release();"),
            ("HOLD", "servo_link_ask_hold();"),
            ("SUPPLY_OFF", "atomic_store(&s_supply_off_request, true);"),
            ("PROG_OFF", "atomic_store(&s_prog5v_off_request, true);"),
            ("ARM", "atomic_fetch_add(&s_arms_sent, 1u);")):
        part = send.split(f"if ((acts & CMDQ_OFFER_{bit}) != 0u) {{")[-1]
        assert act in part.split("}")[0], bit
    assert send.index("CMDQ_OFFER_ARM") < send.index("xQueueSend(")
    drop = _function("cmd_dropped", "panel_render.c")
    for bit, act in (
            ("ARM", "atomic_fetch_add(&s_arms_taken, 1u);"),
            ("SUPPLY", "atomic_fetch_add(&s_supply_ons_taken, 1u);"),
            ("PROG", "atomic_fetch_add(&s_psup_ons_taken, 1u);"),
            ("BINDING", "atomic_store(&s_outputs_lost, pc->outputs_seq);"),
            ("DISARM", "atomic_store(&s_disarm_request, true);")):
        part = drop.split(f"case CMDQ_DROP_{bit}:")[1]
        assert act in part.split("break;")[0], bit


def test_every_command_carries_the_pressed_stops_with_the_stops():
    """A command's words tell an operator's STOP from one of the bench's."""
    flush = _function("flush_screen_commands", "panel_render.c")
    assert flush.count(".stops = stops_now,") >= 8
    assert len(re.findall(r"\.stops = stops_now,\s*"
                          r"\.pressed = s_render_pressed,", flush)) \
        == flush.count(".stops = stops_now,")
    frame = _code(MAIN / "panel_frame.c")
    assert "s_render_pressed = pressed_now;" in frame


def test_a_pd_mini_switched_off_in_setup_is_read_until_it_is_off():
    """The status band's voltage of an output outlasts the switch in SETUP."""
    body = _function("supply_link_service", "panel_supply.c")
    assert ("if ((band_supply_page_in_use(&s_supply_link, w.en)"
            " || !supply_link_settled(&s_supply_link))"
            ) in " ".join(body.split())
