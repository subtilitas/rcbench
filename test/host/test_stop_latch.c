/**
 * @file test_stop_latch.c
 * @brief The panel's STOP as an emergency stop: one touch latches it, a hold
 * of 2s on one unbroken contact asks for the reset, and the reset machine
 * walks LATCHED, HOLD_DONE, ASKING, CONFIRMED, RESUMED, CLEAR_WRITTEN and
 * UNLATCHED.  The machine's states and times: which hold counts, the 500ms
 * floor from the STOP, the events' age and the clock's wrap.  What the reset
 * waits for and gives back is in test_stop_latch_confirm.c.
 *
 * Cases:
 * - a_touch_latches_and_withholds_the_heartbeat
 * - an_arm_is_refused_while_the_stop_stands
 * - a_stop_from_the_far_end_still_clears_with_an_arm
 * - the_reset_walks_every_state_in_order
 * - a_hold_ending_1899ms_after_the_stop_is_refused_and_1900ms_runs
 * - a_stop_after_the_hold_began_refuses_it
 * - a_contact_break_during_the_hold_refuses_it
 * - a_break_in_the_hold_counted_after_it_sends_the_reset_back
 * - a_finger_leaving_after_the_hold_lets_the_reset_finish
 * - a_stop_from_any_state_goes_back_to_latched
 * - a_hold_before_the_confirmation_restarts_nothing
 * - the_floor_counts_from_the_pass_that_saw_the_stop
 * - the_floor_starts_again_with_a_later_stop
 * - a_stop_the_count_did_not_show_latches_and_starts_the_floor
 * - an_error_sends_a_reset_back_and_changes_nothing_latched
 * - the_hold_and_the_bound_hold_across_the_millisecond_wrap
 * - a_stop_24_86_days_after_the_last_is_reset_by_its_hold
 * - a_contact_break_24_86_days_back_refuses_no_hold
 * - an_event_is_kept_for_60000_ms
 * - a_stop_standing_24_86_days_is_reset_by_one_hold
 * - a_refused_hold_is_reported_in_its_pass
 * - a_restart_comes_up_unlatched
 * - the_counts_at_the_start_are_no_events
 * - a_latch_released_some_other_way_is_no_latch
 * - a_break_long_after_the_stop_refuses_the_hold_around_it
 * - a_finger_leaving_as_the_hold_completes_lets_the_reset_go_on
 * - null_is_harmless
 *
 * SPDX-License-Identifier: MIT
 */

#include <string.h>

#include "greatest.h"
#include "link_pages_status.h"

#include "ui_text.h"

#include "stop_latch_rig.h"

TEST_CASE(a_touch_latches_and_withholds_the_heartbeat)
{
    start(1000u);
    CHECK_EQ(stop_latch_state(&l), STOP_LATCH_UNLATCHED);
    CHECK(arming_heartbeat(&a, 1000u));
    touch_stop(1000u);
    CHECK_EQ(stop_latch_state(&l), STOP_LATCH_LATCHED);
    CHECK(arming_held(&a));
    CHECK(arming_stopped(&a));
    CHECK(!arming_heartbeat(&a, 1000u));
    /* Time alone releases nothing, and nothing is read. */
    for (uint32_t t = 1000u; t <= 61000u; t += 500u) {
        CHECK_EQ(pass(t), STOP_LATCH_NONE);
        CHECK(arming_held(&a));
        CHECK(!arming_heartbeat(&a, t));
    }
    CHECK_EQ(w.reads, 0);
}

TEST_CASE(an_arm_is_refused_while_the_stop_stands)
{
    start(0u);
    touch_stop(100u);
    arming_request_arm(&a, 200u);
    CHECK(arming_held(&a));
    CHECK(arming_stopped(&a));
    CHECK(!arming_heartbeat(&a, 200u));
    /* Past the settle and any wait: nothing arms. */
    for (uint32_t t = 200u; t <= 2000u; t += 5u) {
        arming_touch_seen(&a, t);
        arming_line_nobody(&a);
        CHECK(arming_step(&a, t) != ARMING_ACT_ARM);
    }
    CHECK(!a.armed);
    arming_request_arm_roles(&a, 2000u, 0x01u);
    CHECK_EQ(arming_roles(&a), 0u);
}

