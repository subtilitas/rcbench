/**
 * @file
 * @brief One interface over the three servo runs, RUDDER AUTO, LIMIT RUN
 *        and TEST, for a caller with or without a SERVO screen.
 *
 * A caller without a SERVO screen, on the frame task:
 *
 *  1. servo_run_configure() with the kind of run and everything it takes.
 *     It is checked as a whole and refused with its reason, or in force as
 *     a whole.  It switches no output and arms nothing.
 *  2. servo_run_tick() in every frame from there on.
 *  3. servo_run_zero() for RUDDER AUTO: the surface stands at its neutral.
 *  4. servo_run_blocked(): what keeps the start back, as a list.
 *  5. servo_run_press() on the DOWN of the caller's hold button and
 *     servo_run_start() with that hold once ui_hold_tick() completed it.
 *     Only such a hold starts a run: 2s (UI_HOLD_S) on this configuration,
 *     once.
 *  6. servo_run_status() until SERVO_RUN_ST_DONE; servo_run_stop() on the
 *     press of its STOP; servo_run_result() for the verdict, the reason and
 *     the files.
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
 * What a configuration does not name is the person's, and the run takes it
 * as it stands: SET A; USER LOGS and TEST's REPORT; TEST's limits, stall
 * threshold, SETTLE, DWELL, range and length, on a servo node port MOVE and
 * SAG LIMIT of SERVO NODE > TEST; the settle rules of the IMU and the angle
 * node.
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
 * off", and on a servo node port the 2s hold on the node's own card.  TEST
 * on a servo node port is SERVO NODE > TEST's run (srvn_test.h).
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
#include "servo_angle.h"
#include "servo_id.h"
#include "servo_name.h"
#include "ui_widgets.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief Frames without servo_run_tick() after which a configuration is
 *         released: about 0.2s at the panel's 60 frames a second. */
#define SERVO_RUN_IDLE_FRAMES 12u
/** @brief The most reasons servo_run_blocked() gives. */
#define SERVO_RUN_WHY_MAX 21u

/** @brief The runs. */
typedef enum {
    SERVO_RUN_RAUTO = 0, /**< RUDDER AUTO                                */
    SERVO_RUN_LIMIT,     /**< LIMIT RUN                                  */
    SERVO_RUN_TEST,      /**< TEST                                       */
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

/**
 * @brief Everything a caller hands to a run.  A field the kind does not
 *        take is 0; anything else refuses the whole.
 */
typedef struct {
    servo_run_kind_t kind;      /**< the run                             */
    bool     node;              /**< port is a servo node's S1 to S9     */
    uint8_t  port;              /**< PROG PORT 1 to 4, 0 for OUTPUTS; with
                                     node 1 to 9                         */
    char     servo_id[SERVO_ID_SIZE]; /**< the servo's id, whose folder
                                     takes the files; "" for none.  TEST
                                     on a servo node port takes none     */
    uint8_t  family;            /**< the servo's programmer,
                                     servo_limrun_family_t; 0 for TEST   */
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
                                     walk; 0 the steps as set.  RUDDER AUTO
                                     and LIMIT RUN run at 5000: 0 or 5000 */
    bool     hv;                /**< TEST: HV SERVO, the steps past 6.0V */
    servo_run_angle_t   angle;   /**< the angle source                   */
    servo_run_profile_t profile; /**< the pulse profile                  */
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
    SERVO_RUN_CFG_ID = 6,      /**< no servo id, or one with TEST on a
                                    servo node port                      */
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
    SERVO_RUN_CFG_WARNING = 17 /**< a profile SERVO asks its warning for
                                    that is not the one in force: only
                                    that warning's hold applies it       */
} servo_run_cfg_err_t;

/** @brief One reason that keeps a start back. */
typedef struct {
    const char *why;    /**< the text, in the language showing; valid until
                             the next call                               */
    const char *part;   /**< the row it belongs to on the READY card, ""
                             for none                                    */
    bool        by_start; /**< the start's own steps do it: no refusal   */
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
    SERVO_RUN_ST_DONE      /**< over, the result complete                */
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
} servo_run_status_t;

/** @brief How a run ended. */
typedef enum {
    SERVO_RUN_V_NONE = 0,   /**< none yet                                */
    SERVO_RUN_V_PASS,       /**< passed                                  */
    SERVO_RUN_V_FREE,       /**< LIMIT RUN: neither end binds            */
    SERVO_RUN_V_FOUND,      /**< LIMIT RUN, search only: the ends as
                                 found                                   */
    SERVO_RUN_V_UNSEEN,     /**< TEST: nothing failed, and a move showed no
                                 movement in the current                 */
    SERVO_RUN_V_FAIL,       /**< failed                                  */
    SERVO_RUN_V_ABORTED,    /**< ended before its end                    */
    SERVO_RUN_V_NOT_STARTED /**< a step of the start failed              */
} servo_run_verdict_t;

/** @brief Whether the run's files are written. */
typedef enum {
    SERVO_RUN_F_WAIT = 0,   /**< not answered yet                        */
    SERVO_RUN_F_WRITTEN,    /**< written: dir, csv and txt               */
    SERVO_RUN_F_NONE,       /**< the card took none                      */
    SERVO_RUN_F_OFF         /**< USER LOGS was off at the start          */
} servo_run_files_t;

/** @brief The end of the last run started. */
typedef struct {
    servo_run_verdict_t verdict; /**< how it ended                       */
    char     why[128];           /**< the reason in the language showing;
                                      the first one of the gate for a start
                                      refused; "" for a run that did not
                                      fail and
                                      for a TEST that failed, whose report
                                      names the limits                   */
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
 *        order.  A run is startable when none is left whose by_start is
 *        false.
 * @param list Receives them; NULL to count.
 * @param max  How many @p list holds.
 * @return How many there are.
 */
size_t servo_run_blocked(servo_run_why_t *list, size_t max);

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
 * @brief STOP, on the press: the run or the steps end now, every output
 *        off.
 * @return whether there was one
 */
bool servo_run_stop(void);

/** @brief Touch events were lost: the hold noted counts no more, and a run
 *         under way ends, its STOP may be the one lost. */
void servo_run_cancel(void);

/** @brief The state and the progress.
 *  @param out Receives them. */
void servo_run_status(servo_run_status_t *out);

/** @brief How the last run started ended.
 *  @param out Receives it.
 *  @return false while there is none: out->verdict is SERVO_RUN_V_NONE */
bool servo_run_result(servo_run_result_t *out);

#ifdef __cplusplus
}
#endif
