/**
 * @file
 * @brief The Hitec programmer's model (shared/bench/hitec_prog.c) where the
 *         bench stops: a STOP during READ ALL, a switch to SAFE at the bench
 *         alone, an ABORT, a lost link, a panel that starts again with the port
 *         held (the IOmcu's failsafe latched, CLEAR refused UNSAFE, ARM refused
 *         while the port is held), a port another session opened, an IOmcu that
 *         does not trust the heartbeat, an arm asked while the port is held,
 *         and a transaction that never ends.
 *
 * ARM is refused while a port is held; after LEAVE or RELEASE PORT the switch
 * to ARMED clears the failsafe and CONNECT runs again.  Only a LEAVE ended in
 * PWM is counted (hitec_prog_leaves()), RELEASE PORT never.  The rig is
 * hitec_prog_rig.h.
 *
 *
 * SPDX-License-Identifier: MIT
 */
#include "hitec_prog_rig.h"
#include "link_pages_hitec.h"

/* A D485HW connected, and READ ALL @p regs registers in. */
static void reading(unsigned regs)
{
    unsigned done = 0, total = 0;

    servo_d485();
    connected();
    CHECK_EQ(hitec_prog_read(model()), HITEC_PROG_MSG_NONE);
    for (unsigned i = 0; i < 20000u; ++i) {
        pms();
        if (hitec_prog_progress(model(), &done, &total) && done >= regs) {
            break;
        }
    }
    CHECK_EQ(pstate(), HITEC_PROG_READING);
    CHECK(done >= regs && done < total);
}

/* After the port went back to PWM: ARM clears the latch and the failsafe,
 * DISARM, and CONNECT reads the servo again. */
static void arm_and_again(void)
{
    CHECK(!hitec_prog_port_taken(&g_f.rd));
    CHECK(arm());
    CHECK(g_safe);
    CHECK(!g_stopped);
    disarm();
    prun(50u);
    connected();
    CHECK_EQ(msg(), HITEC_PROG_MSG_READ);
}

TEST_CASE(a_stop_during_read_all_cuts_holds_the_port_and_leave_frees_it)
{
    unsigned cmds;

    rig();
    reading(5u);
    press_stop();
    until(HITEC_PROG_HELD);
    CHECK_EQ(msg(), HITEC_PROG_MSG_STOPPED);
    CHECK(hitec_prog_stopped(model()));
    /* Held, the pin released, the port this panel's. */
    CHECK_EQ(hitec_port_state(&g_port), LINK_HITEC_OPEN);
    CHECK(hitec_prog_holds_port(model()));
    CHECK(hitec_prog_port_taken(&g_f.rd));
    /* CLEAR and READ ALL: refused here, nothing sent, while the STOP is
     * latched. */
    cmds = g_cmds;
    CHECK_EQ(hitec_prog_clear(model()), HITEC_PROG_MSG_STOP_LATCHED);
    CHECK_EQ(hitec_prog_read(model()), HITEC_PROG_MSG_STOP_LATCHED);
    prun(100u);
    CHECK_EQ(g_cmds, cmds);
    /* ARM is refused while the port is held. */
    CHECK(!arm());
    CHECK_EQ(g_arm_refused, 1u);
    CHECK(g_stopped);
    /* LEAVE: the D series reboot is refused by the STOPPED port, CLOSE is
     * taken. */
    CHECK_EQ(hitec_prog_leave(model()), HITEC_PROG_MSG_NONE);
    until(HITEC_PROG_PWM);
    CHECK_EQ(msg(), HITEC_PROG_MSG_LEFT);
    CHECK_EQ(hitec_port_state(&g_port), LINK_HITEC_FREE);
    arm_and_again();
}

TEST_CASE(a_switch_to_safe_at_the_bench_stops_and_clear_goes_on_reading)
{
    rig();
    reading(8u);
    disarm();
    until(HITEC_PROG_HELD);
    CHECK_EQ(msg(), HITEC_PROG_MSG_STOPPED);
    CHECK(hitec_prog_stopped(model()));
    /* No latch here: CLEAR is sent and taken, and the read starts over
     * with the supply still on. */
    CHECK_EQ(hitec_prog_clear(model()), HITEC_PROG_MSG_NONE);
    CHECK_EQ(pstate(), HITEC_PROG_CLEARING);
    until(HITEC_PROG_READING);
    CHECK_EQ(msg(), HITEC_PROG_MSG_CLEARED);
    CHECK(!hitec_prog_stopped(model()));
    until(HITEC_PROG_HELD);
    CHECK_EQ(msg(), HITEC_PROG_MSG_READ);
    CHECK_EQ(hitec_prog_model(model())->model, HITEC_MODEL_D485HW);
}

