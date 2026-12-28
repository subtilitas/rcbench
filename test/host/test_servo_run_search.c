/**
 * @file
 * @brief A run that reads the maker from the servo, KST first and HITEC D
 *        next, with the errors of the panel's control task: on a rail of its
 *        own, on a PD mini and on the rbmod carrier's PROG 5V
 *        (hitec_limit_panel_rig.h, kst_far.h).
 *
 * The failures this is about: the first maker's silence taken for an error,
 * which switches the supply off under the search or refuses the run's own
 * ARM; no error where no maker answers; the port driven by two programmers;
 * a programming voltage over the one the run asked.
 *
 * SPDX-License-Identifier: MIT
 */
#include "hitec_limit_panel_rig.h"

/* The caller's rig has names of the Hitec one's. */
#define hl_fresh run_hl_fresh
#define hl_tick run_hl_tick
#include "servo_run_rig.h"
#undef hl_fresh
#undef hl_tick

#include "kst_far.h"
#include "link_pages_hitec.h"
#include "link_version.h"
#include "outputs_screen.h"
#include "prog5v_box.h"
#include "prog_choice.h"
#include "run_span.h"
#include "settings.h"
#include "supply_screen.h"
#include "ui_board.h"
#include "../../shared/ui/supply/prog5v_box_test.h"
#include "../../shared/ui/supply/prog_choice_test.h"

/** @brief What powers the servo. */
typedef enum {
    FEED_RAIL = 0,  /**< a rail the bench does not switch */
    FEED_PD,        /**< the PD mini                      */
    FEED_5V,        /**< the rbmod carrier's PROG 5V      */
    FEED_COUNT
} feed_t;

/** @brief The control task as far as an error goes: the programmers'
 *         session faults, each an error that switches every output off, and
 *         the count an ARM of the run goes back to. */
static struct {
    feed_t   feed;
    uint32_t seen;      /**< faults taken                          */
    unsigned errors;    /**< errors found                          */
    unsigned stamp;     /**< of them, before the run's hold        */
    unsigned refused;   /**< ARMs refused for one since            */
    unsigned both;      /**< ms with both programmers on the port  */
    unsigned over;      /**< ms with the servo over 5.0V in a run  */
} g_err;

/** @brief The faults both programmers count. */
static uint32_t faults(void)
{
    return kst_far_faults() + hitec_prog_gate_faults(model()->gate);
}

/** @brief The one supply both programmers switch.  @param on its output */
static void feed_set(bool on)
{
    if (g_hw.v.asked_on != on) {
        (void)hw_supply_set(NULL, on, SERVO_LIMRUN_SUPPLY_MV, MA);
    }
    kst_far_supply(on, SERVO_LIMRUN_SUPPLY_MV);
    hlp.pd_out = on && g_err.feed == FEED_PD;
}

/** @brief One supply for the two programmers' models: the one that holds
 *         the port has switched it. */
static void feed_follow(void)
{
    if (g_err.feed == FEED_RAIL) {
        return;
    }
    if (kst_far_busy()) {
        if (kst_far_supply_on() != g_hw.v.asked_on) {
            (void)hw_supply_set(NULL, kst_far_supply_on(),
                                kst_far_supply_mv(), MA);
        }
    } else {
        kst_far_supply(g_hw.v.asked_on, g_hw.v.set_mv);
    }
    if (g_err.feed == FEED_5V) {
        prog5v_box_publish(g_hw.v.on ? 3u : 2u, 21u,
                           prog5v_box_held_port(
                               kst_far_busy() ? (int)CH : -1,
                               hitec_port_state(&g_port) != LINK_HITEC_FREE
                                   ? (int)CH : -1, false));
        prog5v_cmd_t c;
        if (g_ms % 20u == 0u && prog5v_box_poll_cmd(&c)) {
            feed_set(!c.off);
        }
    }
}

/** @brief 1ms of both programmers, the supply and the errors. */
static void err_ms(void)
{
    kst_far_ms();
    feed_follow();
    if (faults() != g_err.seen) {
        g_err.seen = faults();
        ++g_err.errors;
        feed_set(false);
        disarm();
    }
    if (!run_span_on()) {
        g_err.stamp = g_err.errors;
        return;
    }
    if (kst_far_busy() && hitec_port_state(&g_port) != LINK_HITEC_FREE) {
        ++g_err.both;
    }
    if (g_err.feed != FEED_RAIL && g_hw.v.asked_on
        && g_hw.v.set_mv > SERVO_LIMRUN_SUPPLY_MV) {
        ++g_err.over;
    }
}

/** @brief The control task's judge of an ARM (cmd_judge()). */
static bool err_arm_ok(void)
{
    if (g_err.stamp == g_err.errors) {
        return true;
    }
    ++g_err.refused;
    return false;
}

