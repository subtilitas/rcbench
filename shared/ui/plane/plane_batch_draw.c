/**
 * @file
 * @brief A batch drawn: RUNS, the card of each step beside the drawing, and
 *        the list at the end.  See plane_batch_int.h.
 *
 * SPDX-License-Identifier: MIT
 */

#include "servo_end_ask.h"
#include "plane_batch_int.h"
#include "plane_sum_int.h"

#include <stdio.h>
#include <string.h>

#include "plane_art.h"
#include "servo_ready_int.h"
#include "ui_theme.h"
#include "ui_wrap.h"

/** @brief The card's inside: its left edge and its width. */
#define CX (PL_RX + 10)
#define CW (PL_RW - 20)       /**< see CX */
#define LABEL_X 18            /**< a check's label, right of its light, px */

/** @brief Text in one line, cut at @p w. */
void pb_line(gfx_canvas_t *c, int x, int y, int w, const char *t,
                    const gfx_font_t *f, gfx_color_t ink)
{
    gfx_text_in(c, gfx_rect_make(x, y, w, gfx_text_height(f, 1)), t, f, ink,
                1, GFX_ALIGN_LEFT);
}

/**
 * @brief A port and the position there, whole in the largest face that takes
 *        it: `GPIO 13: QUERRUDER RECHTS AUSSEN` has 32 cells.
 * @param c    The canvas.
 * @param y    Its top.
 * @param t    The line.
 * @param most The largest face: UI_FONT_BODY or UI_FONT_BAND.
 * @param ink  Its colour.
 */
static void port_line(gfx_canvas_t *c, int y, const char *t,
                      const gfx_font_t *most, gfx_color_t ink)
{
    const gfx_font_t *f = most;
    if (gfx_text_width(f, t, 1) > CW) {
        f = UI_FONT_BAND;
    }
    if (gfx_text_width(f, t, 1) > CW) {
        f = UI_FONT_LABEL;
    }
    pb_line(c, CX, y, CW, t, f, ink);
}

/** @brief Text broken at spaces, 22px a row in the label face.
 *  @return The y under it. */
int pb_para(gfx_canvas_t *c, int x, int y, int w, int rows, const char *t,
                gfx_color_t ink)
{
    for (int n = 0; *t != '\0' && n < rows; ++n, y += 22) {
        const size_t len = ui_wrap_len(t, w / 10);
        char row[128];
        (void)snprintf(row, sizeof(row), "%.*s", (int)len, t);
        gfx_text(c, x, y, row, UI_FONT_BAND, ink, 1);
        t += len;
        t += (*t == ' ') ? 1 : 0;
    }
    return y;
}

/** @brief The rows pb_para() writes for a text.
 *  @param w its width  @param t the text  @return how many */
static int para_lines(int w, const char *t)
{
    int n = 0;
    for (; *t != '\0'; ++n) {
        t += ui_wrap_len(t, w / 10);
        t += (*t == ' ') ? 1 : 0;
    }
    return n;
}

/**
 * @brief A control as a button.
 * @param c   The canvas.
 * @param id  The control.
 * @param arg Its argument.
 * @param on  It takes a tap.
 * @param go  The primary colour.
 */
static void button(gfx_canvas_t *c, plane_ctl_id_t id, int arg, bool on,
                   bool go)
{
    char buf[48];
    pl_button(c, id, arg, pb_label(id, arg, buf, sizeof(buf)), on, go);
}

/* ------------------------------------------------------------------ RUNS */

/**
 * @brief The positions RUDDER AUTO leaves out, by name.
 * @param buf Receives the names, separated by ", "; empty when none are left
 *            out.
 * @param n   Size of @p buf, bytes.
 * @return true when at least one name was written
 */
static bool skipped_names(char *buf, size_t n)
{
    const plane_t *p = plane_ctl_plane();
    plane_key_t keys[PLANE_SHOWN_MAX];
    const size_t k = plane_list(p, keys);
    size_t at = 0u;
    buf[0] = '\0';
    for (size_t i = 0u; i < k; ++i) {
        if (p->pos[keys[i]].servo[0] == '\0'
            || plane_batch_takes(p, keys[i], PLANE_RUN_RUDDER_AUTO)) {
            continue;
        }
        char name[48];
        const int w = snprintf(buf + at, n - at, "%s%s", at > 0u ? ", " : "",
                               pl_pos_name(p, keys[i], name, sizeof(name)));
        at = (w > 0 && (size_t)w < n - at) ? at + (size_t)w : at;
    }
    return at > 0u;
}

/**
 * @brief A kind of run's card.
 * @param c   The canvas.
 * @param run The run whose card is drawn.
 */
static void draw_kind(gfx_canvas_t *c, plane_run_t run)
{
    static const ui_text_id_t k_why[PLANE_RUN_COUNT] = {
        [PLANE_RUN_RUDDER_AUTO] = TX_PB_W_RAUTO,
        [PLANE_RUN_LIMIT_RUN] = TX_PB_W_LIMIT,
        [PLANE_RUN_TEST] = TX_PB_W_TEST,
    };
    const gfx_rect_t r = pl_rect(PLANE_C_RUN, (int)run);
    const bool chosen = pb.run == (uint8_t)run;
    const char *no = pb_run_why(run);
    if (no == NULL) {
        no = pb_pulse_why((uint8_t)run, pb.pulses);
    }
    char buf[32];
    ui_key_face(c, r,
                pl_pressed(PLANE_C_RUN, (int)run) ? UI_PANEL_HI : UI_PANEL,
                UI_EDGE);
    if (chosen) {
        ui_key_frame(c, r, UI_ACCENT);
    }
    pb_line(c, r.x + 14, r.y + 4, r.w - 28,
            pb_label(PLANE_C_RUN, (int)run, buf, sizeof(buf)), UI_FONT_BODY,
            no != NULL ? UI_TEXT_OFF : chosen ? UI_ACCENT : UI_TEXT);
    (void)pb_para(c, r.x + 14, r.y + 30, r.w - 28, 2,
               no != NULL ? no : ui_tr(k_why[run]),
               no != NULL ? UI_WARN : UI_TEXT_DIM);
}

/**
 * @brief What the plane's last batch is.
 * @param c The canvas.
 * @param x Left edge, px.
 * @param y Top edge, px.
 * @param w Width, px.
 */
