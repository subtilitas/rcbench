/**
 * @file
 * @brief What of the bench is lost between a run's hold and its pulse, and
 *        under CENTER's row: the link to the IOmcu, a fault on the band, the
 *        servo node; for servo_run.c.
 *
 * What stood before the hold is no loss: a panel without its IOmcu starts a
 * run on a servo node port.
 *
 * SPDX-License-Identifier: MIT
 */
#include "off_press.h"
#include "plane_screen.h"
#include "srvn_screen.h"
#include "srvn_test_run.h"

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
    uint32_t links;  /**< the link's losses counted */
    uint32_t rises;  /**< the new faults counted */
} stood_t;

/** @brief The counts of the last frame (servo_screen_set_lost()). */
static struct {
    uint32_t links; /**< the link's losses */
    uint32_t rises; /**< the new faults */
} counts;           /**< the one instance */

void servo_screen_set_lost(uint32_t links, uint32_t faults)
{
    counts.links = links;
    counts.rises = faults;
}

/** @brief At the hold of servo_run.c's run. */
static stood_t at;
/** @brief The hold on SERVO NODE > TEST's own START. */
static struct {
    stood_t at; /**< the bench then */
    bool    on; /**< its start is under way */
} tab; /**< the one instance */

/** @brief The bench as it stands now.
 *  @return its outputs and sources as a stood_t */
static stood_t stands(void)
{
    return (stood_t){ .up = svs_told()->link_up,
                      .faults = ui_router_status()->faults,
                      .links = counts.links, .rises = counts.rises };
}

/** @brief What went since a hold; each loss counts once.
 *  @param was the bench then; receives what is left of it
 *  @param node the servo node, its stream and its IOmcu count too
 *  @return SERVO_RUN_C_LINK, _NODE_STOP, _NODE_ERROR, _NODE_LOST or _FAULT;
 *          SERVO_RUN_C_NONE */
static servo_run_code_t went(stood_t *was, bool node)
{
    const stood_t now = stands();
    /* The states as well: the band's faults are a frame's own. */
    const bool link = (was->up && !now.up) || now.links != was->links;
    const bool fault = (now.faults & (uint16_t)~was->faults) != 0u
                       || now.rises != was->rises;
    const uint16_t stood = was->faults & now.faults;
    *was = now;
    was->faults = stood;
    const servo_run_code_t halt = node ? srn_halt() : SERVO_RUN_C_NONE;
    return link                      ? SERVO_RUN_C_LINK
           : halt != SERVO_RUN_C_NONE ? halt
           : node && !srn_streams() ? SERVO_RUN_C_NODE_LOST
           : fault                   ? SERVO_RUN_C_FAULT : SERVO_RUN_C_NONE;
}

void svs_watch_hold(void)
{
    at = stands();
    srn_halt_hold();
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

/** @brief The OFFs pressed (off_press.h) with no run under way. */
static uint32_t offs;

servo_run_code_t svs_watch_off(bool waits)
{
    const bool test = snt_running(srvn_screen_test_run());
    const bool runs = waits || test || servo_screen_start_under_way();
    if (!runs && !plane_screen_batch_driven()) {
        offs = off_press_count();
        return SERVO_RUN_C_NONE;
    }
    /* Between two runs of a batch the count stands: the next one ends. */
    if (!runs || off_press_count() == offs) {
        return SERVO_RUN_C_NONE;
    }
    offs = off_press_count();
    if (test) {
        srvn_screen_test_end(SNT_END_USER);
    }
    return SERVO_RUN_C_SUPPLY_OFF;
}

bool svs_watch_silent(void)
{
    const svs_told_t *told = svs_told();
    /* A window may be stamped after this frame. */
    return told->source == SERVO_SOURCE_INA3221
           && (!told->have_win || (int32_t)(test_now() - told->win.taken_ms)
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
           : code == SERVO_RUN_C_SUPPLY_OFF ? SERVO_TEST_AB_SUPPLY_OFF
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
