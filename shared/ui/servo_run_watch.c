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

/** @brief The bench as it stood at the hold, less what went since. */
static struct {
    bool     up;     /**< the link to the IOmcu */
    uint16_t faults; /**< link_fault_t bits */
} at; /**< the one instance */

void svs_watch_hold(void)
{
    at.up = s.link_up;
    at.faults = ui_router_status()->faults;
    srn_halt_hold();
}

servo_run_code_t svs_watch_code(bool node)
{
    const uint16_t faults = ui_router_status()->faults;
    const bool link = at.up && !s.link_up;
    const bool fault = (faults & (uint16_t)~at.faults) != 0u;
    at.up = s.link_up;
    at.faults &= faults;
    const servo_run_code_t halt = node ? srn_halt() : SERVO_RUN_C_NONE;
    return link                      ? SERVO_RUN_C_LINK
           : halt != SERVO_RUN_C_NONE ? halt
           : node && !srn_streams() ? SERVO_RUN_C_NODE_LOST
           : fault                   ? SERVO_RUN_C_FAULT : SERVO_RUN_C_NONE;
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
           : code == SERVO_RUN_C_NODE_STOP ? SERVO_TEST_AB_SNODE_STOP
           : code == SERVO_RUN_C_NODE_ERROR ? SERVO_TEST_AB_SNODE_ERROR
                                           : SERVO_TEST_AB_WIN_STALE;
}

snt_end_t svs_watch_test_end(servo_run_code_t code)
{
    return code == SERVO_RUN_C_LINK    ? SNT_END_IOMCU
           : code == SERVO_RUN_C_FAULT ? SNT_END_FAULT
           : code == SERVO_RUN_C_NODE_STOP ? SNT_END_NSTOP
           : code == SERVO_RUN_C_NODE_ERROR ? SNT_END_NERR : SNT_END_LINK;
}
