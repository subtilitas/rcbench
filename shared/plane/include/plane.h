/**
 * @file
 * @brief A plane's set-up: its type and counts, the servo positions that
 *        follow from them, and per position the servo, the port, the goals
 *        of RUDDER AUTO, what a run learned and how the last one ended.
 *
 * A type asks for counts (plane_ask()); each count has a range and a
 * default:
 *
 * | Type        | Counts: range (default) | Positions at most |
 * | ----------- | ----------------------- | ----------------- |
 * | GLIDER      | ailerons a wing 1 to 2 (1), flaps a wing 0 to 2 (1), airbrakes a wing 0 to 1 (0), tail cross, T or V (cross) | 12 |
 * | AEROBATICS  | ailerons a wing 1 to 2 (1), elevators 1 to 2 (2), rudders 1 to 2 (1) | 8 |
 * | MOTOR       | ailerons a wing 1 to 2 (1), flaps a wing 0 to 2 (1), elevators 1 to 2 (1), tail cross, T or V (cross) | 11 |
 * | DELTA       | elevons a side 1 to 2 (1), rudders 0 to 2 (0) | 6 |
 * | HELICOPTER  | swash plate servos 3 to 4 (3) | 5 |
 * | SERVOS      | servos 1 to 4 (1), on the table, in no plane | 4 |
 *
 * Every type but SERVOS also asks for 0 to 4 other servos (0).  A glider
 * has 1 elevator and 1 rudder, a motor plane 1 rudder, a helicopter 1 tail
 * servo.  A V tail has 2 surfaces in place of elevator and rudder.
 *
 * A position is named by a key (plane_key_t) that no count changes.  A
 * position a lower count takes away keeps its servo, port, goals and result
 * in the plane_t and has them again when the count goes back up, unless
 * another position was given its servo or its port meanwhile.  Such a
 * hidden position is in no list, blocks nothing and is not in the file
 * (plane_file.h).
 *
 * The keys ascend in the order of a batch: across the wing from the left
 * tip to the right one, then the tail, then servos without a surface, then
 * the rudders.  The angle node measures by gravity and gives no angle about
 * a vertical hinge, so the plane is laid on its side for the rudders; at the
 * end that is done once.
 *
 * An id is at most once in a plane, a port too.  A position without a port
 * is allowed: a servo node has 9 ports and a plane up to 16 positions.
 *
 * Every setter that refuses changes nothing.  Every text in here is for
 * the file, none for a screen: plane_name_t says which text a position has.
 *
 * Bounded memory, no heap, no card access: a plane_t holds PLANE_KEYS (33)
 * positions and takes at most PLANE_BYTES_MAX (2048) bytes.
 *
 * Pure C, no ESP-IDF (Espressif Internet-of-Things Development Framework).
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "servo_id.h"
#include "servo_name.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief Positions a plane shows at most: a glider's 12 and 4 others. */
#define PLANE_SHOWN_MAX 16u
/** @brief Bytes a plane_t takes at most. */
#define PLANE_BYTES_MAX 2048u
/** @brief PROG PORTs of the bench: ports 1 to 4. */
#define PLANE_BENCH_PORTS 4u
/** @brief Ports of a servo node: 1 to 9 for S1 to S9. */
#define PLANE_NODE_PORTS 9u
/** @brief No port. */
#define PLANE_PORT_NONE 0u
/** @brief Bytes of a node's address, "A0:B1:C2:7F:3A:10 P", and its
 *         terminator. */
#define PLANE_ADDR_SIZE 20u
/** @brief Bytes of a node's name of up to 23 characters and its
 *         terminator. */
#define PLANE_NODE_NAME_SIZE 24u
/** @brief The smallest throw, 0.1°. */
#define PLANE_THROW_MIN_DDEG 1u
/** @brief The largest throw, 0.1°: 90.0°. */
#define PLANE_THROW_MAX_DDEG 900u

