/**
 * @file
 * @brief MOTOR & ESC > BALANCE's step line (mbal_guide.h): the step from
 *        the node's reading, the runs and the solver's status, and its
 *        text in English and German.
 *
 * Cases:
 * - no_node_names_how_to_bind
 * - nothing_taken_and_no_revolution_is_step_1
 * - a_turning_rotor_asks_for_the_baseline
 * - two_runs_step_through_baseline_and_trial
 * - four_runs_step_through_three_trials
 * - three_runs_step_through_bare_and_both_strips
 * - a_run_averaging_asks_to_hold_the_throttle
 * - a_stale_report_asks_for_the_node
 * - every_abort_reason_asks_to_press_its_key_again
 * - no_index_on_two_runs_points_at_four_runs
 * - a_method_switch_moves_the_step
 * - every_solver_status_ends_the_line
 * - an_edf_puts_the_trial_on_the_hub
 * - each_kind_reads_in_german
 * - with_the_limit_in_force_a_trial_goes_up_to_it
 *
 * SPDX-License-Identifier: MIT
 */
#include <string.h>

#include "greatest.h"

#include "balance_screen.h"
#include "gfx.h"
#include "mbal_guide.h"
#include "motor_balance.h"
#include "ui_text.h"

/** @brief A reading: fresh, a counted revolution with the index. */
static nb_reading_t turning(void)
{
    nb_reading_t r;
    memset(&r, 0, sizeof r);
    r.live = NB_LIVE_FRESH;
    r.word = NB_Q_GOOD;
    r.valid = true;
    r.phase = true;
    r.rpm = 8000u;
    r.quality = 94u;
    return r;
}

/** @brief Runs of @p method, none taken. */
static nb_session_t runs(uint8_t method)
{
    nb_session_t s;
    nb_init(&s);
    nb_set_method(&s, method);
    return s;
}

/** @brief Run @p i taken. */
static void done(nb_session_t *s, int i)
{
    s->cap[i].state = NB_CAP_DONE;
}

/** @brief The step for @p r and @p s, not solved. */
static mbg_step_t step(const nb_reading_t *r, const nb_session_t *s)
{
    return mbg_derive(r, s, false, 0u);
}

/** @brief The step's English text with a propeller of 2 blades, 0.50g. */
static const char *text(const mbg_step_t *st, uint8_t method, int rotor)
{
    static char out[128];
    const mbg_fmt_t f = { .method = method, .rotor = rotor, .blades = 2,
                          .trial_g = 0.5f, .taken = 3u };
    return mbg_text(st, &f, out, sizeof out);
}

TEST_CASE(no_node_names_how_to_bind)
{
    ui_text_set_language(UI_LANG_EN);
    nb_reading_t r = turning();
    r.live = NB_LIVE_SIMULATED;
    nb_session_t s = runs(NB_TWO_RUNS);
    mbg_step_t st = step(&r, &s);
    CHECK_EQ(st.kind, MBG_NO_NODE);
    CHECK_EQ(st.key, MBAL_KEY_BIND);
    CHECK_STR_EQ(text(&st, NB_TWO_RUNS, ROTOR_PROP),
                 "NO BALANCE NODE: PRESS BALANCE NODE, SWITCH IT ON, SCAN, "
                 "BIND");
    CHECK_EQ(mbg_derive(NULL, &s, false, 0u).kind, MBG_NO_NODE);
    CHECK_EQ(mbg_derive(&r, NULL, false, 0u).kind, MBG_NO_NODE);
    /* Runs an unbind kept keep their correction. */
    done(&s, 0);
    done(&s, 1);
    CHECK_EQ(mbg_derive(&r, &s, true, VIBE_SOLVE_OK).kind, MBG_DONE);
    CHECK_EQ(mbg_derive(NULL, &s, true, VIBE_SOLVE_OK).kind, MBG_DONE);
}

