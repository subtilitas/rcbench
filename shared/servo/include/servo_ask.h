/**
 * @file
 * @brief What a servo run asks its caller before it writes to the servo:
 *        the first small move, and the servo read held against the one the
 *        caller expects.  LIMIT RUN (servo_limrun.h) and RUDDER AUTO
 *        (servo_rudder_auto.h) share it.  Both asks are off in a zeroed
 *        configuration, and such a run neither moves nor waits for them.
 *
 * The first move (cfg.move).  Before the first session with the servo the
 * run holds PULSE CENTER, takes the angle once it is still, goes
 * SERVO_ASK_MOVE_PCT of the way to PULSE MAX by the ramp, at most
 * SERVO_ASK_MOVE_US, takes the angle again and waits there, the pulse on
 * and every guard of the run acting.  servo_move_seen_t holds the change of
 * the angle: as the run reads it, and with the angle node as the source the
 * change about both of its axes before NODE SIGN, which plane_learn() and
 * plane_move_check() take (plane.h).  An axis too steep to be measured
 * (hinge.h) at one of the two ends is named: its change is no angle.
 *
 * The comparison (cfg.compare).  A run that is to write holds the servo it
 * read against cfg.want and against the maker the label's id names, before
 * its first write.  Nothing different: it goes on without an ask.  Else it
 * waits in the programmer's session, the bench SAFE, with SERVO_DIFF_ bits
 * that name what differs.
 *
 * An ask ends with the caller's answer, go on or end, or with none within
 * SERVO_ASK_MS: the run then ends, every output off.  A STOP and every
 * other end act during an ask as everywhere.  The comparison waits in a
 * session nothing runs in, so an error is not left to the next step of the
 * programmer: a supply lost, tripped or off, the rail under 3.0V in a window
 * (servo_ask_rail_off()), the port lost to the programmer, and on a servo
 * node port a SAFE or an error of the node (servo_node_run.h) end the run at
 * once.
 *
 * What a servo tells of itself: a KST or Chaservo servo its registers and
 * no model or serial number; a Hitec D series servo its model number; a
 * classic Hitec servo its name and, on some, a serial number of 7 digits.
 *
 * KST, Chaservo and Hitec are names or trademarks of their owners; they are
 * used here only to say which servos the runs work with.
 *
 * Pure C, no clock of its own; its millisecond clock wraps at 2^32.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "servo_angle.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief An ask without an answer ends the run after this long, ms. */
#define SERVO_ASK_MS       30000u
/** @brief The first move's share of the way from PULSE CENTER to PULSE
 *         MAX, %. */
#define SERVO_ASK_MOVE_PCT 20u
/** @brief The first move at most, us. */
#define SERVO_ASK_MOVE_US  100u
/** @brief The angle is taken once still this long, and this long after the
 *         ramp's last pulse, ms. */
#define SERVO_ASK_STILL_MS 500u
/** @brief LIMIT RUN's wait for a still angle at most, ms: RUDDER AUTO's
 *         3000ms, 10000ms for the IMU's creep and a window of 3000ms. */
#define SERVO_ASK_WAIT_MS  16000u
/** @brief Bytes of a model's text, "HS-5645MG" or 16 name cells, and its
 *         terminator. */
#define SERVO_IDENT_MODEL  17u
/** @brief Bytes of a servo's own serial number and its terminator. */
#define SERVO_IDENT_UNIT   8u

/** @brief What the servo read differs in: bits. @{ */
#define SERVO_DIFF_ID    0x01u  /**< the servo's own serial number        */
#define SERVO_DIFF_MODEL 0x02u  /**< the maker, the series or the model   */
#define SERVO_DIFF_RANGE 0x04u  /**< the end points, the pulses or the
                                     direction                            */
/** @} */