TEST_CASE(on_the_carriers_fixed_supply_clear_goes_on_reading_too)
{
    /* The ports' own 5V reads on, with no reading of it: the servo is
     * still powered, and CLEAR reads on without a new entry. */
    rig();
    g_fixed = true;
    reading(8u);
    disarm();
    until(HITEC_PROG_HELD);
    CHECK_EQ(msg(), HITEC_PROG_MSG_STOPPED);
    CHECK_EQ(hitec_prog_clear(model()), HITEC_PROG_MSG_NONE);
    for (unsigned i = 0; i < 20000u && pstate() == HITEC_PROG_CLEARING;
         ++i) {
        pms();
    }
    CHECK_EQ(pstate(), HITEC_PROG_READING);
    until(HITEC_PROG_HELD);
    CHECK_EQ(msg(), HITEC_PROG_MSG_READ);
}

TEST_CASE(clear_with_no_stop_is_refused_busy)
{
    rig();
    servo_d485();
    connected();
    CHECK_EQ(hitec_prog_clear(model()), HITEC_PROG_MSG_BUSY);
}

TEST_CASE(abort_during_read_all_keeps_the_port_and_read_all_runs_again)
{
    rig();
    reading(4u);
    hitec_prog_abort(model());
    until(HITEC_PROG_HELD);
    CHECK_EQ(msg(), HITEC_PROG_MSG_ABORTED);
    CHECK(hitec_prog_holds_port(model()));
    CHECK(hitec_prog_in_mode(model()));
    CHECK_EQ(hitec_prog_read(model()), HITEC_PROG_MSG_NONE);
    until(HITEC_PROG_HELD);
    CHECK_EQ(msg(), HITEC_PROG_MSG_READ);
}

TEST_CASE(abort_during_the_entry_keeps_the_port_for_leave)
{
    rig();
    servo_d485();
    CHECK_EQ(hitec_prog_connect(model()), HITEC_PROG_MSG_NONE);
    until(HITEC_PROG_ENTERING);
    hitec_prog_abort(model());
    until(HITEC_PROG_HELD);
    CHECK_EQ(msg(), HITEC_PROG_MSG_ABORTED);
    CHECK(!hitec_prog_in_mode(model()));
    /* READ ALL needs the entry: refused. */
    CHECK_EQ(hitec_prog_read(model()), HITEC_PROG_MSG_NOT_IN_MODE);
    CHECK_EQ(hitec_prog_leave(model()), HITEC_PROG_MSG_NONE);
    until(HITEC_PROG_PWM);
    CHECK_EQ(hitec_port_state(&g_port), LINK_HITEC_FREE);
}

TEST_CASE(a_link_lost_during_read_all_leaves_a_port_to_release)
{
    unsigned offs, ons;

    rig();
    reading(6u);
    link_silent();
    prun(20u);
    CHECK_EQ(pstate(), HITEC_PROG_DOWN);
    CHECK(!hitec_prog_port_taken(&g_f.rd));
    prun(500u);
    link_back();
    until(HITEC_PROG_OTHER);
    CHECK_EQ(msg(), HITEC_PROG_MSG_HELD_OTHER);
    CHECK_EQ(hitec_prog_message(model())->arg, CH);
    /* The port is held, by no session of this panel. */
    CHECK(hitec_prog_port_taken(&g_f.rd));
    CHECK(!hitec_prog_in_mode(model()));
    CHECK(!arm());
    CHECK_EQ(hitec_prog_connect(model()), HITEC_PROG_MSG_HELD_OTHER);
    CHECK_EQ(hitec_prog_read(model()), HITEC_PROG_MSG_HELD_OTHER);
    CHECK_EQ(hitec_prog_clear(model()), HITEC_PROG_MSG_HELD_OTHER);
    /* RELEASE PORT: CLOSE, which the page takes without the heartbeat;
     * the supply stays as it is. */
    offs = g_hw.offs;
    ons = g_hw.ons;
    CHECK_EQ(hitec_prog_release(model()), HITEC_PROG_MSG_NONE);
    CHECK_EQ(pstate(), HITEC_PROG_RELEASING);
    until(HITEC_PROG_PWM);
    CHECK_EQ(msg(), HITEC_PROG_MSG_RELEASED);
    CHECK_EQ(hitec_prog_message(model())->arg, CH);
    CHECK_EQ(hitec_port_state(&g_port), LINK_HITEC_FREE);
    CHECK_EQ(g_hw.offs, offs);
    CHECK_EQ(g_hw.ons, ons);
    arm_and_again();
}