static void draw_last(gfx_canvas_t *c, int x, int y, int w)
{
    const plane_t *p = plane_ctl_plane();
    char buf[96];
    if (p->run == (uint8_t)PLANE_RUN_NONE) {
        return;
    }
    if (pb.file == (uint8_t)PB_FILE_READING) {
        pb_line(c, x, y, w, TR(PL_READING), UI_FONT_BAND, UI_TEXT_DIM);
        return;
    }
    if (pb.file == (uint8_t)PB_FILE_BAD) {
        (void)snprintf(buf, sizeof(buf), TR(PB_BATCH_BAD),
                       (unsigned)p->batch);
        y = pb_para(c, x, y, w, 2, buf, UI_DANGER);
        (void)pb_para(c, x, y, w, 4,
                      (pb.bad.err != PLANE_FILE_OK)
                          ? pl_fault_line(pb.bad.err, pb.bad.line, buf,
                                          sizeof(buf))
                          : pl_store_text((plane_st_t)pb.bad_st),
                      UI_TEXT_DIM);
        return;
    }
    if (pb.file == (uint8_t)PB_FILE_MISSING) {
        (void)snprintf(buf, sizeof(buf), TR(PB_BATCH_GONE),
                       (unsigned)p->batch);
        (void)pb_para(c, x, y, w, 2, buf, UI_WARN);
        return;
    }
    unsigned n = 0u, open = 0u;
    plane_key_t keys[PLANE_SHOWN_MAX];
    const size_t k = plane_batch_order(p, (plane_run_t)p->run,
                                       pl_ports(), keys);
    for (size_t i = 0u; i < k; ++i) {
        if (plane_batch_takes(p, keys[i], (plane_run_t)p->run)) {
            ++n;
            open += (p->pos[keys[i]].state == (uint8_t)PLANE_OPEN) ? 1u : 0u;
        }
    }
    (void)snprintf(buf, sizeof(buf), TR(PB_BATCH_LINE), (unsigned)p->batch,
                   open, n);
    pb_line(c, x, y, w, buf, UI_FONT_BAND, UI_TEXT);
    char line[80], us[32];
    (void)snprintf(line, sizeof(line), "%s  %s",
                   pb_label(PLANE_C_RUN, p->run, buf, sizeof(buf)),
                   pb_pulse_text(plane_ctl_batch()->pulses, us, sizeof(us)));
    pb_line(c, x, y + 22, w, line, UI_FONT_BAND,
            plane_ctl_batch()->pulses != (uint8_t)PLANE_PULSES_STANDARD
                ? UI_WARN : UI_TEXT_DIM);
}

void pb_draw_runs(gfx_canvas_t *c)
{
    char buf[128], names[128];
    for (int i = 1; i <= 3; ++i) {
        draw_kind(c, (plane_run_t)i);
    }
    const int y = pl_rect(PLANE_C_RUN, 3).y + pl_rect(PLANE_C_RUN, 3).h + 6;
    if (pb.run == (uint8_t)PLANE_RUN_LIMIT_RUN) {
        pb_line(c, PL_X + 4, y, PL_SET_W, TR(PB_LIMIT_MODE), UI_FONT_BAND,
                UI_TEXT_DIM);
        ui_seg_trough(c, pl_rect(PLANE_C_WRITES, 0), pl_rect(PLANE_C_WRITES, 1),
                      true);
        for (int i = 0; i < 2; ++i) {
            ui_seg(c, pl_rect(PLANE_C_WRITES, i),
                   pb_label(PLANE_C_WRITES, i, buf, sizeof(buf)),
                   pb.writes == (i != 0), UI_ACCENT,
                   pl_pressed(PLANE_C_WRITES, i), true, UI_FONT_BODY);
        }
    } else if (pb.run == (uint8_t)PLANE_RUN_RUDDER_AUTO
               && skipped_names(names, sizeof(names))) {
        (void)snprintf(buf, sizeof(buf), TR(PB_SKIPS), names);
        (void)pb_para(c, PL_X + 4, y, PL_SET_W - 8, 2, buf, UI_WARN);
    }
    const char *node = pb_node_why();
    char us[32];
    const bool std = pb.pulses == (uint8_t)PLANE_PULSES_STANDARD;
    const bool known = pb.pulses < (uint8_t)PLANE_PULSES_COUNT;
    if (known) {
        (void)snprintf(buf, sizeof(buf), TR(PB_PULSE_ALL),
                       pb_pulse_text(pb.pulses, us, sizeof(us)));
    } else {
        (void)snprintf(buf, sizeof(buf), "%s", TR(PB_PULSE_LOST));
    }
    pb_line(c, PL_X + 4, pl_rect(PLANE_C_PULSES, 0).y - 22, PL_SET_W, buf,
            UI_FONT_BAND, std ? UI_TEXT_DIM : UI_WARN);
    /* Why one of them is grey, over it. */
    const char *no = pb_pulse_why(pb.run, (uint8_t)PLANE_PULSES_NARROW);
    pb_line(c, PL_X + 4, pl_rect(PLANE_C_PULSES, 0).y - 44, PL_SET_W,
            no != NULL ? no : "", UI_FONT_BAND, UI_WARN);
    ui_seg_trough(c, pl_rect(PLANE_C_PULSES, 0),
                  pl_rect(PLANE_C_PULSES, (int)PLANE_PULSES_COUNT - 1), true);
    for (int i = 0; i < (int)PLANE_PULSES_COUNT; ++i) {
        ui_seg(c, pl_rect(PLANE_C_PULSES, i),
               pb_label(PLANE_C_PULSES, i, us, sizeof(us)),
               pb.pulses == (uint8_t)i, std ? UI_ACCENT : UI_WARN,
               pl_pressed(PLANE_C_PULSES, i),
               pb_pulse_why(pb.run, (uint8_t)i) == NULL, UI_FONT_BODY);
    }
    const gfx_rect_t card = gfx_rect_make(PL_X + PL_SET_W + 10, PL_Y,
                                          UI_PANEL_W - PL_SET_W - 30, PL_CH);
    ui_card(c, card, UI_PANEL_SUNK);
    ui_panel_header(c, card, plane_ctl_name(), UI_ACCENT);
    draw_last(c, card.x + 14, card.y + 38,
              card.w - (gfx_rect_empty(pl_rect(PLANE_C_SUMMARY, 0)) ? 28
                                                                    : 184));
    button(c, PLANE_C_SUMMARY, 0, true, false);
    plane_art_draw(c, plane_ctl_plane(),
                   gfx_rect_make(card.x + 8, card.y + 96, card.w - 16,
                                 card.h - (node != NULL ? 212 : 104)),
                   PLANE_K_NONE);
    if (node != NULL) {
        (void)pb_para(c, card.x + 14, card.y + card.h - 108, card.w - 28, 2,
                      node, UI_DANGER);
        button(c, PLANE_C_USE_NODE, 0,
               pb.file != (uint8_t)PB_FILE_READING && !pb_node_saving(),
               false);
    }
    pl_footer_name(c);
    button(c, PLANE_C_CONTINUE, 0, !pb.starting && known && node == NULL,
           true);
    button(c, PLANE_C_START, 0,
           !pb.starting && known && pb.file != (uint8_t)PB_FILE_READING
               && pb_run_why((plane_run_t)pb.run) == NULL && node == NULL,
           gfx_rect_empty(pl_rect(PLANE_C_CONTINUE, 0)));
}

/* ------------------------------------------------------------- the card */

/** @brief The widest value of the rows.
 *  @param f The face.  @return Its width, px. */
static int widest_value(const gfx_font_t *f)
{
    int widest = 0;
    for (int i = 0; i < (int)pb.rows; ++i) {
        const int w = gfx_text_width(f, pb.row[i].value, 1);
        widest = (w > widest) ? w : widest;
    }
    return widest;
}