/** @brief A servo as it tells of itself. */
typedef struct {
    bool     known;            /**< false: nothing, the rest is 0         */
    uint8_t  family;           /**< servo_limrun_family_t                 */
    char     model[SERVO_IDENT_MODEL]; /**< the model; "" not told        */
    char     unit[SERVO_IDENT_UNIT];   /**< its serial number; "" not told */
    bool     range;            /**< the values below are known            */
    uint16_t value[2];         /**< the two end registers, in the run's
                                    travel units                          */
    uint16_t pulse_dus[3];     /**< KST: NEUTRAL, PULSE LOWER and PULSE
                                    UPPER, 0.1us                          */
    bool     reversion;        /**< REVERSION on; Hitec: DIRECTION CCW    */
    uint8_t  drive;            /**< KST: 20k_sel, a drive setting no page
                                    edits, 1 OFF and 2 ON; 0 not told.  Two
                                    servos that differ in it are not alike;
                                    the same says nothing of the model    */
} servo_ident_t;

/** @brief Which ask waits. */
typedef enum {
    SERVO_ASK_NONE = 0,  /**< none                                        */
    SERVO_ASK_MOVE,      /**< the first move: which way did it go         */
    SERVO_ASK_SERVO,     /**< the servo read differs                      */
} servo_ask_kind_t;

/** @brief What a run is to ask; zeroed, nothing. */
typedef struct {
    bool          move;     /**< the first move                           */
    bool          compare;  /**< the servo read against want and the id   */
    servo_ident_t want;     /**< the servo expected; not known, only the
                                 maker the id names is held against it    */
    uint8_t       more[2];  /**< the families tried after the first one,
                                 while no servo answers                   */
    uint8_t       more_n;   /**< how many, 0 to 2                         */
} servo_ask_cfg_t;

/** @brief The first move as measured. */
typedef struct {
    bool     taken;     /**< both angles are in                           */
    uint16_t from_us;   /**< PULSE CENTER, us                             */
    uint16_t to_us;     /**< the pulse it went to, us, toward 2000us      */
    float    deg;       /**< the change of the run's angle, °             */
    bool     axes;      /**< raw_deg holds the angle node's axes          */
    float    raw_deg[2]; /**< the change about X and Y before NODE SIGN, ° */
    uint8_t  steep;     /**< SERVO_NODE_STEEP_ bits: no angle about it     */
} servo_move_seen_t;

/** @brief The asks' state in a run. */
typedef struct {
    uint8_t           kind;     /**< servo_ask_kind_t of the one waiting  */
    uint32_t          from_ms;  /**< since when, ms                       */
    bool              out;      /**< the first move is on its way out     */
    float             deg0;     /**< the angle at PULSE CENTER, °         */
    bool              raw0_ok;  /**< raw0 holds the axes there            */
    float             raw0[2];  /**< the axes there, °                    */
    uint8_t           steep0;   /**< SERVO_NODE_STEEP_ bits there          */
    servo_move_seen_t seen;     /**< the move                             */
    uint8_t           diff;     /**< SERVO_DIFF_ bits                     */
    servo_ident_t     is;       /**< the servo as first read              */
    uint8_t           more_at;  /**< families of cfg.more tried           */
    bool              again;    /**< the LEAVE under way is before the
                                     next family's CONNECT                */
} servo_ask_t;

/**
 * @brief The pulse the first move goes to.
 * @param center_us PULSE CENTER, us.
 * @param max_us    PULSE MAX, us, above it.
 * @return the pulse, us.
 */
uint16_t servo_ask_move_us(uint16_t center_us, uint16_t max_us);

/**
 * @brief The angle at PULSE CENTER, before the move.
 * @param a    The state.
 * @param deg  The run's angle, °.
 * @param axes @p raw holds the angle node's axes.
 * @param raw  The angle about X and Y, °; read only with @p axes.
 * @param steep SERVO_NODE_STEEP_ bits.
 */
void servo_ask_center(servo_ask_t *a, float deg, bool axes,
                      const float raw[2], uint8_t steep);

