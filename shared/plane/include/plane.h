/**
 * @file
 * @brief A plane's set-up: its type and counts, the servo positions that
 *        follow from them, RUDDER AUTO's goals per group of surfaces, and
 *        per position the servo, the port, its directions and how the last
 *        run ended.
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
 * position a lower count takes away keeps its servo, port, name and result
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
 * The goals belong to a group (plane_group_t): all ailerons, all flaps, both
 * sides.  They are entered once and hold for every position of the group; no
 * side has goals of its own, and no count changes them.  Of a V tail, up and
 * down are those of each surface: mixing elevator and rudder is the
 * transmitter's.
 *
 * A batch is one kind of run over the plane's servos (plane_start_batch()).
 * The plane keeps the kind and the batch's number; the state of a position
 * is that batch's.  After an interruption it goes on at
 * plane_next_open().
 *
 * What a run takes from the plane: the id, the port, the goals, the supply,
 * the surface's length and what was learned.  What it does not: the servo's
 * family is read from the servo, and PULSE CENTER, PULSE MIN, PULSE MAX and
 * the limits of LIMIT RUN and TEST are the bench's settings.
 *
 * RUDDER AUTO wants 2 end pulses on opposite sides of the zero, each more
 * than twice the tolerance from it.  A surface that moves one way only, as
 * many airbrakes and some flaps do, does not fit it; its position has a
 * hinge all the same (plane_pos_info_t), since the plane does not know how
 * the surface is built.
 *
 * An id is at most once in a plane, a port too.  A position without a port
 * is allowed: a servo node has 9 ports and a plane up to 16 positions.
 *
 * Every setter that refuses changes nothing.  Every text in here is for
 * the file, none for a screen: plane_name_t says which text a position has.
 *
 * Bounded memory, no heap, no card access: a plane_t holds PLANE_KEYS (33)
 * positions and takes at most PLANE_BYTES_MAX (2816) bytes.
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
#include "servo_range.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief Positions a plane shows at most: a glider's 12 and 4 others. */
#define PLANE_SHOWN_MAX 16u
/** @brief Groups a plane shows at most: a glider's 5. */
#define PLANE_GROUPS_MAX 5u
/** @brief Bytes a plane_t takes at most. */
#define PLANE_BYTES_MAX 2816u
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
/** @brief The smallest throw, 0.1°: 0.5°, RUDDER AUTO's. */
#define PLANE_THROW_MIN_DDEG SERVO_RANGE_THROW_MIN_DDEG
/** @brief The largest throw, 0.1°: 90.0°. */
#define PLANE_THROW_MAX_DDEG SERVO_RANGE_THROW_MAX_DDEG

/** @brief A servo's supply, 0.1V: 4.8V to 8.4V, of which TEST's steps are
 *         taken: 4.8V, 6.0V, 7.4V and 8.4V (servo_range_step_ok()). */
#define PLANE_SUPPLY_MIN_DV 48u
#define PLANE_SUPPLY_MAX_DV 84u   /**< 8.4V */
/** @brief The shortest surface with a length, mm, as RUDDER AUTO's. */
#define PLANE_LENGTH_MIN_MM SERVO_RANGE_LENGTH_MIN_MM
/** @brief The longest surface, mm. */
#define PLANE_LENGTH_MAX_MM SERVO_RANGE_LENGTH_MAX_MM
/** @brief Bytes of a position's free name of up to 23 bytes and its
 *         terminator. */
#define PLANE_POS_NAME_SIZE 24u
/** @brief The last number of a batch, batch_999.csv; the first is 0. */
#define PLANE_BATCH_LAST 999u
/** @brief A move under this shows no direction, °: the angle source's noise
 *         and a servo's play stay below it. */
#define PLANE_MOVE_MIN_DEG 1.0f
/** @brief The hinge line off the node's nearer edge from which the node sits
 *         askew, °: next to 45° it is not sure which edge is meant. */
#define PLANE_ASKEW_DEG 27.0f
/** @brief The hinge line over level at most, °: gravity across it is 0.50g
 *         there, and the noise of its angle twice that of a level one. */
