/**
 * @file
 * @brief What a servo held before a run that failed: LIMIT RUN's 25%
 *        (SERVO_LIMRUN_END_MIN_PCT) count on it while RESTORE is open.
 *
 * A run that ends as FAIL or ABORTED after a write leaves its values in the
 * servo and offers RESTORE.  Started again on that servo, LIMIT RUN would
 * take the smaller travel for the servo's own, and its 25% of it would write
 * less each time.  The panel keeps the values from before the first failed
 * run here, and hands them to the next one with the servo it reads
 * (servo_limrun_servo_t.base).  They stay until a run passes, until the
 * servo is read holding them again, or until the panel restarts.  A second
 * failed run on the same servo leaves the first one's.
 *
 * Pure: servo_limit_seam.c feeds it.
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "servo_limrun.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief The values kept.  Zeroed: none. */
typedef struct {
    bool     on;            /**< a failed run's values are kept          */
    uint8_t  family;        /**< servo_limrun_family_t                   */
    bool     reversion;     /**< the servo's REVERSION, or CCW           */
    unsigned type;          /**< servo_limrun_servo_t.type               */
    uint16_t mid;           /**< Hitec D series: its NEUTRAL             */
    char     unit[SERVO_IDENT_UNIT]; /**< its serial number, "" not told */
    uint16_t value[2];      /**< the two registers before the run        */
    int8_t   side[2];       /**< the side each limits, -1 not known      */
    uint16_t left[2];       /**< what the run left in them               */
    uint16_t sent[2];       /**< its last write, which may have landed   */
    char     backup[16];    /**< the file that holds them, "" for none   */
} servo_limrun_base_t;

/** @brief How a run ended, as servo_limrun_base_end() takes it. */
typedef struct {
    bool     restore;       /**< RESTORE is offered: it failed after a
                                 write                                   */
    bool     passed;        /**< it passed                               */
    uint16_t left[2];       /**< what the servo holds now                */
    uint16_t sent[2];       /**< the last write asked                    */
    int8_t   side[2];       /**< the side each register limits, -1       */
    const char *backup;     /**< its backup file, NULL or "" for none    */
} servo_limrun_base_run_t;

/**
 * @brief The servo read by a run's first session: with values kept for it,
 *        sv->base, base_side and base_backup receive them.
 * @param b    The values kept; one the servo holds again, or more, closes
 *             them.
 * @param sv   The servo read; its base is empty without one.
 * @param same KST and Chaservo: the programmer holds this servo as the last
 *             run's (kst_prog_run_matches()).  A Hitec servo is told by its
 *             serial number, one that has none by the values the run left.
 */
void servo_limrun_base_give(servo_limrun_base_t *b, servo_limrun_servo_t *sv,
                            bool same);

/**
 * @brief The servo as the programmer holds it now, outside a run: with the
 *        values kept back in it, or more, they are closed.  RESTORE on the
 *        servo's own page ends so.
 * @param b    The values kept.
 * @param sv   The servo.
 * @param same As servo_limrun_base_give().
 * @return Whether they are closed by it.
 */
bool servo_limrun_base_back(servo_limrun_base_t *b,
                            const servo_limrun_servo_t *sv, bool same);

/**
 * @brief A run is over.
 * @param b  The values kept.
 * @param sv The servo as its first session read it, through
 *           servo_limrun_base_give().
 * @param e  How it ended.  Neither passed nor RESTORE offered: nothing
 *           changes.
 */
void servo_limrun_base_end(servo_limrun_base_t *b,
                           const servo_limrun_servo_t *sv,
                           const servo_limrun_base_run_t *e);

#ifdef __cplusplus
}
#endif
