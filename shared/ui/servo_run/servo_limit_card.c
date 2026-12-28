/**
 * @file
 * @brief LIMIT RUN's left card and its footer hold: the mode and what the
 *        run drives and reads, LOW END and HIGH END, the state lines, the
 *        last result and its report; HOLD 2s: ARM + START, the step under
 *        way, or STOP RUN.
 *
 * The card, in the screen's coordinates, x 18 to 618:
 *
 *   - the mode line, y 16, and the output and meter line, y 40, 10 x 20;
 *   - LOW END and HIGH END, two cells of 295 x 96px from y 70: the end the
 *     search found first in us, FREE where the servo met no stop, the
 *     pulse under way while the run searches that end, "-" before;
 *   - the state lines from y 178, 24px apart, each wrapped across 600px:
 *     the step under way, the sequence's step or its failure, or why the
 *     hold is refused; the mode's warning; the last result, its values or
 *     its reason, RESTORE or the output, the report; the mode's note.
 *
 * The run itself is servo_limit_panel.c's, the READY card's rows
 * servo_limit_ready.c's.
 *
 * SPDX-License-Identifier: MIT
 */

#include <stdio.h>
#include <string.h>

#include "log_name.h"
#include "sensors_rows.h"
#include "servo_end_ask.h"
#include "servo_limrun.h"
#include "servo_screen.h"
#include "servo_screen_test.h"
#include "settings.h"
#include "ui_text.h"
#include "ui_theme.h"
#include "ui_widgets.h"

/* Last: its layout macros have short names (W, H, PAD), which no header
 * included after it may meet. */
#include "servo_screen_int.h"
#include "servo_run_int.h"

/** @brief The card's column, px. */
#define LC_X       (PAD + 10)
#define LC_W       (LCARD_W - 20)      /**< Its width: 600px. */
#define LC_MODE_Y  (CARD_Y + 8)        /**< The mode line. */
#define LC_OUT_Y   (CARD_Y + 32)       /**< The output and meter line. */
#define LC_END_Y   (CARD_Y + 62)       /**< LOW END and HIGH END. */
#define LC_END_W   295                 /**< A cell's width, px. */
#define LC_END_H   96                  /**< Its height, px. */
#define LC_END_GAP 10                  /**< Between the two, px. */
#define LC_LINE_Y  (LC_END_Y + LC_END_H + 12) /**< The first state line. */
#define LC_LINE_P  24                  /**< Their pitch, px. */
/** @brief The state lines the card holds at most. */
#define LC_LINES   8
/** @brief The plot of what feeds the servo: 4px under eight rows of
 *         state lines, down to 4px over the card's floor (58px). */
#define LC_PLOT_Y  (LC_LINE_Y + LC_LINES * LC_LINE_P + 4)

_Static_assert(2 * LC_END_W + LC_END_GAP <= LC_W,
               "the two cells fit the column");
_Static_assert(LC_PLOT_Y + 48 <= CARD_FLOOR - 4,
               "eight state lines and a 48px plot end above the footer");

/* --------------------------------------------------------------- texts */

/**
 * @brief The limit run's report, as the card names it: the file's name, USER
 *        LOGS off, not recorded, or being written.
 * @param b receives the text
 * @param n its size, bytes
 */
static void lim_file_name(char *b, size_t n)
{
    const svs_run_file_t *f = svs_run_file(PEEK_LIM);
    if (f->off) {
        snprintf(b, n, "%s", TR(SV_USER_LOGS_OFF));
    } else if (f->number > 0) {
        svs_report_name(b, n, PEEK_LIM);
    } else {
        snprintf(b, n, "%s", (f->number < 0) ? TR(SV_NOT_RECORDED)
                                              : TR(SV_WRITING));
    }
}

/**
 * @brief Whether the run under way, or one the hold fires now, programs
 *         the servo: as it started, else as chosen on a PROG PORT where
 *         the run can write once the hold's steps are done.
 * @return true when it writes limits into the servo
 */
static bool prog_now(void)
{
    return svs_lim_running()
               ? svs_lim()->cfg.program
               : (lim_reads() && lim_mode_prog()
                  && lim_write_why_held() == NULL);
}

/**
 * @brief Whether it sets SERVO PULSES: as it started, else as chosen for
 *         a KST or Chaservo servo on a PROG PORT where the run can
 *         write.
 * @return true when it writes SERVO PULSES into the servo
 */
