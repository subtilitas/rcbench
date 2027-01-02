/**
 * @file
 * @brief One interface over the servo runs, RUDDER AUTO, LIMIT RUN, TEST
 *        and CENTER, for a caller with or without a SERVO screen.
 *
 * A caller without a SERVO screen, on the frame task:
 *
 *  1. servo_run_configure() with the kind of run and everything it takes.
 *     It is checked as a whole and refused with its reason, or in force as
 *     a whole.  It switches no output and arms nothing.
 *  2. servo_run_tick() in every frame from there on.
 *  3. servo_run_zero() for RUDDER AUTO: the surface stands at its neutral.
 *  4. servo_run_blocked(): what keeps the start back, as a list, and what
 *     the caller warns of before it.
 *  5. servo_run_press() on the DOWN of the caller's hold button and
 *     servo_run_start() with that hold once ui_hold_tick() completed it.
 *     Only such a hold starts a run: 2s (UI_HOLD_S) on this configuration,
 *     once.  One exception: servo_run_center_next() takes CENTER from port
 *     to port on the hold of the first.
 *  6. servo_run_status() until SERVO_RUN_ST_DONE; servo_run_stop() on the
 *     press of its STOP; servo_run_result() for the verdict, the reason and
 *     the files.  While it reads SERVO_RUN_ST_ASKING, servo_run_ask() says
 *     what the run asks and servo_run_answer() answers it.
 *     servo_run_answer_move() answers the first move with the throws in their
 *     order.
 *  7. servo_run_release(): the bench SAFE, what SERVO switched on off, and
 *     the person's own values back.
 *
 * The configuration does not change what the person set.  Settings read
 * the run's values while they are lent (settings_lend()) and are neither
 * edited nor saved with them; the profile, HV SERVO, LIMIT RUN's mode, the
 * zero of RUDDER and the active servo are kept and put back.  They come
 * back once the bench is SAFE, the programmer has let go of its port and
 * the files are written; until then every ARM on a SERVO screen is refused
 * (servo_arm_refusal()).
 *
 * CENTER brings the servo of one port to PULSE CENTER, waits until it rests,
 * 5s at most, and switches every output off.  Where the servo stands is not
 * known, so it goes there at its own speed, without the ramp
 * (servo_ramp.h).  It takes the port, the servo's id and the profile, runs at
 * 5.0V, reads no servo and writes no file.  It is a LIMIT RUN without a
 * search (servo_limrun_cfg_t's center_only): the same gate, the same hold and
 * the same guards.
 *
 * LOAD RUN is a LIMIT RUN that sweeps slowly and writes nothing to the servo
 * (servo_limrun_cfg_t's load): the same gate, the same hold and the same
 * guards, every output off at its end.  It reads no angle.  Its file is
 * `load run_NNN.csv` in the servo's folder, LOADRnnn.CSV without an id, and
 * servo_run_load() has its curve.
 *
 * RUDDER AUTO and LIMIT RUN ask before they write when the configuration
 * says so (servo_ask.h): ask_move stops after a first move of at most 100us
 * toward 2000us and gives the change of the angle, for the person's UP or
 * DOWN (plane_learn()) and for the wrong surface (plane_move_check());
 * compare stops before the first write when the servo read is not `want`.  No
 * answer in 30s, or one to end it, ends the run with every output off.
 * LIMIT RUN asks about an end near the center (servo_end_ask.h) in every
 * configuration that writes, and waits 300s.
 *
 * What a configuration does not name is the person's, and the run takes it
 * as it stands: SET A; USER LOGS and TEST's REPORT; TEST's limits, stall
 * threshold, SETTLE, DWELL, range and length; the settle rules of the IMU and
 * the angle node.
 *
 * The configuration is released without a call as well: when a SERVO
 * screen is entered, and when no servo_run_tick() comes for
 * SERVO_RUN_IDLE_FRAMES frames, since nobody steps the run then.
 *
 * The SERVO screens use the same calls without a configuration: the kind
 * is the function shown, and the run takes the settings as they stand.
 *
 * What a run does is unchanged by the way it is started: the ARM + START
 * sequence (servo_start_seq.h), every guard, every error's "all outputs
 * off", and on a servo node port without the panel's grant the 2s hold on
 * the node's own card (servo_run_node_go()).  TEST on a servo node port is SERVO NODE > TEST's run (srvn_test_run.h).
 *
 * State: the one configuration and the one hold noted, the frame task's.
 * No heap.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "card_tree.h"
#include "rio_bind.h"
#include "servo_ask.h"
#include "servo_angle.h"
#include "servo_fine.h"
#include "servo_id.h"
#include "servo_linkage.h"
#include "servo_load.h"
#include "servo_name.h"
#include "settings.h"
#include "srv_node.h"
#include "ui_screen.h"
#include "ui_widgets.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief Frames without servo_run_tick() after which a configuration is
 *         released: about 0.2s at the panel's 60 frames a second. */
#define SERVO_RUN_IDLE_FRAMES 12u
/** @brief servo_run_center_next(): the next CENTER starts within this after
 *         the end of the one before, ms. */
#define SERVO_RUN_NEXT_MS 3000u
/** @brief The most reasons servo_run_blocked() gives. */
#define SERVO_RUN_WHY_MAX 22u
/** @brief servo_run_cfg_t's family: read from the servo.  The run tries the
 *         programmers one after the other, the bench SAFE, the maker the id
 *         names first, until a servo answers. */
#define SERVO_RUN_FAMILY_READ 0xFFu

/** @brief The runs. */
typedef enum {
    SERVO_RUN_RAUTO = 0, /**< RUDDER AUTO                                */
    SERVO_RUN_LIMIT,     /**< LIMIT RUN                                  */
    SERVO_RUN_TEST,      /**< TEST                                       */
    SERVO_RUN_CENTER,    /**< PULSE CENTER, then off                     */
    SERVO_RUN_FINE,      /**< FINE CENTER (servo_fine.h): PULSE CENTER held
                              while a person sets the linkage, the rest
                              written as the servo's NEUTRAL             */
    SERVO_RUN_LOAD,      /**< LOAD RUN (servo_load.h): the current of a slow
                              sweep, with or without the load            */
    SERVO_RUN_KINDS      /**< the count; no run                          */
} servo_run_kind_t;

