/**
 * @file test_servo_run_faults.c
 * @brief servo_run.h with RUDDER AUTO and LIMIT RUN on the bench's own
 *        port: every fault in the start's steps and in every phase of a run
 *        (servo_run_bench_rig.h).
 *
 * The failures this is about: a run that goes on after a STOP, SAFE, an
 * error, a lost link or a lost angle in any of its phases, that leaves an
 * output on, or that ARMs again; a start refused after one.
 *
 * SPDX-License-Identifier: MIT
 */
#include "branch_rig.h"
#include "link_version.h"
#include "servo_run_bench_rig.h"

/** @brief What goes wrong. */
typedef enum { F_STOP, F_SAFE, F_ERROR, F_LINK, F_ANGLE, F_TAP, F_CANCEL,
               F_RELEASE, F_ASLEEP, F_COUNT } fault_t;
/** @brief The faults' names. */
static const char *const k_fault[F_COUNT] = {
    "STOP", "SAFE", "error", "link", "angle", "stop()", "cancel()",
    "release()", "no tick" };

/** @brief Fault @p f now. */
static void strike(fault_t f)
{
    switch (f) {
    case F_STOP:
        rig_stop(true);
        servo_screen_cancel_arm();
        break;
    case F_SAFE:
        ra.armed = false;
        servo_screen_set_armed(false);
        break;
    case F_ERROR:                   /* the rail's meter is silent */
        ra.win_end = g_rig.ms + 10000000u;
        break;
    case F_LINK:
        servo_screen_set_link(false);
        rig_link_lost();            /* the programmer's page with it */
        break;
    case F_ANGLE: {
        ra.enc = false;
        const servo_test_enc_t none = { .valid = false,
                                        .taken_ms = g_rig.ms };
        servo_screen_encoder(&none);
        break;
    }
    case F_TAP:
        CHECK(servo_run_stop());
        CHECK(!servo_screen_rauto_running());
        CHECK(!servo_screen_limit_running());
        break;
    case F_CANCEL:
        servo_run_cancel();
        break;
    case F_RELEASE:
        servo_run_release();
        break;
    default:
        hl_asleep = true;
        break;
    }
}

/** @brief Fault @p f in the run of @p kind that stands in phase @p ph: it
 *         ends, every output off, SAFE, no ARM after it, the person's values
 *         back. */
static void struck_in(servo_run_kind_t kind, const char *ph, fault_t f)
{
    char now_in[48];
    hl_phase(now_in, sizeof(now_in));
    CHECK_STR_EQ(now_in, ph);
    if (f == F_SAFE && !ra.armed) {
        given_back();               /* SAFE for the programmer already */
        return;
    }
    strike(f);
    const unsigned arms = ra.arms;
    /* What a phase does not need ends it where the run needs it next. */
    for (int i = 0; i < 6000 && servo_run_own()
                    && hl_state() != SERVO_RUN_ST_DONE; ++i) {
        ra_ms(100u);
    }
    if (f != F_ERROR && f != F_ANGLE) {
        /* A caller that falls silent is noticed SERVO_RUN_IDLE_FRAMES later:
         * an ARM asked before it may still be answered, once. */
        if (ra.arms > arms + (f == F_ASLEEP ? 1u : 0u)) {
            T_FAIL("%s in %s: an ARM after it", k_fault[f], ph);
        }
    }
    if (f == F_ANGLE && kind == SERVO_RUN_LIMIT) {
        /* It reads no angle: it goes on to its end, and the servo's supply
         * stays on until the release. */
        CHECK_EQ(hl_state(), SERVO_RUN_ST_DONE);
        given_back();
        return;
    }
    if (servo_screen_rauto_running() || servo_screen_limit_running()
        || ra.armed || g_rig.sup_on) {
        T_FAIL("%s in %s: running %d %d, armed %d, supply %d", k_fault[f],
               ph, servo_screen_rauto_running(),
               servo_screen_limit_running(), ra.armed, g_rig.sup_on);
    }
    all_off();
    servo_run_result_t r;
    if (f < F_RELEASE) {
        CHECK(servo_run_result(&r));
        /* LIMIT RUN reads no angle, and the way back keeps a verdict that
         * stood before it. */
        if (strcmp(ph, ui_servo_str(servo_rauto_phase_str(
                              SERVO_RAUTO_PH_RETURN))) != 0) {
            /* The caller's STOP is a person's; the rig's says nothing of
             * a press, and every other end is an error's. */
            const servo_run_verdict_t v = f == F_TAP ? SERVO_RUN_V_STOPPED
                                                     : SERVO_RUN_V_ABORTED;
            if (r.verdict != v
                && (f == F_TAP || r.verdict != SERVO_RUN_V_FAIL)) {
                T_FAIL("%s in %s: verdict %d", k_fault[f], ph,
                       (int)r.verdict);
            }
            CHECK(r.why[0] != '\0');
            CHECK(f == F_TAP ? r.code == SERVO_RUN_C_STOP
                             : r.code >= SERVO_RUN_C_FAULTS);
        }
    }
    hl_asleep = false;
    rig_stop(false);
    servo_screen_set_link(true);
    if (f == F_LINK) {
        CHECK(rig_link_up(LINK_PROTOCOL_MINOR));
    }
    ra_ms(500u);
    CHECK(!ra.armed);
    given_back();
}

