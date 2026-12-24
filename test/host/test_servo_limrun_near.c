/*
 * The limit run's ends near the center, against the modelled servo.
 *
 * Under test: an end at the center and an end under
 * SERVO_LIMRUN_END_MIN_PCT of the travel are written on neither side, after
 * the first search and after the overset's; the check beside the center, its
 * time, its range, and a stop on the other side that is no stall; the
 * values before a failed run, which the quarter counts on
 * (servo_limrun_base.h).
 *
 * The rig is servo_limrun_rig.h.
 *
 * SPDX-License-Identifier: MIT
 */
#include "servo_limrun_base.h"
#include "servo_limrun_rig.h"

/**
 * @brief A programming servo of 0.12A free with a hard stop on one side,
 *        0.9A against it, its NEUTRAL set.
 * @param side    SERVO_LIMRUN_LO or SERVO_LIMRUN_HI.
 * @param off     How far the stop lies from 1500us, us.
 * @param neutral NEUTRAL, 0.1us.
 * @return false when the register does not hold that NEUTRAL.
 */
static bool rig_near_stop(uint8_t side, uint16_t off, int32_t neutral)
{
    rig_init(0u, false);
    uint16_t raw = 0u, p[3];
    if (!kst_field_raw_from_display(KST_F_NEUTRAL, neutral, &raw)) {
        return false;
    }
    reg_set(KST_F_NEUTRAL, raw);
    pulses_of(p);
    g.servo.cfg.bind_us = 2u;
    g.servo.cfg.stall_a = 0.9f;
    if (side == SERVO_LIMRUN_HI) {
        g.servo.cfg.stop_hi_us = (uint16_t)(CENTER + off);
        g.servo.cfg.stop_lo_us = 850u;
    } else {
        g.servo.cfg.stop_lo_us = (uint16_t)(CENTER - off);
        g.servo.cfg.stop_hi_us = 2150u;
    }
    return p[0] == (uint16_t)neutral;
}

/* An end at the center, bound at 10, 20 or 30us: with programming the run
 * fails before any write, on either side and with NEUTRAL a rounding to
 * either side of the center; without, it is reported with what was
 * measured.  A stop at 32us binds at 40us: an end past the center, too near
 * to be programmed all the same (below). */
TEST_CASE(an_end_at_the_center_is_never_programmed)
{
    static const int32_t k_n[] = { 14998, 15000, 15002 };
    static const uint16_t k_off[] = { 2u, 5u, 10u, 15u, 20u, 25u, 32u };
    for (uint8_t side = 0; side < 2u; ++side) {
        for (unsigned n = 0; n < 3u; ++n) {
            for (unsigned o = 0; o < 7u; ++o) {
                for (int prog = 0; prog < 2; ++prog) {
                    CHECK(rig_near_stop(side, k_off[o], k_n[n]));
                    g.cfg.program = prog != 0;
                    CHECK(start());
                    run_for(RUN_MS);
                    const servo_limrun_side_t *e = &g.run.first[side];
                    const uint16_t bind =
                        (uint16_t)(k_off[o] / 10u * 10u + 10u);
                    CHECK(e->bound);
                    CHECK_EQ(e->bind_us, side == SERVO_LIMRUN_HI
                                             ? CENTER + bind : CENTER - bind);
                    if (bind > 30u) {
                        CHECK(g.run.why != SERVO_LIMRUN_WHY_CENTER);
                        CHECK_EQ(g.run.why, prog ? SERVO_LIMRUN_WHY_NEAR
                                                 : SERVO_LIMRUN_WHY_NONE);
                        CHECK_EQ(g.write_ops, 0u);
                        CHECK_EQ(e->limit_us, side == SERVO_LIMRUN_HI
                                                  ? CENTER + 5u : CENTER - 5u);
                        continue;
                    }
                    CHECK_EQ(e->limit_us, CENTER);
                    CHECK_EQ(g.write_ops, 0u);
                    CHECK_EQ(reg_get(KST_F_LEFT_ANGLE), 150u);
                    CHECK_EQ(reg_get(KST_F_RIGHT_ANGLE), 150u);
                    CHECK(!servo_limrun_restore(&g.run));
                    CHECK(strstr(g.report, "check by hand that the linkage "
                                           "moves freely") != NULL);
                    if (prog == 0) {
                        CHECK_EQ(g.run.verdict, SERVO_LIMRUN_FOUND);
                        continue;
                    }
                    CHECK_EQ(g.run.verdict, SERVO_LIMRUN_FAIL);
                    CHECK_EQ(g.run.why, SERVO_LIMRUN_WHY_CENTER);
                    CHECK_EQ(servo_limrun_why_str(&g.run),
                             SERVO_STR_L_WHY_CENTER);
                    idle_for(200u);     /* the bench switches */
                    CHECK(!g.live);
                }
            }
        }
    }
}

