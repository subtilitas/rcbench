/**
 * @file
 * @brief OUTPUTS with two boards: the board switch in every view, and the
 *        node view's drawing and touch.  See outputs_node.h.
 *
 * The node view keeps the grid view's left column (outputs_grid_layout.h):
 * PROTOCOL and its list's face, the count, the channels a pin carries, the
 * reason in two lines, the switch, LAST WRITE.  Right of it S1 to S9 in
 * three rows of three, 225 x 156px each, 8px apart, from x 324 and y 8: the
 * tick box and the output's name in 20 x 36, its GPIO, its port's power
 * tag and what holds it, each a line of 10 x 20.
 *
 * SPDX-License-Identifier: MIT
 */

#include "outputs_node_int.h"

#include <stdio.h>
#include <string.h>

#include "link_pages_outputs.h"
#include "outputs_grid_layout.h"
#include "settings.h"
#include "srvn_model.h"
#include "ui_widgets.h"
#include "wireless_srv.h"

/** @brief The node grid: three rows of three. */
#define N_COLS   3
#define N_ROWS   3   /**< Rows of cells. */
#define N_GAP    8   /**< Between cells, px. */
/** @brief A cell's width: 225px. */
#define N_CELL_W ((GRID_W - (N_COLS - 1) * N_GAP) / N_COLS)
/** @brief A cell's height: 156px. */
#define N_CELL_H ((OU_FOOT - GRID_Y - (N_ROWS - 1) * N_GAP) / N_ROWS)
#define N_PAD    10  /**< The box and the lines from the cell's edge. */
#define N_BOX    28  /**< The tick box, px. */
#define N_GPIO_Y 50  /**< The GPIO's line in the cell. */
#define N_TAG_Y  80  /**< The power tag's line. */
#define N_HOLD_Y 110 /**< What holds the pin. */

_Static_assert(N_HOLD_Y + 20 + 8 <= N_CELL_H, "a cell's last line fits it");
_Static_assert(N_PAD + 21 * OU_CELL <= N_CELL_W,
               "a cell's line holds 21 cells of the label face");

/* ------------------------------------------------------------ geometry */

gfx_rect_t outputs_node_face_rect(void)
{
    return gfx_rect_make(COL_X, DD_Y, COL_W, DD_H);
}

/** @brief The open list.  @return its rect */
static gfx_rect_t pop(void)
{
    return gfx_rect_make(POP_X, POP_Y, POP_W,
                         ON_LIST_ROWS * POP_ROW + 8);
}

_Static_assert(POP_Y + ON_LIST_ROWS * POP_ROW + 8 + 4 <= OU_FOOT,
               "the node view's open list ends above the alert strip");

gfx_rect_t outputs_node_row_rect(int i)
{
    return gfx_rect_make(POP_X + 4, POP_Y + 4 + i * POP_ROW, POP_W - 8,
                         POP_ROW);
}

gfx_rect_t outputs_node_cell_rect(unsigned k)
{
    const int i = (int)k - 1;
    return gfx_rect_make(GRID_X + (i % N_COLS) * (N_CELL_W + N_GAP),
                         GRID_Y + (i / N_COLS) * (N_CELL_H + N_GAP),
                         N_CELL_W, N_CELL_H);
}

/**
 * @brief Whether (@p x, @p y) lies in @p r.
 * @return true when (@p x, @p y) lies in @p r
 * @param r the rectangle; its right and bottom edges are outside
 * @param x the column
 * @param y the line
 */
static bool inside(gfx_rect_t r, int x, int y)
{
    return x >= r.x && x < r.x + r.w && y >= r.y && y < r.y + r.h;
}

gfx_rect_t outputs_node_sw_rect(bool board)
{
    /* The grid view's PROG PORT entry fills its left column to the foot. */
    if (!outputs_node_available()
        || (!board && !outputs_node_shown()
            && outputs_screen_port_shown() >= 0)) {
        return gfx_rect_make(0, 0, 0, 0);
    }
    return board ? gfx_rect_make(OB_CLR_X, OB_SW_Y, OB_CLR_W, OB_SW_H)
                 : gfx_rect_make(COL_X, OU_SW_Y, COL_W, OU_SW_H);
}

int outputs_node_board_foot(void)
{
    return outputs_node_available() ? OB_SW_Y - 8 : OU_FOOT;
}