/** @brief The type of a plane. */
typedef enum {
    PLANE_GLIDER = 0,   /**< glider                                     */
    PLANE_AEROBATICS,   /**< aerobatics plane                           */
    PLANE_MOTOR,        /**< motor plane                                */
    PLANE_DELTA,        /**< delta or flying wing                       */
    PLANE_HELICOPTER,   /**< helicopter                                 */
    PLANE_SERVOS,       /**< SERVOS, NO PLANE: servos on the table      */
    PLANE_TYPE_COUNT
} plane_type_t;

/** @brief What a type is asked. */
typedef enum {
    PLANE_ASK_AILERONS = 0, /**< ailerons a wing                        */
    PLANE_ASK_FLAPS,        /**< flaps a wing                           */
    PLANE_ASK_AIRBRAKES,    /**< airbrakes a wing                       */
    PLANE_ASK_TAIL,         /**< the tail's form, a plane_tail_t        */
    PLANE_ASK_ELEVATORS,    /**< elevator servos                        */
    PLANE_ASK_RUDDERS,      /**< rudder servos                          */
    PLANE_ASK_ELEVONS,      /**< elevons a side                         */
    PLANE_ASK_SWASH,        /**< servos of the swash plate              */
    PLANE_ASK_TAIL_ROTOR,   /**< the helicopter's tail servo; always 1  */
    PLANE_ASK_SERVOS,       /**< servos on the table                    */
    PLANE_ASK_OTHERS,       /**< servos without a surface: throttle,
                                 gear, tow hook                         */
    PLANE_ASK_COUNT
} plane_ask_t;

/** @brief The forms of a tail, the values of PLANE_ASK_TAIL.  Cross and T
 *         have the same positions and another drawing. */
typedef enum {
    PLANE_TAIL_CROSS = 0,   /**< the elevator at the foot of the fin    */
    PLANE_TAIL_T,           /**< the elevator on top of the fin         */
    PLANE_TAIL_V,           /**< 2 surfaces for elevator and rudder     */
} plane_tail_t;

/**
 * @brief The positions, in the order of a batch.
 *
 * Of 2 surfaces a wing, 1 is the outer one and 2 the inner one.  The first
 * elevator and the first rudder are the only one or the left one.  The
 * numbers are not stable across versions; plane_key_text() is.
 */
typedef enum {
    PLANE_K_AILERON_L1 = 0, /**< left aileron, outer                    */
    PLANE_K_AILERON_L2,     /**< left aileron, inner                    */
    PLANE_K_FLAP_L1,        /**< left flap, outer                       */
    PLANE_K_FLAP_L2,        /**< left flap, inner                       */
    PLANE_K_AIRBRAKE_L,     /**< left airbrake                          */
    PLANE_K_AIRBRAKE_R,     /**< right airbrake                         */
    PLANE_K_FLAP_R2,        /**< right flap, inner                      */
    PLANE_K_FLAP_R1,        /**< right flap, outer                      */
    PLANE_K_AILERON_R2,     /**< right aileron, inner                   */
    PLANE_K_AILERON_R1,     /**< right aileron, outer                   */
    PLANE_K_ELEVON_L1,      /**< left elevon, outer                     */
    PLANE_K_ELEVON_L2,      /**< left elevon, inner                     */
    PLANE_K_ELEVON_R2,      /**< right elevon, inner                    */
    PLANE_K_ELEVON_R1,      /**< right elevon, outer                    */
    PLANE_K_VTAIL_L,        /**< V tail, left                           */
    PLANE_K_VTAIL_R,        /**< V tail, right                          */
    PLANE_K_ELEVATOR_1,     /**< the elevator, or the left one of 2     */
    PLANE_K_ELEVATOR_2,     /**< the right one of 2 elevators           */
    PLANE_K_SERVO_1,        /**< servo 1 on the table                   */
    PLANE_K_SERVO_2,        /**< servo 2 on the table                   */
    PLANE_K_SERVO_3,        /**< servo 3 on the table                   */
    PLANE_K_SERVO_4,        /**< servo 4 on the table                   */
    PLANE_K_SWASH_1,        /**< swash plate servo 1                    */
    PLANE_K_SWASH_2,        /**< swash plate servo 2                    */
    PLANE_K_SWASH_3,        /**< swash plate servo 3                    */
    PLANE_K_SWASH_4,        /**< swash plate servo 4                    */
    PLANE_K_TAIL_ROTOR,     /**< the helicopter's tail servo            */
    PLANE_K_OTHER_1,        /**< other servo 1                          */
    PLANE_K_OTHER_2,        /**< other servo 2                          */
    PLANE_K_OTHER_3,        /**< other servo 3                          */
    PLANE_K_OTHER_4,        /**< other servo 4                          */
    PLANE_K_RUDDER_1,       /**< the rudder, or the left one of 2       */
    PLANE_K_RUDDER_2,       /**< the right one of 2 rudders             */
    PLANE_KEYS,             /**< how many positions there are           */
    PLANE_K_NONE = PLANE_KEYS /**< no position                          */
} plane_key_t;