TEST_CASE(nothing_taken_and_no_revolution_is_step_1)
{
    ui_text_set_language(UI_LANG_EN);
    nb_reading_t r = turning();
    r.valid = false;
    r.phase = false;
    r.rpm = 0u;
    r.word = NB_Q_NO_REV;
    nb_session_t s = runs(NB_TWO_RUNS);
    const mbg_step_t st = step(&r, &s);
    CHECK_EQ(st.kind, MBG_SETUP);
    CHECK_EQ(st.step, 1);
    CHECK_EQ(st.key, -1);
    CHECK_STR_EQ(text(&st, NB_TWO_RUNS, ROTOR_PROP),
                 "1 SET BLADES AND PROPELLER OR EDF, RUN THE MOTOR AT ONE "
                 "THROTTLE");
}

TEST_CASE(a_turning_rotor_asks_for_the_baseline)
{
    ui_text_set_language(UI_LANG_EN);
    const nb_reading_t r = turning();
    nb_session_t s = runs(NB_TWO_RUNS);
    const mbg_step_t st = step(&r, &s);
    CHECK_EQ(st.kind, MBG_TAKE);
    CHECK_EQ(st.step, 2);
    CHECK_EQ(st.slot, 0);
    CHECK_EQ(st.key, MBAL_KEY_TAKE0);
    CHECK_STR_EQ(text(&st, NB_TWO_RUNS, ROTOR_PROP),
                 "2 HOLD THE THROTTLE STEADY, PRESS BASELINE");
}

TEST_CASE(two_runs_step_through_baseline_and_trial)
{
    ui_text_set_language(UI_LANG_EN);
    nb_reading_t r = turning();
    nb_session_t s = runs(NB_TWO_RUNS);
    done(&s, 0);
    /* The motor stopped to tape the mass on: still the trial's step. */
    r.valid = false;
    mbg_step_t st = step(&r, &s);
    CHECK_EQ(st.kind, MBG_TAKE);
    CHECK_EQ(st.step, 3);
    CHECK_EQ(st.key, MBAL_KEY_TAKE1);
    CHECK_STR_EQ(text(&st, NB_TWO_RUNS, ROTOR_PROP),
                 "3 STOP, TAPE 0.50g ON BLADE 1, SAME THROTTLE, PRESS "
                 "TRIAL 0°");
    done(&s, 1);
    st = mbg_derive(&r, &s, true, VIBE_SOLVE_OK);
    CHECK_EQ(st.kind, MBG_DONE);
    CHECK_EQ(st.key, -1);
}

TEST_CASE(four_runs_step_through_three_trials)
{
    ui_text_set_language(UI_LANG_EN);
    const nb_reading_t r = turning();
    nb_session_t s = runs(NB_FOUR_RUNS);
    static const char *const want[] = {
        "2 HOLD THE THROTTLE STEADY, PRESS BASELINE",
        "3 STOP, TAPE 0.50g ON BLADE 1, SAME THROTTLE, PRESS TRIAL 0°",
        "4 STOP, MASS TO 120° FROM BLADE 1, SAME THROTTLE, PRESS TRIAL 120°",
        "5 STOP, MASS TO 240° FROM BLADE 1, SAME THROTTLE, PRESS TRIAL 240°",
    };
    for (int i = 0; i < 4; ++i) {
        const mbg_step_t st = step(&r, &s);
        CHECK_EQ(st.kind, MBG_TAKE);
        CHECK_EQ(st.step, 2 + i);
        CHECK_EQ(st.key, MBAL_KEY_TAKE0 + i);
        CHECK_STR_EQ(text(&st, NB_FOUR_RUNS, ROTOR_PROP), want[i]);
        done(&s, i);
    }
    CHECK_EQ(mbg_derive(&r, &s, true, VIBE_SOLVE_WEAK).kind, MBG_DONE);
}