TEST_CASE(a_stop_from_the_far_end_still_clears_with_an_arm)
{
    start(0u);
    arming_stop_from_far_end(&a);
    CHECK(arming_stopped(&a));
    CHECK(!arming_held(&a));
    /* The far end's own stop may be the emergency stop or an open wire:
     * its FAULT 10 stays on the band, and no hold resets it. */
    CHECK_EQ(stop_latch_faults(&l, 50u, arming_held(&a),
                               (uint16_t)LINK_FAULT_HEARTBEAT),
             (uint16_t)LINK_FAULT_HEARTBEAT);
    (void)pass_hold(5000u, 5000u);
    CHECK_EQ(stop_latch_state(&l), STOP_LATCH_UNLATCHED);
    arming_request_arm(&a, 5000u);
    CHECK(!arming_stopped(&a));
    CHECK(arming_heartbeat(&a, 5000u));
}

TEST_CASE(the_reset_walks_every_state_in_order)
{
    start(0u);
    w.supply_page = true;
    w.prog_page   = true;
    touch_stop(0u);
    CHECK_EQ(stop_latch_state(&l), STOP_LATCH_LATCHED);
    (void)pass_hold(2000u, 2000u);
    CHECK_EQ(stop_latch_state(&l), STOP_LATCH_HOLD_DONE);
    CHECK_EQ(w.reads, 0);
    /* The read waits for a controller that went silent at the hold's end
     * to count as a break. */
    (void)pass(2000u + STOP_LATCH_FRESH_MS - 1u);
    CHECK_EQ(stop_latch_state(&l), STOP_LATCH_HOLD_DONE);
    (void)pass(2000u + STOP_LATCH_FRESH_MS);
    CHECK_EQ(stop_latch_state(&l), STOP_LATCH_ASKING);
    CHECK_EQ(w.reads, 3);   /* STATUS, SUPPLY, PROG_SUPPLY */
    CHECK(!arming_heartbeat(&a, w.t));
    (void)pass(2105u);
    CHECK_EQ(stop_latch_state(&l), STOP_LATCH_CONFIRMED);
    CHECK_EQ(w.resumes, 0);
    CHECK(!arming_heartbeat(&a, w.t));
    (void)pass(2110u);
    CHECK_EQ(stop_latch_state(&l), STOP_LATCH_RESUMED);
    CHECK_EQ(w.resumes, 1);
    CHECK(arming_heartbeat(&a, w.t));
    CHECK_EQ(w.clears, 0);
    (void)pass(2115u);
    CHECK_EQ(stop_latch_state(&l), STOP_LATCH_CLEAR_WRITTEN);
    CHECK_EQ(stop_latch_faults(&l, w.t, false, LINK_FAULT_HEARTBEAT), 0u);
    CHECK_EQ(w.clears, 1);
    CHECK_EQ(pass(2120u), STOP_LATCH_DONE);
    CHECK_EQ(stop_latch_state(&l), STOP_LATCH_UNLATCHED);
    CHECK(!arming_held(&a));
    CHECK(!arming_stopped(&a));
    CHECK(!a.armed);
    CHECK_EQ(stop_latch_resets(&l), 1u);
    CHECK_EQ(w.reads, 3);
}

TEST_CASE(a_hold_ending_1899ms_after_the_stop_is_refused_and_1900ms_runs)
{
    start(0u);
    touch_stop(1000u);
    (void)pass_hold(3000u, 1000u + STOP_LATCH_HOLD_SEEN_MS - 1u);
    CHECK_EQ(stop_latch_state(&l), STOP_LATCH_LATCHED);
    CHECK_EQ(stop_latch_refused(&l), 1u);
    CHECK_EQ(run_to(3005u, STOP_LATCH_UNLATCHED), 3005u + 3000u);
    CHECK(!arming_heartbeat(&a, w.t));
    (void)pass_hold(6100u, 1000u + STOP_LATCH_HOLD_SEEN_MS);
    CHECK_EQ(stop_latch_state(&l), STOP_LATCH_HOLD_DONE);
    (void)run_to(6105u, STOP_LATCH_UNLATCHED);
    CHECK_EQ(stop_latch_state(&l), STOP_LATCH_UNLATCHED);
    CHECK(arming_heartbeat(&a, w.t));
}