/**
 * @brief Segment @p i of the switch: 0 BENCH IOMCU, 1 SERVO NODE.
 * @param board true for the board view
 * @param i     the segment
 * @return its rect
 */
static gfx_rect_t seg(bool board, int i)
{
    const gfx_rect_t r = outputs_node_sw_rect(board);
    if (board) {
        return gfx_rect_make(r.x, r.y + i * (OB_SW_SEG + 4), r.w, OB_SW_SEG);
    }
    const int w = (r.w - OU_SW_GAP) / 2;
    return gfx_rect_make(r.x + i * (w + OU_SW_GAP), r.y, w, r.h);
}

/* -------------------------------------------------------------- switch */

bool outputs_node_sw_event(const touch_event_t *evt, bool board)
{
    if (evt == NULL) {
        return false;
    }
    const int x = evt->point.x, y = evt->point.y;
    if (evt->type == TOUCH_EVENT_DOWN) {
        if (outputs_node_sw_rect(board).w == 0) {
            return false;
        }
        for (int i = 0; i < 2; ++i) {
            if (inside(seg(board, i), x, y)) {
                if (ui_press_down(&on_s.sw, evt, i)) {
                    ++on_s.sw_gen;
                }
                return true;
            }
        }
        return false;
    }
    /* Only the contact that pressed the switch: another finger's moves and
     * releases are the view's. */
    if (!ui_press_mine(&on_s.sw, evt)) {
        return false;
    }
    if (evt->type == TOUCH_EVENT_UP) {
        const int i = ui_press_up(&on_s.sw);
        ++on_s.sw_gen;
        if (touch_event_is_tap_up(evt) && inside(seg(board, i), x, y)) {
            outputs_node_show(i == 1);
        }
    }
    return true;
}

void outputs_node_sw_cancel(void)
{
    if (on_s.sw.down) {
        ui_press_drop(&on_s.sw);
        ++on_s.sw_gen;
    }
}

void outputs_node_sw_draw(gfx_canvas_t *c, bool board)
{
    if (outputs_node_sw_rect(board).w == 0) {
        return;
    }
    const bool node = outputs_node_shown();
    for (int i = 0; i < 2; ++i) {
        const gfx_rect_t r = seg(board, i);
        const bool on = (i == 1) == node;
        const bool down = ui_press_on(&on_s.sw, i);
        gfx_fill_chamfer_rect_ex(c, r.x, r.y, r.w, r.h, 8, 0, 8, 0,
                                 (down || on) ? UI_PANEL_HI : UI_PANEL);
        gfx_draw_chamfer_rect_ex(c, r.x, r.y, r.w, r.h, 8, 0, 8, 0,
                                 on ? UI_ACCENT : UI_EDGE);
        const char *name = (i == 1) ? TR(OUT_SW_NODE) : TR(OUT_SW_BENCH);
        unsigned bound = 0u, pins = 0u;
        outputs_node_counts(i == 1, &bound, &pins);
        char count[24];
        snprintf(count, sizeof(count), TR(OUT_SW_COUNT), bound, pins);
        const int top = r.y + (r.h - 20 - 4 - 16) / 2;
        const int nw = gfx_text_width(OU_FONT_LABEL, name, 1);
        const int cw = gfx_text_width(OU_FONT_FINE, count, 1);
        gfx_text(c, r.x + (r.w - nw) / 2, top, name, OU_FONT_LABEL,
                 on ? UI_ACCENT : UI_TEXT, 1);
        gfx_text(c, r.x + (r.w - cw) / 2, top + 24, count, OU_FONT_FINE,
                 UI_TEXT_DIM, 1);
    }
}

/* --------------------------------------------------------------- input */

/** @brief The protocol selected.  @return its entry */
static const outbind_proto_t *chosen(void)
{
    return &outbind_protos()[(on_s.bind.proto < OUTBIND_PROTOS)
                                 ? on_s.bind.proto : 0u];
}

