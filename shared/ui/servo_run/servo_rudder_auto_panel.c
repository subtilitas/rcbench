/**
 * @file
 * @brief RUDDER AUTO's left card: TARGET 1000us and 2000us, MARGIN,
 *        TOLERANCE, the step, the last result and the report; and the
 *        footer's HOLD 2s: ARM + START.
 *
 * See servo_rudder_auto_panel_int.h for the layout.  The hold and STOP RUN go
 * through servo_run.h; the run behind them is servo_rudder_auto_run.c's.
 * The gate and the READY card's rows are servo_rudder_auto_ready.c's.
 *
 * SPDX-License-Identifier: MIT
 */

#include <math.h>
#include <stdio.h>
#include <string.h>

#include "gfx_key.h"
#include "settings.h"
#include "ui_text.h"
#include "ui_theme.h"
#include "ui_widgets.h"

/* Last: its layout macros have short names (W, H, PAD), which no header
 * included after it may meet. */
#include "servo_screen_core_int.h"
#include "servo_run_int.h"
#include "servo_screen_test.h"

/** @brief The box's column: RUDDER's, from x 18, 500px wide. */
#define RA_X      (PAD + 10)
#define RA_W      500                    /**< Its width, px. */
#define RA_HALF_W 245                    /**< A row's half, px. */
#define RA_GAP    10                     /**< Between two halves, px. */
#define RA_ROW1_Y (CARD_Y + 112)         /**< TARGET 1000us and 2000us. */
#define RA_ROW2_Y (CARD_Y + 172)         /**< MARGIN and TOLERANCE. */
#define RA_LINE_Y (CARD_Y + 292)         /**< The first line. */
#define RA_LINE_GAP 3                    /**< Between two lines, px. */
/** @brief The room the lines take, down to the card's edge: 135px. */
#define RA_LINES_H (CARD_FLOOR - 1 - RA_LINE_Y)
/** @brief The plot of what feeds the servo: on ZERO's row, right of ZERO
 *         and RESET MAX (2 x 160px and their gaps), to 10px inside the
 *         card's right edge: 260 x 48px, over the side view. */
#define RA_PLOT_X (RA_X + 2 * 160 + 2 * RA_GAP)
#define RA_PLOT_Y (RA_ROW2_Y + UI_TAP_MIN + 12) /**< ZERO's row. */
#define RA_PLOT_W (PAD + LCARD_W - 10 - RA_PLOT_X) /**< 260px. */

_Static_assert(2 * RA_HALF_W + RA_GAP == RA_W, "two halves fill the column");
_Static_assert(RA_LINES_H >= RA_LINES * 20 + (RA_LINES - 1) * RA_LINE_GAP,
               "six lines of one row each fit above the footer");
_Static_assert(RA_PLOT_Y + UI_TAP_MIN <= RA_LINE_Y - 4,
               "the plot ends above the side view and the lines");

/* ------------------------------------------------------------ the state */

/** @brief The box's state: what it shows and what a finger holds. */
typedef struct {
    bool      view;     /**< RUDDER shows the box       */
    ui_hold_t hold;     /**< START's 2s hold            */
    bool      down;     /**< START is held              */
    uint8_t   pressed;  /**< rauto_ctl_t a tap is on    */
    uint8_t   press_id; /**< that contact's track id    */
} rauto_box_t;

/** @brief The one instance. */
static rauto_box_t s_box;

void rauto_box_reset(void)
{
    memset(&s_box, 0, sizeof(s_box));
}

bool rauto_viewed(void)
{
    return s_box.view;
}

bool rauto_pressed(void)
{
    return s_box.pressed != RA_C_NONE;
}

bool rauto_hold_is_down(void)
{
    return s_box.down;
}

void rauto_hold_spend(void)
{
    ui_hold_spend(&s_box.hold);
    s_box.down = false;
}

