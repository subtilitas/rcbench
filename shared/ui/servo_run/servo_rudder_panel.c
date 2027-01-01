/**
 * @file
 * @brief The SERVO workbench's RUDDER task: the control surface's
 *        deflection in ° and mm, LENGTH, the buttons that drive 1000us,
 *        CENTER and 2000us, the step keys -10us and +10us without a knob,
 *        ZERO, the MAX of each side, the angle source's state line and
 *        the side view of the surface at the deflection shown.
 *
 * See servo_rudder_int.h for the layout.  The angle is the one the screen
 * takes in (servo_screen_encoder(), enc_shown(), enc_deg_now()), in the
 * direction of the commanded angle as LIVE's MEASURED reading is; the zero
 * and the MAX are kept in the source's own sign, so REVERSE flips what is
 * shown and keeps the zero.  The zero is taken from the source's count 0,
 * not from ENC CENTER, so a new ENC CENTER moves no deflection after ZERO.
 * The buttons post as the output card's CENTER does, through the screen's
 * own seam: the output, the PORT button that names it and the footer's ARM
 * are the same on every function screen.  RUDDER AUTO is this card with
 * AUTO's box in the place of LENGTH and the drive buttons, on a screen of
 * its own.
 *
 * SPDX-License-Identifier: MIT
 */

#include <math.h>
#include <stdio.h>
#include <string.h>

#include "gfx_key.h"
#include "servo_rudder_flap.h"
#include "settings.h"
#include "ui_keypad.h"
#include "ui_text.h"
#include "ui_theme.h"
#include "ui_widgets.h"

/* Last: its layout macros have short names (W, H, PAD), which no header
 * included after it may meet. */
#include "servo_screen_core_int.h"
#include "servo_run_int.h"
#include "servo_state_test.h"

/** @brief The card's inner column: from x 18, 500px wide. */
#define RUD_X      (PAD + 10)
#define RUD_W      500                    /**< Its width, px. */
#define RUD_MM_X   (RUD_X + 250)          /**< The mm reading's column. */
#define RUD_LBL_Y  (CARD_Y + 8)           /**< The readings' labels. */
#define RUD_NUM_Y  (CARD_Y + 30)          /**< Their numerals, 44px. */
#define RUD_MAX_Y  (CARD_Y + 82)          /**< The MAX lines. */
#define RUD_LEN_Y  (CARD_Y + 112)         /**< LENGTH's row. */
#define RUD_BTN_Y  (CARD_Y + 172)         /**< 1000us, CENTER, 2000us. */
#define RUD_BTN_W  160                    /**< One of them, px. */
#define RUD_GAP    10                     /**< Between two, px. */
#define RUD_ZERO_Y (CARD_Y + 232)         /**< ZERO and RESET MAX. */
#define RUD_ZERO_W 160                    /**< One of them, px. */
/** @brief -10us's left edge: right of RESET MAX, x 358. */
#define RUD_STEP_X (RUD_X + 2 * (RUD_ZERO_W + RUD_GAP))
#define RUD_STEP_W 75                     /**< -10us or +10us, px. */
#define RUD_ST_Y   (CARD_Y + 292)         /**< The first state line. */
#define RUD_ST_P   20                     /**< The state lines' pitch. */
#define RUD_LEN_VAL_W 200                 /**< LENGTH's value, px. */
#define RUD_FLAP_AX (RUD_X + RUD_SIDE_W + 10) /**< The side view's left. */
#define RUD_FLAP_AY (CARD_Y + 284)        /**< Its top: under ZERO's row. */

_Static_assert(3 * RUD_BTN_W + 2 * RUD_GAP == RUD_W,
               "the three buttons fill the column");
_Static_assert(2 * RUD_ZERO_W + RUD_GAP < RUD_W,
               "ZERO and RESET MAX fit the column");
_Static_assert(RUD_STEP_X + 2 * RUD_STEP_W + RUD_GAP == RUD_X + RUD_W,
               "-10us and +10us fill the ZERO row's third slot");
_Static_assert(RUD_STEP_W >= UI_TAP_MIN, "a step key is a finger wide");
_Static_assert(RUD_X + RUD_W <= PAD + LCARD_W - 10,
               "the column ends inside the card");
_Static_assert(RUD_ST_Y + RUD_LINES * RUD_ST_P <= CARD_FLOOR,
               "the state lines end above the footer");
_Static_assert(RUD_NUM_Y + READ_NUM_H <= RUD_MAX_Y - 4,
               "the numerals end above the MAX lines");
_Static_assert(RUD_FLAP_AY >= RUD_ZERO_Y + UI_TAP_MIN + 4,
               "the side view starts under the ZERO row");
_Static_assert(RUD_FLAP_AY < CARD_FLOOR - 100,
               "the side view ends at the card's floor, at least 100px tall");

/* ------------------------------------------------------------ the state */

/** @brief RUDDER's state. */
typedef struct {
    /** @brief The zero and the MAX of each side, in the source's own
     *         sign: REVERSE flips what is shown, not what is kept. */
    servo_rudder_t geo;
    /** @brief The source @ref geo is kept against: 0 none yet, 1 the
     *         AS5600, 2 + 2 x AXIS + SIGN the IMU, plus 16 x the IMU's
     *         zero generation.  Another source in force drops the zero
     *         and the MAX. */
    uint32_t geo_src;
    uint8_t  pressed;       /**< rudder_ctl_t a tap is on, RUD_C_NONE   */
    uint8_t  press_id;      /**< that contact's track id                */
    float    held_s;        /**< how long -10us or +10us is held, s     */
    uint32_t drawn_card[2]; /**< card_sig() as each buffer drew it */
    uint32_t drawn_read[2]; /**< read_sig() as each buffer drew it */
    uint32_t drawn_flap[2]; /**< the side view's sig as each buffer drew it,
                             *   its angle left out                     */
    int16_t  drawn_dd[2];   /**< the flap's angle each buffer drew, 0.1° */
} rudder_t;

