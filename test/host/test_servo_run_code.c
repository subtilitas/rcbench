/**
 * @file test_servo_run_code.c
 * @brief servo_run.h's reason codes: every reason of every engine has one,
 *        a person's under SERVO_RUN_C_FAULTS and an error's not, and no two
 *        reasons of one engine share a code but the ones that say the same.
 *
 * SPDX-License-Identifier: MIT
 */
#include <stdio.h>
#include <string.h>

#include "greatest.h"
#include "log_event.h"
#include "servo_run_int.h"

/** @brief The codes of one engine's reasons 1 to @p n - 1, and how many
 *         repeat one before them. */
static int repeats(const servo_run_code_t *c, int n)
{
    int twice = 0;
    for (int i = 1; i < n; ++i) {
        CHECK(c[i] != SERVO_RUN_C_NONE);
        for (int k = 1; k < i; ++k) {
            twice += c[i] == c[k] ? 1 : 0;
        }
    }
    return twice;
}

TEST_CASE(every_reason_has_a_code)
{
    servo_run_code_t c[64] = { SERVO_RUN_C_NONE };
    CHECK(SERVO_TEST_AB_COUNT <= 64);
    for (int i = 0; i < (int)SERVO_TEST_AB_COUNT; ++i) {
        c[i] = svs_code_abort((servo_test_abort_t)i, true);
    }
    /* STOP, OPERATOR; an error's sites share one, the text has the site. */
    CHECK_EQ(repeats(c, (int)SERVO_TEST_AB_E_LIMIT), 1);
    for (int i = (int)SERVO_TEST_AB_ERROR; i < (int)SERVO_TEST_AB_COUNT; ++i) {
        CHECK_EQ(c[i], SERVO_RUN_C_BENCH_STOP);
        char cell[LOG_EVENT_MAX];
        const log_event_t e = {
            (uint8_t)LOG_EVT_ERROR, (uint8_t)(i - (int)SERVO_TEST_AB_ERROR),
        };
        (void)log_event_format(&e, cell, sizeof(cell));
        CHECK_STR_EQ(servo_test_abort_name((servo_test_abort_t)i), cell);
    }
    /* In both, one entry is the reason of a servo_test_abort_t: a STOP. */
    for (int i = 0; i < (int)SERVO_LIMRUN_WHY_COUNT; ++i) {
        c[i] = svs_code_limit((servo_limrun_why_t)i, SERVO_TEST_AB_STOP, true);
    }
    CHECK_EQ(repeats(c, (int)SERVO_LIMRUN_WHY_COUNT), 1);  /* NOT_KST, _HITEC */
    for (int i = 0; i < (int)SERVO_RAUTO_WHY_COUNT; ++i) {
        c[i] = svs_code_rauto((servo_rauto_why_t)i, SERVO_TEST_AB_STOP, true);
    }
    CHECK_EQ(repeats(c, (int)SERVO_RAUTO_WHY_COUNT), 0);
    for (int i = (int)SNT_END_USER; i < (int)SNT_ENDS; ++i) {
        c[i - 1] = svs_code_node((snt_end_t)i, true);
    }
    CHECK_EQ(repeats(c, (int)SNT_ENDS - 1), 1);         /* USER, STOP */
    CHECK_EQ(svs_code_node(SNT_END_DONE, true), SERVO_RUN_C_NONE);
    CHECK_EQ(svs_code_abort(SERVO_TEST_AB_COUNT, true), SERVO_RUN_C_NONE);
}

