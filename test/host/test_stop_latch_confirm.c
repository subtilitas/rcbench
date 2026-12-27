/**
 * @file test_stop_latch_confirm.c
 * @brief The reset of the panel's STOP from the IOmcu's confirmation on: the
 * heartbeat is given back only once every served page and this end read off,
 * CLEAR is written once after it, LINK_FAULT_HEARTBEAT stays hidden until the
 * line is trusted again, and the STOP's alerts leave the band with the reset.
 * The machine's states and times are in test_stop_latch.c.
 *
 * Cases:
 * - a_stop_inside_a_read_counts_before_the_reading
 * - a_confirmation_at_the_bound_resets_and_a_late_one_gives_up
 * - no_confirmation_keeps_the_latch_and_the_line_withheld
 * - clear_is_written_once_per_reset_after_the_heartbeat
 * - the_heartbeat_resumes_only_after_the_confirmation
 * - every_served_page_and_this_end_must_read_off
 * - with_no_link_this_end_confirms_and_no_clear_is_written
 * - nothing_switches_on_after_the_reset
 * - the_heartbeat_fault_is_hidden_while_latched_and_after_the_reset
 * - the_heartbeat_fault_shows_again_for_good_after_the_grace
 * - the_confirmation_is_read_every_50ms_while_asking
 * - the_stop_alert_leaves_the_band_when_the_reset_completes
 * - no_alert_of_a_stop_outlasts_its_reset
 *
 * SPDX-License-Identifier: MIT
 */

#include "greatest.h"

#include "link_pages_status.h"
#include "link_pages_supply.h"
#include "ui_alert_slot.h"
#include "ui_screen.h"
#include "ui_text.h"

#include "stop_latch_rig.h"

TEST_CASE(a_stop_inside_a_read_counts_before_the_reading)
{
    start(0u);
    (void)stop_and_hold(0u);
    /* The exchange pumps the touch; a STOP lands in it. */
    w.stop_in_read = true;
    (void)pass(2100u);
    CHECK_EQ(stop_latch_state(&l), STOP_LATCH_LATCHED);
    CHECK_EQ(w.reads, 1);
    (void)run_to(2105u, STOP_LATCH_UNLATCHED);
    CHECK_EQ(w.resumes, 0);
    CHECK(arming_held(&a));
}

TEST_CASE(a_confirmation_at_the_bound_resets_and_a_late_one_gives_up)
{
    /* The bound is 2000ms after the first read. */
    for (uint32_t late = 0u; late <= 1u; ++late) {
        start(0u);
        w.state = (uint16_t)LINK_STATE_ARMED;
        (void)stop_and_hold(0u);
        (void)pass(2100u);
        const uint32_t ask = l.ask_ms;
        CHECK_EQ(ask, 2100u);
        for (uint32_t t = ask + 50u; t < ask + STOP_LATCH_CONFIRM_MS;
             t += 50u) {
            CHECK_EQ(pass(t), STOP_LATCH_NONE);
        }
        /* The reading that confirms is made at the bound; the step that
         * acts on it comes @p late ms past it. */
        w.state = 0u;
        CHECK_EQ(pass(ask + STOP_LATCH_CONFIRM_MS), STOP_LATCH_NONE);
        CHECK_EQ(pass(ask + STOP_LATCH_CONFIRM_MS + late),
                 late != 0u ? STOP_LATCH_GIVE_UP : STOP_LATCH_NONE);
        CHECK_EQ(stop_latch_state(&l),
                 late != 0u ? STOP_LATCH_LATCHED : STOP_LATCH_CONFIRMED);
    }
}

