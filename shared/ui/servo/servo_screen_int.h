/**
 * @file
 * @brief The SERVO screen's private seam between servo_screen*.c, the screen,
 * servo_workbench.c, its task strip, TEST page and TARGET row
 * (servo_workbench_int.h), servo_settings_panel.c, its settings pages and
 * the panels they open, servo_test_panel.c, its automatic test, and
 * servo_limit_panel.c, its limit run: the profiles, the pages' rows, the
 * state they read and write, the functions each calls of the others, and
 * the small helpers they inline.  Three headers it includes need no state
 * and stand alone: servo_screen_layout_int.h, the layout;
 * servo_screen_enums_int.h, the enumerations; servo_limit_int.h, LIMIT
 * RUN's functions.  Nothing outside shared/ui includes this header; the
 * screen's interface is servo_screen.h.
 *
 * The state is one object, `s`, defined in servo_screen.c, so its .bss
 * stays where psram_bss.lf puts servo_screen's.  The helpers below are
 * static inline, as they were static in the one file the screen was: GCC
 * inlines them in each file as it did.  test_ended() is static inline as
 * well.  The one file inlined it in servo_screen_service() and called it
 * out of line from three places; servo_test_panel.c inlines it at those.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "card_tree.h"
#include "gfx.h"
#include "graph_key.h"
#include "kst_panel.h"
#include "prog5v_box.h"
#include "servo_angle.h"
#include "servo_limit_int.h"
#include "servo_limrun.h"
#include "servo_node_line.h"
#include "servo_orig.h"
#include "servo_rudder_int.h"
#include "servo_run.h"
#include "servo_screen.h"
#include "servo_screen_enums_int.h"
#include "servo_screen_layout_int.h"
#include "servo_rudder_auto_panel_int.h"
#include "servo_ready_int.h"
#include "servo_sweep.h"
#include "settings.h"
#include "supply_screen.h"
#include "touch_types.h"
#include "ui_keypad.h"
#include "ui_plot.h"
#include "ui_slider.h"
#include "ui_tabs.h"
#include "ui_textkey.h"
#include "ui_footer.h"
#include "ui_setlist.h"
#include "ui_value_gate.h"
#include "ui_widgets.h"
#include "ui_workbench.h"

/** @brief The top of a standard servo's rating.  A set point raised past
 *         it is applied only after the HV warning is held for two seconds. */
#define STD_SERVO_V_MAX 6.0f
_Static_assert(KST_PANEL_STD_MV == 6000,
               "the programmer's standard-servo ceiling is STD_SERVO_V_MAX");

/*
 * A pulse needs a pause before the next frame.  STANDARD PWM, WIDE and
 * NARROW 760 keep one of at least 1ms -- a 100% margin on the 1ms a
 * standard servo's own decoder needs -- so their fastest frame rate is
 * 1 / (longest pulse + 1ms): 333Hz for 2000us.  The heli profiles run
 * at their published rates, which leave less, so theirs is set by the
 * profile and a pause of at least 0.5ms.
 */
#define PWM_MIN_PAUSE_US  1000u  /**< the shortest pause after a pulse of a standard profile, us */
#define HELI_MIN_PAUSE_US 500u  /**< the shortest pause after a pulse of a heli profile, us */
/** @brief Above this a frame rate needs the warning: an analogue servo overheats. */
#define SAFE_RATE_HZ      60u

/** @brief A profile the bench drives; k_types in servo_screen.c holds them. */
typedef struct {
    const char     *name;  /**< the profile's name */
    uint16_t        min_us;      /**< PULSE MIN, us                       */
    uint16_t        center_us;   /**< PULSE CENTER, us                    */
    uint16_t        max_us;      /**< PULSE MAX, us                       */
    const uint16_t *rates;       /**< the frame rates offered, Hz           */
    uint8_t         rate_count;  /**< how many rates `rates` holds */
    uint16_t        default_hz;  /**< the rate a profile starts with, Hz */
    uint16_t        max_hz;      /**< the profile's ceiling; 0 is the pause */
    bool            heli;        /**< choosing it needs the warning          */
} servo_type_t;

/* The profiles, in servo_screen.c. */
#define TYPE_COUNT 5  /**< how many profiles k_types holds */
extern const servo_type_t k_types[TYPE_COUNT];  /**< the profiles, in tab order */

/** @brief One row of the servo profile's pages. */
typedef struct {
    uint8_t      page;  /**< the page the row is on, PG_* */
    uint8_t      kind;  /**< what the row edits, R_* */
    setting_id_t id;          /**< R_SETTING                              */
    ui_text_id_t label;  /**< the row's label */
    uint8_t      col,            /**< the row's column, 0 or 1 */
                 row;            /**< the row, from the top */
    bool         wide;        /**< the value takes both columns' width    */
} ov_row_t;

#define CHOICE_MAX 10  /**< how many choices a list holds at most */
/** @brief The PORT list's most: OUTPUTS, PROG PORT 1 to 4 and the servo
 *         node's S1 to S9 (servo_node_target.h). */
#define CHOICE_SLOTS 14
/** @brief The PORT list's local entries, one column on the left while the
 *         node's ports show; its S1 to S9 a 3 x 3 grid on the right. */
#define CHOICE_LOCAL 5

/** @brief What a command means as a pulse and an angle: the profile's pulses, trim,
 * reverse and travel, as they were when a command was sent. */
typedef struct {
    uint16_t min_us;     /**< PULSE MIN, us    */
    uint16_t center_us;  /**< PULSE CENTER, us */
    uint16_t max_us;     /**< PULSE MAX, us    */
    int16_t  trim_us;  /**< added to PULSE CENTER, us */
    bool     reverse;  /**< the angle runs the other way */
    float    travel_deg;  /**< how far each way the horn is allowed, degrees */
} servo_map_t;

/** @brief A curve the far end runs and this screen no longer does; see s.dr. */
typedef struct {
    bool        on;  /**< the curve is drawn */
    sweep_t     sw;  /**< the curve */
    uint32_t    from_ms;  /**< where on the curve the far end stands, ms */
    int         speed_pct;  /**< SPEED when it was sent, percent */
    servo_map_t map;  /**< the mapping its commands were sent under */
    float       out;  /**< the output in that mapping's command units */
} sweep_drain_t;

/** @brief The newest start or resume sent, as sent; see s.start_rec. */
typedef struct {
    bool        live;  /**< the record holds a start not yet superseded */
    uint16_t    seq;  /**< the command's number */
    sweep_cfg_t cfg;  /**< the curve sent */
    int         speed_pct;  /**< SPEED sent with it, percent */
} start_rec_t;

/**
 * @brief The drag's time constant, ms: the dial's target follows the finger
 *        through a one-pole filter this slow.
 *
 * The GT911 is read every 10.5ms and the panel draws every 16.6ms, so a
 * finger moving at a steady 90deg a second reaches the screen as 0.5
 * to 2.1deg a frame where 1.5 is right; the servo is sent the same
 * beat.  20ms is about one touch read and one frame: the steps even out,
 * and the command lags a steady drag by 20ms, 1.8deg at 90deg
 * a second.
 */
#define SV_DRAG_TAU_MS 20.0f

/** @brief How close the filtered target comes to the finger's before it
 *         is set to it, degrees: well under a pulse's microsecond. */
#define SV_DRAG_SNAP_DEG 0.01f

/**
 * @brief The drag's filtered target (svs_drag_tick()).
 *
 * On from the press on the dial while the value is live, through the drag
 * and after the finger lifts until the target has reached the finger's
 * last angle.  Any other command, a stop, a disarm or a value that is no
 * longer live ends it at once: it never outlasts an arm cycle.
 */
typedef struct {
    bool  on;      /**< the filter commands the dial               */
    bool  posting; /**< the filter's own post is under way          */
    bool  restating; /**< reissue() says the held position again    */
    float goal;    /**< the finger's angle, held to TRAVEL, degrees  */
    float out;     /**< the filtered target last commanded, degrees  */
} svs_drag_filter_t;

