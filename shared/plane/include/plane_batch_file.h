/**
 * @file
 * @brief A batch's file, `Planes/<plane>/batch_NNN.csv`: a row a position
 *        with its result, its figures and the servo as the run left it.
 *
 * The text plane_batch_format() writes, format 5:
 *
 *     rcbench batch, format 5
 *     # ...                                   3 comment lines
 *     batch,007
 *     run,rudder_auto                         limit_run, test
 *     writes,yes                              no for a LIMIT RUN that searches
 *     pulses,standard                         narrow_760, wide; never
 *                                             narrow_760 with rudder_auto
 *     check,P1 P3                             plane_batch_data_t's check
 *     plane,glider bench 2 2 1 0 1 1 0 0 0 0 4
 *                                             the plane as it was: its type,
 *                                             its target, its counts by
 *                                             plane_ask_t
 *     position,servo,port,state,...           the head
 *     aileron_l1,KST_X10-0000A,P1,passed,...  a row a position with a servo
 *     end
 *     checksum,1A2B3C4D
 *
 * | Cell                    | Value |
 * | ----------------------- | ----- |
 * | position                | plane_key_text() |
 * | servo                   | the id |
 * | port                    | P1 to P4, S1 to S9: where it was plugged in; empty for none |
 * | state                   | open, passed, failed or skipped; free or binds: what a LIMIT RUN that searches found |
 * | reason                  | why the last run ended, servo_run_code_t's number, or plane_why_t's from 900 on; 0 for none |
 * | up_left_deg to tolerance_deg | the goals of the run; empty for none |
 * | throw_1000us_deg, throw_2000us_deg | the throws measured, up and left positive; empty for none |
 * | end_1000us_us, end_2000us_us | the ends found: the last free pulse with its margin, or the end of the range; empty for none |
 * | binds                   | which of them binds: none, 1000us, 2000us or both; empty where the ends are |
 * | bind_1000us_us, bind_2000us_us | LIMIT RUN: the first pulse at which it binds; empty for a free end |
 * | idle_ma                 | the current of every servo plugged in, no pulse, before the run; empty where it was not measured |
 * | peak_ma                 | the highest current; empty for none |
 * | maker                   | kst, hitec_d, hitec_c or other: what a person chose for a label that names none; empty for none |
 * | family to drive         | the servo as the run left it (servo_ident_t); empty for none read |
 * | run                     | the run's CSV in Servos/ID; empty for none |
 * | line_deg                | RUDDER AUTO: the hinge line the throws were read about, off NODE AXIS; empty for throws read about NODE AXIS itself, `unknown` for a row out of format 1 |
 * | travel_ms               | TEST on the bench: the longest travel; empty for none measured |
 * | hold_ma                 | TEST: the highest holding current; empty for none |
 * | free_1000us_ma, free_2000us_ma | LIMIT RUN, RUDDER AUTO: the free servo's current at each end; empty for none |
 * | way_1000us              | the throw a pulse of 1000us gives: up or down, on a rudder up is left; empty while no person has said it |
 * | current_of              | whose hold_ma, peak_ma and free currents are: rail, every servo plugged in, or port, this servo alone, on a servo node |
 * | supply_v                | the servo's own supply in TEST; empty for the setting's steps |
 * | restore_1, restore_2    | the servo's two values before a run that failed after a write, while they are not back; empty for none |
 * | left_1000us_pct, left_2000us_pct | LIMIT RUN: the share of the travel, %, of an end a person chose not to write; empty for none |
 * | center                  | FINE CENTER: straight, or set where a new center was written; empty while no person has said that the surface stands straight |
 * | neutral_was_dus         | FINE CENTER: the servo's NEUTRAL before its first write, 0.1us; empty for none |
 * | angles                  | LIMIT RUN, TEST: none where the angle source was switched on and did not answer at the start; else empty |
 * | used_1000us_pct, used_2000us_pct | RUDDER AUTO: the share of the servo's whole travel each goal uses, 1 to 999% (servo_linkage.h); empty for none |
 * | arm_x, horn_x           | RUDDER AUTO: how many times as long a servo arm, or else a rudder horn, makes the travel fit, 0.1 to 9.9; empty for no advice |
 *
 * Format 1 has neither the line `plane` nor the cells after run; it is read,
 * and what they say is not known then: neither what its throws were read
 * about, the hinge line or NODE AXIS.  Format 2 is read too; it has every
 * cell up to restore_2, format 3 up to neutral_was_dus, format 4 up to angles;
 * those it has not are empty then.
 *
 * The file is written whole after every result.  It is read by
 * plane_file.h's rules: comments, line ends, the byte order mark, the
 * checksum, a file whole or refused with a line.  A row of a position the
 * plane no longer has is left out; one it has may be missing.
 *
 * Bounded memory, no heap, no card access.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "fm_name.h"
#include "plane.h"
#include "plane_file.h"
#include "servo_linkage.h"
#include "servo_ask.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief The format written and the newest one read. */
#define PLANE_BATCH_FORMAT 5u
/** @brief Bytes of a file at most. */
#define PLANE_BATCH_MAX 8192u
/** @brief Bytes of its path and the terminator, "batch_007.csv". */
#define PLANE_BATCH_PATH_SIZE (PLANE_DIR_SIZE + 14u)