#define PLANE_STEEP_DEG 60.0f
/** @brief The node off level at most for a run to start, °: the hinge line and
 *         the surface together (READY). */
#define PLANE_TILT_DEG 60.0f
/** @brief Gravity across the node's face at least over the whole way of a run,
 *         g, 86° off level: nearer to upright its two angles do not tell
 *         gravity's direction (hinge_gravity()). */
#define PLANE_FACE_MIN_G 0.07f

/**
 * @brief The least gravity across the node's face, g, that plane_turn_room()
 *        leaves.  The servo is read by then and its reach known to 1.3% of it
 *        (calculated, the node's noise in the first move): at a level hinge
 *        0.06g is 0.57° before the 0.05g under which the node gives no
 *        gravity (hinge_gravity()).
 */
#define PLANE_FACE_ROOM_G 0.06f
/** @brief A throw is off by the hinge line's error at most by this share of
 *         it, %, at 95%. */
#define PLANE_LINE_PCT 1.0f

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

/** @brief The groups that share their goals, in the order of a batch.  In a
 *         plane of type SERVOS each servo is a group of its own.  A
 *         helicopter's and the other servos are in none. */
typedef enum {
    PLANE_G_AILERONS = 0,   /**< all ailerons, 1 or 2 a wing            */
    PLANE_G_FLAPS,          /**< all flaps                              */
    PLANE_G_AIRBRAKES,      /**< both airbrakes                         */
    PLANE_G_ELEVONS,        /**< all elevons                            */
    PLANE_G_VTAIL,          /**< both surfaces of a V tail              */
    PLANE_G_ELEVATORS,      /**< 1 or 2 elevators                       */
    PLANE_G_SERVO_1,        /**< servo 1 on the table                   */
    PLANE_G_SERVO_2,        /**< servo 2 on the table                   */
    PLANE_G_SERVO_3,        /**< servo 3 on the table                   */
    PLANE_G_SERVO_4,        /**< servo 4 on the table                   */
    PLANE_G_RUDDERS,        /**< 1 or 2 rudders                         */
    PLANE_GROUPS,           /**< how many groups there are              */
    PLANE_G_NONE = PLANE_GROUPS /**< no group: no hinge, no goals       */
} plane_group_t;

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
    plane_key_t  partner;  /**< its counterpart on the other side, for a
                                summary that compares the two;
                                PLANE_K_NONE without one                */
    plane_group_t group;   /**< whose goals it has; NONE without hinge  */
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

/** @brief The kind of run of a batch. */
typedef enum {
    PLANE_RUN_NONE = 0,    /**< no batch yet                            */
    PLANE_RUN_RUDDER_AUTO, /**< RUDDER AUTO                             */
    PLANE_RUN_LIMIT_RUN,   /**< LIMIT RUN                               */
    PLANE_RUN_TEST,        /**< AUTOMATIC TEST                          */
    PLANE_RUN_COUNT
} plane_run_t;

/** @brief How a position stands in the plane's batch. */
typedef enum {
    PLANE_OPEN = 0,        /**< no result yet                           */
    PLANE_PASSED,          /**< passed                                  */
    PLANE_FAILED,          /**< failed                                  */
    PLANE_SKIPPED,         /**< skipped by the operator                 */
    PLANE_FREE,            /**< LIMIT RUN, search only: neither end binds */
    PLANE_BINDS,           /**< the same: an end binds; a finding, not a
                                pass                                    */
    PLANE_STATE_COUNT
} plane_state_t;

/** @brief Which of the 2 throws of plane_goals_t. */
enum {
    PLANE_THROW_UP = 0,    /**< up; on a vertical hinge to the left     */
    PLANE_THROW_DOWN = 1,  /**< down; on a vertical hinge to the right  */
};

/**
 * @brief What RUDDER AUTO is to reach at every position of a group.
 *
 * The throws are the surface's directions, not the servo's: the servo of
 * the right wing is often mounted mirrored, so 1000us can be up on one side
 * and down on the other.  plane_learned_t says which one 1000us gives, and
 * plane_rauto_targets() turns both into servo_rauto_cfg_t's target_deg[].
 */
