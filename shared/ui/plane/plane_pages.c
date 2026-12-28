/**
 * @file
 * @brief The PLANE screen's pages LIST, TYPE, SETUP and ANGLES drawn, and
 *        what every page shares.  See plane_int.h.
 *
 * SPDX-License-Identifier: MIT
 */

#include "plane_int.h"

#include <stdio.h>
#include <string.h>

#include "plane_art.h"
#include "plane_batch_int.h"
#include "plane_sum_int.h"
#include "ui_cats.h"
#include "ui_theme.h"
#include "ui_wrap.h"

/** @brief The cells of 12px between the footer's slot's edges. */
#define NAME_CELLS 24

void pl_button(gfx_canvas_t *c, plane_ctl_id_t id, int arg, const char *text,
               bool on, bool go)
{
    const gfx_rect_t r = pl_rect(id, arg);
    if (gfx_rect_empty(r)) {
        return;
    }
    const gfx_font_t *f = ui_button_face(text, r.w, r.h, 6, UI_FONT_BODY,
                                         UI_FONT_BAND);
    ui_button_font(c, r, text, go ? UI_ACCENT : UI_PANEL_HI, pl_pressed(id, arg), on, f);
}

/**
 * @brief Text at a place, in one line, cut at @p w.
 * @param c the canvas
 * @param x its left edge, body pixels
 * @param y its top line, body pixels
 * @param w the width it is cut to, px
 * @param t the text
 * @param f the font
 * @param ink its colour
 */
static void text_at(gfx_canvas_t *c, int x, int y, int w, const char *t,
                    const gfx_font_t *f, gfx_color_t ink)
{
    gfx_text_in(c, gfx_rect_make(x, y, w, gfx_text_height(f, 1)), t, f, ink,
                1, GFX_ALIGN_LEFT);
}

/**
 * @brief Text broken at spaces into rows.
 * @param c the canvas
 * @param x its left edge, body pixels
 * @param y its first row's top, body pixels
 * @param w its width, px
 * @param rows the most rows; the rest is not drawn
 * @param t the text
 * @param ink its colour
 * @return The rows.
 */
static int para(gfx_canvas_t *c, int x, int y, int w, int rows, const char *t,
                gfx_color_t ink)
{
    const int cells = w / gfx_text_width(UI_FONT_BAND, "M", 1);
    int n = 0;
    while (*t != '\0' && n < rows) {
        const size_t len = ui_wrap_len(t, cells);
        char row[128];
        (void)snprintf(row, sizeof(row), "%.*s", (int)len, t);
        gfx_text(c, x, y + n * 24, row, UI_FONT_BAND, ink, 1);
        t += len;
        t += (*t == ' ') ? 1 : 0;
        ++n;
    }
    return n;
}

void pl_footer_name(gfx_canvas_t *c)
{
    const plane_t *p = plane_ctl_plane();
    plane_key_t keys[PLANE_SHOWN_MAX];
    const size_t n = plane_list(p, keys);
    unsigned set = 0u;
    for (size_t i = 0u; i < n; ++i) {
        set += plane_pos(p, keys[i])->servo[0] != '\0' ? 1u : 0u;
    }
    char name[FM_NAME_BUF + 2], line[48];
    /* The star: the plane differs from its file. */
    const size_t star = plane_ctl_dirty() && !plane_ctl_fresh()
                            ? sizeof(UI_STAR) - 1u : 0u;
    memcpy(name, UI_STAR, sizeof(UI_STAR));
    ui_name_cut(plane_ctl_name(), NAME_CELLS - (int)star, name + star,
                sizeof(name) - star);
    (void)snprintf(line, sizeof(line), TR(PL_SERVOS_SET), set, (unsigned)n);
    const bool card = plane_ctl_mounted();
    ui_footer_name(c, ui_footer_rect(UI_FOOTER_NAME),
                   (plane_ctl_name()[0] != '\0') ? name : TR(PL_NEW),
                   card ? line : TR(PL_NO_CARD), !card);
}

/* ------------------------------------------------------------------ LIST */

/**
 * @brief A plane's row.
 * @param c the canvas
 * @param row the row on the page, from 0
 * @param e the plane; one whose file is refused shows why
 */
