/**
 * @file
 * @brief MOTOR & ESC > BALANCE.  See motor_balance.h.
 *
 * Inside the pane, top down: the step line (20px) that names the next
 * action (mbal_guide.h), in the 10 x 20 face when it fits, else in 8 x 16;
 * the live line (16px), or once every run is taken the line under the
 * correction, with the trial mass at its right; the TAKE keys, a finger
 * tall, across the pane, each with its run's state inside under its
 * label; then 2 RUNS, 3 RUNS, 4 RUNS, CLEAR, the blade count with "-" and
 * "+", PROPELLER and EDF, a finger tall in the 8 x 16 face.  The key the
 * step line names is drawn in the OK colour.
 *
 * Three runs (BLADES 2 only): BARE, STRIP ON A, STRIP ON B; the step line
 * names the blade and the mass in g and in strips, and the line under it
 * the part of the unbalance across the blades that a blade mass does not
 * reach, or why there is no correction.
 *
 * SPDX-License-Identifier: MIT
 */

#include "motor_balance.h"
#include "motor_balance_test.h"

#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "balance_screen.h"
#include "mbal_guide.h"
#include "node_balance.h"
#include "settings.h"
#include "settings_nav.h"
#include "ui_layout.h"
#include "ui_screen.h"
#include "ui_shapes.h"
#include "ui_text.h"
#include "ui_theme.h"
#include "ui_widgets.h"
#include "wireless_pane.h"

/** @brief The faces: 10 x 20 for keys and lines, 8 x 16 for the states. */
#define MB_FONT  (&gfx_font_10x20)
#define MB_FINE  UI_FONT_FINE      /**< 8 x 16 */

/** @brief The rows, from the pane's top, px. @{ */
#define MB_STEP_Y  0                      /**< the step line, 20px */
#define MB_LIVE_Y  22                     /**< the live line, 16px */
#define MB_TAKE_Y  42                     /**< the TAKE keys */
#define MB_KEY_H   UI_TAP_MIN             /**< every key: 48px */
#define MB_LOW_Y   (MB_TAKE_Y + MB_KEY_H + 8)  /**< the lower keys: 98 */
#define MB_PANE_H  (MB_LOW_Y + MB_KEY_H)  /**< the pane's height: 146 */
/** @} */
/** @brief The columns, px. @{ */
#define MB_GAP     8                      /**< between two TAKE keys */
#define MB_LOW_W   60                     /**< 2 RUNS, 3 RUNS, 4 RUNS, CLEAR */
#define MB_LOW_GAP 6                      /**< between two of them */
#define MB_ROTOR_GAP 4                    /**< between PROPELLER and EDF */
#define MB_TRIAL_W 120                    /**< the trial mass, right */
/** @} */
_Static_assert(MB_KEY_H >= UI_TAP_MIN, "every key is a finger tall");
_Static_assert(MB_PANE_H <= 150, "the pane fits its 150px");

/** @brief A lower key's place: x from the pane's left and width, px. */
typedef struct {
    int16_t x; /**< from the pane's left */
    int16_t w; /**< width */
} mb_low_t;

/** @brief The lower row's keys after CLEAR, MBAL_KEY_BL_DN on. */
static const mb_low_t k_low[] = {
    { 264, 48 },   /* MBAL_KEY_BL_DN */
    { 316, 88 },   /* MBAL_KEY_BL_VAL: 12 BLÄTTER */
    { 408, 48 },   /* MBAL_KEY_BL_UP */
    { 462, 84 },   /* MBAL_KEY_PROP */
    { 550, 50 },   /* MBAL_KEY_EDF */
};
_Static_assert(sizeof k_low / sizeof k_low[0]
               == MBAL_KEY_BIND - MBAL_KEY_BL_DN, "one entry per key");

/*
 * The blade count's keypad: BALANCE's, over the body from y 64 to 4px
 * above the alert band, 1008 x 428px.
 */
#define MB_KP_Y  64                                       /**< its top */
#define MB_KP_H  (UI_ALERT_Y - UI_BAND_H - 4 - MB_KP_Y)  /**< 428px */