TEST_CASE(three_runs_step_through_bare_and_both_strips)
{
    ui_text_set_language(UI_LANG_EN);
    nb_reading_t r = turning();
    r.phase = false;            /* the ADXL345 node has no index */
    nb_session_t s = runs(NB_THREE_RUNS);
    static const char *const want[] = {
        "2 HOLD THE THROTTLE STEADY, PRESS BARE",
        "3 STOP, STRIP ON EITHER BLADE (= A), SAME THROTTLE, PRESS STRIP ON A",
        "4 STOP, SAME STRIP TO BLADE B, SAME THROTTLE, PRESS STRIP ON B",
    };
    for (int i = 0; i < 3; ++i) {
        const mbg_step_t st = step(&r, &s);
        CHECK_EQ(st.kind, MBG_TAKE);
        CHECK_EQ(st.key, MBAL_KEY_TAKE0 + i);
        CHECK_STR_EQ(text(&st, NB_THREE_RUNS, ROTOR_PROP), want[i]);
        done(&s, i);
    }
    const mbg_step_t st = mbg_derive(&r, &s, true, VIBE_THREE_OK);
    CHECK_EQ(st.kind, MBG_DONE);
    const vibe_three_t t = { .status = VIBE_THREE_OK, .blade =
                             VIBE_THREE_BLADE_B, .mass = 1.23f,
                             .ratio = 2.5f };
    char out[128];
    const mbg_fmt_t f = { .method = NB_THREE_RUNS, .blades = 2,
                          .trial_g = 0.5f, .three = &t };
    CHECK_STR_EQ(mbg_text(&st, &f, out, sizeof out),
                 "DONE: REMOVE THE STRIP, ADD 1.23g ON BLADE B (2.5x)");
}

TEST_CASE(a_run_averaging_asks_to_hold_the_throttle)
{
    ui_text_set_language(UI_LANG_EN);
    const nb_reading_t r = turning();
    nb_session_t s = runs(NB_TWO_RUNS);
    done(&s, 0);
    s.cap[1].state = NB_CAP_TAKING;
    s.taking = 1;
    const mbg_step_t st = step(&r, &s);
    CHECK_EQ(st.kind, MBG_TAKING);
    CHECK_EQ(st.slot, 1);
    CHECK_EQ(st.key, -1);
    CHECK_STR_EQ(text(&st, NB_TWO_RUNS, ROTOR_PROP),
                 "HOLD THE THROTTLE STEADY: TAKING TRIAL 0° 3/8");
}

TEST_CASE(a_stale_report_asks_for_the_node)
{
    ui_text_set_language(UI_LANG_EN);
    nb_reading_t r = turning();
    r.live = NB_LIVE_STALE;
    r.valid = false;
    nb_session_t s = runs(NB_FOUR_RUNS);
    done(&s, 0);
    mbg_step_t st = step(&r, &s);
    CHECK_EQ(st.kind, MBG_NO_REPORT);
    CHECK_EQ(st.key, -1);
    /* A result stands over a dropped link. */
    for (int i = 1; i < 4; ++i) {
        done(&s, i);
    }
    st = mbg_derive(&r, &s, true, VIBE_SOLVE_OK);
    CHECK_EQ(st.kind, MBG_DONE);
}