/** @brief The kind of surface at a position. */
typedef enum {
    PLANE_KIND_AILERON = 0, /**< aileron                                */
    PLANE_KIND_FLAP,        /**< flap                                   */
    PLANE_KIND_AIRBRAKE,    /**< airbrake                               */
    PLANE_KIND_ELEVON,      /**< elevon                                 */
    PLANE_KIND_VTAIL,       /**< a surface of a V tail                  */
    PLANE_KIND_ELEVATOR,    /**< elevator                               */
    PLANE_KIND_SERVO,       /**< a servo on the table                   */
    PLANE_KIND_SWASH,       /**< swash plate                            */
    PLANE_KIND_TAIL_ROTOR,  /**< tail rotor                             */
    PLANE_KIND_OTHER,       /**< no surface: throttle, gear, tow hook   */
    PLANE_KIND_RUDDER,      /**< rudder                                 */
} plane_kind_t;

/** @brief The side of a position, seen in the direction of flight. */
typedef enum {
    PLANE_SIDE_NONE = 0,    /**< on neither side                        */
    PLANE_SIDE_LEFT,        /**< left                                   */
    PLANE_SIDE_RIGHT,       /**< right                                  */
} plane_side_t;

/** @brief Which text a position has on a screen; the interface maps each to
 *         its words.  A name depends on the counts: the only aileron of the
 *         left wing is AILERON_L, with a second one it is AILERON_OUTER_L. */
typedef enum {
    PLANE_NAME_AILERON_L = 0,    /**< the left wing's only aileron      */
    PLANE_NAME_AILERON_R,        /**< the right wing's only aileron     */
    PLANE_NAME_AILERON_OUTER_L,  /**< left, outer of 2                  */
    PLANE_NAME_AILERON_OUTER_R,  /**< right, outer of 2                 */
    PLANE_NAME_AILERON_INNER_L,  /**< left, inner of 2                  */
    PLANE_NAME_AILERON_INNER_R,  /**< right, inner of 2                 */
    PLANE_NAME_FLAP_L,           /**< the left wing's only flap         */
    PLANE_NAME_FLAP_R,           /**< the right wing's only flap        */
    PLANE_NAME_FLAP_OUTER_L,     /**< left, outer of 2                  */
    PLANE_NAME_FLAP_OUTER_R,     /**< right, outer of 2                 */
    PLANE_NAME_FLAP_INNER_L,     /**< left, inner of 2                  */
    PLANE_NAME_FLAP_INNER_R,     /**< right, inner of 2                 */
    PLANE_NAME_AIRBRAKE_L,       /**< left airbrake                     */
    PLANE_NAME_AIRBRAKE_R,       /**< right airbrake                    */
    PLANE_NAME_ELEVON_L,         /**< the left side's only elevon       */
    PLANE_NAME_ELEVON_R,         /**< the right side's only elevon      */
    PLANE_NAME_ELEVON_OUTER_L,   /**< left, outer of 2                  */
    PLANE_NAME_ELEVON_OUTER_R,   /**< right, outer of 2                 */
    PLANE_NAME_ELEVON_INNER_L,   /**< left, inner of 2                  */
    PLANE_NAME_ELEVON_INNER_R,   /**< right, inner of 2                 */
    PLANE_NAME_VTAIL_L,          /**< V tail, left                      */
    PLANE_NAME_VTAIL_R,          /**< V tail, right                     */
    PLANE_NAME_ELEVATOR,         /**< the only elevator                 */
    PLANE_NAME_ELEVATOR_L,       /**< left of 2                         */
    PLANE_NAME_ELEVATOR_R,       /**< right of 2                        */
    PLANE_NAME_RUDDER,           /**< the only rudder                   */
    PLANE_NAME_RUDDER_L,         /**< left of 2                         */
    PLANE_NAME_RUDDER_R,         /**< right of 2                        */
    PLANE_NAME_SWASH_1,          /**< swash plate servo 1               */
    PLANE_NAME_SWASH_2,          /**< swash plate servo 2               */
    PLANE_NAME_SWASH_3,          /**< swash plate servo 3               */
    PLANE_NAME_SWASH_4,          /**< swash plate servo 4               */
    PLANE_NAME_TAIL_ROTOR,       /**< the helicopter's tail servo       */
    PLANE_NAME_SERVO_1,          /**< servo 1 on the table              */
    PLANE_NAME_SERVO_2,          /**< servo 2 on the table              */
    PLANE_NAME_SERVO_3,          /**< servo 3 on the table              */
    PLANE_NAME_SERVO_4,          /**< servo 4 on the table              */
    PLANE_NAME_OTHER_1,          /**< other servo 1                     */
    PLANE_NAME_OTHER_2,          /**< other servo 2                     */
    PLANE_NAME_OTHER_3,          /**< other servo 3                     */
    PLANE_NAME_OTHER_4,          /**< other servo 4                     */
    PLANE_NAME_COUNT
} plane_name_t;