TEST_CASE(no_confirmation_keeps_the_latch_and_the_line_withheld)
{
    start(0u);
    w.answers = false;   /* the IOmcu never answers the read */
    (void)stop_and_hold(0u);
    int give_ups = 0;
    for (uint32_t t = 2005u; t <= 10000u; t += 5u) {
        if (pass(t) == STOP_LATCH_GIVE_UP) {
            ++give_ups;
            CHECK_EQ(t, 2100u + STOP_LATCH_CONFIRM_MS + 5u);
        }
        CHECK(arming_held(&a));
        CHECK(!arming_heartbeat(&a, t));
    }
    /* Told once; the latch stands and the next hold asks again. */
    CHECK_EQ(give_ups, 1);
    CHECK_EQ(stop_latch_state(&l), STOP_LATCH_LATCHED);
    CHECK_EQ(w.resumes, 0);
    CHECK_EQ(w.clears, 0);
    w.answers = true;
    (void)run_to(stop_and_hold(10000u), STOP_LATCH_UNLATCHED);
    CHECK_EQ(stop_latch_state(&l), STOP_LATCH_UNLATCHED);
    CHECK(!arming_held(&a));
}

TEST_CASE(clear_is_written_once_per_reset_after_the_heartbeat)
{
    start(0u);
    (void)run_to(stop_and_hold(0u), STOP_LATCH_UNLATCHED);
    for (uint32_t t = w.t; t <= 8000u; t += 5u) {
        (void)pass(t);
    }
    CHECK_EQ(w.clears, 1);
    CHECK(w.beat_at_clear);
    CHECK_EQ(stop_latch_resets(&l), 1u);
    /* A second stop and its reset: one more. */
    (void)run_to(stop_and_hold(9000u), STOP_LATCH_UNLATCHED);
    CHECK_EQ(w.clears, 2);
    CHECK_EQ(stop_latch_resets(&l), 2u);
}

TEST_CASE(the_heartbeat_resumes_only_after_the_confirmation)
{
    start(0u);
    w.sp_flags    = LINK_SP_ON;
    w.supply_page = true;
    (void)stop_and_hold(0u);
    for (uint32_t t = 2005u; t < 3000u; t += 5u) {
        CHECK_EQ(pass(t), STOP_LATCH_NONE);
        CHECK(!arming_heartbeat(&a, t));
        CHECK(stop_latch_state(&l) <= STOP_LATCH_ASKING);
    }
    w.sp_flags = 0u;
    (void)run_to(3000u, STOP_LATCH_RESUMED);
    CHECK(arming_heartbeat(&a, w.t));
    CHECK_EQ(w.resumes, 1);
}

TEST_CASE(every_served_page_and_this_end_must_read_off)
{
    for (int c = 0; c < 6; ++c) {
        start(0u);
        w.supply_page = true;
        w.prog_page   = true;
        switch (c) {
        case 0: w.state = (uint16_t)LINK_STATE_ARMED; break;
        case 1: w.sp_flags = LINK_SP_ON; break;
        case 2: w.ps_flags = LINK_PS_ON; break;
        case 3: w.local_on = true; break;
        case 4: w.answers = false; break;
        default: w.prog_page = false; w.ps_flags = LINK_PS_ON; break;
        }
        (void)run_to(stop_and_hold(0u), STOP_LATCH_RESUMED);
        /* Only a page the IOmcu does not serve is not asked. */
        CHECK_EQ(stop_latch_state(&l) == STOP_LATCH_RESUMED, c == 5);
    }
}

TEST_CASE(with_no_link_this_end_confirms_and_no_clear_is_written)
{
    start(0u);
    w.link_up = false;
    (void)run_to(stop_and_hold(0u), STOP_LATCH_RESUMED);
    CHECK_EQ(stop_latch_state(&l), STOP_LATCH_RESUMED);
    CHECK_EQ(w.reads, 0);
    CHECK_EQ(pass(w.t + 5u), STOP_LATCH_DONE);
    CHECK_EQ(w.clears, 0);
    CHECK(!arming_held(&a));
    /* This end's own outputs still have to read off. */
    start(0u);
    w.link_up  = false;
    w.local_on = true;
    (void)run_to(stop_and_hold(0u), STOP_LATCH_RESUMED);
    CHECK(stop_latch_state(&l) != STOP_LATCH_RESUMED);
    CHECK(arming_held(&a));
}

