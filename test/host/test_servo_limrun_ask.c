/**
 * @file test_servo_limrun_ask.c
 * @brief LIMIT RUN's asks (servo_ask.h) on the rig of servo_limrun_rig.h, as
 *        test_servo_rauto_ask.c has RUDDER AUTO's.
 *
 * SPDX-License-Identifier: MIT
 */
#include "servo_limrun_rig.h"

/** @brief A run that programs and asks both. */
static void ask_rig(void)
{
    rig_init(0u - 20000u, false);
    g.cfg.from_us = CENTER;
    g.enc = true;
    g.axes = true;
    g.cfg.ask.move = true;
    g.cfg.ask.compare = true;
    snprintf(g.cfg.servo_id, sizeof(g.cfg.servo_id), "KST_X10-0000A");
    g.ident.known = true;
}

/** @brief To the first move's ask.  @return whether it waits */
static bool to_move_ask(void)
{
    return start() && run_to(SERVO_LIMRUN_PH_ASK_MOVE, RUN_MS);
}

/** @brief To the comparison's ask, the first one answered. */
static bool to_servo_ask(void)
{
    g.ident.family = (uint8_t)SERVO_LIMRUN_FAM_HITEC_D;
    return to_move_ask()
           && servo_limrun_answer(&g.run, SERVO_ASK_MOVE, true, g.now)
           && run_to(SERVO_LIMRUN_PH_ASK_SERVO, RUN_MS);
}

TEST_CASE(the_first_move_waits_and_the_run_goes_on_as_without)
{
    uint16_t v[2][2];
    for (int k = 0; k < 2; ++k) {
        ask_rig();
        g.cfg.ask.move = k == 1;
        CHECK(start());
        if (k == 1) {
            CHECK(run_to(SERVO_LIMRUN_PH_ASK_MOVE, RUN_MS));
            const servo_move_seen_t *m = &g.run.ask.seen;
            CHECK(m->taken && m->grav[1].state == SERVO_GRAV_OK);
            CHECK_EQ(m->to_us, 1600u);
            CHECK_EQ(g.cmd, 1600u);
            CHECK_NEAR(m->deg, 9.0f, 0.5f);
            CHECK_NEAR(m->grav[0].g[1], 0.0f, 0.01f);
            CHECK_NEAR(m->grav[1].g[1], sinf(m->deg * 0.01745329f), 0.01f);
            idle_for(SERVO_ASK_MS - 100u);
            CHECK_EQ(g.connects, 0u);
            CHECK(!servo_limrun_answer(&g.run, SERVO_ASK_SERVO, true, g.now));
            CHECK(servo_limrun_answer(&g.run, SERVO_ASK_MOVE, true, g.now));
            CHECK(!servo_limrun_answer(&g.run, SERVO_ASK_MOVE, true, g.now));
        }
        run_for(RUN_MS);
        CHECK_EQ(g.run.verdict, SERVO_LIMRUN_PASS);
        v[k][0] = reg_get(KST_F_LEFT_ANGLE);
        v[k][1] = reg_get(KST_F_RIGHT_ANGLE);
    }
    CHECK(memcmp(v[0], v[1], sizeof(v[0])) == 0);
    /* A run that reads nothing: the search after the answer. */
    ask_rig();
    rig_pin();
    CHECK(to_move_ask());
    CHECK(servo_limrun_answer(&g.run, SERVO_ASK_MOVE, true, g.now));
    CHECK_EQ(g.run.phase, SERVO_LIMRUN_PH_SEARCH);
    run_for(RUN_MS);
    CHECK_EQ(g.run.verdict, SERVO_LIMRUN_FOUND);
}

