/**
 * @file
 * @brief LIVE, SWEEP and RUDDER on the function screens' frame: the READY
 *        rows over the output card, ARM that switches the servo's supply
 *        on first, and the card's controls under the rows.
 *
 * The output card, in the screen's coordinates x 636 to 1016, y 62 to 436:
 *
 *   - READY and its rows, 30px each from y 96 (servo_ready.c draws them):
 *     PORT, ZERO, SUPPLY and ARM on LIVE; PORT, SUPPLY and ARM on SWEEP;
 *     PORT, ANGLE, ZERO, SUPPLY and ARM on RUDDER;
 *   - the SET row, 4px under the last row (y 220 to 268 on LIVE, 190 to
 *     238 on SWEEP, 250 to 298 on RUDDER): SET V and SET A, 80 x 48px
 *     each, 8px apart, and the plot to the column's end, 180 x 48px;
 *   - SPEED: on LIVE its track at y 274 to 314 from x 716 (288 x 40px),
 *     SPEED over its value in the 60px left of it; on SWEEP its label
 *     row from y 244 and its track at y 268 to 308 across the column;
 *   - the type pill, 356 x 32px at y 324 on LIVE, 318 on SWEEP and
 *     RUDDER: a tap opens the servo profile on TYPE in the SETTINGS
 *     list's place (drive_tag_down(), svs_profile_open());
 *   - on LIVE CENTER and RELEASE at y 360 to 408, on SWEEP SWEEP and
 *     RELEASE at y 356 to 404, each 174 x 48px;
 *   - the rail line at y 412: the meter of what feeds the servo, its
 *     volts and amps.
 *
 * LIVE's ZERO is the zero MEASURED reads from.  With ANGLE SOURCE AS5600
 * a tap takes the live count as ENC CENTER, the setting of RUDDER's and
 * LIVE's ENC CENTER rows and SETUP > SENSORS > AS5600 center, and asks a
 * save; with ANGLE SOURCE IMU it asks the IMU's own ZERO, the IMU
 * screen's; with ANGLE SOURCE NODE the angle node's ZERO, SETUP >
 * WIRELESS > ANGLE NODE's, which also writes RCNODE_OP_ZERO so the node's
 * screen reads 0.0° at the same moment.  It takes a tap only with a
 * reading from the current link on show, ARMED or SAFE as RUDDER's: a
 * zero drives nothing, and the surface sits at neutral while the servo
 * holds CENTER.  It reads SET with the IMU's or the node's zero taken, or
 * with an ENC CENTER other than its default 0 or one taken since boot.  RUDDER's ZERO is its own deflection zero
 * (servo_rudder_panel.c) and moves no ENC CENTER.
 *
 * SET V and SET A are SUPPLY's set points, not a copy.  A tap opens the
 * keypad inside SUPPLY's caps narrowed by its OUTPUT LIMITS
 * (supply_screen_caps()); a value typed while the output is live asks
 * SUPPLY's question where SETTINGS, CONFIRM WHILE ON, KEYPAD asks it, and
 * one raised past 6.0V the HV warning (servo_settings_panel.c).  While a
 * programming port holds the supply the values are dim and a tap names
 * the port in the alert band.  On the rbmod carrier's programming port the
 * servo runs from the fixed PROG 5V: the row reads `PROG 5V`, `5V FIXED`,
 * and takes no press.
 *
 * The plot is the one every function screen shows (svs_power_view()):
 * the volts, amps and watts of the rail's meter, the PD mini, the INA3221
 * window or the panel's model, under their legend.  On the carrier's
 * programming port it plots the PROG 5V from the channel that watches it,
 * which the PROG 5V box adds as it ticks (prog5v_box_follow()), and the
 * rail line reads that channel.  A new reading repaints the plot and the
 * rail line, each clipped.
 *
 * The SUPPLY row names what feeds the servo: PROG 5V on the rbmod
 * carrier's port, PD MINI where a PD mini answers, SUPPLY where none does.
 * Off on a SAFE bench it reads `ARM SWITCHES IT ON` behind the arrow: ARM's 2s
 * hold then runs the shared steps (servo_start_seq.h) -- PORT PWM on a
 * PROG PORT, the supply, their read-back within 1000ms, ARM, ARMED within
 * 500ms -- instead of ARM alone.  A failed step switches every output off
 * and names itself in the alert band.  Where nothing reads off, the hold
 * arms as before.
 *
 * ARM never switches the PD mini on past a standard servo's 6.0V: that ON
 * is OUTPUT ON's HV warning alone, which a tap on the red row opens.  Nor
 * beside a rail the INA3221 reads at 3.0V or more with the PD mini off:
 * the rail is fed from elsewhere, the row says so and ARM leaves the PD
 * mini off.  Without an INA3221 window on the rail nothing reads it, and
 * ARM switches the PD mini on.
 *
 * A row whose text is longer than its 20 cells shows the text's tag
 * (ready_tag()): `ZERO NOT SET` for `SET ZERO WITH THE SURFACE AT
 * NEUTRAL`.  A tap names the whole text in the alert band.
 *
 * DISARM switches every output off: the bench to SAFE, the carrier's PROG
 * 5V and the PD mini's output.  A leave switches to SAFE and the PD mini
 * off; PROG 5V stays on between SERVO's screens and goes off when SERVO is
 * left (servo_screen.c).
 *
 * SPDX-License-Identifier: MIT
 */

#include <stdio.h>
#include <string.h>

#include "imu_view.h"
#include "wireless_ang.h"
#include "prog5v_box.h"
#include "prog_choice.h"
#include "prog_registry.h"
#include "servo_angle_pick.h"
#include "servo_limrun.h"
#include "servo_node_target.h"
#include "servo_node_ready.h"
#include "rx_pass_map.h"
#include "settings.h"
#include "supply_screen.h"
#include "ui_plot.h"
#include "ui_slider.h"
#include "ui_text.h"
#include "ui_theme.h"
#include "ui_widgets.h"
#include "link_pages_prog.h"

/* Last: its layout macros have short names (W, H, PAD), which no header
 * included after it may meet. */
#include "servo_screen_core_int.h"
#include "servo_run_int.h"
#include "servo_screen_test.h"

/* ------------------------------------------------------------ the layout */

