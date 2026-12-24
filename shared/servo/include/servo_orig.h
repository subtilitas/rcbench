/**
 * @file
 * @brief What servos held before a run that failed: the original values
 *        RESTORE writes back, the backup file named for a Hitec servo, and
 *        the travel LIMIT RUN's 25% (SERVO_LIMRUN_END_MIN_PCT) count on.
 *
 * LIMIT RUN with SEARCH+PROG and RUDDER AUTO write the two end registers of
 * a servo, LIMIT RUN also KST's PULSE LOWER and PULSE UPPER.  A run that
 * ends as FAIL or ABORTED after a write leaves its values in the servo.  The
 * next run would take them for the servo's own.  So a record of the servo is
 * opened before a run's first write and keeps the values of that moment:
 *
 * - A later run on the same servo writes its values into the record's `left`
 *   and `sent`, never into `value`, and never its backup file.
 * - A run that passes closes its record.
 * - A field that holds the original is clean.  A record without a field at a
 *   failed run's value closes: RESTORE, a file loaded and written, or the
 *   values set by hand did it.
 * - A Hitec servo whose NEUTRAL or DIRECTION a person changed fits its record
 *   no more: its ends count from the one and swap with the other.
 * - A field that holds neither the original nor a failed run's value was set
 *   by a person: that value is its original from then on.
 *
 * Which servo a record is for: the maker, the serial number and every
 * register but the four must match.  Only a classic Hitec servo tells a
 * serial number.  Two others of one model can be alike, so for a servo
 * without one:
 *
 * - it must hold a failed run's value in one field at least, and in an end
 *   register where another field holds a value the record does not know: the
 *   pulses a run sets are the same for every servo,
 * - with a value the record does not know at a session's first read it can
 *   be another servo: it gets a record of its own, a copy with that value,
 *   and the first one stays as it is,
 * - a record closes only when the same session read the servo with a failed
 *   run's value first; another servo of the model at the original values
 *   closes nothing,
 * - two records that fit with different originals are a conflict: none is
 *   handed out and no run writes until the servo is read holding the
 *   original of one of them, which closes that one.  With the same originals
 *   the values to write back are the same, and the older one is taken.
 *
 * SERVO_ORIG_MAX records; a further one takes the place of the oldest, whose
 * file stays on the card.
 *
 * servo_orig_put() gives the list as bytes with a check sum and a count that
 * rises with each change, so of several copies the newest that reads is
 * taken, whole.  The layout has its own number: bytes of another one read as
 * none.
 *
 * Pure: servo_orig_keep.c feeds it and stores it.
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "servo_ask.h"

#ifdef __cplusplus
extern "C" {
#endif

#define SERVO_ORIG_MAX    8u  /**< records kept                             */
#define SERVO_ORIG_FIELDS 4u  /**< the fields a run writes                  */
#define SERVO_ORIG_REST   32u /**< bytes of the registers it does not write */
#define SERVO_ORIG_FILE   16u /**< bytes of a backup file's name            */
/** @brief Bytes of the list at most: 16 and 84 a record. */
#define SERVO_ORIG_BYTES  (16u + 84u * SERVO_ORIG_MAX)

/** @brief The fields a run writes. */
enum {
    SERVO_ORIG_F_LEFT = 0, /**< LEFT ANGLE, LEFT END                       */
    SERVO_ORIG_F_RIGHT,    /**< RIGHT ANGLE, RIGHT END                     */
    SERVO_ORIG_F_LOWER,    /**< KST: PULSE LOWER as the register; else 0   */
    SERVO_ORIG_F_UPPER     /**< KST: PULSE UPPER as the register; else 0   */
};

/** @brief A servo as it is read. */
typedef struct {
    uint8_t  family;                  /**< servo_limrun_family_t           */
    char     unit[SERVO_IDENT_UNIT];  /**< its serial number; "" not told  */
    uint8_t  rest[SERVO_ORIG_REST];   /**< the other registers, as bytes the
                                           caller compares by              */
    uint16_t now[SERVO_ORIG_FIELDS];  /**< what the four fields hold       */
} servo_orig_read_t;