void pb_draw_checks(gfx_canvas_t *c, int y)
{
    int label = 0;
    for (int i = 0; i < (int)pb.rows; ++i) {
        const int w = gfx_text_width(UI_FONT_BAND, pb.row[i].label, 1);
        label = (w > label) ? w : label;
    }
    /* The labels keep their width; the values, all in one face, take the
     * largest that fits beside them. */
    const int right = CX + CW;
    const int extra = 2 * READY_TAG_PAD + READY_TAG_SLANT;
    const int room = CW - LABEL_X - label - 4 - extra;
    const gfx_font_t *f = widest_value(UI_FONT_BAND) <= room ? UI_FONT_BAND
                          : widest_value(&gfx_font_8x16) <= room
                              ? &gfx_font_8x16 : &gfx_font_6x12;
    const int left = right - widest_value(f) - extra;
    for (int i = 0; i < (int)pb.rows; ++i) {
        const pb_check_t *r = &pb.row[i];
        gfx_rect_t a = pb_check_rect(i);
        a.y = (int16_t)(a.y + y - pb_check_rect(0).y);
        const bool down = pl_pressed(PLANE_C_CHECK, i);
        const uint8_t st = (uint8_t)(r->bad    ? RDY_BAD
                                     : r->live ? RDY_LIVE
                                     : r->warn ? RDY_WARN : RDY_OK);
        if (down) {
            gfx_fill_rect(c, a.x, a.y, a.w, a.h, UI_PANEL_HI);
        }
        ready_sign_draw(c, a.x + 6, a.y + a.h / 2, st);
        pb_line(c, a.x + LABEL_X, a.y + 5, left - a.x - LABEL_X - 4, r->label, UI_FONT_BAND,
                UI_TEXT_DIM);
        ready_draw_tag(c, left, right, a.y + (a.h - READY_TAG_H) / 2, down);
        gfx_text(c, left + READY_TAG_PAD,
                 a.y + 5 + (UI_FONT_BAND->height - f->height) / 2,
                 r->value, f,
                 ui_theme_color((ui_color_id_t)ready_look(st)->value), 1);
    }
}

void pb_draw_head(gfx_canvas_t *c, const char *what, gfx_color_t ink)
{
    char buf[64], name[48];
    unsigned at = 0u, n = plane_batch_count(&pb.b, &at, NULL);
    if (pb.b.step == (uint8_t)PLANE_STEP_CENTERING && pb.b.all
        && pb.row_n > 1u) {
        n = pb.row_n;               /* the row of the one hold */
        at = n + 1u - plane_batch_waiting(&pb.b);
    }
    (void)snprintf(buf, sizeof(buf), TR(PB_STEP_OF), at, n);
    gfx_text_in(c, gfx_rect_make(CX, PL_Y + 12, CW, 20), buf, UI_FONT_BAND,
                UI_TEXT_DIM, 1, GFX_ALIGN_RIGHT);
    pl_pos_name(plane_ctl_plane(), pb.b.key, name, sizeof(name));
    const gfx_font_t *f = ui_text_fits(UI_FONT_BODY, name, CW, 24, 0)
                              ? UI_FONT_BODY : UI_FONT_BAND;
    pb_line(c, CX, PL_Y + 36, CW, name, f, UI_TEXT);
    pb_line(c, CX, PL_Y + 66, CW, what, UI_FONT_BAND, ink);
}

/**
 * @brief The hold in the footer's middle slot, or STOP RUN.
 * @param c The canvas.
 */
static void draw_hold(gfx_canvas_t *c)
{
    char buf[48];
    const char *t = pb_label(PLANE_C_HOLD, 0, buf, sizeof(buf));
    const gfx_rect_t r = pl_rect(PLANE_C_HOLD, 0);
    const gfx_font_t *f = ui_button_face(t, r.w, r.h, 6, UI_FONT_BODY,
                                         UI_FONT_BAND);
    if (pb_driven()) {
        ui_button_font(c, r, t, ui_action_fill(UI_ACTION_ACTIVE),
                       pl_pressed(PLANE_C_HOLD, 0), true, f);
        ui_hold_ghost(c, &pb.hold);
        return;
    }
    ui_action_hold(c, r, t, UI_ACTION_AVAILABLE, UI_ACTION_ACTIVE, &pb.hold,
                   pb.hold.down, pb_ready(), f);
}

/**
 * @brief Whether the batch's run has the angle node on the surface.
 * @return true when the run is RUDDER AUTO
 */
static bool with_node(void)
{
    return plane_ctl_plane()->run == (uint8_t)PLANE_RUN_RUDDER_AUTO;
}

/** @brief The first row that keeps the hold back, one that ends by itself
 *         after the others, else the first to be looked at; NULL without
 *         any.
 * @return The row, or NULL when no row is bad, waits or warns
 */
static const pb_check_t *first_row(void)
{
    const pb_check_t *warn = NULL, *waits = NULL;
    for (uint8_t i = 0u; i < pb.rows; ++i) {
        if (pb.row[i].bad && !pb.row[i].waits) {
            return &pb.row[i];
        }
        waits = (waits == NULL && pb.row[i].waits) ? &pb.row[i] : waits;
        warn = (warn == NULL && pb.row[i].warn) ? &pb.row[i] : warn;
    }
    return waits != NULL ? waits : warn;
}

/** @brief A row's reason under the rows, as far as @p floor.
 * @param c     The canvas.
 * @param r     The row whose reason is shown.
 * @param floor Lowest y the text may reach, px.
 *  @return The y under it.
 */
static int draw_why(gfx_canvas_t *c, const pb_check_t *r, int floor)
{
    const int y = pb_check_rect(pb.rows).y + 6;
    return pb_para(c, CX, y, CW, (floor - y) / 22, r->why,
                r->bad ? UI_DANGER : UI_WARN);
}

/** @brief How to leave a servo out, where its 2 lines end above the button.
 *  @param c The canvas.  @param y Their top. */
static void draw_leave_out(gfx_canvas_t *c, int y)
{
    const gfx_rect_t one = pl_rect(PLANE_C_ONLY, 0);
    if (!pb.only && !pb_center_one() && (gfx_rect_empty(one) || y + 44 <= one.y)) {
        (void)pb_para(c, CX, y, CW, 2, TR(PB_LEAVE_OUT), UI_TEXT);
    }
}

/** @brief pb_why_check_at() for the servo the step is on.  @param code the
 *         reason  @return the text, valid until the next call */
static const char *check_now(uint16_t code)
{
    static char buf[128];
    return pb_why_check_at(code, plane_batch_port(&pb.b), pb_on_node(), buf,
                           sizeof(buf));
}

/**
 * @brief CENTER.
 * @param c The canvas.
 */