/** @brief The SET row under @p n READY rows, 4px clear of the last. */
#define DRV_SET_Y(n) (READY_ROW_Y + (n) * READY_ROW_H + 4)
#define DRV_SET_H    UI_TAP_MIN /**< The SET row's height, px. */
/** @brief SET V's and SET A's box: SET V's label in UI_FONT_FINE over the
 *         value in SV_FONT_LABEL, 20.00V's 6 cells and 10px each side. */
#define DRV_VAL_W    80
#define DRV_VAL_GAP  8 /**< Between the two boxes and before the plot. */
/** @brief The plot, right of the two boxes to the column's end. */
#define DRV_PLOT_X   (RC_X + 2 * (DRV_VAL_W + DRV_VAL_GAP))
#define DRV_PLOT_W   (RC_X + RC_W - DRV_PLOT_X) /**< 180px: 9.0s at 20Hz. */
/** @brief SPEED's label row under SWEEP's SET row. */
#define DRV_SPEED_Y  (DRV_SET_Y(3) + DRV_SET_H + 6)
#define DRV_SLIDER_Y (DRV_SPEED_Y + 24) /**< SPEED's track, px. */
/** @brief The type pill, clear of SPEED's thumb and its shadow, which
 *         paint UI_SLIDER_OVERHANG + 2px below the track. */
#define DRV_TAG_Y    (DRV_SLIDER_Y + SLIDER_H + UI_SLIDER_OVERHANG + 5)
/** @brief The pill's height: its one line of SV_FONT_LABEL and 6px each
 *         side. */
#define DRV_TAG_H    32
#define DRV_BTN_Y    (DRV_TAG_Y + DRV_TAG_H + 6) /**< The buttons' row. */
/** @brief A button: half the column, 8px apart. */
#define DRV_BTN_W    ((RC_W - BTN_GAP) / 2)
/** @brief LIVE's SPEED track: 6px under its SET row, below four rows, with
 *         SPEED's label and value stacked left of it. */
#define DRV_LV_SLIDER_Y (DRV_SET_Y(4) + DRV_SET_H + 6)
/** @brief LIVE's SPEED label column: SPEED, TEMPO and 100%, 5 cells. */
#define DRV_LV_LABEL_W  60
/** @brief LIVE's track, right of the label column and 8px clear of it. */
#define DRV_LV_TRACK_X  (RC_X + DRV_LV_LABEL_W + 8)
/** @brief LIVE's type pill, as far under its track as SWEEP's. */
#define DRV_LV_TAG_Y    (DRV_LV_SLIDER_Y + SLIDER_H + UI_SLIDER_OVERHANG + 5)
/** @brief LIVE's CENTER and RELEASE, 4px under the pill. */
#define DRV_LV_BTN_Y    (DRV_LV_TAG_Y + DRV_TAG_H + 4)

_Static_assert(DRV_SET_H >= UI_TAP_MIN && DRV_VAL_W >= UI_TAP_MIN,
               "SET V and SET A are a finger's size");
_Static_assert(6 * SV_CELL + 2 * 10 <= DRV_VAL_W,
               "20.00V fits its box with 10px each side");
_Static_assert(DRV_PLOT_W == 180,
               "the plot shows 9.0s at 20Hz, as its help says");
_Static_assert(DRV_SET_Y(3) + DRV_SET_H + 6 <= DRV_SPEED_Y,
               "LIVE's and SWEEP's SET row ends above SPEED");
_Static_assert(DRV_SET_Y(5) + DRV_SET_H + 8 <= DRV_TAG_Y,
               "RUDDER's SET row ends above the type pill");
_Static_assert(DRV_TAG_H >= 20 + 2 * 6, "the pill holds its line");
_Static_assert(DRV_BTN_Y + BTN_H + 4 <= DRV_RAIL_Y - 4,
               "the buttons end above the rail line");
_Static_assert(DRV_RAIL_Y + 20 + 4 <= CARD_FLOOR,
               "the rail line ends inside the card");
_Static_assert(DRV_BTN_Y + BTN_H <= STOP_FLOOR,
               "PAUSE ends above the alert band");
_Static_assert(DRV_LV_SLIDER_Y - UI_SLIDER_OVERHANG > DRV_SET_Y(4) + DRV_SET_H,
               "LIVE's thumb clears its SET row");
_Static_assert(DRV_LV_BTN_Y + BTN_H + 4 <= DRV_RAIL_Y,
               "LIVE's buttons end 4px above the rail line");
_Static_assert(5 * SV_CELL <= DRV_LV_LABEL_W && 2 * 20 <= SLIDER_H,
               "SPEED over its value fits the column beside the track");

/** @brief LIVE's rows, top to bottom. */
static const uint8_t k_live_rows[] = { DRR_PORT, DRR_ZERO, DRR_SUPPLY,
                                       DRR_ARM };
/** @brief SWEEP's. */
static const uint8_t k_sweep_rows[] = { DRR_PORT, DRR_SUPPLY, DRR_ARM };
/** @brief RUDDER's. */
static const uint8_t k_rudder_rows[] = { DRR_PORT, DRR_ANGLE, DRR_ZERO,
                                         DRR_SUPPLY, DRR_ARM };

bool drive_shown(void)
{
    return s.fn == SERVO_FN_LIVE || s.fn == SERVO_FN_SWEEP
           || s.fn == SERVO_FN_RUDDER;
}

/**
 * @brief Whether the function shown is LIVE or SWEEP: the dial's.
 * @return true for either
 */
static bool dial_fn(void)
{
    return s.fn == SERVO_FN_LIVE || s.fn == SERVO_FN_SWEEP;
}

/**
 * @brief The rows of the function shown.
 * @param n receives their count
 * @return the table; NULL with @p n 0 off LIVE, SWEEP and RUDDER
 */
static const uint8_t *rows_of(int *n)
{
    if (s.fn == SERVO_FN_RUDDER) {
        *n = (int)(sizeof(k_rudder_rows) / sizeof(k_rudder_rows[0]));
        return k_rudder_rows;
    }
    if (s.fn == SERVO_FN_LIVE) {
        *n = (int)(sizeof(k_live_rows) / sizeof(k_live_rows[0]));
        return k_live_rows;
    }
    if (s.fn == SERVO_FN_SWEEP) {
        *n = (int)(sizeof(k_sweep_rows) / sizeof(k_sweep_rows[0]));
        return k_sweep_rows;
    }
    *n = 0;
    return NULL;
}