TEST_CASE(every_end_of_an_ask_is_at_once_with_the_outputs_off_and_nothing_written)
{
    for (int at = 0; at < 2; ++at) {
        for (int e = 0; e < 11; ++e) {
            if (at == 1 ? e == 5 : e > 7) {
                continue;       /* SAFE already; what the wait in the
                                   session alone looks for */
            }
            ask_rig();
            CHECK(at == 0 ? to_move_ask() : to_servo_ask());
            idle_for(700u);
            const uint32_t from = g.now;
            const uint16_t cmd = g.cmd;
            uint32_t within = 11u;      /* the rig's next step */
            servo_test_abort_t why = SERVO_TEST_AB_NONE;
            servo_limrun_why_t own = SERVO_LIMRUN_WHY_TEST;
            switch (e) {
            case 0:
                why = SERVO_TEST_AB_DECLINED;
                CHECK(servo_limrun_answer(&g.run,
                                          at == 0 ? SERVO_ASK_MOVE
                                                  : SERVO_ASK_SERVO,
                                          false, g.now));
                break;
            case 1: why = SERVO_TEST_AB_NO_ANSWER; within = SERVO_ASK_MS; break;
            case 2:
                why = SERVO_TEST_AB_STOP;
                servo_limrun_abort(&g.run, why, g.now);
                break;
            case 3:
                own = SERVO_LIMRUN_WHY_HARD;
                g.extra_ma = 3500;
                within = 60u;
                break;
            case 4:
                why = SERVO_TEST_AB_WIN_STALE;
                g.windows = false;
                within = 300u;
                break;
            case 5: why = SERVO_TEST_AB_DISARMED; g.live = false; break;
            case 6:
                why = SERVO_TEST_AB_SUPPLY_OFF;
                g.sup.output = false;
                within = 110u;
                break;
            case 7:
                why = SERVO_TEST_AB_TRIPPED;
                g.sup.trip = 1u;
                within = 110u;
                break;
            case 8:
                why = SERVO_TEST_AB_SUPPLY_LOST;
                g.sup.online = false;
                within = 110u;
                break;
            case 9:                     /* the meter alone sees the rail */
                why = SERVO_TEST_AB_SUPPLY_OFF;
                g.rail_mv = 2900u;
                within = 60u;
                break;
            default:                    /* the programmer lost the port */
                own = SERVO_LIMRUN_WHY_PROG;
                servo_limrun_refused(&g.run, g.now);
                break;
            }
            for (uint32_t k = 0; k < SERVO_ASK_MS + 1000u
                                 && servo_limrun_running(&g.run); ++k) {
                tick();
            }
            CHECK(g.now - from <= within);
            CHECK_EQ(g.run.verdict, SERVO_LIMRUN_ABORTED);
            CHECK_EQ(g.run.why, own);
            CHECK_EQ(g.run.test_why, why);
            idle_for(3000u);
            CHECK_EQ(g.offs, 1u);
            CHECK_EQ(g.leaves, (unsigned)at);   /* the port given back */
            CHECK(g.released);
            CHECK(!g.live);
            CHECK_EQ(g.cmd, cmd);
            CHECK_EQ(g.write_ops, 0u);
            CHECK(!servo_limrun_restore(&g.run));
        }
    }
}

TEST_CASE(the_comparison_comes_before_a_write_and_only_there)
{
    ask_rig();
    g.cfg.set_pulses = true;
    CHECK(to_servo_ask());
    CHECK_EQ(g.run.ask.diff, SERVO_DIFF_MODEL);
    CHECK_EQ(g.write_ops, 0u);
    CHECK(servo_limrun_programming(&g.run) && servo_limrun_switching(&g.run));
    CHECK(servo_limrun_answer(&g.run, SERVO_ASK_SERVO, true, g.now));
    run_for(RUN_MS);
    CHECK_EQ(g.pulse_ops, 1u);
    CHECK_EQ(g.run.verdict, SERVO_LIMRUN_PASS);
    /* A search writes nothing and asks nothing; the servo is told. */
    ask_rig();
    g.cfg.program = false;
    g.cfg.ask.move = false;
    g.ident.family = (uint8_t)SERVO_LIMRUN_FAM_HITEC_D;
    CHECK(start());
    run_for(RUN_MS);
    CHECK(g.run.verdict == SERVO_LIMRUN_FOUND);
    CHECK(g.run.ask.is.known);
}

/* What the supply and the meter tell of the time before the ask is the
 * session's own off and on; new set points are the session's as well. */
TEST_CASE(readings_from_before_the_ask_end_nothing)
{
    ask_rig();
    CHECK(to_servo_ask());
    g.sup_feed = false;
    servo_test_reading_t r = g.sup;
    r.output = false;
    r.taken_ms = g.run.phase_ms;
    servo_limrun_supply(&g.run, &r, g.now);
    servo_test_win_t w;
    memset(&w, 0, sizeof(w));
    w.current = w.voltage = true;
    w.taken_ms = g.run.phase_ms + SERVO_TEST_WIN_MS - 1u;
    servo_limrun_window(&g.run, &w);
    r = g.sup;
    r.set_v = 5.0f;
    r.taken_ms = g.now + 1u;
    servo_limrun_supply(&g.run, &r, g.now);
    CHECK(servo_limrun_running(&g.run));
    ++w.taken_ms;
    servo_limrun_window(&g.run, &w);
    CHECK_EQ(g.run.test_why, SERVO_TEST_AB_SUPPLY_OFF);
}