/* The screen's state, the pages' with it. */
/** @brief The state of the SERVO screen and of the pages and panels on it. */
typedef struct {
    /* The profile in force, for this session only: STANDARD PWM at 50Hz
     * at every restart. */
    int      type;  /**< the profile in force, an index of k_types */
    uint16_t min_us;     /**< PULSE MIN, us    */
    uint16_t center_us;  /**< PULSE CENTER, us */
    uint16_t max_us;     /**< PULSE MAX, us    */
    uint16_t frame_hz;  /**< the frame rate in force, Hz */
    bool     reverse;  /**< the angle runs the other way */
    int16_t  trim_us;      /**< added to center                        */
    float    travel_deg;   /**< how far each way the horn is allowed   */
    int      speed_pct;    /**< how fast the bench slews the command   */

    float    commanded_deg;  /**< the commanded angle, degrees from center */
    float    shown_deg;    /**< what the horn is drawn at              */
    float    shown_cmd;    /**< the same, as the far end's command     */
    float    measured_deg;  /**< the angle the encoder measures, degrees from center */
    bool     have_feedback;  /**< a measured angle is on show */
    /* The output encoder's last reading (servo_screen_encoder()). */
    bool     enc_valid;  /**< the encoder's last reading is valid */
    bool     enc_no_magnet; /**< not valid: the sensor sees no magnet     */
    uint16_t enc_raw;  /**< the encoder's last raw count */
    bool     enc_taken;    /**< ENC CENTER taken from a count since boot */
    bool     enc_exact;    /**< enc_deg holds the IMU's degrees as read   */
    float    enc_deg;      /**< those degrees, from count 0               */
    int      shown_q_enc;  /**< the angle as drawn, in hundredths         */

    bool     dragging;  /**< a finger drags the dial */
    int      drag_id;  /**< the contact that drags it */

    int      shown_q_deg; /**< the position as drawn, in tenths          */
    bool     driving;     /**< the output is being held somewhere */
    float    pulse;       /**< phase of the grip's breathing      */
    int      drawn_pulse[2];  /**< what each buffer drew as the grip's pulse */

    servo_cmd_t pending;  /**< the command waiting to be posted */
    /** @brief The target a start hold, its steps or a run began on: what
     *         their ARMs and drives are for (svs_order_at()). */
    order_target_t order_at;
    bool     order_on;    /**< order_at is one under way */
    /* The knob's position command waiting in `pending`: valid while
     * post_count is still knob_post, with what to put back if it is
     * withdrawn -- the commanded angle before the knob, and whether a
     * position was pending before it. */
    bool     knob_live;  /**< the knob's command is waiting in `pending` */
    bool     knob_had_cmd;  /**< a command was pending before the knob's */
    bool     knob_had_driving;  /**< the output was being driven before the knob's command */
    uint32_t knob_post;  /**< the post count at which the knob's command was posted */
    float    knob_prev_deg;  /**< the commanded angle before the knob's command, degrees */
    /** @brief A finger owned the dial at some point since
     * servo_screen_knob_frame(). */
    bool     knob_finger;
    /** @brief The settings, a sweep or a test owned the horn at some point since
     * servo_screen_knob_frame(), even if it let go again before the turn is
     * applied. */
    bool     knob_owned;

    /*
     * Arming, which this screen needs as much as MOTOR & ESC does: until the
     * bench is armed the IOmcu writes a pulse of length zero to every
     * PWM pin, so dragging the horn moves nothing and shows nothing on a
     * scope.  The gesture is ui_widgets' -- the same two seconds and the same
     * fade as the other screen's, because it is the same control.
     */
    /* Whether the commanded value follows its controls (ui_value_gate.h):
     * the bench's report, an ARM posted whose arm has not landed yet --
     * collected by the panel, which arms only once the release it owes has
     * been written -- and a DISARM or STOP not yet answered.  gate.armed is
     * what the ARM button reads. */
    ui_value_gate_t gate;  /**< whether the commanded value follows its controls */
    /** @brief The bench is armed for any role, the motor's included: what keeps the
     * programmer off the port while the motor is armed and this screen's
     * surfaces are not (servo_screen_set_bench_armed()). */
    bool       bench_armed;
    /** @brief The rotary knob answers (servo_screen_set_knob()): RUDDER's
     *         step keys stay hidden while its setting is on too. */
    bool       knob_answers;
    /** @brief The commanded value is the surface's rest and nothing has been
     * commanded since: it follows the rest through a change of profile. */
    bool       at_rest;
    ui_hold_t  arm;  /**< ARM / DISARM's hold */
    bool       arm_down;   /**< a press is on the ARM button          */
    int        arm_id;     /**< which contact it is                   */
    uint32_t   arm_rev;  /**< a count of ARM's look */
    uint32_t   drawn_arm[2];  /**< arm_rev as each buffer drew it */
    bool       drawn_stops[2]; /**< armed or arm asked as each buffer drew ARM */

    gfx_rect_t arm_btn;          /**< ARM / DISARM                     */
    gfx_rect_t center_btn;       /**< CENTER; empty off LIVE           */
    gfx_rect_t sweep_btn;        /**< SWEEP                            */
    gfx_rect_t release_btn;      /**< RELEASE                          */
    bool       kst_shown;        /**< a session had the left column      */
    bool       kst_held;         /**< and a port: ARM takes no press      */
    bool       sup_held;         /**< the port holds the supply: SET is dim */
    uint32_t   drawn_kst[2],     /**< kst_panel_revision() as each buffer drew it */
               drawn_kst_hold[2];  /**< kst_panel_hold_revision() as each buffer drew it */
    ui_slider_t speed;  /**< SPEED's slider */

    /* The servo rail's live power, from its meter (svs_rail_now()): the line
     * of readings and the plot under it. */
    ui_plot_t      power;  /**< the servo rail's power plot */
    /** @brief The rbmod carrier's PROG 5V, from the channel that watches
     *  it (prog5v_box_last()): the plot of LIVE, SWEEP and RUDDER while
     *  the servo is on the carrier's programming port; the PROG 5V
     *  box @ref p5 adds its points as it ticks. */
    ui_plot_t      p5_power;
    /** @brief What the SET row and the plot of LIVE, SWEEP and RUDDER show
     *  as one number (drive_frame()): a change repaints them. */
    uint32_t       drv_sig;
    supply_state_t sup;  /**< SUPPLY's state as last read */
    bool           have_sup;  /**< sup holds a state */
    uint32_t       power_rev;  /**< a count of the power line's look */
    uint32_t       drawn_power[2];  /**< power_rev as each buffer drew it */
    /** @brief The supply was the panel's model when the line was drawn: the pill. */
    bool           model_shown;
    /* The meter, as the panel last said it (servo_screen_source()), and the
     * INA3221's last CH1 window (servo_screen_window()). */
    servo_source_id_t source;  /**< the meter in force */
    /* The change count the meter in force was decided at
     * (servo_source_changes()): an answer from an earlier poll is not taken
     * over it. */
    bool              have_changes;  /**< the change count the meter was decided at is known */
    uint32_t          changes;  /**< the change count the meter in force was decided at */
    sense_link_win_t  win;  /**< the INA3221's last CH1 window */
    bool              have_win;  /**< win holds a window */
    /* The INA3221 channel that watches the target (lim_meter_note()). */
    bool              fast_known; /**< fast is the channel of the last look */
    bool              fast_new;   /**< it changed, at fast_ms */
    uint8_t           fast;       /**< settings_sensors_fast() then */
    uint32_t          fast_ms;    /**< the time of its last change, ms */
    /* Why the INA3221 is not the meter now, and why and at which change
     * count it last stopped being it (servo_screen_source_why(),
     * servo_screen_source_dropped()). */
    servo_source_why_t src_why;  /**< why the INA3221 is not the meter now */
    bool               have_drop;  /**< the INA3221 stopped being the meter at some time */
    servo_source_why_t drop_why;  /**< why it last stopped being the meter */
    uint32_t           drop_at;  /**< the change count at which it stopped */
    /* The CURRENT row: what it shows (cur_key_of()), and its own count of
     * changes, so a changed digit repaints its value and not the card. */
    int32_t        cur_key;  /**< what the CURRENT row shows, as one number */
    uint32_t       node_wins; /**< the node channel packets plotted to,
                                   servo_node_drive_wins() */
    uint16_t       node_period_ms; /**< the node stream's period the
                                   plot's points are at, ms; 0 none */
    uint8_t        feed_node; /**< the node port the power plot's samples
                                   are of, 0 the local meter's */
    uint32_t       cur_rev;  /**< a count of the CURRENT row's changes */
    uint32_t       drawn_cur[2];  /**< cur_rev as each buffer drew it */

    /*
     * The supply's set points and output, SUPPLY's own: OUTPUT ON is the
     * same two-second hold, OFF the same tap.  What is drawn is compared
     * with SUPPLY every frame, so a change made there, a cap that moved or
     * the output going off shows here at once.
     */
    gfx_rect_t out_btn;  /**< the OUTPUT ON / OFF button */
    ui_hold_t  out_hold;  /**< OUTPUT ON's 2s hold */
    bool       out_down;  /**< a finger is on the button */
    int        out_id;  /**< the contact on the button */
    bool       out_press_on;  /**< the press began as OUTPUT OFF       */
    bool       out_on;        /**< the output as last drawn              */
    float      sup_v,            /**< the voltage set point as last seen, V */
               sup_i;            /**< the set points as last seen           */
    uint32_t   sup_rev;  /**< a count of the set points' look */
    uint32_t   drawn_sup[2];  /**< sup_rev as each buffer drew it */
    /** @brief The programming ports' own 5V on a board that switches it
     *  (the rbmod carrier): the PROG 5V box in the power plot's place
     *  (prog5v_box.h). */
    prog5v_box_t p5;
    /* The question or the HV warning waiting for its answer: a set point
     * typed on the SET row while the output is live or raised past a
     * standard servo's rating (ASK_SET), OUTPUT ON
     * with a set point past that rating (ASK_ON) and TEST's
     * steps past it (ASK_TEST), each on the HV warning's two-second hold
     * (hv), the hold the profile warning takes; or the restore question,
     * YES or NO, and the HV warning after a YES past that rating
     * (ASK_RESTORE). */
    struct {
        bool      open;  /**< the question or the HV warning is open */
        bool      hv;  /**< the HV warning is up, not the question */
        bool      grey;      /**< its hold as last drawn: refused */
        int       purpose;   /**< ASK_SET, ASK_ON, ASK_TEST or ASK_RESTORE */
        int       target;    /**< KT_SUP_V or KT_SUP_I: what was typed */
        uint32_t  off_count; /**< supply_screen_off_count() at asking  */
        uint32_t  stops;     /**< the screen's stop count at asking     */
        uint32_t  off_asks;  /**< supply_screen_off_asks() at asking    */
        float     v,             /**< the voltage set point asked for, V */
                  i;             /**< the current set point asked for, A */
        ui_hold_t hold;  /**< the HV warning's 2s hold */
        bool      down;  /**< a finger is on its button */
        uint32_t  rev;  /**< a count of its look */
    } ask;  /**< The question or the HV warning waiting for its answer. */
    uint32_t drawn_ask[2];  /**< ask's rev as each buffer drew it */
    /** @brief Stops seen (servo_screen_cancel_arm()), for the question above. */
    uint32_t stops;

    /**
     * @brief The function shown (servo_fn_t): the hub, or the function
     *        screen entered last.
     *
     * The task under it (ui_workbench.h's strip, never drawn) is the one
     * the function's panels draw on: LIVE for LIVE and SWEEP, TEST for TEST
     * and LIMIT RUN, RUDDER for RUDDER and RUDDER AUTO, PROGRAM for KST and
     * HITEC.
     */
    uint8_t      fn;
    ui_wb_strip_t wb;  /**< the task strip under the function shown */
    uint8_t      run_list;      /**< RL_*: a page of rows open */
    /** @brief Whether a panel or the programmer covered the left column when the
     * buffer was last drawn: a change repaints it whole. */
    bool         drawn_cover[2];
    /* The footer's and the PORT button's press, and the hub's tiles':
     * FP_*, the contact, and a count of their look. */
    uint8_t      fp_pressed;    /**< FP_*: what is pressed */
    uint8_t      fp_id;         /**< the contact pressing it */
    int16_t      fp_tile;       /**< the tile pressed, -1 for none */
    uint32_t     fp_rev;        /**< a count of the presses' look */
    uint32_t     drawn_fp[2];   /**< foot_sig() as last drawn, per buffer */
    /* The SETTINGS list open on the hub or a function screen
     * (ui_setlist.h), and its count of changes. */
    ui_setlist_t sl;            /**< the SETTINGS list (ui_setlist.h) */
    uint32_t     sl_rev;        /**< a count of the list's changes */
    uint32_t     drawn_sl[2];   /**< sl_rev as last drawn, per buffer */
    uint32_t     drawn_hub[2];  /**< what the hub drew last, per buffer */
    /* The panels over the left column. */
    int          ov_pressed;  /**< what the press on a page or a panel is on, OP_* */
    int          ov_row;  /**< the row it is on, an index of k_rows */
    uint8_t      ov_id;  /**< the contact pressing it */
    bool         ov_have;  /**< a press is held */
    ui_keypad_t  kp;  /**< the number keypad */
    int          kp_target;  /**< what the keypad types, KT_* */
    setting_id_t kp_setting;  /**< the setting the keypad types when kp_target is KT_SETTING */
    ui_textkey_t tk;  /**< the keyboard for a name */
    struct {
        bool  open;  /**< the list is open */
        int   target;  /**< what the list chooses, CH_* */
        setting_id_t id;  /**< the setting the list chooses with CH_ENUM */
        char  title[48];  /**< the list's title */
        char  labels[CHOICE_SLOTS][64]; /**< each choice's text */
        int   values[CHOICE_SLOTS];  /**< the value of each choice */
        int   count;  /**< how many choices the list holds */
        int   pressed;  /**< the choice pressed, -1 for none */
        /** @brief Bit k: choice k is refused, its label the reason. */
        uint16_t refused;
        /** @brief port_name_moved()'s number: what the PORT list's labels
         *         were written from. */
        unsigned names;
    } ch;  /**< The choice list open over the left column. */
    struct {
        bool      open;  /**< the warning is open */
        int       type;  /**< the profile asked for, an index of k_types */
        uint16_t  hz;  /**< the frame rate asked for, Hz */
        ui_hold_t hold;  /**< the warning's 2s hold */
        bool      down;  /**< a finger is on its button */
        uint32_t  rev;  /**< a count of the warning's look */
    } warn;  /**< The profile warning waiting for its answer. */
    uint32_t drawn_warn[2];  /**< warn's rev as each buffer drew it */
    uint8_t  drawn_save[2];  /**< the save state, save_state(), as each buffer drew it */

    servo_rate_state_t rate_st;   /**< what became of the rate rate_hz    */
    uint16_t           rate_hz;   /**< the rate asked for, Hz */

    /* The sweep: the same curve the IOmcu runs, on this screen's own
     * clock, to draw the horn by. */
    bool        sweep_able;      /**< the IOmcu speaks 4.2 or later  */
    /*
     * The pause whose HOLD what the screen expects of the far end rests on,
     * or 0.  Set by a PAUSE of a sweep the far end is known to run.  Kept
     * by everything that carries that pause on: its resume and the resume
     * said again, a position said again under a changed profile, and a
     * further PAUSE before the resume is acknowledged -- that HOLD holds
     * what the first pause left.  Ended by the acknowledgement of a start
     * or a resume (the far end then moves on its own), and by anything
     * that sets a new origin: stop_sweep() -- a drag, CENTER, RELEASE, a
     * curve restarted, a disarm, leaving, the link going -- and
     * start_sweep() -- SWEEP, or a PAUSED that starts a changed curve.
     * Every command carries it (from_pause); the panel drops those of a
     * pause it lets go of, and the screen takes that let-go exactly while
     * it is still set to that pause (servo_screen_released()).
     */
    uint16_t    lineage;  /**< the pause whose HOLD the screen expects of the far end, 0 for none */
    bool        surfaces;        /**< a surface is bound to sweep          */
    /* The tap's phase of the pause in force, and for a resume asked before
     * that pause's HOLD was acknowledged, where its replay starts: the
     * output the far end held, once that acknowledgement says it. */
    uint32_t    pause_tap_ms;  /**< the tap's phase of the pause in force, ms */
    /** @brief the resume's origin is set, before its pause's HOLD is acknowledged */
    bool        resume_from_set;
    uint16_t    resume_pause_seq;  /**< the pause the resume was asked for */
    /** @brief the output the far end held, the resume's replay origin, degrees */
    float       resume_from_cmd;
    bool        sweeping;  /**< a sweep runs on this screen's clock */
    bool        paused;          /**< a sweep held by PAUSE: HOLD posted   */
    /** @brief SPEED as the sweep ran when PAUSE was tapped: the far end slews at it
     * until the HOLD reaches it, whatever the slider says meanwhile, since
     * a paused slider sends nothing. */
    int         pause_speed_pct;
    /* And where the output was drawn at the tap, which the replay of the
     * acknowledgement interval starts from. */
    float       pause_from_cmd;  /**< where the output was drawn at the tap, degrees */
    /** @brief Which pause stands, so an acknowledgement is applied to its own. */
    uint16_t    pause_seq;
    bool        sweep_ended;     /**< the next command ends it             */
    sweep_t     sw;  /**< the sweep curve */
    uint32_t    clock_ms;  /**< the screen's clock, ms */
    float       clock_frac_ms;  /**< the fraction of a millisecond not yet in clock_ms */
    /* Without feedback: the last second and a half of where the output
     * has been drawn, to start from where the far end's output starts. */
    struct {
        uint32_t t;    /**< the clock when the output was drawn, ms */
        float    cmd;  /**< the output as drawn, as the far end's command */
    } trail[64];       /**< the output as drawn lately, a ring, trail_head the next slot */
    uint8_t     trail_head,      /**< the trail's next slot */
                trail_n;         /**< the points the trail holds */
    /*
     * A start or a resume asked for and not yet acknowledged: the far end
     * is not known to move yet, so the curve is not drawn; the output goes
     * on as it was (servo_screen_sweep_started()).  The phase the curve
     * would begin moving from: 0 for a start, the kept one for a resume.
     */
    bool        awaiting;  /**< a start or resume was asked for and not acknowledged */
    uint32_t    await_phase_ms;  /**< the phase the curve begins moving from, ms */
    /*
     * The far end runs a curve this screen has stopped drawing as its own:
     * a PAUSE whose HOLD is not yet acknowledged, or a curve replaced by a
     * start not yet acknowledged.  It is drawn on as the far end runs it --
     * its curve, SPEED and the pulse mapping its commands were sent under
     * -- for at most OUT_DEFAULT_TIMEOUT_MS, the longest the far end runs a
     * sweep it has not heard.  out is the output in that mapping's command
     * units, chased as the far end slews it.
     */
    sweep_drain_t dr;  /**< the sweep the far end still runs */
    /** @brief The mapping the last sweep command was sent under. */
    servo_map_t posted_map;
    /*
     * Sweep commands are numbered; the newest start or resume is kept with
     * the curve it was sent with, and the wait for it is ended by its own
     * acknowledgement or a later repeat's (servo_screen_sweep_started()).
     * The SPEED each of the last 8 sweep commands was sent with, by
     * number, for the one acknowledged.
     */
    uint16_t    start_seq;  /**< the number of the newest sweep command */
    start_rec_t start_rec;  /**< the newest start or resume as sent */
    struct {
        uint16_t seq;        /**< the command's number */
        int16_t  speed_pct;  /**< the SPEED it was sent with, percent */
    } sent_speed[8];         /**< the last 8 sweep commands' SPEED, by number */
    /*
     * The sweep button's last tap and the screen as it was before it, while
     * its command has not left: a second tap in the same pass undoes both,
     * since the far end never heard the first.  post_count counts commands
     * posted, so another command posted since makes the tap's command gone.
     */
    struct {
        servo_cmd_t pending;  /**< the sweep command the tap posted */
        sweep_t     sw;  /**< the sweep curve before the tap */
        bool        sweeping,    /**< sweeping before the tap */
                    paused,      /**< paused before the tap */
                    awaiting,    /**< awaiting before the tap */
                    sweep_ended,  /**< sweep_ended before the tap */
                    driving;     /**< driving before the tap */
        uint32_t    await_phase_ms;  /**< await_phase_ms before the tap */
        float       commanded_deg;  /**< commanded_deg before the tap */
        sweep_drain_t dr;  /**< dr before the tap */
        start_rec_t start_rec;  /**< start_rec before the tap */
        uint16_t    pause_seq,   /**< pause_seq before the tap */
                    resume_pause_seq,  /**< resume_pause_seq before the tap */
                    lineage;     /**< lineage before the tap */
        uint32_t    pause_tap_ms;  /**< pause_tap_ms before the tap */
        float       pause_from_cmd,  /**< pause_from_cmd before the tap */
                    resume_from_cmd;  /**< resume_from_cmd before the tap */
        int         pause_speed_pct;  /**< pause_speed_pct before the tap */
        bool        resume_from_set;  /**< resume_from_set before the tap */
    }           undo;  /**< The sweep button's last tap and the screen as it was before it. */
    bool        toggle_live;  /**< the sweep button's command is live */
    servo_cmd_kind_t toggle_kind;  /**< the kind of the sweep button's command */
    uint32_t    toggle_post;  /**< the post count at which the sweep button's command was posted */
    uint32_t    post_count;  /**< the commands posted */

    /* Changes to what a command carries -- the profile, the pulses, trim,
     * travel -- and how many there had been when ARM was asked for. */
    uint32_t profile_rev;  /**< the changes to what a command carries */
    uint32_t arm_profile_rev;  /**< profile_rev when ARM was asked for */
    bool     arm_own;          /**< the bench's ARM is one this screen asked:
                                    not the RECEIVER screen's */
    bool     rx_arm;           /**< the RECEIVER screen asked the bench's ARM
                                    (servo_screen_rx_post()) and has not
                                    ended it: this screen's ARM-side effects
                                    (the profile backstop, the rest said
                                    again) leave it alone */

    /*
     * The automatic test: the run, START TEST's hold, HV SERVO, and what the
     * left card shows of it.  HV SERVO is for the session only and off at
     * every restart, as a profile that can destroy a servo is.
     */
    servo_test_t test;  /**< the automatic test's run */
    bool      test_hv;       /**< HV SERVO: 7.4 and 8.4V run           */
    ui_hold_t test_hold;  /**< START TEST's hold */
    bool      test_down;  /**< a finger is on START TEST */
    uint32_t  test_rev;  /**< a count of the test card's look */
    uint32_t  drawn_test[2];  /**< test_rev as each buffer drew it */
    /*
     * DUT's KST EXPERT MODE row (SET_KST_EXPERT): ON after a 2s hold, OFF
     * with a tap.  kx_down while a hold of it runs; kx_rev counts what its
     * value shows, drawn_kx what each buffer has of it.
     */
    ui_hold_t kx_hold;       /**< the row's 2s hold to ON           */
    bool      kx_down;       /**< that hold runs                     */
    uint32_t  kx_rev;        /**< counts what the row's value shows  */
    uint32_t  drawn_kx[2];   /**< kx_rev as each buffer drew it      */
    uint32_t  now_ms;        /**< the panel's clock, servo_screen_clock() */
    bool      have_now;  /**< now_ms holds the panel's clock */
    bool      link_up;  /**< the link to the IOmcu is up */
    bool      enc_held;      /**< IOmcu holds the encoder on (set_enc_held) */
    uint8_t   imu_axis;      /**< the IMU's AXIS, 0 X (set_imu_axis)   */
    bool      imu_neg;       /**< its SIGN negative                     */
    uint32_t  imu_zero_gen;  /**< the IMU's zero generation (set_imu_zero) */
    uint32_t  imu_settle_ms; /**< the IMU filter's settle, ms (set_imu_settle) */
    uint8_t   nod_axis;      /**< the angle node's AXIS, 0 X (set_node_axis) */
    bool      nod_neg;       /**< its SIGN negative                     */
    uint32_t  nod_zero_gen;  /**< its zero generation (set_node_zero)   */
    servo_node_line_t nod_line; /**< its gravity, and the hinge line a run
                                     measures about (servo_node_line.h)   */
    uint32_t  nod_settle_ms; /**< its filter's settle, ms (set_node_settle) */
    int       test_note;     /**< servo_str_t the engine refused a START
                                  with, 0 none; test_why() is live      */
    int       test_file;     /**< its files' number; 0 not yet, -1 none */
    bool      test_report;   /**< the card took its .TXT whole          */
    bool      test_off;      /**< USER LOGS off at its start: no file  */
    const char *test_blocked_seen; /**< test_why() at the last tick     */
    bool      test_online_seen;  /**< the supply answering, likewise    */
    bool      test_box;      /**< the left card shows the run          */
    bool      test_seen;     /**< the run was running when last looked */
    bool      test_on_ina;   /**< the run reads the INA3221's windows   */
    /*
     * ARM + START on TEST (servo_test_ready.c): the press on the footer's
     * hold is the overlay's (OP_TEST_START); the run's settings as they
     * read when the hold fired, which the run starts on after the steps.
     */
    servo_test_cfg_t test_snap;  /**< the settings at the hold's end    */
    /*
     * SUPPLY's set points go back to what they were before a run once it
     * is over, whichever screen is up (servo_screen_service()): only once
     * its OFF has gone, a sample taken after that shows the output off,
     * nothing would switch it on, and nobody has set them since it ended.
     */
    bool      test_restore;  /**< SUPPLY's set points go back to what they were before a run */
    uint8_t   restore_stage; /**< RS_* below                             */
    uint32_t  restore_ms;    /**< the clock at the stage's start         */
    float     test_v0,           /**< the voltage set point before the run, V */
              test_i0;           /**< before the run                     */
    float     test_v1,           /**< the voltage set point as the run left it, V */
              test_i1;           /**< as the run left them               */
    uint32_t  test_sig;      /**< what the box last showed              */

    /*
     * The limit run (servo_limrun.h): the limit search on the INA3221's
     * windows, and with LIMIT RUN at SEARCH+PROG, LEFT ANGLE and RIGHT
     * ANGLE of a KST or Chaservo servo on the programming port lowered.
     * LIMIT RUN's ARM + START starts it; its left card shows it.  One of
     * the runs at a time.
     */
    servo_limrun_t lim;  /**< the limit run */
    bool      lim_prog;      /**< LIMIT RUN: SEARCH+PROG, for the session */
    bool      lim_pulses;    /**< SERVO PULSES at 1000-2000, session */
    ui_hold_t lim_hold;      /**< ARM + START on LIMIT RUN              */
    bool      lim_down;      /**< a finger on it, the hold not fired    */
    /** @brief The run the hold fired: the settings as they read then, the
     *  mode and SERVO PULSES as chosen (lim_start() judges them). */
    servo_limrun_cfg_t lim_cfg;
    bool      lim_seen;      /**< it was running when last looked       */
    bool      lim_safe_due;  /**< it ended: SAFE once its last command
                                  is taken (lim_safe_follow())           */
    /** @brief The run ended in a session and its LEAVE is on its way: the box,
     *  not the programmer, stays on the left card, and the programmer's
     *  run ends once the LEAVE has (lim_end_due). */
    bool      lim_leaving;
    bool      lim_connect_due; /**< a node port: the CONNECT waits (nr_connect()) */
    uint8_t   lim_fam;      /**< the family the programmer's run began as */
    bool      lim_end_due;  /**< the programmer's run ends once the LEAVE has ended */
    /** @brief It ended as FAIL: the supplies go off once the programmer's run
     *  has ended (lim_seam_ended()), after a LEAVE on its way. */
    bool      lim_off_due;
    int       lim_file;      /**< its report's number; 0 not yet, -1 none */
    bool      lim_report;    /**< the card took the report whole       */
    bool      lim_off;       /**< USER LOGS was off at its start        */
    const char *lim_note;    /**< why the last START was refused, or NULL */
    uint32_t  lim_changes;   /**< the meter's change count at the start */
    uint32_t  lim_sig;       /**< lim_signature() as last drawn         */
    /* What the run drives, as lim_start() read it: the card words it in
     * the language of the moment (servo_target_line(), nr_port_line()),
     * the report in the
     * run's (servo_limrun_cfg_t's output). */
    struct {
        uint8_t  node;       /**< k on node port S<k>, else 0             */
        uint8_t  target;     /**< 0 the outputs, 1 + n programming port n */
        uint8_t  gpio;       /**< that port's GPIO, or SERVO_SCREEN_NO_PIN */
        bool     pwm;        /**< that port renders its pulse             */
        bool     known;      /**< a binding was read                      */
        uint64_t pins;       /**< the surface GPIOs, bit n = GPIO n       */
        uint8_t  proto;      /**< the protocol they are bound as          */
    } lim_out;               /**< what the run drives, as lim_start() read it */
    /* The outbox the logger last peeked, PEEK_*, and whose files' number
     * comes back (servo_screen_test_files()). */
    uint8_t   peek_from;     /**< the outbox last peeked, PEEK_*     */
    servo_test_out_t peek_kind;  /**< the kind of the outbox last peeked */
    uint8_t   files_from;    /**< the outbox of the last OPEN taken  */
    /** @brief The logger has an OPEN or an END of the last run not answered yet
     * (servo_screen_test_logger_busy()). */
    bool      logger_busy;
    /** @brief The mount each run's number came on, by PEEK_*: GRAPH opens
     *  the file on that card only (servo_graph_key.c). */
    unsigned  gk_mount[3];
    /** @brief The folder the logger wrote each run's file to, by PEEK_*:
     *  USER LOG FOLDER as it stood, or the servo's `Servos/<id>`.  GRAPH
     *  reads the run's file there, whatever the setting says since
     *  (servo_graph_key.c). */
    char      gk_dir[3][CARD_RUN_DIR_MAX];
    /** @brief Each run's CSV, or its lone report, as the logger named it,
     *  by PEEK_*; "" until the answer (servo_screen_test_files_at()). */
    char      files_name[3][SERVO_NAME_SIZE];
    /** @brief GRAPH as LIMIT RUN's card and TEST's box drew it last, by
     *  graph_key_card_t; empty where it was not drawn. */
    gfx_rect_t gk_rect[3];

    uint32_t ctrl_rev;  /**< a count of the controls' look */
    uint8_t  drive_target; /**< 0 the outputs, 1 + n programming port n */
    uint8_t  drive_pin;    /**< that port's GPIO, or SERVO_SCREEN_NO_PIN */
    bool     drive_pwm;    /**< that port renders its pulse              */
    uint64_t pins;         /**< the surface GPIOs, bit n = GPIO n        */
    uint8_t  pin_proto;    /**< the protocol they are bound as, 0 none known */
    bool     sbus_known;   /**< the S.BUS frame counts were read         */
    bool     sbus_scale_old; /**< the IOmcu sends FUTABA only (before 4.56) */
    uint16_t sbus_frames;  /**< S.BUS frames sent, modulo 65536          */
    uint16_t sbus_not_sent; /**< due times that found the pin busy       */
    bool     pins_known;   /**< a binding was read                       */
    uint32_t drawn_ctrl[2];  /**< ctrl_rev as each buffer drew it */
    unsigned drawn_mask;  /**< the parts drawn into each buffer, a bit a part */
    /**
     * @brief The dial's own count of changes: the horn's angle, the
     * commanded angle and the MEASURED reading, which move every frame of a
     * sweep or a drag.  On LIVE with nothing over the card a change repaints the
     * horns' boxes, as the buffer drew them and as they are now, and the
     * numerals that follow them -- not the two cards (svs_render()).
     */
    uint32_t dial_rev;
    uint32_t drawn_dial[2];  /**< dial_rev as each buffer drew it        */
    float    drawn_deg[2];   /**< the horn's angle as each buffer drew it */
    float    drawn_cmd[2];   /**< the commanded one behind it            */
    bool     drawn_ghost[2]; /**< and whether that one was drawn         */
    svs_drag_filter_t df;    /**< the drag's filtered target, svs_drag_tick() */
    rudder_t rud;            /**< RUDDER's task (servo_rudder_int.h)     */
    rauto_ui_t ra;           /**< RUDDER AUTO (servo_rudder_auto_panel_int.h) */
    svs_ready_t rdy;         /**< READY and ARM + START (servo_ready_int.h) */
} servo_screen_state_t;