/** @brief The pane's state: what each frame buffer drew. */
static struct {
    uint32_t drawn[2];  /**< node_balance_rev() + keys last painted */
    uint32_t keys;      /**< the keys' own revision */
    bool     drawn_any[2]; /**< drawn holds a paint */
    bool     limit;     /**< the limit of the runs after the first holds */
    int      next;      /**< the key the step line names, -1 none */
    bool     value_down;   /**< a press came down on the blade count */
    uint8_t  value_id;     /**< its contact */
    ui_keypad_t kp;     /**< the blade count's keypad */
} s_mb = { .next = -1, .kp = { .pressed = -1 } }; /**< the pane's state */

void mbal_set_limit(bool on)
{
    if (s_mb.limit != on) {
        s_mb.limit = on;
        ++s_mb.keys;
    }
}

/**
 * @brief What kept run @p slot from the first run's rpm while the limit is
 *        in force.
 * @param ses The runs.  @param slot The run, -1 none.
 * @return mbg_rpm_t.
 */
static uint8_t rpm_why(const nb_session_t *ses, int slot)
{
    if (!s_mb.limit || slot < 1 || slot >= (int)NB_SLOTS) {
        return MBG_RPM_PLAIN;
    }
    const nb_cap_t *c = &ses->cap[slot];
    const nb_cap_t *base = &ses->cap[0];
    if (c->rpm > base->rpm) {
        return MBG_RPM_OVER;
    }
    return (unsigned)c->out + NB_OUT_MOVE < (unsigned)base->out
               ? MBG_RPM_SHORT : MBG_RPM_PACK;
}

void mbal_forget(void)
{
    s_mb.drawn_any[0] = false;
    s_mb.drawn_any[1] = false;
}

/**
 * @brief BALANCE NODE stands in the TAKE keys' row: no node on and bound,
 *        and the runs not all taken (an unbind keeps them and their
 *        correction).
 * @return True while BALANCE NODE is shown.
 */
static bool bind_shown(void)
{
    if (node_balance_live()->live != NB_LIVE_SIMULATED) {
        return false;
    }
    const nb_session_t *ses = node_balance_session();
    for (unsigned i = 0; i < nb_slots(ses->method); ++i) {
        if (ses->cap[i].state != NB_CAP_DONE) {
            return true;
        }
    }
    return false;
}

gfx_rect_t mbal_key_rect(int key, gfx_rect_t a)
{
    const nb_session_t *ses = node_balance_session();
    const int slots = (int)nb_slots(ses->method);
    gfx_rect_t r = { a.x, (int16_t)(a.y + MB_LOW_Y), MB_LOW_W, MB_KEY_H };
    if (key >= MBAL_KEY_TAKE0 && key <= MBAL_KEY_TAKE3) {
        const int i = key - MBAL_KEY_TAKE0;
        const int w = (a.w - (slots - 1) * MB_GAP) / slots;
        r.y = (int16_t)(a.y + MB_TAKE_Y);
        r.x = (int16_t)(a.x + i * (w + MB_GAP));
        r.w = (int16_t)(i < slots && !bind_shown() ? w : 0);
        return r;
    }
    if (key == MBAL_KEY_BIND) {
        r.y = (int16_t)(a.y + MB_TAKE_Y);
        r.w = (int16_t)(bind_shown() ? a.w : 0);
        return r;
    }
    if (key >= MBAL_KEY_BL_DN && key < MBAL_KEY_BIND) {
        r.x = (int16_t)(a.x + k_low[key - MBAL_KEY_BL_DN].x);
        r.w = k_low[key - MBAL_KEY_BL_DN].w;
        return r;
    }
    switch (key) {
    case MBAL_KEY_TWO:
        break;
    case MBAL_KEY_THREE:
        r.x = (int16_t)(a.x + MB_LOW_W + MB_LOW_GAP);
        break;
    case MBAL_KEY_FOUR:
        r.x = (int16_t)(a.x + 2 * (MB_LOW_W + MB_LOW_GAP));
        break;
    case MBAL_KEY_CLEAR:
        r.x = (int16_t)(a.x + 3 * (MB_LOW_W + MB_LOW_GAP));
        break;
    default:
        r.w = 0;
        break;
    }
    return r;
}