/** @brief The pulse profile of a run. */
typedef struct {
    bool     own;       /**< false: the bench's profile in force, the rest
                             is 0                                        */
    uint8_t  type;      /**< the place in SERVO's TYPE list, 0 STANDARD
                             PWM                                         */
    uint16_t min_us;    /**< PULSE MIN, us                               */
    uint16_t center_us; /**< PULSE CENTER, us                            */
    uint16_t max_us;    /**< PULSE MAX, us                               */
    uint16_t frame_hz;  /**< the frame rate, Hz                          */
} servo_run_profile_t;  /**< An own profile has no TRIM and no REVERSE.  */

/** @brief The angle source of a run. */
typedef struct {
    bool    own;        /**< false: ANGLE SOURCE as set, the rest is 0   */
    uint8_t src;        /**< a servo_angle_src_t                         */
    uint8_t axis;       /**< the IMU's or the angle node's axis: 0 X, 1 Y,
                             the IMU's 2 Z                               */
    bool    neg;        /**< its sign: negative                          */
} servo_run_angle_t;

/** @brief TEST on a servo node port: SERVO NODE > TEST's two choices. */
typedef struct {
    bool     own;       /**< false: as chosen there, the rest is 0       */
    uint8_t  move;      /**< snt_move_t: 0 ONE BY ONE + ALL, 1 ONE BY
                             ONE, 2 ALL                                  */
    uint16_t sag_mv;    /**< SAG LIMIT, mV: 200, 300, 500, 750 or 1000; 0
                             OFF                                         */
} servo_run_node_test_t;

/**
 * @brief Everything a caller hands to a run.  A field the kind does not
 *        take is 0; anything else refuses the whole.
 */
typedef struct {
    servo_run_kind_t kind;      /**< the run                             */
    bool     node;              /**< port is a servo node's S1 to S9     */
    bool     node_prep;         /**< with node: the start sets the port up
                                     and switches its rail and the port on,
                                     and every end switches them off and
                                     gives the port back
                                     (servo_node_prep.h); false: a person
                                     did it on OUTPUTS and SERVO NODE     */
    uint8_t  port;              /**< PROG PORT 1 to 4, 0 for OUTPUTS; with
                                     node 1 to 9                         */
    char     servo_id[SERVO_ID_SIZE]; /**< the servo's id, whose folder
                                     takes the files; "" for none        */
    uint8_t  family;            /**< the servo's programmer,
                                     servo_limrun_family_t, or
                                     SERVO_RUN_FAMILY_READ; 0 for TEST,
                                     CENTER and OUTPUTS                  */
    float    goal_deg[2];       /**< RUDDER AUTO: the throw at 1000us and
                                     the one at 2000us, °; from the goals
                                     up and down plane_rauto_targets()
                                     makes them                          */
    uint8_t  reserve_pct;       /**< RUDDER AUTO: the reserve, MARGIN, %;
                                     0 for a Hitec servo                 */
    float    tol_deg;           /**< RUDDER AUTO: the tolerance, °       */
    float    length_mm;         /**< RUDDER AUTO: the surface's length, mm;
                                     0 for no mm                         */
    bool     program;           /**< LIMIT RUN: SEARCH+PROG              */
    bool     set_pulses;        /**< LIMIT RUN: SERVO PULSES 1000-2000us */
    uint16_t supply_mv;         /**< TEST: its one step, mV, 4800, 6000,
                                     7400 or 8400, without the brown-out
                                     walk; 0 the steps as set.  The other
                                     runs run at 5000: 0 or 5000         */
    bool     hv;                /**< TEST: HV SERVO, the steps past 6.0V */
    servo_run_angle_t   angle;   /**< the angle source                   */
    servo_run_profile_t profile; /**< the pulse profile                  */
    bool     ask_move;          /**< RUDDER AUTO, LIMIT RUN: ask after the
                                     first move; needs an angle source   */
    bool     compare;           /**< a run that writes to the servo: ask
                                     when the servo read is not want, or
                                     not of the maker the id names       */
    servo_ident_t want;         /**< with compare: the servo expected, a
                                     result's ident; zeroed for none     */
    servo_run_node_test_t node_test; /**< TEST on a servo node port      */
    uint8_t  fine_sign;         /**< FINE: which way NEUTRAL turns the servo,
                                     a servo_fine_sign_t; NONE refuses   */
    uint8_t  load;              /**< LOAD: a servo_load_kind_t but NO    */
    uint16_t load_us[2];        /**< LOAD with SERVO_LOAD_FREE: the sweep's
                                     ends, us; 0 and 0 the whole range   */
} servo_run_cfg_t;