/* After a panel restart with the port held,
 * the IOmcu's failsafe is latched; CLEAR is refused UNSAFE and ARM, which
 * clears the failsafe, is refused while the port is held.  RELEASE PORT
 * frees it, and the switch to ARMED works. */
TEST_CASE(a_panel_restart_with_the_port_held_releases_then_arms)
{
    uint32_t outs;

    rig();
    servo_d485();
    connected();
    panel_restart();
    until(HITEC_PROG_OTHER);
    CHECK(hitec_prog_port_taken(&g_f.rd));
    /* The page's CLEAR is refused UNSAFE: the heartbeat is not trusted. */
    outs = g_outs;
    CHECK_EQ(hitec_link_clear(&g_l, CH, 9000u), HITEC_LINK_START_OK);
    for (unsigned i = 0; i < 5000u && g_outs == outs; ++i) {
        pms();
    }
    CHECK_EQ(g_out.kind, HITEC_LINK_OUT_REFUSED);
    CHECK_EQ(g_out.refusal, LINK_HITEC_REF_UNSAFE);
    CHECK_EQ(g_out.id, 9000u);
    CHECK(!arm());
    CHECK_EQ(g_arm_refused, 1u);
    CHECK(!g_safe);
    /* RELEASE PORT. */
    CHECK_EQ(hitec_prog_release(model()), HITEC_PROG_MSG_NONE);
    until(HITEC_PROG_PWM);
    CHECK_EQ(msg(), HITEC_PROG_MSG_RELEASED);
    CHECK(g_hw.v.on);
    arm_and_again();
}

TEST_CASE(a_port_another_session_opened_is_released_with_the_supply_as_is)
{
    hitec_link_outcome_t out;
    unsigned sets;

    rig();
    /* The link module's own OPEN, not the model's: the bench console's
     * session as far as the model can tell. */
    out = open_as(CH, HITEC_D, HITEC_DRIVE_OPEN_DRAIN);
    CHECK_EQ(out.kind, HITEC_LINK_OUT_DONE);
    until(HITEC_PROG_OTHER);
    CHECK(!hitec_prog_series_set(model(), 7u));
    CHECK(hitec_prog_series_set(model(), HITEC_CLASSIC));
    CHECK(hitec_prog_series_set(model(), HITEC_D));
    CHECK_EQ(hitec_prog_port(model()), CH);
    CHECK_EQ(hitec_prog_leave(model()), HITEC_PROG_MSG_HELD_OTHER);
    sets = g_hw.sets;
    CHECK_EQ(hitec_prog_release(model()), HITEC_PROG_MSG_NONE);
    /* A second while the first runs. */
    CHECK_EQ(hitec_prog_release(model()), HITEC_PROG_MSG_BUSY);
    until(HITEC_PROG_PWM);
    CHECK_EQ(msg(), HITEC_PROG_MSG_RELEASED);
    CHECK_EQ(g_hw.sets, sets);
    /* No port held: nothing to release. */
    CHECK_EQ(hitec_prog_release(model()), HITEC_PROG_MSG_BUSY);
}

TEST_CASE(an_iomcu_that_does_not_trust_the_heartbeat_refuses_connect_unsafe)
{
    rig();
    servo_d485();
    g_safe = false;
    prun(20u);
    CHECK_EQ(hitec_prog_connect(model()), HITEC_PROG_MSG_NONE);
    until(HITEC_PROG_PWM);
    CHECK_EQ(msg(), HITEC_PROG_MSG_UNSAFE);
    CHECK_EQ(hitec_port_state(&g_port), LINK_HITEC_FREE);
    CHECK_EQ(g_hw.takes, 0u);
    /* The switch to ARMED clears it. */
    arm_and_again();
}

TEST_CASE(an_arm_asked_while_the_port_is_held_refuses_read_all)
{
    rig();
    servo_d485();
    connected();
    hitec_prog_bench_armed(model(), true);
    CHECK_EQ(hitec_prog_read(model()), HITEC_PROG_MSG_NEED_DISARM);
    /* LEAVE sends nothing to the servo that moves it: taken. */
    CHECK_EQ(hitec_prog_leave(model()), HITEC_PROG_MSG_NONE);
    until(HITEC_PROG_PWM);
    hitec_prog_bench_armed(model(), false);
}