/** @brief The node view's event.  @param evt the event */
static void event(const touch_event_t *evt)
{
    if (evt == NULL || (!on_s.open && outputs_node_sw_event(evt, false))) {
        return;
    }
    const int x = evt->point.x, y = evt->point.y;
    if (evt->type == TOUCH_EVENT_DOWN) {
        if (ui_press_taken(&on_s.press, evt)) {
            return;             /* one press at a time */
        }
        on_touched();
        if (on_s.open) {
            for (int i = 0; i < ON_LIST_ROWS; ++i) {
                if (inside(outputs_node_row_rect(i), x, y)) {
                    (void)ui_press_down(&on_s.press, evt, ON_HIT_POP);
                    on_s.hit_index = i;
                    return;
                }
            }
            /* A press anywhere else closes it without choosing. */
            on_s.open = false;
            ui_press_drop(&on_s.press);
            return;
        }
        if (inside(outputs_node_face_rect(), x, y)) {
            (void)ui_press_down(&on_s.press, evt, ON_HIT_DD);
            return;
        }
        for (unsigned k = 1u; k <= OUTPUTS_NODE_CELLS; ++k) {
            if (on_cell_index(k) >= 0 && inside(outputs_node_cell_rect(k), x, y)) {
                (void)ui_press_down(&on_s.press, evt, ON_HIT_CELL);
                on_s.hit_index = (int)k;
                return;
            }
        }
        return;
    }
    if (evt->type != TOUCH_EVENT_UP || !ui_press_mine(&on_s.press, evt)) {
        return;
    }
    const int kind = ui_press_up(&on_s.press), index = on_s.hit_index;
    on_touched();
    if (!touch_event_is_tap_up(evt)) {
        return;
    }
    if (kind == ON_HIT_DD && inside(outputs_node_face_rect(), x, y)) {
        on_s.open = true;
    } else if (kind == ON_HIT_POP && inside(outputs_node_row_rect(index), x, y)) {
        on_s.open = false;
        if (index == ON_ROW_PORT) {
            outputs_node_select_port();
        } else {
            outputs_node_select((uint8_t)index);
        }
    } else if (kind == ON_HIT_CELL && inside(outputs_node_cell_rect((unsigned)index), x, y)) {
        (void)outputs_node_tap((unsigned)index);
    }
}

/* -------------------------------------------------------------- render */

/** @brief Draws the left column.  @param c the canvas */
static void draw_left(gfx_canvas_t *c)
{
    const outbind_proto_t *p = chosen();
    gfx_text(c, COL_X, COL_Y, TR(OUT_PROTOCOL), OU_FONT_LABEL, UI_TEXT_FAINT,
             1);
    ui_choice_face(c, outputs_node_face_rect(),
                   on_s.port_sel ? TR(OUT_PROG_PORT)
                                 : outputs_proto_name((uint8_t)(p - outbind_protos())),
                   ui_press_on(&on_s.press, ON_HIT_DD), on_s.open);
    char buf[96];
    if (on_s.port_sel) {
        snprintf(buf, sizeof(buf), TR(OUT_PINS_OF), on_ports_used(),
                 (unsigned)on_s.port_n);
        gfx_text(c, COL_X, COUNT_Y, buf, OU_FONT_LABEL, UI_TEXT_DIM, 1);
    } else if (p->max_pins != 0u) {
        const uint8_t cap = (p->max_pins < LINK_OUT_SLOTS) ? p->max_pins
                                                           : (uint8_t)LINK_OUT_SLOTS;
        snprintf(buf, sizeof(buf), TR(OUT_PINS_OF),
                 (unsigned)outbind_chosen(&on_s.bind), (unsigned)cap);
        gfx_text(c, COL_X, COUNT_Y, buf, OU_FONT_LABEL, UI_TEXT_DIM, 1);
    }
    if (p->channels > 1u) {
        snprintf(buf, sizeof(buf), TR(OUT_CHANNELS_ON_PIN),
                 (unsigned)p->channels);
        gfx_text(c, COL_X, CHAN_Y, buf, OU_FONT_LABEL, UI_TEXT_FAINT, 1);
    }
    if (outputs_node_reason(buf, sizeof(buf))) {
        (void)outputs_wrap(c, gfx_rect_make(COL_X, REASON_Y, COL_W, 20),
                           OU_LINE, buf, 2, OU_FONT_LABEL, UI_WARN, false);
    }
    outputs_node_sw_draw(c, false);
    const char *word = on_s.writing ? TR(OUT_NODE_WRITING)
                                    : outputs_result_word(on_s.result);
    const gfx_color_t ink = on_s.writing ? UI_WARN
                                         : outputs_result_ink(on_s.result);
    const int lines = outputs_wrap(NULL, gfx_rect_make(COL_X, 0, COL_W, 36),
                                   RESULT_PITCH, word, 2, OU_FONT_HEAD, ink,
                                   false);
    const int ry = RESULT_Y + (2 - lines) * RESULT_PITCH;
    gfx_text(c, COL_X, ry - LAST_ABOVE, TR(OUT_LAST_WRITE), OU_FONT_LABEL,
             UI_TEXT_FAINT, 1);
    (void)outputs_wrap(c, gfx_rect_make(COL_X, ry, COL_W, 36), RESULT_PITCH,
                       word, 2, OU_FONT_HEAD, ink, false);
}