TEST_CASE(a_stop_after_the_hold_began_refuses_it)
{
    start(0u);
    touch_stop(0u);
    /* The hold completed at 2000ms, and a STOP was applied at 2010ms,
     * before the control task took the request. */
    touch_stop(2010u);
    (void)pass_hold(2020u, 2000u);
    CHECK_EQ(stop_latch_state(&l), STOP_LATCH_LATCHED);
    for (uint32_t t = 2020u; t <= 5000u; t += 50u) {
        CHECK_EQ(pass(t), STOP_LATCH_NONE);
        CHECK(!arming_heartbeat(&a, t));
    }
    CHECK(arming_held(&a));
    CHECK_EQ(w.reads, 0);
}

TEST_CASE(a_contact_break_during_the_hold_refuses_it)
{
    start(0u);
    touch_stop(0u);
    /* The controller stopped answering 1500ms into the hold; the render
     * side's hold, fed no events, would run on. */
    w.breaks   = 1u;
    w.break_ms = 1600u;
    (void)pass(1600u);
    CHECK_EQ(stop_latch_state(&l), STOP_LATCH_LATCHED);
    (void)pass_hold(2000u, 2000u);
    CHECK_EQ(stop_latch_state(&l), STOP_LATCH_LATCHED);
    CHECK_EQ(stop_latch_refused(&l), 1u);
    CHECK_EQ(w.reads, 0);
    CHECK(arming_held(&a));
    /* A new hold on a contact that came back runs: its press is a STOP
     * after the break. */
    (void)run_to(stop_and_hold(3000u), STOP_LATCH_UNLATCHED);
    CHECK(!arming_held(&a));
}

TEST_CASE(a_break_in_the_hold_counted_after_it_sends_the_reset_back)
{
    start(0u);
    (void)stop_and_hold(0u);
    CHECK_EQ(stop_latch_state(&l), STOP_LATCH_HOLD_DONE);
    /* The controller went silent at 1950ms; 100ms on, at 2050ms, it counts
     * as a break: after the hold was taken, before the first read. */
    w.breaks   = 1u;
    w.break_ms = 2050u;
    (void)pass(2050u);
    CHECK_EQ(stop_latch_state(&l), STOP_LATCH_LATCHED);
    CHECK_EQ(run_to(2055u, STOP_LATCH_ASKING), 2055u + 3000u);
    CHECK_EQ(w.reads, 0);
    CHECK(!arming_heartbeat(&a, w.t));
}

TEST_CASE(a_finger_leaving_after_the_hold_lets_the_reset_finish)
{
    start(0u);
    /* The IOmcu reads ARMED for a while: the reset stays in ASKING. */
    w.state = (uint16_t)LINK_STATE_ARMED;
    (void)stop_and_hold(0u);
    CHECK_EQ(run_to(2005u, STOP_LATCH_ASKING), 2100u);
    /* The finger left at 2001ms, after the hold completed; it counts as
     * a break 100ms on. */
    w.breaks   = 1u;
    w.break_ms = 2001u + STOP_LATCH_FRESH_MS;
    (void)pass(w.break_ms);
    CHECK_EQ(stop_latch_state(&l), STOP_LATCH_ASKING);
    w.state = 0u;
    (void)run_to(w.t + 5u, STOP_LATCH_UNLATCHED);
    CHECK_EQ(stop_latch_state(&l), STOP_LATCH_UNLATCHED);
    CHECK_EQ(w.resumes, 1);
    CHECK_EQ(w.clears, 1);
    CHECK(!arming_held(&a));
}

TEST_CASE(a_stop_from_any_state_goes_back_to_latched)
{
    const stop_latch_state_t states[] = {
        STOP_LATCH_UNLATCHED, STOP_LATCH_LATCHED, STOP_LATCH_HOLD_DONE,
        STOP_LATCH_ASKING, STOP_LATCH_CONFIRMED, STOP_LATCH_RESUMED,
        STOP_LATCH_CLEAR_WRITTEN,
    };
    for (size_t i = 0; i < sizeof(states) / sizeof(states[0]); ++i) {
        start(0u);
        w.state = (uint16_t)LINK_STATE_ARMED;   /* keeps ASKING asking */
        uint32_t t = 0u;
        if (states[i] != STOP_LATCH_UNLATCHED) {
            t = stop_and_hold(0u);
        }
        if (states[i] == STOP_LATCH_LATCHED) {
            touch_stop(t);   /* a STOP after the hold: back to LATCHED */
        }
        if (states[i] >= STOP_LATCH_ASKING) {
            t = run_to(t, STOP_LATCH_ASKING);
        }
        if (states[i] >= STOP_LATCH_CONFIRMED) {
            w.state = 0u;
            t = run_to(t, states[i]);
        }
        CHECK_EQ(stop_latch_state(&l), states[i]);
        const int clears  = w.clears;
        const int resumes = w.resumes;
        touch_stop(t + 1u);
        CHECK_EQ(stop_latch_state(&l), STOP_LATCH_LATCHED);
        CHECK(arming_held(&a));
        CHECK(!arming_heartbeat(&a, w.t));
        /* Nothing more is done for the reset that was under way. */
        (void)run_to(w.t + 5u, STOP_LATCH_UNLATCHED);
        CHECK_EQ(stop_latch_state(&l), STOP_LATCH_LATCHED);
        CHECK_EQ(w.clears, clears);
        CHECK_EQ(w.resumes, resumes);
    }
}

