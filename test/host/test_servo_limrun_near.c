/**
 * @file
 * @brief The limit run's ends near the center, against the modelled servo.
 *
 * Under test: an end at the center is never written; an end under
 * SERVO_LIMRUN_ASK_PCT of the travel waits for a person's word, after the
 * first search and after the overset's, with the outputs off, and is written
 * after a 2s hold alone; the check beside the center, its
 * time, its range, and a stop on the other side that is no stall; the
 * values before a failed run, which the share counts on
 * (servo_orig.h).
 *
 * The rig is servo_limrun_rig.h.
 *
 * SPDX-License-Identifier: MIT
 */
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

/** @brief Where a stop binds in steps of 10us.  @param off its distance
 *         from the center, us  @return the first pulse past it, from there */
static uint16_t bind_of(uint16_t off)
{
    return (uint16_t)(off / 10u * 10u + 10u);
}

/* An end at the center, bound at 10, 20 or 30us: with programming the run
 * fails before any write, on either side and with NEUTRAL a rounding to
 * either side of the center; without, it is reported with what was
 * measured.  A stop at 32us binds at 40us: an end past the center, which is
 * asked about (below). */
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
                    g.says[0] = g.says[1] = 0;
                    CHECK(start());
                    run_for(RUN_MS);
                    CHECK_EQ(g.asks, bind_of(k_off[o]) > 30u && prog ? 1u : 0u);
                    const servo_limrun_side_t *e = &g.run.first[side];
                    const uint16_t bind = bind_of(k_off[o]);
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

/** @brief A bench whose end on @p side lies 145us out, the travel there
 *         @p span wide, and the other side's far out: 350us of 600us.
 *  @param side the side  @param span 0.1us  @return the end's share, % */
static unsigned rig_share(uint8_t side, int32_t span)
{
    /* Between 170 and 180us, as the horn goes 600us in the span. */
    CHECK(rig_near_stop(side, (uint16_t)(175 * 6000 / span), 15000));
    if (side == SERVO_LIMRUN_HI) {
        g.servo.cfg.stop_lo_us = 1150u;     /* bound too */
    } else {
        g.servo.cfg.stop_hi_us = 1880u;
    }
    rig_pulses(15000 - span, 15000 + span);
    uint16_t p[3];
    pulses_of(p);
    return 145000u / (side == SERVO_LIMRUN_HI ? (uint32_t)p[2] - p[0]
                                              : (uint32_t)p[0] - p[1]);
}

/** @brief The value that limits a side now, REVERSION off: LEFT ANGLE the
 *         low one.  @param side the side  @return it */
static uint16_t limit_after(uint8_t side)
{
    return reg_get(side == SERVO_LIMRUN_LO ? KST_F_LEFT_ANGLE
                                           : KST_F_RIGHT_ANGLE);
}

/** @brief The report's line of an end.  @param side the side
 *  @param what what became of it, "asked: written"  @return in the report */
static bool line_of(uint8_t side, const char *what)
{
    const servo_limrun_end_t *e = &g.run.end[side];
    char line[128];
    snprintf(line, sizeof(line), "%sat %uus, %u%% of the travel, %u of %u; "
             "%s\n",
             side == SERVO_LIMRUN_HI ? "High end:       "
                                     : "Low end:        ", (unsigned)e->us,
             (unsigned)e->pct, (unsigned)e->value, (unsigned)e->of, what);
    const bool there = strstr(g.report, line) != NULL;
    if (!there) {
        printf("      no line %s", line);
    }
    return there;
}

/** @brief The CSV's row that found an end has its share and what became of
 *         it.  @param side the side  @param what as line_of()
 *  @return true then */
static bool row_says(uint8_t side, const char *what)
{
    char head[16], tail[96];
    const servo_limrun_end_t *e = &g.run.end[side];
    snprintf(head, sizeof(head), "\n%u;", (unsigned)e->row);
    snprintf(tail, sizeof(tail), "%u%% of the travel, %s\n", (unsigned)e->pct,
             what);
    const char *at = strstr(g.csv, head);
    const char *end = at != NULL ? strchr(at + 1, '\n') : NULL;
    return end != NULL && (size_t)(end - at) > strlen(tail)
           && strncmp(end + 1 - strlen(tail), tail, strlen(tail)) == 0;
}