typedef struct {
    uint16_t throw_ddeg[2]; /**< by PLANE_THROW_UP and _DOWN, 0.1°,
                                 PLANE_THROW_MIN_DDEG to _MAX_DDEG       */
    uint8_t  reserve_pct;   /**< RESERVE, %, 0 to SERVO_RAUTO_MARGIN_MAX
                                 (50); a Hitec servo's run takes 0 only  */
    uint8_t  tol_ddeg;      /**< TOLERANCE, 0.1°, SERVO_RAUTO_TOL_MIN_DDEG
                                 (0.1°) to _MAX_DDEG (5.0°)              */
    uint16_t length_mm;     /**< the surface's length from the hinge to the
                                 trailing edge, mm, PLANE_LENGTH_MIN_MM to
                                 PLANE_LENGTH_MAX_MM; 0 for no mm in the
                                 report                                  */
} plane_goals_t;

/**
 * @brief How the angle and the pulse stand to the surface's directions.
 *
 * The angle after NODE AXIS and NODE SIGN is positive for PLANE_THROW_UP:
 * up, on a rudder to the left.  No run can tell which way is up: the node
 * can be clipped on either way round.  A person says it once per position,
 * after the first small move, and plane_learn() makes the pair of sign and
 * direction from the answer.  Every later run holds its first move against
 * the pair (plane_move_check()) before it writes anything to the servo.
 */
typedef struct {
    bool    known;      /**< false: nothing yet, the rest is 0           */
    uint8_t axis;       /**< NODE AXIS: 0 X, 1 Y                         */
    bool    neg;        /**< NODE SIGN negative: the node's angle falls
                             when the surface goes up                     */
    uint8_t at_1000us;  /**< the throw a pulse of 1000us gives:
                             PLANE_THROW_UP or PLANE_THROW_DOWN          */
} plane_learned_t;

/** @brief What plane_move_check() says of a run's first move. */
typedef enum {
    PLANE_MOVE_OK = 0,     /**< as stored: the run may go on              */
    PLANE_MOVE_UNKNOWN,    /**< nothing is stored: ask the person         */
    PLANE_MOVE_SMALL,      /**< under PLANE_MOVE_MIN_DEG: the node is not
                                on this surface, or the servo stands      */
    PLANE_MOVE_AXIS,       /**< the angle moved about the other axis      */
    PLANE_MOVE_DIRECTION,  /**< the other way: the node is clipped on
                                turned round, or the servo is reversed    */
    PLANE_MOVE_STEEP,      /**< the surface is too steep to be measured   */
    PLANE_MOVE_ASKEW_NODE, /**< no axis of the node lies along the hinge  */
} plane_move_t;

/** @brief One position as the plane holds it.  Read it with plane_pos();
 *         write it with the setters only. */
typedef struct {
    char            servo[SERVO_ID_SIZE];  /**< the id, upper case; "" none */
    char            run[SERVO_NAME_SIZE];  /**< the last run's CSV in the
                                                servo's folder; "" none     */
    char            name[PLANE_POS_NAME_SIZE]; /**< a person's own name for
                                                the position; "" none       */
    uint8_t         supply_dv;             /**< the servo's supply, 0.1V;
                                                0: the bench's setting      */
    uint8_t         port;                  /**< from 1; PLANE_PORT_NONE     */
    uint8_t         state;                 /**< a plane_state_t, of the
                                                plane's batch               */
    plane_learned_t learned;               /**< see plane_learned_t         */
} plane_pos_t;

