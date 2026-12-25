/**
 * @file test_servo_run_log.c
 * @brief The panel's automatic log beside a servo run: the runs of
 *        servo_run.h on the rbmod carrier (servo_run_carrier_rig.h), with
 *        main.c's log_follow_runs() modelled a pass every 10ms by
 *        log_cadence_held() and log_cadence_wanted(), from what
 *        servo_screen_on_held() tells.
 *
 * The failure this is about: a file of the automatic log for every ARM of a
 * run, beside the file the run writes itself.
 *
 * SPDX-License-Identifier: MIT
 */
#include "servo_run_carrier_rig.h"

#include "log_cadence.h"
#include "log_event.h"

/** @brief The control task's side. */
static struct {
    bool held;              /**< servo_screen_on_held()'s word       */
    log_cadence_held_t h;   /**< log_cadence_held()'s                */
    log_run_kind_t kind;    /**< the run the log records             */
    unsigned files;         /**< runs of the log started             */
    log_run_kind_t bare;    /**< kind, were no run ever told of      */
    unsigned bare_files;    /**< files, were no run ever told of     */
    unsigned arms;          /**< switches to ARMED seen              */
    bool armed_was;         /**< ARMED at the pass before            */
} lg;

/** @brief servo_screen_on_held()'s callback. */
static void held_told(bool held)
{
    lg.held = held;
}

/** @brief One pass of the control task. */
static void pass(void)
{
    const bool held = log_cadence_held(&lg.h, lg.held, ra.armed,
                                       g_p5_page.drive, g_rig.ms);
    const log_run_kind_t want = log_cadence_wanted(
        !held, ra.armed, false, g_p5_page.drive, lg.kind);
    lg.arms += ra.armed && !lg.armed_was ? 1u : 0u;
    lg.armed_was = ra.armed;
    if (want != lg.kind) {
        lg.files += want != LOG_RUN_NONE ? 1u : 0u;
        lg.kind = want;
    }
    const log_run_kind_t bare = log_cadence_wanted(
        true, ra.armed, false, g_p5_page.drive, lg.bare);
    lg.bare_files += bare != lg.bare && bare != LOG_RUN_NONE ? 1u : 0u;
    lg.bare = bare;
}

/** @brief @p ms with a pass every 10ms.  The 5V stands for the supply's
 *         output, which the carrier's log does not follow: the harder case. */
static void lg_ms(uint32_t ms)
{
    for (uint32_t t = 0u; t < ms; t += 10u) {
        p5_ms(10u);
        pass();
    }
}

/** @brief @p kind in force and its hold completed, the log followed. */
static void held_start(servo_run_kind_t kind)
{
    if (kind == SERVO_RUN_CENTER) {
        servo_run_cfg_t c = cfg_of(kind);   /* reads no angle */
        memset(&c.angle, 0, sizeof(c.angle));
        caller_up();
        CHECK_EQ(servo_run_configure(&c), SERVO_RUN_CFG_OK);
        p5_ms(300u);
    } else {
        in_force(kind);
    }
    memset(&lg, 0, sizeof(lg));
    servo_screen_on_held(held_told);
    hl_press(false);
    lg_ms(2060u);
    hl_lift();
    CHECK_EQ(hl_got, SERVO_RUN_GO);
    CHECK(lg.held);                 /* from the steps on, before the ARM */
}

/** @brief The end of the case @p what: no file, SAFE, nobody holds it. */
static void none(const char *what, unsigned at)
{
    lg_ms(12000u);
    if (lg.files != 0u || lg.held || lg.h.st != 0u || ra.armed) {
        T_FAIL("%s at %u: %u files, held %d %u, armed %d", what, at, lg.files,
               lg.held, lg.h.st, ra.armed);
    }
    servo_run_release();
    lg_ms(1000u);
    CHECK_EQ(lg.files, 0u);
    servo_screen_on_held(NULL);
    p5_done();
}

/* RUDDER AUTO, LIMIT RUN and CENTER to their end: every ARM of the run's and
 * no file of the automatic log. */
TEST_CASE(no_arm_of_a_run_starts_the_automatic_log)
{
    static const servo_run_kind_t k_kind[] = { SERVO_RUN_RAUTO,
                                               SERVO_RUN_LIMIT,
                                               SERVO_RUN_CENTER };
    for (unsigned i = 0u; i < 3u; ++i) {
        held_start(k_kind[i]);
        for (int k = 0; k < 9000 && hl_state() != SERVO_RUN_ST_DONE; ++k) {
            lg_ms(100u);
        }
        CHECK_EQ(hl_state(), SERVO_RUN_ST_DONE);
        CHECK(lg.arms >= (k_kind[i] == SERVO_RUN_RAUTO ? 2u : 1u));
        CHECK(lg.bare_files > 0u);
        none("the end of kind", i);
    }
}

/* A STOP RUN and the panel's STOP, on a grid over the steps, the read session
 * and the drive after it: none starts one either. */