static void draw_row(gfx_canvas_t *c, int row, const plane_entry_t *e)
{
    const gfx_rect_t r = pl_rect(PLANE_C_ROW, row);
    const bool bad = e->err != (uint8_t)PLANE_FILE_OK;
    ui_key_face(c, r, pl_pressed(PLANE_C_ROW, row) ? UI_PANEL_HI : UI_PANEL,
                UI_EDGE);
    char name[FM_NAME_BUF], line[96], work[48];
    ui_name_cut(e->name, 50, name, sizeof(name));
    text_at(c, r.x + 16, r.y + 8, r.w - 32, name, UI_FONT_BODY,
            bad ? UI_TEXT_DIM : UI_TEXT);
    if (bad) {
        text_at(c, r.x + 16, r.y + 36, r.w - 32,
                pl_file_text((plane_file_err_t)e->err, e->line, line,
                             sizeof(line)), UI_FONT_BAND, UI_DANGER);
        return;
    }
    (void)snprintf(work, sizeof(work), TR(PL_SERVOS_SET),
                   (unsigned)e->servos, (unsigned)e->positions);
    (void)snprintf(line, sizeof(line), "%s, %s, ",
                   pl_type_name((plane_type_t)e->type), work);
    const int used = gfx_text_cells(line), cells = (r.w - 32) / 10;
    const char *where = !e->on_node ? TR(PL_BENCH)
                        : (e->node[0] != '\0') ? e->node : TR(PL_NODE);
    char cut[PLANE_NODE_NAME_SIZE];
    ui_name_cut(where, (cells - used > 8) ? cells - used : 8, cut,
                sizeof(cut));
    const size_t at = strlen(line);
    (void)snprintf(line + at, sizeof(line) - at, "%s", cut);
    text_at(c, r.x + 16, r.y + 36, r.w - 32, line, UI_FONT_BAND,
            UI_TEXT_DIM);
}

/**
 * @brief What LIST says without a row.
 * @param c the canvas
 */
static void list_empty(gfx_canvas_t *c)
{
    if (plane_ctl_list_state() != PLANE_LIST_READY) {
        text_at(c, PL_X + 6, PL_ROW_Y + 8, PL_LW - 20, TR(PL_READING),
                UI_FONT_BODY, UI_TEXT_DIM);
        return;
    }
    const uint8_t code = plane_ctl_list_code();
    if (code == (uint8_t)PLANE_ST_OK) {
        text_at(c, PL_X + 6, PL_ROW_Y + 8, PL_LW - 20, TR(PL_NONE),
                UI_FONT_BODY, UI_TEXT);
        return;
    }
    const bool none = code == (uint8_t)PLANE_ST_NO_CARD;
    text_at(c, PL_X + 6, PL_ROW_Y + 8, PL_LW - 20,
            none ? TR(PL_NO_CARD) : pl_store_text((plane_st_t)code),
            UI_FONT_BODY, UI_WARN);
    if (none) {
        (void)para(c, PL_X + 6, PL_ROW_Y + 44, PL_LW - 20, 2,
                   TR(PL_NO_CARD_WHY), UI_TEXT_DIM);
    }
}

/** @brief Where a cat may stand while the list is empty: on the floor of the
 *         right column, under NEW PLANE's text. */
static const ui_cat_spot_t k_spot[] = {
    { UI_CAT_SPOT_PICKER_RIGHT, PL_RX + PL_RW, UI_FOOTER_FLOOR,
      UI_CAT_FROM_RIGHT },
};

/**
 * @brief Whether a cat's box is under the column's text.
 * @param r the cat's box, body pixels
 * @return true when it covers none of it
 */
static bool cat_clear(gfx_rect_t r)
{
    return r.y > PL_ROW_Y + PL_ROW_H + 16 + 5 * 24 && r.x >= PL_RX;
}

/**
 * @brief LIST: the planes of the page, the folders that are none, and the way
 *        to a new one.
 * @param c the canvas
 */