/** @brief The state, in servo_screen.c. */
extern servo_screen_state_t s;

/* --- the screen's side, servo_screen*.c, which the other four files call */

/* The profile in force (apply_profile()) and the one asked for, which
 * opens the warning first where it can destroy a servo (ask_profile()). */
void apply_profile(int t, uint16_t hz);
void ask_profile(int t, uint16_t hz);
/**
 * @brief The commanded position said again under a changed profile.
 */
void reissue(void);
/**
 * @brief @p text in lines of at most @p cells cells of face @p f, from
 *        (@p x, @p y) down by @p pitch px, each broken at the last double
 *        space that keeps it within them, or else at the last single space.
 * @param c the canvas, or NULL to count the lines only
 * @param x the lines' left edge, px
 * @param y the first line's top, px
 * @param pitch from line to line, px
 * @param text the text
 * @param cells the cells a line holds
 * @param ink the text's colour
 * @param f the face
 * @return the lines it takes
 */
int wrap_text(gfx_canvas_t *c, int x, int y, int pitch, const char *text,
              int cells, gfx_color_t ink, const gfx_font_t *f);

/* A pulse as an angle (us_to_deg() below), and the commands a run posts
 * as a finger's: a command (post()), RELEASE (release()), and the sweep
 * ended (stop_sweep()) or as SETUP sets it (sweep_cfg_now()). */