/** @brief Draws S @p k's cell.  @param c the canvas  @param k 1 to 9 */
static void draw_cell(gfx_canvas_t *c, unsigned k)
{
    const gfx_rect_t r = outputs_node_cell_rect(k);
    char line[32];
    const outputs_cell_t st = outputs_node_cell(k, line, sizeof(line));
    const bool live = on_editable();
    const bool on = st == OUTPUTS_CELL_TICKED;
    const bool down = ui_press_on(&on_s.press, ON_HIT_CELL)
                      && on_s.hit_index == (int)k;
    const bool lit = live && on;
    gfx_fill_chamfer_rect_ex(c, r.x, r.y, r.w, r.h, 8, 0, 8, 0,
                             down ? UI_PANEL_HI : UI_PANEL);
    gfx_draw_chamfer_rect_ex(c, r.x, r.y, r.w, r.h, 8, 0, 8, 0,
                             lit ? UI_ACCENT : UI_EDGE);
    const int bx = r.x + N_PAD, by = r.y + N_PAD + 2;
    const bool can = live && st == OUTPUTS_CELL_FREE
                     && (on_s.port_sel
                             ? on_ports_used() < on_s.port_n
                             : outbind_can_add(&on_s.bind,
                                               (uint8_t)on_cell_index(k)));
    const bool reserved = st == OUTPUTS_CELL_RESERVED;
    gfx_draw_chamfer_rect_ex(c, bx, by, N_BOX, N_BOX, 4, 0, 4, 0,
                             reserved ? UI_DANGER
                                      : (lit || can) ? UI_ACCENT : UI_EDGE_HI);
    if (lit) {
        gfx_fill_chamfer_rect_ex(c, bx + 6, by + 6, N_BOX - 12, N_BOX - 12,
                                 3, 0, 3, 0, UI_ACCENT);
    } else if (on || st == OUTPUTS_CELL_HELD) {
        gfx_fill_chamfer_rect_ex(c, bx + 6, by + 6, N_BOX - 12, N_BOX - 12,
                                 3, 0, 3, 0, UI_EDGE_HI);
    } else if (reserved) {
        for (int i = 6; i < N_BOX - 6; ++i) {
            gfx_fill_rect(c, bx + i, by + i, 2, 2, UI_DANGER);
        }
    }
    char name[8];
    snprintf(name, sizeof(name), "S%u", k);
    gfx_text(c, bx + N_BOX + 12, r.y + 6, name, OU_FONT_HEAD,
             (lit || can) ? UI_TEXT : UI_TEXT_DIM, 1);
    /* The GPIO, the port's power and what holds the pin, a line each. */
    char gpio[16];
    const int i = on_cell_index(k);
    snprintf(gpio, sizeof(gpio), "GPIO %u",
             (unsigned)outbind_pins(on_s.bind.board)[i].gpio);
    gfx_text(c, r.x + N_PAD, r.y + N_GPIO_Y, gpio, OU_FONT_LABEL,
             UI_TEXT_FAINT, 1);
    gfx_color_t ink;
    const char *tag = outputs_node_port_tag(k, &ink);
    if (srvn_port_live(wireless_srv_view(), k - 1u)) {
        (void)ui_text_on(c, r.x + N_PAD, r.y + N_TAG_Y, tag, OU_FONT_LABEL);
    } else {
        gfx_text(c, r.x + N_PAD, r.y + N_TAG_Y, tag, OU_FONT_LABEL, ink, 1);
    }
    if (st == OUTPUTS_CELL_HELD || reserved || (on && on_s.port_sel)) {
        gfx_text(c, r.x + N_PAD, r.y + N_HOLD_Y, line, OU_FONT_LABEL,
                 reserved ? UI_DANGER : UI_TEXT, 1);
    }
}