TEST_CASE(a_transaction_that_never_ends_is_ended_and_the_port_stays_held)
{
    rig();
    reading(3u);
    g_drv.hang = true;
    for (unsigned i = 0; i < HITEC_PROG_RUN_MS + 10000u
                         && pstate() == HITEC_PROG_READING;
         ++i) {
        pms();
    }
    CHECK_EQ(pstate(), HITEC_PROG_HELD);
    CHECK(msg() != HITEC_PROG_MSG_NONE && msg() != HITEC_PROG_MSG_READ);
    CHECK(hitec_prog_port_taken(&g_f.rd));
    g_drv.hang = false;
    g_drv.busy = false;
    CHECK_EQ(hitec_prog_leave(model()), HITEC_PROG_MSG_NONE);
    until(HITEC_PROG_PWM);
    CHECK_EQ(hitec_port_state(&g_port), LINK_HITEC_FREE);
}

/* hitec_prog_leaves(), which the SERVO screen's restore question follows:
 * a LEAVE ended in PWM counts once, D series and classic; nothing counts
 * before its end.  RELEASE PORT, of the port a lost link or a panel
 * restart leaves held and of one another session opened, counts none. */
TEST_CASE(only_a_leave_ended_in_pwm_is_counted)
{
    for (int series = 0; series < 2; ++series) {
        rig();
        if (series != 0) {
            servo_hs5645();
            CHECK(hitec_prog_series_set(model(), HITEC_CLASSIC));
        } else {
            servo_d485();
        }
        connected();
        CHECK_EQ(hitec_prog_leave(model()), HITEC_PROG_MSG_NONE);
        prun(5u);
        CHECK_EQ(hitec_prog_leaves(model()), 0u);
        until(HITEC_PROG_PWM);
        CHECK_EQ(msg(), HITEC_PROG_MSG_LEFT);
        CHECK_EQ(hitec_prog_leaves(model()), 1u);
    }

    for (int restart = 0; restart < 2; ++restart) {
        rig();
        servo_d485();
        connected();
        if (restart != 0) {
            panel_restart();
        } else {
            link_silent();
            prun(500u);
            link_back();
        }
        until(HITEC_PROG_OTHER);
        CHECK_EQ(hitec_prog_release(model()), HITEC_PROG_MSG_NONE);
        until(HITEC_PROG_PWM);
        CHECK_EQ(msg(), HITEC_PROG_MSG_RELEASED);
        CHECK_EQ(hitec_prog_leaves(model()), 0u);
    }

    rig();
    (void)open_as(CH, HITEC_D, HITEC_DRIVE_OPEN_DRAIN);
    until(HITEC_PROG_OTHER);
    CHECK_EQ(hitec_prog_release(model()), HITEC_PROG_MSG_NONE);
    until(HITEC_PROG_PWM);
    CHECK_EQ(msg(), HITEC_PROG_MSG_RELEASED);
    CHECK_EQ(hitec_prog_leaves(model()), 0u);
}

/* What ends a start: an error, an OFF of a supply asked at the panel, or an
 * error whose OFF is counted too, which the page puts down to the error. */
enum { BY_ERROR, BY_OFF, BY_BOTH, CAUSES };

static void cut_by(int by)
{
    g_errors += by != BY_OFF ? 1u : 0u;
    g_offs += by != BY_ERROR ? 1u : 0u;
    hitec_link_error(&g_l);
}

/* An error or an OFF after CONNECT's tap, at each ms until the page took the
 * OPEN: no port is taken and nothing is switched on.  A tap after it
 * connects. */
static unsigned cut_after_the_tap(int by)
{
    unsigned n = 0u;

    for (unsigned at = 0u;; ++at) {
        rig_at(SUPPLY_READY, false);
        servo_d485();
        CHECK_EQ(hitec_prog_connect(model()), HITEC_PROG_MSG_NONE);
        prun(at);
        if (hitec_port_state(&g_port) != LINK_HITEC_FREE) {
            break;
        }
        cut_by(by);
        prun(2000u);
        if (g_hw.ons != 0u || hitec_port_state(&g_port) != LINK_HITEC_FREE
            || msg() != (by == BY_OFF ? HITEC_PROG_MSG_OFF_ASKED
                                      : HITEC_PROG_MSG_ERROR)) {
            T_FAIL("at %ums: %u ONs, port %d, message %u", at, g_hw.ons,
                   (int)hitec_port_state(&g_port), (unsigned)msg());
        }
        CHECK_EQ(hitec_prog_state(model()), HITEC_PROG_PWM);
        ++n;
        connected();
        CHECK_EQ(msg(), HITEC_PROG_MSG_READ);
    }
    return n;
}

