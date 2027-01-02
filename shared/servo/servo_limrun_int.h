/**
 * @file
 * @brief What servo_limrun.c, servo_limrun_prog.c and servo_limrun_report.c
 *        share and nothing else reads: where a side stands, a side's span,
 *        whether RESTORE is offered, and the run's steps the sessions go
 *        on with.  The two predicates are inline here so that the report, in
 *        its own file, inlines them; the public servo_limrun_span() and
 *        servo_limrun_restore() wrap them.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include "servo_limrun.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

/** @brief Where a side stands. */
typedef enum {
    ST_NONE = 0,      /**< not bound in the first search: nothing to write */
    ST_OVERSET,       /**< the overset is to be written                    */
    ST_OVERSET_SEARCH,/**< written; the side's search follows              */
    ST_FINAL,         /**< the final value is to be written                */
    ST_DONE,          /**< the final value is written                      */
} limrun_stage_t;

/**
 * @brief The reason a run ends on when its first CONNECT reads no servo of the
 *        family (servo_limrun_family.c).
 * @param family servo_limrun_family_t.
 * @return SERVO_LIMRUN_WHY_NOT_HITEC for a Hitec family, else
 *         SERVO_LIMRUN_WHY_NOT_KST.
 */
servo_limrun_why_t limrun_not_servo(uint8_t family);

/**
 * @brief Whether a configuration's family is one a run takes: in the enum,
 *        and SERVO PULSES only for KST (servo_limrun_family.c).
 * @param cfg The configuration.
 * @return true when servo_limrun_start() may take it.
 */
bool limrun_family_ok(const servo_limrun_cfg_t *cfg);

/**
 * @brief Record the position the search under way just judged as the next
 *        row of LIMITnnn.CSV, or count it past SERVO_LIMRUN_ROWS_MAX
 *        (servo_limrun_rows.c).  Called once a judgment, right after
 *        servo_limit_step(), before the search's end starts the next one.
 * @param r        Run state: its search, side, phase and angle as they stand.
 * @param pulse_us The pulse the position was judged at, us.
 * @param mv       The rail voltage of the window that judged it, mV.
 */
void limrun_row_take(servo_limrun_t *r, uint16_t pulse_us, uint16_t mv);

/**
 * @brief Distance from NEUTRAL to a side pulse limit, 0.1us, from the
 *        pulses given. servo_limrun_span() wraps this.
 *
 * @param sv   Servo pulses, 0.1us.
 * @param side SERVO_LIMRUN_LO or SERVO_LIMRUN_HI.
 * @return distance from NEUTRAL to the side pulse limit, 0.1us.
 */
static inline int32_t limrun_span(const servo_limrun_servo_t *sv,
                                  uint8_t side)
{
    const int32_t n = (int32_t)sv->pulse_dus[SERVO_LIMRUN_P_NEUTRAL];
    return side == SERVO_LIMRUN_HI
               ? (int32_t)sv->pulse_dus[SERVO_LIMRUN_P_UPPER] - n
               : n - (int32_t)sv->pulse_dus[SERVO_LIMRUN_P_LOWER];
}

/**
 * @brief Whether RESTORE is offered: the run is DONE and programmed, and ended
 *        as FAIL or ABORTED. servo_limrun_restore() wraps this.
 *
 * @param r Run state. NULL gives false.
 * @return true when the run is DONE, programmed, and ended as FAIL or ABORTED.
 */
static inline bool limrun_restore(const servo_limrun_t *r)
{
    return r != NULL && r->state == SERVO_LIMRUN_DONE && r->programmed
        && (r->verdict == SERVO_LIMRUN_FAIL
            || r->verdict == SERVO_LIMRUN_ABORTED);
}

/**
 * @brief The span from the pulses in force: after SERVO PULSES at 1000-2000
 *        those written, not those read.
 *
 * @param r    Run state holding pulse_now.
 * @param side SERVO_LIMRUN_LO or SERVO_LIMRUN_HI.
 * @return distance from NEUTRAL to the side pulse limit, 0.1us.
 */
static inline int32_t span_now(const servo_limrun_t *r, uint8_t side)
{
    servo_limrun_servo_t sv;
    memset(&sv, 0, sizeof(sv));
    memcpy(sv.pulse_dus, r->pulse_now, sizeof(sv.pulse_dus));
    return limrun_span(&sv, side);
}