/**
 * @brief Card row @p i's kind.
 * @param i the card row
 * @return the kind; DRR_COUNT past the last
 */
static drive_row_t kind_of(int i)
{
    int n = 0;
    const uint8_t *t = rows_of(&n);
    return (t != NULL && i >= 0 && i < n) ? (drive_row_t)t[i] : DRR_COUNT;
}

int drive_ready_count(void)
{
    int n = 0;
    (void)rows_of(&n);
    return n;
}

void drive_layout(void)
{
    const gfx_rect_t none = { 0, 0, 0, 0 };
    if (!drive_shown()) {
        /* TEST, LIMIT RUN, RUDDER AUTO, KST and HITEC: a READY card in the
         * output card's place, none of its controls. */
        s.speed.track = none;
        return;
    }
    s.speed.track = drive_speed_rect();
}

/** @brief The top of the row of CENTER or SWEEP and RELEASE.
 *  @return its y in the body */
static int16_t btn_y(void)
{
    return (s.fn == SERVO_FN_LIVE) ? DRV_LV_BTN_Y : DRV_BTN_Y;
}

gfx_rect_t drive_act_rect(servo_fn_t fn)
{
    if (s.fn != fn || !dial_fn()) {
        return (gfx_rect_t){ 0, 0, 0, 0 };
    }
    return (gfx_rect_t){ RC_X, btn_y(), DRV_BTN_W, BTN_H };
}

gfx_rect_t drive_release_rect(void)
{
    if (!dial_fn()) {
        return (gfx_rect_t){ 0, 0, 0, 0 };
    }
    return (gfx_rect_t){ (int16_t)(RC_X + DRV_BTN_W + BTN_GAP), btn_y(),
                         (int16_t)(RC_W - DRV_BTN_W - BTN_GAP), BTN_H };
}

/** @brief What the function screens' card compares with. */
typedef struct {
    /** @brief What the SET row and the plot show as one number
     *  (drive_frame()): a change repaints them. */
    uint32_t feed;
    bool     enc_taken; /**< ENC CENTER taken from a count since boot */
} drive_state_t;

/** @brief The one instance. */
static drive_state_t s_drive;

void drive_reset(void)
{
    s_drive = (drive_state_t){ 0 };
}

/* ------------------------------------------------------------ the supply */

/** @brief What feeds the servo, as the SUPPLY row names it. */
typedef enum {
    FEED_NONE = 0, /**< nothing the bench switches                 */
    FEED_P5,       /**< the rbmod carrier's PROG 5V, on its port   */
    FEED_PD,       /**< the PD mini, or the panel's model of it    */
} feed_t;

/** @brief What feeds the servo now.  @return the feed */
static feed_t feed_now(void)
{
    const svs_told_t *told = svs_told();
    if (lim_fixed_supply()) {
        return FEED_P5;
    }
    return (told->have_sup && told->sup.online) ? FEED_PD : FEED_NONE;
}

/** @brief Whether the PD mini answers with its output on.
 *  @return true when the PD mini answers with its output on */
static bool pd_on(void)
{
    const svs_told_t *told = svs_told();
    return told->have_sup && told->sup.online && told->sup.output;
}

/**
 * @brief Whether the INA3221's last window reads the servo rail powered
 *        while the PD mini's output is off: at SERVO_LIMRUN_RAIL_MIN_MV
 *        (3.0V) or more, the rail is fed from elsewhere.  Only while the
 *        INA3221 is the rail's meter: a window it left behind is not.
 * @return true then; false without a window
 */
static bool rail_fed(void)
{
    const svs_told_t *told = svs_told();
    return !pd_on() && told->source == SERVO_SOURCE_INA3221 && told->have_win
           && told->win.voltage
           && told->win.mean_mv >= (uint16_t)SERVO_LIMRUN_RAIL_MIN_MV;
}

/**
 * @brief Whether the bench is SAFE and nothing arms it: what ARM switches
 *         is switched only then.
 * @return false while the bench is ARMED, an ARM is asked for or under way, or
 *         a start sequence runs
 */
static bool safe_now(void)
{
    return !svs_arm_stops() && !bench_arming()
           && !svs_seq_busy();
}

servo_seq_need_t drive_seq_need(void)
{
    servo_seq_need_t n;
    memset(&n, 0, sizeof(n));
    const int target = settings_get_int(SET_SERVO_TARGET);
    n.port_pwm = target >= 1 && target <= (int)LINK_PG_PORTS_MAX;
    n.prog_5v  = prog_choice_carrier() && prog_choice_port() != 0u
                 && prog5v_box_shown();
    n.pd_mini  = feed_now() == FEED_PD && !supply_screen_port_held()
                 && (pd_on() || !rail_fed());
    /* Nothing on these screens judges the rail's reading: the steps go on
     * once every part reads ON. */
    n.settle   = false;
    return n;
}

bool drive_switches(void)
{
    /* A node target: ARM switches no local supply and no node power. */
    if (!drive_shown() || servo_node_target() != 0u) {
        return false;
    }
    const servo_seq_need_t n = drive_seq_need();
    const bool pwm_off = n.port_pwm
                         && (!settings_get_bool(SET_SERVO_PORT_PWM)
                             || !svs_told()->drive_pwm
                             || prog_reg_servo_holds());
    return pwm_off || (n.prog_5v && !prog5v_box_on())
           || (n.pd_mini && !pd_on());
}

/* -------------------------------------------------------------- the rows */

/**
 * @brief The PORT row: the port line, the arrow where ARM switches the
 *        port's pulse on, in the warning colour with no pin, no link or the
 *        pulse off.
 * @param r the row
 */