/* The line is 40% of the side's travel, PULSE LOWER or PULSE UPPER from
 * NEUTRAL: under it the run asks before any write, from it on it writes as
 * it always did.  1% asks as 39% does. */
TEST_CASE(an_end_under_40_percent_is_asked_about)
{
    static const struct { int32_t span; bool ask; } k[] = {
        { 6040, true }, { 3780, true }, { 3700, true }, { 3630, true },
        { 3620, false }, { 3560, false },
    };
    unsigned low = 100u, high = 0u;
    for (uint8_t side = 0; side < 2u; ++side) {
        for (unsigned i = 0; i < sizeof k / sizeof k[0]; ++i) {
            const unsigned pct = rig_share(side, k[i].span);
            CHECK_EQ(pct < SERVO_LIMRUN_ASK_PCT, k[i].ask);
            low  = !k[i].ask && pct < low ? pct : low;
            high = k[i].ask && pct > high ? pct : high;
            CHECK(start());
            if (!k[i].ask) {
                run_for(RUN_MS);
                CHECK_EQ(g.asks, 0u);
                CHECK_EQ(g.run.verdict, SERVO_LIMRUN_PASS);
                CHECK(g.write_ops > 0u);
                CHECK_EQ(g.run.end[side].asked, SERVO_LIMRUN_END_NOT_ASKED);
                CHECK_EQ(g.run.end[side].pct, pct);
                CHECK(line_of(side, "not asked"));
                CHECK(row_says(side, "not asked"));
                continue;
            }
            CHECK(run_to(SERVO_LIMRUN_PH_ASK_END, RUN_MS));
            CHECK_EQ(g.write_ops, 0u);
            CHECK_EQ(g.run.end[side].us,
                     side == SERVO_LIMRUN_HI ? CENTER + 145u : CENTER - 145u);
            CHECK_EQ(g.run.end[side].pct, pct);
            CHECK_EQ(g.run.end[side].asked, SERVO_LIMRUN_END_WAITS);
            CHECK_EQ(g.run.end[1u - side].asked, SERVO_LIMRUN_END_NOT_ASKED);
            CHECK(!g.run.end[side].known);  /* no write told the register */
            CHECK(!g.live && g.safe && g.off);
            run_for(RUN_MS);
            CHECK_EQ(g.asks, 1u);
            CHECK_EQ(g.run.verdict, SERVO_LIMRUN_PASS);
            CHECK(line_of(side, "asked: written"));
            CHECK(row_says(side, "asked: written"));
            CHECK(strstr(g.report, "horn") != NULL);
        }
    }
    CHECK_EQ(high, 39u);
    CHECK_EQ(low, 40u);
}

/* Near the center, 40us out: 1% is refused only by a person or by the
 * smallest value the servo takes. */
TEST_CASE(an_end_at_a_percent_is_asked_about_too)
{
    CHECK(rig_near_stop(SERVO_LIMRUN_HI, 32u, 15000));
    CHECK(start());
    CHECK(run_to(SERVO_LIMRUN_PH_ASK_END, RUN_MS));
    CHECK(g.run.end[SERVO_LIMRUN_HI].pct <= 1u);
    CHECK_EQ(g.write_ops, 0u);
}

/** @brief A bench with near ends.  @param sides bit 0 the low one, bit 1 the
 *         high one; the other lies 350us out
 *  @param say bit 0 the low side's answer, bit 1 the high one's
 *  @param known whether an earlier run told the sides */
static void rig_ends(unsigned sides, unsigned say, bool known)
{
    CHECK(rig_near_stop(SERVO_LIMRUN_HI, (sides & 2u) != 0u ? 175u : 380u,
                        15000));
    g.servo.cfg.stop_lo_us = (sides & 1u) != 0u ? CENTER - 175u
                                                : CENTER - 380u;
    g.says[0] = (say & 1u) != 0u;
    g.says[1] = (say & 2u) != 0u;
    g.sides_known = known;
}