/**
 * @brief The angle after the move: the change, and the ask waits from here.
 * @param a       The state.
 * @param from_us PULSE CENTER, us.
 * @param to_us   The pulse it went to, us.
 * @param deg     The run's angle, °.
 * @param axes    @p raw holds the angle node's axes.
 * @param raw     The angle about X and Y, °; read only with @p axes.
 * @param steep   SERVO_NODE_STEEP_ bits.
 * @param now_ms  Time, ms.
 */
void servo_ask_moved(servo_ask_t *a, uint16_t from_us, uint16_t to_us,
                     float deg, bool axes, const float raw[2],
                     uint8_t steep, uint32_t now_ms);

/**
 * @brief The run reads the angle node's other axis from here on: the ask's
 *        change and its angle at PULSE CENTER are those of @p axis, which is
 *        0° there.
 * @param a    The state, the first move's ask waiting.
 * @param axis 0 X, 1 Y.
 * @param neg  NODE SIGN negative.
 * @param zero Receives the node's angle about it at PULSE CENTER with the
 *             sign, °: the run's zero.
 * @return false, and nothing changed, without that ask or without the axes,
 *         and for an axis too steep.
 */
bool servo_ask_turn(servo_ask_t *a, uint8_t axis, bool neg, float *zero);

/**
 * @brief The servo read, before the first write: whether the run waits.
 * @param a      The state; diff and is are set.
 * @param c      What the run is to ask.
 * @param id     The label's id; "" for none.
 * @param is     The servo as read.
 * @param now_ms Time, ms.
 * @return true when it differs and c->compare is on: the ask waits.
 */
bool servo_ask_servo(servo_ask_t *a, const servo_ask_cfg_t *c, const char *id,
                     const servo_ident_t *is, uint32_t now_ms);

/**
 * @brief Whether the ask that waits has waited SERVO_ASK_MS.
 * @param a      The state.
 * @param now_ms Time, ms.
 * @return true then; false with none.
 */
bool servo_ask_late(const servo_ask_t *a, uint32_t now_ms);

/**
 * @brief Whether a window shows the servo's rail off while the comparison's
 *        ask waits: the programmer's session is idle then, and nothing of
 *        the run switches the supply.
 * @param a        The state.
 * @param mv       The window's mean of the rail, mV.
 * @param min_mv   Under this it is off, mV.
 * @param taken_ms The window's end, ms.
 * @param win_ms   Its length, ms: one that began before the ask tells
 *                 nothing.
 * @return true then.
 */
bool servo_ask_rail_off(const servo_ask_t *a, uint16_t mv, uint16_t min_mv,
                        uint32_t taken_ms, uint32_t win_ms);

/**
 * @brief What @p is differs in from @p want and from the maker the label's
 *        id names.
 *
 * A text or a drive setting one of the two does not tell is not
 * compared; another drive setting is another model.  The maker is the
 * id's first word: KST or CHASERVO, and HITEC; any other names none.
 *
 * @param id   The label's id, upper case; "" for none.
 * @param want The servo expected; not known compares nothing.
 * @param is   The servo read; not known differs in nothing.
 * @return SERVO_DIFF_ bits.
 */
uint8_t servo_ident_diff(const char *id, const servo_ident_t *want,
                         const servo_ident_t *is);

/**
 * @brief The families in the order a run tries them for a servo whose maker
 *        is not known: the label's maker first, KST before Hitec else, the D
 *        series before the classic one.
 * @param id    The label's id; "" for none.
 * @param order Receives the three, servo_limrun_family_t.
 */
void servo_ident_order(const char *id, uint8_t order[3]);
/**
 * @brief Whether a label's id names a maker the runs know.
 * @param id The id, upper case.
 * @return false for "" and another word.
 */
bool servo_ident_named(const char *id);

#ifdef __cplusplus
}
#endif