static void port_row(rdy_row_t *r)
{
    const svs_told_t *told = svs_told();
    if (node_ready_port_row(r)) {
        return;
    }
    r->label = TR(SVH_PORT);
    r->fix = true;
    /* The line's whole text where it warns: its tag shows (PINS NOT READ),
     * the band names the whole. */
    const char *whole = ready_port_line(r->value, sizeof(r->value));
    const char *none = svs_port_refusal();
    if (none != NULL) {
        r->st = (uint8_t)RDY_BAD;   /* it gives no pulse, whatever ARM does */
        ready_set_why(r, none);
        r->fix = ready_port_fix(none);
        return;
    }
    const int target = settings_get_int(SET_SERVO_TARGET);
    const bool port = target >= 1 && target <= (int)LINK_PG_PORTS_MAX;
    if (port && told->drive_target != SERVO_SCREEN_TARGET_NO_LINK
        && told->drive_target != SERVO_SCREEN_TARGET_UNKNOWN) {
        const bool pwm = settings_get_bool(SET_SERVO_PORT_PWM)
                         && told->drive_pwm
                         && !prog_reg_servo_holds();
        if (pwm) {
            r->st = (uint8_t)RDY_OK;
        } else if (safe_now() && !prog_reg_servo_holds()
                   && (settings_get_bool(SET_SERVO_PORT_PWM)
                       || !target_locked_by_bench(SET_SERVO_PORT_PWM))) {
            r->st  = (uint8_t)RDY_SEQ;
            r->why = TR(RDY_PWM_BY_ARM);
        } else {
            r->st  = (uint8_t)RDY_WARN;
            r->why = r->value;
        }
        return;
    }
    r->st  = (uint8_t)(whole != NULL ? RDY_WARN : RDY_OK);
    r->why = whole;
}

/**
 * @brief The SUPPLY row: what feeds the servo and whether ARM switches it.
 * @param r the row
 */
static void supply_row(rdy_row_t *r)
{
    if (node_ready_supply_row(r)) {
        return;
    }
    switch (feed_now()) {
    case FEED_P5:
        r->label = "PROG 5V";
        if (prog5v_box_on()) {
            ready_say_on(r, ui_on_off(1), NULL);
        } else if (!prog5v_box_live()) {
            r->st  = (uint8_t)RDY_BAD;
            r->why = prog5v_box_locked_why();
        } else if (svs_port_refusal() != NULL) {
            r->st = (uint8_t)RDY_IDLE;  /* no ARM comes: it waits on PORT */
            snprintf(r->value, sizeof(r->value), "--");
        } else if (safe_now()) {
            r->st  = (uint8_t)RDY_SEQ;
            r->why = TR(RDY_ARM_ON_WHY);
            snprintf(r->value, sizeof(r->value), "%s", TR(RDY_ARM_ON));
        } else {
            r->st = (uint8_t)RDY_WARN;
            snprintf(r->value, sizeof(r->value), "%s", ui_on_off(0));
        }
        break;
    case FEED_PD:
        r->label = "PD MINI";
        if (pd_on()) {
            char v[16];
            snprintf(v, sizeof(v), "%.2fV", (double)supply_screen_set_v());
            ready_say_on(r, ui_on_off(1), v);
        } else if (supply_screen_port_held()) {
            /* A programming port's: ARM leaves it to the port, and ARM's
             * own lock names the port. */
            r->st  = (uint8_t)RDY_WARN;
            r->why = prog_reg_esc_holds() ? TR(SUP_HELD_REFUSED_ESC)
                                                 : TR(SUP_HELD_REFUSED);
        } else if (rail_fed()) {
            /* Fed from elsewhere: ARM leaves the PD mini off, so its set
             * point, past 6.0V or not, is never applied. */
            r->st  = (uint8_t)RDY_WARN;
            r->why = TR(RDY_FED_WHY);
            snprintf(r->value, sizeof(r->value), "%s", TR(RDY_FED));
        } else if (hv_set_point()) {
            /* Past a standard servo's rating only OUTPUT ON's HV warning
             * switches it on; a tap on the row opens it. */
            r->st  = (uint8_t)RDY_BAD;
            r->why = TR(SV_TAP_HV);
            r->fix = true;
        } else if (safe_now()) {
            r->st  = (uint8_t)RDY_SEQ;
            r->why = TR(RDY_ARM_ON_WHY);
            snprintf(r->value, sizeof(r->value), "%s", TR(RDY_ARM_ON));
        } else {
            r->st = (uint8_t)RDY_WARN;
            snprintf(r->value, sizeof(r->value), "%s", ui_on_off(0));
        }
        break;
    default:
        /* The volts are the rail line's: the row changes only as the rail
         * goes past 3.0V, not with each window. */
        r->label = TR(RDY_SUPPLY);
        if (rail_fed()) {
            r->st = (uint8_t)RDY_OK;
            snprintf(r->value, sizeof(r->value), "%s", TR(RDY_FED));
        } else {
            r->st  = (uint8_t)RDY_WARN;
            r->why = TR(RDY_EXT_WHY);
            snprintf(r->value, sizeof(r->value), "%s", TR(RDY_EXTERNAL));
        }
        break;
    }
    if (r->value[0] == '\0' && r->why != NULL) {
        ready_set_why(r, r->why);
    }
}

/**
 * @brief The one row servo_arm_refusal() is red on: by its cause, not its
 *        text.  A node port that is not there or takes no commands is
 *        PORT's, its rail or its switch off the supply's, a port without
 *        its pulse PORT's; an output the receiver feeds and a run's values
 *        on their way back are ARM's own.
 * @return the row; DRR_COUNT without a refusal
 */
static drive_row_t refusal_row(void)
{
    if (servo_arm_refusal() == NULL) {
        return DRR_COUNT;
    }
    const unsigned k = servo_node_target();
    if (svs_run_giving()) {
        return DRR_ARM;
    }
    if (k != 0u) {
        return node_ready_cause(k) == NODE_CAUSE_RAIL   ? DRR_SUPPLY
               : node_ready_cause(k) == NODE_CAUSE_PORT ? DRR_PORT
                                                        : DRR_ARM;
    }
    return rxp_servo_refusal() != NULL ? DRR_ARM : DRR_PORT;
}

/**
 * @brief The text of the first red row before ARM: what refuses ARM's hold
 *        (drive_hold_blocked()) while the bench would take it.
 * @return the text; NULL without a red row
 */
static const char *other_red_why(void)
{
    rdy_row_t o;
    for (int i = 0; kind_of(i) != DRR_ARM && kind_of(i) != DRR_COUNT; ++i) {
        if (drive_ready_row(i, &o) && o.st == (uint8_t)RDY_BAD) {
            return o.why;
        }
    }
    return NULL;
}

/**
 * @brief The ARM row: ARMED, what keeps ARM from the bench, a dash while
 *        another row is red, or the hold.
 * @param r the row
 */