TEST_CASE(nothing_switches_on_after_the_reset)
{
    start(0u);
    const uint32_t t0 = run_to(stop_and_hold(0u), STOP_LATCH_UNLATCHED);
    for (uint32_t t = t0; t <= t0 + 2000u; t += 5u) {
        arming_touch_seen(&a, t);
        arming_line_nobody(&a);
        CHECK(arming_step(&a, t) != ARMING_ACT_ARM);
    }
    CHECK(!a.armed);
    /* An arm asked now is a fresh arm, with its own settle. */
    const uint32_t t1 = t0 + 2000u;
    arming_request_arm(&a, t1);
    arming_line_nobody(&a);
    CHECK_EQ(arming_step(&a, t1), ARMING_ACT_NONE);
    arming_touch_seen(&a, t1 + SETTLE_MS);
    arming_line_nobody(&a);
    CHECK_EQ(arming_step(&a, t1 + SETTLE_MS), ARMING_ACT_ARM);
}

TEST_CASE(the_heartbeat_fault_is_hidden_while_latched_and_after_the_reset)
{
    const uint16_t beat  = (uint16_t)LINK_FAULT_HEARTBEAT;
    const uint16_t other = (uint16_t)LINK_FAULT_OVERCURRENT;
    start(0u);
    CHECK_EQ(stop_latch_faults(&l, 0u, false, beat), beat);
    touch_stop(0u);
    CHECK_EQ(stop_latch_faults(&l, 100u, true, (uint16_t)(beat | other)),
             other);
    (void)run_to(stop_and_hold(0u), STOP_LATCH_RESUMED);
    /* Released and not yet done: still hidden. */
    CHECK_EQ(stop_latch_faults(&l, w.t, false, beat), 0u);
    const uint32_t done = run_to(w.t + 5u, STOP_LATCH_UNLATCHED);
    CHECK_EQ(stop_latch_state(&l), STOP_LATCH_UNLATCHED);
    CHECK_EQ(stop_latch_faults(&l, done + STOP_LATCH_GRACE_MS, false, beat),
             0u);
    CHECK_EQ(stop_latch_faults(&l, done + STOP_LATCH_GRACE_MS + 1u, false,
                               beat),
             beat);
    /* A STOP ends the grace; while it stands the bit is hidden anyway. */
    touch_stop(done + 100u);
    CHECK_EQ(stop_latch_faults(&l, done + 200u, false, beat), beat);
    CHECK_EQ(stop_latch_faults(NULL, done + 200u, true, beat), 0u);
}

/* The grace ends 1000ms after the reset and does not come back: FAULT 10
 * shows from then on, 24.86 days later and up to the wrap as well. */
TEST_CASE(the_heartbeat_fault_shows_again_for_good_after_the_grace)
{
    const uint16_t beat = (uint16_t)LINK_FAULT_HEARTBEAT;
    start(0u);
    const uint32_t done = run_to(stop_and_hold(10000u), STOP_LATCH_UNLATCHED);
    passes(done + 5u, done + STOP_LATCH_GRACE_MS);
    CHECK_EQ(stop_latch_faults(&l, done + STOP_LATCH_GRACE_MS, false, beat),
             0u);
    (void)pass(done + STOP_LATCH_GRACE_MS + 5u);
    static const uint32_t later[] = {
        STOP_LATCH_GRACE_MS + 5u, 3600000u, 0x7FFFFFFFu, 0x80000000u,
        0x80000000u + STOP_LATCH_GRACE_MS + 1u, 0xC0000000u, 0xFFFFFF00u,
        0xFFFFFFFFu,
    };
    for (unsigned i = 0u; i < sizeof(later) / sizeof(later[0]); ++i) {
        if (stop_latch_faults(&l, done + later[i], false, beat) != beat) {
            T_FAIL("FAULT 10 hidden %lums after the reset",
                   (unsigned long)later[i]);
        }
    }
    /* The next reset has its own grace. */
    const uint32_t again =
        run_to(stop_and_hold(done + 100000u), STOP_LATCH_UNLATCHED);
    CHECK_EQ(stop_latch_resets(&l), 2u);
    CHECK_EQ(stop_latch_faults(&l, again + 1u, false, beat), 0u);
}

