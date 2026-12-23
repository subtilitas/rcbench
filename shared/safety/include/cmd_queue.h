/**
 * @file
 * @brief The offer of a screen's command to the control task's queue, and
 *        the commands that never arrive.
 *
 * The queue holds a bounded number of commands and the render task does not
 * wait for room.  A full queue drops its oldest entry and keeps the newest.
 * A dropped command is one the control task never sees, so nobody answers
 * it: the screen that asked would wait for an ARM, and show an output
 * binding the IOmcu does not hold.  cmdq_next() names the steps of an offer,
 * and every command that leaves without being taken passes a step that tells
 * its sender.
 *
 * Pure C, no ESP-IDF (Espressif Internet-of-Things Development Framework).
 *
 * SPDX-License-Identifier: MIT
 */

#ifndef RCBENCH_CMD_QUEUE_H
#define RCBENCH_CMD_QUEUE_H

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/** @brief A step of an offer; it starts with CMDQ_SEND. */
typedef enum {
    CMDQ_SEND = 0,  /**< send the command; ok: the queue took it          */
    CMDQ_EVICT,     /**< take the oldest entry off; ok: one came off      */
    CMDQ_TELL_OLD,  /**< tell the sender of the entry taken off           */
    CMDQ_AGAIN,     /**< send the command once more; ok: the queue took it */
    CMDQ_TELL_NEW,  /**< tell the sender of the command itself            */
    CMDQ_DONE,      /**< the offer is over                                */
} cmdq_op_t;

/**
 * @brief The step after @p op, from its outcome.
 *
 * The control task can empty the queue between the refused send and the
 * eviction: then nothing came off, nobody is told, and there is room.
 *
 * @param op The step just done.
 * @param ok Its outcome; ignored for the two TELL steps.
 * @return The next step.
 */
cmdq_op_t cmdq_next(cmdq_op_t op, bool ok);

/**
 * @brief Whether a dropped write is owed an answer.
 *
 * The writes are numbered from 1 as they are offered.  Each carries the
 * whole state, so a newer one that was taken replaces a dropped one.  Asked
 * once a pass; each number is answered once.  The numbers wrap at 2^32.
 *
 * @param lost  The number of the last write dropped; 0 for none.
 * @param taken The number of the last write taken; 0 for none.
 * @param told  The number answered last, updated; 0 at the start.
 * @return true when the write @p lost was dropped, is newer than @p taken
 *         and is answered now.
 */
bool cmdq_lost_owed(uint32_t lost, uint32_t taken, uint32_t *told);

/** @brief What a command does to what moves, for a dropped one. */
typedef enum {
    CMDQ_DRIVE_NONE = 0,   /**< nothing                                   */
    CMDQ_DRIVE_THROTTLE,   /**< sets the throttle                         */
    CMDQ_DRIVE_SERVO,      /**< moves the servo on: a position, a sweep   */
    CMDQ_DRIVE_SERVO_STOP, /**< ends the servo's movement: a HOLD, a
                                CENTER or a touch that ends a sweep       */
    CMDQ_DRIVE_SERVO_OFF,  /**< a RELEASE or a DISARM: acts through its
                                flag, whatever the queue keeps            */
} cmdq_drive_t;

/** @brief The drives offered so far; zeroed at the start. */
typedef struct {
    uint32_t throttle; /**< throttles, counted                            */
    uint32_t servo;    /**< servo drives, stops and offs, counted         */
} cmdq_drives_t;

/**
 * @brief Number a command before its offer.
 * @param d    The drives.
 * @param kind What the command does.
 * @return Its number among its kind; 0 for CMDQ_DRIVE_NONE.
 */
uint32_t cmdq_drive_offer(cmdq_drives_t *d, cmdq_drive_t kind);

/**
 * @brief Whether a dropped command leaves something moving that the operator
 *        has stopped or slowed: the bench is then disarmed, the policy of a
 *        servo node's full ring (snl_full_ring_disarms()).
 *
 * A throttle, because the output would stay at the older value, a 0% among
 * them, and a command that ends the servo's movement.  A newer command of
 * the same kind says what holds now, and one dropped after it is judged by
 * itself.
 *
 * @param d      The drives offered so far.
 * @param kind   What the dropped command does.
 * @param number Its number.
 * @return true when the bench has to be disarmed.
 */
bool cmdq_drop_disarms(const cmdq_drives_t *d, cmdq_drive_t kind,
                       uint32_t number);

#ifdef __cplusplus
}
#endif

#endif /* RCBENCH_CMD_QUEUE_H */