static bool pulses_now(void)
{
    return svs_lim_running()
               ? svs_lim()->cfg.set_pulses
               : (lim_reads() && !lim_hitec_now() && lim_mode_pulses()
                  && lim_write_why_held() == NULL);
}

/**
 * @brief The mode line: SEARCH ONLY or SEARCH + PROGRAM, with SERVO PULSES
 *        or the Hitec series on a PROG PORT.
 * @param b where it goes
 * @param n its size
 */
static void mode_line(char *b, size_t n)
{
    const bool running = svs_lim_running();
    const char *mode = prog_now() ? TR(SV_LIM_PROGRAM) : TR(SV_LIM_SEARCH);
    const uint8_t fam = lim_family_now();
    const bool reads = running ? svs_lim()->cfg.read : lim_reads();
    if (reads && fam != SERVO_LIMRUN_FAM_KST) {
        snprintf(b, n, TR(SV_SUM_LIM_HITEC), mode,
                 ui_setting_option(SET_HITEC_SERIES,
                                   fam == SERVO_LIMRUN_FAM_HITEC_D ? 1 : 0));
    } else if (reads) {
        snprintf(b, n, TR(SV_SUM_LIM), mode,
                 pulses_now() ? TR(SV_LIM_PULSES_STD)
                              : TR(SV_LIM_PULSES_KEEP));
    } else {
        snprintf(b, n, "%s", mode);
    }
}

/**
 * @brief What the mode does, the card's last line while no run is under
 *        way.
 * @return the note
 */
static const char *mode_note(void)
{
    if (prog_now()) {
        return lim_hitec_now() ? TR(SV_LIM_PROG_NOTE_HITEC)
                               : TR(SV_LIM_PROG_NOTE);
    }
    return pulses_now() ? TR(SV_LIM_PULSES_NOTE) : TR(SV_LIM_SEARCH_NOTE);
}

/**
 * @brief Why no run is under way, as the first state line gives it: the
 *        last sequence's failure, a start the gate refused, or the first
 *        row that refuses the hold.
 * @return the text; NULL when the hold may begin
 */
static const char *idle_why(void)
{
    if (svs_gk_note(GRAPH_KEY_LIMIT) != NULL) {
        return svs_gk_note(GRAPH_KEY_LIMIT);
    }
    if (svs_seq_failure() != NULL) {
        return svs_seq_failure();
    }
    return (lim_note() != NULL) ? lim_note() : lim_hold_blocked(NULL);
}

/* ---------------------------------------------------------------- lines */

/** @brief The state lines, each its text and colour. */
typedef struct {
    char        t[LC_LINES][96]; /**< the texts                   */
    ui_color_id_t col[LC_LINES]; /**< their colours               */
    int         n;              /**< how many                    */
    int         file;           /**< the report's line, -1 none  */
    int         on;             /**< the line that says the output is on: the
                                     bolt before it; -1 none      */
} lc_lines_t;

/** @brief The lines last built, 8 of 96 bytes, off the screen task's stack.
 *  The card is drawn and read on that task alone. */
static lc_lines_t s_lines;

/**
 * @brief One line more, where there is room.
 * @param L the lines
 * @param col its colour
 * @param t its text; nothing for NULL or ""
 */
static void add(lc_lines_t *L, ui_color_id_t col, const char *t)
{
    if (t == NULL || t[0] == '\0' || L->n >= LC_LINES) {
        return;
    }
    snprintf(L->t[L->n], sizeof(L->t[0]), "%s", t);
    L->col[L->n] = col;
    ++L->n;
}

/**
 * @brief A line for a run whose angle source did not answer at its start.
 * @param L the lines
 */
static void no_angles_line(lc_lines_t *L)
{
    const servo_limrun_cfg_t *g = &svs_lim()->cfg;
    if (g->enc_silent) {
        char b[96];
        snprintf(b, sizeof(b), TR(SV_RUN_NO_ANGLES),
                 g->source[0] != '\0' ? g->source : "AS5600");
        add(L, UI_C_WARN, b);
    }
}

/**
 * @brief The run under way: its title and its phase, with the end and the
 *        pulse while it searches, probes or checks.
 * @param L the lines
 */