static void arm_row(rdy_row_t *r)
{
    r->label = TR(RDY_L_ARM);
    if (svs_armed()) {
        ready_say_on(r, TR(RDY_V_ARMED), NULL);
        return;
    }
    if (svs_arm_locked()) {
        r->st = (uint8_t)RDY_BAD;
        const char *node = servo_arm_refusal();
        const drive_row_t at = refusal_row();
        if (at != DRR_ARM && at != DRR_COUNT) {
            /* One reason, one red row: ARM waits on it, its text stays for
             * a tap. */
            r->st  = (uint8_t)RDY_IDLE;
            r->why = node;
            snprintf(r->value, sizeof(r->value), "--");
            return;
        }
        ready_set_why(r, node != NULL ? node
                         : prog_holds() ? prog_reg_hold_alert()
                         : svs_lim_running()
                             ? ui_servo_str(SERVO_STR_START_LIMIT_RUNS)
                             : ui_servo_str(SERVO_STR_START_AUTO_RUNS));
        return;
    }
    const bool under_way = svs_arm_asked() || svs_seq_busy();
    const char *other = under_way ? NULL : other_red_why();
    if (other != NULL) {
        /* The hold is refused for another row's reason: ARM waits on that
         * row, as above. */
        r->st  = (uint8_t)RDY_IDLE;
        r->why = other;
        snprintf(r->value, sizeof(r->value), "--");
        return;
    }
    r->st = (uint8_t)RDY_SEQ;
    snprintf(r->value, sizeof(r->value), "%s",
             !under_way ? TR(RDY_ARM_HOLD)
             : servo_node_target() != 0u ? TR(BAND_CONFIRM_NODE)
                                         : TR(RDY_ARMING));
}

/**
 * @brief The ANGLE row, RUDDER's: the source, or that it reads nothing.
 *        It refuses nothing: RUDDER drives without it.  A tap opens the
 *        ANGLE SOURCE list (servo_angle_pick.c), with a reading or not.
 * @param r the row
 */
static void angle_row(rdy_row_t *r)
{
    r->label = TR(RDY_ANGLE);
    r->fix = true;
    float d = 0.0f;
    if (rudder_defl(&d)) {
        /* The source alone: the angle is the readout's, and a row that
         * changed with each reading would repaint the rows with it. */
        r->st = (uint8_t)RDY_OK;
        (void)enc_name(r->value, sizeof(r->value));
    } else {
        r->st = (uint8_t)RDY_WARN;
        ready_set_why(r, TR(RA_NO_ANGLE));
    }
    /* The angle node's state, amber at most: RUDDER drives without an
     * angle and has no ARM + START to refuse. */
    angle_node_row(r, false);
    if (r->st == (uint8_t)RDY_BAD) {
        r->st = (uint8_t)RDY_WARN;
    }
}

bool drive_enc_center_take(void)
{
    if (!enc_shown() || enc_src() != SERVO_ANGLE_AS5600) {
        return false;
    }
    settings_set(SET_ENC_CENTER, (float)svs_told()->enc_raw);
    s_drive.enc_taken = true;
    return true;
}

bool drive_zero_set(void)
{
    if (enc_src() == SERVO_ANGLE_IMU) {
        return imu_view_get()->r.zeroed;
    }
    if (enc_src() == SERVO_ANGLE_NODE) {
        return wireless_ang_view()->zeroed;
    }
    return s_drive.enc_taken || settings_get_int(SET_ENC_CENTER) != 0;
}

/**
 * @brief LIVE's ZERO: the zero MEASURED reads from, taken at the reading
 *        on show -- ENC CENTER from the AS5600's count, saved; the IMU's
 *        own zero, as SETUP > WIRELESS > IMU's ZERO takes it.
 * @return whether it was taken
 */
static bool live_zero_take(void)
{
    if (!enc_shown()) {
        return false;
    }
    if (enc_src() == SERVO_ANGLE_IMU) {
        return imu_view_zero();
    }
    if (enc_src() == SERVO_ANGLE_NODE) {
        /* The node's ZERO: the panel's, and RCNODE_OP_ZERO to the node.
         * Refused while the node warms up, and the band says why. */
        if (wireless_ang_warming()) {
            ui_router_set_alert(TR(ANODE_LOCK_WARMING));
            return false;
        }
        return wireless_ang_zero();
    }
    if (!drive_enc_center_take()) {
        return false;
    }
    settings_request_save();
    return true;
}

/**
 * @brief The ZERO row: SET, or the zero to take.  A tap takes it with a
 *        reading on show; on LIVE again once SET.
 * @param r the row
 */
static void zero_row(rdy_row_t *r)
{
    r->label = TR(RDY_ZERO);
    if (s.fn == SERVO_FN_LIVE) {
        r->fix = enc_shown();
        if (!drive_zero_set()) {
            r->st = (uint8_t)RDY_OPT;       /* LIVE drives without it */
            ready_set_why(r, TR(RA_NO_ZERO));
            return;
        }
        r->st = (uint8_t)RDY_OK;
        snprintf(r->value, sizeof(r->value), "%s", TR(RDY_SET));
        r->why = r->fix ? NULL : TR(RA_NO_ANGLE);
        return;
    }
    if (rudder_zeroed()) {
        r->st = (uint8_t)RDY_OK;
        snprintf(r->value, sizeof(r->value), "%s", TR(RDY_SET));
        return;
    }
    r->st  = (uint8_t)RDY_WARN;
    r->fix = enc_shown();
    ready_set_why(r, TR(RA_NO_ZERO));
}

bool drive_ready_row(int i, rdy_row_t *r)
{
    const drive_row_t k = kind_of(i);
    if (r == NULL || k == DRR_COUNT) {
        return false;
    }
    memset(r, 0, sizeof(*r));
    switch (k) {
    case DRR_PORT:   port_row(r);   break;
    case DRR_ANGLE:  angle_row(r);  break;
    case DRR_ZERO:   zero_row(r);   break;
    case DRR_SUPPLY: supply_row(r); break;
    default:         arm_row(r);    break;
    }
    return true;
}

const char *drive_hold_blocked(int *row)
{
    /* A node target: refused, never a local output instead. */
    const int n = drive_ready_count();
    const char *node = servo_arm_refusal();
    if (node != NULL) {
        if (row != NULL) {
            const drive_row_t at = refusal_row();
            *row = 0;
            while (*row < n - 1 && kind_of(*row) != at) {
                ++*row;
            }
        }
        return node;
    }
    for (int i = 0; i < n; ++i) {
        rdy_row_t r;
        if (drive_ready_row(i, &r) && r.st == (uint8_t)RDY_BAD) {
            if (row != NULL) {
                *row = i;
            }
            return r.why;
        }
    }
    return NULL;
}