static void draw_center(gfx_canvas_t *c)
{
    const bool all = pb.b.all, node = with_node();
    if (all && (pb.only || !pb_center_one())) {
        ui_panel_header(c, gfx_rect_make(PL_RX, PL_Y, PL_RW, PL_CH), TR(PB_BEFORE), UI_ACCENT);
        (void)pb_para(c, CX, PL_Y + 36, CW, 4,
                   pb.only ? TR(PB_ONLY_WHICH)
                   : node  ? TR(PB_CENTER_ALL) : TR(PB_CENTER_ALL_FREE),
                   pb.only ? UI_ACCENT : UI_TEXT);
    } else {
        pb_draw_head(c, "", UI_TEXT);
        (void)pb_para(c, CX, PL_Y + 62, CW, 3,
                   !node             ? TR(PB_CENTER_ONE_FREE)
                   : pb.b.node_off ? TR(PB_CENTER_ONE_OFF)
                                     : TR(PB_CENTER_ONE),
                   (node && pb.b.node_off) ? UI_WARN : UI_TEXT);
    }
    pb_draw_checks(c, pb_check_rect(0).y);
    int y = pb_check_rect(pb.rows).y + 6;
    const pb_check_t *why = first_row();
    if (pb.b.said && pb.have) {
        y = pb_para(c, CX, y, CW, 2, pb_why_what((uint16_t)pb.res.code),
                 UI_DANGER);
        (void)pb_para(c, CX, y, CW, 3, check_now((uint16_t)pb.res.code),
                   UI_TEXT);
    } else if (why != NULL) {
        y = draw_why(c, why, PL_Y + PL_CH - 56) + 6;
        if (all && !why->bad) {
            draw_leave_out(c, y);
        }
    } else if (all) {
        y = pb_para(c, CX, y, CW, 3, TR(PB_LINKAGE), UI_TEXT_DIM) + 6;
        draw_leave_out(c, y);
    }
    button(c, PLANE_C_ONLY, 0, true, false);
    button(c, PLANE_C_LEAVE_PORT, 0, true, false);
    button(c, PLANE_C_SKIP, 0, true, false);
    button(c, PLANE_C_SAVE_AGAIN, 0, true, false);
    /* Beside the hold, whatever the card above says. */
    const gfx_rect_t warn = ui_footer_rect(UI_FOOTER_SETTINGS);
    (void)pb_para(c, warn.x + 10, warn.y + 2, warn.w - 10, 2,
                  pb_center_one() ? TR(PB_FULL_SPEED_ONE) : TR(PB_FULL_SPEED),
                  UI_WARN);
    draw_hold(c);
}

/** @brief READY of RUDDER AUTO: how the node goes on, where the rows leave it
 *         room over the lowest button.
 * @param c The canvas.
 */
static void draw_clip_how(gfx_canvas_t *c)
{
    plane_pos_info_t i;
    const bool v = plane_pos_info(plane_ctl_plane(), pb.b.key, &i)
                   && i.kind == PLANE_KIND_VTAIL;
    const char *how = v ? TR(PB_CLIP_VTAIL) : TR(PB_CLIP_HOW);
    const int y = pb_check_rect(pb.rows).y + 8;
    int floor = pl_rect(PLANE_C_SKIP, 0).y;
    const gfx_rect_t way = pl_rect(PLANE_C_FORGET, 0);
    floor = (!gfx_rect_empty(way) && way.y < floor) ? way.y : floor;
    if (with_node() && y + 22 * para_lines(CW, how) <= floor) {
        (void)pb_para(c, CX, y, CW, (floor - y) / 22, how, UI_TEXT_DIM);
    }
}

/**
 * @brief READY.
 * @param c The canvas.
 */
static void draw_ready(gfx_canvas_t *c)
{
    const plane_t *p = plane_ctl_plane();
    const bool maker = pb_shows_maker();
    pb_draw_head(c, maker ? TR(PB_WHICH_MAKER)
                 : with_node() ? TR(PB_CLIP) : TR(PB_FREE), UI_ACCENT);
    pb_line(c, CX, PL_Y + 92, CW, p->pos[pb.b.key].servo, UI_FONT_BODY,
            UI_TEXT);
    pb_draw_checks(c, pb_check_rect(0).y);
    if (maker) {
        if (pb.failed == (uint8_t)PLANE_ST_OK) {
            (void)pb_para(c, CX, PL_Y + PL_CH - 58, CW, 2, TR(PB_MK_NONE_HOW),
                       UI_TEXT_DIM);
        }
        for (int i = 1; i < (int)PLANE_MAKERS; ++i) {
            button(c, PLANE_C_MAKER, i, true, false);
        }
    } else if (first_row() != NULL) {
        const gfx_rect_t again = pl_rect(PLANE_C_SAVE_AGAIN, 0);
        const gfx_rect_t leave = pl_rect(PLANE_C_LEAVE_PORT, 0);
        const gfx_rect_t skip = pl_rect(PLANE_C_SKIP, 0);
        (void)draw_why(c, first_row(),
                       !gfx_rect_empty(leave)                       ? leave.y
                       : (!gfx_rect_empty(again) && again.y < skip.y) ? again.y
                                                                      : skip.y);
    } else {
        draw_clip_how(c);
    }
    button(c, PLANE_C_LEAVE_PORT, 0, true, false);
    button(c, PLANE_C_FORGET, 0, true, false);
    button(c, PLANE_C_SKIP, 0, true, false);
    button(c, PLANE_C_SAVE_AGAIN, 0, true, false);
    draw_hold(c);
}

/**
 * @brief The first move's question.
 * @param c The canvas.
 */
static void draw_way(gfx_canvas_t *c)
{
    char buf[48];
    const bool side = plane_group(pb.b.key) == PLANE_G_RUDDERS;
    (void)pb_para(c, CX, PL_Y + 150, CW, 2, TR(PB_WHICH_WAY), UI_WARN);
    pb_line(c, CX, PL_Y + 196, CW, side ? TR(PB_FROM_BEHIND) : "",
            UI_FONT_BAND, UI_TEXT_DIM);
    button(c, PLANE_C_WAY, 0, true, true);
    button(c, PLANE_C_WAY, 1, true, true);
    (void)snprintf(buf, sizeof(buf), TR(PB_ENDS_IN),
                   (unsigned)(pb.asked.left_ms / 1000u));
    pb_line(c, CX, PL_Y + 360, CW, buf, UI_FONT_BAND, UI_TEXT_DIM);
}

/**
 * @brief The question on another servo.
 * @param c The canvas.
 */
static void draw_other(gfx_canvas_t *c)
{
    static const struct {
        uint8_t      bit;    /**< SERVO_DIFF_ */
        ui_text_id_t text;   /**< its words   */
    } k_diff[] = {
        { SERVO_DIFF_MODEL, TX_PB_D_MODEL },
        { SERVO_DIFF_ID, TX_PB_D_ID },
        { SERVO_DIFF_RANGE, TX_PB_D_RANGE },
    };
    char buf[48];
    int y = pb_para(c, CX, PL_Y + 92, CW, 2, TR(PB_OTHER), UI_WARN) + 4;
    y = pb_para(c, CX, y, CW, 3, TR(PB_OTHER_HOW), UI_TEXT) + 6;
    for (size_t i = 0u; i < sizeof(k_diff) / sizeof(k_diff[0]); ++i) {
        if ((pb.asked.diff & k_diff[i].bit) != 0u) {
            pb_line(c, CX + 10, y, CW - 10, ui_tr(k_diff[i].text),
                    UI_FONT_BAND, UI_DANGER);
            y += 22;
        }
    }
    (void)snprintf(buf, sizeof(buf), TR(PB_ENDS_IN),
                   (unsigned)(pb.asked.left_ms / 1000u));
    pb_line(c, CX, y + 8, CW, buf, UI_FONT_BAND, UI_TEXT_DIM);
    button(c, PLANE_C_TAKE, 0, true, false);
    button(c, PLANE_C_END_RUN, 0, true, false);
}

