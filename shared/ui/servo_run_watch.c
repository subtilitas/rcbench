/**
 * @file servo_run_watch.c
 * @brief What of the bench is lost between a run's hold and its pulse, and
 *        under CENTER's row: the link to the IOmcu, a fault on the band, the
 *        servo node; for servo_run.c.
 *
 * What stood before the hold is no loss: a panel without its IOmcu starts a
 * run on a servo node port.
 *
 * SPDX-License-Identifier: MIT
 */
#include "srvn_screen.h"
#include "srvn_test.h"

/* Last: its layout macros have short names (W, H, PAD), which no header
 * included after it may meet. */
#include "servo_screen_core_int.h"
#include "servo_run_int.h"

/** @brief Between two ports: the meter's last window is at most this old,
 *         ms.  It sends one every SENSE_LINK_WINDOW_MS. */
#define ROW_WIN_MS 120u

/** @brief The bench as it stood at a hold, less what went since. */
typedef struct {
    bool     up;     /**< the link to the IOmcu */
    uint16_t faults; /**< link_fault_t bits */
} stood_t;

/** @brief At the hold of servo_run.c's run. */
static stood_t at;
/** @brief The hold on SERVO NODE > TEST's own START. */
static struct {
    stood_t at; /**< the bench then */
    bool    on; /**< its start is under way */
} tab; /**< the one instance */

/** @brief The bench as it stands now.
 *  @return it */
static stood_t stands(void)
{
    return (stood_t){ .up = s.link_up,
                      .faults = ui_router_status()->faults };
}

/** @brief What went since a hold; each loss counts once.
 *  @param was the bench then; receives what is left of it
 *  @param node the servo node, its stream and its IOmcu count too
 *  @return SERVO_RUN_C_LINK, _NODE_LOST or _FAULT; SERVO_RUN_C_NONE */
static servo_run_code_t went(stood_t *was, bool node)
{
    const stood_t now = stands();
    const bool link = was->up && !now.up;
    const bool fault = (now.faults & (uint16_t)~was->faults) != 0u;
    was->up = now.up;
    was->faults &= now.faults;
    return link                      ? SERVO_RUN_C_LINK
           : node && !srn_streams() ? SERVO_RUN_C_NODE_LOST
           : fault                   ? SERVO_RUN_C_FAULT : SERVO_RUN_C_NONE;
}

void svs_watch_hold(void)
{
    at = stands();
}

servo_run_code_t svs_watch_code(bool node)
{
    return went(&at, node);
}

void svs_watch_tab_hold(void)
{
    tab.at = stands();
    tab.on = true;
}

void svs_watch_tab(void)
{
    tab.on = tab.on && svs_watch_test_starts();
    /* The node itself is the run's own watch. */
    const servo_run_code_t lost =
        tab.on ? went(&tab.at, false) : SERVO_RUN_C_NONE;
    if (lost != SERVO_RUN_C_NONE) {
        tab.on = false;
        srvn_screen_test_end(svs_watch_test_end(lost));
    }
}

bool svs_watch_silent(void)
{
    /* A window may be stamped after this frame. */
    return s.source == SERVO_SOURCE_INA3221
           && (!s.have_win || (int32_t)(test_now() - s.win.taken_ms)
                                  > (int32_t)ROW_WIN_MS);
}

bool svs_watch_test_starts(void)
{
    const snt_t *t = srvn_screen_test_run();
    return snt_running(t) && t->st <= (uint8_t)SNT_POWER;
}

servo_test_abort_t svs_watch_abort(servo_run_code_t code)
{
    return code == SERVO_RUN_C_LINK        ? SERVO_TEST_AB_LINK
           : code == SERVO_RUN_C_NODE_LOST ? SERVO_TEST_AB_SNODE_LOST
           : code == SERVO_RUN_C_FAULT     ? SERVO_TEST_AB_FAULT
                                           : SERVO_TEST_AB_WIN_STALE;
}

snt_end_t svs_watch_test_end(servo_run_code_t code)
{
    return code == SERVO_RUN_C_LINK    ? SNT_END_IOMCU
           : code == SERVO_RUN_C_FAULT ? SNT_END_FAULT : SNT_END_LINK;
}