drive_row_t drive_row_of(const char *why)
{
    if (why == NULL) {
        return DRR_COUNT;
    }
    /* The texts the rows put in `why` and show as their state, by row.  A
     * text is the table's own string, so the pointers compare. */
    const struct {
        const char *t;
        drive_row_t row;
    } k_own[] = {
        { TR(P5_LOCKED), DRR_SUPPLY },
        { TR(P5_NOT_READ), DRR_SUPPLY },
        { TR(SUP_HELD_REFUSED), DRR_SUPPLY },
        { TR(SUP_HELD_REFUSED_ESC), DRR_SUPPLY },
        { TR(SV_TAP_HV), DRR_SUPPLY },
        { TR(ALERT_ARM_PROG), DRR_ARM },
        { TR(ALERT_ARM_ESC), DRR_ARM },
        { ui_servo_str(SERVO_STR_START_LIMIT_RUNS), DRR_ARM },
        { ui_servo_str(SERVO_STR_START_AUTO_RUNS), DRR_ARM },
        { TR(RA_NO_ANGLE), DRR_ANGLE },
        { TR(RA_NO_ZERO), DRR_ZERO },
    };
    for (size_t i = 0; i < sizeof(k_own) / sizeof(k_own[0]); ++i) {
        if (why == k_own[i].t) {
            return k_own[i].row;
        }
    }
    return DRR_COUNT;
}

servo_seq_part_t drive_part_of(const char *why)
{
    /* A refusal is a red row's text: the supply's or ARM's. */
    switch (drive_row_of(why)) {
    case DRR_SUPPLY:
        return svs_seq_needs()->prog_5v   ? SERVO_SEQ_PART_PROG_5V
               : svs_seq_needs()->pd_mini ? SERVO_SEQ_PART_PD_MINI
                                    : SERVO_SEQ_PART_NONE;
    case DRR_ARM:
        return SERVO_SEQ_PART_ARM;
    default:
        return SERVO_SEQ_PART_NONE;
    }
}

void drive_ready_tap(int i)
{
    rdy_row_t r;
    if (!drive_ready_row(i, &r) || svs_seq_busy()) {
        return;                 /* the rows as the steps began */
    }
    switch (kind_of(i)) {
    case DRR_PORT:
        /* A node port whose SOURCE is not BENCH: the tap asks BENCH. */
        if (!node_ready_port_tap()) {
            port_list_open();
        }
        return;
    case DRR_ANGLE:
        angle_pick_open();
        return;
    case DRR_ZERO:
        if (r.fix && s.fn == SERVO_FN_LIVE) {
            if (live_zero_take()) {
                ++s.ctrl_rev;
                return;
            }
            break;
        }
        if (r.fix) {
            rudder_zero();
            return;
        }
        break;
    case DRR_SUPPLY:
        /* The PD mini off past 6.0V: OUTPUT ON's HV warning, whose own
         * hold switches it on; ARM never does. */
        if (r.fix && !s.ov_have && !modal_open()) {
            ask_hv_on();
            return;
        }
        break;
    default:
        break;
    }
    if (r.why != NULL) {
        char line[128];
        snprintf(line, sizeof(line), TR(RDY_BAND), r.label, r.why);
        ui_router_set_alert(line);
    }
}

/* --------------------------------------------------------------- ARM */

bool drive_arm_press(const touch_event_t *evt)
{
    if (evt == NULL || !drive_shown()) {
        return false;
    }
    if (svs_seq_busy()) {
        /* The steps stop on the press, every output off. */
        svs_seq_end(SERVO_TEST_AB_OPERATOR);
        ++s.arm_rev;
        return true;
    }
    if (svs_arm_stops()) {
        /* DISARM acts on the press and switches every output off; an ARM
         * asked and not answered counts as armed.  The
         * press takes no hold, so a finger left on the button arms
         * nothing when it reads ARM again. */
        svs_all_off();
        ++s.arm_rev;
        return true;
    }
    if (svs_arm_down()) {
        return true;            /* the contact that began it owns it */
    }
    const bool locked = svs_arm_locked();
    if (locked && prog_holds()) {
        ui_router_set_alert(prog_reg_hold_alert());
        return true;
    }
    char line[128];
    if (ready_refusal(line, sizeof(line)) != NULL) {
        ui_action_refused(line);
        return true;
    }
    if (locked) {
        return true;
    }
    svs_arm_hold_begin(evt->point.id,
                       drive_switches() ? TX_HOLD_HINT_ARM_SUPPLY
                                        : TX_HOLD_HINT_ARM);
    return true;
}

bool servo_screen_dial_hold(void)
{
    if (svs_seq_busy()) {
        svs_seq_end(SERVO_TEST_AB_OPERATOR);
        ++s.arm_rev;
        return true;
    }
    /* A test, a limit run or an AUTO run ends as the operator's stop, in
     * every phase: in its programmer session the run holds the bench SAFE
     * and would arm again, and a DISARM while it switches the bench counts
     * as its own (lim_end_now(), rauto_end_now()). */
    const bool run = svs_test_running()
                     || svs_lim_running()
                     || svs_rauto_running();
    if (run) {
        test_end_now(SERVO_TEST_AB_OPERATOR);
    }
    if (!svs_arm_stops()
        && s.pending.kind != SERVO_CMD_ARM) {
        if (run) {
            ++s.arm_rev;
        }
        return run;
    }
    svs_all_off();
    ++s.arm_rev;
    return true;
}

bool drive_arm_fired(void)
{
    if (!drive_shown()) {
        return false;
    }
    if (!drive_switches()) {
        post(SERVO_CMD_ARM, 0);
        return true;
    }
    /* The steps switch the supply, then arm: the press is spent, its
     * flash runs on. */
    svs_arm_hold_spend();
    if (drive_hold_blocked(NULL) == NULL) {
        (void)svs_seq_begin();
    }
    ++s.arm_rev;
    ++s.ctrl_rev;
    return true;
}

/** @brief What ARM's button shows, as one number: a change repaints it. */
static uint32_t s_arm_sig;