/** @brief What a position is, by the plane's type and counts. */
typedef struct {
    plane_kind_t kind;     /**< the kind of surface                     */
    plane_side_t side;     /**< its side; NONE for a single one         */
    plane_name_t name;     /**< which text it has                       */
    plane_key_t  partner;  /**< its counterpart on the other side;
                                PLANE_K_NONE without one                */
    bool         hinge;    /**< the angle node measures here; false for a
                                helicopter's and the other servos: LIMIT
                                RUN and TEST only                       */
    bool         vertical; /**< a vertical hinge: the plane lies on its
                                side for the angle                      */
} plane_pos_info_t;

/** @brief Where a plane's ports are. */
typedef enum {
    PLANE_ON_BENCH = 0,    /**< PROG PORT 1 to 4 of the bench           */
    PLANE_ON_NODE,         /**< S1 to S9 of a servo node                */
} plane_target_t;

/** @brief How the last run at a position ended. */
typedef enum {
    PLANE_OPEN = 0,        /**< no result yet                           */
    PLANE_PASSED,          /**< passed                                  */
    PLANE_FAILED,          /**< failed                                  */
    PLANE_SKIPPED,         /**< skipped by the operator                 */
    PLANE_STATE_COUNT
} plane_state_t;

/** @brief Which of the 2 throws of plane_goals_t. */
enum {
    PLANE_THROW_UP = 0,    /**< up; on a vertical hinge to the left     */
    PLANE_THROW_DOWN = 1,  /**< down; on a vertical hinge to the right  */
};

/**
 * @brief What RUDDER AUTO is to reach.
 *
 * The throws are the surface's directions, not the servo's: the servo of
 * the right wing is often mounted mirrored, so 1000us can be up on one side
 * and down on the other.  plane_learned_t says which one 1000us gives, and
 * with it servo_rauto_cfg_t's target_deg[].
 */
typedef struct {
    uint16_t throw_ddeg[2]; /**< by PLANE_THROW_UP and _DOWN, 0.1°,
                                 PLANE_THROW_MIN_DDEG to _MAX_DDEG       */
    uint8_t  reserve_pct;   /**< RESERVE, %, 0 to SERVO_RAUTO_MARGIN_MAX
                                 (50); a Hitec servo's run takes 0 only  */
    uint8_t  tol_ddeg;      /**< TOLERANCE, 0.1°, SERVO_RAUTO_TOL_MIN_DDEG
                                 (0.1°) to _MAX_DDEG (5.0°)              */
} plane_goals_t;