/**
 * @brief A mass in g as "%u.%02u" arguments, rounded to 0.01g.
 * @param g The mass.  @param whole Receives the grams.  @param cg The
 *        hundredths.
 */
static void grams(float g, unsigned *whole, unsigned *cg)
{
    const unsigned c = g > 0.0f ? (unsigned)(g * 100.0f + 0.5f) : 0u;
    *whole = c / 100u;
    *cg = c % 100u;
}

/** @brief A failed run's word, by nb_fail_t. */
static const ui_text_id_t k_fail[NB_FAIL_COUNT] = {
    [NB_FAIL_NONE]      = TX_MB_FAIL_RPM,
    [NB_FAIL_STALE]     = TX_MB_FAIL_STALE,
    [NB_FAIL_NO_REV]    = TX_MB_FAIL_NO_REV,
    [NB_FAIL_NO_PHASE]  = TX_MB_FAIL_NO_PHASE,
    [NB_FAIL_RPM]       = TX_MB_FAIL_RPM,
    [NB_FAIL_RPM_BASE]  = TX_MB_FAIL_RPM_BASE,
    [NB_FAIL_SENSOR]    = TX_MB_FAIL_SENSOR,
    [NB_FAIL_CLIPPED]   = TX_MB_FAIL_CLIPPED,
    [NB_FAIL_RPM_RANGE] = TX_MB_FAIL_RPM_RANGE,
    [NB_FAIL_INDEX]     = TX_MB_FAIL_INDEX,
    [NB_FAIL_RPM_NEEDED] = TX_MB_FAIL_RPM_NEEDED,
    [NB_FAIL_RESTART]   = TX_MB_FAIL_RESTART,
};

/**
 * @brief A run's state under its key.
 * @param c The capture.  @param two Whether the method is two runs.
 * @param out The text.  @param n Its size.
 */
static void cap_text(const nb_cap_t *c, bool two, char *out, size_t n)
{
    switch (c->state) {
    case NB_CAP_TAKING:
        snprintf(out, n, TR(MB_TAKING), (unsigned)c->n,
                 (unsigned)NB_CAP_REPORTS);
        break;
    case NB_CAP_DONE: {
        const float m = two ? c->vec.mag : c->mag;
        if (c->counts) {
            snprintf(out, n, "%u", (unsigned)(m + 0.5f));
        } else {
            snprintf(out, n, "%.2fg", (double)m);
        }
        if (two) {
            const size_t l = strlen(out);
            snprintf(out + l, n - l, " %d°", (int)(c->vec.deg + 0.5f) % 360);
        }
        break;
    }
    case NB_CAP_FAILED:
        snprintf(out, n, "%s",
                 ui_tr(c->fail < NB_FAIL_COUNT ? k_fail[c->fail]
                                               : TX_MB_FAIL_RPM));
        break;
    case NB_CAP_EMPTY:
    default:
        snprintf(out, n, "--");
        break;
    }
}

/**
 * @brief The runs' solution and its status for the step line.
 * @param ses The runs.  @param sol Receives two and four runs' solution.
 * @param three Receives three runs'.  @param status Receives its status.
 * @return Whether the runs have one.
 */
static bool solution(const nb_session_t *ses, vibe_solution_t *sol,
                     vibe_three_t *three, uint8_t *status)
{
    bool ok;
    if (ses->method == NB_THREE_RUNS) {
        ok = node_balance_result3(three, NULL);
        *status = ok ? (uint8_t)three->status : 0u;
    } else {
        ok = node_balance_result(sol, NULL);
        *status = ok ? (uint8_t)sol->status : 0u;
    }
    return ok;
}

/**
 * @brief The line under the correction: where its CSV row is, the
 *        solver's word, or with three runs the part across the blades.
 * @param ses The runs.  @param sol Two and four runs' solution.
 * @param three Three runs'.  @param out The text.  @param n Its size.
 */