/**
 * @brief Converts a pulse to an angle in the profile in force, REVERSE
 *         included.
 *
 * @param us the pulse, us
 * @return the angle, degrees from center
 */
float us_to_deg_f(float us);
/**
 * @brief Posts a command to the output, which the next frame sends.
 *
 * @param kind the command
 * @param us the pulse the command carries, us
 */
void post(servo_cmd_kind_t kind, uint16_t us);
/** @brief Posts RELEASE and rests the commanded value. */
void release(void);
/** @brief DISARM asked of an armed bench: the value leaves LIVE now.  Also
 *         the automatic test's end on an error (servo_test_abort_error()). */
void svs_ask_disarm(void);
void stop_sweep(void);
sweep_cfg_t sweep_cfg_now(void);

/* Whether a run is under way, told to the panel where it changes, and a
 * supply sample as a run reads it: both runs' (servo_screen_on_testing()). */
/** @brief Tells the panel whether a run is under way and whether one holds the
 *         bench, where that changes. */
void test_tell(void);
servo_test_reading_t test_reading_of(const supply_state_t *st);

/* What an edge of the value's state does: into LIVE, the value is the
 * rest; out of LIVE, a run ends as @p why, and so does every motion. */
void value_edge(ui_value_edge_t edge, servo_test_abort_t why);

