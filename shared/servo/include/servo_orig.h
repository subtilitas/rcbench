/**
 * @file
 * @brief What servos held before a run that failed.
 *
 * LIMIT RUN with SEARCH+PROG and RUDDER AUTO write the two end registers of
 * a servo, LIMIT RUN also KST's PULSE LOWER and PULSE UPPER, FINE CENTER its
 * NEUTRAL.  NEUTRAL counts in a record from the first run of it that wrote
 * NEUTRAL: before that a person can set it, and RESTORE leaves it alone.  A
 * run that ends as FAIL or ABORTED after a write leaves its
 * values in the servo.  A record is one such run: what it read before its first write, what it sent
 * and what was last seen, the label's id, the file and the time.
 *
 * Which servo a record is for:
 *
 * - The serial number, which a classic Hitec servo alone tells, or the
 *   label's id names it (servo_orig_own()).  A label can sit on the wrong
 *   servo and values can be set by hand, so the values count too: the servo
 *   holds what the record's run sent or last saw (servo_orig_fits()).
 * - With both, RESTORE offers the record by itself, and a later run joins
 *   it (servo_orig_of()): the first values of a row of failed runs stay,
 *   with the later run's `left` and `sent`.
 * - In any other case a run opens a record of its own, and a person picks
 *   the record to write back (servo_orig_order()).
 *
 * A record goes by servo_orig_restored(), by a PASS (servo_orig_end()), by
 * servo_orig_drop(), or as the oldest of SERVO_ORIG_MAX.  Its file stays on
 * the card.  A run that passes or sends nothing pushes none out.
 *
 * servo_orig_put() gives the list as bytes with a check sum and a count that
 * rises with each change, so of several copies the newest that reads is
 * taken, whole.  The layout has its own number.  Layout 3, without NEUTRAL,
 * reads with NEUTRAL 0; bytes of any other read as none.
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
#define SERVO_ORIG_FIELDS 5u  /**< the fields a run writes                  */
#define SERVO_ORIG_FILE   16u /**< bytes of a backup file's name            */
#define SERVO_ORIG_ID     24u /**< bytes of a labelled servo's id           */
#define SERVO_ORIG_DONE   8u  /**< closed records remembered                */
/** @brief Bytes of the list at most: 16, 120 a record and 30 a closed one. */
#define SERVO_ORIG_BYTES  (16u + 120u * SERVO_ORIG_MAX + 30u * SERVO_ORIG_DONE)

/** @brief The fields a run writes. */
enum {
    SERVO_ORIG_F_LEFT = 0, /**< LEFT ANGLE, LEFT END                       */
    SERVO_ORIG_F_RIGHT,    /**< RIGHT ANGLE, RIGHT END                     */
    SERVO_ORIG_F_LOWER,    /**< KST: PULSE LOWER as the register; else 0   */
    SERVO_ORIG_F_UPPER,    /**< KST: PULSE UPPER as the register; else 0   */
    SERVO_ORIG_F_NEUTRAL   /**< KST: NEUTRAL as the register; Hitec 0.  In
                                `value` 0 while no run of the record wrote
                                it                                         */
};

/** @brief What tells a servo, and what its values count from. */
typedef struct {
    uint8_t  family;                   /**< servo_limrun_family_t          */
    char     unit[SERVO_IDENT_UNIT];   /**< its serial number; "" not told */
    char     id[SERVO_ORIG_ID];        /**< its label's id; "" for none    */
    char     model[SERVO_IDENT_MODEL]; /**< Hitec: the model; "" not told  */
    uint16_t mid;                      /**< Hitec D: NEUTRAL, the ends'
                                            origin; else 0                 */
    bool     cw;                       /**< Hitec: DIRECTION               */
} servo_orig_who_t;

/** @brief A servo as it is read. */
typedef struct {
    servo_orig_who_t who;             /**< which                           */
    uint16_t now[SERVO_ORIG_FIELDS];  /**< what the four fields hold       */
} servo_orig_read_t;

/** @brief One failed run's record. */
typedef struct {
    servo_orig_who_t who;             /**< the servo as the run read it    */
    uint32_t no;                      /**< its number, never given twice   */
    uint32_t last;                    /**< the list's count at the last
                                           write into it                   */
    uint32_t when;                    /**< its start, seconds since 1970; 0
                                           without a set clock             */
    uint16_t value[SERVO_ORIG_FIELDS]; /**< read before the first write    */
    uint16_t left[SERVO_ORIG_FIELDS]; /**< last seen                       */
    uint16_t sent[SERVO_ORIG_FIELDS]; /**< the last write; as `left` once it
                                           was read back                   */
    uint16_t wide[2];                 /**< the widest ends of the records the
                                           servo fitted then, and its own:
                                           for LIMIT RUN's 40% alone       */
    int8_t   side[2];                 /**< the side each end register
                                           limits, -1 not known            */
    char     file[SERVO_ORIG_FILE];   /**< the file that holds `value`; ""
                                           for none                        */
} servo_orig_t;