/**
 * @brief The reason a gap of the run's angle source ends it with, named
 *        after the source.
 * @param r     The run.
 * @param twice The gap began less than SERVO_GAP_EVERY_MS after the one
 *              before.
 * @return The reason (servo_test_source_abort()).
 */
static inline servo_test_abort_t limrun_src_abort(const servo_limrun_t *r,
                                                   bool twice)
{
    return servo_test_source_abort(r->cfg.enc_imu, r->cfg.enc_node, twice);
}

/**
 * @brief End the run as FAIL.
 *
 * @param r      Run state.
 * @param why    Reason for the failure.
 * @param now_ms Time, ms.
 */
void limrun_fail(servo_limrun_t *r, servo_limrun_why_t why, uint32_t now_ms);

/**
 * @brief End the run as ABORTED.
 *
 * @param r      Run state.
 * @param why    Reason for the abort.
 * @param now_ms Time, ms.
 */
void limrun_abort_why(servo_limrun_t *r, servo_limrun_why_t why,
                      uint32_t now_ms);

/**
 * @brief Count the register values that differ from the servo current ones.
 *
 * @param r    Run state.
 * @param want The two register values wanted.
 * @return number of registers that would change, 0 to 2.
 */
unsigned limrun_changes(const servo_limrun_t *r, const uint16_t *want);

/**
 * @brief The search center and ends: the servo's NEUTRAL, PULSE LOWER and PULSE
 *        UPPER once read, rounded inward to whole microseconds so no command
 *        passes a pulse limit; the bench's PULSE CENTER, MIN and MAX before.
 *
 * @param r Run state.
 */
void limrun_search_span(servo_limrun_t *r);

/**
 * @brief The next session's values and the side searched after it (-1: both
 *        ends, the final check).
 *
 * Before the mapping is known: the first bound side's value in the register
 * tried, the other register at its own value. After: each register at its
 * side's stage.  Pure: called again at the session's CONNECT it gives the same.
 *
 * @param r      Run state.
 * @param want   Out: the two register values of the session.
 * @param search Out: the side to search after the session, or -1.
 */
void limrun_plan(const servo_limrun_t *r, uint16_t *want, int8_t *search);

/**
 * @brief The way of a run without an ask, or past the first move's: the
 *        servo's read session, or the first search of a run that reads
 *        nothing.
 *
 * @param r      Run state.
 * @param now_ms Time, ms.
 */
void limrun_begin_run(servo_limrun_t *r, uint32_t now_ms);

/* --- FINE CENTER, servo_limrun_fine.c ------------------------------------ */

/* The servo to a pulse; described at its body, servo_limrun.c. */
void limrun_go(servo_limrun_t *r, uint16_t us, uint32_t now_ms);
/** @brief End the run as FOUND.  @param r Run state.  @param now_ms Time, ms. */
void limrun_found(servo_limrun_t *r, uint32_t now_ms);
/** @brief The start, on a bench its steps left ARMED.
 *  @param r Run state, its cfg set.  @param now_ms Time, ms. */
void limrun_fine_start(servo_limrun_t *r, uint32_t now_ms);
/** @brief A step.  @param r Run state, RUNNING.  @param now_ms Time, ms.
 *  @param in What the caller knows. */
void limrun_fine_step(servo_limrun_t *r, uint32_t now_ms,
                      const servo_limrun_in_t *in);
/** @brief A meter window the shell let through.
 *  @param r Run state, RUNNING.  @param w It. */
void limrun_fine_window(servo_limrun_t *r, const servo_test_win_t *w);
/** @brief LEAVE ended well: ARMED is asked again.
 *  @param r Run state, in LEAVE.  @param now_ms Time, ms. */
void limrun_fine_left(servo_limrun_t *r, uint32_t now_ms);
/** @brief The run ends: what the servo holds is settled.
 *  @param r Run state. */
void limrun_fine_over(servo_limrun_t *r);

/** @brief The pair of `info` for a servo that no programmer read. */
#define LIMRUN_INFO_UNREAD "values=not read"

/**
 * @brief A pair of its own after what an `info` cell holds
 *        (servo_limrun_rows.c).  Left out where the cell then passes
 *        SERVO_RUN_INFO_MAX, which no reader takes.
 * @param cell The cell so far, terminated.
 * @param n    Its size, bytes.
 * @param pair The pair, `key=value`.
 */
void limrun_info_pair(char *cell, size_t n, const char *pair);