/**
 * @brief CENTERING and RUNNING: what is driven now.
 * @param c The canvas.
 */
static void draw_running(gfx_canvas_t *c)
{
    char buf[80], port[12];
    if (pb.over) {
        pf_draw_over(c, &pb.fine);
        if (pb_row_goes_on()) {     /* the next servo needs no hold */
            (void)pb_para(c, CX, PL_Y + 236, CW, 3, TR(PB_FULL_SPEED),
                          UI_DANGER);
            draw_hold(c);
        }
        return;
    }
    const bool center = pb.b.step != (uint8_t)PLANE_STEP_RUNNING;
    /* The comparison waits with every output off; the first move's question
     * with the pulse on. */
    const bool other = pb.ask && pb.asked.kind == SERVO_ASK_SERVO;
    const bool end = pb.ask && pb.asked.kind == SERVO_ASK_END;
    pb_draw_head(c, center    ? TR(PB_RUNS)
                 : other || end ? TR(PB_WAITS)
                 : pb.ask  ? TR(PB_HOLDS)
                           : TR(PB_RUNS), other || end ? UI_WARN : UI_DANGER);
    if (other) {
        draw_other(c);
        draw_hold(c);
        return;
    }
    (void)snprintf(buf, sizeof(buf), "%s  %s",
                   pl_port_text(plane_ctl_plane(), plane_batch_port(&pb.b),
                                port, sizeof(port)),
                   plane_ctl_plane()->pos[pb.b.key].servo);
    pb_line(c, CX, PL_Y + 92, CW, buf, UI_FONT_BAND, UI_TEXT);
    if (end) {
        ea_render(c, pb_ask_area());        /* over the drawing */
        svs_power_view(c, gfx_rect_make(CX, PL_Y + 236, CW, 176));
        draw_hold(c);
        return;
    }
    if (pb.ask) {
        draw_way(c);
        draw_hold(c);
        return;
    }
    (void)pb_para(c, CX, PL_Y + 126, CW, 2,
                  center ? TR(PB_CENTERING) : pb.st.phase, UI_TEXT);
    if (!center && pb.st.steps != 0u) {
        (void)snprintf(buf, sizeof(buf), TR(PB_STEP_OF),
                       (unsigned)pb.st.step, (unsigned)pb.st.steps);
        pb_line(c, CX, PL_Y + 172, CW, buf, UI_FONT_BAND, UI_TEXT_DIM);
    }
    if (pb.st.angle) {
        (void)snprintf(buf, sizeof(buf), TR(PB_ANGLE_NOW),
                       (double)pb.st.angle_deg);
        pb_line(c, CX, PL_Y + 200, CW, buf, UI_FONT_BODY, UI_ACCENT);
    } else if (!center && pb.st.no_angles) {
        pb_line(c, CX, PL_Y + 200, CW, TR(PB_NO_ANGLES), UI_FONT_BAND,
                UI_WARN);
    }
    svs_power_view(c, gfx_rect_make(CX, PL_Y + 236, CW, 176));
    draw_hold(c);
}

/** @brief The throws measured, up and down: "UP 19.9° DOWN 12.1°"; left and
 *         right on a rudder.
 * @param key The position.
 * @param buf Receives the text.
 * @param n   Size of @p buf, bytes.
 */
static void throws_text(plane_key_t key, char *buf, size_t n)
{
    const plane_row_t *r = &plane_ctl_batch()->row[key];
    const bool side = plane_group(key) == PLANE_G_RUDDERS;
    const int a = r->throw_ddeg[0], b = r->throw_ddeg[1];
    (void)snprintf(buf, n, "%s %.1f° %s %.1f°", side ? TR(PL_LEFT) : TR(PL_UP),
                   (double)((a > b) ? a : b) / 10.0,
                   side ? TR(PL_RIGHT) : TR(PL_DOWN),
                   (double)-((a > b) ? b : a) / 10.0);
}

/** @brief A search's finding: "BINDS AT 1120us / 1890us", or the end that
 *         does.
 * @param r   The position's row of the batch.
 * @param buf Receives the text.
 * @param n   Size of @p buf, bytes.
 */
static void found_text(const plane_row_t *r, char *buf, size_t n)
{
    char at[24];
    if (r->bound == 4u) {
        (void)snprintf(at, sizeof(at), "%uus / %uus", (unsigned)r->bind_us[0],
                       (unsigned)r->bind_us[1]);
    } else {
        (void)snprintf(at, sizeof(at), "%uus",
                       (unsigned)r->bind_us[(r->bound == 3u) ? 1 : 0]);
    }
    (void)snprintf(buf, n, TR(PB_BINDS_AT), at);
}

/** @brief Where the result card's text ends, over its button, px. */
#define RESULT_FLOOR (PL_Y + PL_CH - 56)

/**
 * @brief The figures of a position's last run. @return The y under them.
 * @param c The canvas.
 * @param y Top of the first line, px.
 */
static int draw_figures(gfx_canvas_t *c, int y)
{
    const plane_row_t *r = &plane_ctl_batch()->row[pb.b.key];
    const bool high = r->idle && r->idle_ma > PB_IDLE_MA;
    /* The warnings keep their place; a plain line without room is left out. */
    const int floor = RESULT_FLOOR - (r->no_angles ? 24 : 0) - (high ? 44 : 0);
    char buf[64];
    if (r->throws) {
        /* What was reached, and by which pulse: the surface itself shows
         * whether it is the right way round. */
        pb_line(c, CX, y, CW, TR(PB_REACHED), UI_FONT_BAND, UI_TEXT_DIM);
        throws_text(pb.b.key, buf, sizeof(buf));
        pb_line(c, CX, y + 22, CW, buf, UI_FONT_BAND, UI_TEXT);
        y += 46;
        if (pb_way_now()->known && y + 22 <= floor) {
            const unsigned low = pb_way_now()->at_1000us;
            char a[32], b[32];
            (void)snprintf(buf, sizeof(buf), TR(PB_ENDS_GO),
                           (unsigned)pb_profile(plane_ctl_batch()->pulses)
                               .min_us,
                           pb_label(PLANE_C_WAY, (int)low, a, sizeof(a)),
                           (unsigned)pb_profile(plane_ctl_batch()->pulses)
                               .max_us,
                           pb_label(PLANE_C_WAY, 1 - (int)low, b, sizeof(b)));
            pb_line(c, CX, y, CW, buf, UI_FONT_BAND, UI_TEXT);
            y += 24;
        }
    }
    if (r->state == (uint8_t)PLANE_BINDS && r->bound > 1u) {
        found_text(r, buf, sizeof(buf));
        y = pb_para(c, CX, y, CW, 2, buf, UI_TEXT) + 2;
    } else if (r->ends && y + 22 <= floor) {
        (void)snprintf(buf, sizeof(buf), TR(PB_ENDS), (unsigned)r->end_us[0],
                       (unsigned)r->end_us[1]);
        pb_line(c, CX, y, CW, buf, UI_FONT_BAND, UI_TEXT);
        y += 24;
    }
    if (r->no_angles) {
        pb_line(c, CX, y, CW, TR(PB_NO_ANGLES), UI_FONT_BAND, UI_WARN);
        y += 24;
    }
    if (high) {
        (void)snprintf(buf, sizeof(buf), TR(PB_IDLE_HIGH),
                       (unsigned)r->idle_ma);
        y = pb_para(c, CX, y, CW, 2, buf, UI_WARN);
    } else if (r->idle && y + 22 <= floor) {
        (void)snprintf(buf, sizeof(buf), TR(PB_IDLE), (unsigned)r->idle_ma);
        pb_line(c, CX, y, CW, buf, UI_FONT_BAND, UI_TEXT_DIM);
        y += 24;
    }
    return y;
}