static void running_lines(lc_lines_t *L)
{
    const servo_limrun_t *r = svs_lim();
    char b[96];
    if (r->cfg.program) {
        snprintf(b, sizeof(b), TR(SV_LIM_TITLE_PROG), r->writes,
                 (unsigned)SERVO_LIMRUN_WRITES_MAX);
    } else {
        snprintf(b, sizeof(b), "%s", TR(SV_LIM_TITLE));
    }
    add(L, UI_C_ACCENT, b);
    const char *ph = ui_servo_str(servo_limrun_phase_str(r->phase));
    if (r->phase == SERVO_LIMRUN_PH_SEARCH || r->phase == SERVO_LIMRUN_PH_PROBE
        || r->phase == SERVO_LIMRUN_PH_CHECK) {
        snprintf(b, sizeof(b), TR(SV_LIM_AT), ph,
                 r->side == SERVO_LIMRUN_LO ? TR(SV_LIM_LOW)
                                            : TR(SV_LIM_HIGH),
                 (unsigned)r->cmd_us);
    } else if (lim_node_asks()) {
        snprintf(b, sizeof(b), "%s", TR(SNT_ST_CARD));
    } else if (r->read_once) {
        snprintf(b, sizeof(b), TR(SV_LIM_VALUES), ph,
                 (unsigned)r->cur[SERVO_LIMRUN_LEFT],
                 (unsigned)r->cur[SERVO_LIMRUN_RIGHT]);
    } else {
        snprintf(b, sizeof(b), "%s", ph);
    }
    add(L, UI_C_TEXT, b);
    no_angles_line(L);
}

/**
 * @brief The ends at the center: the current there, the free one, and what
 *        to check.  A stop is one cause, a load on that side another.
 * @param L the lines
 * @return whether there is one
 */
static bool center_lines(lc_lines_t *L)
{
    const servo_limrun_t *r = svs_lim();
    bool any = false;
    for (unsigned k = 0; k < 2u; ++k) {
        const servo_limrun_side_t *e = &r->first[k];
        if (!e->done || !e->bound || e->limit_us != r->ctr_us) {
            continue;
        }
        const unsigned at = (unsigned)(e->knee_a * 100.0f + 0.5f);
        const unsigned fr = (unsigned)(e->baseline_a * 100.0f + 0.5f);
        char b[96];
        snprintf(b, sizeof(b), TR(SV_LIM_CENTER),
                 k == SERVO_LIMRUN_LO ? TR(LR_LOW_END) : TR(LR_HIGH_END),
                 at / 100u, at % 100u, (unsigned)e->bind_us, fr / 100u,
                 fr % 100u);
        add(L, UI_C_TEXT, b);
        any = true;
    }
    if (any) {
        add(L, UI_C_WARN, TR(SV_LIM_CENTER_CHECK));
    }
    return any;
}

/**
 * @brief The ends that were asked about and stay as they were, first on the
 *        card: the person's word, or that none came, and not a fault of the
 *        servo's.
 * @param L the lines
 * @return whether there is one
 */
static bool near_lines(lc_lines_t *L)
{
    const servo_limrun_t *r = svs_lim();
    bool any = false;
    for (unsigned k = 0; k < 2u; ++k) {
        const uint8_t as = r->end[k].asked;
        const char *side = k == SERVO_LIMRUN_LO ? TR(LR_LOW_END)
                                                : TR(LR_HIGH_END);
        char b[96];
        if (r->no_side && r->need[k]
            && as != (uint8_t)SERVO_LIMRUN_END_REFUSED) {
            snprintf(b, sizeof(b), TR(SV_LIM_NO_SIDE), side);
            add(L, UI_C_ACCENT, b);
            continue;
        }
        if (as != (uint8_t)SERVO_LIMRUN_END_REFUSED
            && as != (uint8_t)SERVO_LIMRUN_END_WAITS) {
            continue;
        }
        snprintf(b, sizeof(b),
                 as == (uint8_t)SERVO_LIMRUN_END_REFUSED ? TR(SV_LIM_LEFT_AS)
                                                         : TR(SV_LIM_NO_WORD),
                 side, (unsigned)r->end[k].pct);
        add(L, UI_C_ACCENT, b);
        any = true;
    }
    return any;
}

/**
 * @brief After a run that programs and ended early: what LEFT and RIGHT hold
 *        against before, the pulses changed, and RESTORE before a new run
 *        where there is something to restore.
 * @param L the lines
 * @return whether RESTORE is among them
 */