/** @brief The maker a person chose, kept in @c maker. */
typedef enum {
    PLANE_MAKER_NONE = 0, /**< none asked                 */
    PLANE_MAKER_KST,      /**< KST or Chaservo            */
    PLANE_MAKER_HITEC_D,  /**< Hitec D series             */
    PLANE_MAKER_HITEC_C,  /**< classic Hitec              */
    PLANE_MAKER_OTHER,    /**< none the bench programs    */
    PLANE_MAKERS          /**< the count                  */
} plane_maker_t;

/** @brief The pulses of every servo of a batch: SERVO's profiles that ask no
 *         warning, by their place in its TYPE list. */
typedef enum {
    PLANE_PULSES_STANDARD = 0, /**< 1000/1500/2000us */
    PLANE_PULSES_NARROW,       /**< 660/760/860us    */
    PLANE_PULSES_WIDE,         /**< 800/1500/2200us  */
    PLANE_PULSES_COUNT         /**< the count        */
} plane_pulses_t;

/** @brief FINE CENTER's end at a position. */
typedef enum {
    PLANE_CENTER_NONE = 0,  /**< no person has said it stands straight */
    PLANE_CENTER_STRAIGHT,  /**< it did, with the center it had        */
    PLANE_CENTER_SET,       /**< with a new one written                */
} plane_center_t;

/** @brief Why a position has no result, beside the reasons of a run
 *         (servo_run_code_t, under 900).  The numbers are stable. */
typedef enum {
    PLANE_WHY_MOVE_SMALL = 901,  /**< the first move was too small for the
                                      angle node, or for its hinge line  */
    PLANE_WHY_MOVE_AXIS = 902,   /**< it moved about the other axis      */
    PLANE_WHY_MOVE_WAY = 903,    /**< it moved the other way             */
    PLANE_WHY_NO_LINE = 904, /**< the run did not take the hinge line
                                      its first move showed              */
    PLANE_WHY_NO_MOVE = 905,     /**< TEST: a move showed no movement in
                                      the current                        */
    PLANE_WHY_NO_PROG = 906,     /**< the bench cannot program the servo */
    PLANE_WHY_HINGE_STEEP = 907, /**< the surface is too steep for the
                                      angle node: its hinge over 60°, or
                                      near upright on the run's way      */
    PLANE_WHY_NODE_ASKEW = 908,  /**< no axis of the node lies along the
                                      hinge                              */
} plane_why_t;