TEST_CASE(the_confirmation_is_read_every_50ms_while_asking)
{
    start(0u);
    w.state = (uint16_t)LINK_STATE_ARMED;
    (void)stop_and_hold(0u);
    (void)pass(2100u);
    CHECK_EQ(w.reads, 1);
    for (uint32_t t = 2101u; t < 2100u + STOP_LATCH_ASK_MS; ++t) {
        (void)pass(t);
    }
    CHECK_EQ(w.reads, 1);
    (void)pass(2100u + STOP_LATCH_ASK_MS);
    CHECK_EQ(w.reads, 2);
}

/* ---------------------------------------------- the STOP's alert --- */

/** @brief The control task's alert slot, the band's record of it, and the
 *         STOP alert's number, as panel_stop.c keeps them. */
static ui_alert_slot_t g_slot;
static ui_alert_band_t g_band;
static uint32_t        g_stop_alert;

/** @brief A frame: the band takes the slot's news. */
static void band_frame(void)
{
    char text[UI_ALERT_MAX];
    const bool have = ui_alert_slot_take(&g_slot, text, sizeof(text));
    (void)ui_alert_band_update(&g_band, have ? text : NULL, g_slot.taken,
                               g_slot.withdrawn);
}

/** @brief An ARM refused while the STOP stands, as panel_arm.c refuses
 *         it: the alert posted and its number kept. */
static void refuse_arm(void)
{
    CHECK(arming_held(&a));
    ui_alert_slot_post_kept(&g_slot, ui_tr(TX_ALERT_STOP_HELD),
                            &g_stop_alert);
}

/** @brief One pass at @p t, then the STOP alert taken back once nothing
 *         holds the bench and the reset is through, as
 *         stop_reset_service() does; then a frame. */
static void pass_alert(uint32_t t)
{
    (void)pass(t);
    const bool stands = arming_held(&a)
                        || stop_latch_state(&l) != STOP_LATCH_UNLATCHED;
    (void)ui_alert_slot_withdraw_over(&g_slot, &g_stop_alert, stands);
    band_frame();
}

/*
 * The alert an ARM refused by a standing STOP raises shows while the STOP
 * stands, however long, and goes from the band in the frame after the
 * reset reaches UNLATCHED, not 30s after it came.  A new STOP and a new
 * refusal show it again.  An alert that replaced it in the band is left
 * there, with its own timing.
 */
TEST_CASE(the_stop_alert_leaves_the_band_when_the_reset_completes)
{
    ui_router_init();
    memset(&g_slot, 0, sizeof(g_slot));
    memset(&g_band, 0, sizeof(g_band));
    g_stop_alert = 0u;
    const char *held = ui_tr(TX_ALERT_STOP_HELD);
    for (int round = 0; round < 2; ++round) {
        start(0u);
        touch_stop(100u);
        refuse_arm();
        band_frame();
        CHECK_STR_EQ(ui_router_alert(), held);
        /* Latched: the alert stays, pass after pass. */
        for (uint32_t t = 105u; t < 2100u; t += 5u) {
            pass_alert(t);
        }
        CHECK_STR_EQ(ui_router_alert(), held);
        /* The reset: still there while it runs, gone once UNLATCHED. */
        (void)pass_hold(2100u, 2100u);
        uint32_t t = 2105u;
        for (; t < 6000u && stop_latch_state(&l) != STOP_LATCH_UNLATCHED;
             t += 5u) {
            CHECK_STR_EQ(ui_router_alert(), held);
            pass_alert(t);
        }
        CHECK_EQ(stop_latch_state(&l), STOP_LATCH_UNLATCHED);
        CHECK(ui_router_alert() == NULL);
        CHECK(t < 2100u + 3000u);
        CHECK_EQ(g_stop_alert, 0u);
        /* A refused ARM after a new STOP shows it again. */
        touch_stop(t + 100u);
        refuse_arm();
        band_frame();
        CHECK_STR_EQ(ui_router_alert(), held);
        ui_router_set_alert(NULL);
    }

    /* Another alert taken after it stays when the reset completes. */
    start(0u);
    touch_stop(100u);
    refuse_arm();
    band_frame();
    (void)ui_alert_slot_post(&g_slot, "IOmcu disarmed");
    band_frame();
    (void)pass_hold(2100u, 2100u);
    uint32_t t = 2105u;
    for (; t < 6000u && stop_latch_state(&l) != STOP_LATCH_UNLATCHED;
         t += 5u) {
        pass_alert(t);
    }
    CHECK_EQ(stop_latch_state(&l), STOP_LATCH_UNLATCHED);
    CHECK_STR_EQ(ui_router_alert(), "IOmcu disarmed");
    CHECK_EQ(g_stop_alert, 0u);
    ui_router_set_alert(NULL);

    /* Nothing kept, or NULL: nothing taken back. */
    uint32_t none = 0u;
    CHECK(!ui_alert_slot_withdraw_over(&g_slot, &none, false));
    CHECK(!ui_alert_slot_withdraw_over(&g_slot, NULL, false));
    uint32_t one = 7u;
    CHECK(!ui_alert_slot_withdraw_over(NULL, &one, false));
    CHECK(!ui_alert_slot_withdraw_over(&g_slot, &one, true));
    CHECK_EQ(one, 7u);
}