/* An end under 25% of its side's travel, PULSE LOWER or PULSE UPPER from
 * NEUTRAL, is not written, and the other side neither: FAIL before a write,
 * the share and what to do in the report.  At 25% and over it is.  The end
 * lies 145us out. */
TEST_CASE(an_end_under_a_quarter_of_the_travel_is_not_written)
{
    static const struct { int32_t span; unsigned pct; } k[] = {
        { 6040, 24u }, { 5810, 24u }, { 5800, 25u }, { 5570, 26u },
    };
    for (uint8_t side = 0; side < 2u; ++side) {
        for (unsigned i = 0; i < sizeof k / sizeof k[0]; ++i) {
            /* Between 170 and 180us, as the horn goes 600us in the span. */
            CHECK(rig_near_stop(side, (uint16_t)(175 * 6000 / k[i].span),
                                15000));
            if (side == SERVO_LIMRUN_HI) {
                g.servo.cfg.stop_lo_us = 1150u;     /* bound too */
            } else {
                g.servo.cfg.stop_hi_us = 1880u;
            }
            rig_pulses(15000 - k[i].span, 15000 + k[i].span);
            uint16_t p[3];
            pulses_of(p);
            const uint32_t span = side == SERVO_LIMRUN_HI
                                      ? (uint32_t)p[2] - p[0]
                                      : (uint32_t)p[0] - p[1];
            CHECK_EQ(145000u / span, k[i].pct);
            CHECK(start());
            run_for(RUN_MS);
            CHECK_EQ(g.run.first[side].limit_us,
                     side == SERVO_LIMRUN_HI ? CENTER + 145u : CENTER - 145u);
            CHECK(g.run.first[1 - side].bound);
            char line[96];
            snprintf(line, sizeof(line), "%sat %u%% of the travel, under "
                     "25%%: not written",
                     side == SERVO_LIMRUN_HI ? "High end:       "
                                             : "Low end:        ", k[i].pct);
            if (k[i].pct >= SERVO_LIMRUN_END_MIN_PCT) {
                CHECK(g.run.why != SERVO_LIMRUN_WHY_NEAR);
                CHECK(g.write_ops > 0u);
                CHECK(!g.run.near[0] && !g.run.near[1]);
                CHECK(strstr(g.report, "not written") == NULL);
                continue;
            }
            CHECK_EQ(g.run.verdict, SERVO_LIMRUN_FAIL);
            CHECK_EQ(g.run.why, SERVO_LIMRUN_WHY_NEAR);
            CHECK(g.run.near[side]);
            CHECK(!g.run.near[1 - side]);
            CHECK_EQ(g.run.end_pct[side], k[i].pct);
            CHECK_EQ(g.write_ops, 0u);
            CHECK(!servo_limrun_restore(&g.run));
            CHECK(strstr(g.report, line) != NULL);
            CHECK(strstr(g.report, "set its value by hand on SERVO") != NULL);
            CHECK(strstr(g.report, "FAIL - an end too near the center")
                  != NULL);
            idle_for(200u);             /* the bench switches */
            CHECK(!g.live);
        }
    }
}

/**
 * @brief The search of the high side with a current by position, the low
 *        side free; every sample 50mA else.
 * @param at     Where it rises first, us from 1500us.
 * @param ma     The current from there on, mA.
 * @param both   The servo holds with it everywhere once it was there.
 * @param back_ma The current from 10us on the other side on, 0 for none.
 * @return the time the check took, ms; 0 without one
 */