static bool held_lines(lc_lines_t *L)
{
    const servo_limrun_t *r = svs_lim();
    uint16_t was[2], now[2];
    char b[96];
    if (!servo_limrun_last(r, was, now)) {
        return false;
    }
    if (was[0] == now[0] && was[1] == now[1]) {
        snprintf(b, sizeof(b), TR(SV_LIM_SAME), (unsigned)now[0],
                 (unsigned)now[1]);
        add(L, UI_C_TEXT, b);
    }
    if (!servo_limrun_held(r, was)) {
        return false;
    }
    servo_run_held_t h = { .on = true, .family = r->cfg.family,
                           .was = { was[0], was[1] },
                           .now = { now[0], now[1] } };
    svs_held_pulses(&h, r->pulses_landed, r->servo.pulse_dus, r->pulse_now);
    snprintf(h.record, sizeof(h.record), "%s", r->servo.record);
    for (int i = SERVO_RUN_HELD_VALUES; i < SERVO_RUN_HELD_RESTORE; ++i) {
        if (servo_run_held_text(&h, (servo_run_held_line_t)i, b, sizeof(b))) {
            add(L, UI_C_TEXT, b);
        }
    }
    (void)servo_run_held_text(&h, SERVO_RUN_HELD_RESTORE, b, sizeof(b));
    add(L, UI_C_WARN, b);
    return true;
}

/**
 * @brief The pulse the end cell under way shows: the position searched.  A
 *        check beside the center drives to the other side meanwhile, which
 *        the state line under the cells names.
 * @param r the run, its search under way
 * @return the pulse, us
 */
static unsigned searched_us(const servo_limrun_t *r)
{
    return r->lf.check != SERVO_LIMIT_CHECK_NONE ? r->lf.suspect_us
                                                 : r->cmd_us;
}

/**
 * @brief The last run's result: its verdict, its values or its reason,
 *        RESTORE, its pulses against the bench's or its output, and its
 *        report, then a run without angles.
 * @param L the lines
 * @param chosen near_lines() stand above
 */
