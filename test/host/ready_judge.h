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
#include "prog5v_box.h"
#include "servo_screen.h"
#include "supply_screen.h"
#include "ui_text.h"

/* servo_run_int.h's; its other names meet the suites' own. */
bool svs_pd_output_on(void);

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

/** @brief The first line as the card draws it.  @param h receives it */
static inline void ready_head_now(ready_head_t *h)
{
    rdy_row_t row[READY_ROWS_MAX];
    const int n = ready_rows(row);
    ready_head(row, n, h);
}

/** @brief Whether the bench's output row @p r stands for is on, by what
 *         switches it and not by the row; a node's rail is
 *         test_servo_node_tags.c's.  @param r the row  @return true then */
static inline bool ready_out_on(const rdy_row_t *r)
{
    if (strcmp(r->label, "PD MINI") == 0) {
        return prog_ready_shown() ? supply_screen_output_on()
                                  : svs_pd_output_on();
    }
    if (strcmp(r->label, "PROG 5V") == 0) {
        return prog5v_box_on();
    }
    return false;
}

/** @brief What is on reads ON: each row whose output is on says so in its
 *         value, behind a bolt or a cross. */
static inline void ready_on_judge(void)
{
    rdy_row_t row[READY_ROWS_MAX];
    const int n = ready_rows(row);
    for (int i = 0; i < n; ++i) {
        const rdy_row_t *r = &row[i];
        if (ready_out_on(r)
            && (strstr(r->value, ui_on_off(1)) == NULL || !r->on
                || (r->st != (uint8_t)RDY_LIVE
                    && r->st != (uint8_t)RDY_BAD))) {
            T_FAIL("fn %d: %s is on and reads \"%s\", state %u",
                   (int)servo_screen_fn(), r->label, r->value,
                   (unsigned)r->st);
        }
    }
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
    ready_on_judge();
    ready_head_now(&h);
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