/** @brief The bench SAFE with the D485HW on the port, or no servo, its
 *         label without a maker, and LIMIT RUN in force.
 *  @param feed what powers it
 *  @param none nothing answers
 *  @param rauto RUDDER AUTO in its place, the AS5600 on the surface and
 *         the horn's stops outside the travel */
static void search_of(feed_t feed, bool none, bool rauto)
{
    hl_fresh(feed == FEED_PD);
    if (feed == FEED_5V) {
        static const uint8_t pins[2] = { PIN, 0xFFu };
        rig_at(SUPPLY_READY, true);
        g_fixed = true;
        servo_d485();
        ui_board_set(OUTBIND_BOARD_RBMOD);
        prog_choice_set_far_minor(LINK_PROTOCOL_MINOR);
        outputs_screen_set_prog_ports(2u, pins);
        prog5v_box_reset();
        prog5v_box_publish(2u, 21u, PROG5V_HELD_NONE);
    }
    settings_set(SET_SERVO_PORT_PWM, 1.0f);
    if (rauto) {
        servo_sim_cfg_t sc;
        servo_sim_defaults(&sc);
        sc.stop_lo_us = 700u;
        sc.stop_hi_us = 2300u;
        servo_sim_init(&hlp.sv, &sc);
        hlp.sv.position_us = 1500.0f;
        hlp.last_raw = -100;
        hlp.enc = true;
        settings_set(SET_ENC_EN, 1.0f);
        settings_set(SET_ENC_CENTER, (float)HL_CENTER_COUNT);
    }
    if (none) {
        g_drv.d_silent = true;
        g_drv.boot_ns = 3500000000u;    /* and no byte at the power-up */
    }
    servo_screen_set_armed(false);
    disarm();
    kst_far_fresh();
    kst_far_fixed(feed == FEED_5V);
    memset(&g_err, 0, sizeof(g_err));
    g_err.feed = feed;
    g_err.seen = faults();
    if (feed != FEED_RAIL) {
        feed_set(feed == FEED_PD);
    }
    hlp.each_ms = err_ms;
    hlp.arm_ok = err_arm_ok;
    hl_ms(400u);
    supply_screen_claim(SUPPLY_BY_SUPPLY);  /* an output on that nobody owns
                                             * would go off with SERVO */
    scr->leave();
    hl_ms(200u);
    run_hl_fresh();
    scr = &hl_screen;

    servo_run_cfg_t c;
    memset(&c, 0, sizeof(c));
    c.kind = rauto ? SERVO_RUN_RAUTO : SERVO_RUN_LIMIT;
    c.port = 1u + CH;
    snprintf(c.servo_id, sizeof(c.servo_id), "OWN-00001");
    c.family = SERVO_RUN_FAMILY_READ;
    /* A run that writes needs a supply the bench switches. */
    c.program = feed != FEED_RAIL && !rauto;
    c.profile = (servo_run_profile_t){ true, 0u, 850u, 1500u, 2150u, 50u };
    if (rauto) {
        c.goal_deg[0] = c.goal_deg[1] = 22.0f;
        c.tol_deg = 0.5f;
        c.angle = (servo_run_angle_t){ true, (uint8_t)SERVO_ANGLE_AS5600, 0u,
                                       false };
        c.profile.min_us = 800u;
        c.profile.max_us = 2200u;
    }
    CHECK_EQ(servo_run_configure(&c), SERVO_RUN_CFG_OK);
    hl_ms(200u);
    if (rauto) {
        CHECK(servo_run_zero());
    }
    CHECK_EQ(hl_refusals(true), 0);
}

/** @brief LIMIT RUN's search_of(). */
static void search(feed_t feed, bool none)
{
    search_of(feed, none, false);
}

/** @brief The caller's hold, and the run to its end.  @param r its result */
static void held_out(servo_run_result_t *r)
{
    memset(r, 0, sizeof(*r));
    hl_press(false);
    hl_ms(2100u);
    hl_lift();
    CHECK_EQ(hl_got, SERVO_RUN_GO);
    CHECK(servo_screen_start_under_way());
    for (int i = 0; i < 6000 && hl_state() != SERVO_RUN_ST_DONE; ++i) {
        hl_ms(100u);
    }
    CHECK_EQ(hl_state(), SERVO_RUN_ST_DONE);
    CHECK(servo_run_result(r));
}

/** @brief The run over: released, both programmers off the port. */
static void let_go(void)
{
    CHECK(!servo_screen_start_under_way());
    CHECK(!run_span_on());
    servo_run_release();
    hl_ms(3000u);
    CHECK(!kst_far_busy());
    CHECK_EQ(hitec_port_state(&g_port), LINK_HITEC_FREE);
    CHECK_EQ(g_err.both, 0u);
    CHECK_EQ(g_err.over, 0u);
    ui_board_set(OUTBIND_BOARD_PICO_HEADER);
    prog5v_box_reset();
    prog_choice_reset();
}