static void draw_list(gfx_canvas_t *c)
{
    uint8_t count = 0u;
    const plane_entry_t *e = plane_ctl_planes(&count);
    text_at(c, PL_X + 6, PL_Y + 2, PL_LW - 20, TR(PL_ON_CARD), UI_FONT_BODY,
            UI_ACCENT);
    const uint16_t odd = plane_ctl_list_odd();
    if (count == 0u) {
        list_empty(c);
        if (plane_ctl_list_state() == PLANE_LIST_READY && odd == 0u) {
            (void)ui_cats_draw(c, ui_cats_pick(k_spot, 1, cat_clear,
                                               pl_v.cat_roll), k_spot, 1);
        }
    }
    for (int i = 0; i < PL_ROWS && i < (int)count; ++i) {
        draw_row(c, i, &e[i]);
    }
    pl_button(c, PLANE_C_NEW, 0, TR(PL_NEW), plane_ctl_mounted(), false);
    int y = PL_ROW_Y + PL_ROW_H + 16;
    y += 24 * para(c, PL_RX, y, PL_RW, 5, TR(PL_NEW_WHY), UI_TEXT_DIM) + 12;
    if (odd > 0u) {
        char line[96];
        (void)snprintf(line, sizeof(line), TR(PL_ODD), (unsigned)odd);
        (void)para(c, PL_RX, y, PL_RW, 4, line, UI_WARN);
    }
    pl_button(c, PLANE_C_PREV, 0, TR(LOG_PREV), true, false);
    pl_button(c, PLANE_C_NEXT, 0, TR(LOG_NEXT), true, false);
    ui_footer_name(c, ui_footer_rect(UI_FOOTER_NAME), plane_screen_name(),
                   NULL, false);
}

/* ------------------------------------------------------------------ TYPE */

/** @brief The plane a type's tile draws: its default counts. */
static plane_t s_sample;

/**
 * @brief TYPE: a tile a type, each with its drawing.
 * @param c the canvas
 */
static void draw_types(gfx_canvas_t *c)
{
    for (int i = 0; i < (int)PLANE_TYPE_COUNT; ++i) {
        const gfx_rect_t r = pl_rect(PLANE_C_TYPE, i);
        ui_key_face(c, r, pl_pressed(PLANE_C_TYPE, i) ? UI_PANEL_HI : UI_PANEL,
                    UI_EDGE);
        (void)plane_init(&s_sample, (plane_type_t)i);
        if (i == (int)PLANE_SERVOS) {
            (void)plane_set_count(&s_sample, PLANE_ASK_SERVOS, 4u);
        }
        plane_art_draw(c, &s_sample,
                       gfx_rect_make(r.x + 60, r.y + 6, r.w - 120, 138),
                       PLANE_K_NONE);
        gfx_text_in(c, gfx_rect_make(r.x + 8, r.y + 148, r.w - 16, 24),
                    pl_type_name((plane_type_t)i), UI_FONT_BODY, UI_TEXT, 1,
                    GFX_ALIGN_CENTER);
        gfx_text_in(c, gfx_rect_make(r.x + 8, r.y + 176, r.w - 16, 20),
                    pl_type_line((plane_type_t)i), UI_FONT_BAND, UI_TEXT_DIM,
                    1, GFX_ALIGN_CENTER);
    }
    ui_footer_name(c, ui_footer_rect(UI_FOOTER_NAME), TR(PL_NEW),
                   TR(PL_CHOOSE_TYPE), false);
    pl_button(c, PLANE_C_CANCEL, 0, TR(EW_CANCEL), true, false);
}

/* ----------------------------------------------------------------- SETUP */

/**
 * @brief The dots of the drawing in a smaller box, without a tap.
 * @param c the canvas
 * @param box the drawing's box, body pixels
 */
static void small_dots(gfx_canvas_t *c, gfx_rect_t box)
{
    const plane_t *p = plane_ctl_plane();
    plane_key_t keys[PLANE_SHOWN_MAX];
    const size_t n = plane_list(p, keys);
    for (size_t i = 0u; i < n; ++i) {
        plane_spot_t s;
        if (plane_art_spot(p, keys[i], &s)) {
            int x = s.x, y = s.y;
            plane_art_map(box, &x, &y);
            gfx_fill_circle_aa(c, x, y, 12, UI_ACCENT);
            gfx_fill_circle_aa(c, x, y, 9, UI_PANEL_SUNK);
        }
    }
}

/**
 * @brief A label in the left column of SETUP's row @p row.
 * @param c the canvas
 * @param row the row, from 0
 * @param text the label
 */
static void setup_label(gfx_canvas_t *c, int row, const char *text)
{
    const gfx_rect_t r = pl_setup_row(row);
    text_at(c, r.x, r.y + 14, PL_LABEL_W - 6, text, UI_FONT_BAND,
            UI_TEXT_DIM);
}