static void result_lines(lc_lines_t *L, bool chosen)
{
    const servo_limrun_t *r = svs_lim();
    const servo_limrun_verdict_t v = r->verdict;
    char b[96];
    snprintf(b, sizeof(b), TR(SV_LIM_VERDICT),
             ui_servo_str(servo_limrun_verdict_str(v)));
    add(L, (v == SERVO_LIMRUN_PASS || v == SERVO_LIMRUN_FREE) ? UI_C_OK
           : (v == SERVO_LIMRUN_FAIL)
               ? (r->why == SERVO_LIMRUN_WHY_NEAR ? UI_C_WARN : UI_C_DANGER)
           : (v == SERVO_LIMRUN_ABORTED)                      ? UI_C_WARN
                                                              : UI_C_ACCENT,
        b);
    if (v != SERVO_LIMRUN_FAIL && v != SERVO_LIMRUN_ABORTED) {
        ui_color_id_t col = UI_C_TEXT;
        const char *p = svs_run_power(r->end_ms, &col);
        L->on = (svs_run_powered(r->end_ms) && L->n < LC_LINES) ? L->n : -1;
        add(L, col, p);
    }
    if (r->unread && r->why != SERVO_LIMRUN_WHY_NOT_SEEN) {
        snprintf(b, sizeof(b), TR(SV_LIM_UNREAD), (unsigned)r->cfg.min_us,
                 (unsigned)r->cfg.max_us);
        add(L, UI_C_TEXT, b);
    }
    uint16_t lo = 0u, hi = 0u;
    const bool near = r->why == SERVO_LIMRUN_WHY_NEAR;
    const bool held = held_lines(L);
    if (near || (chosen && r->test_why == SERVO_TEST_AB_NO_ANSWER)) {
        if (L->n < LC_LINES - 1) {      /* the reason is said */
            add(L, UI_C_TEXT, TR(SV_LIM_NEAR_CHECK));
        }
    } else if (v == SERVO_LIMRUN_FAIL || v == SERVO_LIMRUN_ABORTED) {
        add(L, UI_C_TEXT, ui_servo_str(servo_limrun_why_str(r)));
    } else if (v == SERVO_LIMRUN_PASS && servo_limrun_original(r, &lo, &hi)) {
        snprintf(b, sizeof(b), TR(SV_LIM_SET), (unsigned)lo,
                 (unsigned)r->cur[SERVO_LIMRUN_LEFT], (unsigned)hi,
                 (unsigned)r->cur[SERVO_LIMRUN_RIGHT]);
        add(L, UI_C_TEXT, b);
    }
    if (r->return_cut) {
        add(L, UI_C_WARN, TR(SV_LIM_CUT));
    }
    const bool center = center_lines(L);
    if (held) {
        /* Said first, above. */
    } else if (servo_limrun_restore(r)) {
        /* The values last written stay in the servo; RESTORE on the
         * programmer's page puts back the ones before the run. */
        snprintf(b, sizeof(b), TR(SV_LIM_RECORD), r->servo.record);
        add(L, UI_C_TEXT, b);
        snprintf(b, sizeof(b), TR(SV_LIM_RESTORE),
                 r->cfg.family == SERVO_LIMRUN_FAM_KST ? TR(SVH_KST)
                                                       : TR(SVH_HITEC));
        add(L, UI_C_WARN, b);
    } else if (r->why == SERVO_LIMRUN_WHY_RANGE) {
        /* The servo's pulses and the bench's range, side by side. */
        snprintf(b, sizeof(b), TR(SV_LIM_RANGE),
                 (unsigned)(r->pulse_now[SERVO_LIMRUN_P_LOWER] / 10u),
                 (unsigned)((r->pulse_now[SERVO_LIMRUN_P_UPPER] + 9u) / 10u),
                 (unsigned)r->cfg.min_us, (unsigned)r->cfg.max_us);
        add(L, UI_C_TEXT_DIM, b);
    } else if (!center && !near) {
        /* The output the ends were found on, as the run read it at its
         * start: not the target now, which may have changed since.  Worded
         * now, so that it follows a change of language as the other lines
         * do. */
        if (lim_out()->node != 0u) {
            nr_port_line(lim_out()->node, b, sizeof(b));
        } else {
            (void)servo_target_line(b, sizeof(b), lim_out()->target,
                                    lim_out()->gpio, lim_out()->pwm,
                                    lim_out()->pins, lim_out()->proto,
                                    lim_out()->known);
        }
        add(L, UI_C_TEXT_DIM, b);
    }
    lim_file_name(b, sizeof(b));
    L->file = (L->n < LC_LINES) ? L->n : -1;
    add(L, UI_C_TEXT_DIM, b);
    no_angles_line(L);
}

/**
 * @brief Every state line the card shows now, in order.
 * @param L receives them
 */
static void lines_now(lc_lines_t *L)
{
    memset(L, 0, sizeof(*L));
    L->file = -1;
    L->on = -1;
    const bool running = svs_lim_running();
    char b[96];
    if (running) {
        running_lines(L);
        return;
    }
    const bool done = svs_lim()->state == SERVO_LIMRUN_DONE;
    const bool chosen = done && near_lines(L);
    if (svs_seq_busy()) {
        add(L, UI_C_ACCENT, svs_seq_line(b, sizeof(b)));
    } else {
        add(L, UI_C_WARN, idle_why());
    }
    /* SEARCH+PROG or SERVO PULSES chosen and not offered: why, in the
     * warning colour. */
    if ((lim_mode_prog() || (lim_mode_pulses() && !lim_hitec_now()))
        && lim_reads()) {
        add(L, UI_C_WARN, lim_write_note());
    }
    if (done) {
        result_lines(L, chosen);
    }
    add(L, UI_C_TEXT_FAINT, mode_note());
}

/* ------------------------------------------------------------- the ends */

/**
 * @brief End cell @p k's place.
 * @param k SERVO_LIMRUN_LO or SERVO_LIMRUN_HI
 * @return its rectangle
 */
static gfx_rect_t end_rect(int k)
{
    return (gfx_rect_t){ (int16_t)(LC_X + k * (LC_END_W + LC_END_GAP)),
                         (int16_t)LC_END_Y, LC_END_W, LC_END_H };
}

gfx_rect_t lim_ends_rect(void)
{
    const gfx_rect_t a = end_rect(0);
    return (gfx_rect_t){ a.x, a.y, 2 * LC_END_W + LC_END_GAP, LC_END_H };
}

gfx_rect_t lim_lines_rect(void)
{
    return (gfx_rect_t){ LC_X, (int16_t)(LC_LINE_Y - 2), LC_W,
                         (int16_t)(LC_LINES * LC_LINE_P + 2) };
}