static uint32_t rig_check(int at, int ma, bool both, int back_ma)
{
    rig_init(0u, false);
    g.cfg.program = false;
    g.fixed = true;
    CHECK(start());
    uint32_t from = 0u, took = 0u;
    bool in = false, was = false;
    while (servo_limrun_running(&g.run)) {
        const int d = (int)g.cmd - (int)CENTER;
        const bool hi = g.run.phase == SERVO_LIMRUN_PH_SEARCH
                        && g.run.side == SERVO_LIMRUN_HI;
        was = was || (hi && d >= at);
        g.extra_ma = hi && (d >= at || (both && was)) ? ma : 50;
        if (hi && back_ma != 0 && was && d <= -10) {
            g.extra_ma = back_ma;
        }
        const bool now = hi && g.run.lf.check != SERVO_LIMIT_CHECK_NONE;
        if (now && !in) {
            from = g.now;
        }
        if (in && !now) {
            took += g.now - from;
        }
        in = now;
        tick();
    }
    return took;
}

/* What a check adds to a side's search, 50ms windows and the ramp: one
 * round, the servo's own holding current, and two, a stop. */
TEST_CASE(a_check_takes_under_three_seconds)
{
    static const struct { int at; bool both; uint32_t lo, hi; } k[] = {
        { 10, true, 800u, 1100u },  { 10, false, 1700u, 2100u },
        { 20, true, 800u, 1300u },  { 20, false, 1700u, 2600u },
    };
    for (unsigned i = 0; i < 4u; ++i) {
        const uint32_t ms = rig_check(k[i].at, k[i].both ? 300 : 600,
                                      k[i].both, 0);
        if (ms < k[i].lo || ms > k[i].hi) {
            T_FAIL("case %u: %ums", i, (unsigned)ms);
        }
        CHECK_EQ(g.run.verdict, k[i].both ? SERVO_LIMRUN_FREE
                                          : SERVO_LIMRUN_FOUND);
    }
}

/* A stop on the other side with more than the stall rule's 1.0A: the check
 * leaves it in under 400ms, and no run ends for stall. */
TEST_CASE(a_check_is_no_stall_at_a_stop_on_the_other_side)
{
    for (int at = 10; at <= 20; at += 10) {
        CHECK(rig_check(at, 250, true, 1400) > 0u);
        CHECK_EQ(g.run.verdict, SERVO_LIMRUN_FREE);
        CHECK_EQ(g.run.why, SERVO_LIMRUN_WHY_NONE);
    }
}

/* Both ends too near: both named, nothing written. */
TEST_CASE(two_ends_too_near_are_both_named)
{
    CHECK(rig_near_stop(SERVO_LIMRUN_HI, 102u, 15000));
    g.servo.cfg.stop_lo_us = CENTER - 62u;
    CHECK(start());
    run_for(RUN_MS);
    CHECK_EQ(g.run.why, SERVO_LIMRUN_WHY_NEAR);
    CHECK(g.run.near[0] && g.run.near[1]);
    CHECK_EQ(g.run.end_pct[0], 5u);     /* 35us of 600us */
    CHECK_EQ(g.run.end_pct[1], 12u);    /* 75us */
    CHECK_EQ(g.write_ops, 0u);
}

/* A load sets in at 100us after a write: the overset's search ends there,
 * and that end is held to the same quarter of the travel at the read. */
TEST_CASE(an_overset_search_that_ends_too_near_fails)
{
    rig_init(0u, false);
    CHECK(start());
    while (servo_limrun_running(&g.run)
           && !(g.run.phase == SERVO_LIMRUN_PH_PROBE
                && g.run.side == SERVO_LIMRUN_HI)) {
        tick();
    }
    g.servo.cfg.stop_hi_us = CENTER + 100u;
    const unsigned ops = g.write_ops;
    run_for(RUN_MS);
    CHECK_EQ(g.run.verdict, SERVO_LIMRUN_FAIL);
    CHECK_EQ(g.run.why, SERVO_LIMRUN_WHY_NEAR);
    CHECK(g.run.near[SERVO_LIMRUN_HI]);
    CHECK(g.run.v1[SERVO_LIMRUN_HI] < g.run.v0[SERVO_LIMRUN_HI]);
    CHECK_EQ(g.run.end_pct[SERVO_LIMRUN_HI],
             (10u * g.run.probe.limit_us - 15002u)
                 * g.run.v1[SERVO_LIMRUN_HI] * 100u
                 / ((g.run.pulse_now[SERVO_LIMRUN_P_UPPER] - 15002u)
                    * g.run.v0[SERVO_LIMRUN_HI]));
    CHECK_EQ(g.write_ops, ops);
    CHECK(servo_limrun_restore(&g.run));
}

/* The check beside the center goes no further to the other side than the
 * run may: PULSE MIN 5us under PULSE CENTER. */