/** @brief Why servo_run_configure() refuses.  The numbers are stable. */
typedef enum {
    SERVO_RUN_CFG_OK = 0,      /**< in force                             */
    SERVO_RUN_CFG_ARG = 1,     /**< a NULL or a kind out of range        */
    SERVO_RUN_CFG_BUSY = 2,    /**< a configuration in force, a run, its
                                    steps, its files or a programmer     */
    SERVO_RUN_CFG_ARMED = 3,   /**< the bench is ARMED, or an ARM is asked */
    SERVO_RUN_CFG_HELD = 4,    /**< a setting it needs is held or fixed  */
    SERVO_RUN_CFG_PORT = 5,    /**< the target has no such port          */
    SERVO_RUN_CFG_ID = 6,      /**< no servo id                          */
    SERVO_RUN_CFG_FAMILY = 7,  /**< no such programmer                   */
    SERVO_RUN_CFG_GOALS = 8,   /**< a throw out of its range or not above
                                    twice the tolerance                  */
    SERVO_RUN_CFG_RESERVE = 9, /**< the reserve out of its range, or one
                                    with a Hitec servo                   */
    SERVO_RUN_CFG_TOL = 10,    /**< the tolerance out of its range       */
    SERVO_RUN_CFG_LENGTH = 11, /**< the length out of its range          */
    SERVO_RUN_CFG_MODE = 12,   /**< LIMIT RUN's mode with another kind   */
    SERVO_RUN_CFG_SUPPLY = 13, /**< a voltage the kind does not run at   */
    SERVO_RUN_CFG_HV = 14,     /**< past 6.0V without hv, or hv without a
                                    TEST that can use it                 */
    SERVO_RUN_CFG_ANGLE = 15,  /**< no such angle source, axis or sign, or
                                    one for TEST on a servo node port    */
    SERVO_RUN_CFG_PROFILE = 16, /**< no profile the bench takes, or one
                                    for TEST on a servo node port        */
    SERVO_RUN_CFG_WARNING = 17, /**< a profile SERVO asks its warning for
                                    that is not the one in force: only
                                    that warning's hold applies it       */
    SERVO_RUN_CFG_ASK = 18,    /**< ask_move or compare with a run that has
                                    no such ask                          */
    SERVO_RUN_CFG_WANT = 19,   /**< a want without compare, or no servo  */
    SERVO_RUN_CFG_NODE_TEST = 20, /**< MOVE or SAG LIMIT with another run,
                                    or one there is not                  */
    SERVO_RUN_CFG_PREP = 21,   /**< node_prep without a node             */
    SERVO_RUN_CFG_FINE = 22,   /**< fine_sign with another run, or FINE
                                    without one or on OUTPUTS            */
    SERVO_RUN_CFG_LOAD = 23    /**< load or load_us with another run, LOAD
                                    without one, ends that are not in order
                                    or not SERVO_LOAD_FREE's, or a range
                                    over SERVO_LOAD_SPAN_MAX_US          */
} servo_run_cfg_err_t;

/** @brief One reason that keeps a start back, or a warning before it. */
typedef struct {
    const char *why;    /**< the text, in the language showing; valid until
                             the next call                               */
    const char *part;   /**< the row it belongs to on the READY card, ""
                             for none                                    */
    bool        by_start; /**< the start's own steps do it: no refusal   */
    bool        warn;     /**< a warning the caller shows before START: no
                               refusal                                   */
    bool        waits;    /**< a refusal that ends by itself: the meter's
                               channel is being set for the target       */
} servo_run_why_t;

/** @brief What servo_run_start() did. */
typedef enum {
    SERVO_RUN_GO = 0,   /**< the start's steps are under way             */
    SERVO_RUN_NO_HOLD,  /**< no completed hold on this configuration     */
    SERVO_RUN_NO_HV,    /**< a TEST past 6.0V: the hold is not the HV
                             warning's                                   */
    SERVO_RUN_BUSY,     /**< a run, its steps or its files are under way */
    SERVO_RUN_REFUSED   /**< servo_run_blocked(), or no run is chosen    */
} servo_run_start_t;

/** @brief Where the run stands. */
typedef enum {
    SERVO_RUN_ST_IDLE = 0, /**< not started                              */
    SERVO_RUN_ST_STEPS,    /**< the start's steps: supply, pulse, ARM    */
    SERVO_RUN_ST_RUNNING,  /**< the run                                  */
    SERVO_RUN_ST_ENDING,   /**< over: the programmer lets go of the port,
                                the bench goes SAFE, the files are written */
    SERVO_RUN_ST_DONE,     /**< over, the result complete                */
    SERVO_RUN_ST_ASKING    /**< the run waits for servo_run_answer()     */
} servo_run_state_t;

/** @brief The state and the progress. */
typedef struct {
    servo_run_kind_t  kind;     /**< the run; SERVO_RUN_KINDS for none   */
    servo_run_state_t state;    /**< where it stands                     */
    bool     own;               /**< a configuration is in force         */
    char     phase[48];         /**< the step by name, in the language
                                     showing; "" for none                */
    uint16_t step;              /**< which step of steps                 */
    uint16_t steps;             /**< of how many; 0 when not known       */
    uint16_t cmd_us;            /**< the pulse commanded last, us; 0 none */
    bool     angle;             /**< RUDDER AUTO: angle_deg is read now   */
    float    angle_deg;         /**< the surface from its zero, °         */
    bool     no_angles;         /**< LIMIT RUN, TEST on the bench: the angle
                                     source is switched on and does not
                                     answer, so the run started now goes
                                     without angles; under way, it does   */
    char     source[12];        /**< with no_angles: that source, "AS5600" */
} servo_run_status_t;

/** @brief How a run ended. */
typedef enum {
    SERVO_RUN_V_NONE = 0,   /**< none yet                                */
    SERVO_RUN_V_PASS,       /**< passed                                  */
    SERVO_RUN_V_FREE,       /**< LIMIT RUN: neither end binds            */
    SERVO_RUN_V_FOUND,      /**< LIMIT RUN, search only: the ends as
                                 found; CENTER: at rest at PULSE CENTER  */
    SERVO_RUN_V_UNSEEN,     /**< TEST: nothing failed, and a move showed no
                                 movement in the current                 */
    SERVO_RUN_V_FAIL,       /**< failed                                  */
    SERVO_RUN_V_ABORTED,    /**< an error ended it before its end        */
    SERVO_RUN_V_NOT_STARTED, /**< a step of the start failed             */
    SERVO_RUN_V_STOPPED     /**< a person ended it or its start: a code
                                 under SERVO_RUN_C_FAULTS                */
} servo_run_verdict_t;

/** @brief Whether the run's files are written. */
typedef enum {
    SERVO_RUN_F_WAIT = 0,   /**< not answered yet                        */
    SERVO_RUN_F_WRITTEN,    /**< written: dir, csv and txt               */
    SERVO_RUN_F_NONE,       /**< the card took none; CENTER has none     */
    SERVO_RUN_F_OFF         /**< USER LOGS was off at the start          */
} servo_run_files_t;

/**
 * @brief Why a run ended.  The numbers are stable: a new reason takes a new
 *        one, and none is used twice.  1 to 99 is a person's, no error; from
 *        SERVO_RUN_C_FAULTS on it is an error or the servo's.
 *        docs/Servo.md, "Reason codes", has the table.
 */