/** @brief What the first good run at a position showed. */
typedef struct {
    bool    known;      /**< false: nothing yet, the rest is 0           */
    uint8_t axis;       /**< NODE AXIS: 0 X, 1 Y                         */
    bool    neg;        /**< NODE SIGN negative                          */
    uint8_t at_1000us;  /**< the throw a pulse of 1000us gives:
                             PLANE_THROW_UP or PLANE_THROW_DOWN          */
} plane_learned_t;

/** @brief One position as the plane holds it.  Read it with plane_pos();
 *         write it with the setters only. */
typedef struct {
    char            servo[SERVO_ID_SIZE];  /**< the id, upper case; "" none */
    char            run[SERVO_NAME_SIZE];  /**< the last run's CSV in the
                                                servo's folder; "" none     */
    uint8_t         port;                  /**< from 1; PLANE_PORT_NONE     */
    uint8_t         state;                 /**< a plane_state_t             */
    bool            own_goals;             /**< goals holds its own         */
    plane_goals_t   goals;                 /**< see plane_goals()           */
    plane_learned_t learned;               /**< axis, sign and direction    */
} plane_pos_t;

/** @brief A plane.  plane_init() starts one; the members are for reading. */
typedef struct {
    uint8_t     type;                    /**< a plane_type_t              */
    uint8_t     target;                  /**< a plane_target_t            */
    uint8_t     count[PLANE_ASK_COUNT];  /**< by plane_ask_t              */
    char        node_addr[PLANE_ADDR_SIZE]; /**< the node's Bluetooth
                                              address and its type; "" on
                                              the bench                   */
    char        node_name[PLANE_NODE_NAME_SIZE]; /**< its name as last
                                              seen; "" for none           */
    plane_pos_t pos[PLANE_KEYS];         /**< by plane_key_t, the hidden
                                              ones too                    */
} plane_t;

/** @brief Why a call is refused.  The numbers are stable. */
typedef enum {
    PLANE_OK = 0,
    PLANE_ERR_ARG = 1,       /**< a NULL, or an enum out of range        */
    PLANE_ERR_ASK = 2,       /**< the type does not ask for this count   */
    PLANE_ERR_COUNT = 3,     /**< a count outside its range              */
    PLANE_ERR_POSITION = 4,  /**< the plane has no such position         */
    PLANE_ERR_SERVO = 5,     /**< no id (servo_id_why())                 */
    PLANE_ERR_SERVO_TAKEN = 6, /**< another position has the servo       */
    PLANE_ERR_PORT = 7,      /**< the target has no such port            */
    PLANE_ERR_PORT_TAKEN = 8, /**< another position has the port         */
    PLANE_ERR_ADDR = 9,      /**< no node address                        */
    PLANE_ERR_NODE_NAME = 10, /**< a node's name out of its characters or
                                  too long                               */
    PLANE_ERR_NO_HINGE = 11, /**< goals or an axis where the angle node
                                  has no hinge                           */
    PLANE_ERR_THROW = 12,    /**< a throw outside 0.1° to 90.0°          */
    PLANE_ERR_RESERVE = 13,  /**< a reserve over 50%                     */
    PLANE_ERR_TOLERANCE = 14, /**< a tolerance outside 0.1° to 5.0°      */
    PLANE_ERR_THROW_SMALL = 15, /**< a throw not above twice the tolerance
                                  (servo_rauto_goals_ok())               */
    PLANE_ERR_NO_SERVO = 16, /**< a result or an axis without a servo    */
    PLANE_ERR_RUN = 17,      /**< no name of a LIMIT RUN's, a RUDDER
                                  AUTO's or an AUTOMATIC TEST's CSV      */
} plane_err_t;

/** @brief The range of a count. */
typedef struct {
    uint8_t min;   /**< the smallest */
    uint8_t max;   /**< the largest  */
    uint8_t def;   /**< the default  */
} plane_range_t;