gfx_rect_t lim_power_rect(void)
{
    return (gfx_rect_t){ LC_X, (int16_t)LC_PLOT_Y, LC_W,
                         (int16_t)(CARD_FLOOR - 4 - LC_PLOT_Y) };
}

/**
 * @brief End cell @p k: its name, and the end in us, FREE, the pulse
 *        under way, or "-".
 * @param c the canvas
 * @param k SERVO_LIMRUN_LO or SERVO_LIMRUN_HI
 */
static void draw_end(gfx_canvas_t *c, int k)
{
    const gfx_rect_t a = end_rect(k);
    const servo_limrun_t *r = svs_lim();
    const bool running = servo_limrun_running(r);
    ui_well_edge(c, a, ui_theme_color(UI_C_PANEL_SUNK),
                 ui_theme_color(UI_C_EDGE));
    gfx_text(c, a.x + 12, a.y + 10,
             (k == SERVO_LIMRUN_LO) ? TR(LR_LOW_END) : TR(LR_HIGH_END),
             SV_FONT_LABEL, ui_theme_color(UI_C_TEXT_DIM), 1);
    /* The end the search found first: the check after a write finds the
     * servo short of it, FREE, which the verdict says. */
    const servo_limrun_side_t *e = &r->first[k];
    const bool shown = r->state != SERVO_LIMRUN_IDLE;
    const bool under_way =
        running && !e->done && r->side == (uint8_t)k
        && (r->phase == SERVO_LIMRUN_PH_SEARCH
            || r->phase == SERVO_LIMRUN_PH_PROBE
            || r->phase == SERVO_LIMRUN_PH_CHECK);
    const int vy = a.y + 40;
    if (shown && (under_way || (e->done && e->bound))) {
        char num[8];
        snprintf(num, sizeof(num), "%u",
                 under_way ? searched_us(r) : (unsigned)e->limit_us);
        const gfx_color_t col = ui_theme_color(under_way ? UI_C_TEXT_DIM
                                                         : UI_C_TEXT);
        gfx_text(c, a.x + 12, vy, num, &gfx_font_num_32x44, col, 1);
        const int w = gfx_text_width(&gfx_font_num_32x44, num, 1);
        gfx_text(c, a.x + 12 + w + 4, vy + 22, "us", SV_FONT_LABEL,
                 ui_theme_color(UI_C_TEXT_DIM), 1);
    } else if (shown && e->done) {
        gfx_text(c, a.x + 12, vy + 4, ui_servo_str(SERVO_STR_L_FREE),
                 &gfx_font_20x36, ui_theme_color(UI_C_OK), 1);
    } else {
        gfx_text(c, a.x + 12, vy + 4, "-", &gfx_font_20x36,
                 ui_theme_color(UI_C_TEXT_FAINT), 1);
    }
}

/* ------------------------------------------------------------ drawing */

/**
 * @brief The width line @p i wraps in: the column, less GRAPH and 10px
 *        beside the report's line, less the bolt before the output's.
 * @param L   the lines
 * @param i   the line
 * @param key GRAPH's place, empty for none
 * @return the width, px
 */
static int line_w(const lc_lines_t *L, int i, gfx_rect_t key)
{
    return (i == L->file && key.w > 0) ? LC_W - GRAPH_KEY_W - 10
           : i == L->on                ? LC_W - UI_BOLT_W : LC_W;
}

/**
 * @brief Where each line goes, and GRAPH: the report's line takes a band of
 *        two pitches with its text centered in it and GRAPH flush right,
 *        40px tall, 4px inside the band; every line after it moves down a
 *        pitch.  A key that would end past the lines' room is left out.
 * @param L    the lines
 * @param y_of takes each line's top, px
 * @param key  takes GRAPH's place; empty for none
 * @return the top of a line after the last, px
 */