void rauto_hold_step(float dt_s)
{
    if (s_box.down) {
        ++s.arm_rev;
        /* A row that turns red under the hold drops it: the hold fires
         * only on a bench that may start. */
        if (rauto_hold_blocked(NULL) != NULL && ui_hold_leave(&s_box.hold)) {
            s_box.down = false;
        } else if (ui_hold_tick(&s_box.hold, dt_s)) {
            s_box.down = false;      /* the press is spent, taken or not */
            (void)servo_run_start(&s_box.hold);
        }
    }
    if (ui_hold_flashing(&s_box.hold)) {
        ui_hold_flash_step(&s_box.hold, dt_s);
        ++s.arm_rev;                    /* the frames of the flash */
    }
}

void rauto_graph_press(const touch_event_t *evt)
{
    /* One press at a time among the box's controls. */
    if (s_box.pressed == RA_C_NONE) {
        s_box.pressed  = RA_C_GRAPH;
        s_box.press_id = evt->point.id;
        ++s.ctrl_rev;
    }
}

bool rauto_graph_rest(const touch_event_t *evt)
{
    if (evt == NULL || s_box.pressed != RA_C_GRAPH
        || evt->point.id != s_box.press_id) {
        return false;
    }
    if (evt->type == TOUCH_EVENT_UP) {
        s_box.pressed = RA_C_NONE;
        ++s.ctrl_rev;
    }
    return true;
}

bool rauto_shown(void)
{
    return s_box.view && rudder_shown();
}

void rauto_view(bool on)
{
    if (svs_rauto_running() || s_box.view == on) {
        return;
    }
    rauto_cancel();
    s_box.view = on;
    ++s.ctrl_rev;
}

/* ----------------------------------------------------------- the layout */

gfx_rect_t rauto_rect(rauto_ctl_t k)
{
    switch (k) {
    case RA_C_LO:
    case RA_C_HI:
        return (gfx_rect_t){
            (int16_t)(RA_X + ((k == RA_C_HI) ? RA_HALF_W + RA_GAP : 0)),
            RA_ROW1_Y, RA_HALF_W, UI_TAP_MIN };
    case RA_C_MARGIN:
    case RA_C_TOL:
        return (gfx_rect_t){
            (int16_t)(RA_X + ((k == RA_C_TOL) ? RA_HALF_W + RA_GAP : 0)),
            RA_ROW2_Y, RA_HALF_W, UI_TAP_MIN };
    case RA_C_START:
        return ui_footer_rect(UI_FOOTER_HOLD);
    default:
        return (gfx_rect_t){ 0, 0, 0, 0 };
    }
}

gfx_rect_t rauto_lines_rect(void)
{
    return (gfx_rect_t){ RA_X, (int16_t)(RA_LINE_Y - 2), RUD_SIDE_W,
                         (int16_t)(RA_LINES_H + 2) };
}

gfx_rect_t rauto_power_rect(void)
{
    return (gfx_rect_t){ (int16_t)RA_PLOT_X, (int16_t)RA_PLOT_Y,
                         (int16_t)RA_PLOT_W, UI_TAP_MIN };
}

bool servo_screen_rauto_running(void)
{
    return svs_rauto_running();
}

int servo_screen_rauto_phase(void)
{
    return (int)svs_rauto()->phase;
}

/* -------------------------------------------------------- the presses */

/**
 * @brief The setting a row's keypad sets.
 * @param k the row
 * @return the setting; SETTING_COUNT for START
 */
static setting_id_t row_setting(rauto_ctl_t k)
{
    switch (k) {
    case RA_C_LO:     return SET_RUDDER_DEFL_LO;
    case RA_C_HI:     return SET_RUDDER_DEFL_HI;
    case RA_C_MARGIN: return SET_RUDDER_MARGIN;
    case RA_C_TOL:    return SET_RUDDER_TOL;
    default:          return SETTING_COUNT;
    }
}

/** @brief Whether MARGIN takes no keypad: SERVO at a Hitec entry.
 *  @return true when MARGIN takes no keypad */
static bool margin_locked(void)
{
    return svs_family_of(SERVO_FN_RAUTO) != SERVO_RAUTO_FAM_KST;
}