/** @brief A record of a labelled servo that closed with its values back or
 *         a PASS. */
typedef struct {
    char     id[SERVO_ORIG_ID];       /**< whose                           */
    uint16_t value[2];                /**< its ends before the run         */
    uint16_t neutral;                 /**< KST: its NEUTRAL before the run, as
                                           the register; 0 no run wrote it */
} servo_orig_done_t;

/** @brief The records.  Zeroed: none. */
typedef struct {
    servo_orig_t rec[SERVO_ORIG_MAX]; /**< the oldest first                */
    uint8_t  n;                       /**< how many                        */
    servo_orig_done_t done[SERVO_ORIG_DONE]; /**< the oldest first         */
    uint8_t  done_n;                  /**< how many                        */
    uint32_t seq;                     /**< rises with each change          */
    uint32_t run;                     /**< the number of the record that the
                                           run under way writes; 0 none    */
    uint32_t closes[SERVO_ORIG_MAX];  /**< the numbers of the records that a
                                           PASS of it closes               */
    uint8_t  closes_n;                /**< how many                        */
    bool     begun;                   /**< they are noted                  */
    bool     opened;                  /**< it opened it                    */
    bool     pushed;                  /**< and the oldest gave its place   */
    servo_orig_t before;              /**< pushed: the oldest; not opened:
                                           the record before the run's first
                                           write                           */
} servo_orig_list_t;

/** @brief Whether the panel knows that a record is of a servo: the same
 *         serial number, or where one of the two tells none the same label's
 *         id.
 *  @param o The record.  @param w The servo.
 *  @return true when the panel knows that a record is of a servo */
bool servo_orig_own(const servo_orig_t *o, const servo_orig_who_t *w);

/** @brief A record by its number.
 *  @param l The records.  @param no The number.
 *  @return it; NULL for none */
const servo_orig_t *servo_orig_by_no(const servo_orig_list_t *l, uint32_t no);

/**
 * @brief Whether a servo holds what a record's run sent or was last seen to
 *        leave: all its values.
 *
 * A write whose end was not seen can have been cut.  PULSE LOWER and UPPER
 * lie in three registers, the third with the upper four bits of both: each
 * can hold the old or the new.  NEUTRAL lies in two, its upper five bits in
 * the second; one that no run of the record wrote is not compared.  A
 * Hitec end reads one
 * beside the value sent at times.
 *
 * @param o The record.
 * @param r The servo; one with another label's id fits none.
 * @return true when a servo holds what a record's run sent or was last seen to
 *         leave.
 */
bool servo_orig_fits(const servo_orig_t *o, const servo_orig_read_t *r);

/** @brief The record that RESTORE offers by itself and that a later run
 *         joins: known to be the servo's (servo_orig_own()), and fitting
 *         what it holds (servo_orig_fits()); the newest such.
 *  @param l The records.  @param r The servo.
 *  @return it; NULL for none */
const servo_orig_t *servo_orig_of(const servo_orig_list_t *l,
                                  const servo_orig_read_t *r);

/** @brief Whether a record is known to be of a servo: by the serial number, or
 *         by the label with the values.
 *  @param o The record.  @param r The servo.
 *  @return true when a record is known to be of a servo */
bool servo_orig_sure(const servo_orig_t *o, const servo_orig_read_t *r);

/**
 * @brief The record whose run left what another record's run read.
 * @param l The records.
 * @param i The later one, its place in the list.
 * @return the older one's place; -1 for none and for more than one.
 */
int servo_orig_after(const servo_orig_list_t *l, unsigned i);

/**
 * @brief The records of a servo's model as a person picks one: the one of
 *        servo_orig_of(), then its number's or label's, then the one record
 *        that alone fits, then the others, and last those of another label;
 *        in each group the newest first.  A record that another one is after
 *        stands above it.
 * @param l  The records.
 * @param r  The servo.
 * @param at Receives their places in the list.
 * @return how many.
 */
unsigned servo_orig_order(const servo_orig_list_t *l,
                          const servo_orig_read_t *r,
                          uint8_t at[SERVO_ORIG_MAX]);

/** @brief The widest ends before a failed run, of the records a servo fits
 *         and of its serial number: for LIMIT RUN's 40% (SERVO_LIMRUN_ASK_PCT).
 *  @param l    The records.
 *  @param r    The servo.
 *  @param wide Receives them; 0 for none. */
