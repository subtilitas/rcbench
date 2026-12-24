/**
 * @file test_servo_rauto_ask.c
 * @brief RUDDER AUTO's asks (servo_ask.h) on the rig of servo_rauto_rig.h.
 *
 * The failures this is about: a value written before the answer; a pause
 * that does not end after 30s, or that a STOP, an error or a lost angle does
 * not end at once with every output off; an answer to another ask taken; a
 * run that writes with the wrong programmer.
 *
 * SPDX-License-Identifier: MIT
 */
#include "servo_rauto_rig.h"

/** @brief A run that asks both, on a servo that needs writes. */
static void ask_rig(void)
{
    rig_init(0u - 20000u);
    g.cfg.from_us = RCENTER;
    g.cfg.ask.move = true;
    g.cfg.ask.compare = true;
    snprintf(g.cfg.servo_id, sizeof(g.cfg.servo_id), "KST_X10-0000A");
    g.ident.known = true;
    g.axes = true;
}

/** @brief To the first move's ask.  @return whether it waits */
static bool to_move_ask(void)
{
    return start() && run_to(SERVO_RAUTO_PH_ASK_MOVE, RAUTO_MS);
}

/** @brief To the comparison's ask, the first one answered. */
static bool to_servo_ask(void)
{
    g.ident.family = (uint8_t)SERVO_RAUTO_FAM_HITEC_D;  /* not the label's */
    return to_move_ask()
           && servo_rauto_answer(&g.run, SERVO_ASK_MOVE, true, g.now)
           && run_to(SERVO_RAUTO_PH_ASK_SERVO, RAUTO_MS);
}

TEST_CASE(the_first_move_shows_gravity_and_writes_nothing)
{
    ask_rig();
    CHECK(to_move_ask());
    const servo_move_seen_t *m = &g.run.ask.seen;
    CHECK(m->taken && m->grav[1].state == SERVO_GRAV_OK);
    CHECK_EQ(m->from_us, RCENTER);
    CHECK_EQ(m->to_us, 1600u);
    CHECK_EQ(g.cmd, 1600u);
    CHECK_NEAR(m->deg, rig_target(1600u), 0.01f);
    CHECK_NEAR(m->grav[0].g[1], 0.0f, 0.001f);
    CHECK_NEAR(m->grav[1].g[1], sinf(m->deg * 0.01745329f), 0.001f);
    CHECK_EQ(g.cmd_hi, 1600u);
    CHECK_EQ(g.cmd_lo, RCENTER);
    idle_for(SERVO_ASK_MS - 100u);
    CHECK(servo_rauto_running(&g.run));
    CHECK_EQ(g.connects, 0u);
    CHECK_EQ(g.write_ops, 0u);
    /* Go on: the run as without the ask, to its PASS. */
    CHECK(!servo_rauto_answer(&g.run, SERVO_ASK_SERVO, true, g.now));
    CHECK(!servo_rauto_answer(&g.run, SERVO_ASK_NONE, true, g.now));
    CHECK(servo_rauto_answer(&g.run, SERVO_ASK_MOVE, true, g.now));
    CHECK(!servo_rauto_answer(&g.run, SERVO_ASK_MOVE, false, g.now));
    run_for(RAUTO_MS);
    CHECK_EQ(g.run.verdict, SERVO_RAUTO_PASS);
    CHECK(g.write_ops > 0u);
    CHECK_EQ(g.run.ask.diff, 0u);           /* no second ask: no difference */
}

/* The throws in the order the first move showed: taken while its ask waits,
 * as servo_rauto_start() takes them, and by no other time. */
TEST_CASE(the_throws_are_put_in_order_while_the_first_ask_waits)
{
    static const float swapped[2] = { 12.0f, 14.0f };
    static const float small[2] = { 12.0f, 0.5f };
    ask_rig();
    CHECK(!servo_rauto_retarget(&g.run, swapped));
    CHECK(to_move_ask());
    CHECK(!servo_rauto_retarget(&g.run, NULL));
    CHECK(!servo_rauto_retarget(&g.run, small));
    CHECK(servo_rauto_retarget(&g.run, swapped));
    CHECK(servo_rauto_answer(&g.run, SERVO_ASK_MOVE, true, g.now));
    CHECK(!servo_rauto_retarget(&g.run, swapped));
    run_for(RAUTO_MS);
    CHECK_EQ(g.run.verdict, SERVO_RAUTO_PASS);
    CHECK_NEAR(g.run.vdeg[0], 12.0f, 0.6f);
    CHECK_NEAR(g.run.vdeg[1], 14.0f, 0.6f);
}

TEST_CASE(the_ways_of_a_run_after_its_answer_are_the_same_as_without)
{
    uint16_t v[2][2];
    unsigned writes[2];
    for (int k = 0; k < 2; ++k) {
        ask_rig();
        g.cfg.ask.move = k == 1;
        CHECK(start());
        if (k == 1) {
            CHECK(run_to(SERVO_RAUTO_PH_ASK_MOVE, RAUTO_MS));
            CHECK(servo_rauto_answer(&g.run, SERVO_ASK_MOVE, true, g.now));
        }
        run_for(RAUTO_MS);
        CHECK_EQ(g.run.verdict, SERVO_RAUTO_PASS);
        memcpy(v[k], g.v, sizeof(g.v));
        writes[k] = g.write_ops;
    }
    CHECK(memcmp(v[0], v[1], sizeof(v[0])) == 0);
    CHECK_EQ(writes[0], writes[1]);
}

