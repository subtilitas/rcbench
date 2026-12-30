/**
 * @file
 * @brief Which controls of the PLANE screen show and where: one list, read
 *        by the drawing, the touches, the M5Stack Dial and the guide.  See
 *        plane_int.h.
 *
 * SPDX-License-Identifier: MIT
 */

#include "plane_int.h"

#include "plane_art.h"
#include "plane_batch_int.h"

/** @brief The list being filled. */
typedef struct {
    plane_part_t *out;  /**< where               */
    int           n;    /**< entries in it       */
} parts_t;

/**
 * @brief One control more.
 * @param p the list; a full one takes none
 * @param id the control
 * @param arg its argument, 0 without
 * @param r its rectangle, body pixels
 */
static void add(parts_t *p, plane_ctl_id_t id, int arg, gfx_rect_t r)
{
    if (p->n < PL_PARTS_MAX) {
        p->out[p->n++] = (plane_part_t){ .id = (uint8_t)id,
                                         .arg = (int16_t)arg, .r = r };
    }
}

gfx_rect_t pl_art_box(void)
{
    return gfx_rect_make(PL_ART_X, PL_ART_Y, PLANE_ART_W, PLANE_ART_H);
}

gfx_rect_t pl_setup_row(int i)
{
    return gfx_rect_make(PL_X, PL_Y + i * PL_SET_P, PL_SET_W, UI_BTN_H);
}

/* ------------------------------------------------------------- the pages */

/**
 * @brief LIST: a row a plane, NEW PLANE, and the page keys while there is
 *        another page.
 * @param p the list being filled
 */
static void list_parts(parts_t *p)
{
    uint8_t count = 0u;
    (void)plane_ctl_planes(&count);
    for (int i = 0; i < PL_ROWS && i < (int)count; ++i) {
        add(p, PLANE_C_ROW, i, gfx_rect_make(PL_X, PL_ROW_Y + i * PL_ROW_P,
                                             PL_LW - 10, PL_ROW_H));
    }
    add(p, PLANE_C_NEW, 0, gfx_rect_make(PL_RX, PL_ROW_Y, PL_RW, PL_ROW_H));
    if (plane_ctl_list_turns()) {
        const int w = (PL_RW - 8) / 2, y = UI_FOOTER_FLOOR - UI_BTN_H;
        add(p, PLANE_C_PREV, 0, gfx_rect_make(PL_RX, y, w, UI_BTN_H));
        add(p, PLANE_C_NEXT, 0, gfx_rect_make(PL_RX + w + 8, y, w, UI_BTN_H));
    }
}

/**
 * @brief TYPE: 3 tiles a row.
 * @param p the list being filled
 */
static void type_parts(parts_t *p)
{
    for (int i = 0; i < (int)PLANE_TYPE_COUNT; ++i) {
        add(p, PLANE_C_TYPE, i,
            gfx_rect_make(PL_X + (i % 3) * (PL_RW + 10),
                          PL_Y + (i / 3) * 218, PL_RW, 208));
    }
    add(p, PLANE_C_CANCEL, 0, ui_footer_rect(UI_FOOTER_SETTINGS));
}

/**
 * @brief SETUP: the name, a row per count, the target; of a saved plane
 *         RENAME in the name's row and DELETE in the footer.
 * @param p the list being filled
 */
static void setup_parts(parts_t *p)
{
    const plane_t *q = plane_ctl_plane();
    const int x = PL_X + PL_LABEL_W, w = PL_SET_W - PL_LABEL_W;
    int row = 0;
    const gfx_rect_t name = pl_setup_row(row++);
    add(p, plane_ctl_fresh() ? PLANE_C_NAME : PLANE_C_RENAME, 0,
        gfx_rect_make(x, name.y, w, name.h));
    for (int a = 0; a < (int)PLANE_ASK_COUNT; ++a) {
        plane_range_t o;
        if (!plane_asks(q, (plane_ask_t)a)
            || !plane_ask((plane_type_t)q->type, (plane_ask_t)a, &o)) {
            continue;
        }
        const gfx_rect_t r = pl_setup_row(row++);
        const int n = o.max - o.min + 1;
        const int bw = (a == (int)PLANE_ASK_TAIL) ? 84 : 50;
        for (int i = 0; i < n; ++i) {
            add(p, PLANE_C_COUNT,
                plane_count_arg((plane_ask_t)a, (unsigned)(o.min + i)),
                gfx_rect_make(x + i * (bw + 4), r.y, bw, r.h));
        }
    }
    const gfx_rect_t r = pl_setup_row(row);
    add(p, PLANE_C_TARGET, 0, gfx_rect_make(x, r.y, w, r.h));
    add(p, plane_ctl_fresh() ? PLANE_C_CANCEL : PLANE_C_DELETE, 0,
        ui_footer_rect(UI_FOOTER_HOLD));
    add(p, PLANE_C_CREATE, 0, ui_footer_rect(UI_FOOTER_SETTINGS));
}

