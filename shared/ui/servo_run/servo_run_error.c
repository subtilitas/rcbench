/**
 * @file
 * @brief The error that ended a servo run, by its site, in the place of the
 *        STOP, the SAFE or the supply's OFF that it came to the run as.
 *
 * An error of the bench switches every output off (error_sites.h), and what a
 * run sees of it is one of those.  The panel keeps the first STOP or error
 * since the run took the bench (log_event_run_t) and says on
 * servo_screen_error_from()'s call which it was.  Asked at the run's end,
 * before the report and the CSV's last row name the reason.  A supply found
 * changed, a bench that did not switch and a session of the programmer that
 * failed are the error's too.  A run that names a cause of its own, a supply
 * that tripped, keeps its words.  The engine keeps its reason, and with it
 * the result its number: the error is named beside it.
 *
 * SPDX-License-Identifier: MIT
 */
#include "log_event.h"
#include "servo_limrun.h"

/* Last: its layout macros have short names (W, H, PAD), which no header
 * included after it may meet. */
#include "servo_screen_core_int.h"
#include "servo_run_int.h"

_Static_assert((int)SERVO_TEST_AB_ERROR + (int)LOG_SITE_COUNT
                   == (int)SERVO_TEST_AB_COUNT,
               "a reason an error's site, in log_site_t's order");
_Static_assert((int)SERVO_TEST_AB_E_LIMIT
                       == (int)SERVO_TEST_AB_ERROR + (int)LOG_SITE_LIMIT
                   && (int)SERVO_TEST_AB_E_RENDER
                          == (int)SERVO_TEST_AB_ERROR + (int)LOG_SITE_RENDER,
               "a reason an error's site, in log_site_t's order");

/** @brief servo_screen_error_from()'s two calls, each NULL until it is set. */
static struct {
    log_event_t (*from)(void); /**< the first STOP or error */
    void (*began)(void);       /**< note from here on       */
} hook; /**< the panel's side of an error's site */

void servo_screen_error_from(log_event_t (*from)(void), void (*began)(void))
{
    hook.from = from;
    hook.began = began;
}

void svs_error_begin(void)
{
    if (hook.began != NULL) {
        hook.began();
    }
}

/** @brief The error behind a run's end.  @return its reason;
 *         SERVO_TEST_AB_NONE where a STOP came first, or neither */
static servo_test_abort_t found(void)
{
    const log_event_t e = hook.from != NULL ? hook.from()
                                            : (log_event_t){ 0u, 0u };
    if (e.kind != (uint8_t)LOG_EVT_ERROR) {
        return SERVO_TEST_AB_NONE;
    }
    return (servo_test_abort_t)((int)SERVO_TEST_AB_ERROR
                                + (e.site < (uint8_t)LOG_SITE_COUNT ? e.site
                                                                    : 0));
}

/** @brief The error behind what a run saw.  @param why its reason
 *         @return the error's; NONE where @p why names a cause of its own */
static servo_test_abort_t behind(servo_test_abort_t why)
{
    return why == SERVO_TEST_AB_STOP || why == SERVO_TEST_AB_DISARMED
                   || why == SERVO_TEST_AB_LINK
                   || why == SERVO_TEST_AB_SUPPLY_OFF
               ? found() : SERVO_TEST_AB_NONE;
}

servo_test_abort_t svs_error_test(servo_test_abort_t why)
{
    return behind(why);
}

void svs_error_limit(void)
{
    servo_limrun_t *r = &s.lim;
    switch (r->why) {
    case SERVO_LIMRUN_WHY_TEST:
        r->error = behind(r->test_why);
        break;
    case SERVO_LIMRUN_WHY_SUPPLY_CHANGED:
    case SERVO_LIMRUN_WHY_BENCH:
    case SERVO_LIMRUN_WHY_PROG:
    case SERVO_LIMRUN_WHY_WRITE:
    case SERVO_LIMRUN_WHY_NOT_KST:
    case SERVO_LIMRUN_WHY_NOT_HITEC:
        r->error = found();
        break;
    default:
        r->error = SERVO_TEST_AB_NONE;
        break;
    }
}

void svs_error_rauto(void)
{
    servo_rauto_t *r = &s.ra.run;
    switch (r->why) {
    case SERVO_RAUTO_WHY_TEST:
        r->error = behind(r->test_why);
        break;
    case SERVO_RAUTO_WHY_SUPPLY:
    case SERVO_RAUTO_WHY_BENCH:
    case SERVO_RAUTO_WHY_PROG:
    case SERVO_RAUTO_WHY_WRITE:
    case SERVO_RAUTO_WHY_NO_SERVO:
        r->error = found();
        break;
    default:
        r->error = SERVO_TEST_AB_NONE;
        break;
    }
}

const char *svs_error_cause(void)
{
    const servo_test_abort_t why = svs_seq_stop_why();
    const servo_test_abort_t e = behind(why);
    svs_seq_stop_at_site(e != SERVO_TEST_AB_NONE);
    if (e != SERVO_TEST_AB_NONE) {
        return ui_servo_str(servo_test_abort_str(e));
    }
    const bool named = why == SERVO_TEST_AB_LINK
                       || why == SERVO_TEST_AB_FAULT
                       || why == SERVO_TEST_AB_SNODE_STOP
                       || why == SERVO_TEST_AB_SNODE_ERROR
                       || why == SERVO_TEST_AB_SNODE_LOST
                       || why == SERVO_TEST_AB_WIN_STALE;
    return named ? ui_servo_str(servo_test_abort_str(why)) : "STOP";
}

bool svs_error_start(void)
{
    return svs_seq_failure() != NULL && svs_seq_stopped_at_site()
           && servo_seq_why(svs_seq()) == SERVO_SEQ_WHY_STOP;
}