typedef enum {
    SERVO_RUN_C_NONE = 0,         /**< none: passed, or not ended         */
    SERVO_RUN_C_STOP = 1,         /**< STOP pressed                       */
    SERVO_RUN_C_LEFT = 2,         /**< the screen left, or released       */
    SERVO_RUN_C_SETTINGS = 3,     /**< a setting of the run changed       */
    SERVO_RUN_C_DECLINED = 4,     /**< the answer was to end it           */
    SERVO_RUN_C_NO_ANSWER = 5,    /**< no answer in time, 30s; 300s to LIMIT
                                       RUN's question on an end      */
    SERVO_RUN_C_FAULTS = 100,     /**< the first number that is no person's */
    SERVO_RUN_C_BENCH_STOP = 100, /**< a stop no person pressed           */
    SERVO_RUN_C_DISARMED = 101,   /**< the bench went SAFE                */
    SERVO_RUN_C_LINK = 102,       /**< the link to the IOmcu lost         */
    SERVO_RUN_C_TOUCH = 103,      /**< touch events lost                  */
    SERVO_RUN_C_NO_SWITCH = 104,  /**< the bench did not go SAFE or ARMED */
    SERVO_RUN_C_FAULT = 105,      /**< a fault of the IOmcu on the band   */
    SERVO_RUN_C_SUPPLY_LOST = 110, /**< the supply does not answer        */
    SERVO_RUN_C_SUPPLY_TRIP = 111, /**< it tripped                        */
    SERVO_RUN_C_SUPPLY_OFF = 112, /**< its output went off                */
    SERVO_RUN_C_SUPPLY_STALE = 113, /**< no new reading of it             */
    SERVO_RUN_C_SUPPLY_NOT_ON = 114, /**< its output did not come on      */
    SERVO_RUN_C_SUPPLY_SET = 115, /**< a set point not taken              */
    SERVO_RUN_C_SUPPLY_CAP = 116, /**< a step past its limits             */
    SERVO_RUN_C_SUPPLY_CC = 117,  /**< in constant current                */
    SERVO_RUN_C_SUPPLY_CHANGED = 118, /**< its set points or voltage moved */
    SERVO_RUN_C_RAIL_LOW = 119,   /**< a window without the rail's voltage */
    SERVO_RUN_C_METER_STALE = 120, /**< no window of the INA3221          */
    SERVO_RUN_C_METER_RESET = 121, /**< it reset itself                   */
    SERVO_RUN_C_METER_SILENT = 122, /**< it does not answer               */
    SERVO_RUN_C_METER_EMPTY = 123, /**< its windows hold no current       */
    SERVO_RUN_C_METER_SETUP = 124, /**< its set-up is gone                */
    SERVO_RUN_C_METER_OTHER = 125, /**< another meter took over           */
    SERVO_RUN_C_AS5600_SILENT = 130, /**< the AS5600 gives no angle       */
    SERVO_RUN_C_AS5600_GAPS = 131, /**< again within 10s                  */
    SERVO_RUN_C_IMU_SILENT = 132, /**< the IMU gives none                 */
    SERVO_RUN_C_IMU_GAPS = 133,   /**< again within 10s                   */
    SERVO_RUN_C_ANGLE_SILENT = 134, /**< the angle node gives none        */
    SERVO_RUN_C_ANGLE_GAPS = 135, /**< again within 10s                   */
    SERVO_RUN_C_ANGLE_LOST = 136, /**< RUDDER AUTO: the angle source lost */
    SERVO_RUN_C_NODE_LOST = 140,  /**< the servo node's link lost         */
    SERVO_RUN_C_NODE_LATE = 141,  /**< its windows late                   */
    SERVO_RUN_C_NODE_LEFT = 142,  /**< it left ARMED                      */
    SERVO_RUN_C_NODE_STALL = 143, /**< its stall stop                     */
    SERVO_RUN_C_NODE_SESSION = 144, /**< its programmer's session cut     */
    SERVO_RUN_C_NODE_RANGE = 145, /**< a pulse past its channel's range   */
    SERVO_RUN_C_NODE_TRIP = 146,  /**< its rail tripped                   */
    SERVO_RUN_C_NODE_RAIL = 147,  /**< its rail did not come on           */
    SERVO_RUN_C_NODE_PREP = 148,  /**< its sources or set point not read
                                       back                               */
    SERVO_RUN_C_NODE_CARD = 149,  /**< the hold on its card not done      */
    SERVO_RUN_C_NODE_CMD = 150,   /**< it took no commands                */
    SERVO_RUN_C_NODE_SAFE = 151,  /**< SAFE asked of it while an ask waited */
    SERVO_RUN_C_NODE_ERROR = 152, /**< an error at it while an ask waited,
                                       in a start or between two ports    */
    SERVO_RUN_C_NODE_ARM = 153,   /**< its ARM not taken                  */
    SERVO_RUN_C_NODE_STOP = 154,  /**< STOP pressed at it                 */
    SERVO_RUN_C_PROG = 200,       /**< the programmer's session failed    */
    SERVO_RUN_C_NO_SERVO = 201,   /**< no servo of the programmer read    */
    SERVO_RUN_C_WRITE = 202,      /**< a write refused or lost            */
    SERVO_RUN_C_WRITE_CAP = 203,  /**< the most writes of a run reached   */
    SERVO_RUN_C_OTHER_VALUES = 204, /**< the servo holds other values     */
    SERVO_RUN_C_MAPPING = 205,    /**< which end a register moves not found */
    SERVO_RUN_C_RESERVE = 206,    /**< a reserve with a Hitec servo       */
    SERVO_RUN_C_CURRENT = 300,    /**< a sample over the hard limit       */
    SERVO_RUN_C_CLIPPED = 301,    /**< a sample past the meter's range    */
    SERVO_RUN_C_STALL = 302,      /**< the servo stalled                  */
    SERVO_RUN_C_BINDS = 303,      /**< the surface binds short of its throw */
    SERVO_RUN_C_NOT_STILL = 304,  /**< the angle did not settle           */
    SERVO_RUN_C_NOT_AT_REST = 305, /**< CENTER: the servo did not rest    */
    SERVO_RUN_C_SEARCH_LONG = 306, /**< a search past its time            */
    SERVO_RUN_C_SMALLEST = 307,   /**< binds at the smallest value        */
    SERVO_RUN_C_STILL_BINDS = 308, /**< binds after the programming       */
    SERVO_RUN_C_NO_STOP = 309,    /**< no stop found after the write      */
    SERVO_RUN_C_BEFORE_NEUTRAL = 310, /**< an end not past NEUTRAL        */
    SERVO_RUN_C_NEUTRAL = 311,    /**< NEUTRAL outside the pulses         */
    SERVO_RUN_C_RANGE = 312,      /**< the servo's pulses past PULSE MIN or
                                       MAX                                */
    SERVO_RUN_C_REGISTER = 313,   /**< the throw needs a value past the
                                       register's                         */
    SERVO_RUN_C_NO_EFFECT = 314,  /**< writes do not move the surface     */
    SERVO_RUN_C_VALUE_FAR = 315,  /**< a value too far from its estimate, not
                                       written                            */
    SERVO_RUN_C_VERIFY = 316,     /**< a last measure off its goal        */
    SERVO_RUN_C_STOP_SHORT = 317, /**< a mechanical stop short of the throw */
    SERVO_RUN_C_LIMITS = 318,     /**< TEST: a limit of the report failed */
    SERVO_RUN_C_NOT_SEEN = 319,   /**< CENTER: never SERVO_CENTER_SEEN_MA,
                                       20mA: no servo, or one that stood at
                                       PULSE CENTER and holds with less;
                                       a LIMIT RUN without an answer that
                                       never saw it either                */
    SERVO_RUN_C_LOADED = 320,     /**< CENTER: at rest with more than
                                       SERVO_CENTER_LOADED_MA, 150mA,
                                       chosen, not measured: blocked, or
                                       under a load                       */
    SERVO_RUN_C_AT_CENTER = 321,  /**< an end within 30us of the center: the
                                       current rises beside it            */
    SERVO_RUN_C_END_NEAR = 322,   /**< an end under SERVO_LIMRUN_ASK_PCT, 40%,
                                       of the travel, which the person
                                       left as it is                      */
    SERVO_RUN_C_ROOM = 323,       /**< RUDDER AUTO in a batch: the servo as read
                                       turns the surface too near upright for
                                       the angle node; nothing written    */
    /* 324 is not given. */
    SERVO_RUN_C_NEW_CENTER = 325, /**< FINE CENTER: the new NEUTRAL is one the
                                       servo does not take: past 1360us or
                                       1640us; nothing written            */
    SERVO_RUN_C_NARROW = 326,     /**< LOAD RUN: under 200us between the ends
                                       (SERVO_LOAD_SPAN_MIN_US)           */
    SERVO_RUN_C_REFUSED = 400,    /**< the gate refused the start         */
    SERVO_RUN_C_START_PWM = 401,  /**< no pulse on the port               */
    SERVO_RUN_C_START_5V = 402,   /**< PROG 5V did not come on            */
    SERVO_RUN_C_START_PD = 403,   /**< the PD mini did not come on        */
    SERVO_RUN_C_START_ARM = 404,  /**< no ARMED                           */
    SERVO_RUN_C_START_RUN = 405,  /**< the run refused its start          */
    SERVO_RUN_C_START_FAILSAFE = 406, /**< the IOmcu's failsafe stands    */
} servo_run_code_t;