/** @brief One run of the owner's two rules, see below. */
static void answers(unsigned sides, unsigned say, bool order, bool known)
{
    rig_ends(sides, say, known);
    g.hi_first = order;
    CHECK(start());
    CHECK(run_to(SERVO_LIMRUN_PH_ASK_END, RUN_MS));
    CHECK(!g.sup.output && !g.live);
    CHECK_EQ(servo_limrun_all_or_none(&g.run), !known);
    const unsigned connects = g.connects;
    CHECK_EQ(g.write_ops, 0u);
    bool yes[2], refused = false;
    for (uint8_t k = 0u; k < 2u; ++k) {
        yes[k] = (sides & (1u << k)) == 0u || g.says[k] != 0;
        refused = refused || !yes[k];
    }
    while (servo_limrun_running(&g.run)) {
        const unsigned holds = g.holds, ons = g.ons;
        const bool asks = g.run.phase == SERVO_LIMRUN_PH_ASK_END;
        tick();
        CHECK(g.ons == ons || g.holds > 0u);
        CHECK(!asks || g.holds > holds || g.ons == ons);
        CHECK(g.ons <= g.holds && g.ons <= g.asks);
        CHECK(!asks || !g.live);
        for (uint8_t k = 0u; k < 2u; ++k) {     /* not for a trial either */
            CHECK(yes[k] || limit_after(k) == 150u);
        }
    }
    idle_for(300u);
    bool any = false;
    for (uint8_t k = 0u; k < 2u; ++k) {
        const bool near = (sides & (1u << k)) != 0u;
        const bool wrote = yes[k] && (known || !refused);
        any = any || wrote;
        CHECK_EQ(g.run.end[k].asked, !near    ? SERVO_LIMRUN_END_NOT_ASKED
                                     : yes[k] ? SERVO_LIMRUN_END_WRITE
                                              : SERVO_LIMRUN_END_REFUSED);
        CHECK(line_of(k, yes[k] && !wrote
                             ? "not written: which value limits it is not known"
                         : !near  ? "not asked"
                         : yes[k] ? "asked: written" : "asked: not written"));
        CHECK_EQ(limit_after(k) < 150u, wrote);
    }
    CHECK_EQ(g.run.verdict, refused ? SERVO_LIMRUN_FAIL : SERVO_LIMRUN_PASS);
    CHECK_EQ(g.run.why, refused ? SERVO_LIMRUN_WHY_NEAR
                                : SERVO_LIMRUN_WHY_NONE);
    CHECK_EQ(servo_limrun_restore(&g.run), refused && any);
    if (!any) {
        CHECK_EQ(g.ons, 0u);
        CHECK_EQ(g.connects, connects);
        CHECK_EQ(g.write_ops, 0u);
        CHECK(!g.sup.output && !g.live);
        CHECK(strstr(g.report, "Servo holds:    LEFT ANGLE 150 -> 150, "
                               "RIGHT ANGLE 150 -> 150\n") != NULL);
    }
}

/* The owner's rules.  No path switches the supply on without a 2s hold: from
 * the question on it is off, and each time it comes on a hold was given at
 * that question.  And an end that was refused is never written, not for a
 * trial either: every pair of answers, in both orders, one and both sides
 * near, the sides known and not.  Not known, one end refused leaves both. */
TEST_CASE(no_answer_switches_the_supply_on_or_writes_a_refused_end)
{
    for (unsigned c = 0u; c < 48u; ++c) {
        answers(1u + c % 3u, (c / 3u) % 4u, (c / 12u) % 2u != 0u, c >= 24u);
    }
}

/* A STOP on every step after GO ON, and 7ms into it with a write out: the
 * refused end's register holds its value at every ms, and card and report
 * have what LEFT and RIGHT hold. */