/**
 * @brief A row's keypad over the left column, its OK taken by the
 *        settings' keypad rule (keypad_done()).
 * @param id the setting
 */
static void open_row(setting_id_t id)
{
    const setting_def_t *d = settings_def(id);
    ui_keypad_open(&s.kp, overlay_area(), ui_setting_label(id), d->unit,
                   settings_get(id), d->min, d->max, decimals_of(id));
    s.kp_target  = KT_SETTING;
    s.kp_setting = id;
}

bool rauto_down(const touch_event_t *evt)
{
    if (evt == NULL || !rauto_shown()) {
        return false;
    }
    for (int k = RA_C_LO; k < RA_C_COUNT; ++k) {
        if (!gfx_rect_contains(rauto_rect((rauto_ctl_t)k), evt->point.x,
                               evt->point.y)) {
            continue;
        }
        if (k == RA_C_START && servo_run_stop()) {
            /* STOP RUN and the sequence under way: at once, as every
             * control that stops a drive. */
            return true;
        }
        if (s_box.pressed != RA_C_NONE) {
            return true;
        }
        if (k != RA_C_START
            && (svs_rauto_running() || svs_seq_busy())) {
            return true;            /* the rows wait for the end */
        }
        s_box.pressed  = (uint8_t)k;
        s_box.press_id = evt->point.id;
        if (k == RA_C_START) {
            rauto_note_clear();
            if (rauto_hold_blocked(NULL) == NULL) {
                s_box.down = true;
                servo_run_press(&s_box.hold, TX_HOLD_HINT_RUDDER_AUTO, false);
            }
            ++s.arm_rev;
        }
        ++s.ctrl_rev;
        return true;
    }
    return false;
}

bool rauto_rest(const touch_event_t *evt)
{
    if (evt == NULL || s_box.pressed == RA_C_NONE
        || evt->point.id != s_box.press_id) {
        return false;
    }
    const rauto_ctl_t k = (rauto_ctl_t)s_box.pressed;
    const gfx_rect_t r = rauto_rect(k);
    const bool over = gfx_rect_contains(r, evt->point.x, evt->point.y);
    if (evt->type != TOUCH_EVENT_UP) {
        if (k == RA_C_START && s_box.down && !over
            && ui_hold_leave(&s_box.hold)) {
            s_box.down = false;
            ++s.ctrl_rev;
        }
        return true;
    }
    s_box.pressed = RA_C_NONE;
    ++s.ctrl_rev;
    if (k == RA_C_START) {
        if (s_box.down) {
            (void)ui_hold_end(&s_box.hold, evt, r);
        } else if (over && touch_event_is_tap_up(evt)
                   && !svs_rauto_running()) {
            /* A tap on the grey hold: the first row that refuses it, in
             * the band. */
            char why[128];
            if (ready_refusal(why, sizeof(why)) != NULL) {
                ui_action_refused(why);
            }
        }
        s_box.down = false;
        ++s.arm_rev;
        return true;
    }
    if (touch_event_is_tap_up(evt) && rauto_shown() && over
        && !svs_rauto_running() && !svs_seq_busy()) {
        if (k == RA_C_MARGIN && margin_locked()) {
            /* MARGIN lies in the pulse length: KST/CHASERVO only. */
            ui_action_refused(TR(RA_MARGIN_KST));
        } else {
            open_row(row_setting(k));
        }
    }
    return true;
}

void rauto_cancel(void)
{
    if (s_box.pressed != RA_C_NONE || s_box.down
        || s_box.hold.held_s > 0.0f) {
        s_box.pressed = RA_C_NONE;
        s_box.down    = false;
        ui_hold_reset(&s_box.hold);
        ++s.ctrl_rev;
        ++s.arm_rev;
    }
    ready_cancel();
    lk_cancel();
}

/* ------------------------------------------------------------ the texts */

/**
 * @brief The report's name as the box gives it.
 * @param b where it goes
 * @param n its size
 */