/* The first maker's silence is the answer to a question: no error, nothing
 * switched off, and the run's ARM still goes. */
TEST_CASE(a_d_series_servo_is_found_after_no_kst_answered)
{
    for (int f = 0; f < (int)FEED_COUNT; ++f) {
        servo_run_result_t r;
        search((feed_t)f, false);
        held_out(&r);
        if (r.verdict != (f == FEED_RAIL ? SERVO_RUN_V_FOUND
                                         : SERVO_RUN_V_PASS)) {
            T_FAIL("feed %d: verdict %d code %d: %s", f, (int)r.verdict,
                   (int)r.code, r.why);
        }
        CHECK_EQ(r.ident.family, SERVO_LIMRUN_FAM_HITEC_D);
        CHECK(kst_far_starts() > 0u);
        CHECK_EQ(g_err.errors, 0u);
        CHECK_EQ(g_err.refused, 0u);
        let_go();
    }
}

/* The last maker's silence: a run that writes nothing goes on with its search
 * and counts no error; one that writes ends with everything off, and the
 * reason says that no servo answered. */
TEST_CASE(a_servo_no_maker_answers_for_is_searched_or_an_error)
{
    for (int f = 0; f < (int)FEED_COUNT; ++f) {
        const bool writes = f != (int)FEED_RAIL;    /* search_of() */
        servo_run_result_t r;
        search((feed_t)f, true);
        held_out(&r);
        if (r.code != (writes ? SERVO_RUN_C_NO_SERVO : SERVO_RUN_C_NONE)) {
            T_FAIL("feed %d: verdict %d code %d: %s", f, (int)r.verdict,
                   (int)r.code, r.why);
        }
        CHECK(kst_far_starts() > 0u);
        CHECK(!r.read && !r.ident.known);
        CHECK_EQ(r.values.ends, !writes);
        CHECK_EQ(g_err.errors, writes ? 1u : 0u);
        CHECK(!hlp.armed);
        CHECK(!writes || !g_hw.v.asked_on);
        let_go();
        CHECK(f == FEED_RAIL || !g_hw.v.asked_on);
    }
}

/* RUDDER AUTO reads the maker the same way: found behind a KST that does not
 * answer, and an error where none does. */
TEST_CASE(rudder_auto_asks_the_makers_as_limit_run_does)
{
    for (int f = (int)FEED_PD; f < (int)FEED_COUNT; ++f) {
        servo_run_result_t r;
        search_of((feed_t)f, false, true);
        held_out(&r);
        if (r.verdict != SERVO_RUN_V_PASS) {
            T_FAIL("feed %d: verdict %d code %d: %s", f, (int)r.verdict,
                   (int)r.code, r.why);
        }
        CHECK_EQ(r.ident.family, SERVO_LIMRUN_FAM_HITEC_D);
        CHECK(kst_far_starts() > 0u);
        CHECK_EQ(g_err.errors, 0u);
        CHECK_EQ(g_err.refused, 0u);
        let_go();
        search_of((feed_t)f, true, true);
        held_out(&r);
        CHECK_EQ(r.code, SERVO_RUN_C_NO_SERVO);
        CHECK_EQ(g_err.errors, 1u);
        CHECK(!hlp.armed);
        CHECK(!g_hw.v.asked_on);
        let_go();
    }
}

/* STOP RUN and a SERVO screen entered at any time of the search: the run's
 * hold is over with it, and a later ARM goes back to a hold of its own. */
TEST_CASE(a_run_that_is_stopped_or_left_is_no_longer_under_way)
{
    for (int left = 0; left < 2; ++left) {
        for (uint32_t at = 0u; at <= 12000u; at += 3000u) {
            search(FEED_PD, false);
            CHECK(!servo_screen_start_under_way());
            hl_press(false);
            hl_ms(2100u);
            hl_lift();
            CHECK_EQ(hl_got, SERVO_RUN_GO);
            hl_ms(at);
            CHECK(servo_screen_start_under_way());
            if (left == 0) {
                (void)servo_run_stop();
            } else {
                scr = servo_fn_screen(SERVO_FN_LIVE);
                scr->enter();
            }
            hl_ms(100u);
            CHECK(!servo_screen_start_under_way());
            hl_ms(9000u);
            if (left != 0) {
                scr->leave();
            }
            let_go();
        }
    }
}

int main(void)
{
    RUN(a_d_series_servo_is_found_after_no_kst_answered);
    RUN(a_servo_no_maker_answers_for_is_searched_or_an_error);
    RUN(rudder_auto_asks_the_makers_as_limit_run_does);
    RUN(a_run_that_is_stopped_or_left_is_no_longer_under_way);
    return test_summary("servo_run_search");
}