/* The answer lets the run go on to rules of its own, which may refuse the
 * servo: the port the ask waited in is given back by that end as well. */
TEST_CASE(a_servo_refused_after_the_answer_gives_the_port_back)
{
    ask_rig();
    rig_pulses(7000, 23000);        /* past PULSE MIN 800us, MAX 2200us */
    CHECK(to_servo_ask());
    CHECK(servo_limrun_answer(&g.run, SERVO_ASK_SERVO, true, g.now));
    CHECK_EQ(g.run.verdict, SERVO_LIMRUN_FAIL);
    CHECK_EQ(g.run.why, SERVO_LIMRUN_WHY_RANGE);
    idle_for(3000u);
    CHECK_EQ(g.leaves, 1u);
    CHECK_EQ(g.write_ops, 0u);
    CHECK(g.released);
}

TEST_CASE(an_angle_that_never_rests_ends_the_first_move)
{
    ask_rig();
    g.restless = true;
    CHECK(start());
    const uint32_t at = g.now;
    run_for(RUN_MS);
    CHECK_EQ(g.run.why, SERVO_LIMRUN_WHY_NOT_STILL);
    CHECK_EQ(g.run.verdict, SERVO_LIMRUN_ABORTED);
    CHECK(g.run.end_ms - at <= SERVO_ASK_WAIT_MS + 20u);
    CHECK_EQ(g.offs, 1u);
    CHECK_EQ(g.connects, 0u);
}

TEST_CASE(the_family_is_the_one_that_answers)
{
    ask_rig();
    g.cfg.ask.move = false;
    g.cfg.ask.compare = false;
    g.one_family = true;
    g.answers_as = (uint8_t)SERVO_LIMRUN_FAM_HITEC_C;
    g.cfg.ask.more[0] = (uint8_t)SERVO_LIMRUN_FAM_HITEC_D;
    g.cfg.ask.more[1] = (uint8_t)SERVO_LIMRUN_FAM_HITEC_C;
    g.cfg.ask.more_n = 2u;
    CHECK(start());
    run_for(RUN_MS);
    CHECK_EQ(g.run.cfg.family, SERVO_LIMRUN_FAM_HITEC_C);
    CHECK_EQ(g.run.verdict, SERVO_LIMRUN_PASS);
    /* A question while another family is left, and no session after the
     * servo was read. */
    CHECK_EQ(g.probes, 2u);
    CHECK(g.connects > 3u);
    ask_rig();
    g.cfg.ask.move = false;
    g.one_family = true;
    g.answers_as = 9u;
    g.cfg.ask.more[0] = (uint8_t)SERVO_LIMRUN_FAM_HITEC_D;
    g.cfg.ask.more_n = 1u;
    CHECK(start());
    run_for(RUN_MS);
    idle_for(1000u);
    CHECK_EQ(g.run.why, SERVO_LIMRUN_WHY_NOT_HITEC);
    CHECK_EQ(g.connects, 2u);
    CHECK_EQ(g.probes, 1u);
    CHECK_EQ(g.leaves, 2u);
}

TEST_CASE(a_start_that_cannot_ask_is_refused)
{
    ask_rig();
    g.enc = false;                      /* no angle to take */
    CHECK(!start());
    ask_rig();
    g.cfg.ask.more_n = 3u;
    CHECK(!start());
    ask_rig();
    g.cfg.ask.more_n = 1u;
    g.cfg.ask.more[0] = (uint8_t)SERVO_LIMRUN_FAM_COUNT;
    CHECK(!start());
    ask_rig();
    g.cfg.ask.more_n = 1u;
    g.cfg.set_pulses = true;            /* KST's registers alone */
    CHECK(!start());
}

int main(void)
{
    RUN(the_first_move_waits_and_the_run_goes_on_as_without);
    RUN(every_end_of_an_ask_is_at_once_with_the_outputs_off_and_nothing_written);
    RUN(the_comparison_comes_before_a_write_and_only_there);
    RUN(readings_from_before_the_ask_end_nothing);
    RUN(a_servo_refused_after_the_answer_gives_the_port_back);
    RUN(an_angle_that_never_rests_ends_the_first_move);
    RUN(the_family_is_the_one_that_answers);
    RUN(a_start_that_cannot_ask_is_refused);
    return test_summary("servo_limrun_ask");
}