/*
 * Two ARMs refused by one STOP, the first alert in the band and the second
 * not yet taken by a frame when the reset completes: none of the two stays.
 * One that is still waiting for its frame is replaced, and one alert of
 * another cause posted between them is left as it is.
 */
TEST_CASE(no_alert_of_a_stop_outlasts_its_reset)
{
    ui_router_init();
    memset(&g_slot, 0, sizeof(g_slot));
    memset(&g_band, 0, sizeof(g_band));
    g_stop_alert = 0u;
    start(0u);
    touch_stop(100u);
    refuse_arm();
    band_frame();
    CHECK_STR_EQ(ui_router_alert(), ui_tr(TX_ALERT_STOP_HELD));
    refuse_arm();
    CHECK(ui_alert_slot_withdraw_over(&g_slot, &g_stop_alert, false));
    band_frame();
    CHECK(ui_router_alert() == NULL);

    /* The second refusal shows as the first did, while the STOP stands. */
    refuse_arm();
    band_frame();
    refuse_arm();
    band_frame();
    CHECK_STR_EQ(ui_router_alert(), ui_tr(TX_ALERT_STOP_HELD));
    CHECK(ui_alert_slot_withdraw_over(&g_slot, &g_stop_alert, false));
    band_frame();
    CHECK(ui_router_alert() == NULL);

    /* Another cause's alert behind the STOP's stays. */
    refuse_arm();
    band_frame();
    (void)ui_alert_slot_post(&g_slot, "IOmcu disarmed");
    CHECK(ui_alert_slot_withdraw_over(&g_slot, &g_stop_alert, false));
    band_frame();
    CHECK_STR_EQ(ui_router_alert(), "IOmcu disarmed");
    ui_router_set_alert(NULL);
}

int main(void)
{
    RUN(a_stop_inside_a_read_counts_before_the_reading);
    RUN(a_confirmation_at_the_bound_resets_and_a_late_one_gives_up);
    RUN(no_confirmation_keeps_the_latch_and_the_line_withheld);
    RUN(clear_is_written_once_per_reset_after_the_heartbeat);
    RUN(the_heartbeat_resumes_only_after_the_confirmation);
    RUN(every_served_page_and_this_end_must_read_off);
    RUN(with_no_link_this_end_confirms_and_no_clear_is_written);
    RUN(nothing_switches_on_after_the_reset);
    RUN(the_heartbeat_fault_is_hidden_while_latched_and_after_the_reset);
    RUN(the_heartbeat_fault_shows_again_for_good_after_the_grace);
    RUN(the_confirmation_is_read_every_50ms_while_asking);
    RUN(the_stop_alert_leaves_the_band_when_the_reset_completes);
    RUN(no_alert_of_a_stop_outlasts_its_reset);
    return test_summary("stop_latch_confirm");
}