/** @brief The one instance. */
static rudder_t s_rud;

/* Zeroes: no press, and buffers that have drawn no card yet repaint it
 * whole. */
void rudder_init(void)
{
    memset(&s_rud, 0, sizeof(s_rud));
    servo_rudder_init(&s_rud.geo);
}

/**
 * @brief The source's angle now, in its own sign, from its count 0: what
 *        ZERO takes, so ENC CENTER has no part in a deflection after it.
 * @return degrees, -180 up to 180
 */
static float src_abs_now(void)
{
    return enc_abs_now();
}

/**
 * @brief The deflection now, in the source's own sign: from the zero once
 *        taken, else the angle from the source's center (enc_deg_now()
 *        without REVERSE).
 * @return degrees
 */
static float src_defl_now(void)
{
    if (s_rud.geo.zeroed) {
        return servo_rudder_defl(&s_rud.geo, src_abs_now());
    }
    const float d = enc_deg_now();
    return s.reverse ? -d : d;
}

/**
 * @brief The source in force as rudder_t's geo_src keeps it: the AS5600,
 *        the IMU with its AXIS and SIGN, or the angle node with its own.
 * @return 1 the AS5600; 2 + 2 x AXIS + SIGN + 8 for 9-AXIS + 16 x the zero
 *         generation the IMU, and the node's alike with the top bit set
 */
static uint32_t src_key(void)
{
    const svs_told_t *told = svs_told();
    if (enc_src() == SERVO_ANGLE_NODE) {
        /* A new node zero moves every node angle, as the IMU's does; the
         * angle about a run's hinge line is another one than the axis'. */
        return 0x80000000u + 2u + 2u * (told->nod_axis & 1u)
               + (told->nod_neg ? 1u : 0u)
               + 16u * ((told->nod_zero_gen
                         + svs_node_line()->gen) & 0x07FFFFFFu);
    }
    if (enc_src() != SERVO_ANGLE_IMU) {
        return 1u;
    }
    /* A new IMU zero moves every IMU angle, and ALGORITHM changes the
     * sensor's fusion: each is another source too. */
    return 2u + 2u * (told->imu_axis & 3u) + (told->imu_neg ? 1u : 0u)
           + (settings_get_int(SET_IMU_ALGO) == 1 ? 8u : 0u)
           + 16u * (told->imu_zero_gen & 0x07FFFFFFu);
}

/** @brief SET_RUDDER_ZERO_KEY of a zero saved on the AS5600, the one
 *         source whose zero is kept across a restart. */
#define ZERO_KEY_AS5600 1

/**
 * @brief The zero and the MAX dropped when the source in force is not the
 *        one they were taken from: another sensor's counts, or the IMU's
 *        other AXIS or SIGN, have no relation to them.  A zero saved on
 *        the AS5600 comes back while the AS5600 is the source (the MAX
 *        does not); any other source drops it, as does a saved key that
 *        is not the AS5600's.
 */
static void geo_follow_source(void)
{
    const uint32_t k = src_key();
    if (s_rud.geo_src != k) {
        servo_rudder_init(&s_rud.geo);
        s_rud.geo_src = k;
    }
    const int saved = settings_get_int(SET_RUDDER_ZERO_KEY);
    if (saved != 0
        && (saved != ZERO_KEY_AS5600 || enc_src() != SERVO_ANGLE_AS5600)) {
        settings_set(SET_RUDDER_ZERO_KEY, 0.0f);
        settings_request_save();
    } else if (saved == ZERO_KEY_AS5600 && !s_rud.geo.zeroed) {
        s_rud.geo.zeroed   = true;
        s_rud.geo.zero_deg = settings_get(SET_RUDDER_ZERO_DEG);
    }
}

/**
 * @brief ZERO: the zero taken now, and saved on the AS5600, whose wire
 *        carries it.  An IMU zero lasts until the restart: the IMU's
 *        Bluetooth LE link is not authenticated (docs/ReleaseSignatures.md), and a
 *        sender in its place at ZERO must not leave a zero that outlives
 *        the session.
 */
static void take_zero(void)
{
    servo_rudder_zero(&s_rud.geo, src_abs_now());
    const bool keep = enc_src() == SERVO_ANGLE_AS5600;
    settings_set(SET_RUDDER_ZERO_DEG, keep ? s_rud.geo.zero_deg : 0.0f);
    settings_set(SET_RUDDER_ZERO_KEY, keep ? (float)ZERO_KEY_AS5600 : 0.0f);
    settings_request_save();
}

void rudder_zero_by(float deg)
{
    servo_rudder_zero(&s_rud.geo, s_rud.geo.zero_deg
                                      + (s.reverse ? -deg : deg));
}

void rudder_zero_at(float deg)
{
    geo_follow_source();        /* the zero of the source before is none */
    servo_rudder_zero(&s_rud.geo, deg);
}

void rudder_angle(void)
{
    geo_follow_source();
    if (!enc_shown()) {
        return;
    }
    servo_rudder_track(&s_rud.geo, src_defl_now());
}

const servo_rudder_t *rudder_geo(void)
{
    geo_follow_source();
    return &s_rud.geo;
}