TEST_CASE(every_abort_reason_asks_to_press_its_key_again)
{
    ui_text_set_language(UI_LANG_EN);
    static const struct {
        uint8_t     fail;
        const char *want;
    } k_case[] = {
        { NB_FAIL_STALE,
          "NO REPORT: KEEP THE NODE IN REACH, PRESS TRIAL 0° AGAIN" },
        { NB_FAIL_NO_REV,
          "NO REVOLUTION: RUN THE MOTOR, PRESS TRIAL 0° AGAIN" },
        { NB_FAIL_RPM,
          "RPM MOVED: HOLD THE THROTTLE STEADY, PRESS TRIAL 0° AGAIN" },
        { NB_FAIL_RPM_BASE,
          "NOT BASELINE RPM: THROTTLE AS FOR BASELINE, PRESS TRIAL 0° "
          "AGAIN" },
        { NB_FAIL_SENSOR,
          "SENSOR FAULT: CHECK THE SENSOR'S WIRES, PRESS TRIAL 0° AGAIN" },
        { NB_FAIL_CLIPPED,
          "CLIPPED, VIBRATION TOO HIGH: TAKE LESS THROTTLE, PRESS TRIAL 0° "
          "AGAIN" },
        { NB_FAIL_RPM_RANGE,
          "RPM RANGE: CHECK THE ESC'S RPM, PRESS TRIAL 0° AGAIN" },
        { NB_FAIL_INDEX,
          "INDEX FAULT: CHECK THE MARK AND ITS SENSOR, PRESS TRIAL 0° "
          "AGAIN" },
        { NB_FAIL_RPM_NEEDED,
          "RPM NEEDED: GIVE THE RPM FROM THE ESC, PRESS TRIAL 0° AGAIN" },
        { NB_FAIL_RESTART,
          "MODE CHANGED: WAIT 2s, PRESS TRIAL 0° AGAIN" },
        { NB_FAIL_NONE,
          "RPM MOVED: HOLD THE THROTTLE STEADY, PRESS TRIAL 0° AGAIN" },
    };
    const nb_reading_t r = turning();
    for (size_t k = 0; k < sizeof k_case / sizeof k_case[0]; ++k) {
        nb_session_t s = runs(NB_TWO_RUNS);
        done(&s, 0);
        s.cap[1].state = NB_CAP_FAILED;
        s.cap[1].fail = k_case[k].fail;
        const mbg_step_t st = step(&r, &s);
        CHECK_EQ(st.kind, MBG_RETRY);
        CHECK_EQ(st.slot, 1);
        CHECK_EQ(st.why, k_case[k].fail);
        CHECK_EQ(st.key, MBAL_KEY_TAKE1);
        CHECK_STR_EQ(text(&st, NB_TWO_RUNS, ROTOR_PROP), k_case[k].want);
    }
    /* Three runs name their own keys: the bare run for the rpm. */
    nb_session_t s = runs(NB_THREE_RUNS);
    done(&s, 0);
    s.cap[1].state = NB_CAP_FAILED;
    s.cap[1].fail = NB_FAIL_RPM_BASE;
    const mbg_step_t st = step(&r, &s);
    CHECK_STR_EQ(text(&st, NB_THREE_RUNS, ROTOR_PROP),
                 "NOT BASELINE RPM: THROTTLE AS FOR BARE, PRESS STRIP ON A "
                 "AGAIN");
    /* Every reason has a line, none empty. */
    for (int f = 0; f < NB_FAIL_COUNT; ++f) {
        mbg_step_t one = st;
        one.why = (uint8_t)f;
        CHECK(strlen(text(&one, NB_TWO_RUNS, ROTOR_PROP)) > 10u);
    }
    {
        mbg_step_t one = st;
        one.why = NB_FAIL_COUNT;
        CHECK(strstr(text(&one, NB_TWO_RUNS, ROTOR_PROP), "AGAIN") != NULL);
    }
}

TEST_CASE(no_index_on_two_runs_points_at_four_runs)
{
    ui_text_set_language(UI_LANG_EN);
    nb_reading_t r = turning();
    r.phase = false;
    r.word = NB_Q_NO_PHASE;
    nb_session_t s = runs(NB_TWO_RUNS);
    mbg_step_t st = step(&r, &s);
    CHECK_EQ(st.kind, MBG_NEED_INDEX);
    CHECK_EQ(st.key, MBAL_KEY_FOUR);
    CHECK_STR_EQ(text(&st, NB_TWO_RUNS, ROTOR_PROP),
                 "NO INDEX IN THE REPORTS: 2 RUNS NEED THE MARK, PICK 4 "
                 "RUNS");
    /* A run that failed for it says the same and points at 4 RUNS. */
    r = turning();
    s.cap[0].state = NB_CAP_FAILED;
    s.cap[0].fail = NB_FAIL_NO_PHASE;
    st = step(&r, &s);
    CHECK_EQ(st.kind, MBG_RETRY);
    CHECK_EQ(st.key, MBAL_KEY_FOUR);
    CHECK_STR_EQ(text(&st, NB_TWO_RUNS, ROTOR_PROP),
                 "NO INDEX: AIM THE INDEX SENSOR AT THE MARK OR PICK 4 RUNS");
}