/**
 * @brief Start a plane: the type's default counts, the bench as target, no
 *        servo, no port, no goals.
 * @param p    The plane.
 * @param type Its type.
 * @return PLANE_OK, or PLANE_ERR_ARG with @p p unchanged.
 */
plane_err_t plane_init(plane_t *p, plane_type_t type);

/**
 * @brief The range of @p ask for @p type.
 * @param type The type.
 * @param ask  The count.
 * @param r    Receives the range; NULL for none.  Left as it was when false.
 * @return true when a person is asked: the range holds more than one value.
 */
bool plane_ask(plane_type_t type, plane_ask_t ask, plane_range_t *r);

/**
 * @brief Whether @p ask changes the plane's positions as it stands: asked for
 *        its type, and neither elevators nor rudders of a V tail.
 * @param p   The plane.
 * @param ask The count.
 * @return true for a question to show.
 */
bool plane_asks(const plane_t *p, plane_ask_t ask);

/**
 * @brief Set a count.  Positions it takes away are hidden with what they
 *        hold; positions it adds have what they held.
 * @param p     The plane.
 * @param ask   The count; elevators and rudders are taken with a V tail too.
 * @param value The value; a plane_tail_t for PLANE_ASK_TAIL.
 * @return PLANE_OK, PLANE_ERR_ARG, PLANE_ERR_ASK or PLANE_ERR_COUNT.
 */
plane_err_t plane_set_count(plane_t *p, plane_ask_t ask, unsigned value);

/**
 * @brief The plane's positions in the order of a batch, those on a vertical
 *        hinge last.
 * @param p    The plane.
 * @param keys Receives them; NULL to count.
 * @return How many: 1 to PLANE_SHOWN_MAX; 0 for a NULL @p p.
 */
size_t plane_list(const plane_t *p, plane_key_t keys[PLANE_SHOWN_MAX]);

/**
 * @brief What position @p key is.
 * @param p    The plane.
 * @param key  The position.
 * @param info Receives it; NULL for none.  Left as it was when false.
 * @return Whether the plane has the position.
 */
bool plane_pos_info(const plane_t *p, plane_key_t key, plane_pos_info_t *info);

/**
 * @brief What position @p key holds.
 * @param p   The plane.
 * @param key The position.
 * @return Inside @p p; NULL for a position the plane does not have.
 */
const plane_pos_t *plane_pos(const plane_t *p, plane_key_t key);

/**
 * @brief A position's text in the file, such as "aileron_l1".  Stable across
 *        versions.
 * @param key The position.
 * @return The text; "" out of range.  Never NULL.
 */
const char *plane_key_text(plane_key_t key);

/**
 * @brief Take the bench as target.  From a node every port is taken off,
 *        those of hidden positions too: S1 is not PROG PORT 1.
 * @param p The plane.
 * @return PLANE_OK or PLANE_ERR_ARG.
 */
plane_err_t plane_set_bench(plane_t *p);

/**
 * @brief Take a servo node as target.  From the bench every port is taken
 *        off, as in plane_set_bench(); from another node the ports stay, so
 *        a replaced node keeps the wiring.
 * @param p    The plane.
 * @param addr The node's address and type, "A0:B1:C2:7F:3A:10 P"
 *             (bleu_addr_parse()); kept in upper case.
 * @param name Its name, for a person to read: up to 23 characters of A-Z,
 *             a-z, 0-9, space, "-", "_" and ".", no space at either end;
 *             "" for none.
 * @return PLANE_OK, PLANE_ERR_ARG, PLANE_ERR_ADDR or PLANE_ERR_NODE_NAME.
 */
plane_err_t plane_set_node(plane_t *p, const char *addr, const char *name);

/**
 * @brief How many ports the target has.
 * @param p The plane.
 * @return PLANE_BENCH_PORTS or PLANE_NODE_PORTS; 0 for NULL.
 */
unsigned plane_ports(const plane_t *p);