/** @brief What a batch holds of a position beside the plane's own part. */
typedef struct {
    char     servo[SERVO_ID_SIZE]; /**< whose figures these are; "" none  */
    uint8_t  port;           /**< where it was plugged in; 0 none         */
    uint8_t  state;          /**< a plane_state_t                         */
    uint16_t code;           /**< servo_run_code_t's or plane_why_t's     */
    bool     goals_known;    /**< @c goals is the last run's              */
    plane_goals_t goals;     /**< its goals; the length is not kept       */
    bool     throws;         /**< @c throw_ddeg is known                  */
    int16_t  throw_ddeg[2];  /**< at 1000us and at 2000us, 0.1°, up and
                                  left positive                           */
    bool     ends;           /**< @c end_us is known                      */
    uint16_t end_us[2];      /**< toward 1000us and toward 2000us, us     */
    uint8_t  bound;          /**< with @c ends: 1, and 1 more where the end
                                  toward 1000us binds, 2 more toward
                                  2000us                                  */
    uint16_t bind_us[2];     /**< LIMIT RUN: the first pulse at which each
                                  binds, us; 0 free or not measured       */
    bool     idle;           /**< @c idle_ma is known                     */
    uint16_t idle_ma;        /**< mA                                      */
    uint16_t peak_ma;        /**< mA; 0 none                              */
    uint8_t  maker;          /**< a plane_maker_t                         */
    servo_ident_t ident;     /**< the servo as the run left it            */
    char     run[SERVO_NAME_SIZE]; /**< the run's CSV; "" none            */
    bool     line;           /**< @c throw_ddeg is about the hinge line;
                                  false: about NODE AXIS, or not known    */
    bool     line_unknown;   /**< which of the two is not known: a row of
                                  format 1                                */
    int16_t  line_ddeg;      /**< that line off NODE AXIS, 0.1°           */
    uint16_t travel_ms;      /**< TEST: the longest travel, ms; 0 none    */
    uint16_t hold_ma;        /**< TEST: the highest holding current, mA; 0
                                  none                                    */
    uint16_t free_ma[2];     /**< the free servo's current at each end, mA;
                                  0 none                                  */
    uint8_t  way;            /**< 1 + the throw 1000us gives
                                  (PLANE_THROW_UP, _DOWN); 0 not known    */
    bool     own;            /**< the currents but @c idle_ma are this
                                  servo's port's, on a servo node; false:
                                  the rail's with every servo plugged in  */
    uint8_t  supply_dv;      /**< TEST: the servo's supply, 0.1V; 0 the
                                  setting's                               */
    uint16_t restore[2];     /**< its two values before a run that failed
                                  after a write, still to be put back; 0
                                  none                                    */
    uint8_t  left_pct[2];    /**< LIMIT RUN: 1 + the share of the travel, %,
                                  of an end a person left as it is; 0
                                  none                                    */
    uint8_t  center;         /**< a plane_center_t                        */
    uint16_t center_was_dus; /**< NEUTRAL before FINE CENTER's first write,
                                  0.1us; 0 none                           */
    bool     no_angles;      /**< LIMIT RUN, TEST: the angle source was
                                  switched on and did not answer at the
                                  start: the run went without angles      */
    uint16_t used_pct[2];    /**< RUDDER AUTO: the share of the servo's
                                  whole travel each goal uses, %, toward
                                  1000us and 2000us; 0 none               */
    uint8_t  arm_x10;        /**< the servo arm's factor, 0.1; 0 no advice */
    uint8_t  horn_x10;       /**< the rudder horn's, in its stead         */
} plane_row_t;

/** @brief What a plane was when its batch's file was written. */
typedef struct {
    bool    known;           /**< false: a file of format 1               */
    uint8_t type;            /**< a plane_type_t                          */
    uint8_t target;          /**< a plane_target_t; without @c known by the
                                  letter of the first port                */
    uint8_t count[PLANE_ASK_COUNT]; /**< by plane_ask_t                   */
} plane_shape_t;

/** @brief A batch's file in memory. */
typedef struct {
    uint16_t    number;      /**< the batch's number                      */
    uint8_t     run;         /**< a plane_run_t                           */
    bool        writes;      /**< the run programs the servo              */
    uint8_t     pulses;      /**< a plane_pulses_t                        */
    uint16_t    check;       /**< the ports at which a servo may be plugged
                                  in that is not the plane's there, since no
                                  person has plugged them in as drawn; bit 0
                                  port 1                                  */
    plane_shape_t shape;     /**< the plane then: what a read found; the
                                  writer takes its plane's                */
    plane_row_t row[PLANE_KEYS]; /**< by plane_key_t                      */
} plane_batch_data_t;

/**
 * @brief The path of batch @p number of a plane.
 * @param out    Receives it; "" when refused.
 * @param n      Size of @p out, bytes; PLANE_BATCH_PATH_SIZE holds each.
 * @param name   The plane's name.
 * @param number 0 to PLANE_BATCH_LAST.
 * @return As plane_dir(); FM_NAME_LONG for a number past the last.
 */
fm_name_t plane_batch_path(char *out, size_t n, const char *name,
                           unsigned number);

/**
 * @brief Write a batch as text: a row for each position of @p p with a
 *        servo.
 * @param p   The plane: which positions there are, and its target.
 * @param d   The batch.
 * @param out Receives the text and its terminator; "" when 0.
 * @param cap Size of @p out; PLANE_BATCH_MAX + 1 holds every batch.
 * @return The text's length, bytes; 0 for a NULL or an @p out too small.
 */