/** @brief What a run measured; a part it did not is 0 with its flag
 *         false. */
typedef struct {
    bool     throws;        /**< RUDDER AUTO: throw_deg holds the last
                                 measure of each side                    */
    float    throw_deg[2];  /**< the throw at 1000us and at 2000us, °    */
    bool     ends;          /**< LIMIT RUN, RUDDER AUTO: both sides
                                 searched; LIMIT RUN's last search       */
    uint16_t end_us[2];     /**< the end toward 1000us and toward 2000us,
                                 us                                      */
    bool     bound[2];      /**< the servo binds past it; false free to the
                                 end of the range                        */
    bool     at_center[2];  /**< LIMIT RUN: it binds within 30us of PULSE
                                 CENTER, end_us is the center            */
    uint16_t bind_us[2];    /**< LIMIT RUN: the first pulse at which it binds,
                                 past end_us, us; 0 free                 */
    uint16_t free_ma[2];    /**< the current of the free servo there, mA */
    uint16_t bind_ma[2];    /**< the current where it binds, mA; 0 free  */
    bool     quiet;         /**< quiet_ma is measured                    */
    uint16_t quiet_ma;      /**< the rail's current with the supply on and
                                 no pulse, before the run, mA: every servo
                                 plugged in at the meter's ports         */
    bool     draw;          /**< TEST: the highest of its steps          */
    bool     rest;          /**< CENTER: the servo came to rest, whatever
                                 the verdict; hold_ma and peak_ma        */
    uint16_t idle_ma;       /**< the idle current, mA                    */
    uint16_t hold_ma;       /**< the holding current, mA; CENTER: the mean of
                                 the 50ms windows at rest                */
    uint16_t peak_ma;       /**< the highest reading, mA; CENTER: the highest
                                 mean of a 50ms window, the ramp included */
    uint16_t travel_ms;     /**< TEST on the bench: the longest travel, ms;
                                 0 for none                              */
    uint8_t  left_pct[2];   /**< LIMIT RUN: 1 + the share of the travel, %,
                                 of an end the person left as it is; 0
                                 none                                    */
    bool     no_angles;     /**< LIMIT RUN, TEST on the bench: the run went
                                 without angles, its source switched on and
                                 not answering at the start              */
    servo_linkage_t linkage; /**< RUDDER AUTO: the linkage check, of a run
                                 that took both first measures           */
} servo_run_values_t;

/** @brief What a run asks (servo_ask.h). */
typedef struct {
    servo_ask_kind_t kind;  /**< which one; SERVO_ASK_NONE for none      */
    uint32_t left_ms;       /**< the run ends without an answer in this  */
    servo_move_seen_t move; /**< the first move: a change of the pulse
                                 toward 2000us, so plane_learn() and
                                 plane_move_check() take to_1000us false */
    uint8_t  diff;          /**< SERVO_DIFF_ bits: what differs          */
    servo_ident_t is;       /**< the servo read                          */
} servo_run_ask_t;