TEST_CASE(a_hold_before_the_confirmation_restarts_nothing)
{
    start(0u);
    w.state = (uint16_t)LINK_STATE_ARMED;
    (void)stop_and_hold(0u);
    (void)pass(2100u);
    CHECK_EQ(stop_latch_state(&l), STOP_LATCH_ASKING);
    const uint32_t ask = l.ask_ms;
    /* A second request while asking, with no STOP between: nobody takes
     * it. */
    (void)pass_hold(2200u, 2200u);
    CHECK_EQ(stop_latch_state(&l), STOP_LATCH_ASKING);
    CHECK_EQ(l.ask_ms, ask);
    /* And one on an unlatched bench does nothing. */
    start(0u);
    (void)pass_hold(2000u, 2000u);
    CHECK_EQ(stop_latch_state(&l), STOP_LATCH_UNLATCHED);
    CHECK_EQ(w.reads, 0);
}

TEST_CASE(the_floor_counts_from_the_pass_that_saw_the_stop)
{
    start(0u);
    /* A STOP stamped at 0ms that the machine first saw at 1800ms: the hold
     * passes the 1900ms rule by its stamps, and the floor still holds the
     * heartbeat until 2300ms. */
    stop_now();
    (void)pass(1800u);
    (void)pass_hold(1900u, 1900u);
    CHECK_EQ(stop_latch_state(&l), STOP_LATCH_HOLD_DONE);
    for (uint32_t t = 2000u; t < 1800u + STOP_LATCH_FLOOR_MS; ++t) {
        (void)pass(t);
        CHECK(stop_latch_state(&l) <= STOP_LATCH_ASKING);
        CHECK(!arming_heartbeat(&a, t));
    }
    (void)pass(1800u + STOP_LATCH_FLOOR_MS);
    CHECK_EQ(stop_latch_state(&l), STOP_LATCH_CONFIRMED);
}

/* The floor starts again with each STOP: one the machine first saw
 * 6800ms after its start, long after the start's own 500ms, still holds
 * the heartbeat until 7300ms. */
TEST_CASE(the_floor_starts_again_with_a_later_stop)
{
    start(0u);
    passes(5u, 4000u);
    w.t = 5000u;
    stop_now();
    (void)pass(6800u);
    CHECK_EQ(pass_hold(6900u, 6900u), STOP_LATCH_NONE);
    CHECK_EQ(stop_latch_state(&l), STOP_LATCH_HOLD_DONE);
    for (uint32_t t = 7000u; t < 6800u + STOP_LATCH_FLOOR_MS; ++t) {
        (void)pass(t);
        CHECK(stop_latch_state(&l) <= STOP_LATCH_ASKING);
        CHECK(!arming_heartbeat(&a, t));
    }
    (void)pass(6800u + STOP_LATCH_FLOOR_MS);
    CHECK_EQ(stop_latch_state(&l), STOP_LATCH_CONFIRMED);
}

/* A STOP that stands without the count showing it latches the machine in
 * the pass that finds it, and the floor counts from that pass. */