/**
 * @brief The position that has port @p port.
 * @param p    The plane.
 * @param port The port, from 1.
 * @return PLANE_K_NONE for a free port, PLANE_PORT_NONE and NULL.
 */
plane_key_t plane_port_owner(const plane_t *p, unsigned port);

/**
 * @brief Give a position its servo.  Another servo than before starts open:
 *        no result, no run, nothing learned.  Port and goals stay.
 * @param p   The plane.
 * @param key The position.
 * @param id  The id, any case (servo_id.h); "" takes the servo off.
 * @param who Receives the position that has the servo, for
 *            PLANE_ERR_SERVO_TAKEN, else PLANE_K_NONE; NULL for none.
 * @return PLANE_OK, PLANE_ERR_ARG, PLANE_ERR_POSITION, PLANE_ERR_SERVO or
 *         PLANE_ERR_SERVO_TAKEN.
 */
plane_err_t plane_set_servo(plane_t *p, plane_key_t key, const char *id,
                            plane_key_t *who);

/**
 * @brief Give a position its port.
 * @param p    The plane.
 * @param key  The position.
 * @param port 1 to plane_ports(); PLANE_PORT_NONE takes the port off.
 * @param who  Receives the position that has the port, for
 *             PLANE_ERR_PORT_TAKEN, else PLANE_K_NONE; NULL for none.
 * @return PLANE_OK, PLANE_ERR_ARG, PLANE_ERR_POSITION, PLANE_ERR_PORT or
 *         PLANE_ERR_PORT_TAKEN.
 */
plane_err_t plane_set_port(plane_t *p, plane_key_t key, unsigned port,
                           plane_key_t *who);

/**
 * @brief Whether goals are ones RUDDER AUTO takes.
 * @param g The goals.
 * @return PLANE_OK, PLANE_ERR_ARG, PLANE_ERR_THROW, PLANE_ERR_RESERVE,
 *         PLANE_ERR_TOLERANCE or PLANE_ERR_THROW_SMALL.
 */
plane_err_t plane_goals_check(const plane_goals_t *g);

/**
 * @brief Give a position goals of its own.  Its left or right partner has
 *        the same ones until it is given its own.
 * @param p   The plane.
 * @param key The position.
 * @param g   The goals; NULL takes its own off, and it follows its partner.
 * @return PLANE_OK, PLANE_ERR_ARG, PLANE_ERR_POSITION, PLANE_ERR_NO_HINGE
 *         or an answer of plane_goals_check().
 */
plane_err_t plane_set_goals(plane_t *p, plane_key_t key,
                            const plane_goals_t *g);

/**
 * @brief The goals of a position: its own, else its partner's own.
 * @param p   The plane.
 * @param key The position.
 * @param g   Receives them; NULL for none.  Left as it was when false.
 * @return false while neither side has goals, and for a position the plane
 *         does not have.
 */
bool plane_goals(const plane_t *p, plane_key_t key, plane_goals_t *g);

/**
 * @brief Keep what a run showed at a position.
 * @param p   The plane.
 * @param key The position.
 * @param l   What it showed; NULL or one not known forgets it.
 * @return PLANE_OK, PLANE_ERR_ARG for an axis or a throw over 1,
 *         PLANE_ERR_POSITION, PLANE_ERR_NO_HINGE or PLANE_ERR_NO_SERVO.
 */
plane_err_t plane_set_learned(plane_t *p, plane_key_t key,
                              const plane_learned_t *l);

/**
 * @brief Keep how a run at a position ended.
 * @param p     The plane.
 * @param key   The position.
 * @param state The result; OPEN and SKIPPED need no servo.
 * @param run   The run's CSV in the servo's folder, "rudder auto_007.csv",
 *              any case (servo_run_parse()); "" for none; NULL keeps the
 *              last one.
 * @return PLANE_OK, PLANE_ERR_ARG, PLANE_ERR_POSITION, PLANE_ERR_NO_SERVO
 *         or PLANE_ERR_RUN.
 */
plane_err_t plane_set_result(plane_t *p, plane_key_t key, plane_state_t state,
                             const char *run);

#ifdef __cplusplus
}
#endif