TEST_CASE(a_stopped_run_starts_none)
{
    for (int far = 0; far < 2; ++far) {
        for (unsigned at = 0u; at <= 9000u; at += 450u) {
            held_start(SERVO_RUN_RAUTO);
            lg_ms(at);
            if (far != 0) {
                p5_stop(true);
                lg_ms(300u);
                p5_stop(false);
            } else {
                (void)servo_run_stop();
            }
            none(far != 0 ? "STOP" : "STOP RUN", at);
        }
    }
}

/** @brief The first STOP or error since the run began, as the panel has it. */
static log_event_t g_event;

/** @brief servo_screen_error_from()'s. */
static log_event_t event_from(void)
{
    return g_event;
}

/** @brief Whether @p s ends in @p tail. */
static bool ends_in(const char *s, const char *tail)
{
    const size_t n = strlen(s), t = strlen(tail);
    return n >= t && strcmp(s + n - t, tail) == 0;
}

/* RUDDER AUTO and LIMIT RUN driving the servo, ended by an error of the bench
 * and by a pressed STOP, as the stop and as the bench gone SAFE: the report
 * and the CSV's last row name the error by its site, and STOP or SAFE for
 * the rest.  An error in the run before is not this one's. */
TEST_CASE(an_errors_site_is_in_the_report_and_in_the_csvs_last_row)
{
    static const struct {
        log_event_t e;
        bool far;               /* the bench SAFE, not a stop */
        const char *word;
    } k[] = {
        { { LOG_EVT_ERROR, LOG_SITE_LIMIT }, false, "ERROR LIMIT" },
        { { LOG_EVT_ERROR, LOG_SITE_DIAL }, true, "ERROR DIAL" },
        { { LOG_EVT_ERROR, LOG_SITE_NONE }, false, "ERROR" },
        { { LOG_EVT_STOP, LOG_SITE_NONE }, false, "STOP" },
        { { LOG_EVT_NONE, LOG_SITE_NONE }, false, "STOP" },
        { { LOG_EVT_NONE, LOG_SITE_NONE }, true, "disarmed" },
    };
    for (int kind = 0; kind < 2; ++kind) {
        for (unsigned i = 0u; i < sizeof(k) / sizeof(k[0]); ++i) {
            char want[96];
            g_event = (log_event_t){ 0u, 0u };
            servo_screen_error_from(event_from);
            held_start(kind == 0 ? SERVO_RUN_RAUTO : SERVO_RUN_LIMIT);
            lg_ms(30000u);
            CHECK_EQ(hl_state(), SERVO_RUN_ST_RUNNING);
            CHECK(ra.armed);
            g_event = k[i].e;
            if (k[i].far) {
                ra.armed = false;
            } else {
                p5_stop(true);
            }
            lg_ms(500u);
            p5_stop(false);
            lg_ms(12000u);
            const char *word = strcmp(k[i].word, "disarmed") == 0
                ? servo_test_abort_name(SERVO_TEST_AB_DISARMED) : k[i].word;
            snprintf(want, sizeof(want), "Result:         ABORTED - %s\n",
                     word);
            if (strstr(ra.report, want) == NULL) {
                T_FAIL("kind %d case %u: no %s in %.200s", kind, i, want,
                       ra.report);
            }
            snprintf(want, sizeof(want), SERVO_RUN_END_KEY "%s", word);
            if (!ends_in(ra.csv_last, want)) {
                T_FAIL("kind %d case %u: %s", kind, i, ra.csv_last);
            }
            servo_run_result_t r;
            CHECK(servo_run_result(&r));
            CHECK(r.code != SERVO_RUN_C_NONE);
            servo_run_release();
            lg_ms(1000u);
            servo_screen_error_from(NULL);
            servo_screen_on_held(NULL);
            p5_done();
        }
    }
}

/* ARM by hand on LIVE after a run: a SERVO log from the arm to SAFE. */
TEST_CASE(an_arm_by_hand_on_live_starts_it)
{
    held_start(SERVO_RUN_CENTER);
    for (int k = 0; k < 600 && hl_state() != SERVO_RUN_ST_DONE; ++k) {
        lg_ms(100u);
    }
    servo_run_release();
    lg_ms(3000u);
    CHECK_EQ(lg.files, 0u);
    p5_goto(SCREEN_SERVO_LIVE);
    lg_ms(500u);
    ev(SV_HOLD_X, SV_HOLD_Y, TOUCH_EVENT_DOWN, 1);
    lg_ms(4000u);                   /* ARM's hold and its steps */
    ev(SV_HOLD_X, SV_HOLD_Y, TOUCH_EVENT_UP, 1);
    CHECK(ra.armed);
    CHECK(!lg.held);
    CHECK_EQ(lg.kind, LOG_RUN_SERVO);
    CHECK_EQ(lg.files, 1u);
    ra.armed = false;
    lg_ms(200u);
    CHECK(lg.kind != LOG_RUN_SERVO);
    servo_screen_on_held(NULL);
    p5_done();
}

int main(void)
{
    RUN(no_arm_of_a_run_starts_the_automatic_log);
    RUN(a_stopped_run_starts_none);
    RUN(an_errors_site_is_in_the_report_and_in_the_csvs_last_row);
    RUN(an_arm_by_hand_on_live_starts_it);
    return test_summary("servo_run_log");
}