/* --- servo_settings_panel.c's side, which the screen calls --------------- */

/* Every panel shut: the keypad, the keyboard, the list, the warning and the
 * question (close_panels()); and, once a set point's keypad is done, the
 * page under them repainted (close_alone()). */
/**
 * @brief Shuts every panel: the keypad, the keyboard, the list, the warning
 *         and the question.
 */
static inline void close_panels(void)
{
    ui_keypad_close(&s.kp);
    ui_textkey_close(&s.tk);
    s.kp_target = KT_NONE;
    s.ch.open   = false;
    s.warn.open = false;
    s.warn.down = false;
    ui_hold_reset(&s.warn.hold);
    s.ask.open  = false;    /* a set point not applied is dropped */
    s.ask.down  = false;
    ui_hold_reset(&s.ask.hold);
}

/**
 * @brief A set point's keypad, or the question after it, is done: the task's page
 * shows again under the panel that went.
 */
static inline void close_alone(void)
{
    close_panels();
    servo_invalidate();
}

/** @brief The rows of the pages, page by page, and their count. */
extern const ov_row_t k_rows[];
extern const int k_row_count; /**< The rows k_rows holds. */

/**
 * @brief Row @p i's rectangle: on SETTINGS' pages its column, or both for a
 *        wide one, UI_TAP_MIN tall; on a run's, its label over its value.
 * @param i the row in k_rows
 * @return the row: a tap anywhere on it edits it
 */
gfx_rect_t row_rect(int i);
/**
 * @brief Where row @p i's value is drawn: right in its row on SETTINGS'
 *        pages, under its label on a run's.
 * @param i the row in k_rows
 * @return the value's box
 */
gfx_rect_t value_rect(int i);
/**
 * @brief The list's choice @p i: two columns of CHOICE_MAX / 2; the PORT
 *        list with the node's ports, CHOICE_LOCAL on the left and the
 *        node's 3 x 3 on the right.
 * @param i the choice
 * @return its button
 */
gfx_rect_t choice_rect(int i);
/** @brief The list's CANCEL, bottom right. @return the button */
gfx_rect_t choice_cancel_rect(void);
/** @brief A warning's or the question's CANCEL, bottom right.
 *  @return the button */
gfx_rect_t warn_cancel_rect(void);
/**
 * @brief The decimals a setting's value is typed and drawn with.
 * @param id the setting
 * @return the digits of its step (settings_decimals()): 2 for 0.05, 1
 *         for 0.1, 0 for a whole step
 */
int decimals_of(setting_id_t id);
/**
 * @brief Whether a row is a TARGET or PORT PWM setting under its lock.
 * @param r the row
 * @return true when it takes no tap now
 */
bool target_locked(const ov_row_t *r);

/* OUTPUT ON with a set point past a standard servo's rating: the HV
 * warning.  The question or the warning answered: what it was about. */
/**
 * @brief Opens the HV warning for OUTPUT ON with a set point past a standard
 *         servo's rating.
 */
void ask_hv_on(void);

/**
 * @brief Why the hold of the HV warning would do nothing now: its OUTPUT ON
 *        while the PD mini does not answer or a port holds the supply.
 * @return The reason; NULL when the hold goes.
 */
const char *ask_hold_why(void);
/** @brief Applies what the question or the HV warning was about, once it is answered. */
void ask_apply(void);
/**
 * @brief A set point's keypad, SET V or SET A, over the left card inside
 *        SUPPLY's caps narrowed by its OUTPUT LIMITS (supply_screen_caps()):
 *        the one path of the SET row of LIVE, SWEEP and RUDDER and of SET A
 *        on TEST's, LIMIT RUN's and RUDDER AUTO's PD MINI rows and lists.
 *        OK puts the value typed, SUPPLY's question first while the output
 *        is live and SETTINGS, CONFIRM WHILE ON, KEYPAD is on, the HV
 *        warning first for a voltage raised past 6.0V; a programming port
 *        that holds the supply by then refuses it.
 * @param target KT_SUP_V or KT_SUP_I
 */
void svs_set_point_open(int target);
/**
 * @brief The question after a programming port let go of a live output at
 *        its own set points (supply_screen_restore_offer()): asked once no
 *        panel, press or OUTPUT ON hold stands, none inside a limit run,
 *        and closed, the HV warning after YES included, when a port holds
 *        the supply again or the output is no longer live.  Every frame.
 */
void ask_restore_follow(void);
/* A press on a page or a panel: its DOWN, and its moves and its release. */
void ov_down(const touch_event_t *evt);
/**
 * @brief Takes the moves and the release of a press that ov_down() took.
 *
 * @param evt the touch event
 */
void ov_rest(const touch_event_t *evt);
/**
 * @brief Row @p r's value as text.
 * @param r the row @param buf takes the text @param n its size
 */
void ov_row_value(const ov_row_t *r, char *buf, size_t n);
/**
 * @brief Whether the frame rate reached the pins, in two lines.
 * @param l1 takes the first @param l2 the second @param n each one's size
 * @return which line is a warning; the note is in the warning colour then
 */
servo_note_t svs_rate_note(char *l1, char *l2, size_t n);
/**
 * @brief The servo profile's row @p kind's editor opened over the left
 *        column, for the hub's list: the list, the keypad or the profile
 *        warning.
 * @param kind R_TYPE to R_REVERSE, or R_HV
 */
void svs_profile_edit(int kind);
/** @brief The choice list opened over the left column, empty, for
 *  @p target (CH_*), @p id with CH_ENUM, under @p title.
 *  @param target what it chooses @param id the setting @param title its
 *  title */
void open_choice(int target, setting_id_t id, const char *title);
/** @brief Choice @p value added under @p label, CHOICE_MAX at most.
 *  @param label its text @param value what it takes */
void choice_add(const char *label, int value);
/**
 * @brief One step of profile row @p kind: 10us for a pulse, 5us for TRIM,
 *        5° for TRAVEL, a switch for REVERSE and HV SERVO.
 * @param kind R_TYPE to R_REVERSE, or R_HV
 * @param dir +1 up, -1 down
 */
void svs_profile_step(int kind, int dir);
/**
 * @brief Profile row @p kind's value as text.
 * @param kind R_TYPE to R_REVERSE, or R_HV
 * @param buf takes it
 * @param n its size
 */
void svs_profile_value(int kind, char *buf, size_t n);
/* The panel open over the left column, and the parts a frame repaints by
 * themselves. */
void draw_overlay(gfx_canvas_t *c);
void draw_save_line(gfx_canvas_t *c);
void draw_warn_apply(gfx_canvas_t *c);
void draw_ask_apply(gfx_canvas_t *c);
/**
 * @brief The KST EXPERT MODE row's hold, each frame: SET_KST_EXPERT ON
 *        and saved when it completes, the hold dropped with its press.
 * @param dt_s the frame's time, s
 */
void kx_tick(float dt_s);
/**
 * @brief The KST EXPERT MODE row's value on DUT, the part a hold repaints.
 * @return the value's rectangle
 */
gfx_rect_t kx_value_rect(void);
/**
 * @brief Draws the KST EXPERT MODE row's value: ON in the danger colour,
 *        OFF sunk, the fill fading towards ON while its hold runs.
 * @param c the canvas
 */
void draw_kx_value(gfx_canvas_t *c);

/* --- servo_test_panel.c's side, which the other files call -------------- */

/* The automatic test. */
/** @brief Why a run cannot start now, the first check of TEST's gate
 *         (servo_test_ready.c) that is not met.  @return the text; NULL
 *         when it may */
const char *test_why(void);
/**
 * @brief The highest voltage a run would ask for: its top step, or the
 *         brown-out's start.
 *
 * @return the voltage, V
 */
float test_top_v(void);
/** @brief The steps the run's settings name, 7.4 and 8.4V only with HV
 *         SERVO on.  @param v receives their voltages; may be NULL
 *  @return their count */
uint8_t test_steps(float *v);
/**
 * @brief The steps, short: `4.8-6.0V, BROWN-OUT`, `4.8V`, `BROWN-OUT`.
 * @param b where it goes
 * @param n its size
 * @param v the steps' voltages
 * @param count how many
 * @param bo whether the brown-out walk follows
 */
void test_steps_text(char *b, size_t n, const float *v, uint8_t count,
                     bool bo);
/** @brief The run's ends: SWEEP's RANGE of the travel either side of
 *         PULSE CENTER.  @param end_lo receives the low end, us
 *  @param end_hi receives the high end, us */
void test_ends(uint16_t *end_lo, uint16_t *end_hi);
/** @brief Whether a run started now reads the INA3221.  @return true
 *         while it is the rail's meter of a measured supply */