TEST_CASE(a_method_switch_moves_the_step)
{
    ui_text_set_language(UI_LANG_EN);
    nb_reading_t r = turning();
    r.phase = false;
    nb_session_t s = runs(NB_TWO_RUNS);
    CHECK_EQ(step(&r, &s).kind, MBG_NEED_INDEX);
    nb_set_method(&s, NB_FOUR_RUNS);
    mbg_step_t st = step(&r, &s);
    CHECK_EQ(st.kind, MBG_TAKE);
    CHECK_EQ(st.key, MBAL_KEY_TAKE0);
    /* Two of four taken, then the switch to two runs clears them. */
    done(&s, 0);
    done(&s, 1);
    CHECK_EQ(step(&r, &s).key, MBAL_KEY_TAKE2);
    r.phase = true;
    nb_set_method(&s, NB_TWO_RUNS);
    st = step(&r, &s);
    CHECK_EQ(st.kind, MBG_TAKE);
    CHECK_EQ(st.step, 2);
    nb_set_method(&s, NB_THREE_RUNS);
    CHECK_STR_EQ(text(&st, NB_THREE_RUNS, ROTOR_PROP),
                 "2 HOLD THE THROTTLE STEADY, PRESS BARE");
}

TEST_CASE(every_solver_status_ends_the_line)
{
    ui_text_set_language(UI_LANG_EN);
    const nb_reading_t r = turning();
    nb_session_t s = runs(NB_TWO_RUNS);
    done(&s, 0);
    done(&s, 1);
    static const struct {
        uint8_t     method;
        uint8_t     status;
        uint8_t     kind;
        const char *want;
    } k_case[] = {
        { NB_TWO_RUNS, VIBE_SOLVE_NO_EFFECT, MBG_REDO,
          "NO EFFECT: TAKE A HEAVIER TRIAL MASS, CLEAR AND START AGAIN" },
        { NB_TWO_RUNS, VIBE_SOLVE_INCONSISTENT, MBG_REDO,
          "RUNS FIT NO ROTOR: CLEAR AND TAKE THEM AGAIN" },
        { NB_TWO_RUNS, VIBE_SOLVE_BAD_INPUT, MBG_REDO,
          "NO RESULT: CLEAR AND TAKE THE RUNS AGAIN" },
        { NB_THREE_RUNS, VIBE_THREE_BELOW_TARGET, MBG_NOTHING,
          "DONE: BELOW TARGET, NOTHING TO ADD" },
        { NB_THREE_RUNS, VIBE_THREE_WEAK, MBG_REDO,
          "STRIP TOO LIGHT: TAKE A HEAVIER ONE, CLEAR AND START AGAIN" },
        { NB_THREE_RUNS, VIBE_THREE_INCONSISTENT, MBG_REDO,
          "RUNS DISAGREE: CLEAR AND TAKE THEM AGAIN" },
        { NB_THREE_RUNS, VIBE_THREE_BAD_INPUT, MBG_REDO,
          "NO RESULT: CLEAR AND TAKE THE RUNS AGAIN" },
    };
    for (size_t k = 0; k < sizeof k_case / sizeof k_case[0]; ++k) {
        nb_session_t t = runs(k_case[k].method);
        for (int i = 0; i < (int)nb_slots(k_case[k].method); ++i) {
            done(&t, i);
        }
        const mbg_step_t st = mbg_derive(&r, &t, true, k_case[k].status);
        CHECK_EQ(st.kind, k_case[k].kind);
        CHECK_EQ(st.key, st.kind == MBG_REDO ? MBAL_KEY_CLEAR : -1);
        CHECK_STR_EQ(text(&st, k_case[k].method, ROTOR_PROP), k_case[k].want);
    }
    /* Taken but unsolved: CLEAR. */
    const mbg_step_t st = mbg_derive(&r, &s, false, 0u);
    CHECK_EQ(st.kind, MBG_REDO);
    CHECK_EQ(st.why, MBG_UNSOLVED);
    CHECK_EQ(st.key, MBAL_KEY_CLEAR);
    /* A correction between two blades on a propeller. */
    const mbg_step_t ok = mbg_derive(&r, &s, true, VIBE_SOLVE_OK);
    const vibe_solution_t sol = { .status = VIBE_SOLVE_OK, .mass = 0.35f,
                                  .deg = 265.0f };
    char out[128];
    mbg_fmt_t f = { .method = NB_TWO_RUNS, .rotor = ROTOR_PROP, .blades = 2,
                    .trial_g = 0.5f, .sol = &sol };
    CHECK_STR_EQ(mbg_text(&ok, &f, out, sizeof out),
                 "DONE: REMOVE THE TRIAL, ADD 0.35g BETWEEN 2 AND 1");
    f.blades = 3;
    CHECK_STR_EQ(mbg_text(&ok, &f, out, sizeof out),
                 "DONE: REMOVE THE TRIAL, ADD 0.35g BETWEEN 3 AND 1");
    /* 12 blades, 30° apart: 265° lies between blades 9 and 10. */
    f.blades = 12;
    CHECK_STR_EQ(mbg_text(&ok, &f, out, sizeof out),
                 "DONE: REMOVE THE TRIAL, ADD 0.35g BETWEEN 9 AND 10");
}

