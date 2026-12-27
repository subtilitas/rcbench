/**
 * @file
 * @brief The READY card's first line: what is missing, what goes on, or
 *        READY; see servo_ready_int.h.
 *
 * One judge: ready_start_why() gives the reason the function's START itself
 * refuses a press for -- ARM + START's gate (svs_gate_hold()), ARM's rows
 * (drive_hold_blocked()), KST's and HITEC's CONNECT (prog_session_t) -- and
 * the line says READY only where it gives none and no row is red.  A reason
 * that belongs to no row, RUDDER AUTO's targets inside the tolerance, counts
 * as one more and is named by the control that mends it.
 *
 * SPDX-License-Identifier: MIT
 */

#include <stdio.h>
#include <string.h>

#include "prog_choice.h"
#include "servo_node_target.h"
#include "ui_text.h"

/* Last: its layout macros have short names (W, H, PAD), which no header
 * included after it may meet. */
#include "servo_screen_core_int.h"
#include "servo_run_int.h"

/** @brief The run the function shown starts.  @return its kind;
 *         SERVO_RUN_KINDS for a function without one */
static servo_run_kind_t kind_now(void)
{
    switch ((servo_fn_t)s.fn) {
    case SERVO_FN_RAUTO:  return SERVO_RUN_RAUTO;
    case SERVO_FN_TEST:   return SERVO_RUN_TEST;
    case SERVO_FN_LIMRUN: return SERVO_RUN_LIMIT;
    default:              return SERVO_RUN_KINDS;
    }
}

/** @brief Whether what the function's START begins is under way.
 *  @return true when what the function's START begins is under way */
static bool goes_on(void)
{
    if (prog_ready_shown()) {
        return prog_ready_busy();
    }
    return drive_shown() ? svs_seq_busy() : ready_hold_stops();
}

/** @brief Whether LIVE, SWEEP or RUDDER is ARMED or asks it: the button
 *         reads DISARM then and starts nothing.
 *  @return true when LIVE, SWEEP or RUDDER is ARMED or asks it */
static bool drive_armed(void)
{
    return drive_shown() && (s.gate.armed || s.gate.arm_asked);
}

const char *ready_start_why(void)
{
    if (goes_on() || drive_armed()) {
        return NULL;
    }
    if (drive_shown()) {
        return drive_hold_blocked(NULL);
    }
    if (prog_ready_shown()) {
        return prog_ready_why();
    }
    const servo_run_kind_t kind = kind_now();
    return kind == SERVO_RUN_KINDS ? NULL : svs_gate_hold(kind, NULL);
}

bool ready_port_fix(const char *why)
{
    /* The list opens but while a programmer holds the port, and another
     * port ends no report and switches no pulse. */
    return !prog_choice_locked()
           && why != ui_servo_str(SERVO_STR_START_BUSY)
           && why != TR(OUT_PORT_HELD) && why != TR(SV_LIM_PWM_SAFE)
           && why != TR(SV_LIM_PWM_OFF) && why != TR(SV_LIM_PWM_OFF_ARMED);
}

/**
 * @brief The line's name for a reason of no row.
 * @param why the reason
 * @param h receives the name and whether a tap on it mends it
 */
static void name_loose(const char *why, ready_head_t *h)
{
    h->tap = why == TR(RA_GOALS_TOL);
    if (h->tap) {
        snprintf(h->name, sizeof(h->name), "%s", TR(RDY_TOLERANCE));
    } else {
        (void)ready_tag(why, h->name, sizeof(h->name));
    }
}

void ready_head(const rdy_row_t *row, int n, ready_head_t *h)
{
    memset(h, 0, sizeof(*h));
    if (goes_on()) {
        h->say = (uint8_t)READY_SAY_RUNNING;
        return;
    }
    if (drive_armed()) {
        h->say = (uint8_t)(s.gate.armed ? READY_SAY_ARMED
                                        : READY_SAY_RUNNING);
        return;
    }
    for (int i = 0; i < n; ++i) {
        const rdy_row_t *r = &row[i];
        if (r->st != (uint8_t)RDY_BAD) {
            continue;
        }
        /* The first red row, or the first a tap mends. */
        if (h->missing == 0u || (r->fix && !h->tap)) {
            snprintf(h->name, sizeof(h->name), "%s", r->label);
            h->tap = r->fix;
        }
        ++h->missing;
    }
    const servo_run_kind_t kind = kind_now();
    const char *loose = kind == SERVO_RUN_KINDS ? NULL : svs_gate_loose(kind);
    if (loose == NULL && h->missing == 0u) {
        /* READY stands over no refusal. */
        loose = drive_shown() ? servo_arm_refusal() : ready_start_why();
    }
    if (loose != NULL) {
        if (!h->tap) {
            ready_head_t l;
            memset(&l, 0, sizeof(l));
            name_loose(loose, &l);
            if (h->missing == 0u || l.tap) {
                memcpy(h->name, l.name, sizeof(h->name));
                h->tap = l.tap;
            }
        }
        ++h->missing;
    }
    h->say = (uint8_t)(h->missing > 0u ? READY_SAY_MISSING
                       : value_live()  ? READY_SAY_ARMED
                                       : READY_SAY_READY);
}

const char *ready_head_text(const ready_head_t *h, char *buf, size_t n)
{
    switch ((ready_say_t)h->say) {
    case READY_SAY_MISSING:
        if (h->missing == 1u) {
            snprintf(buf, n, h->tap ? TR(RDY_MISS_ONE_TAP) : TR(RDY_MISS_ONE),
                     h->name);
        } else {
            snprintf(buf, n, h->tap ? TR(RDY_MISS_TAP) : TR(RDY_MISS),
                     (unsigned)h->missing, h->name);
        }
        break;
    case READY_SAY_RUNNING:
        snprintf(buf, n, "%s", TR(RDY_RUNNING));
        break;
    case READY_SAY_ARMED:
        snprintf(buf, n, "ARMED");
        break;
    default:
        snprintf(buf, n, "%s", TR(RDY_TITLE));
        break;
    }
    return buf;
}