TEST_CASE(a_stop_after_go_on_leaves_the_refused_end_alone)
{
    unsigned stopped = 0u, written = 0u;
    for (unsigned no = 0u; no < 2u; ++no) {
        for (unsigned step = 1u, more = 1u; more != 0u; ++step) {
            for (uint32_t late = 0u; late < 15u; late += 7u) {
                rig_ends(3u, no == 0u ? 2u : 1u, true);
                g.hi_first = no == 0u;          /* the refusal last */
                CHECK(start());
                CHECK(run_to(SERVO_LIMRUN_PH_ASK_END, RUN_MS));
                unsigned at = 0u;
                servo_limrun_phase_t was = g.run.phase;
                while (servo_limrun_running(&g.run) && at < step) {
                    tick();
                    at += g.run.phase != was ? 1u : 0u;
                    was = g.run.phase;
                    CHECK_EQ(limit_after((uint8_t)no), 150u);
                }
                run_for(late);
                more = servo_limrun_running(&g.run) ? 1u : 0u;
                servo_limrun_abort(&g.run, SERVO_TEST_AB_STOP, g.now);
                idle_for(3000u);                /* what was out lands */
                CHECK_EQ(limit_after((uint8_t)no), 150u);
                uint16_t w[2], n[2];
                CHECK(servo_limrun_last(&g.run, w, n));
                CHECK_EQ(n[no], 150u);
                char line[96];
                snprintf(line, sizeof(line), "LEFT ANGLE 150 -> %u, RIGHT "
                         "ANGLE 150 -> %u\n", (unsigned)n[0], (unsigned)n[1]);
                CHECK(strstr(g.report, line) != NULL);
                if (limit_after((uint8_t)(1u - no)) != 150u) {
                    CHECK_EQ(n[1u - no], limit_after((uint8_t)(1u - no)));
                    ++written;
                }
                ++stopped;
            }
        }
    }
    CHECK(stopped > 60u && written > 30u);
}

/* The record names the wrong side, REVERSION set since: the first write moves
 * no end, and the register the record gives the refused side is not tried
 * in its place.  The run ends with RESTORE open. */
TEST_CASE(a_wrong_record_does_not_open_the_refused_side)
{
    rig_ends(3u, 1u, true);
    reg_set(KST_F_REVERSION, 1u);
    CHECK(start());
    while (servo_limrun_running(&g.run)) {
        tick();
        CHECK_EQ(reg_get(KST_F_RIGHT_ANGLE), 150u);
    }
    CHECK_EQ(g.run.why, SERVO_LIMRUN_WHY_MAPPING);
    CHECK_EQ(g.write_ops, 1u);
    CHECK(servo_limrun_restore(&g.run));
}

/* The hold that goes on has 60s of its own after the last answer, also with
 * the 5 minutes nearly over. */
TEST_CASE(the_hold_that_goes_on_has_a_minute)
{
    rig_ends(3u, 0u, true);
    g.says[0] = g.says[1] = -1;
    CHECK(start());
    CHECK(run_to(SERVO_LIMRUN_PH_ASK_END, RUN_MS));
    CHECK_EQ(servo_limrun_ask_left(&g.run, g.run.ask.from_ms),
             SERVO_ASK_END_MS);
    idle_for(SERVO_ASK_END_MS - 2000u);
    CHECK(servo_limrun_answer_end(&g.run, SERVO_LIMRUN_LO, true, g.now));
    CHECK(servo_limrun_answer_end(&g.run, SERVO_LIMRUN_HI, false, g.now));
    CHECK_EQ(servo_limrun_ask_left(&g.run, g.now), SERVO_ASK_GO_MS);
    idle_for(SERVO_ASK_GO_MS - 500u);
    CHECK(servo_limrun_running(&g.run) && g.run.go_due);
    idle_for(1000u);
    CHECK_EQ(g.run.verdict, SERVO_LIMRUN_ABORTED);
    CHECK_EQ(g.run.test_why, SERVO_TEST_AB_NO_ANSWER);
    CHECK_EQ(servo_limrun_ask_left(&g.run, g.now), 0u);
    CHECK_EQ(g.write_ops + g.ons, 0u);
}

/* Another servo plugged in while the question stood, with the same values:
 * its serial number ends the run at the session, before a write. */
TEST_CASE(another_serial_number_after_the_hold_ends_the_run)
{
    for (int first = 0; first < 2; ++first) {
        rig_ends(1u, 1u, false);
        g.ident.known = true;
        if (first != 0) {
            snprintf(g.ident.unit, sizeof(g.ident.unit), "0000123");
        }
        g.change_at = 2u;
        g.change_kind = 5;
        CHECK(start());
        run_for(RUN_MS);
        CHECK_EQ(g.run.why, first != 0 ? SERVO_LIMRUN_WHY_OTHER_VALUES
                                       : SERVO_LIMRUN_WHY_NONE);
        CHECK_EQ(g.write_ops == 0u, first != 0);
    }
}

/* The question stands 5 minutes, then the run ends with nothing written and
 * the supply off.  A STOP, a lost supply, a trip and a supply switched on by
 * another hand end it at once. */