TEST_CASE(an_edf_puts_the_trial_on_the_hub)
{
    ui_text_set_language(UI_LANG_EN);
    const nb_reading_t r = turning();
    nb_session_t s = runs(NB_FOUR_RUNS);
    done(&s, 0);
    mbg_step_t st = step(&r, &s);
    CHECK_STR_EQ(text(&st, NB_FOUR_RUNS, ROTOR_EDF),
                 "3 STOP, TAPE 0.50g ON HUB AT BLADE 1, SAME THROTTLE, "
                 "PRESS TRIAL 0°");
    done(&s, 1);
    st = step(&r, &s);
    CHECK_STR_EQ(text(&st, NB_FOUR_RUNS, ROTOR_EDF),
                 "4 STOP, HUB MASS TO 120° FROM BLADE 1, SAME THROTTLE, "
                 "PRESS TRIAL 120°");
    done(&s, 2);
    done(&s, 3);
    st = mbg_derive(&r, &s, true, VIBE_SOLVE_OK);
    const vibe_solution_t sol = { .status = VIBE_SOLVE_OK, .mass = 0.35f,
                                  .deg = 265.0f };
    char out[128];
    const mbg_fmt_t f = { .method = NB_FOUR_RUNS, .rotor = ROTOR_EDF,
                          .blades = 5, .trial_g = 0.5f, .sol = &sol };
    CHECK_STR_EQ(mbg_text(&st, &f, out, sizeof out),
                 "DONE: REMOVE THE TRIAL, ADD 0.35g ON THE HUB AT 265°");
    /* A NULL step or rest writes nothing. */
    CHECK_STR_EQ(mbg_text(NULL, &f, out, sizeof out), "");
    CHECK_STR_EQ(mbg_text(&st, NULL, out, sizeof out), "");
}

TEST_CASE(each_kind_reads_in_german)
{
    ui_text_set_language(UI_LANG_DE);
    nb_reading_t r = turning();
    nb_session_t s = runs(NB_TWO_RUNS);
    mbg_step_t st = step(&r, &s);
    CHECK_STR_EQ(text(&st, NB_TWO_RUNS, ROTOR_PROP),
                 "2 GAS RUHIG HALTEN, REFERENZ DRÜCKEN");
    done(&s, 0);
    st = step(&r, &s);
    CHECK_STR_EQ(text(&st, NB_TWO_RUNS, ROTOR_PROP),
                 "3 STOP, 0.50g AUF BLATT 1 KLEBEN, GLEICHES GAS, TEST 0° "
                 "DRÜCKEN");
    s.cap[1].state = NB_CAP_FAILED;
    s.cap[1].fail = NB_FAIL_RPM_BASE;
    st = step(&r, &s);
    CHECK_STR_EQ(text(&st, NB_TWO_RUNS, ROTOR_PROP),
                 "ANDERE DREHZAHL: GAS WIE BEI REFERENZ, TEST 0° NOCHMAL "
                 "DRÜCKEN");
    s.cap[1].fail = NB_FAIL_STALE;
    st = step(&r, &s);
    CHECK_STR_EQ(text(&st, NB_TWO_RUNS, ROTOR_PROP),
                 "KEIN BERICHT: MODUL IN REICHWEITE HALTEN, TEST 0° NOCHMAL "
                 "DRÜCKEN");
    r.live = NB_LIVE_SIMULATED;
    st = step(&r, &s);
    CHECK_STR_EQ(text(&st, NB_TWO_RUNS, ROTOR_PROP),
                 "KEIN AUSWUCHTMODUL: AUSWUCHTMODUL DRÜCKEN, EINSCHALTEN, "
                 "SUCHEN, BINDEN");
    ui_text_set_language(UI_LANG_EN);
}

