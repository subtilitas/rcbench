/**
 * @file test_servo_limrun_any.c
 * @brief SEARCH ONLY on a PROG PORT with a servo that no programmer reads:
 *        the run's own steps (servo_limrun_rig.h).
 *
 * The failures this is about: a search that needs no value of the servo and
 * ends because it has none; a run that is to write and goes on without the
 * values; a session that breaks off and is taken for a servo without
 * programming; and an empty port that reads as two free ends.
 *
 * SPDX-License-Identifier: MIT
 */
#include "servo_limrun_rig.h"

#include "log_info.h"

/** @brief The bench at rest on a PROG PORT.  @param program SEARCH + PROGRAM */
static void posed(bool program)
{
    rig_init(0u, false);
    g.cfg.program = program;
}

/** @brief A bench whose servo answers no CONNECT. */
static void silent(bool program)
{
    posed(program);
    g.fail_at = 1u;
    g.fail_no_servo = true;
}

/* The run goes on as on a SERVO PWM pin: ARMED again after the LEAVE, from
 * PULSE CENTER out to PULSE MIN and PULSE MAX, the stops found, nothing
 * written, and the report and the CSV say that no value was read. */
TEST_CASE(a_servo_that_does_not_answer_is_searched)
{
    silent(false);
    snprintf(g.cfg.info, sizeof(g.cfg.info), "%s", "type=STANDARD");
    CHECK(start());
    run_for(RUN_MS);
    CHECK_EQ(g.run.state, SERVO_LIMRUN_DONE);
    CHECK_EQ(g.run.verdict, SERVO_LIMRUN_FOUND);
    CHECK(g.run.unread && !g.run.read_once);
    CHECK_EQ(g.connects, 1u);
    CHECK_EQ(g.leaves, 1u);
    CHECK_EQ(g.connects_at_drive, 1u);
    CHECK_EQ(g.leaves_at_drive, 1u);
    CHECK_EQ(g.write_ops, 0u);
    CHECK_EQ(g.run.ctr_us, CENTER);
    CHECK_EQ(g.run.end_us[SERVO_LIMRUN_LO], MIN_US);
    CHECK_EQ(g.run.end_us[SERVO_LIMRUN_HI], MAX_US);
    CHECK(g.run.first[0].done && g.run.first[0].bound);
    CHECK(g.run.first[1].done && g.run.first[1].bound);
    CHECK(g.released && g.off);
    CHECK(!servo_limrun_restore(&g.run));
    CHECK(strstr(g.report, servo_str(SERVO_STR_L_R_NOT_READ)) != NULL);
    CHECK(strstr(g.report, servo_str(SERVO_STR_L_R_PROG_NO_SERVO)) == NULL);
    CHECK(strstr(g.report, "Servo pulses:") == NULL);
    char line[SERVO_TEST_LINE_MAX];
    CHECK(servo_limrun_csv_line(&g.run, 1u, line, sizeof(line)));
    CHECK(strstr(line, ";type=STANDARD&values=not read") != NULL);
    CHECK(servo_limrun_csv_line(&g.run, 2u, line, sizeof(line)));
    CHECK(strstr(line, "not read") == NULL);
}

/* Its silence is the answer to a question and no error of the bench, which
 * would switch the outputs off; where the run is to write it is one. */
TEST_CASE(the_silence_is_an_error_of_a_run_that_writes_alone)
{
    silent(false);
    CHECK(start());
    CHECK(run_to(SERVO_LIMRUN_PH_CONNECT, RUN_MS));
    CHECK(servo_limrun_probes(&g.run));
    for (int pulses = 0; pulses < 2; ++pulses) {
        silent(pulses == 0);
        g.cfg.set_pulses = pulses != 0;
        CHECK(start());
        CHECK(run_to(SERVO_LIMRUN_PH_CONNECT, RUN_MS));
        CHECK(!servo_limrun_probes(&g.run));
        run_for(RUN_MS);
        CHECK_EQ(g.run.verdict, SERVO_LIMRUN_FAIL);
        CHECK_EQ(g.run.why, SERVO_LIMRUN_WHY_NOT_KST);
        CHECK(!g.run.unread && !g.driven);
        CHECK_EQ(g.write_ops, 0u);
    }
}

/* Every family is asked first; the search comes after the last one. */
TEST_CASE(every_maker_is_asked_before)
{
    posed(false);
    g.one_family = true;
    g.answers_as = (uint8_t)SERVO_LIMRUN_FAM_COUNT;     /* none */
    g.cfg.ask.more[0] = (uint8_t)SERVO_LIMRUN_FAM_HITEC_D;
    g.cfg.ask.more[1] = (uint8_t)SERVO_LIMRUN_FAM_HITEC_C;
    g.cfg.ask.more_n = 2u;
    CHECK(start());
    run_for(RUN_MS);
    CHECK_EQ(g.connects, 3u);
    CHECK_EQ(g.leaves, 3u);
    CHECK_EQ(g.run.verdict, SERVO_LIMRUN_FOUND);
    CHECK(g.run.unread);

    posed(false);
    g.one_family = true;
    g.answers_as = (uint8_t)SERVO_LIMRUN_FAM_HITEC_D;
    g.cfg.ask.more[0] = (uint8_t)SERVO_LIMRUN_FAM_HITEC_D;
    g.cfg.ask.more_n = 1u;
    CHECK(start());
    run_for(RUN_MS);
    CHECK_EQ(g.connects, 2u);
    CHECK(!g.run.unread && g.run.read_once);
}

