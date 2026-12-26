/**
 * @file ready_judge.h
 * @brief The READY card shown against the START beside it: START takes a
 *        press if and only if no row is red and the first line has no cross.
 *        servo_bench_rig.h and servo_rauto_kst_rig.h look at it after each
 *        wait of 100ms or more, so each suite on them holds it for its own benches too.
 *
 * Used by:
 * - servo_bench_rig.h
 * - servo_rauto_kst_rig.h
 * - test_hitec_connect_grey.c
 * - test_kst_connect_grey.c
 * - test_prog_node.c
 * - test_servo_ready_line.c
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <string.h>

#include "../../shared/ui/servo_ready_int.h"
#include "greatest.h"
#include "servo_screen.h"
#include "ui_text.h"

/** @brief How many rows of the card shown are red.  @return the count */
static inline unsigned ready_reds(void)
{
    unsigned n = 0u;
    for (int i = 0; i < ready_count(); ++i) {
        rdy_row_t r;
        n += (ready_row(i, &r) && r.st == (uint8_t)RDY_BAD) ? 1u : 0u;
    }
    return n;
}

/**
 * @brief The card against its START: a refusal has a red row or, for RUDDER
 *        AUTO's targets, the first line's own cross; no refusal has neither;
 *        READY stands over no refusal, and the first line counts the reasons.
 */
static inline void ready_judge(void)
{
    ready_head_t h;
    char line[64];
    ready_head(&h);
    if (ready_count() == 0 || h.say == (uint8_t)READY_SAY_RUNNING) {
        return;                     /* the button stops, or is not there */
    }
    if (drive_shown() && h.say == (uint8_t)READY_SAY_ARMED) {
        return;                     /* DISARM is always taken */
    }
    const bool takes = ready_start_why() == NULL;
    const unsigned reds = ready_reds();
    /* RUDDER AUTO's targets inside the tolerance are the one reason of no
     * row. */
    const bool loose = servo_screen_fn() == SERVO_FN_RAUTO
                       && h.missing == reds + 1u
                       && (reds != 0u || ready_start_why() == TR(RA_GOALS_TOL));
    (void)ready_head_text(&h, line, sizeof(line));
    if (takes != (h.say != (uint8_t)READY_SAY_MISSING)
        || (takes && reds != 0u) || (h.missing != reds && !loose)
        || (!takes && strcmp(line, TR(RDY_TITLE)) == 0)) {
        T_FAIL("fn %d: START %s, %u red, the line \"%s\"",
               (int)servo_screen_fn(), takes ? "takes" : ready_start_why(),
               reds, line);
    }
}