/** @brief Whether the node's outputs were read off after the run. */
typedef enum {
    SERVO_RUN_OFF_NONE = 0, /**< a run without node_prep                 */
    SERVO_RUN_OFF_WAIT,     /**< not read yet                            */
    SERVO_RUN_OFF_READ,     /**< its frame read SAFE, the rail and every
                                 port off, after every OFF was taken     */
    SERVO_RUN_OFF_LOST      /**< its link went first: the node switches
                                 them off by itself, and nobody read it  */
} servo_run_off_t;

/** @brief What a servo holds after a run that failed: other values than before
 *         it, or than before an earlier one whose RESTORE is still open. */
typedef struct {
    bool     on;           /**< it does: RESTORE comes before a new run     */
    uint8_t  family;       /**< servo_limrun_family_t                       */
    uint16_t was[2];       /**< the two end values before                   */
    uint16_t now[2];       /**< and as they are                             */
    bool     pulses;       /**< KST: the end pulses changed too             */
    uint16_t pulse_was[2]; /**< PULSE LOWER and UPPER before, us            */
    uint16_t pulse_now[2]; /**< and as they are, us                         */
    char     record[28];   /**< the record with the values before, by its
                                name: its file, or the values               */
} servo_run_held_t;

/** @brief The end of the last run started. */
typedef struct {
    servo_run_verdict_t verdict; /**< how it ended                       */
    char     why[128];           /**< the reason in the language showing;
                                      the first one of the gate for a start
                                      refused; "" for a run that did not
                                      fail and
                                      for a TEST that failed, whose report
                                      names the limits                   */
    servo_run_code_t code;       /**< the reason as a number that stays  */
    bool     site;               /**< @c why names the error behind the reason
                                      by its site, `ERROR LINK`; @c code is
                                      what the run saw of it             */
    bool     return_cut;         /**< cut on its way back to PULSE CENTER: the
                                      verdict stands, and the servo is not
                                      brought to its center              */
    servo_run_values_t values;   /**< what it measured                   */
    servo_ident_t ident;         /**< the servo as the run left it; its
                                      values not known after a write no
                                      read-back answered; not known where
                                      the run read none                  */
    servo_run_held_t held;       /**< the values a failed run left       */
    bool     read;               /**< @c found is known                  */
    uint16_t found[2];           /**< the servo's two end values before the
                                      run's first write                  */
    servo_run_off_t off;         /**< the node's outputs after it        */
    servo_run_files_t files;     /**< whether its files are written      */
    char     dir[CARD_RUN_DIR_MAX]; /**< their folder                    */
    char     csv[SERVO_NAME_SIZE];  /**< the CSV; "" for none            */
    char     txt[SERVO_NAME_SIZE];  /**< the report; "" for none         */
} servo_run_result_t;

/**
 * @brief Put a configuration in force, the bench SAFE.
 * @param c The configuration, copied.
 * @return SERVO_RUN_CFG_OK, or why nothing changed.
 */
servo_run_cfg_err_t servo_run_configure(const servo_run_cfg_t *c);

/**
 * @brief The setting servo_run_configure() last refused with
 *        SERVO_RUN_CFG_HELD.
 * @return Its id; read it after that refusal alone.
 */
setting_id_t servo_run_cfg_held(void);

/**
 * @brief Give the configuration back, at any time: a run under way ends,
 *        the bench goes SAFE, and what SERVO switched on goes off, as when
 *        a SERVO screen is left.  A servo node's rail and port the person
 *        switched on stay on after a run that ended without an error.  The
 *        person's values come back once nothing of the run is left (see
 *        the file's head); servo_run_own() says when.
 */
void servo_run_release(void);

/** @brief Whether a configuration's values are in force.
 *  @return true from servo_run_configure() until they are back */
bool servo_run_own(void);

/**
 * @brief The caller's frame, every frame while its configuration is in
 *        force: the run, its guards and its sequence.
 * @param dt_s The frame's time, s.
 */
void servo_run_tick(float dt_s);

/** @brief What the configured run feeds the servos with, on the bench or on
 *         a servo node's port. */
typedef struct {
    char     text[24];  /**< each voltage in the run's order, "5.0V" or
                             "4.8/6.0/5.0-3.0V" with the brown-out walk
                             last; the rail as measured, or NO READING,
                             where the bench switches no supply          */
    bool     switched;  /**< the run sets it; false: as measured         */
    uint16_t first_mv;  /**< the first voltage, mV                       */
    uint16_t top_mv;    /**< the highest, mV                             */
    uint16_t on_mv;     /**< the supply is on at another voltage than
                             the first, mV; 0 for off or the same        */
    bool     on;        /**< the supply the run switches is on now, at
                             any voltage                                 */
    const char *silent; /**< why @c text is no reading; NULL for one     */
} servo_run_feed_t;

/**
 * @brief The voltages the hold switches on: the 5.0V of every run but TEST,
 *        TEST's steps and its brown-out walk by the settings in force.
 * @param f Receives them.
 * @return false without a run of a kind.
 */
bool servo_run_feeds(servo_run_feed_t *f);

/**
 * @brief RUDDER AUTO's ZERO: the angle on show is the surface's neutral.
 * @return false without a reading of the angle source, under a run and
 *         without a configuration.
 */
bool servo_run_zero(void);

/** @brief The run a start would start: the configuration's, else the one
 *         of the SERVO screen shown.
 *  @return it; SERVO_RUN_KINDS for none */
servo_run_kind_t servo_run_kind(void);

/**
 * @brief What keeps the start back now, each reason once, in the gate's
 *        order, then the warnings.  A run is startable when none is left
 *        whose by_start and warn are both false.
 * @param list Receives them; NULL to count.
 * @param max  How many @p list holds.
 * @return How many there are.
 */
size_t servo_run_blocked(servo_run_why_t *list, size_t max);

/**
 * @brief Why PROG PORT @p port of the bench gives no servo pulse, for a caller
 *        that shows it before the port is configured: its PWM slice carries an
 *        output of the binding, the IOmcu cannot drive it
 *        (prog_choice_no_drive()), or the carrier's IOmcu is too old for the
 *        port's number.
 * @param port 1 to 4
 * @return The text, valid until the next call; NULL for none.
 */