/* What is not a missing answer ends the run as before: a session that
 * breaks off, a servo read with values the rules do not take, a LEAVE that
 * does not give the port back. */
TEST_CASE(a_broken_session_or_a_wrong_read_ends_the_run)
{
    posed(false);
    g.fail_at = 1u;
    CHECK(start());
    run_for(RUN_MS);
    CHECK_EQ(g.run.verdict, SERVO_LIMRUN_ABORTED);
    CHECK_EQ(g.run.why, SERVO_LIMRUN_WHY_PROG);
    CHECK(!g.driven && !g.run.unread);

    posed(false);
    g.not_kst = true;
    CHECK(start());
    run_for(RUN_MS);
    CHECK_EQ(g.run.verdict, SERVO_LIMRUN_FAIL);
    CHECK_EQ(g.run.why, SERVO_LIMRUN_WHY_NOT_KST);
    CHECK(!g.driven && !g.run.unread);

    silent(false);
    g.leave_fail_at = 1u;
    CHECK(start());
    run_for(RUN_MS);
    CHECK_EQ(g.run.verdict, SERVO_LIMRUN_ABORTED);
    CHECK_EQ(g.run.why, SERVO_LIMRUN_WHY_PROG);
    CHECK(!g.driven);
}

/** @brief Row 1's `info` cell of a run on a servo that does not answer.
 *  @param info the run's description  @param line room for the row
 *  @param n its size  @return the cell, in @p line */
static const char *cell_of(const char *info, char *line, size_t n)
{
    silent(false);
    snprintf(g.cfg.info, sizeof(g.cfg.info), "%s", info);
    CHECK(start());
    run_for(RUN_MS);
    CHECK(servo_limrun_csv_line(&g.run, 1u, line, n));
    return strrchr(line, ';') + 1;
}

/* The word is a pair of its own: a reader has every value of the description
 * as it was, the id among them, by which the log viewer finds the run. */
TEST_CASE(the_words_of_the_values_change_no_value_of_the_description)
{
    char line[SERVO_TEST_LINE_MAX];
    log_info_t in;
    const char *c = cell_of("type=STANDARD&id=ACME-00001", line, sizeof(line));
    CHECK_STR_EQ(c, "type=STANDARD&id=ACME-00001&values=not read");
    CHECK(log_info_parse(c, &in));
    CHECK_STR_EQ(in.id, "ACME-00001");
    c = cell_of("type=STANDARD&angle=AS5600", line, sizeof(line));
    CHECK(log_info_parse(c, &in));
    CHECK_STR_EQ(in.angle, "AS5600");
    CHECK_STR_EQ(in.id, "");
    CHECK_STR_EQ(cell_of("", line, sizeof(line)), "values=not read");
    /* 191 characters and the 16 of the pair are the 207 a cell holds. */
    for (int over = 0; over < 2; ++over) {
        char info[SERVO_RUN_INFO_MAX];
        memset(info, 'x', sizeof(info));
        info[191 + over] = '\0';
        c = cell_of(info, line, sizeof(line));
        CHECK_EQ(strlen(c), over == 0 ? 207u : 192u);
    }
}

/* Nothing on the port: no answer and no current, so both ends "free" are no
 * finding.  At 20mA, the least CENTER takes for a servo, they are. */
TEST_CASE(an_empty_port_is_no_free_servo)
{
    for (int16_t ma = 19; ma <= 20; ++ma) {
        silent(false);
        g.fixed = true;
        g.extra_ma = ma;
        CHECK(start());
        run_for(RUN_MS);
        CHECK_EQ(g.run.state, SERVO_LIMRUN_DONE);
        CHECK_EQ(g.run.verdict, ma < SERVO_CENTER_SEEN_MA
                                    ? SERVO_LIMRUN_FAIL : SERVO_LIMRUN_FREE);
        CHECK_EQ(g.run.why, ma < SERVO_CENTER_SEEN_MA
                                ? SERVO_LIMRUN_WHY_NOT_SEEN
                                : SERVO_LIMRUN_WHY_NONE);
        /* A FAIL ends SAFE and the panel takes the supply off; a finding
         * takes it off itself, as with a servo that was read. */
        CHECK(g.released);
        CHECK_EQ(g.disarms, ma < SERVO_CENTER_SEEN_MA ? 2u : 1u);
        CHECK_EQ(g.off, ma >= SERVO_CENTER_SEEN_MA);
    }
}

/* STOP while the CONNECT has no answer yet: nothing is driven after it. */
TEST_CASE(a_stop_in_the_connect_ends_it)
{
    silent(false);
    CHECK(start());
    CHECK(run_to(SERVO_LIMRUN_PH_CONNECT, RUN_MS));
    servo_limrun_abort(&g.run, SERVO_TEST_AB_STOP, g.now);
    run_for(RUN_MS);
    CHECK_EQ(g.run.verdict, SERVO_LIMRUN_ABORTED);
    CHECK(!g.driven && !g.run.unread);
}

int main(void)
{
    RUN(a_servo_that_does_not_answer_is_searched);
    RUN(the_silence_is_an_error_of_a_run_that_writes_alone);
    RUN(every_maker_is_asked_before);
    RUN(a_broken_session_or_a_wrong_read_ends_the_run);
    RUN(the_words_of_the_values_change_no_value_of_the_description);
    RUN(an_empty_port_is_no_free_servo);
    RUN(a_stop_in_the_connect_ends_it);
    return test_summary("servo_limrun_any");
}