void drive_frame(float dt_s)
{
    (void)dt_s;
    if (!drive_shown()) {
        return;
    }
    /* What feeds the servo changed: the SET row and the plot with it. */
    const uint32_t feed = (uint32_t)feed_now();
    if (feed != s_drive.feed) {
        s_drive.feed = feed;
        ++s.sup_rev;
        ++s.power_rev;
    }
    /* A row that turns red under the hold drops it, and the band names
     * it: the hold fires only on a bench that may arm. */
    char line[128];
    if (svs_arm_down() && !svs_armed()
        && ready_refusal(line, sizeof(line)) != NULL
        && svs_arm_hold_leave()) {
        ui_router_set_alert(prog_holds() ? prog_reg_hold_alert() : line);
        ++s.arm_rev;
    }
    if (svs_seq_busy() && svs_seq_frame(drive_hold_blocked(NULL))) {
        /* The steps' last: ARMED, nothing more to start. */
        svs_seq_started(true, NULL);
    }
    const uint32_t sig = (drive_hold_blocked(NULL) != NULL ? 1u : 0u)
                         | (drive_switches() ? 2u : 0u)
                         | ((uint32_t)servo_seq_step_now(svs_seq()) << 2);
    if (sig != s_arm_sig) {
        s_arm_sig = sig;
        ++s.arm_rev;
    }
}

void drive_draw_arm(gfx_canvas_t *c)
{
    if (svs_seq_busy()) {
        /* The step under way, amber; a press stops it. */
        char label[40];
        (void)svs_seq_label(label, sizeof(label));
        ui_action_hold(c, svs_arm_rect(), label, UI_ACTION_WAITING,
                       UI_ACTION_WAITING, svs_arm_hold(), false, true,
                       SV_FONT_LABEL);
        return;
    }
    /* The fade runs to the red of ARMED, or to the amber of the steps
     * where the hold switches a part on first. */
    const bool armed = svs_arm_stops();
    ui_action_hold(c, svs_arm_rect(),
                   armed ? TR(SV_DISARM) : TR(SV_ARM_HOLD),
                   armed ? UI_ACTION_ACTIVE : UI_ACTION_AVAILABLE,
                   !armed && drive_switches() ? UI_ACTION_WAITING
                                              : UI_ACTION_ACTIVE,
                   svs_arm_hold(), svs_arm_down(),
                   armed || (!svs_arm_locked()
                             && drive_hold_blocked(NULL) == NULL),
                   SV_FONT_LABEL);
}

/* -------------------------------------------------------- the card */

void drive_render_card(gfx_canvas_t *c)
{
    const svs_told_t *told = svs_told();
    ui_card_clear(c, (gfx_rect_t){ RCARD_X, RCARD_Y, RCARD_W, RCARD_H },
                  ui_theme_color(UI_C_PANEL));
    ready_render(c);
    if (s.fn == SERVO_FN_LIVE) {
        /* SPEED over its value, left of the track. */
        char buf[24];
        snprintf(buf, sizeof(buf), "%d%%", s.speed_pct);
        gfx_text(c, RC_X, DRV_LV_SLIDER_Y, TR(SV_SPEED), SV_FONT_LABEL,
                 ui_theme_color(UI_C_TEXT_DIM), 1);
        gfx_text(c, RC_X, DRV_LV_SLIDER_Y + 20, buf, SV_FONT_LABEL,
                 ui_theme_color(UI_C_TEXT), 1);
        s.speed.color = ui_theme_color(UI_C_ACCENT);
        ui_slider_render(&s.speed, c);
    } else if (dial_fn()) {
        /* SPEED's row says when SPEED, not CURVE, decides how a sweep
         * moves: the curves then look alike. */
        char buf[24];
        snprintf(buf, sizeof(buf), "%d%%", s.speed_pct);
        const bool limits = svs_speed_limits_sweep();
        gfx_text(c, RC_X, DRV_SPEED_Y,
                 limits ? TR(SV_SPEED_LIMITS) : TR(SV_SPEED), SV_FONT_LABEL,
                 limits ? ui_theme_color(UI_C_WARN)
                        : ui_theme_color(UI_C_TEXT_DIM), 1);
        gfx_text_in(c, (gfx_rect_t){ RC_X, DRV_SPEED_Y, RC_W, 20 }, buf,
                    SV_FONT_LABEL, ui_theme_color(UI_C_TEXT), 1,
                    GFX_ALIGN_RIGHT);
        s.speed.color = ui_theme_color(UI_C_ACCENT);
        ui_slider_render(&s.speed, c);
    }
    drive_draw_set(c);
    drive_draw_plot(c);
    svs_draw_tag(c, drive_tag_rect());
    if (s.fn == SERVO_FN_LIVE) {
        /* CENTER sets a position: green, dimmed while SAFE. */
        ui_button_font(c, drive_act_rect(SERVO_FN_LIVE), TR(SV_CENTER_BTN),
                       ui_action_fill(UI_ACTION_AVAILABLE), false,
                       value_live(), SV_FONT_LABEL);
    } else if (s.fn == SERVO_FN_SWEEP) {
        /* SWEEP green; PAUSE red while a sweep drives the servo; PAUSED
         * amber while it is paused. */
        ui_button_font(c, drive_act_rect(SERVO_FN_SWEEP),
                       svs_paused()     ? TR(SV_PAUSED)
                       : svs_sweeping() ? TR(SV_PAUSE) : "SWEEP",
                       ui_action_fill(svs_sweeping() ? UI_ACTION_ACTIVE
                                      : svs_paused() ? UI_ACTION_WAITING
                                                 : UI_ACTION_AVAILABLE),
                       false,
                       svs_sweeping() || svs_paused()
                           || (value_live() && svs_sweep_able()
                               && told->surfaces
                               && told->link_up),
                       SV_FONT_LABEL);
    }
    if (dial_fn()) {
        ui_button_font(c, drive_release_rect(), TR(SV_RELEASE),
                       ui_theme_color(UI_C_PANEL_HI), false, true,
                       SV_FONT_LABEL);
    }
    ready_render_rail(c);
}

gfx_rect_t drive_speed_rect(void)
{
    if (s.fn == SERVO_FN_LIVE) {
        return (gfx_rect_t){ DRV_LV_TRACK_X, DRV_LV_SLIDER_Y,
                             (int16_t)(RC_X + RC_W - DRV_LV_TRACK_X),
                             SLIDER_H };
    }
    return dial_fn() ? (gfx_rect_t){ RC_X, DRV_SLIDER_Y, RC_W, SLIDER_H }
                     : (gfx_rect_t){ 0, 0, 0, 0 };
}