static void result_hint(const nb_session_t *ses, const vibe_solution_t *sol,
                        const vibe_three_t *three, char *out, size_t n)
{
    if (ses->method == NB_THREE_RUNS) {
        switch (three->status) {
        case VIBE_THREE_OK: {
            unsigned sg, scg;
            grams(three->ratio_se, &sg, &scg);
            /* The part across in the runs' unit: mg, or ADC counts from a
             * node without its scale (RCNODE_BF_COUNTS).  The mass and
             * the ratio are in g and strips either way. */
            const bool counts = ses->cap[0].counts;
            const unsigned across = (unsigned)(three->a_perp
                                               * (counts ? 1.0f : 1000.0f)
                                               + 0.5f);
            snprintf(out, n, counts ? TR(MB_ST3_OK_COUNTS) : TR(MB_ST3_OK),
                     sg, scg, across);
            break;
        }
        case VIBE_THREE_BELOW_TARGET:
            snprintf(out, n, "%s", TR(MB_ST3_BELOW));
            break;
        case VIBE_THREE_WEAK:
            snprintf(out, n, "%s", TR(MB_ST3_WEAK));
            break;
        case VIBE_THREE_INCONSISTENT:
            snprintf(out, n, "%s", TR(MB_ST3_INCONSISTENT));
            break;
        case VIBE_THREE_BAD_INPUT:
        default:
            snprintf(out, n, "%s", TR(MB_ST_BAD));
            break;
        }
        return;
    }
    const nb_csv_t csv = node_balance_csv_state();
    switch (sol->status) {
    case VIBE_SOLVE_OK:
        snprintf(out, n, "%s", csv == NB_CSV_WRITTEN  ? TR(MB_SAVED)
                               : csv == NB_CSV_FAILED ? TR(MB_NOT_SAVED)
                                                      : TR(MB_SAVING));
        break;
    case VIBE_SOLVE_WEAK:
        snprintf(out, n, TR(MB_ST_WEAK),
                 (unsigned)(sol->effect * 100.0f + 0.5f),
                 csv == NB_CSV_WRITTEN  ? TR(MB_ROW_OK)
                 : csv == NB_CSV_FAILED ? TR(MB_ROW_FAIL)
                                        : TR(MB_ROW_WAIT));
        break;
    case VIBE_SOLVE_NO_EFFECT:
        snprintf(out, n, "%s", TR(MB_ST_NO_EFFECT));
        break;
    case VIBE_SOLVE_INCONSISTENT:
        snprintf(out, n, "%s", TR(MB_ST_INCONSISTENT));
        break;
    case VIBE_SOLVE_BAD_INPUT:
    default:
        snprintf(out, n, "%s", TR(MB_ST_BAD));
        break;
    }
}

/**
 * @brief The live line: the node's reading, or once every run is taken
 *        the line under the correction; the trial mass at the right.
 * @param c The canvas.  @param a The pane.  @param hint The line under
 *        the correction, NULL while the runs are not all taken.
 */
static void draw_live(gfx_canvas_t *c, gfx_rect_t a, const char *hint)
{
    const nb_reading_t *r = node_balance_live();
    char line[96];
    line[0] = '\0';
    if (hint != NULL) {
        snprintf(line, sizeof(line), "%s", hint);
    } else if (r->live != NB_LIVE_SIMULATED) {
        char mag[24], deg[16], rpm[16];
        (void)nb_fmt_mag(r, mag, sizeof(mag));
        (void)nb_fmt_deg(r, deg, sizeof(deg));
        (void)nb_fmt_rpm(r, rpm, sizeof(rpm));
        const nb_quality_t q = (nb_quality_t)r->word;
        if (q >= NB_Q_GOOD && q <= NB_Q_POOR) {
            snprintf(line, sizeof(line), "%s  %s  %s  %s %u%%", mag, deg,
                     rpm, nb_quality_text(q), (unsigned)r->quality);
        } else {
            snprintf(line, sizeof(line), "%s  %s  %s  %s", mag, deg, rpm,
                     nb_quality_text(q));
        }
    }
    gfx_text_in(c, (gfx_rect_t){ a.x, (int16_t)(a.y + MB_LIVE_Y),
                                 (int16_t)(a.w - MB_TRIAL_W), 16 },
                line, MB_FINE,
                hint == NULL && r->live == NB_LIVE_FRESH
                    ? ui_theme_color(UI_C_TEXT)
                    : ui_theme_color(UI_C_TEXT_DIM),
                1, GFX_ALIGN_LEFT);
    unsigned g, cg;
    grams(settings_get(SET_BAL_TRIAL), &g, &cg);
    snprintf(line, sizeof(line), TR(MB_TRIAL), g, cg);
    gfx_text_in(c, (gfx_rect_t){ (int16_t)(a.x + a.w - MB_TRIAL_W),
                                 (int16_t)(a.y + MB_LIVE_Y), MB_TRIAL_W,
                                 16 },
                line, MB_FINE, ui_theme_color(UI_C_TEXT_DIM), 1,
                GFX_ALIGN_RIGHT);
}