bool rudder_zeroed(void)
{
    return s_rud.geo.zeroed;
}

void rudder_zero_keep(rudder_zero_t *k)
{
    geo_follow_source();
    k->geo = s_rud.geo;
    k->src = s_rud.geo_src;
}

void rudder_zero_put(const rudder_zero_t *k)
{
    s_rud.geo     = k->geo;
    s_rud.geo_src = k->src;
}

void rudder_zero_drop(void)
{
    geo_follow_source();
    servo_rudder_init(&s_rud.geo);
}

const servo_rudder_t *servo_state_rudder(void)
{
    return &s_rud.geo;
}

bool rudder_pressed(void)
{
    return s_rud.pressed != RUD_C_NONE;
}

bool rudder_shown(void)
{
    return wb_task() == UI_WB_RUDDER && !modal_open() && !prog_shown();
}

rudder_src_t rudder_source(void)
{
    /* SETUP's AS5600 switch holds for the AS5600 alone: the IMU's angle
     * comes in valid only while the IMU is on and connected. */
    if (enc_src() == SERVO_ANGLE_AS5600 && !settings_get_bool(SET_ENC_EN)) {
        return RUD_SRC_OFF;
    }
    if (!svs_told()->link_up) {
        return RUD_SRC_NO_LINK;
    }
    if (svs_told()->enc_no_magnet) {
        return RUD_SRC_NO_MAGNET;
    }
    return enc_shown() ? RUD_SRC_LIVE : RUD_SRC_STALE;
}

bool rudder_defl(float *deg)
{
    geo_follow_source();
    if (deg == NULL || !enc_shown()) {
        return false;
    }
    const float d = src_defl_now();
    *deg = s.reverse ? -d : d;
    return true;
}

bool rudder_max(int k, float *mag)
{
    const int side = s.reverse ? 1 - k : k;
    if (!s_rud.geo.have[side]) {
        return false;
    }
    *mag = s_rud.geo.max_deg[side];
    return true;
}

/**
 * @brief LENGTH in force, mm.
 * @return the setting; 0 while it is not set
 */
static float len_now(void)
{
    const float l = settings_get(SET_RUDDER_LEN_MM);
    return (l >= SERVO_RUDDER_LEN_MIN_MM) ? l : 0.0f;
}

/* ----------------------------------------------------------- the layout */

bool rudder_steps_shown(void)
{
    /* AUTO's view has its plot in the slot, the linkage check's its BACK; a
     * knob that answers moves the horn by itself. */
    return !rauto_viewed() && !lkr_viewed()
           && !(settings_get_bool(SET_KNOB_EN) && svs_told()->knob_answers);
}

gfx_rect_t rudder_rect(rudder_ctl_t k)
{
    /* AUTO's box holds the place of LENGTH and the drive buttons. */
    if (rauto_viewed() && k >= RUD_C_LENGTH && k <= RUD_C_2000) {
        return (gfx_rect_t){ 0, 0, 0, 0 };
    }
    if (((k == RUD_C_MINUS || k == RUD_C_PLUS) && !rudder_steps_shown())
        || (k == RUD_C_LENGTH && lkr_viewed())) {
        return (gfx_rect_t){ 0, 0, 0, 0 };
    }
    switch (k) {
    case RUD_C_LENGTH:
        return (gfx_rect_t){ RUD_X, RUD_LEN_Y, RUD_W, UI_TAP_MIN };
    case RUD_C_1000:
    case RUD_C_CENTER:
    case RUD_C_2000: {
        const int i = (int)k - (int)RUD_C_1000;
        return (gfx_rect_t){ (int16_t)(RUD_X + i * (RUD_BTN_W + RUD_GAP)),
                             RUD_BTN_Y, RUD_BTN_W, UI_TAP_MIN };
    }
    case RUD_C_ZERO:
    case RUD_C_RESET: {
        const int i = (int)k - (int)RUD_C_ZERO;
        return (gfx_rect_t){ (int16_t)(RUD_X + i * (RUD_ZERO_W + RUD_GAP)),
                             RUD_ZERO_Y, RUD_ZERO_W, UI_TAP_MIN };
    }
    case RUD_C_MINUS:
    case RUD_C_PLUS: {
        const int i = (int)k - (int)RUD_C_MINUS;
        return (gfx_rect_t){ (int16_t)(RUD_STEP_X
                                       + i * (RUD_STEP_W + RUD_GAP)),
                             RUD_ZERO_Y, RUD_STEP_W, UI_TAP_MIN };
    }
    default:
        return (gfx_rect_t){ 0, 0, 0, 0 };
    }
}

gfx_rect_t rudder_readout_rect(void)
{
    return (gfx_rect_t){ RUD_X, (int16_t)(RUD_LBL_Y - 2), RUD_W,
                         (int16_t)(RUD_MAX_Y + 24 - RUD_LBL_Y + 2) };
}

gfx_rect_t rudder_state_rect(void)
{
    return (gfx_rect_t){ RUD_X, (int16_t)(RUD_ST_Y - 2), RUD_SIDE_W,
                         (int16_t)(RUD_LINES * RUD_ST_P + 2) };
}

gfx_rect_t rudder_flap_rect(void)
{
    return (gfx_rect_t){ RUD_FLAP_AX, RUD_FLAP_AY,
                         (int16_t)(PAD + LCARD_W - 10 - RUD_FLAP_AX),
                         (int16_t)(CARD_FLOOR - 2 - RUD_FLAP_AY) };
}

gfx_rect_t rudder_len_value_rect(void)
{
    return (gfx_rect_t){ (int16_t)(RUD_X + RUD_W - RUD_LEN_VAL_W), RUD_LEN_Y,
                         RUD_LEN_VAL_W, UI_TAP_MIN };
}