static void file_name(char *b, size_t n)
{
    char f[SERVO_NAME_SIZE + 4];
    const svs_run_file_t *r = svs_run_file(PEEK_RAUTO);
    if (r->off) {
        snprintf(b, n, "%s", TR(SV_USER_LOGS_OFF));
        return;
    }
    if (r->number > 0) {
        svs_report_name(f, sizeof(f), PEEK_RAUTO);
    } else {
        snprintf(f, sizeof(f), "%s",
                 (r->number < 0) ? TR(SV_NOT_RECORDED) : TR(SV_WRITING));
    }
    snprintf(b, n, TR(RA_FILE), f);
}

void rauto_why_text(char *b, size_t n)
{
    const servo_rauto_t *r = svs_rauto();
    if (r->why == SERVO_RAUTO_WHY_BINDS) {
        char deg[12];
        snprintf(b, n, TR(RA_BINDS_AT),
                 svs_angle_text(deg, sizeof(deg), r->bind_deg, false));
    } else if (r->why == SERVO_RAUTO_WHY_STOP) {
        snprintf(b, n, TR(RA_STOP_AT), (unsigned)r->stop_us);
    } else {
        snprintf(b, n, "%s", ui_servo_str(servo_rauto_why_str(r)));
    }
}

/**
 * @brief The servo a run programs: SERVO KST/CHASERVO, or SERVO HITEC with
 *        the Hitec programmer's series.
 * @param b where it goes
 * @param n its size
 * @param fam servo_rauto_family_t
 */
static void servo_name(char *b, size_t n, uint8_t fam)
{
    if (fam == SERVO_RAUTO_FAM_KST) {
        snprintf(b, n, TR(RA_SERVO), TR(SV_LIM_SERVO_KST));
    } else {
        snprintf(b, n, TR(RA_SERVO_HITEC),
                 ui_setting_option(SET_HITEC_SERIES,
                                   fam == SERVO_RAUTO_FAM_HITEC_D ? 1 : 0));
    }
}

/**
 * @brief How the values before the run come back: RESTORE, and the record by
 *        its name.
 * @param b where it goes
 * @param n its size
 * @param r the ended run
 */
static void restore_text(char *b, size_t n, const servo_rauto_t *r)
{
    snprintf(b, n, "%s: %s", TR(KP_RESTORE), r->servo.record);
}

/**
 * @brief The verify pass as the box gives it once taken: each measure from
 *        its goal, the center from the zero, "-" for one not taken.
 * @param b where it goes
 * @param n its size
 * @param r the run
 */
static void verify_line(char *b, size_t n, const servo_rauto_t *r)
{
    if (r->vn == 0u) {
        return;
    }
    char d[SERVO_RAUTO_VERIFY_N][12];
    for (unsigned k = 0; k < SERVO_RAUTO_VERIFY_N; ++k) {
        if (k >= r->vn) {
            snprintf(d[k], sizeof(d[k]), "-");
        } else {
            const float goal = k < 2u ? r->goal_deg[k] : 0.0f;
            const double e = (double)(r->vdeg[k] - goal);
            /* One that rounds to 0 reads +0.00, not -0.00. */
            snprintf(d[k], sizeof(d[k]), "%+.2f°",
                     fabs(e) < 0.005 ? 0.0 : e);
        }
    }
    snprintf(b, n, TR(RA_VERIFY), d[0], d[1], d[2]);
}

/**
 * @brief The limit search's two ends once the run searched: LOW END and
 *        HIGH END in us, FREE where the side reached the margin's end
 *        without a stop, "-" for a side not searched yet.
 * @param b where it goes
 * @param n its size
 * @param r the run
 */