/**
 * @brief The step line's colour: the warning colour for what stops the
 *        balance, the accent for its end, the OK colour for a next step.
 * @param kind mbg_kind_t.
 * @return The colour.
 */
static gfx_color_t step_color(uint8_t kind)
{
    switch (kind) {
    case MBG_NO_NODE:
    case MBG_NO_REPORT:
    case MBG_NEED_INDEX:
    case MBG_RETRY:
    case MBG_REDO:
        return ui_theme_color(UI_C_WARN);
    case MBG_DONE:
    case MBG_NOTHING:
        return ui_theme_color(UI_C_ACCENT);
    default:
        return ui_theme_color(UI_C_OK);
    }
}

/**
 * @brief The step line, in 10 x 20 when it fits the pane, else 8 x 16;
 *        and the key it names into s_mb.next.
 * @param c The canvas.  @param a The pane.  @param ses The runs.
 * @param hint Receives the line under the correction, "" while there is
 *        none.  @param hn Its size.
 */
static void draw_step(gfx_canvas_t *c, gfx_rect_t a, const nb_session_t *ses,
                      char *hint, size_t hn)
{
    vibe_solution_t sol;
    vibe_three_t three;
    memset(&sol, 0, sizeof sol);
    memset(&three, 0, sizeof three);
    uint8_t status = 0u;
    const bool solved = solution(ses, &sol, &three, &status);
    const mbg_step_t st = mbg_derive(node_balance_live(), ses, solved,
                                     status);
    s_mb.next = st.key;
    hint[0] = '\0';
    if (solved && (st.kind == MBG_DONE || st.kind == MBG_NOTHING
                   || st.kind == MBG_REDO)) {
        result_hint(ses, &sol, &three, hint, hn);
    }
    const mbg_fmt_t f = {
        .method = ses->method,
        .rotor = balance_screen_rotor(),
        .blades = balance_screen_blades(),
        .trial_g = settings_get(SET_BAL_TRIAL),
        .taken = (st.slot >= 0 && st.slot < (int)NB_SLOTS)
                     ? ses->cap[st.slot].n : 0u,
        .limit = s_mb.limit,
        .rpm = rpm_why(ses, st.slot),
        .sol = solved ? &sol : NULL,
        .three = solved ? &three : NULL,
    };
    char line[128];
    (void)mbg_text(&st, &f, line, sizeof(line));
    const bool big = gfx_text_width(MB_FONT, line, 1) <= a.w;
    gfx_text_in(c, (gfx_rect_t){ a.x, (int16_t)(a.y + MB_STEP_Y), a.w, 20 },
                line, big ? MB_FONT : MB_FINE, step_color(st.kind), 1,
                GFX_ALIGN_LEFT);
}

/**
 * @brief A TAKE key: its label over its run's state, both inside it.
 * @param c The canvas.  @param k The key.  @param ses The runs.
 * @param i The run.  @param fresh A fresh report is there.
 */
