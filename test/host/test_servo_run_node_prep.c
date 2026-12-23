/**
 * @file test_servo_run_node_prep.c
 * @brief servo_run.h with node_prep on a servo node nobody set up
 *        (servo_run_prep_rig.h): one hold sets the port up, runs, and gives
 *        it back.
 *
 * The failures this is about: a rail or a port on without the hold, before
 * the note is in the flash or after any end, a PASS too; a binding changed
 * with power on; a port that stays the run's; an end that starts the run all
 * the same; a second card for CENTER's next port.
 *
 * SPDX-License-Identifier: MIT
 */
#include "branch_rig.h"
#include "servo_run_prep_rig.h"

/** @brief The configuration of @p kind for S@p k, set up by the start. */
static servo_run_cfg_t cfg_prep(servo_run_kind_t kind, unsigned k)
{
    servo_run_cfg_t c = cfg_of(kind == SERVO_RUN_CENTER ? SERVO_RUN_LIMIT
                                                        : kind, k);
    c.kind = kind;
    c.node_prep = true;
    if (kind == SERVO_RUN_CENTER) {
        memset(&c.angle, 0, sizeof(c.angle));
    }
    return c;
}

/** @brief The hold's 2s, the finger off. */
static servo_run_start_t hold(void)
{
    hl_press(false);
    run_for(2300u);
    hl_lift();
    return hl_got;
}

/** @brief The configuration in force, its zero taken. */
static void set_up(servo_run_kind_t kind, unsigned k)
{
    const servo_run_cfg_t c = cfg_prep(kind, k);
    CHECK_EQ(servo_run_configure(&c), SERVO_RUN_CFG_OK);
    run_for(400u);
    if (kind == SERVO_RUN_RAUTO) {
        CHECK(servo_run_zero());
    }
    CHECK_EQ(hl_refusals(true), 0);
}

/** @brief To the end of the run and of the way back, @p ms at most. */
static bool to_done(uint32_t ms)
{
    for (uint32_t t = 0u; t < ms && hl_state() != SERVO_RUN_ST_DONE;
         t += 100u) {
        run_for(100u);
    }
    return hl_state() == SERVO_RUN_ST_DONE;
}

/* One hold: set up, run, off and back, link times 30 to 140ms. */
TEST_CASE(one_hold_sets_up_runs_and_gives_back)
{
    static const servo_run_kind_t k_kind[] = { SERVO_RUN_CENTER,
                                               SERVO_RUN_LIMIT,
                                               SERVO_RUN_RAUTO };
    for (int i = 0; i < 6; ++i) {
        const unsigned k = 1u + (unsigned)i;
        const uint8_t src = i % 2 ? RCNODE_SSRC_PASS : RCNODE_SSRC_BENCH;
        np_up(k, src);
        np_lat(i < 3 ? 30u : 140u);
        run_for(1000u);
        set_up(k_kind[i % 3], k);
        CHECK_EQ(np.jobs + np.ons, 0u);         /* nothing before the hold */
        CHECK_EQ(hold(), SERVO_RUN_GO);
        CHECK_EQ(hl_state(), SERVO_RUN_ST_STEPS);
        CHECK(to_done(900000u));
        servo_run_result_t r;
        CHECK(servo_run_result(&r));
        if (r.verdict != (i % 3 == 2 ? SERVO_RUN_V_PASS : SERVO_RUN_V_FOUND)) {
            T_FAIL("run %d: %d code %d %s", i, r.verdict, r.code, r.why);
        }
        CHECK_EQ(r.off, SERVO_RUN_OFF_READ);
        CHECK(np_off());
        CHECK(np_as_before(k, src, 7400u));
        CHECK_EQ(ble_cards(), 1u);
        CHECK_EQ(np.hot + np.no_note, 0u);
        CHECK_EQ(np.flash_n, 0u);
        CHECK_EQ(run.offs, 0u);
        given_back();
    }
}

/* CENTER from port to port: the hold and the card of the first cover the
 * second, and between them everything is off and S3 as it was. */