/** @brief What ends an ask. */
typedef enum {
    END_ANSWER = 0, END_LATE, END_STOP, END_HARD, END_METER, END_ANGLE,
    END_SAFE, END_RAIL, END_PROG, ENDS
} end_t;

TEST_CASE(every_end_of_an_ask_is_at_once_with_the_outputs_off_and_nothing_written)
{
    static const servo_test_abort_t k_test[ENDS] = {
        SERVO_TEST_AB_DECLINED, SERVO_TEST_AB_NO_ANSWER, SERVO_TEST_AB_STOP,
        SERVO_TEST_AB_NONE, SERVO_TEST_AB_WIN_STALE, SERVO_TEST_AB_NONE,
        SERVO_TEST_AB_DISARMED, SERVO_TEST_AB_SUPPLY_OFF, SERVO_TEST_AB_NONE,
    };
    for (int at = 0; at < 2; ++at) {
        for (int e = 0; e < (int)ENDS; ++e) {
            if (at == 1 ? e == (int)END_SAFE : e > (int)END_SAFE) {
                continue;               /* a session is SAFE already; the
                                           last two are of the session */
            }
            ask_rig();
            CHECK(at == 0 ? to_move_ask() : to_servo_ask());
            idle_for(700u);
            const uint32_t from = g.now;
            const uint16_t cmd = g.cmd;
            uint32_t within = 5u;
            switch ((end_t)e) {
            case END_ANSWER:
                CHECK(servo_rauto_answer(&g.run,
                                         at == 0 ? SERVO_ASK_MOVE
                                                 : SERVO_ASK_SERVO,
                                         false, g.now));
                break;
            case END_LATE: within = SERVO_ASK_MS; break;
            case END_STOP:
                servo_rauto_abort(&g.run, SERVO_TEST_AB_STOP, g.now);
                break;
            case END_HARD: g.extra_ma = 3500; within = 60u; break;
            case END_METER: g.windows = false; within = 300u; break;
            case END_ANGLE:
                g.lost_from = g.now;
                g.lost_to = g.now + 60000u;
                within = SERVO_GAP_MAX_MS + 50u;
                break;
            case END_RAIL: g.no_rail = true; within = 60u; break;
            case END_PROG: servo_rauto_refused(&g.run, g.now); break;
            default: g.live = false; break;
            }
            for (uint32_t k = 0; k < SERVO_ASK_MS + 1000u
                                 && servo_rauto_running(&g.run); ++k) {
                tick();
            }
            CHECK(g.now - from <= within);
            CHECK_EQ(g.run.verdict, SERVO_RAUTO_ABORTED);
            CHECK_EQ(g.run.test_why, k_test[e]);
            CHECK_EQ(g.run.ask.kind, SERVO_ASK_NONE);
            idle_for(3000u);
            CHECK_EQ(g.offs, 1u);
            CHECK_EQ(g.leaves, (unsigned)at);   /* the port given back */
            CHECK(g.released);
            CHECK(!g.live);
            CHECK_EQ(g.cmd, cmd);           /* no pulse after the end */
            CHECK_EQ(g.write_ops, 0u);
            CHECK(!g.run.programmed);
            CHECK(!servo_rauto_restore(&g.run));
        }
    }
}

TEST_CASE(no_answer_ends_it_30s_after_the_ask_and_not_before)
{
    ask_rig();
    CHECK(to_move_ask());
    const uint32_t at = g.run.ask.from_ms;
    while (servo_rauto_running(&g.run)) {
        tick();
    }
    CHECK_EQ(g.now - at, SERVO_ASK_MS);
    CHECK(!servo_rauto_answer(&g.run, SERVO_ASK_MOVE, true, g.now));
    CHECK_EQ(g.connects, 0u);
}

TEST_CASE(a_different_servo_waits_before_the_pulse_write)
{
    ask_rig();
    CHECK(to_servo_ask());
    CHECK_EQ(g.run.ask.diff, SERVO_DIFF_MODEL);
    CHECK(servo_rauto_programming(&g.run));
    CHECK(servo_rauto_switching(&g.run));
    CHECK_EQ(g.write_ops, 0u);
    CHECK_EQ(g.leaves, 0u);
    CHECK(!g.live);
    CHECK(servo_rauto_answer(&g.run, SERVO_ASK_SERVO, true, g.now));
    run_for(RAUTO_MS);
    CHECK_EQ(g.run.verdict, SERVO_RAUTO_PASS);
    CHECK(g.pulse_ops == 1u);
    /* Without the ask a different servo is written as before. */
    ask_rig();
    g.cfg.ask.move = false;
    g.cfg.ask.compare = false;
    g.ident.family = (uint8_t)SERVO_RAUTO_FAM_HITEC_D;
    CHECK(start());
    run_for(RAUTO_MS);
    CHECK_EQ(g.run.verdict, SERVO_RAUTO_PASS);
}