static void ends_line(char *b, size_t n, const servo_rauto_t *r)
{
    if (!r->ends[0].done && !(servo_rauto_running(r)
                              && r->phase == SERVO_RAUTO_PH_SEARCH)) {
        return;
    }
    char e[2][12];
    for (unsigned k = 0; k < 2u; ++k) {
        const servo_rauto_end_t *p = &r->ends[k];
        if (!p->done) {
            snprintf(e[k], sizeof(e[k]), "-");
        } else if (p->bound) {
            snprintf(e[k], sizeof(e[k]), "%uus", (unsigned)p->end_us);
        } else {
            snprintf(e[k], sizeof(e[k]), "%s", TR(RDY_FREE));
        }
    }
    snprintf(b, n, TR(RA_ENDS), TR(LR_LOW_END), e[0], TR(LR_HIGH_END), e[1]);
}

/**
 * @brief Why no run is under way, as the first line gives it: the last
 *        sequence's failure, a start the run refused, or the first row
 *        that refuses the hold.
 * @return the text; NULL when the hold may begin
 */
static const char *idle_why(void)
{
    if (svs_gk_note(GRAPH_KEY_RAUTO) != NULL) {
        return svs_gk_note(GRAPH_KEY_RAUTO);
    }
    if (svs_seq_failure() != NULL) {
        return svs_seq_failure();
    }
    return (rauto_note() != NULL) ? rauto_note() : rauto_hold_blocked(NULL);
}

/**
 * @brief How far line @p i starts in: the bolt stands before the power line
 *        while the output is still on.
 * @param i the line, from 0
 * @return UI_BOLT_W for it, else 0, px
 */
static int line_in(int i)
{
    return i == RA_LINE_POWER && svs_run_powered(svs_rauto()->end_ms)
               ? UI_BOLT_W : 0;
}

const char *rauto_line(int i, char *buf, size_t n)
{
    if (buf == NULL || n == 0u) {
        return "";
    }
    buf[0] = '\0';
    const servo_rauto_t *r = svs_rauto();
    const bool running = servo_rauto_running(r);
    switch (i) {
    case 0: {
        if (running && r->phase == SERVO_RAUTO_PH_SEARCH) {
            /* The search's position, its step of both sides'. */
            snprintf(buf, n, TR(RA_SEARCH),
                     ui_servo_str(servo_rauto_phase_str(r->phase)),
                     (unsigned)r->cmd_us, (unsigned)r->s_steps,
                     (unsigned)r->s_plan);
            break;
        }
        if (running) {
            /* An approach, the verify pass and the return name the pulse
             * driven to, every other phase the side. */
            const bool cmd = r->phase == SERVO_RAUTO_PH_APPROACH
                             || r->phase == SERVO_RAUTO_PH_RETURN
                             || r->phase == SERVO_RAUTO_PH_VERIFY;
            snprintf(buf, n, TR(RA_STEP),
                     ui_servo_str(servo_rauto_phase_str(r->phase)),
                     cmd ? (unsigned)r->cmd_us
                         : (unsigned)servo_rauto_side_us(r, r->side),
                     (unsigned)r->writes[r->side],
                     (unsigned)SERVO_RAUTO_WRITES_MAX, r->sessions);
            break;
        }
        if (svs_seq_busy()) {
            (void)svs_seq_line(buf, n);
            break;
        }
        const char *why = idle_why();
        if (why != NULL) {
            snprintf(buf, n, "%s", why);
        } else {
            /* The pulse range the run leaves the servo with, its ends by
             * the linear map: target x (1 + margin); before the read
             * from the nominal NEUTRAL, 1500.0us. */
            const uint8_t m = rauto_margin_now();
            const float k = 1.0f + (float)m / 100.0f;
            uint16_t us[2];
            servo_rauto_pulse_range(m, 0u, us);
            snprintf(buf, n, TR(RA_GOALS), (unsigned)us[0], (unsigned)us[1],
                     (double)(settings_get(SET_RUDDER_DEFL_LO) * k),
                     (double)(settings_get(SET_RUDDER_DEFL_HI) * k));
        }
        break;
    }
    case 1:
        if (r->state != SERVO_RAUTO_DONE || running) {
            break;
        }
        if (r->verdict == SERVO_RAUTO_PASS) {
            /* The registers as the programming page shows them. */
            snprintf(buf, n, TR(RA_SET),
                     (unsigned)servo_rauto_reg_of(r, 0, r->servo.value[0]),
                     (unsigned)servo_rauto_reg_of(r, 0, r->cur[0]),
                     (unsigned)servo_rauto_reg_of(r, 1, r->servo.value[1]),
                     (unsigned)servo_rauto_reg_of(r, 1, r->cur[1]),
                     ui_servo_str(servo_rauto_unit(r)));
        } else {
            char why[64];
            rauto_why_text(why, sizeof(why));
            snprintf(buf, n, TR(RA_LAST),
                     ui_servo_str(r->verdict == SERVO_RAUTO_FAIL
                                      ? SERVO_STR_FAIL : SERVO_STR_ABORTED),
                     why);
        }
        break;
    case 2:
        if (r->state != SERVO_RAUTO_DONE || running) {
            /* The servo the run programs, or one started now would. */
            servo_name(buf, n, running ? r->cfg.family
                                       : svs_family_of(SERVO_FN_RAUTO));
        } else {
            char t[96];
            if (servo_rauto_restore(r)) {
                restore_text(t, sizeof(t), r);
            } else {
                file_name(t, sizeof(t));
            }
            if (r->return_cut) {
                snprintf(t + strlen(t), sizeof(t) - strlen(t), ", %s", TR(SV_LIM_CUT));
            }
            uint16_t prof[2];
            if (servo_rauto_widen(r, prof)) {
                /* The bench's range the run widened, after the file. */
                char w[48];
                snprintf(w, sizeof(w), TR(RA_WIDENED), (unsigned)prof[0],
                         (unsigned)prof[1]);
                snprintf(buf, n, "%s, %s", t, w);
            } else {
                snprintf(buf, n, "%s", t);
            }
        }
        break;
    case 3:
        ends_line(buf, n, r);
        break;
    case 4:
        verify_line(buf, n, r);
        break;
    case 5:
        if (r->state == SERVO_RAUTO_DONE && r->verdict == SERVO_RAUTO_PASS) {
            snprintf(buf, n, "%s", svs_run_power(r->end_ms, NULL));
        }
        break;
    default:
        break;
    }
    return buf;
}

