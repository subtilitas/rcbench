/**
 * @file
 * @brief The linkage check (servo_linkage.h) and what RUDDER AUTO makes of it
 *        (servo_rauto_linkage(), its report and its CSV), on servo_rauto_rig.h.
 *
 * Cases:
 * - the_levers_of_the_plans_table
 * - the_larger_side_decides_and_keeps_its_target_in_reach
 * - eighty_percent_is_good_and_a_hundred_still
 * - a_larger_value_read_wins_over_the_full_one
 * - what_was_not_measured_gives_no_result
 * - a_factor_that_changes_nothing_is_no_advice
 * - factors_and_shares_stay_within_their_cells
 * - a_measured_share_is_never_the_files_sign_for_none
 * - the_word_names_share_factors_and_full_value
 * - a_servo_shortened_before_reads_the_same_share
 * - swapped_registers_give_each_side_its_own_value
 * - a_failed_run_has_the_check_too
 * - a_run_without_both_measures_has_none
 * - a_hitec_servo_takes_its_travel_as_read
 * - the_pair_is_left_out_of_a_full_info_cell
 * - both_languages_write_the_report
 *
 * SPDX-License-Identifier: MIT
 */
#include "servo_rauto_rig.h"

#include "log_info.h"
#include "servo_linkage.h"

/** @brief A check of two alike sides.
 *  @param target ° @param got ° @param value the end value
 *  @param full the full one @param reserve % @return the result */
static servo_linkage_t alike(float target, float got, uint16_t value,
                             uint16_t full, uint8_t reserve)
{
    const servo_linkage_side_t s[2] = { { target, got, value },
                                        { target, got, value } };
    servo_linkage_t l;
    servo_linkage_check(s, full, reserve, &l);
    return l;
}

/* A rod square to both levers, 10% reserve. */
TEST_CASE(the_levers_of_the_plans_table)
{
    static const struct {
        float    target, full;
        unsigned used, arm, arm_then, horn, horn_then;
        int      verdict;
    } k[] = {
        { 20.0f, 45.0f, 44u, 5u, 98u, 20u, 98u, SERVO_LINKAGE_LITTLE },
        { 20.0f, 30.0f, 67u, 7u, 98u, 14u, 96u, SERVO_LINKAGE_LITTLE },
        { 12.0f, 45.0f, 27u, 4u, 75u, 33u, 99u, SERVO_LINKAGE_LITTLE },
        { 20.0f, 18.0f, 111u, 12u, 92u, 9u, 100u, SERVO_LINKAGE_SHORT },
    };
    for (size_t i = 0u; i < sizeof(k) / sizeof(k[0]); ++i) {
        const servo_linkage_t l = alike(k[i].target, k[i].full, 150u, 150u,
                                        10u);
        CHECK(l.known);
        CHECK_EQ(l.verdict, k[i].verdict);
        CHECK_EQ(l.used_pct, k[i].used);
        CHECK_EQ(l.arm.x10, k[i].arm);
        CHECK_EQ(l.arm.then_pct, k[i].arm_then);
        CHECK_EQ(l.horn.x10, k[i].horn);
        CHECK_EQ(l.horn.then_pct, k[i].horn_then);
        CHECK_EQ(l.full, 150u);
    }
}

TEST_CASE(the_larger_side_decides_and_keeps_its_target_in_reach)
{
    const servo_linkage_side_t s[2] = { { 20.0f, 45.0f, 150u },
                                        { 18.0f, 45.0f, 150u } };
    servo_linkage_t l;
    servo_linkage_check(s, 150u, 10u, &l);
    CHECK_EQ(l.side_pct[0], 44u);
    CHECK_EQ(l.side_pct[1], 40u);
    CHECK_EQ(l.used_pct, 44u);
    CHECK_EQ(l.arm.x10, 5u);
    /* Over every pair of angles: after either change both targets, the
     * reserve included, lie within the travel. */
    for (float a = 5.0f; a <= 60.0f; a += 2.5f) {
        for (float b = 5.0f; b <= 60.0f; b += 2.5f) {
            const servo_linkage_side_t v[2] = { { 20.0f, a, 150u },
                                                { 12.0f, b, 150u } };
            servo_linkage_check(v, 150u, 10u, &l);
            CHECK(l.known);
            CHECK(l.arm.x10 == 0u || l.arm.then_pct <= 100u);
            CHECK(l.horn.x10 == 0u || l.horn.then_pct <= 100u);
            CHECK(l.side_pct[0] <= l.used_pct && l.side_pct[1] <= l.used_pct);
        }
    }
}

