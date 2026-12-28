/**
 * @file
 * @brief A batch whose angle source, an AS5600 switched on in SETUP, does not
 *        answer, on the simulated plane of plane_batch_run_rig.h.
 *
 * LIMIT RUN and TEST go without angles then, each servo judged anew at its
 * own start; READY says it beforehand, the running step, the result, the
 * summary and the batch's file say it after.  A source lost during a run
 * ends that run as before.
 *
 * Cases:
 * - a_silent_source_is_amber_on_ready_and_every_servo_runs
 * - a_source_that_comes_back_between_two_servos_is_read_again
 * - a_source_lost_during_a_run_ends_it
 * - a_run_with_angles_never_reads_without_angles_while_it_ends
 * - a_silent_run_reads_without_angles_to_its_end
 * - a_test_with_a_silent_source_runs_without_angles
 * - a_source_that_is_off_is_not_mentioned
 *
 * SPDX-License-Identifier: MIT
 */
#include "plane_batch_run_rig.h"

#include "plane_sum_int.h"

static plane_batch_data_t g_d;

/** @brief The AS5600 on in SETUP and held by the IOmcu.
 *  @param answers It gives readings; false: it is silent from now on. */
static void as5600(bool answers)
{
    settings_set(SET_ENC_EN, 1.0f);
    settings_set(SET_ANGLE_SOURCE, (float)SERVO_ANGLE_AS5600);
    servo_screen_set_enc_held(true);
    ra.enc = answers;
    if (!answers) {
        const servo_test_enc_t none = { .valid = false,
                                        .taken_ms = g_rig.ms };
        servo_screen_encoder(&none);
    }
    bp_ms(100u);
}

/** @brief READY's row ANGLE.  @return it; NULL without one */
static const pb_check_t *angle_row(void)
{
    for (uint8_t i = 0u; i < pb.rows; ++i) {
        if (strcmp(pb.row[i].label, TR(RDY_ANGLE)) == 0) {
            return &pb.row[i];
        }
    }
    return NULL;
}

/** @brief A new batch of @p run that writes nothing, up to the first READY.
 *  @param run The run.  @param pd The PD mini feeds the servo. */
static void to_ready(plane_run_t run, bool pd)
{
    bp_up_on(pd);
    bp_open();
    if (pd) {
        CHECK_EQ(plane_set_supply(plane_ctl_edit(), PLANE_K_AILERON_L1, 60u),
                 PLANE_OK);
    }
    bp_start(run, false);
    if (pd) {
        /* The rig's meter watches PORT 1 alone. */
        bp_tap(PLANE_C_DOT, PLANE_K_AILERON_R1);
        bp_tap(PLANE_C_DOT, PLANE_K_RUDDER_1);
    }
    bp_center();
    CHECK_EQ(pb.b.step, PLANE_STEP_READY);
}

/** @brief The amber row, in both languages, and the hold not refused. */
static void ready_says_it(void)
{
    for (int lang = 0; lang < (int)UI_LANG_COUNT; ++lang) {
        ui_text_set_language((ui_lang_t)lang);
        bp_ms(60u);
        const pb_check_t *r = angle_row();
        CHECK(r != NULL);
        if (r != NULL) {
            char why[PB_WHY_SIZE];
            (void)snprintf(why, sizeof(why), TR(PB_NO_ANGLES_WHY), "AS5600");
            CHECK(r->warn && !r->bad);
            CHECK_STR_EQ(r->value, TR(RDY_TAG_NO_READING));
            CHECK_STR_EQ(r->why, why);
        }
        bp_page();
        CHECK(bp_ready());
    }
    ui_text_set_language(UI_LANG_EN);
    bp_ms(60u);
}

/** @brief GO on the servo shown to a result that is no failure.
 *  @return its position */
static plane_key_t run_one(void)
{
    const plane_key_t at = pb.b.key;
    bp_go();
    bp_ms(1500u);
    CHECK(pb_driven());                 /* past the 300ms of a gap */
    bp_page();
    CHECK(bp_run_out());
    bp_page();
    const uint8_t state = plane_ctl_batch()->row[at].state;
    if (state != (uint8_t)PLANE_FREE && state != (uint8_t)PLANE_BINDS
        && state != (uint8_t)PLANE_PASSED) {
        T_FAIL("state %u: %s", state, pb.res.why);
    }
    bp_ms(500u);
    return at;
}

/** @brief On to the next servo's READY. */
static void next_ready(void)
{
    CHECK_EQ(pb.b.step, PLANE_STEP_RESULT);
    bp_tap(PLANE_C_GO_ON, 0);
    bp_ms(300u);
    if (pb.b.step == PLANE_STEP_SIDE) {
        bp_tap(PLANE_C_GO_ON, 0);
        bp_ms(300u);
    }
    CHECK_EQ(pb.b.step, PLANE_STEP_READY);
}