bool test_on_ina_now(void);
/**
 * @brief The run's configuration: the settings part, as the hold reads
 *        them when it fires, then the bench part, read again as the run
 *        starts: the meter, the angle source, the firmware and the
 *        report's language.
 * @param c receives it
 */
void test_cfg(servo_test_cfg_t *c);
/** @brief The bench part of test_cfg() alone, into @p c.  @param c the
 *         configuration */
void test_cfg_bench(servo_test_cfg_t *c);
/**
 * @brief The run started on @p c, ARMED: SUPPLY's set points kept for the
 *        restore, the box shown.  A refusal of the engine is kept in
 *        s.test_note.
 * @param c the configuration
 * @return false when the engine refused it
 */
bool test_launch(const servo_test_cfg_t *c);
/**
 * @brief Ends a run now and does what that asks, the output off and the servo
 *         let go, before whatever ended it acts.
 *
 * @param why why the run ends
 */
void test_end_now(servo_test_abort_t why);
/** @brief HV SERVOS ONLY opened for a run with a step past 6.0V, naming
 *         the highest: its 2s hold arms and starts (test_hold_fired()). */
void ask_hv_test(void);
void draw_test_lines(gfx_canvas_t *c);
/* A Stall threshold no reading can pass, at (@p x, @p y), or nothing. */
void draw_test_stall(gfx_canvas_t *c, int x, int y);

/* The run against the meter in force (test_meter_follow()); every frame
 * (test_tick()) and whichever screen is up (test_restore_service()); what
 * the box shows of it, as one number (test_signature()); and the box. */
/**
 * @brief Ends the run when the meter it reads changed under it.
 *
 * @param id the meter in force
 * @param changes the change count it was decided at
 */
void test_meter_follow(servo_source_id_t id, uint32_t changes);
/** @brief Puts SUPPLY's set points back to what they were before a run, in stages. */
void test_restore_service(void);
/**
 * @brief What the box and the AUTOMATIC TEST card show of the run, as one
 *         number.
 *
 * @return a number that changes with what they show
 */
uint32_t test_signature(void);
/**
 * @brief Runs the automatic test for one frame: its timers, what it asks done
 *         and the restore.
 */
void test_tick(void);
void draw_test_box(gfx_canvas_t *c);

/** @brief An ended TEST's, as svs_error_limit() (servo_run_int.h). */
void svs_error_test(void);

/**
 * @brief A run that was running is over, however it ended: its OFF is posted
 * (test_apply()), and the restore of the set points starts waiting.
 */
static inline void test_ended(void)
{
    if (!s.test_seen || servo_test_running(&s.test)) {
        return;
    }
    s.test_seen     = false;
    svs_error_test();
    s.test_restore  = true;
    s.restore_stage = RS_OFF_POSTED;
    s.test_v1       = supply_screen_set_v();
    s.test_i1       = supply_screen_set_i();
    ++s.test_rev;
    ++s.ctrl_rev;
}

/* --- servo_graph_key.c: GRAPH on LIMIT RUN, RUDDER AUTO and TEST -------- */

/** @brief The three runs' files handed to graph_key.h as they stand now. */
void svs_gk_sync(void);
/**
 * @brief The report's name of run slot @p peek: the logger's name with
 *        .CSV made .TXT (.csv made .txt), or the lone report's as it is.
 * @param b    takes it; "" before the answer
 * @param n    bytes at @p b
 * @param peek PEEK_TEST, PEEK_LIM or PEEK_RAUTO
 */
void svs_report_name(char *b, size_t n, uint8_t peek);
/**
 * @brief The active servo's id (servo_active_id()), read once at a run's
 *        START into its configuration: the run files by it to its end.
 * @param out takes the id; "" with no servo active
 * @param n   bytes at @p out
 */
void svs_servo_id(char *out, size_t n);
/**
 * @brief Whether card @p k shows its key now.
 * @param k GRAPH_KEY_LIMIT, GRAPH_KEY_RAUTO or GRAPH_KEY_ATEST
 * @return true unless hidden
 */
bool svs_gk_shown(graph_key_card_t k);
/**
 * @brief Card @p k's key where it takes a press now: RUDDER AUTO's beside
 *        TOLERANCE, LIMIT RUN's and TEST's where their card drew it.
 * @param k the card
 * @return the key; empty where it is not shown
 */
gfx_rect_t svs_gk_rect(graph_key_card_t k);
/**
 * @brief Card @p k's key in @p r, noted as the place it takes a press; a
 *        hidden key draws nothing and takes none.
 * @param c       the canvas
 * @param k       the card
 * @param r       the key
 * @param pressed a finger is on it
 */
void svs_gk_draw(gfx_canvas_t *c, graph_key_card_t k, gfx_rect_t r,
                 bool pressed);
/**
 * @brief A tap on card @p k's key: LOGS on the file (graph_key_tap()), or
 *        the reason in the card's first line.
 * @param k the card
 * @return true when LOGS opened
 */
bool svs_gk_tap(graph_key_card_t k);
/**
 * @brief Why the last tap on card @p k's key opened nothing, while it holds.
 * @param k the card
 * @return the reason; NULL for none
 */
const char *svs_gk_note(graph_key_card_t k);
/**
 * @brief Card @p k's key and note as one number, for the card's signature.
 * @param k the card
 * @return the number
 */
uint32_t svs_gk_sig(graph_key_card_t k);
/**
 * @brief A DOWN on LIMIT RUN's card or TEST's box: GRAPH's press
 *        (OP_GRAPH), one press at a time.
 * @param evt the DOWN
 * @return whether it landed on the key
 */
bool svs_gk_down(const touch_event_t *evt);
/**
 * @brief OP_GRAPH's tap release at (@p x, @p y): the tap, on the key.
 * @param x the release's x
 * @param y its y
 */
void svs_gk_up(int x, int y);
/**
 * @brief A DOWN on RUDDER AUTO's key: its press, as the box's controls
 *        take theirs.
 * @param evt the DOWN
 * @return whether it landed on the key
 */
bool svs_gk_rauto_down(const touch_event_t *evt);
/**
 * @brief The rest of RUDDER AUTO's key press: the tap on its own contact's
 *        release.
 * @param evt the event
 * @return whether it was the key's
 */
bool svs_gk_rauto_rest(const touch_event_t *evt);

/* --- helpers the four files inline --------------------------------------- */

/**
 * @brief Gives the profile in force.
 *
 * @return the profile
 */
static inline const servo_type_t *type(void) { return &k_types[s.type]; }

/**
 * @brief The range a command carries: the narrowest one centered on CENTER that
 * holds MIN and MAX.  The IOmcu knows a channel only by its two
 * endpoints and rests a surface at their midpoint -- on RELEASE, before an
 * arm, after a silence -- so MIN..MAX itself would rest a servo whose CENTER
 * is not midway between them away from its center.  Commands never leave
 * MIN..MAX: svs_deg_to_us() clamps them.  The PULSE keypads keep this
 * range inside OUT_FLOOR_US..OUT_CEILING_US.
 *
 * @param lo receives the low end, us
 * @param hi receives the high end, us
 */
static inline void cmd_range(uint16_t *lo, uint16_t *hi)
{
    unsigned mn = s.min_us, mx = s.max_us;
    if (s.ra.drive_hi > s.ra.drive_lo) {
        /* A RUDDER AUTO run's search: the margin's range for its own
         * commands, PULSE MIN and PULSE MAX left as they are. */
        mn = s.ra.drive_lo < mn ? s.ra.drive_lo : mn;
        mx = s.ra.drive_hi > mx ? s.ra.drive_hi : mx;
    }
    const unsigned below = (unsigned)s.center_us - mn;
    const unsigned above = mx - (unsigned)s.center_us;
    const unsigned half  = (below > above) ? below : above;
    *lo = (uint16_t)((unsigned)s.center_us - half);
    *hi = (uint16_t)((unsigned)s.center_us + half);
}

/**
 * @brief The longest pulse the far end can render: the top of the range a command
 * carries, which is past PULSE MAX when CENTER is off the middle.  A pulse
 * of an old span under a new range reaches it between two transactions, so
 * the frame rate's pause is kept from it rather than from PULSE MAX.
 *
 * @return the top, us
 */
static inline uint16_t cmd_top(void)
{
    uint16_t lo, hi;
    cmd_range(&lo, &hi);
    return hi;
}

/**
 * @brief Converts a pulse to an angle, as us_to_deg_f().
 *
 * @param us the pulse, us
 * @return the angle, degrees from center
 */
static inline float us_to_deg(uint16_t us)
{
    return us_to_deg_f((float)us);
}

/**
 * @brief Holds an angle to TRAVEL either way.
 *
 * @param deg the angle, degrees
 * @return the angle held to TRAVEL, degrees
 */
static inline float clamp_travel(float deg)
{
    if (deg < -s.travel_deg) { return -s.travel_deg; }
    if (deg >  s.travel_deg) { return  s.travel_deg; }
    return deg;
}

/**
 * @brief Whether the commanded value follows its controls: only in UI_VALUE_LIVE.
 * The one question every input, the drawing, a run and a late callback ask:
 * not on a disarmed bench, whose pins carry no pulse, not while an ARM is
 * on its way, and not from a DISARM or a STOP until the bench reports
 * itself disarmed.
 *
 * @return true while it does
 */
static inline bool value_live(void)
{
    return ui_value_live(&s.gate);
}

/**
 * @brief The fastest frame rate the profile in force allows with these pulses:
 * the pause rule, under the profile's own ceiling.
 *
 * @param t the profile, an index of k_types
 * @param max_us the longest pulse, us
 * @return the rate, Hz
 */
static inline uint16_t max_rate_for(int t, uint16_t max_us)
{
    const servo_type_t *ty = &k_types[t];
    const unsigned pause = ty->heli ? HELI_MIN_PAUSE_US : PWM_MIN_PAUSE_US;
    unsigned hz = 1000000u / ((unsigned)max_us + pause);
    if (ty->max_hz != 0u && hz > ty->max_hz) {
        hz = ty->max_hz;
    }
    return (uint16_t)hz;
}

/**
 * @brief A type or a rate that needs the warning before it is applied.
 *
 * @param t the profile, an index of k_types
 * @param hz the frame rate, Hz
 * @return true when it needs the warning
 */
static inline bool dangerous(int t, uint16_t hz)
{
    return k_types[t].heli || hz > SAFE_RATE_HZ;
}