/* -------------------------------------------------------- the presses */

/**
 * @brief 1000us, CENTER or 2000us: a position, refused while the value is
 *        not live, as the output card's CENTER is.  It takes the horn from
 *        a run and a sweep.  1000us and 2000us are angles of the profile
 *        in force, held to TRAVEL and the pulse range; the PULSE line says
 *        the pulse driven.
 * @param k the button
 */
static void drive(rudder_ctl_t k)
{
    if (!value_live()) {
        return;
    }
    test_end_now(SERVO_TEST_AB_OPERATOR);
    stop_sweep();
    if (k == RUD_C_CENTER) {
        s.commanded_deg = 0.0f;
        post(SERVO_CMD_CENTER, svs_deg_to_us(0.0f));
        ++s.dial_rev;
    } else {
        (void)svs_command(us_to_deg((k == RUD_C_1000) ? 1000u : 2000u));
    }
    ++s.ctrl_rev;
}

/**
 * @brief -10us or +10us: the commanded pulse RUD_STEP_US shorter or
 *        longer, from the commanded pulse, refused while the value is not
 *        live.  It takes the horn from a run and a sweep as the drive
 *        buttons do, and the pulse is held to PULSE MIN..MAX and, as an
 *        angle, to TRAVEL, whichever comes first; at an end the pulse
 *        stays.
 * @param k RUD_C_MINUS or RUD_C_PLUS
 */
static void step(rudder_ctl_t k)
{
    if (!value_live()) {
        return;
    }
    test_end_now(SERVO_TEST_AB_OPERATOR);
    stop_sweep();
    /* From the commanded pulse, which svs_deg_to_us() holds to MIN..MAX:
     * a command past an end steps back from that end at once. */
    int to = (int)svs_deg_to_us(s.commanded_deg)
             + ((k == RUD_C_PLUS) ? RUD_STEP_US : -RUD_STEP_US);
    if (to < (int)s.min_us) { to = (int)s.min_us; }
    if (to > (int)s.max_us) { to = (int)s.max_us; }
    (void)svs_command(us_to_deg_f((float)to));
}

/** @brief The press on -10us or +10us ends: the position stays, as the
 *         drive buttons leave it. */
static void step_end(void)
{
    s_rud.pressed = RUD_C_NONE;
    ++s.ctrl_rev;
}

/**
 * @brief Whether @p k is -10us or +10us.
 * @param k the control
 * @return true when @p k is -10us or +10us
 */
static bool is_step(rudder_ctl_t k)
{
    return k == RUD_C_MINUS || k == RUD_C_PLUS;
}

void rudder_tick(float dt_s)
{
    const rudder_ctl_t k = (rudder_ctl_t)s_rud.pressed;
    if (!is_step(k)) {
        return;
    }
    if (!rudder_shown() || !rudder_steps_shown() || !value_live()) {
        step_end();
        return;
    }
    const int n = ui_key_repeat(&s_rud.held_s, dt_s);
    for (int i = 0; i < n; ++i) {
        step(k);
    }
}

/**
 * @brief LENGTH's keypad over the left column: 0 or 10 to 500mm, its OK
 *        taken by the settings' keypad rule (keypad_done()).
 */
static void open_length(void)
{
    const setting_def_t *d = settings_def(SET_RUDDER_LEN_MM);
    ui_keypad_open(&s.kp, overlay_area(), TR(RUD_LENGTH), d->unit,
                   settings_get(SET_RUDDER_LEN_MM), d->min, d->max,
                   decimals_of(SET_RUDDER_LEN_MM));
    s.kp_target  = KT_SETTING;
    s.kp_setting = SET_RUDDER_LEN_MM;
}

/**
 * @brief A tap released on @p k: LENGTH's keypad, ZERO (taken only from a
 *        reading on show), RESET MAX.
 * @param k the control
 */
static void act(rudder_ctl_t k)
{
    geo_follow_source();
    /* AUTO measures from the zero and LENGTH as they stood at its start:
     * neither changes, nor MAX, while it runs. */
    if (svs_rauto_running()) {
        return;
    }
    switch (k) {
    case RUD_C_LENGTH:
        open_length();
        break;
    case RUD_C_ZERO:
        if (svs_run_giving()) {     /* the person's own zero comes back */
            ui_action_refused(ui_servo_str(SERVO_STR_START_BUSY));
        } else if (enc_shown()) {
            take_zero();
        }
        break;
    case RUD_C_RESET:
        servo_rudder_reset_max(&s_rud.geo);
        break;
    default:
        break;
    }
}

void rudder_zero(void)
{
    act(RUD_C_ZERO);
    ++s.ctrl_rev;
}