TEST_CASE(a_silent_source_is_amber_on_ready_and_every_servo_runs)
{
    to_ready(PLANE_RUN_LIMIT_RUN, false);
    as5600(false);
    ready_says_it();
    const plane_key_t a = run_one();
    CHECK(pb.res.values.no_angles);
    next_ready();
    ready_says_it();
    const plane_key_t b = run_one();
    CHECK(a != b);
    CHECK(bp_batch(1u, &g_d));
    CHECK(g_d.row[a].no_angles && g_d.row[b].no_angles);
    CHECK_EQ(g_d.row[a].code + g_d.row[b].code, 0u);
    /* On to the summary: its rows and each servo's figures. */
    for (int i = 0; i < 8 && pb.b.step != PLANE_STEP_END; ++i) {
        if (pb.b.step == PLANE_STEP_PLUG) {
            bp_tap(PLANE_C_SKIP, 0);
        } else {
            next_ready();
            (void)run_one();
            bp_tap(PLANE_C_GO_ON, 0);
        }
        bp_ms(300u);
    }
    CHECK_EQ(pb.b.step, PLANE_STEP_END);
    CHECK(ps_shows());
    for (int lang = 0; lang < (int)UI_LANG_COUNT; ++lang) {
        ui_text_set_language((ui_lang_t)lang);
        for (int row = 0; row < (int)ps_sum()->rows; ++row) {
            bp_page();
            bp_tap(PLANE_C_SUM_ROW, row);
            bp_page();
            bp_tap(PLANE_C_SUM_BACK, 0);
        }
    }
    ui_text_set_language(UI_LANG_EN);
    bp_down();
}

TEST_CASE(a_source_that_comes_back_between_two_servos_is_read_again)
{
    to_ready(PLANE_RUN_LIMIT_RUN, false);
    as5600(false);
    const plane_key_t a = run_one();
    next_ready();
    as5600(true);
    CHECK(angle_row() == NULL);
    const plane_key_t b = run_one();
    CHECK(!pb.res.values.no_angles);
    CHECK(bp_batch(1u, &g_d));
    CHECK(g_d.row[a].no_angles && !g_d.row[b].no_angles);
    bp_down();
}

TEST_CASE(a_source_lost_during_a_run_ends_it)
{
    to_ready(PLANE_RUN_LIMIT_RUN, false);
    as5600(true);
    CHECK(angle_row() == NULL);
    const plane_key_t a = pb.b.key;
    bp_go();
    bp_ms(3000u);
    CHECK(pb_driven());
    as5600(false);
    bp_ms(1000u);
    CHECK(bp_run_out());
    CHECK_EQ(pb.res.code, SERVO_RUN_C_AS5600_SILENT);
    CHECK(!pb.res.values.no_angles);
    CHECK(!plane_ctl_batch()->row[a].no_angles);
    bp_all_off("the source lost");
    bp_down();
}

/** @brief Every 10ms of the running step from now to the result: what the
 *         page says of the angles.
 *  @param none "without angles" is what it has to say. */
static void ending_says(bool none)
{
    unsigned ending = 0u, wrong = 0u;
    for (int i = 0; i < 1000 && pb.b.step == PLANE_STEP_RUNNING; ++i) {
        ending += pb.st.state == SERVO_RUN_ST_ENDING ? 1u : 0u;
        wrong += pb.st.no_angles != none ? 1u : 0u;
        bp_ms(10u);
    }
    CHECK_EQ(pb.b.step, PLANE_STEP_RESULT);
    CHECK(ending > 10u);
    CHECK_EQ(wrong, 0u);
}

TEST_CASE(a_run_with_angles_never_reads_without_angles_while_it_ends)
{
    to_ready(PLANE_RUN_LIMIT_RUN, false);
    as5600(true);
    bp_go();
    bp_ms(3000u);
    CHECK(pb_driven());
    as5600(false);
    ending_says(false);
    CHECK_EQ(pb.res.code, SERVO_RUN_C_AS5600_SILENT);
    bp_all_off("the source lost");
    bp_down();
}

TEST_CASE(a_silent_run_reads_without_angles_to_its_end)
{
    to_ready(PLANE_RUN_LIMIT_RUN, false);
    as5600(false);
    bp_go();
    bp_ms(1500u);
    CHECK(pb_driven());
    as5600(true);
    servo_screen_stop_pressed(true);
    p5_stop(true);
    ending_says(true);
    CHECK(pb.res.values.no_angles);
    bp_all_off("STOP");
    bp_down();
}

TEST_CASE(a_test_with_a_silent_source_runs_without_angles)
{
    to_ready(PLANE_RUN_TEST, true);
    as5600(false);
    ready_says_it();
    const plane_key_t a = run_one();
    CHECK(pb.res.values.no_angles);
    CHECK(bp_batch(1u, &g_d));
    CHECK(g_d.row[a].no_angles);
    bp_down();
}

TEST_CASE(a_source_that_is_off_is_not_mentioned)
{
    to_ready(PLANE_RUN_LIMIT_RUN, false);
    settings_set(SET_ENC_EN, 0.0f);
    bp_ms(100u);
    CHECK(angle_row() == NULL);
    const plane_key_t a = run_one();
    CHECK(!plane_ctl_batch()->row[a].no_angles);
    bp_down();
}

int main(void)
{
    RUN(a_silent_source_is_amber_on_ready_and_every_servo_runs);
    RUN(a_source_that_comes_back_between_two_servos_is_read_again);
    RUN(a_source_lost_during_a_run_ends_it);
    RUN(a_run_with_angles_never_reads_without_angles_while_it_ends);
    RUN(a_silent_run_reads_without_angles_to_its_end);
    RUN(a_test_with_a_silent_source_runs_without_angles);
    RUN(a_source_that_is_off_is_not_mentioned);
    return test_summary("plane_batch_silent");
}