/* The same faults while the start's steps wait for ARMED: no run follows,
 * no ARM after it, and the result names no run. */
TEST_CASE(a_fault_in_the_starts_steps_leaves_no_run)
{
    for (int f = 0; f < (int)F_COUNT; ++f) {
        if (f == F_SAFE || f == F_ERROR || f == F_ANGLE) {
            continue;               /* SAFE already; no reading is due yet */
        }
        for (int kind = 0; kind < 2; ++kind) {
            in_force((servo_run_kind_t)kind);
            ra.no_arm = true;
            hl_press(false);
            ra_ms(2060u);
            hl_lift();
            CHECK_EQ(hl_got, SERVO_RUN_GO);
            CHECK_EQ(hl_state(), SERVO_RUN_ST_STEPS);
            servo_run_status_t st;
            servo_run_status(&st);
            CHECK(st.phase[0] != '\0');
            CHECK(st.step >= 1u && st.step <= st.steps);
            strike((fault_t)f);
            ra_ms(300u);
            ra.no_arm = false;      /* a late ARM would be taken now */
            ra_ms(3000u);
            all_off();
            CHECK_EQ(ra.arms, 0u);
            servo_run_result_t r;
            if (f != F_RELEASE && f != F_ASLEEP) {
                CHECK(servo_run_result(&r));
                CHECK_EQ(r.verdict, f == F_TAP ? SERVO_RUN_V_STOPPED
                                               : SERVO_RUN_V_NOT_STARTED);
                CHECK(f == F_TAP ? r.code == SERVO_RUN_C_STOP
                                 : r.code >= SERVO_RUN_C_FAULTS);
            }
            hl_asleep = false;
            rig_stop(false);
            servo_screen_set_link(true);
            if (f == F_LINK) {
                CHECK(rig_link_up(LINK_PROTOCOL_MINOR));
            }
            ra_ms(500u);
            given_back();
        }
    }
}

/** @brief Every fault as each phase of @p kind's run begins, the run after
 *         it started again; and the run nothing struck to its end. */
static void every_fault(servo_run_kind_t kind)
{
    static char ph[20][48];
    int n = 0;
    CHECK(started(kind));
    while (hl_state() == SERVO_RUN_ST_RUNNING) {
        char b[48];
        hl_phase(b, sizeof(b));
        int i = 0;
        while (i < n && strcmp(ph[i], b) != 0) {
            ++i;
        }
        if (i == n && n < 20) {
            memcpy(ph[n++], b, sizeof(b));
            for (int f = 0; f < (int)F_COUNT; ++f) {
                if (branch()) {
                    struck_in(kind, b, (fault_t)f);
                    CHECK(started(kind));
                    branch_end();
                }
            }
        }
        ra_ms(20u);
    }
    to_done();
    given_back();
    CHECK(n >= 4);
}

TEST_CASE(rudder_auto_ends_safe_from_every_phase)
{
    every_fault(SERVO_RUN_RAUTO);
}

TEST_CASE(limit_run_ends_safe_from_every_phase)
{
    every_fault(SERVO_RUN_LIMIT);
}

int main(void)
{
    RUN(a_fault_in_the_starts_steps_leaves_no_run);
    RUN(rudder_auto_ends_safe_from_every_phase);
    RUN(limit_run_ends_safe_from_every_phase);
    return test_summary("servo_run_faults");
}