TEST_CASE(a_question_without_an_answer_writes_nothing)
{
    static const servo_test_abort_t k_why[] = {
        SERVO_TEST_AB_NO_ANSWER, SERVO_TEST_AB_STOP,
        SERVO_TEST_AB_SUPPLY_LOST, SERVO_TEST_AB_TRIPPED,
        SERVO_TEST_AB_LINK,
    };
    for (int c = 0; c < 6; ++c) {
        (void)rig_share(SERVO_LIMRUN_LO, 6040);
        g.says[0] = g.says[1] = -1;
        CHECK(start());
        CHECK(run_to(SERVO_LIMRUN_PH_ASK_END, RUN_MS));
        const uint32_t from = g.now;
        const unsigned connects = g.connects;
        idle_for(1000u);
        CHECK(servo_limrun_running(&g.run));
        CHECK(servo_limrun_switching(&g.run));  /* a DISARM ends nothing */
        if (c == 1) {
            servo_limrun_abort(&g.run, SERVO_TEST_AB_STOP, g.now);
        } else if (c == 2) {
            g.sup.online = false;
        } else if (c == 3) {
            g.sup.trip = 1u;
        } else if (c == 4) {
            servo_limrun_abort(&g.run, SERVO_TEST_AB_LINK, g.now);
        } else if (c == 5) {
            g.sup.output = true;
        }
        if (c == 0) {
            /* Windows and angles may rest: the servo has no supply. */
            g.windows = false;
            idle_for(SERVO_ASK_END_MS - 1200u);
            CHECK(servo_limrun_running(&g.run));
        }
        run_for(400u);
        CHECK(!servo_limrun_running(&g.run));
        CHECK(c != 0 || g.now - from >= SERVO_ASK_END_MS);
        CHECK_EQ(g.run.verdict, SERVO_LIMRUN_ABORTED);
        if (c < 5) {
            CHECK_EQ(g.run.test_why, k_why[c]);
        } else {
            CHECK_EQ(g.run.why, SERVO_LIMRUN_WHY_SUPPLY_CHANGED);
        }
        CHECK_EQ(g.write_ops, 0u);
        CHECK_EQ(g.connects, connects);
        CHECK_EQ(g.ons, 0u);
        CHECK(!servo_limrun_restore(&g.run));
        CHECK(line_of(SERVO_LIMRUN_LO, "asked: no answer, not written"));
        /* Too late, and the wrong question. */
        CHECK(!servo_limrun_answer_end(&g.run, SERVO_LIMRUN_LO, true, g.now));
        CHECK(!servo_limrun_go(&g.run, g.now));
    }
}

/* The OFF of a question that does nothing ends the run after 3000ms; a
 * reading from before the question is none. */
TEST_CASE(a_supply_that_stays_on_under_the_question_ends_the_run)
{
    (void)rig_share(SERVO_LIMRUN_LO, 6040);
    g.says[0] = g.says[1] = -1;
    CHECK(start());
    CHECK(run_to(SERVO_LIMRUN_PH_ASK_END, RUN_MS));
    servo_test_reading_t old = g.sup;
    old.taken_ms = g.run.phase_ms - 1u;
    old.online = false;
    servo_limrun_supply(&g.run, &old, g.now);
    CHECK(servo_limrun_running(&g.run));
    g.sup.output = true;
    idle_for(SERVO_LIMRUN_BENCH_MS - 200u);
    CHECK(servo_limrun_running(&g.run));
    idle_for(400u);
    CHECK_EQ(g.run.verdict, SERVO_LIMRUN_ABORTED);
    CHECK_EQ(g.run.why, SERVO_LIMRUN_WHY_SUPPLY_CHANGED);
    CHECK_EQ(g.write_ops + g.ons, 0u);
}

/* The end to be written has the smallest value already and the other one was
 * refused: FAIL as that, nothing written and no session. */
TEST_CASE(a_smallest_value_beside_a_refused_end_fails)
{
    for (unsigned side = 0u; side < 2u; ++side) {
        rig_ends(3u, 1u << side, true);
        g.lo_raw = 150u;
        CHECK(start());
        CHECK(run_to(SERVO_LIMRUN_PH_ASK_END, RUN_MS));
        const unsigned connects = g.connects;
        run_for(RUN_MS);
        CHECK_EQ(g.run.verdict, SERVO_LIMRUN_FAIL);
        CHECK_EQ(g.run.why, SERVO_LIMRUN_WHY_SMALLEST);
        CHECK_EQ(g.write_ops + g.ons, 0u);
        CHECK_EQ(g.connects, connects);
        CHECK(!g.sup.output && !g.live);
    }
}