/**
 * @brief The dots of the drawing.
 * @param p the list being filled
 */
static void dot_parts(parts_t *p)
{
    const plane_t *q = plane_ctl_plane();
    plane_key_t keys[PLANE_SHOWN_MAX];
    const size_t n = plane_list(q, keys);
    for (size_t i = 0u; i < n; ++i) {
        plane_spot_t s;
        if (plane_art_spot(q, keys[i], &s)) {
            /* The dot and 2px round it: 50 x 50px. */
            add(p, PLANE_C_DOT, (int)keys[i],
                gfx_rect_make(PL_ART_X + s.x - PLANE_ART_DOT - 2,
                              PL_ART_Y + s.y - PLANE_ART_DOT - 2,
                              2 * PLANE_ART_DOT + 4, 2 * PLANE_ART_DOT + 4));
        }
    }
}

/**
 * @brief PLANE: the dots and the chosen servo's card.
 * @param p the list being filled
 */
static void plane_parts(parts_t *p)
{
    const plane_t *q = plane_ctl_plane();
    dot_parts(p);
    add(p, PLANE_C_SURFACES, 0,
        gfx_rect_make(PL_X + PL_LW - 158, PL_Y + 8, 150, UI_BTN_H));
    const int x = PL_RX + 10, w = PL_RW - 20;
    plane_pos_info_t i;
    if (pl_v.scan) {
        add(p, PLANE_C_SCAN_END, 0,
            gfx_rect_make(x, PL_Y + PL_CH - 58, w, UI_BTN_H));
    } else if (plane_pos_info(q, pl_v.chosen, &i)) {
        const int bw = (w - 16) / 3;
        add(p, PLANE_C_SCAN, 0, gfx_rect_make(x, PL_Y + 96, bw, UI_BTN_H));
        add(p, PLANE_C_SELECT, 0,
            gfx_rect_make(x + bw + 8, PL_Y + 96, bw, UI_BTN_H));
        add(p, PLANE_C_TYPE_ID, 0,
            gfx_rect_make(x + 2 * (bw + 8), PL_Y + 96, bw, UI_BTN_H));
        add(p, PLANE_C_PORT, 0, gfx_rect_make(x, PL_Y + 184, w, UI_BTN_H));
        add(p, i.hinge ? PLANE_C_ANGLES : PLANE_C_POS_NAME, 0,
            gfx_rect_make(x, PL_Y + 272, w, UI_BTN_H));
        add(p, PLANE_C_NEXT_OPEN, 0,
            gfx_rect_make(x, PL_Y + PL_CH - 58, w, UI_BTN_H));
    }
    add(p, PLANE_C_BATCH, 0, ui_footer_rect(UI_FOOTER_HOLD));
    add(p, PLANE_C_SAVE, 0, ui_footer_rect(UI_FOOTER_SETTINGS));
}

/**
 * @brief ANGLES: 5 cells a group.
 * @param p the list being filled
 */
static void angle_parts(parts_t *p)
{
    plane_group_t g[PLANE_GROUPS_MAX];
    const size_t n = plane_groups(plane_ctl_plane(), g);
    for (size_t i = 0u; i < n; ++i) {
        for (int c = 0; c < (int)PLANE_CELLS; ++c) {
            add(p, PLANE_C_GOAL, plane_goal_arg(g[i], (plane_cell_t)c),
                gfx_rect_make(PL_GOAL_X + c * PL_GOAL_CP,
                              PL_GOAL_Y + (int)i * PL_GOAL_P, PL_GOAL_W, 56));
        }
    }
    add(p, PLANE_C_DONE, 0, ui_footer_rect(UI_FOOTER_HOLD));
    add(p, PLANE_C_SAVE, 0, ui_footer_rect(UI_FOOTER_SETTINGS));
}

