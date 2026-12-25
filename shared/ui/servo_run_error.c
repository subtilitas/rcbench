/**
 * @file servo_run_error.c
 * @brief The error that ended a servo run, by its site, in the place of the
 *        STOP, the SAFE or the supply's OFF that it came to the run as.
 *
 * An error of the bench switches every output off (error_sites.h), and what a
 * run sees of it is one of those.  The panel keeps the first STOP or error
 * since the run took the bench (log_event_run_t) and says on
 * servo_screen_error_from()'s call which it was.  Asked at the run's end,
 * before the report and the CSV's last row name the reason.  A supply found
 * changed and a bench that did not switch are the error's too.  A run that
 * names a cause of its own, a supply that tripped, keeps its words.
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

/** @brief servo_screen_error_from()'s, or NULL. */
static log_event_t (*s_from)(void);

void servo_screen_error_from(log_event_t (*from)(void))
{
    s_from = from;
}

/** @brief The error behind a run's end.  @return its reason;
 *         SERVO_TEST_AB_NONE where a STOP came first, or neither */
static servo_test_abort_t found(void)
{
    const log_event_t e = s_from != NULL ? s_from()
                                         : (log_event_t){ 0u, 0u };
    if (e.kind != (uint8_t)LOG_EVT_ERROR) {
        return SERVO_TEST_AB_NONE;
    }
    return (servo_test_abort_t)((int)SERVO_TEST_AB_ERROR
                                + (e.site < (uint8_t)LOG_SITE_COUNT ? e.site
                                                                    : 0));
}

/** @brief What a run saw an error as.  @param why its reason
 *         @return the error's; @p why where it names a cause of its own */
static servo_test_abort_t named(servo_test_abort_t why)
{
    if (why != SERVO_TEST_AB_STOP && why != SERVO_TEST_AB_DISARMED
        && why != SERVO_TEST_AB_LINK && why != SERVO_TEST_AB_SUPPLY_OFF) {
        return why;
    }
    const servo_test_abort_t e = found();
    return e != SERVO_TEST_AB_NONE ? e : why;
}

void svs_error_test(void)
{
    s.test.why = named(s.test.why);
}

void svs_error_limit(void)
{
    servo_limrun_t *r = &s.lim;
    if (r->why == SERVO_LIMRUN_WHY_TEST) {
        r->test_why = named(r->test_why);
    } else if ((r->why == SERVO_LIMRUN_WHY_SUPPLY_CHANGED
                || r->why == SERVO_LIMRUN_WHY_BENCH)
               && found() != SERVO_TEST_AB_NONE) {
        r->why = SERVO_LIMRUN_WHY_TEST;
        r->test_why = found();
    }
}

void svs_error_rauto(void)
{
    servo_rauto_t *r = &s.ra.run;
    if (r->why == SERVO_RAUTO_WHY_TEST) {
        r->test_why = named(r->test_why);
    } else if ((r->why == SERVO_RAUTO_WHY_SUPPLY
                || r->why == SERVO_RAUTO_WHY_BENCH)
               && found() != SERVO_TEST_AB_NONE) {
        r->why = SERVO_RAUTO_WHY_TEST;
        r->test_why = found();
    }
}