gfx_rect_t drive_tag_rect(void)
{
    return (gfx_rect_t){ RC_X,
                         (int16_t)(s.fn == SERVO_FN_LIVE ? DRV_LV_TAG_Y
                                                         : DRV_TAG_Y),
                         RC_W, DRV_TAG_H };
}

/* ------------------------------------------------- the SET row and plot */

/** @brief The SET row's top under the rows of the function shown.
 *  @return its y in the body */
static int set_y(void)
{
    return DRV_SET_Y(drive_ready_count());
}

gfx_rect_t drive_set_row_rect(void)
{
    if (!drive_shown()) {
        return (gfx_rect_t){ 0, 0, 0, 0 };
    }
    return (gfx_rect_t){ RC_X, (int16_t)set_y(),
                         (int16_t)(DRV_PLOT_X - DRV_VAL_GAP - RC_X),
                         DRV_SET_H };
}

gfx_rect_t drive_set_rect(int k)
{
    if (!drive_shown() || feed_now() == FEED_P5 || k < 0 || k > 1) {
        return (gfx_rect_t){ 0, 0, 0, 0 };
    }
    return (gfx_rect_t){ (int16_t)(RC_X + k * (DRV_VAL_W + DRV_VAL_GAP)),
                         (int16_t)set_y(), DRV_VAL_W, DRV_SET_H };
}

gfx_rect_t drive_plot_rect(void)
{
    if (!drive_shown()) {
        return (gfx_rect_t){ 0, 0, 0, 0 };
    }
    return (gfx_rect_t){ DRV_PLOT_X, (int16_t)set_y(), DRV_PLOT_W,
                         DRV_SET_H };
}

bool drive_set_down(const touch_event_t *evt)
{
    if (evt == NULL || !drive_shown()) {
        return false;
    }
    for (int k = 0; k < 2; ++k) {
        if (!gfx_rect_contains(drive_set_rect(k), evt->point.x,
                               evt->point.y)) {
            continue;
        }
        /* No set point moves under a programming port, and the band says
         * why. */
        if (supply_screen_port_held()) {
            ui_router_set_alert(prog_reg_esc_holds()
                                    ? TR(SUP_HELD_REFUSED_ESC)
                                    : TR(SUP_HELD_REFUSED));
            return true;
        }
        /* The set points as ARM's steps began, and one press at a time. */
        if (svs_seq_busy() || s.ov_have) {
            return true;
        }
        /* The run owns the set points while it runs. */
        test_end_now(SERVO_TEST_AB_OPERATOR);
        ov_take(evt, (k == 0) ? OP_SUP_V : OP_SUP_I, -1);
        return true;
    }
    return false;
}

void drive_draw_set(gfx_canvas_t *c)
{
    const gfx_rect_t r = drive_set_row_rect();
    gfx_fill_rect(c, r.x, r.y, r.w, r.h, ui_theme_color(UI_C_PANEL));
    if (feed_now() == FEED_P5) {
        /* The carrier's programming port: its 5V is fixed, nothing to
         * set. */
        gfx_text_in(c, (gfx_rect_t){ r.x, (int16_t)(r.y + 4), r.w, 16 },
                    "PROG 5V", UI_FONT_FINE, ui_theme_color(UI_C_TEXT_DIM),
                    1, GFX_ALIGN_LEFT);
        gfx_text_in(c, (gfx_rect_t){ r.x, (int16_t)(r.y + 24), r.w, 20 },
                    TR(SV_P5_FIXED), SV_FONT_LABEL,
                    ui_theme_color(UI_C_TEXT), 1, GFX_ALIGN_LEFT);
        return;
    }
    char v[12], a[12];
    snprintf(v, sizeof(v), "%.2fV", (double)supply_screen_set_v());
    snprintf(a, sizeof(a), "%.2fA", (double)supply_screen_set_i());
    /* Held by a programming port they take no press, and say so. */
    const bool held = supply_screen_port_held();
    const struct {
        const char *label, *txt;
        gfx_color_t col;
        int op;
    } k[2] = {
        { "SET V", v, held ? ui_theme_color(UI_C_TEXT_FAINT)
                           : ui_theme_color(UI_C_VOLT), OP_SUP_V },
        { "SET A", a, held ? ui_theme_color(UI_C_TEXT_FAINT)
                           : ui_theme_color(UI_C_CURR), OP_SUP_I },
    };
    for (int i = 0; i < 2; ++i) {
        const gfx_rect_t b = drive_set_rect(i);
        const bool down = s.ov_have && s.ov_pressed == k[i].op;
        if (held) {
            ui_well(c, b, ui_theme_color(UI_C_PANEL_SUNK));
        } else {
            ui_key_face(c, b, down ? ui_theme_color(UI_C_PANEL_HI)
                                   : ui_theme_color(UI_C_PANEL_SUNK),
                        ui_theme_color(UI_C_EDGE));
        }
        gfx_text_in(c, (gfx_rect_t){ b.x, (int16_t)(b.y + 4), b.w, 16 },
                    k[i].label, UI_FONT_FINE,
                    ui_theme_color(UI_C_TEXT_DIM), 1, GFX_ALIGN_CENTER);
        gfx_text_in(c, (gfx_rect_t){ b.x, (int16_t)(b.y + 24), b.w, 20 },
                    k[i].txt, SV_FONT_LABEL, k[i].col, 1, GFX_ALIGN_CENTER);
    }
}

void drive_draw_plot(gfx_canvas_t *c)
{
    svs_power_view(c, drive_plot_rect());
}

bool drive_tag_down(const touch_event_t *evt)
{
    if (evt == NULL || !drive_shown()
        || !gfx_rect_contains(drive_tag_rect(), evt->point.x,
                              evt->point.y)) {
        return false;
    }
    /* The profile opens over the screen: not under a press held anywhere,
     * whose release the list would take. */
    ready_press_tag(evt);
    return true;
}

void drive_tag_tap(void)
{
    svs_profile_open(SVS_PROF_TYPE);
}

/* ------------------------------------------------------------ for tests */

bool servo_screen_arm_switches(void)
{
    return drive_switches();
}