/** @brief Where the angle node goes now; no line in a run without it.
 * @param c The canvas.
 * @param y Top of the line, px.
 *  @return The y under it.
 */
static int draw_node(gfx_canvas_t *c, int y)
{
    char name[48], buf[96];
    if (!with_node()) {
        return y;
    }
    if (pb.b.node_off || !plane_batch_moves_on(&pb.b)) {
        pb_line(c, CX, y, CW, TR(PB_OFF), UI_FONT_BODY, UI_WARN);
        return y + 34;
    }
    (void)snprintf(buf, sizeof(buf), TR(PB_NODE_TO),
                   pl_pos_name(plane_ctl_plane(), plane_batch_after(&pb.b),
                               name, sizeof(name)));
    return pb_para(c, CX, y, CW, 2, buf, UI_WARN) + 6;
}

/** @brief A failed run that left other values in the servo: why it ended, the
 *         values, RESTORE, where the angle node goes, and the error's site
 *         and what to check while there is room.
 *  @param c the canvas  @param y from  @param code the reason */
static void draw_held(gfx_canvas_t *c, int y, uint16_t code)
{
    const int floor = RESULT_FLOOR;
    char buf[96];
    y = pb_para(c, CX, y, CW, 2, pb_why_row(pb_row_now(), buf, sizeof(buf)),
                UI_TEXT);
    for (int i = SERVO_RUN_HELD_VALUES; i < SERVO_RUN_HELD_RESTORE; ++i) {
        if (servo_run_held_text(&pb.res.held, (servo_run_held_line_t)i, buf,
                                sizeof(buf))) {
            y = pb_para(c, CX, y, CW, 2, buf, UI_TEXT);
        }
    }
    (void)servo_run_held_text(&pb.res.held, SERVO_RUN_HELD_RESTORE, buf,
                              sizeof(buf));
    y = draw_node(c, pb_para(c, CX, y, CW, 3, buf, UI_WARN) + 6);
    if (pb.res.site && y + 22 * para_lines(CW, pb.res.why) <= floor) {
        y = pb_para(c, CX, y, CW, 2, pb.res.why, UI_TEXT);
    }
    const char *check = check_now(code);
    if (y + 22 * para_lines(CW, check) <= floor) {
        (void)pb_para(c, CX, y, CW, 3, check, UI_TEXT_DIM);
    }
}

/**
 * @brief TRAVEL USED's lines on the result card: the share and what it is,
 *        then the two levers, one of which to change.
 * @param c The canvas.
 * @param y Top of the first, px.
 * @return The y under the last; @p y without a check, or without room for all
 *         of it: SUMMARY has it too.
 */
static int draw_linkage(gfx_canvas_t *c, int y)
{
    char buf[64];
    int ink = (int)UI_C_TEXT;
    if (!pb_linkage_text(pb_row_now(), buf, sizeof(buf), &ink)
        || y + 22 * para_lines(CW, buf)
                   + 24 * pb_lever_text(pb_row_now(), -1, NULL, 0u)
               > RESULT_FLOOR) {
        return y;
    }
    y = pb_para(c, CX, y, CW, 2, buf, ui_theme_color((ui_color_id_t)ink)) + 2;
    for (int i = 0; i < pb_lever_text(pb_row_now(), i, buf, sizeof(buf));
         ++i) {
        pb_line(c, CX, y, CW, buf, UI_FONT_BAND, UI_TEXT);
        y += 24;
    }
    return y;
}

/**
 * @brief RESULT.
 * @param c The canvas.
 */
static void draw_result(gfx_canvas_t *c)
{
    static const ui_text_id_t k_head[] = {
        [PLANE_ENDED_PASS] = TX_PB_PASS, [PLANE_ENDED_FAIL] = TX_PB_FAIL,
        [PLANE_ENDED_STOP] = TX_PB_STOPPED,
        [PLANE_ENDED_ERROR] = TX_PB_ERROR, [PLANE_ENDED_MOVE] = TX_PB_KEPT,
        [PLANE_ENDED_FREE] = TX_PB_FREE_END, [PLANE_ENDED_BINDS] = TX_PB_BINDS,
    };
    const plane_ended_t e = (plane_ended_t)pb.b.ended;
    const gfx_color_t fill = (e == PLANE_ENDED_PASS || e == PLANE_ENDED_FREE)
                                 ? UI_OK
                             : (e == PLANE_ENDED_FAIL
                                || e == PLANE_ENDED_ERROR)
                                 ? UI_DANGER_FILL : UI_WARN_FILL;
    pb_draw_head(c, "", UI_TEXT);
    const gfx_rect_t r = gfx_rect_make(CX, PL_Y + 68, CW, 52);
    gfx_fill_rect(c, r.x, r.y, r.w, r.h, fill);
    const char *t = ui_tr(k_head[e]);
    gfx_text_in(c, r, t,
                ui_text_fits(UI_FONT_HEAD, t, r.w - 12, r.h, 0) ? UI_FONT_HEAD
                                                                : UI_FONT_BODY,
                ui_fill_ink(fill), 1,
                GFX_ALIGN_CENTER);
    int y = PL_Y + 132;
    const uint16_t code = pb_row_now()->code;
    if (pb.have && pb.res.held.on) {
        draw_held(c, y, code);
    } else if (code != 0u) {
        char buf[96];
        y = pb_para(c, CX, y, CW, 2,
                    pb_why_row(pb_row_now(), buf, sizeof(buf)), UI_TEXT);
        if (pb.have && pb.res.site) {
            y = pb_para(c, CX, y, CW, 2, pb.res.why, UI_TEXT);
        }
        y = pb_para(c, CX, y, CW, 3, check_now(code), UI_TEXT_DIM) + 6;
    } else if (e == PLANE_ENDED_FREE) {
        y = pb_para(c, CX, y, CW, 1, TR(PB_FREE_WHY), UI_TEXT) + 2;
    }
    if (pb_unread(pb_row_now(), pb.run)) {
        y = pb_para(c, CX, y, CW, 2, TR(PB_UNREAD), UI_TEXT) + 2;
    }
    if (pb.res.off == SERVO_RUN_OFF_LOST && pb.have) {
        y = pb_para(c, CX, y, CW, 3, TR(PB_NODE_UNSEEN), UI_WARN) + 4;
    }
    if (!pb.have || !pb.res.held.on) {
        y = draw_linkage(c, draw_node(c, y));
        (void)draw_figures(c, y);
    }
    button(c, PLANE_C_SAVE_AGAIN, 0, true, false);
    button(c, PLANE_C_FORGET, 0, true, false);
    button(c, PLANE_C_SKIP, 0, true, false);
    button(c, PLANE_C_REPEAT, 0, true, false);
    button(c, PLANE_C_GO_ON, 0, true, true);
}