/* --- LOAD RUN, servo_limrun_load.c ---------------------------------------- */

/* The way back to PULSE CENTER, then the end; described at its body,
 * servo_limrun.c. */
void limrun_finish_well(servo_limrun_t *r, servo_limrun_verdict_t v,
                        uint32_t now_ms);
/** @brief Whether a configuration's LOAD RUN is one a run takes.
 *  @param cfg The configuration.  @return true without one too */
bool limrun_load_ok(const servo_limrun_cfg_t *cfg);
/** @brief The sweep begins: its range, then the way to the lower end.
 *  @param r Run state, its span known; with the load its two ends searched.
 *  @param now_ms Time, ms. */
void limrun_load_begin(servo_limrun_t *r, uint32_t now_ms);
/** @brief A step of the sweep.  @param r Run state, in PH_SWEEP.
 *  @param now_ms Time, ms. */
void limrun_load_step(servo_limrun_t *r, uint32_t now_ms);
/** @brief A meter window the shell let through.
 *  @param r Run state, in PH_SWEEP.  @param w It. */
void limrun_load_window(servo_limrun_t *r, const servo_test_win_t *w);
/** @brief A line of the run's CSV.
 *  @param r   Run state, DONE.  @param idx The line, 0 the header.
 *  @param buf Receives it.  @param n Its size, bytes.
 *  @return false past the last line */
bool limrun_load_line(const servo_limrun_t *r, unsigned idx, char *buf,
                      size_t n);

/* --- an end near the center, servo_limrun_near.c ------------------------- */

/** @brief Whether a side is written: bound in the first search, and not left
 *         as it is by the person.  @param r Run state.
 *  @param side SERVO_LIMRUN_LO or SERVO_LIMRUN_HI.
 *  @return true when a side is written */
static inline bool limrun_writes(const servo_limrun_t *r, uint8_t side)
{
    return r->need[side]
           && r->end[side].asked != (uint8_t)SERVO_LIMRUN_END_REFUSED;
}

/** @brief Whether the person left a side as it is.  @param r Run state.
 *  @param side SERVO_LIMRUN_LO or SERVO_LIMRUN_HI.
 *  @return true when the person left a side as it is */
static inline bool limrun_refused(const servo_limrun_t *r, uint8_t side)
{
    return r->end[side].asked == (uint8_t)SERVO_LIMRUN_END_REFUSED;
}

/** @brief The register the first search's ends of a side count by: the one a
 *         failed run found for it.  Not found, the one with the smaller share
 *         left, which asks rather than writes.
 *  @param r    Run state.
 *  @param side SERVO_LIMRUN_LO or SERVO_LIMRUN_HI.
 *  @return SERVO_LIMRUN_LEFT or SERVO_LIMRUN_RIGHT. */
unsigned limrun_reg_first(const servo_limrun_t *r, uint8_t side);

/** @brief The end the last search of a side found, judged for its place:
 *         r->end takes its share, and waits for an answer where it lies under
 *         SERVO_LIMRUN_ASK_PCT and was not allowed before.
 *  @param r    Run state.
 *  @param res  The search that found the end.
 *  @param side SERVO_LIMRUN_LO or SERVO_LIMRUN_HI.
 *  @param reg  The register it counts by.
 *  @param v    The register's value in that search.
 *  @return true when it waits. */
bool limrun_end_near(servo_limrun_t *r, const servo_limrun_side_t *res,
                     uint8_t side, unsigned reg, uint16_t v);

/** @brief Whether a side waits for an answer.  @param r Run state.
 *  @return true when a side waits for an answer */
bool limrun_ask_waits(const servo_limrun_t *r);

/** @brief The ask begins: the bench is SAFE, the supply is asked off.
 *  @param r Run state.  @param now_ms Time, ms. */
void limrun_ask_begin(servo_limrun_t *r, uint32_t now_ms);

/** @brief A supply's reading while an end's ask waits.
 *  @param r Run state.  @param s The reading.  @param now_ms Time, ms.
 *  @return whether it was taken: the ask waits */
bool limrun_ask_supply(servo_limrun_t *r, const servo_test_reading_t *s,
                       uint32_t now_ms);

/** @brief The first bound side to write and its first value (servo_limrun.c).
 *  @param r Run state.  @param now_ms Time, ms.
 *  @return false when no register can be lowered: the run has ended */
bool limrun_map_first(servo_limrun_t *r, uint32_t now_ms);