TEST_CASE(a_stop_the_count_did_not_show_latches_and_starts_the_floor)
{
    start(0u);
    passes(5u, 4000u);
    w.t = 5000u;
    stop_now();
    w.press_hidden = 1u;
    CHECK_EQ(stop_latch_state(&l), STOP_LATCH_UNLATCHED);
    (void)pass(5000u);
    CHECK_EQ(stop_latch_state(&l), STOP_LATCH_LATCHED);
    CHECK_EQ(pass_hold(5005u, 5005u), STOP_LATCH_NONE);
    CHECK_EQ(stop_latch_state(&l), STOP_LATCH_HOLD_DONE);
    for (uint32_t t = 5105u; t < 5000u + STOP_LATCH_FLOOR_MS; t += 5u) {
        (void)pass(t);
        CHECK(stop_latch_state(&l) <= STOP_LATCH_ASKING);
    }
    (void)pass(5000u + STOP_LATCH_FLOOR_MS);
    CHECK_EQ(stop_latch_state(&l), STOP_LATCH_CONFIRMED);
}

TEST_CASE(an_error_sends_a_reset_back_and_changes_nothing_latched)
{
    const stop_latch_state_t states[] = {
        STOP_LATCH_HOLD_DONE, STOP_LATCH_ASKING, STOP_LATCH_CONFIRMED,
    };
    for (size_t i = 0; i < sizeof(states) / sizeof(states[0]); ++i) {
        start(0u);
        w.state = (uint16_t)LINK_STATE_ARMED;
        uint32_t t = stop_and_hold(0u);
        if (states[i] >= STOP_LATCH_ASKING) {
            t = run_to(t, STOP_LATCH_ASKING);
        }
        if (states[i] == STOP_LATCH_CONFIRMED) {
            w.state = 0u;
            t = run_to(t, STOP_LATCH_CONFIRMED);
        }
        CHECK_EQ(stop_latch_state(&l), states[i]);
        CHECK(stop_latch_error(&l));
        CHECK_EQ(stop_latch_state(&l), STOP_LATCH_LATCHED);
        (void)run_to(t + 5u, STOP_LATCH_UNLATCHED);
        CHECK_EQ(w.resumes, 0);
        CHECK(arming_held(&a));
    }
    /* Latched, an error changes nothing: its disarm leaves the stop. */
    start(0u);
    touch_stop(0u);
    CHECK(!stop_latch_error(&l));
    arming_request_disarm(&a);
    CHECK(arming_held(&a));
    CHECK(!arming_heartbeat(&a, 100u));
    arming_request_arm(&a, 100u);
    CHECK(arming_held(&a));
    /* Once the heartbeat goes again, the reset finishes. */
    start(0u);
    (void)run_to(stop_and_hold(0u), STOP_LATCH_RESUMED);
    CHECK(!stop_latch_error(&l));
    CHECK_EQ(pass(w.t + 5u), STOP_LATCH_NONE);
    CHECK_EQ(pass(w.t + 5u), STOP_LATCH_DONE);
    CHECK_EQ(w.clears, 1);
}

TEST_CASE(the_hold_and_the_bound_hold_across_the_millisecond_wrap)
{
    const uint32_t t0 = 0xFFFFFF00u;
    start(t0);
    touch_stop(t0);
    (void)pass_hold(t0 + 2000u, t0 + STOP_LATCH_HOLD_SEEN_MS - 1u);
    CHECK_EQ(stop_latch_state(&l), STOP_LATCH_LATCHED);
    (void)pass_hold(t0 + 2000u, t0 + STOP_LATCH_HOLD_SEEN_MS);
    CHECK_EQ(stop_latch_state(&l), STOP_LATCH_HOLD_DONE);
    (void)run_to(t0 + 2005u, STOP_LATCH_UNLATCHED);
    CHECK_EQ(stop_latch_state(&l), STOP_LATCH_UNLATCHED);
    CHECK(!arming_held(&a));

    w.state = (uint16_t)LINK_STATE_ARMED;
    (void)stop_and_hold(t0 + 3000u);
    (void)pass(t0 + 5100u);
    CHECK_EQ(pass(t0 + 5100u + STOP_LATCH_CONFIRM_MS), STOP_LATCH_NONE);
    CHECK_EQ(pass(t0 + 5101u + STOP_LATCH_CONFIRM_MS), STOP_LATCH_GIVE_UP);
}

/*
 * The clock reads a stamp 2^31ms (24.86 days) old as lying ahead.  A STOP
 * pressed that long after the one before is reset by its own hold: the
 * older STOP was forgotten STOP_LATCH_EVENT_AGE_MS after it.
 */