/* ------------------------------------------------------- what covers them */

int pl_pop_count(void)
{
    const plane_t *p = plane_ctl_plane();
    switch ((plane_pop_t)pl_v.pop) {
    case PLANE_POP_PORTS:
        return 1 + (int)((p->target == (uint8_t)PLANE_ON_NODE)
                             ? plane_ports(p) : pl_bench_ports());
    case PLANE_POP_SERVOS: {
        uint8_t n = 0u;
        (void)plane_ctl_servos(&n, NULL);
        const bool read = plane_ctl_servos_state() == PLANE_LIST_READY;
        return 1 + (read ? 1 : 0) + (int)n;
    }
    case PLANE_POP_TARGET:
        /* The bench, a node and, with none bound, the way to bind one. */
        return 2 + (pl_other_node() ? 1 : 0);
    default:
        return 0;
    }
}

unsigned pl_pop_port(int i)
{
    return (i < 1) ? (unsigned)PLANE_PORT_NONE
                   : pl_port_at((unsigned)i - 1u, (unsigned)pl_pop_count() - 1u);
}

int pl_servo_row(int i)
{
    return (i <= 0) ? PL_ROW_NONE : (i == 1) ? PL_ROW_NEW : i - 2;
}

_Static_assert(PL_X + 4 + PL_POP_W
               <= PL_ART_X + PLANE_ART_W / 2 - PLANE_ART_DOT - 2,
               "a list in the left half leaves the dots on the axis in sight");

/** @brief Whether the list stands over one half of the drawing: the ports
 *         and the servos, for the position chosen on it.
 *  @return false for the targets */
static bool pop_half(void)
{
    return pl_v.pop != (uint8_t)PLANE_POP_TARGET;
}

int pl_pop_cols(void)
{
    /* 9 ports of a node need two. */
    return (pl_v.pop == (uint8_t)PLANE_POP_PORTS && pl_pop_count() > PL_POP_LINES)
               ? 2 : 1;
}

int pl_pop_page(void)
{
    return pl_pop_cols() * PL_POP_LINES;
}

int pl_pop_rows(void)
{
    const int n = pl_pop_count(), page = pl_pop_page();
    return (n < page) ? n : page;
}

gfx_rect_t pl_pop_box(void)
{
    const int cols = pl_pop_cols();
    const int lines = (pl_pop_rows() + cols - 1) / cols;
    if (!pop_half()) {
        const int h = 40 + lines * UI_BTN_H + 8 + UI_BTN_H + 10;
        return gfx_rect_make(PL_X + 10, PL_Y + (PL_CH - h) / 2, PL_SET_W - 20,
                             h);
    }
    /* The half the chosen dot is not in: it stays in sight, and so does the
     * card with the button that opened the list, under the finger. */
    plane_spot_t s;
    const bool right = plane_art_spot(plane_ctl_plane(), pl_v.chosen, &s)
                       && s.x < PLANE_ART_W / 2;
    const int h = (pl_v.pop == (uint8_t)PLANE_POP_SERVOS)
                      ? PL_CH - 10 : 40 + lines * UI_BTN_H + 8 + UI_BTN_H + 10;
    return gfx_rect_make(right ? PL_X + PL_LW - 4 - PL_POP_W : PL_X + 4,
                         PL_Y + (PL_CH - h) / 2, PL_POP_W, h);
}

/**
 * @brief A list: its rows and the strip under them.
 * @param p the list being filled
 */
static void pop_parts(parts_t *p)
{
    const gfx_rect_t b = pl_pop_box();
    const int cols = pl_pop_cols(), n = pl_pop_count(), page = pl_pop_page();
    const int rows = pl_pop_rows(), lines = (rows + cols - 1) / cols;
    const int w = (b.w - 20) / cols;
    for (int i = 0; i < rows && pl_v.pop_page * page + i < n; ++i) {
        add(p, PLANE_C_POP_ROW, i,
            gfx_rect_make(b.x + 10 + (i / lines) * w,
                          b.y + 40 + (i % lines) * UI_BTN_H, w, UI_BTN_H));
    }
    const int y = b.y + b.h - 10 - UI_BTN_H, bw = PL_POP_TURN_W;
    if (n > page) {
        add(p, PLANE_C_POP_PREV, 0, gfx_rect_make(b.x + 10, y, bw, UI_BTN_H));
        add(p, PLANE_C_POP_NEXT, 0,
            gfx_rect_make(b.x + 18 + bw, y, bw, UI_BTN_H));
    }
    add(p, PLANE_C_POP_CLOSE, 0,
        gfx_rect_make(b.x + b.w - 10 - PL_POP_CLOSE_W, y, PL_POP_CLOSE_W,
                      UI_BTN_H));
}