static int lines_place(const lc_lines_t *L, int y_of[LC_LINES],
                       gfx_rect_t *key)
{
    const gfx_rect_t lr = lim_lines_rect();
    *key = (gfx_rect_t){ 0, 0, 0, 0 };
    int y = LC_LINE_Y;
    for (int i = 0; i < L->n; ++i) {
        if (i == L->file && svs_gk_shown(GRAPH_KEY_LIMIT)
            && y + 4 + GRAPH_KEY_H <= lr.y + lr.h) {
            *key = (gfx_rect_t){ (int16_t)(LC_X + LC_W - GRAPH_KEY_W),
                                 (int16_t)(y + 4), GRAPH_KEY_W, GRAPH_KEY_H };
            y_of[i] = y + LC_LINE_P / 2;
            const int rows = ui_text_wrap(NULL, gfx_rect_make(0, 0,
                                                     line_w(L, i, *key),
                                                     LC_LINE_P),
                                          LC_LINE_P, L->t[i], SV_FONT_LABEL,
                                          0);
            y += (rows > 1 ? rows + 1 : 2) * LC_LINE_P;
            continue;
        }
        y_of[i] = y;
        y += LC_LINE_P * ui_text_wrap(NULL, gfx_rect_make(0, 0,
                                                          line_w(L, i, *key),
                                                          LC_LINE_P),
                                      LC_LINE_P, L->t[i], SV_FONT_LABEL, 0);
    }
    return y;
}

void lim_render(gfx_canvas_t *c)
{
    const gfx_rect_t a = page_area();
    if (ea_shown()) {
        ea_render(c, a);
        return;
    }
    ui_card_clear(c, a, ui_theme_color(UI_C_PANEL));
    char line[96];
    mode_line(line, sizeof(line));
    gfx_text(c, LC_X, LC_MODE_Y, line, SV_FONT_LABEL,
             ui_theme_color(UI_C_TEXT_DIM), 1);
    char out[32], meter[20];
    nr_run_lines(out, sizeof(out), meter, sizeof(meter), NULL);
    snprintf(line, sizeof(line), TR(SV_LIM_LINE), out,
             svs_lim_running() ? svs_lim()->cfg.meter : meter);
    gfx_text(c, LC_X, LC_OUT_Y, line, SV_FONT_LABEL,
             ui_theme_color(UI_C_TEXT_DIM), 1);
    draw_end(c, SERVO_LIMRUN_LO);
    draw_end(c, SERVO_LIMRUN_HI);

    lc_lines_t *const L = &s_lines;
    lines_now(L);
    int y_of[LC_LINES];
    gfx_rect_t key;
    (void)lines_place(L, y_of, &key);
    const gfx_rect_t old = c->clip;
    if (gfx_clip_intersect(c, lim_lines_rect())) {
        for (int i = 0; i < L->n; ++i) {
            const int in = (i == L->on) ? UI_BOLT_W : 0;
            if (in != 0) {
                ui_bolt(c, LC_X + 5, y_of[i] + LC_LINE_P / 2,
                        ui_theme_color(UI_C_DANGER));
            }
            (void)ui_text_wrap(c, gfx_rect_make(LC_X + in, y_of[i],
                                                line_w(L, i, key),
                                                LC_LINE_P),
                               LC_LINE_P, L->t[i], SV_FONT_LABEL,
                               ui_theme_color(L->col[i]));
        }
    }
    c->clip = old;
    svs_gk_draw(c, GRAPH_KEY_LIMIT, key,
                s.ov_have && s.ov_pressed == OP_GRAPH);
    /* Under the lines, what feeds the servo as every SERVO plot shows it. */
    svs_power_view(c, lim_power_rect());
}

int servo_screen_limit_line_y(int i)
{
    lines_now(&s_lines);
    int y_of[LC_LINES];
    gfx_rect_t key;
    const int end = lines_place(&s_lines, y_of, &key);
    if (i < 0) {
        return -1;
    }
    return (i < s_lines.n) ? y_of[i] : end + (i - s_lines.n) * LC_LINE_P;
}

const char *servo_screen_limit_line(int i, char *buf, size_t n)
{
    if (buf == NULL || n == 0u) {
        return "";
    }
    lines_now(&s_lines);
    snprintf(buf, n, "%s",
             (i >= 0 && i < s_lines.n) ? s_lines.t[i] : "");
    return buf;
}

void lim_draw_hold(gfx_canvas_t *c)
{
    const bool running = svs_lim_running();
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
    ui_action_hold(c, ready_hold_rect(), label, now, UI_ACTION_WAITING,
                   lim_hold(), s.ov_have && s.ov_pressed == OP_LIM_START,
                   running || seq || lim_hold_blocked(NULL) == NULL,
                   SV_FONT_LABEL);
}