/** @brief One servo's record. */
typedef struct {
    uint8_t  family;                  /**< of servo_orig_read_t            */
    char     unit[SERVO_IDENT_UNIT];  /**< and its serial number           */
    uint8_t  rest[SERVO_ORIG_REST];   /**< and its other registers         */
    uint16_t value[SERVO_ORIG_FIELDS]; /**< the originals                  */
    uint16_t left[SERVO_ORIG_FIELDS]; /**< what a failed run left          */
    uint16_t sent[SERVO_ORIG_FIELDS]; /**< its last write, which may have
                                           landed                          */
    int8_t   side[2];                 /**< the side each end register
                                           limits, -1 not known            */
    char     file[SERVO_ORIG_FILE];   /**< the file that holds the
                                           originals; "" for none          */
} servo_orig_t;

/** @brief The records and what the session under way made of them.  Zeroed:
 *         none. */
typedef struct {
    servo_orig_t rec[SERVO_ORIG_MAX]; /**< the oldest first                */
    uint8_t  n;                       /**< how many                        */
    uint32_t seq;                     /**< rises with each change          */
    bool     seen;                    /**< this session read a servo       */
    uint8_t  fits;                    /**< the records it fits, bits; more
                                           than one: a conflict            */
    bool     run;                     /**< the run under way wrote          */
    bool     opened;                  /**< and opened its record            */
} servo_orig_list_t;

/**
 * @brief A session read a servo that no run is writing: its record is found,
 *        values a person set become the originals, and a record with nothing
 *        of a run left closes.
 * @param l The records.
 * @param r The servo.
 */
void servo_orig_read(servo_orig_list_t *l, const servo_orig_read_t *r);

/** @brief The session is over: the next read may be another servo.
 *  @param l The records. */
void servo_orig_leave(servo_orig_list_t *l);

/** @brief The record of the servo read.
 *  @param l The records.
 *  @return it; NULL for none and for a conflict */
const servo_orig_t *servo_orig_of(const servo_orig_list_t *l);

/**
 * @brief Two records with different originals fit the servo read.
 * @param l The records.
 * @param a Receives the older one; NULL is allowed.
 * @param b Receives the next; NULL is allowed.
 * @return true then.
 */
bool servo_orig_conflict(const servo_orig_list_t *l, const servo_orig_t **a,
                         const servo_orig_t **b);

/**
 * @brief A run is about to write: the record is opened, or the one of a
 *        failed run before takes the values.
 * @param l    The records.
 * @param r    The servo as last read, by the run's own session.
 * @param want What the write sets, the fields it leaves as they are included.
 * @return false in a conflict: nothing is to be written.
 */
bool servo_orig_write(servo_orig_list_t *l, const servo_orig_read_t *r,
                      const uint16_t want[SERVO_ORIG_FIELDS]);

/** @brief The run read the servo after its write.
 *  @param l The records.  @param now What the four fields hold. */
void servo_orig_landed(servo_orig_list_t *l,
                       const uint16_t now[SERVO_ORIG_FIELDS]);

/** @brief The file saved before the run's first write; a record that a run
 *         before opened keeps its own.
 *  @param l The records.  @param name The name; NULL or "" for none. */
void servo_orig_file(servo_orig_list_t *l, const char *name);

/**
 * @brief The run is over.
 * @param l      The records.
 * @param passed It passed: its record closes.
 * @param open   It failed after a write that landed or may have: the record
 *               stays.  Neither: nothing of this run is in the servo, and a
 *               record it opened closes.
 * @param side   The side each end register limits, -1 not known.
 */
void servo_orig_end(servo_orig_list_t *l, bool passed, bool open,
                    const int8_t side[2]);

/**
 * @brief The list as bytes.
 * @param l   The records.
 * @param buf Receives them.
 * @return how many.
 */
size_t servo_orig_put(const servo_orig_list_t *l,
                      uint8_t buf[SERVO_ORIG_BYTES]);

/**
 * @brief The list from bytes, if they read and are newer than what it holds.
 * @param l   The records; a list zeroed takes any that read.
 * @param buf The bytes; NULL for none.
 * @param n   How many; more than the list has are not looked at.
 * @return true when they were taken.
 */
bool servo_orig_get(servo_orig_list_t *l, const uint8_t *buf, size_t n);

#ifdef __cplusplus
}
#endif