/** @brief PLUG: the port of the button in place @p k, from 0.
 *  @param k The place, under the batch's ports.  @return from 1 */
static int plug_port(int k)
{
    return (int)pl_port_at((unsigned)k, pb.b.ports);
}

/**
 * @brief LOOK, PLUG and SIDE: what a person does by hand.
 * @param c The canvas.
 */
static void draw_by_hand(gfx_canvas_t *c)
{
    const plane_step_t s = (plane_step_t)pb.b.step;
    const bool look = s == PLANE_STEP_LOOK, plug = s == PLANE_STEP_PLUG;
    pb_draw_head(c, "", UI_TEXT);
    int y = pb_para(c, CX, PL_Y + 70, CW, 2,
                 look       ? TR(PB_LOOK)
                 : plug     ? TR(PB_PLUG)
                 : pb.b.side ? TR(PB_UP_AGAIN)
                             : TR(PB_SIDE), UI_ACCENT) + 6;
    if (look && pb.have) {
        y = pb_para(c, CX, y, CW, 2, pb_why_what((uint16_t)pb.res.code),
                 UI_DANGER);
        y = pb_para(c, CX, y, CW, 3, check_now((uint16_t)pb.res.code),
                 UI_TEXT) + 6;
    }
    (void)pb_para(c, CX, y, CW, 5,
             look       ? TR(PB_LOOK_HOW)
             : plug     ? TR(PB_PLUG_HOW)
             : pb.b.side ? ""
                         : TR(PB_SIDE_HOW), UI_TEXT);
    for (int k = 0; plug && k < (int)pb.b.ports; ++k) {
        char buf[32];
        const int i = plug_port(k);
        const plane_key_t who = pb.b.at[i - 1];
        const gfx_rect_t r = pl_rect(PLANE_C_PLUG, i);
        if (k == 0 || r.y != pl_rect(PLANE_C_PLUG, plug_port(k - 1)).y) {
            int end = k;        /* the row's last part */
            while (end + 1 < (int)pb.b.ports
                   && pl_rect(PLANE_C_PLUG, plug_port(end + 1)).y == r.y) {
                ++end;
            }
            ui_seg_trough(c, r, pl_rect(PLANE_C_PLUG, plug_port(end)), true);
        }
        /* GPIO 13 is wider than one of 4 buttons in 12 x 24. */
        const char *at = pb_label(PLANE_C_PLUG, i, buf, sizeof(buf));
        ui_seg(c, r, at, pb.plug == i, UI_ACCENT,
               pl_pressed(PLANE_C_PLUG, i), true,
               gfx_text_width(UI_FONT_BODY, at, 1) <= r.w ? UI_FONT_BODY
                                                          : UI_FONT_BAND);
        if (pb.plug == i && who < PLANE_KEYS) {
            char name[48], line[80];
            (void)snprintf(line, sizeof(line), "%s: %s", buf,
                           pl_pos_name(plane_ctl_plane(), who, name,
                                       sizeof(name)));
            const int last = plug_port((int)pb.b.ports - 1);
            port_line(c, pl_rect(PLANE_C_PLUG, last).y + r.h + 10, line,
                      UI_FONT_BAND, UI_TEXT_DIM);
        }
    }
    button(c, PLANE_C_SKIP, 0, true, false);
    button(c, PLANE_C_REPEAT, 0, true, false);
    button(c, PLANE_C_GO_ON, 0, true, true);
}

/** @brief WIRE: the ports on which another servo may be plugged in, each
 *         with the position the plane has there.
 * @param c The canvas.
 */
static void draw_wire(gfx_canvas_t *c)
{
    const plane_t *p = plane_ctl_plane();
    ui_panel_header(c, gfx_rect_make(PL_RX, PL_Y, PL_RW, PL_CH), TR(PB_BEFORE), UI_ACCENT);
    int y = pb_para(c, CX, PL_Y + 40, CW, 3, TR(PB_WIRE), UI_WARN) + 6;
    unsigned due = 0u;
    for (unsigned i = 0u; i < pb.b.ports; ++i) {
        due += (pb.b.due >> i) & 1u;
    }
    const bool tight = due > 4u;    /* a node's 9: a line each */
    y = pb_para(c, CX, y, CW, 5, TR(PB_WIRE_HOW), UI_TEXT) + 10;
    for (unsigned k = 0u; k < pb.b.ports; ++k) {
        const unsigned i = pl_port_at(k, pb.b.ports) - 1u;
        if ((pb.b.due & (1u << i)) == 0u) {
            continue;
        }
        char name[48], port[12], line[64];
        (void)snprintf(line, sizeof(line), "%s: %s",
                       pl_port_text(p, i + 1u, port, sizeof(port)),
                       pl_pos_name(p, pb.b.at[i], name, sizeof(name)));
        if (tight) {
            port_line(c, y, line, UI_FONT_BAND, UI_TEXT);
            y += 22;
            continue;
        }
        port_line(c, y, line, UI_FONT_BODY, UI_TEXT);
        pb_line(c, CX + 48, y + 26, CW - 48, p->pos[pb.b.at[i]].servo,
                UI_FONT_BAND, UI_TEXT_DIM);
        y += 52;
    }
    button(c, PLANE_C_GO_ON, 0, true, true);
}

/* -------------------------------------------------------------- the end */

/**
 * @brief The verdict of a position in a word, and its colour.
 * @param pos The position.
 * @param ink Receives the word's color.
 * @return The word, a text of the UI table
 */
static const char *verdict(const plane_pos_t *pos, gfx_color_t *ink)
{
    *ink = UI_WARN;
    (void)pl_state_ink(pos->state, ink);
    if (pos->servo[0] == '\0') {
        *ink = UI_TEXT_FAINT;
        return TR(PB_V_NONE);
    }
    switch ((plane_state_t)pos->state) {
    case PLANE_PASSED:  return TR(PB_V_PASSED);
    case PLANE_FREE:    return TR(PB_FREE_END);
    case PLANE_BINDS:   return TR(PB_BINDS);
    case PLANE_FAILED:  return TR(PB_V_FAILED);
    case PLANE_SKIPPED: *ink = UI_TEXT_DIM; return TR(PB_V_SKIPPED);
    default:            return TR(PB_V_OPEN);
    }
}

/** @brief A row's second line: what was measured, or why there is no
 *         pass.
 * @param key The position.
 * @param buf Receives the line; empty when the position has nothing to show.
 * @param n   Size of @p buf, bytes.
 */