TEST_CASE(a_check_keeps_to_the_range_of_the_run)
{
    for (int side = 0; side < 2; ++side) {
        CHECK(rig_near_stop((uint8_t)side, 5u, 15000));
        rig_pin();
        g.cfg.program = false;
        g.cfg.min_us = side == SERVO_LIMRUN_HI ? CENTER - 5u : 1000u;
        g.cfg.max_us = side == SERVO_LIMRUN_HI ? 2000u : CENTER + 5u;
        CHECK(start());
        run_for(RUN_MS);
        CHECK_EQ(g.run.verdict, SERVO_LIMRUN_FOUND);
        CHECK(g.run.first[side].bound);
        CHECK(g.cmd_lo >= g.cfg.min_us);
        CHECK(g.cmd_hi <= g.cfg.max_us);
    }
}

/* The linkage jams beside the center after a write: the overset's search
 * ends there, no final value is worked out from it, RESTORE is offered. */
TEST_CASE(an_overset_search_that_ends_at_the_center_fails)
{
    rig_init(0u, false);
    CHECK(start());
    while (servo_limrun_running(&g.run)
           && !(g.run.phase == SERVO_LIMRUN_PH_PROBE
                && g.run.side == SERVO_LIMRUN_HI)) {
        tick();
    }
    g.servo.cfg.stop_hi_us = CENTER + 10u;
    const unsigned ops = g.write_ops;
    run_for(RUN_MS);
    CHECK_EQ(g.run.verdict, SERVO_LIMRUN_FAIL);
    CHECK_EQ(g.run.why, SERVO_LIMRUN_WHY_CENTER);
    CHECK_EQ(g.write_ops, ops);
    CHECK(servo_limrun_restore(&g.run));
}

/* The values kept from before a failed run: for the servo they belong to, over
 * a second failed run, until one passes or the servo holds them again. */
TEST_CASE(the_values_before_a_failed_run_stay_for_that_servo)
{
    servo_limrun_servo_t sv, got;
    memset(&sv, 0, sizeof(sv));
    sv.ok = true;
    sv.angle[0] = 150u;
    sv.angle[1] = 140u;
    const servo_limrun_base_run_t failed = {
        .restore = true, .left = { 86u, 80u }, .sent = { 86u, 70u },
        .side = { 1, 0 }, .backup = "HITEC001.TXT",
    };
    const servo_limrun_base_run_t again = {
        .restore = true, .left = { 60u, 50u }, .sent = { 60u, 50u },
        .side = { -1, -1 }, .backup = "HITEC002.TXT",
    };
    const servo_limrun_base_run_t passed = { .passed = true };
    const servo_limrun_base_run_t nothing = { .left = { 1u, 1u } };
    static const struct { uint8_t fam; const char *unit; } k[] = {
        { SERVO_LIMRUN_FAM_KST, "" }, { SERVO_LIMRUN_FAM_HITEC_D, "" },
        { SERVO_LIMRUN_FAM_HITEC_C, "0012345" },
    };
    for (unsigned i = 0; i < 3u; ++i) {
        const bool kst = k[i].fam == SERVO_LIMRUN_FAM_KST;
        servo_limrun_base_t b;
        memset(&b, 0, sizeof(b));
        sv.ident.family = k[i].fam;
        snprintf(sv.ident.unit, sizeof(sv.ident.unit), "%s", k[i].unit);
        got = sv;
        servo_limrun_base_give(&b, &got, true);
        CHECK_EQ(got.base[0], 0u);
        servo_limrun_base_end(&b, &got, &nothing);
        CHECK(!b.on);
        servo_limrun_base_end(&b, &got, &failed);
        CHECK(b.on);
        /* The servo as the run left it, or with the write that may have
         * landed. */
        for (int landed = 0; landed < 2; ++landed) {
            got = sv;
            got.angle[0] = 86u;
            got.angle[1] = landed ? 70u : 80u;
            servo_limrun_base_give(&b, &got, true);
            CHECK_EQ(got.base[0], 150u);
            CHECK_EQ(got.base[1], 140u);
            CHECK_EQ(got.base_side[0], 1);
            CHECK_EQ(got.base_side[1], 0);
            CHECK_STR_EQ(got.base_backup, "HITEC001.TXT");
        }
        /* Another servo: KST's the programmer tells, a Hitec one by its
         * number, without one by its values. */
        servo_limrun_servo_t other = got;
        if (kst) {
            servo_limrun_base_give(&b, &other, false);
        } else if (k[i].unit[0] != '\0') {
            other.ident.unit[6] = '9';
            servo_limrun_base_give(&b, &other, true);
        } else {
            other.angle[0] = 90u;
            servo_limrun_base_give(&b, &other, true);
        }
        CHECK_EQ(other.base[0], 0u);
        CHECK(b.on);
        other = got;
        other.reversion = true;
        servo_limrun_base_give(&b, &other, true);
        CHECK_EQ(other.base[0], 0u);
        /* A second failed run leaves the first one's, sides included. */
        servo_limrun_base_end(&b, &got, &again);
        got = sv;
        got.angle[0] = 60u;
        got.angle[1] = 50u;
        servo_limrun_base_give(&b, &got, true);
        CHECK_EQ(got.base[0], 150u);
        CHECK_EQ(got.base_side[0], 1);
        CHECK_STR_EQ(got.base_backup, "HITEC001.TXT");
        servo_limrun_base_end(&b, &got, &nothing);
        CHECK(b.on);
        /* RESTORE, then a pass. */
        servo_limrun_base_t c = b;
        got = sv;
        if (!kst && k[i].unit[0] == '\0') {
            CHECK(c.on);        /* its values are not the ones left */
        } else {
            servo_limrun_base_give(&c, &got, true);
            CHECK(!c.on);
        }
        CHECK_EQ(got.base[0], 0u);
        servo_limrun_base_end(&b, &got, &passed);
        CHECK(!b.on);
    }
}