void servo_orig_wide(const servo_orig_list_t *l, const servo_orig_read_t *r,
                     uint16_t wide[2]);

/** @brief A run has read its servo, before anything is written: the records
 *         a PASS of it closes are noted.  servo_orig_write() does it for a run
 *         that did not.
 *  @param l The records.  @param r The servo as read. */
void servo_orig_begin(servo_orig_list_t *l, const servo_orig_read_t *r);

/**
 * @brief A run is about to write: its record is opened, or the one of
 *        servo_orig_of() takes the values.
 * @param l    The records.
 * @param r    The servo as last read, by the run's own session.
 * @param want What the write sets, the fields it leaves as they are included.
 * @param when The time, seconds since 1970; 0 without a set clock.
 */
void servo_orig_write(servo_orig_list_t *l, const servo_orig_read_t *r,
                      const uint16_t want[SERVO_ORIG_FIELDS], uint32_t when);

/** @brief The run read the servo after its write.
 *  @param l The records.  @param now What the four fields hold. */
void servo_orig_landed(servo_orig_list_t *l,
                       const uint16_t now[SERVO_ORIG_FIELDS]);

/** @brief The file saved before the run's first write; a record that a run
 *         before opened keeps its own.
 *  @param l The records.  @param name The name; NULL or "" for none. */
void servo_orig_file(servo_orig_list_t *l, const char *name);

/** @brief The run is over.  A PASS closes its own record, with a serial
 *         number every record of that number, and with a label those that
 *         fitted the servo as the run began (servo_orig_begin()).
 *  @param l      The records.
 *  @param passed It passed.
 *  @param open   Not passed, and values of it may be in the servo; false: its
 *                write was never sent, and what it opened goes.
 *  @param side   The side each end register limits, -1 not known. */
void servo_orig_end(servo_orig_list_t *l, bool passed, bool open,
                    const int8_t side[2]);

/** @brief FINE CENTER is over; servo_orig_end() is not called then.
 *
 *  Its record goes when a person accepted the new center or nothing was sent.
 *  A record whose ends the servo does not hold stays: they are still to be
 *  put back.  It holds the NEUTRAL from before while no person accepted the
 *  new one, and none after that.
 *  @param l        The records.
 *  @param accepted A person said that the surface stands straight.
 *  @param open     A write of it may be in the servo. */
void servo_orig_end_center(servo_orig_list_t *l, bool accepted, bool open);

/** @brief A record's values are being written back: a write that is cut
 *         leaves a servo that fits this record, so RESTORE goes on with it
 *         and a later run joins it.
 *  @param l The records.  @param no The record's number.
 *  @param now What the servo holds before the write. */
void servo_orig_restoring(servo_orig_list_t *l, uint32_t no,
                          const uint16_t now[SERVO_ORIG_FIELDS]);
/** @brief A record's values were written back.
 *  @param l The records.  @param no The record's number. */
void servo_orig_restored(servo_orig_list_t *l, uint32_t no);

/** @brief A person takes a record off the list.
 *  @param l The records.  @param no The record's number. */
void servo_orig_drop(servo_orig_list_t *l, uint32_t no);

/**
 * @brief Whether the record of a labelled servo closed with its values back
 *        or a PASS, for what else keeps its values: a batch's row.
 *
 * The last SERVO_ORIG_DONE are remembered until the servo has a new record.
 *
 * @param l     The records.
 * @param id    The id; "" is none's.
 * @param value Its two ends before the run.
 * @return true when the record of a labelled servo closed with its values back
 *         or a PASS, for what else keeps its values.
 */
bool servo_orig_closed(const servo_orig_list_t *l, const char *id,
                       const uint16_t value[2]);

/**
 * @brief The NEUTRAL that a labelled servo got back as its record closed.
 * @param l  The records.
 * @param id The id; "" is none's.
 * @return It, as the register; 0 for none, and where no run wrote it.
 */
uint16_t servo_orig_closed_center(const servo_orig_list_t *l, const char *id);

/**
 * @brief The list as bytes.
 * @param l   The records.
 * @param buf Receives them.
 * @return how many.
 */
size_t servo_orig_put(const servo_orig_list_t *l,
                      uint8_t buf[SERVO_ORIG_BYTES]);

/**
 * @brief Whether two lists as bytes hold the same records; the count of
 *        changes may differ.
 * @param a  The one, of servo_orig_put().
 * @param an How many bytes.
 * @param b  The other.
 * @param bn How many bytes; 0 for none.
 * @return true when two lists as bytes hold the same records.
 */
bool servo_orig_same(const uint8_t *a, size_t an, const uint8_t *b, size_t bn);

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