TEST_CASE(eighty_percent_is_good_and_a_hundred_still)
{
    servo_linkage_t l = alike(20.0f, 25.0f, 150u, 150u, 10u);
    CHECK_EQ(l.used_pct, 80u);
    CHECK_EQ(l.verdict, SERVO_LINKAGE_GOOD);
    CHECK_EQ(l.arm.x10 + l.horn.x10, 0u);
    l = alike(20.0f, 25.3f, 150u, 150u, 10u);
    CHECK_EQ(l.used_pct, 79u);
    CHECK_EQ(l.verdict, SERVO_LINKAGE_LITTLE);
    CHECK(l.arm.x10 == 9u && l.horn.x10 == 12u);
    l = alike(20.0f, 20.0f, 150u, 150u, 10u);
    CHECK_EQ(l.used_pct, 100u);
    CHECK_EQ(l.verdict, SERVO_LINKAGE_GOOD);
    l = alike(20.0f, 19.8f, 150u, 150u, 10u);
    CHECK_EQ(l.used_pct, 101u);
    CHECK_EQ(l.verdict, SERVO_LINKAGE_SHORT);
}

TEST_CASE(a_larger_value_read_wins_over_the_full_one)
{
    servo_linkage_t l = alike(20.0f, 45.0f, 200u, 150u, 0u);
    CHECK_EQ(l.full, 200u);
    CHECK_EQ(l.used_pct, 44u);
    const servo_linkage_side_t s[2] = { { 20.0f, 20.0f, 100u },
                                        { 20.0f, 40.0f, 180u } };
    servo_linkage_check(s, 150u, 0u, &l);
    CHECK_EQ(l.full, 180u);
    CHECK_NEAR(l.full_deg[0], 36.0f, 0.001f);
    CHECK_NEAR(l.full_deg[1], 40.0f, 0.001f);
    CHECK_EQ(l.side_pct[0], 56u);
    CHECK_EQ(l.side_pct[1], 50u);
}

TEST_CASE(what_was_not_measured_gives_no_result)
{
    static const servo_linkage_side_t k_bad[] = {
        { 0.0f, 20.0f, 150u }, { -5.0f, 20.0f, 150u }, { 20.0f, 0.0f, 150u },
        { 20.0f, -3.0f, 150u }, { 20.0f, NAN, 150u }, { NAN, 20.0f, 150u },
        { INFINITY, 20.0f, 150u }, { 20.0f, INFINITY, 150u },
        { 20.0f, 20.0f, 0u },
    };
    const servo_linkage_side_t good = { 20.0f, 45.0f, 150u };
    for (size_t i = 0u; i < sizeof(k_bad) / sizeof(k_bad[0]); ++i) {
        for (int at = 0; at < 2; ++at) {
            servo_linkage_side_t s[2] = { good, good };
            servo_linkage_t l;
            s[at] = k_bad[i];
            memset(&l, 0xA5, sizeof(l));
            servo_linkage_check(s, 150u, 10u, &l);
            CHECK(!l.known);
            CHECK_EQ(l.used_pct, 0u);
        }
    }
    servo_linkage_t l;
    servo_linkage_check(NULL, 150u, 10u, &l);
    CHECK(!l.known);
    servo_linkage_check(NULL, 150u, 10u, NULL);
    CHECK(alike(20.0f, 45.0f, 0u, 0u, 0u).known);   /* the travel as it is */
}

/* A spoiler at 66° of 88°: near upright the sine hardly grows, and no step of
 * 0.1 is left between the lever there is and the one that reaches it. */
TEST_CASE(a_factor_that_changes_nothing_is_no_advice)
{
    servo_linkage_t l = alike(66.0f, 88.0f, 150u, 150u, 0u);
    CHECK_EQ(l.used_pct, 75u);
    CHECK_EQ(l.verdict, SERVO_LINKAGE_LITTLE);
    CHECK_EQ(l.arm.x10, 0u);
    CHECK_EQ(l.horn.x10, 0u);
    /* One lever alone: 0.905 rounds up to 1.0 and its inverse down to 1.1. */
    l = alike(64.8f, 90.0f, 150u, 150u, 0u);
    CHECK_EQ(l.arm.x10, 0u);
    CHECK_EQ(l.horn.x10, 11u);
}