const char *servo_run_port_refusal(unsigned port);

/**
 * @brief A profile of SERVO's TYPE list as it stands there, with the rate it
 *        starts with, for servo_run_cfg_t.
 * @param type Its place in the list, 0 STANDARD PWM.
 * @param out  Receives it.
 * @return false past the list and for one SERVO asks its warning for.
 */
bool servo_run_profile(uint8_t type, servo_run_profile_t *out);

/**
 * @brief The DOWN on a hold button that is to start the run: begins the
 *        hold (ui_hold_begin()) and notes it.  The caller goes on with
 *        ui_hold_tick(), ui_hold_leave() and ui_hold_end().
 * @param h    The hold, which stays where it is until it ends.
 * @param hint ui_text_id_t of the hint for a release before UI_HOLD_S.
 * @param hv   The button stands on a warning that names HV servos and the
 *             highest voltage.
 */
void servo_run_press(ui_hold_t *h, int hint, bool hv);

/**
 * @brief Start the run on a completed hold, which is spent.  The steps
 *        and the run follow in servo_run_tick().
 * @param h The hold servo_run_press() began, right after its
 *          ui_hold_tick() returned true.
 * @return SERVO_RUN_GO, or why no output was switched.
 */
servo_run_start_t servo_run_start(ui_hold_t *h);

/**
 * @brief CENTER for the next port on the hold of the one before, so that one
 *        hold centers every servo of a plane, one at a time.  It starts only
 *        where the configuration in force is a CENTER, the last run was a
 *        CENTER that a hold or this call started and that ended at rest
 *        (SERVO_RUN_V_FOUND) not longer than SERVO_RUN_NEXT_MS ago, for a
 *        port none of them had, and no STOP, no lost touch event, no change
 *        of screen, no other configuration, no lost link, no fault and no
 *        silent meter came between, however short.
 * @return SERVO_RUN_GO; SERVO_RUN_NO_HOLD where it needs a hold of its own;
 *         SERVO_RUN_BUSY also while the bench's supply still reads on after
 *         the CENTER before; else as servo_run_start().
 */
servo_run_start_t servo_run_center_next(void);

/**
 * @brief What of the bench cut the row, for the reason beside a
 *        SERVO_RUN_NO_HOLD of servo_run_center_next().
 * @return SERVO_RUN_C_LINK, SERVO_RUN_C_FAULT, SERVO_RUN_C_NODE_LOST or
 *         SERVO_RUN_C_METER_STALE; SERVO_RUN_C_NONE for anything else.
 */
servo_run_code_t servo_run_row_cut(void);

/**
 * @brief STOP, on the press: the run or the steps end now, every output
 *        off.
 * @return whether there was one
 */
bool servo_run_stop(void);

/**
 * @brief What the run asks, while the state is SERVO_RUN_ST_ASKING.
 * @param out Receives it; kind SERVO_ASK_NONE without one.
 * @return whether one waits
 */
bool servo_run_ask(servo_run_ask_t *out);

/**
 * @brief Answer the ask that waits.
 * @param kind  The ask answered: an answer to one that no longer waits is
 *              none.
 * @param go_on true: the run goes on; false: it ends, every output off.
 * @return whether it was waiting
 */
bool servo_run_answer(servo_ask_kind_t kind, bool go_on);

/**
 * @brief Answer the first move's ask with yes: the run goes on.  RUDDER AUTO
 *        takes the throws in the order the move showed, and the surface's
 *        zero where it stood at PULSE CENTER before the move, with the pulse
 *        on: a surface that sank without power is at its center there.
 * @param goal_deg RUDDER AUTO: the throw at 1000us and the one at 2000us, °;
 *                 NULL for LIMIT RUN.
 * @return false where no first move waits, and for throws
 *         servo_run_configure() refuses; the ask waits on then.
 */
bool servo_run_answer_move(const float goal_deg[2]);

/**
 * @brief How far the angle node's face is off level now: the hinge line and
 *        the surface together.
 * @return 0° to 90°, 90° also within 3° of upright; negative without a reading
 */
float servo_run_node_tilt(void);

/**
 * @brief RUDDER AUTO reads the angle about a hinge line from here on, its zero
 *        where the surface stood at PULSE CENTER before the first move, whose
 *        ask waits.  Search, targets, checks, the angle on show, the CSV and
 *        the report are of that angle.  Once a run; NODE AXIS and NODE SIGN
 *        stay as they are, and the axis is read again once the run is over.
 * @param axis    The node's axis next to the line, 0 X, 1 Y: named in the
 *                report.
 * @param off_deg The line from the node's X axis (hinge_line()), °.
 * @param room    The furthest turns about it from there before NODE SIGN, the
 *                negative and the positive one, °: a servo that goes further
 *                ends the run once it is read, before a write
 *                (SERVO_RUN_C_ROOM).
 * @return false, and nothing changed, without that ask, for a run with ANGLE
 *         SOURCE as set, for a second line, and with too little of gravity
 *         across the line.
 */
bool servo_run_about_line(uint8_t axis, float off_deg, const float room[2]);

/** @brief Touch events were lost: the hold noted counts no more, no CENTER
 *         follows on it, and a run under way ends, its STOP may be the one
 *         lost. */
void servo_run_cancel(void);

/** @brief The state and the progress.
 *  @param out Receives them. */
void servo_run_status(servo_run_status_t *out);

/** @brief How the last run started ended.
 *  @param out Receives it.
 *  @return false while there is none: out->verdict is SERVO_RUN_V_NONE */
bool servo_run_result(servo_run_result_t *out);

/**
 * @brief Whether a servo has nothing of a failed run left: RESTORE, a file
 *        or its values written on the KST or HITEC page, or a run that passed
 *        (servo_orig_closed()).  It is known over a restart of the panel for
 *        the last 8 servos.  Two servos of one model with the same values
 *        before their runs are not told apart: neither is said to be.
 * @param id    The id the servo had in the failed run.
 * @param value Its two values before that run.
 * @return true then; false for one that still has a record, and for one of
 *         which nothing is known.
 */