/* The limit of the first run's throttle: each run after it names it in both
 * languages, in the 75 cells of the pane, and a trial refused for its rpm
 * says whether the throttle or the pack is short. */
TEST_CASE(with_the_limit_in_force_a_trial_goes_up_to_it)
{
    static const struct {
        uint8_t     method;
        int         rotor;
        int         slot;
        const char *en;
        const char *de;
    } k[] = {
        { NB_TWO_RUNS, ROTOR_PROP, 1,
          "3 STOP, TAPE 20.00g ON BLADE 1, THROTTLE TO LIMIT, PRESS TRIAL 0°",
          "3 STOP, 20.00g AUF BLATT 1 KLEBEN, GAS BIS GRENZE, TEST 0° "
          "DRÜCKEN" },
        { NB_TWO_RUNS, ROTOR_EDF, 1,
          "3 STOP, TAPE 20.00g ON HUB AT BLADE 1, THROTTLE TO LIMIT, PRESS "
          "TRIAL 0°",
          "3 STOP, 20.00g AUF DIE NABE BEI BLATT 1, GAS BIS GRENZE, TEST 0° "
          "DRÜCKEN" },
        { NB_FOUR_RUNS, ROTOR_PROP, 3,
          "5 STOP, MASS TO 240° FROM BLADE 1, THROTTLE TO LIMIT, PRESS "
          "TRIAL 240°",
          "5 STOP, MASSE AUF 240° AB BLATT 1, GAS BIS GRENZE, TEST 240° "
          "DRÜCKEN" },
        { NB_FOUR_RUNS, ROTOR_EDF, 3,
          "5 STOP, HUB MASS TO 240° FROM BLADE 1, THROTTLE TO LIMIT, PRESS "
          "TRIAL 240°",
          "5 STOP, NABENMASSE AUF 240° AB BLATT 1, GAS BIS GRENZE, TEST "
          "240° DRÜCKEN" },
        { NB_THREE_RUNS, ROTOR_PROP, 1,
          "3 STOP, STRIP ON EITHER BLADE (= A), THROTTLE TO LIMIT, PRESS "
          "STRIP ON A",
          "3 STOP, STREIFEN AUF EIN BLATT (= A), GAS BIS GRENZE, STREIFEN A "
          "DRÜCKEN" },
        { NB_THREE_RUNS, ROTOR_PROP, 2,
          "4 STOP, SAME STRIP TO BLADE B, THROTTLE TO LIMIT, PRESS STRIP ON "
          "B",
          "4 STOP, STREIFEN AUF BLATT B, GAS BIS GRENZE, STREIFEN B "
          "DRÜCKEN" },
    };
    const nb_reading_t r = turning();
    char out[128];
    for (size_t i = 0; i < sizeof k / sizeof k[0]; ++i) {
        nb_session_t s = runs(k[i].method);
        for (int j = 0; j < k[i].slot; ++j) {
            done(&s, j);
        }
        const mbg_step_t st = step(&r, &s);
        const mbg_fmt_t f = { .method = k[i].method, .rotor = k[i].rotor,
                              .blades = 2, .trial_g = 20.0f, .limit = true };
        ui_text_set_language(UI_LANG_EN);
        CHECK_STR_EQ(mbg_text(&st, &f, out, sizeof out), k[i].en);
        CHECK(gfx_text_width(&gfx_font_8x16, out, 1) <= 600);
        ui_text_set_language(UI_LANG_DE);
        CHECK_STR_EQ(mbg_text(&st, &f, out, sizeof out), k[i].de);
        CHECK(gfx_text_width(&gfx_font_8x16, out, 1) <= 600);
    }
    /* The first run is the one that sets it. */
    nb_session_t s = runs(NB_FOUR_RUNS);
    mbg_step_t st = step(&r, &s);
    mbg_fmt_t f = { .method = NB_FOUR_RUNS, .blades = 2, .trial_g = 0.5f,
                    .limit = true };
    ui_text_set_language(UI_LANG_EN);
    CHECK_STR_EQ(mbg_text(&st, &f, out, sizeof out),
                 "2 HOLD THE THROTTLE STEADY, PRESS BASELINE");
    done(&s, 0);
    s.cap[1].state = NB_CAP_DONE;
    s.cap[2].state = NB_CAP_DONE;
    s.cap[3].state = NB_CAP_FAILED;
    s.cap[3].fail = NB_FAIL_RPM_BASE;
    st = step(&r, &s);
    f.rpm = MBG_RPM_OVER;
    CHECK_STR_EQ(mbg_text(&st, &f, out, sizeof out),
                 "RPM OVER BASELINE: LESS THROTTLE, PRESS TRIAL 240° AGAIN");
    f.rpm = MBG_RPM_SHORT;
    CHECK_STR_EQ(mbg_text(&st, &f, out, sizeof out),
                 "NOT THE RPM OF BASELINE: THROTTLE TO LIMIT, PRESS TRIAL "
                 "240° AGAIN");
    f.rpm = MBG_RPM_PACK;
    CHECK_STR_EQ(mbg_text(&st, &f, out, sizeof out),
                 "RPM UNDER BASELINE: FULL PACK OR LIMIT OFF IN OPTIONS, "
                 "PRESS TRIAL 240°");
    CHECK(gfx_text_width(&gfx_font_8x16, out, 1) <= 600);
    ui_text_set_language(UI_LANG_DE);
    CHECK_STR_EQ(mbg_text(&st, &f, out, sizeof out),
                 "WENIGER RPM ALS BEI REFERENZ: AKKU LADEN ODER GRENZE AUS, "
                 "TEST 240° DRÜCKEN");
    CHECK(gfx_text_width(&gfx_font_8x16, out, 1) <= 600);
    f.rpm = MBG_RPM_SHORT;
    CHECK_STR_EQ(mbg_text(&st, &f, out, sizeof out),
                 "ANDERE DREHZAHL ALS BEI REFERENZ: GAS BIS GRENZE, TEST "
                 "240° DRÜCKEN");
    f.rpm = MBG_RPM_OVER;
    CHECK_STR_EQ(mbg_text(&st, &f, out, sizeof out),
                 "MEHR RPM ALS BEI REFERENZ: WENIGER GAS, TEST 240° NOCHMAL "
                 "DRÜCKEN");
    CHECK(gfx_text_width(&gfx_font_8x16, out, 1) <= 600);
    ui_text_set_language(UI_LANG_EN);
}

int main(void)
{
    RUN(with_the_limit_in_force_a_trial_goes_up_to_it);
    RUN(no_node_names_how_to_bind);
    RUN(nothing_taken_and_no_revolution_is_step_1);
    RUN(a_turning_rotor_asks_for_the_baseline);
    RUN(two_runs_step_through_baseline_and_trial);
    RUN(four_runs_step_through_three_trials);
    RUN(three_runs_step_through_bare_and_both_strips);
    RUN(a_run_averaging_asks_to_hold_the_throttle);
    RUN(a_stale_report_asks_for_the_node);
    RUN(every_abort_reason_asks_to_press_its_key_again);
    RUN(no_index_on_two_runs_points_at_four_runs);
    RUN(a_method_switch_moves_the_step);
    RUN(every_solver_status_ends_the_line);
    RUN(an_edf_puts_the_trial_on_the_hub);
    RUN(each_kind_reads_in_german);
    return test_summary("mbal_guide");
}