/* What a run says of its question where none stands, and what is measured at
 * one: nothing. */
TEST_CASE(a_run_without_a_question_says_so)
{
    uint16_t was[2], now[2];
    CHECK(!servo_limrun_last(NULL, was, now));
    rig_ends(3u, 0u, false);
    g.says[0] = g.says[1] = -1;
    CHECK(start());
    CHECK_EQ(servo_limrun_ask_left(&g.run, g.now), 0u);
    CHECK(!servo_limrun_all_or_none(&g.run));
    CHECK(!servo_limrun_last(&g.run, was, now));
    CHECK(run_to(SERVO_LIMRUN_PH_ASK_END, RUN_MS));
    CHECK(servo_limrun_all_or_none(&g.run));
    /* One side told is both told. */
    g.run.servo.base[0] = g.run.servo.base[1] = 150u;
    g.run.servo.base_side[0] = -1;
    g.run.servo.base_side[1] = -1;
    CHECK(servo_limrun_all_or_none(&g.run));
    g.run.servo.base_side[1] = (int8_t)SERVO_LIMRUN_HI;
    CHECK(!servo_limrun_all_or_none(&g.run));
    const servo_test_enc_t e = { .valid = true };
    servo_limrun_encoder(&g.run, &e);
    CHECK(servo_limrun_running(&g.run));
    servo_limrun_abort(&g.run, SERVO_TEST_AB_STOP, g.now);
    CHECK(!servo_limrun_all_or_none(&g.run));
    CHECK(!servo_limrun_go(&g.run, g.now));
    CHECK(servo_limrun_last(&g.run, NULL, now));
    CHECK_EQ(now[0], 150u);
}

/* A Hitec D series session switches no supply on: the supply stays on
 * through the question, and one that trips, goes off or no longer answers
 * then ends the run as anywhere else. */
TEST_CASE(a_d_series_supply_stays_on_and_is_watched)
{
    static const servo_test_abort_t k_why[] = {
        SERVO_TEST_AB_TRIPPED, SERVO_TEST_AB_SUPPLY_OFF,
        SERVO_TEST_AB_SUPPLY_LOST,
    };
    for (int c = 0; c < 4; ++c) {
        (void)rig_share(SERVO_LIMRUN_LO, 6040);
        g.cfg.family = SERVO_LIMRUN_FAM_HITEC_D;
        g.says[0] = c == 3 ? 1 : -1;
        CHECK(start());
        CHECK(run_to(SERVO_LIMRUN_PH_ASK_END, RUN_MS));
        CHECK_EQ(g.asks, 0u);
        CHECK(g.sup.output && !g.live);
        if (c == 3) {
            run_for(RUN_MS);
            CHECK_EQ(g.run.verdict, SERVO_LIMRUN_PASS);
            continue;
        }
        g.sup.trip   = c == 0 ? 1u : 0u;
        g.sup.output = c != 1;
        g.sup.online = c != 2;
        idle_for(300u);
        CHECK_EQ(g.run.verdict, SERVO_LIMRUN_ABORTED);
        CHECK_EQ(g.run.test_why, k_why[c]);
        CHECK_EQ(g.write_ops, 0u);
    }
}