/**
 * @brief Whether the profile and rate in force need the warning.
 *
 * @return true when the profile and rate in force need the warning
 */
static inline bool in_force_dangerous(void)
{
    return dangerous(s.type, s.frame_hz);
}

/** @brief The angle source in force: SETUP > WIRELESS > IMU's ANGLE
 *         SOURCE, or the ANGLE SOURCE list's pick.
 *  @return SERVO_ANGLE_IMU, SERVO_ANGLE_NODE or SERVO_ANGLE_AS5600. */
static inline servo_angle_src_t enc_src(void)
{
    const int v = settings_get_int(SET_ANGLE_SOURCE);
    return (v == (int)SERVO_ANGLE_IMU)    ? SERVO_ANGLE_IMU
           : (v == (int)SERVO_ANGLE_NODE) ? SERVO_ANGLE_NODE
                                          : SERVO_ANGLE_AS5600;
}

/** @brief Whether the angle source in force is one over Bluetooth LE, the
 *         IMU or the angle node: its degrees come in from a zero of its
 *         own, valid only while it is on and linked.
 *  @return true for SERVO_ANGLE_IMU and SERVO_ANGLE_NODE. */
static inline bool enc_wireless(void)
{
    return enc_src() != SERVO_ANGLE_AS5600;
}

/**
 * @brief Whether the encoder's last reading is on show and may be used: one the
 * link carried, with the encoder on in SETUP; or the IMU's, which the
 * panel hands in valid only while it is on and connected.  A link that
 * goes down takes the reading with it (servo_screen_set_link()).
 *
 * @return true when the encoder's last reading is on show and may be used
 */
static inline bool enc_shown(void)
{
    return s.enc_valid && s.link_up
           && (enc_wireless() || settings_get_bool(SET_ENC_EN));
}

/** @brief Whether a run started now reads angles: the AS5600 on in SETUP
 *         and held on by the IOmcu, whose set-up is written only while
 *         SAFE; the IMU with a reading on show.
 *  @return true when the run's cfg takes enc_on. */
static inline bool enc_on_now(void)
{
    return enc_wireless()
               ? enc_shown()
               : (settings_get_bool(SET_ENC_EN) && s.enc_held);
}

/** @brief Gravity in the angle node's frame for a run's first move: the mean
 *         of this rest's last readings.  @return none from another source */
static inline servo_grav_t svs_grav_now(void)
{
    return enc_src() == SERVO_ANGLE_NODE && enc_wireless() && s.link_up
               ? servo_line_mean(&s.nod_line) : (servo_grav_t){ 0 };
}

/**
 * @brief The source's name for a run's report and CSV: "AS5600", "IMU X+".
 * @param buf Receives the name.
 * @param n   The size of @p buf.
 * @return @p buf.
 */
static inline const char *enc_name(char *buf, size_t n)
{
    const bool node = enc_src() == SERVO_ANGLE_NODE;
    return servo_angle_name(enc_src(), node ? s.nod_axis : s.imu_axis,
                            node ? s.nod_neg : s.imu_neg, buf, n);
}

/* The automatic test's and the limit run's: the clock they and the
 * supply's readings share, and the abort for what took the INA3221 off the
 * rail. */

/**
 * @brief The clock the run and the supply's readings share.
 *
 * @return the clock, ms
 */
static inline uint32_t test_now(void)
{
    return s.have_now ? s.now_ms : s.clock_ms;
}

/**
 * @brief A run's abort for the condition that took the INA3221 off the rail.
 *
 * @param why why the meter left the rail
 * @return the abort
 */
static inline servo_test_abort_t test_abort_of(servo_source_why_t why)
{
    switch (why) {
    case SERVO_SOURCE_WHY_NO_LINK:   return SERVO_TEST_AB_LINK;
    case SERVO_SOURCE_WHY_OFF:
    case SERVO_SOURCE_WHY_OLD:
    case SERVO_SOURCE_WHY_NOT_HELD:  return SERVO_TEST_AB_INA_SETUP;
    case SERVO_SOURCE_WHY_SILENT:    return SERVO_TEST_AB_INA_SILENT;
    case SERVO_SOURCE_WHY_NO_WINDOW: return SERVO_TEST_AB_INA_NO_WINDOW;
    case SERVO_SOURCE_WHY_RESET:     return SERVO_TEST_AB_INA_RESET;
    default:                         return SERVO_TEST_AB_INA_METER;
    }
}

/**
 * @brief A run with a step past a standard servo's rating starts only through the
 * HV warning.
 *
 * @return true when a step passes that rating
 */
static inline bool test_needs_hv(void)
{
    return test_top_v() > STD_SERVO_V_MAX + 0.001f;
}

/**
 * @brief The run drives the programming port: a KST or Chaservo servo is read
 * first and searched within its own pulses.
 *
 * @return true when the run drives the programming port
 */
static inline bool lim_reads(void)
{
    /* The center run drives a port and reads nothing on it. */
    if (lim_center_only()) {
        return false;
    }
    /* A node port is a programming port of the node's IOmcu. */
    return nr_on()
        || (s.drive_target != 0u
        && s.drive_target != SERVO_SCREEN_TARGET_UNKNOWN
        && s.drive_target != SERVO_SCREEN_TARGET_NO_LINK);
}

/**
 * @brief The SERVO row reads HITEC: a run started now goes to the Hitec
 *        programmer.
 * @return true for a Hitec family
 */
static inline bool lim_hitec_now(void)
{
    return lim_family() != 0u;
}

/**
 * @brief Whether the voltage set point in force is past a standard servo's
 * rating, which OUTPUT ON on this screen applies only through the HV
 * warning.
 *
 * @return true when the voltage set point in force is past a standard servo's
 *         rating
 */
static inline bool hv_set_point(void)
{
    return supply_screen_set_v() > STD_SERVO_V_MAX + 0.001f;
}

/**
 * @brief Whether the question about a live output still stands: the output on
 * or coming, not gone off since it was asked -- an OFF and a new ON
 * between two frames start a run the question was not about -- and no
 * stop since.  A stop switches the output off, but the supply reports
 * that a sample later; an APPLY drained in the frame of the stop finds
 * the output still live and is refused by the count.
 *
 * @return true when the question about a live output still stands
 */
static inline bool ask_stands(void)
{
    return supply_screen_output_live()
           && supply_screen_off_count() == s.ask.off_count
           && s.stops == s.ask.stops;
}

/**
 * @brief Takes the press that begins on a page or a panel.
 *
 * @param evt the touch event
 * @param code what the press is on, OP_*
 * @param which the row it is on
 */
static inline void ov_take(const touch_event_t *evt, int code, int which)
{
    s.ov_have    = true;
    s.ov_id      = evt->point.id;
    s.ov_pressed = code;
    s.ov_row     = which;
    ++s.ctrl_rev;
}

/** @brief Lets go of the press on a page or a panel. */
static inline void ov_let_go(void)
{
    if (s.ov_have) {
        s.ov_have    = false;
        s.ov_pressed = OP_NONE;
        ++s.ctrl_rev;
    }
}

/**
 * @brief Whether the settings reached the medium: 0 saved, 1 waiting for a quiet
 * moment, 2 refused, 3 changed on SETUP and not asked to be saved.
 *
 * @return the state, 0 to 3
 */
static inline uint8_t save_state(void)
{
    if (settings_save_failed()) {
        return 2u;
    }
    if (settings_save_asked()) {
        return 1u;
    }
    return settings_dirty() ? 3u : 0u;
}

/* --- helpers the screen and the limit run inline ------------------------- */

/** @brief The count the source's degrees are taken from: AS5600 center for
 *         the AS5600, 0 for the IMU, whose zero is taken before its counts.
 *  @return the center count, 0 to 4095. */
static inline uint16_t enc_center(void)
{
    return servo_angle_center(enc_src(),
                              (uint16_t)settings_get_int(SET_ENC_CENTER));
}

/**
 * @brief Whether the last reading's degrees are the IMU's as read: finer
 *        than the 0.088° of its counts.  Its center is count 0, so they are
 *        from the center as they are.
 * @return Whether they are, with ANGLE SOURCE IMU.
 */
static inline bool enc_exact(void)
{
    return s.enc_exact && enc_wireless();
}

/**
 * @brief The source's angle from its count 0, in its own sign.
 * @return degrees, -180 up to 180
 */
static inline float enc_abs_now(void)
{
    return enc_exact() ? s.enc_deg : servo_test_enc_deg(s.enc_raw, 0u);
}

/**
 * @brief The encoder's angle from its center, degrees, in the direction of the
 * commanded angle: negated with REVERSE on, as us_to_deg() is.
 *
 * @return the angle, degrees
 */
static inline float enc_deg_now(void)
{
    const float d = enc_exact() ? s.enc_deg
                                : servo_test_enc_deg(s.enc_raw, enc_center());
    return s.reverse ? -d : d;
}

/**
 * @brief An angle of the source as the readouts show it: the IMU's in
 *        hundredths (imu_deg_text()), the AS5600's in tenths.
 * @param buf  Takes the text.
 * @param n    Its size, bytes.
 * @param deg  The angle, °.
 * @param plus A '+' before a value that is not negative.
 * @return @p buf.
 */
const char *svs_angle_text(char *buf, size_t n, float deg, bool plus);

/**
 * @brief Whether a finger is on RUDDER AUTO's or LIMIT RUN's ARM + START
 *        before it fires, or its sequence is under way: the output it arms
 *        is the one shown when the hold began.
 * @return true when a finger is on RUDDER AUTO's or LIMIT RUN's ARM + START
 *         before it fires
 */
static inline bool svs_start_pending(void)
{
    return s.ra.down || s.lim_down || svs_seq_busy();
}

/**
 * @brief Whether a finger is on a hold that has not fired: OUTPUT ON,
 *        PROG 5V ON, ARM, a test's or a limit run's, RUDDER AUTO's ARM +
 *        START.  An overlay that takes every event opens on none of them:
 *        it would take the hold's release, and the hold would fire without
 *        its finger.
 * @return true when a finger is on a hold that has not fired
 */
static inline bool svs_hold_down(void)
{
    return s.out_down || s.arm_down || s.test_down || s.lim_down
           || s.ra.down;
}

/**
 * @brief Armed, asked to arm, or a finger on ARM, or the bench armed for the
 * motor: the programmer takes no port.
 *
 * @return true while any of these holds
 */