/* ---------------------------------------------------------- the drawing */

/**
 * @brief A row's button: its text and whether it takes a tap now.
 * @param c the canvas
 * @param k the row
 */
static void draw_row(gfx_canvas_t *c, rauto_ctl_t k)
{
    char t[48];
    const float len = settings_get(SET_RUDDER_LEN_MM);
    switch (k) {
    case RA_C_LO:
    case RA_C_HI: {
        const float v = settings_get(row_setting(k));
        const unsigned us = (k == RA_C_LO) ? 1000u : 2000u;
        if (len >= SERVO_RUDDER_LEN_MIN_MM) {
            snprintf(t, sizeof(t), "%uus %.1f° %.1fmm", us, (double)v,
                     (double)servo_rudder_mm(v, len));
        } else {
            snprintf(t, sizeof(t), "%uus %.1f°", us, (double)v);
        }
        break;
    }
    case RA_C_MARGIN:
        /* 0% on a Hitec servo, drawn dimmed: no pulse registers. */
        snprintf(t, sizeof(t), TR(RA_MARGIN), (unsigned)rauto_margin_now());
        break;
    default:
        snprintf(t, sizeof(t), TR(RA_TOL),
                 (double)settings_get(SET_RUDDER_TOL));
        break;
    }
    ui_button_font(c, rauto_rect(k), t, ui_theme_color(UI_C_PANEL_SUNK),
                   s_box.pressed == (uint8_t)k,
                   !svs_rauto_running()
                       && !(k == RA_C_MARGIN && margin_locked()),
                   SV_FONT_LABEL);
}