void rudder_down(const touch_event_t *evt)
{
    if (evt == NULL) {
        return;
    }
    /* A DOWN with the held step key's own id: the contact's UP was lost,
     * and the press it latched ends here. */
    if (is_step((rudder_ctl_t)s_rud.pressed)
        && evt->point.id == s_rud.press_id) {
        step_end();
    }
    if (!rudder_shown() || svs_gk_rauto_down(evt) || lk_key_down(evt)
        || lkr_down(evt) || rauto_down(evt)) {
        return;
    }
    for (int k = RUD_C_LENGTH; k < RUD_C_COUNT; ++k) {
        if (!gfx_rect_contains(rudder_rect((rudder_ctl_t)k), evt->point.x,
                               evt->point.y)) {
            continue;
        }
        if (k == RUD_C_1000 || k == RUD_C_CENTER || k == RUD_C_2000) {
            /* A second finger on a drive button takes the horn from a
             * held step key, whose repeats end. */
            if (is_step((rudder_ctl_t)s_rud.pressed)) {
                step_end();
            }
            drive((rudder_ctl_t)k);
        } else if (is_step((rudder_ctl_t)k)) {
            /* A step on the press, then the repeats while it is held. */
            if (s_rud.pressed == RUD_C_NONE && value_live()) {
                s_rud.pressed  = (uint8_t)k;
                s_rud.press_id = evt->point.id;
                s_rud.held_s   = 0.0f;
                step((rudder_ctl_t)k);
                ++s.ctrl_rev;
            }
        } else if (s_rud.pressed == RUD_C_NONE
                   && !svs_rauto_running()) {
            s_rud.pressed  = (uint8_t)k;
            s_rud.press_id = evt->point.id;
            ++s.ctrl_rev;
        }
        return;
    }
}

bool rudder_rest(const touch_event_t *evt)
{
    if (evt == NULL || s_rud.pressed == RUD_C_NONE
        || evt->point.id != s_rud.press_id) {
        return false;
    }
    const rudder_ctl_t k = (rudder_ctl_t)s_rud.pressed;
    if (is_step(k)) {
        /* A release, or a finger that leaves the key, ends the repeat. */
        if (evt->type == TOUCH_EVENT_UP
            || !gfx_rect_contains(rudder_rect(k), evt->point.x,
                                  evt->point.y)) {
            step_end();
        }
        return true;
    }
    if (evt->type == TOUCH_EVENT_UP) {
        s_rud.pressed = RUD_C_NONE;
        ++s.ctrl_rev;
        if (touch_event_is_tap_up(evt) && rudder_shown()
            && gfx_rect_contains(rudder_rect(k), evt->point.x,
                                 evt->point.y)) {
            act(k);
        }
    }
    return true;
}

void rudder_cancel(void)
{
    lkr_cancel();
    if (s_rud.pressed != RUD_C_NONE) {
        s_rud.pressed = RUD_C_NONE;
        ++s.ctrl_rev;
    }
}

/* ------------------------------------------------------------ the texts */

/**
 * @brief A reading's text: signed, or the dashes.  Degrees of the IMU in
 *        hundredths, the AS5600's and every mm in tenths.
 * @param buf where it goes
 * @param n its size
 * @param have a value is on show
 * @param v the value
 * @param deg the value is degrees
 */
static void num_text(char *buf, size_t n, bool have, float v, bool deg)
{
    if (!have) {
        snprintf(buf, n, "---");
    } else if (deg) {
        (void)svs_angle_text(buf, n, v, true);
    } else {
        snprintf(buf, n, "%+.1f", (double)v);
    }
}

/**
 * @brief A MAX line: MAX, then the negative side and the positive, in °
 *        or with LENGTH in mm.
 * @param buf where it goes
 * @param n its size
 * @param mm the line of the mm reading
 * @return @p buf
 */
static const char *max_line(char *buf, size_t n, bool mm)
{
    char side[2][20];
    for (int k = 0; k < 2; ++k) {
        float mag = 0.0f;
        if (!rudder_max(k, &mag)) {
            snprintf(side[k], sizeof(side[k]), "---");
            continue;
        }
        const float v = mm ? servo_rudder_mm(mag, len_now()) : mag;
        char t[12];
        if (mm) {
            snprintf(t, sizeof(t), "%.1f", (double)v);
        } else {
            (void)svs_angle_text(t, sizeof(t), v, false);
        }
        snprintf(side[k], sizeof(side[k]), "%c%s%s", (k == 0) ? '-' : '+', t,
                 mm ? "mm" : "°");
    }
    snprintf(buf, n, "%s %s  %s", TR(RUD_MAX), side[0], side[1]);
    return buf;
}

const char *rudder_line(int i, char *buf, size_t n)
{
    if (buf == NULL || n == 0u) {
        return "";
    }
    buf[0] = '\0';
    geo_follow_source();
    switch (i) {
    case 0: {
        char name[12];
        (void)enc_name(name, sizeof(name));
        switch (rudder_source()) {
        case RUD_SRC_OFF:
            snprintf(buf, n, TR(RUD_SRC_OFF), name);
            break;
        case RUD_SRC_NO_LINK:
            snprintf(buf, n, "%s", TR(RUD_SRC_NO_LINK));
            break;
        case RUD_SRC_NO_MAGNET:
            snprintf(buf, n, TR(RUD_SRC_NO_MAGNET), name);
            break;
        case RUD_SRC_STALE:
            snprintf(buf, n, TR(RUD_SRC_STALE), name);
            break;
        default:
            snprintf(buf, n, TR(RUD_SRC_LIVE), name);
            break;
        }
        break;
    }
    case 1:
        snprintf(buf, n, TR(RUD_PULSE), servo_screen_commanded_text());
        break;
    case 2:
        if (!s_rud.geo.zeroed) {
            snprintf(buf, n, "%s", TR(RUD_NOT_ZEROED));
        }
        break;
    case 3:
        if (!value_live()) {
            snprintf(buf, n, "%s", ui_servo_str(SERVO_STR_START_NOT_ARMED));
        }
        break;
    default:
        break;
    }
    return buf;
}

/* ---------------------------------------------------------- the drawing */

/** @brief The width a reading with its unit takes at most, px: the
 *         column's 250 less a 10px gap to the next. */
#define RUD_READ_W 240