TEST_CASE(only_a_persons_end_is_under_the_faults)
{
    for (int i = 1; i < (int)SERVO_TEST_AB_COUNT; ++i) {
        const servo_test_abort_t why = (servo_test_abort_t)i;
        const servo_run_code_t c = svs_code_abort(why, false);
        /* What servo_test_abort_error() calls an error is never a
         * person's. */
        CHECK(!servo_test_abort_error(why) || c >= SERVO_RUN_C_FAULTS);
        const bool person = why == SERVO_TEST_AB_OPERATOR
                            || why == SERVO_TEST_AB_LEFT
                            || why == SERVO_TEST_AB_SETTINGS
                            || why == SERVO_TEST_AB_DECLINED
                            || why == SERVO_TEST_AB_NO_ANSWER;
        CHECK_EQ(c < SERVO_RUN_C_FAULTS, person);
    }
    CHECK_EQ(svs_code_abort(SERVO_TEST_AB_STOP, true), SERVO_RUN_C_STOP);
    CHECK_EQ(svs_code_abort(SERVO_TEST_AB_STOP, false),
             SERVO_RUN_C_BENCH_STOP);
    CHECK_EQ(svs_code_node(SNT_END_STOP, false), SERVO_RUN_C_BENCH_STOP);
}

TEST_CASE(a_start_that_failed_names_its_step)
{
    static const struct {
        servo_seq_part_t part;
        servo_seq_why_t  why;
        servo_run_code_t code;
    } t[] = {
        { SERVO_SEQ_PART_PWM, SERVO_SEQ_WHY_TIMEOUT, SERVO_RUN_C_START_PWM },
        { SERVO_SEQ_PART_PROG_5V, SERVO_SEQ_WHY_REFUSED,
          SERVO_RUN_C_START_5V },
        { SERVO_SEQ_PART_PD_MINI, SERVO_SEQ_WHY_TIMEOUT,
          SERVO_RUN_C_START_PD },
        { SERVO_SEQ_PART_ARM, SERVO_SEQ_WHY_TIMEOUT, SERVO_RUN_C_START_ARM },
        { SERVO_SEQ_PART_RUN, SERVO_SEQ_WHY_REFUSED, SERVO_RUN_C_START_RUN },
        { SERVO_SEQ_PART_CLEAR, SERVO_SEQ_WHY_TIMEOUT,
          SERVO_RUN_C_START_FAILSAFE },
        { SERVO_SEQ_PART_ARM, SERVO_SEQ_WHY_FAILSAFE,
          SERVO_RUN_C_START_FAILSAFE },
        { SERVO_SEQ_PART_ARM, SERVO_SEQ_WHY_STOP, SERVO_RUN_C_TOUCH },
    };
    for (size_t i = 0; i < sizeof(t) / sizeof(t[0]); ++i) {
        servo_seq_t q;
        servo_seq_init(&q);
        q.part = (uint8_t)t[i].part;
        q.why = (uint8_t)t[i].why;
        CHECK_EQ(svs_code_start(&q, SERVO_TEST_AB_TOUCH, true), t[i].code);
    }
}

TEST_CASE(the_end_word_is_left_out_of_a_cell_it_does_not_fit)
{
    char cell[SERVO_RUN_INFO_MAX] = "";
    servo_run_end_word(cell, sizeof(cell), "STOP");
    CHECK_STR_EQ(cell, "end=STOP");
    snprintf(cell, sizeof(cell), "dut=MG90S");
    servo_run_end_word(cell, sizeof(cell), "ERROR LIMIT");
    CHECK_STR_EQ(cell, "dut=MG90S&end=ERROR LIMIT");
    /* The last byte that fits, and one more. */
    const size_t add = strlen("&end=STOP");
    memset(cell, 'x', sizeof(cell));
    cell[sizeof(cell) - 1u - add] = '\0';
    servo_run_end_word(cell, sizeof(cell), "STOP");
    CHECK_EQ(strlen(cell), sizeof(cell) - 1u);
    memset(cell, 'x', sizeof(cell));
    cell[sizeof(cell) - add] = '\0';
    servo_run_end_word(cell, sizeof(cell), "STOP");
    CHECK_EQ(strlen(cell), sizeof(cell) - add);
}

int main(void)
{
    RUN(the_end_word_is_left_out_of_a_cell_it_does_not_fit);
    RUN(every_reason_has_a_code);
    RUN(only_a_persons_end_is_under_the_faults);
    RUN(a_start_that_failed_names_its_step);
    return test_summary("servo_run_code");
}