TEST_CASE(one_hold_and_one_card_center_two_ports)
{
    np_up(3u, RCNODE_SSRC_BENCH);
    np_lat(140u);
    run_for(1000u);
    set_up(SERVO_RUN_CENTER, 3u);
    CHECK_EQ(hold(), SERVO_RUN_GO);
    CHECK(to_done(200000u));
    servo_run_result_t r;
    CHECK(servo_run_result(&r));
    if (r.verdict != SERVO_RUN_V_FOUND) {
        servo_run_status_t st;
        servo_run_status(&st);
        T_FAIL("S3: %d code %d %s, state %d %s", r.verdict, r.code, r.why,
               st.state, st.phase);
        return;
    }
    CHECK(np_as_before(3u, RCNODE_SSRC_BENCH, 7400u));
    servo_run_release();
    for (int i = 0; i < 100 && servo_run_own(); ++i) {
        run_for(50u);
    }
    node_k = 4u;                        /* the rig's servo is on S4 now */
    const servo_run_cfg_t c = cfg_prep(SERVO_RUN_CENTER, 4u);
    CHECK_EQ(servo_run_configure(&c), SERVO_RUN_CFG_OK);
    servo_run_start_t s = SERVO_RUN_BUSY;
    for (int i = 0; i < 200 && s == SERVO_RUN_BUSY; ++i) {
        run_for(100u);
        if (hl_refusals(false) == 0) {
            s = servo_run_center_next();
        }
    }
    CHECK_EQ(s, SERVO_RUN_GO);
    CHECK(to_done(200000u));
    CHECK(servo_run_result(&r));
    CHECK_EQ(r.verdict, SERVO_RUN_V_FOUND);
    CHECK_EQ(ble_cards(), 1u);
    CHECK(np_off());
    CHECK(np_as_before(4u, RCNODE_SSRC_BENCH, 7400u));
    given_back();
}

/** @brief What goes wrong. */
typedef enum { F_STOP, F_TAP, F_CANCEL, F_RELEASE, F_LINK, F_TRIP, F_ASLEEP,
               F_ANGLE, F_COUNT } fault_t;

/* Any fault at any moment from the hold on: off at once and no second ON,
 * and once the node is there again the port as it was. */
TEST_CASE(any_fault_from_the_hold_on_ends_off_and_as_before)
{
    uint32_t rnd = 5u;
#define RND(n) (rnd = rnd * 1103515245u + 12345u, (rnd >> 16) % (n))
    for (int walk = 0; walk < 64; ++walk) {
        const fault_t f = (fault_t)(walk % (int)F_COUNT);
        const servo_run_kind_t kind = RND(3u) == 0u ? SERVO_RUN_CENTER
                                      : RND(2u) == 0u ? SERVO_RUN_LIMIT
                                                      : SERVO_RUN_RAUTO;
        const unsigned k = 1u + RND(9u);
        const uint8_t src = (uint8_t)RND(3u);
        np_up(k, src);
        np_lat(30u + RND(111u));
        run_for(1000u);
        set_up(kind, k);
        CHECK_EQ(hold(), SERVO_RUN_GO);
        run_for(RND(walk < 40 ? 6000u : 60000u));
        switch (f) {
        case F_STOP:    servo_screen_stop_pressed(true); run_stop(true);
                        break;
        case F_TAP:     (void)servo_run_stop(); break;
        case F_CANCEL:  servo_run_cancel(); break;
        case F_RELEASE: servo_run_release(); break;
        case F_LINK:    run_link(false); np.job_due = false; break;
        case F_TRIP:    ++np.trips; np.rail = false; np.ports = 0u; break;
        case F_ASLEEP:  hl_asleep = true; break;
        default:        run.blind = true; break;
        }
        run_for(2200u);
        hl_asleep = false;
        /* The angle alone is no fault of a run that reads none. */
        if (f != F_ANGLE && !np_off()) {
            T_FAIL("walk %d: fault %d, kind %d: on 2200ms after it (rail %d, "
                   "ports %x)", walk, f, kind, np.rail, np.ports);
        }
        const unsigned ons = np.ons;
        if (f == F_ANGLE) {
            (void)to_done(900000u);
        }
        run.blind = false;
        servo_run_release();
        run_for(1500u);
        CHECK(np_off());
        CHECK(f == F_ANGLE || np.ons == ons);
        if (f == F_STOP || run.stopped) {
            run_stop(false);
        }
        if (f == F_LINK) {
            if (RND(2u) == 0u) {
                np_restart();
            }
            run_link(true);
            np.accepted = true;
        }
        for (int i = 0; i < 600 && np.flash_n != 0u; ++i) {
            run_for(100u);
        }
        if (!np_as_before(k, src, 7400u) || np.flash_n != 0u || !np_off()
            || np.hot + np.no_note != 0u) {
            T_FAIL("walk %d: fault %d, kind %d, S%u: note %u, src %u, mv %u, "
                   "hot %u, no note %u", walk, f, kind, k,
                   (unsigned)np.flash_n, np.src[k - 1u], np.mv, np.hot,
                   np.no_note);
        }
        given_back();
    }
#undef RND
}

int main(void)
{
    RUN(one_hold_and_one_card_center_two_ports);
    RUN(any_fault_from_the_hold_on_ends_off_and_as_before);
    RUN(one_hold_sets_up_runs_and_gives_back);
    return test_summary("servo_run_node_prep");
}