TEST_CASE(a_stop_24_86_days_after_the_last_is_reset_by_its_hold)
{
    start(0u);
    const uint32_t done = run_to(stop_and_hold(10000u), STOP_LATCH_UNLATCHED);
    CHECK_EQ(stop_latch_resets(&l), 1u);
    passes(done + 5u, done + 70000u);
    for (uint32_t later = 0u; later < 2u; ++later) {
        const uint32_t t = 10000u + 0x80000000u + 1000u + later * 86400000u;
        (void)pass(t - 5u);
        touch_stop(t);
        CHECK_EQ(pass_hold(t + 2000u, t + 2000u), STOP_LATCH_NONE);
        CHECK_EQ(stop_latch_state(&l), STOP_LATCH_HOLD_DONE);
        (void)run_to(t + 2005u, STOP_LATCH_UNLATCHED);
        CHECK_EQ(stop_latch_state(&l), STOP_LATCH_UNLATCHED);
        CHECK(!arming_held(&a));
        CHECK_EQ(stop_latch_resets(&l), 2u + later);
        passes(w.t + 5u, w.t + 70000u);
    }
    CHECK_EQ(stop_latch_refused(&l), 0u);
}

/* A contact break is forgotten the same way. */
TEST_CASE(a_contact_break_24_86_days_back_refuses_no_hold)
{
    start(0u);
    w.breaks   = 1u;
    w.break_ms = 5000u;
    passes(5000u, 70000u);
    const uint32_t t = 5000u + 0x80000000u + 1000u;
    (void)pass(t - 5u);
    touch_stop(t);
    CHECK_EQ(pass_hold(t + 2000u, t + 2000u), STOP_LATCH_NONE);
    CHECK_EQ(stop_latch_state(&l), STOP_LATCH_HOLD_DONE);
}

/* The latest event counts for 60000ms and not 1ms longer: a hold stamped
 * inside the event's 1900ms is refused at 59999ms and taken at 60000ms. */
TEST_CASE(an_event_is_kept_for_60000_ms)
{
    start(0u);
    touch_stop(1000u);
    CHECK_EQ(pass_hold(1000u + 59999u, 1000u + 1899u), STOP_LATCH_REFUSED);
    CHECK_EQ(stop_latch_state(&l), STOP_LATCH_LATCHED);
    CHECK_EQ(pass_hold(1000u + 60000u, 1000u + 1899u), STOP_LATCH_NONE);
    CHECK_EQ(stop_latch_state(&l), STOP_LATCH_HOLD_DONE);
}

/* A STOP that stands for 24.86 days is reset like one that stands for 1s:
 * the floor passed 500ms after the STOP and stays passed. */
TEST_CASE(a_stop_standing_24_86_days_is_reset_by_one_hold)
{
    start(0u);
    touch_stop(10000u);
    passes(10005u, 80000u);
    const uint32_t t = 10000u + 0x80000000u;
    for (uint32_t d = 0u; d < 3u; ++d) {
        (void)pass(t - 1000u + d * 500u);
        CHECK_EQ(stop_latch_state(&l), STOP_LATCH_LATCHED);
    }
    CHECK_EQ(pass_hold(t + 2000u, t + 2000u), STOP_LATCH_NONE);
    uint32_t at = t + 2005u;
    for (; at != t + 5000u && stop_latch_state(&l) != STOP_LATCH_UNLATCHED;
         at += 5u) {
        CHECK(pass(at) != STOP_LATCH_GIVE_UP);
    }
    CHECK_EQ(stop_latch_state(&l), STOP_LATCH_UNLATCHED);
    CHECK_EQ(stop_latch_resets(&l), 1u);
}

/* A refused hold is reported in the pass that refuses it, once: the panel
 * posts ALERT_STOP_HOLD_BROKEN for it.  A hold that is taken, and a pass
 * with no hold, report nothing. */