/**
 * @brief SETUP's rows of counts.
 * @param c the canvas
 * @param row the first row, from 0
 * @return The next free row.
 */
static int setup_counts(gfx_canvas_t *c, int row)
{
    const plane_t *p = plane_ctl_plane();
    for (int a = 0; a < (int)PLANE_ASK_COUNT; ++a) {
        plane_range_t o;
        if (!plane_asks(p, (plane_ask_t)a)
            || !plane_ask((plane_type_t)p->type, (plane_ask_t)a, &o)) {
            continue;
        }
        setup_label(c, row++, pl_ask_name((plane_ask_t)a));
        for (unsigned k = o.min; k <= o.max; ++k) {
            const int arg = plane_count_arg((plane_ask_t)a, k);
            char buf[8];
            if (k == o.min) {
                ui_seg_trough(c, pl_rect(PLANE_C_COUNT, arg),
                              pl_rect(PLANE_C_COUNT,
                                      plane_count_arg((plane_ask_t)a, o.max)),
                              !pl_locked());
            }
            ui_seg(c, pl_rect(PLANE_C_COUNT, arg),
                   pl_ask_value((plane_ask_t)a, k, buf, sizeof(buf)),
                   p->count[a] == k, UI_ACCENT, pl_pressed(PLANE_C_COUNT, arg),
                   !pl_locked(), UI_FONT_BODY);
        }
    }
    return row;
}

/**
 * @brief SETUP: the name, the counts, the target, and the drawing beside them.
 * @param c the canvas
 */
static void draw_setup(gfx_canvas_t *c)
{
    const plane_t *p = plane_ctl_plane();
    const bool fresh = plane_ctl_fresh(), still = pl_locked();
    int row = 0;
    setup_label(c, row++, TR(PL_NAME));
    if (fresh) {
        const bool named = plane_ctl_name()[0] != '\0';
        const gfx_rect_t r = pl_rect(PLANE_C_NAME, 0);
        if (still) {
            ui_choice_face_locked(c, r, NULL);
        } else {
            ui_choice_face(c, r, NULL, pl_pressed(PLANE_C_NAME, 0), false);
        }
        text_at(c, r.x + 10, r.y + 14, r.w - 50,
                named ? plane_ctl_name() : TR(PL_NAME_TAP), UI_FONT_BAND,
                still ? UI_TEXT_FAINT : named ? UI_TEXT : UI_WARN);
    } else {
        pl_button(c, PLANE_C_RENAME, 0, TR(PL_RENAME), !still, false);
    }
    row = setup_counts(c, row);
    setup_label(c, row, TR(PL_TARGET));
    char buf[48];
    const gfx_rect_t t = pl_rect(PLANE_C_TARGET, 0);
    if (still) {
        ui_choice_face_locked(c, t, NULL);
    } else {
        ui_choice_face(c, t, NULL, pl_pressed(PLANE_C_TARGET, 0),
                       pl_v.pop == (uint8_t)PLANE_POP_TARGET);
    }
    text_at(c, t.x + 10, t.y + 14, t.w - 40,
            pl_target_text(p, buf, sizeof(buf)), UI_FONT_BAND,
            still ? UI_TEXT_FAINT : UI_TEXT);

    const gfx_rect_t card = gfx_rect_make(PL_X + PL_SET_W + 10, PL_Y,
                                          UI_PANEL_W - PL_SET_W - 30, PL_CH);
    ui_card(c, card, UI_PANEL_SUNK);
    ui_panel_header(c, card, pl_type_name((plane_type_t)p->type), UI_ACCENT);
    (void)snprintf(buf, sizeof(buf), TR(PL_COUNT_LINE),
                   (unsigned)plane_list(p, NULL));
    text_at(c, card.x + 14, card.y + 38, card.w - 28, buf, UI_FONT_BAND,
            UI_TEXT_DIM);
    const gfx_rect_t art = gfx_rect_make(card.x + 8, card.y + 62, card.w - 16,
                                         card.h - 70);
    plane_art_draw(c, p, art, PLANE_K_NONE);
    small_dots(c, art);

    pl_footer_name(c);
    if (fresh) {
        const bool busy = plane_ctl_saving();
        pl_button(c, PLANE_C_CANCEL, 0, TR(EW_CANCEL), !busy, false);
        pl_button(c, PLANE_C_CREATE, 0, busy ? TR(PL_CREATING)
                                             : TR(PL_CREATE),
                  !busy && plane_ctl_name()[0] != '\0', true);
    } else {
        pl_draw_delete(c);
        pl_button(c, PLANE_C_CREATE, 0, TR(PL_DONE), !still, false);
    }
}