static inline bool bench_arming(void)
{
    return s.gate.armed || s.gate.arm_asked || s.arm_down || s.bench_armed;
}

/* --- the hooks the hub and the function screens share (servo_fn.c) ----- */

/* servo_screen.c's: the state at its start, a screen entered and left,
 * touch events lost, a frame, an event. */
void svs_reset(void);
/** @brief A SERVO screen entered: the hub's or a function's. */
void svs_enter(void);
/** @brief A SERVO screen left: DISARM posted, the panels closed. */
void svs_leave(void);
/** @brief Touch events lost: every press and drag ends. */
void svs_cancel(void);
/** @brief A frame of @p dt_s seconds. @param dt_s the frame, s */
void svs_tick(float dt_s);
/** @brief A touch event on a SERVO screen. @param evt the event */
void svs_event(const touch_event_t *evt);

/** @brief Whether KST or HITEC shows no session, panel or page any more:
 *         its own CLOSE closed it, and the screen goes to the hub.
 *  @return true when it does (servo_fn.c) */
bool svs_session_gone(void);

/* --- servo_test_list.c: TEST's SETTINGS list ------------------------------ */

/** @brief TEST's list rows: six headings and 22 rows, then the SERVO
 *         LABEL block's heading and 4 rows. */
#define SVS_TEST_ROWS 33
/** @brief TEST's RANGE row, the one its READY card's RANGE opens on. */
#define SVS_TEST_ROW_RANGE 22
/** @brief TEST's rows (ui_setlist.h), in the list's order. */
extern const ui_setlist_row_t svs_test_rows[SVS_TEST_ROWS];
/** @brief Why a setting of TEST's list takes no press now.
 *  @param id the setting  @return the reason; NULL while it takes one */
const char *svs_test_locked(setting_id_t id);

/* --- servo_lists.c: the SETTINGS lists (ui_setlist.h) -------------------- */

/** @brief The list at its start: closed, the hub's host. */
void svs_lists_init(void);
/** @brief Whether the function shown has a SETTINGS list of its own, a page
 *         of rows or none.  @return true when SETTINGS takes a press */
bool svs_list_offered(void);
/** @brief Why SETTINGS takes no press now, NULL while it takes one: a
 *         press held on the screen, or svs_list_bench_why().
 *  @return the reason */
const char *svs_list_refused(void);
/** @brief Why no list or page of rows stays open: a session holding its
 *         port, or on a function screen a bench that is not SAFE, a run, a
 *         sweep.  @return the reason, NULL for none */
const char *svs_list_bench_why(void);
/** @brief Whether a change of the servo profile is refused now, by the
 *         list's own rule (svs_list_bench_why()): on a function screen a
 *         bench that is not SAFE, a run or a sweep; anywhere a session
 *         holding its port.  The reason then goes to the band.
 *  @return true when refused */
bool svs_profile_refused(void);
/** @brief Whether a finger holds a press anywhere on the screen: a hold,
 *         a tap's control, a panel's press, the dial, SPEED or a
 *         programmer's session.
 *  @return true when a finger holds a press anywhere on the screen */
bool svs_press_held(void);
/** @brief SETTINGS tapped: the function's list, or its page of rows. */
void svs_list_open(void);
/** @brief The list closed, nothing typed taken. */
void svs_list_close(void);
/** @brief Whether the list shows. @return true while open */
bool svs_list_shown(void);
/** @brief The home tag over the list: a keypad, a choice list or the leave
 *         warning closes; with nothing over it the list closes, through the
 *         leave warning over an unsaved change.  @return true when it
 *         took the tag */
bool svs_list_back(void);
/** @brief A frame of the list, @p dt_s seconds. @param dt_s the frame, s */
void svs_list_tick(float dt_s);

/** @brief The profile, the hub's list, opened in the list's place on the
 *         screen shown and scrolled to @p row, or the refusal of
 *         svs_list_refused() in the alert band.  On a function screen it
 *         opens on a SAFE bench only, as the function's own list does.
 *  @param row an SVS_PROF_* row */
void svs_profile_open(int row);
/** @brief Whether the open list is the profile.
 *  @return true when the open list is the profile */
bool svs_profile_shown(void);
/** @brief The type pill's text: the type, its frame rate and its pulse
 *         range, `STANDARD PWM  50Hz  1000-2000` (servo_screen_draw.c).
 *  @param out takes it  @param n its size */
void svs_tag_text(char *out, size_t n);
/** @brief Whether the type and the rate in force can destroy a servo not made
 *         for them.  @return true while they can */
bool svs_dangerous(void);

/* --- servo_pick.c: the programmer each run writes with ------------------ */

/** @brief The setting that holds function @p fn's SERVO: SET_RAUTO_FAMILY
 *         for RUDDER AUTO, else SET_LIMIT_FAMILY.
 *  @param fn the function  @return the setting */
setting_id_t svs_family_id(servo_fn_t fn);
/** @brief Function @p fn's SERVO as saved.
 *  @param fn the function  @return servo_limrun_family_t */
uint8_t svs_family_of(servo_fn_t fn);
/** @brief A family's name on the cards and lists: KST/CHASERVO, HITEC D
 *         SERIES or HITEC CLASSIC.
 *  @param fam servo_limrun_family_t  @return the name */
const char *svs_family_name(uint8_t fam);
/** @brief Why SERVO takes no pick now: svs_list_refused(), else no
 *         programming port.  @return the reason, NULL while it takes one */
const char *svs_family_refused(void);
/** @brief Whether the screen's list shows D RECEIVE: LIMIT RUN or RUDDER
 *         AUTO with its SERVO at HITEC D SERIES.
 *  @return true when the screen's list shows D RECEIVE */
bool svs_family_d_receive(void);
/** @brief The READY card's SERVO tapped: the three families in the choice
 *         list, or the refusal in the band. */
void svs_family_open(void);
/** @brief A family picked: written to @p id and saved, unless refused.
 *  @param id SET_LIMIT_FAMILY or SET_RAUTO_FAMILY
 *  @param value servo_limrun_family_t */
void svs_family_pick(setting_id_t id, int value);
/** @brief The settings list's SERVO row: the screen's family, a tap opens
 *         the three as a choice list. */
extern const ui_setlist_custom_t svs_family_row;
/** @brief HITEC's READY card SERIES tapped: D SERIES and CLASSIC in the
 *         choice list, or the refusal in the band. */
void svs_series_open(void);
/** @brief A series picked on HITEC's card: SET_HITEC_SERIES written and
 *         saved, the page's options reloaded, unless refused.
 *  @param value hitec_family_t */
void svs_series_pick(int value);

/* --- servo_footer.c: the footer and the PORT button --------------------- */

/** @brief Function @p fn's name, in the footer and on its tile.
 *  @param fn the function @return the name */
const char *svs_fn_name(servo_fn_t fn);
/* ARM or DISARM in the footer's middle slot (servo_screen_draw.c). */
void draw_arm(gfx_canvas_t *c);
/**
 * @brief What the footer and the PORT button show, as one number: a change
 *        of it repaints them.
 * @return the signature
 */
uint32_t foot_sig(void);
/** @brief The footer's name, port line and SETTINGS, and the PORT button,
 *         on a function screen. @param c the canvas */
void draw_footer(gfx_canvas_t *c);
/** @brief Whether the hub names PROG 5V ON and its reading, `PROG 5V ON
 *         5.02V 0.120A`, in its footer's middle slot: the ports' 5V reads
 *         ON while the hub shows.
 *  @return true when the hub names PROG 5V ON and its reading, `PROG 5V ON
 *          5.02V 0.120A`, in its footer's middle slot */
bool svs_hub_p5_on(void);
/** @brief The PORT button: PORT and the port line. @param c the canvas */
void draw_port(gfx_canvas_t *c);
/**
 * @brief servo_target_line() in @p cells cells: outputs name as many pins
 *        as fit and `+N`, a port whose pulse is off drops its pin.
 * @param out    takes the text  @param size its bytes
 * @param target the drive's target  @param gpio the port's pin
 * @param pwm    whether the port renders its pulse
 * @param pins   the surface pins  @param proto their protocol
 * @param known  whether the binding is read
 * @param cells  the cells of the field, 20 or more
 * @return whether the line takes the warning colour
 */
bool svs_target_line(char *out, size_t size, uint8_t target, uint8_t gpio,
                     bool pwm, uint64_t pins, uint8_t proto, bool known,
                     unsigned cells);
/** @brief The port line: what the tester drives, servo_target_line()'s
 *         words, `GPIO 2 SERVO PWM`, `GPIO 20 PPM` or `GPIO 13 PROG PORT 1`, `NO SERVO
 *         PWM PIN` with none.
 * @param out takes it @param n its size
 * @return true in the warning colour: a port's pulse off, no pin, no link */
bool svs_port_line(char *out, size_t n);
/** @brief Whether the output the tester drives is an S.BUS line: TARGET is
 *         OUTPUTS and the surface pins are bound as S.BUS or S.BUS FAST.
 * @return true when the output the tester drives is an S.BUS line */
bool svs_sbus_bound(void);
/** @brief The S.BUS servo a command names: SET_SBUS_ID (1 to 8) while
 *         svs_sbus_bound(), else 0 (no ID).
 * @return the ID, or 0 */
uint8_t svs_sbus_id(void);
/** @brief A DOWN on the PORT button or the footer's SETTINGS, and the rest
 *         of a press on either. @param evt the event
 *  @return whether it was theirs */
bool foot_down(const touch_event_t *evt);
/** @brief The rest of a press foot_down() took: a tap's UP opens the port
 *         list or the screen's SETTINGS list. @param evt the event
 *  @return whether it was theirs */
bool foot_rest(const touch_event_t *evt);
/** @brief The PORT button's choice list: OUTPUTS and PROG PORT 1 to 4,
 *         a refused port naming why, and the servo node's S1 to S9 while
 *         SERVO NODE is ON; the TARGET lock names itself in the alert
 *         band. */
void port_list_open(void);
/** @brief Choice @p value of the PORT list taken: 0 OUTPUTS, 1 to 4 a
 *         port, 5 to 13 node port S1 to S9. @param value the choice */
void port_list_pick(int value);
/** @brief A tap on a refused entry of the PORT list: its line in the
 *         alert band, a node port's reason for a node port.
 *  @param value the entry's value @param label its label */
void port_list_refused(int value, const char *label);

/* The workbench's own: the strip, the TARGET row, TEST's run cards. */
#include "servo_workbench_int.h"