TEST_CASE(a_refused_hold_is_reported_in_its_pass)
{
    start(0u);
    touch_stop(1000u);
    /* A second finger on STOP 500ms into the hold. */
    touch_stop(1500u);
    CHECK_EQ(pass_hold(3000u, 3000u), STOP_LATCH_REFUSED);
    CHECK_EQ(stop_latch_refused(&l), 1u);
    CHECK_EQ(stop_latch_state(&l), STOP_LATCH_LATCHED);
    CHECK(arming_held(&a));
    CHECK_EQ(pass(3005u), STOP_LATCH_NONE);
    /* A contact break inside the next hold. */
    w.breaks   = 1u;
    w.break_ms = 4000u;
    CHECK_EQ(pass_hold(5500u, 5500u), STOP_LATCH_REFUSED);
    CHECK_EQ(stop_latch_refused(&l), 2u);
    /* A whole hold. */
    CHECK_EQ(pass_hold(8000u, 8000u), STOP_LATCH_NONE);
    CHECK_EQ(stop_latch_state(&l), STOP_LATCH_HOLD_DONE);
    CHECK_EQ(stop_latch_refused(&l), 2u);
    /* The text the panel shows for it names the next step. */
    CHECK(strstr(ui_tr_in(UI_LANG_EN, TX_ALERT_STOP_HOLD_BROKEN),
                 "Hold STOP 2s again") != NULL);
    CHECK(strstr(ui_tr_in(UI_LANG_DE, TX_ALERT_STOP_HOLD_BROKEN),
                 "Halte STOP 2s erneut") != NULL);
}

TEST_CASE(a_restart_comes_up_unlatched)
{
    start(0u);
    (void)stop_and_hold(0u);
    CHECK_EQ(stop_latch_state(&l), STOP_LATCH_HOLD_DONE);
    /* The panel restarts: nothing of the latch is kept. */
    start(50u);
    CHECK_EQ(stop_latch_state(&l), STOP_LATCH_UNLATCHED);
    CHECK(!arming_held(&a));
    CHECK(!arming_stopped(&a));
    CHECK(arming_heartbeat(&a, 50u));
    CHECK(!a.armed);
    CHECK_EQ(pass(60u), STOP_LATCH_NONE);
    CHECK_EQ(w.reads + w.clears + w.resumes, 0);
    arming_request_arm(&a, 100u);
    CHECK(a.arming);
}

/* A machine that starts on a bench with a STOP standing and events counted:
 * LATCHED, the floor from the start, and what was counted before refuses no
 * hold, though its stamps are 100ms and 50ms old. */
TEST_CASE(the_counts_at_the_start_are_no_events)
{
    start(1000u);
    arming_stop_pressed(&a);
    arming_stop_pressed(&a);
    w.press_ms = 900u;
    w.breaks   = 2u;
    w.break_ms = 950u;
    stop_latch_in_t in = { 0 };
    read_in(&in);
    stop_latch_init(&l, &in);
    CHECK_EQ(stop_latch_state(&l), STOP_LATCH_LATCHED);
    CHECK_EQ(pass_hold(1010u, 1010u), STOP_LATCH_NONE);
    CHECK_EQ(stop_latch_refused(&l), 0u);
    CHECK_EQ(stop_latch_state(&l), STOP_LATCH_HOLD_DONE);
    for (uint32_t t = 1020u; t < 1000u + STOP_LATCH_FLOOR_MS; t += 10u) {
        (void)pass(t);
        CHECK(stop_latch_state(&l) <= STOP_LATCH_ASKING);
        CHECK(stop_latch_state(&l) != STOP_LATCH_LATCHED);
    }
    (void)pass(1000u + STOP_LATCH_FLOOR_MS);
    CHECK_EQ(stop_latch_state(&l), STOP_LATCH_CONFIRMED);
}

/* The policy's latch gone without the machine's reset: UNLATCHED in the next
 * pass, and nothing written. */
TEST_CASE(a_latch_released_some_other_way_is_no_latch)
{
    start(1000u);
    touch_stop(1010u);
    CHECK_EQ(stop_latch_state(&l), STOP_LATCH_LATCHED);
    arming_stop_release(&a);
    CHECK_EQ(pass(1020u), STOP_LATCH_NONE);
    CHECK_EQ(stop_latch_state(&l), STOP_LATCH_UNLATCHED);
    CHECK_EQ(w.reads + w.clears + w.resumes, 0);
}

/* The STOP's own event is forgotten after 60s; a contact break 2s later is
 * one by itself and refuses the hold it lies in. */
TEST_CASE(a_break_long_after_the_stop_refuses_the_hold_around_it)
{
    start(0u);
    touch_stop(1000u);
    (void)pass(1000u + STOP_LATCH_EVENT_AGE_MS);
    w.breaks   = 1u;
    w.break_ms = 63000u;
    (void)pass(63000u);
    CHECK_EQ(pass_hold(63500u, 63500u), STOP_LATCH_REFUSED);
    CHECK_EQ(stop_latch_state(&l), STOP_LATCH_LATCHED);
}

/* The contact went in the millisecond the hold completed: that is after the
 * hold.  1ms earlier it lay inside. */