static void draw_take(gfx_canvas_t *c, gfx_rect_t k, const nb_session_t *ses,
                      int i, bool fresh)
{
    const nb_cap_t *cap = &ses->cap[i];
    const bool taking = cap->state == NB_CAP_TAKING;
    const bool live = fresh && (ses->taking < 0 || taking);
    gfx_color_t fill = taking ? ui_theme_color(UI_C_ACCENT)
                              : ui_theme_color(UI_C_PANEL_HI);
    if (live && !taking && s_mb.next == MBAL_KEY_TAKE0 + i) {
        fill = ui_theme_color(UI_C_OK);
    }
    ui_button_font(c, k, NULL, fill, false, live, MB_FONT);
    const gfx_color_t ink = !live ? ui_theme_color(UI_C_TEXT_OFF)
                                  : ui_fill_ink(fill);
    char label[24];
    (void)mbg_slot_label(ses->method, i, label, sizeof(label));
    gfx_text_in(c, (gfx_rect_t){ k.x, (int16_t)(k.y + 4), k.w, 20 }, label,
                MB_FONT, ink, 1, GFX_ALIGN_CENTER);
    char st[32];
    cap_text(cap, ses->method == NB_TWO_RUNS, st, sizeof(st));
    gfx_text_in(c, (gfx_rect_t){ k.x, (int16_t)(k.y + 27), k.w, 16 }, st,
                MB_FINE,
                cap->state == NB_CAP_FAILED
                    && fill == ui_theme_color(UI_C_PANEL_HI)
                    ? ui_theme_color(UI_C_WARN) : ink,
                1, GFX_ALIGN_CENTER);
}

/**
 * @brief A key of the lower row, or BALANCE NODE, in the 8 x 16 face: the OK colour when the step line
 *        names it, else @p fill.
 * @param c The canvas.  @param a The pane.  @param key mbal_key_t.
 * @param label Its label.  @param fill Its colour.  @param live It takes
 *        a press.
 */
static void low_key(gfx_canvas_t *c, gfx_rect_t a, int key, const char *label,
                    gfx_color_t fill, bool live)
{
    if (live && s_mb.next == key) {
        fill = ui_theme_color(UI_C_OK);
    }
    ui_button_font(c, mbal_key_rect(key, a), label, fill, false, live,
                   MB_FINE);
}

/**
 * @brief A part of the method's or the rotor's choice; the one the step line
 *        names is a green key.
 * @param c The canvas.  @param a The pane.  @param key MBAL_KEY_*.
 * @param label Its label.  @param on It is the chosen one.
 * @param live It takes a press.
 */
static void low_seg(gfx_canvas_t *c, gfx_rect_t a, int key, const char *label,
                    bool on, bool live)
{
    if (live && s_mb.next == key) {
        low_key(c, a, key, label, ui_theme_color(UI_C_OK), live);
        return;
    }
    ui_seg(c, mbal_key_rect(key, a), label, on, ui_theme_color(UI_C_ACCENT),
           false, live, MB_FINE);
}

/**
 * @brief The method keys, CLEAR, the blade count and the rotor.
 * @param c The canvas.  @param a The pane.  @param ses The runs.
 */
static void draw_low(gfx_canvas_t *c, gfx_rect_t a, const nb_session_t *ses)
{
    const gfx_color_t hi = ui_theme_color(UI_C_PANEL_HI);
    const bool idle = ses->taking < 0;
    const int blades = balance_screen_blades();
    ui_seg_trough(c, mbal_key_rect(MBAL_KEY_TWO, a),
                  mbal_key_rect(MBAL_KEY_FOUR, a), idle);
    low_seg(c, a, MBAL_KEY_TWO, TR(MB_TWO), ses->method == NB_TWO_RUNS, idle);
    low_seg(c, a, MBAL_KEY_THREE, TR(MB_THREE), ses->method == NB_THREE_RUNS,
            idle && blades == 2);
    low_seg(c, a, MBAL_KEY_FOUR, TR(MB_FOUR), ses->method == NB_FOUR_RUNS,
            idle);
    low_key(c, a, MBAL_KEY_CLEAR, TR(MB_CLEAR), hi, true);
    low_key(c, a, MBAL_KEY_BL_DN, "-", hi, blades > BALANCE_BLADES_MIN);
    char count[24];
    snprintf(count, sizeof(count), TR(MB_BLADES), blades & 0xFF);
    low_key(c, a, MBAL_KEY_BL_VAL, count, ui_theme_color(UI_C_PANEL_SUNK),
            true);
    low_key(c, a, MBAL_KEY_BL_UP, "+", hi, blades < BALANCE_BLADES_MAX);
    const int rotor = balance_screen_rotor();
    ui_seg_trough(c, mbal_key_rect(MBAL_KEY_PROP, a),
                  mbal_key_rect(MBAL_KEY_EDF, a), true);
    low_seg(c, a, MBAL_KEY_PROP, "PROPELLER", rotor == ROTOR_PROP, true);
    low_seg(c, a, MBAL_KEY_EDF, "EDF", rotor == ROTOR_EDF, true);
}