void rauto_render(gfx_canvas_t *c)
{
    for (int k = RA_C_LO; k <= RA_C_TOL; ++k) {
        draw_row(c, (rauto_ctl_t)k);
    }
    svs_gk_draw(c, GRAPH_KEY_RAUTO, svs_gk_rect(GRAPH_KEY_RAUTO),
                s_box.pressed == RA_C_GRAPH);
    lk_key_draw(c);
    const bool running = svs_rauto_running();
    const gfx_rect_t lr = rauto_lines_rect();
    gfx_fill_rect(c, lr.x, lr.y, lr.w, lr.h, ui_theme_color(UI_C_PANEL));
    const servo_rauto_t *r = svs_rauto();
    char line[RA_LINES][96];
    const char *t[RA_LINES];
    for (int i = 0; i < RA_LINES; ++i) {
        t[i] = rauto_line(i, line[i], sizeof(line[i]));
    }
    int pitch = 16;
    const gfx_font_t *face = rauto_lines_face(t, &pitch);
    if (face == NULL) {
        /* Past the room: the 8 x 16 face, cut at the alert band. */
        face = &gfx_font_8x16;
    }
    const gfx_rect_t old = c->clip;
    if (gfx_clip_intersect(c, lr)) {
        int y = RA_LINE_Y;
        for (int i = 0; i < RA_LINES; ++i) {
            if (t[i][0] == '\0') {
                continue;
            }
            /* A refused START and RESTORE in the warning colour, the result
             * in its verdict's. */
            const bool warn =
                (i == 0 && !running && !svs_seq_busy() && idle_why() != NULL)
                || (i == 2 && servo_rauto_restore(r));
            gfx_color_t col = ui_theme_color(warn ? UI_C_WARN : UI_C_TEXT_DIM);
            if (i == 4) {
                /* Red at the first one outside, green once all three are
                 * within. */
                bool out = false;
                for (unsigned k = 0; k < r->vn; ++k) {
                    out = out || !r->vwithin[k];
                }
                col = out ? ui_theme_color(UI_C_DANGER)
                      : r->vn == SERVO_RAUTO_VERIFY_N ? ui_theme_color(UI_C_OK)
                                                      : col;
            }
            if (i == RA_LINE_POWER) {
                ui_color_id_t id = UI_C_TEXT;
                (void)svs_run_power(r->end_ms, &id);
                col = ui_theme_color(id);
            }
            if (i == 1) {
                col = r->verdict == SERVO_RAUTO_PASS ? ui_theme_color(UI_C_OK)
                      : r->verdict == SERVO_RAUTO_FAIL
                          ? ui_theme_color(UI_C_DANGER)
                          : ui_theme_color(UI_C_WARN);
            }
            const int in = line_in(i);
            if (in != 0) {
                ui_bolt(c, RA_X + 5, y + pitch / 2,
                        ui_theme_color(UI_C_DANGER));
            }
            y += pitch * ui_text_wrap(c, gfx_rect_make(RA_X + in, y,
                                                       RUD_SIDE_W - in, pitch),
                                      pitch, t[i], face, col)
                 + RA_LINE_GAP;
        }
    }
    c->clip = old;
    /* Right of ZERO and RESET MAX, what feeds the servo as every SERVO
     * plot shows it. */
    svs_power_view(c, rauto_power_rect());
}

void rauto_draw_hold(gfx_canvas_t *c)
{
    const bool running = svs_rauto_running();
    const bool seq = svs_seq_busy();
    char label[40];
    ui_action_t now = UI_ACTION_AVAILABLE;
    if (running) {
        snprintf(label, sizeof(label), "%s", TR(SV_LIM_STOP));
        now = UI_ACTION_ACTIVE;
    } else if (seq) {
        (void)svs_seq_label(label, sizeof(label));
        now = UI_ACTION_WAITING;
    } else {
        snprintf(label, sizeof(label), "%s", TR(RA_START));
    }
    /* The fade runs from green to the amber of the sequence the hold
     * starts. */
    ui_action_hold(c, rauto_rect(RA_C_START), label, now, UI_ACTION_WAITING,
                   &s_box.hold, s_box.pressed == RA_C_START,
                   running || seq || rauto_hold_blocked(NULL) == NULL,
                   SV_FONT_LABEL);
}