/** @brief A question: its buttons in the footer's slots.
 *  @param p The list. @param three With one in the middle. */
static void question_parts(parts_t *p, bool three)
{
    add(p, PLANE_C_STAY, 0, ui_footer_rect(UI_FOOTER_NAME));
    if (three) {
        add(p, PLANE_C_DISCARD, 0, ui_footer_rect(UI_FOOTER_HOLD));
    }
    add(p, PLANE_C_KEEP, 0, ui_footer_rect(UI_FOOTER_SETTINGS));
}

/**
 * @brief The controls of the page, whatever covers it.
 * @param p the list being filled
 */
static void page_parts(parts_t *p)
{
    switch ((plane_page_t)pl_v.page) {
    case PLANE_PAGE_TYPE:   type_parts(p);  break;
    case PLANE_PAGE_SETUP:  setup_parts(p); break;
    case PLANE_PAGE_PLANE:  plane_parts(p); break;
    case PLANE_PAGE_ANGLES: angle_parts(p); break;
    case PLANE_PAGE_BATCH:
        if (pb.b.step != (uint8_t)PLANE_STEP_END) {
            dot_parts(p);
        }
        p->n = pb_parts(p->out, p->n, PL_PARTS_MAX);
        break;
    case PLANE_PAGE_SUMMARY:
    case PLANE_PAGE_RUNS:
        p->n = pb_parts(p->out, p->n, PL_PARTS_MAX);
        break;
    case PLANE_PAGE_LIST:
    default:                list_parts(p);  break;
    }
}

int pl_parts(plane_part_t out[PL_PARTS_MAX])
{
    parts_t p = { .out = out, .n = 0 };
    switch ((plane_pop_t)pl_v.pop) {
    case PLANE_POP_PORTS:
    case PLANE_POP_SERVOS:
    case PLANE_POP_TARGET:
        pop_parts(&p);
        return p.n;
    case PLANE_POP_LEAVE:
    case PLANE_POP_CHANGED:
    case PLANE_POP_UNSAVED:
        question_parts(&p, true);
        return p.n;
    case PLANE_POP_LOSE:
    case PLANE_POP_DELETE:
    case PLANE_POP_UNPLUG:
        question_parts(&p, false);
        return p.n;
    case PLANE_POP_KEYS:
    case PLANE_POP_PAD:
        return 0;               /* their own keys */
    case PLANE_POP_NONE:
    default:
        break;
    }
    page_parts(&p);
    return p.n;
}

/**
 * @brief A control's rectangle in a list; empty for one not in it.
 * @param all the list
 * @param n how many it holds
 * @param id the control
 * @param arg its argument
 * @return the rectangle, body pixels
 */
static gfx_rect_t find(const plane_part_t *all, int n, plane_ctl_id_t id,
                       int arg)
{
    for (int i = 0; i < n; ++i) {
        if (all[i].id == (uint8_t)id && all[i].arg == arg) {
            return all[i].r;
        }
    }
    return gfx_rect_make(0, 0, 0, 0);
}

gfx_rect_t plane_screen_part(plane_ctl_id_t id, int arg)
{
    plane_part_t all[PL_PARTS_MAX];
    const int n = pl_parts(all);
    return find(all, n, id, arg);
}

gfx_rect_t pl_rect(plane_ctl_id_t id, int arg)
{
    const gfx_rect_t top = plane_screen_part(id, arg);
    if (!gfx_rect_empty(top)) {
        return top;
    }
    plane_part_t all[PL_PARTS_MAX];
    parts_t p = { .out = all, .n = 0 };
    page_parts(&p);
    return find(all, p.n, id, arg);
}