void mbal_render(gfx_canvas_t *c, int buf, gfx_rect_t a, gfx_color_t fill,
                 bool safe)
{
    buf &= 1;
    /* SAFE in the top bit: an arm repaints BALANCE NODE greyed. */
    const uint32_t rev = ((node_balance_rev() + s_mb.keys) & 0x7FFFFFFFu)
                         | (safe ? 0x80000000u : 0u);
    if (s_mb.drawn_any[buf] && s_mb.drawn[buf] == rev) {
        return;
    }
    s_mb.drawn_any[buf] = true;
    s_mb.drawn[buf] = rev;
    gfx_fill_rect(c, a.x, a.y, a.w, a.h, fill);

    const nb_session_t *ses = node_balance_session();
    const bool fresh = node_balance_live()->live == NB_LIVE_FRESH;
    char hint[64];
    draw_step(c, a, ses, hint, sizeof(hint));
    draw_live(c, a, hint[0] != '\0' ? hint : NULL);
    if (bind_shown()) {
        low_key(c, a, MBAL_KEY_BIND, TR(BNODE_ENTRY),
                ui_theme_color(UI_C_PANEL_HI), safe);
    } else {
        for (int i = 0; i < (int)nb_slots(ses->method); ++i) {
            draw_take(c, mbal_key_rect(MBAL_KEY_TAKE0 + i, a), ses, i,
                      fresh);
        }
    }
    draw_low(c, a, ses);
}

int mbal_next_key(void)
{
    vibe_solution_t sol;
    vibe_three_t three;
    uint8_t status = 0u;
    const nb_session_t *ses = node_balance_session();
    const bool solved = solution(ses, &sol, &three, &status);
    return mbg_derive(node_balance_live(), ses, solved, status).key;
}

/**
 * @brief The blade count set from the pane.  The runs clear in
 *        node_balance_context(), which says so on the band.
 * @param blades The new count.
 */
static void set_blades(int blades)
{
    (void)balance_screen_set_blades(blades);
}

/**
 * @brief The release of a press on the blade count: a tap opens the
 *        keypad while SAFE, else the band says why.
 * @param evt The event.  @param a The pane.  @param safe The bench is SAFE.
 * @return true when the event was the count's.
 */
static bool value_release(const touch_event_t *evt, gfx_rect_t a, bool safe)
{
    if (!s_mb.value_down || evt->point.id != s_mb.value_id) {
        return false;
    }
    if (evt->type != TOUCH_EVENT_UP) {
        return true;
    }
    s_mb.value_down = false;
    if (!touch_event_is_tap_up(evt)
        || !gfx_rect_contains(mbal_key_rect(MBAL_KEY_BL_VAL, a),
                              evt->point.x, evt->point.y)) {
        return true;
    }
    if (!safe) {
        ui_router_set_alert(TR(MB_KP_ARMED));
        return true;
    }
    ui_keypad_open(&s_mb.kp,
                   (gfx_rect_t){ UI_MARGIN, MB_KP_Y,
                                 (int16_t)(UI_PANEL_W - 2 * UI_MARGIN),
                                 MB_KP_H },
                   TR(BAL_BLADES), "", (float)balance_screen_blades(),
                   (float)BALANCE_BLADES_MIN, (float)BALANCE_BLADES_MAX, 0);
    return true;
}

/**
 * @brief A press on a key of the pane.
 * @param key mbal_key_t.  @param ses The runs.  @param id The contact.
 * @param safe The bench is SAFE: BALANCE NODE leaves the screen.
 */