TEST_CASE(factors_and_shares_stay_within_their_cells)
{
    /* 45° asked and 1° measured: no arm up to 9.9x reaches it. */
    servo_linkage_t l = alike(45.0f, 1.0f, 150u, 150u, 0u);
    CHECK_EQ(l.verdict, SERVO_LINKAGE_SHORT);
    CHECK_EQ(l.used_pct, 999u);
    CHECK_EQ(l.arm.x10, 0u);
    CHECK_EQ(l.horn.x10, 0u);
    /* 0.5° of 90°: the longest horn given is 9.9x. */
    l = alike(0.5f, 90.0f, 150u, 150u, 0u);
    CHECK_EQ(l.used_pct, 1u);
    CHECK_EQ(l.arm.x10, 1u);
    CHECK_EQ(l.horn.x10, 99u);
    CHECK_EQ(l.arm.then_pct, 9u);
    CHECK_EQ(l.horn.then_pct, 9u);
    /* A full angle past upright counts as upright. */
    l = alike(20.0f, 120.0f, 150u, 150u, 10u);
    CHECK_EQ(l.used_pct, 17u);
    CHECK_EQ(l.arm.x10, 4u);
}

TEST_CASE(a_measured_share_is_never_the_files_sign_for_none)
{
    /* 1.0° of 225.0° at the full travel is 0.44%; PLANE's file writes 0 as
     * an empty cell and refuses a row with one side empty. */
    const servo_linkage_side_t s[2] = { { 1.0f, 45.0f, 30u },
                                        { 20.0f, 45.0f, 30u } };
    servo_linkage_t l;
    servo_linkage_check(s, 150u, 10u, &l);
    CHECK(l.known);
    CHECK_EQ(l.side_pct[0], 1u);
    CHECK_EQ(l.side_pct[1], 9u);
    CHECK_EQ(l.used_pct, 9u);
    l = alike(1.0f, 45.0f, 30u, 150u, 10u);
    CHECK_EQ(l.used_pct, 1u);
    CHECK_EQ(l.verdict, SERVO_LINKAGE_LITTLE);
}

TEST_CASE(the_word_names_share_factors_and_full_value)
{
    char w[SERVO_LINKAGE_WORD_SIZE];
    servo_linkage_t l = alike(20.0f, 45.0f, 150u, 150u, 10u);
    servo_linkage_word(&l, w, sizeof(w));
    CHECK_STR_EQ(w, "linkage=44% arm 0.5x horn 2.0x full 150");
    l = alike(20.0f, 22.0f, 0u, 0u, 0u);
    servo_linkage_word(&l, w, sizeof(w));
    CHECK_STR_EQ(w, "linkage=91% full as read");
    l = alike(20.0f, 45.0f, 65535u, 65535u, 10u);
    l.used_pct = SERVO_LINKAGE_PCT_MAX;
    servo_linkage_word(&l, w, sizeof(w));
    CHECK_STR_EQ(w, "linkage=999% arm 0.5x horn 2.0x full 65535");
    l.known = false;
    servo_linkage_word(&l, w, sizeof(w));
    CHECK_STR_EQ(w, "");
    servo_linkage_word(NULL, w, sizeof(w));
    CHECK_STR_EQ(w, "");
    w[0] = 'x';
    servo_linkage_word(&l, w, 0u);
    servo_linkage_word(&l, NULL, 4u);
    CHECK_EQ(w[0], 'x');
}

/** @brief A run of the rig, 20° asked of a surface of 0.2° a count, 10%
 *         margin.  @param v the value before */
static void run_at(uint16_t v)
{
    rig_init(0u);
    g.v[0] = g.v[1] = v;
    g.cfg.target_deg[0] = g.cfg.target_deg[1] = 20.0f;
    g.cfg.full_travel = 150u;
    snprintf(g.cfg.info, sizeof(g.cfg.info), "dut=X10&fw=0.24.2");
    CHECK(start());
    run_for(RAUTO_MS);
}