TEST_CASE(a_surface_that_never_rests_ends_the_first_move)
{
    ask_rig();
    g.jitter = true;
    CHECK(start());
    run_for(RAUTO_MS);
    CHECK_EQ(g.run.why, SERVO_RAUTO_WHY_NOT_STILL);
    CHECK_EQ(g.run.verdict, SERVO_RAUTO_FAIL);
    CHECK_EQ(g.connects, 0u);
    CHECK(ended_safe());
    CHECK(!g.run.ask.seen.taken);
}

TEST_CASE(the_family_is_the_one_that_answers)
{
    for (uint8_t fam = 0u; fam < 3u; ++fam) {
        ask_rig();
        g.cfg.ask.compare = false;
        g.one_family = true;
        g.answers_as = fam;
        g.cfg.ask.more[0] = (uint8_t)SERVO_RAUTO_FAM_HITEC_D;
        g.cfg.ask.more[1] = (uint8_t)SERVO_RAUTO_FAM_HITEC_C;
        g.cfg.ask.more_n = 2u;
        CHECK(to_move_ask());
        CHECK(servo_rauto_answer(&g.run, SERVO_ASK_MOVE, true, g.now));
        run_for(RAUTO_MS);
        CHECK_EQ(g.run.verdict, SERVO_RAUTO_PASS);
        CHECK_EQ(g.run.cfg.family, fam);
        CHECK_EQ(g.pulse_ops, fam == SERVO_RAUTO_FAM_KST ? 1u : 0u);
        /* A question while another family is left, and no session after
         * the servo was read. */
        CHECK_EQ(g.probes, fam < 2u ? fam + 1u : 2u);
        CHECK(g.connects > g.probes);
    }
    /* None answers: the last one's end, the port given back. */
    ask_rig();
    g.cfg.ask.move = false;
    g.one_family = true;
    g.answers_as = 9u;
    g.cfg.ask.more[0] = (uint8_t)SERVO_RAUTO_FAM_HITEC_D;
    g.cfg.ask.more_n = 1u;
    CHECK(start());
    run_for(RAUTO_MS);
    CHECK_EQ(g.run.why, SERVO_RAUTO_WHY_NO_SERVO);
    CHECK_EQ(g.connects, 2u);
    CHECK_EQ(g.probes, 1u);
    idle_for(1000u);
    CHECK_EQ(g.leaves, 2u);
    CHECK_EQ(g.write_ops, 0u);
    /* The LEAVE between two of them fails: no second CONNECT. */
    ask_rig();
    g.cfg.ask.move = false;
    g.one_family = true;
    g.answers_as = 9u;
    g.leave_fails = true;
    g.cfg.ask.more_n = 1u;
    CHECK(start());
    run_for(RAUTO_MS);
    CHECK_EQ(g.run.why, SERVO_RAUTO_WHY_PROG);
    CHECK_EQ(g.connects, 1u);
    CHECK_EQ(g.offs, 1u);
}

TEST_CASE(a_margin_with_a_hitec_servo_found_writes_nothing)
{
    ask_rig();
    g.cfg.ask.move = false;
    g.cfg.margin_pct = 10u;
    g.one_family = true;
    g.answers_as = (uint8_t)SERVO_RAUTO_FAM_HITEC_C;
    g.cfg.ask.more[0] = (uint8_t)SERVO_RAUTO_FAM_HITEC_C;
    g.cfg.ask.more_n = 1u;
    CHECK(start());
    run_for(RAUTO_MS);
    CHECK_EQ(g.run.why, SERVO_RAUTO_WHY_RESERVE);
    CHECK_EQ(g.run.verdict, SERVO_RAUTO_FAIL);
    CHECK_EQ(g.write_ops, 0u);
    CHECK(!g.run.programmed);
}

TEST_CASE(a_start_with_families_there_are_not_is_refused)
{
    ask_rig();
    g.cfg.ask.more_n = 3u;
    CHECK(!start());
    ask_rig();
    g.cfg.ask.more_n = 2u;
    g.cfg.ask.more[1] = 3u;
    CHECK(!start());
}

int main(void)
{
    RUN(the_first_move_shows_gravity_and_writes_nothing);
    RUN(the_throws_are_put_in_order_while_the_first_ask_waits);
    RUN(the_ways_of_a_run_after_its_answer_are_the_same_as_without);
    RUN(every_end_of_an_ask_is_at_once_with_the_outputs_off_and_nothing_written);
    RUN(no_answer_ends_it_30s_after_the_ask_and_not_before);
    RUN(a_different_servo_waits_before_the_pulse_write);
    RUN(a_surface_that_never_rests_ends_the_first_move);
    RUN(the_family_is_the_one_that_answers);
    RUN(a_margin_with_a_hitec_servo_found_writes_nothing);
    RUN(a_start_with_families_there_are_not_is_refused);
    return test_summary("servo_rauto_ask");
}