static void press(int key, nb_session_t *ses, uint8_t id, bool safe)
{
    const int blades = balance_screen_blades();
    if (key <= MBAL_KEY_TAKE3) {
        const bool fresh = node_balance_live()->live == NB_LIVE_FRESH;
        if (nb_take(ses, (uint8_t)key, fresh) == NB_TAKE_NO_DATA) {
            ui_router_set_alert(TR(MB_NO_DATA));
        }
    } else if (key == MBAL_KEY_CLEAR) {
        nb_clear(ses);
    } else if (key == MBAL_KEY_BIND) {
        if (!safe) {
            ui_router_set_alert(TR(MB_BIND_ARMED));
            return;
        }
        /* SETUP's home tag comes back here (ui_router_parent()). */
        ui_router_goto(SCREEN_SETUP);
        settings_screen_open_on(SET_CAT_WIRELESS, WL_ENTRY_BAL);
    } else if (key == MBAL_KEY_BL_DN) {
        set_blades(blades - 1);    /* clamped, as on BALANCE */
    } else if (key == MBAL_KEY_BL_UP) {
        set_blades(blades + 1);
    } else if (key == MBAL_KEY_BL_VAL) {
        s_mb.value_down = true;
        s_mb.value_id = id;
    } else if (key == MBAL_KEY_PROP || key == MBAL_KEY_EDF) {
        (void)balance_screen_set_rotor(key == MBAL_KEY_PROP ? ROTOR_PROP
                                                            : ROTOR_EDF);
    } else if (ses->taking < 0) {
        if (key == MBAL_KEY_THREE) {
            /* Three runs need the two blades 180 degrees apart. */
            if (blades == 2) {
                nb_set_method(ses, NB_THREE_RUNS);
            }
        } else {
            nb_set_method(ses, key == MBAL_KEY_TWO ? NB_TWO_RUNS
                                                   : NB_FOUR_RUNS);
        }
    }
}

bool mbal_event(const touch_event_t *evt, gfx_rect_t a, bool safe)
{
    if (evt == NULL) {
        return false;
    }
    if (evt->type != TOUCH_EVENT_DOWN) {
        if (value_release(evt, a, safe)) {
            ++s_mb.keys;
            return true;
        }
        return false;
    }
    nb_session_t *ses = node_balance_session();
    int key = -1;
    for (int k = 0; k < MBAL_KEY_COUNT; ++k) {
        gfx_rect_t r = mbal_key_rect(k, a);
        if (k >= MBAL_KEY_TWO && k <= MBAL_KEY_FOUR) {
            r = ui_seg_hit(r, MB_LOW_GAP);
        } else if (k == MBAL_KEY_PROP || k == MBAL_KEY_EDF) {
            r = ui_seg_hit(r, MB_ROTOR_GAP);
        }
        if (r.w > 0 && gfx_rect_contains(r, evt->point.x, evt->point.y)) {
            key = k;
            break;
        }
    }
    if (key < 0) {
        return false;
    }
    press(key, ses, evt->point.id, safe);
    ++s_mb.keys;
    return true;
}

bool mbal_kp_shown(void)
{
    return s_mb.kp.open;
}

void mbal_kp_event(const touch_event_t *evt)
{
    if (evt == NULL || !s_mb.kp.open) {
        return;
    }
    float v = 0.0f;
    if (ui_keypad_event(&s_mb.kp, evt, &v) == UI_KEYPAD_OK) {
        set_blades((int)lrintf(v));
        ++s_mb.keys;
    }
}

void mbal_kp_close(void)
{
    s_mb.value_down = false;
    if (s_mb.kp.open) {
        ui_keypad_close(&s_mb.kp);
    }
}

void mbal_kp_cancel(void)
{
    s_mb.value_down = false;
    if (s_mb.kp.open) {
        ui_keypad_cancel_press(&s_mb.kp);
    }
}

uint32_t mbal_kp_revision(void)
{
    return s_mb.kp.revision;
}

void mbal_kp_render(gfx_canvas_t *c)
{
    if (s_mb.kp.open) {
        ui_keypad_render(&s_mb.kp, c);
    }
}

const ui_keypad_t *mbal_keypad(void)
{
    return &s_mb.kp;
}