/* 150 counts give 30°, 110 give 22°: the share is 20 of 30° both times. */
TEST_CASE(a_servo_shortened_before_reads_the_same_share)
{
    static const uint16_t k_v[] = { 150u, 110u, 75u };
    for (size_t i = 0u; i < sizeof(k_v) / sizeof(k_v[0]); ++i) {
        run_at(k_v[i]);
        CHECK_EQ(g.run.verdict, SERVO_RAUTO_PASS);
        servo_linkage_t l;
        servo_rauto_linkage(&g.run, 150u, &l);
        CHECK(l.known);
        CHECK_EQ(l.used_pct, 67u);
        CHECK_NEAR(l.full_deg[0], 30.0f, 0.3f);
        CHECK(in_report("LINKAGE (before the first write"));
        CHECK(in_report("Travel used:    67%; 1000us 20.0° of 30.0°, 67%"));
        CHECK(in_report("Full travel:    end value 150"));
        CHECK(in_report("Servo arm:      0.7x, shorter, then 98%"));
        CHECK(in_report("Rudder horn:    1.4x, longer, then 9"));
        CHECK(strstr(g.csv, ";dut=X10&fw=0.24.2&linkage=67% arm 0.7x horn "
                            "1.4x full 150\n") != NULL);
        /* A reader of the run's description skips the key. */
        log_info_t in;
        CHECK(log_info_parse("dut=X10&linkage=67% arm 0.7x full 150&fw=1",
                             &in));
        CHECK_STR_EQ(in.dut, "X10");
        CHECK_STR_EQ(in.fw, "1");
    }
}

/* The register of each side found by the first write: 180 counts belong to
 * the 1000us side though they stand in the second register. */
TEST_CASE(swapped_registers_give_each_side_its_own_value)
{
    rig_init(0u);
    g.v[0] = 120u;
    g.v[1] = 180u;
    g.map[0] = 1;
    g.map[1] = 0;
    g.cfg.target_deg[0] = g.cfg.target_deg[1] = 20.0f;
    CHECK(start());
    run_for(RAUTO_MS);
    CHECK_EQ(g.run.verdict, SERVO_RAUTO_PASS);
    servo_linkage_t l;
    servo_rauto_linkage(&g.run, 240u, &l);
    CHECK_NEAR(l.full_deg[0], 48.0f, 0.5f);
    CHECK_NEAR(l.full_deg[1], 48.0f, 0.5f);
    CHECK_EQ(l.full, 240u);
    /* None found: both within at once.  The larger value counts. */
    rig_init(0u);
    g.v[0] = 120u;
    g.v[1] = 180u;
    g.cfg.target_deg[0] = 24.0f;
    g.cfg.target_deg[1] = 36.0f;
    CHECK(start());
    run_for(RAUTO_MS);
    CHECK_EQ(g.run.writes[0] + g.run.writes[1], 0u);
    servo_rauto_linkage(&g.run, 0u, &l);
    CHECK(l.known);
    servo_rauto_linkage(&g.run, 180u, &l);
    CHECK_NEAR(l.full_deg[0], 24.0f, 0.3f);
    CHECK_NEAR(l.full_deg[1], 36.0f, 0.3f);
}

/* A write that does not move its side ends the run; both first measures are
 * in by then. */
TEST_CASE(a_failed_run_has_the_check_too)
{
    rig_init(0u);
    g.cfg.target_deg[0] = g.cfg.target_deg[1] = 20.0f;
    g.cfg.full_travel = 150u;
    g.frozen[0] = g.frozen[1] = true;
    CHECK(start());
    run_for(RAUTO_MS);
    CHECK_EQ(g.run.verdict, SERVO_RAUTO_FAIL);
    servo_linkage_t l;
    servo_rauto_linkage(&g.run, 150u, &l);
    CHECK(l.known);
    CHECK_EQ(l.used_pct, 67u);
    CHECK(in_report("Travel used:    67%"));
}

TEST_CASE(a_run_without_both_measures_has_none)
{
    servo_linkage_t l;
    rig_init(0u);
    servo_rauto_linkage(&g.run, 150u, &l);
    CHECK(!l.known);
    servo_rauto_linkage(NULL, 150u, &l);
    CHECK(!l.known);
    /* A stop short of the target ends it before they are judged. */
    g.stop_us[0] = 1300u;
    g.cfg.full_travel = 150u;
    CHECK(start());
    servo_rauto_linkage(&g.run, 150u, &l);
    CHECK(!l.known);
    run_for(RAUTO_MS);
    CHECK_EQ(g.run.why, SERVO_RAUTO_WHY_STOP);
    servo_rauto_linkage(&g.run, 150u, &l);
    CHECK(!l.known);
    CHECK(!in_report("LINKAGE"));
    CHECK(strstr(g.csv, "linkage=") == NULL);
    /* Both end pulses to one side: the angles are of no two sides. */
    rig_init(0u);
    g.dir[0] = 1.0f;
    CHECK(start());
    run_for(RAUTO_MS);
    CHECK_EQ(g.run.why, SERVO_RAUTO_WHY_MAPPING);
    CHECK(g.run.have_first[0] && g.run.have_first[1]);
    servo_rauto_linkage(&g.run, 150u, &l);
    CHECK(!l.known);
}