/* The 25% on the values before a failed run, by the register of the side:
 * LEFT ANGLE, the low side's, holds 150 of 150, RIGHT ANGLE 80 of 150.  An
 * end at 40% of the high side is 21% of what it was, one at 40% of the low
 * side stays 40%.  With the sides not known the smaller share counts. */
TEST_CASE(the_quarter_counts_on_the_travel_before_a_failed_run)
{
    for (int known = 0; known < 2; ++known) {
        for (uint8_t side = 0; side < 2u; ++side) {
            servo_limrun_servo_t sv;
            CHECK(rig_near_stop(side, 2000u - 1500u, 15000));
            CHECK(start());
            CHECK(run_to(SERVO_LIMRUN_PH_SEARCH, RUN_MS));
            sv = g.run.servo;
            sv.angle[1] = 80u;
            sv.base[0] = 150u;
            sv.base[1] = 150u;
            sv.base_side[0] = known ? SERVO_LIMRUN_LO : -1;
            sv.base_side[1] = known ? SERVO_LIMRUN_HI : -1;
            g.run.servo = sv;                   /* white box */
            g.run.cur[1] = 80u;
            /* 240 to 250us of the horn's 600us: the end at 215us, 36%. */
            if (side == SERVO_LIMRUN_HI) {
                g.servo.cfg.stop_hi_us = CENTER + 245u;
            } else {
                g.servo.cfg.stop_lo_us = CENTER - 245u;
            }
            run_for(RUN_MS);
            const bool near = !known || side == SERVO_LIMRUN_HI;
            CHECK_EQ(g.run.why == SERVO_LIMRUN_WHY_NEAR, near);
            if (near) {
                CHECK_EQ(g.run.end_pct[side], 19u);     /* 36% x 80 / 150 */
                CHECK_EQ(g.write_ops, 0u);
                CHECK(strstr(g.report, "Servo holds:    LEFT ANGLE 150 -> "
                                       "150, RIGHT ANGLE 150 -> 80\n") != NULL);
                CHECK(strstr(g.report, "ot written") == NULL);
            }
        }
    }
}

int main(void)
{
    RUN(the_values_before_a_failed_run_stay_for_that_servo);
    RUN(the_quarter_counts_on_the_travel_before_a_failed_run);
    RUN(an_end_at_the_center_is_never_programmed);
    RUN(an_end_under_a_quarter_of_the_travel_is_not_written);
    RUN(a_check_takes_under_three_seconds);
    RUN(a_check_is_no_stall_at_a_stop_on_the_other_side);
    RUN(two_ends_too_near_are_both_named);
    RUN(an_overset_search_that_ends_too_near_fails);
    RUN(a_check_keeps_to_the_range_of_the_run);
    RUN(an_overset_search_that_ends_at_the_center_fails);
    return test_summary("servo_limrun_near");
}