/**
 * @brief The numerals of a reading in the 32 x 44 face, then the unit in
 *        the 20 x 36 face on their foot.  -500.0mm, the widest reading in
 *        mm, takes 236px of the column's 250 (test_rudder_layout).  A
 *        reading wider than RUD_READ_W, an IMU angle of 100.00° or more,
 *        takes the 20 x 36 face for its numerals too, on the same foot.
 * @param c the canvas
 * @param x the column's left edge
 * @param t the numerals
 * @param unit the unit
 * @param col their colour
 */
static void reading(gfx_canvas_t *c, int x, const char *t, const char *unit,
                    gfx_color_t col)
{
    const int wu = gfx_text_width(SV_FONT_HEAD, unit, 1);
    const gfx_font_t *f = SV_FONT_NUM;
    if (gfx_text_width(f, t, 1) + 4 + wu > RUD_READ_W) {
        f = SV_FONT_HEAD;
    }
    const int w = gfx_text_width(f, t, 1);
    gfx_text(c, x, RUD_NUM_Y + READ_NUM_H - f->height, t, f, col, 1);
    gfx_text(c, x + w + 4, RUD_NUM_Y + READ_NUM_H - SV_FONT_HEAD->height,
             unit, SV_FONT_HEAD, ui_theme_color(UI_C_TEXT_DIM), 1);
}

/**
 * @brief The readout: DEFLECTION in °, and with LENGTH the trailing edge's
 *        travel in mm, else the line that asks for LENGTH; the MAX of each
 *        side under each.
 * @param c the canvas
 */
static void draw_readout(gfx_canvas_t *c)
{
    const gfx_rect_t r = rudder_readout_rect();
    gfx_fill_rect(c, r.x, r.y, r.w, r.h, ui_theme_color(UI_C_PANEL));
    float defl = 0.0f;
    const bool have = rudder_defl(&defl);
    const gfx_color_t num = have ? ui_theme_color(UI_C_ACCENT)
                                 : ui_theme_color(UI_C_TEXT_DIM);
    char t[24], line[64];
    gfx_text(c, RUD_X, RUD_LBL_Y, TR(RUD_DEFL), SV_FONT_LABEL,
             ui_theme_color(UI_C_TEXT_DIM), 1);
    num_text(t, sizeof(t), have, defl, true);
    reading(c, RUD_X, t, "°", num);
    gfx_text(c, RUD_X, RUD_MAX_Y, max_line(line, sizeof(line), false),
             SV_FONT_LABEL, ui_theme_color(UI_C_TEXT), 1);
    const float len = len_now();
    if (len <= 0.0f) {
        gfx_text(c, RUD_MM_X, RUD_NUM_Y + 12, TR(RUD_NO_LENGTH),
                 SV_FONT_LABEL, ui_theme_color(UI_C_TEXT_DIM), 1);
        return;
    }
    gfx_text(c, RUD_MM_X, RUD_LBL_Y, TR(RUD_EDGE), SV_FONT_LABEL,
             ui_theme_color(UI_C_TEXT_DIM), 1);
    num_text(t, sizeof(t), have, servo_rudder_mm(defl, len), false);
    reading(c, RUD_MM_X, t, "mm", num);
    gfx_text(c, RUD_MM_X, RUD_MAX_Y, max_line(line, sizeof(line), true),
             SV_FONT_LABEL, ui_theme_color(UI_C_TEXT), 1);
}

/**
 * @brief The state lines, one under the other, those with nothing to say
 *        left out: the source, in the warning colour while it gives no
 *        reading; the pulse; the zero not taken; ARM FIRST while SAFE, in
 *        the warning colour.
 * @param c the canvas
 */
static void draw_state(gfx_canvas_t *c)
{
    if (lkr_viewed()) {
        lkr_draw_lines(c);
        return;
    }
    lkr_draw_key(c);
    const gfx_rect_t r = rudder_state_rect();
    gfx_fill_rect(c, r.x, r.y, r.w, r.h, ui_theme_color(UI_C_PANEL));
    int y = RUD_ST_Y;
    for (int i = 0; i < RUD_LINES; ++i) {
        char line[64];
        if (rudder_line(i, line, sizeof(line))[0] == '\0') {
            continue;
        }
        const bool warn = (i == 0 && rudder_source() != RUD_SRC_LIVE)
                          || i == 3;
        gfx_text_in(c, (gfx_rect_t){ RUD_X, (int16_t)y, RUD_SIDE_W, 20 },
                    line, SV_FONT_LABEL,
                    warn ? ui_theme_color(UI_C_WARN)
                         : ui_theme_color(UI_C_TEXT_DIM),
                    1, GFX_ALIGN_LEFT);
        y += RUD_ST_P;
    }
}

/**
 * @brief LENGTH's row: its label, and its value as the settings' rows draw
 *        one.
 * @param c the canvas
 */
static void draw_length(gfx_canvas_t *c)
{
    const gfx_rect_t rr = rudder_rect(RUD_C_LENGTH);
    gfx_text(c, rr.x, rr.y + 14, TR(RUD_LENGTH), SV_FONT_LABEL,
             ui_theme_color(UI_C_TEXT_DIM), 1);
    char v[24];
    const float len = len_now();
    if (len > 0.0f) {
        snprintf(v, sizeof(v), "%.0fmm", (double)len);
    } else {
        snprintf(v, sizeof(v), "%s", TR(RUD_LEN_NOT_SET));
    }
    ui_button_font(c, rudder_len_value_rect(), v,
                   ui_theme_color(UI_C_PANEL_SUNK),
                   s_rud.pressed == RUD_C_LENGTH, true, SV_FONT_LABEL);
}