bool servo_run_put_back(const char *id, const uint16_t value[2]);

/**
 * @brief The center a servo got back by RESTORE on the KST page, after a
 *        FINE CENTER that wrote another.
 * @param id The id the servo had in that run.
 * @return NEUTRAL, 0.1us; 0 for none.
 */
uint16_t servo_run_center_back(const char *id);

/** @brief The lines of servo_run_held_text(). */
typedef enum {
    SERVO_RUN_HELD_VALUES = 0, /**< "LEFT 120>96  RIGHT 120>104"            */
    SERVO_RUN_HELD_PULSES,     /**< "PULSES 900-2100>1000-2000us"           */
    SERVO_RUN_HELD_RECORD,     /**< "BEFORE: KST00001.KST"                  */
    SERVO_RUN_HELD_RESTORE,    /**< "RESTORE IN KST BEFORE A NEW RUN"       */
} servo_run_held_line_t;

/**
 * @brief A line on the values a failed run left, in the language showing, as
 *        LIMIT RUN's card has it.
 * @param h    They.
 * @param line Which line.
 * @param buf  Receives it, "" for false.
 * @param n    The size of @p buf.
 * @return false for a line there is nothing to say on
 */
bool servo_run_held_text(const servo_run_held_t *h, servo_run_held_line_t line,
                         char *buf, size_t n);

/* ------------------------------------------------------------ LOAD RUN */

/**
 * @brief The curve of the LOAD RUN in force, whole once its sweep ended.  A
 *        caller copies what it compares later (servo_load_compare()).
 * @return valid until the next start and until the configuration is released;
 *         NULL for another run
 */
const servo_load_curve_t *servo_run_load(void);

/* --------------------------------------------------------- FINE CENTER */

/** @brief Where FINE stands, also after its end: the pulse, the old center,
 *         what the servo holds, why it ended.
 *  @return valid until the configuration is released; NULL for another run */
const servo_fine_t *servo_run_fine(void);
/** @brief FINE CENTER: what is left without a touch, servo_fine_left_s().
 *  @return It, s; 0 while nothing counts down. */
unsigned servo_run_fine_left_s(void);
/** @brief Whether a port of this bench has a FINE CENTER: it switches the
 *         servo's supply itself, by the carrier or a PD mini that answers.  A
 *         servo node's port has one always, by its rail and its switch.
 *  @return True when a port of this bench has a FINE CENTER. */
bool servo_run_fine_here(void);
/** @brief What the readings say of a run's outputs. */
typedef enum {
    SERVO_RUN_PW_OFF = 0, /**< SAFE, and what feeds the servo off      */
    SERVO_RUN_PW_GOING,   /**< asked off, and soon enough after it to be
                               on its way; the caller's to say          */
    SERVO_RUN_PW_ON,      /**< something of it is on                    */
    SERVO_RUN_PW_UNREAD   /**< no reading                               */
} servo_run_power_t;
/** @brief The run's outputs as they read now.
 *  @param node A servo node's, the rail and every port with a switch; else
 *              what feeds the servo of the target in force.
 *  @return OFF, ON or UNREAD */
servo_run_power_t servo_run_power(bool node);
/** @brief A person's ask of FINE.  The holds of WRITE and OLD CENTER BACK are
 *         the caller's to complete first, 2s (UI_HOLD_S).
 *  @param ask It.  @return whether it was taken. */
bool servo_run_fine_do(servo_fine_ask_t ask);

/* ------------------------------------- a servo node's port, node_prep */

/**
 * @brief Where the note of a port's settings is kept (servo_node_prep.h),
 *        once at the start of the panel.
 * @param keep Writes a note, n 0 takes it out; it is stored when this
 *             returns true.
 * @param ctx  Passed to @p keep.
 * @param note What is stored now; NULL for none.
 * @param n    Its bytes.
 */
void servo_run_node_store(bool (*keep)(void *ctx, const uint8_t *note,
                                       size_t n),
                          void *ctx, const uint8_t *note, size_t n);
/** @brief A register write of the preparation ended.
 *  @param res How. */
void servo_run_node_written(const rio_bind_res_t *res);
/** @brief The line of a port that is not back as it was, or of a note of one
 *         that does not read; NULL for none.  No run of a batch starts while
 *         there is one; servo_run_node_leave() ends it.
 *  @return Valid until the next call. */
const char *servo_run_node_owed(void);
/** @brief The line of the port the run that just ended gives back; NULL for
 *         none.  @return Valid until the next call. */
const char *servo_run_node_returns(void);
/** @brief The node port a screen needs the node's pages for: SERVO's target,
 *         and on PLANE the port that waits to go back.
 *  @param shown The screen shown.  @return 1 to 9; 0 none. */
unsigned servo_run_node_need(ui_screen_id_t shown);
/** @brief A person leaves that port as the run set it, or has seen that its
 *         note does not read. */
void servo_run_node_leave(void);
/** @brief A person asks for the node's ACCEPT card once more. */
void servo_run_node_again(void);
/** @brief That request, once: the panel asks the card anew
 *         (srv_accept_again()).  @return true for one. */
bool servo_run_node_take_again(void);
/** @brief What became of a port given back later, once.
 *  @return The line; NULL for nothing. */
const char *servo_run_node_say(void);
/** @brief The run on a node port that the hold here started without a hold
 *         on the node (srv_node_run_go()).
 *  @param out Receives it; NULL to ask only.  @return false for none. */
bool servo_run_node_go(srv_go_t *out);
/** @brief A number for a completed 2s hold that starts no run
 *         (srv_node_held()), of the runs' own counter.  @return it, not 0 */
uint16_t servo_run_node_number(void);
/** @brief The first run's number after a start of the panel, so that it is
 *         not the last one's of before.  @param n Any number. */
void servo_run_node_go_seed(uint16_t n);
/** @brief Whether the next run waits for a 2s hold on the node's own card,
 *         beside the hold here.  @return false once the node says its RUN
 *         takes none (RCNODE_SF_RUN_FREE). */
bool servo_run_node_card(void);

#ifdef __cplusplus
}
#endif