/* An answer goes to its side alone, once, and to a question that stands. */
TEST_CASE(an_answer_goes_to_a_side_that_waits)
{
    (void)rig_share(SERVO_LIMRUN_LO, 6040);
    g.sides_known = true;
    g.says[0] = g.says[1] = -1;
    CHECK(start());
    CHECK(!servo_limrun_answer_end(&g.run, SERVO_LIMRUN_LO, true, g.now));
    CHECK(run_to(SERVO_LIMRUN_PH_ASK_END, RUN_MS));
    CHECK(!servo_limrun_answer_end(&g.run, SERVO_LIMRUN_HI, true, g.now));
    CHECK(!servo_limrun_answer_end(&g.run, 2u, true, g.now));
    CHECK(!servo_limrun_answer(&g.run, SERVO_ASK_END, true, g.now));
    CHECK(!servo_limrun_go(&g.run, g.now));
    CHECK_EQ(g.run.ask.kind, SERVO_ASK_END);
    /* The other side is still to be written: a tap waits for a hold. */
    CHECK(servo_limrun_answer_end(&g.run, SERVO_LIMRUN_LO, false, g.now));
    CHECK(g.run.go_due);
    CHECK(!servo_limrun_answer_end(&g.run, SERVO_LIMRUN_LO, true, g.now));
    idle_for(5000u);
    CHECK_EQ(g.run.phase, SERVO_LIMRUN_PH_ASK_END);
    CHECK_EQ(g.ons, 0u);
    CHECK(servo_limrun_go(&g.run, g.now));
    CHECK(!servo_limrun_go(&g.run, g.now));
    run_for(RUN_MS);
    CHECK_EQ(g.ons, 1u);
    CHECK_EQ(g.run.why, SERVO_LIMRUN_WHY_NEAR);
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

/* Both ends near: one question names both, with nothing written yet. */
TEST_CASE(two_ends_near_are_asked_about_at_once)
{
    CHECK(rig_near_stop(SERVO_LIMRUN_HI, 102u, 15000));
    g.servo.cfg.stop_lo_us = CENTER - 62u;
    g.says[0] = g.says[1] = 0;
    CHECK(start());
    run_for(RUN_MS);
    CHECK_EQ(g.asks, 1u);
    CHECK_EQ(g.run.why, SERVO_LIMRUN_WHY_NEAR);
    CHECK_EQ(g.run.end[0].asked, SERVO_LIMRUN_END_REFUSED);
    CHECK_EQ(g.run.end[1].asked, SERVO_LIMRUN_END_REFUSED);
    CHECK_EQ(g.run.end[0].pct, 5u);     /* 35us of 600us */
    CHECK_EQ(g.run.end[1].pct, 12u);    /* 75us */
    CHECK_EQ(g.write_ops, 0u);
}

/* A load sets in at 100us after a write: the overset's search ends there,
 * and that end, over the line before, is asked about with the trial value in
 * the servo.  WRITE IT goes on; DO NOT WRITE ends the run with RESTORE open. */
TEST_CASE(an_end_near_after_the_trial_write_is_asked_about)
{
    for (int say = 0; say < 2; ++say) {
        rig_init(0u, false);
        g.says[SERVO_LIMRUN_HI] = (int8_t)say;
        CHECK(start());
        while (servo_limrun_running(&g.run)
               && !(g.run.phase == SERVO_LIMRUN_PH_PROBE
                    && g.run.side == SERVO_LIMRUN_HI)) {
            tick();
        }
        g.servo.cfg.stop_hi_us = CENTER + 100u;
        const unsigned ops = g.write_ops;
        CHECK_EQ(g.asks, 0u);
        CHECK(run_to(SERVO_LIMRUN_PH_ASK_END, RUN_MS));
        CHECK(g.run.trial);
        const servo_limrun_end_t *e = &g.run.end[SERVO_LIMRUN_HI];
        CHECK(e->known);                /* the trial write told it */
        CHECK_EQ(g.run.end[SERVO_LIMRUN_LO].asked,
                 SERVO_LIMRUN_END_NOT_ASKED);
        CHECK(g.run.v1[SERVO_LIMRUN_HI] < g.run.v0[SERVO_LIMRUN_HI]);
        CHECK_EQ(e->pct,
                 (10u * g.run.probe.limit_us - 15002u)
                     * g.run.v1[SERVO_LIMRUN_HI] * 100u
                     / ((g.run.pulse_now[SERVO_LIMRUN_P_UPPER] - 15002u)
                        * g.run.v0[SERVO_LIMRUN_HI]));
        CHECK_EQ(g.write_ops, ops);
        run_for(RUN_MS);
        CHECK_EQ(g.asks, 1u);
        CHECK_EQ(g.ons, (unsigned)say);
        if (say == 0) {
            CHECK_EQ(g.run.verdict, SERVO_LIMRUN_FAIL);
            CHECK_EQ(g.run.why, SERVO_LIMRUN_WHY_NEAR);
            CHECK_EQ(g.write_ops, ops);
            CHECK(servo_limrun_restore(&g.run));
        } else {
            CHECK_EQ(g.run.verdict, SERVO_LIMRUN_PASS);
            CHECK(g.write_ops > ops);
        }
    }
}

/* A side allowed before the first write is not asked about again after its
 * trial write. */
TEST_CASE(a_side_allowed_once_is_not_asked_about_again)
{
    (void)rig_share(SERVO_LIMRUN_HI, 6040);
    CHECK(start());
    run_for(RUN_MS);
    CHECK_EQ(g.run.verdict, SERVO_LIMRUN_PASS);
    CHECK_EQ(g.asks, 1u);
    CHECK_EQ(g.ons, 1u);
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

/* The 40% on the values before a failed run, by the register of the side:
 * LEFT ANGLE, the low side's, holds 150 of 150, RIGHT ANGLE 80 of 150.  An
 * end at 44% of the high side is 23% of what it was, one at 44% of the low
 * side stays 44%.  With the sides not known the smaller share counts. */
TEST_CASE(the_share_counts_on_the_travel_before_a_failed_run)
{
    for (int known = 0; known < 2; ++known) {
        for (uint8_t side = 0; side < 2u; ++side) {
            servo_limrun_servo_t sv;
            CHECK(rig_near_stop(side, 2000u - 1500u, 15000));
            CHECK(start());
            CHECK(run_to(SERVO_LIMRUN_PH_SEARCH, RUN_MS));
            g.says[0] = g.says[1] = 0;
            sv = g.run.servo;
            sv.angle[1] = 80u;
            sv.base[0] = 150u;
            sv.base[1] = 150u;
            sv.wide[0] = sv.wide[1] = 150u;
            sv.base_side[0] = known ? SERVO_LIMRUN_LO : -1;
            sv.base_side[1] = known ? SERVO_LIMRUN_HI : -1;
            g.run.servo = sv;                   /* white box */
            g.run.cur[1] = 80u;
            /* 290 to 300us of the horn's 600us: the end at 265us, 44%. */
            if (side == SERVO_LIMRUN_HI) {
                g.servo.cfg.stop_hi_us = CENTER + 295u;
            } else {
                g.servo.cfg.stop_lo_us = CENTER - 295u;
            }
            run_for(RUN_MS);
            const bool near = !known || side == SERVO_LIMRUN_HI;
            CHECK_EQ(g.asks, near ? 1u : 0u);
            CHECK_EQ(g.run.end[side].known, known != 0 || !near);
            if (near) {
                CHECK_EQ(g.run.end[side].pct, 23u);     /* 44% x 80 / 150 */
                CHECK_EQ(g.run.end[side].of, 150u);
                CHECK_EQ(g.run.end[side].reg, SERVO_LIMRUN_RIGHT);
                CHECK_EQ(g.write_ops, 0u);
                CHECK(strstr(g.report, "Servo holds:    LEFT ANGLE 150 -> "
                                       "150, RIGHT ANGLE 150 -> 80\n") != NULL);
            }
        }
    }
}

int main(void)
{
    RUN(the_share_counts_on_the_travel_before_a_failed_run);
    RUN(an_end_at_the_center_is_never_programmed);
    RUN(an_end_under_40_percent_is_asked_about);
    RUN(an_end_at_a_percent_is_asked_about_too);
    RUN(no_answer_switches_the_supply_on_or_writes_a_refused_end);
    RUN(a_stop_after_go_on_leaves_the_refused_end_alone);
    RUN(a_wrong_record_does_not_open_the_refused_side);
    RUN(the_hold_that_goes_on_has_a_minute);
    RUN(another_serial_number_after_the_hold_ends_the_run);
    RUN(a_question_without_an_answer_writes_nothing);
    RUN(a_supply_that_stays_on_under_the_question_ends_the_run);
    RUN(a_smallest_value_beside_a_refused_end_fails);
    RUN(a_run_without_a_question_says_so);
    RUN(a_d_series_supply_stays_on_and_is_watched);
    RUN(an_answer_goes_to_a_side_that_waits);
    RUN(a_check_takes_under_three_seconds);
    RUN(a_check_is_no_stall_at_a_stop_on_the_other_side);
    RUN(two_ends_near_are_asked_about_at_once);
    RUN(an_end_near_after_the_trial_write_is_asked_about);
    RUN(a_side_allowed_once_is_not_asked_about_again);
    RUN(a_check_keeps_to_the_range_of_the_run);
    RUN(an_overset_search_that_ends_at_the_center_fails);
    return test_summary("servo_limrun_near");
}