/**
 * @brief The buttons: 1000us, CENTER and 2000us dimmed while the value is
 *        not live, and not drawn with AUTO's box shown; -10us and +10us
 *        the same, and only while rudder_steps_shown(); ZERO dimmed
 *        without a reading; ZERO, RESET MAX and AUTO, or MANUAL with the
 *        box, dimmed while AUTO's run runs.
 * @param c the canvas
 */
static void draw_buttons(gfx_canvas_t *c)
{
    static const char *const k_us[2] = { "1000us", "2000us" };
    const gfx_color_t fill = ui_theme_color(UI_C_PANEL_HI);
    /* What drives the servo is green while it takes a press; ZERO, which
     * takes the present angle as zero, RESET MAX and AUTO neutral. */
    const gfx_color_t go = ui_action_fill(UI_ACTION_AVAILABLE);
    const bool live = value_live();
    if (!rauto_viewed()) {
        ui_button_font(c, rudder_rect(RUD_C_1000), k_us[0], go, false,
                       live, SV_FONT_LABEL);
        ui_button_font(c, rudder_rect(RUD_C_CENTER), TR(SV_CENTER_BTN), go,
                       false, live, SV_FONT_LABEL);
        ui_button_font(c, rudder_rect(RUD_C_2000), k_us[1], go, false,
                       live, SV_FONT_LABEL);
    }
    if (rudder_steps_shown()) {
        ui_button_font(c, rudder_rect(RUD_C_MINUS), TR(RUD_STEP_MINUS), go,
                       s_rud.pressed == RUD_C_MINUS, live, SV_FONT_LABEL);
        ui_button_font(c, rudder_rect(RUD_C_PLUS), TR(RUD_STEP_PLUS), go,
                       s_rud.pressed == RUD_C_PLUS, live, SV_FONT_LABEL);
    }
    const bool idle = !svs_rauto_running();
    ui_button_font(c, rudder_rect(RUD_C_ZERO), TR(RUD_ZERO), fill,
                   s_rud.pressed == RUD_C_ZERO, enc_shown() && idle,
                   SV_FONT_LABEL);
    ui_button_font(c, rudder_rect(RUD_C_RESET), TR(RUD_RESET_MAX), fill,
                   s_rud.pressed == RUD_C_RESET, idle, SV_FONT_LABEL);
}

/**
 * @brief An angle as the side view draws it: held to ±90° and taken to
 *        the tenth of a degree the readout shows, so what flap_sig()
 *        hashes is what is drawn.
 * @param deg the angle, degrees
 * @return the angle drawn, degrees
 */
static float flap_tenths(float deg)
{
    return roundf(rudder_flap_clamp(deg) * 10.0f) / 10.0f;
}

/**
 * @brief What the side view shows: the deflection on show, the MAX of
 *        each side, and in AUTO's view AUTO's two targets, each in tenths
 *        of a degree held to ±90°.
 * @param v where it goes
 */
static void flap_view(rudder_flap_view_t *v)
{
    memset(v, 0, sizeof(*v));
    float d = 0.0f;
    v->live = rudder_defl(&d);
    v->defl_deg = v->live ? flap_tenths(d) : 0.0f;
    for (int k = 0; k < 2; ++k) {
        float m = 0.0f;
        v->have_max[k] = rudder_max(k, &m);
        v->max_deg[k] = v->have_max[k] ? flap_tenths(m) : 0.0f;
    }
    if (rauto_viewed() && rauto_targets(v->target_deg)) {
        v->targets = true;
        for (int k = 0; k < 2; ++k) {
            v->target_deg[k] = flap_tenths(v->target_deg[k]);
        }
    }
}

/**
 * @brief One number for what the controls show: a change repaints the
 *        card whole.  A change of language or theme is the router's,
 *        which repaints every screen (ui_router_invalidate()).
 * @return the number
 */
static uint32_t card_sig(void)
{
    const uint32_t v[] = { value_live() ? 1u : 0u, enc_shown() ? 1u : 0u,
                           (uint32_t)lroundf(len_now()), s_rud.pressed,
                           rauto_viewed() ? rauto_sig() : 0u,
                           rudder_steps_shown() ? 1u : 0u, lkr_sig() };
    return gfx_key_words(GFX_KEY_SEED, v, sizeof(v) / sizeof(v[0]));
}

/**
 * @brief One number for what the readout and the state lines show, the
 *        degrees in hundredths, the mm in tenths: a change repaints them
 *        alone.
 * @return the number
 */
static uint32_t read_sig(void)
{
    float defl = 0.0f;
    const bool have = rudder_defl(&defl);
    float m0 = 0.0f, m1 = 0.0f;
    const bool h0 = rudder_max(0, &m0), h1 = rudder_max(1, &m1);
    const float len = len_now();
    const uint32_t v[] = {
        have ? 1u : 0u,
        have ? (uint32_t)lroundf(defl * 100.0f) : 0u,
        have ? (uint32_t)lroundf(servo_rudder_mm(defl, len_now()) * 10.0f)
             : 0u,
        h0 ? (uint32_t)lroundf(m0 * 100.0f) + 1u : 0u,
        h1 ? (uint32_t)lroundf(m1 * 100.0f) + 1u : 0u,
        /* The MAX in mm too: two maxima a tenth of a degree alike can
         * stand a tenth of a mm apart at 500mm. */
        h0 ? (uint32_t)lroundf(servo_rudder_mm(m0, len) * 10.0f) : 0u,
        h1 ? (uint32_t)lroundf(servo_rudder_mm(m1, len) * 10.0f) : 0u,
        (uint32_t)rudder_source(),
        s_rud.geo.zeroed ? 1u : 0u,
        (uint32_t)svs_deg_to_us(s.commanded_deg),
        prog_holds() ? 1u : 0u,
        card_sig(),
    };
    return gfx_key_words(GFX_KEY_SEED, v, sizeof(v) / sizeof(v[0]));
}