const gfx_font_t *rauto_lines_face(const char *const t[RA_LINES], int *pitch)
{
    /* The label face at its own height, else the 8 x 16 one. */
    static const struct {
        const gfx_font_t *f;
        int pitch;
    } k_face[2] = { { SV_FONT_LABEL, 20 }, { &gfx_font_8x16, 16 } };
    if (t == NULL) {
        return NULL;
    }
    for (int k = 0; k < 2; ++k) {
        const int p = k_face[k].pitch;
        int h = 0, n = 0;
        for (int i = 0; i < RA_LINES; ++i) {
            if (t[i] == NULL || t[i][0] == '\0') {
                continue;
            }
            h += (n++ > 0 ? RA_LINE_GAP : 0)
                 + p * ui_text_wrap(NULL, gfx_rect_make(0, 0,
                                                        RUD_SIDE_W - line_in(i),
                                                        p),
                                    p, t[i], k_face[k].f, 0);
        }
        if (h <= RA_LINES_H) {
            if (pitch != NULL) {
                *pitch = p;
            }
            return k_face[k].f;
        }
    }
    return NULL;
}

bool rauto_targets(float deg[2])
{
    if (deg == NULL) {
        return false;
    }
    const servo_rauto_t *r = svs_rauto();
    for (int k = 0; k < 2; ++k) {
        /* The side's direction as the last run measured it, else 1000us
         * on the negative side, as the commanded angle has it. */
        const int sg = r->sign[k] != 0 ? r->sign[k] : (k == 0 ? -1 : 1);
        deg[k] = (float)sg * settings_get(k == 0 ? SET_RUDDER_DEFL_LO
                                                 : SET_RUDDER_DEFL_HI);
    }
    return true;
}

uint32_t rauto_sig(void)
{
    const servo_rauto_t *r = svs_rauto();
    const svs_run_file_t *f = svs_run_file(PEEK_RAUTO);
    const uint32_t v[] = {
        s_box.view ? 1u : 0u, (uint32_t)r->state, (uint32_t)r->phase,
        (uint32_t)r->side, (uint32_t)r->cmd_us, (uint32_t)r->writes[0], (uint32_t)r->writes[1],
        (uint32_t)r->vstep, (uint32_t)r->vn, (uint32_t)r->s_steps,
        (uint32_t)r->ends[0].done + 2u * (uint32_t)r->ends[1].done,
        r->sessions, (uint32_t)r->verdict, (uint32_t)r->why,
        (uint32_t)(f->number + 2), f->off ? 1u : 0u, s_box.pressed,
        (servo_rauto_restore(r) ? 1u : 0u) | (srn_card_here() ? 2u : 0u),
        (uint32_t)(uintptr_t)rauto_hold_blocked(NULL),
        (uint32_t)(uintptr_t)rauto_note(),
        (uint32_t)(uintptr_t)svs_seq_failure(),
        (uint32_t)servo_seq_step_now(svs_seq()),
        (uint32_t)lroundf(settings_get(SET_RUDDER_DEFL_LO) * 10.0f),
        (uint32_t)lroundf(settings_get(SET_RUDDER_DEFL_HI) * 10.0f),
        (uint32_t)rauto_margin_now(),
        (uint32_t)svs_family_of(SERVO_FN_RAUTO),
        (uint32_t)s.min_us, (uint32_t)s.max_us,
        (uint32_t)lroundf(settings_get(SET_RUDDER_TOL) * 10.0f),
        svs_gk_sig(GRAPH_KEY_RAUTO), lk_sig(),
        r->state == SERVO_RAUTO_DONE
            ? (uint32_t)(uintptr_t)svs_run_power(r->end_ms, NULL) : 0u,
    };
    uint32_t h = GFX_KEY_SEED;
    h = gfx_key_words(h, v, sizeof(v) / sizeof(v[0]));
    return h;
}