static void end_line(plane_key_t key, char *buf, size_t n)
{
    const plane_t *p = plane_ctl_plane();
    const plane_row_t *r = &plane_ctl_batch()->row[key];
    buf[0] = '\0';
    if (p->pos[key].servo[0] == '\0') {
        return;
    }
    if (!plane_batch_takes(p, key, (plane_run_t)p->run)) {
        (void)snprintf(buf, n, "%s", TR(PB_NO_SURFACE));
    } else if (r->code != 0u) {
        char why[96];
        (void)snprintf(buf, n, "%s", pb_why_row(r, why, sizeof(why)));
    } else if (p->pos[key].state == (uint8_t)PLANE_SKIPPED
               || p->pos[key].state == (uint8_t)PLANE_OPEN) {
        return;
    } else if (r->throws) {
        throws_text(key, buf, n);
    } else if (p->pos[key].state == (uint8_t)PLANE_BINDS && r->bound > 1u) {
        found_text(r, buf, n);
    } else if (r->ends) {
        (void)snprintf(buf, n, TR(PB_ENDS), (unsigned)r->end_us[0],
                       (unsigned)r->end_us[1]);
    }
}

/**
 * @brief A row of the END's list.
 * @param c   The canvas.
 * @param i   The row's index in the list, from 0.
 * @param key The position.
 */
static void draw_end_row(gfx_canvas_t *c, int i, plane_key_t key)
{
    const plane_t *p = plane_ctl_plane();
    const gfx_rect_t r = pb_end_row(i);
    const bool again = !gfx_rect_empty(pl_rect(PLANE_C_AGAIN, (int)key));
    const int right = r.x + r.w - (again ? 136 : 10);
    char name[48], cut[48], line[80];
    gfx_color_t ink = UI_TEXT;
    const char *v = verdict(&p->pos[key], &ink);
    const int vw = gfx_text_width(UI_FONT_BAND, v, 1);
    ui_card(c, r, UI_PANEL);
    pl_state_sign(c, r.x + 15, r.y + 13, ink);
    ui_name_cut(pl_pos_name(p, key, name, sizeof(name)),
                (right - vw - 10 - r.x - 30) / 10, cut, sizeof(cut));
    pb_line(c, r.x + 30, r.y + 3, right - vw - 10 - r.x - 30, cut,
            UI_FONT_BAND, UI_TEXT);
    gfx_text(c, right - vw, r.y + 3, v, UI_FONT_BAND, ink, 1);
    end_line(key, line, sizeof(line));
    pb_line(c, r.x + 30, r.y + 23, right - r.x - 30, line, UI_FONT_BAND,
            UI_TEXT_DIM);
    button(c, PLANE_C_AGAIN, (int)key, true, false);
}

/** @brief The END: the list, and the plane with its results beside it where
 *         the list leaves half the page.
 * @param c The canvas.
 */
static void draw_end(gfx_canvas_t *c)
{
    const plane_t *p = plane_ctl_plane();
    plane_key_t keys[PLANE_SHOWN_MAX];
    const size_t n = plane_list(p, keys);
    unsigned count[PLANE_STATE_COUNT] = { 0u };
    for (size_t i = 0u; i < n; ++i) {
        const plane_pos_t *pos = &p->pos[keys[i]];
        if (pos->servo[0] != '\0') {
            ++count[pos->state];
        }
        draw_end_row(c, (int)i, keys[i]);
    }
    if (n <= (size_t)PB_END_ROWS) {
        const gfx_rect_t a = pb_end_row(PB_END_ROWS);
        const gfx_rect_t box = gfx_rect_make(a.x, a.y, a.w,
                                             PL_Y + PL_CH - a.y);
        ui_card(c, box, UI_PANEL_SUNK);
        pl_draw_small(c, gfx_rect_make(box.x + 8, box.y + 8, box.w - 16,
                                       box.h - 16));
    }
    char head[96];
    const unsigned open = pb_still_open();
    (void)snprintf(head, sizeof(head), TR(PB_STILL_OPEN), (unsigned)p->batch,
                   open);
    pb_line(c, PL_X + 4, PL_Y - 4, 700, open > 0u ? head : TR(PB_DONE),
            UI_FONT_BODY, open > 0u ? UI_WARN : UI_ACCENT);
    if (p->run == (uint8_t)PLANE_RUN_LIMIT_RUN
        && !plane_ctl_batch()->writes) {
        (void)snprintf(head, sizeof(head), TR(PB_COUNTS_SEARCH),
                       count[PLANE_FREE], count[PLANE_BINDS],
                       count[PLANE_FAILED], count[PLANE_SKIPPED],
                       count[PLANE_OPEN]);
    } else {
        (void)snprintf(head, sizeof(head), TR(PB_COUNTS_RUN),
                       count[PLANE_PASSED], count[PLANE_FAILED],
                       count[PLANE_SKIPPED], count[PLANE_OPEN]);
    }
    pb_line(c, PL_X + 4, PL_Y + 18, 700, head, UI_FONT_BAND, UI_TEXT);
}

/**
 * @brief The footer's name: the plane, the batch and its run.
 * @param c The canvas.
 */
static void draw_foot(gfx_canvas_t *c)
{
    char name[FM_NAME_BUF], line[48], buf[32];
    const plane_t *p = plane_ctl_plane();
    ui_name_cut(plane_ctl_name(), 24, name, sizeof(name));
    (void)snprintf(line, sizeof(line), TR(PB_FOOT), (unsigned)p->batch,
                   pb_label(PLANE_C_RUN, p->run, buf, sizeof(buf)));
    const bool card = plane_ctl_mounted();
    ui_footer_name(c, ui_footer_rect(UI_FOOTER_NAME), name,
                   card ? line : TR(PL_NO_CARD), !card);
}

void pb_draw_batch(gfx_canvas_t *c)
{
    draw_foot(c);
    if (pb.b.step == (uint8_t)PLANE_STEP_END) {
        if (ps_shows()) {
            ps_draw(c);
        } else {
            draw_end(c);
            ps_draw_views(c);
        }
        if (!gfx_rect_empty(pl_rect(PLANE_C_SUM_BACK, 0))) {
            return;
        }
        button(c, PLANE_C_SAVE_AGAIN, 0, true, false);
        const bool on = !gfx_rect_empty(pl_rect(PLANE_C_GO_ON, 0));
        button(c, PLANE_C_GO_ON, 0, true, true);
        pl_button(c, PLANE_C_DONE, 0, TR(PL_DONE), true, !on);
        return;
    }
    /* The row before the first servo is about all of them. */
    pl_draw_art(c, (pb.b.all && pb.b.step == (uint8_t)PLANE_STEP_CENTER
                    && !pb_center_one())
                       ? PLANE_K_NONE : pb.b.key);
    ui_card(c, gfx_rect_make(PL_RX, PL_Y, PL_RW, PL_CH), UI_PANEL);
    if (pb_node_accept()) {
        pb_draw_accept(c);
        return;
    }
    if (pb.fine.page != (uint8_t)PLANE_FINE_NONE) {
        pf_draw(c, &pb.fine);
        return;
    }
    switch ((plane_step_t)pb.b.step) {
    case PLANE_STEP_WIRE:      draw_wire(c);    break;
    case PLANE_STEP_CENTER:    draw_center(c);  break;
    case PLANE_STEP_CENTERING:
    case PLANE_STEP_FINING:
    case PLANE_STEP_RUNNING:   draw_running(c); break;
    case PLANE_STEP_FINE:      break;   /* its page comes with the frame */
    case PLANE_STEP_READY:     draw_ready(c);   break;
    case PLANE_STEP_RESULT:    draw_result(c);  break;
    default:                   draw_by_hand(c); break;
    }
}