size_t plane_batch_format(const plane_t *p, const plane_batch_data_t *d,
                          char *out, size_t cap);

/**
 * @brief Read a batch's file.
 * @param text The file's bytes; no terminator is needed.
 * @param len  How many.
 * @param p    The plane: a row of a position it does not have is left out,
 *             and the ports are its target's.  NULL reads the file alone,
 *             whatever plane it is of: every row, to be looked at and not
 *             gone on with (plane_batch_then()).
 * @param out  Receives the batch; cleared for a refused file.
 * @return Why and where it is refused, or PLANE_FILE_OK.
 */
plane_file_res_t plane_batch_parse(const char *text, size_t len,
                                   const plane_t *p, plane_batch_data_t *out);

/**
 * @brief The plane as a batch's file has it: its type, target and counts, and
 *        at each position with a row the servo, port, result and run of the
 *        row.
 * @param d    The batch.
 * @param now  The plane as it is.  It gives the type and counts for a file of
 *             format 1, and a position's own name while its servo is the same.
 * @param then Receives it; may not be @p now.
 */
void plane_batch_then(const plane_batch_data_t *d, const plane_t *now,
                      plane_t *then);

/**
 * @brief Whether a row's goals are those of its position now: a throw,
 *        RESERVE or TOLERANCE set since makes its result one of old goals.
 * @param p   The plane.
 * @param key The position.
 * @param r   Its row, of a RUDDER AUTO.
 * @return false for a row without goals too.
 */
bool plane_batch_goals_stand(const plane_t *p, plane_key_t key,
                             const plane_row_t *r);

/**
 * @brief Take from an earlier batch what belongs to one servo, not to the
 *        batch: the maker, the servo as its last run left it and the values
 *        still to be put back.  A servo that went to another position takes
 *        them along.
 * @param to   The row, cleared; it gets the servo's id in any case.
 * @param from The earlier batch.
 * @param id   The servo's id; "" for none.
 * @return whether the earlier batch had the servo.
 */
bool plane_batch_carry_one(plane_row_t *to, const plane_batch_data_t *from,
                           const char *id);

/**
 * @brief Give the plane the results its file missed: a cut between the two
 *        files' writes leaves the batch's file one result ahead.  A row
 *        counts where the plane's position is open, the servo is the same and
 *        the goals are still those of the run.
 * @param p The plane.
 * @param d Its batch.
 *        An open row wins over a result of the plane: the position is open
 *        again, and in RUDDER AUTO its direction is dropped, since a person
 *        asked for it anew.
 * @return How many positions it changed.
 */
unsigned plane_batch_catch_up(plane_t *p, const plane_batch_data_t *d);

/**
 * @brief A servo was plugged in by hand: its row gets the port, and the ports
 *        that are not as the plane says since then are kept to be checked.
 * @param d    The batch.
 * @param p    Its plane.
 * @param key  The servo's position.
 * @param port Where, from 1.
 */
void plane_batch_plug_at(plane_batch_data_t *d, const plane_t *p,
                         plane_key_t key, unsigned port);

/**
 * @brief A person is asked to plug a servo in at a port: from now on that
 *        port, and the servo's own, may have another servo than the plane
 *        says, whether the plug is moved or not.  To be saved before the
 *        plug is touched.
 * @param d    The batch.
 * @param p    Its plane.
 * @param key  The servo's position.
 * @param port The port named to the person, from 1.
 * @return Whether the batch changed and has to be saved.
 */
bool plane_batch_plug_opens(plane_batch_data_t *d, const plane_t *p,
                            plane_key_t key, unsigned port);

/**
 * @brief A person plugged servos in as the plane says: their ports are no
 *        longer to be checked, and the rows of those ports have the plane's.
 * @param d     The batch.
 * @param p     Its plane.
 * @param ports The ports, bit 0 port 1.
 */
void plane_batch_as_drawn(plane_batch_data_t *d, const plane_t *p,
                          uint16_t ports);

/**
 * @brief The ports on which another servo may be plugged in than the plane
 *        says: those still to be checked, and those where the batch had a
 *        servo that is no longer the position's.
 * @param p The plane.
 * @param d A batch of it.
 * @return Them, bit 0 port 1.
 */
uint16_t plane_batch_replugged(const plane_t *p, const plane_batch_data_t *d);

#ifdef __cplusplus
}
#endif