/* ---------------------------------------------------------------- ANGLES */

/**
 * @brief ANGLES: a row per group.
 * @param c the canvas
 */
static void draw_angles(gfx_canvas_t *c)
{
    static const ui_text_id_t k_head[PLANE_CELLS] = {
        TX_PL_H_THROW, TX_COUNT, TX_PL_H_TOL, TX_PL_H_RESERVE,
        TX_PL_H_LENGTH,
    };
    const plane_t *p = plane_ctl_plane();
    const bool table = p->type == (uint8_t)PLANE_SERVOS;
    text_at(c, PL_X + 6, PL_Y, UI_PANEL_W - 40,
            table ? TR(PL_ANGLES_ONE) : TR(PL_ANGLES_TITLE), UI_FONT_BAND,
            UI_ACCENT);
    for (int k = 0; k < (int)PLANE_CELLS; ++k) {
        if (k_head[k] != TX_COUNT) {
            text_at(c, PL_GOAL_X + k * PL_GOAL_CP + 4, PL_Y + 24,
                    PL_GOAL_W, ui_tr(k_head[k]), UI_FONT_BAND, UI_TEXT_DIM);
        }
    }
    plane_group_t g[PLANE_GROUPS_MAX];
    const size_t n = plane_groups(p, g);
    for (size_t i = 0u; i < n; ++i) {
        const int y = PL_GOAL_Y + (int)i * PL_GOAL_P;
        char buf[32];
        const bool mine = g[i] == plane_group(pl_v.chosen);
        text_at(c, PL_X + 6, y + 16, PL_GOAL_X - PL_X - 12,
                pl_group_name(g[i], buf, sizeof(buf)), UI_FONT_BODY,
                mine ? UI_ACCENT : UI_TEXT);
        for (int k = 0; k < (int)PLANE_CELLS; ++k) {
            const int arg = plane_goal_arg(g[i], (plane_cell_t)k);
            const bool on = k <= (int)PLANE_CELL_DOWN
                            || plane_goals(p, g[i], NULL);
            ui_button_font(c, pl_rect(PLANE_C_GOAL, arg),
                           pl_cell_text(g[i], (plane_cell_t)k, buf,
                                        sizeof(buf)), UI_PANEL_HI,
                           pl_pressed(PLANE_C_GOAL, arg), on, UI_FONT_BAND);
        }
    }
    const int y = PL_GOAL_Y + (int)n * PL_GOAL_P + 6;
    (void)para(c, PL_X + 6, y, UI_PANEL_W - 40, 2, TR(PL_ANGLES_NOTE),
               UI_TEXT_DIM);
    pl_footer_name(c);
    pl_button(c, PLANE_C_DONE, 0, TR(PL_DONE), true, false);
    pl_draw_save(c);
}

void pl_draw_save(gfx_canvas_t *c)
{
    const bool dirty = plane_ctl_dirty(), busy = plane_ctl_saving();
    pl_button(c, PLANE_C_SAVE, 0, busy    ? TR(PL_CREATING)
                                  : dirty ? TR(SET_SAVE)
                                          : TR(SET_SAVED),
              dirty && !busy, true);
}

void pl_draw_page(gfx_canvas_t *c)
{
    gfx_clear(c, UI_BG);
    switch ((plane_page_t)pl_v.page) {
    case PLANE_PAGE_TYPE:   draw_types(c);    break;
    case PLANE_PAGE_SETUP:  draw_setup(c);    break;
    case PLANE_PAGE_PLANE:  pl_draw_plane(c); break;
    case PLANE_PAGE_ANGLES: draw_angles(c);   break;
    case PLANE_PAGE_RUNS:   pb_draw_runs(c);  break;
    case PLANE_PAGE_BATCH:  pb_draw_batch(c); break;
    case PLANE_PAGE_SUMMARY: ps_draw(c);      break;
    case PLANE_PAGE_LIST:
    default:                draw_list(c);     break;
    }
}