TEST_CASE(a_finger_leaving_as_the_hold_completes_lets_the_reset_go_on)
{
    for (uint32_t early = 0u; early <= 1u; ++early) {
        start(0u);
        w.state = (uint16_t)LINK_STATE_ARMED;
        (void)stop_and_hold(0u);
        CHECK_EQ(run_to(2005u, STOP_LATCH_ASKING), 2100u);
        w.breaks   = 1u;
        w.break_ms = 2000u + STOP_LATCH_FRESH_MS - early;
        (void)pass(2105u);
        CHECK_EQ(stop_latch_state(&l),
                 early != 0u ? STOP_LATCH_LATCHED : STOP_LATCH_ASKING);
    }
}

TEST_CASE(null_is_harmless)
{
    stop_latch_in_t in = { 0 };
    stop_latch_init(NULL, &in);
    stop_latch_init(&l, NULL);
    CHECK_EQ(stop_latch_state(&l), STOP_LATCH_UNLATCHED);
    CHECK_EQ(stop_latch_run(NULL, &in, &io), STOP_LATCH_NONE);
    CHECK_EQ(stop_latch_run(&l, NULL, &io), STOP_LATCH_NONE);
    CHECK_EQ(stop_latch_run(&l, &in, NULL), STOP_LATCH_NONE);
    CHECK(!stop_latch_error(NULL));
    CHECK_EQ(stop_latch_state(NULL), STOP_LATCH_UNLATCHED);
    CHECK_EQ(stop_latch_resets(NULL), 0u);
    CHECK_EQ(stop_latch_refused(NULL), 0u);
    CHECK(!arming_held(NULL));
    arming_stop_release(NULL);
    /* An io with nothing in it answers nothing and confirms nothing. */
    const stop_latch_io_t none = { 0 };
    in.held    = true;
    in.link_up = true;
    stop_latch_init(&l, &in);
    in.hold_done = true;
    in.hold_ms   = 5000u;
    in.now_ms    = 5000u;
    (void)stop_latch_run(&l, &in, &none);
    in.hold_done = false;
    for (in.now_ms = 5100u; in.now_ms < 8000u; in.now_ms += 5u) {
        (void)stop_latch_run(&l, &in, &none);
        CHECK(stop_latch_state(&l) <= STOP_LATCH_ASKING);
    }
}

int main(void)
{
    RUN(a_touch_latches_and_withholds_the_heartbeat);
    RUN(an_arm_is_refused_while_the_stop_stands);
    RUN(a_stop_from_the_far_end_still_clears_with_an_arm);
    RUN(the_reset_walks_every_state_in_order);
    RUN(a_hold_ending_1899ms_after_the_stop_is_refused_and_1900ms_runs);
    RUN(a_stop_after_the_hold_began_refuses_it);
    RUN(a_contact_break_during_the_hold_refuses_it);
    RUN(a_break_in_the_hold_counted_after_it_sends_the_reset_back);
    RUN(a_finger_leaving_after_the_hold_lets_the_reset_finish);
    RUN(a_stop_from_any_state_goes_back_to_latched);
    RUN(a_hold_before_the_confirmation_restarts_nothing);
    RUN(the_floor_counts_from_the_pass_that_saw_the_stop);
    RUN(the_floor_starts_again_with_a_later_stop);
    RUN(a_stop_the_count_did_not_show_latches_and_starts_the_floor);
    RUN(an_error_sends_a_reset_back_and_changes_nothing_latched);
    RUN(the_hold_and_the_bound_hold_across_the_millisecond_wrap);
    RUN(a_stop_24_86_days_after_the_last_is_reset_by_its_hold);
    RUN(a_contact_break_24_86_days_back_refuses_no_hold);
    RUN(an_event_is_kept_for_60000_ms);
    RUN(a_stop_standing_24_86_days_is_reset_by_one_hold);
    RUN(a_refused_hold_is_reported_in_its_pass);
    RUN(a_restart_comes_up_unlatched);
    RUN(the_counts_at_the_start_are_no_events);
    RUN(a_latch_released_some_other_way_is_no_latch);
    RUN(a_break_long_after_the_stop_refuses_the_hold_around_it);
    RUN(a_finger_leaving_as_the_hold_completes_lets_the_reset_go_on);
    RUN(null_is_harmless);
    return test_summary("stop_latch");
}