/** @brief A plane.  plane_init() starts one; the members are for reading. */
typedef struct {
    uint8_t     type;                    /**< a plane_type_t              */
    uint8_t     target;                  /**< a plane_target_t            */
    uint8_t     count[PLANE_ASK_COUNT];  /**< by plane_ask_t              */
    uint8_t     run;                     /**< the batch's plane_run_t     */
    uint16_t    batch;                   /**< the batch's number, 0 to
                                              PLANE_BATCH_LAST; 0 with
                                              PLANE_RUN_NONE              */
    char        node_addr[PLANE_ADDR_SIZE]; /**< the node's Bluetooth
                                              address and its type; "" on
                                              the bench                   */
    char        node_name[PLANE_NODE_NAME_SIZE]; /**< its name as last
                                              seen; "" for none           */
    plane_goals_t goals[PLANE_GROUPS];   /**< by plane_group_t; throws of 0
                                              for a group without         */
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
    PLANE_ERR_NO_HINGE = 11, /**< an axis where the angle node has no
                                  hinge                                  */
    PLANE_ERR_THROW = 12,    /**< a throw outside 0.5° to 90.0°          */
    PLANE_ERR_RESERVE = 13,  /**< a reserve over 50%                     */
    PLANE_ERR_TOLERANCE = 14, /**< a tolerance outside 0.1° to 5.0°      */
    PLANE_ERR_THROW_SMALL = 15, /**< a throw not above twice the tolerance
                                  (servo_rauto_goals_ok())               */
    PLANE_ERR_NO_SERVO = 16, /**< a result or an axis without a servo    */
    PLANE_ERR_RUN = 17,      /**< no name of a LIMIT RUN's, a RUDDER
                                  AUTO's or an AUTOMATIC TEST's CSV, or
                                  passed or failed with another kind of
                                  run than the batch's                   */
    PLANE_ERR_NO_BATCH = 18, /**< passed or failed without a batch       */
    PLANE_ERR_BATCH = 19,    /**< a batch's number over PLANE_BATCH_LAST */
    PLANE_ERR_SUPPLY = 20,   /**< a supply that is no step of TEST      */
    PLANE_ERR_LENGTH = 21,   /**< a length not 0 and not 10mm to 500mm */
    PLANE_ERR_NAME = 22,     /**< a position's name of characters it does
                                  not take, or too long                  */
    PLANE_ERR_GROUP = 23,    /**< the plane has no such group            */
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
 *        The goals of the groups stay, those of a group without a position
 *        left too.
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
 * @brief A type's word in the files, "glider".
 * @param type The type.
 * @return It; "" out of range.
 */
const char *plane_type_text(plane_type_t type);

/**
 * @brief Take the bench as target.  From a node every port is taken off,
 *        those of hidden positions too: S1 is not PROG PORT 1.  Results
 *        stay: they are the servo's, wherever it is plugged.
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
 *        no result, no run, nothing learned, and the bench's supply, since a
 *        voltage is one servo's.  Port and name stay.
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
 * @brief Give a position its port.  Its result stays.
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
 *         PLANE_ERR_TOLERANCE, PLANE_ERR_THROW_SMALL or PLANE_ERR_LENGTH.
 */
plane_err_t plane_goals_check(const plane_goals_t *g);

/**
 * @brief The group a position is in, whatever the plane.
 * @param key The position.
 * @return PLANE_G_NONE for a position without a hinge and out of range.
 */
plane_group_t plane_group(plane_key_t key);

/**
 * @brief The groups of the plane's positions, in the order of a batch.
 * @param p    The plane.
 * @param list Receives them; NULL to count.
 * @return How many: 0 (a helicopter, NULL) to PLANE_GROUPS_MAX.
 */
size_t plane_groups(const plane_t *p, plane_group_t list[PLANE_GROUPS_MAX]);

/**
 * @brief What the plane keeps for positions its counts hide: a file has no
 *        place for it, so a save loses it.
 * @param p      The plane.
 * @param places Receives the hidden positions with an id, a port or a name;
 *               may be NULL.
 * @param groups Receives the hidden groups with goals; may be NULL.
 * @return true when there is any.
 */
bool plane_hidden(const plane_t *p, unsigned *places, unsigned *groups);

/**
 * @brief Take what plane_hidden() counts out of the plane.
 * @param p The plane; NULL does nothing.
 */
void plane_drop_hidden(plane_t *p);

/**
 * @brief A group's text in the file, such as "ailerons".  Stable across
 *        versions.
 * @param group The group.
 * @return The text; "" out of range.  Never NULL.
 */
const char *plane_group_text(plane_group_t group);

/**
 * @brief Give a group its goals.
 *
 * In a batch of RUDDER AUTO every position of the group that passed or
 * failed is open again, the hidden ones too; its run's file stays named.
 * Goals of the same throws, reserve and tolerance open nothing: a length
 * changes the mm of a report, not what was measured.  Results of LIMIT RUN
 * and TEST do not depend on goals.
 *
 * @param p     The plane.
 * @param group The group.
 * @param g     The goals; NULL takes them off.
 * @return PLANE_OK, PLANE_ERR_ARG, PLANE_ERR_GROUP or an answer of
 *         plane_goals_check().
 */
plane_err_t plane_set_goals(plane_t *p, plane_group_t group,
                            const plane_goals_t *g);

/**
 * @brief The goals of a group.
 * @param p     The plane.
 * @param group The group.
 * @param g     Receives them; NULL for none.  Left as it was when false.
 * @return false for a group without goals and one the plane does not have.
 */
bool plane_goals(const plane_t *p, plane_group_t group, plane_goals_t *g);

/**
 * @brief The targets of a RUDDER AUTO at a position, as servo_rauto_cfg_t's
 *        target_deg[]: its group's throw at 1000us and the one at 2000us.
 * @param p   The plane.
 * @param key The position.
 * @param deg Receives them, °; left as it was when false.
 * @return false while its group has no goals or nothing is learned
 *         (plane_learned_t), for a NULL and for a position the plane does
 *         not have.
 */
bool plane_rauto_targets(const plane_t *p, plane_key_t key, float deg[2]);

/**
 * @brief Make the pair of sign and direction from a first small move and a
 *        person's answer to which way the surface went.
 * @param axis     The axis the angle moved about: 0 X, 1 Y.
 * @param raw_deg  The change of the node's angle about it before NODE SIGN,
 *                 °.
 * @param to_1000us Whether the pulse went toward 1000us; false toward
 *                 2000us.
 * @param went     The answer: PLANE_THROW_UP or PLANE_THROW_DOWN.
 * @param out      Receives it, known; left as it was when false.
 * @return false for a move under PLANE_MOVE_MIN_DEG or not a number, an axis
 *         or an answer over 1 and a NULL.
 */
bool plane_learn(uint8_t axis, float raw_deg, bool to_1000us, unsigned went,
                 plane_learned_t *out);

/** @brief A run's first move as the angle node's gravity shows it
 *         (hinge_line()). */
typedef struct {
    float tilt_deg;  /**< the node's face off level, the larger one of before
                          and after, 0° to 90°                             */
    bool  line;      /**< the hinge line below is known: the turn was large
                          enough to show it                                */
    float off_deg;   /**< the hinge line from the node's X axis, -45° to 135° */
    float up_deg;    /**< the hinge line over level, °                     */
    float turn_deg;  /**< the turn about it before NODE SIGN, °            */
    float chord_deg; /**< the surface off level across the hinge before the
                          move, -90° to 90°: a positive turn adds to it    */
    float reach_deg; /**< the furthest the run may turn it from there, either
                          way, °                                           */
    float miss_pct;  /**< a throw read about the line is off by this at most,
                          % of it, at 95% (hinge_line_miss())              */
} plane_turn_t;

/**
 * @brief Whether a run can measure about the hinge line its first move showed,
 *        and which of the node's axes lies next to it.  Before any write.
 * @param t    The move.
 * @param axis Receives the axis, 0 X or 1 Y, with PLANE_MOVE_OK.
 * @return PLANE_MOVE_STEEP for a hinge over PLANE_STEEP_DEG and a surface that
 *         comes nearer to upright than PLANE_FACE_MIN_G within reach_deg;
 *         PLANE_MOVE_SMALL under PLANE_MOVE_MIN_DEG, for a turn too small to
 *         show the line and for a line not known to PLANE_LINE_PCT;
 *         PLANE_MOVE_ASKEW_NODE from PLANE_ASKEW_DEG off both axes; else
 *         PLANE_MOVE_OK.
 */
plane_move_t plane_move_axis(const plane_turn_t *t, uint8_t *axis);

/**
 * @brief How far the surface may turn from where it stood before the first
 *        move, before it comes nearer to upright than PLANE_FACE_ROOM_G.  The
 *        run holds the servo's own reach against it once it has read the servo
 *        (servo_rauto_room()).
 * @param t    The move, its line known.
 * @param room Receives the furthest turns before NODE SIGN: the negative one
 *             and the positive one, °.
 */
void plane_turn_room(const plane_turn_t *t, float room[2]);

/**
 * @brief Hold a run's first move against what is stored.  Anything but
 *        PLANE_MOVE_OK ends the run before it writes to the servo.
 * @param p        The plane.
 * @param key      The position.
 * @param axis     The axis the angle moved about: 0 X, 1 Y.
 * @param raw_deg  The change of the node's angle about it before NODE SIGN,
 *                 °.
 * @param to_1000us Whether the pulse went toward 1000us.
 * @return PLANE_MOVE_UNKNOWN also for a position the plane does not have;
 *         then SMALL, AXIS and DIRECTION in this order.
 */
plane_move_t plane_move_check(const plane_t *p, plane_key_t key, uint8_t axis,
                              float raw_deg, bool to_1000us);

/**
 * @brief Give a position's servo a supply of its own.  Its result stays.
 * @param p   The plane.
 * @param key The position.
 * @param dv  0.1V, one of TEST's steps: 48, 60, 74 or 84; 0 for the
 *            bench's setting.
 * @return PLANE_OK, PLANE_ERR_ARG, PLANE_ERR_POSITION, PLANE_ERR_SUPPLY or
 *         PLANE_ERR_NO_SERVO.
 */
plane_err_t plane_set_supply(plane_t *p, plane_key_t key, unsigned dv);

/**
 * @brief Give a position a name of a person's own, "tow hook".
 * @param p    The plane.
 * @param key  The position.
 * @param name Up to 23 bytes that fm_name_check() takes, without a comma:
 *             printable ASCII and the German letters (2 bytes each), which
 *             every text face draws; "" for none.
 * @return PLANE_OK, PLANE_ERR_ARG, PLANE_ERR_POSITION or PLANE_ERR_NAME.
 */
plane_err_t plane_set_name(plane_t *p, plane_key_t key, const char *name);

/**
 * @brief Start a batch: every position is open, the hidden ones too.  The
 *        files of earlier runs stay named until a result names another.
 * @param p      The plane.
 * @param run    The kind of run, not PLANE_RUN_NONE.
 * @param number The batch's number, 0 to PLANE_BATCH_LAST.
 * @return PLANE_OK, PLANE_ERR_ARG or PLANE_ERR_BATCH.
 */
plane_err_t plane_start_batch(plane_t *p, plane_run_t run, unsigned number);

/**
 * @brief Where the batch goes on: the first position in its order that is
 *        open and has a servo.  It can be one without a port.
 * @param p The plane.
 * @return PLANE_K_NONE when none is left, without a batch and for NULL.
 */
plane_key_t plane_next_open(const plane_t *p);

/**
 * @brief Keep how the angle and the pulse stand at a position.
 * @param p   The plane.
 * @param key The position.
 * @param l   The pair plane_learn() made; NULL or one not known forgets it.
 * @return PLANE_OK, PLANE_ERR_ARG for an axis or a throw over 1,
 *         PLANE_ERR_POSITION, PLANE_ERR_NO_HINGE or PLANE_ERR_NO_SERVO.
 */
plane_err_t plane_set_learned(plane_t *p, plane_key_t key,
                              const plane_learned_t *l);

/**
 * @brief Keep how a run at a position ended.
 * @param p     The plane.
 * @param key   The position.
 * @param state The result; OPEN and SKIPPED need no servo and no batch.
 * @param run   The run's CSV in the servo's folder, "rudder auto_007.csv",
 *              any case (servo_run_parse()).  "" for a run without a file,
 *              such as one with no card: NULL keeps the last name, which
 *              would be an older run's.  NULL is for a position no run
 *              was made at, as when it is skipped.
 * @return PLANE_OK, PLANE_ERR_ARG, PLANE_ERR_POSITION, PLANE_ERR_NO_SERVO,
 *         PLANE_ERR_NO_BATCH or PLANE_ERR_RUN.
 */
plane_err_t plane_set_result(plane_t *p, plane_key_t key, plane_state_t state,
                             const char *run);

#ifdef __cplusplus
}
#endif