TEST_CASE(an_error_or_an_off_after_the_tap_opens_no_port)
{
    for (int by = 0; by < CAUSES; ++by) {
        CHECK(cut_after_the_tap(by) >= 2u);
    }
}

/* An OFF once the page took the OPEN and before the entry: the entry, which
 * switches the supply on, is not asked, and the port waits for LEAVE. */
TEST_CASE(an_off_before_the_entry_switches_nothing_on)
{
    rig_at(SUPPLY_READY, false);
    servo_d485();
    CHECK_EQ(hitec_prog_connect(model()), HITEC_PROG_MSG_NONE);
    while (hitec_port_state(&g_port) == LINK_HITEC_FREE) {
        prun(1u);
    }
    CHECK_EQ(hitec_prog_state(model()), HITEC_PROG_OPENING);
    cut_by(BY_OFF);
    prun(2000u);
    CHECK_EQ(g_hw.ons, 0u);
    CHECK_EQ(msg(), HITEC_PROG_MSG_OFF_ASKED);
    CHECK_EQ(hitec_prog_leave(model()), HITEC_PROG_MSG_NONE);
    until(HITEC_PROG_PWM);
}

/* CONNECT's port is another one by the time the control task carries it out:
 * the page names it, the port is free, and the next CONNECT goes. */
TEST_CASE(a_connect_whose_port_moved_says_so_and_the_next_one_goes)
{
    rig_at(SUPPLY_READY, false);
    servo_d485();
    g_moved = true;
    CHECK_EQ(hitec_prog_connect(model()), HITEC_PROG_MSG_NONE);
    prun(2000u);
    g_moved = false;
    CHECK_EQ(msg(), HITEC_PROG_MSG_MOVED);
    CHECK_EQ(g_hw.ons, 0u);
    CHECK_EQ(hitec_prog_state(model()), HITEC_PROG_PWM);
    CHECK(!hitec_prog_holds_port(model()));
    connected();
    CHECK_EQ(msg(), HITEC_PROG_MSG_READ);
}

/* The OPEN carries the port the feed names, with its pin where known. */
TEST_CASE(a_connect_carries_the_port_it_was_pressed_for)
{
    for (uint8_t node = 0u; node <= 3u; node = (uint8_t)(node + 3u)) {
        rig_at(SUPPLY_READY, false);
        servo_d485();
        g_node = node;
        prun(100u);
        connected();
        CHECK_EQ(g_open_at.node, node);
        CHECK_EQ(g_open_at.port, node != 0u ? 0u : CH + 1u);
        CHECK_EQ(g_open_at.pin, PIN);
    }
    g_node = 0u;
}

int main(void)
{
    RUN(an_error_or_an_off_after_the_tap_opens_no_port);
    RUN(an_off_before_the_entry_switches_nothing_on);
    RUN(a_stop_during_read_all_cuts_holds_the_port_and_leave_frees_it);
    RUN(a_switch_to_safe_at_the_bench_stops_and_clear_goes_on_reading);
    RUN(on_the_carriers_fixed_supply_clear_goes_on_reading_too);
    RUN(clear_with_no_stop_is_refused_busy);
    RUN(abort_during_read_all_keeps_the_port_and_read_all_runs_again);
    RUN(abort_during_the_entry_keeps_the_port_for_leave);
    RUN(a_link_lost_during_read_all_leaves_a_port_to_release);
    RUN(a_panel_restart_with_the_port_held_releases_then_arms);
    RUN(a_port_another_session_opened_is_released_with_the_supply_as_is);
    RUN(an_iomcu_that_does_not_trust_the_heartbeat_refuses_connect_unsafe);
    RUN(an_arm_asked_while_the_port_is_held_refuses_read_all);
    RUN(a_transaction_that_never_ends_is_ended_and_the_port_stays_held);
    RUN(only_a_leave_ended_in_pwm_is_counted);
    RUN(a_connect_whose_port_moved_says_so_and_the_next_one_goes);
    RUN(a_connect_carries_the_port_it_was_pressed_for);
    return test_summary("hitec_prog_safe");
}