/**
 * @brief One number for what the side view shows but the flap's angle, in
 *        the tenths of a degree flap_view() takes every angle to: a change
 *        repaints the view whole.
 * @param v the view
 * @return the number
 */
static uint32_t flap_sig(const rudder_flap_view_t *v)
{
    uint32_t w[6];
    w[0] = (v->live ? 1u : 0u) | (v->have_max[0] ? 2u : 0u)
           | (v->have_max[1] ? 4u : 0u) | (v->targets ? 8u : 0u);
    for (int k = 0; k < 2; ++k) {
        w[1 + k] = (uint32_t)lroundf(v->max_deg[k] * 10.0f);
        w[3 + k] = (uint32_t)lroundf(v->target_deg[k] * 10.0f);
    }
    w[5] = rauto_viewed() ? 1u : 0u;
    return gfx_key_words(GFX_KEY_SEED, w, sizeof(w) / sizeof(w[0]));
}

/**
 * @brief The flap's angle in a view, in tenths of a degree.
 * @param v the view
 * @return the angle; 0 for a dim flap
 */
static int16_t flap_dd(const rudder_flap_view_t *v)
{
    return (int16_t)lroundf(v->defl_deg * 10.0f);
}

/**
 * @brief The side view brought up to date in buffer @p b: whole when what
 *        it shows but the angle changed, else, for a new angle alone, only
 *        the boxes of the flap as drawn and as now.
 * @param c the canvas
 * @param b the buffer, 0 or 1
 */
static void flap_part(gfx_canvas_t *c, int b)
{
    rudder_flap_view_t v;
    flap_view(&v);
    const uint32_t sig = flap_sig(&v);
    const int16_t dd = flap_dd(&v);
    if (s_rud.drawn_flap[b] == sig && s_rud.drawn_dd[b] == dd) {
        return;
    }
    const gfx_rect_t area = rudder_flap_rect();
    const gfx_rect_t old = c->clip;
    bool on = gfx_clip_intersect(c, area);
    if (on && s_rud.drawn_flap[b] == sig) {
        const rudder_flap_t f = rudder_flap_layout(area);
        const gfx_rect_t was =
            rudder_flap_bounds(&f, (float)s_rud.drawn_dd[b] / 10.0f);
        const gfx_rect_t now = rudder_flap_bounds(&f, v.defl_deg);
        const int x0 = (was.x < now.x) ? was.x : now.x;
        const int y0 = (was.y < now.y) ? was.y : now.y;
        const int x1 = (was.x + was.w > now.x + now.w) ? was.x + was.w
                                                       : now.x + now.w;
        const int y1 = (was.y + was.h > now.y + now.h) ? was.y + was.h
                                                       : now.y + now.h;
        on = gfx_clip_intersect(c, gfx_rect_make(x0, y0, x1 - x0, y1 - y0));
    }
    if (on) {
        rudder_flap_draw(c, area, &v);
    }
    c->clip = old;
    s_rud.drawn_flap[b] = sig;
    s_rud.drawn_dd[b]   = dd;
}

void rudder_render(gfx_canvas_t *c, int buf)
{
    geo_follow_source();
    ui_card_clear(c, page_area(), ui_theme_color(UI_C_PANEL));
    draw_readout(c);
    draw_buttons(c);
    if (rauto_viewed()) {
        rauto_render(c);
    } else if (lkr_viewed()) {
        lkr_render(c);
    } else {
        draw_length(c);
        draw_state(c);
    }
    rudder_flap_view_t v;
    flap_view(&v);
    rudder_flap_draw(c, rudder_flap_rect(), &v);
    s_rud.drawn_card[buf & 1] = card_sig();
    s_rud.drawn_read[buf & 1] = read_sig();
    s_rud.drawn_flap[buf & 1] = flap_sig(&v);
    s_rud.drawn_dd[buf & 1]   = flap_dd(&v);
}

/**
 * @brief @p fn drawn into @p c clipped to @p r inside the clip in force,
 *        which the screen guide narrows to its live half.
 * @param c the canvas
 * @param r the clip
 * @param fn what draws
 */
static void clipped_to(gfx_canvas_t *c, gfx_rect_t r,
                       void (*fn)(gfx_canvas_t *))
{
    const gfx_rect_t old = c->clip;
    if (gfx_clip_intersect(c, r)) {
        fn(c);
    }
    c->clip = old;
}

void rudder_render_part(gfx_canvas_t *c, int buf)
{
    geo_follow_source();
    const int b = buf & 1;
    if (s_rud.drawn_card[b] != card_sig()) {
        const gfx_rect_t old = c->clip;
        if (gfx_clip_intersect(c, page_area())) {
            rudder_render(c, b);
        }
        c->clip = old;
        return;
    }
    const uint32_t sig = read_sig();
    if (s_rud.drawn_read[b] != sig) {
        clipped_to(c, rudder_readout_rect(), draw_readout);
        if (!rauto_viewed()) {
            clipped_to(c, lkr_viewed() ? lkr_lines_rect()
                                       : gfx_rect_union(rudder_state_rect(),
                                                        lkr_rect(1)),
                       draw_state);
        }
        s_rud.drawn_read[b] = sig;
    }
    flap_part(c, b);
}