TEST_CASE(a_hitec_servo_takes_its_travel_as_read)
{
    rig_init(0u);
    g.cfg.family = SERVO_RAUTO_FAM_HITEC_C;
    g.cfg.full_travel = 150u;
    g.v[0] = g.v[1] = 110u;
    g.cfg.target_deg[0] = g.cfg.target_deg[1] = 20.0f;
    CHECK(start());
    run_for(RAUTO_MS);
    servo_linkage_t l;
    servo_rauto_linkage(&g.run, 150u, &l);
    CHECK(l.known);
    CHECK_EQ(l.full, 0u);
    CHECK_EQ(l.used_pct, 91u);
    CHECK(in_report("Full travel:    as read"));
    CHECK(in_report("Levers:         they fit, 80% or more"));
    CHECK(!in_report("Servo arm:"));
}

TEST_CASE(the_pair_is_left_out_of_a_full_info_cell)
{
    for (unsigned room = 38u; room <= 41u; ++room) {
        rig_init(0u);
        g.cfg.target_deg[0] = g.cfg.target_deg[1] = 20.0f;
        g.cfg.full_travel = 150u;
        memset(g.cfg.info, 'x', SERVO_RUN_INFO_MAX - 1u - room);
        CHECK(start());
        run_for(RAUTO_MS);
        /* "&linkage=67% arm 0.7x horn 1.4x full 150" is 40 characters. */
        CHECK_EQ(strstr(g.csv, "linkage=") != NULL, room >= 40u);
    }
}

TEST_CASE(both_languages_write_the_report)
{
    static const char *k_de[SERVO_STR_COUNT];
    for (int i = 0; i < (int)SERVO_STR_COUNT; ++i) {
        k_de[i] = servo_str((servo_str_t)i);
    }
    k_de[SERVO_STR_LK_R_ARM] = "Servohorn: %u.%ux, %s, dann %u%%";
    k_de[SERVO_STR_LK_R_LONGER] = "länger";
    rig_init(0u);
    g.cfg.text = k_de;
    g.cfg.target_deg[0] = g.cfg.target_deg[1] = 33.0f;
    g.cfg.full_travel = 150u;
    CHECK(start());
    run_for(RAUTO_MS);
    CHECK(in_report("Servohorn: 1.1x, länger, dann 99%"));
    CHECK(in_report("Rudder horn:    0.9x, shorter, then 9"));
    /* No better factor: its own line. */
    rig_init(0u);
    g.gain = 0.586f;
    g.cfg.target_deg[0] = g.cfg.target_deg[1] = 66.0f;
    g.cfg.full_travel = 150u;
    CHECK(start());
    run_for(RAUTO_MS);
    CHECK(in_report("Levers:         no better factor in steps of 0.1x"));
}

int main(void)
{
    RUN(the_levers_of_the_plans_table);
    RUN(the_larger_side_decides_and_keeps_its_target_in_reach);
    RUN(eighty_percent_is_good_and_a_hundred_still);
    RUN(a_larger_value_read_wins_over_the_full_one);
    RUN(what_was_not_measured_gives_no_result);
    RUN(a_factor_that_changes_nothing_is_no_advice);
    RUN(factors_and_shares_stay_within_their_cells);
    RUN(a_measured_share_is_never_the_files_sign_for_none);
    RUN(the_word_names_share_factors_and_full_value);
    RUN(a_servo_shortened_before_reads_the_same_share);
    RUN(swapped_registers_give_each_side_its_own_value);
    RUN(a_failed_run_has_the_check_too);
    RUN(a_run_without_both_measures_has_none);
    RUN(a_hitec_servo_takes_its_travel_as_read);
    RUN(the_pair_is_left_out_of_a_full_info_cell);
    RUN(both_languages_write_the_report);
    return test_summary("servo_linkage");
}