/** @brief Draws the open list.  @param c the canvas */
static void draw_popup(gfx_canvas_t *c)
{
    ui_choice_list(c, pop());
    for (int i = 0; i < ON_LIST_ROWS; ++i) {
        const bool port = i == ON_ROW_PORT;
        ui_choice_row(c, outputs_node_row_rect(i),
                      port ? TR(OUT_PROG_PORT) : outputs_proto_name((uint8_t)i),
                      port ? on_s.port_sel
                           : !on_s.port_sel && &outbind_protos()[i] == chosen(),
                      ui_press_on(&on_s.press, ON_HIT_POP)
                          && on_s.hit_index == i);
    }
}

/**
 * @brief What the node view shows from outside itself: the port tags, the
 *        gates and the switch, folded into one number (FNV-1a).  A change
 *        of it repaints.
 * @return the number
 */
static uint32_t outside_key(void)
{
    uint32_t h = 2166136261u;
    for (unsigned k = 1u; k <= OUTPUTS_NODE_CELLS; ++k) {
        gfx_color_t ink;
        const char *tag = outputs_node_port_tag(k, &ink);
        h = (h ^ (uint32_t)(uintptr_t)tag) * 16777619u;
        h = (h ^ (uint32_t)ink) * 16777619u;
    }
    h = (h ^ outputs_node_sw_revision()) * 16777619u;
    h = (h ^ (on_s.session ? 1u : 0u)) * 16777619u;
    return (h ^ (srvn_armed(wireless_srv_view()) ? 1u : 0u)) * 16777619u;
}

/**
 * @brief Draws the node view.
 * @param c the canvas
 * @param buffer_index the frame buffer
 */
static void render(gfx_canvas_t *c, int buffer_index)
{
    const uint32_t key = outside_key();
    if (key != on_s.key) {
        on_s.key = key;
        on_touched();
    }
    const uint32_t rev = on_s.gen + outputs_node_sw_revision();
    const bool cached = buffer_index >= 0 && buffer_index < 3;
    if (cached && on_s.chrome_valid[buffer_index] && on_s.drawn_gen == rev) {
        return;
    }
    gfx_fill_rect(c, 0, 0, c->width, c->height, UI_BG);
    draw_left(c);
    for (unsigned k = 1u; k <= OUTPUTS_NODE_CELLS; ++k) {
        if (on_cell_index(k) >= 0) {
            draw_cell(c, k);
        }
    }
    if (on_s.open) {
        draw_popup(c);
    }
    if (cached) {
        for (int i = 0; i < 3; ++i) {
            on_s.chrome_valid[i] = (i == buffer_index);
        }
        on_s.drawn_gen = rev;
    }
}

void outputs_node_invalidate(void)
{
    memset(on_s.chrome_valid, 0, sizeof(on_s.chrome_valid));
}

/** @brief The list closes and a press drops.  */
static void leave(void)
{
    on_s.open = false;
    ui_press_drop(&on_s.press);
    outputs_node_sw_cancel();
    on_touched();
}

/** @brief Touch events went missing: the press under way is dropped. */
static void cancel(void)
{
    ui_press_drop(&on_s.press);
    outputs_node_sw_cancel();
    outputs_node_invalidate();
}

/**
 * @brief The home tag closes an open list; with none it leaves.
 * @return true when it closed one
 */
static bool back(void)
{
    if (!on_s.open) {
        return false;
    }
    on_s.open = false;
    ui_press_drop(&on_s.press);
    on_touched();
    return true;
}

/** @brief ui_screen_t's covered: the list.  @return true while open */
static bool covered(void) { return on_s.open; }

/** @brief The node view's hooks (outputs_view.c drives them). */
static const ui_screen_t s_node_screen = {
    .covered = covered,
    .title   = "OUTPUTS",
    .reset   = outputs_node_reset,
    .leave   = leave,
    .event   = event,
    .cancel  = cancel,
    .render  = render,
    .back    = back,
    .invalidate = outputs_node_invalidate,
};

const ui_screen_t *outputs_node_screen(void) { return &s_node_screen; }
